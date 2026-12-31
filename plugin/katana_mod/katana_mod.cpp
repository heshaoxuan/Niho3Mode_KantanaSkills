#include "katana_core.h"

#include <atomic>
#include <cstdio>
#include <fstream>
#include <sstream>
#include <string>

namespace {
using namespace katana_mod;

static_assert(sizeof(void*) == 8, "KatanaCustomSkills requires x64.");
constexpr DWORD kPollMs = 250;
constexpr unsigned kScanAttempts = 480;

HMODULE g_SelfModule = nullptr;
std::atomic<bool> g_stopFlag{false};
std::atomic<bool> g_shuttingDown{false};
SRWLOCK g_paramLock = SRWLOCK_INIT;
bool g_paramTablesPaused = false; // Protected with the backups by g_paramLock.
std::atomic<bool> g_windowPaused{false};
std::atomic<bool> g_logWindowPaused{false};
std::atomic<HHOOK> g_wndHook{nullptr};
std::atomic<HWND> g_retiringHwnd{nullptr};
std::atomic<HWND> g_gameHwnd{nullptr};
ModConfig g_cfg;
C4Backup g_c4BackupShihogiri;
ParamTableRestoreBackup g_paramTableBackup;
uintptr_t g_ParamMgrPtrAddr = 0;
uintptr_t g_ActorMgrPtrAddr = 0;
uintptr_t g_GlobalResMgrPtrAddr = 0;
std::atomic<uint32_t> g_dragonFlashVfxWave{0};

constexpr char kAobParamMgr[] =
    "48 8B 05 ?? ?? ?? ?? 8B F3 48 8B 88 "
    "30 01 00 00 4C 8B 39 41 39 5F 04 76";

constexpr char kAobUnlockMgrRef[] =
    "0F B7 55 18 48 8B 0D ?? ?? ?? ?? E8 "
    "?? ?? ?? ?? 84 C0 74 20 66 39 5D 2C";

constexpr char kAobHasSkillLearned[] =
    "4C 8B 09 45 33 DB 41 8B CB 66 89 54 24 10 49 B8 25 23 "
    "22 84 E4 9C F2 CB 0F B6 44 0C 10 49 BA B3 01 00 00 00 "
    "?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? "
    "?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? "
    "?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? "
    "?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? "
    "C0 74 05 49 3B C2 75 0A 41 8B CB 66 85 C9 "
    "0F 95 C0 C3 0F B7 48 1C EB F3 49 3B C0 74";

constexpr char kAobGetSkillLevel[] =
    "4C 8B 09 45 33 DB 41 8B CB 66 89 54 24 10 49 B8 25 23 "
    "22 84 E4 9C F2 CB 0F B6 44 0C 10 49 BA B3 01 00 00 00 "
    "?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? "
    "?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? "
    "?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? "
    "?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? "
    "C0 74 05 49 3B C2 75 05 41 0F B7 C3 C3 0F "
    "B7 40 1C C3 49 3B C0 74 F1 48";

constexpr char kAobActorMgr[] =
    "48 23 C1 C3 48 8B 15 ?? ?? ?? ?? 33 C0 48 85 D2 74 14 83 "
    "F9 03 77 0F 48 63 C1 48 8D 0C 40 48 8B 84 CA 60 13 00 00";

constexpr char kAobMasterSpawnEffect[] =
    "48 8B C4 55 53 56 57 41 54 41 55 41 56 41 57 "
    "48 8D A8 88 FC FF FF 48 81 EC 38 04 00 00 "
    "0F 29 70 A8 0F 29 78 98 44 0F 29 40 88 "
    "44 0F 29 88 78 FF FF FF 44 0F 29 90 68 FF FF FF "
    "44 0F 29 98 58 FF FF FF 48 8B 05 ?? ?? ?? ?? "
    "48 33 C4 48 89 85 C0 02 00 00 48 8B 85 A0 03 00 00 "
    "33 FF 39 3D ?? ?? ?? ?? 41 8B D8";

constexpr char kAobOnActionChange[] =
    "48 89 5C 24 10 4C 89 4C 24 20 55 56 57 41 54 41 55 41 56 41 57 "
    "48 83 EC 20 48 8B 69 28 45 33 C9 4D 8B F8 4C 8B EA 48 8B D9 "
    "48 85 ED 0F 84 ?? ?? ?? ??";

constexpr char kAobQueueHit[] =
    "48 89 5C 24 08 48 89 6C 24 10 48 89 74 24 18 57 48 83 EC 20 "
    "49 8B F9 49 8B F0 48 8B EA 48 8B D9 E8 ?? ?? ?? ?? "
    "84 C0 74 33 44 8B 8B 10 59 00 00 41 83 F9 32 73 22 49 69";

constexpr char kAobActorTeleportPos[] =
    "48 89 5C 24 08 48 89 6C 24 10 48 89 74 24 18 57 48 83 EC 30 "
    "41 8A E8 48 8B FA 48 8B D9 E8 ?? ?? ?? ?? "
    "48 8B B3 B0 03 00 00 48 85 F6 74 46 48 8B 76 30 48 85 F6 74 3D "
    "48 8B D7 48 8B CE E8";

constexpr char kAobActorSyncRot[] =
    "40 53 48 83 EC 20 48 8B 99 B0 03 00 00 33 C0 48 85 DB 74 2F "
    "48 8B 4B 50 48 85 C9 74 26 89 81 A4 15 00 00 89 81 ?? 1A 00 00 "
    "89 81 ?? 1A 00 00 C6";

constexpr char kAobWorldRaycast[] =
    "48 83 EC 48 48 8B 84 24 80 00 00 00 48 89 44 24 38 "
    "8A 44 24 78 88 44 24 30 48 8B 44 24 70 48 89 44 24 28 "
    "4C 89 4C 24 20 4D 8B C8 4C 8B C2 48 8B D1 "
    "48 8B 0D ?? ?? ?? ?? E8 ?? ?? ?? ?? 48 83 C4 48 C3";

constexpr char kAobGetLocalizedText[] =
    "44 8B C1 48 8B 0D ?? ?? ?? ?? 8B 91 9C 1D 00 00 E9 ?? ?? ?? ??";

constexpr char kAobGlobalResMgr[] =
    "48 8B 0D ?? ?? ?? ?? 48 8B D3 E8 ?? ?? ?? ?? "
    "48 8B 0D ?? ?? ?? ?? 48 85 C9 74 16 48 81 C1 A8";

constexpr char kAobLookupG1AInBank[] =
    "4C 8B 49 60 44 8B DA 33 C9 4D 85 C9 74 31 "
    "4D 8B 49 28 4D 85 C9 74 28 45 8B 51 0C 44 8B C1 45 85 D2 74 1C";

constexpr char kAobTmgGetClip[] =
    "40 53 48 83 EC 20 48 8B D9 41 83 C8 FF 48 8B 49 08 "
    "E8 1E 00 00 00 83 F8 FF 75 08 33 C0 48 83 C4 20 5B C3 48 8B 0B 8B D0";

constexpr char kAobAcquireBundle[] =
    "48 89 5C 24 18 48 89 54 24 10 56 57 41 56 48 83 EC 30 "
    "48 8B F1 49 8B D8 48 83 C1 20 48 8B FA E8 ?? ?? ?? ??";

constexpr char kAobReleaseBundle[] =
    "48 89 5C 24 20 48 89 54 24 10 55 56 57 41 56 41 57 48 8B EC 48 83 EC 40 "
    "48 8B F1 4C 8B FA 48 83 C1 20 33 FF E8 ?? ?? ?? ??";

constexpr char kAobGetLoadCtx[] =
    "48 8B 05 ?? ?? ?? ?? 48 85 C0 74 08 48 8B 80 38 96 3F 00 C3 C3";

constexpr char kAobLookupF0Row[] =
    "4C 8B DC 49 89 5B 08 57 48 83 EC 40 81 FA FE FF 00 00 77 6B 49 83 63 18 00 48 8D B9 78 01 00 00";

constexpr uint8_t kUnlockPrologue[14] = {
    0x4C, 0x8B, 0x19, 0x44, 0x0F, 0xB7, 0xD2, 0x33, 0xC9, 0x66, 0x89, 0x54, 0x24, 0x10
};
constexpr uint8_t kLearnedAndLevelPrologue[14] = {
    0x4C, 0x8B, 0x09, 0x45, 0x33, 0xDB, 0x41, 0x8B, 0xCB, 0x66, 0x89, 0x54, 0x24, 0x10
};
constexpr uint8_t kMasterSpawnPrologue[15] = {
    0x48, 0x8B, 0xC4, 0x55, 0x53, 0x56, 0x57,
    0x41, 0x54, 0x41, 0x55, 0x41, 0x56, 0x41, 0x57
};
constexpr uint8_t kOnActionChangePrologue[15] = {
    0x48, 0x89, 0x5C, 0x24, 0x10, 0x4C, 0x89, 0x4C, 0x24, 0x20, 0x55, 0x56, 0x57, 0x41, 0x54
};
constexpr uint8_t kQueueHitPrologue[15] = {
    0x48, 0x89, 0x5C, 0x24, 0x08, 0x48, 0x89, 0x6C, 0x24, 0x10, 0x48, 0x89, 0x74, 0x24, 0x18
};
constexpr uint8_t kLookupG1APrologue[14] = {
    0x4C, 0x8B, 0x49, 0x60, 0x44, 0x8B, 0xDA, 0x33, 0xC9, 0x4D, 0x85, 0xC9, 0x74, 0x31
};
constexpr uint8_t kTmgGetClipPrologue[17] = {
    0x40, 0x53, 0x48, 0x83, 0xEC, 0x20, 0x48, 0x8B, 0xD9,
    0x41, 0x83, 0xC8, 0xFF, 0x48, 0x8B, 0x49, 0x08
};

struct SkillTargets {
    void* fn_IsSkillUnlocked;
    void* fn_HasSkillLearned;
    void* fn_GetSkillLevel;
    void* fn_MasterSpawnEffect;
    void* fn_OnActionChange;
    void* fn_QueueHit;
    void* fn_ActorTeleportPos;
    void* fn_ActorSyncRot;
    void* fn_WorldRaycast;
    void* fn_GetLocalizedText;
    void* fn_LookupG1AInBank;
    void* fn_TmgGetClip;
    void* fn_AcquireBundle;
    void* fn_ReleaseBundle;
    void* fn_GetLoadCtx;
    void* fn_LookupF0Row;
};

struct ThrustRows {
    uint8_t buffer[kTransRowSize];
    uint8_t action[kTransRowSize];
};

// The game's transition, attack, C4 and SkillText tables retain these addresses across watcher ticks.
alignas(16) uint8_t g_ExtendedC4Buf[8 + kExtendedParamCapacity * kC4RowStride];
alignas(16) uint8_t g_ExtendedSkillTextHeaderBuf[8 + kExtendedParamCapacity * kSkillTextEntrySize];
uint64_t g_ExtendedSkillTextPtrs[kExtendedParamCapacity];
alignas(16) uint8_t g_ShihogiriLBXRow[kTransRowSize];
alignas(16) uint8_t g_GodaiRouterRow[kTransRowSize];
alignas(16) ThrustRows g_Tsubame2Rows, g_Tsubame1Rows;
alignas(16) uint8_t g_FastSheatheRows[kFastSheatheCount][kTransRowSize];
alignas(16) uint8_t g_DragonFlashQuickLBXRow[kTransRowSize];
alignas(16) uint8_t g_DragonFlashAtkRow[kAttackRowSize];
alignas(16) uint8_t g_DragonFlashOnHitRow[kTransRowSize];
alignas(16) uint8_t g_DragonFlashMissRow[kTransRowSize];
alignas(16) uint8_t g_DragonFlashSlashD20[kD20Size];
alignas(16) uint8_t g_DragonFlashSlashAtkRows[5][kAttackRowSize];
alignas(16) uint8_t g_GodaiRintenD20[kD20Size];
alignas(16) uint8_t g_GodaiRintenAtkRows[kGodaiMaxAttackRows][kAttackRowSize];
alignas(16) uint8_t g_AshinaD20[kD20Size];
alignas(16) uint8_t g_AshinaAtkRows[3][kAttackRowSize];
alignas(16) uint8_t g_AshinaHoldYRow[kTransRowSize];
alignas(16) uint8_t g_PurpleThunderLBYRow[kTransRowSize];
alignas(16) uint8_t g_PurpleThunderKuniD20[kD20Size];
alignas(16) uint8_t g_PurpleThunderKuniAtkRows[kPurpleThunderKuniAtkCount][kAttackRowSize];
alignas(16) uint8_t g_PurpleThunderKuniTrRows[128][kTransRowSize];
alignas(16) uint8_t g_SawagiriLBYRow[kTransRowSize];
alignas(16) uint8_t g_SawagiriDashD20[kD20Size];
alignas(16) uint8_t g_SawagiriDashAtkRows[3][kAttackRowSize];
alignas(16) uint8_t g_SawagiriDashCtrlRow[kTransRowSize];
alignas(16) uint8_t g_SawagiriDashHitRow[kTransRowSize];
alignas(16) uint8_t g_SawagiriDashMissRow[kTransRowSize];
alignas(16) uint8_t g_SawagiriSheatheD20[kD20Size];
alignas(16) uint8_t g_SawagiriSheatheAtkRows[2][kAttackRowSize];
uint64_t g_LBXRouterPtrs[2][128];
uint64_t g_LBYRouterPtrs[2][128];
uint64_t g_HoldYRouterPtrs[2][128];
uint64_t g_QuickLBXRouterPtrs[128];
uint64_t g_Tsubame2Ptrs[256];
uint64_t g_Tsubame1Ptrs[256];
uint64_t g_FastSheathePtrs[kFastSheatheCount][128];
uint64_t g_DragonFlashAtkPtrs[1];
uint64_t g_DragonFlashDashPtrs[256];
uint64_t g_DragonFlashSlashAtkPtrs[5];
uint64_t g_GodaiRintenAtkPtrs[kGodaiMaxAttackRows];
uint64_t g_AshinaAtkPtrs[3];
uint64_t g_PurpleThunderKuniAtkPtrs[kPurpleThunderKuniAtkCount];
uint64_t g_PurpleThunderKuniTrPtrs[128];
uint64_t g_SawagiriDashAtkPtrs[3];
uint64_t g_SawagiriDashTrPtrs[128];
uint64_t g_SawagiriSheatheAtkPtrs[2];

static bool LoadConfig(const std::wstring& path) {
    std::ifstream ini(path.c_str());
    if (!ini) return false;

    // The core parser calls the public TargetActionId setting TargetAction.
    std::ostringstream normalized;
    std::string line;
    while (std::getline(ini, line)) {
        const auto eq = line.find('=');
        if (eq != std::string::npos &&
            _stricmp(detail::TrimIniToken(line.substr(0, eq)).c_str(), "TargetActionId") == 0) {
            line.replace(0, eq, "TargetAction");
        }
        normalized << line << '\n';
    }
    if (ini.bad()) return false;
    g_cfg = ParseIniConfig(normalized.str());
    return true;
}

static void LogConfig(std::ostream& log, bool loaded) {
    log << "KatanaCustomSkills starting ("
        << (loaded ? "KatanaCustomSkills.ini" : "using defaults") << ")\n"
        << "[Shihogiri] Enabled=" << g_cfg.shihogiriEnabled
        << " CommandSlot=0x" << std::hex << std::uppercase << g_cfg.shihogiriCommandSlot << std::dec
        << " AllowHighStance=" << g_cfg.allowHighStance
        << " AllowMidStance=" << g_cfg.allowMidStance
        << " AllowLowStance=" << g_cfg.allowLowStance
        << " TargetActionId=0x" << std::hex << std::uppercase << g_cfg.shihogiriTargetAction
        << std::dec << " FixTakumiDamage=" << g_cfg.fixTakumiDamage
        << "\n[GiantThrust] Enabled=" << g_cfg.giantThrustEnabled
        << " EnableOnTsubame2=" << g_cfg.enableOnTsubame2
        << " EnableOnTsubame1=" << g_cfg.enableOnTsubame1
        << " TargetActionId=0x" << std::hex << g_cfg.giantThrustAction << std::dec
        << " StartFrame=" << g_cfg.giantThrustStartFrame
        << " BufferStartFrame=" << g_cfg.bufferStartFrame
        << " CancelStartFrame=" << g_cfg.cancelStartFrame
        << " RequireYashaUnlocked=" << g_cfg.requireYashaUnlocked
        << "\n[TenpuFast] Enabled=" << g_cfg.tenpuFastEnabled
        << " FinalWaveRadiusMeters=" << g_cfg.tenpuFinalWaveRadiusMeters
        << " StartupSpeedPct=" << g_cfg.tenpuStartupSpeedPct
        << " EntryStartFrame=" << g_cfg.tenpuEntryStartFrame
        << " InstantKiPulseCast=" << g_cfg.tenpuInstantKiPulseCast
        << " SyncVisualVfxScale=" << g_cfg.tenpuSyncVisualVfxScale
        << "\n[DragonFlash] Enabled=" << g_cfg.dragonFlashEnabled
        << " Stances=(" << g_cfg.dragonFlashAllowHighStance << ","
        << g_cfg.dragonFlashAllowMidStance << "," << g_cfg.dragonFlashAllowLowStance << ")"
        << " AutoUnlock=" << g_cfg.dragonFlashAutoUnlock
        << " DashStartFrame=" << g_cfg.dragonFlashDashStartFrame
        << " DashSpeedPct=" << g_cfg.dragonFlashDashSpeedPct
        << " DashHitRadiusCm=" << g_cfg.dragonFlashDashHitRadiusCm
        << " SlashStartFrame=" << g_cfg.dragonFlashSlashStartFrame
        << " TeleportOnHit=" << g_cfg.dragonFlashTeleportOnHit
        << " BehindDistanceMeters=" << g_cfg.dragonFlashBehindDistMeters
        << " SlashRadiusMeters=" << g_cfg.dragonFlashSlashRadiusMeters
        << " SyncVfxScale=" << g_cfg.dragonFlashSyncVfxScale
        << " ExtraSlashVfxPerWave=" << g_cfg.dragonFlashExtraVfxPerWave
        << "\n[AshinaIchimonji] Enabled=" << g_cfg.ashinaIchimonjiEnabled
        << " Stances=(" << g_cfg.ashinaAllowHighStance << ","
        << g_cfg.ashinaAllowMidStance << "," << g_cfg.ashinaAllowLowStance << ")"
        << " AutoUnlock=" << g_cfg.ashinaAutoUnlock
        << " Hit1=(" << g_cfg.ashinaHit1HpMv << "," << g_cfg.ashinaHit1KiMv << ")"
        << " Hit2=(" << g_cfg.ashinaHit2HpMv << "," << g_cfg.ashinaHit2KiMv << ")"
        << "\n[GodaiRinten] Enabled=" << g_cfg.godaiRintenEnabled
        << " CommandSlot=0x" << std::hex << std::uppercase << g_cfg.godaiRintenCommandSlot << std::dec
        << " Stances=(" << g_cfg.godaiAllowHighStance << ","
        << g_cfg.godaiAllowMidStance << "," << g_cfg.godaiAllowLowStance << ")"
        << " AutoUnlock=" << g_cfg.godaiAutoUnlock
        << " EntryStartFrame=" << g_cfg.godaiEntryStartFrame
        << " StartupSpeedPct=" << g_cfg.godaiStartupSpeedPct
        << "\n[PurpleThunder] Enabled=" << g_cfg.purpleThunderEnabled
        << " Stances=(" << g_cfg.purpleThunderAllowHighStance << ","
        << g_cfg.purpleThunderAllowMidStance << "," << g_cfg.purpleThunderAllowLowStance << ")"
        << " AutoUnlock=" << g_cfg.purpleThunderAutoUnlock
        << " SpinStartFrame=" << g_cfg.purpleThunderSpinStartFrame
        << " SpinSpeedPct=" << g_cfg.purpleThunderSpinSpeedPct
        << " LightningWindupSpeedPct=" << g_cfg.purpleThunderLightningWindupSpeedPct
        << " LightningRadiusMeters=" << g_cfg.purpleThunderLightningRadiusMeters
        << " BoltMV=(" << g_cfg.purpleThunderBoltHpMv << "," << g_cfg.purpleThunderBoltKiMv << ")"
        << "\n[SawagiriDash] Enabled=" << g_cfg.sawagiriDashEnabled
        << " Stances=(" << g_cfg.sawagiriAllowHighStance << ","
        << g_cfg.sawagiriAllowMidStance << "," << g_cfg.sawagiriAllowLowStance << ")"
        << " AutoUnlock=" << g_cfg.sawagiriAutoUnlock
        << " DashSpeedPct=" << g_cfg.sawagiriDashSpeedPct
        << " HitRadiusCm=" << g_cfg.sawagiriHitRadiusCm
        << " FinishRadiusCm=" << g_cfg.sawagiriFinishRadiusCm
        << " DashMV=(" << g_cfg.sawagiriDashHpMv << "," << g_cfg.sawagiriDashKiMv << ")"
        << " FinishMV=(" << g_cfg.sawagiriFinish1HpMv << "+" << g_cfg.sawagiriFinish2HpMv
        << " HP, " << g_cfg.sawagiriFinish1KiMv << "+" << g_cfg.sawagiriFinish2KiMv << " Ki)"
        << std::endl;
}

// Keep all SEH frames free of objects that need C++ unwinding.
static bool SafeGetTextSection(HMODULE module, const uint8_t** textBase, size_t* textSize) {
    if (!module) return false;
    __try {
        const auto* base = reinterpret_cast<const uint8_t*>(module);
        const auto* dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(base);
        if (dos->e_magic != IMAGE_DOS_SIGNATURE || dos->e_lfanew <= 0) return false;
        const auto* nt = reinterpret_cast<const IMAGE_NT_HEADERS64*>(base + dos->e_lfanew);
        if (nt->Signature != IMAGE_NT_SIGNATURE ||
            nt->OptionalHeader.Magic != IMAGE_NT_OPTIONAL_HDR64_MAGIC) return false;

        const auto* section = IMAGE_FIRST_SECTION(nt);
        for (unsigned i = 0; i < nt->FileHeader.NumberOfSections; ++i, ++section) {
            if (std::memcmp(section->Name, ".text\0\0", IMAGE_SIZEOF_SHORT_NAME) != 0) continue;
            const DWORD rva = section->VirtualAddress;
            const DWORD size = section->Misc.VirtualSize;
            const DWORD imageSize = nt->OptionalHeader.SizeOfImage;
            if (!size || rva >= imageSize || size > imageSize - rva) return false;
            *textBase = base + rva;
            *textSize = size;
            return true;
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
    return false;
}

static const uint8_t* FindGetLoadCtxFn(const uint8_t* textBase, size_t textSize) {
    AobPattern pat;
    if (!ParseAobPattern(kAobGetLoadCtx, pat)) return nullptr;
    const auto matches = FindAllAob(textBase, textSize, pat);
    if (matches.empty()) return nullptr;
    const uintptr_t expectedTarget =
        DecodeRipRel32(matches[0] + 7, detail::ReadField<int32_t>(matches[0] + 3));
    if (!expectedTarget) return nullptr;
    for (size_t i = 1; i < matches.size(); ++i) {
        const uintptr_t target =
            DecodeRipRel32(matches[i] + 7, detail::ReadField<int32_t>(matches[i] + 3));
        if (target != expectedTarget) return nullptr;
    }
    return matches[0];
}

static size_t SafeAobMatchCount(const uint8_t* textBase, size_t textSize, const char* pattern) {
    size_t count = 0;
    __try {
        FindUniqueAob(textBase, textSize, pattern, &count);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return SIZE_MAX;
    }
    return count;
}

static void LogHookFailure(std::ostream& log, const char* name, const void* target, const char* expected) {
    if (!target) return;
    char bytes[49]{};
    __try {
        for (size_t i = 0; i < 16; ++i)
            std::snprintf(bytes + i * 3, 4, "%02X ", static_cast<const uint8_t*>(target)[i]);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        bytes[0] = 0;
    }
    log << "[Prologue] name=" << name << " actual=[" << (bytes[0] ? bytes : "unreadable")
        << "] expected=[";
    log.write(expected, 47) << "]" << std::endl;
}

static bool SafeScanForTargets(const uint8_t* textBase, size_t textSize, SkillTargets* targets) {
    __try {
        const auto* param = FindUniqueAob(textBase, textSize, kAobParamMgr);
        if (!param) return false;
        const auto* unlock = FindUniqueAob(textBase, textSize, kAobUnlockMgrRef);
        const auto* learned = FindUniqueAob(textBase, textSize, kAobHasSkillLearned);
        const auto* level = FindUniqueAob(textBase, textSize, kAobGetSkillLevel);
        const auto* actor = FindUniqueAob(textBase, textSize, kAobActorMgr);
        if (!unlock || !learned || !level || !actor) return false;

        g_ParamMgrPtrAddr = DecodeRipRel32(param + 7, detail::ReadField<int32_t>(param + 3));
        g_ActorMgrPtrAddr = DecodeRipRel32(actor + 11, detail::ReadField<int32_t>(actor + 7));
        targets->fn_IsSkillUnlocked = reinterpret_cast<void*>(
            DecodeRipRel32(unlock + 16, detail::ReadField<int32_t>(unlock + 12)));
        targets->fn_HasSkillLearned = const_cast<uint8_t*>(learned);
        targets->fn_GetSkillLevel = const_cast<uint8_t*>(level);
        // Optional runtime hook targets; never block core signatures if unmatched.
        const auto* masterSpawn = FindUniqueAob(textBase, textSize, kAobMasterSpawnEffect);
        const auto* onActionChange = FindUniqueAob(textBase, textSize, kAobOnActionChange);
        const auto* queueHit = FindUniqueAob(textBase, textSize, kAobQueueHit);
        const auto* teleportPos = FindUniqueAob(textBase, textSize, kAobActorTeleportPos);
        const auto* syncRot = FindUniqueAob(textBase, textSize, kAobActorSyncRot);
        const auto* worldRaycast = FindUniqueAob(textBase, textSize, kAobWorldRaycast);
        const auto* getLocText = FindUniqueAob(textBase, textSize, kAobGetLocalizedText);
        const auto* globalRes = FindUniqueAob(textBase, textSize, kAobGlobalResMgr);
        const auto* lookupG1A = FindUniqueAob(textBase, textSize, kAobLookupG1AInBank);
        const auto* tmgGetClip = FindUniqueAob(textBase, textSize, kAobTmgGetClip);
        const auto* acquireBundle = FindUniqueAob(textBase, textSize, kAobAcquireBundle);
        const auto* releaseBundle = FindUniqueAob(textBase, textSize, kAobReleaseBundle);
        const auto* getLoadCtx = FindGetLoadCtxFn(textBase, textSize);
        const auto* lookupF0Row = FindUniqueAob(textBase, textSize, kAobLookupF0Row);
        if (globalRes) {
            g_GlobalResMgrPtrAddr =
                DecodeRipRel32(globalRes + 7, detail::ReadField<int32_t>(globalRes + 3));
        }
        targets->fn_MasterSpawnEffect = const_cast<uint8_t*>(masterSpawn);
        targets->fn_OnActionChange = const_cast<uint8_t*>(onActionChange);
        targets->fn_QueueHit = const_cast<uint8_t*>(queueHit);
        targets->fn_ActorTeleportPos = const_cast<uint8_t*>(teleportPos);
        targets->fn_ActorSyncRot = const_cast<uint8_t*>(syncRot);
        targets->fn_WorldRaycast = const_cast<uint8_t*>(worldRaycast);
        targets->fn_GetLocalizedText = const_cast<uint8_t*>(getLocText);
        targets->fn_LookupG1AInBank = const_cast<uint8_t*>(lookupG1A);
        targets->fn_TmgGetClip = const_cast<uint8_t*>(tmgGetClip);
        targets->fn_AcquireBundle = const_cast<uint8_t*>(acquireBundle);
        targets->fn_ReleaseBundle = const_cast<uint8_t*>(releaseBundle);
        targets->fn_GetLoadCtx = const_cast<uint8_t*>(getLoadCtx);
        targets->fn_LookupF0Row = const_cast<uint8_t*>(lookupF0Row);
        return g_ParamMgrPtrAddr && g_ActorMgrPtrAddr && targets->fn_IsSkillUnlocked;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        // The executable may still have unreadable pages during startup.
        return false;
    }
}

struct SkillHook {
    TrampolineHook14 hook;
    std::atomic<void*> original{nullptr};
};

SkillHook g_unlock, g_learned, g_level, g_masterSpawnEffect, g_onActionChange, g_queueHit,
          g_getLocalizedText, g_lookupG1A, g_tmgGetClip;
using SkillCheckFn = bool (__fastcall*)(void*, uint16_t);
using SkillLevelFn = uint16_t (__fastcall*)(void*, uint16_t);
using MasterSpawnEffectFn = void* (__fastcall*)(
    void* mgr, uint32_t* outHandle, uint32_t effectId,
    const float* worldMat4x4, const uint8_t* attachParams,
    void* ownerActor, void* extra);
using OnActionChangeFn = void (__fastcall*)(void* comp, void* newF0, void* oldF0, void* extra);
using QueueHitFn = bool (__fastcall*)(void* hitMgr, void* dmgCtx, void* defenderActor, void* extra);
using ActorTeleportPosFn = void (__fastcall*)(void* actor, const float worldPos[4], bool skipReset);
using ActorSyncRotFn = void (__fastcall*)(void* actor);
using WorldRaycastFn = void* (__fastcall*)(
    const float* rayStart, const float* rayEnd,
    float* outHitPos, float* outHitNormal,
    uint64_t collisionMask, uint8_t checkFlag, void* extraFilter);
using GetLocalizedTextExFn = const wchar_t* (__fastcall*)(void* textDb, uint32_t langId, uint32_t textId);
using TmgGetClipFn = void* (__fastcall*)(void* tmgHolder, uint32_t animId);
using AcquireBundleFn = void* (__fastcall*)(void* grm, uint64_t resKey, void* loadCtx);
using ReleaseBundleFn = void (__fastcall*)(void* grm, uint64_t resKey);
using GetLoadCtxFn = void* (__fastcall*)(void);
using LookupF0RowFn = const uint8_t* (__fastcall*)(void* actionComp, uint32_t actionId);

std::atomic<ActorTeleportPosFn> g_fnActorTeleportPos{nullptr};
std::atomic<ActorSyncRotFn> g_fnActorSyncRot{nullptr};
std::atomic<WorldRaycastFn> g_fnWorldRaycast{nullptr};
std::atomic<AcquireBundleFn> g_fnAcquireBundle{nullptr};
std::atomic<ReleaseBundleFn> g_fnReleaseBundle{nullptr};
std::atomic<GetLoadCtxFn> g_fnGetLoadCtx{nullptr};
std::atomic<LookupF0RowFn> g_fnLookupF0Row{nullptr};
std::atomic<uintptr_t> g_TextDbPtrAddr{0};
std::atomic<GetLocalizedTextExFn> g_fnGetLocalizedTextEx{nullptr};
std::atomic<void*> g_dragonFlashHitTarget{nullptr};
std::atomic<uint64_t> g_dragonFlashHitTick{0};
std::atomic<const void*> g_KatanaG1ABank{nullptr};
std::atomic<const void*> g_DualSwG1ABank{nullptr};
std::atomic<void*> g_KatanaTmgHolder{nullptr};
std::atomic<void*> g_DualSwTmgHolder{nullptr};
std::atomic<uint8_t*> g_DualSwMoveset{nullptr};
std::atomic<uint32_t> g_GodaiAnimId{0};
std::atomic<uint32_t> g_GodaiG1aHash{0};
std::atomic<bool> g_GodaiAssetsReady{false};
std::atomic<const uint8_t*> g_GodaiPatchedDualSwMs{nullptr};
struct BundleAcquireState {
    std::atomic<bool> acquiredByUs{false};
    std::atomic<uint32_t> attempts{0};
    std::atomic<uint64_t> lastTick{0};
    std::atomic<void*> bundlePtr{nullptr};
    std::atomic<uint32_t> logState{0}; // 0=idle, 1=resident, 2=requested, 3=failed
};
BundleAcquireState g_KuniAcq, g_DualSwAcq;
std::atomic<const void*> g_KuniG1ABank{nullptr};
std::atomic<void*> g_KuniTmgHolder{nullptr};
std::atomic<uint8_t*> g_KuniMoveset{nullptr};
std::atomic<uint32_t> g_KuniG1aHash{0};
std::atomic<bool> g_KuniAssetsReady{false};
std::atomic<const uint8_t*> g_KuniPatchedMs{nullptr};

constexpr wchar_t kDragonFlashNameW[] = L"\u9F99\u95EA";
constexpr wchar_t kDragonFlashDescW[] =
    L"\u6781\u901F\u5411\u524D\u7A81\u8FDB\u7834\u7A81\u3002"
    L"\u547D\u4E2D\u654C\u4EBA\u540E\u77AC\u79FB\u81F3\u654C\u4EBA\u80CC\u540E"
    L"\u5E76\u9762\u5411\u654C\u4EBA\u540E\u80CC\u91CA\u653E\u5927\u8303\u56F4"
    L"\u65A9\u9489\u622A\u94C1\u4E94\u8FDE\u65A9\uFF1B\u672A\u547D\u4E2D\u5219\u539F\u5730\u91CA\u653E\u3002";
constexpr wchar_t kGodaiNameW[] = L"\u4E94\u5927\u8F6E\u8F6C";
constexpr wchar_t kGodaiDescW[] =
    L"\u4EE5\u592A\u5200\u65BD\u5C55\u53CC\u5200\u6B66\u6280\u300C\u4E94\u5927\u8F6E\u8F6C\u300D"
    L"\uFF0C\u8FDE\u7EED\u65CB\u8F6C\u65A9\u51FB\u5E76\u5370\u53D1\u4E94\u884C\u5C5E\u6027\u653B\u52BF\u3002";

constexpr wchar_t kAshinaNameW[] = L"\u82C7\u540D\u6D41 - \u4E00\u5B57\u65A9";
constexpr wchar_t kAshinaDescW[] =
    L"\u72EC\u7ACB\u65BD\u5C55\u4E0A\u6311\u4E0E\u91CD\u5288\u7684\u8FDE\u51FB\u6B66\u6280\uFF0C"
    L"\u5A01\u529B\u4E0E\u7422\u6280\u52A0\u6210\u6BD4\u80A9\u65E0\u60F3\u5251\uFF0C"
    L"\u4E0D\u5F71\u54CD\u539F\u7248\u6697\u5F71\u5251\u6D3E\u751F\u6697\u5F71\u6717\u6708\u3002";

constexpr wchar_t kPurpleThunderNameW[] = L"\u7D2B\u96F7\u603B\u5377";
constexpr wchar_t kPurpleThunderDescW[] =
    L"\u65BD\u5C55\u5FB7\u5DDD\u56FD\u677E\u7EDD\u6280\u300C\u7D2B\u96F7\u603B\u5377\u300D\uFF1A"
    L"\u4EE5\u539F\u7248\u52A8\u4F5C\u5411\u56DB\u5468\u4E09\u8FDE\u6325\u780D\u5E76\u5728\u5730\u9762"
    L"\u5524\u8D77\u7D2B\u96F7\u88C2\u7EB9\uFF0C\u968F\u540E\u6012\u543C\u5F15\u52A8\u7D2B\u8272\u843D"
    L"\u96F7\u8F70\u51FB\u5468\u56F4\u654C\u4EBA\u3002";

constexpr wchar_t kSawagiriNameW[] = L"\u77AC\u6B65\u00B7\u6CFD\u96FE";
constexpr wchar_t kSawagiriDescW[] =
    L"\u76F4\u63A5\u65BD\u5C55\u79D8\u5251\u00B7\u6CFD\u96FE\u7684\u671D\u524D\u75BE\u6B65\u62D4\u5200\u6BB5\uFF1A"
    L"\u7A7A\u6325\u4EC5\u5411\u524D\u75BE\u6B65\u4F4D\u79FB\u4F9B\u8D76\u8DEF\uFF0C\u4E0D\u89E6\u53D1\u6536\u5200\uFF1B"
    L"\u4F4D\u79FB\u9014\u4E2D\u547D\u4E2D\u654C\u4EBA\u540E\u8FFD\u52A0\u5EF6\u8FDF\u65A9\u51FB\u4E0E\u6536\u5200\uFF0C"
    L"\u5E76\u4EC5\u5BF9\u4EBA\u5F62\u53CA\u90E8\u5206\u6301\u68B0\u5996\u602A\u65BD\u52A0\u539F\u7248\u6CFD\u96FE\u63A7\u5236\u6548\u679C\u3002";

static const wchar_t* __fastcall hk_GetLocalizedText(uint32_t textId) {
    if (textId == kCustomTextIdDragonFlashName) return kDragonFlashNameW;
    if (textId == kCustomTextIdDragonFlashDesc) return kDragonFlashDescW;
    if (textId == kCustomTextIdGodaiName) return kGodaiNameW;
    if (textId == kCustomTextIdGodaiDesc) return kGodaiDescW;
    if (textId == kCustomTextIdAshinaName) return kAshinaNameW;
    if (textId == kCustomTextIdAshinaDesc) return kAshinaDescW;
    if (textId == kCustomTextIdPurpleThunderName) return kPurpleThunderNameW;
    if (textId == kCustomTextIdPurpleThunderDesc) return kPurpleThunderDescW;
    if (textId == kCustomTextIdSawagiriName) return kSawagiriNameW;
    if (textId == kCustomTextIdSawagiriDesc) return kSawagiriDescW;
    const uintptr_t dbPtrAddr = g_TextDbPtrAddr.load(std::memory_order_acquire);
    const auto fnEx = g_fnGetLocalizedTextEx.load(std::memory_order_acquire);
    if (!dbPtrAddr || !fnEx) return L"";
    auto* db = *reinterpret_cast<uint8_t* const*>(dbPtrAddr);
    if (!db) return L"";
    return fnEx(db, detail::ReadField<uint32_t>(db + 0x1D9C), textId);
}

// Install writes the jump just before it returns the trampoline to the caller.
template <typename Fn>
static Fn Original(const SkillHook& slot) {
    void* fn;
    while (!(fn = slot.original.load(std::memory_order_acquire))) ::SwitchToThread();
    return reinterpret_cast<Fn>(fn);
}

static void* __fastcall hk_LookupG1AInBank(const void* bank, uint32_t g1aHash) {
    if (!g_shuttingDown.load(std::memory_order_acquire) &&
        !g_windowPaused.load(std::memory_order_acquire) &&
        bank == g_KatanaG1ABank.load(std::memory_order_acquire)) {
        const uint32_t godaiHash = g_GodaiG1aHash.load(std::memory_order_acquire);
        if (godaiHash && g1aHash == godaiHash) {
            const void* dsBank = g_DualSwG1ABank.load(std::memory_order_acquire);
            if (dsBank) return LookupG1AInBankPure(dsBank, g1aHash);
        }
        const uint32_t kuniHash = g_KuniG1aHash.load(std::memory_order_acquire);
        if (kuniHash && g1aHash == kuniHash) {
            const void* kuniBank = g_KuniG1ABank.load(std::memory_order_acquire);
            if (kuniBank) return LookupG1AInBankPure(kuniBank, g1aHash);
        }
    }
    return LookupG1AInBankPure(bank, g1aHash);
}

static void* __fastcall hk_TmgGetClip(void* tmgHolder, uint32_t animId) {
    if (!g_shuttingDown.load(std::memory_order_acquire) &&
        !g_windowPaused.load(std::memory_order_acquire) &&
        tmgHolder == g_KatanaTmgHolder.load(std::memory_order_acquire)) {
        if (animId == kAnimKuniPurpleThunder &&
            g_KuniAssetsReady.load(std::memory_order_acquire)) {
            void* kuniTmg = g_KuniTmgHolder.load(std::memory_order_acquire);
            if (kuniTmg) {
                return Original<TmgGetClipFn>(g_tmgGetClip)(kuniTmg, kKuniPurpleThunderSrcClipId);
            }
        }
        const uint32_t targetAnim = g_GodaiAnimId.load(std::memory_order_acquire);
        if (targetAnim && animId == targetAnim) {
            void* dsTmg = g_DualSwTmgHolder.load(std::memory_order_acquire);
            if (dsTmg) return Original<TmgGetClipFn>(g_tmgGetClip)(dsTmg, animId);
        }
    }
    return Original<TmgGetClipFn>(g_tmgGetClip)(tmgHolder, animId);
}

static bool ShouldForceUnlockSkill(uint16_t key) {
    if (g_cfg.shihogiriEnabled && key == kSkillKeyShihogiri) return true;
    if (g_cfg.ashinaIchimonjiEnabled && g_cfg.ashinaAutoUnlock && key == kSkillKeyAshinaIchimonji)
        return true;
    if (g_cfg.dragonFlashEnabled && g_cfg.dragonFlashAutoUnlock && key == kSkillKeyDragonFlash)
        return true;
    if (g_cfg.godaiRintenEnabled && g_cfg.godaiAutoUnlock && key == kSkillKeyGodaiRinten)
        return true;
    if (g_cfg.purpleThunderEnabled && g_cfg.purpleThunderAutoUnlock && key == kSkillKeyPurpleThunder)
        return true;
    if (g_cfg.sawagiriDashEnabled && g_cfg.sawagiriAutoUnlock && key == kSkillKeySawagiriDash)
        return true;
    return false;
}

static bool __fastcall hk_IsSkillUnlocked(void* mgr, uint16_t key) {
    if (ShouldForceUnlockSkill(key)) return true;
    return Original<SkillCheckFn>(g_unlock)(mgr, key);
}

static bool __fastcall hk_HasSkillLearned(void* mgr, uint16_t key) {
    if (ShouldForceUnlockSkill(key)) return true;
    return Original<SkillCheckFn>(g_learned)(mgr, key);
}

static uint16_t __fastcall hk_GetSkillLevel(void* mgr, uint16_t key) {
    if (ShouldForceUnlockSkill(key)) return 1;
    return Original<SkillLevelFn>(g_level)(mgr, key);
}

static bool SafeIsOwnedByLocalPlayer(const void* obj, const uint8_t* lp) {
    if (!obj || !lp) return false;
    if (obj == lp) return true;
    const auto* bytes = reinterpret_cast<const uint8_t*>(obj);
    const uint8_t kind = bytes[0] & 0x0Fu;
    if (kind == 3u)
        return detail::ReadField<const void*>(bytes + 0x1E0) == lp;
    if (kind == 4u)
        return detail::ReadField<const void*>(bytes + 0x2F0) == lp ||
               detail::ReadField<const void*>(bytes + 0x260) == lp;
    return false;
}

static void SafeRecordDragonFlashHit(const void* dmgCtx, void* defenderActor) {
    if (g_shuttingDown.load(std::memory_order_acquire) ||
        g_windowPaused.load(std::memory_order_acquire) ||
        !g_cfg.dragonFlashEnabled || !g_cfg.dragonFlashTeleportOnHit ||
        !g_ActorMgrPtrAddr || !dmgCtx || !defenderActor) return;
    __try {
        const auto* actorMgr = *reinterpret_cast<uint8_t* const*>(g_ActorMgrPtrAddr);
        if (!actorMgr) return;
        auto* lp = detail::ReadField<uint8_t*>(actorMgr + 0x1360);
        if (!lp || defenderActor == lp) return;

        const auto* ctxBytes = reinterpret_cast<const uint8_t*>(dmgCtx);
        const auto* attackerObj = detail::ReadField<const void*>(ctxBytes + 0x28);
        if (!SafeIsOwnedByLocalPlayer(attackerObj, lp)) return;

        // Character actors have low nibble 0 in their type tag at +0x00.
        const auto* defBytes = reinterpret_cast<const uint8_t*>(defenderActor);
        if ((defBytes[0] & 0x0Fu) != 0u) return;

        const auto* charComp = detail::ReadField<uint8_t*>(lp + 0x3B0);
        if (!charComp) return;
        const auto* subComp = detail::ReadField<uint8_t*>(charComp + 0x08);
        if (!subComp) return;
        const auto* curF0 = detail::ReadField<uint8_t*>(subComp + 0xE8);
        if (!curF0 || detail::ReadField<uint32_t>(curF0) != kActionDragonFlashDash) return;

        g_dragonFlashHitTarget.store(defenderActor, std::memory_order_release);
        g_dragonFlashHitTick.store(::GetTickCount64(), std::memory_order_release);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
    }
}

static bool SafeShouldBlockSawagiriProbe(const void* dmgCtx, void* defenderActor) {
    if (g_shuttingDown.load(std::memory_order_acquire) ||
        g_windowPaused.load(std::memory_order_acquire) ||
        !g_cfg.sawagiriDashEnabled ||
        !g_ActorMgrPtrAddr || !dmgCtx || !defenderActor) {
        return false;
    }
    __try {
        const auto* ctxBytes = reinterpret_cast<const uint8_t*>(dmgCtx);
        const auto* atkRow = detail::ReadField<const uint8_t*>(ctxBytes + 0x00);
        if (atkRow != g_SawagiriDashAtkRows[0] && atkRow != g_SawagiriDashAtkRows[1])
            return false;

        const auto* actorMgr = *reinterpret_cast<uint8_t* const*>(g_ActorMgrPtrAddr);
        if (!actorMgr) return false;
        auto* lp = detail::ReadField<uint8_t*>(actorMgr + 0x1360);
        if (!lp || defenderActor == lp) return false;

        const auto* attackerObj = detail::ReadField<const void*>(ctxBytes + 0x28);
        if (!SafeIsOwnedByLocalPlayer(attackerObj, lp)) return false;

        const auto* defBytes = reinterpret_cast<const uint8_t*>(defenderActor);
        if ((defBytes[0] & 0x0Fu) != 0u) return true;

        const auto* charComp = detail::ReadField<uint8_t*>(lp + 0x3B0);
        if (!charComp) return false;
        const auto* subComp = detail::ReadField<uint8_t*>(charComp + 0x08);
        if (!subComp) return false;
        const auto* curF0 = detail::ReadField<uint8_t*>(subComp + 0xE8);
        if (!curF0 || detail::ReadField<uint32_t>(curF0) != kActionSawagiriDash) return false;

        const auto* defCharComp = detail::ReadField<uint8_t*>(defBytes + 0x3B0);
        if (!defCharComp) return true;
        void* defActionComp = detail::ReadField<void*>(defCharComp + 0x08);
        if (!defActionComp) return true;

        const auto lookupFn = g_fnLookupF0Row.load(std::memory_order_acquire);
        if (!lookupFn) return false;
        return lookupFn(defActionComp, kActionSawagiriVictim) == nullptr;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}

static bool __fastcall hk_QueueHit(void* hitMgr, void* dmgCtx, void* defenderActor, void* extra) {
    if (SafeShouldBlockSawagiriProbe(dmgCtx, defenderActor)) return false;
    SafeRecordDragonFlashHit(dmgCtx, defenderActor);
    return Original<QueueHitFn>(g_queueHit)(hitMgr, dmgCtx, defenderActor, extra);
}

struct WorldRaycastProbeCtx {
    WorldRaycastFn fn;
    uint64_t mask;
};

static bool WorldRaycastProbe(void* userCtx,
                              const float startPos[4],
                              const float endPos[4],
                              float outHitPos[4],
                              float outHitNormal[4]) {
    const auto* ctx = reinterpret_cast<const WorldRaycastProbeCtx*>(userCtx);
    if (!ctx || !ctx->fn) return false;
    alignas(16) float s[4], e[4], hitP[4]{}, hitN[4]{};
    std::memcpy(s, startPos, sizeof(s));
    std::memcpy(e, endPos, sizeof(e));
    void* hit = ctx->fn(s, e, hitP, hitN, ctx->mask, 1u, nullptr);
    if (!hit) return false;
    if (outHitPos) std::memcpy(outHitPos, hitP, sizeof(hitP));
    if (outHitNormal) std::memcpy(outHitNormal, hitN, sizeof(hitN));
    return true;
}

static void SafeHandleDragonFlashTransition(void* comp, const void* newF0, const void* oldF0) {
    if (g_shuttingDown.load(std::memory_order_acquire) ||
        g_windowPaused.load(std::memory_order_acquire) ||
        !g_cfg.dragonFlashEnabled || !g_cfg.dragonFlashTeleportOnHit ||
        !g_ActorMgrPtrAddr || !comp) return;
    __try {
        const auto* actorMgr = *reinterpret_cast<uint8_t* const*>(g_ActorMgrPtrAddr);
        if (!actorMgr) return;
        auto* lp = detail::ReadField<uint8_t*>(actorMgr + 0x1360);
        if (!lp) return;

        const auto* compBytes = reinterpret_cast<const uint8_t*>(comp);
        if (detail::ReadField<const void*>(compBytes + 0x28) != lp) return;

        const uint32_t newId = newF0 ? detail::ReadField<uint32_t>(
            reinterpret_cast<const uint8_t*>(newF0)) : 0u;
        const uint32_t oldId = oldF0 ? detail::ReadField<uint32_t>(
            reinterpret_cast<const uint8_t*>(oldF0)) : 0u;

        if (newId == kActionDragonFlashDash) {
            g_dragonFlashHitTarget.store(nullptr, std::memory_order_release);
            return;
        }
        if (oldId != kActionDragonFlashDash) return;

        void* target = g_dragonFlashHitTarget.exchange(nullptr, std::memory_order_acq_rel);
        if (newId != kActionDragonFlashSlashes || !target || target == lp) return;

        const uint64_t hitTick = g_dragonFlashHitTick.load(std::memory_order_acquire);
        const uint64_t nowTick = ::GetTickCount64();
        if (nowTick < hitTick || (nowTick - hitTick) > 1500ull) return;

        const auto* targetBytes = reinterpret_cast<const uint8_t*>(target);
        if ((targetBytes[0] & 0x0Fu) != 0u) return;

        alignas(16) float targetPos[4];
        alignas(16) float targetFwd[4];
        alignas(16) float playerPos[4];
        std::memcpy(targetPos, targetBytes + 0x110, sizeof(targetPos));
        std::memcpy(targetFwd, targetBytes + 0x140, sizeof(targetFwd));
        std::memcpy(playerPos, lp + 0x110, sizeof(playerPos));

        alignas(16) float outPos[4];
        alignas(16) float outRight[4];
        alignas(16) float outUp[4];
        alignas(16) float outFwd[4];
        bool teleported = false;
        const float behindDistCm = g_cfg.dragonFlashBehindDistMeters * 100.0f;
        const auto raycastFn = g_fnWorldRaycast.load(std::memory_order_acquire);
        const uint32_t actorMode = detail::ReadField<uint32_t>(lp + 0x92C);
        WorldRaycastProbeCtx probeCtx{raycastFn, ComputePlayerCollisionMask(actorMode)};
        if (!ResolveSafeBehindTargetTransform(
                targetPos, targetFwd, playerPos, behindDistCm,
                raycastFn ? &WorldRaycastProbe : nullptr, &probeCtx,
                outPos, outRight, outUp, outFwd, &teleported)) {
            return;
        }

        if (teleported) {
            const auto teleportFn = g_fnActorTeleportPos.load(std::memory_order_acquire);
            if (!teleportFn) return;
            teleportFn(lp, outPos, false);
            std::memcpy(lp + 0x200, outPos, sizeof(outPos));
        }

        const float targetYaw = ComputeActorYawFromForward(outFwd);
        auto* charComp = detail::ReadField<uint8_t*>(lp + 0x3B0);
        if (charComp) {
            auto* physComp = detail::ReadField<uint8_t*>(charComp + 0x30);
            if (physComp) {
                ApplyPhysCompYaw(physComp, targetYaw);
            }
        }

        alignas(16) const float row3[4] = {0.0f, 0.0f, 0.0f, 1.0f};
        std::memcpy(lp + 0x120, outRight, sizeof(outRight));
        std::memcpy(lp + 0x130, outUp, sizeof(outUp));
        std::memcpy(lp + 0x140, outFwd, sizeof(outFwd));
        std::memcpy(lp + 0x150, row3, sizeof(row3));
        std::memcpy(lp + 0x210, outRight, sizeof(outRight));
        std::memcpy(lp + 0x220, outUp, sizeof(outUp));
        std::memcpy(lp + 0x230, outFwd, sizeof(outFwd));
        std::memcpy(lp + 0x240, row3, sizeof(row3));
        const auto syncRotFn = g_fnActorSyncRot.load(std::memory_order_acquire);
        if (syncRotFn) syncRotFn(lp);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
    }
}

static void SafeTryAcquireBundleOnGameThread(BundleAcquireState& state, uint64_t resKey,
                                             const std::atomic<bool>& assetsReady) {
    if (g_shuttingDown.load(std::memory_order_acquire) ||
        g_windowPaused.load(std::memory_order_acquire) ||
        assetsReady.load(std::memory_order_acquire) || !g_GlobalResMgrPtrAddr || !g_ActorMgrPtrAddr) return;
    const auto acquireFn = g_fnAcquireBundle.load(std::memory_order_acquire);
    const auto getLoadCtxFn = g_fnGetLoadCtx.load(std::memory_order_acquire);
    if (!acquireFn || !getLoadCtxFn) return;
    __try {
        const auto* actorMgr = *reinterpret_cast<uint8_t* const*>(g_ActorMgrPtrAddr);
        if (!actorMgr || !detail::ReadField<const void*>(actorMgr + 0x1360)) return;
        void* grm = *reinterpret_cast<void* const*>(g_GlobalResMgrPtrAddr);
        if (!grm) return;
        if (FindGlobalResBundle(grm, resKey)) {
            if (!state.acquiredByUs.load(std::memory_order_acquire))
                state.logState.store(1u, std::memory_order_release);
            return;
        }
        state.acquiredByUs.store(false, std::memory_order_release);
        state.bundlePtr.store(nullptr, std::memory_order_release);
        uint64_t last = state.lastTick.load(std::memory_order_acquire);
        const uint32_t attempts = state.attempts.load(std::memory_order_acquire);
        const uint64_t now = ::GetTickCount64();
        if (last && now - last < (attempts <= 5u ? 2000ull : 10000ull)) return;
        void* loadCtx = getLoadCtxFn();
        if (!loadCtx || !state.lastTick.compare_exchange_strong(last, now)) return;
        state.attempts.fetch_add(1u, std::memory_order_acq_rel);
        void* res = acquireFn(grm, resKey, loadCtx);
        if (res) state.attempts.store(0u, std::memory_order_release);
        state.bundlePtr.store(res, std::memory_order_release);
        state.acquiredByUs.store(res != nullptr, std::memory_order_release);
        state.logState.store(res ? 2u : 3u, std::memory_order_release);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        state.logState.store(3u, std::memory_order_release);
    }
}

static void __fastcall hk_OnActionChange(void* comp, void* newF0, void* oldF0, void* extra) {
    Original<OnActionChangeFn>(g_onActionChange)(comp, newF0, oldF0, extra);
    if (g_cfg.purpleThunderEnabled)
        SafeTryAcquireBundleOnGameThread(g_KuniAcq, kResKeyKunimatsu, g_KuniAssetsReady);
    if (g_cfg.godaiRintenEnabled)
        SafeTryAcquireBundleOnGameThread(g_DualSwAcq, kResKeyDualSwords, g_GodaiAssetsReady);
    SafeHandleDragonFlashTransition(comp, newF0, oldF0);
}

enum class ExtraVfxMode : uint8_t {
    None = 0,
    DragonFlashStorm
};

struct ActiveVfxContext {
    float scale = 1.0f;
    ExtraVfxMode extraMode = ExtraVfxMode::None;
    uint32_t waveIndex = 0;
    float actorRight[4] = {1.0f, 0.0f, 0.0f, 0.0f};
    float actorUp[4] = {0.0f, 1.0f, 0.0f, 0.0f};
    float actorFwd[4] = {0.0f, 0.0f, 1.0f, 0.0f};
};

static void SafeGetActiveVfxContext(const void* ownerActor, uint32_t effectId,
                                    ActiveVfxContext* outCtx) {
    if (g_shuttingDown.load(std::memory_order_acquire) ||
        g_windowPaused.load(std::memory_order_acquire) || !outCtx || !g_ActorMgrPtrAddr) return;
    __try {
        const auto* actorMgr = *reinterpret_cast<uint8_t* const*>(g_ActorMgrPtrAddr);
        if (!actorMgr) return;
        const auto* lp = detail::ReadField<uint8_t*>(actorMgr + 0x1360);
        if (!lp) return;
        if (ownerActor != nullptr && !SafeIsOwnedByLocalPlayer(ownerActor, lp))
            return;
        const auto* charComp = detail::ReadField<uint8_t*>(lp + 0x3B0);
        if (!charComp) return;
        const auto* subComp = detail::ReadField<uint8_t*>(charComp + 0x08);
        if (!subComp) return;
        const auto* curF0 = detail::ReadField<uint8_t*>(subComp + 0xE8);
        if (!curF0) return;
        const uint32_t curAction = detail::ReadField<uint32_t>(curF0);
        const float curFrame = detail::ReadField<float>(subComp + 0x60);

        if (curAction != kActionDragonFlashSlashes || curFrame < 100.0f) {
            g_dragonFlashVfxWave.store(0u, std::memory_order_relaxed);
        }

        if (curAction == kActionTenpu && g_cfg.tenpuFastEnabled && g_cfg.tenpuSyncVisualVfxScale &&
            curFrame >= 98.0f && curFrame <= 150.0f) {
            outCtx->scale = ComputeTenpuWaveScale(g_cfg);
            return;
        }
        if (curAction == kActionDragonFlashSlashes && g_cfg.dragonFlashEnabled &&
            curFrame >= 50.0f && curFrame <= 160.0f) {
            if (effectId == kVfxIdKatanaWindSlash &&
                curFrame >= 100.0f && curFrame <= 155.0f &&
                g_cfg.dragonFlashExtraVfxPerWave > 0) {
                outCtx->scale = g_cfg.dragonFlashSyncVfxScale
                    ? ComputeDragonFlashSlashArcScale(g_cfg) : 1.0f;
                outCtx->extraMode = ExtraVfxMode::DragonFlashStorm;
                outCtx->waveIndex = g_dragonFlashVfxWave.fetch_add(1u, std::memory_order_relaxed);
                std::memcpy(outCtx->actorRight, lp + 0x120, sizeof(outCtx->actorRight));
                std::memcpy(outCtx->actorUp, lp + 0x130, sizeof(outCtx->actorUp));
                std::memcpy(outCtx->actorFwd, lp + 0x140, sizeof(outCtx->actorFwd));
            } else if (g_cfg.dragonFlashSyncVfxScale && effectId != 0x03E8u) {
                outCtx->scale = ComputeDragonFlashVfxScale(g_cfg);
            }
            return;
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {
    }
}

static void SafePrepareScaledVfxArgs(const float* worldMat4x4, const uint8_t* attachParams,
                                     float scale, float scaledMat[16],
                                     uint8_t scaledParams[kEffectAttachParamsSize],
                                     const float** outMat, const uint8_t** outParams) {
    *outMat = worldMat4x4;
    *outParams = attachParams;
    __try {
        if (attachParams) {
            ScaleEffectAttachParams(attachParams, scale, scaledParams);
            *outParams = scaledParams;
        } else if (worldMat4x4) {
            ScaleEffectMat4x4(worldMat4x4, scale, scaledMat);
            *outMat = scaledMat;
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        *outMat = worldMat4x4;
        *outParams = attachParams;
    }
}

static bool SafePrepareDragonFlashExtraVfxArgs(const float* worldMat4x4, const uint8_t* attachParams,
                                               const ActiveVfxContext& ctx,
                                               const DragonFlashSlashVfx& spec,
                                               float outMatBuf[16],
                                               uint8_t outParamsBuf[kEffectAttachParamsSize],
                                               const float** outMat, const uint8_t** outParams) {
    *outMat = worldMat4x4;
    *outParams = attachParams;
    __try {
        if (attachParams) {
            BuildDragonFlashExtraAttachParams(
                attachParams, ctx.actorRight, ctx.actorUp, ctx.actorFwd, spec, outParamsBuf);
            *outParams = outParamsBuf;
            return true;
        }
        if (worldMat4x4) {
            BuildDragonFlashExtraWorldMat(
                worldMat4x4, ctx.actorRight, ctx.actorUp, ctx.actorFwd, spec, outMatBuf);
            *outMat = outMatBuf;
            *outParams = nullptr;
            return true;
        }
        return false;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}

static void* __fastcall hk_MasterSpawnEffect(
    void* mgr, uint32_t* outHandle, uint32_t effectId,
    const float* worldMat4x4, const uint8_t* attachParams,
    void* ownerActor, void* extra) {
    static thread_local int t_spawnDepth = 0;
    alignas(16) float scaledMat[16];
    alignas(16) uint8_t scaledParams[kEffectAttachParamsSize];
    const float* useMat = worldMat4x4;
    const uint8_t* useParams = attachParams;
    ActiveVfxContext vfxCtx{};

    if (t_spawnDepth == 0) {
        SafeGetActiveVfxContext(ownerActor, effectId, &vfxCtx);
        if (std::fabs(vfxCtx.scale - 1.0f) >= 0.01f) {
            SafePrepareScaledVfxArgs(worldMat4x4, attachParams, vfxCtx.scale,
                                     scaledMat, scaledParams, &useMat, &useParams);
        }
    }

    ++t_spawnDepth;
    const auto origFn = Original<MasterSpawnEffectFn>(g_masterSpawnEffect);
    void* result = origFn(mgr, outHandle, effectId, useMat, useParams, ownerActor, extra);

    if (vfxCtx.extraMode == ExtraVfxMode::DragonFlashStorm) {
        DragonFlashSlashVfx specs[kDragonFlashMaxExtraSlashesPerWave];
        const size_t extraCnt = BuildDragonFlashExtraSlashes(
            g_cfg, vfxCtx.waveIndex, specs, kDragonFlashMaxExtraSlashesPerWave);
        for (size_t i = 0; i < extraCnt; ++i) {
            alignas(16) float extraMat[16];
            alignas(16) uint8_t extraParams[kEffectAttachParamsSize];
            const float* useExtraMat = worldMat4x4;
            const uint8_t* useExtraParams = attachParams;
            if (!SafePrepareDragonFlashExtraVfxArgs(
                    worldMat4x4, attachParams, vfxCtx, specs[i],
                    extraMat, extraParams, &useExtraMat, &useExtraParams)) {
                continue;
            }
            uint32_t extraHandle = 0;
            origFn(mgr, &extraHandle, specs[i].effectId, useExtraMat, useExtraParams,
                   ownerActor, nullptr);
        }
    }
    --t_spawnDepth;
    return result;
}

static bool SafeInstallHookEx(SkillHook* slot, void* target, void* detour,
                              const uint8_t* prologue, size_t prologueLen) {
    void* original = nullptr;
    bool installed = false;
    __try {
        installed = slot->hook.InstallEx(target, detour, prologue, prologueLen, &original);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        installed = false;
    }
    slot->original.store(installed ? original : target, std::memory_order_release);
    return installed;
}

static bool SafeInstallHook(SkillHook* slot, void* target, void* detour, const uint8_t* prologue) {
    return SafeInstallHookEx(slot, target, detour, prologue, TrampolineHook14::kMinPrologueLen);
}

static bool SafeInstallSkillHooks(const SkillTargets* targets) {
    __try {
        // Check the complete set before changing code. Install verifies each prologue again.
        if (std::memcmp(targets->fn_IsSkillUnlocked, kUnlockPrologue, 14) ||
            std::memcmp(targets->fn_HasSkillLearned, kLearnedAndLevelPrologue, 14) ||
            std::memcmp(targets->fn_GetSkillLevel, kLearnedAndLevelPrologue, 14)) return false;

        if (!SafeInstallHook(&g_unlock, targets->fn_IsSkillUnlocked,
                             reinterpret_cast<void*>(&hk_IsSkillUnlocked), kUnlockPrologue)) return false;
        if (SafeInstallHook(&g_learned, targets->fn_HasSkillLearned,
                            reinterpret_cast<void*>(&hk_HasSkillLearned), kLearnedAndLevelPrologue) &&
            SafeInstallHook(&g_level, targets->fn_GetSkillLevel,
                            reinterpret_cast<void*>(&hk_GetSkillLevel), kLearnedAndLevelPrologue)) return true;

        g_learned.hook.Uninstall();
        g_unlock.hook.Uninstall();
        return false;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}

static bool SafeInstallGetLocalizedTextHook(void* fnGetLocalizedText) {
    if (!fnGetLocalizedText) return false;
    __try {
        const auto* fn = reinterpret_cast<const uint8_t*>(fnGetLocalizedText);
        if (fn[0] != 0x44 || fn[1] != 0x8B || fn[2] != 0xC1 ||
            fn[3] != 0x48 || fn[4] != 0x8B || fn[5] != 0x0D ||
            fn[10] != 0x8B || fn[11] != 0x91 || fn[12] != 0x9C ||
            fn[13] != 0x1D || fn[14] != 0x00 || fn[15] != 0x00 || fn[16] != 0xE9) {
            return false;
        }
        const uintptr_t dbPtrAddr = DecodeRipRel32(fn + 10, detail::ReadField<int32_t>(fn + 6));
        const uintptr_t exAddr = DecodeRipRel32(fn + 21, detail::ReadField<int32_t>(fn + 17));
        if (!dbPtrAddr || !exAddr) return false;
        g_TextDbPtrAddr.store(dbPtrAddr, std::memory_order_release);
        g_fnGetLocalizedTextEx.store(reinterpret_cast<GetLocalizedTextExFn>(exAddr),
                                     std::memory_order_release);
        return SafeInstallHook(&g_getLocalizedText, fnGetLocalizedText,
                               reinterpret_cast<void*>(&hk_GetLocalizedText), nullptr);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}

// Call under SEH after validating a nonempty table. Probe each x64 page and
// the last byte of the final row, even if the action search stops early.
static void ProbeF0TablePages(const volatile uint8_t* f0Start, uint16_t f0Count) {
    constexpr size_t kPageSize = 4096;
    const size_t length = static_cast<size_t>(f0Count) * kF0RowStride;
    for (size_t i = 0; i < length; i += kPageSize) (void)f0Start[i];
    (void)f0Start[length - 1];
}

struct AssetRefreshDiag {
    const uint8_t* bundle = nullptr;
    const char* reason = nullptr;
    bool changed = false;
};

static void LogAssetFailure(std::ostream& log, const char* name, const AssetRefreshDiag& diag,
                            const char*& last) {
    const char* reason = diag.bundle ? diag.reason : nullptr;
    if (reason && (!last || std::strcmp(reason, last) != 0))
        log << "[" << name << "] reason=" << reason << std::endl;
    last = reason;
}

// Keep atomic cleanup out of the SEH landing pads. MSVC /O2 can otherwise
// direct an access violation past the inlined cleanup and its failure return.
static __declspec(noinline) bool FailGodaiAssets(AssetRefreshDiag& diag, const char* reason) {
    g_GodaiAssetsReady.store(false, std::memory_order_release);
    g_GodaiPatchedDualSwMs.store(nullptr, std::memory_order_release);
    g_GodaiAnimId.store(0u, std::memory_order_release);
    g_GodaiG1aHash.store(0u, std::memory_order_release);
    g_DualSwG1ABank.store(nullptr, std::memory_order_release);
    g_DualSwTmgHolder.store(nullptr, std::memory_order_release);
    g_DualSwMoveset.store(nullptr, std::memory_order_release);
    diag.reason = reason;
    return false;
}

static bool SafeRefreshDualSwGodaiAssets(AssetRefreshDiag& diag) {
    if (!g_GlobalResMgrPtrAddr) return false;
    __try {
        const void* grm = *reinterpret_cast<const void* const*>(g_GlobalResMgrPtrAddr);
        const bool owned = g_DualSwAcq.acquiredByUs.load(std::memory_order_acquire);
        const uint8_t* dsVal = FindGlobalResBundle(grm, kResKeyDualSwords);
        diag.bundle = dsVal;
        if (!dsVal) {
            if (owned) g_DualSwAcq.acquiredByUs.store(false, std::memory_order_release);
            return FailGodaiAssets(diag, nullptr);
        }
        if (!g_KatanaG1ABank.load(std::memory_order_acquire) ||
            !g_KatanaTmgHolder.load(std::memory_order_acquire)) {
            return FailGodaiAssets(diag, "MissingKatanaAssets");
        }

        const auto* dsObj10 = detail::ReadField<const uint8_t*>(dsVal + 0x10);
        const auto* dsObj18 = detail::ReadField<const uint8_t*>(dsVal + 0x18);
        if (!dsObj10 || !dsObj18) return FailGodaiAssets(diag, "MissingBundleObjects");

        void* dsTmg = detail::ReadField<void*>(dsObj10 + 0x468);
        auto* dsMs = detail::ReadField<uint8_t*>(dsObj18 + 0x468);
        const void* dsG1A = detail::ReadField<const void*>(dsVal + 0x2F8);
        if (!dsTmg) return FailGodaiAssets(diag, "MissingTmg");
        if (!dsMs) return FailGodaiAssets(diag, "MissingMoveset");
        if (!dsG1A) return FailGodaiAssets(diag, "MissingG1ABank");

        uint8_t* f0Start = nullptr;
        uint16_t f0Count = 0;
        if (!ValidateMovesetF0Table(dsMs, 100, 2048, &f0Start, &f0Count))
            return FailGodaiAssets(diag, "InvalidF0Table");
        ProbeF0TablePages(f0Start, f0Count);

        if (g_GodaiAssetsReady.load(std::memory_order_acquire) &&
            g_DualSwG1ABank.load(std::memory_order_acquire) == dsG1A &&
            g_DualSwTmgHolder.load(std::memory_order_acquire) == dsTmg &&
            g_DualSwMoveset.load(std::memory_order_acquire) == dsMs) {
            return true;
        }

        const uint8_t* ds63F6 = nullptr;
        for (uint16_t i = 0; i < f0Count; ++i) {
            const auto* row = f0Start + i * kF0RowStride;
            if (detail::ReadField<uint32_t>(row) == kActionDualSwGodai) {
                ds63F6 = row;
                break;
            }
        }
        if (!ds63F6) return FailGodaiAssets(diag, "MissingAction63F6");
        const auto* dsD20 = detail::ReadField<const uint8_t*>(ds63F6 + 0x20);
        if (!dsD20) return FailGodaiAssets(diag, "MissingD20");
        const uint32_t animId = detail::ReadField<uint32_t>(dsD20 + 0x20);
        const uint32_t g1aHash = detail::ReadField<uint32_t>(dsD20 + 0xF0);
        if (!animId) return FailGodaiAssets(diag, "MissingAnimId");
        if (!g1aHash) return FailGodaiAssets(diag, "MissingG1AHash");
        if (!LookupG1AInBankPure(dsG1A, g1aHash)) return FailGodaiAssets(diag, "G1ALookupFailed");

        g_DualSwG1ABank.store(dsG1A, std::memory_order_release);
        g_DualSwTmgHolder.store(dsTmg, std::memory_order_release);
        g_DualSwMoveset.store(dsMs, std::memory_order_release);
        g_GodaiAnimId.store(animId, std::memory_order_release);
        g_GodaiG1aHash.store(g1aHash, std::memory_order_release);
        g_GodaiAssetsReady.store(true, std::memory_order_release);
        diag.changed = true;
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return FailGodaiAssets(diag, "Exception");
    }
}

static __declspec(noinline) bool FailKunimatsuAssets(AssetRefreshDiag& diag, const char* reason) {
    g_KuniAssetsReady.store(false, std::memory_order_release);
    g_KuniPatchedMs.store(nullptr, std::memory_order_release);
    g_KuniG1aHash.store(0u, std::memory_order_release);
    g_KuniG1ABank.store(nullptr, std::memory_order_release);
    g_KuniTmgHolder.store(nullptr, std::memory_order_release);
    g_KuniMoveset.store(nullptr, std::memory_order_release);
    diag.reason = reason;
    return false;
}

static bool SafeRefreshKunimatsuAssets(AssetRefreshDiag& diag) {
    if (!g_GlobalResMgrPtrAddr) return false;
    __try {
        const void* grm = *reinterpret_cast<const void* const*>(g_GlobalResMgrPtrAddr);
        const bool owned = g_KuniAcq.acquiredByUs.load(std::memory_order_acquire);
        const uint8_t* kuniBundle = FindGlobalResBundle(grm, kResKeyKunimatsu);
        diag.bundle = kuniBundle;
        if (!kuniBundle) {
            if (owned) g_KuniAcq.acquiredByUs.store(false, std::memory_order_release);
            return FailKunimatsuAssets(diag, nullptr);
        }
        if (!kuniBundle[0x2C8]) return FailKunimatsuAssets(diag, "BundleNotReady");
        if (!g_KatanaG1ABank.load(std::memory_order_acquire) ||
            !g_KatanaTmgHolder.load(std::memory_order_acquire)) {
            return FailKunimatsuAssets(diag, "MissingKatanaAssets");
        }

        const auto* kuniTmgObj = detail::ReadField<const uint8_t*>(kuniBundle + 0x580);
        const auto* kuniMsObj = detail::ReadField<const uint8_t*>(kuniBundle + 0x588);
        const void* kuniG1A = detail::ReadField<const void*>(kuniBundle + 0x598);
        if (!kuniTmgObj || !kuniMsObj) return FailKunimatsuAssets(diag, "MissingBundleObjects");
        if (!kuniG1A) return FailKunimatsuAssets(diag, "MissingG1ABank");

        void* kuniTmg = detail::ReadField<void*>(kuniTmgObj + 0x468);
        auto* kuniMs = detail::ReadField<uint8_t*>(kuniMsObj + 0x468);
        if (!kuniTmg) return FailKunimatsuAssets(diag, "MissingTmg");
        if (!kuniMs) return FailKunimatsuAssets(diag, "MissingMoveset");

        uint8_t* f0Start = nullptr;
        uint16_t f0Count = 0;
        if (!ValidateMovesetF0Table(kuniMs, 50, 2048, &f0Start, &f0Count))
            return FailKunimatsuAssets(diag, "InvalidF0Table");
        ProbeF0TablePages(f0Start, f0Count);

        if (g_KuniAssetsReady.load(std::memory_order_acquire) &&
            g_KuniG1ABank.load(std::memory_order_acquire) == kuniG1A &&
            g_KuniTmgHolder.load(std::memory_order_acquire) == kuniTmg &&
            g_KuniMoveset.load(std::memory_order_acquire) == kuniMs) {
            return true;
        }

        const uint8_t* kuni4E81 = nullptr;
        for (uint16_t i = 0; i < f0Count; ++i) {
            const auto* row = f0Start + i * kF0RowStride;
            if (detail::ReadField<uint32_t>(row) == kActionKuniPurpleThunder) {
                kuni4E81 = row;
                break;
            }
        }
        if (!kuni4E81) return FailKunimatsuAssets(diag, "MissingAction4E81");
        const auto* kuniD20 = detail::ReadField<const uint8_t*>(kuni4E81 + 0x20);
        if (!kuniD20) return FailKunimatsuAssets(diag, "MissingD20");
        const uint32_t g1aHash = detail::ReadField<uint32_t>(kuniD20 + 0xF0);
        if (!g1aHash) return FailKunimatsuAssets(diag, "MissingG1AHash");
        if (!LookupG1AInBankPure(kuniG1A, g1aHash)) return FailKunimatsuAssets(diag, "G1ALookupFailed");

        g_KuniG1ABank.store(kuniG1A, std::memory_order_release);
        g_KuniTmgHolder.store(kuniTmg, std::memory_order_release);
        g_KuniMoveset.store(kuniMs, std::memory_order_release);
        g_KuniG1aHash.store(g1aHash, std::memory_order_release);
        g_KuniAssetsReady.store(true, std::memory_order_release);
        diag.changed = true;
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return FailKunimatsuAssets(diag, "Exception");
    }
}

// Also called during process termination, when the worker may still own g_paramLock.
static void ClearAllCachedAssetsState() {
    g_KuniAssetsReady.store(false, std::memory_order_release);
    g_KuniPatchedMs.store(nullptr, std::memory_order_release);
    g_KuniG1aHash.store(0u, std::memory_order_release);
    g_KuniG1ABank.store(nullptr, std::memory_order_release);
    g_KuniTmgHolder.store(nullptr, std::memory_order_release);
    g_KuniMoveset.store(nullptr, std::memory_order_release);
    g_GodaiAssetsReady.store(false, std::memory_order_release);
    g_GodaiPatchedDualSwMs.store(nullptr, std::memory_order_release);
    g_GodaiAnimId.store(0u, std::memory_order_release);
    g_GodaiG1aHash.store(0u, std::memory_order_release);
    g_DualSwG1ABank.store(nullptr, std::memory_order_release);
    g_DualSwTmgHolder.store(nullptr, std::memory_order_release);
    g_DualSwMoveset.store(nullptr, std::memory_order_release);
    g_KatanaG1ABank.store(nullptr, std::memory_order_release);
    g_KatanaTmgHolder.store(nullptr, std::memory_order_release);
    g_dragonFlashHitTarget.store(nullptr, std::memory_order_release);
    g_dragonFlashHitTick.store(0u, std::memory_order_release);
}

static void ResetBundleAcquireState(BundleAcquireState& state) {
    state.attempts.store(0u, std::memory_order_release);
    state.lastTick.store(0u, std::memory_order_release);
    state.bundlePtr.store(nullptr, std::memory_order_release);
    state.logState.store(0u, std::memory_order_release);
}

static void SafeRestoreParamTables() {
    __try {
        RestoreParamTableBackup(g_paramTableBackup);
        RestoreC4RowBackup(g_c4BackupShihogiri);
        MemoryBarrier();
    } __except (EXCEPTION_EXECUTE_HANDLER) {
    }
}

static void SafeReleaseBundle(BundleAcquireState& state, uint64_t resKey);

static void SafeRestoreParamTablesTemporarily(HWND hwnd) {
    HHOOK hook = nullptr;
    ::AcquireSRWLockExclusive(&g_paramLock);
    const bool restore = hwnd == g_gameHwnd.load();
    if (restore) {
        g_paramTablesPaused = true;
        g_windowPaused.store(true, std::memory_order_release);
        g_logWindowPaused.store(true, std::memory_order_release);
        ClearAllCachedAssetsState();
        g_retiringHwnd.store(hwnd);
        g_gameHwnd.store(nullptr);
        hook = g_wndHook.exchange(nullptr);
        SafeRestoreParamTables();
    }
    ::ReleaseSRWLockExclusive(&g_paramLock);
    if (!restore) return;
    if (hook) ::UnhookWindowsHookEx(hook);
    SafeReleaseBundle(g_KuniAcq, kResKeyKunimatsu);
    ResetBundleAcquireState(g_KuniAcq);
    SafeReleaseBundle(g_DualSwAcq, kResKeyDualSwords);
    ResetBundleAcquireState(g_DualSwAcq);
}

static void SafeReleaseBundle(BundleAcquireState& state, uint64_t resKey) {
    const auto releaseFn = g_fnReleaseBundle.load(std::memory_order_acquire);
    if (!releaseFn || !g_GlobalResMgrPtrAddr || !state.acquiredByUs.exchange(false)) return;
    __try {
        void* grm = *reinterpret_cast<void* const*>(g_GlobalResMgrPtrAddr);
        const auto* bundle = FindGlobalResBundle(grm, resKey);
        if (bundle && (resKey != kResKeyKunimatsu || bundle[0x2C8] != 0))
            releaseFn(grm, resKey);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
    }
}

static void SafeRestoreOriginalParamTables(bool processTerminating) {
    g_windowPaused.store(true, std::memory_order_release);
    ClearAllCachedAssetsState();
    // A terminated worker may have owned the lock at process exit.
    if (processTerminating) {
        SafeRestoreParamTables();
        return;
    }
    ::AcquireSRWLockExclusive(&g_paramLock);
    SafeRestoreParamTables();
    ::ReleaseSRWLockExclusive(&g_paramLock);
    if (HHOOK hook = g_wndHook.exchange(nullptr)) ::UnhookWindowsHookEx(hook);
    SafeReleaseBundle(g_KuniAcq, kResKeyKunimatsu);
    ResetBundleAcquireState(g_KuniAcq);
    SafeReleaseBundle(g_DualSwAcq, kResKeyDualSwords);
    ResetBundleAcquireState(g_DualSwAcq);
}

struct FindGameWndState {
    DWORD pid;
    HWND bestHwnd;
    long long bestArea;
};

static BOOL CALLBACK EnumMainGameWindowProc(HWND hwnd, LPARAM lParam) {
    auto* st = reinterpret_cast<FindGameWndState*>(lParam);
    DWORD wpid = 0;
    ::GetWindowThreadProcessId(hwnd, &wpid);
    if (wpid != st->pid || hwnd == g_retiringHwnd.load()) return TRUE;
    if (!::IsWindowVisible(hwnd) || ::GetWindow(hwnd, GW_OWNER) != nullptr) return TRUE;
    if ((::GetWindowLongPtrW(hwnd, GWL_EXSTYLE) & WS_EX_TOOLWINDOW) ||
        ::GetWindowTextLengthW(hwnd) == 0) return TRUE;
    RECT rc{};
    if (!::GetClientRect(hwnd, &rc)) return TRUE;
    const long long w = static_cast<long long>(rc.right) - static_cast<long long>(rc.left);
    const long long h = static_cast<long long>(rc.bottom) - static_cast<long long>(rc.top);
    if (w < 640 || h < 360) return TRUE;
    const long long area = w * h;
    if (area > st->bestArea) {
        st->bestArea = area;
        st->bestHwnd = hwnd;
    }
    return TRUE;
}

static HWND FindMainGameWindow() {
    FindGameWndState st{::GetCurrentProcessId(), nullptr, 0};
    ::EnumWindows(&EnumMainGameWindowProc, reinterpret_cast<LPARAM>(&st));
    return st.bestHwnd;
}

static LRESULT CALLBACK GameWindowCallWndProc(int nCode, WPARAM wParam, LPARAM lParam) {
    if (nCode == HC_ACTION && lParam != 0) {
        const auto* cwp = reinterpret_cast<const CWPSTRUCT*>(lParam);
        const HWND target = g_gameHwnd.load(std::memory_order_acquire);
        if (target && cwp->hwnd == target &&
            (cwp->message == WM_DESTROY || cwp->message == WM_NCDESTROY)) {
            SafeRestoreParamTablesTemporarily(target);
        }
    }
    return ::CallNextHookEx(nullptr, nCode, wParam, lParam);
}

struct C4Diag {
    const char* reason = nullptr;
    uint32_t count = 0, stCount = 0;
    size_t ptrCount = 0;

    bool Fail(const char* why) { reason = why; return false; }
};

static bool SafeTryPatchC4(C4Diag& diag) {
    __try {
        const auto* paramMgr = *reinterpret_cast<uint8_t* const*>(g_ParamMgrPtrAddr);
        if (!paramMgr) return diag.Fail("ParamMgrNull");
        auto* c4Mgr = detail::ReadField<uint8_t*>(paramMgr + 0x130);
        if (!c4Mgr) return diag.Fail("C4MgrNull");
        auto* c4Header = detail::ReadField<uint8_t*>(c4Mgr);
        if (!c4Header) return diag.Fail("C4MgrNull");
        const uint32_t count = detail::ReadField<uint32_t>(c4Header + 4);
        diag.count = count;
        if (count < 200 || count > (c4Header == g_ExtendedC4Buf ? kExtendedParamCapacity : 5000u))
            return diag.Fail("C4CountOutOfRange");

        const bool needCustomRows = g_cfg.dragonFlashEnabled || g_cfg.godaiRintenEnabled ||
                                    g_cfg.ashinaIchimonjiEnabled || g_cfg.purpleThunderEnabled ||
                                    g_cfg.sawagiriDashEnabled;
        if (needCustomRows) {
            auto* c4Hash = detail::ReadField<uint8_t*>(c4Mgr + 0x20);
            auto* stMgr = detail::ReadField<uint8_t*>(paramMgr + 0x598);
            if (!c4Hash) return diag.Fail("C4MgrNull");
            if (!stMgr) return diag.Fail("StMgrNull");
            auto* stHeader = detail::ReadField<uint8_t*>(stMgr + 0x00);
            auto* stHash = detail::ReadField<uint8_t*>(stMgr + 0x20);
            const uint64_t vecBegin = detail::ReadField<uint64_t>(stMgr + 0x28);
            const uint64_t vecEnd = detail::ReadField<uint64_t>(stMgr + 0x30);
            const uint64_t vecCap = detail::ReadField<uint64_t>(stMgr + 0x38);
            if (!stHeader) return diag.Fail("StMgrNull");
            const uint32_t stCount = detail::ReadField<uint32_t>(stHeader + 4);
            diag.stCount = stCount;
            if (!stHash || !vecBegin || vecEnd <= vecBegin) return diag.Fail("StMgrNull");
            diag.ptrCount = static_cast<size_t>((vecEnd - vecBegin) / 8u);
            if (stCount < 200 || stCount > (stHeader == g_ExtendedSkillTextHeaderBuf ? kExtendedParamCapacity : 5000u))
                return diag.Fail("StCountOutOfRange");

            const size_t origC4Bytes = 8u + static_cast<size_t>(count) * kC4RowStride;
            const size_t origStBytes = 8u + static_cast<size_t>(stCount) * kSkillTextEntrySize;
            const size_t origPtrCount = diag.ptrCount;
            if (c4Header != g_ExtendedC4Buf && origC4Bytes + 8u * kC4RowStride > sizeof(g_ExtendedC4Buf))
                return diag.Fail("C4BufTooSmall");
            if (stHeader != g_ExtendedSkillTextHeaderBuf &&
                (origStBytes + 8u * kSkillTextEntrySize > sizeof(g_ExtendedSkillTextHeaderBuf) ||
                 origPtrCount + 8u > kExtendedParamCapacity))
                return diag.Fail("C4BufTooSmall");

            if (c4Header != g_ExtendedC4Buf) {
                std::memcpy(g_ExtendedC4Buf, c4Header, origC4Bytes);

                const size_t hashMark = g_paramTableBackup.hashBackupCount;
                bool c4Ok = true;
                if (c4Ok && g_cfg.dragonFlashEnabled) {
                    uint32_t dfRowIdx = 0;
                    HashTableSlotBackup hb{};
                    c4Ok = AppendCustomC4Skill(g_ExtendedC4Buf, sizeof(g_ExtendedC4Buf),
                                               kSkillKeyDragonFlash, kSkillKeyZanteiBase, kSkillKeyZanteiHeavy,
                                               0x23u, g_cfg.dragonFlashAllowHighStance,
                                               g_cfg.dragonFlashAllowMidStance,
                                               g_cfg.dragonFlashAllowLowStance, &dfRowIdx) &&
                           InsertHashTableEntry(c4Hash, kSkillKeyDragonFlash, dfRowIdx, &hb);
                    if (c4Ok) RecordHashBackup(g_paramTableBackup, hb);
                }
                if (c4Ok && g_cfg.godaiRintenEnabled) {
                    uint32_t gdRowIdx = 0;
                    HashTableSlotBackup hb{};
                    c4Ok = AppendCustomC4Skill(g_ExtendedC4Buf, sizeof(g_ExtendedC4Buf),
                                               kSkillKeyGodaiRinten, kSkillKeyShihogiri, kSkillKeyZanteiBase,
                                               g_cfg.godaiRintenCommandSlot, g_cfg.godaiAllowHighStance,
                                               g_cfg.godaiAllowMidStance,
                                               g_cfg.godaiAllowLowStance, &gdRowIdx) &&
                           InsertHashTableEntry(c4Hash, kSkillKeyGodaiRinten, gdRowIdx, &hb);
                    if (c4Ok) RecordHashBackup(g_paramTableBackup, hb);
                }
                if (c4Ok && g_cfg.ashinaIchimonjiEnabled) {
                    uint32_t asRowIdx = 0;
                    HashTableSlotBackup hb{};
                    c4Ok = AppendCustomC4Skill(g_ExtendedC4Buf, sizeof(g_ExtendedC4Buf),
                                               kSkillKeyAshinaIchimonji, kSkillKeyShadowMoon, kSkillKeyShihogiri,
                                               0x03u, g_cfg.ashinaAllowHighStance,
                                               g_cfg.ashinaAllowMidStance,
                                               g_cfg.ashinaAllowLowStance, &asRowIdx) &&
                           InsertHashTableEntry(c4Hash, kSkillKeyAshinaIchimonji, asRowIdx, &hb);
                    if (c4Ok) RecordHashBackup(g_paramTableBackup, hb);
                }
                if (c4Ok && g_cfg.purpleThunderEnabled) {
                    uint32_t ptRowIdx = 0;
                    HashTableSlotBackup hb{};
                    c4Ok = AppendCustomC4Skill(g_ExtendedC4Buf, sizeof(g_ExtendedC4Buf),
                                               kSkillKeyPurpleThunder, kSkillKeyShihogiri, kSkillKeyZanteiBase,
                                               0x31u, g_cfg.purpleThunderAllowHighStance,
                                               g_cfg.purpleThunderAllowMidStance,
                                               g_cfg.purpleThunderAllowLowStance, &ptRowIdx) &&
                           InsertHashTableEntry(c4Hash, kSkillKeyPurpleThunder, ptRowIdx, &hb);
                    if (c4Ok) RecordHashBackup(g_paramTableBackup, hb);
                }
                if (c4Ok && g_cfg.sawagiriDashEnabled) {
                    uint32_t swRowIdx = 0;
                    HashTableSlotBackup hb{};
                    c4Ok = AppendCustomC4Skill(g_ExtendedC4Buf, sizeof(g_ExtendedC4Buf),
                                               kSkillKeySawagiriDash, kSkillKeyShihogiri, kSkillKeyZanteiBase,
                                               0x31u, g_cfg.sawagiriAllowHighStance,
                                               g_cfg.sawagiriAllowMidStance,
                                               g_cfg.sawagiriAllowLowStance, &swRowIdx) &&
                           InsertHashTableEntry(c4Hash, kSkillKeySawagiriDash, swRowIdx, &hb);
                    if (c4Ok) RecordHashBackup(g_paramTableBackup, hb);
                }
                if (!c4Ok) {
                    RestoreHashTableSlots(g_paramTableBackup.hashBackups + hashMark,
                                          g_paramTableBackup.hashBackupCount - hashMark);
                    g_paramTableBackup.hashBackupCount = hashMark;
                    return diag.Fail("C4AppendFailed");
                }

                g_paramTableBackup.c4Mgr = c4Mgr;
                g_paramTableBackup.origC4Header = reinterpret_cast<uint64_t>(c4Header);
                g_paramTableBackup.patchedC4Header = reinterpret_cast<uint64_t>(g_ExtendedC4Buf);
                g_paramTableBackup.valid = true;

                MemoryBarrier();
                *reinterpret_cast<volatile uint64_t*>(c4Mgr) =
                    reinterpret_cast<uint64_t>(g_ExtendedC4Buf);
                c4Header = g_ExtendedC4Buf;
            }

            if (stHeader != g_ExtendedSkillTextHeaderBuf) {
                std::memcpy(g_ExtendedSkillTextHeaderBuf, stHeader, origStBytes);
                const uint64_t origBegin = reinterpret_cast<uint64_t>(stHeader + 8u);
                const uint64_t origEnd = reinterpret_cast<uint64_t>(stHeader + origStBytes);
                const uint64_t newBegin = reinterpret_cast<uint64_t>(g_ExtendedSkillTextHeaderBuf + 8u);
                const auto* origPtrs = reinterpret_cast<const uint64_t*>(vecBegin);
                for (size_t i = 0; i < origPtrCount; ++i) {
                    uint64_t p = origPtrs[i];
                    if (p >= origBegin && p < origEnd) p = newBegin + (p - origBegin);
                    g_ExtendedSkillTextPtrs[i] = p;
                }
                size_t curPtrCount = origPtrCount;

                const size_t hashMark = g_paramTableBackup.hashBackupCount;
                bool stOk = true;
                if (stOk && g_cfg.dragonFlashEnabled) {
                    uint32_t dfStIdx = 0;
                    HashTableSlotBackup hb{};
                    stOk = AppendCustomSkillTextEntry(
                               g_ExtendedSkillTextHeaderBuf, sizeof(g_ExtendedSkillTextHeaderBuf),
                               g_ExtendedSkillTextPtrs, &curPtrCount, kExtendedParamCapacity,
                               kSkillKeyDragonFlash, kSkillKeyZanteiBase, kSkillKeyShihogiri,
                               false, kCustomTextIdDragonFlashName, kCustomTextIdDragonFlashDesc,
                               &dfStIdx) &&
                           InsertHashTableEntry(stHash, kSkillKeyDragonFlash, dfStIdx, &hb);
                    if (stOk) RecordHashBackup(g_paramTableBackup, hb);
                }
                if (stOk && g_cfg.godaiRintenEnabled) {
                    uint32_t gdStIdx = 0;
                    HashTableSlotBackup hb{};
                    stOk = AppendCustomSkillTextEntry(
                               g_ExtendedSkillTextHeaderBuf, sizeof(g_ExtendedSkillTextHeaderBuf),
                               g_ExtendedSkillTextPtrs, &curPtrCount, kExtendedParamCapacity,
                               kSkillKeyGodaiRinten, kSkillKeyGodaiDualSw, kSkillKeyShihogiri,
                               true, kCustomTextIdGodaiName, kCustomTextIdGodaiDesc,
                               &gdStIdx) &&
                           InsertHashTableEntry(stHash, kSkillKeyGodaiRinten, gdStIdx, &hb);
                    if (stOk) RecordHashBackup(g_paramTableBackup, hb);
                }
                if (stOk && g_cfg.ashinaIchimonjiEnabled) {
                    uint32_t asStIdx = 0;
                    HashTableSlotBackup hb{};
                    stOk = AppendCustomSkillTextEntry(
                               g_ExtendedSkillTextHeaderBuf, sizeof(g_ExtendedSkillTextHeaderBuf),
                               g_ExtendedSkillTextPtrs, &curPtrCount, kExtendedParamCapacity,
                               kSkillKeyAshinaIchimonji, kSkillKeyShadowMoon, kSkillKeyShihogiri,
                               false, kCustomTextIdAshinaName, kCustomTextIdAshinaDesc,
                               &asStIdx) &&
                           InsertHashTableEntry(stHash, kSkillKeyAshinaIchimonji, asStIdx, &hb);
                    if (stOk) RecordHashBackup(g_paramTableBackup, hb);
                }
                if (stOk && g_cfg.purpleThunderEnabled) {
                    uint32_t ptStIdx = 0;
                    HashTableSlotBackup hb{};
                    stOk = AppendCustomSkillTextEntry(
                               g_ExtendedSkillTextHeaderBuf, sizeof(g_ExtendedSkillTextHeaderBuf),
                               g_ExtendedSkillTextPtrs, &curPtrCount, kExtendedParamCapacity,
                               kSkillKeyPurpleThunder, kSkillKeySoumaki, kSkillKeyShihogiri,
                               false, kCustomTextIdPurpleThunderName, kCustomTextIdPurpleThunderDesc,
                               &ptStIdx) &&
                           InsertHashTableEntry(stHash, kSkillKeyPurpleThunder, ptStIdx, &hb);
                    if (stOk) RecordHashBackup(g_paramTableBackup, hb);
                }
                if (stOk && g_cfg.sawagiriDashEnabled) {
                    uint32_t swStIdx = 0;
                    HashTableSlotBackup hb{};
                    stOk = AppendCustomSkillTextEntry(
                               g_ExtendedSkillTextHeaderBuf, sizeof(g_ExtendedSkillTextHeaderBuf),
                               g_ExtendedSkillTextPtrs, &curPtrCount, kExtendedParamCapacity,
                               kSkillKeySawagiriDash, kSkillKeySawagiri, kSkillKeyShihogiri,
                               false, kCustomTextIdSawagiriName, kCustomTextIdSawagiriDesc,
                               &swStIdx) &&
                           InsertHashTableEntry(stHash, kSkillKeySawagiriDash, swStIdx, &hb);
                    if (stOk) RecordHashBackup(g_paramTableBackup, hb);
                }
                if (!stOk) {
                    RestoreHashTableSlots(g_paramTableBackup.hashBackups + hashMark,
                                          g_paramTableBackup.hashBackupCount - hashMark);
                    g_paramTableBackup.hashBackupCount = hashMark;
                    return diag.Fail("StAppendFailed");
                }

                g_paramTableBackup.stMgr = stMgr;
                g_paramTableBackup.origStHeader = reinterpret_cast<uint64_t>(stHeader);
                g_paramTableBackup.patchedStHeader = reinterpret_cast<uint64_t>(g_ExtendedSkillTextHeaderBuf);
                g_paramTableBackup.origStVecBegin = vecBegin;
                g_paramTableBackup.origStVecEnd = vecEnd;
                g_paramTableBackup.origStVecCap = vecCap;
                g_paramTableBackup.patchedStVecBegin = reinterpret_cast<uint64_t>(g_ExtendedSkillTextPtrs);
                g_paramTableBackup.valid = true;

                MemoryBarrier();
                *reinterpret_cast<volatile uint64_t*>(stMgr + 0x00) =
                    reinterpret_cast<uint64_t>(g_ExtendedSkillTextHeaderBuf);
                *reinterpret_cast<volatile uint64_t*>(stMgr + 0x28) =
                    reinterpret_cast<uint64_t>(g_ExtendedSkillTextPtrs);
                *reinterpret_cast<volatile uint64_t*>(stMgr + 0x30) =
                    reinterpret_cast<uint64_t>(g_ExtendedSkillTextPtrs + curPtrCount);
                *reinterpret_cast<volatile uint64_t*>(stMgr + 0x38) =
                    reinterpret_cast<uint64_t>(g_ExtendedSkillTextPtrs + kExtendedParamCapacity);
            }
        }

        if (g_cfg.shihogiriEnabled && !PatchC4ShihogiriRow(c4Header, g_cfg, g_c4BackupShihogiri))
            return diag.Fail("ShihogiriRowMissing");
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        SafeRestoreParamTables();
        return diag.Fail("Exception");
    }
}

struct KatanaTableDiag {
    const uint8_t* katVal = nullptr;
    uint8_t* f0Start = nullptr;
    uint32_t firstId = 0;
    uint16_t primaryCount = 0;
    uint16_t f0Count = 0;
    uint16_t slotOffset = 0; // Zero denotes GlobalResMgr.
    bool hasPlayer = false;
};

// Isolate each candidate: a non-moveset pointer must not abort the slot scan.
static bool SafeTryKatanaSlot(const uint8_t* slot, uint16_t offset, KatanaTableDiag& diag) {
    __try {
        const auto* moveset = detail::ReadField<const uint8_t*>(slot);
        if (!moveset) return false;
        uint8_t* f0Start = nullptr;
        uint16_t f0Count = 0;
        const bool valid = ValidateMovesetF0Table(moveset, 100, 2048, &f0Start, &f0Count);
        if (offset == 0x1F0) diag.primaryCount = f0Count;
        if (!f0Start || (!valid && offset != 0x1F0)) return false;
        const uint32_t firstId = detail::ReadField<uint32_t>(f0Start);
        if (offset == 0x1F0) diag.firstId = firstId;
        if (!valid || firstId != kActionKatanaMin) return false;
        ProbeF0TablePages(f0Start, f0Count);
        diag.f0Start = f0Start;
        diag.f0Count = f0Count;
        diag.slotOffset = offset;
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}

static bool SafeGetKatanaTable(KatanaTableDiag& diag) {
    const void* katG1A = nullptr;
    void* katTmg = nullptr;
    __try {
        if (g_GlobalResMgrPtrAddr) {
            const auto* grm = *reinterpret_cast<const void* const*>(g_GlobalResMgrPtrAddr);
            diag.katVal = FindGlobalResBundle(grm, kResKeyKatana);
            if (diag.katVal) {
                const auto* katObj10 = detail::ReadField<const uint8_t*>(diag.katVal + 0x10);
                katG1A = detail::ReadField<const void*>(diag.katVal + 0x2F8);
                if (katObj10) katTmg = detail::ReadField<void*>(katObj10 + 0x468);
            }
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        katG1A = nullptr;
        katTmg = nullptr;
    }
    g_KatanaG1ABank.store(katG1A, std::memory_order_release);
    g_KatanaTmgHolder.store(katTmg, std::memory_order_release);

    __try {
        if (diag.katVal) {
            const auto* katObj18 = detail::ReadField<const uint8_t*>(diag.katVal + 0x18);
            if (katObj18 && SafeTryKatanaSlot(katObj18 + 0x468, 0, diag)) return true;
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        // The bundle may be unloading. Try the player's slots independently.
    }
    __try {
        const auto* actorMgr = *reinterpret_cast<uint8_t* const*>(g_ActorMgrPtrAddr);
        if (!actorMgr) return false;
        const auto* lp = detail::ReadField<uint8_t*>(actorMgr + 0x1360);
        if (!lp) return false;
        diag.hasPlayer = true;
        const auto* charComp = detail::ReadField<uint8_t*>(lp + 0x3B0);
        if (!charComp) return false;
        const auto* subComp = detail::ReadField<uint8_t*>(charComp + 0x08);
        if (!subComp) return false;
        if (SafeTryKatanaSlot(subComp + 0x1F0, 0x1F0, diag)) return true;
        for (uint16_t offset = 0x178; offset <= 0x278; offset += 8) {
            if (offset != 0x1F0 && SafeTryKatanaSlot(subComp + offset, offset, diag)) return true;
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
    return false;
}

static bool SafeBuildLBXList(const uint64_t* rows, uint16_t count, uint16_t* newCnt) {
    if (!rows || count < 4 || count > 120) return false;
    __try {
        const uint8_t* templateRow = nullptr;
        const uint8_t* fallbackRow = nullptr;
        for (uint16_t i = 0; i < count; ++i) {
            const auto* row = reinterpret_cast<const uint8_t*>(rows[i]);
            if (!row) continue;
            const uint16_t key = detail::ReadField<uint16_t>(row + 0x3C);
            if (key == kSkillKeyKurama || key == kSkillKeyGyakufu) {
                templateRow = row;
                break;
            }
            if (!fallbackRow && (key == kSkillKeyRyuei || key == kSkillKeyKenki))
                fallbackRow = row;
        }
        if (!templateRow) templateRow = fallbackRow;
        if (!templateRow) templateRow = reinterpret_cast<const uint8_t*>(rows[0]);
        BuildShihogiriLBXRow(templateRow, g_cfg, g_ShihogiriLBXRow);
        *newCnt = BuildLBXRouterPtrArray(rows, count, reinterpret_cast<uint64_t>(g_ShihogiriLBXRow),
                                         g_LBXRouterPtrs[0], 128);
        return *newCnt != 0;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}

// A null thrust buffer selects the LB+X router. Each action owns its pointer array.
static bool SafePatchTransitions(uint8_t* f0, uint64_t* outPtrs, ThrustRows* thrust) {
    __try {
        const auto* origPtrs = detail::ReadField<const uint64_t*>(f0 + 0x50);
        if (origPtrs == outPtrs) return false;
        const uint16_t origStart = detail::ReadField<uint16_t>(f0 + 0x58);
        const uint16_t origCnt = detail::ReadField<uint16_t>(f0 + 0x5A);
        if (!origPtrs && origCnt) return false;
        const uint64_t* rows = origCnt ? &origPtrs[origStart] : nullptr;

        uint16_t newCnt = 0;
        if (thrust) {
            if (origCnt > 254) return false;
            BuildGiantThrustRows(g_cfg, thrust->buffer, thrust->action);
            newCnt = BuildTsubamePtrArray(rows, origCnt,
                reinterpret_cast<uint64_t>(thrust->buffer),
                reinterpret_cast<uint64_t>(thrust->action), outPtrs, 256);
            if (!newCnt) return false;
        } else if (!SafeBuildLBXList(rows, origCnt, &newCnt)) {
            return false;
        }

        // Temporarily set count=0 before swapping the base pointer so the game thread
        // never indexes outPtrs with the old start index during the swap window.
        MemoryBarrier();
        *reinterpret_cast<volatile uint32_t*>(f0 + 0x58) = 0u;
        MemoryBarrier();
        *reinterpret_cast<volatile uint64_t*>(f0 + 0x50) = reinterpret_cast<uint64_t>(outPtrs);
        MemoryBarrier();
        *reinterpret_cast<volatile uint32_t*>(f0 + 0x58) = static_cast<uint32_t>(newCnt) << 16;
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}

static bool SafePatchFastSheathe(uint8_t* f0, size_t slotIdx) {
    if (!f0 || slotIdx >= kFastSheatheCount) return false;
    __try {
        const auto* origPtrs = detail::ReadField<const uint64_t*>(f0 + 0x50);
        if (origPtrs == g_FastSheathePtrs[slotIdx]) return false;
        const uint16_t origStart = detail::ReadField<uint16_t>(f0 + 0x58);
        const uint16_t origCnt = detail::ReadField<uint16_t>(f0 + 0x5A);
        if (!origPtrs || !origCnt || origCnt > 126) return false;
        const uint64_t* rows = &origPtrs[origStart];

        size_t foundIdx = origCnt;
        const uint8_t* templateRow = nullptr;
        for (uint16_t i = 0; i < origCnt; ++i) {
            const auto* row = reinterpret_cast<const uint8_t*>(rows[i]);
            if (!row) continue;
            if ((detail::ReadField<uint32_t>(row + 0x00) & 0xFFFFu) == kActionSheatheRouter &&
                detail::ReadField<uint32_t>(row + 0x0C) == 0x00120012u) {
                foundIdx = i;
                templateRow = row;
                break;
            }
        }
        if (!templateRow) return false;
        if (!BuildTenpuFastSheatheRow(templateRow, g_FastSheatheRows[slotIdx])) return false;
        const uint16_t newCnt = BuildFastSheathePtrArray(
            rows, origCnt, foundIdx,
            reinterpret_cast<uint64_t>(g_FastSheatheRows[slotIdx]),
            g_FastSheathePtrs[slotIdx], 128);
        if (!newCnt) return false;

        MemoryBarrier();
        *reinterpret_cast<volatile uint32_t*>(f0 + 0x58) = 0u;
        MemoryBarrier();
        *reinterpret_cast<volatile uint64_t*>(f0 + 0x50) =
            reinterpret_cast<uint64_t>(g_FastSheathePtrs[slotIdx]);
        MemoryBarrier();
        *reinterpret_cast<volatile uint32_t*>(f0 + 0x58) = static_cast<uint32_t>(newCnt) << 16;
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}

enum class PatchStatus : uint8_t { Failed, AlreadyPatched, Patched };

enum PatchBits : unsigned {
    kPatchedLBX = 1,
    kPatchedTsubame2 = 2,
    kPatchedTsubame1 = 4,
    kPatchedShihogiriTakumi = 8,
    kPatchedTenpuAction = 16,
    kPatchedSheatheRouter = 32,
    kPatchedFastSheathes = 64,
    kPatchedQuickLBXRouter = 128,
    kPatchedDragonFlashDash = 256,
    kPatchedAshinaAction = 512,
    kPatchedHoldYRouter = 1024,
    kPatchedDragonFlashSlashes = 2048,
    kPatchedGodaiAction = 4096,
    kPatchedGodaiRouter = 8192,
    kPatchedPurpleThunderAction = 16384,
    kPatchedPurpleThunderRouter = 32768,
    kPatchedSawagiriAction = 65536,
    kPatchedSawagiriRouter = 131072
};

struct PatchDiag {
    uint32_t id = 0;
    uint16_t origCnt = 0;
    const char* reason = nullptr;

    PatchStatus Fail(const char* why) { reason = why; return PatchStatus::Failed; }
};

static PatchStatus SafePatchGodaiRintenAction(uint8_t* f0Target, const uint8_t* f0KatanaTransitionSource,
                                             PatchDiag& diag) {
    if (!f0Target || !f0KatanaTransitionSource || !g_GodaiAssetsReady.load(std::memory_order_acquire))
        return diag.Fail("MissingActionOrSource");
    __try {
        const auto* dsMs = g_DualSwMoveset.load(std::memory_order_acquire);
        if (!dsMs) return diag.Fail("MissingMoveset");
        const auto* curD20 = detail::ReadField<const uint8_t*>(f0Target + 0x20);
        const auto* curAtkPtrs = detail::ReadField<const uint64_t*>(f0Target + 0x40);
        const uint16_t curAtkCnt = detail::ReadField<uint16_t>(f0Target + 0x4A);
        if (curD20 == g_GodaiRintenD20 && curAtkPtrs == g_GodaiRintenAtkPtrs &&
            curAtkCnt && curAtkCnt <= kGodaiMaxAttackRows &&
            detail::ReadField<uint64_t>(f0Target + 0x50) && detail::ReadField<uint16_t>(f0Target + 0x5A) &&
            g_GodaiPatchedDualSwMs.load(std::memory_order_acquire) == dsMs)
            return PatchStatus::AlreadyPatched;
        const uint64_t dsF0Start = detail::ReadField<uint64_t>(dsMs + 0x88);
        const uint16_t dsF0Count = detail::ReadField<uint16_t>(dsMs + 0x98);
        if (!dsF0Start || dsF0Count < 100 || dsF0Count > 2048) return diag.Fail("InvalidDualSwTable");

        const uint8_t* f0DsGodai = nullptr;
        for (uint16_t i = 0; i < dsF0Count; ++i) {
            const auto* row = reinterpret_cast<const uint8_t*>(dsF0Start) + i * kF0RowStride;
            if (detail::ReadField<uint32_t>(row) == kActionDualSwGodai) {
                f0DsGodai = row;
                break;
            }
        }
        if (!f0DsGodai) return diag.Fail("MissingDualSwAction");

        const auto* srcD20 = detail::ReadField<const uint8_t*>(f0DsGodai + 0x20);
        const auto* srcAtkPtrs = detail::ReadField<const uint64_t*>(f0DsGodai + 0x40);
        const uint16_t srcAtkStart = detail::ReadField<uint16_t>(f0DsGodai + 0x48);
        const uint16_t srcAtkCnt = detail::ReadField<uint16_t>(f0DsGodai + 0x4A);
        if (!srcD20 || !srcAtkPtrs || srcAtkCnt < 1 || srcAtkCnt > kGodaiMaxAttackRows)
            return diag.Fail("InvalidAttackSource");

        const uint64_t katTrPtr = detail::ReadField<uint64_t>(f0KatanaTransitionSource + 0x50);
        const uint32_t katTrSlice = detail::ReadField<uint32_t>(f0KatanaTransitionSource + 0x58);
        if (!katTrPtr || (katTrSlice >> 16) == 0u) return diag.Fail("InvalidTransitions");

        if (!BuildGodaiRintenD20(srcD20, g_cfg, g_GodaiRintenD20)) return diag.Fail("BuildD20");
        for (uint16_t k = 0; k < srcAtkCnt; ++k) {
            const auto* srcAtk = reinterpret_cast<const uint8_t*>(srcAtkPtrs[srcAtkStart + k]);
            if (!srcAtk) return diag.Fail("MissingAttackRow");
            std::memcpy(g_GodaiRintenAtkRows[k], srcAtk, kAttackRowSize);
            RemapDualSwLeftHandAttackRow(g_GodaiRintenAtkRows[k]);
            g_GodaiRintenAtkPtrs[k] = reinterpret_cast<uint64_t>(g_GodaiRintenAtkRows[k]);
        }

        const uint64_t dsB0Ptr = detail::ReadField<uint64_t>(f0DsGodai + 0xB0);
        const uint32_t dsB0Slice = detail::ReadField<uint32_t>(f0DsGodai + 0xB8);

        MemoryBarrier();
        *reinterpret_cast<volatile uint64_t*>(f0Target + 0x20) =
            reinterpret_cast<uint64_t>(g_GodaiRintenD20);
        MemoryBarrier();
        *reinterpret_cast<volatile uint32_t*>(f0Target + 0x48) = 0u;
        MemoryBarrier();
        *reinterpret_cast<volatile uint64_t*>(f0Target + 0x40) =
            reinterpret_cast<uint64_t>(g_GodaiRintenAtkPtrs);
        MemoryBarrier();
        *reinterpret_cast<volatile uint32_t*>(f0Target + 0x48) =
            static_cast<uint32_t>(srcAtkCnt) << 16;
        MemoryBarrier();
        *reinterpret_cast<volatile uint32_t*>(f0Target + 0x58) = 0u;
        MemoryBarrier();
        *reinterpret_cast<volatile uint64_t*>(f0Target + 0x50) = katTrPtr;
        MemoryBarrier();
        *reinterpret_cast<volatile uint32_t*>(f0Target + 0x58) = katTrSlice;
        if (dsB0Ptr || curD20 == g_GodaiRintenD20) {
            MemoryBarrier();
            *reinterpret_cast<volatile uint32_t*>(f0Target + 0xB8) = 0u;
            MemoryBarrier();
            *reinterpret_cast<volatile uint64_t*>(f0Target + 0xB0) = dsB0Ptr;
            MemoryBarrier();
            *reinterpret_cast<volatile uint32_t*>(f0Target + 0xB8) = dsB0Ptr ? dsB0Slice : 0u;
        }
        g_GodaiPatchedDualSwMs.store(dsMs, std::memory_order_release);
        return PatchStatus::Patched;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return diag.Fail("Exception");
    }
}

static PatchStatus SafePatchLBXRouter(uint8_t* f0Router, bool addShihogiri, bool addGodai, PatchDiag& diag) {
    if (!f0Router) return diag.Fail("MissingRouter");
    __try {
        const auto* origPtrs = detail::ReadField<const uint64_t*>(f0Router + 0x50);
        const uint16_t origStart = detail::ReadField<uint16_t>(f0Router + 0x58);
        const uint16_t origCnt = detail::ReadField<uint16_t>(f0Router + 0x5A);
        diag.origCnt = origCnt;
        const bool isOurBuf = (origPtrs == g_LBXRouterPtrs[0] || origPtrs == g_LBXRouterPtrs[1]);
        if (!origPtrs || origCnt < 4 || origCnt > (isOurBuf ? 128u : 120u) ||
            (isOurBuf && origStart + origCnt > 128)) return diag.Fail("InvalidSlice");
        const uint64_t* rows = &origPtrs[origStart];

        const uint64_t shihogiriPtr = reinterpret_cast<uint64_t>(g_ShihogiriLBXRow);
        const uint64_t godaiPtr = reinterpret_cast<uint64_t>(g_GodaiRouterRow);
        const bool needShihogiri = addShihogiri && !RouterContainsRowPtr(rows, origCnt, shihogiriPtr);
        const bool needGodai = addGodai && !RouterContainsRowPtr(rows, origCnt, godaiPtr);
        if (!needShihogiri && !needGodai) return PatchStatus::AlreadyPatched;

        const uint8_t* templateRow = nullptr;
        const uint8_t* fallbackRow = nullptr;
        for (uint16_t i = 0; i < origCnt; ++i) {
            if (rows[i] == shihogiriPtr || rows[i] == godaiPtr) continue;
            const auto* row = reinterpret_cast<const uint8_t*>(rows[i]);
            if (!row) continue;
            const uint16_t key = detail::ReadField<uint16_t>(row + 0x3C);
            if (key == kSkillKeyKurama || key == kSkillKeyGyakufu) {
                templateRow = row;
                break;
            }
            if (!fallbackRow && (key == kSkillKeyRyuei || key == kSkillKeyKenki))
                fallbackRow = row;
        }
        if (!templateRow) templateRow = fallbackRow;
        for (uint16_t i = 0; !templateRow && i < origCnt; ++i) {
            if (rows[i] != shihogiriPtr && rows[i] != godaiPtr)
                templateRow = reinterpret_cast<const uint8_t*>(rows[i]);
        }

        uint64_t desired[2]{};
        size_t desiredCnt = 0;
        if (needShihogiri) {
            BuildShihogiriLBXRow(templateRow, g_cfg, g_ShihogiriLBXRow);
            desired[desiredCnt++] = shihogiriPtr;
        }
        if (needGodai) {
            BuildGodaiRintenRouterRow(templateRow, g_cfg, g_GodaiRouterRow);
            desired[desiredCnt++] = godaiPtr;
        }

        uint64_t* dstBuf = (origPtrs == g_LBXRouterPtrs[0]) ? g_LBXRouterPtrs[1] : g_LBXRouterPtrs[0];
        const uint16_t newCnt = BuildRouterPtrsEnsuringRows(rows, origCnt, desired, desiredCnt, dstBuf, 128);
        if (!newCnt) return diag.Fail("Capacity");

        MemoryBarrier();
        *reinterpret_cast<volatile uint32_t*>(f0Router + 0x58) = 0u;
        MemoryBarrier();
        *reinterpret_cast<volatile uint64_t*>(f0Router + 0x50) =
            reinterpret_cast<uint64_t>(dstBuf);
        MemoryBarrier();
        *reinterpret_cast<volatile uint32_t*>(f0Router + 0x58) =
            static_cast<uint32_t>(newCnt) << 16;
        return PatchStatus::Patched;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return diag.Fail("Exception");
    }
}

static PatchStatus SafePatchPurpleThunderKuniAction(uint8_t* f0Target, const uint8_t* f0Soumaki, PatchDiag& diag) {
    if (!f0Target || !f0Soumaki || !g_KuniAssetsReady.load(std::memory_order_acquire))
        return diag.Fail("MissingActionOrSource");
    __try {
        const auto* kuniMs = g_KuniMoveset.load(std::memory_order_acquire);
        if (!kuniMs) return diag.Fail("MissingMoveset");
        const auto* curD20 = detail::ReadField<const uint8_t*>(f0Target + 0x20);
        const auto* curAtkPtrs = detail::ReadField<const uint64_t*>(f0Target + 0x40);
        const auto* curTrPtrs = detail::ReadField<const uint64_t*>(f0Target + 0x50);
        const uint16_t curTrCnt = detail::ReadField<uint16_t>(f0Target + 0x5A);
        if (curD20 == g_PurpleThunderKuniD20 &&
            curAtkPtrs == g_PurpleThunderKuniAtkPtrs &&
            detail::ReadField<uint16_t>(f0Target + 0x4A) == kPurpleThunderKuniAtkCount &&
            curTrCnt && curTrCnt <= 128 &&
            curTrPtrs == g_PurpleThunderKuniTrPtrs &&
            g_KuniPatchedMs.load(std::memory_order_acquire) == kuniMs) {
            return PatchStatus::AlreadyPatched;
        }

        const uint64_t kuniF0Start = detail::ReadField<uint64_t>(kuniMs + 0x88);
        const uint16_t kuniF0Count = detail::ReadField<uint16_t>(kuniMs + 0x98);
        if (!kuniF0Start || kuniF0Count < 50 || kuniF0Count > 2048) return diag.Fail("InvalidKuniTable");

        const uint8_t* f0Kuni4E81 = nullptr;
        for (uint16_t i = 0; i < kuniF0Count; ++i) {
            const auto* row = reinterpret_cast<const uint8_t*>(kuniF0Start) + i * kF0RowStride;
            if (detail::ReadField<uint32_t>(row) == kActionKuniPurpleThunder) {
                f0Kuni4E81 = row;
                break;
            }
        }
        if (!f0Kuni4E81) return diag.Fail("MissingKuniAction");

        const auto* srcKuniD20 = detail::ReadField<const uint8_t*>(f0Kuni4E81 + 0x20);
        const auto* srcSoumakiAtkPtrs = detail::ReadField<const uint64_t*>(f0Soumaki + 0x40);
        const uint16_t srcSoumakiAtkStart = detail::ReadField<uint16_t>(f0Soumaki + 0x48);
        const uint16_t srcSoumakiAtkCnt = detail::ReadField<uint16_t>(f0Soumaki + 0x4A);
        const auto* srcSoumakiTrPtrs = detail::ReadField<const uint64_t*>(f0Soumaki + 0x50);
        const uint16_t srcSoumakiTrStart = detail::ReadField<uint16_t>(f0Soumaki + 0x58);
        const uint16_t srcSoumakiTrCnt = detail::ReadField<uint16_t>(f0Soumaki + 0x5A);
        if (!srcKuniD20 || !srcSoumakiAtkPtrs || srcSoumakiAtkCnt < 1 ||
            !srcSoumakiTrPtrs || srcSoumakiTrCnt < 1 || srcSoumakiTrCnt > 128) {
            return diag.Fail("InvalidSource");
        }

        const auto* srcSoumakiAtk0 =
            reinterpret_cast<const uint8_t*>(srcSoumakiAtkPtrs[srcSoumakiAtkStart]);
        if (!srcSoumakiAtk0) return diag.Fail("MissingAttackRow");

        if (!BuildPurpleThunderKuniD20(srcKuniD20, g_cfg, g_PurpleThunderKuniD20))
            return diag.Fail("BuildD20");
        if (!BuildPurpleThunderKuniAtkRows(srcSoumakiAtk0, g_cfg, g_PurpleThunderKuniAtkRows))
            return diag.Fail("BuildAttacks");
        for (size_t k = 0; k < kPurpleThunderKuniAtkCount; ++k) {
            g_PurpleThunderKuniAtkPtrs[k] = reinterpret_cast<uint64_t>(g_PurpleThunderKuniAtkRows[k]);
        }

        const uint16_t newTrCnt = BuildPurpleThunderKuniTransitions(
            &srcSoumakiTrPtrs[srcSoumakiTrStart], srcSoumakiTrCnt,
            g_PurpleThunderKuniTrRows, g_PurpleThunderKuniTrPtrs, 128);
        if (!newTrCnt) return diag.Fail("BuildTransitions");

        const uint64_t kuniB0Ptr = detail::ReadField<uint64_t>(f0Kuni4E81 + 0xB0);
        const uint32_t kuniB0Slice = detail::ReadField<uint32_t>(f0Kuni4E81 + 0xB8);
        const uint64_t useB0Ptr = kuniB0Ptr ? kuniB0Ptr : detail::ReadField<uint64_t>(f0Soumaki + 0xB0);
        const uint32_t useB0Slice = kuniB0Ptr ? kuniB0Slice : detail::ReadField<uint32_t>(f0Soumaki + 0xB8);

        MemoryBarrier();
        *reinterpret_cast<volatile uint64_t*>(f0Target + 0x20) =
            reinterpret_cast<uint64_t>(g_PurpleThunderKuniD20);
        MemoryBarrier();
        *reinterpret_cast<volatile uint32_t*>(f0Target + 0x48) = 0u;
        MemoryBarrier();
        *reinterpret_cast<volatile uint64_t*>(f0Target + 0x40) =
            reinterpret_cast<uint64_t>(g_PurpleThunderKuniAtkPtrs);
        MemoryBarrier();
        *reinterpret_cast<volatile uint32_t*>(f0Target + 0x48) =
            static_cast<uint32_t>(kPurpleThunderKuniAtkCount) << 16;
        MemoryBarrier();
        *reinterpret_cast<volatile uint32_t*>(f0Target + 0x58) = 0u;
        MemoryBarrier();
        *reinterpret_cast<volatile uint64_t*>(f0Target + 0x50) =
            reinterpret_cast<uint64_t>(g_PurpleThunderKuniTrPtrs);
        MemoryBarrier();
        *reinterpret_cast<volatile uint32_t*>(f0Target + 0x58) =
            static_cast<uint32_t>(newTrCnt) << 16;
        if (useB0Ptr || curD20 == g_PurpleThunderKuniD20) {
            MemoryBarrier();
            *reinterpret_cast<volatile uint32_t*>(f0Target + 0xB8) = 0u;
            MemoryBarrier();
            *reinterpret_cast<volatile uint64_t*>(f0Target + 0xB0) = useB0Ptr;
            MemoryBarrier();
            *reinterpret_cast<volatile uint32_t*>(f0Target + 0xB8) = useB0Ptr ? useB0Slice : 0u;
        }
        g_KuniPatchedMs.store(kuniMs, std::memory_order_release);
        return PatchStatus::Patched;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return diag.Fail("Exception");
    }
}

static PatchStatus SafePatchSawagiriActions(uint8_t* f0Dash, uint8_t* f0Sheathe,
                                            const uint8_t* f0Src16bc, const uint8_t* f0Src63e6,
                                            const uint8_t* f0Soumaki, PatchDiag& diag) {
    if (!f0Dash || !f0Sheathe || !f0Src16bc || !f0Src63e6 || !f0Soumaki)
        return diag.Fail("MissingActionOrSource");
    __try {
        if (detail::ReadField<const uint8_t*>(f0Dash + 0x20) == g_SawagiriDashD20 &&
            detail::ReadField<const uint8_t*>(f0Sheathe + 0x20) == g_SawagiriSheatheD20 &&
            detail::ReadField<const uint64_t*>(f0Dash + 0x40) == g_SawagiriDashAtkPtrs &&
            detail::ReadField<const uint64_t*>(f0Dash + 0x50) == g_SawagiriDashTrPtrs &&
            detail::ReadField<const uint64_t*>(f0Sheathe + 0x40) == g_SawagiriSheatheAtkPtrs &&
            detail::ReadField<uint16_t>(f0Dash + 0x4A) == 3 &&
            detail::ReadField<uint16_t>(f0Sheathe + 0x4A) == 2 &&
            detail::ReadField<uint16_t>(f0Sheathe + 0x5A) &&
            detail::ReadField<uint16_t>(f0Dash + 0x5A)) {
            return PatchStatus::AlreadyPatched;
        }

        const auto* src16bcD20 = detail::ReadField<const uint8_t*>(f0Src16bc + 0x20);
        const auto* src16bcTrPtrs = detail::ReadField<const uint64_t*>(f0Src16bc + 0x50);
        const uint16_t src16bcTrStart = detail::ReadField<uint16_t>(f0Src16bc + 0x58);
        const uint16_t src16bcTrCnt = detail::ReadField<uint16_t>(f0Src16bc + 0x5A);
        const uint32_t src16bcTrSlice = detail::ReadField<uint32_t>(f0Src16bc + 0x58);

        const auto* src63e6AtkPtrs = detail::ReadField<const uint64_t*>(f0Src63e6 + 0x40);
        const uint16_t src63e6AtkStart = detail::ReadField<uint16_t>(f0Src63e6 + 0x48);
        const uint16_t src63e6AtkCnt = detail::ReadField<uint16_t>(f0Src63e6 + 0x4A);

        const auto* srcSoumakiAtkPtrs = detail::ReadField<const uint64_t*>(f0Soumaki + 0x40);
        const uint16_t srcSoumakiAtkStart = detail::ReadField<uint16_t>(f0Soumaki + 0x48);
        const uint16_t srcSoumakiAtkCnt = detail::ReadField<uint16_t>(f0Soumaki + 0x4A);

        if (!src16bcD20 || !src16bcTrPtrs || src16bcTrCnt < 1 || src16bcTrCnt > 124 ||
            !src63e6AtkPtrs || src63e6AtkCnt < 2 ||
            !srcSoumakiAtkPtrs || srcSoumakiAtkCnt < 1) {
            return diag.Fail("InvalidSource");
        }

        const auto* srcProbeAtk0 = reinterpret_cast<const uint8_t*>(src63e6AtkPtrs[src63e6AtkStart + 0]);
        const auto* srcProbeAtk1 = reinterpret_cast<const uint8_t*>(src63e6AtkPtrs[src63e6AtkStart + 1]);
        const auto* srcSoumakiAtk0 = reinterpret_cast<const uint8_t*>(srcSoumakiAtkPtrs[srcSoumakiAtkStart + 0]);
        if (!srcProbeAtk0 || !srcProbeAtk1 || !srcSoumakiAtk0)
            return diag.Fail("MissingAttackRow");

        if (!BuildSawagiriDashD20(src16bcD20, g_cfg, g_SawagiriDashD20) ||
            !BuildSawagiriDashAtkRows(srcProbeAtk0, srcProbeAtk1, srcSoumakiAtk0, g_cfg, g_SawagiriDashAtkRows) ||
            !BuildSawagiriSheatheD20(src16bcD20, g_SawagiriSheatheD20) ||
            !BuildSawagiriSheatheAtkRows(srcSoumakiAtk0, g_cfg, g_SawagiriSheatheAtkRows)) {
            return diag.Fail("BuildAction");
        }

        const uint16_t dashTrCnt = BuildSawagiriDashTransitions(
            &src16bcTrPtrs[src16bcTrStart], src16bcTrCnt,
            g_SawagiriDashCtrlRow, g_SawagiriDashHitRow, g_SawagiriDashMissRow,
            g_SawagiriDashTrPtrs, 128);
        if (!dashTrCnt) return diag.Fail("BuildTransitions");

        for (size_t i = 0; i < 3; ++i)
            g_SawagiriDashAtkPtrs[i] = reinterpret_cast<uint64_t>(g_SawagiriDashAtkRows[i]);
        for (size_t i = 0; i < 2; ++i)
            g_SawagiriSheatheAtkPtrs[i] = reinterpret_cast<uint64_t>(g_SawagiriSheatheAtkRows[i]);

        const uint64_t srcB0Ptr = detail::ReadField<uint64_t>(f0Src16bc + 0xB0);
        const uint32_t srcB0Slice = detail::ReadField<uint32_t>(f0Src16bc + 0xB8);

        const auto commitF0 = [srcB0Ptr, srcB0Slice](
            uint8_t* f0, const uint8_t* d20, const uint64_t* atkPtrs, uint16_t atkCnt,
            uint64_t trPtr, uint32_t trSlice) {
            MemoryBarrier();
            *reinterpret_cast<volatile uint64_t*>(f0 + 0x20) = reinterpret_cast<uint64_t>(d20);
            MemoryBarrier();
            *reinterpret_cast<volatile uint32_t*>(f0 + 0x48) = 0u;
            MemoryBarrier();
            *reinterpret_cast<volatile uint64_t*>(f0 + 0x40) = reinterpret_cast<uint64_t>(atkPtrs);
            MemoryBarrier();
            *reinterpret_cast<volatile uint32_t*>(f0 + 0x48) = static_cast<uint32_t>(atkCnt) << 16;
            MemoryBarrier();
            *reinterpret_cast<volatile uint32_t*>(f0 + 0x58) = 0u;
            MemoryBarrier();
            *reinterpret_cast<volatile uint64_t*>(f0 + 0x50) = trPtr;
            MemoryBarrier();
            *reinterpret_cast<volatile uint32_t*>(f0 + 0x58) = trSlice;
            if (srcB0Ptr) {
                MemoryBarrier();
                *reinterpret_cast<volatile uint32_t*>(f0 + 0xB8) = 0u;
                MemoryBarrier();
                *reinterpret_cast<volatile uint64_t*>(f0 + 0xB0) = srcB0Ptr;
                MemoryBarrier();
                *reinterpret_cast<volatile uint32_t*>(f0 + 0xB8) = srcB0Slice;
            }
        };

        // Commit Stage 2 (0x6269) before Stage 1 (0x6268); vanilla 0x16BC remains untouched.
        commitF0(f0Sheathe, g_SawagiriSheatheD20, g_SawagiriSheatheAtkPtrs, 2u,
                 reinterpret_cast<uint64_t>(src16bcTrPtrs), src16bcTrSlice);
        commitF0(f0Dash, g_SawagiriDashD20, g_SawagiriDashAtkPtrs, 3u,
                 reinterpret_cast<uint64_t>(g_SawagiriDashTrPtrs),
                 static_cast<uint32_t>(dashTrCnt) << 16);
        return PatchStatus::Patched;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return diag.Fail("Exception");
    }
}

static PatchStatus SafePatchLBYRouter(uint8_t* f0Router, bool addGodai, bool addPurpleThunder,
                                      bool addSawagiri, PatchDiag& diag) {
    if (!f0Router) return diag.Fail("MissingRouter");
    __try {
        const auto* origPtrs = detail::ReadField<const uint64_t*>(f0Router + 0x50);
        const uint16_t origStart = detail::ReadField<uint16_t>(f0Router + 0x58);
        const uint16_t origCnt = detail::ReadField<uint16_t>(f0Router + 0x5A);
        diag.origCnt = origCnt;
        const bool isOurBuf = (origPtrs == g_LBYRouterPtrs[0] || origPtrs == g_LBYRouterPtrs[1]);
        if (!origPtrs || origCnt < 1 || origCnt > (isOurBuf ? 128u : 120u) ||
            (isOurBuf && origStart + origCnt > 128)) return diag.Fail("InvalidSlice");
        const uint64_t* rows = &origPtrs[origStart];

        const uint64_t godaiPtr = reinterpret_cast<uint64_t>(g_GodaiRouterRow);
        const uint64_t purplePtr = reinterpret_cast<uint64_t>(g_PurpleThunderLBYRow);
        const uint64_t sawagiriPtr = reinterpret_cast<uint64_t>(g_SawagiriLBYRow);
        const bool needGodai = addGodai && !RouterContainsRowPtr(rows, origCnt, godaiPtr);
        const bool needPurple = addPurpleThunder && !RouterContainsRowPtr(rows, origCnt, purplePtr);
        const bool needSawagiri = addSawagiri && !RouterContainsRowPtr(rows, origCnt, sawagiriPtr);
        if (!needGodai && !needPurple && !needSawagiri) return PatchStatus::AlreadyPatched;

        const uint8_t* templateRow = nullptr;
        for (uint16_t i = 0; i < origCnt; ++i) {
            if (rows[i] == godaiPtr || rows[i] == purplePtr || rows[i] == sawagiriPtr) continue;
            const auto* row = reinterpret_cast<const uint8_t*>(rows[i]);
            if (!row) continue;
            if (detail::ReadField<uint16_t>(row + 0x3C) == kSkillKeySoumaki) {
                templateRow = row;
                break;
            }
        }
        for (uint16_t i = 0; !templateRow && i < origCnt; ++i) {
            if (rows[i] != godaiPtr && rows[i] != purplePtr && rows[i] != sawagiriPtr)
                templateRow = reinterpret_cast<const uint8_t*>(rows[i]);
        }

        uint64_t desired[3]{};
        size_t desiredCnt = 0;
        if (needGodai) {
            BuildGodaiRintenRouterRow(templateRow, g_cfg, g_GodaiRouterRow);
            desired[desiredCnt++] = godaiPtr;
        }
        if (needPurple) {
            BuildPurpleThunderLBYRow(templateRow, g_cfg, g_PurpleThunderLBYRow);
            desired[desiredCnt++] = purplePtr;
        }
        if (needSawagiri) {
            BuildSawagiriLBYRow(templateRow, g_SawagiriLBYRow);
            desired[desiredCnt++] = sawagiriPtr;
        }

        uint64_t* dstBuf = (origPtrs == g_LBYRouterPtrs[0]) ? g_LBYRouterPtrs[1] : g_LBYRouterPtrs[0];
        const uint16_t newCnt = BuildRouterPtrsEnsuringRows(rows, origCnt, desired, desiredCnt, dstBuf, 128);
        if (!newCnt) return diag.Fail("Capacity");

        MemoryBarrier();
        *reinterpret_cast<volatile uint32_t*>(f0Router + 0x58) = 0u;
        MemoryBarrier();
        *reinterpret_cast<volatile uint64_t*>(f0Router + 0x50) =
            reinterpret_cast<uint64_t>(dstBuf);
        MemoryBarrier();
        *reinterpret_cast<volatile uint32_t*>(f0Router + 0x58) =
            static_cast<uint32_t>(newCnt) << 16;
        return PatchStatus::Patched;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return diag.Fail("Exception");
    }
}

static PatchStatus SafePatchDragonFlashSlashes(uint8_t* f0Target, const uint8_t* f0ZanteiSlashes, PatchDiag& diag) {
    if (!f0Target || !f0ZanteiSlashes) return diag.Fail("MissingActionOrSource");
    __try {
        const auto* curD20 = detail::ReadField<const uint8_t*>(f0Target + 0x20);
        const auto* curAtkPtrs = detail::ReadField<const uint64_t*>(f0Target + 0x40);
        if (curD20 == g_DragonFlashSlashD20 && curAtkPtrs == g_DragonFlashSlashAtkPtrs &&
            detail::ReadField<uint16_t>(f0Target + 0x4A) == 5 &&
            detail::ReadField<uint64_t>(f0Target + 0x50) && detail::ReadField<uint16_t>(f0Target + 0x5A))
            return PatchStatus::AlreadyPatched;

        const auto* srcD20 = detail::ReadField<const uint8_t*>(f0ZanteiSlashes + 0x20);
        if (!srcD20) return diag.Fail("MissingD20");
        const auto* srcAtkPtrs = detail::ReadField<const uint64_t*>(f0ZanteiSlashes + 0x40);
        const uint16_t srcAtkStart = detail::ReadField<uint16_t>(f0ZanteiSlashes + 0x48);
        const uint16_t srcAtkCnt = detail::ReadField<uint16_t>(f0ZanteiSlashes + 0x4A);
        if (!srcAtkPtrs || srcAtkCnt < 5) return diag.Fail("InvalidAttackSource");

        const uint64_t srcTrPtr = detail::ReadField<uint64_t>(f0ZanteiSlashes + 0x50);
        const uint32_t srcTrSlice = detail::ReadField<uint32_t>(f0ZanteiSlashes + 0x58);
        if (!srcTrPtr || (srcTrSlice >> 16) == 0u) return diag.Fail("InvalidTransitions");

        if (!BuildDragonFlashSlashD20(srcD20, g_DragonFlashSlashD20)) return diag.Fail("BuildD20");
        for (size_t k = 0; k < 5; ++k) {
            const auto* srcAtk = reinterpret_cast<const uint8_t*>(srcAtkPtrs[srcAtkStart + k]);
            if (!srcAtk) return diag.Fail("MissingAttackRow");
            std::memcpy(g_DragonFlashSlashAtkRows[k], srcAtk, kAttackRowSize);
            PatchDragonFlashSlashAtkRow(g_DragonFlashSlashAtkRows[k], g_cfg);
            g_DragonFlashSlashAtkPtrs[k] = reinterpret_cast<uint64_t>(g_DragonFlashSlashAtkRows[k]);
        }

        MemoryBarrier();
        *reinterpret_cast<volatile uint64_t*>(f0Target + 0x20) =
            reinterpret_cast<uint64_t>(g_DragonFlashSlashD20);
        MemoryBarrier();
        *reinterpret_cast<volatile uint32_t*>(f0Target + 0x48) = 0u;
        MemoryBarrier();
        *reinterpret_cast<volatile uint64_t*>(f0Target + 0x40) =
            reinterpret_cast<uint64_t>(g_DragonFlashSlashAtkPtrs);
        MemoryBarrier();
        *reinterpret_cast<volatile uint32_t*>(f0Target + 0x48) = 5u << 16;
        MemoryBarrier();
        *reinterpret_cast<volatile uint32_t*>(f0Target + 0x58) = 0u;
        MemoryBarrier();
        *reinterpret_cast<volatile uint64_t*>(f0Target + 0x50) = srcTrPtr;
        MemoryBarrier();
        *reinterpret_cast<volatile uint32_t*>(f0Target + 0x58) = srcTrSlice;
        return PatchStatus::Patched;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return diag.Fail("Exception");
    }
}

static PatchStatus SafePatchQuickLBXRouterForDragonFlash(uint8_t* f0Router, PatchDiag& diag) {
    if (!f0Router) return diag.Fail("MissingRouter");
    __try {
        const auto* origPtrs = detail::ReadField<const uint64_t*>(f0Router + 0x50);
        const uint16_t origStart = detail::ReadField<uint16_t>(f0Router + 0x58);
        const uint16_t origCnt = detail::ReadField<uint16_t>(f0Router + 0x5A);
        diag.origCnt = origCnt;
        if (origPtrs == g_QuickLBXRouterPtrs) {
            if (!origCnt || origCnt > 121) return diag.Fail("InvalidSlice");
            if (!origStart) return PatchStatus::AlreadyPatched;
            if (origStart != 1 || origCnt > 120) return diag.Fail("InvalidSlice");
            *reinterpret_cast<volatile uint32_t*>(f0Router + 0x58) = (origCnt + 1u) << 16;
            return PatchStatus::Patched;
        }
        if (!origPtrs || origCnt < 1 || origCnt > 120) return diag.Fail("InvalidSlice");
        const uint64_t* rows = &origPtrs[origStart];

        const uint8_t* templateRow = nullptr;
        for (uint16_t i = 0; i < origCnt; ++i) {
            const auto* row = reinterpret_cast<const uint8_t*>(rows[i]);
            if (!row) continue;
            if (detail::ReadField<uint32_t>(row + 0x3C) == kSkillKeyZanteiHeavy) {
                templateRow = row;
                break;
            }
        }
        if (!templateRow) templateRow = reinterpret_cast<const uint8_t*>(rows[0]);

        BuildDragonFlashQuickLBXRow(templateRow, g_cfg, g_DragonFlashQuickLBXRow);
        const uint64_t added[] = {reinterpret_cast<uint64_t>(g_DragonFlashQuickLBXRow)};
        const uint16_t newCnt =
            detail::InsertRowPtrs(rows, origCnt, 0, added, g_QuickLBXRouterPtrs, 128);
        if (!newCnt) return diag.Fail("Capacity");

        MemoryBarrier();
        *reinterpret_cast<volatile uint32_t*>(f0Router + 0x58) = 0u;
        MemoryBarrier();
        *reinterpret_cast<volatile uint64_t*>(f0Router + 0x50) =
            reinterpret_cast<uint64_t>(g_QuickLBXRouterPtrs);
        MemoryBarrier();
        *reinterpret_cast<volatile uint32_t*>(f0Router + 0x58) = static_cast<uint32_t>(newCnt) << 16;
        return PatchStatus::Patched;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return diag.Fail("Exception");
    }
}

static PatchStatus SafePatchDragonFlashDash(uint8_t* f0Dash, const uint8_t* f0YashaInstant, PatchDiag& diag) {
    if (!f0Dash) return diag.Fail("MissingAction");
    __try {
        bool changed = false;
        auto* d20 = detail::ReadField<uint8_t*>(f0Dash + 0x20);
        if (!d20) return diag.Fail("MissingD20");
        if (PatchDragonFlashDashD20(d20, g_cfg))
            changed = true;

        const auto* origAtkPtrs = detail::ReadField<const uint64_t*>(f0Dash + 0x40);
        if (origAtkPtrs != g_DragonFlashAtkPtrs) {
            const uint8_t* tmplAtk = nullptr;
            const auto findAtk0 = [](const uint8_t* f0) -> const uint8_t* {
                if (!f0) return nullptr;
                const auto* ptrs = detail::ReadField<const uint64_t*>(f0 + 0x40);
                const uint16_t st = detail::ReadField<uint16_t>(f0 + 0x48);
                const uint16_t cnt = detail::ReadField<uint16_t>(f0 + 0x4A);
                if (!ptrs || !cnt) return nullptr;
                return reinterpret_cast<const uint8_t*>(ptrs[st]);
            };
            tmplAtk = findAtk0(f0YashaInstant);
            if (!tmplAtk) tmplAtk = findAtk0(f0Dash);
            if (tmplAtk && BuildDragonFlashAtkRow(tmplAtk, g_cfg, g_DragonFlashAtkRow)) {
                g_DragonFlashAtkPtrs[0] = reinterpret_cast<uint64_t>(g_DragonFlashAtkRow);
                MemoryBarrier();
                *reinterpret_cast<volatile uint32_t*>(f0Dash + 0x48) = 0u;
                MemoryBarrier();
                *reinterpret_cast<volatile uint64_t*>(f0Dash + 0x40) =
                    reinterpret_cast<uint64_t>(g_DragonFlashAtkPtrs);
                MemoryBarrier();
                *reinterpret_cast<volatile uint32_t*>(f0Dash + 0x48) = 1u << 16;
                changed = true;
            }
        }

        const auto* origTrPtrs = detail::ReadField<const uint64_t*>(f0Dash + 0x50);
        if (origTrPtrs != g_DragonFlashDashPtrs) {
            const uint16_t origStart = detail::ReadField<uint16_t>(f0Dash + 0x58);
            const uint16_t origCnt = detail::ReadField<uint16_t>(f0Dash + 0x5A);
            if (origTrPtrs && origCnt > 0 && origCnt <= 254) {
                BuildDragonFlashFollowupRows(g_cfg, g_DragonFlashOnHitRow, g_DragonFlashMissRow);
                const uint16_t newCnt = BuildDragonFlashDashPtrArray(
                    &origTrPtrs[origStart], origCnt,
                    reinterpret_cast<uint64_t>(g_DragonFlashOnHitRow),
                    reinterpret_cast<uint64_t>(g_DragonFlashMissRow),
                    g_DragonFlashDashPtrs, 256);
                if (newCnt) {
                    MemoryBarrier();
                    *reinterpret_cast<volatile uint32_t*>(f0Dash + 0x58) = 0u;
                    MemoryBarrier();
                    *reinterpret_cast<volatile uint64_t*>(f0Dash + 0x50) =
                        reinterpret_cast<uint64_t>(g_DragonFlashDashPtrs);
                    MemoryBarrier();
                    *reinterpret_cast<volatile uint32_t*>(f0Dash + 0x58) =
                        static_cast<uint32_t>(newCnt) << 16;
                    changed = true;
                }
            }
        }
        if (detail::ReadField<const uint64_t*>(f0Dash + 0x40) != g_DragonFlashAtkPtrs ||
            detail::ReadField<uint16_t>(f0Dash + 0x4A) != 1 ||
            detail::ReadField<const uint64_t*>(f0Dash + 0x50) != g_DragonFlashDashPtrs ||
            !detail::ReadField<uint16_t>(f0Dash + 0x5A)) return diag.Fail("IncompleteDash");
        return changed ? PatchStatus::Patched : PatchStatus::AlreadyPatched;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return diag.Fail("Exception");
    }
}

static PatchStatus SafePatchAshinaIchimonji(uint8_t* f0Target, const uint8_t* f0ShadowMoon, PatchDiag& diag) {
    if (!f0Target || !f0ShadowMoon) return diag.Fail("MissingActionOrSource");
    __try {
        const auto* srcD20 = detail::ReadField<const uint8_t*>(f0ShadowMoon + 0x20);
        if (!srcD20 || detail::ReadField<uint32_t>(srcD20 + 0xDC) != kSkillKeyShadowMoon)
            return diag.Fail("InvalidShadowMoonD20");

        const auto* curAtkPtrs = detail::ReadField<const uint64_t*>(f0Target + 0x40);
        const auto* curD20 = detail::ReadField<const uint8_t*>(f0Target + 0x20);
        if (curAtkPtrs == g_AshinaAtkPtrs && curD20 == g_AshinaD20 &&
            detail::ReadField<uint16_t>(f0Target + 0x4A) == 3 &&
            detail::ReadField<uint64_t>(f0Target + 0x50) && detail::ReadField<uint16_t>(f0Target + 0x5A))
            return PatchStatus::AlreadyPatched;

        const auto* srcAtkPtrs = detail::ReadField<const uint64_t*>(f0ShadowMoon + 0x40);
        const uint16_t srcAtkStart = detail::ReadField<uint16_t>(f0ShadowMoon + 0x48);
        const uint16_t srcAtkCnt = detail::ReadField<uint16_t>(f0ShadowMoon + 0x4A);
        if (!srcAtkPtrs || srcAtkCnt < 3) return diag.Fail("InvalidAttackSource");

        for (size_t k = 0; k < 3; ++k) {
            const auto* srcAtk = reinterpret_cast<const uint8_t*>(srcAtkPtrs[srcAtkStart + k]);
            if (!srcAtk) return diag.Fail("MissingAttackRow");
            std::memcpy(g_AshinaAtkRows[k], srcAtk, kAttackRowSize);
            g_AshinaAtkPtrs[k] = reinterpret_cast<uint64_t>(g_AshinaAtkRows[k]);
        }
        PatchAshinaIchimonjiAtkRows(g_AshinaAtkRows[0], g_AshinaAtkRows[1], g_cfg);

        const uint64_t srcTrPtr = detail::ReadField<uint64_t>(f0ShadowMoon + 0x50);
        const uint32_t srcTrSlice = detail::ReadField<uint32_t>(f0ShadowMoon + 0x58);
        if (!srcTrPtr || (srcTrSlice >> 16) == 0u) return diag.Fail("InvalidTransitions");
        if (!BuildAshinaIchimonjiD20(srcD20, g_AshinaD20)) return diag.Fail("BuildD20");

        MemoryBarrier();
        *reinterpret_cast<volatile uint64_t*>(f0Target + 0x20) =
            reinterpret_cast<uint64_t>(g_AshinaD20);
        MemoryBarrier();
        *reinterpret_cast<volatile uint32_t*>(f0Target + 0x48) = 0u;
        MemoryBarrier();
        *reinterpret_cast<volatile uint64_t*>(f0Target + 0x40) =
            reinterpret_cast<uint64_t>(g_AshinaAtkPtrs);
        MemoryBarrier();
        *reinterpret_cast<volatile uint32_t*>(f0Target + 0x48) = 3u << 16;
        MemoryBarrier();
        *reinterpret_cast<volatile uint32_t*>(f0Target + 0x58) = 0u;
        MemoryBarrier();
        *reinterpret_cast<volatile uint64_t*>(f0Target + 0x50) = srcTrPtr;
        MemoryBarrier();
        *reinterpret_cast<volatile uint32_t*>(f0Target + 0x58) = srcTrSlice;
        return PatchStatus::Patched;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return diag.Fail("Exception");
    }
}

static PatchStatus SafePatchHoldYRouter(uint8_t* f0Router, bool addAshina, bool addShihogiri, bool addGodai,
                                        PatchDiag& diag) {
    if (!f0Router) return diag.Fail("MissingRouter");
    __try {
        const auto* origPtrs = detail::ReadField<const uint64_t*>(f0Router + 0x50);
        const uint16_t origStart = detail::ReadField<uint16_t>(f0Router + 0x58);
        const uint16_t origCnt = detail::ReadField<uint16_t>(f0Router + 0x5A);
        diag.origCnt = origCnt;
        const bool isOurBuf = (origPtrs == g_HoldYRouterPtrs[0] || origPtrs == g_HoldYRouterPtrs[1]);
        if (!origPtrs || origCnt < 4 || origCnt > (isOurBuf ? 128u : 120u) ||
            (isOurBuf && origStart + origCnt > 128)) return diag.Fail("InvalidSlice");
        const uint64_t* rows = &origPtrs[origStart];

        const uint64_t ashinaPtr = reinterpret_cast<uint64_t>(g_AshinaHoldYRow);
        const uint64_t shihogiriPtr = reinterpret_cast<uint64_t>(g_ShihogiriLBXRow);
        const uint64_t godaiPtr = reinterpret_cast<uint64_t>(g_GodaiRouterRow);
        const bool needAshina = addAshina && !RouterContainsRowPtr(rows, origCnt, ashinaPtr);
        const bool needShihogiri = addShihogiri && !RouterContainsRowPtr(rows, origCnt, shihogiriPtr);
        const bool needGodai = addGodai && !RouterContainsRowPtr(rows, origCnt, godaiPtr);
        if (!needAshina && !needShihogiri && !needGodai) return PatchStatus::AlreadyPatched;

        const uint8_t* templateRow = nullptr;
        for (uint16_t i = 0; i < origCnt; ++i) {
            if (rows[i] == ashinaPtr || rows[i] == shihogiriPtr || rows[i] == godaiPtr) continue;
            const auto* row = reinterpret_cast<const uint8_t*>(rows[i]);
            if (!row) continue;
            const uint16_t key = detail::ReadField<uint16_t>(row + 0x3C);
            if (key == kSkillKeyGyakufu || key == kSkillKeyKenki) {
                templateRow = row;
                break;
            }
        }
        for (uint16_t i = 0; !templateRow && i < origCnt; ++i) {
            if (rows[i] != ashinaPtr && rows[i] != shihogiriPtr && rows[i] != godaiPtr)
                templateRow = reinterpret_cast<const uint8_t*>(rows[i]);
        }

        uint64_t desired[3]{};
        size_t desiredCnt = 0;
        if (needAshina) {
            BuildAshinaHoldYRow(templateRow, g_AshinaHoldYRow);
            desired[desiredCnt++] = ashinaPtr;
        }
        if (needShihogiri) {
            BuildShihogiriLBXRow(templateRow, g_cfg, g_ShihogiriLBXRow);
            desired[desiredCnt++] = shihogiriPtr;
        }
        if (needGodai) {
            BuildGodaiRintenRouterRow(templateRow, g_cfg, g_GodaiRouterRow);
            desired[desiredCnt++] = godaiPtr;
        }

        uint64_t* dstBuf = (origPtrs == g_HoldYRouterPtrs[0]) ? g_HoldYRouterPtrs[1] : g_HoldYRouterPtrs[0];
        const uint16_t newCnt = BuildRouterPtrsEnsuringRows(rows, origCnt, desired, desiredCnt, dstBuf, 128);
        if (!newCnt) return diag.Fail("Capacity");

        MemoryBarrier();
        *reinterpret_cast<volatile uint32_t*>(f0Router + 0x58) = 0u;
        MemoryBarrier();
        *reinterpret_cast<volatile uint64_t*>(f0Router + 0x50) =
            reinterpret_cast<uint64_t>(dstBuf);
        MemoryBarrier();
        *reinterpret_cast<volatile uint32_t*>(f0Router + 0x58) =
            static_cast<uint32_t>(newCnt) << 16;
        return PatchStatus::Patched;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return diag.Fail("Exception");
    }
}

// Only our prepended entries can outlive a failed action or an evicted source bundle.
static void SafeWithdrawRouterRow(uint8_t* router, const uint8_t* row, uint64_t (*buffers)[128]) {
    if (!router) return;
    __try {
        const auto* ptrs = detail::ReadField<const uint64_t*>(router + 0x50);
        const uint16_t start = detail::ReadField<uint16_t>(router + 0x58);
        const uint16_t count = detail::ReadField<uint16_t>(router + 0x5A);
        if (start || !count || count > 128) return;
        if (!buffers) {
            if (ptrs == g_QuickLBXRouterPtrs)
                *reinterpret_cast<volatile uint32_t*>(router + 0x58) = ((count - 1u) << 16) | 1u;
            return;
        }
        if (ptrs != buffers[0] && ptrs != buffers[1]) return;
        for (uint16_t i = 0; i < count; ++i) {
            if (ptrs[i] != reinterpret_cast<uint64_t>(row)) continue;
            auto* dst = ptrs == buffers[0] ? buffers[1] : buffers[0];
            std::memcpy(dst, ptrs, i * sizeof(uint64_t));
            std::memcpy(dst + i, ptrs + i + 1, (count - i - 1) * sizeof(uint64_t));
            MemoryBarrier();
            *reinterpret_cast<volatile uint32_t*>(router + 0x58) = 0;
            MemoryBarrier();
            *reinterpret_cast<volatile uint64_t*>(router + 0x50) = reinterpret_cast<uint64_t>(dst);
            MemoryBarrier();
            *reinterpret_cast<volatile uint32_t*>(router + 0x58) = (count - 1u) << 16;
            return;
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {
    }
}

static bool SafeTryPatchActiveKatanaMoveset(uint8_t* f0Start, uint16_t f0Count, unsigned* applied,
                                           std::ostream& log) {
    *applied = 0;
    __try {
        uint8_t* f0LBXRouter = nullptr;
        uint8_t* f0LBYRouter = nullptr;
        uint8_t* f0YashaInstant = nullptr;
        uint8_t* f0ShadowMoon = nullptr;
        uint8_t* f0Shihogiri = nullptr;
        uint8_t* f0GodaiTarget = nullptr;
        uint8_t* f0HoldYRouter = nullptr;
        uint8_t* f0QuickLBXRouter = nullptr;
        uint8_t* f0DragonFlashDash = nullptr;
        uint8_t* f0DragonFlashSlashes = nullptr;
        uint8_t* f0ZanteiHeavySlashes = nullptr;
        uint8_t* f0AshinaAction = nullptr;
        uint8_t* f0SoumakiSlashes = nullptr;
        uint8_t* f0PurpleSpin = nullptr;
        uint8_t* f0SawagiriSlashSrc = nullptr;
        uint8_t* f0SawagiriProbeSrc = nullptr;
        uint8_t* f0SawagiriDash = nullptr;
        uint8_t* f0SawagiriSheathe = nullptr;

        for (uint16_t i = 0; i < f0Count; ++i) {
            uint8_t* f0 = f0Start + i * kF0RowStride;
            const uint32_t action = detail::ReadField<uint32_t>(f0);
            if (action == kActionLBXRouter) f0LBXRouter = f0;
            else if (action == kActionLBYRouter) f0LBYRouter = f0;
            else if (action == kActionYashaInstant) f0YashaInstant = f0;
            else if (action == kActionShadowMoon) f0ShadowMoon = f0;
            else if (action == kActionShihogiri) f0Shihogiri = f0;
            else if (action == kActionGodaiRinten) f0GodaiTarget = f0;
            else if (action == kActionHoldXRouter) f0HoldYRouter = f0;
            else if (action == kActionQuickLBXRouter) f0QuickLBXRouter = f0;
            else if (action == kActionDragonFlashDash) f0DragonFlashDash = f0;
            else if (action == kActionDragonFlashSlashes) f0DragonFlashSlashes = f0;
            else if (action == kActionZanteiHeavySlashes) f0ZanteiHeavySlashes = f0;
            else if (action == kActionAshinaIchimonji) f0AshinaAction = f0;
            else if (action == kActionSoumakiSlashes) f0SoumakiSlashes = f0;
            else if (action == kActionPurpleThunderSpin) f0PurpleSpin = f0;
            else if (action == kActionSawagiriSlashSrc) f0SawagiriSlashSrc = f0;
            else if (action == kActionSawagiriProbeSrc) f0SawagiriProbeSrc = f0;
            else if (action == kActionSawagiriDash) f0SawagiriDash = f0;
            else if (action == kActionSawagiriSheathe) f0SawagiriSheathe = f0;

            if (action == kActionTsubame2 && g_cfg.giantThrustEnabled && g_cfg.enableOnTsubame2) {
                if (SafePatchTransitions(f0, g_Tsubame2Ptrs, &g_Tsubame2Rows))
                    *applied |= kPatchedTsubame2;
            } else if (action == kActionTsubame1 && g_cfg.giantThrustEnabled && g_cfg.enableOnTsubame1) {
                if (SafePatchTransitions(f0, g_Tsubame1Ptrs, &g_Tsubame1Rows))
                    *applied |= kPatchedTsubame1;
            } else if (action == kActionShihogiri && g_cfg.fixTakumiDamage) {
                auto* d20 = detail::ReadField<uint8_t*>(f0 + 0x20);
                if (PatchShihogiriTakumiKey(d20))
                    *applied |= kPatchedShihogiriTakumi;
            } else if (action == kActionTenpu && g_cfg.tenpuFastEnabled) {
                auto* d20 = detail::ReadField<uint8_t*>(f0 + 0x20);
                const auto* atkPtrs = detail::ReadField<const uint64_t*>(f0 + 0x40);
                const uint16_t atkStart = detail::ReadField<uint16_t>(f0 + 0x48);
                const uint16_t atkCnt = detail::ReadField<uint16_t>(f0 + 0x4A);
                uint8_t* atk4 = (atkPtrs && atkCnt >= 5)
                    ? reinterpret_cast<uint8_t*>(atkPtrs[atkStart + 4])
                    : nullptr;
                if (PatchTenpuActionData(d20, atk4, g_cfg))
                    *applied |= kPatchedTenpuAction;
            } else if (action == kActionSheatheRouter && g_cfg.tenpuFastEnabled) {
                const auto* trPtrs = detail::ReadField<const uint64_t*>(f0 + 0x50);
                const uint16_t trStart = detail::ReadField<uint16_t>(f0 + 0x58);
                const uint16_t trCnt = detail::ReadField<uint16_t>(f0 + 0x5A);
                if (trPtrs && trCnt > 0 && trCnt <= 64 &&
                    PatchSheatheRouterForTenpu(&trPtrs[trStart], trCnt, g_cfg)) {
                    *applied |= kPatchedSheatheRouter;
                }
            } else if (g_cfg.tenpuFastEnabled && g_cfg.tenpuInstantKiPulseCast) {
                for (size_t s = 0; s < kFastSheatheCount; ++s) {
                    if (action == kFastSheatheActions[s]) {
                        if (SafePatchFastSheathe(f0, s))
                            *applied |= kPatchedFastSheathes;
                        break;
                    }
                }
            }
        }

        // Only the watcher owns this log mask. AlreadyPatched is ready but not a new write.
        static unsigned loggedFailures = 0;
        PatchDiag actionDiag{};
        const auto record = [&](PatchStatus status, unsigned bit, const char* skill,
                                const PatchDiag* router = nullptr) {
            if (status == PatchStatus::Patched) *applied |= bit;
            if (status != PatchStatus::Failed) return true;
            if (!(loggedFailures & bit)) {
                loggedFailures |= bit;
                if (router) {
                    log << "[Router] skill=" << skill << " id=0x" << std::hex << router->id
                        << std::dec << " origCnt=" << router->origCnt << " reason=" << router->reason;
                } else {
                    log << "[Action] skill=" << skill << " status=Failed reason=" << actionDiag.reason;
                }
                log << std::endl;
            }
            return false;
        };

        if (g_cfg.dragonFlashEnabled) {
            const bool slashes = record(SafePatchDragonFlashSlashes(f0DragonFlashSlashes, f0ZanteiHeavySlashes, actionDiag),
                                        kPatchedDragonFlashSlashes, "DragonFlashSlashes");
            if (slashes && record(SafePatchDragonFlashDash(f0DragonFlashDash, f0YashaInstant, actionDiag),
                                  kPatchedDragonFlashDash, "DragonFlashDash")) {
                PatchDiag diag{kActionQuickLBXRouter};
                record(SafePatchQuickLBXRouterForDragonFlash(f0QuickLBXRouter, diag),
                       kPatchedQuickLBXRouter, "DragonFlash", &diag);
            } else {
                SafeWithdrawRouterRow(f0QuickLBXRouter, g_DragonFlashQuickLBXRow, nullptr);
            }
        }

        const bool ashinaReady = g_cfg.ashinaIchimonjiEnabled &&
            record(SafePatchAshinaIchimonji(f0AshinaAction, f0ShadowMoon, actionDiag), kPatchedAshinaAction, "AshinaIchimonji");
        const bool godaiReady = g_cfg.godaiRintenEnabled && g_GodaiAssetsReady.load(std::memory_order_acquire) &&
            record(SafePatchGodaiRintenAction(f0GodaiTarget, f0Shihogiri, actionDiag), kPatchedGodaiAction, "GodaiRinten");
        const bool purpleThunderReady = g_cfg.purpleThunderEnabled && g_KuniAssetsReady.load(std::memory_order_acquire) &&
            record(SafePatchPurpleThunderKuniAction(f0PurpleSpin, f0SoumakiSlashes, actionDiag),
                   kPatchedPurpleThunderAction, "PurpleThunder");
        const bool sawagiriReady = g_cfg.sawagiriDashEnabled &&
            record(SafePatchSawagiriActions(f0SawagiriDash, f0SawagiriSheathe,
                                            f0SawagiriSlashSrc, f0SawagiriProbeSrc, f0SoumakiSlashes, actionDiag),
                   kPatchedSawagiriAction, "Sawagiri");
        const bool shihogiriReady = g_cfg.shihogiriEnabled && f0Shihogiri;

        if (g_cfg.ashinaIchimonjiEnabled && !ashinaReady)
            SafeWithdrawRouterRow(f0HoldYRouter, g_AshinaHoldYRow, g_HoldYRouterPtrs);
        if (g_cfg.godaiRintenEnabled && !godaiReady) {
            if (g_cfg.godaiRintenCommandSlot == 0x28u)
                SafeWithdrawRouterRow(f0LBXRouter, g_GodaiRouterRow, g_LBXRouterPtrs);
            else if (g_cfg.godaiRintenCommandSlot == 0x31u)
                SafeWithdrawRouterRow(f0LBYRouter, g_GodaiRouterRow, g_LBYRouterPtrs);
            else if (g_cfg.godaiRintenCommandSlot == 0x03u)
                SafeWithdrawRouterRow(f0HoldYRouter, g_GodaiRouterRow, g_HoldYRouterPtrs);
        }
        if (g_cfg.purpleThunderEnabled && !purpleThunderReady)
            SafeWithdrawRouterRow(f0LBYRouter, g_PurpleThunderLBYRow, g_LBYRouterPtrs);
        if (g_cfg.sawagiriDashEnabled && !sawagiriReady)
            SafeWithdrawRouterRow(f0LBYRouter, g_SawagiriLBYRow, g_LBYRouterPtrs);

        const bool addShihogiriOnLBX = shihogiriReady && g_cfg.shihogiriCommandSlot == 0x28u;
        const bool addGodaiOnLBX = godaiReady && g_cfg.godaiRintenCommandSlot == 0x28u;
        if (addShihogiriOnLBX || addGodaiOnLBX) {
            PatchDiag diag{kActionLBXRouter};
            const auto status = SafePatchLBXRouter(f0LBXRouter, addShihogiriOnLBX, addGodaiOnLBX, diag);
            if (addShihogiriOnLBX) record(status, kPatchedLBX, "Shihogiri", &diag);
            if (addGodaiOnLBX) record(status, kPatchedGodaiRouter, "GodaiRinten", &diag);
        }

        const bool addGodaiOnLBY = godaiReady && g_cfg.godaiRintenCommandSlot == 0x31u;
        if (addGodaiOnLBY || purpleThunderReady || sawagiriReady) {
            PatchDiag diag{kActionLBYRouter};
            const auto status = SafePatchLBYRouter(f0LBYRouter, addGodaiOnLBY, purpleThunderReady, sawagiriReady, diag);
            if (addGodaiOnLBY) record(status, kPatchedGodaiRouter, "GodaiRinten", &diag);
            if (purpleThunderReady) record(status, kPatchedPurpleThunderRouter, "PurpleThunder", &diag);
            if (sawagiriReady) record(status, kPatchedSawagiriRouter, "Sawagiri", &diag);
        }

        const bool addShihogiriOnHoldY = shihogiriReady && g_cfg.shihogiriCommandSlot == 0x03u;
        const bool addGodaiOnHoldY = godaiReady && g_cfg.godaiRintenCommandSlot == 0x03u;
        if (ashinaReady || addShihogiriOnHoldY || addGodaiOnHoldY) {
            PatchDiag diag{kActionHoldXRouter};
            const auto status = SafePatchHoldYRouter(f0HoldYRouter, ashinaReady, addShihogiriOnHoldY, addGodaiOnHoldY, diag);
            if (ashinaReady) record(status, kPatchedHoldYRouter, "AshinaIchimonji", &diag);
            if (addShihogiriOnHoldY) record(status, kPatchedLBX, "Shihogiri", &diag);
            if (addGodaiOnHoldY) record(status, kPatchedGodaiRouter, "GodaiRinten", &diag);
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        // Preserve any changes already made before the active moveset changed.
        return *applied != 0;
    }
    return *applied != 0;
}

static DWORD WINAPI ModWorkerThread(LPVOID) {
    std::wstring dir(32768, L'\0');
    const DWORD length = ::GetModuleFileNameW(g_SelfModule, dir.data(), static_cast<DWORD>(dir.size()));
    if (!length || length >= dir.size()) return 1;
    dir.resize(length);
    const auto slash = dir.find_last_of(L"\\/");
    if (slash == std::wstring::npos) return 1;
    dir.resize(slash + 1);

    const bool loaded = LoadConfig(dir + L"KatanaCustomSkills.ini");
    std::ofstream log((dir + L"KatanaCustomSkills.log").c_str(), std::ios::app);
    LogConfig(log, loaded);

    const uint8_t* textBase = nullptr;
    size_t textSize = 0;
    if (!SafeGetTextSection(::GetModuleHandleW(nullptr), &textBase, &textSize)) {
        log << "Unable to locate Nioh3.exe .text" << std::endl;
        return 1;
    }

    SkillTargets targets{};
    bool found = false;
    const DWORD scanStart = ::GetTickCount();
    constexpr DWORD timeoutMs = kScanAttempts * kPollMs;
    for (unsigned attempt = 0; attempt < kScanAttempts && !g_stopFlag.load(); ++attempt) {
        const DWORD tick = ::GetTickCount();
        if (tick - scanStart >= timeoutMs) break;
        if (SafeScanForTargets(textBase, textSize, &targets)) {
            found = true;
            break;
        }
        // Include the time spent scanning .text in each 250 ms interval.
        const DWORD elapsed = ::GetTickCount() - tick;
        if (elapsed < kPollMs) ::Sleep(kPollMs - elapsed);
    }
    if (g_stopFlag.load()) return 0;
    const auto logMatchCount = [&](const char* name, const char* pattern) {
        const size_t count = SafeAobMatchCount(textBase, textSize, pattern);
        log << "[AOB] name=" << name << " matchCount=";
        if (count == SIZE_MAX) log << "unreadable";
        else log << count;
        log << std::endl;
    };
    if (!found) {
        logMatchCount("ParamMgr", kAobParamMgr);
        logMatchCount("UnlockMgrRef", kAobUnlockMgrRef);
        logMatchCount("HasSkillLearned", kAobHasSkillLearned);
        logMatchCount("GetSkillLevel", kAobGetSkillLevel);
        logMatchCount("ActorMgr", kAobActorMgr);
        log << "Timed out waiting for five unique signatures in Nioh3.exe .text" << std::endl;
        return 1;
    }
    log << "Resolved all five signatures" << std::endl;
    if (!targets.fn_MasterSpawnEffect) logMatchCount("MasterSpawnEffect", kAobMasterSpawnEffect);
    if (!targets.fn_OnActionChange) logMatchCount("OnActionChange", kAobOnActionChange);
    if (!targets.fn_QueueHit) logMatchCount("QueueHit", kAobQueueHit);
    if (!targets.fn_ActorTeleportPos) logMatchCount("ActorTeleportPos", kAobActorTeleportPos);
    if (!targets.fn_ActorSyncRot) logMatchCount("ActorSyncRot", kAobActorSyncRot);
    if (!targets.fn_WorldRaycast) logMatchCount("WorldRaycast", kAobWorldRaycast);
    if (!targets.fn_GetLocalizedText) logMatchCount("GetLocalizedText", kAobGetLocalizedText);
    if (!g_GlobalResMgrPtrAddr) logMatchCount("GlobalResMgr", kAobGlobalResMgr);
    if (!targets.fn_LookupG1AInBank) logMatchCount("LookupG1AInBank", kAobLookupG1AInBank);
    if (!targets.fn_TmgGetClip) logMatchCount("TmgGetClip", kAobTmgGetClip);
    if (!targets.fn_AcquireBundle) logMatchCount("AcquireBundle", kAobAcquireBundle);
    if (!targets.fn_ReleaseBundle) logMatchCount("ReleaseBundle", kAobReleaseBundle);
    if (!targets.fn_GetLoadCtx) logMatchCount("GetLoadCtx", kAobGetLoadCtx);
    if (!targets.fn_LookupF0Row) logMatchCount("LookupF0Row", kAobLookupF0Row);

    const bool needSkillHooks = g_cfg.shihogiriEnabled ||
                                (g_cfg.ashinaIchimonjiEnabled && g_cfg.ashinaAutoUnlock) ||
                                (g_cfg.dragonFlashEnabled && g_cfg.dragonFlashAutoUnlock) ||
                                (g_cfg.godaiRintenEnabled && g_cfg.godaiAutoUnlock) ||
                                (g_cfg.purpleThunderEnabled && g_cfg.purpleThunderAutoUnlock) ||
                                (g_cfg.sawagiriDashEnabled && g_cfg.sawagiriAutoUnlock);
    const bool needC4Patch = g_cfg.shihogiriEnabled || g_cfg.ashinaIchimonjiEnabled ||
                             g_cfg.dragonFlashEnabled || g_cfg.godaiRintenEnabled ||
                             g_cfg.purpleThunderEnabled || g_cfg.sawagiriDashEnabled;

    if (needSkillHooks) {
        if (!SafeInstallSkillHooks(&targets)) {
            LogHookFailure(log, "IsSkillUnlocked", targets.fn_IsSkillUnlocked,
                           "4C 8B 19 44 0F B7 D2 33 C9 66 89 54 24 10 ?? ??");
            LogHookFailure(log, "HasSkillLearned", targets.fn_HasSkillLearned, kAobHasSkillLearned);
            LogHookFailure(log, "GetSkillLevel", targets.fn_GetSkillLevel, kAobGetSkillLevel);
            log << "Skill unlock hook installation failed (prologue mismatch or hook error)" << std::endl;
            return 1;
        }
        log << "Installed IsSkillUnlocked, HasSkillLearned and GetSkillLevel hooks" << std::endl;
    }

    if (g_cfg.dragonFlashEnabled || g_cfg.godaiRintenEnabled ||
        g_cfg.ashinaIchimonjiEnabled || g_cfg.purpleThunderEnabled ||
        g_cfg.sawagiriDashEnabled) {
        if (targets.fn_GetLocalizedText &&
            SafeInstallGetLocalizedTextHook(targets.fn_GetLocalizedText)) {
            log << "Installed GetLocalizedText hook for custom standalone skills" << std::endl;
        } else {
            LogHookFailure(log, "GetLocalizedText", targets.fn_GetLocalizedText, kAobGetLocalizedText);
            log << "Warning: GetLocalizedText hook unavailable; custom UI text may fall back"
                << std::endl;
        }
    }

    bool c4Patched = !needC4Patch;
    uint64_t c4Start = ::GetTickCount64();
    const char* lastC4Failure = nullptr;
    const auto watchParamTables = [&]() {
        HWND hwnd = g_gameHwnd.load();
        if (hwnd && !::IsWindow(hwnd)) {
            SafeRestoreParamTablesTemporarily(hwnd);
            return;
        }
        if (!hwnd) {
            const HWND retiring = g_retiringHwnd.load();
            if (retiring && !::IsWindow(retiring)) g_retiringHwnd.store(nullptr);
            hwnd = FindMainGameWindow();
            if (hwnd) g_gameHwnd.store(hwnd);
        }
        if (hwnd && !g_wndHook.load()) {
            const DWORD tid = ::GetWindowThreadProcessId(hwnd, nullptr);
            if (tid) {
                HHOOK hook = ::SetWindowsHookExW(WH_CALLWNDPROC, &GameWindowCallWndProc, nullptr, tid);
                if (!hook && g_SelfModule)
                    hook = ::SetWindowsHookExW(WH_CALLWNDPROC, &GameWindowCallWndProc, g_SelfModule, tid);
                ::AcquireSRWLockExclusive(&g_paramLock);
                const bool attached = hook && g_gameHwnd.load() == hwnd && !g_shuttingDown.load();
                if (attached) g_wndHook.store(hook);
                ::ReleaseSRWLockExclusive(&g_paramLock);
                if (!attached && hook) ::UnhookWindowsHookEx(hook);
                if (!::IsWindow(hwnd)) {
                    SafeRestoreParamTablesTemporarily(hwnd);
                    return;
                }
                if (attached) log << "[Window] WH_CALLWNDPROC attached hwnd=" << hwnd << std::endl;
            }
        }

        C4Diag diag{};
        ::AcquireSRWLockExclusive(&g_paramLock);
        const bool recovering = g_paramTablesPaused;
        if (g_shuttingDown.load() || (recovering && !g_wndHook.load()) || (!recovering && c4Patched)) {
            ::ReleaseSRWLockExclusive(&g_paramLock);
            return;
        }
        if (recovering && c4Patched) c4Start = ::GetTickCount64();
        c4Patched = !needC4Patch || SafeTryPatchC4(diag);
        if (c4Patched && recovering) {
            g_paramTablesPaused = false;
            g_windowPaused.store(false, std::memory_order_release);
        }
        ::ReleaseSRWLockExclusive(&g_paramLock);
        if (!c4Patched) {
            if (::GetTickCount64() - c4Start >= 5000 && lastC4Failure != diag.reason) {
                lastC4Failure = diag.reason;
                log << "[SafeTryPatchC4] reason=" << diag.reason << " c4Count=" << diag.count
                    << " stCount=" << diag.stCount << " ptrCount=" << diag.ptrCount
                    << " retrying=1" << std::endl;
            }
            return;
        }
        lastC4Failure = nullptr;
        if (recovering) log << "[Window] recovered hwnd=" << hwnd << " ParamMgr resumed" << std::endl;
        if (needC4Patch) log << "Patched C4/SkillText tables ("
            << (g_cfg.shihogiriEnabled ? "0x4743 " : "")
            << (g_cfg.dragonFlashEnabled ? "0xD701[new] " : "")
            << (g_cfg.godaiRintenEnabled ? "0xD702[new] " : "")
            << (g_cfg.ashinaIchimonjiEnabled ? "0xD703[new] " : "")
            << (g_cfg.purpleThunderEnabled ? "0xD704[new] " : "")
            << (g_cfg.sawagiriDashEnabled ? "0xD705[new]" : "") << ")" << std::endl;
    };
    while (!c4Patched && !g_stopFlag.load() && ::GetTickCount64() - c4Start < 5000) {
        watchParamTables();
        const uint64_t elapsed = ::GetTickCount64() - c4Start;
        if (!c4Patched && elapsed < 5000)
            ::Sleep(std::min<DWORD>(kPollMs, static_cast<DWORD>(5000 - elapsed)));
    }
    if (g_stopFlag.load()) return 0;

    bool tmgHookInstalled = false;
    bool g1aHookInstalled = false;
    if (g_cfg.godaiRintenEnabled || g_cfg.purpleThunderEnabled) {
        if (g_GlobalResMgrPtrAddr && targets.fn_TmgGetClip &&
            SafeInstallHookEx(&g_tmgGetClip, targets.fn_TmgGetClip,
                              reinterpret_cast<void*>(&hk_TmgGetClip),
                              kTmgGetClipPrologue, sizeof(kTmgGetClipPrologue))) {
            tmgHookInstalled = true;
            log << "Installed TMG_PACK GetClip hook for cross-bundle timelines" << std::endl;
        } else {
            if (g_GlobalResMgrPtrAddr) LogHookFailure(log, "TmgGetClip", targets.fn_TmgGetClip, kAobTmgGetClip);
            log << "Warning: TMG_PACK GetClip hook unavailable" << std::endl;
        }
        if (tmgHookInstalled && targets.fn_LookupG1AInBank &&
            SafeInstallHook(&g_lookupG1A, targets.fn_LookupG1AInBank,
                            reinterpret_cast<void*>(&hk_LookupG1AInBank), kLookupG1APrologue)) {
            g1aHookInstalled = true;
            log << "Installed LookupG1AInBank hook for cross-bundle animations (Godai / Kunimatsu)"
                << std::endl;
        } else {
            if (tmgHookInstalled) LogHookFailure(log, "LookupG1AInBank", targets.fn_LookupG1AInBank, kAobLookupG1AInBank);
            log << "Warning: LookupG1AInBank hook unavailable; cross-bundle skills will stay inactive"
                << std::endl;
        }
    }

    if (g_cfg.purpleThunderEnabled || g_cfg.godaiRintenEnabled) {
        if (targets.fn_AcquireBundle && targets.fn_ReleaseBundle && targets.fn_GetLoadCtx) {
            g_fnAcquireBundle.store(
                reinterpret_cast<AcquireBundleFn>(targets.fn_AcquireBundle),
                std::memory_order_release);
            g_fnReleaseBundle.store(
                reinterpret_cast<ReleaseBundleFn>(targets.fn_ReleaseBundle),
                std::memory_order_release);
            g_fnGetLoadCtx.store(
                reinterpret_cast<GetLoadCtxFn>(targets.fn_GetLoadCtx),
                std::memory_order_release);
            log << "Resolved on-demand bundle loader (AcquireBundle/ReleaseBundle/GetLoadCtx)"
                << std::endl;
        } else {
            log << "Warning: on-demand loader unavailable, cross-bundle skills require resident bundles"
                << std::endl;
        }
    }

    const bool needVfxHook = (g_cfg.tenpuFastEnabled && g_cfg.tenpuSyncVisualVfxScale) ||
                             (g_cfg.dragonFlashEnabled &&
                              (g_cfg.dragonFlashSyncVfxScale || g_cfg.dragonFlashExtraVfxPerWave > 0));
    if (needVfxHook) {
        if (targets.fn_MasterSpawnEffect &&
            SafeInstallHookEx(&g_masterSpawnEffect, targets.fn_MasterSpawnEffect,
                              reinterpret_cast<void*>(&hk_MasterSpawnEffect),
                              kMasterSpawnPrologue, sizeof(kMasterSpawnPrologue))) {
            log << "Installed MasterSpawnEffect VFX hook (tenpu="
                << ComputeTenpuWaveScale(g_cfg) << "x, dragonFlash="
                << ComputeDragonFlashVfxScale(g_cfg) << "x, dragonFlashArc="
                << ComputeDragonFlashSlashArcScale(g_cfg) << "x, dragonFlashExtraVfx="
                << g_cfg.dragonFlashExtraVfxPerWave << "/wave)" << std::endl;
        } else {
            LogHookFailure(log, "MasterSpawnEffect", targets.fn_MasterSpawnEffect, kAobMasterSpawnEffect);
            log << "Warning: MasterSpawnEffect VFX hook unavailable; hitbox and timing patches remain active"
                << std::endl;
        }
    }

    if (g_cfg.sawagiriDashEnabled) {
        if (targets.fn_LookupF0Row) {
            g_fnLookupF0Row.store(
                reinterpret_cast<LookupF0RowFn>(targets.fn_LookupF0Row),
                std::memory_order_release);
            log << "Resolved LookupF0RowByActionId for Sawagiri 0x16BD victim filter (0x"
                << std::hex << std::uppercase
                << reinterpret_cast<uintptr_t>(targets.fn_LookupF0Row) << std::dec << ")"
                << std::endl;
        } else {
            log << "Warning: LookupF0RowByActionId AOB unavailable; Sawagiri non-0x16BD probe filter inactive"
                << std::endl;
        }
    }

    const bool needDragonFlashTeleport = g_cfg.dragonFlashEnabled && g_cfg.dragonFlashTeleportOnHit;
    const bool needQueueHit = needDragonFlashTeleport || g_cfg.sawagiriDashEnabled;
    const bool needOnActionChange = needDragonFlashTeleport || g_cfg.purpleThunderEnabled || g_cfg.godaiRintenEnabled;
    bool onActionInstalled = false;
    if (needOnActionChange) {
        if (targets.fn_OnActionChange) {
            onActionInstalled = SafeInstallHookEx(
                &g_onActionChange, targets.fn_OnActionChange,
                reinterpret_cast<void*>(&hk_OnActionChange),
                kOnActionChangePrologue, sizeof(kOnActionChangePrologue));
            if (!onActionInstalled) LogHookFailure(log, "OnActionChange", targets.fn_OnActionChange, kAobOnActionChange);
        }
        if (g_cfg.purpleThunderEnabled || g_cfg.godaiRintenEnabled) {
            if (onActionInstalled) {
                log << "Installed OnActionChange hook for game-thread bundle acquisition"
                    << std::endl;
            } else {
                log << "Warning: OnActionChange hook unavailable; bundles will not auto-acquire"
                    << std::endl;
            }
        }
    }
    if (needQueueHit) {
        bool queueHitInstalled = false;
        if (targets.fn_QueueHit) {
            queueHitInstalled = SafeInstallHookEx(
                &g_queueHit, targets.fn_QueueHit,
                reinterpret_cast<void*>(&hk_QueueHit),
                kQueueHitPrologue, sizeof(kQueueHitPrologue));
            if (!queueHitInstalled) LogHookFailure(log, "QueueHit", targets.fn_QueueHit, kAobQueueHit);
        }
        if (needDragonFlashTeleport) {
            if (onActionInstalled && queueHitInstalled && targets.fn_ActorTeleportPos) {
                g_fnActorTeleportPos.store(
                    reinterpret_cast<ActorTeleportPosFn>(targets.fn_ActorTeleportPos),
                    std::memory_order_release);
                g_fnActorSyncRot.store(
                    reinterpret_cast<ActorSyncRotFn>(targets.fn_ActorSyncRot),
                    std::memory_order_release);
                g_fnWorldRaycast.store(
                    reinterpret_cast<WorldRaycastFn>(targets.fn_WorldRaycast),
                    std::memory_order_release);
                log << "Installed Dragon Flash hit-confirm behind-enemy teleport hooks (dist="
                    << g_cfg.dragonFlashBehindDistMeters << "m, physYaw=1, wallCheck="
                    << (targets.fn_WorldRaycast ? 1 : 0) << ", syncRot="
                    << (targets.fn_ActorSyncRot ? 1 : 0) << ")" << std::endl;
            } else {
                log << "Warning: Dragon Flash teleport signatures unavailable; dash->slash combo remains active"
                    << std::endl;
            }
        }
        if (g_cfg.sawagiriDashEnabled) {
            if (queueHitInstalled) {
                log << "Installed QueueHit hook for Sawagiri 0x16BD probe filtering" << std::endl;
            } else {
                log << "Warning: QueueHit hook unavailable; Sawagiri non-0x16BD probe filter inactive"
                    << std::endl;
            }
        }
    }

    const uint8_t* lastF0 = nullptr;
    uint64_t unresolvedSince = 0;
    bool loggedUnresolved = false;
    uint32_t loggedKuniAcquireState = 0, loggedDualSwAcquireState = 0;
    const char* lastKuniFailure = nullptr;
    const char* lastDualSwFailure = nullptr;
    const auto logAcquisition = [&](const BundleAcquireState& state, uint64_t key, uint32_t& last) {
        const uint32_t status = state.logState.load(std::memory_order_acquire);
        if (status == last) return;
        last = status;
        log << "[AcquireBundle] key=0x" << std::hex << key << std::dec
            << " state=" << (status == 1 ? "resident" : status == 2 ? "requested" : "retry")
            << " attempts=" << state.attempts.load() << " ptr=" << state.bundlePtr.load() << std::endl;
    };
    while (!g_stopFlag.load(std::memory_order_acquire) &&
           !g_shuttingDown.load(std::memory_order_acquire)) {
        if (g_logWindowPaused.exchange(false, std::memory_order_acq_rel)) {
            log << "[Window] WM_DESTROY paused patches, cleared asset refs, and released acquired bundles"
                << std::endl;
            lastF0 = nullptr;
            loggedKuniAcquireState = 0;
            loggedDualSwAcquireState = 0;
            lastKuniFailure = nullptr;
            lastDualSwFailure = nullptr;
        }
        watchParamTables();
        if (g_shuttingDown.load(std::memory_order_acquire)) break;
        if (g_windowPaused.load(std::memory_order_acquire)) {
            ::Sleep(kPollMs);
            continue;
        }

        KatanaTableDiag kat{};
        const bool resolved = SafeGetKatanaTable(kat);
        if (resolved || !kat.hasPlayer) {
            unresolvedSince = 0;
            loggedUnresolved = false;
        } else if (!unresolvedSince) {
            unresolvedSince = ::GetTickCount64();
        } else if (!loggedUnresolved && ::GetTickCount64() - unresolvedSince >= 5000) {
            loggedUnresolved = true;
            log << "[KatanaTable] unresolved subComp+0x1F0 firstId=0x" << std::hex
                << kat.firstId << std::dec << " count=" << kat.primaryCount
                << " GlobalResMgr.katVal=" << static_cast<const void*>(kat.katVal) << std::endl;
        }
        if (resolved && lastF0 != kat.f0Start) {
            log << "[KatanaTable] source=";
            if (kat.slotOffset) log << "subComp+0x" << std::hex << kat.slotOffset << std::dec;
            else log << "GlobalResMgr";
            log << " f0Start=" << static_cast<void*>(kat.f0Start) << " f0Count=" << kat.f0Count << std::endl;
        }
        lastF0 = kat.f0Start;
        logAcquisition(g_KuniAcq, kResKeyKunimatsu, loggedKuniAcquireState);
        logAcquisition(g_DualSwAcq, kResKeyDualSwords, loggedDualSwAcquireState);
        if (g_cfg.godaiRintenEnabled && g1aHookInstalled && tmgHookInstalled) {
            AssetRefreshDiag diag{};
            if (SafeRefreshDualSwGodaiAssets(diag) && diag.changed) {
                log << "Resolved Dual Swords assets in GlobalResMgr for Godai Rinten (anim=0x"
                    << std::hex << std::uppercase << g_GodaiAnimId.load()
                    << ", g1aHash=0x" << g_GodaiG1aHash.load() << std::dec << ")" << std::endl;
            }
            LogAssetFailure(log, "DualSwAssets", diag, lastDualSwFailure);
        }
        if (g_cfg.purpleThunderEnabled && g1aHookInstalled && tmgHookInstalled) {
            AssetRefreshDiag diag{};
            if (SafeRefreshKunimatsuAssets(diag) && diag.changed) {
                log << "Resolved genuine Kunimatsu assets in GlobalResMgr (key=0x"
                    << std::hex << std::uppercase << kResKeyKunimatsu
                    << ", action=0x" << kActionKuniPurpleThunder
                    << ", clip=0x" << kKuniPurpleThunderSrcClipId
                    << ", g1aHash=0x" << g_KuniG1aHash.load() << std::dec << ")" << std::endl;
            }
            LogAssetFailure(log, "KunimatsuAssets", diag, lastKuniFailure);
        }
        unsigned applied = 0;
        if (resolved && SafeTryPatchActiveKatanaMoveset(kat.f0Start, kat.f0Count, &applied, log)) {
            if (applied & kPatchedLBX) {
                const uint32_t shihogiriRouter =
                    (g_cfg.shihogiriCommandSlot == 0x03u) ? kActionHoldXRouter : kActionLBXRouter;
                log << "Patched Katana router (0x" << std::hex << std::uppercase << shihogiriRouter
                    << ", slot=0x" << g_cfg.shihogiriCommandSlot << std::dec << ") for Shihogiri"
                    << std::endl;
            }
            if (applied & kPatchedTsubame2)
                log << "Patched Tsubame-gaeshi II (0x630F) for Giant Thrust (0x"
                    << std::hex << std::uppercase << g_cfg.giantThrustAction << std::dec
                    << ", startFrame=" << ResolveGiantThrustStartFrame(g_cfg) << ")"
                    << std::endl;
            if (applied & kPatchedTsubame1)
                log << "Patched Tsubame-gaeshi I (0x630D) for Giant Thrust (0x"
                    << std::hex << std::uppercase << g_cfg.giantThrustAction << std::dec
                    << ", startFrame=" << ResolveGiantThrustStartFrame(g_cfg) << ")"
                    << std::endl;
            if (applied & kPatchedShihogiriTakumi)
                log << "Patched Shihogiri (0x6339) d20+0xDC -> 0x4743 for Takumi red-number damage"
                    << std::endl;
            if (applied & kPatchedTenpuAction)
                log << "Patched Tenpu - Fast (0x6402) speed curve and final wave radius ("
                    << g_cfg.tenpuFinalWaveRadiusMeters << "m, u38=" << ComputeTenpuWaveU38(g_cfg)
                    << ")" << std::endl;
            if (applied & kPatchedSheatheRouter)
                log << "Patched Sheathe Router (0x638B) Tenpu entry frame -> "
                    << g_cfg.tenpuEntryStartFrame << std::endl;
            if (applied & kPatchedFastSheathes)
                log << "Patched Ki Pulse fast-sheathe actions for instant Tenpu cast" << std::endl;
            if (applied & kPatchedDragonFlashSlashes)
                log << "Patched Dragon Flash enlarged 5-slash (0x6316 from 0x63DC) radius="
                    << g_cfg.dragonFlashSlashRadiusMeters << "m (u38="
                    << ComputeDragonFlashSlashU38(g_cfg) << ", u3A="
                    << ComputeDragonFlashSlashU3A(g_cfg) << ", vfx="
                    << ComputeDragonFlashVfxScale(g_cfg) << "x)" << std::endl;
            if (applied & kPatchedDragonFlashDash)
                log << "Patched Dragon Flash dash-thrust (0x6392) -> enlarged 5-slash (0x6316)"
                    << std::endl;
            if (applied & kPatchedQuickLBXRouter)
                log << "Patched Quick Attack + LB+X router (0x638F) prepended 0xD701 -> 0x6392 (startFrame="
                    << g_cfg.dragonFlashDashStartFrame << "; vanilla 0xCCF6 untouched)" << std::endl;
            if (applied & kPatchedAshinaAction)
                log << "Patched Ashina Style - Ichimonji (0x6407 from 0x6335) MV=("
                    << g_cfg.ashinaHit1HpMv << "+" << g_cfg.ashinaHit2HpMv << " HP, "
                    << g_cfg.ashinaHit1KiMv << "+" << g_cfg.ashinaHit2KiMv << " Ki)" << std::endl;
            if (applied & kPatchedHoldYRouter)
                log << "Patched Hold Y router (0x638C) for Ashina Style - Ichimonji "
                    << "(0xD703 -> 0x6407; vanilla 0x6CB8 untouched)" << std::endl;
            if (applied & kPatchedGodaiAction)
                log << "Patched Godai Rinten (0x6359 from DualSw 0x63F6) with remapped left-hand hitboxes"
                    << " startupSpeed=" << g_cfg.godaiStartupSpeedPct << "%" << std::endl;
            if (applied & kPatchedGodaiRouter)
                log << "Patched Katana router (slot=0x" << std::hex << std::uppercase
                    << g_cfg.godaiRintenCommandSlot << std::dec
                    << ") for standalone Godai Rinten (0xD702 -> 0x6359)"
                    << " startFrame=" << g_cfg.godaiEntryStartFrame << std::endl;
            if (applied & kPatchedPurpleThunderAction)
                log << "Patched Purple Thunder Soumaki (0x635C from genuine Kunimatsu 0x4E81, clip=0x"
                    << std::hex << std::uppercase << kAnimKuniPurpleThunder
                    << "->0x" << kKuniPurpleThunderSrcClipId
                    << ", g1aHash=0x" << g_KuniG1aHash.load() << std::dec
                    << ", spinSpeed=" << g_cfg.purpleThunderSpinSpeedPct << "%"
                    << ", boltWindupSpeed=" << g_cfg.purpleThunderLightningWindupSpeedPct << "%"
                    << ", outerRadius=" << g_cfg.purpleThunderLightningRadiusMeters << "m)"
                    << std::endl;
            if (applied & kPatchedPurpleThunderRouter)
                log << "Patched LB+Y router (0x06B0, slot=0x31) for standalone Purple Thunder Soumaki "
                    << "(0xD704 -> 0x635C; vanilla 0xAC06 untouched)" << std::endl;
            if (applied & kPatchedSawagiriAction)
                log << "Patched Sawagiri Dash (0x6268 dash -> 0x16BC native ctrl [0x0013] / "
                    << "0x6269 sheathe [0x0011] -> 0x63E5, dashSpeed="
                    << g_cfg.sawagiriDashSpeedPct << "%, hitRad="
                    << g_cfg.sawagiriHitRadiusCm << "cm, finishRad="
                    << g_cfg.sawagiriFinishRadiusCm << "cm)" << std::endl;
            if (applied & kPatchedSawagiriRouter)
                log << "Patched LB+Y router (0x06B0, slot=0x31) for standalone Sawagiri Dash "
                    << "(0xD705 -> 0x6268; vanilla 0xF2F5 untouched)" << std::endl;
        }
        ::Sleep(kPollMs);
    }
    if (g_shuttingDown.load(std::memory_order_acquire)) {
        log << "Shutdown detected; restored original ParamMgr pointers and stopped worker thread"
            << std::endl;
    }
    return 0;
}

static void StartPluginOnce() {
    static std::atomic_flag g_started = ATOMIC_FLAG_INIT;
    if (g_started.test_and_set()) return;
    HANDLE worker = ::CreateThread(nullptr, 0, ModWorkerThread, nullptr, 0, nullptr);
    if (worker) ::CloseHandle(worker);
}

} // namespace

extern "C" void nioh3_plugin_initialize(void) {
    StartPluginOnce();
}

BOOL WINAPI DllMain(HMODULE hMod, DWORD reason, LPVOID lpvReserved) {
    if (reason == DLL_PROCESS_ATTACH) {
        g_SelfModule = hMod;
        ::DisableThreadLibraryCalls(hMod);
        StartPluginOnce();
    } else if (reason == DLL_PROCESS_DETACH) {
        g_stopFlag.store(true, std::memory_order_release);
        g_shuttingDown.store(true, std::memory_order_release);
        SafeRestoreOriginalParamTables(lpvReserved != nullptr);
        if (lpvReserved != nullptr) {
            // Process is terminating: OS reclaims all pages and worker threads are stopped.
            // Never call VirtualProtect/VirtualFree under Loader Lock during process exit.
            g_unlock.hook.AbandonOnProcessExit();
            g_learned.hook.AbandonOnProcessExit();
            g_level.hook.AbandonOnProcessExit();
            g_masterSpawnEffect.hook.AbandonOnProcessExit();
            g_onActionChange.hook.AbandonOnProcessExit();
            g_queueHit.hook.AbandonOnProcessExit();
            g_getLocalizedText.hook.AbandonOnProcessExit();
            g_lookupG1A.hook.AbandonOnProcessExit();
            g_tmgGetClip.hook.AbandonOnProcessExit();
        }
    }
    return TRUE;
}
