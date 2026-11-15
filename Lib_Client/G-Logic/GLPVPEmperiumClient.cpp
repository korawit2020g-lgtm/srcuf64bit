#include "StdAfx.h"
#include "./GLPVPEmperiumClient.h"

#include "./GLGaeaClient.h"
#include "./DxGlobalStage.h"

#include "../Lib_ClientUI/Interface/InnerInterface.h"
#include "../Lib_ClientUI/Interface/UITextControl.h"
#include "../Lib_ClientUI/Interface/GameTextControl.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

GLPVPEmperiumClient& GLPVPEmperiumClient::GetInstance()
{
	static GLPVPEmperiumClient cInstance;
	return cInstance;
}

bool GLPVPEmperiumClient::FrameMove ( float fTime, float fElapsedTime  )
{
	if( m_emState == EMPERIUM_STATE_REGISTER ||
		m_emState == EMPERIUM_STATE_BATTLE ||
		m_emState == EMPERIUM_STATE_REWARD ){
			if ( m_fRemain > 0.0f ){
				m_fRemain -= fElapsedTime;
			}
		}

		return true;
}

void GLPVPEmperiumClient::SetEventState( EMPERIUM_STATE emState )
{
	switch( emState )
	{
	case EMPERIUM_STATE_ENDED:
		{
			DoStateEnd();
		}break;

	case EMPERIUM_STATE_REGISTER:
		{
			DoStateRegister();
		}break;

	case EMPERIUM_STATE_BATTLE:
		{
			DoStateBattle();
		}break;

	case EMPERIUM_STATE_REWARD:
		{
			DoStateReward();
		}break;
	};

	m_emState = emState;
}

void GLPVPEmperiumClient::DoStateRegister()
{
	CInnerInterface::GetInstance().PrintConsoleText( ID2GAMEINTEXT("PVP_EMPERIUM_REG") );
	CInnerInterface::GetInstance().ShowExtraNotice( NS_UITEXTCOLOR::WHITE, ID2GAMEINTEXT("PVP_EMPERIUM_REG") );
}

void GLPVPEmperiumClient::DoStateBattle()
{
	CInnerInterface::GetInstance().PrintConsoleText( ID2GAMEINTEXT("PVP_EMPERIUM_BATTLE") );
	CInnerInterface::GetInstance().ShowExtraNotice( NS_UITEXTCOLOR::WHITE, ID2GAMEINTEXT("PVP_EMPERIUM_BATTLE") );

	ResetScore();

	m_dwGuiIDLastWinner = CLUB_NULL;
	m_dwGuiIDMarkVerLastWinner = 0;
	m_strGuiIDNameLastWinner = "";

	for( int i=0; i<EMPERIUM_MINI_RANKING_NUM; ++i )
		m_sLastTop[i] = EMPERIUM_PLAYER_DATA();
}

void GLPVPEmperiumClient::DoStateReward()
{
	CInnerInterface::GetInstance().PrintConsoleText( ID2GAMEINTEXT("PVP_EMPERIUM_REWARD") );
	CInnerInterface::GetInstance().ShowExtraNotice( NS_UITEXTCOLOR::WHITE, ID2GAMEINTEXT("PVP_EMPERIUM_REWARD") );
}

void GLPVPEmperiumClient::DoStateEnd()
{
	CInnerInterface::GetInstance().PrintConsoleText( ID2GAMEINTEXT("PVP_EMPERIUM_ENDED") );
	CInnerInterface::GetInstance().ShowExtraNotice( NS_UITEXTCOLOR::WHITE, ID2GAMEINTEXT("PVP_EMPERIUM_ENDED") );

	m_fRemain = 0.0f;
	m_bRegistered = false;
	m_bQueued = false;
	m_wQueueNum = 0;
	m_bShowStartNotice = FALSE;

	ResetScore();
}

