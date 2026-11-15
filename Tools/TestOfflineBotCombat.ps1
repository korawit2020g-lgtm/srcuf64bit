param([string]$Output='D:\srcuf\_Build\OfflineBotCombat-Tests')
$ErrorActionPreference='Stop'
$taskRoot=Split-Path -Parent $PSScriptRoot
$taskRelative='Lib_Client\G-Logic\GLBotSystem'
foreach($taskName in @('OfflineBotCombat.h','OfflineBotCombat.inl')){
    $taskOriginal=Join-Path (Join-Path $taskRoot $taskRelative) $taskName
    $taskMirror=Join-Path (Join-Path 'D:\srcuf64bit' $taskRelative) $taskName
    if((Get-FileHash -LiteralPath $taskOriginal -Algorithm SHA256).Hash -ne
        (Get-FileHash -LiteralPath $taskMirror -Algorithm SHA256).Hash){throw "Offline Bot module mirror differs: $taskName"}
}
$taskSource=[IO.File]::ReadAllText((Join-Path $taskRoot "$taskRelative\OfflineBotCombat.inl"))
foreach($taskForbidden in @('BeginRanLife','StopRanLife','GetSkillRuntime','IsRanLifeTarget(',
    'CreateServerAI','SetServerAI','LearnSkill','ACCOUNTSKILL(','BotAccountTime(','DoDrugInvenItem(')){
    if($taskSource.Contains($taskForbidden)){throw "Human module must not use NPC/grant/debit paths: $taskForbidden"}
}
foreach($taskRequired in @('BOOL GLChar::FrameMoveOfflineBot(', 'void GLChar::StopOfflineBotCombat(',
    'm_sHITARRAY.clear();','m_wTARNUM=0;','m_actorMove.Stop();',
    'IsServerAI() || IsRanLifePersistent()', 'BotMapAllowed(', 'config.UsesSlot(slot)',
    'CHECHSKILL(id,1,false)!=EMSKILL_OK', 'MsgReqSkill((NET_MSG_GENERIC*)&request)',
    'BeginNormalAttack(CROW_MOB', 'BeginMovePath(destination)',
    'mob->m_dwRanLifeSerial==state.incarnation', 'SNATIVEID(8,21)')){
    if(-not $taskSource.Contains($taskRequired)){throw "Missing actual human controller contract: $taskRequired"}
}
'Actual human controller mirror and bounded canonical-path source contracts: PASS'
$taskVC='C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvarsall.bat'
foreach($taskArch in @('x86','x64')){
    $taskDirectory=Join-Path $Output $taskArch
    New-Item -ItemType Directory -Force -Path $taskDirectory | Out-Null
    $taskTest=Join-Path $taskRoot 'Tests\OfflineBotCombatTests.cpp'
    $taskInclude=Join-Path $taskRoot $taskRelative
    $taskExe=Join-Path $taskDirectory 'OfflineBotCombatTests.exe'
    $taskCommand='call "{0}" {1} >nul && cl /nologo /EHsc /O2 /MD /W4 /WX /GR- /I"{2}" "{3}" /Fo"{4}\OfflineBotCombatTests.obj" /Fe"{5}" && "{5}"' -f $taskVC,$taskArch,$taskInclude,$taskTest,$taskDirectory,$taskExe
    & cmd /d /s /c $taskCommand
    if($LASTEXITCODE -ne 0){throw "Actual $taskArch offline Bot combat regression failed: $LASTEXITCODE"}
}
'Both architectures compiled the actual production header/inl in GLChar member context with private hit queue; no live transport or database'
