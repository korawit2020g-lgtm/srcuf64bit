param([string]$PackageRoot='D:\srcuf64bit\_Package\ClientFixed60FPS-NoIni-20261017')
$ErrorActionPreference='Stop'
$exe='D:\srcuf64bit\_Bin\Release\MiniA.exe'
$pdb='D:\srcuf64bit\_Bin\Release\map_pdb\MiniA.pdb'
foreach($relative in @('GameClient\GameClient.cpp','GameClient\ForegroundFrameLimit.h')){
    if((Get-Item -LiteralPath $exe).LastWriteTimeUtc -lt (Get-Item -LiteralPath ('D:\srcuf64bit\'+$relative)).LastWriteTimeUtc){throw 'Client older than source'}
    if((Get-FileHash -LiteralPath ('D:\srcuf\'+$relative)).Hash -ne (Get-FileHash -LiteralPath ('D:\srcuf64bit\'+$relative)).Hash){throw 'Source copies differ'}
}
$log=[IO.File]::ReadAllText((Join-Path $PackageRoot 'build.log'))
if($log -notmatch '(?m)^\s*0 Error\(s\)\s*$'){throw 'Build did not pass'}
foreach($test in @{'fixed-fps-tests.txt'='PASS 14 built-in 60 FPS assertions';'run-loop-tests.txt'='PASS 56 production Run-loop assertions'}.GetEnumerator()){
    if(-not [IO.File]::ReadAllText((Join-Path $PackageRoot ('QA\'+$test.Key))).Contains($test.Value)){throw ('Test failed '+$test.Key)}
}
$bytes=[IO.File]::ReadAllBytes($exe)
$pe=[BitConverter]::ToInt32($bytes,0x3c)
if([BitConverter]::ToUInt16($bytes,$pe+4) -ne 0x14c){throw 'Expected x86 MiniA'}
$ascii=[Text.Encoding]::ASCII.GetString($bytes)
$unicode=[Text.Encoding]::Unicode.GetString($bytes)
foreach($forbidden in @('ClientPerformance.ini','ForegroundFPS')){
    if($ascii.Contains($forbidden) -or $unicode.Contains($forbidden)){throw ('Removed settings still in binary '+$forbidden)}
}
if(-not $ascii.Contains('https://ran-refresh.com/ppay/index.php')){throw 'Payment link missing'}
if($ascii.Contains('https://ran-jelly.com') -or $ascii.Contains('CLIENT_LINK_RANKING')){throw 'Retired link returned'}
$dumpbin='C:\Program Files\Microsoft Visual Studio\18\Community\VC\Tools\MSVC\14.51.36231\bin\Hostx64\x64\dumpbin.exe'
$old=& $dumpbin /nologo /dependents (Join-Path $PackageRoot 'Before\Client\MiniA.exe')
$new=& $dumpbin /nologo /dependents $exe
if($LASTEXITCODE -ne 0){throw 'Dependency inspection failed'}
$old | Set-Content -LiteralPath (Join-Path $PackageRoot 'QA\imports-before.txt')
$new | Set-Content -LiteralPath (Join-Path $PackageRoot 'QA\imports-after.txt')
$oldDlls=@($old | Where-Object {$_ -match '^\s+[\w.\-]+\.dll\s*$'} | ForEach-Object {$_.Trim().ToLowerInvariant()} | Sort-Object -Unique)
$newDlls=@($new | Where-Object {$_ -match '^\s+[\w.\-]+\.dll\s*$'} | ForEach-Object {$_.Trim().ToLowerInvariant()} | Sort-Object -Unique)
if(($oldDlls -join '|') -cne ($newDlls -join '|')){throw 'DLL dependencies changed'}
Copy-Item -LiteralPath $exe -Destination (Join-Path $PackageRoot 'Client\MiniA.exe')
Copy-Item -LiteralPath $pdb -Destination (Join-Path $PackageRoot 'Symbols\MiniA.pdb')
$delivery=@(Get-ChildItem -LiteralPath (Join-Path $PackageRoot 'Client') -File -Recurse)
if($delivery.Count -ne 1 -or $delivery[0].Name -ne 'MiniA.exe'){throw 'Delivery must contain only MiniA.exe'}
$manifest=[ordered]@{Path='MiniA.exe';Architecture='x86';FixedForegroundFPS=60;Length=$delivery[0].Length;SHA256=(Get-FileHash -LiteralPath $delivery[0].FullName).Hash}
$validation=[ordered]@{
    Status='built-and-staged-not-deployed';FixedForegroundFPS=60;ExternalFpsConfigRead=$false
    ExternalFpsConfigStringsInExe=$false;DeliveryFiles=1;ClockAssertions=14;ProductionRunLoopAssertions=56
    DllModulesUnchanged=$true;ServerUnchanged=$true;DataXmlUnchanged=$true
    BuildErrors=0;BuildWarnings=[int][regex]::Match($log,'(?m)^\s*(\d+) Warning\(s\)\s*$').Groups[1].Value
    LiveGameTested=$false;GpuUsageMeasured=$false;Deployed=$false;DatabaseMutated=$false
}
$manifest | ConvertTo-Json | Set-Content -LiteralPath (Join-Path $PackageRoot 'manifest.json') -Encoding utf8
$validation | ConvertTo-Json | Set-Content -LiteralPath (Join-Path $PackageRoot 'validation.json') -Encoding utf8
Write-Output ('Ready: '+$PackageRoot+'\Client\MiniA.exe (only delivery file, fixed 60 FPS)')
