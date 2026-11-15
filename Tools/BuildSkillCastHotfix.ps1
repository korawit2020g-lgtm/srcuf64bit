param([string]$Stage='D:\srcuf\_Package\SkillCastHotfix-20261020-01')
$ErrorActionPreference='Stop'
$taskSource='D:\srcuf64bit'
$taskBaseline='D:\srcuf\_Package\OfflinePlayer\P1-SaveReconnect-20261020'
$taskMSBuild='C:\Program Files\Microsoft Visual Studio\18\Community\MSBuild\Current\Bin\MSBuild.exe'
$taskVC='C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvarsall.bat'
$taskOverrides=Join-Path $PSScriptRoot 'PlayerSaveReconnectBuild.targets'
$taskFullStage=[IO.Path]::GetFullPath($Stage).TrimEnd('\')
if([IO.Path]::GetDirectoryName($taskFullStage) -ne 'D:\srcuf\_Package' -or
    -not [IO.Path]::GetFileName($taskFullStage).StartsWith('SkillCastHotfix-', [StringComparison]::OrdinalIgnoreCase) -or
    -not (Test-Path -LiteralPath "$taskFullStage\Before\srcuf\Lib_Client\G-Logic\GLCharSkillMsg.cpp")){
    throw 'Use a new versioned SkillCastHotfix stage with Before snapshots.'
}
$Stage=$taskFullStage
New-Item -ItemType Directory -Path "$Stage\QA" -Force | Out-Null
# Preserve the latest P1 save/reconnect changes and all M5.11 AI objects.
# No layout or protocol declarations change. Recompile the complete skill TU,
# retain the complete original archives, and relink BOTH shared consumers.
$taskExpected=@{
    'Export\Server\ServerAgent_1.exe'='5FF8D14BE94D79D31DCE6242ED5BCB2AF7D57764436B512C66B7A3B328CB465D'
    'Export\Server\ServerField_1.exe'='FB93BAE6899C0D8B246DD3BAB7576B36B49ED10C36106E4739C75BCE92B1F7F6'
    'Build\ServerAgent\ServerAgent.exe'='5FF8D14BE94D79D31DCE6242ED5BCB2AF7D57764436B512C66B7A3B328CB465D'
    'Build\ServerField\ServerField.exe'='FB93BAE6899C0D8B246DD3BAB7576B36B49ED10C36106E4739C75BCE92B1F7F6'
    'Build\Lib_Client\Lib_Client.lib'='EDBA39F068EB343AFBC6DF3D6C85020CD944C101781C05E7691F9FDF3376F7EA'
    'Build\Lib_Network\Lib_Network.lib'='102F33F5506C38819647A43812405E12129569D53C3A65E3D5246CC77396DF8B'
}
foreach($taskPair in $taskExpected.GetEnumerator()){
    if((Get-FileHash -LiteralPath (Join-Path $taskBaseline $taskPair.Key) -Algorithm SHA256).Hash -ne $taskPair.Value){
        throw "P1 baseline mismatch: $($taskPair.Key)"
    }
}
$taskGuardPaths=@($taskExpected.Keys | ForEach-Object {Join-Path $taskBaseline $_})
$taskGuardPaths+=@(Get-ChildItem -LiteralPath "$taskBaseline\Build" -Recurse -File -Filter '*.lib' | Select-Object -ExpandProperty FullName)
foreach($taskProject in @('Lib_Client','Lib_Network')){
    $taskGuardPaths+="$taskBaseline\Build\$taskProject\obj\stdafx.obj"
}
foreach($taskBin in @("$taskSource\_Bin\x64\Release","$taskSource\_Bin\Release")){
    if(Test-Path -LiteralPath $taskBin){
        $taskGuardPaths+=@(Get-ChildItem -LiteralPath $taskBin -File | Where-Object {$_.Extension -in '.exe','.dll'} | Select-Object -ExpandProperty FullName)
    }
}
$taskOutputGuards=@($taskGuardPaths | Sort-Object -Unique | ForEach-Object {
    [pscustomobject]@{Path=$_;Hash=(Get-FileHash -LiteralPath $_ -Algorithm SHA256).Hash}
})
$taskOutputGuards | ConvertTo-Json -Depth 4 | Set-Content -LiteralPath "$Stage\QA\original-output-hashes.json" -Encoding utf8
$taskP1Sources=Get-Content -LiteralPath "$taskBaseline\QA\source-before-build.json" -Raw | ConvertFrom-Json
foreach($taskEntry in $taskP1Sources){
    if((Get-FileHash -LiteralPath $taskEntry.Path -Algorithm SHA256).Hash -ne $taskEntry.Hash){throw "P1 source drift: $($taskEntry.Path)"}
}
$taskSourceGuards=@($taskP1Sources)+@(foreach($taskRoot in @('D:\srcuf',$taskSource)){
    $taskPath=Join-Path $taskRoot 'Lib_Client\G-Logic\GLCharSkillMsg.cpp'
    [pscustomobject]@{Path=$taskPath;Hash=(Get-FileHash -LiteralPath $taskPath -Algorithm SHA256).Hash}
})
if($taskSourceGuards[-1].Hash -ne $taskSourceGuards[-2].Hash){throw 'Skill source mirrors differ'}
$taskSourceGuards | ConvertTo-Json -Depth 4 | Set-Content -LiteralPath "$Stage\QA\source-before-build.json" -Encoding utf8
$taskPreviousCL=$env:_CL_
try{
    if(-not (Test-Path -LiteralPath "$Stage\Build\Lib_Client\Lib_Client.lib")){
        & robocopy "$taskBaseline\Build" "$Stage\Build" /E /COPY:DAT /R:1 /W:1 /NFL /NDL /NJH /NJS /NP
        if($LASTEXITCODE -ge 8){throw 'P1 full intermediate copy failed'}
    }
    if((Get-FileHash -LiteralPath "$Stage\Build\Lib_Network\Lib_Network.lib" -Algorithm SHA256).Hash -ne $taskExpected['Build\Lib_Network\Lib_Network.lib']){
        throw 'P1 network library must remain unchanged'
    }
    $env:_CL_='/Gm-'
    $taskCommon=@('/p:Configuration=Release','/p:Platform=x64',"/p:SolutionDir=$taskSource\",
        '/p:BuildProjectReferences=false',"/p:RanLifeOutputRoot=$Stage",
        "/p:ForceImportAfterCppTargets=$taskOverrides",'/p:PostBuildEventUseInBuild=false',
        '/v:quiet','/nologo','/clp:ErrorsOnly;Summary')
    $taskArgs=$taskCommon+@('/t:ClCompile','/p:SelectedFiles=G-Logic\GLCharSkillMsg.cpp','/p:SelectedFilesBuildPCH=false',
        "/flp:LogFile=$Stage\QA\compile-GLCharSkillMsg.log;Verbosity=normal")
    & $taskMSBuild "$taskSource\Lib_Client\Lib_Client.vcxproj" @taskArgs
    if($LASTEXITCODE -ne 0){throw 'Skill translation-unit compile failed'}
    $taskList='call "{0}" x64 >nul && lib.exe /nologo /LIST "{1}\Build\Lib_Client\Lib_Client.lib"' -f $taskVC,$taskBaseline
    $taskMembers=@(& cmd /d /s /c $taskList)
    if($LASTEXITCODE -ne 0){throw 'P1 archive inspect failed'}
    $taskNames=@($taskMembers | Where-Object {$_ -match '\.obj$'} | ForEach-Object {[IO.Path]::GetFileName($_.Trim())})
    $taskObjects=@(Get-ChildItem -LiteralPath "$Stage\Build\Lib_Client\obj" -File -Filter '*.obj')
    if($taskNames.Count -ne $taskObjects.Count){throw 'Complete archive object count mismatch'}
    foreach($taskName in $taskNames){
        if(-not (Test-Path -LiteralPath "$Stage\Build\Lib_Client\obj\$taskName")){throw "Missing P1 object: $taskName"}
    }
    $taskResponse="$Stage\QA\Lib_Client-objects.rsp"
    [IO.File]::WriteAllLines($taskResponse,[string[]]@($taskObjects | ForEach-Object {'"'+$_.FullName+'"'}),[Text.Encoding]::Unicode)
    $taskArchive='call "{0}" x64 >nul && lib.exe /nologo /OUT:"{1}\Build\Lib_Client\Lib_Client.lib" @"{2}"' -f $taskVC,$Stage,$taskResponse
    & cmd /d /s /c $taskArchive 2>&1 | Tee-Object -FilePath "$Stage\QA\archive-Lib_Client.log"
    if($LASTEXITCODE -ne 0){throw 'Complete archive creation failed'}
    foreach($taskProject in @('ServerAgent','ServerField')){
        $taskArgs=$taskCommon+@('/t:Build',"/flp:LogFile=$Stage\QA\$taskProject-build.log;Verbosity=normal")
        & $taskMSBuild "$taskSource\$taskProject\$taskProject.vcxproj" @taskArgs
        if($LASTEXITCODE -ne 0){throw "Build/link failed: $taskProject"}
    }
}finally{
    $env:_CL_=$taskPreviousCL
    foreach($taskGuard in $taskOutputGuards){
        if((Get-FileHash -LiteralPath $taskGuard.Path -Algorithm SHA256).Hash -ne $taskGuard.Hash){throw "Original output changed: $($taskGuard.Path)"}
    }
    foreach($taskGuard in $taskSourceGuards){
        if((Get-FileHash -LiteralPath $taskGuard.Path -Algorithm SHA256).Hash -ne $taskGuard.Hash){throw "Source changed during build: $($taskGuard.Path)"}
    }
}
'Skill hotfix isolated compile/archive + Agent/Field link: PASS; no deployment'
