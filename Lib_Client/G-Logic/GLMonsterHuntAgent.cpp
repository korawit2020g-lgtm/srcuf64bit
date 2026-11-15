#include "StdAfx.h"
#include "GLMonsterHuntAgent.h"
#include "GLAgentServer.h"
#include "GLAGLandMan.h"
#include "GLParty.h"
#include "../DbActionLogic.h"
#include "../../FeatureWork/AbyssInvasion/GLAbyssInvasionAgent.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

GLMonsterHuntAgent& GLMonsterHuntAgent::GetInstance()
{
	static GLMonsterHuntAgent instance;
	return instance;
}

GLMonsterHuntAgent::GLMonsterHuntAgent()
	: m_fTimer(0), m_fRemain(0), m_fMoveTimer(0)
	, m_bMoveIn(FALSE), m_bMoveOut(FALSE)
{
}

void GLMonsterHuntAgent::LoadEvent( std::string strFile )
{
	// Reload cleanup uses the old exit map before Load clears activation data.
	if ( !m_mapRoom.empty() || !m_mapPlayer.empty() ) { m_bEnabled=FALSE; FrameMove(0.0f); }
	if ( strFile.empty() ) strFile = "mh1.ini";
	m_emState = MONSTER_HUNT_STATE_ENDED;
	m_mapPlayer.clear();
	m_mapRoom.clear();
	m_vecMove.clear();
	BOOL bLoaded = (Load(strFile) && IsEnabled()) ? TRUE:FALSE;
	if ( bLoaded && !IsDailyPartyMode() ) FindScheduleFirst();
	if ( bLoaded && IsDailyPartyMode() ) m_emState=MONSTER_HUNT_STATE_REGISTER;
	CDebugSet::ToFileWithTime( "_monsterhunt.txt",
		"Agent LoadEvent file:%s loaded:%d schedules:%u map:%u,%u limit:%u level:%u",
		strFile.c_str(), bLoaded, (DWORD)m_vecSchedule.size(),
		m_sMap.wMainID, m_sMap.wSubID, m_wPlayerLimit, m_wLevelReq );
}

bool GLMonsterHuntAgent::SetMapState()
{
	if ( !IsEnabled() || !m_sMap.IsValidNativeID() ) return false;
	GLAGLandMan* pLand = GLAgentServer::GetInstance().GetByMapID( m_sMap );
	if ( !pLand ) return false;
	pLand->m_bMonsterHuntMap = true;
	return true;
}

bool GLMonsterHuntAgent::FrameMove( float fElapsed )
{
	if ( !IsEnabled() )
	{
		// No fresh disabled startup touches SQL/maps. Existing paid rooms must
		// still refund and release safely if configuration is changed later.
		while ( !m_mapRoom.empty() ) RollbackRoom(m_mapRoom.begin()->first,"feature disabled");
		for ( MONSTER_HUNT_REGISTER_MAP::iterator it=m_mapPlayer.begin(); it!=m_mapPlayer.end(); ++it )
			MoveCharacter(it->first,m_sOutMap,m_wOutGate);
		m_mapPlayer.clear(); m_vecMove.clear();
		m_bMoveIn=FALSE; m_bMoveOut=FALSE;
		m_emState=MONSTER_HUNT_STATE_ENDED;
		return false;
	}
	if ( IsDailyPartyMode() )
	{
		for ( MONSTER_HUNT_ROOM_MAP::iterator it=m_mapRoom.begin(); it!=m_mapRoom.end(); )
		{
			MONSTER_HUNT_PARTY_ROOM& room=it->second;
			if ( !room.bActive )
			{
				room.fCreateWait+=fElapsed;

				if ( room.fCreateWait<=10.0f ) { ++it; continue; }
				DWORD partyID=it->first; ++it;
				RollbackRoom(partyID,"field acknowledgement timeout");
				continue;
			}
			room.fRemain-=fElapsed;
			if ( room.fRemain>0.0f ) { ++it; continue; }
			for ( size_t i=0; i<room.vecMember.size(); ++i )
			{
				MoveCharacter(room.vecMember[i],m_sOutMap,m_wOutGate);
				m_mapPlayer.erase(room.vecMember[i]);
			}
			SNATIVEID sExpiredRoom=room.sRoomMap;
			MONSTER_HUNT_ROOM_MAP::iterator old=it++;
			m_mapRoom.erase(old);
			GLAgentServer::GetInstance().DestroyMonsterHuntRoom(sExpiredRoom);
			CDebugSet::ToFileWithTime("_monsterhunt.txt","Party room expired map:%u,%u",
				sExpiredRoom.wMainID,sExpiredRoom.wSubID);
		}
		return true;
	}
	if ( m_vecSchedule.empty() ) return false;

	if ( IsEnded() && m_sScheduleNext.dwIndex != MONSTER_HUNT_SCHEDULE_NONE )
	{
		CTime now = CTime::GetCurrentTime();
		if ( m_sScheduleNext.sStartSched.wStartDay == (WORD)now.GetDayOfWeek() &&
			m_sScheduleNext.sStartSched.wStartHour == (WORD)now.GetHour() &&
			m_sScheduleNext.sStartSched.wStartMinute == (WORD)now.GetMinute() )
			SetEventState( MONSTER_HUNT_STATE_REGISTER );
	}

	if ( IsRegister() || IsBattle() )
	{
		m_fTimer += fElapsed;
		m_fRemain -= fElapsed;
		if ( IsRegister() && m_fTimer >= (float)m_wRegisterTime ) SetEventState( MONSTER_HUNT_STATE_BATTLE );
		else if ( IsBattle() && m_fTimer >= (float)m_wBattleTime ) SetEventState( MONSTER_HUNT_STATE_ENDED );
	}

	if ( (m_bMoveIn || m_bMoveOut) && !m_vecMove.empty() )
	{
		m_fMoveTimer += fElapsed;
		if ( m_fMoveTimer >= 0.2f )
		{
			MoveOne( m_bMoveIn );
			m_fMoveTimer = 0.0f;
		}
	}
	if ( m_vecMove.empty() ) { m_bMoveIn=FALSE; m_bMoveOut=FALSE; }
	return true;
}

