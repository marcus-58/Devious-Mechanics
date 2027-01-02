#pragma once

#include "IniConfig.h"
#include "EscapeCodes.h"

#include <RE/Skyrim.h>
#include <SKSE/SKSE.h>
#include <Windows.h>
#include <random>

namespace bss
{
using Tag = RE::StaticFunctionTag;
using String = RE::BSFixedString;
using Clock = std::chrono::steady_clock;
constexpr auto stamina = RE::ActorValue::kStamina;
constexpr auto damage = RE::ACTOR_VALUE_MODIFIER::kDamage;
inline std::recursive_mutex lock;
enum DeviceKeyword : size_t
{
    PlugVaginal,
    PlugAnal,
    PiercingsNipple,
    PiercingsVaginal,
    Clamps,
    Gag,
    GagLarge,
    GagPanel,
    Blindfold,
    Hood,
    InflatablePlugVaginal,
    InflatablePlugAnal,
    VibratingVeryStrong,
    VibratingStrong,
    Vibrating,
    VibratingWeak,
    VibratingVeryWeak,
    VibratingRandom,
    VibrateOnSpellCast,
    ChaosPlug, KeywordCount
};
struct Meter
{
    Clock::time_point spellEchoUntil{};
    float completedLevel{-1}; // transient sample for the last natural pulse completion
    int lastPulse{}, pulse{}, outcome{}, finishes{}, edges{}, starts{}, stimulus{};
    // Runtime evidence for this actor's latest finish. Never revive a saved request ID.
    int finishPulse{};
    float remaining{}, supplement{};
    // Unpaired player signal. A staged ticket never contributes and is not serialized.
    struct SoloSignal {
        int request{}, ticket{};
        float minimum{};
    } solo;
    bool commanded{};
    int sources{};
    bool equipmentLimited{};
    float level{}, resistTime{}, arousal{50.f}, edgeTime{}, soundTime{};
    int vibStrength{}, vaginalInflation{}, analInflation{};
    float vibratorMult{}, fallbackMult{}, deferElapsed{};
    bool keywordsReady{}, orgasmDeferred{}, deferFlashed{};
    Clock::time_point nextScan{};
    std::array<RE::FormID, KeywordCount> keywordIDs{};
    std::array<bool, KeywordCount> worn{};
    std::array<float, 6> interactSensitivity{};
    bool resisting{}, denial{}, sexScene{}, performance{}, dead{};
    int heldKeyboardKey{-1}, releaseRequired{-1};
    struct ResistCharge
    {
        double remainder{};
        float seconds{}, charged{}, suppressed{}, initial{}, last{};
    } resistCharge;
    RE::FormID shockSpell{}, shockOnFull{}, electroStim{};
    std::vector<RE::FormID> shockEffectIDs;
    int pendingShock{};
    float shockCooldown{};
    RE::FormID sceneFaction{}, edgeOnly{}, edgeRandom{};
    struct SceneNotice
    {
        int thread;
        bool separate;
        Clock::time_point received;
    };
    std::vector<SceneNotice> unmatched;
    Clock::time_point lastExternalOrgasm{}, expectedEcho{};
    bool awaitingContext{};
    std::map<std::string, float> channels;
};
inline Meter meter;
struct Action
{
    int id{};
    Effort mode{};
    int result{effortResult::running};
    float elapsed{}, rollElapsed{}, chance{}, duration{}, cost{};
    double staminaRemainder{};
    RE::FormID pick{};
    bool opened{};
    float menuAbsent{};
    bool exitRequested{};
    Clock::time_point exitAt{};
    float pickStart{}, pickLast{}, pickSpent{}, pickBreakCost{};
    bool menuClosed{};
    std::uint32_t brokenPicks{}, retries{};
};
inline Action action;
enum class EffectKind : int { unknown, pulse, stimulus, shock, probe };
struct Partner
{
    RE::FormID actor{}, owner{};
    int token{}, session{};
    bool restoring{}, paused{};
    bool resumed{}; // Ignore the pair boundary without discarding a player step.
    int effects[2]{};
    EffectKind lastEffect[2]{};
    void accepted(const Meter &state, EffectKind kind)
    {
        const auto actor = &state == &meter;
        ++effects[actor];
        lastEffect[actor] = kind;
    }
    // Only committed pulses enter Meter and the v3 co-save. Reservations are
    // local to one runtime binding, indexed like effects (follower, player).
    struct PulseReservation {
        int request{}, strength{};
        float seconds{}, minimum{};
        bool deny{};
    } reserved[2]{};
    struct Presentation {
        int request{}, rank{};
        RE::FormID library{}, faction{};
        float signal{};
        String name;
        RE::BSSoundHandle sound;
    } presentation[2];
    float elapsed{};
    bool interrupted{};
    int lastDeniedEdge{}; // last edge count from a temporary denial, not saved
    int denialPulse{}; // runtime request only, never restored
    int decayHold{}, wheelHold{}, holdAfterPulse{};
    // Transient. A load interrupts the framework thread, never the saved pair.
    int sceneGeneration{}, sceneThread{-1}, sceneCount[2]{};
    Meter stats;
    Action effort;
};
inline Partner partner;
inline int closedPartnerThread = -1;
int nextRequest();
// Explicit fixed-width wire fields. No VM handles, absolute clocks, containers or pointers.
struct SavedMeter
{
    std::array<float, 6> zones{};
    std::array<float, 16> values{};
    std::array<int, 12> counts{};
    double remainder{};
};
struct SavedPair
{
    SavedMeter pc{}, npc{};
    double remainder{};
    std::array<float, 6> work{};
    std::array<int, 10> flags{};
    RE::FormID actor{}, owner{};
};

void retirePresentation(Meter &);
void stopPulse(Meter &, int);
enum class PairClock { running, suspended, interrupted };
PairClock pairClock(RE::Actor *player, RE::Actor *who);
void tickPair(RE::Actor *who, PairClock clock, float dt, bool menu = false);
void partnerEvent(const char *kind, int request);
struct HudState
{
    std::string root;
    float observedLevel{};
    Clock::time_point visibleUntil{};
    float lastPercent{-1.f};
    float lastAlpha{-1.f};
    bool layoutDirty{true};
    bool flashPending{false};
};
inline HudState hudState;
inline bool active{}, cancel{};
inline std::array<bool, 282> keys{};
inline Clock::time_point previous{};
inline std::mt19937 rng{std::random_device{}()};
float setting(const char *key);
void readConfig();
void SetSetting(Tag *, String key, float value);
float GetSetting(Tag *, String key);
void ResetDefaults(Tag *);
// Visit only worn armor. The callback must not retain game-owned entries.
template <class F>
void visitWornArmor(RE::Actor *actor, F callback, bool noInit = false)
{
    auto changes = actor->GetInventoryChanges(noInit);
    if (!changes) return;
    struct Visitor final : RE::InventoryChanges::IItemChangeVisitor {
        Visitor(RE::TESContainer *base, F &fn) : container(base), apply(fn) {}
        RE::BSContainer::ForEachResult Visit(RE::InventoryEntryData *entry) override
        {
            using Result = RE::BSContainer::ForEachResult;
            auto object = entry ? entry->object : nullptr;
            if (!object || !object->IsArmor() || !entry->IsWorn()) return Result::kContinue;
            // A negative delta alone does not mean the NPC has no copies.
            if (entry->countDelta <= 0 && (!container || entry->IsLeveled() ||
                    container->GetObjectCount(object) + entry->countDelta <= 0))
                return Result::kContinue;
            if (auto armor = object->As<RE::TESObjectARMO>())
                apply(armor);
            return Result::kContinue;
        }
        RE::TESContainer *container;
        F &apply;
    } visitor(actor->GetContainer(),callback);
    changes->VisitWornItems(visitor);
}
void refreshEquipmentStats(RE::Actor *player, Meter &state = meter);
float gearSensitivity(int zone, Meter &state = meter);
float zoneSensitivity(int zone, Meter &state = meter);
float sensitivity(Meter &state = meter);
float efficiency(Meter &state = meter);
// Called with lock held by the tick or by a single public API boundary.
float vibratorMultiplier(Meter &state = meter);
float vibrationInput(int strength, Meter &state = meter);
float vibrationRate(float input, Meter &state = meter);
float resistRate(Meter &state = meter);
float multiplier(Meter &state = meter);
void resetTransient();
void send(const char *name, const char *arg = "", float number = 0);
void closeMenu(String name);
float spend(RE::Actor *p, float n);
float spendEffort(RE::Actor *p, double amount, double &remainder);
float effortCost(RE::Actor *, Meter &, CostIndex, bool cutting = false);
bool hasKeyword(RE::Actor *, RE::FormID);
void applyPendingShock(RE::Actor *, Meter &);
float staminaCapacity(RE::Actor *p);
float fraction(RE::Actor *p);
void stepAction(RE::Actor *p, float dt, Meter &state = meter, Action &job = action);
void stepPick(RE::Actor *p, RE::UI *ui, float dt);
void pickMenuChanged(bool opening);
void forgetPickMenu();
void stepMeter(RE::Actor *p, float dt, Meter &state, Action &job, bool menu = false, bool holdPulse = false);
void resist(bool on, bool transition = false, Meter &state = meter);
void save(SKSE::SerializationInterface *s);
void load(SKSE::SerializationInterface *s);
bool bind(RE::BSScript::IVirtualMachine *vm);
void message(SKSE::MessagingInterface::Message *m);
void setHudWidgetRoot(const std::string &root);
void markHudLayoutDirty();
void flashHud();
void resetHudTransient();
void updateHud(RE::UI *ui);

// Active wearable actions share one real-time clock and one HUD.
namespace escape
{
void reset();
void clearSelection();
void resetInput();
void sampleKeys(RE::BSWin32KeyboardDevice *keyboard, bool blocked, unsigned resistKey, bool resistDown);
bool matchesVisit(int selection);
bool permitsResist();
void input(unsigned code, bool down, bool blocked);
void step(RE::Actor *player, RE::UI *ui, bool blocked, Clock::time_point now);
void interrupt();
void bindPrivate(RE::BSScript::IVirtualMachine *vm);

struct Layout { float x{}, y{}, scale{}, opacity{}; };

struct Frame
{
    int id{}, style{};
    float progress{}, direction{}, lo{}, hi{};
    Method method{};
    float lo2{}, hi2{}, repair{};
    bool expired{};
    Layout layout{};
};
Frame snapshot();
void presented(const Frame &frame, bool visible);
void setRoot(Tag *, String root);
void refreshHud(RE::UI *ui);
void resetHud();
}

} // namespace bss
