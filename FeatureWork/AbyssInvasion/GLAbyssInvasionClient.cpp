#include "StdAfx.h"
#include "GLAbyssInvasionClient.h"
#include "GLContrlAbyssInvasionMsg.h"
#include "GLGaeaClient.h"
#include "GLCharacter.h"
#include "DxGlobalStage.h"
#include "InnerInterface.h"
#include "UITextControl.h"
#include "GameTextControl.h"
#include "RANPARAM.h"

namespace
{
    const char* AbyssClientText(const char* key,const char* fallback)
    {
        const char* text=CGameTextMan::GetInstance().FindGameInText(key,fallback);
        return (text && text[0])?text:fallback;
    }
}

GLAbyssInvasionClient::GLAbyssInvasionClient()
	: m_bEnabled(FALSE), m_bInRoom(FALSE), m_bRoomActive(FALSE), m_wLevelReq(1)
	, m_byEntryRemain(0), m_byEntryLimit(0), m_byResetRemain(0), m_byResetLimit(0), m_bResetUnlimited(TRUE)
	, m_wWave(0), m_wWaveCount(0), m_dwRemain(0), m_fRequest(0) {}

GLAbyssInvasionClient& GLAbyssInvasionClient::GetInstance()
{
	static GLAbyssInvasionClient instance; return instance;
}

void GLAbyssInvasionClient::FrameMove( float fElapsed )
{
	if ( !RANPARAM::bFeatureDungeon || !RANPARAM::bFeatureAbyssInvasion )
	{ m_bEnabled=FALSE; m_bInRoom=FALSE; m_bRoomActive=FALSE; m_dwRemain=0; m_fRequest=0; return; }
	if ( m_dwRemain>0 ) { static float tick=0; tick+=fElapsed; if(tick>=1.0f){DWORD n=(DWORD)tick; m_dwRemain=m_dwRemain>n?m_dwRemain-n:0;tick-=n;} }
	m_fRequest+=fElapsed; if(m_fRequest>=5.0f){RequestInfo();m_fRequest=0;}
}

void GLAbyssInvasionClient::RequestInfo()
{
	if ( !RANPARAM::bFeatureDungeon || !RANPARAM::bFeatureAbyssInvasion ) return;
	GLCharacter* p=GLGaeaClient::GetInstance().GetCharacter(); if(!p)return;
	GLMSG::SNETPC_ABYSS_INFO_REQ msg; msg.dwCharID=p->m_dwCharID; NETSEND(&msg);
}

void GLAbyssInvasionClient::RequestEnter()
{
	if ( !RANPARAM::bFeatureDungeon || !RANPARAM::bFeatureAbyssInvasion || !m_bEnabled ) return;
	GLCharacter* p=GLGaeaClient::GetInstance().GetCharacter(); if(!p)return;
	GLMSG::SNETPC_ABYSS_ENTER_REQ msg; msg.dwCharID=p->m_dwCharID; NETSEND(&msg);
}

void GLAbyssInvasionClient::RequestRejoin()
{
	if ( !RANPARAM::bFeatureDungeon || !RANPARAM::bFeatureAbyssInvasion || !m_bEnabled ) return;
	GLCharacter* p=GLGaeaClient::GetInstance().GetCharacter(); if(!p)return;
	GLMSG::SNETPC_ABYSS_REJOIN_REQ msg; msg.dwCharID=p->m_dwCharID; NETSEND(&msg);
}

