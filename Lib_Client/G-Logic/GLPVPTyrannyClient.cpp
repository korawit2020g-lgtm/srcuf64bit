#include "StdAfx.h"
#include "GLPVPTyrannyClient.h"

#include "GLGaeaClient.h"
#include "GLCharacter.h"
#include "DxGlobalStage.h"

#include "InnerInterface.h"
#include "UITextControl.h"
#include "GameTextControl.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

GLPVPTyrannyClient& GLPVPTyrannyClient::GetInstance()
{
	static GLPVPTyrannyClient cInstance;
	return cInstance;
}

bool GLPVPTyrannyClient::FrameMove ( float fTime, float fElapsedTime  )
{
	if( m_emState == TYRANNY_STATE_REGISTER ||
		m_emState == TYRANNY_STATE_BATTLE ||
		m_emState == TYRANNY_STATE_REWARD ){
		if ( m_fRemain > 0.0f ){
			m_fRemain -= fElapsedTime;
		}
	}

	if ( m_bRevivePending )
	{
		GLCharacter* pChar = GLGaeaClient::GetInstance().GetCharacter();
		if ( pChar && pChar->IsValidBody() &&
			!pChar->IsACTION(GLAT_DIE) && !pChar->IsACTION(GLAT_FALLING) )
		{
			m_bRevivePending = false;
			m_fReviveRetryTimer = 0.0f;
		}
		else
		{
			m_fReviveRetryTimer += fElapsedTime;
			if ( m_fReviveRetryTimer >= 0.5f )
			{
				m_fReviveRetryTimer = 0.0f;
				RequestRevive();
			}
		}
	}

	return true;
}

void GLPVPTyrannyClient::SetEventState( TYRANNY_STATE emState )
{
	switch( emState )
	{
	case TYRANNY_STATE_ENDED:
		{
			DoStateEnd();
		}break;

	case TYRANNY_STATE_REGISTER:
		{
			DoStateRegister();
		}break;

	case TYRANNY_STATE_BATTLE:
		{
			DoStateBattle();
		}break;

	case TYRANNY_STATE_REWARD:
		{
			DoStateReward();
		}break;
	};

	m_emState = emState;
}

void GLPVPTyrannyClient::DoStateRegister()
{
	CInnerInterface::GetInstance().PrintConsoleText( ID2GAMEINTEXT("PVP_TYRANNY_REG") );
	CInnerInterface::GetInstance().ShowExtraNotice( NS_UITEXTCOLOR::WHITE, ID2GAMEINTEXT("PVP_TYRANNY_REG") );
}

void GLPVPTyrannyClient::DoStateBattle()
{
	CInnerInterface::GetInstance().PrintConsoleText( ID2GAMEINTEXT("PVP_TYRANNY_BATTLE") );
	CInnerInterface::GetInstance().ShowExtraNotice( NS_UITEXTCOLOR::WHITE, ID2GAMEINTEXT("PVP_TYRANNY_BATTLE") );

	ResetScore();

	m_wLastWinner = TYRANNY_SCHOOL_SIZE;

	for( int i=0; i<TYRANNY_MINI_RANKING_NUM; ++i )
		m_sLastTop[i] = TYRANNY_PLAYER_DATA();
}

void GLPVPTyrannyClient::DoStateReward()
{
	CInnerInterface::GetInstance().PrintConsoleText( ID2GAMEINTEXT("PVP_TYRANNY_REWARD") );
	CInnerInterface::GetInstance().ShowExtraNotice( NS_UITEXTCOLOR::WHITE, ID2GAMEINTEXT("PVP_TYRANNY_REWARD") );
}

void GLPVPTyrannyClient::DoStateEnd()
{
	CInnerInterface::GetInstance().PrintConsoleText( ID2GAMEINTEXT("PVP_TYRANNY_ENDED") );
	CInnerInterface::GetInstance().ShowExtraNotice( NS_UITEXTCOLOR::WHITE, ID2GAMEINTEXT("PVP_TYRANNY_ENDED") );

	m_fRemain = 0.0f;
	m_bRegistered = false;
	m_bQueued = false;
	m_wQueueNum = 0;
	m_bShowStartNotice = FALSE;

	ResetScore();
}

