param([string]$Stage='D:\srcuf\_Package\OfflinePlayer-P2-20261020-01',[switch]$Client,[switch]$CompileOnly,[string]$ResumeFrom='')
$ErrorActionPreference='Stop'
$taskSource='D:\srcuf64bit'
$taskBaseline='D:\srcuf\_Package\RanLife-Lifecycle-M512-20261020-01'
if($Client){
    $taskCandidates=@(Get-ChildItem -LiteralPath 'D:\srcuf\_Package' -Directory | ForEach-Object {
        $taskCandidate=Join-Path $_.FullName 'M5.9-ModeDispatch-20261020\Win32'
        if(Test-Path -LiteralPath "$taskCandidate\Build\MiniA\MiniA.exe"){$taskCandidate}
    })
    if($taskCandidates.Count -ne 1){throw 'Select the unique backed-up M5.9 Win32 client baseline'}
    $taskBaseline=$taskCandidates[0]
}
$taskPlatform=if($Client){'Win32'}else{'x64'}
$taskArch=if($Client){'x86'}else{'x64'}
$taskMSBuild='C:\Program Files\Microsoft Visual Studio\18\Community\MSBuild\Current\Bin\MSBuild.exe'
$taskVC='C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvarsall.bat'
$taskStage=[IO.Path]::GetFullPath($Stage).TrimEnd('\')
if([IO.Path]::GetDirectoryName($taskStage) -ne 'D:\srcuf\_Package' -or
    -not [IO.Path]::GetFileName($taskStage).StartsWith('OfflinePlayer-P2-') -or
    -not (Test-Path -LiteralPath "$taskStage\QA\root-before-files.json")){throw 'Use a versioned backed-up OfflinePlayer-P2 stage'}
$taskOutput=if($Client){"$taskStage\Win32"}else{$taskStage}
$taskSelected=@{
    Lib_Client=@('G-Logic\GLChar.cpp','G-Logic\GLCharMsg.cpp','G-Logic\GLCharSkillMsg.cpp','G-Logic\GLGaeaServer.cpp',
        'G-Logic\GLCrow.cpp','G-Logic\RanLife\RanLifeHuntField.cpp','G-Logic\RanLife\RanLifePopulationField.cpp',
        'G-Logic\RanLife\RanLifeIntegratedField.cpp','dxincommand.cpp')
    Lib_Network=@('s_CNetUser.cpp','s_CClientManager.cpp','s_CClientAgent.cpp','s_CClientField.cpp',
        's_CAgentServerThread.cpp','s_CFieldServerThread.cpp','s_CSMsgList.cpp','s_CDbAction.cpp',
        's_CAgentServer.cpp','s_CAgentServerMsg.cpp','s_CAgentServerMsgLogin.cpp','s_CDbActionUser.cpp',
        's_CFieldServer.cpp','s_CFieldServerMsg.cpp','s_COdbcGameChaCreate.cpp')
}
if($Client){
    # M5.9 was the latest Win32 product; carry ALL later P1 save/join ABI and
    # strict save-result implementations, not just the first unresolved symbol.
    $taskSelected.Lib_Client+=@('DbActionLogic.cpp','G-Logic\GLGaeaServerMsg.cpp',
        'G-Logic\GLAgentServer.cpp','G-Logic\GLAgentServerMsg.cpp')
    $taskSelected.Lib_Network+=@('s_COdbcGameChaSave.cpp','s_COdbcGameInven.cpp','s_COdbcSupervisor.cpp')
}
# Capture/verify every existing executable/library outside this isolated output.
$taskProtected=@(Get-ChildItem -LiteralPath "$taskBaseline\Build" -Recurse -File |
    Where-Object {$_.Extension -in '.exe','.dll','.lib'} | ForEach-Object {
        [pscustomobject]@{Path=$_.FullName;Hash=(Get-FileHash -LiteralPath $_.FullName).Hash}})
foreach($taskBin in @("$taskSource\_Bin\Release","$taskSource\_Bin\x64\Release")){
    if(Test-Path -LiteralPath $taskBin){$taskProtected+=@(Get-ChildItem -LiteralPath $taskBin -File |
        Where-Object {$_.Extension -in '.exe','.dll'} | ForEach-Object {
        [pscustomobject]@{Path=$_.FullName;Hash=(Get-FileHash -LiteralPath $_.FullName).Hash}})}
}
$taskProtected | ConvertTo-Json -Depth 4 | Set-Content -LiteralPath "$taskStage\QA\protected-$taskArch.json" -Encoding utf8
if(!(Test-Path -LiteralPath "$taskOutput\Build\Lib_Client\Lib_Client.lib")){
    & robocopy "$taskBaseline\Build" "$taskOutput\Build" /E /COPY:DAT /R:1 /W:1 /NFL /NDL /NJH /NJS /NP
    if($LASTEXITCODE -ge 8){throw 'Complete isolated baseline copy failed'}
}
$taskPreviousCL=$env:_CL_
try{
    $env:_CL_='/Gm-'
    $taskResuming=$ResumeFrom -eq ''
    $taskCommon=@('/p:Configuration=Release',"/p:Platform=$taskPlatform","/p:SolutionDir=$taskSource\",
        '/p:BuildProjectReferences=false',"/p:RanLifeOutputRoot=$taskOutput",
        "/p:ForceImportAfterCppTargets=$PSScriptRoot\OfflinePlayerBuild.targets",'/p:PostBuildEventUseInBuild=false',
        '/v:quiet','/nologo','/clp:ErrorsOnly;Summary')
    foreach($taskProject in @('Lib_Client','Lib_Network')){
        foreach($taskFile in $taskSelected[$taskProject]){
            if(!$taskResuming){
                if([IO.Path]::GetFileName($taskFile) -ne $ResumeFrom){continue}
                $taskResuming=$true
            }
            $taskLabel=[IO.Path]::GetFileNameWithoutExtension($taskFile)
            $taskArgs=$taskCommon+@('/t:ClCompile',"/p:SelectedFiles=$taskFile",'/p:SelectedFilesBuildPCH=false',
                "/flp:LogFile=$taskStage\QA\$taskArch-compile-$taskLabel.log;Verbosity=normal")
            & $taskMSBuild "$taskSource\$taskProject\$taskProject.vcxproj" @taskArgs
            if($LASTEXITCODE -ne 0){throw "Full TU compile failed: $taskArch $taskProject $taskFile"}
        }
        if($CompileOnly){continue}
        $taskList='call "{0}" {1} >nul && lib.exe /nologo /LIST "{2}\Build\{3}\{3}.lib"' -f $taskVC,$taskArch,$taskBaseline,$taskProject
        $taskMembers=@(& cmd /d /s /c $taskList)
        if($LASTEXITCODE -ne 0){throw 'Baseline archive inspect failed'}
        $taskNames=@($taskMembers | Where-Object {$_ -match '\.obj$'} | ForEach-Object {[IO.Path]::GetFileName($_.Trim())})
        $taskObjects=@(Get-ChildItem -LiteralPath "$taskOutput\Build\$taskProject\obj" -File -Filter '*.obj')
        if($taskNames.Count -ne $taskObjects.Count){throw "Archive object count mismatch: $taskProject"}
        foreach($taskName in $taskNames){if(!(Test-Path -LiteralPath "$taskOutput\Build\$taskProject\obj\$taskName")){throw "Missing original object $taskName"}}
        $taskResponse="$taskStage\QA\$taskArch-$taskProject-objects.rsp"
        [IO.File]::WriteAllLines($taskResponse,[string[]]@($taskObjects | ForEach-Object {'"'+$_.FullName+'"'}),[Text.Encoding]::Unicode)
        $taskArchive='call "{0}" {1} >nul && lib.exe /nologo /OUT:"{2}\Build\{3}\{3}.lib" @"{4}"' -f $taskVC,$taskArch,$taskOutput,$taskProject,$taskResponse
        & cmd /d /s /c $taskArchive
        if($LASTEXITCODE -ne 0){throw 'Full archive reconstruction failed'}
    }
    if(!$taskResuming){throw 'Resume translation unit not in selected set'}
    if(!$CompileOnly){
        $taskProjects=if($Client){@('GameClient')}else{@('ServerAgent','ServerField')}
        foreach($taskProject in $taskProjects){
            $taskArgs=$taskCommon+@('/t:Build',"/flp:LogFile=$taskStage\QA\$taskArch-$taskProject-link.log;Verbosity=normal")
            & $taskMSBuild "$taskSource\$taskProject\$taskProject.vcxproj" @taskArgs
            if($LASTEXITCODE -ne 0){throw "Consumer link failed: $taskProject"}
        }
    }
}finally{
    $env:_CL_=$taskPreviousCL
    foreach($taskGuard in $taskProtected){if((Get-FileHash -LiteralPath $taskGuard.Path).Hash -ne $taskGuard.Hash){throw "Protected original modified: $($taskGuard.Path)"}}
}
"OfflinePlayer P2 $taskArch isolated compile/link PASS. No deployment, SQL execution or live game test."
