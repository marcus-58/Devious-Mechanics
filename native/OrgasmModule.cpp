#include "Core.h"

namespace bss
{
// Cutting shares the paired probability action and NPC clamp with struggle.
float effortCost(RE::Actor *p, Meter &state, CostIndex index, bool cutting)
{
    float raw = setting(index == CostIndex::resist ? "ResistStaminaCost" : index == CostIndex::pick ? "AutoPickCost" :
                        cutting ? "AutoCutCost" : "AutoStruggleCost");
    if (index == CostIndex::pick) raw /= ini.lockpickStaminaDivisor;
    if (&state == &meter || raw <= 0) return raw;
    auto cap = staminaCapacity(p);
    float low = index == CostIndex::resist ? .025f : index == CostIndex::probability ? .05f : .01f;
    return std::clamp(raw, cap * low, cap * (index == CostIndex::pick ? .03f : low * 2));
}
float efficiency(Meter &state)
{
    double h = setting("ResistHalfLifeSeconds"), t = state.resistTime, min = setting("ResistEfficiencyMin");
    return static_cast<float>(min + (1 - min) * h * h / (h * h + t * t));
}
float vibratorMultiplier(Meter &state)
{
    return state.keywordsReady ? state.vibratorMult : state.fallbackMult;
}
float vibrationInput(int strength, Meter &state)
{
    if (strength < 1 || strength > 5)
        return 0.f;
    const float weight = vibratorMultiplier(state);
    return weight > 0.f && std::isfinite(weight) ? strength * weight : 0.f;
}
float vibrationRate(float input, Meter &state)
{
    if (input <= 0.f || !setting("OrgasmEnabled"))
        return 0.f;
    return setting("IncreaseBaseSpeed") * (ini.arousalBaseFactor + ini.arousalScaleFactor * state.arousal) * input * sensitivity(state);
}
float resistRate(Meter &state)
{
    return setting("OrgasmEnabled") ? setting("ResistBaseSpeed") * efficiency(state) : 0.f;
}
float multiplier(Meter &state)
{
    if (!setting("OrgasmEnabled"))
        return 1;
    return state.performance ? ini.orgasmAnimPenaltyMult : 1 - state.level * ini.orgasmPenaltyPerPercent;
}
void resist(bool on, bool transition, Meter &state)
{
    if (state.resisting == on)
        return;
    auto &charge = state.resistCharge;
    if (on)
        charge = {};
    else
        spdlog::info("Resist end: active={:.3f}s, stamina={:.2f}->{:.2f}, charged={:.3f}, remainder={:.4f}, suppressed={:.2f}, state={:.2f}",
                     charge.seconds, charge.initial, charge.last, charge.charged, charge.remainder, charge.suppressed, state.level);
    state.resisting = on;
    state.soundTime = 0;
    if (on) ++state.starts;
    if (&state != &meter)
    {
        partnerEvent(on ? "resist" : "release", partner.token);
        return;
    }
    if (!transition)
        send("BSS_Internal", on ? "start" : "stop");
    send("BSS_ResistStateChanged", "", on ? 1.f : 0.f);
}
// Full-meter decisions share one visit. Magic effects stay live, independent
// of the periodic equipment snapshot and of the order armor was equipped.
struct EquipmentEffect {
    RE::BGSKeyword *keyword;
    bool found;
    EquipmentEffect(RE::Actor *actor, RE::FormID id) :
        keyword(id ? RE::TESForm::LookupByID<RE::BGSKeyword>(id) : nullptr),
        found(keyword && actor->AsMagicTarget()->HasMagicEffectWithKeyword(keyword,0)) {}
    void check(auto *form)
    {
        if (!found && keyword && form->HasKeyword(keyword)) found = true;
    }
};
static void checkWornEffects(RE::Actor *actor, auto &...effects)
{
    const auto done = [&] { return ((effects.found || !effects.keyword) && ...); };
    if (done()) return;
    visitWornArmor(actor,[&](RE::TESObjectARMO *armor) {
        if (done()) return;
        (effects.check(armor), ...);
        if (armor->formEnchanting && !done())
            for (auto effect : armor->formEnchanting->effects)
                if (effect && effect->baseEffect)
                    (effects.check(effect->baseEffect), ...);
    });
}
bool hasKeyword(RE::Actor *p, RE::FormID id)
{
    EquipmentEffect effect(p,id);
    checkWornEffects(p,effect);
    return effect.found;
}
void interruptResist(Meter &state)
{
    resist(false, false, state);
    if (&state != &meter) { state.commanded = false; return; }
    int key = static_cast<int>(setting("ResistKey"));
    if (key >= 0 && static_cast<size_t>(key) < keys.size())
    {
        // Sampling a held keyboard key must not undo exhaustion or a shock.
        if (key == state.heldKeyboardKey)
            state.releaseRequired = key;
        keys[key] = false;
    }
}
void applyPendingShock(RE::Actor *p, Meter &state)
{
    int kind = std::exchange(state.pendingShock, 0);
    if (!kind || state.shockCooldown > 0.f)
        return;
    state.shockCooldown = ini.shockCooldown;
    bool stim = kind > 0 && hasKeyword(p, state.electroStim);
    kind = std::abs(kind);
    float delta = stim ? (kind == 2 ? ini.electroStimHeavy : ini.electroStimLight) * sensitivity(state)
                       : (kind == 2 ? ini.shockPunishHeavy : ini.shockPunishLight);
    if (!stim)
    {
        interruptResist(state);
        state.edgeTime = 0.f;
    }
    if (!(state.orgasmDeferred && state.deferFlashed))
        state.level = std::clamp(state.level + delta, 0.f, 100.f);
    if (&state != &meter) { partnerEvent("shock", state.stimulus); return; }
    flashHud();
    send("BSS_Shocked", stim ? "electrostim" : "punish", delta);
}
void edge(Meter &state)
{
    state.edgeTime = ini.edgeBounceDuration;
    ++state.edges;
    if (&state != &meter) {
        if (state.pulse && state.pulse == partner.denialPulse) partner.lastDeniedEdge = state.edges;
        partnerEvent("edge", state.stimulus);
        return;
    }
    send("BSS_Internal", "edge");
    send("BSS_Edged");
    flashHud();
}
void finish(RE::Actor *p, bool blocked, Meter &state, Action &job, int causingPulse)
{
    if (state.denial || (&state == &partner.stats && state.pulse && state.pulse == partner.denialPulse))
    {
        edge(state);
        return;
    }
    EquipmentEffect shock(p,state.shockOnFull), only(p,state.edgeOnly), randomEdge(p,state.edgeRandom);
    if (!shock.found) checkWornEffects(p,shock,only,randomEdge);
    if (shock.found)
    {
        interruptResist(state);
        state.level = std::max(0.f, state.level + ini.shockOnFullDelta);
        state.deferFlashed = false;
        state.shockCooldown = ini.shockCooldown;
        if (&state != &meter) { partnerEvent("fullShock", state.stimulus); return; }
        flashHud();
        send("BSS_Shocked", "full", ini.shockOnFullDelta);
        send("BSS_Internal", "shock");
        return;
    }
    if (only.found || (randomEdge.found && std::bernoulli_distribution(ini.edgeRandomChance)(rng)))
    {
        edge(state);
        return;
    }
    const int presentation =
        state.sexScene || p->GetCurrentScene() || state.performance
            ? 2
            : (blocked || p->IsSneaking() || p->AsActorState()->IsSwimming() || p->IsInCombat() ? 1 : 0);
    resist(false, presentation == 0, state);
    state.level = state.resistTime = 0;
    state.interactSensitivity.fill(0.f);
    state.deferFlashed = false;
    state.finishPulse = causingPulse;
    ++state.finishes;
    if (job.id && (&state == &meter || job.result == effortResult::running))
        job.result = effortResult::interrupted;
    if (&state != &meter)
    {
        state.commanded = false;
        partnerEvent("orgasm", state.stimulus);
        return;
    }
    escape::interrupt();
    if (presentation == 0) state.performance = true;
    if (presentation == 1)
        spend(p, ini.suppressedOrgasmStaminaCost);
    send("BSS_Orgasm");
    send("BSS_Internal", "finish", float(presentation));
}
void finishOrDefer(RE::Actor *p, bool blocked, Meter &state, Action &job, int causingPulse = 0)
{
    if (!state.orgasmDeferred)
    {
        finish(p, blocked, state, job, causingPulse);
        return;
    }
    resist(false, false, state);
    state.level = 100.f;
    if (!state.deferFlashed)
    {
        state.deferFlashed = true;
        flashHud();
    }
}
static void integrate(RE::Actor *p, float dt, Meter &state, Action &job, bool menu, bool holdPulse)
{
    state.shockCooldown = std::max(0.f, state.shockCooldown - dt);
    if (!setting("OrgasmEnabled") || p->IsDead())
    {
        state.pendingShock = 0;
        resist(false, false, state);
        return;
    }
    applyPendingShock(p, state);
    if (state.orgasmDeferred && (state.deferElapsed += dt) >= ini.deferredMaxSeconds)
    {
        state.orgasmDeferred = false;
        state.deferFlashed = false;
        state.deferElapsed = 0.f;
    }
    if (state.level >= 100 && state.edgeTime <= 0)
    {
        finishOrDefer(p, menu, state, job);
        return;
    }
    if (state.edgeTime > 0)
    {
        state.edgeTime = std::max(0.f, state.edgeTime - dt);
        const float ratio = std::min(1.f, state.edgeTime / ini.edgeBounceDuration);
        state.level = std::lerp(ini.edgeBounceFloor, 100.f, ratio);
        return;
    }
    // A saved paired signal cannot accrue gain, its floor or finish credit while held.
    const int strength = holdPulse ? 0 : state.vibStrength;
    float external = state.pulse && strength ? state.supplement : 0.f;
    bool mixed = false;
    for (auto &[key, rate] : state.channels)
    {
        external += rate;
        mixed |= rate > 0.f;
    }
    const float vibration = vibrationInput(strength, state);
    const float natural = vibrationRate(vibration, state);
    const float gain = (natural > 0.f ? std::max(natural, state.solo.minimum) : 0.f) + external;
    int keyCode = static_cast<int>(setting("ResistKey"));
    bool held = &state != &meter ? state.commanded : keyCode >= 0 && static_cast<size_t>(keyCode) < keys.size() && keys[static_cast<size_t>(keyCode)];
    // A return stroke is free. Resistance still needs the usual meter and actor conditions.
    const bool free = !job.id || (&state == &meter && escape::permitsResist());
    bool can = held && !menu && free && !state.performance && !p->IsInCombat() && !p->AsActorState()->IsSwimming() && !p->IsOnMount() &&
               !p->GetCurrentScene() && !state.sexScene && p->AsActorValueOwner()->GetActorValue(stamina) > 0 &&
               (state.level > 0 || gain > 0);
    resist(can, false, state);
    float suppress = 0;
    if (can)
    {
        float cost = effortCost(p,state,CostIndex::resist);
        auto &charge = state.resistCharge;
        const float energy = p->AsActorValueOwner()->GetActorValue(stamina);
        if (charge.seconds == 0.f)
            charge.initial = energy;
        float seconds = cost > 0 ? std::min(dt, energy / cost) : dt;
        suppress = seconds * resistRate(state);
        state.resistTime += seconds;
        charge.seconds += seconds;
        charge.suppressed += suppress;
        if (cost > 0)
            charge.charged += spendEffort(p, cost * seconds, charge.remainder);
        charge.last = p->AsActorValueOwner()->GetActorValue(stamina);
        state.soundTime += seconds;
        if (state.soundTime >= ini.resistMoanInterval)
        {
            state.soundTime = 0;
            if (&state == &meter) send("BSS_Internal", "sound");
        }
    }
    state.level = std::clamp(state.level + gain * dt - suppress, 0.f, 100.f);
    if (can && state.resistCharge.last <= 0)
        interruptResist(state);
    if (!can && vibration <= 0 && external <= 0 && (&state != &partner.stats || !partner.decayHold))
    {
        float floor = state.arousal * .01f * setting("DecayFloorMax");
        if (state.level > floor)
            state.level = std::max(floor, state.level - dt * setting("NaturalDecaySpeed"));
    }
    if (state.level >= 100)
        finishOrDefer(p, menu, state, job, !mixed && vibration > 0 ? state.pulse : 0);
}

void stepMeter(RE::Actor *p, float dt, Meter &state, Action &job, bool menu, bool holdPulse)
{
    // Losing the last weighted source cancels its floor before the next
    // integration step. A previous implementation credited one phantom tick.
    if (state.solo.minimum > 0.f && (!state.keywordsReady || state.vibratorMult <= 0.f ||
            !setting("OrgasmEnabled") || p->IsDead())) {
        state.solo = {};
        state.vibStrength = 0;
    }
    if (!holdPulse && state.pulse && state.keywordsReady && state.vibratorMult <= 0)
        stopPulse(state,pulseStatus::interrupted);
    // A pulse expires on its own actor's timeline. Neither effort nor the
    // shared clock is stepped here. Sample the result before any later input.
    if (!state.pulse || holdPulse) {
        integrate(p,dt,state,job,menu,holdPulse);
        return;
    }
    const int request = state.pulse;
    const float activeTime = std::min(dt,state.remaining);
    integrate(p,activeTime,state,job,menu,false);
    if (state.pulse == request && (state.remaining -= activeTime) <= 0.f) {
        spdlog::info("Paired pulse ended actor={} menu={} lostSource=false", &state == &meter ? "player" : "partner",menu);
        stopPulse(state,pulseStatus::completed);
    }
    if (dt > activeTime)
        integrate(p,dt-activeTime,state,job,menu,false);
}

} // namespace bss
