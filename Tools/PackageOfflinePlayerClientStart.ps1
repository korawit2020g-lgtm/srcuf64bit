param([string]$Stage='D:\srcuf\_Package\OfflinePlayer-P2-ClientStart-20261021-01')
$ErrorActionPreference='Stop'
$taskRoot=Split-Path -Parent $PSScriptRoot
$taskOriginal=Join-Path $taskRoot '_Package\OfflinePlayer-P2-20261020-01'
if((Get-FileHash -LiteralPath ($taskOriginal+'.zip')).Hash -ne '9DAB9D995A0071040E4CCA71027A6AF59603FC73E70CECD1D1469F566E0EDB9E'){throw 'Original P2 archive differs'}
foreach($taskFile in (Get-Content -LiteralPath "$Stage\QA\protected-before.json" -Raw | ConvertFrom-Json)){
 if((Get-FileHash -LiteralPath $taskFile.Path).Hash -ne $taskFile.Hash){throw "Protected original modified: $($taskFile.Path)"}
}
$taskTestLog=[IO.File]::ReadAllText("$Stage\QA\ClientStart-tests\results.log")
if(-not $taskTestLog.Contains('PASS (445 checks), pointer=4') -or -not $taskTestLog.Contains('PASS (445 checks), pointer=8')){throw 'Actual-source architecture regression results missing'}
$taskReference=Get-Content -LiteralPath "$taskOriginal\QA\final-validation.json" -Raw | ConvertFrom-Json
$taskContracts=@($taskReference.Sources | Where-Object {$_.Path.EndsWith('OfflinePlayerMessages.h') -or $_.Path.EndsWith('OfflinePlayerAgentRuntime.inl') -or $_.Path.EndsWith('OfflinePlayerFieldRuntime.inl')})
if($taskContracts.Count -lt 3){throw 'Original protocol/server contracts unavailable'}
foreach($taskContract in $taskContracts){if((Get-FileHash -LiteralPath $taskContract.Path).Hash -ne $taskContract.Hash){throw 'Protocol/server contract drift'}}
foreach($taskLogName in @('x86-compile-dxincommand.log','x86-GameClient-link.log')){
 $taskLog=[IO.File]::ReadAllText((Join-Path "$Stage\QA" $taskLogName))
 if(-not $taskLog.Contains('0 Error(s)') -or -not $taskLog.Contains('Build succeeded.')){throw "Passing full build log missing: $taskLogName"}
}
$taskProduct="$Stage\Win32\Build\MiniA\MiniA.exe"
$taskBytes=[IO.File]::ReadAllBytes($taskProduct)
$taskPe=[BitConverter]::ToInt32($taskBytes,0x3c)
if([BitConverter]::ToUInt16($taskBytes,$taskPe+4) -ne 0x14c){throw 'Expected Win32 MiniA'}
$taskStrings=[Text.Encoding]::ASCII.GetString($taskBytes)
foreach($taskText in @('Offline Bot: not running; start Bot and wait for server approval.',
 'Offline Bot: disable Q-Box pickup (select None).','Offline Bot: disable Follow first.',
 'Offline Bot: disable Macro first.','Offline Bot: disable scheduled Hotkeys first.','Offline Bot: stop AutoQuest first.')){
 if(-not $taskStrings.Contains($taskText)){throw "New dispatcher not in product: $taskText"}
}
if($taskStrings.Contains('Offline Bot: start Bot; disable pickup/follow/macro/hotkeys/quest first.')){throw 'Old stale-flag dispatcher remains in executable'}
$taskExport=Join-Path $Stage 'Export'
if((Test-Path -LiteralPath $taskExport) -or (Test-Path -LiteralPath ($Stage+'.zip'))){throw 'Export or archive exists; use a new version'}
New-Item -ItemType Directory -Path "$taskExport\Client","$taskExport\QA" | Out-Null
Copy-Item -LiteralPath $taskProduct -Destination "$taskExport\Client\MiniA.exe"
foreach($taskName in @('README-TH.txt','QA-SUMMARY.txt')){Copy-Item -LiteralPath (Join-Path $Stage $taskName) -Destination $taskExport}
Copy-Item -LiteralPath "$Stage\QA\ClientStart-tests\results.log" -Destination "$taskExport\QA\ClientStart-tests.log"
foreach($taskLogName in @('x86-compile-dxincommand.log','x86-GameClient-link.log')){
 Copy-Item -LiteralPath (Join-Path "$Stage\QA" $taskLogName) -Destination "$taskExport\QA"
}
Add-Type -TypeDefinition @'
using System.IO;
public static class ClientStartPackageCrc {
 public static uint Read(string path) {
  uint[] table=new uint[256];
  for(uint i=0;i<256;i++){uint v=i;for(int b=0;b<8;b++)v=(v&1)!=0?0xEDB88320u^(v>>1):v>>1;table[i]=v;}
  uint crc=0xFFFFFFFFu;byte[] bytes=new byte[65536];
  using(FileStream f=File.OpenRead(path)){int n;while((n=f.Read(bytes,0,bytes.Length))>0)
   for(int i=0;i<n;i++)crc=table[(crc^bytes[i])&255]^(crc>>8);}
  return crc^0xFFFFFFFFu;
 }
}
'@
$taskCrc=[ClientStartPackageCrc]::Read("$taskExport\Client\MiniA.exe")
@('CRC32 of exact Client/MiniA.exe in this package (standard/zlib).',('client_exe_crc 0x{0:X8}' -f $taskCrc),
 'Update the existing configured value only if CRC verification is enabled. Do not disable verification.',
 'No cfg was modified by Codex.') | Set-Content -LiteralPath "$taskExport\CLIENT-CRC.txt" -Encoding ASCII
