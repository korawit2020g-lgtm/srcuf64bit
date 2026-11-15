#include "StdAfx.h"
#include "GLMonsterHuntClient.h"
#include "GLContrlMonsterHuntMsg.h"
#include "GLGaeaClient.h"
#include "GLCharacter.h"
#include "DxGlobalStage.h"
#include "InnerInterface.h"
#include "GameTextControl.h"
#include "UITextControl.h"
#include "RANPARAM.h"

GLMonsterHuntClient& GLMonsterHuntClient::GetInstance()
{
	static GLMonsterHuntClient instance;
	return instance;
}

GLMonsterHuntClient::GLMonsterHuntClient()
	: m_emState(MONSTER_HUNT_STATE_ENDED), m_fRemain(0.0f)
	, m_wLevelReq(1), m_wPlayerLimit(1), m_bRegistered(FALSE), m_bDailyPartyMode(FALSE)
	, m_byEntryRemain(0), m_byEntryLimit(0), m_byResetRemain(0), m_byResetLimit(0), m_bResetUnlimited(TRUE)
	, m_fInfoRequest(0.0f) {}

bool GLMonsterHuntClient::FrameMove( float fElapsed )
{
	if ( !RANPARAM::bFeatureDungeon || !RANPARAM::bFeatureMonsterHunt ) { m_emState=MONSTER_HUNT_STATE_ENDED; m_fRemain=0; m_bRegistered=FALSE; m_fInfoRequest=0; return false; }
	if ( m_fRemain > 0.0f ) { m_fRemain -= fElapsed; if ( m_fRemain < 0.0f ) m_fRemain = 0.0f; }
	m_fInfoRequest += fElapsed;
	if ( m_fInfoRequest >= 5.0f )
	{
		RequestInfo();
		m_fInfoRequest = 0.0f;
	}
	return true;
}

void GLMonsterHuntClient::RequestInfo()
{
	if ( !RANPARAM::bFeatureDungeon || !RANPARAM::bFeatureMonsterHunt ) return;
	GLCharacter* pChar = GLGaeaClient::GetInstance().GetCharacter();
	if ( !pChar ) return;
	GLMSG::SNETPC_MONSTER_HUNT_INFO_REQ msg;
	msg.dwCharID = pChar->m_dwCharID;
	NETSEND( &msg );
}

void GLMonsterHuntClient::RequestRegister( BOOL bRegister )
{
	if ( !RANPARAM::bFeatureDungeon || !RANPARAM::bFeatureMonsterHunt ) return;
	GLCharacter* pChar = GLGaeaClient::GetInstance().GetCharacter();
	if ( !pChar ) return;
	GLMSG::SNETPC_MONSTER_HUNT_REGISTER_REQ msg;
	msg.dwCharID = pChar->m_dwCharID;
	msg.wLevel = pChar->m_wLevel;
	msg.bRegister = bRegister;
	NETSEND( &msg );
}

void GLMonsterHuntClient::RequestRejoin()
{
	if ( !RANPARAM::bFeatureDungeon || !RANPARAM::bFeatureMonsterHunt ) return;
	GLCharacter* pChar = GLGaeaClient::GetInstance().GetCharacter();
	if ( !pChar ) return;
	GLMSG::SNETPC_MONSTER_HUNT_REJOIN_REQ msg;
	msg.dwCharID = pChar->m_dwCharID;
	NETSEND( &msg );
}

void GLMonsterHuntClient::RequestMapExit()
{
	if ( !m_bRegistered ) return;
	GLCharacter* pChar = GLGaeaClient::GetInstance().GetCharacter();
	if ( !pChar ) return;
	GLMSG::SNETPC_MONSTER_HUNT_MAPEXIT_REQ msg;
	msg.dwCharID = pChar->m_dwCharID;
	NETSEND( &msg );
}

