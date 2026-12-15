# Devious Mechanics 1.1.1

Skyrim Special Edition · A player escape and vibration overhaul for Devious Devices

Open the usual DD menu to struggle, cut, pick a lock, use a key or repair a jam. Effort costs stamina in real time. A SkyUI meter tracks stimulation and sensitivity across six body zones. Hold **G** to resist. **Backspace** cancels an effort or lock search. Use the game's normal exit control inside the lockpicking menu. Both mod hotkeys can be changed in the MCM.

## Requirements

- **Skyrim SE 1.5.97** was tested in game with SKSE64 2.0.20. **Steam AE 1.6.1170** is enabled in the same DLL. Its address database and build were checked offline. In-game behavior remains unverified on AE. VR, GOG and 1.7.104 are outside this release.
- Install the **SKSE64** and **Address Library for SKSE Plugins** builds for your runtime, plus **SkyUI**.
- Install **Devious Devices 5.2** with **Devious Devices NG 0.4.4** and their prerequisites. Keep the DD Assets, Integration and Contraptions masters active. The mod also needs SexLab, a compatible `SexLabAroused.esm` provider and working PapyrusUtil functions including StorageUtil and ActorUtil.
- Use one compatible arousal provider. **OSL Aroused** was tested in game. Mechanics only calls its API when the plugin and DLL are detected. SLO Aroused NG uses DD's arousal API. Redux-style setups use the last published arousal faction value. Those alternatives were checked offline only. A missing or invalid sample falls back to 50, while a valid zero stays zero. This fallback cannot replace a missing master.
- [Devious Playtime](https://github.com/marcus-58/Devious-Playtime) is optional. SkyUI provides the meter. No device patcher, Synthesis, xEdit or separate widget framework is needed to play.

## Installation and upgrades

**Updating from 1.1.0** — End active interactions, make a separate save and quit the game. Replace the DLL and scripts together. The save format is unchanged. Review your settings before restoring custom values. If you use Playtime 1.1.1, install Mechanics 1.1.1 first. Playtime 1.1.0 can still use the earlier API.

1. Back up your saves, matching SKSE co-saves and mod profile. When upgrading from 1.0, replace the old Mechanics installation as a whole. A file merge can leave its three DD script overrides active. Keep DD and DDNG installed. Check that Mechanics supplies no `zadLibs`, `zadEquipScript` or `zadcFurnitureScript` source or bytecode.
2. Install **Devious Mechanics v1.1.1.7z** with your mod manager. Enable `DeviousMechanics.esp` after its masters. If you use Playtime, load its plugin after Mechanics. Launch with SKSE.
3. Once DD has initialized, open **Devious Mechanics → Status**. Look for **Ready** beside *DD menu support* and *Player library*. The first checks the menu routes. The second checks the actual reference used by DD's player alias. Check `DeviousMechanics.log` in the SKSE log directory if either check fails.
4. Set controls, stamina rates and the HUD in the MCM. The supplied JSON contains defaults. Back up your own JSON and INI before updating. For advanced settings, edit `SKSE/Plugins/DeviousMechanics.ini` and use the MCM reload option between actions.

An existing save can retain an older DD library instance. With **Mismatch**, a vibration may play without moving the meter. The plugin does not rebind saved instances. Check for quest conflicts and test on a separate save. To roll back, restore the previous profile and matching saves together. Avoid saving over a playthrough after removing the mod.

## How it plays

- On standard wearable menus, **Struggle** and **Cut** share the effort system. The base escape chance takes priority. A zero base uses the cut chance. Cancelling preserves remaining stamina. Exhaustion triggers the recovery threshold.
- **Pick Lock** starts a timed search before the normal lockpicking interface. Access difficulty increases search time. At 100 or more the lock is out of reach. A standard wearable with zero pick chance reports that it cannot be picked. No tool or stamina is spent for that refusal.
- **Unlock** consumes one ordinary key per lock opened, including on furniture. This is a Mechanics rule even if DD normally preserves keys. Picking and keys share progress on multi-lock devices. Wearable key failure uses one difficulty-adjusted key break roll. Failure jams the lock and keeps the key. DD's Disable Lock Jam setting skips that roll. Repair clears a jam.
- **Furniture** retains DD's own Struggle and Break Device behavior. NPCs, protected devices, unique keys and custom tool lists keep their native paths.
- **Vibrations** feed a movable HUD meter. Inflation, shock effects, equipment and arousal affect the result. Holding Resist spends stamina with diminishing effectiveness. A running vibration keeps its current handler until it stops or is replaced. New requests use the current MCM setting.

## Compatibility and troubleshooting

This release targets **DDNG 0.4.4**. Future updates may change scripts or menu behavior. Check the release discussion before updating. Exact script fingerprints are checked. Recompiled scripts may fail even if they have the same name.

The ESP changes one upstream record, Integration's `zadQuest` (00F624). It binds `BSSDeviceLibrary`, a subclass of `zadLibs`. **Unforgiving Devices** and other mods requiring their own binding on this quest conflict. Load order can select only one winning record. No wearable or furniture record is patched. Third-party devices using standard DD paths are eligible automatically. Custom menu implementations may remain with DD.

Menu integration checks script identity, message records, button text and order, and the active VM return point. Translating or overriding a DD message can disable one or more routes even when Mechanics itself is localized. The main escape message affects the whole route. A status of **Partial** means some choices stay native. The log distinguishes script, message, runtime and hook failures.

An extremely short Resist tap can sometimes leave a pose active. Release the key and jump if movement is stuck. If a script aborts during a full orgasm presentation, action blocking can persist until reload. There is no automatic timeout for that presentation.

## Source and integration

See [BUILD.md](BUILD.md) in the source distribution and [CHANGELOG.md](CHANGELOG.md) for changes. See [API.md](API.md) for examples of the three new read-only player queries. All 44 previous `BSSNative` signatures and the Playtime event contract are retained. The 47 functions include internal bridges. Use exact setting names and identical capitalization when setting and clearing stimulation channels. Mixed-case keys can miss a lookup. See `Source/Scripts/BSSNative.psc` for signatures.

## Credits

Thanks to IHateMyKite and the Unforgiving Devices contributors for design inspiration, to the Devious Devices and DDNG teams, and to the SkyUI, SKSE, Address Library and CommonLibSSE-NG contributors. Design and planning used Grok and Gemini. ChatGPT assisted with most of the implementation. The author performed the in-game tests.

Mechanics source is licensed under GNU GPL v3. See [LICENSE](LICENSE) and [THIRD-PARTY.txt](THIRD-PARTY.txt). The game and required mods are supplied separately.