void GLMonsterHuntAgent::SetEventState( MONSTER_HUNT_STATE emState )
{
	if ( !IsEnabled() && emState!=MONSTER_HUNT_STATE_ENDED ) return;
	switch ( emState )
	{
	case MONSTER_HUNT_STATE_REGISTER: DoStateRegister(); break;
	case MONSTER_HUNT_STATE_BATTLE: DoStateBattle(); break;
	case MONSTER_HUNT_STATE_ENDED: DoStateEnd(); break;
	}
	m_emState = emState;
}

void GLMonsterHuntAgent::ControlEvent()
{
	if ( !IsEnabled() ) return;
	if ( IsDailyPartyMode() )
	{
		CDebugSet::ToFileWithTime("_monsterhunt.txt","GM schedule control ignored in daily party mode");
		return;
	}
	if ( IsEnded() ) SetEventState( MONSTER_HUNT_STATE_REGISTER );
	else if ( IsRegister() ) SetEventState( MONSTER_HUNT_STATE_BATTLE );
	else SetEventState( MONSTER_HUNT_STATE_ENDED );

	CDebugSet::ToFileWithTime( "_monsterhunt.txt", "GM control changed state:%d", (int)m_emState );
}

void GLMonsterHuntAgent::DoStateRegister()
{
	m_fTimer = 0.0f;
	m_fRemain = (float)m_wRegisterTime;
	m_mapPlayer.clear();
	GLMSG::SNET_MONSTER_HUNT_STATE_REGISTER msg;
	msg.fTime = m_fRemain;
	GLAgentServer::GetInstance().SENDTOCHANNEL( &msg, 0 );
	GLAgentServer::GetInstance().SENDTOALLCLIENT( &msg );
	CDebugSet::ToFileWithTime( "_monsterhunt.txt", "Monster Hunt registration started" );
}

void GLMonsterHuntAgent::DoStateBattle()
{
	m_fTimer = 0.0f;
	m_fRemain = (float)m_wBattleTime;
	QueueMove( TRUE );

	GLMSG::SNET_MONSTER_HUNT_STATE_BATTLE msg;
	msg.fTime = m_fRemain;
	msg.wPlayerNum = (WORD)m_mapPlayer.size();
	GLAgentServer::GetInstance().SENDTOCHANNEL( &msg, 0 );
	GLAgentServer::GetInstance().SENDTOALLCLIENT( &msg );

	for ( MONSTER_HUNT_REGISTER_MAP::const_iterator it=m_mapPlayer.begin(); it!=m_mapPlayer.end(); ++it )
	{
		GLMSG::SNETPC_MONSTER_HUNT_PLAYER_DATA data;
		data.sPlayer = it->second;
		GLAgentServer::GetInstance().SENDTOCHANNEL( &data, 0 );
	}
	CDebugSet::ToFileWithTime( "_monsterhunt.txt", "Monster Hunt battle started players:%u", m_mapPlayer.size() );
}

void GLMonsterHuntAgent::DoStateEnd()
{
	QueueMove( FALSE );
	GLMSG::SNET_MONSTER_HUNT_STATE_ENDED msg;
	GLAgentServer::GetInstance().SENDTOCHANNEL( &msg, 0 );
	GLAgentServer::GetInstance().SENDTOALLCLIENT( &msg );
	FindScheduleNext();
	GLMSG::SNET_MONSTER_HUNT_NEXTSCHED next;
	next.sScheduleNext = m_sScheduleNext;
	GLAgentServer::GetInstance().SENDTOCHANNEL( &next, 0 );
	GLAgentServer::GetInstance().SENDTOALLCLIENT( &next );
	CDebugSet::ToFileWithTime( "_monsterhunt.txt", "Monster Hunt ended; moving players out" );
}

BOOL GLMonsterHuntAgent::IsRegistered( DWORD dwCharID ) const
{
	return m_mapPlayer.find(dwCharID) != m_mapPlayer.end();
}

BOOL GLMonsterHuntAgent::IsRoomMember( DWORD dwCharID ) const
{
	for ( MONSTER_HUNT_ROOM_MAP::const_iterator it=m_mapRoom.begin(); it!=m_mapRoom.end(); ++it )
		if ( std::find(it->second.vecMember.begin(),it->second.vecMember.end(),dwCharID)!=it->second.vecMember.end() ) return TRUE;
	return FALSE;
}

MONSTER_HUNT_PARTY_ROOM* GLMonsterHuntAgent::FindRoomByChar( DWORD dwCharID )
{
	for ( MONSTER_HUNT_ROOM_MAP::iterator it=m_mapRoom.begin(); it!=m_mapRoom.end(); ++it )
		if ( std::find(it->second.vecMember.begin(),it->second.vecMember.end(),dwCharID)!=it->second.vecMember.end() ) return &it->second;
	return NULL;
}

