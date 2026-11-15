#include "stdafx.h"
#include "./GLChar.h"

#include "./GLGaeaServer.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

bool GLChar::DoDrugStorageItem ( DWORD dwChannel, WORD wPosX, WORD wPosY )
{
	if ( dwChannel >= MAX_CLUBSTORAGE )		return false;

	//	ÀÎº¥ÀÇ ¾ÆÀÌÅÛ È®ÀÎ.
	SINVENITEM *pINVENITEM = m_cStorage[dwChannel].FindPosItem ( wPosX, wPosY );
	if ( !pINVENITEM )		return false;

	//	¾ÆÀÌÅÛ Á¤º¸ °¡Á®¿È.
	SITEM* pItem = GLItemMan::GetInstance().GetItem ( pINVENITEM->sItemCustom.sNativeID );
	if ( !pItem )			return false;

	if ( pItem->sDrugOp.bInstance )
	{
		if ( pINVENITEM->sItemCustom.wTurnNum > 0 )		pINVENITEM->sItemCustom.wTurnNum--;
	
		//	Note :¾ÆÀÌÅÛÀÇ ¼ÒÀ¯ ÀÌÀü °æ·Î ±â·Ï.
		//
		GLITEMLMT::GetInstance().ReqItemRoute ( pINVENITEM->sItemCustom, ID_CHAR, m_dwCharID, ID_CHAR, 0, EMITEM_ROUTE_DELETE, 1 );

		if ( pINVENITEM->sItemCustom.wTurnNum==0 )
		{
			//	¾ÆÀÌÅÆ Á¦°Å.
			m_cStorage[dwChannel].DeleteItem ( wPosX, wPosY );

			//	[ÀÚ½Å¿¡°Ô]Ã¢°í ¾ÆÀÌÅÆ Á¦°Å.
			GLMSG::SNETPC_STORAGE_DELETE NetMsg_Delete;
			NetMsg_Delete.dwChannel = dwChannel;
			NetMsg_Delete.wPosX = wPosX;
			NetMsg_Delete.wPosY = wPosY;
			GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsg_Delete);
		}
		else
		{
			//	[ÀÚ½Å¿¡°Ô] ÀÎ¹ê ¾ÆÀÌÅÆ ¼Ò¸ðµÊ.
			GLMSG::SNETPC_STORAGE_DRUG_UPDATE NetMsg_Inven_Update;
			NetMsg_Inven_Update.wPosX = wPosX;
			NetMsg_Inven_Update.wPosY = wPosY;
			NetMsg_Inven_Update.wTurnNum = pINVENITEM->sItemCustom.wTurnNum;
			GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsg_Inven_Update);
		}
	}

	// ÄðÅ¸ÀÓ Àû¿ë
	if ( pItem->sBasicOp.IsCoolTime() ) 
	{
		SetCoolTime( pINVENITEM->sItemCustom.sNativeID , pItem->sBasicOp.emCoolType );
	}

	/*activity system, Juver, 2017/11/04 */
	DoActivityUseItem( pItem->sBasicOp.sNativeID, 1 );

	return true;
}

// *****************************************************
// Desc: Ã¢°íÁ¤º¸ Àü¼Û (Ã¤³Îº°·Î)
// *****************************************************
HRESULT GLChar::MsgReqGetStorage ( NET_MSG_GENERIC* nmg )
{
	GLMSG::SNETPC_REQ_GETSTORAGE *pNetMsg = (GLMSG::SNETPC_REQ_GETSTORAGE *) nmg;
	static GLMSG::SNETPC_REQ_HOLD_FB NetMsg_fb(NET_MSG_GCTRL_REQ_GETSTORAGE,EMHOLD_FB_OFF);

	if ( !m_bUsedStorageCard )
	{
		// Ã¢°íÁö±â À¯È¿¼º Ã¼Å©
		PGLCROW pCrow = m_pLandMan->GetCrow ( pNetMsg->dwNPCID );
		if ( !pCrow )					return E_FAIL;

		float fDist = D3DXVec3Length ( &D3DXVECTOR3(m_vPos-pCrow->GetPosition()) );
		float fTalkRange = (float) (pCrow->GetBodyRadius() + GETBODYRADIUS() + 30);
		float fTalkableDis = fTalkRange + 20;

		if ( fDist>fTalkableDis )		return E_FAIL;
	}

	// ¿äÃ» Ã¤³Î À¯È¿¼º Ã¼Å©
	if ( pNetMsg->dwChannel >= EMSTORAGE_CHANNEL )
	{
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsg_fb);
		return E_FAIL;
	}

	//	Ã¢°íÁ¤º¸¸¦ DB¿¡¼­ °¡Á®¿ÀÁö ¾Ê¾ÒÀ»¶§.
	if ( !m_bServerStorage )	LoadStorageFromDB ();

	const DWORD dwChannel = pNetMsg->dwChannel;

	//	Note : Ã¢°íÀÇ ±âº» Á¤º¸ Àü¼Û.
	//
	GLMSG::SNETPC_REQ_GETSTORAGE_FB NetMsg_GetFb;
	NetMsg_GetFb.lnMoney = m_lnStorageMoney;
	NetMsg_GetFb.dwChannel = dwChannel;
	NetMsg_GetFb.dwNumStorageItem = m_cStorage[dwChannel].GetNumItems ();
	GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsg_GetFb);

	//	Note : ¾ÆÀÌÅÛÀ» ÇÏ³ª¾¿ Àü¼Û.
	//
	GLMSG::SNETPC_REQ_GETSTORAGE_ITEM NetMsgItem;
	NetMsgItem.dwChannel = dwChannel;

	// Å¬¶óÀÌ¾ðÆ®¿¡ Ã¢°í Àü¼Û
	// ·çÇÁ¸¦ µ¹¸é¼­ ÇÏ³ª¾¿ Àü¼Û
	{
		SINVENITEM* pInvenItem = NULL;
		GLInventory::CELL_MAP* pInvenList = m_cStorage[dwChannel].GetItemList();
		GLInventory::CELL_MAP_ITER iter = pInvenList->begin();
		GLInventory::CELL_MAP_ITER iter_end = pInvenList->end();
		for ( ; iter!=iter_end; ++iter )
		{
			pInvenItem = (*iter).second;
			NetMsgItem.Data = *pInvenItem;			
			GLGaeaServer::GetInstance().SENDTOCLIENT ( m_dwClientID, &NetMsgItem );
		}
	}
	return S_OK;
}

