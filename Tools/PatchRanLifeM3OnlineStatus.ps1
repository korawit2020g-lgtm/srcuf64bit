param(
    [string[]]$Roots = @('D:\srcuf', 'D:\srcuf64bit')
)

$ErrorActionPreference = 'Stop'
$encoding = [Text.Encoding]::GetEncoding(874)

function Replace-Exact {
    param(
        [string]$Path,
        [string]$OldText,
        [string]$NewText
    )

    $old = $OldText -replace "`r?`n", "`r`n"
    $new = $NewText -replace "`r?`n", "`r`n"
    $content = [IO.File]::ReadAllText($Path, $encoding)
    $matches = ([regex]::Matches($content, [regex]::Escape($old))).Count
    if ($matches -ne 1) {
        throw "Expected exactly one source match in $Path, found $matches."
    }
    [IO.File]::WriteAllText($Path, $content.Replace($old, $new), $encoding)
}

foreach ($root in $Roots) {
    $commandPath = Join-Path $root 'Lib_Client\dxincommand.cpp'
    Replace-Exact $commandPath @'
		else if ( strCOMMAND=="/ranlife_create" ||
			strCOMMAND=="/ranlife_start" ||
			strCOMMAND=="/ranlife_stop" ||
			strCOMMAND=="/ranlife_status" )
'@ @'
		else if ( strCOMMAND=="/ranlife_create" ||
			strCOMMAND=="/ranlife_start" ||
			strCOMMAND=="/ranlife_stop" ||
			strCOMMAND=="/ranlife_status" ||
			strCOMMAND=="/ranlife_list" )
'@

    Replace-Exact $commandPath @'
			else
			{
				if ( strArray.GetSize() != 1 )
				{
					CInnerInterface::GetInstance().PrintConsoleText ( "Usage: /ranlife_stop or /ranlife_status" );
					return true;
				}
				NetMsg.dwAction = strCOMMAND=="/ranlife_stop" ?
					GLMSG::RANLIFE_GM_STOP : GLMSG::RANLIFE_GM_STATUS;
			}
'@ @'
			else if ( strCOMMAND=="/ranlife_list" )
			{
				if ( strArray.GetSize() < 1 || strArray.GetSize() > 2 )
				{
					CInnerInterface::GetInstance().PrintConsoleText ( "Usage: /ranlife_list [page 1-50]" );
					return true;
				}
				NetMsg.dwAction = GLMSG::RANLIFE_GM_LIST;
				NetMsg.dwCount = strArray.GetSize() == 2 ?
					(DWORD) atoi(strArray.GetAt(1).GetString()) : 1;
				if (!NetMsg.dwCount || NetMsg.dwCount > 50)
				{
					CInnerInterface::GetInstance().PrintConsoleText ( "RanLife : invalid list page" );
					return true;
				}
			}
			else
			{
				if ( strArray.GetSize() != 1 )
				{
					CInnerInterface::GetInstance().PrintConsoleText ( "Usage: /ranlife_stop or /ranlife_status" );
					return true;
				}
				NetMsg.dwAction = strCOMMAND=="/ranlife_stop" ?
					GLMSG::RANLIFE_GM_STOP : GLMSG::RANLIFE_GM_STATUS;
			}
'@

    $protocolPath = Join-Path $root 'Lib_Client\G-Logic\GLContrlServerMsg.h'
    Replace-Exact $protocolPath @'
		RANLIFE_GM_CREATE = 1,
		RANLIFE_GM_START,
		RANLIFE_GM_STOP,
		RANLIFE_GM_STATUS
'@ @'
		RANLIFE_GM_CREATE = 1,
		RANLIFE_GM_START,
		RANLIFE_GM_STOP,
		RANLIFE_GM_STATUS,
		RANLIFE_GM_LIST
'@

    $agentPath = Join-Path $root 'Lib_Network\s_CAgentServerMsg.cpp'
    Replace-Exact $agentPath @'
		const bool validSimple =
			(request->dwAction == GLMSG::RANLIFE_GM_STOP ||
			 request->dwAction == GLMSG::RANLIFE_GM_STATUS) &&
			!request->dwTemplateCharID && !request->dwCount && !request->dwRadius;
		if ((!validCreate && !validStart && !validSimple) ||
'@ @'
		const bool validSimple =
			(request->dwAction == GLMSG::RANLIFE_GM_STOP ||
			 request->dwAction == GLMSG::RANLIFE_GM_STATUS) &&
			!request->dwTemplateCharID && !request->dwCount && !request->dwRadius;
		const bool validList = request->dwAction == GLMSG::RANLIFE_GM_LIST &&
			!request->dwTemplateCharID && request->dwCount >= 1 &&
			request->dwCount <= 50 && !request->dwRadius;
		if ((!validCreate && !validStart && !validSimple && !validList) ||
'@

    Replace-Exact $agentPath @'
		if (request->dwAction == GLMSG::RANLIFE_GM_START &&
			!RanLifeVirtualOnlinePopulation(request->dwCount))
'@ @'
		if (request->dwAction == GLMSG::RANLIFE_GM_LIST)
		{
			const DWORD pageSize = 10;
			const DWORD total = m_RanLifeVirtualSessions.Count();
			const DWORD pages = total ? (total + pageSize - 1) / pageSize : 1;
			const DWORD page = request->dwCount;
			if (page > pages)
			{
				char invalidPage[CHAT_MSG_SIZE+1] = {0};
				_snprintf(invalidPage, CHAT_MSG_SIZE,
					"RanLife list page=%u is out of range; available=1-%u",
					page, pages);
				invalidPage[CHAT_MSG_SIZE] = 0;
				SendRanLifeGmText(*this, dwClient, invalidPage);
				return NET_OK;
			}

			char summary[CHAT_MSG_SIZE+1] = {0};
			_snprintf(summary, CHAT_MSG_SIZE,
				"RanLife online page=%u/%u sessions=%u online=%u ready=%u",
				page, pages, total, m_RanLifeVirtualSessions.OnlineCount(),
				m_RanLifeVirtualSessions.ReadyCount());
			summary[CHAT_MSG_SIZE] = 0;
			SendRanLifeGmText(*this, dwClient, summary);

			const DWORD first = (page - 1) * pageSize;
			const DWORD lastEntry = first + pageSize;
			DWORD found = 0;
			for (DWORD ordinal=0; ordinal<RanLife::VIRTUAL_SESSION_LIMIT; ++ordinal)
			{
				const RanLife::VirtualSessionRecord* record =
					m_RanLifeVirtualSessions.FindByUser(
						RANLIFE_VIRTUAL_USER_BASE + ordinal);
				if (!record) continue;
				const DWORD position = found++;
				if (position < first || position >= lastEntry) continue;

				PGLCHARAG actor = GLAgentServer::GetInstance().GetCharID(
					record->identity.charId);
				const bool ready = record->IsReady() && actor &&
					actor->m_dwCharID == record->identity.charId;
				const char* status = ready ? "ON" :
					(record->IsOnline() ? "WAIT" : "OFF");
				char line[CHAT_MSG_SIZE+1] = {0};
				_snprintf(line, CHAT_MSG_SIZE,
					"#%u %s %s Lv%u CharID=%u Field=%u",
					position + 1, record->identity.name, status,
					actor ? (DWORD)actor->m_wLevel : 0,
					record->identity.charId,
					ready ? record->binding.fieldServerId : 0);
				line[CHAT_MSG_SIZE] = 0;
				SendRanLifeGmText(*this, dwClient, line);
			}
			g_RanLifeGmLastCommand[dwGaeaID] = now;
			CConsoleMessage::GetInstance()->Write(
				"RanLife GM list: user=%u char=%u page=%u/%u sessions=%u online=%u ready=%u",
				pAdmin->m_dwUserID, pAdmin->m_dwCharID, page, pages, total,
				m_RanLifeVirtualSessions.OnlineCount(),
				m_RanLifeVirtualSessions.ReadyCount());
			return NET_OK;
		}

		if (request->dwAction == GLMSG::RANLIFE_GM_START &&
			!RanLifeVirtualOnlinePopulation(request->dwCount))
'@
}

Write-Output 'RanLife M3 online-list patch applied to both source roots.'