BOOL GLMonsterHuntAgent::StartPartyRoom( DWORD dwLeaderGaeaID, GLPARTY* pParty, MONSTER_HUNT_REGISTER_FB& emFB )
{
	emFB=MONSTER_HUNT_REGISTER_FB_FAILED;
	if ( !IsEnabled() ) { emFB=MONSTER_HUNT_REGISTER_FB_NOT_OPEN; return FALSE; }
	if ( !pParty || pParty->GETNUMBER()<m_byMinimumParty ) { emFB=MONSTER_HUNT_REGISTER_FB_PARTY_REQUIRED; return FALSE; }
	if ( m_mapRoom.find(pParty->m_dwPARTYID)!=m_mapRoom.end() ) { emFB=MONSTER_HUNT_REGISTER_FB_ALREADY; return FALSE; }
	PGLCHARAG pPartyLeader=GLAgentServer::GetInstance().GetChar(dwLeaderGaeaID);
	if ( !pPartyLeader ) { emFB=MONSTER_HUNT_REGISTER_FB_MEMBER_OFFLINE; return FALSE; }

	std::vector<DWORD> users;
	MONSTER_HUNT_MOVE_VEC members;
	/* Party members are validated on the leader's current/source Field.  The
	   event map can be hosted by another Field and all members are transferred
	   there only after the room has been created. */
	DWORD dwField=pPartyLeader->m_dwCurFieldSvr;
	for ( GLPARTY::MEMBER_ITER it=pParty->m_cMEMBER.begin(); it!=pParty->m_cMEMBER.end(); ++it )
	{
		PGLCHARAG pMember=GLAgentServer::GetInstance().GetChar(*it);
		if ( !pMember || pMember->m_dwCurFieldSvr!=dwField )
		{
			CDebugSet::ToFileWithTime("_monsterhunt.txt",
				"Party member field mismatch party:%u leader-char:%u source-field:%u member-gaea:%u member-char:%u member-field:%u online:%u",
				pParty->m_dwPARTYID,pPartyLeader->m_dwCharID,dwField,*it,
				pMember?pMember->m_dwCharID:0,pMember?pMember->m_dwCurFieldSvr:FIELDSERVER_MAX,pMember?1:0);
			emFB=MONSTER_HUNT_REGISTER_FB_MEMBER_OFFLINE;
			return FALSE;
		}
		if ( pMember->m_wLevel<m_wLevelReq )
		{
			CDebugSet::ToFileWithTime( "_monsterhunt.txt",
				"Party member level low char:%u agent-level:%u required:%u",
				pMember->m_dwCharID, pMember->m_wLevel, m_wLevelReq );
			emFB=MONSTER_HUNT_REGISTER_FB_MEMBER_LEVEL_LOW;
			return FALSE;
		}
		users.push_back(pMember->m_dwUserID);
		members.push_back(pMember->m_dwCharID);
	}
	/* Mutual dungeon lock: do not create this room or consume daily entries
	   while any member still belongs to an Abyss Invasion room. */
	for ( size_t i=0; i<members.size(); ++i )
	{
		if ( IsRoomMember(members[i]) )
		{
			emFB=MONSTER_HUNT_REGISTER_FB_ALREADY;
			return FALSE;
		}
		if ( GLAbyssInvasionAgent::GetInstance().IsRoomMember(members[i]) )
		{
			emFB=MONSTER_HUNT_REGISTER_FB_ALREADY;
			CDebugSet::ToFileWithTime("_monsterhunt.txt",
				"Party room rejected reason:member-in-abyss char:%u",members[i]);
			return FALSE;
		}
	}

	GUID entryReceipt;
	if (FAILED(CoCreateGuid(&entryReceipt))) return FALSE;
	SNATIVEID roomMap;
	if ( !GLAgentServer::GetInstance().PrepareMonsterHuntRoom(m_sMap,dwLeaderGaeaID,pParty->m_dwPARTYID,roomMap) )
	{ emFB=MONSTER_HUNT_REGISTER_FB_ROOM_CREATE_FAILED; return FALSE; }
	GLDBMan* pDB=GLAgentServer::GetInstance().GetDBMan();
	if ( !pDB || pDB->MonsterHuntConsumeParty(users,m_byDailyEntryLimit,entryReceipt)!=1 )
	{
		GLAgentServer::GetInstance().DestroyMonsterHuntRoom(roomMap);
		emFB=MONSTER_HUNT_REGISTER_FB_DAILY_LIMIT;
		return FALSE;
	}

	MONSTER_HUNT_PARTY_ROOM room;
	room.entryReceipt=entryReceipt;
	room.dwPartyID=pParty->m_dwPARTYID;
	room.sRoomMap=roomMap;
	room.fRemain=(float)m_wBattleTime;
	room.vecMember=members;
	room.vecUser=users;
	PGLCHARAG pLeader=GLAgentServer::GetInstance().GetChar(dwLeaderGaeaID);
	room.dwLeaderCharID=pLeader?pLeader->m_dwCharID:MONSTER_HUNT_PLAYER_NULL;
	m_mapRoom[room.dwPartyID]=room;
	for ( size_t i=0; i<members.size(); ++i )
	{
		PGLCHARAG pMember=GLAgentServer::GetInstance().GetCharID(members[i]);
		if ( !pMember ) continue;
		MONSTER_HUNT_REGISTER_DATA data;
		data.dwCharID=members[i];
		StringCchCopy(data.szCharName,MONSTER_HUNT_CHARNAME_SIZE,pMember->m_szName);
		m_mapPlayer[members[i]]=data;
		GLAgentServer::GetInstance().EnterMonsterHuntRoom(pMember->m_dwGaeaID,m_sMap,roomMap,m_wEntryGate,i==0?TRUE:FALSE);
	}
	emFB=MONSTER_HUNT_REGISTER_FB_PENDING;
	return TRUE;
}

