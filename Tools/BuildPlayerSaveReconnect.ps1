param(
    [string]$Stage='D:\srcuf\_Package\OfflinePlayer\P1-SaveReconnect-20261020'
)
$ErrorActionPreference='Stop'
$taskSource='D:\srcuf64bit'
$taskBaseline='D:\srcuf\_Package\ชีวิตของแรน\M5.11-SkillPolicy-20261020'
$taskMSBuild='C:\Program Files\Microsoft Visual Studio\18\Community\MSBuild\Current\Bin\MSBuild.exe'
$taskVC='C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvarsall.bat'
$taskOverrides=Join-Path $PSScriptRoot 'PlayerSaveReconnectBuild.targets'
$taskFullStage=[IO.Path]::GetFullPath($Stage).TrimEnd('\')
$taskPackageRoot='D:\srcuf\_Package\OfflinePlayer'
if([IO.Path]::GetDirectoryName($taskFullStage) -ne $taskPackageRoot -or
    -not [IO.Path]::GetFileName($taskFullStage).StartsWith('P1-', [StringComparison]::OrdinalIgnoreCase) -or
    -not (Test-Path -LiteralPath "$taskFullStage\Before")){
    throw 'Use a versioned P1 stage with Before snapshots directly under the package root'
}
$Stage=$taskFullStage
if($Stage -eq [IO.Path]::GetFullPath($taskBaseline)){throw 'Never overwrite baseline'}
New-Item -ItemType Directory -Path "$Stage\QA" -Force | Out-Null

# Verified completed M5.11 server products and complete static libraries.
# Server-only CHARCHK protocol changes require matched Agent + Field outputs.
# Selected complete translation units are rebuilt; unchanged archive objects
# and their original stdafx.obj are retained. No executable is deployed.
$taskExpected=@{
    'Server\ServerAgent_1.exe'='CC41E5B7C45748086C5F06A91FF556E11D48A2FD70BA88163CB6C935CC396EBA'
    'Server\ServerField_1.exe'='1DD57D5124DA359DB790041383168302379E9D6C3A13E319BFF71BF299399CE0'
    'Build\ServerAgent\ServerAgent.exe'='CC41E5B7C45748086C5F06A91FF556E11D48A2FD70BA88163CB6C935CC396EBA'
    'Build\ServerField\ServerField.exe'='1DD57D5124DA359DB790041383168302379E9D6C3A13E319BFF71BF299399CE0'
    'Build\Lib_Client\Lib_Client.lib'='5CE2D7709DA77A77AFF1503B1900D6C1089A8BCB2433206919485E6F1F6F6E93'
    'Build\Lib_Network\Lib_Network.lib'='46EE53BD8C0DB834F857A2829C6C2C9A2BDBAF8D24575B3C100161C0163CFEF1'
}
foreach($taskRelative in $taskExpected.Keys){
    if((Get-FileHash -Algorithm SHA256 -LiteralPath (Join-Path $taskBaseline $taskRelative)).Hash -ne $taskExpected[$taskRelative]){
        throw "Expected verified M5.11 baseline: $taskRelative"
    }
}
$taskGuardPaths=@($taskExpected.Keys | ForEach-Object {Join-Path $taskBaseline $_})
$taskGuardPaths+=@(Get-ChildItem -LiteralPath "$taskBaseline\Build" -Recurse -File -Filter '*.lib' |
    Select-Object -ExpandProperty FullName)
$taskGuardPaths+="$taskBaseline\Build\Lib_Client\obj\stdafx.obj"
$taskGuardPaths+="$taskBaseline\Build\Lib_Network\obj\stdafx.obj"
foreach($taskBin in @("$taskSource\_Bin\x64\Release","$taskSource\_Bin\Release")){
    if(Test-Path -LiteralPath $taskBin){
        $taskGuardPaths+=@(Get-ChildItem -LiteralPath $taskBin -File |
            Where-Object {$_.Extension -in '.exe','.dll'} | Select-Object -ExpandProperty FullName)
    }
}
$taskGuards=@($taskGuardPaths | Sort-Object -Unique | ForEach-Object {
    [pscustomobject]@{Path=$_;Hash=(Get-FileHash -Algorithm SHA256 -LiteralPath $_).Hash}
})
$taskGuards | ConvertTo-Json -Depth 4 | Set-Content -LiteralPath "$Stage\QA\original-output-hashes-server.json" -Encoding UTF8
$taskPreviousCL=$env:_CL_
$taskTouched=@(
    'Lib_Client\DbActionLogic.cpp','Lib_Client\DbActionLogic.h',
    'Lib_Client\G-Logic\GLGaeaServer.cpp','Lib_Client\G-Logic\GLGaeaServer.h',
    'Lib_Client\G-Logic\GLGaeaServerMsg.cpp','Lib_Client\G-Logic\GLAgentServer.cpp',
    'Lib_Client\G-Logic\GLAgentServerMsg.cpp','Lib_Client\G-Logic\GLContrlCharJoinMsg.h',
    'Lib_Client\G-Logic\GLBotSystem\PlayerSaveFence.h',
    'Lib_Client\G-Logic\GLBotSystem\PlayerJoinProbe.h',
    'Lib_Network\s_CAgentServerMsg.cpp','Lib_Network\s_CFieldServerMsg.cpp',
    'Lib_Network\s_COdbcGameChaSave.cpp','Lib_Network\s_COdbcGameInven.cpp',
    'Lib_Network\s_COdbcSupervisor.cpp','Lib_Network\s_COdbcSupervisor.h'
)
$taskSourceGuards=@(foreach($base in @('D:\srcuf',$taskSource)){
    foreach($file in $taskTouched){
        $path=Join-Path $base $file
        [pscustomobject]@{Path=$path;Hash=(Get-FileHash -Algorithm SHA256 -LiteralPath $path).Hash}
    }
})
$taskSourceGuards|ConvertTo-Json -Depth 4|Set-Content -LiteralPath "$Stage\QA\source-before-build.json" -Encoding UTF8
try {
    if(-not (Test-Path -LiteralPath "$Stage\Build\Lib_Client\Lib_Client.lib") -or
        -not (Test-Path -LiteralPath "$Stage\Build\Lib_Network\Lib_Network.lib")){
        & robocopy "$taskBaseline\Build" "$Stage\Build" /E /COPY:DAT /R:1 /W:1 /NFL /NDL /NJH /NJS /NP
        if($LASTEXITCODE -ge 8){throw 'Complete M5.11 baseline intermediate copy failed'}
    }
    $env:_CL_='/Gm-'
    $taskCommon=@('/p:Configuration=Release','/p:Platform=x64',"/p:SolutionDir=$taskSource\",
        '/p:BuildProjectReferences=false',"/p:RanLifeOutputRoot=$Stage",
        "/p:ForceImportAfterCppTargets=$taskOverrides",'/p:PostBuildEventUseInBuild=false',
        '/v:quiet','/nologo','/clp:ErrorsOnly;Summary')
    $taskSelections=@{
        'Lib_Client'=@('G-Logic\GLGaeaServer.cpp','G-Logic\GLGaeaServerMsg.cpp',
            'DbActionLogic.cpp','G-Logic\GLAgentServer.cpp','G-Logic\GLAgentServerMsg.cpp')
        'Lib_Network'=@('s_CAgentServerMsg.cpp','s_CFieldServerMsg.cpp',
            's_COdbcGameChaSave.cpp','s_COdbcGameInven.cpp','s_COdbcSupervisor.cpp')
    }
    foreach($taskProject in @('Lib_Client','Lib_Network')){
    $taskFiles=$taskSelections[$taskProject]
    Copy-Item -LiteralPath "$taskBaseline\Build\$taskProject\obj\stdafx.obj" -Destination "$Stage\Build\$taskProject\obj\stdafx.obj"
    foreach($taskFile in $taskFiles){
        $taskName=[IO.Path]::GetFileNameWithoutExtension($taskFile)
        $taskArgs=$taskCommon+@('/t:ClCompile',"/p:SelectedFiles=$taskFile",'/p:SelectedFilesBuildPCH=false',
            "/flp:LogFile=$Stage\QA\compile-$taskName.log;Verbosity=normal")
        & $taskMSBuild "$taskSource\$taskProject\$taskProject.vcxproj" @taskArgs
        if($LASTEXITCODE -ne 0){throw "Compile failed: $taskProject/$taskFile"}
    }
    # Never make a partial archive: retain every unchanged baseline object.
    $taskList='call "{0}" x64 >nul && lib.exe /nologo /LIST "{1}\Build\{2}\{2}.lib"' -f $taskVC,$taskBaseline,$taskProject
    $taskMembers=@(& cmd /d /s /c $taskList)
    if($LASTEXITCODE -ne 0){throw "Baseline archive inspect failed: $taskProject"}
    $taskNames=@($taskMembers | Where-Object {$_ -match '\.obj$'} |
        ForEach-Object {[IO.Path]::GetFileName($_.Trim())})
    $taskObjects=@(Get-ChildItem -LiteralPath "$Stage\Build\$taskProject\obj" -File -Filter '*.obj')
    if($taskNames.Count -ne $taskObjects.Count){throw "Archive object count differs: $taskProject"}
    foreach($taskName in $taskNames){
        if(-not (Test-Path -LiteralPath "$Stage\Build\$taskProject\obj\$taskName")){throw "Missing baseline object: $taskProject/$taskName"}
    }
    $taskResponse="$Stage\QA\$taskProject-objects.rsp"
    [IO.File]::WriteAllLines($taskResponse,[string[]]@($taskObjects |
        ForEach-Object {'"'+$_.FullName+'"'}),[Text.Encoding]::Unicode)
    $taskArchive='call "{0}" x64 >nul && lib.exe /nologo /OUT:"{1}\Build\{2}\{2}.lib" @"{3}"' -f $taskVC,$Stage,$taskProject,$taskResponse
    & cmd /d /s /c $taskArchive 2>&1 | Tee-Object -FilePath "$Stage\QA\archive-$taskProject.log"
    if($LASTEXITCODE -ne 0){throw "Archive failed: $taskProject"}
    }
    # Relink BOTH consumers of the changed shared library, never only Field.
    foreach($taskProject in @('ServerAgent','ServerField')){
        $taskArgs=$taskCommon+@('/t:Build',"/flp:LogFile=$Stage\QA\$taskProject-build.log;Verbosity=normal")
        & $taskMSBuild "$taskSource\$taskProject\$taskProject.vcxproj" @taskArgs
        if($LASTEXITCODE -ne 0){throw "Link/build failed: $taskProject"}
    }
} finally {
    $env:_CL_=$taskPreviousCL
    foreach($taskOld in $taskGuards){
        if((Get-FileHash -Algorithm SHA256 -LiteralPath $taskOld.Path).Hash -ne $taskOld.Hash){
            throw "Original output changed: $($taskOld.Path)"
        }
    }
    foreach($sourceGuard in $taskSourceGuards){
        if((Get-FileHash -Algorithm SHA256 -LiteralPath $sourceGuard.Path).Hash -ne $sourceGuard.Hash){
            throw "Source changed during build: $($sourceGuard.Path)"
        }
    }
}
