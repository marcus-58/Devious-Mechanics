# Devious Mechanics 1.3.0

Source for the Skyrim Special Edition SKSE plugin, Papyrus library and device adapters. Mechanics builds independently. The matching [Devious Playtime 2.0.2](https://github.com/marcus-58/Devious-Playtime) source uses the compiler helpers and declarations from this repository.

See the [build guide](BUILD.md), [API reference](API.md) and [signature list](Source/Release/BSSNative.api). This version exposes pair API 6 and 67 BSSNative declarations.

## Source layout

- native owns the meter, stamina, struggle and lockpicking, equipment queries, serialization, paired actions and SKSE registration. Preserve the established save and public interface contracts.
- Source/Scripts and Source/Adapters contain all 14 maintained Papyrus scripts. Source/Build/build_plugin.py reproduces the ESP and SEQ using the reviewed Integration master. It verifies both the external input and the reconstructed records. No external master or DD implementation belongs in Git.
- Interface/Translations supplies English and Simplified Chinese for the single player package covering SE 1.5.97, Steam AE 1.6.1170 and Steam AE 1.7.104 (Experimental). The build uses the same Simplified Chinese table for both language filenames. SKSE/Plugins/DeviousMechanics.ini is the distributed INI. User settings in DeviousMechanics.json are runtime data. Defaults come from native/settings.inc. Do not ship a personal settings snapshot.

## License and history

See the [license](LICENSE), [third-party notices](THIRD-PARTY.txt) and [release notes](CHANGELOG.md).
