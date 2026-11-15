#include "StdAfx.h"
#include "GLAbyssInvasionAgent.h"
#include "GLAgentServer.h"
#include "GLAGLandMan.h"
#include "GLParty.h"
#include "GLMonsterHuntAgent.h"
#include "Global260WaveQuest.h"

GLAbyssInvasionAgent::GLAbyssInvasionAgent() : m_bLoaded(FALSE) {}

GLAbyssInvasionAgent& GLAbyssInvasionAgent::GetInstance()
{
	static GLAbyssInvasionAgent instance;
	return instance;
}

BOOL GLAbyssInvasionAgent::LoadEvent( const char* szFile )
{
	if ( !m_mapRoom.empty() ) { m_bEnabled=FALSE; FrameMove(0.0f); }
	m_mapRoom.clear();
	m_bLoaded=Load(szFile?szFile:"AbyssInvasion.ini") && IsEnabled();
	CDebugSet::ToFileWithTime("_abyssinvasion.txt","Agent config loaded:%d file:%s map:%u,%u entry:%u reset:%u",
		m_bLoaded,szFile?szFile:"AbyssInvasion.ini",m_sMap.wMainID,m_sMap.wSubID,
		m_byDailyEntryLimit,m_byDailyResetLimit);
	return m_bLoaded;
}

BOOL GLAbyssInvasionAgent::StartTestRoom( DWORD dwGaeaID )
{
	BYTE result=0;
	return StartRoom(dwGaeaID,FALSE,&result);
}