BOOL GLMonsterHuntAgent::StartSoloRoom( DWORD dwGaeaID, MONSTER_HUNT_REGISTER_FB& emFB )
{
	emFB=MONSTER_HUNT_REGISTER_FB_FAILED;
	if ( !IsEnabled() ) { emFB=MONSTER_HUNT_REGISTER_FB_NOT_OPEN; return FALSE; }
	PGLCHARAG pChar=GLAgentServer::GetInstance().GetChar(dwGaeaID);
	if ( !pChar ) return FALSE;
	if ( FindRoomByChar(pChar->m_dwCharID) )
	{
		emFB=MONSTER_HUNT_REGISTER_FB_ALREADY;
		return FALSE;
	}
	if ( GLAbyssInvasionAgent::GetInstance().IsRoomMember(pChar->m_dwCharID) )
	{
		emFB=MONSTER_HUNT_REGISTER_FB_ALREADY;
		CDebugSet::ToFileWithTime("_monsterhunt.txt",
			"Solo room rejected reason:character-in-abyss char:%u",pChar->m_dwCharID);
		return FALSE;
	}

	/* Keep solo-room keys separate from normal party IDs. The instant map itself
	   uses PARTY_NULL and the character GaeaID as its host. */
	DWORD dwRoomKey=0x80000000UL|(pChar->m_dwCharID&0x7fffffffUL);
	if ( m_mapRoom.find(dwRoomKey)!=m_mapRoom.end() )
	{
		emFB=MONSTER_HUNT_REGISTER_FB_ALREADY;
		return FALSE;
	}

	GUID entryReceipt;
	if (FAILED(CoCreateGuid(&entryReceipt))) return FALSE;
	std::vector<DWORD> users; users.push_back(pChar->m_dwUserID);
	SNATIVEID roomMap;
	if ( !GLAgentServer::GetInstance().PrepareMonsterHuntRoom(m_sMap,pChar->m_dwGaeaID,PARTY_NULL,roomMap) )
	{
		emFB=MONSTER_HUNT_REGISTER_FB_ROOM_CREATE_FAILED;
		return FALSE;
	}

	GLDBMan* pDB=GLAgentServer::GetInstance().GetDBMan();
	if ( !pDB || pDB->MonsterHuntConsumeParty(users,m_byDailyEntryLimit,entryReceipt)!=1 )
	{
		GLAgentServer::GetInstance().DestroyMonsterHuntRoom(roomMap);
		emFB=MONSTER_HUNT_REGISTER_FB_DAILY_LIMIT;
		return FALSE;
	}

	MONSTER_HUNT_PARTY_ROOM room;
	room.entryReceipt=entryReceipt;
	room.dwPartyID=dwRoomKey;
	room.sRoomMap=roomMap;
	room.fRemain=(float)m_wBattleTime;
	room.vecMember.push_back(pChar->m_dwCharID);
	room.vecUser.push_back(pChar->m_dwUserID);
	room.dwLeaderCharID=pChar->m_dwCharID;
	m_mapRoom[dwRoomKey]=room;

	MONSTER_HUNT_REGISTER_DATA data;
	data.dwCharID=pChar->m_dwCharID;
	StringCchCopy(data.szCharName,MONSTER_HUNT_CHARNAME_SIZE,pChar->m_szName);
	m_mapPlayer[pChar->m_dwCharID]=data;
	GLAgentServer::GetInstance().EnterMonsterHuntRoom(pChar->m_dwGaeaID,m_sMap,roomMap,m_wEntryGate,TRUE);
	emFB=MONSTER_HUNT_REGISTER_FB_PENDING;
	CDebugSet::ToFileWithTime("_monsterhunt.txt","Solo room pending char:%u map:%u,%u quota:receipt-bound",
		pChar->m_dwCharID,roomMap.wMainID,roomMap.wSubID);
	return TRUE;
}

