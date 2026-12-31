#pragma once

#include <cstdint>
#include <cstddef>
#include <cstring>
#include <string>
#include <vector>
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <cctype>
#include <windows.h>

namespace katana_mod {

struct ModConfig {
    bool shihogiriEnabled = true;
    uint32_t shihogiriCommandSlot = 0x28; // 0x28 = LB+X (E + Left Click), 0x03 = Hold X
    bool allowHighStance = true;
    bool allowMidStance = true;
    bool allowLowStance = true;
    uint16_t shihogiriTargetAction = 0x6339;
    bool fixTakumiDamage = true;

    bool giantThrustEnabled = true;
    bool enableOnTsubame2 = true;
    bool enableOnTsubame1 = false;
    uint16_t giantThrustAction = 0x6404; // 0x6404 Yasha Ren, 0x632E instant, 0x632F max-charge, 0x632D chargeable
    uint16_t giantThrustStartFrame = 0;  // 0 = auto (74 for 0x6404 zero-charge, 40 for 0x632E/0x632F)
    uint16_t bufferStartFrame = 10;
    uint16_t cancelStartFrame = 22;
    bool requireYashaUnlocked = false;

    bool tenpuFastEnabled = true;
    float tenpuFinalWaveRadiusMeters = 15.0f; // vanilla = 6.0m
    uint16_t tenpuStartupSpeedPct = 260;      // vanilla = 60% + 10% freeze
    uint16_t tenpuEntryStartFrame = 20;       // vanilla = 8
    bool tenpuInstantKiPulseCast = true;
    bool tenpuSyncVisualVfxScale = true;

    // Dragon Flash (Quick Attack -> LB+X, Slot 0x23, standalone skill 0xD701)
    bool dragonFlashEnabled = true;
    bool dragonFlashAllowHighStance = true;
    bool dragonFlashAllowMidStance = true;
    bool dragonFlashAllowLowStance = true;
    bool dragonFlashAutoUnlock = true;
    uint16_t dragonFlashDashStartFrame = 24;   // 0..38 (frame 40 = thrust hit)
    uint16_t dragonFlashDashSpeedPct = 180;    // 80..400
    uint16_t dragonFlashDashHitRadiusCm = 55;  // 25..150 (vanilla 0x632E = 30)
    uint16_t dragonFlashSlashStartFrame = 56;  // 0..100 (0x6316 Atk[0..4] = 118..138)
    bool dragonFlashTeleportOnHit = true;
    float dragonFlashBehindDistMeters = 1.6f;  // 0.8..3.5 (1m = 100cm)
    float dragonFlashSlashRadiusMeters = 5.0f; // 2.0..12.0 (vanilla 0x63DC = 2.0m)
    bool dragonFlashSyncVfxScale = true;
    uint16_t dragonFlashExtraVfxPerWave = 4;   // 0..8 extra distributed sword-qi slashes per wave (6 waves total)

    // Ashina Style - Ichimonji (standalone 0xD703, High Stance Hold Y, Slot 0x03, vanilla 0x6CB8 untouched)
    bool ashinaIchimonjiEnabled = true;
    bool ashinaAllowHighStance = true;
    bool ashinaAllowMidStance = false;
    bool ashinaAllowLowStance = false;
    bool ashinaAutoUnlock = true;
    uint16_t ashinaHit1HpMv = 70;              // 70 + 164 = 234 (Musoken full charge)
    uint16_t ashinaHit1KiMv = 32;              // 32 + 76 = 108 (Musoken full charge)
    uint16_t ashinaHit2HpMv = 164;
    uint16_t ashinaHit2KiMv = 76;

    // Godai Rinten (ported from Dual Swords 0x58C3/0x63F6, standalone Katana skill 0xD702)
    bool godaiRintenEnabled = true;
    uint32_t godaiRintenCommandSlot = 0x28; // 0x28 = LB+X (default), 0x31 = LB+Y, 0x03 = Hold Y
    bool godaiAllowHighStance = true;
    bool godaiAllowMidStance = true;
    bool godaiAllowLowStance = true;
    bool godaiAutoUnlock = true;
    uint16_t godaiEntryStartFrame = 14;       // 0..34 (first hit at frame 49)
    uint16_t godaiStartupSpeedPct = 240;      // 100..400 (100 preserves the vanilla speed curve)

    // Purple Thunder Soumaki ("紫雷总卷", standalone Katana skill 0xD704 on LB+Y Slot 0x31)
    // Uses Tokugawa Kunimatsu's genuine Boss animation, TMG_PACK timeline, and VFX (0x0003_000F1A7F / 0x4E81)
    bool purpleThunderEnabled = true;
    bool purpleThunderAllowHighStance = true;
    bool purpleThunderAllowMidStance = true;
    bool purpleThunderAllowLowStance = true;
    bool purpleThunderAutoUnlock = true;
    uint16_t purpleThunderSpinStartFrame = 0;            // 0..55 (Kunimatsu 3 slashes at f=60/73/93, lightning at f=211)
    uint16_t purpleThunderSpinSpeedPct = 320;            // 100..500 (startup speed for f=SpinStartFrame..58, 320 = ~0.30s)
    uint16_t purpleThunderLightningWindupSpeedPct = 360; // 100..500 (post-slash to lightning speed for f=98..205, 360 = ~0.50s)
    float purpleThunderLightningRadiusMeters = 5.6f;     // 3.0..12.0 (outer falling lightning storm radius)
    uint16_t purpleThunderBoltHpMv = 55;                 // 10..150 (outer falling lightning detonation HP MV)
    uint16_t purpleThunderBoltKiMv = 28;                 // 0..100 (outer falling lightning detonation Ki MV)

    // Sawagiri Dash ("瞬步·泽雾", standalone Katana skill 0xD705 on LB+Y Slot 0x31)
    // Forward step-through dash (0x6268 from 0x16BC); miss skips re-sheathe for traversal,
    // hit controllable enemy -> real 0x16BC (native 0x16BD freeze + twin cut + 0x63E5 re-sheathe),
    // hit non-controlled enemy -> 0x6269 (wide delayed spatial twin cut + 0x63E5 re-sheathe).
    bool sawagiriDashEnabled = true;
    bool sawagiriAllowHighStance = true;
    bool sawagiriAllowMidStance = true;
    bool sawagiriAllowLowStance = true;
    bool sawagiriAutoUnlock = true;
    uint16_t sawagiriDashSpeedPct = 120;   // 80..300 (forward displacement speed for f=0..34)
    uint16_t sawagiriHitRadiusCm = 95;     // 50..200 (forward displacement hit/control capsule radius)
    uint16_t sawagiriFinishRadiusCm = 650; // 250..1200 (non-controlled delayed twin-cut radius in cm)
    uint16_t sawagiriDashHpMv = 24;        // 0..150 (initial dash slash HP MV on non-controlled hit)
    uint16_t sawagiriDashKiMv = 14;        // 0..100 (initial dash slash Ki MV on non-controlled hit)
    uint16_t sawagiriFinish1HpMv = 39;     // 1..200 (delayed twin cut #1 HP MV)
    uint16_t sawagiriFinish1KiMv = 24;     // 0..150 (delayed twin cut #1 Ki MV)
    uint16_t sawagiriFinish2HpMv = 42;     // 1..200 (delayed twin cut #2 HP MV)
    uint16_t sawagiriFinish2KiMv = 30;     // 0..150 (delayed twin cut #2 Ki MV)
};

namespace detail {

inline std::string TrimIniToken(const std::string& token) {
    constexpr char whitespace[] = " \t\r\n\f\v";
    const auto first = token.find_first_not_of(whitespace);
    if (first == std::string::npos) return {};
    return token.substr(first, token.find_last_not_of(whitespace) - first + 1);
}

} // namespace detail

inline ModConfig ParseIniConfig(const std::string& text) {
    ModConfig cfg;
    unsigned long buffer = cfg.bufferStartFrame;
    unsigned long cancel = cfg.cancelStartFrame;
    std::string section;
    size_t pos = text.compare(0, 3, "\xEF\xBB\xBF") == 0 ? 3 : 0;

    while (pos < text.size()) {
        const auto eol = text.find_first_of("\r\n", pos);
        std::string line = text.substr(pos, eol - pos);
        pos = eol == std::string::npos ? text.size() : eol + 1;

        const auto comment = line.find_first_of(";#");
        if (comment != std::string::npos) line.erase(comment);
        line = detail::TrimIniToken(line);
        if (line.empty()) continue;
        std::transform(line.begin(), line.end(), line.begin(), [](unsigned char c) {
            return static_cast<char>(std::tolower(c));
        });

        if (line.front() == '[') {
            section = line.back() == ']'
                ? detail::TrimIniToken(line.substr(1, line.size() - 2))
                : std::string{};
            continue;
        }

        const auto eq = line.find('=');
        if (eq == std::string::npos) continue;
        const auto key = detail::TrimIniToken(line.substr(0, eq));
        const auto value = detail::TrimIniToken(line.substr(eq + 1));
        if (value.empty()) continue;

        char* end = nullptr;
        const unsigned long number = std::strtoul(value.c_str(), &end, 0);
        const bool numeric = end == value.c_str() + value.size();
        const bool negative = value.front() == '-';
        const auto setBool = [&](bool& field) {
            if (numeric) field = number != 0;
            else if (value == "true" || value == "yes" || value == "on") field = true;
            else if (value == "false" || value == "no" || value == "off") field = false;
        };
        const auto setAction = [&](uint16_t& field) {
            if (numeric && !negative && number <= UINT16_MAX)
                field = static_cast<uint16_t>(number);
        };

        if (section == "shihogiri") {
            if (key == "enabled" || key == "shihogirienabled") setBool(cfg.shihogiriEnabled);
            else if (key == "commandslot" || key == "shihogiricommandslot") {
                if (numeric && !negative && (number == 0x28u || number == 0x03u))
                    cfg.shihogiriCommandSlot = static_cast<uint32_t>(number);
            }
            else if (key == "allowhighstance") setBool(cfg.allowHighStance);
            else if (key == "allowmidstance") setBool(cfg.allowMidStance);
            else if (key == "allowlowstance") setBool(cfg.allowLowStance);
            else if (key == "targetaction" || key == "targetactionid" || key == "shihogiritargetaction")
                setAction(cfg.shihogiriTargetAction);
            else if (key == "fixtakumidamage") setBool(cfg.fixTakumiDamage);
        } else if (section == "giantthrust") {
            if (key == "enabled" || key == "giantthrustenabled") setBool(cfg.giantThrustEnabled);
            else if (key == "enableontsubame2") setBool(cfg.enableOnTsubame2);
            else if (key == "enableontsubame1") setBool(cfg.enableOnTsubame1);
            else if (key == "action" || key == "giantthrustaction" || key == "targetaction" || key == "targetactionid")
                setAction(cfg.giantThrustAction);
            else if ((key == "startframe" || key == "entrystartframe") && numeric) {
                const unsigned long sf = negative ? 0ul : std::clamp(number, 0ul, 120ul);
                cfg.giantThrustStartFrame = static_cast<uint16_t>(sf);
            }
            else if (key == "bufferstartframe" && numeric) buffer = negative ? 0ul : number;
            else if (key == "cancelstartframe" && numeric) cancel = negative ? 0ul : number;
            else if (key == "requireyashaunlocked") setBool(cfg.requireYashaUnlocked);
        } else if (section == "tenpufast") {
            if (key == "enabled" || key == "tenpufastenabled") setBool(cfg.tenpuFastEnabled);
            else if (key == "finalwaveradiusmeters") {
                char* fEnd = nullptr;
                const float fVal = std::strtof(value.c_str(), &fEnd);
                if (fEnd == value.c_str() + value.size() && std::isfinite(fVal))
                    cfg.tenpuFinalWaveRadiusMeters = std::clamp(fVal, 3.0f, 24.0f);
            }
            else if (key == "startupspeedpct" && numeric) {
                const unsigned long sp = negative ? 60ul : std::clamp(number, 60ul, 600ul);
                cfg.tenpuStartupSpeedPct = static_cast<uint16_t>(sp);
            }
            else if (key == "entrystartframe" && numeric) {
                const unsigned long ef = negative ? 0ul : std::clamp(number, 0ul, 45ul);
                cfg.tenpuEntryStartFrame = static_cast<uint16_t>(ef);
            }
            else if (key == "instantkipulsecast") setBool(cfg.tenpuInstantKiPulseCast);
            else if (key == "syncvisualvfxscale") setBool(cfg.tenpuSyncVisualVfxScale);
        } else if (section == "dragonflash") {
            if (key == "enabled" || key == "dragonflashenabled") setBool(cfg.dragonFlashEnabled);
            else if (key == "allowhighstance") setBool(cfg.dragonFlashAllowHighStance);
            else if (key == "allowmidstance") setBool(cfg.dragonFlashAllowMidStance);
            else if (key == "allowlowstance") setBool(cfg.dragonFlashAllowLowStance);
            else if (key == "autounlock") setBool(cfg.dragonFlashAutoUnlock);
            else if (key == "dashstartframe" && numeric) {
                const unsigned long v = negative ? 0ul : std::clamp(number, 0ul, 38ul);
                cfg.dragonFlashDashStartFrame = static_cast<uint16_t>(v);
            }
            else if (key == "dashspeedpct" && numeric) {
                const unsigned long v = negative ? 80ul : std::clamp(number, 80ul, 400ul);
                cfg.dragonFlashDashSpeedPct = static_cast<uint16_t>(v);
            }
            else if (key == "dashhitradiuscm" && numeric) {
                const unsigned long v = negative ? 25ul : std::clamp(number, 25ul, 150ul);
                cfg.dragonFlashDashHitRadiusCm = static_cast<uint16_t>(v);
            }
            else if (key == "slashstartframe" && numeric) {
                const unsigned long v = negative ? 0ul : std::clamp(number, 0ul, 100ul);
                cfg.dragonFlashSlashStartFrame = static_cast<uint16_t>(v);
            }
            else if (key == "teleportonhit") setBool(cfg.dragonFlashTeleportOnHit);
            else if (key == "behinddistancemeters") {
                char* fEnd = nullptr;
                const float fVal = std::strtof(value.c_str(), &fEnd);
                if (fEnd == value.c_str() + value.size() && std::isfinite(fVal))
                    cfg.dragonFlashBehindDistMeters = std::clamp(fVal, 0.8f, 3.5f);
            }
            else if (key == "slashradiusmeters") {
                char* fEnd = nullptr;
                const float fVal = std::strtof(value.c_str(), &fEnd);
                if (fEnd == value.c_str() + value.size() && std::isfinite(fVal))
                    cfg.dragonFlashSlashRadiusMeters = std::clamp(fVal, 2.0f, 12.0f);
            }
            else if (key == "syncvfxscale" || key == "syncvisualvfxscale")
                setBool(cfg.dragonFlashSyncVfxScale);
            else if (key == "extraslashvfxperwave" && numeric) {
                const unsigned long v = negative ? 0ul : std::clamp(number, 0ul, 8ul);
                cfg.dragonFlashExtraVfxPerWave = static_cast<uint16_t>(v);
            }
        } else if (section == "ashinaichimonji") {
            if (key == "enabled" || key == "ashinaichimonjienabled") setBool(cfg.ashinaIchimonjiEnabled);
            else if (key == "allowhighstance") setBool(cfg.ashinaAllowHighStance);
            else if (key == "allowmidstance") setBool(cfg.ashinaAllowMidStance);
            else if (key == "allowlowstance") setBool(cfg.ashinaAllowLowStance);
            else if (key == "autounlock") setBool(cfg.ashinaAutoUnlock);
            else if (key == "hit1hpmv" && numeric) {
                const unsigned long v = negative ? 1ul : std::clamp(number, 1ul, 500ul);
                cfg.ashinaHit1HpMv = static_cast<uint16_t>(v);
            }
            else if (key == "hit1kimv" && numeric) {
                const unsigned long v = negative ? 0ul : std::clamp(number, 0ul, 500ul);
                cfg.ashinaHit1KiMv = static_cast<uint16_t>(v);
            }
            else if (key == "hit2hpmv" && numeric) {
                const unsigned long v = negative ? 1ul : std::clamp(number, 1ul, 500ul);
                cfg.ashinaHit2HpMv = static_cast<uint16_t>(v);
            }
            else if (key == "hit2kimv" && numeric) {
                const unsigned long v = negative ? 0ul : std::clamp(number, 0ul, 500ul);
                cfg.ashinaHit2KiMv = static_cast<uint16_t>(v);
            }
        } else if (section == "godairinten") {
            if (key == "enabled" || key == "godairintenenabled") setBool(cfg.godaiRintenEnabled);
            else if (key == "commandslot" || key == "godairintencommandslot") {
                if (numeric && !negative && (number == 0x28u || number == 0x31u || number == 0x03u))
                    cfg.godaiRintenCommandSlot = static_cast<uint32_t>(number);
            }
            else if (key == "allowhighstance") setBool(cfg.godaiAllowHighStance);
            else if (key == "allowmidstance") setBool(cfg.godaiAllowMidStance);
            else if (key == "allowlowstance") setBool(cfg.godaiAllowLowStance);
            else if (key == "autounlock") setBool(cfg.godaiAutoUnlock);
            else if (key == "entrystartframe" && numeric) {
                const unsigned long ef = negative ? 0ul : std::clamp(number, 0ul, 34ul);
                cfg.godaiEntryStartFrame = static_cast<uint16_t>(ef);
            }
            else if (key == "startupspeedpct" && numeric) {
                const unsigned long sp = negative ? 100ul : std::clamp(number, 100ul, 400ul);
                cfg.godaiStartupSpeedPct = static_cast<uint16_t>(sp);
            }
        } else if (section == "purplethunder") {
            if (key == "enabled" || key == "purplethunderenabled") setBool(cfg.purpleThunderEnabled);
            else if (key == "allowhighstance") setBool(cfg.purpleThunderAllowHighStance);
            else if (key == "allowmidstance") setBool(cfg.purpleThunderAllowMidStance);
            else if (key == "allowlowstance") setBool(cfg.purpleThunderAllowLowStance);
            else if (key == "autounlock") setBool(cfg.purpleThunderAutoUnlock);
            else if (key == "spinstartframe" && numeric) {
                const unsigned long sf = negative ? 0ul : std::clamp(number, 0ul, 55ul);
                cfg.purpleThunderSpinStartFrame = static_cast<uint16_t>(sf);
            }
            else if (key == "spinspeedpct" && numeric) {
                const unsigned long sp = negative ? 100ul : std::clamp(number, 100ul, 500ul);
                cfg.purpleThunderSpinSpeedPct = static_cast<uint16_t>(sp);
            }
            else if (key == "lightningwindupspeedpct" && numeric) {
                const unsigned long sp = negative ? 100ul : std::clamp(number, 100ul, 500ul);
                cfg.purpleThunderLightningWindupSpeedPct = static_cast<uint16_t>(sp);
            }
            else if (key == "lightningradiusmeters") {
                char* fEnd = nullptr;
                const float fVal = std::strtof(value.c_str(), &fEnd);
                if (fEnd == value.c_str() + value.size() && std::isfinite(fVal))
                    cfg.purpleThunderLightningRadiusMeters = std::clamp(fVal, 3.0f, 12.0f);
            }
            else if (key == "bolthpmv" && numeric) {
                const unsigned long v = negative ? 10ul : std::clamp(number, 10ul, 150ul);
                cfg.purpleThunderBoltHpMv = static_cast<uint16_t>(v);
            }
            else if (key == "boltkimv" && numeric) {
                const unsigned long v = negative ? 0ul : std::clamp(number, 0ul, 100ul);
                cfg.purpleThunderBoltKiMv = static_cast<uint16_t>(v);
            }
        } else if (section == "sawagiridash") {
            if (key == "enabled" || key == "sawagiridashenabled") setBool(cfg.sawagiriDashEnabled);
            else if (key == "allowhighstance") setBool(cfg.sawagiriAllowHighStance);
            else if (key == "allowmidstance") setBool(cfg.sawagiriAllowMidStance);
            else if (key == "allowlowstance") setBool(cfg.sawagiriAllowLowStance);
            else if (key == "autounlock") setBool(cfg.sawagiriAutoUnlock);
            else if (key == "dashspeedpct" && numeric) {
                const unsigned long v = negative ? 80ul : std::clamp(number, 80ul, 300ul);
                cfg.sawagiriDashSpeedPct = static_cast<uint16_t>(v);
            }
            else if (key == "hitradiuscm" && numeric) {
                const unsigned long v = negative ? 50ul : std::clamp(number, 50ul, 200ul);
                cfg.sawagiriHitRadiusCm = static_cast<uint16_t>(v);
            }
            else if (key == "finishradiuscm" && numeric) {
                const unsigned long v = negative ? 250ul : std::clamp(number, 250ul, 1200ul);
                cfg.sawagiriFinishRadiusCm = static_cast<uint16_t>(v);
            }
            else if (key == "dashhpmv" && numeric) {
                const unsigned long v = negative ? 0ul : std::clamp(number, 0ul, 150ul);
                cfg.sawagiriDashHpMv = static_cast<uint16_t>(v);
            }
            else if (key == "dashkimv" && numeric) {
                const unsigned long v = negative ? 0ul : std::clamp(number, 0ul, 100ul);
                cfg.sawagiriDashKiMv = static_cast<uint16_t>(v);
            }
            else if (key == "finish1hpmv" && numeric) {
                const unsigned long v = negative ? 1ul : std::clamp(number, 1ul, 200ul);
                cfg.sawagiriFinish1HpMv = static_cast<uint16_t>(v);
            }
            else if (key == "finish1kimv" && numeric) {
                const unsigned long v = negative ? 0ul : std::clamp(number, 0ul, 150ul);
                cfg.sawagiriFinish1KiMv = static_cast<uint16_t>(v);
            }
            else if (key == "finish2hpmv" && numeric) {
                const unsigned long v = negative ? 1ul : std::clamp(number, 1ul, 200ul);
                cfg.sawagiriFinish2HpMv = static_cast<uint16_t>(v);
            }
            else if (key == "finish2kimv" && numeric) {
                const unsigned long v = negative ? 0ul : std::clamp(number, 0ul, 150ul);
                cfg.sawagiriFinish2KiMv = static_cast<uint16_t>(v);
            }
        }
    }

    // Resolve the dependent bounds before narrowing, regardless of key order.
    buffer = std::clamp(buffer, 1ul, 120ul);
    cfg.bufferStartFrame = static_cast<uint16_t>(buffer);
    cfg.cancelStartFrame = static_cast<uint16_t>(std::clamp(cancel, buffer + 1ul, 180ul));
    return cfg;
}

struct AobPattern {
    std::vector<uint8_t> bytes;
    std::vector<uint8_t> mask; // 1 = exact byte, 0 = wildcard
};

inline bool ParseAobPattern(const char* patternStr, AobPattern& out) {
    out = {};
    if (!patternStr) return false;

    const auto hexDigit = [](char c) -> int {
        if (c >= '0' && c <= '9') return c - '0';
        if (c >= 'a' && c <= 'f') return c - 'a' + 10;
        if (c >= 'A' && c <= 'F') return c - 'A' + 10;
        return -1;
    };
    const auto isSpace = [](unsigned char c) { return std::isspace(c) != 0; };

    AobPattern parsed;
    const char* p = patternStr;
    while (*p) {
        while (isSpace(*p)) ++p;
        if (!*p) break;
        if (*p == '?') {
            ++p;
            if (*p == '?') ++p;
            parsed.bytes.push_back(0);
            parsed.mask.push_back(0);
        } else {
            const int hi = hexDigit(p[0]);
            const int lo = hexDigit(p[1]);
            if (hi < 0 || lo < 0) return false;
            parsed.bytes.push_back(static_cast<uint8_t>((hi << 4) | lo));
            parsed.mask.push_back(1);
            p += 2;
        }
        if (*p && !isSpace(*p)) return false;
    }
    if (parsed.bytes.empty()) return false;
    out.bytes.swap(parsed.bytes);
    out.mask.swap(parsed.mask);
    return true;
}

namespace detail {

template <typename OnMatch>
inline void VisitAobMatches(const uint8_t* base, size_t size, const AobPattern& pat,
                            OnMatch onMatch) {
    const size_t length = pat.bytes.size();
    if (!base || !length || length > size || pat.mask.size() != length) return;

    // Skip to the first exact byte, including for patterns with leading wildcards.
    size_t anchor = 0;
    while (anchor < length && !pat.mask[anchor]) ++anchor;
    const size_t last = size - length;
    for (size_t i = 0; i <= last; ++i) {
        if (anchor == length) {
            onMatch(base + i);
            continue;
        }
        const auto* hit = static_cast<const uint8_t*>(
            std::memchr(base + i + anchor, pat.bytes[anchor], last - i + 1));
        if (!hit) break;
        i = static_cast<size_t>(hit - (base + anchor));

        size_t j = anchor + 1;
        while (j < length && (!pat.mask[j] || base[i + j] == pat.bytes[j])) ++j;
        if (j == length) onMatch(base + i);
    }
}

} // namespace detail

inline std::vector<const uint8_t*> FindAllAob(const uint8_t* base, size_t size,
                                              const AobPattern& pat) {
    std::vector<const uint8_t*> matches;
    detail::VisitAobMatches(base, size, pat, [&](const uint8_t* p) { matches.push_back(p); });
    return matches;
}

inline const uint8_t* FindUniqueAob(const uint8_t* base, size_t size, const char* patternStr,
                                    size_t* outMatchCount = nullptr) {
    AobPattern pat;
    size_t count = 0;
    const uint8_t* match = nullptr;
    if (ParseAobPattern(patternStr, pat)) {
        detail::VisitAobMatches(base, size, pat, [&](const uint8_t* p) {
            match = p;
            ++count;
        });
    }
    if (outMatchCount) *outMatchCount = count;
    return count == 1 ? match : nullptr;
}

inline uintptr_t DecodeRipRel32(const uint8_t* instrEnd, int32_t disp) {
    return reinterpret_cast<uintptr_t>(instrEnd) + static_cast<intptr_t>(disp);
}

// x64 only. The copied prologue bytes (14..24) must contain whole instructions
// safe to copy verbatim. Keep other threads out of the target and trampoline during changes.
class TrampolineHook14 {
public:
    static constexpr size_t kMinPrologueLen = 14;
    static constexpr size_t kMaxPrologueLen = 24;

