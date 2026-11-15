$ErrorActionPreference = 'Stop'

$roots = @('D:\srcuf', 'D:\srcuf64bit')
$checks = 0

function Assert-Contains([string]$Text, [string]$Needle, [string]$Name) {
    $script:checks++
    if ($Text.IndexOf($Needle, [StringComparison]::Ordinal) -lt 0) {
        throw "FAIL ${Name}: missing '$Needle'"
    }
}

function Assert-NotContains([string]$Text, [string]$Needle, [string]$Name) {
    $script:checks++
    if ($Text.IndexOf($Needle, [StringComparison]::Ordinal) -ge 0) {
        throw "FAIL ${Name}: unexpected '$Needle'"
    }
}

function Assert-Match([string]$Text, [string]$Pattern, [string]$Name) {
    $script:checks++
    if ($Text -notmatch $Pattern) { throw "FAIL ${Name}: pattern '$Pattern'" }
}

function Slice-Between([string]$Text, [string]$Start, [string]$End, [string]$Name) {
    $startAt = $Text.IndexOf($Start, [StringComparison]::Ordinal)
    $endAt = $Text.IndexOf($End, $startAt + $Start.Length, [StringComparison]::Ordinal)
    if ($startAt -lt 0 -or $endAt -le $startAt) { throw "FAIL ${Name}: bounds" }
    return $Text.Substring($startAt, $endAt - $startAt)
}

