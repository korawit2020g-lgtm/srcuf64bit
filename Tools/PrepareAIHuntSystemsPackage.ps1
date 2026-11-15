param([Parameter(Mandatory=$true)][string]$BuildName)
$ErrorActionPreference='Stop';Set-StrictMode -Version Latest
$root='F:\srcuf64bit';$name='AIHunt-Complete-20261025-03';$candidate=Join-Path $root $name;$base=Join-Path $root 'AIHunt-Complete-20261025-02'
if($PSScriptRoot -ne (Join-Path $root 'Tools') -or $BuildName -notmatch '^verified-entry-[0-9TZ]+$'){throw 'F-only verified build required'}
$buildRoot=Join-Path $root ('build-logs\'+$BuildName);$result=Get-Content -LiteralPath (Join-Path $buildRoot 'build-results.json') -Raw|ConvertFrom-Json
if(@($result).Count -ne 1 -or $result.ExitCode -ne 0){throw 'Final build must pass'}
if(-not(Test-Path -LiteralPath (Join-Path $candidate 'candidate-manifest.json'))){throw 'Stage binaries first'}
foreach($directory in @('SQL','OptionalConfig','Validation')){$path=Join-Path $candidate $directory;if(Test-Path -LiteralPath $path){throw 'Refusing merge/overwrite'};New-Item -ItemType Directory -Path $path|Out-Null}
Copy-Item -LiteralPath (Join-Path $root 'AIHunt-Systems-Realtime-README.txt') -Destination (Join-Path $candidate 'README.txt')
foreach($file in @('01-Install.sql','02-Results.sql')){Copy-Item -LiteralPath (Join-Path $base ('SQL\'+$file)) -Destination (Join-Path $candidate ('SQL\'+$file))}
Copy-Item -LiteralPath (Join-Path $base 'OptionalConfig\RanLifeHunt.ini') -Destination (Join-Path $candidate 'OptionalConfig\RanLifeHunt.ini')
$validation=Join-Path $candidate 'Validation'
Copy-Item -LiteralPath (Join-Path $root 'AIHunt-Systems-Review.txt') -Destination (Join-Path $validation 'Review.txt')
Copy-Item -LiteralPath (Join-Path $base 'Validation') -Destination (Join-Path $validation 'Base02') -Recurse
Copy-Item -LiteralPath (Join-Path $buildRoot 'build-results.json'),(Join-Path $buildRoot 'Server-x64.log') -Destination $validation
$logs=@{
 'Equipment33'=@('test-results\EquipmentField-20261025T1437324705402Z','tests.log')
 'ActorFrame84'=@('test-results\ActorFrameServices-20261025T1429206495855Z','tests.log')
 'Realtime559'=@('test-results\PartyRealtimeSupport-20261025T1429470633476Z','tests.log')
 'CombatSupport55'=@('test-results\PartyCombatBoundary-20261025T1431494855787Z','tests.log')
 'Hunt1272'=@('test-results\PartyCombatBoundary-20261025T1431494855787Z','RanLifeHuntTests-tests.log')
 'Population500'=@('test-results\PartyCombatBoundary-20261025T1431494855787Z','RanLifePopulationTests-tests.log')
 'HuntResume1077'=@('test-results\HuntResume-20261025T1435004898011Z','tests.log')
 'Party113'=@('test-results\PartyBuffField-20261025T1430352623962Z','tests.log')
 'EquipmentNative'=@('test-results\EquipmentNative-Systems03','native-compile.log')
 'CombatSupportNative'=@('test-results\PartyCombatBoundary-20261025T1431494855787Z','native-compile.log')
 'RealtimeNative'=@('test-results\PartyRealtimeSupport-20261025T1429470633476Z','native-compile.log')
 'LootCommerceNative'=@('test-results\HunterLootNative-Fairness-20261025-01','compile.log')
 'CommerceExportNative'=@('test-results\CommerceBusyExportNative-20261025-01','compile.log')
 'CommerceSupportNative'=@('test-results\CommerceSupportFenceNative-20261025-01','compile.log')
}
foreach($label in $logs.Keys){foreach($arch in @('x86','x64')){Copy-Item -LiteralPath (Join-Path (Join-Path (Join-Path $root $logs[$label][0]) $arch) $logs[$label][1]) -Destination (Join-Path $validation ($label+'-'+$arch+'.log'))}}
$executables=@{
 'Loot461'='test-results\HunterLootField-20261025T1416311626284Z\{0}\test.exe'
 'Commerce140'='test-results\CommerceField-20261025T1447495358001Z\{0}\RanLifeCommerceFieldTests.exe'
}
foreach($label in $executables.Keys){foreach($arch in @('x86','x64')){$out=& (Join-Path $root ($executables[$label] -f $arch)) 2>&1;$exit=$LASTEXITCODE
 if($exit -ne 0 -or ($out -join ' ') -notmatch 'PASS'){throw 'Adapter evidence failed'}
 $out|Set-Content -LiteralPath (Join-Path $validation ($label+'-'+$arch+'.log')) -Encoding utf8}}
foreach($arch in @('x86','x64')){$exe=Join-Path $root ('test-results\AIHunt-Systems03-HunterState\'+$arch+'\State.exe');$fixture=Join-Path $validation ('FieldState-'+$arch+'.bin')
 $out=& $exe $fixture 2>&1;$exit=$LASTEXITCODE;if($exit -ne 0){throw 'Wire fixture failed'}
 $out|Set-Content -LiteralPath (Join-Path $validation ('FieldState60000-'+$arch+'.log')) -Encoding utf8}
if((Get-FileHash -LiteralPath (Join-Path $validation 'FieldState-x86.bin')).Hash -ne (Get-FileHash -LiteralPath (Join-Path $validation 'FieldState-x64.bin')).Hash){throw 'Native private state differs'}
$manifest=Get-Content -LiteralPath (Join-Path $base 'feature-manifest.json') -Raw|ConvertFrom-Json -AsHashtable
$manifest.Package=$name;$manifest.CreatedUTC=[DateTime]::UtcNow.ToString('o');$manifest.Build=$BuildName
$manifest.DeferredWork='19 original pending potion claims parked at the user request; no receipt/state reset'
$manifest.RealtimeSupport=[ordered]@{Branch='SPI';PollMilliseconds=500;OtherMembersContinueHunting=$true;NativeCostCooldownRange=$true;PendingEffectOwned=$true}
$manifest.TestsPerArchitecture.LootUpgrade=461;$manifest.TestsPerArchitecture.Commerce=140
$manifest.TestsPerArchitecture.RealtimeSupport=559;$manifest.TestsPerArchitecture.CombatSupportIntegration=55
$manifest.TestsPerArchitecture.EquipmentSwap=33;$manifest.TestsPerArchitecture.ActorFrameOwnership=84
$manifest.TestsPerArchitecture.Hunt=1272;$manifest.SQLChangedFromBase02=$false
$paths=@($manifest.Sources|ForEach-Object{$_.Path})+@('Lib_Client\G-Logic\RanLife\RanLifeHunt.h')
$manifest.Sources=@($paths|Sort-Object -Unique|ForEach-Object{[ordered]@{Path=$_;SHA256=(Get-FileHash -LiteralPath (Join-Path $root $_)).Hash}})
$manifest.Servers=@(Get-ChildItem -LiteralPath (Join-Path $candidate 'Server-x64') -File -Filter '*.exe'|ForEach-Object{[ordered]@{Name=$_.Name;Bytes=$_.Length;SHA256=(Get-FileHash -LiteralPath $_.FullName).Hash}})
if($manifest.Servers.Count -ne 4){throw 'Four matched server executables required'}
if((Get-FileHash -LiteralPath (Join-Path $candidate 'Client-x86\MiniA.exe')).Hash -ne $manifest.MiniASHA256){throw 'Unchanged MiniA differs'}
foreach($file in @('01-Install.sql','02-Results.sql')){if((Get-FileHash -LiteralPath (Join-Path $candidate ('SQL\'+$file))).Hash -ne (Get-FileHash -LiteralPath (Join-Path $base ('SQL\'+$file))).Hash){throw 'SQL changed unexpectedly'}}
[IO.File]::WriteAllText((Join-Path $candidate 'feature-manifest.json'),($manifest|ConvertTo-Json -Depth 10),[Text.UTF8Encoding]::new($false))
'PASS complete systems package with real-time support, equipment/loot/shop fairness; SQL/MiniA unchanged; no live server/DB execution'