// *****************************************************
// Desc: Ã¢°í¾ÆÀÌÅÛ »ç¿ë ( ¾à¹° )
// *****************************************************
HRESULT GLChar::MsgReqStorageDrug ( NET_MSG_GENERIC* nmg )
{
	if ( !IsValidBody() )	return E_FAIL;

	GLMSG::SNETPC_REQ_STORAGEDRUG *pNetMsg = (GLMSG::SNETPC_REQ_STORAGEDRUG *) nmg;
	static GLMSG::SNETPC_REQ_HOLD_FB NetMsg_fb(NET_MSG_GCTRL_REQ_GETSTORAGE,EMHOLD_FB_OFF);

	if ( !m_bUsedStorageCard )
	{
		// Ã¢°íÁö±â À¯È¿¼º Ã¼Å©
		PGLCROW pCrow = m_pLandMan->GetCrow ( pNetMsg->dwNPCID );
		if ( !pCrow )					return E_FAIL;

		float fDist = D3DXVec3Length ( &D3DXVECTOR3(m_vPos-pCrow->GetPosition()) );
		float fTalkRange = (float) (pCrow->GetBodyRadius() + GETBODYRADIUS() + 30);
		float fTalkableDis = fTalkRange + 20;

		if ( fDist>fTalkableDis )		return E_FAIL;
	}

	if ( pNetMsg->dwChannel >= EMSTORAGE_CHANNEL )
	{
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsg_fb);
		return E_FAIL;
	}

	if ( !IsKEEP_STORAGE (pNetMsg->dwChannel) )
	{
		NetMsg_fb.emHoldFB = EMHOLD_FB_NONKEEPSTORAGE;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsg_fb);
		return E_FAIL;
	}

	//	Note : pk µî±ÞÀÌ »ìÀÎ¸¶ µî±Þ ÀÌ»óÀÏ °æ¿ì È¸º¹¾àÀÇ »ç¿ëÀ» ¸·´Â´Ù.
	//
	DWORD dwPK_LEVEL = GET_PK_LEVEL();
	if ( dwPK_LEVEL != UINT_MAX && dwPK_LEVEL>GLCONST_CHAR::dwPK_DRUG_ENABLE_LEVEL )
	{
		return E_FAIL;
	}

	if ( m_sCONFTING.IsFIGHTING() )
	{
		if ( !m_sCONFTING.IsRECOVE() )
		{
			//	Note : È¸º¹¾à »ç¿ë °¡´É °¹¼ö Å¬¶óÀÌ¾ðÆ®¿¡ ¾Ë¸².
			//
			GLMSG::SNETPC_CONFRONT_RECOVE NetMsg;
			NetMsg.wRECOVER = m_sCONFTING.wRECOVER;
			GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsg);

			return E_FAIL;
		}

		if ( m_sCONFTING.sOption.wRECOVER!=USHRT_MAX )
		{
			m_sCONFTING.COUNTRECOVE();

			//	Note : È¸º¹¾à »ç¿ë °¡´É °¹¼ö Å¬¶óÀÌ¾ðÆ®¿¡ ¾Ë¸².
			//
			GLMSG::SNETPC_CONFRONT_RECOVE NetMsg;
			NetMsg.wRECOVER = m_sCONFTING.wRECOVER;
			GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsg);
		}
	}

	//	Ã¢°íÁ¤º¸¸¦ DB¿¡¼­ °¡Á®¿ÀÁö ¾Ê¾ÒÀ»¶§.
	if ( !m_bServerStorage )	LoadStorageFromDB ();

	const DWORD dwChannel = pNetMsg->dwChannel;

	SINVENITEM* pInvenItem = m_cStorage[dwChannel].GetItem ( pNetMsg->wPosX, pNetMsg->wPosY );
	if ( !pInvenItem )	return E_FAIL;

	if ( CheckCoolTime( pInvenItem->sItemCustom.sNativeID ) )	return E_FAIL;

	SITEM* pItem = GLItemMan::GetInstance().GetItem ( pInvenItem->sItemCustom.sNativeID );
	if ( !pItem || pItem->sDrugOp.emDrug==ITEM_DRUG_NONE )	return E_FAIL;


	/*prohibit potion skill logic, Juver, 2017/06/06 */
	switch ( pItem->sDrugOp.emDrug )
	{
	case ITEM_DRUG_HP:
	case ITEM_DRUG_MP:
	case ITEM_DRUG_SP:
	case ITEM_DRUG_HP_MP:
	case ITEM_DRUG_MP_SP:
	case ITEM_DRUG_HP_MP_SP:
	case ITEM_DRUG_CURE:
	case ITEM_DRUG_HP_CURE:
	case ITEM_DRUG_HP_MP_SP_CURE:
	case ITEM_DRUG_CP:
		if ( m_bProhibitPotion )		return E_FAIL;
		break;
	};

	/*hp potion map setting, Juver, 2018/01/23 */
	switch ( pItem->sDrugOp.emDrug )
	{
	case ITEM_DRUG_HP:
	case ITEM_DRUG_HP_MP:
	case ITEM_DRUG_HP_MP_SP:
	case ITEM_DRUG_HP_CURE:
	case ITEM_DRUG_HP_MP_SP_CURE:
		{
			if ( m_pLandMan && m_pLandMan->IsBlockHPPotion() )
				return E_FAIL;
		}break;
	};

	switch ( pItem->sDrugOp.emDrug )
	{
	case ITEM_DRUG_HP:
		m_sHP.INCREASE ( pItem->sDrugOp.wCureVolume, pItem->sDrugOp.bRatio );
		break;

	case ITEM_DRUG_MP:
		m_sMP.INCREASE ( pItem->sDrugOp.wCureVolume, pItem->sDrugOp.bRatio );
		break;

	case ITEM_DRUG_SP:
		m_sSP.INCREASE ( pItem->sDrugOp.wCureVolume, pItem->sDrugOp.bRatio );
		break;

	case ITEM_DRUG_HP_MP:
		m_sHP.INCREASE ( pItem->sDrugOp.wCureVolume, pItem->sDrugOp.bRatio );
		m_sMP.INCREASE ( pItem->sDrugOp.wCureVolume, pItem->sDrugOp.bRatio );
		break;

	case ITEM_DRUG_MP_SP:
		m_sMP.INCREASE ( pItem->sDrugOp.wCureVolume, pItem->sDrugOp.bRatio );
		m_sSP.INCREASE ( pItem->sDrugOp.wCureVolume, pItem->sDrugOp.bRatio );
		break;

	case ITEM_DRUG_HP_MP_SP:
		m_sHP.INCREASE ( pItem->sDrugOp.wCureVolume, pItem->sDrugOp.bRatio );
		m_sMP.INCREASE ( pItem->sDrugOp.wCureVolume, pItem->sDrugOp.bRatio );
		m_sSP.INCREASE ( pItem->sDrugOp.wCureVolume, pItem->sDrugOp.bRatio );
		break;

		/*combatpoint logic, Juver, 2017/05/28 */
	case ITEM_DRUG_CP:
		m_sCombatPoint.INCREASE ( pItem->sDrugOp.wCureVolume, pItem->sDrugOp.bRatio );
		break;

	case ITEM_DRUG_CURE:
	case ITEM_DRUG_HP_CURE:
	case ITEM_DRUG_HP_MP_SP_CURE:
		//GASSERT(0&&"GLChar::MsgReqInvenDrug - ITEM_DRUG_CURE");
		break; 
	};


	//	Ã¢°í ¾ÆÀÌÅÆ ¼Ò¸ðµÊ.
	DoDrugStorageItem ( dwChannel, pNetMsg->wPosX, pNetMsg->wPosY );

	//	Note : Ã¼·Â ¼öÄ¡ º¯È­¸¦ [ÀÚ½Å,ÆÄÆ¼¿ø,ÁÖÀ§]ÀÇ Å¬¶óÀÌ¾ðÆ®µé¿¡ ¾Ë¸².
	MsgSendUpdateState ();

	return S_OK;
}

