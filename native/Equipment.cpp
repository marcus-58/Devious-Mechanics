#include "Core.h"

namespace bss
{
void refreshEquipmentStats(RE::PlayerCharacter *player)
{
    auto now = Clock::now();
    if (now < meter.nextScan || !meter.keywordsReady)
        return;
    meter.nextScan = now + std::chrono::milliseconds(ini.equipmentScanIntervalMs);
    meter.worn.fill(false);
    std::array<RE::BGSKeyword *, KeywordCount> keywords{};
    for (size_t i = 0; i < KeywordCount; ++i)
        if (meter.keywordIDs[i])
            keywords[i] = RE::TESForm::LookupByID<RE::BGSKeyword>(meter.keywordIDs[i]);

    std::array<bool, 4> vibrators{};
    auto inventory = player->GetInventory([](RE::TESBoundObject &item) { return item.IsArmor(); });
    for (auto &[item, entry] : inventory)
    {
        if (entry.first <= 0 || !entry.second || !entry.second->IsWorn())
            continue;
        auto armor = item->As<RE::TESObjectARMO>();
        std::array<bool, VibratingVeryStrong> slots{};
        for (size_t i = 0; i < slots.size(); ++i)
        {
            slots[i] = keywords[i] && armor->HasKeyword(keywords[i]);
            meter.worn[i] |= slots[i];
        }
        auto vibrates = [&](auto *form) {
            for (size_t i = VibratingVeryStrong; i < KeywordCount; ++i)
                if (keywords[i] && form->HasKeyword(keywords[i]))
                    return true;
            return false;
        };
        bool capable = vibrates(armor);
        if (!capable && armor->formEnchanting)
            for (auto effect : armor->formEnchanting->effects)
                if (effect && effect->baseEffect && vibrates(effect->baseEffect))
                {
                    capable = true;
                    break;
                }
        if (capable)
            for (size_t i = 0; i < vibrators.size(); ++i)
                vibrators[i] |= slots[i];
    }
    meter.vibratorMult = 0.f;
    for (size_t i = 0; i < vibrators.size(); ++i)
        if (vibrators[i])
            meter.vibratorMult += ini.vibrators[i];
}

float gearSensitivity(int zone)
{
    const auto &w = meter.worn;
    switch (zone)
    {
    case 0: return w[InflatablePlugVaginal] ? ini.gearInflatableVagBase + ini.gearInflatableVagPerLevel * meter.vaginalInflation : (w[PlugVaginal] ? ini.gearPlugVaginal : 0.f);
    case 1: return w[PiercingsVaginal] ? ini.gearPiercingVaginal : 0.f;
    case 2: return w[Clamps] ? ini.gearClamps : (w[PiercingsNipple] ? ini.gearPiercingNipple : 0.f);
    case 3: return w[InflatablePlugAnal] ? ini.gearInflatableAnalBase + ini.gearInflatableAnalPerLevel * meter.analInflation : (w[PlugAnal] ? ini.gearPlugAnal : 0.f);
    case 4: return w[GagLarge] || w[GagPanel] ? ini.gearGagLarge : (w[Gag] ? ini.gearGag : 0.f);
    case 5: return w[Blindfold] ? (w[Hood] ? ini.gearBlindfoldHood : ini.gearBlindfold) : 0.f;
    default: return 0.f;
    }
}

float zoneSensitivity(int zone)
{
    if (zone < 0 || static_cast<size_t>(zone) >= ini.zoneCaps.size())
        return 0.f;
    return std::min(ini.zoneCaps[zone], gearSensitivity(zone) + meter.interactSensitivity[zone]);
}

float sensitivity()
{
    float total = 1.f;
    for (int zone = 0; zone < static_cast<int>(ini.zoneCaps.size()); ++zone)
        total += zoneSensitivity(zone);
    return std::min(total, ini.totalSensitivityCap);
}
} // namespace bss
