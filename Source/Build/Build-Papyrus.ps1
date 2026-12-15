# Developer tool. Supply the dependency source directories separately, one per line.
[CmdletBinding()]
param(
    [Parameter(Mandatory)][string]$GameDir,
    [Parameter(Mandatory)][string]$DDNG,
    [Parameter(Mandatory)][string]$ImportsFile,
    [Parameter(Mandatory)][string]$Flags,
    [string]$CompileInterfaces
)
$ErrorActionPreference = 'Stop'
$root = (Resolve-Path -LiteralPath "$PSScriptRoot\..\..").Path
$compiler = (Resolve-Path -LiteralPath "$GameDir\Papyrus Compiler\PapyrusCompiler.exe").Path
$Flags = (Resolve-Path -LiteralPath $Flags).Path
$ddSource = (Resolve-Path -LiteralPath "$DDNG\Source\Scripts").Path
$imports = @(Get-Content -LiteralPath $ImportsFile -Encoding UTF8 | ForEach-Object {
    $line = $_.Trim()
    if ($line -and !$line.StartsWith('#')) {
        $dir = Get-Item -LiteralPath $line
        if (!$dir.PSIsContainer) {throw "Expected source directory $line"}
        $dir.FullName
    }
})
$out = Join-Path $root ('build\isolated\' + [guid]::NewGuid().ToString('N'))
$src = Join-Path $out 'Source\Scripts'
$bin = Join-Path $out 'Scripts'
New-Item -ItemType Directory -Path $src,$bin -Force | Out-Null
foreach ($folder in 'Scripts','Adapters') {
    foreach ($file in Get-ChildItem -LiteralPath "$root\Source\$folder" -File -Filter '*.psc') {
        if (!$file.Name.StartsWith('BSS') -or (Test-Path -LiteralPath "$src\$($file.Name)")) {
            throw "Unexpected source $file"
        }
        Copy-Item -LiteralPath $file.FullName -Destination $src
    }
}
$search = @($src)
if ($CompileInterfaces) {
    # Only a local non-VR compile interface may precede DDNG.
    $interfaces = (Resolve-Path -LiteralPath $CompileInterfaces).Path
    $shadow = Get-ChildItem -LiteralPath $interfaces -File -Filter 'zad*.psc' |
        Where-Object Name -ne 'zadInterfaceVRIK.psc'
    if ($shadow) {throw "Unexpected DD import before DDNG $shadow"}
    $search += $interfaces
}
$search += @($ddSource) + $imports
& $compiler $src -all "-i=$($search -join ';')" "-f=$Flags" "-o=$bin" *> "$out\compile.log"
$rc = $LASTEXITCODE
Get-Content -LiteralPath "$out\compile.log" -Tail 8
if ($rc) {throw "Papyrus compilation failed. See $out\compile.log"}
python -B "$PSScriptRoot\script_policy.py" $out
if ($LASTEXITCODE) {throw 'Unexpected script set'}
foreach ($test in 'test_meter.py','test_menu_pick.py') {
    python -B "$PSScriptRoot\$test" $bin "$DDNG\Scripts"
    if ($LASTEXITCODE) {throw "$test failed"}
}
Write-Output $out