// *****************************************************
// Desc: Ã¢°í½ºÅ³ »ç¿ë ( ¾à¹° )
// *****************************************************
HRESULT GLChar::MsgReqStorageSkill ( NET_MSG_GENERIC* nmg )
{
	if ( !IsValidBody() )	return E_FAIL;

	GLMSG::SNETPC_REQ_LEARNSKILL_STORAGE *pNetMsg = (GLMSG::SNETPC_REQ_LEARNSKILL_STORAGE *) nmg;
	static GLMSG::SNETPC_REQ_HOLD_FB NetMsg_fb(NET_MSG_GCTRL_REQ_GETSTORAGE,EMHOLD_FB_OFF);

	if ( !m_bUsedStorageCard )
	{
		// Ã¢°íÁö±â À¯È¿¼º Ã¼Å©
		PGLCROW pCrow = m_pLandMan->GetCrow ( pNetMsg->dwNPCID );
		if ( !pCrow )					return E_FAIL;

		float fDist = D3DXVec3Length ( &D3DXVECTOR3(m_vPos-pCrow->GetPosition()) );
		float fTalkRange = (float) (pCrow->GetBodyRadius() + GETBODYRADIUS() + 30);
		float fTalkableDis = fTalkRange + 20;

		if ( fDist>fTalkableDis )		return E_FAIL;
	}

	if ( pNetMsg->dwChannel >= EMSTORAGE_CHANNEL )
	{
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsg_fb);
		return E_FAIL;
	}

	if ( !IsKEEP_STORAGE (pNetMsg->dwChannel) )
	{
		NetMsg_fb.emHoldFB = EMHOLD_FB_NONKEEPSTORAGE;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsg_fb);
		return E_FAIL;
	}

	//	Ã¢°íÁ¤º¸¸¦ DB¿¡¼­ °¡Á®¿ÀÁö ¾Ê¾ÒÀ»¶§.
	if ( !m_bServerStorage )	LoadStorageFromDB ();

	const DWORD dwChannel = pNetMsg->dwChannel;

	SINVENITEM* pInvenItem = m_cStorage[dwChannel].GetItem ( pNetMsg->wPosX, pNetMsg->wPosY );
	if ( !pInvenItem )	return E_FAIL;

	if ( CheckCoolTime( pInvenItem->sItemCustom.sNativeID ) )	return E_FAIL;

	SITEM* pItem = GLItemMan::GetInstance().GetItem ( pInvenItem->sItemCustom.sNativeID );
	if ( !pItem || pItem->sBasicOp.emItemType!=ITEM_SKILL )	return E_FAIL;

	SNATIVEID sSKILL_ID = pItem->sSkillBookOp.sSkill_ID;

	if ( ISLEARNED_SKILL(sSKILL_ID) )
	{
		//	ÀÌ¹Ì ½ÀµæÇÑ ½ºÅ³.
		GLMSG::SNETPC_REQ_LEARNSKILL_FB	NetMsgFB;
		NetMsgFB.skill_id = sSKILL_ID;
		NetMsgFB.emCHECK = EMSKILL_LEARN_ALREADY;
		GLGaeaServer::GetInstance().SENDTOCLIENT ( m_dwClientID, &NetMsgFB );

		return E_FAIL;
	}

	EMSKILL_LEARNCHECK emSKILL_LEARNCHECK = CHECKLEARNABLE_SKILL(sSKILL_ID);
	if ( emSKILL_LEARNCHECK!=EMSKILL_LEARN_OK )
	{
		//	½ºÅ³ ½Àµæ ¿ä±¸ Á¶°ÇÀ» ÃæÁ·ÇÏÁö ¸øÇÕ´Ï´Ù.
		GLMSG::SNETPC_REQ_LEARNSKILL_FB	NetMsgFB;
		NetMsgFB.skill_id = sSKILL_ID;
		NetMsgFB.emCHECK = emSKILL_LEARNCHECK;
		GLGaeaServer::GetInstance().SENDTOCLIENT ( m_dwClientID, &NetMsgFB );

		return E_FAIL;
	}

	//	Note : ½ºÅ³ ½ÀµæÇÔ.
	//
	LEARN_SKILL(sSKILL_ID);

	//	Note : ½ºÅ³ ½ÀµæÀ¸·Î ÀÎÇÑ Äù½ºÆ® ½ÃÀÛ Á¡°Ë.
	//
	QuestStartFromGetSKILL ( sSKILL_ID );

	//	Note : ¼Ò¸ð¼º ¾ÆÀÌÅÛ Á¦°Å.
	//
	DoDrugStorageItem ( pNetMsg->dwChannel, pNetMsg->wPosX, pNetMsg->wPosY );

	//	½ºÅ³ ¹è¿ò ¼º°ø.
	GLMSG::SNETPC_REQ_LEARNSKILL_FB	NetMsgFB;
	NetMsgFB.skill_id = sSKILL_ID;
	NetMsgFB.emCHECK = EMSKILL_LEARN_OK;
	GLGaeaServer::GetInstance().SENDTOCLIENT ( m_dwClientID, &NetMsgFB );

	//	½ºÅ³ ¹è¿ï¶§ ¼Ò¸ðµÈ Æ÷ÀÎÆ® ¾÷µ¥ÀÌÆ®.
	GLMSG::SNETPC_UPDATE_SKP NetMsgSkp;
	NetMsgSkp.dwSkillPoint = m_dwSkillPoint;
	GLGaeaServer::GetInstance().SENDTOCLIENT ( m_dwClientID, &NetMsgSkp );

	return S_OK;
}

// *****************************************************
// Desc: ¾ÆÀÌÅÛ µé±â ½Ãµµ
// *****************************************************
HRESULT GLChar::MsgReqStorageToHold ( NET_MSG_GENERIC* nmg )
{
	GLMSG::SNETPC_REQ_STORAGE_TO_HOLD *pNetMsg = (GLMSG::SNETPC_REQ_STORAGE_TO_HOLD *) nmg;
	static GLMSG::SNETPC_REQ_HOLD_FB NetMsg_fb(NET_MSG_GCTRL_REQ_STORAGE_TO_HOLD,EMHOLD_FB_OFF);

	if ( pNetMsg->dwChannel >= EMSTORAGE_CHANNEL )
	{
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsg_fb);
		return E_FAIL;
	}

	/*dmk14 storage control*/
	if( !RANPARAM::bStorageItemGet )		return E_FAIL;

	if ( !m_bUsedStorageCard )
	{
		// Ã¢°íÁö±â À¯È¿¼º Ã¼Å©
		PGLCROW pCrow = m_pLandMan->GetCrow ( pNetMsg->dwNPCID );
		if ( !pCrow )					return E_FAIL;

		float fDist = D3DXVec3Length ( &D3DXVECTOR3(m_vPos-pCrow->GetPosition()) );
		float fTalkRange = (float) (pCrow->GetBodyRadius() + GETBODYRADIUS() + 30);
		float fTalkableDis = fTalkRange + 20;

		if ( fDist>fTalkableDis )		return E_FAIL;
	}

	//	Ã¢°íÁ¤º¸¸¦ DB¿¡¼­ °¡Á®¿ÀÁö ¾Ê¾ÒÀ»¶§.
	if ( !m_bServerStorage )	LoadStorageFromDB ();

	const DWORD dwChannel = pNetMsg->dwChannel;

	//	¿äÃ»ÇÑ ¾ÆÀÌÅÆ À¯È¿¼º °Ë»ç.
	SINVENITEM *pInvenItem = m_cStorage[dwChannel].GetItem ( pNetMsg->wPosX, pNetMsg->wPosY );
	if ( !pInvenItem )
	{
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsg_fb);
		return S_FALSE;
	}

	//	¼Õ¿¡ µç ¾ÆÀÌÅÆÀÌ ÀÖÀ»¶§.
	if ( VALID_HOLD_ITEM() )
	{
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsg_fb);
		return S_FALSE;
	}

	//	ÀÎ¹ê¿¡ ÀÖ´ø ¾ÆÀÌÅÆ ¹é¾÷.
	SINVENITEM sInven_BackUp = *pInvenItem;
	SITEM* pInvenData = GLItemMan::GetInstance().GetItem ( sInven_BackUp.sItemCustom.sNativeID );
	if ( !pInvenData ) return S_FALSE;

	//	Note :¾ÆÀÌÅÛÀÇ ¼ÒÀ¯ ÀÌÀü °æ·Î ±â·Ï.
	//
	GLITEMLMT::GetInstance().ReqItemRoute ( sInven_BackUp.sItemCustom, ID_USER, m_dwUserID, ID_CHAR, m_dwCharID, EMITEM_ROUTE_CHAR, sInven_BackUp.sItemCustom.wTurnNum );

	//	ÀÎ¹ê¿¡¼­ »©³¾ ¾ÆÀÌÅÆÀ» »èÁ¦.
	m_cStorage[dwChannel].DeleteItem ( sInven_BackUp.wPosX, sInven_BackUp.wPosY );

	
	{
		char szTempChar[256] = {0,};
		string str;
		sprintf( szTempChar, ",[%s][%s], ¶Í¹äÍà·çÁ¨Ò¡ÅçÍ¡à¡ÍÃì %02d_%02d, %s (%d/%d), GenNum(%d)", m_szUID, m_szName, 
							pInvenData->sBasicOp.sNativeID.wMainID,
							pInvenData->sBasicOp.sNativeID.wSubID,
							pInvenData->GetName(),
							sInven_BackUp.sItemCustom.wTurnNum,
							pInvenData->sDrugOp.wPileNum,
							sInven_BackUp.sItemCustom.lnGenNum );
		str = szTempChar;

		CString strName;
		strName.Format ( "%d.csv",m_dwUserID );
		AuditEvent("\xC3\xD2\xC2\xA1\xD2\xC3\xC5\xE7\xCD\xA1\xE0\xA1\xCD\xC3\xEC","%s",str.c_str());
        CDebugSet::ToFileWithTime ( strName.GetString(),"%s", str.c_str() );
	}

	//	ÀÎ¹ê¿¡ ÀÖ¾ú´ø ¾ÆÀÌÅÆÀ» ¼Õ¿¡ µë.
	HOLD_ITEM ( sInven_BackUp.sItemCustom );

	//	[ÀÚ½Å¿¡°Ô] ¸Þ½ÃÁö ¹ß»ý.	- Ã¢°í¿¡¼­ ¾ÆÀÌÅÆ »èÁ¦.
	GLMSG::SNETPC_STORAGE_DELETE NetMsg;
	NetMsg.dwChannel = dwChannel;
	NetMsg.wPosX = sInven_BackUp.wPosX;
	NetMsg.wPosY = sInven_BackUp.wPosY;
	GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsg);

	//	[ÀÚ½Å¿¡°Ô] ÀÎ¹ê¿¡ ÀÖ¾ú´ø ¾ÆÀÌÅÆÀ» ¼Õ¿¡ µë.
	GLMSG::SNETPC_PUTON_UPDATE NetMsg_PutOn;
	NetMsg_PutOn.emSlot = SLOT_HOLD;
	NetMsg_PutOn.sItemCustom = sInven_BackUp.sItemCustom;
	GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsg_PutOn);

	return S_OK;
}

