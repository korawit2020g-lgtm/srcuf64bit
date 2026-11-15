param(
    [string]$Output='D:\srcuf\_Build\OfflinePlayer-TransportLifetime-Tests',
    [ValidateSet('x64','x86','both')][string]$Architecture='both'
)
$ErrorActionPreference='Stop'
$taskRoot=Split-Path -Parent $PSScriptRoot
$taskRelative='Lib_Network\OfflinePlayerTransportLifetime.h'
if((Get-FileHash -LiteralPath (Join-Path $taskRoot $taskRelative)).Hash -ne
   (Get-FileHash -LiteralPath (Join-Path 'D:\srcuf64bit' $taskRelative)).Hash){
    throw "Transport lifetime mirror differs: $taskRelative"
}
$taskVC='C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvarsall.bat'
if(!(Test-Path -LiteralPath $taskVC)){throw "Compiler environment not found: $taskVC"}
$taskTest=Join-Path $taskRoot 'Tests\OfflinePlayerTransportLifetimeTests.cpp'
$taskArchitectures=if($Architecture -eq 'both'){@('x64','x86')}else{@($Architecture)}
foreach($taskTarget in $taskArchitectures){
    $taskOutput=Join-Path $Output $taskTarget
    New-Item -ItemType Directory -Force -Path $taskOutput | Out-Null
    $taskExe=Join-Path $taskOutput 'OfflinePlayerTransportLifetimeTests.exe'
    $taskObj=Join-Path $taskOutput 'OfflinePlayerTransportLifetimeTests.obj'
    $taskCommand='call "{0}" {1} >nul && cl /nologo /EHsc /O2 /MD /W4 /WX /GR- "{2}" /Fo"{3}" /Fe"{4}" && "{4}"' -f $taskVC,$taskTarget,$taskTest,$taskObj,$taskExe
    & cmd /d /s /c $taskCommand
    if($LASTEXITCODE -ne 0){throw "Transport lifetime regression ($taskTarget) failed: $LASTEXITCODE"}
    "Transport lifetime $taskTarget /W4 /WX: PASS"
}
'Transport lifetime production header mirror: PASS'
'Scope: externally serialized model, operation/handler/queued-message lifetime and adversarial drain orders; no actual WSA calls, IOCP threads, DB, controller or deployment.'
