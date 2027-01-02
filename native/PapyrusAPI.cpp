#include "Core.h"
#include "WearablePick.h"
#include <SKSE/Translation.h>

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
    // Legacy public entry. Minimum action budgets still apply.
    return false;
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
void clearExternal(Meter &state)
{
    state.level = state.edgeTime = state.resistTime = 0;
    state.interactSensitivity.fill(0.f);
    state.deferFlashed = false;
}
void settleExternal(const char *source)
{
    escape::interrupt();
    clearExternal(meter);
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
void SceneStarted(Tag *, int thread)
{
    std::lock_guard g(lock);
    escape::interrupt();
    if (thread == closedPartnerThread) closedPartnerThread = -1;
}
void SceneOrgasm(Tag *, int thread, bool separate)
{
    std::lock_guard g(lock);
    if (!setting("OrgasmEnabled"))
        return;
    const auto now = Clock::now();
    if (thread >= 0 && (thread == partner.sceneThread || thread == closedPartnerThread)) return;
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
    else
        escape::interrupt();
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
    stopPulse(meter,pulseStatus::unavailable);
    meter.solo = {};
    spdlog::info("Player vibration start: strength={}, DD weight={:.3f}, meter={:.2f}", strength, mult, meter.level);
    meter.vibStrength = std::clamp(strength, 1, 5);
    meter.fallbackMult = std::isfinite(mult) ? std::clamp(mult, 0.f, ini.maxVibratorMultiplier()) : 0.f;
    meter.nextScan = {};
}
void NotifyPlayerVibrationStop(Tag *)
{
    std::lock_guard g(lock);
    meter.solo = {};
    spdlog::info("Player vibration stop: strength={}, meter={:.2f}", meter.vibStrength, meter.level);
    meter.vibStrength = 0;
    meter.fallbackMult = 0.f;
}
// The actual DD wait remains in the adapter. Stage before the start event,
// then atomically bind the rate to the signal, never to a name or power.
int StagePlayerSignal(Tag *, int request)
{
    std::lock_guard g(lock);
    if (request <= 0 || meter.awaitingContext || !meter.keywordsReady || partner.token ||
        meter.vibStrength || meter.solo.ticket) return 0;
    meter.solo = {request, nextRequest(), 0.f};
    return meter.solo.ticket;
}
bool BeginPlayerSignal(Tag *, int ticket, int strength, float minimum)
{
    std::lock_guard g(lock);
    if (!ticket || ticket != meter.solo.ticket || meter.vibStrength || partner.token ||
        strength < 1 || strength > 5 || !std::isfinite(minimum) || minimum <= 0.f) return false;
    auto player = RE::PlayerCharacter::GetSingleton();
    if (!player || player->IsDead()) return false;
    meter.nextScan = {};
    refreshEquipmentStats(player);
    const float natural = vibrationRate(vibrationInput(strength));
    if (!meter.keywordsReady || natural <= 0.f) return false;
    meter.solo.minimum = minimum;
    meter.vibStrength = strength;
    spdlog::info("Player vibration start: strength={}, natural={:.3f}, minimum={:.3f}", strength, natural, minimum);
    return true;
}
bool EndPlayerSignal(Tag *, int request, int ticket)
{
    std::lock_guard g(lock);
    if (!request || request != meter.solo.request || (ticket && meter.solo.ticket != ticket)) return false;
    const bool playing = meter.solo.minimum > 0.f;
    meter.solo = {};
    if (playing) {
        spdlog::info("Player vibration stop: strength={}, minimum released", meter.vibStrength);
        meter.vibStrength = 0;
    }
    return playing;
}
void SetShockContext(Tag *, RE::FormID spellID, RE::FormID onFull, RE::FormID stim)
{
    std::lock_guard g(lock);
    if (meter.shockOnFull!=onFull) meter.nextScan=partner.stats.nextScan={};
    partner.stats.shockOnFull=meter.shockOnFull = onFull;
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
    if (meter.edgeOnly!=edge) meter.nextScan=partner.stats.nextScan={};
    partner.stats.edgeOnly=meter.edgeOnly = edge;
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
        if (action.mode == Effort::nativeLock)
            spdlog::info("Pick {} released: result={}, cancel={}, opened={}, elapsed={:.2f}/{:.2f}s, stamina={:.2f}->{:.2f}, charged={:.2f}, remainder={:.4f}, menuBreaks={}, retries={}",
                         id, action.result, cancel, action.opened, action.elapsed, action.duration,
                         action.pickStart, action.pickLast, action.pickSpent, action.staminaRemainder,
                         action.brokenPicks, action.retries);
        action = {};
    }
}
static void startAuto(int id, Effort mode, float chance, const char *cost)
{
    std::lock_guard g(lock);
    if (action.id != id || action.result == effortResult::interrupted)
        return;
    action.mode = mode;
    action.chance = chance;
    action.cost = setting(cost);
    action.duration = setting(mode == Effort::timed ? "KeySeconds" : "SearchSeconds");
    action.result = effortResult::running;
}
void StartEffort(Tag *, int id, int mode, float chance)
{
    const auto phase = static_cast<Effort>(mode);
    startAuto(id,phase,chance,phase == Effort::timed ? "AutoKeyCost" :
                              phase == Effort::search ? "AutoPickCost" : "AutoStruggleCost");
}
// The public effort modes stay unchanged. These two rolls differ only in cost.
void StartAutoEscape(Tag *, int id, int operation, float chance)
{
    const auto method = escape::methodFromCode(operation);
    if (method == escape::Method::cut || method == escape::Method::repair)
        startAuto(id,Effort::probability,chance,method == escape::Method::cut ? "AutoCutCost" : "AutoRepairCost");
}
int Result(Tag *, int id)
{
    std::lock_guard g(lock);
    return action.id == id ? action.result : effortResult::interrupted;
}
void SetPick(Tag *, int id, int ref, int limit)
{
    std::lock_guard g(lock);
    if (action.id != id || action.result == effortResult::interrupted || !ref)
        return;
    cancel = false;
    action.pick = ref;
    // The preceding stage identifies the owner even if the MCM has since changed.
    // Furniture uses the Auto search. Never include break costs in the time budget.
    action.pickBreakCost = setting(action.mode == Effort::active ? "ActivePickBreakCost" : "AutoPickBreakCost");
    spdlog::info("Pick {} prepared: ref={:08X}, limit={}s, cost={:.2f}/s, perBreak={:.2f}", id, static_cast<unsigned>(ref), limit, action.cost / ini.lockpickStaminaDivisor, action.pickBreakCost);
    action.duration = float(limit);
    action.elapsed = 0;
    action.mode = Effort::nativeLock;
    action.result = effortResult::running;
}
// Continue the existing attempt only when vanilla consumed a pick and closed
// the menu. Preserve the original deadline, accumulated cost and reference.
bool resumeAfterBreak(int id, int ref, int before, int after)
{
    if (!id || action.id != id || action.mode != Effort::nativeLock || action.pick != static_cast<RE::FormID>(ref) ||
        action.exitRequested || after <= 0 || before <= 1 || action.elapsed >= action.duration ||
        (after >= before && !action.brokenPicks) ||
        action.brokenPicks >= static_cast<std::uint32_t>(before) ||
        !(action.result == effortResult::running || (action.result == effortResult::interrupted && action.menuClosed)))
        return false;
    action.result = effortResult::running;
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
int PickBudget(Tag *, float energy, bool activePick)
{
    std::lock_guard g(lock);
    // A preview has no reserved action. At the handoff use the same rate
    // already captured for the lock, with current stamina and meter penalty.
    const bool found = action.id < 0 && (activePick ?
        action.mode == Effort::active && action.result == effortResult::succeeded : action.mode == Effort::search);
    const float cost = found ? action.cost : setting(activePick ? "ActivePickCost" : "AutoPickCost");
    return wearable::budget(energy, cost, ini.lockpickStaminaDivisor, multiplier());
}
bool PickSearch(Tag *, int id, float seconds)
{
    std::lock_guard g(lock);
    if (id >= 0 || action.id != id || action.mode != Effort::reserved || action.result != effortResult::running ||
        !std::isfinite(seconds) || seconds <= 0 || seconds > 120) return false;
    action.mode = Effort::search;
    action.cost = setting("AutoPickCost");
    action.duration = seconds;
    return true;
}
bool IsOurPickMenu(Tag *, int id, int ref)
{
    std::lock_guard g(lock);
    auto ui = RE::UI::GetSingleton();
    if (id >= 0 || action.id != id || action.mode != Effort::nativeLock || action.pick != static_cast<RE::FormID>(ref) ||
        !ui || !ui->IsMenuOpen("Lockpicking Menu")) return false;
    auto target = RE::LockpickingMenu::GetTargetReference();
    return target && &*target == RE::TESForm::LookupByID<RE::TESObjectREFR>(action.pick);
}
String UntieMessage(Tag *, String deviceName)
{
    std::string text;
    if (!SKSE::Translation::Translate("$BSS_Untied", text) || text.find("{0}") == std::string::npos)
        text = "Removed {0}.";
    text.replace(text.find("{0}"), 3, deviceName.c_str() ? deviceName.c_str() : "");
    return String(text.c_str());
}
void EscapeNote(Tag *, String line)
{
    if (line.c_str())
        spdlog::info("Escape: {}", line.c_str());
}
namespace menu
{
String status(Tag *);
int inventoryVisit(Tag *, int);
void closeInventory(Tag *, int, int);
int claim(Tag *, int, RE::TESObjectARMO *, RE::TESObjectARMO *);
int claimFurniture(Tag *, int, RE::TESObjectREFR *);
}
// One transient pair. IDs fit exactly in SKSE's float event argument.
int sequence = int(std::random_device{}() % 0xFFFFFE);
int nextRequest()
{
    if (++sequence >= 0x1000000) sequence = 1;
    return sequence;
}
RE::Actor *TrackedPartner(Tag *)
{
    std::lock_guard g(lock);
    return partner.actor ? RE::TESForm::LookupByID<RE::Actor>(partner.actor) : nullptr;
}
void partnerEvent(const char *kind, int request)
{
    SKSE::ModCallbackEvent event{"BSS_Partner", kind, float(request), TrackedPartner(nullptr)};
    SKSE::GetModCallbackEventSource()->SendEvent(&event);
}
Meter *resolve(int token, RE::Actor *who)
{
    if (!token || token != partner.token || !who) return nullptr;
    if (who == RE::PlayerCharacter::GetSingleton()) return &meter;
    return who == TrackedPartner(nullptr) ? &partner.stats : nullptr;
}
// ordinal 0 opens a generation, -1 closes, positive is the actor's
// cumulative count on that thread. A later count subsumes earlier delivery.
int PartnerScene(Tag *, RE::TESForm *owner, int token, RE::Actor *who, int generation, int thread, int ordinal)
{
    std::lock_guard g(lock);
    auto state = resolve(token,who);
    if (!state || !owner || owner->GetFormID()!=partner.owner || generation<=0 || thread<0) return -1;
    auto &p=partner;
    // During the restore handshake a verified saved model is cancelled.
    // Fence late legacy hooks without resurrecting a thread or granting it authority.
    if (ordinal==-2 && p.restoring && p.sceneThread<0 && state==&p.stats && !p.sceneGeneration) {
        closedPartnerThread=thread;
        p.sceneGeneration=generation;
        return 1;
    }
    if (ordinal==0 && generation>p.sceneGeneration && p.sceneThread<0 && state==&p.stats && !p.restoring && !p.paused) {
        p.sceneGeneration=generation;
        p.sceneThread=thread;
        p.sceneCount[0]=p.sceneCount[1]=0;
        return 1;
    }
    if (generation!=p.sceneGeneration || p.sceneThread!=thread) return -1;
    if (ordinal==-1 && state==&p.stats) {
        closedPartnerThread=std::exchange(p.sceneThread,-1);
        return 1;
    }
    if (ordinal<0 || p.restoring || p.paused || p.interrupted || !setting("OrgasmEnabled")) return -1;
    auto &count=p.sceneCount[state==&meter];
    if (ordinal<=count) return 0;
    if (ordinal-count>128) return -1;
    while (count<ordinal) {
        ++count;
        if (state==&meter) settleExternal("sexlab");
        else {
            clearExternal(*state);
            partnerEvent("sceneOrgasm",count);
        }
    }
    return 1;
}
int BindPartner(Tag *, RE::TESForm *owner, RE::Actor *who)
{
    std::lock_guard g(lock);
    if (!owner || !who || who == RE::PlayerCharacter::GetSingleton() || who->IsChild() ||
        who->IsDead() || !who->Is3DLoaded() || partner.token || !meter.keywordsReady) return 0;
    if (meter.solo.minimum > 0.f) meter.vibStrength = 0;
    meter.solo = {};
    partner.actor = who->GetFormID();
    partner.owner = owner->GetFormID();
    partner.session = partner.token = nextRequest();
    meter.finishPulse = 0;
    auto &s = partner.stats;
    s.keywordIDs = meter.keywordIDs;
    s.keywordsReady = true;
    s.edgeOnly = meter.edgeOnly;
    s.edgeRandom = meter.edgeRandom;
    s.shockOnFull = meter.shockOnFull;
    s.electroStim = meter.electroStim;
    refreshEquipmentStats(who,s);
    return partner.token;
}
// Saved session is a correlation key only. A new lease is issued on every load.
int ResumePartner(Tag *, RE::TESForm *owner, RE::Actor *who, int session, int mode)
{
    std::lock_guard g(lock);
    if (!partner.token || !owner || !who || partner.owner != owner->GetFormID() ||
        partner.session != session || who != TrackedPartner(nullptr)) return -1;
    const auto operation = static_cast<ResumeMode>(mode);
    if (operation == ResumeMode::inspect) return partner.restoring ? 0 : partner.token;
    if (operation == ResumeMode::cleanup) return partner.token;
    if (operation == ResumeMode::suspend) { partner.paused=true; return partner.token; }
    // Prepare and commit both refresh. Preserve the original prepare fallback.
    if (meter.awaitingContext || !meter.keywordsReady || !who->Is3DLoaded()) return 0;
    auto &s = partner.stats;
    s.keywordIDs=meter.keywordIDs;
    s.keywordsReady=true;
    s.edgeOnly=meter.edgeOnly;
    s.edgeRandom=meter.edgeRandom;
    s.shockOnFull=meter.shockOnFull;
    s.electroStim=meter.electroStim;
    // Both phases expose fresh equipment. DD work may run between prepare and commit.
    meter.nextScan=s.nextScan={};
    refreshEquipmentStats(who,s);
    refreshEquipmentStats(RE::PlayerCharacter::GetSingleton());
    if (operation == ResumeMode::commit) {
        if (who->IsInCombat() || RE::PlayerCharacter::GetSingleton()->IsInCombat()) return 0;
        if (partner.restoring || partner.paused || partner.interrupted)
            partner.resumed = true;
        partner.restoring=partner.paused=partner.interrupted=false;
    }
    return partner.token;
}
void stopPulse(Meter &s, int result)
{
    if (!s.pulse) return;
    s.completedLevel = result == pulseStatus::completed ? s.level : -1.f;
    s.lastPulse = std::exchange(s.pulse, 0);
    s.outcome = result;
    if (&s == &partner.stats && partner.denialPulse == s.lastPulse) partner.denialPulse = 0;
    if (&s == &partner.stats && partner.holdAfterPulse == s.lastPulse)
    {
        // No extra stamina cost or decay between native completion and the next script update.
        partner.holdAfterPulse = 0;
        if (result == pulseStatus::completed) partner.decayHold = s.lastPulse;
        s.commanded = false;
        resist(false,false,s);
    }
    s.vibStrength = 0;
    s.supplement = s.remaining = 0;
    retirePresentation(s);
}
bool ReleasePartner(Tag *, RE::TESForm *owner, int token)
{
    std::lock_guard g(lock);
    if (!owner || !token || token != partner.token || owner->GetFormID() != partner.owner) return false;
    stopPulse(meter,pulseStatus::interrupted);
    stopPulse(partner.stats,pulseStatus::interrupted);
    if (partner.sceneThread>=0) closedPartnerThread=partner.sceneThread;
    partner = {};
    return true;
}
void CachePartnerArousal(Tag *, RE::Actor *who, float value)
{
    std::lock_guard g(lock);
    if (who && who == TrackedPartner(nullptr))
        partner.stats.arousal = value >= 0 && value <= 100 ? value : 50.f;
}
float ActorMetric(Tag *, int token, RE::Actor *who, String key, int index)
{
    std::lock_guard g(lock);
    auto ptr = resolve(token,who);
    if (!ptr) return -1;
    auto &s = *ptr;
    // BSFixedString may reuse a spelling interned by another script. Match
    // the ASCII API names independently of that spelling and the OS locale.
    std::string k(key.c_str());
    for (char &ch : k)
        if (ch >= 'A' && ch <= 'Z') ch = static_cast<char>(ch + ('a' - 'A'));
    if (k == "pairapi") return 6;
    // Read only the last equipment update. Active magic and denial are live.
    if (k == "effective" || k == "limited") {
        if (!s.keywordsReady || partner.restoring) return -1.f;
        if (k == "effective")
            return vibrationInput(1,s)>0.f ? float(s.sources) : 0.f;
        if (s.denial || s.equipmentLimited) return 1.f;
        for (auto id : {s.edgeOnly,s.shockOnFull}) {
            auto* kw=id ? RE::TESForm::LookupByID<RE::BGSKeyword>(id) : nullptr;
            if (kw && who->AsMagicTarget()->HasMagicEffectWithKeyword(kw,0)) return 1.f;
        }
        return 0.f;
    }
    if (k == "flattouch" || k == "stopeffortif" || k == "pulsebridge") return 1;
    if (k == "session") return float(partner.session);
    if (k == "deniededge" && ptr == &partner.stats) return float(partner.lastDeniedEdge);
    if (k == "pickrate" && ptr == &partner.stats) {
        float cap = staminaCapacity(who);
        return cap > 0 ? effortCost(who,s,CostIndex::pick) / cap : -1.f;
    }
    if (k == "denialpulse" && ptr == &partner.stats) return float(partner.denialPulse);
    if (k == "pulse") return float(s.pulse);
    if (k == "completedlevel") return index > 0 && index == s.lastPulse ? s.completedLevel : -1.f;
    if (k == "lastpulse") return float(s.lastPulse);
    if (k == "remaining") return s.remaining;
    if (k == "effects") return float(partner.effects[ptr == &meter]);
    if (k == "effectkind") return static_cast<float>(partner.lastEffect[ptr == &meter]);
    if (k == "finishpulse") return float(s.finishPulse);
    if (k == "hold") return float(partner.decayHold ? partner.decayHold : partner.holdAfterPulse);
    if (k == "sources") {
        s.nextScan = {};
        refreshEquipmentStats(who,s);
        return float(s.sources);
    }
    if (k == "elapsed") return partner.elapsed;
    if (k == "interrupted") return partner.interrupted;
    if (k == "level") return s.level;
    if (k == "gain") return vibrationRate(vibrationInput(index,s),s);
    if (k == "resist") return resistRate(s);
    if (k == "cost") return effortCost(who,s,static_cast<CostIndex>(index));
    if (k == "weight") return vibratorMultiplier(s);
    if (k == "arousal") return s.arousal;
    if (k == "sensitivity") return sensitivity(s);
    if (k == "zone") return zoneSensitivity(index,s);
    if (k == "finishes") return float(s.finishes);
    if (k == "edges") return float(s.edges);
    if (k == "starts") return float(s.starts);
    if (k == "effort") return float(partner.effort.id);
    if (k == "strength") return float(s.vibStrength);
    if (k == "busy") return s.performance || s.orgasmDeferred || s.resisting || s.sexScene || s.edgeTime > 0;
    if (k == "blocked") return s.denial || hasKeyword(who,s.edgeOnly) || hasKeyword(who,s.shockOnFull);
    if (k == "cooldown") return s.shockCooldown;
    if (k == "stamina") return fraction(who);
    if (k == "resisting") return s.resisting;
    return -1;
}
// Check both participants at the point of commitment, including the gap
// between DD's rank write and confirmation. Cancellation remains available.
bool acceptsWork()
{
    auto player = RE::PlayerCharacter::GetSingleton();
    return player && player->Is3DLoaded() && !partner.restoring &&
        pairClock(player,TrackedPartner(nullptr)) == PairClock::running;
}
static int reservePulse(int token, RE::Actor *who, int strength, float seconds, float minimum, bool deny)
{
    std::lock_guard g(lock);
    auto s = resolve(token,who);
    if (!s || (deny && s != &partner.stats) || !acceptsWork() || s->vibStrength || s->pulse ||
        strength < 1 || strength > 5 || !(seconds > 0 && seconds <= 126) || !std::isfinite(minimum)) return 0;
    auto &pending = partner.reserved[s == &meter];
    if (pending.request) return 0;
    // A reservation has no effects. Recheck a cached negative for a fresh equip.
    // ConfirmPulse always verifies actual wear again before committing.
    if (s->vibratorMult <= 0.f || !s->keywordsReady) {
        s->nextScan = {};
        refreshEquipmentStats(who,*s);
    }
    if (vibrationRate(vibrationInput(strength,*s),*s) <= 0) return 0;
    pending = {nextRequest(),strength,seconds,minimum,deny};
    return pending.request;
}
int StartPulse(Tag *, int token, RE::Actor *who, int strength, float seconds, float minimum)
{
    return reservePulse(token,who,strength,seconds,minimum,false);
}
int StartDeniedPulse(Tag *, int token, RE::Actor *who, int strength, float seconds, float minimum)
{
    return reservePulse(token,who,strength,seconds,minimum,true);
}
bool ConfirmPulse(Tag *, int token, RE::Actor *who, int request)
{
    std::lock_guard g(lock);
    auto s = resolve(token,who);
    if (!s || !request) return false;
    auto &pending = partner.reserved[s == &meter];
    if (pending.request != request) return false;
    const auto offer = pending;
    pending = {};
    if (!acceptsWork() || s->vibStrength || s->pulse) return false;
    s->nextScan = {};
    refreshEquipmentStats(who,*s);
    float rate = vibrationRate(vibrationInput(offer.strength,*s),*s);
    if (rate <= 0) return false;
    s->remaining = offer.seconds;
    s->supplement = std::max(0.f,offer.minimum - rate);
    s->vibStrength = offer.strength;
    s->stimulus = s->pulse = request;
    if (s == &partner.stats) partner.denialPulse = offer.deny ? request : 0;
    partner.accepted(*s,EffectKind::pulse);
    return true;
}
int PulseStatus(Tag *, int request, RE::Actor *who, bool stop)
{
    std::lock_guard g(lock);
    if (partner.restoring && !stop) return pulseStatus::restoring;
    auto s = resolve(partner.token,who);
    if (!s || !request) return pulseStatus::unavailable;
    auto &pending = partner.reserved[s == &meter];
    if (pending.request == request) {
        if (!stop) return pulseStatus::reserved;
        pending = {};
        return pulseStatus::interrupted;
    }
    if (s->pulse == request)
    {
        if (!stop) return pulseStatus::playing;
        stopPulse(*s,pulseStatus::interrupted);
    }
    return s->lastPulse == request ? s->outcome : pulseStatus::unavailable;
}
int ApplyStimulus(Tag *, int token, RE::Actor *who, int kind, int zone, float amount, float bonus)
{
    std::lock_guard g(lock);
    auto s = resolve(token,who);
    if (!s || !acceptsWork() || s->orgasmDeferred) return 0;
    if (kind)
    {
        if (kind < -2 || kind > 2 || s->pendingShock || s->shockCooldown > 0) return 0;
        s->stimulus = nextRequest();
        s->pendingShock = kind;
        applyPendingShock(who,*s);
        s->spellEchoUntil = Clock::now() + std::chrono::milliseconds(500);
    }
    else
    {
        if (!validZone(zone) || !std::isfinite(amount) || !std::isfinite(bonus)) return 0;
        s->stimulus = nextRequest();
        s->interactSensitivity[zone] = std::clamp(s->interactSensitivity[zone]+bonus,0.f,ini.zoneCaps[zone]);
        s->level = std::clamp(s->level + amount * sensitivity(*s),0.f,100.f);
    }
    partner.accepted(*s,kind ? EffectKind::shock : EffectKind::stimulus);
    return s->stimulus;
}
// Acquire with request 0. Only the returned handle can release this scope.
int PartnerHold(Tag *, int token, int kind, int request)
{
    std::lock_guard g(lock);
    if (!token || token != partner.token) return 0;
    if (kind == 2)
    {
        if (request <= 0 || partner.interrupted || partner.stats.pulse != request ||
            partner.decayHold || partner.holdAfterPulse) return 0;
        return partner.holdAfterPulse = request;
    }
    if (kind != 0 && kind != 1) return 0;
    if (!kind && partner.holdAfterPulse)
        return request == partner.holdAfterPulse ? std::exchange(partner.holdAfterPulse,0) : 0;
    auto &handle = kind ? partner.wheelHold : partner.decayHold;
    if (request) return request == handle ? std::exchange(handle,0) : 0;
    if (partner.interrupted || handle) return 0;
    return handle = nextRequest();
}
// Flat stimulus. Return the post-action reading under the meter lock.
float PartnerTouch(Tag *, int token, RE::Actor *who, int zone, float points)
{
    std::lock_guard g(lock);
    auto s = resolve(token,who);
    if (s != &partner.stats || !acceptsWork() || !validZone(zone) ||
        !std::isfinite(points) || points <= 0 || points > 100 || s->level >= 100 ||
        s->performance || s->orgasmDeferred || s->resisting || s->edgeTime > 0 ||
        s->pulse || s->vibStrength) return -1.f;
    s->stimulus = nextRequest();
    s->level = std::min(100.f, s->level + points);
    partner.accepted(*s,EffectKind::stimulus);
    return s->level;
}
int PartnerProbe(Tag *, int token, RE::Actor *who, int zone, float points, float bonus, bool maximize)
{
    std::lock_guard g(lock);
    auto s = resolve(token,who);
    if (s != &partner.stats || !acceptsWork() || !validZone(zone) ||
        !std::isfinite(points) || points <= 0 || points > 100 || !std::isfinite(bonus) || bonus < 0 ||
        s->performance || s->orgasmDeferred || s->resisting || s->edgeTime > 0 || s->pulse ||
        s->vibStrength || s->level + points >= 100.f) return 0;
    auto &current = s->interactSensitivity[zone];
    current = maximize ? ini.zoneCaps[zone] : std::min(ini.zoneCaps[zone], current + bonus);
    s->level += points;
    partner.accepted(*s,EffectKind::probe);
    return s->stimulus = nextRequest();
}
static int startPartner(int token, PartnerCommand command, float chance, float seconds, bool cutting)
{
    std::lock_guard g(lock);
    auto who = TrackedPartner(nullptr);
    if (!who || !token || token != partner.token) return 0;
    auto &s = partner.stats;
    auto &e = partner.effort;
    if (command == PartnerCommand::stop)
    {
        e = {};
        s.commanded = false;
        resist(false,false,s);
        return token;
    }
    if (!acceptsWork() || fraction(who) <= 0 || e.id || s.commanded || s.resisting) return 0;
    if (command == PartnerCommand::resist) { s.commanded = true; return token; }
    const auto mode = partnerMode(command);
    if (!(mode == Effort::probability && chance > 0 && std::isfinite(chance)) &&
        !(mode == Effort::timed && seconds > 0 && std::isfinite(seconds))) return 0;
    e.id = nextRequest();
    e.mode = mode;
    e.chance = chance;
    e.duration = seconds;
    e.cost = effortCost(who,s,mode == Effort::timed ? CostIndex::pick : CostIndex::probability,cutting);
    return e.id;
}
int PartnerEffort(Tag *, int token, int mode, float chance, float seconds)
{
    return startPartner(token,static_cast<PartnerCommand>(mode),chance,seconds,false);
}
int PartnerCut(Tag *, int token, float chance)
{
    // A cut remains a mode-1 request for ClaimEffort, StopEffortIf and saves.
    return startPartner(token,PartnerCommand::probability,chance,0.f,true);
}
bool StopEffortIf(Tag *, int token, int request, int mode)
{
    std::lock_guard g(lock);
    auto &e = partner.effort;
    if (!token || token != partner.token || request <= 0 || request != e.id ||
        !matchesEffort(e.mode,mode)) return false;
    e = {};
    return true;
}
// One lock protects both the outcome and retirement. A cancellation cannot
// erase an effort that reached success between a script poll and the stop.
int ClaimEffort(Tag *, int token, int request, int mode, bool interrupt)
{
    std::lock_guard g(lock);
    auto &e = partner.effort;
    if (!token || token != partner.token || request <= 0 || request != e.id ||
        !matchesEffort(e.mode,mode)) return effortResult::interrupted;
    const int result = e.result;
    if (result == effortResult::running && !interrupt) return effortResult::running;
    e = {};
    return result == effortResult::running ? effortResult::interrupted : result;
}
int EffortResult(Tag *, int token, int id)
{
    std::lock_guard g(lock);
    return token && token == partner.token && id && id == partner.effort.id ? partner.effort.result : effortResult::interrupted;
}
PairClock pairClock(RE::Actor *player, RE::Actor *who)
{
    if (!who || who->IsDead() || player->IsDead() || who->IsInCombat() || player->IsInCombat() ||
        !setting("OrgasmEnabled")) return PairClock::interrupted;
    if (partner.paused || partner.interrupted || !who->Is3DLoaded() || meter.sexScene)
        return PairClock::suspended;
    auto faction = RE::TESForm::LookupByID<RE::TESFaction>(meter.sceneFaction);
    return faction && who->IsInFaction(faction) ? PairClock::suspended : PairClock::running;
}
void tickPair(RE::Actor *who, PairClock clock, float dt, bool menu)
{
    if (!partner.token || partner.restoring) return;
    auto &s = partner.stats;
    // Preserve the interruption even if combat began and ended while separated.
    if (clock == PairClock::interrupted)
    {
        partner.interrupted = true;
        stopPulse(meter,pulseStatus::interrupted);
        stopPulse(s,pulseStatus::interrupted);
        partner.effort = {};
        s.commanded = false;
        resist(false,false,s);
        return;
    }
    if (clock != PairClock::running || dt <= 0) return;
    refreshEquipmentStats(who,s);
    partner.elapsed += dt;
    stepMeter(who,dt,s,partner.effort);
    // PartnerEffort only schedules struggle and simulated picking. Both use the running pair clock.
    stepAction(who,dt,s,partner.effort);
}
#include "PulseBridge.inl"

bool WornLayerBlocks(Tag *, RE::Actor* who, RE::BGSKeyword* layer, RE::BGSKeyword* opening)
{
    if (!who || !layer) return true;
    bool found=false, blocked=false;
    visitWornArmor(who,[&](RE::TESObjectARMO *piece) {
        if (!piece->HasKeyword(layer)) return;
        found=true;
        blocked |= !opening || !piece->HasKeyword(opening);
    });
    return !found || blocked;
}

bool bind(RE::BSScript::IVirtualMachine *vm)
{
    // Game VM dispatch only. Never enable parallel tasklet execution for these sinks.
    vm->RegisterFunction("WornLayerBlocks", "BSSDeviceLibrary", WornLayerBlocks, false);
    vm->RegisterFunction("StagePlayerSignal", "BSSDeviceLibrary", StagePlayerSignal, false);
    vm->RegisterFunction("BeginPlayerSignal", "BSSDeviceLibrary", BeginPlayerSignal, false);
    vm->RegisterFunction("EndPlayerSignal", "BSSDeviceLibrary", EndPlayerSignal, false);
    vm->RegisterFunction("PresentPulse", "BSSMeterEvents", PresentPulse, false);
    vm->RegisterFunction("ReplacePulse", "BSSMeterEvents", ReplacePulse, false);
    vm->RegisterFunction("EndPulse", "BSSMeterEvents", EndPulse, false);
    vm->RegisterFunction("CancelPairPulses", "BSSMeterEvents", CancelPairPulses, false);
    vm->RegisterFunction("CheckPulseRanks", "BSSMeterEvents", CheckPulseRanks, false);
    vm->RegisterFunction("SceneOrgasm", "BSSMeterEvents", SceneOrgasm);
    vm->RegisterFunction("ExpectDeviceEcho", "BSSMeterEvents", ExpectDeviceEcho);
    vm->RegisterFunction("DeviceOrgasm", "BSSMeterEvents", DeviceOrgasm);
    vm->RegisterFunction("PlayerBinding", "BSSMeterEvents", PlayerBinding);
    vm->RegisterFunction("Ready", "BSSMeterEvents", MeterReady);
    escape::bindPrivate(vm);
    vm->RegisterFunction("StartAutoEscape","BSSPickNative",StartAutoEscape);
    vm->RegisterFunction("PartnerCut","BSSPickNative",PartnerCut);
    vm->RegisterFunction("MenuStatus", "BSSPickNative", menu::status);
    vm->RegisterFunction("InventoryVisit", "BSSPickNative", menu::inventoryVisit);
    vm->RegisterFunction("CloseInventory", "BSSPickNative", menu::closeInventory);
    vm->RegisterFunction("ClaimFurnitureAction", "BSSPickNative", menu::claimFurniture);
    vm->RegisterFunction("ClaimMenuAction", "BSSPickNative", menu::claim);
    vm->RegisterFunction("Note", "BSSPickNative", EscapeNote);
    vm->RegisterFunction("UntieMessage", "BSSPickNative", UntieMessage);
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
    BIND(PartnerScene);
    BIND(SceneStarted);
    BIND(BindPartner);
    BIND(ResumePartner);
    BIND(ReleasePartner);
    BIND(TrackedPartner);
    BIND(CachePartnerArousal);
    BIND(ActorMetric);
    BIND(StartPulse);
    BIND(StartDeniedPulse);
    BIND(ConfirmPulse);
    BIND(PulseStatus);
    BIND(ApplyStimulus);
    BIND(PartnerHold);
    BIND(PartnerTouch);
    BIND(PartnerProbe);
    BIND(PartnerEffort);
    BIND(StopEffortIf);
    BIND(EffortResult);
    BIND(ClaimEffort);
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