// *****************************************************
// Desc: Ã¢°í¿¡ ¾ÆÀÌÅÛ µé±â ³õ±â º´ÇÕ (È®Àå±â´É)
// *****************************************************
HRESULT GLChar::MsgReqStorageExHold ( NET_MSG_GENERIC* nmg )
{
	GLMSG::SNETPC_REQ_STORAGE_EX_HOLD *pNetMsg = (GLMSG::SNETPC_REQ_STORAGE_EX_HOLD *) nmg;
	static GLMSG::SNETPC_REQ_HOLD_FB NetMsg_fb(NET_MSG_GCTRL_REQ_STORAGE_EX_HOLD,EMHOLD_FB_OFF);

	if ( pNetMsg->dwChannel >= EMSTORAGE_CHANNEL )
	{
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsg_fb);
		return E_FAIL;
	}

	/*dmk14 storage control*/
	if( !RANPARAM::bStorageItemTransfer )		return E_FAIL;

	if ( !m_bUsedStorageCard )
	{
		// Ã¢°íÁö±â À¯È¿¼º Ã¼Å©
		PGLCROW pCrow = m_pLandMan->GetCrow ( pNetMsg->dwNPCID );
		if ( !pCrow )					return E_FAIL;

		float fDist = D3DXVec3Length ( &D3DXVECTOR3(m_vPos-pCrow->GetPosition()) );
		float fTalkRange = (float) (pCrow->GetBodyRadius() + GETBODYRADIUS() + 30);
		float fTalkableDis = fTalkRange + 20;

		if ( fDist>fTalkableDis )		return E_FAIL;
	}

	if ( !IsKEEP_STORAGE(pNetMsg->dwChannel) )
	{
		NetMsg_fb.emHoldFB = EMHOLD_FB_NONKEEPSTORAGE;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsg_fb);
		return S_FALSE;
	}

	//	Ã¢°íÁ¤º¸¸¦ DB¿¡¼­ °¡Á®¿ÀÁö ¾Ê¾ÒÀ»¶§.
	if ( !m_bServerStorage )	LoadStorageFromDB ();

	const DWORD dwChannel = pNetMsg->dwChannel;

	if ( !VALID_HOLD_ITEM() )
	{
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsg_fb);
		return S_FALSE;
	}

#if defined(VN_PARAM) //vietnamtest%%%
	if ( GET_HOLD_ITEM().bVietnamGainItem  )	return S_FALSE;