BOOL GLAbyssInvasionAgent::StartRoom( DWORD dwGaeaID, BOOL bConsumeDaily, BYTE* pResult )
{
	if ( pResult ) *pResult=0;
	CDebugSet::ToFileWithTime("_abyssinvasion.txt","GM StartTestRoom request gaea:%u loaded:%d",dwGaeaID,m_bLoaded);
	if ( !m_bLoaded || !IsEnabled() )
	{
		CDebugSet::ToFileWithTime("_abyssinvasion.txt","GM StartTestRoom rejected reason:config-not-loaded gaea:%u",dwGaeaID);
		return FALSE;
	}
	PGLCHARAG pLeader=GLAgentServer::GetInstance().GetChar(dwGaeaID);
	if ( !pLeader )
	{
		CDebugSet::ToFileWithTime("_abyssinvasion.txt","GM StartTestRoom rejected reason:character-not-found gaea:%u",dwGaeaID);
		return FALSE;
	}
	if ( pLeader->m_wLevel<m_wLevelReq )
	{
		if ( pResult ) *pResult=2;
		CDebugSet::ToFileWithTime("_abyssinvasion.txt","GM StartTestRoom rejected reason:level-low char:%u level:%u required:%u",pLeader->m_dwCharID,pLeader->m_wLevel,m_wLevelReq);
		return FALSE;
	}
	std::vector<DWORD> chars;
	std::vector<DWORD> users;
	DWORD roomKey=0x80000000UL|(pLeader->m_dwCharID&0x7fffffffUL);
	DWORD partyID=pLeader->GetPartyID();
	if ( partyID!=PARTY_NULL )
	{
		GLPARTY* pParty=GLAgentServer::GetInstance().GetParty(partyID);
		if ( !pParty )
		{
			CDebugSet::ToFileWithTime("_abyssinvasion.txt","GM StartTestRoom rejected reason:party-not-found party:%u",partyID);
			return FALSE;
		}
		if ( !pParty->ISMASTER(dwGaeaID) )
		{
			CDebugSet::ToFileWithTime("_abyssinvasion.txt","GM StartTestRoom rejected reason:not-party-master party:%u gaea:%u",partyID,dwGaeaID);
			return FALSE;
		}
		if ( pParty->GETNUMBER()<m_byMinimumParty )
		{
			CDebugSet::ToFileWithTime("_abyssinvasion.txt","GM StartTestRoom rejected reason:party-too-small party:%u members:%u required:%u",partyID,pParty->GETNUMBER(),m_byMinimumParty);
			return FALSE;
		}
		roomKey=partyID;
		for ( GLPARTY::MEMBER_ITER it=pParty->m_cMEMBER.begin(); it!=pParty->m_cMEMBER.end(); ++it )
		{
			PGLCHARAG pMember=GLAgentServer::GetInstance().GetChar(*it);
			if ( !pMember || pMember->m_wLevel<m_wLevelReq )
			{
				CDebugSet::ToFileWithTime("_abyssinvasion.txt","GM StartTestRoom rejected reason:member-invalid-or-level-low party:%u gaea:%u",partyID,*it);
				return FALSE;
			}
			chars.push_back(pMember->m_dwCharID); users.push_back(pMember->m_dwUserID);
		}
	}
	else
	{
		if ( m_byMinimumParty>1 )
		{
			CDebugSet::ToFileWithTime("_abyssinvasion.txt","GM StartTestRoom rejected reason:party-required char:%u required:%u",pLeader->m_dwCharID,m_byMinimumParty);
			return FALSE;
		}
		chars.push_back(pLeader->m_dwCharID); users.push_back(pLeader->m_dwUserID);
	}
	/* A character remains locked to Monster Hunt from room creation until that
	   room is fully ended/rolled back, even if the character disconnects or is
	   temporarily outside its instance.  Reject before creating an instance or
	   consuming a daily entry. */
	for ( size_t i=0; i<chars.size(); ++i )
	{
		if ( IsRoomMember(chars[i]) )
		{
			if ( pResult ) *pResult=3;
			return FALSE;
		}
		if ( GLMonsterHuntAgent::GetInstance().IsRoomMember(chars[i]) )
		{
			if ( pResult ) *pResult=3;
			CDebugSet::ToFileWithTime("_abyssinvasion.txt",
				"StartRoom rejected reason:member-in-monster-hunt char:%u",chars[i]);
			return FALSE;
		}
	}
	if ( m_mapRoom.find(roomKey)!=m_mapRoom.end() )
	{
		if ( pResult ) *pResult=3;
		CDebugSet::ToFileWithTime("_abyssinvasion.txt","GM StartTestRoom rejected reason:room-already-exists key:%u",roomKey);
		return FALSE;
	}
	GUID entryReceipt;
	if (FAILED(CoCreateGuid(&entryReceipt))) return FALSE;
	SNATIVEID roomMap;
	if ( !GLAgentServer::GetInstance().PrepareAbyssInvasionRoom(m_sMap,dwGaeaID,partyID,roomMap) )
	{
		CDebugSet::ToFileWithTime("_abyssinvasion.txt","GM StartTestRoom rejected reason:prepare-instance-failed base-map:%u,%u gate:%u",m_sMap.wMainID,m_sMap.wSubID,m_wEntryGate);
		return FALSE;
	}
	if ( bConsumeDaily )
	{
		GLDBMan* pDB=GLAgentServer::GetInstance().GetDBMan();
		if ( !pDB || pDB->AbyssInvasionConsumeParty(users,m_byDailyEntryLimit,entryReceipt)!=1 )
		{
			GLAgentServer::GetInstance().DestroyAbyssInvasionRoom(roomMap);
			if ( pResult ) *pResult=4;
			return FALSE;
		}
	}
	/* /pvp abyss is a GM-only development entry.  It must not consume the
	   production three-per-day account allowance while waves are being tuned. */
	ABYSS_AGENT_ROOM room;
	room.entryReceipt=entryReceipt; room.dwRoomKey=roomKey; room.sRoomMap=roomMap;
	room.fRemain=(float)m_dwBattleTime; room.vecChar=chars; room.vecUser=users; room.bDailyConsumed=bConsumeDaily;
	room.fLifetimeRemain=(float)m_dwBattleTime+(float)m_dwExitDelay+30.0f;
	m_mapRoom[roomKey]=room;
	for ( size_t i=0; i<chars.size(); ++i )
	{
		PGLCHARAG pMember=GLAgentServer::GetInstance().GetCharID(chars[i]);
		if ( pMember ) GLAgentServer::GetInstance().EnterAbyssInvasionRoom(pMember->m_dwGaeaID,m_sMap,roomMap,m_wEntryGate,i==0?TRUE:FALSE);
	}
	CDebugSet::ToFileWithTime("_abyssinvasion.txt","Test room pending key:%u map:%u,%u members:%u",
		roomKey,roomMap.wMainID,roomMap.wSubID,(DWORD)chars.size());
	if ( pResult ) *pResult=1;
	return TRUE;
}

