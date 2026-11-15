#requires -Version 7.0
param(
    [Parameter(Mandatory=$true)][string]$BuildName,
    [Parameter(Mandatory=$true)][string]$SourceFreezePath,
    [Parameter(Mandatory=$true)][string[]]$EvidencePaths,
    [Parameter(Mandatory=$true)][string[]]$NativeCompilePaths,
    [Parameter(Mandatory=$true)][hashtable]$TestsPerArchitecture
)
$ErrorActionPreference='Stop';Set-StrictMode -Version Latest
$root='F:\srcuf64bit';$name='AIHunt-Complete-20261026-01'
$candidate=Join-Path $root $name;$base=Join-Path $root 'AIHunt-Complete-20261025-06'
if($PSScriptRoot -ne (Join-Path $root 'Tools') -or $BuildName -notmatch '^verified-entry-[0-9TZ]+$'){
    throw 'F-only verified build required'
}
function Resolve-LocalFile([string]$Path){
    $full=[IO.Path]::GetFullPath($(if([IO.Path]::IsPathRooted($Path)){$Path}else{Join-Path $root $Path}))
    if(-not $full.StartsWith($root+'\',[StringComparison]::OrdinalIgnoreCase) -or
        -not(Test-Path -LiteralPath $full -PathType Leaf)){throw ('Missing F-only file: '+$Path)}
    return $full
}
function Assert-Same([string]$Left,[string]$Right,[string]$Message){
    if((Get-FileHash -LiteralPath $Left).Hash -ne (Get-FileHash -LiteralPath $Right).Hash){throw $Message}
}
$buildRoot=Join-Path $root ('build-logs\'+$BuildName)
$buildResultsPath=Resolve-LocalFile (Join-Path $buildRoot 'build-results.json')
$result=@(Get-Content -LiteralPath $buildResultsPath -Raw|ConvertFrom-Json)
if($result.Count -ne 1 -or $result[0].Target -ne 'Server-x64' -or $result[0].ExitCode -ne 0){
    throw 'Matched four-server x64 build must pass'
}
$buildLog=Resolve-LocalFile (Join-Path $buildRoot 'Server-x64.log')
$freezePath=Resolve-LocalFile $SourceFreezePath
$freeze=@(Get-Content -LiteralPath $freezePath -Raw|ConvertFrom-Json)
if($freeze.Count -eq 0){throw 'Nonempty source freeze required'}
foreach($entry in $freeze){
    $source=Resolve-LocalFile $entry.Path
    if((Get-FileHash -LiteralPath $source).Hash -ne $entry.SHA256){throw ('Frozen source changed: '+$entry.Path)}
}
if($EvidencePaths.Count -eq 0 -or $NativeCompilePaths.Count -eq 0 -or $TestsPerArchitecture.Count -eq 0){
    throw 'Support regression counts and both-architecture native evidence required'
}
foreach($key in $TestsPerArchitecture.Keys){
    $count=0L
    if(-not [long]::TryParse([string]$TestsPerArchitecture[$key],[ref]$count) -or $count -le 0){
        throw ('Positive completed test count required: '+$key)
    }
}
$evidence=@($EvidencePaths|ForEach-Object{Resolve-LocalFile $_})
$nativeEvidence=@($NativeCompilePaths|ForEach-Object{Resolve-LocalFile $_})
foreach($path in @($evidence)+@($nativeEvidence)){
    if([IO.Path]::GetExtension($path).ToLowerInvariant() -notin @('.log','.txt','.json')){
        throw ('Support evidence must be logs/text/JSON, not compiled binaries: '+$path)
    }
}
foreach($architecture in @('x86','x64')){
    if(@($evidence|Where-Object{$_ -match ('(?i)(^|[\\/_.-])'+$architecture+'([\\/_.-]|$)')}).Count -eq 0 -or
        @($nativeEvidence|Where-Object{$_ -match ('(?i)(^|[\\/_.-])'+$architecture+'([\\/_.-]|$)')}).Count -eq 0){
        throw ('Separate regression and native evidence required for '+$architecture)
    }
}
$candidateManifestPath=Resolve-LocalFile (Join-Path $candidate 'candidate-manifest.json')
$candidateManifest=Get-Content -LiteralPath $candidateManifestPath -Raw|ConvertFrom-Json
if($candidateManifest.SourceTree -ne $root -or $candidateManifest.Candidate -ne $candidate){
    throw 'Stage the fresh support candidate first; this script does not stage binaries'
}
$baseManifest=Get-Content -LiteralPath (Resolve-LocalFile (Join-Path $base 'feature-manifest.json')) -Raw|ConvertFrom-Json -AsHashtable
$servers=@('ServerAgent.exe','ServerField.exe','ServerLogin.exe','ServerSession.exe')
if(@(Get-ChildItem -LiteralPath (Join-Path $candidate 'Server-x64') -File -Filter '*.exe').Count -ne 4){
    throw 'Exactly four matched server executables required'
}
foreach($server in $servers){
    $path=Resolve-LocalFile (Join-Path $candidate ('Server-x64\'+$server))
    $entry=@($candidateManifest.Files|Where-Object{$_.Group -eq 'Server-x64' -and $_.Name -eq $server})
    if($entry.Count -ne 1 -or $entry[0].Architecture -ne 'x64' -or $entry[0].Machine -ne '8664' -or
        (Get-FileHash -LiteralPath $path).Hash -ne $entry[0].SHA256){throw ('Staged x64 artifact mismatch: '+$server)}
    Assert-Same $path (Resolve-LocalFile (Join-Path $root ('_Bin\x64\Release\'+$server))) ('Build artifact changed: '+$server)
}
Assert-Same (Resolve-LocalFile (Join-Path $candidate 'Client-x86\MiniA.exe')) `
    (Resolve-LocalFile (Join-Path $base 'Client-x86\MiniA.exe')) 'MiniA unexpectedly changed from06'
foreach($directory in @('SQL','OptionalConfig','Validation')){
    if(Test-Path -LiteralPath (Join-Path $candidate $directory)){throw ('Refusing merge/overwrite: '+$directory)}
}
foreach($file in @('README.txt','README-SupplyNative06.txt','README-Supply05.txt','README-AoE04.txt','README-Systems03.txt','feature-manifest.json')){
    if(Test-Path -LiteralPath (Join-Path $candidate $file)){throw ('Refusing overwrite: '+$file)}
}
# Finalize only an already-staged local candidate. No build, test executable,
# database, server launch or deployment is performed by this script.
Copy-Item -LiteralPath (Join-Path $root 'AIHunt-Support-README.txt') -Destination (Join-Path $candidate 'README.txt')
Copy-Item -LiteralPath (Join-Path $base 'README.txt') -Destination (Join-Path $candidate 'README-SupplyNative06.txt')
foreach($readme in Get-ChildItem -LiteralPath $base -File -Filter 'README-*.txt'){
    Copy-Item -LiteralPath $readme.FullName -Destination $candidate
}
foreach($directory in @('SQL','OptionalConfig')){
    Copy-Item -LiteralPath (Join-Path $base $directory) -Destination $candidate -Recurse
}
$validation=Join-Path $candidate 'Validation';New-Item -ItemType Directory -Path $validation|Out-Null
Copy-Item -LiteralPath (Join-Path $base 'Validation') -Destination (Join-Path $validation 'Base06') -Recurse
Copy-Item -LiteralPath $buildResultsPath,$buildLog -Destination $validation
Copy-Item -LiteralPath $freezePath -Destination (Join-Path $validation 'source-freeze-support.json')
$copiedEvidence=@();$index=0
foreach($kind in @('Regression','Native')){
    $items=if($kind -eq 'Regression'){$evidence}else{$nativeEvidence}
    foreach($path in $items){
        ++$index;$destination=('{0}-{1:D2}-{2}' -f $kind,$index,[IO.Path]::GetFileName($path))
        Copy-Item -LiteralPath $path -Destination (Join-Path $validation $destination)
        $copiedEvidence+=@{Kind=$kind;Source=$path;File=$destination;SHA256=(Get-FileHash -LiteralPath $path).Hash}
    }
}
$summary=@('AIHunt support01 validation evidence',('Build: '+$BuildName),
    'Four-server x64 build exit code: 0','Regression counts per architecture (x86 and x64):')
foreach($key in ($TestsPerArchitecture.Keys|Sort-Object)){$summary+=('  '+$key+': '+$TestsPerArchitecture[$key])}
$summary+=@('See Regression-* and Native-* for the exact completed checks and compiler output.',
    'Base06 evidence is preserved separately in Base06.',
    'No live gameplay, SQL, server execution or deployment was performed here.')
$summary|Set-Content -LiteralPath (Join-Path $validation 'Support-Validation-Summary.txt') -Encoding utf8
$manifest=$baseManifest
$manifest.Package=$name;$manifest.CreatedUTC=[DateTime]::UtcNow.ToString('o');$manifest.Build=$BuildName
$manifest.DeferredWork='19 original pending potion claims remain parked; no receipt/state reset'
$manifest.ShamanSupport=[ordered]@{
    StableSingleBranch=$true;RealtimeMilliseconds=500;HealEligibleHPPercent=80;CriticalHealHPPercent=40;
    ReadyMissingBuffGetsTurnAfterAcceptedHeal=$true;RejectedBuffDoesNotLockHealing=$true;
    SoloNativeZoneSelfTarget=$true;SamePartyBoundTargets=$true;
    PersistentNativeCureAndImmunity=$true;UnknownAndHarmfulMetadataDenied=$true;
    NativeResourcesCooldownRangeTargetLimits=$true;AcceptedRequestCountersOnly=$true;
    FreshRefillGetsIdleOpportunityBeforeOrdinaryHeal=$true;RefillThreshold=16;RefillRetrySeconds=60;
    ActualReadyCriticalHealPrecedesFreshRefill=$true;PendingAnimationAndEffectOwnershipRetained=$true;
    NativeNPCSpaceMoneyCurrencyGatesRetained=$true;FailedOfferRetryLetsHealingResume=$true;
    NativeBuffReadinessDiagnostics=@('ready-buffs','no-charm','no-mp','not-ready');
    StatusActorPrefix='RanLife support actor:';StatusAggregatePrefix='RanLife support:'
}
foreach($key in $TestsPerArchitecture.Keys){$manifest.TestsPerArchitecture[$key]=[long]$TestsPerArchitecture[$key]}
$manifest.SQLChangedFromBase06=$false;$manifest.INIChangedFromBase06=$false
$manifest.ClientChanged=$false;$manifest.LiveIntegrationTested=$false
$manifest.GameplayTested=$false;$manifest.SQLExecuted=$false;$manifest.Deployed=$false
$manifest.SupportValidationEvidence=$copiedEvidence
$paths=@($manifest.Sources|ForEach-Object{$_.Path})+@($freeze|ForEach-Object{$_.Path})+@(
    'Lib_Client\G-Logic\RanLife\RanLifeSkillMetadata.h',
    'Lib_Client\G-Logic\RanLife\RanLifePartyBuffField.h',
    'Lib_Client\G-Logic\RanLife\RanLifePartyBuffField.inl',
    'Lib_Client\G-Logic\RanLife\RanLifeSupplyField.h',
    'Lib_Client\G-Logic\RanLife\RanLifeSupplyField.inl',
    'Lib_Client\G-Logic\RanLife\RanLifeIntegratedField.cpp',
    'Lib_Client\G-Logic\RanLife\RanLifeHuntField.cpp')
$manifest.Sources=@($paths|Sort-Object -Unique|ForEach-Object{
    [ordered]@{Path=$_;SHA256=(Get-FileHash -LiteralPath (Resolve-LocalFile $_)).Hash}
})
$manifest.Servers=@($servers|ForEach-Object{
    $path=Join-Path $candidate ('Server-x64\'+$_)
    [ordered]@{Name=$_;Bytes=(Get-Item -LiteralPath $path).Length;SHA256=(Get-FileHash -LiteralPath $path).Hash}
})
foreach($file in @('01-Install.sql','02-Results.sql')){
    Assert-Same (Join-Path $candidate ('SQL\'+$file)) (Join-Path $base ('SQL\'+$file)) 'SQL unexpectedly changed from06'
}
Assert-Same (Join-Path $candidate 'OptionalConfig\RanLifeHunt.ini') `
    (Join-Path $base 'OptionalConfig\RanLifeHunt.ini') 'INI unexpectedly changed from06'
if((Get-FileHash -LiteralPath (Join-Path $candidate 'Client-x86\MiniA.exe')).Hash -ne $manifest.MiniASHA256){
    throw 'MiniA does not match unchanged base manifest'
}
[IO.File]::WriteAllText((Join-Path $candidate 'feature-manifest.json'),($manifest|ConvertTo-Json -Depth 12),[Text.UTF8Encoding]::new($false))
'PASS support01 package finalized from06; four x64 servers; SQL/INI/MiniA unchanged; no live execution'
