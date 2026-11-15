$ErrorActionPreference = 'Stop'

$root = Split-Path -Parent $PSScriptRoot
$headerPath = Join-Path $root 'Lib_Network\s_CAgentServer.h'
$sourcePath = Join-Path $root 'Lib_Network\s_CAgentServer.cpp'
$msgSourcePath = Join-Path $root 'Lib_Network\s_CAgentServerMsg.cpp'
$populationPath = Join-Path $root 'Lib_Client\G-Logic\RanLife\RanLifePopulationField.cpp'
$fieldMsgPath = Join-Path $root 'Lib_Network\s_CFieldServerMsg.cpp'
$protocolPath = Join-Path $root 'Lib_Network\s_CRanLifeVirtualMsg.h'
$x64MsgPath = 'D:\srcuf64bit\Lib_Network\s_CAgentServerMsg.cpp'
$coreHeaderPath = Join-Path $root 'Lib_Client\G-Logic\RanLife\RanLifeVirtualSession.h'

$header = [IO.File]::ReadAllText($headerPath)
$source = [IO.File]::ReadAllText($sourcePath)
$msgSource = [IO.File]::ReadAllText($msgSourcePath)
$populationSource = [IO.File]::ReadAllText($populationPath)
$fieldMsgSource = [IO.File]::ReadAllText($fieldMsgPath)
$protocolSource = [IO.File]::ReadAllText($protocolPath)
$x64MsgSource = [IO.File]::ReadAllText($x64MsgPath)
$coreHeader = [IO.File]::ReadAllText($coreHeaderPath)
$checks = 0

function Assert-Contains([string]$text, [string]$needle, [string]$label) {
    $script:checks++
    if ($text.IndexOf($needle, [StringComparison]::Ordinal) -lt 0) {
        throw "FAIL ${label}: missing '$needle'"
    }
}

Assert-Contains $header 'RanLife::VirtualSessionRegistry m_RanLifeVirtualSessions;' 'Agent owns registry'
Assert-Contains $header 'bool RanLifeVirtualReserve(' 'reserve API'
Assert-Contains $header 'bool RanLifeVirtualBindAgent(' 'bind API'
Assert-Contains $header 'bool RanLifeVirtualMarkReady(' 'ready API'
Assert-Contains $header 'bool RanLifeVirtualClose(' 'close API'
Assert-Contains $header 'bool RanLifeVirtualTeardown(' 'unified teardown API'
Assert-Contains $coreHeader 'const VirtualSessionRecord* FindByAgentClient' 'client-id lookup'
Assert-Contains $coreHeader 'VirtualRouteResult PostToAgentClient' 'client-id route'
Assert-Contains $coreHeader 'unsigned char payload[VIRTUAL_MAILBOX_PAYLOAD_LIMIT];' 'owned packet bytes'

$sendStart = $source.IndexOf('int CAgentServer::SendClient(', [StringComparison]::Ordinal)
$sendEnd = $source.IndexOf('// dwClient : Agent', $sendStart, [StringComparison]::Ordinal)
if ($sendStart -lt 0 -or $sendEnd -lt 0) { throw 'FAIL SendClient body bounds' }
$sendBody = $source.Substring($sendStart, $sendEnd - $sendStart)
Assert-Contains $sendBody 'IsRanLifeVirtualClientIDRange(dwClient)' 'virtual branch'
Assert-Contains $sendBody 'RanLifeVirtualRouteFeedback(dwClient, pBuffer)' 'mailbox interception'
$virtualBranch = $sendBody.IndexOf('IsRanLifeVirtualClientIDRange', [StringComparison]::Ordinal)
$socketBranch = $sendBody.IndexOf('m_pClientManager->SendClient', [StringComparison]::Ordinal)
$checks++
if ($virtualBranch -lt 0 -or $socketBranch -lt 0 -or $virtualBranch -gt $socketBranch) {
    throw 'FAIL virtual routing must precede socket SendClient'
}

