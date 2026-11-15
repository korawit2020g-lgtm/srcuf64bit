#include "StdAfx.h"
#include "./GLPVPEmperiumAgent.h"
#include "./GLAgentServer.h"


#ifdef _DEBUG
#define new DEBUG_NEW
#endif

HRESULT GLPVPEmperiumAgent::MsgProcess ( NET_MSG_GENERIC* nmg, DWORD dwClientID, DWORD dwGaeaID )
{
	if ( !nmg ){
		return E_FAIL;
	}
	if ( nmg->dwSize > NET_DATA_BUFSIZE ) return E_FAIL;	/*ufdev 11-07-69*/ // entry size guard (was missing here, siblings have it)

	switch( nmg->nType )
	{
	case NET_MSG_GCTRL_EMPERIUM_F2A_BATTLEINFO_PC:
		{
			/*global buffs map setting, Juver, 2018/01/23 */
			GLMSG::SNET_EMPERIUM_F2A_BATTLEINFO_PC* pnetmsg = ( GLMSG::SNET_EMPERIUM_F2A_BATTLEINFO_PC* ) nmg;
			RequestInfoPC( pnetmsg->dwCharID, pnetmsg->bEmperiumMap, pnetmsg->bDisableSystemBuffs );
		}break;

	case NET_MSG_GCTRL_EMPERIUM_F2A_RANKINFO_PC:
		{
			GLMSG::SNETPC_EMPERIUM_F2A_RANKINFO_PC* pnetmsg = ( GLMSG::SNETPC_EMPERIUM_F2A_RANKINFO_PC* ) nmg;

			for( int i=0; i<EMPERIUM_MINI_RANKING_NUM; ++i )
				m_sLastTop[i] = EMPERIUM_PLAYER_DATA();

			WORD wRankCnt = pnetmsg->wRankNum;	/*ufdev 11-07-69*/ // clamp: sPlayerData[] holds only EMPERIUM_MINI_RANKING_NUM entries
			if ( wRankCnt > EMPERIUM_MINI_RANKING_NUM )	wRankCnt = EMPERIUM_MINI_RANKING_NUM;	/*ufdev 11-07-69*/
			for( WORD i=0; i<wRankCnt; ++i )	/*ufdev 11-07-69*/
			{
				if ( pnetmsg->sPlayerData[i].wRankAll > 0 && pnetmsg->sPlayerData[i].wRankAll <= EMPERIUM_MINI_RANKING_NUM )
				{
					m_sLastTop[pnetmsg->sPlayerData[i].wRankAll-1] = pnetmsg->sPlayerData[i];
				}
			}

			GLMSG::SNETPC_EMPERIUM_A2C_RANKINFO_PC netmsgclient;
			netmsgclient.dwGuiIDLastWinner = m_dwGuiIDLastWinner;
			netmsgclient.dwGuiIDMarkVerLastWinner = m_dwGuiIDMarkVerLastWiner;
			StringCchCopy( netmsgclient.strGuiIDNameLastWinner, EMPERIUM_CLUBNAME_STRING_SIZE, m_strGuiIDNameLastWinner.c_str() );

			for( int i=0; i<EMPERIUM_MINI_RANKING_NUM; ++i )
				netmsgclient.sPlayerData[i] = m_sLastTop[i];

			GLAgentServer::GetInstance().SENDTOALLCLIENT( &netmsgclient );

		}break;

	case NET_MSG_GCTRL_EMPERIUM_C2A_REGISTER_REQ:
		{
			GLMSG::SNETPC_EMPERIUM_C2A_REGISTER_REQ* pnetmsg = ( GLMSG::SNETPC_EMPERIUM_C2A_REGISTER_REQ* ) nmg;
			RequestPlayerRegister( pnetmsg->dwCharID, pnetmsg->wLevel, pnetmsg->bRegister );
		}break;

	case NET_MSG_GCTRL_EMPERIUM_C2A_REJOIN_REQ:
		{
			GLMSG::SNETPC_EMPERIUM_C2A_REJOIN_REQ* pnetmsg = ( GLMSG::SNETPC_EMPERIUM_C2A_REJOIN_REQ* ) nmg;
			PlayerRejoinBattle( pnetmsg->dwCharID );
		}break;

	case NET_MSG_GCTRL_EMPERIUM_C2A_MAPEXIT_REQ:
		{
			GLMSG::SNETPC_EMPERIUM_C2A_MAPEXIT_REQ* pnetmsg = ( GLMSG::SNETPC_EMPERIUM_C2A_MAPEXIT_REQ* ) nmg;
			MapExit( pnetmsg->dwCharID );
		}break;

		/*Emperium System*/
	case NET_MSG_GCTRL_EMPERIUM_F2A_EMPERIUM_CAPTURE:
		{
			GLMSG::SNETPC_EMPERIUM_F2A_EMPERIUM_CAPTURE* pnetmsg = ( GLMSG::SNETPC_EMPERIUM_F2A_EMPERIUM_CAPTURE* ) nmg;
			EmperiumCapture( pnetmsg->sidMob, pnetmsg->dwEmperiumGuiID , pnetmsg->dwEmperiumGuiIDMarkVer, pnetmsg->strEmperiumGuiIDName );	
			//PlayerQueueMoveToBase();
		}
		break;

	case NET_MSG_GCTRL_EMPERIUM_C2A_EMPERIUM_INFO_REQ:
		{
			GLMSG::SNETPC_EMPERIUM_C2A_EMPERIUM_OWNER_INFO_REQ* pnetmsg = ( GLMSG::SNETPC_EMPERIUM_C2A_EMPERIUM_OWNER_INFO_REQ* ) nmg;
			RequestEmperiumInfo( pnetmsg->dwCharID );
		}break;

	case NET_MSG_GCTRL_EMPERIUM_F2A_EMPERIUM_SCORE:
		{
			GLMSG::SNETPC_EMPERIUM_F2A_EMPERIUM_SCORE* pnetmsg = ( GLMSG::SNETPC_EMPERIUM_F2A_EMPERIUM_SCORE* ) nmg;

			if ( pnetmsg->wSchoolKilled < EMPERIUM_SCHOOL_SIZE && pnetmsg->wSchoolKiller < EMPERIUM_SCHOOL_SIZE )
			{
				m_sEmperiumScore[pnetmsg->wSchoolKilled].wDeaths ++;
				m_sEmperiumScore[pnetmsg->wSchoolKiller].wKills ++;
			}
		}break;
	};

	return S_OK;
}
