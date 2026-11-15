param([string]$Stage = 'D:\srcuf\_Package\ชีวิตของแรน\M1A-20261017-1810')
$ErrorActionPreference = 'Stop'
$ranLifeRoot = Split-Path -Parent $PSScriptRoot
$ranLifeBuildRoot = 'D:\srcuf64bit'
$ranLifeBaseline = 'D:\srcuf64bit\_Package\ServerCharWireFix-x64-20261016\Server'
if (-not ([IO.Path]::GetFullPath($Stage)).StartsWith("$ranLifeRoot\_Package\ชีวิตของแรน\", [StringComparison]::OrdinalIgnoreCase)) {
    throw 'Destination is not a versioned Ran Life package.'
}
function Get-RanLifeMachine([string]$Path) {
    $bytes = [IO.File]::ReadAllBytes($Path)
    if ($bytes.Length -lt 64 -or [BitConverter]::ToUInt16($bytes,0) -ne 0x5A4D) { throw "Invalid DOS header: $Path" }
    $offset = [BitConverter]::ToInt32($bytes,60)
    if ($offset -lt 0 -or $offset + 24 -gt $bytes.Length -or [BitConverter]::ToUInt32($bytes,$offset) -ne 0x4550) { throw "Invalid PE: $Path" }
    [BitConverter]::ToUInt16($bytes,$offset+4)
}
$sourcePaths = @('Lib_Client\G-Logic\GLChar.h','Lib_Client\G-Logic\GLCharMsg.cpp',
    'Lib_Client\G-Logic\GLGaeaServer.h','Lib_Client\G-Logic\GLGaeaServer.cpp','Lib_Network\s_CFieldServerMsg.cpp',
    'Lib_Client\G-Logic\RanLife\RanLife.h','Lib_Client\G-Logic\RanLife\RanLife.cpp',
    'Lib_Client\G-Logic\RanLife\RanLifePilot.h','Lib_Client\G-Logic\RanLife\RanLifeField.cpp')
$sourceCheck = & (Join-Path $PSScriptRoot 'TestRanLifeSource.ps1') -Stage $Stage
$sourceCheck | Set-Content -LiteralPath (Join-Path $Stage 'QA\source-checks.txt') -Encoding utf8
$buildLog = Get-Content -Raw -LiteralPath (Join-Path $Stage 'QA\server-build.log')
if ($buildLog -notmatch '\b0 Error\(s\)' -or $buildLog -match ': error (C\d+|LNK\d+|MSB\d+)') {
    throw 'Server build has not passed.'
}
$testResults = foreach ($architecture in @('x86','x64')) {
    foreach ($configuration in @('Release','Debug')) {
        $testFolder = Join-Path $ranLifeRoot "_Build\RanLife-Phase0-20261017\$architecture\$configuration"
        $core = Get-Content -LiteralPath (Join-Path $testFolder 'tests.log') | Select-Object -Last 1
        $pilot = Get-Content -LiteralPath (Join-Path $testFolder 'pilot-tests.log') | Select-Object -Last 1
        if ($core -notmatch '^Ran Life: PASS \(6954 checks,' -or $pilot -notmatch '^Ran Life Pilot: PASS \(810 checks,') {
            throw "Tests not passing: $architecture $configuration"
        }
        $testDestination = Join-Path $Stage "QA\$architecture\$configuration"
        New-Item -ItemType Directory -Path $testDestination -Force | Out-Null
        foreach ($log in @('tests.log','pilot-tests.log','build.log')) {
            Copy-Item -LiteralPath (Join-Path $testFolder $log) -Destination (Join-Path $testDestination $log)
        }
        [pscustomobject]@{ Architecture=$architecture; Configuration=$configuration; Core=$core; Pilot=$pilot }
    }
}
$exe = Join-Path $Stage 'Build\ServerField\ServerField.exe'
$pdb = Join-Path $Stage 'Build\ServerField\ServerField.pdb'
if ((Get-RanLifeMachine $exe) -ne 0x8664) { throw 'ServerField is not x64.' }
$latestSource = ($sourcePaths | ForEach-Object { Get-Item -LiteralPath (Join-Path $ranLifeBuildRoot $_) } |
    Sort-Object LastWriteTimeUtc -Descending | Select-Object -First 1).LastWriteTimeUtc
if ((Get-Item -LiteralPath $exe).LastWriteTimeUtc -lt $latestSource) { throw 'ServerField is older than the sources.' }
$guard = Get-Content -Raw -LiteralPath (Join-Path $Stage 'QA\original-output-hashes.json') | ConvertFrom-Json
foreach ($old in $guard) {
    if ((Get-FileHash -Algorithm SHA256 -LiteralPath $old.Path).Hash -ne $old.Hash) {
        throw "Original binary was changed: $($old.Path)"
    }
}
$dumpbin = 'C:\Program Files\Microsoft Visual Studio\18\Community\VC\Tools\MSVC\14.51.36231\bin\Hostx64\x64\dumpbin.exe'
$newImports = & $dumpbin /imports $exe
if ($LASTEXITCODE -ne 0) { throw 'Cannot inspect new imports.' }
$newImports | Set-Content -LiteralPath (Join-Path $Stage 'QA\ServerField-imports.txt') -Encoding utf8
$oldImports = & $dumpbin /imports (Join-Path $ranLifeBaseline 'ServerField.exe')
if ($LASTEXITCODE -ne 0) { throw 'Cannot inspect baseline imports.' }
function Import-Names($Lines) {
    @($Lines | ForEach-Object { if ($_ -match '^\s+([A-Za-z0-9_.-]+\.dll)\s*$') { $Matches[1].ToLowerInvariant() } } | Sort-Object -Unique)
}
if (@(Compare-Object (Import-Names $newImports) (Import-Names $oldImports)).Count -ne 0) { throw 'DLL import modules changed; review runtimes first.' }
$dbh = 'C:\Program Files (x86)\Windows Kits\10\Debuggers\x64\dbh.exe'
$wireChecks = @(@('SDROP_CHAR','6e8'), @('GLMSG::SNETDROP_PC','6f0'))
foreach ($wire in $wireChecks) {
    $result = & $dbh $pdb "type $($wire[0])"
    if ($LASTEXITCODE -ne 0 -or ($result -join "`n") -notmatch "(?i)size\s*:\s*(?:0x)?0*$($wire[1])\b") {
        # dbh versions differ in punctuation; retain diagnostic output for review.
        $result | Set-Content -LiteralPath (Join-Path $Stage ("QA\wire-" + ($wire[0] -replace ':','_') + '.txt')) -Encoding utf8
        throw "Wire type size needs review: $($wire[0])"
    }
    $result | Set-Content -LiteralPath (Join-Path $Stage ("QA\wire-" + ($wire[0] -replace ':','_') + '.txt')) -Encoding utf8
}
function Copy-NewRanLifeFile([string]$From, [string]$To) {
    if (Test-Path -LiteralPath $To) { throw "Refuse to overwrite existing delivery file: $To" }
    New-Item -ItemType Directory -Path (Split-Path -Parent $To) -Force | Out-Null
    Copy-Item -LiteralPath $From -Destination $To
}
Copy-NewRanLifeFile $exe (Join-Path $Stage 'Server\ServerField.exe')
Copy-NewRanLifeFile $pdb (Join-Path $Stage 'Symbols\ServerField.pdb')
foreach ($dll in @('BugTrap.dll','D3DX9_43.dll','mfc140.dll','msvcp140.dll','vcruntime140.dll','vcruntime140_1.dll')) {
    $source = if ($dll -eq 'BugTrap.dll') { Join-Path $Stage 'Build\BugTrap\BugTrap.dll' } else { Join-Path $ranLifeBaseline $dll }
    if ((Get-RanLifeMachine $source) -ne 0x8664) { throw "Non-x64 server DLL: $source" }
    Copy-NewRanLifeFile $source (Join-Path $Stage "Server\$dll")
}
foreach ($file in $sourcePaths) { Copy-NewRanLifeFile (Join-Path $ranLifeRoot $file) (Join-Path $Stage "Source\$file") }
foreach ($file in @('Tests\RanLifeTests.cpp','Tests\RanLifePilotTests.cpp','Tests\RanLifeSupport\stdafx.h',
    'Tools\TestRanLife.cmd','Tools\TestRanLifeSource.ps1','Tools\BuildRanLifeField.ps1','Tools\StageRanLifeField.ps1',
    'Tools\RanLifeIsolatedBuild.targets','Lib_Client\Lib_Client.vcproj')) {
    Copy-NewRanLifeFile (Join-Path $ranLifeRoot $file) (Join-Path $Stage "Source\$file")
}
Copy-NewRanLifeFile "$ranLifeBuildRoot\Lib_Client\Lib_Client.vcxproj" (Join-Path $Stage 'Source\BuildTree\Lib_Client.vcxproj')
$files = Get-ChildItem -LiteralPath (Join-Path $Stage 'Server') -File | Where-Object Extension -in '.exe','.dll' | ForEach-Object {
    [pscustomobject]@{ File="Server\$($_.Name)"; Length=$_.Length; Machine='x64'; SHA256=(Get-FileHash -LiteralPath $_.FullName).Hash }
}
$manifest = [ordered]@{
    Project='ชีวิตของแรน'; Milestone='M1A - Field movement pilot';
    Status='build-and-isolated-tests-passed-not-runtime-validated';
    CreatedUtc=[DateTime]::UtcNow.ToString('o'); ServerFiles=$files;
    ClientChanges=@(); AutoStart=$false; MaximumActivePilots=1;
    Tests=$testResults; SourceCheck=$sourceCheck; OriginalOutputsUnchanged=$true;
    BuiltTargets=@('ServerField x64 Release with dependencies');
    NotTested=@('in-game visibility/navmesh','live Field/Agent/DB','production gameplay regression','combat/loot/trade/quests/events');
    Deployed=$false
}
$manifest | ConvertTo-Json -Depth 8 | Set-Content -LiteralPath (Join-Path $Stage 'manifest.json') -Encoding utf8
Write-Output "Staged isolated ServerField; no client changes: $Stage"
