# Building Devious Mechanics 1.3.0

## Native build

Use an x64 Visual Studio developer shell with CMake, Ninja and Python 3.10 or later. The baseline used MSVC 14.52, Windows SDK 10.0.26100, CMake 4.3.1 and Ninja 1.13.2. Run commands from this repository. Keep local paths and output under the ignored local/ and out/ directories. Nothing installs to the game.

Use [CommonLibSSE-NG 20.0.0](https://github.com/alandtse/CommonLibSSE-NG/tree/98f770bff0b3ea4e3be5be4a12b2cf385c270554) source, [MinHook 1.3.4](https://github.com/TsudaKageyu/minhook/tree/v1.3.4) source and a matching vcpkg x64-windows-static-md installed prefix. The tested prefix includes commonlib-shared 2026-11-16, directxmath 2026-06-12, directxtk 2026-05-07, rapidcsv 8.99, spdlog 1.17.0 and xbyak 7.28. The tracked native/json.hpp is nlohmann/json 3.11.3. CMake uses local dependencies with downloads disabled. Both projects may use the same SDK paths.

~~~powershell
$env:PYTHONUTF8 = '1'
$env:PYTHONDONTWRITEBYTECODE = '1'
$sdk = 'D:/SDK'
$prefix = "$sdk/installed/x64-windows-static-md"
cmake -S . -B out/native -G Ninja -DCMAKE_BUILD_TYPE=Release "-DCOMMONLIB=$sdk/CommonLibSSE-NG" "-DCMAKE_PREFIX_PATH=$prefix" "-DFETCHCONTENT_SOURCE_DIR_HDE64=$sdk/minhook-1.3.4"
cmake --build out/native -j 4
~~~

One DLL selects the DD menu target at runtime for SE 1.5.97, Steam AE 1.6.1170 and Steam AE 1.7.104 (Experimental). All three use the same 14 compiled scripts. For an existing build tree, rerun both commands above. Configuration discards the previous runtime switch, including a cached OFF value.

Release builds use MSVC path mapping for CommonLibSSE-NG source locations in the plugin and the library. Use the tested MSVC toolset above. Check the compiler output for ignored options if using another toolset.

Use a fresh build directory if changing compiler or SDK. The output DLL is in out/native. ESP, SEQ and PEX files are generated in out/mod. Generated files, dependency caches and machine-specific settings stay out of Git.

## Escape HUD and input checks

The tracked `Interface/Exported/Widgets/DeviousMechanics/EscapeHUD.swf` includes Classic Meter and Twin Ravens. To edit the artwork or AS2 bridge, use `Source/Interface`. Only rebuilding this asset needs Java 8 and JPEXS FFDec 18.5.0. Omit `--check` to regenerate the SWF. Run the native input and timing checks from the developer shell with the output directory already created.

~~~powershell
python -B Source/Interface/build_hud.py D:/SDK/ffdec/ffdec.jar --check
cl /nologo /EHsc /std:c++20 /Foout/escape.obj /Feout/escape.exe tests/escape.cpp
./out/escape.exe
~~~

## Papyrus and plugin records

Make a local/papyrus.json from [papyrus.example.json](papyrus.example.json). Supply absolute paths to PapyrusCompiler, TESV_Papyrus_Flags.flg and the import folders containing the PSCs. Use the Creation Kit and matching Skyrim SE, SKSE and mod sources. Keep the listed precedence for DDNG before DD 5.2 Beta 10 RC 1, and SexLab Utility Plus before SexLab Framework SE 1.63. Support contains the SkyUI SDK scripts SKI_ConfigBase, SKI_QuestBase, SKI_WidgetBase and SKI_WidgetManager, plus FNIS, FNIS_aa, Precision_Utility and zadInterfaceVRIK. The RaceMenu source folder supplies nioverride. Other transitive imports are listed in the example. These are read-only compiler inputs.

Pass the original DDNG 0.4.4 Devious Devices - Integration.esm to the generator. The expected SHA-256 is `dd214faa93f08cd4c584aece52bac2aa1ffa33795bf2b08b54423b703a214661`. Rebuilding it from another master requires an explicit compatibility review.

~~~powershell
python -B papyrus.py local/papyrus.json "D:/SDK/DDNG/Devious Devices - Integration.esm"
python -B tests/mechanics_api.py
python -B package.py
~~~

Use the same developer shell as above. The API check runs without Playtime and verifies the declared, registered and compiled signatures. Run tests without Python optimization. For the consumer checks run tests/api.py in the matching Playtime repository. Playtime imports the compiler and runtime helpers from Source/Build and the reader from tests.

## Staging a full player package

Run the following after building the DLL and scripts. Use a new directory name for each staging run.

~~~powershell
python -B package.py MechanicsFull
~~~

The packager checks the DD menu target table in `out/native/DeviousMechanics.dll` before staging. A stale two-version DLL fails this check. The complete package includes English and two identical Simplified Chinese files. Edit only `Interface/Translations/DeviousMechanics_chinesesimp.txt` for Simplified Chinese. Staging also writes the same bytes as `DeviousMechanics_chinese.txt`.

The staging directory under `out/` contains the files to put at the archive root, including the license and third-party notices. A SHA-256 manifest is written alongside it. Omit the directory name to check inputs without staging. For the paired Playtime checks, leave the compiled scripts in `out/mod/Scripts`. Point `MECHANICS_ROOT` at this checkout when following the Playtime build guide.

Full staging removes local paths, account names and workstation names from PEX headers. The development-only `--overlay` option omits required base files and retains compiler headers. Use the full layout for distribution. Keep SDKs, game masters, external script imports, personal settings and voice production files outside the package.
