#include "StdAfx.h"
#include "GLMonsterHuntField.h"
#include "GLContrlMonsterHuntMsg.h"
#include "GLGaeaServer.h"
#include "GLLandMan.h"

GLMonsterHuntField& GLMonsterHuntField::GetInstance()
{
	static GLMonsterHuntField instance;
	return instance;
}

GLMonsterHuntField::GLMonsterHuntField() : m_bValidInstance(FALSE) {}

void GLMonsterHuntField::LoadEvent( std::string strFile )
{
	if ( strFile.empty() ) strFile = "mh1.ini";
	m_emState = MONSTER_HUNT_STATE_ENDED;
	m_sScheduleNext = MONSTER_HUNT_SCHED_NEXT();
	m_vecSchedule.clear();
	m_bValidInstance = FALSE;
	BOOL bLoaded = (Load(strFile) && IsEnabled()) ? TRUE:FALSE;
	if ( bLoaded && !IsDailyPartyMode() ) FindScheduleFirst();
	if ( bLoaded && IsDailyPartyMode() ) m_emState=MONSTER_HUNT_STATE_REGISTER;
	CDebugSet::ToFileWithTime( "_monsterhunt.txt",
		"Field LoadEvent file:%s loaded:%d schedules:%u map:%u,%u limit:%u level:%u",
		strFile.c_str(), bLoaded, (DWORD)m_vecSchedule.size(),
		m_sMap.wMainID, m_sMap.wSubID, m_wPlayerLimit, m_wLevelReq );
}

bool GLMonsterHuntField::SetMapState()
{
	if ( !IsEnabled() || !m_sMap.IsValidNativeID() ) return false;
	SMAPNODE* pMapNode = GLGaeaServer::GetInstance().FindMapNode( m_sMap );
	if ( pMapNode ) pMapNode->bMonsterHuntZone = true;
	GLLandMan* pLand = GLGaeaServer::GetInstance().GetByMapID( m_sMap );
	if ( !pLand ) return false;
	pLand->m_bMonsterHuntMap = true;
	m_bValidInstance = TRUE;
	return true;
}

bool GLMonsterHuntField::FrameMove( float fElapsed )
{
	return true;
}

void GLMonsterHuntField::RequestInfoPC( DWORD dwCharID, BOOL bMonsterHuntMap )
{
	if ( !IsEnabled() ) return;
	GLMSG::SNET_MONSTER_HUNT_F2A_BATTLEINFO_PC msg;
	msg.dwCharID = dwCharID;
	msg.bMonsterHuntMap = bMonsterHuntMap;
	GLGaeaServer::GetInstance().SENDTOAGENT( &msg );
	CDebugSet::ToFileWithTime( "_monsterhunt.txt",
		"Field RequestInfo char:%u eventmap:%d", dwCharID, bMonsterHuntMap );
}

HRESULT GLMonsterHuntField::MsgProcess( NET_MSG_GENERIC* nmg, DWORD dwClientID, DWORD dwGaeaID )
{
	if ( !nmg || !IsEnabled() || (!IsDailyPartyMode() && m_vecSchedule.empty()) ) return S_OK;
	switch ( nmg->nType )
	{
	case NET_MSG_GCTRL_MONSTER_HUNT_A2FC_STATE_REGISTER:
		m_emState = MONSTER_HUNT_STATE_REGISTER;
		break;
	case NET_MSG_GCTRL_MONSTER_HUNT_A2FC_STATE_BATTLE:
		m_emState = MONSTER_HUNT_STATE_BATTLE;
		break;
	case NET_MSG_GCTRL_MONSTER_HUNT_A2FC_STATE_ENDED:
		m_emState = MONSTER_HUNT_STATE_ENDED;
		break;
	case NET_MSG_GCTRL_MONSTER_HUNT_A2FC_NEXTSCHED:
		m_sScheduleNext = ((GLMSG::SNET_MONSTER_HUNT_NEXTSCHED*)nmg)->sScheduleNext;
		break;
	case NET_MSG_GCTRL_MONSTER_HUNT_A2F_PLAYER_DATA:
		// Registration ownership remains authoritative on Agent.
		break;
	}
	return S_OK;
}
