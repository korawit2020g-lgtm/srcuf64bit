param([string]$Stage='D:\srcuf\_Package\OfflinePlayer-P2-ClientUI-20261021-03')
$ErrorActionPreference='Stop'
$taskRoot=Split-Path -Parent $PSScriptRoot
$taskOriginal=Join-Path $taskRoot '_Package\OfflinePlayer-P2-20261020-01'
if((Get-FileHash -LiteralPath ($taskOriginal+'.zip')).Hash -ne '9DAB9D995A0071040E4CCA71027A6AF59603FC73E70CECD1D1469F566E0EDB9E'){throw 'Original P2 archive differs'}
foreach($file in (Get-Content -LiteralPath "$Stage\QA\protected-before.json" -Raw | ConvertFrom-Json)){
 if((Get-FileHash -LiteralPath $file.Path).Hash -ne $file.Hash){throw "Protected original modified: $($file.Path)"}
}
$testLog=[IO.File]::ReadAllText("$Stage\QA\ClientStart-tests\results.log")
if(-not $testLog.Contains('PASS (447 checks), pointer=4') -or -not $testLog.Contains('PASS (447 checks), pointer=8')){throw 'Actual-source architecture regression results missing'}
$reference=Get-Content -LiteralPath "$taskOriginal\QA\final-validation.json" -Raw | ConvertFrom-Json
$contracts=@($reference.Sources | Where-Object {$_.Path.EndsWith('OfflinePlayerMessages.h') -or $_.Path.EndsWith('OfflinePlayerAgentRuntime.inl') -or $_.Path.EndsWith('OfflinePlayerFieldRuntime.inl')})
if($contracts.Count -lt 3){throw 'Original protocol/server contracts unavailable'}
foreach($contract in $contracts){if((Get-FileHash -LiteralPath $contract.Path).Hash -ne $contract.Hash){throw 'Protocol/server contract drift'}}
$rootCommand=[IO.File]::ReadAllText('D:\srcuf\Lib_Client\dxincommand.cpp')
$mirrorCommand=[IO.File]::ReadAllText('D:\srcuf64bit\Lib_Client\dxincommand.cpp')
$rootUi=[IO.File]::ReadAllText('D:\srcuf\Lib_ClientUI\Interface\AutoBotWindow\AutoBotWindow.cpp')
$mirrorUi=[IO.File]::ReadAllText('D:\srcuf64bit\Lib_ClientUI\Interface\AutoBotWindow\AutoBotWindow.cpp')
$rootModal=[IO.File]::ReadAllText('D:\srcuf\Lib_ClientUI\Interface\InnerInterfaceModalMsg.cpp',[Text.Encoding]::Default)
$mirrorModal=[IO.File]::ReadAllText('D:\srcuf64bit\Lib_ClientUI\Interface\InnerInterfaceModalMsg.cpp',[Text.Encoding]::Default)
$rootCaller=[IO.File]::ReadAllText('D:\srcuf\Lib_ClientUI\Interface\ModalCallerID.h')
$mirrorCaller=[IO.File]::ReadAllText('D:\srcuf64bit\Lib_ClientUI\Interface\ModalCallerID.h')
$rootStage=[IO.File]::ReadAllText('D:\srcuf\Lib_Client\DxGlobalStage.cpp')
$mirrorStage=[IO.File]::ReadAllText('D:\srcuf64bit\Lib_Client\DxGlobalStage.cpp')
if($rootCommand -cne $mirrorCommand -or $rootUi -cne $mirrorUi -or $rootModal -cne $mirrorModal -or
 $rootCaller -cne $mirrorCaller -or $rootStage -cne $mirrorStage){throw 'Source mirrors differ'}
