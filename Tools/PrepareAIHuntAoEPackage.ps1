param([Parameter(Mandatory=$true)][string]$BuildName)
$ErrorActionPreference='Stop';Set-StrictMode -Version Latest
$root='F:\srcuf64bit';$name='AIHunt-Complete-20261025-04';$candidate=Join-Path $root $name;$base=Join-Path $root 'AIHunt-Complete-20261025-03'
if($PSScriptRoot -ne (Join-Path $root 'Tools') -or $BuildName -notmatch '^verified-entry-[0-9TZ]+$'){throw 'F-only verified build required'}
$buildRoot=Join-Path $root ('build-logs\'+$BuildName);$result=Get-Content -LiteralPath (Join-Path $buildRoot 'build-results.json') -Raw|ConvertFrom-Json
if(@($result).Count -ne 1 -or $result.ExitCode -ne 0){throw 'Four-server build must pass'}
if(-not(Test-Path -LiteralPath (Join-Path $candidate 'candidate-manifest.json'))){throw 'Stage binaries first'}
foreach($directory in @('SQL','OptionalConfig','Validation')){$path=Join-Path $candidate $directory;if(Test-Path -LiteralPath $path){throw 'Refusing merge/overwrite'};New-Item -ItemType Directory -Path $path|Out-Null}
Copy-Item -LiteralPath (Join-Path $root 'AIHunt-AoE-README.txt') -Destination (Join-Path $candidate 'README.txt')
Copy-Item -LiteralPath (Join-Path $base 'README.txt') -Destination (Join-Path $candidate 'README-Systems03.txt')
foreach($file in @('01-Install.sql','02-Results.sql')){Copy-Item -LiteralPath (Join-Path $base ('SQL\'+$file)) -Destination (Join-Path $candidate ('SQL\'+$file))}
Copy-Item -LiteralPath (Join-Path $base 'OptionalConfig\RanLifeHunt.ini') -Destination (Join-Path $candidate 'OptionalConfig\RanLifeHunt.ini')
$validation=Join-Path $candidate 'Validation'
Copy-Item -LiteralPath (Join-Path $root 'AIHunt-AoE-Review.txt') -Destination (Join-Path $validation 'AoE-Review.txt')
$freezePath=Join-Path $root 'change-reviews\AIHunt-AoE-20261025-04\source-freeze.json'
$freeze=Get-Content -LiteralPath $freezePath -Raw|ConvertFrom-Json
foreach($entry in $freeze){if((Get-FileHash -LiteralPath (Join-Path $root $entry.Path)).Hash -ne $entry.SHA256){throw ('Frozen source changed: '+$entry.Path)}}
Copy-Item -LiteralPath $freezePath,(Join-Path $root 'change-reviews\AIHunt-AoE-20261025-04\NativeSkillShapes.txt') -Destination $validation
Copy-Item -LiteralPath (Join-Path $base 'Validation') -Destination (Join-Path $validation 'Base03') -Recurse
Copy-Item -LiteralPath (Join-Path $buildRoot 'build-results.json'),(Join-Path $buildRoot 'Server-x64.log') -Destination $validation
$logs=@{
 'MobTargets376'=@('test-results\MobTargets-20261025T1517250254580Z','tests.log')
 'MobTargetsNative'=@('test-results\MobTargets-20261025T1517250254580Z','native-compile.log')
 'SkillField1366'=@('test-results\SkillFieldAoE-Final-20261025-04','run.log')
 'Admission31'=@('test-results\MobSkillAdmission-20261025T1528252183317Z','tests.log')
 'ActorFrame168'=@('test-results\ActorFrameServices-20261025T1528472687027Z','tests.log')
}
foreach($label in $logs.Keys){foreach($arch in @('x86','x64')){Copy-Item -LiteralPath (Join-Path (Join-Path (Join-Path $root $logs[$label][0]) $arch) $logs[$label][1]) -Destination (Join-Path $validation ($label+'-'+$arch+'.log'))}}
$executables=@{
 'MobSkill185'='test-results\MobSkillCastField-20261025T1527525481097Z\{0}\Test.exe'
 'Commerce143'='test-results\CommerceField-20261025T1527232893177Z\{0}\RanLifeCommerceFieldTests.exe'
}
foreach($arch in @('x86','x64')){
 foreach($unit in @('GLChar','GLLandMan','MobSkillCastNativeCompileProbe','RanLifeHuntField','RanLifeIntegratedField')){
  Copy-Item -LiteralPath (Join-Path $root ('test-results\MobSkillCastNative-20261026-03\'+$arch+'\'+$unit+'.log')) -Destination (Join-Path $validation ('Native-'+$unit+'-'+$arch+'.log'))
 }
 foreach($label in $executables.Keys){
  $out=& (Join-Path $root ($executables[$label] -f $arch)) 2>&1;$exit=$LASTEXITCODE
  if($exit -ne 0 -or ($out -join ' ') -notmatch 'PASS'){throw ('Adapter failed: '+$label+' '+$arch)}
  $out|Set-Content -LiteralPath (Join-Path $validation ($label+'-'+$arch+'.log')) -Encoding utf8
 }
}
$manifest=Get-Content -LiteralPath (Join-Path $base 'feature-manifest.json') -Raw|ConvertFrom-Json -AsHashtable
$manifest.Package=$name;$manifest.CreatedUTC=[DateTime]::UtcNow.ToString('o');$manifest.Build=$BuildName
$manifest.DeferredWork='19 pending original potion claims parked; no receipt/state reset'
$manifest.EnemyAoE=[ordered]@{NativeTargetCap=24;LearnedRankTargetCount=$true;SingleTargetRemainsSingle=$true;PrimaryDeathKeepsValidSecondaries=$true;PerTargetSerialRangeLOS=$true;QueuedEffectProof=$true;PendingHold='Native delay plus 250ms';PiercingGeometry='Frozen server XZ segment/body-radius proxy plus native 3D range';NoGlobalNativeSkillDataChange=$true}
$manifest.TestsPerArchitecture.MobTargets=376;$manifest.TestsPerArchitecture.MobCastEffects=185
$manifest.TestsPerArchitecture.SkillField=1366;$manifest.TestsPerArchitecture.MobAdmission=31
$manifest.TestsPerArchitecture.ActorFrameOwnership=168;$manifest.TestsPerArchitecture.Commerce=143
$manifest.SQLChangedFromBase03=$false;$manifest.LiveIntegrationTested=$false
$paths=@($manifest.Sources|ForEach-Object{$_.Path})+@(
 'Lib_Client\G-Logic\GLChar.h','Lib_Client\G-Logic\GLChar.cpp','Lib_Client\G-Logic\GLGaeaServer.h',
 'Lib_Client\G-Logic\GLLandMan.h','Lib_Client\G-Logic\GLLandMan.cpp',
 'Lib_Client\G-Logic\RanLife\RanLifeMobTargetPolicy.h','Lib_Client\G-Logic\RanLife\RanLifeMobTargetsField.h',
 'Lib_Client\G-Logic\RanLife\RanLifeMobTargetsField.inl','Lib_Client\G-Logic\RanLife\RanLifeMobSkillCastField.h',
 'Lib_Client\G-Logic\RanLife\RanLifeMobSkillCastField.inl','Lib_Client\G-Logic\RanLife\RanLifeMobSkillEffectProof.h',
 'Lib_Client\G-Logic\RanLife\RanLifeSkillField.inl','Lib_Client\G-Logic\RanLife\RanLifeHuntField.cpp',
 'Lib_Client\G-Logic\RanLife\RanLifeIntegratedField.cpp','Lib_Client\G-Logic\RanLife\RanLifeCommerceField.inl')
$manifest.Sources=@($paths|Sort-Object -Unique|ForEach-Object{[ordered]@{Path=$_;SHA256=(Get-FileHash -LiteralPath (Join-Path $root $_)).Hash}})
$manifest.Servers=@(Get-ChildItem -LiteralPath (Join-Path $candidate 'Server-x64') -File -Filter '*.exe'|ForEach-Object{[ordered]@{Name=$_.Name;Bytes=$_.Length;SHA256=(Get-FileHash -LiteralPath $_.FullName).Hash}})
if($manifest.Servers.Count -ne 4){throw 'Four matched server executables required'}
if((Get-FileHash -LiteralPath (Join-Path $candidate 'Client-x86\MiniA.exe')).Hash -ne $manifest.MiniASHA256){throw 'Unchanged MiniA differs'}
foreach($file in @('01-Install.sql','02-Results.sql')){if((Get-FileHash -LiteralPath (Join-Path $candidate ('SQL\'+$file))).Hash -ne (Get-FileHash -LiteralPath (Join-Path $base ('SQL\'+$file))).Hash){throw 'SQL unexpectedly changed'}}
if((Get-FileHash -LiteralPath (Join-Path $candidate 'OptionalConfig\RanLifeHunt.ini')).Hash -ne (Get-FileHash -LiteralPath (Join-Path $base 'OptionalConfig\RanLifeHunt.ini')).Hash){throw 'INI unexpectedly changed'}
[IO.File]::WriteAllText((Join-Path $candidate 'feature-manifest.json'),($manifest|ConvertTo-Json -Depth 12),[Text.UTF8Encoding]::new($false))
'PASS complete AoE package with prior systems; SQL/INI/MiniA unchanged; no live server or DB execution'
