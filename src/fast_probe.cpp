#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <windows.h>

#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <cwchar>
#include <filesystem>
#include <future>
#include <mutex>
#include <new>
#include <optional>
#include <sstream>
#include <stdexcept>
#include <string>
#include <system_error>
#include <thread>
#include <vector>

namespace {
using namespace std::chrono_literals;
using Clock = std::chrono::steady_clock;
using Path = std::filesystem::path;
static_assert(sizeof(void*) == 8, "Build fast_probe for x64");

constexpr size_t MiB = 1024 * 1024;
constexpr size_t SliceBytes = 16 * MiB;
constexpr size_t ReadBytes = 2 * MiB;
constexpr size_t SpanBytes = 64 * 1024;
constexpr size_t MaxCandidates = 5'000'000;
constexpr size_t MaxResults = 256;
constexpr uint32_t LargeValue = 0x100000;
constexpr char Waiting[] = u8"\u6b63\u5728\u7b49\u5f85 220ms \u81ea\u52a8\u5254\u9664\u52a8\u6001\u8ba1\u65f6\u5668...";

struct Handle {
    HANDLE value;
    explicit Handle(HANDLE h = nullptr) : value(h) {}
    Handle(const Handle&) = delete;
    Handle& operator=(const Handle&) = delete;
    ~Handle() { reset(); }
    explicit operator bool() const { return value && value != INVALID_HANDLE_VALUE; }
    void reset(HANDLE h = nullptr) {
        if (*this) CloseHandle(value);
        value = h;
    }
};

template<class T>
void release(std::vector<T>& data) {
    data.clear();
    data.shrink_to_fit();
}

struct Command {
    int64_t seq = 0;
    std::string op;
    int64_t low = 0, high = UINT32_MAX, exact = -1;

    bool inRange(int64_t val) const { return val >= low && val <= high; }
    bool matches(int64_t val) const { return exact >= 0 ? val == exact : inRange(val); }
};

struct Candidate {
    uint64_t addr;
    uint32_t idleVal, actionVal;
};

unsigned rankValue(uint32_t val) {
    return val == 0 ? 1u : (val < LargeValue ? 0u : 2u);
}

struct Progress {
    uint64_t scanned = 0, total = 0, found = 0;
    unsigned pct = 0;
    const char* msg = "";
};

struct Job {
    Command cmd;
    const char* stage;
    const char* unit;
    Clock::time_point start = Clock::now();
    std::atomic<bool> cancel{false};
    std::mutex mutex;
    Progress progress;
    // Only consumed after the worker has joined.
    std::vector<Candidate> results;
    const char* doneMsg = "OK";

    Job(const Command& c, bool snapshot) : cmd(c), stage(cmd.op.c_str()), unit("items") {
        if (cmd.op == "action_init") stage = "initial";
        if (cmd.op == "action_changed") stage = "changed";
        if (cmd.op == "action_return") stage = "returned";
        if (cmd.op == "action_idle") stage = "idle";
        if (cmd.op == "slot_before") stage = "slotBefore";
        if (cmd.op == "slot_after") stage = "slotAfter";
        if (cmd.op == "action_init" || cmd.op == "slot_before" ||
            cmd.op == "slot_after" || (cmd.op == "action_changed" && snapshot))
            unit = "bytes";
    }

    Progress get() {
        std::lock_guard<std::mutex> lock(mutex);
        return progress;
    }

    void set(Progress p) {
        std::lock_guard<std::mutex> lock(mutex);
        progress = p;
    }

    void advance(size_t bytes, uint64_t hits) {
        std::lock_guard<std::mutex> lock(mutex);
        progress.scanned += bytes;
        progress.found += hits;
        progress.pct = static_cast<unsigned>(progress.scanned * 1000 / progress.total);
    }

