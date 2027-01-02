#include "Core.h"
#include "EscapeMinigame.h"

namespace bss::escape
{
namespace
{
// The selection survives a failed round. A press is consumed only once, even
// when Papyrus is still handing the previous pose back to DD.
struct Selection
{
    RE::FormID inventory{}, rendered{};
    int revision{};
    Method method{};
    float cutRoll{-1}, repairRoll{-1};
};
Selection selected;
Buttons buttons;
Round round;
Mark displayed;
Layout layout;
int style{};
Clock::time_point last{};

// Input events can arrive together before the next game task. Retain only
// changes of effective state, with the last HUD sample at that instant.
struct Edge
{
    Clock::time_point at;
    int change;
    Mark mark;
};
std::vector<Edge> edges;
int sequence{}, press{}, handling{};
bool pending{};

int next()
{
    if (sequence >= 0xFFFFFF) sequence = 0; // exact through ModEvent's float argument
    return ++sequence;
}

bool running()
{
    return action.id && action.mode == Effort::active && action.result == effortResult::running;
}

bool available(RE::Actor *p)
{
    return p && !p->IsDead() && p->Is3DLoaded() && !meter.sexScene && !meter.performance &&
        !p->IsInCombat() && !p->IsOnMount() && !p->GetCurrentScene() &&
        !p->AsActorState()->IsSwimming() && static_cast<int>(p->AsActorState()->GetSitSleepState()) == 0;
}

int SelectEscape(Tag *, RE::TESObjectARMO *item, RE::TESObjectARMO *render, int operation)
{
    std::lock_guard g(lock);
    const auto method = methodFromCode(operation);
    if (!item || !render || !setting("ActiveEscape") || action.id || method == Method::none) return 0;
    if (selected.inventory != item->GetFormID() || selected.rendered != render->GetFormID())
        selected = {item->GetFormID(),render->GetFormID()};
    selected.revision = next();
    selected.method = method;
    press = 0;
    pending = false;
    return selected.revision;
}

RE::TESObjectARMO *SelectedRestraint(Tag *)
{
    std::lock_guard g(lock);
    return selected.inventory ? RE::TESForm::LookupByID<RE::TESObjectARMO>(selected.inventory) : nullptr;
}

int SelectedAction(Tag *)
{
    std::lock_guard g(lock);
    return static_cast<int>(selected.method);
}

void ForgetEscape(Tag *, RE::TESObjectARMO *item)
{
    std::lock_guard g(lock);
    if (item && item->GetFormID() == selected.inventory)
        clearSelection();
}

bool PressCurrent(Tag *, int request)
{
    std::lock_guard g(lock);
    return request && request == handling && request == press && selected.inventory && setting("ActiveEscape");
}

void EndPress(Tag *, int request)
{
    std::lock_guard g(lock);
    if (handling != request) return;
    handling = 0;
    if (press == request) press = 0;
}

// The alias has checked DD ownership, restrictions and the actual selected
// item's independent base chance. Snapshot the meter only on entering a round.
bool BeginEscape(Tag *, int id, int request, RE::TESObjectARMO *render, float value)
{
    std::lock_guard g(lock);
    auto player = RE::PlayerCharacter::GetSingleton();
    if (!PressCurrent(nullptr,request) || id >= 0 || action.id != id || action.mode != Effort::reserved || action.result != effortResult::running ||
        !render || render->GetFormID() != selected.rendered || !available(player) || !std::isfinite(value))
        return false;
    if (selected.method == Method::pick) {
        if (value >= 100) return false;
    } else {
        if (player->AsActorValueOwner()->GetActorValue(stamina) <= 0) return false;
        if (selected.method != Method::key && !(value > 0)) return false;
        value *= std::max(0.f,multiplier());
    }
    float freshRoll = -1;
    float &roll = selected.method == Method::cut ? selected.cutRoll :
                  selected.method == Method::repair ? selected.repairRoll : freshRoll;
    if (roll < 0 && selected.method != Method::key) roll = std::generate_canonical<float,24>(rng);
    round.begin(selected.method,value,roll,setting("StruggleSpread") * .01f);
    // Snapshot the chosen action's settings once, not on every input or frame.
    switch (selected.method) {
    case Method::none: return false;
    case Method::struggle:
        round.cost = setting("ActiveStruggleCost");
        round.speed = setting("StruggleSpeed");
        round.duration = setting("StruggleSeconds");
        break;
    case Method::cut:
        round.cost = setting("ActiveCutCost");
        round.speed = setting("CutSpeed");
        round.duration = setting("CutSeconds");
        round.returnTime = setting("CutReturn");
        break;
    case Method::pick:
        action.cost = setting("ActivePickCost");
        round.duration = setting("ActiveSearchSeconds");
        break;
    case Method::repair:
        round.cost = setting("ActiveRepairCost");
        round.speed = setting("RepairSpeed");
        round.duration = setting("RepairSeconds");
        round.returnTime = setting("RepairReturn");
        break;
    case Method::key:
        round.cost = setting("ActiveKeyCost");
        round.duration = setting("ActiveKeySeconds");
        round.returnTime = setting("KeyReturn");
        break;
    }
    layout = {setting("EscapeHudX"), setting("EscapeHudY"), setting("EscapeHudScale"), setting("EscapeHudOpacity")};
    style = static_cast<int>(setting("EscapeHudStyle"));
    action.mode = Effort::active;
    last = {};
    displayed = {};
    edges.clear();
    return true;
}

bool AwaitingHud(Tag *, int id)
{
    std::lock_guard g(lock);
    return running() && action.id == id && last == Clock::time_point{};
}
} // namespace

bool matchesVisit(int revision) { return revision > 0 && selected.revision == revision; }

void reset()
{
    selected = {};
    buttons = {};
    pending = false;
    handling = press = 0;
    last = {};
    edges.clear();
    resetHud();
}

bool permitsResist()
{
    return action.mode == Effort::active && (action.result != effortResult::running || round.falling || round.method == Method::pick);
}

void interrupt()
{
    if (running()) action.result = effortResult::interrupted;
    pending = false;
    press = 0;
}

void clearSelection()
{
    interrupt();
    selected = {};
}

void resetInput()
{
    interrupt();
    buttons = {};
}

void input(unsigned code, bool down, bool blocked)
{
    const auto key = static_cast<unsigned>(setting("EscapeKey"));
    const auto resistKey = static_cast<unsigned>(setting("ResistKey"));
    if (code != key && code != resistKey) return;
    const bool enabled = setting("OrgasmEnabled") != 0;
    // A shared binding belongs to Resist whenever that system is enabled.
    const int edge = buttons.change(code == key && (!enabled || code != resistKey), down, enabled);
    if (!edge) return;
    if (blocked || !active || !setting("ActiveEscape")) {
        interrupt();
        return;
    }
    if (selected.method == Method::pick) {
        // Search starts on a tap. Key-up can precede Papyrus claiming the request.
        if (edge < 0) return;
        if (running()) {
            if (last == Clock::time_point{}) {
                action.result = effortResult::unsuccessful;
                buttons.fresh = buttons.h;
            } else if (edges.empty()) {
                edges.push_back({Clock::now(),edge,displayed});
            }
            return;
        }
        if (action.mode == Effort::active && action.result == effortResult::succeeded) return; // native lock handoff
        if (pending || (handling && press == handling && action.mode == Effort::reserved)) {
            // A second tap before the search is drawn spent this sweep's chance.
            interrupt();
            buttons.fresh = buttons.h;
            return;
        }
    }
    if (running() && (round.method != Method::struggle || edges.empty())) {
        if (last == Clock::time_point{}) {
            // Releasing a hold before the first draw never incurs a penalty.
            if (edge < 0) action.result = effortResult::interrupted;
        } else {
            edges.push_back({Clock::now(),edge,displayed});
        }
        return;
    }
    if (edge < 0) {
        press = 0;
        pending = false;
    } else if (!action.id || action.mode == Effort::active || (handling && action.mode == Effort::reserved)) {
        // Include the short Reserve -> BeginStruggle interval of the old press.
        press = next();
        pending = true;
    }
}

// The POV binding can swallow an input event. Reconcile just the two
// configured keyboard keys on the existing game task, never consume an event.
void sampleKeys(RE::BSWin32KeyboardDevice *keyboard, bool blocked, unsigned resistKey, bool resistDown)
{
    if (!keyboard || !setting("ActiveEscape")) return;
    // Reuse the physical sample, before resistance eligibility or cost checks.
    if (resistKey && buttons.g != resistDown)
        input(resistKey,resistDown,blocked);
    const unsigned h = static_cast<unsigned>(setting("EscapeKey"));
    if (h && h < 256 && h != resistKey && buttons.h != keyboard->IsPressed(h))
        input(h,!buttons.h,blocked);
}

static void advance(RE::Actor *player, Clock::time_point until, int change = 0, Mark mark = {})
{
    const double dt = std::clamp(std::chrono::duration<double>(until - last).count(),0.,.05);
    last = std::max(last,until);
    auto av = player->AsActorValueOwner();
    // Use the same unrounded budget for progress and billing on the final frame.
    const double energy = std::max(0.,av->GetActorValue(stamina) - action.staminaRemainder);
    const auto tick = round.advance(dt,energy,fraction(player),change,mark);
    if (tick.charge > 0) spendEffort(player,tick.charge,action.staminaRemainder);
    const bool empty = av->GetActorValue(stamina) <= 0.f;
    action.result = tick.result;
    if (tick.charge > 0 && empty && action.result == effortResult::running) action.result = effortResult::unsuccessful;
    if (tick.miss && !empty) spend(player,Round::missCost);
    if (action.result != effortResult::running && (!tick.miss || av->GetActorValue(stamina) <= 0.f)) {
        buttons.fresh = buttons.h;
        pending = false;
        press = 0;
    }
}

void step(RE::Actor *player, RE::UI *ui, bool blocked, Clock::time_point now)
{
    if (!running() && !pending && !press) return;
    if (blocked || !ui || !ui->IsShowingMenus() || !available(player)) {
        interrupt();
        return;
    }
    if (running()) {
        if (last == Clock::time_point{}) return;
        for (const auto &e : edges) {
            advance(player,e.at,e.change,e.mark);
            if (!running()) break;
        }
        edges.clear();
        if (running() && now > last) advance(player,now);
    }
    if (!pending || handling || action.id) return;
    pending = false;
    if (!selected.inventory) {
        press = 0;
        send("BSS_Internal","empty");
    } else {
        handling = press;
        send("BSS_Internal","escape",static_cast<float>(handling));
    }
}

Frame snapshot()
{
    if (!running()) return {};
    const bool hidden = round.hidden();
    return {action.id,style,round.progress(),
            static_cast<float>(round.direction()),hidden ? -1.f : round.lo,hidden ? -1.f : round.hi,
            round.method,round.lo2,round.hi2,static_cast<float>(round.repaired / Round::repairTarget),
            round.expired(),layout};
}

void presented(const Frame &frame, bool visible)
{
    if (!running() || action.id != frame.id) return;
    if (frame.expired) {
        // A tap during the hide still belongs to the preceding visible frame.
        if (edges.empty()) {
            action.result = effortResult::unsuccessful;
            buttons.fresh = buttons.h;
            press = 0;
        }
    } else if (!visible) interrupt();
    else {
        displayed = {frame.progress,static_cast<int>(frame.direction)};
        if (last == Clock::time_point{}) last = Clock::now();
    }
}

void bindPrivate(RE::BSScript::IVirtualMachine *vm)
{
    vm->RegisterFunction("SelectEscape","BSSPickNative",SelectEscape);
    vm->RegisterFunction("SelectedAction","BSSPickNative",SelectedAction);
    vm->RegisterFunction("SelectedRestraint","BSSPickNative",SelectedRestraint);
    vm->RegisterFunction("ForgetEscape","BSSPickNative",ForgetEscape);
    vm->RegisterFunction("PressCurrent","BSSPickNative",PressCurrent);
    vm->RegisterFunction("EndPress","BSSPickNative",EndPress);
    vm->RegisterFunction("BeginEscape","BSSPickNative",BeginEscape);
    vm->RegisterFunction("AwaitingHud","BSSPickNative",AwaitingHud);
    vm->RegisterFunction("SetEscapeRoot","BSSPickNative",setRoot);
}
}