$taskSources=@('D:\srcuf\Lib_Client\dxincommand.cpp','D:\srcuf64bit\Lib_Client\dxincommand.cpp',
 'D:\srcuf\Lib_Client\G-Logic\GLCharactorReq.cpp','D:\srcuf64bit\Lib_Client\G-Logic\GLCharactorReq.cpp',
 'D:\srcuf\Tests\OfflinePlayerClientStartTests.cpp','D:\srcuf\Tools\TestOfflinePlayerClientStart.ps1')
@($taskSources | ForEach-Object {[pscustomobject]@{Path=$_;SHA256=(Get-FileHash -LiteralPath $_).Hash}}) |
 ConvertTo-Json -Depth 4 | Set-Content -LiteralPath "$taskExport\QA\Source-SHA256.json" -Encoding UTF8
$taskManifest=@(Get-ChildItem -LiteralPath $taskExport -Recurse -File | Sort-Object FullName | ForEach-Object {
 [pscustomobject]@{Path=$_.FullName.Substring($taskExport.Length+1);Length=$_.Length;SHA256=(Get-FileHash -LiteralPath $_.FullName).Hash}
})
$taskManifest | ConvertTo-Json -Depth 4 | Set-Content -LiteralPath "$taskExport\SHA256.json" -Encoding UTF8
Add-Type -AssemblyName System.IO.Compression.FileSystem
[IO.Compression.ZipFile]::CreateFromDirectory($taskExport,($Stage+'.zip'),[IO.Compression.CompressionLevel]::Optimal,$false)
$taskZip=[IO.Compression.ZipFile]::OpenRead($Stage+'.zip')
try{
 if($taskZip.Entries.Count -ne $taskManifest.Count+1){throw 'Archive entry count mismatch'}
 foreach($taskFile in $taskManifest){
  $taskEntry=$taskZip.GetEntry($taskFile.Path.Replace('\','/'));if(-not $taskEntry){throw 'Archive entry missing'}
  $taskStream=$taskEntry.Open();$taskSha=[Security.Cryptography.SHA256]::Create()
  try{$taskHash=[BitConverter]::ToString($taskSha.ComputeHash($taskStream)).Replace('-','')}finally{$taskStream.Dispose();$taskSha.Dispose()}
  if($taskHash -ne $taskFile.SHA256 -or $taskEntry.Length -ne $taskFile.Length){throw 'Archive entry hash/length mismatch'}
 }
}finally{$taskZip.Dispose()}
Get-FileHash -LiteralPath ($Stage+'.zip')
'client_exe_crc 0x{0:X8}' -f $taskCrc
'Verified MiniA-only package; original P2 products/protocol/server contracts unchanged. No deployment or live-game test.'