ABYSS_AGENT_ROOM* GLAbyssInvasionAgent::FindRoomByChar( DWORD dwCharID )
{
	for ( ABYSS_AGENT_ROOM_MAP::iterator it=m_mapRoom.begin(); it!=m_mapRoom.end(); ++it )
		if ( std::find(it->second.vecChar.begin(),it->second.vecChar.end(),dwCharID)!=it->second.vecChar.end() ) return &it->second;
	return NULL;
}

void GLAbyssInvasionAgent::SendInfo( DWORD dwGaeaID )
{
	PGLCHARAG pChar=GLAgentServer::GetInstance().GetChar(dwGaeaID);
	if ( !pChar )
	{
		CDebugSet::ToFileWithTime("_abyssinvasion.txt","Agent SendInfo rejected gaea:%u reason:character-not-found",dwGaeaID);
		return;
	}
	GLMSG::SNETPC_ABYSS_INFO_FB fb;
	fb.bEnabled=(m_bLoaded && IsEnabled());
	fb.wLevelReq=m_wLevelReq;
	fb.byEntryLimit=m_byDailyEntryLimit;
	fb.byResetLimit=m_byDailyResetLimit;
	fb.bResetUnlimited=m_bResetUnlimited;
	fb.wWaveCount=(WORD)m_vecWave.size();
	ABYSS_AGENT_ROOM* pRoom=FindRoomByChar(pChar->m_dwCharID);
	if ( pRoom )
	{
		fb.bInRoom=TRUE; fb.bRoomActive=pRoom->bActive;
		fb.wWave=pRoom->wWave;
		fb.dwRemain=(DWORD)(pRoom->fRemain>0?pRoom->fRemain:0);
	}
	int entry=0,reset=0;
	GLDBMan* pDB=GLAgentServer::GetInstance().GetDBMan();
	if ( IsEnabled() && m_bLoaded && pDB && pDB->AbyssInvasionGetDaily(pChar->m_dwUserID,m_byDailyEntryLimit,m_byDailyResetLimit,m_bResetUnlimited,entry,reset)==0 )
	{
		fb.byEntryRemain=(BYTE)entry; fb.byResetRemain=(BYTE)reset;
	}
	CDebugSet::ToFileWithTime("_abyssinvasion.txt","Agent SendInfo gaea:%u client:%u char:%u user:%u enabled:%d entry:%u/%u reset:%u/%u level:%u room:%d active:%d remain:%u",
		dwGaeaID,pChar->m_dwClientID,pChar->m_dwCharID,pChar->m_dwUserID,fb.bEnabled,
		fb.byEntryRemain,fb.byEntryLimit,fb.byResetRemain,fb.byResetLimit,fb.wLevelReq,
		fb.bInRoom,fb.bRoomActive,fb.dwRemain);
	GLAgentServer::GetInstance().SENDTOCLIENT(pChar->m_dwClientID,&fb);
}

