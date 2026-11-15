param([string]$Stage='D:\srcuf\_Package\OfflinePlayer-P2-ClientStart-20261021-01')
$ErrorActionPreference='Stop'
$taskSource='D:\srcuf64bit'
$taskBaseline='D:\srcuf\_Package\OfflinePlayer-P2-20261020-01\Win32'
$taskMSBuild='C:\Program Files\Microsoft Visual Studio\18\Community\MSBuild\Current\Bin\MSBuild.exe'
$taskVC='C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvarsall.bat'
$taskStage=[IO.Path]::GetFullPath($Stage).TrimEnd('\')
if([IO.Path]::GetDirectoryName($taskStage) -ne 'D:\srcuf\_Package' -or
 -not [IO.Path]::GetFileName($taskStage).StartsWith('OfflinePlayer-P2-ClientStart-') -or
 -not (Test-Path -LiteralPath "$taskStage\QA\root-before-files.json")){throw 'Use a new backed-up client-start stage'}
$taskOutput=Join-Path $taskStage 'Win32'
$taskProtected=@(Get-ChildItem -LiteralPath "$taskBaseline\Build" -Recurse -File |
 Where-Object {$_.Extension -in '.exe','.dll','.lib'} | ForEach-Object {
 [pscustomobject]@{Path=$_.FullName;Hash=(Get-FileHash -LiteralPath $_.FullName).Hash}})
$taskProtected | ConvertTo-Json -Depth 4 | Set-Content -LiteralPath "$taskStage\QA\protected-before.json" -Encoding UTF8
if(Test-Path -LiteralPath "$taskOutput\Build\MiniA\MiniA.exe"){throw 'Client build already exists; use a new stage'}
& robocopy "$taskBaseline\Build" "$taskOutput\Build" /E /COPY:DAT /R:1 /W:1 /NFL /NDL /NJH /NJS /NP
if($LASTEXITCODE -ge 8){throw 'Isolated full P2 Win32 baseline copy failed'}
$taskPreviousCL=$env:_CL_
try{
 $env:_CL_='/Gm-'
 $taskCommon=@('/p:Configuration=Release','/p:Platform=Win32',"/p:SolutionDir=$taskSource\",
  '/p:BuildProjectReferences=false',"/p:RanLifeOutputRoot=$taskOutput",
  "/p:ForceImportAfterCppTargets=$PSScriptRoot\OfflinePlayerBuild.targets",'/p:PostBuildEventUseInBuild=false',
  '/v:quiet','/nologo','/clp:ErrorsOnly;Summary')
 $taskArgs=$taskCommon+@('/t:ClCompile','/p:SelectedFiles=dxincommand.cpp','/p:SelectedFilesBuildPCH=false',
  "/flp:LogFile=$taskStage\QA\x86-compile-dxincommand.log;Verbosity=normal")
 & $taskMSBuild "$taskSource\Lib_Client\Lib_Client.vcxproj" @taskArgs
 if($LASTEXITCODE -ne 0){throw 'Full dxincommand TU compile failed'}
 $taskList='call "{0}" x86 >nul && lib.exe /nologo /LIST "{1}\Build\Lib_Client\Lib_Client.lib"' -f $taskVC,$taskBaseline
 $taskMembers=@(& cmd /d /s /c $taskList)
 if($LASTEXITCODE -ne 0){throw 'Baseline archive member inspection failed'}
 $taskNames=@($taskMembers | Where-Object {$_ -match '\.obj$'} | ForEach-Object {[IO.Path]::GetFileName($_.Trim())})
 $taskObjects=@(Get-ChildItem -LiteralPath "$taskOutput\Build\Lib_Client\obj" -File -Filter '*.obj')
 if($taskNames.Count -ne $taskObjects.Count){throw 'Full Lib_Client archive member count differs'}
 foreach($taskName in $taskNames){if(-not (Test-Path -LiteralPath "$taskOutput\Build\Lib_Client\obj\$taskName")){throw "Missing archive member: $taskName"}}
 $taskResponse=Join-Path $taskStage 'QA\x86-Lib_Client-objects.rsp'
 [IO.File]::WriteAllLines($taskResponse,[string[]]@($taskObjects | ForEach-Object {'"'+$_.FullName+'"'}),[Text.Encoding]::Unicode)
 $taskArchive='call "{0}" x86 >nul && lib.exe /nologo /OUT:"{1}\Build\Lib_Client\Lib_Client.lib" @"{2}"' -f $taskVC,$taskOutput,$taskResponse
 & cmd /d /s /c $taskArchive
 if($LASTEXITCODE -ne 0){throw 'Full Lib_Client archive rebuild failed'}
 $taskArgs=$taskCommon+@('/t:Build',"/flp:LogFile=$taskStage\QA\x86-GameClient-link.log;Verbosity=normal")
 & $taskMSBuild "$taskSource\GameClient\GameClient.vcxproj" @taskArgs
 if($LASTEXITCODE -ne 0){throw 'MiniA consumer link failed'}
}finally{
 $env:_CL_=$taskPreviousCL
 foreach($taskFile in $taskProtected){if((Get-FileHash -LiteralPath $taskFile.Path).Hash -ne $taskFile.Hash){throw "Original modified: $($taskFile.Path)"}}
}
'MiniA Win32 client-start hotfix full TU/archive/link PASS. No SQL/server deployment or live-game test.'