#endif

	SITEM *pITEM = GLItemMan::GetInstance().GetItem ( GET_HOLD_ITEM().sNativeID );
	if ( !pITEM )		return false;
	
	//	°Å·¡¿É¼Ç
	/*item wrapper, Juver, 2018/01/12 */
	if ( !pITEM->sBasicOp.IsEXCHANGE() && pITEM->sBasicOp.emItemType != ITEM_WRAPPER_BOX )		return FALSE;

	/*dmk14 disable trade on costume items non trade*/
	SITEM *pItemDisguise = GLItemMan::GetInstance().GetItem ( GET_HOLD_ITEM().nidDISGUISE );
	if ( pItemDisguise && pItemDisguise->sBasicOp.IsEVENT() )								return FALSE;
	
	SINVENITEM *pInvenItem = m_cStorage[dwChannel].GetItem ( pNetMsg->wPosX, pNetMsg->wPosY );
	if ( !pInvenItem )
	{
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsg_fb);
		return S_FALSE;
	}

	SINVENITEM sInven_BackUp = *pInvenItem;		//	ÀÎ¹ê¿¡ ÀÖ´ø ¾ÆÀÌÅÆ ¹é¾÷.
	
	WORD wPosX = sInven_BackUp.wPosX;			//	¾ÆÀÌÅÆ À§Ä¡.
	WORD wPosY = sInven_BackUp.wPosY;

	SITEMCUSTOM sItemHold = GET_HOLD_ITEM();	//	¼Õ¿¡ µç ¾ÆÀÌÅÆ ¹é¾÷.

	SITEM* pInvenData = GLItemMan::GetInstance().GetItem ( sInven_BackUp.sItemCustom.sNativeID );
	SITEM* pHoldData = GLItemMan::GetInstance().GetItem ( sItemHold.sNativeID );
	if ( !pInvenData || !pHoldData )	return S_FALSE;

	//	Note : º´ÇÕ ÇÒ¼ö ÀÖ´Â ¾ÆÀÌÅÛÀÎÁö Á¡°Ë.
	bool bMERGE(false);
	bMERGE = (pInvenData->sBasicOp.sNativeID==pHoldData->sBasicOp.sNativeID);
	if (bMERGE)	bMERGE = ( pInvenData->ISPILE() );
	if (bMERGE) bMERGE = ( sItemHold.wTurnNum<pInvenData->sDrugOp.wPileNum );
	if (bMERGE) bMERGE = ( sInven_BackUp.sItemCustom.wTurnNum<pInvenData->sDrugOp.wPileNum );
	if ( bMERGE )
	{
		WORD wTurnNum = sInven_BackUp.sItemCustom.wTurnNum + sItemHold.wTurnNum;
		
		if ( wTurnNum <= pInvenData->sDrugOp.wPileNum )
		{
			//	Note : °ãÄ§ ¼ö Á¶Á¤.
			pInvenItem->sItemCustom.wTurnNum = wTurnNum;
			{
				char szTempChar[256] = {0,};
				string str;
				sprintf( szTempChar, ",[%s][%s], ÃÇÁäÍà·çÁã¹ÅçÍ¡à¡ÍÃì %02d_%02d, %s x(%d/%d), GenNum(%d),", m_szUID, m_szName, 
										sItemHold.sNativeID.wMainID,
										sItemHold.sNativeID.wSubID,
										pHoldData->GetName(),
										sItemHold.wTurnNum,
										pHoldData->sDrugOp.wPileNum,
										sItemHold.lnGenNum);
				str = szTempChar;
		
				
				sprintf( szTempChar, " to Item %02d_%02d, %s, x(%d/%d), GenNum(%d)",
										sInven_BackUp.sItemCustom.sNativeID.wMainID,
										sInven_BackUp.sItemCustom.sNativeID.wSubID,
										pInvenData->GetName(),
										sInven_BackUp.sItemCustom.wTurnNum,
										pInvenData->sDrugOp.wPileNum,
										sInven_BackUp.sItemCustom.lnGenNum );
				str += szTempChar;
		
				CString strName;
				strName.Format ( "%d.csv",m_dwUserID );
				AuditEvent("\xC3\xD2\xC2\xA1\xD2\xC3\xC5\xE7\xCD\xA1\xE0\xA1\xCD\xC3\xEC","%s",str.c_str());
        CDebugSet::ToFileWithTime ( strName.GetString(),"%s", str.c_str() );
			}

			//	Note : µé°í ÀÖ´Â ¾ÆÀÌÅÛ Áö¿ò.
			RELEASE_HOLD_ITEM();

			//	Note : Ã¢°í ¾ÆÀÌÅÛ ¾÷µ¥ÀÌÆ®.
			GLMSG::SNETPC_STORAGE_DRUG_UPDATE NetMsgStorageUpdate;
			NetMsgStorageUpdate.dwChannel = dwChannel;
			NetMsgStorageUpdate.wPosX = pNetMsg->wPosX;
			NetMsgStorageUpdate.wPosY = pNetMsg->wPosY;
			NetMsgStorageUpdate.wTurnNum = wTurnNum;
			GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgStorageUpdate);
		
			//	Note : Å¬¶óÀÌ¾ðÆ®¿¡ µé°í ÀÖ´Â ¾ÆÀÌÅÛ Áö¿ò.
			GLMSG::SNETPC_PUTON_RELEASE NetMsg_ReleaseHold(SLOT_HOLD);
			GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsg_ReleaseHold);
		}
		else
		{
			WORD wSplit = wTurnNum - pInvenData->sDrugOp.wPileNum;
			
			//	±âÁ¸ ¾ÆÀÌÅÛ °¹¼ö º¯°æ. ( ²ËÃ¤¿ò. )
			pInvenItem->sItemCustom.wTurnNum = pInvenData->sDrugOp.wPileNum;

			//	¼Õ¿¡ µé°í ÀÖ´ø ¾ÆÀÌÅÛ º¯°æ. ( °¹¼ö ÁÙÀÓ. )
			sItemHold.wTurnNum = wSplit;
			HOLD_ITEM ( sItemHold );

			//	Note : ¼Õ¿¡µç ¾ÆÀÌÅÛ º¯°æ.
			GLMSG::SNETPC_PUTON_UPDATE NetMsgPutOn;
			NetMsgPutOn.emSlot = SLOT_HOLD;
			NetMsgPutOn.sItemCustom = sItemHold;
			GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgPutOn);

			//	Note : Ã¢°í ¾ÆÀÌÅÛ ¾÷µ¥ÀÌÆ®.
			GLMSG::SNETPC_STORAGE_DRUG_UPDATE NetMsgStorageItem;
			NetMsgStorageItem.dwChannel = pNetMsg->dwChannel;
			NetMsgStorageItem.wPosX = pNetMsg->wPosX;
			NetMsgStorageItem.wPosY = pNetMsg->wPosY;
			NetMsgStorageItem.wTurnNum = pInvenItem->sItemCustom.wTurnNum;
			GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgStorageItem);
		}

		return S_OK;
	}

	{
		char szTempChar[256] = {0,};
		string str;
		sprintf( szTempChar, ",[%s][%s], ½Ò¡äÍà·çÁà¢éÒÅçÍ¡à¡ÍÃì %02d_%02d, %s x(%d/%d), GenNum(%d),", m_szUID, m_szName, 
								sItemHold.sNativeID.wMainID,
								sItemHold.sNativeID.wSubID,
								pHoldData->GetName(),
								sItemHold.wTurnNum,
								pHoldData->sDrugOp.wPileNum,
								sItemHold.lnGenNum);
		str = szTempChar;
		
		sprintf( szTempChar, " ¶Í¹äÍà·çÁ¨Ò¡ÅçÍ¡à¡ÍÃì %02d_%02d, %s x(%d/%d), GenNum(%d)",
								sInven_BackUp.sItemCustom.sNativeID.wMainID,
								sInven_BackUp.sItemCustom.sNativeID.wSubID,
								pInvenData->GetName(),
								sInven_BackUp.sItemCustom.wTurnNum,
								pInvenData->sDrugOp.wPileNum,
								sInven_BackUp.sItemCustom.lnGenNum );
		str += szTempChar;

		CString strName;
		strName.Format ( "%d.csv",m_dwUserID );
		AuditEvent("\xC3\xD2\xC2\xA1\xD2\xC3\xC5\xE7\xCD\xA1\xE0\xA1\xCD\xC3\xEC","%s",str.c_str());
        CDebugSet::ToFileWithTime ( strName.GetString(),"%s", str.c_str() );
	}

	//	Ã¢°í ÀÖ´ø ¾ÆÀÌÅÆ »èÁ¦.
	BOOL bOk = m_cStorage[dwChannel].DeleteItem ( sInven_BackUp.wPosX, sInven_BackUp.wPosY );

	//	Note : Á¾Àü ¼Õ¿¡µç ¾ÆÀÌÅÆ°ú µé·Á´Â ¾ÆÀÌÅÆÀÇ Å©±â°¡ Æ²¸± °æ¿ì.
	//	µé°í ÀÖ´Â ¾ÆÀÌÅÆÀÌ µé¾î°¥ °ø°£À» Ã£´Â´Ù.
	if ( !pInvenData->SAME_INVENSIZE ( *pHoldData ) )
	{
		//	µ¿ÀÏÀ§Ä¡¿¡ ³ÖÀ»¼ö ÀÖ´ÂÁö °Ë»ç.
		BOOL bOk = m_cStorage[dwChannel].IsInsertable ( pHoldData->sBasicOp.wInvenSizeX, pHoldData->sBasicOp.wInvenSizeY, wPosX, wPosY );
		if ( !bOk )
		{
			//	µé°íÀÖ´ø ¾ÆÀÌÅÆ ÀÎ¹ê¿¡ ³ÖÀ» °ø°£ÀÌ ÀÖ´ÂÁö °Ë»ö.
			bOk = m_cStorage[dwChannel].FindInsrtable ( pHoldData->sBasicOp.wInvenSizeX, pHoldData->sBasicOp.wInvenSizeY, wPosX, wPosY );
			if ( !bOk )
			{
				//	roll-back : ÀÎ¹ê¿¡¼­ »èÁ¦Çß´ø ¾ÆÀÌÅÆÀ» ´Ù½Ã ³ÖÀ½.
				m_cStorage[dwChannel].InsertItem ( sInven_BackUp.sItemCustom, sInven_BackUp.wPosX, sInven_BackUp.wPosY );

				return S_FALSE;
			}
		}
	}

	//	µé°íÀÖ´ø ¾ÆÀÌÅÆ ÀÎ¹ê¿¡ ³ÖÀ½.
	m_cStorage[dwChannel].InsertItem ( sItemHold, wPosX, wPosY );
	SINVENITEM *pINSERTITEM = m_cStorage[dwChannel].GetItem(wPosX,wPosY);
	if ( !pINSERTITEM )
	{
		CDebugSet::ToLogFile ( "error MsgReqStorageExHold(), sItemHold, id(%d,%d) to pos(%d,%d)",
			sItemHold.sNativeID.wMainID, sItemHold.sNativeID.wSubID, wPosX, wPosY );
		return S_FALSE;
	}

	//	Note :¾ÆÀÌÅÛÀÇ ¼ÒÀ¯ ÀÌÀü °æ·Î ±â·Ï.
	//
	GLITEMLMT::GetInstance().ReqItemRoute ( sItemHold, ID_CHAR, m_dwCharID, ID_USER, m_dwUserID, EMITEM_ROUTE_USERINVEN, sItemHold.wTurnNum );

	//	ÀÎ¹ê¿¡ ÀÖ¾ú´ø ¾ÆÀÌÅÆÀ» ¼Õ¿¡ µë.
	HOLD_ITEM ( sInven_BackUp.sItemCustom );

	//	Note :¾ÆÀÌÅÛÀÇ ¼ÒÀ¯ ÀÌÀü °æ·Î ±â·Ï.
	//
	GLITEMLMT::GetInstance().ReqItemRoute ( sInven_BackUp.sItemCustom, ID_USER, m_dwUserID, ID_CHAR, m_dwCharID, EMITEM_ROUTE_CHAR, sInven_BackUp.sItemCustom.wTurnNum );

	//	[ÀÚ½Å¿¡°Ô] ÀÎ¹ê¿¡ ÀÖ´ø ¾ÆÀÌÅÆ »èÁ¦, ¹× ¾ÆÀÌÅÆ »ðÀÔ.
	GLMSG::SNETPC_STORAGE_DEL_AND_INSERT NetMsg_Del_Insert;
	NetMsg_Del_Insert.dwChannel = dwChannel;
	NetMsg_Del_Insert.wDelX = sInven_BackUp.wPosX;					//	»èÁ¦µÉ ¾ÆÀÌÅÆ.
	NetMsg_Del_Insert.wDelY = sInven_BackUp.wPosY;
	if ( pINSERTITEM )	NetMsg_Del_Insert.sInsert = *pINSERTITEM;	//	»ðÀÔµÇ´Â ¾ÆÀÌÅÆ.
	GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsg_Del_Insert);

	//	[ÀÚ½Å¿¡°Ô] ÀÎ¹ê¿¡ ÀÖ¾ú´ø ¾ÆÀÌÅÆÀ» ¼Õ¿¡ µë.
	GLMSG::SNETPC_PUTON_UPDATE NetMsg_PutOn;
	NetMsg_PutOn.emSlot = SLOT_HOLD;
	NetMsg_PutOn.sItemCustom = sInven_BackUp.sItemCustom;
	GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsg_PutOn);

	return S_OK;
}

