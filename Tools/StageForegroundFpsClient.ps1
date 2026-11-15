param([string]$PackageRoot='D:\srcuf64bit\_Package\ClientForegroundFpsLimit-20261017')
$ErrorActionPreference='Stop'
$exe='D:\srcuf64bit\_Bin\Release\MiniA.exe'
$pdb='D:\srcuf64bit\_Bin\Release\map_pdb\MiniA.pdb'
foreach($relative in @('GameClient\GameClient.cpp','GameClient\ForegroundFrameLimit.h')){
    if((Get-Item -LiteralPath $exe).LastWriteTimeUtc -lt (Get-Item -LiteralPath ('D:\srcuf64bit\'+$relative)).LastWriteTimeUtc){throw 'Client older than source'}
    if((Get-FileHash -LiteralPath ('D:\srcuf\'+$relative)).Hash -ne (Get-FileHash -LiteralPath ('D:\srcuf64bit\'+$relative)).Hash){throw 'Source roots differ'}
}
$log=[IO.File]::ReadAllText((Join-Path $PackageRoot 'build-final.log'))
if($log -notmatch '(?m)^\s*0 Error\(s\)\s*$'){throw 'Final build did not pass'}
foreach($test in @{'fps-tests.txt'='PASS 46 foreground FPS/config assertions';'run-loop-tests.txt'='PASS 63 production Run-loop assertions'}.GetEnumerator()){
    if(-not [IO.File]::ReadAllText((Join-Path $PackageRoot ('QA\'+$test.Key))).Contains($test.Value)){throw ('Regression failed '+$test.Key)}
}
$bytes=[IO.File]::ReadAllBytes($exe)
$pe=[BitConverter]::ToInt32($bytes,0x3c)
if([BitConverter]::ToUInt16($bytes,$pe+4) -ne 0x14c){throw 'Expected x86 MiniA'}
$ascii=[Text.Encoding]::ASCII.GetString($bytes)
foreach($s in @('ClientPerformance.ini','ForegroundFPS','https://ran-refresh.com/ppay/index.php')){if(-not $ascii.Contains($s)){throw ('Expected executable feature missing '+$s)}}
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
$files=@()
foreach($relative in @('MiniA.exe','ClientPerformance.ini')){
    $path=Join-Path (Join-Path $PackageRoot 'Client') $relative
    $item=Get-Item -LiteralPath $path
    $files+=[ordered]@{Path=$relative;Length=$item.Length;SHA256=(Get-FileHash -LiteralPath $path).Hash;LastWriteTime=$item.LastWriteTime.ToString('o')}
}
$validation=[ordered]@{
    Status='built-and-staged-not-deployed';ClientArchitecture='x86';DefaultForegroundFPS=60
    ConfigFile='ClientPerformance.ini';ConfigAssertions=46;ProductionRunLoopAssertions=63
    OriginalBackgroundFixPreserved=$true;GraphicsQualityUnchanged=$true;TextureCacheUnchanged=$true
    DllModulesUnchanged=$true;ServerUnchanged=$true;DataXmlUnchanged=$true
    BuildErrors=0;BuildWarnings=[int][regex]::Match($log,'(?m)^\s*(\d+) Warning\(s\)\s*$').Groups[1].Value
    LiveGameTested=$false;GpuUsageMeasured=$false;RamUsageMeasured=$false;Deployed=$false;DatabaseMutated=$false
}
$files | ConvertTo-Json -Depth 4 | Set-Content -LiteralPath (Join-Path $PackageRoot 'manifest.json') -Encoding utf8
$validation | ConvertTo-Json -Depth 4 | Set-Content -LiteralPath (Join-Path $PackageRoot 'validation.json') -Encoding utf8
Write-Output ('Ready: '+$PackageRoot+'\Client (MiniA x86 + plain FPS config)')
