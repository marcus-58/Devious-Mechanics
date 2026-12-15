#include "Core.h"

namespace bss
{
float efficiency()
{
    double h = setting("ResistHalfLifeSeconds"), t = meter.resistTime, min = setting("ResistEfficiencyMin");
    return static_cast<float>(min + (1 - min) * h * h / (h * h + t * t));
}
float vibratorMultiplier()
{
    return meter.keywordsReady ? meter.vibratorMult : meter.fallbackMult;
}
float vibrationInput(int strength)
{
    if (strength < 1 || strength > 5)
        return 0.f;
    const float weight = vibratorMultiplier();
    return weight > 0.f && std::isfinite(weight) ? strength * weight : 0.f;
}
float vibrationRate(float input)
{
    if (input <= 0.f || !setting("OrgasmEnabled"))
        return 0.f;
    return setting("IncreaseBaseSpeed") * (ini.arousalBaseFactor + ini.arousalScaleFactor * meter.arousal) * input * sensitivity();
}
float resistRate()
{
    return setting("OrgasmEnabled") ? setting("ResistBaseSpeed") * efficiency() : 0.f;
}
float multiplier()
{
    if (!setting("OrgasmEnabled"))
        return 1;
    return meter.performance ? ini.orgasmAnimPenaltyMult : 1 - meter.level * ini.orgasmPenaltyPerPercent;
}
void resist(bool on, bool transition)
{
    if (meter.resisting == on)
        return;
    auto &charge = meter.resistCharge;
    if (on)
        charge = {};
    else
        spdlog::info("Resist end: active={:.3f}s, stamina={:.2f}->{:.2f}, charged={:.3f}, remainder={:.4f}, suppressed={:.2f}, meter={:.2f}",
                     charge.seconds, charge.initial, charge.last, charge.charged, charge.remainder, charge.suppressed, meter.level);
    meter.resisting = on;
    meter.soundTime = 0;
    if (!transition)
        send("BSS_Internal", on ? "start" : "stop");
    send("BSS_ResistStateChanged", "", on ? 1.f : 0.f);
}
bool hasKeyword(RE::PlayerCharacter *p, RE::FormID id)
{
    auto keyword = id ? RE::TESForm::LookupByID<RE::BGSKeyword>(id) : nullptr;
    if (!keyword)
        return false;
    if (p->AsMagicTarget()->HasMagicEffectWithKeyword(keyword, 0))
        return true;
    auto inventory = p->GetInventory([](RE::TESBoundObject &item) { return item.IsArmor(); });
    for (auto &[item, entry] : inventory)
    {
        if (entry.first <= 0 || !entry.second || !entry.second->IsWorn())
            continue;
        auto armor = item->As<RE::TESObjectARMO>();
        if (armor->HasKeyword(keyword))
            return true;
        if (armor->formEnchanting)
            for (auto effect : armor->formEnchanting->effects)
                if (effect && effect->baseEffect && effect->baseEffect->HasKeyword(keyword))
                    return true;
    }
    return false;
}
void interruptResist()
{
    resist(false);
    int key = static_cast<int>(setting("ResistKey"));
    if (key >= 0 && static_cast<size_t>(key) < keys.size())
    {
        // Sampling a held keyboard key must not undo exhaustion or a shock.
        if (key == meter.heldKeyboardKey)
            meter.releaseRequired = key;
        keys[key] = false;
    }
}
void applyPendingShock(RE::PlayerCharacter *p)
{
    int kind = std::exchange(meter.pendingShock, 0);
    if (!kind || meter.shockCooldown > 0.f)
        return;
    meter.shockCooldown = ini.shockCooldown;
    bool stim = hasKeyword(p, meter.electroStim);
    float delta = stim ? (kind == 2 ? ini.electroStimHeavy : ini.electroStimLight) * sensitivity()
                       : (kind == 2 ? ini.shockPunishHeavy : ini.shockPunishLight);
    if (!stim)
    {
        interruptResist();
        meter.edgeTime = 0.f;
    }
    if (!(meter.orgasmDeferred && meter.deferFlashed))
        meter.level = std::clamp(meter.level + delta, 0.f, 100.f);
    flashHud();
    send("BSS_Shocked", stim ? "electrostim" : "punish", delta);
}
void edge()
{
    meter.edgeTime = ini.edgeBounceDuration;
    send("BSS_Internal", "edge");
    send("BSS_Edged");
    flashHud();
}
void finish(RE::PlayerCharacter *p, bool blocked)
{
    if (meter.denial)
    {
        edge();
        return;
    }
    if (hasKeyword(p, meter.shockOnFull))
    {
        interruptResist();
        meter.level = std::max(0.f, meter.level + ini.shockOnFullDelta);
        meter.deferFlashed = false;
        meter.shockCooldown = ini.shockCooldown;
        flashHud();
        send("BSS_Shocked", "full", ini.shockOnFullDelta);
        send("BSS_Internal", "shock");
        return;
    }
    if (hasKeyword(p, meter.edgeOnly) ||
        (hasKeyword(p, meter.edgeRandom) && std::bernoulli_distribution(ini.edgeRandomChance)(rng)))
    {
        edge();
        return;
    }
    const int presentation =
        meter.sexScene || p->GetCurrentScene() || meter.performance
            ? 2
            : (blocked || p->IsSneaking() || p->AsActorState()->IsSwimming() || p->IsInCombat() ? 1 : 0);
    resist(false, presentation == 0);
    meter.level = meter.resistTime = 0;
    meter.interactSensitivity.fill(0.f);
    meter.deferFlashed = false;
    if (presentation == 0)
        meter.performance = true;
    if (action.id)
        action.result = -1;
    if (presentation == 1)
        spend(p, ini.suppressedOrgasmStaminaCost);
    send("BSS_Orgasm");
    send("BSS_Internal", "finish", float(presentation));
}
void finishOrDefer(RE::PlayerCharacter *p, bool blocked)
{
    if (!meter.orgasmDeferred)
    {
        finish(p, blocked);
        return;
    }
    resist(false);
    meter.level = 100.f;
    if (!meter.deferFlashed)
    {
        meter.deferFlashed = true;
        flashHud();
    }
}
void stepMeter(RE::PlayerCharacter *p, float dt, bool blocked)
{
    if (!blocked)
        meter.shockCooldown = std::max(0.f, meter.shockCooldown - dt);
    if (!setting("OrgasmEnabled") || p->IsDead())
    {
        meter.pendingShock = 0;
        resist(false);
        return;
    }
    applyPendingShock(p);
    if (!blocked && meter.orgasmDeferred && (meter.deferElapsed += dt) >= ini.deferredMaxSeconds)
    {
        meter.orgasmDeferred = false;
        meter.deferFlashed = false;
        meter.deferElapsed = 0.f;
    }
    if (meter.level >= 100 && meter.edgeTime <= 0)
    {
        finishOrDefer(p, blocked);
        return;
    }
    if (blocked)
    {
        resist(false);
        return;
    }
    if (meter.edgeTime > 0)
    {
        meter.edgeTime = std::max(0.f, meter.edgeTime - dt);
        const float ratio = std::min(1.f, meter.edgeTime / ini.edgeBounceDuration);
        meter.level = std::lerp(ini.edgeBounceFloor, 100.f, ratio);
        return;
    }
    float external = 0;
    for (auto &[key, rate] : meter.channels)
        external += rate;
    const float vibration = vibrationInput(meter.vibStrength);
    const float gain = vibrationRate(vibration) + external;
    int keyCode = static_cast<int>(setting("ResistKey"));
    bool held = keyCode >= 0 && static_cast<size_t>(keyCode) < keys.size() && keys[static_cast<size_t>(keyCode)];
    bool can = held && !action.id && !meter.performance && !p->IsInCombat() && !p->AsActorState()->IsSwimming() && !p->IsOnMount() &&
               !p->GetCurrentScene() && !meter.sexScene && p->AsActorValueOwner()->GetActorValue(stamina) > 0 &&
               (meter.level > 0 || gain > 0);
    resist(can);
    float suppress = 0;
    if (can)
    {
        float cost = setting("ResistStaminaCost");
        auto &charge = meter.resistCharge;
        const float energy = p->AsActorValueOwner()->GetActorValue(stamina);
        if (charge.seconds == 0.f)
            charge.initial = energy;
        float seconds = cost > 0 ? std::min(dt, energy / cost) : dt;
        suppress = seconds * resistRate();
        meter.resistTime += seconds;
        charge.seconds += seconds;
        charge.suppressed += suppress;
        if (cost > 0)
            charge.charged += spendEffort(p, cost * seconds, charge.remainder);
        charge.last = p->AsActorValueOwner()->GetActorValue(stamina);
        meter.soundTime += seconds;
        if (meter.soundTime >= ini.resistMoanInterval)
        {
            meter.soundTime = 0;
            send("BSS_Internal", "sound");
        }
    }
    meter.level = std::clamp(meter.level + gain * dt - suppress, 0.f, 100.f);
    if (can && meter.resistCharge.last <= 0)
        interruptResist();
    if (!can && vibration <= 0 && external <= 0)
    {
        float floor = meter.arousal * .01f * setting("DecayFloorMax");
        if (meter.level > floor)
            meter.level = std::max(floor, meter.level - dt * setting("NaturalDecaySpeed"));
    }
    if (meter.level >= 100)
        finishOrDefer(p, false);
}

} // namespace bss
