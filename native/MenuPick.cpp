#include "Core.h"
#undef GetObject

#include "ResourceCheck.h"

namespace bss::menu
{
using VM = RE::BSScript::Internal::VirtualMachine;
using Frame = RE::BSScript::StackFrame;
using Var = RE::BSScript::Variable;
using Object = RE::BSTSmartPointer<RE::BSScript::Object>;
using Armor = RE::TESObjectARMO;
using Resume = void (*)(VM *, RE::VMStackID, const Var &);
namespace
{
Resume resume{};
RE::BGSMessage *menuForm{}, *repairForm{};
RE::BGSMessage *lockedForm{}, *furnitureEscape{};
bool plugMenu{}, mittenMenu{}, beltMenu{}, gagMenu{};
enum class ExtraMenu { extension, bra, belt };
struct Variant
{
    const char *script;
    ExtraMenu check;
    unsigned length;
    const char *digest;
    bool ready{};
};
// Audited DD implementations only. Unknown scripts that inherit unchanged
// operations need no entry here. No device forms are looked up by name or ID.
Variant variants[] = {
    {"zadCollarNPiercingsScript", ExtraMenu::bra, 4076, "28d08429f10e27247816b42be2a19630959147a7a63f95b74f7b0d08fd2e33a3"},
    {"zadPiercingNippleScript", ExtraMenu::bra, 4022, "2fd45a40098d3ed381385b0919a6697993726cecc2e9b081c1ac08855a875e80"},
    {"zadxChainHarnessNippleChainScript", ExtraMenu::bra, 3664, "9181695fe92b30d820c74c4b4fa8c0727e9ee0959aad6b820faa7857b9046523"},
    {"zadPiercingVaginalScript", ExtraMenu::belt, 4676, "f187965c1b1aa6ca8e3eeb2dfae7207afbddc9ae8b63bfd6c3e2e1157e71ec66"},
    {"zadBodyHarnessBeltScript", ExtraMenu::extension, 1933, "b43dd48e524b6eb063b78589e2c164abe380f95a2225b30276d04552a394900f"},
    {"zadBodyNoCollarHarnessBeltScript", ExtraMenu::extension, 1941, "85e5e9d15e09386673d915e010193b47bd9cffed76fbdeffd84cfdc4709f8414"},
    {"zadGagPanelScript", ExtraMenu::extension, 1637, "1236f14f2a55dffa98b7f082b18304b2597627a89eebf8bc930c9e66bfac89b3"},
    {"zadPlugPumpsScript", ExtraMenu::extension, 2811, "259877888a72603a5162aa198ab5f0c637daf2e59c9ee315004c704befdb2c1b"},
    {"zadx_GagInflatableScript", ExtraMenu::extension, 4334, "b1c362c4d20ce1443d9627db08e1cc77536e70a8af04cb02bc27ea84898dfeb9"},
    {"zadx_RopeHarnessScript", ExtraMenu::extension, 2582, "661616a368237bd1bf6248b4e15ea74d70f32828e9741bfc7c34937d5e2a6fe3"}
};
RE::TESQuest *host{};
std::atomic_bool enabled{};
std::mutex guard;
int sequence{};
// DD dispatch and the eventual Papyrus reservation can span several frames.
// Never retain a UI object across that gap or close a newly opened inventory.
struct InventoryVisits final : RE::BSTEventSink<RE::MenuOpenCloseEvent>
{
    std::atomic<int> revision{};
    RE::BSEventNotifyControl ProcessEvent(const RE::MenuOpenCloseEvent *event,
                                         RE::BSTEventSource<RE::MenuOpenCloseEvent> *) override
    {
        if (event && (event->menuName == RE::InventoryMenu::MENU_NAME ||
                      (event->opening && event->menuName == RE::TweenMenu::MENU_NAME)))
            ++revision;
        if (event && event->menuName == RE::LockpickingMenu::MENU_NAME)
            pickMenuChanged(event->opening);
        return RE::BSEventNotifyControl::kContinue;
    }
} visits;

struct Request
{
    int id{};
    Operation op{};
    RE::FormID inventory{}, rendered{};
    Clock::time_point expires{};
    int visit{};
} pending;

bool same(const char *text, const char *name)
{
    return text && _stricmp(text, name) == 0;
}

// This menu has not yet run DD's access check. A blocked choice must
// reach the original method so that DD retains its own failure messages.
bool piercingAccessible(const Object &libs, RE::PlayerCharacter *pc, ExtraMenu check);

enum class State { unknown, ready, runtime, script, record, text, conflict, layout, hostMissing };
std::atomic<State> route{State::unknown};
std::atomic_bool partial{};
std::uintptr_t installedSlot{};

bool reject(State reason, const char *detail)
{
    route = reason;
    spdlog::warn("DD menu fallback: {}", detail);
    return false;
}

bool verifiedMenu(RE::BGSMessage *msg, std::initializer_list<const char *> labels, const char *name, bool required = false)
{
    auto fail = [&](State reason, const char *detail) {
        if (required)
            route = reason;
        partial = true;
        spdlog::warn("DD menu fallback: {} ({})", name, detail);
        return false;
    };
    if (!msg || !msg->GetFile(0) || msg->IsDeleted())
        return fail(State::record, "missing or deleted record");
    if (msg->GetFile(0) != msg->GetFile())
        return fail(State::record, "record overridden, including translation plugins");
    if (msg->menuButtons.size() != labels.size())
        return fail(State::record, "button count");
    auto label = labels.begin();
    for (auto button : msg->menuButtons) {
        if (!button || button->conditions.head)
            return fail(State::record, "missing or conditional button");
        if (!same(button->text.c_str(), *label++))
            return fail(State::text, "button text or order, check localization");
    }
    return true;
}

// Top menus have conditional buttons. DD uses the original index, even when
// "Put it on" is hidden. Require an explicit unlock choice on that exact message.
bool knownExtension(const char *name)
{
    for (auto &v : variants)
        if (v.ready && v.check == ExtraMenu::extension && same(name, v.script))
            return true;
    return false;
}

bool unlockChoice(RE::BGSMessage *msg, bool plug)
{
    if (!msg || msg->menuButtons.size() < 3)
        return false;
    auto entry = *std::next(msg->menuButtons.begin(),button::deviceKey);
    return entry && (same(entry->text.c_str(), "Unlock") || same(entry->text.c_str(), "Unlock with key") ||
                     same(entry->text.c_str(), plug ? "Take it out" : "Untie"));
}

Object object(const Var *value)
{
    return value && value->IsObject() ? value->GetObject() : Object{};
}

template<class T>
T *property(const Object &self, const char *name)
{
    auto obj = self ? object(self->GetProperty(name)) : Object{};
    return obj ? static_cast<T *>(obj->Resolve(static_cast<RE::VMTypeID>(T::FORMTYPE))) : nullptr;
}

bool method(Frame *f, RE::BSScript::Stack *s, const char *owner, const char *name, unsigned arguments)
{
    if (!f || f->parent != s || !f->owningFunction)
        return false;
    auto fn = f->owningFunction.get();
    return same(fn->GetName().c_str(), name) && same(fn->GetObjectTypeName().c_str(), owner) &&
           fn->GetParamCount() == arguments && !fn->GetIsStatic() && fn->GetStateName().empty();
}

// Preserve the selected method's actual dispatch, including any custom
// implementation in intermediate classes. Known DD variants are fingerprinted.
bool standardMethod(const Object &device, Operation op)
{
    const bool isFurniture = op == FurniturePick || op == FurnitureKey;
    const bool unlock = op == Unlock || op == Untie;
    const char *target = op == Struggle ? "EscapeAttemptStruggle" : op == Cut ? "EscapeAttemptCut" :
                         op == Repair ? "RepairJammedLock" : unlock ? "DeviceMenuRemoveWithKey" :
                         op == PlugKey ? "RemovePlugLock" : op == FurnitureKey ? "UnlockAttempt" : "EscapeAttemptLockPick";
    for (auto type = device->GetTypeInfo(); type && type->IsLinkedValid(); type = type->GetParent()) {
        auto name = type->GetName();
        if (same(name, isFurniture ? "zadcFurnitureScript" : "zadEquipScript"))
            return true;
        if (!name || type->GetNumNamedStates() || _strnicmp(name, "BSSPick_", 8) == 0 || same(name, "BSSFurniture"))
            return false;
        auto methods = type->GetMemberFuncIter();
        for (unsigned i = 0; i < type->GetNumMemberFuncs(); ++i) {
            if (!methods || !methods[i].func)
                return false;
            auto methodName = methods[i].func->GetName().c_str();
            const bool belt = beltMenu && same(name, "zadBeltScript");
            if (same(methodName, target) && !(unlock && belt) &&
                !(op == PlugKey && plugMenu && same(name, "zadPlugScript")))
                return false;
            if (unlock || op == PlugKey) {
                if (op == Untie && (same(methodName, "CheckLockAccess") || same(methodName, "CanMakeUnlockAttempt") ||
                                    same(methodName, "RemoveDevice")))
                    return false;
                if (same(methodName, "RemoveDeviceWithKey"))
                    return false;
                if (same(methodName, "DeviceMenuExt") && !belt && !(gagMenu && same(name, "zadGagScript")) && !knownExtension(name))
                    return false;
            }
        }
    }
    return false;
}

bool ordinaryKey(const Object &device, const Object &libs)
{
    auto key = property<RE::TESKey>(device, "DeviceKey");
    auto generic = property<RE::BGSKeyword>(libs, "zad_NonUniqueKey");
    return key && generic && key->HasKeyword(generic);
}

// Only an actual empty Key property on the standard DD direct-release menu.
// A missing property, an unresolvable object or an absent inventory key is not "no key".
bool emptyReference(const Object &device, const char *name)
{
    const auto *value = device->GetProperty(name);
    return value && (value->IsNoneObject() || (value->IsObject() && !value->GetObject()));
}

bool ordinaryUntie(const Object &device)
{
    const auto *timed = device->GetProperty("TimedUnlock");
    const auto *locks = device->GetProperty("NumberOfKeysNeeded");
    return timed && timed->IsBool() && !timed->GetBool() &&
           locks && locks->IsInt() && locks->GetSInt() == 1 &&
           emptyReference(device, "LinkedDeviceEquipOnUntighten");
}

bool ordinaryPick(const Object &device, const Object &libs, Operation op)
{
    if (!property<RE::TESObjectMISC>(libs, "Lockpick"))
        return false;
    auto allow = device->GetProperty("AllowLockPick");
    auto chance = device->GetProperty("LockPickEscapeChance");
    auto tools = device->GetProperty("AllowedLockPicks");
    if (!allow || !allow->IsBool() || !allow->GetBool() || !chance || !chance->IsFloat() || !tools)
        return false;
    // Wearables handle a zero chance with a notification. Furniture stays with DD.
    const float rate = chance->GetFloat();
    if (!(rate > 0 || (op == Pick && rate == 0)))
        return false;
    if (tools->IsNoneObject() || tools->IsNoneArray())
        return true;
    if (!tools->IsArray())
        return false;
    auto list = tools->GetArray();
    return !list || list->empty();
}

bool eligible(const Object &device, const Object &libs, Armor *inv, Armor *render, Operation op)
{
    auto quest = property<RE::BGSKeyword>(libs, "zad_QuestItem");
    auto block = property<RE::BGSKeyword>(libs, "zad_BlockGeneric");
    if (!inv || !render || inv == render || !quest || !block ||
        !property<RE::BGSKeyword>(device, "zad_DeviousDevice") ||
        !property<RE::BGSKeyword>(libs, "zad_DeviousHeavyBondage"))
        return false;
    for (auto form : {inv, render})
        if (form->IsDeleted() || form->HasKeyword(quest) || form->HasKeyword(block))
            return false;
    if (op == Pick)
        return ordinaryPick(device, libs, op);
    if (op == Untie)
        return ordinaryUntie(device);
    if (op == Unlock || op == PlugKey)
        return ordinaryKey(device, libs);
    return op == Struggle || op == Cut || op == Repair;
}

struct PickArgs final : RE::BSScript::IFunctionArguments
{
    Var device;
    int request;
    PickArgs(const Var &self, int id) : device(self), request(id) {}
    bool operator()(RE::BSScrapArray<Var> &out) const override
    {
        out.resize(2);
        out[0] = device;
        out[1].SetSInt(request);
        return true;
    }
};

bool submit(VM *vm, RE::VMStackID id, const Var &source, Operation op, RE::FormID item, RE::FormID body)
{
    const bool furniture = op == FurniturePick || op == FurnitureKey;
    const char *receiver = furniture ? "BSSFurniture" : "BSSWearablePick";
    const char *function = furniture ? "AcceptFurnitureAction" : "AcceptMenuAction";
    // A DeviceMenu override can supply a more specific type than the static
    // receiver declares. Upcast only our argument, never the DD frame or object.
    auto instance = object(&source);
    if (!instance)
        return false;
    auto declared = source.GetType().GetTypeInfo();
    auto expected = furniture ? "zadcFurnitureScript" : "zadEquipScript";
    auto base = instance->GetTypeInfo();
    while (base && base->IsLinkedValid() && !same(base->GetName(), expected))
        base = base->GetParent();
    if (!declared || !base || !base->IsLinkedValid())
        return false;
    Var argument;
    argument.SetObject(instance, base->GetRawType());
    int request;
    {
        std::lock_guard g(guard);
        if (!enabled || (pending.id && Clock::now() < pending.expires))
            return false;
        if (pending.id)
            spdlog::warn("Menu action {} expired before claim, item={:08X}", pending.id, pending.inventory);
        if (sequence == INT_MAX)
            sequence = 0;
        request = ++sequence;
        pending = {request, op, item, body, Clock::now() + std::chrono::seconds(5), visits.revision.load()};
    }
    // Never leave the original stack waiting on another script. The VM owns
    // a copy of self. No borrowed frame or stack pointer leaves this call.
    RE::BSTSmartPointer<RE::BSScript::IStackCallbackFunctor> callback;
    bool sent = vm->DispatchStaticCall(receiver, function, new PickArgs(argument, request), callback);
    if (!sent) {
        std::lock_guard g(guard);
        if (pending.id == request)
            pending = {};
    }
    spdlog::info("Menu action {} op={} dispatch={} stack={} item={:08X} rendered={:08X} type={} frame={} argument={}",
                 request, static_cast<int>(op), sent, id, item, body, instance->GetTypeInfo()->GetName(),
                 declared->GetName(), base->GetName());
    return sent;
}

bool playerEvent(Frame *event, const Object &self, const Object &libs, RE::PlayerCharacter *pc, bool furniture)
{
    if (!event->size)
        return false;
    auto page = event->GetPageForFrame();
    if (page >= event->parent->pages.size())
        return false;
    // Only the public OnUnequipped or OnActivate argument. Never read locals.
    auto who = object(&event->GetStackFrameVariable(0, page));
    auto player = object(libs->GetProperty("PlayerRef"));
    auto wearer = object(self->GetProperty(furniture ? "user" : "DeviceWearer"));

    if (!pc || !player || !who || player->GetHandle() != who->GetHandle() ||
        who->Resolve(static_cast<RE::VMTypeID>(RE::FormType::ActorCharacter)) != pc ||
        (wearer && wearer->GetHandle() != who->GetHandle()))
        return false;
    return !furniture || static_cast<bool>(wearer);
}

RE::BGSMessage *messageProperty(const Object &device, const Object &libs, const char *key)
{
    auto own = property<RE::BGSMessage>(device, key);
    return own ? own : property<RE::BGSMessage>(libs, key);
}

bool wearable(VM *vm, RE::BSScript::Stack *stack, RE::BGSMessage *msg, int choice, RE::PlayerCharacter *pc)
{
    auto caller = stack->top->previousFrame;
    bool escape = msg == menuForm || msg == repairForm;
    if (escape && !method(caller, stack, "zadEquipScript", "DeviceMenuRemoveWithoutKey", 0))
        return false;
    auto top = escape ? caller->previousFrame : caller;
    const bool plug = plugMenu && method(top, stack, "zadPlugScript", "DeviceMenu", 1);
    const Variant *piercing = nullptr;
    for (auto &v : variants)
        if (v.ready && v.check != ExtraMenu::extension && method(top, stack, v.script, "DeviceMenu", 1))
            piercing = &v;
    const bool standard = method(top, stack, "zadEquipScript", "DeviceMenu", 1);
    const bool mittens = mittenMenu && method(top, stack, "zadx_BondageMittensScript", "DeviceMenu", 1);
    if (!standard && !plug && !piercing && !mittens)
        return false;
    auto event = top->previousFrame;
    if (!method(event, stack, "zadEquipScript", "OnUnequipped", 1))
        return false;
    auto self = object(&top->self);
    if (!self || self.get() != object(&caller->self).get() || self.get() != object(&event->self).get())
        return false;
    auto libs = object(self->GetProperty("libs"));
    if (!libs || messageProperty(self, libs, "zad_DD_EscapeDeviceMSG") != menuForm)
        return false;
    Operation op = None;
    if (msg == menuForm) {
        op = escapeChoice(choice);
    } else if (msg == repairForm) {
        if (choice == button::confirmRepair && messageProperty(self, libs, "zad_DD_RepairLockMSG") == msg)
            op = Repair;
    } else if (choice == button::deviceKey && property<RE::BGSMessage>(self, "zad_DeviceMsg") == msg) {
        if (!unlockChoice(msg, plug)) {
            spdlog::info("DD menu fallback: key menu shape or button text, message={:08X}", msg->GetFormID());
            partial = true;
            return false;
        }
        // Some keyed blindfolds say Untie and some keyless restraints say Unlock.
        // Plug menus and the fingerprinted mitten override must still provide an ordinary key.
        if (standard && emptyReference(self, "DeviceKey")) {
            const auto *entry = *std::next(msg->menuButtons.begin(),button::deviceKey);
            if (!same(entry->text.c_str(), "Untie") && !same(entry->text.c_str(), "Unlock"))
                return false;
            op = Untie;
        } else {
            op = plug ? PlugKey : Unlock;
        }
    }
    if (!op || !standardMethod(self, op) || !playerEvent(event, self, libs, pc, false))
        return false;
    auto inv = property<Armor>(self, "deviceInventory");
    auto render = property<Armor>(self, "deviceRendered");
    if (!eligible(self, libs, inv, render, op) || pc->GetWornArmor(render->GetFormID(), true) != render)
        return false;
    if (piercing && op == Unlock && !piercingAccessible(libs, pc, piercing->check))
        return false;
    return submit(vm, stack->stackID, top->self, op, inv->GetFormID(), render->GetFormID());
}

// Reject shadowing or an unknown declaration even if the live value looks
// reasonable. The DD NG fingerprint and object identity are checked separately.
bool unmanipulated(const Object &self)
{
    constexpr auto field = "isLockManipulated";
    for (auto type = self->GetTypeInfo(); type && type->IsLinkedValid(); type = type->GetParent()) {
        const bool base = same(type->GetName(), "zadcFurnitureScript");
        auto vars = type->GetVariableIter();
        if (type->GetNumVariables() && !vars)
            return false;
        for (unsigned i = 0; i < type->GetNumVariables(); ++i) {
            if (vars[i].name != field)
                continue;
            if (!base || !vars[i].type.IsBool())
                return false;
            const auto flag = self->GetVariable(field);
            return flag && flag->IsBool() && !flag->GetBool();
        }
        if (base)
            return false;
    }
    return false;
}

bool furniture(VM *vm, RE::BSScript::Stack *stack, RE::BGSMessage *msg, int choice, RE::PlayerCharacter *pc)
{
    const bool pick = msg == furnitureEscape;
    if (choice != (pick ? button::furniturePick : button::furnitureKey))
        return false;
    auto caller = stack->top->previousFrame;
    if (pick && !method(caller, stack, "zadcFurnitureScript", "EscapeAttempt", 0))
        return false;
    auto top = pick ? caller->previousFrame : caller;
    if (!method(top, stack, "zadcFurnitureScript", "DeviceMenuUnlock", 0))
        return false;
    auto event = top->previousFrame;
    if (!method(event, stack, "zadcFurnitureScript", "OnActivate", 1))
        return false;
    auto self = object(&top->self);
    const auto op = pick ? FurniturePick : FurnitureKey;
    if (!self || object(&caller->self).get() != self.get() || object(&event->self).get() != self.get() ||
        !standardMethod(self, op) || property<RE::BGSMessage>(self, "zadc_DeviceMsgPlayerLocked") != lockedForm ||
        (pick && property<RE::BGSMessage>(self, "zadc_EscapeDeviceMSG") != msg))
        return false;
    auto libs = object(self->GetProperty("libs"));
    auto scripted = self->GetProperty("ScriptedDevice");
    auto locks = self->GetProperty("NumberOfKeysNeeded");
    auto events = self->GetProperty("SendDeviceModEvents");
    if (!libs || !object(self->GetProperty("clib")) || !scripted || !scripted->IsBool() || scripted->GetBool() ||
        !locks || !locks->IsInt() || !playerEvent(event, self, libs, pc, true))
        return false;
    if (locks->GetSInt() > 1 && (!events || !events->IsBool() || !events->GetBool())) {
        spdlog::info("Furniture menu pass: multi-lock device lacks occupancy events");
        return false;
    }
    auto ref = static_cast<RE::TESObjectREFR *>(self->Resolve(static_cast<RE::VMTypeID>(RE::FormType::Reference)));
    Object bound;
    if (!ref || ref->IsDeleted() || !vm->FindBoundObject(self->GetHandle(), self->GetTypeInfo()->GetName(), bound) ||
        bound.get() != self.get())
        return false;
    if (pick) {
        if (!ordinaryPick(self, libs, op))
            return false;
    } else if (!ordinaryKey(self, libs) || !unmanipulated(self)) {
        spdlog::info("Furniture menu pass: native key or manipulation state, ref={:08X}", ref->GetFormID());
        return false;
    }
    return submit(vm, stack->stackID, top->self, op, ref->GetFormID(), 0);
}

bool dispatch(VM *vm, RE::VMStackID id, int choice)
{
    RE::BSTSmartPointer<RE::BSScript::Stack> stack;
    if (!vm->GetStackByID(id, stack) || !stack || stack->stackID != id || stack->frames < 3)
        return false;
    auto show = stack->top;
    if (!method(show, stack.get(), "Message", "Show", 9))
        return false;
    auto caller = show->previousFrame;
    if (!caller || !caller->owningFunction || caller->parent != stack.get())
        return false;
    auto fn = caller->owningFunction->GetName().c_str();
    if (!same(fn, "DeviceMenuRemoveWithoutKey") && !same(fn, "DeviceMenu") &&
        !same(fn, "DeviceMenuUnlock") && !same(fn, "EscapeAttempt"))
        return false;
    auto main = RE::Main::GetSingleton();
    if (!main || main->GetMainRuntimeData().threadID != GetCurrentThreadId())
        return false;
    auto obj = object(&show->self);
    auto msg = obj ? static_cast<RE::BGSMessage *>(obj->Resolve(static_cast<RE::VMTypeID>(RE::FormType::Message))) : nullptr;
    auto pc = RE::PlayerCharacter::GetSingleton();
    auto policy = vm->GetObjectHandlePolicy();
    Object controller;
    if (!msg || !pc || !policy ||
        !vm->FindBoundObject(policy->GetHandleForObject(RE::FormType::Quest, host), "BSSCoreController", controller) || !controller)
        return false;
    if (msg == lockedForm || msg == furnitureEscape)
        return furniture(vm, stack.get(), msg, choice, pc);
    return wearable(vm, stack.get(), msg, choice, pc);
}

void onReturn(VM *vm, RE::VMStackID id, const Var &result)
{
    if (enabled && result.IsInt() && result.GetSInt() >= 0 && result.GetSInt() <= 2 && dispatch(vm, id, result.GetSInt())) {
        Var handled;
        handled.SetSInt(-1);
        resume(vm, id, handled);
        return;
    }
    resume(vm, id, result);
}

bool piercingAccessible(const Object &libs, RE::PlayerCharacter *pc, ExtraMenu check)
{
    auto covers = property<RE::BGSKeyword>(libs, check == ExtraMenu::bra ? "zad_DeviousBra" : "zad_DeviousBelt");
    auto permit = check == ExtraMenu::bra ? property<RE::BGSKeyword>(libs, "zad_BraNoBlockPiercings") : nullptr;
    if (!covers || (check == ExtraMenu::bra && !permit))
        return false;
    bool covered = false, allowed = false;
    visitWornArmor(pc,[&](Armor *armor) {
        covered |= armor->HasKeyword(covers);
        allowed |= permit && armor->HasKeyword(permit);
    },true);
    return !covered || allowed;
}

bool hasReceiver(VM *vm, const char *name, const char *entry)
{
    RE::BSTSmartPointer<RE::BSScript::ObjectTypeInfo> receiver;
    if (!vm->GetScriptObjectType(name, receiver) || !receiver || !receiver->IsLinkedValid())
        return false;
    bool found = false;
    auto funcs = receiver->GetGlobalFuncIter();
    for (unsigned i = 0; funcs && i < receiver->GetNumGlobalFuncs(); ++i) {
        auto fn = funcs[i].func.get();
        if (fn && fn->GetName() == entry && fn->GetIsStatic() && fn->GetParamCount() == 2)
            found = true;
    }
    return found;
}

// CommonLib's non-VR IVirtualMachine has the same ReturnFromLatent signature
// and slot across these targets. Pin each database independently and check that
// the live VM matches its primary table before reading the return slot.
struct Runtime
{
    REL::Version version;
    std::uintptr_t primary;
    std::uintptr_t secondary;
    std::uintptr_t frameVariable;
    std::uintptr_t original;  // Only known for the locally verified SE executable.
};
constexpr Runtime targets[] = {
    {SKSE::RUNTIME_SSE_1_5_97, 0x18477B0, 0x1847968, 0x12449D0, 0x125B9D0},
    {SKSE::RUNTIME_SSE_1_6_1170, 0x1AA0B48, 0x1AA0D00, 0x1432850, 0},
    {SKSE::RUNTIME_SSE_1_7_104, 0x1B299E8, 0x1B29BA0, 0x149E860, 0}  // Experimental
};
static_assert(sizeof(Frame) == 0x40 && sizeof(RE::BSScript::Stack) == 0xA0 && sizeof(Var) == 0x10);
static_assert(std::is_same_v<decltype(&VM::ReturnFromLatent), void (VM::*)(RE::VMStackID, const Var &)>);

bool executable(std::uintptr_t address)
{
    MEMORY_BASIC_INFORMATION page{};
    return VirtualQuery(reinterpret_cast<void *>(address), &page, sizeof(page)) &&
           page.AllocationBase == GetModuleHandleW(nullptr) && page.Protect == PAGE_EXECUTE_READ;
}

bool install()
{
    const auto &module = REL::Module::get();
    const Runtime *target = nullptr;
    for (const auto &candidate : targets)
        if (candidate.version == module.version())
            target = &candidate;
    if (!target) {
        return reject(State::runtime, "unsupported runtime (requires SE 1.5.97 or Steam AE 1.6.1170 or 1.7.104)");
    }
    if (!verifiedResource("Scripts\\zadEquipScript.pex", 59330,
        "88fb3155338cb9d63b74d45a96e183bc0131411a6cb79d0ca1fb8ff80d26a2bd"))
        return reject(State::script, "zadEquipScript fingerprint");
    auto data = RE::TESDataHandler::GetSingleton();
    auto vm = VM::GetSingleton();
    host = data ? data->LookupForm<RE::TESQuest>(0x800, "DeviousMechanics.esp") : nullptr;
    if (!vm || !host)
        return reject(State::hostMissing, "missing VM or DeviousMechanics.esp controller");
    REL::Relocation<std::uintptr_t> table{VM::VTABLE[0]}, second{VM::VTABLE[1]};
    REL::Relocation<std::uintptr_t> variable{RELOCATION_ID(97746, 104484)};
    if (table.address() != module.base() + target->primary || second.address() != module.base() + target->secondary ||
        variable.address() != module.base() + target->frameVariable || !executable(variable.address()))
        return reject(State::layout, "Address Library VM layout or frame accessor mismatch");
    if (*reinterpret_cast<std::uintptr_t *>(vm) != table.address())
        return reject(State::conflict, "live VM vtable differs from Address Library");
    constexpr auto slot = 0x2B; // IVirtualMachine::ReturnFromLatent, desktop SE and AE only
    auto address = table.address() + slot * sizeof(Resume);
    auto current = *reinterpret_cast<Resume *>(address);
    auto fn = reinterpret_cast<std::uintptr_t>(current);
    if (!executable(fn) || (target->original && fn != module.base() + target->original))
        return reject(State::conflict, "ReturnFromLatent already replaced or unexpected executable page");
    spdlog::info("DD menu VM verified: runtime={} table={:X} slot={:X} original={:X} frame={:X}",
                 module.version().string(), target->primary, slot, fn - module.base(), target->frameVariable);
    menuForm = data->LookupForm<RE::BGSMessage>(0x63013, "Devious Devices - Integration.esm");
    if (!verifiedMenu(menuForm, {"Struggle", "Pick lock", "Cut open", "Examine", "Repair lock", "Nothing"}, "DDi 063013", true))
        return false;
    auto confirm = data->LookupForm<RE::BGSMessage>(0x63009, "Devious Devices - Integration.esm");
    repairForm = verifiedMenu(confirm, {"Yes", "No"}, "DDi 063009") ? confirm : nullptr;
    plugMenu = verifiedResource("Scripts\\zadPlugScript.pex", 10353, "0e3551c5a987d6815be4499610ed9c118cea0e1eedf469cf751b78c6c193af6b");
    mittenMenu = verifiedResource("Scripts\\zadx_BondageMittensScript.pex", 3173, "521ebbd132e8fe7a2ae88e60694f469328f71edca23aa5359adfa166e2406c77");
    beltMenu = verifiedResource("Scripts\\zadBeltScript.pex", 4249, "f1bb9076ce87a075e8a69a2cfe8fce33752aa7aacb3505d0d3c10646ff811c38");
    gagMenu = verifiedResource("Scripts\\zadGagScript.pex", 2085, "1f5c5fd77885ed06440ffdc39b7247a2d22fdd5efdf57dacb1c0e220415fd655");
    for (auto &v : variants) {
        auto file = std::format("Scripts\\{}.pex", v.script);
        v.ready = verifiedResource(file.c_str(), v.length, v.digest);
        if (!v.ready)
            partial = true;
    }
    spdlog::info("Menu routes repair={} plug={} mittens={} belt={} gag={}", repairForm != nullptr, plugMenu, mittenMenu, beltMenu, gagMenu);
    if (!hasReceiver(vm, "BSSWearablePick", "AcceptMenuAction"))
        return reject(State::hostMissing, "BSSWearablePick.AcceptMenuAction unavailable");
    if (verifiedResource("Scripts\\zadcFurnitureScript.pex", 54054, "669e325aa7f32f0e5f7f283926e7e911c0fea49cbc957dc5b08d221006571b2c") &&
        hasReceiver(vm, "BSSFurniture", "AcceptFurnitureAction")) {
        auto locked = data->LookupForm<RE::BGSMessage>(0x22fc, "Devious Devices - Contraptions.esm");
        auto escape = data->LookupForm<RE::BGSMessage>(0x2869, "Devious Devices - Contraptions.esm");
        if (verifiedMenu(locked, {"Unlock with key", "Try to escape", "Examine device", "Carry on"}, "DDC 0022FC") &&
            verifiedMenu(escape, {"Struggle", "Pick Lock", "Break Device", "Nothing"}, "DDC 002869")) {
            lockedForm = locked;
            furnitureEscape = escape;
        }
    }
    spdlog::info("Furniture menu routes verified={}", lockedForm != nullptr);
    if (!lockedForm)
        spdlog::warn("DD furniture left native: check script fingerprint, message checks and BSSFurniture receiver");
    if (!plugMenu || !mittenMenu || !beltMenu || !gagMenu || !repairForm || !lockedForm)
        partial = true;
    resume = current;
    Resume entry = onReturn;
    if (!REL::safe_write(address, &entry, sizeof(entry), &current, sizeof(current))) {
        resume = nullptr;
        return reject(State::conflict, "ReturnFromLatent changed during installation or write failed");
    }
    installedSlot = address;
    route = State::ready;
    return true;
}

bool stillInstalled()
{
    if (!installedSlot || route != State::ready)
        return false;
    if (*reinterpret_cast<Resume *>(installedSlot) != onReturn) {
        enabled = false;
        return reject(State::conflict, "ReturnFromLatent replaced after installation");
    }
    return true;
}
} // namespace

String status(Tag *)
{
    switch (route.load()) {
    case State::ready:
        if (stillInstalled())
            return partial ? "$BSS_RoutePartial" : "$BSS_RouteReady";
        return "$BSS_RouteConflict";
    case State::runtime: return "$BSS_RouteRuntime";
    case State::script: return "$BSS_RouteScript";
    case State::record: return "$BSS_RouteRecord";
    case State::text: return "$BSS_RouteText";
    case State::conflict: return "$BSS_RouteConflict";
    case State::layout: return "$BSS_RouteLayout";
    case State::hostMissing: return "$BSS_RouteHost";
    default: return "$BSS_RouteUnknown";
    }
}

void update(std::uint32_t type)
{
    using M = SKSE::MessagingInterface;
    if (type == M::kDataLoaded && route == State::unknown) {
        if (auto ui = RE::UI::GetSingleton())
            ui->AddEventSink<RE::MenuOpenCloseEvent>(&visits);
        const bool installed = install();
        spdlog::info("DD menu installed={} partial={}", installed, partial.load());
    }
    if (type == M::kPreLoadGame || type == M::kNewGame || type == M::kPostLoadGame) {
        forgetPickMenu();
        std::lock_guard g(guard);
        pending = {};
        enabled = type != M::kPreLoadGame && stillInstalled();
    }
}

int inventoryVisit(Tag *, int request)
{
    if (!request)  // Direct adapter entry, without a VM menu request.
        return visits.revision.load();
    std::lock_guard g(guard);
    return pending.id == request ? pending.visit : -1;
}

void closeInventory(Tag *, int id, int visit)
{
    SKSE::GetTaskInterface()->AddTask([id, visit] {
        {
            std::lock_guard g(lock);
            // Positive IDs are silent Active selections, negative IDs are reserved Auto attempts.
            if (id > 0 ? !escape::matchesVisit(id) :
                (!id || action.id != id || action.mode != Effort::reserved || action.result != effortResult::running))
                return;
        }
        auto ui = RE::UI::GetSingleton();
        if (!ui || visit != visits.revision || !ui->IsMenuOpen(RE::InventoryMenu::MENU_NAME))
            return;
        // Tab -> Items leaves a pausing parent. Preserve normal inventory hide for both routes.
        if (ui->IsMenuOpen(RE::TweenMenu::MENU_NAME))
            RE::TweenMenu::CloseTweenMenu();
        closeMenu("InventoryMenu");
    });
}

static int takeRequest(int id, RE::FormID item, RE::FormID body)
{
    std::lock_guard g(guard);
    if (!enabled || !id || id != pending.id || Clock::now() >= pending.expires ||
        item != pending.inventory || body != pending.rendered)
        return 0;
    auto op = pending.op;
    pending = {};
    return op;
}

int claim(Tag *, int id, Armor *inv, Armor *render)
{
    return inv && render ? takeRequest(id, inv->GetFormID(), render->GetFormID()) : 0;
}
int claimFurniture(Tag *, int id, RE::TESObjectREFR *ref)
{
    return ref ? takeRequest(id, ref->GetFormID(), 0) : 0;
}
} // namespace bss::menu
