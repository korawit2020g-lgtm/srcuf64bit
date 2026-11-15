param([string]$Output='F:\srcuf64bit\test-results\AutoAppearance',[ValidateSet('x64','x86','both')][string]$Architecture='both')
$ErrorActionPreference='Stop'
$taskRoot=Split-Path -Parent $PSScriptRoot
if([IO.Path]::GetFullPath($taskRoot).TrimEnd('\') -ne 'F:\srcuf64bit' -or -not [IO.Path]::GetFullPath($Output).StartsWith('F:\srcuf64bit\',[StringComparison]::OrdinalIgnoreCase)){throw 'F-only AUTO appearance policy test'}
$taskVc='C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvarsall.bat'
$taskTargets=if($Architecture -eq 'both'){@('x64','x86')}else{@($Architecture)}
foreach($taskArch in $taskTargets){
    $taskDirectory=Join-Path $Output $taskArch
    New-Item -ItemType Directory -Force -Path $taskDirectory|Out-Null
    $taskExe=Join-Path $taskDirectory 'RanLifeAutoAppearanceTests.exe'
    $taskObj=Join-Path $taskDirectory 'RanLifeAutoAppearanceTests.obj'
    $taskTest=Join-Path $taskRoot 'Tests\RanLifeAutoAppearanceTests.cpp'
    $taskCommand='call "{0}" {1} -vcvars_ver=14.50.35717 >nul && cl /nologo /EHsc /O2 /MD /W4 /WX /GR- "{2}" /Fo"{3}" /Fe"{4}" && "{4}"' -f $taskVc,$taskArch,$taskTest,$taskObj,$taskExe
    & cmd /d /s /c $taskCommand
    if($LASTEXITCODE -ne 0){throw "AUTO appearance policy tests failed: $taskArch"}
}
'PASS: pure production AUTO appearance policy on selected architectures. No bot-state writes, quota, DB, game/server or native packet assertions.'