void GLAbyssInvasionAgent::HandleWaveState( const GLMSG::SNETPC_ABYSS_WAVE_STATE& state )
{
	ABYSS_AGENT_ROOM* pRoom=NULL;
	for ( ABYSS_AGENT_ROOM_MAP::iterator it=m_mapRoom.begin(); it!=m_mapRoom.end(); ++it )
	{
		if ( it->second.sRoomMap==state.sRoomMap ) { pRoom=&it->second; break; }
	}
	if ( !pRoom ) return;
	pRoom->wWave=state.wWave;
	pRoom->fRemain=(float)state.dwRemain;
	CDebugSet::ToFileWithTime("_abyssinvasion.txt","Agent wave state map:%u,%u wave:%u/%u remain:%u",
		state.sRoomMap.wMainID,state.sRoomMap.wSubID,state.wWave,state.wWaveCount,state.dwRemain);
	for ( size_t i=0; i<pRoom->vecChar.size(); ++i )
	{
		PGLCHARAG pChar=GLAgentServer::GetInstance().GetCharID(pRoom->vecChar[i]);
		if ( pChar ) SendInfo(pChar->m_dwGaeaID);
	}
}

void GLAbyssInvasionAgent::HandleRoomAck( const GLMSG::SNETPC_ABYSS_ROOM_ACK& ack )
{
	if ( !m_bLoaded || !IsEnabled() )
	{
		for ( ABYSS_AGENT_ROOM_MAP::iterator it=m_mapRoom.begin(); it!=m_mapRoom.end(); ++it )
			if ( it->second.sRoomMap==ack.sRoomMap &&
				std::find(it->second.vecChar.begin(),it->second.vecChar.end(),ack.dwCharID)!=it->second.vecChar.end() )
			{ RollbackRoom(it->first,"feature disabled before ACK"); return; }
		return;
	}
	ABYSS_AGENT_ROOM_MAP::iterator found=m_mapRoom.end();
	for ( ABYSS_AGENT_ROOM_MAP::iterator it=m_mapRoom.begin(); it!=m_mapRoom.end(); ++it )
		if ( it->second.sRoomMap==ack.sRoomMap ) { found=it; break; }
	if ( found==m_mapRoom.end() || found->second.bActive ) return;
	if ( std::find(found->second.vecChar.begin(),found->second.vecChar.end(),ack.dwCharID)==found->second.vecChar.end() ) return;
	if ( !ack.bSuccess ) { RollbackRoom(found->first,"field rejected room entry"); return; }
	found->second.setAck.insert(ack.dwCharID);
	if ( found->second.setAck.size()<found->second.vecChar.size() ) return;
	Global260WaveQuest::Start start; start.dwRoomKey=found->first; start.sRoomMap=found->second.sRoomMap;
	start.receipt=found->second.entryReceipt; start.production=found->second.bDailyConsumed;
	if ( found->second.vecChar.empty() || found->second.vecChar.size()>Global260WaveQuest::MaxMembers ||
		found->second.vecChar.size()!=found->second.vecUser.size() )
	{ RollbackRoom(found->first,"invalid admitted roster"); return; }
	start.count=(DWORD)found->second.vecChar.size();
	for ( DWORD i=0; i<start.count; ++i )
	{
		start.members[i].character=found->second.vecChar[i];
		start.members[i].account=found->second.vecUser[i];
	}
	PGLCHARAG pChar=GLAgentServer::GetInstance().GetCharID(found->second.vecChar[0]);
	if ( !Global260WaveQuest::Valid(start) || !pChar )
	{ RollbackRoom(found->first,"invalid run identity or disconnected leader"); return; }
	found->second.bActive=TRUE; found->second.fRemain=(float)m_dwBattleTime;
	found->second.fLifetimeRemain=(float)m_dwBattleTime+(float)m_dwExitDelay+30.0f;
	GLAgentServer::GetInstance().SENDTOFIELDSVR(pChar->m_nChannel,pChar->m_dwCurFieldSvr,&start);
	CDebugSet::ToFileWithTime("_abyssinvasion.txt","Room active key:%u map:%u,%u members:%u",
		found->first,ack.sRoomMap.wMainID,ack.sRoomMap.wSubID,(DWORD)found->second.vecChar.size());
}

