param([string]$Output='D:\srcuf\_Build\OfflineAfkController-Tests')
$ErrorActionPreference='Stop'
$taskRoot=Split-Path -Parent $PSScriptRoot
$taskRelative='Lib_Client\G-Logic\GLBotSystem'
foreach($taskName in @('OfflineAfkController.h','OfflineAfkController.inl')){
    $taskOriginal=Join-Path (Join-Path $taskRoot $taskRelative) $taskName
    $taskMirror=Join-Path (Join-Path 'D:\srcuf64bit' $taskRelative) $taskName
    if((Get-FileHash -LiteralPath $taskOriginal -Algorithm SHA256).Hash -ne
        (Get-FileHash -LiteralPath $taskMirror -Algorithm SHA256).Hash){throw "Offline AFK module mirror differs: $taskName"}
}
$taskSource=[IO.File]::ReadAllText((Join-Path $taskRoot "$taskRelative\OfflineAfkController.inl"))
foreach($taskForbidden in @('CreateServerAI','SetServerAI','InsertPileItem(','InsertItem(','AFKDailyQuota(',
    'CheckAFKDailyQuota(', 'RefundAFKDailyQuota(', 'SetAccountPass', 'UserLogout', 'm_fAFKTimer -=', 'm_fAFKTimer =', 'm_bIsAFK =')){
    if($taskSource.Contains($taskForbidden)){throw "Human AFK module must not force state/grant/bypass/own countdown: $taskForbidden"}
}
foreach($taskRequired in @('GLChar::BeginOfflineAfk(', 'GLChar::FrameMoveOfflineAfk(', 'GLChar::RunOfflineAfkRound(',
    'GLChar::StopOfflineAfk(', 'IsAFK(&successfulRound)', 'if (!successfulRound)',
    'MsgReqStartAFK(', 'MsgReqCancelAFK(', 'expectedRound!=state.round', 'AFK_STOP_CANCEL_FAILED')){
    if(-not $taskSource.Contains($taskRequired)){throw "Missing actual human AFK contract: $taskRequired"}
}
New-Item -ItemType Directory -Force -Path $Output | Out-Null
Start-Transcript -Path (Join-Path $Output 'results.log') -Force | Out-Null
try {
    'Actual human AFK controller mirror and no-grant/no-force/no-countdown contracts: PASS'
    $taskVC='C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvarsall.bat'
    foreach($taskArch in @('x86','x64')){
        $taskDirectory=Join-Path $Output $taskArch
        New-Item -ItemType Directory -Force -Path $taskDirectory | Out-Null
        $taskTest=Join-Path $taskRoot 'Tests\OfflineAfkControllerTests.cpp'
        $taskInclude=Join-Path $taskRoot $taskRelative
        $taskExe=Join-Path $taskDirectory 'OfflineAfkControllerTests.exe'
        $taskCommand='call "{0}" {1} >nul && cl /nologo /EHsc /O2 /MD /W4 /WX /GR- /I"{2}" "{3}" /Fo"{4}\OfflineAfkControllerTests.obj" /Fe"{5}" && "{5}"' -f $taskVC,$taskArch,$taskInclude,$taskTest,$taskDirectory,$taskExe
        & cmd /d /s /c $taskCommand
        if($LASTEXITCODE -ne 0){throw "Actual $taskArch offline AFK controller regression failed: $LASTEXITCODE"}
    }
    'Both architectures compiled actual header/inl in GLChar member context with private hit queue and protected AFK fields; no live SQL/game'
} finally { Stop-Transcript | Out-Null }
