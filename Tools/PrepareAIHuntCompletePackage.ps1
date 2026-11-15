param()
$ErrorActionPreference='Stop';Set-StrictMode -Version Latest
$root='F:\srcuf64bit';$candidate=Join-Path $root 'AIHunt-Complete-20261025-01'
if($PSScriptRoot -ne (Join-Path $root 'Tools') -or -not(Test-Path -LiteralPath (Join-Path $candidate 'candidate-manifest.json'))){throw 'Expected staged F-only candidate'}
foreach($directory in @('SQL','OptionalConfig','Validation')){
 $path=Join-Path $candidate $directory
 if(Test-Path -LiteralPath $path){throw 'Package additions already exist; no merge/overwrite'}
 New-Item -ItemType Directory -Path $path|Out-Null
}
Copy-Item -LiteralPath (Join-Path $root 'AIHunt-Complete-README.txt') -Destination (Join-Path $candidate 'README.txt')
Copy-Item -LiteralPath (Join-Path $root 'SQL\AIHunt-Complete-Install-20261025.sql') -Destination (Join-Path $candidate 'SQL\01-Install.sql')
Copy-Item -LiteralPath (Join-Path $root 'SQL\RanLife-Recovery43-Report-20261025.sql') -Destination (Join-Path $candidate 'SQL\02-Results.sql')
Copy-Item -LiteralPath (Join-Path $root 'AIHunt-PotionBootstrap-20261025-01\OptionalConfig\RanLifeHunt.ini') -Destination (Join-Path $candidate 'OptionalConfig\RanLifeHunt.ini')
$validation=Join-Path $candidate 'Validation'
$fixedLogs=@{
 'SQL-parser.log'='test-results\AIComplete-Install\SQL-parser.log'
 'Server-build-results.json'='build-logs\verified-entry-20261025T1107540554533Z\build-results.json'
 'Server-x64-build.log'='build-logs\verified-entry-20261025T1107540554533Z\Server-x64.log'
}
foreach($name in $fixedLogs.Keys){Copy-Item -LiteralPath (Join-Path $root $fixedLogs[$name]) -Destination (Join-Path $validation $name)}
$testLogs=@{
 'Recovery77'='test-results\AIComplete-Recovery43-final'
 'RecoveryDB1422'='test-results\PotionRecoveryDb-20261025T1048317949341Z'
 'PartySupport113'='test-results\PartyBuffField-20261025T1042469383124Z'
 'PotionAdapters166'='test-results\PotionAdapters-20261025T1036550101032Z'
 'Consumable154'='test-results\ConsumableField-20261025T0850099432764Z'
 'AIQueuedSave54'='test-results\AIQueuedSave-20261025T1101266177196Z'
}
foreach($name in $testLogs.Keys){foreach($arch in @('x86','x64')){
 Copy-Item -LiteralPath (Join-Path (Join-Path (Join-Path $root $testLogs[$name]) $arch) 'tests.log') -Destination (Join-Path $validation ($name+'-'+$arch+'.log'))
}}
$capture=@{
 'Loot440'='test-results\HunterLootField-20261025T1105084208613Z\{0}\test.exe'
 'Commerce125'='test-results\CommerceField-20261025T1105128958430Z\{0}\RanLifeCommerceFieldTests.exe'
 'Price221374'='test-results\CommercePolicy-20261025T1051203250693Z\{0}\RanLifeCommercePolicyTests.exe'
 'SkillMetadata538'='test-results\PartyBuffField-20261025T1042469383124Z\Metadata\{0}\RanLifeSkillMetadataTests.exe'
 'HumanSave218'='standalone-tests\PlayerSave-Fence\{0}\PlayerSaveFenceTests.exe'
}
foreach($name in $capture.Keys){foreach($arch in @('x86','x64')){
 $exe=Join-Path $root ($capture[$name] -f $arch)
 $result=& $exe 2>&1;$exit=$LASTEXITCODE
 $result|Set-Content -LiteralPath (Join-Path $validation ($name+'-'+$arch+'.log')) -Encoding utf8
 if($exit -ne 0 -or ($result -join ' ') -notmatch 'PASS'){throw ('Test evidence failed: '+$name+' '+$arch)}
 $result
}}
foreach($arch in @('x86','x64')){
 $exe=Join-Path $root ('test-results\AIComplete-HunterState\'+$arch+'\State.exe')
 $fixture=Join-Path $validation ('HunterState-'+$arch+'.bin')
 $result=& $exe $fixture 2>&1;$exit=$LASTEXITCODE
 $result|Set-Content -LiteralPath (Join-Path $validation ('HunterState60000-'+$arch+'.log')) -Encoding utf8
 if($exit -ne 0 -or ($result -join ' ') -notmatch 'PASS'){throw 'Private state evidence failed'}
 $result
}
if((Get-FileHash -LiteralPath (Join-Path $validation 'HunterState-x86.bin')).Hash -ne (Get-FileHash -LiteralPath (Join-Path $validation 'HunterState-x64.bin')).Hash){throw 'Private state wire differs'}
$sourcePaths=@(
 'Lib_Client\G-Logic\RanLife\RanLifePotionServiceField.inl',
 'Lib_Client\G-Logic\RanLife\RanLifePotionRecoveryField.h',
 'Lib_Client\G-Logic\RanLife\RanLifePotionRecoveryField.inl',
 'Lib_Client\G-Logic\RanLife\RanLifeIntegratedField.cpp',
 'Lib_Client\G-Logic\RanLife\RanLifeField.cpp',
 'Lib_Client\G-Logic\RanLife\RanLifePartyBuffField.h',
 'Lib_Client\G-Logic\RanLife\RanLifePartyBuffField.inl',
 'Lib_Client\G-Logic\RanLife\RanLifeHuntField.cpp',
 'Lib_Client\G-Logic\RanLife\RanLifeHunterLootField.h',
 'Lib_Client\G-Logic\RanLife\RanLifeHunterLootField.inl',
 'Lib_Client\G-Logic\RanLife\RanLifeHunterLootPolicy.h',
 'Lib_Client\G-Logic\RanLife\RanLifeCommerceField.inl',
 'Lib_Client\G-Logic\RanLife\RanLifeCommercePolicy.h',
 'Lib_Client\G-Logic\RanLife\RanLifeCommerceStockField.h',
 'Lib_Client\G-Logic\GLCharPMarketMsg.cpp','Lib_Client\G-Logic\GLChar.cpp',
 'Lib_Client\G-Logic\GLGaeaServer.cpp','Lib_Client\G-Logic\GLLandMan.cpp','Lib_Client\G-Logic\GLLandMan.h',
 'Lib_Network\s_COdbcManager.h','Lib_Network\s_COdbcGameChaCreate.cpp','Lib_Network\RanLifePotionRecoveryDb.inl',
 'SQL\AIHunt-Complete-Install-20261025.sql','SQL\RanLife-Recovery43-Report-20261025.sql'
)
$sources=@($sourcePaths|ForEach-Object{[ordered]@{Path=$_;SHA256=(Get-FileHash -LiteralPath (Join-Path $root $_)).Hash}})
$servers=@(Get-ChildItem -LiteralPath (Join-Path $candidate 'Server-x64') -File -Filter '*.exe'|ForEach-Object{
 [ordered]@{Name=$_.Name;Bytes=$_.Length;SHA256=(Get-FileHash -LiteralPath $_.FullName).Hash}
})
if($servers.Count -ne 4){throw 'Expected four matched server executables'}
$clientHash=(Get-FileHash -LiteralPath (Join-Path $candidate 'Client-x86\MiniA.exe')).Hash
if($clientHash -ne 'F6C5CD8604B00403D5C8ED38449001AB4DF0E56CC49B8953759449386F959ABB'){throw 'Unchanged client identity differs'}
$manifest=[ordered]@{
 Package='AIHunt-Complete-20261025-01';CreatedUTC=[DateTime]::UtcNow.ToString('o')
 Build='verified-entry-20261025T1107540554533Z';BuildExitCode=0
 SQLInstall='SQL/01-Install.sql';ReadOnlyReport='SQL/02-Results.sql';OriginalPendingClaimScope=43
 PricesPerUnit=[ordered]@{RustBrushAndPolish=250000;RedAndHighPolish=350000;ElementRange=@(5000,10000);Ring120Range=@(25000,35000);Gear110To119=100000;Gear120To129=500000;Gear130To135=1000000;MedicineNPCUnitRatio=0.9}
 TestsPerArchitecture=[ordered]@{Recovery=77;RecoveryODBC=1422;PartySupport=113;SkillMetadata=538;LootUpgrade=440;Commerce=125;Pricing=221374;Consumables=154;PotionAdapter=166;AIQueuedSave=54;HumanSaveFence=218;HunterStatePolicy=60000}
 Architectures=@('x86','x64');SQLParserCompatibility=100;SQLExecuted=$false;GameplayTested=$false;Deployed=$false;ClientChanged=$false
 MiniASHA256=$clientHash;Servers=$servers;Sources=$sources
}
[IO.File]::WriteAllText((Join-Path $candidate 'feature-manifest.json'),($manifest|ConvertTo-Json -Depth 8),[Text.UTF8Encoding]::new($false))
$field=[Text.Encoding]::ASCII.GetString([IO.File]::ReadAllBytes((Join-Path $candidate 'Server-x64\ServerField.exe')))
foreach($marker in @('RanLife potion recovered:','RanLife potion inventory:','native-category-rules')){if(-not $field.Contains($marker)){throw ('Missing current Field marker: '+$marker)}}
'PASS package additions, actual test evidence, four paired EXEs, unchanged client identity and final Field markers. No database or server launched.'
