# Building Devious Mechanics 1.1.0

Players only need the release archive. These instructions are for a Windows x64 source build. Work in a short writable directory and use PowerShell 7, Python 3.10+ x64, Git, and Visual Studio with the x64 C++ tools, CMake, Ninja and vcpkg. Use a Developer PowerShell for the C++ tests.

## Native plugin

Check out [CommonLibSSE-NG](https://github.com/alandtse/CommonLibSSE-NG/tree/98f770bff0b3ea4e3be5be4a12b2cf385c270554) at the pinned revision. Keep the vcpkg manifest and registry configuration from that revision.

```powershell
git clone https://github.com/alandtse/CommonLibSSE-NG.git external/CommonLibSSE-NG-alandtse
git -C external/CommonLibSSE-NG-alandtse checkout --detach 98f770bff0b3ea4e3be5be4a12b2cf385c270554
pwsh -NoProfile -File Source/Build/Build-Native.ps1
python -B Source/Build/test_menu_native.py
```

The build uses a single Release DLL for desktop SE and AE. It runs the state and serialization tests. The first build may download dependencies through vcpkg and CMake. Output goes to `build/native/DeviousMechanics.dll`. The menu test simulates call frames without starting Skyrim.

## Papyrus

Use the Creation Kit Papyrus compiler and your own source imports. Supply the paths below as PowerShell variables.

- `$game` is the Skyrim installation containing `Papyrus Compiler/PapyrusCompiler.exe`.
- `$dd` is the DDNG 0.4.4 directory containing the reviewed Integration master, `Source/Scripts` and `Scripts`. Use the original English master. Its expected SHA-256 is `dd214faa93f08cd4c584aece52bac2aa1ffa33795bf2b08b54423b703a214661`.
- `$flags` points to `TESV_Papyrus_Flags.flg`. `$list` points to a private UTF-8 text file with **one absolute source directory per line**, in priority order. Empty lines and lines beginning with # are ignored. Keep this file outside the repository.
- Include vanilla and SKSE sources, SkyUI, SexLab, PapyrusUtil, the OSL interface, and sources needed by the installed DD and SexLab scripts. These can include FNIS, RaceMenu, Mfg Fix, JContainers, ConsoleUtil, Papyrus Extender, XPMSSE, OStim, Precision and SLIF. Put legacy DD 5.2 imports last. Compilation can require interfaces that players do not need.
- DDNG's optional VR adapter references VRIK types even on desktop. Supply the corresponding source imports or pass `-CompileInterfaces $interfaces` for a local non-VR declaration-only import directory. This directory precedes DDNG and can contain no other DD scripts. Nothing from any import directory is copied to the output.

```powershell
pwsh -NoProfile -File Source/Build/Build-Papyrus.ps1 -GameDir $game -DDNG $dd -ImportsFile $list -Flags $flags
```

Append the optional argument above when using local non-VR declarations. Set `$isolated` to the final output path printed by the successful build. All 13 scripts must compile.

## Assembly and verification

```powershell
$ddi = Join-Path $dd 'Devious Devices - Integration.esm'
python -B Source/Build/build_plugin.py $isolated $ddi build/native/DeviousMechanics.dll
```

The assembler checks the master and quest, changes only the library binding, and verifies the result by reversing the change. It generates the ESP and SEQ, checks the full file manifest, replays the compiled menu and meter branches and prints a fresh candidate path. To recheck it, set `$candidate` to that path and run `python -B Source/Build/verify_package.py $candidate`. Use the original candidate with default settings. The verifier queries the local plugin DLL, so only run it on your own trusted build.

The repository contains no game files, dependency scripts, saved games, generated plugins or compiled DLLs. No game launch, mod manager action, upload or Git push is part of the build. Live tests remain necessary for VM dispatch, saved references and animation timing.
