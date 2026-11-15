param([string]$Stage='D:\srcuf\_Package\RanLife-Lifecycle-M512-20261020-01')
$ErrorActionPreference='Stop'
$taskSource='D:\srcuf64bit'
$taskBaseline='D:\srcuf\_Package\SkillCastHotfix-20261020-01'
$taskMSBuild='C:\Program Files\Microsoft Visual Studio\18\Community\MSBuild\Current\Bin\MSBuild.exe'
$taskVC='C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvarsall.bat'
$taskOverrides=Join-Path $PSScriptRoot 'PlayerSaveReconnectBuild.targets'
$taskStage=[IO.Path]::GetFullPath($Stage).TrimEnd('\')
if([IO.Path]::GetDirectoryName($taskStage) -ne 'D:\srcuf\_Package' -or
   -not [IO.Path]::GetFileName($taskStage).StartsWith('RanLife-Lifecycle-', [StringComparison]::OrdinalIgnoreCase) -or
   -not (Test-Path -LiteralPath "$taskStage\QA\before-sources.json")){
    throw 'Use a versioned lifecycle stage with Before snapshots.'
}
$taskExpected=@{
    'Build\Lib_Client\Lib_Client.lib'='20768890256835EC4D6B214F16996A29FFF865A2A833346FCC74323FA59C5709'
    'Build\Lib_Network\Lib_Network.lib'='102F33F5506C38819647A43812405E12129569D53C3A65E3D5246CC77396DF8B'
    'Build\ServerAgent\ServerAgent.exe'='868557F55E9D2439AD0AED5F1A4F65EA0BB54071A8CA2ACCCA0E49C221DF3D67'
    'Build\ServerField\ServerField.exe'='22E252869D270C47C546CE3F8CC1CB4A692B2A5009ABF855D0A915717DBA1B0E'
}
foreach($taskPair in $taskExpected.GetEnumerator()){
    if((Get-FileHash -LiteralPath (Join-Path $taskBaseline $taskPair.Key)).Hash -ne $taskPair.Value){
        throw "Latest hotfix baseline mismatch: $($taskPair.Key)"
    }
}
# No GLChar/Agent/Field instance layout or wire declaration changes in this
# stage. Keep every original archive member and hotfix; compile complete TUs
# without PCH, then relink both consumers into this new isolated stage only.
$taskSelected=@{
    Lib_Client=@('G-Logic\GLChar.cpp','G-Logic\GLCrow.cpp','G-Logic\GLGaeaServer.cpp',
        'G-Logic\RanLife\RanLifeHuntField.cpp','G-Logic\RanLife\RanLifePopulationField.cpp')
    Lib_Network=@('s_CAgentServerMsg.cpp','s_COdbcGameChaCreate.cpp')
}
$taskRelativeGuards=@('Lib_Network\s_COdbcManager.h',
    'Lib_Client\G-Logic\GLChar.h',
    'Lib_Client\G-Logic\GLBotSystem\OfflineBotCombat.h',
    'Lib_Client\G-Logic\GLBotSystem\OfflineBotCombat.inl',
    'Lib_Client\G-Logic\RanLife\RanLifeAdmissionPolicy.h',
    'Lib_Client\G-Logic\RanLife\RanLifeMonsterSpawn.inl',
    'Lib_Client\G-Logic\GLCharSkillMsg.cpp')
foreach($taskProject in $taskSelected.Keys){
    $taskRelativeGuards+=@($taskSelected[$taskProject] | ForEach-Object {Join-Path $taskProject $_})
}
if(Test-Path -LiteralPath "$taskSource\Lib_Network\OfflinePlayerReconnectAuth.inl"){
    $taskRelativeGuards+='Lib_Network\OfflinePlayerReconnectAuth.inl'
}
$taskSourceGuards=@(foreach($taskRoot in @('D:\srcuf',$taskSource)){
    foreach($taskRelative in $taskRelativeGuards){
        $taskPath=Join-Path $taskRoot $taskRelative
        [pscustomobject]@{Path=$taskPath;Hash=(Get-FileHash -LiteralPath $taskPath).Hash}
    }
})
$taskOutputPaths=@($taskExpected.Keys | ForEach-Object {Join-Path $taskBaseline $_})
$taskOutputPaths+=@(Get-ChildItem -LiteralPath "$taskBaseline\Build" -Recurse -File -Filter '*.lib' | Select-Object -ExpandProperty FullName)
foreach($taskBin in @("$taskSource\_Bin\x64\Release","$taskSource\_Bin\Release")){
    if(Test-Path -LiteralPath $taskBin){
        $taskOutputPaths+=@(Get-ChildItem -LiteralPath $taskBin -File | Where-Object {$_.Extension -in '.exe','.dll'} | Select-Object -ExpandProperty FullName)
    }
}
$taskOutputGuards=@($taskOutputPaths | Sort-Object -Unique | ForEach-Object {
    [pscustomobject]@{Path=$_;Hash=(Get-FileHash -LiteralPath $_).Hash}
})
$taskSourceGuards | ConvertTo-Json -Depth 4 | Set-Content -LiteralPath "$taskStage\QA\source-before-build.json" -Encoding utf8
$taskOutputGuards | ConvertTo-Json -Depth 4 | Set-Content -LiteralPath "$taskStage\QA\original-output-hashes.json" -Encoding utf8
$taskPreviousCL=$env:_CL_
try{
    if(!(Test-Path -LiteralPath "$taskStage\Build\Lib_Client\Lib_Client.lib")){
        & robocopy "$taskBaseline\Build" "$taskStage\Build" /E /COPY:DAT /R:1 /W:1 /NFL /NDL /NJH /NJS /NP
        if($LASTEXITCODE -ge 8){throw 'Latest full intermediate copy failed'}
    }
    $env:_CL_='/Gm-'
    $taskCommon=@('/p:Configuration=Release','/p:Platform=x64',"/p:SolutionDir=$taskSource\",
        '/p:BuildProjectReferences=false',"/p:RanLifeOutputRoot=$taskStage",
        "/p:ForceImportAfterCppTargets=$taskOverrides",'/p:PostBuildEventUseInBuild=false',
        '/v:quiet','/nologo','/clp:ErrorsOnly;Summary')
    foreach($taskProject in @('Lib_Client','Lib_Network')){
        foreach($taskFile in $taskSelected[$taskProject]){
            $taskLabel=[IO.Path]::GetFileNameWithoutExtension($taskFile)
            $taskArgs=$taskCommon+@('/t:ClCompile',"/p:SelectedFiles=$taskFile",'/p:SelectedFilesBuildPCH=false',
                "/flp:LogFile=$taskStage\QA\compile-$taskLabel.log;Verbosity=normal")
            & $taskMSBuild "$taskSource\$taskProject\$taskProject.vcxproj" @taskArgs
            if($LASTEXITCODE -ne 0){throw "Full translation-unit compile failed: $taskFile"}
        }
        $taskList='call "{0}" x64 >nul && lib.exe /nologo /LIST "{1}\Build\{2}\{2}.lib"' -f $taskVC,$taskBaseline,$taskProject
        $taskMembers=@(& cmd /d /s /c $taskList)
        if($LASTEXITCODE -ne 0){throw "Latest archive inspect failed: $taskProject"}
        $taskNames=@($taskMembers | Where-Object {$_ -match '\.obj$'} | ForEach-Object {[IO.Path]::GetFileName($_.Trim())})
        $taskObjects=@(Get-ChildItem -LiteralPath "$taskStage\Build\$taskProject\obj" -File -Filter '*.obj')
        if($taskNames.Count -ne $taskObjects.Count){throw "Complete archive object count mismatch: $taskProject"}
        foreach($taskName in $taskNames){
            if(!(Test-Path -LiteralPath "$taskStage\Build\$taskProject\obj\$taskName")){throw "Missing original object: $taskName"}
        }
        $taskResponse="$taskStage\QA\$taskProject-objects.rsp"
        [IO.File]::WriteAllLines($taskResponse,[string[]]@($taskObjects | ForEach-Object {'"'+$_.FullName+'"'}),[Text.Encoding]::Unicode)
        $taskArchive='call "{0}" x64 >nul && lib.exe /nologo /OUT:"{1}\Build\{2}\{2}.lib" @"{3}"' -f $taskVC,$taskStage,$taskProject,$taskResponse
        & cmd /d /s /c $taskArchive 2>&1 | Tee-Object -FilePath "$taskStage\QA\archive-$taskProject.log"
        if($LASTEXITCODE -ne 0){throw "Complete archive creation failed: $taskProject"}
    }
    foreach($taskProject in @('ServerAgent','ServerField')){
        $taskArgs=$taskCommon+@('/t:Build',"/flp:LogFile=$taskStage\QA\$taskProject-build.log;Verbosity=normal")
        & $taskMSBuild "$taskSource\$taskProject\$taskProject.vcxproj" @taskArgs
        if($LASTEXITCODE -ne 0){throw "Build/link failed: $taskProject"}
    }
}finally{
    $env:_CL_=$taskPreviousCL
    foreach($taskGuard in @($taskOutputGuards)+@($taskSourceGuards)){
        if((Get-FileHash -LiteralPath $taskGuard.Path).Hash -ne $taskGuard.Hash){throw "Protected original or source changed during build: $($taskGuard.Path)"}
    }
}
'Lifecycle isolated x64 complete-TU/archive + Agent/Field link: PASS; no Client build, SQL execution, live runtime test or deployment'
