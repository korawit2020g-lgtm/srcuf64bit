param()
$ErrorActionPreference='Stop';Set-StrictMode -Version Latest
$root='F:\srcuf64bit';$name='AIHunt-Complete-20261025-02';$candidate=Join-Path $root $name
$base=Join-Path $root 'AIHunt-Complete-20261025-01'
$build='verified-entry-20261025T1210061777078Z'
if($PSScriptRoot -ne (Join-Path $root 'Tools') -or -not(Test-Path -LiteralPath (Join-Path $candidate 'candidate-manifest.json'))){throw 'Expected staged F-only candidate'}
$buildRoot=Join-Path $root ('build-logs\'+$build)
$result=Get-Content -LiteralPath (Join-Path $buildRoot 'build-results.json') -Raw|ConvertFrom-Json
if(@($result).Count -ne 1 -or $result.ExitCode -ne 0){throw 'Final build must pass first'}
foreach($directory in @('SQL','OptionalConfig','Validation')){
 $path=Join-Path $candidate $directory
 if(Test-Path -LiteralPath $path){throw 'No overwrite/merge of package additions'}
 New-Item -ItemType Directory -Path $path|Out-Null
}
Copy-Item -LiteralPath (Join-Path $root 'AIHunt-Complete-Snapshot-README.txt') -Destination (Join-Path $candidate 'README.txt')
Copy-Item -LiteralPath (Join-Path $base 'SQL\01-Install.sql') -Destination (Join-Path $candidate 'SQL\01-Install.sql')
Copy-Item -LiteralPath (Join-Path $base 'SQL\02-Results.sql') -Destination (Join-Path $candidate 'SQL\02-Results.sql')
Copy-Item -LiteralPath (Join-Path $base 'OptionalConfig\RanLifeHunt.ini') -Destination (Join-Path $candidate 'OptionalConfig\RanLifeHunt.ini')
foreach($file in @('01-Install.sql','02-Results.sql')){
 if((Get-FileHash -LiteralPath (Join-Path $base ('SQL\'+$file))).Hash -ne (Get-FileHash -LiteralPath (Join-Path $candidate ('SQL\'+$file))).Hash){throw 'SQL changed unexpectedly'}
}
$validation=Join-Path $candidate 'Validation'
Copy-Item -LiteralPath (Join-Path $root 'AIHunt-Snapshot-Review.txt') -Destination (Join-Path $validation 'Review.txt')
Copy-Item -LiteralPath (Join-Path $base 'Validation') -Destination (Join-Path $validation 'Base01') -Recurse
Copy-Item -LiteralPath (Join-Path $buildRoot 'build-results.json'),(Join-Path $buildRoot 'Server-x64.log') -Destination $validation
$logs=@{
 'Recovery95'=@('test-results\RecoverySnapshot-Resume-20261025-02','tests.log')
 'PotionService182'=@('test-results\PotionAdapters-20261025T1149460355286Z','tests.log')
 'ExactSnapshot68'=@('test-results\PersistentSnapshot-20261025T1153044139393Z','tests.log')
 'ExactSnapshotNative'=@('test-results\PersistentSnapshot-20261025T1153044139393Z','native-compile.log')
 'NativePadding'=@('test-results\PersistentSnapshot-20261025T1153044139393Z','native-padding.log')
 'StatusQuery628'=@('test-results\PotionStatusDb-20261025-01','adapter.log')
 'StatusQueryNative'=@('test-results\PotionStatusDb-20261025-01','native.log')
 'ServiceNative'=@('test-results\RecoverySnapshot-Native-20261025-02','native-compile.log')
 'AIQueuedSave54'=@('test-results\AIQueuedSave-20261025T1152040303538Z','tests.log')
 'HuntResume1077'=@('test-results\HuntResume-20261025T1209544411873Z','tests.log')
}
foreach($label in $logs.Keys){foreach($arch in @('x86','x64')){
 $source=Join-Path (Join-Path (Join-Path $root $logs[$label][0]) $arch) $logs[$label][1]
 Copy-Item -LiteralPath $source -Destination (Join-Path $validation ($label+'-'+$arch+'.log'))
}}
foreach($arch in @('x86','x64')){
 $exe=Join-Path $root ('standalone-tests\PlayerSave-Fence\'+$arch+'\PlayerSaveFenceTests.exe')
 $out=& $exe 2>&1;$code=$LASTEXITCODE
 if($code -ne 0 -or ($out -join ' ') -notmatch 'PASS 218 checks'){throw 'Human save fence failed'}
 $out|Set-Content -LiteralPath (Join-Path $validation ('HumanSave218-'+$arch+'.log')) -Encoding utf8
}
$manifest=Get-Content -LiteralPath (Join-Path $base 'feature-manifest.json') -Raw|ConvertFrom-Json -AsHashtable
$manifest.Package=$name;$manifest.CreatedUTC=[DateTime]::UtcNow.ToString('o');$manifest.Build=$build
$manifest.TestsPerArchitecture.Recovery=95;$manifest.TestsPerArchitecture.PotionAdapter=182
$manifest.TestsPerArchitecture.ExactSaveSnapshot=68;$manifest.TestsPerArchitecture.ReadOnlyStatusODBC=628
$manifest.TestsPerArchitecture.HuntResume=1077
$manifest.NativePaddingProof=[ordered]@{PositionBytes=4;CustomOffset=8;PaddingBytes=4;RecordBytes=80;Tested=@('x86','x64')}
$manifest.SQLChangedFromBase01=$false;$manifest.ClientChanged=$false
$sourcePaths=@($manifest.Sources|ForEach-Object{$_.Path})+@('Lib_Client\G-Logic\GLGaeaServer.h','Lib_Network\RanLifePotionStatusDb.inl')
$manifest.Sources=@($sourcePaths|Sort-Object -Unique|ForEach-Object{[ordered]@{Path=$_;SHA256=(Get-FileHash -LiteralPath (Join-Path $root $_)).Hash}})
$manifest.Servers=@(Get-ChildItem -LiteralPath (Join-Path $candidate 'Server-x64') -File -Filter '*.exe'|ForEach-Object{
 [ordered]@{Name=$_.Name;Bytes=$_.Length;SHA256=(Get-FileHash -LiteralPath $_.FullName).Hash}
})
if($manifest.Servers.Count -ne 4){throw 'Expected four matching server EXEs'}
$clientHash=(Get-FileHash -LiteralPath (Join-Path $candidate 'Client-x86\MiniA.exe')).Hash
if($clientHash -ne $manifest.MiniASHA256){throw 'Unchanged client differs'}
$field=[Text.Encoding]::ASCII.GetString([IO.File]::ReadAllBytes((Join-Path $candidate 'Server-x64\ServerField.exe')))
foreach($marker in @('starter-status-schema-or-lease-unavailable','RanLife potion recovered:','native-category-rules')){if(-not $field.Contains($marker)){throw 'Missing current Field marker'}}
[IO.File]::WriteAllText((Join-Path $candidate 'feature-manifest.json'),($manifest|ConvertTo-Json -Depth 10),[Text.UTF8Encoding]::new($false))
'PASS snapshot hotfix package: exact-save native proof, current tests and four server EXEs; SQL and MiniA unchanged'
