// Narrow offline doubles for MenuPick.cpp. No game memory, script loading or VM installation.
#include <cassert>
#include <chrono>
#include <mutex>
#include <atomic>
#include <vector>
#include <string>
#include <cstring>
#include <cstdio>
using Clock = std::chrono::steady_clock;
using Tag = void;
int GetCurrentThreadId()
{
    return 9;
}
namespace spdlog
{
template <class... T> void warn(T...) {}
template <class... T> void info(T...)
{
}
} // namespace spdlog
namespace RE
{
using FormID = unsigned;
using VMStackID = unsigned;
using VMTypeID = int;
enum class FormType
{
    Message = 1,
    ActorCharacter = 2,
    Quest = 3,
    Reference = 4
};
struct BGSKeyword
{
    static constexpr int FORMTYPE = 4;
};
struct TESObjectMISC
{
    static constexpr int FORMTYPE = 5;
};
struct Button
{
    struct { bool head{}; } conditions;
    std::string text = "Unlock";
};
struct BGSMessage
{
    static constexpr int FORMTYPE = 1;
    bool overridden{}, deleted{};
    int GetFile(int i = -1) const { return overridden && i == -1 ? 2 : 1; }
    bool IsDeleted() const { return deleted; }
    unsigned GetFormID() { return 123; }
    Button b;
    std::vector<Button *> menuButtons{&b, &b, &b};
};
struct TESKey
{
    static constexpr int FORMTYPE = 7;
    bool ordinary = true;
    bool HasKeyword(BGSKeyword *)
    {
        return ordinary;
    }
} metal;
struct TESObjectREFR
{
    unsigned GetFormID()
    {
        return 345;
    }
    bool IsDeleted()
    {
        return false;
    }
} ref;
BGSMessage root, repair, front, locked, escapeMsg;
struct TESQuest
{
};
struct TESObjectARMO
{
    static constexpr int FORMTYPE = 6;
    int id = 1;
    bool protectedItem = false;
    unsigned GetFormID()
    {
        return id;
    }
    bool HasKeyword(BGSKeyword *)
    {
        return protectedItem;
    }
    bool IsDeleted()
    {
        return false;
    }
} inv, visible;
struct Main
{
    struct
    {
        int threadID = 9;
    } runtime;
    auto GetMainRuntimeData()
    {
        return runtime;
    }
    static Main *GetSingleton()
    {
        static Main m;
        return &m;
    }
};
struct PlayerCharacter
{
    bool worn = true;
    TESObjectARMO *GetWornArmor(unsigned, bool)
    {
        return worn ? &visible : nullptr;
    }
    static PlayerCharacter *GetSingleton()
    {
        static PlayerCharacter pc;
        return &pc;
    }
};
template <class T> using BSScrapArray = std::vector<T>;
template <class T> struct BSTSmartPointer
{
    T *p{};
    T *get() const
    {
        return p;
    }
    T *operator->() const
    {
        return p;
    }
    operator bool() const
    {
        return p != nullptr;
    }
};
namespace BSScript
{
struct Object;
struct Type;
struct ArgumentType
{
    Type *declared{};
    Type *GetTypeInfo() const { return declared; }
};
struct Variable
{
    Object *ptr{};
    Type *declared{};
    ArgumentType GetType() const;
    void SetObject(BSTSmartPointer<Object> object, Type *type)
    {
        ptr = object.get();
        declared = type;
    }
    int n = 1;
    bool b = true;
    float f = 15;
    bool none = true;
    bool IsInt() const
    {
        return true;
    }
    int GetSInt() const
    {
        return n;
    }
    void SetSInt(int i)
    {
        n = i;
    }
    bool IsObject() const
    {
        return ptr != nullptr;
    }
    BSTSmartPointer<Object> GetObject() const
    {
        return {ptr};
    }
    bool isbool = true;
    bool IsBool()
    {
        return isbool;
    }
    bool GetBool()
    {
        return b;
    }
    bool IsFloat()
    {
        return true;
    }
    float GetFloat()
    {
        return f;
    }
    bool IsNoneObject()
    {
        return none;
    }
    bool IsNoneArray()
    {
        return false;
    }
    bool IsArray()
    {
        return true;
    }
    std::vector<int> *GetArray()
    {
        static std::vector<int> x{2};
        return &x;
    }
};
struct IStackCallbackFunctor
{
};
struct IFunctionArguments
{
    virtual ~IFunctionArguments() {};
    virtual bool operator()(BSScrapArray<Variable> &) const = 0;
};
struct Fn
{
    std::string name;
    int count;
    const char *type = "zadEquipScript";
    struct Fixed : std::string
    {
        using std::string::string;
    };
    const std::string &GetName()
    {
        return name;
    }
    std::string GetObjectTypeName()
    {
        return type;
    }
    int GetParamCount()
    {
        return count;
    }
    bool GetIsStatic()
    {
        return false;
    }
    std::string GetStateName()
    {
        return "";
    }
};
Variable flag;
bool missing = false;
struct Type
{
    struct V
    {
        std::string name = "isLockManipulated";
        Variable type;
    } var;
    V *GetVariableIter()
    {
        return &var;
    }
    unsigned GetNumVariables()
    {
        return 1;
    }
    Type *GetRawType() { return this; }
    const char *n = "zadEquipScript";
    Type *par{};
    struct Member
    {
        BSTSmartPointer<Fn> func;
    };
    Member mem{};
    const char *GetName()
    {
        return n;
    }
    bool IsLinkedValid()
    {
        return true;
    }
    Type *GetParent()
    {
        return par;
    }
    unsigned GetNumNamedStates()
    {
        return 0;
    }
    Member *GetMemberFuncIter()
    {
        return &mem;
    }
    unsigned GetNumMemberFuncs()
    {
        return mem.func ? 1 : 0;
    }
};
struct Object
{
    void *ref{};
    Type type;
    Variable *GetVariable(const char *k)
    {
        assert(std::string(k) == "isLockManipulated");
        return missing ? nullptr : &flag;
    }
    Variable *GetProperty(const char *name);
    void *Resolve(int)
    {
        return ref;
    }
    void *GetHandle()
    {
        return ref;
    }
    Type *GetTypeInfo()
    {
        return &type;
    }
};
ArgumentType Variable::GetType() const
{
    return {declared ? declared : ptr->GetTypeInfo()};
}
Object player{PlayerCharacter::GetSingleton()}, npc{&inv}, message, device, api, item{&inv}, render{&visible},
    kw{&device};
Variable lib{&api}, who{&player}, msg{&message}, first{&item}, second{&render}, key{&kw}, tools, allow, chance,
    wearer;
Object topMsg{&front}, confirm{&repair}, realKey{&metal}, fmenu{&locked}, esmenu{&escapeMsg}, rootmsg{&root};
Variable tm{&topMsg}, cm{&confirm}, rk{&realKey}, fm{&fmenu}, em{&esmenu}, rootv{&rootmsg}, scripted, locks,
    events;
Variable *Object::GetProperty(const char *k)
{
    std::string n = k;
    if (n == "libs")
        return &lib;
    if (n == "PlayerRef")
        return &who;
    if (n == "DeviceWearer")
        return &wearer;
    if (n == "zad_DD_EscapeDeviceMSG")
        return &rootv;
    if (n == "zad_DeviceMsg")
        return &tm;
    if (n == "zad_DD_RepairLockMSG")
        return &cm;
    if (n == "DeviceKey")
        return &rk;
    if (n == "user")
        return &wearer;
    if (n == "zadc_DeviceMsgPlayerLocked")
        return &fm;
    if (n == "zadc_EscapeDeviceMSG")
        return &em;
    if (n == "ScriptedDevice")
        return &scripted;
    if (n == "NumberOfKeysNeeded")
        return &locks;
    if (n == "SendDeviceModEvents")
        return &events;
    if (n == "deviceInventory")
        return &first;
    if (n == "deviceRendered")
        return &second;
    if (n == "AllowedLockPicks")
        return &tools;
    if (n == "AllowLockPick")
        return &allow;
    if (n == "LockPickEscapeChance")
        return &chance;
    return &key;
}
struct Stack;
struct StackFrame
{
    Stack *parent;
    StackFrame *previousFrame;
    BSTSmartPointer<Fn> owningFunction;
    Variable self;
    unsigned size = 1;
    int GetPageForFrame()
    {
        return 0;
    }
    Variable arg{&player};
    Variable &GetStackFrameVariable(int, int)
    {
        return arg;
    }
};
struct Stack
{
    unsigned stackID = 1;
    unsigned frames = 4;
    StackFrame *top{};
    std::vector<int> pages{1};
};
namespace Internal
{
struct VirtualMachine
{
    Stack s;
    bool send = true;
    int count = 0;
    int last = 0;
    bool GetStackByID(unsigned, BSTSmartPointer<Stack> &o)
    {
        o.p = &s;
        return true;
    }
    VirtualMachine *GetObjectHandlePolicy()
    {
        return this;
    }
    int GetHandleForObject(FormType, TESQuest *)
    {
        return 1;
    }
    bool mismatch = false;
    bool FindBoundObject(void *, const char *, BSTSmartPointer<Object> &o)
    {
        o.p = mismatch ? &api : &device;
        return true;
    }
    bool FindBoundObject(int, const char *, BSTSmartPointer<Object> &o)
    {
        o.p = &api;
        return true;
    }
    bool DispatchStaticCall(std::string obj, std::string fn, IFunctionArguments *args,
                            BSTSmartPointer<IStackCallbackFunctor> &)
    {
        assert((obj == "BSSWearablePick" && fn == "AcceptMenuAction") ||
               (obj == "BSSFurniture" && fn == "AcceptFurnitureAction"));
        std::vector<Variable> out;
        assert((*args)(out) && out.size() == 2 && out[0].ptr == &device);
        // Static Papyrus calls require the parameter's declared script type.
        // Object identity alone cannot distinguish a derived DeviceMenu frame.
        const char *expected = obj == "BSSWearablePick" ? "zadEquipScript" : "zadcFurnitureScript";
        auto actual = out[0].GetType().GetTypeInfo();
        assert(actual && _stricmp(actual->GetName(), expected) == 0);
        last = out[1].n;
        ++count;
        delete args;
        return send;
    }
};
} // namespace Internal
} // namespace BSScript
} // namespace RE
using namespace RE;