void GLMonsterHuntAgent::HandleRoomAck( const GLMSG::SNETPC_MONSTER_HUNT_ROOM_ACK& ack )
{
	MONSTER_HUNT_ROOM_MAP::iterator found=m_mapRoom.end();
	for ( MONSTER_HUNT_ROOM_MAP::iterator it=m_mapRoom.begin(); it!=m_mapRoom.end(); ++it )
		if ( it->second.sRoomMap==ack.sRoomMap ) { found=it; break; }
	if ( found==m_mapRoom.end() || found->second.bActive ) return;
	if ( std::find(found->second.vecMember.begin(),found->second.vecMember.end(),ack.dwCharID)==found->second.vecMember.end() ) return;
	DWORD partyID=found->first;
	if ( !IsEnabled() ) { RollbackRoom(partyID,"feature disabled before ACK"); return; }
	if ( !ack.bSuccess ) { RollbackRoom(partyID,"field rejected room entry"); return; }
	found->second.setAck.insert(ack.dwCharID);
	if ( found->second.setAck.size()<found->second.vecMember.size() ) return;

	found->second.bActive=TRUE;
	found->second.fRemain=(float)m_wBattleTime;

	GLMSG::SNETPC_MONSTER_HUNT_REGISTER_FB fb;
	fb.emFB=MONSTER_HUNT_REGISTER_FB_REGISTERED;
	for ( size_t i=0; i<found->second.vecMember.size(); ++i )
	{
		PGLCHARAG pMember=GLAgentServer::GetInstance().GetCharID(found->second.vecMember[i]);
		if ( pMember )
		{
			GLAgentServer::GetInstance().SENDTOCLIENT(pMember->m_dwClientID,&fb);
		}
	}
	CDebugSet::ToFileWithTime("_monsterhunt.txt",
		"Room recovery disabled map:%u,%u",ack.sRoomMap.wMainID,ack.sRoomMap.wSubID);
	CDebugSet::ToFileWithTime("_monsterhunt.txt","Party room active party:%u map:%u,%u members:%u",
		partyID,ack.sRoomMap.wMainID,ack.sRoomMap.wSubID,(DWORD)found->second.vecMember.size());
}

void GLMonsterHuntAgent::RollbackRoom( DWORD dwPartyID, const char* szReason )
{
	MONSTER_HUNT_ROOM_MAP::iterator it=m_mapRoom.find(dwPartyID);
	if ( it==m_mapRoom.end() ) return;
	MONSTER_HUNT_PARTY_ROOM room=it->second;
	GLDBMan* pDB=GLAgentServer::GetInstance().GetDBMan();
	int nRefund=pDB?pDB->MonsterHuntRefundParty(room.vecUser,room.entryReceipt):-1;
	GLMSG::SNETPC_MONSTER_HUNT_REGISTER_FB fb;
	fb.emFB=MONSTER_HUNT_REGISTER_FB_ROOM_CREATE_FAILED;
	for ( size_t i=0; i<room.vecMember.size(); ++i )
	{
		MoveCharacter(room.vecMember[i],m_sOutMap,m_wOutGate);
		m_mapPlayer.erase(room.vecMember[i]);
		PGLCHARAG pMember=GLAgentServer::GetInstance().GetCharID(room.vecMember[i]);
		if ( pMember ) GLAgentServer::GetInstance().SENDTOCLIENT(pMember->m_dwClientID,&fb);
	}
	m_mapRoom.erase(it);
	GLAgentServer::GetInstance().DestroyMonsterHuntRoom(room.sRoomMap);
	CDebugSet::ToFileWithTime("_monsterhunt.txt","Party room rollback party:%u map:%u,%u refund:%d reason:%s",
		dwPartyID,room.sRoomMap.wMainID,room.sRoomMap.wSubID,nRefund,szReason?szReason:"unknown");
}

void GLMonsterHuntAgent::RequestPlayerCancelRegister( DWORD dwCharID )
{
	if ( IsDailyPartyMode() ) return;
	/* Match Tyranny logout handling: disconnecting forfeits this event entry. */
	m_mapPlayer.erase( dwCharID );
}

void GLMonsterHuntAgent::RequestDuplicateLogin( DWORD dwCharID )
{
	if ( !IsDailyPartyMode() )
	{
		m_mapPlayer.erase( dwCharID );
		return;
	}

	/* Preserve the active daily room on duplicate login.  DropOutPC saves the
	   old session at EXIT_MAP; the replacement session can explicitly Rejoin. */
	CDebugSet::ToFileWithTime( "_monsterhunt.txt",
		"Duplicate login preserved room membership char:%u room:%d",
		dwCharID,IsRoomMember(dwCharID) );
}

