#pragma once

#include <array>
#include <string>
#include <vector>

namespace bss
{
struct IniConfig
{
    std::array<float, 4> vibrators{0.70f, 0.30f, 0.25f, 0.50f};
    std::array<float, 6> zoneCaps{0.25f, 0.25f, 0.18f, 0.16f, 0.08f, 0.08f};
    float totalSensitivityCap{2.00f};
    float gearPlugVaginal{0.10f};
    float gearInflatableVagBase{0.04f};
    float gearInflatableVagPerLevel{0.032f};
    float gearPiercingVaginal{0.10f};
    float gearPiercingNipple{0.07f};
    float gearClamps{0.09f};
    float gearPlugAnal{0.07f};
    float gearInflatableAnalBase{0.03f};
    float gearInflatableAnalPerLevel{0.02f};
    float gearGag{0.05f};
    float gearGagLarge{0.07f};
    float gearBlindfold{0.06f};
    float gearBlindfoldHood{0.08f};
    float arousalBaseFactor{0.60f};
    float arousalScaleFactor{0.004f};
    float edgeBounceDuration{1.5f};
    float edgeBounceFloor{80.0f};
    float edgeRandomChance{0.75f};
    float shockCooldown{2.0f};
    float shockPunishLight{-20.0f};
    float shockPunishHeavy{-40.0f};
    float shockOnFullDelta{-50.0f};
    float electroStimLight{10.0f};
    float electroStimHeavy{15.0f};
    float deferredMaxSeconds{15.0f};
    float suppressedOrgasmStaminaCost{100.0f};
    float resistMoanInterval{4.0f};
    float minStaminaChanceFactor{0.25f};
    float orgasmPenaltyPerPercent{0.005f};
    float orgasmAnimPenaltyMult{0.50f};
    float lockpickStaminaDivisor{6.0f};
    int equipmentScanIntervalMs{250};
    float hudUpdateEpsilon{0.002f};
    std::vector<std::string> hiddenMenus{
        "Main Menu", "Loading Menu", "Journal Menu", "TweenMenu", "InventoryMenu", "MagicMenu",
        "MapMenu", "StatsMenu", "ContainerMenu", "BarterMenu", "GiftMenu", "Book Menu",
        "Sleep/Wait Menu", "Crafting Menu", "Training Menu", "RaceSex Menu", "Dialogue Menu", "Lockpicking Menu",
    };
    std::string status{"Defaults (INI not loaded)"};

    float maxVibratorMultiplier() const;
};

// Read while holding the existing core lock.
extern IniConfig ini;
bool readIniConfig();
} // namespace bss
