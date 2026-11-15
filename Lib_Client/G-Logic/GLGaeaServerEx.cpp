#include "stdafx.h"

#include "./GLGaeaServer.h"
#include "RanLife/RanLifeGMEvent.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

/*event map move, Juver, 2017/08/25 */
BOOL GLGaeaServer::EventMoveMap ( DWORD dwCharID, SNATIVEID sMapID, WORD wPosX, WORD wPosY, BOOL bCheckCurMap /*= TRUE*/, BOOL bCalculatePos /*= TRUE*/ )
{
	GLChar* pchar = GetCharID(dwCharID);
	if ( !pchar )	return FALSE;

	//player already inside the target map
	if ( bCheckCurMap && pchar->m_sMapID == sMapID )	return S_OK;

	GLMSG::SNETPC_REQ_EVENT_MOVEMAP_FB	netmsgfb;

	if ( !pchar->IsValidBody() )
	{
		netmsgfb.emFB = EMEVENT_MOVEMAP_FB_CONDITION;
		SENDTOCLIENT ( pchar->m_dwClientID, &netmsgfb );
		return FALSE;
	}

	if ( pchar->m_sCONFTING.IsCONFRONTING() )
	{
		netmsgfb.emFB = EMEVENT_MOVEMAP_FB_CONDITION;
		SENDTOCLIENT ( pchar->m_dwClientID, &netmsgfb );
		return FALSE;
	}

	if ( pchar->m_sTrade.Valid() )
	{
		netmsgfb.emFB = EMEVENT_MOVEMAP_FB_CONDITION;
		SENDTOCLIENT ( pchar->m_dwClientID, &netmsgfb );
		return FALSE;
	}

	if ( sMapID==NATIVEID_NULL() )
	{
		netmsgfb.emFB = EMEVENT_MOVEMAP_FB_FAIL;
		SENDTOCLIENT ( pchar->m_dwClientID, &netmsgfb );
		return FALSE;
	}

	GLMapList::FIELDMAP_ITER iter = m_MapList.find ( sMapID.dwID );
	if ( iter==m_MapList.end() )
	{
		netmsgfb.emFB = EMEVENT_MOVEMAP_FB_FAIL;
		SENDTOCLIENT ( pchar->m_dwClientID, &netmsgfb );
		return FALSE;
	}

	const SMAPNODE *pMapNode = &(*iter).second;

	if ( UserPrivilegeRank(pchar->m_dwUserLvl) < USER_GM3 )
	{
		EMREQFAIL emReqFail(EMREQUIRE_COMPLETE);
		const SLEVEL_REQUIRE &sRequire = pMapNode->sLEVEL_REQUIRE;
		emReqFail = sRequire.ISCOMPLETE ( pchar ); 
		if ( emReqFail != EMREQUIRE_COMPLETE )
		{
			netmsgfb.emFB = EMEVENT_MOVEMAP_FB_CONDITION;
			SENDTOCLIENT ( pchar->m_dwClientID, &netmsgfb );
			return FALSE;
		}
	}

	GLMapAxisInfo sMapAxisInfo;
	D3DXVECTOR3 vPOS(wPosX,0,wPosY); 

	if ( bCalculatePos )
	{
		sMapAxisInfo.LoadFile ( pMapNode->strFile.c_str() );
		sMapAxisInfo.MapPos2MiniPos ( wPosX, wPosY, vPOS.x, vPOS.z );
	}
	
	netmsgfb.emFB = EMEVENT_MOVEMAP_FB_OK;
	SENDTOCLIENT ( pchar->m_dwClientID, &netmsgfb );

	DropOutPET ( pchar->m_dwPetGUID,false,true );
	//DropOutSummon ( pchar->m_dwSummonGUID, false );
	SetActiveVehicle( pchar->m_dwClientID, pchar->m_dwGaeaID, false );

	/*skill summon, Juver, 2017/10/09 */
	for ( int i=0; i<SKILL_SUMMON_MAX_CLIENT_NUM; ++i )
		DropOutSummon ( pchar->m_dwSummonGUID_FLD[i] );

	if ( pMapNode->dwFieldSID!=m_dwFieldSvrID )
	{
		GLMSG::SNETPC_REQ_RECALL_AG netmsgag;
		netmsgag.sMAPID = sMapID;
		netmsgag.dwGATEID = UINT_MAX;
		netmsgag.vPOS = vPOS;
		GLGaeaServer::GetInstance().SENDTOAGENT ( pchar->m_dwClientID, &netmsgag );
	}
	else
	{
		GLMSG::SNETPC_REQ_RECALL_FB	netmsgfb2;
		SNATIVEID sCurMapID = pchar->m_sMapID;

		BOOL bOK = RequestInvenRecallThisSvr ( pchar, sMapID, UINT_MAX, vPOS );
		if ( !bOK )
		{
			netmsgfb2.emFB = EMREQ_RECALL_FB_FAIL;
			GLGaeaServer::GetInstance().SENDTOCLIENT ( pchar->m_dwClientID, &netmsgfb2 );
			return FALSE;
		}

		if ( sCurMapID != pchar->m_sMapID )
		{
			for ( int i=0; i<EMBLOW_MULTI; ++i )		pchar->DISABLEBLOW ( i );
			for ( int i=0; i<SKILLFACT_SIZE; ++i )		pchar->DISABLESKEFF ( i );
			pchar->DISABLEALLLANDEFF();
		}

		pchar->ResetAction();

		netmsgfb2.emFB = EMREQ_RECALL_FB_OK;
		netmsgfb2.sMAPID = sMapID;
		netmsgfb2.vPOS = pchar->m_vPos;
		GLGaeaServer::GetInstance().SENDTOAGENT ( pchar->m_dwClientID, &netmsgfb2 );
	}

	return TRUE;
}