HRESULT GLAbyssInvasionClient::MsgProcess( NET_MSG_GENERIC* nmg )
{
	if(!nmg)return E_FAIL;
	if ( !RANPARAM::bFeatureDungeon || !RANPARAM::bFeatureAbyssInvasion ) return S_OK;
	if(nmg->nType==(EMNET_MSG)NET_MSG_GCTRL_ABYSS_A2C_INFO_FB)
	{
		GLMSG::SNETPC_ABYSS_INFO_FB* p=(GLMSG::SNETPC_ABYSS_INFO_FB*)nmg;
		m_bEnabled=p->bEnabled;m_bInRoom=p->bInRoom;m_bRoomActive=p->bRoomActive;m_wLevelReq=p->wLevelReq;
		m_byEntryRemain=p->byEntryRemain;m_byEntryLimit=p->byEntryLimit;m_byResetRemain=p->byResetRemain;m_byResetLimit=p->byResetLimit;
		m_bResetUnlimited=p->bResetUnlimited;
		m_wWave=p->wWave;m_wWaveCount=p->wWaveCount;m_dwRemain=p->dwRemain;
	}
	else if(nmg->nType==(EMNET_MSG)NET_MSG_GCTRL_ABYSS_A2C_ENTER_FB) RequestInfo();
	else if(nmg->nType==(EMNET_MSG)NET_MSG_GCTRL_ABYSS_A2C_REJOIN_FB) RequestInfo();
	else if(nmg->nType==(EMNET_MSG)NET_MSG_GCTRL_ABYSS_F2C_RESET_FB)
	{
		BYTE result=((GLMSG::SNETPC_ABYSS_RESET_FB*)nmg)->byResult;
        // Select the result first. Never resolve the DB-error label on success.
        const char* key="ABYSS_INVASION_RESET_FAILED";
        const char* fallback="\xC2\xD1\xA7\xE4\xC1\xE8\xCA\xD2\xC1\xD2\xC3\xB6\xC3\xD5\xE0\xAB\xE7\xB5\xC1\xCD\xB9\xE0\xB5\xCD\xC3\xEC\xE0\xC7\xBF\xE4\xB4\xE9\xE3\xB9\xA2\xB3\xD0\xB9\xD5\xE9";
        switch(result)
        {
        case 1: key="ABYSS_INVASION_RESET_SUCCESS";fallback="\xC3\xD5\xE0\xAB\xE7\xB5\xCA\xD4\xB7\xB8\xD4\xEC\xE0\xA2\xE9\xD2\xC1\xCD\xB9\xE0\xB5\xCD\xC3\xEC\xE0\xC7\xBF\xCA\xD3\xE0\xC3\xE7\xA8";break;
        case 2: key="ABYSS_INVASION_RESET_ALREADY";fallback="\xE3\xAA\xE9\xCA\xD4\xB7\xB8\xD4\xEC\xC3\xD5\xE0\xAB\xE7\xB5\xA4\xC3\xBA\xB5\xD2\xC1\xA1\xD3\xCB\xB9\xB4\xE1\xC5\xE9\xC7";break;
        case 3: key="ABYSS_INVASION_RESET_INVALID_ITEM";fallback="\xE4\xC1\xE8\xBE\xBA\xBA\xD1\xB5\xC3\xC3\xD5\xE0\xAB\xE7\xB5\xC1\xCD\xB9\xE0\xB5\xCD\xC3\xEC\xE0\xC7\xBF\xB7\xD5\xE8\xA1\xD3\xCB\xB9\xB4";break;
        case 4: key="ABYSS_INVASION_RESET_DB_ERROR";fallback="\xC3\xD5\xE0\xAB\xE7\xB5\xC1\xCD\xB9\xE0\xB5\xCD\xC3\xEC\xE0\xC7\xBF\xE4\xC1\xE8\xCA\xD3\xE0\xC3\xE7\xA8\x20\xA1\xC3\xD8\xB3\xD2\xE1\xA8\xE9\xA7\x20\x47\x4D\x20\x28\xB0\xD2\xB9\xA2\xE9\xCD\xC1\xD9\xC5\x29";break;
        case 5: key="ABYSS_INVASION_RESET_CONFIG_ERROR";fallback="\xE0\xAB\xD4\xC3\xEC\xBF\xE0\xC7\xCD\xC3\xEC\xC2\xD1\xA7\xE4\xC1\xE8\xE2\xCB\xC5\xB4\xA4\xE8\xD2\xBA\xD1\xB5\xC3\xC3\xD5\xE0\xAB\xE7\xB5\xC1\xCD\xB9\xE0\xB5\xCD\xC3\xEC\xE0\xC7\xBF\x20\xA1\xC3\xD8\xB3\xD2\xE1\xA8\xE9\xA7\x20\x47\x4D";break;
        }
        const char* text=AbyssClientText(key,fallback);
		CInnerInterface::GetInstance().PrintMsgText(
			result==1?NS_UITEXTCOLOR::PALEGREEN:NS_UITEXTCOLOR::DISABLE,text);
		RequestInfo();
	}
	return S_OK;
}
