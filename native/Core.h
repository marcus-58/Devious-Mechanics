#pragma once

#include "IniConfig.h"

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
    int id{}, mode{}, result{-2};
    float elapsed{}, rollElapsed{}, chance{}, duration{}, cost{};
    double staminaRemainder{};
    RE::FormID pick{};
    bool opened{};
    float menuAbsent{};
    bool exitRequested{};
    Clock::time_point exitAt{};
    float pickStart{}, pickLast{}, pickSpent{};
    bool menuClosed{};
    std::uint32_t brokenPicks{}, retries{};
};
inline Action action;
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
inline bool gate{}, active{}, cancel{};
inline std::array<bool, 282> keys{};
inline Clock::time_point previous{};
inline std::mt19937 rng{std::random_device{}()};
float setting(const char *key);
void readConfig();
void SetSetting(Tag *, String key, float value);
float GetSetting(Tag *, String key);
void ResetDefaults(Tag *);
void refreshEquipmentStats(RE::PlayerCharacter *player);
float gearSensitivity(int zone);
float zoneSensitivity(int zone);
float sensitivity();
float efficiency();
// Called with lock held by the tick or by a single public API boundary.
float vibratorMultiplier();
float vibrationInput(int strength);
float vibrationRate(float input);
float resistRate();
float multiplier();
void resetTransient();
void send(const char *name, const char *arg = "", float number = 0);
void closeMenu(String name);
float spend(RE::Actor *p, float n);
float spendEffort(RE::Actor *p, float amount, double &remainder);
float fraction(RE::Actor *p);
void stepAction(RE::Actor *p, float dt);
void stepPick(RE::Actor *p, RE::UI *ui, float dt);
void stepMeter(RE::PlayerCharacter *p, float dt, bool blocked);
void resist(bool on, bool transition = false);
void save(SKSE::SerializationInterface *s);
void load(SKSE::SerializationInterface *s);
bool bind(RE::BSScript::IVirtualMachine *vm);
void message(SKSE::MessagingInterface::Message *m);
void setHudWidgetRoot(const std::string &root);
void markHudLayoutDirty();
void flashHud();
void resetHudTransient();
void updateHud(RE::UI *ui);
} // namespace bss
