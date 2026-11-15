param(
    [string]$Output='D:\srcuf\_Build\RanLife-Durable-Agent-Tests',
    [ValidateSet('x64','x86','both')][string]$Architecture='both'
)
$ErrorActionPreference='Stop'
$root=Split-Path -Parent $PSScriptRoot
$source=[IO.File]::ReadAllText((Join-Path $root 'Lib_Network\s_CAgentServerMsg.cpp'))
$stateStart=$source.IndexOf("`tstruct DesiredAgentState")
$stateEnd=$source.IndexOf("`tbool RanLifeSourceSlotMatches(",$stateStart)
$start=$source.IndexOf('void CAgentServer::RanLifeDesiredFrame()')
$finish=$source.IndexOf('int CAgentServer::InsertMsg(',$start)
if($stateStart -lt 0 -or $stateEnd -le $stateStart -or $start -lt 0 -or $finish -le $start){
    throw 'Production Agent desired-state owner/method not found'
}
New-Item -ItemType Directory -Force -Path $Output | Out-Null
[IO.File]::WriteAllText((Join-Path $Output 'RanLifeDesiredAgentStateUnderTest.inc'),
    $source.Substring($stateStart,$stateEnd-$stateStart),[Text.Encoding]::UTF8)
[IO.File]::WriteAllText((Join-Path $Output 'RanLifeDesiredAgentFrameUnderTest.inc'),
    $source.Substring($start,$finish-$start),[Text.Encoding]::UTF8)
$registry=[IO.File]::ReadAllText((Join-Path $root 'Lib_Client\G-Logic\RanLife\RanLifeVirtualSession.cpp'))
[IO.File]::WriteAllText((Join-Path $Output 'RanLifeVirtualRegistryUnderTest.inc'),
    $registry.Replace('#include "stdafx.h"',''),[Text.Encoding]::UTF8)
$vc='C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvarsall.bat'
$test=Join-Path $root 'Tests\RanLifeDurableAgentTests.cpp'
$include=Join-Path $root 'Lib_Client\G-Logic\RanLife'
$architectures=if($Architecture -eq 'both'){@('x64','x86')}else{@($Architecture)}
foreach($target in $architectures){
    $targetOutput=Join-Path $Output $target
    New-Item -ItemType Directory -Force -Path $targetOutput | Out-Null
    $exe=Join-Path $targetOutput 'RanLifeDurableAgentTests.exe'
    $obj=Join-Path $targetOutput 'RanLifeDurableAgentTests.obj'
    $command='call "{0}" {1} >nul && cl /nologo /EHsc /O2 /MD /W4 /WX /GR- /I"{2}" /I"{3}" "{4}" /Fo"{5}" /Fe"{6}" && "{6}"' -f $vc,$target,$Output,$include,$test,$obj,$exe
    & cmd /d /s /c $command
    if($LASTEXITCODE -ne 0){throw "Durable Agent regression ($target) failed: $LASTEXITCODE"}
    "Durable Agent $target /W4 /WX: PASS"
}

$script:contracts=0
function Contract([bool]$value,[string]$label){
    if(!$value){throw ('Agent ownership/security contract failed: '+$label)}
    $script:contracts++
}
$readyStart=$source.IndexOf('if (nmg->nType == NET_MSG_RANLIFE_FIELD_READY)')
$readyEnd=$source.IndexOf('switch (nmg->nType)',$readyStart)
Contract ($readyStart -ge 0 -and $readyEnd -gt $readyStart) 'READY handler exists'
$ready=$source.Substring($readyStart,$readyEnd-$readyStart)
foreach($guard in @('GetRanLifeDesiredState(', 'desired.bActive',
    'ready->dwGeneration == record->key.generation', 'actor->m_nChannel==int(desired.dwChannel)',
    'RanLifeSourceSlotMatches(', 'proof.Accept(ready->dwGeneration,GetTickCount())')){
    Contract ($ready.Contains($guard)) ('generation/source/current-intent guard '+$guard)
}
$frame=$source.Substring($start,$finish-$start)
Contract ($frame.Contains('RanLifeVirtualTeardown(key,false)')) 'shadow repair never broadcasts Field OFFLINE'
Contract (!$frame.Contains('StopRanLifeDesiredStates(')) 'periodic repair never rewrites STOP intent'
Contract (!$frame.Contains('SetRanLifeDesiredRange(')) 'periodic repair never rewrites START intent'
Contract (!$frame.Contains('LeaseToken') -and !$frame.Contains('ReleaseRanLifeLease(')) 'Agent repair never clears Field lease'
Contract ($frame.Contains('GetRanLifeDesiredState(cached.dwUserNum,desired)')) 'fresh PK fence inside worker'
$worker=[IO.File]::ReadAllText((Join-Path $root 'Lib_Network\s_CAgentServerThread.cpp'))
Contract ($worker.IndexOf('RecvMsgProcess();') -lt $worker.IndexOf('RanLifeVirtualFrame();')) 'same worker consumes commands before restore'
$agent=[IO.File]::ReadAllText((Join-Path $root 'Lib_Network\s_CAgentServer.cpp'))
Contract ($agent.Contains('void CAgentServer::RanLifeVirtualFrame()') -and $agent.Contains('RanLifeDesiredFrame();')) 'restore called by Agent frame'
$field=[IO.File]::ReadAllText((Join-Path $root 'Lib_Network\s_CFieldServerMsg.cpp'))
$fieldStart=$field.IndexOf('if (nmg->nType == NET_MSG_RANLIFE_FIELD_READY_REQUEST)')
$fieldEnd=$field.IndexOf('if (nmg->dwSize != sizeof(SRANLIFE_FIELD_OFFLINE))',$fieldStart)
Contract ($fieldStart -ge 0 -and $fieldEnd -gt $fieldStart) 'Field proof handler exists'
$fieldReady=$field.Substring($fieldStart,$fieldEnd-$fieldStart)
foreach($guard in @('!request->dwGeneration','GetRanLifeDesiredState(',
    '!desired.bActive','desired.dwFieldServerID!=field.GetFieldSvrID()',
    'desired.dwChannel!=DWORD(field.GetServerChannel())','desired.dwMapID!=actor->m_sMapID.dwID')){
    Contract ($fieldReady.Contains($guard)) ('Field proof guard '+$guard)
}
"Agent source ownership/security contracts: PASS ($script:contracts checks)"
'Scope: extracted production method and registry with fake committed SQL/transport; no real server, SQL connection or deployment.'
