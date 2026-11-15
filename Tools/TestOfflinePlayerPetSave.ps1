param(
    [string]$Output='D:\srcuf\_Build\OfflinePlayerPetSave-Tests',
    [string]$SourceRoot='D:\srcuf'
)
$ErrorActionPreference='Stop'
$taskTestRoot=Split-Path -Parent $PSScriptRoot
$taskVC='C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvarsall.bat'
$taskNetwork=Join-Path $SourceRoot 'Lib_Network'
$taskLogic=Join-Path $SourceRoot 'Lib_Client\G-Logic\GLBotSystem'
$taskTest=Join-Path $taskTestRoot 'Tests\OfflinePlayerPetSaveTests.cpp'
New-Item -ItemType Directory -Force -Path $Output | Out-Null
foreach($taskArch in @('x86','x64')) {
    $taskDirectory=Join-Path $Output $taskArch
    New-Item -ItemType Directory -Force -Path $taskDirectory | Out-Null
    $taskObject=Join-Path $taskDirectory 'OfflinePlayerPetSaveTests.obj'
    $taskExe=Join-Path $taskDirectory 'OfflinePlayerPetSaveTests.exe'
    $taskCommand='call "{0}" {1} >nul && cl /nologo /EHsc /O2 /MD /W4 /WX /GR- /I"{2}" /I"{3}" "{4}" /Fo"{5}" /Fe"{6}" && "{6}"' -f $taskVC,$taskArch,$taskNetwork,$taskLogic,$taskTest,$taskObject,$taskExe
    & cmd /d /s /c $taskCommand
    if($LASTEXITCODE -ne 0) {throw "$taskArch actual Offline pet-save runtime regression failed: $LASTEXITCODE"}
}
'PASS: x86/x64 compiled actual pet-save module/messages; detached state, ownership, every DB failure, retry and local results verified; no live DB/game test'