BOOL GLAbyssInvasionAgent::MoveCharacter( DWORD dwCharID, SNATIVEID sMapID, WORD wGateID )
{
	PGLCHARAG pChar=GLAgentServer::GetInstance().GetCharID(dwCharID);
	GLAGLandMan* pLand=GLAgentServer::GetInstance().GetByMapID(sMapID);
	if ( !pChar || !pLand || (!IsEnabled() && sMapID!=m_sOutMap) ) return FALSE;
	DxLandGateMan* pGateMan=pLand->GetLandGateMan();
	PDXLANDGATE pGate=pGateMan?pGateMan->FindLandGate(wGateID):NULL;
	if ( !pGate ) return FALSE;
	GLMSG::SNETPC_ABYSS_MAP_MOVE msg;
	msg.dwCharID=dwCharID; msg.sMapID=sMapID;
	msg.vPos=pGate->GetGenPos(DxLandGate::GEN_RENDUM);
	GLAgentServer::GetInstance().SENDTOFIELDSVR(pChar->m_nChannel,pChar->m_dwCurFieldSvr,&msg);
	return TRUE;
}

void GLAbyssInvasionAgent::HandleRoomEnd( const GLMSG::SNETPC_ABYSS_ROOM_END& end )
{
	ABYSS_AGENT_ROOM_MAP::iterator it=m_mapRoom.find(end.dwRoomKey);
	if ( it==m_mapRoom.end() || it->second.sRoomMap!=end.sRoomMap ) return;
	ABYSS_AGENT_ROOM room=it->second;
	DWORD moved=0;
	for ( size_t i=0; i<room.vecChar.size(); ++i )
		if ( MoveCharacter(room.vecChar[i],m_sOutMap,m_wOutGate) ) ++moved;
	m_mapRoom.erase(it);
	GLAgentServer::GetInstance().DestroyAbyssInvasionRoom(room.sRoomMap);
	CDebugSet::ToFileWithTime("_abyssinvasion.txt",
		"Room ended key:%u map:%u,%u moved:%u/%u exit:%u,%u gate:%u",
		end.dwRoomKey,end.sRoomMap.wMainID,end.sRoomMap.wSubID,moved,(DWORD)room.vecChar.size(),
		m_sOutMap.wMainID,m_sOutMap.wSubID,m_wOutGate);
}

void GLAbyssInvasionAgent::RollbackRoom( DWORD dwRoomKey, const char* szReason )
{
	ABYSS_AGENT_ROOM_MAP::iterator it=m_mapRoom.find(dwRoomKey); if ( it==m_mapRoom.end() ) return;
	ABYSS_AGENT_ROOM room=it->second;
	int refund=0;
	if ( room.bDailyConsumed )
	{
		GLDBMan* pDB=GLAgentServer::GetInstance().GetDBMan();
		refund=pDB?pDB->AbyssInvasionRefundParty(room.vecUser,room.entryReceipt):-1;
	}
	for ( size_t i=0; i<room.vecChar.size(); ++i ) MoveCharacter(room.vecChar[i],m_sOutMap,m_wOutGate);
	m_mapRoom.erase(it); GLAgentServer::GetInstance().DestroyAbyssInvasionRoom(room.sRoomMap);
	CDebugSet::ToFileWithTime("_abyssinvasion.txt","Room rollback key:%u refund:%d reason:%s",dwRoomKey,refund,szReason?szReason:"unknown");
}