void GLPVPEmperiumClient::NotifyTimeToStart( WORD wTime )
{
	if ( wTime > 0 ){
		CInnerInterface::GetInstance().PrintConsoleText( ID2GAMEINTEXT("PVP_EMPERIUM_TOBATTLE"), wTime );
		CInnerInterface::GetInstance().PVPEmperiumShowNotice( NS_UITEXTCOLOR::WHITE, ID2GAMEINTEXT("PVP_EMPERIUM_TOBATTLE"), wTime );
	}
}

void GLPVPEmperiumClient::DoRegister()
{
	if ( m_emState != EMPERIUM_STATE_REGISTER && m_emState != EMPERIUM_STATE_BATTLE )
	{
		CInnerInterface::GetInstance().PrintMsgTextDlg ( NS_UITEXTCOLOR::DISABLE, ID2GAMEINTEXT("EMPERIUM_REGISTER_FB_NOTPOSSIBLE") );
		return;
	}

	if( DxGlobalStage::GetInstance().GetChannel() != 0 ){
		CInnerInterface::GetInstance().PrintMsgText ( NS_UITEXTCOLOR::NEGATIVE, ID2GAMEINTEXT("EMPERIUM_REGISTER_FB_INVALID_CHANNEL") );
		return;
	}

	GLCharacter* pChar = GLGaeaClient::GetInstance().GetCharacter(); /*ufdev emperium 22-07-69*/
	const BOOL bWantRegister = ( m_emState == EMPERIUM_STATE_REGISTER && !m_bRegistered )
		|| ( m_emState == EMPERIUM_STATE_BATTLE && !m_bRegistered );
	if ( bWantRegister && pChar && pChar->m_dwGuild == CLUB_NULL )
	{
		CInnerInterface::GetInstance().PrintMsgText( NS_UITEXTCOLOR::DISABLE, ID2GAMEINTEXT("EMPERIUM_REGISTER_FB_INVALID_GUILD") );
		return;
	}

	if ( m_emState == EMPERIUM_STATE_REGISTER )
	{
		GLMSG::SNETPC_EMPERIUM_C2A_REGISTER_REQ netmsgregister;
		netmsgregister.bRegister = !m_bRegistered;
		netmsgregister.wLevel = GLGaeaClient::GetInstance().GetCharacter()->m_wLevel;
		netmsgregister.dwCharID = GLGaeaClient::GetInstance().GetCharacter()->m_dwCharID;

		NETSEND ( &netmsgregister );
		return;
	}

	// /*ufdev emperium 22-07-69*/ late register and rejoin during battle
	if ( m_emState == EMPERIUM_STATE_BATTLE )
	{
		PLANDMANCLIENT pLand = GLGaeaClient::GetInstance().GetActiveMap();
		if ( pLand && pLand->m_bPVPEmperiumMap )
		{
			CInnerInterface::GetInstance().PrintMsgTextDlg ( NS_UITEXTCOLOR::PALEGREEN, ID2GAMEINTEXT("EMPERIUM_REJOIN_FB_INBATTLE") );
			return;
		}

		if ( m_bRegistered && pChar && pChar->m_dwGuild == CLUB_NULL )
		{
			CInnerInterface::GetInstance().PrintMsgText( NS_UITEXTCOLOR::DISABLE, ID2GAMEINTEXT("EMPERIUM_REGISTER_FB_INVALID_GUILD") );
			return;
		}

		if ( m_bRegistered )
		{
			GLMSG::SNETPC_EMPERIUM_C2A_REJOIN_REQ netmsgrejoin;
			netmsgrejoin.dwCharID = GLGaeaClient::GetInstance().GetCharacter()->m_dwCharID;
			NETSEND ( &netmsgrejoin );
			return;
		}

		GLMSG::SNETPC_EMPERIUM_C2A_REGISTER_REQ netmsgregister;
		netmsgregister.bRegister = TRUE;
		netmsgregister.wLevel = GLGaeaClient::GetInstance().GetCharacter()->m_wLevel;
		netmsgregister.dwCharID = GLGaeaClient::GetInstance().GetCharacter()->m_dwCharID;
		NETSEND ( &netmsgregister );
		return;
	}
}