// *****************************************************
// Desc: ¼Õ¿¡µç ¾ÆÀÌÅÛ Ã¢°í¿¡ ³õ±â
// *****************************************************
HRESULT GLChar::MsgReqHoldToStorage ( NET_MSG_GENERIC* nmg )
{
	GLMSG::SNETPC_REQ_HOLD_TO_STORAGE *pNetMsg = (GLMSG::SNETPC_REQ_HOLD_TO_STORAGE *) nmg;
	static GLMSG::SNETPC_REQ_HOLD_FB NetMsg_fb(NET_MSG_GCTRL_REQ_HOLD_TO_STORAGE,EMHOLD_FB_OFF);

	if ( pNetMsg->dwChannel >= EMSTORAGE_CHANNEL )
	{
		NetMsg_fb.emHoldFB = EMHOLD_FB_NONKEEPSTORAGE;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsg_fb);
		return E_FAIL;
	}

	/*dmk14 storage control*/
	if( !RANPARAM::bStorageItemTransfer )		return E_FAIL;

	if ( !m_bUsedStorageCard )
	{
		// Ã¢°íÁö±â À¯È¿¼º Ã¼Å©
		PGLCROW pCrow = m_pLandMan->GetCrow ( pNetMsg->dwNPCID );
		if ( !pCrow )					return E_FAIL;

		float fDist = D3DXVec3Length ( &D3DXVECTOR3(m_vPos-pCrow->GetPosition()) );
		float fTalkRange = (float) (pCrow->GetBodyRadius() + GETBODYRADIUS() + 30);
		float fTalkableDis = fTalkRange + 20;

		if ( fDist>fTalkableDis )		return E_FAIL;
	}

	if ( !IsKEEP_STORAGE(pNetMsg->dwChannel) )
	{
		NetMsg_fb.emHoldFB = EMHOLD_FB_NONKEEPSTORAGE;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsg_fb);
		return S_FALSE;
	}

	//	Ã¢°íÁ¤º¸¸¦ DB¿¡¼­ °¡Á®¿ÀÁö ¾Ê¾ÒÀ»¶§.
	if ( !m_bServerStorage )	LoadStorageFromDB ();

	const DWORD dwChannel = pNetMsg->dwChannel;

	if ( !VALID_HOLD_ITEM() )
	{
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsg_fb);
		return S_FALSE;
	}

#if defined(VN_PARAM) //vietnamtest%%%
	if ( GET_HOLD_ITEM().bVietnamGainItem  )	return FALSE;
#endif

	SITEM* pHoldData = GLItemMan::GetInstance().GetItem ( GET_HOLD_ITEM().sNativeID );
	if ( !pHoldData )
	{
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsg_fb);
		return E_FAIL;
	}

	//	°Å·¡¿É¼Ç
	/*item wrapper, Juver, 2018/01/12 */
	if ( !pHoldData->sBasicOp.IsEXCHANGE() && pHoldData->sBasicOp.emItemType != ITEM_WRAPPER_BOX )		return FALSE;

	/*dmk14 disable trade on costume items non trade*/
	SITEM *pItemDisguise = GLItemMan::GetInstance().GetItem ( GET_HOLD_ITEM().nidDISGUISE );
	if ( pItemDisguise && pItemDisguise->sBasicOp.IsEVENT() )								return FALSE;

	// ÆÖÄ«µåÀÏ°æ¿ì ÆÖÀÌ È°µ¿ÁßÀÌ¸é
	if ( pHoldData->sBasicOp.emItemType == ITEM_PET_CARD )
	{
		PGLPETFIELD pMyPet = GLGaeaServer::GetInstance().GetPET ( m_dwPetGUID );
		if ( pMyPet && pMyPet->IsValid () && pMyPet->m_dwPetID == GET_HOLD_ITEM().dwPetID )	return FALSE;
	}


	BOOL bOk = m_cStorage[dwChannel].IsInsertable ( pHoldData->sBasicOp.wInvenSizeX, pHoldData->sBasicOp.wInvenSizeY, pNetMsg->wPosX, pNetMsg->wPosY );
	if ( !bOk )
	{
		//	ÀÎ¹êÀÌ °¡µæÂþÀ½.
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsg_fb);
		return E_FAIL;
	}
	
	{
		char szTempChar[256] = {0,};
		string str;
		sprintf( szTempChar, ",[%s][%s], ½Ò¡äÍà·çÁà¢éÒÅçÍ¡à¡ÍÃì %02d_%02d, %s x(%d), GenNum(%d) ", m_szUID, m_szName, 
							pHoldData->sBasicOp.sNativeID.wMainID,
							pHoldData->sBasicOp.sNativeID.wSubID,
							pHoldData->GetName(),
							GET_HOLD_ITEM().wTurnNum,
							GET_HOLD_ITEM().lnGenNum );
		str = szTempChar;

		if ( pHoldData->ISPILE() )
		{
			sprintf( szTempChar, " Maximum Quantity : %d", pHoldData->sDrugOp.wPileNum );
			str += szTempChar;
		}

		CString strName;
		strName.Format ( "%d.csv",m_dwUserID );
		AuditEvent("\xC3\xD2\xC2\xA1\xD2\xC3\xC5\xE7\xCD\xA1\xE0\xA1\xCD\xC3\xEC","%s",str.c_str());
        CDebugSet::ToFileWithTime ( strName.GetString(),"%s", str.c_str() );
	}

	//	µé°íÀÖ´ø ¾ÆÀÌÅÆ ÀÎ¹ê¿¡ ³ÖÀ½.
	m_cStorage[dwChannel].InsertItem ( GET_HOLD_ITEM(), pNetMsg->wPosX, pNetMsg->wPosY );

	//	Note :¾ÆÀÌÅÛÀÇ ¼ÒÀ¯ ÀÌÀü °æ·Î ±â·Ï.
	//
	GLITEMLMT::GetInstance().ReqItemRoute ( GET_HOLD_ITEM(), ID_CHAR, m_dwCharID, ID_USER, m_dwUserID, EMITEM_ROUTE_USERINVEN, GET_HOLD_ITEM().wTurnNum );

	//	¼º°ø½Ã ¾ÆÀÌÅÆ Á¦°Å.
	RELEASE_HOLD_ITEM ();

	//	[ÀÚ½Å¿¡°Ô] ÀÎ¹ê¿¡ ¾ÆÀÌÅÆ »ðÀÔ.
	GLMSG::SNETPC_STORAGE_INSERT NetMsg_Inven_Insert;
	NetMsg_Inven_Insert.dwChannel = dwChannel;
	NetMsg_Inven_Insert.Data = *m_cStorage[dwChannel].GetItem(pNetMsg->wPosX,pNetMsg->wPosY);
	GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsg_Inven_Insert);

	//	[ÀÚ½Å¿¡°Ô] ¼Õ ÀÖ¾ú´ø ¾ÆÀÌÅÆ Á¦°Å.
	GLMSG::SNETPC_PUTON_RELEASE NetMsg_ReleaseHold(SLOT_HOLD);
	GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsg_ReleaseHold);

	return S_OK;
}

