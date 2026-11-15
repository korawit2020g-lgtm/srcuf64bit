$ErrorActionPreference='Stop'
$taskTree='D:\srcuf64bit'
$taskStage='D:\srcuf\_Build\RanLifeFreshCreate-20261023-01'
$taskPackage='D:\srcuf\_Package\RanLifeAI-FreshCreate-20261023-01'
$taskFiles=@('Lib_Network\s_CFieldServerMsg.cpp',
    'Lib_Network\s_COdbcGameChaCreate.cpp',
    'Lib_Network\RanLifeFreshProfileSqlExport.h',
    'Lib_Network\RanLifeFreshProfileSqlExport.inl')
foreach($taskRelative in $taskFiles){
    $taskActual=Join-Path $taskTree $taskRelative
    $taskBefore=Join-Path "$taskStage\Baseline" $taskRelative
    $taskEdited=Join-Path "$taskStage\Source" $taskRelative
    if(!(Test-Path -LiteralPath $taskEdited)){throw "Missing reviewed build source: $taskRelative"}
    if(Test-Path -LiteralPath $taskActual){
        $taskHash=(Get-FileHash -LiteralPath $taskActual).Hash
        if($taskHash -ne (Get-FileHash -LiteralPath $taskEdited).Hash -and
           (!(Test-Path -LiteralPath $taskBefore) -or $taskHash -ne (Get-FileHash -LiteralPath $taskBefore).Hash)){
            throw "Build source changed since review: $taskRelative"
        }
    }
}
foreach($taskRelative in $taskFiles){
    Copy-Item -LiteralPath (Join-Path "$taskStage\Source" $taskRelative) -Destination (Join-Path $taskTree $taskRelative) -Force
}
$taskBuild='C:\Program Files\Microsoft Visual Studio\18\Community\MSBuild\Current\Bin\MSBuild.exe'
$taskCommon=@('/t:Build','/p:Configuration=Release','/p:Platform=x64',
    '/p:SolutionDir=D:\srcuf64bit\','/p:BuildProjectReferences=false',
    '/p:PostBuildEventUseInBuild=false','/m:1','/nologo','/clp:ErrorsOnly')
foreach($taskProject in @('Lib_Network','ServerField')){
    & $taskBuild "$taskTree\$taskProject\$taskProject.vcxproj" @taskCommon
    if($LASTEXITCODE -ne 0){throw "Build failed: $taskProject x64 ($LASTEXITCODE)"}
    Write-Output "BUILD_PASS $taskProject x64 Release"
}
New-Item -ItemType Directory -Path "$taskPackage\ExportTool" -Force | Out-Null
Copy-Item -LiteralPath "$taskTree\_Bin\x64\Release\ServerField.exe" -Destination "$taskPackage\ExportTool\ServerField.exe" -Force
Get-FileHash -LiteralPath "$taskPackage\ExportTool\ServerField.exe" -Algorithm SHA256 | Format-List Path,Hash
