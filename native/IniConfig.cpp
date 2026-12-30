#include "Core.h"
#include "IniFile.h"
#include <numeric>

namespace bss
{
IniConfig ini;

float IniConfig::maxVibratorMultiplier() const
{
    return std::accumulate(vibrators.begin(), vibrators.end(), 0.f);
}

bool readIniConfig()
{
    IniConfig next;
    modini::File file("Data/SKSE/Plugins/DeviousMechanics.ini");
    next.vibrators[0] = file.number("Vibrators", "fPlugVaginalMult", next.vibrators[0], 0.0f, 3.0f);
    next.vibrators[3] = file.number("Vibrators", "fPiercingVaginalMult", next.vibrators[3], 0.0f, 3.0f);
    next.vibrators[1] = file.number("Vibrators", "fPlugAnalMult", next.vibrators[1], 0.0f, 3.0f);
    next.vibrators[2] = file.number("Vibrators", "fPiercingNippleMult", next.vibrators[2], 0.0f, 3.0f);
    next.totalSensitivityCap = file.number("Sensitivity", "fTotalSensitivityCap", next.totalSensitivityCap, 1.0f, 5.0f);
    next.zoneCaps[0] = file.number("Sensitivity", "fZoneCapVaginal", next.zoneCaps[0], 0.0f, 1.0f);
    next.zoneCaps[1] = file.number("Sensitivity", "fZoneCapGenital", next.zoneCaps[1], 0.0f, 1.0f);
    next.zoneCaps[2] = file.number("Sensitivity", "fZoneCapBreast", next.zoneCaps[2], 0.0f, 1.0f);
    next.zoneCaps[3] = file.number("Sensitivity", "fZoneCapAnal", next.zoneCaps[3], 0.0f, 1.0f);
    next.zoneCaps[4] = file.number("Sensitivity", "fZoneCapMouth", next.zoneCaps[4], 0.0f, 1.0f);
    next.zoneCaps[5] = file.number("Sensitivity", "fZoneCapEye", next.zoneCaps[5], 0.0f, 1.0f);
    next.gearPlugVaginal = file.number("Sensitivity", "fGearPlugVaginal", next.gearPlugVaginal, 0.0f, 1.0f);
    next.gearInflatableVagBase = file.number("Sensitivity", "fGearInflatableVagBase", next.gearInflatableVagBase, 0.0f, 1.0f);
    next.gearInflatableVagPerLevel = file.number("Sensitivity", "fGearInflatableVagPerLevel", next.gearInflatableVagPerLevel, 0.0f, 1.0f);
    next.gearPiercingVaginal = file.number("Sensitivity", "fGearPiercingVaginal", next.gearPiercingVaginal, 0.0f, 1.0f);
    next.gearPiercingNipple = file.number("Sensitivity", "fGearPiercingNipple", next.gearPiercingNipple, 0.0f, 1.0f);
    next.gearClamps = file.number("Sensitivity", "fGearClamps", next.gearClamps, 0.0f, 1.0f);
    next.gearPlugAnal = file.number("Sensitivity", "fGearPlugAnal", next.gearPlugAnal, 0.0f, 1.0f);
    next.gearInflatableAnalBase = file.number("Sensitivity", "fGearInflatableAnalBase", next.gearInflatableAnalBase, 0.0f, 1.0f);
    next.gearInflatableAnalPerLevel = file.number("Sensitivity", "fGearInflatableAnalPerLevel", next.gearInflatableAnalPerLevel, 0.0f, 1.0f);
    next.gearGag = file.number("Sensitivity", "fGearGag", next.gearGag, 0.0f, 1.0f);
    next.gearGagLarge = file.number("Sensitivity", "fGearGagLarge", next.gearGagLarge, 0.0f, 1.0f);
    next.gearBlindfold = file.number("Sensitivity", "fGearBlindfold", next.gearBlindfold, 0.0f, 1.0f);
    next.gearBlindfoldHood = file.number("Sensitivity", "fGearBlindfoldHood", next.gearBlindfoldHood, 0.0f, 1.0f);
    next.arousalBaseFactor = file.number("Orgasm", "fArousalBaseFactor", next.arousalBaseFactor, 0.0f, 5.0f);
    next.arousalScaleFactor = file.number("Orgasm", "fArousalScaleFactor", next.arousalScaleFactor, 0.0f, 0.05f);
    next.edgeBounceDuration = file.number("Orgasm", "fEdgeBounceDuration", next.edgeBounceDuration, 0.05f, 30.0f);
    next.edgeBounceFloor = file.number("Orgasm", "fEdgeBounceFloor", next.edgeBounceFloor, 0.0f, 99.9f);
    next.edgeRandomChance = file.number("Orgasm", "fEdgeRandomChance", next.edgeRandomChance, 0.0f, 1.0f);
    next.shockCooldown = file.number("Orgasm", "fShockCooldown", next.shockCooldown, 0.0f, 120.0f);
    next.shockPunishLight = file.number("Orgasm", "fShockPunishLight", next.shockPunishLight, -100.0f, 0.0f);
    next.shockPunishHeavy = file.number("Orgasm", "fShockPunishHeavy", next.shockPunishHeavy, -100.0f, 0.0f);
    next.shockOnFullDelta = file.number("Orgasm", "fShockOnFullDelta", next.shockOnFullDelta, -100.0f, -0.1f);
    next.electroStimLight = file.number("Orgasm", "fElectroStimLight", next.electroStimLight, 0.0f, 100.0f);
    next.electroStimHeavy = file.number("Orgasm", "fElectroStimHeavy", next.electroStimHeavy, 0.0f, 100.0f);
    next.deferredMaxSeconds = file.number("Orgasm", "fDeferredMaxSeconds", next.deferredMaxSeconds, 0.1f, 120.0f);
    next.suppressedOrgasmStaminaCost = file.number("Orgasm", "fSuppressedOrgasmStaminaCost", next.suppressedOrgasmStaminaCost, 0.0f, 1000.0f);
    next.resistMoanInterval = file.number("Orgasm", "fResistMoanInterval", next.resistMoanInterval, 0.1f, 120.0f);
    next.minStaminaChanceFactor = file.number("Struggle", "fMinStaminaChanceFactor", next.minStaminaChanceFactor, 0.05f, 1.0f);
    next.orgasmPenaltyPerPercent = file.number("Struggle", "fOrgasmPenaltyPerPercent", next.orgasmPenaltyPerPercent, 0.0f, 0.0095f);
    next.orgasmAnimPenaltyMult = file.number("Struggle", "fOrgasmAnimPenaltyMult", next.orgasmAnimPenaltyMult, 0.1f, 1.0f);
    next.lockpickStaminaDivisor = file.number("Struggle", "fLockpickStaminaDivisor", next.lockpickStaminaDivisor, 1.0f, 30.0f);
    next.equipmentScanIntervalMs = file.number("HUD", "iEquipmentScanIntervalMs", next.equipmentScanIntervalMs, 100, 2000);
    next.hudUpdateEpsilon = file.number("HUD", "fHudUpdateEpsilon", next.hudUpdateEpsilon, 0.0f, 1.0f);
    if (file.loaded())
    {
        std::vector<std::string> menus;
        if (const auto *raw = file.find("HUD", "sHiddenMenus"))
        {
            std::string_view remaining(*raw);
            while (!remaining.empty())
            {
                const auto comma = remaining.find(',');
                const auto menu = modini::trim(remaining.substr(0, comma));
                if (!menu.empty())
                    menus.emplace_back(menu);
                if (comma == remaining.npos)
                    break;
                remaining.remove_prefix(comma + 1);
            }
        }
        if (menus.empty())
            modini::File::warnDefault("HUD", "sHiddenMenus");
        else
        {
            next.hiddenMenus = std::move(menus);
            file.accept();
        }
    }
    next.status = file.status();
    std::lock_guard guard(lock);
    std::swap(ini, next);
    meter.nextScan = partner.stats.nextScan = {};
    meter.fallbackMult = std::min(meter.fallbackMult, ini.maxVibratorMultiplier());
    markHudLayoutDirty();
    return file.loaded();
}
} // namespace bss
