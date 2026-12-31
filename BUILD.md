# Building Devious Mechanics 1.2.0.3

## Native build

Use an x64 Visual Studio developer shell with CMake, Ninja and Python 3.10 or later. The baseline used MSVC 14.52, Windows SDK 10.0.26100, CMake 4.3.1 and Ninja 1.13.2. Run commands from this repository. Keep local paths and output under the ignored local/ and out/ directories. Nothing installs to the game.

Use [CommonLibSSE-NG 20.0.0](https://github.com/alandtse/CommonLibSSE-NG/tree/98f770bff0b3ea4e3be5be4a12b2cf385c270554) source, [MinHook 1.3.4](https://github.com/TsudaKageyu/minhook/tree/v1.3.4) source and a matching vcpkg x64-windows-static-md installed prefix. The tested prefix includes commonlib-shared 2026-11-16, directxmath 2026-06-12, directxtk 2026-05-07, rapidcsv 8.99, spdlog 1.17.0 and xbyak 7.28. The tracked native/json.hpp is nlohmann/json 3.11.3. CMake uses local dependencies with downloads disabled. Both projects may use the same SDK paths.

~~~powershell
$env:PYTHONUTF8 = '1'
$env:PYTHONDONTWRITEBYTECODE = '1'
$sdk = 'D:/SDK'
$prefix = "$sdk/installed/x64-windows-static-md"
cmake -S . -B out/native -G Ninja -DCMAKE_BUILD_TYPE=Release -DDM_EXPERIMENTAL_1_7_104=OFF "-DCOMMONLIB=$sdk/CommonLibSSE-NG" "-DCMAKE_PREFIX_PATH=$prefix" "-DFETCHCONTENT_SOURCE_DIR_HDE64=$sdk/minhook-1.3.4"
cmake --build out/native -j 4
~~~

The default DD menu targets are SE 1.5.97 and Steam AE 1.6.1170. Set `-DDM_EXPERIMENTAL_1_7_104=ON` to add Steam AE 1.7.104 for the experimental build. CMake caches this flag. Both builds use the same complete set of 13 compiled scripts, including the updated call in `BSSCoreController.pex`.

Release builds use MSVC path mapping for CommonLibSSE-NG source locations in the plugin and the library. Use the tested MSVC toolset above. Check the compiler output for ignored options if using another toolset.

Use a fresh build directory if changing compiler or SDK. The output DLL is in out/native. ESP, SEQ and PEX files are generated in out/mod. Generated files, dependency caches and machine-specific settings stay out of Git.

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

For Steam AE 1.7.104, configure with `-DDM_EXPERIMENTAL_1_7_104=ON`, rebuild the DLL and run `python -B package.py MechanicsExperimental`. Keep the build in `out/native` through staging. The packager reads that build's CMake option and installs the experimental table under both `_chinesesimp.txt` and `_chinese.txt`. The English table and all 13 scripts are shared. Use `-DDM_EXPERIMENTAL_1_7_104=OFF` and rebuild to return to Standard.

The staging directory under `out/` contains the files to put at the archive root, including the license and third-party notices. A SHA-256 manifest is written alongside it. Omit the directory name to check inputs without staging. For the paired Playtime checks, leave the compiled scripts in `out/mod/Scripts`. Point `MECHANICS_ROOT` at this checkout when following the Playtime build guide.

Full staging removes local paths, account names and workstation names from PEX headers. The development-only `--overlay` option omits required base files and retains compiler headers. Use the full layout for distribution. Keep SDKs, game masters, external script imports, personal settings and voice production files outside the package.
