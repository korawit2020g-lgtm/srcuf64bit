$ErrorActionPreference='Stop'
$taskRoot='D:\srcuf'
$taskTree='D:\srcuf64bit'
$taskStage='D:\srcuf\_Build\OfflineHandoff-20261023-01'
$taskPackage='D:\srcuf\_Package\OfflineBot-HandoffFix-20261023-01'
$taskFiles=@('Lib_Client\G-Logic\GLBotSystem\OfflinePlayerRuntime.h',
    'Lib_Client\G-Logic\GLChar.cpp','Lib_Client\G-Logic\GLCharEx.cpp',
    'Lib_Client\G-Logic\GLLandMan.cpp','Lib_Network\OfflinePlayerFieldRuntime.inl')
foreach($taskRelative in $taskFiles){
    $taskActual=Join-Path $taskTree $taskRelative
    $taskBefore=Join-Path "$taskStage\Baseline" $taskRelative
    $taskEdited=Join-Path "$taskStage\Source" $taskRelative
    $taskHash=(Get-FileHash -LiteralPath $taskActual).Hash
    if($taskHash -ne (Get-FileHash -LiteralPath $taskBefore).Hash -and
       $taskHash -ne (Get-FileHash -LiteralPath $taskEdited).Hash){
        throw "Build source changed since review: $taskRelative"
    }
}
foreach($taskRelative in $taskFiles){
    Copy-Item -LiteralPath (Join-Path "$taskStage\Source" $taskRelative) -Destination (Join-Path $taskTree $taskRelative) -Force
}
$taskBuild='C:\Program Files\Microsoft Visual Studio\18\Community\MSBuild\Current\Bin\MSBuild.exe'
$taskCommon=@('/t:Build','/p:Configuration=Release','/p:Platform=x64',
    '/p:SolutionDir=D:\srcuf64bit\','/p:BuildProjectReferences=false',
    '/p:PostBuildEventUseInBuild=false','/m:1','/nologo','/clp:ErrorsOnly')
foreach($taskProject in @('Lib_Client','Lib_Network','ServerField')){
    & $taskBuild "$taskTree\$taskProject\$taskProject.vcxproj" @taskCommon
    if($LASTEXITCODE -ne 0){throw "Build failed: $taskProject ($LASTEXITCODE)"}
    Write-Output "BUILD_PASS $taskProject x64 Release"
}
New-Item -ItemType Directory -Path $taskPackage -Force | Out-Null
Copy-Item -LiteralPath "$taskTree\_Bin\x64\Release\ServerField.exe" -Destination "$taskPackage\ServerField.exe" -Force
Get-FileHash -LiteralPath "$taskPackage\ServerField.exe" -Algorithm SHA256 | Format-List Path,Hash