void GLPVPTyrannyClient::NotifyTimeToStart( WORD wTime )
{
	if ( wTime > 0 ){
		CInnerInterface::GetInstance().PrintConsoleText( ID2GAMEINTEXT("PVP_TYRANNY_TOBATTLE"), wTime );
		CInnerInterface::GetInstance().ShowExtraNotice( NS_UITEXTCOLOR::WHITE, ID2GAMEINTEXT("PVP_TYRANNY_TOBATTLE"), wTime );
	}
}

void GLPVPTyrannyClient::DoRegister()
{
    if ( m_emState != TYRANNY_STATE_REGISTER && m_emState != TYRANNY_STATE_BATTLE )
    {
        CInnerInterface::GetInstance().PrintMsgTextDlg ( NS_UITEXTCOLOR::DISABLE, ID2GAMEINTEXT("TYRANNY_REGISTER_FB_NOTPOSSIBLE") );
        return;
    }

    if( DxGlobalStage::GetInstance().GetChannel() != 0 ){
        CInnerInterface::GetInstance().PrintMsgText ( NS_UITEXTCOLOR::NEGATIVE, ID2GAMEINTEXT("TYRANNY_REGISTER_FB_INVALID_CHANNEL") );
        return;
    }

    GLCharacter* pChar = GLGaeaClient::GetInstance().GetCharacter();
    const BOOL bWantRegister = ( m_emState == TYRANNY_STATE_REGISTER && !m_bRegistered )
        || ( m_emState == TYRANNY_STATE_BATTLE && !m_bRegistered );
    if ( bWantRegister && pChar && pChar->m_dwGuild == CLUB_NULL )
    {
        CInnerInterface::GetInstance().PrintMsgText( NS_UITEXTCOLOR::DISABLE, ID2GAMEINTEXT("TYRANNY_REGISTER_FB_NO_GUILD") ); /*ufdev register want guild*/
        return;
    }

    // ====== ��? REGISTER: toggle register/unregister ������ ======
    if ( m_emState == TYRANNY_STATE_REGISTER )
    {
        GLMSG::SNETPC_TYRANNY_C2A_REGISTER_REQ netmsgregister;
        netmsgregister.bRegister = !m_bRegistered;
        netmsgregister.wLevel = GLGaeaClient::GetInstance().GetCharacter()->m_wLevel;
        netmsgregister.dwCharID = GLGaeaClient::GetInstance().GetCharacter()->m_dwCharID;
        NETSEND ( &netmsgregister );
        return;
    }

    // ====== ��? BATTLE: ???��?����������? ======
    if ( m_emState == TYRANNY_STATE_BATTLE )
    {
        PLANDMANCLIENT pLand = GLGaeaClient::GetInstance().GetActiveMap();
        if ( pLand && pLand->m_bPVPTyrannyMap )
        {
            CInnerInterface::GetInstance().PrintMsgTextDlg ( NS_UITEXTCOLOR::PALEGREEN, ID2GAMEINTEXT("TYRANNY_REJOIN_FB_INBATTLE") );
            return;
        }

        // ����� registered ���� -> rejoin ������
        if ( m_bRegistered && pChar && pChar->m_dwGuild == CLUB_NULL )
        {
            CInnerInterface::GetInstance().PrintMsgText( NS_UITEXTCOLOR::DISABLE, ID2GAMEINTEXT("TYRANNY_REGISTER_FB_NO_GUILD") ); /*ufdev register want guild*/
            return;
        }

        if ( m_bRegistered )
        {
            GLMSG::SNETPC_TYRANNY_C2A_REJOIN_REQ netmsgrejoin;
            netmsgrejoin.dwCharID = GLGaeaClient::GetInstance().GetCharacter()->m_dwCharID;
            NETSEND ( &netmsgrejoin );
            return;
        }

        // ����?��� registered -> late register (��������?�� 2 �� auto rejoin ���)
        GLMSG::SNETPC_TYRANNY_C2A_REGISTER_REQ netmsgregister;
        netmsgregister.bRegister = TRUE;
        netmsgregister.wLevel = GLGaeaClient::GetInstance().GetCharacter()->m_wLevel;
        netmsgregister.dwCharID = GLGaeaClient::GetInstance().GetCharacter()->m_dwCharID;
        NETSEND ( &netmsgregister );
        return;
    }
}