/*pvp tyranny, Juver, 2017/08/25 */
BOOL GLGaeaServer::TyrannyMoveMap ( DWORD dwCharID, SNATIVEID sMapID, D3DXVECTOR3 vPos, BOOL bCheckCurMap /*= TRUE*/, BOOL bSkipMapRequire /*= FALSE*/, BOOL bSuppressRecallFB /*= FALSE*/ )
{
	GLChar* pchar = GetCharID(dwCharID);
	if ( !pchar )	return FALSE;

	//player already inside the target map
	if ( bCheckCurMap && pchar->m_sMapID == sMapID )	return TRUE;

	GLMSG::SNETPC_REQ_EVENT_MOVEMAP_FB	netmsgfb;

	if ( !pchar->IsValidBody() )
	{
		netmsgfb.emFB = EMEVENT_MOVEMAP_FB_CONDITION;
		SENDTOCLIENT ( pchar->m_dwClientID, &netmsgfb );
		return FALSE;
	}

	if ( pchar->m_sCONFTING.IsCONFRONTING() )
	{
		netmsgfb.emFB = EMEVENT_MOVEMAP_FB_CONDITION;
		SENDTOCLIENT ( pchar->m_dwClientID, &netmsgfb );
		return FALSE;
	}

	if ( pchar->m_sTrade.Valid() )
	{
		netmsgfb.emFB = EMEVENT_MOVEMAP_FB_CONDITION;
		SENDTOCLIENT ( pchar->m_dwClientID, &netmsgfb );
		return FALSE;
	}

	if ( sMapID==NATIVEID_NULL() )
	{
		netmsgfb.emFB = EMEVENT_MOVEMAP_FB_FAIL;
		SENDTOCLIENT ( pchar->m_dwClientID, &netmsgfb );
		return FALSE;
	}

	GLMapList::FIELDMAP_ITER iter = m_MapList.find ( sMapID.dwID );
	// Dungeon transfers load the runtime SID using the verified base map.
	if ((bSkipMapRequire || bSuppressRecallFB) && iter==m_MapList.end() && sMapID.wSubID!=0)
	{
		GLLandMan* room=GetByMapID(sMapID);
		if (!room || !room->IsInstantMap() || (!room->m_bMonsterHuntMap && !room->m_bAbyssInvasionMap)) return FALSE;
		SNATIVEID base=sMapID; base.wSubID=0;
		iter=m_MapList.find(base.dwID);
	}

	if ( iter==m_MapList.end() )
	{
		netmsgfb.emFB = EMEVENT_MOVEMAP_FB_FAIL;
		SENDTOCLIENT ( pchar->m_dwClientID, &netmsgfb );
		return FALSE;
	}

	const SMAPNODE *pMapNode = &(*iter).second;

	if ( !bSkipMapRequire && UserPrivilegeRank(pchar->m_dwUserLvl) < USER_GM3 )
	{
		EMREQFAIL emReqFail(EMREQUIRE_COMPLETE);
		const SLEVEL_REQUIRE &sRequire = pMapNode->sLEVEL_REQUIRE;
		emReqFail = sRequire.ISCOMPLETE ( pchar );
		if ( emReqFail != EMREQUIRE_COMPLETE &&
             (emReqFail != EMREQUIRE_LEVEL || pMapNode->dwFieldSID != m_dwFieldSvrID ||
              !RanLife::GMEventGuildMeetsMapRequirement(*this,*pchar,sMapID.dwID,sRequire)) )
		{
			netmsgfb.emFB = EMEVENT_MOVEMAP_FB_CONDITION;
			SENDTOCLIENT ( pchar->m_dwClientID, &netmsgfb );
			return FALSE;
		}
	}

	netmsgfb.emFB = EMEVENT_MOVEMAP_FB_OK;
	SENDTOCLIENT ( pchar->m_dwClientID, &netmsgfb );

	DropOutPET ( pchar->m_dwPetGUID,false,true );
	//DropOutSummon ( pchar->m_dwSummonGUID, false );
	SetActiveVehicle( pchar->m_dwClientID, pchar->m_dwGaeaID, false );

	/*skill summon, Juver, 2017/10/09 */
	for ( int i=0; i<SKILL_SUMMON_MAX_CLIENT_NUM; ++i )
		DropOutSummon ( pchar->m_dwSummonGUID_FLD[i] );

	if ( pMapNode->dwFieldSID!=m_dwFieldSvrID )
	{
		GLMSG::SNETPC_REQ_RECALL_AG netmsgag;
		netmsgag.sMAPID = sMapID;
		netmsgag.dwGATEID = UINT_MAX;
		netmsgag.vPOS = vPos;
		GLGaeaServer::GetInstance().SENDTOAGENT ( pchar->m_dwClientID, &netmsgag );
	}
	else
	{
		GLMSG::SNETPC_REQ_RECALL_FB	netmsgfb2;
		SNATIVEID sCurMapID = pchar->m_sMapID;

		BOOL bOK = RequestInvenRecallThisSvr ( pchar, sMapID, UINT_MAX, vPos );
		if ( !bOK )
		{
			netmsgfb2.emFB = EMREQ_RECALL_FB_FAIL;
			GLGaeaServer::GetInstance().SENDTOCLIENT ( pchar->m_dwClientID, &netmsgfb2 );
			return FALSE;
		}

		if ( sCurMapID != pchar->m_sMapID )
		{
			for ( int i=0; i<EMBLOW_MULTI; ++i )		pchar->DISABLEBLOW ( i );
			for ( int i=0; i<SKILLFACT_SIZE; ++i )		pchar->DISABLESKEFF ( i );
			pchar->DISABLEALLLANDEFF();
		}

		pchar->ResetAction();

		netmsgfb2.emFB = EMREQ_RECALL_FB_OK;
		netmsgfb2.sMAPID = sMapID;
		netmsgfb2.vPOS = pchar->m_vPos;
		if (!bSuppressRecallFB)
			GLGaeaServer::GetInstance().SENDTOAGENT ( pchar->m_dwClientID, &netmsgfb2 );
	}

	return TRUE;
}

