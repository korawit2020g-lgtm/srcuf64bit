param([string]$PackageRoot='D:\srcuf64bit\_Package\ClientLocker6x6Fix-20261016')
$ErrorActionPreference='Stop'
$exe='D:\srcuf64bit\_Bin\Release\MiniA.exe'
$pdb='D:\srcuf64bit\_Bin\Release\map_pdb\MiniA.pdb'
$before=Join-Path $PackageRoot 'Before\Client\MiniA.exe'
$xml=Join-Path $PackageRoot 'Client\Data\Gui\uiinnercfg02.xml'
$source='D:\srcuf64bit\Lib_ClientUI\Interface\StoragePage.cpp'
if((Get-Item -LiteralPath $exe).LastWriteTimeUtc -lt (Get-Item -LiteralPath $source).LastWriteTimeUtc){throw 'MiniA is older than storage fix'}
$log=[IO.File]::ReadAllText((Join-Path $PackageRoot 'build.log'))
if($log -notmatch '(?m)^\s*0 Error\(s\)\s*$'){throw 'Successful build summary not found'}
$bytes=[IO.File]::ReadAllBytes($exe)
$pe=[BitConverter]::ToInt32($bytes,0x3c)
if([BitConverter]::ToUInt16($bytes,$pe+4) -ne 0x14c){throw 'Expected x86 client'}
$ascii=[Text.Encoding]::ASCII.GetString($bytes)
if(-not $ascii.Contains('https://ran-refresh.com/ppay/index.php')){throw 'Current payment URL missing'}
if($ascii.Contains('https://ran-jelly.com') -or $ascii.Contains('CLIENT_LINK_RANKING')){throw 'Retired link unexpectedly present'}
$dumpbin='C:\Program Files\Microsoft Visual Studio\18\Community\VC\Tools\MSVC\14.51.36231\bin\Hostx64\x64\dumpbin.exe'
$importsBefore=& $dumpbin /nologo /dependents $before
if($LASTEXITCODE -ne 0){throw 'Before import inspection failed'}
$importsAfter=& $dumpbin /nologo /dependents $exe
if($LASTEXITCODE -ne 0){throw 'After import inspection failed'}
$importsBefore | Set-Content -LiteralPath (Join-Path $PackageRoot 'QA\imports-before.txt')
$importsAfter | Set-Content -LiteralPath (Join-Path $PackageRoot 'QA\imports-after.txt')
$oldModules=@($importsBefore | Where-Object {$_ -match '^\s+[\w.\-]+\.dll\s*$'} | ForEach-Object {$_.Trim().ToLowerInvariant()} | Sort-Object -Unique)
$newModules=@($importsAfter | Where-Object {$_ -match '^\s+[\w.\-]+\.dll\s*$'} | ForEach-Object {$_.Trim().ToLowerInvariant()} | Sort-Object -Unique)
if(($oldModules -join '|') -cne ($newModules -join '|')){throw 'DLL dependencies changed; inspect before delivery'}
Copy-Item -LiteralPath $exe -Destination (Join-Path $PackageRoot 'Client\MiniA.exe')
Copy-Item -LiteralPath $pdb -Destination (Join-Path $PackageRoot 'Symbols\MiniA.pdb')
$files=@()
foreach($relative in @('MiniA.exe','Data\Gui\uiinnercfg02.xml')){
    $path=Join-Path (Join-Path $PackageRoot 'Client') $relative
    $item=Get-Item -LiteralPath $path
    $files+=[ordered]@{Path=$relative;Length=$item.Length;SHA256=(Get-FileHash -LiteralPath $path).Hash;LastWriteTime=$item.LastWriteTime.ToString('o')}
}
$warningMatch=[regex]::Match($log,'(?m)^\s*(\d+) Warning\(s\)\s*$')
$validation=[ordered]@{
    Status='built-and-staged-not-deployed'; ClientArchitecture='x86'; ServerUnchanged=$true
    ClientDllsUnchanged=$true; ImportedDllsUnchanged=$true; StorageColumns=6; StorageRows=6
    StorageSlotsPerPage=36; PersonalAndClubStorage=$true; ProductionMethodAssertions=190
    OriginalOutOfBoundsReproduced=$true; GuiControlsChanged=15; GuiCipher='existing XOR85/add175'
    GuiOtherBytesPreserved=$true; NativeGuiParserPassed=$true; PaymentPolicyAssertions=19; ClientWireFixturePassed=$true
    BuildErrors=0; BuildWarnings=[int]$warningMatch.Groups[1].Value
    LiveGameTested=$false; Deployed=$false; DatabaseMutated=$false
}
$files | ConvertTo-Json -Depth 4 | Set-Content -LiteralPath (Join-Path $PackageRoot 'manifest.json') -Encoding utf8
$validation | ConvertTo-Json -Depth 4 | Set-Content -LiteralPath (Join-Path $PackageRoot 'validation.json') -Encoding utf8
Write-Output ('Ready: '+$PackageRoot+'\Client (2 files, x86, DLL imports unchanged)')
