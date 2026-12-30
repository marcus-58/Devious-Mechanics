#include "Core.h"

namespace bss
{
void refreshEquipmentStats(RE::Actor *player, Meter &state)
{
    auto now = Clock::now();
    if (now < state.nextScan || !state.keywordsReady)
        return;
    state.nextScan = now + std::chrono::milliseconds(ini.equipmentScanIntervalMs);
    state.worn.fill(false);
    state.sources = 0;
    state.equipmentLimited = false;
    auto edge = RE::TESForm::LookupByID<RE::BGSKeyword>(state.edgeOnly);
    auto shock = RE::TESForm::LookupByID<RE::BGSKeyword>(state.shockOnFull);
    auto restricted = [&](auto* f) {
        return (edge && f->HasKeyword(edge)) || (shock && f->HasKeyword(shock));
    };
    std::array<RE::BGSKeyword *, KeywordCount> keywords{};
    for (size_t i = 0; i < KeywordCount; ++i)
        if (state.keywordIDs[i])
            keywords[i] = RE::TESForm::LookupByID<RE::BGSKeyword>(state.keywordIDs[i]);

    std::array<bool, 4> vibrators{};
    visitWornArmor(player,[&](RE::TESObjectARMO *armor) {
        std::array<bool, VibratingVeryStrong> slots{};
        for (size_t i = 0; i < slots.size(); ++i)
        {
            slots[i] = keywords[i] && armor->HasKeyword(keywords[i]);
            state.worn[i] |= slots[i];
        }
        auto vibrates = [&](auto *form) {
            for (size_t i = VibratingVeryStrong; i < KeywordCount; ++i)
                if (keywords[i] && form->HasKeyword(keywords[i]))
                    return true;
            return false;
        };
        bool capable = vibrates(armor);
        state.equipmentLimited |= restricted(armor);
        if (armor->formEnchanting)
            for (auto effect : armor->formEnchanting->effects)
                if (effect && effect->baseEffect)
                {
                    capable |= vibrates(effect->baseEffect);
                    state.equipmentLimited |= restricted(effect->baseEffect);
                }
        if (capable) ++state.sources;
        if (capable)
            for (size_t i = 0; i < vibrators.size(); ++i)
                vibrators[i] |= slots[i];
    });
    state.vibratorMult = 0.f;
    for (size_t i = 0; i < vibrators.size(); ++i)
        if (vibrators[i])
            state.vibratorMult += ini.vibrators[i];
}

float gearSensitivity(int zone, Meter &state)
{
    const auto &w = state.worn;
    switch (zone)
    {
    case 0: return w[InflatablePlugVaginal] ? ini.gearInflatableVagBase + ini.gearInflatableVagPerLevel * state.vaginalInflation : (w[PlugVaginal] ? ini.gearPlugVaginal : 0.f);
    case 1: return w[PiercingsVaginal] ? ini.gearPiercingVaginal : 0.f;
    case 2: return w[Clamps] ? ini.gearClamps : (w[PiercingsNipple] ? ini.gearPiercingNipple : 0.f);
    case 3: return w[InflatablePlugAnal] ? ini.gearInflatableAnalBase + ini.gearInflatableAnalPerLevel * state.analInflation : (w[PlugAnal] ? ini.gearPlugAnal : 0.f);
    case 4: return w[GagLarge] || w[GagPanel] ? ini.gearGagLarge : (w[Gag] ? ini.gearGag : 0.f);
    case 5: return w[Blindfold] ? (w[Hood] ? ini.gearBlindfoldHood : ini.gearBlindfold) : 0.f;
    default: return 0.f;
    }
}

float zoneSensitivity(int zone, Meter &state)
{
    if (zone < 0 || static_cast<size_t>(zone) >= ini.zoneCaps.size())
        return 0.f;
    return std::min(ini.zoneCaps[zone], gearSensitivity(zone, state) + state.interactSensitivity[zone]);
}

float sensitivity(Meter &state)
{
    float total = 1.f;
    for (int zone = 0; zone < static_cast<int>(ini.zoneCaps.size()); ++zone)
        total += zoneSensitivity(zone, state);
    return std::min(total, ini.totalSensitivityCap);
}
} // namespace bss