foreach ($root in $roots) {
    $label = Split-Path -Leaf $root
    $net = [IO.File]::ReadAllText((Join-Path $root 'Lib_Network\s_NetGlobal.h'))
    $protocol = [IO.File]::ReadAllText((Join-Path $root 'Lib_Client\G-Logic\GLContrlServerMsg.h'))
    $client = [IO.File]::ReadAllText((Join-Path $root 'Lib_Client\dxincommand.cpp'))
    $agent = [IO.File]::ReadAllText((Join-Path $root 'Lib_Network\s_CAgentServerMsg.cpp'))
    $field = [IO.File]::ReadAllText((Join-Path $root 'Lib_Network\s_CFieldServerMsg.cpp'))
    $gaeaHeader = [IO.File]::ReadAllText((Join-Path $root 'Lib_Client\G-Logic\GLGaeaServer.h'))
    $population = [IO.File]::ReadAllText((Join-Path $root 'Lib_Client\G-Logic\RanLife\RanLifePopulationField.cpp'))

    Assert-Match $net 'NET_MSG_GM_RANLIFE_C2A\s*=\s*\(NET_MSG_GCTRL\s*\+\s*3193\)' "$label C2A id"
    Assert-Match $net 'NET_MSG_GM_RANLIFE_A2F\s*=\s*\(NET_MSG_GCTRL\s*\+\s*3194\)' "$label A2F id"
    Assert-Match $net 'NET_MSG_GM_RANLIFE_F2A\s*=\s*\(NET_MSG_GCTRL\s*\+\s*3195\)' "$label F2A id"
    $ids = [regex]::Matches($net, 'NET_MSG_[A-Z0-9_]+\s*=\s*\(NET_MSG_GCTRL\s*\+\s*(3193|3194|3195)\)')
    $checks++
    if ($ids.Count -ne 3) { throw "FAIL ${label}: RanLife message id collision count=$($ids.Count)" }

    Assert-Contains $protocol 'struct SNET_GM_RANLIFE_C2A' "$label C2A packet"
    Assert-Contains $protocol 'struct SNET_GM_RANLIFE_A2F' "$label A2F packet"
    Assert-Contains $protocol 'struct SNET_GM_RANLIFE_F2A' "$label F2A packet"
    Assert-Contains $protocol 'nmg.nType = NET_MSG_GM_RANLIFE_C2A;' "$label C2A constructor"
    Assert-Contains $protocol 'nmg.nType = NET_MSG_GM_RANLIFE_A2F;' "$label A2F constructor"
    Assert-Contains $protocol 'nmg.nType = NET_MSG_GM_RANLIFE_F2A;' "$label F2A constructor"
    Assert-Contains $protocol 'RANLIFE_GM_LIST' "$label list action"

    foreach ($command in @('/ranlife_create','/ranlife_start','/ranlife_stop','/ranlife_status','/ranlife_list')) {
        Assert-Contains $client $command "$label parser $command"
    }
    Assert-Contains $client 'UserPrivilegeRank(dwUSERLVL) < USER_MASTER' "$label client master hint"
    Assert-Contains $client 'GLMSG::SNET_GM_RANLIFE_C2A NetMsg;' "$label client packet"
    Assert-Contains $client 'NETSEND ( &NetMsg );' "$label client send"

    $c2a = Slice-Between $agent 'if (nmg->nType == NET_MSG_GM_RANLIFE_C2A)' '// Field sockets use completion keys in the mirrored range' "$label Agent C2A"
    Assert-Contains $c2a 'nmg->dwSize != sizeof(GLMSG::SNET_GM_RANLIFE_C2A)' "$label exact C2A size"
    Assert-Contains $c2a 'IsRanLifeVirtualClient(dwClient)' "$label reject virtual sender"
    Assert-Contains $c2a 'pAdmin->m_dwClientID != dwClient' "$label real client binding"
    Assert-Contains $c2a 'UserPrivilegeRank(pAdmin->m_dwUserLvl) < USER_MASTER' "$label authoritative master gate"
    Assert-Contains $c2a 'g_RanLifeGmPending' "$label pending operation gate"
    Assert-Contains $c2a '(DWORD)(now - last->second) < 500' "$label command throttle"
    Assert-Contains $c2a 'request->dwAction == GLMSG::RANLIFE_GM_LIST' "$label list validation"
    Assert-Contains $c2a 'request->dwCount <= 50' "$label list page bound"
    Assert-Contains $c2a 'record->IsReady() && actor' "$label list authoritative ready state"
    Assert-Contains $c2a 'const char* status = ready ? "ON"' "$label list online label"
    Assert-Contains $c2a 'RanLife online page=' "$label list summary"
    Assert-Contains $c2a 'SetRanLifeDesiredRange(scopedMode,firstIdentity,' "$label Agent commits scoped assignment"
    Assert-Contains $c2a 'SetRanLifeDesiredHunt(request->dwCount,request->dwTemplateCharID,' "$label Agent sparse school-aware hunt selection"
    Assert-NotContains $c2a 'RanLifeVirtualOnlineRange(firstIdentity,request->dwCount,targetField' "$label no synchronous cohort login"
    $legacyStart = Slice-Between $c2a 'if (request->dwAction == GLMSG::RANLIFE_GM_START)' 'if (request->dwAction == GLMSG::RANLIFE_GM_STOP &&' "$label legacy start rejection"
    Assert-Contains $legacyStart 'map-scoped SQL configuration is required' "$label legacy start explicitly rejects missing map role"
    Assert-Contains $legacyStart 'return NET_OK;' "$label rejected legacy start returns before dispatch"
    Assert-NotContains $legacyStart 'RanLifeVirtualOnline' "$label rejected legacy start cannot create shadows"
    Assert-Contains $c2a 'SendFieldSvr((int)pAdmin->m_dwCurFieldSvr' "$label targeted Field route"
    Assert-NotContains $c2a 'SendAllChannel(&fieldRequest)' "$label no broadcast control"
    $saveAt = $c2a.IndexOf('SetRanLifeDesiredRange(scopedMode,firstIdentity,', [StringComparison]::Ordinal)
    $queuedAt = $c2a.IndexOf('SQL assignment saved; randomized admission queued;', [StringComparison]::Ordinal)
    $sendAt = $c2a.IndexOf('SendFieldSvr((int)targetField,&fieldRequest', [StringComparison]::Ordinal)
    $checks++
    if ($saveAt -lt 0 -or $queuedAt -lt 0 -or $sendAt -lt 0 -or $saveAt -gt $queuedAt -or $queuedAt -gt $sendAt) {
        throw "FAIL ${label}: durable SQL commit must precede queued-admission feedback and subsequent dispatch code"
    }
    Assert-Contains $c2a 'StopRanLifeDesiredStates(' "$label stop commits inactive intent before dispatch"
    Assert-Contains $c2a 'SQL intent was not saved; runtime retained' "$label stop fails closed on SQL failure"

    $fieldDispatch = Slice-Between $agent '// Field sockets use completion keys in the mirrored range' 'if ( (dwClient < NET_RESERVED_SLOT)' "$label Field reply dispatch"
    Assert-Contains $fieldDispatch 'nmg->nType == NET_MSG_GM_RANLIFE_F2A' "$label F2A early dispatch"
    Assert-Contains $fieldDispatch 'nmg->nType == NET_MSG_RANLIFE_FIELD_READY' "$label ready early dispatch"
    Assert-Contains $fieldDispatch 'ServerMsgProcess(pMsg);' "$label server reply processor"

    $f2a = Slice-Between $agent 'if (nmg->nType == NET_MSG_GM_RANLIFE_F2A)' 'if (nmg->nType == NET_MSG_RANLIFE_FIELD_READY)' "$label Agent F2A"
    Assert-Contains $f2a 'pMsg->bLocalOrigin' "$label reject local feedback"
    Assert-Contains $f2a 'dwClient < NET_RESERVED_SLOT' "$label reserved Field slot source"
    Assert-Contains $f2a 'm_pClientManager->IsOnline(dwClient)' "$label reserved Field online"
    Assert-Contains $f2a 'm_pClientManager->GetSlotType(dwClient) == NET_SLOT_FLDSVR' "$label reserved Field type"
    Assert-Contains $f2a 'dwClient >= (DWORD)m_nMaxClient' "$label mirrored Field source"
    Assert-Contains $f2a 'm_pClientManager->IsFieldOnline(dwClient)' "$label Field source validation"
    Assert-Contains $f2a 'RanLife GM feedback rejected:' "$label feedback rejection diagnostics"
    Assert-Contains $f2a 'found->second.dwOperationID != feedback->dwOperationID' "$label operation correlation"
    Assert-Contains $f2a 'found->second.dwFieldServerID != feedback->dwFieldServerID' "$label Field correlation"
    Assert-Contains $f2a 'RanLifeSourceSlotMatches(dwClient,DWORD(m_nMaxClient),' "$label exact source Field and channel correlation"
    Assert-Contains $f2a 'else if (scopedStop) RanLifeVirtualOfflineMask(feedback->dwScopedMask,false);' "$label scoped stop acknowledges shadow only without Field unload broadcast"
    Assert-Match $f2a 'feedback->dwAction == GLMSG::RANLIFE_GM_START\s*&&\s*!feedback->bSuccess' "$label failed-start rollback"
    Assert-Contains $f2a 'feedback->dwAction == GLMSG::RANLIFE_GM_STOP && feedback->bSuccess' "$label stop-after-ack"
    Assert-Contains $f2a 'pAdmin->m_dwClientID == state.dwClientID' "$label feedback client binding"

    $lifecycle = Slice-Between $field 'if (nmg->nType == NET_MSG_RANLIFE_FIELD_READY_REQUEST ||' 'if (nmg->nType == NET_MSG_GM_RANLIFE_A2F)' "$label Field lifecycle"
    Assert-Contains $lifecycle 'dwClient != m_dwAgentSlot' "$label lifecycle Agent-only"
    Assert-Contains $lifecycle '!m_pClientManager->IsOnline(dwClient)' "$label lifecycle live Agent slot"
    Assert-NotContains $lifecycle 'dwClient >= NET_RESERVED_SLOT' "$label lifecycle dynamic Agent slot is allowed"
    Assert-Contains $lifecycle 'GetRanLifeDesiredState(request->dwUserNum,desired)!=DB_OK' "$label ready requires fresh committed intent"
    Assert-Contains $lifecycle 'desired.dwChannel!=DWORD(field.GetServerChannel())' "$label ready requires assigned channel"
    Assert-Contains $lifecycle 'desired.dwMapID!=actor->m_sMapID.dwID' "$label ready requires assigned map"
    $offline = $lifecycle.Substring($lifecycle.IndexOf('SRANLIFE_FIELD_OFFLINE* offline =',[StringComparison]::Ordinal))
    Assert-Contains $offline 'GetRanLifeDesiredState(offline->dwUserNum,desired)!=DB_OK' "$label offline fails closed on fresh SQL read failure"
    Assert-Contains $offline 'desired.bActive) return 0;' "$label newer active SQL start fences stale offline"
    $checks++
    if ($offline.IndexOf('GetRanLifeDesiredState') -gt $offline.IndexOf('field.UnloadRanLifePersistentAI')) {
        throw "FAIL ${label}: fresh desired-state fence must precede Field unload"
    }

    $a2f = Slice-Between $field 'if (nmg->nType == NET_MSG_GM_RANLIFE_A2F)' '// DB claim completions' "$label Field A2F"
    Assert-Contains $a2f 'dwClient != m_dwAgentSlot' "$label Agent-only Field command"
    Assert-Contains $a2f '!m_pClientManager->IsOnline(dwClient)' "$label live Agent slot"
    Assert-NotContains $a2f 'dwClient >= NET_RESERVED_SLOT' "$label dynamic Agent slot is allowed"
    Assert-Contains $a2f 'nmg->dwSize != sizeof(GLMSG::SNET_GM_RANLIFE_A2F)' "$label exact A2F size"
    Assert-Contains $a2f 'field.ProvisionRanLifePopulation' "$label create execution"
    Assert-Contains $a2f 'field.StartRanLifeMode(mode,request->dwFirstIdentity,request->dwCount,' "$label scoped start execution"
    $legacyFieldStart = Slice-Between $a2f 'case GLMSG::RANLIFE_GM_START:' 'case GLMSG::RANLIFE_GM_STOP:' "$label legacy Field start"
    Assert-Contains $legacyFieldStart 'ok = FALSE;' "$label Field independently rejects unscoped start"
    Assert-NotContains $legacyFieldStart 'StartRanLifeIntegratedPopulation' "$label no legacy Field start bypass"
    Assert-Contains $a2f 'field.StopRanLifeIntegratedPopulation' "$label stop execution"
    Assert-Contains $a2f 'field.QueryRanLifeIntegratedStatus' "$label status snapshot"
    Assert-Contains $a2f 'SendAgent(m_dwAgentSlot, &feedback)' "$label direct Field feedback route"
    Assert-Contains $a2f 'feedbackSend == NET_OK ? "sent" : "failed"' "$label Field feedback diagnostics"

    $agentHandshake = Slice-Between $field 'case NET_MSG_I_AM_AGENT' 'case NET_MSG_LOGIN_FB_SUB_OK_FIELD' "$label Field Agent handshake"
    Assert-Contains $agentHandshake 'm_dwAgentSlot = dwClient;' "$label Agent slot binding"
    Assert-Contains $agentHandshake 'SetSlotType(dwClient, NET_SLOT_AGENT);' "$label Agent slot type"
    Assert-Contains $agentHandshake 'SetSlotFieldAgent(dwClient, dwClient);' "$label Agent self route"
    Assert-Contains $agentHandshake 'SetSlotFieldClient(dwClient, dwClient);' "$label Agent peer route"

    Assert-Contains $gaeaHeader 'void QueryRanLifeIntegratedStatus' "$label status declaration"
    Assert-Contains $population 'dwRegistered = m_ranLifeHunts.RegisteredCount();' "$label registered snapshot"
    Assert-Contains $population 'dwRunning = m_ranLifeHunts.RunningCount();' "$label running snapshot"
}

Write-Host "Ran Life GM command source: PASS ($checks checks)"