void GLAbyssInvasionAgent::FrameMove( float fElapsed )
{
	if ( !m_bLoaded || !IsEnabled() )
	{
		while ( !m_mapRoom.empty() )
		{
			ABYSS_AGENT_ROOM room=m_mapRoom.begin()->second;
			if ( !room.bActive ) RollbackRoom(room.dwRoomKey,"feature disabled");
			else { GLMSG::SNETPC_ABYSS_ROOM_END end; end.dwRoomKey=room.dwRoomKey; end.sRoomMap=room.sRoomMap; HandleRoomEnd(end); }
		}
		return;
	}
	for ( ABYSS_AGENT_ROOM_MAP::iterator it=m_mapRoom.begin(); it!=m_mapRoom.end(); )
	{
		ABYSS_AGENT_ROOM& room=it->second;
		if ( !room.bActive )
		{
			room.fCreateWait+=fElapsed;

			/* The legacy Field->Agent relay can drop a newly-added custom ACK even
			   after the standard instant-map move reply has updated Agent state.
			   Confirm the fallback only from the authoritative current map of every
			   room member; never start a room merely because the timer elapsed. */
			if ( room.fCreateWait>1.0f )
			{
				BOOL bAllInRoom=TRUE;
				for ( size_t i=0; i<room.vecChar.size(); ++i )
				{
					PGLCHARAG pMember=GLAgentServer::GetInstance().GetCharID(room.vecChar[i]);
					if ( !pMember || pMember->m_sCurMapID!=room.sRoomMap )
					{
						bAllInRoom=FALSE;
						break;
					}
				}
				if ( bAllInRoom && !room.vecChar.empty() )
				{
					CDebugSet::ToFileWithTime("_abyssinvasion.txt",
						"Room ACK fallback confirmed key:%u map:%u,%u members:%u",
						room.dwRoomKey,room.sRoomMap.wMainID,room.sRoomMap.wSubID,(DWORD)room.vecChar.size());
					for ( size_t i=0; i<room.vecChar.size(); ++i )
					{
						GLMSG::SNETPC_ABYSS_ROOM_ACK ack;
						ack.dwCharID=room.vecChar[i]; ack.sRoomMap=room.sRoomMap; ack.bSuccess=TRUE;
						HandleRoomAck(ack);
					}
				}
			}

			if ( room.bActive ) { ++it; continue; }
			if ( room.fCreateWait>10 )
			{
				DWORD k=it->first; ++it;
				RollbackRoom(k,"field acknowledgement timeout");
			}
			else ++it;
			continue;
		}
		room.fRemain-=fElapsed;
		if ( room.fRemain<0 ) room.fRemain=0;
		room.fLifetimeRemain-=fElapsed;
		if ( room.fLifetimeRemain>0 ) { ++it; continue; }
		// Field owns wave completion and EXIT_DELAY. This independent fallback
		// only handles a lost Field end message; never expire on wave HUD time.
		GLMSG::SNETPC_ABYSS_ROOM_END end;
		end.dwRoomKey=it->first; end.sRoomMap=room.sRoomMap;
		++it;
		HandleRoomEnd(end);
	}
}

BOOL GLAbyssInvasionAgent::IsRoomMember( DWORD dwCharID ) const
{
	for ( ABYSS_AGENT_ROOM_MAP::const_iterator it=m_mapRoom.begin(); it!=m_mapRoom.end(); ++it )
		if ( std::find(it->second.vecChar.begin(),it->second.vecChar.end(),dwCharID)!=it->second.vecChar.end() ) return TRUE;
	return FALSE;
}

