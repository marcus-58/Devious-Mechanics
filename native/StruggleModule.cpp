#include "Core.h"
#include "WearablePick.h"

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
float spendEffort(RE::Actor *p, double amount, double &remainder)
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
    if (!job.id || job.result != effortResult::running || job.mode == Effort::reserved)
        return;
    if (&state == &meter && cancel)
    {
        job.result = effortResult::unsuccessful;
        return;
    }
    if (job.mode == Effort::search)
    {
        job.elapsed += dt;
        if (job.elapsed >= job.duration)
            job.result = effortResult::succeeded;
        return;
    }
    while (dt > 0 && job.result == effortResult::running)
    {
        float interval = setting("StruggleRollInterval");
        float until = job.mode == Effort::probability ? std::max(0.f, interval - job.rollElapsed)
                                       : std::max(0.f, job.duration - job.elapsed);
        float available = job.cost <= 0 ? dt + 1.f : std::max(0.f, p->AsActorValueOwner()->GetActorValue(stamina)) / job.cost;
        float step = std::min({dt, until, available});
        spendEffort(p, step * job.cost, job.staminaRemainder);
        job.elapsed += step;
        job.rollElapsed += step;
        dt -= step;
        bool empty = step >= available;
        if (job.mode == Effort::probability && (step >= until || empty))
        {
            if (job.rollElapsed > 0 && roll(p, job.rollElapsed, state, job))
                job.result = effortResult::succeeded;
            job.rollElapsed = 0;
        }
        else if (job.mode == Effort::timed && (step >= until || (empty && until - step < 0.0001f)))
            job.result = effortResult::succeeded;
        if (empty && job.result == effortResult::running)
        {
            job.result = effortResult::unsuccessful;
        }
    }
}
namespace
{
// Keep only the verified menu instance alive until its close notification.
// No menu references in Action: the VM can release an action off the UI thread.
struct PickVisit {
    RE::GPtr<RE::LockpickingMenu> menu;
    int id{};
    RE::FormID ref{};
    std::uint32_t seen{};
    bool owns() const {
        return menu && action.mode == Effort::nativeLock && action.id == id && action.pick == ref;
    }
};
PickVisit visit;

void observeBreaks(RE::Actor *player, PickVisit &v)
{
    const auto count = v.menu->GetRuntimeData2().numBrokenPicks;
    const float charge = wearable::breakCharge(v.seen, count, action.pickBreakCost);
    // Keep the existing retry evidence separate from billing per menu visit.
    action.brokenPicks = std::max(action.brokenPicks, count);
    if (charge <= 0) return;
    action.pickSpent += spend(player, charge);
    action.pickLast = player->AsActorValueOwner()->GetActorValue(stamina);
}

void observeOwnedMenu(RE::Actor *player, RE::UI *ui)
{
    auto menu = ui->GetMenu<RE::LockpickingMenu>();
    if (!menu) return;
    if (!visit.owns() || menu.get() != visit.menu.get()) {
        if (!action.opened && action.elapsed == 0.f)
            action.pickStart = action.pickLast = player->AsActorValueOwner()->GetActorValue(stamina);
        visit = {std::move(menu), action.id, action.pick};
    }
    observeBreaks(player, visit);
}
}

void forgetPickMenu()
{
    visit = {};
}

void pickMenuChanged(bool opening)
{
    std::lock_guard g(lock);
    PickVisit closed;
    if (!opening)
        closed = std::exchange(visit, PickVisit{});
    if (action.mode != Effort::nativeLock || !action.id || !action.pick) return;
    auto player = RE::PlayerCharacter::GetSingleton();
    auto ref = RE::TESForm::LookupByID<RE::TESObjectREFR>(action.pick);
    if (!player || !ref) return;
    const auto target = RE::LockpickingMenu::GetTargetReference();
    if (opening) {
        auto ui = RE::UI::GetSingleton();
        if (ui && target && &*target == ref && action.result == effortResult::running)
            observeOwnedMenu(player, ui);
        return;
    }
    // On the last pick the menu can disappear between ticks, after losing its target.
    if (!closed.owns() || (target && &*target != ref)) return;
    observeBreaks(player, closed);
    if (action.result != effortResult::running) return;
    if (!ref->IsLocked())
        action.result = effortResult::succeeded;
    else if (player->AsActorValueOwner()->GetActorValue(stamina) <= 0)
        action.result = effortResult::unsuccessful;
}

void stepPick(RE::Actor *p, RE::UI *ui, float dt)
{
    if (action.result != effortResult::running)
        return;
    auto ref = RE::TESForm::LookupByID<RE::TESObjectREFR>(action.pick);
    if (!ref)
    {
        action.result = effortResult::interrupted;
        return;
    }
    bool menuOpen = ui->IsMenuOpen("Lockpicking Menu");
    bool ours = false;
    if (menuOpen)
    {
        const auto target = RE::LockpickingMenu::GetTargetReference();
        ours = target && &*target == ref;
        if (ours)
            observeOwnedMenu(p, ui);
        else if (target)
            forgetPickMenu();
    }
    // Expire only while still open. A slow Papyrus close callback must not
    // turn a genuine exit into a retry.
    if (menuOpen && action.exitRequested && Clock::now() - action.exitAt > std::chrono::milliseconds(250))
        action.exitRequested = false;
    if (!ref->IsLocked())
    {
        action.result = effortResult::succeeded;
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
            action.result = effortResult::interrupted;
        }
        return;
    }
    // A broken pick can exhaust stamina before the original deadline.
    if (p->AsActorValueOwner()->GetActorValue(stamina) <= 0) {
        action.result = effortResult::unsuccessful;
        closeMenu("Lockpicking Menu");
        return;
    }
    if (!action.opened)
    {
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
    if (action.elapsed >= action.duration || p->AsActorValueOwner()->GetActorValue(stamina) <= 0)
    {
        if (!ref->IsLocked())
            action.result = effortResult::succeeded;
        else
        {
            spend(p, p->AsActorValueOwner()->GetActorValue(stamina));
            action.result = effortResult::unsuccessful;
        }
        closeMenu("Lockpicking Menu");
    }
    action.pickLast = p->AsActorValueOwner()->GetActorValue(stamina);
    action.pickSpent += before - action.pickLast;
}

} // namespace bss
