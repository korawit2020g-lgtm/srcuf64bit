param([string]$Output='D:\srcuf\_Build\OfflinePlayerFieldRuntime-Tests',[switch]$SkipMirrorCheck,[string]$SourceRoot='')
$ErrorActionPreference='Stop'
$taskTestRoot=Split-Path -Parent $PSScriptRoot
$taskRoot=if($SourceRoot){[IO.Path]::GetFullPath($SourceRoot)}else{$taskTestRoot}
$taskRelative='Lib_Network\OfflinePlayerFieldRuntime.inl'
$taskOriginal=Join-Path $taskRoot $taskRelative
if(-not $SkipMirrorCheck){
    foreach($taskPath in @($taskRelative,'Lib_Network\OfflinePlayerPetSave.inl',
        'Lib_Client\G-Logic\GLBotSystem\OfflinePetFeed.inl','Lib_Client\G-Logic\GLBotSystem\PetFeedRules.h',
        'Lib_Client\G-Logic\GLBotSystem\OfflinePlayerMessages.h')){
        $taskMirror=Join-Path 'D:\srcuf64bit' $taskPath
        if((Get-FileHash -LiteralPath (Join-Path $taskRoot $taskPath) -Algorithm SHA256).Hash -ne
            (Get-FileHash -LiteralPath $taskMirror -Algorithm SHA256).Hash){throw "Offline Field/pet runtime mirror differs: $taskPath"}
    }
}
$taskSource=[IO.File]::ReadAllText($taskOriginal)
foreach($taskForbidden in @('SetServerAI(', 'CreateServerAI(', 'UserLogout(', 'ExecuteSpInt(', 'BeginOfflineSession(', 'FinishOfflineSession(', 'Sleep(')){
    if($taskSource.Contains($taskForbidden)){throw "Field runtime bypass/identity/blocking operation: $taskForbidden"}
}
foreach($taskRequired in @('PrepareOfflineHuman(', 'StopOfflineHuman(', 'FindSaveDBUserID(', 'ReserveDropOutPC(',
    'CaptureEndpoint(', 'CanRelease(', 'FinalSaveAcknowledged(', 'FinalSaveAcknowledged(', 'OfflineSessionStatusToken(',
    'result.sequence==entry->barrierSequence', 'OfflinePlayerDrained()', 'InterlockedExchange(&OfflineFieldDetail::shutdownRequested,1)',
    'BeforeHumanPetFrame(', 'BeginPetSave(', 'PetSaved(', 'entry->control.SameOwner(result.owner)',
    'result.sequence!=entry->petSaveSequence', 'if(!PetSaved(current,now))continue;')){
    if(-not $taskSource.Contains($taskRequired)){throw "Missing actual Field lifecycle contract: $taskRequired"}
}
New-Item -ItemType Directory -Force -Path $Output | Out-Null
$taskBot=[IO.File]::ReadAllText((Join-Path $taskRoot 'Lib_Client\G-Logic\GLBotSystem\GLBotSystem.h'))
$taskLimit=[regex]::Match($taskBot,'BOT_DAILY_FREE_SECONDS\s*=\s*([^,]+),')
if(-not $taskLimit.Success){throw 'Canonical Bot daily budget constant not found'}
$taskHeader="#pragma once`r`nenum { BOT_DAILY_FREE_SECONDS = $($taskLimit.Groups[1].Value) };`r`n"
[IO.File]::WriteAllText((Join-Path $Output 'OfflinePlayerFieldTestConstants.h'),$taskHeader,[Text.Encoding]::ASCII)
$taskJoin=[IO.File]::ReadAllText((Join-Path $taskRoot 'Lib_Client\G-Logic\GLContrlCharJoinMsg.h'))
$taskProbeStart=$taskJoin.IndexOf("`tstruct SNETPC_FIELDSVR_CHARCHK`r`n")
$taskProbeEnd=$taskJoin.IndexOf("`tstruct SNETPC_FIELDSVR_OUT",$taskProbeStart)
if($taskProbeStart -lt 0 -or $taskProbeEnd -le $taskProbeStart){throw 'Actual P1 join-probe declarations not found'}
$taskProbeHeader="#pragma once`r`nnamespace GLMSG {`r`n"+$taskJoin.Substring($taskProbeStart,$taskProbeEnd-$taskProbeStart)+"`r`n}`r`n"
[IO.File]::WriteAllText((Join-Path $Output 'OfflinePlayerFieldProbeTestMessages.h'),$taskProbeHeader,[Text.Encoding]::ASCII)
$taskPrelude=@'
#pragma once
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <string.h>
#include <strsafe.h>
#include <assert.h>
#define GASSERT assert
typedef int EMNET_MSG;
enum { NET_MSG_GCTRL=10000,NET_MSG_BASE=20000,NET_MSG_FIELDSVR_CHARCHK=200,NET_MSG_FIELDSVR_CHARCHK_FB=201,NET_DATA_BUFSIZE=1024 };
struct NET_MSG_GENERIC { DWORD dwSize;EMNET_MSG nType; };
enum { CHAT_TYPE_PRIVATE=4,CHR_ID_LENGTH=32,CHAT_MSG_SIZE=256 };
struct NET_CHAT_FB { NET_MSG_GENERIC nmg;int emType;char szName[CHR_ID_LENGTH+1],szChatMsg[CHAT_MSG_SIZE+1]; };
'@
[IO.File]::WriteAllText((Join-Path $Output 'OfflinePlayerFieldTestPrelude.h'),$taskPrelude,[Text.Encoding]::ASCII)
Start-Transcript -Path (Join-Path $Output 'results.log') -Force | Out-Null
try {
    if($SkipMirrorCheck){'Source-only harness: x64 build-tree mirror comparison SKIPPED; executable/package parity not validated'}
    else{'Actual Field coordinator mirror: PASS'}
    'Actual Field coordinator no-AI/no-authentication/no-logout/no-timeout-release contracts: PASS'
    $taskVC='C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvarsall.bat'
    foreach($taskArch in @('x86','x64')){
        $taskDirectory=Join-Path $Output $taskArch
        New-Item -ItemType Directory -Force -Path $taskDirectory | Out-Null
        $taskTest=Join-Path $taskTestRoot 'Tests\OfflinePlayerFieldRuntimeTests.cpp'
        $taskNetwork=Join-Path $taskRoot 'Lib_Network'
        $taskLogic=Join-Path $taskRoot 'Lib_Client\G-Logic\GLBotSystem'
        $taskPreludeFile=Join-Path $Output 'OfflinePlayerFieldTestPrelude.h'
        $taskExe=Join-Path $taskDirectory 'OfflinePlayerFieldRuntimeTests.exe'
        $taskCommand='call "{0}" {1} >nul && cl /nologo /EHsc /O2 /MD /W4 /WX /GR- /I"{2}" /I"{3}" /I"{4}" /FI"{5}" "{6}" /Fo"{7}\OfflinePlayerFieldRuntimeTests.obj" /Fe"{8}" && "{8}"' -f $taskVC,$taskArch,$taskNetwork,$taskLogic,$Output,$taskPreludeFile,$taskTest,$taskDirectory,$taskExe
        & cmd /d /s /c $taskCommand
        if($LASTEXITCODE -ne 0){throw "Actual $taskArch offline Field runtime regression failed: $LASTEXITCODE"}
    }
    'Both architectures compiled actual coordinator/messages/policy/controller/pet-feed state with mock canonical actors/transport/DB job boundary; no live SQL/game/network'
} finally { Stop-Transcript | Out-Null }