HRESULT GLAbyssInvasionAgent::MsgProcess( NET_MSG_GENERIC* nmg, DWORD dwClientID, DWORD dwGaeaID )
{
	if ( !nmg ) return E_FAIL;
	DWORD expected=0;
	BOOL clientRequest=FALSE;
	switch ( nmg->nType )
	{
	case (EMNET_MSG)NET_MSG_GCTRL_ABYSS_C2A_ENTER_REQ: expected=sizeof(GLMSG::SNETPC_ABYSS_ENTER_REQ); clientRequest=TRUE; break;
	case (EMNET_MSG)NET_MSG_GCTRL_ABYSS_C2A_INFO_REQ: expected=sizeof(GLMSG::SNETPC_ABYSS_INFO_REQ); clientRequest=TRUE; break;
	case (EMNET_MSG)NET_MSG_GCTRL_ABYSS_C2A_REJOIN_REQ: expected=sizeof(GLMSG::SNETPC_ABYSS_REJOIN_REQ); clientRequest=TRUE; break;
	case (EMNET_MSG)NET_MSG_GCTRL_ABYSS_F2A_ROOM_ACK: expected=sizeof(GLMSG::SNETPC_ABYSS_ROOM_ACK); break;
	case (EMNET_MSG)NET_MSG_GCTRL_ABYSS_F2A_WAVE_STATE: expected=sizeof(GLMSG::SNETPC_ABYSS_WAVE_STATE); break;
	case (EMNET_MSG)NET_MSG_GCTRL_ABYSS_F2A_ROOM_END: expected=sizeof(GLMSG::SNETPC_ABYSS_ROOM_END); break;
	default: return E_FAIL;
	}
	if ( nmg->dwSize!=expected ) return E_FAIL;
	if ( clientRequest )
	{
		// All three client requests contain exactly the same character-ID field.
		DWORD requested=((GLMSG::SNETPC_ABYSS_ENTER_REQ*)nmg)->dwCharID;
		PGLCHARAG owner=GLAgentServer::GetInstance().GetChar(dwGaeaID);
		if ( !owner || owner->m_dwClientID!=dwClientID || owner->m_dwCharID!=requested ) return E_FAIL;
	}
	if ( nmg->nType==(EMNET_MSG)NET_MSG_GCTRL_ABYSS_C2A_ENTER_REQ )
	{
		GLMSG::SNETPC_ABYSS_ENTER_FB fb; StartRoom(dwGaeaID,TRUE,&fb.byResult);
		GLAgentServer::GetInstance().SENDTOCLIENT(dwClientID,&fb);
	}
	else if ( nmg->nType==(EMNET_MSG)NET_MSG_GCTRL_ABYSS_C2A_INFO_REQ ) SendInfo(dwGaeaID);
	else if ( nmg->nType==(EMNET_MSG)NET_MSG_GCTRL_ABYSS_C2A_REJOIN_REQ )
	{
		GLMSG::SNETPC_ABYSS_REJOIN_REQ* req=(GLMSG::SNETPC_ABYSS_REJOIN_REQ*)nmg;
		GLMSG::SNETPC_ABYSS_REJOIN_FB fb;
		PGLCHARAG pChar=GLAgentServer::GetInstance().GetChar(dwGaeaID);
		ABYSS_AGENT_ROOM* pRoom=pChar?FindRoomByChar(req->dwCharID):NULL;
		if ( IsEnabled() && m_bLoaded && pChar && pChar->m_dwClientID==dwClientID && req->dwCharID==pChar->m_dwCharID && pRoom && pRoom->bActive && m_bAllowRejoin &&
			GLAgentServer::GetInstance().EnterAbyssInvasionRoom(pChar->m_dwGaeaID,m_sMap,pRoom->sRoomMap,m_wEntryGate,FALSE) ) fb.byResult=1;
		GLAgentServer::GetInstance().SENDTOCLIENT(dwClientID,&fb);
	}
	else if ( nmg->nType==(EMNET_MSG)NET_MSG_GCTRL_ABYSS_F2A_ROOM_ACK ) HandleRoomAck(*(GLMSG::SNETPC_ABYSS_ROOM_ACK*)nmg);
	else if ( nmg->nType==(EMNET_MSG)NET_MSG_GCTRL_ABYSS_F2A_WAVE_STATE ) HandleWaveState(*(GLMSG::SNETPC_ABYSS_WAVE_STATE*)nmg);
	else if ( nmg->nType==(EMNET_MSG)NET_MSG_GCTRL_ABYSS_F2A_ROOM_END ) HandleRoomEnd(*(GLMSG::SNETPC_ABYSS_ROOM_END*)nmg);
	return S_OK;
}