    TrampolineHook14() = default;
    TrampolineHook14(const TrampolineHook14&) = delete;
    TrampolineHook14& operator=(const TrampolineHook14&) = delete;
    ~TrampolineHook14() { Uninstall(); }

    bool Install(void* targetFn, void* detourFn, const uint8_t expectedPrologue[14],
                 void** outOriginal) {
        return InstallEx(targetFn, detourFn, expectedPrologue, kMinPrologueLen, outOriginal);
    }

    bool InstallEx(void* targetFn, void* detourFn, const uint8_t* expectedPrologue,
                   size_t prologueLen, void** outOriginal) {
        if (!targetFn || !detourFn || !outOriginal || installed_ ||
            prologueLen < kMinPrologueLen || prologueLen > kMaxPrologueLen) return false;
        if (expectedPrologue && std::memcmp(targetFn, expectedPrologue, prologueLen) != 0)
            return false;

        auto* target = static_cast<uint8_t*>(targetFn);
        auto* trampoline = static_cast<uint8_t*>(::VirtualAlloc(
            nullptr, 4096, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE));
        if (!trampoline) return false;

        std::memcpy(original_, target, prologueLen);
        std::memcpy(trampoline, original_, prologueLen);
        WriteJump(trampoline + prologueLen, target + prologueLen);

        DWORD oldProt = 0;
        if (!::FlushInstructionCache(::GetCurrentProcess(), trampoline, prologueLen + 14) ||
            !::VirtualProtect(target, prologueLen, PAGE_EXECUTE_READWRITE, &oldProt)) {
            ::VirtualFree(trampoline, 0, MEM_RELEASE);
            return false;
        }

        WriteJump(target, detourFn);
        if (prologueLen > 14)
            std::memset(target + 14, 0x90, prologueLen - 14);
        DWORD unused = 0;
        if (!::VirtualProtect(target, prologueLen, oldProt, &unused)) {
            // The page is still writable. Roll back before releasing the trampoline.
            std::memcpy(target, original_, prologueLen);
            ::VirtualProtect(target, prologueLen, oldProt, &unused);
            ::FlushInstructionCache(::GetCurrentProcess(), target, prologueLen);
            ::VirtualFree(trampoline, 0, MEM_RELEASE);
            return false;
        }
        ::FlushInstructionCache(::GetCurrentProcess(), target, prologueLen);

        target_ = target;
        trampoline_ = trampoline;
        prologueLen_ = prologueLen;
        *outOriginal = trampoline_;
        installed_ = true;
        return true;
    }

    void Uninstall() {
        if (!installed_) return;
        DWORD oldProt = 0;
        if (!::VirtualProtect(target_, prologueLen_, PAGE_EXECUTE_READWRITE, &oldProt)) return;

        std::memcpy(target_, original_, prologueLen_);
        DWORD unused = 0;
        ::VirtualProtect(target_, prologueLen_, oldProt, &unused);
        ::FlushInstructionCache(::GetCurrentProcess(), target_, prologueLen_);
        ::VirtualFree(trampoline_, 0, MEM_RELEASE);
        target_ = nullptr;
        trampoline_ = nullptr;
        prologueLen_ = 0;
        installed_ = false;
    }

    // Call during DLL_PROCESS_DETACH when lpvReserved != nullptr (process termination):
    // avoids VirtualProtect/VirtualFree under Loader Lock while OS reclaims the address space.
    void AbandonOnProcessExit() noexcept {
        target_ = nullptr;
        trampoline_ = nullptr;
        prologueLen_ = 0;
        installed_ = false;
    }

private:
    static void WriteJump(uint8_t* dest, const void* address) {
        constexpr uint8_t opcode[] = {0xFF, 0x25, 0x00, 0x00, 0x00, 0x00};
        const uint64_t absolute = reinterpret_cast<uint64_t>(address);
        std::memcpy(dest, opcode, sizeof(opcode));
        std::memcpy(dest + sizeof(opcode), &absolute, sizeof(absolute));
    }