foreach($required in @('NETSENDTOFIELD(&request)','RequestOfflinePlayer ( DWORD mode )')){if(-not $rootCommand.Contains($required)){throw "Request flow missing: $required"}}
if($rootCommand.Contains('ConfirmOfflineExit(') -or $rootStage.Contains('Confirm Offline Mode')){throw 'Native confirmation remains'}
if($rootCommand.Contains('NETSEND(&request)')){throw 'Offline request still routes to Agent'}
foreach($required in @('"Offline Bot"','"Offline AFK"','AUTOBOT_OFFLINE_BOT','AUTOBOT_OFFLINE_AFK','DoModal(strQuestion, MODAL_QUESTION, OKCANCEL')){if(-not $rootUi.Contains($required)){throw "UI flow missing: $required"}}
foreach($required in @('case MODAL_OFFLINE_BOT:','case MODAL_OFFLINE_AFK:','dwMsg & UIMSG_MODAL_OK','RequestOfflinePlayer(mode)','BeginOfflineExitWait()')){if(-not $rootModal.Contains($required)){throw "Modal callback missing: $required"}}
foreach($required in @('MODAL_OFFLINE_BOT','MODAL_OFFLINE_AFK')){if(-not $rootCaller.Contains($required)){throw "Modal caller missing: $required"}}
foreach($required in @('::ShowWindow(m_hWnd,SW_HIDE)','m_NetClient.IsOnline()!=TRUE','DWORD(GetTickCount()-m_dwOfflineExitStarted)>=60000','::ShowWindow(m_hWnd,SW_SHOW)')){if(-not $rootStage.Contains($required)){throw "Exit wait flow missing: $required"}}
foreach($logName in @('x86-compile-dxincommand.log','x86-compile-DxGlobalStage.log','x86-compile-AutoBotWindow.log','x86-compile-InnerInterfaceModalMsg.log','x86-GameClient-link.log')){
 $log=[IO.File]::ReadAllText((Join-Path "$Stage\QA" $logName))
 if(-not $log.Contains('0 Error(s)') -or -not $log.Contains('Build succeeded.')){throw "Passing build log missing: $logName"}
}
$product="$Stage\Win32\Build\MiniA\MiniA.exe"
$bytes=[IO.File]::ReadAllBytes($product);$pe=[BitConverter]::ToInt32($bytes,0x3c)
if([BitConverter]::ToUInt16($bytes,$pe+4) -ne 0x14c){throw 'Expected Win32 MiniA'}
$strings=[Text.Encoding]::ASCII.GetString($bytes)
foreach($text in @('Offline Bot','Offline AFK','Offline request timed out.')){if(-not $strings.Contains($text)){throw "Product string missing: $text"}}
if($strings.Contains('Confirm Offline Mode')){throw 'Native confirmation string remains in product'}
$export=Join-Path $Stage 'Export'
if((Test-Path -LiteralPath $export) -or (Test-Path -LiteralPath ($Stage+'.zip'))){throw 'Export or archive exists; use a new version'}
New-Item -ItemType Directory -Path "$export\Client","$export\QA" | Out-Null
Copy-Item -LiteralPath $product -Destination "$export\Client\MiniA.exe"
foreach($name in @('README-TH.txt','QA-SUMMARY.txt')){Copy-Item -LiteralPath (Join-Path $Stage $name) -Destination $export}
Copy-Item -LiteralPath "$Stage\QA\ClientStart-tests\results.log" -Destination "$export\QA\ClientStart-tests.log"
foreach($logName in @('x86-compile-dxincommand.log','x86-compile-DxGlobalStage.log','x86-compile-AutoBotWindow.log','x86-compile-InnerInterfaceModalMsg.log','x86-GameClient-link.log')){Copy-Item -LiteralPath (Join-Path "$Stage\QA" $logName) -Destination "$export\QA"}
Add-Type -TypeDefinition @'
using System.IO;
public static class OfflineUiPackageCrc {
 public static uint Read(string path) { uint[] table=new uint[256];
  for(uint i=0;i<256;i++){uint v=i;for(int b=0;b<8;b++)v=(v&1)!=0?0xEDB88320u^(v>>1):v>>1;table[i]=v;}
  uint crc=0xFFFFFFFFu;byte[] bytes=new byte[65536];
  using(FileStream f=File.OpenRead(path)){int n;while((n=f.Read(bytes,0,bytes.Length))>0)for(int i=0;i<n;i++)crc=table[(crc^bytes[i])&255]^(crc>>8);}
  return crc^0xFFFFFFFFu;
 }
}
'@
$crc=[OfflineUiPackageCrc]::Read("$export\Client\MiniA.exe")
@('CRC32 of exact Client/MiniA.exe in this package (standard/zlib).',('client_exe_crc 0x{0:X8}' -f $crc),'Update the existing configured value only if CRC verification is enabled. Do not disable verification.','No cfg was modified by Codex.') | Set-Content -LiteralPath "$export\CLIENT-CRC.txt" -Encoding ASCII
$sources=@('D:\srcuf\Lib_Client\dxincommand.cpp','D:\srcuf\Lib_Client\dxincommand.h','D:\srcuf\Lib_Client\DxGlobalStage.cpp','D:\srcuf\Lib_Client\DxGlobalStage.h','D:\srcuf\Lib_ClientUI\Interface\AutoBotWindow\AutoBotWindow.cpp','D:\srcuf\Lib_ClientUI\Interface\AutoBotWindow\AutoBotWindow.h','D:\srcuf\Lib_ClientUI\Interface\InnerInterfaceModalMsg.cpp','D:\srcuf\Lib_ClientUI\Interface\ModalCallerID.h','D:\srcuf\Tests\OfflinePlayerClientStartTests.cpp','D:\srcuf\Tools\TestOfflinePlayerClientStart.ps1')
@($sources | ForEach-Object {[pscustomobject]@{Path=$_;SHA256=(Get-FileHash -LiteralPath $_).Hash}}) | ConvertTo-Json -Depth 4 | Set-Content -LiteralPath "$export\QA\Source-SHA256.json" -Encoding UTF8
$manifest=@(Get-ChildItem -LiteralPath $export -Recurse -File | Sort-Object FullName | ForEach-Object {[pscustomobject]@{Path=$_.FullName.Substring($export.Length+1);Length=$_.Length;SHA256=(Get-FileHash -LiteralPath $_.FullName).Hash}})
$manifest | ConvertTo-Json -Depth 4 | Set-Content -LiteralPath "$export\SHA256.json" -Encoding UTF8
Add-Type -AssemblyName System.IO.Compression.FileSystem
[IO.Compression.ZipFile]::CreateFromDirectory($export,($Stage+'.zip'),[IO.Compression.CompressionLevel]::Optimal,$false)
$zip=[IO.Compression.ZipFile]::OpenRead($Stage+'.zip')
try{
 if($zip.Entries.Count -ne $manifest.Count+1){throw 'Archive entry count mismatch'}
 foreach($file in $manifest){$entry=$zip.GetEntry($file.Path.Replace('\','/'));if(-not $entry){throw 'Archive entry missing'};$stream=$entry.Open();$sha=[Security.Cryptography.SHA256]::Create();try{$hash=[BitConverter]::ToString($sha.ComputeHash($stream)).Replace('-','')}finally{$stream.Dispose();$sha.Dispose()};if($hash -ne $file.SHA256 -or $entry.Length -ne $file.Length){throw 'Archive entry hash/length mismatch'}}
}finally{$zip.Dispose()}
Get-FileHash -LiteralPath ($Stage+'.zip')
'client_exe_crc 0x{0:X8}' -f $crc
'Verified MiniA-only UI package; original P2 server/protocol/database unchanged. No deployment or live-game test.'
