#include "Core.h"

namespace bss
{
float spend(RE::Actor *p, float n)
{
    float amount = std::clamp(n, 0.f, std::max(0.f, p->AsActorValueOwner()->GetActorValue(stamina)));
    if (amount > 0)
    {
        auto applyDamage = [amount]<class Values>(Values *values) {
            if constexpr (requires { values->RestoreActorValue(damage, stamina, -amount); })
                values->RestoreActorValue(damage, stamina, -amount);
            else
                values->ModActorValue(damage, stamina, -amount);
        };
        applyDamage(p->AsActorValueOwner());
    }
    return amount;
}
float spendEffort(RE::Actor *p, float amount, double &remainder)
{
    auto values = p->AsActorValueOwner();
    float before = values->GetActorValue(stamina);
    double due = std::min<double>(before, amount + remainder);
    spend(p, static_cast<float>(due));
    float paid = before - values->GetActorValue(stamina);
    remainder = due - paid;
    return paid;
}
float staminaCapacity(RE::Actor *p)
{
    return std::max(0.f, p->AsActorValueOwner()->GetActorValue(stamina) - p->GetActorValueModifier(damage, stamina));
}
float fraction(RE::Actor *p)
{
    float current = p->AsActorValueOwner()->GetActorValue(stamina);
    float max = staminaCapacity(p);
    return max > 0 ? std::clamp(current / max, 0.f, 1.f) : 0;
}
bool roll(RE::Actor *p, float dt, Meter &state, Action &job)
{
    double q = std::clamp(job.chance * std::max(fraction(p), ini.minStaminaChanceFactor) * multiplier(state), 0.f, 1.f);
    return q >= 1 || std::generate_canonical<double, 32>(rng) < -std::expm1(dt * std::log1p(-q));
}
void stepAction(RE::Actor *p, float dt, Meter &state, Action &job)
{
    if (!job.id || job.result != -2 || job.mode == 0)
        return;
    if (&state == &meter && cancel)
    {
        job.result = 0;
        return;
    }
    if (job.mode == 3)
    {
        job.elapsed += dt;
        if (job.elapsed >= job.duration)
            job.result = 1;
        return;
    }
    while (dt > 0 && job.result == -2)
    {
        float interval = setting("StruggleRollInterval");
        float until = job.mode == 1 ? std::max(0.f, interval - job.rollElapsed)
                                       : std::max(0.f, job.duration - job.elapsed);
        float available = job.cost <= 0 ? dt + 1.f : std::max(0.f, p->AsActorValueOwner()->GetActorValue(stamina)) / job.cost;
        float step = std::min({dt, until, available});
        spendEffort(p, step * job.cost, job.staminaRemainder);
        job.elapsed += step;
        job.rollElapsed += step;
        dt -= step;
        bool empty = step >= available;
        if (job.mode == 1 && (step >= until || empty))
        {
            if (job.rollElapsed > 0 && roll(p, job.rollElapsed, state, job))
                job.result = 1;
            job.rollElapsed = 0;
        }
        else if (job.mode == 2 && (step >= until || (empty && until - step < 0.0001f)))
            job.result = 1;
        if (empty && job.result == -2)
        {
            if (&state == &meter) gate = true;
            job.result = 0;
        }
    }
}
void stepPick(RE::Actor *p, RE::UI *ui, float dt)
{
    if (action.result != -2)
        return;
    auto ref = RE::TESForm::LookupByID<RE::TESObjectREFR>(action.pick);
    if (!ref)
    {
        action.result = -1;
        return;
    }
    bool menuOpen = ui->IsMenuOpen("Lockpicking Menu");
    bool ours = false;
    if (menuOpen)
    {
        const auto target = RE::LockpickingMenu::GetTargetReference();
        ours = target && &*target == ref;
    }
    // Expire only while still open. A slow Papyrus close callback must not
    // turn a genuine exit into a retry.
    if (menuOpen && action.exitRequested && Clock::now() - action.exitAt > std::chrono::milliseconds(250))
        action.exitRequested = false;
    if (!ref->IsLocked())
    {
        action.result = 1;
        if (ours)
            closeMenu("Lockpicking Menu");
        return;
    }
    // The UI can briefly lose its target while remaining open. Never retire
    // our lock on an ambiguous frame or issue a hide against another lock.
    action.menuAbsent = menuOpen ? 0.f : action.menuAbsent + dt;
    if (!ours)
    {
        // Allow the Papyrus tracker to inspect the closed menu first.
        if (action.opened && !menuOpen && action.menuAbsent >= .5f)
        {
            action.menuClosed = true;
            action.result = -1;
        }
        return;
    }
    // Sample while the owned menu is still alive. Its final inventory update
    // may not be visible to Papyrus until after the close callback.
    if (auto menu = ui->GetMenu<RE::LockpickingMenu>())
    {
        const auto &data = menu->GetRuntimeData2();
        action.brokenPicks = std::max(action.brokenPicks, data.numBrokenPicks);
    }
    if (!action.opened)
    {
        if (action.elapsed == 0.f)
            action.pickStart = action.pickLast = p->AsActorValueOwner()->GetActorValue(stamina);
        action.opened = true;
        return;
    }
    if (ui->numPausesGame > 1 || ui->IsMenuOpen("Console") || ui->IsMenuOpen("Journal Menu") ||
        ui->IsMenuOpen("MessageBoxMenu") || ui->IsMenuOpen("TweenMenu"))
        return;
    float step = std::min(dt, action.duration - action.elapsed);
    const float before = p->AsActorValueOwner()->GetActorValue(stamina);
    spendEffort(p, action.cost * step / ini.lockpickStaminaDivisor, action.staminaRemainder);
    action.elapsed += step;
    if (action.elapsed >= action.duration)
    {
        if (!ref->IsLocked())
            action.result = 1;
        else
        {
            spend(p, p->AsActorValueOwner()->GetActorValue(stamina));
            gate = true;
            action.result = 0;
        }
        closeMenu("Lockpicking Menu");
    }
    action.pickLast = p->AsActorValueOwner()->GetActorValue(stamina);
    action.pickSpent += before - action.pickLast;
}

} // namespace bss