// *****************************************************
// Desc: µ· ¸Ã±â±â
// *****************************************************
HRESULT GLChar::MsgReqStorageSaveMoney ( NET_MSG_GENERIC* nmg )
{
	GLMSG::SNETPC_REQ_STORAGE_SAVE_MONEY *pNetMsg = (GLMSG::SNETPC_REQ_STORAGE_SAVE_MONEY *)nmg;

	/*dmk14 storage control*/
	if( !RANPARAM::bStorageMoneyTransfer )			return S_FALSE;

	if ( pNetMsg->lnMoney < 0 )				return S_FALSE;
	if ( m_lnMoney < pNetMsg->lnMoney )		return S_FALSE;

	if ( !m_bUsedStorageCard )
	{
		// Ã¢°íÁö±â À¯È¿¼º Ã¼Å©
		PGLCROW pCrow = m_pLandMan->GetCrow ( pNetMsg->dwNPCID );
		if ( !pCrow )					return E_FAIL;

		float fDist = D3DXVec3Length ( &D3DXVECTOR3(m_vPos-pCrow->GetPosition()) );
		float fTalkRange = (float) (pCrow->GetBodyRadius() + GETBODYRADIUS() + 30);
		float fTalkableDis = fTalkRange + 20;

		if ( fDist>fTalkableDis )		return E_FAIL;
	}

	CheckMoneyUpdate( m_lnMoney, pNetMsg->lnMoney, FALSE, "Storage Save Money." );
	m_bMoneyUpdate = TRUE;
	m_bStorageMoneyUpdate = TRUE;
	
	
	{
		char szTempChar[256] = {0,};
		string str;
		sprintf( szTempChar, ",[%s][%s] %s,", m_szUID, m_szName, "½Ò¡à§Ô¹à¢éÒÅçÍ¡à¡ÍÃì," );
		str = szTempChar;
		
		if( pNetMsg->lnMoney < 0 )
		{
			str += " Not Correct Update Money Value!!";
		}

		sprintf( szTempChar, " Current Money %I64d, Update Money %I64d Money In, Current Storage Money %I64d, Update Storage Money %I64d Money In!!", m_lnMoney, m_lnMoney - pNetMsg->lnMoney,m_lnStorageMoney, m_lnStorageMoney + pNetMsg->lnMoney );
		str += szTempChar;

		CString strName;
		strName.Format ( "%d.csv",GetUserID() );
		AuditEvent("\xC3\xD2\xC2\xA1\xD2\xC3\xC5\xE7\xCD\xA1\xE0\xA1\xCD\xC3\xEC","%s",str.c_str());
        CDebugSet::ToFileWithTime ( strName.GetString(),"%s", str.c_str() );
	}

	m_lnMoney -= pNetMsg->lnMoney;
	m_lnStorageMoney += pNetMsg->lnMoney;

	//	Note : ±Ý¾× ·Î±×.
	//
	GLITEMLMT::GetInstance().ReqMoneyExc ( ID_CHAR, m_dwCharID, ID_USER, 0, m_lnMoney, EMITEM_ROUTE_CHAR );
	GLITEMLMT::GetInstance().ReqMoneyExc ( ID_CHAR, m_dwCharID, ID_USER, m_dwUserID, pNetMsg->lnMoney, EMITEM_ROUTE_USERINVEN );

	//	Note : Å¬¶óÀÌ¾ðÆ®¿¡ µ· ¾×¼ö º¯È­¸¦ ¾Ë·ÁÁÜ.
	GLMSG::SNETPC_UPDATE_MONEY NetMsg;
	NetMsg.lnMoney = m_lnMoney;
	GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsg);

	//	Note : Å¬¶óÀÌ¾ðÆ®¿¡ µ· ¾×¼ö º¯È­¸¦ ¾Ë·ÁÁÜ.
	GLMSG::SNETPC_REQ_STORAGE_UPDATE_MONEY NetMsgStorage;
	NetMsgStorage.lnMoney = m_lnStorageMoney;
	GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgStorage);

	return S_OK;
}

