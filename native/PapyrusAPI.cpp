#include "Core.h"
#include "WearablePick.h"

// Windows GDI macro conflicts with BSScript::Variable::GetObject.
#undef GetObject

namespace bss
{
float GetOrgasmMeter(Tag *)
{
    std::lock_guard g(lock);
    return meter.level;
}
float GetPlayerArousal(Tag *)
{
    std::lock_guard g(lock);
    return meter.arousal;
}
float GetVibrationGainPerSecond(Tag *, int strength)
{
    std::lock_guard g(lock);
    return vibrationRate(vibrationInput(strength));
}
float GetResistReductionPerSecond(Tag *)
{
    std::lock_guard g(lock);
    return resistRate();
}
float GetResistEfficiency(Tag *)
{
    std::lock_guard g(lock);
    return efficiency();
}
float GetStruggleLockpickMultiplier(Tag *)
{
    std::lock_guard g(lock);
    return multiplier();
}
bool IsResisting(Tag *)
{
    std::lock_guard g(lock);
    return meter.resisting;
}
bool IsBusyAction(Tag *)
{
    std::lock_guard g(lock);
    return action.id != 0;
}
bool IsRecoveryGateActive(Tag *)
{
    std::lock_guard g(lock);
    return gate;
}
void AddOrgasmProgress(Tag *, float v)
{
    std::lock_guard g(lock);
    if (setting("OrgasmEnabled") && std::isfinite(v) && !(meter.orgasmDeferred && meter.deferFlashed))
        meter.level = std::clamp(meter.level + v, 0.f, 100.f);
}
void SetExternalStimulation(Tag *, String key, float v)
{
    std::lock_guard g(lock);
    if (std::isfinite(v))
        meter.channels[key.c_str()] = v;
}
void ClearExternalStimulation(Tag *, String key)
{
    std::lock_guard g(lock);
    meter.channels.erase(key.c_str());
}
void SetDenialOverride(Tag *, bool on)
{
    std::lock_guard g(lock);
    meter.denial = on;
}
bool validZone(int zone)
{
    return zone >= 0 && static_cast<size_t>(zone) < ini.zoneCaps.size();
}
float GetSensitivity(Tag *)
{
    std::lock_guard g(lock);
    return sensitivity();
}
float GetZoneSensitivity(Tag *, int zone)
{
    std::lock_guard g(lock);
    return zoneSensitivity(zone);
}
float GetZoneGearSensitivity(Tag *, int zone)
{
    std::lock_guard g(lock);
    return gearSensitivity(zone);
}
float GetZoneInteractSensitivity(Tag *, int zone)
{
    std::lock_guard g(lock);
    return validZone(zone) ? meter.interactSensitivity[zone] : 0.f;
}
float GetZoneSensitivityCap(Tag *, int zone)
{
    std::lock_guard g(lock);
    return validZone(zone) ? ini.zoneCaps[zone] : 0.f;
}
float GetVibratorMultiplier(Tag *)
{
    std::lock_guard g(lock);
    return vibratorMultiplier();
}
void AddZoneSensitivity(Tag *, int zone, float delta)
{
    std::lock_guard g(lock);
    if (validZone(zone) && std::isfinite(delta))
        meter.interactSensitivity[zone] = std::clamp(meter.interactSensitivity[zone] + delta, 0.f, ini.zoneCaps[zone]);
}
void ResetZoneSensitivity(Tag *)
{
    std::lock_guard g(lock);
    meter.interactSensitivity.fill(0.f);
}
void SetOrgasmDeferred(Tag *, bool on)
{
    std::lock_guard g(lock);
    if (meter.orgasmDeferred != on)
    {
        meter.orgasmDeferred = on;
        meter.deferFlashed = false;
        meter.deferElapsed = 0.f;
    }
}
void SetInflationLevels(Tag *, int vaginal, int anal)
{
    std::lock_guard g(lock);
    meter.vaginalInflation = std::clamp(vaginal, 0, 5);
    meter.analInflation = std::clamp(anal, 0, 5);
}
void SetDeviceKeywords(Tag *, std::vector<int> ids)
{
    std::lock_guard g(lock);
    if (ids.size() != KeywordCount)
        return;
    std::copy(ids.begin(), ids.end(), meter.keywordIDs.begin());
    meter.keywordsReady = std::any_of(ids.begin(), ids.end(), [](int id) { return id != 0; });
    meter.nextScan = {};
}
void ResetOrgasmMeter(Tag *, bool reset)
{
    std::lock_guard g(lock);
    if (setting("OrgasmEnabled"))
    {
        meter.level = meter.edgeTime = 0;
        meter.interactSensitivity.fill(0.f);
        meter.deferFlashed = false;
        if (reset)
            meter.resistTime = 0;
    }
}
void settleExternal(const char *source)
{
    meter.level = meter.edgeTime = 0;
    meter.resistTime = 0;
    meter.interactSensitivity.fill(0.f);
    meter.deferFlashed = false;
    send("BSS_Orgasm", source);
}
void NotifyExternalOrgasm(Tag *, String source)
{
    // Legacy callers supply no thread or event identity. Keep their debounce.
    std::lock_guard g(lock);
    auto now = Clock::now();
    if (!setting("OrgasmEnabled") || (meter.lastExternalOrgasm != Clock::time_point{} &&
        now - meter.lastExternalOrgasm < std::chrono::seconds(2)))
        return;
    meter.lastExternalOrgasm = now;
    settleExternal(source.c_str());
}
void SceneOrgasm(Tag *, int thread, bool separate)
{
    std::lock_guard g(lock);
    if (!setting("OrgasmEnabled"))
        return;
    const auto now = Clock::now();
    auto &pending = meter.unmatched;
    std::erase_if(pending, [now](const auto &n) { return now - n.received >= std::chrono::seconds(2); });
    // HookOrgasmStart and SexLabOrgasmSeparate can arrive in either order.
    // Pair one-to-one so two actual releases on the same thread both count.
    const auto match = std::find_if(pending.begin(), pending.end(), [=](const auto &n) {
        return n.thread == thread && n.separate != separate;
    });
    if (match != pending.end())
    {
        pending.erase(match);
        return;
    }
    pending.push_back({thread, separate, now});
    settleExternal("sexlab");
}
void ExpectDeviceEcho(Tag *)
{
    std::lock_guard g(lock);
    meter.expectedEcho = Clock::now();
}
void DeviceOrgasm(Tag *, bool fromDefaultCall)
{
    std::lock_guard g(lock);
    // DD sends this at entry, before the potentially long performance.
    if (fromDefaultCall && meter.expectedEcho != Clock::time_point{} &&
        Clock::now() - std::exchange(meter.expectedEcho, Clock::time_point{}) < std::chrono::seconds(2))
        return;
    if (setting("OrgasmEnabled"))
        settleExternal("device");
}
// Inspect the alias property itself. Casting its quest Form back to the
// child type can resolve a different script instance on existing saves.
int PlayerBinding(Tag *, RE::TESQuest *quest, RE::BGSRefAlias *alias)
{
    if (!quest || !alias || alias->owningQuest != quest || alias->aliasID != 5 ||
        alias->GetReference() != RE::PlayerCharacter::GetSingleton())
        return 0;
    auto vm = RE::BSScript::Internal::VirtualMachine::GetSingleton();
    auto policy = vm ? vm->GetObjectHandlePolicy() : nullptr;
    if (!policy)
        return 0;
    RE::BSTSmartPointer<RE::BSScript::Object> playerScript, child;
    const auto handle = policy->GetHandleForObject(quest->GetFormType(), quest);
    const auto playerAlias = policy->GetHandleForObject(alias->GetVMTypeID(), alias);
    if (!vm->FindBoundObject(playerAlias, "zadPlayerScript", playerScript) || !playerScript)
        return 0;
    const auto prop = playerScript->GetProperty("libs");
    if (!prop || !prop->IsObject())
        return 0;
    auto actual = prop->GetObject();
    if (!actual || !actual->GetTypeInfo())
        return 0;
    const bool bound = vm->FindBoundObject(handle, "BSSDeviceLibrary", child) && child;
    const bool sameQuest = actual->GetHandle() == handle;
    const bool matched = bound && sameQuest && actual.get() == child.get();
    spdlog::info("DD player binding: child={}, alias.libs={}, sameQuest={}, sameChild={}",
                 bound, actual->GetTypeInfo()->GetName(), sameQuest, matched);
    return matched ? 1 : (sameQuest ? 2 : 3);
}
void MeterReady(Tag *)
{
    std::lock_guard g(lock);
    if (meter.awaitingContext)
        spdlog::info("Meter restored: level={:.2f}, resistance={:.2f}s, keywords={}", meter.level, meter.resistTime, meter.keywordsReady);
    meter.awaitingContext = false;
}
void SetCachedArousal(Tag *, float v)
{
    std::lock_guard g(lock);
    meter.arousal = std::isfinite(v) && v >= 0.f && v <= 100.f ? v : 50.f;
}
void NotifyPlayerVibrationStart(Tag *, int strength, float mult)
{
    std::lock_guard g(lock);
    spdlog::info("Player vibration start: strength={}, DD weight={:.3f}, meter={:.2f}", strength, mult, meter.level);
    meter.vibStrength = std::clamp(strength, 1, 5);
    meter.fallbackMult = std::isfinite(mult) ? std::clamp(mult, 0.f, ini.maxVibratorMultiplier()) : 0.f;
    meter.nextScan = {};
}
void NotifyPlayerVibrationStop(Tag *)
{
    std::lock_guard g(lock);
    spdlog::info("Player vibration stop: strength={}, meter={:.2f}", meter.vibStrength, meter.level);
    meter.vibStrength = 0;
    meter.fallbackMult = 0.f;
}
void SetShockContext(Tag *, RE::FormID spellID, RE::FormID onFull, RE::FormID stim)
{
    std::lock_guard g(lock);
    meter.shockOnFull = onFull;
    meter.electroStim = stim;
    if (meter.shockSpell == spellID && !meter.shockEffectIDs.empty())
        return;
    meter.shockSpell = spellID;
    meter.shockEffectIDs.clear();
    if (auto spell = RE::TESForm::LookupByID<RE::SpellItem>(spellID))
        for (auto effect : spell->effects)
            if (effect && effect->baseEffect)
                meter.shockEffectIDs.push_back(effect->baseEffect->GetFormID());
}
void NotifyPlayerShock(Tag *, bool strong)
{
    std::lock_guard g(lock);
    meter.pendingShock = std::max(meter.pendingShock, strong ? 2 : 1);
}
void SetContext(Tag *, int faction, int edge, int random)
{
    std::lock_guard g(lock);
    meter.sceneFaction = faction;
    meter.edgeOnly = edge;
    meter.edgeRandom = random;
}
void EndPerformance(Tag *)
{
    std::lock_guard g(lock);
    meter.performance = false;
}
void SetHudWidgetRoot(Tag *, String root)
{
    std::lock_guard g(lock);
    setHudWidgetRoot(root.c_str());
}
bool Reserve(Tag *, int id)
{
    std::lock_guard g(lock);
    if (action.id || !id || meter.performance)
        return false;
    resist(false);
    action = {};
    action.id = id;
    cancel = false;
    return true;
}
void Release(Tag *, int id)
{
    std::lock_guard g(lock);
    if (action.id == id)
    {
        if (action.mode == 4)
            spdlog::info("Pick {} released: result={}, cancel={}, opened={}, elapsed={:.2f}/{:.2f}s, stamina={:.2f}->{:.2f}, charged={:.2f}, remainder={:.4f}, menuBreaks={}, retries={}",
                         id, action.result, cancel, action.opened, action.elapsed, action.duration,
                         action.pickStart, action.pickLast, action.pickSpent, action.staminaRemainder,
                         action.brokenPicks, action.retries);
        action = {};
    }
}
void StartEffort(Tag *, int id, int mode, float chance)
{
    std::lock_guard g(lock);
    if (action.id != id || action.result == -1)
        return;
    action.mode = mode;
    action.chance = chance;
    action.cost = setting("StruggleStaminaCost");
    action.duration = setting(mode == 2 ? "KeySeconds" : "SearchSeconds");
    action.result = -2;
}
int Result(Tag *, int id)
{
    std::lock_guard g(lock);
    return action.id == id ? action.result : -1;
}
void SetPick(Tag *, int id, int ref, int limit)
{
    std::lock_guard g(lock);
    if (action.id != id || action.result == -1 || !ref)
        return;
    cancel = false;
    action.pick = ref;
    spdlog::info("Pick {} prepared: ref={:08X}, limit={}s, cost={:.2f}/s", id, static_cast<unsigned>(ref), limit, action.cost / ini.lockpickStaminaDivisor);
    action.duration = float(limit);
    action.elapsed = 0;
    action.mode = 4;
    action.result = -2;
}
// Continue the existing attempt only when vanilla consumed a pick and closed
// the menu. Preserve the original deadline, accumulated cost and reference.
bool resumeAfterBreak(int id, int ref, int before, int after)
{
    if (!id || action.id != id || action.mode != 4 || action.pick != static_cast<RE::FormID>(ref) ||
        action.exitRequested || after <= 0 || before <= 1 || action.elapsed >= action.duration ||
        (after >= before && !action.brokenPicks) ||
        action.brokenPicks >= static_cast<std::uint32_t>(before) ||
        !(action.result == -2 || (action.result == -1 && action.menuClosed)))
        return false;
    action.result = -2;
    action.menuClosed = false;
    action.menuAbsent = 0.f;
    action.opened = false;
    action.brokenPicks = 0;
    ++action.retries;
    return true;
}
bool ResumePick(Tag *, int id, int ref, int before, int after)
{
    std::lock_guard g(lock);
    const auto broken = action.brokenPicks;
    bool resume = resumeAfterBreak(id, ref, before, after);
    spdlog::info("Pick {} menu closed: tools {} -> {}, broken={}, exitInput={}, resume={}, elapsed={:.2f}/{:.2f}s, charged={:.2f}",
                 id, before, after, broken, action.exitRequested, resume, action.elapsed, action.duration, action.pickSpent);
    return resume;
}
void closeMenu(String name)
{
    auto ui = RE::UI::GetSingleton();
    if (ui && ui->IsMenuOpen(name))
        RE::UIMessageQueue::GetSingleton()->AddMessage(name, RE::UI_MESSAGE_TYPE::kHide, nullptr);
}
void CloseMenu(Tag *, String name)
{
    SKSE::GetTaskInterface()->AddTask([name] { closeMenu(name); });
}
void ClosePickMenus(Tag *, int id)
{
    SKSE::GetTaskInterface()->AddTask([id] {
        auto ref = RE::TESForm::LookupByID<RE::TESObjectREFR>(id);
        if (!ref)
            return;
        if (const auto target = RE::LockpickingMenu::GetTargetReference(); target && &*target == ref)
            closeMenu("Lockpicking Menu");
        if (RE::ContainerMenu::GetTargetRefHandle() == ref->GetHandle().native_handle())
            closeMenu("ContainerMenu");
    });
}
bool ReloadIni(Tag *)
{
    return readIniConfig();
}
String GetIniStatus(Tag *)
{
    std::lock_guard guard(lock);
    return ini.status.c_str();
}
int PickBudget(Tag *, float energy)
{
    std::lock_guard g(lock);
    const float cost = action.mode == 3 && action.id < 0 ? action.cost : setting("StruggleStaminaCost");
    return wearable::budget(energy, cost, ini.lockpickStaminaDivisor, multiplier());
}
bool PickSearch(Tag *, int id, float seconds)
{
    std::lock_guard g(lock);
    if (id >= 0 || action.id != id || action.mode != 0 || action.result != -2 ||
        !std::isfinite(seconds) || seconds <= 0 || seconds > 120) return false;
    action.mode = 3;
    action.cost = setting("StruggleStaminaCost");
    action.duration = seconds;
    return true;
}
bool IsOurPickMenu(Tag *, int id, int ref)
{
    std::lock_guard g(lock);
    auto ui = RE::UI::GetSingleton();
    if (id >= 0 || action.id != id || action.mode != 4 || action.pick != static_cast<RE::FormID>(ref) ||
        !ui || !ui->IsMenuOpen("Lockpicking Menu")) return false;
    auto target = RE::LockpickingMenu::GetTargetReference();
    return target && &*target == RE::TESForm::LookupByID<RE::TESObjectREFR>(action.pick);
}
void EscapeNote(Tag *, String line)
{
    if (line.c_str())
        spdlog::info("Escape: {}", line.c_str());
}
namespace menu
{
String status(Tag *);
int claim(Tag *, int, RE::TESObjectARMO *, RE::TESObjectARMO *);
int claimFurniture(Tag *, int, RE::TESObjectREFR *);
}
bool bind(RE::BSScript::IVirtualMachine *vm)
{
    vm->RegisterFunction("SceneOrgasm", "BSSMeterEvents", SceneOrgasm);
    vm->RegisterFunction("ExpectDeviceEcho", "BSSMeterEvents", ExpectDeviceEcho);
    vm->RegisterFunction("DeviceOrgasm", "BSSMeterEvents", DeviceOrgasm);
    vm->RegisterFunction("PlayerBinding", "BSSMeterEvents", PlayerBinding);
    vm->RegisterFunction("Ready", "BSSMeterEvents", MeterReady);
    vm->RegisterFunction("MenuStatus", "BSSPickNative", menu::status);
    vm->RegisterFunction("ClaimFurnitureAction", "BSSPickNative", menu::claimFurniture);
    vm->RegisterFunction("ClaimMenuAction", "BSSPickNative", menu::claim);
    vm->RegisterFunction("Note", "BSSPickNative", EscapeNote);
    vm->RegisterFunction("Budget", "BSSPickNative", PickBudget);
    vm->RegisterFunction("Search", "BSSPickNative", PickSearch);
    vm->RegisterFunction("IsOurMenu", "BSSPickNative", IsOurPickMenu);
#define BIND(fn) vm->RegisterFunction(#fn, "BSSNative", fn)
    BIND(GetSetting);
    BIND(ReloadIni);
    BIND(GetIniStatus);
    BIND(SetSetting);
    BIND(ResetDefaults);
    BIND(SetHudWidgetRoot);
    BIND(GetOrgasmMeter);
    BIND(GetPlayerArousal);
    BIND(GetVibrationGainPerSecond);
    BIND(GetResistReductionPerSecond);
    BIND(GetResistEfficiency);
    BIND(GetStruggleLockpickMultiplier);
    BIND(IsResisting);
    BIND(IsBusyAction);
    BIND(IsRecoveryGateActive);
    BIND(AddOrgasmProgress);
    BIND(SetExternalStimulation);
    BIND(ClearExternalStimulation);
    BIND(SetDenialOverride);
    BIND(ResetOrgasmMeter);
    BIND(NotifyExternalOrgasm);
    BIND(SetCachedArousal);
    BIND(NotifyPlayerVibrationStart);
    BIND(NotifyPlayerVibrationStop);
    BIND(SetShockContext);
    BIND(NotifyPlayerShock);
    BIND(SetContext);
    BIND(EndPerformance);
    BIND(Reserve);
    BIND(Release);
    BIND(StartEffort);
    BIND(Result);
    BIND(SetPick);
    BIND(ResumePick);
    BIND(CloseMenu);
    BIND(ClosePickMenus);
    BIND(GetSensitivity);
    BIND(GetZoneSensitivity);
    BIND(GetZoneGearSensitivity);
    BIND(GetZoneInteractSensitivity);
    BIND(GetZoneSensitivityCap);
    BIND(AddZoneSensitivity);
    BIND(ResetZoneSensitivity);
    BIND(GetVibratorMultiplier);
    BIND(SetOrgasmDeferred);
    BIND(SetInflationLevels);
    BIND(SetDeviceKeywords);
#undef BIND
    return true;
}
} // namespace bss
