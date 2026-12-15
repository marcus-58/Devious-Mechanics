param([string]$BuildDirectory = 'native')
$ErrorActionPreference = 'Stop'
$root = (Resolve-Path (Join-Path $PSScriptRoot '..\..')).Path
$locator = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
$vs = & $locator -latest -products '*' -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
if (!$vs) { throw 'Missing Visual Studio x64 C++ toolset' }
Import-Module "$vs\Common7\Tools\Microsoft.VisualStudio.DevShell.dll"
Enter-VsDevShell -VsInstallPath $vs -SkipAutomaticLocation -DevCmdArguments '-arch=x64 -host_arch=x64'
$env:VSLANG = '1033'
$library = Join-Path $root 'external\CommonLibSSE-NG-alandtse'
$packages = Join-Path $root 'build\vcpkg_installed_alandtse'
$prefix = Join-Path $packages 'x64-windows-static-md'
if (!(Test-Path "$prefix\share\spdlog\spdlogConfig.cmake")) {
    & "$vs\VC\vcpkg\vcpkg.exe" install "--x-manifest-root=$library" "--x-install-root=$packages" --triplet=x64-windows-static-md --x-no-default-features
    if ($LASTEXITCODE) { exit $LASTEXITCODE }
}
if ($BuildDirectory -notmatch '^[a-zA-Z0-9_-]+$') { throw 'Use one build directory name' }
$objects = Join-Path $root "build\$BuildDirectory"

$configure = @(
    '-S', $root, '-B', $objects, '-G', 'Ninja',
    '-DCMAKE_BUILD_TYPE=Release', '-DCOMMONLIB_PREBUILT=OFF',
    "-DCOMMONLIB=$library", "-DCMAKE_PREFIX_PATH=$prefix",
    '-DENABLE_SKYRIM_SE=ON', '-DENABLE_SKYRIM_AE=ON', '-DENABLE_SKYRIM_VR=OFF'
)
$minhook = Join-Path $root 'build\vcpkg_cache_alandtse\minhook-v1.3.4'
if (Test-Path -LiteralPath "$minhook\src\hde\hde64.c") {
    $configure += "-DFETCHCONTENT_SOURCE_DIR_HDE64=$minhook"
}
cmake @configure
if ($LASTEXITCODE) { exit $LASTEXITCODE }
cmake --build $objects --target DeviousMechanics --parallel 6
if ($LASTEXITCODE) { exit $LASTEXITCODE }
Write-Output "Native build: $objects\DeviousMechanics.dll"
python -B "$PSScriptRoot\test_states.py"
exit $LASTEXITCODE