    std::string status(const char* state, const char* message = nullptr) {
        const auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(Clock::now() - start);
        const Progress p = get();
        const bool done = std::strcmp(state, "done") == 0;
        std::ostringstream out;
        out << "SEQ " << cmd.seq << "\nSTATE " << state << "\nSTAGE " << stage
            << "\nPCT " << (done ? 1000u : p.pct) << "\nSCANNED " << p.scanned
            << "\nTOTAL " << p.total << "\nFOUND " << p.found << "\nUNIT " << unit
            << "\nELAPSED_MS " << elapsed.count() << "\nMSG " << (message ? message : p.msg) << '\n';
        if (done) {
            for (const auto& c : results)
                out << "CAND " << std::uppercase << std::hex << c.addr << std::dec
                    << ' ' << c.idleVal << ' ' << c.actionVal << '\n';
        }
        return out.str();
    }
};

bool writeFile(const Path& path, const std::string& text) {
    Handle file(CreateFileW(path.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS,
                            FILE_ATTRIBUTE_NORMAL, nullptr));
    DWORD n = 0;
    return file && WriteFile(file.value, text.data(), static_cast<DWORD>(text.size()), &n, nullptr)
        && n == text.size();
}

class Ipc {
    Path cmdPath, tokenPath, tmpPath, statusPath;
    std::string token;
    FILETIME acknowledgedAt{};
    std::optional<int64_t> acknowledgedSeq;

    // A reused directory may still contain the previous session's quit.
    // Ignore the acknowledged file, but let a new session restart at SEQ 1.
    void rememberReceipt() {
        Handle file(CreateFileW(statusPath.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_DELETE,
                                nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr));
        char buf[128];
        DWORD n = 0;
        if (!file || !GetFileTime(file.value, nullptr, nullptr, &acknowledgedAt) ||
            !ReadFile(file.value, buf, sizeof(buf), &n, nullptr)) return;
        std::istringstream in(std::string(buf, n));
        std::string key, field, state;
        int64_t seq = 0;
        if (in >> key >> seq >> field >> state && key == "SEQ" && field == "STATE" &&
            (state == "done" || state == "error")) acknowledgedSeq = seq;
    }

    bool lockToken(Handle& file) const {
        file.reset(CreateFileW(tokenPath.c_str(), GENERIC_READ, FILE_SHARE_READ,
                               nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr));
        char buf[96];
        DWORD n = 0;
        return file && ReadFile(file.value, buf, sizeof(buf), &n, nullptr)
            && n == token.size() && std::memcmp(buf, token.data(), n) == 0;
    }

public:
    explicit Ipc(const Path& dir) : cmdPath(dir / L"cmd.txt"), tokenPath(dir / L"daemon.token"),
        tmpPath(dir / L"status.tmp"), statusPath(dir / L"status.txt") {
        std::filesystem::create_directories(dir);
        LARGE_INTEGER stamp{};
        QueryPerformanceCounter(&stamp);
        token = std::to_string(GetCurrentProcessId()) + "-" + std::to_string(stamp.QuadPart);
        for (int i = 0; i < 100; ++i) {
            if (writeFile(tokenPath, token)) {
                rememberReceipt();
                return;
            }
            Sleep(10);
        }
        throw std::runtime_error("Cannot write daemon.token");
    }

    bool active() const {
        Handle file;
        return lockToken(file);
    }

    // Holding the token open prevents takeover during a status rename.
    // Skip a busy progress tick, but retry terminal status for slow readers.
    bool publish(const std::string& status, bool running = false) const {
        for (int i = 0; i < 200; ++i) {
            Handle file;
            if (!lockToken(file)) return false;
            if (writeFile(tmpPath, status) &&
                MoveFileExW(tmpPath.c_str(), statusPath.c_str(), MOVEFILE_REPLACE_EXISTING)) return true;
            const DWORD error = GetLastError();
            if (error != ERROR_ACCESS_DENIED && error != ERROR_SHARING_VIOLATION) break;
            if (running) return true;
            file.reset();
            Sleep(5);
        }
        throw std::runtime_error("Cannot publish status.txt");
    }