/*pvp tyranny, Juver, 2017/08/25 */
void GLGaeaServer::TyrannyResetBuff( GLMSG::SNETPC_TYRANNY_A2F_BUFF_RESET *pNetMsg )
{
	PGLCHAR pchar  = GetCharID( pNetMsg->dwCharID );
	if ( !pchar )	return;

	pchar->SystemBuffReset( SYSTEM_BUFF_SIZE );

	GLMSG::SNETPC_SYSTEMBUFF_BRD netmsg_systembuff_brd;
	netmsg_systembuff_brd.dwGaeaID = pchar->m_dwGaeaID;

	for( int i=0; i<SYSTEM_BUFF_SIZE; ++i )
		netmsg_systembuff_brd.sSYSTEM_BUFF[i].Assign( pchar->m_sSYSTEM_BUFF[i], i );

	GLGaeaServer::GetInstance().SENDTOCLIENT( pchar->m_dwClientID, &netmsg_systembuff_brd);
	pchar->SendMsgViewAround ( (NET_MSG_GENERIC*) &netmsg_systembuff_brd );
}

/*pvp tyranny, Juver, 2017/08/25 */
void GLGaeaServer::TyrannyRewardBuff( GLMSG::SNETPC_TYRANNY_A2F_BUFF_REWARD *pNetMsg )
{
	PGLCHAR pchar  = GetCharID( pNetMsg->dwCharID );
	if ( !pchar )	return;

	pchar->SystemBuffReset( SYSTEM_BUFF_SIZE );

	//main reward buff
	pchar->SystemBuffAdd( pNetMsg->sRewardBuffMain.sidSkill, pNetMsg->sRewardBuffMain.wLevel, 0 );

	//reward buff
	for( int i=0; i<TYRANNY_REWARD_BUFF_NUM; ++i )
	{
		WORD _wslot = pchar->SystemBuffFindSlot( pNetMsg->sRewardBuff[i].sidSkill );
		pchar->SystemBuffAdd( pNetMsg->sRewardBuff[i].sidSkill, pNetMsg->sRewardBuff[i].wLevel, _wslot );
	}

	GLMSG::SNETPC_SYSTEMBUFF_BRD netmsg_systembuff_brd;
	netmsg_systembuff_brd.dwGaeaID = pchar->m_dwGaeaID;

	for( int i=0; i<SYSTEM_BUFF_SIZE; ++i )
		netmsg_systembuff_brd.sSYSTEM_BUFF[i].Assign( pchar->m_sSYSTEM_BUFF[i], i );

	GLGaeaServer::GetInstance().SENDTOCLIENT( pchar->m_dwClientID, &netmsg_systembuff_brd);
	pchar->SendMsgViewAround ( (NET_MSG_GENERIC*) &netmsg_systembuff_brd );
}

/*pvp tyranny, Juver, 2017/08/25 */
void GLGaeaServer::TyrannyBattleBuff( GLMSG::SNETPC_TYRANNY_A2F_BUFF_BATTLE *pNetMsg )
{
	PGLCHAR pchar  = GetCharID( pNetMsg->dwCharID );
	if ( !pchar )	return;

	pchar->SystemBuffReset( SYSTEM_BUFF_SIZE );

	//battle buff
	for( int i=0; i<TYRANNY_BATTLE_BUFF_NUM; ++i )
	{
		WORD _wslot = pchar->SystemBuffFindSlot( pNetMsg->sBattleBuff[i].sidSkill );
		pchar->SystemBuffAdd( pNetMsg->sBattleBuff[i].sidSkill, pNetMsg->sBattleBuff[i].wLevel, _wslot );

		//CDebugSet::ToFileWithTime( "_pvptyranny.txt", "buff player:[%u]%s buff[%d~%d] %d", pchar->m_dwCharID, pchar->m_szName, 
		//	pNetMsg->sBattleBuff[i].sidSkill.wMainID, pNetMsg->sBattleBuff[i].sidSkill.wSubID, pNetMsg->sBattleBuff[i].wLevel );
	}

	GLMSG::SNETPC_SYSTEMBUFF_BRD netmsg_systembuff_brd;
	netmsg_systembuff_brd.dwGaeaID = pchar->m_dwGaeaID;

	for( int i=0; i<SYSTEM_BUFF_SIZE; ++i )
		netmsg_systembuff_brd.sSYSTEM_BUFF[i].Assign( pchar->m_sSYSTEM_BUFF[i], i );

	GLGaeaServer::GetInstance().SENDTOCLIENT( pchar->m_dwClientID, &netmsg_systembuff_brd);
	pchar->SendMsgViewAround ( (NET_MSG_GENERIC*) &netmsg_systembuff_brd );
}