void GLPVPTyrannyClient::RequestRevive()
{
	GLCharacter* pChar = GLGaeaClient::GetInstance().GetCharacter();
	if ( !pChar )	return;

	if ( !pChar->IsDie() && !pChar->IsACTION(GLAT_DIE) && !pChar->IsACTION(GLAT_FALLING) )
	{
		m_bRevivePending = false;
		m_fReviveRetryTimer = 0.0f;
		return;
	}

	if ( m_emState != TYRANNY_STATE_BATTLE && m_emState != TYRANNY_STATE_REWARD )
	{
		pChar->ReqReBirth();
		CInnerInterface::GetInstance().CloseAllWindow();
		m_bRevivePending = false;
		m_fReviveRetryTimer = 0.0f;
		return;
	}

	pChar->SetSTATE(EM_ACT_DIE);

	GLMSG::SNETPC_TYRANNY_C2F_REVIVE_REQ netmsgrevive;
	netmsgrevive.dwCharID = pChar->m_dwCharID;
	NETSENDTOFIELD ( &netmsgrevive );

	m_bRevivePending = true;
	m_fReviveRetryTimer = 0.0f;
}

void GLPVPTyrannyClient::DoRevive()
{
	CInnerInterface::GetInstance().CloseAllWindow();
	RequestRevive();
}

void GLPVPTyrannyClient::ClearRevivePending()
{
	m_bRevivePending = false;
	m_fReviveRetryTimer = 0.0f;
}

void GLPVPTyrannyClient::RequestTowerInfo()
{
	PLANDMANCLIENT plandclient = GLGaeaClient::GetInstance().GetActiveMap();
	if ( !plandclient )	return;

	if ( !plandclient->m_bPVPTyrannyMap )	return;

	GLMSG::SNETPC_TYRANNY_C2A_TOWER_OWNER_INFO_REQ netmsgtowerinforeq;
	netmsgtowerinforeq.dwCharID = GLGaeaClient::GetInstance().GetCharacter()->m_dwCharID;
	NETSEND ( &netmsgtowerinforeq );
}

void GLPVPTyrannyClient::ResetScore()
{
	for( int i=0; i<TYRANNY_TOWER_SIZE; ++i )
		m_wTowerOwner[i] = TYRANNY_SCHOOL_SIZE;

	m_vecRankingAll.clear();
	m_vecRankingSG.clear();
	m_vecRankingMP.clear();
	m_vecRankingPHX.clear();
}

TYRANNY_PLAYER_DATA* GLPVPTyrannyClient::GetOwnRanking()
{
	if ( m_vecRankingAll.empty() )	return NULL;

	DWORD dwcharid = GLGaeaClient::GetInstance().GetCharacter()->m_dwCharID;

	for( size_t i=0; i<m_vecRankingAll.size(); ++i )
	{
		TYRANNY_PLAYER_DATA& sranking = m_vecRankingAll[i];
		if ( dwcharid == sranking.dwInfoCharID )
		{
			return &sranking;
			break;
		}
	}

	return NULL;
}

int GLPVPTyrannyClient::GetRankingSize( int nType )
{
	switch( nType )
	{
	case TYRANNY_SCHOOL_SG:
		return (int)m_vecRankingSG.size();
		break;

	case TYRANNY_SCHOOL_MP:
		return (int)m_vecRankingMP.size();
		break;

	case TYRANNY_SCHOOL_PHX:
		return (int)m_vecRankingPHX.size();
		break;
	};

	return (int)m_vecRankingAll.size();
}

TYRANNY_PLAYER_DATA_VEC& GLPVPTyrannyClient::GetRankingVector( int nType )
{
	switch( nType )
	{
	case TYRANNY_SCHOOL_SG:
		return m_vecRankingSG;
		break;

	case TYRANNY_SCHOOL_MP:
		return m_vecRankingMP;
		break;

	case TYRANNY_SCHOOL_PHX:
		return m_vecRankingPHX;
		break;
	};

	return m_vecRankingAll;
}

void GLPVPTyrannyClient::RequestMapExit()
{
	GLMSG::SNETPC_TYRANNY_C2A_MAPEXIT_REQ netmsgexit;
	netmsgexit.dwCharID = GLGaeaClient::GetInstance().GetCharacter()->m_dwCharID;
	NETSEND ( &netmsgexit );
}