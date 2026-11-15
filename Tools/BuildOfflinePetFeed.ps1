$ErrorActionPreference='Stop'
$taskTree='D:\srcuf64bit'
$taskStage='D:\srcuf\_Build\OfflinePetFeed-20261023-01'
$taskPackage='D:\srcuf\_Package\OfflineBot-PetFeed-20261023-01'
$taskFiles=@('Lib_Client\G-Logic\GLBotSystem\PetFeedRules.h',
    'Lib_Client\G-Logic\GLBotSystem\OfflinePetFeed.inl',
    'Lib_Client\G-Logic\GLBotSystem\OfflinePlayerMessages.h',
    'Lib_Client\G-Logic\GLBotSystem\OfflineBotCombat.h',
    'Lib_Client\G-Logic\GLBotSystem\OfflineHumanHooks.inl',
    'Lib_Client\G-Logic\GLBotSystem\OfflinePlayerRuntime.h',
    'Lib_Client\G-Logic\GLChar.cpp','Lib_Client\G-Logic\GLPetField.cpp',
    'Lib_Client\dxincommand.cpp','Lib_Network\OfflinePlayerFieldRuntime.inl',
    'Lib_Network\OfflinePlayerPetSave.inl','Lib_Network\s_CFieldServerMsg.cpp')
foreach($taskRelative in $taskFiles){
    $taskActual=Join-Path $taskTree $taskRelative
    $taskBefore=Join-Path "$taskStage\Baseline" $taskRelative
    $taskEdited=Join-Path "$taskStage\Source" $taskRelative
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
$taskCommon=@('/t:Build','/p:Configuration=Release','/p:SolutionDir=D:\srcuf64bit\',
    '/p:BuildProjectReferences=false','/p:PostBuildEventUseInBuild=false','/m:1','/nologo','/clp:ErrorsOnly')
$taskBuilds=@(@('Lib_Client','x64'),@('Lib_Network','x64'),@('ServerField','x64'),
    @('Lib_Client','Win32'),@('Lib_Network','Win32'),@('GameClient','Win32'))
foreach($taskBuildItem in $taskBuilds){
    $taskProject=$taskBuildItem[0];$taskPlatform=$taskBuildItem[1]
    & $taskBuild "$taskTree\$taskProject\$taskProject.vcxproj" @taskCommon "/p:Platform=$taskPlatform"
    if($LASTEXITCODE -ne 0){throw "Build failed: $taskProject $taskPlatform ($LASTEXITCODE)"}
    Write-Output "BUILD_PASS $taskProject $taskPlatform Release"
}
New-Item -ItemType Directory -Path $taskPackage -Force | Out-Null
Copy-Item -LiteralPath "$taskTree\_Bin\x64\Release\ServerField.exe" -Destination "$taskPackage\ServerField.exe" -Force
Copy-Item -LiteralPath "$taskTree\_Bin\Release\MiniA.exe" -Destination "$taskPackage\MiniA.exe" -Force
Get-FileHash -LiteralPath "$taskPackage\MiniA.exe","$taskPackage\ServerField.exe" -Algorithm SHA256 | Format-List Path,Hash