/*ufdev emperium 22-07-69*/
BOOL GLGaeaServer::EmperiumMoveMap ( DWORD dwCharID, SNATIVEID sMapID, D3DXVECTOR3 vPos, BOOL bCheckCurMap /*= TRUE*/ )
{
	GLChar* pchar = GetCharID(dwCharID);
	if ( !pchar )	return FALSE;

	if ( bCheckCurMap && pchar->m_sMapID == sMapID )	return S_OK;

	GLMSG::SNETPC_REQ_EVENT_MOVEMAP_FB	netmsgfb;

	if ( !pchar->IsValidBody() )
	{
		netmsgfb.emFB = EMEVENT_MOVEMAP_FB_CONDITION;
		SENDTOCLIENT ( pchar->m_dwClientID, &netmsgfb );
		return FALSE;
	}

	if ( pchar->m_sCONFTING.IsCONFRONTING() )
	{
		netmsgfb.emFB = EMEVENT_MOVEMAP_FB_CONDITION;
		SENDTOCLIENT ( pchar->m_dwClientID, &netmsgfb );
		return FALSE;
	}

	if ( pchar->m_sTrade.Valid() )
	{
		netmsgfb.emFB = EMEVENT_MOVEMAP_FB_CONDITION;
		SENDTOCLIENT ( pchar->m_dwClientID, &netmsgfb );
		return FALSE;
	}

	if ( sMapID==NATIVEID_NULL() )
	{
		netmsgfb.emFB = EMEVENT_MOVEMAP_FB_FAIL;
		SENDTOCLIENT ( pchar->m_dwClientID, &netmsgfb );
		return FALSE;
	}

	GLMapList::FIELDMAP_ITER iter = m_MapList.find ( sMapID.dwID );
	if ( iter==m_MapList.end() )
	{
		netmsgfb.emFB = EMEVENT_MOVEMAP_FB_FAIL;
		SENDTOCLIENT ( pchar->m_dwClientID, &netmsgfb );
		return FALSE;
	}

	const SMAPNODE *pMapNode = &(*iter).second;

	if ( UserPrivilegeRank(pchar->m_dwUserLvl) < USER_GM3 )
	{
		EMREQFAIL emReqFail(EMREQUIRE_COMPLETE);
		const SLEVEL_REQUIRE &sRequire = pMapNode->sLEVEL_REQUIRE;
		emReqFail = sRequire.ISCOMPLETE ( pchar );
		if ( emReqFail != EMREQUIRE_COMPLETE &&
             (emReqFail != EMREQUIRE_LEVEL || pMapNode->dwFieldSID != m_dwFieldSvrID ||
              !RanLife::GMEventGuildMeetsMapRequirement(*this,*pchar,sMapID.dwID,sRequire)) )
		{
			netmsgfb.emFB = EMEVENT_MOVEMAP_FB_CONDITION;
			SENDTOCLIENT ( pchar->m_dwClientID, &netmsgfb );
			return FALSE;
		}
	}

	netmsgfb.emFB = EMEVENT_MOVEMAP_FB_OK;
	SENDTOCLIENT ( pchar->m_dwClientID, &netmsgfb );

	DropOutPET ( pchar->m_dwPetGUID,false,true );
	SetActiveVehicle( pchar->m_dwClientID, pchar->m_dwGaeaID, false );

	/*skill summon, Juver, 2017/10/09 */
	for ( int i=0; i<SKILL_SUMMON_MAX_CLIENT_NUM; ++i )
		DropOutSummon ( pchar->m_dwSummonGUID_FLD[i] );

	if ( pMapNode->dwFieldSID!=m_dwFieldSvrID )
	{
		GLMSG::SNETPC_REQ_RECALL_AG netmsgag;
		netmsgag.sMAPID = sMapID;
		netmsgag.dwGATEID = UINT_MAX;
		netmsgag.vPOS = vPos;
		GLGaeaServer::GetInstance().SENDTOAGENT ( pchar->m_dwClientID, &netmsgag );
	}
	else
	{
		GLMSG::SNETPC_REQ_RECALL_FB	netmsgfb2;
		SNATIVEID sCurMapID = pchar->m_sMapID;

		BOOL bOK = RequestInvenRecallThisSvr ( pchar, sMapID, UINT_MAX, vPos );
		if ( !bOK )
		{
			netmsgfb2.emFB = EMREQ_RECALL_FB_FAIL;
			GLGaeaServer::GetInstance().SENDTOCLIENT ( pchar->m_dwClientID, &netmsgfb2 );
			return FALSE;
		}

		if ( sCurMapID != pchar->m_sMapID )
		{
			for ( int i=0; i<EMBLOW_MULTI; ++i )		pchar->DISABLEBLOW ( i );
			for ( int i=0; i<SKILLFACT_SIZE; ++i )		pchar->DISABLESKEFF ( i );
			pchar->DISABLEALLLANDEFF();
		}

		pchar->ResetAction();

		netmsgfb2.emFB = EMREQ_RECALL_FB_OK;
		netmsgfb2.sMAPID = sMapID;
		netmsgfb2.vPOS = pchar->m_vPos;
		GLGaeaServer::GetInstance().SENDTOAGENT ( pchar->m_dwClientID, &netmsgfb2 );
	}

	return TRUE;
}

/*ufdev emperium 22-07-69*/
void GLGaeaServer::EmperiumBattleBuff( GLMSG::SNETPC_EMPERIUM_A2F_BUFF_BATTLE *pNetMsg )
{
	PGLCHAR pchar  = GetCharID( pNetMsg->dwCharID );
	if ( !pchar )	return;

	pchar->EmperiumBuffReset( EMPERIUM_BUFF_SIZE );

	for( int i=0; i<EMPERIUM_BATTLE_BUFF_NUM; ++i )
	{
		WORD _wslot = pchar->EmperiumBuffFindSlot( pNetMsg->sBattleBuff[i].sidSkill );
		pchar->EmperiumBuffAdd( pNetMsg->sBattleBuff[i].sidSkill, pNetMsg->sBattleBuff[i].wLevel, _wslot );
	}

	GLMSG::SNETPC_EMPERIUM_BUFF_BRD netmsg_emperiumbuff_brd;
	netmsg_emperiumbuff_brd.dwGaeaID = pchar->m_dwGaeaID;

	for( int i=0; i<EMPERIUM_BUFF_SIZE; ++i )
		netmsg_emperiumbuff_brd.sEMPERIUM_BUFF[i].Assign( pchar->m_sEMPERIUM_BUFF[i], i );

	GLGaeaServer::GetInstance().SENDTOCLIENT( pchar->m_dwClientID, &netmsg_emperiumbuff_brd);
	pchar->SendMsgViewAround ( (NET_MSG_GENERIC*) &netmsg_emperiumbuff_brd );
}

