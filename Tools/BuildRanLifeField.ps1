param(
    [string]$Stage = 'D:\srcuf\_Package\ชีวิตของแรน\M1A-20261017-1810'
)
$ErrorActionPreference = 'Stop'
$ranLifeSource = 'D:\srcuf64bit'
$ranLifeMSBuild = 'C:\Program Files\Microsoft Visual Studio\18\Community\MSBuild\Current\Bin\MSBuild.exe'
$ranLifeOverrides = Join-Path $PSScriptRoot 'RanLifeIsolatedBuild.targets'
$ranLifeStagePath = [IO.Path]::GetFullPath($Stage)
if (-not $ranLifeStagePath.StartsWith('D:\srcuf\_Package\ชีวิตของแรน\', [StringComparison]::OrdinalIgnoreCase)) {
    throw 'Use a versioned Ran Life package directory, never a live game/server path.'
}
if (-not (Test-Path -LiteralPath (Join-Path $Stage 'Before') -PathType Container)) {
    throw 'Expected source backups before building.'
}
$ranLifeGuardFiles = @('ServerField.exe','ServerAgent.exe','ServerLogin.exe','ServerSession.exe',
    'BugTrap.dll','D3DX9_43.dll','mfc140.dll','msvcp140.dll','vcruntime140.dll','vcruntime140_1.dll')
$ranLifeGuard = foreach ($ranLifeName in $ranLifeGuardFiles) {
    $ranLifeExisting = Join-Path "$ranLifeSource\_Bin\x64\Release" $ranLifeName
    if (Test-Path -LiteralPath $ranLifeExisting) {
        [pscustomobject]@{ Path=$ranLifeExisting; Hash=(Get-FileHash -Algorithm SHA256 -LiteralPath $ranLifeExisting).Hash }
    }
}
$ranLifeGuard | ConvertTo-Json -Depth 4 | Set-Content -LiteralPath (Join-Path $Stage 'QA\original-output-hashes.json') -Encoding utf8
$env:_CL_ = '/Gm-'
$ranLifeArgs = @(
    "$ranLifeSource\RanOnline-Server-x64.sln", '/t:ServerField', '/p:Configuration=Release',
    '/p:Platform=x64', "/p:RanLifeOutputRoot=$Stage", "/p:ForceImportAfterCppTargets=$ranLifeOverrides",
    '/p:PostBuildEventUseInBuild=false', '/m:2', '/v:quiet', '/nologo', '/clp:ErrorsOnly;Summary',
    "/flp:LogFile=$Stage\QA\server-build.log;Verbosity=normal"
)
& $ranLifeMSBuild @ranLifeArgs
$ranLifeBuildExit = $LASTEXITCODE
foreach ($ranLifeOld in $ranLifeGuard) {
    if ((Get-FileHash -Algorithm SHA256 -LiteralPath $ranLifeOld.Path).Hash -ne $ranLifeOld.Hash) {
        throw "Unexpected change to original binary: $($ranLifeOld.Path)"
    }
}
if ($ranLifeBuildExit -ne 0) { throw "ServerField build failed: $ranLifeBuildExit" }
$ranLifeBuilt = Join-Path $Stage 'Build\ServerField\ServerField.exe'
if (-not (Test-Path -LiteralPath $ranLifeBuilt)) { throw 'Isolated ServerField output missing.' }
Get-FileHash -Algorithm SHA256 -LiteralPath $ranLifeBuilt
