#include "Core.h"
#include <SKSE/InputMap.h>
#include <spdlog/sinks/basic_file_sink.h>

namespace bss
{
void send(const char *name, const char *arg, float number)
{
    if (std::string_view(name) != "BSS_Internal" || std::string_view(arg) == "finish")
        spdlog::info("Meter event {}: source={}, value={:.3f}, meter={:.2f}", name, arg, number, meter.level);
    SKSE::ModCallbackEvent event{name, arg, number, RE::PlayerCharacter::GetSingleton()};
    SKSE::GetModCallbackEventSource()->SendEvent(&event);
}
// The POV control can share a keyboard binding with Resist. Read only the
// configured key from the game's current keyboard state, independently of
// the down/up notifications used by other controls. Never consume the event.
void sampleResistKey(int key, bool pressed, bool blocked, float energy)
{
    if (blocked && pressed && meter.heldKeyboardKey != key)
        meter.releaseRequired = key;
    if (!pressed || meter.releaseRequired != key)
        meter.releaseRequired = -1;
    const int held = pressed ? key : -1;
    if (held != meter.heldKeyboardKey)
    {
        if (meter.vibStrength || meter.level > 0 || meter.resisting)
            spdlog::info("Resist key {}: down={}, eventState={}, paused={}, performing={}, action={}, scene={}, stamina={:.2f}, meter={:.2f}",
                         key, pressed, keys[key], blocked, meter.performance, action.id, meter.sexScene, energy, meter.level);
        meter.heldKeyboardKey = held;
    }
    keys[key] = !blocked && pressed && meter.releaseRequired != key;
}
bool controlsBlocked(RE::UI *ui, bool dialogue, bool custom)
{
    return dialogue || custom || ui->numItemMenus || ui->numApplicationMenus ||
        ui->IsMenuOpen("Lockpicking Menu") ||
        ui->IsMenuOpen("Console") || ui->IsMenuOpen("InventoryMenu") || ui->IsMenuOpen("ContainerMenu") ||
        ui->IsMenuOpen("Journal Menu") || ui->IsMenuOpen("MessageBoxMenu") || ui->IsMenuOpen("TweenMenu") ||
        ui->IsMenuOpen("MagicMenu") || ui->IsMenuOpen("MapMenu") || ui->IsMenuOpen("FavoritesMenu") ||
        ui->IsMenuOpen("BarterMenu") || ui->IsMenuOpen("Book Menu") ||
        ui->IsMenuOpen("Crafting Menu") || ui->IsMenuOpen("GiftMenu") || ui->IsMenuOpen("Training Menu");
}
bool menuControls(RE::UI *ui)
{
    return !ui || ui->GameIsPaused() || ui->IsMenuOpen("Main Menu") || ui->IsMenuOpen("Loading Menu") ||
        controlsBlocked(ui,ui->IsMenuOpen("Dialogue Menu"),ui->IsMenuOpen("CustomMenu"));
}
void tick()
{
    std::lock_guard g(lock);
    auto now = Clock::now();
    float wall = previous == Clock::time_point{}
                     ? 0
                     : std::clamp(std::chrono::duration<float>(now - previous).count(), 0.f, .1f);
    previous = now;
    if (!active)
        return;
    auto p = RE::PlayerCharacter::GetSingleton();
    auto ui = RE::UI::GetSingleton();
    if (!p || !ui || ui->IsMenuOpen("Main Menu") || ui->IsMenuOpen("Loading Menu"))
    {
        previous = {};
        escape::interrupt();
        escape::refreshHud(ui);
        return;
    }
    // Reconciliation owns paired work only. Local effort and lock exits must still run.
    auto npc = partner.actor && !partner.restoring ? RE::TESForm::LookupByID<RE::Actor>(partner.actor) : nullptr;
    if (p->IsDead())
    {
        tickPair(npc, PairClock::interrupted, 0);
        meter.pendingShock = 0;
        if (!meter.dead)
        {
            meter.dead = true;
            meter.resistTime = 0;
            meter.level = 0;
            if (action.id)
                action.result = effortResult::interrupted;
        }
        resist(false);
        escape::interrupt();
        escape::refreshHud(ui);
        updateHud(ui);
        return;
    }
    meter.dead = false;
    const bool pick = action.mode == Effort::nativeLock;
    if (pick)
    {
        resist(false);
        stepPick(p, ui, wall);
    }
    auto faction = RE::TESForm::LookupByID<RE::TESFaction>(meter.sceneFaction);
    meter.sexScene = faction && p->IsInFaction(faction);
    const auto timer = RE::BSTimer::GetSingleton();
    const float scale = RE::BSTimer::QGlobalTimeMultiplier();
    const bool dialogue = ui->IsMenuOpen("Dialogue Menu");
    const bool custom = ui->IsMenuOpen("CustomMenu");
    const bool paused = !timer || timer->pauseCount || !(scale > 0) || ui->GameIsPaused() ||
        (partner.wheelHold && custom);
    const bool menu = pick || paused || controlsBlocked(ui,dialogue,custom);
    // The polling task can run more than once per frame. Never consume the
    // renderer's frame delta per task, or count the boundary out of a pause.
    static bool wasPaused = true;
    const float game = paused || wasPaused ? 0.f : wall * scale;
    if (!paused && !meter.awaitingContext) {
        if (wasPaused) meter.nextScan = partner.stats.nextScan = {};
        refreshEquipmentStats(p);
    }
    wasPaused = paused;
    const auto clock = partner.token && !partner.restoring ? pairClock(p,npc) : PairClock::suspended;
    const float pairStep = std::exchange(partner.resumed, false) || clock != PairClock::running ? 0.f : game;
    auto input = RE::BSInputDeviceManager::GetSingleton();
    auto keyboard = input ? input->GetKeyboard() : nullptr;
    const int key = static_cast<int>(setting("ResistKey"));
    const bool readKey = keyboard && key > 0 && key < 256 && setting("OrgasmEnabled");
    const bool pressed = readKey && keyboard->IsPressed(key);
    escape::sampleKeys(keyboard,menu,readKey ? key : 0,pressed);
    if (!meter.awaitingContext)
    {
        if (readKey)
            sampleResistKey(key,pressed,menu,p->AsActorValueOwner()->GetActorValue(stamina));
        if (paused) resist(false);
        else if (game > 0) stepMeter(p, game, meter, action, menu, meter.pulse && pairStep <= 0);
    }
    escape::step(p,ui,menu,now);
    escape::refreshHud(ui);
    if (!menu && game > 0 && action.mode != Effort::active)
        stepAction(p, game);
    const auto elapsed = partner.elapsed;
    const auto finishes = partner.stats.finishes;
    tickPair(npc, clock, pairStep, menu);
    static bool reported = false;
    const bool liveDialogue = partner.token && dialogue && partner.elapsed > elapsed;
    if (liveDialogue && !reported)
        spdlog::info("Pair clock advancing in dialogue, follower pulse={}",partner.stats.pulse!=0);
    reported = liveDialogue;
    if (finishes != partner.stats.finishes)
        spdlog::info("Follower finish, dialogue={}",dialogue);
    updateHud(ui);
}
class ShockEffects final : public RE::BSTEventSink<RE::TESMagicEffectApplyEvent>
{
    RE::BSEventNotifyControl ProcessEvent(const RE::TESMagicEffectApplyEvent *event,
                                          RE::BSTEventSource<RE::TESMagicEffectApplyEvent> *) override
    {
        std::lock_guard g(lock);
        if (active && Clock::now() >= meter.spellEchoUntil && event && event->target && event->target.get() == RE::PlayerCharacter::GetSingleton() &&
            std::find(meter.shockEffectIDs.begin(), meter.shockEffectIDs.end(), event->magicEffect) != meter.shockEffectIDs.end())
            meter.pendingShock = std::max(meter.pendingShock, 1);
        return RE::BSEventNotifyControl::kContinue;
    }
};
bool observePickExit(RE::UI *ui, bool keyboard, unsigned code)
{
    // Rotation keys can carry unrelated context labels. Never treat them as quit.
    if ((keyboard && (code == 30 || code == 32)) || !action.opened ||
        !ui || !ui->IsMenuOpen("Lockpicking Menu") || ui->numPausesGame > 1 ||
        ui->IsMenuOpen("Console") || ui->IsMenuOpen("Journal Menu") ||
        ui->IsMenuOpen("MessageBoxMenu") || ui->IsMenuOpen("TweenMenu"))
        return false;
    const auto target = RE::LockpickingMenu::GetTargetReference();
    if (!target || &*target != RE::TESForm::LookupByID<RE::TESObjectREFR>(action.pick))
        return false;
    action.exitAt = Clock::now();
    action.exitRequested = true;
    return true;
}
class Input final : public RE::BSTEventSink<RE::InputEvent *>
{
    RE::BSEventNotifyControl ProcessEvent(RE::InputEvent *const *list, RE::BSTEventSource<RE::InputEvent *> *) override
    {
        std::lock_guard g(lock);
        for (auto e = list ? *list : nullptr; e; e = e->next)
            if (auto b = e->AsButtonEvent())
            {
                auto code = b->GetIDCode();
                if (b->GetDevice() == RE::INPUT_DEVICE::kMouse)
                    code += 256;
                else if (b->GetDevice() == RE::INPUT_DEVICE::kGamepad)
                    code = SKSE::InputMap::GamepadMaskToKeycode(code);
                if (code >= keys.size())
                    continue;
                const bool controls = b->IsDown() && !menuControls(RE::UI::GetSingleton());
                if (controls)
                    keys[code] = true;
                if (!b->IsPressed())
                    keys[code] = false;
                if ((b->IsDown() || !b->IsPressed()) &&
                    (code == setting("EscapeKey") || code == setting("ResistKey")))
                    escape::input(code,b->IsDown(),b->IsDown() ? !controls : menuControls(RE::UI::GetSingleton()));
                // Observe vanilla exit intent, never intercept or remap the key.
                if (action.mode == Effort::nativeLock && b->IsDown() && action.result == effortResult::running)
                {
                    const auto event = b->QUserEvent();
                    const bool keyboard = b->GetDevice() == RE::INPUT_DEVICE::kKeyboard;
                    const bool candidate = event == "Cancel" || event == "Back" ||
                        (keyboard && (code == 1 || code == 15)) ||
                        (b->GetDevice() == RE::INPUT_DEVICE::kGamepad && code == SKSE::InputMap::kGamepadButtonOffset_B);
                    if (candidate)
                    {
                        const bool accepted = observePickExit(RE::UI::GetSingleton(), keyboard, code);
                        spdlog::info("Pick {} exit candidate: device={}, code={}, event={}, accepted={}, elapsed={:.2f}",
                            action.id, static_cast<int>(b->GetDevice()), code, event.c_str() ? event.c_str() : "", accepted, action.elapsed);
                    }
                }
                if (controls && code == setting("CancelKey") && automatic(action.mode))
                    cancel = true;
            }
        return RE::BSEventNotifyControl::kContinue;
    }
};
namespace menu { void update(std::uint32_t type); }
void message(SKSE::MessagingInterface::Message *m)
{
    menu::update(m->type);
    using Msg = SKSE::MessagingInterface;
    std::lock_guard g(lock);
    if (m->type == Msg::kDataLoaded)
    {
        static ShockEffects shockEffects;
        RE::ScriptEventSourceHolder::GetSingleton()->AddEventSink(&shockEffects);
        static Input input;
        RE::BSInputDeviceManager::GetSingleton()->AddEventSink(&input);
        // Only enqueue work here. All engine reads and effects run inside the SKSE task.
        std::thread([] {
            static std::atomic_bool queued = false;
            auto tasks = SKSE::GetTaskInterface();
            for (;;)
            {
                if (!queued.exchange(true))
                    tasks->AddTask([] {
                        tick();
                        queued = false;
                    });
                std::this_thread::sleep_for(std::chrono::milliseconds(4));
            }
        }).detach();
    }
    if (m->type == Msg::kPreLoadGame)
    {
        // Last pre-load boundary with current-world sound IDs. Never touch
        // actors, faction ranks or the saved VM from revert/load callbacks.
        for (auto &p : partner.presentation)
            if (p.request && p.sound.IsValid()) p.sound.Stop();
        active = false;
        resetTransient();
    }
    if (m->type == Msg::kNewGame || m->type == Msg::kPostLoadGame)
    {
        active = true;
        previous = {};
    }
}

} // namespace bss
SKSEPluginLoad(const SKSE::LoadInterface *skse)
{
    SKSE::Init(skse);
    if (auto path = SKSE::log::log_directory())
    {
        auto sink = std::make_shared<spdlog::sinks::basic_file_sink_mt>((*path / "DeviousMechanics.log").string(), true);
        spdlog::set_default_logger(std::make_shared<spdlog::logger>("DeviousMechanics", sink));
        spdlog::flush_on(spdlog::level::info);
    }
    bss::readConfig();
    bss::readIniConfig();
    spdlog::info("Devious Mechanics v" DM_VERSION " pulsebridge=1 stopeffortif=1 menuclock=1 initialized for Skyrim {}", skse->RuntimeVersion().string());
    auto s = SKSE::GetSerializationInterface();
    s->SetUniqueID('kBSS');
    s->SetSaveCallback(bss::save);
    s->SetLoadCallback(bss::load);
    s->SetRevertCallback([](SKSE::SerializationInterface *) {
        std::lock_guard guard(bss::lock);
        bss::resetTransient();
        bss::active = false;
    });
    return SKSE::GetPapyrusInterface()->Register(bss::bind) &&
           SKSE::GetMessagingInterface()->RegisterListener(bss::message);
}