void GLMonsterHuntAgent::RequestRegister( DWORD dwCharID, WORD wLevel, BOOL bRegister )
{
	PGLCHARAG pChar = GLAgentServer::GetInstance().GetCharID( dwCharID );
	if ( !pChar ) return;
	GLMSG::SNETPC_MONSTER_HUNT_REGISTER_FB fb;
	if ( !IsEnabled() )
	{
		fb.emFB=MONSTER_HUNT_REGISTER_FB_NOT_OPEN;
		GLAgentServer::GetInstance().SENDTOCLIENT(pChar->m_dwClientID,&fb);
		return;
	}
	if ( IsDailyPartyMode() )
	{
		if ( !bRegister ) fb.emFB=MONSTER_HUNT_REGISTER_FB_ALREADY;
		else if ( pChar->m_wLevel<m_wLevelReq )
		{
			CDebugSet::ToFileWithTime( "_monsterhunt.txt",
				"Daily register level low char:%u agent-level:%u request-level:%u required:%u",
				pChar->m_dwCharID, pChar->m_wLevel, wLevel, m_wLevelReq );
			fb.emFB=MONSTER_HUNT_REGISTER_FB_LEVEL_LOW;
		}
		else if ( pChar->GetPartyID()==PARTY_NULL && m_byMinimumParty<=1 )
			StartSoloRoom(pChar->m_dwGaeaID,fb.emFB);
		else if ( pChar->GetPartyID()==PARTY_NULL ) fb.emFB=MONSTER_HUNT_REGISTER_FB_PARTY_REQUIRED;
		else
		{
			GLPARTY* pParty=GLAgentServer::GetInstance().GetParty(pChar->GetPartyID());
			if ( !pParty ) fb.emFB=MONSTER_HUNT_REGISTER_FB_PARTY_REQUIRED;
			else if ( !pParty->ISMASTER(pChar->m_dwGaeaID) ) fb.emFB=MONSTER_HUNT_REGISTER_FB_LEADER_REQUIRED;
			else StartPartyRoom(pChar->m_dwGaeaID,pParty,fb.emFB);
		}
		if ( fb.emFB!=MONSTER_HUNT_REGISTER_FB_PENDING ) GLAgentServer::GetInstance().SENDTOCLIENT(pChar->m_dwClientID,&fb);
		return;
	}
	if ( !IsRegister() ) fb.emFB = MONSTER_HUNT_REGISTER_FB_NOT_OPEN;
	else if ( pChar->m_dwCharID != dwCharID ) fb.emFB = MONSTER_HUNT_REGISTER_FB_INVALID_CHAR;
	else if ( wLevel < m_wLevelReq )
	{
		fb.emFB = MONSTER_HUNT_REGISTER_FB_LEVEL_LOW;
		CDebugSet::ToFileWithTime( "_monsterhunt.txt", "Register level low char:%u level:%u required:%u", dwCharID, wLevel, m_wLevelReq );
	}
	else if ( bRegister && IsRegistered(dwCharID) ) fb.emFB = MONSTER_HUNT_REGISTER_FB_ALREADY;
	else if ( bRegister && m_mapPlayer.size() >= m_wPlayerLimit ) fb.emFB = MONSTER_HUNT_REGISTER_FB_FULL;
	else if ( bRegister )
	{
		MONSTER_HUNT_REGISTER_DATA data;
		data.dwCharID = dwCharID;
		StringCchCopy( data.szCharName, MONSTER_HUNT_CHARNAME_SIZE, pChar->m_szName );
		m_mapPlayer[dwCharID] = data;
		fb.emFB = MONSTER_HUNT_REGISTER_FB_REGISTERED;
	}
	else
	{
		m_mapPlayer.erase( dwCharID );
		fb.emFB = MONSTER_HUNT_REGISTER_FB_CANCELLED;
	}
	GLAgentServer::GetInstance().SENDTOCLIENT( pChar->m_dwClientID, &fb );
}

void GLMonsterHuntAgent::RequestRejoin( DWORD dwCharID )
{
	PGLCHARAG pChar = GLAgentServer::GetInstance().GetCharID( dwCharID );
	if ( !pChar ) return;
	GLMSG::SNETPC_MONSTER_HUNT_REJOIN_FB fb;
	if ( !IsEnabled() )
	{
		fb.emFB=MONSTER_HUNT_REJOIN_FB_DISABLED;
		GLAgentServer::GetInstance().SENDTOCLIENT(pChar->m_dwClientID,&fb);
		return;
	}
	if ( IsDailyPartyMode() )
	{
		MONSTER_HUNT_PARTY_ROOM* pRoom=FindRoomByChar(dwCharID);
		if ( !m_bAllowRejoin || !pRoom || !pRoom->bActive )
		{
			fb.emFB=MONSTER_HUNT_REJOIN_FB_NOT_REGISTERED;
			CDebugSet::ToFileWithTime("_monsterhunt.txt",
				"Rejoin rejected char:%u allow:%d room:%d active:%d",
				dwCharID,m_bAllowRejoin,pRoom!=NULL,pRoom?pRoom->bActive:FALSE);
		}
		else if ( GLAgentServer::GetInstance().EnterMonsterHuntRoom(pChar->m_dwGaeaID,m_sMap,pRoom->sRoomMap,m_wEntryGate,FALSE) )
		{
			fb.emFB=MONSTER_HUNT_REJOIN_FB_SUCCESS;
			CDebugSet::ToFileWithTime("_monsterhunt.txt","Rejoin requested char:%u room:%u,%u remain:%.0f",
				dwCharID,pRoom->sRoomMap.wMainID,pRoom->sRoomMap.wSubID,pRoom->fRemain);
		}
		else
		{
			fb.emFB=MONSTER_HUNT_REJOIN_FB_FAILED;
			CDebugSet::ToFileWithTime("_monsterhunt.txt","Rejoin send failed char:%u room:%u,%u current-field:%u target-field:%u",
				dwCharID,pRoom->sRoomMap.wMainID,pRoom->sRoomMap.wSubID,pChar->m_dwCurFieldSvr,
				GLAgentServer::GetInstance().GetFieldServer(m_sMap));
		}
		GLAgentServer::GetInstance().SENDTOCLIENT(pChar->m_dwClientID,&fb);
		return;
	}
	if ( !m_bAllowRejoin || !IsBattle() ) fb.emFB = MONSTER_HUNT_REJOIN_FB_DISABLED;
	else if ( !IsRegistered(dwCharID) ) fb.emFB = MONSTER_HUNT_REJOIN_FB_NOT_REGISTERED;
	else if ( MoveCharacter(dwCharID,m_sMap,m_wEntryGate) ) fb.emFB = MONSTER_HUNT_REJOIN_FB_SUCCESS;
	GLAgentServer::GetInstance().SENDTOCLIENT( pChar->m_dwClientID, &fb );
}