/*school wars, Juver, 2018/01/19 */
BOOL GLGaeaServer::SchoolWarsMoveMap ( DWORD dwCharID, SNATIVEID sMapID, D3DXVECTOR3 vPos, BOOL bCheckCurMap /*= TRUE*/ )
{
	GLChar* pchar = GetCharID(dwCharID);
	if ( !pchar )	return FALSE;

	//player already inside the target map
	if ( bCheckCurMap && pchar->m_sMapID == sMapID )	return S_OK;

	GLMSG::SNETPC_REQ_EVENT_MOVEMAP_FB	netmsgfb;

	if ( !pchar->IsValidBody() )
	{
		netmsgfb.emFB = EMEVENT_MOVEMAP_FB_CONDITION;
		SENDTOCLIENT ( pchar->m_dwClientID, &netmsgfb );
		return FALSE;
	}

	if ( pchar->m_sCONFTING.IsCONFRONTING() )
	{
		netmsgfb.emFB = EMEVENT_MOVEMAP_FB_CONDITION;
		SENDTOCLIENT ( pchar->m_dwClientID, &netmsgfb );
		return FALSE;
	}

	if ( pchar->m_sTrade.Valid() )
	{
		netmsgfb.emFB = EMEVENT_MOVEMAP_FB_CONDITION;
		SENDTOCLIENT ( pchar->m_dwClientID, &netmsgfb );
		return FALSE;
	}

	if ( sMapID==NATIVEID_NULL() )
	{
		netmsgfb.emFB = EMEVENT_MOVEMAP_FB_FAIL;
		SENDTOCLIENT ( pchar->m_dwClientID, &netmsgfb );
		return FALSE;
	}

	GLMapList::FIELDMAP_ITER iter = m_MapList.find ( sMapID.dwID );
	if ( iter==m_MapList.end() )
	{
		netmsgfb.emFB = EMEVENT_MOVEMAP_FB_FAIL;
		SENDTOCLIENT ( pchar->m_dwClientID, &netmsgfb );
		return FALSE;
	}

	const SMAPNODE *pMapNode = &(*iter).second;

	if ( UserPrivilegeRank(pchar->m_dwUserLvl) < USER_GM3 )
	{
		EMREQFAIL emReqFail(EMREQUIRE_COMPLETE);
		const SLEVEL_REQUIRE &sRequire = pMapNode->sLEVEL_REQUIRE;
		emReqFail = sRequire.ISCOMPLETE ( pchar ); 
		if ( emReqFail != EMREQUIRE_COMPLETE )
		{
			netmsgfb.emFB = EMEVENT_MOVEMAP_FB_CONDITION;
			SENDTOCLIENT ( pchar->m_dwClientID, &netmsgfb );
			return FALSE;
		}
	}

	netmsgfb.emFB = EMEVENT_MOVEMAP_FB_OK;
	SENDTOCLIENT ( pchar->m_dwClientID, &netmsgfb );

	DropOutPET ( pchar->m_dwPetGUID,false,true );
	//DropOutSummon ( pchar->m_dwSummonGUID, false );
	SetActiveVehicle( pchar->m_dwClientID, pchar->m_dwGaeaID, false );

	/*skill summon, Juver, 2017/10/09 */
	for ( int i=0; i<SKILL_SUMMON_MAX_CLIENT_NUM; ++i )
		DropOutSummon ( pchar->m_dwSummonGUID_FLD[i] );

	if ( pMapNode->dwFieldSID!=m_dwFieldSvrID )
	{
		GLMSG::SNETPC_REQ_RECALL_AG netmsgag;
		netmsgag.sMAPID = sMapID;
		netmsgag.dwGATEID = UINT_MAX;
		netmsgag.vPOS = vPos;
		GLGaeaServer::GetInstance().SENDTOAGENT ( pchar->m_dwClientID, &netmsgag );
	}
	else
	{
		GLMSG::SNETPC_REQ_RECALL_FB	netmsgfb2;
		SNATIVEID sCurMapID = pchar->m_sMapID;

		BOOL bOK = RequestInvenRecallThisSvr ( pchar, sMapID, UINT_MAX, vPos );
		if ( !bOK )
		{
			netmsgfb2.emFB = EMREQ_RECALL_FB_FAIL;
			GLGaeaServer::GetInstance().SENDTOCLIENT ( pchar->m_dwClientID, &netmsgfb2 );
			return FALSE;
		}

		if ( sCurMapID != pchar->m_sMapID )
		{
			for ( int i=0; i<EMBLOW_MULTI; ++i )		pchar->DISABLEBLOW ( i );
			for ( int i=0; i<SKILLFACT_SIZE; ++i )		pchar->DISABLESKEFF ( i );
			pchar->DISABLEALLLANDEFF();
		}

		pchar->ResetAction();

		netmsgfb2.emFB = EMREQ_RECALL_FB_OK;
		netmsgfb2.sMAPID = sMapID;
		netmsgfb2.vPOS = pchar->m_vPos;
		GLGaeaServer::GetInstance().SENDTOAGENT ( pchar->m_dwClientID, &netmsgfb2 );
	}

	return TRUE;
}