#include "dispatch.inc"

bool accessible = false;
bool piercingAccessible(const Object &, RE::PlayerCharacter *, ExtraMenu)
{
    return accessible;
}

int resumes = 0, value = 0;
void original(VM *, unsigned, const Var &v)
{
    ++resumes;
    value = v.n;
}
int main()
{
    using namespace RE::BSScript;
    BGSMessage checked;
    auto valid = [&]() { return verifiedMenu(&checked, {"Unlock", "Unlock", "Unlock"}, "fixture", true); };
    assert(valid());
    checked.overridden = true;
    assert(!valid() && route == State::record);
    checked.overridden = false;
    checked.b.text = "Translated";
    assert(!valid() && route == State::text);
    checked.b.text = "Unlock";
    checked.b.conditions.head = true;
    assert(!valid() && route == State::record);
    VM vm;
    auto s = &vm.s;
    visible.id = 2;
    menuForm = &root;
    repairForm = &repair;
    lockedForm = &locked;
    furnitureEscape = &escapeMsg;
    message.ref = menuForm;
    Fn on{"OnUnequipped", 1}, top{"DeviceMenu", 1}, escape{"DeviceMenuRemoveWithoutKey", 0},
        show{"Show", 9, "Message"};
    Frame a{s, nullptr, {&on}, {&device}}, b{s, &a, {&top}, {&device}}, c{s, &b, {&escape}, {&device}},
        d{s, &c, {&show}, {&message}};
    s->top = &d;
    enabled = true;
    resume = original;
    auto test = [&](int choice, int expected, int sends) {
        Var v;
        v.n = choice;
        vm.count = resumes = 0;
        onReturn(&vm, 1, v);
        static int testNo = 0;
        ++testNo;
        if (value != expected || vm.count != sends)
            fprintf(stderr, "test %d button %d value %d expected %d sends %d wanted %d\n", testNo, choice, value,
                    expected, vm.count, sends);
        assert(value == expected && resumes == 1 && vm.count == sends && v.n == choice);
    };
    auto pass = [&] { test(1, 1, 0); };
    for (int i : {-1, 3, 4, 5})
        test(i, i, 0);
    enabled = false;
    pass();
    enabled = true;
    a.arg.ptr = &npc;
    pass();
    a.arg.ptr = &player;
    wearer.ptr = &npc;
    pass();
    wearer.ptr = nullptr;
    message.ref = nullptr;
    pass();
    message.ref = menuForm;
    b.self.ptr = &npc;
    pass();
    b.self.ptr = &device;
    inv.protectedItem = true;
    pass();
    inv.protectedItem = false;
    visible.protectedItem = true;
    pass();
    visible.protectedItem = false;
    tools.none = false;
    pass();
    tools.none = true;
    chance.f = -1;
    pass();
    chance.f = 0;
    test(1, -1, 1);
    assert(claim(nullptr, vm.last, &inv, &visible) == Pick);
    assert(!claim(nullptr, vm.last, &inv, &visible));
    chance.f = 15;
    allow.b = false;
    pass();
    allow.b = true;
    PlayerCharacter::GetSingleton()->worn = false;
    pass();
    PlayerCharacter::GetSingleton()->worn = true;
    Main::GetSingleton()->runtime.threadID = 0;
    pass();
    Main::GetSingleton()->runtime.threadID = 9;
    Type parent;
    device.type.par = &parent;
    device.type.n = "BSSPick_Example";
    pass();
    b.self.declared = &parent;
    device.type.n = "NewType";
    Fn custom{"EscapeAttemptLockPick", 0};
    device.type.mem.func.p = &custom;
    pass();
    device.type.mem.func.p = nullptr;
    vm.send = false;
    test(1, 1, 1);
    vm.send = true;
    test(1, -1, 1);
    assert(!claim(nullptr, vm.last, &visible, &inv));
    assert(claim(nullptr, vm.last, &inv, &visible));
    assert(!claim(nullptr, vm.last, &inv, &visible));
    device.type.n = "zadEquipScript";
    test(1, -1, 1);
    pending.expires = {};
    assert(!claim(nullptr, vm.last, &inv, &visible));

    auto take = [&](int button, int op) {
        test(button, -1, 1);
        assert(claim(nullptr, vm.last, &inv, &visible) == op);
    };
    take(0, Struggle);
    take(2, Cut);
    take(1, Pick);
    device.type.n = "Other";
    custom.name = "EscapeAttemptCut";
    device.type.mem.func.p = &custom;
    test(2, 2, 0);
    take(0, Struggle);
    device.type.mem.func.p = nullptr;
    message.ref = &repair;
    test(1, 1, 0);
    take(0, Repair);
    d.previousFrame = &b;
    message.ref = &front;
    take(1, Unlock);
    metal.ordinary = false;
    pass();
    metal.ordinary = true;
    front.b.text = "Not a key";
    pass();
    front.b.text = "Unlock";
    b.self.declared = &device.type;
    device.type.n = top.type = "zadPiercingNippleScript";
    pass();
    variants[1].ready = true;
    pass();
    accessible = true;
    take(1, Unlock);
    device.type.n = top.type = "zadPiercingVaginalScript";
    variants[3].ready = true;
    take(1, Unlock);
    d.previousFrame = &c;
    message.ref = &root;
    take(0, Struggle);
    take(2, Cut);
    take(1, Pick);
    assert(b.self.declared == &device.type && device.type.par == &parent);
    d.previousFrame = &b;
    message.ref = &front;
    device.type.n = top.type = "zadPlugScript";
    pass();
    // The same standard menu branch must cover a locking plug without a pick chance.
    d.previousFrame = &c;
    message.ref = &root;
    chance.f = 0;
    pass(); // unknown plug script
    plugMenu = true;
    tools.none = false;
    pass();
    tools.none = true;
    allow.b = false;
    pass();
    allow.b = true;
    inv.protectedItem = true;
    pass();
    inv.protectedItem = false;
    a.arg.ptr = &npc;
    pass();
    a.arg.ptr = &player;
    vm.send = false;
    test(1, 1, 1);
    vm.send = true;
    take(1, Pick);
    assert(!claim(nullptr, vm.last, &inv, &visible));
    chance.f = 10;
    take(1, Pick);
    d.previousFrame = &b;
    message.ref = &front;
    chance.f = 0;
    take(1, PlugKey);
    chance.f = 15;
    assert(b.self.declared == &device.type);
    Type plug = device.type;
    device.type.n = "zadPlugPumpsScript";
    device.type.par = &plug;
    b.self.declared = &plug;
    take(1, PlugKey);
    device.type.par = &parent;
    b.self.declared = &device.type;
    device.type.n = top.type = "zadx_BondageMittensScript";
    mittenMenu = true;
    pass();
    d.previousFrame = &c;
    message.ref = &root;
    take(2, Cut);
    on = {"OnActivate", 1, "zadcFurnitureScript"};
    top = {"DeviceMenuUnlock", 0, "zadcFurnitureScript"};
    escape = {"EscapeAttempt", 0, "zadcFurnitureScript"};
    device.ref = &ref;
    device.type.n = "zadcFurnitureScript";
    wearer.ptr = &player;
    scripted.b = false;
    message.ref = &escapeMsg;
    chance.f = 0;
    pass();
    chance.f = 15;
    test(0, 0, 0);
    test(2, 2, 0);
    test(1, -1, 1);
    assert(claimFurniture(nullptr, vm.last, &ref) == FurniturePick);
    d.previousFrame = &b;
    message.ref = &locked;
    auto native = [&] { test(0, 0, 0); };
    flag.b = true;
    native();
    flag.b = false;
    missing = true;
    native();
    missing = false;
    flag.isbool = false;
    native();
    flag.isbool = true;
    device.type.var.type.isbool = false;
    native();
    device.type.var.type.isbool = true;
    device.type.var.name = "other";
    native();
    device.type.var.name = "isLockManipulated";
    vm.mismatch = true;
    native();
    vm.mismatch = false;
    wearer.ptr = &npc;
    native();
    wearer.ptr = &player;
    scripted.b = true;
    native();
    scripted.b = false;
    locks.n = 2;
    events.b = false;
    native();
    events.b = true;
    device.type.n = "BSSFurniture";
    native();
    device.type.n = "zadcFurnitureScript";
    test(0, -1, 1);
    assert(claimFurniture(nullptr, vm.last, &ref) == FurnitureKey);
    assert(!claimFurniture(nullptr, vm.last, &ref));
    puts("PASS 8 native menu operations, exclusions, duplicate, manipulated/missing/wrong type, NPC and instance "
         "mismatch");
}