void GLMonsterHuntAgent::RequestInfo( DWORD dwCharID, BOOL bMonsterHuntMap )
{
	PGLCHARAG pChar = GLAgentServer::GetInstance().GetCharID( dwCharID );
	if ( !pChar )
	{
		CDebugSet::ToFileWithTime( "_monsterhunt.txt", "Agent RequestInfo char not found:%u", dwCharID );
		return;
	}
	GLMSG::SNET_MONSTER_HUNT_A2C_BATTLEINFO_PC msg;
	if ( !IsEnabled() )
	{
		// Default packet describes an ended event; never query daily SQL here.
		GLAgentServer::GetInstance().SENDTOCLIENT(pChar->m_dwClientID,&msg);
		return;
	}
	if ( IsDailyPartyMode() )
	{
		MONSTER_HUNT_PARTY_ROOM* pRoom=FindRoomByChar(dwCharID);
		if ( pRoom && !pRoom->bActive ) pRoom=NULL;
		msg.emState=pRoom?MONSTER_HUNT_STATE_BATTLE:MONSTER_HUNT_STATE_REGISTER;
		msg.fTime=pRoom?pRoom->fRemain:0.0f;
		msg.bRegistered=pRoom?TRUE:FALSE;
		msg.wLevelReq=m_wLevelReq;
		msg.wPlayerLimit=m_wPlayerLimit;
		msg.bDailyPartyMode=TRUE;
		msg.byEntryLimit=m_byDailyEntryLimit;
		msg.byResetLimit=m_byDailyResetLimit;
		msg.bResetUnlimited=m_bResetUnlimited;
		int nEntryRemain=0;
		int nResetRemain=0;
		GLDBMan* pDB=GLAgentServer::GetInstance().GetDBMan();
		if ( pDB && pDB->MonsterHuntGetDaily(pChar->m_dwUserID,m_byDailyEntryLimit,m_byDailyResetLimit,m_bResetUnlimited,nEntryRemain,nResetRemain)==0 )
		{
			if ( nEntryRemain<0 ) nEntryRemain=0;
			if ( nEntryRemain>(int)m_byDailyEntryLimit ) nEntryRemain=m_byDailyEntryLimit;
			if ( nResetRemain<0 ) nResetRemain=0;
			if ( nResetRemain>(int)m_byDailyResetLimit ) nResetRemain=m_byDailyResetLimit;
			msg.byEntryRemain=(BYTE)nEntryRemain;
			msg.byResetRemain=(BYTE)nResetRemain;
		}
		GLAgentServer::GetInstance().SENDTOCLIENT(pChar->m_dwClientID,&msg);
		CDebugSet::ToFileWithTime("_monsterhunt.txt",
			"Daily SendInfo char:%u room:%d active:%d remain:%.0f entry:%u/%u reset:%u/%u",
			dwCharID,pRoom!=NULL,pRoom?pRoom->bActive:FALSE,msg.fTime,
			msg.byEntryRemain,msg.byEntryLimit,msg.byResetRemain,msg.byResetLimit);
		if ( bMonsterHuntMap && !pRoom ) MoveCharacter(dwCharID,m_sOutMap,m_wOutGate);
		return;
	}
	msg.emState = m_emState;
	msg.sScheduleNext = m_sScheduleNext;
	msg.fTime = m_fRemain;
	msg.bRegistered = IsRegistered(dwCharID);
	msg.wLevelReq = m_wLevelReq;
	msg.wPlayerLimit = m_wPlayerLimit;
	GLAgentServer::GetInstance().SENDTOCLIENT( pChar->m_dwClientID, &msg );
	CDebugSet::ToFileWithTime( "_monsterhunt.txt",
		"Agent SendInfo char:%u client:%u state:%d registered:%d limit:%u level:%u remain:%.0f",
		dwCharID, pChar->m_dwClientID, (int)m_emState, msg.bRegistered,
		msg.wPlayerLimit, msg.wLevelReq, msg.fTime );
	if ( bMonsterHuntMap && (!IsBattle() || !msg.bRegistered) ) MoveCharacter(dwCharID,m_sOutMap,m_wOutGate);
}

void GLMonsterHuntAgent::QueueMove( BOOL bIntoEvent )
{
	m_vecMove.clear();
	for ( MONSTER_HUNT_REGISTER_MAP::const_iterator it=m_mapPlayer.begin(); it!=m_mapPlayer.end(); ++it ) m_vecMove.push_back(it->first);
	m_bMoveIn = bIntoEvent;
	m_bMoveOut = !bIntoEvent;
}

void GLMonsterHuntAgent::MoveOne( BOOL bIntoEvent )
{
	if ( m_vecMove.empty() ) return;
	DWORD id = m_vecMove.front();
	m_vecMove.erase(m_vecMove.begin());
	MoveCharacter( id, bIntoEvent?m_sMap:m_sOutMap, bIntoEvent?m_wEntryGate:m_wOutGate );
}

BOOL GLMonsterHuntAgent::MoveCharacter( DWORD dwCharID, SNATIVEID sMapID, WORD wGateID )
{
	if ( !IsEnabled() && sMapID!=m_sOutMap ) return FALSE;
	PGLCHARAG pChar = GLAgentServer::GetInstance().GetCharID( dwCharID );
	GLAGLandMan* pLand = GLAgentServer::GetInstance().GetByMapID( sMapID );
	if ( !pChar || !pLand ) return FALSE;
	DxLandGateMan* pGateMan = pLand->GetLandGateMan();
	PDXLANDGATE pGate = pGateMan ? pGateMan->FindLandGate(wGateID) : NULL;
	if ( !pGate ) return FALSE;
	GLMSG::SNETPC_MONSTER_HUNT_MAP_MOVE msg;
	msg.dwCharID = dwCharID;
	msg.nidMAP = sMapID;
	msg.vPos = pGate->GetGenPos( DxLandGate::GEN_RENDUM );
	GLAgentServer::GetInstance().SENDTOFIELDSVR( pChar->m_nChannel, pChar->m_dwCurFieldSvr, &msg );
	return TRUE;
}