// *****************************************************
// Desc: µ· Ã£±â
// *****************************************************
HRESULT GLChar::MsgReqStorageDrawMoney ( NET_MSG_GENERIC* nmg )
{
	GLMSG::SNETPC_REQ_STORAGE_DRAW_MONEY *pNetMsg = (GLMSG::SNETPC_REQ_STORAGE_DRAW_MONEY *)nmg;

	/*dmk14 storage control*/
	if( !RANPARAM::bStorageMoneyGet )			return S_FALSE;

	LONGLONG lnMoney = pNetMsg->lnMoney;
	if ( lnMoney < 0 )						return S_FALSE;
	if ( m_lnStorageMoney < lnMoney )		return S_FALSE;

	if ( !m_bUsedStorageCard )
	{
		// Ã¢°íÁö±â À¯È¿¼º Ã¼Å©
		PGLCROW pCrow = m_pLandMan->GetCrow ( pNetMsg->dwNPCID );
		if ( !pCrow )					return E_FAIL;

		float fDist = D3DXVec3Length ( &D3DXVECTOR3(m_vPos-pCrow->GetPosition()) );
		float fTalkRange = (float) (pCrow->GetBodyRadius() + GETBODYRADIUS() + 30);
		float fTalkableDis = fTalkRange + 20;

		if ( fDist>fTalkableDis )		return E_FAIL;
	}

	CheckMoneyUpdate( m_lnMoney, lnMoney, TRUE, "Storage Draw Money." );
	m_bMoneyUpdate = TRUE;
	m_bStorageMoneyUpdate = TRUE;
	
	
	{
		char szTempChar[256] = {0,};
		string str;
		sprintf( szTempChar, ",[%s][%s] %s,", m_szUID, m_szName, "¶Í¹à§Ô¹¨Ò¡ÅçÍ¡à¡ÍÃì," );
		str = szTempChar;
		
		if( pNetMsg->lnMoney < 0 )
		{
			str += " Not Correct Update Money Value!!";
		}

		sprintf( szTempChar, " Current Money %I64d, Update Money %I64d Money Out, Current Storage Money %I64d,  Update Storage Money %I64d Money Out!!", m_lnMoney, m_lnMoney + pNetMsg->lnMoney,m_lnStorageMoney, m_lnStorageMoney - pNetMsg->lnMoney );
		str += szTempChar;

		CString strName;
		strName.Format ( "%d.csv",GetUserID() );
		AuditEvent("\xC3\xD2\xC2\xA1\xD2\xC3\xC5\xE7\xCD\xA1\xE0\xA1\xCD\xC3\xEC","%s",str.c_str());
        CDebugSet::ToFileWithTime ( strName.GetString(),"%s", str.c_str() );
	}

	m_lnMoney += lnMoney;
	m_lnStorageMoney -= lnMoney;

	//	Note : ±Ý¾× ·Î±×.
	//
	GLITEMLMT::GetInstance().ReqMoneyExc ( ID_CHAR, m_dwCharID, ID_USER, 0, m_lnMoney, EMITEM_ROUTE_CHAR );
	GLITEMLMT::GetInstance().ReqMoneyExc ( ID_CHAR, m_dwCharID, ID_USER, m_dwUserID, -lnMoney, EMITEM_ROUTE_USERINVEN );

	//	Note : Å¬¶óÀÌ¾ðÆ®¿¡ µ· ¾×¼ö º¯È­¸¦ ¾Ë·ÁÁÜ.
	GLMSG::SNETPC_UPDATE_MONEY NetMsg;
	NetMsg.lnMoney = m_lnMoney;
	GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsg);

	//	Note : Å¬¶óÀÌ¾ðÆ®¿¡ µ· ¾×¼ö º¯È­¸¦ ¾Ë·ÁÁÜ.
	GLMSG::SNETPC_REQ_STORAGE_UPDATE_MONEY NetMsgStorage;
	NetMsgStorage.lnMoney = m_lnStorageMoney;
	GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgStorage);

	return S_OK;
}

// *****************************************************
// Desc: ¼Ò¸ð¼º ¾ÆÀÌÅÛ °³¼ö ºÐ¸®
// *****************************************************
HRESULT GLChar::MsgReqStorageSplit ( NET_MSG_GENERIC* nmg )
{
	GLMSG::SNETPC_REQ_STORAGE_SPLIT *pNetMsg = (GLMSG::SNETPC_REQ_STORAGE_SPLIT *)nmg;
	static GLMSG::SNETPC_REQ_HOLD_FB NetMsg_fb(NET_MSG_GCTRL_REQ_HOLD_TO_STORAGE,EMHOLD_FB_OFF);
	
	BOOL bOk(FALSE);
	if ( EMSTORAGE_CHANNEL <= pNetMsg->dwChannel )		return E_FAIL;

	if ( !IsKEEP_STORAGE (pNetMsg->dwChannel) )
	{
		NetMsg_fb.emHoldFB = EMHOLD_FB_NONKEEPSTORAGE;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsg_fb);
		return E_FAIL;
	}

	if ( !m_bUsedStorageCard )
	{
		// Ã¢°íÁö±â À¯È¿¼º Ã¼Å©
		PGLCROW pCrow = m_pLandMan->GetCrow ( pNetMsg->dwNPCID );
		if ( !pCrow )					return E_FAIL;

		float fDist = D3DXVec3Length ( &D3DXVECTOR3(m_vPos-pCrow->GetPosition()) );
		float fTalkRange = (float) (pCrow->GetBodyRadius() + GETBODYRADIUS() + 30);
		float fTalkableDis = fTalkRange + 20;

		if ( fDist>fTalkableDis )		return E_FAIL;
	}

	GLInventory &sInventory = m_cStorage[pNetMsg->dwChannel];

	//	Note : ºÐ¸® ¿äÃ» ¾ÆÀÌÅÛ Ã£À½.
	SINVENITEM* pInvenItem = sInventory.FindPosItem ( pNetMsg->wPosX, pNetMsg->wPosY );
	if ( !pInvenItem )									return E_FAIL;

	//	Note : ¾ÆÀÌÅÛ Á¤º¸ °¡Á®¿À±â.
	SITEM* pItem = GLItemMan::GetInstance().GetItem ( pInvenItem->sItemCustom.sNativeID );
	if ( !pItem )										return E_FAIL;

	//	Note : ºÐ¸® °¡´ÉÇÑ ¾ÆÀÌÅÛÀÎÁö Á¡°Ë.
	bool bSPLIT(false);
	bSPLIT = ( pItem->ISPILE() );
	if ( !bSPLIT )													return E_FAIL;
	if ( pNetMsg->wSplit < 1 )										return E_FAIL;
	if ( pInvenItem->sItemCustom.wTurnNum <= pNetMsg->wSplit  )		return E_FAIL;

	//	Note : ¿øº» ¾ÆÀÌÅÛÀÇ º¯È­µÈ °¹¼ö.
	WORD wORGIN_SPLIT = pInvenItem->sItemCustom.wTurnNum - pNetMsg->wSplit;

	//	Note : ºÐ¸®µÇ¾î »õ·Î »ý±â´Â ¾ÆÀÌÅÛ.
	SITEMCUSTOM sNEW_ITEM = pInvenItem->sItemCustom;
	sNEW_ITEM.wTurnNum = pNetMsg->wSplit;

	//	Note : »õ·Î »ý±â´Â ¾ÆÀÌÅÛ À§Ä¡ Ã£±â.
	WORD wInvenPosX(0), wInvenPosY(0);
	bOk = sInventory.FindInsrtable ( pItem->sBasicOp.wInvenSizeX, pItem->sBasicOp.wInvenSizeY, wInvenPosX, wInvenPosY );
	if ( !bOk )	return E_FAIL;

	//	Note : »õ·Î »ý±ä ¾ÆÀÌÅÛ ³Ö±â.
	bOk = sInventory.InsertItem ( sNEW_ITEM, wInvenPosX, wInvenPosY );
	if ( !bOk )											return E_FAIL;

	//	Note : »õ·Î »ý±ä ¾ÆÀÌÅÛ Á¤º¸ °¡Á®¿À±â.
	SINVENITEM* pNewItem = sInventory.GetItem ( wInvenPosX, wInvenPosY );
	if ( !bOk )											return E_FAIL;

	//	Note : ¿øº» ¾ÆÀÌÅÛÀÇ °¹¼ö º¯°æ ½ÃÅ´.
	pInvenItem->sItemCustom.wTurnNum = wORGIN_SPLIT;

	//	Note : ÀÎº¥¿¡ »õ·Î ºÐ¸®µÇ¾î µé¾î °¡´Â ¾ÆÀÌÅÛ.
	GLMSG::SNETPC_STORAGE_INSERT NetMsgNew;
	NetMsgNew.dwChannel = pNetMsg->dwChannel;
	NetMsgNew.Data = *pNewItem;
	GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgNew);

	//	Note : ¿øº» ¾ÆÀÌÅÛ °¹¼ö º¯°æ.
	GLMSG::SNETPC_STORAGE_DRUG_UPDATE NetMsgStorage;
	NetMsgStorage.dwChannel = pNetMsg->dwChannel;
	NetMsgStorage.wPosX = pNetMsg->wPosX;
	NetMsgStorage.wPosY = pNetMsg->wPosY;
	NetMsgStorage.wTurnNum = wORGIN_SPLIT;
	GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgStorage);

	return S_OK;
}

