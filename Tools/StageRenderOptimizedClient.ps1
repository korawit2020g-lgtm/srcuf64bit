param([string]$PackageRoot='D:\srcuf64bit\_Package\ClientRenderOptimize-20261017')
$ErrorActionPreference='Stop'
$exe='D:\srcuf64bit\_Bin\Release\MiniA.exe'
$pdb='D:\srcuf64bit\_Bin\Release\map_pdb\MiniA.pdb'
$sources=@('GameClient\GameClient.cpp','Lib_Engine\DxCommon\DxDynamicVB.cpp','Lib_Engine\DxCommon\DxDynamicVB.h','Lib_Engine\DxCommon\DxEffectStateCache.h')
foreach($relative in $sources){
    if((Get-Item -LiteralPath $exe).LastWriteTimeUtc -lt (Get-Item -LiteralPath ('D:\srcuf64bit\'+$relative)).LastWriteTimeUtc){throw ('Client older than source: '+$relative)}
    if((Get-FileHash -LiteralPath ('D:\srcuf\'+$relative)).Hash -ne (Get-FileHash -LiteralPath ('D:\srcuf64bit\'+$relative)).Hash){throw ('Source copies differ: '+$relative)}
}
$log=[IO.File]::ReadAllText((Join-Path $PackageRoot 'build.log'))
if($log -notmatch '(?m)^\s*0 Error\(s\)\s*$'){throw 'Build did not pass'}
$checks=@{
    'effect-path-tests.txt'='PASS 17033 production effect-path assertions'
    'run-loop-tests.txt'='PASS 55 production Run-loop assertions'
    'native-pacing-tests.txt'='PASS 55 total assertions'
}
foreach($test in $checks.GetEnumerator()){
    if(-not [IO.File]::ReadAllText((Join-Path $PackageRoot ('QA\'+$test.Key))).Contains($test.Value)){throw ('Test failed '+$test.Key)}
}
$pixels=[IO.File]::ReadAllText((Join-Path $PackageRoot 'QA\native-pixels.txt'))
if([regex]::Matches($pixels,'PASS 31 native D3D9 pixel assertions').Count -ne 2 -or [regex]::Matches($pixels,'PIXEL IDENTICAL').Count -ne 30){throw 'Native hardware/mixed pixel tests did not pass'}
$clientSource=[Text.Encoding]::Latin1.GetString([IO.File]::ReadAllBytes('D:\srcuf64bit\GameClient\GameClient.cpp'))
if($clientSource.Contains('ClientForegroundLimit') -or $clientSource.Contains('ForegroundFrameLimit.h')){throw 'New fixed FPS clamp still active'}
if(-not $clientSource.Contains('ClientFramePacing::BackgroundClock')){throw 'Background pacing removed'}
$bytes=[IO.File]::ReadAllBytes($exe)
$pe=[BitConverter]::ToInt32($bytes,0x3c)
if([BitConverter]::ToUInt16($bytes,$pe+4) -ne 0x14c){throw 'Expected x86 MiniA'}
$ascii=[Text.Encoding]::ASCII.GetString($bytes)
$unicode=[Text.Encoding]::Unicode.GetString($bytes)
foreach($forbidden in @('ClientPerformance.ini','ForegroundFPS')){
    if($ascii.Contains($forbidden) -or $unicode.Contains($forbidden)){throw ('Unwanted settings returned: '+$forbidden)}
}
if(-not $ascii.Contains('https://ran-refresh.com/ppay/index.php')){throw 'Payment link missing'}
if($ascii.Contains('https://ran-jelly.com') -or $ascii.Contains('CLIENT_LINK_RANKING')){throw 'Retired link returned'}
$dumpbin='C:\Program Files\Microsoft Visual Studio\18\Community\VC\Tools\MSVC\14.51.36231\bin\Hostx64\x64\dumpbin.exe'
$old=& $dumpbin /nologo /dependents (Join-Path $PackageRoot 'Before\Client\MiniA.exe')
if($LASTEXITCODE -ne 0){throw 'Previous imports inspection failed'}
$new=& $dumpbin /nologo /dependents $exe
if($LASTEXITCODE -ne 0){throw 'New imports inspection failed'}
$old | Set-Content -LiteralPath (Join-Path $PackageRoot 'QA\imports-before.txt')
$new | Set-Content -LiteralPath (Join-Path $PackageRoot 'QA\imports-after.txt')
$oldDlls=@($old | Where-Object {$_ -match '^\s+[\w.\-]+\.dll\s*$'} | ForEach-Object {$_.Trim().ToLowerInvariant()} | Sort-Object -Unique)
$newDlls=@($new | Where-Object {$_ -match '^\s+[\w.\-]+\.dll\s*$'} | ForEach-Object {$_.Trim().ToLowerInvariant()} | Sort-Object -Unique)
if(($oldDlls -join '|') -cne ($newDlls -join '|')){throw 'DLL modules changed'}
$dbh='C:\Program Files (x86)\Windows Kits\10\Debuggers\x64\dbh.exe'
$nativeTypes=[ordered]@{'CStoragePage'='188';'SDROP_CHAR'='6e8';'GLMSG::SNETDROP_PC'='6f0'}
foreach($type in $nativeTypes.GetEnumerator()){
    $output=& $dbh $pdb ('type '+$type.Key)
    $output | Set-Content -LiteralPath (Join-Path $PackageRoot ('QA\type-'+$type.Key.Replace('::','-')+'.txt'))
    if(-not (($output -join "`n") -match ('(?i)size\s*:\s*'+$type.Value+'\b'))){throw ('Native type layout mismatch: '+$type.Key)}
}
Copy-Item -LiteralPath $exe -Destination (Join-Path $PackageRoot 'Client\MiniA.exe')
Copy-Item -LiteralPath $pdb -Destination (Join-Path $PackageRoot 'Symbols\MiniA.pdb')
$delivery=@(Get-ChildItem -LiteralPath (Join-Path $PackageRoot 'Client') -File -Recurse)
if($delivery.Count -ne 1 -or $delivery[0].Name -ne 'MiniA.exe'){throw 'Delivery must contain only MiniA.exe'}
$manifest=[ordered]@{Path='MiniA.exe';Architecture='x86';ForegroundFPS='original D3D/VSync policy, no added fixed 60 FPS clamp';Length=$delivery[0].Length;SHA256=(Get-FileHash -LiteralPath $delivery[0].FullName).Hash}
$validation=[ordered]@{
    Status='built-and-staged-not-deployed';AddedFixed60FPSClamp=$false;BackgroundPacingRetained=$true
    ExternalPerformanceConfig=$false;DeliveryFiles=1;EffectMockAssertions=17033;NativePixelAssertions=62
    NativePixelCases=30;NativeVertexModes=@('hardware','mixed');NativeAdapter='NVIDIA GeForce RTX 3080 Ti'
    ProductionRunLoopAssertions=55;NativePacingAssertions=55;DllModulesUnchanged=$true
    WirePacketSize=1776;CharacterDataSize=1768;StoragePageSize=392
    ServerExecutablesBuilt=$false;ServerFilesDeployed=$false;TextureAssetsModified=$false;XmlModified=$false
    BuildErrors=0;BuildWarnings=[int][regex]::Match($log,'(?m)^\s*(\d+) Warning\(s\)\s*$').Groups[1].Value
    LiveGameTested=$false;LiveCpuGpuRamImprovementMeasured=$false;Deployed=$false;DatabaseMutated=$false
}
$manifest | ConvertTo-Json | Set-Content -LiteralPath (Join-Path $PackageRoot 'manifest.json') -Encoding utf8
$validation | ConvertTo-Json | Set-Content -LiteralPath (Join-Path $PackageRoot 'validation.json') -Encoding utf8
Write-Output ('Ready: '+$delivery[0].FullName)
$manifest | ConvertTo-Json
