param([string]$PackageRoot='D:\srcuf64bit\_Package\ClientPerformanceSafe-20261017')
$ErrorActionPreference='Stop'
$sourceRoot='D:\srcuf64bit'
$exe=$sourceRoot+'\_Bin\Release\MiniA.exe'
$pdb=$sourceRoot+'\_Bin\Release\map_pdb\MiniA.pdb'
$sources=@('GameClient\GameClient.cpp','GameClient\GameClientWndD3d.cpp','Lib_Engine\Dxframe\d3dapp.cpp','Lib_Engine\Common\ClientFramePacing.h')
foreach($relative in $sources){
    if((Get-Item -LiteralPath $exe).LastWriteTimeUtc -lt (Get-Item -LiteralPath ($sourceRoot+'\'+$relative)).LastWriteTimeUtc){throw 'Client older than performance source'}
    if((Get-FileHash -LiteralPath ('D:\srcuf\'+$relative)).Hash -ne (Get-FileHash -LiteralPath ($sourceRoot+'\'+$relative)).Hash){throw ('Source roots differ '+$relative)}
}
$log=[IO.File]::ReadAllText((Join-Path $PackageRoot 'build-final.log'))
if($log -notmatch '(?m)^\s*0 Error\(s\)\s*$'){throw 'Successful final build not found'}
foreach($test in @{'frame-pacing-tests.txt'='PASS 55 total assertions';'frame-pacing-tests-repeat.txt'='PASS 55 total assertions';'run-loop-tests.txt'='PASS 42 production Run-loop assertions';'locker-regression.txt'='PASS: 190 assertions';'payment-regression.txt'='PASS 19 URL policy checks';'packet-regression.txt'='PASS 32-bit native fixture';'xml-regression.txt'='PASS: encrypted GUI XML'}.GetEnumerator()){
    if(-not [IO.File]::ReadAllText((Join-Path $PackageRoot ('QA\'+$test.Key))).Contains($test.Value)){throw ('Test did not pass '+$test.Key)}
}
$bytes=[IO.File]::ReadAllBytes($exe)
$pe=[BitConverter]::ToInt32($bytes,0x3c)
if([BitConverter]::ToUInt16($bytes,$pe+4) -ne 0x14c){throw 'Expected x86 MiniA'}
$ascii=[Text.Encoding]::ASCII.GetString($bytes)
foreach($required in @('https://ran-refresh.com/ppay/index.php','CreateWaitableTimerExW')){if(-not $ascii.Contains($required)){throw ('Expected code/link missing '+$required)}}
if($ascii.Contains('https://ran-jelly.com') -or $ascii.Contains('CLIENT_LINK_RANKING')){throw 'Retired link returned'}
$dumpbin='C:\Program Files\Microsoft Visual Studio\18\Community\VC\Tools\MSVC\14.51.36231\bin\Hostx64\x64\dumpbin.exe'
$old=& $dumpbin /nologo /dependents (Join-Path $PackageRoot 'Before\Client\MiniA.exe')
$new=& $dumpbin /nologo /dependents $exe
if($LASTEXITCODE -ne 0){throw 'Import inspection failed'}
$old | Set-Content -LiteralPath (Join-Path $PackageRoot 'QA\imports-before.txt')
$new | Set-Content -LiteralPath (Join-Path $PackageRoot 'QA\imports-after.txt')
$oldDlls=@($old | Where-Object {$_ -match '^\s+[\w.\-]+\.dll\s*$'} | ForEach-Object {$_.Trim().ToLowerInvariant()} | Sort-Object -Unique)
$newDlls=@($new | Where-Object {$_ -match '^\s+[\w.\-]+\.dll\s*$'} | ForEach-Object {$_.Trim().ToLowerInvariant()} | Sort-Object -Unique)
if(($oldDlls -join '|') -cne ($newDlls -join '|')){throw 'DLL module dependencies changed'}
$xml=Join-Path $PackageRoot 'Client\Data\Gui\uiinnercfg02.xml'
if((Get-FileHash -LiteralPath $xml).Hash -ne (Get-FileHash -LiteralPath 'D:\srcuf64bit\_Package\ClientLocker6x6Fix-20261016\Client\Data\Gui\uiinnercfg02.xml').Hash){throw 'Locker XML differs from validated package'}
Copy-Item -LiteralPath $exe -Destination (Join-Path $PackageRoot 'Client\MiniA.exe')
Copy-Item -LiteralPath $pdb -Destination (Join-Path $PackageRoot 'Symbols\MiniA.pdb')
$files=@()
foreach($relative in @('MiniA.exe','Data\Gui\uiinnercfg02.xml')){
    $path=Join-Path (Join-Path $PackageRoot 'Client') $relative
    $item=Get-Item -LiteralPath $path
    $files+=[ordered]@{Path=$relative;Length=$item.Length;SHA256=(Get-FileHash -LiteralPath $path).Hash;LastWriteTime=$item.LastWriteTime.ToString('o')}
}
$validation=[ordered]@{
    Status='built-and-staged-not-deployed';ClientArchitecture='x86';ServerUnchanged=$true
    DllModulesUnchanged=$true;ForegroundFpsPolicyUnchanged=$true;GraphicsQualityUnchanged=$true
    BackgroundTickTargetMs=20;BackgroundRenderDisabled=$true;ZeroSizeDeviceResetAvoided=$true
    FramePacingAssertions=55;ProductionRunLoopAssertions=42;LockerAssertions=190;UrlAssertions=19
    NativeXmlParserPassed=$true;WireFixturePassed=$true;BuildErrors=0
    FinalBuildWarnings=[int][regex]::Match($log,'(?m)^\s*(\d+) Warning\(s\)\s*$').Groups[1].Value
    CpuMeasurement='standalone wait-loop microbenchmark only';LiveGameTested=$false
    LiveBotTested=$false;GpuUsageMeasured=$false;RamUsageMeasured=$false;TextureCacheChanged=$false
    Deployed=$false;DatabaseMutated=$false
}
$files | ConvertTo-Json -Depth 4 | Set-Content -LiteralPath (Join-Path $PackageRoot 'manifest.json') -Encoding utf8
$validation | ConvertTo-Json -Depth 4 | Set-Content -LiteralPath (Join-Path $PackageRoot 'validation.json') -Encoding utf8
Write-Output ('Ready: '+$PackageRoot+'\Client (MiniA x86 + unchanged encrypted locker XML)')
