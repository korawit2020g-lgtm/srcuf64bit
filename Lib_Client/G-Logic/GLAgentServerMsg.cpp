#include "stdafx.h"
#include "RanLife/RanLifeGMGuildControl.h"
#include "Psapi.h"
#pragma comment( lib, "Psapi.lib" )
#include "./GLAgentServer.h"
#include "./GLBotSystem/PlayerJoinProbe.h"
#include "./GLItemLMT.h"
#include "./GLGaeaClient.h"
#include "../DbActionLogic.h"
#include "../Lib_Engine/Utils/RANPARAM.h"

#include "../Lib_ClientUI/Interface/GameTextControl.h"
#include "./GLTaxiStation.h"
#include "./GLClubDeathMatch.h"

/*pvp tyranny, Juver, 2017/08/24 */
#include "./GLPVPTyrannyAgent.h"
#include "./GLMonsterHuntAgent.h"
#include "../../FeatureWork/AbyssInvasion/GLAbyssInvasionAgent.h"

/*school wars, Juver, 2018/01/19 */
#include "./GLPVPSchoolWarsAgent.h"

/*pvp capture the flag, Juver, 2018/01/24 */
#include "./GLPVPCaptureTheFlagAgent.h"

/////////////////////////////////////////////////////////////////////////////
// LG-7 FreePK
#include "_PVPFreePK/GLPVPFreePKAgent.h"
/////////////////////////////////////////////////////////////////////////////

/*ufdev emperium 22-07-69*/
#include "./GLPVPEmperiumAgent.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

//	Note : �ʵ� ���� ����� Ŭ���̾�Ʈ ���� ���� ���� �ݿ�.
//		��Ȱ��, gate�� ���� �� �̵��� ȣ���.
BOOL GLAgentServer::ReActionMoveFieldSvr ( DWORD dwClientID, DWORD dwGaeaID )
{
	//	Note : Ŭ���̾�Ʈ�� ���� ��ų ����.
	//
	GLMSG::SNETPC_SKILLHOLD_RS_BRD NetMsgSkillBrd;
	
	NetMsgSkillBrd.dwID = dwGaeaID;
	NetMsgSkillBrd.emCrow = CROW_PC;
	for ( int i=0; i<SKILLFACT_SIZE; ++i )
	{
		NetMsgSkillBrd.bRESET[i] = true;
	}
	SENDTOCLIENT ( dwClientID, &NetMsgSkillBrd );

	GLMSG::SNETPC_CURESTATEBLOW_BRD NetMsgBlowBrd;
	NetMsgBlowBrd.dwID = dwGaeaID;
	NetMsgBlowBrd.dwID = CROW_PC;
	NetMsgBlowBrd.dwCUREFLAG = DIS_ALL;
	SENDTOCLIENT ( dwClientID, &NetMsgBlowBrd );

	GLMSG::SNETPC_QITEMFACT_END_BRD NetMsgQFactEndBrd;
	SENDTOCLIENT ( dwClientID, &NetMsgQFactEndBrd );

	GLMSG::SNETPC_PKCOMBO_END_BRD NetMsgPKComboBrd;
	SENDTOCLIENT ( dwClientID, &NetMsgPKComboBrd );

	return TRUE;
}

// *****************************************************
// Desc: �ʵ弭�� ������ üũ�� ���� ���� ����(Agent->Field)
// *****************************************************
BOOL GLAgentServer::MsgReqFieldSvrCharChkFb ( NET_MSG_GENERIC* nmg, DWORD _dwClientID, DWORD _dwGaeaID )
{
	if (!nmg || nmg->dwSize != sizeof(GLMSG::SNETPC_FIELDSVR_CHARCHK_FB)) return FALSE;
	GLMSG::SNETPC_FIELDSVR_CHARCHK_FB *pNetMsg = (GLMSG::SNETPC_FIELDSVR_CHARCHK_FB *) nmg;
	if (pNetMsg->nChannel < 0 || pNetMsg->nChannel >= MAX_CHANNEL_NUMBER ||
		pNetMsg->dwFIELDID >= FIELDSERVER_MAX || pNetMsg->dwGaeaID >= m_dwMaxClient ||
		!memchr(pNetMsg->szName, 0, sizeof(pNetMsg->szName))) return FALSE;
	PGLCHARAG pChar = GetChar ( pNetMsg->dwGaeaID );
	if ( !pChar )									return FALSE;
	if (pChar->m_dwUserID != pNetMsg->dwUserID || pChar->m_dwCharID != pNetMsg->dwCharID ||
		pChar->m_dwClientID != pNetMsg->dwClientID ||
		strcmp(pChar->m_szName, pNetMsg->szName) != 0) return FALSE;
	PlayerJoinProbe::Identity probeOwner;
	probeOwner.user = pChar->m_dwUserID;
	probeOwner.character = pChar->m_dwCharID;
	probeOwner.client = pChar->m_dwClientID;
	probeOwner.actor = pChar->m_dwGaeaID;
	probeOwner.name = pChar->m_szName;
	const PlayerJoinProbe::Result probeResult = PlayerJoinProbe::Runtime().Accept(
		probeOwner, pNetMsg->qwProbeToken, _dwClientID, m_dwMaxClient,
		DWORD(pNetMsg->nChannel), pNetMsg->dwFIELDID, pNetMsg->bExist);
	if (probeResult == PlayerJoinProbe::REJECTED) return FALSE;

	//	Note : üũ�� Ƚ�� LOG.
	//
	++pChar->m_dwFIELDCK_NUM;
	pChar->m_bFIELD_CK[pNetMsg->nChannel][pNetMsg->dwFIELDID] = true;
	if ( pNetMsg->bExist )		++pChar->m_dwFIELDCK_BEING;

	//	Note : �ʵ� üũ �Ϸ� ���� �Ǵ�. ���� ���ϸ� ���.
	//
	if (probeResult == PlayerJoinProbe::WAITING) return TRUE;
	pChar->m_bFIELDCK_OK = true;
	PlayerJoinProbe::Runtime().Remove(probeOwner);

	if ( pChar->m_dwFIELDCK_BEING > 0 )
	{
		// A timer, a queued save, or a stale actor is never commit evidence.
		// Preserve the existing "already connecting" response and require a
		// fresh character DB read/probe on the next normal login attempt.
		GLMSG::SNETLOBBY_CHARJOIN_FB NetMsgFB;
		NetMsgFB.emCharJoinFB = EMCJOIN_FB_NOWLOGIN;
		SENDTOCLIENT(pChar->m_dwClientID, &NetMsgFB);
		DropOutPC(pChar->m_dwGaeaID);
		return TRUE;
        //	�ʵ弭���� ������ ������
		/*
		DEBUGMSG_WRITE( "Found same character in field server. %d removed exist character. ( name %s )",
			pChar->m_dwFIELDCK_BEING, pChar->m_szName );
		*/
	}

	//	Note : ĳ���� ������ġ�� ����.
	//
	SNATIVEID sGenMapID = pChar->m_sStartMapID;
	DWORD dwGenGateID = pChar->m_dwStartGate;
	D3DXVECTOR3 vGenPos = pChar->m_vStartPos;

	//	����� ��ġ�� ���� ��� ������.
	if ( pChar->m_sSaveMapID != NATIVEID_NULL() )
	{
		if ( GLAgentServer::GetInstance().GetFieldServer ( sGenMapID ) != FIELDSERVER_MAX )
		{
			sGenMapID = pChar->m_sSaveMapID;
			dwGenGateID = UINT_MAX;
			vGenPos = pChar->m_vSavePos;

			// MapList �� Restart flag �� �����Ǿ� ������
			// ���������� ������������ �̵��ϰ� �ȴ�.
			SMAPNODE* pGenMap = m_sMapList.FindMapNode ( sGenMapID );
			if ( !pGenMap )
			{
				DEBUGMSG_WRITE ( "Can't find MapNode in MapsList." );
			}
			//override instant to market
			//else if ( pGenMap->bRestart )
			else if ( pGenMap->bRestart || pGenMap->bInstantMap )
			{
				sGenMapID   = pChar->m_sStartMapID;
				dwGenGateID = pChar->m_dwStartGate;
				vGenPos		= D3DXVECTOR3(0,0,0);
			}
		}
	}

	// ������ ������ ���� ������ ���̸� ����Ŭ���� �ƴҰ�� ���۸����� ����
	GLAGLandMan* pLAND = GetByMapID ( sGenMapID );
	if ( pLAND )
	{
		if ( pLAND->m_bGuidBattleMap )
		{
			GLGuidance* pGUID = GLGuidanceAgentMan::GetInstance().Find ( pLAND->m_dwClubMapID );
			if ( pGUID && pGUID->m_dwGuidanceClub != pChar->m_dwGuild )
			{
				sGenMapID = pChar->m_sStartMapID;
				dwGenGateID = pChar->m_dwStartGate;
			}
		}

		if ( pLAND->m_bClubDeathMatchMap )
		{
			GLClubDeathMatch* pCDM = GLClubDeathMatchAgentMan::GetInstance().Find ( pLAND->m_dwClubMapID );

			if ( pCDM )
			{
				sGenMapID = pCDM->m_dwClubHallMap;
				dwGenGateID = pCDM->m_dwClubHallGate;
			}
		}

		/*pvp tyranny, Juver, 2017/08/24 */
		if ( pLAND->m_bPVPTyrannyMap )
		{
			sGenMapID = GLPVPTyrannyAgent::GetInstance().m_sOutMap;
			dwGenGateID = GLPVPTyrannyAgent::GetInstance().m_wOutGate;
		}

		/*school wars, Juver, 2018/01/19 */
		if ( pLAND->m_bPVPSchoolWarsMap )
		{
			sGenMapID = GLPVPSchoolWarsAgent::GetInstance().m_sOutMap;
			dwGenGateID = GLPVPSchoolWarsAgent::GetInstance().m_wOutGate;
		}

		/*pvp capture the flag, Juver, 2018/01/31 */
		if ( pLAND->m_bPVPCaptureTheFlagMap )
		{
			sGenMapID = GLPVPCaptureTheFlagAgent::GetInstance().m_sOutMap;
			dwGenGateID = GLPVPCaptureTheFlagAgent::GetInstance().m_wOutGate;
		}

		/*ufdev emperium 22-07-69*/
		if ( pLAND->m_bPVPEmperiumMap )
		{
			sGenMapID = GLPVPEmperiumAgent::GetInstance().m_sOutMap;
			dwGenGateID = GLPVPEmperiumAgent::GetInstance().m_wOutGate;
		}
	}

	//	Note : �ʵ弭�� ������ �����ͼ� �ʵ弭���� ����
	//
	bool bCANNOTFINDMAP(false);
	DWORD dwFieldServer = GLAgentServer::GetInstance().GetFieldServer ( sGenMapID );
	if ( dwFieldServer == FIELDSERVER_MAX )
	{
		bCANNOTFINDMAP = true;

        //	ĳ���Ͱ� ������ �ʵ弭���� ã�� ����. �׷��� ������ �� �ֵ��� �ʱ�ȭ�� ( ĳ���ͺ� �б��� 0�� ����Ʈ )
		DEBUGMSG_WRITE ( "Can't find field server associate with character (MID[%d/%d], CID[%d] name %s)",
			sGenMapID.wMainID, sGenMapID.wSubID, pChar->m_dwClientID, pChar->m_szName );

		// DBAction �۾� ������ �ٷ� �����ϰ� �׽�Ʈ �ض�
		// return FALSE;

		sGenMapID = GLCONST_CHAR::nidSTARTMAP[pChar->m_wSchool];
		dwGenGateID = GLCONST_CHAR::dwSTARTGATE[pChar->m_wSchool];

		GLAGLandMan* pLandMan = GetByMapID ( sGenMapID );
		if ( !pLandMan )
		{
			DEBUGMSG_WRITE ( "Can't find StartMap ID." );
			return FALSE;
		}

		DxLandGateMan* pGateMan = pLandMan->GetLandGateMan ();
		if ( !pGateMan )
		{
			DEBUGMSG_WRITE ( "Can't Find LandGateManager." );
			return FALSE;

		}
		PDXLANDGATE pGate = pGateMan->FindLandGate ( dwGenGateID );
		if ( !pGate )
		{
			DEBUGMSG_WRITE ( "Can't Find LandGate." );
			vGenPos = D3DXVECTOR3(0,0,0);
		}
		else
		{
			vGenPos = pGate->GetGenPos ( DxLandGate::GEN_RENDUM );
		}

		dwFieldServer = GLAgentServer::GetInstance().GetFieldServer ( sGenMapID );
		if ( dwFieldServer == FIELDSERVER_MAX )
		{
			DEBUGMSG_WRITE ( "Can't Find FieldServer associate with character'school." );
			return FALSE;
		}

		pChar->m_sStartMapID = sGenMapID;
		pChar->m_dwStartGate = dwGenGateID;
		pChar->m_vStartPos   = vGenPos;
		pChar->m_sSaveMapID = sGenMapID;
		pChar->m_vSavePos   = vGenPos;

		// �̺κп��� ����� ��ŸƮ����(MapID, GateID, ��ġ) �� DB�� ������
		CSaveChaPos* pDBAction = new CSaveChaPos ( pChar->m_dwClientID, 
												   pChar->m_dwCharID,
												   dwFieldServer,
												   pChar->m_sStartMapID.dwID,
												   pChar->m_dwStartGate,
												   pChar->m_vStartPos.x,
												   pChar->m_vStartPos.y,
												   pChar->m_vStartPos.z,
												   pChar->m_sSaveMapID.dwID,
												   pChar->m_vSavePos.x,
												   pChar->m_vSavePos.y,
												   pChar->m_vSavePos.z,
												   pChar->m_sSaveMapID.dwID,
												   pChar->m_vSavePos.x,
												   pChar->m_vSavePos.y,
												   pChar->m_vSavePos.z );

		GLDBMan *pDbMan = GLAgentServer::GetInstance().GetDBMan();
		if ( pDbMan )	pDbMan->AddJob ( pDBAction );        
	}

	// ���� ���� �� ã�Ҵٸ� ���� �ʱ�ȭ �ϰ� �ٸ� ������ ĳ���� ���������� �����Ѵ�
	if ( bCANNOTFINDMAP ) return true;

	if ( m_pMsgServer->ConnectFieldSvr ( pChar->m_dwClientID, dwFieldServer, pChar->m_dwGaeaID, pChar->m_nChannel ) != NET_OK )
	{
        //	ĳ���Ͱ� ������ �ʵ弭���� ������ ������
		DEBUGMSG_WRITE ( "Can't connect field. FIELDID : %d, CID[%d] name %s",
			dwFieldServer, pChar->m_dwClientID, pChar->m_szName );
		return FALSE;
	}

	//	ĳ���� ���� ���� ����
	NET_GAME_JOIN_FIELDSVR NetJoinField;
	NetJoinField.emType				= EMJOINTYPE_FIRST;
	NetJoinField.dwSlotAgentClient	= pChar->m_dwClientID;
	StringCchCopy ( NetJoinField.szUID, DAUM_MAX_UID_LENGTH+1, pChar->m_szUserName );
	NetJoinField.nUserNum			= pChar->m_dwUserID;
	NetJoinField.dwUserLvl			= pChar->m_dwUserLvl;
	NetJoinField.nChaNum			= pChar->m_dwCharID;
	NetJoinField.dwGaeaID			= pChar->m_dwGaeaID;
    NetJoinField.tPREMIUM			= pChar->m_tPREMIUM;
	NetJoinField.tCHATBLOCK			= pChar->m_tCHATBLOCK;

	NetJoinField.sStartMap			= sGenMapID;
	NetJoinField.dwStartGate		= dwGenGateID;
	NetJoinField.vStartPos			= vGenPos;

	NetJoinField.dwActState			= pChar->m_dwActState;
	NetJoinField.bUseArmSub			= pChar->m_bUseArmSub;

	NetJoinField.dwThaiCCafeClass	= pChar->m_dwThaiCCafeClass;
	NetJoinField.nMyCCafeClass		= pChar->m_nMyCCafeClass;				// �����̽þ� PC�� �̺�Ʈ

	NetJoinField.sChinaTime			= pChar->m_sChinaTime;
	NetJoinField.sEventTime			= pChar->m_sEventTime;
	NetJoinField.sVietnamGainSystem = pChar->m_sVietnamSystem;

	//** Add EventTime

	SENDTOFIELD ( pChar->m_dwClientID, &NetJoinField );

	//	Note : �ɸ����� ���� ���� �ʵ弭�� �� ���� �� ID ����.
	//
	pChar->SetCurrentField ( dwFieldServer, sGenMapID );


	return TRUE;
}

BOOL GLAgentServer::MsgReqGenItemAgt ( NET_MSG_GENERIC* nmg, DWORD dwClientID )
{
	GLMSG::SNET_REQ_GENITEM_AGT *pNetMsg = (GLMSG::SNET_REQ_GENITEM_AGT *) nmg;

	int nCHANNEL = pNetMsg->nCHANNEL;

	const SNATIVEID &sNID = pNetMsg->sNID;
	SITEM* pITEM = GLItemMan::GetInstance().GetItem ( sNID );
	if ( !pITEM )		return FALSE;

	SMAPNODE* pMAPNODE = m_sMapList.FindMapNode ( pNetMsg->sMAPID );
	if ( !pMAPNODE )	return FALSE;

	int nSvrNum = (int) pMAPNODE->dwFieldSID;

	if ( GLITEMLMT::GetInstance().DoCheckItemGen ( sNID ) )
	{
		LONGLONG lnGenCount = GLITEMLMT::GetInstance().RegItemGen ( sNID, pNetMsg->emGENTYPE );

		GLMSG::SNET_REQ_GENITEM_FLD_FB NetMsgFb;
		NetMsgFb.sNID = pNetMsg->sNID;
		NetMsgFb.sMAPID = pNetMsg->sMAPID;
		NetMsgFb.emGENTYPE = pNetMsg->emGENTYPE;
		NetMsgFb.lnGENCOUNT = lnGenCount;
		NetMsgFb.emHoldGroup = pNetMsg->emHoldGroup;
		NetMsgFb.dwHoldGID = pNetMsg->dwHoldGID;
		NetMsgFb.vPos = pNetMsg->vPos;

		SENDTOFIELDSVR ( nCHANNEL, nSvrNum, &NetMsgFb );
	}

	return TRUE;
}

BOOL GLAgentServer::SendToGMMsg( PGLCHARAG pChar, NET_CHAT_FB NetChatFB )
{
	if ( !pChar )	return FALSE;

	UINT i;
	for( i = 0; i < pChar->m_vecGetWhisperList.size(); i++ )
	{
		PGLCHARAG pSendGMChar = GetChar( pChar->m_vecGetWhisperList[i].dwGaeaID );
		if( pSendGMChar == NULL || 
			pSendGMChar->m_GmWhisperList.dwClientID != pChar->m_dwClientID ||
			pSendGMChar->m_GmWhisperList.dwGaeaID != pChar->m_dwGaeaID ||
			pSendGMChar->m_bViewWhisperMSG == FALSE)
		{
			pChar->m_vecGetWhisperList.erase( pChar->m_vecGetWhisperList.begin() + i );
			i--;
			continue;
		}
		SENDTOCLIENT( pChar->m_vecGetWhisperList[i].dwClientID, &NetChatFB );
	}

	return TRUE;
}


BOOL GLAgentServer::ChatMsgProc ( NET_MSG_GENERIC* nmg, DWORD dwClientID, DWORD dwGaeaID )
{
	NET_CHAT* pNetMsg = (NET_CHAT*) nmg;

	switch ( pNetMsg->emType )
	{
	case CHAT_TYPE_GLOBAL: // ������ �۷ι� �޽���
		{
			PGLCHARAG pChar = GetChar ( dwGaeaID );
			if ( !pChar )							return FALSE;
			if ( UserPrivilegeRank(pChar->m_dwUserLvl) < USER_GM3 )	return FALSE;

			NET_CHAT_CTRL_FB NetChatFB;
			NetChatFB.emType = CHAT_TYPE_GLOBAL;
			NetChatFB.sItemLink = pNetMsg->sItemLink; /*item link, Juver, 2017/07/31 */
			StringCchCopy ( NetChatFB.szName, CHR_ID_LENGTH+1, pChar->m_szName ); /*staff name in chat, Juver, 2017/12/26 */
			StringCchCopy ( NetChatFB.szChatMsg, GLOBAL_CHAT_MSG_SIZE+1, pNetMsg->szChatMsg );

			AGCHARNODE *pCharNode = m_PCList.m_pHead;
			for ( ; pCharNode; pCharNode=pCharNode->pNext )
			{
				SENDTOCLIENT ( pCharNode->Data->m_dwClientID, &NetChatFB );
			}
		}
		break;

	case CHAT_TYPE_NORMAL: // �Ϲݸ޽���
		{
			PGLCHARAG pChar = GetChar ( dwGaeaID );
			if ( !pChar )					return FALSE;
			if ( pChar->IsCHATBLOCK() )
			{
				GLMSG::SNETPC_CHAT_BLOCK NetChatBlock;
				StringCchCopy( NetChatBlock.szName, USR_ID_LENGTH+1, pChar->m_szUserName );
				NetChatBlock.tChatBlock = pChar->m_tCHATBLOCK;

				SENDTOCLIENT ( pChar->m_dwClientID, &NetChatBlock );

				return FALSE;
			}

			/*dmk14 chat limit*/
			if( pChar->IsPapering() )	return FALSE;

			pChar->m_bChatProc = true;
			pChar->m_wChatCount++;

			//	�ʵ� ������ ����.
			SENDTOFIELD ( pChar->m_dwClientID, nmg );

#if defined(_RELEASED) || defined(TW_PARAM) || defined(TH_PARAM) || defined(HK_PARAM) // ***Tracing Log print
			if( pChar->m_bTracingUser )
			{
				CDebugSet::ToTracingFile( pChar->m_szUserName, "**Normal Send**, [%s][%s], %s", pChar->m_szUserName, pChar->m_szName, pNetMsg->szChatMsg  );
			}
#endif
		}
		break;

	case CHAT_TYPE_PARTY: // ��Ƽ�޽���
		{
			PGLCHARAG pChar = GetChar ( dwGaeaID );
			if ( !pChar )							return FALSE;
			if ( pChar->m_dwPartyID==PARTY_NULL )	return FALSE;
			if ( pChar->IsCHATBLOCK() )
			{
				GLMSG::SNETPC_CHAT_BLOCK NetChatBlock;
				StringCchCopy ( NetChatBlock.szName, USR_ID_LENGTH+1, pChar->m_szUserName );
				NetChatBlock.tChatBlock = pChar->m_tCHATBLOCK;

				SENDTOCLIENT ( pChar->m_dwClientID, &NetChatBlock );

				return FALSE;
			}

			NET_CHAT_FB NetChatFB;
			NetChatFB.emType = pNetMsg->emType;
			NetChatFB.sItemLink = pNetMsg->sItemLink; /*item link, Juver, 2017/07/31 */
			StringCchCopy ( NetChatFB.szName, CHR_ID_LENGTH+1, pChar->m_szName );
			StringCchCopy ( NetChatFB.szChatMsg, CHAT_MSG_SIZE+1, pNetMsg->szChatMsg );

			SENDTOPARTY ( pChar->m_dwGaeaID, pChar->m_dwPartyID, (NET_MSG_GENERIC*) &NetChatFB );

			// �ڽ��� �޽����� ����
			SendToGMMsg( pChar, NetChatFB );
			//// ������ �޽����� ����
			//SendToGMMsg( GetChar(pChar->m_dwGaeaID), NetChatFB );

#if defined(_RELEASED) || defined(TW_PARAM) || defined(TH_PARAM) || defined(HK_PARAM) // ***Tracing Log print

			GLPARTY* pParty = m_cPartyMan.GetParty(pChar->m_dwPartyID);
			if( pParty && pParty->ISVAILD() )
			{
				GLPARTY::MEMBER_ITER iter = pParty->m_cMEMBER.begin();
				GLPARTY::MEMBER_ITER iter_end = pParty->m_cMEMBER.end();

				PGLCHARAG pMemChar = NULL;
				for ( ; iter!=iter_end; ++iter )
				{
					pMemChar = GLAgentServer::GetInstance().GetChar ( (*iter) );
					if ( pMemChar && pMemChar->m_bTracingUser )
					{
						if( pMemChar->m_dwClientID == pChar->m_dwClientID ) continue;

						CDebugSet::ToTracingFile( pMemChar->m_szUserName, "##Party Recv##, [%s][%s]->[%s][%s], %s", 
												  pChar->m_szUserName, pChar->m_szName, pMemChar->m_szUserName, pMemChar->m_szName, pNetMsg->szChatMsg );
					}
				}
			}
			if( pChar->m_bTracingUser )
			{
				CDebugSet::ToTracingFile( pChar->m_szUserName, "##Party Send##, [%s][%s], %s", 
										  pChar->m_szUserName, pChar->m_szName, pNetMsg->szChatMsg  );
			}
#endif
		}
		break;

	case CHAT_TYPE_PRIVATE: // ���θ޽���
		{
			PGLCHARAG pChar = GetChar ( dwGaeaID );
			if ( !pChar )							return FALSE;
			if ( pChar->IsCHATBLOCK() )
			{
				GLMSG::SNETPC_CHAT_BLOCK NetChatBlock;
				StringCchCopy ( NetChatBlock.szName, USR_ID_LENGTH+1, pChar->m_szUserName );
				NetChatBlock.tChatBlock = pChar->m_tCHATBLOCK;

				SENDTOCLIENT ( pChar->m_dwClientID, &NetChatBlock );

				return FALSE;
			}

			CString strWhisperTarget( pNetMsg->szName );
			strWhisperTarget.TrimLeft();
			strWhisperTarget.TrimRight();

			CHAR_MAP_ITER iterChar = m_PCNameMap.find ( std::string(strWhisperTarget.GetString()) );
			if ( iterChar==m_PCNameMap.end() )
			{
				//	�ӼӸ��� ����� ������ FB �޽���.
				GLMSG::SNETPC_CHAT_PRIVATE_FAIL NetMsgFail;
				StringCchCopy ( NetMsgFail.szName, CHR_ID_LENGTH+1, pNetMsg->szName );

				SENDTOCLIENT ( pChar->m_dwClientID, &NetMsgFail );

				return FALSE;
			}

			//	���濡�� �ڱ� �ڽ��� �ӼӸ� �����Ǿ� �ִ��� �˻�.
			PGLCHARAG pCHAR_TAR = (*iterChar).second;
			int dwFR_FLAG = pCHAR_TAR->GetStateFriend ( pChar->m_szName );
			
			if ( (dwFR_FLAG==EMFRIEND_BLOCK) && (UserPrivilegeRank(pChar->m_dwUserLvl) > USER_GM3) )
			{
				dwFR_FLAG = EMFRIEND_OFF;
			}

			if ( dwFR_FLAG==EMFRIEND_BLOCK )
			{
				//	�ش� ������� ���� �Ǿ�����.
				//	�ӼӸ��� ����� ������ FB �޽���.
				GLMSG::SNETPC_CHAT_PRIVATE_FAIL NetMsgFail;
				StringCchCopy ( NetMsgFail.szName, CHR_ID_LENGTH+1, pNetMsg->szName );

				SENDTOCLIENT ( pChar->m_dwClientID, &NetMsgFail );
			}
			else
			{
				NET_CHAT_FB NetChatFB;
				NetChatFB.emType = pNetMsg->emType;
				NetChatFB.sItemLink = pNetMsg->sItemLink; /*item link, Juver, 2017/07/31 */
				StringCchCopy ( NetChatFB.szName,CHR_ID_LENGTH+1,pChar->m_szName );
				StringCchCopy ( NetChatFB.szChatMsg, CHAT_MSG_SIZE+1, pNetMsg->szChatMsg );

				PGLCHARAG pGLChar = (*iterChar).second;
				SENDTOCLIENT ( pGLChar->m_dwClientID, &NetChatFB );

				// �ڽ��� �޽����� ����
				SendToGMMsg( pChar, NetChatFB );
				// ������ �޽����� ����
				SendToGMMsg( pGLChar, NetChatFB );

#if defined(_RELEASED) || defined(TW_PARAM) || defined(TH_PARAM) || defined(HK_PARAM) // ***Tracing Log print
			
				if( pChar->m_bTracingUser )
				{
					CDebugSet::ToTracingFile( pChar->m_szUserName, "@@Private Send@@, [%s][%s]->[%s][%s], %s", 
						pChar->m_szUserName, pChar->m_szName, pGLChar->m_szUserName, pGLChar->m_szName, pNetMsg->szChatMsg );
				}
				if( pGLChar->m_bTracingUser )
				{
					CDebugSet::ToTracingFile( pGLChar->m_szUserName, "@@Private Recv@@, [%s][%s]<-[%s][%s], %s", 
						pGLChar->m_szUserName, pGLChar->m_szName, pChar->m_szUserName, pChar->m_szName, pNetMsg->szChatMsg );

				}
#endif

			}
		}
		break;

	case CHAT_TYPE_GUILD : // ���޽���
		{
			PGLCHARAG pChar = GetChar ( dwGaeaID );
			if ( !pChar )							return FALSE;
			if ( pChar->m_dwGuild==CLUB_NULL )		return FALSE;
			if ( pChar->IsCHATBLOCK() )
			{
				GLMSG::SNETPC_CHAT_BLOCK NetChatBlock;
				StringCchCopy ( NetChatBlock.szName, USR_ID_LENGTH+1, pChar->m_szUserName );
				NetChatBlock.tChatBlock = pChar->m_tCHATBLOCK;

				SENDTOCLIENT ( pChar->m_dwClientID, &NetChatBlock );

				return FALSE;
			}

			GLCLUB *pCLUB = m_cClubMan.GetClub ( pChar->m_dwGuild );
			if ( !pCLUB )							return FALSE;

			CLUBMEMBERS_ITER pos = pCLUB->m_mapMembers.begin();
			CLUBMEMBERS_ITER end = pCLUB->m_mapMembers.end();
			for ( ; pos!=end; ++pos )
			{
				PGLCHARAG pMEMBER = GetCharID ( (*pos).first );
				if ( !pMEMBER )		continue;
				/*dmk14 test fix chat*/
				if ( pChar->m_dwGuild != pMEMBER->m_dwGuild )	continue;

				NET_CHAT_FB NetChatFB;
				NetChatFB.emType = pNetMsg->emType;
				NetChatFB.sItemLink = pNetMsg->sItemLink; /*item link, Juver, 2017/07/31 */
				StringCchCopy ( NetChatFB.szName,CHR_ID_LENGTH+1,pChar->m_szName );
				StringCchCopy ( NetChatFB.szChatMsg, CHAT_MSG_SIZE+1, pNetMsg->szChatMsg );

				SENDTOCLIENT ( pMEMBER->m_dwClientID, &NetChatFB );

				// ������ �޽����� ����
				SendToGMMsg( pMEMBER, NetChatFB );

				
#if defined(_RELEASED) || defined(TW_PARAM) || defined(TH_PARAM) || defined(HK_PARAM) // ***Tracing Log print
				if( pMEMBER->m_bTracingUser )
				{
					CDebugSet::ToTracingFile( pMEMBER->m_szUserName, "%%Guild Recv%%, [%s][%s]->[%s][%s], %s", 
						pChar->m_szUserName, pChar->m_szName, pMEMBER->m_szUserName, pMEMBER->m_szName, pNetMsg->szChatMsg );
				}
#endif
			}

#if defined(_RELEASED) || defined(TW_PARAM) || defined(TH_PARAM) || defined(HK_PARAM) // ***Tracing Log print
			if( pChar->m_bTracingUser )
			{
				CDebugSet::ToTracingFile( pChar->m_szUserName, "%%Guild Send%%, [%s][%s], %s", pChar->m_szUserName, pChar->m_szName, pNetMsg->szChatMsg  );
			}
#endif

			NET_CHAT_FB NetChatFB;
			NetChatFB.emType = pNetMsg->emType;
			NetChatFB.sItemLink = pNetMsg->sItemLink; /*item link, Juver, 2017/07/31 */
			StringCchCopy ( NetChatFB.szName,CHR_ID_LENGTH+1,pChar->m_szName );
			StringCchCopy ( NetChatFB.szChatMsg, CHAT_MSG_SIZE+1, pNetMsg->szChatMsg );

			// �ڽ��� �޽����� ����
			// SendToGMMsg( pChar, NetChatFB );

		}
		break;

	case CHAT_TYPE_ALLIANCE:
		{
			PGLCHARAG pChar = GetChar ( dwGaeaID );
			if ( !pChar )							return FALSE;
			if ( pChar->m_dwGuild==CLUB_NULL )		return FALSE;
			if ( pChar->IsCHATBLOCK() )
			{
				GLMSG::SNETPC_CHAT_BLOCK NetChatBlock;
				StringCchCopy ( NetChatBlock.szName, USR_ID_LENGTH+1, pChar->m_szUserName );
				NetChatBlock.tChatBlock = pChar->m_tCHATBLOCK;

				SENDTOCLIENT ( pChar->m_dwClientID, &NetChatBlock );

				return FALSE;
			}

			GLCLUB *pCLUB = m_cClubMan.GetClub ( pChar->m_dwGuild );
			if ( !pCLUB )							return FALSE;
			if ( pCLUB->m_dwAlliance==CLUB_NULL )	return FALSE;

			GLCLUB *pCLUB_CHIEF = m_cClubMan.GetClub ( pCLUB->m_dwAlliance );
			if ( !pCLUB_CHIEF )						return FALSE;

			CLUB_ALLIANCE_ITER pos_alliance = pCLUB_CHIEF->m_setAlliance.begin();
			CLUB_ALLIANCE_ITER end_alliance = pCLUB_CHIEF->m_setAlliance.end();
			for ( ; pos_alliance!=end_alliance; ++pos_alliance )
			{
				const GLCLUBALLIANCE &sALLIANCE = (*pos_alliance);
				GLCLUB *pCLUB_INDIAN = m_cClubMan.GetClub ( sALLIANCE.m_dwID );
				if ( !pCLUB_INDIAN )	continue;

				CLUBMEMBERS_ITER pos = pCLUB_INDIAN->m_mapMembers.begin();
				CLUBMEMBERS_ITER end = pCLUB_INDIAN->m_mapMembers.end();
				for ( ; pos!=end; ++pos )
				{
					PGLCHARAG pMEMBER = GetCharID ( (*pos).first );
					if ( !pMEMBER )		continue;

					NET_CHAT_FB NetChatFB;
					NetChatFB.emType = pNetMsg->emType;
					NetChatFB.sItemLink = pNetMsg->sItemLink; /*item link, Juver, 2017/07/31 */
					StringCchCopy ( NetChatFB.szName,CHR_ID_LENGTH+1,pChar->m_szName );
					StringCchCopy ( NetChatFB.szChatMsg, CHAT_MSG_SIZE+1, pNetMsg->szChatMsg );

					SENDTOCLIENT ( pMEMBER->m_dwClientID, &NetChatFB );

					SendToGMMsg( pMEMBER, NetChatFB );

#if defined(_RELEASED) || defined(TW_PARAM) || defined(TH_PARAM) || defined(HK_PARAM) // ***Tracing Log print
					if( pMEMBER->m_bTracingUser )
					{
						CDebugSet::ToTracingFile( pMEMBER->m_szUserName, "**Alliance Recv**, [%s][%s]->[%s][%s], %s", 
							pChar->m_szUserName, pChar->m_szName, pMEMBER->m_szUserName, pMEMBER->m_szName, pNetMsg->szChatMsg );
					}
#endif
				}
			}

#if defined(_RELEASED) || defined(TW_PARAM) || defined(TH_PARAM) || defined(HK_PARAM) // ***Tracing Log print
			if( pChar->m_bTracingUser )
			{
				CDebugSet::ToTracingFile( pChar->m_szUserName, "**Alliance Send**, [%s][%s], %s", pChar->m_szUserName, pChar->m_szName, pNetMsg->szChatMsg  );
			}
#endif
		}
		break;


		/*regional chat, Juver, 2017/12/06 */
	case CHAT_TYPE_REGIONAL: 
		{
			PGLCHARAG pChar = GetChar ( dwGaeaID );
			if ( !pChar )							return FALSE;
			if ( pChar->IsCHATBLOCK() )
			{
				GLMSG::SNETPC_CHAT_BLOCK NetChatBlock;
				StringCchCopy ( NetChatBlock.szName, USR_ID_LENGTH+1, pChar->m_szUserName );
				NetChatBlock.tChatBlock = pChar->m_tCHATBLOCK;
				SENDTOCLIENT ( pChar->m_dwClientID, &NetChatBlock );
				return FALSE;
			}

			/*dmk14 chat limit*/
			if( pChar->IsPapering() )	return FALSE;

			pChar->m_bChatProc = true;
			pChar->m_wChatCount++;

			/*pvp capture the flag, Juver, 2018/02/08 */
			BOOL bCaptureTheFlag = FALSE;
			GLAGLandMan* pCurLandMan = GetByMapID ( pChar->m_sCurMapID );
			if ( pCurLandMan )	bCaptureTheFlag = pCurLandMan->m_bPVPCaptureTheFlagMap;

			AGCHARNODE *pCharNode = m_PCList.m_pHead;
			for ( ; pCharNode; pCharNode=pCharNode->pNext )
			{
				if ( !pCharNode->Data )	continue;
				if ( pCharNode->Data->m_sCurMapID.dwID != pChar->m_sCurMapID.dwID ) continue;

				if ( bCaptureTheFlag ){
					if ( pCharNode->Data->m_wCaptureTheFlagTeam != pChar->m_wCaptureTheFlagTeam ) continue;
				}else{
					if ( pCharNode->Data->m_wSchool != pChar->m_wSchool ) continue;
				}
				
				NET_CHAT_FB NetChatFB;
				NetChatFB.emType = pNetMsg->emType;
				NetChatFB.sItemLink = pNetMsg->sItemLink; /*item link, Juver, 2017/07/31 */
				StringCchCopy ( NetChatFB.szName,CHR_ID_LENGTH+1,pChar->m_szName );
				StringCchCopy ( NetChatFB.szChatMsg, CHAT_MSG_SIZE+1, pNetMsg->szChatMsg );
				SENDTOCLIENT ( pCharNode->Data->m_dwClientID, &NetChatFB );

				SendToGMMsg( pCharNode->Data, NetChatFB );

#if defined(_RELEASED) || defined(TW_PARAM) || defined(TH_PARAM) || defined(HK_PARAM) // ***Tracing Log print
				if( pCharNode->Data && pCharNode->Data->m_bTracingUser )
				{
					CDebugSet::ToTracingFile( pCharNode->Data->m_szUserName, "**Regional Recv**, [%s][%s]->[%s][%s], %s", 
						pChar->m_szUserName, pChar->m_szName, pCharNode->Data->m_szUserName, pCharNode->Data->m_szName, pNetMsg->szChatMsg );
				}
#endif
			}

#if defined(_RELEASED) || defined(TW_PARAM) || defined(TH_PARAM) || defined(HK_PARAM) // ***Tracing Log print
			if( pChar->m_bTracingUser )
			{
				CDebugSet::ToTracingFile( pChar->m_szUserName, "**Regional Send**, [%s][%s], %s", pChar->m_szUserName, pChar->m_szName, pNetMsg->szChatMsg  );
			}
#endif

		}break;

	default:
		break;
	}

	return TRUE;
}

BOOL GLAgentServer::MsgReqCreateInstantMap ( NET_MSG_GENERIC* nmg, DWORD dwClientID, DWORD dwGaeaID )
{

	

	GLMSG::SNETREQ_CREATE_INSTANT_MAP_REQ *pNetMsg = (GLMSG::SNETREQ_CREATE_INSTANT_MAP_REQ *) nmg;
	GLMSG::SNETREQ_CREATE_INSTANT_MAP_FB NetMsgFB;

	PGLCHARAG pChar = GetChar ( pNetMsg->dwGaeaID );
	if ( !pChar )							return FALSE;

	//	Note : ���� �� ����.
	//
	GLAGLandMan* pCurLandMan = GetByMapID ( pChar->m_sCurMapID );
	if ( !pCurLandMan )
	{
		CDebugSet::ToLogFile( "EMCHAR_GATEOUT_MAPID %d, %d", pChar->m_dwCharID, pChar->m_sCurMapID );

		NetMsgFB.emFB = EMCHAR_CREATE_INSTANT_MAP_FAIL_MAPID;
		SENDTOCLIENT ( pChar->m_dwClientID, &NetMsgFB );
		return FALSE;
	}

	// ���� ����Ʈ
	DxLandGateMan* pCurGateMan = pCurLandMan->GetLandGateMan ();
	PDXLANDGATE pCurGate = pCurGateMan->FindLandGate ( pNetMsg->dwGateID );
	if ( !pCurGate )
	{
		CDebugSet::ToLogFile( "EMCHAR_GATEOUT_GATEID %d %d %d", pChar->m_dwCharID, 
			pChar->m_sCurMapID, pNetMsg->dwGateID );

		NetMsgFB.emFB = EMCHAR_CREATE_INSTANT_MAP_FAIL_GATEID;
		SENDTOCLIENT ( pChar->m_dwClientID, &NetMsgFB );
		return FALSE;
	}

	//	Note : ��ǥ ��.
	//
	/*multi-gate system*/
	GLAGLandMan* pNextLandMan = GetByMapID ( pCurGate->GetToMapID(DxLandGate::DEFAULT_GATE_OUT_INDEX) );
	if ( !pNextLandMan )
	{
		NetMsgFB.emFB = EMCHAR_CREATE_INSTANT_MAP_FAIL_TARMAPID;
		SENDTOCLIENT ( pChar->m_dwClientID, &NetMsgFB );
		return FALSE;
	}

	//	Note : ��ǥ ����Ʈ.
	//
	DxLandGateMan* pNextGateMan = pNextLandMan->GetLandGateMan ();
	/*multi-gate system*/
	PDXLANDGATE pNextGate = pNextGateMan->FindLandGate ( pCurGate->GetToGateID(0) );
	if ( !pNextGate )
	{
		NetMsgFB.emFB = EMCHAR_CREATE_INSTANT_MAP_FAIL_TARMAPID;
		SENDTOCLIENT ( pChar->m_dwClientID, &NetMsgFB );
		return FALSE;
	}

	/*multi-gate system*/
	SMAPNODE* pMapNode = m_sMapList.FindMapNode (  pCurGate->GetToMapID(DxLandGate::DEFAULT_GATE_OUT_INDEX) );
	if( !pMapNode->bInstantMap )
	{
		NetMsgFB.emFB = EMCHAR_CREATE_INSTANT_MAP_FAIL_NOT;
		SENDTOCLIENT ( pChar->m_dwClientID, &NetMsgFB );
		return FALSE;
	}

	/*multi-gate system*/
	DWORD dwNextFieldSvr = GetFieldServer ( pCurGate->GetToMapID(DxLandGate::DEFAULT_GATE_OUT_INDEX) );
	if( pChar->m_dwCurFieldSvr != dwNextFieldSvr )
	{
		NetMsgFB.emFB = EMCHAR_CREATE_INSTANT_MAP_FAIL;
		SENDTOCLIENT ( pChar->m_dwClientID, &NetMsgFB );
		return FALSE;
	}

	/*m_sTestInstantMapCharInfo.dwGaeaID	= pNetMsg->dwGaeaID;
	m_sTestInstantMapCharInfo.sBaseMapID = pCurGate->GetToMapID();

	return TRUE;*/

	GLMSG::SNETREQ_CREATE_INSTANT_MAP_FLD NetMsgFld; 
	SNATIVEID sInstantMapID;

	// �ν���Ʈ ������ �����ϱ����� ���� ������ �ؾ��ϴ��� ���θ� �ѹ��� �Ǵ��Ѵ�.
	if( pNetMsg->bCreate )
	{
		/*VEC_INSTANT_MAPID_ITER iter = m_vecInstantMapId.begin();
		bool  bEnterInstantMap = FALSE;
		for( ; iter != m_vecInstantMapId.end(); ++iter )
		{
			bEnterInstantMap = FALSE;

			SNATIVEID sNativeID = *iter;
			GLAGLandMan* pLandMan = GetByMapID( sNativeID );
			if( !pLandMan ) continue;

			if( pLandMan->GetMapID().wMainID == pCurGate->GetToMapID().wMainID && !pLandMan->IsInstantMap() ) continue;

			if( pLandMan->IsPartyInstantMap() )
			{
				if( pLandMan->GetInstantMapHostID() == pChar->GetPartyID() )
					bEnterInstantMap = TRUE;
			}else if( pChar->GetPartyID() == PARTY_NULL ){
				if( pLandMan->GetInstantMapHostID() == pChar->m_dwGaeaID )
					bEnterInstantMap = TRUE;
			}		

			if( bEnterInstantMap )
			{
				pNetMsg->bCreate	   = FALSE;
				pNetMsg->sInstantMapID = sNativeID;
				break;
			}
		}*/
	}

	if( pNetMsg->bCreate )
	{
		/*multi-gate system*/
		sInstantMapID.wMainID = pCurGate->GetToMapID(DxLandGate::DEFAULT_GATE_OUT_INDEX).wMainID;
		sInstantMapID.wSubID  = m_sInsertInstantMapId.InsertInduMapID();
		if( sInstantMapID.wSubID == SNATIVEID::ID_NULL )
		{
			CDebugSet::ToFileWithTime( "instancemap.txt", "[INFO AGENT]Create Failed Instant Map! ID reached Max Size! IDSize %d Map ID [%d][%d]", 
								m_sInsertInstantMapId.useMapSubIDSet.size(), sInstantMapID.wMainID, sInstantMapID.wSubID );

			NetMsgFB.emFB = EMCHAR_CREATE_INSTANT_MAP_FAIL_CREATEMAX;
			SENDTOCLIENT ( pChar->m_dwClientID, &NetMsgFB );
			return FALSE;
		}


		/*multi-gate system*/
		if( CreateInstantMap( pCurGate->GetToMapID(DxLandGate::DEFAULT_GATE_OUT_INDEX), sInstantMapID, pNetMsg->dwGaeaID, pChar->GetPartyID() ) == E_FAIL )
		{
			NetMsgFB.emFB = EMCHAR_CREATE_INSTANT_MAP_FAIL;
			SENDTOCLIENT ( pChar->m_dwClientID, &NetMsgFB );
			return FALSE;
		}

		GLAGLandMan* pInLandMan = NULL;
		pInLandMan = GetByMapID ( sInstantMapID );
		if ( !pInLandMan )
		{
			NetMsgFB.emFB = EMCHAR_CREATE_INSTANT_MAP_FAIL;
			SENDTOCLIENT ( pChar->m_dwClientID, &NetMsgFB );
			return FALSE;
		}

		CDebugSet::ToFileWithTime( "instancemap.txt", "[INFO AGENT]Create Instant Map. MapInfo: ID [%d][%d] PartyMap %d HostID %d", 
			sInstantMapID.wMainID, sInstantMapID.wSubID, pInLandMan->IsPartyInstantMap(), pInLandMan->GetInstantMapHostID() );

		NetMsgFld.bCreate	  = TRUE;
		NetMsgFld.dwGaeaID	  = pNetMsg->dwGaeaID;
		NetMsgFld.dwGateID	  = pNetMsg->dwGateID;
		NetMsgFld.sInstantMapID = sInstantMapID;
		/*multi-gate system*/
		NetMsgFld.sBaseMapID  = pCurGate->GetToMapID(DxLandGate::DEFAULT_GATE_OUT_INDEX);

	}else{
		GLAGLandMan* pInLandMan = GetByMapID( pNetMsg->sInstantMapID );
		if ( !pInLandMan )
		{
			NetMsgFB.emFB = EMCHAR_CREATE_INSTANT_MAP_FAIL;
			SENDTOCLIENT ( pChar->m_dwClientID, &NetMsgFB );
			return FALSE;
		}

		CDebugSet::ToFileWithTime( "instancemap.txt", "[INFO AGENT]Enter Instant Map. MapInfo: ID [%d][%d] PartyMap %d HostID %d", 
			pNetMsg->sInstantMapID.wMainID, pNetMsg->sInstantMapID.wSubID, pInLandMan->IsPartyInstantMap(), pInLandMan->GetInstantMapHostID() );

		sInstantMapID = pNetMsg->sInstantMapID;

		NetMsgFld.bCreate	  = FALSE;
		NetMsgFld.dwGaeaID	  = pNetMsg->dwGaeaID;
		NetMsgFld.dwGateID	  = pNetMsg->dwGateID;
		NetMsgFld.sInstantMapID = sInstantMapID;
		/*multi-gate system*/
		NetMsgFld.sBaseMapID  = pCurGate->GetToMapID(DxLandGate::DEFAULT_GATE_OUT_INDEX);
	}

	
	// Agent �������� ���� �ִ� �ɸ��� ������ ����
	pChar->SetCurrentField ( pChar->m_dwCurFieldSvr, sInstantMapID );

	//	Note : �ʵ� ���� ���� �ʿ� ����. ���� �ʵ弭���� �δ� �� ������ ��û
	SENDTOFIELDSVR ( pChar->m_nChannel, pChar->m_dwCurFieldSvr, &NetMsgFld );

	

	return TRUE;
}

BOOL GLAgentServer::MsgReqDeleteInstantMap( NET_MSG_GENERIC* nmg )
{
	if (!nmg || nmg->dwSize!=sizeof(GLMSG::SNETREQ_CREATE_INSTANT_MAP_DEL)) return FALSE;
	SNATIVEID roomID=((GLMSG::SNETREQ_CREATE_INSTANT_MAP_DEL*)nmg)->sInstantMapID;
	GLAGLandMan* room=GetByMapID(roomID);
	if (room && (room->m_bMonsterHuntMap || room->m_bAbyssInvasionMap) && !room->m_bDungeonClosing) return FALSE;

	GLMSG::SNETREQ_CREATE_INSTANT_MAP_DEL *pNetMsg = (GLMSG::SNETREQ_CREATE_INSTANT_MAP_DEL *) nmg;

	GLAGLandMan *pLandMan = GetByMapID ( pNetMsg->sInstantMapID );
	if( pLandMan == NULL ) return FALSE;
	if( !pLandMan->IsInstantMap() ) return FALSE;

	m_sInsertInstantMapId.DeleteInstantMapID( pNetMsg->sInstantMapID.wSubID );


	VEC_INSTANT_MAPID_ITER MapID_iter = std::find( m_vecInstantMapId.begin(), m_vecInstantMapId.end(), pNetMsg->sInstantMapID.dwID );
	if( MapID_iter != m_vecInstantMapId.end()  ) m_vecInstantMapId.erase(MapID_iter);

	SAFE_DELETE ( pLandMan );
	m_pLandMan[pNetMsg->sInstantMapID.wMainID][pNetMsg->sInstantMapID.wSubID] = NULL;

	CDebugSet::ToFileWithTime( "instancemap.txt", "[INFO AGENT]Delete Instant Map!! Instant Map ID [%d][%d]", 
		pNetMsg->sInstantMapID.wMainID,  pNetMsg->sInstantMapID.wSubID );

	BOOL bErase = m_sMapList.EraseMapList( pNetMsg->sInstantMapID );
	if ( !bErase )
		CDebugSet::ToFileWithTime( "instancemap.txt", "[INFO AGENT]InstanceMap erase to mapslist failed[%d~%d]", 
		pNetMsg->sInstantMapID.wMainID, pNetMsg->sInstantMapID.wSubID );
	else
		CDebugSet::ToFileWithTime( "instancemap.txt", "[INFO AGENT]InstanceMap erase to mapslist[%d~%d]", 
		pNetMsg->sInstantMapID.wMainID, pNetMsg->sInstantMapID.wSubID );

	return TRUE;
	
}


// *****************************************************
// Desc: ��������Ʈ�� �̵� ��û (Field->Agent)
// *****************************************************
BOOL GLAgentServer::MsgReqGateOut ( NET_MSG_GENERIC* nmg, DWORD dwClientID, DWORD dwGaeaID )
{
	GLMSG::SNETREQ_GATEOUT *pNetMsg = (GLMSG::SNETREQ_GATEOUT *) nmg;
	//if ( dwGaeaID!=GAEAID_NULL )			return FALSE;

	PGLCHARAG pChar = GetChar ( pNetMsg->dwGaeaID );
	if ( !pChar )							return FALSE;

	//	Note : ���� �� ����.
	//
	GLAGLandMan* pCurLandMan = GetByMapID ( pChar->m_sCurMapID );
	if ( !pCurLandMan )
	{
		CDebugSet::ToLogFile( "EMCHAR_GATEOUT_MAPID %d, %d", pChar->m_dwCharID, pChar->m_sCurMapID );

		GLMSG::SNETREQ_GATEOUT_FB NetMsgFB;
		NetMsgFB.emFB = EMCHAR_GATEOUT_MAPID;
		SENDTOCLIENT ( pChar->m_dwClientID, &NetMsgFB );
		return FALSE;
	}
	
	// ���� ����Ʈ
	DxLandGateMan* pCurGateMan = pCurLandMan->GetLandGateMan ();
	PDXLANDGATE pCurGate = pCurGateMan->FindLandGate ( pNetMsg->dwGateID );
	if ( !pCurGate )
	{
		CDebugSet::ToLogFile( "EMCHAR_GATEOUT_GATEID %d %d %d", pChar->m_dwCharID, 
			pChar->m_sCurMapID, pNetMsg->dwGateID );

		GLMSG::SNETREQ_GATEOUT_FB NetMsgFB;
		NetMsgFB.emFB = EMCHAR_GATEOUT_GATEID;
		SENDTOCLIENT ( pChar->m_dwClientID, &NetMsgFB );
		return FALSE;
	}

	/*multi-gate system*/
	DWORD dwToIndex = pNetMsg->dwToIndex;
	if ( dwToIndex >= DxLandGate::MAX_GATE_OUT )
	{
		GLMSG::SNETREQ_GATEOUT_FB NetMsgFB;
		NetMsgFB.emFB = EMCHAR_GATEOUT_TO_INDEX;
		SENDTOCLIENT ( pChar->m_dwClientID, &NetMsgFB );
		return FALSE;
	}

	//	Note : ��ǥ ��.
	//
	/*multi-gate system*/
	GLAGLandMan* pNextLandMan = GetByMapID ( pCurGate->GetToMapID( dwToIndex ) );
	if ( !pNextLandMan )
	{
		GLMSG::SNETREQ_GATEOUT_FB NetMsgFB;
		NetMsgFB.emFB = EMCHAR_GATEOUT_TARMAPID;
		SENDTOCLIENT ( pChar->m_dwClientID, &NetMsgFB );
		return FALSE;
	}

	// ��ǥ���� ����Ŭ�� �������ε� �������� ������ ����Ŭ���� ����� �ƴϸ�
	if ( pNextLandMan->m_bGuidBattleMap )
	{
		if ( GLCONST_CHAR::bPKLESS ) 
		{
			GLMSG::SNETREQ_GATEOUT_FB NetMsgFB;
			NetMsgFB.emFB = EMCHAR_GATEOUT_HOLD;
			SENDTOCLIENT ( pChar->m_dwClientID, &NetMsgFB );
			return FALSE;
		}

		GLGuidance *pGuid = GLGuidanceAgentMan::GetInstance().Find ( pNextLandMan->m_dwClubMapID );
		if ( pGuid )
		{

			// ������ �϶� ��Ʈ��Ʋ ���̰ų� ����ð� �̴��̸� ���Ա���
			GLCLUB* pClub = m_cClubMan.GetClub ( pChar->m_dwGuild );
			if ( pClub && pGuid->m_bBattle && ( pClub->GetAllBattleNum() > 0 || !pClub->IsGuidBattle()) )
			{
				GLMSG::SNETREQ_GATEOUT_FB NetMsgFB;
				NetMsgFB.emFB = EMCHAR_GATEOUT_CLUBBATTLE;
				SENDTOCLIENT ( pChar->m_dwClientID, &NetMsgFB );
				return FALSE;
			}

			GLCLUB* pGuidanceClub = m_cClubMan.GetClub ( pGuid->m_dwGuidanceClub );
			if ( !pGuid->m_bBattle && !pGuid->IsGuidClub(pChar->m_dwGuild) )
			{
				if ( pGuidanceClub )
				{
					// ����Ŭ���� ������ �ƴϸ�
					if ( !pGuidanceClub->IsAllianceGuild ( pChar->m_dwGuild ) )
					{
						GLMSG::SNETREQ_GATEOUT_FB NetMsgFB;
						NetMsgFB.emFB = EMCHAR_GATEOUT_HOLD;
						SENDTOCLIENT ( pChar->m_dwClientID, &NetMsgFB );
						return FALSE;
					}
				}
			}
		}
	}

	// ��ǥ���� ����Ŭ�� �������ε� �������� ������ ����Ŭ���� ����� �ƴϸ�
	if ( pNextLandMan->m_bClubDeathMatchMap )
	{
		if ( GLCONST_CHAR::bPKLESS || pChar->m_nChannel != 0) 
		{
			GLMSG::SNETREQ_GATEOUT_FB NetMsgFB;
			NetMsgFB.emFB = EMCHAR_GATEOUT_HOLD;
			SENDTOCLIENT ( pChar->m_dwClientID, &NetMsgFB );
			return FALSE;
		}

		GLClubDeathMatch *pCDM = GLClubDeathMatchAgentMan::GetInstance().Find ( pNextLandMan->m_dwClubMapID );
		if ( pCDM )
		{
			GLCLUB* pClub = m_cClubMan.GetClub ( pChar->m_dwGuild );

			if ( !pCDM->IsEnterMap( pChar->m_dwGuild ) || !pClub )
			{
				GLMSG::SNETREQ_GATEOUT_FB NetMsgFB;
				NetMsgFB.emFB = EMCHAR_GATEOUT_HOLD;
				SENDTOCLIENT ( pChar->m_dwClientID, &NetMsgFB );
				return FALSE;
			}			
			
			if ( pClub )
			{
				// Ŭ����Ʋ �������϶��� ������.
                if ( pClub->GetAllBattleNum() > 0 )
				{
					GLMSG::SNETREQ_GATEOUT_FB NetMsgFB;
					NetMsgFB.emFB = EMCHAR_GATEOUT_CLUBBATTLE2;
					SENDTOCLIENT ( pChar->m_dwClientID, &NetMsgFB );
					return FALSE;
				}

				if ( !pClub->IsMemberFlgCDM(pChar->m_dwCharID) )
				{
					GLMSG::SNETREQ_GATEOUT_FB NetMsgFB;
					NetMsgFB.emFB = EMCHAR_GATEOUT_HOLD;
					SENDTOCLIENT ( pChar->m_dwClientID, &NetMsgFB );
					return FALSE;
				}
			}			
		}
	}

	/*pvp tyranny, Juver, 2017/08/24 */
	if ( pNextLandMan->m_bPVPTyrannyMap )
	{
		if ( GLCONST_CHAR::bPKLESS || pChar->m_nChannel != 0) 
		{
			GLMSG::SNETREQ_GATEOUT_FB NetMsgFB;
			NetMsgFB.emFB = EMCHAR_GATEOUT_HOLD;
			SENDTOCLIENT ( pChar->m_dwClientID, &NetMsgFB );
			return FALSE;
		}

		if ( !GLPVPTyrannyAgent::GetInstance().IsBattle() )
		{
			GLMSG::SNETREQ_GATEOUT_FB NetMsgFB;
			NetMsgFB.emFB = EMCHAR_GATEOUT_HOLD;
			SENDTOCLIENT ( pChar->m_dwClientID, &NetMsgFB );
			return FALSE;
		}
	}

	/*school wars, Juver, 2018/01/19 */
	if ( pNextLandMan->m_bPVPSchoolWarsMap )
	{
		if ( GLCONST_CHAR::bPKLESS || pChar->m_nChannel != 0) 
		{
			GLMSG::SNETREQ_GATEOUT_FB NetMsgFB;
			NetMsgFB.emFB = EMCHAR_GATEOUT_HOLD;
			SENDTOCLIENT ( pChar->m_dwClientID, &NetMsgFB );
			return FALSE;
		}

		if ( !GLPVPSchoolWarsAgent::GetInstance().IsBattle() )
		{
			GLMSG::SNETREQ_GATEOUT_FB NetMsgFB;
			NetMsgFB.emFB = EMCHAR_GATEOUT_HOLD;
			SENDTOCLIENT ( pChar->m_dwClientID, &NetMsgFB );
			return FALSE;
		}
	}

	/*pvp capture the flag, Juver, 2018/01/31 */
	if ( pNextLandMan->m_bPVPCaptureTheFlagMap )
	{
		if ( GLCONST_CHAR::bPKLESS || pChar->m_nChannel != 0) 
		{
			GLMSG::SNETREQ_GATEOUT_FB NetMsgFB;
			NetMsgFB.emFB = EMCHAR_GATEOUT_HOLD;
			SENDTOCLIENT ( pChar->m_dwClientID, &NetMsgFB );
			return FALSE;
		}

		if ( !GLPVPCaptureTheFlagAgent::GetInstance().IsBattle() )
		{
			GLMSG::SNETREQ_GATEOUT_FB NetMsgFB;
			NetMsgFB.emFB = EMCHAR_GATEOUT_HOLD;
			SENDTOCLIENT ( pChar->m_dwClientID, &NetMsgFB );
			return FALSE;
		}
	}

	/*ufdev emperium 22-07-69*/
	if ( pNextLandMan->m_bPVPEmperiumMap )
	{
		if ( GLCONST_CHAR::bPKLESS || pChar->m_nChannel != 0) 
		{
			// diag: blocked by PKLESS mode or non-zero channel
			CDebugSet::ToFileWithTime( "_pvpemperium.txt", "GateOut HOLD(agent) char:%d bPKLESS:%d channel:%d", pChar->m_dwCharID, (int)GLCONST_CHAR::bPKLESS, pChar->m_nChannel );
			GLMSG::SNETREQ_GATEOUT_FB NetMsgFB;
			NetMsgFB.emFB = EMCHAR_GATEOUT_HOLD;
			SENDTOCLIENT ( pChar->m_dwClientID, &NetMsgFB );
			return FALSE;
		}

		if ( !GLPVPEmperiumAgent::GetInstance().IsBattle() )
		{
			// diag: agent-side emperium state is not BATTLE
			CDebugSet::ToFileWithTime( "_pvpemperium.txt", "GateOut HOLD(agent) char:%d agent not in BATTLE (state:%d)", pChar->m_dwCharID, (int)GLPVPEmperiumAgent::GetInstance().m_emState );
			GLMSG::SNETREQ_GATEOUT_FB NetMsgFB;
			NetMsgFB.emFB = EMCHAR_GATEOUT_HOLD;
			SENDTOCLIENT ( pChar->m_dwClientID, &NetMsgFB );
			return FALSE;
		}

		// diag: agent-side checks passed
		CDebugSet::ToFileWithTime( "_pvpemperium.txt", "GateOut OK(agent) char:%d channel:%d to gate relay", pChar->m_dwCharID, pChar->m_nChannel );
	}

	//	Note : ��ǥ ����Ʈ.
	//
	DxLandGateMan* pNextGateMan = pNextLandMan->GetLandGateMan ();
	/*multi-gate system*/
	PDXLANDGATE pNextGate = pNextGateMan->FindLandGate ( pCurGate->GetToGateID( dwToIndex ) );
	if ( !pNextGate )
	{
		GLMSG::SNETREQ_GATEOUT_FB NetMsgFB;
		NetMsgFB.emFB = EMCHAR_GATEOUT_TARGATEID;
		SENDTOCLIENT ( pChar->m_dwClientID, &NetMsgFB );
		return FALSE;
	}

	//	Note : �ʵ� ������ ���� ������ �϶����� �ʵ� ���� ������ �ʿ� ����.
	//
	/*multi-gate system*/
	DWORD dwNextFieldSvr = GetFieldServer ( pCurGate->GetToMapID( dwToIndex ) );
	if ( dwNextFieldSvr==pChar->m_dwCurFieldSvr )
	{
		// Agent �������� ���� �ִ� �ɸ��� ������ ����
		/*multi-gate system*/
		pChar->SetCurrentField ( pChar->m_dwCurFieldSvr, pCurGate->GetToMapID( dwToIndex ) );

		//	Note : �ʵ� ���� ���� �ʿ� ����. ���� �ʵ弭���� ���̵��� ��û.
		//
		SENDTOFIELDSVR ( pChar->m_nChannel, pChar->m_dwCurFieldSvr, nmg );
	}
	//	Note : �ʵ� ���� ���� �ʿ�.
	//
	else
	{
		//	Note : �ʵ� ������ �������� �˻�.
		//
		BOOL bSVR_OK = m_pMsgServer->IsSlotOnline ( dwNextFieldSvr );
		if ( !bSVR_OK )
		{
			GLMSG::SNETREQ_GATEOUT_FB NetMsgFB;
			NetMsgFB.emFB = EMCHAR_GATEOUT_FIELDSVR;
			SENDTOCLIENT ( pChar->m_dwClientID, &NetMsgFB );
			return FALSE;
		}

		//	Note : �ʵ� ���� ����� Ŭ���̾�Ʈ ���� ���� ���� �ݿ�.
		//
		ReActionMoveFieldSvr ( pChar->m_dwClientID, pChar->m_dwGaeaID );

		//	���� �ʵ� ������ �ڽ��� ������ �������� �뺸.
		GLMSG::SNETPC_FIELDSVR_OUT NetMsg;
		SENDTOFIELD ( pChar->m_dwClientID, &NetMsg );

		//	�̵��� �� ID ����.
		/*multi-gate system*/
		pChar->SetNextFieldSvr ( pCurGate->GetToMapID( dwToIndex ), pCurGate->GetToGateID( dwToIndex ), D3DXVECTOR3(FLT_MAX,FLT_MAX,FLT_MAX), dwNextFieldSvr );


		
	}

	return TRUE;
}

BOOL GLAgentServer::CheckStartMap( DWORD dwGaeaID )
{
	PGLCHARAG pChar = GetChar ( dwGaeaID );
	if ( !pChar )			return FALSE;

	GLAGLandMan *pLandMan=NULL;
	DWORD dwGenGate = 0;
	pLandMan = GetByMapID ( pChar->m_sStartMapID );

	if ( pLandMan && pLandMan->m_bClubDeathMatchMap )
	{
		if ( GLCONST_CHAR::bPKLESS ) return FALSE;

		if ( pChar->m_nChannel != 0 )	return FALSE;

        GLClubDeathMatch *pCDM = GLClubDeathMatchAgentMan::GetInstance().Find ( pLandMan->m_dwClubMapID );
		if ( pCDM && !pCDM->IsEnterMap( pChar->m_dwGuild ) )	return FALSE;

		GLCLUB* pClub = m_cClubMan.GetClub ( pChar->m_dwGuild );
		if ( !pClub )	return FALSE;		

		// Ŭ����Ʋ �������϶��� ������.
		if ( pClub->GetAllBattleNum() > 0 )	return FALSE;
		if ( !pClub->IsMemberFlgCDM(pChar->m_dwCharID) )	return FALSE;
	}

	/*pvp tyranny, Juver, 2017/08/24 */
	/*school wars, Juver, 2018/01/19 */
	/*pvp capture the flag, Juver, 2018/01/31 */
	if ( pLandMan && ( pLandMan->m_bPVPTyrannyMap || pLandMan->m_bPVPSchoolWarsMap || pLandMan->m_bPVPCaptureTheFlagMap || pLandMan->m_bPVPEmperiumMap /*ufdev emperium 22-07-69*/ ) )
	{
		return FALSE;
	}

	if ( !pLandMan ) 		
	{
		return FALSE;
	}
	else if ( !pLandMan->GetLandGateMan()->FindLandGate(pChar->m_dwStartGate) )
	{
		PDXLANDGATE pLandGate = pLandMan->GetLandGateMan()->GetListLandGate();
		if ( !pLandGate )	return FALSE;	//	Gate�� �ϳ��� ���� ���� ��Ȱ�� �� ����.
	}

	return TRUE;
}

// *****************************************************
// Desc: ��Ȱ��û ó��
// *****************************************************
BOOL GLAgentServer::MsgReqReBirth ( NET_MSG_GENERIC* nmg, DWORD dwClientID, DWORD dwGaeaID )
{
	PGLCHARAG pChar = GetChar ( dwGaeaID );
	if ( !pChar )			return FALSE;

	//  ��Ȱ �������� ���� �Ұ��� ��Ȱ ������ �ʱ�ȭ�Ѵ�.
	GLMSG::SNETPC_REQ_REBIRTH *pNetMsg = (GLMSG::SNETPC_REQ_REBIRTH *) nmg;

	if ( pChar->m_bDeathTimer )
	{
		//fastrevive fix
		GLMSG::SNETPC_REQ_DEATHTIMER_FB_AG NetMsgFB;
		SENDTOCLIENT ( pChar->m_dwClientID, &NetMsgFB );
		return FALSE;
	}

	bool bStartMap = false;
	
	//	��Ȱ.
	GLAGLandMan *pLandMan=NULL;
	DWORD dwGenGate = 0;

	//	������ġ�� ����Ǿ�� �ϴ� ���
	if ( pNetMsg->bRegenEntryFailed || !CheckStartMap( dwGaeaID ) )
	{
		pChar->m_sStartMapID = GLCONST_CHAR::nidSTARTMAP[pChar->m_wSchool];
		pChar->m_dwStartGate = GLCONST_CHAR::dwSTARTGATE[pChar->m_wSchool];
		pChar->m_vStartPos   = D3DXVECTOR3(0.0f,0.0f,0.0f);

		SNATIVEID nidSTARTMAP = pChar->m_sStartMapID;
		DWORD dwSTARTGATE = pChar->m_dwStartGate;

		pLandMan = GetByMapID ( nidSTARTMAP );
		if ( pLandMan )
		{
			DxLandGateMan* pLandGateMan = pLandMan->GetLandGateMan();
			if ( !pLandGateMan->FindLandGate ( dwSTARTGATE ) )
			{
				DEBUGMSG_WRITE ( "(Revive) - Default gate is a failure. school %d", pChar->m_wSchool );
				return FALSE;
			}
			else
			{
				dwGenGate = dwSTARTGATE;
			}
		}
		else
		{
			DEBUGMSG_WRITE(	"GLAgentServer::MsgReqReBirth Default map is a failure. school %d",	pChar->m_wSchool );
			return FALSE;
		}
	}
	else
	{
		pLandMan = GetByMapID ( pChar->m_sStartMapID );
		
		//	���� �̿��� ��Ȳ�� ������ �� �ɷ�����. 
		if ( pLandMan )
		{
			if ( !pLandMan->GetLandGateMan()->FindLandGate(pChar->m_dwStartGate) ) 
			{
				PDXLANDGATE pLandGate = pLandMan->GetLandGateMan()->GetListLandGate();
				if ( pLandGate )	dwGenGate = pLandGate->GetGateID();		//	ù��° Gate ���� ����.
				else
				{
					//	�Ͼ�� ���� ��Ȳ
					DEBUGMSG_WRITE(	"GLAgentServer::MsgReqReBirth Error Logic No Gate" );
					return FALSE;
				}
			}
			else	dwGenGate = pChar->m_dwStartGate;
		}
		else
		{
			//	�Ͼ�� ���� ��Ȳ
			DEBUGMSG_WRITE(	"GLAgentServer::MsgReqReBirth Error Logic No LandMan" );
			return FALSE;
		}
	}

/*
	if( pNetMsg->bRegenEntryFailed )
	{
		pChar->m_sStartMapID = GLCONST_CHAR::nidSTARTMAP[pChar->m_wSchool];
		pChar->m_dwStartGate = GLCONST_CHAR::dwSTARTGATE[pChar->m_wSchool];
		pChar->m_vStartPos   = D3DXVECTOR3(0.0f,0.0f,0.0f);
	}

	//	��Ȱ.
	GLAGLandMan *pLandMan=NULL;
	DWORD dwGenGate = 0;

	//	��Ȱ�� Map�� Gate ��ȿ�� �˻�.
	if ( pChar->m_sStartMapID!=NATIVEID_NULL() )
	{
		pLandMan = GetByMapID ( pChar->m_sStartMapID );

		if ( pLandMan )
		{
			DxLandGateMan* pLandGateMan = pLandMan->GetLandGateMan();
			if ( pLandGateMan->FindLandGate(pChar->m_dwStartGate)==NULL )
			{
				PDXLANDGATE pLandGate = pLandGateMan->GetListLandGate();
				if ( !pLandGate )	pLandMan = NULL;					//	Gate�� �ϳ��� ���� ���� ��Ȱ�� �� ����.
				else				dwGenGate = pLandGate->GetGateID();	//	ù��° Gate ���� ����.
			}
			else					dwGenGate = pChar->m_dwStartGate;
		}
	}
	

	if ( !pLandMan )
	{
		SNATIVEID nidSTARTMAP = GLCONST_CHAR::nidSTARTMAP[pChar->m_wSchool];
		DWORD dwSTARTGATE = GLCONST_CHAR::dwSTARTGATE[pChar->m_wSchool];

		pLandMan = GetByMapID ( nidSTARTMAP );
		if ( pLandMan )
		{
			DxLandGateMan* pLandGateMan = pLandMan->GetLandGateMan();
			if ( !pLandGateMan->FindLandGate ( dwSTARTGATE ) )
			{
				DEBUGMSG_WRITE ( "(Revive) - Default gate is a failure. school %d", pChar->m_wSchool );
				return FALSE;
			}
			else
			{
				dwGenGate = dwSTARTGATE;
			}
		}
	}

	if ( !pLandMan )
	{
		DEBUGMSG_WRITE(
			"GLAgentServer::MsgReqReBirth Default map is a failure. school %d",
			pChar->m_wSchool );
		return FALSE;
	}
*/
	SNATIVEID sBirthMapID = pLandMan->GetMapID ();

	DWORD dwNextFieldSvr = GetFieldServer ( sBirthMapID );
	if ( dwNextFieldSvr==pChar->m_dwCurFieldSvr )
	{
		pChar->SetCurrentField ( pChar->m_dwCurFieldSvr, sBirthMapID );

		//	Note : �ʵ� ���� ������ �ʿ� ������. ���� �ʵ弭���� ��Ȱ�� ��û.
		//
		SENDTOFIELD ( dwClientID, nmg );
	}
	else
	{
		//	Note : �ʵ� ������ ������ �ʿ��� ���.
		//

		//	Note : �ʵ� ���� ����� Ŭ���̾�Ʈ ���� ���� ���� �ݿ�.
		//
		ReActionMoveFieldSvr ( dwClientID, dwGaeaID );


		//	���� �ʵ� ������ �ڽ��� �ٸ� ������ ��Ȱ�� �������� �뺸.
		GLMSG::SNETPC_REBIRTH_OUT NetMsg;
		SENDTOFIELD ( dwClientID, &NetMsg );

		//	�̵��� �� ID ����.
		pChar->SetNextFieldSvr ( sBirthMapID, dwGenGate, D3DXVECTOR3(FLT_MAX,FLT_MAX,FLT_MAX), dwNextFieldSvr );
	}

	return TRUE;
}

BOOL GLAgentServer::MsgReqReGenGate ( NET_MSG_GENERIC* nmg, DWORD dwClientID, DWORD dwGaeaID )
{
	GLMSG::SNETPC_REQ_REGEN_GATE_FB *pNetMsg = (GLMSG::SNETPC_REQ_REGEN_GATE_FB *)nmg;

	PGLCHARAG pChar = GetChar ( dwGaeaID );
	if ( !pChar )			return FALSE;

	//	Note : ����� ��ŸƮ ��, ��ŸƮ ����Ʈ�� ������ ����.
	//
	pChar->m_sStartMapID = pNetMsg->sMapID;
	pChar->m_dwStartGate = pNetMsg->dwGateID;

	SENDTOCLIENT ( pChar->m_dwClientID, nmg );

	return TRUE;
}

// *****************************************************
// Desc: �ʵ弭���� �������� ����(�ʵ弭���� �ٲ���)
// *****************************************************
BOOL GLAgentServer::MsgFieldSvrOutFb ( NET_MSG_GENERIC* nmg, DWORD dwClientID, DWORD dwGaeaID )
{
	if( dwGaeaID < 0 || dwGaeaID >= m_dwMaxClient ) 
		return FALSE;

	PGLCHARAG pChar = GetChar ( dwGaeaID );
	if ( !pChar )			return FALSE;

	if ( pChar->m_sNextMapID==SNATIVEID(MAXLANDMID,MAXLANDSID) )	return FALSE;

	//	Note : ���� �ʵ� ���� �� �� ID ����.
	pChar->SetCurrentField ( pChar->m_dwNextFieldSvr, pChar->m_sNextMapID );

	//	Note : �ʿ� ���� �����ϱ� ���ؼ� Field������ �޽��� �۽�.
	//
	NET_GAME_JOIN_FIELDSVR NetJoinField;
	NetJoinField.emType = EMJOINTYPE_MOVEMAP;
	
	NetJoinField.dwSlotAgentClient = pChar->m_dwClientID;
	StringCchCopy ( NetJoinField.szUID, DAUM_MAX_UID_LENGTH+1, pChar->m_szUserName );
	NetJoinField.nUserNum = pChar->m_dwUserID;
	NetJoinField.dwUserLvl = pChar->m_dwUserLvl;
	NetJoinField.nChaNum = pChar->m_dwCharID;
	NetJoinField.dwGaeaID = pChar->m_dwGaeaID;
	NetJoinField.tPREMIUM = pChar->m_tPREMIUM;
	NetJoinField.tCHATBLOCK = pChar->m_tCHATBLOCK;

	NetJoinField.sStartMap = pChar->m_sNextMapID;
	NetJoinField.dwStartGate = pChar->m_dwNextGateID;
	NetJoinField.vStartPos = pChar->m_vNextPos;

	NetJoinField.dwActState = pChar->m_dwActState;
	NetJoinField.bUseArmSub	= pChar->m_bUseArmSub;

	NetJoinField.dwThaiCCafeClass	= pChar->m_dwThaiCCafeClass;
	NetJoinField.nMyCCafeClass		= pChar->m_nMyCCafeClass;				// �����̽þ� PC�� �̺�Ʈ

	NetJoinField.sChinaTime			= pChar->m_sChinaTime;
	NetJoinField.sEventTime			= pChar->m_sEventTime;
	NetJoinField.sVietnamGainSystem = pChar->m_sVietnamSystem;

	//** Add EventTime
	pChar->ResetNextFieldSvr ();

	SENDTOFIELD ( dwClientID, &NetJoinField );

	return TRUE;
}

BOOL GLAgentServer::MsgReBirthOutFb ( NET_MSG_GENERIC* nmg, DWORD dwClientID, DWORD dwGaeaID )
{
	PGLCHARAG pChar = GetChar ( dwGaeaID );
	if ( !pChar )			return FALSE;

	if ( pChar->m_sNextMapID==SNATIVEID(MAXLANDMID,MAXLANDSID) )	return FALSE;

	//	Note : ���� �ʵ� ���� �� �� ID ����.
	pChar->SetCurrentField ( pChar->m_dwNextFieldSvr, pChar->m_sNextMapID );

	//	Note : �ʿ� ���� �����ϱ� ���ؼ� Field������ �޽��� �۽�.
	//
	NET_GAME_JOIN_FIELDSVR NetJoinField;
	NetJoinField.emType = EMJOINTYPE_REBIRTH;
	
	NetJoinField.dwSlotAgentClient = pChar->m_dwClientID;
	NetJoinField.nUserNum = pChar->m_dwUserID;
	StringCchCopy ( NetJoinField.szUID, DAUM_MAX_UID_LENGTH+1, pChar->m_szUserName );
	NetJoinField.dwUserLvl = pChar->m_dwUserLvl;
	NetJoinField.nChaNum = pChar->m_dwCharID;
	NetJoinField.dwGaeaID = pChar->m_dwGaeaID;
	NetJoinField.tPREMIUM = pChar->m_tPREMIUM;
	NetJoinField.tCHATBLOCK = pChar->m_tCHATBLOCK;

	NetJoinField.sStartMap = pChar->m_sNextMapID;
	NetJoinField.dwStartGate = pChar->m_dwNextGateID;
	NetJoinField.vStartPos = D3DXVECTOR3(0,0,0);

	NetJoinField.dwActState = pChar->m_dwActState;
	NetJoinField.bUseArmSub	= pChar->m_bUseArmSub;

	NetJoinField.dwThaiCCafeClass	= pChar->m_dwThaiCCafeClass;
	NetJoinField.nMyCCafeClass		= pChar->m_nMyCCafeClass;					// �����̽þ� PC�� �̺�Ʈ

	NetJoinField.sChinaTime			= pChar->m_sChinaTime;
	NetJoinField.sEventTime			= pChar->m_sEventTime;
	NetJoinField.sVietnamGainSystem = pChar->m_sVietnamSystem;

	//** Add EventTime

	pChar->ResetNextFieldSvr ();

	SENDTOFIELD ( dwClientID, &NetJoinField );

	return TRUE;
}
// *****************************************************
// Desc: ���� ���� ���� �ʿ� �ӹ��� ���� �ʾƾ� �ϴ� ���
// *****************************************************
BOOL GLAgentServer::MsgLvUpMustLeaveMap( NET_MSG_GENERIC* nmg, DWORD dwClientID, DWORD dwGaeaID )
{
	PGLCHARAG pChar = GetChar ( dwGaeaID );
	if ( !pChar )			return FALSE;

	GLMSG::SNETPC_REQ_MUST_LEAVE_MAP_AG *pNetMsg = (GLMSG::SNETPC_REQ_MUST_LEAVE_MAP_AG *) nmg;

	//	Note : ��ǥ ��.
	//
	GLAGLandMan* pNextLandMan = GetByMapID ( pNetMsg->sMAPID );
	if ( !pNextLandMan )
	{
		GLMSG::SNETPC_REQ_MUST_LEAVE_MAP_FB NetMsgFB;
		NetMsgFB.emFB = EMREQ_MUST_LEAVE_MAP_FB_FAIL;
		SENDTOCLIENT ( dwClientID, &NetMsgFB );
		return FALSE;
	}

	//	Note : �̵� ��ġ ���� ��ȿ�� �˻�.
	//
	if ( pNetMsg->dwGATEID==UINT_MAX && pNetMsg->vPOS==D3DXVECTOR3(FLT_MAX,FLT_MAX,FLT_MAX) )
	{
		GLMSG::SNETPC_REQ_MUST_LEAVE_MAP_FB NetMsgFB;
		NetMsgFB.emFB = EMREQ_MUST_LEAVE_MAP_FB_FAIL;
		SENDTOCLIENT ( dwClientID, &NetMsgFB );
		return FALSE;
	}

	// ���� �ִ���
	SMAPNODE* pMapNode = m_sMapList.FindMapNode ( pNetMsg->sMAPID );
	if ( !pMapNode )
	{
		GLMSG::SNETPC_REQ_MUST_LEAVE_MAP_FB NetMsgFB;
		NetMsgFB.emFB = EMREQ_MUST_LEAVE_MAP_FB_FAIL;
		SENDTOCLIENT ( dwClientID, &NetMsgFB );
		return FALSE;
	}

	DWORD dwNextFieldSvr = pMapNode->dwFieldSID;

	// �ʵ弭���� �Űܾ� �� ���
	{
		//	Note : �ʵ弭���� �������� �˻�.
		//
		BOOL bSVR_OK = m_pMsgServer->IsSlotOnline ( dwNextFieldSvr );
		if ( !bSVR_OK )
		{
			GLMSG::SNETPC_REQ_MUST_LEAVE_MAP_FB NetMsgFB;
			NetMsgFB.emFB = EMREQ_MUST_LEAVE_MAP_FB_FAIL;
			SENDTOCLIENT ( dwClientID, &NetMsgFB );
			return FALSE;
		}

		//	Note : �ʵ� ���� ����� Ŭ���̾�Ʈ ���� ���� ���� �ݿ�.
		//
		ReActionMoveFieldSvr ( dwClientID, dwGaeaID );

		//	���� �ʵ� ������ �ڽ��� ������ �������� �뺸.
		GLMSG::SNETPC_FIELDSVR_OUT NetMsg;
		SENDTOFIELD ( pChar->m_dwClientID, &NetMsg );

		//	�̵��� �� ID ����.
		pChar->SetNextFieldSvr ( pNetMsg->sMAPID, pNetMsg->dwGATEID, pNetMsg->vPOS, dwNextFieldSvr );

	}

	return TRUE;
}


// *****************************************************
// Desc: ��ȯ��û ó�� (�ٸ� �ʵ弭���� ���)
// *****************************************************
BOOL GLAgentServer::MsgReCallAg ( NET_MSG_GENERIC* nmg, DWORD dwClientID, DWORD dwGaeaID )
{
	PGLCHARAG pChar = GetChar ( dwGaeaID );
	if ( !pChar )			return FALSE;

	GLMSG::SNETPC_REQ_RECALL_AG *pNetMsg = (GLMSG::SNETPC_REQ_RECALL_AG *) nmg;

	//	Note : ��ǥ ��.
	//
	GLAGLandMan* pNextLandMan = GetByMapID ( pNetMsg->sMAPID );
	if ( !pNextLandMan )
	{
		GLMSG::SNETPC_REQ_RECALL_FB NetMsgFB;
		NetMsgFB.emFB = EMREQ_RECALL_FB_FAIL;
		SENDTOCLIENT ( dwClientID, &NetMsgFB );
		return FALSE;
	}

	//	Note : �̵� ��ġ ���� ��ȿ�� �˻�.
	//
	if ( pNetMsg->dwGATEID==UINT_MAX && pNetMsg->vPOS==D3DXVECTOR3(FLT_MAX,FLT_MAX,FLT_MAX) )
	{
		GLMSG::SNETPC_REQ_RECALL_FB NetMsgFB;
		NetMsgFB.emFB = EMREQ_RECALL_FB_FAIL;
		SENDTOCLIENT ( dwClientID, &NetMsgFB );
		return FALSE;
	}

	// ���� �ִ���
	SMAPNODE* pMapNode = m_sMapList.FindMapNode ( pNetMsg->sMAPID );
	if ( !pMapNode )
	{
		GLMSG::SNETPC_REQ_RECALL_FB NetMsgFB;
		NetMsgFB.emFB = EMREQ_RECALL_FB_FAIL;
		SENDTOCLIENT ( dwClientID, &NetMsgFB );
		return FALSE;
	}

	DWORD dwNextFieldSvr = pMapNode->dwFieldSID;

	// �ʵ弭���� �Űܾ� �� ���
	{
		//	Note : �ʵ弭���� �������� �˻�.
		//
		BOOL bSVR_OK = m_pMsgServer->IsSlotOnline ( dwNextFieldSvr );
		if ( !bSVR_OK )
		{
			GLMSG::SNETPC_REQ_RECALL_FB NetMsgFB;
			NetMsgFB.emFB = EMREQ_RECALL_FB_FAIL;
			SENDTOCLIENT ( dwClientID, &NetMsgFB );
			return FALSE;
		}

		//	Note : �ʵ� ���� ����� Ŭ���̾�Ʈ ���� ���� ���� �ݿ�.
		//
		ReActionMoveFieldSvr ( dwClientID, dwGaeaID );

		//	���� �ʵ� ������ �ڽ��� ������ �������� �뺸.
		GLMSG::SNETPC_FIELDSVR_OUT NetMsg;
		SENDTOFIELD ( pChar->m_dwClientID, &NetMsg );

		//	�̵��� �� ID ����.
		pChar->SetNextFieldSvr ( pNetMsg->sMAPID, pNetMsg->dwGATEID, pNetMsg->vPOS, dwNextFieldSvr );

	}

	return TRUE;
}

BOOL GLAgentServer::MsgTeleportAg ( NET_MSG_GENERIC* nmg, DWORD dwClientID, DWORD dwGaeaID )
{
	PGLCHARAG pChar = GetChar ( dwGaeaID );
	if ( !pChar )			return FALSE;

	GLMSG::SNETPC_REQ_TELEPORT_AG *pNetMsg = (GLMSG::SNETPC_REQ_TELEPORT_AG *) nmg;

	//	Note : ��ǥ ��.
	//
	GLAGLandMan* pNextLandMan = GetByMapID ( pNetMsg->sMAPID );
	if ( !pNextLandMan )
	{
		GLMSG::SNETPC_REQ_TELEPORT_FB NetMsgFB;
		NetMsgFB.emFB = EMREQ_TELEPORT_FB_FAIL;
		SENDTOCLIENT ( dwClientID, &NetMsgFB );
		return FALSE;
	}

	//	Note : �̵� ��ġ ���� ��ȿ�� �˻�.
	//
	if ( pNetMsg->vPOS==D3DXVECTOR3(FLT_MAX,FLT_MAX,FLT_MAX) )
	{
		GLMSG::SNETPC_REQ_TELEPORT_FB NetMsgFB;
		NetMsgFB.emFB = EMREQ_TELEPORT_FB_FAIL;
		SENDTOCLIENT ( dwClientID, &NetMsgFB );
		return FALSE;
	}

	// ���� �ִ���
	SMAPNODE* pMapNode = m_sMapList.FindMapNode ( pNetMsg->sMAPID );
	if ( !pMapNode )
	{
		GLMSG::SNETPC_REQ_TELEPORT_FB NetMsgFB;
		NetMsgFB.emFB = EMREQ_TELEPORT_FB_FAIL;
		SENDTOCLIENT ( dwClientID, &NetMsgFB );
		return FALSE;
	}

	DWORD dwNextFieldSvr = pMapNode->dwFieldSID;

	// �ʵ弭���� �Űܾ� �� ���
	{
		//	Note : �ʵ弭���� �������� �˻�.
		//
		BOOL bSVR_OK = m_pMsgServer->IsSlotOnline ( dwNextFieldSvr );
		if ( !bSVR_OK )
		{
			GLMSG::SNETPC_REQ_TELEPORT_FB NetMsgFB;
			NetMsgFB.emFB = EMREQ_TELEPORT_FB_FAIL;
			SENDTOCLIENT ( dwClientID, &NetMsgFB );
			return FALSE;
		}

		//	Note : �ʵ� ���� ����� Ŭ���̾�Ʈ ���� ���� ���� �ݿ�.
		//
		ReActionMoveFieldSvr ( dwClientID, dwGaeaID );

		//	���� �ʵ� ������ �ڽ��� ������ �������� �뺸.
		GLMSG::SNETPC_FIELDSVR_OUT NetMsg;
		SENDTOFIELD ( pChar->m_dwClientID, &NetMsg );

		//	�̵��� �� ID ����.
		pChar->SetNextFieldSvr ( pNetMsg->sMAPID, UINT_MAX, pNetMsg->vPOS, dwNextFieldSvr );

	}

	return TRUE;

}
/*PartySearch - Added By Bubu*/
BOOL GLAgentServer::MsgPartySearchLure ( NET_MSG_GENERIC* nmg, DWORD dwClientID, DWORD dwGaeaID )
{
	GLMSG::SNET_PARTY_SEARCH_LURE* pNetMsg = (GLMSG::SNET_PARTY_SEARCH_LURE*) nmg;

	PGLCHARAG pCharMaster = GetChar ( pNetMsg->dwGaeaID );
	if ( !pCharMaster )							return FALSE;
	DWORD dwPartyID = pCharMaster->m_dwPartyID;

	PGLCHARAG pCharRequestor = GetChar ( dwGaeaID );
	if ( !pCharRequestor )						return FALSE;

	if ( pCharRequestor->m_dwPartyID!=PARTY_NULL )
		return FALSE;

	if (pCharRequestor)
	{
		GLAGLandMan* pLandMan = GetByMapID ( pCharRequestor->m_sCurMapID );
		if( pLandMan && pLandMan->IsInstantMap() ) 
		{
			GLMSG::SNET_PARTY_SEARCH_LURE_REQUESTOR_FB NetMsgFB;
			NetMsgFB.dwMasterGaeaID = pNetMsg->dwGaeaID;
			StringCchCopy ( NetMsgFB.m_szName, CHAR_SZNAME, pCharMaster->m_szName );
			NetMsgFB.emAnswer = EMPARTY_LURE_REFUSE;

			SENDTOCLIENT ( pCharRequestor->m_dwClientID, &NetMsgFB );
			return FALSE;
		}
	}

	/*pvp capture the flag, Juver, 2018/02/03 */
	BOOL bCaptureTheFlag = FALSE;
	GLAGLandMan* pLandMan = GetByMapID ( pCharMaster->m_sCurMapID );
	if ( pLandMan )
		bCaptureTheFlag = pLandMan->m_bPVPCaptureTheFlagMap;

	if( pLandMan && pLandMan->IsInstantMap() ) 
	{
		GLMSG::SNET_PARTY_SEARCH_LURE_REQUESTOR_FB NetMsgFB;
		NetMsgFB.dwMasterGaeaID = pNetMsg->dwGaeaID;
		StringCchCopy ( NetMsgFB.m_szName, CHAR_SZNAME, pCharMaster->m_szName );
		NetMsgFB.emAnswer = EMPARTY_LURE_REFUSE;

		SENDTOCLIENT ( pCharRequestor->m_dwClientID, &NetMsgFB );
		return FALSE;
	}

	if ( bCaptureTheFlag && pCharMaster && pCharRequestor )
	{
		if ( pCharMaster->m_wCaptureTheFlagTeam != pCharRequestor->m_wCaptureTheFlagTeam )
		{
			//Master's Info
			GLMSG::SNET_PARTY_SEARCH_LURE_REQUESTOR_FB NetMsgFB;
			NetMsgFB.dwMasterGaeaID = pNetMsg->dwGaeaID;
			NetMsgFB.emAnswer = EMPARTY_LURE_OTHER_TEAM;
			SENDTOCLIENT ( pCharRequestor->m_dwClientID, &NetMsgFB );
			return FALSE;
		}
	}

	//	Note : �ٸ� �п����� ��Ƽ �Ἲ ���� �ɼ��� ���� ��� ������.
	if ( !GLCONST_CHAR::bPARTY_2OTHERSCHOOL && !bCaptureTheFlag )
	{
		if ( pCharRequestor->m_wSchool!=pCharMaster->m_wSchool )
		{
			//Master's Info
			GLMSG::SNET_PARTY_SEARCH_LURE_REQUESTOR_FB NetMsgFB;
			NetMsgFB.dwMasterGaeaID = pNetMsg->dwGaeaID;
			NetMsgFB.emAnswer = EMPARTY_LURE_OTHERSCHOOL;

			SENDTOCLIENT ( pCharRequestor->m_dwClientID, &NetMsgFB );

			return FALSE;
		}
	}

	if ( dwPartyID==PARTY_NULL )
	{
		//ptcheatfix
		pCharMaster->m_mapPartyReq[pCharRequestor->m_dwCharID] = pCharRequestor->m_dwCharID;
		return FALSE;;
	}

	GLPARTY* pParty = m_cPartyMan.GetParty ( dwPartyID );
	if ( !pParty )								return FALSE;
	if ( !pParty->ISMASTER(pNetMsg->dwGaeaID) )			return FALSE;

	if ( pParty->ISFULL() )
	{
		GLMSG::SNET_PARTY_SEARCH_LURE_REQUESTOR_FB NetMsgFB;
		NetMsgFB.dwMasterGaeaID = pNetMsg->dwGaeaID;
		StringCchCopy ( NetMsgFB.m_szName, CHAR_SZNAME, pCharMaster->m_szName );
		NetMsgFB.emAnswer = EMPARTY_LURE_FULL;

		SENDTOCLIENT ( pCharRequestor->m_dwClientID, &NetMsgFB );

		return FALSE;
	}

	//ptcheatfix
	pCharMaster->m_mapPartyReq[pCharRequestor->m_dwCharID] = pCharRequestor->m_dwCharID;

	pParty->PREADDMEMBER ( pCharRequestor->m_dwGaeaID );

	GLMSG::SNET_PARTY_SEARCH_LURE_FB NetMsgLureFB;
	StringCchCopy ( NetMsgLureFB.m_szName, CHAR_SZNAME, pCharRequestor->m_szName ); 
	NetMsgLureFB.dwGaeaID = pCharRequestor->m_dwGaeaID;
	NetMsgLureFB.m_emClass = pCharRequestor->m_emClass;
	NetMsgLureFB.m_wLevel = pCharRequestor->m_wLevel;
	NetMsgLureFB.m_wSchool = pCharRequestor->m_wSchool;
	SENDTOCLIENT ( pCharMaster->m_dwClientID, &NetMsgLureFB );

	return TRUE;
}
BOOL GLAgentServer::MsgPartyLureSearchTarAns ( NET_MSG_GENERIC* nmg, DWORD dwClientID, DWORD dwGaeaID )
{
	GLMSG::SNET_PARTY_SEARCH_LURE_TAR_ANS* pNetMsg = (GLMSG::SNET_PARTY_SEARCH_LURE_TAR_ANS*) nmg;

	PGLCHARAG pCharMaster = GetChar ( dwGaeaID );
	if ( !pCharMaster )	return FALSE;
	
	PGLCHARAG pCharTar = GetChar ( pNetMsg->dwRequestorID );
	if ( !pCharTar ) return FALSE;

	if ( !GLCONST_CHAR::bPARTY_2OTHERSCHOOL && pCharTar->m_wSchool != pCharMaster->m_wSchool )		return FALSE;
	if ( pCharTar->GetPartyID() != PARTY_NULL)  
	{
		GLMSG::SNET_PARTY_SEARCH_LURE_REQUESTOR_FB NetMsgFB;
		NetMsgFB.dwMyGaeaID = pCharTar->m_dwGaeaID;
		StringCchCopy ( NetMsgFB.m_szName, CHAR_SZNAME, pCharTar->m_szName );
		NetMsgFB.emAnswer = EMPARTY_LURE_OTHER;
		SENDTOCLIENT ( pCharMaster->m_dwClientID, &NetMsgFB );

		return FALSE;
	}

	if ( pCharMaster->GetPartyID() == PARTY_NULL )
	{
		GLMSG::SNET_PARTY_SEARCH_LURE_REQUESTOR_FB NetMsgFB;
		NetMsgFB.emAnswer = EMPARTY_LURE_NOT_AVAILABLE;
		SENDTOCLIENT ( pCharMaster->m_dwClientID, &NetMsgFB );

		return FALSE;
	}

	if ( pNetMsg->dwRequestorID == pCharTar->m_dwGaeaID )
	{
		GLPARTY* pParty = m_cPartyMan.GetParty ( pCharMaster->GetPartyID() );
		if ( !pParty )									return FALSE;
		if ( pParty->ISFULL() )							return FALSE;

		pParty->PREDELMEMBER ( pCharTar->m_dwGaeaID );

		if ( !pCharTar )					return FALSE;
		if ( pCharTar->GetPartyID() != PARTY_NULL )		return FALSE;

		/*pvp capture the flag, Juver, 2018/02/03 */
		BOOL bCaptureTheFlag = FALSE;
		GLAGLandMan* pLandMan = GetByMapID ( pCharTar->m_sCurMapID );

		if( pLandMan && pLandMan->IsInstantMap() ) return FALSE;

		if ( pLandMan )
			bCaptureTheFlag = pLandMan->m_bPVPCaptureTheFlagMap;

		if ( bCaptureTheFlag && pCharMaster && pCharTar )
		{
			if ( pCharMaster->m_wCaptureTheFlagTeam != pCharTar->m_wCaptureTheFlagTeam )
			{
				//Master's Info
				GLMSG::SNET_PARTY_SEARCH_LURE_REQUESTOR_FB NetMsgFB;
				NetMsgFB.emAnswer = EMPARTY_LURE_OTHER_TEAM;
				SENDTOCLIENT ( pCharMaster->m_dwClientID, &NetMsgFB );
				return FALSE;
			}
		}

		//	Note : �ٸ� �п����� ��Ƽ �Ἲ ���� �ɼ��� ���� ��� ������.
		if ( !GLCONST_CHAR::bPARTY_2OTHERSCHOOL && !bCaptureTheFlag )
		{
			if ( pCharTar->m_wSchool!=pCharMaster->m_wSchool )
			{
				//Master's Info
				GLMSG::SNET_PARTY_SEARCH_LURE_REQUESTOR_FB NetMsgFB;
				NetMsgFB.emAnswer = EMPARTY_LURE_OTHERSCHOOL;
				SENDTOCLIENT ( pCharMaster->m_dwClientID, &NetMsgFB );

				return FALSE;
			}
		}

		if ( pNetMsg->emAnswer == EMPARTY_LURE_OK )
		{
			if ( !pCharTar ) return FALSE;
			if ( pCharTar->GetPartyID()!=PARTY_NULL )	return FALSE;
			if ( !pCharMaster ) return FALSE;

			GLPARTY* pParty = m_cPartyMan.GetParty ( pCharMaster->GetPartyID() );
			if ( pParty )
			{
				//ptcheatfix
				GLCharAG::MAPPARTY_REQ_ITER iterParty = pCharMaster->m_mapPartyReq.find( pCharTar->m_dwCharID );
				if ( iterParty == pCharMaster->m_mapPartyReq.end() )	
				{
					if ( m_pConsoleMsg )
						m_pConsoleMsg->Write( LOG_TEXT_CONSOLE, "Party Attempt Fail Character Not Invited :%d~%s", pCharTar->m_dwCharID, pCharTar->m_szName );

					return FALSE;
				}

				//	Note : ��Ƽ �������� �߰�.
				//
				pCharTar->SetPartyID ( pCharMaster->GetPartyID() );
				pParty->ADDMEMBER ( pCharTar->m_dwGaeaID );

				//	Note : �ʵ� ������ ��Ƽ���� �߰����� �˸�.
				//
				GLMSG::SNET_PARTY_ADD NetPartyAdd;
				NetPartyAdd.dwPartyID = pCharMaster->GetPartyID();
				NetPartyAdd.sPartyInfo = GLPARTY_FNET(pCharTar->m_dwGaeaID,pCharTar->m_szName,pCharTar->m_emClass,pCharTar->m_sCurMapID,pCharTar->m_wLevel);

				SENDTOALLCHANNEL ( &NetPartyAdd );
			}
			
		}

		//ptcheatfix
		GLCharAG::MAPPARTY_REQ_ITER iterParty = pCharMaster->m_mapPartyReq.find( pCharTar->m_dwCharID );
		if ( iterParty != pCharMaster->m_mapPartyReq.end() )
			pCharMaster->m_mapPartyReq.erase( iterParty );

		GLMSG::SNET_PARTY_SEARCH_LURE_REQUESTOR_FB NetMsgFB;
		StringCchCopy ( NetMsgFB.m_szName, CHAR_SZNAME, pCharMaster->m_szName );
		NetMsgFB.dwMasterGaeaID = pCharMaster->m_dwGaeaID;
		NetMsgFB.emAnswer = pNetMsg->emAnswer;
		SENDTOCLIENT ( pCharTar->m_dwClientID, &NetMsgFB );
	}

	return TRUE;
}
//////////////////////////////////////////////
BOOL GLAgentServer::MsgPartyLure ( NET_MSG_GENERIC* nmg, DWORD dwClientID, DWORD dwGaeaID )
{
	GLMSG::SNET_PARTY_LURE* pNetMsg = (GLMSG::SNET_PARTY_LURE*) nmg;
	
	PGLCHARAG pCharMaster = GetChar ( dwGaeaID );
	if ( !pCharMaster )							return FALSE;
	DWORD dwPartyID = pCharMaster->m_dwPartyID;

	PGLCHARAG pCharTar = GetChar ( pNetMsg->dwGaeaID );
	if ( !pCharTar )							return FALSE;

	if ( !pNetMsg->sOption.VALID_OPT() )
	{
		GLMSG::SNET_PARTY_LURE_FB NetMsgFB;
		NetMsgFB.dwGaeaID = dwGaeaID;
		NetMsgFB.emAnswer = EMPARTY_LURE_OPT;

		SENDTOCLIENT ( pCharMaster->m_dwClientID, &NetMsgFB );

		return FALSE;
	}

	//	Note : ����� �̹� ��Ƽ�� ���ԵǾ� ����.
	//
	if ( pCharTar->m_dwPartyID!=PARTY_NULL )
	{
		GLMSG::SNET_PARTY_LURE_FB NetMsgFB;
		NetMsgFB.dwGaeaID = dwGaeaID;
		NetMsgFB.emAnswer = EMPARTY_LURE_OTHER;

		SENDTOCLIENT ( pCharMaster->m_dwClientID, &NetMsgFB );

		return FALSE;
	}

	GLClubMan& cClubMan = GLAgentServer::GetInstance().GetClubMan();

	GLCLUB *pCLUB = cClubMan.GetClub ( pCharTar->m_dwGuild );
	GLCLUB *pCLUB_M = cClubMan.GetClub ( pCharMaster->m_dwGuild );

	if ( pCLUB )
	{
		bool bClubBattle = false;
		// ��Ƽ�� ������� ( �ڽŸ� üũ ) 				
		if ( dwPartyID==PARTY_NULL )
		{
			if ( pCLUB->IsBattle( pCharMaster->m_dwGuild ) ) bClubBattle = true;
			if ( pCLUB_M && pCLUB->IsBattleAlliance( pCLUB_M->m_dwAlliance ) ) bClubBattle = true;
		}
		//	������� ��� ����� üũ
		else
		{		
			GLPARTY* pParty = m_cPartyMan.GetParty ( dwPartyID );
			
			if( pParty && pParty->ISVAILD() )
			{
				GLPARTY::MEMBER_ITER iter = pParty->m_cMEMBER.begin();
				GLPARTY::MEMBER_ITER iter_end = pParty->m_cMEMBER.end();
				PGLCHARAG pMemChar = NULL;

				for ( ; iter!=iter_end; ++iter )
				{
					pMemChar = GLAgentServer::GetInstance().GetChar ( (*iter) );
					if ( !pMemChar ) continue;
			
					if ( pCLUB->IsBattle(pMemChar->m_dwGuild) )
					{
						bClubBattle = true;
						break;
					}
					
					GLCLUB* pClub_Mem = cClubMan.GetClub( pMemChar->m_dwGuild );

					if( pClub_Mem && pCLUB->IsBattleAlliance( pClub_Mem->m_dwAlliance ))
					{
						bClubBattle = true;
						break;
					}
				}
			}
		}	

		if ( bClubBattle ) 
		{
			GLMSG::SNET_PARTY_LURE_FB NetMsgFB;
			NetMsgFB.dwGaeaID = dwGaeaID;
			NetMsgFB.emAnswer = EMPARTY_LURE_CLUBBATTLE;

			SENDTOCLIENT ( pCharMaster->m_dwClientID, &NetMsgFB );

			return FALSE;
		}
	}

	/*pvp capture the flag, Juver, 2018/02/03 */
	BOOL bCaptureTheFlag = FALSE;
	GLAGLandMan* pLandMan = GetByMapID ( pCharMaster->m_sCurMapID );
	if ( pLandMan )
		bCaptureTheFlag = pLandMan->m_bPVPCaptureTheFlagMap;

	if ( bCaptureTheFlag && pCharMaster && pCharTar )
	{
		if ( pCharMaster->m_wCaptureTheFlagTeam != pCharTar->m_wCaptureTheFlagTeam )
		{
			GLMSG::SNET_PARTY_LURE_FB NetMsgFB;
			NetMsgFB.dwGaeaID = dwGaeaID;
			NetMsgFB.emAnswer = EMPARTY_LURE_OTHER_TEAM;
			SENDTOCLIENT ( pCharMaster->m_dwClientID, &NetMsgFB );
			return FALSE;
		}
	}

	//	Note : �ٸ� �п����� ��Ƽ �Ἲ ���� �ɼ��� ���� ��� ������.
	if ( !GLCONST_CHAR::bPARTY_2OTHERSCHOOL && !bCaptureTheFlag )
	{
		if ( pCharTar->m_wSchool!=pCharMaster->m_wSchool )
		{
			GLMSG::SNET_PARTY_LURE_FB NetMsgFB;
			NetMsgFB.dwGaeaID = dwGaeaID;
			NetMsgFB.emAnswer = EMPARTY_LURE_OTHERSCHOOL;

			SENDTOCLIENT ( pCharMaster->m_dwClientID, &NetMsgFB );

			return FALSE;
		}
	}

	//	Note : ���� �ڽ��� ��Ƽ�� ����� ���� �ʾ��� ���. ��󿡰� ��Ƽ ���� ��û.
	//
	if ( dwPartyID==PARTY_NULL )
	{
		pCharMaster->m_sReqPartyOpt = pNetMsg->sOption;

		GLMSG::SNET_PARTY_LURE_TAR NetMsgLureTar;
		NetMsgLureTar.dwMasterID = dwGaeaID;
		NetMsgLureTar.dwPartyID = PARTY_NULL;
		NetMsgLureTar.sOption = pCharMaster->m_sReqPartyOpt;

		SENDTOCLIENT ( pCharTar->m_dwClientID, &NetMsgLureTar );

		//ptcheatfix
		pCharMaster->m_mapPartyReq[pCharTar->m_dwCharID] = pCharTar->m_dwCharID;

		return TRUE;
	}

	GLPARTY* pParty = m_cPartyMan.GetParty ( dwPartyID );
	if ( !pParty )								return FALSE;
	if ( !pParty->ISMASTER(dwGaeaID) )			return FALSE;

	if ( pParty->ISFULL() )
	{
		GLMSG::SNET_PARTY_LURE_FB NetMsgFB;
		NetMsgFB.dwGaeaID = dwGaeaID;
		NetMsgFB.emAnswer = EMPARTY_LURE_FULL;

		SENDTOCLIENT ( pCharMaster->m_dwClientID, &NetMsgFB );

		return FALSE;
	}

	//ptcheatfix
	pCharMaster->m_mapPartyReq[pCharTar->m_dwCharID] = pCharTar->m_dwCharID;

	//	Note : ����ڸ� ���� ��� �����.
	//
	pParty->PREADDMEMBER ( pCharTar->m_dwGaeaID );
    
	//	Note : ��󿡰� ��Ƽ ���� ��û.
	//
	GLMSG::SNET_PARTY_LURE_TAR NetMsgLureTar;
	NetMsgLureTar.dwMasterID = dwGaeaID;
	NetMsgLureTar.dwPartyID = dwPartyID;
	NetMsgLureTar.sOption = pCharMaster->m_sReqPartyOpt;

	SENDTOCLIENT ( pCharTar->m_dwClientID, &NetMsgLureTar );

#if defined(_RELEASED) || defined(TW_PARAM) || defined(TH_PARAM) || defined(HK_PARAM) // ***Tracing Log print
	if( pCharMaster->m_bTracingUser )
	{
		CDebugSet::ToTracingFile( pCharMaster->m_szUserName, "Party Request, [%s][%s], Target Char: [%s][%s]",
								  pCharMaster->m_szUserName, pCharMaster->m_szName, pCharTar->m_szUserName, pCharTar->m_szName );
	}
#endif

	return TRUE;
}

BOOL GLAgentServer::MsgPartyLureTarAns ( NET_MSG_GENERIC* nmg, DWORD dwClientID, DWORD dwGaeaID )
{
	GLMSG::SNET_PARTY_LURE_TAR_ANS* pNetMsg = (GLMSG::SNET_PARTY_LURE_TAR_ANS*) nmg;

	PGLCHARAG pCharMaster = GetChar ( pNetMsg->dwMasterID );
	if ( !pCharMaster )											return FALSE;
	
	// ��Ƽ�� ���ʷ� �����ɶ�
	if ( pNetMsg->dwPartyID == PARTY_NULL && pCharMaster->GetPartyID() == PARTY_NULL )
	{
		PGLCHARAG pCharTar = GetChar ( dwGaeaID );
		if ( !pCharTar )										return FALSE;
		if ( pCharTar->GetPartyID()!=PARTY_NULL )				return FALSE;

		if ( pNetMsg->emAnswer != EMPARTY_LURE_OK )
		{
			if ( pCharMaster->m_sReqPartyOpt!=pNetMsg->sOption )
			{
				GLMSG::SNET_PARTY_LURE_FB NetMsgFB;
				NetMsgFB.dwGaeaID = dwGaeaID;
				NetMsgFB.emAnswer = EMPARTY_LURE_OPT;

				SENDTOCLIENT ( pCharMaster->GetPartyID(), &NetMsgFB );
				return FALSE;
			}

			GLMSG::SNET_PARTY_LURE_FB NetMsgFB;
			NetMsgFB.dwGaeaID = dwGaeaID;
			NetMsgFB.emAnswer = pNetMsg->emAnswer;

			SENDTOCLIENT ( pCharMaster->m_dwClientID, &NetMsgFB );

			//ptcheatfix
			GLCharAG::MAPPARTY_REQ_ITER iterParty = pCharMaster->m_mapPartyReq.find( pCharTar->m_dwCharID );
			if ( iterParty != pCharMaster->m_mapPartyReq.end() )
				pCharMaster->m_mapPartyReq.erase( iterParty );

			return FALSE;
		}

		//ptcheatfix
		GLCharAG::MAPPARTY_REQ_ITER iterParty = pCharMaster->m_mapPartyReq.find( pCharTar->m_dwCharID );
		if ( iterParty == pCharMaster->m_mapPartyReq.end() )	
		{
			if ( m_pConsoleMsg )
				m_pConsoleMsg->Write( LOG_TEXT_CONSOLE, "Party Attempt Fail Character Not Invited :%d~%s", pCharTar->m_dwCharID, pCharTar->m_szName );
			return FALSE;
		}else	pCharMaster->m_mapPartyReq.erase( iterParty );

		//	Note : ��Ƽ ����.
		//
		GLPARTY* pParty = m_cPartyMan.NewParty ( pNetMsg->dwMasterID );
		if ( !pParty )										return FALSE;

		//	Note : ��Ƽ �ɼ� ����.
		//
		pParty->m_sOPTION = pNetMsg->sOption;

		//	Note : ��Ƽ �������� �߰�. ( ù���� ������ )
		//
		pCharTar->SetPartyID ( pParty->m_dwPARTYID );
		pParty->ADDMEMBER ( dwGaeaID );

		//	Note : ��Ƽ ������ �ʵ忡 �˸�. ( �ʵ� ������ ��Ƽ ������ ������ ������ ��Ƽ�� �����Ѵ�. )
		//
		GLMSG::SNET_PARTY_FNEW NetPartyInfo;
		NetPartyInfo.SETINFO ( pParty->m_dwPARTYID, pParty->m_dwMASTER );
		NetPartyInfo.sOption = pParty->m_sOPTION;

		GLPARTY::MEMBER_ITER iter = pParty->m_cMEMBER.begin();
		GLPARTY::MEMBER_ITER iter_end = pParty->m_cMEMBER.end();

		for ( ; iter!=iter_end; ++iter )
		{
			PGLCHARAG pCharMem = GetChar ( (*iter) );
			NetPartyInfo.ADDMEMBER ( GLPARTY_FNET(pCharMem->m_dwGaeaID,pCharMem->m_szName,pCharMem->m_emClass,pCharMem->m_sCurMapID,pCharMem->m_wLevel) );
		}

		SENDTOALLCHANNEL ( &NetPartyInfo );

#if defined(_RELEASED) || defined(TW_PARAM) || defined(TH_PARAM) || defined(HK_PARAM) // ***Tracing Log print
		if( pCharTar->m_bTracingUser )
		{
			CDebugSet::ToTracingFile( pCharTar->m_szUserName, "Create Party Answer OK, [%s][%s], Master Char: [%s][%s]",
					 				  pCharTar->m_szUserName, pCharTar->m_szName, pCharMaster->m_szUserName, pCharMaster->m_szName );
		}
#endif

		return TRUE;
	}
	// ��Ƽ���� �߰��Ҷ�
	else if ( pNetMsg->dwMasterID == pCharMaster->m_dwGaeaID )
	{
		GLPARTY* pParty = m_cPartyMan.GetParty ( pCharMaster->GetPartyID() );
		if ( !pParty )									return FALSE;
		if ( pParty->ISFULL() )							return FALSE;

		// ��Ƽ�� �Ἲ���� ���� ��Ȳ������ ���������� �߰� �Ҽ� ����
		// ��찡 �߻��� �� �����Ƿ� ���⼭ �Ʒ� �ڵ带 ó������ �ʴ´�!
		// if ( !pParty->ISPREMEMBER ( dwGaeaID ) )		return FALSE;

		//	Note : ����ڸ� ���� ��󿡼� ������.
		//
		pParty->PREDELMEMBER ( dwGaeaID );

		PGLCHARAG pCharTar = GetChar ( dwGaeaID );
		if ( !pCharTar )							return FALSE;

		if ( pNetMsg->emAnswer == EMPARTY_LURE_OK )
		{
			if ( pCharTar->GetPartyID()!=PARTY_NULL )	return FALSE;

			//ptcheatfix
			GLCharAG::MAPPARTY_REQ_ITER iterParty = pCharMaster->m_mapPartyReq.find( pCharTar->m_dwCharID );
			if ( iterParty == pCharMaster->m_mapPartyReq.end() )	
			{
				if ( m_pConsoleMsg )
					m_pConsoleMsg->Write( LOG_TEXT_CONSOLE, "Party Attempt Fail Character Not Invited :%d~%s", pCharTar->m_dwCharID, pCharTar->m_szName );

				return FALSE;
			}

			//	Note : ��Ƽ �������� �߰�.
			//
			pCharTar->SetPartyID ( pCharMaster->GetPartyID() );
			pParty->ADDMEMBER ( dwGaeaID );

			//	Note : �ʵ� ������ ��Ƽ���� �߰����� �˸�.
			//
			GLMSG::SNET_PARTY_ADD NetPartyAdd;
			NetPartyAdd.dwPartyID = pCharMaster->GetPartyID();
			NetPartyAdd.sPartyInfo = GLPARTY_FNET(pCharTar->m_dwGaeaID,pCharTar->m_szName,pCharTar->m_emClass,pCharTar->m_sCurMapID,pCharTar->m_wLevel);

			SENDTOALLCHANNEL ( &NetPartyAdd );

#if defined(_RELEASED) || defined(TW_PARAM) || defined(TH_PARAM) || defined(HK_PARAM) // ***Tracing Log print
			if( pCharTar->m_bTracingUser )
			{
				CDebugSet::ToTracingFile( pCharTar->m_szUserName, "Add Party Answer OK, [%s][%s], Master Char: [%s][%s]",
					pCharTar->m_szUserName, pCharTar->m_szName, pCharMaster->m_szUserName, pCharMaster->m_szName );
			}
#endif
		}

		//ptcheatfix
		GLCharAG::MAPPARTY_REQ_ITER iterParty = pCharMaster->m_mapPartyReq.find( pCharTar->m_dwCharID );
		if ( iterParty != pCharMaster->m_mapPartyReq.end() )
			pCharMaster->m_mapPartyReq.erase( iterParty );

		//	Note : ��Ƽ ���� ��û ������ master���� �˸�.
		//
		GLMSG::SNET_PARTY_LURE_FB NetMsgFB;
		NetMsgFB.dwGaeaID = dwGaeaID;
		NetMsgFB.emAnswer = pNetMsg->emAnswer;

		SENDTOCLIENT ( pCharMaster->m_dwClientID, &NetMsgFB );


	}

	

	return TRUE;
}

BOOL GLAgentServer::MsgPartySecede ( NET_MSG_GENERIC* nmg, DWORD dwClientID, DWORD dwGaeaID )
{
	GLMSG::SNET_PARTY_SECEDE* pNetMsg = (GLMSG::SNET_PARTY_SECEDE*) nmg;

	GLPARTY* pParty = m_cPartyMan.GetParty ( pNetMsg->dwPartyID );
	if ( !pParty )									return FALSE;
	if ( !pParty->ISMEMBER(pNetMsg->dwGaeaID) )		return FALSE;

	//	Note : �ڽ� �̿��� ����� Ż��� ���� ��Ƽ���� ������ �־�� ����.
	//
	if ( ( pNetMsg->dwGaeaID != dwGaeaID ) && !pParty->ISMASTER(dwGaeaID) )		return FALSE;

	PGLCHARAG pCharTar = GetChar ( pNetMsg->dwGaeaID );
	if ( !pCharTar )						return FALSE;

	//	Note : ��Ƽ���� Ż�� ���� ��Ƽ���鿡�� �˸�.
	//
	GLMSG::SNET_PARTY_DEL NetMsgDel;
	NetMsgDel.dwPartyID = pNetMsg->dwPartyID;
	NetMsgDel.dwDelMember = pNetMsg->dwGaeaID;

	SENDTOPARTY ( pNetMsg->dwPartyID, (NET_MSG_GENERIC*) &NetMsgDel );

	//	Note : ��Ƽ���� Ż�� ���� �ʵ� ������ �˸�.
	//
	SENDTOALLCHANNEL ( &NetMsgDel );

	//	Note : ��Ƽ Ż�� ó��.
	//
	pCharTar->ReSetPartyID ();
	pParty->DELMEMBER ( pNetMsg->dwGaeaID );

	return TRUE;
}

BOOL GLAgentServer::MsgPartyAuthority( NET_MSG_GENERIC* nmg, DWORD dwClientID, DWORD dwGaeaID )
{
	GLMSG::SNET_PARTY_AUTHORITY* pNetMsg = ( GLMSG::SNET_PARTY_AUTHORITY* ) nmg;

	GLPARTY* pParty = m_cPartyMan.GetParty ( pNetMsg->dwPartyID );
	if ( !pParty )										return FALSE;
	if ( !pParty->ISMEMBER( pNetMsg->dwGaeaID ) )		return FALSE;

	if ( ( pNetMsg->dwGaeaID != dwGaeaID ) && !pParty->ISMASTER( dwGaeaID ) )		return FALSE;

	PGLCHARAG pCharTar = GetChar ( pNetMsg->dwGaeaID );
	if ( !pCharTar )						return FALSE;

	//	Note : ��Ƽ���� �ٲ� ���� ��Ƽ���鿡�� �˸�.
	//
	GLMSG::SNET_PARTY_AUTHORITY NetMsgAuth;
	NetMsgAuth.dwPartyID = pNetMsg->dwPartyID;
	NetMsgAuth.dwGaeaID = pNetMsg->dwGaeaID;

	SENDTOPARTY ( pNetMsg->dwPartyID, ( NET_MSG_GENERIC* ) &NetMsgAuth );

	//	Note : ��Ƽ���� �ٲ� ������ �ʵ� ������ �˸�.
	//
	SENDTOALLCHANNEL ( &NetMsgAuth );

	pParty->CHANGEMASTER( pNetMsg->dwGaeaID );

	return TRUE;
}

BOOL GLAgentServer::MsgPartyDissolve ( NET_MSG_GENERIC* nmg, DWORD dwClientID, DWORD dwGaeaID )
{
	GLMSG::SNET_PARTY_DISSOLVE* pNetMsg = (GLMSG::SNET_PARTY_DISSOLVE*) nmg;
	
	GLPARTY* pParty = m_cPartyMan.GetParty ( pNetMsg->dwPartyID );
	if ( !pParty )									return FALSE;
	if ( !pParty->ISMASTER(dwGaeaID) )				return FALSE;
	
	//	Note : ��Ƽ�� ��ü �Ѵ�.
	//
	m_cPartyMan.DelParty ( pNetMsg->dwPartyID );

	return TRUE;
}

BOOL GLAgentServer::MsgReqGateOutFB ( NET_MSG_GENERIC* nmg, DWORD dwClientID, DWORD dwGaeaID )
{
	GLMSG::SNETREQ_GATEOUT_FB *pNetMsg = (GLMSG::SNETREQ_GATEOUT_FB *) nmg;

	//	Note : Ŭ���̾�Ʈ�� �����Ѵ�.
	SENDTOCLIENT ( dwClientID, nmg );

	return TRUE;
}

BOOL GLAgentServer::MsgReqReBirthFB ( NET_MSG_GENERIC* nmg, DWORD dwClientID, DWORD dwGaeaID )
{
	GLMSG::SNETPC_REQ_REBIRTH_FB *pNetMsg = (GLMSG::SNETPC_REQ_REBIRTH_FB *) nmg;

	//	Note : Ŭ���̾�Ʈ�� �����Ѵ�.
	SENDTOCLIENT ( dwClientID, nmg );

	return TRUE;
}

BOOL GLAgentServer::MsgReqCreateInstantMapFB ( NET_MSG_GENERIC* nmg, DWORD dwClientID, DWORD dwGaeaID )
{
	if (!nmg || nmg->dwSize!=sizeof(GLMSG::SNETREQ_CREATE_INSTANT_MAP_FB)) return FALSE;
	GLMSG::SNETREQ_CREATE_INSTANT_MAP_FB *pNetMsg = (GLMSG::SNETREQ_CREATE_INSTANT_MAP_FB *) nmg;
	PGLCHARAG actor=GetChar(dwGaeaID);
	if (!actor || actor->m_dwClientID!=dwClientID) return FALSE;
	if (pNetMsg->emFB==EMCHAR_CREATE_INSTANT_MAP_OK)
	{
		SNATIVEID target=pNetMsg->sInstantMapID;
		GLAGLandMan* room=GetByMapID(target);
		if (!room || !room->IsInstantMap() || room->m_bDungeonClosing ||
			target.wSubID==0 || target==NATIVEID_NULL() ||
			pNetMsg->sBaseMapID!=SNATIVEID(target.wMainID,0) ||
			GetFieldServer(target)!=actor->m_dwCurFieldSvr) return FALSE;
		// Direct dungeon movement suppresses normal recall feedback. Publish the
		// verified SID here so existing party map notifications reach both sides.
		actor->SetCurrentField(actor->m_dwCurFieldSvr,target);
		CDebugSet::ToFileWithTime("_dungeon_rejoin.txt",
			"Instance map synchronized char:%u gaea:%u party:%u map:%u,%u field:%u",
			actor->m_dwCharID,actor->m_dwGaeaID,actor->GetPartyID(),
			target.wMainID,target.wSubID,actor->m_dwCurFieldSvr);
	}

	//	Note : Ŭ���̾�Ʈ�� �����Ѵ�.
	SENDTOCLIENT ( dwClientID, nmg );

	return TRUE;
}



BOOL GLAgentServer::MsgReqConfront ( NET_MSG_GENERIC* nmg, DWORD dwClientID, DWORD dwGaeaID )
{
	GLMSG::SNETPC_REQ_CONFRONT *pNetMsg = (GLMSG::SNETPC_REQ_CONFRONT *) nmg;

	PGLCHARAG pMyChar = GetChar ( dwGaeaID );
	if ( !pMyChar )		return FALSE;

	GLAGLandMan* pLandMan = GetByMapID ( pMyChar->m_sCurMapID );
	if ( !pLandMan )
	{
		//	Note : �Ϲ� ����.
		GLMSG::SNETPC_REQ_CONFRONT_FB NetMsgFB;
		NetMsgFB.emFB = EMCONFRONT_FAIL;
		SENDTOCLIENT ( dwClientID, &NetMsgFB );
		return FALSE;
	}

	if ( pLandMan->m_bGuidBattleMap )
	{
		//	Note : �Ϲ� ����.
		GLMSG::SNETPC_REQ_CONFRONT_FB NetMsgFB;
		NetMsgFB.emFB = EMCONFRONT_FAIL;
		SENDTOCLIENT ( dwClientID, &NetMsgFB );
		return FALSE;
	}

	if ( pLandMan->m_bClubDeathMatchMap )
	{
		//	Note : �Ϲ� ����.
		GLMSG::SNETPC_REQ_CONFRONT_FB NetMsgFB;
		NetMsgFB.emFB = EMCONFRONT_FAIL;
		SENDTOCLIENT ( dwClientID, &NetMsgFB );
		return FALSE;
	}

	/*pvp tyranny, Juver, 2017/08/24 */
	if ( pLandMan->m_bPVPTyrannyMap )
	{
		//	Note : �Ϲ� ����.
		GLMSG::SNETPC_REQ_CONFRONT_FB NetMsgFB;
		NetMsgFB.emFB = EMCONFRONT_FAIL;
		SENDTOCLIENT ( dwClientID, &NetMsgFB );
		return FALSE;
	}

	/*school wars, Juver, 2018/01/19 */
	if ( pLandMan->m_bPVPSchoolWarsMap )
	{
		//	Note : �Ϲ� ����.
		GLMSG::SNETPC_REQ_CONFRONT_FB NetMsgFB;
		NetMsgFB.emFB = EMCONFRONT_FAIL;
		SENDTOCLIENT ( dwClientID, &NetMsgFB );
		return FALSE;
	}

	/*pvp capture the flag, Juver, 2018/01/31 */
	if ( pLandMan->m_bPVPCaptureTheFlagMap )
	{
		//	Note : �Ϲ� ����.
		GLMSG::SNETPC_REQ_CONFRONT_FB NetMsgFB;
		NetMsgFB.emFB = EMCONFRONT_FAIL;
		SENDTOCLIENT ( dwClientID, &NetMsgFB );
		return FALSE;
	}

	/*ufdev emperium 22-07-69*/
	if ( pLandMan->m_bPVPEmperiumMap )
	{
		GLMSG::SNETPC_REQ_CONFRONT_FB NetMsgFB;
		NetMsgFB.emFB = EMCONFRONT_FAIL;
		SENDTOCLIENT ( dwClientID, &NetMsgFB );
		return FALSE;
	}

	PGLCHARAG pTarChar = GetChar ( pNetMsg->dwID );
	if ( !pTarChar )
	{
		//	Note : �Ϲ� ����.
		GLMSG::SNETPC_REQ_CONFRONT_FB NetMsgFB;
		NetMsgFB.emFB = EMCONFRONT_FAIL;
		SENDTOCLIENT ( dwClientID, &NetMsgFB );
		return FALSE;
	}

	if ( !pNetMsg->sOption.VALID_OPT() )
	{
		//	Note : �Ϲ� ����.
		GLMSG::SNETPC_REQ_CONFRONT_FB NetMsgFB;
		NetMsgFB.emFB = EMCONFRONT_OPTION;
		SENDTOCLIENT ( dwClientID, &NetMsgFB );
		return FALSE;
	}

	if ( pLandMan->IsPeaceZone() )
	{
		//	Note : ��ȭ ���������� ��� �Ұ�.
		GLMSG::SNETPC_REQ_CONFRONT_FB NetMsgFB;
		NetMsgFB.emFB = EMCONFRONT_PEACE;
		SENDTOCLIENT ( dwClientID, &NetMsgFB );
		return FALSE;
	}

	DWORD dwMY_PARTYID = pMyChar->GetPartyID();
	if ( PARTY_NULL!=dwMY_PARTYID )
	{
		GLPARTY* pPARTY = m_cPartyMan.GetParty ( dwMY_PARTYID );
		if ( pPARTY && pPARTY->ISMEMBER(pTarChar->m_dwGaeaID) )
		{
			//	Note : ���� ��Ƽ ��� ������ ��� �Ұ�.
			GLMSG::SNETPC_REQ_CONFRONT_FB NetMsgFB;
			NetMsgFB.emFB = EMCONFRONT_PARTY;
			SENDTOCLIENT ( dwClientID, &NetMsgFB );
		}
	}

	const SCONFTING &sMYCONFTING = pMyChar->GETCONFRONTING();
	if ( sMYCONFTING.IsCONFRONTING() )
	{
		//	Note : (�ڽ���) �̹� ��� ���Դϴ�.
		GLMSG::SNETPC_REQ_CONFRONT_FB NetMsgFB;
		NetMsgFB.emFB = EMCONFRONT_ALREADY_ME;
		SENDTOCLIENT ( dwClientID, &NetMsgFB );
		return FALSE;
	}

	const SCONFTING &sTARCONFTING = pTarChar->GETCONFRONTING ();
	if ( sTARCONFTING.IsCONFRONTING() )
	{
		//	Note : (������) �̹� ��� ���Դϴ�.
		GLMSG::SNETPC_REQ_CONFRONT_FB NetMsgFB;
		NetMsgFB.emFB = EMCONFRONT_ALREADY_TAR;
		SENDTOCLIENT ( dwClientID, &NetMsgFB );
		return FALSE;
	}
	
	switch ( pNetMsg->emTYPE )
	{
	case EMCONFT_ONE:
		{
			//	Note : ��� ������ "���" ����� ���� ��� �α׸� ����Ƿ� GaeaID �ϳ��� Ȯ���ϸ� �ߺ� ��� üũ�� ����.
			//
			DWORD dwCHARID = pMyChar->m_dwCharID;
			const SCONFT_LOG* pCONFT = pTarChar->GETCONFRONT_LOG ( dwCHARID );
			if ( pCONFT )
			{
				//	Note : ���� �ð��ȿ� ����Ƚ�� �̻� ��� ����.
				if ( pCONFT->dwCOUNT >= GLCONST_CHAR::dwCONFRONT_MAX )
				{
					GLMSG::SNETPC_REQ_CONFRONT_FB NetMsgFB;
					NetMsgFB.emFB = EMCONFRONT_MAX;
					NetMsgFB.fTIME = GLCONST_CHAR::fCONFRONT_RESET - pCONFT->fTIMER;	//	��� ���ɿ� �����ð� : <���Ӵ�ù���>���½ð� - ����ð�.
					SENDTOCLIENT ( dwClientID, &NetMsgFB );
					return FALSE;
				}

				//	Note : ���� ����� �����ð� ��� ������ ��� ����.
				if ( pCONFT->fTIMER < GLCONST_CHAR::fCONFRONT_ELAP )
				{
					GLMSG::SNETPC_REQ_CONFRONT_FB NetMsgFB;
					NetMsgFB.emFB = EMCONFRONT_ELAP;
					NetMsgFB.fTIME = GLCONST_CHAR::fCONFRONT_ELAP - pCONFT->fTIMER;	//	��� ���ɿ� �����ð� : <���Ӵ�ù���>���½ð� - ����ð�.
					SENDTOCLIENT ( dwClientID, &NetMsgFB );
					return FALSE;
				}
			}

			//	Note : ��� ��û�� ���� ����.
			//
			pMyChar->m_sREQCONFTING.RESET();
			pMyChar->m_sREQCONFTING.emTYPE = EMCONFT_ONE;
			pMyChar->m_sREQCONFTING.dwTAR_ID = pTarChar->m_dwGaeaID;
			pMyChar->m_sREQCONFTING.sOption = pNetMsg->sOption;

			//	Note : ��� (���濡��) ��û.
			//
			GLMSG::SNETPC_REQ_CONFRONT_TAR NetMsgTAR;
			NetMsgTAR.dwID = dwGaeaID;	// �ڽ��� ID.
			NetMsgTAR.sOption = pNetMsg->sOption;
			SENDTOCLIENT ( pTarChar->m_dwClientID, &NetMsgTAR );


#if defined(_RELEASED) || defined(TW_PARAM) || defined(TH_PARAM) || defined(HK_PARAM) // ***Tracing Log print
			if( pMyChar->m_bTracingUser )
			{
				CDebugSet::ToTracingFile( pMyChar->m_szUserName, "Confront1 Request, [%s][%s], Target Char: [%s][%s]",
										  pMyChar->m_szUserName, pMyChar->m_szName, pTarChar->m_szUserName, pTarChar->m_szName );
			}
#endif
		}
		break;

	case EMCONFT_PARTY:
		{
			DWORD dwMyPartyID = pMyChar->GetPartyID();
			DWORD dwTarPartyID = pTarChar->GetPartyID();
		
			if ( dwMyPartyID==GAEAID_NULL )
			{
				//	Note : (�ڽ���) ��Ƽ�� �Ἲ���� �ʾҽ��ϴ�.
				GLMSG::SNETPC_REQ_CONFRONT_FB NetMsgFB;
				NetMsgFB.emFB = EMCONFRONT_MENOTPARTY;
				SENDTOCLIENT ( dwClientID, &NetMsgFB );
				return FALSE;
			}

			GLPARTY *pMyParty = m_cPartyMan.GetParty(dwMyPartyID);
			if ( NULL==pMyParty )
			{
				//	Note : (�ڽ���) ��Ƽ�� �Ἲ���� �ʾҽ��ϴ�.
				GLMSG::SNETPC_REQ_CONFRONT_FB NetMsgFB;
				NetMsgFB.emFB = EMCONFRONT_MENOTPARTY;
				SENDTOCLIENT ( dwClientID, &NetMsgFB );
				return FALSE;
			}

			if ( FALSE==pMyParty->ISMASTER(pMyChar->m_dwGaeaID) )
			{
				//	Note : (�ڽ���) ��Ƽ �����Ͱ� �ƴմϴ�.
				GLMSG::SNETPC_REQ_CONFRONT_FB NetMsgFB;
				NetMsgFB.emFB = EMCONFRONT_MENOTMASTER;
				SENDTOCLIENT ( dwClientID, &NetMsgFB );
				return FALSE;
			}

			if ( dwTarPartyID==GAEAID_NULL )
			{
				//	Note : (������) ��Ƽ�� �Ἲ���� �ʾҽ��ϴ�.
				GLMSG::SNETPC_REQ_CONFRONT_FB NetMsgFB;
				NetMsgFB.emFB = EMCONFRONT_TARMASTER;
				SENDTOCLIENT ( dwClientID, &NetMsgFB );
				return FALSE;
			}

			GLPARTY *pTarParty = m_cPartyMan.GetParty(dwTarPartyID);
			if ( NULL==pTarParty )
			{
				//	Note : (������) ��Ƽ�� �Ἲ���� �ʾҽ��ϴ�.
				GLMSG::SNETPC_REQ_CONFRONT_FB NetMsgFB;
				NetMsgFB.emFB = EMCONFRONT_TARMASTER;
				SENDTOCLIENT ( dwClientID, &NetMsgFB );
				return FALSE;
			}

			if ( FALSE==pTarParty->ISMASTER(pTarChar->m_dwGaeaID) )
			{
				//	Note : (������) ��Ƽ �����Ͱ� �ƴմϴ�.
				GLMSG::SNETPC_REQ_CONFRONT_FB NetMsgFB;
				NetMsgFB.emFB = EMCONFRONT_TARMASTER;
				SENDTOCLIENT ( dwClientID, &NetMsgFB );
				return FALSE;
			}

			//	Note : ��� ��û�� ���� ����.
			//
			pMyChar->m_sREQCONFTING.RESET();
			pMyChar->m_sREQCONFTING.emTYPE = EMCONFT_PARTY;
			pMyChar->m_sREQCONFTING.dwTAR_ID = pTarChar->m_dwGaeaID;
			pMyChar->m_sREQCONFTING.sOption = pNetMsg->sOption;

			//	Note : ��� (���濡��) ��û.
			//
			GLMSG::SNETPC_REQ_CONFRONT_TAR NetMsgTAR;
			NetMsgTAR.emTYPE = EMCONFT_PARTY;
			NetMsgTAR.dwID = dwGaeaID;	// �ڽ��� ID.
			NetMsgTAR.sOption = pNetMsg->sOption;
			SENDTOCLIENT ( pTarChar->m_dwClientID, &NetMsgTAR );

#if defined(_RELEASED) || defined(TW_PARAM) || defined(TH_PARAM) || defined(HK_PARAM) // ***Tracing Log print
			if( pMyChar->m_bTracingUser )
			{
				CDebugSet::ToTracingFile( pMyChar->m_szUserName, "Confront2 Request, [%s][%s], Target Char: [%s][%s]",
										  pMyChar->m_szUserName, pMyChar->m_szName, pTarChar->m_szUserName, pTarChar->m_szName );
			}
#endif
		}
		break;

	case EMCONFT_GUILD:
		{
			DWORD dwMyClubID = pMyChar->m_dwGuild;
			DWORD dwTarClubID = pTarChar->m_dwGuild;

			if ( dwTarClubID==CLUB_NULL )
			{
				//	Note : Ŭ�� �����Ͱ� �ƴմϴ�.
				GLMSG::SNETPC_REQ_CONFRONT_FB NetMsgFB;
				NetMsgFB.emFB = EMCONFRONT_FAIL;
				SENDTOCLIENT ( dwClientID, &NetMsgFB );
				return FALSE;
			}

			GLCLUB *pTarClub = m_cClubMan.GetClub ( dwTarClubID );
			if ( !pTarClub || pTarClub->m_dwMasterID!=pTarChar->m_dwCharID )
			{
				//	Note : Ŭ�� �����Ͱ� �ƴմϴ�.
				GLMSG::SNETPC_REQ_CONFRONT_FB NetMsgFB;
				NetMsgFB.emFB = EMCONFRONT_FAIL;
				SENDTOCLIENT ( dwClientID, &NetMsgFB );
				return FALSE;
			}

			if ( dwMyClubID==CLUB_NULL )
			{
				//	Note : Ŭ�� �����Ͱ� �ƴմϴ�.
				GLMSG::SNETPC_REQ_CONFRONT_FB NetMsgFB;
				NetMsgFB.emFB = EMCONFRONT_FAIL;
				SENDTOCLIENT ( dwClientID, &NetMsgFB );
				return FALSE;
			}

			GLCLUB *pMyClub = m_cClubMan.GetClub ( dwMyClubID );
			if ( !pMyClub || pMyClub->m_dwMasterID!=pMyChar->m_dwCharID )
			{
				//	Note : Ŭ�� �����Ͱ� �ƴմϴ�.
				GLMSG::SNETPC_REQ_CONFRONT_FB NetMsgFB;
				NetMsgFB.emFB = EMCONFRONT_FAIL;
				SENDTOCLIENT ( dwClientID, &NetMsgFB );
				return FALSE;
			}

			//	Note : ��� ��û�� ���� ����.
			//
			pMyChar->m_sREQCONFTING.RESET();
			pMyChar->m_sREQCONFTING.emTYPE = EMCONFT_GUILD;
			pMyChar->m_sREQCONFTING.dwTAR_ID = pTarChar->m_dwGaeaID;
			pMyChar->m_sREQCONFTING.sOption = pNetMsg->sOption;

			//	Note : ��� (���濡��) ��û.
			//
			GLMSG::SNETPC_REQ_CONFRONT_TAR NetMsgTAR;
			NetMsgTAR.emTYPE = EMCONFT_GUILD;
			NetMsgTAR.dwID = dwGaeaID;	// �ڽ��� ID.
			NetMsgTAR.sOption = pNetMsg->sOption;
			SENDTOCLIENT ( pTarChar->m_dwClientID, &NetMsgTAR );

#if defined(_RELEASED) || defined(TW_PARAM) || defined(TH_PARAM) || defined(HK_PARAM) // ***Tracing Log print
			if( pMyChar->m_bTracingUser )
			{
				CDebugSet::ToTracingFile( pMyChar->m_szUserName, "Confront3 Request, [%s][%s], Target Char: [%s][%s]",
										  pMyChar->m_szUserName, pMyChar->m_szName, pTarChar->m_szUserName, pTarChar->m_szName );
			}
#endif
		}
		break;
	};

	return TRUE;
}

BOOL GLAgentServer::MsgAnsConfront ( NET_MSG_GENERIC* nmg, DWORD dwClientID, DWORD dwGaeaID )
{
	GLMSG::SNETPC_REQ_CONFRONT_ANS *pNetMsg = (GLMSG::SNETPC_REQ_CONFRONT_ANS *) nmg;

	// Absolute Non-PK State Check. ��� �ȵ�.
	if ( GLCONST_CHAR::bPKLESS ) return FALSE;

	if ( pNetMsg->emFB == EMCONFRONT_REFUSE )
	{
		PGLCHARAG pReqChar = GetChar ( pNetMsg->dwID );
		if ( !pReqChar )	return FALSE;

		GLMSG::SNETPC_REQ_CONFRONT_FB NetMsgFB;
		NetMsgFB.emTYPE = pNetMsg->emTYPE;
		NetMsgFB.dwID = dwGaeaID;
		NetMsgFB.emFB = EMCONFRONT_REFUSE;

		SENDTOCLIENT ( pReqChar->m_dwClientID, &NetMsgFB );
	}
	else if ( pNetMsg->emFB == EMCONFRONT_AGREE )
	{
		//	��� �⺻ ����.
		const EMCONFT_TYPE emTYPE = pNetMsg->emTYPE;
		const DWORD dwMY_ID = dwGaeaID;
		const DWORD dwREQ_ID = pNetMsg->dwID;
		const SCONFT_OPTION _sOption = pNetMsg->sOption;

		//	��� ���� ID ��.
		const DWORD dwMY_TAR = dwREQ_ID;
		const DWORD dwREQ_TAR = dwMY_ID;

		PGLCHARAG pMyChar = GetChar ( dwMY_ID );
		if ( !pMyChar )		return FALSE;

		PGLCHARAG pReqChar = GetChar ( dwREQ_ID );
		if ( !pReqChar )	return FALSE;

		const SCONFTING& sMY_CONFTING = pMyChar->GETCONFRONTING();
		const SCONFTING& sREQ_CONFTING = pReqChar->GETCONFRONTING();

		if ( sMY_CONFTING.IsCONFRONTING() || sREQ_CONFTING.IsCONFRONTING() )
			return FALSE;

		//	Note : ��� ���� ���Ἲ �˻�.
		//
		if ( emTYPE != pReqChar->m_sREQCONFTING.emTYPE )			return FALSE;
		if ( dwREQ_TAR != pReqChar->m_sREQCONFTING.dwTAR_ID )		return FALSE;
		if ( _sOption != pReqChar->m_sREQCONFTING.sOption )			return FALSE;

#if defined(_RELEASED) || defined(TW_PARAM) || defined(TH_PARAM) || defined(HK_PARAM) // ***Tracing Log print
		if( pMyChar->m_bTracingUser )
		{
			CDebugSet::ToTracingFile( pMyChar->m_szUserName, "Confront Answer OK, [%s][%s], Request Char: [%s][%s]",
									  pMyChar->m_szUserName, pMyChar->m_szName, pReqChar->m_szUserName, pReqChar->m_szName );
		}
#endif

		//	Note : ��� ����.
		//
		switch ( emTYPE )
		{
		case EMCONFT_ONE:
			{
				SCONFT_OPTION sREQOption = _sOption;		//	A ( ��û�� )
				SCONFT_OPTION sMYOption = _sOption;			//	B ( ������ )
				sMYOption.fHP_RATE = _sOption.fTAR_HP_RATE;	//	( ������ ) �� ü�� ������ �ٸ��� ����.

				pMyChar->StartConfront ( emTYPE, dwMY_TAR, sMYOption );
				pReqChar->StartConfront ( emTYPE, dwREQ_TAR, sREQOption );
			}
			break;

		case EMCONFT_PARTY:
			{
				bool bmyparty(false), breqparty(false);
				DWORD dwMyPartyID = pMyChar->GetPartyID();
				DWORD dwReqPartyID = pReqChar->GetPartyID();
			
				if ( dwMyPartyID!=GAEAID_NULL )
				{
					GLPARTY *pMyParty = m_cPartyMan.GetParty(dwMyPartyID);
					if ( pMyParty && pMyParty->ISMASTER(pMyChar->m_dwGaeaID) )
					{
						bmyparty = true;
					}
				}
				
				if ( dwReqPartyID!=GAEAID_NULL )
				{
					GLPARTY *pReqParty = m_cPartyMan.GetParty(dwReqPartyID);
					if ( pReqParty && pReqParty->ISMASTER(pReqChar->m_dwGaeaID) )
					{
						breqparty = true;
					}
				}

				//	Note : ��Ƽ ��ȿ�Ҷ� ��� ���۵�.
				//
				if ( bmyparty && breqparty )
				{
					//	Note : ��ý����� ���� ��� üũ.
					//
					GLMSG::SNETPC_CONFRONTPTY_CHECKMBR2_FLD NetMsgCheck;
					NetMsgCheck.sMapID = pReqChar->m_sCurMapID;
					NetMsgCheck.dwPARTY_A = dwReqPartyID;
					NetMsgCheck.dwPARTY_B = dwMyPartyID;
					NetMsgCheck.sOption = _sOption;

					SENDTOFIELDSVR ( pMyChar->m_nChannel, pMyChar->m_dwCurFieldSvr, &NetMsgCheck );
				}
				else
				{
					//	Note : ��Ƽ�� �ƴϿ��� ��� �Ұ���.
					//
					GLMSG::SNETPC_REQ_CONFRONT_FB NetMsgFB;
					NetMsgFB.emTYPE = emTYPE;
					NetMsgFB.dwID = dwGaeaID;
					NetMsgFB.emFB = EMCONFRONT_FAIL;
					
					SENDTOCLIENT ( pMyChar->m_dwClientID, &NetMsgFB );
					SENDTOCLIENT ( pReqChar->m_dwClientID, &NetMsgFB );
				}
			}
			break;

		case EMCONFT_GUILD:
			{
				bool bmyclub(false), breqclub(false);
				DWORD dwMyClubID = pMyChar->m_dwGuild;
				DWORD dwReqClubID = pReqChar->m_dwGuild;
			
				if ( dwMyClubID!=CLUB_NULL )
				{
					GLCLUB *pCLUB = m_cClubMan.GetClub ( dwMyClubID );
					if ( pCLUB && pCLUB->m_dwMasterID==pMyChar->m_dwCharID )
					{
						bmyclub = true;
					}
				}
				
				if ( dwReqClubID!=GAEAID_NULL )
				{
					GLCLUB *pCLUB = m_cClubMan.GetClub ( dwReqClubID );
					if ( pCLUB && pCLUB->m_dwMasterID==pReqChar->m_dwCharID )
					{
						breqclub = true;
					}
				}

				//	Note : Ŭ�� ��ȿ�Ҷ� ��� ���۵�.
				//
				if ( bmyclub && breqclub )
				{
					//	Note : ��ý����� ���� ��� üũ.
					//
					GLMSG::SNET_CONFRONTCLB_CHECKMBR_FLD NetMsgCheck;
					NetMsgCheck.sMapID = pReqChar->m_sCurMapID;
					NetMsgCheck.dwCLUB_A = dwReqClubID;
					NetMsgCheck.dwCLUB_B = dwMyClubID;
					NetMsgCheck.sOption = _sOption;

					SENDTOFIELDSVR ( pMyChar->m_nChannel, pMyChar->m_dwCurFieldSvr, &NetMsgCheck );
				}
				else
				{
					//	Note : Ŭ���� �ƴϿ��� ��� �Ұ���.
					//
					GLMSG::SNETPC_REQ_CONFRONT_FB NetMsgFB;
					NetMsgFB.emTYPE = emTYPE;
					NetMsgFB.dwID = dwGaeaID;
					NetMsgFB.emFB = EMCONFRONT_FAIL;
					
					SENDTOCLIENT ( pMyChar->m_dwClientID, &NetMsgFB );
					SENDTOCLIENT ( pReqChar->m_dwClientID, &NetMsgFB );
				}
			}
			break;
		};
	}

	return TRUE;
}

BOOL GLAgentServer::MsgConfrontPtyCheckMber ( NET_MSG_GENERIC* nmg )
{
	GLMSG::SNETPC_CONFRONTPTY_CHECKMBR2_AGT *pNetMsg = (GLMSG::SNETPC_CONFRONTPTY_CHECKMBR2_AGT *) nmg;
	
	StartPartyConfront ( pNetMsg->dwPARTY_A, pNetMsg->dwPARTY_B, pNetMsg->sMapID, pNetMsg->sOption,
		pNetMsg->dwPARTY_A_MEMBER, pNetMsg->dwPARTY_B_MEMBER, pNetMsg->vPosition );

	return TRUE;
}

BOOL GLAgentServer::MsgConfrontClbCheckMber ( NET_MSG_GENERIC* nmg )
{
	GLMSG::SNET_CONFRONTCLB_CHECKMBR_AGT *pNetMsg = (GLMSG::SNET_CONFRONTCLB_CHECKMBR_AGT *) nmg;
	
	GLCLUB *pClubA = m_cClubMan.GetClub(pNetMsg->dwCLUB_A);
	GLCLUB *pClubB = m_cClubMan.GetClub(pNetMsg->dwCLUB_B);
	if ( !pClubA || !pClubB )		return FALSE;

	CLUBCONFT_ITER pos, end;

	SCONFT_OPTION sOPT_A = pNetMsg->sOption;
	SCONFT_OPTION sOPT_B = pNetMsg->sOption;

	DWORD i(0);

	//	Note : A �� 'Ŭ�����' �ʱ�ȭ.
	//
	pClubA->CLEARCONFT();

	for ( i=0; i<pNetMsg->dwCLUB_A_NUM; ++i )
	{
		DWORD dwMBR = pNetMsg->dwCLUB_A_MEMBER[i];

		PGLCHARAG pChar = GetCharID ( dwMBR );
		if ( !pChar )									continue;
		if ( pChar->m_sCurMapID != pNetMsg->sMapID )	continue;

		//	Note :Ŭ������ ������� ����.
		//
		pChar->m_sCONFTING.RESET();
		pChar->m_sCONFTING.emTYPE = EMCONFT_GUILD;
		pChar->m_sCONFTING.dwTAR_ID = pNetMsg->dwCLUB_B;
		pChar->m_sCONFTING.sOption = sOPT_A;

		pClubA->ADDCONFT_MEMBER ( dwMBR );
	}

	if ( pClubA->GETCONFT_NUM()==0 )			return FALSE;
	
	//	Note : B �� 'Ŭ�����' �ʱ�ȭ.
	//
	pClubB->CLEARCONFT();

	for ( i=0; i<pNetMsg->dwCLUB_B_NUM; ++i )
	{
		DWORD dwMBR = pNetMsg->dwCLUB_B_MEMBER[i];

		PGLCHARAG pChar = GetCharID ( dwMBR );
		if ( !pChar )									continue;
		if ( pChar->m_sCurMapID != pNetMsg->sMapID )	continue;

		//	Note : Ŭ������ ������� ����.
		//
		pChar->m_sCONFTING.RESET();
		pChar->m_sCONFTING.emTYPE = EMCONFT_GUILD;
		pChar->m_sCONFTING.dwTAR_ID = pNetMsg->dwCLUB_A;
		pChar->m_sCONFTING.sOption = sOPT_B;

		pClubB->ADDCONFT_MEMBER ( dwMBR );
	}

	if ( pClubB->GETCONFT_NUM()==0 )		return FALSE;

	//	Note : Ŭ����� ���� �ʱ�ȭ.
	//
	pClubA->m_conftOPT = sOPT_A;
	pClubA->m_dwconftCLUB = pNetMsg->dwCLUB_B;
	pClubA->m_fconftTIMER = 0.0f;
	pClubA->SETCONFT_MEMBER();

	pClubB->m_conftOPT = sOPT_B;
	pClubB->m_dwconftCLUB = pNetMsg->dwCLUB_A;
	pClubB->m_fconftTIMER = 0.0f;
	pClubB->SETCONFT_MEMBER();

	//	Note : �ʵ忡 ��� �ʱ�ȭ �޽���.
	//		�޽����� ���۵� my, tar school �� ������ �ʴ´�.
	GLMSG::SNETPC_CONFRONTCLB_START2_FLD NetMsgFld;
	NetMsgFld.sMapID = pNetMsg->sMapID;
	NetMsgFld.dwCLUB_A= pNetMsg->dwCLUB_A;
	NetMsgFld.dwCLUB_B= pNetMsg->dwCLUB_B;
	NetMsgFld.sOption = sOPT_A;
	NetMsgFld.vPos = pNetMsg->vPosition;

	pos = pClubA->m_setConftCURRENT.begin();
	end = pClubA->m_setConftCURRENT.end();
	for ( ; pos!=end; ++pos )
	{
		NetMsgFld.dwCLUB_A_MEMBER[NetMsgFld.dwCLUB_A_NUM++] = (*pos);
	}

	pos = pClubB->m_setConftCURRENT.begin();
	end = pClubB->m_setConftCURRENT.end();
	for ( ; pos!=end; ++pos )
	{
		NetMsgFld.dwCLUB_B_MEMBER[NetMsgFld.dwCLUB_B_NUM++] = (*pos);
	}

	SENDTOALLCHANNEL ( &NetMsgFld );

	return TRUE;
}

BOOL GLAgentServer::MsgAnsConfrontFB ( NET_MSG_GENERIC* nmg, DWORD dwClientID, DWORD dwGaeaID )
{
	GLMSG::SNETPC_REQ_CONFRONT_FB *pNetMsg = (GLMSG::SNETPC_REQ_CONFRONT_FB *)nmg;

	switch ( pNetMsg->emTYPE )
	{
	case EMCONFT_ONE:
		{
			PGLCHARAG pCHAR = GetChar(pNetMsg->dwID);
			if ( pCHAR->m_sCONFTING.IsCONFRONTING() )
			{
				PGLCHARAG pTAR = GetChar(pCHAR->m_sCONFTING.dwTAR_ID);
				if ( pTAR )
				{
					pTAR->m_sCONFTING.RESET();

					// Note : Ŭ���̾�Ʈ�� ��� ���� �۽�.
					if( pNetMsg->emFB == EMCONFRONT_FAIL )
						SENDTOCLIENT(pTAR->m_dwClientID,pNetMsg);
				}
			}

			pCHAR->m_sCONFTING.RESET();

			//	Note : Ŭ���̾�Ʈ�� ��� ���� �۽�.
			SENDTOCLIENT(pCHAR->m_dwClientID,pNetMsg);
		}
		break;

	case EMCONFT_PARTY:
		{
			m_cPartyMan.ConfrontFB ( (NET_MSG_GENERIC*) pNetMsg );
		}
		break;

	case EMCONFT_GUILD:
		{
			GLCLUB *pCLUB = m_cClubMan.GetClub ( pNetMsg->dwID );
			if ( pCLUB )
			{
				pCLUB->CLEARCONFT();

				CLUBMEMBERS_ITER pos = pCLUB->m_mapMembers.begin();
				CLUBMEMBERS_ITER end = pCLUB->m_mapMembers.end();
				for ( ; pos!=end; ++pos )
				{
					PGLCHARAG pCHAR = GetCharID((*pos).first);
					if ( !pCHAR )	continue;

					pCHAR->m_sCONFTING.RESET ();

					//	Note : Ŭ���̾�Ʈ�� ��� ���� �۽�.
					//
					GLMSG::SNETPC_REQ_CONFRONT_FB NetMsgFB;
					NetMsgFB.emFB = pNetMsg->emFB;
					SENDTOCLIENT(pCHAR->m_dwClientID,&NetMsgFB);
				}
			}
		}
		break;
	};

	return TRUE;
}

BOOL GLAgentServer::MsgConfrontEnd2Agt ( NET_MSG_GENERIC* nmg, DWORD dwClientID, DWORD dwGaeaID )
{
	GLMSG::SNETPC_CONFRONT_END2_AGT *pNetMsg = (GLMSG::SNETPC_CONFRONT_END2_AGT *)nmg;
	
	PGLCHARAG pMyChar = GetChar ( dwGaeaID );
	if ( !pMyChar )					return FALSE;

	const SCONFTING &sCONFT = pMyChar->GETCONFRONTING();

	switch ( sCONFT.emTYPE )
	{
	case EMCONFT_ONE:
		{
			DWORD dwTAR_ID = sCONFT.dwTAR_ID;
			pMyChar->ResetConfrontOk ();

			PGLCHARAG pTarChar = GetChar ( dwTAR_ID );
			if ( !pTarChar )		return TRUE;
			pTarChar->ResetConfrontOk ();
		}
		break;

	case EMCONFT_PARTY:
		{
			pMyChar->ResetConfrontOk();

			GLPARTY *pParty = GetParty ( pMyChar->GetPartyID() );
			if ( !pParty )			return FALSE;
				
			pParty->DELCONFT_MEMBER ( pMyChar->m_dwGaeaID );
		}
		break;

	case EMCONFT_GUILD:
		{
			pMyChar->ResetConfrontOk();

			GLCLUB *pCLUB = m_cClubMan.GetClub ( pMyChar->m_dwGuild );
			if ( !pCLUB )			return FALSE;

			pCLUB->DELCONFT_MEMBER ( pMyChar->m_dwCharID );
		}
		break;
	};

	return TRUE;
}

BOOL GLAgentServer::MsgServerCtrlWeather ( NET_MSG_GENERIC* nmg, DWORD dwClientID, DWORD dwGaeaID )
{
	PGLCHARAG pMyChar = GetChar ( dwGaeaID );
	if ( !pMyChar )							return FALSE;
	if ( UserPrivilegeRank(pMyChar->m_dwUserLvl) < USER_GM3 )	return FALSE;

	SENDTOALLCHANNEL ( nmg );

	return TRUE;
}

BOOL GLAgentServer::MsgServerCtrlGenHold ( NET_MSG_GENERIC* nmg, DWORD dwClientID, DWORD dwGaeaID )
{
	PGLCHARAG pMyChar = GetChar ( dwGaeaID );
	if ( !pMyChar )							return FALSE;
	if ( UserPrivilegeRank(pMyChar->m_dwUserLvl) < USER_GM1 )	return FALSE;

	SENDTOALLCHANNEL ( nmg );

	return TRUE;
}

BOOL GLAgentServer::MsgServerCtrlTime ( NET_MSG_GENERIC* nmg, DWORD dwClientID, DWORD dwGaeaID )
{
	PGLCHARAG pMyChar = GetChar ( dwGaeaID );
	if ( !pMyChar )							return FALSE;
	if ( UserPrivilegeRank(pMyChar->m_dwUserLvl) < USER_GM1 )	return FALSE;

	GLMSG::SNETSERVER_CTRL_TIME *pNetMsg = (GLMSG::SNETSERVER_CTRL_TIME *)nmg;
	GLPeriod::GetInstance().SetHour ( pNetMsg->dwTime );

	SENDTOALLCHANNEL ( pNetMsg );

	return TRUE;
}

BOOL GLAgentServer::MsgServerCtrlMonth ( NET_MSG_GENERIC* nmg, DWORD dwClientID, DWORD dwGaeaID )
{
	PGLCHARAG pMyChar = GetChar ( dwGaeaID );
	if ( !pMyChar )							return FALSE;
	if ( UserPrivilegeRank(pMyChar->m_dwUserLvl) < USER_GM1 )	return FALSE;

	GLMSG::SNETSERVER_CTRL_MONTH *pNetMsg = (GLMSG::SNETSERVER_CTRL_MONTH *)nmg;

	//GLPeriod::GetInstance();

	return TRUE;
}

BOOL GLAgentServer::MsgBlockDetected ( NET_MSG_GENERIC* nmg, DWORD dwClientID, DWORD dwGaeaID )
{
	PGLCHARAG pMyChar = GetChar ( dwGaeaID );
	if ( !pMyChar )							return FALSE;

	GLMSG::SNET_BLOCK_DETECTED *pNetMsg = (GLMSG::SNET_BLOCK_DETECTED*) nmg;
	if ( pMyChar->m_dwCharID == pNetMsg->dwCHARID )
	{
		std::string strTIME = CDebugSet::GetCurTime ();
		CDebugSet::ToFile ( "block_detected.txt", "%s	userid= %s (%d), charid= %s (%d), detect=%d, %s",
			strTIME.c_str(),
			pMyChar->m_szUserName,
			pMyChar->m_dwUserID, pMyChar->m_szName, pMyChar->m_dwCharID, pNetMsg->dwDETECTED, pNetMsg->szINFO );

		CLogHackProgram *pDbAction = new CLogHackProgram(
											pMyChar->m_dwUserID,
											pMyChar->m_dwCharID,
											(int) pNetMsg->dwDETECTED,
											pNetMsg->szINFO );
		GLDBMan *pDbMan = GLAgentServer::GetInstance().GetDBMan();
		if ( pDbMan )	pDbMan->AddJob ( pDbAction );
	}

	return TRUE;
}

// *****************************************************
// Desc: �ɸ��� ���� ���� ���� ��û ó��
// *****************************************************
BOOL GLAgentServer::MsgGmKickUser ( NET_MSG_GENERIC* nmg, DWORD dwClientID, DWORD dwGaeaID )
{
	PGLCHARAG pMyChar = GetChar ( dwGaeaID );
	if ( !pMyChar )							return FALSE;
	if ( UserPrivilegeRank(pMyChar->m_dwUserLvl) < USER_MASTER )	return FALSE;

	GLMSG::SNET_GM_KICK_USER *pNetMsg = (GLMSG::SNET_GM_KICK_USER*) nmg;

	if ( pNetMsg->bGaeaID )
	{
		for(int i=0; i < m_dwMaxClient; i++)
		{
			if( i == dwGaeaID ) 
			{
				CDebugSet::ToFileWithTime("_gm_disconnect_all","GM: %s", pMyChar->m_szName );
				continue;
			}
			PGLCHARAG pTarChar = m_PCArray[i];
			if ( pTarChar ){
				GLMSG::SNET_GM_KICK_USER_PROC_FLD NetMsgFld;
				NetMsgFld.dwID = pTarChar->m_dwCharID;
				SENDTOALLCHANNEL ( &NetMsgFld );

				GLMSG::SNET_GM_KICK_USER_PROC NetMsgProc;
				SENDTOCLIENT ( pTarChar->m_dwClientID, &NetMsgProc );
				ReserveDropOutPC ( i );
			}
		}
	}
	else if ( pNetMsg->bName )
	{
		PGLCHARAG pTarChar = GetChar ( pNetMsg->szNAME );
		if ( !pTarChar )	return FALSE;

		GLMSG::SNET_GM_KICK_USER_PROC_FLD NetMsgFld;
		NetMsgFld.dwID = pTarChar->m_dwCharID;
		SENDTOALLCHANNEL ( &NetMsgFld );

		GLMSG::SNET_GM_KICK_USER_PROC NetMsgProc;
		SENDTOCLIENT ( pTarChar->m_dwClientID, &NetMsgProc );

		ReserveDropOutPC ( pTarChar->m_dwGaeaID );

		CDebugSet::ToFileWithTime ( "_gm_cmd.txt", "userid= %s (%d), charid= %s (%d), CMD=Kick Character userid= %s (%d), charid= %s (%d)",
		pMyChar->m_szUserName,pMyChar->m_dwUserID,pMyChar->m_szName,pMyChar->m_dwCharID,pTarChar->m_szUserName,pTarChar->m_dwUserID,pTarChar->m_szName,pTarChar->m_dwCharID);
	}
	else
	{
		PGLCHARAG pTarChar = GetCharID ( pNetMsg->dwID );
		if ( !pTarChar )						return FALSE;

		GLMSG::SNET_GM_KICK_USER_PROC_FLD NetMsgFld;
		NetMsgFld.dwID = pNetMsg->dwID;
		SENDTOALLCHANNEL ( &NetMsgFld );

		GLMSG::SNET_GM_KICK_USER_PROC NetMsgProc;
		SENDTOCLIENT ( pTarChar->m_dwClientID, &NetMsgProc );
		ReserveDropOutPC ( pTarChar->m_dwGaeaID );
		
		CDebugSet::ToFileWithTime ( "_gm_cmd.txt", "userid= %s (%d), charid= %s (%d), CMD=Kick Character userid= %s (%d), charid= %s (%d)",
		pMyChar->m_szUserName,pMyChar->m_dwUserID,pMyChar->m_szName,pMyChar->m_dwCharID,pTarChar->m_szUserName,pTarChar->m_dwUserID,pTarChar->m_szName,pTarChar->m_dwCharID);
	}

	return TRUE;
}

BOOL GLAgentServer::MsgGMMove2Gate ( NET_MSG_GENERIC* nmg, DWORD dwClientID, DWORD dwGaeaID )
{
	PGLCHARAG pCHAR = GetChar ( dwGaeaID );
	if ( !pCHAR )						 return FALSE;
	if ( UserPrivilegeRank(pCHAR->m_dwUserLvl) < USER_GM3 ) return FALSE;

	GLMSG::SNET_GM_MOVE2GATE* pNetMsg = (GLMSG::SNET_GM_MOVE2GATE*) nmg;

	GLMSG::SNET_GM_MOVE2GATE_FLD NetMsgFld;
	NetMsgFld.dwGATE   = pNetMsg->dwGATE;
	NetMsgFld.dwGaeaID = dwGaeaID;
	
	SENDTOALLCHANNEL ( &NetMsgFld );

	return TRUE;
}

// *****************************************************
// Desc: Ư������ Ư����ġ�� �̵� ��û ó��
// *****************************************************
BOOL GLAgentServer::MsgGMMove2Pos ( NET_MSG_GENERIC* nmg, DWORD dwClientID, DWORD dwGaeaID )
{
	PGLCHARAG pCHAR = GetChar ( dwGaeaID );
	if ( !pCHAR )						 return FALSE;
	if ( UserPrivilegeRank(pCHAR->m_dwUserLvl) < USER_GM3 ) return FALSE;

	GLMSG::SNET_GM_MOVE2MAPPOS* pNetMsg = (GLMSG::SNET_GM_MOVE2MAPPOS*) nmg;

	GLMSG::SNET_GM_MOVE2MAPPOS_FLD NetMsgFld;
	NetMsgFld.nidMAP   = pNetMsg->nidMAP;
	NetMsgFld.dwGaeaID = dwGaeaID;
	NetMsgFld.dwPOSX   = pNetMsg->dwPOSX;
	NetMsgFld.dwPOSY   = pNetMsg->dwPOSY;
	
	SENDTOALLCHANNEL ( &NetMsgFld );

	return TRUE;
}

BOOL GLAgentServer::MsgServerGeneralChat ( NET_MSG_GENERIC* nmg )
{
	SENDTOALLCLIENT ( nmg );

	return TRUE;
}

BOOL GLAgentServer::ChatMsgLoudSpeakerAgt ( NET_MSG_GENERIC* nmg, DWORD dwClientID, DWORD dwGaeaID )
{
	GLMSG::SNETPC_CHAT_LOUDSPEAKER_AGT *pNetMsg = (GLMSG::SNETPC_CHAT_LOUDSPEAKER_AGT *) nmg;
	
	PGLCHARAG pChar = GetChar ( dwGaeaID );
	if ( !pChar )							return FALSE;
	if ( pChar->IsCHATBLOCK() )				return FALSE;

	/*dmk14 chat limit*/
	if( pChar->IsPapering() )	return FALSE;
	pChar->m_bChatProc = true;
	pChar->m_wChatCount++;

	NET_CHAT_FB NetMsgFB;
	NetMsgFB.emType = CHAT_TYPE_LOUDSPEAKER;
	NetMsgFB.sItemLink = pNetMsg->sItemLink; /*item link, Juver, 2017/07/31 */
	StringCchCopy ( NetMsgFB.szName, CHAR_SZNAME, pChar->m_szName );
	StringCchCopy ( NetMsgFB.szChatMsg, CHAT_MSG_SIZE, pNetMsg->szMSG );

	if ( pNetMsg->bchannel_all )	SENDTOALLCLIENT ( &NetMsgFB );
	else							SENDTOALLCLIENT ( &NetMsgFB, pChar->m_nChannel );

	return TRUE;
}

BOOL GLAgentServer::MsgClubNew2Agt ( NET_MSG_GENERIC* nmg, DWORD dwClientID, DWORD dwGaeaID )
{
	GLMSG::SNET_CLUB_NEW_2AGT *pNetMsg = (GLMSG::SNET_CLUB_NEW_2AGT *) nmg;

	PGLCHARAG pChar = GetChar ( dwGaeaID );
	if ( !pChar )		return FALSE;

	GLMSG::SNET_CLUB_NEW_FB NetMsgFB;
	NetMsgFB.emFB = EMCLUB_NEW_FB_FAIL;
	StringCchCopy ( NetMsgFB.szClubName, CHAR_SZNAME, pNetMsg->szClubName );

	if ( pChar->m_dwGuild!=CLUB_NULL )
	{
		NetMsgFB.emFB = EMCLUB_NEW_FB_FAIL;
		SENDTOCLIENT ( dwClientID, &NetMsgFB );
		return FALSE;
	}

	GLPARTY *pPARTY = m_cPartyMan.GetParty ( pChar->m_dwPartyID );
	if ( !pPARTY || !pPARTY->ISMASTER(pChar->m_dwGaeaID) )
	{
		NetMsgFB.emFB = EMCLUB_NEW_FB_NOTMASTER;
		SENDTOCLIENT ( dwClientID, &NetMsgFB );
		return FALSE;
	}

	if ( pPARTY->GETNUMBER() < GLCONST_CHAR::dwCLUB_PARTYNUM )
	{
		NetMsgFB.emFB = EMCLUB_NEW_FB_NOTMEMBER;
		SENDTOCLIENT ( dwClientID, &NetMsgFB );
		return S_FALSE;
	}

	GLPARTY::MEMBER_ITER pos = pPARTY->m_cMEMBER.begin();
	GLPARTY::MEMBER_ITER end = pPARTY->m_cMEMBER.end();
	for ( ; pos!=end; ++pos )
	{
		PGLCHARAG pMEMBER = GetChar ( (*pos) );
		if ( !pMEMBER )
		{
			NetMsgFB.emFB = EMCLUB_NEW_FB_NOTEXIST_MEM;
			SENDTOCLIENT ( dwClientID, &NetMsgFB );
			return FALSE;
		}

		if ( pMEMBER->m_dwGuild != CLUB_NULL )
		{
			NetMsgFB.emFB = EMCLUB_NEW_FB_MEM_ALREADY;
			SENDTOCLIENT ( dwClientID, &NetMsgFB );
			return FALSE;
		}
	}

	//	Note : ��û�� Ŭ�� �̸��� �̹� �����.
	//
	DWORD dwOLDGLUB = m_cClubMan.FindClub ( pNetMsg->szClubName );
	if ( dwOLDGLUB!=CLUB_NULL )
	{
		NetMsgFB.emFB = EMCLUB_NEW_FB_NAME;
		SENDTOCLIENT ( dwClientID, &NetMsgFB );
		return FALSE;
	}

	//	Note : DB�� ������ ����.
	//
	CCreateClub *pDbAction = new CCreateClub ( dwClientID, pNetMsg->szClubName, pChar->m_dwCharID );
	m_pDBMan->AddJob ( pDbAction );

	return TRUE;
}

BOOL GLAgentServer::MsgClubNewDb2Agt ( NET_MSG_GENERIC* nmg, DWORD dwClientID, DWORD dwGaeaID )
{
	GLMSG::SNET_CLUB_NEW_DB2AGT *pNetMsg = (GLMSG::SNET_CLUB_NEW_DB2AGT *) nmg;
	if (RanLifeGMGuild::HandleDbCallback(*this,dwClientID,*pNetMsg)) return TRUE;

	PGLCHARAG pChar = GetCharID ( pNetMsg->dwMasterID );
	if ( !pChar )
	{
		//	Note : db�� Ŭ���� ��������� Ŭ�� �����Ͱ� �������� ���� ���� Ŭ���� �����Ѵ�.
		CDeleteClub *pDbAction = new CDeleteClub(pNetMsg->dwClubID,pNetMsg->dwMasterID);
		m_pDBMan->AddJob ( pDbAction );
		return FALSE;
	}

	GLMSG::SNET_CLUB_NEW_FB NetMsgFB;

	if ( pNetMsg->emFB==EMCLUB_NEW_FB_ALREADY )
	{
		NetMsgFB.emFB = EMCLUB_NEW_FB_ALREADY;
		SENDTOCLIENT ( dwClientID, &NetMsgFB );
		return FALSE;
	}

	if ( pNetMsg->emFB==EMCLUB_NEW_FB_NAME )
	{
		NetMsgFB.emFB = EMCLUB_NEW_FB_NAME;
		StringCchCopy ( NetMsgFB.szClubName, CHAR_SZNAME, pNetMsg->szClubName );
		SENDTOCLIENT ( dwClientID, &NetMsgFB );
		return FALSE;
	}

	if ( pNetMsg->emFB==EMCLUB_NEW_FB_FAIL )
	{
		NetMsgFB.emFB = EMCLUB_NEW_FB_FAIL;
		SENDTOCLIENT ( dwClientID, &NetMsgFB );
		return FALSE;
	}

	NetMsgFB.emFB = EMCLUB_NEW_FB_FAIL;
	StringCchCopy ( NetMsgFB.szClubName, CHAR_SZNAME, pNetMsg->szClubName );

	GLPARTY *pPARTY = m_cPartyMan.GetParty ( pChar->m_dwPartyID );
	if ( !pPARTY || !pPARTY->ISMASTER(pChar->m_dwGaeaID) )
	{
		NetMsgFB.emFB = EMCLUB_NEW_FB_NOTMASTER;
		SENDTOCLIENT ( dwClientID, &NetMsgFB );

		CDeleteClub *pDbAction = new CDeleteClub(pNetMsg->dwClubID,pNetMsg->dwMasterID);
		m_pDBMan->AddJob ( pDbAction );

		return FALSE;
	}

	if ( pPARTY->GETNUMBER() < GLCONST_CHAR::dwCLUB_PARTYNUM )
	{
		NetMsgFB.emFB = EMCLUB_NEW_FB_NOTMEMBER;
		SENDTOCLIENT ( dwClientID, &NetMsgFB );

		CDeleteClub *pDbAction = new CDeleteClub(pNetMsg->dwClubID,pNetMsg->dwMasterID);
		m_pDBMan->AddJob ( pDbAction );

		return S_FALSE;
	}

	//	Note : Ŭ�� ����.
	//
	GLCLUB cClubNew;
	cClubNew.m_dwID = pNetMsg->dwClubID;
	StringCchCopy(cClubNew.m_szName,CHAR_SZNAME,pNetMsg->szClubName);
	
	CTime cTIME_CUR = CTime::GetCurrentTime();
	cClubNew.m_tOrganize = cTIME_CUR.GetTime();

	cClubNew.m_dwMasterID = pChar->m_dwCharID;
	StringCchCopy(cClubNew.m_szMasterName,CHAR_SZNAME,pChar->m_szName);

	//	Note : �ɸ��� ��ü�� Ŭ�� ID ����.
	//pChar->m_dwGuild = cClubNew.m_dwID;

	CTime cTIME_DIS(1970,2,1,1,1,1);
	cClubNew.m_tDissolution = cTIME_DIS.GetTime();

	//	Note : ����� ���.
	{
		GLPARTY::MEMBER_ITER pos = pPARTY->m_cMEMBER.begin();
		GLPARTY::MEMBER_ITER end = pPARTY->m_cMEMBER.end();
		for ( ; pos!=end; ++pos )
		{
			PGLCHARAG pMEMBER = GetChar ( (*pos) );
			if ( !pMEMBER )								continue;
			if ( pMEMBER->m_dwGuild != CLUB_NULL )		continue;

			//	Note : �ɸ��� ��ü�� Ŭ�� ID ����.
			pMEMBER->m_dwGuild = cClubNew.m_dwID;

			GLCLUBMEMBER cMEMBER;
			cMEMBER.dwID = pMEMBER->m_dwCharID;
			StringCchCopy ( cMEMBER.m_szName, CHAR_SZNAME, pMEMBER->m_szName );

			cClubNew.m_mapMembers.insert ( std::make_pair(cMEMBER.dwID,cMEMBER) );

			//	Note : DB�� ��� ����.
			//
			if (!RanLifeGMGuild::SuppressDuplicateMemberWrite(pChar->m_dwUserID,cClubNew.m_dwID))
			{
				CAddClubMember *pDbAction = new CAddClubMember ( cClubNew.m_dwID, cMEMBER.dwID );
				m_pDBMan->AddJob ( pDbAction );
			}
		}
	}

	m_cClubMan.AddClub ( cClubNew );

	//	Note : Ŭ�� ���� ����.
	GLMSG::SNET_CLUB_NEW_2FLD NetMsgFLD;
	NetMsgFLD.emFB = EMCLUB_NEW_FB_OK;
	NetMsgFLD.dwCLUBID = cClubNew.m_dwID;
	StringCchCopy ( NetMsgFLD.szClubName, CHAR_SZNAME, cClubNew.m_szName );
	if (!RanLifeGMGuild::SuppressDuplicateFee(pChar->m_dwUserID,cClubNew.m_dwID))
		SENDTOFIELD ( dwClientID, &NetMsgFLD );

	//	Note : ���� ���� ����.
	//
	GLMSG::SNET_CLUB_INFO_2FLD NetMsgInfo;
	NetMsgInfo.dwClubID = cClubNew.m_dwID;
	StringCchCopy ( NetMsgInfo.szClubName, CHAR_SZNAME, cClubNew.m_szName );

	NetMsgInfo.dwMasterID = cClubNew.m_dwMasterID;
	StringCchCopy ( NetMsgInfo.szMasterName, CHAR_SZNAME, cClubNew.m_szMasterName );
	NetMsgInfo.dwCDCertifior = cClubNew.m_dwCDCertifior;

	NetMsgInfo.dwRank = cClubNew.m_dwRank;
	NetMsgInfo.dwMarkVER = cClubNew.m_dwMarkVER;

	NetMsgInfo.tOrganize = cClubNew.m_tOrganize;
	NetMsgInfo.tDissolution = cClubNew.m_tDissolution;

	NetMsgInfo.dwMemberNum = cClubNew.GetNemberNum();
	{
		DWORD i=0;
		CLUBMEMBERS_ITER pos = cClubNew.m_mapMembers.begin();
		CLUBMEMBERS_ITER end = cClubNew.m_mapMembers.end();
		for ( ; pos!=end; ++pos )
		{
			const GLCLUBMEMBER &sCLUBMEMBER = (*pos).second;

			StringCchCopy ( NetMsgInfo.szMemberName[i], CHAR_SZNAME, sCLUBMEMBER.m_szName );
			NetMsgInfo.aMembers[i] = sCLUBMEMBER.dwID;
			++i;

			//	Note : Ŭ�� ���� �α� ���.
			GLITEMLMT::GetInstance().ReqAction
			(
				cClubNew.m_dwMasterID,		//	�����.
				EMLOGACT_CLUB_JOIN_MEMBER,	//	����.
				ID_CHAR, sCLUBMEMBER.dwID,	//	����.
				0,							//	exp
				0,							//	bright
				0,							//	life
				0							//	money
			);
		}
	}
	SENDTOALLCHANNEL ( &NetMsgInfo );

	return TRUE;
}

BOOL GLAgentServer::MsgClubDissolution ( NET_MSG_GENERIC* nmg, DWORD dwClientID, DWORD dwGaeaID )
{
	GLMSG::SNET_CLUB_DISSOLUTION *pNetMsg = (GLMSG::SNET_CLUB_DISSOLUTION *) nmg;

	PGLCHARAG pChar = GetChar ( dwGaeaID );
	if ( !pChar )		return FALSE;

	GLMSG::SNET_CLUB_DISSOLUTION_FB NetMsgFB;

	if ( pChar->m_dwGuild == CLUB_NULL )
	{
		NetMsgFB.emFB = EMCLUB_DIS_FB_FAIL;
		SENDTOCLIENT ( dwClientID, &NetMsgFB );
		return FALSE;
	}

	GLCLUB* pCLUB = m_cClubMan.GetClub ( pChar->m_dwGuild );
	if ( !pCLUB )
	{
		NetMsgFB.emFB = EMCLUB_DIS_FB_FAIL;
		SENDTOCLIENT ( dwClientID, &NetMsgFB );
		return FALSE;
	}

	if ( !pCLUB->IsMaster( pChar->m_dwCharID ) )
	{
		NetMsgFB.emFB = EMCLUB_DIS_FB_FAIL;
		SENDTOCLIENT ( dwClientID, &NetMsgFB );
		return FALSE;
	}

	//	Memo :	���Ϳ� ���ԵǾ� �ִٸ� ���.
	if ( pCLUB->IsAlliance() )
	{
		NetMsgFB.emFB = EMCLUB_DIS_FB_FAIL;
		SENDTOCLIENT ( dwClientID, &NetMsgFB );
		return FALSE;
	}

	if ( pCLUB->GetAllBattleNum() > 0 )
	{
		NetMsgFB.emFB = EMCLUB_DIS_FB_CLUBBATTLE;
		SENDTOCLIENT ( dwClientID, &NetMsgFB );
		return FALSE;
	}

	if ( pNetMsg->bCANCEL )
	{
		if ( !pCLUB->IsRegDissolution() )
		{
			NetMsgFB.emFB = EMCLUB_DIS_FB_FAIL;
			SENDTOCLIENT ( dwClientID, &NetMsgFB );
			return FALSE;
		}

		pCLUB->DoDissolutionCancel ();

		//	Note : DB�� Ŭ�� �ػ� �ð� ����.
		CSetClubDissolutionTime *pDbAction = new CSetClubDissolutionTime(pCLUB->m_dwID,pCLUB->m_tDissolution);
		m_pDBMan->AddJob ( pDbAction );

		//	Note : ��ü ��� to FIELD
		//
		GLMSG::SNET_CLUB_DISSOLUTION_2FLD NetMsgFld;
		NetMsgFld.dwClubID = pCLUB->m_dwID;
		CTime tDisTime(1970,2,1,1,1,1);
		NetMsgFld.tDissolution = tDisTime.GetTime();
		SENDTOALLCHANNEL ( &NetMsgFld );

		//	Note : ��ü ��� FB
		//
		NetMsgFB.emFB = EMCLUB_DIS_FB_CANCEL;
		SENDTOCLIENT ( dwClientID, &NetMsgFB );
	}
	else
	{
		//	Note : ��ü ������ ����.
		CTime tDisTime = CTime::GetCurrentTime();
		CTimeSpan tADD(GLCONST_CHAR::dwCLUB_DISSOLUTION_DAY,0,10,0);
		tDisTime += tADD;

		pCLUB->DoDissolution(tDisTime.GetTime());

		//	Note : DB�� Ŭ�� �ػ� �ð� ����.
		CSetClubDissolutionTime *pDbAction = new CSetClubDissolutionTime(pCLUB->m_dwID,pCLUB->m_tDissolution);
		m_pDBMan->AddJob ( pDbAction );

		//	Note : ��ü FB.
		//
		NetMsgFB.emFB = EMCLUB_DIS_FB_OK;
		NetMsgFB.tDissolution = pCLUB->m_tDissolution;
		SENDTOCLIENT ( dwClientID, &NetMsgFB );

		//	Note : ��ü to FIELD
		//
		GLMSG::SNET_CLUB_DISSOLUTION_2FLD NetMsgFld;
		NetMsgFld.dwClubID = pCLUB->m_dwID;
		NetMsgFld.tDissolution = pCLUB->m_tDissolution;
		SENDTOALLCHANNEL ( &NetMsgFld );
	}

	return TRUE;
}

BOOL GLAgentServer::MsgClubCertified ( NET_MSG_GENERIC* nmg, DWORD dwClientID, DWORD dwGaeaID )
{
	GLMSG::SNET_CLUB_CERTIFIED_AGT *pNetMsg = (GLMSG::SNET_CLUB_CERTIFIED_AGT *) nmg;

	bool bOK = GLGuidanceAgentMan::GetInstance().ChangeGuidClub ( pNetMsg->dwID, pNetMsg->dwCLUBID );
	if ( !bOK )		return FALSE;

	//	Note : �ʵ弭���� �˸�.
	//
	GLMSG::SNET_CLUB_CERTIFIED_FLD NetMsgFld;
	NetMsgFld.dwID = pNetMsg->dwID;
	NetMsgFld.dwCLUBID = pNetMsg->dwCLUBID;
	SENDTOALLCHANNEL ( &NetMsgFld );

	//	Note : Ŭ���̾�ƮƲ���� �˸�.
	//
	std::string strGuidName, strClubName;
	GLGuidance *pGuid = GLGuidanceAgentMan::GetInstance().Find ( pNetMsg->dwID );
	if ( pGuid )	strGuidName = pGuid->m_strName;

	GLCLUB *pCLUB = m_cClubMan.GetClub ( pNetMsg->dwCLUBID );
	if ( pCLUB )	strClubName = pCLUB->m_szName;

	//	Note : Ŭ���̾�Ʈ�� �˸�.
	GLMSG::SNET_EMGUIDCLUB_CERTIFIED NetMsgCertified;
	StringCchCopy ( NetMsgCertified.szMapName, CHAR_SZNAME, strGuidName.c_str() );	
	StringCchCopy ( NetMsgCertified.szGuildName, CHAR_SZNAME, strClubName.c_str() );	
	SENDTOALLCLIENT ( &NetMsgCertified );

	/*CString strTEXT;
	strTEXT.Format ( ID2SERVERTEXT("EMGUIDCLUB_CERTIFIED"), strClubName.c_str(), strGuidName.c_str() );

	GLMSG::SNET_SERVER_GENERALCHAT NetMsg;
	NetMsg.SETTEXT ( strTEXT.GetString() );
	SENDTOALLCLIENT ( &NetMsg );*/

	return TRUE;
}

BOOL GLAgentServer::MsgClubIncomeMoney ( NET_MSG_GENERIC* nmg )
{
	GLMSG::SNET_CLUB_INCOME_MONEY_AGT *pNetMsg = (GLMSG::SNET_CLUB_INCOME_MONEY_AGT *) nmg;

	GLCLUB *pCLUB = m_cClubMan.GetClub ( pNetMsg->dwID );
	if ( !pCLUB )		return FALSE;

	if ( pNetMsg->lnMoney < 0 ) return FALSE;

	//	Note : Ŭ���� ������ �ݿ�.
	pCLUB->m_lnIncomeMoney += LONGLONG ( pNetMsg->lnMoney * GLCONST_CHAR::fEARNING_RATE + 0.1f );

	GLITEMLMT::GetInstance().ReqMoneyExc(	ID_CLUB, pNetMsg->dwID, 
											ID_CLUB, pNetMsg->dwID, 
											pNetMsg->lnMoney, 
											EMITEM_ROUTE_CLUBINCOME );

	//CDebugSet::ToFile ( "club_income_agent.txt", "{MsgClubIncomeMoney}, ClubID[%u], MoneyFromField[%I64d], IncomeMoney[%I64d]",
	//					pNetMsg->dwID, pNetMsg->lnMoney, pCLUB->m_lnIncomeMoney );

	//	Note : Db�� ����.
	CSetClubIncomeMoney *pDbAction = new CSetClubIncomeMoney ( pCLUB->m_dwID, pCLUB->m_lnIncomeMoney );
	m_pDBMan->AddJob ( pDbAction );

	return TRUE;
}

BOOL GLAgentServer::MsgClubIncomeMoneyUp ( NET_MSG_GENERIC* nmg )
{
	GLMSG::SNET_CLUB_INCOME_UP *pNetMsg = (GLMSG::SNET_CLUB_INCOME_UP *) nmg;

	GLCLUB *pCLUB = m_cClubMan.GetClub ( pNetMsg->dwClubID );
	if ( !pCLUB )		return FALSE;

	//	Note : Ŭ���� ������ �ݿ�.
	if ( pCLUB->m_lnIncomeMoney > 0 )
	{
		GLMSG::SNET_CLUB_INCOME_DN NetMsgDn;
		NetMsgDn.dwClubID = pCLUB->m_dwID;
		NetMsgDn.lnInComeMoney = pCLUB->m_lnIncomeMoney;
		SENDTOALLCHANNEL ( &NetMsgDn );

		pCLUB->m_lnIncomeMoney = 0;

		//CDebugSet::ToFile ( "club_income_agent.txt", "{MsgClubIncomeMoneyUp}, ClubID[%u], IncomeMoney[%I64d]",
		//					pCLUB->m_dwID, NetMsgDn.lnInComeMoney );

		//	Note : Db�� ����.
		CSetClubIncomeMoney *pDbAction = new CSetClubIncomeMoney ( pCLUB->m_dwID, pCLUB->m_lnIncomeMoney );
		m_pDBMan->AddJob ( pDbAction );
	}

	return TRUE;
}

// *****************************************************
// Desc: Ŭ�����Ϳ��� ���� ������ incomemoney->storagemoney
// *****************************************************
//BOOL GLAgentServer::MsgClubIncomeMoneyFb ( NET_MSG_GENERIC* nmg )
//{
//	GLMSG::SNET_CLUB_INCOME_FB *pNetMsg = (GLMSG::SNET_CLUB_INCOME_FB *) nmg;
//
//	GLCLUB *pCLUB = m_cClubMan.GetClub ( pNetMsg->dwClubID );
//	if ( !pCLUB )		return FALSE;
//
//	if( pNetMsg->lnInComeMoney <= 0 ) return FALSE;
//
//	// ���� �� ���� �������� �õ��ؼ� DB���� Overflow ����
//	if ( pCLUB->m_lnIncomeMoney < pNetMsg->lnInComeMoney ) return FALSE;
//
//	//	Note : Ŭ���� ������ �ݿ��ȵ� ����.
//	pCLUB->m_lnIncomeMoney -= pNetMsg->lnInComeMoney;
//
//	//m_pConsoleMsg->Write( LOG_CONSOLE, "m_lnIncomeMoney : %d", pCLUB->m_lnIncomeMoney );
//
//	//	Note : Db�� ����.
//	CSetClubIncomeMoney *pDbAction = new CSetClubIncomeMoney ( pCLUB->m_dwID, pCLUB->m_lnIncomeMoney );
//	m_pDBMan->AddJob ( pDbAction );
//
//	return TRUE;
//}

BOOL GLAgentServer::MsgClubMemberDb2Del ( NET_MSG_GENERIC* nmg, DWORD dwClientID, DWORD dwGaeaID )
{
	GLMSG::SNET_CLUB_MEMBER_DB2DEL *pNetMsg = (GLMSG::SNET_CLUB_MEMBER_DB2DEL *) nmg;

	if ( pNetMsg->dwClub==CLUB_NULL )
	{
		return S_FALSE;
	}

	GLClubMan &sClubMan = GLAgentServer::GetInstance().GetClubMan();
	GLCLUB *pCLUB = sClubMan.GetClub ( pNetMsg->dwClub );
	if ( !pCLUB )
	{
		return S_FALSE;
	}

	if ( pCLUB->m_dwMasterID==pNetMsg->dwMember )
	{
		return S_FALSE;
	}

	bool bFOUND = pCLUB->IsMember ( pNetMsg->dwMember );
	if ( !bFOUND )
	{
		return S_FALSE;
	}

	//	Note : Ŭ�� �ɹ� Ż�� �α� ���.
	GLITEMLMT::GetInstance().ReqAction
	(
		pCLUB->m_dwMasterID,		//	�����.
		EMLOGACT_CLUB_SECEDE_MEMBER,//	����.
		ID_CHAR, pNetMsg->dwMember,	//	����.
		0,							//	exp
		0,							//	bright
		0,							//	life
		0							//	money
	);

	//	Note : DB���� ����.
	CDeleteClubMember *pDbAction = new CDeleteClubMember(pNetMsg->dwMember);
	GLAgentServer::GetInstance().GetDBMan()->AddJob ( pDbAction );

	//	Note : ���� ���� ������ ���.
	DWORD dwCD_OLD = pCLUB->m_dwCDCertifior;

	//	CDM ���� ������� ����
	pCLUB->SetMemberCDMFlag( pNetMsg->dwMember, FALSE );

	//	Note : Ŭ�� ��Ͽ��� ����.
	pCLUB->DelMember ( pNetMsg->dwMember );

	//	Note : ����Ŭ�� ������ �����.
	if ( dwCD_OLD!=pCLUB->m_dwCDCertifior )
	{
		//	Note : ������ ���� ������ ����.
		CDbAction *pDbAction = new CSetClubDeputy ( pCLUB->m_dwID, pCLUB->m_dwCDCertifior );
		GLDBMan* pDbMan = GLAgentServer::GetInstance().GetDBMan();
		if ( pDbMan )	pDbMan->AddJob ( pDbAction );

		//	Note : �ڱ� Ŭ�������� �������� �˸�.
		GLMSG::SNET_CLUB_SUBMASTER_BRD NetMsgBrd;
		NetMsgBrd.dwCharID = pCLUB->m_dwMasterID;	//  ( ������ ID �� ���. )
		NetMsgBrd.dwFlags = NULL;
		NetMsgBrd.dwCDCertifior = pCLUB->m_dwCDCertifior;
		GLAgentServer::GetInstance().SENDTOCLUBCLIENT ( pCLUB->m_dwID, &NetMsgBrd );
	}

	//	Note : �ɹ����� ���� �ʵ忡 �˸�.
	GLMSG::SNET_CLUB_MEMBER_DEL_2FLD NetMsgFld;
	NetMsgFld.dwClub = pNetMsg->dwClub;
	NetMsgFld.dwMember = pNetMsg->dwMember;
	SENDTOALLCHANNEL ( &NetMsgFld );

	return TRUE;
}



BOOL GLAgentServer::MsgGmViewWorkEvent ( NET_MSG_GENERIC* nmg, DWORD dwClientID, DWORD dwGaeaID )
{
	PGLCHARAG pMyChar = GetChar ( dwGaeaID );
	if ( !pMyChar )							return FALSE;
	if ( UserPrivilegeRank(pMyChar->m_dwUserLvl) < USER_MASTER )	return FALSE;

	GLMSG::SNET_GM_VIEWWORKEVENT_FB NetMsgFB;

	if( m_WorkEvent.bWorkEvent[0] )  // ����ġ 
	{
		sprintf( NetMsgFB.szWorkEventInfo, "Event Type : Exp, Event Rate : %.2f", m_WorkEvent.exp_Event.fRATE );
		SENDTOCLIENT ( dwClientID, &NetMsgFB );
	}

	if( m_WorkEvent.bWorkEvent[1] )  // ������
	{
		sprintf( NetMsgFB.szWorkEventInfo, "Event Type : Item, Event Rate : %.2f", m_WorkEvent.item_Event.fRATE );
		SENDTOCLIENT ( dwClientID, &NetMsgFB );
	}

	if( m_WorkEvent.bWorkEvent[2] )  // �� �����
	{
		sprintf( NetMsgFB.szWorkEventInfo, "Event Type : Money, Event Rate : %.2f", m_WorkEvent.money_Event.fRATE );
		SENDTOCLIENT ( dwClientID, &NetMsgFB );
	}

	if( m_WorkEvent.bWorkEvent[3] )  // EX �̺�Ʈ
	{
		char szTempChar[32] = {0,};
		if( m_WorkEvent.ex_Event.emType & EMGM_EVENT_SPEED )
			strcat( szTempChar, "SPEED,");
		if( m_WorkEvent.ex_Event.emType & EMGM_EVENT_ASPEED )
			strcat( szTempChar, "ATTACK SPEED,");
		if( m_WorkEvent.ex_Event.emType & EMGM_EVENT_ATTACK )
			strcat( szTempChar, "ATTACK RATE,");
		
		szTempChar[strlen(szTempChar)-1] = '\0';
		sprintf( NetMsgFB.szWorkEventInfo, "Event Type : Ex Event[%s] Event Rate : %d", szTempChar, m_WorkEvent.ex_Event.wValue );
		SENDTOCLIENT ( dwClientID, &NetMsgFB );
	}

	if( m_WorkEvent.bWorkEvent[4] )  // ����Ʈ �̺�Ʈ 
	{
		sprintf( NetMsgFB.szWorkEventInfo, "Event Type : LimitEvent, Start_LV %d, End_LV %d, Play_Time %d, Boost_Time %d, Item Rate : %.2f Exp Rate : %.2f, EventMinute %d", 
				m_WorkEvent.limit_Event.start_Lv, m_WorkEvent.limit_Event.end_Lv, m_WorkEvent.limit_Event.play_Time, m_WorkEvent.limit_Event.buster_Time, 
				m_WorkEvent.limit_Event.expGain_Rate, m_WorkEvent.limit_Event.itemGain_Rate, m_WorkEvent.limit_Event.dwEventMinute );
		SENDTOCLIENT ( dwClientID, &NetMsgFB );
	}
	

	return TRUE;
}

BOOL GLAgentServer::MsgGmEventEx ( NET_MSG_GENERIC* nmg, DWORD dwClientID, DWORD dwGaeaID )
{
	PGLCHARAG pMyChar = GetChar ( dwGaeaID );
	if ( !pMyChar )							return FALSE;
	if ( UserPrivilegeRank(pMyChar->m_dwUserLvl) < USER_GM1 )	return FALSE;

	GLMSG::SNET_GM_EVENT_EX *pNetMsg = (GLMSG::SNET_GM_EVENT_EX *)nmg;
	if( pNetMsg->wValue < 1 )		pNetMsg->wValue = 1;
	else if( pNetMsg->wValue > 65535 )	pNetMsg->wValue = 65535;

	SENDTOALLCHANNEL ( pNetMsg );

	m_WorkEvent.bWorkEvent[3] = TRUE;
	m_WorkEvent.ex_Event	  = *pNetMsg;

	if ( pNetMsg->emType == EMGM_EVENT_SPEED)
	{
		CDebugSet::ToFileWithTime ( "_gm_cmd.txt", "userid= %s (%d), charid= %s (%d), CMD=Started Movement Speed Event, Rate :%d",
		pMyChar->m_szUserName,pMyChar->m_dwUserID,pMyChar->m_szName,pMyChar->m_dwCharID,pNetMsg->wValue );
	}
	else if ( pNetMsg->emType == EMGM_EVENT_ASPEED)
	{
		CDebugSet::ToFileWithTime ( "_gm_cmd.txt", "userid= %s (%d), charid= %s (%d), CMD=Started Attack Speed Event, Rate :%d",
		pMyChar->m_szUserName,pMyChar->m_dwUserID,pMyChar->m_szName,pMyChar->m_dwCharID,pNetMsg->wValue );
	}
	else if ( pNetMsg->emType == EMGM_EVENT_ATTACK)
	{
		CDebugSet::ToFileWithTime ( "_gm_cmd.txt", "userid= %s (%d), charid= %s (%d), CMD=Started Attack Damage Event, Rate :%d",
		pMyChar->m_szUserName,pMyChar->m_dwUserID,pMyChar->m_szName,pMyChar->m_dwCharID,pNetMsg->wValue );
	}

	return TRUE;
}

BOOL GLAgentServer::MsgGmEventExEnd ( NET_MSG_GENERIC* nmg, DWORD dwClientID, DWORD dwGaeaID )
{
	PGLCHARAG pMyChar = GetChar ( dwGaeaID );
	if ( !pMyChar )							return FALSE;
	if ( UserPrivilegeRank(pMyChar->m_dwUserLvl) < USER_GM1 )	return FALSE;

	GLMSG::SNET_GM_EVENT_EX_END *pNetMsg = (GLMSG::SNET_GM_EVENT_EX_END *)nmg;
	if ( pNetMsg->emType == EMGM_EVENT_SPEED)
	{
		CDebugSet::ToFileWithTime ( "_gm_cmd.txt", "userid= %s (%d), charid= %s (%d), CMD=END Movement Speed Event",
		pMyChar->m_szUserName,pMyChar->m_dwUserID,pMyChar->m_szName,pMyChar->m_dwCharID );
	}
	else if ( pNetMsg->emType == EMGM_EVENT_ASPEED)
	{
		CDebugSet::ToFileWithTime ( "_gm_cmd.txt", "userid= %s (%d), charid= %s (%d), CMD=END Attack Speed Event",
		pMyChar->m_szUserName,pMyChar->m_dwUserID,pMyChar->m_szName,pMyChar->m_dwCharID );
	}
	else if ( pNetMsg->emType == EMGM_EVENT_ATTACK)
	{
		CDebugSet::ToFileWithTime ( "_gm_cmd.txt", "userid= %s (%d), charid= %s (%d), CMD=END Attack Damage Event",
		pMyChar->m_szUserName,pMyChar->m_dwUserID,pMyChar->m_szName,pMyChar->m_dwCharID );
	}

	SENDTOALLCHANNEL ( nmg );

	m_WorkEvent.bWorkEvent[3] = FALSE;
	
	return TRUE;
}

// �̺�Ʈ ����!!
BOOL GLAgentServer::MsgGmLimitEventBegin ( NET_MSG_GENERIC* nmg, DWORD dwClientID, DWORD dwGaeaID )
{
	PGLCHARAG pMyChar = GetChar ( dwGaeaID );
	if ( !pMyChar )							return FALSE;
	if ( UserPrivilegeRank(pMyChar->m_dwUserLvl) < USER_GM1 )	return FALSE;

	//** Add EventTime
	GLMSG::SNET_GM_LIMIT_EVENT_BEGIN *pNetMsg = (GLMSG::SNET_GM_LIMIT_EVENT_BEGIN *)nmg;

	m_sEventState.bEventStart = TRUE;
	m_sEventState.EventBusterTime  = pNetMsg->buster_Time * 60;
	m_sEventState.EventPlayTime   = pNetMsg->play_Time * 60;

	m_sEventState.fExpGainRate     = pNetMsg->expGain_Rate;
	m_sEventState.fItemGainRate    = pNetMsg->itemGain_Rate;
	m_sEventState.MinEventLevel	   = pNetMsg->start_Lv;
	m_sEventState.MaxEventLevel    = pNetMsg->end_Lv;
	m_sEventState.dwEventEndMinute = pNetMsg->dwEventMinute;
	
	m_sEventState.EventStartTime  = CTime::GetCurrentTime();

	CTime	  crtTime      = CTime::GetCurrentTime();
	for ( DWORD i=0; i<m_dwMaxClient; ++i )
	{
		PGLCHARAG pChar = m_PCArray[i];
		if ( pChar )
		{
			pChar->m_sEventTime.loginTime = crtTime.GetTime();
		}
	}

	SENDTOALLCHANNEL ( pNetMsg );

	m_WorkEvent.bWorkEvent[4] = TRUE;
	m_WorkEvent.limit_Event	  = *pNetMsg;

	CDebugSet::ToFileWithTime ( "_gm_cmd.txt", "userid= %s (%d), charid= %s (%d), CMD=Started Bonus Time Event From Level: %d ~ %d, Wait Time: %d, Bonus Time: %d ExpGainRate: %f ItemGainRate: %f EventMinute %d",
	pMyChar->m_szUserName,pMyChar->m_dwUserID, pMyChar->m_szName, pMyChar->m_dwCharID,pNetMsg->start_Lv,pNetMsg->end_Lv,pNetMsg->play_Time,pNetMsg->buster_Time,pNetMsg->expGain_Rate,pNetMsg->itemGain_Rate,pNetMsg->dwEventMinute );

	return TRUE;
}

// �̺�Ʈ ����!!
BOOL GLAgentServer::MsgGmLimitEventEnd ( NET_MSG_GENERIC* nmg, DWORD dwClientID, DWORD dwGaeaID )
{
	PGLCHARAG pMyChar = GetChar ( dwGaeaID );
	if ( !pMyChar )							return FALSE;
	if ( UserPrivilegeRank(pMyChar->m_dwUserLvl) < USER_GM1 )	return FALSE;

	m_sEventState.bEventStart = false;

	GLMSG::SNET_GM_LIMIT_EVENT_END *pNetMsg = (GLMSG::SNET_GM_LIMIT_EVENT_END *)nmg;

	SENDTOALLCHANNEL ( nmg );

	m_WorkEvent.bWorkEvent[4] = FALSE;

	CDebugSet::ToFileWithTime ( "_gm_cmd.txt", "userid= %s (%d), charid= %s (%d), CMD=End Bonus Time Event",
	pMyChar->m_szUserName,pMyChar->m_dwUserID,pMyChar->m_szName,pMyChar->m_dwCharID );

	return TRUE;
}


BOOL GLAgentServer::MsgGmLimitEventRestart ( NET_MSG_GENERIC* nmg, DWORD dwClientID, DWORD dwGaeaID )
{
	PGLCHARAG pMyChar = GetChar ( dwGaeaID );
	if ( !pMyChar )							return FALSE;

	GLMSG::SNET_GM_LIMIT_EVENT_RESTART *pNetMsg = (GLMSG::SNET_GM_LIMIT_EVENT_RESTART *)nmg;
	
	pMyChar->m_sEventTime.loginTime = pNetMsg->restartTime;


	return TRUE;
}

BOOL GLAgentServer::MsgGmLimitEventTimeReq( NET_MSG_GENERIC* nmg, DWORD dwClientID, DWORD dwGaeaID )
{
//	GLMSG::SNET_GM_LIMIT_EVENT_TIME_REQ *pNetMsg = (GLMSG::SNET_GM_LIMIT_EVENT_TIME_REQ *)nmg;;

	PGLCHARAG pCHAR = GetChar ( dwGaeaID );
	if ( !pCHAR )							return FALSE;

	GLMSG::SNET_GM_LIMIT_EVENT_TIME_REQ_FB NetSendMsg;

	if( m_sEventState.bEventStart == FALSE )
	{
		NetSendMsg.bEventStart = FALSE;
	}else{
		NetSendMsg.bEventStart = TRUE;

		NetSendMsg.buster_Time = m_sEventState.EventBusterTime;
		NetSendMsg.play_Time   = m_sEventState.EventPlayTime;
		NetSendMsg.start_Lv	   = m_sEventState.MinEventLevel;
		NetSendMsg.end_Lv	   = m_sEventState.MaxEventLevel;

		// ���� ó�� ������ �����Ѵٸ� �α��� �ð��� RESET�Ѵ�.
		if( pCHAR->m_bReciveEventTime == FALSE )
		{
			CTime	  crtTime      = CTime::GetCurrentTime();

			pCHAR->m_sEventTime.loginTime = crtTime.GetTime();
			NetSendMsg.loginTime   = pCHAR->m_sEventTime.loginTime;

			GLMSG::SNET_GM_LIMIT_EVENT_TIME_RESET NetResetMsg;
			NetResetMsg.dwGaeaID  = pCHAR->m_dwGaeaID;
			NetResetMsg.loginTime = crtTime.GetTime();
			SENDTOFIELD ( pCHAR->m_dwClientID, &NetResetMsg );


			pCHAR->m_bReciveEventTime = TRUE;

		}else{
			NetSendMsg.loginTime   = pCHAR->m_sEventTime.loginTime;
		}
	}
        




	SENDTOCLIENT ( pCHAR->m_dwClientID, &NetSendMsg );

	return TRUE;
}


BOOL GLAgentServer::MsgCyberCafeClassUpdate( NET_MSG_GENERIC* nmg, DWORD dwClientID, DWORD dwGaeaID )
{
	PGLCHARAG pCHAR = GetChar ( dwGaeaID );
	if ( !pCHAR )							return FALSE;

	GLMSG::SNET_CYBERCAFECLASS_UPDATE *pNetMsg = (GLMSG::SNET_CYBERCAFECLASS_UPDATE *)nmg;
	pCHAR->m_dwThaiCCafeClass = pNetMsg->dwCyberCafeClass;
	pCHAR->m_nMyCCafeClass = pNetMsg->dwCyberCafeClass;

	SENDTOFIELD ( pCHAR->m_dwClientID, pNetMsg );
	SENDTOCLIENT ( pCHAR->m_dwClientID, pNetMsg );

	return TRUE;
}

BOOL GLAgentServer::MsgGmEventExp( NET_MSG_GENERIC* nmg, DWORD dwClientID, DWORD dwGaeaID )
{
	PGLCHARAG pMyChar = GetChar ( dwGaeaID );
	if ( !pMyChar )							return FALSE;
	if ( UserPrivilegeRank(pMyChar->m_dwUserLvl) < USER_GM1 )	return FALSE;
	GLMSG::SNET_GM_EVENT_EXP *pNetMsg = (GLMSG::SNET_GM_EVENT_EXP *)nmg;
	if( pNetMsg->fRATE < 1.0f ) pNetMsg->fRATE = 1.0f;
	if( pNetMsg->fRATE > 10.0f ) pNetMsg->fRATE = 10.0f;

	if ( pNetMsg->dwCHARID != pMyChar->m_dwCharID )	return FALSE;

	GLMSG::SNET_GM_EVENT_EXP NetMsgField;
	NetMsgField.fRATE = pNetMsg->fRATE;
	NetMsgField.dwCHARID = pMyChar->m_dwCharID;
	SENDTOALLCHANNEL ( &NetMsgField );

	m_WorkEvent.bWorkEvent[0] = TRUE;
	m_WorkEvent.exp_Event	  = *pNetMsg;

	CDebugSet::ToFileWithTime ( "_gm_cmd.txt", "userid= %s (%d), charid= %s (%d), CMD=EXP Event + %f to EXP RATE",
	pMyChar->m_szUserName,pMyChar->m_dwUserID,pMyChar->m_szName,pMyChar->m_dwCharID,pNetMsg->fRATE );

	return TRUE;
}

BOOL GLAgentServer::MsgGmEventExpEnd( NET_MSG_GENERIC* nmg, DWORD dwClientID, DWORD dwGaeaID )
{
	PGLCHARAG pMyChar = GetChar ( dwGaeaID );
	if ( !pMyChar )							return FALSE;
	if ( UserPrivilegeRank(pMyChar->m_dwUserLvl) < USER_GM1 )	return FALSE;

	GLMSG::SNET_GM_EVENT_EXP_END *pNetMsg = (GLMSG::SNET_GM_EVENT_EXP_END *)nmg;
	if ( pNetMsg->dwCHARID != pMyChar->m_dwCharID )	return FALSE;

	GLMSG::SNET_GM_EVENT_EXP_END NetMsgField;
	NetMsgField.dwCHARID = pMyChar->m_dwCharID;
	SENDTOALLCHANNEL ( &NetMsgField );

	m_WorkEvent.bWorkEvent[0] = FALSE;

	CDebugSet::ToFileWithTime ( "_gm_cmd.txt", "userid= %s (%d), charid= %s (%d), CMD=EXP Event End",
	pMyChar->m_szUserName,pMyChar->m_dwUserID,pMyChar->m_szName,pMyChar->m_dwCharID );

	return TRUE;
}

BOOL GLAgentServer::MsgGmEventItemGen ( NET_MSG_GENERIC* nmg, DWORD dwClientID, DWORD dwGaeaID )
{
	PGLCHARAG pMyChar = GetChar ( dwGaeaID );
	if ( !pMyChar )							return FALSE;
	if ( UserPrivilegeRank(pMyChar->m_dwUserLvl) < USER_GM1 )	return FALSE;

	GLMSG::SNET_GM_EVENT_ITEM_GEN *pNetMsg = (GLMSG::SNET_GM_EVENT_ITEM_GEN *)nmg;
	if( pNetMsg->fRATE < 1.0f )		pNetMsg->fRATE = 1.0f;
	if( pNetMsg->fRATE > 10.0f )	pNetMsg->fRATE = 10.0f;

	if ( pNetMsg->dwCHARID != pMyChar->m_dwCharID )	return FALSE;

	GLMSG::SNET_GM_EVENT_ITEM_GEN NetMsgField;
	NetMsgField.fRATE = pNetMsg->fRATE;
	NetMsgField.dwCHARID = pMyChar->m_dwCharID;
	SENDTOALLCHANNEL ( &NetMsgField );

	m_WorkEvent.bWorkEvent[1] = TRUE;
	m_WorkEvent.item_Event	  = *pNetMsg;

	CDebugSet::ToFileWithTime ( "_gm_cmd.txt", "userid= %s (%d), charid= %s (%d), CMD=ITEM DROP RATE Event, + %f to ITEMDROP RATE",
	pMyChar->m_szUserName,pMyChar->m_dwUserID,pMyChar->m_szName,pMyChar->m_dwCharID,pNetMsg->fRATE );

	return TRUE;
}

BOOL GLAgentServer::MsgGmEventItemGenEnd ( NET_MSG_GENERIC* nmg, DWORD dwClientID, DWORD dwGaeaID )
{
	PGLCHARAG pMyChar = GetChar ( dwGaeaID );
	if ( !pMyChar )							return FALSE;
	if ( UserPrivilegeRank(pMyChar->m_dwUserLvl) < USER_GM1 )	return FALSE;

	GLMSG::SNET_GM_EVENT_ITEM_GEN_END *pNetMsg = (GLMSG::SNET_GM_EVENT_ITEM_GEN_END *)nmg;
	if ( pNetMsg->dwCHARID != pMyChar->m_dwCharID )	return FALSE;

	GLMSG::SNET_GM_EVENT_ITEM_GEN_END NetMsgField;
	NetMsgField.dwCHARID = pMyChar->m_dwCharID;
	SENDTOALLCHANNEL ( &NetMsgField );

	m_WorkEvent.bWorkEvent[1] = FALSE;

	CDebugSet::ToFileWithTime ( "_gm_cmd.txt", "userid= %s (%d), charid= %s (%d), CMD=ITEM DROP RATE Event ENDED",
	pMyChar->m_szUserName,pMyChar->m_dwUserID,pMyChar->m_szName,pMyChar->m_dwCharID );

	return TRUE;
}

BOOL GLAgentServer::MsgGmEventMoneyGen ( NET_MSG_GENERIC* nmg, DWORD dwClientID, DWORD dwGaeaID )
{
	PGLCHARAG pMyChar = GetChar ( dwGaeaID );
	if ( !pMyChar )							return FALSE;
	if ( UserPrivilegeRank(pMyChar->m_dwUserLvl) < USER_GM1 )	return FALSE;

	GLMSG::SNET_GM_EVENT_MONEY_GEN *pNetMsg = (GLMSG::SNET_GM_EVENT_MONEY_GEN *)nmg;
	if( pNetMsg->fRATE < 1.0f )		pNetMsg->fRATE = 1.0f;
	if( pNetMsg->fRATE > 10.0f )	pNetMsg->fRATE = 10.0f;

	if ( pNetMsg->dwCHARID != pMyChar->m_dwCharID )	return FALSE;

	GLMSG::SNET_GM_EVENT_MONEY_GEN NetMsgField;
	NetMsgField.fRATE = pNetMsg->fRATE;
	NetMsgField.dwCHARID = pMyChar->m_dwCharID;
	SENDTOALLCHANNEL ( &NetMsgField );

	m_WorkEvent.bWorkEvent[2] = TRUE;
	m_WorkEvent.money_Event	  = *pNetMsg;

	CDebugSet::ToFileWithTime ( "_gm_cmd.txt", "userid= %s (%d), charid= %s (%d), CMD=MONEY DROP RATE Event + %f to MONEYDROP RATE",
	pMyChar->m_szUserName,pMyChar->m_dwUserID,pMyChar->m_szName,pMyChar->m_dwCharID,pNetMsg->fRATE );

	return TRUE;
}

BOOL GLAgentServer::MsgGmEventMoneyGenEnd ( NET_MSG_GENERIC* nmg, DWORD dwClientID, DWORD dwGaeaID )
{
	PGLCHARAG pMyChar = GetChar ( dwGaeaID );
	if ( !pMyChar )							return FALSE;
	if ( UserPrivilegeRank(pMyChar->m_dwUserLvl) < USER_GM1 )	return FALSE;

	GLMSG::SNET_GM_EVENT_MONEY_GEN_END *pNetMsg = (GLMSG::SNET_GM_EVENT_MONEY_GEN_END *)nmg;
	if ( pNetMsg->dwCHARID != pMyChar->m_dwCharID )	return FALSE;

	GLMSG::SNET_GM_EVENT_MONEY_GEN_END NetMsgField;
	NetMsgField.dwCHARID = pMyChar->m_dwCharID;
	SENDTOALLCHANNEL ( &NetMsgField );

	m_WorkEvent.bWorkEvent[2] = FALSE;

	CDebugSet::ToFileWithTime ( "_gm_cmd.txt", "userid= %s (%d), charid= %s (%d), CMD=MONEY DROP RATE Event ENDED",
	pMyChar->m_szUserName,pMyChar->m_dwUserID,pMyChar->m_szName,pMyChar->m_dwCharID );

	return TRUE;
}

BOOL GLAgentServer::MsgGmBigHead ( NET_MSG_GENERIC* nmg, DWORD dwClientID, DWORD dwGaeaID )
{
	PGLCHARAG pMyChar = GetChar ( dwGaeaID );
	if ( !pMyChar )							return FALSE;
	if ( UserPrivilegeRank(pMyChar->m_dwUserLvl) < USER_GM2 )	return FALSE;

	GLMSG::SNET_GM_BIGHEAD* pNetMsg = (GLMSG::SNET_GM_BIGHEAD*) nmg;

	//	Note : ��� �ʵ� ������ �۽�.
	//
	SENDTOALLCHANNEL ( nmg );

	//	Note : ��� Ŭ���̾�Ʈ�� �۽�.
	//
	GLMSG::SNET_GM_BIGHEAD_BRD NetMsgBrd;
	NetMsgBrd.bBIGHEAD = pNetMsg->bBIGHEAD;
	SENDTOALLCLIENT ( &NetMsgBrd );

	return TRUE;
}

BOOL GLAgentServer::MsgGmBigHand ( NET_MSG_GENERIC* nmg, DWORD dwClientID, DWORD dwGaeaID )
{
	PGLCHARAG pMyChar = GetChar ( dwGaeaID );
	if ( !pMyChar )							return FALSE;
	if ( UserPrivilegeRank(pMyChar->m_dwUserLvl) < USER_GM2 )	return FALSE;

	GLMSG::SNET_GM_BIGHAND* pNetMsg = (GLMSG::SNET_GM_BIGHAND*) nmg;

	//	Note : ��� �ʵ� ������ �۽�.
	//
	SENDTOALLCHANNEL ( nmg );

	//	Note : ��� Ŭ���̾�Ʈ�� �۽�.
	//
	GLMSG::SNET_GM_BIGHAND_BRD NetMsgBrd;
	NetMsgBrd.bBIGHAND = pNetMsg->bBIGHAND;
	SENDTOALLCLIENT ( &NetMsgBrd );

	return TRUE;
}

/////////////////////////////////////////////////////////////////////////////
// LG-7 FreePK
/*
BOOL GLAgentServer::MsgGmFreePK ( NET_MSG_GENERIC* nmg, DWORD dwClientID, DWORD dwGaeaID )
{
	PGLCHARAG pMyChar = GetChar ( dwGaeaID );
	if ( !pMyChar )							return FALSE;
	if ( UserPrivilegeRank(pMyChar->m_dwUserLvl) < USER_GM2 )	return FALSE;

	GLMSG::SNET_GM_FREEPK* pNetMsg = ( GLMSG::SNET_GM_FREEPK*) nmg;

	m_cFreePK.StartFREEPKMODE ( pNetMsg->dwPKTIME );

	SENDTOALLCHANNEL ( nmg );
	
	GLMSG::SNET_GM_FREEPK_BRD NetMsgBrd;
	NetMsgBrd.dwPKTIME = pNetMsg->dwPKTIME;
	SENDTOALLCLIENT ( &NetMsgBrd );

	return TRUE;
}
*/
/////////////////////////////////////////////////////////////////////////////

/*private market set, Juver, 2018/01/02 */
BOOL GLAgentServer::MsgGmSetPrivateMarket ( NET_MSG_GENERIC* nmg, DWORD dwClientID, DWORD dwGaeaID )
{
	PGLCHARAG pMyChar = GetChar ( dwGaeaID );
	if ( !pMyChar )							return FALSE;
	if ( UserPrivilegeRank(pMyChar->m_dwUserLvl) < USER_MASTER )	return FALSE;

	GLMSG::SNET_GM_SET_PRIVATE_MARKET* pNetMsg = ( GLMSG::SNET_GM_SET_PRIVATE_MARKET*) nmg;

	m_pConsoleMsg->Write ( LOG_TEXT_CONSOLE, "Set Private Market :%s", pNetMsg->bEnable? "Enable":"Disable" );

	SENDTOALLCHANNEL ( nmg );

	GLMSG::SNET_GM_SET_PRIVATE_MARKET_BRD NetMsgBrd;
	NetMsgBrd.bEnable = pNetMsg->bEnable;
	SENDTOALLCLIENT ( &NetMsgBrd );

	return TRUE;
}

/*megaphone set, Juver, 2018/01/02 */
BOOL GLAgentServer::MsgGmSetMegaPhone ( NET_MSG_GENERIC* nmg, DWORD dwClientID, DWORD dwGaeaID )
{
	PGLCHARAG pMyChar = GetChar ( dwGaeaID );
	if ( !pMyChar )							return FALSE;
	if ( UserPrivilegeRank(pMyChar->m_dwUserLvl) < USER_GM3 )	return FALSE;

	GLMSG::SNET_GM_SET_MEGAPHONE* pNetMsg = ( GLMSG::SNET_GM_SET_MEGAPHONE*) nmg;

	m_pConsoleMsg->Write ( LOG_TEXT_CONSOLE, "Set Megaphone :%s", pNetMsg->bEnable? "Enable":"Disable" );

	SENDTOALLCHANNEL ( nmg );

	GLMSG::SNET_GM_SET_MEGAPHONE_BRD NetMsgBrd;
	NetMsgBrd.bEnable = pNetMsg->bEnable;
	SENDTOALLCLIENT ( &NetMsgBrd );

	return TRUE;
}


BOOL GLAgentServer::MsgGmViewAllPlayer ( NET_MSG_GENERIC* nmg, DWORD dwClientID, DWORD dwGaeaID )
{
	PGLCHARAG pMyChar = GetChar ( dwGaeaID );
	if ( !pMyChar )							return FALSE;
	if ( UserPrivilegeRank(pMyChar->m_dwUserLvl) < USER_MASTER )	return FALSE;

	GLMSG::SNET_GM_VIEWALLPLAYER_FLD_REQ NetMsgFld;
	NetMsgFld.dwID = dwGaeaID;

	// �ʵ弭���� ��û
	SENDTOFIELD ( pMyChar->m_dwClientID, &NetMsgFld );

	return TRUE;
}

// *****************************************************
// Desc: ������ �ɸ��͸� �ڱ� ������ ��ȯ
// *****************************************************
BOOL GLAgentServer::MsgGmGenChar ( NET_MSG_GENERIC* nmg, DWORD dwClientID, DWORD dwGaeaID )
{
	PGLCHARAG pMyChar = GetChar ( dwGaeaID );
	if ( !pMyChar )							return FALSE;
	if ( UserPrivilegeRank(pMyChar->m_dwUserLvl) < USER_MASTER )	return FALSE;

	GLMSG::SNETPC_GM_GENCHAR* pNetMsg = (GLMSG::SNETPC_GM_GENCHAR*) nmg;
	GLMSG::SNETPC_GM_GENCHAR_FB NetMsgFB;

	PGLCHARAG pGenCHAR;
	if ( pNetMsg->dwCHARID != 0 )
	{
		pGenCHAR = GetCharID ( pNetMsg->dwCHARID );
	}
	else
	{
		pGenCHAR = GetChar ( pNetMsg->szNAME );
	}

	if ( !pGenCHAR )
	{
		NetMsgFB.emFB = EMGM_MOVE2CHAR_FB_FAIL;
		SENDTOCLIENT ( dwClientID, &NetMsgFB );
		return FALSE;
	}

	if ( pGenCHAR->m_dwCurFieldSvr==FIELDSERVER_MAX )
	{
		NetMsgFB.emFB = EMGM_MOVE2CHAR_FB_TO_CONDITION;
		SENDTOCLIENT ( dwClientID, &NetMsgFB );
		return FALSE;
	}

	if ( pGenCHAR->m_nChannel!=pMyChar->m_nChannel )
	{
		NetMsgFB.emFB = EMGM_MOVE2CHAR_FB_CHANNEL;
		NetMsgFB.nChannel = pGenCHAR->m_nChannel;
		SENDTOCLIENT ( dwClientID, &NetMsgFB );
		return FALSE;
	}
	
	/*dmk14 summon whole party or single player*/
	if( pNetMsg->wType == 1 )
	{
		GLPARTY *pParty = GetParty ( pGenCHAR->GetPartyID() );
		if ( pParty )		
		{
			GLPARTY::MEMBER_ITER iter = pParty->m_cMEMBER.begin();
			GLPARTY::MEMBER_ITER iter_end = pParty->m_cMEMBER.end();
			for ( ; iter!=iter_end; ++iter )
			{
				PGLCHARAG pCharMem = GetChar ( (*iter) );
				
				if ( !pCharMem )
				{
					NetMsgFB.emFB = EMGM_MOVE2CHAR_FB_FAIL;
					SENDTOCLIENT ( dwClientID, &NetMsgFB );
					continue;
				}

				if ( pCharMem->m_dwCurFieldSvr==FIELDSERVER_MAX )
				{
					NetMsgFB.emFB = EMGM_MOVE2CHAR_FB_TO_CONDITION;
					SENDTOCLIENT ( dwClientID, &NetMsgFB );
					continue;
				}

				if ( pCharMem->m_nChannel!=pMyChar->m_nChannel )
				{
					NetMsgFB.emFB = EMGM_MOVE2CHAR_FB_CHANNEL;
					NetMsgFB.nChannel = pCharMem->m_nChannel;
					SENDTOCLIENT ( dwClientID, &NetMsgFB );
					continue;
				}

				GLMSG::SNETPC_GM_MOVE2CHAR_POS NetMsgCK;
				NetMsgCK.dwCOMMAND_CHARID = pCharMem->m_dwCharID;
				NetMsgCK.dwTO_CHARID = pMyChar->m_dwCharID;
				SENDTOFIELDSVR ( pMyChar->m_nChannel, pMyChar->m_dwCurFieldSvr, &NetMsgCK );

				NetMsgFB.emFB       = EMGM_MOVE2CHAR_FB_OK;
				
				SENDTOCLIENT ( dwClientID, &NetMsgFB );
			}
		}
		else
		{
			GLMSG::SNETPC_GM_MOVE2CHAR_POS NetMsgCK;
			NetMsgCK.dwCOMMAND_CHARID = pGenCHAR->m_dwCharID;
			NetMsgCK.dwTO_CHARID = pMyChar->m_dwCharID;
			SENDTOFIELDSVR ( pMyChar->m_nChannel, pMyChar->m_dwCurFieldSvr, &NetMsgCK );

			NetMsgFB.emFB       = EMGM_MOVE2CHAR_FB_OK;
			
			SENDTOCLIENT ( dwClientID, &NetMsgFB );
		}
	}
	else	/*dmk14 default gm command genchar*/
	{
		GLMSG::SNETPC_GM_MOVE2CHAR_POS NetMsgCK;
		NetMsgCK.dwCOMMAND_CHARID = pGenCHAR->m_dwCharID;
		NetMsgCK.dwTO_CHARID = pMyChar->m_dwCharID;
		SENDTOFIELDSVR ( pMyChar->m_nChannel, pMyChar->m_dwCurFieldSvr, &NetMsgCK );

		NetMsgFB.emFB       = EMGM_MOVE2CHAR_FB_OK;
		
		SENDTOCLIENT ( dwClientID, &NetMsgFB );
	}

	return TRUE;
}


BOOL GLAgentServer::MsgGmPrintCrowList ( NET_MSG_GENERIC* nmg, DWORD dwClientID, DWORD dwGaeaID )
{
	PGLCHARAG pCHAR = GetChar ( dwGaeaID );
	if ( !pCHAR )							return FALSE;
	if ( UserPrivilegeRank(pCHAR->m_dwUserLvl) < USER_MASTER )	return FALSE;

	GLMSG::SNET_GM_PRINT_CROWLIST* pNetMsg = (GLMSG::SNET_GM_PRINT_CROWLIST*) nmg;

	GLMSG::SNET_GM_PRINT_CROWLIST_FLD NetMsgFld;
	NetMsgFld.dwFindMob = pNetMsg->dwFindMob;
	NetMsgFld.dwGaeaID  = dwGaeaID;
	SENDTOALLCHANNEL ( &NetMsgFld );

	return TRUE;
}

BOOL GLAgentServer::MsgGmGenMob ( NET_MSG_GENERIC* nmg, DWORD dwClientID, DWORD dwGaeaID )
{
	PGLCHARAG pMyChar = GetChar ( dwGaeaID );
	if ( !pMyChar )							return FALSE;
	if ( UserPrivilegeRank(pMyChar->m_dwUserLvl) < USER_MASTER )	return FALSE;

	GLMSG::SNET_GM_MOB_GEN* pNetMsg = (GLMSG::SNET_GM_MOB_GEN*) nmg;

	GLMSG::SNET_GM_MOB_GEN_FLD NetMsgFld;

	NetMsgFld.dwGaeaID = dwGaeaID;
	NetMsgFld.wMainID = pNetMsg->wMainID;
	NetMsgFld.wSubID = pNetMsg->wSubID;
	NetMsgFld.wPosX = pNetMsg->wPosX;
	NetMsgFld.wPosY = pNetMsg->wPosY;
	
	SENDTOALLCHANNEL ( &NetMsgFld );

	CDebugSet::ToFileWithTime ( "_gm_cmd.txt", "userid= %s (%d), charid= %s (%d), CMD=Summon Single CROW  MOB [MID:%d SID:%d] Coordinates [X:%d Y:%d]",
	pMyChar->m_szUserName,pMyChar->m_dwUserID,pMyChar->m_szName,pMyChar->m_dwCharID,pNetMsg->wMainID,pNetMsg->wSubID,pNetMsg->wPosX,pNetMsg->wPosY );

	return TRUE;
}

BOOL GLAgentServer::MsgGmGenMobEx ( NET_MSG_GENERIC* nmg, DWORD dwClientID, DWORD dwGaeaID )
{
	PGLCHARAG pMyChar = GetChar ( dwGaeaID );
	if ( !pMyChar )							return FALSE;
	if ( UserPrivilegeRank(pMyChar->m_dwUserLvl) < USER_MASTER )	return FALSE;

	GLMSG::SNET_GM_MOB_GEN_EX* pNetMsg = (GLMSG::SNET_GM_MOB_GEN_EX*) nmg;

	SNATIVEID sMapID(pNetMsg->wMapMID,pNetMsg->wMapSID);
	GLMapList::FIELDMAP MapsList = m_sMapList.GetMapList ();
	GLMapList::FIELDMAP_ITER iter = MapsList.find ( sMapID.dwID );
	if ( iter==MapsList.end() ) return FALSE;	

	GLMSG::SNET_GM_MOB_GEN_EX_FLD NetMsgFld;
	NetMsgFld.wMobMID  = pNetMsg->wMobMID;
	NetMsgFld.wMobSID  = pNetMsg->wMobSID;
	NetMsgFld.wMapMID  = pNetMsg->wMapMID;
	NetMsgFld.wMapSID  = pNetMsg->wMapSID;
	NetMsgFld.wPosX	   = pNetMsg->wPosX;
	NetMsgFld.wPosY    = pNetMsg->wPosY;
	NetMsgFld.wRange   = pNetMsg->wRange;
	NetMsgFld.wNum     = pNetMsg->wNum;
	NetMsgFld.dwGaeaID = dwGaeaID;
	
	if ( pNetMsg->bThisChannel ) SENDTOCHANNEL ( &NetMsgFld, pMyChar->m_nChannel );
	else						 SENDTOALLCHANNEL ( &NetMsgFld );

	CDebugSet::ToFileWithTime ( "_gm_cmd.txt", "userid= %s (%d), charid= %s (%d), CMD=Summon Multiple CROW  MOB [MID:%d SID:%d] in MAP [MID:%d SID:%d] Coordinates [X:%d Y:%d] , Range Of %d , Mob Count:%d",
	pMyChar->m_szUserName,pMyChar->m_dwUserID,pMyChar->m_szName,pMyChar->m_dwCharID,pNetMsg->wMobMID,pNetMsg->wMobSID,pNetMsg->wMapMID,pNetMsg->wMapSID,pNetMsg->wPosX,pNetMsg->wPosY,pNetMsg->wRange,pNetMsg->wNum );

	return TRUE;
}

BOOL GLAgentServer::MsgGmDelMobEx ( NET_MSG_GENERIC* nmg, DWORD dwClientID, DWORD dwGaeaID )
{
	PGLCHARAG pMyChar = GetChar ( dwGaeaID );
	if ( !pMyChar )							return FALSE;
	if ( UserPrivilegeRank(pMyChar->m_dwUserLvl) < USER_MASTER )	return FALSE;

	GLMSG::SNET_GM_MOB_DEL_EX* pNetMsg = (GLMSG::SNET_GM_MOB_DEL_EX*) nmg;

	SNATIVEID sMapID(pNetMsg->wMapMID,pNetMsg->wMapSID);
	GLMapList::FIELDMAP MapsList = m_sMapList.GetMapList ();
	GLMapList::FIELDMAP_ITER iter = MapsList.find ( sMapID.dwID );
	if ( iter==MapsList.end() ) return FALSE;	

	GLMSG::SNET_GM_MOB_DEL_EX_FLD NetMsgFld;
	NetMsgFld.wMobMID  = pNetMsg->wMobMID;
	NetMsgFld.wMobSID  = pNetMsg->wMobSID;
	NetMsgFld.wMapMID  = pNetMsg->wMapMID;
	NetMsgFld.wMapSID  = pNetMsg->wMapSID;
	
	if ( pNetMsg->bThisChannel ) SENDTOCHANNEL ( &NetMsgFld, pMyChar->m_nChannel );
	else						 SENDTOALLCHANNEL ( &NetMsgFld );

	CDebugSet::ToFileWithTime ( "_gm_cmd.txt", "userid= %s (%d), charid= %s (%d), CMD=Delete Multiple CROW  MOB [MID:%d SID:%d] in MAP [MID:%d SID:%d]",
	pMyChar->m_szUserName,pMyChar->m_dwUserID,pMyChar->m_szName,pMyChar->m_dwCharID,pNetMsg->wMobMID,pNetMsg->wMobSID,pNetMsg->wMapMID,pNetMsg->wMapSID );

	return TRUE;
}

BOOL GLAgentServer::MsgGmDelMob( NET_MSG_GENERIC* nmg, DWORD dwClientID, DWORD dwGaeaID )
{
	PGLCHARAG pMyChar = GetChar ( dwGaeaID );
	if ( !pMyChar )							return FALSE;
	if ( UserPrivilegeRank(pMyChar->m_dwUserLvl) < USER_MASTER )	return FALSE;

	GLMSG::SNET_GM_MOB_DEL* pNetMsg = (GLMSG::SNET_GM_MOB_DEL*) nmg;

	GLMSG::SNET_GM_MOB_DEL_FLD NetMsgFld;
	NetMsgFld.dwGaeaID	= dwGaeaID;
	NetMsgFld.sMobID	= pNetMsg->sMobID;
	NetMsgFld.bMaterial	= pNetMsg->bMaterial;

	SENDTOALLCHANNEL ( &NetMsgFld );

	CDebugSet::ToFileWithTime ( "_gm_cmd.txt", "userid= %s (%d), charid= %s (%d), CMD=Delete Single CROW  MOB [MID:%d SID:%d]",
	pMyChar->m_szUserName,pMyChar->m_dwUserID,pMyChar->m_szName,pMyChar->m_dwCharID,pNetMsg->sMobID.wMainID,pNetMsg->sMobID.wSubID);

	return TRUE;
}

BOOL GLAgentServer::MsgGmMobLevel ( NET_MSG_GENERIC* nmg, DWORD dwClientID, DWORD dwGaeaID )
{
	PGLCHARAG pCHAR = GetChar ( dwGaeaID );
	if ( !pCHAR )							return FALSE;
	if ( UserPrivilegeRank(pCHAR->m_dwUserLvl) < USER_GM1 )	return FALSE;

	SENDTOALLCHANNEL ( nmg );

	CDebugSet::ToFileWithTime ( "_gm_cmd.txt", "userid= %s (%d), charid= %s (%d), Call Level File",
	pCHAR->m_szUserName,pCHAR->m_dwUserID,pCHAR->m_szName,pCHAR->m_dwCharID );

	return TRUE;
}

BOOL GLAgentServer::MsgGmMobLevelClear ( NET_MSG_GENERIC* nmg, DWORD dwClientID, DWORD dwGaeaID )
{
	PGLCHARAG pCHAR = GetChar ( dwGaeaID );
	if ( !pCHAR )							return FALSE;
	if ( UserPrivilegeRank(pCHAR->m_dwUserLvl) < USER_GM1 )	return FALSE;

	SENDTOALLCHANNEL ( nmg );

	CDebugSet::ToFileWithTime ( "_gm_cmd.txt", "userid= %s (%d), charid= %s (%d), Unload Level File",
	pCHAR->m_szUserName,pCHAR->m_dwUserID,pCHAR->m_szName,pCHAR->m_dwCharID );

	return TRUE;
}

BOOL GLAgentServer::MsgGmWhereNPC ( NET_MSG_GENERIC* nmg, DWORD dwClientID, DWORD dwGaeaID )
{
	PGLCHARAG pCHAR = GetChar ( dwGaeaID );
	if ( !pCHAR )							return FALSE;
	if ( UserPrivilegeRank(pCHAR->m_dwUserLvl) < USER_MASTER )	return FALSE;

	GLMSG::SNET_GM_WHERE_NPC* pNetMsg = (GLMSG::SNET_GM_WHERE_NPC*) nmg;

	GLMSG::SNET_GM_WHERE_NPC_FLD NetMsgFld;

	NetMsgFld.nidNPC   = pNetMsg->nidNPC;
	NetMsgFld.dwGaeaID = dwGaeaID;
	SENDTOALLCHANNEL ( &NetMsgFld );

	CDebugSet::ToFileWithTime ( "_gm_cmd.txt", "userid= %s (%d), charid= %s (%d), Search Crow Position  MID:%d SID:%d",
	pCHAR->m_szUserName,pCHAR->m_dwUserID,pCHAR->m_szName,pCHAR->m_dwCharID,pNetMsg->nidNPC.wMainID,pNetMsg->nidNPC.wSubID );

	return TRUE;
}


// *****************************************************
// Desc: ģ����ġ Ȯ���� �ʵ弭���� �̵� ��û (field->Agent)
// *****************************************************
BOOL GLAgentServer::Msg2FriendAG ( NET_MSG_GENERIC* nmg )
{
	GLMSG::SNETPC_2_FRIEND_AG *pNetMsg = (GLMSG::SNETPC_2_FRIEND_AG *) nmg;
	GLMSG::SNETPC_2_FRIEND_FB NetMsgFB;

	PGLCHARAG pCHAR = GetCharID ( pNetMsg->dwCOMMAND_CHARID );
	if ( !pCHAR )	return FALSE;

	if ( pNetMsg->emFB==EM2FRIEND_FB_OK )
	{
		GLMSG::SNETPC_2_FRIEND_FLD NetMsgFld;
		NetMsgFld.sFriendMapID = pNetMsg->sFriendMapID;
		NetMsgFld.vFriendPos = pNetMsg->vFriendPos;
		NetMsgFld.wItemPosX = pNetMsg->wItemPosX;
		NetMsgFld.wItemPosY = pNetMsg->wItemPosY;
		SENDTOFIELD ( pCHAR->m_dwClientID, &NetMsgFld );
	}
	else
	{
		//	Note : ģ������ �̵� ���� ��ȯ.
		NetMsgFB.emFB = pNetMsg->emFB;
		SENDTOCLIENT ( pCHAR->m_dwClientID, &NetMsgFB );
	}

	return TRUE;
}

/*dmk14 fast teleport fix*/
void GLAgentServer::Do2FriendReq( DWORD dwGaeaID , DWORD dwFriendID, WORD wPosX, WORD wPosY )
{
	GLMSG::SNETPC_2_FRIEND_FB NetMsgFB;

	PGLCHARAG pMyChar = GetChar ( dwGaeaID );
	if ( !pMyChar )							return;

	DWORD dwClientID = pMyChar->m_dwClientID; 
	PGLCHARAG pCHAR_FRIEND = GetCharID ( pMyChar->m_dwFriendID );
	if ( !pCHAR_FRIEND )
	{
		NetMsgFB.emFB = EM2FRIEND_FB_FRIEND_CONDITION;
		SENDTOCLIENT ( dwClientID, &NetMsgFB );
		return;
	}

	GLCHARAG_DATA::MAPFRIEND_ITER pos = pCHAR_FRIEND->m_mapFriend.find( pMyChar->m_szName );
	if ( pos==pCHAR_FRIEND->m_mapFriend.end() )
	{
		NetMsgFB.emFB = EM2FRIEND_FB_FAIL;
		SENDTOCLIENT ( dwClientID, &NetMsgFB );
		return;
	}	
	SFRIEND &sFRIEND2 = (*pos).second;

	if( sFRIEND2.IsBLOCK() )
	{
		NetMsgFB.emFB = EM2FRIEND_FB_FRIEND_BLOCK;
		SENDTOCLIENT ( dwClientID, &NetMsgFB );
		return;
	}

	if( sFRIEND2.IsOFF() )
	{
		NetMsgFB.emFB = EM2FRIEND_FB_FRIEND_OFF;
		SENDTOCLIENT ( dwClientID, &NetMsgFB );
		return;
	}

	if ( pCHAR_FRIEND->m_dwCurFieldSvr==FIELDSERVER_MAX )
	{
		NetMsgFB.emFB = EM2FRIEND_FB_FRIEND_CONDITION;
		SENDTOCLIENT ( dwClientID, &NetMsgFB );
		return;
	}

	if ( pCHAR_FRIEND->m_nChannel!=pMyChar->m_nChannel )
	{
		NetMsgFB.emFB = EM2FRIEND_FB_FRIEND_CHANNEL;
		SENDTOCLIENT ( dwClientID, &NetMsgFB );
		return;
	}

	GLMSG::SNETPC_2_FRIEND_CK NetMsgCK;
	NetMsgCK.dwCOMMAND_CHARID = pMyChar->m_dwCharID;
	NetMsgCK.dwFRIEND_CHARID = pCHAR_FRIEND->m_dwCharID;
	NetMsgCK.wItemPosX = wPosX;
	NetMsgCK.wItemPosY = wPosY;
	SENDTOFIELDSVR ( pCHAR_FRIEND->m_nChannel, pCHAR_FRIEND->m_dwCurFieldSvr, &NetMsgCK );
}
// *****************************************************
// Desc: ģ���̵� ��û ó��
// *****************************************************
BOOL GLAgentServer::Msg2FriendReq ( NET_MSG_GENERIC* nmg, DWORD dwClientID, DWORD dwGaeaID )
{
	GLMSG::SNETPC_2_FRIEND_REQ* pNetMsg = (GLMSG::SNETPC_2_FRIEND_REQ*) nmg;
	GLMSG::SNETPC_2_FRIEND_FB NetMsgFB;

	PGLCHARAG pMyChar = GetChar ( dwGaeaID );
	if ( !pMyChar )							return FALSE;

	GLCHARAG_DATA::MAPFRIEND_ITER pos = pMyChar->m_mapFriend.find ( pNetMsg->szFRIEND_NAME );
	if ( pos==pMyChar->m_mapFriend.end() )
	{
		NetMsgFB.emFB = EM2FRIEND_FB_FAIL;
		SENDTOCLIENT ( dwClientID, &NetMsgFB );
		return FALSE;
	}

//	SFRIEND * pFRIEND = (*pos).second;
//	if( !pFRIEND ) return FALSE;
	SFRIEND &sFRIEND = (*pos).second;


	if ( !sFRIEND.bONLINE )
//	if ( !pFRIEND->bONLINE )
	{
		NetMsgFB.emFB = EM2FRIEND_FB_FRIEND_CONDITION;
		SENDTOCLIENT ( dwClientID, &NetMsgFB );
		return FALSE;
	}

//	PGLCHARAG pCHAR_FRIEND = GetCharID ( pFRIEND->nCharID );
	PGLCHARAG pCHAR_FRIEND = GetCharID ( sFRIEND.nCharID );
	if ( !pCHAR_FRIEND )
	{
		NetMsgFB.emFB = EM2FRIEND_FB_FRIEND_CONDITION;
		SENDTOCLIENT ( dwClientID, &NetMsgFB );
		return FALSE;
	}

	// Memo : ��밡 ���� �����߰ų� ������ �����̸� �̵��� ��ҵȴ�.
	//
	pos = pCHAR_FRIEND->m_mapFriend.find( pMyChar->m_szName );
	if ( pos==pCHAR_FRIEND->m_mapFriend.end() )
	{
		NetMsgFB.emFB = EM2FRIEND_FB_FAIL;
		SENDTOCLIENT ( dwClientID, &NetMsgFB );
		return FALSE;
	}	

	SFRIEND &sFRIEND2 = (*pos).second;
//	if( !pMe ) return FALSE;

	if( sFRIEND2.IsBLOCK() )
	{
		NetMsgFB.emFB = EM2FRIEND_FB_FRIEND_BLOCK;
		SENDTOCLIENT ( dwClientID, &NetMsgFB );
		return FALSE;
	}

	if( sFRIEND2.IsOFF() )
	{
		NetMsgFB.emFB = EM2FRIEND_FB_FRIEND_OFF;
		SENDTOCLIENT ( dwClientID, &NetMsgFB );
		return FALSE;
	}

	if ( pCHAR_FRIEND->m_dwCurFieldSvr==FIELDSERVER_MAX )
	{
		NetMsgFB.emFB = EM2FRIEND_FB_FRIEND_CONDITION;
		SENDTOCLIENT ( dwClientID, &NetMsgFB );
		return FALSE;
	}

	if ( pCHAR_FRIEND->m_nChannel!=pMyChar->m_nChannel )
	{
		NetMsgFB.emFB = EM2FRIEND_FB_FRIEND_CHANNEL;
		SENDTOCLIENT ( dwClientID, &NetMsgFB );
		return FALSE;
	}

	/*dmk14 fast teleport fix*/
	pMyChar->m_bStartTeleport = TRUE;
	pMyChar->m_dwFriendID = pCHAR_FRIEND->m_dwCharID;
	pMyChar->m_wItemX = pNetMsg->wItemPosX;
	pMyChar->m_wItemY = pNetMsg->wItemPosY;
	//	Note : ģ���� ��ġ ���� ��û.
	/*
	GLMSG::SNETPC_2_FRIEND_CK NetMsgCK;
	NetMsgCK.dwCOMMAND_CHARID = pMyChar->m_dwCharID;
	NetMsgCK.dwFRIEND_CHARID = pCHAR_FRIEND->m_dwCharID;
	NetMsgCK.wItemPosX = pNetMsg->wItemPosX;
	NetMsgCK.wItemPosY = pNetMsg->wItemPosY;
	SENDTOFIELDSVR ( pCHAR_FRIEND->m_nChannel, pCHAR_FRIEND->m_dwCurFieldSvr, &NetMsgCK );
	*/

	return TRUE;
}




// *****************************************************
// Desc: ������ ĳ������ �ӼӸ��� ����´�.
// *****************************************************
BOOL GLAgentServer::MsgGetWhisperMsg( NET_MSG_GENERIC* nmg, DWORD dwClientID, DWORD dwGaeaID )
{
	GLMSG::SNETPC_GM_GETWHISPERMSG* pNetMsg = (GLMSG::SNETPC_GM_GETWHISPERMSG*) nmg;

	PGLCHARAG pMyChar = GetChar( dwGaeaID );
	if( !pMyChar ) return FALSE;

	if( UserPrivilegeRank(pMyChar->m_dwUserLvl) < USER_GM1 )
	{
		return FALSE;
	}


	if( strlen( pNetMsg->szNAME ) != 0 )
	{
		PGLCHARAG pTo_CHAR;
		pTo_CHAR = GetChar( pNetMsg->szNAME );
		if( pTo_CHAR )
		{		
			UINT i; 
			bool bAdd = TRUE;
			for( i = 0; i < pTo_CHAR->m_vecGetWhisperList.size(); i++ )
			{
				if( dwClientID == pTo_CHAR->m_vecGetWhisperList[i].dwClientID &&
					dwGaeaID == pTo_CHAR->m_vecGetWhisperList[i].dwGaeaID )
				{
					bAdd = FALSE; break;
				}
			}
			if( bAdd )
			{
				SGETWHISPERLIST WhisperList;
				WhisperList.dwClientID = dwClientID;
				WhisperList.dwGaeaID   = dwGaeaID;
				pTo_CHAR->m_vecGetWhisperList.push_back( WhisperList );

				pMyChar->m_GmWhisperList.dwGaeaID   = pTo_CHAR->m_dwGaeaID;
				pMyChar->m_GmWhisperList.dwClientID = pTo_CHAR->m_dwClientID;
				pMyChar->m_bViewWhisperMSG			= TRUE;
			}
		}
	}else{
		pMyChar->m_bViewWhisperMSG = FALSE;
	}
	return TRUE;
}

// *****************************************************
// Desc: ������ �ɸ��� ��ġ�� �̵�
// *****************************************************
BOOL GLAgentServer::MsgMove2Char ( NET_MSG_GENERIC* nmg, DWORD dwClientID, DWORD dwGaeaID )
{
	GLMSG::SNETPC_GM_MOVE2CHAR* pNetMsg = (GLMSG::SNETPC_GM_MOVE2CHAR*) nmg;
	GLMSG::SNETPC_GM_MOVE2CHAR_FB NetMsgFB;

	PGLCHARAG pMyChar = GetChar ( dwGaeaID );
	if ( !pMyChar )							return FALSE;

	if ( UserPrivilegeRank(pMyChar->m_dwUserLvl) < USER_GM3 )
	{
		NetMsgFB.emFB = EMGM_MOVE2CHAR_FB_FAIL;
		SENDTOCLIENT ( dwClientID, &NetMsgFB );
		return FALSE;
	}

	PGLCHARAG pTO_CHAR;;

	if ( pNetMsg->dwCHARID != 0 )
	{
		pTO_CHAR = GetCharID ( pNetMsg->dwCHARID );
	}
	else
	{
		pTO_CHAR = GetChar ( pNetMsg->szNAME );
	}

	if ( !pTO_CHAR )
	{
		NetMsgFB.emFB = EMGM_MOVE2CHAR_FB_FAIL;
		SENDTOCLIENT ( dwClientID, &NetMsgFB );
		return FALSE;
	}

	if ( pTO_CHAR->m_dwCurFieldSvr==FIELDSERVER_MAX )
	{
		NetMsgFB.emFB = EMGM_MOVE2CHAR_FB_TO_CONDITION;
		SENDTOCLIENT ( dwClientID, &NetMsgFB );
		return FALSE;
	}

	if ( pTO_CHAR->m_nChannel!=pMyChar->m_nChannel )
	{
		NetMsgFB.emFB = EMGM_MOVE2CHAR_FB_CHANNEL;
		NetMsgFB.nChannel = pTO_CHAR->m_nChannel;
		SENDTOCLIENT ( dwClientID, &NetMsgFB );
		return FALSE;
	}

	//	Note : ģ���� ��ġ ���� ��û.
	GLMSG::SNETPC_GM_MOVE2CHAR_POS NetMsgCK;
	NetMsgCK.dwCOMMAND_CHARID = pMyChar->m_dwCharID;
	NetMsgCK.dwTO_CHARID = pTO_CHAR->m_dwCharID;
	SENDTOFIELDSVR ( pTO_CHAR->m_nChannel, pTO_CHAR->m_dwCurFieldSvr, &NetMsgCK );

	return TRUE;
}

// *****************************************************
// Desc: ���� ä�� ���� ó�� (User Account)
// *****************************************************
BOOL GLAgentServer::MsgGmChatBlockUA ( NET_MSG_GENERIC* nmg, DWORD dwClientID, DWORD dwGaeaID )
{
	PGLCHARAG pMyChar = GetChar ( dwGaeaID );
	if ( !pMyChar )							return FALSE;
	if ( UserPrivilegeRank(pMyChar->m_dwUserLvl) < USER_MASTER )	return FALSE;

	GLMSG::SNET_GM_CHAT_BLOCK_UACCOUNT *pNetMsg = (GLMSG::SNET_GM_CHAT_BLOCK_UACCOUNT *) nmg;
	GLMSG::SNET_GM_CHAT_BLOCK_FB NetMsgFB;

	PGLCHARAG pCHAR = GetCharUA ( pNetMsg->szUACCOUNT );
	// �������� �ƴҰ��
	if ( !pCHAR )
	{
		NetMsgFB.bBLOCK = false;
		StringCchCopy ( NetMsgFB.szUACCOUNT, USR_ID_LENGTH+1, pNetMsg->szUACCOUNT );
		SENDTOCLIENT ( dwClientID, &NetMsgFB );

		// ä�ú��� ������ DB�� �����Ѵ�.

		return FALSE;
	}

	if ( pNetMsg->dwBLOCK_MINUTE!=0 )
	{
		//	�����ð� ����.
		CTime cBLOCK = CTime::GetCurrentTime();
		CTimeSpan cSPAN(0,0,pNetMsg->dwBLOCK_MINUTE,0);
		cBLOCK += cSPAN;

		pCHAR->m_tCHATBLOCK = cBLOCK.GetTime();
	}
	else
	{
		//	�����ð� ����.
		pCHAR->m_tCHATBLOCK = 0;
	}

	//	DB�� ����.
	CSetChatBlockTime *pDbAction = new CSetChatBlockTime(pCHAR->m_dwUserID,pCHAR->m_tCHATBLOCK);
	if ( GetDBMan() )	GetDBMan()->AddJob ( pDbAction );

	//	FLD�� �˸�.
	GLMSG::SNET_GM_CHAT_BLOCK_FLD NetMsgFLD;
	NetMsgFLD.dwCHARID = pCHAR->m_dwCharID;
	NetMsgFLD.dwBLOCK_MINUTE = pNetMsg->dwBLOCK_MINUTE;
	SENDTOALLCHANNEL(&NetMsgFLD);

	//	FB.
	NetMsgFB.bBLOCK = true;
	NetMsgFB.dwBLOCK_MINUTE = pNetMsg->dwBLOCK_MINUTE;
	StringCchCopy ( NetMsgFB.szCHARNAME, CHAR_SZNAME, pCHAR->m_szName );
	StringCchCopy ( NetMsgFB.szUACCOUNT, USR_ID_LENGTH+1, pCHAR->m_szUserName );
	SENDTOCLIENT ( dwClientID, &NetMsgFB );

	CDebugSet::ToFileWithTime ( "_gm_cmd.txt", "userid= %s (%d), charid= %s (%d), CMD= CHATBLOCK[A] userid= %s (%d), charid= %s (%d) in %d Minutes",
	pMyChar->m_szUserName,pMyChar->m_dwUserID,pMyChar->m_szName,pMyChar->m_dwCharID,pCHAR->m_szUserName,pCHAR->m_dwUserID,pCHAR->m_szName,pCHAR->m_dwCharID,pNetMsg->dwBLOCK_MINUTE );

	return TRUE;
}

// *****************************************************
// Desc: ���� ä�� ���� ó�� (ĳ���͸�)
// *****************************************************
BOOL GLAgentServer::MsgGmChatBlockCN ( NET_MSG_GENERIC* nmg, DWORD dwClientID, DWORD dwGaeaID )
{
	PGLCHARAG pMyChar = GetChar ( dwGaeaID );
	if ( !pMyChar )							return FALSE;
	if ( UserPrivilegeRank(pMyChar->m_dwUserLvl) < USER_MASTER )	return FALSE;

	GLMSG::SNET_GM_CHAT_BLOCK_CHARNAME *pNetMsg = (GLMSG::SNET_GM_CHAT_BLOCK_CHARNAME *) nmg;
	GLMSG::SNET_GM_CHAT_BLOCK_FB NetMsgFB;

	PGLCHARAG pCHAR = GetChar ( pNetMsg->szCHARNAME );
	// �������� �ƴҰ��
	if ( !pCHAR )
	{
		NetMsgFB.bBLOCK = false;
		StringCchCopy ( NetMsgFB.szUACCOUNT, USR_ID_LENGTH+1, pNetMsg->szCHARNAME );
		SENDTOCLIENT ( dwClientID, &NetMsgFB );

		// ä�ú��� ������ DB�� �����Ѵ�.
		

		return FALSE;
	}

	if ( pNetMsg->dwBLOCK_MINUTE!=0 )
	{
		//	�����ð� ����.
		CTime cBLOCK = CTime::GetCurrentTime();
		CTimeSpan cSPAN(0,0,pNetMsg->dwBLOCK_MINUTE,0);
		cBLOCK += cSPAN;

		pCHAR->m_tCHATBLOCK = cBLOCK.GetTime();
	}
	else
	{
		//	�����ð� ����.
		pCHAR->m_tCHATBLOCK = 0;
	}

	//	DB�� ����.
	CSetChatBlockTime *pDbAction = new CSetChatBlockTime(pCHAR->m_dwUserID,pCHAR->m_tCHATBLOCK);
	if ( GetDBMan() )	GetDBMan()->AddJob ( pDbAction );

	//	FLD�� �˸�.
	GLMSG::SNET_GM_CHAT_BLOCK_FLD NetMsgFLD;
	NetMsgFLD.dwCHARID = pCHAR->m_dwCharID;
	NetMsgFLD.dwBLOCK_MINUTE = pNetMsg->dwBLOCK_MINUTE;
	SENDTOALLCHANNEL(&NetMsgFLD);

	//	FB.
	NetMsgFB.bBLOCK = true;
	NetMsgFB.dwBLOCK_MINUTE = pNetMsg->dwBLOCK_MINUTE;
	StringCchCopy ( NetMsgFB.szCHARNAME, CHAR_SZNAME, pCHAR->m_szName );
	StringCchCopy ( NetMsgFB.szUACCOUNT, USR_ID_LENGTH+1, pCHAR->m_szUserName );
	SENDTOCLIENT ( dwClientID, &NetMsgFB );

	CDebugSet::ToFileWithTime ( "_gm_cmd.txt", "userid= %s (%d), charid= %s (%d), CMD= CHATBLOCK[B] userid= %s (%d), charid= %s (%d) in %d Minutes",
	pMyChar->m_szUserName,pMyChar->m_dwUserID,pMyChar->m_szName,pMyChar->m_dwCharID,pCHAR->m_szUserName,pCHAR->m_dwUserID,pCHAR->m_szName,pCHAR->m_dwCharID,pNetMsg->dwBLOCK_MINUTE );

	return TRUE;
}

BOOL GLAgentServer::MsgGmChatBlockCI ( NET_MSG_GENERIC* nmg, DWORD dwClientID, DWORD dwGaeaID )
{
	PGLCHARAG pMyChar = GetChar ( dwGaeaID );
	if ( !pMyChar )							return FALSE;
	if ( UserPrivilegeRank(pMyChar->m_dwUserLvl) < USER_MASTER )	return FALSE;

	GLMSG::SNET_GM_CHAT_BLOCK_CHARID *pNetMsg = (GLMSG::SNET_GM_CHAT_BLOCK_CHARID *) nmg;
	GLMSG::SNET_GM_CHAT_BLOCK_FB NetMsgFB;

	PGLCHARAG pCHAR = GetCharID ( pNetMsg->dwCHARID );
	if ( !pCHAR )
	{
		NetMsgFB.bBLOCK = false;
		StringCchCopy ( NetMsgFB.szUACCOUNT, USR_ID_LENGTH+1, "notfound" );
		SENDTOCLIENT ( dwClientID, &NetMsgFB );
		return FALSE;
	}

	if ( pNetMsg->dwBLOCK_MINUTE!=0 )
	{
		//	�����ð� ����.
		pCHAR->m_tCHATBLOCK;

		CTime cBLOCK = CTime::GetCurrentTime();
		CTimeSpan cSPAN(0,0,pNetMsg->dwBLOCK_MINUTE,0);
		cBLOCK += cSPAN;

		pCHAR->m_tCHATBLOCK = cBLOCK.GetTime();
	}
	else
	{
		//	�����ð� ����.
		pCHAR->m_tCHATBLOCK = 0;
	}

	//	DB�� ����.
	CSetChatBlockTime *pDbAction = new CSetChatBlockTime(pCHAR->m_dwUserID,pCHAR->m_tCHATBLOCK);
	if ( GetDBMan() )	GetDBMan()->AddJob ( pDbAction );

	//	FLD�� �˸�.
	GLMSG::SNET_GM_CHAT_BLOCK_FLD NetMsgFLD;
	NetMsgFLD.dwCHARID = pCHAR->m_dwCharID;
	NetMsgFLD.dwBLOCK_MINUTE = pNetMsg->dwBLOCK_MINUTE;
	SENDTOALLCHANNEL(&NetMsgFLD);

	//	FB.
	NetMsgFB.bBLOCK = true;
	NetMsgFB.dwBLOCK_MINUTE = pNetMsg->dwBLOCK_MINUTE;
	StringCchCopy ( NetMsgFB.szCHARNAME, CHAR_SZNAME, pCHAR->m_szName );
	StringCchCopy ( NetMsgFB.szUACCOUNT, USR_ID_LENGTH+1, pCHAR->m_szUserName );
	SENDTOCLIENT ( dwClientID, &NetMsgFB );

	CDebugSet::ToFileWithTime ( "_gm_cmd.txt", "userid= %s (%d), charid= %s (%d), CMD= CHATBLOCK[C] userid= %s (%d), charid= %s (%d) in %d Minutes",
	pMyChar->m_szUserName,pMyChar->m_dwUserID,pMyChar->m_szName,pMyChar->m_dwCharID,pCHAR->m_szUserName,pCHAR->m_dwUserID,pCHAR->m_szName,pCHAR->m_dwCharID,pNetMsg->dwBLOCK_MINUTE );

	return TRUE;
}

BOOL GLAgentServer::MsgGmWarningMSG ( NET_MSG_GENERIC* nmg, DWORD dwClientID, DWORD dwGaeaID )
{
	PGLCHARAG pMyChar = GetChar ( dwGaeaID );
	if ( !pMyChar )							return FALSE;
	if ( UserPrivilegeRank(pMyChar->m_dwUserLvl) < USER_GM1 )	return FALSE;

	GLMSG::SNET_GM_WARNING_MSG *pNetMsg = (GLMSG::SNET_GM_WARNING_MSG*) nmg;
	GLMSG::SNET_GM_WARNING_MSG_FLD NetMsgBrd;

	NetMsgBrd.dwGaeaID = dwGaeaID;
	NetMsgBrd.bOn = pNetMsg->bOn;
	SENDTOALLCHANNEL ( &NetMsgBrd );

	return TRUE;
}

BOOL GLAgentServer::MsgUserCharInfo4NAME ( NET_MSG_GENERIC* nmg, DWORD dwClientID, DWORD dwGaeaID )
{
	PGLCHARAG pMyChar = GetChar ( dwGaeaID );
	if ( !pMyChar )							return FALSE;

	GLMSG::SNET_USER_CHAR_INFO_4NAME *pNetMsg = (GLMSG::SNET_USER_CHAR_INFO_4NAME *) nmg;
	GLMSG::SNET_USER_CHAR_INFO_AGT_FB NetMsgFB;

	PGLCHARAG pCHAR = GetChar ( pNetMsg->szCHARNAME );
	if ( !pCHAR )
	{
		StringCchCopy ( NetMsgFB.szCHARNAME, CHAR_SZNAME, "not found" );
		SENDTOCLIENT ( dwClientID, &NetMsgFB );

		return FALSE;
	}

	//	�ʵ忡 �� ���� ��û.
	GLMSG::SNET_USER_CHAR_INFO_FLD NetMsgFld;
	NetMsgFld.dwCHARID = pCHAR->m_dwCharID;
	NetMsgFld.dwCLIENTID_FB = dwClientID;
	SENDTOALLCHANNEL( &NetMsgFld );

	return TRUE;
}

BOOL GLAgentServer::MsgGmCharInfo4NAME ( NET_MSG_GENERIC* nmg, DWORD dwClientID, DWORD dwGaeaID )
{
	PGLCHARAG pMyChar = GetChar ( dwGaeaID );
	if ( !pMyChar )							return FALSE;
	if ( UserPrivilegeRank(pMyChar->m_dwUserLvl) < USER_MASTER )	return FALSE;

	GLMSG::SNET_GM_CHAR_INFO_4NAME *pNetMsg = (GLMSG::SNET_GM_CHAR_INFO_4NAME *) nmg;
	GLMSG::SNET_GM_CHAR_INFO_AGT_FB NetMsgFB;

	PGLCHARAG pCHAR = GetChar ( pNetMsg->szCHARNAME );
	if ( !pCHAR )
	{
		StringCchCopy ( NetMsgFB.szCHARNAME, CHAR_SZNAME, "notfound" );
		StringCchCopy ( NetMsgFB.szUACCOUNT, USR_ID_LENGTH+1, "notfound" );
		SENDTOCLIENT ( dwClientID, &NetMsgFB );
		return FALSE;
	}

	//	Ŭ���̾�Ʈ�� agt fb
	StringCchCopy ( NetMsgFB.szCHARNAME, CHAR_SZNAME, pCHAR->m_szName );
	StringCchCopy ( NetMsgFB.szUACCOUNT, USR_ID_LENGTH+1, pCHAR->m_szUserName );
	NetMsgFB.dwSERVER;
	NetMsgFB.dwCHANNEL = (DWORD) pCHAR->m_nChannel;
	NetMsgFB.dwCHARID = pCHAR->m_dwCharID;
	NetMsgFB.dwGAEAID = pCHAR->m_dwGaeaID;
	SENDTOCLIENT ( dwClientID, &NetMsgFB );

	//	�ʵ忡 �� ���� ��û.
	GLMSG::SNET_GM_CHAR_INFO_FLD NetMsgFld;
	NetMsgFld.dwCHARID = pCHAR->m_dwCharID;
	NetMsgFld.dwCLIENTID_FB = dwClientID;
	SENDTOALLCHANNEL ( &NetMsgFld );

	return TRUE;
}

BOOL GLAgentServer::MsgGmCharInfo4CID ( NET_MSG_GENERIC* nmg, DWORD dwClientID, DWORD dwGaeaID )
{
	PGLCHARAG pMyChar = GetChar ( dwGaeaID );
	if ( !pMyChar )							return FALSE;
	if ( UserPrivilegeRank(pMyChar->m_dwUserLvl) < USER_MASTER )	return FALSE;

	GLMSG::SNET_GM_CHAR_INFO_4CHARID *pNetMsg = (GLMSG::SNET_GM_CHAR_INFO_4CHARID *) nmg;
	GLMSG::SNET_GM_CHAR_INFO_AGT_FB NetMsgFB;

	PGLCHARAG pCHAR = GetCharID ( pNetMsg->dwCHARID );
	if ( !pCHAR )
	{
		StringCchCopy ( NetMsgFB.szCHARNAME, CHAR_SZNAME, "notfound" );
		StringCchCopy ( NetMsgFB.szUACCOUNT, USR_ID_LENGTH+1, "notfound" );
		SENDTOCLIENT ( dwClientID, &NetMsgFB );
		return FALSE;
	}

	//	Ŭ���̾�Ʈ�� agt fb
	StringCchCopy ( NetMsgFB.szCHARNAME, CHAR_SZNAME, pCHAR->m_szName );
	StringCchCopy ( NetMsgFB.szUACCOUNT, USR_ID_LENGTH+1, pCHAR->m_szUserName );
	NetMsgFB.dwSERVER;
	NetMsgFB.dwCHANNEL = (DWORD) pCHAR->m_nChannel;
	NetMsgFB.dwCHARID = pCHAR->m_dwCharID;
	NetMsgFB.dwGAEAID = pCHAR->m_dwGaeaID;
	SENDTOCLIENT ( dwClientID, &NetMsgFB );

	//	�ʵ忡 �� ���� ��û.
	GLMSG::SNET_GM_CHAR_INFO_FLD NetMsgFld;
	NetMsgFld.dwCHARID = pCHAR->m_dwCharID;
	NetMsgFld.dwCLIENTID_FB = dwClientID;
	SENDTOALLCHANNEL ( &NetMsgFld );

	return TRUE;
}

BOOL GLAgentServer::MsgGmCharInfoFldFB ( NET_MSG_GENERIC* nmg )
{
	GLMSG::SNET_GM_CHAR_INFO_FLD_FB *pNetMsg = (GLMSG::SNET_GM_CHAR_INFO_FLD_FB *) nmg;

	SENDTOCLIENT ( pNetMsg->dwCLIENTID_FB, pNetMsg );

	return TRUE;
}

BOOL GLAgentServer::MsgUserCharInfoFldFB ( NET_MSG_GENERIC* nmg )
{
	GLMSG::SNET_USER_CHAR_INFO_FLD_FB *pNetMsg = (GLMSG::SNET_USER_CHAR_INFO_FLD_FB *) nmg;

	SENDTOCLIENT ( pNetMsg->dwCLIENTID_FB, pNetMsg );

	return TRUE;
}

// *****************************************************
// Desc: �ɸ��� �̵��� �ʵ弭���� ��û
// *****************************************************
BOOL GLAgentServer::MsgMove2CharAG ( NET_MSG_GENERIC* nmg )
{
	GLMSG::SNETPC_GM_MOVE2CHAR_AG *pNetMsg = (GLMSG::SNETPC_GM_MOVE2CHAR_AG *) nmg;
	GLMSG::SNETPC_GM_MOVE2CHAR_FB NetMsgFB;

	PGLCHARAG pCHAR = GetCharID ( pNetMsg->dwCOMMAND_CHARID );
	if ( !pCHAR )	return FALSE;

	if ( pNetMsg->emFB==EMGM_MOVE2CHAR_FB_OK )
	{
		GLMSG::SNETPC_GM_MOVE2CHAR_FLD NetMsgFld;
		NetMsgFld.sToMapID = pNetMsg->sToMapID;
		NetMsgFld.vToPos = pNetMsg->vToPos;
		SENDTOFIELD ( pCHAR->m_dwClientID, &NetMsgFld );
	}
	else
	{
		//	Note : ģ������ �̵� ���� ��ȯ.
		NetMsgFB.emFB = pNetMsg->emFB;
		SENDTOCLIENT ( pCHAR->m_dwClientID, &NetMsgFB );
	}

	return TRUE;
}

BOOL GLAgentServer::MsgClubBattleRemainTime ( NET_MSG_GENERIC* nmg )
{
	GLMSG::SNETPC_SERVER_CLUB_BATTLE_REMAIN_AG* pNetMsg = 
		(GLMSG::SNETPC_SERVER_CLUB_BATTLE_REMAIN_AG*) nmg;

	PGLCHARAG pChar = GetChar ( pNetMsg->dwGaeaID );
	if ( pChar )
	{
		GLMSG::SNET_CLUB_BATTLE_REMAIN_BRD NetMsgBrd;
		NetMsgBrd.dwTime = GLGuidanceAgentMan().GetInstance().GetRemainTime ();
		SENDTOCLIENT ( pChar->m_dwClientID, &NetMsgBrd );
	}

	return TRUE;
}

BOOL GLAgentServer::MsgClubDeathMatchRemainTime ( NET_MSG_GENERIC* nmg )
{
	GLMSG::SNETPC_SERVER_CLUB_DEATHMATCH_REMAIN_AG* pNetMsg = 
		(GLMSG::SNETPC_SERVER_CLUB_DEATHMATCH_REMAIN_AG*) nmg;

	PGLCHARAG pChar = GetChar ( pNetMsg->dwGaeaID );
	if ( pChar )
	{
		GLMSG::SNET_CLUB_DEATHMATCH_REMAIN_BRD NetMsgBrd;
		NetMsgBrd.dwTime = GLClubDeathMatchAgentMan().GetInstance().GetRemainTime ();
		SENDTOCLIENT ( pChar->m_dwClientID, &NetMsgBrd );
	}

	return TRUE;
}


BOOL GLAgentServer::MsgPkStreakAnnouncerBrd ( NET_MSG_GENERIC* nmg )
{
	SENDTOALLCLIENT ( nmg );

	return TRUE;
}

BOOL GLAgentServer::MsgClubCDCertifyIngBrd ( NET_MSG_GENERIC* nmg )
{
	SENDTOALLCLIENT ( nmg );

	return TRUE;
}

BOOL GLAgentServer::MsgClubCDCertifyBrd ( NET_MSG_GENERIC* nmg )
{
	SENDTOALLCLIENT ( nmg );

	return TRUE;
}

BOOL GLAgentServer::MsgMarketOpenCheck ( NET_MSG_GENERIC* nmg, DWORD dwClientID, DWORD dwGaeaID )
{
	PGLCHARAG pMyChar = GetChar(dwGaeaID);

	if( pMyChar == NULL )
	{
		m_pConsoleMsg->Write( LOG_TEXT_CONSOLE, "%%%% Could not found Character..%d %%%%", dwGaeaID );
	}

	return TRUE;
}

BOOL GLAgentServer::MsgClubBattleKillUpdate ( NET_MSG_GENERIC* nmg )
{
	GLMSG::SNET_CLUB_BATTLE_KILL_UPDATE_AGT* pNetMsg = (GLMSG::SNET_CLUB_BATTLE_KILL_UPDATE_AGT*) nmg;

	GLCLUB* pClub = m_cClubMan.GetClub ( pNetMsg->dwClubID );
	if ( !pClub ) return FALSE;

	pClub->KillBattleClubMem( pNetMsg->dwBattleClubID, pNetMsg->wKillPoint );
	pClub->DeathBattleClubMem( pNetMsg->dwBattleClubID, pNetMsg->wDeathPoint );

	return TRUE;
}

BOOL GLAgentServer::MsgClubBattleLastKillUpdate( NET_MSG_GENERIC* nmg )
{
	GLMSG::SNET_CLUB_BATTLE_LAST_KILL_UPDATE_AGT* pNetMsg = (GLMSG::SNET_CLUB_BATTLE_LAST_KILL_UPDATE_AGT*) nmg;

	GLCLUB* pClub = m_cClubMan.GetClub ( pNetMsg->dwClubID_A );
	if ( !pClub ) return FALSE;

	pClub->SetLastBattlePoint( pNetMsg->dwClubID_B, pNetMsg->wKillPoint, pNetMsg->wDeathPoint );

	return TRUE;
}

BOOL GLAgentServer::MsgReqTaxi ( NET_MSG_GENERIC* nmg, DWORD dwClientID, DWORD dwGaeaID )
{
	GLMSG::SNETPC_REQ_TAXI* pNetMsg = (GLMSG::SNETPC_REQ_TAXI*)nmg;

	GLMSG::SNETPC_REQ_TAXI_FB NetMsgFB;

	PGLCHARAG pMyChar = GetChar(dwGaeaID);
	if ( !pMyChar ) return FALSE;

	// ������ �˻�
	STAXI_MAP* pTaxiMap = GLTaxiStation::GetInstance().GetTaxiMap ( pNetMsg->dwSelectMap );
	if ( !pTaxiMap )
	{
		NetMsgFB.emFB = EMTAXI_TAKE_MAPFAIL;
		SENDTOCLIENT ( dwClientID, &NetMsgFB );
		return FALSE;
	}

	// ������ �˻�
	STAXI_STATION* pStation = pTaxiMap->GetStation( pNetMsg->dwSelectStop );
	if ( !pStation )
	{
		NetMsgFB.emFB = EMTAXI_TAKE_STATIONFAIL;
		SENDTOCLIENT ( dwClientID, &NetMsgFB );
		return FALSE;
	}
	
	SNATIVEID sMAPID(pStation->dwMAPID);

	if ( sMAPID==SNATIVEID(false) )
	{
		NetMsgFB.emFB = EMTAXI_TAKE_MAPFAIL;
		SENDTOCLIENT ( dwClientID, &NetMsgFB );
		return FALSE;
	}

	DWORD dwFieldServer = GetFieldServer( sMAPID );
	if ( dwFieldServer == FIELDSERVER_MAX )
	{
		NetMsgFB.emFB = EMTAXI_TAKE_MAPFAIL;
		SENDTOCLIENT ( dwClientID, &NetMsgFB );
		return FALSE;
	}

	// ���� �ʵ��̸� �׳� ������
	// �ٸ� �ʵ��̸� ��ǥ�� ���ؼ� �����ش�.
	if ( dwFieldServer == pMyChar->m_dwCurFieldSvr )
	{
		SENDTOFIELD( dwClientID, pNetMsg );
	}
	else
	{
		GLMSG::SNETPC_REQ_TAXI_NPCPOS NetMsgPos;
		NetMsgPos.dwSelectMap = pNetMsg->dwSelectMap;
		NetMsgPos.dwSelectStop = pNetMsg->dwSelectStop;
		NetMsgPos.dwGaeaID = pNetMsg->dwGaeaID;
		NetMsgPos.wPosX = pNetMsg->wPosX;
		NetMsgPos.wPosY = pNetMsg->wPosY;

		SENDTOFIELDSVR( pMyChar->m_nChannel, dwFieldServer, &NetMsgPos );
	}

	return TRUE;
}

BOOL GLAgentServer::MsgReqTaxiNpcPos ( NET_MSG_GENERIC* nmg )
{
	GLMSG::SNETPC_REQ_TAXI_NPCPOS_FB* pNetMsg = (GLMSG::SNETPC_REQ_TAXI_NPCPOS_FB*)nmg;
	GLMSG::SNETPC_REQ_TAXI_FB NetMsgFB;

	PGLCHARAG pMyChar = GetChar(pNetMsg->dwGaeaID);
	if ( !pMyChar )
	{
		return FALSE;
	}

	if ( pNetMsg->vPos == D3DXVECTOR3(FLT_MAX,FLT_MAX,FLT_MAX) )
	{
		NetMsgFB.emFB = EMTAXI_TAKE_NPCFAIL;
		SENDTOCLIENT ( pMyChar->m_dwClientID, &NetMsgFB );
		return FALSE;
	}
	


	GLMSG::SNETPC_REQ_TAXI NetMsg;
	NetMsg.dwSelectMap = pNetMsg->dwSelectMap;
	NetMsg.dwSelectStop = pNetMsg->dwSelectStop;
	NetMsg.wPosX = pNetMsg->wPosX;
	NetMsg.wPosY = pNetMsg->wPosY;
	NetMsg.dwGaeaID = pNetMsg->dwGaeaID;
	NetMsg.vPos = pNetMsg->vPos;
	
	SENDTOFIELD( pMyChar->m_dwClientID, &NetMsg );

	return TRUE;
}

BOOL GLAgentServer::MsgNpcCommission( NET_MSG_GENERIC* nmg, DWORD dwClientID)
{
	GLMSG::SNET_INVEN_NPC_COMMISSION* pNetMsg = (GLMSG::SNET_INVEN_NPC_COMMISSION*)nmg;
	GLMSG::SNET_INVEN_NPC_COMMISSION_FB NetMsgFB;

	NetMsgFB.dwCharID = pNetMsg->dwCharID;
	NetMsgFB.dwUserID = pNetMsg->dwUserID;
	NetMsgFB.lnCommission = pNetMsg->lnCommission;

	PGLCHARAG pChar = GetCharID(pNetMsg->dwCharID);	

	//	ĳ���Ͱ� �������϶� ( Ÿ�ʵ忡 �ִ� ��Ȳ ) 
	//	���������϶� �ʵ忡 ������ ��û�Ѵ�.
	if ( pChar )
	{
		NetMsgFB.emFB = EMREQ_NPC_COMMISSION_CHAR;		
		SENDTOFIELDSVR( pChar->m_nChannel, pChar->m_dwCurFieldSvr, &NetMsgFB );
	}
	else
	{
		NetMsgFB.emFB = EMREQ_NPC_COMMISSION_DB;			
		SENDTOFIELDSVR(  pNetMsg->nCHANNEL, pNetMsg->dwFieldID, &NetMsgFB );
	}
	
	return TRUE;
}

HRESULT GLAgentServer::MsgProcess ( NET_MSG_GENERIC* nmg, DWORD dwClientID, DWORD dwGaeaID )
{
	/*ufdev anti wpe 15-06-69*/
	if ( !nmg )							return E_FAIL;
	if ( nmg->dwSize < sizeof(NET_MSG_GENERIC) || nmg->dwSize > NET_DATA_BUFSIZE ) return E_FAIL;

	if ( nmg->nType==(EMNET_MSG)NET_MSG_GCTRL_ABYSS_C2A_ENTER_REQ ||
		nmg->nType==(EMNET_MSG)NET_MSG_GCTRL_ABYSS_C2A_REJOIN_REQ ||
		nmg->nType==(EMNET_MSG)NET_MSG_GCTRL_ABYSS_C2A_INFO_REQ )
	{
		CDebugSet::ToFileWithTime("_abyssinvasion.txt","Agent raw receive type:%u size:%u client:%u gaea:%u",nmg->nType,nmg->dwSize,dwClientID,dwGaeaID);
	}
	switch ( nmg->nType )
	{
	default:										break;
	/////////////////////////////////////////////////////////////////////////////
	// LG-7 GlobalRanking
	case NET_MSG_GCTRL_REQ_GLOBAL_RANKING:				MsgReqGlobalRanking(nmg, dwClientID, dwGaeaID);	break;
	case NET_MSG_GCTRL_REQ_GLOBAL_RANKING_KILL_UPDATE:	MsgReqGlobalRankingKillUpdate(nmg);				break;
		/*9-30-23, Guild Real Time Update - ufdev*/
	case NET_MSG_GCTRL_REQ_GLOBAL_RANKING_GUILD_UPDATE:	MsgReqGlobalRankingGuildUpdate(nmg);			break;

	/*re-coded LG-7 Global Ranking by DevArt22*/
	case NET_MSG_GCTRL_REQ_GLOBAL_RANKING_BR_UPDATE:	MsgReqGlobalRankingKillUpdateBr(nmg);				break;
	case NET_MSG_GCTRL_REQ_GLOBAL_RANKING_SW_UPDATE:	MsgReqGlobalRankingKillUpdateSw(nmg);				break;
	case NET_MSG_GCTRL_REQ_GLOBAL_RANKING_AR_UPDATE:	MsgReqGlobalRankingKillUpdateAr(nmg);				break;
	case NET_MSG_GCTRL_REQ_GLOBAL_RANKING_SH_UPDATE:	MsgReqGlobalRankingKillUpdateSh(nmg);				break;
	case NET_MSG_GCTRL_REQ_GLOBAL_RANKING_EX_UPDATE:	MsgReqGlobalRankingKillUpdateEx(nmg);				break;
	case NET_MSG_GCTRL_REQ_GLOBAL_RANKING_SC_UPDATE:	MsgReqGlobalRankingKillUpdateSc(nmg);				break;
	case NET_MSG_GCTRL_REQ_GLOBAL_RANKING_AS_UPDATE:	MsgReqGlobalRankingKillUpdateAs(nmg);				break;
	case NET_MSG_GCTRL_REQ_GLOBAL_RANKING_RICH_UPDATE:	MsgReqGlobalRankingRichUpdate(nmg);				break;

		/* 7-3-23, pk resurrection - ufdev*/
	case NET_MSG_GCTRL_REQ_GLOBAL_RANKING_RESU_UPDATE:	MsgReqGlobalRankingResuUpdate(nmg);				break;
	case NET_MSG_GCTRL_PVP_CONTROL:
		{
			if(nmg->dwSize != sizeof(GLMSG::SNET_GM_PVP_CONTROL)) return E_FAIL;
            PGLCHARAG caller=GetChar(dwGaeaID);
            if(!caller || caller->m_dwClientID!=dwClientID || UserPrivilegeRank(caller->m_dwUserLvl)<USER_GM3) return E_FAIL;
            if(!caller->m_sensitiveGate.Allow(0,GetTickCount(),1000)) return E_FAIL;
            GLMSG::SNET_GM_PVP_CONTROL *pNetMsg = (GLMSG::SNET_GM_PVP_CONTROL*) nmg;
			switch ( pNetMsg->emType ) 
			{
			case PVP_CONTROL_TYPE_TW:
				{
					if ( GLPVPTyrannyAgent::GetInstance().IsBattle() )
					{
						GLPVPTyrannyAgent::GetInstance().SetEventState ( TYRANNY_STATE_REWARD );
					}
					else
					{
						if ( GLPVPTyrannyAgent::GetInstance().IsReward() )	GLPVPTyrannyAgent::GetInstance().SetEventState ( TYRANNY_STATE_ENDED );
						else if ( GLPVPTyrannyAgent::GetInstance().IsRegister() ) 	GLPVPTyrannyAgent::GetInstance().SetEventState ( TYRANNY_STATE_BATTLE );
						else GLPVPTyrannyAgent::GetInstance().SetEventState ( TYRANNY_STATE_REGISTER );
					}
				}
				break;
			case PVP_CONTROL_TYPE_SW:
				{
					if ( GLPVPSchoolWarsAgent::GetInstance().IsBattle() )
					{
						GLPVPSchoolWarsAgent::GetInstance().SetEventState ( SCHOOLWARS_STATE_REWARD );
					}
					else
					{
						if ( GLPVPSchoolWarsAgent::GetInstance().IsReward() )	GLPVPSchoolWarsAgent::GetInstance().SetEventState ( SCHOOLWARS_STATE_ENDED );
						else if ( GLPVPSchoolWarsAgent::GetInstance().IsRegister() ) 	GLPVPSchoolWarsAgent::GetInstance().SetEventState ( SCHOOLWARS_STATE_BATTLE );
						else GLPVPSchoolWarsAgent::GetInstance().SetEventState ( SCHOOLWARS_STATE_REGISTER );
					}
				}
				break;
			case PVP_CONTROL_TYPE_CW:
				{
					if ( !GLGuidanceAgentMan::GetInstance().IsBattle() )	GLGuidanceAgentMan::GetInstance().ControlPVP ( TRUE );
					else 	GLGuidanceAgentMan::GetInstance().ControlPVP ( FALSE );
				}
				break;
			case PVP_CONTROL_TYPE_CTF:
				{
					if ( GLPVPCaptureTheFlagAgent::GetInstance().IsBattle() )
					{
						GLPVPCaptureTheFlagAgent::GetInstance().SetEventState ( CAPTURE_THE_FLAG_STATE_REWARD );
					}
					else
					{
						if ( GLPVPCaptureTheFlagAgent::GetInstance().IsReward() )	GLPVPCaptureTheFlagAgent::GetInstance().SetEventState ( CAPTURE_THE_FLAG_STATE_ENDED );
						else if ( GLPVPCaptureTheFlagAgent::GetInstance().IsRegister() ) 	GLPVPCaptureTheFlagAgent::GetInstance().SetEventState ( CAPTURE_THE_FLAG_STATE_BATTLE );
						else GLPVPCaptureTheFlagAgent::GetInstance().SetEventState ( CAPTURE_THE_FLAG_STATE_REGISTER );
					}
				}
				break;
			case PVP_CONTROL_TYPE_CDM:
				{
					if ( !GLClubDeathMatchAgentMan::GetInstance().IsBattle() )	GLClubDeathMatchAgentMan::GetInstance().ControlPVP ( TRUE );
					else 	GLClubDeathMatchAgentMan::GetInstance().ControlPVP ( FALSE );
				}
				break;

			/*ufdev emperium 22-07-69*/
			case PVP_CONTROL_TYPE_EMP:
				{
					if ( GLPVPEmperiumAgent::GetInstance().IsBattle() )
					{
						GLPVPEmperiumAgent::GetInstance().SetEventState ( EMPERIUM_STATE_REWARD );
					}
					else
					{
						if ( GLPVPEmperiumAgent::GetInstance().IsReward() )	GLPVPEmperiumAgent::GetInstance().SetEventState ( EMPERIUM_STATE_ENDED );
						else if ( GLPVPEmperiumAgent::GetInstance().IsRegister() ) 	GLPVPEmperiumAgent::GetInstance().SetEventState ( EMPERIUM_STATE_BATTLE );
						else GLPVPEmperiumAgent::GetInstance().SetEventState ( EMPERIUM_STATE_REGISTER );
					}
				}
				break;
			

            case PVP_CONTROL_TYPE_MH:
                GLMonsterHuntAgent::GetInstance().ControlEvent();
                break;
			case PVP_CONTROL_TYPE_ABYSS:
				GLAbyssInvasionAgent::GetInstance().StartTestRoom(dwGaeaID);
				break;

           case PVP_CONTROL_TYPE_RR:
                break;
            };
        }
        break;
				
/*			case PVP_CONTROL_TYPE_RR:
			{
				if ( GLPVPRoyalRumbleAgent::GetInstance().IsBattle() )
					{
						
						GLPVPRoyalRumbleAgent::GetInstance().SetEventState(1, ROYALRUMBLE_STATE_REWARD);
					}
					else
					{
						if ( GLPVPRoyalRumbleAgent::GetInstance().IsReward() )	
						{
							GLPVPRoyalRumbleAgent::GetInstance().SetEventState(1, ROYALRUMBLE_STATE_ENDED);
						}
						else if ( GLPVPRoyalRumbleAgent::GetInstance().IsRegister() ) 
						{				
							GLPVPRoyalRumbleAgent::GetInstance().SetEventState(1, ROYALRUMBLE_STATE_BATTLE);
						}
						else 
						{
					
							GLPVPRoyalRumbleAgent::GetInstance().SetEventState(1, ROYALRUMBLE_STATE_REGISTER);
						}
					}
			}
				break;
			};
		}
		break;*/

	/* 8-7-23 MMR System - ufdev */
	case NET_MSG_GCTRL_REQ_GLOBAL_RANKING_MMR_UPDATE:	MsgReqGlobalRankingMMRUpdate(nmg);				break;
	/////////////////////////////////////////////////////////////////////////////
	// LG-7 CharView
	case NET_MSG_GCTRL_REQ_CHAR_VIEW:					MsgReqCharView(nmg, dwClientID, dwGaeaID);		break;
	case NET_MSG_GCTRL_REQ_CHAR_VIEW_FLD:				MsgReqCharViewFLD(nmg);							break;
	/////////////////////////////////////////////////////////////////////////////

	case NET_MSG_GCTRL_REQ_CLOSE_CLIENT_AGT:			MsgReqCloseClientAgt(nmg);							break;
	case NET_MSG_GCTRL_REQ_GATEOUT:					MsgReqGateOut ( nmg, dwClientID, dwGaeaID ); break;
	/*PartySearch - Added By Bubu*/
	case NET_MSG_GCTRL_GET_PARTYLIST:					ReqSearchPartyList(nmg, dwClientID, dwGaeaID);	break;
	case NET_MSG_GCTRL_REQ_PARTY_SEARCH_UPDATE:			MsgReqPartySearchUpdate(nmg);					break;
	case NET_MSG_GCTRL_REQ_GENITEM_AGT:				MsgReqGenItemAgt ( nmg, dwClientID ); break;
	case NET_MSG_FIELDSVR_CHARCHK_FB:				MsgReqFieldSvrCharChkFb ( nmg, dwClientID, dwGaeaID ); break;
	case NET_MSG_SERVER_GENERALCHAT:				MsgServerGeneralChat ( nmg ); break;
	
	case NET_MSG_GCTRL_CONFRONTPTY_CHECKMBR_AGT:	MsgConfrontPtyCheckMber ( nmg ); break;
	case NET_MSG_GCTRL_CONFRONTCLB_CHECKMBR_AGT:	MsgConfrontClbCheckMber ( nmg ); break;

	case NET_MSG_GCTRL_CLUB_MEMBER_DB2DEL:			MsgClubMemberDb2Del ( nmg, dwClientID, dwGaeaID ); break;

	case NET_MSG_GCTRL_CLUB_CERTIFIED_AGT:			MsgClubCertified ( nmg, dwClientID, dwGaeaID ); break;
	case NET_MSG_GCTRL_CLUB_INCOME_MONEY_AGT:		MsgClubIncomeMoney ( nmg ); break;
	case NET_MSG_GCTRL_CLUB_INCOME_UP:				MsgClubIncomeMoneyUp ( nmg ); break;
	//case NET_MSG_GCTRL_CLUB_INCOME_FB:				MsgClubIncomeMoneyFb ( nmg ); break;
	case NET_MSG_GCTRL_2_FRIEND_AG:					Msg2FriendAG ( nmg ); break;
	case NET_MSG_GM_MOVE2CHAR_AG:					MsgMove2CharAG ( nmg ); break;
	case NET_MSG_GM_CHAR_INFO_FLD_FB:				MsgGmCharInfoFldFB ( nmg );	break;
	case NET_MSG_USER_CHAR_INFO_FLD_FB:				MsgUserCharInfoFldFB ( nmg );	break;
	case NET_MSG_GCTRL_CLUB_CD_CERTIFY_ING_BRD:		MsgClubCDCertifyIngBrd ( nmg ); break;
	case NET_MSG_GCTRL_CLUB_CD_CERTIFY_BRD:			MsgClubCDCertifyBrd ( nmg ); break;
	case NET_MSG_PK_STREAK_ANNOUNCER_BRD:			MsgPkStreakAnnouncerBrd ( nmg ); break;
	case NET_MSG_GCTRL_CLUB_BATTLE_KILL_UPDATE_AGT:	MsgClubBattleKillUpdate ( nmg ); break;
	case NET_MSG_GCTRL_CLUB_BATTLE_LAST_KILL_UPDATE_AGT:	MsgClubBattleLastKillUpdate ( nmg ); break;
	case NET_MSG_GCTRL_REQ_TAXI_NPCPOS_FB:			MsgReqTaxiNpcPos( nmg );			break;
	case NET_MSG_GCTRL_CREATE_INSTANT_MAP_REQ:		MsgReqCreateInstantMap ( nmg, dwClientID, dwGaeaID ); break;
	case NET_MSG_GCTRL_CREATE_INSTANT_MAP_DEL:		MsgReqDeleteInstantMap ( nmg ); break;
	case NET_MSG_GCTRL_NPC_COMMISSION:				MsgNpcCommission( nmg, dwClientID );	break;

		/*activity system, Juver, 2017/10/30 */
	case NET_MSG_GCTRL_ACTIVITY_NOTIFY_AGENT:		MsgActivityBroadcast( nmg );	break;
	
	/*Codex System, Jhoniex 2/14/2024 */
	case NET_MSG_GCTRL_CODEX_NOTIFY_AGENT:		MsgActivityBroadcast( nmg );	break;


	//baron
	case NET_MSG_GCTRL_RANDOMBOX_OPEN_ANNOUNCEMENT:	MsgRandomBoxOpenAnnouncement ( nmg ); break;

	/*case NET_MSG_EMPTYMSG:
		{
			GLMSG::SNET_EMPTYMSG *pNetMsg = (GLMSG::SNET_EMPTYMSG*) nmg;
			SENDTOALLCHANNEL( &pNetMsg );
		}
		
		break;*/

	case NET_MSG_ALLIANCE_BATTLE_BEGIN:
		{
			GLMSG::SNET_ALLIANCE_BATTLE_BEGIN *pNetMsg1 = (GLMSG::SNET_ALLIANCE_BATTLE_BEGIN*) nmg;
			GLAgentServer::GetInstance().SENDTOALLCLIENT( &pNetMsg1 );
		}
		break;
	case NET_MSG_ALLIANCE_BATTLE_BEGIN_REFUSE:
		{
			GLMSG::SNET_ALLIANCE_BATTLE_BEGIN_REFUSE *pNetMsg2 = (GLMSG::SNET_ALLIANCE_BATTLE_BEGIN_REFUSE*) nmg;
			GLAgentServer::GetInstance().SENDTOALLCLIENT( &pNetMsg2 );
		}
		break;
	case NET_MSG_ALLIANCE_BATTLE_OVER_ARMISTICE:
		{
			GLMSG::SNET_ALLIANCE_BATTLE_OVER_ARMISTICE *pNetMsg3 = (GLMSG::SNET_ALLIANCE_BATTLE_OVER_ARMISTICE*) nmg;
			GLAgentServer::GetInstance().SENDTOALLCLIENT( &pNetMsg3 );
		}
		break;
	case NET_MSG_ALLIANCE_BATTLE_OVER_ARMISTICE_RESULT:
		{
			GLMSG::SNET_ALLIANCE_BATTLE_OVER_ARMISTICE_RESULT *pNetMsg4 = (GLMSG::SNET_ALLIANCE_BATTLE_OVER_ARMISTICE_RESULT*) nmg;
			GLAgentServer::GetInstance().SENDTOALLCLIENT( &pNetMsg4 );
		}
		break;
	case NET_MSG_ALLIANCE_BATTLE_OVER_DRAW:
		{
			GLMSG::SNET_ALLIANCE_BATTLE_OVER_DRAW *pNetMsg5 = (GLMSG::SNET_ALLIANCE_BATTLE_OVER_DRAW*) nmg;
			GLAgentServer::GetInstance().SENDTOALLCLIENT( &pNetMsg5 );
		}
		break;
	case NET_MSG_ALLIANCE_BATTLE_OVER_SUBMISSION:
		{
			GLMSG::SNET_ALLIANCE_BATTLE_OVER_SUBMISSION *pNetMsg6 = (GLMSG::SNET_ALLIANCE_BATTLE_OVER_SUBMISSION*) nmg;
			GLAgentServer::GetInstance().SENDTOALLCLIENT( &pNetMsg6 );
		}
		break;
	case NET_MSG_ALLIANCE_BATTLE_OVER_WIN:
		{
			GLMSG::SNET_ALLIANCE_BATTLE_OVER_WIN *pNetMsg7 = (GLMSG::SNET_ALLIANCE_BATTLE_OVER_WIN*) nmg;
			GLAgentServer::GetInstance().SENDTOALLCLIENT( &pNetMsg7 );

		}
		break;
	case NET_MSG_ALLIANCE_BATTLE_RESULT:
		{
			GLMSG::SNET_ALLIANCE_BATTLE_RESULT *pNetMsg8 = (GLMSG::SNET_ALLIANCE_BATTLE_RESULT*) nmg;
			GLAgentServer::GetInstance().SENDTOALLCLIENT( &pNetMsg8 );
		}
		break;
	case NET_MSG_CLUB_BATTLE_BEGIN:
		{
			GLMSG::SNET_CLUB_BATTLE_BEGIN *pNetMsg9 = (GLMSG::SNET_CLUB_BATTLE_BEGIN*) nmg;
			GLAgentServer::GetInstance().SENDTOALLCLIENT( &pNetMsg9 );
		}
		break;
	case NET_MSG_CLUB_BATTLE_BEGIN_REFUSE:
		{
			GLMSG::SNET_CLUB_BATTLE_BEGIN_REFUSE *pNetMsg10 = (GLMSG::SNET_CLUB_BATTLE_BEGIN_REFUSE*) nmg;
			GLAgentServer::GetInstance().SENDTOALLCLIENT( &pNetMsg10 );

		}
		break;
	case NET_MSG_CLUB_BATTLE_OVER_ARMISTICE:
		{
			GLMSG::SNET_CLUB_BATTLE_OVER_ARMISTICE *pNetMsg11 = (GLMSG::SNET_CLUB_BATTLE_OVER_ARMISTICE*) nmg;
			GLAgentServer::GetInstance().SENDTOALLCLIENT( &pNetMsg11 );

		}
		break;
	case NET_MSG_CLUB_BATTLE_OVER_ARMISTICE_RESULT:
		{
			GLMSG::SNET_CLUB_BATTLE_OVER_ARMISTICE_RESULT *pNetMsg12 = (GLMSG::SNET_CLUB_BATTLE_OVER_ARMISTICE_RESULT*) nmg;
			GLAgentServer::GetInstance().SENDTOALLCLIENT( &pNetMsg12 );

		}
		break;
	case NET_MSG_CLUB_BATTLE_OVER_SUBMISSION:
		{
			GLMSG::SNET_CLUB_BATTLE_OVER_SUBMISSION *pNetMsg13 = (GLMSG::SNET_CLUB_BATTLE_OVER_SUBMISSION*) nmg;
			GLAgentServer::GetInstance().SENDTOALLCLIENT( &pNetMsg13 );

		}
		break;
	case NET_MSG_CLUB_BATTLE_OVER_WIN:
		{
			GLMSG::SNET_CLUB_BATTLE_OVER_WIN *pNetMsg14 = (GLMSG::SNET_CLUB_BATTLE_OVER_WIN*) nmg;
			GLAgentServer::GetInstance().SENDTOALLCLIENT( &pNetMsg14 );

		}
		break;
	case NET_MSG_CLUB_BATTLE_RESULT:
		{
			GLMSG::SNET_CLUB_BATTLE_RESULT *pNetMsg15 = (GLMSG::SNET_CLUB_BATTLE_RESULT*) nmg;
			GLAgentServer::GetInstance().SENDTOALLCLIENT( &pNetMsg15 );

		}
		break;
	case NET_MSG_EMCONFRONT_END_CDRAWN:
		{
			GLMSG::SNET_EMCONFRONT_END_CDRAWN *pNetMsg16 = (GLMSG::SNET_EMCONFRONT_END_CDRAWN*) nmg;
			GLAgentServer::GetInstance().SENDTOALLCLIENT( &pNetMsg16 );

		}
		break;
	case NET_MSG_EMCONFRONT_END_CWIN:
		{
			GLMSG::SNET_EMCONFRONT_END_CWIN *pNetMsg17 = (GLMSG::SNET_EMCONFRONT_END_CWIN*) nmg;
			GLAgentServer::GetInstance().SENDTOALLCLIENT( &pNetMsg17 );

		}
		break;
	case NET_MSG_EMCONFRONT_END_PDRAWN:
		{
			GLMSG::SNET_EMCONFRONT_END_PDRAWN *pNetMsg18 = (GLMSG::SNET_EMCONFRONT_END_PDRAWN*) nmg;
			GLAgentServer::GetInstance().SENDTOALLCLIENT( &pNetMsg18 );

		}
		break;
	case NET_MSG_EMCONFRONT_END_PWIN:
		{
			GLMSG::SNET_EMCONFRONT_END_PWIN *pNetMsg19 = (GLMSG::SNET_EMCONFRONT_END_PWIN*) nmg;
			GLAgentServer::GetInstance().SENDTOALLCLIENT( &pNetMsg19 );
		}
		break;
	case NET_MSG_EMCONFRONT_START_PARTY:
		{
			GLMSG::SNET_EMCONFRONT_START_PARTY *pNetMsg20 = (GLMSG::SNET_EMCONFRONT_START_PARTY*) nmg;
			GLAgentServer::GetInstance().SENDTOALLCLIENT( &pNetMsg20 );

		}
		break;
	case NET_MSG_EMCROWACT_KNOCK:
		{
			GLMSG::SNET_EMCROWACT_KNOCK *pNetMsg21 = (GLMSG::SNET_EMCROWACT_KNOCK*) nmg;
			GLAgentServer::GetInstance().SENDTOALLCLIENT( &pNetMsg21 );

		}
		break;
	case NET_MSG_EMCROWACT_REPULSE:
		{
			GLMSG::SNET_EMCROWACT_REPULSE *pNetMsg22 = (GLMSG::SNET_EMCROWACT_REPULSE*) nmg;
			GLAgentServer::GetInstance().SENDTOALLCLIENT( &pNetMsg22 );

		}
		break;
	case NET_MSG_EMGUIDCLUB_CERTIFIED:
		{
			GLMSG::SNET_EMGUIDCLUB_CERTIFIED *pNetMsg23 = (GLMSG::SNET_EMGUIDCLUB_CERTIFIED*) nmg;
			GLAgentServer::GetInstance().SENDTOALLCLIENT( &pNetMsg23 );

		}
		break;
	case NET_MSG_BRIGHT_EVENT_MSG:
		{
			GLMSG::SNET_BRIGHT_EVENT_MSG *pNetMsg25 = (GLMSG::SNET_BRIGHT_EVENT_MSG*) nmg;
			GLAgentServer::GetInstance().SENDTOALLCLIENT( &pNetMsg25 );

		}
		break;

	case NET_MSG_CLUB_BATTLE_OVER_DRAW:
		{
			GLMSG::SNET_CLUB_BATTLE_OVER_DRAW *pNetMsg26 = (GLMSG::SNET_CLUB_BATTLE_OVER_DRAW*) nmg;
			GLAgentServer::GetInstance().SENDTOALLCLIENT( &pNetMsg26 );

		}
		break;


	};


	/*pvp tyranny, Juver, 2017/08/24 */
	switch ( nmg->nType )
	{
	default:
		break;

	case NET_MSG_GCTRL_TYRANNY_F2A_BATTLEINFO_PC:
	case NET_MSG_GCTRL_TYRANNY_F2A_RANKINFO_PC:
	case NET_MSG_GCTRL_TYRANNY_C2A_REGISTER_REQ:
	case NET_MSG_GCTRL_TYRANNY_C2A_REJOIN_REQ:
	case NET_MSG_GCTRL_TYRANNY_C2A_MAPEXIT_REQ:
	case NET_MSG_GCTRL_TYRANNY_F2A_TOWER_CAPTURE:
	case NET_MSG_GCTRL_TYRANNY_C2A_TOWER_INFO_REQ:
	case NET_MSG_GCTRL_TYRANNY_F2A_TOWER_SCORE:
		GLPVPTyrannyAgent::GetInstance().MsgProcess( nmg, dwClientID, dwGaeaID );
		break;
	};

	/*school wars, Juver, 2018/01/19 */
	switch ( nmg->nType )
	{
	default: break;
	case NET_MSG_GCTRL_MONSTER_HUNT_C2A_REGISTER_REQ:
	case NET_MSG_GCTRL_MONSTER_HUNT_C2A_REJOIN_REQ:
	case NET_MSG_GCTRL_MONSTER_HUNT_C2A_MAPEXIT_REQ:
	case NET_MSG_GCTRL_MONSTER_HUNT_F2A_BATTLEINFO_PC:
	case NET_MSG_GCTRL_MONSTER_HUNT_F2A_ROOM_ACK:
	case NET_MSG_GCTRL_MONSTER_HUNT_C2A_INFO_REQ:
		GLMonsterHuntAgent::GetInstance().MsgProcess( nmg, dwClientID, dwGaeaID );
		break;
	case (EMNET_MSG)NET_MSG_GCTRL_ABYSS_F2A_ROOM_ACK:
	case (EMNET_MSG)NET_MSG_GCTRL_ABYSS_F2A_WAVE_STATE:
	case (EMNET_MSG)NET_MSG_GCTRL_ABYSS_F2A_ROOM_END:
	case (EMNET_MSG)NET_MSG_GCTRL_ABYSS_C2A_ENTER_REQ:
	case (EMNET_MSG)NET_MSG_GCTRL_ABYSS_C2A_REJOIN_REQ:
	case (EMNET_MSG)NET_MSG_GCTRL_ABYSS_C2A_INFO_REQ:
		{
			GLAbyssInvasionAgent::GetInstance().MsgProcess(nmg,dwClientID,dwGaeaID);
		}
		break;
	}


	/*school wars, Juver, 2018/01/19 */
	switch ( nmg->nType )
	{
	default:
		break;

	case NET_MSG_GCTRL_SCHOOLWARS_F2A_BATTLEINFO_PC:
	case NET_MSG_GCTRL_SCHOOLWARS_C2A_REGISTER_REQ:
	case NET_MSG_GCTRL_SCHOOLWARS_C2A_REJOIN_REQ:
	case NET_MSG_GCTRL_SCHOOLWARS_C2A_MAPEXIT_REQ:
	case NET_MSG_GCTRL_SCHOOLWARS_C2A_SCORE_INFO_REQ:
	case NET_MSG_GCTRL_SCHOOLWARS_F2A_SCORE_UPDATE:
	case NET_MSG_GCTRL_SCHOOLWARS_F2A_RANKINFO_PC:
		GLPVPSchoolWarsAgent::GetInstance().MsgProcess( nmg, dwClientID, dwGaeaID );
		break;
	};

	/*pvp capture the flag, Juver, 2018/01/26 */
	switch ( nmg->nType )
	{
	default:
		break;

	case NET_MSG_GCTRL_CAPTURE_THE_FLAG_F2A_BATTLEINFO_PC:
	case NET_MSG_GCTRL_CAPTURE_THE_FLAG_C2A_REGISTER_REQ:
	case NET_MSG_GCTRL_CAPTURE_THE_FLAG_C2A_REJOIN_REQ:
	case NET_MSG_GCTRL_CAPTURE_THE_FLAG_C2A_MAPEXIT_REQ:
	case NET_MSG_GCTRL_CAPTURE_THE_FLAG_F2A_RANKINFO_PC:
	case NET_MSG_GCTRL_CAPTURE_THE_FLAG_C2A_SCORE_INFO_REQ:
	case NET_MSG_GCTRL_CAPTURE_THE_FLAG_F2A_KILL_UPDATE:
	case NET_MSG_GCTRL_CAPTURE_THE_FLAG_F2A_CAPTURE_UPDATE:
	case NET_MSG_GCTRL_CAPTURE_THE_FLAG_F2A_FLAG_HOLD:
		GLPVPCaptureTheFlagAgent::GetInstance().MsgProcess( nmg, dwClientID, dwGaeaID );
		break;

		/*ufdev emperium 22-07-69*/
	case NET_MSG_GCTRL_EMPERIUM_F2A_BATTLEINFO_PC:
	case NET_MSG_GCTRL_EMPERIUM_F2A_RANKINFO_PC:
	case NET_MSG_GCTRL_EMPERIUM_C2A_REGISTER_REQ:
	case NET_MSG_GCTRL_EMPERIUM_C2A_REJOIN_REQ:
	case NET_MSG_GCTRL_EMPERIUM_C2A_MAPEXIT_REQ:
	case NET_MSG_GCTRL_EMPERIUM_C2A_EMPERIUM_INFO_REQ:
	case NET_MSG_GCTRL_EMPERIUM_F2A_EMPERIUM_SCORE:
	case NET_MSG_GCTRL_EMPERIUM_F2A_EMPERIUM_CAPTURE:
		GLPVPEmperiumAgent::GetInstance().MsgProcess( nmg, dwClientID, dwGaeaID );
		break;
	};

	/////////////////////////////////////////////////////////////////////////////
	// LG-7 FreePK
	switch (nmg->nType)
	{
	default:
		break;

	case NET_MSG_GCTRL_FREE_PK_F2A_BATTLEINFO_PC:
	case NET_MSG_GCTRL_FREE_PK_C2A_PARTICIPATE_REQ:
	case NET_MSG_GCTRL_FREE_PK_F2AC_RANKING_UPDATE:
		GLPVPFreePKAgent::GetInstance().MsgProcess(nmg, dwClientID, dwGaeaID);
		break;
	}
	/////////////////////////////////////////////////////////////////////////////

	if ( dwGaeaID == GAEAID_NULL )				return E_FAIL;
	if ( !GetChar(dwGaeaID) )					return E_FAIL;

	switch ( nmg->nType )
	{
	default:									break;

	case NET_MSG_REQ_FRIENDLIST:
	case NET_MSG_REQ_FRIENDADD:
	case NET_MSG_REQ_FRIENDADD_ANS:
	case NET_MSG_REQ_FRIENDDEL:
	case NET_MSG_REQ_FRIENDBLOCK:

	case NET_MSG_GCTRL_ACTSTATE:

	case NET_MSG_GCTRL_CLUB_MEMBER_REQ_2AGT:
	case NET_MSG_GCTRL_CLUB_MEMBER_DEL:
	case NET_MSG_GCTRL_CLUB_MEMBER_SECEDE:
	case NET_MSG_GCTRL_CLUB_AUTHORITY_REQ:
	case NET_MSG_GCTRL_CLUB_AUTHORITY_REQ_ANS:
	case NET_MSG_GCTRL_CLUB_MARK_INFO:
	case NET_MSG_GCTRL_CLUB_MARK_CHANGE:
	case NET_MSG_GCTRL_CLUB_RANK_2AGT:

	case NET_MSG_GCTRL_CLUB_COMMISSION:
	case NET_MSG_GCTRL_CLUB_NOTICE_REQ:
	case NET_MSG_GCTRL_CLUB_SUBMASTER:

	case NET_MSG_GCTRL_CLUB_ALLIANCE_REQ:
	case NET_MSG_GCTRL_CLUB_ALLIANCE_REQ_ANS:
	case NET_MSG_GCTRL_CLUB_ALLIANCE_DEL_REQ:
	case NET_MSG_GCTRL_CLUB_ALLIANCE_SEC_REQ:
	case NET_MSG_GCTRL_CLUB_ALLIANCE_DIS_REQ:

	case NET_MSG_GCTRL_CLUB_BATTLE_REQ:
	case NET_MSG_GCTRL_CLUB_BATTLE_REQ_ANS:
	case NET_MSG_GCTRL_CLUB_BATTLE_ARMISTICE_REQ:
	case NET_MSG_GCTRL_CLUB_BATTLE_ARMISTICE_REQ_ANS:
	case NET_MSG_GCTRL_CLUB_BATTLE_SUBMISSION_REQ:

	case NET_MSG_GCTRL_ALLIANCE_BATTLE_REQ:
	case NET_MSG_GCTRL_ALLIANCE_BATTLE_REQ_ANS:
	case NET_MSG_GCTRL_ALLIANCE_BATTLE_ARMISTICE_REQ:
	case NET_MSG_GCTRL_ALLIANCE_BATTLE_ARMISTICE_REQ_ANS:
	case NET_MSG_GCTRL_ALLIANCE_BATTLE_SUBMISSION_REQ:

	case NET_MSG_GCTRL_INVEN_RENAME_AGTBRD:
	case NET_MSG_SMS_PHONE_NUMBER_AGTBRD:
	case NET_MSG_GCTRL_UPDATE_STARTCALL:

	case NET_MSG_GCTRL_PUTON_CHANGE_AG:
	case NET_MSG_REQ_FRIEND_CLUB_OPEN:
	case NET_QBOX_OPTION_REQ_AG:
	case NET_MSG_REQ_ATTENDLIST:
	case NET_MSG_REQ_ATTENDANCE:
		{
			PGLCHARAG pMyChar = GetChar(dwGaeaID);
			/*ufdev anti wpe 15-06-69*/
			if ( !pMyChar ) break;
			pMyChar->MsgProcess ( nmg );
		}
		break;

	case NET_MSG_CHAT:							ChatMsgProc ( nmg, dwClientID, dwGaeaID );			break;
	case NET_MSG_CHAT_LOUDSPEAKER_AGT:			ChatMsgLoudSpeakerAgt ( nmg, dwClientID, dwGaeaID );break;
	case NET_MSG_GCTRL_REQ_REBIRTH:				MsgReqReBirth ( nmg, dwClientID, dwGaeaID );		break;
	case NET_MSG_GCTRL_REGEN_GATE_FB:			MsgReqReGenGate ( nmg, dwClientID, dwGaeaID );		break;

	case NET_MSG_GCTRL_FIELDSVR_OUT_FB:			MsgFieldSvrOutFb ( nmg, dwClientID, dwGaeaID );		break;
	case NET_MSG_GCTRL_REBIRTH_OUT_FB:			MsgReBirthOutFb ( nmg, dwClientID, dwGaeaID );		break;
	case NET_MSG_GCTRL_REQ_RECALL_AG:			MsgReCallAg ( nmg, dwClientID, dwGaeaID );			break;
	case NET_MSG_REQ_MUST_LEAVE_MAP_AG:			MsgLvUpMustLeaveMap ( nmg, dwClientID, dwGaeaID );	break;
	case NET_MSG_GCTRL_REQ_TELEPORT_AG:			MsgTeleportAg ( nmg, dwClientID, dwGaeaID );		break;
	case NET_MSG_GCTRL_REQ_SERVER_CLUB_BATTLE_REMAIN_AG:		MsgClubBattleRemainTime ( nmg );					break;
	case NET_MSG_GCTRL_REQ_SERVER_CLUB_DEATHMATCH_REMAIN_AG:	MsgClubDeathMatchRemainTime ( nmg );				break;

	case NET_MSG_GCTRL_PARTY_LURE:				MsgPartyLure ( nmg, dwClientID, dwGaeaID );			break;
	case NET_MSG_GCTRL_PARTY_LURE_TAR_ANS:		MsgPartyLureTarAns ( nmg, dwClientID, dwGaeaID );	break;
	case NET_MSG_GCTRL_PARTY_SECEDE:			MsgPartySecede ( nmg, dwClientID, dwGaeaID );		break;
	case NET_MSG_GCTRL_PARTY_AUTHORITY:			MsgPartyAuthority( nmg, dwClientID, dwGaeaID );		break;
	case NET_MSG_GCTRL_PARTY_DISSOLVE:			MsgPartyDissolve ( nmg, dwClientID, dwGaeaID );		break;
	/*PartySearch - Added By Bubu*/
	case NET_MSG_GCTRL_PARTY_SEARCH_LURE:		MsgPartySearchLure ( nmg, dwClientID, dwGaeaID );			break;
	case NET_MSG_GCTRL_PARTY_SEARCH_LURE_TAR_ANS:		MsgPartyLureSearchTarAns ( nmg, dwClientID, dwGaeaID );	break;
	case NET_MSG_GCTRL_2_FRIEND_REQ:			Msg2FriendReq ( nmg, dwClientID, dwGaeaID );		break;
	case NET_MSG_GM_MOVE2CHAR:					MsgMove2Char ( nmg, dwClientID, dwGaeaID );			break;

	case NET_MSG_GCTRL_REQ_GATEOUT_FB:			MsgReqGateOutFB ( nmg, dwClientID, dwGaeaID );		break;
	case NET_MSG_GCTRL_REQ_REBIRTH_FB:			MsgReqReBirthFB ( nmg, dwClientID, dwGaeaID );		break;
	case NET_MSG_GCTRL_CREATE_INSTANT_MAP_FB:		MsgReqCreateInstantMapFB ( nmg, dwClientID, dwGaeaID );		break;

	case NET_MSG_GCTRL_CONFRONT:				MsgReqConfront ( nmg, dwClientID, dwGaeaID );		break;
	case NET_MSG_GCTRL_CONFRONT_ANS:			MsgAnsConfront ( nmg, dwClientID, dwGaeaID );		break;

	case NET_MSG_GCTRL_CONFRONT_FB:				MsgAnsConfrontFB ( nmg, dwClientID, dwGaeaID );		break;

	case NET_MSG_GCTRL_CONFRONT_END2_AGT:		MsgConfrontEnd2Agt ( nmg, dwClientID, dwGaeaID );	break;

	case NET_MSG_GCTRL_CLUB_NEW_2AGT:			MsgClubNew2Agt ( nmg, dwClientID, dwGaeaID );		break;
	case NET_MSG_GCTRL_CLUB_NEW_DB2AGT:			MsgClubNewDb2Agt ( nmg, dwClientID, dwGaeaID );		break;
	case NET_MSG_GCTRL_CLUB_DISSOLUTION:		MsgClubDissolution ( nmg, dwClientID, dwGaeaID );	break;
	case NET_MSG_CHARPOS_FROMDB2AGT:			GameJoinToFieldSvr ( nmg, dwClientID, dwGaeaID );	break;


	case NET_MSG_SERVER_CTRL_WEATHER:			
	case NET_MSG_SERVER_CTRL_WEATHER2:			MsgServerCtrlWeather ( nmg, dwClientID, dwGaeaID );	break;
		
	case NET_MSG_SERVER_CTRL_GENITEMHOLD:		MsgServerCtrlGenHold ( nmg, dwClientID, dwGaeaID );	break;
	case NET_MSG_SERVER_CTRL_TIME:				MsgServerCtrlTime ( nmg, dwClientID, dwGaeaID );	break;
	case NET_MSG_SERVER_CTRL_MONTH:				MsgServerCtrlMonth ( nmg, dwClientID, dwGaeaID );	break;
	case NET_MSG_BLOCK_DETECTED:				MsgBlockDetected ( nmg, dwClientID, dwGaeaID );		break;
	case NET_MSG_GM_KICK_USER:					MsgGmKickUser ( nmg, dwClientID, dwGaeaID );		break;
	case NET_MSG_GM_MOVE2GATE:					MsgGMMove2Gate ( nmg, dwClientID, dwGaeaID );		break;
	case NET_MSG_GM_MOVE2MAPPOS:				MsgGMMove2Pos ( nmg, dwClientID, dwGaeaID );		break;

	case NET_MSG_GM_EVENT_ITEM_GEN:				MsgGmEventItemGen ( nmg, dwClientID, dwGaeaID );	break;
	case NET_MSG_GM_EVENT_ITEM_GEN_END:			MsgGmEventItemGenEnd ( nmg, dwClientID, dwGaeaID );	break;
	case NET_MSG_GM_EVENT_MONEY_GEN:			MsgGmEventMoneyGen ( nmg, dwClientID, dwGaeaID );	break;
	case NET_MSG_GM_EVENT_MONEY_GEN_END:		MsgGmEventMoneyGenEnd ( nmg, dwClientID, dwGaeaID );break;
	case NET_MSG_GM_EVENT_EXP:					MsgGmEventExp( nmg, dwClientID, dwGaeaID );			break;
	case NET_MSG_GM_EVENT_EXP_END:				MsgGmEventExpEnd( nmg, dwClientID, dwGaeaID );		break;
	
	case NET_MSG_GM_EVENT_EX:					MsgGmEventEx ( nmg, dwClientID, dwGaeaID );			break;
	case NET_MSG_GM_EVENT_EX_END:				MsgGmEventExEnd ( nmg, dwClientID, dwGaeaID );		break;
	
	case NET_MSG_GM_VIEWWORKEVENT:				MsgGmViewWorkEvent( nmg, dwClientID, dwGaeaID );	break;

	case NET_MSG_GM_LIMIT_EVENT_BEGIN:			MsgGmLimitEventBegin ( nmg, dwClientID, dwGaeaID ); break;
	case NET_MSG_GM_LIMIT_EVENT_END:			MsgGmLimitEventEnd ( nmg, dwClientID, dwGaeaID );	break;
	case NET_MSG_GM_LIMIT_EVENT_RESTART:		MsgGmLimitEventRestart ( nmg, dwClientID, dwGaeaID ); break;
	case NET_MSG_GM_LIMIT_EVENT_TIME_REQ:       MsgGmLimitEventTimeReq ( nmg, dwClientID, dwGaeaID ); break; 
	case NET_MSG_CYBERCAFECLASS_UPDATE:			MsgCyberCafeClassUpdate ( nmg, dwClientID, dwGaeaID ); break; 

	case NET_MSG_MARKET_CHECKTIME:				MsgMarketOpenCheck( nmg, dwClientID, dwGaeaID );	break;

	case NET_MSG_GM_BIGHEAD:					MsgGmBigHead ( nmg, dwClientID, dwGaeaID );			break;
	case NET_MSG_GM_BIGHAND:					MsgGmBigHand ( nmg, dwClientID, dwGaeaID );			break;
	case NET_MSG_GM_CHAT_BLOCK_UACCOUNT:		MsgGmChatBlockUA ( nmg, dwClientID, dwGaeaID );		break;
	case NET_MSG_GM_CHAT_BLOCK_CHARNAME:		MsgGmChatBlockCN ( nmg, dwClientID, dwGaeaID );		break;
	case NET_MSG_GM_CHAT_BLOCK_CHARID:			MsgGmChatBlockCI ( nmg, dwClientID, dwGaeaID );		break;
	case NET_MSG_USER_CHAR_INFO_4NAME:			MsgUserCharInfo4NAME ( nmg, dwClientID, dwGaeaID );	break;
	case NET_MSG_GM_CHAR_INFO_4NAME:			MsgGmCharInfo4NAME ( nmg, dwClientID, dwGaeaID );	break;
	case NET_MSG_GM_CHAR_INFO_4CHARID:			MsgGmCharInfo4CID ( nmg, dwClientID, dwGaeaID );	break;

	/////////////////////////////////////////////////////////////////////////////
	// LG-7 FreePK
	//case NET_MSG_GM_FREEPK:						MsgGmFreePK ( nmg, dwClientID, dwGaeaID );			break;
	/////////////////////////////////////////////////////////////////////////////

	case NET_MSG_GM_VIEWALLPLAYER:				MsgGmViewAllPlayer ( nmg, dwClientID, dwGaeaID );   break;

		/*private market set, Juver, 2018/01/02 */
	case NET_MSG_GM_SET_PRIVATE_MARKET:			MsgGmSetPrivateMarket ( nmg, dwClientID, dwGaeaID );	break;

		/*megaphone set, Juver, 2018/01/02 */
	case NET_MSG_GM_SET_MEGAPHONE:				MsgGmSetMegaPhone ( nmg, dwClientID, dwGaeaID );	break;

	case NET_MSG_GM_GENCHAR:					MsgGmGenChar ( nmg, dwClientID, dwGaeaID );			break;
	case NET_MSG_GM_MOB_GEN:					MsgGmGenMob ( nmg, dwClientID, dwGaeaID );			break;
	case NET_MSG_GM_MOB_GEN_EX:					MsgGmGenMobEx ( nmg, dwClientID, dwGaeaID );		break;
	case NET_MSG_GM_MOB_DEL_EX:					MsgGmDelMobEx ( nmg, dwClientID, dwGaeaID );		break;
	case NET_MSG_GM_MOB_DEL:					MsgGmDelMob ( nmg, dwClientID, dwGaeaID );			break;
	case NET_MSG_GM_MOB_LEVEL:					MsgGmMobLevel ( nmg, dwClientID, dwGaeaID );		break;
	case NET_MSG_GM_MOB_LEVEL_CLEAR:			MsgGmMobLevelClear ( nmg, dwClientID, dwGaeaID );	break;
	case NET_MSG_GM_WHERE_NPC:					MsgGmWhereNPC ( nmg, dwClientID, dwGaeaID );		break;

	case NET_MSG_GM_PRINT_CROWLIST:				MsgGmPrintCrowList ( nmg, dwClientID, dwGaeaID );	break;

	case NET_MSG_GM_WARNING_MSG:				MsgGmWarningMSG ( nmg, dwClientID, dwGaeaID );		break;

	case NET_MSG_GM_GETWHISPERMSG:				MsgGetWhisperMsg( nmg, dwClientID, dwGaeaID );      break;
	case NET_MSG_GCTRL_REQ_TAXI:				MsgReqTaxi( nmg, dwClientID, dwGaeaID );			break;

	case NET_MSG_DROPCHAR_TOAGENT:				MsgDropCharFromField ( nmg, dwClientID, dwGaeaID );	break;

		//fastrevive fix
	case NET_MSG_GCTRL_DEATHTIMER_AG:			MsgDeathTimerAG ( nmg, dwClientID, dwGaeaID );			break;

		/*game stats, Juver, 2017/06/21 */
	case NET_MSG_GCTRL_PING_PACKET:				MsgReplyPing( nmg, dwClientID, dwGaeaID );			break;

		/*event map move, Juver, 2017/08/25 */
	case NET_MSG_GM_MOVE2_MAPPOS:				MsgGMMove2_MapPos( nmg, dwClientID, dwGaeaID );	break;		
		/*get process command, Juver, 2017/06/08 */
	case NET_MSG_GM_CHAR_GETPROC:				MsgGmCharGetProc ( nmg, dwClientID, dwGaeaID );	break;
	case NET_MSG_GM_CHAR_GETPROC_UPDATE:		MsgGmCharGetProcUpdate ( nmg, dwClientID, dwGaeaID );	break;
	case NET_MSG_GM_CHAR_GETPROC_UPDATE_COMPLETE:	MsgGmCharGetProcUpdateComplete ( nmg, dwClientID, dwGaeaID );	break;
	};

	return S_OK;
}

/*game stats, Juver, 2017/06/21 */
BOOL GLAgentServer::MsgReplyPing( NET_MSG_GENERIC* nmg, DWORD dwClientID, DWORD dwGaeaID )
{
	GLMSG::SNETPC_PING_PACKET* pNetMsg = (GLMSG::SNETPC_PING_PACKET*)nmg;

	GLMSG::SNETPC_PING_PACKET_FB NetMsgFB;
	NetMsgFB.dwType = 1; //1 agent

	PGLCHARAG pMyChar = GetChar(dwGaeaID);
	if ( !pMyChar ) return FALSE;

	SENDTOCLIENT ( dwClientID, &NetMsgFB );

	return TRUE;
}

/*activity system, Juver, 2017/10/30 */
BOOL GLAgentServer::MsgActivityBroadcast( NET_MSG_GENERIC* nmg )
{
	GLMSG::SNETPC_ACTIVITY_NOTIFY_AGENT* pNetMsg = (GLMSG::SNETPC_ACTIVITY_NOTIFY_AGENT*)nmg;
	
	
	GLMSG::SNETPC_ACTIVITY_NOTIFY_CLIENT netmsgclient;
	StringCchCopy ( netmsgclient.szCharacterName, CHAR_SZNAME+1, pNetMsg->szCharacterName );
	StringCchCopy ( netmsgclient.szActivityTitle, ACTIVITY_TITLE_MSG_SIZE+1, pNetMsg->szActivityTitle );
	GLAgentServer::GetInstance().SENDTOALLCLIENT( &netmsgclient );

	return TRUE;
}
/*Codex System, Jhoniex 2/14/2024 */
BOOL GLAgentServer::MsgCodexBroadcast( NET_MSG_GENERIC* nmg )
{
	GLMSG::SNETPC_CODEX_NOTIFY_AGENT* pNetMsg = (GLMSG::SNETPC_CODEX_NOTIFY_AGENT*)nmg;
	
	
	GLMSG::SNETPC_CODEX_NOTIFY_CLIENT netmsgclient;
	StringCchCopy ( netmsgclient.szCharacterName, CHAR_SZNAME+1, pNetMsg->szCharacterName );
	StringCchCopy ( netmsgclient.szCodexTitle, CODEX_TITLE_MSG_SIZE+1, pNetMsg->szCodexTitle );
	GLAgentServer::GetInstance().SENDTOALLCLIENT( &netmsgclient );

	return TRUE;
}
BOOL GLAgentServer::MsgDropCharFromField ( NET_MSG_GENERIC* nmg, DWORD dwClientID, DWORD dwGaeaID )
{
	GLMSG::SNETPC_DROPCHAR_TOAGENT *pNetMsg = (GLMSG::SNETPC_DROPCHAR_TOAGENT*) nmg;

	PGLCHARAG pTarChar = GetCharID ( pNetMsg->dwCHARID );
	if ( !pTarChar )	return FALSE;
	
	GLMSG::SNET_DROPCHAR_TOFIELD NetMsgFld;
	NetMsgFld.dwCHARID = pNetMsg->dwCHARID;
	SENDTOALLCHANNEL ( &NetMsgFld );

	if ( pNetMsg->bCheat )
	{
		GLMSG::SNET_DROPCHAR_TOCHEATER NetMsgProc;
		NetMsgProc.nCheatType = pNetMsg->nCheatType;
		SENDTOCLIENT ( pTarChar->m_dwClientID, &NetMsgProc );
	}else{
		GLMSG::SNET_DROPCHAR_TOCLIENT NetMsgProc;
		SENDTOCLIENT ( pTarChar->m_dwClientID, &NetMsgProc );
	}

	if( m_pConsoleMsg )
	{
		if ( !pNetMsg->bCheat )
			m_pConsoleMsg->Write( "AgentServer AutoDrop Stuck Char (ID:%d NAME:%s GaeaID:%d)", pTarChar->m_dwCharID, pTarChar->m_szName, pTarChar->m_dwGaeaID );
		else
			m_pConsoleMsg->Write( "AgentServer AutoDrop Cheater (ID:%d NAME:%s GaeaID:%d)", pTarChar->m_dwCharID, pTarChar->m_szName, pTarChar->m_dwGaeaID );
			
		
	}

	ReserveDropOutPC ( pTarChar->m_dwGaeaID );
	return TRUE;
}

BOOL GLAgentServer::MsgReqCloseClientAgt(NET_MSG_GENERIC* nmg)
{
	GLMSG::SNETPC_REQ_CLOSE_CLIENT_AGT* pNetMsg = (GLMSG::SNETPC_REQ_CLOSE_CLIENT_AGT*)nmg;

	if (pNetMsg->dwGaeaID <= GAEAID_NULL) return FALSE;

	PGLCHARAG pCharAG = GetChar(pNetMsg->dwGaeaID);
	if (pCharAG) ReserveDropOutPC(pNetMsg->dwGaeaID);

	return TRUE;
}

//fastrevive fix
BOOL GLAgentServer::MsgDeathTimerAG ( NET_MSG_GENERIC* nmg, DWORD dwClientID, DWORD dwGaeaID )
{
	PGLCHARAG pChar = GetChar ( dwGaeaID );
	if ( !pChar )			return FALSE;

	GLMSG::SNETPC_REQ_DEATHTIMER_AG *pNetMsg = (GLMSG::SNETPC_REQ_DEATHTIMER_AG *) nmg;

	pChar->m_bDeathTimer = TRUE;
	pChar->m_fDeathTimer = 0.0f;

	return TRUE;
}

/*PartySearch - Added By Bubu*/
BOOL GLAgentServer::ReqSearchPartyList(NET_MSG_GENERIC* nmg, DWORD dwClientID, DWORD dwGaeaID)
{
	PGLCHARAG pCharAG = GetChar(dwGaeaID);
	if (!pCharAG) return FALSE;

	if (!pCharAG->m_bCharView)
	{
		GLMSG::SNET_GET_PARTYLIST_FB NetMsgFB;
		NetMsgFB.emFB = EMREQ_PARTYLIST_FB_PARTY_DELAY;
		SENDTOCLIENT( dwClientID, &NetMsgFB );

		return FALSE;
	}

	pCharAG->m_bCharView = FALSE;


	m_mapPartySearch.clear();

	DWORD dwSIZE = static_cast<DWORD>(m_vecPartySearch.size());
	int nCounter = 0;

	for ( DWORD i=0; i<dwSIZE; ++i )
	{
		const PARTYLINKDATA &sParty = m_vecPartySearch[i];
		m_vecPartySearch[i].dwIndex = nCounter;
		m_mapPartySearch[sParty.dwPartyID] = sParty;
		nCounter++;
	}

	MAPPARTYSEARCH_ITER pos = m_mapPartySearch.begin();
	MAPPARTYSEARCH_ITER end = m_mapPartySearch.end();

	GLMSG::SNET_GET_PARTYLIST_FB NetMsgFB;
	NetMsgFB.emFB = EMREQ_PARTYLIST_FB_CLEAR;
	SENDTOCLIENT( dwClientID, &NetMsgFB );

	NetMsgFB.emFB = EMREQ_PARTYLIST_FB_ADD;

	for ( ; pos != end; ++pos )
	{
		PARTYLINKDATA& sParty = pos->second;

		/*Restrictions before sending to client*/
		//if ( sParty.m_wMembers >= MAXPARTY ) continue;
		if( sParty.dwIndex >= MAX_AUCTION_ITEMS )	break;
		GLAGLandMan* pLAND = GetByMapID( sParty.m_sMapID );
		if( pLAND && pLAND->IsInstantMap() )	continue;


		NetMsgFB.sParty = sParty;
		SENDTOCLIENT( dwClientID, &NetMsgFB );
	}

	NetMsgFB.emFB = EMREQ_PARTYLIST_FB_END;
	SENDTOCLIENT( dwClientID, &NetMsgFB );

	return TRUE;
}
BOOL GLAgentServer::MsgReqPartySearchUpdate(NET_MSG_GENERIC* nmg)
{
	GLMSG::SNETPC_REQ_PARTY_SEARCH_UPDATE* pNetMsg = (GLMSG::SNETPC_REQ_PARTY_SEARCH_UPDATE*)nmg;

	VECPARTYSEARCH_ITER iter		=	m_vecPartySearch.begin();
	VECPARTYSEARCH_ITER iter_end	=	m_vecPartySearch.end();

	if (pNetMsg->bDelete)
	{
		for (; iter != iter_end; iter++)
		{
			if ((*iter).dwPartyID == pNetMsg->sParty.dwPartyID)
			{
				m_vecPartySearch.erase ( std::remove(m_vecPartySearch.begin(),m_vecPartySearch.end(),pNetMsg->sParty), m_vecPartySearch.end() );
			}
		}
	}
	else
	{
		BOOL bFound						= FALSE;

		for (; iter != iter_end; iter++)
		{
			if ((*iter).dwPartyID == pNetMsg->sParty.dwPartyID)
			{
				bFound = TRUE;

				if ((*iter).m_dwGaeaID != pNetMsg->sParty.m_dwGaeaID)
					(*iter).m_dwGaeaID = pNetMsg->sParty.m_dwGaeaID;

				if ((*iter).m_wSchool != pNetMsg->sParty.m_wSchool)
					(*iter).m_wSchool = pNetMsg->sParty.m_wSchool;

				if ((*iter).m_wLevel != pNetMsg->sParty.m_wLevel)
					(*iter).m_wLevel = pNetMsg->sParty.m_wLevel;

				if ((*iter).m_emClass != pNetMsg->sParty.m_emClass)
					(*iter).m_emClass = pNetMsg->sParty.m_emClass;

				if ((*iter).m_wMembers != pNetMsg->sParty.m_wMembers)
					(*iter).m_wMembers = pNetMsg->sParty.m_wMembers;

				if ((*iter).m_sMapID != pNetMsg->sParty.m_sMapID)
					(*iter).m_sMapID = pNetMsg->sParty.m_sMapID;

				if ((*iter).sOption != pNetMsg->sParty.sOption)
					(*iter).sOption = pNetMsg->sParty.sOption;

				if (strcmp((*iter).m_szName, pNetMsg->sParty.m_szName) != 0)
					StringCchCopy((*iter).m_szName, CHAR_SZNAME, pNetMsg->sParty.m_szName);

				break;
			}
		}

		if (!bFound)
		{
			PARTYLINKDATA sTEMP;
			sTEMP.m_emClass = pNetMsg->sParty.m_emClass;
			sTEMP.m_sMapID = pNetMsg->sParty.m_sMapID;
			sTEMP.m_wSchool = pNetMsg->sParty.m_wSchool;
			sTEMP.sOption = pNetMsg->sParty.sOption;
			sTEMP.dwPartyID = pNetMsg->sParty.dwPartyID;
			sTEMP.m_dwGaeaID = pNetMsg->sParty.m_dwGaeaID;
			sTEMP.m_wMembers = pNetMsg->sParty.m_wMembers;
			StringCchCopy ( sTEMP.m_szName, CHAR_SZNAME, pNetMsg->sParty.m_szName );
			m_vecPartySearch.push_back(sTEMP);
		}
	}

	return TRUE;
}
/*get process command, Juver, 2017/06/08 */
BOOL GLAgentServer::MsgGmCharGetProc ( NET_MSG_GENERIC* nmg, DWORD dwClientID, DWORD dwGaeaID )
{
	PGLCHARAG pMyCharGM = GetChar ( dwGaeaID );
	if ( !pMyCharGM )							return FALSE;
	if ( UserPrivilegeRank(pMyCharGM->m_dwUserLvl) < USER_GM3 )	return FALSE;

	GLMSG::SNET_GM_CHAR_GETPROC *pNetMsg = (GLMSG::SNET_GM_CHAR_GETPROC *) nmg;
	GLMSG::SNET_GM_CHAR_GETPROC_AGT_FB NetMsgFB;
	GLMSG::SNET_GM_CHAR_GETPROC_AGT_START NetMsgFBStart;

	PGLCHARAG pCHARTARGET = GetChar ( pNetMsg->szCHARNAME );
	if ( !pCHARTARGET )
	{
		NetMsgFB.bOK = FALSE;
		StringCchCopy ( NetMsgFB.szCHARNAME, CHAR_SZNAME, pNetMsg->szCHARNAME );
		SENDTOCLIENT ( dwClientID, &NetMsgFB );
		return FALSE;
	}

	NetMsgFB.bOK = TRUE;
	StringCchCopy ( NetMsgFB.szCHARNAME, CHAR_SZNAME, pNetMsg->szCHARNAME );
	SENDTOCLIENT ( dwClientID, &NetMsgFB );

	NetMsgFBStart.dwGMCHARID = pMyCharGM->m_dwCharID;
	SENDTOCLIENT ( pCHARTARGET->m_dwClientID, &NetMsgFBStart );

	return TRUE;
}

/*get process command, Juver, 2017/06/08 */
BOOL GLAgentServer::MsgGmCharGetProcUpdate ( NET_MSG_GENERIC* nmg, DWORD dwClientID, DWORD dwGaeaID )
{
	GLMSG::SNET_GM_CHAR_GETPROC_UPDATE *pNetMsg = (GLMSG::SNET_GM_CHAR_GETPROC_UPDATE *) nmg;

	PGLCHARAG pCharPlayer = GetChar( dwGaeaID );
	if ( !pCharPlayer ) return FALSE;

	PGLCHARAG pCharGM = GetCharID( pNetMsg->dwGMCHARID );
	if ( !pCharGM ) return FALSE;

	if ( UserPrivilegeRank(pCharGM->m_dwUserLvl) < USER_GM3 )	return FALSE;
	SENDTOCLIENT ( pCharGM->m_dwClientID, nmg );
	
	return TRUE;
}

/*get process command, Juver, 2017/06/08 */
BOOL GLAgentServer::MsgGmCharGetProcUpdateComplete ( NET_MSG_GENERIC* nmg, DWORD dwClientID, DWORD dwGaeaID )
{
	GLMSG::SNET_GM_CHAR_GETPROC_UPDATE_COMPLETE *pNetMsg = (GLMSG::SNET_GM_CHAR_GETPROC_UPDATE_COMPLETE *) nmg;

	PGLCHARAG pCharPlayer = GetChar( dwGaeaID );
	if ( !pCharPlayer ) return FALSE;

	PGLCHARAG pCharGM = GetCharID( pNetMsg->dwGMCHARID );
	if ( !pCharGM ) return FALSE;

	if ( UserPrivilegeRank(pCharGM->m_dwUserLvl) < USER_GM3 )	return FALSE;
	SENDTOCLIENT ( pCharGM->m_dwClientID, nmg );
	
	return TRUE;
}

/////////////////////////////////////////////////////////////////////////////
// LG-7 GlobalRanking
BOOL SortByHighestKill(const STOP_RANK_KILL& lTopRank, const STOP_RANK_KILL& RTopRank)
{
	return lTopRank.dwChaPKWin > RTopRank.dwChaPKWin;
}
/* 7-3-23, pk resurrection - ufdev*/
BOOL SortByHighestResu(const STOP_RANK_RESU& lTopRank, const STOP_RANK_RESU& RTopRank)
{
	return lTopRank.dwChaPKResu > RTopRank.dwChaPKResu;
}
/* 8-7-23 MMR System - ufdev */
BOOL SortByHighestMMR(const STOP_RANK_MMR& lTopRank, const STOP_RANK_MMR& RTopRank)
{
	return lTopRank.dwMMR > RTopRank.dwMMR;
}
/*re-coded LG-7 Global Ranking by DevArt22*/
BOOL SortByHighestKillBr(const STOP_RANK_KILL_BR& lTopRank, const STOP_RANK_KILL_BR& RTopRank)
{
	return lTopRank.dwChaPKWin > RTopRank.dwChaPKWin;
}
/*re-coded LG-7 Global Ranking by DevArt22*/
BOOL SortByHighestKillSw(const STOP_RANK_KILL_SW& lTopRank, const STOP_RANK_KILL_SW& RTopRank)
{
	return lTopRank.dwChaPKWin > RTopRank.dwChaPKWin;
}
/*re-coded LG-7 Global Ranking by DevArt22*/
BOOL SortByHighestKillAr(const STOP_RANK_KILL_AR& lTopRank, const STOP_RANK_KILL_AR& RTopRank)
{
	return lTopRank.dwChaPKWin > RTopRank.dwChaPKWin;
}
/*re-coded LG-7 Global Ranking by DevArt22*/
BOOL SortByHighestKillSh(const STOP_RANK_KILL_SH& lTopRank, const STOP_RANK_KILL_SH& RTopRank)
{
	return lTopRank.dwChaPKWin > RTopRank.dwChaPKWin;
}
/*re-coded LG-7 Global Ranking by DevArt22*/
BOOL SortByHighestKillEx(const STOP_RANK_KILL_EX& lTopRank, const STOP_RANK_KILL_EX& RTopRank)
{
	return lTopRank.dwChaPKWin > RTopRank.dwChaPKWin;
}
/*re-coded LG-7 Global Ranking by DevArt22*/
BOOL SortByHighestKillSc(const STOP_RANK_KILL_SC& lTopRank, const STOP_RANK_KILL_SC& RTopRank)
{
	return lTopRank.dwChaPKWin > RTopRank.dwChaPKWin;
}
/*re-coded LG-7 Global Ranking by DevArt22*/
BOOL SortByHighestKillAs(const STOP_RANK_KILL_AS& lTopRank, const STOP_RANK_KILL_AS& RTopRank)
{
	return lTopRank.dwChaPKWin > RTopRank.dwChaPKWin;
}
BOOL SortByHighestRich(const STOP_RANK_RICH& lTopRank, const STOP_RANK_RICH& RTopRank)
{
	return lTopRank.llnMoney > RTopRank.llnMoney;
}
BOOL SortByHighestWin(const STOP_RANK_GUILD& lTopRank, const STOP_RANK_GUILD& RTopRank)
{
	return lTopRank.wTotalScore > RTopRank.wTotalScore;
}
BOOL SortByOnline(const STOP_RANK_GUILD& lTopRank, const STOP_RANK_GUILD& RTopRank)
{
	return lTopRank.wTotalOnline > RTopRank.wTotalOnline;
}

BOOL GLAgentServer::MsgReqGlobalRanking(NET_MSG_GENERIC* nmg, DWORD dwClientID, DWORD dwGaeaID)
{
	PGLCHARAG pCharAG = GetChar(dwGaeaID);
	if (!pCharAG) return FALSE;

	/*dmk14 disable function for instant map*/
	SMAPNODE* pMAPNODE = m_sMapList.FindMapNode ( pCharAG->m_sCurMapID );
	if ( !pMAPNODE )	return FALSE;
	if ( pMAPNODE->bInstantMap )
	{
		GLMSG::SNETPC_REQ_GLOBAL_RANKING_FB NetMsg;
		NetMsg.emFB		= EM_GLOBAL_RANKING_FB_INVALID_MAP;
		SENDTOCLIENT(pCharAG->m_dwClientID, &NetMsg);

		return FALSE;
	}

	if (!pCharAG->m_bGlobalRanking)
	{
		GLMSG::SNETPC_REQ_GLOBAL_RANKING_FB NetMsg;
		NetMsg.emFB		= EM_GLOBAL_RANKING_FB_DELAY;
		NetMsg.fDelay	= pCharAG->m_fGlobalRanking;
		SENDTOCLIENT(pCharAG->m_dwClientID, &NetMsg);

		return FALSE;
	}

	pCharAG->m_bGlobalRanking = FALSE;

	// Top Kill |
	{
		VEC_TOP_KILL vecTopKill = m_vecTopKill;

		if (!vecTopKill.empty())
		{
			sort(vecTopKill.begin(), vecTopKill.end(), SortByHighestKill);

			{
				GLMSG::SNETPC_REQ_GLOBAL_RANKING_KILL_AGT NetMsgFB;
				NetMsgFB.emFB	= EM_GLOBAL_RANKING_FB_TOP_KILL;
				NetMsgFB.wPart	= 0;

				for (size_t j = 0; j < 10; j++)
				{
					NetMsgFB.sTopKill_[NetMsgFB.wSize] = vecTopKill[j];

					PGLCHARAG pCharAG = GetCharID(vecTopKill[j].dwChaNum);
					if (!pCharAG)	NetMsgFB.sTopKill_[NetMsgFB.wSize].bChaOnline = FALSE;
					else			NetMsgFB.sTopKill_[NetMsgFB.wSize].bChaOnline = TRUE;

					BOOL bGuild = vecTopKill[j].wGuNum ? TRUE : FALSE;
					if (bGuild && vecTopKill[j].wGuNum > 0)
					{
						GLClubMan& cClubMan	= GetClubMan();
						GLCLUB* pCLUB		= cClubMan.GetClub(vecTopKill[j].wGuNum);
						if (pCLUB)
						{
							NetMsgFB.sTopKill_[NetMsgFB.wSize].wGuMarkVer = (WORD)pCLUB->m_dwMarkVER;
							StringCchCopy(NetMsgFB.sTopKill_[NetMsgFB.wSize].szGuName, CHAR_SZNAME, pCLUB->m_szName);
						}
					}

					NetMsgFB.wSize++;

					if (j == vecTopKill.size() - 1)
						break;
				}

				if (NetMsgFB.wSize > 0)
					SENDTOCLIENT(pCharAG->m_dwClientID, &NetMsgFB);
			}

			if (vecTopKill.size() > 10)
			{
				GLMSG::SNETPC_REQ_GLOBAL_RANKING_KILL_AGT NetMsgFB;
				NetMsgFB.emFB	= EM_GLOBAL_RANKING_FB_TOP_KILL;
				NetMsgFB.wPart	= 1;

				for (size_t j = 10; j < 20; j++)
				{
					NetMsgFB.sTopKill_[NetMsgFB.wSize] = vecTopKill[j];

					PGLCHARAG pCharAG = GetCharID(vecTopKill[j].dwChaNum);
					if (!pCharAG)	NetMsgFB.sTopKill_[NetMsgFB.wSize].bChaOnline = FALSE;
					else			NetMsgFB.sTopKill_[NetMsgFB.wSize].bChaOnline = TRUE;

					BOOL bGuild = vecTopKill[j].wGuNum ? TRUE : FALSE;
					if (bGuild && vecTopKill[j].wGuNum > 0)
					{
						GLClubMan& cClubMan	= GetClubMan();
						GLCLUB* pCLUB		= cClubMan.GetClub(vecTopKill[j].wGuNum);
						if (pCLUB)
						{
							NetMsgFB.sTopKill_[NetMsgFB.wSize].wGuMarkVer = (WORD)pCLUB->m_dwMarkVER;
							StringCchCopy(NetMsgFB.sTopKill_[NetMsgFB.wSize].szGuName, CHAR_SZNAME, pCLUB->m_szName);
						}
					}

					NetMsgFB.wSize++;

					if (j == vecTopKill.size() - 1)
						break;
				}

				if (NetMsgFB.wSize > 0)
					SENDTOCLIENT(pCharAG->m_dwClientID, &NetMsgFB);
			}

			if (vecTopKill.size() > 20)
			{
				GLMSG::SNETPC_REQ_GLOBAL_RANKING_KILL_AGT NetMsgFB;
				NetMsgFB.emFB	= EM_GLOBAL_RANKING_FB_TOP_KILL;
				NetMsgFB.wPart	= 2;

				for (size_t j = 20; j < 30; j++)
				{
					NetMsgFB.sTopKill_[NetMsgFB.wSize] = vecTopKill[j];

					PGLCHARAG pCharAG = GetCharID(vecTopKill[j].dwChaNum);
					if (!pCharAG)	NetMsgFB.sTopKill_[NetMsgFB.wSize].bChaOnline = FALSE;
					else			NetMsgFB.sTopKill_[NetMsgFB.wSize].bChaOnline = TRUE;

					BOOL bGuild = vecTopKill[j].wGuNum ? TRUE : FALSE;
					if (bGuild && vecTopKill[j].wGuNum > 0)
					{
						GLClubMan& cClubMan	= GetClubMan();
						GLCLUB* pCLUB		= cClubMan.GetClub(vecTopKill[j].wGuNum);
						if (pCLUB)
						{
							NetMsgFB.sTopKill_[NetMsgFB.wSize].wGuMarkVer = (WORD)pCLUB->m_dwMarkVER;
							StringCchCopy(NetMsgFB.sTopKill_[NetMsgFB.wSize].szGuName, CHAR_SZNAME, pCLUB->m_szName);
						}
					}

					NetMsgFB.wSize++;

					if (j == vecTopKill.size() - 1)
						break;
				}

				if (NetMsgFB.wSize > 0)
					SENDTOCLIENT(pCharAG->m_dwClientID, &NetMsgFB);
			}

			if (vecTopKill.size() > 30)
			{
				GLMSG::SNETPC_REQ_GLOBAL_RANKING_KILL_AGT NetMsgFB;
				NetMsgFB.emFB	= EM_GLOBAL_RANKING_FB_TOP_KILL;
				NetMsgFB.wPart	= 3;

				for (size_t j = 30; j < 40; j++)
				{
					NetMsgFB.sTopKill_[NetMsgFB.wSize] = vecTopKill[j];

					PGLCHARAG pCharAG = GetCharID(vecTopKill[j].dwChaNum);
					if (!pCharAG)	NetMsgFB.sTopKill_[NetMsgFB.wSize].bChaOnline = FALSE;
					else			NetMsgFB.sTopKill_[NetMsgFB.wSize].bChaOnline = TRUE;

					BOOL bGuild = vecTopKill[j].wGuNum ? TRUE : FALSE;
					if (bGuild && vecTopKill[j].wGuNum > 0)
					{
						GLClubMan& cClubMan	= GetClubMan();
						GLCLUB* pCLUB		= cClubMan.GetClub(vecTopKill[j].wGuNum);
						if (pCLUB)
						{
							NetMsgFB.sTopKill_[NetMsgFB.wSize].wGuMarkVer = (WORD)pCLUB->m_dwMarkVER;
							StringCchCopy(NetMsgFB.sTopKill_[NetMsgFB.wSize].szGuName, CHAR_SZNAME, pCLUB->m_szName);
						}
					}

					NetMsgFB.wSize++;

					if (j == vecTopKill.size() - 1)
						break;
				}

				if (NetMsgFB.wSize > 0)
					SENDTOCLIENT(pCharAG->m_dwClientID, &NetMsgFB);
			}

			if (vecTopKill.size() > 40)
			{
				GLMSG::SNETPC_REQ_GLOBAL_RANKING_KILL_AGT NetMsgFB;
				NetMsgFB.emFB	= EM_GLOBAL_RANKING_FB_TOP_KILL;
				NetMsgFB.wPart	= 4;

				for (size_t j = 40; j < 50; j++)
				{
					NetMsgFB.sTopKill_[NetMsgFB.wSize] = vecTopKill[j];

					PGLCHARAG pCharAG = GetCharID(vecTopKill[j].dwChaNum);
					if (!pCharAG)	NetMsgFB.sTopKill_[NetMsgFB.wSize].bChaOnline = FALSE;
					else			NetMsgFB.sTopKill_[NetMsgFB.wSize].bChaOnline = TRUE;

					BOOL bGuild = vecTopKill[j].wGuNum ? TRUE : FALSE;
					if (bGuild && vecTopKill[j].wGuNum > 0)
					{
						GLClubMan& cClubMan	= GetClubMan();
						GLCLUB* pCLUB		= cClubMan.GetClub(vecTopKill[j].wGuNum);
						if (pCLUB)
						{
							NetMsgFB.sTopKill_[NetMsgFB.wSize].wGuMarkVer = (WORD)pCLUB->m_dwMarkVER;
							StringCchCopy(NetMsgFB.sTopKill_[NetMsgFB.wSize].szGuName, CHAR_SZNAME, pCLUB->m_szName);
						}
					}

					NetMsgFB.wSize++;

					if (j == vecTopKill.size() - 1)
						break;
				}

				if (NetMsgFB.wSize > 0)
					SENDTOCLIENT(pCharAG->m_dwClientID, &NetMsgFB);
			}
		}
	}

	/* 7-3-23, pk resurrection - ufdev*/
	{
		VEC_TOP_RESU vecTopResu = m_vecTopResu;

		if (!vecTopResu.empty())
		{
			sort(vecTopResu.begin(), vecTopResu.end(), SortByHighestResu);

			{
				GLMSG::SNETPC_REQ_GLOBAL_RANKING_RESU_AGT NetMsgFB;
				NetMsgFB.emFB	= EM_GLOBAL_RANKING_FB_TOP_RESU;
				NetMsgFB.wPart	= 0;

				for (size_t j = 0; j < 10; j++)
				{
					NetMsgFB.sTopResu_[NetMsgFB.wSize] = vecTopResu[j];

					PGLCHARAG pCharAG = GetCharID(vecTopResu[j].dwChaNum);
					if (!pCharAG)	NetMsgFB.sTopResu_[NetMsgFB.wSize].bChaOnline = FALSE;
					else			NetMsgFB.sTopResu_[NetMsgFB.wSize].bChaOnline = TRUE;

					BOOL bGuild = vecTopResu[j].wGuNum ? TRUE : FALSE;
					if (bGuild && vecTopResu[j].wGuNum > 0)
					{
						GLClubMan& cClubMan	= GetClubMan();
						GLCLUB* pCLUB		= cClubMan.GetClub(vecTopResu[j].wGuNum);
						if (pCLUB)
						{
							NetMsgFB.sTopResu_[NetMsgFB.wSize].wGuMarkVer = (WORD)pCLUB->m_dwMarkVER;
							StringCchCopy(NetMsgFB.sTopResu_[NetMsgFB.wSize].szGuName, CHAR_SZNAME, pCLUB->m_szName);
						}
					}

					NetMsgFB.wSize++;

					if (j == vecTopResu.size() - 1)
						break;
				}

				if (NetMsgFB.wSize > 0)
					SENDTOCLIENT(pCharAG->m_dwClientID, &NetMsgFB);
			}

			if (vecTopResu.size() > 10)
			{
				GLMSG::SNETPC_REQ_GLOBAL_RANKING_RESU_AGT NetMsgFB;
				NetMsgFB.emFB	= EM_GLOBAL_RANKING_FB_TOP_RESU;
				NetMsgFB.wPart	= 1;

				for (size_t j = 10; j < 20; j++)
				{
					NetMsgFB.sTopResu_[NetMsgFB.wSize] = vecTopResu[j];

					PGLCHARAG pCharAG = GetCharID(vecTopResu[j].dwChaNum);
					if (!pCharAG)	NetMsgFB.sTopResu_[NetMsgFB.wSize].bChaOnline = FALSE;
					else			NetMsgFB.sTopResu_[NetMsgFB.wSize].bChaOnline = TRUE;

					BOOL bGuild = vecTopResu[j].wGuNum ? TRUE : FALSE;
					if (bGuild && vecTopResu[j].wGuNum > 0)
					{
						GLClubMan& cClubMan	= GetClubMan();
						GLCLUB* pCLUB		= cClubMan.GetClub(vecTopResu[j].wGuNum);
						if (pCLUB)
						{
							NetMsgFB.sTopResu_[NetMsgFB.wSize].wGuMarkVer = (WORD)pCLUB->m_dwMarkVER;
							StringCchCopy(NetMsgFB.sTopResu_[NetMsgFB.wSize].szGuName, CHAR_SZNAME, pCLUB->m_szName);
						}
					}

					NetMsgFB.wSize++;

					if (j == vecTopResu.size() - 1)
						break;
				}

				if (NetMsgFB.wSize > 0)
					SENDTOCLIENT(pCharAG->m_dwClientID, &NetMsgFB);
			}

			if (vecTopResu.size() > 20)
			{
				GLMSG::SNETPC_REQ_GLOBAL_RANKING_RESU_AGT NetMsgFB;
				NetMsgFB.emFB	= EM_GLOBAL_RANKING_FB_TOP_RESU;
				NetMsgFB.wPart	= 2;

				for (size_t j = 20; j < 30; j++)
				{
					NetMsgFB.sTopResu_[NetMsgFB.wSize] = vecTopResu[j];

					PGLCHARAG pCharAG = GetCharID(vecTopResu[j].dwChaNum);
					if (!pCharAG)	NetMsgFB.sTopResu_[NetMsgFB.wSize].bChaOnline = FALSE;
					else			NetMsgFB.sTopResu_[NetMsgFB.wSize].bChaOnline = TRUE;

					BOOL bGuild = vecTopResu[j].wGuNum ? TRUE : FALSE;
					if (bGuild && vecTopResu[j].wGuNum > 0)
					{
						GLClubMan& cClubMan	= GetClubMan();
						GLCLUB* pCLUB		= cClubMan.GetClub(vecTopResu[j].wGuNum);
						if (pCLUB)
						{
							NetMsgFB.sTopResu_[NetMsgFB.wSize].wGuMarkVer = (WORD)pCLUB->m_dwMarkVER;
							StringCchCopy(NetMsgFB.sTopResu_[NetMsgFB.wSize].szGuName, CHAR_SZNAME, pCLUB->m_szName);
						}
					}

					NetMsgFB.wSize++;

					if (j == vecTopResu.size() - 1)
						break;
				}

				if (NetMsgFB.wSize > 0)
					SENDTOCLIENT(pCharAG->m_dwClientID, &NetMsgFB);
			}

			if (vecTopResu.size() > 30)
			{
				GLMSG::SNETPC_REQ_GLOBAL_RANKING_RESU_AGT NetMsgFB;
				NetMsgFB.emFB	= EM_GLOBAL_RANKING_FB_TOP_RESU;
				NetMsgFB.wPart	= 3;

				for (size_t j = 30; j < 40; j++)
				{
					NetMsgFB.sTopResu_[NetMsgFB.wSize] = vecTopResu[j];

					PGLCHARAG pCharAG = GetCharID(vecTopResu[j].dwChaNum);
					if (!pCharAG)	NetMsgFB.sTopResu_[NetMsgFB.wSize].bChaOnline = FALSE;
					else			NetMsgFB.sTopResu_[NetMsgFB.wSize].bChaOnline = TRUE;

					BOOL bGuild = vecTopResu[j].wGuNum ? TRUE : FALSE;
					if (bGuild && vecTopResu[j].wGuNum > 0)
					{
						GLClubMan& cClubMan	= GetClubMan();
						GLCLUB* pCLUB		= cClubMan.GetClub(vecTopResu[j].wGuNum);
						if (pCLUB)
						{
							NetMsgFB.sTopResu_[NetMsgFB.wSize].wGuMarkVer = (WORD)pCLUB->m_dwMarkVER;
							StringCchCopy(NetMsgFB.sTopResu_[NetMsgFB.wSize].szGuName, CHAR_SZNAME, pCLUB->m_szName);
						}
					}

					NetMsgFB.wSize++;

					if (j == vecTopResu.size() - 1)
						break;
				}

				if (NetMsgFB.wSize > 0)
					SENDTOCLIENT(pCharAG->m_dwClientID, &NetMsgFB);
			}

			if (vecTopResu.size() > 40)
			{
				GLMSG::SNETPC_REQ_GLOBAL_RANKING_RESU_AGT NetMsgFB;
				NetMsgFB.emFB	= EM_GLOBAL_RANKING_FB_TOP_RESU;
				NetMsgFB.wPart	= 4;

				for (size_t j = 40; j < 50; j++)
				{
					NetMsgFB.sTopResu_[NetMsgFB.wSize] = vecTopResu[j];

					PGLCHARAG pCharAG = GetCharID(vecTopResu[j].dwChaNum);
					if (!pCharAG)	NetMsgFB.sTopResu_[NetMsgFB.wSize].bChaOnline = FALSE;
					else			NetMsgFB.sTopResu_[NetMsgFB.wSize].bChaOnline = TRUE;

					BOOL bGuild = vecTopResu[j].wGuNum ? TRUE : FALSE;
					if (bGuild && vecTopResu[j].wGuNum > 0)
					{
						GLClubMan& cClubMan	= GetClubMan();
						GLCLUB* pCLUB		= cClubMan.GetClub(vecTopResu[j].wGuNum);
						if (pCLUB)
						{
							NetMsgFB.sTopResu_[NetMsgFB.wSize].wGuMarkVer = (WORD)pCLUB->m_dwMarkVER;
							StringCchCopy(NetMsgFB.sTopResu_[NetMsgFB.wSize].szGuName, CHAR_SZNAME, pCLUB->m_szName);
						}
					}

					NetMsgFB.wSize++;

					if (j == vecTopResu.size() - 1)
						break;
				}

				if (NetMsgFB.wSize > 0)
					SENDTOCLIENT(pCharAG->m_dwClientID, &NetMsgFB);
			}
		}
	}


	/* 8-7-23 MMR System - ufdev */
	{
		VEC_TOP_MMR vecTopMMR = m_vecTopMMR;

		if (!vecTopMMR.empty())
		{
			sort(vecTopMMR.begin(), vecTopMMR.end(), SortByHighestMMR);

			{
				GLMSG::SNETPC_REQ_GLOBAL_RANKING_MMR_AGT NetMsgFB;
				NetMsgFB.emFB	= EM_GLOBAL_RANKING_FB_TOP_MMR;
				NetMsgFB.wPart	= 0;

				for (size_t j = 0; j < 10; j++)
				{
					NetMsgFB.sTopMMR_[NetMsgFB.wSize] = vecTopMMR[j];

					PGLCHARAG pCharAG = GetCharID(vecTopMMR[j].dwChaNum);
					if (!pCharAG)	NetMsgFB.sTopMMR_[NetMsgFB.wSize].bChaOnline = FALSE;
					else			NetMsgFB.sTopMMR_[NetMsgFB.wSize].bChaOnline = TRUE;

					BOOL bGuild = vecTopMMR[j].wGuNum ? TRUE : FALSE;
					if (bGuild && vecTopMMR[j].wGuNum > 0)
					{
						GLClubMan& cClubMan	= GetClubMan();
						GLCLUB* pCLUB		= cClubMan.GetClub(vecTopMMR[j].wGuNum);
						if (pCLUB)
						{
							NetMsgFB.sTopMMR_[NetMsgFB.wSize].wGuMarkVer = (WORD)pCLUB->m_dwMarkVER;
							StringCchCopy(NetMsgFB.sTopMMR_[NetMsgFB.wSize].szGuName, CHAR_SZNAME, pCLUB->m_szName);
						}
					}

					NetMsgFB.wSize++;

					if (j == vecTopMMR.size() - 1)
						break;
				}

				if (NetMsgFB.wSize > 0)
					SENDTOCLIENT(pCharAG->m_dwClientID, &NetMsgFB);
			}

			if (vecTopMMR.size() > 10)
			{
				GLMSG::SNETPC_REQ_GLOBAL_RANKING_MMR_AGT NetMsgFB;
				NetMsgFB.emFB	= EM_GLOBAL_RANKING_FB_TOP_MMR;
				NetMsgFB.wPart	= 1;

				for (size_t j = 10; j < 20; j++)
				{
					NetMsgFB.sTopMMR_[NetMsgFB.wSize] = vecTopMMR[j];

					PGLCHARAG pCharAG = GetCharID(vecTopMMR[j].dwChaNum);
					if (!pCharAG)	NetMsgFB.sTopMMR_[NetMsgFB.wSize].bChaOnline = FALSE;
					else			NetMsgFB.sTopMMR_[NetMsgFB.wSize].bChaOnline = TRUE;

					BOOL bGuild = vecTopMMR[j].wGuNum ? TRUE : FALSE;
					if (bGuild && vecTopMMR[j].wGuNum > 0)
					{
						GLClubMan& cClubMan	= GetClubMan();
						GLCLUB* pCLUB		= cClubMan.GetClub(vecTopMMR[j].wGuNum);
						if (pCLUB)
						{
							NetMsgFB.sTopMMR_[NetMsgFB.wSize].wGuMarkVer = (WORD)pCLUB->m_dwMarkVER;
							StringCchCopy(NetMsgFB.sTopMMR_[NetMsgFB.wSize].szGuName, CHAR_SZNAME, pCLUB->m_szName);
						}
					}

					NetMsgFB.wSize++;

					if (j == vecTopMMR.size() - 1)
						break;
				}

				if (NetMsgFB.wSize > 0)
					SENDTOCLIENT(pCharAG->m_dwClientID, &NetMsgFB);
			}

			if (vecTopMMR.size() > 20)
			{
				GLMSG::SNETPC_REQ_GLOBAL_RANKING_MMR_AGT NetMsgFB;
				NetMsgFB.emFB	= EM_GLOBAL_RANKING_FB_TOP_MMR;
				NetMsgFB.wPart	= 2;

				for (size_t j = 20; j < 30; j++)
				{
					NetMsgFB.sTopMMR_[NetMsgFB.wSize] = vecTopMMR[j];

					PGLCHARAG pCharAG = GetCharID(vecTopMMR[j].dwChaNum);
					if (!pCharAG)	NetMsgFB.sTopMMR_[NetMsgFB.wSize].bChaOnline = FALSE;
					else			NetMsgFB.sTopMMR_[NetMsgFB.wSize].bChaOnline = TRUE;

					BOOL bGuild = vecTopMMR[j].wGuNum ? TRUE : FALSE;
					if (bGuild && vecTopMMR[j].wGuNum > 0)
					{
						GLClubMan& cClubMan	= GetClubMan();
						GLCLUB* pCLUB		= cClubMan.GetClub(vecTopMMR[j].wGuNum);
						if (pCLUB)
						{
							NetMsgFB.sTopMMR_[NetMsgFB.wSize].wGuMarkVer = (WORD)pCLUB->m_dwMarkVER;
							StringCchCopy(NetMsgFB.sTopMMR_[NetMsgFB.wSize].szGuName, CHAR_SZNAME, pCLUB->m_szName);
						}
					}

					NetMsgFB.wSize++;

					if (j == vecTopMMR.size() - 1)
						break;
				}

				if (NetMsgFB.wSize > 0)
					SENDTOCLIENT(pCharAG->m_dwClientID, &NetMsgFB);
			}

			if (vecTopMMR.size() > 30)
			{
				GLMSG::SNETPC_REQ_GLOBAL_RANKING_MMR_AGT NetMsgFB;
				NetMsgFB.emFB	= EM_GLOBAL_RANKING_FB_TOP_MMR;
				NetMsgFB.wPart	= 3;

				for (size_t j = 30; j < 40; j++)
				{
					NetMsgFB.sTopMMR_[NetMsgFB.wSize] = vecTopMMR[j];

					PGLCHARAG pCharAG = GetCharID(vecTopMMR[j].dwChaNum);
					if (!pCharAG)	NetMsgFB.sTopMMR_[NetMsgFB.wSize].bChaOnline = FALSE;
					else			NetMsgFB.sTopMMR_[NetMsgFB.wSize].bChaOnline = TRUE;

					BOOL bGuild = vecTopMMR[j].wGuNum ? TRUE : FALSE;
					if (bGuild && vecTopMMR[j].wGuNum > 0)
					{
						GLClubMan& cClubMan	= GetClubMan();
						GLCLUB* pCLUB		= cClubMan.GetClub(vecTopMMR[j].wGuNum);
						if (pCLUB)
						{
							NetMsgFB.sTopMMR_[NetMsgFB.wSize].wGuMarkVer = (WORD)pCLUB->m_dwMarkVER;
							StringCchCopy(NetMsgFB.sTopMMR_[NetMsgFB.wSize].szGuName, CHAR_SZNAME, pCLUB->m_szName);
						}
					}

					NetMsgFB.wSize++;

					if (j == vecTopMMR.size() - 1)
						break;
				}

				if (NetMsgFB.wSize > 0)
					SENDTOCLIENT(pCharAG->m_dwClientID, &NetMsgFB);
			}

			if (vecTopMMR.size() > 40)
			{
				GLMSG::SNETPC_REQ_GLOBAL_RANKING_MMR_AGT NetMsgFB;
				NetMsgFB.emFB	= EM_GLOBAL_RANKING_FB_TOP_MMR;
				NetMsgFB.wPart	= 4;

				for (size_t j = 40; j < 50; j++)
				{
					NetMsgFB.sTopMMR_[NetMsgFB.wSize] = vecTopMMR[j];

					PGLCHARAG pCharAG = GetCharID(vecTopMMR[j].dwChaNum);
					if (!pCharAG)	NetMsgFB.sTopMMR_[NetMsgFB.wSize].bChaOnline = FALSE;
					else			NetMsgFB.sTopMMR_[NetMsgFB.wSize].bChaOnline = TRUE;

					BOOL bGuild = vecTopMMR[j].wGuNum ? TRUE : FALSE;
					if (bGuild && vecTopMMR[j].wGuNum > 0)
					{
						GLClubMan& cClubMan	= GetClubMan();
						GLCLUB* pCLUB		= cClubMan.GetClub(vecTopMMR[j].wGuNum);
						if (pCLUB)
						{
							NetMsgFB.sTopMMR_[NetMsgFB.wSize].wGuMarkVer = (WORD)pCLUB->m_dwMarkVER;
							StringCchCopy(NetMsgFB.sTopMMR_[NetMsgFB.wSize].szGuName, CHAR_SZNAME, pCLUB->m_szName);
						}
					}

					NetMsgFB.wSize++;

					if (j == vecTopMMR.size() - 1)
						break;
				}

				if (NetMsgFB.wSize > 0)
					SENDTOCLIENT(pCharAG->m_dwClientID, &NetMsgFB);
			}
		}
	}
	/* 8-7-23 MMR System - ufdev */
	

	/*re-coded LG-7 Global Ranking by DevArt22*/
	// Top Kill Brawler
	{
		VEC_TOP_KILL_BR vecTopKill = m_vecTopKillBr;

		if (!vecTopKill.empty())
		{
			sort(vecTopKill.begin(), vecTopKill.end(), SortByHighestKillBr);

			{
				GLMSG::SNETPC_REQ_GLOBAL_RANKING_BR_AGT NetMsgFB;
				NetMsgFB.emFB	= EM_GLOBAL_RANKING_FB_TOP_BRAWLER;
				NetMsgFB.wPart	= 0;

				for (size_t j = 0; j < 10; j++)
				{
					NetMsgFB.sTopKill_Br[NetMsgFB.wSize] = vecTopKill[j];

					PGLCHARAG pCharAG = GetCharID(vecTopKill[j].dwChaNum);
					if (!pCharAG)	NetMsgFB.sTopKill_Br[NetMsgFB.wSize].bChaOnline = FALSE;
					else			NetMsgFB.sTopKill_Br[NetMsgFB.wSize].bChaOnline = TRUE;

					BOOL bGuild = vecTopKill[j].wGuNum ? TRUE : FALSE;
					if (bGuild && vecTopKill[j].wGuNum > 0)
					{
						GLClubMan& cClubMan	= GetClubMan();
						GLCLUB* pCLUB		= cClubMan.GetClub(vecTopKill[j].wGuNum);
						if (pCLUB)
						{
							NetMsgFB.sTopKill_Br[NetMsgFB.wSize].wGuMarkVer = (WORD)pCLUB->m_dwMarkVER;
							StringCchCopy(NetMsgFB.sTopKill_Br[NetMsgFB.wSize].szGuName, CHAR_SZNAME, pCLUB->m_szName);
						}
					}

					NetMsgFB.wSize++;

					if (j == vecTopKill.size() - 1)
						break;
				}

				if (NetMsgFB.wSize > 0)
					SENDTOCLIENT(pCharAG->m_dwClientID, &NetMsgFB);
			}

			if (vecTopKill.size() > 10)
			{
				GLMSG::SNETPC_REQ_GLOBAL_RANKING_BR_AGT NetMsgFB;
				NetMsgFB.emFB	= EM_GLOBAL_RANKING_FB_TOP_BRAWLER;
				NetMsgFB.wPart	= 1;

				for (size_t j = 10; j < 20; j++)
				{
					NetMsgFB.sTopKill_Br[NetMsgFB.wSize] = vecTopKill[j];

					PGLCHARAG pCharAG = GetCharID(vecTopKill[j].dwChaNum);
					if (!pCharAG)	NetMsgFB.sTopKill_Br[NetMsgFB.wSize].bChaOnline = FALSE;
					else			NetMsgFB.sTopKill_Br[NetMsgFB.wSize].bChaOnline = TRUE;

					BOOL bGuild = vecTopKill[j].wGuNum ? TRUE : FALSE;
					if (bGuild && vecTopKill[j].wGuNum > 0)
					{
						GLClubMan& cClubMan	= GetClubMan();
						GLCLUB* pCLUB		= cClubMan.GetClub(vecTopKill[j].wGuNum);
						if (pCLUB)
						{
							NetMsgFB.sTopKill_Br[NetMsgFB.wSize].wGuMarkVer = (WORD)pCLUB->m_dwMarkVER;
							StringCchCopy(NetMsgFB.sTopKill_Br[NetMsgFB.wSize].szGuName, CHAR_SZNAME, pCLUB->m_szName);
						}
					}

					NetMsgFB.wSize++;

					if (j == vecTopKill.size() - 1)
						break;
				}

				if (NetMsgFB.wSize > 0)
					SENDTOCLIENT(pCharAG->m_dwClientID, &NetMsgFB);
			}

			if (vecTopKill.size() > 20)
			{
				GLMSG::SNETPC_REQ_GLOBAL_RANKING_BR_AGT NetMsgFB;
				NetMsgFB.emFB	= EM_GLOBAL_RANKING_FB_TOP_BRAWLER;
				NetMsgFB.wPart	= 2;

				for (size_t j = 20; j < 30; j++)
				{
					NetMsgFB.sTopKill_Br[NetMsgFB.wSize] = vecTopKill[j];

					PGLCHARAG pCharAG = GetCharID(vecTopKill[j].dwChaNum);
					if (!pCharAG)	NetMsgFB.sTopKill_Br[NetMsgFB.wSize].bChaOnline = FALSE;
					else			NetMsgFB.sTopKill_Br[NetMsgFB.wSize].bChaOnline = TRUE;

					BOOL bGuild = vecTopKill[j].wGuNum ? TRUE : FALSE;
					if (bGuild && vecTopKill[j].wGuNum > 0)
					{
						GLClubMan& cClubMan	= GetClubMan();
						GLCLUB* pCLUB		= cClubMan.GetClub(vecTopKill[j].wGuNum);
						if (pCLUB)
						{
							NetMsgFB.sTopKill_Br[NetMsgFB.wSize].wGuMarkVer = (WORD)pCLUB->m_dwMarkVER;
							StringCchCopy(NetMsgFB.sTopKill_Br[NetMsgFB.wSize].szGuName, CHAR_SZNAME, pCLUB->m_szName);
						}
					}

					NetMsgFB.wSize++;

					if (j == vecTopKill.size() - 1)
						break;
				}

				if (NetMsgFB.wSize > 0)
					SENDTOCLIENT(pCharAG->m_dwClientID, &NetMsgFB);
			}

			if (vecTopKill.size() > 30)
			{
				GLMSG::SNETPC_REQ_GLOBAL_RANKING_BR_AGT NetMsgFB;
				NetMsgFB.emFB	= EM_GLOBAL_RANKING_FB_TOP_BRAWLER;
				NetMsgFB.wPart	= 3;

				for (size_t j = 30; j < 40; j++)
				{
					NetMsgFB.sTopKill_Br[NetMsgFB.wSize] = vecTopKill[j];

					PGLCHARAG pCharAG = GetCharID(vecTopKill[j].dwChaNum);
					if (!pCharAG)	NetMsgFB.sTopKill_Br[NetMsgFB.wSize].bChaOnline = FALSE;
					else			NetMsgFB.sTopKill_Br[NetMsgFB.wSize].bChaOnline = TRUE;

					BOOL bGuild = vecTopKill[j].wGuNum ? TRUE : FALSE;
					if (bGuild && vecTopKill[j].wGuNum > 0)
					{
						GLClubMan& cClubMan	= GetClubMan();
						GLCLUB* pCLUB		= cClubMan.GetClub(vecTopKill[j].wGuNum);
						if (pCLUB)
						{
							NetMsgFB.sTopKill_Br[NetMsgFB.wSize].wGuMarkVer = (WORD)pCLUB->m_dwMarkVER;
							StringCchCopy(NetMsgFB.sTopKill_Br[NetMsgFB.wSize].szGuName, CHAR_SZNAME, pCLUB->m_szName);
						}
					}

					NetMsgFB.wSize++;

					if (j == vecTopKill.size() - 1)
						break;
				}

				if (NetMsgFB.wSize > 0)
					SENDTOCLIENT(pCharAG->m_dwClientID, &NetMsgFB);
			}

			if (vecTopKill.size() > 40)
			{
				GLMSG::SNETPC_REQ_GLOBAL_RANKING_BR_AGT NetMsgFB;
				NetMsgFB.emFB	= EM_GLOBAL_RANKING_FB_TOP_BRAWLER;
				NetMsgFB.wPart	= 4;

				for (size_t j = 40; j < 50; j++)
				{
					NetMsgFB.sTopKill_Br[NetMsgFB.wSize] = vecTopKill[j];

					PGLCHARAG pCharAG = GetCharID(vecTopKill[j].dwChaNum);
					if (!pCharAG)	NetMsgFB.sTopKill_Br[NetMsgFB.wSize].bChaOnline = FALSE;
					else			NetMsgFB.sTopKill_Br[NetMsgFB.wSize].bChaOnline = TRUE;

					BOOL bGuild = vecTopKill[j].wGuNum ? TRUE : FALSE;
					if (bGuild && vecTopKill[j].wGuNum > 0)
					{
						GLClubMan& cClubMan	= GetClubMan();
						GLCLUB* pCLUB		= cClubMan.GetClub(vecTopKill[j].wGuNum);
						if (pCLUB)
						{
							NetMsgFB.sTopKill_Br[NetMsgFB.wSize].wGuMarkVer = (WORD)pCLUB->m_dwMarkVER;
							StringCchCopy(NetMsgFB.sTopKill_Br[NetMsgFB.wSize].szGuName, CHAR_SZNAME, pCLUB->m_szName);
						}
					}

					NetMsgFB.wSize++;

					if (j == vecTopKill.size() - 1)
						break;
				}

				if (NetMsgFB.wSize > 0)
					SENDTOCLIENT(pCharAG->m_dwClientID, &NetMsgFB);
			}
		}
	}

	{
	}

	// Top Kill Swordsman
	{
		VEC_TOP_KILL_SW vecTopKill = m_vecTopKillSw;

		if (!vecTopKill.empty())
		{
			sort(vecTopKill.begin(), vecTopKill.end(), SortByHighestKillSw);

			{
				GLMSG::SNETPC_REQ_GLOBAL_RANKING_SW_AGT NetMsgFB;
				NetMsgFB.emFB	= EM_GLOBAL_RANKING_FB_TOP_SWORD;
				NetMsgFB.wPart	= 0;

				for (size_t j = 0; j < 10; j++)
				{
					NetMsgFB.sTopKill_Sw[NetMsgFB.wSize] = vecTopKill[j];

					PGLCHARAG pCharAG = GetCharID(vecTopKill[j].dwChaNum);
					if (!pCharAG)	NetMsgFB.sTopKill_Sw[NetMsgFB.wSize].bChaOnline = FALSE;
					else			NetMsgFB.sTopKill_Sw[NetMsgFB.wSize].bChaOnline = TRUE;

					BOOL bGuild = vecTopKill[j].wGuNum ? TRUE : FALSE;
					if (bGuild && vecTopKill[j].wGuNum > 0)
					{
						GLClubMan& cClubMan	= GetClubMan();
						GLCLUB* pCLUB		= cClubMan.GetClub(vecTopKill[j].wGuNum);
						if (pCLUB)
						{
							NetMsgFB.sTopKill_Sw[NetMsgFB.wSize].wGuMarkVer = (WORD)pCLUB->m_dwMarkVER;
							StringCchCopy(NetMsgFB.sTopKill_Sw[NetMsgFB.wSize].szGuName, CHAR_SZNAME, pCLUB->m_szName);
						}
					}

					NetMsgFB.wSize++;

					if (j == vecTopKill.size() - 1)
						break;
				}

				if (NetMsgFB.wSize > 0)
					SENDTOCLIENT(pCharAG->m_dwClientID, &NetMsgFB);
			}

			if (vecTopKill.size() > 10)
			{
				GLMSG::SNETPC_REQ_GLOBAL_RANKING_SW_AGT NetMsgFB;
				NetMsgFB.emFB	= EM_GLOBAL_RANKING_FB_TOP_SWORD;
				NetMsgFB.wPart	= 1;

				for (size_t j = 10; j < 20; j++)
				{
					NetMsgFB.sTopKill_Sw[NetMsgFB.wSize] = vecTopKill[j];

					PGLCHARAG pCharAG = GetCharID(vecTopKill[j].dwChaNum);
					if (!pCharAG)	NetMsgFB.sTopKill_Sw[NetMsgFB.wSize].bChaOnline = FALSE;
					else			NetMsgFB.sTopKill_Sw[NetMsgFB.wSize].bChaOnline = TRUE;

					BOOL bGuild = vecTopKill[j].wGuNum ? TRUE : FALSE;
					if (bGuild && vecTopKill[j].wGuNum > 0)
					{
						GLClubMan& cClubMan	= GetClubMan();
						GLCLUB* pCLUB		= cClubMan.GetClub(vecTopKill[j].wGuNum);
						if (pCLUB)
						{
							NetMsgFB.sTopKill_Sw[NetMsgFB.wSize].wGuMarkVer = (WORD)pCLUB->m_dwMarkVER;
							StringCchCopy(NetMsgFB.sTopKill_Sw[NetMsgFB.wSize].szGuName, CHAR_SZNAME, pCLUB->m_szName);
						}
					}

					NetMsgFB.wSize++;

					if (j == vecTopKill.size() - 1)
						break;
				}

				if (NetMsgFB.wSize > 0)
					SENDTOCLIENT(pCharAG->m_dwClientID, &NetMsgFB);
			}

			if (vecTopKill.size() > 20)
			{
				GLMSG::SNETPC_REQ_GLOBAL_RANKING_SW_AGT NetMsgFB;
				NetMsgFB.emFB	= EM_GLOBAL_RANKING_FB_TOP_SWORD;
				NetMsgFB.wPart	= 2;

				for (size_t j = 20; j < 30; j++)
				{
					NetMsgFB.sTopKill_Sw[NetMsgFB.wSize] = vecTopKill[j];

					PGLCHARAG pCharAG = GetCharID(vecTopKill[j].dwChaNum);
					if (!pCharAG)	NetMsgFB.sTopKill_Sw[NetMsgFB.wSize].bChaOnline = FALSE;
					else			NetMsgFB.sTopKill_Sw[NetMsgFB.wSize].bChaOnline = TRUE;

					BOOL bGuild = vecTopKill[j].wGuNum ? TRUE : FALSE;
					if (bGuild && vecTopKill[j].wGuNum > 0)
					{
						GLClubMan& cClubMan	= GetClubMan();
						GLCLUB* pCLUB		= cClubMan.GetClub(vecTopKill[j].wGuNum);
						if (pCLUB)
						{
							NetMsgFB.sTopKill_Sw[NetMsgFB.wSize].wGuMarkVer = (WORD)pCLUB->m_dwMarkVER;
							StringCchCopy(NetMsgFB.sTopKill_Sw[NetMsgFB.wSize].szGuName, CHAR_SZNAME, pCLUB->m_szName);
						}
					}

					NetMsgFB.wSize++;

					if (j == vecTopKill.size() - 1)
						break;
				}

				if (NetMsgFB.wSize > 0)
					SENDTOCLIENT(pCharAG->m_dwClientID, &NetMsgFB);
			}

			if (vecTopKill.size() > 30)
			{
				GLMSG::SNETPC_REQ_GLOBAL_RANKING_SW_AGT NetMsgFB;
				NetMsgFB.emFB	= EM_GLOBAL_RANKING_FB_TOP_SWORD;
				NetMsgFB.wPart	= 3;

				for (size_t j = 30; j < 40; j++)
				{
					NetMsgFB.sTopKill_Sw[NetMsgFB.wSize] = vecTopKill[j];

					PGLCHARAG pCharAG = GetCharID(vecTopKill[j].dwChaNum);
					if (!pCharAG)	NetMsgFB.sTopKill_Sw[NetMsgFB.wSize].bChaOnline = FALSE;
					else			NetMsgFB.sTopKill_Sw[NetMsgFB.wSize].bChaOnline = TRUE;

					BOOL bGuild = vecTopKill[j].wGuNum ? TRUE : FALSE;
					if (bGuild && vecTopKill[j].wGuNum > 0)
					{
						GLClubMan& cClubMan	= GetClubMan();
						GLCLUB* pCLUB		= cClubMan.GetClub(vecTopKill[j].wGuNum);
						if (pCLUB)
						{
							NetMsgFB.sTopKill_Sw[NetMsgFB.wSize].wGuMarkVer = (WORD)pCLUB->m_dwMarkVER;
							StringCchCopy(NetMsgFB.sTopKill_Sw[NetMsgFB.wSize].szGuName, CHAR_SZNAME, pCLUB->m_szName);
						}
					}

					NetMsgFB.wSize++;

					if (j == vecTopKill.size() - 1)
						break;
				}

				if (NetMsgFB.wSize > 0)
					SENDTOCLIENT(pCharAG->m_dwClientID, &NetMsgFB);
			}

			if (vecTopKill.size() > 40)
			{
				GLMSG::SNETPC_REQ_GLOBAL_RANKING_SW_AGT NetMsgFB;
				NetMsgFB.emFB	= EM_GLOBAL_RANKING_FB_TOP_SWORD;
				NetMsgFB.wPart	= 4;

				for (size_t j = 40; j < 50; j++)
				{
					NetMsgFB.sTopKill_Sw[NetMsgFB.wSize] = vecTopKill[j];

					PGLCHARAG pCharAG = GetCharID(vecTopKill[j].dwChaNum);
					if (!pCharAG)	NetMsgFB.sTopKill_Sw[NetMsgFB.wSize].bChaOnline = FALSE;
					else			NetMsgFB.sTopKill_Sw[NetMsgFB.wSize].bChaOnline = TRUE;

					BOOL bGuild = vecTopKill[j].wGuNum ? TRUE : FALSE;
					if (bGuild && vecTopKill[j].wGuNum > 0)
					{
						GLClubMan& cClubMan	= GetClubMan();
						GLCLUB* pCLUB		= cClubMan.GetClub(vecTopKill[j].wGuNum);
						if (pCLUB)
						{
							NetMsgFB.sTopKill_Sw[NetMsgFB.wSize].wGuMarkVer = (WORD)pCLUB->m_dwMarkVER;
							StringCchCopy(NetMsgFB.sTopKill_Sw[NetMsgFB.wSize].szGuName, CHAR_SZNAME, pCLUB->m_szName);
						}
					}

					NetMsgFB.wSize++;

					if (j == vecTopKill.size() - 1)
						break;
				}

				if (NetMsgFB.wSize > 0)
					SENDTOCLIENT(pCharAG->m_dwClientID, &NetMsgFB);
			}
		}
	}

	{
	}

	// Top Kill Archer
	{
		VEC_TOP_KILL_AR vecTopKill = m_vecTopKillAr;

		if (!vecTopKill.empty())
		{
			sort(vecTopKill.begin(), vecTopKill.end(), SortByHighestKillAr);

			{
				GLMSG::SNETPC_REQ_GLOBAL_RANKING_AR_AGT NetMsgFB;
				NetMsgFB.emFB	= EM_GLOBAL_RANKING_FB_TOP_ARCHER;
				NetMsgFB.wPart	= 0;

				for (size_t j = 0; j < 10; j++)
				{
					NetMsgFB.sTopKill_Ar[NetMsgFB.wSize] = vecTopKill[j];

					PGLCHARAG pCharAG = GetCharID(vecTopKill[j].dwChaNum);
					if (!pCharAG)	NetMsgFB.sTopKill_Ar[NetMsgFB.wSize].bChaOnline = FALSE;
					else			NetMsgFB.sTopKill_Ar[NetMsgFB.wSize].bChaOnline = TRUE;

					BOOL bGuild = vecTopKill[j].wGuNum ? TRUE : FALSE;
					if (bGuild && vecTopKill[j].wGuNum > 0)
					{
						GLClubMan& cClubMan	= GetClubMan();
						GLCLUB* pCLUB		= cClubMan.GetClub(vecTopKill[j].wGuNum);
						if (pCLUB)
						{
							NetMsgFB.sTopKill_Ar[NetMsgFB.wSize].wGuMarkVer = (WORD)pCLUB->m_dwMarkVER;
							StringCchCopy(NetMsgFB.sTopKill_Ar[NetMsgFB.wSize].szGuName, CHAR_SZNAME, pCLUB->m_szName);
						}
					}

					NetMsgFB.wSize++;

					if (j == vecTopKill.size() - 1)
						break;
				}

				if (NetMsgFB.wSize > 0)
					SENDTOCLIENT(pCharAG->m_dwClientID, &NetMsgFB);
			}

			if (vecTopKill.size() > 10)
			{
				GLMSG::SNETPC_REQ_GLOBAL_RANKING_AR_AGT NetMsgFB;
				NetMsgFB.emFB	= EM_GLOBAL_RANKING_FB_TOP_ARCHER;
				NetMsgFB.wPart	= 1;

				for (size_t j = 10; j < 20; j++)
				{
					NetMsgFB.sTopKill_Ar[NetMsgFB.wSize] = vecTopKill[j];

					PGLCHARAG pCharAG = GetCharID(vecTopKill[j].dwChaNum);
					if (!pCharAG)	NetMsgFB.sTopKill_Ar[NetMsgFB.wSize].bChaOnline = FALSE;
					else			NetMsgFB.sTopKill_Ar[NetMsgFB.wSize].bChaOnline = TRUE;

					BOOL bGuild = vecTopKill[j].wGuNum ? TRUE : FALSE;
					if (bGuild && vecTopKill[j].wGuNum > 0)
					{
						GLClubMan& cClubMan	= GetClubMan();
						GLCLUB* pCLUB		= cClubMan.GetClub(vecTopKill[j].wGuNum);
						if (pCLUB)
						{
							NetMsgFB.sTopKill_Ar[NetMsgFB.wSize].wGuMarkVer = (WORD)pCLUB->m_dwMarkVER;
							StringCchCopy(NetMsgFB.sTopKill_Ar[NetMsgFB.wSize].szGuName, CHAR_SZNAME, pCLUB->m_szName);
						}
					}

					NetMsgFB.wSize++;

					if (j == vecTopKill.size() - 1)
						break;
				}

				if (NetMsgFB.wSize > 0)
					SENDTOCLIENT(pCharAG->m_dwClientID, &NetMsgFB);
			}

			if (vecTopKill.size() > 20)
			{
				GLMSG::SNETPC_REQ_GLOBAL_RANKING_AR_AGT NetMsgFB;
				NetMsgFB.emFB	= EM_GLOBAL_RANKING_FB_TOP_ARCHER;
				NetMsgFB.wPart	= 2;

				for (size_t j = 20; j < 30; j++)
				{
					NetMsgFB.sTopKill_Ar[NetMsgFB.wSize] = vecTopKill[j];

					PGLCHARAG pCharAG = GetCharID(vecTopKill[j].dwChaNum);
					if (!pCharAG)	NetMsgFB.sTopKill_Ar[NetMsgFB.wSize].bChaOnline = FALSE;
					else			NetMsgFB.sTopKill_Ar[NetMsgFB.wSize].bChaOnline = TRUE;

					BOOL bGuild = vecTopKill[j].wGuNum ? TRUE : FALSE;
					if (bGuild && vecTopKill[j].wGuNum > 0)
					{
						GLClubMan& cClubMan	= GetClubMan();
						GLCLUB* pCLUB		= cClubMan.GetClub(vecTopKill[j].wGuNum);
						if (pCLUB)
						{
							NetMsgFB.sTopKill_Ar[NetMsgFB.wSize].wGuMarkVer = (WORD)pCLUB->m_dwMarkVER;
							StringCchCopy(NetMsgFB.sTopKill_Ar[NetMsgFB.wSize].szGuName, CHAR_SZNAME, pCLUB->m_szName);
						}
					}

					NetMsgFB.wSize++;

					if (j == vecTopKill.size() - 1)
						break;
				}

				if (NetMsgFB.wSize > 0)
					SENDTOCLIENT(pCharAG->m_dwClientID, &NetMsgFB);
			}

			if (vecTopKill.size() > 30)
			{
				GLMSG::SNETPC_REQ_GLOBAL_RANKING_AR_AGT NetMsgFB;
				NetMsgFB.emFB	= EM_GLOBAL_RANKING_FB_TOP_ARCHER;
				NetMsgFB.wPart	= 3;

				for (size_t j = 30; j < 40; j++)
				{
					NetMsgFB.sTopKill_Ar[NetMsgFB.wSize] = vecTopKill[j];

					PGLCHARAG pCharAG = GetCharID(vecTopKill[j].dwChaNum);
					if (!pCharAG)	NetMsgFB.sTopKill_Ar[NetMsgFB.wSize].bChaOnline = FALSE;
					else			NetMsgFB.sTopKill_Ar[NetMsgFB.wSize].bChaOnline = TRUE;

					BOOL bGuild = vecTopKill[j].wGuNum ? TRUE : FALSE;
					if (bGuild && vecTopKill[j].wGuNum > 0)
					{
						GLClubMan& cClubMan	= GetClubMan();
						GLCLUB* pCLUB		= cClubMan.GetClub(vecTopKill[j].wGuNum);
						if (pCLUB)
						{
							NetMsgFB.sTopKill_Ar[NetMsgFB.wSize].wGuMarkVer = (WORD)pCLUB->m_dwMarkVER;
							StringCchCopy(NetMsgFB.sTopKill_Ar[NetMsgFB.wSize].szGuName, CHAR_SZNAME, pCLUB->m_szName);
						}
					}

					NetMsgFB.wSize++;

					if (j == vecTopKill.size() - 1)
						break;
				}

				if (NetMsgFB.wSize > 0)
					SENDTOCLIENT(pCharAG->m_dwClientID, &NetMsgFB);
			}

			if (vecTopKill.size() > 40)
			{
				GLMSG::SNETPC_REQ_GLOBAL_RANKING_AR_AGT NetMsgFB;
				NetMsgFB.emFB	= EM_GLOBAL_RANKING_FB_TOP_ARCHER;
				NetMsgFB.wPart	= 4;

				for (size_t j = 40; j < 50; j++)
				{
					NetMsgFB.sTopKill_Ar[NetMsgFB.wSize] = vecTopKill[j];

					PGLCHARAG pCharAG = GetCharID(vecTopKill[j].dwChaNum);
					if (!pCharAG)	NetMsgFB.sTopKill_Ar[NetMsgFB.wSize].bChaOnline = FALSE;
					else			NetMsgFB.sTopKill_Ar[NetMsgFB.wSize].bChaOnline = TRUE;

					BOOL bGuild = vecTopKill[j].wGuNum ? TRUE : FALSE;
					if (bGuild && vecTopKill[j].wGuNum > 0)
					{
						GLClubMan& cClubMan	= GetClubMan();
						GLCLUB* pCLUB		= cClubMan.GetClub(vecTopKill[j].wGuNum);
						if (pCLUB)
						{
							NetMsgFB.sTopKill_Ar[NetMsgFB.wSize].wGuMarkVer = (WORD)pCLUB->m_dwMarkVER;
							StringCchCopy(NetMsgFB.sTopKill_Ar[NetMsgFB.wSize].szGuName, CHAR_SZNAME, pCLUB->m_szName);
						}
					}

					NetMsgFB.wSize++;

					if (j == vecTopKill.size() - 1)
						break;
				}

				if (NetMsgFB.wSize > 0)
					SENDTOCLIENT(pCharAG->m_dwClientID, &NetMsgFB);
			}
		}
	}

	{
	}

	// Top Kill Shaman
	{
		VEC_TOP_KILL_SH vecTopKill = m_vecTopKillSh;

		if (!vecTopKill.empty())
		{
			sort(vecTopKill.begin(), vecTopKill.end(), SortByHighestKillSh);

			{
				GLMSG::SNETPC_REQ_GLOBAL_RANKING_SH_AGT NetMsgFB;
				NetMsgFB.emFB	= EM_GLOBAL_RANKING_FB_TOP_SHAMAN;
				NetMsgFB.wPart	= 0;

				for (size_t j = 0; j < 10; j++)
				{
					NetMsgFB.sTopKill_Sh[NetMsgFB.wSize] = vecTopKill[j];

					PGLCHARAG pCharAG = GetCharID(vecTopKill[j].dwChaNum);
					if (!pCharAG)	NetMsgFB.sTopKill_Sh[NetMsgFB.wSize].bChaOnline = FALSE;
					else			NetMsgFB.sTopKill_Sh[NetMsgFB.wSize].bChaOnline = TRUE;

					BOOL bGuild = vecTopKill[j].wGuNum ? TRUE : FALSE;
					if (bGuild && vecTopKill[j].wGuNum > 0)
					{
						GLClubMan& cClubMan	= GetClubMan();
						GLCLUB* pCLUB		= cClubMan.GetClub(vecTopKill[j].wGuNum);
						if (pCLUB)
						{
							NetMsgFB.sTopKill_Sh[NetMsgFB.wSize].wGuMarkVer = (WORD)pCLUB->m_dwMarkVER;
							StringCchCopy(NetMsgFB.sTopKill_Sh[NetMsgFB.wSize].szGuName, CHAR_SZNAME, pCLUB->m_szName);
						}
					}

					NetMsgFB.wSize++;

					if (j == vecTopKill.size() - 1)
						break;
				}

				if (NetMsgFB.wSize > 0)
					SENDTOCLIENT(pCharAG->m_dwClientID, &NetMsgFB);
			}

			if (vecTopKill.size() > 10)
			{
				GLMSG::SNETPC_REQ_GLOBAL_RANKING_SH_AGT NetMsgFB;
				NetMsgFB.emFB	= EM_GLOBAL_RANKING_FB_TOP_SHAMAN;
				NetMsgFB.wPart	= 1;

				for (size_t j = 10; j < 20; j++)
				{
					NetMsgFB.sTopKill_Sh[NetMsgFB.wSize] = vecTopKill[j];

					PGLCHARAG pCharAG = GetCharID(vecTopKill[j].dwChaNum);
					if (!pCharAG)	NetMsgFB.sTopKill_Sh[NetMsgFB.wSize].bChaOnline = FALSE;
					else			NetMsgFB.sTopKill_Sh[NetMsgFB.wSize].bChaOnline = TRUE;

					BOOL bGuild = vecTopKill[j].wGuNum ? TRUE : FALSE;
					if (bGuild && vecTopKill[j].wGuNum > 0)
					{
						GLClubMan& cClubMan	= GetClubMan();
						GLCLUB* pCLUB		= cClubMan.GetClub(vecTopKill[j].wGuNum);
						if (pCLUB)
						{
							NetMsgFB.sTopKill_Sh[NetMsgFB.wSize].wGuMarkVer = (WORD)pCLUB->m_dwMarkVER;
							StringCchCopy(NetMsgFB.sTopKill_Sh[NetMsgFB.wSize].szGuName, CHAR_SZNAME, pCLUB->m_szName);
						}
					}

					NetMsgFB.wSize++;

					if (j == vecTopKill.size() - 1)
						break;
				}

				if (NetMsgFB.wSize > 0)
					SENDTOCLIENT(pCharAG->m_dwClientID, &NetMsgFB);
			}

			if (vecTopKill.size() > 20)
			{
				GLMSG::SNETPC_REQ_GLOBAL_RANKING_SH_AGT NetMsgFB;
				NetMsgFB.emFB	= EM_GLOBAL_RANKING_FB_TOP_SHAMAN;
				NetMsgFB.wPart	= 2;

				for (size_t j = 20; j < 30; j++)
				{
					NetMsgFB.sTopKill_Sh[NetMsgFB.wSize] = vecTopKill[j];

					PGLCHARAG pCharAG = GetCharID(vecTopKill[j].dwChaNum);
					if (!pCharAG)	NetMsgFB.sTopKill_Sh[NetMsgFB.wSize].bChaOnline = FALSE;
					else			NetMsgFB.sTopKill_Sh[NetMsgFB.wSize].bChaOnline = TRUE;

					BOOL bGuild = vecTopKill[j].wGuNum ? TRUE : FALSE;
					if (bGuild && vecTopKill[j].wGuNum > 0)
					{
						GLClubMan& cClubMan	= GetClubMan();
						GLCLUB* pCLUB		= cClubMan.GetClub(vecTopKill[j].wGuNum);
						if (pCLUB)
						{
							NetMsgFB.sTopKill_Sh[NetMsgFB.wSize].wGuMarkVer = (WORD)pCLUB->m_dwMarkVER;
							StringCchCopy(NetMsgFB.sTopKill_Sh[NetMsgFB.wSize].szGuName, CHAR_SZNAME, pCLUB->m_szName);
						}
					}

					NetMsgFB.wSize++;

					if (j == vecTopKill.size() - 1)
						break;
				}

				if (NetMsgFB.wSize > 0)
					SENDTOCLIENT(pCharAG->m_dwClientID, &NetMsgFB);
			}

			if (vecTopKill.size() > 30)
			{
				GLMSG::SNETPC_REQ_GLOBAL_RANKING_SH_AGT NetMsgFB;
				NetMsgFB.emFB	= EM_GLOBAL_RANKING_FB_TOP_SHAMAN;
				NetMsgFB.wPart	= 3;

				for (size_t j = 30; j < 40; j++)
				{
					NetMsgFB.sTopKill_Sh[NetMsgFB.wSize] = vecTopKill[j];

					PGLCHARAG pCharAG = GetCharID(vecTopKill[j].dwChaNum);
					if (!pCharAG)	NetMsgFB.sTopKill_Sh[NetMsgFB.wSize].bChaOnline = FALSE;
					else			NetMsgFB.sTopKill_Sh[NetMsgFB.wSize].bChaOnline = TRUE;

					BOOL bGuild = vecTopKill[j].wGuNum ? TRUE : FALSE;
					if (bGuild && vecTopKill[j].wGuNum > 0)
					{
						GLClubMan& cClubMan	= GetClubMan();
						GLCLUB* pCLUB		= cClubMan.GetClub(vecTopKill[j].wGuNum);
						if (pCLUB)
						{
							NetMsgFB.sTopKill_Sh[NetMsgFB.wSize].wGuMarkVer = (WORD)pCLUB->m_dwMarkVER;
							StringCchCopy(NetMsgFB.sTopKill_Sh[NetMsgFB.wSize].szGuName, CHAR_SZNAME, pCLUB->m_szName);
						}
					}

					NetMsgFB.wSize++;

					if (j == vecTopKill.size() - 1)
						break;
				}

				if (NetMsgFB.wSize > 0)
					SENDTOCLIENT(pCharAG->m_dwClientID, &NetMsgFB);
			}

			if (vecTopKill.size() > 40)
			{
				GLMSG::SNETPC_REQ_GLOBAL_RANKING_SH_AGT NetMsgFB;
				NetMsgFB.emFB	= EM_GLOBAL_RANKING_FB_TOP_SHAMAN;
				NetMsgFB.wPart	= 4;

				for (size_t j = 40; j < 50; j++)
				{
					NetMsgFB.sTopKill_Sh[NetMsgFB.wSize] = vecTopKill[j];

					PGLCHARAG pCharAG = GetCharID(vecTopKill[j].dwChaNum);
					if (!pCharAG)	NetMsgFB.sTopKill_Sh[NetMsgFB.wSize].bChaOnline = FALSE;
					else			NetMsgFB.sTopKill_Sh[NetMsgFB.wSize].bChaOnline = TRUE;

					BOOL bGuild = vecTopKill[j].wGuNum ? TRUE : FALSE;
					if (bGuild && vecTopKill[j].wGuNum > 0)
					{
						GLClubMan& cClubMan	= GetClubMan();
						GLCLUB* pCLUB		= cClubMan.GetClub(vecTopKill[j].wGuNum);
						if (pCLUB)
						{
							NetMsgFB.sTopKill_Sh[NetMsgFB.wSize].wGuMarkVer = (WORD)pCLUB->m_dwMarkVER;
							StringCchCopy(NetMsgFB.sTopKill_Sh[NetMsgFB.wSize].szGuName, CHAR_SZNAME, pCLUB->m_szName);
						}
					}

					NetMsgFB.wSize++;

					if (j == vecTopKill.size() - 1)
						break;
				}

				if (NetMsgFB.wSize > 0)
					SENDTOCLIENT(pCharAG->m_dwClientID, &NetMsgFB);
			}
		}
	}

	// Top Kill Extreme
	{
		VEC_TOP_KILL_EX vecTopKill = m_vecTopKillEx;

		if (!vecTopKill.empty())
		{
			sort(vecTopKill.begin(), vecTopKill.end(), SortByHighestKillEx);

			{
				GLMSG::SNETPC_REQ_GLOBAL_RANKING_EX_AGT NetMsgFB;
				NetMsgFB.emFB	= EM_GLOBAL_RANKING_FB_TOP_EXTREME;
				NetMsgFB.wPart	= 0;

				for (size_t j = 0; j < 10; j++)
				{
					NetMsgFB.sTopKill_Ex[NetMsgFB.wSize] = vecTopKill[j];

					PGLCHARAG pCharAG = GetCharID(vecTopKill[j].dwChaNum);
					if (!pCharAG)	NetMsgFB.sTopKill_Ex[NetMsgFB.wSize].bChaOnline = FALSE;
					else			NetMsgFB.sTopKill_Ex[NetMsgFB.wSize].bChaOnline = TRUE;

					BOOL bGuild = vecTopKill[j].wGuNum ? TRUE : FALSE;
					if (bGuild && vecTopKill[j].wGuNum > 0)
					{
						GLClubMan& cClubMan	= GetClubMan();
						GLCLUB* pCLUB		= cClubMan.GetClub(vecTopKill[j].wGuNum);
						if (pCLUB)
						{
							NetMsgFB.sTopKill_Ex[NetMsgFB.wSize].wGuMarkVer = (WORD)pCLUB->m_dwMarkVER;
							StringCchCopy(NetMsgFB.sTopKill_Ex[NetMsgFB.wSize].szGuName, CHAR_SZNAME, pCLUB->m_szName);
						}
					}

					NetMsgFB.wSize++;

					if (j == vecTopKill.size() - 1)
						break;
				}

				if (NetMsgFB.wSize > 0)
					SENDTOCLIENT(pCharAG->m_dwClientID, &NetMsgFB);
			}

			if (vecTopKill.size() > 10)
			{
				GLMSG::SNETPC_REQ_GLOBAL_RANKING_EX_AGT NetMsgFB;
				NetMsgFB.emFB	= EM_GLOBAL_RANKING_FB_TOP_EXTREME;
				NetMsgFB.wPart	= 1;

				for (size_t j = 10; j < 20; j++)
				{
					NetMsgFB.sTopKill_Ex[NetMsgFB.wSize] = vecTopKill[j];

					PGLCHARAG pCharAG = GetCharID(vecTopKill[j].dwChaNum);
					if (!pCharAG)	NetMsgFB.sTopKill_Ex[NetMsgFB.wSize].bChaOnline = FALSE;
					else			NetMsgFB.sTopKill_Ex[NetMsgFB.wSize].bChaOnline = TRUE;

					BOOL bGuild = vecTopKill[j].wGuNum ? TRUE : FALSE;
					if (bGuild && vecTopKill[j].wGuNum > 0)
					{
						GLClubMan& cClubMan	= GetClubMan();
						GLCLUB* pCLUB		= cClubMan.GetClub(vecTopKill[j].wGuNum);
						if (pCLUB)
						{
							NetMsgFB.sTopKill_Ex[NetMsgFB.wSize].wGuMarkVer = (WORD)pCLUB->m_dwMarkVER;
							StringCchCopy(NetMsgFB.sTopKill_Ex[NetMsgFB.wSize].szGuName, CHAR_SZNAME, pCLUB->m_szName);
						}
					}

					NetMsgFB.wSize++;

					if (j == vecTopKill.size() - 1)
						break;
				}

				if (NetMsgFB.wSize > 0)
					SENDTOCLIENT(pCharAG->m_dwClientID, &NetMsgFB);
			}

			if (vecTopKill.size() > 20)
			{
				GLMSG::SNETPC_REQ_GLOBAL_RANKING_EX_AGT NetMsgFB;
				NetMsgFB.emFB	= EM_GLOBAL_RANKING_FB_TOP_EXTREME;
				NetMsgFB.wPart	= 2;

				for (size_t j = 20; j < 30; j++)
				{
					NetMsgFB.sTopKill_Ex[NetMsgFB.wSize] = vecTopKill[j];

					PGLCHARAG pCharAG = GetCharID(vecTopKill[j].dwChaNum);
					if (!pCharAG)	NetMsgFB.sTopKill_Ex[NetMsgFB.wSize].bChaOnline = FALSE;
					else			NetMsgFB.sTopKill_Ex[NetMsgFB.wSize].bChaOnline = TRUE;

					BOOL bGuild = vecTopKill[j].wGuNum ? TRUE : FALSE;
					if (bGuild && vecTopKill[j].wGuNum > 0)
					{
						GLClubMan& cClubMan	= GetClubMan();
						GLCLUB* pCLUB		= cClubMan.GetClub(vecTopKill[j].wGuNum);
						if (pCLUB)
						{
							NetMsgFB.sTopKill_Ex[NetMsgFB.wSize].wGuMarkVer = (WORD)pCLUB->m_dwMarkVER;
							StringCchCopy(NetMsgFB.sTopKill_Ex[NetMsgFB.wSize].szGuName, CHAR_SZNAME, pCLUB->m_szName);
						}
					}

					NetMsgFB.wSize++;

					if (j == vecTopKill.size() - 1)
						break;
				}

				if (NetMsgFB.wSize > 0)
					SENDTOCLIENT(pCharAG->m_dwClientID, &NetMsgFB);
			}

			if (vecTopKill.size() > 30)
			{
				GLMSG::SNETPC_REQ_GLOBAL_RANKING_EX_AGT NetMsgFB;
				NetMsgFB.emFB	= EM_GLOBAL_RANKING_FB_TOP_EXTREME;
				NetMsgFB.wPart	= 3;

				for (size_t j = 30; j < 40; j++)
				{
					NetMsgFB.sTopKill_Ex[NetMsgFB.wSize] = vecTopKill[j];

					PGLCHARAG pCharAG = GetCharID(vecTopKill[j].dwChaNum);
					if (!pCharAG)	NetMsgFB.sTopKill_Ex[NetMsgFB.wSize].bChaOnline = FALSE;
					else			NetMsgFB.sTopKill_Ex[NetMsgFB.wSize].bChaOnline = TRUE;

					BOOL bGuild = vecTopKill[j].wGuNum ? TRUE : FALSE;
					if (bGuild && vecTopKill[j].wGuNum > 0)
					{
						GLClubMan& cClubMan	= GetClubMan();
						GLCLUB* pCLUB		= cClubMan.GetClub(vecTopKill[j].wGuNum);
						if (pCLUB)
						{
							NetMsgFB.sTopKill_Ex[NetMsgFB.wSize].wGuMarkVer = (WORD)pCLUB->m_dwMarkVER;
							StringCchCopy(NetMsgFB.sTopKill_Ex[NetMsgFB.wSize].szGuName, CHAR_SZNAME, pCLUB->m_szName);
						}
					}

					NetMsgFB.wSize++;

					if (j == vecTopKill.size() - 1)
						break;
				}

				if (NetMsgFB.wSize > 0)
					SENDTOCLIENT(pCharAG->m_dwClientID, &NetMsgFB);
			}

			if (vecTopKill.size() > 40)
			{
				GLMSG::SNETPC_REQ_GLOBAL_RANKING_EX_AGT NetMsgFB;
				NetMsgFB.emFB	= EM_GLOBAL_RANKING_FB_TOP_EXTREME;
				NetMsgFB.wPart	= 4;

				for (size_t j = 40; j < 50; j++)
				{
					NetMsgFB.sTopKill_Ex[NetMsgFB.wSize] = vecTopKill[j];

					PGLCHARAG pCharAG = GetCharID(vecTopKill[j].dwChaNum);
					if (!pCharAG)	NetMsgFB.sTopKill_Ex[NetMsgFB.wSize].bChaOnline = FALSE;
					else			NetMsgFB.sTopKill_Ex[NetMsgFB.wSize].bChaOnline = TRUE;

					BOOL bGuild = vecTopKill[j].wGuNum ? TRUE : FALSE;
					if (bGuild && vecTopKill[j].wGuNum > 0)
					{
						GLClubMan& cClubMan	= GetClubMan();
						GLCLUB* pCLUB		= cClubMan.GetClub(vecTopKill[j].wGuNum);
						if (pCLUB)
						{
							NetMsgFB.sTopKill_Ex[NetMsgFB.wSize].wGuMarkVer = (WORD)pCLUB->m_dwMarkVER;
							StringCchCopy(NetMsgFB.sTopKill_Ex[NetMsgFB.wSize].szGuName, CHAR_SZNAME, pCLUB->m_szName);
						}
					}

					NetMsgFB.wSize++;

					if (j == vecTopKill.size() - 1)
						break;
				}

				if (NetMsgFB.wSize > 0)
					SENDTOCLIENT(pCharAG->m_dwClientID, &NetMsgFB);
			}
		}
	}

	// Top Kill Gunner
	{
		VEC_TOP_KILL_SC vecTopKill = m_vecTopKillSc;

		if (!vecTopKill.empty())
		{
			sort(vecTopKill.begin(), vecTopKill.end(), SortByHighestKillSc);

			{
				GLMSG::SNETPC_REQ_GLOBAL_RANKING_SC_AGT NetMsgFB;
				NetMsgFB.emFB	= EM_GLOBAL_RANKING_FB_TOP_GUNNER;
				NetMsgFB.wPart	= 0;

				for (size_t j = 0; j < 10; j++)
				{
					NetMsgFB.sTopKill_Sc[NetMsgFB.wSize] = vecTopKill[j];

					PGLCHARAG pCharAG = GetCharID(vecTopKill[j].dwChaNum);
					if (!pCharAG)	NetMsgFB.sTopKill_Sc[NetMsgFB.wSize].bChaOnline = FALSE;
					else			NetMsgFB.sTopKill_Sc[NetMsgFB.wSize].bChaOnline = TRUE;

					BOOL bGuild = vecTopKill[j].wGuNum ? TRUE : FALSE;
					if (bGuild && vecTopKill[j].wGuNum > 0)
					{
						GLClubMan& cClubMan	= GetClubMan();
						GLCLUB* pCLUB		= cClubMan.GetClub(vecTopKill[j].wGuNum);
						if (pCLUB)
						{
							NetMsgFB.sTopKill_Sc[NetMsgFB.wSize].wGuMarkVer = (WORD)pCLUB->m_dwMarkVER;
							StringCchCopy(NetMsgFB.sTopKill_Sc[NetMsgFB.wSize].szGuName, CHAR_SZNAME, pCLUB->m_szName);
						}
					}

					NetMsgFB.wSize++;

					if (j == vecTopKill.size() - 1)
						break;
				}

				if (NetMsgFB.wSize > 0)
					SENDTOCLIENT(pCharAG->m_dwClientID, &NetMsgFB);
			}

			if (vecTopKill.size() > 10)
			{
				GLMSG::SNETPC_REQ_GLOBAL_RANKING_SC_AGT NetMsgFB;
				NetMsgFB.emFB	= EM_GLOBAL_RANKING_FB_TOP_GUNNER;
				NetMsgFB.wPart	= 1;

				for (size_t j = 10; j < 20; j++)
				{
					NetMsgFB.sTopKill_Sc[NetMsgFB.wSize] = vecTopKill[j];

					PGLCHARAG pCharAG = GetCharID(vecTopKill[j].dwChaNum);
					if (!pCharAG)	NetMsgFB.sTopKill_Sc[NetMsgFB.wSize].bChaOnline = FALSE;
					else			NetMsgFB.sTopKill_Sc[NetMsgFB.wSize].bChaOnline = TRUE;

					BOOL bGuild = vecTopKill[j].wGuNum ? TRUE : FALSE;
					if (bGuild && vecTopKill[j].wGuNum > 0)
					{
						GLClubMan& cClubMan	= GetClubMan();
						GLCLUB* pCLUB		= cClubMan.GetClub(vecTopKill[j].wGuNum);
						if (pCLUB)
						{
							NetMsgFB.sTopKill_Sc[NetMsgFB.wSize].wGuMarkVer = (WORD)pCLUB->m_dwMarkVER;
							StringCchCopy(NetMsgFB.sTopKill_Sc[NetMsgFB.wSize].szGuName, CHAR_SZNAME, pCLUB->m_szName);
						}
					}

					NetMsgFB.wSize++;

					if (j == vecTopKill.size() - 1)
						break;
				}

				if (NetMsgFB.wSize > 0)
					SENDTOCLIENT(pCharAG->m_dwClientID, &NetMsgFB);
			}

			if (vecTopKill.size() > 20)
			{
				GLMSG::SNETPC_REQ_GLOBAL_RANKING_SC_AGT NetMsgFB;
				NetMsgFB.emFB	= EM_GLOBAL_RANKING_FB_TOP_GUNNER;
				NetMsgFB.wPart	= 2;

				for (size_t j = 20; j < 30; j++)
				{
					NetMsgFB.sTopKill_Sc[NetMsgFB.wSize] = vecTopKill[j];

					PGLCHARAG pCharAG = GetCharID(vecTopKill[j].dwChaNum);
					if (!pCharAG)	NetMsgFB.sTopKill_Sc[NetMsgFB.wSize].bChaOnline = FALSE;
					else			NetMsgFB.sTopKill_Sc[NetMsgFB.wSize].bChaOnline = TRUE;

					BOOL bGuild = vecTopKill[j].wGuNum ? TRUE : FALSE;
					if (bGuild && vecTopKill[j].wGuNum > 0)
					{
						GLClubMan& cClubMan	= GetClubMan();
						GLCLUB* pCLUB		= cClubMan.GetClub(vecTopKill[j].wGuNum);
						if (pCLUB)
						{
							NetMsgFB.sTopKill_Sc[NetMsgFB.wSize].wGuMarkVer = (WORD)pCLUB->m_dwMarkVER;
							StringCchCopy(NetMsgFB.sTopKill_Sc[NetMsgFB.wSize].szGuName, CHAR_SZNAME, pCLUB->m_szName);
						}
					}

					NetMsgFB.wSize++;

					if (j == vecTopKill.size() - 1)
						break;
				}

				if (NetMsgFB.wSize > 0)
					SENDTOCLIENT(pCharAG->m_dwClientID, &NetMsgFB);
			}

			if (vecTopKill.size() > 30)
			{
				GLMSG::SNETPC_REQ_GLOBAL_RANKING_SC_AGT NetMsgFB;
				NetMsgFB.emFB	= EM_GLOBAL_RANKING_FB_TOP_GUNNER;
				NetMsgFB.wPart	= 3;

				for (size_t j = 30; j < 40; j++)
				{
					NetMsgFB.sTopKill_Sc[NetMsgFB.wSize] = vecTopKill[j];

					PGLCHARAG pCharAG = GetCharID(vecTopKill[j].dwChaNum);
					if (!pCharAG)	NetMsgFB.sTopKill_Sc[NetMsgFB.wSize].bChaOnline = FALSE;
					else			NetMsgFB.sTopKill_Sc[NetMsgFB.wSize].bChaOnline = TRUE;

					BOOL bGuild = vecTopKill[j].wGuNum ? TRUE : FALSE;
					if (bGuild && vecTopKill[j].wGuNum > 0)
					{
						GLClubMan& cClubMan	= GetClubMan();
						GLCLUB* pCLUB		= cClubMan.GetClub(vecTopKill[j].wGuNum);
						if (pCLUB)
						{
							NetMsgFB.sTopKill_Sc[NetMsgFB.wSize].wGuMarkVer = (WORD)pCLUB->m_dwMarkVER;
							StringCchCopy(NetMsgFB.sTopKill_Sc[NetMsgFB.wSize].szGuName, CHAR_SZNAME, pCLUB->m_szName);
						}
					}

					NetMsgFB.wSize++;

					if (j == vecTopKill.size() - 1)
						break;
				}

				if (NetMsgFB.wSize > 0)
					SENDTOCLIENT(pCharAG->m_dwClientID, &NetMsgFB);
			}

			if (vecTopKill.size() > 40)
			{
				GLMSG::SNETPC_REQ_GLOBAL_RANKING_SC_AGT NetMsgFB;
				NetMsgFB.emFB	= EM_GLOBAL_RANKING_FB_TOP_GUNNER;
				NetMsgFB.wPart	= 4;

				for (size_t j = 40; j < 50; j++)
				{
					NetMsgFB.sTopKill_Sc[NetMsgFB.wSize] = vecTopKill[j];

					PGLCHARAG pCharAG = GetCharID(vecTopKill[j].dwChaNum);
					if (!pCharAG)	NetMsgFB.sTopKill_Sc[NetMsgFB.wSize].bChaOnline = FALSE;
					else			NetMsgFB.sTopKill_Sc[NetMsgFB.wSize].bChaOnline = TRUE;

					BOOL bGuild = vecTopKill[j].wGuNum ? TRUE : FALSE;
					if (bGuild && vecTopKill[j].wGuNum > 0)
					{
						GLClubMan& cClubMan	= GetClubMan();
						GLCLUB* pCLUB		= cClubMan.GetClub(vecTopKill[j].wGuNum);
						if (pCLUB)
						{
							NetMsgFB.sTopKill_Sc[NetMsgFB.wSize].wGuMarkVer = (WORD)pCLUB->m_dwMarkVER;
							StringCchCopy(NetMsgFB.sTopKill_Sc[NetMsgFB.wSize].szGuName, CHAR_SZNAME, pCLUB->m_szName);
						}
					}

					NetMsgFB.wSize++;

					if (j == vecTopKill.size() - 1)
						break;
				}

				if (NetMsgFB.wSize > 0)
					SENDTOCLIENT(pCharAG->m_dwClientID, &NetMsgFB);
			}
		}
	}

	// Top Kill Assassin
	{
		VEC_TOP_KILL_AS vecTopKill = m_vecTopKillAs;

		if (!vecTopKill.empty())
		{
			sort(vecTopKill.begin(), vecTopKill.end(), SortByHighestKillAs);

			{
				GLMSG::SNETPC_REQ_GLOBAL_RANKING_AS_AGT NetMsgFB;
				NetMsgFB.emFB	= EM_GLOBAL_RANKING_FB_TOP_ASSASSIN;
				NetMsgFB.wPart	= 0;

				for (size_t j = 0; j < 10; j++)
				{
					NetMsgFB.sTopKill_As[NetMsgFB.wSize] = vecTopKill[j];

					PGLCHARAG pCharAG = GetCharID(vecTopKill[j].dwChaNum);
					if (!pCharAG)	NetMsgFB.sTopKill_As[NetMsgFB.wSize].bChaOnline = FALSE;
					else			NetMsgFB.sTopKill_As[NetMsgFB.wSize].bChaOnline = TRUE;

					BOOL bGuild = vecTopKill[j].wGuNum ? TRUE : FALSE;
					if (bGuild && vecTopKill[j].wGuNum > 0)
					{
						GLClubMan& cClubMan	= GetClubMan();
						GLCLUB* pCLUB		= cClubMan.GetClub(vecTopKill[j].wGuNum);
						if (pCLUB)
						{
							NetMsgFB.sTopKill_As[NetMsgFB.wSize].wGuMarkVer = (WORD)pCLUB->m_dwMarkVER;
							StringCchCopy(NetMsgFB.sTopKill_As[NetMsgFB.wSize].szGuName, CHAR_SZNAME, pCLUB->m_szName);
						}
					}

					NetMsgFB.wSize++;

					if (j == vecTopKill.size() - 1)
						break;
				}

				if (NetMsgFB.wSize > 0)
					SENDTOCLIENT(pCharAG->m_dwClientID, &NetMsgFB);
			}

			if (vecTopKill.size() > 10)
			{
				GLMSG::SNETPC_REQ_GLOBAL_RANKING_AS_AGT NetMsgFB;
				NetMsgFB.emFB	= EM_GLOBAL_RANKING_FB_TOP_ASSASSIN;
				NetMsgFB.wPart	= 1;

				for (size_t j = 10; j < 20; j++)
				{
					NetMsgFB.sTopKill_As[NetMsgFB.wSize] = vecTopKill[j];

					PGLCHARAG pCharAG = GetCharID(vecTopKill[j].dwChaNum);
					if (!pCharAG)	NetMsgFB.sTopKill_As[NetMsgFB.wSize].bChaOnline = FALSE;
					else			NetMsgFB.sTopKill_As[NetMsgFB.wSize].bChaOnline = TRUE;

					BOOL bGuild = vecTopKill[j].wGuNum ? TRUE : FALSE;
					if (bGuild && vecTopKill[j].wGuNum > 0)
					{
						GLClubMan& cClubMan	= GetClubMan();
						GLCLUB* pCLUB		= cClubMan.GetClub(vecTopKill[j].wGuNum);
						if (pCLUB)
						{
							NetMsgFB.sTopKill_As[NetMsgFB.wSize].wGuMarkVer = (WORD)pCLUB->m_dwMarkVER;
							StringCchCopy(NetMsgFB.sTopKill_As[NetMsgFB.wSize].szGuName, CHAR_SZNAME, pCLUB->m_szName);
						}
					}

					NetMsgFB.wSize++;

					if (j == vecTopKill.size() - 1)
						break;
				}

				if (NetMsgFB.wSize > 0)
					SENDTOCLIENT(pCharAG->m_dwClientID, &NetMsgFB);
			}

			if (vecTopKill.size() > 20)
			{
				GLMSG::SNETPC_REQ_GLOBAL_RANKING_AS_AGT NetMsgFB;
				NetMsgFB.emFB	= EM_GLOBAL_RANKING_FB_TOP_ASSASSIN;
				NetMsgFB.wPart	= 2;

				for (size_t j = 20; j < 30; j++)
				{
					NetMsgFB.sTopKill_As[NetMsgFB.wSize] = vecTopKill[j];

					PGLCHARAG pCharAG = GetCharID(vecTopKill[j].dwChaNum);
					if (!pCharAG)	NetMsgFB.sTopKill_As[NetMsgFB.wSize].bChaOnline = FALSE;
					else			NetMsgFB.sTopKill_As[NetMsgFB.wSize].bChaOnline = TRUE;

					BOOL bGuild = vecTopKill[j].wGuNum ? TRUE : FALSE;
					if (bGuild && vecTopKill[j].wGuNum > 0)
					{
						GLClubMan& cClubMan	= GetClubMan();
						GLCLUB* pCLUB		= cClubMan.GetClub(vecTopKill[j].wGuNum);
						if (pCLUB)
						{
							NetMsgFB.sTopKill_As[NetMsgFB.wSize].wGuMarkVer = (WORD)pCLUB->m_dwMarkVER;
							StringCchCopy(NetMsgFB.sTopKill_As[NetMsgFB.wSize].szGuName, CHAR_SZNAME, pCLUB->m_szName);
						}
					}

					NetMsgFB.wSize++;

					if (j == vecTopKill.size() - 1)
						break;
				}

				if (NetMsgFB.wSize > 0)
					SENDTOCLIENT(pCharAG->m_dwClientID, &NetMsgFB);
			}

			if (vecTopKill.size() > 30)
			{
				GLMSG::SNETPC_REQ_GLOBAL_RANKING_AS_AGT NetMsgFB;
				NetMsgFB.emFB	= EM_GLOBAL_RANKING_FB_TOP_ASSASSIN;
				NetMsgFB.wPart	= 3;

				for (size_t j = 30; j < 40; j++)
				{
					NetMsgFB.sTopKill_As[NetMsgFB.wSize] = vecTopKill[j];

					PGLCHARAG pCharAG = GetCharID(vecTopKill[j].dwChaNum);
					if (!pCharAG)	NetMsgFB.sTopKill_As[NetMsgFB.wSize].bChaOnline = FALSE;
					else			NetMsgFB.sTopKill_As[NetMsgFB.wSize].bChaOnline = TRUE;

					BOOL bGuild = vecTopKill[j].wGuNum ? TRUE : FALSE;
					if (bGuild && vecTopKill[j].wGuNum > 0)
					{
						GLClubMan& cClubMan	= GetClubMan();
						GLCLUB* pCLUB		= cClubMan.GetClub(vecTopKill[j].wGuNum);
						if (pCLUB)
						{
							NetMsgFB.sTopKill_As[NetMsgFB.wSize].wGuMarkVer = (WORD)pCLUB->m_dwMarkVER;
							StringCchCopy(NetMsgFB.sTopKill_As[NetMsgFB.wSize].szGuName, CHAR_SZNAME, pCLUB->m_szName);
						}
					}

					NetMsgFB.wSize++;

					if (j == vecTopKill.size() - 1)
						break;
				}

				if (NetMsgFB.wSize > 0)
					SENDTOCLIENT(pCharAG->m_dwClientID, &NetMsgFB);
			}

			if (vecTopKill.size() > 40)
			{
				GLMSG::SNETPC_REQ_GLOBAL_RANKING_AS_AGT NetMsgFB;
				NetMsgFB.emFB	= EM_GLOBAL_RANKING_FB_TOP_ASSASSIN;
				NetMsgFB.wPart	= 4;

				for (size_t j = 40; j < 50; j++)
				{
					NetMsgFB.sTopKill_As[NetMsgFB.wSize] = vecTopKill[j];

					PGLCHARAG pCharAG = GetCharID(vecTopKill[j].dwChaNum);
					if (!pCharAG)	NetMsgFB.sTopKill_As[NetMsgFB.wSize].bChaOnline = FALSE;
					else			NetMsgFB.sTopKill_As[NetMsgFB.wSize].bChaOnline = TRUE;

					BOOL bGuild = vecTopKill[j].wGuNum ? TRUE : FALSE;
					if (bGuild && vecTopKill[j].wGuNum > 0)
					{
						GLClubMan& cClubMan	= GetClubMan();
						GLCLUB* pCLUB		= cClubMan.GetClub(vecTopKill[j].wGuNum);
						if (pCLUB)
						{
							NetMsgFB.sTopKill_As[NetMsgFB.wSize].wGuMarkVer = (WORD)pCLUB->m_dwMarkVER;
							StringCchCopy(NetMsgFB.sTopKill_As[NetMsgFB.wSize].szGuName, CHAR_SZNAME, pCLUB->m_szName);
						}
					}

					NetMsgFB.wSize++;

					if (j == vecTopKill.size() - 1)
						break;
				}

				if (NetMsgFB.wSize > 0)
					SENDTOCLIENT(pCharAG->m_dwClientID, &NetMsgFB);
			}
		}
	}

	{
	}

	// Top Rich
	{
		VEC_TOP_RICH vecTopRich = m_vecTopRich;

		if (!vecTopRich.empty())
		{
			sort(vecTopRich.begin(), vecTopRich.end(), SortByHighestRich);

			{
				GLMSG::SNETPC_REQ_GLOBAL_RANKING_RICH_AGT NetMsgFB;
				NetMsgFB.emFB	= EM_GLOBAL_RANKING_FB_TOP_RICH;
				NetMsgFB.wPart	= 0;

				for (size_t j = 0; j < 10; j++)
				{
					NetMsgFB.sTopRich_[NetMsgFB.wSize] = vecTopRich[j];

					PGLCHARAG pCharAG = GetCharID(vecTopRich[j].dwChaNum);
					if (!pCharAG)	NetMsgFB.sTopRich_[NetMsgFB.wSize].bChaOnline = FALSE;
					else			NetMsgFB.sTopRich_[NetMsgFB.wSize].bChaOnline = TRUE;

					BOOL bGuild = vecTopRich[j].wGuNum ? TRUE : FALSE;
					if (bGuild && vecTopRich[j].wGuNum > 0)
					{
						GLClubMan& cClubMan	= GetClubMan();
						GLCLUB* pCLUB		= cClubMan.GetClub(vecTopRich[j].wGuNum);
						if (pCLUB)
						{
							NetMsgFB.sTopRich_[NetMsgFB.wSize].wGuMarkVer = (WORD)pCLUB->m_dwMarkVER;
							StringCchCopy(NetMsgFB.sTopRich_[NetMsgFB.wSize].szGuName, CHAR_SZNAME, pCLUB->m_szName);
						}
					}

					NetMsgFB.wSize++;

					if (j == vecTopRich.size() - 1)
						break;
				}

				if (NetMsgFB.wSize > 0)
					SENDTOCLIENT(pCharAG->m_dwClientID, &NetMsgFB);
			}

			if (vecTopRich.size() > 10)
			{
				GLMSG::SNETPC_REQ_GLOBAL_RANKING_RICH_AGT NetMsgFB;
				NetMsgFB.emFB	= EM_GLOBAL_RANKING_FB_TOP_RICH;
				NetMsgFB.wPart	= 1;

				for (size_t j = 10; j < 20; j++)
				{
					NetMsgFB.sTopRich_[NetMsgFB.wSize] = vecTopRich[j];

					PGLCHARAG pCharAG = GetCharID(vecTopRich[j].dwChaNum);
					if (!pCharAG)	NetMsgFB.sTopRich_[NetMsgFB.wSize].bChaOnline = FALSE;
					else			NetMsgFB.sTopRich_[NetMsgFB.wSize].bChaOnline = TRUE;

					BOOL bGuild = vecTopRich[j].wGuNum ? TRUE : FALSE;
					if (bGuild && vecTopRich[j].wGuNum > 0)
					{
						GLClubMan& cClubMan	= GetClubMan();
						GLCLUB* pCLUB		= cClubMan.GetClub(vecTopRich[j].wGuNum);
						if (pCLUB)
						{
							NetMsgFB.sTopRich_[NetMsgFB.wSize].wGuMarkVer = (WORD)pCLUB->m_dwMarkVER;
							StringCchCopy(NetMsgFB.sTopRich_[NetMsgFB.wSize].szGuName, CHAR_SZNAME, pCLUB->m_szName);
						}
					}

					NetMsgFB.wSize++;

					if (j == vecTopRich.size() - 1)
						break;
				}

				if (NetMsgFB.wSize > 0)
					SENDTOCLIENT(pCharAG->m_dwClientID, &NetMsgFB);
			}

			if (vecTopRich.size() > 20)
			{
				GLMSG::SNETPC_REQ_GLOBAL_RANKING_RICH_AGT NetMsgFB;
				NetMsgFB.emFB	= EM_GLOBAL_RANKING_FB_TOP_RICH;
				NetMsgFB.wPart	= 2;

				for (size_t j = 20; j < 30; j++)
				{
					NetMsgFB.sTopRich_[NetMsgFB.wSize] = vecTopRich[j];

					PGLCHARAG pCharAG = GetCharID(vecTopRich[j].dwChaNum);
					if (!pCharAG)	NetMsgFB.sTopRich_[NetMsgFB.wSize].bChaOnline = FALSE;
					else			NetMsgFB.sTopRich_[NetMsgFB.wSize].bChaOnline = TRUE;

					BOOL bGuild = vecTopRich[j].wGuNum ? TRUE : FALSE;
					if (bGuild && vecTopRich[j].wGuNum > 0)
					{
						GLClubMan& cClubMan	= GetClubMan();
						GLCLUB* pCLUB		= cClubMan.GetClub(vecTopRich[j].wGuNum);
						if (pCLUB)
						{
							NetMsgFB.sTopRich_[NetMsgFB.wSize].wGuMarkVer = (WORD)pCLUB->m_dwMarkVER;
							StringCchCopy(NetMsgFB.sTopRich_[NetMsgFB.wSize].szGuName, CHAR_SZNAME, pCLUB->m_szName);
						}
					}

					NetMsgFB.wSize++;

					if (j == vecTopRich.size() - 1)
						break;
				}

				if (NetMsgFB.wSize > 0)
					SENDTOCLIENT(pCharAG->m_dwClientID, &NetMsgFB);
			}

			if (vecTopRich.size() > 30)
			{
				GLMSG::SNETPC_REQ_GLOBAL_RANKING_RICH_AGT NetMsgFB;
				NetMsgFB.emFB	= EM_GLOBAL_RANKING_FB_TOP_RICH;
				NetMsgFB.wPart	= 3;

				for (size_t j = 30; j < 40; j++)
				{
					NetMsgFB.sTopRich_[NetMsgFB.wSize] = vecTopRich[j];

					PGLCHARAG pCharAG = GetCharID(vecTopRich[j].dwChaNum);
					if (!pCharAG)	NetMsgFB.sTopRich_[NetMsgFB.wSize].bChaOnline = FALSE;
					else			NetMsgFB.sTopRich_[NetMsgFB.wSize].bChaOnline = TRUE;

					BOOL bGuild = vecTopRich[j].wGuNum ? TRUE : FALSE;
					if (bGuild && vecTopRich[j].wGuNum > 0)
					{
						GLClubMan& cClubMan	= GetClubMan();
						GLCLUB* pCLUB		= cClubMan.GetClub(vecTopRich[j].wGuNum);
						if (pCLUB)
						{
							NetMsgFB.sTopRich_[NetMsgFB.wSize].wGuMarkVer = (WORD)pCLUB->m_dwMarkVER;
							StringCchCopy(NetMsgFB.sTopRich_[NetMsgFB.wSize].szGuName, CHAR_SZNAME, pCLUB->m_szName);
						}
					}

					NetMsgFB.wSize++;

					if (j == vecTopRich.size() - 1)
						break;
				}

				if (NetMsgFB.wSize > 0)
					SENDTOCLIENT(pCharAG->m_dwClientID, &NetMsgFB);
			}

			if (vecTopRich.size() > 40)
			{
				GLMSG::SNETPC_REQ_GLOBAL_RANKING_RICH_AGT NetMsgFB;
				NetMsgFB.emFB	= EM_GLOBAL_RANKING_FB_TOP_RICH;
				NetMsgFB.wPart	= 4;

				for (size_t j = 40; j < 50; j++)
				{
					NetMsgFB.sTopRich_[NetMsgFB.wSize] = vecTopRich[j];

					PGLCHARAG pCharAG = GetCharID(vecTopRich[j].dwChaNum);
					if (!pCharAG)	NetMsgFB.sTopRich_[NetMsgFB.wSize].bChaOnline = FALSE;
					else			NetMsgFB.sTopRich_[NetMsgFB.wSize].bChaOnline = TRUE;

					BOOL bGuild = vecTopRich[j].wGuNum ? TRUE : FALSE;
					if (bGuild && vecTopRich[j].wGuNum > 0)
					{
						GLClubMan& cClubMan	= GetClubMan();
						GLCLUB* pCLUB		= cClubMan.GetClub(vecTopRich[j].wGuNum);
						if (pCLUB)
						{
							NetMsgFB.sTopRich_[NetMsgFB.wSize].wGuMarkVer = (WORD)pCLUB->m_dwMarkVER;
							StringCchCopy(NetMsgFB.sTopRich_[NetMsgFB.wSize].szGuName, CHAR_SZNAME, pCLUB->m_szName);
						}
					}

					NetMsgFB.wSize++;

					if (j == vecTopRich.size() - 1)
						break;
				}

				if (NetMsgFB.wSize > 0)
					SENDTOCLIENT(pCharAG->m_dwClientID, &NetMsgFB);
			}
		}
	}

	{
	}

// Top GUild (use real score/death/resu from m_vecTopGuild)
{
    // 1) ������Ť�ṹ��Ѻ��� Agent �������ԧ
    VEC_TOP_GUILD vecTopGuild = m_vecTopGuild;

    GLClubMan& cClubMan = GetClubMan();

    // 2) ��������Ū���/���/�ç��/�ӹǹ��/�͹�Ź� �ҡ ClubMan
    for ( size_t i = 0; i < vecTopGuild.size(); ++i )
    {
        GLCLUB* pCLUB = cClubMan.GetClub( (DWORD)vecTopGuild[i].wGuNum );
        if ( pCLUB && pCLUB->m_dwID > 0 )
        {
            vecTopGuild[i].wGuMarkVer = (WORD)pCLUB->m_dwMarkVER;
            vecTopGuild[i].wRank      = (WORD)pCLUB->m_dwRank;
            StringCchCopy( vecTopGuild[i].szGuName, CHAR_SZNAME, pCLUB->m_szName );

            vecTopGuild[i].wTotalMember = (WORD)pCLUB->m_mapMembers.size();
            vecTopGuild[i].wTotalOnline = 0;

            CLUBMEMBERS_ITER pos = pCLUB->m_mapMembers.begin();
            CLUBMEMBERS_ITER end = pCLUB->m_mapMembers.end();
            PGLCHARAG pMemberOn = NULL;

            for ( ; pos != end; ++pos )
            {
                pMemberOn = GetCharID( (*pos).first );
                if ( pMemberOn ) vecTopGuild[i].wTotalOnline++;
            }
        }
    }

    // 3) �Ѵ�ѹ�Ѻ���� ���ṹ�����Ѻ� (������͹�Ź�)
    if ( !vecTopGuild.empty() )
    {
        sort( vecTopGuild.begin(), vecTopGuild.end(), SortByHighestWin );

        GLMSG::SNETPC_REQ_GLOBAL_RANKING_GUILD_AGT NetMsgFB;
        NetMsgFB.emFB  = EM_GLOBAL_RANKING_FB_TOP_GUILD;
        NetMsgFB.wPart = 0;

        size_t nSend = vecTopGuild.size();
        if ( nSend > 20 ) nSend = 20;

        for ( size_t j = 0; j < nSend; ++j )
        {
            NetMsgFB.sTopGuild_[NetMsgFB.wSize] = vecTopGuild[j];
            NetMsgFB.wSize++;
        }

        if ( NetMsgFB.wSize > 0 )
            SENDTOCLIENT( pCharAG->m_dwClientID, &NetMsgFB );
    }
}

	

	return TRUE;
}

BOOL GLAgentServer::MsgReqGlobalRankingKillUpdate(NET_MSG_GENERIC* nmg)
{
	GLMSG::SNETPC_REQ_GLOBAL_RANKING_KILL_UPDATE* pNetMsg = (GLMSG::SNETPC_REQ_GLOBAL_RANKING_KILL_UPDATE*)nmg;

	if (pNetMsg->bWIN)
	{
		// Top Kill
		{
			BOOL bFound					= FALSE;
			VEC_TOP_KILL_ITER iter		= m_vecTopKill.begin();
			VEC_TOP_KILL_ITER iter_end	= m_vecTopKill.end();

			for (; iter != iter_end; iter++)
			{
				if ((*iter).dwChaNum == pNetMsg->sTopKill.dwChaNum)
				{
					bFound = TRUE;

					if (strcmp((*iter).szChaName, pNetMsg->sTopKill.szChaName) != 0)
						StringCchCopy((*iter).szChaName, CHAR_SZNAME, pNetMsg->sTopKill.szChaName);

					if ((*iter).wChaLevel != pNetMsg->sTopKill.wChaLevel)
						(*iter).wChaLevel = pNetMsg->sTopKill.wChaLevel;

					if ((*iter).wChaSchool != pNetMsg->sTopKill.wChaSchool)
						(*iter).wChaSchool = pNetMsg->sTopKill.wChaSchool;

					if ((*iter).wGuNum != pNetMsg->sTopKill.wGuNum)
						(*iter).wGuNum = pNetMsg->sTopKill.wGuNum;

					if ((*iter).wGuMarkVer != pNetMsg->sTopKill.wGuMarkVer)
						(*iter).wGuMarkVer = pNetMsg->sTopKill.wGuMarkVer;

					if (strcmp((*iter).szGuName, pNetMsg->sTopKill.szGuName) != 0)
						StringCchCopy((*iter).szGuName, CHAR_SZNAME, pNetMsg->sTopKill.szGuName);

					(*iter).dwChaPKWin = pNetMsg->sTopKill.dwChaPKWin;

					break;
				}
			}

			if (!bFound)
			{
				STOP_RANK_KILL sTEMP;
				sTEMP.dwChaNum		= pNetMsg->sTopKill.dwChaNum;
				StringCchCopy(sTEMP.szChaName, CHAR_SZNAME, pNetMsg->sTopKill.szChaName);
				sTEMP.wChaLevel		= pNetMsg->sTopKill.wChaLevel;
				sTEMP.nChaClass		= pNetMsg->sTopKill.nChaClass;
				sTEMP.wChaSchool	= pNetMsg->sTopKill.wChaSchool;
				sTEMP.wGuNum		= pNetMsg->sTopKill.wGuNum;
				sTEMP.wGuMarkVer	= pNetMsg->sTopKill.wGuMarkVer;
				StringCchCopy(sTEMP.szGuName, CHAR_SZNAME, pNetMsg->sTopKill.szGuName);
				sTEMP.dwChaPKWin	= pNetMsg->sTopKill.dwChaPKWin;
				sTEMP.dwChaPKLoss	= pNetMsg->sTopKill.dwChaPKLoss;

				m_vecTopKill.push_back( sTEMP );
			}
		}
	}
	else
	{
		// Top Kill
		{
			VEC_TOP_KILL_ITER iter		= m_vecTopKill.begin();
			VEC_TOP_KILL_ITER iter_end	= m_vecTopKill.end();

			for (; iter != iter_end; iter++)
			{
				if ((*iter).dwChaNum == pNetMsg->sTopKill.dwChaNum)
				{
					if (strcmp((*iter).szChaName, pNetMsg->sTopKill.szChaName) != 0)
						StringCchCopy((*iter).szChaName, CHAR_SZNAME, pNetMsg->sTopKill.szChaName);

					if ((*iter).wChaLevel != pNetMsg->sTopKill.wChaLevel)
						(*iter).wChaLevel = pNetMsg->sTopKill.wChaLevel;

					if ((*iter).wChaSchool != pNetMsg->sTopKill.wChaSchool)
						(*iter).wChaSchool = pNetMsg->sTopKill.wChaSchool;

					if ((*iter).wGuNum != pNetMsg->sTopKill.wGuNum)
						(*iter).wGuNum = pNetMsg->sTopKill.wGuNum;

					if ((*iter).wGuMarkVer != pNetMsg->sTopKill.wGuMarkVer)
						(*iter).wGuMarkVer = pNetMsg->sTopKill.wGuMarkVer;

					if (strcmp((*iter).szGuName, pNetMsg->sTopKill.szGuName) != 0)
						StringCchCopy((*iter).szGuName, CHAR_SZNAME, pNetMsg->sTopKill.szGuName);

					(*iter).dwChaPKLoss = pNetMsg->sTopKill.dwChaPKLoss;

					break;
				}
			}
		}
	}

	return TRUE;
}

/*9-30-23, Guild Real Time Update - ufdev*/
BOOL GLAgentServer::MsgReqGlobalRankingGuildUpdate(NET_MSG_GENERIC* nmg)
{
	GLMSG::SNETPC_REQ_GLOBAL_RANKING_GUILD_UPDATE* pNetMsg = (GLMSG::SNETPC_REQ_GLOBAL_RANKING_GUILD_UPDATE*)nmg;

	if (pNetMsg->bWIN)
	{
		// Top Kill
		{
			BOOL bFound					= FALSE;
			VEC_TOP_GUILD_ITER iter		= m_vecTopGuild.begin();
			VEC_TOP_GUILD_ITER iter_end	= m_vecTopGuild.end();

			for (; iter != iter_end; iter++)
			{
				if ((*iter).wGuNum == pNetMsg->sTopGuild.wGuNum)
				{
					bFound = TRUE;

					if ((*iter).wGuMarkVer != pNetMsg->sTopGuild.wGuMarkVer)
						(*iter).wGuMarkVer = pNetMsg->sTopGuild.wGuMarkVer;

					if (strcmp((*iter).szGuName, pNetMsg->sTopGuild.szGuName) != 0)
						StringCchCopy((*iter).szGuName, CHAR_SZNAME, pNetMsg->sTopGuild.szGuName);

					(*iter).wTotalScore += pNetMsg->sTopGuild.wTotalScore;

					break;
				}
			}

			if (!bFound)
			{
				STOP_RANK_GUILD sTEMP;
				sTEMP.wGuNum		= pNetMsg->sTopGuild.wGuNum;
				sTEMP.wGuMarkVer	= pNetMsg->sTopGuild.wGuMarkVer;
				StringCchCopy(sTEMP.szGuName, CHAR_SZNAME, pNetMsg->sTopGuild.szGuName);
				sTEMP.wTotalScore	= pNetMsg->sTopGuild.wTotalScore;
				sTEMP.wTotalDeath	= pNetMsg->sTopGuild.wTotalDeath;
				sTEMP.wTotalResu	= pNetMsg->sTopGuild.wTotalResu;

				m_vecTopGuild.push_back( sTEMP );
			}
		}
	}
	else if ( pNetMsg->bRESU )
	{
		// Top Kill
		{
			BOOL bFound					= FALSE;
			VEC_TOP_GUILD_ITER iter		= m_vecTopGuild.begin();
			VEC_TOP_GUILD_ITER iter_end	= m_vecTopGuild.end();

			for (; iter != iter_end; iter++)
			{
				if ((*iter).wGuNum == pNetMsg->sTopGuild.wGuNum)
				{
					bFound = TRUE;

					if ((*iter).wGuMarkVer != pNetMsg->sTopGuild.wGuMarkVer)
						(*iter).wGuMarkVer = pNetMsg->sTopGuild.wGuMarkVer;

					if (strcmp((*iter).szGuName, pNetMsg->sTopGuild.szGuName) != 0)
						StringCchCopy((*iter).szGuName, CHAR_SZNAME, pNetMsg->sTopGuild.szGuName);

					(*iter).wTotalResu += pNetMsg->sTopGuild.wTotalResu;

					break;
				}
			}

			if (!bFound)
			{
				STOP_RANK_GUILD sTEMP;
				sTEMP.wGuNum		= pNetMsg->sTopGuild.wGuNum;
				sTEMP.wGuMarkVer	= pNetMsg->sTopGuild.wGuMarkVer;
				StringCchCopy(sTEMP.szGuName, CHAR_SZNAME, pNetMsg->sTopGuild.szGuName);
				sTEMP.wTotalScore	= pNetMsg->sTopGuild.wTotalScore;
				sTEMP.wTotalDeath	= pNetMsg->sTopGuild.wTotalDeath;
				sTEMP.wTotalResu	= pNetMsg->sTopGuild.wTotalResu;

				m_vecTopGuild.push_back( sTEMP );
			}
		}

	}
	else
	{
		// Top Guild
		{
			VEC_TOP_GUILD_ITER iter		= m_vecTopGuild.begin();
			VEC_TOP_GUILD_ITER iter_end	= m_vecTopGuild.end();

			for (; iter != iter_end; iter++)
			{
				if ((*iter).wGuNum == pNetMsg->sTopGuild.wGuNum)
				{
					if ((*iter).wGuNum != pNetMsg->sTopGuild.wGuNum)
						(*iter).wGuNum = pNetMsg->sTopGuild.wGuNum;

					if ((*iter).wGuMarkVer != pNetMsg->sTopGuild.wGuMarkVer)
						(*iter).wGuMarkVer = pNetMsg->sTopGuild.wGuMarkVer;

					if (strcmp((*iter).szGuName, pNetMsg->sTopGuild.szGuName) != 0)
						StringCchCopy((*iter).szGuName, CHAR_SZNAME, pNetMsg->sTopGuild.szGuName);

					(*iter).wTotalDeath += pNetMsg->sTopGuild.wTotalDeath;

					break;
				}
			}
		}
	}

	return TRUE;
}

/* 7-3-23, pk resurrection - ufdev*/
BOOL GLAgentServer::MsgReqGlobalRankingResuUpdate(NET_MSG_GENERIC* nmg)
{
	GLMSG::SNETPC_REQ_GLOBAL_RANKING_RESU_UPDATE* pNetMsg = (GLMSG::SNETPC_REQ_GLOBAL_RANKING_RESU_UPDATE*)nmg;

	if (pNetMsg->bRESU)
	{
		{
			BOOL bFound					= FALSE;
			VEC_TOP_RESU_ITER iter		= m_vecTopResu.begin();
			VEC_TOP_RESU_ITER iter_end	= m_vecTopResu.end();

			for (; iter != iter_end; iter++)
			{
				if ((*iter).dwChaNum == pNetMsg->sTopResu.dwChaNum)
				{
					bFound = TRUE;

					if (strcmp((*iter).szChaName, pNetMsg->sTopResu.szChaName) != 0)
						StringCchCopy((*iter).szChaName, CHAR_SZNAME, pNetMsg->sTopResu.szChaName);

					if ((*iter).wChaLevel != pNetMsg->sTopResu.wChaLevel)
						(*iter).wChaLevel = pNetMsg->sTopResu.wChaLevel;

					if ((*iter).wChaSchool != pNetMsg->sTopResu.wChaSchool)
						(*iter).wChaSchool = pNetMsg->sTopResu.wChaSchool;

					if ((*iter).wGuNum != pNetMsg->sTopResu.wGuNum)
						(*iter).wGuNum = pNetMsg->sTopResu.wGuNum;

					if ((*iter).wGuMarkVer != pNetMsg->sTopResu.wGuMarkVer)
						(*iter).wGuMarkVer = pNetMsg->sTopResu.wGuMarkVer;

					if (strcmp((*iter).szGuName, pNetMsg->sTopResu.szGuName) != 0)
						StringCchCopy((*iter).szGuName, CHAR_SZNAME, pNetMsg->sTopResu.szGuName);

					(*iter).dwChaPKResu = pNetMsg->sTopResu.dwChaPKResu;

					break;
				}
			}

			if (!bFound)
			{
				STOP_RANK_RESU sTEMP;
				sTEMP.dwChaNum		= pNetMsg->sTopResu.dwChaNum;
				StringCchCopy(sTEMP.szChaName, CHAR_SZNAME, pNetMsg->sTopResu.szChaName);
				sTEMP.wChaLevel		= pNetMsg->sTopResu.wChaLevel;
				sTEMP.nChaClass		= pNetMsg->sTopResu.nChaClass;
				sTEMP.wChaSchool	= pNetMsg->sTopResu.wChaSchool;
				sTEMP.wGuNum		= pNetMsg->sTopResu.wGuNum;
				sTEMP.wGuMarkVer	= pNetMsg->sTopResu.wGuMarkVer;
				StringCchCopy(sTEMP.szGuName, CHAR_SZNAME, pNetMsg->sTopResu.szGuName);
				sTEMP.dwChaPKResu	= pNetMsg->sTopResu.dwChaPKResu;

				m_vecTopResu.push_back( sTEMP );
			}
		}
	}

	return TRUE;
}


/* 8-7-23 MMR System - ufdev */
BOOL GLAgentServer::MsgReqGlobalRankingMMRUpdate(NET_MSG_GENERIC* nmg)
{
	GLMSG::SNETPC_REQ_GLOBAL_RANKING_MMR_UPDATE* pNetMsg = (GLMSG::SNETPC_REQ_GLOBAL_RANKING_MMR_UPDATE*)nmg;

	if (pNetMsg->bGainMMR)
	{
		{
			BOOL bFound					= FALSE;
			VEC_TOP_MMR_ITER iter		= m_vecTopMMR.begin();
			VEC_TOP_MMR_ITER iter_end	= m_vecTopMMR.end();

			for (; iter != iter_end; iter++)
			{
				if ((*iter).dwChaNum == pNetMsg->sTopMMR.dwChaNum)
				{
					bFound = TRUE;

					if (strcmp((*iter).szChaName, pNetMsg->sTopMMR.szChaName) != 0)
						StringCchCopy((*iter).szChaName, CHAR_SZNAME, pNetMsg->sTopMMR.szChaName);

					if ((*iter).wChaLevel != pNetMsg->sTopMMR.wChaLevel)
						(*iter).wChaLevel = pNetMsg->sTopMMR.wChaLevel;

					if ((*iter).wChaSchool != pNetMsg->sTopMMR.wChaSchool)
						(*iter).wChaSchool = pNetMsg->sTopMMR.wChaSchool;

					if ((*iter).wGuNum != pNetMsg->sTopMMR.wGuNum)
						(*iter).wGuNum = pNetMsg->sTopMMR.wGuNum;

					if ((*iter).wGuMarkVer != pNetMsg->sTopMMR.wGuMarkVer)
						(*iter).wGuMarkVer = pNetMsg->sTopMMR.wGuMarkVer;

					if (strcmp((*iter).szGuName, pNetMsg->sTopMMR.szGuName) != 0)
						StringCchCopy((*iter).szGuName, CHAR_SZNAME, pNetMsg->sTopMMR.szGuName);

					(*iter).dwMMR = pNetMsg->sTopMMR.dwMMR;

					break;
				}
			}

			if (!bFound)
			{
				STOP_RANK_MMR sTEMP;
				sTEMP.dwChaNum		= pNetMsg->sTopMMR.dwChaNum;
				StringCchCopy(sTEMP.szChaName, CHAR_SZNAME, pNetMsg->sTopMMR.szChaName);
				sTEMP.wChaLevel		= pNetMsg->sTopMMR.wChaLevel;
				sTEMP.nChaClass		= pNetMsg->sTopMMR.nChaClass;
				sTEMP.wChaSchool	= pNetMsg->sTopMMR.wChaSchool;
				sTEMP.wGuNum		= pNetMsg->sTopMMR.wGuNum;
				sTEMP.wGuMarkVer	= pNetMsg->sTopMMR.wGuMarkVer;
				StringCchCopy(sTEMP.szGuName, CHAR_SZNAME, pNetMsg->sTopMMR.szGuName);
				sTEMP.dwMMR	= pNetMsg->sTopMMR.dwMMR;

				m_vecTopMMR.push_back( sTEMP );
			}
		}
	}

	return TRUE;
}

BOOL GLAgentServer::MsgReqGlobalRankingKillUpdateBr(NET_MSG_GENERIC* nmg)
{
	GLMSG::SNETPC_REQ_GLOBAL_RANKING_BR_UPDATE* pNetMsg = (GLMSG::SNETPC_REQ_GLOBAL_RANKING_BR_UPDATE*)nmg;

	if (pNetMsg->bWIN)
	{
		// Top Kill
		{
			BOOL bFound					= FALSE;
			VEC_TOP_KILL_ITER_BR iter			= m_vecTopKillBr.begin();
			VEC_TOP_KILL_ITER_BR iter_end		= m_vecTopKillBr.end();

			for (; iter != iter_end; iter++)
			{
				if ((*iter).dwChaNum == pNetMsg->sTopKillBr.dwChaNum)
				{
					bFound = TRUE;

					if (strcmp((*iter).szChaName, pNetMsg->sTopKillBr.szChaName) != 0)
						StringCchCopy((*iter).szChaName, CHAR_SZNAME, pNetMsg->sTopKillBr.szChaName);

					if ((*iter).wChaLevel != pNetMsg->sTopKillBr.wChaLevel)
						(*iter).wChaLevel = pNetMsg->sTopKillBr.wChaLevel;

					if ((*iter).wChaSchool != pNetMsg->sTopKillBr.wChaSchool)
						(*iter).wChaSchool = pNetMsg->sTopKillBr.wChaSchool;

					if ((*iter).wGuNum != pNetMsg->sTopKillBr.wGuNum)
						(*iter).wGuNum = pNetMsg->sTopKillBr.wGuNum;

					if ((*iter).wGuMarkVer != pNetMsg->sTopKillBr.wGuMarkVer)
						(*iter).wGuMarkVer = pNetMsg->sTopKillBr.wGuMarkVer;

					if (strcmp((*iter).szGuName, pNetMsg->sTopKillBr.szGuName) != 0)
						StringCchCopy((*iter).szGuName, CHAR_SZNAME, pNetMsg->sTopKillBr.szGuName);

					(*iter).dwChaPKWin = pNetMsg->sTopKillBr.dwChaPKWin;

					break;
				}
			}

			if (!bFound)
			{
				STOP_RANK_KILL_BR sTEMP;
				sTEMP.dwChaNum		= pNetMsg->sTopKillBr.dwChaNum;
				StringCchCopy(sTEMP.szChaName, CHAR_SZNAME, pNetMsg->sTopKillBr.szChaName);
				sTEMP.wChaLevel		= pNetMsg->sTopKillBr.wChaLevel;
				sTEMP.nChaClass		= pNetMsg->sTopKillBr.nChaClass;
				sTEMP.wChaSchool	= pNetMsg->sTopKillBr.wChaSchool;
				sTEMP.wGuNum		= pNetMsg->sTopKillBr.wGuNum;
				sTEMP.wGuMarkVer	= pNetMsg->sTopKillBr.wGuMarkVer;
				StringCchCopy(sTEMP.szGuName, CHAR_SZNAME, pNetMsg->sTopKillBr.szGuName);
				sTEMP.dwChaPKWin	= pNetMsg->sTopKillBr.dwChaPKWin;
				sTEMP.dwChaPKLoss	= pNetMsg->sTopKillBr.dwChaPKLoss;

				m_vecTopKillBr.push_back( sTEMP );
			}
		}
	}
	else
	{
		// Top Kill
		{
			VEC_TOP_KILL_ITER_BR iter			= m_vecTopKillBr.begin();
			VEC_TOP_KILL_ITER_BR iter_end		= m_vecTopKillBr.end();

			for (; iter != iter_end; iter++)
			{
				if ((*iter).dwChaNum == pNetMsg->sTopKillBr.dwChaNum)
				{
					if (strcmp((*iter).szChaName, pNetMsg->sTopKillBr.szChaName) != 0)
						StringCchCopy((*iter).szChaName, CHAR_SZNAME, pNetMsg->sTopKillBr.szChaName);

					if ((*iter).wChaLevel != pNetMsg->sTopKillBr.wChaLevel)
						(*iter).wChaLevel = pNetMsg->sTopKillBr.wChaLevel;

					if ((*iter).wChaSchool != pNetMsg->sTopKillBr.wChaSchool)
						(*iter).wChaSchool = pNetMsg->sTopKillBr.wChaSchool;

					if ((*iter).wGuNum != pNetMsg->sTopKillBr.wGuNum)
						(*iter).wGuNum = pNetMsg->sTopKillBr.wGuNum;

					if ((*iter).wGuMarkVer != pNetMsg->sTopKillBr.wGuMarkVer)
						(*iter).wGuMarkVer = pNetMsg->sTopKillBr.wGuMarkVer;

					if (strcmp((*iter).szGuName, pNetMsg->sTopKillBr.szGuName) != 0)
						StringCchCopy((*iter).szGuName, CHAR_SZNAME, pNetMsg->sTopKillBr.szGuName);

					(*iter).dwChaPKLoss = pNetMsg->sTopKillBr.dwChaPKLoss;

					break;
				}
			}
		}
	}

	return TRUE;
}
BOOL GLAgentServer::MsgReqGlobalRankingKillUpdateSw(NET_MSG_GENERIC* nmg)
{
	GLMSG::SNETPC_REQ_GLOBAL_RANKING_SW_UPDATE* pNetMsg = (GLMSG::SNETPC_REQ_GLOBAL_RANKING_SW_UPDATE*)nmg;

	if (pNetMsg->bWIN)
	{
		// Top Kill
		{
			BOOL bFound					= FALSE;
			VEC_TOP_KILL_ITER_SW iter		= m_vecTopKillSw.begin();
			VEC_TOP_KILL_ITER_SW iter_end		= m_vecTopKillSw.end();

			for (; iter != iter_end; iter++)
			{
				if ((*iter).dwChaNum == pNetMsg->sTopKillSw.dwChaNum)
				{
					bFound = TRUE;

					if (strcmp((*iter).szChaName, pNetMsg->sTopKillSw.szChaName) != 0)
						StringCchCopy((*iter).szChaName, CHAR_SZNAME, pNetMsg->sTopKillSw.szChaName);

					if ((*iter).wChaLevel != pNetMsg->sTopKillSw.wChaLevel)
						(*iter).wChaLevel = pNetMsg->sTopKillSw.wChaLevel;

					if ((*iter).wChaSchool != pNetMsg->sTopKillSw.wChaSchool)
						(*iter).wChaSchool = pNetMsg->sTopKillSw.wChaSchool;

					if ((*iter).wGuNum != pNetMsg->sTopKillSw.wGuNum)
						(*iter).wGuNum = pNetMsg->sTopKillSw.wGuNum;

					if ((*iter).wGuMarkVer != pNetMsg->sTopKillSw.wGuMarkVer)
						(*iter).wGuMarkVer = pNetMsg->sTopKillSw.wGuMarkVer;

					if (strcmp((*iter).szGuName, pNetMsg->sTopKillSw.szGuName) != 0)
						StringCchCopy((*iter).szGuName, CHAR_SZNAME, pNetMsg->sTopKillSw.szGuName);

					(*iter).dwChaPKWin = pNetMsg->sTopKillSw.dwChaPKWin;

					break;
				}
			}

			if (!bFound)
			{
				STOP_RANK_KILL_SW sTEMP;
				sTEMP.dwChaNum		= pNetMsg->sTopKillSw.dwChaNum;
				StringCchCopy(sTEMP.szChaName, CHAR_SZNAME, pNetMsg->sTopKillSw.szChaName);
				sTEMP.wChaLevel		= pNetMsg->sTopKillSw.wChaLevel;
				sTEMP.nChaClass		= pNetMsg->sTopKillSw.nChaClass;
				sTEMP.wChaSchool	= pNetMsg->sTopKillSw.wChaSchool;
				sTEMP.wGuNum		= pNetMsg->sTopKillSw.wGuNum;
				sTEMP.wGuMarkVer	= pNetMsg->sTopKillSw.wGuMarkVer;
				StringCchCopy(sTEMP.szGuName, CHAR_SZNAME, pNetMsg->sTopKillSw.szGuName);
				sTEMP.dwChaPKWin	= pNetMsg->sTopKillSw.dwChaPKWin;
				sTEMP.dwChaPKLoss	= pNetMsg->sTopKillSw.dwChaPKLoss;

				m_vecTopKillSw.push_back( sTEMP );
			}
		}
	}
	else
	{
		// Top Kill
		{
			VEC_TOP_KILL_ITER_SW iter		= m_vecTopKillSw.begin();
			VEC_TOP_KILL_ITER_SW iter_end		= m_vecTopKillSw.end();

			for (; iter != iter_end; iter++)
			{
				if ((*iter).dwChaNum == pNetMsg->sTopKillSw.dwChaNum)
				{
					if (strcmp((*iter).szChaName, pNetMsg->sTopKillSw.szChaName) != 0)
						StringCchCopy((*iter).szChaName, CHAR_SZNAME, pNetMsg->sTopKillSw.szChaName);

					if ((*iter).wChaLevel != pNetMsg->sTopKillSw.wChaLevel)
						(*iter).wChaLevel = pNetMsg->sTopKillSw.wChaLevel;

					if ((*iter).wChaSchool != pNetMsg->sTopKillSw.wChaSchool)
						(*iter).wChaSchool = pNetMsg->sTopKillSw.wChaSchool;

					if ((*iter).wGuNum != pNetMsg->sTopKillSw.wGuNum)
						(*iter).wGuNum = pNetMsg->sTopKillSw.wGuNum;

					if ((*iter).wGuMarkVer != pNetMsg->sTopKillSw.wGuMarkVer)
						(*iter).wGuMarkVer = pNetMsg->sTopKillSw.wGuMarkVer;

					if (strcmp((*iter).szGuName, pNetMsg->sTopKillSw.szGuName) != 0)
						StringCchCopy((*iter).szGuName, CHAR_SZNAME, pNetMsg->sTopKillSw.szGuName);

					(*iter).dwChaPKLoss = pNetMsg->sTopKillSw.dwChaPKLoss;

					break;
				}
			}
		}
	}

	return TRUE;
}
BOOL GLAgentServer::MsgReqGlobalRankingKillUpdateAr(NET_MSG_GENERIC* nmg)
{
	GLMSG::SNETPC_REQ_GLOBAL_RANKING_AR_UPDATE* pNetMsg = (GLMSG::SNETPC_REQ_GLOBAL_RANKING_AR_UPDATE*)nmg;

	if (pNetMsg->bWIN)
	{
		// Top Kill
		{
			BOOL bFound					= FALSE;
			VEC_TOP_KILL_ITER_AR iter		= m_vecTopKillAr.begin();
			VEC_TOP_KILL_ITER_AR iter_end		= m_vecTopKillAr.end();

			for (; iter != iter_end; iter++)
			{
				if ((*iter).dwChaNum == pNetMsg->sTopKillAr.dwChaNum)
				{
					bFound = TRUE;

					if (strcmp((*iter).szChaName, pNetMsg->sTopKillAr.szChaName) != 0)
						StringCchCopy((*iter).szChaName, CHAR_SZNAME, pNetMsg->sTopKillAr.szChaName);

					if ((*iter).wChaLevel != pNetMsg->sTopKillAr.wChaLevel)
						(*iter).wChaLevel = pNetMsg->sTopKillAr.wChaLevel;

					if ((*iter).wChaSchool != pNetMsg->sTopKillAr.wChaSchool)
						(*iter).wChaSchool = pNetMsg->sTopKillAr.wChaSchool;

					if ((*iter).wGuNum != pNetMsg->sTopKillAr.wGuNum)
						(*iter).wGuNum = pNetMsg->sTopKillAr.wGuNum;

					if ((*iter).wGuMarkVer != pNetMsg->sTopKillAr.wGuMarkVer)
						(*iter).wGuMarkVer = pNetMsg->sTopKillAr.wGuMarkVer;

					if (strcmp((*iter).szGuName, pNetMsg->sTopKillAr.szGuName) != 0)
						StringCchCopy((*iter).szGuName, CHAR_SZNAME, pNetMsg->sTopKillAr.szGuName);

					(*iter).dwChaPKWin = pNetMsg->sTopKillAr.dwChaPKWin;

					break;
				}
			}

			if (!bFound)
			{
				STOP_RANK_KILL_AR sTEMP;
				sTEMP.dwChaNum		= pNetMsg->sTopKillAr.dwChaNum;
				StringCchCopy(sTEMP.szChaName, CHAR_SZNAME, pNetMsg->sTopKillAr.szChaName);
				sTEMP.wChaLevel		= pNetMsg->sTopKillAr.wChaLevel;
				sTEMP.nChaClass		= pNetMsg->sTopKillAr.nChaClass;
				sTEMP.wChaSchool	= pNetMsg->sTopKillAr.wChaSchool;
				sTEMP.wGuNum		= pNetMsg->sTopKillAr.wGuNum;
				sTEMP.wGuMarkVer	= pNetMsg->sTopKillAr.wGuMarkVer;
				StringCchCopy(sTEMP.szGuName, CHAR_SZNAME, pNetMsg->sTopKillAr.szGuName);
				sTEMP.dwChaPKWin	= pNetMsg->sTopKillAr.dwChaPKWin;
				sTEMP.dwChaPKLoss	= pNetMsg->sTopKillAr.dwChaPKLoss;

				m_vecTopKillAr.push_back( sTEMP );
			}
		}
	}
	else
	{
		// Top Kill
		{
			VEC_TOP_KILL_ITER_AR iter		= m_vecTopKillAr.begin();
			VEC_TOP_KILL_ITER_AR iter_end		= m_vecTopKillAr.end();

			for (; iter != iter_end; iter++)
			{
				if ((*iter).dwChaNum == pNetMsg->sTopKillAr.dwChaNum)
				{
					if (strcmp((*iter).szChaName, pNetMsg->sTopKillAr.szChaName) != 0)
						StringCchCopy((*iter).szChaName, CHAR_SZNAME, pNetMsg->sTopKillAr.szChaName);

					if ((*iter).wChaLevel != pNetMsg->sTopKillAr.wChaLevel)
						(*iter).wChaLevel = pNetMsg->sTopKillAr.wChaLevel;

					if ((*iter).wChaSchool != pNetMsg->sTopKillAr.wChaSchool)
						(*iter).wChaSchool = pNetMsg->sTopKillAr.wChaSchool;

					if ((*iter).wGuNum != pNetMsg->sTopKillAr.wGuNum)
						(*iter).wGuNum = pNetMsg->sTopKillAr.wGuNum;

					if ((*iter).wGuMarkVer != pNetMsg->sTopKillAr.wGuMarkVer)
						(*iter).wGuMarkVer = pNetMsg->sTopKillAr.wGuMarkVer;

					if (strcmp((*iter).szGuName, pNetMsg->sTopKillAr.szGuName) != 0)
						StringCchCopy((*iter).szGuName, CHAR_SZNAME, pNetMsg->sTopKillAr.szGuName);

					(*iter).dwChaPKLoss = pNetMsg->sTopKillAr.dwChaPKLoss;

					break;
				}
			}
		}
	}

	return TRUE;
}
BOOL GLAgentServer::MsgReqGlobalRankingKillUpdateSh(NET_MSG_GENERIC* nmg)
{
	GLMSG::SNETPC_REQ_GLOBAL_RANKING_SH_UPDATE* pNetMsg = (GLMSG::SNETPC_REQ_GLOBAL_RANKING_SH_UPDATE*)nmg;

	if (pNetMsg->bWIN)
	{
		// Top Kill
		{
			BOOL bFound					= FALSE;
			VEC_TOP_KILL_ITER_SH iter		= m_vecTopKillSh.begin();
			VEC_TOP_KILL_ITER_SH iter_end		= m_vecTopKillSh.end();

			for (; iter != iter_end; iter++)
			{
				if ((*iter).dwChaNum == pNetMsg->sTopKillSh.dwChaNum)
				{
					bFound = TRUE;

					if (strcmp((*iter).szChaName, pNetMsg->sTopKillSh.szChaName) != 0)
						StringCchCopy((*iter).szChaName, CHAR_SZNAME, pNetMsg->sTopKillSh.szChaName);

					if ((*iter).wChaLevel != pNetMsg->sTopKillSh.wChaLevel)
						(*iter).wChaLevel = pNetMsg->sTopKillSh.wChaLevel;

					if ((*iter).wChaSchool != pNetMsg->sTopKillSh.wChaSchool)
						(*iter).wChaSchool = pNetMsg->sTopKillSh.wChaSchool;

					if ((*iter).wGuNum != pNetMsg->sTopKillSh.wGuNum)
						(*iter).wGuNum = pNetMsg->sTopKillSh.wGuNum;

					if ((*iter).wGuMarkVer != pNetMsg->sTopKillSh.wGuMarkVer)
						(*iter).wGuMarkVer = pNetMsg->sTopKillSh.wGuMarkVer;

					if (strcmp((*iter).szGuName, pNetMsg->sTopKillSh.szGuName) != 0)
						StringCchCopy((*iter).szGuName, CHAR_SZNAME, pNetMsg->sTopKillSh.szGuName);

					(*iter).dwChaPKWin = pNetMsg->sTopKillSh.dwChaPKWin;

					break;
				}
			}

			if (!bFound)
			{
				STOP_RANK_KILL_SH sTEMP;
				sTEMP.dwChaNum		= pNetMsg->sTopKillSh.dwChaNum;
				StringCchCopy(sTEMP.szChaName, CHAR_SZNAME, pNetMsg->sTopKillSh.szChaName);
				sTEMP.wChaLevel		= pNetMsg->sTopKillSh.wChaLevel;
				sTEMP.nChaClass		= pNetMsg->sTopKillSh.nChaClass;
				sTEMP.wChaSchool	= pNetMsg->sTopKillSh.wChaSchool;
				sTEMP.wGuNum		= pNetMsg->sTopKillSh.wGuNum;
				sTEMP.wGuMarkVer	= pNetMsg->sTopKillSh.wGuMarkVer;
				StringCchCopy(sTEMP.szGuName, CHAR_SZNAME, pNetMsg->sTopKillSh.szGuName);
				sTEMP.dwChaPKWin	= pNetMsg->sTopKillSh.dwChaPKWin;
				sTEMP.dwChaPKLoss	= pNetMsg->sTopKillSh.dwChaPKLoss;

				m_vecTopKillSh.push_back( sTEMP );
			}
		}
	}
	else
	{
		// Top Kill
		{
			VEC_TOP_KILL_ITER_SH iter		= m_vecTopKillSh.begin();
			VEC_TOP_KILL_ITER_SH iter_end		= m_vecTopKillSh.end();

			for (; iter != iter_end; iter++)
			{
				if ((*iter).dwChaNum == pNetMsg->sTopKillSh.dwChaNum)
				{
					if (strcmp((*iter).szChaName, pNetMsg->sTopKillSh.szChaName) != 0)
						StringCchCopy((*iter).szChaName, CHAR_SZNAME, pNetMsg->sTopKillSh.szChaName);

					if ((*iter).wChaLevel != pNetMsg->sTopKillSh.wChaLevel)
						(*iter).wChaLevel = pNetMsg->sTopKillSh.wChaLevel;

					if ((*iter).wChaSchool != pNetMsg->sTopKillSh.wChaSchool)
						(*iter).wChaSchool = pNetMsg->sTopKillSh.wChaSchool;

					if ((*iter).wGuNum != pNetMsg->sTopKillSh.wGuNum)
						(*iter).wGuNum = pNetMsg->sTopKillSh.wGuNum;

					if ((*iter).wGuMarkVer != pNetMsg->sTopKillSh.wGuMarkVer)
						(*iter).wGuMarkVer = pNetMsg->sTopKillSh.wGuMarkVer;

					if (strcmp((*iter).szGuName, pNetMsg->sTopKillSh.szGuName) != 0)
						StringCchCopy((*iter).szGuName, CHAR_SZNAME, pNetMsg->sTopKillSh.szGuName);

					(*iter).dwChaPKLoss = pNetMsg->sTopKillSh.dwChaPKLoss;

					break;
				}
			}
		}
	}

	return TRUE;
}
BOOL GLAgentServer::MsgReqGlobalRankingKillUpdateEx(NET_MSG_GENERIC* nmg)
{
	GLMSG::SNETPC_REQ_GLOBAL_RANKING_EX_UPDATE* pNetMsg = (GLMSG::SNETPC_REQ_GLOBAL_RANKING_EX_UPDATE*)nmg;

	if (pNetMsg->bWIN)
	{
		// Top Kill
		{
			BOOL bFound					= FALSE;
			VEC_TOP_KILL_ITER_EX iter		= m_vecTopKillEx.begin();
			VEC_TOP_KILL_ITER_EX iter_end		= m_vecTopKillEx.end();

			for (; iter != iter_end; iter++)
			{
				if ((*iter).dwChaNum == pNetMsg->sTopKillEx.dwChaNum)
				{
					bFound = TRUE;

					if (strcmp((*iter).szChaName, pNetMsg->sTopKillEx.szChaName) != 0)
						StringCchCopy((*iter).szChaName, CHAR_SZNAME, pNetMsg->sTopKillEx.szChaName);

					if ((*iter).wChaLevel != pNetMsg->sTopKillEx.wChaLevel)
						(*iter).wChaLevel = pNetMsg->sTopKillEx.wChaLevel;

					if ((*iter).wChaSchool != pNetMsg->sTopKillEx.wChaSchool)
						(*iter).wChaSchool = pNetMsg->sTopKillEx.wChaSchool;

					if ((*iter).wGuNum != pNetMsg->sTopKillEx.wGuNum)
						(*iter).wGuNum = pNetMsg->sTopKillEx.wGuNum;

					if ((*iter).wGuMarkVer != pNetMsg->sTopKillEx.wGuMarkVer)
						(*iter).wGuMarkVer = pNetMsg->sTopKillEx.wGuMarkVer;

					if (strcmp((*iter).szGuName, pNetMsg->sTopKillEx.szGuName) != 0)
						StringCchCopy((*iter).szGuName, CHAR_SZNAME, pNetMsg->sTopKillEx.szGuName);

					(*iter).dwChaPKWin = pNetMsg->sTopKillEx.dwChaPKWin;

					break;
				}
			}

			if (!bFound)
			{
				STOP_RANK_KILL_EX sTEMP;
				sTEMP.dwChaNum		= pNetMsg->sTopKillEx.dwChaNum;
				StringCchCopy(sTEMP.szChaName, CHAR_SZNAME, pNetMsg->sTopKillEx.szChaName);
				sTEMP.wChaLevel		= pNetMsg->sTopKillEx.wChaLevel;
				sTEMP.nChaClass		= pNetMsg->sTopKillEx.nChaClass;
				sTEMP.wChaSchool	= pNetMsg->sTopKillEx.wChaSchool;
				sTEMP.wGuNum		= pNetMsg->sTopKillEx.wGuNum;
				sTEMP.wGuMarkVer	= pNetMsg->sTopKillEx.wGuMarkVer;
				StringCchCopy(sTEMP.szGuName, CHAR_SZNAME, pNetMsg->sTopKillEx.szGuName);
				sTEMP.dwChaPKWin	= pNetMsg->sTopKillEx.dwChaPKWin;
				sTEMP.dwChaPKLoss	= pNetMsg->sTopKillEx.dwChaPKLoss;

				m_vecTopKillEx.push_back( sTEMP );
			}
		}
	}
	else
	{
		// Top Kill
		{
			VEC_TOP_KILL_ITER_EX iter		= m_vecTopKillEx.begin();
			VEC_TOP_KILL_ITER_EX iter_end		= m_vecTopKillEx.end();

			for (; iter != iter_end; iter++)
			{
				if ((*iter).dwChaNum == pNetMsg->sTopKillEx.dwChaNum)
				{
					if (strcmp((*iter).szChaName, pNetMsg->sTopKillEx.szChaName) != 0)
						StringCchCopy((*iter).szChaName, CHAR_SZNAME, pNetMsg->sTopKillEx.szChaName);

					if ((*iter).wChaLevel != pNetMsg->sTopKillEx.wChaLevel)
						(*iter).wChaLevel = pNetMsg->sTopKillEx.wChaLevel;

					if ((*iter).wChaSchool != pNetMsg->sTopKillEx.wChaSchool)
						(*iter).wChaSchool = pNetMsg->sTopKillEx.wChaSchool;

					if ((*iter).wGuNum != pNetMsg->sTopKillEx.wGuNum)
						(*iter).wGuNum = pNetMsg->sTopKillEx.wGuNum;

					if ((*iter).wGuMarkVer != pNetMsg->sTopKillEx.wGuMarkVer)
						(*iter).wGuMarkVer = pNetMsg->sTopKillEx.wGuMarkVer;

					if (strcmp((*iter).szGuName, pNetMsg->sTopKillEx.szGuName) != 0)
						StringCchCopy((*iter).szGuName, CHAR_SZNAME, pNetMsg->sTopKillEx.szGuName);

					(*iter).dwChaPKLoss = pNetMsg->sTopKillEx.dwChaPKLoss;

					break;
				}
			}
		}
	}

	return TRUE;
}
BOOL GLAgentServer::MsgReqGlobalRankingKillUpdateSc(NET_MSG_GENERIC* nmg)
{
	GLMSG::SNETPC_REQ_GLOBAL_RANKING_SC_UPDATE* pNetMsg = (GLMSG::SNETPC_REQ_GLOBAL_RANKING_SC_UPDATE*)nmg;

	if (pNetMsg->bWIN)
	{
		// Top Kill
		{
			BOOL bFound					= FALSE;
			VEC_TOP_KILL_ITER_SC iter		= m_vecTopKillSc.begin();
			VEC_TOP_KILL_ITER_SC iter_end		= m_vecTopKillSc.end();

			for (; iter != iter_end; iter++)
			{
				if ((*iter).dwChaNum == pNetMsg->sTopKillSc.dwChaNum)
				{
					bFound = TRUE;

					if (strcmp((*iter).szChaName, pNetMsg->sTopKillSc.szChaName) != 0)
						StringCchCopy((*iter).szChaName, CHAR_SZNAME, pNetMsg->sTopKillSc.szChaName);

					if ((*iter).wChaLevel != pNetMsg->sTopKillSc.wChaLevel)
						(*iter).wChaLevel = pNetMsg->sTopKillSc.wChaLevel;

					if ((*iter).wChaSchool != pNetMsg->sTopKillSc.wChaSchool)
						(*iter).wChaSchool = pNetMsg->sTopKillSc.wChaSchool;

					if ((*iter).wGuNum != pNetMsg->sTopKillSc.wGuNum)
						(*iter).wGuNum = pNetMsg->sTopKillSc.wGuNum;

					if ((*iter).wGuMarkVer != pNetMsg->sTopKillSc.wGuMarkVer)
						(*iter).wGuMarkVer = pNetMsg->sTopKillSc.wGuMarkVer;

					if (strcmp((*iter).szGuName, pNetMsg->sTopKillSc.szGuName) != 0)
						StringCchCopy((*iter).szGuName, CHAR_SZNAME, pNetMsg->sTopKillSc.szGuName);

					(*iter).dwChaPKWin = pNetMsg->sTopKillSc.dwChaPKWin;

					break;
				}
			}

			if (!bFound)
			{
				STOP_RANK_KILL_SC sTEMP;
				sTEMP.dwChaNum		= pNetMsg->sTopKillSc.dwChaNum;
				StringCchCopy(sTEMP.szChaName, CHAR_SZNAME, pNetMsg->sTopKillSc.szChaName);
				sTEMP.wChaLevel		= pNetMsg->sTopKillSc.wChaLevel;
				sTEMP.nChaClass		= pNetMsg->sTopKillSc.nChaClass;
				sTEMP.wChaSchool	= pNetMsg->sTopKillSc.wChaSchool;
				sTEMP.wGuNum		= pNetMsg->sTopKillSc.wGuNum;
				sTEMP.wGuMarkVer	= pNetMsg->sTopKillSc.wGuMarkVer;
				StringCchCopy(sTEMP.szGuName, CHAR_SZNAME, pNetMsg->sTopKillSc.szGuName);
				sTEMP.dwChaPKWin	= pNetMsg->sTopKillSc.dwChaPKWin;
				sTEMP.dwChaPKLoss	= pNetMsg->sTopKillSc.dwChaPKLoss;

				m_vecTopKillSc.push_back( sTEMP );
			}
		}
	}
	else
	{
		// Top Kill
		{
			VEC_TOP_KILL_ITER_SC iter		= m_vecTopKillSc.begin();
			VEC_TOP_KILL_ITER_SC iter_end		= m_vecTopKillSc.end();

			for (; iter != iter_end; iter++)
			{
				if ((*iter).dwChaNum == pNetMsg->sTopKillSc.dwChaNum)
				{
					if (strcmp((*iter).szChaName, pNetMsg->sTopKillSc.szChaName) != 0)
						StringCchCopy((*iter).szChaName, CHAR_SZNAME, pNetMsg->sTopKillSc.szChaName);

					if ((*iter).wChaLevel != pNetMsg->sTopKillSc.wChaLevel)
						(*iter).wChaLevel = pNetMsg->sTopKillSc.wChaLevel;

					if ((*iter).wChaSchool != pNetMsg->sTopKillSc.wChaSchool)
						(*iter).wChaSchool = pNetMsg->sTopKillSc.wChaSchool;

					if ((*iter).wGuNum != pNetMsg->sTopKillSc.wGuNum)
						(*iter).wGuNum = pNetMsg->sTopKillSc.wGuNum;

					if ((*iter).wGuMarkVer != pNetMsg->sTopKillSc.wGuMarkVer)
						(*iter).wGuMarkVer = pNetMsg->sTopKillSc.wGuMarkVer;

					if (strcmp((*iter).szGuName, pNetMsg->sTopKillSc.szGuName) != 0)
						StringCchCopy((*iter).szGuName, CHAR_SZNAME, pNetMsg->sTopKillSc.szGuName);

					(*iter).dwChaPKLoss = pNetMsg->sTopKillSc.dwChaPKLoss;

					break;
				}
			}
		}
	}

	return TRUE;
}
BOOL GLAgentServer::MsgReqGlobalRankingKillUpdateAs(NET_MSG_GENERIC* nmg)
{
	GLMSG::SNETPC_REQ_GLOBAL_RANKING_AS_UPDATE* pNetMsg = (GLMSG::SNETPC_REQ_GLOBAL_RANKING_AS_UPDATE*)nmg;

	if (pNetMsg->bWIN)
	{
		// Top Kill
		{
			BOOL bFound					= FALSE;
			VEC_TOP_KILL_ITER_AS iter		= m_vecTopKillAs.begin();
			VEC_TOP_KILL_ITER_AS iter_end		= m_vecTopKillAs.end();

			for (; iter != iter_end; iter++)
			{
				if ((*iter).dwChaNum == pNetMsg->sTopKillAs.dwChaNum)
				{
					bFound = TRUE;

					if (strcmp((*iter).szChaName, pNetMsg->sTopKillAs.szChaName) != 0)
						StringCchCopy((*iter).szChaName, CHAR_SZNAME, pNetMsg->sTopKillAs.szChaName);

					if ((*iter).wChaLevel != pNetMsg->sTopKillAs.wChaLevel)
						(*iter).wChaLevel = pNetMsg->sTopKillAs.wChaLevel;

					if ((*iter).wChaSchool != pNetMsg->sTopKillAs.wChaSchool)
						(*iter).wChaSchool = pNetMsg->sTopKillAs.wChaSchool;

					if ((*iter).wGuNum != pNetMsg->sTopKillAs.wGuNum)
						(*iter).wGuNum = pNetMsg->sTopKillAs.wGuNum;

					if ((*iter).wGuMarkVer != pNetMsg->sTopKillAs.wGuMarkVer)
						(*iter).wGuMarkVer = pNetMsg->sTopKillAs.wGuMarkVer;

					if (strcmp((*iter).szGuName, pNetMsg->sTopKillAs.szGuName) != 0)
						StringCchCopy((*iter).szGuName, CHAR_SZNAME, pNetMsg->sTopKillAs.szGuName);

					(*iter).dwChaPKWin = pNetMsg->sTopKillAs.dwChaPKWin;

					break;
				}
			}

			if (!bFound)
			{
				STOP_RANK_KILL_AS sTEMP;
				sTEMP.dwChaNum		= pNetMsg->sTopKillAs.dwChaNum;
				StringCchCopy(sTEMP.szChaName, CHAR_SZNAME, pNetMsg->sTopKillAs.szChaName);
				sTEMP.wChaLevel		= pNetMsg->sTopKillAs.wChaLevel;
				sTEMP.nChaClass		= pNetMsg->sTopKillAs.nChaClass;
				sTEMP.wChaSchool	= pNetMsg->sTopKillAs.wChaSchool;
				sTEMP.wGuNum		= pNetMsg->sTopKillAs.wGuNum;
				sTEMP.wGuMarkVer	= pNetMsg->sTopKillAs.wGuMarkVer;
				StringCchCopy(sTEMP.szGuName, CHAR_SZNAME, pNetMsg->sTopKillAs.szGuName);
				sTEMP.dwChaPKWin	= pNetMsg->sTopKillAs.dwChaPKWin;
				sTEMP.dwChaPKLoss	= pNetMsg->sTopKillAs.dwChaPKLoss;

				m_vecTopKillAs.push_back( sTEMP );
			}
		}
	}
	else
	{
		// Top Kill
		{
			VEC_TOP_KILL_ITER_AS iter		= m_vecTopKillAs.begin();
			VEC_TOP_KILL_ITER_AS iter_end		= m_vecTopKillAs.end();

			for (; iter != iter_end; iter++)
			{
				if ((*iter).dwChaNum == pNetMsg->sTopKillAs.dwChaNum)
				{
					if (strcmp((*iter).szChaName, pNetMsg->sTopKillAs.szChaName) != 0)
						StringCchCopy((*iter).szChaName, CHAR_SZNAME, pNetMsg->sTopKillAs.szChaName);

					if ((*iter).wChaLevel != pNetMsg->sTopKillAs.wChaLevel)
						(*iter).wChaLevel = pNetMsg->sTopKillAs.wChaLevel;

					if ((*iter).wChaSchool != pNetMsg->sTopKillAs.wChaSchool)
						(*iter).wChaSchool = pNetMsg->sTopKillAs.wChaSchool;

					if ((*iter).wGuNum != pNetMsg->sTopKillAs.wGuNum)
						(*iter).wGuNum = pNetMsg->sTopKillAs.wGuNum;

					if ((*iter).wGuMarkVer != pNetMsg->sTopKillAs.wGuMarkVer)
						(*iter).wGuMarkVer = pNetMsg->sTopKillAs.wGuMarkVer;

					if (strcmp((*iter).szGuName, pNetMsg->sTopKillAs.szGuName) != 0)
						StringCchCopy((*iter).szGuName, CHAR_SZNAME, pNetMsg->sTopKillAs.szGuName);

					(*iter).dwChaPKLoss = pNetMsg->sTopKillAs.dwChaPKLoss;

					break;
				}
			}
		}
	}

	return TRUE;
}

BOOL GLAgentServer::MsgReqGlobalRankingRichUpdate(NET_MSG_GENERIC* nmg)
{
	GLMSG::SNETPC_REQ_GLOBAL_RANKING_RICH_UPDATE* pNetMsg = (GLMSG::SNETPC_REQ_GLOBAL_RANKING_RICH_UPDATE*)nmg;

	BOOL bFound					= FALSE;
	VEC_TOP_RICH_ITER iter		= m_vecTopRich.begin();
	VEC_TOP_RICH_ITER iter_end	= m_vecTopRich.end();

	for (; iter != iter_end; iter++)
	{
		if ((*iter).dwChaNum == pNetMsg->sTopRich.dwChaNum)
		{
			bFound = TRUE;

			if (strcmp((*iter).szChaName, pNetMsg->sTopRich.szChaName) != 0)
				StringCchCopy((*iter).szChaName, CHAR_SZNAME, pNetMsg->sTopRich.szChaName);

			if ((*iter).wChaLevel != pNetMsg->sTopRich.wChaLevel)
				(*iter).wChaLevel = pNetMsg->sTopRich.wChaLevel;

			if ((*iter).wChaSchool != pNetMsg->sTopRich.wChaSchool)
				(*iter).wChaSchool = pNetMsg->sTopRich.wChaSchool;

			if ((*iter).wGuNum != pNetMsg->sTopRich.wGuNum)
				(*iter).wGuNum = pNetMsg->sTopRich.wGuNum;

			if ((*iter).wGuMarkVer != pNetMsg->sTopRich.wGuMarkVer)
				(*iter).wGuMarkVer = pNetMsg->sTopRich.wGuMarkVer;

			if (strcmp((*iter).szGuName, pNetMsg->sTopRich.szGuName) != 0)
				StringCchCopy((*iter).szGuName, CHAR_SZNAME, pNetMsg->sTopRich.szGuName);

			(*iter).llnMoney = pNetMsg->sTopRich.llnMoney;

			break;
		}
	}

	if (!bFound)
	{
		STOP_RANK_RICH sTEMP;
		sTEMP.dwChaNum		= pNetMsg->sTopRich.dwChaNum;
		StringCchCopy(sTEMP.szChaName, CHAR_SZNAME, pNetMsg->sTopRich.szChaName);
		sTEMP.wChaLevel		= pNetMsg->sTopRich.wChaLevel;
		sTEMP.nChaClass		= pNetMsg->sTopRich.nChaClass;
		sTEMP.wChaSchool	= pNetMsg->sTopRich.wChaSchool;
		sTEMP.wGuNum		= pNetMsg->sTopRich.wGuNum;
		sTEMP.wGuMarkVer	= pNetMsg->sTopRich.wGuMarkVer;
		StringCchCopy(sTEMP.szGuName, CHAR_SZNAME, pNetMsg->sTopRich.szGuName);
		sTEMP.llnMoney		= pNetMsg->sTopRich.llnMoney;
		m_vecTopRich.push_back(sTEMP);
	}

	return TRUE;
}
/////////////////////////////////////////////////////////////////////////////

/////////////////////////////////////////////////////////////////////////////
// LG-7 CharView
BOOL GLAgentServer::MsgReqCharView(NET_MSG_GENERIC* nmg, DWORD dwClientID, DWORD dwGaeaID)
{
	GLMSG::SNETPC_REQ_CHAR_VIEW* pNetMsg = (GLMSG::SNETPC_REQ_CHAR_VIEW*)nmg;

	PGLCHARAG pCharAG = GetChar(dwGaeaID);
	if (!pCharAG) return FALSE;

	GLMSG::SNETPC_REQ_CHAR_VIEW_FB NetMsgFB;

	if (!pCharAG->m_bCharView)
	{
		NetMsgFB.emFB	= EM_CHAR_VIEW_FB_DELAY;
		NetMsgFB.fDelay	= pCharAG->m_fCharView;
		SENDTOCLIENT(pCharAG->m_dwClientID, &NetMsgFB);

		return FALSE;
	}

	pCharAG->m_bCharView = FALSE;

	PGLCHARAG pCharTar = NULL;
	
	pCharTar = GetCharID(pNetMsg->dwCharID);

	if (!pCharTar)
	{
		NetMsgFB.emFB		= EM_CHAR_VIEW_FB_OFFLINE;
		SENDTOCLIENT(pCharAG->m_dwClientID, &NetMsgFB);

		return FALSE;
	}

	GLMSG::SNETPC_REQ_CHAR_VIEW_AGT NetMsg;
	NetMsg.dwGaeaID	= pCharAG->m_dwGaeaID;
	SENDTOFIELD(pCharTar->m_dwClientID, &NetMsg);

	return TRUE;
}

BOOL GLAgentServer::MsgReqCharViewFLD(NET_MSG_GENERIC* nmg)
{
	GLMSG::SNETPC_REQ_CHAR_VIEW_FLD* pNetMsg = (GLMSG::SNETPC_REQ_CHAR_VIEW_FLD*)nmg;

	PGLCHARAG pCharAG = GetChar(pNetMsg->dwGaeaID);
	if (!pCharAG) return FALSE;

	GLMSG::SNETPC_REQ_CHAR_VIEW_FB NetMsgFB;

	switch (pNetMsg->emFB)
	{
	case EM_CHAR_VIEW_FB_OFFLINE:
	{
		NetMsgFB.emFB = EM_CHAR_VIEW_FB_OFFLINE;
		SENDTOCLIENT(pCharAG->m_dwClientID, &NetMsgFB);

		return TRUE;
	}
	break;

	case EM_CHAR_VIEW_FB_OK:
	{
		NetMsgFB.emFB		= EM_CHAR_VIEW_FB_OK;
		NetMsgFB.sCharView	= pNetMsg->sCharView;
		SENDTOCLIENT(pCharAG->m_dwClientID, &NetMsgFB);

		return TRUE;
	}
	break;
	}

	return TRUE;
}

//baron
BOOL GLAgentServer::MsgRandomBoxOpenAnnouncement ( NET_MSG_GENERIC* nmg )
{
	SENDTOALLCLIENT ( nmg );

	return TRUE;
}


/////////////////////////////////////////////////////////////////////////////
