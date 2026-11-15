param(
    [string]$Stage='D:\srcuf\_Package\ชีวิตของแรน\M5.10-DurableModes-20261020'
)
$ErrorActionPreference='Stop'
$taskSource='D:\srcuf64bit'
$taskBaseline='D:\srcuf\_Package\ชีวิตของแรน\M5.9-ModeDispatch-20261020'
$taskMSBuild='C:\Program Files\Microsoft Visual Studio\18\Community\MSBuild\Current\Bin\MSBuild.exe'
$taskVC='C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvarsall.bat'
$taskOverrides=Join-Path $PSScriptRoot 'RanLifeDurableBuild.targets'
$taskFullStage=[IO.Path]::GetFullPath($Stage).TrimEnd('\')
$taskPackageRoot='D:\srcuf\_Package\ชีวิตของแรน'
if([IO.Path]::GetDirectoryName($taskFullStage) -ne $taskPackageRoot -or
    -not [IO.Path]::GetFileName($taskFullStage).StartsWith('M5.10-', [StringComparison]::OrdinalIgnoreCase) -or
    -not (Test-Path -LiteralPath "$taskFullStage\Before")){
    throw 'Use a versioned M5.10 stage with Before snapshots directly under the package root'
}
$Stage=$taskFullStage
if($Stage -eq [IO.Path]::GetFullPath($taskBaseline)){throw 'Never overwrite baseline'}
New-Item -ItemType Directory -Path "$Stage\QA" -Force | Out-Null

# Verified completed M5.9 server products and complete static libraries.
$taskExpected=@{
    'Server\ServerAgent_1.exe'='3FE9A146D166331084C09F970AB5AEE78217B2DB0FD87B79BF2517434DD0FA6F'
    'Server\ServerField_1.exe'='40BF6B50CC58C3ED91874FCE2B365056D7E6DFA56B06C6B1DDE685EE7090F744'
    'Build\ServerAgent\ServerAgent.exe'='3FE9A146D166331084C09F970AB5AEE78217B2DB0FD87B79BF2517434DD0FA6F'
    'Build\ServerField\ServerField.exe'='40BF6B50CC58C3ED91874FCE2B365056D7E6DFA56B06C6B1DDE685EE7090F744'
    'Build\Lib_Client\Lib_Client.lib'='2CE5AD6E59070E8F2DBCDF5EF3498D80D028413F1A1D9F24CC41F81DF21A1185'
    'Build\Lib_Network\Lib_Network.lib'='82B61056600626373F53079E6C423AC0A1AA7ED19F6FCB8D8A7AB79500D4307E'
}
foreach($taskRelative in $taskExpected.Keys){
    if((Get-FileHash -Algorithm SHA256 -LiteralPath (Join-Path $taskBaseline $taskRelative)).Hash -ne $taskExpected[$taskRelative]){
        throw "Expected verified M5.9 baseline: $taskRelative"
    }
}
$taskGuardPaths=@($taskExpected.Keys | ForEach-Object {Join-Path $taskBaseline $_})
foreach($taskBin in @("$taskSource\_Bin\x64\Release","$taskSource\_Bin\Release")){
    $taskGuardPaths+=@(Get-ChildItem -LiteralPath $taskBin -File |
        Where-Object {$_.Extension -in '.exe','.dll'} | Select-Object -ExpandProperty FullName)
}
$taskGuards=@($taskGuardPaths | Sort-Object -Unique | ForEach-Object {
    [pscustomobject]@{Path=$_;Hash=(Get-FileHash -Algorithm SHA256 -LiteralPath $_).Hash}
})
$taskGuards | ConvertTo-Json -Depth 4 | Set-Content -LiteralPath "$Stage\QA\original-output-hashes-server.json" -Encoding UTF8
$taskPreviousCL=$env:_CL_
try {
    if(-not (Test-Path -LiteralPath "$Stage\Build\Lib_Client\Lib_Client.lib") -or
        -not (Test-Path -LiteralPath "$Stage\Build\Lib_Network\Lib_Network.lib")){
        & robocopy "$taskBaseline\Build" "$Stage\Build" /E /COPY:DAT /R:1 /W:1 /NFL /NDL /NJH /NJS /NP
        if($LASTEXITCODE -ge 8){throw 'Complete M5.9 baseline intermediate copy failed'}
    }
    $env:_CL_='/Gm-'
    $taskCommon=@('/p:Configuration=Release','/p:Platform=x64',"/p:SolutionDir=$taskSource\",
        '/p:BuildProjectReferences=false',"/p:RanLifeOutputRoot=$Stage",
        "/p:ForceImportAfterCppTargets=$taskOverrides",'/p:PostBuildEventUseInBuild=false',
        '/v:quiet','/nologo','/clp:ErrorsOnly;Summary')
    $taskProjects=@{
        Lib_Client=@('G-Logic\RanLife\RanLifePopulationField.cpp','G-Logic\RanLife\RanLifeField.cpp')
        Lib_Network=@('s_CAgentServer.cpp','s_CAgentServerMsg.cpp','s_CFieldServerMsg.cpp','s_COdbcGameChaCreate.cpp')
    }
    foreach($taskProject in @('Lib_Client','Lib_Network')){
        Copy-Item -LiteralPath "$taskBaseline\Build\$taskProject\obj\stdafx.obj" -Destination "$Stage\Build\$taskProject\obj\stdafx.obj"
        foreach($taskFile in $taskProjects[$taskProject]){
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
}
