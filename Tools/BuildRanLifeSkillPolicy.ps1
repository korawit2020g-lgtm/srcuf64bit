param(
    [string]$Stage='D:\srcuf\_Package\ชีวิตของแรน\M5.11-SkillPolicy-20261020'
)
$ErrorActionPreference='Stop'
$taskSource='D:\srcuf64bit'
$taskBaseline='D:\srcuf\_Package\ชีวิตของแรน\M5.10-DurableModes-20261020'
$taskMSBuild='C:\Program Files\Microsoft Visual Studio\18\Community\MSBuild\Current\Bin\MSBuild.exe'
$taskVC='C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvarsall.bat'
$taskOverrides=Join-Path $PSScriptRoot 'RanLifeSkillPolicyBuild.targets'
$taskFullStage=[IO.Path]::GetFullPath($Stage).TrimEnd('\')
$taskPackageRoot='D:\srcuf\_Package\ชีวิตของแรน'
if([IO.Path]::GetDirectoryName($taskFullStage) -ne $taskPackageRoot -or
    -not [IO.Path]::GetFileName($taskFullStage).StartsWith('M5.11-', [StringComparison]::OrdinalIgnoreCase) -or
    -not (Test-Path -LiteralPath "$taskFullStage\Before")){
    throw 'Use a versioned M5.11 stage with Before snapshots directly under the package root'
}
$Stage=$taskFullStage
if($Stage -eq [IO.Path]::GetFullPath($taskBaseline)){throw 'Never overwrite baseline'}
New-Item -ItemType Directory -Path "$Stage\QA" -Force | Out-Null

# Verified completed M5.10 server products and complete static libraries.
# No protocol/class-data change: only the selected Lib_Client translation units
# are rebuilt. Every unchanged object and its matching stdafx.obj are retained.
$taskExpected=@{
    'Server\ServerAgent_1.exe'='8C6F89A4C7EAB605F718F3ED6A7B18342E2908B650B197008007EF72A0AABFF1'
    'Server\ServerField_1.exe'='262968B65491A8A1FF43BBCE9029B5ECD61438704E83DF2E24117668D0FD6ACB'
    'Build\ServerAgent\ServerAgent.exe'='8C6F89A4C7EAB605F718F3ED6A7B18342E2908B650B197008007EF72A0AABFF1'
    'Build\ServerField\ServerField.exe'='262968B65491A8A1FF43BBCE9029B5ECD61438704E83DF2E24117668D0FD6ACB'
    'Build\Lib_Client\Lib_Client.lib'='82E522D82B75C3B6459DE250E40C03DE81839F86A2347564DA76CDFD4F1606EE'
    'Build\Lib_Network\Lib_Network.lib'='46EE53BD8C0DB834F857A2829C6C2C9A2BDBAF8D24575B3C100161C0163CFEF1'
}
foreach($taskRelative in $taskExpected.Keys){
    if((Get-FileHash -Algorithm SHA256 -LiteralPath (Join-Path $taskBaseline $taskRelative)).Hash -ne $taskExpected[$taskRelative]){
        throw "Expected verified M5.10 baseline: $taskRelative"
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
try {
    if(-not (Test-Path -LiteralPath "$Stage\Build\Lib_Client\Lib_Client.lib") -or
        -not (Test-Path -LiteralPath "$Stage\Build\Lib_Network\Lib_Network.lib")){
        & robocopy "$taskBaseline\Build" "$Stage\Build" /E /COPY:DAT /R:1 /W:1 /NFL /NDL /NJH /NJS /NP
        if($LASTEXITCODE -ge 8){throw 'Complete M5.10 baseline intermediate copy failed'}
    }
    $env:_CL_='/Gm-'
    $taskCommon=@('/p:Configuration=Release','/p:Platform=x64',"/p:SolutionDir=$taskSource\",
        '/p:BuildProjectReferences=false',"/p:RanLifeOutputRoot=$Stage",
        "/p:ForceImportAfterCppTargets=$taskOverrides",'/p:PostBuildEventUseInBuild=false',
        '/v:quiet','/nologo','/clp:ErrorsOnly;Summary')
    $taskProject='Lib_Client'
    $taskFiles=@('G-Logic\RanLife\RanLifeHuntField.cpp',
        'G-Logic\RanLife\RanLifeIntegratedField.cpp','G-Logic\GLCharSkillMsg.cpp')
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
}
