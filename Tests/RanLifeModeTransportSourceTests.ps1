$ErrorActionPreference='Stop'
$script:checks=0
function Check([bool]$Condition,[string]$Name) {
    $script:checks++
    if(-not $Condition){throw "FAIL: $Name"}
}
function Has([string]$Text,[string]$Needle,[string]$Name) { Check ($Text.Contains($Needle)) $Name }
function Lacks([string]$Text,[string]$Needle,[string]$Name) { Check (-not $Text.Contains($Needle)) $Name }
function Slice([string]$Text,[string]$Start,[string]$End) {
    $a=$Text.IndexOf($Start,[StringComparison]::Ordinal)
    if($a -lt 0){throw "Missing section: $Start"}
    $b=$Text.IndexOf($End,$a+$Start.Length,[StringComparison]::Ordinal)
    if($b -lt 0){throw "Missing section end: $End"}
    return $Text.Substring($a,$b-$a)
}
function Read([string]$Root,[string]$Rel) { [IO.File]::ReadAllText((Join-Path $Root $Rel)) }
$roots=@('D:\srcuf','D:\srcuf64bit')
$captured=@{}
foreach($root in $roots){
    $label=Split-Path -Leaf $root
    $client=Read $root 'Lib_Client\dxincommand.cpp'
    $protocol=[Text.Encoding]::GetEncoding(28591).GetString([IO.File]::ReadAllBytes((Join-Path $root 'Lib_Client\G-Logic\GLContrlServerMsg.h')))
    $header=Read $root 'Lib_Network\s_CAgentServer.h'
    $agent=Read $root 'Lib_Network\s_CAgentServer.cpp'
    $dispatch=Read $root 'Lib_Network\s_CAgentServerMsg.cpp'
    $field=Read $root 'Lib_Network\s_CFieldServerMsg.cpp'
    $maintenance=Read $root 'Lib_Client\G-Logic\RanLife\RanLifeIntegratedField.cpp'
    $marketPhase=Slice $maintenance 'case RANLIFE_PHASE_PRIVATE_MARKET:' 'default:'
    Has $marketPhase 'if (field.GetRanLifeDeployment(actor.GetRanLifeUserNum())) return false;' "$label explicit hunt never auto-opens temporary shop"
    Check ($marketPhase.IndexOf('GetRanLifeDeployment') -lt $marketPhase.IndexOf('TryOpenPrivateMarket')) "$label hunt guard precedes market mutation"
    $c2a=Slice $dispatch 'if (nmg->nType == NET_MSG_GM_RANLIFE_C2A)' '// Field sockets use completion keys'
    $reply=Slice $dispatch 'const SRANLIFE_GM_PENDING state = found->second;' 'if (nmg->nType == NET_MSG_RANLIFE_FIELD_READY)'
    $range=Slice $agent 'bool CAgentServer::RanLifeVirtualOnlineRange' 'void CAgentServer::RanLifeVirtualOfflinePopulation()'
    $selector=Slice $agent 'bool CAgentServer::RanLifeVirtualSelectHuntRange' 'bool CAgentServer::RanLifeVirtualOnlineRange'
    $scoped=Slice $c2a 'DWORD targetField=pAdmin->m_dwCurFieldSvr;' 'GLMSG::SNET_GM_RANLIFE_A2F fieldRequest;'
    $fieldDispatch=Slice $field 'if (nmg->nType == NET_MSG_GM_RANLIFE_A2F)' '// DB claim completions'
    $wireC2A=Slice $protocol 'struct SNET_GM_RANLIFE_C2A' 'struct SNET_GM_RANLIFE_A2F'
    $wireA2F=Slice $protocol 'struct SNET_GM_RANLIFE_A2F' 'struct SNET_GM_RANLIFE_F2A'
    $wireF2A=Slice $protocol 'struct SNET_GM_RANLIFE_F2A' '// Revert to default structure packing'
    Check ($protocol -match 'RANLIFE_GM_CREATE_AUTO,\s*RANLIFE_GM_HUNT_START,\s*RANLIFE_GM_SHOP_START,\s*RANLIFE_GM_AFK_START,\s*RANLIFE_GM_HUNT_STOP,\s*RANLIFE_GM_SHOP_STOP,\s*RANLIFE_GM_AFK_STOP') "$label append-only action order"
    Lacks $wireC2A 'dwFirstIdentity' "$label C2A unchanged size"
    Lacks $wireC2A 'dwScopedMask' "$label C2A has no server mask"
    Has $wireA2F 'DWORD dwFirstIdentity;' "$label Agent authoritative selection field"
    Has $wireA2F 'dwFirstIdentity(0)' "$label A2F legacy zero default"
    Has $wireF2A 'DWORD dwScopedMask[16];' "$label accepted identity mask"
    Has $wireF2A 'dwScopedMask[index]=0' "$label F2A legacy zero default"
    foreach($command in @('/ranlife_hunt','/ranlife_shop','/ranlife_afk','/ranlife_hunt_stop','/ranlife_shop_stop','/ranlife_afk_stop')) {
        Has $client ('strCOMMAND=="'+$command+'"') "$label scoped parser $command"
    }
    Has $client "if (*input<'0' || *input>'9') return false;" "$label strict decimal parser"
    Has $client 'parsed>(maximum-digit)/10' "$label decimal overflow bound"
    Has $client '0,65534,mainID' "$label map main bound"
    Has $client '0,65534,subID' "$label map sub bound"
    Has $client 'mainID | (subID<<16)' "$label map wire packing"
    Has $client '1,450,NetMsg.dwCount' "$label hunter capacity"
    Has $client '1,25,NetMsg.dwCount' "$label town capacity"
    Lacks $client 'if (start) { if (strArray.GetSize()==1) NetMsg.dwCount=25; NetMsg.dwRadius=150; }' "$label town has no combat radius"
    foreach($legacy in @('/ranlife_start','/ranlife_stop','/ranlife_create','/ranlife_create_auto','/ranlife_status','/ranlife_list')) { Has $client $legacy "$label legacy parser $legacy" }
    Has $c2a 'pMsg->bLocalOrigin' "$label reject locally forged GM packet"
    Has $c2a 'IsRanLifeVirtualClient(dwClient)' "$label reject AI GM sender"
    Has $c2a 'nmg->dwSize != sizeof(GLMSG::SNET_GM_RANLIFE_C2A)' "$label exact client packet size"
    Has $c2a 'pAdmin->m_dwClientID != dwClient' "$label real GM connection binding"
    Has $c2a 'UserPrivilegeRank(pAdmin->m_dwUserLvl) < USER_MASTER' "$label authoritative master gate"
    Has $c2a '(DWORD)(now - last->second) < 500' "$label throttle retained"
    Has $c2a '(DWORD)(now - pending->second.dwStartedTick) < 30000' "$label pending timeout retained"
    Has $c2a 'Preserve the population' "$label timeout not failure proof"
    Has $c2a 'another GM mutation is awaiting Field acknowledgement' "$label cross-GM mutation serialization"
    Has $c2a 'mutation->second.dwAction==GLMSG::RANLIFE_GM_STATUS' "$label status does not block other GMs"
    Has $c2a 'g_RanLifeGmPending.erase(mutation++);' "$label expired correlations invalidated only"
    Check ($c2a.IndexOf('RANLIFE_GM_PENDING_MAP::iterator mutation') -lt $c2a.IndexOf('SetRanLifeDesiredRange(scopedMode,firstIdentity,')) "$label cross-GM gate precedes durable assignment mutation"
    $mutationGate=Slice $c2a 'RANLIFE_GM_PENDING_MAP::iterator mutation' 'if (request->dwAction == GLMSG::RANLIFE_GM_START)'
    Lacks $mutationGate 'RanLifeVirtualOffline' "$label expired mutation never tears down sessions"
    $legacyStart=Slice $c2a 'if (request->dwAction == GLMSG::RANLIFE_GM_START)' 'if (request->dwAction == GLMSG::RANLIFE_GM_STOP &&'
    Has $legacyStart 'map-scoped SQL configuration is required' "$label legacy unscoped start explicitly rejects"
    Has $legacyStart 'return NET_OK;' "$label legacy start returns before runtime mutation"
    Lacks $legacyStart 'RanLifeVirtualOnline' "$label legacy start cannot create unassigned sessions"
    Has $scoped 'GetFieldServer(mutableMap)' "$label map-owned Field route"
    Has $scoped 'targetField>=FIELDSERVER_MAX' "$label unregistered map rejected"
    Has $c2a 'SendFieldSvr((int)targetField,&fieldRequest,pAdmin->m_nChannel)' "$label scoped channel route"
    Has $c2a 'SendFieldSvr((int)pAdmin->m_dwCurFieldSvr,&fieldRequest,pAdmin->m_nChannel)' "$label legacy Field route retained"
    Lacks $c2a 'SendAllChannel(&fieldRequest)' "$label no broadcast control"
    Has $scoped 'db->SetRanLifeDesiredHunt(request->dwCount,request->dwTemplateCharID,' "$label SQL chooses sparse school-aware hunt cohort"
    Has $scoped 'SetRanLifeDesiredRange(scopedMode,firstIdentity,' "$label scoped start persists intent"
    Has $scoped 'targetField,DWORD(pAdmin->m_nChannel),scopedMode,request->dwTemplateCharID' "$label scoped stop persists exact Field channel role and map"
    Lacks $scoped 'RanLifeVirtualOnlineRange' "$label GM start never logs in an entire cohort synchronously"
    Check ($c2a.IndexOf('StopRanLifeDesiredStates(') -lt $c2a.IndexOf('GLMSG::SNET_GM_RANLIFE_A2F fieldRequest;')) "$label durable global stop precedes Field dispatch"
    Has $scoped 'SQL assignment saved; randomized admission queued; use /ranlife_status' "$label committed startup retains randomized durable retry intent"
    Has $scoped 'g_RanLifeDesiredAgents[this].attempted=false;' "$label scoped assignment refreshes restore snapshot"
    Has $scoped 'SQL intent was not saved; runtime retained' "$label failed SQL stop retains runtime"
    Lacks $scoped 'DesiredActive=0' "$label startup failure never clears SQL assignment inline"
    Lacks $scoped 'RanLifeVirtualOfflineMask' "$label asynchronous startup has no guessed synchronous rollback"
    Lacks $scoped 'RanLifeVirtualOfflinePopulation' "$label partial online never global teardown"
    Has $c2a 'else if (scopedStart) RanLifeVirtualOfflineMask(newlyCreated,false);' "$label send failure scoped rollback"
    Has $c2a 'state.dwNewlyCreatedMask[maskWord]=newlyCreated[maskWord]' "$label retain created session bitmap"
    Has $c2a 'fieldRequest.dwFirstIdentity=firstIdentity;' "$label Field gets authoritative first"
    Has $selector 'count>450' "$label free selection bound"
    Has $selector 'identity.dwUserNum>=20050 && identity.dwUserNum<=20499' "$label hunt pool disjoint"
    Has $selector '!m_RanLifeVirtualSessions.FindByUser(identity.dwUserNum)' "$label occupied sessions not reused for hunt"
    Has $selector 'consecutive=available[ordinal] ? consecutive+1 : 0;' "$label contiguous free range"
    Has $selector 'ListRanLifeDesiredStates(desired,TRUE)' "$label hunt selector excludes durable assignments even without shadows"
    Has $selector 'available[desired[i].dwUserNum-20000]=false;' "$label assigned hunt identity never reused"
    Has $range 'identity.dwUserNum<firstIdentity || identity.dwUserNum-firstIdentity>=count' "$label full registry filtered before online"
    Has $range 'identity.dwCharNum!=identity.dwUserNum' "$label reserved identity equality"
    Has $range '!existing->IsReady() || existing->binding.fieldServerId!=fieldID' "$label WAIT or other Field not reassigned"
    Has $range 'actor->m_nChannel!=channel' "$label other channel not reassigned"
    Has $range 'data.m_sSaveMapID=SNATIVEID(mapID);' "$label new shadow target map"
    Has $range 'RANLIFE_VIRTUAL_CLIENT_BASE+key.slot,channel,gaeaID' "$label shadow owns target channel"
    Has $range 'newlyCreatedMask[ordinal/32]|=DWORD(1)<<(ordinal%32)' "$label only new session tracked"
    Has $range 'RanLifeVirtualTeardown(key,notifyField)' "$label scoped canonical lifecycle teardown"
    Lacks $range 'RanLifeVirtualOfflinePopulation' "$label range helper no global teardown"
    Has $reply 'invalid scoped identity mask' "$label malformed feedback mask rejected"
    Has $reply 'record->binding.fieldServerId!=state.dwFieldServerID' "$label scoped feedback Field ownership"
    Has $reply 'scopedActor->m_nChannel!=state.nChannel' "$label scoped feedback channel ownership"
    Has $reply 'state.dwNewlyCreatedMask[word] & ~feedback->dwScopedMask[word]' "$label start rollback excludes accepted and old"
    Has $reply 'RanLifeVirtualOfflineMask(rejectedNew,false)' "$label rejected new shadows never unload stale Field actors"
    Has $agent 'if (notifyField) SendAllChannel(&offline);' "$label Agent-only rollback broadcast guard"
    Has $header 'bool notifyField = true' "$label legacy teardown still notifies Field by default"
    Has $reply 'else if (scopedStop) RanLifeVirtualOfflineMask(feedback->dwScopedMask,false);' "$label partial stop drops acknowledged shadows without rebroadcasting Field unload"
    Has $reply 'RanLifeSourceSlotMatches(dwClient,DWORD(m_nMaxClient),' "$label feedback binds source socket to exact assigned channel and Field"
    Has $reply 'Mode=%s map=%u/%u accepted=%u requested=%u' "$label start feedback scoped count"
    Has $reply 'Mode=%s map=%u/%u unloaded=%u' "$label stop feedback unloaded count"
    Has $reply 'ordinal<500' "$label feedback excludes unused bitmap bits"
    Check ($reply.IndexOf('else if (scopedStop) RanLifeVirtualOfflineMask') -lt $reply.IndexOf('else if (feedback->dwAction == GLMSG::RANLIFE_GM_START')) "$label scoped reply isolated from legacy teardown"
    Has $fieldDispatch 'dwClient != m_dwAgentSlot' "$label Field accepts live Agent only"
    Has $fieldDispatch '!m_pClientManager->IsOnline(dwClient)' "$label live Agent required"
    Has $fieldDispatch 'nmg->dwSize != sizeof(GLMSG::SNET_GM_RANLIFE_A2F)' "$label paired server wire exact size"
    Has $fieldDispatch 'if (!scopedStart && !scopedStop && request->dwFirstIdentity) return NET_ERROR;' "$label legacy first must zero"
    Has $fieldDispatch 'DWORD scopedMask[16]={0};' "$label legacy response mask zero"
    Has $fieldDispatch 'request->dwFirstIdentity<first || request->dwFirstIdentity>last' "$label Field pool lower upper bounds"
    Has $fieldDispatch 'request->dwCount>last+1-request->dwFirstIdentity' "$label Field contiguous range bound"
    Has $fieldDispatch 'mode!=1 && map!=SNATIVEID(22,0)' "$label town map22 only"
    Has $fieldDispatch '(mode==1 ? request->dwRadius<50 || request->dwRadius>300 : request->dwRadius!=0)' "$label town radius zero and hunt bounded"
    Has $fieldDispatch 'field.StartRanLifeMode(mode,request->dwFirstIdentity,request->dwCount,' "$label authoritative start API"
    $legacyFieldStart=Slice $fieldDispatch 'case GLMSG::RANLIFE_GM_START:' 'case GLMSG::RANLIFE_GM_STOP:'
    Has $legacyFieldStart 'ok = FALSE;' "$label Field independently rejects unassigned legacy start"
    Lacks $legacyFieldStart 'StartRanLifeIntegratedPopulation' "$label legacy Field path cannot bypass SQL-scoped start"
    Has $fieldDispatch 'field.StopRanLifeMode(mode,request->dwTemplateCharID,scopedMask)' "$label scoped stop API"
    Has $fieldDispatch 'feedback.dwScopedMask[maskWord]=scopedMask[maskWord]' "$label Field authoritative accepted mask"
    Has $header 'RanLifeVirtualOnlineRange' "$label lifecycle declaration"
    $captured[$label]=@($selector,$range)
}
foreach($rel in @('Lib_Client\dxincommand.cpp','Lib_Client\G-Logic\GLContrlServerMsg.h','Lib_Network\s_CAgentServer.h','Lib_Network\s_CAgentServerMsg.cpp','Lib_Network\s_CFieldServerMsg.cpp')) {
    Check ((Get-FileHash -LiteralPath (Join-Path $roots[0] $rel)).Hash -eq (Get-FileHash -LiteralPath (Join-Path $roots[1] $rel)).Hash) "transport mirror $rel"
}
Check ($captured['srcuf'][0] -ceq $captured['srcuf64bit'][0]) 'selector mirrors; unrelated x64 guards preserved'
Check ($captured['srcuf'][1] -ceq $captured['srcuf64bit'][1]) 'range lifecycle mirrors; unrelated x64 guards preserved'
Write-Host "RanLife mode transport source: PASS ($script:checks checks); source-contract validation only, not a network/runtime test"