HRESULT GLMonsterHuntClient::MsgProcess( NET_MSG_GENERIC* nmg )
{
	if ( !nmg ) return E_FAIL;
	if ( !RANPARAM::bFeatureDungeon || !RANPARAM::bFeatureMonsterHunt ) return S_OK;
	switch ( nmg->nType )
	{
	case NET_MSG_GCTRL_MONSTER_HUNT_A2FC_STATE_REGISTER:
		m_emState=MONSTER_HUNT_STATE_REGISTER; m_fRemain=((GLMSG::SNET_MONSTER_HUNT_STATE_REGISTER*)nmg)->fTime;
		CInnerInterface::GetInstance().PrintMsgText(NS_UITEXTCOLOR::PALEGREEN,ID2GAMEINTEXT("MONSTER_HUNT_REGISTER_OPEN"));
		break;
	case NET_MSG_GCTRL_MONSTER_HUNT_A2FC_STATE_BATTLE:
		m_emState=MONSTER_HUNT_STATE_BATTLE; m_fRemain=((GLMSG::SNET_MONSTER_HUNT_STATE_BATTLE*)nmg)->fTime;
		CInnerInterface::GetInstance().PrintMsgText(NS_UITEXTCOLOR::PALEGREEN,ID2GAMEINTEXT("MONSTER_HUNT_BATTLE_START"));
		break;
	case NET_MSG_GCTRL_MONSTER_HUNT_A2FC_STATE_ENDED:
		m_emState=MONSTER_HUNT_STATE_ENDED; m_fRemain=0.0f; m_bRegistered=FALSE;
		CInnerInterface::GetInstance().PrintMsgText(NS_UITEXTCOLOR::WHITE,ID2GAMEINTEXT("MONSTER_HUNT_ENDED"));
		break;
	case NET_MSG_GCTRL_MONSTER_HUNT_A2FC_NEXTSCHED:
		m_sScheduleNext=((GLMSG::SNET_MONSTER_HUNT_NEXTSCHED*)nmg)->sScheduleNext;
		break;
	case NET_MSG_GCTRL_MONSTER_HUNT_A2C_BATTLEINFO_PC:
		{
			GLMSG::SNET_MONSTER_HUNT_A2C_BATTLEINFO_PC* p=(GLMSG::SNET_MONSTER_HUNT_A2C_BATTLEINFO_PC*)nmg;
			m_emState=p->emState; m_sScheduleNext=p->sScheduleNext; m_fRemain=p->fTime;
			m_bRegistered=p->bRegistered; m_wLevelReq=p->wLevelReq; m_wPlayerLimit=p->wPlayerLimit;
			m_bDailyPartyMode=p->bDailyPartyMode;
			m_byEntryRemain=p->byEntryRemain; m_byEntryLimit=p->byEntryLimit;
			m_byResetRemain=p->byResetRemain; m_byResetLimit=p->byResetLimit;
			m_bResetUnlimited=p->bResetUnlimited;
		} break;
	case NET_MSG_GCTRL_MONSTER_HUNT_A2C_REGISTER_FB:
		{
			MONSTER_HUNT_REGISTER_FB fb=((GLMSG::SNETPC_MONSTER_HUNT_REGISTER_FB*)nmg)->emFB;
			const char* key="MONSTER_HUNT_REGISTER_NOT_OPEN";
			if(fb==MONSTER_HUNT_REGISTER_FB_LEVEL_LOW) key="MONSTER_HUNT_REGISTER_LEVEL_LOW";
			else if(fb==MONSTER_HUNT_REGISTER_FB_FULL) key="MONSTER_HUNT_REGISTER_FULL";
			else if(fb==MONSTER_HUNT_REGISTER_FB_ALREADY) key="MONSTER_HUNT_REGISTER_ALREADY";
			else if(fb==MONSTER_HUNT_REGISTER_FB_REGISTERED){key="MONSTER_HUNT_REGISTER_SUCCESS";m_bRegistered=TRUE;}
			else if(fb==MONSTER_HUNT_REGISTER_FB_CANCELLED){key="MONSTER_HUNT_REGISTER_CANCELLED";m_bRegistered=FALSE;}
			else if(fb==MONSTER_HUNT_REGISTER_FB_INVALID_CHAR) key="MONSTER_HUNT_REGISTER_INVALID_CHAR";
			else if(fb==MONSTER_HUNT_REGISTER_FB_PARTY_REQUIRED) key="MONSTER_HUNT_PARTY_REQUIRED";
			else if(fb==MONSTER_HUNT_REGISTER_FB_LEADER_REQUIRED) key="MONSTER_HUNT_LEADER_REQUIRED";
			else if(fb==MONSTER_HUNT_REGISTER_FB_MEMBER_OFFLINE) key="MONSTER_HUNT_MEMBER_OFFLINE";
			else if(fb==MONSTER_HUNT_REGISTER_FB_MEMBER_LEVEL_LOW) key="MONSTER_HUNT_MEMBER_LEVEL_LOW";
			else if(fb==MONSTER_HUNT_REGISTER_FB_DAILY_LIMIT) key="MONSTER_HUNT_DAILY_LIMIT";
			else if(fb==MONSTER_HUNT_REGISTER_FB_ROOM_CREATE_FAILED) key="MONSTER_HUNT_ROOM_CREATE_FAILED";
			CInnerInterface::GetInstance().PrintMsgText(fb==MONSTER_HUNT_REGISTER_FB_REGISTERED?NS_UITEXTCOLOR::PALEGREEN:NS_UITEXTCOLOR::DISABLE,ID2GAMEINTEXT(key));
		} break;
	case NET_MSG_GCTRL_MONSTER_HUNT_A2C_REJOIN_FB:
		{
			MONSTER_HUNT_REJOIN_FB fb=((GLMSG::SNETPC_MONSTER_HUNT_REJOIN_FB*)nmg)->emFB;
			const char* key=fb==MONSTER_HUNT_REJOIN_FB_SUCCESS?"MONSTER_HUNT_REJOIN_SUCCESS":(fb==MONSTER_HUNT_REJOIN_FB_NOT_REGISTERED?"MONSTER_HUNT_REJOIN_NOT_REGISTERED":"MONSTER_HUNT_REJOIN_DISABLED");
			CInnerInterface::GetInstance().PrintMsgText(fb==MONSTER_HUNT_REJOIN_FB_SUCCESS?NS_UITEXTCOLOR::PALEGREEN:NS_UITEXTCOLOR::DISABLE,ID2GAMEINTEXT(key));
		} break;
	case NET_MSG_GCTRL_MONSTER_HUNT_F2C_RESET_FB:
		{
			BYTE result=((GLMSG::SNETPC_MONSTER_HUNT_RESET_FB*)nmg)->byResult;
			const char* key="MONSTER_HUNT_RESET_DB_ERROR";
			if ( result==1 ) key="MONSTER_HUNT_RESET_SUCCESS";
			else if ( result==2 ) key="MONSTER_HUNT_RESET_ALREADY";
			else if ( result==3 ) key="MONSTER_HUNT_RESET_INVALID_ITEM";
			CInnerInterface::GetInstance().PrintMsgText(result==1?NS_UITEXTCOLOR::PALEGREEN:NS_UITEXTCOLOR::DISABLE,ID2GAMEINTEXT(key));
		} break;
	}
	return S_OK;
}