/*pvp capture the flag, Juver, 2018/01/29 */
void GLGaeaServer::CaptureTheFlagPlayerTeam( GLMSG::SNETPC_CAPTURE_THE_FLAG_A2F_PLAYER_TEAM *pNetMsg )
{
	PGLCHAR pchar  = GetCharID( pNetMsg->dwCharID );
	if ( !pchar )	return;

	pchar->m_wCaptureTheFlagTeam = pNetMsg->wTeam;

	GLMSG::SNETPC_CAPTURE_THE_FLAG_F2C_PLAYER_TEAM_BRD netmsg_player_team_brd;
	netmsg_player_team_brd.dwGaeaID = pchar->m_dwGaeaID;
	netmsg_player_team_brd.wTeam = pchar->m_wCaptureTheFlagTeam;
	GLGaeaServer::GetInstance().SENDTOCLIENT( pchar->m_dwClientID, &netmsg_player_team_brd);
	pchar->SendMsgViewAround ( (NET_MSG_GENERIC*) &netmsg_player_team_brd );
}

/*pvp capture the flag, Juver, 2018/01/30 */
BOOL GLGaeaServer::CaptureTheFlagMoveMap ( DWORD dwCharID, SNATIVEID sMapID, D3DXVECTOR3 vPos, BOOL bCheckCurMap /*= TRUE*/ )
{
	GLChar* pchar = GetCharID(dwCharID);
	if ( !pchar )	return FALSE;

	//player already inside the target map
	if ( bCheckCurMap && pchar->m_sMapID == sMapID )	return S_OK;

	GLMSG::SNETPC_REQ_EVENT_MOVEMAP_FB	netmsgfb;

	if ( !pchar->IsValidBody() )
	{
		netmsgfb.emFB = EMEVENT_MOVEMAP_FB_CONDITION;
		SENDTOCLIENT ( pchar->m_dwClientID, &netmsgfb );
		return FALSE;
	}

	if ( pchar->m_sCONFTING.IsCONFRONTING() )
	{
		netmsgfb.emFB = EMEVENT_MOVEMAP_FB_CONDITION;
		SENDTOCLIENT ( pchar->m_dwClientID, &netmsgfb );
		return FALSE;
	}

	if ( pchar->m_sTrade.Valid() )
	{
		netmsgfb.emFB = EMEVENT_MOVEMAP_FB_CONDITION;
		SENDTOCLIENT ( pchar->m_dwClientID, &netmsgfb );
		return FALSE;
	}

	if ( sMapID==NATIVEID_NULL() )
	{
		netmsgfb.emFB = EMEVENT_MOVEMAP_FB_FAIL;
		SENDTOCLIENT ( pchar->m_dwClientID, &netmsgfb );
		return FALSE;
	}

	GLMapList::FIELDMAP_ITER iter = m_MapList.find ( sMapID.dwID );
	if ( iter==m_MapList.end() )
	{
		netmsgfb.emFB = EMEVENT_MOVEMAP_FB_FAIL;
		SENDTOCLIENT ( pchar->m_dwClientID, &netmsgfb );
		return FALSE;
	}

	const SMAPNODE *pMapNode = &(*iter).second;

	if ( UserPrivilegeRank(pchar->m_dwUserLvl) < USER_GM3 )
	{
		EMREQFAIL emReqFail(EMREQUIRE_COMPLETE);
		const SLEVEL_REQUIRE &sRequire = pMapNode->sLEVEL_REQUIRE;
		emReqFail = sRequire.ISCOMPLETE ( pchar ); 
		if ( emReqFail != EMREQUIRE_COMPLETE )
		{
			netmsgfb.emFB = EMEVENT_MOVEMAP_FB_CONDITION;
			SENDTOCLIENT ( pchar->m_dwClientID, &netmsgfb );
			return FALSE;
		}
	}

	netmsgfb.emFB = EMEVENT_MOVEMAP_FB_OK;
	SENDTOCLIENT ( pchar->m_dwClientID, &netmsgfb );

	DropOutPET ( pchar->m_dwPetGUID,false,true );
	//DropOutSummon ( pchar->m_dwSummonGUID, false );
	SetActiveVehicle( pchar->m_dwClientID, pchar->m_dwGaeaID, false );

	/*skill summon, Juver, 2017/10/09 */
	for ( int i=0; i<SKILL_SUMMON_MAX_CLIENT_NUM; ++i )
		DropOutSummon ( pchar->m_dwSummonGUID_FLD[i] );

	if ( pMapNode->dwFieldSID!=m_dwFieldSvrID )
	{
		GLMSG::SNETPC_REQ_RECALL_AG netmsgag;
		netmsgag.sMAPID = sMapID;
		netmsgag.dwGATEID = UINT_MAX;
		netmsgag.vPOS = vPos;
		GLGaeaServer::GetInstance().SENDTOAGENT ( pchar->m_dwClientID, &netmsgag );
	}
	else
	{
		GLMSG::SNETPC_REQ_RECALL_FB	netmsgfb2;
		SNATIVEID sCurMapID = pchar->m_sMapID;

		BOOL bOK = RequestInvenRecallThisSvr ( pchar, sMapID, UINT_MAX, vPos );
		if ( !bOK )
		{
			netmsgfb2.emFB = EMREQ_RECALL_FB_FAIL;
			GLGaeaServer::GetInstance().SENDTOCLIENT ( pchar->m_dwClientID, &netmsgfb2 );
			return FALSE;
		}

		if ( sCurMapID != pchar->m_sMapID )
		{
			for ( int i=0; i<EMBLOW_MULTI; ++i )		pchar->DISABLEBLOW ( i );
			for ( int i=0; i<SKILLFACT_SIZE; ++i )		pchar->DISABLESKEFF ( i );
			pchar->DISABLEALLLANDEFF();
		}

		pchar->ResetAction();

		netmsgfb2.emFB = EMREQ_RECALL_FB_OK;
		netmsgfb2.sMAPID = sMapID;
		netmsgfb2.vPOS = pchar->m_vPos;
		GLGaeaServer::GetInstance().SENDTOAGENT ( pchar->m_dwClientID, &netmsgfb2 );
	}

	return TRUE;
}

