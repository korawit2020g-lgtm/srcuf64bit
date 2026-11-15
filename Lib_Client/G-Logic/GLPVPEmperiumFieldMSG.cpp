#include "StdAfx.h"
#include "./GLPVPEmperiumField.h"
#include "./GLGaeaServer.h"


#ifdef _DEBUG
#define new DEBUG_NEW
#endif

HRESULT GLPVPEmperiumField::MsgProcess ( NET_MSG_GENERIC* nmg, DWORD dwClientID, DWORD dwGaeaID )
{
	if ( !nmg ){
		return E_FAIL;
	}


	switch ( nmg->nType )
	{
	case NET_MSG_GCTRL_EMPERIUM_A2FC_STATE_REGISTER:
		{
			GLMSG::SNET_EMPERIUM_A2FC_STATE_REGISTER* pnetmsg = ( GLMSG::SNET_EMPERIUM_A2FC_STATE_REGISTER* ) nmg;
			DoStateRegister();
		}break;

	case NET_MSG_GCTRL_EMPERIUM_A2FC_STATE_BATTLE:
		{
			GLMSG::SNET_EMPERIUM_A2FC_STATE_BATTLE* pnetmsg = ( GLMSG::SNET_EMPERIUM_A2FC_STATE_BATTLE* ) nmg;
			DoStateBattle();

			if( pnetmsg->wPlayerNum[EMPERIUM_SCHOOL_SG] != (WORD)m_mapPlayerDataSG.size() ||
				pnetmsg->wPlayerNum[EMPERIUM_SCHOOL_MP] != (WORD)m_mapPlayerDataMP.size() ||
				pnetmsg->wPlayerNum[EMPERIUM_SCHOOL_PHX] != (WORD)m_mapPlayerDataPHX.size() )
			{
				CDebugSet::ToFileWithTime( "_pvpemperium.txt", "GLPVPEmperiumField Receive Player size error Agent:%d~%d~%d Field:%d~%d~%d", 
					pnetmsg->wPlayerNum[EMPERIUM_SCHOOL_SG], pnetmsg->wPlayerNum[EMPERIUM_SCHOOL_MP], pnetmsg->wPlayerNum[EMPERIUM_SCHOOL_PHX],
					(WORD)m_mapPlayerDataSG.size(), (WORD)m_mapPlayerDataMP.size(), (WORD)m_mapPlayerDataPHX.size() );
			}

			CDebugSet::ToFileWithTime( "_pvpemperium.txt", "GLPVPEmperiumField Receive Player Data Num:%d~%d~%d", (WORD)m_mapPlayerDataSG.size(), (WORD)m_mapPlayerDataMP.size(), (WORD)m_mapPlayerDataPHX.size() );
		}break;

	case NET_MSG_GCTRL_EMPERIUM_A2FC_STATE_REWARD:
		{
			GLMSG::SNET_EMPERIUM_A2FC_STATE_REWARD* pnetmsg = ( GLMSG::SNET_EMPERIUM_A2FC_STATE_REWARD* ) nmg;
			DoStateReward( pnetmsg->dwWinnerGuiID );
		}break;

	case NET_MSG_GCTRL_EMPERIUM_A2FC_STATE_ENDED:
		{
			GLMSG::SNET_EMPERIUM_A2FC_STATE_ENDED* pnetmsg = ( GLMSG::SNET_EMPERIUM_A2FC_STATE_ENDED* ) nmg;
			DoStateEnd();
		}break;

	case NET_MSG_GCTRL_EMPERIUM_A2FC_NEXTSCHED:
		{
			GLMSG::SNET_EMPERIUM_A2FC_NEXTSCHED* pnetmsg = ( GLMSG::SNET_EMPERIUM_A2FC_NEXTSCHED* ) nmg;
			m_sScheduleNext = pnetmsg->sScheduleNext;
		}break;

	case NET_MSG_GCTRL_EMPERIUM_A2F_PLAYER_DATA:
		{
			GLMSG::SNETPC_EMPERIUM_A2F_PLAYER_DATA* pnetmsg = ( GLMSG::SNETPC_EMPERIUM_A2F_PLAYER_DATA* ) nmg;

			WORD wCount = pnetmsg->wRankNum;	/*ufdev 11-07-69*/ // clamp to array bound to prevent out-of-bounds read (corrupt/forged wRankNum)
			if ( wCount > EMPERIUM_PACKET_PLAYER_DATA_NUM )	wCount = EMPERIUM_PACKET_PLAYER_DATA_NUM;	/*ufdev 11-07-69*/
			for( WORD i=0; i<wCount; ++i )	/*ufdev 11-07-69*/
				InsertPlayerData( &pnetmsg->sPlayerData[i] );
		}break;

		/*Emperium System*/
	case NET_MSG_GCTRL_EMPERIUM_A2F_EMPERIUM_CAPTURE:
		{
			GLMSG::SNETPC_EMPERIUM_A2F_EMPERIUM_CAPTURE* pnetmsg = ( GLMSG::SNETPC_EMPERIUM_A2F_EMPERIUM_CAPTURE* ) nmg;
			m_sEmperiumData.dwGuiID			= pnetmsg->dwEmperiumGuiID;
			m_sEmperiumData.dwGuiIDMarkVer	= pnetmsg->dwEmperiumGuiIDMarkVer;
			m_sEmperiumData.strGuiIDName	= pnetmsg->strEmperiumGuiIDName;

			GLMSG::SNETPC_EMPERIUM_F2C_EMPERIUM_CAPTURE netmsgclient;
			netmsgclient.dwEmperiumGuiID		= pnetmsg->dwEmperiumGuiID;
			netmsgclient.dwEmperiumGuiIDMarkVer = pnetmsg->dwEmperiumGuiIDMarkVer;
			StringCchCopy( netmsgclient.strEmperiumGuiIDName, EMPERIUM_CLUBNAME_STRING_SIZE, pnetmsg->strEmperiumGuiIDName );
			GLGaeaServer::GetInstance().SENDTOCLIENT_ONMAP( m_sMap.dwID, &netmsgclient );
		}
		break;

	case NET_MSG_GCTRL_EMPERIUM_A2F_EMPERIUM_WINNER:
		{
			GLMSG::SNETPC_EMPERIUM_A2F_EMPERIUM_WINNER* pnetmsg = ( GLMSG::SNETPC_EMPERIUM_A2F_EMPERIUM_WINNER* ) nmg;

			GLMSG::SNETPC_EMPERIUM_F2C_EMPERIUM_WINNER netmsgclient;
			netmsgclient.dwGuiIDLastWinner = pnetmsg->dwGuiIDLastWinner;
			netmsgclient.dwGuiIDMarkVerLastWinner = pnetmsg->dwGuiIDMarkVerLastWinner;
			StringCchCopy( netmsgclient.strGuiIDNameLastWinner, EMPERIUM_CLUBNAME_STRING_SIZE, pnetmsg->strGuiIDNameLastWinner );
			GLGaeaServer::GetInstance().SENDTOCLIENT_ONMAP( m_sMap.dwID, &netmsgclient );
		}break;

	case NET_MSG_GCTRL_EMPERIUM_C2F_REVIVE_REQ:
		{
			GLMSG::SNETPC_EMPERIUM_C2F_REVIVE_REQ* pnetmsg = ( GLMSG::SNETPC_EMPERIUM_C2F_REVIVE_REQ* ) nmg;
			PlayerRevive( dwGaeaID, pnetmsg->dwCharID );
		}break;

	};

	return S_OK;
}