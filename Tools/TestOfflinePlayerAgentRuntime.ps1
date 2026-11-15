param(
    [string]$Output='D:\srcuf\_Build\OfflinePlayer-AgentRuntime-Tests',
    [ValidateSet('x64','x86','both')][string]$Architecture='both'
)
$ErrorActionPreference='Stop'
$taskRoot=Split-Path -Parent $PSScriptRoot
$taskRuntime=Join-Path $taskRoot 'Lib_Network\OfflinePlayerAgentRuntime.inl'
$taskHash=(Get-FileHash -LiteralPath $taskRuntime).Hash
if($taskHash -ne (Get-FileHash -LiteralPath 'D:\srcuf64bit\Lib_Network\OfflinePlayerAgentRuntime.inl').Hash){throw 'Agent runtime mirrors differ'}
$taskText=[IO.File]::ReadAllText((Join-Path $taskRoot 'Lib_Network\s_CAgentServerMsg.cpp'))
$taskStart=$taskText.IndexOf('bool RanLifeSourceSlotMatches(')
$taskEnd=$taskText.IndexOf('bool RanLifeScopedStart(',$taskStart)
if($taskStart -lt 0 -or $taskEnd -le $taskStart){throw 'Missing actual source slot helper'}
New-Item -ItemType Directory -Force -Path $Output | Out-Null
[IO.File]::WriteAllText((Join-Path $Output 'OfflineAgentSourceSlotUnderTest.inc'),$taskText.Substring($taskStart,$taskEnd-$taskStart),[Text.Encoding]::UTF8)
$taskVC='C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvarsall.bat'
$taskTest=Join-Path $taskRoot 'Tests\OfflinePlayerAgentRuntimeTests.cpp'
$taskInclude=Join-Path $taskRoot 'Lib_Network'
$taskArchitectures=if($Architecture -eq 'both'){@('x64','x86')}else{@($Architecture)}
foreach($taskTarget in $taskArchitectures){
    $taskOut=Join-Path $Output $taskTarget
    New-Item -ItemType Directory -Force -Path $taskOut | Out-Null
    $taskExe=Join-Path $taskOut 'OfflinePlayerAgentRuntimeTests.exe'
    $taskObj=Join-Path $taskOut 'OfflinePlayerAgentRuntimeTests.obj'
    $taskCommand='call "{0}" {1} >nul && cl /nologo /EHsc /O2 /MD /W4 /WX /GR- /I"{2}" /I"{3}" "{4}" /Fo"{5}" /Fe"{6}" && "{6}"' -f $taskVC,$taskTarget,$Output,$taskInclude,$taskTest,$taskObj,$taskExe
    & cmd /d /s /c $taskCommand
    if($LASTEXITCODE -ne 0){throw "Offline Agent runtime $taskTarget failed: $LASTEXITCODE"}
    "Offline Agent runtime $taskTarget /W4 /WX: PASS"
}
if($taskHash -ne (Get-FileHash -LiteralPath $taskRuntime).Hash){throw 'Production runtime changed during tests; rerun'}
'Exact Agent runtime and wire/source helper tested with fake canonical boundaries; no live authentication, SQL, IOCP, server build or deployment.'