/*dmk14 ingame ranking*/
BOOL GLGaeaServer::ReqPlayerRanking ( DWORD dwClientID, DWORD dwGaeaID, GLMSG::SNET_MSG_REQ_PLAYERRANKING* pNetMsg )
{
	if ( m_bEmulator )	return FALSE;

	PGLCHAR pChar = GetChar ( dwGaeaID );
	if ( !pChar ) return FALSE;	
	if ( !pChar->m_pLandMan ) return FALSE;
	if ( pChar->m_pLandMan->GetMapID().dwID != pNetMsg->dwMapID )	return FALSE;
	//if ( IsClubDMStarted() || IsClubBattleStarted ()  )				return FALSE;

	{
		PLAYER_RANKING_STATUS_MAP	m_mapPlayerRanking;
		m_mapPlayerRanking.clear();
		/*dmk14 player ranking update*/
		if( m_pDBMan ) m_pDBMan->GetPlayerRanking( m_mapPlayerRanking, pNetMsg->emClass, pNetMsg->bRankGold );

		PLAYER_RANKING_STATUS_VEC m_vecPRankNew;
		m_vecPRankNew.reserve( m_mapPlayerRanking.size() );

		PLAYER_RANKING_STATUS_MAP_ITER	pos = m_mapPlayerRanking.begin();
		PLAYER_RANKING_STATUS_MAP_ITER	end = m_mapPlayerRanking.end();

		for ( ; pos != end; pos++ )
		{
			const PLAYER_RANKING&	sRankInfo = pos->second;					
			m_vecPRankNew.push_back( sRankInfo );
		}
		
		std::sort( m_vecPRankNew.begin(), m_vecPRankNew.end() );	

		int nSize = m_vecPRankNew.size();

		for ( int i = 0; i < nSize; ++i )
		{
			m_vecPRankNew[i].wCharRanking = i+1;
			m_vecPRankNew[i].nIndex = i;
		}

		for ( int i = nSize-1; i > 0; --i )
		{
			if ( m_vecPRankNew[i] == m_vecPRankNew[i-1] )
			{
				m_vecPRankNew[i-1].wCharRanking = m_vecPRankNew[i].wCharRanking;			
			}
		}	

		GLMSG::SNET_MSG_REQ_PLAYERRANKING_UPDATE	NetMsg;
		GLMSG::SNET_MSG_REQ_PLAYERRANKING_UPDATE_EX NetMsgMy;

		bool bMyRank = false;
		bool bTop = false;
		for ( int i = 0; i < m_vecPRankNew.size(); ++i )
		{
			PLAYER_RANKING_STATUS_MAP_ITER iter = m_mapPlayerRanking.find( m_vecPRankNew[i].dwCharID );
			if ( iter == m_mapPlayerRanking.end() )	continue;

			if( pChar->m_dwCharID == m_vecPRankNew[i].dwCharID && !bMyRank ) 
			{
				NetMsgMy.sMyPKRank.wCharRanking = m_vecPRankNew[i].wCharRanking;
				NetMsgMy.sMyPKRank.wKillNum = m_vecPRankNew[i].wKillNum;
				NetMsgMy.sMyPKRank.wDeathNum = m_vecPRankNew[i].wDeathNum;
				NetMsgMy.sMyPKRank.dwClass = m_vecPRankNew[i].dwClass;
				NetMsgMy.sMyPKRank.wSchool = m_vecPRankNew[i].wSchool;
				/*dmk14 player ranking update*/
				NetMsgMy.sMyPKRank.dwMoney = m_vecPRankNew[i].dwMoney;
				NetMsgMy.sMyPKRank.bRankGold = m_vecPRankNew[i].bRankGold;
				StringCchCopy ( NetMsgMy.sMyPKRank.szCharName, CHAR_SZNAME+1, m_vecPRankNew[i].szCharName );	

				bMyRank = true;
			}

			PLAYER_RANKING&	sRankInfo = iter->second;
			
			if ( m_vecPRankNew[i].nIndex != sRankInfo.nIndex || 
				m_vecPRankNew[i].wCharRanking != sRankInfo.wCharRanking )
			{
				sRankInfo.wCharRanking = m_vecPRankNew[i].wCharRanking;
				sRankInfo.nIndex = m_vecPRankNew[i].nIndex;
				sRankInfo.dwCharID = m_vecPRankNew[i].dwCharID;
				sRankInfo.dwClass = m_vecPRankNew[i].dwClass;
				sRankInfo.wKillNum = m_vecPRankNew[i].wKillNum;
				sRankInfo.wDeathNum = m_vecPRankNew[i].wDeathNum;
				sRankInfo.wSchool = m_vecPRankNew[i].wSchool;
				/*dmk14 player ranking update*/
				sRankInfo.dwMoney = m_vecPRankNew[i].dwMoney;
				sRankInfo.bRankGold = m_vecPRankNew[i].bRankGold;
				StringCchCopy ( sRankInfo.szCharName, CHAR_SZNAME+1, m_vecPRankNew[i].szCharName );

				if ( m_vecPRankNew[i].nIndex <= RANKING_PKNUM ) 
				{
					PLAYER_RANKING sSwPRank = sRankInfo;
					NetMsg.ADDCHAR( sSwPRank );
				}			

				if( NetMsg.wRankNum == RANKING_PKNUM )	bTop = true;
			}		

			if( bMyRank && bTop )	break;
		}

		SENDTOCLIENT( dwClientID, &NetMsgMy );

		if ( NetMsg.wRankNum > 0 )		
		{ 
			SENDTOCLIENT( dwClientID, &NetMsg );	
		}
	}

	return TRUE;
}