    std::optional<Command> readCommand() const {
        Handle file(CreateFileW(cmdPath.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_DELETE,
                                nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr));
        char buf[4096];
        DWORD n = 0;
        if (!file || !ReadFile(file.value, buf, sizeof(buf), &n, nullptr) ||
            !n || n == sizeof(buf)) return {};
        std::string text(buf, n);
        if (text.compare(0, 3, "\xEF\xBB\xBF") == 0) text.erase(0, 3);
        std::istringstream in(text);
        Command c;
        bool hasSeq = false;
        std::string key;
        while (in >> key) {
            if (key == "SEQ") {
                in >> c.seq;
                hasSeq = true;
            } else if (key == "OP") in >> c.op;
            else if (key == "LOW") in >> c.low;
            else if (key == "HIGH") in >> c.high;
            else if (key == "EXACT") in >> c.exact;
            else return {};
            if (!in) return {};
        }
        if (!hasSeq || c.op.empty()) return {};
        if (acknowledgedSeq && c.seq == *acknowledgedSeq) {
            FILETIME written{};
            if (GetFileTime(file.value, nullptr, nullptr, &written) &&
                CompareFileTime(&written, &acknowledgedAt) <= 0) return {};
        }
        return c;
    }
};

struct Slice {
    uint64_t base;
    size_t size;
};

struct Snapshot {
    Slice slice;
    std::vector<uint32_t> words;
    // Valid prefix of each 2 MiB read, in DWORDs. Never diff unread memory.
    std::array<size_t, SliceBytes / ReadBytes> valid{};
    Snapshot(uint64_t base, size_t size) : slice{base, size} {}
};

size_t readWords(HANDLE process, uint64_t addr, uint32_t* dst, size_t bytes) {
    SIZE_T read = 0;
    ReadProcessMemory(process, reinterpret_cast<LPCVOID>(addr), dst, bytes, &read);
    return read / sizeof(uint32_t);
}

// A full list is 80 MB. Keep small lists hot and unmap large ones between
// commands. Pagefile-backed sections do not create any additional IPC files.
struct CandidateList {
    std::vector<Candidate> values;
    Handle section;
    size_t saved = 0;

    void clear() {
        release(values);
        section.reset();
        saved = 0;
    }

    void park() {
        if (values.size() > 1'000'000) {
            const DWORD bytes = static_cast<DWORD>(values.size() * sizeof(Candidate));
            section.reset(CreateFileMappingW(INVALID_HANDLE_VALUE, nullptr, PAGE_READWRITE,
                                             0, bytes, nullptr));
            if (section) {
                if (void* view = MapViewOfFile(section.value, FILE_MAP_WRITE, 0, 0, bytes)) {
                    std::memcpy(view, values.data(), bytes);
                    UnmapViewOfFile(view);
                    saved = values.size();
                    release(values);
                    return;
                }
                section.reset();
            }
        }
        values.shrink_to_fit();
    }

    void restore() {
        if (!section) return;
        values.resize(saved);
        const size_t bytes = saved * sizeof(Candidate);
        void* view = MapViewOfFile(section.value, FILE_MAP_READ, 0, 0, bytes);
        if (!view) throw std::runtime_error("Cannot map saved candidates");
        std::memcpy(values.data(), view, bytes);
        UnmapViewOfFile(view);
        section.reset();
        saved = 0;
    }
};

// The preferred prefix can grow even after the list reaches its limit.
// Workers submit batches instead of contending on every changed DWORD.
class Collector {
    std::vector<Candidate>& data;
    std::mutex mutex;
    size_t preferred = 0;
    std::atomic<uint64_t> cutoff{uint64_t{1} << 32};

public:
    explicit Collector(std::vector<Candidate>& v) : data(v) {}

    uint64_t acceptBelow() const { return cutoff.load(std::memory_order_relaxed); }

