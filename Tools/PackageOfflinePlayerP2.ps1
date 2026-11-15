param([string]$Stage='D:\srcuf\_Package\OfflinePlayer-P2-20261020-01')
$ErrorActionPreference='Stop'
$taskStage=[IO.Path]::GetFullPath($Stage).TrimEnd('\')
if([IO.Path]::GetDirectoryName($taskStage) -ne 'D:\srcuf\_Package' -or
    !(Test-Path -LiteralPath "$taskStage\QA\final-validation.json")){throw 'Final validated P2 stage required'}
$taskValidation=Get-Content -LiteralPath "$taskStage\QA\final-validation.json" -Raw | ConvertFrom-Json
if(!$taskValidation.ServerBuild -or !$taskValidation.ClientBuild -or !$taskValidation.MockTests){throw 'Build and test validation missing'}
foreach($taskSource in $taskValidation.Sources){
    if((Get-FileHash -LiteralPath $taskSource.Path).Hash -ne $taskSource.Hash){throw "Source drift after validation: $($taskSource.Path)"}
}
$taskExport=Join-Path $taskStage 'Export'
if(Test-Path -LiteralPath $taskExport){throw 'Do not overwrite an existing Export; use a new versioned stage'}
foreach($taskDir in @('Client','Server','SQL\RanUser','QA')){
    New-Item -ItemType Directory -Path (Join-Path $taskExport $taskDir) -Force | Out-Null
}
$taskProducts=@{
    'Win32\Build\MiniA\MiniA.exe'='Client\MiniA.exe'
    'Build\ServerAgent\ServerAgent.exe'='Server\ServerAgent_1.exe'
    'Build\ServerField\ServerField.exe'='Server\ServerField_1.exe'
}
foreach($taskProduct in $taskProducts.GetEnumerator()){
    Copy-Item -LiteralPath (Join-Path $taskStage $taskProduct.Key) -Destination (Join-Path $taskExport $taskProduct.Value)
}
$taskSql=@{
    'Preflight-P2-ReadOnly.sql'='00-Preflight-P2-ReadOnly.sql'
    'Create-ReconnectAuthProof.sql'='01-Create-ReconnectAuthProof.sql'
    'Migration-P2-AccountSessions.sql'='02-Migration-P2-AccountSessions.sql'
    'Migration-P2-BotDebit.sql'='03-Migration-P2-BotDebit.sql'
    'Audit-ReconnectAuth-ReadOnly.sql'='04-Audit-ReconnectAuth-ReadOnly.sql'
    'Audit-P2-ReadOnly.sql'='05-Audit-P2-ReadOnly.sql'
}
foreach($taskFile in $taskSql.GetEnumerator()){
    Copy-Item -LiteralPath (Join-Path 'D:\srcuf\Database\OfflinePlayer' $taskFile.Key) -Destination (Join-Path "$taskExport\SQL\RanUser" $taskFile.Value)
}
foreach($taskFile in @('README-TH.txt','TEST-ON-SERVER.txt','QA-SUMMARY.txt')){
    Copy-Item -LiteralPath (Join-Path $taskStage $taskFile) -Destination (Join-Path $taskExport $taskFile)
}
Copy-Item -LiteralPath "$taskStage\QA\final-validation.json" -Destination "$taskExport\QA\final-validation.json"
Get-ChildItem -LiteralPath "$taskStage\QA" -File -Filter 'Test*.log' | ForEach-Object {
    Copy-Item -LiteralPath $_.FullName -Destination (Join-Path "$taskExport\QA" $_.Name)
}
Add-Type -TypeDefinition @'
using System;
using System.IO;
public static class OfflinePackageCrc {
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
$taskCrc=[OfflinePackageCrc]::Read("$taskExport\Client\MiniA.exe")
@('CRC32 for the exact MiniA.exe in this package (standard/zlib).',
    ('client_exe_crc 0x{0:X8}' -f $taskCrc),
    'If CRC checking is enabled, update the existing configured value; do not disable the check.',
    'No cfg file was changed by Codex.') | Set-Content -LiteralPath "$taskExport\CLIENT-CRC.txt" -Encoding ascii
$taskManifest=@(Get-ChildItem -LiteralPath $taskExport -Recurse -File | Sort-Object FullName | ForEach-Object {
    [pscustomobject]@{File=$_.FullName.Substring($taskExport.Length+1);Bytes=$_.Length;SHA256=(Get-FileHash -LiteralPath $_.FullName).Hash}
})
$taskManifest | ConvertTo-Json -Depth 4 | Set-Content -LiteralPath "$taskExport\SHA256.json" -Encoding utf8
foreach($taskFile in $taskManifest){
    if((Get-FileHash -LiteralPath (Join-Path $taskExport $taskFile.File)).Hash -ne $taskFile.SHA256){throw 'Export hash mismatch'}
}
$taskZip=$taskStage+'.zip'
if(Test-Path -LiteralPath $taskZip){throw 'Do not overwrite an earlier package zip'}
Add-Type -AssemblyName System.IO.Compression.FileSystem
[IO.Compression.ZipFile]::CreateFromDirectory($taskExport,$taskZip,[IO.Compression.CompressionLevel]::Optimal,$false)
$taskArchive=[IO.Compression.ZipFile]::OpenRead($taskZip)
try{
    if($taskArchive.Entries.Count -ne $taskManifest.Count+1){throw 'ZIP entry count mismatch'}
    foreach($taskFile in $taskManifest){
        $taskEntry=$taskArchive.GetEntry($taskFile.File.Replace('\','/'))
        if(!$taskEntry){throw "ZIP missing entry $($taskFile.File)"}
        $taskStream=$taskEntry.Open();$taskSha=[Security.Cryptography.SHA256]::Create()
        try{$taskHash=[BitConverter]::ToString($taskSha.ComputeHash($taskStream)).Replace('-','')}
        finally{$taskSha.Dispose();$taskStream.Dispose()}
        if($taskHash -ne $taskFile.SHA256){throw "ZIP content hash mismatch $($taskFile.File)"}
    }
}finally{$taskArchive.Dispose()}
Get-FileHash -LiteralPath $taskZip
'Prepared package verified. No server deployment, SQL execution or live-game test performed.'
