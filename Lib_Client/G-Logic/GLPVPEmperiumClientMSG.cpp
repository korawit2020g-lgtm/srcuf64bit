#include "StdAfx.h"
#include "./GLPVPEmperiumClient.h"
#include "./GLGaeaClient.h"
#include "./DxGlobalStage.h"

#include "../Lib_ClientUI/Interface/InnerInterface.h"
#include "../Lib_ClientUI/Interface/GameTextControl.h"
#include "../Lib_ClientUI/Interface/UITextControl.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

HRESULT GLPVPEmperiumClient::MsgProcess ( NET_MSG_GENERIC* nmg )
{
	if ( !nmg ){
		return E_FAIL;
	}

	switch ( nmg->nType )
	{
	case NET_MSG_GCTRL_EMPERIUM_A2FC_STATE_REGISTER:
		{
			GLMSG::SNET_EMPERIUM_A2FC_STATE_REGISTER* pnetmsg = ( GLMSG::SNET_EMPERIUM_A2FC_STATE_REGISTER* ) nmg;
			SetEventState( EMPERIUM_STATE_REGISTER );
			m_fRemain = pnetmsg->fTime;

			CInnerInterface::GetInstance().SetCompetitionButtonAlarm( TRUE );

		}break;

	case NET_MSG_GCTRL_EMPERIUM_A2FC_STATE_BATTLE:
		{
			GLMSG::SNET_EMPERIUM_A2FC_STATE_BATTLE* pnetmsg = ( GLMSG::SNET_EMPERIUM_A2FC_STATE_BATTLE* ) nmg;
			SetEventState( EMPERIUM_STATE_BATTLE );
			m_fRemain = pnetmsg->fTime;
		}break;

	case NET_MSG_GCTRL_EMPERIUM_A2FC_STATE_REWARD:
		{
			GLMSG::SNET_EMPERIUM_A2FC_STATE_REWARD* pnetmsg = ( GLMSG::SNET_EMPERIUM_A2FC_STATE_REWARD* ) nmg;
			SetEventState( EMPERIUM_STATE_REWARD );
			m_fRemain = pnetmsg->fTime;
		}break;

	case NET_MSG_GCTRL_EMPERIUM_A2FC_STATE_ENDED:
		{
			GLMSG::SNET_EMPERIUM_A2FC_STATE_ENDED* pnetmsg = ( GLMSG::SNET_EMPERIUM_A2FC_STATE_ENDED* ) nmg;
			SetEventState( EMPERIUM_STATE_ENDED );
		}break;

	case NET_MSG_GCTRL_EMPERIUM_A2C_TOBATTLE_TIME:
		{
			GLMSG::SNET_EMPERIUM_A2C_TOBATTLE_TIME* pnetmsg = ( GLMSG::SNET_EMPERIUM_A2C_TOBATTLE_TIME* ) nmg;
			NotifyTimeToStart( pnetmsg->wTime );
		}break;

	case NET_MSG_GCTRL_EMPERIUM_A2FC_NEXTSCHED:
		{
			GLMSG::SNET_EMPERIUM_A2FC_NEXTSCHED* pnetmsg = ( GLMSG::SNET_EMPERIUM_A2FC_NEXTSCHED* ) nmg;
			m_sScheduleNext = pnetmsg->sScheduleNext;
		}break;

	case NET_MSG_GCTRL_EMPERIUM_A2C_BATTLEINFO_PC:
		{
			GLMSG::SNET_EMPERIUM_A2C_BATTLEINFO_PC* pnetmsg = ( GLMSG::SNET_EMPERIUM_A2C_BATTLEINFO_PC* ) nmg;
			m_emState = pnetmsg->emState;
			m_fRemain = pnetmsg->fRemain;
			m_sScheduleNext = pnetmsg->sScheduleNext;
			m_wLevelReq = pnetmsg->wLevelReq;
			m_wPlayerLimit = pnetmsg->wPlayerLimit;
			m_wBattleTime = pnetmsg->wBattleTime;

			if ( m_emState == EMPERIUM_STATE_REGISTER )
			{
				CInnerInterface::GetInstance().SetCompetitionButtonAlarm( TRUE );
			}

			if ( m_emState != EMPERIUM_STATE_REWARD )
			{
				m_vecRankingAll.clear();
				m_vecRankingSG.clear();
				m_vecRankingMP.clear();
				m_vecRankingPHX.clear();
			}

			m_bRegistered = pnetmsg->bRegistered;
			m_bQueued = pnetmsg->bQueued;
			m_wQueueNum = pnetmsg->wQueueNum;
		}break;

	case NET_MSG_GCTRL_EMPERIUM_A2C_REGISTER_FB:
		{
			GLMSG::SNETPC_EMPERIUM_A2C_REGISTER_FB* pnetmsg = ( GLMSG::SNETPC_EMPERIUM_A2C_REGISTER_FB* ) nmg;

			switch( pnetmsg->emFB )
			{
			case EMPERIUM_REGISTER_FB_NOTPOSSIBLE:
				{
					CInnerInterface::GetInstance().PrintMsgText( NS_UITEXTCOLOR::DISABLE, ID2GAMEINTEXT("EMPERIUM_REGISTER_FB_NOTPOSSIBLE") );
				}break;

			case EMPERIUM_REGISTER_FB_INVALID_CHANNEL:
				{
					CInnerInterface::GetInstance().PrintMsgText( NS_UITEXTCOLOR::DISABLE, ID2GAMEINTEXT("EMPERIUM_REGISTER_FB_INVALID_CHANNEL") );
				}break;

			case EMPERIUM_REGISTER_FB_INVALID_CHARID:
				{
					CInnerInterface::GetInstance().PrintMsgText( NS_UITEXTCOLOR::DISABLE, ID2GAMEINTEXT("EMPERIUM_REGISTER_FB_INVALID_CHARID") );
				}break;

			case EMPERIUM_REGISTER_FB_INVALID_MAP: /*ufdev emperium 22-07-69*/
				{
					CInnerInterface::GetInstance().PrintMsgText( NS_UITEXTCOLOR::DISABLE, ID2GAMEINTEXT("EMPERIUM_REGISTER_FB_INVALID_MAP") );
				}break;

			case EMPERIUM_REGISTER_FB_INVALID_SCHOOL:
				{
					CInnerInterface::GetInstance().PrintMsgText( NS_UITEXTCOLOR::DISABLE, ID2GAMEINTEXT("EMPERIUM_REGISTER_FB_INVALID_SCHOOL") );
				}break;

			case EMPERIUM_REGISTER_FB_LEVEL_LOW:
				{
					CInnerInterface::GetInstance().PrintMsgText( NS_UITEXTCOLOR::DISABLE, ID2GAMEINTEXT("EMPERIUM_REGISTER_FB_LEVEL_LOW") );
				}break;

			case EMPERIUM_REGISTER_FB_ALREADY_REG:
				{
					CInnerInterface::GetInstance().PrintMsgText( NS_UITEXTCOLOR::DISABLE, ID2GAMEINTEXT("EMPERIUM_REGISTER_FB_ALREADY_REG") );
				}break;

			case EMPERIUM_REGISTER_FB_ALREADY_QUEUE:
				{
					CInnerInterface::GetInstance().PrintMsgText( NS_UITEXTCOLOR::DISABLE, ID2GAMEINTEXT("EMPERIUM_REGISTER_FB_ALREADY_QUEUE") );
				}break;

			case EMPERIUM_REGISTER_FB_QUEUED:
				{
					CInnerInterface::GetInstance().PrintMsgText( NS_UITEXTCOLOR::PALEGREEN, ID2GAMEINTEXT("EMPERIUM_REGISTER_FB_QUEUED") );
					m_bRegistered = TRUE;
					if ( pnetmsg->wQueueNum != 0 ){
						m_bQueued = TRUE;
						m_wQueueNum = pnetmsg->wQueueNum;
						CInnerInterface::GetInstance().PrintMsgText( NS_UITEXTCOLOR::PALEGREEN, ID2GAMEINTEXT("EMPERIUM_REGISTER_FB_QUEUED_NUM"), m_wQueueNum );
					}
				}break;

			case EMPERIUM_REGISTER_FB_REGISTERED:
				{
					CInnerInterface::GetInstance().PrintMsgText( NS_UITEXTCOLOR::PALEGREEN, ID2GAMEINTEXT("EMPERIUM_REGISTER_FB_REGISTERED") );
					m_bRegistered = TRUE;
					m_bQueued = FALSE;
					m_wQueueNum = 0;

					// /*ufdev emperium 22-07-69*/ auto rejoin if registered during battle
					if ( m_emState == EMPERIUM_STATE_BATTLE )
					{
						PLANDMANCLIENT pLand = GLGaeaClient::GetInstance().GetActiveMap();
						if ( pLand && !pLand->m_bPVPEmperiumMap )
						{
							GLMSG::SNETPC_EMPERIUM_C2A_REJOIN_REQ netmsgrejoin;
							netmsgrejoin.dwCharID = GLGaeaClient::GetInstance().GetCharacter()->m_dwCharID;
							NETSEND( &netmsgrejoin );
						}
					}
				}break;

			case EMPERIUM_REGISTER_FB_CANCEL_REG:
				{
					CInnerInterface::GetInstance().PrintMsgText( NS_UITEXTCOLOR::DISABLE, ID2GAMEINTEXT("EMPERIUM_REGISTER_FB_CANCEL_REG") );
					m_bRegistered = FALSE;
					m_bQueued = FALSE;
					m_wQueueNum = 0;
				}break;

			case EMPERIUM_REGISTER_FB_CANCEL_FAIL:
				{
					CInnerInterface::GetInstance().PrintMsgText( NS_UITEXTCOLOR::DISABLE, ID2GAMEINTEXT("EMPERIUM_REGISTER_FB_CANCEL_FAIL") );
				}break;

			case EMPERIUM_REGISTER_FB_NO_CLUB:
				{
					CInnerInterface::GetInstance().PrintMsgText( NS_UITEXTCOLOR::DISABLE, ID2GAMEINTEXT("EMPERIUM_REGISTER_FB_INVALID_GUILD") );
				}break;

			};
		}break;

	case NET_MSG_GCTRL_EMPERIUM_A2C_REJOIN_FB:
		{
			GLMSG::SNETPC_EMPERIUM_A2C_REJOIN_FB* pnetmsg = ( GLMSG::SNETPC_EMPERIUM_A2C_REJOIN_FB* ) nmg;
			switch( pnetmsg->emFB )
			{
			case EMPERIUM_REJOIN_FB_FAILED:
				CInnerInterface::GetInstance().PrintMsgText( NS_UITEXTCOLOR::DISABLE, ID2GAMEINTEXT("EMPERIUM_REJOIN_FB_FAILED") );
				break;

			case EMPERIUM_REJOIN_FB_NOTPOSSIBLE:
				CInnerInterface::GetInstance().PrintMsgText( NS_UITEXTCOLOR::DISABLE, ID2GAMEINTEXT("EMPERIUM_REJOIN_FB_NOTPOSSIBLE") );
				break;

			case EMPERIUM_REJOIN_FB_NOT_REGISTERED:
				CInnerInterface::GetInstance().PrintMsgText( NS_UITEXTCOLOR::DISABLE, ID2GAMEINTEXT("EMPERIUM_REJOIN_FB_NOT_REGISTERED") );
				break;

			case EMPERIUM_REJOIN_FB_INVALID_CHARID:
				CInnerInterface::GetInstance().PrintMsgText( NS_UITEXTCOLOR::DISABLE, ID2GAMEINTEXT("EMPERIUM_REJOIN_FB_INVALID_CHARID") );
				break;

			case EMPERIUM_REJOIN_FB_INBATTLE:
				CInnerInterface::GetInstance().PrintMsgText( NS_UITEXTCOLOR::PALEGREEN, ID2GAMEINTEXT("EMPERIUM_REJOIN_FB_INBATTLE") );
				break;

			case EMPERIUM_REJOIN_FB_INVALID_GUILD:
				CInnerInterface::GetInstance().PrintMsgText( NS_UITEXTCOLOR::DISABLE, ID2GAMEINTEXT("EMPERIUM_REJOIN_FB_INVALID_GUILD") );
				break;
			};
		}break;

	case NET_MSG_GCTRL_EMPERIUM_A2C_QUEUE_MOVED:
		{
			CInnerInterface::GetInstance().PrintMsgText( NS_UITEXTCOLOR::PALEGREEN, ID2GAMEINTEXT("EMPERIUM_REGISTER_FB_REGISTERED") );
			m_bRegistered = TRUE;
			m_bQueued = FALSE;
			m_wQueueNum = 0;
		}break;

	case NET_MSG_GCTRL_EMPERIUM_A2C_QUEUE_UPDATE:
		{
			GLMSG::SNETPC_EMPERIUM_A2C_QUEUE_UPDATE* pnetmsg = ( GLMSG::SNETPC_EMPERIUM_A2C_QUEUE_UPDATE* ) nmg;
			if ( pnetmsg->wQueueNum != 0 && m_bQueued && m_bRegistered ){
				m_wQueueNum = pnetmsg->wQueueNum;
				CInnerInterface::GetInstance().PrintMsgText( NS_UITEXTCOLOR::PALEGREEN, ID2GAMEINTEXT("EMPERIUM_REGISTER_FB_QUEUED_NUM"), m_wQueueNum );
			}
		}break;

	case NET_MSG_GCTRL_EMPERIUM_F2C_EMPERIUM_CAPTURE:
		{
			GLMSG::SNETPC_EMPERIUM_F2C_EMPERIUM_CAPTURE* pnetmsg = ( GLMSG::SNETPC_EMPERIUM_F2C_EMPERIUM_CAPTURE* ) nmg;
			m_dwEmperiumGuiID			= pnetmsg->dwEmperiumGuiID;
			m_dwEmperiumGuiIDMarkVer	= pnetmsg->dwEmperiumGuiIDMarkVer;
			m_strEmperiumGuiIDName		= pnetmsg->strEmperiumGuiIDName;

			CInnerInterface::GetInstance().PVPEmperiumShowBackNotice();
			CInnerInterface::GetInstance().PVPEmperiumShowNotice( NS_UITEXTCOLOR::PALEGREEN, ID2GAMEINTEXT("EMPERIUM_CAPTURE_INFO2"), m_strEmperiumGuiIDName.c_str() );	
			CInnerInterface::GetInstance().PrintMsgText( NS_UITEXTCOLOR::PALEGREEN, ID2GAMEINTEXT("EMPERIUM_CAPTURE_INFO"), m_strEmperiumGuiIDName.c_str() );
		}
		break;

	case NET_MSG_GCTRL_EMPERIUM_A2C_EMPERIUM_INFO:
		{
			GLMSG::SNETPC_EMPERIUM_A2C_EMPERIUM_OWNER_INFO* pnetmsg = ( GLMSG::SNETPC_EMPERIUM_A2C_EMPERIUM_OWNER_INFO* ) nmg;
			m_dwGuiIDLastWinner			= pnetmsg->dwGuiIDLastWinner;
			m_dwGuiIDMarkVerLastWinner	= pnetmsg->dwGuiIDMarkVerLastWinner;
			m_strGuiIDNameLastWinner	= pnetmsg->strGuiIDNameLastWinner;

			m_dwEmperiumGuiID			= pnetmsg->dwEmperiumGuiID;
			m_dwEmperiumGuiIDMarkVer	= pnetmsg->dwEmperiumGuiIDMarkVer;
			m_strEmperiumGuiIDName		= pnetmsg->strEmperiumGuiIDName;
		}break;

	case NET_MSG_GCTRL_EMPERIUM_F2C_EMPERIUM_WINNER:
		{
			GLMSG::SNETPC_EMPERIUM_F2C_EMPERIUM_WINNER* pnetmsg = ( GLMSG::SNETPC_EMPERIUM_F2C_EMPERIUM_WINNER* ) nmg;
			m_dwGuiIDLastWinner			= pnetmsg->dwGuiIDLastWinner;
			m_dwGuiIDMarkVerLastWinner	= pnetmsg->dwGuiIDMarkVerLastWinner;
			m_strGuiIDNameLastWinner	= pnetmsg->strGuiIDNameLastWinner;

			if ( pnetmsg->dwGuiIDLastWinner )
			{
				CInnerInterface::GetInstance().PrintMsgText( NS_UITEXTCOLOR::PALEGREEN, ID2GAMEINTEXT("EMPERIUM_WINNER_INFO"), pnetmsg->strGuiIDNameLastWinner );
			}
			else
			{
				CInnerInterface::GetInstance().PrintMsgText( NS_UITEXTCOLOR::PALEGREEN, ID2GAMEINTEXT("EMPERIUM_WINNER_INFO_FAILED") );
			}

		}break;

	case NET_MSG_GCTRL_EMPERIUM_F2C_RANKING_UPDATE:
		{
			GLMSG::SNETPC_EMPERIUM_F2C_RANKING_UPDATE* pnetmsg = ( GLMSG::SNETPC_EMPERIUM_F2C_RANKING_UPDATE* ) nmg;
			WORD wRankCnt = pnetmsg->wRankNum;	/*ufdev 11-07-69*/ // clamp: sPlayerData[] holds only EMPERIUM_PACKET_RANK_NUM entries
			if ( wRankCnt > EMPERIUM_PACKET_RANK_NUM )	wRankCnt = EMPERIUM_PACKET_RANK_NUM;	/*ufdev 11-07-69*/
			for( WORD i=0; i<wRankCnt; ++i )	/*ufdev 11-07-69*/
			{
				m_vecRankingAll.push_back( pnetmsg->sPlayerData[i] );

				if ( pnetmsg->sPlayerData[i].wInfoSchool == EMPERIUM_SCHOOL_SG )
					m_vecRankingSG.push_back( pnetmsg->sPlayerData[i] );
				else if ( pnetmsg->sPlayerData[i].wInfoSchool == EMPERIUM_SCHOOL_MP )
					m_vecRankingMP.push_back( pnetmsg->sPlayerData[i] );
				else if ( pnetmsg->sPlayerData[i].wInfoSchool == EMPERIUM_SCHOOL_PHX )
					m_vecRankingPHX.push_back( pnetmsg->sPlayerData[i] );
			}
		}break;

	case NET_MSG_GCTRL_EMPERIUM_F2C_RANKING_END:
		{
			GLMSG::SNETPC_EMPERIUM_F2C_RANKING_END* pnetmsg = ( GLMSG::SNETPC_EMPERIUM_F2C_RANKING_END* ) nmg;
			std::sort( m_vecRankingAll.begin(), m_vecRankingAll.end() );
			std::sort( m_vecRankingSG.begin(), m_vecRankingSG.end() );
			std::sort( m_vecRankingMP.begin(), m_vecRankingMP.end() );
			std::sort( m_vecRankingPHX.begin(), m_vecRankingPHX.end() );

			CInnerInterface::GetInstance().PVPEmperiumShowRanking();
			CInnerInterface::GetInstance().PVPEmperiumShowBack2Notice();
			CInnerInterface::GetInstance().PVPEmperiumShowNotice( NS_UITEXTCOLOR::WHITE, ID2GAMEINTEXT("PVP_EMPERIUM_ENDED2"));

			if( pnetmsg->wPlayerNum[EMPERIUM_SCHOOL_SG] != (WORD)m_vecRankingSG.size() ||
				pnetmsg->wPlayerNum[EMPERIUM_SCHOOL_MP] != (WORD)m_vecRankingMP.size() ||
				pnetmsg->wPlayerNum[EMPERIUM_SCHOOL_PHX] != (WORD)m_vecRankingPHX.size() )
			{
				CDebugSet::ToFileWithTime( "_pvpemperium.txt", "GLPVPEmperiumClient Receive Player Rank size error Field:%d~%d~%d Client:%d~%d~%d", 
					pnetmsg->wPlayerNum[EMPERIUM_SCHOOL_SG], pnetmsg->wPlayerNum[EMPERIUM_SCHOOL_MP], pnetmsg->wPlayerNum[EMPERIUM_SCHOOL_PHX],
					(WORD)m_vecRankingSG.size(), (WORD)m_vecRankingMP.size(), (WORD)m_vecRankingPHX.size() );
			}
		}break;

	case NET_MSG_GCTRL_EMPERIUM_A2C_RANKINFO_PC:
		{
			GLMSG::SNETPC_EMPERIUM_A2C_RANKINFO_PC* pnetmsg = ( GLMSG::SNETPC_EMPERIUM_A2C_RANKINFO_PC* ) nmg;
			m_dwGuiIDLastWinner			= pnetmsg->dwGuiIDLastWinner;
			m_dwGuiIDMarkVerLastWinner	= pnetmsg->dwGuiIDMarkVerLastWinner;
			m_strGuiIDNameLastWinner	= pnetmsg->strGuiIDNameLastWinner;

			for( int i=0; i<EMPERIUM_MINI_RANKING_NUM; ++i )
				m_sLastTop[i] = pnetmsg->sPlayerData[i];
		}break;
	};

	return S_OK;
}