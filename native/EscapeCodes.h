#pragma once

// Wire values are fixed by the existing menus, Papyrus callers, HUD and saves.
// Do not cast a DD menu claim to a method or a partner command to an effort.
namespace bss::menu
{
enum Operation : int {
    None = 0, Pick = 1, Struggle = 2, Cut = 3, Repair = 4,
    Unlock = 5, PlugKey = 6, FurniturePick = 7, FurnitureKey = 8,
    Untie = 9  // Private menu provenance only. Uses Method::key for the whole timed action.
};

// DD returns the original message button index, including hidden entries.
namespace button
{
constexpr int struggle = 0, pick = 1, cut = 2;
constexpr int confirmRepair = 0, deviceKey = 1;
constexpr int furnitureKey = 0, furniturePick = 1;
}
constexpr Operation escapeChoice(int index)
{
    switch (index) {
    case button::struggle: return Struggle;
    case button::pick: return Pick;
    case button::cut: return Cut;
    default: return None;
    }
}
}

namespace bss::escape
{
// Shared with the script-local ACTION_* constants and the HUD.
enum class Method : int { none = 0, struggle = 1, cut = 2, pick = 3, repair = 4, key = 5 };

constexpr Method methodFromCode(int code)
{
    switch (auto method = static_cast<Method>(code); method) {
    case Method::struggle:
    case Method::cut:
    case Method::pick:
    case Method::repair:
    case Method::key: return method;
    default: return Method::none;
    }
}
}

namespace bss
{
// Distinct wire protocols. The same number does not mean the same event.
// A successful stage may still need a native lock or another real removal.
namespace effortResult
{
constexpr int running = -2, interrupted = -1, unsuccessful = 0, succeeded = 1;
constexpr bool saved(int value) { return value >= running && value <= succeeded; }
}
namespace pulseStatus
{
constexpr int unavailable = -2, interrupted = -1, playing = 1, completed = 2, restoring = 3, reserved = 4;
// Saves also accept the old empty value, never a transient restoration or reservation.
constexpr bool saved(int value) { return value >= unavailable && value <= completed; }
}
enum class ResumeMode : int { prepare = 0, commit = 1, suspend = 2, inspect = 3, cleanup = 4 };

// Action.mode records the kind of work, independently of the signed request ID.
// Timed work is a key for the player and a simulated lock for a paired actor.
enum class Effort : int { reserved = 0, probability = 1, timed = 2, search = 3, nativeLock = 4, active = 5 };
enum class PartnerCommand : int { stop = 0, probability = 1, pick = 2, resist = 3 };
enum class CostIndex : int { resist = 0, probability = 1, pick = 2 };

constexpr bool automatic(Effort mode)
{
    return mode == Effort::probability || mode == Effort::timed || mode == Effort::search;
}

constexpr Effort partnerMode(PartnerCommand command)
{
    if (command == PartnerCommand::probability) return Effort::probability;
    if (command == PartnerCommand::pick) return Effort::timed;
    return Effort::reserved;
}

constexpr bool matchesEffort(Effort mode, int command)
{
    return mode != Effort::reserved && mode == partnerMode(static_cast<PartnerCommand>(command));
}

constexpr bool savedPartnerMode(int value)
{
    auto mode = static_cast<Effort>(value);
    return mode == Effort::reserved || mode == Effort::probability || mode == Effort::timed;
}
}