HRESULT GLMonsterHuntAgent::MsgProcess( NET_MSG_GENERIC* nmg, DWORD dwClientID, DWORD dwGaeaID )
{
	if ( !nmg ) return E_FAIL;
	DWORD expected=0;
	switch ( nmg->nType )
	{
	case NET_MSG_GCTRL_MONSTER_HUNT_C2A_REGISTER_REQ: expected=sizeof(GLMSG::SNETPC_MONSTER_HUNT_REGISTER_REQ); break;
	case NET_MSG_GCTRL_MONSTER_HUNT_C2A_REJOIN_REQ: expected=sizeof(GLMSG::SNETPC_MONSTER_HUNT_REJOIN_REQ); break;
	case NET_MSG_GCTRL_MONSTER_HUNT_C2A_MAPEXIT_REQ: expected=sizeof(GLMSG::SNETPC_MONSTER_HUNT_MAPEXIT_REQ); break;
	case NET_MSG_GCTRL_MONSTER_HUNT_C2A_INFO_REQ: expected=sizeof(GLMSG::SNETPC_MONSTER_HUNT_INFO_REQ); break;
	case NET_MSG_GCTRL_MONSTER_HUNT_F2A_BATTLEINFO_PC: expected=sizeof(GLMSG::SNET_MONSTER_HUNT_F2A_BATTLEINFO_PC); break;
	case NET_MSG_GCTRL_MONSTER_HUNT_F2A_ROOM_ACK: expected=sizeof(GLMSG::SNETPC_MONSTER_HUNT_ROOM_ACK); break;
	default: return E_FAIL;
	}
	if ( nmg->dwSize!=expected ) return E_FAIL;
	switch ( nmg->nType )
	{
	case NET_MSG_GCTRL_MONSTER_HUNT_C2A_REGISTER_REQ:
		{
			GLMSG::SNETPC_MONSTER_HUNT_REGISTER_REQ* p=(GLMSG::SNETPC_MONSTER_HUNT_REGISTER_REQ*)nmg;
			PGLCHARAG pChar=GLAgentServer::GetInstance().GetCharID(p->dwCharID);
			if ( pChar && pChar->m_dwClientID==dwClientID && pChar->m_dwGaeaID==dwGaeaID ) RequestRegister(p->dwCharID,pChar->m_wLevel,p->bRegister);
		} break;
	case NET_MSG_GCTRL_MONSTER_HUNT_C2A_REJOIN_REQ:
		{
			GLMSG::SNETPC_MONSTER_HUNT_REJOIN_REQ* p=(GLMSG::SNETPC_MONSTER_HUNT_REJOIN_REQ*)nmg;
			PGLCHARAG pChar=GLAgentServer::GetInstance().GetCharID(p->dwCharID);
			if ( pChar && pChar->m_dwClientID==dwClientID && pChar->m_dwGaeaID==dwGaeaID ) RequestRejoin(p->dwCharID);
		} break;
	case NET_MSG_GCTRL_MONSTER_HUNT_C2A_MAPEXIT_REQ:
		{
			GLMSG::SNETPC_MONSTER_HUNT_MAPEXIT_REQ* p=(GLMSG::SNETPC_MONSTER_HUNT_MAPEXIT_REQ*)nmg;
			PGLCHARAG pChar=GLAgentServer::GetInstance().GetCharID(p->dwCharID);
			if ( pChar && pChar->m_dwClientID==dwClientID && pChar->m_dwGaeaID==dwGaeaID && (IsRoomMember(p->dwCharID) || IsRegistered(p->dwCharID)) ) MoveCharacter(p->dwCharID,m_sOutMap,m_wOutGate);
		} break;
	case NET_MSG_GCTRL_MONSTER_HUNT_C2A_INFO_REQ:
		{
			GLMSG::SNETPC_MONSTER_HUNT_INFO_REQ* p=(GLMSG::SNETPC_MONSTER_HUNT_INFO_REQ*)nmg;
			PGLCHARAG pChar=GLAgentServer::GetInstance().GetCharID(p->dwCharID);
			if ( pChar && pChar->m_dwClientID==dwClientID && pChar->m_dwGaeaID==dwGaeaID ) RequestInfo(p->dwCharID,FALSE);
		} break;
	case NET_MSG_GCTRL_MONSTER_HUNT_F2A_BATTLEINFO_PC:
		{ GLMSG::SNET_MONSTER_HUNT_F2A_BATTLEINFO_PC* p=(GLMSG::SNET_MONSTER_HUNT_F2A_BATTLEINFO_PC*)nmg; RequestInfo(p->dwCharID,p->bMonsterHuntMap); } break;
	case NET_MSG_GCTRL_MONSTER_HUNT_F2A_ROOM_ACK:
		{ HandleRoomAck(*(GLMSG::SNETPC_MONSTER_HUNT_ROOM_ACK*)nmg); } break;
	}
	return S_OK;
}