    void submit(std::vector<Candidate>& batch) {
        if (batch.empty()) return;
        std::lock_guard<std::mutex> lock(mutex);
        for (const Candidate& c : batch) {
            if (preferred == MaxCandidates) break;
            if (data.size() < MaxCandidates) {
                data.push_back(c);
                if (c.actionVal < LargeValue) std::swap(data[preferred++], data.back());
            } else if (c.actionVal < LargeValue) {
                data[preferred++] = c;
            }
        }
        if (data.size() == MaxCandidates)
            cutoff.store(preferred == MaxCandidates ? 0 : LargeValue, std::memory_order_relaxed);
        batch.clear();
    }
};

class Scanner {
    enum class Phase { Empty, ActionSnapshot, SlotSnapshot, Actions };
    Phase phase = Phase::Empty;
    HANDLE process;
    Command initial;
    std::vector<Snapshot> snapshots;
    // Retain just the upper bounds for later span reads across sparse regions.
    std::vector<uint64_t> regionEnds;
    CandidateList candidates;
    uint64_t totalBytes = 0;

    void enumerate(Job& job) {
        constexpr uint64_t end = 0x800000000000ULL;
        for (uint64_t addr = 0x10000; addr < end && !job.cancel; ) {
            MEMORY_BASIC_INFORMATION mbi{};
            if (!VirtualQueryEx(process, reinterpret_cast<LPCVOID>(addr), &mbi, sizeof(mbi))) {
                if (GetLastError() == ERROR_INVALID_PARAMETER) break;
                throw std::runtime_error("VirtualQueryEx failed");
            }
            const uint64_t next = std::min(end, reinterpret_cast<uint64_t>(mbi.BaseAddress) + mbi.RegionSize);
            if (next <= addr) throw std::runtime_error("Invalid region size");
            if (mbi.State == MEM_COMMIT && (mbi.Type == MEM_PRIVATE || mbi.Type == MEM_IMAGE)
                    && mbi.Protect == PAGE_READWRITE) {
                if (initial.op == "action_init") regionEnds.push_back(next);
                for (uint64_t base = addr; base < next; base += SliceBytes) {
                    const size_t size = std::min<size_t>(SliceBytes, next - base);
                    snapshots.emplace_back(base, size);
                    totalBytes += size;
                }
            }
            addr = next;
        }
    }

    template<class Worker>
    void parallel(Job& job, Worker worker) {
        std::atomic<size_t> index{0};
        auto next = [&]() -> Snapshot* {
            if (job.cancel) return nullptr;
            const size_t i = index.fetch_add(1, std::memory_order_relaxed);
            return i < snapshots.size() ? &snapshots[i] : nullptr;
        };
        const unsigned count = std::clamp(std::thread::hardware_concurrency(), 4u, 12u);
        std::vector<std::future<void>> workers;
        workers.reserve(count);
        for (unsigned i = 0; i < count; ++i) {
            workers.emplace_back(std::async(std::launch::async, [&] {
                try {
                    worker(next);
                } catch (...) {
                    job.cancel = true;
                    throw;
                }
            }));
        }
        for (auto& w : workers) w.get();
    }

    void capture(Job& job) {
        reset();
        initial = job.cmd;
        enumerate(job);
        job.set({0, totalBytes});
        parallel(job, [&](auto& next) {
            while (Snapshot* s = next()) {
                s->words.resize(s->slice.size / sizeof(uint32_t));
                for (size_t off = 0; off < s->slice.size && !job.cancel; off += ReadBytes) {
                    const size_t bytes = std::min(ReadBytes, s->slice.size - off);
                    uint32_t* dst = s->words.data() + off / sizeof(uint32_t);
                    const size_t n = readWords(process, s->slice.base + off, dst, bytes);
                    s->valid[off / ReadBytes] = n;
                    uint32_t hits = 0;
                    if (initial.exact >= 0) {
                        for (size_t i = 0; i < n; ++i) hits += dst[i] == initial.exact;
                    } else {
                        for (size_t i = 0; i < n; ++i) hits += initial.inRange(dst[i]);
                    }
                    job.advance(bytes, hits);
                }
            }
        });
        phase = initial.op == "action_init" ? Phase::ActionSnapshot : Phase::SlotSnapshot;
    }