$routeStart = $source.IndexOf('CAgentServer::RanLifeVirtualRouteFeedback(', [StringComparison]::Ordinal)
$routeEnd = $source.IndexOf('bool CAgentServer::RanLifeVirtualPop(', $routeStart, [StringComparison]::Ordinal)
if ($routeStart -lt 0 -or $routeEnd -lt 0) { throw 'FAIL route body bounds' }
$routeBody = $source.Substring($routeStart, $routeEnd - $routeStart)
Assert-Contains $routeBody 'message.AssignPayload(pBuffer, pMsg->dwSize)' 'bounded packet copy'
Assert-Contains $routeBody 'm_RanLifeVirtualSessions.PostToAgentClient' 'registry mailbox post'
Assert-Contains $source 'CHAT_TYPE_PRIVATE ) return RanLife::VIRTUAL_MESSAGE_WHISPER' 'whisper classification'
Assert-Contains $source 'return RanLife::VIRTUAL_MESSAGE_PARTY;' 'party classification'
Assert-Contains $source '!m_RanLifeVirtualSessions.FindByName(whisper->szName)' 'whisper loop guard'
Assert-Contains $source 'reply.emType = CHAT_TYPE_PRIVATE;' 'whisper response through normal chat'
Assert-Contains $source 'SNET_PARTY_LURE_TAR_ANS answer;' 'party invitation response'
Assert-Contains $source 'answer.emAnswer = EMPARTY_LURE_OK;' 'party invitation accepted'
Assert-Contains $source 'GLPVPTyrannyAgent::GetInstance().RequestPlayerRegister' 'tyranny event adapter'
Assert-Contains $source 'GLPVPSchoolWarsAgent::GetInstance().RequestPlayerRegister' 'school wars event adapter'
Assert-Contains $source 'GLPVPCaptureTheFlagAgent::GetInstance().RequestPlayerRegister' 'capture the flag event adapter'
Assert-Contains $source 'for ( DWORD checked=0; checked<16; ++checked )' 'bounded event cohort'
Assert-Contains $source '!pRecord || !pRecord->IsReady()' 'social and event ready gate'
Assert-Contains $source 'TyrannyRemoveParty(dwCharID)' 'party teardown'
Assert-Contains $source 'GLPVPEmperiumAgent::GetInstance().RequestPlayerCancelRegister' 'event teardown'
Assert-Contains $source 'return InsertLocalMsg(0, &request);' 'console command queue'
Assert-Contains $msgSource 'pMsg->bLocalOrigin && nmg->nType == NET_MSG_RANLIFE_AGENT_ADMIN_LOCAL' 'local admin origin gate'
Assert-Contains $msgSource 'nmg->nType == NET_MSG_RANLIFE_FIELD_READY' 'Field ready receive'
Assert-Contains $msgSource 'RanLifeVirtualMarkReady(' 'ready transition'
Assert-Contains $populationSource 'SRANLIFE_FIELD_READY ready' 'Field ready send'
Assert-Contains $populationSource 'field.SENDTOAGENT(&ready);' 'Field server route'
Assert-Contains $protocolSource 'DWORD dwGeneration;' 'generation-bound ready protocol'
Assert-Contains $source 'SRANLIFE_FIELD_READY_REQUEST request' 'Agent ready challenge'
Assert-Contains $source 'SRANLIFE_FIELD_OFFLINE offline' 'Agent coordinated Field teardown'
Assert-Contains $source 'SendAllChannel(&offline);' 'all-channel Field teardown route'
Assert-Contains $msgSource 'ready->dwGeneration == record->key.generation' 'stale ready rejection'
Assert-Contains $msgSource 'm_pClientManager->IsFieldOnline(dwClient)' 'Field sender validation'
Assert-Contains $fieldMsgSource 'dwClient != m_dwAgentSlot' 'Agent sender validation'
Assert-Contains $fieldMsgSource 'UnloadRanLifePersistentAI' 'coordinated Field unload'
$x64Other = $x64MsgSource.IndexOf('void CAgentServer::OtherMsgProcess')
$x64Ready = $x64MsgSource.IndexOf('NET_MSG_RANLIFE_FIELD_READY', $x64Other)
$checks++
if ($x64Other -lt 0 -or $x64Ready -lt $x64Other) {
    throw 'FAIL x64 ready packet must be handled by OtherMsgProcess'
}

$bindStart = $source.IndexOf('bool CAgentServer::RanLifeVirtualBindAgent(', [StringComparison]::Ordinal)
$bindEnd = $source.IndexOf('bool CAgentServer::RanLifeVirtualMarkReady(', $bindStart, [StringComparison]::Ordinal)
$bindBody = $source.Substring($bindStart, $bindEnd - $bindStart)
$checks++
if ($bindBody.IndexOf('m_pClientManager', [StringComparison]::Ordinal) -ge 0 -or
    $bindBody.IndexOf('socket', [StringComparison]::OrdinalIgnoreCase) -ge 0) {
    throw 'FAIL logical bind touched real client/socket state'
}

$closeStart = $source.IndexOf('bool CAgentServer::RanLifeVirtualClose(', [StringComparison]::Ordinal)
$closeEnd = $source.IndexOf('bool CAgentServer::IsRanLifeVirtualClient(', $closeStart, [StringComparison]::Ordinal)
$closeBody = $source.Substring($closeStart, $closeEnd - $closeStart)
$checks++
if ($closeBody.IndexOf('m_pClientManager', [StringComparison]::Ordinal) -ge 0 -or
    $closeBody.IndexOf('CloseClient', [StringComparison]::Ordinal) -ge 0) {
    throw 'FAIL logical close touched real client/socket state'
}

$heartbeatStart = $source.IndexOf('void CAgentServer::AgentSrvHeartBeatCheck(', [StringComparison]::Ordinal)
$heartbeatEnd = $source.IndexOf('void CAgentServer::UpdateClientState(', $heartbeatStart, [StringComparison]::Ordinal)
$heartbeatBody = $source.Substring($heartbeatStart, $heartbeatEnd - $heartbeatStart)
$skipCount = ([regex]::Matches($heartbeatBody, 'IsRanLifeVirtualClient\(dwN\)\s*\)\s*continue')).Count
$checks++
if ($skipCount -lt 4) { throw "FAIL heartbeat skips: expected 4, found $skipCount" }

Write-Host "Ran Life Virtual Agent source: PASS ($checks checks)"