/////////////////////////////////////////////////////////////////////////////
// LG-7 FreePK
BOOL GLGaeaServer::FreePKMoveMap(DWORD dwCharID, SNATIVEID sMapID, D3DXVECTOR3 vPos, BOOL bCheckCurMap)
{
	GLChar* pchar = GetCharID(dwCharID);
	if (!pchar)	return FALSE;

	if (bCheckCurMap && pchar->m_sMapID == sMapID)	return S_OK;

	GLMSG::SNETPC_REQ_EVENT_MOVEMAP_FB	NetMsgFB;

	if (!pchar->IsValidBody())
	{
		NetMsgFB.emFB = EMEVENT_MOVEMAP_FB_CONDITION;
		SENDTOCLIENT(pchar->m_dwClientID, &NetMsgFB);
		return FALSE;
	}

	if (pchar->m_sCONFTING.IsCONFRONTING())
	{
		NetMsgFB.emFB = EMEVENT_MOVEMAP_FB_CONDITION;
		SENDTOCLIENT(pchar->m_dwClientID, &NetMsgFB);
		return FALSE;
	}

	if (pchar->m_sTrade.Valid())
	{
		NetMsgFB.emFB = EMEVENT_MOVEMAP_FB_CONDITION;
		SENDTOCLIENT(pchar->m_dwClientID, &NetMsgFB);
		return FALSE;
	}

	if (sMapID == NATIVEID_NULL())
	{
		NetMsgFB.emFB = EMEVENT_MOVEMAP_FB_FAIL;
		SENDTOCLIENT(pchar->m_dwClientID, &NetMsgFB);
		return FALSE;
	}

	GLMapList::FIELDMAP_ITER iter = m_MapList.find(sMapID.dwID);
	if (iter == m_MapList.end())
	{
		NetMsgFB.emFB = EMEVENT_MOVEMAP_FB_FAIL;
		SENDTOCLIENT(pchar->m_dwClientID, &NetMsgFB);
		return FALSE;
	}

	const SMAPNODE* pMapNode = &(*iter).second;

	if (UserPrivilegeRank(pchar->m_dwUserLvl) < USER_GM3)
	{
		EMREQFAIL emReqFail(EMREQUIRE_COMPLETE);
		const SLEVEL_REQUIRE& sRequire = pMapNode->sLEVEL_REQUIRE;
		emReqFail = sRequire.ISCOMPLETE(pchar);
		if (emReqFail != EMREQUIRE_COMPLETE)
		{
			NetMsgFB.emFB = EMEVENT_MOVEMAP_FB_CONDITION;
			SENDTOCLIENT(pchar->m_dwClientID, &NetMsgFB);
			return FALSE;
		}
	}

	NetMsgFB.emFB = EMEVENT_MOVEMAP_FB_OK;
	SENDTOCLIENT(pchar->m_dwClientID, &NetMsgFB);

	DropOutPET(pchar->m_dwPetGUID, false, true);
	SetActiveVehicle(pchar->m_dwClientID, pchar->m_dwGaeaID, false);

	/*skill summon, Juver, 2017/10/09 */
	for (int i = 0; i < SKILL_SUMMON_MAX_CLIENT_NUM; ++i)
		DropOutSummon(pchar->m_dwSummonGUID_FLD[i]);

	if (pMapNode->dwFieldSID != m_dwFieldSvrID)
	{
		GLMSG::SNETPC_REQ_RECALL_AG netmsgag;
		netmsgag.sMAPID		= sMapID;
		netmsgag.dwGATEID	= UINT_MAX;
		netmsgag.vPOS		= vPos;
		GLGaeaServer::GetInstance().SENDTOAGENT(pchar->m_dwClientID, &netmsgag);
	}
	else
	{
		GLMSG::SNETPC_REQ_RECALL_FB	netmsgfb2;
		SNATIVEID sCurMapID = pchar->m_sMapID;

		BOOL bOK = RequestInvenRecallThisSvr(pchar, sMapID, UINT_MAX, vPos);
		if (!bOK)
		{
			netmsgfb2.emFB = EMREQ_RECALL_FB_FAIL;
			GLGaeaServer::GetInstance().SENDTOCLIENT(pchar->m_dwClientID, &netmsgfb2);
			return FALSE;
		}

		if (sCurMapID != pchar->m_sMapID)
		{
			for (int i = 0; i < EMBLOW_MULTI; ++i)		pchar->DISABLEBLOW(i);
			for (int i = 0; i < SKILLFACT_SIZE; ++i)	pchar->DISABLESKEFF(i);
			pchar->DISABLEALLLANDEFF();
		}

		pchar->ResetAction();

		netmsgfb2.emFB		= EMREQ_RECALL_FB_OK;
		netmsgfb2.sMAPID	= sMapID;
		netmsgfb2.vPOS		= pchar->m_vPos;
		GLGaeaServer::GetInstance().SENDTOAGENT(pchar->m_dwClientID, &netmsgfb2);
	}

	return TRUE;
}
/////////////////////////////////////////////////////////////////////////////