    void diff(Job& job, bool slot) {
        job.set({0, totalBytes});
        auto& data = candidates.values;
        if (!slot) data.reserve(MaxCandidates);
        Collector collector(data);
        std::mutex resultsMutex;
        parallel(job, [&](auto& next) {
            std::vector<uint32_t> buffer(ReadBytes / sizeof(uint32_t));
            std::vector<Candidate> batch;
            batch.reserve(4096);
            // Each worker visits slices in address order. Only its first 256
            // hits per rank can enter the global top 256 for a slot scan.
            std::array<std::vector<Candidate>, 3> ranked;
            while (Snapshot* s = next()) {
                for (size_t off = 0; off < s->slice.size && !job.cancel; off += ReadBytes) {
                    const size_t bytes = std::min(ReadBytes, s->slice.size - off);
                    const uint64_t base = s->slice.base + off;
                    const size_t n = std::min(s->valid[off / ReadBytes],
                        readWords(process, base, buffer.data(), bytes));
                    const auto* old = s->words.data() + off / sizeof(uint32_t);
                    uint64_t hits = 0;
                    const uint64_t cutoff = collector.acceptBelow();
                    for (size_t i = 0; i < n; ++i) {
                        const uint32_t a = old[i], b = buffer[i];
                        if (a == b) continue;
                        if (slot) {
                            if (job.cmd.exact >= 0 && b != job.cmd.exact) continue;
                            auto& group = ranked[rankValue(b)];
                            if (group.size() < MaxResults) group.push_back({base + i * 4, a, b});
                        } else {
                            if (!initial.matches(a) || !job.cmd.inRange(b)) continue;
                            if (b < cutoff) {
                                batch.push_back({base + i * 4, a, b});
                                if (batch.size() == 4096) collector.submit(batch);
                            }
                        }
                        ++hits;
                    }
                    job.advance(bytes, hits);
                }
                release(s->words);
            }
            if (slot) {
                std::lock_guard<std::mutex> lock(resultsMutex);
                for (const auto& group : ranked)
                    job.results.insert(job.results.end(), group.begin(), group.end());
            } else {
                collector.submit(batch);
            }
        });
        release(snapshots);
        totalBytes = 0;
        if (job.cancel) return;
        if (slot) {
            std::sort(job.results.begin(), job.results.end(), [](const Candidate& a, const Candidate& b) {
                const auto x = rankValue(a.actionVal), y = rankValue(b.actionVal);
                return x == y ? a.addr < b.addr : x < y;
            });
            if (job.results.size() > MaxResults) job.results.resize(MaxResults);
            phase = Phase::Empty;
        } else {
            std::sort(data.begin(), data.end(), [](const Candidate& a, const Candidate& b) {
                return a.addr < b.addr;
            });
            Progress p = job.get();
            if (p.found > MaxCandidates) {
                p.found = MaxCandidates;
                job.set(p);
                job.doneMsg = "Retained 5000000 candidates (limit reached)";
            }
            phase = Phase::Actions;
        }
    }

