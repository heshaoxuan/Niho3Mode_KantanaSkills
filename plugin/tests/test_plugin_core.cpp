#include "../katana_mod/katana_core.h"

#include <cstdio>
#include <cstring>
#include <cstdint>
#include <vector>
#include <string>

#if !defined(_M_X64) && !defined(__x86_64__)
#error The live trampoline test requires Windows x64.
#endif

namespace {

using namespace katana_mod;

#define CHECK(cond)                                                       \
    do {                                                                  \
        if (!(cond)) {                                                    \
            std::printf("  %s:%d: %s\n", __func__, __LINE__, #cond);      \
            return false;                                                 \
        }                                                                 \
    } while (false)

uint16_t read_u16(const uint8_t* p) {
    uint16_t value;
    std::memcpy(&value, p, sizeof(value));
    return value;
}

void write_u16(uint8_t* p, uint16_t value) {
    std::memcpy(p, &value, sizeof(value));
}

uint32_t read_u32(const uint8_t* p) {
    uint32_t value;
    std::memcpy(&value, p, sizeof(value));
    return value;
}

void write_u32(uint8_t* p, uint32_t value) {
    std::memcpy(p, &value, sizeof(value));
}

uint64_t read_u64(const uint8_t* p) {
    uint64_t value;
    std::memcpy(&value, p, sizeof(value));
    return value;
}

void write_u64(uint8_t* p, uint64_t value) {
    std::memcpy(p, &value, sizeof(value));
}

float read_f32(const uint8_t* p) {
    float value;
    std::memcpy(&value, p, sizeof(value));
    return value;
}

void write_f32(uint8_t* p, float value) {
    std::memcpy(p, &value, sizeof(value));
}

bool test_ini_parser() {
    const auto defaults = ParseIniConfig("");
    CHECK(defaults.shihogiriEnabled);
    CHECK(defaults.shihogiriCommandSlot == 0x28);
    CHECK(defaults.allowHighStance);
    CHECK(defaults.allowMidStance);
    CHECK(defaults.allowLowStance);
    CHECK(defaults.shihogiriTargetAction == 0x6339);
    CHECK(defaults.fixTakumiDamage);
    CHECK(defaults.giantThrustEnabled);
    CHECK(defaults.enableOnTsubame2);
    CHECK(!defaults.enableOnTsubame1);
    CHECK(defaults.giantThrustAction == 0x6404);
    CHECK(defaults.giantThrustStartFrame == 0);
    CHECK(defaults.bufferStartFrame == 10);
    CHECK(defaults.cancelStartFrame == 22);
    CHECK(!defaults.requireYashaUnlocked);
    CHECK(defaults.tenpuFastEnabled);
    CHECK(std::fabs(defaults.tenpuFinalWaveRadiusMeters - 15.0f) < 0.001f);
    CHECK(defaults.tenpuStartupSpeedPct == 260);
    CHECK(defaults.tenpuEntryStartFrame == 20);
    CHECK(defaults.tenpuInstantKiPulseCast);
    CHECK(defaults.tenpuSyncVisualVfxScale);
    CHECK(defaults.dragonFlashEnabled);
    CHECK(defaults.dragonFlashAllowHighStance && defaults.dragonFlashAllowMidStance && defaults.dragonFlashAllowLowStance);
    CHECK(defaults.dragonFlashAutoUnlock);
    CHECK(defaults.dragonFlashDashStartFrame == 24);
    CHECK(defaults.dragonFlashDashSpeedPct == 180);
    CHECK(defaults.dragonFlashDashHitRadiusCm == 55);
    CHECK(defaults.dragonFlashSlashStartFrame == 56);
    CHECK(defaults.dragonFlashTeleportOnHit);
    CHECK(std::fabs(defaults.dragonFlashBehindDistMeters - 1.6f) < 0.001f);
    CHECK(std::fabs(defaults.dragonFlashSlashRadiusMeters - 5.0f) < 0.001f);
    CHECK(defaults.dragonFlashSyncVfxScale);
    CHECK(defaults.ashinaIchimonjiEnabled);
    CHECK(defaults.ashinaAllowHighStance && !defaults.ashinaAllowMidStance && !defaults.ashinaAllowLowStance);
    CHECK(defaults.ashinaHit1HpMv == 70 && defaults.ashinaHit1KiMv == 32);
    CHECK(defaults.ashinaHit2HpMv == 164 && defaults.ashinaHit2KiMv == 76);
    CHECK(defaults.godaiRintenEnabled);
    CHECK(defaults.godaiRintenCommandSlot == 0x28);
    CHECK(defaults.godaiAllowHighStance && defaults.godaiAllowMidStance && defaults.godaiAllowLowStance);
    CHECK(defaults.godaiAutoUnlock);

    const std::string ini =
        " \t[ Shihogiri ]  \r\n"
        "  Enabled = 0 \r\n"
        "  CommandSlot = 0x03 ; Hold X slot\r\n"
        "  AllowMidStance = false  ; leave high and low enabled\r\n"
        "  TargetAction = 25389\r\n"
        "  TargetAction \t=  0x6339  # override the decimal action\r\n"
        "  FixTakumiDamage = 0\r\n"
        "  ; TargetAction = 0x632D\r\n"
        "\t[ GiantThrust ]  \r\n"
        "  Action = 0x632F ; max charge\r\n"
        "  StartFrame = 24\r\n"
        "  # Action = 0x632E\r\n"
        "  EnableOnTsubame1 = 1\r\n"
        "  EnableOnTsubame2 = 0\r\n"
        "  RequireYashaUnlocked = true\r\n"
        "  BufferStartFrame \t=  12  # decimal\r\n"
        "  CancelStartFrame = 27  \r\n"
        "[TenpuFast]\r\n"
        "  Enabled = 1\r\n"
        "  FinalWaveRadiusMeters = 18.5\r\n"
        "  StartupSpeedPct = 300\r\n"
        "  EntryStartFrame = 22\r\n"
        "  InstantKiPulseCast = false\r\n"
        "  SyncVisualVfxScale = 0\r\n"
        "[DragonFlash]\r\n"
        "  Enabled = 1\r\n"
        "  AllowHighStance = 0\r\n"
        "  AllowMidStance = 1\r\n"
        "  AllowLowStance = 1\r\n"
        "  AutoUnlock = false\r\n"
        "  DashStartFrame = 28\r\n"
        "  DashSpeedPct = 210\r\n"
        "  DashHitRadiusCm = 65\r\n"
        "  SlashStartFrame = 70\r\n"
        "  TeleportOnHit = 0\r\n"
        "  BehindDistanceMeters = 2.1\r\n"
        "  SlashRadiusMeters = 7.5\r\n"
        "  SyncVfxScale = 0\r\n"
        "[AshinaIchimonji]\r\n"
        "  Enabled = 1\r\n"
        "  AllowHighStance = 1\r\n"
        "  AllowMidStance = 1\r\n"
        "  AllowLowStance = 0\r\n"
        "  Hit1HpMv = 80\r\n"
        "  Hit1KiMv = 40\r\n"
        "  Hit2HpMv = 154\r\n"
        "  Hit2KiMv = 68\r\n"
        "[GodaiRinten]\r\n"
        "  Enabled = 1\r\n"
        "  CommandSlot = 0x31\r\n"
        "  AllowHighStance = 1\r\n"
        "  AllowMidStance = 0\r\n"
        "  AllowLowStance = 1\r\n"
        "  AutoUnlock = false\r\n";
    const auto cfg = ParseIniConfig(ini);
    CHECK(!cfg.shihogiriEnabled);
    CHECK(cfg.shihogiriCommandSlot == 0x03);
    CHECK(cfg.allowHighStance && !cfg.allowMidStance && cfg.allowLowStance);
    CHECK(cfg.shihogiriTargetAction == 0x6339);
    CHECK(!cfg.fixTakumiDamage);
    CHECK(cfg.giantThrustEnabled);
    CHECK(cfg.giantThrustAction == 0x632F);
    CHECK(cfg.giantThrustStartFrame == 24);
    CHECK(cfg.enableOnTsubame1 && !cfg.enableOnTsubame2);
    CHECK(cfg.requireYashaUnlocked);
    CHECK(cfg.bufferStartFrame == 12);
    CHECK(cfg.cancelStartFrame == 27);
    CHECK(cfg.tenpuFastEnabled);
    CHECK(std::fabs(cfg.tenpuFinalWaveRadiusMeters - 18.5f) < 0.001f);
    CHECK(cfg.tenpuStartupSpeedPct == 300);
    CHECK(cfg.tenpuEntryStartFrame == 22);
    CHECK(!cfg.tenpuInstantKiPulseCast);
    CHECK(!cfg.tenpuSyncVisualVfxScale);
    CHECK(cfg.dragonFlashEnabled);
    CHECK(!cfg.dragonFlashAllowHighStance && cfg.dragonFlashAllowMidStance && cfg.dragonFlashAllowLowStance);
    CHECK(!cfg.dragonFlashAutoUnlock);
    CHECK(cfg.dragonFlashDashStartFrame == 28);
    CHECK(cfg.dragonFlashDashSpeedPct == 210);
    CHECK(cfg.dragonFlashDashHitRadiusCm == 65);
    CHECK(cfg.dragonFlashSlashStartFrame == 70);
    CHECK(!cfg.dragonFlashTeleportOnHit);
    CHECK(std::fabs(cfg.dragonFlashBehindDistMeters - 2.1f) < 0.001f);
    CHECK(std::fabs(cfg.dragonFlashSlashRadiusMeters - 7.5f) < 0.001f);
    CHECK(!cfg.dragonFlashSyncVfxScale);
    CHECK(cfg.ashinaIchimonjiEnabled);
    CHECK(cfg.ashinaAllowHighStance && cfg.ashinaAllowMidStance && !cfg.ashinaAllowLowStance);
    CHECK(cfg.ashinaHit1HpMv == 80 && cfg.ashinaHit1KiMv == 40);
    CHECK(cfg.ashinaHit2HpMv == 154 && cfg.ashinaHit2KiMv == 68);
    CHECK(cfg.godaiRintenEnabled);
    CHECK(cfg.godaiRintenCommandSlot == 0x31);
    CHECK(cfg.godaiAllowHighStance && !cfg.godaiAllowMidStance && cfg.godaiAllowLowStance);
    CHECK(!cfg.godaiAutoUnlock);

    const auto clamped = ParseIniConfig(
        "[TenpuFast]\nFinalWaveRadiusMeters=99\nStartupSpeedPct=10\nEntryStartFrame=99\n"
        "[DragonFlash]\nDashStartFrame=99\nDashSpeedPct=10\nDashHitRadiusCm=999\n"
        "SlashStartFrame=200\nBehindDistanceMeters=9.9\nSlashRadiusMeters=99\n"
        "[AshinaIchimonji]\nHit1HpMv=0\nHit2HpMv=999\n");
    CHECK(std::fabs(clamped.tenpuFinalWaveRadiusMeters - 24.0f) < 0.001f);
    CHECK(clamped.tenpuStartupSpeedPct == 60);
    CHECK(clamped.tenpuEntryStartFrame == 45);
    CHECK(clamped.dragonFlashDashStartFrame == 38);
    CHECK(clamped.dragonFlashDashSpeedPct == 80);
    CHECK(clamped.dragonFlashDashHitRadiusCm == 150);
    CHECK(clamped.dragonFlashSlashStartFrame == 100);
    CHECK(std::fabs(clamped.dragonFlashBehindDistMeters - 3.5f) < 0.001f);
    CHECK(std::fabs(clamped.dragonFlashSlashRadiusMeters - 12.0f) < 0.001f);
    CHECK(clamped.ashinaHit1HpMv == 1);
    CHECK(clamped.ashinaHit2HpMv == 500);

    const auto invalidSlot = ParseIniConfig(
        "[Shihogiri]\nCommandSlot=0x99\n[GodaiRinten]\nCommandSlot=0x99\n");
    CHECK(invalidSlot.shihogiriCommandSlot == 0x28);
    CHECK(invalidSlot.godaiRintenCommandSlot == 0x28);

    const auto decimal = ParseIniConfig(
        "[Shihogiri]\nTargetAction=25389\n[GiantThrust]\nAction=25391\n");
    CHECK(decimal.shihogiriTargetAction == 0x632D);
    CHECK(decimal.giantThrustAction == 0x632F);

    const auto zero = ParseIniConfig(
        "[GiantThrust]\nBufferStartFrame=0\nCancelStartFrame=0\n");
    CHECK(zero.bufferStartFrame == 1);
    CHECK(zero.cancelStartFrame == 2);

    const auto equal = ParseIniConfig(
        "[GiantThrust]\nBufferStartFrame=14\nCancelStartFrame=14\n");
    CHECK(equal.bufferStartFrame == 14);
    CHECK(equal.cancelStartFrame == 15);

    const auto earlier = ParseIniConfig(
        "[GiantThrust]\nCancelStartFrame=5\nBufferStartFrame=19\n");
    CHECK(earlier.bufferStartFrame == 19);
    CHECK(earlier.cancelStartFrame == 20);
    return true;
}

bool test_aob_and_rip() {
    const uint8_t bytes[] = {
        0xDE, 0xAD, 0xBE, 0xEF,
        0x48, 0x8B, 0x05, 0x12, 0x34, 0x56, 0x78, 0xC3,
        0xDE, 0xAD, 0xBE, 0xEF
    };
    size_t outMatchCount = 0;
    const auto* match = FindUniqueAob(bytes, sizeof(bytes),
                                      "48 8B 05 ?? ?? ?? ?? C3", &outMatchCount);
    CHECK(match == bytes + 4);
    CHECK(outMatchCount == 1);
    CHECK(FindUniqueAob(bytes, sizeof(bytes), "DE AD BE EF", &outMatchCount) == nullptr);
    CHECK(outMatchCount == 2);
    CHECK(FindUniqueAob(bytes, sizeof(bytes), "DE AD BE 00", &outMatchCount) == nullptr);
    CHECK(outMatchCount == 0);

    const auto* instrEnd = match + 7;
    CHECK(DecodeRipRel32(instrEnd, 4) == reinterpret_cast<uintptr_t>(bytes + 15));
    CHECK(DecodeRipRel32(instrEnd, -9) == reinterpret_cast<uintptr_t>(bytes + 2));
    return true;
}

bool test_c4_patch() {
    constexpr size_t rowOffset = 8 + 3 * 0xC4;
    std::vector<uint8_t> table(8 + 5 * 0xC4, 0);
    write_u32(table.data() + 4, 5);
    auto* row = table.data() + rowOffset;
    const uint16_t skillKey = 0x4743;
    std::memcpy(row + 0x18, &skillKey, sizeof(skillKey));
    write_u32(row + 0x1C, 0x00000408);
    write_u16(row + 0x20, 0x578B);
    // Both slots, all three stances, weapon type and category start at zero.
    auto nonKatana = table;
    nonKatana[rowOffset + 0xAC] = 0x01;

    // Nonzero sentinels make omitted backup writes observable even for zero fields.
    C4Backup outBackup{};
    outBackup.slot1 = outBackup.slot2 = 0xFFFFFFFFu;
    outBackup.high = outBackup.mid = outBackup.low = 0xFF;
    CHECK(PatchC4ShihogiriRow(table.data(), ModConfig{}, outBackup));
    CHECK(read_u32(row + 0x1C) == 0x00100404);
    CHECK(outBackup.prereq == 0x578B && read_u16(row + 0x20) == 0);
    CHECK(read_u32(row + 0x2C) == 0x28);
    CHECK(read_u32(row + 0x30) == 0x28);
    CHECK(row[0xBA] == 1);
    CHECK(row[0xBB] == 1);
    CHECK(row[0xBC] == 1);
    CHECK(outBackup.valid);
    CHECK(outBackup.row == row);
    CHECK(outBackup.flags == 0x00000408);
    CHECK(outBackup.slot1 == 0 && outBackup.slot2 == 0);
    CHECK(outBackup.high == 0 && outBackup.mid == 0 && outBackup.low == 0);

    ModConfig holdXCfg{};
    holdXCfg.shihogiriCommandSlot = 0x03;
    CHECK(PatchC4ShihogiriRow(table.data(), holdXCfg, outBackup));
    CHECK(read_u32(row + 0x2C) == 0x03);
    CHECK(read_u32(row + 0x30) == 0x03);
    CHECK(RestoreC4RowBackup(outBackup));
    CHECK(read_u16(row + 0x20) == 0x578B);

    const auto before = nonKatana;
    C4Backup rejected{};
    CHECK(!PatchC4ShihogiriRow(nonKatana.data(), ModConfig{}, rejected));
    CHECK(!rejected.valid);
    CHECK(nonKatana == before);
    return true;
}

bool test_extended_param_capacity() {
    constexpr uint32_t count = 5000;
    std::vector<uint8_t> c4(8 + kExtendedParamCapacity * kC4RowStride);
    std::vector<uint8_t> st(8 + kExtendedParamCapacity * kSkillTextEntrySize);
    std::vector<uint64_t> ptrs(kExtendedParamCapacity);
    size_t ptrCount = count;
    write_u32(c4.data() + 4, count);
    write_u32(st.data() + 4, count);
    write_u16(c4.data() + 8 + (count - 1) * kC4RowStride + 0x18, kSkillKeyShihogiri);
    write_u16(st.data() + 8 + (count - 1) * kSkillTextEntrySize, kSkillKeyShihogiri);
    for (size_t i = 0; i < count; ++i)
        ptrs[i] = reinterpret_cast<uint64_t>(st.data() + 8 + i * kSkillTextEntrySize);
    for (uint16_t key : {kSkillKeyDragonFlash, kSkillKeyGodaiRinten}) {
        CHECK(AppendCustomC4Skill(c4.data(), c4.size(), key, kSkillKeyShihogiri,
                                  kSkillKeyZanteiBase, 0x28, true, true, true, nullptr));
        CHECK(AppendCustomSkillTextEntry(st.data(), st.size(), ptrs.data(), &ptrCount, ptrs.size(),
                                         key, kSkillKeyShihogiri, kSkillKeyZanteiBase, true, 0, 0, nullptr));
    }
    CHECK(read_u32(c4.data() + 4) == count + 2);
    CHECK(read_u32(st.data() + 4) == count + 2 && ptrCount == count + 2);
    C4Backup backup{};
    CHECK(PatchC4ShihogiriRow(c4.data(), ModConfig{}, backup));
    return true;
}

bool test_lbx_router_patch() {
    uint8_t rows[12][0x80]{};
    uint64_t origPtrs[12]{};
    for (uint32_t i = 0; i < 12; ++i) {
        // The final three rows are distinct unconditional fallbacks.
        write_u32(rows[i] + 0x3C, i < 9 ? 0xF84Au + i : 0xFFFFFFFFu);
        origPtrs[i] = reinterpret_cast<uint64_t>(rows[i]);
    }
    auto* templateRow = rows[0];
    write_u32(templateRow + 0x5C, 0x12340000);
    uint8_t outRow[0x80]{};
    BuildShihogiriLBXRow(templateRow, ModConfig{}, outRow);
    CHECK(read_u32(outRow + 0x00) == 0xFFFF6339u);
    CHECK(read_u32(outRow + 0x20) == 0xFFFFFFFFu);
    CHECK(read_u32(outRow + 0x3C) == 0x00004743);
    CHECK(read_u32(outRow + 0x40) == 0x0000FFFF);
    CHECK(read_u32(outRow + 0x44) == 0x64640008);
    CHECK(read_u32(outRow + 0x5C) == 0x12340000);

    const auto newRowPtr = reinterpret_cast<uint64_t>(outRow);
    uint64_t outPtrs[13]{};
    const auto newCnt = BuildLBXRouterPtrArray(origPtrs, 12, newRowPtr, outPtrs, 13);
    CHECK(newCnt == 13);
    CHECK(outPtrs[0] == newRowPtr);
    for (size_t i = 0; i < 12; ++i) {
        CHECK(outPtrs[i + 1] == origPtrs[i]);
    }
    return true;
}

bool test_tsubame_giant_thrust_patch() {
    uint8_t rows[15][0x80]{};
    uint64_t origPtrs[15]{};
    for (size_t i = 0; i < 15; ++i) {
        origPtrs[i] = reinterpret_cast<uint64_t>(rows[i]);
    }

    uint8_t bufRow[0x80]{};
    uint8_t actRow[0x80]{};
    CHECK(ResolveGiantThrustStartFrame(ModConfig{}) == 74);
    BuildGiantThrustRows(ModConfig{}, bufRow, actRow);
    CHECK(read_u32(bufRow + 0x00) == 0xFFFF6404u);
    CHECK(read_u32(bufRow + 0x0C) == 0x0015000A);
    CHECK(read_u32(bufRow + 0x10) == 0xFFFF0001u);
    CHECK(read_u32(bufRow + 0x14) == 0xFF01FFFFu);
    CHECK(read_u32(bufRow + 0x18) == 0x000002FF);
    CHECK(read_u32(bufRow + 0x3C) == 0xFFFFFFFFu);
    CHECK(read_u32(bufRow + 0x40) == 0x004AFFFFu);
    CHECK(read_u32(bufRow + 0x44) == 0x64640306u);
    CHECK(read_u32(actRow + 0x0C) == 0x7FFF0016);
    CHECK(read_u32(actRow + 0x18) == 0x000000FF);
    CHECK(read_u32(actRow + 0x40) == 0x004AFFFFu);
    CHECK(read_u32(actRow + 0x44) == 0x64640306u);

    ModConfig customStart{};
    customStart.giantThrustStartFrame = 18;
    CHECK(ResolveGiantThrustStartFrame(customStart) == 18);
    BuildGiantThrustRows(customStart, bufRow, actRow);
    CHECK(read_u32(bufRow + 0x40) == 0x0012FFFFu);
    CHECK(read_u32(bufRow + 0x44) == 0x64640306u);

    ModConfig renUnlocked{};
    renUnlocked.requireYashaUnlocked = true;
    BuildGiantThrustRows(renUnlocked, bufRow, actRow);
    CHECK(read_u32(bufRow + 0x3C) == kSkillKeyYashaRen);

    ModConfig legacyCfg{};
    legacyCfg.giantThrustAction = 0x632E;
    legacyCfg.requireYashaUnlocked = true;
    CHECK(ResolveGiantThrustStartFrame(legacyCfg) == 40);
    BuildGiantThrustRows(legacyCfg, bufRow, actRow);
    CHECK(read_u32(bufRow + 0x00) == 0xFFFF632Eu);
    CHECK(read_u32(bufRow + 0x3C) == kSkillKeyYasha);
    CHECK(read_u32(bufRow + 0x40) == 0x0028FFFFu);
    CHECK(read_u32(bufRow + 0x44) == 0x64640006u);

    const auto bufRowPtr = reinterpret_cast<uint64_t>(bufRow);
    const auto actRowPtr = reinterpret_cast<uint64_t>(actRow);
    uint64_t outPtrs[17]{};
    const auto newCnt = BuildTsubamePtrArray(origPtrs, 15, bufRowPtr, actRowPtr, outPtrs, 17);
    CHECK(newCnt == 17);
    for (size_t i = 0; i < 5; ++i) {
        CHECK(outPtrs[i] == origPtrs[i]);
    }
    CHECK(outPtrs[5] == bufRowPtr);
    CHECK(outPtrs[6] == actRowPtr);
    for (size_t i = 5; i < 15; ++i) {
        CHECK(outPtrs[i + 2] == origPtrs[i]);
    }
    return true;
}

using TargetFn = uint64_t (*)(void* mgr, uint64_t key);
TargetFn orig = nullptr;

uint64_t detour(void* mgr, uint64_t key) {
    return key == 0x4743 ? 9999 : orig(mgr, key);
}

bool test_trampoline_hook14_live() {
    constexpr uint8_t functionBytes[] = {
        0x48, 0x89, 0xD0,                    // mov rax, rdx
        0x90, 0x90, 0x90, 0x90, 0x90, 0x90,
        0x90, 0x90, 0x90, 0x90, 0x90,        // end of 14-byte prologue
        0x48, 0x05, 0x01, 0x00, 0x00, 0x00,  // add rax, 1
        0xC3                                 // ret
    };
    static_assert(sizeof(functionBytes) == 14 + 7);

    // Declare the allocation before the hooks so even a failed CHECK unwinds safely.
    struct CodeBuffer {
        uint8_t* data;
        ~CodeBuffer() {
            orig = nullptr;
            if (data) ::VirtualFree(data, 0, MEM_RELEASE);
        }
    };
    CodeBuffer buffer{static_cast<uint8_t*>(::VirtualAlloc(
        nullptr, 64, MEM_RESERVE | MEM_COMMIT, PAGE_EXECUTE_READWRITE))};
    CHECK(buffer.data != nullptr);
    auto* code = buffer.data;
    auto* secondCode = code + 32;
    std::memcpy(code, functionBytes, sizeof(functionBytes));
    std::memcpy(secondCode, functionBytes, sizeof(functionBytes));
    CHECK(::FlushInstructionCache(::GetCurrentProcess(), code, 64));

    const auto target = reinterpret_cast<TargetFn>(code);
    CHECK(target(nullptr, 0x4743) == 0x4744);
    CHECK(target(nullptr, 0x1000) == 0x1001);

    TrampolineHook14 hook;
    void* trampoline = nullptr;
    auto* detourPtr = reinterpret_cast<void*>(&detour);
    CHECK(hook.Install(code, detourPtr, functionBytes, &trampoline));
    CHECK(trampoline != nullptr);
    orig = reinterpret_cast<TargetFn>(trampoline);
    CHECK(target(nullptr, 0x4743) == 9999);
    CHECK(target(nullptr, 0x1000) == 0x1001);

    // A fresh hook and untouched target isolate the prologue check.
    uint8_t mismatch[14];
    std::memcpy(mismatch, functionBytes, sizeof(mismatch));
    mismatch[13] = 0xCC;
    TrampolineHook14 rejected;
    void* unused = nullptr;
    CHECK(!rejected.Install(secondCode, detourPtr, mismatch, &unused));
    CHECK(std::memcmp(secondCode, functionBytes, sizeof(functionBytes)) == 0);

    hook.Uninstall();
    CHECK(std::memcmp(code, functionBytes, sizeof(functionBytes)) == 0);
    CHECK(target(nullptr, 0x4743) == 0x4744);
    CHECK(target(nullptr, 0x1000) == 0x1001);
    return true;
}

bool test_trampoline_hook15_live() {
    // 15-byte prologue where a 2-byte instruction (mov rax, rdx = 48 89 D0 -> 3 bytes;
    // here 13 NOPs + 2-byte push/pop or 66 90 crosses byte 14).
    constexpr uint8_t functionBytes[] = {
        0x48, 0x89, 0xD0,                    // mov rax, rdx (3)
        0x90, 0x90, 0x90, 0x90, 0x90, 0x90,
        0x90, 0x90, 0x90, 0x90,              // 10 NOPs (13)
        0x66, 0x90,                          // 2-byte NOP crossing byte 14 (15!)
        0x48, 0x05, 0x01, 0x00, 0x00, 0x00,  // add rax, 1
        0xC3                                 // ret
    };
    static_assert(sizeof(functionBytes) == 15 + 7);

    struct CodeBuffer {
        uint8_t* data;
        ~CodeBuffer() {
            orig = nullptr;
            if (data) ::VirtualFree(data, 0, MEM_RELEASE);
        }
    };
    CodeBuffer buffer{static_cast<uint8_t*>(::VirtualAlloc(
        nullptr, 64, MEM_RESERVE | MEM_COMMIT, PAGE_EXECUTE_READWRITE))};
    CHECK(buffer.data != nullptr);
    auto* code = buffer.data;
    std::memcpy(code, functionBytes, sizeof(functionBytes));
    CHECK(::FlushInstructionCache(::GetCurrentProcess(), code, 64));

    const auto target = reinterpret_cast<TargetFn>(code);
    TrampolineHook14 hook;
    void* trampoline = nullptr;
    CHECK(hook.InstallEx(code, reinterpret_cast<void*>(&detour), functionBytes, 15, &trampoline));
    CHECK(trampoline != nullptr);
    CHECK(code[14] == 0x90);
    orig = reinterpret_cast<TargetFn>(trampoline);
    CHECK(target(nullptr, 0x4743) == 9999);
    CHECK(target(nullptr, 0x1000) == 0x1001);

    hook.Uninstall();
    CHECK(std::memcmp(code, functionBytes, sizeof(functionBytes)) == 0);
    CHECK(target(nullptr, 0x4743) == 0x4744);
    return true;
}

bool test_shihogiri_takumi_patch() {
    uint8_t d20[0x100]{};
    write_u32(d20 + 0xDC, kSkillKeyEngetsuken);
    CHECK(PatchShihogiriTakumiKey(d20));
    CHECK(read_u32(d20 + 0xDC) == kSkillKeyShihogiri);
    CHECK(!PatchShihogiriTakumiKey(d20)); // idempotent

    write_u32(d20 + 0xDC, 0x40BAu);
    CHECK(PatchShihogiriTakumiKey(d20));
    CHECK(read_u32(d20 + 0xDC) == 0x4743u);

    write_u32(d20 + 0xDC, 0x1234u);
    CHECK(!PatchShihogiriTakumiKey(d20));
    CHECK(read_u32(d20 + 0xDC) == 0x1234u);
    return true;
}

bool test_tenpu_fast_patch() {
    ModConfig cfg{};
    CHECK(std::fabs(ComputeTenpuWaveScale(cfg) - 2.5f) < 0.001f);
    CHECK(ComputeTenpuWaveU38(cfg) == 250);

    ModConfig vanillaCfg{};
    vanillaCfg.tenpuFinalWaveRadiusMeters = 6.0f;
    CHECK(ComputeTenpuWaveU38(vanillaCfg) == 100);

    uint8_t d20[0x100]{};
    write_u32(d20 + 0xDC, kSkillKeyTenpu);
    // Vanilla speed curve triplets
    write_u16(d20 + 0xA0, 60);  write_u16(d20 + 0xA2, 0);   write_u16(d20 + 0xA4, 0xFFFF);
    write_u16(d20 + 0xA6, 10);  write_u16(d20 + 0xA8, 30);  write_u16(d20 + 0xAA, 0xFFFF);
    write_u16(d20 + 0xAC, 150); write_u16(d20 + 0xAE, 33);  write_u16(d20 + 0xB0, 0xFFFF);
    write_u16(d20 + 0xB2, 150); write_u16(d20 + 0xB4, 68);  write_u16(d20 + 0xB6, 0xFFFF);
    write_u16(d20 + 0xB8, 50);  write_u16(d20 + 0xBA, 100); write_u16(d20 + 0xBC, 127);

    uint8_t atk4[0xC0]{};
    write_u16(atk4 + 0x08, 110);
    atk4[0x37] = 0;
    write_u16(atk4 + 0x38, 100);
    atk4[0x3E] = 50;
    write_u32(atk4 + 0x40, 0x00000002u);

    CHECK(PatchTenpuActionData(d20, atk4, cfg));
    CHECK(read_u16(d20 + 0xA0) == 260);
    CHECK(read_u16(d20 + 0xA6) == 260);
    CHECK(read_u16(d20 + 0xAC) == 240);
    CHECK(read_u16(d20 + 0xB2) == 150);
    CHECK(read_u16(d20 + 0xB8) == 50);
    CHECK(read_u16(atk4 + 0x38) == 250);
    CHECK(!PatchTenpuActionData(d20, atk4, cfg)); // idempotent

    // Sheathe router 0x638B patching
    uint8_t routerRows[3][0x80]{};
    write_u32(routerRows[0] + 0x00, 0xFFFF629Bu);
    write_u32(routerRows[0] + 0x3C, 0x000091B3u);
    write_u32(routerRows[0] + 0x40, 0x000EFFFFu);
    write_u32(routerRows[1] + 0x00, 0xFFFF6402u);
    write_u32(routerRows[1] + 0x3C, kSkillKeyTenpu);
    write_u32(routerRows[1] + 0x40, 0x0008FFFFu);
    write_u32(routerRows[2] + 0x00, 0xFFFF6402u);
    write_u32(routerRows[2] + 0x3C, kSkillKeyTenpu);
    write_u32(routerRows[2] + 0x40, 0x0008FFFFu);
    uint64_t routerPtrs[3] = {
        reinterpret_cast<uint64_t>(routerRows[0]),
        reinterpret_cast<uint64_t>(routerRows[1]),
        reinterpret_cast<uint64_t>(routerRows[2])
    };
    CHECK(PatchSheatheRouterForTenpu(routerPtrs, 3, cfg));
    CHECK(read_u32(routerRows[0] + 0x40) == 0x000EFFFFu);
    CHECK(read_u32(routerRows[1] + 0x40) == 0x0014FFFFu);
    CHECK(read_u32(routerRows[2] + 0x40) == 0x0014FFFFu);
    CHECK(!PatchSheatheRouterForTenpu(routerPtrs, 3, cfg));

    // Fast-sheathe row + pointer insertion
    uint8_t sheatheTmpl[0x80]{};
    write_u32(sheatheTmpl + 0x00, 0xFFFF638Bu);
    write_u32(sheatheTmpl + 0x0C, 0x00120012u);
    write_u32(sheatheTmpl + 0x10, 0xFFFF0014u);
    write_u32(sheatheTmpl + 0x20, 0xFFFF05A3u);
    write_u32(sheatheTmpl + 0x3C, 0xFFFFFFFFu);
    uint8_t fastRow[0x80]{};
    CHECK(BuildTenpuFastSheatheRow(sheatheTmpl, fastRow));
    CHECK(read_u32(fastRow + 0x00) == 0xFFFF638Bu);
    CHECK(read_u32(fastRow + 0x0C) == 0x00120001u);
    CHECK(read_u32(fastRow + 0x10) == 0xFFFF0014u);
    CHECK(read_u32(fastRow + 0x20) == 0xFFFF05A3u);
    CHECK(read_u32(fastRow + 0x3C) == kSkillKeyTenpu);

    uint64_t fsOrig[12]{};
    for (size_t i = 0; i < 12; ++i) fsOrig[i] = 0x1000u + i;
    uint64_t fsOut[13]{};
    const uint64_t fastPtr = reinterpret_cast<uint64_t>(fastRow);
    CHECK(BuildFastSheathePtrArray(fsOrig, 12, 9, fastPtr, fsOut, 13) == 13);
    CHECK(fsOut[8] == fsOrig[8]);
    CHECK(fsOut[9] == fastPtr);
    CHECK(fsOut[10] == fsOrig[9]);
    return true;
}

bool test_vfx_scale_helpers() {
    alignas(16) float mat[16] = {
        1.0f, 0.0f, -0.5f, 0.0f,
        0.0f, 1.0f,  0.0f, 0.0f,
        0.5f, 0.0f,  1.0f, 0.0f,
        100.0f, 200.0f, 300.0f, 1.0f
    };
    alignas(16) float outMat[16]{};
    ScaleEffectMat4x4(mat, 2.5f, outMat);
    CHECK(std::fabs(outMat[0] - 2.5f) < 0.001f);
    CHECK(std::fabs(outMat[2] + 1.25f) < 0.001f);
    CHECK(std::fabs(outMat[3]) < 0.001f);
    CHECK(std::fabs(outMat[5] - 2.5f) < 0.001f);
    CHECK(std::fabs(outMat[10] - 2.5f) < 0.001f);
    CHECK(std::fabs(outMat[12] - 100.0f) < 0.001f);
    CHECK(std::fabs(outMat[13] - 200.0f) < 0.001f);
    CHECK(std::fabs(outMat[14] - 300.0f) < 0.001f);
    CHECK(std::fabs(outMat[15] - 1.0f) < 0.001f);

    alignas(16) uint8_t params[kEffectAttachParamsSize]{};
    write_u32(params + 0x00, 1u);
    write_f32(params + 0x30, 1.0f);
    write_f32(params + 0x34, 1.5f);
    write_f32(params + 0x38, 2.0f);
    write_f32(params + 0x3C, 1.0f);
    alignas(16) uint8_t outParams[kEffectAttachParamsSize]{};
    ScaleEffectAttachParams(params, 2.5f, outParams);
    CHECK(read_u32(outParams + 0x00) == 1u);
    CHECK(std::fabs(read_f32(outParams + 0x30) - 2.5f) < 0.001f);
    CHECK(std::fabs(read_f32(outParams + 0x34) - 3.75f) < 0.001f);
    CHECK(std::fabs(read_f32(outParams + 0x38) - 5.0f) < 0.001f);
    CHECK(std::fabs(read_f32(outParams + 0x3C) - 1.0f) < 0.001f);
    return true;
}

bool test_dragon_flash_and_ashina_c4() {
    std::vector<uint8_t> table(8 + 3 * kC4RowStride, 0);
    write_u32(table.data() + 4, 3);

    // Row 0: Zantei Heavy (0xCCF6) vanilla Low-only
    auto* dfRow = table.data() + 8;
    write_u16(dfRow + 0x18, kSkillKeyZanteiHeavy);
    write_u32(dfRow + 0x1C, 0x00100404u);
    write_u16(dfRow + 0x20, 0x1234);
    write_u32(dfRow + 0x2C, 0x23u);
    write_u32(dfRow + 0x30, 0x23u);
    dfRow[0xBC] = 1;

    // Row 1: Shadow Moon (0x6CB8) vanilla follow-up
    auto* asRow = table.data() + 8 + kC4RowStride;
    write_u16(asRow + 0x18, kSkillKeyShadowMoon);
    write_u32(asRow + 0x1C, 0x00100408u);
    write_u16(asRow + 0x20, 0x5678);
    asRow[0xBA] = 1; asRow[0xBB] = 1; asRow[0xBC] = 1;

    // Row 2: non-Katana row with same key (must be ignored)
    auto* otherRow = table.data() + 8 + 2 * kC4RowStride;
    write_u16(otherRow + 0x18, kSkillKeyShadowMoon);
    otherRow[0xAC] = 2;

    ModConfig cfg{};
    C4Backup dfBackup{}, asBackup{};
    CHECK(PatchC4DragonFlashRow(table.data(), cfg, dfBackup));
    CHECK(dfRow[0xBA] == 1 && dfRow[0xBB] == 1 && dfRow[0xBC] == 1);
    CHECK(read_u32(dfRow + 0x1C) == 0x00100404u);
    CHECK(read_u32(dfRow + 0x2C) == 0x23u);
    CHECK(dfBackup.valid && dfBackup.high == 0 && dfBackup.mid == 0 && dfBackup.low == 1);

    CHECK(PatchC4AshinaIchimonjiRow(table.data(), cfg, asBackup));
    CHECK(read_u32(asRow + 0x1C) == 0x00100404u);
    CHECK(read_u32(asRow + 0x2C) == 0x03u && read_u32(asRow + 0x30) == 0x03u);
    CHECK(asRow[0xBA] == 1 && asRow[0xBB] == 0 && asRow[0xBC] == 0);
    CHECK(asBackup.valid && asBackup.flags == 0x00100408u && asBackup.slot1 == 0);
    CHECK(read_u32(otherRow + 0x2C) == 0);
    CHECK(RestoreC4RowBackup(dfBackup) && read_u16(dfRow + 0x20) == 0x1234);
    CHECK(RestoreC4RowBackup(asBackup) && read_u16(asRow + 0x20) == 0x5678);
    return true;
}

bool test_dragon_flash_patch_helpers() {
    ModConfig cfg{};

    // Quick LB+X Router (0x638F)
    uint8_t routerRows[2][kTransRowSize]{};
    write_u32(routerRows[0] + 0x00, 0xFFFF6308u);
    write_u32(routerRows[0] + 0x3C, 0x00007883u);
    write_u32(routerRows[1] + 0x00, 0xFFFF63DBu);
    write_u32(routerRows[1] + 0x3C, kSkillKeyZanteiHeavy);
    write_u32(routerRows[1] + 0x40, 0x0000FFFFu);
    write_u32(routerRows[1] + 0x44, 0x64640008u);
    uint64_t routerPtrs[2] = {
        reinterpret_cast<uint64_t>(routerRows[0]),
        reinterpret_cast<uint64_t>(routerRows[1])
    };
    CHECK(PatchQuickLBXRouterForDragonFlash(routerPtrs, 2, cfg));
    CHECK(read_u32(routerRows[0] + 0x00) == 0xFFFF6308u);
    CHECK(read_u32(routerRows[1] + 0x00) == (0xFFFF0000u | kActionDragonFlashDash));
    CHECK(read_u32(routerRows[1] + 0x40) == 0x0018FFFFu);
    CHECK(read_u32(routerRows[1] + 0x44) == 0x64640006u);
    CHECK(!PatchQuickLBXRouterForDragonFlash(routerPtrs, 2, cfg)); // idempotent

    // Dash d20 patch
    uint8_t d20[0x150]{};
    write_u32(d20 + 0xDC, kSkillKeyYasha);
    CHECK(PatchDragonFlashDashD20(d20, cfg));
    CHECK(read_u32(d20 + 0xDC) == kSkillKeyDragonFlash);
    CHECK(read_u16(d20 + 0xA0) == 180 && read_u16(d20 + 0xA2) == 0 && read_u16(d20 + 0xA4) == 40);
    CHECK(read_u16(d20 + 0xA6) == 130 && read_u16(d20 + 0xA8) == 40 && read_u16(d20 + 0xAA) == 65);
    CHECK(!PatchDragonFlashDashD20(d20, cfg)); // idempotent

    // Standalone Quick LB+X row builder
    uint8_t dfRouterRow[kTransRowSize]{};
    BuildDragonFlashQuickLBXRow(routerRows[1], cfg, dfRouterRow);
    CHECK(read_u32(dfRouterRow + 0x00) == (0xFFFF0000u | kActionDragonFlashDash));
    CHECK(read_u32(dfRouterRow + 0x3C) == kSkillKeyDragonFlash);
    CHECK(read_u32(dfRouterRow + 0x40) == 0x0018FFFFu);
    CHECK(read_u32(dfRouterRow + 0x44) == 0x64640006u);

    // Enlarged 5-slash d20 + AttackRow + VFX scale helpers
    CHECK(ComputeDragonFlashSlashU38(cfg) == 500);
    CHECK(ComputeDragonFlashSlashU3A(cfg) == 300);
    CHECK(std::fabs(ComputeDragonFlashVfxScale(cfg) - 2.5f) < 0.001f);

    uint8_t srcSlashD20[kD20Size]{};
    write_u32(srcSlashD20 + 0x0C, 0xFFFF63DCu);
    write_u32(srcSlashD20 + 0xDC, kSkillKeyZanteiHeavy);
    write_u16(srcSlashD20 + 0x80, 0x1234u); // Slot 10 end (must stay intact)
    write_u16(srcSlashD20 + 0x82, 0x00BAu);
    write_u16(srcSlashD20 + 0x84, 40u);
    write_u16(srcSlashD20 + 0x86, 72u);
    write_u16(srcSlashD20 + 0x88, 0x00BCu);
    write_u16(srcSlashD20 + 0x8A, 40u);
    write_u16(srcSlashD20 + 0x8C, 72u);
    write_u16(srcSlashD20 + 0x8E, 0x00BDu);
    write_u16(srcSlashD20 + 0x90, 40u);
    write_u16(srcSlashD20 + 0x92, 72u);
    uint8_t outSlashD20[kD20Size]{};
    CHECK(BuildDragonFlashSlashD20(srcSlashD20, outSlashD20));
    CHECK(read_u32(outSlashD20 + 0x0C) == (0xFFFF0000u | kActionDragonFlashSlashes));
    CHECK(read_u32(outSlashD20 + 0xDC) == kSkillKeyDragonFlash);
    CHECK(read_u16(outSlashD20 + 0x80) == 0x1234u);
    for (size_t off : {size_t{0x82}, size_t{0x88}, size_t{0x8E}}) {
        CHECK(read_u16(outSlashD20 + off + 0) == 0xFFFFu);
        CHECK(read_u16(outSlashD20 + off + 2) == 0x0000u);
        CHECK(read_u16(outSlashD20 + off + 4) == 0xFFFFu);
    }

    uint8_t slashAtk[kAttackRowSize]{};
    write_u16(slashAtk + 0x38, 200);
    write_u16(slashAtk + 0x3A, 200);
    CHECK(PatchDragonFlashSlashAtkRow(slashAtk, cfg));
    CHECK(read_u16(slashAtk + 0x38) == 500);
    CHECK(read_u16(slashAtk + 0x3A) == 300);

    // Dash AttackRow clone + radius widen
    uint8_t srcAtk[kAttackRowSize]{};
    write_u16(srcAtk + 0x08, 40);
    write_u16(srcAtk + 0x10, 48);
    write_u16(srcAtk + 0x38, 30);
    uint8_t outAtk[kAttackRowSize]{};
    CHECK(BuildDragonFlashAtkRow(srcAtk, cfg, outAtk));
    CHECK(read_u16(outAtk + 0x08) == 40);
    CHECK(read_u16(outAtk + 0x10) == 48);
    CHECK(read_u16(outAtk + 0x38) == 55);

    // Follow-up transition rows (on-hit + miss fallback)
    uint8_t onHitRow[kTransRowSize]{};
    uint8_t missRow[kTransRowSize]{};
    BuildDragonFlashFollowupRows(cfg, onHitRow, missRow);
    CHECK(read_u32(onHitRow + 0x00) == (0xFFFF0000u | kActionDragonFlashSlashes));
    CHECK(read_u32(onHitRow + 0x0C) == ((62u << 16) | 41u));
    CHECK(read_u32(onHitRow + 0x20) == kTransCondOnHit);
    CHECK(read_u32(onHitRow + 0x40) == ((56u << 16) | 0xFFFFu));
    CHECK(read_u32(onHitRow + 0x44) == 0x64640004u);
    CHECK(read_u32(missRow + 0x00) == (0xFFFF0000u | kActionDragonFlashSlashes));
    CHECK(read_u32(missRow + 0x0C) == ((0x7FFFu << 16) | 60u));
    CHECK(read_u32(missRow + 0x20) == 0xFFFFFFFFu);
    CHECK(read_u32(missRow + 0x40) == ((56u << 16) | 0xFFFFu));

    uint64_t origPtrs[4] = {0x100, 0x200, 0x300, 0x400};
    uint64_t outPtrs[6]{};
    const uint64_t hitPtr = reinterpret_cast<uint64_t>(onHitRow);
    const uint64_t missPtr = reinterpret_cast<uint64_t>(missRow);
    CHECK(BuildDragonFlashDashPtrArray(origPtrs, 4, hitPtr, missPtr, outPtrs, 6) == 6);
    CHECK(outPtrs[0] == hitPtr && outPtrs[1] == missPtr && outPtrs[2] == 0x100);
    return true;
}

bool test_dragon_flash_standalone_tables() {
    // 1. Hash table insertion + collision probe + idempotent update
    std::vector<uint8_t> buckets(16 * 8, 0);
    for (size_t i = 0; i < 16; ++i) {
        write_u16(buckets.data() + i * 8, 0xFFFFu);
        write_u32(buckets.data() + i * 8 + 4, 0xFFFFFFFFu);
    }
    uint8_t hashObj[0x18]{};
    write_u16(hashObj + 0x04, 0xFFFFu);
    const uint64_t bBegin = reinterpret_cast<uint64_t>(buckets.data());
    const uint64_t bEnd = bBegin + buckets.size();
    std::memcpy(hashObj + 0x08, &bBegin, 8);
    std::memcpy(hashObj + 0x10, &bEnd, 8);

    const size_t primaryIdx = static_cast<size_t>(HashC4SkillKey(kSkillKeyDragonFlash) % 16u);
    // Occupy primary bucket to force linear probe
    write_u16(buckets.data() + primaryIdx * 8, 0x1234u);
    write_u32(buckets.data() + primaryIdx * 8 + 4, 77u);
    CHECK(InsertHashTableEntry(hashObj, kSkillKeyDragonFlash, 1191u));
    const size_t nextIdx = (primaryIdx + 1u) % 16u;
    CHECK(read_u16(buckets.data() + nextIdx * 8) == kSkillKeyDragonFlash);
    CHECK(read_u32(buckets.data() + nextIdx * 8 + 4) == 1191u);
    // Re-insert updates in place without duplicating
    CHECK(InsertHashTableEntry(hashObj, kSkillKeyDragonFlash, 1192u));
    CHECK(read_u32(buckets.data() + nextIdx * 8 + 4) == 1192u);

    // 2. BuildExtendedC4WithDragonFlash clones 0x7883 and leaves 0xCCF6 untouched
    std::vector<uint8_t> origC4(8 + 2 * kC4RowStride, 0);
    write_u32(origC4.data() + 4, 2);
    auto* r0 = origC4.data() + 8;
    write_u16(r0 + 0x18, kSkillKeyZanteiBase);
    write_u32(r0 + 0x1C, 0x00100404u);
    write_u32(r0 + 0x2C, 0x23u);
    write_u32(r0 + 0x30, 0x23u);
    r0[0xBA] = 1; r0[0xBB] = 1; r0[0xBC] = 1;
    auto* r1 = origC4.data() + 8 + kC4RowStride;
    write_u16(r1 + 0x18, kSkillKeyZanteiHeavy);
    write_u32(r1 + 0x1C, 0x00100404u);
    write_u32(r1 + 0x2C, 0x23u);
    write_u32(r1 + 0x30, 0x23u);
    r1[0xBC] = 1; // Low stance only

    std::vector<uint8_t> extC4(8 + 4 * kC4RowStride, 0);
    uint32_t newIdx = 0;
    ModConfig cfg{};
    CHECK(BuildExtendedC4WithDragonFlash(origC4.data(), cfg, extC4.data(), extC4.size(), &newIdx));
    CHECK(newIdx == 2);
    CHECK(read_u32(extC4.data() + 4) == 3);
    // Vanilla 0xCCF6 row untouched (still Low-only)
    const auto* extR1 = extC4.data() + 8 + kC4RowStride;
    CHECK(read_u16(extR1 + 0x18) == kSkillKeyZanteiHeavy);
    CHECK(extR1[0xBA] == 0 && extR1[0xBB] == 0 && extR1[0xBC] == 1);
    // New 0xD701 row configured for all 3 stances
    const auto* extR2 = extC4.data() + 8 + 2 * kC4RowStride;
    CHECK(read_u16(extR2 + 0x18) == kSkillKeyDragonFlash);
    CHECK(read_u32(extR2 + 0x1C) == 0x00100404u);
    CHECK(read_u16(extR2 + 0x20) == 0);
    CHECK(read_u32(extR2 + 0x2C) == 0x23u && read_u32(extR2 + 0x30) == 0x23u);
    CHECK(extR2[0xBA] == 1 && extR2[0xBB] == 1 && extR2[0xBC] == 1);

    // 3. BuildExtendedSkillTextWithDragonFlash keeps pointer vector sorted by (sk, level)
    std::vector<uint8_t> origSt(8 + 2 * kSkillTextEntrySize, 0);
    write_u32(origSt.data() + 4, 2);
    auto* e0 = origSt.data() + 8;
    write_u16(e0 + 0x00, kSkillKeyZanteiBase); // 0x7883
    write_u32(e0 + 0x04, 1);
    auto* e1 = origSt.data() + 8 + kSkillTextEntrySize;
    write_u16(e1 + 0x00, 0xE5ADu); // > 0xD701
    write_u32(e1 + 0x04, 1);
    uint64_t origStPtrs[2] = {
        reinterpret_cast<uint64_t>(e0),
        reinterpret_cast<uint64_t>(e1)
    };
    std::vector<uint8_t> extSt(8 + 4 * kSkillTextEntrySize, 0);
    uint64_t extStPtrs[4]{};
    uint32_t newStIdx = 0;
    size_t newPtrCnt = 0;
    CHECK(BuildExtendedSkillTextWithDragonFlash(
        origSt.data(), origStPtrs, 2, extSt.data(), extSt.size(),
        extStPtrs, 4, &newStIdx, &newPtrCnt));
    CHECK(newStIdx == 2 && newPtrCnt == 3);
    CHECK(read_u32(extSt.data() + 4) == 3);
    // Sorted order: 0x7883, 0xD701, 0xE5AD
    CHECK(read_u16(reinterpret_cast<const uint8_t*>(extStPtrs[0])) == kSkillKeyZanteiBase);
    CHECK(read_u16(reinterpret_cast<const uint8_t*>(extStPtrs[1])) == kSkillKeyDragonFlash);
    CHECK(read_u16(reinterpret_cast<const uint8_t*>(extStPtrs[2])) == 0xE5ADu);
    const auto* newEntry = reinterpret_cast<const uint8_t*>(extStPtrs[1]);
    CHECK(read_u32(newEntry + 0x04) == 1u);
    CHECK(read_u32(newEntry + 0x0C) == kCustomTextIdDragonFlashName);
    CHECK(read_u32(newEntry + 0x10) == 0u);
    CHECK(read_u32(newEntry + 0x18) == kCustomTextIdDragonFlashDesc);
    return true;
}

bool test_validate_moveset_f0_table() {
    constexpr uint16_t minCount = 50;
    constexpr uint16_t maxCount = 2048;
    constexpr size_t d20Bytes = maxCount * sizeof(uint64_t);
    constexpr size_t f0Bytes = maxCount * kF0RowStride;
    // One buffer makes both pointer orderings deterministic on every allocator.
    std::vector<uint8_t> storage(d20Bytes + f0Bytes + d20Bytes);
    auto* f0Start = storage.data() + d20Bytes;
    uint8_t moveset[0xA8]{};
    uint8_t* start = nullptr;
    uint16_t count = 0;
    auto validate = [&](uint16_t rows, uint16_t capacity) {
        write_u16(moveset + 0x98, rows);
        write_u16(moveset + 0x9A, capacity);
        return ValidateMovesetF0Table(moveset, minCount, maxCount, &start, &count);
    };

    // Kunimatsu regression: the D20 pointers precede the 179 F0 rows.
    write_u64(moveset + 0x88, reinterpret_cast<uint64_t>(f0Start));
    write_u64(moveset + 0x90, reinterpret_cast<uint64_t>(storage.data()));
    CHECK(validate(179, 179));
    CHECK(start == f0Start && count == 179);

    // Contiguous D20 pointers immediately after the last F0 row. The
    // unrelated field at +0xA0 can still point below the D20 array.
    write_u64(moveset + 0x90, reinterpret_cast<uint64_t>(f0Start + f0Bytes));
    write_u64(moveset + 0xA0, reinterpret_cast<uint64_t>(storage.data()));
    CHECK(validate(maxCount, maxCount));
    CHECK(start == f0Start && count == maxCount);
    CHECK(validate(minCount, maxCount));
    CHECK(start == f0Start && count == minCount);

    CHECK(!validate(179, 178));
    CHECK(start == f0Start && count == 179); // Still available for primary-slot diagnostics.
    CHECK(!validate(179, maxCount + 1));
    CHECK(!validate(minCount - 1, minCount));
    CHECK(!validate(maxCount + 1, maxCount + 1));
    CHECK(!ValidateMovesetF0Table(nullptr, minCount, maxCount, &start, &count));
    write_u64(moveset + 0x88, 0);
    CHECK(!validate(179, 179));
    write_u64(moveset + 0x88, reinterpret_cast<uint64_t>(f0Start));
    write_u64(moveset + 0x90, 0);
    CHECK(!validate(179, 179));
    return true;
}

bool test_godai_rinten_helpers() {
    const ModConfig cfg{};
    CHECK(cfg.godaiEntryStartFrame == 14 && cfg.godaiStartupSpeedPct == 240);
    const auto tuned = ParseIniConfig("[GodaiRinten]\nEntryStartFrame=20\nStartupSpeedPct=180\n");
    CHECK(tuned.godaiEntryStartFrame == 20 && tuned.godaiStartupSpeedPct == 180);
    const auto lower = ParseIniConfig("[GodaiRinten]\nEntryStartFrame=-1\nStartupSpeedPct=-20\n");
    CHECK(lower.godaiEntryStartFrame == 0 && lower.godaiStartupSpeedPct == 100);
    const auto upper = ParseIniConfig("[GodaiRinten]\nEntryStartFrame=99\nStartupSpeedPct=500\n");
    CHECK(upper.godaiEntryStartFrame == 34 && upper.godaiStartupSpeedPct == 400);
    CHECK(ParseIniConfig("[GodaiRinten]\nStartupSpeedPct=99\n").godaiStartupSpeedPct == 100);

    // 1. Only retime the startup of the Katana clone, through the first hit at frame 49.
    constexpr uint16_t vanillaCurve[5][3] = {
        {125, 0, 65535}, {175, 17, 65535}, {120, 30, 65535}, {50, 44, 65535}, {20, 46, 49}
    };
    constexpr uint16_t startupSpeeds[5] = {240, 240, 220, 180, 150};
    uint8_t srcD20[kD20Size]{};
    write_u32(srcD20 + 0x0C, 0xFFFF63F6u);
    write_u32(srcD20 + 0x20, 0x1504u);
    std::memcpy(srcD20 + 0xA0, vanillaCurve, sizeof(vanillaCurve));
    write_u32(srcD20 + 0xDC, kSkillKeyGodaiDualSw);
    write_u32(srcD20 + 0xF0, 0xD9A12D7Bu);
    uint8_t originalD20[kD20Size];
    std::memcpy(originalD20, srcD20, sizeof(srcD20));
    uint8_t outD20[kD20Size]{};
    CHECK(BuildGodaiRintenD20(srcD20, cfg, outD20));
    CHECK(read_u32(outD20 + 0x0C) == (0xFFFF0000u | kActionGodaiRinten));
    CHECK(read_u32(outD20 + 0x20) == 0x1504u);
    CHECK(read_u32(outD20 + 0xDC) == kSkillKeyGodaiRinten);
    CHECK(read_u32(outD20 + 0xF0) == 0xD9A12D7Bu);
    for (size_t i = 0; i < 5; ++i) {
        const auto* segment = outD20 + 0xA0 + 6 * i;
        CHECK(read_u16(segment) == startupSpeeds[i]);
        CHECK(read_u16(segment + 2) == vanillaCurve[i][1]);
        CHECK(read_u16(segment + 4) == vanillaCurve[i][2]);
    }
    CHECK(std::memcmp(srcD20, originalD20, sizeof(srcD20)) == 0);

    const auto normal = ParseIniConfig("[GodaiRinten]\nStartupSpeedPct=100\n");
    CHECK(BuildGodaiRintenD20(srcD20, normal, outD20));
    CHECK(std::memcmp(outD20 + 0xA0, vanillaCurve, sizeof(vanillaCurve)) == 0);
    CHECK(std::memcmp(srcD20, originalD20, sizeof(srcD20)) == 0);

    // An unfamiliar final interval must disable retiming even at the default speed.
    write_u16(srcD20 + 0xBC, 50);
    CHECK(BuildGodaiRintenD20(srcD20, cfg, outD20));
    CHECK(std::memcmp(outD20 + 0xA0, srcD20 + 0xA0, sizeof(vanillaCurve)) == 0);

    // 2. RemapDualSwLeftHandAttackRow
    uint8_t lhRow[kAttackRowSize]{};
    write_u16(lhRow + 0x04, 0x2040u);
    write_u16(lhRow + 0x28, 0x0015u);
    write_u32(lhRow + 0xA4, 0xFFFF0100u);
    CHECK(RemapDualSwLeftHandAttackRow(lhRow));
    CHECK(read_u16(lhRow + 0x04) == 0x0040u);
    CHECK(read_u16(lhRow + 0x28) == 0x0016u);
    CHECK(read_u32(lhRow + 0xA4) == 0xFFFF0000u);
    CHECK(!RemapDualSwLeftHandAttackRow(lhRow)); // idempotent

    uint8_t rhRow[kAttackRowSize]{};
    write_u16(rhRow + 0x04, 0x0040u);
    write_u16(rhRow + 0x28, 0x0016u);
    write_u32(rhRow + 0xA4, 0xFFFF0000u);
    CHECK(!RemapDualSwLeftHandAttackRow(rhRow));

    // 3. BuildGodaiRintenRouterRow
    uint8_t tmpl[kTransRowSize]{};
    write_u32(tmpl + 0x5C, 0x12340000u);
    uint8_t routerRow[kTransRowSize]{};
    BuildGodaiRintenRouterRow(tmpl, cfg, routerRow);
    CHECK(read_u32(routerRow + 0x00) == (0xFFFF0000u | kActionGodaiRinten));
    CHECK(read_u32(routerRow + 0x3C) == kSkillKeyGodaiRinten);
    CHECK(read_u32(routerRow + 0x40) == ((14u << 16) | 0xFFFFu));
    CHECK(read_u32(routerRow + 0x44) == 0x64640006u);
    CHECK(read_u32(routerRow + 0x5C) == 0x12340000u);
    auto lateEntry = cfg;
    lateEntry.godaiEntryStartFrame = 99;
    BuildGodaiRintenRouterRow(nullptr, lateEntry, routerRow);
    CHECK(read_u32(routerRow + 0x40) == ((34u << 16) | 0xFFFFu));
    CHECK(read_u32(routerRow + 0x5C) == 0x1BB70000u);

    // 4. LookupG1AInBankPure
    uint32_t ids[3] = {0x11111111u, 0xD9A12D7Bu, 0x22222222u};
    int dummyA = 1, dummyB = 2, dummyC = 3;
    void* ptrs[3] = {&dummyA, &dummyB, &dummyC};
    uint8_t tbl[0x50]{};
    write_u32(tbl + 0x0C, 3u);
    const uint64_t idsAddr = reinterpret_cast<uint64_t>(ids);
    const uint64_t ptrsAddr = reinterpret_cast<uint64_t>(ptrs);
    std::memcpy(tbl + 0x38, &idsAddr, 8);
    std::memcpy(tbl + 0x40, &ptrsAddr, 8);
    uint8_t d60[0x40]{};
    const uint64_t tblAddr = reinterpret_cast<uint64_t>(tbl);
    std::memcpy(d60 + 0x28, &tblAddr, 8);
    uint8_t bank[0x70]{};
    const uint64_t d60Addr = reinterpret_cast<uint64_t>(d60);
    std::memcpy(bank + 0x60, &d60Addr, 8);
    CHECK(LookupG1AInBankPure(bank, 0xD9A12D7Bu) == &dummyB);
    CHECK(LookupG1AInBankPure(bank, 0x99999999u) == nullptr);

    // 5. FindGlobalResBundle (3-node MSVC RB-tree)
    struct alignas(8) RbNode {
        uint64_t left;
        uint64_t parent;
        uint64_t right;
        uint8_t color;
        uint8_t isnil;
        uint8_t pad[6];
        uint64_t key;
        uint64_t val;
    };
    uint8_t valKat[8]{}, valDs[8]{}, valOther[8]{};
    RbNode head{}, nRoot{}, nLeft{}, nRight{};
    head.isnil = 1;
    head.parent = reinterpret_cast<uint64_t>(&nRoot);
    nRoot.left = reinterpret_cast<uint64_t>(&nLeft);
    nRoot.right = reinterpret_cast<uint64_t>(&nRight);
    nRoot.key = kResKeyKatana;
    nRoot.val = reinterpret_cast<uint64_t>(valKat);
    nLeft.left = nLeft.right = reinterpret_cast<uint64_t>(&head);
    nLeft.key = 0x000600000100ull;
    nLeft.val = reinterpret_cast<uint64_t>(valOther);
    nRight.left = nRight.right = reinterpret_cast<uint64_t>(&head);
    nRight.key = kResKeyDualSwords;
    nRight.val = reinterpret_cast<uint64_t>(valDs);
    uint64_t grm[2] = {reinterpret_cast<uint64_t>(&head), 3};
    CHECK(FindGlobalResBundle(grm, kResKeyKatana) == valKat);
    CHECK(FindGlobalResBundle(grm, kResKeyDualSwords) == valDs);
    CHECK(FindGlobalResBundle(grm, 0x000600000100ull) == valOther);
    CHECK(FindGlobalResBundle(grm, 0x00060000FFFFull) == nullptr);

    // 6. Multi-skill AppendCustomC4Skill + AppendCustomSkillTextEntry (0xD701 + 0xD702)
    std::vector<uint8_t> c4Buf(8 + 6 * kC4RowStride, 0);
    write_u32(c4Buf.data() + 4, 3);
    auto* c0 = c4Buf.data() + 8;
    write_u16(c0 + 0x18, kSkillKeyShihogiri);
    auto* c1 = c4Buf.data() + 8 + kC4RowStride;
    write_u16(c1 + 0x18, kSkillKeyZanteiBase);
    auto* c2 = c4Buf.data() + 8 + 2 * kC4RowStride;
    write_u16(c2 + 0x18, kSkillKeyGodaiDualSw);
    c2[0xAC] = 2; // Dual Swords row must stay untouched
    write_u32(c2 + 0x2C, 0x31u);

    uint32_t dfIdx = 0, gdIdx = 0;
    CHECK(AppendCustomC4Skill(c4Buf.data(), c4Buf.size(), kSkillKeyDragonFlash,
                              kSkillKeyZanteiBase, kSkillKeyShihogiri, 0x23u, true, true, true, &dfIdx));
    CHECK(AppendCustomC4Skill(c4Buf.data(), c4Buf.size(), kSkillKeyGodaiRinten,
                              kSkillKeyShihogiri, kSkillKeyZanteiBase, 0x28u, true, true, true, &gdIdx));
    CHECK(dfIdx == 3 && gdIdx == 4 && read_u32(c4Buf.data() + 4) == 5);
    CHECK(c2[0xAC] == 2 && read_u32(c2 + 0x2C) == 0x31u); // DualSw 0x58C3 untouched
    const auto* gdRow = c4Buf.data() + 8 + 4 * kC4RowStride;
    CHECK(read_u16(gdRow + 0x18) == kSkillKeyGodaiRinten);
    CHECK(read_u32(gdRow + 0x1C) == 0x00100404u);
    CHECK(read_u32(gdRow + 0x2C) == 0x28u && read_u32(gdRow + 0x30) == 0x28u);
    CHECK(gdRow[0xAC] == 0 && gdRow[0xB9] == 0 && gdRow[0xBA] == 1 && gdRow[0xBB] == 1 && gdRow[0xBC] == 1);

    std::vector<uint8_t> stBuf(8 + 6 * kSkillTextEntrySize, 0);
    write_u32(stBuf.data() + 4, 2);
    auto* s0 = stBuf.data() + 8;
    write_u16(s0 + 0x00, kSkillKeyGodaiDualSw); // 0x58C3
    write_u32(s0 + 0x04, 1u);
    write_u32(s0 + 0x0C, 0x03085D05u);
    write_u32(s0 + 0x10, 0x02D76E43u);
    write_u32(s0 + 0x18, 0x030031A4u);
    auto* s1 = stBuf.data() + 8 + kSkillTextEntrySize;
    write_u16(s1 + 0x00, 0xE5ADu);
    write_u32(s1 + 0x04, 1u);

    uint64_t stPtrs[6] = {reinterpret_cast<uint64_t>(s0), reinterpret_cast<uint64_t>(s1)};
    size_t stPtrCnt = 2;
    uint32_t dfStIdx = 0, gdStIdx = 0;
    CHECK(AppendCustomSkillTextEntry(stBuf.data(), stBuf.size(), stPtrs, &stPtrCnt, 6,
                                     kSkillKeyDragonFlash, kSkillKeyZanteiBase, kSkillKeyGodaiDualSw,
                                     false, kCustomTextIdDragonFlashName, kCustomTextIdDragonFlashDesc, &dfStIdx));
    CHECK(AppendCustomSkillTextEntry(stBuf.data(), stBuf.size(), stPtrs, &stPtrCnt, 6,
                                     kSkillKeyGodaiRinten, kSkillKeyGodaiDualSw, kSkillKeyShihogiri,
                                     true, kCustomTextIdGodaiName, kCustomTextIdGodaiDesc, &gdStIdx));
    CHECK(stPtrCnt == 4 && dfStIdx == 2 && gdStIdx == 3);
    CHECK(read_u16(reinterpret_cast<const uint8_t*>(stPtrs[0])) == kSkillKeyGodaiDualSw);
    CHECK(read_u16(reinterpret_cast<const uint8_t*>(stPtrs[1])) == kSkillKeyDragonFlash);
    CHECK(read_u16(reinterpret_cast<const uint8_t*>(stPtrs[2])) == kSkillKeyGodaiRinten);
    CHECK(read_u16(reinterpret_cast<const uint8_t*>(stPtrs[3])) == 0xE5ADu);
    const auto* gdSt = reinterpret_cast<const uint8_t*>(stPtrs[2]);
    CHECK(read_u32(gdSt + 0x0C) == 0x03085D05u);
    CHECK(read_u32(gdSt + 0x10) == 0x02D76E43u);
    CHECK(read_u32(gdSt + 0x18) == 0x030031A4u);

    // 7. RouterContainsRowPtr + BuildRouterPtrsEnsuringRows (incremental upgrade race)
    const uint64_t vanillaRows[4] = {0x1001, 0x1002, 0x1003, 0x1004};
    const uint64_t shihogiriPtr = 0x9001;
    const uint64_t godaiPtr = 0x9002;
    uint64_t buf0[16]{}, buf1[16]{};

    const uint64_t stage1Desired[1] = {shihogiriPtr};
    const uint16_t cnt1 = BuildRouterPtrsEnsuringRows(vanillaRows, 4, stage1Desired, 1, buf0, 16);
    CHECK(cnt1 == 5 && buf0[0] == shihogiriPtr && buf0[1] == 0x1001 && buf0[4] == 0x1004);
    CHECK(RouterContainsRowPtr(buf0, cnt1, shihogiriPtr));
    CHECK(!RouterContainsRowPtr(buf0, cnt1, godaiPtr));

    // Upgrade from Shihogiri-only to Shihogiri+Godai without duplicating Shihogiri
    const uint64_t stage2Desired[2] = {shihogiriPtr, godaiPtr};
    const uint16_t cnt2 = BuildRouterPtrsEnsuringRows(buf0, cnt1, stage2Desired, 2, buf1, 16);
    CHECK(cnt2 == 6 && buf1[0] == godaiPtr && buf1[1] == shihogiriPtr && buf1[2] == 0x1001 && buf1[5] == 0x1004);

    // Idempotent when both are already present
    CHECK(BuildRouterPtrsEnsuringRows(buf1, cnt2, stage2Desired, 2, buf0, 16) == 0);
    return true;
}

bool test_ashina_ichimonji_helpers() {
    ModConfig cfg{};
    CHECK(cfg.ashinaAutoUnlock);
    CHECK(!ParseIniConfig("[AshinaIchimonji]\nAutoUnlock=0\n").ashinaAutoUnlock);
    CHECK(ParseIniConfig("[AshinaIchimonji]\nAutoUnlock=0\nAutoUnlock=1\n").ashinaAutoUnlock);
    CHECK(kSkillKeyAshinaIchimonji == 0xD703u);

    uint8_t tmpl[kTransRowSize]{};
    write_u32(tmpl + 0x5C, 0x1BD40000u);
    uint8_t holdYRow[kTransRowSize]{};
    BuildAshinaHoldYRow(tmpl, holdYRow);
    CHECK(read_u32(holdYRow + 0x00) == (0xFFFF0000u | kActionAshinaIchimonji));
    CHECK(read_u32(holdYRow + 0x3C) == kSkillKeyAshinaIchimonji);
    CHECK(read_u32(holdYRow + 0x40) == 0x0000FFFFu);
    CHECK(read_u32(holdYRow + 0x44) == 0x64640008u);
    CHECK(read_u32(holdYRow + 0x5C) == 0x1BD40000u);

    uint8_t srcD20[kD20Size]{}, outD20[kD20Size]{};
    write_u32(srcD20 + 0x0C, 0xFFFF6335u);
    write_u32(srcD20 + 0xDC, 0x6CB8u);
    srcD20[kD20Size - 1] = 0xAB;
    uint8_t originalD20[kD20Size];
    std::memcpy(originalD20, srcD20, sizeof(srcD20));
    CHECK(!BuildAshinaIchimonjiD20(nullptr, outD20));
    CHECK(!BuildAshinaIchimonjiD20(srcD20, nullptr));
    CHECK(BuildAshinaIchimonjiD20(srcD20, outD20));
    CHECK(read_u32(outD20 + 0x0C) == 0xFFFF6407u);
    CHECK(read_u32(outD20 + 0xDC) == kSkillKeyAshinaIchimonji);
    CHECK(outD20[kD20Size - 1] == 0xAB);
    CHECK(std::memcmp(srcD20, originalD20, sizeof(srcD20)) == 0);

    // Appending a standalone Hold Y skill must preserve the entire Shadow Moon follow-up.
    uint8_t c4Buf[8 + 2 * kC4RowStride]{};
    write_u32(c4Buf + 4, 1);
    auto* moonRow = c4Buf + 8;
    write_u16(moonRow + 0x18, kSkillKeyShadowMoon);
    write_u32(moonRow + 0x1C, 0x00100408u);
    moonRow[0xBA] = moonRow[0xBB] = moonRow[0xBC] = 1;
    uint8_t originalRow[kC4RowStride];
    std::memcpy(originalRow, moonRow, sizeof(originalRow));
    uint32_t rowIdx = 0;
    CHECK(AppendCustomC4Skill(c4Buf, sizeof(c4Buf), kSkillKeyAshinaIchimonji,
                              kSkillKeyShadowMoon, kSkillKeyShihogiri, 0x03u, cfg.ashinaAllowHighStance,
                              cfg.ashinaAllowMidStance, cfg.ashinaAllowLowStance, &rowIdx));
    CHECK(rowIdx == 1 && read_u32(c4Buf + 4) == 2);
    CHECK(std::memcmp(moonRow, originalRow, sizeof(originalRow)) == 0);
    const auto* asRow = moonRow + kC4RowStride;
    CHECK(read_u16(asRow + 0x18) == kSkillKeyAshinaIchimonji);
    CHECK(read_u32(asRow + 0x1C) == 0x00100404u);
    CHECK(read_u32(asRow + 0x2C) == 0x03u && read_u32(asRow + 0x30) == 0x03u);
    CHECK(asRow[0xBA] == 1 && asRow[0xBB] == 0 && asRow[0xBC] == 0);

    uint8_t stBuf[8 + 2 * kSkillTextEntrySize]{};
    write_u32(stBuf + 4, 1);
    auto* moonText = stBuf + 8;
    write_u16(moonText, kSkillKeyShadowMoon);
    write_u32(moonText + 0x04, 1);
    write_u32(moonText + 0x0C, 0x1111u);
    write_u32(moonText + 0x10, 0x2222u);
    write_u32(moonText + 0x18, 0x3333u);
    uint8_t originalText[kSkillTextEntrySize];
    std::memcpy(originalText, moonText, sizeof(originalText));
    uint64_t stPtrs[2] = {reinterpret_cast<uint64_t>(moonText)};
    size_t stPtrCount = 1;
    uint32_t stIdx = 0;
    CHECK(AppendCustomSkillTextEntry(stBuf, sizeof(stBuf), stPtrs, &stPtrCount, 2,
                                     kSkillKeyAshinaIchimonji, kSkillKeyShadowMoon, kSkillKeyShihogiri,
                                     false, kCustomTextIdAshinaName, kCustomTextIdAshinaDesc, &stIdx));
    CHECK(stIdx == 1 && stPtrCount == 2 && read_u32(stBuf + 4) == 2);
    CHECK(stPtrs[0] == reinterpret_cast<uint64_t>(moonText));
    CHECK(std::memcmp(moonText, originalText, sizeof(originalText)) == 0);
    const auto* asText = moonText + kSkillTextEntrySize;
    CHECK(stPtrs[1] == reinterpret_cast<uint64_t>(asText));
    CHECK(read_u16(asText) == kSkillKeyAshinaIchimonji);
    CHECK(read_u32(asText + 0x0C) == 0x7FFF0005u);
    CHECK(read_u32(asText + 0x10) == 0u);
    CHECK(read_u32(asText + 0x18) == 0x7FFF0006u);

    uint8_t atk0[kAttackRowSize]{};
    uint8_t atk1[kAttackRowSize]{};
    CHECK(PatchAshinaIchimonjiAtkRows(atk0, atk1, cfg));
    CHECK(read_u16(atk0 + 0x10) == 70 && read_u16(atk0 + 0x12) == 32);
    CHECK(read_u16(atk1 + 0x10) == 164 && read_u16(atk1 + 0x12) == 76);
    CHECK(read_u16(atk0 + 0x10) + read_u16(atk1 + 0x10) == 234);
    CHECK(read_u16(atk0 + 0x12) + read_u16(atk1 + 0x12) == 108);
    return true;
}

bool test_compute_behind_target_transform() {
    // Target at (1000, 50, 2000) facing +Z (0, 0, 1); player at (1000, 50, 2300)
    const float tPos[4] = {1000.0f, 50.0f, 2000.0f, 1.0f};
    const float tFwd[4] = {0.0f, 0.0f, 1.0f, 0.0f};
    const float pPos[4] = {1000.0f, 50.0f, 2300.0f, 1.0f};
    float outPos[4]{}, outR[4]{}, outU[4]{}, outF[4]{};

    CHECK(ComputeBehindTargetTransform(tPos, tFwd, pPos, 160.0f, outPos, outR, outU, outF));
    CHECK(std::fabs(outPos[0] - 1000.0f) < 0.01f);
    CHECK(std::fabs(outPos[1] - 50.0f) < 0.01f);
    CHECK(std::fabs(outPos[2] - 1840.0f) < 0.01f);
    CHECK(std::fabs(outPos[3] - 1.0f) < 0.01f);
    // Live lp convention: Forward = (fx, 0, fz), Right = (fz, 0, -fx)
    CHECK(std::fabs(outR[0] - 1.0f) < 0.001f && std::fabs(outR[2]) < 0.001f);
    CHECK(std::fabs(outU[1] - 1.0f) < 0.001f);
    CHECK(std::fabs(outF[0]) < 0.001f && std::fabs(outF[2] - 1.0f) < 0.001f);

    // Diagonal forward matches live lp handedness: (-0.0303, 0, 0.9995) -> Right (0.9995, 0, +0.0303)
    const float diagFwd[4] = {-0.0303f, 0.25f, 0.9995f, 0.0f};
    CHECK(ComputeBehindTargetTransform(tPos, diagFwd, pPos, 160.0f, outPos, outR, outU, outF));
    const float dotRF = outR[0] * outF[0] + outR[2] * outF[2];
    const float det = outR[0] * outF[2] - outR[2] * outF[0];
    CHECK(std::fabs(dotRF) < 0.001f);
    CHECK(std::fabs(det - 1.0f) < 0.001f);
    CHECK(outR[0] > 0.99f && outR[2] > 0.02f);

    // Degenerate zero forward falls back to player->target vector
    const float zeroFwd[4] = {0.0f, 0.0f, 0.0f, 0.0f};
    CHECK(ComputeBehindTargetTransform(tPos, zeroFwd, pPos, 160.0f, outPos, outR, outU, outF));
    CHECK(std::fabs(outF[2] + 1.0f) < 0.001f);

    // Out-of-range target (> 25m) rejected
    const float farTarget[4] = {5000.0f, 50.0f, 2000.0f, 1.0f};
    CHECK(!ComputeBehindTargetTransform(farTarget, tFwd, pPos, 160.0f, outPos, outR, outU, outF));

    // NaN rejected
    const float nanPos[4] = {std::nanf(""), 0.0f, 0.0f, 1.0f};
    CHECK(!ComputeBehindTargetTransform(nanPos, tFwd, pPos, 160.0f, outPos, outR, outU, outF));
    return true;
}

bool test_phys_comp_yaw_helpers() {
    // ComputeActorYawFromForward matches live lp+0x140 -> physComp+0xA4 convention
    const float liveFwd[4] = {0.970437f, 0.0f, 0.241356f, 0.0f};
    CHECK(std::fabs(ComputeActorYawFromForward(liveFwd) - 1.32703f) < 0.001f);

    const float northFwd[4] = {0.0f, 0.0f, 1.0f, 0.0f};
    CHECK(std::fabs(ComputeActorYawFromForward(northFwd)) < 0.0001f);

    const float southFwd[4] = {0.0f, 0.0f, -1.0f, 0.0f};
    CHECK(std::fabs(ComputeActorYawFromForward(southFwd) - kActorPi) < 0.001f);

    const float westFwd[4] = {-1.0f, 0.0f, 0.0f, 0.0f};
    CHECK(std::fabs(ComputeActorYawFromForward(westFwd) + kActorPi * 0.5f) < 0.001f);

    const float zeroFwd[4] = {0.0f, 0.0f, 0.0f, 0.0f};
    const float nanFwd[4] = {std::nanf(""), 0.0f, 1.0f, 0.0f};
    CHECK(ComputeActorYawFromForward(zeroFwd) == 0.0f);
    CHECK(ComputeActorYawFromForward(nullptr) == 0.0f);
    CHECK(ComputeActorYawFromForward(nanFwd) == 0.0f);

    // NormalizeActorYawRad wraps into (-pi, +pi]
    CHECK(std::fabs(NormalizeActorYawRad(3.0f * kActorPi) - kActorPi) < 0.001f);
    CHECK(std::fabs(NormalizeActorYawRad(-kActorPi) - kActorPi) < 0.001f);
    CHECK(std::fabs(NormalizeActorYawRad(-2.5f * kActorPi) + 0.5f * kActorPi) < 0.001f);

    // ApplyPhysCompYaw updates yaw & clears active lerp while preserving pitch/roll
    uint8_t phys[0x240]{};
    detail::WriteF32(phys + 0xA0, 0.25f);
    detail::WriteF32(phys + 0xA8, -0.15f);
    detail::WriteF32(phys + 0xBC, 0.5f);
    write_u32(phys + 0xC4, 9u);
    detail::WriteF32(phys + 0xE4, 0.3f);

    CHECK(ApplyPhysCompYaw(phys, 1.32703f));
    CHECK(std::fabs(read_f32(phys + 0xA4) - 1.32703f) < 0.0001f);
    CHECK(std::fabs(read_f32(phys + 0x200) - 1.32703f) < 0.0001f);
    CHECK(std::fabs(read_f32(phys + 0xBC) + 1.0f) < 0.0001f);
    CHECK(std::fabs(read_f32(phys + 0xC0) - kActorTwoPi) < 0.0001f);
    CHECK(read_u32(phys + 0xC4) == 0u);
    CHECK(std::fabs(read_f32(phys + 0xE4) + 1.0f) < 0.0001f);
    CHECK(std::fabs(read_f32(phys + 0xA0) - 0.25f) < 0.0001f);
    CHECK(std::fabs(read_f32(phys + 0xA8) + 0.15f) < 0.0001f);

    CHECK(!ApplyPhysCompYaw(nullptr, 0.0f));
    CHECK(!ApplyPhysCompYaw(phys, std::nanf("")));
    return true;
}

bool test_dragon_flash_vfx_storm() {
    // 1. INI parsing and clamping
    const ModConfig c6 = ParseIniConfig("[DragonFlash]\nExtraSlashVfxPerWave=6\n");
    CHECK(c6.dragonFlashExtraVfxPerWave == 6);
    const ModConfig cClamp = ParseIniConfig("[DragonFlash]\nExtraSlashVfxPerWave=99\n");
    CHECK(cClamp.dragonFlashExtraVfxPerWave == 8);
    const ModConfig cZero = ParseIniConfig("[DragonFlash]\nExtraSlashVfxPerWave=0\n");
    CHECK(cZero.dragonFlashExtraVfxPerWave == 0);

    // 2. Crisp individual slash arc scale
    ModConfig cfg{};
    cfg.dragonFlashSlashRadiusMeters = 2.0f;
    CHECK(std::fabs(ComputeDragonFlashSlashArcScale(cfg) - 1.0f) < 0.001f);
    cfg.dragonFlashSlashRadiusMeters = 5.0f;
    CHECK(std::fabs(ComputeDragonFlashSlashArcScale(cfg) - 1.66f) < 0.01f);
    cfg.dragonFlashSlashRadiusMeters = 12.0f;
    CHECK(std::fabs(ComputeDragonFlashSlashArcScale(cfg) - 1.85f) < 0.001f);

    // 3. BuildDragonFlashExtraSlashes distribution (default 5.0m, 4 per wave -> 7 extra entries)
    cfg.dragonFlashSlashRadiusMeters = 5.0f;
    cfg.dragonFlashExtraVfxPerWave = 4;
    DragonFlashSlashVfx specs0[kDragonFlashMaxExtraSlashesPerWave]{};
    const size_t cnt0 = BuildDragonFlashExtraSlashes(cfg, 0u, specs0, kDragonFlashMaxExtraSlashesPerWave);
    CHECK(cnt0 == 7u);
    CHECK(specs0[0].effectId == kVfxIdKatanaSwordQi);
    CHECK(std::fabs(specs0[0].offsetY - 55.0f) < 0.01f);

    size_t qiCount = 0, windCount = 0;
    float maxRadial = 0.0f;
    for (size_t i = 0; i < cnt0; ++i) {
        if (specs0[i].effectId == kVfxIdKatanaSwordQi) ++qiCount;
        if (specs0[i].effectId == kVfxIdKatanaWindSlash) ++windCount;
        CHECK(specs0[i].offsetY >= 45.0f && specs0[i].offsetY <= 150.0f);
        CHECK(specs0[i].scale >= 1.0f && specs0[i].scale <= 1.85f);
        const float r = std::sqrt(specs0[i].offsetX * specs0[i].offsetX +
                                  specs0[i].offsetZ * specs0[i].offsetZ);
        if (r > maxRadial) maxRadial = r;
    }
    CHECK(qiCount == 5u && windCount == 2u);
    CHECK(maxRadial >= 300.0f && maxRadial <= 460.0f);

    DragonFlashSlashVfx specs1[kDragonFlashMaxExtraSlashesPerWave]{};
    CHECK(BuildDragonFlashExtraSlashes(cfg, 1u, specs1, kDragonFlashMaxExtraSlashesPerWave) == 7u);
    CHECK(std::fabs(specs1[1].offsetX - specs0[1].offsetX) > 10.0f ||
          std::fabs(specs1[1].offsetZ - specs0[1].offsetZ) > 10.0f);

    cfg.dragonFlashExtraVfxPerWave = 0;
    CHECK(BuildDragonFlashExtraSlashes(cfg, 0u, specs0, kDragonFlashMaxExtraSlashesPerWave) == 0u);

    // 4. EulerToUnitQuat
    float q0[4]{};
    EulerToUnitQuat(0.0f, 0.0f, 0.0f, q0);
    CHECK(std::fabs(q0[0]) < 0.0001f && std::fabs(q0[1]) < 0.0001f &&
          std::fabs(q0[2]) < 0.0001f && std::fabs(q0[3] - 1.0f) < 0.0001f);
    float q1[4]{};
    EulerToUnitQuat(1.2f, -0.4f, 0.9f, q1);
    const float qLen = std::sqrt(q1[0]*q1[0] + q1[1]*q1[1] + q1[2]*q1[2] + q1[3]*q1[3]);
    CHECK(std::fabs(qLen - 1.0f) < 0.0001f);

    // 5. BuildDragonFlashExtraAttachParams (root-attached bone=-1, local & world offset modes)
    alignas(16) uint8_t srcParams[kEffectAttachParamsSize]{};
    write_u32(srcParams + 0x00, 0xFFFFFFFFu);
    srcParams[0x04] = 1u; // groundAlign -> must be cleared
    srcParams[0x05] = 0u; // actor-local offset
    detail::WriteF32(srcParams + 0x10, 0.0f);
    detail::WriteF32(srcParams + 0x14, 0.0f);
    detail::WriteF32(srcParams + 0x18, 150.0f);
    detail::WriteF32(srcParams + 0x30, 1.0f);
    detail::WriteF32(srcParams + 0x34, 1.0f);
    detail::WriteF32(srcParams + 0x38, 1.0f);

    const float aR[4] = {0.0f, 0.0f, -1.0f, 0.0f}; // rotated +90 deg yaw
    const float aU[4] = {0.0f, 1.0f, 0.0f, 0.0f};
    const float aF[4] = {1.0f, 0.0f, 0.0f, 0.0f};
    const DragonFlashSlashVfx sampleSpec{kVfxIdKatanaSwordQi, 100.0f, 60.0f, 200.0f, 0.5f, 0.2f, -0.7f, 1.5f};

    alignas(16) uint8_t dstParams[kEffectAttachParamsSize]{};
    BuildDragonFlashExtraAttachParams(srcParams, aR, aU, aF, sampleSpec, dstParams);
    CHECK(read_u32(dstParams + 0x00) == 0xFFFFFFFFu);
    CHECK(dstParams[0x04] == 0u);
    CHECK(std::fabs(read_f32(dstParams + 0x10) - 100.0f) < 0.01f);
    CHECK(std::fabs(read_f32(dstParams + 0x14) - 60.0f) < 0.01f);
    CHECK(std::fabs(read_f32(dstParams + 0x18) - 350.0f) < 0.01f);
    CHECK(std::fabs(read_f32(dstParams + 0x30) - 1.5f) < 0.01f);
    const float pq0 = read_f32(dstParams + 0x20), pq1 = read_f32(dstParams + 0x24);
    const float pq2 = read_f32(dstParams + 0x28), pq3 = read_f32(dstParams + 0x2C);
    CHECK(std::fabs(std::sqrt(pq0*pq0 + pq1*pq1 + pq2*pq2 + pq3*pq3) - 1.0f) < 0.001f);

    // worldSpaceOff == 1 rotates offset by actor basis
    srcParams[0x05] = 1u;
    BuildDragonFlashExtraAttachParams(srcParams, aR, aU, aF, sampleSpec, dstParams);
    CHECK(std::fabs(read_f32(dstParams + 0x10) - 200.0f) < 0.01f);
    CHECK(std::fabs(read_f32(dstParams + 0x14) - 60.0f) < 0.01f);
    CHECK(std::fabs(read_f32(dstParams + 0x18) - 50.0f) < 0.01f);

    // 6. BuildDragonFlashExtraWorldMat
    alignas(16) float srcMat[16] = {
        1, 0, 0, 0,
        0, 1, 0, 0,
        0, 0, 1, 0,
        1000.0f, 50.0f, 2000.0f, 1.0f
    };
    alignas(16) float dstMat[16]{};
    BuildDragonFlashExtraWorldMat(srcMat, aR, aU, aF, sampleSpec, dstMat);
    CHECK(std::fabs(dstMat[12] - 1200.0f) < 0.01f);
    CHECK(std::fabs(dstMat[13] - 110.0f) < 0.01f);
    CHECK(std::fabs(dstMat[14] - 1900.0f) < 0.01f);
    CHECK(std::fabs(dstMat[15] - 1.0f) < 0.001f);
    for (int r = 0; r < 3; ++r) {
        const float n = std::sqrt(dstMat[r*4+0]*dstMat[r*4+0] +
                                  dstMat[r*4+1]*dstMat[r*4+1] +
                                  dstMat[r*4+2]*dstMat[r*4+2]);
        CHECK(std::fabs(n - 1.5f) < 0.001f);
    }
    return true;
}

bool test_dragon_flash_wall_safe_teleport() {
    // 1. ComputePlayerCollisionMask matches GetCollisionFilter(mode, 5, 1)
    CHECK(ComputePlayerCollisionMask(0u) == 0x0140D7ull);
    CHECK(ComputePlayerCollisionMask(1u) == 0x11C0D7ull);
    CHECK(ComputePlayerCollisionMask(2u) == 0x91C0D7ull);

    struct MockWorld {
        bool hasWallMinZ = false;
        float wallMinZ = 0.0f;
        bool boxedIn = false;
        float boxRadius = 40.0f;
        float boxCenterX = 1000.0f;
        float boxCenterZ = 2000.0f;
        bool cliffBehind = false;
        float cliffZ = 1920.0f;
        bool stairsBehind = false;
        float stairsY = 95.0f;
        float floorY = 50.0f;
    };

    const auto mockProbe = [](void* userCtx, const float s[4], const float e[4],
                              float hitP[4], float hitN[4]) -> bool {
        const auto* w = reinterpret_cast<const MockWorld*>(userCtx);
        const float dx = e[0] - s[0];
        const float dy = e[1] - s[1];
        const float dz = e[2] - s[2];
        float bestT = 2.0f;
        float bestNx = 0.0f, bestNy = 1.0f, bestNz = 0.0f;

        // Horizontal wall at z = wallMinZ (blocking z < wallMinZ)
        if (w->hasWallMinZ && std::fabs(dz) > 1e-4f) {
            const float t = (w->wallMinZ - s[2]) / dz;
            if (t >= 0.0f && t <= 1.0f && t < bestT) {
                bestT = t;
                bestNx = 0.0f; bestNy = 0.0f; bestNz = 1.0f;
            }
        }
        // Boxed-in enclosure: 4 walls at boxCenter +/- boxRadius
        if (w->boxedIn) {
            if (std::fabs(dx) > 1e-4f) {
                for (float side : {-1.0f, 1.0f}) {
                    const float t = (w->boxCenterX + side * w->boxRadius - s[0]) / dx;
                    if (t >= 0.0f && t <= 1.0f && t < bestT) {
                        bestT = t;
                        bestNx = -side; bestNy = 0.0f; bestNz = 0.0f;
                    }
                }
            }
            if (std::fabs(dz) > 1e-4f) {
                for (float side : {-1.0f, 1.0f}) {
                    const float t = (w->boxCenterZ + side * w->boxRadius - s[2]) / dz;
                    if (t >= 0.0f && t <= 1.0f && t < bestT) {
                        bestT = t;
                        bestNx = 0.0f; bestNy = 0.0f; bestNz = -side;
                    }
                }
            }
        }
        // Downward ground plane
        if (dy < -1e-4f) {
            const bool overCliff = w->cliffBehind && s[2] < w->cliffZ;
            if (!overCliff) {
                const float gy = (w->stairsBehind && s[2] < 1950.0f) ? w->stairsY : w->floorY;
                const float t = (gy - s[1]) / dy;
                if (t >= 0.0f && t <= 1.0f && t < bestT) {
                    bestT = t;
                    bestNx = 0.0f;
                    bestNy = (w->stairsBehind && s[2] < 1950.0f) ? 0.85f : 1.0f;
                    bestNz = 0.0f;
                }
            }
        }

        if (bestT > 1.0f) return false;
        if (hitP) {
            hitP[0] = s[0] + dx * bestT;
            hitP[1] = s[1] + dy * bestT;
            hitP[2] = s[2] + dz * bestT;
            hitP[3] = 1.0f;
        }
        if (hitN) {
            hitN[0] = bestNx;
            hitN[1] = bestNy;
            hitN[2] = bestNz;
            hitN[3] = 0.0f;
        }
        return true;
    };

    const float tPos[4] = {1000.0f, 50.0f, 2000.0f, 1.0f};
    const float tFwd[4] = {0.0f, 0.0f, 1.0f, 0.0f};
    const float pPos[4] = {1000.0f, 50.0f, 2120.0f, 1.0f};
    float outPos[4]{}, outR[4]{}, outU[4]{}, outF[4]{};
    bool teleported = false;

    // 2. Open flat floor -> full 160cm behind enemy
    MockWorld openW{};
    CHECK(ResolveSafeBehindTargetTransform(
        tPos, tFwd, pPos, 160.0f, mockProbe, &openW, outPos, outR, outU, outF, &teleported));
    CHECK(teleported);
    CHECK(std::fabs(outPos[0] - 1000.0f) < 0.1f &&
          std::fabs(outPos[1] - 50.0f) < 0.1f &&
          std::fabs(outPos[2] - 1840.0f) < 0.1f);
    CHECK(std::fabs(outF[2] - 1.0f) < 0.01f);

    // 3. Wall 140cm behind enemy (z=1860) -> pulls back 60cm margin to z=1920
    MockWorld wall140{};
    wall140.hasWallMinZ = true;
    wall140.wallMinZ = 1860.0f;
    CHECK(ResolveSafeBehindTargetTransform(
        tPos, tFwd, pPos, 160.0f, mockProbe, &wall140, outPos, outR, outU, outF, &teleported));
    CHECK(teleported);
    CHECK(outPos[2] >= 1919.0f && outPos[2] <= 1926.0f);
    CHECK(std::fabs(outF[2] - 1.0f) < 0.01f);

    // 4. Wall pressed right behind enemy (z=1950, 50cm away) -> flanks safely & stays in front of wall
    MockWorld wallClose{};
    wallClose.hasWallMinZ = true;
    wallClose.wallMinZ = 1950.0f;
    CHECK(ResolveSafeBehindTargetTransform(
        tPos, tFwd, pPos, 160.0f, mockProbe, &wallClose, outPos, outR, outU, outF, &teleported));
    CHECK(teleported);
    CHECK(outPos[2] >= 1950.0f + 47.0f);
    // Outward forward points toward targetPos
    const float toTx = tPos[0] - outPos[0], toTz = tPos[2] - outPos[2];
    const float toTLen = std::sqrt(toTx * toTx + toTz * toTz);
    CHECK(toTLen >= 70.0f);
    CHECK((outF[0] * toTx + outF[2] * toTz) / toTLen > 0.99f);

    // 5. Stairs behind enemy (+45cm elevation) -> snaps outPos[1] to 95.0f
    MockWorld stairsW{};
    stairsW.stairsBehind = true;
    stairsW.stairsY = 95.0f;
    CHECK(ResolveSafeBehindTargetTransform(
        tPos, tFwd, pPos, 160.0f, mockProbe, &stairsW, outPos, outR, outU, outF, &teleported));
    CHECK(teleported);
    CHECK(std::fabs(outPos[1] - 95.0f) < 0.1f);

    // 6. Cliff directly behind enemy -> rejects 0 deg and flanks to solid ground
    MockWorld cliffW{};
    cliffW.cliffBehind = true;
    cliffW.cliffZ = 1920.0f;
    CHECK(ResolveSafeBehindTargetTransform(
        tPos, tFwd, pPos, 160.0f, mockProbe, &cliffW, outPos, outR, outU, outF, &teleported));
    CHECK(teleported);
    CHECK(outPos[2] >= 1920.0f);

    // 7. Completely boxed-in enclosure -> does NOT teleport, stays at playerPos facing target
    MockWorld boxW{};
    boxW.boxedIn = true;
    boxW.boxRadius = 40.0f;
    CHECK(ResolveSafeBehindTargetTransform(
        tPos, tFwd, pPos, 160.0f, mockProbe, &boxW, outPos, outR, outU, outF, &teleported));
    CHECK(!teleported);
    CHECK(std::fabs(outPos[0] - pPos[0]) < 0.01f &&
          std::fabs(outPos[1] - pPos[1]) < 0.01f &&
          std::fabs(outPos[2] - pPos[2]) < 0.01f);
    CHECK(std::fabs(outF[2] + 1.0f) < 0.01f);
    return true;
}

bool test_purple_thunder_helpers() {
    CHECK((kResKeyKunimatsu >> 32) == 3ull &&
          (kResKeyKunimatsu & 0xFFFFFFFFull) == 0x000F1A7Full);

    // 1. Config defaults & INI parsing (genuine Kunimatsu single-action port)
    ModConfig cfg{};
    CHECK(cfg.purpleThunderEnabled && cfg.purpleThunderAllowHighStance &&
          cfg.purpleThunderAllowMidStance && cfg.purpleThunderAllowLowStance &&
          cfg.purpleThunderAutoUnlock);
    CHECK(cfg.purpleThunderSpinStartFrame == 0 && cfg.purpleThunderSpinSpeedPct == 320 &&
          cfg.purpleThunderLightningWindupSpeedPct == 360);
    CHECK(std::fabs(cfg.purpleThunderLightningRadiusMeters - 5.6f) < 0.01f);
    CHECK(cfg.purpleThunderBoltHpMv == 55 && cfg.purpleThunderBoltKiMv == 28);

    const ModConfig custom = ParseIniConfig(
        "[PurpleThunder]\nEnabled=0\nAllowLowStance=0\nAutoUnlock=0\n"
        "SpinStartFrame=30\nSpinSpeedPct=280\nLightningWindupSpeedPct=420\n"
        "LightningRadiusMeters=8.5\nBoltHpMv=95\nBoltKiMv=42\n");
    CHECK(!custom.purpleThunderEnabled && custom.purpleThunderAllowHighStance &&
          !custom.purpleThunderAllowLowStance && !custom.purpleThunderAutoUnlock);
    CHECK(custom.purpleThunderSpinStartFrame == 30 && custom.purpleThunderSpinSpeedPct == 280 &&
          custom.purpleThunderLightningWindupSpeedPct == 420);
    CHECK(std::fabs(custom.purpleThunderLightningRadiusMeters - 8.5f) < 0.01f);
    CHECK(custom.purpleThunderBoltHpMv == 95 && custom.purpleThunderBoltKiMv == 42);

    // Clamping bounds
    const ModConfig clamped = ParseIniConfig(
        "[PurpleThunder]\nSpinStartFrame=99\nSpinSpeedPct=900\nLightningWindupSpeedPct=900\n"
        "LightningRadiusMeters=99.0\nBoltHpMv=999\nBoltKiMv=999\n");
    CHECK(clamped.purpleThunderSpinStartFrame == 55 && clamped.purpleThunderSpinSpeedPct == 500 &&
          clamped.purpleThunderLightningWindupSpeedPct == 500);
    CHECK(std::fabs(clamped.purpleThunderLightningRadiusMeters - 12.0f) < 0.01f);
    CHECK(clamped.purpleThunderBoltHpMv == 150 && clamped.purpleThunderBoltKiMv == 100);

    // 2. LB+Y router row (startFrame clamped 0..55)
    uint8_t tmpl[kTransRowSize]{};
    write_u32(tmpl + 0x5C, 0x1BC00000u);
    uint8_t lbyRow[kTransRowSize]{};
    BuildPurpleThunderLBYRow(tmpl, cfg, lbyRow);
    CHECK(read_u32(lbyRow + 0x00) == (0xFFFF0000u | kActionPurpleThunderSpin));
    CHECK(read_u32(lbyRow + 0x3C) == kSkillKeyPurpleThunder);
    CHECK(read_u32(lbyRow + 0x40) == ((0u << 16) | 0xFFFFu));
    CHECK(read_u32(lbyRow + 0x5C) == 0x1BC00000u);

    BuildPurpleThunderLBYRow(tmpl, custom, lbyRow);
    CHECK(read_u32(lbyRow + 0x40) == ((30u << 16) | 0xFFFFu));

    // 3. BuildPurpleThunderKuniD20: action remap, synthetic TMG clip ID, AI slot clear,
    //    Takumi skill key, player Idle return, Ki Pulse timing, and G1A hash preservation
    uint8_t srcKuniD20[kD20Size]{}, outKuniD20[kD20Size]{};
    write_u32(srcKuniD20 + 0x0C, 0xFFFF4E81u);
    write_u32(srcKuniD20 + 0x20, kKuniPurpleThunderSrcClipId);
    write_u16(srcKuniD20 + 0x40, 0x2758u);
    write_u16(srcKuniD20 + 0x46, 0x2723u);
    write_u16(srcKuniD20 + 0xA0, 60u); // vanilla slow-mo recovery slot
    write_u16(srcKuniD20 + 0xA2, 220u);
    write_u16(srcKuniD20 + 0xA4, 0xFFFFu);
    write_u32(srcKuniD20 + 0xDC, 0u);
    write_u16(srcKuniD20 + 0xE0, 0x4E22u);
    write_u32(srcKuniD20 + 0xF0, 0x9D0F7819u);
    uint8_t origKuniD20[kD20Size];
    std::memcpy(origKuniD20, srcKuniD20, sizeof(srcKuniD20));

    CHECK(BuildPurpleThunderKuniD20(srcKuniD20, custom, outKuniD20));
    CHECK(std::memcmp(srcKuniD20, origKuniD20, sizeof(srcKuniD20)) == 0);
    CHECK(read_u32(outKuniD20 + 0x0C) == (0xFFFF0000u | kActionPurpleThunderSpin));
    CHECK(read_u32(outKuniD20 + 0x20) == kAnimKuniPurpleThunder);
    for (size_t off = 0x40; off < 0xA0; off += 6) {
        CHECK(read_u16(outKuniD20 + off + 0) == 0xFFFFu &&
              read_u16(outKuniD20 + off + 2) == 0xFFFFu &&
              read_u16(outKuniD20 + off + 4) == 0x0000u);
    }
    CHECK(read_u16(outKuniD20 + 0xA0) == 280u && read_u16(outKuniD20 + 0xA2) == 30u &&
          read_u16(outKuniD20 + 0xA4) == 58u);
    CHECK(read_u16(outKuniD20 + 0xA6) == 420u && read_u16(outKuniD20 + 0xA8) == 98u &&
          read_u16(outKuniD20 + 0xAA) == 205u);
    CHECK(read_u16(outKuniD20 + 0xAC) == 130u && read_u16(outKuniD20 + 0xAE) == 220u &&
          read_u16(outKuniD20 + 0xB0) == 0xFFFFu);
    for (size_t off = 0xB2; off < 0xDC; off += 6) {
        CHECK(read_u16(outKuniD20 + off + 0) == 0xFFFFu &&
              read_u16(outKuniD20 + off + 2) == 0u &&
              read_u16(outKuniD20 + off + 4) == 0xFFFFu);
    }
    CHECK(read_u32(outKuniD20 + 0xDC) == kSkillKeyPurpleThunder);
    CHECK(read_u16(outKuniD20 + 0xE0) == 0x0002u);
    CHECK(read_u16(outKuniD20 + 0xE8) == 232u && read_u16(outKuniD20 + 0xEA) == 248u &&
          read_u16(outKuniD20 + 0xEE) == 228u && read_u16(outKuniD20 + 0x120) == 232u &&
          read_u16(outKuniD20 + 0x124) == 0xFF28u);
    CHECK(read_u32(outKuniD20 + 0xF0) == 0x9D0F7819u);

    // 4. BuildPurpleThunderKuniAtkRows: 5 hits synced to Kunimatsu frames (60, 73, 93, 211, 215)
    uint8_t srcSoumakiAtk[kAttackRowSize]{};
    srcSoumakiAtk[0x37] = 3u;
    uint8_t kuniAtks[kPurpleThunderKuniAtkCount][kAttackRowSize]{};
    CHECK(BuildPurpleThunderKuniAtkRows(srcSoumakiAtk, cfg, kuniAtks));
    const uint16_t expFrames[kPurpleThunderKuniAtkCount] = {60u, 73u, 93u, 211u, 215u};
    const uint16_t expRadii[kPurpleThunderKuniAtkCount] = {240u, 240u, 260u, 300u, 560u};
    for (size_t i = 0; i < kPurpleThunderKuniAtkCount; ++i) {
        const auto* r = kuniAtks[i];
        CHECK(r[0x37] == 3u);
        CHECK((read_u16(r + 0x04) & 0x0040u) != 0);
        CHECK(read_u16(r + 0x08) == expFrames[i] && read_u16(r + 0x0A) == 0xFFFFu);
        CHECK(read_u16(r + 0x20) == 0xFF02u);
        CHECK(read_u16(r + 0x38) == expRadii[i]);
        CHECK(read_u16(r + 0x88) == 0x000Du && read_u16(r + 0x92) == 0x00FFu &&
              read_u16(r + 0x94) == 0x0401u);
    }
    CHECK(read_u16(kuniAtks[4] + 0x10) == 55u && read_u16(kuniAtks[4] + 0x12) == 28u);

    // 5. BuildPurpleThunderKuniTransitions: shifts positive fLo by +72, leaves fLo <= 0 untouched
    uint8_t trIdle[kTransRowSize]{}, trCancel[kTransRowSize]{}, trBounded[kTransRowSize]{};
    write_u16(trIdle + 0x0C, 0x8000u);   // -32768 (Idle/interrupt)
    write_u16(trIdle + 0x0E, 0x7FFFu);
    write_u16(trCancel + 0x0C, 160u);    // positive fLo -> 232
    write_u16(trCancel + 0x0E, 0x7FFFu); // unbounded fHi stays 0x7FFF
    write_u16(trBounded + 0x0C, 170u);   // positive fLo -> 242
    write_u16(trBounded + 0x0E, 190u);   // bounded fHi -> 262
    const uint64_t inTrs[3] = {
        reinterpret_cast<uint64_t>(trIdle),
        reinterpret_cast<uint64_t>(trCancel),
        reinterpret_cast<uint64_t>(trBounded)
    };
    uint8_t outRows[8][kTransRowSize]{};
    uint64_t outPtrs[8]{};
    const uint16_t cnt = BuildPurpleThunderKuniTransitions(inTrs, 3, outRows, outPtrs, 8);
    CHECK(cnt == 3u);
    CHECK(read_u16(outRows[0] + 0x0C) == 0x8000u && read_u16(outRows[0] + 0x0E) == 0x7FFFu);
    CHECK(read_u16(outRows[1] + 0x0C) == 232u && read_u16(outRows[1] + 0x0E) == 0x7FFFu);
    CHECK(read_u16(outRows[2] + 0x0C) == 242u && read_u16(outRows[2] + 0x0E) == 262u);
    CHECK(outPtrs[0] == reinterpret_cast<uint64_t>(outRows[0]) &&
          outPtrs[1] == reinterpret_cast<uint64_t>(outRows[1]) &&
          outPtrs[2] == reinterpret_cast<uint64_t>(outRows[2]));
    return true;
}

bool test_sawagiri_dash_helpers() {
    // 1. Defaults & INI parsing / clamping
    ModConfig cfg{};
    CHECK(cfg.sawagiriDashEnabled && cfg.sawagiriAllowHighStance &&
          cfg.sawagiriAllowMidStance && cfg.sawagiriAllowLowStance &&
          cfg.sawagiriAutoUnlock);
    CHECK(cfg.sawagiriDashSpeedPct == 120 && cfg.sawagiriHitRadiusCm == 95);
    CHECK(cfg.sawagiriDashHpMv == 24 && cfg.sawagiriDashKiMv == 14);
    CHECK(cfg.sawagiriFinish1HpMv == 39 && cfg.sawagiriFinish1KiMv == 24 &&
          cfg.sawagiriFinish2HpMv == 42 && cfg.sawagiriFinish2KiMv == 30 &&
          cfg.sawagiriFinishRadiusCm == 650);

    const ModConfig custom = ParseIniConfig(
        "[SawagiriDash]\nEnabled=0\nAllowLowStance=0\nAutoUnlock=0\n"
        "DashSpeedPct=160\nHitRadiusCm=130\nFinishRadiusCm=750\nDashHpMv=30\nDashKiMv=18\n"
        "Finish1HpMv=50\nFinish1KiMv=32\nFinish2HpMv=60\nFinish2KiMv=40\n");
    CHECK(!custom.sawagiriDashEnabled && custom.sawagiriAllowHighStance &&
          !custom.sawagiriAllowLowStance && !custom.sawagiriAutoUnlock);
    CHECK(custom.sawagiriDashSpeedPct == 160 && custom.sawagiriHitRadiusCm == 130 &&
          custom.sawagiriFinishRadiusCm == 750);
    CHECK(custom.sawagiriDashHpMv == 30 && custom.sawagiriDashKiMv == 18);
    CHECK(custom.sawagiriFinish1HpMv == 50 && custom.sawagiriFinish1KiMv == 32 &&
          custom.sawagiriFinish2HpMv == 60 && custom.sawagiriFinish2KiMv == 40);

    const ModConfig clamped = ParseIniConfig(
        "[SawagiriDash]\nDashSpeedPct=999\nHitRadiusCm=999\nFinishRadiusCm=9999\nDashHpMv=999\nDashKiMv=999\n"
        "Finish1HpMv=999\nFinish1KiMv=999\nFinish2HpMv=999\nFinish2KiMv=999\n");
    CHECK(clamped.sawagiriDashSpeedPct == 300 && clamped.sawagiriHitRadiusCm == 200 &&
          clamped.sawagiriFinishRadiusCm == 1200);
    CHECK(clamped.sawagiriDashHpMv == 150 && clamped.sawagiriDashKiMv == 100);
    CHECK(clamped.sawagiriFinish1HpMv == 200 && clamped.sawagiriFinish1KiMv == 150 &&
          clamped.sawagiriFinish2HpMv == 200 && clamped.sawagiriFinish2KiMv == 150);

    // 2. LB+Y router row
    uint8_t tmpl[kTransRowSize]{};
    write_u32(tmpl + 0x5C, 0x1BC00000u);
    uint8_t lbyRow[kTransRowSize]{};
    BuildSawagiriLBYRow(tmpl, lbyRow);
    CHECK(read_u32(lbyRow + 0x00) == (0xFFFF0000u | kActionSawagiriDash));
    CHECK(read_u32(lbyRow + 0x3C) == kSkillKeySawagiriDash);
    CHECK(read_u32(lbyRow + 0x40) == 0x0000FFFFu);
    CHECK(read_u32(lbyRow + 0x5C) == 0x1BC00000u);

    // 3. BuildSawagiriDashD20: preserves 0x0036/0x0090/0x2711/0x2758, clears late re-sheathe/grapple codes
    uint8_t src16bcD20[kD20Size]{}, outDashD20[kD20Size]{};
    write_u32(src16bcD20 + 0x0C, 0xFFFF16BCu);
    write_u32(src16bcD20 + 0x10, 0x0000FF05u);
    write_u32(src16bcD20 + 0xE4, 0x0001525Du);
    write_u32(src16bcD20 + 0xF0, 0xF3D943EAu);
    write_u16(src16bcD20 + 0x40, 0x0036u); write_u16(src16bcD20 + 0x42, 0u);   write_u16(src16bcD20 + 0x44, 14u);
    write_u16(src16bcD20 + 0x46, 0x2711u); write_u16(src16bcD20 + 0x48, 0u);   write_u16(src16bcD20 + 0x4A, 0xFFFFu);
    write_u16(src16bcD20 + 0x4C, 0x2738u); write_u16(src16bcD20 + 0x4E, 290u); write_u16(src16bcD20 + 0x50, 0xFFFFu);
    write_u16(src16bcD20 + 0x6A, 0x0090u); write_u16(src16bcD20 + 0x6C, 0u);   write_u16(src16bcD20 + 0x6E, 30u);
    write_u16(src16bcD20 + 0x70, 0x272Au); write_u16(src16bcD20 + 0x72, 120u); write_u16(src16bcD20 + 0x74, 0xFFFFu);
    write_u16(src16bcD20 + 0xA0, 300u);    write_u16(src16bcD20 + 0xA2, 40u);  write_u16(src16bcD20 + 0xA4, 80u);

    CHECK(BuildSawagiriDashD20(src16bcD20, cfg, outDashD20));
    CHECK(read_u32(outDashD20 + 0x0C) == (0xFFFF0000u | kActionSawagiriDash));
    CHECK(read_u32(outDashD20 + 0x18) == 0x194C0200u);
    CHECK(read_u32(outDashD20 + 0xDC) == kSkillKeySawagiriDash);
    CHECK(read_u16(outDashD20 + 0xE0) == 0x0002u);
    CHECK(read_u32(outDashD20 + 0xE4) == 0x00010001u);
    CHECK(read_u32(outDashD20 + 0xF0) == 0xF3D943EAu);
    CHECK(read_u16(outDashD20 + 0x40) == 0x0036u && read_u16(outDashD20 + 0x6A) == 0x0090u);
    CHECK(read_u16(outDashD20 + 0x4C) == 0xFFFFu && read_u16(outDashD20 + 0x70) == 0xFFFFu);
    CHECK(read_u16(outDashD20 + 0xA0) == 120u && read_u16(outDashD20 + 0xA2) == 0u &&
          read_u16(outDashD20 + 0xA4) == 34u);

    // 4. BuildSawagiriDashAtkRows: preserves 0x1029/0x0089 control probes (w04 untouched!) at f=2..26, staggers ATK[2] to f=4..26
    uint8_t probe0[kAttackRowSize]{}, probe1[kAttackRowSize]{}, soumakiAtk[kAttackRowSize]{};
    write_u16(probe0 + 0x00, 0x0048u); write_u32(probe0 + 0x04, 0x00000000u);
    write_u32(probe0 + 0x40, 0x00540000u); write_u16(probe0 + 0x4C, 0x1029u);
    write_u16(probe1 + 0x00, 0x0008u); write_u32(probe1 + 0x04, 0x00020000u);
    write_u32(probe1 + 0x40, 0x00540200u); write_u16(probe1 + 0x4C, 0x0089u);
    soumakiAtk[0x37] = 3u;
    uint8_t dashAtks[3][kAttackRowSize]{};
    CHECK(BuildSawagiriDashAtkRows(probe0, probe1, soumakiAtk, cfg, dashAtks));
    CHECK(read_u16(dashAtks[0] + 0x00) == 0x0048u && read_u32(dashAtks[0] + 0x04) == 0x00000000u &&
          read_u16(dashAtks[0] + 0x08) == 2u && read_u16(dashAtks[0] + 0x0C) == 24u &&
          read_u16(dashAtks[0] + 0x10) == 0u && read_u16(dashAtks[0] + 0x38) == 95u &&
          read_u16(dashAtks[0] + 0x4C) == 0x1029u);
    CHECK(read_u16(dashAtks[1] + 0x00) == 0x0008u && read_u32(dashAtks[1] + 0x04) == 0x00020000u &&
          read_u16(dashAtks[1] + 0x08) == 2u && read_u16(dashAtks[1] + 0x0C) == 24u &&
          read_u16(dashAtks[1] + 0x4C) == 0x0089u);
    CHECK(read_u16(dashAtks[2] + 0x00) == 0x0008u && (read_u16(dashAtks[2] + 0x04) & 0x0040u) != 0 &&
          read_u16(dashAtks[2] + 0x08) == 4u && read_u16(dashAtks[2] + 0x0C) == 22u &&
          read_u16(dashAtks[2] + 0x10) == 24u && read_u16(dashAtks[2] + 0x12) == 14u &&
          read_u16(dashAtks[2] + 0x38) == 95u && read_u16(dashAtks[2] + 0x4C) == 0u &&
          read_u32(dashAtks[2] + 0xA4) == 0xFFFF0200u);

    // 5. BuildSawagiriDashTransitions: Priority 0 (real 0x16BC on 0x0013), Priority 1 (0x6269 on 0x0011), Priority 2 (whiff 0x0002)
    uint8_t trInterrupt[kTransRowSize]{}, trReSheathe[kTransRowSize]{}, trPosCancel[kTransRowSize]{};
    write_u32(trInterrupt + 0x00, 0xFFFF0FC3u); write_u16(trInterrupt + 0x0C, 0x8000u);
    write_u32(trReSheathe + 0x00, 0xFFFF0000u | kActionSawagiriReSheathe); write_u16(trReSheathe + 0x0C, 120u);
    write_u32(trPosCancel + 0x00, 0xFFFF61ACu); write_u16(trPosCancel + 0x0C, 80u);
    const uint64_t inTrs[3] = {
        reinterpret_cast<uint64_t>(trInterrupt),
        reinterpret_cast<uint64_t>(trReSheathe),
        reinterpret_cast<uint64_t>(trPosCancel)
    };
    uint8_t ctrlRow[kTransRowSize]{}, hitRow[kTransRowSize]{}, missRow[kTransRowSize]{};
    uint64_t outPtrs[16]{};
    const uint16_t cnt = BuildSawagiriDashTransitions(inTrs, 3, ctrlRow, hitRow, missRow, outPtrs, 16);
    CHECK(cnt == 4u);
    CHECK(outPtrs[0] == reinterpret_cast<uint64_t>(ctrlRow) &&
          read_u32(ctrlRow + 0x00) == (0xFFFF0000u | kActionSawagiriSlashSrc) &&
          read_u32(ctrlRow + 0x0C) == ((34u << 16) | 2u) &&
          read_u32(ctrlRow + 0x20) == kTransCondSawagiriControl &&
          read_u32(ctrlRow + 0x40) == 0x0000FFFFu &&
          read_u32(ctrlRow + 0x44) == 0x6464FF00u);
    CHECK(outPtrs[1] == reinterpret_cast<uint64_t>(hitRow) &&
          read_u32(hitRow + 0x00) == (0xFFFF0000u | kActionSawagiriSheathe) &&
          read_u32(hitRow + 0x0C) == ((36u << 16) | 28u) &&
          read_u32(hitRow + 0x20) == kTransCondSawagiriHit &&
          read_u32(hitRow + 0x40) == ((50u << 16) | 0xFFFFu));
    CHECK(outPtrs[2] == reinterpret_cast<uint64_t>(missRow) &&
          read_u32(missRow + 0x00) == 0xFFFF0002u &&
          read_u16(missRow + 0x0C) == 34u &&
          read_u32(missRow + 0x20) == 0xFFFFFFFFu);
    CHECK(outPtrs[3] == inTrs[0]);

    // 6. Stage 2 (non-controlled sheathe finisher with wide 6.5m AOE & distinct multi-hit groups)
    uint8_t sheatheD20[kD20Size]{};
    CHECK(BuildSawagiriSheatheD20(src16bcD20, sheatheD20));
    CHECK(read_u32(sheatheD20 + 0x0C) == (0xFFFF0000u | kActionSawagiriSheathe) &&
          read_u32(sheatheD20 + 0xDC) == kSkillKeySawagiriDash &&
          read_u32(sheatheD20 + 0xE4) == 0x00010001u &&
          read_u16(sheatheD20 + 0x70) == 0xFFFFu &&
          read_u16(sheatheD20 + 0xA0) == 300u);

    uint8_t sheatheAtks[2][kAttackRowSize]{};
    CHECK(BuildSawagiriSheatheAtkRows(soumakiAtk, cfg, sheatheAtks));
    CHECK(read_u16(sheatheAtks[0] + 0x06) == 0x0000u && read_u16(sheatheAtks[0] + 0x08) == 94u &&
          read_u16(sheatheAtks[0] + 0x0C) == 3u && read_u16(sheatheAtks[0] + 0x10) == 39u &&
          read_u16(sheatheAtks[0] + 0x12) == 24u && read_u16(sheatheAtks[0] + 0x38) == 650u &&
          read_u16(sheatheAtks[0] + 0x3A) == 260u && read_u32(sheatheAtks[0] + 0xA4) == 0xFFFF0000u);
    CHECK(read_u16(sheatheAtks[1] + 0x06) == 0x0002u && read_u16(sheatheAtks[1] + 0x08) == 98u &&
          read_u16(sheatheAtks[1] + 0x0C) == 4u && read_u16(sheatheAtks[1] + 0x10) == 42u &&
          read_u16(sheatheAtks[1] + 0x12) == 30u && read_u16(sheatheAtks[1] + 0x38) == 650u &&
          read_u16(sheatheAtks[1] + 0x3A) == 260u && read_u32(sheatheAtks[1] + 0xA4) == 0xFFFF0100u);
    return true;
}

bool test_param_table_restore_and_exit_safety() {
    // 1. InsertHashTableEntry backup + RestoreParamTableBackup
    alignas(8) uint8_t buckets[8 * 16]{};
    for (size_t i = 0; i < 16; ++i) {
        write_u16(buckets + i * 8u, 0xFFFFu);
        write_u32(buckets + i * 8u + 4u, 0xFFFFFFFFu);
    }
    uint8_t origBuckets[sizeof(buckets)];
    std::memcpy(origBuckets, buckets, sizeof(buckets));

    uint8_t hashObj[0x18]{};
    write_u16(hashObj + 0x04, 0xFFFFu);
    write_u64(hashObj + 0x08, reinterpret_cast<uint64_t>(buckets));
    write_u64(hashObj + 0x10, reinterpret_cast<uint64_t>(buckets + sizeof(buckets)));

    alignas(8) uint8_t c4Mgr[0x40]{};
    alignas(8) uint8_t stMgr[0x40]{};
    constexpr uint64_t kOrigC4 = 0x11110000ull;
    constexpr uint64_t kPatchedC4 = 0x22220000ull;
    constexpr uint64_t kOrigSt = 0x33330000ull;
    constexpr uint64_t kPatchedSt = 0x44440000ull;
    constexpr uint64_t kOrigVecB = 0x55550000ull;
    constexpr uint64_t kOrigVecE = 0x55551000ull;
    constexpr uint64_t kOrigVecC = 0x55552000ull;
    constexpr uint64_t kPatchedVecB = 0x66660000ull;

    write_u64(c4Mgr + 0x00, kPatchedC4);
    write_u64(stMgr + 0x00, kPatchedSt);
    write_u64(stMgr + 0x28, kPatchedVecB);
    write_u64(stMgr + 0x30, kPatchedVecB + 800);
    write_u64(stMgr + 0x38, kPatchedVecB + 16384);

    ParamTableRestoreBackup backup{};
    backup.c4Mgr = c4Mgr;
    backup.origC4Header = kOrigC4;
    backup.patchedC4Header = kPatchedC4;
    backup.stMgr = stMgr;
    backup.origStHeader = kOrigSt;
    backup.patchedStHeader = kPatchedSt;
    backup.origStVecBegin = kOrigVecB;
    backup.origStVecEnd = kOrigVecE;
    backup.origStVecCap = kOrigVecC;
    backup.patchedStVecBegin = kPatchedVecB;
    backup.valid = true;

    HashTableSlotBackup hb1{}, hb2{};
    CHECK(InsertHashTableEntry(hashObj, kSkillKeyDragonFlash, 1191u, &hb1));
    RecordHashBackup(backup, hb1);
    CHECK(InsertHashTableEntry(hashObj, kSkillKeyPurpleThunder, 1194u, &hb2));
    RecordHashBackup(backup, hb2);
    CHECK(backup.hashBackupCount == 2u);
    CHECK(std::memcmp(buckets, origBuckets, sizeof(buckets)) != 0);

    CHECK(RestoreParamTableBackup(backup));
    CHECK(!backup.valid && backup.hashBackupCount == 0u);
    CHECK(std::memcmp(buckets, origBuckets, sizeof(buckets)) == 0);
    CHECK(read_u64(c4Mgr + 0x00) == kOrigC4);
    CHECK(read_u64(stMgr + 0x00) == kOrigSt);
    CHECK(read_u64(stMgr + 0x28) == kOrigVecB);
    CHECK(read_u64(stMgr + 0x30) == kOrigVecE);
    CHECK(read_u64(stMgr + 0x38) == kOrigVecC);
    // Idempotent second call
    CHECK(!RestoreParamTableBackup(backup));

    // Must not clobber pointers if game already swapped them
    write_u64(c4Mgr + 0x00, 0x99990000ull);
    backup.valid = true;
    CHECK(RestoreParamTableBackup(backup));
    CHECK(read_u64(c4Mgr + 0x00) == 0x99990000ull);

    // 2. RestoreC4RowBackup
    uint8_t row[kC4RowStride]{};
    C4Backup rowBackup{};
    rowBackup.row = row;
    rowBackup.flags = 0x12345678u;
    rowBackup.slot1 = 0x28u;
    rowBackup.slot2 = 0x28u;
    rowBackup.high = 1;
    rowBackup.mid = 0;
    rowBackup.low = 1;
    rowBackup.valid = true;
    CHECK(RestoreC4RowBackup(rowBackup));
    CHECK(!rowBackup.valid);
    CHECK(read_u32(row + 0x1C) == 0x12345678u);
    CHECK(read_u32(row + 0x2C) == 0x28u && read_u32(row + 0x30) == 0x28u);
    CHECK(row[0xBA] == 1 && row[0xBB] == 0 && row[0xBC] == 1);
    CHECK(!RestoreC4RowBackup(rowBackup));

    // 3. TrampolineHook14::AbandonOnProcessExit leaves patched bytes untouched on destruction
    auto* codePage = static_cast<uint8_t*>(
        ::VirtualAlloc(nullptr, 4096, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE));
    CHECK(codePage != nullptr);
    std::memset(codePage, 0x90, 32);
    codePage[14] = 0xC3;
    void* origTramp = nullptr;
    {
        TrampolineHook14 hook;
        CHECK(hook.Install(codePage, codePage + 64, nullptr, &origTramp));
        CHECK(origTramp != nullptr);
        CHECK(codePage[0] == 0xFF && codePage[1] == 0x25);
        hook.AbandonOnProcessExit();
    }
    // After destructor, bytes are still the jump (no VirtualProtect/memcpy/VirtualFree ran in dtor)
    CHECK(codePage[0] == 0xFF && codePage[1] == 0x25);
    ::VirtualFree(origTramp, 0, MEM_RELEASE);
    ::VirtualFree(codePage, 0, MEM_RELEASE);
    return true;
}

} // namespace

int main() {
    struct Test {
        const char* name;
        bool (*run)();
    };
    const Test tests[] = {
        {"test_ini_parser", test_ini_parser},
        {"test_aob_and_rip", test_aob_and_rip},
        {"test_c4_patch", test_c4_patch},
        {"test_extended_param_capacity", test_extended_param_capacity},
        {"test_lbx_router_patch", test_lbx_router_patch},
        {"test_tsubame_giant_thrust_patch", test_tsubame_giant_thrust_patch},
        {"test_trampoline_hook14_live", test_trampoline_hook14_live},
        {"test_trampoline_hook15_live", test_trampoline_hook15_live},
        {"test_shihogiri_takumi_patch", test_shihogiri_takumi_patch},
        {"test_tenpu_fast_patch", test_tenpu_fast_patch},
        {"test_vfx_scale_helpers", test_vfx_scale_helpers},
        {"test_dragon_flash_and_ashina_c4", test_dragon_flash_and_ashina_c4},
        {"test_dragon_flash_patch_helpers", test_dragon_flash_patch_helpers},
        {"test_dragon_flash_standalone_tables", test_dragon_flash_standalone_tables},
        {"test_validate_moveset_f0_table", test_validate_moveset_f0_table},
        {"test_godai_rinten_helpers", test_godai_rinten_helpers},
        {"test_ashina_ichimonji_helpers", test_ashina_ichimonji_helpers},
        {"test_compute_behind_target_transform", test_compute_behind_target_transform},
        {"test_phys_comp_yaw_helpers", test_phys_comp_yaw_helpers},
        {"test_dragon_flash_vfx_storm", test_dragon_flash_vfx_storm},
        {"test_dragon_flash_wall_safe_teleport", test_dragon_flash_wall_safe_teleport},
        {"test_purple_thunder_helpers", test_purple_thunder_helpers},
        {"test_sawagiri_dash_helpers", test_sawagiri_dash_helpers},
        {"test_param_table_restore_and_exit_safety", test_param_table_restore_and_exit_safety}
    };

    int failures = 0;
    for (const auto& test : tests) {
        const bool passed = test.run();
        std::printf("%s %s\n", passed ? "[PASS]" : "[FAIL]", test.name);
        if (!passed) ++failures;
    }
    return failures == 0 ? 0 : 1;
}