void GLPVPEmperiumClient::DoRevive()
{
	if ( !GLGaeaClient::GetInstance().GetCharacter()->IsDie () )
	{
		return;
	}

	if ( m_emState != EMPERIUM_STATE_BATTLE && m_emState != EMPERIUM_STATE_REWARD )
	{
		GLGaeaClient::GetInstance().GetCharacter()->ReqReBirth();
		CInnerInterface::GetInstance().CloseAllWindow();
		return;
	}

	CInnerInterface::GetInstance().CloseAllWindow();
	GLGaeaClient::GetInstance().GetCharacter()->SetSTATE(EM_ACT_DIE);

	GLMSG::SNETPC_EMPERIUM_C2F_REVIVE_REQ netmsgrevive;
	netmsgrevive.dwCharID = GLGaeaClient::GetInstance().GetCharacter()->m_dwCharID;
	NETSENDTOFIELD ( &netmsgrevive );
}

void GLPVPEmperiumClient::RequestEmperiumInfo()
{
	PLANDMANCLIENT plandclient = GLGaeaClient::GetInstance().GetActiveMap();
	if ( !plandclient )	return;

	if ( !plandclient->m_bPVPEmperiumMap )	return;

	GLMSG::SNETPC_EMPERIUM_C2A_EMPERIUM_OWNER_INFO_REQ netmsgemperiuminforeq;
	netmsgemperiuminforeq.dwCharID = GLGaeaClient::GetInstance().GetCharacter()->m_dwCharID;
	NETSEND ( &netmsgemperiuminforeq );
}

void GLPVPEmperiumClient::ResetScore()
{
	m_dwEmperiumGuiID = CLUB_NULL;
	m_dwEmperiumGuiIDMarkVer = 0;
	m_strEmperiumGuiIDName = "";

	m_vecRankingAll.clear();
	m_vecRankingSG.clear();
	m_vecRankingMP.clear();
	m_vecRankingPHX.clear();
}

EMPERIUM_PLAYER_DATA* GLPVPEmperiumClient::GetOwnRanking()
{
	if ( m_vecRankingAll.empty() )	return NULL;

	DWORD dwcharid = GLGaeaClient::GetInstance().GetCharacter()->m_dwCharID;

	for( size_t i=0; i<m_vecRankingAll.size(); ++i )
	{
		EMPERIUM_PLAYER_DATA& sranking = m_vecRankingAll[i];
		if ( dwcharid == sranking.dwInfoCharID )
		{
			return &sranking;
			break;
		}
	}

	return NULL;
}

int GLPVPEmperiumClient::GetRankingSize( int nType )
{
	switch( nType )
	{
	case EMPERIUM_SCHOOL_SG:
		return (int)m_vecRankingSG.size();
		break;

	case EMPERIUM_SCHOOL_MP:
		return (int)m_vecRankingMP.size();
		break;

	case EMPERIUM_SCHOOL_PHX:
		return (int)m_vecRankingPHX.size();
		break;
	};

	return (int)m_vecRankingAll.size();
}

EMPERIUM_PLAYER_DATA_VEC& GLPVPEmperiumClient::GetRankingVector( int nType )
{
	switch( nType )
	{
	case EMPERIUM_SCHOOL_SG:
		return m_vecRankingSG;
		break;

	case EMPERIUM_SCHOOL_MP:
		return m_vecRankingMP;
		break;

	case EMPERIUM_SCHOOL_PHX:
		return m_vecRankingPHX;
		break;
	};

	return m_vecRankingAll;
}

void GLPVPEmperiumClient::RequestMapExit()
{
	GLMSG::SNETPC_EMPERIUM_C2A_MAPEXIT_REQ netmsgexit;
	netmsgexit.dwCharID = GLGaeaClient::GetInstance().GetCharacter()->m_dwCharID;
	NETSEND ( &netmsgexit );
}