    uint8_t* target_ = nullptr;
    uint8_t* trampoline_ = nullptr;
    uint8_t original_[kMaxPrologueLen]{};
    size_t prologueLen_ = 0;
    bool installed_ = false;
};

inline constexpr size_t kExtendedParamCapacity = 5120;
inline constexpr uint32_t kC4RowStride = 0xC4;
inline constexpr uint32_t kF0RowStride = 0xF0;
inline constexpr uint32_t kD20Size = 0x150;
inline constexpr uint32_t kSkillTextEntrySize = 0x94;
inline constexpr uint32_t kTransRowSize = 0x80;
inline constexpr uint32_t kAttackRowSize = 0xC0;
inline constexpr uint16_t kSkillKeyShihogiri = 0x4743;
inline constexpr uint16_t kSkillKeyEngetsuken = 0x578B;
inline constexpr uint16_t kSkillKeyEngetsukenFollowup = 0x40BA;
inline constexpr uint16_t kSkillKeyYasha = 0x711C;
inline constexpr uint16_t kSkillKeyYashaRen = 0x058E;
inline constexpr uint16_t kSkillKeyTenpu = 0x43A7;
inline constexpr uint16_t kSkillKeyZanteiBase = 0x7883;
inline constexpr uint16_t kSkillKeyZanteiHeavy = 0xCCF6;
inline constexpr uint16_t kSkillKeyDragonFlash = 0xD701;
inline constexpr uint16_t kSkillKeyGodaiDualSw = 0x58C3;
inline constexpr uint16_t kSkillKeyGodaiRinten = 0xD702;
inline constexpr uint16_t kSkillKeyAshinaIchimonji = 0xD703;
inline constexpr uint16_t kSkillKeySoumaki = 0xAC06;
inline constexpr uint16_t kSkillKeyPurpleThunder = 0xD704;
inline constexpr uint16_t kSkillKeySawagiri = 0xF2F5;
inline constexpr uint16_t kSkillKeySawagiriDash = 0xD705;
inline constexpr uint16_t kSkillKeyShadowMoon = 0x6CB8;
inline constexpr uint16_t kSkillKeyKurama = 0xE5AD;
inline constexpr uint16_t kSkillKeyRyuei = 0x17FA;
inline constexpr uint16_t kSkillKeyGyakufu = 0xF84A;
inline constexpr uint16_t kSkillKeyKenki = 0x60C7;
inline constexpr uint32_t kCustomTextIdDragonFlashName = 0x7FFF0001u;
inline constexpr uint32_t kCustomTextIdDragonFlashDesc = 0x7FFF0002u;
inline constexpr uint32_t kCustomTextIdGodaiName = 0x7FFF0003u;
inline constexpr uint32_t kCustomTextIdGodaiDesc = 0x7FFF0004u;
inline constexpr uint32_t kCustomTextIdAshinaName = 0x7FFF0005u;
inline constexpr uint32_t kCustomTextIdAshinaDesc = 0x7FFF0006u;
inline constexpr uint32_t kCustomTextIdPurpleThunderName = 0x7FFF0007u;
inline constexpr uint32_t kCustomTextIdPurpleThunderDesc = 0x7FFF0008u;
inline constexpr uint32_t kCustomTextIdSawagiriName = 0x7FFF0009u;
inline constexpr uint32_t kCustomTextIdSawagiriDesc = 0x7FFF000Au;
inline constexpr uint32_t kActionKatanaMin = 0x61A8;
inline constexpr uint32_t kActionLBXRouter = 0x05CF;
inline constexpr uint32_t kActionLBYRouter = 0x06B0;
inline constexpr uint32_t kActionSawagiriSlashSrc = 0x16BC;
inline constexpr uint32_t kActionSawagiriVictim = 0x16BD;
inline constexpr uint32_t kActionHoldXRouter = 0x638C;
inline constexpr uint32_t kActionQuickLBXRouter = 0x638F;
inline constexpr uint32_t kActionSheatheRouter = 0x638B;
inline constexpr uint32_t kActionSawagiriDash = 0x6268;
inline constexpr uint32_t kActionSawagiriSheathe = 0x6269;
inline constexpr uint32_t kActionDragonFlashSlashes = 0x6316;
inline constexpr uint32_t kActionYashaInstant = 0x632E;
inline constexpr uint32_t kActionShadowMoon = 0x6335;
inline constexpr uint32_t kActionShihogiri = 0x6339;
inline constexpr uint32_t kActionGodaiRinten = 0x6359;
inline constexpr uint32_t kActionPurpleThunderSpin = 0x635C;
inline constexpr uint32_t kActionDragonFlashDash = 0x6392;
inline constexpr uint32_t kActionSoumakiSlashes = 0x63DA;
inline constexpr uint32_t kActionZanteiHeavyStart = 0x63DB;
inline constexpr uint32_t kActionZanteiHeavySlashes = 0x63DC;
inline constexpr uint32_t kActionSawagiriReSheathe = 0x63E5;
inline constexpr uint32_t kActionSawagiriProbeSrc = 0x63E6;
inline constexpr uint32_t kActionDualSwGodai = 0x63F6;
inline constexpr uint32_t kActionYashaRen = 0x6404;
inline constexpr uint32_t kActionTenpu = 0x6402;
inline constexpr uint32_t kActionAshinaIchimonji = 0x6407;
inline constexpr uint32_t kActionTsubame1 = 0x630D;
inline constexpr uint32_t kActionTsubame2 = 0x630F;
inline constexpr uint64_t kResKeyKatana = 0x000600000184ull;
inline constexpr uint64_t kResKeyDualSwords = 0x00060000019Full;
inline constexpr uint64_t kResKeyKunimatsu = (uint64_t{3} << 32) | 0x000F1A7Full;
static_assert((kResKeyKatana >> 32) == 6ull);
static_assert((kResKeyDualSwords >> 32) == 6ull);
static_assert((kResKeyKunimatsu >> 32) == 3ull &&
              (kResKeyKunimatsu & 0xFFFFFFFFull) == 0x000F1A7Full);
inline constexpr uint32_t kActionKuniPurpleThunder = 0x4E81u;
inline constexpr uint32_t kKuniPurpleThunderSrcClipId = 0x0438u;
inline constexpr uint32_t kAnimKuniPurpleThunder = 0x0001D704u;
inline constexpr size_t kPurpleThunderKuniAtkCount = 5;
inline constexpr size_t kGodaiMaxAttackRows = 32;
inline constexpr uint32_t kTransCondOnHit = 0x00160026u;
inline constexpr uint32_t kTransCondSawagiriControl = 0xFFFF0013u; // hit + AcceptGrapple([+0xAE0]!=0) + victim grounded
inline constexpr uint32_t kTransCondSawagiriHit = 0xFFFF0011u;     // any attack hit landed ([+0xA8] & 0x800000)
inline constexpr size_t kFastSheatheCount = 10;
inline constexpr uint32_t kFastSheatheActions[kFastSheatheCount] = {
    0x044E, 0x044F, 0x0450,
    0x62D8, 0x62D9, 0x62DA, 0x62DB, 0x62DC, 0x62DD,
    0x63BA
};
inline constexpr size_t kEffectAttachParamsSize = 0x60;
inline constexpr uint32_t kVfxIdKatanaWindSlash = 0x02E4Au;
inline constexpr uint32_t kVfxIdKatanaSwordQi = 0x02B2Au;
inline constexpr uint32_t kVfxIdDragonFlashSheathe = 0x18758u;
inline constexpr size_t kDragonFlashMaxExtraSlashesPerWave = 14;
inline constexpr float kTenpuVanillaWaveRadiusMeters = 6.0f;
inline constexpr float kDragonFlashVanillaSlashRadiusMeters = 2.0f;

struct C4Backup {
    uint8_t* row = nullptr;
    uint32_t flags = 0;
    uint32_t slot1 = 0;
    uint32_t slot2 = 0;
    uint16_t prereq = 0;
    uint8_t high = 0;
    uint8_t mid = 0;
    uint8_t low = 0;
    bool valid = false;
};

struct HashTableSlotBackup {
    uint8_t* slot = nullptr;
    uint64_t origEntry = 0;
};

struct ParamTableRestoreBackup {
    uint8_t* c4Mgr = nullptr;
    uint64_t origC4Header = 0;
    uint64_t patchedC4Header = 0;
    uint8_t* stMgr = nullptr;
    uint64_t origStHeader = 0;
    uint64_t patchedStHeader = 0;
    uint64_t origStVecBegin = 0;
    uint64_t origStVecEnd = 0;
    uint64_t origStVecCap = 0;
    uint64_t patchedStVecBegin = 0;
    HashTableSlotBackup hashBackups[32]{};
    size_t hashBackupCount = 0;
    bool valid = false;
};

namespace detail {

// Table fields need not be aligned for native integer loads or stores.
template <typename T>
inline T ReadField(const uint8_t* src) {
    T value;
    std::memcpy(&value, src, sizeof(value));
    return value;
}

inline void WriteU16(uint8_t* dest, uint16_t value) {
    std::memcpy(dest, &value, sizeof(value));
}

inline void WriteU32(uint8_t* dest, uint32_t value) {
    std::memcpy(dest, &value, sizeof(value));
}

inline void WriteF32(uint8_t* dest, float value) {
    std::memcpy(dest, &value, sizeof(value));
}

template <size_t N>
inline uint16_t InsertRowPtrs(const uint64_t* origPtrs, uint16_t origCnt, size_t index,
                              const uint64_t (&added)[N], uint64_t* outPtrs, size_t outCap) {
    const size_t total = static_cast<size_t>(origCnt) + N;
    if (!outPtrs || (origCnt && !origPtrs) || index > origCnt ||
        total > outCap || total > UINT16_MAX) return 0;

    // Move the tail first so the source and destination may be the same array.
    if (index < origCnt)
        std::memmove(outPtrs + index + N, origPtrs + index, (origCnt - index) * sizeof(uint64_t));
    if (index && outPtrs != origPtrs)
        std::memmove(outPtrs, origPtrs, index * sizeof(uint64_t));
    std::memcpy(outPtrs + index, added, sizeof(added));
    return static_cast<uint16_t>(total);
}

} // namespace detail

// +0x90 points to an independently allocated D20 pointer array. Only the
// count and capacity describe the F0 extent. Probe the rows under SEH.
inline bool ValidateMovesetF0Table(const uint8_t* moveset, uint16_t minCount, uint16_t maxCount,
                                   uint8_t** outF0Start, uint16_t* outF0Count) {
    if (!moveset) return false;
    auto* f0Start = detail::ReadField<uint8_t*>(moveset + 0x88);
    const uint64_t d20Ptrs = detail::ReadField<uint64_t>(moveset + 0x90);
    const uint16_t f0Count = detail::ReadField<uint16_t>(moveset + 0x98);
    const uint16_t f0Cap = detail::ReadField<uint16_t>(moveset + 0x9A);

    // Preserve the observed fields for primary-slot diagnostics even on rejection.
    if (outF0Start) *outF0Start = f0Start;
    if (outF0Count) *outF0Count = f0Count;
    return f0Start && d20Ptrs && f0Count >= minCount && f0Count <= maxCount &&
           f0Cap >= f0Count && f0Cap <= maxCount;
}

inline bool PatchC4ShihogiriRow(uint8_t* c4Header, const ModConfig& cfg, C4Backup& outBackup) {
    if (!c4Header) return false;
    const uint32_t count = detail::ReadField<uint32_t>(c4Header + 4);
    if (count < 1 || count > kExtendedParamCapacity) return false;

    for (uint32_t i = 0; i < count; ++i) {
        uint8_t* row = c4Header + 8 + i * kC4RowStride;
        if (detail::ReadField<uint16_t>(row + 0x18) != kSkillKeyShihogiri ||
            row[0xAC] != 0 || row[0xB9] != 0) continue;

        if (!outBackup.valid) {
            outBackup.row = row;
            outBackup.flags = detail::ReadField<uint32_t>(row + 0x1C);
            outBackup.prereq = detail::ReadField<uint16_t>(row + 0x20);
            outBackup.slot1 = detail::ReadField<uint32_t>(row + 0x2C);
            outBackup.slot2 = detail::ReadField<uint32_t>(row + 0x30);
            outBackup.high = row[0xBA];
            outBackup.mid = row[0xBB];
            outBackup.low = row[0xBC];
            outBackup.valid = true;
        }

        detail::WriteU32(row + 0x1C, 0x00100404u);
        detail::WriteU16(row + 0x20, 0);
        detail::WriteU32(row + 0x2C, cfg.shihogiriCommandSlot);
        detail::WriteU32(row + 0x30, cfg.shihogiriCommandSlot);
        row[0xBA] = cfg.allowHighStance ? 1 : 0;
        row[0xBB] = cfg.allowMidStance ? 1 : 0;
        row[0xBC] = cfg.allowLowStance ? 1 : 0;
        return true;
    }
    return false;
}

inline void BuildShihogiriLBXRow(const uint8_t* templateRow, const ModConfig& cfg,
                                 uint8_t outRow[0x80]) {
    if (!outRow) return;
    if (!templateRow) {
        std::memset(outRow, 0, kTransRowSize);
        detail::WriteU32(outRow + 0x5C, 0x1BB70000u);
    } else if (templateRow != outRow) {
        std::memcpy(outRow, templateRow, kTransRowSize);
    }

    // The template contributes only the word at +0x5C.
    const uint32_t words[] = {
        /* 00 */ 0xFFFF0000u | cfg.shihogiriTargetAction, 0xFFFFFFFFu, 0xFFFFFFFFu, 0x7FFF8000u,
        /* 10 */ 0xFFFFFFFFu, 0xFFFFFFFFu, 0x000000FFu, 0x00000000u,
        /* 20 */ 0xFFFFFFFFu, 0xFFFFFFFFu, 0x0000FFFFu, 0x00000000u,
        /* 30 */ 0xFFFFFFFFu, 0xFFFFFFFFu, 0xFFFF0000u, kSkillKeyShihogiri,
        /* 40 */ 0x0000FFFFu, 0x64640008u, 0x00000000u, 0x00000000u,
        /* 50 */ 0xFFFFFFFFu, 0x00000000u, 0x00800000u
    };
    static_assert(sizeof(words) == 0x5C);
    std::memcpy(outRow, words, sizeof(words));
    std::memset(outRow + 0x60, 0, kTransRowSize - 0x60);
}

inline uint16_t BuildLBXRouterPtrArray(const uint64_t* origPtrs, uint16_t origCnt,
                                       uint64_t newRowPtr, uint64_t* outPtrs, size_t outCap) {
    // The skill check must precede any unconditional fallback.
    const uint64_t added[] = {newRowPtr};
    return detail::InsertRowPtrs(origPtrs, origCnt, 0, added, outPtrs, outCap);
}

inline uint16_t ResolveGiantThrustStartFrame(const ModConfig& cfg) {
    if (cfg.giantThrustStartFrame != 0) return cfg.giantThrustStartFrame;
    if (cfg.giantThrustAction == kActionYashaRen) return 74;
    if (cfg.giantThrustAction == 0x632Eu || cfg.giantThrustAction == 0x632Fu) return 40;
    return 0;
}

inline void BuildGiantThrustRows(const ModConfig& cfg, uint8_t outBufRow[0x80],
                                uint8_t outActRow[0x80]) {
    if (!outBufRow || !outActRow) return;
    const bool isYashaRen = (cfg.giantThrustAction == kActionYashaRen);
    uint32_t skill = 0xFFFFFFFFu;
    if (cfg.requireYashaUnlocked)
        skill = isYashaRen ? kSkillKeyYashaRen : kSkillKeyYasha;

    const uint16_t startFrame = ResolveGiantThrustStartFrame(cfg);
    const uint32_t w40 = (static_cast<uint32_t>(startFrame) << 16) | 0xFFFFu;
    const uint32_t w44 = isYashaRen ? 0x64640306u : 0x64640006u;

    const auto build = [&](uint8_t* row, uint32_t frames, uint32_t mode, uint32_t rowId) {
        const uint32_t words[] = {
            /* 00 */ 0xFFFF0000u | cfg.giantThrustAction, 0xFFFFFFFFu, 0xFFFFFFFFu, frames,
            /* 10 */ 0xFFFF0001u, 0xFF01FFFFu, mode,        0x00000000u, // Heavy Attack press
            /* 20 */ 0xFFFFFFFFu, 0xFFFFFFFFu, 0x0000FFFFu, 0x00000000u,
            /* 30 */ 0xFFFFFFFFu, 0xFFFFFFFFu, 0xFFFF0000u, skill,
            /* 40 */ w40,         w44,         0x00800000u, 0x00000000u,
            /* 50 */ 0xFFFFFFFFu, 0x00000000u, 0x00800000u, rowId
        };
        static_assert(sizeof(words) == 0x60);
        std::memset(row, 0, kTransRowSize);
        std::memcpy(row, words, sizeof(words));
    };

    const uint32_t bufferFrames =
        (static_cast<uint32_t>(cfg.cancelStartFrame - 1) << 16) | cfg.bufferStartFrame;
    const uint32_t actionFrames = (0x7FFFu << 16) | cfg.cancelStartFrame;
    build(outBufRow, bufferFrames, 0x000002FFu, 0x17EC0000u);
    build(outActRow, actionFrames, 0x000000FFu, 0x17ED0000u);
}

inline uint16_t BuildTsubamePtrArray(const uint64_t* origPtrs, uint16_t origCnt,
                                     uint64_t bufRowPtr, uint64_t actRowPtr,
                                     uint64_t* outPtrs, size_t outCap) {
    const size_t insertIdx = origCnt >= 5 ? 5 : origCnt;
    const uint64_t added[] = {bufRowPtr, actRowPtr};
    return detail::InsertRowPtrs(origPtrs, origCnt, insertIdx, added, outPtrs, outCap);
}

inline bool PatchShihogiriTakumiKey(uint8_t* d20) {
    if (!d20) return false;
    const uint32_t cur = detail::ReadField<uint32_t>(d20 + 0xDC);
    if (cur != kSkillKeyEngetsuken && cur != kSkillKeyEngetsukenFollowup) return false;
    detail::WriteU32(d20 + 0xDC, kSkillKeyShihogiri);
    return true;
}

inline float ComputeTenpuWaveScale(const ModConfig& cfg) {
    return std::clamp(cfg.tenpuFinalWaveRadiusMeters / kTenpuVanillaWaveRadiusMeters, 0.5f, 4.0f);
}

inline uint16_t ComputeTenpuWaveU38(const ModConfig& cfg) {
    const long cm = std::lround(100.0f * ComputeTenpuWaveScale(cfg));
    return static_cast<uint16_t>(std::clamp(cm, 50L, 1000L));
}

inline bool PatchTenpuActionData(uint8_t* d20, uint8_t* atkRow4, const ModConfig& cfg) {
    bool changed = false;
    if (d20 && detail::ReadField<uint32_t>(d20 + 0xDC) == kSkillKeyTenpu) {
        const uint16_t waveStart = detail::ReadField<uint16_t>(d20 + 0xBA);
        const uint16_t waveEnd = detail::ReadField<uint16_t>(d20 + 0xBC);
        if (waveStart == 100 && waveEnd == 127) {
            const uint16_t s0 = std::clamp<uint16_t>(cfg.tenpuStartupSpeedPct, 60, 600);
            const uint16_t s2 = std::max<uint16_t>(
                150, static_cast<uint16_t>((static_cast<uint32_t>(s0) * 240u) / 260u));
            if (detail::ReadField<uint16_t>(d20 + 0xA0) != s0) {
                detail::WriteU16(d20 + 0xA0, s0);
                changed = true;
            }
            if (detail::ReadField<uint16_t>(d20 + 0xA6) != s0) {
                detail::WriteU16(d20 + 0xA6, s0);
                changed = true;
            }
            if (detail::ReadField<uint16_t>(d20 + 0xAC) != s2) {
                detail::WriteU16(d20 + 0xAC, s2);
                changed = true;
            }
        }
    }
    if (atkRow4 &&
        detail::ReadField<uint16_t>(atkRow4 + 0x08) == 110 &&
        atkRow4[0x37] == 0 &&
        atkRow4[0x3E] == 50 &&
        (detail::ReadField<uint32_t>(atkRow4 + 0x40) & 2u) != 0) {
        const uint16_t targetU38 = ComputeTenpuWaveU38(cfg);
        if (detail::ReadField<uint16_t>(atkRow4 + 0x38) != targetU38) {
            detail::WriteU16(atkRow4 + 0x38, targetU38);
            changed = true;
        }
    }
    return changed;
}

inline bool PatchSheatheRouterForTenpu(const uint64_t* rows, uint16_t cnt, const ModConfig& cfg) {
    if (!rows || !cnt) return false;
    bool changed = false;
    const uint32_t desiredW40 = (static_cast<uint32_t>(cfg.tenpuEntryStartFrame) << 16) | 0xFFFFu;
    for (uint16_t i = 0; i < cnt; ++i) {
        auto* row = reinterpret_cast<uint8_t*>(rows[i]);
        if (!row) continue;
        if ((detail::ReadField<uint32_t>(row + 0x00) & 0xFFFFu) != kActionTenpu ||
            detail::ReadField<uint32_t>(row + 0x3C) != kSkillKeyTenpu) continue;
        if (detail::ReadField<uint32_t>(row + 0x40) != desiredW40) {
            detail::WriteU32(row + 0x40, desiredW40);
            changed = true;
        }
    }
    return changed;
}

inline bool BuildTenpuFastSheatheRow(const uint8_t* templateSheatheRow, uint8_t outRow[0x80]) {
    if (!templateSheatheRow || !outRow) return false;
    if (templateSheatheRow != outRow)
        std::memcpy(outRow, templateSheatheRow, kTransRowSize);
    detail::WriteU32(outRow + 0x00, 0xFFFF0000u | kActionSheatheRouter);
    detail::WriteU32(outRow + 0x0C, (18u << 16) | 1u);
    detail::WriteU32(outRow + 0x3C, static_cast<uint32_t>(kSkillKeyTenpu));
    return true;
}

inline uint16_t BuildFastSheathePtrArray(const uint64_t* origPtrs, uint16_t origCnt,
                                         size_t insertIdx, uint64_t newRowPtr,
                                         uint64_t* outPtrs, size_t outCap) {
    const uint64_t added[] = {newRowPtr};
    return detail::InsertRowPtrs(origPtrs, origCnt, insertIdx, added, outPtrs, outCap);
}

inline void ScaleEffectMat4x4(const float src[16], float scale, float dst[16]) {
    if (!src || !dst) return;
    if (src != dst)
        std::memcpy(dst, src, 16 * sizeof(float));
    for (int row = 0; row < 3; ++row) {
        dst[row * 4 + 0] *= scale;
        dst[row * 4 + 1] *= scale;
        dst[row * 4 + 2] *= scale;
    }
}

inline void ScaleEffectAttachParams(const uint8_t src[kEffectAttachParamsSize], float scale,
                                    uint8_t dst[kEffectAttachParamsSize]) {
    if (!src || !dst) return;
    if (src != dst)
        std::memcpy(dst, src, kEffectAttachParamsSize);
    for (size_t off = 0x30; off <= 0x38; off += 4) {
        const float val = detail::ReadField<float>(dst + off) * scale;
        std::memcpy(dst + off, &val, sizeof(val));
    }
}

inline uint32_t HashC4SkillKey(uint16_t key) {
    const uint32_t k = static_cast<uint32_t>(key);
    const uint32_t a = (k * 9u) & 0x7FFFFFFFu;
    const uint32_t c = (a >> 11) ^ a;
    return ((c << 15) + c + (k >> 16)) & 0x7FFFFFFFu;
}

inline bool InsertHashTableEntry(uint8_t* hashTableObj, uint16_t key, uint32_t value,
                                 HashTableSlotBackup* outBackup = nullptr) {
    if (!hashTableObj) return false;
    const uint16_t emptyKey = detail::ReadField<uint16_t>(hashTableObj + 0x04);
    const uint64_t begin = detail::ReadField<uint64_t>(hashTableObj + 0x08);
    const uint64_t end = detail::ReadField<uint64_t>(hashTableObj + 0x10);
    if (!begin || end <= begin || ((end - begin) % 8u) != 0) return false;
    const size_t cap = static_cast<size_t>((end - begin) / 8u);
    if (cap < 1 || cap > 100000) return false;

    auto* buckets = reinterpret_cast<uint8_t*>(begin);
    size_t idx = static_cast<size_t>(HashC4SkillKey(key) % cap);
    for (size_t step = 0; step < cap; ++step) {
        uint8_t* slot = buckets + idx * 8u;
        const uint16_t slotKey = detail::ReadField<uint16_t>(slot + 0x00);
        if (slotKey == key || slotKey == emptyKey) {
            if (outBackup) {
                outBackup->slot = slot;
                outBackup->origEntry = detail::ReadField<uint64_t>(slot);
            }
            detail::WriteU16(slot + 0x00, key);
            detail::WriteU16(slot + 0x02, 0);
            detail::WriteU32(slot + 0x04, value);
            return true;
        }
        idx = (idx + 1u) % cap;
    }
    return false;
}

inline void RecordHashBackup(ParamTableRestoreBackup& backup, const HashTableSlotBackup& entry) {
    if (entry.slot && backup.hashBackupCount < 32u) {
        backup.hashBackups[backup.hashBackupCount++] = entry;
    }
}

inline void RestoreHashTableSlots(const HashTableSlotBackup* backups, size_t count) {
    if (!backups || !count) return;
    for (size_t i = count; i-- > 0; ) {
        if (backups[i].slot) {
            std::memcpy(backups[i].slot, &backups[i].origEntry, sizeof(backups[i].origEntry));
        }
    }
}

inline bool RestoreParamTableBackup(ParamTableRestoreBackup& backup) {
    if (!backup.valid) return false;
    RestoreHashTableSlots(backup.hashBackups, backup.hashBackupCount);
    if (backup.c4Mgr && backup.origC4Header &&
        detail::ReadField<uint64_t>(backup.c4Mgr + 0x00) == backup.patchedC4Header) {
        *reinterpret_cast<volatile uint64_t*>(backup.c4Mgr + 0x00) = backup.origC4Header;
    }
    if (backup.stMgr && backup.origStHeader &&
        detail::ReadField<uint64_t>(backup.stMgr + 0x00) == backup.patchedStHeader) {
        *reinterpret_cast<volatile uint64_t*>(backup.stMgr + 0x00) = backup.origStHeader;
    }
    if (backup.stMgr && backup.origStVecBegin &&
        detail::ReadField<uint64_t>(backup.stMgr + 0x28) == backup.patchedStVecBegin) {
        *reinterpret_cast<volatile uint64_t*>(backup.stMgr + 0x28) = backup.origStVecBegin;
        *reinterpret_cast<volatile uint64_t*>(backup.stMgr + 0x30) = backup.origStVecEnd;
        *reinterpret_cast<volatile uint64_t*>(backup.stMgr + 0x38) = backup.origStVecCap;
    }
    backup.valid = false;
    backup.hashBackupCount = 0;
    return true;
}

inline bool RestoreC4RowBackup(C4Backup& backup) {
    if (!backup.valid || !backup.row) return false;
    detail::WriteU32(backup.row + 0x1C, backup.flags);
    detail::WriteU16(backup.row + 0x20, backup.prereq);
    detail::WriteU32(backup.row + 0x2C, backup.slot1);
    detail::WriteU32(backup.row + 0x30, backup.slot2);
    backup.row[0xBA] = backup.high;
    backup.row[0xBB] = backup.mid;
    backup.row[0xBC] = backup.low;
    backup.valid = false;
    return true;
}

inline bool BuildExtendedC4WithDragonFlash(const uint8_t* origC4Header, const ModConfig& cfg,
                                           uint8_t* outBuf, size_t outBufSize,
                                           uint32_t* outNewRowIndex) {
    if (!origC4Header || !outBuf) return false;
    const uint32_t origCount = detail::ReadField<uint32_t>(origC4Header + 4);
    if (origCount < 1 || origCount > 5000) return false;

    const uint8_t* templateRow = nullptr;
    uint32_t existingIdx = UINT32_MAX;
    for (uint32_t i = 0; i < origCount; ++i) {
        const uint8_t* row = origC4Header + 8 + static_cast<size_t>(i) * kC4RowStride;
        const uint16_t sk = detail::ReadField<uint16_t>(row + 0x18);
        if (sk == kSkillKeyDragonFlash && row[0xAC] == 0 && row[0xB9] == 0) {
            existingIdx = i;
            break;
        }
        if (row[0xAC] == 0 && row[0xB9] == 0) {
            if (sk == kSkillKeyZanteiBase) {
                templateRow = row;
            } else if (!templateRow && sk == kSkillKeyZanteiHeavy) {
                templateRow = row;
            }
        }
    }

    const size_t origBytes = 8u + static_cast<size_t>(origCount) * kC4RowStride;
    if (existingIdx != UINT32_MAX) {
        if (origBytes > outBufSize) return false;
        if (outBuf != origC4Header) std::memcpy(outBuf, origC4Header, origBytes);
        uint8_t* row = outBuf + 8u + static_cast<size_t>(existingIdx) * kC4RowStride;
        detail::WriteU32(row + 0x1C, 0x00100404u);
        detail::WriteU16(row + 0x20, 0);
        detail::WriteU32(row + 0x2C, 0x23u);
        detail::WriteU32(row + 0x30, 0x23u);
        row[0xAC] = 0;
        row[0xB9] = 0;
        row[0xBA] = cfg.dragonFlashAllowHighStance ? 1 : 0;
        row[0xBB] = cfg.dragonFlashAllowMidStance ? 1 : 0;
        row[0xBC] = cfg.dragonFlashAllowLowStance ? 1 : 0;
        if (outNewRowIndex) *outNewRowIndex = existingIdx;
        return true;
    }

    if (!templateRow) return false;
    const size_t newBytes = origBytes + kC4RowStride;
    if (newBytes > outBufSize) return false;
    if (outBuf != origC4Header) std::memcpy(outBuf, origC4Header, origBytes);
    uint8_t* newRow = outBuf + origBytes;
    std::memcpy(newRow, templateRow, kC4RowStride);
    detail::WriteU16(newRow + 0x18, kSkillKeyDragonFlash);
    detail::WriteU32(newRow + 0x1C, 0x00100404u);
    detail::WriteU16(newRow + 0x20, 0);
    detail::WriteU32(newRow + 0x2C, 0x23u);
    detail::WriteU32(newRow + 0x30, 0x23u);
    newRow[0xAC] = 0;
    newRow[0xB9] = 0;
    newRow[0xBA] = cfg.dragonFlashAllowHighStance ? 1 : 0;
    newRow[0xBB] = cfg.dragonFlashAllowMidStance ? 1 : 0;
    newRow[0xBC] = cfg.dragonFlashAllowLowStance ? 1 : 0;
    detail::WriteU32(outBuf + 4, origCount + 1u);
    if (outNewRowIndex) *outNewRowIndex = origCount;
    return true;
}

inline bool BuildExtendedSkillTextWithDragonFlash(const uint8_t* origHeader,
                                                  const uint64_t* origPtrs, size_t origPtrCount,
                                                  uint8_t* outHeaderBuf, size_t outHeaderBufSize,
                                                  uint64_t* outPtrs, size_t outPtrCap,
                                                  uint32_t* outNewRowIndex,
                                                  size_t* outNewPtrCount) {
    if (!origHeader || !origPtrs || !outHeaderBuf || !outPtrs) return false;
    const uint32_t origCount = detail::ReadField<uint32_t>(origHeader + 4);
    if (origCount < 1 || origCount > 5000 || origPtrCount < 1 || origPtrCount > 5000) return false;

    const uint8_t* templateEntry = nullptr;
    const uint8_t* fallbackEntry = nullptr;
    for (uint32_t i = 0; i < origCount; ++i) {
        const uint8_t* entry = origHeader + 8u + static_cast<size_t>(i) * kSkillTextEntrySize;
        const uint16_t sk = detail::ReadField<uint16_t>(entry + 0x00);
        if (sk == kSkillKeyDragonFlash) return false;
        if (sk == kSkillKeyZanteiBase) {
            templateEntry = entry;
            break;
        }
        if (!fallbackEntry && (sk == kSkillKeyShihogiri || sk == kSkillKeyZanteiHeavy))
            fallbackEntry = entry;
    }
    if (!templateEntry) templateEntry = fallbackEntry;
    if (!templateEntry) return false;

    const size_t origBytes = 8u + static_cast<size_t>(origCount) * kSkillTextEntrySize;
    const size_t newBytes = origBytes + kSkillTextEntrySize;
    if (newBytes > outHeaderBufSize || origPtrCount + 1u > outPtrCap) return false;

    if (outHeaderBuf != origHeader) std::memcpy(outHeaderBuf, origHeader, origBytes);
    uint8_t* newEntry = outHeaderBuf + origBytes;
    std::memcpy(newEntry, templateEntry, kSkillTextEntrySize);
    detail::WriteU16(newEntry + 0x00, kSkillKeyDragonFlash);
    detail::WriteU32(newEntry + 0x04, 1u);
    detail::WriteU32(newEntry + 0x0C, kCustomTextIdDragonFlashName);
    detail::WriteU32(newEntry + 0x10, 0u);
    detail::WriteU32(newEntry + 0x18, kCustomTextIdDragonFlashDesc);
    detail::WriteU32(outHeaderBuf + 4, origCount + 1u);

    const uint64_t origBegin = reinterpret_cast<uint64_t>(origHeader + 8u);
    const uint64_t origEnd = reinterpret_cast<uint64_t>(origHeader + origBytes);
    const uint64_t newBegin = reinterpret_cast<uint64_t>(outHeaderBuf + 8u);
    const uint64_t newEntryPtr = reinterpret_cast<uint64_t>(newEntry);

    size_t insertPos = origPtrCount;
    for (size_t i = 0; i < origPtrCount; ++i) {
        uint64_t p = origPtrs[i];
        if (p >= origBegin && p < origEnd) p = newBegin + (p - origBegin);
        outPtrs[i] = p;
        if (insertPos == origPtrCount && p) {
            const auto* e = reinterpret_cast<const uint8_t*>(p);
            const uint16_t sk = detail::ReadField<uint16_t>(e + 0x00);
            const uint32_t lv = detail::ReadField<uint32_t>(e + 0x04);
            if (sk > kSkillKeyDragonFlash || (sk == kSkillKeyDragonFlash && lv >= 1u))
                insertPos = i;
        }
    }
    if (insertPos < origPtrCount) {
        std::memmove(outPtrs + insertPos + 1u, outPtrs + insertPos,
                     (origPtrCount - insertPos) * sizeof(uint64_t));
    }
    outPtrs[insertPos] = newEntryPtr;

    if (outNewRowIndex) *outNewRowIndex = origCount;
    if (outNewPtrCount) *outNewPtrCount = origPtrCount + 1u;
    return true;
}

inline void BuildDragonFlashQuickLBXRow(const uint8_t* templateRow, const ModConfig& cfg,
                                        uint8_t outRow[kTransRowSize]) {
    if (!outRow) return;
    if (!templateRow) {
        std::memset(outRow, 0, kTransRowSize);
        const uint32_t defaults[] = {
            /* 00 */ 0xFFFF0000u | kActionDragonFlashDash, 0xFFFFFFFFu, 0xFFFFFFFFu, 0x7FFF8000u,
            /* 10 */ 0xFFFFFFFFu, 0xFFFFFFFFu, 0x000000FFu, 0x00000000u,
            /* 20 */ 0xFFFFFFFFu, 0xFFFFFFFFu, 0x0000FFFFu, 0x00000000u,
            /* 30 */ 0xFFFFFFFFu, 0xFFFFFFFFu, 0xFFFF0000u, kSkillKeyDragonFlash,
            /* 40 */ 0x0000FFFFu, 0x64640006u, 0x00000000u, 0x00000000u,
            /* 50 */ 0xFFFFFFFFu, 0x00000000u, 0x00800000u, 0x1BFD0000u
        };
        static_assert(sizeof(defaults) == 0x60);
        std::memcpy(outRow, defaults, sizeof(defaults));
    } else if (templateRow != outRow) {
        std::memcpy(outRow, templateRow, kTransRowSize);
    }

    const uint32_t desiredW00 = 0xFFFF0000u | kActionDragonFlashDash;
    const uint32_t desiredW40 =
        (static_cast<uint32_t>(std::clamp<uint16_t>(cfg.dragonFlashDashStartFrame, 0, 38)) << 16) | 0xFFFFu;
    detail::WriteU32(outRow + 0x00, desiredW00);
    detail::WriteU32(outRow + 0x3C, static_cast<uint32_t>(kSkillKeyDragonFlash));
    detail::WriteU32(outRow + 0x40, desiredW40);
    detail::WriteU32(outRow + 0x44, 0x64640006u);
}

inline uint16_t ComputeDragonFlashSlashU38(const ModConfig& cfg) {
    const float r = std::clamp(cfg.dragonFlashSlashRadiusMeters, 2.0f, 12.0f);
    const long cm = std::lround(r * 100.0f);
    return static_cast<uint16_t>(std::clamp(cm, 200L, 1200L));
}

inline uint16_t ComputeDragonFlashSlashU3A(const ModConfig& cfg) {
    const uint32_t u38 = ComputeDragonFlashSlashU38(cfg);
    return static_cast<uint16_t>(std::clamp<uint32_t>((u38 * 60u) / 100u, 200u, 400u));
}

inline float ComputeDragonFlashVfxScale(const ModConfig& cfg) {
    return std::clamp(cfg.dragonFlashSlashRadiusMeters / kDragonFlashVanillaSlashRadiusMeters,
                      1.0f, 3.0f);
}

// Keeps individual slash arcs crisp and opaque instead of over-stretched transparent.
inline float ComputeDragonFlashSlashArcScale(const ModConfig& cfg) {
    const float r = std::clamp(cfg.dragonFlashSlashRadiusMeters, 2.0f, 12.0f);
    return std::clamp(1.0f + (r - kDragonFlashVanillaSlashRadiusMeters) * 0.22f, 1.0f, 1.85f);
}

struct DragonFlashSlashVfx {
    uint32_t effectId = kVfxIdKatanaSwordQi;
    float offsetX = 0.0f;  // cm, player-local Right
    float offsetY = 0.0f;  // cm, player-local Up
    float offsetZ = 0.0f;  // cm, player-local Forward
    float yawRad = 0.0f;
    float pitchRad = 0.0f;
    float rollRad = 0.0f;
    float scale = 1.0f;
};

inline void EulerToUnitQuat(float yawRad, float pitchRad, float rollRad, float outQuat[4]) {
    if (!outQuat) return;
    if (!std::isfinite(yawRad) || !std::isfinite(pitchRad) || !std::isfinite(rollRad)) {
        outQuat[0] = 0.0f;
        outQuat[1] = 0.0f;
        outQuat[2] = 0.0f;
        outQuat[3] = 1.0f;
        return;
    }
    const float hy = yawRad * 0.5f;
    const float hp = pitchRad * 0.5f;
    const float hr = rollRad * 0.5f;
    const float cy = std::cos(hy), sy = std::sin(hy);
    const float cp = std::cos(hp), sp = std::sin(hp);
    const float cr = std::cos(hr), sr = std::sin(hr);

    // q = q_y(yaw) * q_x(pitch) * q_z(roll)
    float qx = cy * sp * cr + sy * cp * sr;
    float qy = sy * cp * cr - cy * sp * sr;
    float qz = cy * cp * sr - sy * sp * cr;
    float qw = cy * cp * cr + sy * sp * sr;

    const float lenSq = qx * qx + qy * qy + qz * qz + qw * qw;
    if (lenSq < 1e-12f || !std::isfinite(lenSq)) {
        outQuat[0] = 0.0f;
        outQuat[1] = 0.0f;
        outQuat[2] = 0.0f;
        outQuat[3] = 1.0f;
        return;
    }
    const float invLen = 1.0f / std::sqrt(lenSq);
    outQuat[0] = qx * invLen;
    outQuat[1] = qy * invLen;
    outQuat[2] = qz * invLen;
    outQuat[3] = qw * invLen;
}

inline size_t BuildDragonFlashExtraSlashes(const ModConfig& cfg, uint32_t waveIndex,
                                           DragonFlashSlashVfx* outSpecs, size_t maxCount) {
    if (!outSpecs || maxCount == 0 || cfg.dragonFlashExtraVfxPerWave == 0) return 0;

    const uint32_t wave = waveIndex % 6u;
    const float radiusCm = std::clamp(cfg.dragonFlashSlashRadiusMeters, 2.0f, 12.0f) * 100.0f;
    const float arcScale = ComputeDragonFlashSlashArcScale(cfg);
    const uint16_t ringCount = std::clamp<uint16_t>(cfg.dragonFlashExtraVfxPerWave, 0, 8);
    size_t outCount = 0;

    // Entry 0: bright glowing sword-qi core right at the target (chest height).
    {
        DragonFlashSlashVfx& c = outSpecs[outCount++];
        c.effectId = kVfxIdKatanaSwordQi;
        c.offsetX = 0.0f;
        c.offsetY = 55.0f;
        c.offsetZ = 0.0f;
        c.yawRad = (wave & 1u) ? 0.28f : -0.28f;
        c.pitchRad = static_cast<float>(static_cast<int>(wave % 3u) - 1) * 0.22f;
        c.rollRad = ((wave & 1u) ? -1.0f : 1.0f) * (0.45f + 0.35f * static_cast<float>(wave % 3u));
        c.scale = arcScale;
    }

    // Entries 1..ringCount: dual-ring 360-degree sword-qi storm across the full attackable dome.
    size_t companionCount = 0;
    for (uint16_t k = 0; k < ringCount && outCount < maxCount; ++k) {
        const bool outer = (k & 1u) != 0u;
        const float ringDist = outer
            ? (std::max)(130.0f, radiusCm * 0.72f)
            : (std::max)(80.0f, radiusCm * 0.36f);
        const float azimuth = static_cast<float>(wave) * 1.04719755f +
                              static_cast<float>(k) * (6.28318531f / static_cast<float>(ringCount)) +
                              (outer ? 0.52359878f : 0.0f);
        const float dx = ringDist * std::sin(azimuth);
        const float dz = ringDist * std::cos(azimuth) - radiusCm * 0.12f;
        const float dy = 45.0f + 32.0f * static_cast<float>((wave + k * 2u) % 4u);
        const float yaw = azimuth + (outer ? 0.78539816f : -0.78539816f);
        const float pitch = static_cast<float>(static_cast<int>((wave + k) % 3u) - 1) * 0.38f;
        const float roll = (static_cast<float>((wave * 3u + k * 5u) % 6u) - 2.5f) * 0.42f;
        const float scl = outer ? arcScale * 0.98f : arcScale * 0.86f;

        outSpecs[outCount++] = {kVfxIdKatanaSwordQi, dx, dy, dz, yaw, pitch, roll, scl};
        if (outer && companionCount < 2u && outCount < maxCount) {
            outSpecs[outCount++] = {
                kVfxIdKatanaWindSlash, dx, dy, dz, yaw, pitch, roll + 0.55f, scl * 0.95f
            };
            ++companionCount;
        }
    }
    return outCount;
}

inline void BuildDragonFlashExtraAttachParams(const uint8_t src[kEffectAttachParamsSize],
                                              const float actorRight[4], const float actorUp[4],
                                              const float actorFwd[4],
                                              const DragonFlashSlashVfx& spec,
                                              uint8_t dst[kEffectAttachParamsSize]) {
    if (!src || !dst) return;
    if (src != dst) std::memcpy(dst, src, kEffectAttachParamsSize);

    // Disable ground-snap so elevated sword-qi stays at torso/head height.
    dst[0x04] = 0u;

    float px = detail::ReadField<float>(dst + 0x10);
    float py = detail::ReadField<float>(dst + 0x14);
    float pz = detail::ReadField<float>(dst + 0x18);
    if (dst[0x05] == 0u || !actorRight || !actorUp || !actorFwd) {
        px += spec.offsetX;
        py += spec.offsetY;
        pz += spec.offsetZ;
    } else {
        px += actorRight[0] * spec.offsetX + actorUp[0] * spec.offsetY + actorFwd[0] * spec.offsetZ;
        py += actorRight[1] * spec.offsetX + actorUp[1] * spec.offsetY + actorFwd[1] * spec.offsetZ;
        pz += actorRight[2] * spec.offsetX + actorUp[2] * spec.offsetY + actorFwd[2] * spec.offsetZ;
    }
    detail::WriteF32(dst + 0x10, px);
    detail::WriteF32(dst + 0x14, py);
    detail::WriteF32(dst + 0x18, pz);
    detail::WriteF32(dst + 0x1C, 0.0f);

    float q[4];
    EulerToUnitQuat(spec.yawRad, spec.pitchRad, spec.rollRad, q);
    for (int i = 0; i < 4; ++i) detail::WriteF32(dst + 0x20 + i * 4, q[i]);

    for (size_t off = 0x30; off <= 0x38; off += 4) {
        float baseScl = detail::ReadField<float>(dst + off);
        if (!std::isfinite(baseScl) || baseScl <= 0.01f) baseScl = 1.0f;
        detail::WriteF32(dst + off, baseScl * spec.scale);
    }
}

inline void BuildDragonFlashExtraWorldMat(const float srcMat[16], const float actorRight[4],
                                          const float actorUp[4], const float actorFwd[4],
                                          const DragonFlashSlashVfx& spec, float dstMat[16]) {
    if (!srcMat || !dstMat) return;
    const float defR[4] = {1.0f, 0.0f, 0.0f, 0.0f};
    const float defU[4] = {0.0f, 1.0f, 0.0f, 0.0f};
    const float defF[4] = {0.0f, 0.0f, 1.0f, 0.0f};
    const float* aR = actorRight ? actorRight : defR;
    const float* aU = actorUp ? actorUp : defU;
    const float* aF = actorFwd ? actorFwd : defF;

    float q[4];
    EulerToUnitQuat(spec.yawRad, spec.pitchRad, spec.rollRad, q);
    const float x = q[0], y = q[1], z = q[2], w = q[3];
    const float xx = x * x, yy = y * y, zz = z * z;
    const float xy = x * y, xz = x * z, yz = y * z;
    const float wx = w * x, wy = w * y, wz = w * z;

    // Row-major rotation matrix matching ComputeAttachedMatrix row-vector convention.
    const float rMat[3][3] = {
        {1.0f - 2.0f * (yy + zz), 2.0f * (xy + wz),        2.0f * (xz - wy)},
        {2.0f * (xy - wz),        1.0f - 2.0f * (xx + zz), 2.0f * (yz + wx)},
        {2.0f * (xz + wy),        2.0f * (yz - wx),        1.0f - 2.0f * (xx + yy)}
    };

    for (int r = 0; r < 3; ++r) {
        for (int c = 0; c < 3; ++c) {
            dstMat[r * 4 + c] = spec.scale * (rMat[r][0] * aR[c] + rMat[r][1] * aU[c] + rMat[r][2] * aF[c]);
        }
        dstMat[r * 4 + 3] = 0.0f;
    }
    for (int c = 0; c < 3; ++c) {
        dstMat[12 + c] = srcMat[12 + c] + aR[c] * spec.offsetX + aU[c] * spec.offsetY + aF[c] * spec.offsetZ;
    }
    dstMat[15] = 1.0f;
}

inline bool BuildDragonFlashSlashD20(const uint8_t* templateD20, uint8_t outD20[kD20Size]) {
    if (!templateD20 || !outD20) return false;
    if (templateD20 != outD20) std::memcpy(outD20, templateD20, kD20Size);
    detail::WriteU32(outD20 + 0x0C, 0xFFFF0000u | kActionDragonFlashSlashes);
    detail::WriteU32(outD20 + 0xDC, static_cast<uint32_t>(kSkillKeyDragonFlash));
    // Clear 0xBA/0xBC/0xBD stick-steering 6-byte tuples (slots 11..13 at +0x82..+0x93)
    // so the player stays facing the enemy's back during the 5-slash follow-up.
    for (size_t off : {size_t{0x82}, size_t{0x88}, size_t{0x8E}}) {
        detail::WriteU16(outD20 + off + 0, 0xFFFFu);
        detail::WriteU16(outD20 + off + 2, 0x0000u);
        detail::WriteU16(outD20 + off + 4, 0xFFFFu);
    }
    return true;
}

inline bool PatchDragonFlashSlashAtkRow(uint8_t atkRow[kAttackRowSize], const ModConfig& cfg) {
    if (!atkRow) return false;
    detail::WriteU16(atkRow + 0x38, ComputeDragonFlashSlashU38(cfg));
    detail::WriteU16(atkRow + 0x3A, ComputeDragonFlashSlashU3A(cfg));
    return true;
}

inline bool AppendCustomC4Skill(uint8_t* c4Buf, size_t bufSize, uint16_t skillKey,
                                uint16_t preferredTemplateKey, uint16_t fallbackTemplateKey,
                                uint32_t commandSlot, bool hi, bool mid, bool lo,
                                uint32_t* outRowIndex) {
    if (!c4Buf || bufSize < 8) return false;
    const uint32_t count = detail::ReadField<uint32_t>(c4Buf + 4);
    if (count < 1 || count > kExtendedParamCapacity || 8u + count * kC4RowStride > bufSize) return false;

    const uint8_t* templateRow = nullptr;
    uint32_t existingIdx = UINT32_MAX;
    for (uint32_t i = 0; i < count; ++i) {
        const uint8_t* row = c4Buf + 8u + static_cast<size_t>(i) * kC4RowStride;
        const uint16_t sk = detail::ReadField<uint16_t>(row + 0x18);
        if (sk == skillKey && row[0xAC] == 0 && row[0xB9] == 0) {
            existingIdx = i;
            break;
        }
        if (row[0xAC] == 0 && row[0xB9] == 0) {
            if (sk == preferredTemplateKey) templateRow = row;
            else if (!templateRow && sk == fallbackTemplateKey) templateRow = row;
        }
    }

    const auto writeFields = [&](uint8_t* dst) {
        detail::WriteU16(dst + 0x18, skillKey);
        detail::WriteU32(dst + 0x1C, 0x00100404u);
        detail::WriteU16(dst + 0x20, 0);
        detail::WriteU32(dst + 0x2C, commandSlot);
        detail::WriteU32(dst + 0x30, commandSlot);
        dst[0xAC] = 0;
        dst[0xB9] = 0;
        dst[0xBA] = hi ? 1 : 0;
        dst[0xBB] = mid ? 1 : 0;
        dst[0xBC] = lo ? 1 : 0;
    };

    if (existingIdx != UINT32_MAX) {
        uint8_t* row = c4Buf + 8u + static_cast<size_t>(existingIdx) * kC4RowStride;
        writeFields(row);
        if (outRowIndex) *outRowIndex = existingIdx;
        return true;
    }

    if (!templateRow || count == kExtendedParamCapacity) return false;
    const size_t newBytes = 8u + static_cast<size_t>(count + 1u) * kC4RowStride;
    if (newBytes > bufSize) return false;
    uint8_t* newRow = c4Buf + 8u + static_cast<size_t>(count) * kC4RowStride;
    std::memcpy(newRow, templateRow, kC4RowStride);
    writeFields(newRow);
    detail::WriteU32(c4Buf + 4, count + 1u);
    if (outRowIndex) *outRowIndex = count;
    return true;
}

inline bool AppendCustomSkillTextEntry(uint8_t* stBuf, size_t stBufSize,
                                       uint64_t* sortedPtrs, size_t* ioPtrCount, size_t ptrCap,
                                       uint16_t skillKey, uint16_t cloneSourceKey,
                                       uint16_t fallbackTemplateKey, bool keepSourceTextIds,
                                       uint32_t customNameId, uint32_t customDescId,
                                       uint32_t* outRowIndex) {
    if (!stBuf || stBufSize < 8 || !sortedPtrs || !ioPtrCount) return false;
    const uint32_t count = detail::ReadField<uint32_t>(stBuf + 4);
    const size_t ptrCount = *ioPtrCount;
    if (count < 1 || count >= kExtendedParamCapacity || ptrCount >= ptrCap) return false;
    const size_t newBytes = 8u + static_cast<size_t>(count + 1u) * kSkillTextEntrySize;
    if (newBytes > stBufSize) return false;

    const uint8_t* cloneEntry = nullptr;
    const uint8_t* fallbackEntry = nullptr;
    for (uint32_t i = 0; i < count; ++i) {
        const uint8_t* entry = stBuf + 8u + static_cast<size_t>(i) * kSkillTextEntrySize;
        const uint16_t sk = detail::ReadField<uint16_t>(entry + 0x00);
        if (sk == skillKey) return false;
        if (sk == cloneSourceKey && !cloneEntry) cloneEntry = entry;
        if (sk == fallbackTemplateKey && !fallbackEntry) fallbackEntry = entry;
    }
    const uint8_t* srcEntry = cloneEntry ? cloneEntry : fallbackEntry;
    if (!srcEntry) return false;

    uint8_t* newEntry = stBuf + 8u + static_cast<size_t>(count) * kSkillTextEntrySize;
    std::memcpy(newEntry, srcEntry, kSkillTextEntrySize);
    detail::WriteU16(newEntry + 0x00, skillKey);
    detail::WriteU32(newEntry + 0x04, 1u);
    if (!keepSourceTextIds || !cloneEntry) {
        detail::WriteU32(newEntry + 0x0C, customNameId);
        detail::WriteU32(newEntry + 0x10, 0u);
        detail::WriteU32(newEntry + 0x18, customDescId);
    }
    detail::WriteU32(stBuf + 4, count + 1u);

    size_t insertPos = ptrCount;
    for (size_t i = 0; i < ptrCount; ++i) {
        const uint64_t p = sortedPtrs[i];
        if (!p) continue;
        const auto* e = reinterpret_cast<const uint8_t*>(p);
        const uint16_t sk = detail::ReadField<uint16_t>(e + 0x00);
        const uint32_t lv = detail::ReadField<uint32_t>(e + 0x04);
        if (sk > skillKey || (sk == skillKey && lv >= 1u)) {
            insertPos = i;
            break;
        }
    }
    if (insertPos < ptrCount) {
        std::memmove(sortedPtrs + insertPos + 1u, sortedPtrs + insertPos,
                     (ptrCount - insertPos) * sizeof(uint64_t));
    }
    sortedPtrs[insertPos] = reinterpret_cast<uint64_t>(newEntry);
    *ioPtrCount = ptrCount + 1u;
    if (outRowIndex) *outRowIndex = count;
    return true;
}

inline void BuildGodaiRintenRouterRow(const uint8_t* templateRow, const ModConfig& cfg,
                                      uint8_t outRow[kTransRowSize]) {
    if (!outRow) return;
    if (!templateRow) {
        std::memset(outRow, 0, kTransRowSize);
        detail::WriteU32(outRow + 0x5C, 0x1BB70000u);
    } else if (templateRow != outRow) {
        std::memcpy(outRow, templateRow, kTransRowSize);
    }
    const uint16_t startFrame = std::clamp<uint16_t>(cfg.godaiEntryStartFrame, 0, 34);
    const uint32_t w40 = (static_cast<uint32_t>(startFrame) << 16) | 0xFFFFu;
    const uint32_t words[] = {
        /* 00 */ 0xFFFF0000u | kActionGodaiRinten, 0xFFFFFFFFu, 0xFFFFFFFFu, 0x7FFF8000u,
        /* 10 */ 0xFFFFFFFFu, 0xFFFFFFFFu, 0x000000FFu, 0x00000000u,
        /* 20 */ 0xFFFFFFFFu, 0xFFFFFFFFu, 0x0000FFFFu, 0x00000000u,
        /* 30 */ 0xFFFFFFFFu, 0xFFFFFFFFu, 0xFFFF0000u, kSkillKeyGodaiRinten,
        /* 40 */ w40, 0x64640006u, 0x00000000u, 0x00000000u,
        /* 50 */ 0xFFFFFFFFu, 0x00000000u, 0x00800000u
    };
    static_assert(sizeof(words) == 0x5C);
    std::memcpy(outRow, words, sizeof(words));
    std::memset(outRow + 0x60, 0, kTransRowSize - 0x60);
}

inline bool RouterContainsRowPtr(const uint64_t* rows, uint16_t count, uint64_t targetPtr) {
    if (!rows || !count || !targetPtr) return false;
    for (uint16_t i = 0; i < count; ++i) {
        if (rows[i] == targetPtr) return true;
    }
    return false;
}

// Prepends any desiredPtrs not already present in rows[0..origCnt) into outPtrs (safe when outPtrs != rows).
// Returns 0 if every non-zero desiredPtr is already present or on overflow.
inline uint16_t BuildRouterPtrsEnsuringRows(const uint64_t* rows, uint16_t origCnt,
                                            const uint64_t* desiredPtrs, size_t desiredCnt,
                                            uint64_t* outPtrs, size_t outCap) {
    if (!outPtrs || (origCnt && !rows) || !desiredPtrs || !desiredCnt) return 0;
    uint64_t missing[4]{};
    size_t missCnt = 0;
    for (size_t i = 0; i < desiredCnt && missCnt < 4u; ++i) {
        if (desiredPtrs[i] && !RouterContainsRowPtr(rows, origCnt, desiredPtrs[i])) {
            missing[missCnt++] = desiredPtrs[i];
        }
    }
    if (missCnt == 0) return 0;
    const size_t total = static_cast<size_t>(origCnt) + missCnt;
    if (total > outCap || total > UINT16_MAX) return 0;
    std::memcpy(outPtrs, missing, missCnt * sizeof(uint64_t));
    if (origCnt) std::memcpy(outPtrs + missCnt, rows, origCnt * sizeof(uint64_t));
    return static_cast<uint16_t>(total);
}

inline bool BuildGodaiRintenD20(const uint8_t* srcDualSwD20, const ModConfig& cfg,
                                uint8_t outD20[kD20Size]) {
    if (!srcDualSwD20 || !outD20) return false;
    if (srcDualSwD20 != outD20) std::memcpy(outD20, srcDualSwD20, kD20Size);
    detail::WriteU32(outD20 + 0x0C, 0xFFFF0000u | kActionGodaiRinten);
    detail::WriteU32(outD20 + 0xDC, static_cast<uint32_t>(kSkillKeyGodaiRinten));
    // Only retime the known startup curve. Its last speed override ends at hit 1.
    if (cfg.godaiStartupSpeedPct > 100u &&
        detail::ReadField<uint16_t>(outD20 + 0xBA) == 46u &&
        detail::ReadField<uint16_t>(outD20 + 0xBC) == 49u) {
        const uint16_t s0 = std::clamp<uint16_t>(cfg.godaiStartupSpeedPct, 100, 400);
        const uint16_t s1 = std::max<uint16_t>(175u, s0);
        const uint16_t s2 = std::max<uint16_t>(
            120u, static_cast<uint16_t>((static_cast<uint32_t>(s0) * 220u) / 240u));
        const uint16_t s3 = std::max<uint16_t>(
            100u, static_cast<uint16_t>((static_cast<uint32_t>(s0) * 180u) / 240u));
        const uint16_t s4 = std::max<uint16_t>(
            100u, static_cast<uint16_t>((static_cast<uint32_t>(s0) * 150u) / 240u));
        detail::WriteU16(outD20 + 0xA0, s0);
        detail::WriteU16(outD20 + 0xA6, s1);
        detail::WriteU16(outD20 + 0xAC, s2);
        detail::WriteU16(outD20 + 0xB2, s3);
        detail::WriteU16(outD20 + 0xB8, s4);
    }
    return true;
}

inline bool RemapDualSwLeftHandAttackRow(uint8_t atkRow[kAttackRowSize]) {
    if (!atkRow) return false;
    bool changed = false;
    const uint16_t flags = detail::ReadField<uint16_t>(atkRow + 0x04);
    if ((flags & 0x2000u) != 0) {
        detail::WriteU16(atkRow + 0x04, static_cast<uint16_t>(flags & ~0x2000u));
        changed = true;
    }
    if (detail::ReadField<uint16_t>(atkRow + 0x28) == 0x0015u) {
        detail::WriteU16(atkRow + 0x28, 0x0016u);
        changed = true;
    }
    if (detail::ReadField<uint32_t>(atkRow + 0xA4) == 0xFFFF0100u) {
        detail::WriteU32(atkRow + 0xA4, 0xFFFF0000u);
        changed = true;
    }
    return changed;
}

inline void* LookupG1AInBankPure(const void* bank, uint32_t g1aHash) {
    if (!bank) return nullptr;
    const auto* b = reinterpret_cast<const uint8_t*>(bank);
    const auto* d60 = detail::ReadField<const uint8_t*>(b + 0x60);
    if (!d60) return nullptr;
    const auto* tbl = detail::ReadField<const uint8_t*>(d60 + 0x28);
    if (!tbl) return nullptr;
    const uint32_t cnt = detail::ReadField<uint32_t>(tbl + 0x0C);
    if (!cnt || cnt > 65536u) return nullptr;
    const auto* ids = detail::ReadField<const uint32_t*>(tbl + 0x38);
    const auto* ptrs = detail::ReadField<void* const*>(tbl + 0x40);
    if (!ids || !ptrs) return nullptr;
    for (uint32_t i = 0; i < cnt; ++i) {
        if (ids[i] == g1aHash) return ptrs[i];
    }
    return nullptr;
}

inline uint8_t* FindGlobalResBundle(const void* globalResMgr, uint64_t targetKey) {
    if (!globalResMgr) return nullptr;
    const auto* grm = reinterpret_cast<const uint8_t*>(globalResMgr);
    const auto* head = detail::ReadField<const uint8_t*>(grm + 0x00);
    if (!head) return nullptr;
    const auto* cur = detail::ReadField<const uint8_t*>(head + 0x08);
    for (int step = 0; step < 64 && cur && cur != head; ++step) {
        if (cur[0x19] != 0) break; // MSVC std::map _Isnil
        const uint64_t nodeKey = detail::ReadField<uint64_t>(cur + 0x20);
        if (targetKey == nodeKey)
            return detail::ReadField<uint8_t*>(cur + 0x28);
        cur = detail::ReadField<const uint8_t*>(cur + (targetKey < nodeKey ? 0x00 : 0x10));
    }
    return nullptr;
}

inline bool PatchC4DragonFlashRow(uint8_t* c4Header, const ModConfig& cfg, C4Backup& outBackup) {
    if (!c4Header) return false;
    const uint32_t count = detail::ReadField<uint32_t>(c4Header + 4);
    if (count < 1 || count > 5000) return false;

    for (uint32_t i = 0; i < count; ++i) {
        uint8_t* row = c4Header + 8 + i * kC4RowStride;
        if (detail::ReadField<uint16_t>(row + 0x18) != kSkillKeyZanteiHeavy ||
            row[0xAC] != 0 || row[0xB9] != 0) continue;

        if (!outBackup.valid) {
            outBackup.row = row;
            outBackup.flags = detail::ReadField<uint32_t>(row + 0x1C);
            outBackup.prereq = detail::ReadField<uint16_t>(row + 0x20);
            outBackup.slot1 = detail::ReadField<uint32_t>(row + 0x2C);
            outBackup.slot2 = detail::ReadField<uint32_t>(row + 0x30);
            outBackup.high = row[0xBA];
            outBackup.mid = row[0xBB];
            outBackup.low = row[0xBC];
            outBackup.valid = true;
        }

        row[0xBA] = cfg.dragonFlashAllowHighStance ? 1 : 0;
        row[0xBB] = cfg.dragonFlashAllowMidStance ? 1 : 0;
        row[0xBC] = cfg.dragonFlashAllowLowStance ? 1 : 0;
        return true;
    }
    return false;
}

inline bool PatchC4AshinaIchimonjiRow(uint8_t* c4Header, const ModConfig& cfg, C4Backup& outBackup) {
    if (!c4Header) return false;
    const uint32_t count = detail::ReadField<uint32_t>(c4Header + 4);
    if (count < 1 || count > 5000) return false;

    for (uint32_t i = 0; i < count; ++i) {
        uint8_t* row = c4Header + 8 + i * kC4RowStride;
        if (detail::ReadField<uint16_t>(row + 0x18) != kSkillKeyShadowMoon ||
            row[0xAC] != 0 || row[0xB9] != 0) continue;

        if (!outBackup.valid) {
            outBackup.row = row;
            outBackup.flags = detail::ReadField<uint32_t>(row + 0x1C);
            outBackup.prereq = detail::ReadField<uint16_t>(row + 0x20);
            outBackup.slot1 = detail::ReadField<uint32_t>(row + 0x2C);
            outBackup.slot2 = detail::ReadField<uint32_t>(row + 0x30);
            outBackup.high = row[0xBA];
            outBackup.mid = row[0xBB];
            outBackup.low = row[0xBC];
            outBackup.valid = true;
        }

        detail::WriteU32(row + 0x1C, 0x00100404u);
        detail::WriteU32(row + 0x2C, 0x03u);
        detail::WriteU32(row + 0x30, 0x03u);
        row[0xBA] = cfg.ashinaAllowHighStance ? 1 : 0;
        row[0xBB] = cfg.ashinaAllowMidStance ? 1 : 0;
        row[0xBC] = cfg.ashinaAllowLowStance ? 1 : 0;
        return true;
    }
    return false;
}

inline bool PatchQuickLBXRouterForDragonFlash(const uint64_t* rows, uint16_t cnt,
                                              const ModConfig& cfg) {
    if (!rows || !cnt) return false;
    bool changed = false;
    const uint32_t desiredW00 = 0xFFFF0000u | kActionDragonFlashDash;
    const uint32_t desiredW40 =
        (static_cast<uint32_t>(std::clamp<uint16_t>(cfg.dragonFlashDashStartFrame, 0, 38)) << 16) | 0xFFFFu;
    constexpr uint32_t desiredW44 = 0x64640006u;

    for (uint16_t i = 0; i < cnt; ++i) {
        auto* row = reinterpret_cast<uint8_t*>(rows[i]);
        if (!row) continue;
        if (detail::ReadField<uint32_t>(row + 0x3C) != kSkillKeyZanteiHeavy) continue;
        const uint16_t dst = static_cast<uint16_t>(detail::ReadField<uint32_t>(row + 0x00) & 0xFFFFu);
        if (dst != kActionZanteiHeavyStart && dst != kActionDragonFlashDash) continue;

        if (detail::ReadField<uint32_t>(row + 0x00) != desiredW00) {
            detail::WriteU32(row + 0x00, desiredW00);
            changed = true;
        }
        if (detail::ReadField<uint32_t>(row + 0x40) != desiredW40) {
            detail::WriteU32(row + 0x40, desiredW40);
            changed = true;
        }
        if (detail::ReadField<uint32_t>(row + 0x44) != desiredW44) {
            detail::WriteU32(row + 0x44, desiredW44);
            changed = true;
        }
    }
    return changed;
}

inline bool PatchDragonFlashDashD20(uint8_t* d20, const ModConfig& cfg) {
    if (!d20) return false;
    bool changed = false;
    const uint16_t speed0 = std::clamp<uint16_t>(cfg.dragonFlashDashSpeedPct, 80, 400);
    if (detail::ReadField<uint32_t>(d20 + 0xDC) != kSkillKeyDragonFlash) {
        detail::WriteU32(d20 + 0xDC, kSkillKeyDragonFlash);
        changed = true;
    }
    const auto setU16 = [&](size_t off, uint16_t val) {
        if (detail::ReadField<uint16_t>(d20 + off) != val) {
            detail::WriteU16(d20 + off, val);
            changed = true;
        }
    };
    setU16(0xA0, speed0);
    setU16(0xA2, 0);
    setU16(0xA4, 40);
    setU16(0xA6, 130);
    setU16(0xA8, 40);
    setU16(0xAA, 65);
    return changed;
}

inline bool BuildDragonFlashAtkRow(const uint8_t* templateAtkRow, const ModConfig& cfg,
                                   uint8_t outRow[kAttackRowSize]) {
    if (!templateAtkRow || !outRow) return false;
    if (templateAtkRow != outRow)
        std::memcpy(outRow, templateAtkRow, kAttackRowSize);
    const uint16_t radius = std::clamp<uint16_t>(cfg.dragonFlashDashHitRadiusCm, 25, 150);
    detail::WriteU16(outRow + 0x38, radius);
    return true;
}

inline void BuildDragonFlashFollowupRows(const ModConfig& cfg,
                                         uint8_t outOnHitRow[kTransRowSize],
                                         uint8_t outMissRow[kTransRowSize]) {
    if (!outOnHitRow || !outMissRow) return;
    const uint16_t slashStart = std::clamp<uint16_t>(cfg.dragonFlashSlashStartFrame, 0, 100);
    const uint32_t w40 = (static_cast<uint32_t>(slashStart) << 16) | 0xFFFFu;

    const auto build = [&](uint8_t* row, uint32_t frames, uint32_t cond, uint32_t blend, uint32_t rowId) {
        const uint32_t words[] = {
            /* 00 */ 0xFFFF0000u | kActionDragonFlashSlashes, 0xFFFFFFFFu, 0xFFFFFFFFu, frames,
            /* 10 */ 0xFFFFFFFFu, 0xFFFFFFFFu, 0x000000FFu, 0x00000000u,
            /* 20 */ cond,        0xFFFFFFFFu, 0x0000FFFFu, 0x00000000u,
            /* 30 */ 0xFFFFFFFFu, 0xFFFFFFFFu, 0xFFFF0000u, 0xFFFFFFFFu,
            /* 40 */ w40,         blend,       0x00000000u, 0x00000000u,
            /* 50 */ 0xFFFFFFFFu, 0x00000000u, 0x00800000u, rowId
        };
        static_assert(sizeof(words) == 0x60);
        std::memset(row, 0, kTransRowSize);
        std::memcpy(row, words, sizeof(words));
    };

    build(outOnHitRow, (62u << 16) | 41u,     kTransCondOnHit, 0x64640004u, 0x1BEE0000u);
    build(outMissRow,  (0x7FFFu << 16) | 60u, 0xFFFFFFFFu,     0x64640006u, 0x1BEF0000u);
}

inline uint16_t BuildDragonFlashDashPtrArray(const uint64_t* origPtrs, uint16_t origCnt,
                                             uint64_t onHitRowPtr, uint64_t missRowPtr,
                                             uint64_t* outPtrs, size_t outCap) {
    const uint64_t added[] = {onHitRowPtr, missRowPtr};
    return detail::InsertRowPtrs(origPtrs, origCnt, 0, added, outPtrs, outCap);
}

inline bool BuildAshinaIchimonjiD20(const uint8_t* srcShadowMoonD20, uint8_t outD20[kD20Size]) {
    if (!srcShadowMoonD20 || !outD20) return false;
    if (srcShadowMoonD20 != outD20) std::memcpy(outD20, srcShadowMoonD20, kD20Size);
    detail::WriteU32(outD20 + 0x0C, 0xFFFF0000u | kActionAshinaIchimonji);
    detail::WriteU32(outD20 + 0xDC, static_cast<uint32_t>(kSkillKeyAshinaIchimonji));
    return true;
}

inline void BuildAshinaHoldYRow(const uint8_t* templateRow, uint8_t outRow[kTransRowSize]) {
    if (!outRow) return;
    if (!templateRow) {
        std::memset(outRow, 0, kTransRowSize);
        detail::WriteU32(outRow + 0x5C, 0x1BCC0000u);
    } else if (templateRow != outRow) {
        std::memcpy(outRow, templateRow, kTransRowSize);
    }

    const uint32_t words[] = {
        /* 00 */ 0xFFFF0000u | kActionAshinaIchimonji, 0xFFFFFFFFu, 0xFFFFFFFFu, 0x7FFF8000u,
        /* 10 */ 0xFFFFFFFFu, 0xFFFFFFFFu, 0x000000FFu, 0x00000000u,
        /* 20 */ 0xFFFFFFFFu, 0xFFFFFFFFu, 0x0000FFFFu, 0x00000000u,
        /* 30 */ 0xFFFFFFFFu, 0xFFFFFFFFu, 0xFFFF0000u, kSkillKeyAshinaIchimonji,
        /* 40 */ 0x0000FFFFu, 0x64640008u, 0x00000000u, 0x00000000u,
        /* 50 */ 0xFFFFFFFFu, 0x00000000u, 0x00800000u
    };
    static_assert(sizeof(words) == 0x5C);
    std::memcpy(outRow, words, sizeof(words));
    std::memset(outRow + 0x60, 0, kTransRowSize - 0x60);
}

inline bool PatchAshinaIchimonjiAtkRows(uint8_t atk0[kAttackRowSize],
                                        uint8_t atk1[kAttackRowSize],
                                        const ModConfig& cfg) {
    if (!atk0 || !atk1) return false;
    const uint16_t hp1 = std::clamp<uint16_t>(cfg.ashinaHit1HpMv, 1, 500);
    const uint16_t ki1 = std::clamp<uint16_t>(cfg.ashinaHit1KiMv, 0, 500);
    const uint16_t hp2 = std::clamp<uint16_t>(cfg.ashinaHit2HpMv, 1, 500);
    const uint16_t ki2 = std::clamp<uint16_t>(cfg.ashinaHit2KiMv, 0, 500);
    detail::WriteU16(atk0 + 0x10, hp1);
    detail::WriteU16(atk0 + 0x12, ki1);
    detail::WriteU16(atk1 + 0x10, hp2);
    detail::WriteU16(atk1 + 0x12, ki2);
    return true;
}

inline bool ComputeBehindTargetTransform(const float targetPos[4], const float targetFwd[4],
                                         const float playerPos[4], float behindDistCm,
                                         float outPos[4], float outRight[4],
                                         float outUp[4], float outFwd[4]) {
    if (!targetPos || !targetFwd || !playerPos || !outPos || !outRight || !outUp || !outFwd)
        return false;
    if (!std::isfinite(behindDistCm) || behindDistCm < 10.0f || behindDistCm > 500.0f)
        return false;
    for (int i = 0; i < 3; ++i) {
        if (!std::isfinite(targetPos[i]) || !std::isfinite(targetFwd[i]) ||
            !std::isfinite(playerPos[i]))
            return false;
    }

    const float dx = targetPos[0] - playerPos[0];
    const float dz = targetPos[2] - playerPos[2];
    if (dx * dx + dz * dz > 2500.0f * 2500.0f)
        return false;

    float fx = targetFwd[0];
    float fz = targetFwd[2];
    float lenSq = fx * fx + fz * fz;
    if (lenSq < 1e-6f) {
        fx = dx;
        fz = dz;
        lenSq = fx * fx + fz * fz;
        if (lenSq < 1e-6f)
            return false;
    }

    const float invLen = 1.0f / std::sqrt(lenSq);
    fx *= invLen;
    fz *= invLen;

    outPos[0] = targetPos[0] - fx * behindDistCm;
    outPos[1] = targetPos[1];
    outPos[2] = targetPos[2] - fz * behindDistCm;
    outPos[3] = 1.0f;

    outRight[0] = fz;
    outRight[1] = 0.0f;
    outRight[2] = -fx;
    outRight[3] = 0.0f;

    outUp[0] = 0.0f;
    outUp[1] = 1.0f;
    outUp[2] = 0.0f;
    outUp[3] = 0.0f;

    outFwd[0] = fx;
    outFwd[1] = 0.0f;
    outFwd[2] = fz;
    outFwd[3] = 0.0f;
    return true;
}

inline constexpr float kActorPi = 3.14159265358979323846f;
inline constexpr float kActorTwoPi = 6.28318530717958647692f;

inline float NormalizeActorYawRad(float yawRad) {
    if (!std::isfinite(yawRad)) return 0.0f;
    float y = std::fmod(yawRad, kActorTwoPi);
    if (y > kActorPi) y -= kActorTwoPi;
    if (y <= -kActorPi) y += kActorTwoPi;
    return y;
}

inline float ComputeActorYawFromForward(const float fwd[4]) {
    if (!fwd || !std::isfinite(fwd[0]) || !std::isfinite(fwd[2])) return 0.0f;
    if (fwd[0] * fwd[0] + fwd[2] * fwd[2] < 1e-12f) return 0.0f;
    return NormalizeActorYawRad(std::atan2(fwd[0], fwd[2]));
}

// Updates authoritative yaw on physComp (charComp + 0x30) and cancels any active
// dash yaw-turn lerp so subsequent physics ticks preserve the post-teleport heading.
inline bool ApplyPhysCompYaw(uint8_t* physComp, float yawRad) {
    if (!physComp || !std::isfinite(yawRad)) return false;
    const float yaw = NormalizeActorYawRad(yawRad);
    detail::WriteF32(physComp + 0xA4, yaw);          // authoritative yaw (physComp::SetYaw)
    detail::WriteF32(physComp + 0x200, yaw);         // saved yaw reloaded by tick update
    detail::WriteF32(physComp + 0xBC, -1.0f);        // cancel active yaw lerp timer
    detail::WriteF32(physComp + 0xC0, kActorTwoPi);  // idle lerp target sentinel (2*pi)
    detail::WriteU32(physComp + 0xC4, 0u);           // clear lerp elapsed counter
    detail::WriteF32(physComp + 0xE4, -1.0f);        // cancel secondary turn timer
    return true;
}

// Reproduces GetCollisionFilter(actorCollisionMode, submode=5 [local player], flag=1).
inline uint64_t ComputePlayerCollisionMask(uint32_t actorCollisionMode) {
    uint64_t baseMask = 0x0040D7ull;
    if (actorCollisionMode == 1u) baseMask = 0x10C0D7ull;
    else if (actorCollisionMode == 2u) baseMask = 0x90C0D7ull;
    return baseMask | (1ull << 16); // local player barrier bit (0x0140D7 / 0x11C0D7 / 0x91C0D7)
}

using RaycastProbeFn = bool (*)(void* userCtx,
                                const float startPos[4],
                                const float endPos[4],
                                float outHitPos[4],
                                float outHitNormal[4]);

// Resolves a collision-safe behind-enemy teleport transform using native world raycasts.
// Pulls back from walls, flanks around blocked backs, snaps to stairs/slopes, rejects cliffs
// and low ceilings, and falls back to staying at playerPos (facing target) if boxed in.
inline bool ResolveSafeBehindTargetTransform(
    const float targetPos[4], const float targetFwd[4],
    const float playerPos[4], float behindDistCm,
    RaycastProbeFn probeFn, void* probeCtx,
    float outPos[4], float outRight[4], float outUp[4], float outFwd[4],
    bool* outTeleported) {
    if (!targetPos || !targetFwd || !playerPos || !outPos || !outRight || !outUp || !outFwd)
        return false;
    if (!std::isfinite(behindDistCm) || behindDistCm < 10.0f || behindDistCm > 500.0f)
        return false;
    for (int i = 0; i < 3; ++i) {
        if (!std::isfinite(targetPos[i]) || !std::isfinite(targetFwd[i]) ||
            !std::isfinite(playerPos[i]))
            return false;
    }

    const float toTargetX = targetPos[0] - playerPos[0];
    const float toTargetZ = targetPos[2] - playerPos[2];
    if (toTargetX * toTargetX + toTargetZ * toTargetZ > 2500.0f * 2500.0f)
        return false;

    if (!probeFn) {
        if (outTeleported) *outTeleported = true;
        return ComputeBehindTargetTransform(targetPos, targetFwd, playerPos, behindDistCm,
                                            outPos, outRight, outUp, outFwd);
    }

    float efx = targetFwd[0];
    float efz = targetFwd[2];
    float eLenSq = efx * efx + efz * efz;
    if (eLenSq < 1e-6f) {
        efx = toTargetX;
        efz = toTargetZ;
        eLenSq = efx * efx + efz * efz;
        if (eLenSq < 1e-6f) return false;
    }
    const float invELen = 1.0f / std::sqrt(eLenSq);
    efx *= invELen;
    efz *= invELen;

    const float baseDirX = -efx;
    const float baseDirZ = -efz;

    constexpr float kCapsuleMarginCm = 60.0f;
    constexpr float kMinClearDistCm = 75.0f;
    constexpr float kShoulderHalfWidthCm = 38.0f;
    constexpr float kLowRayHeightCm = 45.0f;
    constexpr float kHighRayHeightCm = 125.0f;
    constexpr float kGroundRayUpCm = 110.0f;
    constexpr float kGroundRayDownCm = 240.0f;
    constexpr float kMaxStepDeltaYCm = 150.0f;
    constexpr float kMinWalkableNormalY = 0.55f;
    constexpr float kCeilingMinYCm = 30.0f;
    constexpr float kCeilingMaxYCm = 175.0f;
    constexpr float kLocalClearanceCm = 48.0f;

    constexpr float kCandidateAngles[] = {
        0.0f,
        0.52359878f, -0.52359878f,
        1.04719755f, -1.04719755f,
        1.57079633f, -1.57079633f,
        2.26892803f, -2.26892803f
    };
    constexpr float kRayHeights[2] = {kLowRayHeightCm, kHighRayHeightCm};
    constexpr float kLateralOffsets[3] = {0.0f, kShoulderHalfWidthCm, -kShoulderHalfWidthCm};
    constexpr float kLocalDirs[4][2] = {{1.0f, 0.0f}, {-1.0f, 0.0f}, {0.0f, 1.0f}, {0.0f, -1.0f}};

    const auto setBasisFromForward = [&](float fx, float fz) {
        outRight[0] = fz;
        outRight[1] = 0.0f;
        outRight[2] = -fx;
        outRight[3] = 0.0f;
        outUp[0] = 0.0f;
        outUp[1] = 1.0f;
        outUp[2] = 0.0f;
        outUp[3] = 0.0f;
        outFwd[0] = fx;
        outFwd[1] = 0.0f;
        outFwd[2] = fz;
        outFwd[3] = 0.0f;
    };

    const float probeDist = behindDistCm + kCapsuleMarginCm;

    for (float ang : kCandidateAngles) {
        const float ca = std::cos(ang);
        const float sa = std::sin(ang);
        const float dx = baseDirX * ca + baseDirZ * sa;
        const float dz = -baseDirX * sa + baseDirZ * ca;
        const float perpX = dz;
        const float perpZ = -dx;

        // 1. 6-ray horizontal capsule fan sweep from targetPos.
        float allowedDist = behindDistCm;
        for (float h : kRayHeights) {
            alignas(16) const float rayStart[4] = {targetPos[0], targetPos[1] + h, targetPos[2], 1.0f};
            for (float lat : kLateralOffsets) {
                alignas(16) const float rayEnd[4] = {
                    targetPos[0] + dx * probeDist + perpX * lat,
                    targetPos[1] + h,
                    targetPos[2] + dz * probeDist + perpZ * lat,
                    1.0f
                };
                alignas(16) float hitP[4]{}, hitN[4]{};
                if (probeFn(probeCtx, rayStart, rayEnd, hitP, hitN)) {
                    const float proj = (hitP[0] - targetPos[0]) * dx + (hitP[2] - targetPos[2]) * dz;
                    const float safeDist = proj - kCapsuleMarginCm;
                    if (safeDist < allowedDist) allowedDist = safeDist;
                }
            }
        }
        if (allowedDist < kMinClearDistCm) continue;

        const float cx = targetPos[0] + dx * allowedDist;
        const float cz = targetPos[2] + dz * allowedDist;

        // 2. Downward ground snap & anti-cliff check.
        alignas(16) const float gStart[4] = {cx, targetPos[1] + kGroundRayUpCm, cz, 1.0f};
        alignas(16) const float gEnd[4] = {cx, targetPos[1] - kGroundRayDownCm, cz, 1.0f};
        alignas(16) float gHitP[4]{}, gHitN[4]{};
        if (!probeFn(probeCtx, gStart, gEnd, gHitP, gHitN)) continue;
        if (!std::isfinite(gHitP[1]) || !std::isfinite(gHitN[1])) continue;
        if (gHitN[1] < kMinWalkableNormalY) continue;
        if (std::fabs(gHitP[1] - targetPos[1]) > kMaxStepDeltaYCm) continue;
        const float cy = gHitP[1];

        // 3. Upward headroom check (reject low overhangs / inside-geometry boxes).
        alignas(16) const float cStart[4] = {cx, cy + kCeilingMinYCm, cz, 1.0f};
        alignas(16) const float cEnd[4] = {cx, cy + kCeilingMaxYCm, cz, 1.0f};
        alignas(16) float cHitP[4]{}, cHitN[4]{};
        if (probeFn(probeCtx, cStart, cEnd, cHitP, cHitN)) continue;

        // 4. Post-snap line-of-sight from enemy chest to landing chest.
        alignas(16) const float losStart[4] = {targetPos[0], targetPos[1] + 90.0f, targetPos[2], 1.0f};
        alignas(16) const float losEnd[4] = {cx, cy + 90.0f, cz, 1.0f};
        alignas(16) float losHitP[4]{}, losHitN[4]{};
        if (probeFn(probeCtx, losStart, losEnd, losHitP, losHitN)) continue;

        // 5. 4-way local capsule clearance around landing spot.
        bool localBlocked = false;
        alignas(16) const float lStart[4] = {cx, cy + 85.0f, cz, 1.0f};
        for (const auto& ld : kLocalDirs) {
            alignas(16) const float lEnd[4] = {
                cx + ld[0] * kLocalClearanceCm,
                cy + 85.0f,
                cz + ld[1] * kLocalClearanceCm,
                1.0f
            };
            alignas(16) float lHitP[4]{}, lHitN[4]{};
            if (probeFn(probeCtx, lStart, lEnd, lHitP, lHitN)) {
                localBlocked = true;
                break;
            }
        }
        if (localBlocked) continue;

        // Accepted! Face directly from landing spot toward targetPos.
        outPos[0] = cx;
        outPos[1] = cy;
        outPos[2] = cz;
        outPos[3] = 1.0f;

        float fx = targetPos[0] - cx;
        float fz = targetPos[2] - cz;
        const float fLenSq = fx * fx + fz * fz;
        if (fLenSq >= 1e-6f) {
            const float invF = 1.0f / std::sqrt(fLenSq);
            fx *= invF;
            fz *= invF;
        } else {
            fx = efx;
            fz = efz;
        }
        setBasisFromForward(fx, fz);
        if (outTeleported) *outTeleported = true;
        return true;
    }

    // Ultimate anti-stuck fallback: stay at playerPos and face targetPos.
    outPos[0] = playerPos[0];
    outPos[1] = playerPos[1];
    outPos[2] = playerPos[2];
    outPos[3] = 1.0f;

    float fx = toTargetX;
    float fz = toTargetZ;
    const float fLenSq = fx * fx + fz * fz;
    if (fLenSq >= 1e-6f) {
        const float invF = 1.0f / std::sqrt(fLenSq);
        fx *= invF;
        fz *= invF;
    } else {
        fx = efx;
        fz = efz;
    }
    setBasisFromForward(fx, fz);
    if (outTeleported) *outTeleported = false;
    return true;
}

inline void BuildPurpleThunderLBYRow(const uint8_t* templateRow, const ModConfig& cfg,
                                     uint8_t outRow[kTransRowSize]) {
    if (!outRow) return;
    if (!templateRow) {
        std::memset(outRow, 0, kTransRowSize);
        detail::WriteU32(outRow + 0x5C, 0x1BB70000u);
    } else if (templateRow != outRow) {
        std::memcpy(outRow, templateRow, kTransRowSize);
    }
    const uint16_t startFrame = std::clamp<uint16_t>(cfg.purpleThunderSpinStartFrame, 0, 55);
    const uint32_t w40 = (static_cast<uint32_t>(startFrame) << 16) | 0xFFFFu;
    const uint32_t words[] = {
        /* 00 */ 0xFFFF0000u | kActionPurpleThunderSpin, 0xFFFFFFFFu, 0xFFFFFFFFu, 0x7FFF8000u,
        /* 10 */ 0xFFFFFFFFu, 0xFFFFFFFFu, 0x000000FFu, 0x00000000u,
        /* 20 */ 0xFFFFFFFFu, 0xFFFFFFFFu, 0x0000FFFFu, 0x00000000u,
        /* 30 */ 0xFFFFFFFFu, 0xFFFFFFFFu, 0xFFFF0000u, kSkillKeyPurpleThunder,
        /* 40 */ w40,         0x64640006u, 0x00000000u, 0x00000000u,
        /* 50 */ 0xFFFFFFFFu, 0x00000000u, 0x00800000u
    };
    static_assert(sizeof(words) == 0x5C);
    std::memcpy(outRow, words, sizeof(words));
    std::memset(outRow + 0x60, 0, kTransRowSize - 0x60);
}

inline bool BuildPurpleThunderKuniD20(const uint8_t* srcKuniD20, const ModConfig& cfg,
                                      uint8_t outD20[kD20Size]) {
    if (!srcKuniD20 || !outD20) return false;
    if (srcKuniD20 != outD20) std::memcpy(outD20, srcKuniD20, kD20Size);

    // Remap action identity & synthetic TMG clip ID (avoids collision with Katana clip 0x0438).
    detail::WriteU32(outD20 + 0x0C, 0xFFFF0000u | kActionPurpleThunderSpin);
    detail::WriteU32(outD20 + 0x20, kAnimKuniPurpleThunder);

    // Clear enemy AI branch slots at +0x40..+0x9F (16 slots of 6 bytes each).
    for (size_t off = 0x40; off < 0xA0; off += 6) {
        detail::WriteU16(outD20 + off + 0, 0xFFFFu);
        detail::WriteU16(outD20 + off + 2, 0xFFFFu);
        detail::WriteU16(outD20 + off + 4, 0x0000u);
    }

    // Clear all 10 speed-override slots (+0xA0..+0xDC) so vanilla slow-mo recovery (60% at f=220+) never leaks.
    for (size_t off = 0xA0; off < 0xDC; off += 6) {
        detail::WriteU16(outD20 + off + 0, 0xFFFFu);
        detail::WriteU16(outD20 + off + 2, 0u);
        detail::WriteU16(outD20 + off + 4, 0xFFFFu);
    }

    // Pack ordered speed segments:
    //  1) Pre-slash windup (startF..58)
    //  2) Post-slash to falling-lightning charge windup (98..205)
    //  3) Post-detonation recovery (220..65535 -> 130% instead of vanilla 60% slow-mo)
    size_t spdOff = 0xA0;
    const uint16_t startF = std::clamp<uint16_t>(cfg.purpleThunderSpinStartFrame, 0, 55);
    const uint16_t spinSpeed = std::clamp<uint16_t>(cfg.purpleThunderSpinSpeedPct, 100, 500);
    if (spinSpeed > 100u && startF < 58u) {
        detail::WriteU16(outD20 + spdOff + 0, spinSpeed);
        detail::WriteU16(outD20 + spdOff + 2, startF);
        detail::WriteU16(outD20 + spdOff + 4, 58u);
        spdOff += 6;
    }
    const uint16_t boltWindupSpeed =
        std::clamp<uint16_t>(cfg.purpleThunderLightningWindupSpeedPct, 100, 500);
    if (boltWindupSpeed > 100u) {
        detail::WriteU16(outD20 + spdOff + 0, boltWindupSpeed);
        detail::WriteU16(outD20 + spdOff + 2, 98u);
        detail::WriteU16(outD20 + spdOff + 4, 205u);
        spdOff += 6;
    }
    if (spdOff <= 0xD6) {
        detail::WriteU16(outD20 + spdOff + 0, 130u);
        detail::WriteU16(outD20 + spdOff + 2, 220u);
        detail::WriteU16(outD20 + spdOff + 4, 0xFFFFu);
    }

    // Player Active Skill key (Takumi red-number damage & Active Skill Damage %).
    detail::WriteU32(outD20 + 0xDC, static_cast<uint32_t>(kSkillKeyPurpleThunder));
    // Player Idle return instead of enemy 0x4E22.
    detail::WriteU16(outD20 + 0xE0, 0x0002u);
    // Player Ki Pulse timing right after the frame 211..231 falling lightning detonation.
    detail::WriteU16(outD20 + 0xE8, 232u);
    detail::WriteU16(outD20 + 0xEA, 248u);
    detail::WriteU16(outD20 + 0xEE, 228u);
    detail::WriteU16(outD20 + 0x120, 232u);
    detail::WriteU16(outD20 + 0x124, 0xFF28u);
    return true;
}

inline bool BuildPurpleThunderKuniAtkRows(
    const uint8_t* srcSoumakiAtk0, const ModConfig& cfg,
    uint8_t outRows[kPurpleThunderKuniAtkCount][kAttackRowSize]) {
    if (!srcSoumakiAtk0 || !outRows) return false;

    const uint16_t boltHpMv = std::clamp<uint16_t>(cfg.purpleThunderBoltHpMv, 10, 150);
    const uint16_t boltKiMv = std::clamp<uint16_t>(cfg.purpleThunderBoltKiMv, 0, 100);
    const long radiusCmL = std::lround(
        std::clamp(cfg.purpleThunderLightningRadiusMeters, 3.0f, 12.0f) * 100.0f);
    const uint16_t outerRadiusCm = static_cast<uint16_t>(std::clamp(radiusCmL, 300L, 1200L));

    struct HitSpec {
        uint16_t startFrame;
        uint16_t hpMv;
        uint16_t kiMv;
        uint16_t radiusCm;
        uint16_t heightCm;
    };
    const HitSpec specs[kPurpleThunderKuniAtkCount] = {
        {60u,  32u,      16u,      240u,          180u}, // Slash 1 (f=60)
        {73u,  32u,      16u,      240u,          180u}, // Slash 2 (f=73)
        {93u,  36u,      18u,      260u,          180u}, // Slash 3 (f=93)
        {211u, 40u,      24u,      300u,          260u}, // Inner purple lightning blast (f=211)
        {215u, boltHpMv, boltKiMv, outerRadiusCm, 320u}  // Outer falling purple lightning storm (f=215)
    };

    for (size_t i = 0; i < kPurpleThunderKuniAtkCount; ++i) {
        uint8_t* dst = outRows[i];
        std::memcpy(dst, srcSoumakiAtk0, kAttackRowSize);
        const uint16_t flags = detail::ReadField<uint16_t>(dst + 0x04);
        detail::WriteU16(dst + 0x04, static_cast<uint16_t>(flags | 0x0040u));
        detail::WriteU16(dst + 0x08, specs[i].startFrame);
        detail::WriteU16(dst + 0x0A, 0xFFFFu);
        detail::WriteU16(dst + 0x10, specs[i].hpMv);
        detail::WriteU16(dst + 0x12, specs[i].kiMv);
        detail::WriteU16(dst + 0x20, 0xFF02u); // Lightning element
        detail::WriteU16(dst + 0x38, specs[i].radiusCm);
        detail::WriteU16(dst + 0x3A, specs[i].heightCm);
        detail::WriteU16(dst + 0x88, 0x000Du);
        detail::WriteU16(dst + 0x92, 0x00FFu);
        detail::WriteU16(dst + 0x94, 0x0401u);
    }
    return true;
}

inline uint16_t BuildPurpleThunderKuniTransitions(
    const uint64_t* srcSoumakiTrPtrs, uint16_t srcTrCnt,
    uint8_t outRows[][kTransRowSize], uint64_t* outPtrs, size_t outCap) {
    if (!outRows || !outPtrs || (srcTrCnt && !srcSoumakiTrPtrs)) return 0;
    size_t outCnt = 0;
    for (uint16_t i = 0; i < srcTrCnt && outCnt < outCap; ++i) {
        const uint64_t ptr = srcSoumakiTrPtrs[i];
        if (!ptr) continue;
        uint8_t* dst = outRows[outCnt];
        std::memcpy(dst, reinterpret_cast<const uint8_t*>(ptr), kTransRowSize);
        const int16_t fLo = detail::ReadField<int16_t>(dst + 0x0C);
        const int16_t fHi = detail::ReadField<int16_t>(dst + 0x0E);
        if (fLo > 0) {
            const int32_t shiftedLo = std::min<int32_t>(static_cast<int32_t>(fLo) + 72, 32767);
            detail::WriteU16(dst + 0x0C, static_cast<uint16_t>(shiftedLo));
            if (fHi > 0 && fHi < 0x7FFF) {
                const int32_t shiftedHi = std::min<int32_t>(static_cast<int32_t>(fHi) + 72, 32767);
                detail::WriteU16(dst + 0x0E, static_cast<uint16_t>(shiftedHi));
            }
        }
        outPtrs[outCnt] = reinterpret_cast<uint64_t>(dst);
        ++outCnt;
    }
    return static_cast<uint16_t>(outCnt);
}

inline void BuildSawagiriLBYRow(const uint8_t* templateRow, uint8_t outRow[kTransRowSize]) {
    if (!outRow) return;
    if (!templateRow) {
        std::memset(outRow, 0, kTransRowSize);
        detail::WriteU32(outRow + 0x5C, 0x1BB70000u);
    } else if (templateRow != outRow) {
        std::memcpy(outRow, templateRow, kTransRowSize);
    }
    const uint32_t words[] = {
        /* 00 */ 0xFFFF0000u | kActionSawagiriDash, 0xFFFFFFFFu, 0xFFFFFFFFu, 0x7FFF8000u,
        /* 10 */ 0xFFFFFFFFu, 0xFFFFFFFFu, 0x000000FFu, 0x00000000u,
        /* 20 */ 0xFFFFFFFFu, 0xFFFFFFFFu, 0x0000FFFFu, 0x00000000u,
        /* 30 */ 0xFFFFFFFFu, 0xFFFFFFFFu, 0xFFFF0000u, kSkillKeySawagiriDash,
        /* 40 */ 0x0000FFFFu, 0x64640008u, 0x00000000u, 0x00000000u,
        /* 50 */ 0xFFFFFFFFu, 0x00000000u, 0x00800000u
    };
    static_assert(sizeof(words) == 0x5C);
    std::memcpy(outRow, words, sizeof(words));
    std::memset(outRow + 0x60, 0, kTransRowSize - 0x60);
}

inline bool BuildSawagiriDashD20(const uint8_t* src16bcD20, const ModConfig& cfg,
                                 uint8_t outD20[kD20Size]) {
    if (!src16bcD20 || !outD20) return false;
    if (src16bcD20 != outD20) std::memcpy(outD20, src16bcD20, kD20Size);

    detail::WriteU32(outD20 + 0x0C, 0xFFFF0000u | kActionSawagiriDash);
    detail::WriteU32(outD20 + 0x10, 0x00000905u);
    detail::WriteU32(outD20 + 0x18, 0x194C0200u);
    detail::WriteU32(outD20 + 0x1C, 0x00000200u);
    detail::WriteU32(outD20 + 0x110, 0x80000400u);
    detail::WriteU32(outD20 + 0x114, 0x00000101u);
    detail::WriteU32(outD20 + 0xDC, static_cast<uint32_t>(kSkillKeySawagiriDash));
    detail::WriteU16(outD20 + 0xE0, 0x0002u);
    detail::WriteU32(outD20 + 0xE4, 0x00010001u); // Clear 0x1525D victim-sync lock

    // Ki Pulse & cancel timings for clean whiff exit
    detail::WriteU16(outD20 + 0xE8, 32u);
    detail::WriteU16(outD20 + 0xEA, 44u);
    detail::WriteU16(outD20 + 0xEE, 28u);
    detail::WriteU16(outD20 + 0x120, 32u);
    detail::WriteU16(outD20 + 0x124, 0xFF28u);

    // Preserve dash tracking/displacement (0x0036, 0x0090) and standard flags (0x2711, 0x2758);
    // clear late-frame re-sheathe & grapple-release states (0x008F, 0x0091, 0x0092, 0x272A, 0x2738).
    for (size_t off = 0x40; off < 0xA0; off += 6) {
        const uint16_t code = detail::ReadField<uint16_t>(outD20 + off);
        if (code != 0x0036u && code != 0x0090u && code != 0x2711u && code != 0x2758u) {
            detail::WriteU16(outD20 + off + 0, 0xFFFFu);
            detail::WriteU16(outD20 + off + 2, 0xFFFFu);
            detail::WriteU16(outD20 + off + 4, 0x0000u);
        }
    }

    // Clear all 10 speed slots and apply configurable forward dash speed for f=0..34.
    for (size_t off = 0xA0; off < 0xDC; off += 6) {
        detail::WriteU16(outD20 + off + 0, 0xFFFFu);
        detail::WriteU16(outD20 + off + 2, 0u);
        detail::WriteU16(outD20 + off + 4, 0xFFFFu);
    }
    const uint16_t dashSpd = std::clamp<uint16_t>(cfg.sawagiriDashSpeedPct, 80, 300);
    if (dashSpd != 100u) {
        detail::WriteU16(outD20 + 0xA0, dashSpd);
        detail::WriteU16(outD20 + 0xA2, 0u);
        detail::WriteU16(outD20 + 0xA4, 34u);
    }
    return true;
}

inline bool BuildSawagiriDashAtkRows(const uint8_t* srcProbeAtk0, const uint8_t* srcProbeAtk1,
                                     const uint8_t* srcSoumakiAtk0, const ModConfig& cfg,
                                     uint8_t outRows[3][kAttackRowSize]) {
    if (!srcProbeAtk0 || !srcProbeAtk1 || !srcSoumakiAtk0 || !outRows) return false;
    const uint16_t rad = std::clamp<uint16_t>(cfg.sawagiriHitRadiusCm, 50, 200);
    const uint16_t dashHp = std::clamp<uint16_t>(cfg.sawagiriDashHpMv, 0, 150);
    const uint16_t dashKi = std::clamp<uint16_t>(cfg.sawagiriDashKiMv, 0, 100);

    // ATK[0..1]: Genuine 0x63E6 Sawagiri control probes (+0x4C=0x1029 / 0x0089), active f=2..26.
    // Preserve original +0x04/+0x06 flags verbatim so vanilla grapple acceptance runs unmodified.
    const uint8_t* probes[2] = {srcProbeAtk0, srcProbeAtk1};
    for (size_t i = 0; i < 2; ++i) {
        uint8_t* dst = outRows[i];
        std::memcpy(dst, probes[i], kAttackRowSize);
        detail::WriteU16(dst + 0x08, 2u);
        detail::WriteU16(dst + 0x0A, 0xFFFFu);
        detail::WriteU16(dst + 0x0C, 24u);
        detail::WriteU16(dst + 0x10, 0u);
        detail::WriteU16(dst + 0x12, 0u);
        detail::WriteU16(dst + 0x38, rad);
    }

    // ATK[2]: Normal spatial dash slash staggered by 2f (f=4..26) so controllable humanoids
    // trigger Priority-0 control cleanly first while yokai/hyper-armor Bosses take normal damage
    // and trigger Priority-1 hit-confirm re-sheathe without artificial stun.
    uint8_t* slash = outRows[2];
    std::memcpy(slash, srcSoumakiAtk0, kAttackRowSize);
    detail::WriteU16(slash + 0x00, 0x0008u);
    const uint16_t sfl = detail::ReadField<uint16_t>(slash + 0x04);
    detail::WriteU16(slash + 0x04, static_cast<uint16_t>(sfl | 0x0040u));
    detail::WriteU16(slash + 0x08, 4u);
    detail::WriteU16(slash + 0x0A, 0xFFFFu);
    detail::WriteU16(slash + 0x0C, 22u);
    detail::WriteU16(slash + 0x10, dashHp);
    detail::WriteU16(slash + 0x12, dashKi);
    detail::WriteU16(slash + 0x20, 0xFFFFu);
    detail::WriteU16(slash + 0x38, rad);
    detail::WriteU16(slash + 0x3A, 120u);
    detail::WriteU16(slash + 0x4C, 0u);
    detail::WriteU16(slash + 0x88, 0x000Du);
    detail::WriteU16(slash + 0x92, 0x00FFu);
    detail::WriteU16(slash + 0x94, 0x0401u);
    detail::WriteU32(slash + 0xA4, 0xFFFF0200u);
    return true;
}

inline uint16_t BuildSawagiriDashTransitions(
    const uint64_t* src16bcTrPtrs, uint16_t srcTrCnt,
    uint8_t outCtrlRow[kTransRowSize], uint8_t outHitRow[kTransRowSize],
    uint8_t outMissRow[kTransRowSize], uint64_t* outPtrs, size_t outCap) {
    if (!outCtrlRow || !outHitRow || !outMissRow || !outPtrs || outCap < 3u ||
        (srcTrCnt && !src16bcTrPtrs)) {
        return 0;
    }

    const auto buildRow = [](uint8_t* row, uint32_t dstAct, uint32_t frames,
                             uint32_t cond0, uint16_t startF, uint32_t w44, uint32_t rowId) {
        const uint32_t w40 = (static_cast<uint32_t>(startF) << 16) | 0xFFFFu;
        const uint32_t words[] = {
            /* 00 */ 0xFFFF0000u | dstAct, 0xFFFFFFFFu, 0xFFFFFFFFu, frames,
            /* 10 */ 0xFFFFFFFFu, 0xFFFFFFFFu, 0x000000FFu, 0x00000000u,
            /* 20 */ cond0,       0xFFFFFFFFu, 0x0000FFFFu, 0x00000000u,
            /* 30 */ 0xFFFFFFFFu, 0xFFFFFFFFu, 0xFFFF0000u, 0xFFFFFFFFu,
            /* 40 */ w40,         w44,         0x00000000u, 0x00000000u,
            /* 50 */ 0xFFFFFFFFu, 0x00000000u, 0x00800000u, rowId
        };
        static_assert(sizeof(words) == 0x60);
        std::memset(row, 0, kTransRowSize);
        std::memcpy(row, words, sizeof(words));
    };

    // Priority 0: Controllable humanoid/weapon-yokai hit -> real vanilla 0x16BC (forces victim 0x16BD!)
    buildRow(outCtrlRow, kActionSawagiriSlashSrc, (34u << 16) | 2u,
             kTransCondSawagiriControl, 0u, 0x6464FF00u, 0x1BF10000u);
    // Priority 1: Non-controlled enemy hit -> delayed spatial twin cut + stylish re-sheathe
    buildRow(outHitRow, kActionSawagiriSheathe, (36u << 16) | 28u,
             kTransCondSawagiriHit, 50u, 0x64640006u, 0x1BF20000u);
    // Priority 2: Whiff (missed all enemies) -> instant stance idle exit, NO re-sheathe
    buildRow(outMissRow, 0x0002u, (0x7FFFu << 16) | 34u,
             0xFFFFFFFFu, 0u, 0x64640004u, 0x1BF30000u);

    size_t outCnt = 0;
    outPtrs[outCnt++] = reinterpret_cast<uint64_t>(outCtrlRow);
    outPtrs[outCnt++] = reinterpret_cast<uint64_t>(outHitRow);
    outPtrs[outCnt++] = reinterpret_cast<uint64_t>(outMissRow);

    for (uint16_t i = 0; i < srcTrCnt && outCnt < outCap; ++i) {
        const uint64_t ptr = src16bcTrPtrs[i];
        if (!ptr) continue;
        const auto* row = reinterpret_cast<const uint8_t*>(ptr);
        const uint16_t dst = static_cast<uint16_t>(detail::ReadField<uint32_t>(row) & 0xFFFFu);
        const int16_t fLo = detail::ReadField<int16_t>(row + 0x0C);
        if (dst == kActionSawagiriReSheathe || fLo > 0) continue;
        outPtrs[outCnt++] = ptr;
    }
    return static_cast<uint16_t>(outCnt);
}

inline bool BuildSawagiriSheatheD20(const uint8_t* src16bcD20, uint8_t outD20[kD20Size]) {
    if (!src16bcD20 || !outD20) return false;
    if (src16bcD20 != outD20) std::memcpy(outD20, src16bcD20, kD20Size);

    detail::WriteU32(outD20 + 0x0C, 0xFFFF0000u | kActionSawagiriSheathe);
    detail::WriteU32(outD20 + 0x10, 0x00000905u);
    detail::WriteU32(outD20 + 0x18, 0x594C0200u);
    detail::WriteU32(outD20 + 0x1C, 0x00000200u);
    detail::WriteU32(outD20 + 0x110, 0x80000400u);
    detail::WriteU32(outD20 + 0x114, 0x00000101u);
    detail::WriteU32(outD20 + 0xDC, static_cast<uint32_t>(kSkillKeySawagiriDash));
    detail::WriteU16(outD20 + 0xE0, 0x0002u);
    detail::WriteU32(outD20 + 0xE4, 0x00010001u);

    for (size_t off = 0x40; off < 0xA0; off += 6) {
        if (detail::ReadField<uint16_t>(outD20 + off) == 0x272Au) {
            detail::WriteU16(outD20 + off + 0, 0xFFFFu);
            detail::WriteU16(outD20 + off + 2, 0xFFFFu);
            detail::WriteU16(outD20 + off + 4, 0x0000u);
        }
    }
    return true;
}

inline bool BuildSawagiriSheatheAtkRows(const uint8_t* srcSoumakiAtk0, const ModConfig& cfg,
                                        uint8_t outRows[2][kAttackRowSize]) {
    if (!srcSoumakiAtk0 || !outRows) return false;
    const uint16_t frames[2] = {94u, 98u};
    const uint16_t durs[2] = {3u, 4u};
    const uint16_t w06s[2] = {0x0000u, 0x0002u};
    const uint32_t hitGroups[2] = {0xFFFF0000u, 0xFFFF0100u};
    const uint16_t rad = std::clamp<uint16_t>(cfg.sawagiriFinishRadiusCm, 250, 1200);
    const uint16_t hps[2] = {
        std::clamp<uint16_t>(cfg.sawagiriFinish1HpMv, 1, 200),
        std::clamp<uint16_t>(cfg.sawagiriFinish2HpMv, 1, 200)
    };
    const uint16_t kis[2] = {
        std::clamp<uint16_t>(cfg.sawagiriFinish1KiMv, 0, 150),
        std::clamp<uint16_t>(cfg.sawagiriFinish2KiMv, 0, 150)
    };
    for (size_t i = 0; i < 2; ++i) {
        uint8_t* dst = outRows[i];
        std::memcpy(dst, srcSoumakiAtk0, kAttackRowSize);
        detail::WriteU16(dst + 0x00, 0x0008u);
        const uint16_t fl = detail::ReadField<uint16_t>(dst + 0x04);
        detail::WriteU16(dst + 0x04, static_cast<uint16_t>(fl | 0x0040u));
        detail::WriteU16(dst + 0x06, w06s[i]);
        detail::WriteU16(dst + 0x08, frames[i]);
        detail::WriteU16(dst + 0x0A, 0xFFFFu);
        detail::WriteU16(dst + 0x0C, durs[i]);
        detail::WriteU16(dst + 0x10, hps[i]);
        detail::WriteU16(dst + 0x12, kis[i]);
        detail::WriteU16(dst + 0x20, 0xFFFFu);
        detail::WriteU16(dst + 0x38, rad);
        detail::WriteU16(dst + 0x3A, 260u);
        detail::WriteU16(dst + 0x4C, 0u);
        detail::WriteU16(dst + 0x88, 0x000Du);
        detail::WriteU16(dst + 0x92, 0x00FFu);
        detail::WriteU16(dst + 0x94, 0x0401u);
        detail::WriteU32(dst + 0xA4, hitGroups[i]);
    }
    return true;
}

} // namespace katana_mod