    // Addresses stay sorted during in-place compaction. Read only the occupied
    // part of each 64 KiB window, including the final candidate's entire DWORD.
    template<class Keep>
    void filter(Job& job, unsigned from, unsigned to, size_t prior, Keep keep) {
        auto& data = candidates.values;
        const size_t count = data.size();
        size_t kept = 0, reported = 0, region = 0;
        auto report = [&](size_t scanned) {
            const unsigned pct = count ? from + static_cast<unsigned>((to - from) * scanned / count) : to;
            job.set({prior + scanned, prior + count, kept, pct});
            reported = scanned;
        };
        report(0);
        std::array<uint32_t, SpanBytes / sizeof(uint32_t)> buffer;
        for (size_t begin = 0; begin < count && !job.cancel; ) {
            const uint64_t base = data[begin].addr;
            // A 64 KiB window may straddle a guard page or an unmapped gap.
            // Every candidate came from one of these ordered regions.
            while (base >= regionEnds[region]) ++region;
            const uint64_t limit = std::min(regionEnds[region], (base & ~(SpanBytes - 1)) + SpanBytes);
            size_t end = begin + 1;
            while (end < count && data[end].addr < limit) ++end;
            const size_t bytes = data[end - 1].addr - base + sizeof(uint32_t);
            const size_t n = readWords(process, base, buffer.data(), bytes);
            for (size_t i = begin; i < end; ++i) {
                Candidate c = data[i];
                const size_t index = (c.addr - base) / sizeof(uint32_t);
                if (index < n && keep(c, buffer[index])) data[kept++] = c;
            }
            begin = end;
            if (begin - reported >= 1024) report(begin);
        }
        if (!job.cancel) {
            report(count);
            data.resize(kept);
        }
    }

    void returned(Job& job) {
        const size_t firstPass = candidates.values.size();
        filter(job, 0, 600, 0, [](const Candidate& c, uint32_t val) {
            return val == c.idleVal && val != c.actionVal;
        });
        const auto start = Clock::now();
        for (unsigned ms = 0; ms < 220 && !job.cancel; ms += 40) {
            job.set({firstPass, firstPass + candidates.values.size(), candidates.values.size(),
                     600 + ms * 250 / 220, Waiting});
            std::this_thread::sleep_until(start + std::chrono::milliseconds(std::min(ms + 40, 220u)));
        }
        if (job.cancel) return;
        filter(job, 850, 1000, firstPass, [](const Candidate& c, uint32_t val) {
            return val == c.idleVal;
        });
        if (job.cancel) return;
        for (unsigned rank = 0; rank < 3; ++rank) {
            for (const auto& c : candidates.values) {
                if (rankValue(c.actionVal) == rank) job.results.push_back(c);
                if (job.results.size() == MaxResults) return;
            }
        }
    }

public:
    explicit Scanner(HANDLE h) : process(h) {}

    bool hasActionSnapshot() const { return phase == Phase::ActionSnapshot; }

    void reset() {
        release(snapshots);
        release(regionEnds);
        candidates.clear();
        totalBytes = 0;
        phase = Phase::Empty;
    }

