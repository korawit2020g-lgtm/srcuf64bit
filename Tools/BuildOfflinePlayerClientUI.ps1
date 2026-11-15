param([string]$Stage='D:\srcuf\_Package\OfflinePlayer-P2-ClientUI-20261021-03')
$ErrorActionPreference='Stop'
$taskSource='D:\srcuf64bit'
$taskBaseline='D:\srcuf\_Package\OfflinePlayer-P2-20261020-01\Win32'
$taskMSBuild='C:\Program Files\Microsoft Visual Studio\18\Community\MSBuild\Current\Bin\MSBuild.exe'
$taskVC='C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvarsall.bat'
$taskStage=[IO.Path]::GetFullPath($Stage).TrimEnd('\')
if([IO.Path]::GetDirectoryName($taskStage) -ne 'D:\srcuf\_Package' -or
 -not [IO.Path]::GetFileName($taskStage).StartsWith('OfflinePlayer-P2-ClientUI-') -or
 -not (Test-Path -LiteralPath "$taskStage\Before")){throw 'Use a new backed-up client UI stage'}
$taskOutput=Join-Path $taskStage 'Win32'
$taskProtected=@(Get-ChildItem -LiteralPath "$taskBaseline\Build" -Recurse -File |
 Where-Object {$_.Extension -in '.exe','.dll','.lib'} | ForEach-Object {
 [pscustomobject]@{Path=$_.FullName;Hash=(Get-FileHash -LiteralPath $_.FullName).Hash}})
$taskProtected | ConvertTo-Json -Depth 4 | Set-Content -LiteralPath "$taskStage\QA\protected-before.json" -Encoding UTF8
if(Test-Path -LiteralPath "$taskOutput\Build\MiniA\MiniA.exe"){throw 'Client build already exists; use a new stage'}
& robocopy "$taskBaseline\Build" "$taskOutput\Build" /E /COPY:DAT /R:1 /W:1 /NFL /NDL /NJH /NJS /NP
if($LASTEXITCODE -ge 8){throw 'Isolated full P2 Win32 baseline copy failed'}
function Rebuild-TaskArchive([string]$project,[string]$name){
 $list='call "{0}" x86 >nul && lib.exe /nologo /LIST "{1}\Build\{2}\{2}.lib"' -f $taskVC,$taskBaseline,$name
 $members=@(& cmd /d /s /c $list)
 if($LASTEXITCODE -ne 0){throw "$name baseline archive inspection failed"}
 $names=@($members | Where-Object {$_ -match '\.obj$'} | ForEach-Object {[IO.Path]::GetFileName($_.Trim())})
 $objects=@(Get-ChildItem -LiteralPath "$taskOutput\Build\$name\obj" -File -Filter '*.obj')
 if($names.Count -ne $objects.Count){throw "$name archive member count differs"}
 foreach($member in $names){if(-not (Test-Path -LiteralPath "$taskOutput\Build\$name\obj\$member")){throw "$name missing archive member: $member"}}
 $response=Join-Path $taskStage "QA\x86-$name-objects.rsp"
 [IO.File]::WriteAllLines($response,[string[]]@($objects | ForEach-Object {'"'+$_.FullName+'"'}),[Text.Encoding]::Unicode)
 $archive='call "{0}" x86 >nul && lib.exe /nologo /OUT:"{1}\Build\{2}\{2}.lib" @"{3}"' -f $taskVC,$taskOutput,$name,$response
 & cmd /d /s /c $archive
 if($LASTEXITCODE -ne 0){throw "$name archive rebuild failed"}
}
$taskPreviousCL=$env:_CL_
try{
 $env:_CL_='/Gm-'
 $taskCommon=@('/p:Configuration=Release','/p:Platform=Win32',"/p:SolutionDir=$taskSource\",
  '/p:BuildProjectReferences=false',"/p:RanLifeOutputRoot=$taskOutput",
  "/p:ForceImportAfterCppTargets=$PSScriptRoot\OfflinePlayerBuild.targets",'/p:PostBuildEventUseInBuild=false',
  '/v:quiet','/nologo','/clp:ErrorsOnly;Summary')
 foreach($source in @('dxincommand.cpp','DxGlobalStage.cpp')){
  $safe=[IO.Path]::GetFileNameWithoutExtension($source)
  $args=$taskCommon+@('/t:ClCompile',"/p:SelectedFiles=$source",'/p:SelectedFilesBuildPCH=false',
   "/flp:LogFile=$taskStage\QA\x86-compile-$safe.log;Verbosity=normal")
  & $taskMSBuild "$taskSource\Lib_Client\Lib_Client.vcxproj" @args
  if($LASTEXITCODE -ne 0){throw "$source full TU compile failed"}
 }
 Rebuild-TaskArchive "$taskSource\Lib_Client\Lib_Client.vcxproj" 'Lib_Client'
 foreach($source in @('Interface\AutoBotWindow\AutoBotWindow.cpp','Interface\InnerInterfaceModalMsg.cpp')){
  $safe=[IO.Path]::GetFileNameWithoutExtension($source)
  $args=$taskCommon+@('/t:ClCompile',"/p:SelectedFiles=$source",'/p:SelectedFilesBuildPCH=false',
   "/flp:LogFile=$taskStage\QA\x86-compile-$safe.log;Verbosity=normal")
  & $taskMSBuild "$taskSource\Lib_ClientUI\Lib_ClientUI.vcxproj" @args
  if($LASTEXITCODE -ne 0){throw "$source full TU compile failed"}
 }
 Rebuild-TaskArchive "$taskSource\Lib_ClientUI\Lib_ClientUI.vcxproj" 'Lib_ClientUI'
 $args=$taskCommon+@('/t:Build',"/flp:LogFile=$taskStage\QA\x86-GameClient-link.log;Verbosity=normal")
 & $taskMSBuild "$taskSource\GameClient\GameClient.vcxproj" @args
 if($LASTEXITCODE -ne 0){throw 'MiniA consumer link failed'}
}finally{
 $env:_CL_=$taskPreviousCL
 foreach($file in $taskProtected){if((Get-FileHash -LiteralPath $file.Path).Hash -ne $file.Hash){throw "Original modified: $($file.Path)"}}
}
'MiniA Win32 Offline UI full TU/archive/link PASS. No SQL/server deployment or live-game test.'
