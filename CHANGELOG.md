# Devious Mechanics 1.3.0

- Active Mode is the default for supported wearables. Choose an action in the DD menu and use the configured escape key to attempt it. A failed attempt can be retried without reopening the menu. Auto Mode remains available.
- Struggle, Cut Open, Pick Lock, Repair Lock and Unlock / Untie share the Classic Meter and Twin Ravens HUD styles. The escape HUD has its own position, size and opacity settings. The original meter stays separate.
- The Escape System page provides independent Active and Auto stamina costs. Missing Auto costs inherit the previous shared value. The 50% stamina recovery gate has been removed.
- Searching for a lock pauses stamina recovery without charging stamina. The native lockpicking menu charges for elapsed time and broken picks. Each mode defaults to 5 stamina per break and accepts 0 to disable that cost.
- Supported bondage mittens now use the normal key flow. Keyless Untie shares unlock timing and skips key use and lock jams. Repair keeps progress on locks already opened.
- One download supports SE 1.5.97, Steam AE 1.6.1170 and Steam AE 1.7.104 (Experimental). Both Simplified Chinese language filenames use the same translation.

> Historical release notes for 1.1.1. See the repository README for the current source baseline and build instructions.

# Devious Mechanics 1.1.1

- Mods can read the player's cached arousal and request vibration gain and resistance reduction in meter percentage points per second. See [API.md](API.md) for examples.
- Arousal stays current when the meter is disabled. A valid zero is preserved. The two rate queries return zero while the module is off.
- Forecasts and the live meter use the same calculations. Queries do not spend stamina, change fatigue or start a vibration. External stimulation remains a final amount.
- Playtime 1.1.1 uses these queries for Edge Surfing and other interactions. Earlier callers keep their existing functions and event payloads.
- The save format, DD quest binding and menu handling are unchanged. Update the DLL and scripts together.

# Devious Mechanics 1.1.0

## Installation change

Replace the complete 1.0 installation. This version removes all three DD script overrides. Keep your profile and a matching save backup. Check both entries on the MCM Status page before continuing an existing game.

## Changes since 1.0

- Standard player menu actions now use one guarded SKSE return point. Standard third-party items can participate without a device list, per-item overrides or a generated patch.
- DD's player quest now uses a Mechanics library subclass. It retains the inherited properties and aliases. The mod no longer ships DD scripts. Only one mod can provide the winning player library binding.
- Wearable key attempts use the adjusted **KeyBreakChance** once. A failed roll jams the lock instead of breaking the key. **LockJamChance** is no longer rolled directly on each attempt. This preserves the intended failure check while changing its consequence. A jam can still be more frequent than in unmodified DD. A successful ordinary key action still consumes one key per lock.
- Repeated free attempts no longer reroll reach. Access difficulty scales search time and a value of 100 or more blocks access. Key use has no extra search. Zero-chance standard wearable locks give one refusal without starting DD's random attempt.
- The time budget, minimum stamina check and drain use the same **fLockpickStaminaDivisor**. At default cost and full efficiency, 100 stamina buys 60 seconds with a divisor of 6 or 120 seconds with 12. The search itself is free. Expiration still counts as exhaustion.
- The lockpicking reference is created in a private cell. Broken picks retain the time budget of the current lock. Cancelling releases control. Key and pick progress can be combined.
- The controller checks for OSL before using its optional bridge and supports alternative readings via DD. The meter preserves a valid zero and uses 50 for an invalid sample. Device and scene notifications are paired to avoid duplicate settlement.
- English and Simplified Chinese status entries show menu support and player-library binding. Logs identify incompatible scripts, message changes, unsupported runtimes and detected hook conflicts.
- One DLL targets SE 1.5.97 and Steam AE 1.6.1170. SE was tested in game. AE received offline checks only. DDNG 0.4.4 is the compatibility target. Future DDNG releases may require changes.