    void run(Job& job) {
        const auto& op = job.cmd.op;
        if (op == "action_init" || op == "slot_before") {
            capture(job);
            return;
        }
        if (op == "slot_after") {
            if (phase != Phase::SlotSnapshot) throw std::invalid_argument("Run slot_before first");
            diff(job, true);
            return;
        }
        if (op != "action_changed" && op != "action_return" && op != "action_idle")
            throw std::invalid_argument("Unknown operation");

        if (op == "action_changed" && hasActionSnapshot()) {
            diff(job, false);
        } else {
            if (phase != Phase::Actions)
                throw std::invalid_argument(op == "action_changed" ? "Run action_init first" :
                                                                    "Run action_changed first");
            candidates.restore();
            if (op == "action_changed") {
                filter(job, 0, 1000, 0, [&](Candidate& c, uint32_t val) {
                    if (val == c.idleVal || !job.cmd.inRange(val)) return false;
                    c.actionVal = val;
                    return true;
                });
            } else if (op == "action_return") {
                returned(job);
            } else {
                filter(job, 0, 1000, 0, [](const Candidate& c, uint32_t val) {
                    return val == c.idleVal;
                });
            }
        }
        if (!job.cancel) candidates.park();
    }
};

int serve(HANDLE hProc, const Path& dir) {
    Ipc ipc(dir);
    Scanner scanner(hProc);
    std::optional<int64_t> lastSeq;
    auto lastCommand = Clock::now();
    auto expired = [&] {
        return WaitForSingleObject(hProc, 0) == WAIT_OBJECT_0 || Clock::now() - lastCommand >= 25min;
    };

    while (!expired() && ipc.active()) {
        const auto cmd = ipc.readCommand();
        if (!cmd || (lastSeq && cmd->seq <= *lastSeq)) {
            WaitForSingleObject(hProc, 15);
            continue;
        }
        lastCommand = Clock::now();
        lastSeq = cmd->seq;
        Job job(*cmd, scanner.hasActionSnapshot());
        if (cmd->op == "quit" || cmd->op == "reset" || cmd->op == "ping") {
            if (cmd->op != "ping") scanner.reset();
            if (!ipc.publish(job.status("done", "OK")) || cmd->op == "quit") break;
            continue;
        }
        if (!ipc.publish(job.status("running"), true)) break;

        // Keep IPC and lifetime checks independent of long scans and sorting.
        // The future joins before the job or the scanner can be destroyed.
        auto work = std::async(std::launch::async, [&] { scanner.run(job); });
        auto pollAt = Clock::now() + 15ms;
        auto publishAt = Clock::now() + 40ms;
        while (work.wait_until(std::min(pollAt, publishAt)) != std::future_status::ready) {
            const auto now = Clock::now();
            if (expired()) {
                job.cancel = true;
                return 0;
            }
            if (now >= pollAt) {
                if (!ipc.active()) {
                    job.cancel = true;
                    return 0;
                }
                const auto pending = ipc.readCommand();
                if (pending && pending->seq > *lastSeq && pending->op == "quit") {
                    job.cancel = true;
                    work.wait();
                    scanner.reset();
                    Job quit(*pending, false);
                    ipc.publish(quit.status("done", "OK"));
                    return 0;
                }
                do { pollAt += 15ms; } while (pollAt <= now);
            }
            if (now >= publishAt) {
                if (!ipc.publish(job.status("running"), true)) {
                    job.cancel = true;
                    return 0;
                }
                do { publishAt += 40ms; } while (publishAt <= now);
            }
        }

        const char* state = "done";
        std::string message;
        try {
            work.get();
            message = job.doneMsg;
        } catch (const std::invalid_argument& ex) {
            state = "error";
            message = ex.what();
        } catch (const std::bad_alloc&) {
            scanner.reset();
            state = "error";
            message = "Insufficient memory";
        } catch (const std::system_error& ex) {
            scanner.reset();
            state = "error";
            message = "System error " + std::to_string(ex.code().value());
        } catch (const std::exception& ex) {
            scanner.reset();
            state = "error";
            message = ex.what();
        }
        if (expired() || !ipc.publish(job.status(state, message.c_str()))) break;
    }
    return 0;
}
} // namespace

int wmain(int argc, wchar_t** argv) {
    Path dir;
    DWORD targetPid = 0;
    for (int i = 1; i + 1 < argc; i += 2) {
        const wchar_t* value = argv[i + 1];
        if (std::wcscmp(argv[i], L"--ipc") == 0) {
            dir = value;
        } else if (std::wcscmp(argv[i], L"--target-pid") == 0) {
            wchar_t* end = nullptr;
            const auto pid = std::wcstoull(value, &end, 10);
            if (*value >= L'0' && *value <= L'9' && !*end && pid <= UINT32_MAX)
                targetPid = static_cast<DWORD>(pid);
        }
    }
    if (argc != 5 || dir.empty() || !targetPid) {
        std::fprintf(stderr, "Usage: fast_probe.exe --ipc <ipc_dir> --target-pid <pid>\n");
        return 2;
    }

    Handle hProc(OpenProcess(PROCESS_VM_READ | PROCESS_QUERY_INFORMATION | SYNCHRONIZE, FALSE, targetPid));
    if (!hProc) {
        std::fprintf(stderr, "OpenProcess failed (%lu)\n", GetLastError());
        return 1;
    }
    try {
        return serve(hProc.value, dir);
    } catch (const std::exception& ex) {
        std::fprintf(stderr, "fast_probe: %s\n", ex.what());
        return 1;
    }
}
