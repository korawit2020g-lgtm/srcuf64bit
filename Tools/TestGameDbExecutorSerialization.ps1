param(
    [string]$Output='D:\srcuf\_Build\GameDB-Executor-Tests',
    [ValidateSet('x64','x86','both')][string]$Architecture='both'
)
$ErrorActionPreference='Stop'
$taskRoot=Split-Path -Parent $PSScriptRoot
function Extract([string]$Root){
    $taskText=[IO.File]::ReadAllText((Join-Path $Root 'Lib_Network\s_CDbAction.cpp'))
    $taskStart=$taskText.IndexOf('namespace')
    $taskEnd=$taskText.IndexOf('CLogDbExecuter::CLogDbExecuter()')
    if($taskStart -lt 0 -or $taskEnd -le $taskStart){throw 'Missing production executor section'}
    return $taskText.Substring($taskStart,$taskEnd-$taskStart)
}
$taskSource=Extract $taskRoot
if($taskSource -cne (Extract 'D:\srcuf64bit')){throw 'GameDB executor mirrors differ'}
foreach($taskTree in @('srcuf','srcuf64bit')){
    $taskPath="D:\$taskTree\Lib_Network\s_CDbAction.cpp"
    $taskBefore=Join-Path $taskRoot "_Package\OfflinePlayer-P2-20261020-01\Before\$taskTree\Lib_Network\s_CDbAction.cpp"
    $taskOld=[IO.File]::ReadAllText($taskBefore)
    $taskNew=[IO.File]::ReadAllText($taskPath)
    $taskMarker='CLogDbExecuter::CLogDbExecuter()'
    if($taskOld.Substring($taskOld.IndexOf($taskMarker)) -cne $taskNew.Substring($taskNew.IndexOf($taskMarker))){throw "Unrelated executor changed: $taskTree"}
}
New-Item -ItemType Directory -Force -Path $Output | Out-Null
[IO.File]::WriteAllText((Join-Path $Output 'GameDbExecutionUnderTest.inc'),$taskSource,[Text.Encoding]::UTF8)
$taskVC='C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvarsall.bat'
$taskTest=Join-Path $taskRoot 'Tests\GameDbExecutorSerializationTests.cpp'
$taskArchitectures=if($Architecture -eq 'both'){@('x64','x86')}else{@($Architecture)}
foreach($taskTarget in $taskArchitectures){
    $taskOut=Join-Path $Output $taskTarget
    New-Item -ItemType Directory -Force -Path $taskOut | Out-Null
    $taskExe=Join-Path $taskOut 'GameDbExecutorSerializationTests.exe'
    $taskObj=Join-Path $taskOut 'GameDbExecutorSerializationTests.obj'
    $taskCommand='call "{0}" {1} >nul && cl /nologo /EHsc /O2 /MD /W4 /WX /GR- /I"{2}" "{3}" /Fo"{4}" /Fe"{5}" && "{5}"' -f $taskVC,$taskTarget,$Output,$taskTest,$taskObj,$taskExe
    & cmd /d /s /c $taskCommand
    if($LASTEXITCODE -ne 0){throw "GameDB executor $taskTarget failed: $LASTEXITCODE"}
    "GameDB executor $taskTarget /W4 /WX: PASS"
}
if($taskSource -cne (Extract $taskRoot)){throw 'Production source changed during test'}
'Exact GameDB methods/helper tested; Log/User/Web executor source sections unchanged. No live SQL, server build or deployment.'
