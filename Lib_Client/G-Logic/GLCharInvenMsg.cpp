#include "stdafx.h"
#include "GLMonsterHuntField.h"
#include "../../FeatureWork/AbyssInvasion/GLAbyssInvasion.h"
#include "ShopClaimStack.h"
#include "ItemUsePolicy.h"
#include "./GLChar.h"
#include "./GLGaeaServer.h"
#include "./GLItemLMT.h"
#include "./GLItemMan.h"
#include "../Lib_Engine/Common/StringUtils.h"
#include "RanFilter.h"
#include "./GLItemMixMan.h"
#include "Global260CraftPolicy.h"
#include "./GLContrlServerMsg.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

// Windows-874 labels for item ground-route logs. The existing CSV logger
// writes ANSI bytes, so these labels must match the Thai item-name encoding.
static const char* const LOG_TH_PICKUP_ITEM = "\xE0\xA1\xE7\xBA\xE4\xCD\xE0\xB7\xC1\xA8\xD2\xA1\xBE\xD7\xE9\xB9";
static const char* const LOG_TH_PICKUP_PILE_ITEM = "\xE0\xA1\xE7\xBA\xE4\xCD\xE0\xB7\xC1\xAB\xE9\xCD\xB9\xA8\xD2\xA1\xBE\xD7\xE9\xB9";
static const char* const LOG_TH_PICKUP_EX_ITEM = "\xE0\xA1\xE7\xBA\xE4\xCD\xE0\xB7\xC1\xBE\xD4\xE0\xC8\xC9\xA8\xD2\xA1\xBE\xD7\xE9\xB9";
static const char* const LOG_TH_DROP_ITEM = "\xE2\xC2\xB9\xE4\xCD\xE0\xB7\xC1\xC5\xA7\xBE\xD7\xE9\xB9";

//	Note : �?���������?�?��?.
//		2. �?�??���?�?�� �?�?
//		3. b2AGENT ������ ?���?�?�� �?���?�?���� ���?�� ��?�� �� ��? ����?�?
//			������?�� ���?�?�?���?�?���?��.
bool GLChar::DoDrugInvenItem ( WORD wPosX, WORD wPosY, bool b2AGENT )
{
	//	�?���?������ ?��.
	SINVENITEM *pINVENITEM = m_cInventory.FindPosItem ( wPosX, wPosY );
	if ( !pINVENITEM )		return false;

	//	������ ���� ������.
	SITEM* pItem = GLItemMan::GetInstance().GetItem ( pINVENITEM->sItemCustom.sNativeID );
	if ( !pItem )			return false;
	const SNATIVEID consumedID = pINVENITEM->sItemCustom.sNativeID;
	wPosX = pINVENITEM->wPosX;
	wPosY = pINVENITEM->wPosY;

	/*QItem Inven*/
	const EMITEM_TYPE consumeType=pItem->sBasicOp.emItemType;
	const bool redeemable = consumeType == ITEM_PREMIUMSET ||
		consumeType == ITEM_BOT_CARD || consumeType == ITEM_BOT_PREMIUM_CARD;
	if ( ITEMUSE::ConsumesOne(pItem->sDrugOp.bInstance != FALSE, consumeType == ITEM_QITEM, redeemable) )
	{
		pINVENITEM->sItemCustom.wTurnNum = ITEMUSE::RemainingAfterUse(pINVENITEM->sItemCustom.wTurnNum);
	
		//	Note :�������� ���� ���� ���?���?
		//
		GLITEMLMT::GetInstance().ReqItemRoute ( pINVENITEM->sItemCustom, ID_CHAR, m_dwCharID, ID_CHAR, 0, EMITEM_ROUTE_DELETE, 1 );

		if ( pINVENITEM->sItemCustom.wTurnNum==0 )
		{
			//	������ ����.
			if ( !m_cInventory.DeleteItem ( wPosX, wPosY ) ) return false;

					/*ufdev roll back v.1*/
			// ????? ???? ????? ???
			SetInventoryDirty();
			/*ufdev roll back v.1*/
			GLMSG::SNETPC_INVEN_DELETE NetMsg_Inven_Delete;
			NetMsg_Inven_Delete.wPosX = wPosX;
			NetMsg_Inven_Delete.wPosY = wPosY;
			if ( b2AGENT )	GLGaeaServer::GetInstance().SENDTOAGENT(m_dwClientID,&NetMsg_Inven_Delete);
			else			GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsg_Inven_Delete);
		}
		else
		{
			//	[�??���? �?�?������ �?��.
			GLMSG::SNETPC_INVEN_DRUG_UPDATE NetMsg_Inven_Update;
			NetMsg_Inven_Update.wPosX = wPosX;
			NetMsg_Inven_Update.wPosY = wPosY;
			NetMsg_Inven_Update.wTurnNum = pINVENITEM->sItemCustom.wTurnNum;
			SetInventoryDirty();

			if ( b2AGENT )	GLGaeaServer::GetInstance().SENDTOAGENT(m_dwClientID,&NetMsg_Inven_Update);
			else			GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsg_Inven_Update);
		}
	}


	// �����?����
	if ( pItem->sBasicOp.IsCoolTime() ) 
	{
		SetCoolTime( consumedID , pItem->sBasicOp.emCoolType );
	}

	/*activity system, Juver, 2017/11/04 */
	DoActivityUseItem( pItem->sBasicOp.sNativeID, 1 );

	return true;
}

bool GLChar::DoDrugSlotItem ( EMSLOT emSLOT,  WORD wNum )
{
	if ( emSLOT >= SLOT_TSIZE )		return false;

	SITEMCUSTOM& sSLOTITEM = m_PutOnItems[emSLOT];
	SITEM* pItem = GLItemMan::GetInstance().GetItem ( sSLOTITEM.sNativeID );
	if ( !pItem )					return false;

	// �?�?�������� ���?
	if ( pItem->ISINSTANCE() )
	{
		if ( sSLOTITEM.wTurnNum >= wNum )		sSLOTITEM.wTurnNum -= wNum;

		//	Note :�������� ���� ���� ���?���?
		//
		GLITEMLMT::GetInstance().ReqItemRoute ( sSLOTITEM, ID_CHAR, m_dwCharID, ID_CHAR, 0, EMITEM_ROUTE_DELETE, sSLOTITEM.wTurnNum );

		if ( sSLOTITEM.wTurnNum==0 )
		{
			//	HOLD ������ ����.
			RELEASE_SLOT_ITEM ( emSLOT );

			//	[�??���? ���?�?�?���?������ ����.
			GLMSG::SNETPC_PUTON_RELEASE NetMsg_Release(emSLOT);
			GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsg_Release);
		}
		else
		{
			//	[�??���? �������� �������� ?�� ����.
			GLMSG::SNETPC_PUTON_DRUG_UPDATE NetMsg_Update;
			NetMsg_Update.emSlot = emSLOT;
			NetMsg_Update.wTurnNum = sSLOTITEM.wTurnNum;
			GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsg_Update);
		}
	}
	else
	{
		//	���� �������� ���?
		GLITEMLMT::GetInstance().ReqItemRoute ( sSLOTITEM, ID_CHAR, m_dwCharID, ID_CHAR, 0, EMITEM_ROUTE_DELETE, 0 );
	}

	// �����?����
	if ( pItem->sBasicOp.IsCoolTime() ) 
	{
		SetCoolTime( sSLOTITEM.sNativeID , pItem->sBasicOp.emCoolType );
	}

	/*activity system, Juver, 2017/11/04 */
	DoActivityUseItem( pItem->sBasicOp.sNativeID, 1 );

	return true;
}

bool GLChar::IsInsertToInven ( PITEMDROP pItemDrop, bool bVietnamInven )
{
	GASSERT(pItemDrop&&"GLChar::IsItemToInven()");
	if ( !pItemDrop )	return false;

	SITEM *pItem = GLItemMan::GetInstance().GetItem(pItemDrop->sItemCustom.sNativeID);
	if ( !pItem )		return false;

	if ( pItem->ISPILE() )
	{
		WORD wINVENX = pItem->sBasicOp.wInvenSizeX;
		WORD wINVENY = pItem->sBasicOp.wInvenSizeY;

		//	��? �������� ���?
		WORD wPILENUM = pItem->sDrugOp.wPileNum;
		SNATIVEID sNID = pItem->sBasicOp.sNativeID;

		//	�?�?�����?�����?�? ( �?���? )
		WORD wREQINSRTNUM = ( pItemDrop->sItemCustom.wTurnNum );

		BOOL bITEM_SPACE = TRUE;
		if( bVietnamInven )
			bITEM_SPACE = m_cVietnamInventory.ValidPileInsrt ( wREQINSRTNUM, sNID, wPILENUM, wINVENX, wINVENY );
		else
			bITEM_SPACE = m_cInventory.ValidPileInsrt ( wREQINSRTNUM, sNID, wPILENUM, wINVENX, wINVENY );

		if ( !bITEM_SPACE )		return false;
	}
	else
	{
		WORD wPosX, wPosY;
		BOOL bOk = TRUE;
		if( bVietnamInven )
			bOk = m_cVietnamInventory.FindInsrtable ( pItem->sBasicOp.wInvenSizeX, pItem->sBasicOp.wInvenSizeY, wPosX, wPosY );
		else
			bOk = m_cInventory.FindInsrtable ( pItem->sBasicOp.wInvenSizeX, pItem->sBasicOp.wInvenSizeY, wPosX, wPosY );

		if ( !bOk )				return false;
	}

	return true;
}

/* ��?��? �?��?���� ���� ������ �?�?*/
bool GLChar::IsInsertToInvenEx ( PITEMDROP pItemDrop )
{
	GASSERT(pItemDrop&&"GLChar::IsItemToInven()");
	if ( !pItemDrop )	return false;

	SITEM *pItem = GLItemMan::GetInstance().GetItem(pItemDrop->sItemCustom.sNativeID);
	if ( !pItem )		return false;

	if ( pItem->ISPILE() )
	{
		WORD wINVENX = pItem->sBasicOp.wInvenSizeX;
		WORD wINVENY = pItem->sBasicOp.wInvenSizeY;

		//	��? �������� ���?
		WORD wPILENUM = pItem->sDrugOp.wPileNum;
		SNATIVEID sNID = pItem->sBasicOp.sNativeID;

		//	�?�?�����?�����?�? ( �?���? )
		WORD wREQINSRTNUM = ( pItemDrop->sItemCustom.wTurnNum );

		BOOL bITEM_SPACE = m_cInventory.ValidPileInsrt ( wREQINSRTNUM, sNID, wPILENUM, wINVENX, wINVENY, true );
		if ( !bITEM_SPACE )		return false;
	}
	else
	{
		WORD wPosX, wPosY;
		BOOL bOk = m_cInventory.FindInsrtable ( pItem->sBasicOp.wInvenSizeX, pItem->sBasicOp.wInvenSizeY, wPosX, wPosY, true );
		if ( !bOk )				return false;
	}

	return true;
}

HRESULT GLChar::InsertToVNGainInven( PITEMDROP pItemDrop )
{

	GASSERT(pItemDrop&&"GLChar::InsertToInven()");
	if ( !pItemDrop )	return E_FAIL;

	SITEM *pItem = GLItemMan::GetInstance().GetItem(pItemDrop->sItemCustom.sNativeID);
	if ( !pItem )		return E_FAIL;

 	bool bITEM_SPACE = IsInsertToInven ( pItemDrop, TRUE );
	if ( !bITEM_SPACE )
	{
		//	�?���?�������� �������� ������ �����?�?
		GLMSG::SNETPC_REQ_TAKE_FB NetMsg;
		NetMsg.emCrow = CROW_ITEM;
		NetMsg.emTakeFB = EMTAKE_FB_INVEN_ERROR;

		GLGaeaServer::GetInstance().SENDTOCLIENT ( m_dwClientID, &NetMsg );
		return E_FAIL;
	}


	if ( pItem->ISPILE() )
	{
		WORD wINVENX = pItem->sBasicOp.wInvenSizeX;
		WORD wINVENY = pItem->sBasicOp.wInvenSizeY;

		//	��? �������� ���?
		WORD wPILENUM = pItem->sDrugOp.wPileNum;
		SNATIVEID sNID = pItem->sBasicOp.sNativeID;

		//	�?�?�����?�����?�? ( �?���? )
		WORD wREQINSRTNUM = ( pItemDrop->sItemCustom.wTurnNum );



		//	Note : �� �������� �?�?�������� �?���?�?��?�?�?���?��?���?�?
		//		������ ���� ���?�?���?�?.
		GLInventory::CELL_MAP &ItemMap = *m_cVietnamInventory.GetItemList();
		GLInventory::CELL_MAP_ITER iter = ItemMap.begin();
		for ( ; iter!=ItemMap.end(); ++iter )
		{
			SINVENITEM &sINVENITEM = *(*iter).second;
			SITEMCUSTOM &sITEMCUSTOM = sINVENITEM.sItemCustom;
			if ( sITEMCUSTOM.sNativeID != sNID )		continue;
			if ( sITEMCUSTOM.wTurnNum>=wPILENUM )		continue;

			//	���� ������ ��? ������.
			WORD wSURPLUSNUM = wPILENUM - sITEMCUSTOM.wTurnNum;

			if ( wREQINSRTNUM > wSURPLUSNUM )
			{
				//	Note : ���� �������� ��?�� ����. ( ���� )
				sITEMCUSTOM.wTurnNum = wPILENUM;

				//	Note : ?���?�?�� ���� ������ �?�?
				GLMSG::SNETPC_INVEN_DRUG_UPDATE NetMsg;
				NetMsg.bVietnamInven = TRUE;
				NetMsg.wPosX = sINVENITEM.wPosX;
				NetMsg.wPosY = sINVENITEM.wPosY;
				NetMsg.wTurnNum = sITEMCUSTOM.wTurnNum;
				GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsg);

				//	Note : �?�?���� ����.
				wREQINSRTNUM -= wSURPLUSNUM;
			}
			else
			{
				//	Note : ���� �����?�?��?�� �� �����?�?���� ���� �������� �����?��?.
				sITEMCUSTOM.wTurnNum += wREQINSRTNUM;

				//	Note : ?���?�?�� ���� ������ �?�?
				GLMSG::SNETPC_INVEN_DRUG_UPDATE NetMsg;
				NetMsg.bVietnamInven = TRUE;
				NetMsg.wPosX = sINVENITEM.wPosX;
				NetMsg.wPosY = sINVENITEM.wPosY;
				NetMsg.wTurnNum = sITEMCUSTOM.wTurnNum;
				GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsg);

				//	Note : ��?���� ���?�?�?��?������ ������ ���� �?�?
				//
				GLPARTY_FIELD *pParty = GLGaeaServer::GetInstance().GetParty ( m_dwPartyID );
				if ( pParty )
				{
					GLMSG::SNETPC_PARTY_MBR_PICKUP_BRD NetMsg;
					NetMsg.dwGaeaID = m_dwGaeaID;
					NetMsg.sNID_ITEM = pItemDrop->sItemCustom.sNativeID;
					pParty->SENDMSG2NEAR ( this, &NetMsg );
				}

				//	Note : ������ Land���� ����.
				m_pLandMan->DropOutItem ( pItemDrop->dwGlobID );

				return S_OK;
			}
		}

		//	Note : ������ �?���?��?���� �������� ���� �?���?�?���?��? ������ �?���?�?�?

		//	�?��?������ ����.
		WORD wONENUM = wREQINSRTNUM / wPILENUM;
		WORD wITEMNUM = wONENUM;

		//	���?�?�������� ��?��.
		WORD wSPLITNUM = wREQINSRTNUM % wPILENUM;
		if ( wSPLITNUM > 0 )				wITEMNUM += 1;
		if ( wSPLITNUM==0 && wITEMNUM>=1 )	wSPLITNUM = wPILENUM;

		for ( WORD i=0; i<wITEMNUM; ++i )
		{
			WORD wInsertPosX(0), wInsertPosY(0);
			BOOL bSPACE = m_cVietnamInventory.FindInsrtable ( wINVENX, wINVENY, wInsertPosX, wInsertPosY );
			GASSERT(bSPACE&&"NO SPACE IN INVENTORY");
			if ( !bSPACE )			return E_FAIL;	//	�����?�?������ ������ ������ �����?�?���?���?����.

			//	Note : ���?�?�������� �?���?
			//
			SITEMCUSTOM sITEMCUSTOM = pItemDrop->sItemCustom;
			if ( wITEMNUM==(i+1) )	sITEMCUSTOM.wTurnNum = wSPLITNUM;	//	������ �������� �?���?
			else					sITEMCUSTOM.wTurnNum = wPILENUM;	//	�?�?���� ������.

			//	�?��?�� �?��?�?
			sITEMCUSTOM.bVietnamGainItem = true;
			m_cVietnamInventory.InsertItem ( sITEMCUSTOM, wInsertPosX, wInsertPosY );
			SINVENITEM *pInvenItem = m_cVietnamInventory.GetItem ( wInsertPosX, wInsertPosY );
			if ( !pInvenItem )		return E_FAIL;	//	�����?�?������ ������ ������ �����?�?���?���?����.

			//	�?? ������ �?��?�?�?���?
			GLMSG::SNETPC_INVEN_INSERT NetMsgInven;
			NetMsgInven.bVietnamInven = TRUE;
			NetMsgInven.Data = *pInvenItem;
			GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgInven);
		}

		//	Note : ��?���� ���?�?�?��?������ ������ ���� �?�?
		//
		GLPARTY_FIELD *pParty = GLGaeaServer::GetInstance().GetParty ( m_dwPartyID );
		if ( pParty )
		{
			GLMSG::SNETPC_PARTY_MBR_PICKUP_BRD NetMsg;
			NetMsg.dwGaeaID = m_dwGaeaID;
			NetMsg.sNID_ITEM = pItemDrop->sItemCustom.sNativeID;
			pParty->SENDMSG2NEAR ( this, &NetMsg );
		}

		//	Note : ������ �����?�?�?����? ���� ����.
		//  ���?�?�������?�?�?
		//QuestStartFromGetITEM ( pItemDrop->sItemCustom.sNativeID );

		//	Note : PILE ��? �������??�?�?�?�?�?�?���?
		//

		//	Note : ������ Land���� ����.
		m_pLandMan->DropOutItem ( pItemDrop->dwGlobID );
	}
	else
	{
		WORD wPosX, wPosY;
		BOOL bOk = m_cVietnamInventory.FindInsrtable ( pItem->sBasicOp.wInvenSizeX, pItem->sBasicOp.wInvenSizeY, wPosX, wPosY );
		if ( !bOk )			return E_FAIL;	//	�����?�?������ ������ ������ �����?�?���?���?����.

		//	Note : ������ �?�?����.
		pItemDrop->sItemCustom.bVietnamGainItem = true;
		m_cVietnamInventory.InsertItem ( pItemDrop->sItemCustom, wPosX, wPosY );
		SINVENITEM *pInvenItem = m_cVietnamInventory.GetItem ( wPosX, wPosY );
		if ( !pInvenItem )	return E_FAIL;	//	�����?�?������ ������ ������ �����?�?���?���?����.

		//	Note : ��?���� ���?�?�?��?������ ������ ���� �?�?
		//
		GLPARTY_FIELD *pParty = GLGaeaServer::GetInstance().GetParty ( m_dwPartyID );
		if ( pParty )
		{
			GLMSG::SNETPC_PARTY_MBR_PICKUP_BRD NetMsg;
			NetMsg.dwGaeaID = m_dwGaeaID;
			NetMsg.sNID_ITEM = pItemDrop->sItemCustom.sNativeID;
			pParty->SENDMSG2NEAR ( this, &NetMsg );
		}



		//	[�??���? �?���?�?�?
		GLMSG::SNETPC_INVEN_INSERT NetMsg_Inven;
		NetMsg_Inven.bVietnamInven = TRUE;
		NetMsg_Inven.Data = *pInvenItem;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsg_Inven);

		//	Note : ������ �����?�?�?����? ���� ����.
		//  ���?�?�������?�?�?
		//QuestStartFromGetITEM ( pItemDrop->sItemCustom.sNativeID );

		//	Note : ������ Land���� ����.
		m_pLandMan->DropOutItem ( pItemDrop->dwGlobID );
	}


	return S_OK;
}

HRESULT GLChar::InsertToInven ( PITEMDROP pItemDrop )
{
	//NeedToSaveValue _C

	GASSERT(pItemDrop&&"GLChar::InsertToInven()");
	if ( !pItemDrop )	return E_FAIL;

	SITEM *pItem = GLItemMan::GetInstance().GetItem(pItemDrop->sItemCustom.sNativeID);
	if ( !pItem )		return E_FAIL;

	bool bITEM_SPACE = IsInsertToInven ( pItemDrop );
	if ( !bITEM_SPACE )
	{
		//	�?���?�������� �������� ������ �����?�?
		GLMSG::SNETPC_REQ_TAKE_FB NetMsg;
		NetMsg.emCrow = CROW_ITEM;
		NetMsg.emTakeFB = EMTAKE_FB_INVEN_ERROR;

		GLGaeaServer::GetInstance().SENDTOCLIENT ( m_dwClientID, &NetMsg );
		return E_FAIL;
	}

	if ( pItem->ISPILE() )
	{
		WORD wINVENX = pItem->sBasicOp.wInvenSizeX;
		WORD wINVENY = pItem->sBasicOp.wInvenSizeY;

		//	��? �������� ���?
		WORD wPILENUM = pItem->sDrugOp.wPileNum;
		SNATIVEID sNID = pItem->sBasicOp.sNativeID;

		//	�?�?�����?�����?�? ( �?���? )
		WORD wREQINSRTNUM = ( pItemDrop->sItemCustom.wTurnNum );

		//	Note :�������� ���� ���� ���?���?
		//
		GLITEMLMT::GetInstance().ReqItemRoute ( pItemDrop->sItemCustom, ID_CHAR, 0, ID_CHAR, m_dwCharID, EMITEM_ROUTE_CHAR, pItemDrop->sItemCustom.wTurnNum );

		//	Note : �� �������� �?�?�������� �?���?�?��?�?�?���?��?���?�?
		//		������ ���� ���?�?���?�?.
		GLInventory::CELL_MAP &ItemMap = *m_cInventory.GetItemList();
		GLInventory::CELL_MAP_ITER iter = ItemMap.begin();
		for ( ; iter!=ItemMap.end(); ++iter )
		{
			SINVENITEM &sINVENITEM = *(*iter).second;
			SITEMCUSTOM &sITEMCUSTOM = sINVENITEM.sItemCustom;
			if ( sITEMCUSTOM.sNativeID != sNID )		continue;
			if ( sITEMCUSTOM.wTurnNum>=wPILENUM )		continue;
		
			//	���� ������ ��? ������.
			WORD wSURPLUSNUM = wPILENUM - sITEMCUSTOM.wTurnNum;

			if ( wREQINSRTNUM > wSURPLUSNUM )
			{
				//	Note : ���� �������� ��?�� ����. ( ���� )
				sITEMCUSTOM.wTurnNum = wPILENUM;

				//	Note : ?���?�?�� ���� ������ �?�?
				GLMSG::SNETPC_INVEN_DRUG_UPDATE NetMsg;
				NetMsg.wPosX = sINVENITEM.wPosX;
				NetMsg.wPosY = sINVENITEM.wPosY;
				NetMsg.wTurnNum = sITEMCUSTOM.wTurnNum;
				GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsg);

				//	Note : �?�?���� ����.
				wREQINSRTNUM -= wSURPLUSNUM;
			}
			else
			{
				//	Note : ���� �����?�?��?�� �� �����?�?���� ���� �������� �����?��?.
				sITEMCUSTOM.wTurnNum += wREQINSRTNUM;

				//	Note : ?���?�?�� ���� ������ �?�?
				GLMSG::SNETPC_INVEN_DRUG_UPDATE NetMsg;
				NetMsg.wPosX = sINVENITEM.wPosX;
				NetMsg.wPosY = sINVENITEM.wPosY;
				NetMsg.wTurnNum = sITEMCUSTOM.wTurnNum;
				GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsg);

				//	Note : ��?���� ���?�?�?��?������ ������ ���� �?�?
				//
				GLPARTY_FIELD *pParty = GLGaeaServer::GetInstance().GetParty ( m_dwPartyID );
				if ( pParty )
				{
					GLMSG::SNETPC_PARTY_MBR_PICKUP_BRD NetMsg;
					NetMsg.dwGaeaID = m_dwGaeaID;
					NetMsg.sNID_ITEM = pItemDrop->sItemCustom.sNativeID;
					/* party loot link */
					if ( pItemDrop->dwHoldGID == GAEAID_NULL )
						NetMsg.sITEMCUSTOM =  pItemDrop->sItemCustom;
					pParty->SENDMSG2NEAR ( this, &NetMsg );
				}

				GLMSG::SNETPC_PICKUP_ITEM NetMsgPickUp;
				NetMsgPickUp.sNID_ITEM = pItemDrop->sItemCustom.sNativeID;
				NetMsgPickUp.sid_disguise = pItemDrop->sItemCustom.nidDISGUISE; /*item wrapper, Juver, 2018/01/12 */
				GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgPickUp);

				/*activity system, Juver, 2017/11/03 */
				DoActivityTakeItem( pItemDrop->sItemCustom.sNativeID, pItemDrop->sItemCustom.wTurnNum );

				{
					//	SITEM *pITEM = GLItemMan::GetInstance().GetItem ( pItemDrop->sItemCustom.sNativeID );
					if ( pItem )
					{
						//pickup todo
						char szTempChar[512] = {0,};
						string str;
						sprintf( szTempChar, ",[%s][%s], %s %02d_%02d, %s x(%d/%d), GenNum(%d)", m_szUID, m_szName, LOG_TH_PICKUP_ITEM,
							pItemDrop->sItemCustom.sNativeID.wMainID,
							pItemDrop->sItemCustom.sNativeID.wSubID,
							pItem->GetName(),
							pItemDrop->sItemCustom.wTurnNum,
							pItem->sDrugOp.wPileNum,
							pItemDrop->sItemCustom.lnGenNum);
						str = szTempChar;

						CString strName;
						strName.Format ( "%d.csv",m_dwUserID );
						CDebugSet::ToFileWithTime ( strName.GetString(),"%s", str.c_str() );
					}
				}

				//	Note : ������ Land���� ����.
				m_pLandMan->DropOutItem ( pItemDrop->dwGlobID );

				return S_OK;
			}
		}

		//	Note : ������ �?���?��?���� �������� ���� �?���?�?���?��? ������ �?���?�?�?

		//	�?��?������ ����.
		WORD wONENUM = wREQINSRTNUM / wPILENUM;
		WORD wITEMNUM = wONENUM;

		//	���?�?�������� ��?��.
		WORD wSPLITNUM = wREQINSRTNUM % wPILENUM;
		if ( wSPLITNUM > 0 )				wITEMNUM += 1;
		if ( wSPLITNUM==0 && wITEMNUM>=1 )	wSPLITNUM = wPILENUM;

		for ( WORD i=0; i<wITEMNUM; ++i )
		{
			WORD wInsertPosX(0), wInsertPosY(0);
			BOOL bSPACE = m_cInventory.FindInsrtable ( wINVENX, wINVENY, wInsertPosX, wInsertPosY );
			GASSERT(bSPACE&&"���� ������ �?�?�?�� �?�?�������� �?�����?������ ������.");
			if ( !bSPACE )			return E_FAIL;	//	�����?�?������ ������ ������ �����?�?���?���?����.

			//	Note : ���?�?�������� �?���?
			//
			SITEMCUSTOM sITEMCUSTOM = pItemDrop->sItemCustom;
			if ( wITEMNUM==(i+1) )	sITEMCUSTOM.wTurnNum = wSPLITNUM;	//	������ �������� �?���?
			else					sITEMCUSTOM.wTurnNum = wPILENUM;	//	�?�?���� ������.

			//	�?��?�� �?��?�?
			m_cInventory.InsertItem ( sITEMCUSTOM, wInsertPosX, wInsertPosY );
			SINVENITEM *pInvenItem = m_cInventory.GetItem ( wInsertPosX, wInsertPosY );
			if ( !pInvenItem )		return E_FAIL;	//	�����?�?������ ������ ������ �����?�?���?���?����.
			/*ufdev roll back v.1*/
			// ????? ???? ????? ???
			SetInventoryDirty();
			/*ufdev roll back v.1*/

			//	�?? ������ �?��?�?�?���?
			GLMSG::SNETPC_INVEN_INSERT NetMsgInven;
			NetMsgInven.Data = *pInvenItem;
			GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgInven);
		}

		//	Note : ��?���� ���?�?�?��?������ ������ ���� �?�?
		//
		GLPARTY_FIELD *pParty = GLGaeaServer::GetInstance().GetParty ( m_dwPartyID );
		if ( pParty )
		{
			GLMSG::SNETPC_PARTY_MBR_PICKUP_BRD NetMsg;
			NetMsg.dwGaeaID = m_dwGaeaID;
			NetMsg.sNID_ITEM = pItemDrop->sItemCustom.sNativeID;
			/* party loot link */
			if ( pItemDrop->dwHoldGID == GAEAID_NULL )
			NetMsg.sITEMCUSTOM =  pItemDrop->sItemCustom;
			pParty->SENDMSG2NEAR ( this, &NetMsg );
		}

		GLMSG::SNETPC_PICKUP_ITEM NetMsgPickUp;
		NetMsgPickUp.sNID_ITEM = pItemDrop->sItemCustom.sNativeID;
		NetMsgPickUp.sid_disguise = pItemDrop->sItemCustom.nidDISGUISE; /*item wrapper, Juver, 2018/01/12 */
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgPickUp);

		//	Note : ������ �����?�?�?����? ���� ����.
		//
		QuestStartFromGetITEM ( pItemDrop->sItemCustom.sNativeID );

		/*activity system, Juver, 2017/11/03 */
		DoActivityTakeItem( pItemDrop->sItemCustom.sNativeID, pItemDrop->sItemCustom.wTurnNum );

		//	Note : PILE ��? �������??�?�?�?�?�?�?���?
		//

		{
			//	SITEM *pITEM = GLItemMan::GetInstance().GetItem ( pItemDrop->sItemCustom.sNativeID );
			if ( pItem )
			{
				char szTempChar[512] = {0,};
				string str;
				sprintf( szTempChar, ",[%s][%s], %s %02d_%02d, %s x(%d/%d), GenNum(%d)", m_szUID, m_szName, LOG_TH_PICKUP_PILE_ITEM,
					pItemDrop->sItemCustom.sNativeID.wMainID,
					pItemDrop->sItemCustom.sNativeID.wSubID,
					pItem->GetName(),
					pItemDrop->sItemCustom.wTurnNum,
					pItem->sDrugOp.wPileNum,
					pItemDrop->sItemCustom.lnGenNum);
				str = szTempChar;

				CString strName;
				strName.Format ( "%d.csv",m_dwUserID );
				CDebugSet::ToFileWithTime ( strName.GetString(),"%s", str.c_str() );
			}
		}

		//	Note : ������ Land���� ����.
		m_pLandMan->DropOutItem ( pItemDrop->dwGlobID );
	}
	else
	{
		WORD wPosX, wPosY;
		BOOL bOk = m_cInventory.FindInsrtable ( pItem->sBasicOp.wInvenSizeX, pItem->sBasicOp.wInvenSizeY, wPosX, wPosY );
		if ( !bOk )			return E_FAIL;	//	�����?�?������ ������ ������ �����?�?���?���?����.

		//	Note : ������ �?�?����.
		m_cInventory.InsertItem ( pItemDrop->sItemCustom, wPosX, wPosY );
		SINVENITEM *pInvenItem = m_cInventory.GetItem ( wPosX, wPosY );
		if ( !pInvenItem )	return E_FAIL;	//	�����?�?������ ������ ������ �����?�?���?���?����.

		//	Note : ��?���� ���?�?�?��?������ ������ ���� �?�?
		/*ufdev roll back v.1*/
		// ????? ???? ????? ???
		SetInventoryDirty();
		/*ufdev roll back v.1*/
		//
		GLPARTY_FIELD *pParty = GLGaeaServer::GetInstance().GetParty ( m_dwPartyID );
		if ( pParty )
		{
			GLMSG::SNETPC_PARTY_MBR_PICKUP_BRD NetMsg;
			NetMsg.dwGaeaID = m_dwGaeaID;
			NetMsg.sNID_ITEM = pItemDrop->sItemCustom.sNativeID;
			/* party loot link */
			if ( pItemDrop->dwHoldGID == GAEAID_NULL )
			NetMsg.sITEMCUSTOM =  pItemDrop->sItemCustom;
			pParty->SENDMSG2NEAR ( this, &NetMsg );
		}

		GLMSG::SNETPC_PICKUP_ITEM NetMsgPickUp;
		NetMsgPickUp.sNID_ITEM = pItemDrop->sItemCustom.sNativeID;
		NetMsgPickUp.sid_disguise = pItemDrop->sItemCustom.nidDISGUISE; /*item wrapper, Juver, 2018/01/12 */
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgPickUp);

		//	Note :�������� ���� ���� ���?���?
		//
		GLITEMLMT::GetInstance().ReqItemRoute ( pInvenItem->sItemCustom, ID_CHAR, 0, ID_CHAR, m_dwCharID, EMITEM_ROUTE_CHAR, pInvenItem->sItemCustom.wTurnNum );

		//	[�??���? �?���?�?�?
		GLMSG::SNETPC_INVEN_INSERT NetMsg_Inven;
		NetMsg_Inven.Data = *pInvenItem;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsg_Inven);

		//	Note : ������ �����?�?�?����? ���� ����.
		//
		QuestStartFromGetITEM ( pItemDrop->sItemCustom.sNativeID );

		/*activity system, Juver, 2017/11/03 */
		DoActivityTakeItem( pItemDrop->sItemCustom.sNativeID, pItemDrop->sItemCustom.wTurnNum );

		{
			//	SITEM *pITEM = GLItemMan::GetInstance().GetItem ( pItemDrop->sItemCustom.sNativeID );
			if ( pItem )
			{
				char szTempChar[512] = {0,};
				string str;
				sprintf( szTempChar, ",[%s][%s], %s %02d_%02d, %s x(%d/%d), GenNum(%d)", m_szUID, m_szName, LOG_TH_PICKUP_ITEM,
					pItemDrop->sItemCustom.sNativeID.wMainID,
					pItemDrop->sItemCustom.sNativeID.wSubID,
					pItem->GetName(),
					pItemDrop->sItemCustom.wTurnNum,
					pItem->sDrugOp.wPileNum,
					pItemDrop->sItemCustom.lnGenNum);
				str = szTempChar;

				CString strName;
				strName.Format ( "%d.csv",m_dwUserID );
				CDebugSet::ToFileWithTime ( strName.GetString(),"%s", str.c_str() );
			}
		}

		//	Note : ������ Land���� ����.
		m_pLandMan->DropOutItem ( pItemDrop->dwGlobID );
	}

	return S_OK;
}


HRESULT GLChar::InsertToInvenEx ( PITEMDROP pItemDrop )
{
	GASSERT(pItemDrop&&"GLChar::InsertToInven()");
	if ( !pItemDrop )	return E_FAIL;

	SITEM *pItem = GLItemMan::GetInstance().GetItem(pItemDrop->sItemCustom.sNativeID);
	if ( !pItem )		return E_FAIL;

	bool bITEM_SPACE = IsInsertToInvenEx ( pItemDrop );
	if ( !bITEM_SPACE )
	{
		//	�?���?�������� �������� ������ �����?�?
		GLMSG::SNETPC_REQ_TAKE_FB NetMsg;
		NetMsg.emCrow = CROW_ITEM;
		NetMsg.emTakeFB = EMTAKE_FB_INVEN_ERROR;

		GLGaeaServer::GetInstance().SENDTOCLIENT ( m_dwClientID, &NetMsg );
		return E_FAIL;
	}

	if ( pItem->ISPILE() )
	{
		WORD wINVENX = pItem->sBasicOp.wInvenSizeX;
		WORD wINVENY = pItem->sBasicOp.wInvenSizeY;

		//	��? �������� ���?
		WORD wPILENUM = pItem->sDrugOp.wPileNum;
		SNATIVEID sNID = pItem->sBasicOp.sNativeID;

		//	�?�?�����?�����?�? ( �?���? )
		WORD wREQINSRTNUM = ( pItemDrop->sItemCustom.wTurnNum );

		//	Note :�������� ���� ���� ���?���?
		//
		GLITEMLMT::GetInstance().ReqItemRoute ( pItemDrop->sItemCustom, ID_CHAR, 0, ID_CHAR, m_dwCharID, EMITEM_ROUTE_CHAR, pItemDrop->sItemCustom.wTurnNum );

		//	Note : �� �������� �?�?�������� �?���?�?��?�?�?���?��?���?�?
		//		������ ���� ���?�?���?�?.
		GLInventory::CELL_MAP &ItemMap = *m_cInventory.GetItemList();
		GLInventory::CELL_MAP_ITER iter = ItemMap.begin();
		for ( ; iter!=ItemMap.end(); ++iter )
		{
			SINVENITEM &sINVENITEM = *(*iter).second;
			SITEMCUSTOM &sITEMCUSTOM = sINVENITEM.sItemCustom;
			if ( sITEMCUSTOM.sNativeID != sNID )		continue;
			if ( sITEMCUSTOM.wTurnNum>=wPILENUM )		continue;
		
			//	���� ������ ��? ������.
			WORD wSURPLUSNUM = wPILENUM - sITEMCUSTOM.wTurnNum;

			if ( wREQINSRTNUM > wSURPLUSNUM )
			{
				//	Note : ���� �������� ��?�� ����. ( ���� )
				sITEMCUSTOM.wTurnNum = wPILENUM;

				//	Note : ?���?�?�� ���� ������ �?�?
				GLMSG::SNETPC_INVEN_DRUG_UPDATE NetMsg;
				NetMsg.wPosX = sINVENITEM.wPosX;
				NetMsg.wPosY = sINVENITEM.wPosY;
				NetMsg.wTurnNum = sITEMCUSTOM.wTurnNum;
				GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsg);

				//	Note : �?�?���� ����.
				wREQINSRTNUM -= wSURPLUSNUM;
			}
			else
			{
				//	Note : ���� �����?�?��?�� �� �����?�?���� ���� �������� �����?��?.
				sITEMCUSTOM.wTurnNum += wREQINSRTNUM;

				//	Note : ?���?�?�� ���� ������ �?�?
				GLMSG::SNETPC_INVEN_DRUG_UPDATE NetMsg;
				NetMsg.wPosX = sINVENITEM.wPosX;
				NetMsg.wPosY = sINVENITEM.wPosY;
				NetMsg.wTurnNum = sITEMCUSTOM.wTurnNum;
				GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsg);

				//	Note : ��?���� ���?�?�?��?������ ������ ���� �?�?
				//
				GLPARTY_FIELD *pParty = GLGaeaServer::GetInstance().GetParty ( m_dwPartyID );
				if ( pParty )
				{
					GLMSG::SNETPC_PARTY_MBR_PICKUP_BRD NetMsg;
					NetMsg.dwGaeaID = m_dwGaeaID;
					NetMsg.sNID_ITEM = pItemDrop->sItemCustom.sNativeID;
					/* party loot link */
					if ( pItemDrop->dwHoldGID == GAEAID_NULL )
					NetMsg.sITEMCUSTOM =  pItemDrop->sItemCustom;
					pParty->SENDMSG2NEAR ( this, &NetMsg );
				}

				GLMSG::SNETPC_PICKUP_ITEM NetMsgPickUp;
				NetMsgPickUp.sNID_ITEM = pItemDrop->sItemCustom.sNativeID;
				NetMsgPickUp.sid_disguise = pItemDrop->sItemCustom.nidDISGUISE; /*item wrapper, Juver, 2018/01/12 */
				GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgPickUp);

				/*activity system, Juver, 2017/11/03 */
				DoActivityTakeItem( pItemDrop->sItemCustom.sNativeID, pItemDrop->sItemCustom.wTurnNum );

				//	Note : ������ Land���� ����.
				if ( m_pLandMan && pItemDrop->pGlobList != NULL &&
					m_pLandMan->GetItem ( pItemDrop->dwGlobID ) == pItemDrop )
					m_pLandMan->DropOutItem ( pItemDrop->dwGlobID );

				return S_OK;
			}
		}

		//	Note : ������ �?���?��?���� �������� ���� �?���?�?���?��? ������ �?���?�?�?

		//	�?��?������ ����.
		WORD wONENUM = wREQINSRTNUM / wPILENUM;
		WORD wITEMNUM = wONENUM;

		//	���?�?�������� ��?��.
		WORD wSPLITNUM = wREQINSRTNUM % wPILENUM;
		if ( wSPLITNUM > 0 )				wITEMNUM += 1;
		if ( wSPLITNUM==0 && wITEMNUM>=1 )	wSPLITNUM = wPILENUM;

		for ( WORD i=0; i<wITEMNUM; ++i )
		{
			WORD wInsertPosX(0), wInsertPosY(0);

			// ?��?�� �?���?�?�� ��?...( ���� �?�������?���� �?�?�?���� �?�?�?���? ) 
			BOOL bSPACE = m_cInventory.FindInsrtable ( wINVENX, wINVENY, wInsertPosX, wInsertPosY );
			if ( !bSPACE )
			{
				bSPACE = m_cInventory.FindInsrtable ( wINVENX, wINVENY, wInsertPosX, wInsertPosY, true );
				
				GASSERT(bSPACE&&"���� ������ �?�?�?�� �?�?�������� �?�����?������ ������.");
				if ( !bSPACE )			return E_FAIL;	//	�����?�?������ ������ ������ �����?�?���?���?����.
			}

			//	Note : ���?�?�������� �?���?
			//
			SITEMCUSTOM sITEMCUSTOM = pItemDrop->sItemCustom;
			if ( wITEMNUM==(i+1) )	sITEMCUSTOM.wTurnNum = wSPLITNUM;	//	������ �������� �?���?
			else					sITEMCUSTOM.wTurnNum = wPILENUM;	//	�?�?���� ������.

			//	�?��?�� �?��?�?
			m_cInventory.InsertItem ( sITEMCUSTOM, wInsertPosX, wInsertPosY, true );
			SINVENITEM *pInvenItem = m_cInventory.GetItem ( wInsertPosX, wInsertPosY );
			if ( !pInvenItem )		return E_FAIL;	//	�����?�?������ ������ ������ �����?�?���?���?����.

			//	�?? ������ �?��?�?�?���?
			GLMSG::SNETPC_INVEN_INSERT NetMsgInven;
			NetMsgInven.Data = *pInvenItem;
			NetMsgInven.bAllLine = true;
			GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgInven);
		}

		//	Note : ��?���� ���?�?�?��?������ ������ ���� �?�?
		//
		GLPARTY_FIELD *pParty = GLGaeaServer::GetInstance().GetParty ( m_dwPartyID );
		if ( pParty )
		{
			GLMSG::SNETPC_PARTY_MBR_PICKUP_BRD NetMsg;
			NetMsg.dwGaeaID = m_dwGaeaID;
			NetMsg.sNID_ITEM = pItemDrop->sItemCustom.sNativeID;
			/* party loot link */
			if ( pItemDrop->dwHoldGID == GAEAID_NULL )
			NetMsg.sITEMCUSTOM = pItemDrop->sItemCustom;
				
			pParty->SENDMSG2NEAR ( this, &NetMsg );
		}

		GLMSG::SNETPC_PICKUP_ITEM NetMsgPickUp;
		NetMsgPickUp.sNID_ITEM = pItemDrop->sItemCustom.sNativeID;
		NetMsgPickUp.sid_disguise = pItemDrop->sItemCustom.nidDISGUISE; /*item wrapper, Juver, 2018/01/12 */
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgPickUp);

		//	Note : ������ �����?�?�?����? ���� ����.
		//
		QuestStartFromGetITEM ( pItemDrop->sItemCustom.sNativeID );

		/*activity system, Juver, 2017/11/03 */
		DoActivityTakeItem( pItemDrop->sItemCustom.sNativeID, pItemDrop->sItemCustom.wTurnNum );

		//	Note : PILE ��? �������??�?�?�?�?�?�?���?
		//

		//	Note : ������ Land���� ����.
		if ( m_pLandMan && pItemDrop->pGlobList != NULL &&
			m_pLandMan->GetItem ( pItemDrop->dwGlobID ) == pItemDrop )
			m_pLandMan->DropOutItem ( pItemDrop->dwGlobID );
	}
	else
	{
		WORD wPosX = 0, wPosY = 0;

		// ?��?�� �?���?�?�� ��?...( ���� �?�������?���� �?�?�?���� �?�?�?���? ) 
		BOOL bOk = m_cInventory.FindInsrtable ( pItem->sBasicOp.wInvenSizeX, pItem->sBasicOp.wInvenSizeY, wPosX, wPosY );
		if ( !bOk )
		{
				bOk = m_cInventory.FindInsrtable ( pItem->sBasicOp.wInvenSizeX, pItem->sBasicOp.wInvenSizeY, wPosX, wPosY, true );
				
				GASSERT(bOk&&"���� ������ �?�?�?�� �?�?�������� �?�����?������ ������.");
				if ( !bOk )			return E_FAIL;	//	�����?�?������ ������ ������ �����?�?���?���?����.
		}

		//	Note : ������ �?�?����.
		m_cInventory.InsertItem ( pItemDrop->sItemCustom, wPosX, wPosY, true );
		SINVENITEM *pInvenItem = m_cInventory.GetItem ( wPosX, wPosY );
		if ( !pInvenItem )	return E_FAIL;	//	�����?�?������ ������ ������ �����?�?���?���?����.

		//	Note : ��?���� ���?�?�?��?������ ������ ���� �?�?
		//
		GLPARTY_FIELD *pParty = GLGaeaServer::GetInstance().GetParty ( m_dwPartyID );
		if ( pParty )
		{
			GLMSG::SNETPC_PARTY_MBR_PICKUP_BRD NetMsg;
			NetMsg.dwGaeaID = m_dwGaeaID;
			NetMsg.sNID_ITEM = pItemDrop->sItemCustom.sNativeID;
			/* party loot link */
			if ( pItemDrop->dwHoldGID == GAEAID_NULL )
			NetMsg.sITEMCUSTOM = pItemDrop->sItemCustom;
				
			pParty->SENDMSG2NEAR ( this, &NetMsg );
		}

		GLMSG::SNETPC_PICKUP_ITEM NetMsgPickUp;
		NetMsgPickUp.sNID_ITEM = pItemDrop->sItemCustom.sNativeID;
		NetMsgPickUp.sid_disguise = pItemDrop->sItemCustom.nidDISGUISE; /*item wrapper, Juver, 2018/01/12 */
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgPickUp);

		//	Note :�������� ���� ���� ���?���?
		//
		GLITEMLMT::GetInstance().ReqItemRoute ( pInvenItem->sItemCustom, ID_CHAR, 0, ID_CHAR, m_dwCharID, EMITEM_ROUTE_CHAR, pInvenItem->sItemCustom.wTurnNum );

		//	[�??���? �?���?�?�?
		GLMSG::SNETPC_INVEN_INSERT NetMsg_Inven;
		NetMsg_Inven.Data = *pInvenItem;
		NetMsg_Inven.bAllLine = true;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsg_Inven);

		//	Note : ������ �����?�?�?����? ���� ����.
		//
		QuestStartFromGetITEM ( pItemDrop->sItemCustom.sNativeID );

		/*activity system, Juver, 2017/11/03 */
		DoActivityTakeItem( pItemDrop->sItemCustom.sNativeID, pItemDrop->sItemCustom.wTurnNum );

		//	Note : ������ Land���� ����.
		if ( m_pLandMan && pItemDrop->pGlobList != NULL &&
			m_pLandMan->GetItem ( pItemDrop->dwGlobID ) == pItemDrop )
			m_pLandMan->DropOutItem ( pItemDrop->dwGlobID );
	}

	{
		//SITEM *pITEM = GLItemMan::GetInstance().GetItem ( pItemDrop->sItemCustom.sNativeID );
		if ( pItem )
		{
			char szTempChar[512] = {0,};
			string str;
			sprintf( szTempChar, ",[%s][%s], %s %02d_%02d, %s x(%d/%d), GenNum(%d)", m_szUID, m_szName, LOG_TH_PICKUP_EX_ITEM,
				pItemDrop->sItemCustom.sNativeID.wMainID,
				pItemDrop->sItemCustom.sNativeID.wSubID,
				pItem->GetName(),
				pItemDrop->sItemCustom.wTurnNum,
				pItem->sDrugOp.wPileNum,
				pItemDrop->sItemCustom.lnGenNum);
			str = szTempChar;

			CString strName;
			strName.Format ( "%d.csv",m_dwUserID );
			CDebugSet::ToFileWithTime ( strName.GetString(),"%s", str.c_str() );
		}
	}

	return S_OK;
}

void GLChar::DisableSkillFact()
{
	EMSLOT emRHand = GetCurRHand();	
	SITEM* pRightItem = GET_SLOT_ITEMDATA(emRHand);		

	for ( int i=0; i<SKILLFACT_SIZE; ++i )
	{
		if ( m_sSKILLFACT[i].sNATIVEID == NATIVEID_NULL() ) continue;
	
        PGLSKILL pSkill = GLSkillMan::GetInstance().GetData ( m_sSKILLFACT[i].sNATIVEID );
		if ( !pSkill ) continue;

		// ��? �?�?����
		if ( pSkill->m_sBASIC.emIMPACT_TAR != TAR_SELF || pSkill->m_sBASIC.emIMPACT_REALM != REALM_SELF ) continue;
				
		GLSKILL_ATT emSKILL_RITEM = pSkill->m_sBASIC.emUSE_RITEM;

		// ��? ���� ���� ����
		if ( emSKILL_RITEM == SKILLATT_NOCARE )	continue;

		// ��? �� ���? ����?
		if( !pRightItem || !CHECHSKILL_ITEM(emSKILL_RITEM,pRightItem->sSuitOp.emAttack) )
		{
			DISABLESKEFF( i );
		}
	}
}

//************************************
// Method:    InsertMoney
// FullName:  GLChar::InsertMoney
// Access:    public 
// Returns:   void
// Qualifier:
// Parameter: LONGLONG lnAmount
// Explanation: �����?��?���� �?�?�?�� ���?�?�?��?�?
//************************************
void GLChar::InsertMoney ( LONGLONG lnAmount )
{
	//	�� ����.

	lnAmount = CalculateInsertmoney( lnAmount );

	CheckMoneyUpdate( m_lnMoney, lnAmount, TRUE, "Insert Party Money." );
	m_bMoneyUpdate = TRUE;

	m_lnMoney += lnAmount;

	//	Note : �?�?�?�?
	//
	if ( lnAmount>EMMONEY_LOG )
	{
		GLITEMLMT::GetInstance().ReqMoneyExc ( ID_CHAR, 0, ID_CHAR, m_dwCharID, lnAmount, EMITEM_ROUTE_GROUND );
		GLITEMLMT::GetInstance().ReqMoneyExc ( ID_CHAR, m_dwCharID, ID_CHAR, 0, m_lnMoney, EMITEM_ROUTE_CHAR );
	}

#if defined(_RELEASED) || defined(TW_PARAM) || defined(TH_PARAM) || defined(HK_PARAM)// ***Tracing Log print
	if ( m_bTracingUser )
	{
		NET_LOG_UPDATE_TRACINGCHAR TracingMsg;
		TracingMsg.nUserNum  = GetUserID();
		StringCchCopy( TracingMsg.szAccount, USR_ID_LENGTH+1, m_szUID );

		CString strTemp;
		strTemp.Format( "Insert Party Money, [%s][%s], Insert Amount:[%I64d], Have Money:[%I64d]",
				 m_szUID, m_szName,  lnAmount, m_lnMoney );

		StringCchCopy( TracingMsg.szLogMsg, TRACING_LOG_SIZE, strTemp.GetString() );

		m_pGLGaeaServer->SENDTOAGENT( m_dwClientID, &TracingMsg );
	}
#endif

#if defined(VN_PARAM) //vietnamtest%%%
	if( lnAmount != 0 )
#endif
	{
		//	�?�?��? ?���?�?�� �?���?
		GLMSG::SNETPC_UPDATE_MONEY NetMsg;
		NetMsg.lnMoney = m_lnMoney;
		GLGaeaServer::GetInstance().SENDTOCLIENT ( m_dwClientID, &NetMsg );
	}

#if defined(VN_PARAM) //vietnamtest%%%
	GLMSG::SNETPC_VIETNAM_GAIN_MONEY NetMsg2;
	NetMsg2.gainMoney = m_lVNGainSysMoney;
	GLGaeaServer::GetInstance().SENDTOCLIENT ( m_dwClientID, &NetMsg2 );
#endif
}

LONGLONG GLChar::CalculateInsertmoney( LONGLONG lnAmount )
{
	LONGLONG lnMoney = lnAmount;
	//	�� ����.	

	//old code modify rate from event
	//could be useful 
	//lnMoney = lnMoney * m_pGLGaeaServer->GetMoneyGainRate(m_CHARINDEX,m_wLevel);

#if defined(TH_PARAM) || defined(MYE_PARAM ) || defined(MY_PARAM)
	if( m_dwThaiCCafeClass == 1 || m_nMyCCafeClass == 1 ) // A���?
	{
		lnMoney *= 2;
	}else if( m_dwThaiCCafeClass == 2 || m_nMyCCafeClass == 2 ) // B���?
	{
		lnMoney *= 1.75f;
	}else if( m_dwThaiCCafeClass == 3 || m_nMyCCafeClass == 3 ) // C���?
	{
		lnMoney *= 1.5f;
	}
#endif

#ifdef CH_PARAM_USEGAIN //chinaTest%%%
	if( m_ChinaGainType == GAINTYPE_HALF )
	{
		lnMoney /= 2;
	}else if( m_ChinaGainType == GAINTYPE_EMPTY )
	{
		lnMoney = 0;
	}
#endif

	//NeedToSaveValue_B
#if defined(VN_PARAM) //vietnamtest%%%
	if( m_dwVietnamGainType == GAINTYPE_HALF )
	{
		lnMoney /= 2;
		m_lVNGainSysMoney += lnMoney;
	}else if( m_dwVietnamGainType == GAINTYPE_EMPTY )
	{
		m_lVNGainSysMoney += lnMoney;
		lnMoney = 0;		
	}
#endif

	return lnMoney;
}

HRESULT GLChar::InsertToInven ( PMONEYDROP pMoneyDrop )
{
	//	�� ����.	
	if( pMoneyDrop->bDropMonster )
	{
		pMoneyDrop->lnAmount = CalculateInsertmoney( pMoneyDrop->lnAmount );
	}
	

	CheckMoneyUpdate( m_lnMoney, pMoneyDrop->lnAmount, TRUE, "Insert Money." );
	m_bMoneyUpdate = TRUE;

	m_lnMoney += pMoneyDrop->lnAmount;

	//	Note : �?�?�?�?
	//
	if ( pMoneyDrop->lnAmount>EMMONEY_LOG )
	{
		GLITEMLMT::GetInstance().ReqMoneyExc ( ID_CHAR, 0, ID_CHAR, m_dwCharID, pMoneyDrop->lnAmount, EMITEM_ROUTE_GROUND );
		GLITEMLMT::GetInstance().ReqMoneyExc ( ID_CHAR, m_dwCharID, ID_CHAR, 0, m_lnMoney, EMITEM_ROUTE_CHAR );
	}

#if defined(_RELEASED) || defined(TW_PARAM) || defined(TH_PARAM) || defined(HK_PARAM) // ***Tracing Log print
	if ( m_bTracingUser )
	{
		NET_LOG_UPDATE_TRACINGCHAR TracingMsg;
		TracingMsg.nUserNum  = GetUserID();
		StringCchCopy( TracingMsg.szAccount, USR_ID_LENGTH+1, m_szUID );

		CString strTemp;
		strTemp.Format( "Insert Money, [%s][%s], Insert Amount:[%I64d], Have Money:[%I64d]",
			m_szUID, m_szName, pMoneyDrop->lnAmount, m_lnMoney );

		StringCchCopy( TracingMsg.szLogMsg, TRACING_LOG_SIZE, strTemp.GetString() );

		m_pGLGaeaServer->SENDTOAGENT( m_dwClientID, &TracingMsg );
	}
#endif

#if defined(VN_PARAM) //vietnamtest%%%
	if( pMoneyDrop->lnAmount != 0 )
#endif
	{
		GLMSG::SNETPC_PICKUP_MONEY NetMsg;
		NetMsg.lnMoney = m_lnMoney;
		NetMsg.lnPickUp = pMoneyDrop->lnAmount;
		GLGaeaServer::GetInstance().SENDTOCLIENT ( m_dwClientID, &NetMsg );

		/* 7-7-23, gold update in lg-7 ranking - ufdev */
		GLMSG::SNETPC_UPDATE_MONEY NetMsgMoney;
		NetMsgMoney.lnMoney = m_lnMoney;
		GLGaeaServer::GetInstance().SENDTOCLIENT ( m_dwClientID, &NetMsgMoney );
	}


#if defined(VN_PARAM) //vietnamtest%%%
	GLMSG::SNETPC_VIETNAM_GAIN_MONEY NetMsg2;
	NetMsg2.gainMoney = m_lVNGainSysMoney;
	GLGaeaServer::GetInstance().SENDTOCLIENT ( m_dwClientID, &NetMsg2 );
#endif

	//	���� Land���� ����.
	m_pLandMan->DropOutMoney ( pMoneyDrop->dwGlobID );

	return S_OK;
}

//	Note : Field�� ������,���� Inventory �� �?�?���?
//
HRESULT GLChar::MsgReqFieldToInven ( NET_MSG_GENERIC* nmg )
{
	if ( !m_pLandMan )	return E_FAIL;

	GLMSG::SNETPC_REQ_FIELD_TO_INVEN *pNetMsg = reinterpret_cast<GLMSG::SNETPC_REQ_FIELD_TO_INVEN*> ( nmg );

	

	if ( pNetMsg->emCrow==CROW_ITEM )
	{
		PITEMDROP pItemDrop = m_pLandMan->GetItem ( pNetMsg->dwID );

		if ( !pItemDrop )
		{
			//	�������� ��������?�?
			GLMSG::SNETPC_REQ_TAKE_FB NetMsg;
			NetMsg.emCrow = CROW_ITEM;
			NetMsg.emTakeFB = EMTAKE_FB_OFF;

			GLGaeaServer::GetInstance().SENDTOCLIENT ( m_dwClientID, &NetMsg );
			return E_FAIL;
		}

		// ���?��
		if ( !IsValidBody() )	return E_FAIL;

		//	���?�?
		D3DXVECTOR3 vPos;

		if ( pNetMsg->bPet )	
		{
			PGLPETFIELD pMyPet = GLGaeaServer::GetInstance().GetPET ( m_dwPetGUID );
			if ( pMyPet )	vPos = pMyPet->m_vPos;
		}	
		else vPos = m_vPos;

		const D3DXVECTOR3 &vTarPos = pItemDrop->vPos;

		D3DXVECTOR3 vDistance = vPos - vTarPos;
		float fDistance = D3DXVec3Length ( &vDistance );

		WORD wTarBodyRadius = 4;
		WORD wTakeRange = wTarBodyRadius + GETBODYRADIUS() + 2;
		WORD wTakeAbleDis = wTakeRange + 15;

		if ( fDistance>wTakeAbleDis )
		{
			//	�����?�??�?
			GLMSG::SNETPC_REQ_TAKE_FB NetMsg;
			NetMsg.emCrow = CROW_ITEM;
			NetMsg.emTakeFB = EMTAKE_FB_DISTANCE;

			GLGaeaServer::GetInstance().SENDTOCLIENT ( m_dwClientID, &NetMsg );
						
			return E_FAIL;
		}

        // �??�� �?���?��?�� �?( ?����? ���� ���?)
		{	
			GLITEMLMT & glItemmt = GLITEMLMT::GetInstance();
			GLItemMan & glItemMan = GLItemMan::GetInstance();
			SITEMCUSTOM sCUSTOM = pItemDrop->sItemCustom;
			const CTime cTIME_CUR = CTime::GetCurrentTime();
			
			SITEM *pITEM = glItemMan.GetItem ( sCUSTOM.sNativeID );
			if ( !pITEM )	return E_FAIL;

			bool bDELETE(false);

			if ( pITEM->IsTIMELMT() )
			{			
				
				CTimeSpan cSPAN(pITEM->sDrugOp.tTIME_LMT);
				CTime cTIME_LMT(sCUSTOM.tBORNTIME);
				cTIME_LMT += cSPAN;

				if ( cTIME_CUR > cTIME_LMT )
				{
					//	�� �������� ������ ���� �?�?����.
					glItemmt.ReqItemRoute ( sCUSTOM, ID_CHAR, m_dwCharID, ID_CHAR, 0, EMITEM_ROUTE_DELETE, sCUSTOM.wTurnNum );

					//	�� �������� ������ ���� �?�?
					GLMSG::SNET_INVEN_DEL_ITEM_TIMELMT NetMsgInvenDelTimeLmt;
					NetMsgInvenDelTimeLmt.nidITEM = sCUSTOM.sNativeID;
					m_pGLGaeaServer->SENDTOCLIENT(m_dwClientID,&NetMsgInvenDelTimeLmt);

					bDELETE = true;				

					//	Note : �?���?����.
					if ( sCUSTOM.nidDISGUISE!=SNATIVEID(false) )
					{
						SITEM *pONE = glItemMan.GetItem ( sCUSTOM.nidDISGUISE );
						if ( !pONE )		return E_FAIL;

						SITEMCUSTOM sITEM_NEW;
						sITEM_NEW.sNativeID = sCUSTOM.nidDISGUISE;
						CTime cTIME = CTime::GetCurrentTime();
						if ( sCUSTOM.tDISGUISE!=0 && pONE->sDrugOp.tTIME_LMT!= 0 )
						{
							cTIME = CTime(sCUSTOM.tDISGUISE);

							CTimeSpan tLMT(pONE->sDrugOp.tTIME_LMT);
							cTIME -= tLMT;
						}

						//	Note : ������ ����.
						//
						sITEM_NEW.tBORNTIME = cTIME.GetTime();
						sITEM_NEW.wTurnNum = 1;
						sITEM_NEW.cGenType = EMGEN_BILLING;
						sITEM_NEW.cChnID = (BYTE)m_pGLGaeaServer->GetServerChannel();
						sITEM_NEW.cFieldID = (BYTE)m_pGLGaeaServer->GetFieldSvrID();
						sITEM_NEW.lnGenNum = glItemmt.RegItemGen ( sITEM_NEW.sNativeID, (EMITEMGEN)sITEM_NEW.cGenType );

						/*item color, Juver, 2018/01/08 */
						sITEM_NEW.wColor1 = sCUSTOM.wColor1;
						sITEM_NEW.wColor2 = sCUSTOM.wColor2;

						// ������ �?�����?�??���?�?�?������.
						CItemDrop cDropItem;
						cDropItem.sItemCustom = sITEM_NEW;
						m_pLandMan->DropItem ( m_vPos, &(cDropItem.sItemCustom), EMGROUP_ONE, m_dwGaeaID );

						//	Note : �?���?�?���?�?�?
						glItemmt.ReqItemRoute ( sITEM_NEW, ID_CHAR, m_dwCharID, ID_CHAR, 0, EMITEM_ROUTE_GROUND, sITEM_NEW.wTurnNum );												
					}
					
					m_pLandMan->DropOutItem ( pItemDrop->dwGlobID );

					return E_FAIL;
				}
			}
			
			if ( !bDELETE && sCUSTOM.nidDISGUISE!=SNATIVEID(false) )
			{
				if ( sCUSTOM.tDISGUISE != 0 )
				{
					CTime cTIME_LMT(sCUSTOM.tDISGUISE);
					if ( cTIME_LMT.GetYear()!=1970 )
					{
						if ( cTIME_CUR > cTIME_LMT )
						{
							//	�� �������� ������ ���� �?�?
							GLMSG::SNET_INVEN_DEL_ITEM_TIMELMT NetMsgInvenDelTimeLmt;
							NetMsgInvenDelTimeLmt.nidITEM = sCUSTOM.nidDISGUISE;
							m_pGLGaeaServer->SENDTOCLIENT(m_dwClientID,&NetMsgInvenDelTimeLmt);

							//	Note : �?���?���� ����.
							pItemDrop->sItemCustom.tDISGUISE = 0;
							pItemDrop->sItemCustom.nidDISGUISE = SNATIVEID(false);

							/*item color, Juver, 2018/01/08 */
							SITEM* pitem_data_check = GLItemMan::GetInstance().GetItem( pItemDrop->sItemCustom.sNativeID );
							if ( pitem_data_check && pitem_data_check->sBasicOp.bItemColor )
							{
								pItemDrop->sItemCustom.wColor1 = pitem_data_check->sBasicOp.wItemColor1;
								pItemDrop->sItemCustom.wColor2 = pitem_data_check->sBasicOp.wItemColor2;
							}
							else
							{
								pItemDrop->sItemCustom.wColor1 = ITEMCOLOR_WHITE;
								pItemDrop->sItemCustom.wColor2 = ITEMCOLOR_WHITE;
							}
						}
					}
				}
			}		
		}
		// �������� �??�?������ �?�?�?���?( ������ ������ ������?������ �������� ?���?�?���� ���?)
		if ( pItemDrop->sMapID != m_sMapID )	return E_FAIL;

		if ( !pItemDrop->IsTakeItem(m_dwPartyID,m_dwGaeaID) )
		{
			//	�������� �?�?�������?����?�?�?��?�?
			GLMSG::SNETPC_REQ_TAKE_FB NetMsg;
			NetMsg.emCrow = CROW_ITEM;
			NetMsg.emTakeFB = EMTAKE_FB_RESERVED;

			GLGaeaServer::GetInstance().SENDTOCLIENT ( m_dwClientID, &NetMsg );
			return E_FAIL;
		}

		SITEM *pItem = GLItemMan::GetInstance().GetItem(pItemDrop->sItemCustom.sNativeID);
		if ( !pItem )		return E_FAIL;

		if ( pItem->sBasicOp.emItemType==ITEM_QITEM )
		{
			TourchQItem ( pNetMsg->dwID );
			return S_OK;
		}

		//	Note : ��?���?�?�?�? �������� �??�?��? �������� �?���?�?
		//
		GLPARTY_FIELD* pParty = GLGaeaServer::GetInstance().GetParty(m_dwPartyID);
		if ( pParty && !pItem->ISEVENTITEM() )
		{
			bool ballot = pParty->DOITEM_ALLOT ( this, pItemDrop );
			if ( ballot )		return S_OK;
		}

		//	Note : �?�? ������ �?�����?�������� ����.
		//
		if ( pItem->ISEVENTITEM() && m_cInventory.HaveEventItem() )
		{
			//	�?�?�?�? �������� ������ �?��?�?
			GLMSG::SNETPC_REQ_TAKE_FB NetMsg;
			NetMsg.emCrow = CROW_ITEM;
			NetMsg.emTakeFB = EMTAKE_FB_TOO_EVENT_ITEM;

			GLGaeaServer::GetInstance().SENDTOCLIENT ( m_dwClientID, &NetMsg );

			return E_FAIL;
		}

		//	Note : ������ �?���?���� ( �?���?���� ������ ���� ���� �?���? ) ��?���� ���?���?�?��?�� ���� ���� �?�?
		//

#if defined(VN_PARAM) //vietnamtest%%%
		if( m_dwVietnamGainType == GAINTYPE_EMPTY )
		{
 			InsertToVNGainInven( pItemDrop );
		}else{
			InsertToInven ( pItemDrop );
		}
#else
		InsertToInven ( pItemDrop );
#endif


/*
		// ?���� �������� ��?�� && ������ ���?�� �������� �����?�?
		// �?��?�?0 �� �??�?��?���?? DB�� ���� ������ ���?�?
		if ( pItem->sBasicOp.emItemType == ITEM_PET_CARD && pItemDrop->sItemCustom.dwPetID != 0 )
		{
			CExchangePet* pDbAction = new CExchangePet ( m_dwCharID, pItemDrop->sItemCustom.dwPetID );
			GLDBMan* pDBMan = GLGaeaServer::GetInstance().GetDBMan ();
			if ( pDBMan ) pDBMan->AddJob ( pDbAction );
		}
*/

	}
	else if ( pNetMsg->emCrow==CROW_MONEY )
	{
		PMONEYDROP pMoneyDrop = m_pLandMan->GetMoney ( pNetMsg->dwID );

		  
		if ( !pMoneyDrop )
		{
			//	���� ��������?�?
			GLMSG::SNETPC_REQ_TAKE_FB NetMsg;
			NetMsg.emCrow = CROW_MONEY;
			NetMsg.emTakeFB = EMTAKE_FB_OFF;

			GLGaeaServer::GetInstance().SENDTOCLIENT ( m_dwClientID, &NetMsg );
			return E_FAIL;
		}

		// ���?��
		if ( !IsValidBody() )	return E_FAIL;

		//	���?�?
		D3DXVECTOR3 vPos;

		if ( pNetMsg->bPet )	
		{
			PGLPETFIELD pMyPet = GLGaeaServer::GetInstance().GetPET ( m_dwPetGUID );
			if ( pMyPet )	vPos = pMyPet->m_vPos;
		}	
		else vPos = m_vPos;

		const D3DXVECTOR3 &vTarPos = pMoneyDrop->vPos;

		D3DXVECTOR3 vDistance = vPos - vTarPos;
		float fDistance = D3DXVec3Length ( &vDistance );

		WORD wTarBodyRadius = 4;
		WORD wTakeRange = wTarBodyRadius + GETBODYRADIUS() + 2;
		WORD wTakeAbleDis = wTakeRange + 15;

		if ( fDistance>wTakeAbleDis )
		{
			//	�����?�??�?
			GLMSG::SNETPC_REQ_TAKE_FB NetMsg;
			NetMsg.emCrow = CROW_ITEM;
			NetMsg.emTakeFB = EMTAKE_FB_DISTANCE;

			GLGaeaServer::GetInstance().SENDTOCLIENT ( m_dwClientID, &NetMsg );
			return E_FAIL;			
			
		}

		if ( !pMoneyDrop->IsTakeItem(m_dwPartyID,m_dwGaeaID) )
		{
			//	���� �?�?�������?����?�?�?��?�?
			GLMSG::SNETPC_REQ_TAKE_FB NetMsg;
			NetMsg.emCrow = CROW_MONEY;
			NetMsg.emTakeFB = EMTAKE_FB_RESERVED;

			GLGaeaServer::GetInstance().SENDTOCLIENT ( m_dwClientID, &NetMsg );
			return E_FAIL;
		}


		//	Note : ��?���?�?�?�? �������� �??�?��? �������� �?���?�?
		//
		GLPARTY_FIELD* pParty = GLGaeaServer::GetInstance().GetParty(m_dwPartyID);
		if ( pParty )
		{
			bool ballot = pParty->DOMONEY_ALLOT ( this, pMoneyDrop, m_pLandMan );
			if ( ballot )
			{
				return S_OK;
			}
		}

		//	�� �?�?����.
		InsertToInven ( pMoneyDrop );
	}

	return S_OK;
}

//	Note : Field�� ������,���� �?�?���?���?	( �?�?�� �������� ���?�?������. )
//
HRESULT GLChar::MsgReqFieldToHold ( NET_MSG_GENERIC* nmg )
{
	GLMSG::SNETPC_REQ_FIELD_TO_HOLD *pNetMsg = reinterpret_cast<GLMSG::SNETPC_REQ_FIELD_TO_HOLD*> ( nmg );

	PITEMDROP pItemDrop = m_pLandMan->GetItem ( pNetMsg->dwGlobID );

	// �??�� �������� �?�?������ �?���?���� ? ���?���?�?
	// ��?�������?���?�?�?���� �����?�?�?�?
#if defined(VN_PARAM) //vietnamtest%%%
	if( m_dwVietnamGainType == GAINTYPE_EMPTY )	return E_FAIL;
#endif

	if ( !pItemDrop )
	{
		//	�������� ��������?�?
		GLMSG::SNETPC_REQ_TAKE_FB NetMsg;
		NetMsg.emCrow = CROW_ITEM;
		NetMsg.emTakeFB = EMTAKE_FB_OFF;

		GLGaeaServer::GetInstance().SENDTOCLIENT ( m_dwClientID, &NetMsg );
		return S_FALSE;
	}

	// �������� �??�?������ �?�?�?���?( ������ ������ ������?������ �������� ?���?�?���� ���?)
	if ( pItemDrop->sMapID != m_sMapID )	return S_FALSE;

	const SITEM *pItemData = GLItemMan::GetInstance().GetItem(pItemDrop->sItemCustom.sNativeID);
	if ( !pItemData )	return S_FALSE;

	if ( !pItemDrop->IsTakeItem(m_dwPartyID,m_dwGaeaID) )
	{
		//	�������� �?�?�������?����?�?�?��?�?
		GLMSG::SNETPC_REQ_TAKE_FB NetMsg;
		NetMsg.emCrow = CROW_ITEM;
		NetMsg.emTakeFB = EMTAKE_FB_RESERVED;

		GLGaeaServer::GetInstance().SENDTOCLIENT ( m_dwClientID, &NetMsg );
		return S_FALSE;
	}

	if ( pItemData->sBasicOp.emItemType==ITEM_QITEM )
	{
		TourchQItem ( pNetMsg->dwGlobID );
		return S_OK;
	}

	//	Note : ��?���?�?�?�? �������� �??�?��? �������� �?���?�?
	//
	GLPARTY_FIELD* pParty = GLGaeaServer::GetInstance().GetParty(m_dwPartyID);
	if ( pParty && !pItemData->ISEVENTITEM() )
	{
		bool ballot = pParty->DOITEM_ALLOT ( this, pItemDrop );
		if ( ballot )		return S_OK;
	}

	//	Note : �?�? ������ �?�����?�������� ����.
	//
	if ( pItemData->ISEVENTITEM() && m_cInventory.HaveEventItem() )
	{
		//	�?�?�?�? �������� ������ �?��?�?
		GLMSG::SNETPC_REQ_TAKE_FB NetMsg;
		NetMsg.emCrow = CROW_ITEM;
		NetMsg.emTakeFB = EMTAKE_FB_TOO_EVENT_ITEM;

		GLGaeaServer::GetInstance().SENDTOCLIENT ( m_dwClientID, &NetMsg );

		return S_FALSE;
	}

	//	Field�� �?���?�������� �?�?��.
	HOLD_ITEM ( pItemDrop->sItemCustom );

	//	Note :�������� ���� ���� ���?���?
	//
	GLITEMLMT::GetInstance().ReqItemRoute ( pItemDrop->sItemCustom, ID_CHAR, 0, ID_CHAR, m_dwCharID, EMITEM_ROUTE_CHAR, pItemDrop->sItemCustom.wTurnNum );

	//	[�??���? �?���?�?�?
	GLMSG::SNETPC_PUTON_UPDATE NetMsg_PutOn;
	NetMsg_PutOn.emSlot = SLOT_HOLD;
	NetMsg_PutOn.sItemCustom = pItemDrop->sItemCustom;
	GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsg_PutOn);

	//	Note : ������ Land���� ����.
	m_pLandMan->DropOutItem ( pItemDrop->dwGlobID );

	return S_OK;
}

//	Note : Inventory�� �������� �?�?���?���?
//
HRESULT GLChar::MsgReqInvenToHold ( NET_MSG_GENERIC* nmg )
{
	GLMSG::SNETPC_REQ_INVEN_TO_HOLD *pNetMsg = reinterpret_cast<GLMSG::SNETPC_REQ_INVEN_TO_HOLD*> ( nmg );
	
	static GLMSG::SNETPC_REQ_HOLD_FB NetMsg_fb(NET_MSG_GCTRL_REQ_INVEN_TO_HOLD,EMHOLD_FB_OFF);

	//	�����?������ ��?�� �?�?
	SINVENITEM *pInvenItem = m_cInventory.GetItem ( pNetMsg->wPosX, pNetMsg->wPosY );
	if ( !pInvenItem )
	{
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsg_fb);
		return S_FALSE;
	}

	//	�?�?�� �������� ������.
	if ( VALID_HOLD_ITEM() )
	{
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsg_fb);
		return S_FALSE;
	}

	SITEM* pITEM = GLItemMan::GetInstance().GetItem( pInvenItem->sItemCustom.sNativeID );
	if ( !pITEM ) return S_FALSE;

	//fix pet bug
	PGLPETFIELD pMyPet = GLGaeaServer::GetInstance().GetPET ( m_dwPetGUID );
	if ( pMyPet )	
	{
		if( pMyPet->IsValid() && pITEM->sBasicOp.emItemType == ITEM_PET_CARD )	return S_FALSE;
	}

	if ( pITEM->sBasicOp.emItemType == ITEM_PET_CARD && m_bGetPetFromDB )
	{
		GLGaeaServer::GetInstance().GetConsoleMsg()->Write( "PetCard Inven to Hold Error, m_bGetPetFromDB : %d",
															 m_bGetPetFromDB );
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsg_fb);
		return S_FALSE;
	}

	//	�?? �?�?������ ���?
	SINVENITEM sInven_BackUp = *pInvenItem;

	//	�??�� ���� �������� ����.
	m_cInventory.DeleteItem ( sInven_BackUp.wPosX, sInven_BackUp.wPosY );

	{
		SITEM* pItem = GLItemMan::GetInstance().GetItem ( sInven_BackUp.sItemCustom.sNativeID );
		if ( pItem )
		{
			char szTempChar[512] = {0,};
			string str;
			_snprintf( szTempChar, sizeof(szTempChar)-1, ",[%s][%s], \313\302\324\272\250\322\241\340\273\351\242\326\351\271\266\327\315 %02d_%02d, %s x(%d/%d), GenNum(%d)", m_szUID, m_szName, 
									sInven_BackUp.sItemCustom.sNativeID.wMainID,
									sInven_BackUp.sItemCustom.sNativeID.wSubID,
									pITEM->GetName(),
									sInven_BackUp.sItemCustom.wTurnNum,
									pITEM->sDrugOp.wPileNum,
									sInven_BackUp.sItemCustom.lnGenNum);
			str = szTempChar;
			CString strName;
			strName.Format ( "%d.csv",m_dwUserID );
			CDebugSet::ToFileWithTime ( strName.GetString(),"%s", str.c_str() );
		}
	}

	//	�?? �?���?�������� �?�?��.
	HOLD_ITEM ( sInven_BackUp.sItemCustom );

	//	[�??���? �?���?�?�?	- �??�� ������ ����.
	GLMSG::SNETPC_INVEN_DELETE NetMsg;
	NetMsg.wPosX = sInven_BackUp.wPosX;
	NetMsg.wPosY = sInven_BackUp.wPosY;
	GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsg);

	//	[�??���? �?? �?���?�������� �?�?��.
	GLMSG::SNETPC_PUTON_UPDATE NetMsg_PutOn;
	NetMsg_PutOn.emSlot = SLOT_HOLD;
	NetMsg_PutOn.sItemCustom = sInven_BackUp.sItemCustom;
	GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsg_PutOn);

	return S_OK;
}

HRESULT GLChar::MsgReqHoldArray ( NET_MSG_GENERIC* nmg )
{
	if ( !IsValidBody() )	return E_FAIL;

	std::vector<SITEMCUSTOM>	vecPILE;
	std::vector<SNATIVEID>	vecPILEDEL;
	std::vector<SITEMCUSTOM>	vecDEL;
	std::vector<SNATIVEID>	vecDEL2;
	GLInventory::CELL_MAP &ItemMap = *m_cInventory.GetItemList();
	GLInventory::CELL_MAP_ITER iter = ItemMap.begin();
	for ( ; iter!=ItemMap.end(); ++iter )
	{
		if (!(*iter).second ) continue;
		SINVENITEM &sINVENITEM = *(*iter).second;
		SITEMCUSTOM &sITEMCUSTOM = sINVENITEM.sItemCustom;
		SITEM* pHoldData = GLItemMan::GetInstance().GetItem ( sITEMCUSTOM.sNativeID );
		if ( !pHoldData ) continue;
		if( pHoldData && pHoldData->ISPILE() )  
		{
			vecPILE.push_back ( sITEMCUSTOM ); 
			vecPILEDEL.push_back ( SNATIVEID(sINVENITEM.wPosX,sINVENITEM.wPosY) );
		}
		else
		{
			vecDEL.push_back ( sITEMCUSTOM );
			vecDEL2.push_back ( SNATIVEID(sINVENITEM.wPosX,sINVENITEM.wPosY) );
		}
		
	}

	if ( !vecDEL2.empty() )
	for ( DWORD i=0; i<vecDEL2.size(); ++i )
	{
		m_cInventory.DeleteItem ( vecDEL2[i].wMainID, vecDEL2[i].wSubID );
		GLMSG::SNETPC_INVEN_DELETE NetMsgDelete;
		NetMsgDelete.wPosX = vecDEL2[i].wMainID;
		NetMsgDelete.wPosY = vecDEL2[i].wSubID;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgDelete);
	}

	if ( !vecPILEDEL.empty() )
	for ( DWORD i=0; i<vecPILEDEL.size(); ++i )
	{
		m_cInventory.DeleteItem ( vecPILEDEL[i].wMainID, vecPILEDEL[i].wSubID );
		GLMSG::SNETPC_INVEN_DELETE NetMsgDelete;
		NetMsgDelete.wPosX = vecPILEDEL[i].wMainID;
		NetMsgDelete.wPosY = vecPILEDEL[i].wSubID;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgDelete);
	}

	if ( !vecDEL.empty() )
	{
		for ( DWORD b=0; b<vecDEL.size(); ++b )
		for ( DWORD c=0; c<vecDEL.size()-1; ++c )
		{
			SITEM* pHoldData = GLItemMan::GetInstance().GetItem ( vecDEL[c].sNativeID );
			if ( !pHoldData )
			{
				//MessageBox(NULL,"if ( !pHoldData )","vecDEL",NULL);
				continue;
			}
			SITEM* pHoldData2 = GLItemMan::GetInstance().GetItem ( vecDEL[c+1].sNativeID );
			if ( !pHoldData2 )
			{
			//	MessageBox(NULL,"if ( !pHoldData2 )","vecDEL",NULL);
				continue;
			}
			BOOL bCOMPARE = FALSE;
			if ( pHoldData->sBasicOp.emItemType > pHoldData2->sBasicOp.emItemType ) bCOMPARE = TRUE;
			else if ( pHoldData->sBasicOp.emItemType == pHoldData2->sBasicOp.emItemType )
			{
				if ( pHoldData->sBasicOp.emItemType == ITEM_SUIT )
				{
					if ( pHoldData->sSuitOp.emSuit == pHoldData2->sSuitOp.emSuit )
					{
						if ( pHoldData->sSuitOp.emSuit == SUIT_HANDHELD )
						{
							if ( pHoldData->sSuitOp.emAttack > pHoldData2->sSuitOp.emAttack ) bCOMPARE = TRUE;
						}
						else bCOMPARE = TRUE;
					}
					else if ( pHoldData->sSuitOp.emSuit > pHoldData2->sSuitOp.emSuit ) bCOMPARE = TRUE;
				}
				else bCOMPARE = TRUE;
			}

			if ( bCOMPARE ) 
			{
				SITEMCUSTOM sCUSTOM = vecDEL[c+1];
				vecDEL[c+1] = vecDEL[c];
				vecDEL[c] = sCUSTOM;
			}
		}

		WORD _X = 0, _Y = 0;
		for( int i = 0; i < vecDEL.size(); i++ )
		{		
			SITEM* pHoldData = GLItemMan::GetInstance().GetItem ( vecDEL[i].sNativeID );
			if ( !pHoldData )
			{
				//MessageBox(NULL,"if ( !pHoldData )","",NULL);
				continue;
			}
			BOOL bOk = m_cInventory.IsInsertable ( pHoldData->sBasicOp.wInvenSizeX, pHoldData->sBasicOp.wInvenSizeY, _X, _Y );
			if ( !bOk )
			{
				bOk = m_cInventory.FindInsrtable ( pHoldData->sBasicOp.wInvenSizeX, pHoldData->sBasicOp.wInvenSizeY, _X, _Y );
				if ( !bOk )
				{
					//MessageBox(NULL,"bOk = m_cInventory.FindInsrtable ( pHoldData->sBasicOp.wInvenSizeX, pHoldData->sBasicOp.wInvenSizeY, _X, _Y );","",NULL);
					continue;
				}
			}
			bOk = m_cInventory.InsertItem ( vecDEL[i], _X, _Y );
			if ( !bOk )	
			{
				//MessageBox(NULL,"!bOk = m_cInventory.InsertItem ( vecDEL[i], _X, _Y );","",NULL);
				continue;
			}
			
					
			SINVENITEM sINVENITEM = *m_cInventory.FindPosItem ( _X, _Y );
					
			GLMSG::SNETPC_INVEN_INSERT NetMsg_Inven_Insert;
			NetMsg_Inven_Insert.Data = sINVENITEM;
			GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsg_Inven_Insert);

			SITEM *pITEM = GLItemMan::GetInstance().GetItem ( sINVENITEM.sItemCustom.sNativeID );
			if ( pITEM && pITEM->IsTIMELMT() )
			{
				if ( pITEM->sDrugOp.tTIME_LMT != 0 )
				{
					const CTime cTIME_CUR = CTime::GetCurrentTime();

					CTimeSpan cSPAN(pITEM->sDrugOp.tTIME_LMT);
					CTime cTIME_LMT(sINVENITEM.sItemCustom.tBORNTIME);
					cTIME_LMT += cSPAN;

					if ( cTIME_CUR > cTIME_LMT )
					{
						if ( pITEM->sBasicOp.emItemType == ITEM_VEHICLE && sINVENITEM.sItemCustom.dwVehicleID != 0 )
						{
							GLVEHICLE* pNewVehicle = new GLVEHICLE();
							CGetVehicle* pGetVehicle = new CGetVehicle ( pNewVehicle, 
														sINVENITEM.sItemCustom.dwVehicleID, 
														m_dwClientID, 
														m_dwCharID, 
														true );
							GLDBMan* pDBMan = GLGaeaServer::GetInstance().GetDBMan ();
							if ( pDBMan ) pDBMan->AddJob ( pGetVehicle );
						}

						if ( pITEM->sBasicOp.emItemType == ITEM_PET_CARD && sINVENITEM.sItemCustom.dwPetID != 0 )
						{
							CDeletePet* pDbAction = new CDeletePet ( m_dwCharID, sINVENITEM.sItemCustom.dwPetID );
							GLDBMan* pDBMan = GLGaeaServer::GetInstance().GetDBMan ();
							if ( pDBMan ) pDBMan->AddJob ( pDbAction );

							PGLPETFIELD pMyPet = GLGaeaServer::GetInstance().GetPET ( m_dwPetGUID );
							if ( pMyPet && sINVENITEM.sItemCustom.dwPetID == pMyPet->m_dwPetID )
							{
								pMyPet->UpdateTimeLmtItem ( this );

								for ( WORD i = 0; i < PET_ACCETYPE_SIZE; ++i )
								{
									CItemDrop cDropItem;
									cDropItem.sItemCustom = pMyPet->m_PutOnItems[i];
									if ( IsInsertToInven ( &cDropItem ) ) InsertToInven ( &cDropItem );
									else
									{
										if ( m_pLandMan )
										{
											m_pLandMan->DropItem ( m_vPos, 
																&(cDropItem.sItemCustom), 
																EMGROUP_ONE, 
																m_dwGaeaID );
										}
									}
								}

								GLGaeaServer::GetInstance().ReserveDropOutPet ( SDROPOUTPETINFO(pMyPet->m_dwGUID,true,false) );

								CGetRestorePetList *pDbAction = new CGetRestorePetList ( m_dwCharID, m_dwClientID );
								if ( pDBMan ) pDBMan->AddJob ( pDbAction );
							}
							else
							{
								GLPET* pNewPet = new GLPET ();
								CGetPet* pGetPet = new CGetPet ( pNewPet, 
																sINVENITEM.sItemCustom.dwPetID, 
																m_dwClientID, 
																m_dwCharID,
																sINVENITEM.wPosX,
																sINVENITEM.wPosY,
																true );
								GLDBMan* pDBMan = GLGaeaServer::GetInstance().GetDBMan ();
								if ( pDBMan ) pDBMan->AddJob ( pGetPet );
							}
						}

						GLMSG::SNETPC_INVEN_DELETE NetMsgInvenDel;
						NetMsgInvenDel.wPosX = sINVENITEM.wPosX;
						NetMsgInvenDel.wPosY = sINVENITEM.wPosY;
						GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgInvenDel);

						GLMSG::SNET_INVEN_DEL_ITEM_TIMELMT NetMsgInvenDelTimeLmt;
						NetMsgInvenDelTimeLmt.nidITEM = sINVENITEM.sItemCustom.sNativeID;
						GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgInvenDelTimeLmt);

						m_cInventory.DeleteItem ( sINVENITEM.wPosX, sINVENITEM.wPosY );
					
						if ( sINVENITEM.sItemCustom.nidDISGUISE!=SNATIVEID(false) )
						{
							SITEM *pONE = GLItemMan::GetInstance().GetItem ( sINVENITEM.sItemCustom.nidDISGUISE );
							if ( !pONE )		continue;

							SITEMCUSTOM sITEM_NEW;
							sITEM_NEW.sNativeID = sINVENITEM.sItemCustom.nidDISGUISE;
							CTime cTIME = CTime::GetCurrentTime();
							if ( sINVENITEM.sItemCustom.tDISGUISE!=0 && pONE->sDrugOp.tTIME_LMT!= 0 )
							{
								cTIME = CTime(sINVENITEM.sItemCustom.tDISGUISE);

								CTimeSpan tLMT(pONE->sDrugOp.tTIME_LMT);
								cTIME -= tLMT;
							}

							sITEM_NEW.tBORNTIME = cTIME.GetTime();
							sITEM_NEW.wTurnNum = 1;
							sITEM_NEW.cGenType = EMGEN_BILLING;
							sITEM_NEW.cChnID = (BYTE)GLGaeaServer::GetInstance().GetServerChannel();
							sITEM_NEW.cFieldID = (BYTE)GLGaeaServer::GetInstance().GetFieldSvrID();
							sITEM_NEW.lnGenNum = GLITEMLMT::GetInstance().RegItemGen ( sITEM_NEW.sNativeID, (EMITEMGEN)sITEM_NEW.cGenType );

							BOOL bOk = m_cInventory.IsInsertable ( pONE->sBasicOp.wInvenSizeX, pONE->sBasicOp.wInvenSizeY, _X, _Y );
							if ( !bOk )			continue;

							m_cInventory.InsertItem ( sITEM_NEW, _X, _Y );
							SINVENITEM *pINSERT_ITEM = m_cInventory.GetItem ( _X, _Y );

							GLMSG::SNETPC_INVEN_INSERT NetItemInsert;
							NetItemInsert.Data = *pINSERT_ITEM;
							GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetItemInsert);

							GLITEMLMT::GetInstance().ReqItemRoute ( pINSERT_ITEM->sItemCustom, ID_CHAR, 0, ID_CHAR, m_dwCharID, EMITEM_ROUTE_CHAR, pINSERT_ITEM->sItemCustom.wTurnNum );
						}
					}
				}
			}
			
			if ( _X < 5 ) _X++;
			else
			{
				_X = 0;
				_Y++;
			}
		}
	}

	if ( !vecPILE.empty() )
	{
		for ( DWORD b=0; b<vecPILE.size(); ++b )
		for ( DWORD c=0; c<vecPILE.size()-1; ++c )
		{
			SITEM* pHoldData = GLItemMan::GetInstance().GetItem ( vecPILE[c].sNativeID );
			if ( !pHoldData )	continue;
			
			SITEM* pHoldData2 = GLItemMan::GetInstance().GetItem ( vecPILE[c+1].sNativeID );
			if ( !pHoldData2 )	continue;
			
			BOOL bCOMPARE = FALSE;
			
			if ( pHoldData->sBasicOp.sNativeID.dwID > pHoldData2->sBasicOp.sNativeID.dwID ) bCOMPARE = TRUE;
			else if ( pHoldData->sBasicOp.sNativeID == pHoldData2->sBasicOp.sNativeID && vecPILE[c].wTurnNum != vecPILE[c+1].wTurnNum ) bCOMPARE = TRUE;
			
			if ( bCOMPARE ) 
			{
				SITEMCUSTOM sCUSTOM = vecPILE[c+1];
				vecPILE[c+1] = vecPILE[c];
				vecPILE[c] = sCUSTOM;
			}
		}

		WORD _X = 0, _Y = 0;
		for( int i = 0; i < vecPILE.size(); i++ )
		{		
			SITEM* pHoldData = GLItemMan::GetInstance().GetItem ( vecPILE[i].sNativeID );
			if ( !pHoldData )
			{
				//MessageBox(NULL,"if ( !pHoldData )",NULL,NULL);
				continue;
			}
			BOOL bOk = m_cInventory.IsInsertable ( pHoldData->sBasicOp.wInvenSizeX, pHoldData->sBasicOp.wInvenSizeY, _X, _Y );
			if ( !bOk )
			{
				bOk = m_cInventory.FindInsrtable ( pHoldData->sBasicOp.wInvenSizeX, pHoldData->sBasicOp.wInvenSizeY, _X, _Y );
				if ( !bOk )
				{
					//MessageBox(NULL,"bOk = m_cInventory.FindInsrtable ( pHoldData->sBasicOp.wInvenSizeX, pHoldData->sBasicOp.wInvenSizeY, _X, _Y );","",NULL);
					continue;
				}
			}
			bOk = m_cInventory.InsertItem ( vecPILE[i], _X, _Y );
			if ( !bOk )	
			{
				//MessageBox(NULL,"!bOk = m_cInventory.InsertItem ( vecPILE[i], _X, _Y );","",NULL);
				continue;
			}
			
			SINVENITEM sINVENITEM = *m_cInventory.FindPosItem ( _X, _Y );
			
			GLMSG::SNETPC_INVEN_INSERT NetMsg_Inven_Insert;
			NetMsg_Inven_Insert.Data = sINVENITEM;
			GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsg_Inven_Insert);

			SITEM *pITEM = GLItemMan::GetInstance().GetItem ( sINVENITEM.sItemCustom.sNativeID );
			if ( pITEM && pITEM->IsTIMELMT() )
			{
				if ( pITEM->sDrugOp.tTIME_LMT != 0 )
				{
					const CTime cTIME_CUR = CTime::GetCurrentTime();

					CTimeSpan cSPAN(pITEM->sDrugOp.tTIME_LMT);
					CTime cTIME_LMT(sINVENITEM.sItemCustom.tBORNTIME);
					cTIME_LMT += cSPAN;

					if ( cTIME_CUR > cTIME_LMT )
					{
						GLMSG::SNETPC_INVEN_DELETE NetMsgInvenDel;
						NetMsgInvenDel.wPosX = sINVENITEM.wPosX;
						NetMsgInvenDel.wPosY = sINVENITEM.wPosY;
						GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgInvenDel);

						GLMSG::SNET_INVEN_DEL_ITEM_TIMELMT NetMsgInvenDelTimeLmt;
						NetMsgInvenDelTimeLmt.nidITEM = sINVENITEM.sItemCustom.sNativeID;
						GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgInvenDelTimeLmt);

						m_cInventory.DeleteItem ( sINVENITEM.wPosX, sINVENITEM.wPosY );
					
					}
				}
			}

			if ( _X < 5 ) _X++;
			else
			{
				_X = 0;
				_Y++;
			}
		}
				GLInventory::CELL_MAP &ItemMapLoop = *m_cInventory.GetItemList();
				GLInventory::CELL_MAP_ITER iter_Loop = ItemMapLoop.begin();
				for ( ; iter_Loop!=ItemMapLoop.end(); ++iter_Loop )
				{
					if (!(*iter_Loop).second ) continue;
					GLInventory::CELL_MAP &ItemMapComp = *m_cInventory.GetItemList();
					GLInventory::CELL_MAP_ITER iter_comp = ItemMapComp.begin();
					for ( ; iter_comp!=ItemMapComp.end(); ++iter_comp )
					{
						if (!(*iter_comp).second ) continue;
						SINVENITEM* sINVENITEM = (*iter_comp).second;
						if ( sINVENITEM )
						{
						SITEMCUSTOM& sItemCustom = sINVENITEM->sItemCustom;
						SITEM *pITEMc = GLItemMan::GetInstance().GetItem ( sItemCustom.sNativeID );
						if ( pITEMc && pITEMc->ISPILE() )
						{
							GLInventory::CELL_MAP &ItemMap = *m_cInventory.GetItemList();
							GLInventory::CELL_MAP_ITER iter = ItemMap.begin();
							for ( ; iter!=ItemMap.end(); ++iter )
							{
								if (!(*iter).second ) continue;
								SINVENITEM* pInvenItem = (*iter).second;
								if ( pInvenItem )
								{
								SITEMCUSTOM& sItemCustoms = pInvenItem->sItemCustom;
								SITEM *pITEM = GLItemMan::GetInstance().GetItem ( pInvenItem->sItemCustom.sNativeID );

								if ( pITEM && pITEM->ISPILE() )
								{
									if ( pITEM->sBasicOp.sNativeID == pITEMc->sBasicOp.sNativeID )
									{
										if( sINVENITEM != pInvenItem ) // compare two
										{
											WORD wINVENX = pITEMc->sBasicOp.wInvenSizeX;
											WORD wINVENY = pITEMc->sBasicOp.wInvenSizeY;

											WORD wPILENUM = pITEMc->sDrugOp.wPileNum;
											SNATIVEID sNID = pITEMc->sBasicOp.sNativeID;

											WORD wREQINSRTNUM = ( sItemCustom.wTurnNum );
											
											if ( sItemCustoms.sNativeID != sItemCustom.sNativeID )	continue;
											if ( sItemCustoms.wTurnNum>=wPILENUM )		continue;
											if ( sItemCustom.wTurnNum>=wPILENUM )		continue;
											WORD wSURPLUSNUM = wPILENUM - sItemCustoms.wTurnNum;

											if ( wREQINSRTNUM > wSURPLUSNUM )
											{
												//MessageBox(NULL,"if ( wREQINSRTNUM > wSURPLUSNUM )",NULL,NULL);
											
												sItemCustoms.wTurnNum = wPILENUM;

												GLMSG::SNETPC_INVEN_DRUG_UPDATE NetMsg;
												NetMsg.wPosX = pInvenItem->wPosX;
												NetMsg.wPosY = pInvenItem->wPosY;
												NetMsg.wTurnNum = sItemCustoms.wTurnNum;
												GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsg);

												wREQINSRTNUM -= wSURPLUSNUM;
											}
											else
											{
												sItemCustoms.wTurnNum += wREQINSRTNUM;

												GLMSG::SNETPC_INVEN_DRUG_UPDATE NetMsg;
												NetMsg.wPosX = pInvenItem->wPosX;
												NetMsg.wPosY = pInvenItem->wPosY;
												NetMsg.wTurnNum = sItemCustoms.wTurnNum;
												GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsg);

												GLMSG::SNETPC_UPDATE_MONEY NetMsgMoney;
												NetMsgMoney.lnMoney = m_lnMoney;
												GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgMoney);

												m_cInventory.DeleteItem ( sINVENITEM->wPosX, sINVENITEM->wPosY );
												GLMSG::SNETPC_INVEN_DELETE NetMsgInvenDel;
												NetMsgInvenDel.wPosX = sINVENITEM->wPosX;
												NetMsgInvenDel.wPosY = sINVENITEM->wPosY;
												GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgInvenDel);
												
												break;
											}
											
											WORD wONENUM = wREQINSRTNUM / wPILENUM;
											WORD wITEMNUM = wONENUM;

											//	���?�?�������� ��?��.
											WORD wSPLITNUM = wREQINSRTNUM % wPILENUM;
											if ( wSPLITNUM > 0 )				wITEMNUM += 1;
											if ( wSPLITNUM==0 && wITEMNUM>=1 )	wSPLITNUM = wPILENUM;

											for ( WORD i=0; i<wITEMNUM; ++i )
											{
												WORD wInsertPosX(0), wInsertPosY(0);
												BOOL bITEM_SPACE = m_cInventory.FindInsrtable ( wINVENX, wINVENY, wInsertPosX, wInsertPosY );
												GASSERT(bITEM_SPACE&&"���� ������ �?�?�?�� �?�?�������� �?�����?������ ������.");

												//	Note : ���?�?�������� �?���?
												//
												SITEMCUSTOM sITEMCUSTOM(sItemCustom.sNativeID);
												sITEMCUSTOM.tBORNTIME = sItemCustom.tBORNTIME;

												sITEMCUSTOM.cGenType = sItemCustom.cGenType;
												sITEMCUSTOM.cChnID = sItemCustom.cChnID;
												sITEMCUSTOM.cFieldID = sItemCustom.cFieldID;

												if ( wITEMNUM==(i+1) )	sITEMCUSTOM.wTurnNum = wSPLITNUM;	//	������ �������� �?���?
												else					sITEMCUSTOM.wTurnNum = wPILENUM;	//	�?�?���� ������.

												m_cInventory.InsertItem ( sITEMCUSTOM, wInsertPosX, wInsertPosY );	//	�?��?�� �?��?�?

												//	�?? ������ �?��?�?�?���?
												GLMSG::SNETPC_INVEN_INSERT NetMsgInven;
												NetMsgInven.Data = *m_cInventory.GetItem ( wInsertPosX, wInsertPosY );
												GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgInven);
												
												m_cInventory.DeleteItem ( sINVENITEM->wPosX, sINVENITEM->wPosY );
												GLMSG::SNETPC_INVEN_DELETE NetMsgInvenDel;
												NetMsgInvenDel.wPosX = sINVENITEM->wPosX;
												NetMsgInvenDel.wPosY = sINVENITEM->wPosY;
												GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgInvenDel);
											}
											break;
										}
									}
								}
							}
						}
					}
				}
			}
		}
	}
	{
		vecPILEDEL.clear();
		vecPILE.clear();
		
		GLInventory::CELL_MAP &ItemMap = *m_cInventory.GetItemList();
		GLInventory::CELL_MAP_ITER iter = ItemMap.begin();
		for ( ; iter!=ItemMap.end(); ++iter )
		{
			if (!(*iter).second ) continue;
			SINVENITEM &sINVENITEM = *(*iter).second;
			SITEMCUSTOM &sITEMCUSTOM = sINVENITEM.sItemCustom;
			SITEM* pHoldData = GLItemMan::GetInstance().GetItem ( sITEMCUSTOM.sNativeID );
			if ( !pHoldData ) continue;
			if( pHoldData && pHoldData->ISPILE() )  
			{
				vecPILE.push_back ( sITEMCUSTOM ); 
				vecPILEDEL.push_back ( SNATIVEID(sINVENITEM.wPosX,sINVENITEM.wPosY) );
			}
		}

		if ( !vecPILEDEL.empty() )
		for ( DWORD i=0; i<vecPILEDEL.size(); ++i )
		{
			m_cInventory.DeleteItem ( vecPILEDEL[i].wMainID, vecPILEDEL[i].wSubID );
			GLMSG::SNETPC_INVEN_DELETE NetMsgDelete;
			NetMsgDelete.wPosX = vecPILEDEL[i].wMainID;
			NetMsgDelete.wPosY = vecPILEDEL[i].wSubID;
			GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgDelete);
		}

		for ( DWORD b=0; b<vecPILE.size(); ++b )
		for ( DWORD c=0; c<vecPILE.size()-1; ++c )
		{
			SITEM* pHoldData = GLItemMan::GetInstance().GetItem ( vecPILE[c].sNativeID );
			if ( !pHoldData )	continue;
			
			SITEM* pHoldData2 = GLItemMan::GetInstance().GetItem ( vecPILE[c+1].sNativeID );
			if ( !pHoldData2 )	continue;
			
			BOOL bCOMPARE = FALSE;
			
			if ( pHoldData->sBasicOp.sNativeID.dwID > pHoldData2->sBasicOp.sNativeID.dwID ) bCOMPARE = TRUE;
			else if ( pHoldData->sBasicOp.sNativeID == pHoldData2->sBasicOp.sNativeID && vecPILE[c].wTurnNum != vecPILE[c+1].wTurnNum ) bCOMPARE = TRUE;
			
			if ( bCOMPARE ) 
			{
				SITEMCUSTOM sCUSTOM = vecPILE[c+1];
				vecPILE[c+1] = vecPILE[c];
				vecPILE[c] = sCUSTOM;
			}
		}

		WORD _X = 0, _Y = 0;
		for( int i = 0; i < vecPILE.size(); i++ )
		{		
			SITEM* pHoldData = GLItemMan::GetInstance().GetItem ( vecPILE[i].sNativeID );
			if ( !pHoldData )
			{
				//MessageBox(NULL,"if ( !pHoldData )",NULL,NULL);
				continue;
			}
			BOOL bOk = m_cInventory.IsInsertable ( pHoldData->sBasicOp.wInvenSizeX, pHoldData->sBasicOp.wInvenSizeY, _X, _Y );
			if ( !bOk )
			{
				bOk = m_cInventory.FindInsrtable ( pHoldData->sBasicOp.wInvenSizeX, pHoldData->sBasicOp.wInvenSizeY, _X, _Y );
				if ( !bOk )
				{
					//MessageBox(NULL,"bOk = m_cInventory.FindInsrtable ( pHoldData->sBasicOp.wInvenSizeX, pHoldData->sBasicOp.wInvenSizeY, _X, _Y );","",NULL);
					continue;
				}
			}
			bOk = m_cInventory.InsertItem ( vecPILE[i], _X, _Y );
			if ( !bOk )	
			{
				//MessageBox(NULL,"!bOk = m_cInventory.InsertItem ( vecPILE[i], _X, _Y );","",NULL);
				continue;
			}
			
			SINVENITEM sINVENITEM = *m_cInventory.FindPosItem ( _X, _Y );
			
			GLMSG::SNETPC_INVEN_INSERT NetMsg_Inven_Insert;
			NetMsg_Inven_Insert.Data = sINVENITEM;
			GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsg_Inven_Insert);

			SITEM *pITEM = GLItemMan::GetInstance().GetItem ( sINVENITEM.sItemCustom.sNativeID );
			if ( pITEM && pITEM->IsTIMELMT() )
			{
				if ( pITEM->sDrugOp.tTIME_LMT != 0 )
				{
					const CTime cTIME_CUR = CTime::GetCurrentTime();

					CTimeSpan cSPAN(pITEM->sDrugOp.tTIME_LMT);
					CTime cTIME_LMT(sINVENITEM.sItemCustom.tBORNTIME);
					cTIME_LMT += cSPAN;

					if ( cTIME_CUR > cTIME_LMT )
					{
						GLMSG::SNETPC_INVEN_DELETE NetMsgInvenDel;
						NetMsgInvenDel.wPosX = sINVENITEM.wPosX;
						NetMsgInvenDel.wPosY = sINVENITEM.wPosY;
						GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgInvenDel);

						GLMSG::SNET_INVEN_DEL_ITEM_TIMELMT NetMsgInvenDelTimeLmt;
						NetMsgInvenDelTimeLmt.nidITEM = sINVENITEM.sItemCustom.sNativeID;
						GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgInvenDelTimeLmt);

						m_cInventory.DeleteItem ( sINVENITEM.wPosX, sINVENITEM.wPosY );
					
					}
				}
			}

			if ( _X < 5 ) _X++;
			else
			{
				_X = 0;
				_Y++;
			}
		}
	}

	vecPILEDEL.clear();
	vecPILE.clear();
	vecDEL.clear();
	vecDEL2.clear();
	return S_OK;
}

HRESULT GLChar::MsgReqInvenExHold ( NET_MSG_GENERIC* nmg )
{
	GLMSG::SNETPC_REQ_INVEN_EX_HOLD *pNetMsg = reinterpret_cast<GLMSG::SNETPC_REQ_INVEN_EX_HOLD*> ( nmg );

	if ( !VALID_HOLD_ITEM() )
	{
		return S_FALSE;
	}

	SINVENITEM *pInvenItem = m_cInventory.GetItem ( pNetMsg->wPosX, pNetMsg->wPosY );
	if ( !pInvenItem )
	{
		return S_FALSE;
	}

	SINVENITEM sInven_BackUp = *pInvenItem;		//	�?? �?�?������ ���?
	
	WORD wPosX = sInven_BackUp.wPosX;			//	������ ��?.
	WORD wPosY = sInven_BackUp.wPosY;

	SITEMCUSTOM sItemHold = GET_HOLD_ITEM();	//	�?�?�� ������ ���?

#if defined(VN_PARAM) //vietnamtest%%%
		if ( sItemHold.bVietnamGainItem )	return S_FALSE;
#endif

	SITEM* pInvenData = GLItemMan::GetInstance().GetItem ( sInven_BackUp.sItemCustom.sNativeID );
	SITEM* pHoldData = GLItemMan::GetInstance().GetItem ( sItemHold.sNativeID );
	if ( !pInvenData || !pHoldData )	return S_FALSE;

	//	Note : ���� �?�?�?�?���������� ����.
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
			//	Note : ��? �� ����.
			pInvenItem->sItemCustom.wTurnNum = wTurnNum;
			
			{
				char szTempChar[512] = {0,};
				string str;
				_snprintf( szTempChar, sizeof(szTempChar)-1, "[%s][%s], \303\307\301\241\315\247\344\315\340\267\347\301\265\351\271\267\322\247 %02d_%02d, %s x(%d/%d), GenNum(%d),", m_szUID, m_szName, 
										sItemHold.sNativeID.wMainID,
										sItemHold.sNativeID.wSubID,
										pHoldData->GetName(),
										sItemHold.wTurnNum,
										pHoldData->sDrugOp.wPileNum,
										sItemHold.lnGenNum);
				str = szTempChar;
		
				
				_snprintf( szTempChar, sizeof(szTempChar)-1, " \340\242\351\322\241\321\272\241\315\247\273\305\322\302\267\322\247 %02d_%02d, %s, x(%d/%d), GenNum(%d)",
										sInven_BackUp.sItemCustom.sNativeID.wMainID,
										sInven_BackUp.sItemCustom.sNativeID.wSubID,
										pInvenData->GetName(),
										sInven_BackUp.sItemCustom.wTurnNum,
										pInvenData->sDrugOp.wPileNum,
										sInven_BackUp.sItemCustom.lnGenNum );
				str += szTempChar;
		
				CString strName;
				strName.Format ( "%d.csv",m_dwUserID );
				CDebugSet::ToFileWithTime ( strName.GetString(),"%s", str.c_str() );
			}

			//	�� �?���?������ ����.
			RELEASE_HOLD_ITEM ();

			//	Note : �?���?������ ������?.
			GLMSG::SNET_INVEN_ITEM_UPDATE NetMsgInvenItem;
			NetMsgInvenItem.wPosX = pNetMsg->wPosX;
			NetMsgInvenItem.wPosY = pNetMsg->wPosY;
			NetMsgInvenItem.sItemCustom = pInvenItem->sItemCustom;
			GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgInvenItem);

			//	[�??���? �� �?���?������ ����.
			GLMSG::SNETPC_PUTON_RELEASE NetMsg_ReleaseHold(SLOT_HOLD);
			GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsg_ReleaseHold);
		}
		else
		{
			WORD wSplit = wTurnNum - pInvenData->sDrugOp.wPileNum;
			
			//	���� ������ ���� ����.
			pInvenItem->sItemCustom.wTurnNum = pInvenData->sDrugOp.wPileNum;

			//	�?�?���?�?�?������ ����.
			sItemHold.wTurnNum = wSplit;

			{
				char szTempChar[512] = {0,};
				string str;
				_snprintf( szTempChar, sizeof(szTempChar)-1, ",[%s][%s], \303\307\301\241\315\247\344\315\340\267\347\301\341\305\320\341\302\241\312\350\307\271\267\325\350\340\241\324\271 %02d_%02d, %s x(%d/%d), GenNum(%d),", m_szUID, m_szName, 
										sItemHold.sNativeID.wMainID,
										sItemHold.sNativeID.wSubID,
										pHoldData->GetName(),
										sItemHold.wTurnNum,
										pHoldData->sDrugOp.wPileNum,
										sItemHold.lnGenNum);
				str = szTempChar;
		
				
				_snprintf( szTempChar, sizeof(szTempChar)-1, " \340\242\351\322\241\321\272\241\315\247\273\305\322\302\267\322\247 %02d_%02d, %s x(%d/%d), GenNum(%d)",
										sInven_BackUp.sItemCustom.sNativeID.wMainID,
										sInven_BackUp.sItemCustom.sNativeID.wSubID,
										pInvenData->GetName(),
										sInven_BackUp.sItemCustom.wTurnNum,
										pInvenData->sDrugOp.wPileNum,
										sInven_BackUp.sItemCustom.lnGenNum );
				str += szTempChar;
		
				CString strName;;
				strName.Format ( "%d.csv",m_dwUserID );
				CDebugSet::ToFileWithTime ( strName.GetString(),"%s", str.c_str() );
			}

			HOLD_ITEM ( sItemHold );

			//	Note : �?���?������ ����.
			GLMSG::SNETPC_PUTON_UPDATE NetMsgPutOn;
			NetMsgPutOn.emSlot = SLOT_HOLD;
			NetMsgPutOn.sItemCustom = sItemHold;
			GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgPutOn);

			//	Note : �?���?������ ������?.
			GLMSG::SNET_INVEN_ITEM_UPDATE NetMsgInvenItem;
			NetMsgInvenItem.wPosX = pNetMsg->wPosX;
			NetMsgInvenItem.wPosY = pNetMsg->wPosY;
			NetMsgInvenItem.sItemCustom = pInvenItem->sItemCustom;
			GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgInvenItem);
		}

		return S_OK;
	}

	//	�?? �?�?������ ����.
	BOOL bOk = m_cInventory.DeleteItem ( sInven_BackUp.wPosX, sInven_BackUp.wPosY );

	//	Note : ���� �?���?�����?�?�����?�������� ?�? ?�� ���?
	//	���?�?�?�������� ��? ������ ?�?
//	if ( !pInvenData->SAME_INVENSIZE ( *pHoldData ) )
//	{
		//	������?�� ������ �?���?�?�?
		bOk = m_cInventory.IsInsertable ( pHoldData->sBasicOp.wInvenSizeX, pHoldData->sBasicOp.wInvenSizeY, wPosX, wPosY );
		if ( !bOk )
		{
			//	����?�?������ �?? ���� ������ �?���?�?�?
			bOk = m_cInventory.FindInsrtable ( pHoldData->sBasicOp.wInvenSizeX, pHoldData->sBasicOp.wInvenSizeY, wPosX, wPosY );
			if ( !bOk )
			{
				//	roll-back : �??�� �����?�?�������� �?�?����.
				m_cInventory.InsertItem ( sInven_BackUp.sItemCustom, sInven_BackUp.wPosX, sInven_BackUp.wPosY, true );

				return S_FALSE;
			}
		}
//}

	//	����?�?������ �?? ����.
	m_cInventory.InsertItem ( sItemHold, wPosX, wPosY );
	SINVENITEM *pINSERT_ITEM = m_cInventory.GetItem(wPosX,wPosY);
	if ( !pINSERT_ITEM )
	{
		GLGaeaServer::GetInstance().GetConsoleMsg()->Write ( "error MsgReqInvenExHold(), sItemHold, id(%d,%d) to pos(%d,%d)",
			sItemHold.sNativeID.wMainID, sItemHold.sNativeID.wSubID, wPosX, wPosY );
		return S_FALSE;
	}

	//	�?? �?���?�������� �?�?��.
	HOLD_ITEM ( sInven_BackUp.sItemCustom );

	//	[�??���? �?? �?�?������ ����, �� ������ ����.
	GLMSG::SNETPC_INVEN_DEL_AND_INSERT NetMsg_Del_Insert;
	NetMsg_Del_Insert.wDelX = sInven_BackUp.wPosX;					//	������ ������.
	NetMsg_Del_Insert.wDelY = sInven_BackUp.wPosY;
	if ( pINSERT_ITEM )	NetMsg_Del_Insert.sInsert = *pINSERT_ITEM;	//	���??�?������.

	GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsg_Del_Insert);

	//	[�??���? �?? �?���?�������� �?�?��.
	GLMSG::SNETPC_PUTON_UPDATE NetMsg_PutOn;
	NetMsg_PutOn.emSlot = SLOT_HOLD;
	NetMsg_PutOn.sItemCustom = sInven_BackUp.sItemCustom;
	GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsg_PutOn);


	//	��?�? �?�?����.	
	const SINVENITEM& sINVENITEM = *pINSERT_ITEM;
	SITEM *pITEM = GLItemMan::GetInstance().GetItem ( sINVENITEM.sItemCustom.sNativeID );
	if ( pITEM && pITEM->IsTIMELMT() )
	{

		if ( pITEM->sDrugOp.tTIME_LMT != 0 )
		{
			const CTime cTIME_CUR = CTime::GetCurrentTime();

			CTimeSpan cSPAN(pITEM->sDrugOp.tTIME_LMT);
			CTime cTIME_LMT(sINVENITEM.sItemCustom.tBORNTIME);
			cTIME_LMT += cSPAN;

			WORD wInsertPosX = sINVENITEM.wPosX, wInsertPosY = sINVENITEM.wPosY;


			if ( cTIME_CUR > cTIME_LMT )
			{
				// ?���� ���?
				if ( pITEM->sBasicOp.emItemType == ITEM_VEHICLE && sINVENITEM.sItemCustom.dwVehicleID != 0 )
				{
					GLVEHICLE* pNewVehicle = new GLVEHICLE();
					CGetVehicle* pGetVehicle = new CGetVehicle ( pNewVehicle, 
												 sINVENITEM.sItemCustom.dwVehicleID, 
												 m_dwClientID, 
												 m_dwCharID, 
												 true );
					GLDBMan* pDBMan = GLGaeaServer::GetInstance().GetDBMan ();
					if ( pDBMan ) pDBMan->AddJob ( pGetVehicle );
				}

				// ��?���� ���?
				if ( pITEM->sBasicOp.emItemType == ITEM_PET_CARD && sINVENITEM.sItemCustom.dwPetID != 0 )
				{
					CDeletePet* pDbAction = new CDeletePet ( m_dwCharID, sINVENITEM.sItemCustom.dwPetID );
					GLDBMan* pDBMan = GLGaeaServer::GetInstance().GetDBMan ();
					if ( pDBMan ) pDBMan->AddJob ( pDbAction );

					// ?�����?�?�������?���?�?
					PGLPETFIELD pMyPet = GLGaeaServer::GetInstance().GetPET ( m_dwPetGUID );
					if ( pMyPet && sINVENITEM.sItemCustom.dwPetID == pMyPet->m_dwPetID )
					{
						// ���� �?��?�� �?��?�?
						pMyPet->UpdateTimeLmtItem ( this );

						// �?��?�?�?��?�?
						for ( WORD i = 0; i < PET_ACCETYPE_SIZE; ++i )
						{
							CItemDrop cDropItem;
							cDropItem.sItemCustom = pMyPet->m_PutOnItems[i];
							if ( IsInsertToInven ( &cDropItem ) ) InsertToInven ( &cDropItem );
							else
							{
								if ( m_pLandMan )
								{
									m_pLandMan->DropItem ( m_vPos, 
														   &(cDropItem.sItemCustom), 
														   EMGROUP_ONE, 
														   m_dwGaeaID );
								}
							}
						}

						GLGaeaServer::GetInstance().ReserveDropOutPet ( SDROPOUTPETINFO(pMyPet->m_dwGUID,true,false) );

						// ���� �����?�?��?������ ?���?�?�� �?���?
						CGetRestorePetList *pDbAction = new CGetRestorePetList ( m_dwCharID, m_dwClientID );
						if ( pDBMan ) pDBMan->AddJob ( pDbAction );
					}
					else
					{
						// �?��?�� �?�� ���� DB���� �������?�?
						GLPET* pNewPet = new GLPET ();
						CGetPet* pGetPet = new CGetPet ( pNewPet, 
														 sINVENITEM.sItemCustom.dwPetID, 
														 m_dwClientID, 
														 m_dwCharID,
														 sINVENITEM.wPosX,
														 sINVENITEM.wPosY,
														 true );
						GLDBMan* pDBMan = GLGaeaServer::GetInstance().GetDBMan ();
						if ( pDBMan ) pDBMan->AddJob ( pGetPet );
					}
				}

				//	[�??���? �?�?�������� �??�� ����.
				GLMSG::SNETPC_INVEN_DELETE NetMsgInvenDel;
				NetMsgInvenDel.wPosX = sINVENITEM.wPosX;
				NetMsgInvenDel.wPosY = sINVENITEM.wPosY;
				GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgInvenDel);

				//	�� �������� ������ ���� �?�?
				GLMSG::SNET_INVEN_DEL_ITEM_TIMELMT NetMsgInvenDelTimeLmt;
				NetMsgInvenDelTimeLmt.nidITEM = sINVENITEM.sItemCustom.sNativeID;
				GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgInvenDelTimeLmt);

				//	Note : ������ ����.
				//
				m_cInventory.DeleteItem ( sINVENITEM.wPosX, sINVENITEM.wPosY );
			
				//	Note : �?���?����.
				if ( sINVENITEM.sItemCustom.nidDISGUISE!=SNATIVEID(false) )
				{
					SITEM *pONE = GLItemMan::GetInstance().GetItem ( sINVENITEM.sItemCustom.nidDISGUISE );
					if ( !pONE )		return E_FAIL;

					SITEMCUSTOM sITEM_NEW;
					sITEM_NEW.sNativeID = sINVENITEM.sItemCustom.nidDISGUISE;
					CTime cTIME = CTime::GetCurrentTime();
					if ( sINVENITEM.sItemCustom.tDISGUISE!=0 && pONE->sDrugOp.tTIME_LMT!= 0 )
					{
						cTIME = CTime(sINVENITEM.sItemCustom.tDISGUISE);

						CTimeSpan tLMT(pONE->sDrugOp.tTIME_LMT);
						cTIME -= tLMT;
					}

					//	Note : ������ ����.
					//
					sITEM_NEW.tBORNTIME = cTIME.GetTime();
					sITEM_NEW.wTurnNum = 1;
					sITEM_NEW.cGenType = EMGEN_BILLING;
					sITEM_NEW.cChnID = (BYTE)GLGaeaServer::GetInstance().GetServerChannel();
					sITEM_NEW.cFieldID = (BYTE)GLGaeaServer::GetInstance().GetFieldSvrID();
					sITEM_NEW.lnGenNum = GLITEMLMT::GetInstance().RegItemGen ( sITEM_NEW.sNativeID, (EMITEMGEN)sITEM_NEW.cGenType );

					/*item color, Juver, 2018/01/08 */
					sITEM_NEW.wColor1 = sINVENITEM.sItemCustom.wColor1;
					sITEM_NEW.wColor2 = sINVENITEM.sItemCustom.wColor2;

					//	Note : �?���?��? ���� �?�?
					BOOL bOk = m_cInventory.IsInsertable ( pONE->sBasicOp.wInvenSizeX, pONE->sBasicOp.wInvenSizeY, wInsertPosX, wInsertPosY );
					if ( !bOk )			return E_FAIL;

					//	Note : �?���?����.
					m_cInventory.InsertItem ( sITEM_NEW, wInsertPosX, wInsertPosY );
					SINVENITEM *pINSERT_ITEM = m_cInventory.GetItem ( wInsertPosX, wInsertPosY );

					GLMSG::SNETPC_INVEN_INSERT NetItemInsert;
					NetItemInsert.Data = *pINSERT_ITEM;
					GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetItemInsert);

					//	Note : �?���?�?���?�?�?
					GLITEMLMT::GetInstance().ReqItemRoute ( pINSERT_ITEM->sItemCustom, ID_CHAR, 0, ID_CHAR, m_dwCharID, EMITEM_ROUTE_CHAR, pINSERT_ITEM->sItemCustom.wTurnNum );
				}
			}
		}
	}

	return S_OK;
}

HRESULT GLChar::MsgReqInvenToSlot ( NET_MSG_GENERIC* nmg )
{
	GLMSG::SNETPC_REQ_INVEN_TO_SLOT *pNetMsg = reinterpret_cast<GLMSG::SNETPC_REQ_INVEN_TO_SLOT*> ( nmg );
	if ( pNetMsg->emToSlot >= SLOT_TSIZE )	return S_FALSE;

	SINVENITEM *pInvenItem = m_cInventory.GetItem ( pNetMsg->wPosX, pNetMsg->wPosY );
	if ( !pInvenItem )	return E_FAIL;

	SITEMCUSTOM sItemCustom = pInvenItem->sItemCustom;

	BOOL bOk(FALSE);

	if( sItemCustom.nidDISGUISE!=SNATIVEID(false) )
	{
		//	�?�?�� ���� �������� ���?
		bOk = ACCEPT_ITEM ( sItemCustom.sNativeID, sItemCustom.nidDISGUISE );
		if ( !bOk )	return E_FAIL;
	}
	else
	{
		//	�?����?�?�����?���?�?�?
		bOk = ACCEPT_ITEM ( sItemCustom.sNativeID );
		if ( !bOk )	return E_FAIL;
	}

	//	�?�?���?�?���� �������� �?�?
	bOk = CHECKSLOT_ITEM ( sItemCustom.sNativeID, pNetMsg->emToSlot );
	if ( !bOk )	return E_FAIL;

	//	�?�?������ �??���?����.
	bOk = ISEMPTY_SLOT ( sItemCustom.sNativeID, pNetMsg->emToSlot );
	if ( !bOk ) return E_FAIL;

	//	���?�?������ ����.
	SLOT_ITEM ( sItemCustom, pNetMsg->emToSlot );

	//	�??�� ������ ����.
	m_cInventory.DeleteItem ( pNetMsg->wPosX, pNetMsg->wPosY );

	//	[�??���? �?�?�������� �??�� ����.
	GLMSG::SNETPC_INVEN_DELETE NetMsgInvenDel;
	NetMsgInvenDel.wPosX = pNetMsg->wPosX;
	NetMsgInvenDel.wPosY = pNetMsg->wPosY;
	GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgInvenDel);

	//	[�??���? �?�?�������� �?? �?���?
	GLMSG::SNETPC_PUTON_UPDATE NetMsg_PutOn;
	NetMsg_PutOn.emSlot = pNetMsg->emToSlot;
	NetMsg_PutOn.sItemCustom = GET_SLOT_ITEM(pNetMsg->emToSlot);
	GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsg_PutOn);

	return S_OK;
}

HRESULT GLChar::MsgReqVNGainToHold(NET_MSG_GENERIC* nmg)
{
	GLMSG::SNETPC_REQ_VNGAIN_TO_HOLD *pNetMsg = reinterpret_cast<GLMSG::SNETPC_REQ_VNGAIN_TO_HOLD*> ( nmg );

	static GLMSG::SNETPC_REQ_HOLD_FB NetMsg_fb(NET_MSG_GCTRL_REQ_VNGAIN_TO_HOLD,EMHOLD_FB_OFF);

	//	�����?������ ��?�� �?�?
	SINVENITEM *pInvenItem = m_cVietnamInventory.GetItem ( pNetMsg->wPosX, pNetMsg->wPosY );
	if ( !pInvenItem )
	{
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsg_fb);
		return S_FALSE;
	}

	//	�?�?�� �������� ������.
	if ( VALID_HOLD_ITEM() )
	{
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsg_fb);
		return S_FALSE;
	}

	//	�?? �?�?������ ���?
	SINVENITEM sInven_BackUp = *pInvenItem;

	//	�??�� ���� �������� ����.
	m_cVietnamInventory.DeleteItem ( sInven_BackUp.wPosX, sInven_BackUp.wPosY );

	//	�?? �?���?�������� �?�?��.
	HOLD_ITEM ( sInven_BackUp.sItemCustom );

	//	[�??���? �?���?�?�?	- �??�� ������ ����.
	GLMSG::SNETPC_INVEN_DELETE NetMsg;
	NetMsg.wPosX = sInven_BackUp.wPosX;
	NetMsg.wPosY = sInven_BackUp.wPosY;
	NetMsg.bVietnamInven = TRUE;
	GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsg);

	//	[�??���? �?? �?���?�������� �?�?��.
	GLMSG::SNETPC_PUTON_UPDATE NetMsg_PutOn;
	NetMsg_PutOn.emSlot = SLOT_HOLD;
	NetMsg_PutOn.sItemCustom = sInven_BackUp.sItemCustom;
	GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsg_PutOn);
	return S_OK;
}

HRESULT GLChar::MsgReqVNGainExHold(NET_MSG_GENERIC* nmg)
{

	GLMSG::SNETPC_REQ_VNGAIN_EX_HOLD *pNetMsg = reinterpret_cast<GLMSG::SNETPC_REQ_VNGAIN_EX_HOLD*> ( nmg );

	if ( !VALID_HOLD_ITEM() )
	{
		return S_FALSE;
	}

	SINVENITEM *pInvenItem = m_cVietnamInventory.GetItem ( pNetMsg->wPosX, pNetMsg->wPosY );
	if ( !pInvenItem )
	{
		return S_FALSE;
	}

	SINVENITEM sInven_BackUp = *pInvenItem;		//	�?? �?�?������ ���?

	WORD wPosX = sInven_BackUp.wPosX;			//	������ ��?.
	WORD wPosY = sInven_BackUp.wPosY;

	SITEMCUSTOM sItemHold = GET_HOLD_ITEM();	//	�?�?�� ������ ���?

	SITEM* pInvenData = GLItemMan::GetInstance().GetItem ( sInven_BackUp.sItemCustom.sNativeID );
	SITEM* pHoldData = GLItemMan::GetInstance().GetItem ( sItemHold.sNativeID );
	if ( !pInvenData || !pHoldData )	return S_FALSE;

	//	Note : ���� �?�?�?�?���������� ����.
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
			//	Note : ��? �� ����.
			pInvenItem->sItemCustom.wTurnNum = wTurnNum;

			//	�� �?���?������ ����.
			RELEASE_HOLD_ITEM ();

			//	Note : �?���?������ ������?.
			GLMSG::SNET_INVEN_ITEM_UPDATE NetMsgInvenItem;
			NetMsgInvenItem.wPosX = pNetMsg->wPosX;
			NetMsgInvenItem.wPosY = pNetMsg->wPosY;
			NetMsgInvenItem.sItemCustom = pInvenItem->sItemCustom;
			NetMsgInvenItem.bVietnamInven = TRUE;
			GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgInvenItem);

			//	[�??���? �� �?���?������ ����.
			GLMSG::SNETPC_PUTON_RELEASE NetMsg_ReleaseHold(SLOT_HOLD);
			GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsg_ReleaseHold);
		}
		else
		{
			WORD wSplit = wTurnNum - pInvenData->sDrugOp.wPileNum;

			//	���� ������ ���� ����.
			pInvenItem->sItemCustom.wTurnNum = pInvenData->sDrugOp.wPileNum;

			//	�?�?���?�?�?������ ����.
			sItemHold.wTurnNum = wSplit;
			HOLD_ITEM ( sItemHold );

			//	Note : �?���?������ ����.
			GLMSG::SNETPC_PUTON_UPDATE NetMsgPutOn;
			NetMsgPutOn.emSlot = SLOT_HOLD;
			NetMsgPutOn.sItemCustom = sItemHold;
			GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgPutOn);

			//	Note : �?���?������ ������?.
			GLMSG::SNET_INVEN_ITEM_UPDATE NetMsgInvenItem;
			NetMsgInvenItem.wPosX = pNetMsg->wPosX;
			NetMsgInvenItem.wPosY = pNetMsg->wPosY;
			NetMsgInvenItem.sItemCustom = pInvenItem->sItemCustom;
			NetMsgInvenItem.bVietnamInven = TRUE;
			GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgInvenItem);
		}

		return S_OK;
	}

	//	�?? �?�?������ ����.
	BOOL bOk = m_cVietnamInventory.DeleteItem ( sInven_BackUp.wPosX, sInven_BackUp.wPosY );

	//	Note : ���� �?���?�����?�?�����?�������� ?�? ?�� ���?
	//	���?�?�?�������� ��? ������ ?�?
//	if ( !pInvenData->SAME_INVENSIZE ( *pHoldData ) )
	{
		//	������?�� ������ �?���?�?�?
		BOOL bOk = m_cVietnamInventory.IsInsertable ( pHoldData->sBasicOp.wInvenSizeX, pHoldData->sBasicOp.wInvenSizeY, wPosX, wPosY );
		if ( !bOk )
		{
			//	����?�?������ �?? ���� ������ �?���?�?�?
			bOk = m_cVietnamInventory.FindInsrtable ( pHoldData->sBasicOp.wInvenSizeX, pHoldData->sBasicOp.wInvenSizeY, wPosX, wPosY );
			if ( !bOk )
			{
				//	roll-back : �??�� �����?�?�������� �?�?����.
				sInven_BackUp.sItemCustom.bVietnamGainItem = true;
				m_cVietnamInventory.InsertItem ( sInven_BackUp.sItemCustom, sInven_BackUp.wPosX, sInven_BackUp.wPosY, true );

				return S_FALSE;
			}
		}
	}

	//	����?�?������ �?? ����.
	sItemHold.bVietnamGainItem = true;
	m_cVietnamInventory.InsertItem ( sItemHold, wPosX, wPosY );
	SINVENITEM *pINSERT_ITEM = m_cVietnamInventory.GetItem(wPosX,wPosY);
	if ( !pINSERT_ITEM )
	{
		GLGaeaServer::GetInstance().GetConsoleMsg()->Write ( "error MsgReqInvenExHold(), sItemHold, id(%d,%d) to pos(%d,%d)",
			sItemHold.sNativeID.wMainID, sItemHold.sNativeID.wSubID, wPosX, wPosY );
		return S_FALSE;
	}

	//	�?? �?���?�������� �?�?��.
	HOLD_ITEM ( sInven_BackUp.sItemCustom );

	//	[�??���? �?? �?�?������ ����, �� ������ ����.
	GLMSG::SNETPC_INVEN_DEL_AND_INSERT NetMsg_Del_Insert;
	NetMsg_Del_Insert.wDelX = sInven_BackUp.wPosX;					//	������ ������.
	NetMsg_Del_Insert.wDelY = sInven_BackUp.wPosY;
	NetMsg_Del_Insert.bVietnamInven = TRUE;
	if ( pINSERT_ITEM )	NetMsg_Del_Insert.sInsert = *pINSERT_ITEM;	//	���??�?������.

	GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsg_Del_Insert);

	//	[�??���? �?? �?���?�������� �?�?��.
	GLMSG::SNETPC_PUTON_UPDATE NetMsg_PutOn;
	NetMsg_PutOn.emSlot = SLOT_HOLD;
	NetMsg_PutOn.sItemCustom = sInven_BackUp.sItemCustom;
	GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsg_PutOn);

	return S_OK;
}

HRESULT GLChar::MsgReqHoldToVNGain(NET_MSG_GENERIC* nmg)
{
	GLMSG::SNETPC_REQ_HOLD_TO_VNGAIN *pNetMsg = reinterpret_cast<GLMSG::SNETPC_REQ_HOLD_TO_VNGAIN*> ( nmg );

	if ( !VALID_HOLD_ITEM() )
	{
		return S_FALSE;
	}

	SITEM* pHoldData = GLItemMan::GetInstance().GetItem ( GET_HOLD_ITEM().sNativeID );
	if ( !pHoldData )
	{
		return E_FAIL;
	}

	//	�?�?��?.
	WORD wInsertPosX = pNetMsg->wPosX, wInsertPosY = pNetMsg->wPosY;

	// ��? ���� ( �������� �����? 0 �?�?)
	//pHoldData->sBasicOp.wInvenSizeX = 0, pHoldData->sBasicOp.wInvenSizeY = 0;

	BOOL bOk = m_cVietnamInventory.IsInsertable ( pHoldData->sBasicOp.wInvenSizeX, pHoldData->sBasicOp.wInvenSizeY, wInsertPosX, wInsertPosY );
	if ( !bOk )
	{
		//	�?���?��������.
		return E_FAIL;
	}

	//	����?�?������ �?? ����.
	SITEMCUSTOM& sITEM_NEW = m_PutOnItems[SLOT_HOLD];
	sITEM_NEW.bVietnamGainItem = true;
	bOk = m_cVietnamInventory.InsertItem ( sITEM_NEW, wInsertPosX, wInsertPosY );
	if ( !bOk	 ) return E_FAIL;

	SINVENITEM sINVENITEM = *m_cVietnamInventory.FindPosItem ( wInsertPosX, wInsertPosY );

	//	������ ������ ����.
	RELEASE_HOLD_ITEM ();

	//	[�??���? �?? ������ ����.
	GLMSG::SNETPC_INVEN_INSERT NetMsg_Inven_Insert;
	NetMsg_Inven_Insert.bVietnamInven = TRUE;
	NetMsg_Inven_Insert.Data = sINVENITEM;
	GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsg_Inven_Insert);

	//	[�??���? �� �?���?������ ����.
	GLMSG::SNETPC_PUTON_RELEASE NetMsg_ReleaseHold(SLOT_HOLD);
	GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsg_ReleaseHold);	

	return S_OK;
}

HRESULT GLChar::MsgReqVNInvenToInven( NET_MSG_GENERIC* nmg )
{

	if ( m_dwVietnamInvenCount <= 0 ) return E_FAIL;

	GLMSG::SNETPC_REQ_VNINVEN_TO_INVEN *pNetMsg = (GLMSG::SNETPC_REQ_VNINVEN_TO_INVEN *)nmg;

	SINVENITEM* pInvenItem(NULL);
	pInvenItem = m_cVietnamInventory.GetItem ( pNetMsg->wPosX, pNetMsg->wPosY );

	//	�����?�?�?�������� �����?�?
	if ( !pInvenItem )											return E_FAIL;
	SITEM* pItem = GLItemMan::GetInstance().GetItem ( pInvenItem->sItemCustom.sNativeID );
	if ( !pItem )												return E_FAIL;

	WORD wINVENX = pItem->sBasicOp.wInvenSizeX;
	WORD wINVENY = pItem->sBasicOp.wInvenSizeY;

	WORD wInsertPosX(0), wInsertPosY(0);
	BOOL bITEM_SPACE(false);
	bITEM_SPACE = m_cInventory.FindInsrtable ( wINVENX, wINVENY, wInsertPosX, wInsertPosY );

	//	�?���?���������� ���� ���?��?�?
	if ( !bITEM_SPACE )		return E_FAIL;

	SITEMCUSTOM sITEM_NEW = pInvenItem->sItemCustom;

	sITEM_NEW.bVietnamGainItem = false;
	m_cInventory.InsertItem ( sITEM_NEW, wInsertPosX, wInsertPosY );
	m_cVietnamInventory.DeleteItem( pNetMsg->wPosX, pNetMsg->wPosY );

	SINVENITEM sINVENITEM = *m_cInventory.FindPosItem ( wInsertPosX, wInsertPosY );

	m_dwVietnamInvenCount--;
	GLMSG::SNETPC_INVEN_VIETNAM_ITEMGETNUM_UPDATE NetMsgFB;
	NetMsgFB.dwVietnamInvenCount = m_dwVietnamInvenCount;
	GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgFB);

	GLMSG::SNETPC_REQ_VNINVEN_TO_INVEN_FB NetMsg;
	NetMsg.wPosX    = pNetMsg->wPosX;
	NetMsg.wPosY    = pNetMsg->wPosY;
	NetMsg.wNewPosX = wInsertPosX;
	NetMsg.wNewPosY = wInsertPosY;
	NetMsg.Data		= sINVENITEM;
	GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsg);	

	SITEM *pITEM = GLItemMan::GetInstance().GetItem ( sINVENITEM.sItemCustom.sNativeID );
	if ( pITEM && pITEM->IsTIMELMT() )
	{

		if ( pITEM->sDrugOp.tTIME_LMT != 0 )
		{
			const CTime cTIME_CUR = CTime::GetCurrentTime();

			CTimeSpan cSPAN(pITEM->sDrugOp.tTIME_LMT);
			CTime cTIME_LMT(sINVENITEM.sItemCustom.tBORNTIME);
			cTIME_LMT += cSPAN;

			WORD wInsertPosX = sINVENITEM.wPosX, wInsertPosY = sINVENITEM.wPosY;


			if ( cTIME_CUR > cTIME_LMT )
			{
				//	[�??���? �?�?�������� �??�� ����.
				GLMSG::SNETPC_INVEN_DELETE NetMsgInvenDel;
				NetMsgInvenDel.wPosX = sINVENITEM.wPosX;
				NetMsgInvenDel.wPosY = sINVENITEM.wPosY;
				GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgInvenDel);

				//	�� �������� ������ ���� �?�?
				GLMSG::SNET_INVEN_DEL_ITEM_TIMELMT NetMsgInvenDelTimeLmt;
				NetMsgInvenDelTimeLmt.nidITEM = sINVENITEM.sItemCustom.sNativeID;
				GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgInvenDelTimeLmt);

				//	Note : ������ ����.
				//
				m_cInventory.DeleteItem ( sINVENITEM.wPosX, sINVENITEM.wPosY );
			
				//	Note : �?���?����.
				if ( sINVENITEM.sItemCustom.nidDISGUISE!=SNATIVEID(false) )
				{
					SITEM *pONE = GLItemMan::GetInstance().GetItem ( sINVENITEM.sItemCustom.nidDISGUISE );
					if ( !pONE )		return E_FAIL;

					SITEMCUSTOM sITEM_NEW;
					sITEM_NEW.sNativeID = sINVENITEM.sItemCustom.nidDISGUISE;
					CTime cTIME = CTime::GetCurrentTime();
					if ( sINVENITEM.sItemCustom.tDISGUISE!=0 && pONE->sDrugOp.tTIME_LMT!= 0 )
					{
						cTIME = CTime(sINVENITEM.sItemCustom.tDISGUISE);

						CTimeSpan tLMT(pONE->sDrugOp.tTIME_LMT);
						cTIME -= tLMT;
					}

					//	Note : ������ ����.
					//
					sITEM_NEW.tBORNTIME = cTIME.GetTime();
					sITEM_NEW.wTurnNum = 1;
					sITEM_NEW.cGenType = EMGEN_BILLING;
					sITEM_NEW.cChnID = (BYTE)GLGaeaServer::GetInstance().GetServerChannel();
					sITEM_NEW.cFieldID = (BYTE)GLGaeaServer::GetInstance().GetFieldSvrID();
					sITEM_NEW.lnGenNum = GLITEMLMT::GetInstance().RegItemGen ( sITEM_NEW.sNativeID, (EMITEMGEN)sITEM_NEW.cGenType );

					/*item color, Juver, 2018/01/08 */
					sITEM_NEW.wColor1 = sINVENITEM.sItemCustom.wColor1;
					sITEM_NEW.wColor2 = sINVENITEM.sItemCustom.wColor2;

					//	Note : �?���?��? ���� �?�?
					BOOL bOk = m_cInventory.IsInsertable ( pONE->sBasicOp.wInvenSizeX, pONE->sBasicOp.wInvenSizeY, wInsertPosX, wInsertPosY );
					if ( !bOk )			return E_FAIL;

					//	Note : �?���?����.
					m_cInventory.InsertItem ( sITEM_NEW, wInsertPosX, wInsertPosY );
					SINVENITEM *pINSERT_ITEM = m_cInventory.GetItem ( wInsertPosX, wInsertPosY );

					GLMSG::SNETPC_INVEN_INSERT NetItemInsert;
					NetItemInsert.Data = *pINSERT_ITEM;
					GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetItemInsert);

					//	Note : �?���?�?���?�?�?
					GLITEMLMT::GetInstance().ReqItemRoute ( pINSERT_ITEM->sItemCustom, ID_CHAR, 0, ID_CHAR, m_dwCharID, EMITEM_ROUTE_CHAR, pINSERT_ITEM->sItemCustom.wTurnNum );
				}
			}
		}
	}	

	return S_OK;
}

HRESULT GLChar::MsgReqVNGainInvenReset(NET_MSG_GENERIC* nmg)
{
	m_cVietnamInventory.DeleteItemAll();

	return S_OK;
}


HRESULT GLChar::MsgReqInvenSplit ( NET_MSG_GENERIC* nmg )
{
	GLMSG::SNETPC_REQ_INVEN_SPLIT *pNetMsg = (GLMSG::SNETPC_REQ_INVEN_SPLIT *)nmg;
	
	BOOL bOk(FALSE);

	//	Note : �?�?���?������ ?.
	SINVENITEM* pInvenItem = m_cInventory.FindPosItem ( pNetMsg->wPosX, pNetMsg->wPosY );
	if ( !pInvenItem )									return E_FAIL;

	//	Note : ������ ���� ��������.
	SITEM* pItem = GLItemMan::GetInstance().GetItem ( pInvenItem->sItemCustom.sNativeID );
	if ( !pItem )													return E_FAIL;

	//	Note : �?�?������ ���������� ����.
	bool bSPLIT(false);
	bSPLIT = ( pItem->ISINSTANCE() );
	if ( !bSPLIT )													return E_FAIL;
	if ( pNetMsg->wSplit < 1 )										return E_FAIL;
	if ( pInvenItem->sItemCustom.wTurnNum <= 1 )					return E_FAIL;
	if ( pInvenItem->sItemCustom.wTurnNum <= pNetMsg->wSplit  )		return E_FAIL;

	//	Note : ���� �������� ��?�� ����.
	WORD wORGIN_SPLIT = pInvenItem->sItemCustom.wTurnNum - pNetMsg->wSplit;

	//	Note : �?��?�?���� �����?������.
	SITEMCUSTOM sNEW_ITEM = pInvenItem->sItemCustom;
	sNEW_ITEM.wTurnNum = pNetMsg->wSplit;

	//	Note : ���� �����?������ ��? ?.
	WORD wInvenPosX(0), wInvenPosY(0);
	bOk = m_cInventory.FindInsrtable ( pItem->sBasicOp.wInvenSizeX, pItem->sBasicOp.wInvenSizeY, wInvenPosX, wInvenPosY );
	if ( !bOk )	return E_FAIL;

	//	Note : ���� ���� ������ �?�?
	bOk = m_cInventory.InsertItem ( sNEW_ITEM, wInvenPosX, wInvenPosY );
	if ( !bOk )											return E_FAIL;

	//	Note : ���� ���� ������ ���� ��������.
	SINVENITEM* pNewItem = m_cInventory.GetItem ( wInvenPosX, wInvenPosY );
	if ( !bOk )											return E_FAIL;

	SITEM* pItemNew = GLItemMan::GetInstance().GetItem ( pNewItem->sItemCustom.sNativeID );
	if ( !pItemNew )													return E_FAIL;

	{
		char szTempChar[256] = {0,};
		string str;
		sprintf( szTempChar, ",[%s][%s], Split Item %02d_%02d, %s x(%d/%d), GenNum(%d),", m_szUID, m_szName, 
								pInvenItem->sItemCustom.sNativeID.wMainID,
								pInvenItem->sItemCustom.sNativeID.wSubID,
								pItemNew->GetName(),
								pInvenItem->sItemCustom.wTurnNum,
								pItemNew->sDrugOp.wPileNum,
								pInvenItem->sItemCustom.lnGenNum);
		str = szTempChar;

		sprintf( szTempChar, " Insert New Item %02d_%02d, %s, x(%d/%d), GenNum(%d)",
								pNewItem->sItemCustom.sNativeID.wMainID,
								pNewItem->sItemCustom.sNativeID.wSubID,
								pItemNew->GetName(),
								pNewItem->sItemCustom.wTurnNum,
								pItemNew->sDrugOp.wPileNum,
								pNewItem->sItemCustom.lnGenNum );
		str += szTempChar;

		CString strName;
		strName.Format ( "%d.csv",m_dwUserID );
		CDebugSet::ToFileWithTime ( strName.GetString(),"%s", str.c_str() );
	}

	//	Note : ���� �������� ���� ���� ��?.
	pInvenItem->sItemCustom.wTurnNum = wORGIN_SPLIT;

	//	Note : �?���?���� �?��?�?���?���� ������.
	GLMSG::SNETPC_INVEN_INSERT NetMsgNew;
	NetMsgNew.Data = *pNewItem;
	GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgNew);

	//	Note : ���� ������ ���� ����.
	GLMSG::SNETPC_INVEN_DRUG_UPDATE NetMsgInven;
	NetMsgInven.wPosX = pNetMsg->wPosX;
	NetMsgInven.wPosY = pNetMsg->wPosY;
	NetMsgInven.wTurnNum = wORGIN_SPLIT;
	GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgInven);

	return S_OK;
}

HRESULT GLChar::MsgReqHoldToInven ( NET_MSG_GENERIC* nmg )
{
	GLMSG::SNETPC_REQ_HOLD_TO_INVEN *pNetMsg = reinterpret_cast<GLMSG::SNETPC_REQ_HOLD_TO_INVEN*> ( nmg );

#if defined(VN_PARAM) //vietnamtest%%%
	if ( pNetMsg->bUseVietnamInven && m_dwVietnamInvenCount <= 0 ) return E_FAIL;
#endif

	if ( !VALID_HOLD_ITEM() )
	{
		return S_FALSE;
	}

	SITEM* pHoldData = GLItemMan::GetInstance().GetItem ( GET_HOLD_ITEM().sNativeID );
	if ( !pHoldData )
	{
		return E_FAIL;
	}

	//	�?�?��?.
	WORD wInsertPosX = pNetMsg->wPosX, wInsertPosY = pNetMsg->wPosY;

	// ��? ���� ( �������� �����? 0 �?�?)
	//pHoldData->sBasicOp.wInvenSizeX = 0, pHoldData->sBasicOp.wInvenSizeY = 0;

	BOOL bOk = m_cInventory.IsInsertable ( pHoldData->sBasicOp.wInvenSizeX, pHoldData->sBasicOp.wInvenSizeY, wInsertPosX, wInsertPosY );
	if ( !bOk )
	{
		//	�?���?��������.
		return E_FAIL;
	}

	//	����?�?������ �?? ����.	
#if defined(VN_PARAM) //vietnamtest%%%   
    SITEMCUSTOM& sCustom = m_PutOnItems[SLOT_HOLD];
	if ( sCustom.bVietnamGainItem && m_dwVietnamInvenCount <= 0 ) return E_FAIL;
	
	sCustom.bVietnamGainItem = false;
#endif	

	bOk = m_cInventory.InsertItem ( GET_HOLD_ITEM(), wInsertPosX, wInsertPosY );
	if ( !bOk	 ) return E_FAIL;

	SINVENITEM sINVENITEM = *m_cInventory.FindPosItem ( wInsertPosX, wInsertPosY );

	{
		SITEM *pITEM = GLItemMan::GetInstance().GetItem ( sINVENITEM.sItemCustom.sNativeID );
		if ( pITEM )
		{
			char szTempChar[512] = {0,};
			string str;
			_snprintf( szTempChar, sizeof(szTempChar)-1, ",[%s][%s], \307\322\247\344\315\340\267\347\301\267\325\350\266\327\315\340\242\351\322\340\273\351 %02d_%02d, %s x(%d/%d), GenNum(%d)", m_szUID, m_szName, 
									sINVENITEM.sItemCustom.sNativeID.wMainID,
									sINVENITEM.sItemCustom.sNativeID.wSubID,
									pITEM->GetName(),
									sINVENITEM.sItemCustom.wTurnNum,
									pITEM->sDrugOp.wPileNum,
									sINVENITEM.sItemCustom.lnGenNum);
			str = szTempChar;
			CString strName;
			strName.Format ( "%d.csv",m_dwUserID );
			CDebugSet::ToFileWithTime ( strName.GetString(),"%s", str.c_str() );
		}
	}

	//	������ ������ ����.
	RELEASE_HOLD_ITEM ();

#if defined(VN_PARAM) //vietnamtest%%%
	if( pNetMsg->bUseVietnamInven )
	{
		m_dwVietnamInvenCount--;

		GLMSG::SNETPC_INVEN_VIETNAM_ITEMGETNUM_UPDATE NetMsgFB;
		NetMsgFB.dwVietnamInvenCount = m_dwVietnamInvenCount;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgFB);
	}
#endif

	//	[�??���? �?? ������ ����.
	GLMSG::SNETPC_INVEN_INSERT NetMsg_Inven_Insert;
	NetMsg_Inven_Insert.Data = sINVENITEM;
	GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsg_Inven_Insert);

	//	[�??���? �� �?���?������ ����.
	GLMSG::SNETPC_PUTON_RELEASE NetMsg_ReleaseHold(SLOT_HOLD);
	GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsg_ReleaseHold);


	//	��?�? �?�?����.
	SITEM *pITEM = GLItemMan::GetInstance().GetItem ( sINVENITEM.sItemCustom.sNativeID );
	if ( pITEM && pITEM->IsTIMELMT() )
	{
		if ( pITEM->sDrugOp.tTIME_LMT != 0 )
		{
			const CTime cTIME_CUR = CTime::GetCurrentTime();

			CTimeSpan cSPAN(pITEM->sDrugOp.tTIME_LMT);
			CTime cTIME_LMT(sINVENITEM.sItemCustom.tBORNTIME);
			cTIME_LMT += cSPAN;

			if ( cTIME_CUR > cTIME_LMT )
			{
				// ?���� ���?
				if ( pITEM->sBasicOp.emItemType == ITEM_VEHICLE && sINVENITEM.sItemCustom.dwVehicleID != 0 )
				{
					GLVEHICLE* pNewVehicle = new GLVEHICLE();
					CGetVehicle* pGetVehicle = new CGetVehicle ( pNewVehicle, 
												 sINVENITEM.sItemCustom.dwVehicleID, 
												 m_dwClientID, 
												 m_dwCharID, 
												 true );
					GLDBMan* pDBMan = GLGaeaServer::GetInstance().GetDBMan ();
					if ( pDBMan ) pDBMan->AddJob ( pGetVehicle );
				}

				// ��?���� ���?
				if ( pITEM->sBasicOp.emItemType == ITEM_PET_CARD && sINVENITEM.sItemCustom.dwPetID != 0 )
				{
					CDeletePet* pDbAction = new CDeletePet ( m_dwCharID, sINVENITEM.sItemCustom.dwPetID );
					GLDBMan* pDBMan = GLGaeaServer::GetInstance().GetDBMan ();
					if ( pDBMan ) pDBMan->AddJob ( pDbAction );

					// ?�����?�?�������?���?�?
					PGLPETFIELD pMyPet = GLGaeaServer::GetInstance().GetPET ( m_dwPetGUID );
					if ( pMyPet && sINVENITEM.sItemCustom.dwPetID == pMyPet->m_dwPetID )
					{
						// ���� �?��?�� �?��?�?
						pMyPet->UpdateTimeLmtItem ( this );

						// �?��?�?�?��?�?
						for ( WORD i = 0; i < PET_ACCETYPE_SIZE; ++i )
						{
							CItemDrop cDropItem;
							cDropItem.sItemCustom = pMyPet->m_PutOnItems[i];
							if ( IsInsertToInven ( &cDropItem ) ) InsertToInven ( &cDropItem );
							else
							{
								if ( m_pLandMan )
								{
									m_pLandMan->DropItem ( m_vPos, 
														   &(cDropItem.sItemCustom), 
														   EMGROUP_ONE, 
														   m_dwGaeaID );
								}
							}
						}

						GLGaeaServer::GetInstance().ReserveDropOutPet ( SDROPOUTPETINFO(pMyPet->m_dwGUID,true,false) );

						// ���� �����?�?��?������ ?���?�?�� �?���?
						CGetRestorePetList *pDbAction = new CGetRestorePetList ( m_dwCharID, m_dwClientID );
						if ( pDBMan ) pDBMan->AddJob ( pDbAction );
					}
					else
					{
						// �?��?�� �?�� ���� DB���� �������?�?
						GLPET* pNewPet = new GLPET ();
						CGetPet* pGetPet = new CGetPet ( pNewPet, 
														 sINVENITEM.sItemCustom.dwPetID, 
														 m_dwClientID, 
														 m_dwCharID,
														 sINVENITEM.wPosX,
														 sINVENITEM.wPosY,
														 true );
						GLDBMan* pDBMan = GLGaeaServer::GetInstance().GetDBMan ();
						if ( pDBMan ) pDBMan->AddJob ( pGetPet );
					}
				}

				//	[�??���? �?�?�������� �??�� ����.
				GLMSG::SNETPC_INVEN_DELETE NetMsgInvenDel;
				NetMsgInvenDel.wPosX = sINVENITEM.wPosX;
				NetMsgInvenDel.wPosY = sINVENITEM.wPosY;
				GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgInvenDel);

				//	�� �������� ������ ���� �?�?
				GLMSG::SNET_INVEN_DEL_ITEM_TIMELMT NetMsgInvenDelTimeLmt;
				NetMsgInvenDelTimeLmt.nidITEM = sINVENITEM.sItemCustom.sNativeID;
				GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgInvenDelTimeLmt);

				//	Note : ������ ����.
				//
				m_cInventory.DeleteItem ( sINVENITEM.wPosX, sINVENITEM.wPosY );
			
				//	Note : �?���?����.
				if ( sINVENITEM.sItemCustom.nidDISGUISE!=SNATIVEID(false) )
				{
					SITEM *pONE = GLItemMan::GetInstance().GetItem ( sINVENITEM.sItemCustom.nidDISGUISE );
					if ( !pONE )		return E_FAIL;

					SITEMCUSTOM sITEM_NEW;
					sITEM_NEW.sNativeID = sINVENITEM.sItemCustom.nidDISGUISE;
					CTime cTIME = CTime::GetCurrentTime();
					if ( sINVENITEM.sItemCustom.tDISGUISE!=0 && pONE->sDrugOp.tTIME_LMT!= 0 )
					{
						cTIME = CTime(sINVENITEM.sItemCustom.tDISGUISE);

						CTimeSpan tLMT(pONE->sDrugOp.tTIME_LMT);
						cTIME -= tLMT;
					}

					//	Note : ������ ����.
					//
					sITEM_NEW.tBORNTIME = cTIME.GetTime();
					sITEM_NEW.wTurnNum = 1;
					sITEM_NEW.cGenType = EMGEN_BILLING;
					sITEM_NEW.cChnID = (BYTE)GLGaeaServer::GetInstance().GetServerChannel();
					sITEM_NEW.cFieldID = (BYTE)GLGaeaServer::GetInstance().GetFieldSvrID();
					sITEM_NEW.lnGenNum = GLITEMLMT::GetInstance().RegItemGen ( sITEM_NEW.sNativeID, (EMITEMGEN)sITEM_NEW.cGenType );

					/*item color, Juver, 2018/01/08 */
					sITEM_NEW.wColor1 = sINVENITEM.sItemCustom.wColor1;
					sITEM_NEW.wColor2 = sINVENITEM.sItemCustom.wColor2;

					//	Note : �?���?��? ���� �?�?
					BOOL bOk = m_cInventory.IsInsertable ( pONE->sBasicOp.wInvenSizeX, pONE->sBasicOp.wInvenSizeY, wInsertPosX, wInsertPosY );
					if ( !bOk )			return E_FAIL;

					//	Note : �?���?����.
					m_cInventory.InsertItem ( sITEM_NEW, wInsertPosX, wInsertPosY );
					SINVENITEM *pINSERT_ITEM = m_cInventory.GetItem ( wInsertPosX, wInsertPosY );

					GLMSG::SNETPC_INVEN_INSERT NetItemInsert;
					NetItemInsert.Data = *pINSERT_ITEM;
					GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetItemInsert);

					//	Note : �?���?�?���?�?�?
					GLITEMLMT::GetInstance().ReqItemRoute ( pINSERT_ITEM->sItemCustom, ID_CHAR, 0, ID_CHAR, m_dwCharID, EMITEM_ROUTE_CHAR, pINSERT_ITEM->sItemCustom.wTurnNum );
				}
			}
		}
	}

/*
	// ?���� �������� ��?�� && ������ ���?�� �������� �����?�?
	// �?��?�?0 �� �??�?��?���?? DB�� ���� ������ ���?�?
	if ( pHoldData->sBasicOp.emItemType == ITEM_PET_CARD && sINVENITEM.sItemCustom.dwPetID != 0 )
	{
		CExchangePet* pDbAction = new CExchangePet ( m_dwCharID, sINVENITEM.sItemCustom.dwPetID );
		GLDBMan* pDBMan = GLGaeaServer::GetInstance().GetDBMan ();
		if ( pDBMan ) pDBMan->AddJob ( pDbAction );
	}
*/


	return S_OK;
}

HRESULT GLChar::MsgReqHoldToField ( NET_MSG_GENERIC* nmg )
{
	GLMSG::SNETPC_REQ_HOLD_TO_FIELD *pNetMsg = reinterpret_cast<GLMSG::SNETPC_REQ_HOLD_TO_FIELD*> ( nmg );

	if ( !VALID_HOLD_ITEM () )	return S_FALSE;

	D3DXVECTOR3 vCollisionPos;
	BOOL bCollision = m_pLandMan->IsCollisionNavi
		(
		pNetMsg->vPos + D3DXVECTOR3(0,+5,0),
		pNetMsg->vPos + D3DXVECTOR3(0,-5,0),
		vCollisionPos
		);

	if ( !bCollision )			return S_FALSE;

	const SITEMCUSTOM& sITEMCUSTOM = GET_HOLD_ITEM();

#if defined(VN_PARAM) //vietnamtest%%%
	if ( sITEMCUSTOM.bVietnamGainItem )
	{
		//	������ ����.
		RELEASE_HOLD_ITEM ();

		//	[�??���? �� �?���?������ ����.
		GLMSG::SNETPC_PUTON_RELEASE NetMsg_ReleaseHold(SLOT_HOLD);
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsg_ReleaseHold);

		return S_OK;
	}
#endif



	SITEM *pITEM = GLItemMan::GetInstance().GetItem ( sITEMCUSTOM.sNativeID );
	if ( !pITEM )		return false;

	// ������ �������� ��?�� && ���� ?�������?�?���� �� ����
	if ( pITEM->sBasicOp.emItemType == ITEM_PET_CARD )
	{
		PGLPETFIELD pMyPet = GLGaeaServer::GetInstance().GetPET ( m_dwPetGUID );
		if ( pMyPet && pMyPet->IsValid () && sITEMCUSTOM.dwPetID == pMyPet->m_dwPetID ) return FALSE;
	}
	
	if ( pITEM->sBasicOp.emItemType == ITEM_QITEM )
	{
		if ( !m_pLandMan->IsQBoxEnabled() )	return FALSE;
	}

	//	�?��?�?
	if ( !pITEM->sBasicOp.IsTHROW() )						return FALSE;

	/*dmk14 disable drop on costume items non drop*/
	SITEM *pItemDisguise = GLItemMan::GetInstance().GetItem ( sITEMCUSTOM.nidDISGUISE );
	if ( pItemDisguise && !pItemDisguise->sBasicOp.IsTHROW() )			return FALSE;

	// GMCharEdit �� ���� �������� ������ �?����?�?
	if ( sITEMCUSTOM.IsGM_GENITEM() )						return FALSE;

	//	Item Drop ���?
	BOOL bDrop = m_pLandMan->DropItem ( vCollisionPos, const_cast<SITEMCUSTOM*> ( &sITEMCUSTOM ) );
	if ( !bDrop )				return S_FALSE;

	//	Note :�������� ���� ���� ���?���?
	//
	GLITEMLMT::GetInstance().ReqItemRoute ( sITEMCUSTOM, ID_CHAR, m_dwCharID, ID_CHAR, 0, EMITEM_ROUTE_GROUND, sITEMCUSTOM.wTurnNum );

	
	{
		char szTempChar[512] = {0,};
		string str;
		sprintf( szTempChar, ",[%s][%s], %s %02d_%02d, %s x(%d/%d), GenNum(%d)", m_szUID, m_szName, LOG_TH_DROP_ITEM,
								sITEMCUSTOM.sNativeID.wMainID,
								sITEMCUSTOM.sNativeID.wSubID,
								pITEM->GetName(),
								sITEMCUSTOM.wTurnNum,
								pITEM->sDrugOp.wPileNum,
								sITEMCUSTOM.lnGenNum);
		str = szTempChar;

		CString strName;
		strName.Format ( "%d.csv",m_dwUserID );
		CDebugSet::ToFileWithTime ( strName.GetString(),"%s", str.c_str() );
	}

	//	Drop �� ������ ����.
	RELEASE_HOLD_ITEM ();

	//	[�??���? �� �?���?������ ����.
	GLMSG::SNETPC_PUTON_RELEASE NetMsg_ReleaseHold(SLOT_HOLD);
	GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsg_ReleaseHold);

	return S_OK;
}

BOOL ISBOTH_HANDHELD ( SITEM *pITEM )
{
	GASSERT ( pITEM );
	return ( (pITEM->sSuitOp.emSuit==SUIT_HANDHELD) && pITEM->sSuitOp.IsBOTHHAND() );
}

HRESULT GLChar::MsgReqSlotToHold ( NET_MSG_GENERIC* nmg )
{
	GLMSG::SNETPC_REQ_SLOT_TO_HOLD *pNetMsg = reinterpret_cast<GLMSG::SNETPC_REQ_SLOT_TO_HOLD*> ( nmg );
	if ( pNetMsg->emSlot >= SLOT_TSIZE )		return S_FALSE;

	/*equipment lock, Juver, 2018/01/18 */
	if ( m_bEnableEquipmentLock && m_bEquipmentLockStatus && !( pNetMsg->emSlot == SLOT_LHAND || pNetMsg->emSlot == SLOT_LHAND_S ) )
		return S_FALSE;

	if ( VALID_HOLD_ITEM () )					return S_FALSE;
	if ( !VALID_SLOT_ITEM(pNetMsg->emSlot) )	return S_FALSE;
	if ( m_sCONFTING.IsCONFRONTING() )			return S_FALSE;

	EMSLOT emRHand = GetCurRHand();
	EMSLOT emLHand = GetCurLHand();

	SITEM *pITEM_LEFT=NULL, *pITEM_RIGHT=NULL;
	if ( VALID_SLOT_ITEM(emLHand) )	pITEM_LEFT = GLItemMan::GetInstance().GetItem(GET_SLOT_ITEM(emLHand).sNativeID);
	if ( VALID_SLOT_ITEM(emRHand) )	pITEM_RIGHT = GLItemMan::GetInstance().GetItem(GET_SLOT_ITEM(emRHand).sNativeID);

	//	���?���?���� ���� ���� ���?	?+?��, �?����. ��?�� �����?�?�������?���� �?�?���?��������.
	//
	if ( pNetMsg->emSlot==emRHand )
	{
		if ( (pITEM_RIGHT->sSuitOp.emAttack==ITEMATT_BOW) || 
			(pITEM_RIGHT->sSuitOp.emAttack==ITEMATT_SPEAR) ||

			/*gun-bullet logic, Juver, 2017/05/27 */
			(pITEM_RIGHT->sSuitOp.emAttack==ITEMATT_GUN) ||
			(pITEM_RIGHT->sSuitOp.emAttack==ITEMATT_RAILGUN) ||
			(pITEM_RIGHT->sSuitOp.emAttack==ITEMATT_PORTALGUN) )
		{
			if ( pITEM_LEFT )	//	?��, ���� ������ ��.
			{
				SITEMCUSTOM sITEM_LHAND = GET_SLOT_ITEM(emLHand);

				WORD wInvenPosX, wInvenPosY;
				BOOL bOk = m_cInventory.FindInsrtable ( pITEM_LEFT->sBasicOp.wInvenSizeX, pITEM_LEFT->sBasicOp.wInvenSizeY, wInvenPosX, wInvenPosY );
				if ( bOk )
				{
					//	���� ������ �?? ����.
					m_cInventory.InsertItem ( sITEM_LHAND, wInvenPosX, wInvenPosY );

					//	[�??���? �?? ������ ����.
					GLMSG::SNETPC_INVEN_INSERT NetMsg_Inven_Insert;
					NetMsg_Inven_Insert.Data = *m_cInventory.GetItem(wInvenPosX, wInvenPosY);
					GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsg_Inven_Insert);

					//	[��?���? �������?�������� �???�?�����?�?����.
				}
				//	Note : �?��? �?? �����?���?���?
				else
				{
					//	Item Drop ���?
					BOOL bDrop = m_pLandMan->DropItem ( m_vPos, &sITEM_LHAND );

					//	Note :�������� ���� ���� ���?���?
					//
					GLITEMLMT::GetInstance().ReqItemRoute ( sITEM_LHAND, ID_CHAR, m_dwCharID, ID_CHAR, 0, EMITEM_ROUTE_GROUND, sITEM_LHAND.wTurnNum );
				}

				//	���� ���� ������.
				RELEASE_SLOT_ITEM(emLHand);

				//	[�??���? SLOT�� �?���?������ ����.
				GLMSG::SNETPC_PUTON_RELEASE NetMsg_PutOn_Release(emLHand);
				GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsg_PutOn_Release);
			}
		}
	}

	if ( pNetMsg->emSlot== SLOT_VEHICLE && m_bGetVehicleFromDB )
	{
		GLGaeaServer::GetInstance().GetConsoleMsg()->Write( "Vehilce Slot Release Error, m_bGetVehicleFromDB : %d",
															 m_bGetVehicleFromDB );
		return S_FALSE;
	}

	/*dmk14 vehicle disable release when active*/
	if( pNetMsg->emSlot == SLOT_VEHICLE && ( m_bVehicle || m_bPassenger ) )	return S_FALSE;

	//	�?�?���?��.
	HOLD_ITEM ( GET_SLOT_ITEM(pNetMsg->emSlot) );

	//	SLOT ������ ����.
	RELEASE_SLOT_ITEM ( pNetMsg->emSlot );

	//	������ �����?�� �� ?�� �?���?
	INIT_DATA ( FALSE, FALSE );

	//	[�??���? SLOT�� �?���?������ ����.
	GLMSG::SNETPC_PUTON_RELEASE NetMsg_PutOn_Release(pNetMsg->emSlot);
	GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsg_PutOn_Release);

	//	[��?���? �?���?���� ������ �?���?�?�?
	GLMSG::SNETPC_PUTON_RELEASE_BRD NetMsg_PutOn_Release_Brd;
	NetMsg_PutOn_Release_Brd.dwGaeaID = m_dwGaeaID;
	NetMsg_PutOn_Release_Brd.emSlot = pNetMsg->emSlot;
	SendMsgViewAround ( reinterpret_cast<NET_MSG_GENERIC*>(&NetMsg_PutOn_Release_Brd) );

	//	[�??���? �?�?�������� ���?
	GLMSG::SNETPC_PUTON_UPDATE NetMsg_PutOn;
	NetMsg_PutOn.emSlot = SLOT_HOLD;
	NetMsg_PutOn.sItemCustom = GET_HOLD_ITEM();
	GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsg_PutOn);


	if ( pNetMsg->emSlot == SLOT_VEHICLE )
	{
		GLGaeaServer::GetInstance().SaveVehicle( m_dwClientID, m_dwGaeaID, false );
	}

	// ���? ���� ������ �?�? �?�?
	DisableSkillFact();
	

	return S_OK;
}

HRESULT GLChar::MsgReqSlotExHold ( NET_MSG_GENERIC* nmg )
{
	GLMSG::SNETPC_REQ_SLOT_EX_HOLD *pNetMsg = reinterpret_cast<GLMSG::SNETPC_REQ_SLOT_EX_HOLD*> ( nmg );
	if ( pNetMsg->emSlot >= SLOT_TSIZE )		return S_FALSE;

	if ( !VALID_HOLD_ITEM () )					return S_FALSE;
	if ( m_sCONFTING.IsCONFRONTING() )			return S_FALSE;

	/*equipment lock, Juver, 2018/01/18 */
	if ( m_bEnableEquipmentLock && m_bEquipmentLockStatus && !( pNetMsg->emSlot == SLOT_LHAND || pNetMsg->emSlot == SLOT_LHAND_S ) )
		return S_FALSE;

	BOOL bOk(FALSE);

#if defined(VN_PARAM) //vietnamtest%%%
	if ( GET_HOLD_ITEM().bVietnamGainItem )	return S_FALSE;
#endif

	if( GET_HOLD_ITEM().nidDISGUISE!=SNATIVEID(false) )
	{
		//	�?�?�� ���� �������� ���?
		bOk = ACCEPT_ITEM ( GET_HOLD_ITEM().sNativeID, GET_HOLD_ITEM().nidDISGUISE );
		if ( !bOk )	return E_FAIL;
	}
	else
	{
		//	�?����?�?�����?���?�?�?
		bOk = ACCEPT_ITEM ( GET_HOLD_ITEM().sNativeID );
		if ( !bOk )	return E_FAIL;
	}

	//	�?�?���?�?���� �������� �?�?
	bOk = CHECKSLOT_ITEM ( GET_HOLD_ITEM().sNativeID, pNetMsg->emSlot );
	if ( !bOk )	return E_FAIL;
	
	WORD wInvenPosX, wInvenPosY;
	SITEMCUSTOM sToHoldItem(NATIVEID_NULL());
	SITEMCUSTOM sToInvenItem(NATIVEID_NULL());
	SITEMCUSTOM sToSlotItem(NATIVEID_NULL());

	SITEM *pITEM_TOSLOT = GLItemMan::GetInstance().GetItem(GET_HOLD_ITEM().sNativeID);
	if ( !pITEM_TOSLOT )	return E_FAIL;

	EMSLOT emRHand = GetCurRHand();
	EMSLOT emLHand = GetCurLHand();

	//	Note : �?�?������ ���?
	//
	if ( pITEM_TOSLOT->sSuitOp.emSuit!=SUIT_HANDHELD )
	{
		if ( !VALID_SLOT_ITEM(pNetMsg->emSlot) )	return S_FALSE;

		//	���� ������ �?�?���?�?�?	#1 ���?
		sToHoldItem = GET_SLOT_ITEM ( pNetMsg->emSlot );

		//	������ ������ ����.
		sToSlotItem = GET_HOLD_ITEM();
	}
	//	�?�?���?������ ���?
	else
	{
		SITEM *pITEM_LEFT=NULL, *pITEM_RIGHT=NULL;
		if ( VALID_SLOT_ITEM(emLHand) )	pITEM_LEFT = GLItemMan::GetInstance().GetItem(GET_SLOT_ITEM(emLHand).sNativeID);
		if ( VALID_SLOT_ITEM(emRHand) )	pITEM_RIGHT = GLItemMan::GetInstance().GetItem(GET_SLOT_ITEM(emRHand).sNativeID);

		//	���?������ �����?�?�?�?���?
		if ( ISBOTH_HANDHELD(pITEM_TOSLOT) )
		{
			if ( pITEM_LEFT && pITEM_RIGHT )
			{
				//	Memo :	�������� �������� ?�?�?���?�?������ �������� ?���� �?�?���?
				if( ( (pITEM_TOSLOT->sSuitOp.emAttack==ITEMATT_BOW) && (pITEM_LEFT->sBasicOp.emItemType!=ITEM_ARROW) ) ||
				//	Memo :	�������� �������� ���?�?���?�?������ �������� ������ �?�?���?
					( (pITEM_TOSLOT->sSuitOp.emAttack==ITEMATT_SPEAR) && (pITEM_LEFT->sBasicOp.emItemType!=ITEM_CHARM) ) ||

					/*gun-bullet logic, Juver, 2017/05/27 */
					( (pITEM_TOSLOT->sSuitOp.emAttack==ITEMATT_GUN) && (pITEM_LEFT->sBasicOp.emItemType!=ITEM_BULLET) ) ||
					( (pITEM_TOSLOT->sSuitOp.emAttack==ITEMATT_RAILGUN) && (pITEM_LEFT->sBasicOp.emItemType!=ITEM_BULLET) ) ||
					( (pITEM_TOSLOT->sSuitOp.emAttack==ITEMATT_PORTALGUN) && (pITEM_LEFT->sBasicOp.emItemType!=ITEM_BULLET) ) ||

				//	Memo :	�������� �������� ?�?�?�����?�?�?�?���?
					( (pITEM_TOSLOT->sSuitOp.emAttack!=ITEMATT_BOW) && (pITEM_TOSLOT->sSuitOp.emAttack!=ITEMATT_SPEAR) &&

					/*gun-bullet logic, Juver, 2017/05/27 */
					(pITEM_TOSLOT->sSuitOp.emAttack!=ITEMATT_GUN) && (pITEM_TOSLOT->sSuitOp.emAttack!=ITEMATT_RAILGUN) && 
					(pITEM_TOSLOT->sSuitOp.emAttack!=ITEMATT_PORTALGUN) ) )
				{
					bOk = m_cInventory.FindInsrtable ( pITEM_LEFT->sBasicOp.wInvenSizeX, pITEM_LEFT->sBasicOp.wInvenSizeY, wInvenPosX, wInvenPosY );
					if ( !bOk )	return E_FAIL;

					//	���� ������ �?? ����.	#1 ���?	//	���� ���� ������.
					sToInvenItem = GET_SLOT_ITEM(emLHand);
				}

				//	���� ������ �?�?���?�?�?	#2 ���?
				sToHoldItem = GET_SLOT_ITEM(emRHand);

				//	������ ������ ����.
				sToSlotItem = GET_HOLD_ITEM();
			}
			else
			{
				if ( !VALID_SLOT_ITEM(pNetMsg->emSlot) )	return S_FALSE;

				//	�?�?���?
				sToHoldItem = GET_SLOT_ITEM(pNetMsg->emSlot);

				//	������ ������ ������ ����.
				sToSlotItem = GET_HOLD_ITEM();
			}
		}
		//	�?�?������ �����?�?�?�?���?
		else
		{
			//	Note : �����?��?�?������ ?���?�?������ ���?
			//
			if ( (pITEM_TOSLOT->sBasicOp.emItemType==ITEM_ARROW) || 
				(pITEM_TOSLOT->sBasicOp.emItemType==ITEM_CHARM) ||

				/*gun-bullet logic, Juver, 2017/05/27 */
				(pITEM_TOSLOT->sBasicOp.emItemType==ITEM_BULLET) )
			{
				//	�??���?���� ����.
				if ( pNetMsg->emSlot != emLHand )
					return E_FAIL;

				//	Note : ��?����?�??�?�??���� ��? ���� ����.
				//
				if ( pITEM_RIGHT && ISBOTH_HANDHELD(pITEM_RIGHT) )
				{
					if ( (pITEM_RIGHT->sSuitOp.emAttack==ITEMATT_BOW) && (pITEM_TOSLOT->sBasicOp.emItemType!=ITEM_ARROW) )		return E_FAIL;
					if ( (pITEM_RIGHT->sSuitOp.emAttack==ITEMATT_SPEAR) && (pITEM_TOSLOT->sBasicOp.emItemType!=ITEM_CHARM) )	return E_FAIL;

					/*gun-bullet logic, Juver, 2017/05/27 */
					if ( (pITEM_RIGHT->sSuitOp.emAttack==ITEMATT_GUN) && (pITEM_TOSLOT->sBasicOp.emItemType!=ITEM_BULLET) )		return E_FAIL;
					if ( (pITEM_RIGHT->sSuitOp.emAttack==ITEMATT_RAILGUN) && (pITEM_TOSLOT->sBasicOp.emItemType!=ITEM_BULLET) )	return E_FAIL;
					if ( (pITEM_RIGHT->sSuitOp.emAttack==ITEMATT_PORTALGUN) && (pITEM_TOSLOT->sBasicOp.emItemType!=ITEM_BULLET) )	return E_FAIL;
				}
				else	return E_FAIL;

				if ( !VALID_SLOT_ITEM(pNetMsg->emSlot) )	return S_FALSE;

				//	���� ������ �?�?���?�?�?	#1 ���?
				sToHoldItem = GET_SLOT_ITEM(pNetMsg->emSlot);

				//	������ ������ ����.
				sToSlotItem = GET_HOLD_ITEM();
			}
			else 
			{
				//	���� �������� ��?���?���?
				if ( pITEM_RIGHT && ISBOTH_HANDHELD(pITEM_RIGHT) )
				{
					//	���?���?���� ���� ���� ���?	?+?��, �?����. ��?�� �����?�?�������?���� �?�?���?��������.
					//
					if ( pITEM_LEFT )
					{
						bOk = m_cInventory.FindInsrtable ( pITEM_LEFT->sBasicOp.wInvenSizeX, pITEM_LEFT->sBasicOp.wInvenSizeY, wInvenPosX, wInvenPosY );
						if ( !bOk )	return E_FAIL;

						//	���� ������ �?? ����. #1 ���?//	���� ���� ������.
						sToInvenItem = GET_SLOT_ITEM(emLHand);
					}

					//	���� ������ �?�?���?�?�?	#2 ���?
					sToHoldItem = GET_SLOT_ITEM(emRHand);

					//	������ ������ ����.
					sToSlotItem = GET_HOLD_ITEM();
				}
				//	�?�����?���?
				else
				{
					if ( !VALID_SLOT_ITEM(pNetMsg->emSlot) )	return S_FALSE;

					//	���� ������ �?�?���?�?�?	#1 ���?
					sToHoldItem = GET_SLOT_ITEM(pNetMsg->emSlot);

					//	������ ������ ����.
					sToSlotItem = GET_HOLD_ITEM();
				}
			}
		}
	}

	//	Note : ������ �?�?��?, �?���?�?�?
	//

	//	Note : �?���?������ ������.
	//
	if ( sToInvenItem.sNativeID != NATIVEID_NULL() )
	{
		m_cInventory.InsertItem ( sToInvenItem, wInvenPosX, wInvenPosY );

		//	[�??���? �?? ������ ����.
		GLMSG::SNETPC_INVEN_INSERT NetMsg_Inven_Insert;
		NetMsg_Inven_Insert.Data = *m_cInventory.GetItem(wInvenPosX, wInvenPosY);
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsg_Inven_Insert);		
	}

	//	Note : �?����.
	//

	if ( sToHoldItem.sNativeID != NATIVEID_NULL() )
	{
		HOLD_ITEM ( sToHoldItem );

		//	[�??���? �?�?�������� ���?
		GLMSG::SNETPC_PUTON_UPDATE NetMsg_PutOn;
		NetMsg_PutOn.emSlot = SLOT_HOLD;
		NetMsg_PutOn.sItemCustom = sToHoldItem;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsg_PutOn);

		// ���? ���� ������ �?�? �?�?
		DisableSkillFact();
	}

	if ( pNetMsg->emSlot == SLOT_VEHICLE )
	{
		GLGaeaServer::GetInstance().SaveVehicle( m_dwClientID, m_dwGaeaID, false );		
	}

	//	Note : ���?�?�?�? ���?���?���� ������ ������ ����. (�?���?������ ������.)
	//
	if ( sToSlotItem.sNativeID != NATIVEID_NULL() )
	{
		//	Note : ���?���?������ �������� ���� ���?
		//
		EMSLOT emSlotRelease(SLOT_TSIZE);
		if ( sToInvenItem.sNativeID!=NATIVEID_NULL() )
		{
			emSlotRelease = emLHand;
			RELEASE_SLOT_ITEM(emLHand);		//	���� ���� ������.
		}

		//	���?�?����.
		SLOT_ITEM ( sToSlotItem, pNetMsg->emSlot );

		//	[�??���? SLOT �� �������� ����.
		//
		GLMSG::SNETPC_PUTON_UPDATE NetMsg_PutOn;
		NetMsg_PutOn.emSlot = pNetMsg->emSlot;
		NetMsg_PutOn.sItemCustom = sToSlotItem;
		NetMsg_PutOn.emSlotRelease = emSlotRelease;					//	������ ������ ����.
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsg_PutOn);

		//	[��?���? �?���?���� ������ �?���?�?�?
		//
		GLMSG::SNETPC_PUTON_UPDATE_BRD NetMsg_PutOn_Update_Brd;
		NetMsg_PutOn_Update_Brd.dwGaeaID = m_dwGaeaID;
		NetMsg_PutOn_Update_Brd.emSlot = pNetMsg->emSlot;
		NetMsg_PutOn_Update_Brd.sItemClient.Assign ( sToSlotItem );
		NetMsg_PutOn_Update_Brd.emSlotRelease = emSlotRelease;		//	������ ������ ����.
		SendMsgViewAround ( reinterpret_cast<NET_MSG_GENERIC*>(&NetMsg_PutOn_Update_Brd) );

		// ���? ���� ������ �?�? �?�?
		DisableSkillFact();
	}

	//	Note : ������ �����?�� �� ?�� �?���?
	//
	INIT_DATA ( FALSE, FALSE );

	return S_OK;
}

HRESULT GLChar::MsgReqHoldToSlot ( NET_MSG_GENERIC* nmg )
{
	GLMSG::SNETPC_REQ_HOLD_TO_SLOT *pNetMsg = reinterpret_cast<GLMSG::SNETPC_REQ_HOLD_TO_SLOT*> ( nmg );
	if ( pNetMsg->emSlot >= SLOT_TSIZE )	return S_FALSE;

	/*equipment lock, Juver, 2018/01/18 */
	if ( m_bEnableEquipmentLock && m_bEquipmentLockStatus && !( pNetMsg->emSlot == SLOT_LHAND || pNetMsg->emSlot == SLOT_LHAND_S ) )
		return S_FALSE;

	if ( !VALID_HOLD_ITEM () )				return S_FALSE;
	SITEM* pItem = GLItemMan::GetInstance().GetItem ( GET_HOLD_ITEM().sNativeID );
	if ( !pItem )							return S_FALSE;
	if ( m_sCONFTING.IsCONFRONTING() )		return S_FALSE;

	const SITEMCUSTOM sItemCustom = GET_HOLD_ITEM ();

	BOOL bOk(FALSE);

#if defined(VN_PARAM) //vietnamtest%%%
	if ( sItemCustom.bVietnamGainItem )	return S_FALSE;
#endif
	
	if( sItemCustom.nidDISGUISE!=SNATIVEID(false) )
	{
		//	�?�?�� ���� �������� ���?
		bOk = ACCEPT_ITEM ( sItemCustom.sNativeID, sItemCustom.nidDISGUISE );
		if ( !bOk )	return E_FAIL;
	}
	else
	{
		//	�?����?�?�����?���?�?�?
		bOk = ACCEPT_ITEM ( sItemCustom.sNativeID );
		if ( !bOk )	return E_FAIL;
	}
	
	//	�?�?���?�?���� �������� �?�?
	bOk = CHECKSLOT_ITEM ( sItemCustom.sNativeID, pNetMsg->emSlot );
	if ( !bOk )	return E_FAIL;

	//	�?�?������ �??���?����.
	bOk = ISEMPTY_SLOT ( sItemCustom.sNativeID, pNetMsg->emSlot );
	if ( !bOk ) return E_FAIL;

	//	���� ���?������ ���?������ "������ ���? ��������.
	if ( ISBOTH_HANDHELD(pItem) )	pNetMsg->emSlot = GetCurRHand();

	//	�?�?���?�?������ ����.
	SLOT_ITEM ( sItemCustom, pNetMsg->emSlot );

	//	�?�?�� ������ ����
	RELEASE_HOLD_ITEM ();

	//	������ �����?�� �� ?�� �?���?
	INIT_DATA ( FALSE, FALSE );

	//	[�??���? �?�?�?���?������ ����.
	GLMSG::SNETPC_PUTON_RELEASE NetMsg_PutOn_Release(SLOT_HOLD);
	GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsg_PutOn_Release);

	//	[�??���? �?�?�?���?�������� Slot�� ����.
	GLMSG::SNETPC_PUTON_UPDATE NetMsg_PutOn;
	NetMsg_PutOn.emSlot = pNetMsg->emSlot;
	NetMsg_PutOn.sItemCustom = sItemCustom;
	GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsg_PutOn);

	//	[��?���? ������ �?���?�?���?
	GLMSG::SNETPC_PUTON_UPDATE_BRD NetMsg_PutOn_Brd;
	NetMsg_PutOn_Brd.dwGaeaID = m_dwGaeaID;
	NetMsg_PutOn_Brd.emSlot = pNetMsg->emSlot;
	NetMsg_PutOn_Brd.sItemClient.Assign ( sItemCustom );
	SendMsgViewAround ( reinterpret_cast<NET_MSG_GENERIC*>(&NetMsg_PutOn_Brd) );

	// ���? ���� ������ �?�? �?�?
	DisableSkillFact();

	return S_OK;
}


HRESULT GLChar::MsgReqSlotChange ( NET_MSG_GENERIC* nmg )
{
	GLMSG::SNETPC_REQ_SLOT_CHANGE *pNetMsg = reinterpret_cast<GLMSG::SNETPC_REQ_SLOT_CHANGE*> ( nmg );

	if( IsUseArmSub() ) SetUseArmSub( FALSE ); // �?���?
	else				SetUseArmSub( TRUE );  // ��������

	//	������ �����?�� �� ?�� �?���?
	INIT_DATA ( FALSE, FALSE, m_sCONFTING.sOption.fHP_RATE );

	//	[�??���? ���� ����
	GLMSG::SNETPC_PUTON_CHANGE NetMsg_PutOn;
	NetMsg_PutOn.bUseArmSub = IsUseArmSub();
	NetMsg_PutOn.fCONFT_HP_RATE = m_sCONFTING.sOption.fHP_RATE;
	GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsg_PutOn);

	//	[��?���? ���� ������ �?�?
	GLMSG::SNETPC_PUTON_CHANGE_BRD NetMsg_PutOn_Brd;
	NetMsg_PutOn_Brd.dwGaeaID = m_dwGaeaID;
	NetMsg_PutOn_Brd.bUseArmSub = IsUseArmSub();
	SendMsgViewAround ( reinterpret_cast<NET_MSG_GENERIC*>(&NetMsg_PutOn_Brd) );

	GLMSG::SNETPC_PUTON_CHANGE_AG NetMsg_PutOn_AG;
	NetMsg_PutOn_AG.bUseArmSub = IsUseArmSub();
	GLGaeaServer::GetInstance().SENDTOAGENT ( m_dwClientID, &NetMsg_PutOn_AG );


	// ���? ���� ������ �?�? �?�?
	DisableSkillFact();
	
	return S_OK;
}

bool GLChar::InsertPileItem ( const SITEMCUSTOM& sItemCustom, WORD wREQINSRTNUM )
{
	SITEM* pItem = GLItemMan::GetInstance().GetItem ( sItemCustom.sNativeID );
	if ( !pItem )				return false;
	if ( !pItem->ISPILE() )		return false;

	WORD wPILENUM = pItem->sDrugOp.wPileNum;
	WORD wINVENX = pItem->sBasicOp.wInvenSizeX;
	WORD wINVENY = pItem->sBasicOp.wInvenSizeY;

	//	Note : �� �������� �?�?�������� �?���?�?��?�?�?���?��?���?�?
	//		������ ���� ���?�?���?�?.
	GLInventory::CELL_MAP &ItemMap = *m_cInventory.GetItemList();
	GLInventory::CELL_MAP_ITER iter = ItemMap.begin();
	for ( ; iter!=ItemMap.end(); ++iter )
	{
		SINVENITEM &sINVENITEM = *(*iter).second;
		SITEMCUSTOM &sITEMCUSTOM = sINVENITEM.sItemCustom;
		if ( sITEMCUSTOM.sNativeID != sItemCustom.sNativeID )	continue;
		if ( sITEMCUSTOM.wTurnNum>=wPILENUM )		continue;
	
		//	���� ������ ��? ������.
		WORD wSURPLUSNUM = wPILENUM - sITEMCUSTOM.wTurnNum;

		if ( wREQINSRTNUM > wSURPLUSNUM )
		{
			//	Note : ���� �������� ��?�� ����. ( ���� )
			sITEMCUSTOM.wTurnNum = wPILENUM;

			//	Note : ?���?�?�� ���� ������ �?�?
			GLMSG::SNETPC_INVEN_DRUG_UPDATE NetMsg;
			NetMsg.wPosX = sINVENITEM.wPosX;
			NetMsg.wPosY = sINVENITEM.wPosY;
			NetMsg.wTurnNum = sITEMCUSTOM.wTurnNum;
			GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsg);

			//	Note : �?�?���� ����.
			wREQINSRTNUM -= wSURPLUSNUM;
		}
		else
		{
			//	Note : ���� �����?�?��?�� �� �����?�?���� ���� �������� �����?��?.
			sITEMCUSTOM.wTurnNum += wREQINSRTNUM;

			//	Note : ?���?�?�� ���� ������ �?�?
			GLMSG::SNETPC_INVEN_DRUG_UPDATE NetMsg;
			NetMsg.wPosX = sINVENITEM.wPosX;
			NetMsg.wPosY = sINVENITEM.wPosY;
			NetMsg.wTurnNum = sITEMCUSTOM.wTurnNum;
			GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsg);

			//	�?�?��? �?���?
			GLMSG::SNETPC_UPDATE_MONEY NetMsgMoney;
			NetMsgMoney.lnMoney = m_lnMoney;
			GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgMoney);

			{
				SITEM *pITEM = GLItemMan::GetInstance().GetItem ( sITEMCUSTOM.sNativeID );
				if ( pITEM )
				{
					char szTempChar[256] = {0,};
					string str;
					sprintf( szTempChar, ",[%s][%s], InsertPileItem x(%d) %02d_%02d, %s x(%d/%d), GenNum(%d)", m_szUID, m_szName, 
											wREQINSRTNUM,
											sITEMCUSTOM.sNativeID.wMainID,
											sITEMCUSTOM.sNativeID.wSubID,
											pITEM->GetName(),
											sITEMCUSTOM.wTurnNum - wREQINSRTNUM,
											pITEM->sDrugOp.wPileNum,
											sITEMCUSTOM.lnGenNum);
					str = szTempChar;

					CString strName;
					strName.Format ( "%d.csv",m_dwUserID );
					CDebugSet::ToFileWithTime ( strName.GetString(),"%s", str.c_str() );
				}
			}

			return true;
		}
	}

	//	Note : ������ �?���?��?���� �������� ���� �?���?�?���?��? ������ �?���?�?�?

	//	�?��?������ ����.
	WORD wONENUM = wREQINSRTNUM / wPILENUM;
	WORD wITEMNUM = wONENUM;

	//	���?�?�������� ��?��.
	WORD wSPLITNUM = wREQINSRTNUM % wPILENUM;
	if ( wSPLITNUM > 0 )				wITEMNUM += 1;
	if ( wSPLITNUM==0 && wITEMNUM>=1 )	wSPLITNUM = wPILENUM;

	for ( WORD i=0; i<wITEMNUM; ++i )
	{
		WORD wInsertPosX(0), wInsertPosY(0);
		BOOL bITEM_SPACE = m_cInventory.FindInsrtable ( wINVENX, wINVENY, wInsertPosX, wInsertPosY );
		GASSERT(bITEM_SPACE&&"���� ������ �?�?�?�� �?�?�������� �?�����?������ ������.");

		//	Note : ���?�?�������� �?���?
		//
		SITEMCUSTOM sITEMCUSTOM(sItemCustom.sNativeID);
		sITEMCUSTOM.tBORNTIME = sItemCustom.tBORNTIME;

		sITEMCUSTOM.cGenType = sItemCustom.cGenType;
		sITEMCUSTOM.cChnID = sItemCustom.cChnID;
		sITEMCUSTOM.cFieldID = sItemCustom.cFieldID;

		if ( wITEMNUM==(i+1) )	sITEMCUSTOM.wTurnNum = wSPLITNUM;	//	������ �������� �?���?
		else					sITEMCUSTOM.wTurnNum = wPILENUM;	//	�?�?���� ������.

		m_cInventory.InsertItem ( sITEMCUSTOM, wInsertPosX, wInsertPosY );	//	�?��?�� �?��?�?

		//	�?? ������ �?��?�?�?���?
		GLMSG::SNETPC_INVEN_INSERT NetMsgInven;
		NetMsgInven.Data = *m_cInventory.GetItem ( wInsertPosX, wInsertPosY );
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgInven);

		{
			SITEM *pITEM = GLItemMan::GetInstance().GetItem ( sITEMCUSTOM.sNativeID );
			if ( pITEM )
			{
				char szTempChar[512] = {0,};
				string str;
				_snprintf( szTempChar, sizeof(szTempChar)-1, ",[%s][%s], \340\276\324\350\301\344\315\340\267\347\301\340\242\351\322\340\273\351\340\273\347\271\241\315\247\343\313\301\350 %02d_%02d, %s x(%d/%d), GenNum(%d)", m_szUID, m_szName, 
					sITEMCUSTOM.sNativeID.wMainID,
					sITEMCUSTOM.sNativeID.wSubID,
					pITEM->GetName(),
					sITEMCUSTOM.wTurnNum,
					pITEM->sDrugOp.wPileNum,
					sITEMCUSTOM.lnGenNum);
				str = szTempChar;

				CString strName;
				strName.Format ( "%d.csv",m_dwUserID );
				CDebugSet::ToFileWithTime ( strName.GetString(),"%s", str.c_str() );
			}
		}
	}

	return true;
}

bool GLChar::DeletePileItem ( SNATIVEID sNID, WORD wREQDELNUM )
{
	SITEM* pItem = GLItemMan::GetInstance().GetItem ( sNID );
	if ( !pItem )				return false;
	if ( !pItem->ISPILE() )		return false;

	WORD wINVENX = pItem->sBasicOp.wInvenSizeX;
	WORD wINVENY = pItem->sBasicOp.wInvenSizeY;

	std::vector<SNATIVEID>	vecDEL;

	//	Note : �� �������� �?�?�������� �?���?�?��?�?�?���?��?���?�?
	//		������ ���� ���?�?���?�?.
	GLInventory::CELL_MAP &ItemMap = *m_cInventory.GetItemList();
	GLInventory::CELL_MAP_ITER iter = ItemMap.begin();
	for ( ; iter!=ItemMap.end(); ++iter )
	{
		if ( wREQDELNUM==0 )						break;

		SINVENITEM &sINVENITEM = *(*iter).second;
		SITEMCUSTOM &sITEMCUSTOM = sINVENITEM.sItemCustom;
		if ( sITEMCUSTOM.sNativeID != sNID )		continue;

		if ( sITEMCUSTOM.wTurnNum>wREQDELNUM )
		{
			sITEMCUSTOM.wTurnNum -= wREQDELNUM;
			wREQDELNUM = 0;

			//	Note : �������� �?���?
			GLMSG::SNETPC_INVEN_DRUG_UPDATE	NetMsgUpdate;
			NetMsgUpdate.wPosX = sINVENITEM.wPosX;
			NetMsgUpdate.wPosY = sINVENITEM.wPosY;
			NetMsgUpdate.wTurnNum = sITEMCUSTOM.wTurnNum;
			GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgUpdate);
		}
		else
		{
			wREQDELNUM -= sITEMCUSTOM.wTurnNum;
			sITEMCUSTOM.wTurnNum = 0;

			vecDEL.push_back ( SNATIVEID(sINVENITEM.wPosX,sINVENITEM.wPosY) );
		}
	}

	if ( !vecDEL.size() )	return true;

	for ( DWORD i=0; i<vecDEL.size(); ++i )
	{
		m_cInventory.DeleteItem ( vecDEL[i].wMainID, vecDEL[i].wSubID );

		//	Note : ���� �?���?
		GLMSG::SNETPC_INVEN_DELETE NetMsgDelete;
		NetMsgDelete.wPosX = vecDEL[i].wMainID;
		NetMsgDelete.wPosY = vecDEL[i].wSubID;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgDelete);
	}

	return true;
}

// *****************************************************
// Desc: NPC �?���?������ ����
// *****************************************************
HRESULT GLChar::MsgReqBuyFromNpc ( NET_MSG_GENERIC* nmg )
{
	GLMSG::SNETPC_REQ_BUY_FROM_NPC *pNetMsg = (GLMSG::SNETPC_REQ_BUY_FROM_NPC *) nmg;

	PCROWDATA pCrowData = GLCrowDataMan::GetInstance().GetCrowData ( pNetMsg->sNID );

	DxConsoleMsg* pConsoleMsg = GLGaeaServer::GetInstance().GetConsoleMsg();

	if ( !m_pLandMan )
	{
		return E_FAIL;
	}

	// ���� NPC ��?�� �?
	PGLCROW pCrow = m_pLandMan->GetCrow ( pNetMsg->dwNPCID );
	if ( !pCrow )					return E_FAIL;

	float fDist = D3DXVec3Length ( &D3DXVECTOR3(m_vPos-pCrow->GetPosition()) );
	float fTalkRange = (float) (pCrow->GetBodyRadius() + GETBODYRADIUS() + 30);
	float fTalkableDis = fTalkRange + 20;

	if ( fDist>fTalkableDis )		return E_FAIL;
	

	if ( !pCrowData )
	{
		//	���� NPC�� �������� �?��?�?
		return E_FAIL;
	}

	if ( !pCrowData->m_sNpcTalkDlg.IsMARKET() )
	{
		//	������ �???�?
		return E_FAIL;
	}

	if ( pCrowData->GetSaleNum() <= pNetMsg->dwChannel )		return E_FAIL;

	GLInventory *pInven = pCrowData->GetSaleInven(pNetMsg->dwChannel);
	if ( !pInven )												return E_FAIL;

	SINVENITEM* pSaleItem(NULL);
	pSaleItem = pInven->GetItem ( pNetMsg->wPosX, pNetMsg->wPosY );

	//	�����?�?�?�������� �����?�?
	if ( !pSaleItem )											return E_FAIL;

	SITEM* pItem = GLItemMan::GetInstance().GetItem ( pSaleItem->sItemCustom.sNativeID );
	if ( !pItem )												return E_FAIL;

	/*contribution point, Juver, 2017/08/23 */
	/*dmk14 contri as currency*/
	if ( pItem->sBasicOp.dwReqContributionPoint != 0 &&
		m_llContributionPoint < (LONGLONG)pItem->sBasicOp.dwReqContributionPoint*pNetMsg->wBuyNum )	
	{
		return E_FAIL;
	}

	/*activity point, Juver, 2017/08/23 */
	if ( pItem->sBasicOp.dwReqActivityPoint != 0 && 
		m_dwActivityPoint < pItem->sBasicOp.dwReqActivityPoint )
	{
		return E_FAIL;
	}

	volatile float fSHOP_RATE = GET_PK_SHOP2BUY();
	if ( fSHOP_RATE==0.0f )										return E_FAIL;

	volatile float fSHOP_2RATE = fSHOP_RATE + m_pLandMan->m_fCommissionRate;
	volatile float fSHOP_2RATE_C = fSHOP_2RATE * 0.01f;

	LONGLONG dwPrice = pCrowData->GetNpcSellPrice(pItem->sBasicOp.sNativeID.dwID);
	volatile LONGLONG llPRICE2;
	volatile LONGLONG llCPRICE2;
	if( dwPrice == 0 )
	{
		dwPrice = pItem->sBasicOp.dwBuyPrice;
		llPRICE2 = (LONGLONG)(dwPrice * fSHOP_2RATE_C);

		//for consumable contribution point
		llCPRICE2 = pItem->sBasicOp.dwReqContributionPoint;
	}
	else
	{
		llPRICE2 = dwPrice;

		//for consumable contribution point
		llCPRICE2 = pItem->sBasicOp.dwReqContributionPoint;
	}

	
	volatile LONGLONG llPRICE3 = (LONGLONG)(llPRICE2*pNetMsg->wBuyNum);
	//for consumable contribution point
	volatile LONGLONG llCPRICE3 = (LONGLONG)(llCPRICE2*pNetMsg->wBuyNum);


	if ( m_lnMoney < llPRICE3 )
	{
		//	���� �����??�?
		return E_FAIL;
	}

	//for consumable contribution point
	if ( m_llContributionPoint < llCPRICE3 )
	{
		return E_FAIL;
	}

	WORD wINVENX = pItem->sBasicOp.wInvenSizeX;
	WORD wINVENY = pItem->sBasicOp.wInvenSizeY;

	//	Note : �?���?���� ������ �?���?�?�?
	//
	BOOL bITEM_SPACE(FALSE);
	if ( pItem->ISPILE() )
	{
		//	��? �������� ���?
		WORD wPILENUM = pItem->sDrugOp.wPileNum;
		SNATIVEID sNID = pItem->sBasicOp.sNativeID;

		//	�?�?�����?�����?�? ( �?���? )
		WORD wREQINSRTNUM = ( pNetMsg->wBuyNum * pItem->GETAPPLYNUM() );

		bITEM_SPACE = m_cInventory.ValidPileInsrt ( wREQINSRTNUM, sNID, wPILENUM, wINVENX, wINVENY );

		//	�?���?���������� ���� ���?��?�?
		if ( !bITEM_SPACE )		return E_FAIL;

		//	Note :�������� ���� ���� ���?���?
		//
		SITEMCUSTOM sDB_ITEM(sNID);
		sDB_ITEM.cGenType = EMGEN_SHOP;
		sDB_ITEM.cChnID = (BYTE)GLGaeaServer::GetInstance().GetServerChannel();
		sDB_ITEM.cFieldID = (BYTE)GLGaeaServer::GetInstance().GetFieldSvrID();
		sDB_ITEM.wTurnNum = wPILENUM;
		sDB_ITEM.tBORNTIME = CTime::GetCurrentTime().GetTime();

		/*item color, Juver, 2018/01/08 */
		SITEM* pitem_data_check = GLItemMan::GetInstance().GetItem( sDB_ITEM.sNativeID );
		if ( pitem_data_check && pitem_data_check->sBasicOp.bItemColor )
		{
			sDB_ITEM.wColor1 = pitem_data_check->sBasicOp.wItemColor1;
			sDB_ITEM.wColor2 = pitem_data_check->sBasicOp.wItemColor2;
		}

		GLITEMLMT::GetInstance().ReqItemRoute ( sDB_ITEM, ID_CHAR, 0, ID_CHAR, m_dwCharID, EMITEM_ROUTE_CHAR, sDB_ITEM.wTurnNum );

		//	Note : ������ �����??�?
		//	
		CheckMoneyUpdate( m_lnMoney, llPRICE3, FALSE, "Buy From Npc." );
		m_bMoneyUpdate = TRUE;

		m_lnMoney -= llPRICE3;					//	���� ����.

		//for consumable contribution point
		m_llContributionPoint -= llCPRICE3;

		//	�� �?�?
		if ( llPRICE3>EMMONEY_LOG )
		{
			GLITEMLMT::GetInstance().ReqMoneyExc ( ID_CHAR, m_dwCharID, ID_CHAR, 0, -LONGLONG(llPRICE3), EMITEM_ROUTE_DELETE );
			GLITEMLMT::GetInstance().ReqMoneyExc ( ID_CHAR, m_dwCharID, ID_CHAR, 0, m_lnMoney, EMITEM_ROUTE_CHAR );
		}

#if defined(_RELEASED) || defined(TW_PARAM) || defined(TH_PARAM) || defined(HK_PARAM) // ***Tracing Log print
		if ( m_bTracingUser )
		{
			NET_LOG_UPDATE_TRACINGCHAR TracingMsg;
			TracingMsg.nUserNum  = GetUserID();
			StringCchCopy( TracingMsg.szAccount, USR_ID_LENGTH+1, m_szUID );

			CString strTemp;
			strTemp.Format( "Buy From Npc, [%s][%s], Buy price:[%I64d], Have Money:[%I64d]",
					 m_szUID, m_szName,  llPRICE3, m_lnMoney );

			StringCchCopy( TracingMsg.szLogMsg, TRACING_LOG_SIZE, strTemp.GetString() );

			m_pGLGaeaServer->SENDTOAGENT( m_dwClientID, &TracingMsg );
		}
#endif
		{
			char szTempChar[512] = {0,};
			string str;
			_snprintf( szTempChar, sizeof(szTempChar)-1, ",[%s][%s], \253\327\351\315\344\315\340\267\347\301\250\322\241 NPC \303\307\301\340\242\351\322\241\315\247\340\264\324\301 %02d_%02d, %s x(%d/%d), GenNum(%d)", m_szUID, m_szName, 
									pSaleItem->sItemCustom.sNativeID.wMainID,
									pSaleItem->sItemCustom.sNativeID.wSubID,
									pItem->GetName(),
									pSaleItem->sItemCustom.wTurnNum,
									pItem->sDrugOp.wPileNum,
									pSaleItem->sItemCustom.lnGenNum);
			str = szTempChar;

			CString strName;
			strName.Format ( "%d.csv",m_dwUserID );
			CDebugSet::ToFileWithTime ( strName.GetString(),"%s", str.c_str() );
		}

		//	Note : �������� �?���?�?��?�?
		//
		InsertPileItem ( sDB_ITEM, wREQINSRTNUM );

		/*activity system, Juver, 2017/11/03 */
		DoActivityTakeItem( sDB_ITEM.sNativeID, wREQINSRTNUM );
	}
	else
	{
		//	�?�?�������� ���?
		WORD wInsertPosX(0), wInsertPosY(0);
		bITEM_SPACE = m_cInventory.FindInsrtable ( wINVENX, wINVENY, wInsertPosX, wInsertPosY );

		//	�?���?���������� ���� ���?��?�?
		if ( !bITEM_SPACE )		return E_FAIL;

		//	Note : ���?�?�������� �����??�?
		//
		SNATIVEID sNID = pSaleItem->sItemCustom.sNativeID;
		SITEMCUSTOM sITEM_NEW = pSaleItem->sItemCustom;
		CTime cTIME = CTime::GetCurrentTime();
		sITEM_NEW.tBORNTIME = cTIME.GetTime();

		sITEM_NEW.wTurnNum = 1;
		sITEM_NEW.cGenType = (BYTE) EMGEN_SHOP;
		sITEM_NEW.cChnID = (BYTE)GLGaeaServer::GetInstance().GetServerChannel();
		sITEM_NEW.cFieldID = (BYTE) GLGaeaServer::GetInstance().GetFieldSvrID();
		sITEM_NEW.lnGenNum = GLITEMLMT::GetInstance().RegItemGen ( sNID, EMGEN_SHOP );

		/*item color, Juver, 2018/01/08 */
		SITEM* pitem_data_check = GLItemMan::GetInstance().GetItem( sITEM_NEW.sNativeID );
		if ( pitem_data_check && pitem_data_check->sBasicOp.bItemColor )
		{
			sITEM_NEW.wColor1 = pitem_data_check->sBasicOp.wItemColor1;
			sITEM_NEW.wColor2 = pitem_data_check->sBasicOp.wItemColor2;
		}

		//	���� �?�?�?�?
		//
		//if( sITEM_NEW.GENERATE_RANDOM_OPT () )
		//{
		//	GLITEMLMT::GetInstance().ReqRandomItem( sITEM_NEW );
		//}

		//	Note : ���� �����??�?
		//
		CheckMoneyUpdate( m_lnMoney, llPRICE2, FALSE, "Buy From Npc." );
		m_bMoneyUpdate = TRUE;

		m_lnMoney -= llPRICE2;

		//for consumable contribution point
		m_llContributionPoint -= llCPRICE2;

		//	�� �?�?
		if ( llPRICE2>EMMONEY_LOG )
		{
			GLITEMLMT::GetInstance().ReqMoneyExc ( ID_CHAR, m_dwCharID, ID_CHAR, 0, -LONGLONG(llPRICE2), EMITEM_ROUTE_DELETE );
			GLITEMLMT::GetInstance().ReqMoneyExc ( ID_CHAR, m_dwCharID, ID_CHAR, 0, m_lnMoney, EMITEM_ROUTE_CHAR );
		}

#if defined(_RELEASED) || defined(TW_PARAM) || defined(TH_PARAM) || defined(HK_PARAM) // ***Tracing Log print
		if ( m_bTracingUser )
		{
			NET_LOG_UPDATE_TRACINGCHAR TracingMsg;
			TracingMsg.nUserNum  = GetUserID();
			StringCchCopy( TracingMsg.szAccount, USR_ID_LENGTH+1, m_szUID );

			CString strTemp;
			strTemp.Format( "Buy From Npc, [%s][%s], Buy price:[%I64d], Have Money:[%I64d]",
					 m_szUID, m_szName,  llPRICE3, m_lnMoney );

			StringCchCopy( TracingMsg.szLogMsg, TRACING_LOG_SIZE, strTemp.GetString() );

			m_pGLGaeaServer->SENDTOAGENT( m_dwClientID, &TracingMsg );
		}
#endif
		
		{
			char szTempChar[512] = {0,};
			string str;
			_snprintf( szTempChar, sizeof(szTempChar)-1, ",[%s][%s], \253\327\351\315\344\315\340\267\347\301\250\322\241 NPC %02d_%02d, %s x(%d/%d), GenNum(%d)", m_szUID, m_szName, 
									pSaleItem->sItemCustom.sNativeID.wMainID,
									pSaleItem->sItemCustom.sNativeID.wSubID,
									pItem->GetName(),
									pSaleItem->sItemCustom.wTurnNum,
									pItem->sDrugOp.wPileNum,
									pSaleItem->sItemCustom.lnGenNum);
			str = szTempChar;

			CString strName;
			strName.Format ( "%d.csv",m_dwUserID );
			CDebugSet::ToFileWithTime ( strName.GetString(),"%s", str.c_str() );
		}

		//	Note : �?��?�� �?��??�?
		//
		BOOL bOK = m_cInventory.InsertItem ( sITEM_NEW, wInsertPosX, wInsertPosY );
		if ( !bOK )		return S_OK;

		//	Note :�������� ���� ���� ���?���?
		//
		GLITEMLMT::GetInstance().ReqItemRoute ( sITEM_NEW, ID_CHAR, 0, ID_CHAR, m_dwCharID, EMITEM_ROUTE_CHAR, sITEM_NEW.wTurnNum );

		//	�?? ������ �?��?�?�?���?
		GLMSG::SNETPC_INVEN_INSERT NetMsgInven;
		NetMsgInven.Data = *m_cInventory.GetItem ( wInsertPosX, wInsertPosY );
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgInven);

		/*activity system, Juver, 2017/11/03 */
		DoActivityTakeItem( sITEM_NEW.sNativeID, sITEM_NEW.wTurnNum );
	}

	if ( pCrow->m_bNpcRecall )
	{
		volatile float fSHOP_RATE_C = fSHOP_RATE * 0.01f;
		volatile LONGLONG llPRICE1 = (LONGLONG)( dwPrice * fSHOP_RATE_C );
		volatile LONGLONG llCommission = llPRICE2 - llPRICE1;

		llCommission = LONGLONG ( llCommission * GLCONST_CHAR::fEARNING_RATE_NPC + 0.1f );

		pCrow->m_lnCommission += llCommission;
	}
	else if ( m_pLandMan->m_dwGuidClubID != CLUB_NULL )
	{
		GLGuidance *pGuid = m_pLandMan->m_pGuidance;
		if ( pGuid && !pGuid->m_bBattle )
		{
			//	Note : ?���� ���� �?�?
			volatile float fSHOP_RATE_C = fSHOP_RATE * 0.01f;
			volatile LONGLONG llPRICE1 = (LONGLONG)( dwPrice * fSHOP_RATE_C );
			volatile LONGLONG llCommission = llPRICE2 - llPRICE1;

			GLClubMan &cClubMan = GLGaeaServer::GetInstance().GetClubMan();
			GLCLUB *pCLUB = cClubMan.GetClub ( m_pLandMan->m_dwGuidClubID );
			if ( pCLUB )
			{
				pCLUB->m_lnIncomeMoney += llCommission;

				// ?�� ������ 1�� �?���?���?�??�?�����?
				if( llCommission > 	EMCLUBINCOMEMONEY_LOG )
					GLITEMLMT::GetInstance().ReqMoneyExc( ID_CHAR, 0, 
														  ID_CLUB, pCLUB->m_dwID,
														  llCommission,
														  EMITEM_ROUTE_CLUBINCOME );

				CDebugSet::ToFile ( "club_income_char.txt", "{BuyFromNpc}, ClubID[%u], CharID[%u], Commission[%I64d], IncomeMoney[%I64d]",
									pCLUB->m_dwID, m_dwCharID, llCommission, pCLUB->m_lnIncomeMoney );
			}
		}
	}

	GLMSG::SNETPC_UPDATE_CONTRIBUTION_POINT netmsgclient;
	netmsgclient.bNotice = false;
	netmsgclient.llPoint = m_llContributionPoint;
	GLGaeaServer::GetInstance().SENDTOCLIENT( m_dwClientID, &netmsgclient );

	//	�?�?��? �?���?
	GLMSG::SNETPC_UPDATE_MONEY NetMsgMoney;
	NetMsgMoney.lnMoney = m_lnMoney;
	GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgMoney);

	return S_OK;
}

// *****************************************************
// Desc: NPC ���� ������ �?�?
// *****************************************************
HRESULT GLChar::MsgReqSaleToNpc ( NET_MSG_GENERIC* nmg )
{
	GLMSG::SNETPC_REQ_SALE_TO_NPC *pNetMsg = (GLMSG::SNETPC_REQ_SALE_TO_NPC *) nmg;
	
	PCROWDATA pCrowData = GLCrowDataMan::GetInstance().GetCrowData ( pNetMsg->sNID );

	DxConsoleMsg* pConsoleMsg = GLGaeaServer::GetInstance().GetConsoleMsg();

	// ���� NPC ��?�� �?
	PGLCROW pCrow = m_pLandMan->GetCrow ( pNetMsg->dwNPCID );
	if ( !pCrow )						return E_FAIL;
	

	float fDist = D3DXVec3Length ( &D3DXVECTOR3(m_vPos-pCrow->GetPosition()) );
	float fTalkRange = (float) (pCrow->GetBodyRadius() + GETBODYRADIUS() + 30);
	float fTalkableDis = fTalkRange + 20;

	if ( fDist>fTalkableDis )			return E_FAIL;
	

	if ( !pCrowData )
	{
		//	���� NPC�� �������� �?��?�?
		return E_FAIL;
	}

	if ( !pCrowData->m_sNpcTalkDlg.IsMARKET() )
	{
		//	������ �???�?
		return E_FAIL;
	}

	if ( !VALID_HOLD_ITEM() )
	{
		//	�?���?�?�?�������� �����?�?
		return E_FAIL;
	}

	const SITEMCUSTOM& sHOLD_ITEM = GET_HOLD_ITEM();
	SITEM* pItem = GLItemMan::GetInstance().GetItem ( sHOLD_ITEM.sNativeID );
	if ( pItem==NULL )						return E_FAIL;

	// �?��?�?DB���?�?
	DWORD dwPetID = sHOLD_ITEM.dwPetID;
	DWORD dwVehicleID = sHOLD_ITEM.dwVehicleID;

	//	�?��?�?
	if ( !pItem->sBasicOp.IsSALE() )
	{
		//	�?�?�������� ����.
		return E_FAIL;
	}

//  ?���?�?�� ���� ������ ���?������ ?���� ������ 
/* 
	volatile float fSHOP_SALE_RATE = GET_PK_SHOP2SALE();
	if ( fSHOP_SALE_RATE==0.0f )			return E_FAIL;

	volatile LONGLONG llPRICE = LONGLONG( pItem->GETPRICE(sHOLD_ITEM.wTurnNum) * GLCONST_CHAR::fDISPRICE );

	volatile float fSHOP_SALE_2RATE = fSHOP_SALE_RATE - m_pLandMan->m_fCommissionRate;
	volatile float fSHOP_SALE_2RATE_C = (DOUBLE(fSHOP_SALE_2RATE) * 0.01f );
	volatile LONGLONG llDisPRICE2 = LONGLONG( llPRICE * fSHOP_SALE_2RATE_C );
*/

	volatile float fSHOP_SALE_RATE = GET_PK_SHOP2SALE();
	if ( fSHOP_SALE_RATE==0.0f )			return E_FAIL;
	
	volatile LONGLONG dwPrice = pItem->GETSELLPRICE ( sHOLD_ITEM.wTurnNum );  

	volatile float fSHOP_SALE_2RATE = fSHOP_SALE_RATE - m_pLandMan->m_fCommissionRate;
	volatile float fSHOP_SALE_2RATE_C = fSHOP_SALE_2RATE * 0.01f;

	volatile LONGLONG llDisPRICE2 = LONGLONG( dwPrice * fSHOP_SALE_2RATE_C );


	if ( pCrow->m_bNpcRecall )
	{
		volatile float fSHOP_RATE_C = fSHOP_SALE_RATE * 0.01f;
		volatile LONGLONG llDisPRICE1 = LONGLONG ( dwPrice * fSHOP_RATE_C );
		volatile LONGLONG llCommission = llDisPRICE1-llDisPRICE2;

		llCommission = LONGLONG ( llCommission * GLCONST_CHAR::fEARNING_RATE_NPC + 0.1f );

		pCrow->m_lnCommission += llCommission;
	}
	else if ( m_pLandMan->m_dwGuidClubID != CLUB_NULL )
	{
		GLGuidance *pGuid = m_pLandMan->m_pGuidance;
		if ( pGuid && !pGuid->m_bBattle )
		{
			//	Note : ?���� ���� �?�?
			volatile float fSHOP_RATE_C = fSHOP_SALE_RATE * 0.01f;
			volatile LONGLONG llDisPRICE1 = LONGLONG ( dwPrice * fSHOP_RATE_C );
			volatile LONGLONG llCommission = llDisPRICE1-llDisPRICE2;
		
			GLClubMan &cClubMan = GLGaeaServer::GetInstance().GetClubMan();
			GLCLUB *pCLUB = cClubMan.GetClub ( m_pLandMan->m_dwGuidClubID );
			if ( pCLUB )
			{
				pCLUB->m_lnIncomeMoney += llCommission;

				// ?�� ������ 1�� �?���?���?�??�?�����?
				if( llCommission > 	EMCLUBINCOMEMONEY_LOG )
					GLITEMLMT::GetInstance().ReqMoneyExc(	ID_CHAR, m_dwCharID, 
															ID_CLUB, pCLUB->m_dwID,
															llCommission,
															EMITEM_ROUTE_CLUBINCOME );

				CDebugSet::ToFile ( "club_income_char.txt", "{SaleToNpc}, ClubID[%u], CharID[%u], Commission[%I64d], IncomeMoney[%I64d]",
									pCLUB->m_dwID, m_dwCharID, llCommission, pCLUB->m_lnIncomeMoney );
			}
		}
	}

	//	�?�?��?.
	CheckMoneyUpdate( m_lnMoney, llDisPRICE2, TRUE, "Sale To Npc." );
	m_bMoneyUpdate = TRUE;

	m_lnMoney += llDisPRICE2;

	//	�� �?�?
	if ( llDisPRICE2>EMMONEY_LOG )
	{
		GLITEMLMT::GetInstance().ReqMoneyExc ( ID_CHAR, 0, ID_CHAR, m_dwCharID, llDisPRICE2, EMITEM_ROUTE_CHAR );
		GLITEMLMT::GetInstance().ReqMoneyExc ( ID_CHAR, m_dwCharID, ID_CHAR, 0, m_lnMoney, EMITEM_ROUTE_CHAR );
	}

#if defined(_RELEASED) || defined(TW_PARAM) || defined(TH_PARAM) || defined(HK_PARAM) // ***Tracing Log print
	if ( m_bTracingUser )
	{
		NET_LOG_UPDATE_TRACINGCHAR TracingMsg;
		TracingMsg.nUserNum  = GetUserID();
		StringCchCopy( TracingMsg.szAccount, USR_ID_LENGTH+1, m_szUID );

		CString strTemp;
		strTemp.Format( "Sale To Npc, [%s][%s], Sale price:[%I64d], Have Money:[%I64d]",
				 m_szUID, m_szName,  llDisPRICE2, m_lnMoney );

		StringCchCopy( TracingMsg.szLogMsg, TRACING_LOG_SIZE, strTemp.GetString() );

		m_pGLGaeaServer->SENDTOAGENT( m_dwClientID, &TracingMsg );
	}
#endif
	
	{
		char szTempChar[512] = {0,};
		string str;
		_snprintf( szTempChar, sizeof(szTempChar)-1, ",[%s][%s], \242\322\302\344\315\340\267\347\301\343\313\351 NPC %02d_%02d, %s x(%d/%d), GenNum(%d)", m_szUID, m_szName, 
								sHOLD_ITEM.sNativeID.wMainID,
								sHOLD_ITEM.sNativeID.wSubID,
								pItem->GetName(),
								sHOLD_ITEM.wTurnNum,
								pItem->sDrugOp.wPileNum,
								sHOLD_ITEM.lnGenNum);
		str = szTempChar;

		CString strName;
		strName.Format ( "%d.csv",m_dwUserID );
		CDebugSet::ToFileWithTime ( strName.GetString(),"%s", str.c_str() );
	}

	//	Note :�������� ���� ���� ���?���?
	//
	GLITEMLMT::GetInstance().ReqItemRoute ( sHOLD_ITEM, ID_CHAR, m_dwCharID, ID_CHAR, 0, EMITEM_ROUTE_SHOP, sHOLD_ITEM.wTurnNum );

	//	������ ����.
	RELEASE_HOLD_ITEM();

	//	�?�?��? �?���?
	GLMSG::SNETPC_UPDATE_MONEY NetMsgMoney;
	NetMsgMoney.lnMoney = m_lnMoney;
	GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgMoney);

	//	[�??���? �?�?�?���?������ ����.
	GLMSG::SNETPC_PUTON_RELEASE NetMsg_PutOn_Release(SLOT_HOLD);
	GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsg_PutOn_Release);

	// ��?���� ���?�������� ������ �?�?��DB ����
	if ( pItem->sBasicOp.emItemType == ITEM_PET_CARD && dwPetID != 0 )
	{
		// ���� �������?���?�?
		GLGaeaServer::GetInstance().ReserveDropOutPet ( SDROPOUTPETINFO(m_dwPetGUID,true,false) );

		CDeletePet* pDbAction = new CDeletePet ( m_dwCharID, dwPetID );
		GLDBMan* pDBMan = GLGaeaServer::GetInstance().GetDBMan ();
		if ( pDBMan ) pDBMan->AddJob ( pDbAction );

		// ���� �����?�?��?������ ?���?�?�� �?���?
		CGetRestorePetList *pDbAction1 = new CGetRestorePetList ( m_dwCharID, m_dwClientID );
		if ( pDBMan ) pDBMan->AddJob ( pDbAction1 );
	}

	if ( pItem->sBasicOp.emItemType == ITEM_VEHICLE && dwVehicleID != 0 )
	{
		CDeleteVehicle* pDbAction = new CDeleteVehicle ( m_dwClientID, m_dwCharID, dwVehicleID );
		GLDBMan* pDBMan = GLGaeaServer::GetInstance().GetDBMan ();
		if ( pDBMan ) pDBMan->AddJob ( pDbAction );		
	}

	return S_OK;
}


HRESULT GLChar::MsgReqFireCracker ( NET_MSG_GENERIC* nmg )
{
	GLMSG::SNETPC_REQ_FIRECRACKER_BRD *pNetMsg = (GLMSG::SNETPC_REQ_FIRECRACKER_BRD *) nmg;

	GLMSG::SNETPC_REQ_FIRECRACKER_FB NetMsgFB;

	if ( !VALID_HOLD_ITEM () )
	{
		NetMsgFB.emFB = EMREQ_FIRECRACKER_FB_FAIL;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgFB);
		return E_FAIL;
	}

	if ( m_sTrade.Valid() )
	{
		NetMsgFB.emFB = EMREQ_FIRECRACKER_FB_FAIL;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgFB);
		return E_FAIL;
	}

	SITEM* pITEM = GET_SLOT_ITEMDATA ( SLOT_HOLD );
	if ( !pITEM )
	{
		NetMsgFB.emFB = EMREQ_FIRECRACKER_FB_NOITEM;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgFB);
		return E_FAIL;
	}

	if ( CheckCoolTime( pITEM->sBasicOp.sNativeID ) ) return E_FAIL;

	SITEMCUSTOM &sCUSTOM = m_PutOnItems[SLOT_HOLD];

	if ( pITEM->sBasicOp.emItemType!=ITEM_FIRECRACKER )
	{
		NetMsgFB.emFB = EMREQ_FIRECRACKER_FB_NOITEM;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgFB);
		return E_FAIL;
	}

	if ( pITEM->sBasicOp.strTargetEffect.empty() )
	{
		NetMsgFB.emFB = EMREQ_FIRECRACKER_FB_NOITEM;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgFB);
		return E_FAIL;
	}

	//	Note : ���� ���?
	//
	GLMSG::SNETPC_REQ_FIRECRACKER_BRD NetMsgBrd;
	NetMsgBrd.nidITEM = sCUSTOM.sNativeID;
	NetMsgBrd.vPOS = pNetMsg->vPOS;
	SNDMSGAROUND ( (NET_MSG_GENERIC*) &NetMsgBrd );

	GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgBrd);

	//	Note : ���� �����?�?�?
	//
	NetMsgFB.emFB = EMREQ_FIRECRACKER_FB_OK;
	GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgFB);

	//	Note : ������ �?�?
	//
	DoDrugSlotItem (SLOT_HOLD );

	return S_OK;
}

/* 4-23-23 Emoji System - ufdev */
HRESULT GLChar::MsgReqEmoji ( NET_MSG_GENERIC* nmg )
{
	GLMSG::SNETPC_REQ_EMOJI *pNetMsg = (GLMSG::SNETPC_REQ_EMOJI *) nmg;
	GLMSG::SNETPC_REQ_EMOJI_FB MsgFB;

	SINVENITEM* pINVENITEM = m_cInventory.GetItem ( pNetMsg->wPosX, pNetMsg->wPosY );
	if ( !pINVENITEM )
	{
		MsgFB.emFB = EMREQ_EMOJI_FB_NOITEM;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&MsgFB);
		return E_FAIL;
	}

	if ( CheckCoolTime( pINVENITEM->sItemCustom.sNativeID ) )
	{
		return E_FAIL;
	}
	
	SITEM *pITEM = GLItemMan::GetInstance().GetItem ( pINVENITEM->sItemCustom.sNativeID );
	if ( !pITEM )
	{
		MsgFB.emFB = EMREQ_EMOJI_FB_NOITEM;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&MsgFB);
		return E_FAIL;
	}

	if ( pITEM->sBasicOp.strTargetEffect.empty() )			
	{
		MsgFB.emFB = EMREQ_EMOJI_FB_NOITEM;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&MsgFB);
		return E_FAIL;
	}

	if ( pITEM->sBasicOp.emItemType != ITEM_EMOJI )		
	{
		MsgFB.emFB = EMREQ_EMOJI_FB_NOITEM;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&MsgFB);
		return E_FAIL;
	}
	
	GLMSG::SNETPC_REQ_EMOJI_BRD NetMsgBrd;
	NetMsgBrd.nidITEM = pINVENITEM->sItemCustom.sNativeID;
	NetMsgBrd.dwTarID = m_dwGaeaID;
	//NetMsgBrd.vPOS = m_vPos;
	SNDMSGAROUND ( (NET_MSG_GENERIC*) &NetMsgBrd );
	GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgBrd);

	MsgFB.emFB = EMREQ_EMOJI_FB_OK;
	GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&MsgFB);

	DoDrugInvenItem ( pNetMsg->wPosX, pNetMsg->wPosY );

	return S_OK;
}

HRESULT GLChar::MsgInvenVietnamGet ( NET_MSG_GENERIC* nmg )
{
	if ( !IsValidBody() )	return E_FAIL;
//	if( m_dwVietnamGainType == GAINTYPE_EMPTY ) return E_FAIL;
//	if( m_dwVietnamGainType == GAINTYPE_HALF ) return E_FAIL;

	GLMSG::SNETPC_INVEN_VIETNAM_INVENGET *pNetMsg = (GLMSG::SNETPC_INVEN_VIETNAM_INVENGET *) nmg;


	SINVENITEM* pInvenItem = m_cInventory.GetItem ( pNetMsg->wPosX, pNetMsg->wPosY );
	if ( !pInvenItem )	return E_FAIL;

	if ( CheckCoolTime( pInvenItem->sItemCustom.sNativeID ) )	return E_FAIL;

	SITEM* pItem = GLItemMan::GetInstance().GetItem ( pInvenItem->sItemCustom.sNativeID );
	if ( !pItem || pItem->sDrugOp.wCureVolume == 0 )	return E_FAIL;

    if( pNetMsg->bGetExp )
	{
		// ?�� 
		if ( pItem->sDrugOp.bRatio ) 
		{
			LONGLONG lAddExp;
			LONGLONG lAddMoney;

			float fRate = (float)pItem->sDrugOp.wCureVolume / 100.0f;

			lAddExp = m_lVNGainSysExp * fRate;
			lAddMoney = m_lVNGainSysMoney * fRate;

			if ( lAddExp > m_lVNGainSysExp ) lAddExp = m_lVNGainSysExp;
			if ( lAddMoney > m_lVNGainSysMoney ) lAddMoney = m_lVNGainSysMoney;

			m_lVNGainSysExp -= lAddExp;
			m_lVNGainSysMoney -= lAddMoney;

			m_sExperience.lnNow += lAddExp;
			m_lnMoney			+= lAddMoney;

			m_bVietnamLevelUp = TRUE; 
		}
		else 
		{
			LONGLONG lAddExp;
			if( m_lVNGainSysExp < pItem->sDrugOp.wCureVolume )
			{
				lAddExp = m_lVNGainSysExp;
				m_lVNGainSysExp = 0;
			}else{
				lAddExp = pItem->sDrugOp.wCureVolume;
				m_lVNGainSysExp -= pItem->sDrugOp.wCureVolume;
			}
			m_sExperience.lnNow += lAddExp;
			m_lnMoney			+= m_lVNGainSysMoney;

			m_lVNGainSysMoney = 0;
			m_bVietnamLevelUp = TRUE; 
		}

		DoDrugInvenItem ( pNetMsg->wPosX, pNetMsg->wPosY );

		GLMSG::SNETPC_INVEN_VIETNAM_EXPGET_FB NetMsgFB;
		NetMsgFB.lnVnMoney = m_lVNGainSysMoney;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgFB);

		//	Note : ?���?�?�� �� �?�?��?�� �?���?
		GLMSG::SNETPC_UPDATE_MONEY NetMsg;
		NetMsg.lnMoney = m_lnMoney;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsg);

		//	Note : �?�?�?�?
		//
		/*if ( lnAmount>EMMONEY_LOG )
		{
			GLITEMLMT::GetInstance().ReqMoneyExc ( ID_CHAR, 0, ID_CHAR, m_dwCharID, lnAmount, EMITEM_ROUTE_VNINVEN );
			GLITEMLMT::GetInstance().ReqMoneyExc ( ID_CHAR, m_dwCharID, ID_CHAR, 0, m_lnMoney, EMITEM_ROUTE_CHAR );
		}*/
	}else{
		m_dwVietnamInvenCount += pItem->sDrugOp.wCureVolume;
		DoDrugInvenItem ( pNetMsg->wPosX, pNetMsg->wPosY );
		GLMSG::SNETPC_INVEN_VIETNAM_ITEMGET_FB NetMsgFB;
		NetMsgFB.dwVietnamInvenCount = m_dwVietnamInvenCount;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgFB);

	}

	//	[�??���? �?�?������ �?��?.


	return S_OK;
}

HRESULT GLChar::MsgReqInvenDrug ( NET_MSG_GENERIC* nmg )
{
	if ( !IsValidBody() )	return E_FAIL;

	GLMSG::SNETPC_REQ_INVENDRUG *pNetMsg = (GLMSG::SNETPC_REQ_INVENDRUG *) nmg;

	SINVENITEM* pInvenItem = m_cInventory.GetItem ( pNetMsg->wPosX, pNetMsg->wPosY );
	if ( !pInvenItem )	return E_FAIL;

	if ( CheckCoolTime( pInvenItem->sItemCustom.sNativeID ) )	return E_FAIL;

	SITEM* pItem = GLItemMan::GetInstance().GetItem ( pInvenItem->sItemCustom.sNativeID );
	if ( !pItem || pItem->sDrugOp.emDrug==ITEM_DRUG_NONE )	return E_FAIL;

	if ( m_sCONFTING.IsFIGHTING() )
	{
		if ( !m_sCONFTING.IsRECOVE() )
		{
			//	Note : ?���� ���?���� ���� ?���?�?�� �?�?
			//
			GLMSG::SNETPC_CONFRONT_RECOVE NetMsg;
			NetMsg.wRECOVER = m_sCONFTING.wRECOVER;
			GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsg);

			return E_FAIL;
		}

		if ( m_sCONFTING.sOption.wRECOVER!=USHRT_MAX )
		{
			m_sCONFTING.COUNTRECOVE();

			//	Note : ?���� ���?���� ���� ?���?�?�� �?�?
			//
			GLMSG::SNETPC_CONFRONT_RECOVE NetMsg;
			NetMsg.wRECOVER = m_sCONFTING.wRECOVER;
			GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsg);
		}
	}

	//	Note : pk �����?���?�?���?�?���?���??������ �����?�����?
	//
	DWORD dwPK_LEVEL = GET_PK_LEVEL();
	if ( dwPK_LEVEL != UINT_MAX && dwPK_LEVEL>GLCONST_CHAR::dwPK_DRUG_ENABLE_LEVEL )
	{
		return E_FAIL;
	}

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
		if ( m_sHP.wNow == m_sHP.wMax ) return E_FAIL;
		m_sHP.INCREASE ( pItem->sDrugOp.wCureVolume, pItem->sDrugOp.bRatio );
		break;

	case ITEM_DRUG_MP:
		if ( m_sMP.wNow == m_sMP.wMax ) return E_FAIL;
		m_sMP.INCREASE ( pItem->sDrugOp.wCureVolume, pItem->sDrugOp.bRatio );
		break;

	case ITEM_DRUG_SP:
		if ( m_sSP.wNow == m_sSP.wMax ) return E_FAIL;
		m_sSP.INCREASE ( pItem->sDrugOp.wCureVolume, pItem->sDrugOp.bRatio );
		break;

	case ITEM_DRUG_HP_MP:
		if ( m_sHP.wNow == m_sHP.wMax && m_sMP.wNow == m_sMP.wMax ) return E_FAIL;
		m_sHP.INCREASE ( pItem->sDrugOp.wCureVolume, pItem->sDrugOp.bRatio );
		m_sMP.INCREASE ( pItem->sDrugOp.wCureVolume, pItem->sDrugOp.bRatio );
		break;

	case ITEM_DRUG_MP_SP:
		if ( m_sMP.wNow == m_sMP.wMax && m_sSP.wNow == m_sSP.wMax ) return E_FAIL;
		m_sMP.INCREASE ( pItem->sDrugOp.wCureVolume, pItem->sDrugOp.bRatio );
		m_sSP.INCREASE ( pItem->sDrugOp.wCureVolume, pItem->sDrugOp.bRatio );
		break;

	case ITEM_DRUG_HP_MP_SP:
		if ( m_sHP.wNow == m_sHP.wMax && m_sMP.wNow == m_sMP.wMax && m_sSP.wNow == m_sSP.wMax ) return E_FAIL;
		m_sHP.INCREASE ( pItem->sDrugOp.wCureVolume, pItem->sDrugOp.bRatio );
		m_sMP.INCREASE ( pItem->sDrugOp.wCureVolume, pItem->sDrugOp.bRatio );
		m_sSP.INCREASE ( pItem->sDrugOp.wCureVolume, pItem->sDrugOp.bRatio );
		break;

		/*combatpoint logic, Juver, 2017/05/28 */
	case ITEM_DRUG_CP:
		if ( m_sCombatPoint.wNow == m_sCombatPoint.wMax ) return E_FAIL;
		m_sCombatPoint.INCREASE ( pItem->sDrugOp.wCureVolume, pItem->sDrugOp.bRatio );
		break;
	//case ITEM_DRUG_HP:
	//case ITEM_DRUG_MP:
	//case ITEM_DRUG_SP:
	//case ITEM_DRUG_HP_MP:
	//case ITEM_DRUG_MP_SP:
	//case ITEM_DRUG_HP_MP_SP:
	//	RECEIVE_DRUGFACT(pItem->sDrugOp.emDrug,pItem->sDrugOp.wCureVolume,pItem->sDrugOp.bRatio);
	//	break;

	case ITEM_DRUG_CURE:
	case ITEM_DRUG_HP_CURE:
	case ITEM_DRUG_HP_MP_SP_CURE:
		{
			BOOL bSTATEBLOW = ISSTATEBLOW();

			if( pItem->sDrugOp.emDrug == ITEM_DRUG_HP_CURE )
			{
				if ( m_sHP.wNow == m_sHP.wMax && !bSTATEBLOW ) return E_FAIL;
				m_sHP.INCREASE ( pItem->sDrugOp.wCureVolume, pItem->sDrugOp.bRatio );
				bSTATEBLOW = TRUE;
			}

			if( pItem->sDrugOp.emDrug == ITEM_DRUG_HP_MP_SP_CURE )
			{
				if ( m_sHP.wNow == m_sHP.wMax && m_sMP.wNow == m_sMP.wMax 
					&& m_sSP.wNow == m_sSP.wMax && !bSTATEBLOW ) return E_FAIL;
				m_sHP.INCREASE ( pItem->sDrugOp.wCureVolume, pItem->sDrugOp.bRatio );
				m_sMP.INCREASE ( pItem->sDrugOp.wCureVolume, pItem->sDrugOp.bRatio );
				m_sSP.INCREASE ( pItem->sDrugOp.wCureVolume, pItem->sDrugOp.bRatio );
				bSTATEBLOW = TRUE;
			}

			if ( !bSTATEBLOW ) return E_FAIL;

			GLMSG::SNETPC_CURESTATEBLOW_BRD	NetMsgBrd;
			for ( int i=0; i<EMBLOW_MULTI; ++i )
			{
				if ( m_sSTATEBLOWS[i].emBLOW==EMBLOW_NONE )		continue;

				EMDISORDER emDIS = STATE_TO_DISORDER(m_sSTATEBLOWS[i].emBLOW);
				if ( !(pItem->sDrugOp.dwCureDISORDER&emDIS) )	continue;

				//	�����?�?���??? �����?.
				m_sSTATEBLOWS[i].fAGE = 0.0f;
			}

			//	�����?�??�����?�??���?�?�?
			NetMsgBrd.emCrow = CROW_PC;
			NetMsgBrd.dwID = m_dwGaeaID;
			NetMsgBrd.dwCUREFLAG = pItem->sDrugOp.dwCureDISORDER;
			GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgBrd);

			//	�����?�??�����?��?���?�?�?
			SNDMSGAROUND ( (NET_MSG_GENERIC*)&NetMsgBrd );
		}
		break;
	};


	//	Note : ������ �?�?
	//
	DoDrugInvenItem ( pNetMsg->wPosX, pNetMsg->wPosY );

	//	Note : ���?��? ��?�� [�?�?��?��,����]�� ?���?�?�? �?�?
	MsgSendUpdateState ();

	return S_OK;
}

/*11-3-25, ItemShop Ingame  Gift */
HRESULT GLChar::MsgGetPoints ( NET_MSG_GENERIC* nmg )
{
	if ( !IsValidBody() )	return E_FAIL;
	GLMSG::SNETPC_RETRIEVE_POINTS_FB *pNetMsg = (GLMSG::SNETPC_RETRIEVE_POINTS_FB *) nmg;
	
	GLMSG::SNETPC_RETRIEVE_POINTS_FB pNetMsgFB;
	pNetMsgFB.emFB = pNetMsg->emFB;
	pNetMsgFB.PPoints = pNetMsg->PPoints;
	pNetMsgFB.VPoints = pNetMsg->VPoints;
	GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&pNetMsgFB);
	return S_OK;
}

HRESULT GLChar::MsgRetrievePoints ( NET_MSG_GENERIC* nmg )
{
	if ( !IsValidBody() )	return E_FAIL;
	GLMSG::SNETPC_RETRIEVE_POINTS *pNetMsg = (GLMSG::SNETPC_RETRIEVE_POINTS *) nmg;
	if ( GLGaeaServer::GetInstance().GetDBMan() )
	{
		CGetPoints* pDbAction = new CGetPoints ( m_dwCharID, m_dwUserID , m_dwClientID );
		GLGaeaServer::GetInstance().GetDBMan()->AddJob ( pDbAction );
	}

	return S_OK;
}

HRESULT GLChar::MsgReqInvenItemShopInfo ( NET_MSG_GENERIC* nmg )
{
	if ( !IsValidBody() )	return E_FAIL;
	GLMSG::SNET_GET_ITEMSHOP_FROMDB* pNetMsg = (GLMSG::SNET_GET_ITEMSHOP_FROMDB*) nmg;

	CString strUID = m_szUID;
    std::vector<ITEMSHOP> vItem;

	// DB���� ���������� ���� ��������

	if ( GLGaeaServer::GetInstance().GetDBMan() )
	{
		CGetItemShop* pDbAction = new CGetItemShop (m_dwCharID);
		GLGaeaServer::GetInstance().GetDBMan()->AddJob ( pDbAction );
	}
		
	return S_OK;
}
HRESULT GLChar::MsgBuyItemShop ( NET_MSG_GENERIC* nmg )
{
	if ( !IsValidBody() )	return E_FAIL;

	GLMSG::SNET_ITEMSHOP_ITEM_BUY *pNetMsg = (GLMSG::SNET_ITEMSHOP_ITEM_BUY *) nmg;

	GLMSG::SNET_ITEMSHOP_ITEM_BUY NetMsg;
	NetMsg.bBuy = pNetMsg->bBuy;
	NetMsg.dwUserID = pNetMsg->dwUserID;

	GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsg);

	return S_OK;
}

/*11-3-25, ItemShop Ingame  Gift */
HRESULT GLChar::MsgReqInvenItemShop ( NET_MSG_GENERIC* nmg )
{
	if ( !IsValidBody() )	return E_FAIL;

	GLMSG::SNET_ITEMSHOP_BUY *pNetMsg = (GLMSG::SNET_ITEMSHOP_BUY *) nmg;

	if ( pNetMsg->bGift )
	{
		ITEMSHOP* pShopItemData = GETITEMSHOPDATA( atoi(pNetMsg->szPurKey) );
		// Database currency 1 is Online Point (the legacy enum name is reversed).
		if ( !pShopItemData || pShopItemData->wItemCurrency == ITEMSHOP::EMITEMSHOP_PREMIUM )
		{
			GLMSG::SNET_ITEMSHOP_ITEM_BUY NetMsgFB;
			NetMsgFB.dwUserID = m_dwUserID;
			NetMsgFB.bBuy = false;
			GLGaeaServer::GetInstance().SENDTOCLIENT( m_dwClientID, &NetMsgFB );
			return E_FAIL;
		}
	}

	if ( GLGaeaServer::GetInstance().GetDBMan() )
	{
		CItemShop_Get *pDbAction = new CItemShop_Get( m_dwClientID, m_dwUserID, pNetMsg->szPurKey, pNetMsg->bGift, pNetMsg->szUID );
		GLGaeaServer::GetInstance().GetDBMan()->AddJob ( pDbAction );
		
	}
	
	return S_OK;
}

/*11-3-25, ItemShop Ingame  Gift */
HRESULT GLChar::MsgReqInvenItemShopCart ( NET_MSG_GENERIC* nmg )
{
	//if( !GLCONST_CHAR::bFeatureItemShop )
	//	return E_FAIL;

	if( !IsValidBody() )
		return E_FAIL;

	//if( !GLGaeaServer::GetInstance().m_bItemShopEnable )
	//	return E_FAIL;

	GLMSG::SNET_ITEMSHOP_C2F_BUY_REQ *pNetMsg = (GLMSG::SNET_ITEMSHOP_C2F_BUY_REQ *) nmg;

	GLMSG::SNET_ITEMSHOP_F2C_BUY_FB pNetMsgFB;

	DWORD wTotalUserPoint	= 0;
	WORD wTotalOnlinePoint	= 0;


	BOOL bCanSendGift		= TRUE;
	//BOOL bGift				= FALSE;
	//char szFriendName[USR_ID_LENGTH+1];

	int nItemCartIndex = 0;
	DWORD dwProductNum[ITEMSHOP_MAX_CART];
	for( int i=0; i< ITEMSHOP_MAX_CART; ++i )
	{
		dwProductNum[i] = 0;

		if( pNetMsg->dwProductNum[i] == 0 )
			continue;

		//get shop item data
		ITEMSHOP* pShopItemData = GETITEMSHOPDATA( pNetMsg->dwProductNum[i] );
		if( !pShopItemData )
			continue;

		//check available stock
		if( pShopItemData->wItemStock != 65535 &&
			pShopItemData->wItemStock == 0)
			continue;

		//check valid item data
		SITEM* pItem = GLItemMan::GetInstance().GetItem( pShopItemData->sID );
		if( !pItem )
			continue;

		if( pShopItemData->wItemCurrency == ITEMSHOP::EMITEMSHOP_PREMIUM )
		{
			wTotalUserPoint += pShopItemData->GetTotalPrice();
			bCanSendGift = FALSE;
		}
		else if( pShopItemData->wItemCurrency == ITEMSHOP::EMITEMSHOP_ONLINE )
		{
			wTotalOnlinePoint += pShopItemData->GetTotalPrice();
		}

		dwProductNum[nItemCartIndex++] = pNetMsg->dwProductNum[i];
	}




	DWORD dwTarDbNum = m_dwCharID;

	//check friend online
	if( strlen( pNetMsg->szFriendName ) > 0 )
	{
		if( !bCanSendGift )
		{
			pNetMsgFB.emFB = EMREQ_ITEMSHOP_SEND_ITEM_FB_ERROR;
			GLGaeaServer::GetInstance().SENDTOCLIENT( m_dwClientID, &pNetMsgFB );
			return E_FAIL;
		}

		PGLCHAR pFriendChar = GLGaeaServer::GetInstance().GetChar( std::string(pNetMsg->szFriendName) );
		if( !pFriendChar )
		{
			pNetMsgFB.emFB = EMREQ_ITEMSHOP_SEND_ITEM_FB_OFFLINE;
			GLGaeaServer::GetInstance().SENDTOCLIENT( m_dwClientID, &pNetMsgFB );
			return E_FAIL;
		}
		else
		{
			dwTarDbNum = pFriendChar->m_dwCharID;
			//StringCchCopy( szFriendName, USR_ID_LENGTH+1, pFriendChar->m_szName );
			//bGift = TRUE;
		}
	}

	//buy item db process
	{
		CItemShop_Cart *pDbAction = new CItemShop_Cart( m_dwCharID, dwTarDbNum, dwProductNum );
		GLDBMan* pDbMan = GLGaeaServer::GetInstance().GetDBMan();
		if( pDbMan )	pDbMan->AddJob( pDbAction );
	}

	return S_OK;
}

HRESULT GLChar::MsgReqInvenBoxInfo ( NET_MSG_GENERIC* nmg )
{
    if (!nmg || nmg->dwSize != sizeof(GLMSG::SNET_GET_CHARGEDITEM_FROMDB)) return E_FAIL;
    if (!m_strShopClaimPending.empty()) return E_FAIL;
	GLMSG::SNET_GET_CHARGEDITEM_FROMDB* pNetMsg = (GLMSG::SNET_GET_CHARGEDITEM_FROMDB*) nmg;

	CString strUID = m_szUID;
    std::vector<SHOPPURCHASE> vItem;

	// DB���� ���������� ���� ��������

	if ( GLGaeaServer::GetInstance().GetDBMan() )
	{
		CGetPurchaseItem* pDbAction = new CGetPurchaseItem ( strUID, m_dwCharID );
		GLGaeaServer::GetInstance().GetDBMan()->AddJob ( pDbAction );
	}
		
	return S_OK;
}

HRESULT GLChar::MsgReqInvenBoxOpen ( NET_MSG_GENERIC* nmg )
{
	if ( !IsValidBody() )	return E_FAIL;

	GLMSG::SNET_INVEN_BOXOPEN *pNetMsg = (GLMSG::SNET_INVEN_BOXOPEN *) nmg;

	GLMSG::SNET_INVEN_BOXOPEN_FB NetMsgFB;

	WORD wPosX = pNetMsg->wPosX;
	WORD wPosY = pNetMsg->wPosY;

	SINVENITEM* pInvenItem = m_cInventory.FindPosItem ( wPosX, wPosY );
	if ( !pInvenItem )
	{
		NetMsgFB.emFB = EMREQ_BOXOPEN_FB_NOITEM;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgFB);
		return E_FAIL;
	}

	wPosX = pInvenItem->wPosX;
	wPosY = pInvenItem->wPosY;

	SITEM* pItem = GLItemMan::GetInstance().GetItem ( pInvenItem->sItemCustom.sNativeID );
	if ( !pItem || pItem->sBasicOp.emItemType!=ITEM_BOX )
	{
		NetMsgFB.emFB = EMREQ_BOXOPEN_FB_NOBOX;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgFB);
		return E_FAIL;
	}

	if ( !pItem->sBox.VALID() )
	{
		NetMsgFB.emFB = EMREQ_BOXOPEN_FB_EMPTY;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgFB);
		return E_FAIL;
	}

	if ( !SIMPLE_CHECK_ITEM( pItem->sBasicOp.sNativeID ) ){
		NetMsgFB.emFB = EMREQ_BOXOPEN_FB_FAIL;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgFB);
		return E_FAIL;
	}

	/*dmk14 box level check fix*/
	if ( m_wLevel < pItem->sBasicOp.wReqLevelDW )		return E_FAIL;
	//	Note : �?���?���� ���� ����.
	//

	/*dmk14 box selection - same as ref */
	if( pItem->sBox.m_bSelect )
	{
		WORD wSelect = 0;
		for ( int i=0; i<ITEM::SBOX::ITEM_SIZE; ++i )
		{
			// Count only selectable entries that actually exist in this box.
			if( pItem->sBox.sITEMS[i].nidITEM == SNATIVEID(false) )	continue;
			if( pNetMsg->bSelect[i] )	wSelect++;
		}
		if( pItem->sBox.m_nMaxSelect != wSelect )		return E_FAIL;
	}

	GLInventory cInvenTemp;
	cInvenTemp.Assign ( m_cInventory );
	// The box is consumed by this transaction, so its cells are available to
	// the rewards. Keeping it in the temporary layout rejects larger class
	// starter sets even though the final inventory layout fits.
	cInvenTemp.DeleteItem ( wPosX, wPosY );

	CString strTemp;
	strTemp.Format( ",[%s][%s],\340\273\324\264\241\305\350\315\247 \303\313\321\312\241\305\350\315\247, [%02d_%02d]",m_szUID, m_szName, pItem->sBasicOp.sNativeID.wMainID,pItem->sBasicOp.sNativeID.wSubID);
	CString strName;
	strName.Format ( "%d.csv",GetUserID() );
	CDebugSet::ToFileWithTime ( strName.GetString(),"%s", strTemp.GetString() );

	for ( int i=0; i<ITEM::SBOX::ITEM_SIZE; ++i )
	{
		// Server-side space validation must match the selected rewards.
		if( pItem->sBox.m_bSelect && !pNetMsg->bSelect[i] )		continue;

		SITEMCUSTOM sCUSTOM;
		sCUSTOM.sNativeID = pItem->sBox.sITEMS[i].nidITEM;
		if ( sCUSTOM.sNativeID==SNATIVEID(false) )				continue;

		SITEM *pITEM = GLItemMan::GetInstance().GetItem ( sCUSTOM.sNativeID );
		if ( !pITEM )
		{
			NetMsgFB.emFB = EMREQ_BOXOPEN_FB_INVALIDITEM;
			GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgFB);
			return E_FAIL;
		}

		BOOL bOK = cInvenTemp.InsertItem ( sCUSTOM );
		if ( !bOK )
		{
			//	Note : �?���?������ ���� ������ �??�?
			//
			NetMsgFB.emFB = EMREQ_BOXOPEN_FB_NOTINVEN;
			GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgFB);
			return E_FAIL;
		}
	}


	strTemp.Format( ",\303\322\302\241\322\303\344\315\340\267\347\301\250\322\241\241\305\350\315\247:");
	strName.Format ( "%d.csv",GetUserID() );
	CDebugSet::ToFileWithTime ( strName.GetString(),"%s", strTemp.GetString() );

	//	Note : ���??�?�?�?�������� �����? �?��.
	//
	for ( int i=0; i<ITEM::SBOX::ITEM_SIZE; ++i )
	{
		SITEMCUSTOM sITEM_NEW;
		sITEM_NEW.sNativeID = pItem->sBox.sITEMS[i].nidITEM;
		DWORD dwAMOUNT = pItem->sBox.sITEMS[i].dwAMOUNT;
		if ( sITEM_NEW.sNativeID==SNATIVEID(false) )				continue;

		SITEM *pITEM = GLItemMan::GetInstance().GetItem ( sITEM_NEW.sNativeID );
		if ( !pITEM )											return E_FAIL;

		/*dmk14 box selection*/
		if( pItem->sBox.m_bSelect && !pNetMsg->bSelect[i] )			continue;
		//	Note : ������ ����.
		//
		CTime cTIME = CTime::GetCurrentTime();
		sITEM_NEW.tBORNTIME = cTIME.GetTime();

		sITEM_NEW.wTurnNum = (WORD) dwAMOUNT;
		sITEM_NEW.cGenType = pInvenItem->sItemCustom.cGenType;
		sITEM_NEW.cChnID = (BYTE)GLGaeaServer::GetInstance().GetServerChannel();
		sITEM_NEW.cFieldID = (BYTE)GLGaeaServer::GetInstance().GetFieldSvrID();
		sITEM_NEW.lnGenNum = GLITEMLMT::GetInstance().RegItemGen ( sITEM_NEW.sNativeID, (EMITEMGEN)sITEM_NEW.cGenType );

		// ������ ����?���� �?���?���� ���?���� ( ���� )
		sITEM_NEW.cDAMAGE = (BYTE)pITEM->sBasicOp.wGradeAttack;
		sITEM_NEW.cDEFENSE = (BYTE)pITEM->sBasicOp.wGradeDefense;

		/*item color, Juver, 2018/01/08 */
		SITEM* pitem_data_check = GLItemMan::GetInstance().GetItem( sITEM_NEW.sNativeID );
		if ( pitem_data_check && pitem_data_check->sBasicOp.bItemColor )
		{
			sITEM_NEW.wColor1 = pitem_data_check->sBasicOp.wItemColor1;
			sITEM_NEW.wColor2 = pitem_data_check->sBasicOp.wItemColor2;
		}

		//	���� �?�?����.
		if( sITEM_NEW.GENERATE_RANDOM_OPT() )
		{
			GLITEMLMT::GetInstance().ReqRandomItem( sITEM_NEW );
		}

		//	Note : �?���?���� ��? ?.
		WORD wInsertPosX, wInsertPosY;
		BOOL bOk = m_cInventory.FindInsrtable ( pITEM->sBasicOp.wInvenSizeX, pITEM->sBasicOp.wInvenSizeY, wInsertPosX, wInsertPosY );
		if ( !bOk )		return S_OK;	//	�?�?���� �������� �?���?����.

		//	������ ������ �?? ����.
		m_cInventory.InsertItem ( sITEM_NEW, wInsertPosX, wInsertPosY );
		SINVENITEM *pInsertItem = m_cInventory.GetItem ( wInsertPosX, wInsertPosY );

		GLITEMLMT::GetInstance().ReqItemRoute ( pInsertItem->sItemCustom, ID_CHAR, 0, ID_CHAR, m_dwCharID, EMITEM_ROUTE_CHAR, pInsertItem->sItemCustom.wTurnNum );

		strTemp.Format( ",\303\313\321\312\344\315\340\267\347\301:[%02d_%02d], \250\323\271\307\271:%d, \312\331\247\312\330\264\265\350\315\241\315\247:%d", pITEM->sBasicOp.sNativeID.wMainID,pITEM->sBasicOp.sNativeID.wSubID,sITEM_NEW.wTurnNum,pITEM->sDrugOp.wPileNum);
		strName.Format ( "%d.csv",GetUserID() );
		CDebugSet::ToFileWithTime ( strName.GetString(),"%s", strTemp.GetString() );

		//	[�??���? �?���?�?�?
		GLMSG::SNETPC_INVEN_INSERT NetMsg_Inven;
		NetMsg_Inven.Data = *pInsertItem;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsg_Inven);

		/*activity system, Juver, 2017/11/03 */
		DoActivityTakeItem( sITEM_NEW.sNativeID, sITEM_NEW.wTurnNum );
	}

	//	���� ���� �?�?
	GLITEMLMT::GetInstance().ReqItemRoute ( pInvenItem->sItemCustom, ID_CHAR, m_dwCharID, ID_CHAR, 0, EMITEM_ROUTE_DELETE, pInvenItem->sItemCustom.wTurnNum );

	//	Note : ���� ������ ����.
	//
	m_cInventory.DeleteItem ( wPosX, wPosY );

	//	[�??���? �?? ������ ����.
	GLMSG::SNETPC_INVEN_DELETE NetMsg_Inven_Delete;
	NetMsg_Inven_Delete.wPosX = wPosX;
	NetMsg_Inven_Delete.wPosY = wPosY;
	GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsg_Inven_Delete);

	//	Note : ���?�?���������� ������.
	//
	NetMsgFB.emFB = EMREQ_BOXOPEN_FB_OK;
	GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgFB);

	return S_OK;
}
/* Gacha System, ufdev 7/10/24 */
HRESULT GLChar::MsgReqOpenGacha ( NET_MSG_GENERIC* nmg )
{
	if ( !IsValidBody() )	return E_FAIL;

	GLMSG::SNET_OPEN_GACHA *pNetMsg = (GLMSG::SNET_OPEN_GACHA *) nmg;

	GLMSG::SNET_INVEN_RANDOMBOXOPEN_FB NetMsgFB;
	
	SNATIVEID sItemID = GLCONST_CHAR::nidGachaItem;
	WORD wPosX = 0;
	WORD wPosY = 0;

	SINVENITEM* pInvenItem = m_cInventory.FindItem ( sItemID );
	if ( !pInvenItem )
	{
		NetMsgFB.emFB = EMINVEN_RANDOMBOXOPEN_FB_FAIL;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgFB);
		return E_FAIL;
	}

	wPosX = pInvenItem->wPosX;
	wPosY = pInvenItem->wPosY;

	SITEM* pItem = GLItemMan::GetInstance().GetItem ( pInvenItem->sItemCustom.sNativeID );
	if ( !pItem || pItem->sBasicOp.emItemType!=ITEM_GACHA_COUPON )
	{
		NetMsgFB.emFB = EMINVEN_RANDOMBOXOPEN_FB_FAIL;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgFB);
		return E_FAIL;
	}

	if ( !pItem->sRandomBox.VALID() )
	{
		NetMsgFB.emFB = EMINVEN_RANDOMBOXOPEN_FB_EMPTY;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgFB);
		return E_FAIL;
	}
	
	bool bPromisedItem = false;
	if ( m_wGachaPromisePoint == GLCONST_CHAR::wGachaMaxPoint )
			bPromisedItem = true;

	float fNowRate = seqrandom::getpercent();

	float fLOW = 0;
	ITEM::SRANDOMITEM sGENITEM;
	WORD nSelected = 0;
	sGENITEM.nidITEM = SNATIVEID(false);
	for ( DWORD i=0; i<pItem->sRandomBox.vecBOX.size(); ++i )
	{
		ITEM::SRANDOMITEM sITEM = pItem->sRandomBox.vecBOX[i];
		//promised item shits.
		if ( bPromisedItem && i == 0 )
		{
			sGENITEM = sITEM;
			nSelected = i;
			break;
		}
		if ( fLOW <= fNowRate && fNowRate < (fLOW+sITEM.fRATE) && i != 0 )//0 chance to get first item.
		{
			sGENITEM = sITEM;
			nSelected = i;
			break;
		}
		

		fLOW += sITEM.fRATE;
	}

	if ( sGENITEM.nidITEM == SNATIVEID(false) )
	{
		//	���� ������ ���� �?�?����.
		GLITEMLMT::GetInstance().ReqItemRoute ( pInvenItem->sItemCustom, ID_CHAR, m_dwCharID, ID_CHAR, 0, EMITEM_ROUTE_DELETE, pInvenItem->sItemCustom.wTurnNum );

		DoDrugInvenItem ( wPosX, wPosY );

		//	Note : �?���?����.
		NetMsgFB.emFB = EMINVEN_RANDOMBOXOPEN_FB_MISS;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgFB);
		return E_FAIL;
	}

	SITEM *pITEM_DATA = GLItemMan::GetInstance().GetItem ( sGENITEM.nidITEM );
	if ( !pITEM_DATA )
	{
		NetMsgFB.emFB = EMINVEN_RANDOMBOXOPEN_FB_BADITEM;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgFB);
		return E_FAIL;
	}

	//	Note : ������ �?�?
	//
	WORD wINSERTX(0), wINSERTY(0);
	BOOL bOK = m_cInventory.FindInsrtable ( pITEM_DATA->sBasicOp.wInvenSizeX, pITEM_DATA->sBasicOp.wInvenSizeY, wINSERTX, wINSERTY );
	if ( !bOK )
	{
		NetMsgFB.emFB = EMINVEN_RANDOMBOXOPEN_FB_NOINVEN;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgFB);
		return E_FAIL;
	}

	//	Note : ������ ����.
	//
	SITEMCUSTOM sITEM_NEW;
	sITEM_NEW.sNativeID = sGENITEM.nidITEM;

	CTime cTIME = CTime::GetCurrentTime();
	sITEM_NEW.tBORNTIME = cTIME.GetTime();

	sITEM_NEW.wTurnNum = pITEM_DATA->GETAPPLYNUM();
	sITEM_NEW.cGenType = pInvenItem->sItemCustom.cGenType;
	sITEM_NEW.cChnID = (BYTE)GLGaeaServer::GetInstance().GetServerChannel();
	sITEM_NEW.cFieldID = (BYTE)GLGaeaServer::GetInstance().GetFieldSvrID();
	sITEM_NEW.lnGenNum = GLITEMLMT::GetInstance().RegItemGen ( sITEM_NEW.sNativeID, (EMITEMGEN)sITEM_NEW.cGenType );

	// ������ ����?���� �?���?���� ���?���� ( ���� )
	sITEM_NEW.cDAMAGE = (BYTE)pITEM_DATA->sBasicOp.wGradeAttack;
	sITEM_NEW.cDEFENSE = (BYTE)pITEM_DATA->sBasicOp.wGradeDefense;

	/*item color, Juver, 2018/01/08 */
	SITEM* pitem_data_check = GLItemMan::GetInstance().GetItem( sITEM_NEW.sNativeID );
	if ( pitem_data_check && pitem_data_check->sBasicOp.bItemColor )
	{
		sITEM_NEW.wColor1 = pitem_data_check->sBasicOp.wItemColor1;
		sITEM_NEW.wColor2 = pitem_data_check->sBasicOp.wItemColor2;
	}

	//	���� �?�?����.
	if( sITEM_NEW.GENERATE_RANDOM_OPT() )
	{
		GLITEMLMT::GetInstance().ReqRandomItem( sITEM_NEW );
	}

	//	������ ������ �?? ����.
	m_cInventory.InsertItem ( sITEM_NEW, wINSERTX, wINSERTY );
	SINVENITEM *pInsertItem = m_cInventory.GetItem ( wINSERTX, wINSERTY );

	if (!pInsertItem) return E_FAIL;


	//	[�??���? �?���?�?�?
	GLMSG::SNETPC_INVEN_INSERT NetMsg_Inven;
	NetMsg_Inven.Data = *pInsertItem;
	GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsg_Inven);

	//	���� ������ ���� �?�?����.
	GLITEMLMT::GetInstance().ReqItemRoute ( pInvenItem->sItemCustom, ID_CHAR, m_dwCharID, ID_CHAR, 0, EMITEM_ROUTE_DELETE, pInvenItem->sItemCustom.wTurnNum );

	//	���� ������ ���� �?�?����.
	GLITEMLMT::GetInstance().ReqItemRoute ( pInsertItem->sItemCustom, ID_CHAR, 0, ID_CHAR, m_dwCharID, EMITEM_ROUTE_CHAR, pInsertItem->sItemCustom.wTurnNum );


	DoDrugInvenItem ( wPosX, wPosY );
	
	
	
	//promise item announce
	if ( bPromisedItem )
	{
		GLMSG::SNET_SERVER_GENERALCHAT NetMsg;
		CString strTEXT;
		strTEXT.Format ( "������ '%s' ��?������ Key Box ���?�?����?���?'%s' ?���?�? .", m_szName, pITEM_DATA->GetName() );
		NetMsg.SETTEXT ( strTEXT.GetString() );
		m_pGLGaeaServer->SENDTOAGENT (&NetMsg );
	}
	
	//rare item announcemnet
	if ( pITEM_DATA->sBasicOp.emLevel >= LEVEL_RARE && !bPromisedItem )//except promiseditem to avoid double announce
	{
		GLMSG::SNET_SERVER_GENERALCHAT NetMsg;
		CString strTEXT;
		strTEXT.Format ( "������ '%s' ��?������ Key Box ���?�?����?���?'%s'  ?���?�?", m_szName, pITEM_DATA->GetName() );
		NetMsg.SETTEXT ( strTEXT.GetString() );
		m_pGLGaeaServer->SENDTOAGENT (&NetMsg );
	}
	
	m_wGachaPromisePoint++;
	
	if ( m_wGachaPromisePoint > GLCONST_CHAR::wGachaMaxPoint )
		m_wGachaPromisePoint = 0;
	
	GLMSG::SNETPC_UPDATE_CHA_PROMISE_POINTS net_msg_client1;
	net_msg_client1.dwVal = m_wGachaPromisePoint;
	GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID, &net_msg_client1 );

	//	Note : ���?�?���������� ������.
	//
	NetMsgFB.emFB = EMINVEN_RANDOMBOXOPEN_FB_OK;
	NetMsgFB.nSelected = nSelected;
	GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgFB);

	return S_OK;
}
/* Gacha System, ufdev 7/10/24 end*/

HRESULT GLChar::MsgReqInvenRandomBoxOpen ( NET_MSG_GENERIC* nmg )
{
	if ( !IsValidBody() )	return E_FAIL;

	GLMSG::SNET_INVEN_RANDOMBOXOPEN *pNetMsg = (GLMSG::SNET_INVEN_RANDOMBOXOPEN *) nmg;

	GLMSG::SNET_INVEN_RANDOMBOXOPEN_FB NetMsgFB;



	WORD wPosX = pNetMsg->wPosX;
	WORD wPosY = pNetMsg->wPosY;

	SINVENITEM* pInvenItem = m_cInventory.FindPosItem ( wPosX, wPosY );
	if ( !pInvenItem )
	{
		NetMsgFB.emFB = EMINVEN_RANDOMBOXOPEN_FB_FAIL;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgFB);
		return E_FAIL;
	}

	wPosX = pInvenItem->wPosX;
	wPosY = pInvenItem->wPosY;

	SITEM* pItem = GLItemMan::GetInstance().GetItem ( pInvenItem->sItemCustom.sNativeID );
	if ( !pItem || pItem->sBasicOp.emItemType!=ITEM_RANDOMITEM )
	{
		NetMsgFB.emFB = EMINVEN_RANDOMBOXOPEN_FB_FAIL;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgFB);
		return E_FAIL;
	}

	/* A stacked random box always opens exactly one unit per request. */
	if ( pInvenItem->sItemCustom.wTurnNum == 0 )
	{
		NetMsgFB.emFB = EMINVEN_RANDOMBOXOPEN_FB_FAIL;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgFB);
		return E_FAIL;
	}

	if ( !pItem->sRandomBox.VALID() )
	{
		NetMsgFB.emFB = EMINVEN_RANDOMBOXOPEN_FB_EMPTY;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgFB);
		return E_FAIL;
	}

	float fNowRate = seqrandom::getpercent();

	/*9-29-23, Random Box Announcement - ufdev*/
	bool bNotify = false;

	float fLOW = 0;
	float fItemRate = 0;
	ITEM::SRANDOMITEM sGENITEM;
	sGENITEM.nidITEM = SNATIVEID(false);
	for ( DWORD i=0; i<pItem->sRandomBox.vecBOX.size(); ++i )
	{
		ITEM::SRANDOMITEM sITEM = pItem->sRandomBox.vecBOX[i];

		if ( fLOW <= fNowRate && fNowRate < (fLOW+sITEM.fRATE) )
		{
			sGENITEM = sITEM;

			fItemRate = sITEM.fRATE;

			break;
		}
		else if ( sITEM.nidITEM == sGENITEM.nidITEM )
		{
			fItemRate = sITEM.fRATE;

			break;
		}

		fLOW += sITEM.fRATE;
	}

	if ( sGENITEM.nidITEM == SNATIVEID(false) )
	{
		//	���� ������ ���� �?�?����.
		if ( pInvenItem->sItemCustom.wTurnNum > 0 )
			pInvenItem->sItemCustom.wTurnNum--;
		GLITEMLMT::GetInstance().ReqItemRoute ( pInvenItem->sItemCustom, ID_CHAR, m_dwCharID, ID_CHAR, 0, EMITEM_ROUTE_DELETE, 1 );

		if ( pInvenItem->sItemCustom.wTurnNum == 0 )
		{
			m_cInventory.DeleteItem ( wPosX, wPosY );

			GLMSG::SNETPC_INVEN_DELETE NetMsg_Inven_Delete;
			NetMsg_Inven_Delete.wPosX = wPosX;
			NetMsg_Inven_Delete.wPosY = wPosY;
			GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsg_Inven_Delete);
		}
		else
		{
			GLMSG::SNETPC_INVEN_DRUG_UPDATE NetMsg_Inven_Update;
			NetMsg_Inven_Update.wPosX = wPosX;
			NetMsg_Inven_Update.wPosY = wPosY;
			NetMsg_Inven_Update.wTurnNum = pInvenItem->sItemCustom.wTurnNum;
			GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsg_Inven_Update);
		}

		//	Note : �?���?����.
		NetMsgFB.emFB = EMINVEN_RANDOMBOXOPEN_FB_MISS;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgFB);
		return E_FAIL;
	}

	SITEM *pITEM_DATA = GLItemMan::GetInstance().GetItem ( sGENITEM.nidITEM );
	if ( !pITEM_DATA )
	{
		NetMsgFB.emFB = EMINVEN_RANDOMBOXOPEN_FB_BADITEM;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgFB);
		return E_FAIL;
	}

	//	Note : ������ �?�?
	//
	WORD wINSERTX(0), wINSERTY(0);
	BOOL bOK = m_cInventory.FindInsrtable ( pITEM_DATA->sBasicOp.wInvenSizeX, pITEM_DATA->sBasicOp.wInvenSizeY, wINSERTX, wINSERTY );
	if ( !bOK )
	{
		NetMsgFB.emFB = EMINVEN_RANDOMBOXOPEN_FB_NOINVEN;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgFB);
		return E_FAIL;
	}


	//baron
	if ( !bNotify )
	{
		if ( fItemRate > 0.0f && fItemRate < GLCONST_CHAR::fRandomBoxRate )
			bNotify = true;
	}

	//	Note : ������ ����.
	//
	SITEMCUSTOM sITEM_NEW;
	sITEM_NEW.sNativeID = sGENITEM.nidITEM;

	CTime cTIME = CTime::GetCurrentTime();
	sITEM_NEW.tBORNTIME = cTIME.GetTime();

	sITEM_NEW.wTurnNum = pITEM_DATA->GETAPPLYNUM();
	sITEM_NEW.cGenType = pInvenItem->sItemCustom.cGenType;
	sITEM_NEW.cChnID = (BYTE)GLGaeaServer::GetInstance().GetServerChannel();
	sITEM_NEW.cFieldID = (BYTE)GLGaeaServer::GetInstance().GetFieldSvrID();
	sITEM_NEW.lnGenNum = GLITEMLMT::GetInstance().RegItemGen ( sITEM_NEW.sNativeID, (EMITEMGEN)sITEM_NEW.cGenType );

	// ������ ����?���� �?���?���� ���?���� ( ���� )
	sITEM_NEW.cDAMAGE = (BYTE)pITEM_DATA->sBasicOp.wGradeAttack;
	sITEM_NEW.cDEFENSE = (BYTE)pITEM_DATA->sBasicOp.wGradeDefense;

	/*item color, Juver, 2018/01/08 */
	SITEM* pitem_data_check = GLItemMan::GetInstance().GetItem( sITEM_NEW.sNativeID );
	if ( pitem_data_check && pitem_data_check->sBasicOp.bItemColor )
	{
		sITEM_NEW.wColor1 = pitem_data_check->sBasicOp.wItemColor1;
		sITEM_NEW.wColor2 = pitem_data_check->sBasicOp.wItemColor2;
	}

	//	���� �?�?����.
	if( sITEM_NEW.GENERATE_RANDOM_OPT() )
	{
		GLITEMLMT::GetInstance().ReqRandomItem( sITEM_NEW );
	}

	//	������ ������ �?? ����.
	m_cInventory.InsertItem ( sITEM_NEW, wINSERTX, wINSERTY );
	SINVENITEM *pInsertItem = m_cInventory.GetItem ( wINSERTX, wINSERTY );

	if (!pInsertItem) return E_FAIL;

	CString strTemp;
	strTemp.Format( ",[%s][%s],\340\273\324\264\241\305\350\315\247\312\330\350\301 \303\313\321\312\241\305\350\315\247, [%02d_%02d]",m_szUID, m_szName, pItem->sBasicOp.sNativeID.wMainID,pItem->sBasicOp.sNativeID.wSubID);
	CString strName;
	strName.Format ( "%d.csv",GetUserID() );
	CDebugSet::ToFileWithTime ( strName.GetString(),"%s", strTemp.GetString() );

	strTemp.Format( ",\344\264\351\303\321\272\344\315\340\267\347\301\250\322\241\241\305\350\315\247\312\330\350\301, [%02d_%02d][x%d]", pITEM_DATA->sBasicOp.sNativeID.wMainID,pITEM_DATA->sBasicOp.sNativeID.wSubID,sITEM_NEW.wTurnNum,pITEM_DATA->sDrugOp.wPileNum);
	strName.Format ( "%d.csv",GetUserID() );
	CDebugSet::ToFileWithTime ( strName.GetString(),"%s", strTemp.GetString() );


	//	[�??���? �?���?�?�?
	GLMSG::SNETPC_INVEN_INSERT NetMsg_Inven;
	NetMsg_Inven.Data = *pInsertItem;
	GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsg_Inven);

	//	���� ������ ���� �?�?����.
	if ( pInvenItem->sItemCustom.wTurnNum > 0 )
		pInvenItem->sItemCustom.wTurnNum--;
	GLITEMLMT::GetInstance().ReqItemRoute ( pInvenItem->sItemCustom, ID_CHAR, m_dwCharID, ID_CHAR, 0, EMITEM_ROUTE_DELETE, 1 );

	//	���� ������ ���� �?�?����.
	GLITEMLMT::GetInstance().ReqItemRoute ( pInsertItem->sItemCustom, ID_CHAR, 0, ID_CHAR, m_dwCharID, EMITEM_ROUTE_CHAR, pInsertItem->sItemCustom.wTurnNum );

	//	Note : ���� ������ ����.
	//
	if ( pInvenItem->sItemCustom.wTurnNum == 0 )
	{
		m_cInventory.DeleteItem ( wPosX, wPosY );

		GLMSG::SNETPC_INVEN_DELETE NetMsg_Inven_Delete;
		NetMsg_Inven_Delete.wPosX = wPosX;
		NetMsg_Inven_Delete.wPosY = wPosY;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsg_Inven_Delete);
	}
	else
	{
		GLMSG::SNETPC_INVEN_DRUG_UPDATE NetMsg_Inven_Update;
		NetMsg_Inven_Update.wPosX = wPosX;
		NetMsg_Inven_Update.wPosY = wPosY;
		NetMsg_Inven_Update.wTurnNum = pInvenItem->sItemCustom.wTurnNum;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsg_Inven_Update);
	}

	//	Note : ���?�?���������� ������.
	//
	NetMsgFB.emFB = EMINVEN_RANDOMBOXOPEN_FB_OK;
	GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgFB);


	//baron
	if ( bNotify )
	{
		GLMSG::SNETPC_RANDOMBOX_OPEN_ANNOUNCEMENT NetMsgNotify;
		NetMsgNotify.sRandomBoxID = pItem->sBasicOp.sNativeID;
		NetMsgNotify.sRandomBoxItemID = pITEM_DATA->sBasicOp.sNativeID;
		NetMsgNotify.fItemRate = fItemRate;
		StringCchCopy ( NetMsgNotify.szName, CHAR_SZNAME, m_szName );	
		GLGaeaServer::GetInstance().SENDTOAGENT(&NetMsgNotify);
	}

	return S_OK;
}

HRESULT GLChar::MsgReqInvenDisJunction ( NET_MSG_GENERIC* nmg )
{
	if ( !IsValidBody() )	return E_FAIL;

	GLMSG::SNET_INVEN_DISJUNCTION *pNetMsg = (GLMSG::SNET_INVEN_DISJUNCTION *) nmg;

	GLMSG::SNET_INVEN_DISJUNCTION_FB NetMsgFB;

	WORD wPosX = pNetMsg->wPosX;
	WORD wPosY = pNetMsg->wPosY;

	SINVENITEM* pInvenItem = m_cInventory.FindPosItem ( wPosX, wPosY );
	if ( !pInvenItem )
	{
		NetMsgFB.emFB = EMINVEN_DISJUNCTION_FB_FAIL;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgFB);
		return E_FAIL;
	}

	wPosX = pInvenItem->wPosX;
	wPosY = pInvenItem->wPosY;

	SITEM* pHold = GET_SLOT_ITEMDATA ( SLOT_HOLD );
	if ( !pHold )
	{
		NetMsgFB.emFB = EMINVEN_DISJUNCTION_FB_FAIL;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgFB);
		return S_FALSE;
	}

	if ( CheckCoolTime( pHold->sBasicOp.sNativeID ) ) return E_FAIL;

	if ( pHold->sBasicOp.emItemType!=ITEM_DISJUNCTION )
	{
		NetMsgFB.emFB = EMINVEN_DISJUNCTION_FB_FAIL;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgFB);
		return S_FALSE;
	}

	SITEM* pItem = GLItemMan::GetInstance().GetItem ( pInvenItem->sItemCustom.sNativeID );

	if( pItem && pItem->sBasicOp.emItemType == ITEM_WRAPPER_BOX ){
		NetMsgFB.emFB = EMINVEN_DISJUNCTION_FB_NONEED;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgFB);
		return S_FALSE;
	}

	const bool bSeparatingStatOverlay = pItem &&
		(pItem->sBasicOp.emItemType==ITEM_SUIT || pItem->sBasicOp.emItemType==ITEM_VEHICLE) &&
		pInvenItem->sItemCustom.GetStatOverlayID()!=SNATIVEID(false);
	if ( pInvenItem->sItemCustom.nidDISGUISE==SNATIVEID(false) && !bSeparatingStatOverlay )
	{
		NetMsgFB.emFB = EMINVEN_DISJUNCTION_FB_NONEED;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgFB);
		return S_FALSE;
	}

	SITEMCUSTOM sITEM_NEW;
	sITEM_NEW.sNativeID = bSeparatingStatOverlay ?
		pInvenItem->sItemCustom.GetStatOverlayID() :
		pInvenItem->sItemCustom.nidDISGUISE;
	if ( sITEM_NEW.sNativeID==SNATIVEID(false) )
	{
		NetMsgFB.emFB = EMINVEN_DISJUNCTION_FB_BADITEM;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgFB);
		return E_FAIL;
	}

	SITEM *pONE = GLItemMan::GetInstance().GetItem ( sITEM_NEW.sNativeID );
	if ( !pONE )
	{
		NetMsgFB.emFB = EMINVEN_DISJUNCTION_FB_BADITEM;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgFB);
		return E_FAIL;
	}

	CTime cTIME = CTime::GetCurrentTime();

	if ( !bSeparatingStatOverlay &&
		 pInvenItem->sItemCustom.tDISGUISE!=0 && pONE->sDrugOp.tTIME_LMT!= 0 )
	{
		cTIME = CTime(pInvenItem->sItemCustom.tDISGUISE);

		CTimeSpan tLMT(pONE->sDrugOp.tTIME_LMT);
		cTIME -= tLMT;
	}

	//	Note : ������ ����.
	//
	sITEM_NEW.tBORNTIME = cTIME.GetTime();

	sITEM_NEW.wTurnNum = 1;
	sITEM_NEW.cGenType = EMGEN_BILLING;
	sITEM_NEW.cChnID = (BYTE)GLGaeaServer::GetInstance().GetServerChannel();
	sITEM_NEW.cFieldID = (BYTE)GLGaeaServer::GetInstance().GetFieldSvrID();
	sITEM_NEW.lnGenNum = GLITEMLMT::GetInstance().RegItemGen ( sITEM_NEW.sNativeID, (EMITEMGEN)sITEM_NEW.cGenType );

	/*item color, Juver, 2018/01/08 */
	if ( bSeparatingStatOverlay )
	{
		sITEM_NEW.wColor1 = pONE->sBasicOp.bItemColor ? pONE->sBasicOp.wItemColor1 : ITEMCOLOR_WHITE;
		sITEM_NEW.wColor2 = pONE->sBasicOp.bItemColor ? pONE->sBasicOp.wItemColor2 : ITEMCOLOR_WHITE;
	}
	else
	{
		sITEM_NEW.wColor1 = pInvenItem->sItemCustom.wColor1;
		sITEM_NEW.wColor2 = pInvenItem->sItemCustom.wColor2;
	}

	//	Note : hold ������ �?���?�?���?
	WORD wInsertPosX, wInsertPosY;
	BOOL bOk = m_cInventory.FindInsrtable ( pONE->sBasicOp.wInvenSizeX, pONE->sBasicOp.wInvenSizeY, wInsertPosX, wInsertPosY );
	if ( !bOk )
	{
		NetMsgFB.emFB = EMINVEN_DISJUNCTION_FB_NOINVEN;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgFB);
		return E_FAIL;	//	�?�?���� �������� �?���?����.
	}

	//	����?�?������ �?? ����.
	m_cInventory.InsertItem ( sITEM_NEW, wInsertPosX, wInsertPosY );
	SINVENITEM *pINSERT_ITEM = m_cInventory.GetItem ( wInsertPosX, wInsertPosY );

	//	[�??���? �?���?�?�?
	GLMSG::SNETPC_INVEN_INSERT NetMsg_Inven;
	NetMsg_Inven.Data = *pINSERT_ITEM;
	GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsg_Inven);

	//	Note : ������ ��?�� ��.
	//
	if ( bSeparatingStatOverlay )
	{
		pInvenItem->sItemCustom.SetStatOverlayID ( SNATIVEID(false) );
	}
	else
	{
		pInvenItem->sItemCustom.tDISGUISE = 0;
		pInvenItem->sItemCustom.nidDISGUISE = SNATIVEID(false);
	}

	/* Keep the main item's colors when only the stat layer is separated. */
	if ( !bSeparatingStatOverlay )
	{
		/*item color, Juver, 2018/01/08 */
		SITEM* pitem_data_check = GLItemMan::GetInstance().GetItem( pInvenItem->sItemCustom.sNativeID );
		if ( pitem_data_check && pitem_data_check->sBasicOp.bItemColor )
		{
			pInvenItem->sItemCustom.wColor1 = pitem_data_check->sBasicOp.wItemColor1;
			pInvenItem->sItemCustom.wColor2 = pitem_data_check->sBasicOp.wItemColor2;
		}
		else
		{
			pInvenItem->sItemCustom.wColor1 = ITEMCOLOR_WHITE;
			pInvenItem->sItemCustom.wColor2 = ITEMCOLOR_WHITE;
		}
	}

	GLMSG::SNET_INVEN_ITEM_UPDATE NetItemUpdate;
	NetItemUpdate.wPosX = pNetMsg->wPosX;
	NetItemUpdate.wPosY = pNetMsg->wPosY;
	NetItemUpdate.sItemCustom = pInvenItem->sItemCustom;
	GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetItemUpdate);

	//	Note : �?���?�?���?�?�?
	GLITEMLMT::GetInstance().ReqItemRoute ( pINSERT_ITEM->sItemCustom, ID_CHAR, 0, ID_CHAR, m_dwCharID, EMITEM_ROUTE_CHAR, pINSERT_ITEM->sItemCustom.wTurnNum );

	//	Note : �?�?���� �������� ��?�?�?���� �?�?����.
	//
	GLITEMLMT::GetInstance().ReqItemConversion ( pInvenItem->sItemCustom, ID_CHAR, m_dwCharID );

	//	Note : ������ �?�?
	//
	DoDrugSlotItem ( SLOT_HOLD );

	NetMsgFB.emFB = EMINVEN_DISJUNCTION_FB_OK;
	GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgFB);

	return S_OK;
}


// *****************************************************
// Desc: �?�? ����
// *****************************************************
HRESULT GLChar::MsgReqInvenDisguise ( NET_MSG_GENERIC* nmg )
{
	if ( !IsValidBody() )	return E_FAIL;

	GLMSG::SNET_INVEN_DISGUISE *pNetMsg = (GLMSG::SNET_INVEN_DISGUISE *) nmg;

	GLMSG::SNET_INVEN_DISGUISE_FB NetMsgFB;

	WORD wPosX = pNetMsg->wPosX;
	WORD wPosY = pNetMsg->wPosY;

	// ��?�� �?��? ���� �?�?
	SINVENITEM* pInvenItem = m_cInventory.FindPosItem ( wPosX, wPosY );
	if ( !pInvenItem )
	{
		NetMsgFB.emFB = EMREQ_DISGUISE_FB_NOITEM;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgFB);
		return E_FAIL;
	}

	wPosX = pInvenItem->wPosX;
	wPosY = pInvenItem->wPosY;

	// ��?�� ���������� �?�?
	SITEM* pItem = GLItemMan::GetInstance().GetItem ( pInvenItem->sItemCustom.sNativeID );
	if ( !pItem )
	{
		NetMsgFB.emFB = EMREQ_DISGUISE_FB_NOITEM;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgFB);
		return E_FAIL;
	}

	// �?�?���?�?�?�������� ��?���� �?�?
	const SITEMCUSTOM& sITEM_HOLD = GET_SLOT_ITEM(SLOT_HOLD);
	if ( sITEM_HOLD.sNativeID==SNATIVEID(false) )
	{
		NetMsgFB.emFB = EMREQ_DISGUISE_FB_NOITEM;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgFB);
		return S_FALSE;
	}

	// �?���?�������� ���� ���� ����
	SITEM* pHold = GET_SLOT_ITEMDATA ( SLOT_HOLD );
	if ( !pHold )
	{
		NetMsgFB.emFB = EMREQ_DISGUISE_FB_NOITEM;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgFB);
		return S_FALSE;
	}

	// �?���?�������� �?�?���� �?�?
	const bool bStatOverlay = (pHold->sBasicOp.dwFlags&ITEM_FLAG_EX_4)!=NULL;
	if ( !pHold->sBasicOp.IsDISGUISE() && !bStatOverlay )
	{
		NetMsgFB.emFB = EMREQ_DISGUISE_FB_NODISGUISE;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgFB);
		return S_FALSE;
	}

	// �?��? �������� ������������ �?�?
	if ( pItem->sBasicOp.IsDISGUISE() )
	{
		NetMsgFB.emFB = EMREQ_DISGUISE_FB_FAIL;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgFB);
		return S_FALSE;
	}

	// ���� ?���� ���� �?�?
	const bool bVehicleStatOverlay = bStatOverlay &&
		pItem->sBasicOp.emItemType == ITEM_VEHICLE;
	if ( !bVehicleStatOverlay &&
		 ( pHold->sBasicOp.dwReqCharClass & pItem->sBasicOp.dwReqCharClass ) == NULL )
	{
		NetMsgFB.emFB = EMREQ_DISGUISE_FB_DEFSUIT;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgFB);
		return S_FALSE;
	}

	// ���������?�?�?
	if ( bStatOverlay )
	{
		const EMITEM_TYPE emOverlayType = pHold->sBasicOp.emItemType;
		const EMITEM_TYPE emTargetType = pItem->sBasicOp.emItemType;
		if ( (emOverlayType != ITEM_SUIT && emOverlayType != ITEM_VEHICLE) ||
			 (emTargetType != ITEM_SUIT && emTargetType != ITEM_VEHICLE) ||
			 (emTargetType == ITEM_SUIT && emOverlayType != ITEM_SUIT) )
		{
			NetMsgFB.emFB = EMREQ_DISGUISE_FB_NOTSUIT;
			GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgFB);
			return S_FALSE;
		}
	}
	else if ( pHold->sBasicOp.emItemType != ITEM_SUIT ||
			  pItem->sBasicOp.emItemType != ITEM_SUIT )
	{
		NetMsgFB.emFB = EMREQ_DISGUISE_FB_NOTSUIT;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgFB);
		return S_FALSE;
	}

	// ���� ������ �������� �?�?
	if ( pItem->sBasicOp.emItemType == ITEM_SUIT &&
		 pHold->sSuitOp.emSuit != pItem->sSuitOp.emSuit )
	{
		NetMsgFB.emFB = EMREQ_DISGUISE_FB_DEFSUIT;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgFB);
		return S_FALSE;
	}

	if ( bStatOverlay && pItem->sBasicOp.emItemType == ITEM_VEHICLE &&
		 pHold->sBasicOp.emItemType == ITEM_VEHICLE &&
		 pHold->sVehicle.emVehicleType != pItem->sVehicle.emVehicleType )
	{
		NetMsgFB.emFB = EMREQ_DISGUISE_FB_DEFSUIT;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgFB);
		return S_FALSE;
	}

	// �?��?�� ������ �?�?�� ������ �?���?�?�?
	if ( (bStatOverlay && pInvenItem->sItemCustom.GetStatOverlayID()!=SNATIVEID(false)) ||
		 (!bStatOverlay && pInvenItem->sItemCustom.nidDISGUISE!=SNATIVEID(false)) )
	{
		NetMsgFB.emFB = EMREQ_DISGUISE_FB_ALREADY;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgFB);
		return S_FALSE;
	}

	//	Note : ���� �?�����?���?
	//
	if ( !bStatOverlay && pHold->sDrugOp.tTIME_LMT != 0 )
	{
		__time64_t &tTIME = pInvenItem->sItemCustom.tDISGUISE;

		CTime tCurTime = sITEM_HOLD.tBORNTIME;
		CTime tSeedTime(tTIME);
		CTimeSpan tLMT (pHold->sDrugOp.tTIME_LMT);
		tLMT += CTimeSpan(0,0,0,0);

		//	Note : �� ����.
		tSeedTime = tCurTime + tLMT;

		tTIME = tSeedTime.GetTime();
	}

	//	Note : �?���?��? ����.
	//
	if ( !bStatOverlay )
		pInvenItem->sItemCustom.nidDISGUISE = pHold->sBasicOp.sNativeID;
	else
		pInvenItem->sItemCustom.SetStatOverlayID ( pHold->sBasicOp.sNativeID );

	/*item color, Juver, 2018/01/10 */
	if ( !bStatOverlay )
	{
		pInvenItem->sItemCustom.wColor1 = sITEM_HOLD.wColor1;
		pInvenItem->sItemCustom.wColor2 = sITEM_HOLD.wColor2;
	}

	GLMSG::SNET_INVEN_ITEM_UPDATE NetItemUpdate;
	NetItemUpdate.wPosX = pNetMsg->wPosX;
	NetItemUpdate.wPosY = pNetMsg->wPosY;
	NetItemUpdate.sItemCustom = pInvenItem->sItemCustom;
	GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetItemUpdate);

	//	Note : �?�?���� �������� �?���?��?���� ��?�?�?�� �?�?����.
	//
	GLITEMLMT::GetInstance().ReqItemConversion ( pInvenItem->sItemCustom, ID_CHAR, m_dwCharID );

	//	Note :�������� ���� ���� ���?���?
	//
	GLITEMLMT::GetInstance().ReqItemRoute ( GET_HOLD_ITEM(), ID_CHAR, m_dwCharID, ID_CHAR, 0, EMITEM_ROUTE_DELETE, GET_HOLD_ITEM().wTurnNum );

	//	Note : �?���?������ ����.
	//
	RELEASE_SLOT_ITEM ( SLOT_HOLD );

	//	[�??���? SLOT�� �?���?������ ����.
	GLMSG::SNETPC_PUTON_RELEASE NetMsg_PutOn_Release(SLOT_HOLD);
	GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsg_PutOn_Release);

	//	Note : �?���?��?���� ��? ���� �?�?
	//
	NetMsgFB.emFB = EMREQ_DISGUISE_FB_OK;
	GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgFB);

	return S_OK;
}

HRESULT GLChar::MsgReqInvenCleanser ( NET_MSG_GENERIC* nmg )
{
	if ( !IsValidBody() )	return E_FAIL;

	GLMSG::SNET_INVEN_CLEANSER *pNetMsg = (GLMSG::SNET_INVEN_CLEANSER *) nmg;

	GLMSG::SNET_INVEN_CLEANSER_FB NetMsgFB;

	WORD wPosX = pNetMsg->wPosX;
	WORD wPosY = pNetMsg->wPosY;

	SINVENITEM* pInvenItem = m_cInventory.FindPosItem ( wPosX, wPosY );
	if ( !pInvenItem )
	{
		NetMsgFB.emFB = EMREQ_CLEANSER_FB_NOITEM;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgFB);
		return E_FAIL;
	}	

	wPosX = pInvenItem->wPosX;
	wPosY = pInvenItem->wPosY;

	SITEM* pItem = GLItemMan::GetInstance().GetItem ( pInvenItem->sItemCustom.sNativeID );
	if ( !pItem )
	{
		NetMsgFB.emFB = EMREQ_CLEANSER_FB_NOITEM;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgFB);
		return E_FAIL;
	}

	SITEM* pHold = GET_SLOT_ITEMDATA ( SLOT_HOLD );
	if ( !pHold )
	{
		NetMsgFB.emFB = EMREQ_CLEANSER_FB_NOITEM;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgFB);
		return S_FALSE;
	}

	if ( CheckCoolTime( pHold->sBasicOp.sNativeID ) ) return E_FAIL;

	if ( pInvenItem->sItemCustom.nidDISGUISE==SNATIVEID(false) &&
		 ((pItem->sBasicOp.emItemType!=ITEM_SUIT && pItem->sBasicOp.emItemType!=ITEM_VEHICLE) ||
		  pInvenItem->sItemCustom.GetStatOverlayID()==SNATIVEID(false)) )
	{
		NetMsgFB.emFB = EMREQ_CLEANSER_FB_NONEED;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgFB);
		return S_FALSE;
	}

	if ( pHold->sBasicOp.emItemType!=ITEM_CLEANSER )
	{
		NetMsgFB.emFB = EMREQ_CLEANSER_FB_NONEED;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgFB);
		return S_FALSE;	
	}

	//	Note : ������ ��?�� ��.
	//
	const bool bRemovingStatOverlay =
		(pItem->sBasicOp.emItemType==ITEM_SUIT || pItem->sBasicOp.emItemType==ITEM_VEHICLE) &&
		pInvenItem->sItemCustom.GetStatOverlayID()!=SNATIVEID(false);
	if ( bRemovingStatOverlay )
	{
		pInvenItem->sItemCustom.SetStatOverlayID ( SNATIVEID(false) );
	}
	else
	{
		pInvenItem->sItemCustom.tDISGUISE = 0;
		pInvenItem->sItemCustom.nidDISGUISE = SNATIVEID(false);
	}

	/* Keep costume colors when only the stat layer is removed. */
	if ( !bRemovingStatOverlay )
	{
	/*item color, Juver, 2018/01/08 */
	SITEM* pitem_data_check = GLItemMan::GetInstance().GetItem( pInvenItem->sItemCustom.sNativeID );
	if ( pitem_data_check && pitem_data_check->sBasicOp.bItemColor )
	{
		pInvenItem->sItemCustom.wColor1 = pitem_data_check->sBasicOp.wItemColor1;
		pInvenItem->sItemCustom.wColor2 = pitem_data_check->sBasicOp.wItemColor2;
	}
	else
	{
		pInvenItem->sItemCustom.wColor1 = ITEMCOLOR_WHITE;
		pInvenItem->sItemCustom.wColor2 = ITEMCOLOR_WHITE;
	}
	}

	GLMSG::SNET_INVEN_ITEM_UPDATE NetItemUpdate;
	NetItemUpdate.wPosX = pNetMsg->wPosX;
	NetItemUpdate.wPosY = pNetMsg->wPosY;
	NetItemUpdate.sItemCustom = pInvenItem->sItemCustom;
	GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetItemUpdate);

	//	Note : �?�?���� �������� ��?�?�?���� �?�?����.
	//
	GLITEMLMT::GetInstance().ReqItemConversion ( pInvenItem->sItemCustom, ID_CHAR, m_dwCharID );

	//	Note : ������ �?�?
	//
	DoDrugSlotItem ( SLOT_HOLD );

	//	Note : �?���?��? ���� ��? ���� �?�?
	//
	NetMsgFB.emFB = EMREQ_CLEANSER_FB_OK;
	GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgFB);

	return S_OK;
}

HRESULT GLChar::MsgReqMoneyToField ( NET_MSG_GENERIC* nmg )
{
	GLMSG::SNETPC_REQ_MONEY_TO_FIELD *pNetMsg = (GLMSG::SNETPC_REQ_MONEY_TO_FIELD *)nmg;

	if ( !GLCONST_CHAR::bMONEY_DROP2FIELD )	return S_FALSE;
	if ( pNetMsg->lnMoney < 0 )				return S_FALSE;
	if ( m_lnMoney < pNetMsg->lnMoney )		return S_FALSE;

	D3DXVECTOR3 vCollisionPos;
	BOOL bCollision = m_pLandMan->IsCollisionNavi
	(
		pNetMsg->vPos + D3DXVECTOR3(0,+5,0),
		pNetMsg->vPos + D3DXVECTOR3(0,-5,0),
		vCollisionPos
	);

	if ( !bCollision )			return S_FALSE;

	//	Note : ������ �?�?���� �?���?����.
	CheckMoneyUpdate( m_lnMoney, pNetMsg->lnMoney, FALSE, "Drop Money." );
	m_bMoneyUpdate = TRUE;

	m_lnMoney -= pNetMsg->lnMoney;

	//	Note : �?�?�?�?
	//
	if ( pNetMsg->lnMoney > EMMONEY_LOG )
	{
		GLITEMLMT::GetInstance().ReqMoneyExc ( ID_CHAR, m_dwCharID, ID_CHAR, 0, pNetMsg->lnMoney, EMITEM_ROUTE_GROUND );
		GLITEMLMT::GetInstance().ReqMoneyExc ( ID_CHAR, m_dwCharID, ID_CHAR, 0, m_lnMoney, EMITEM_ROUTE_CHAR );
	}

#if defined(_RELEASED) || defined(TW_PARAM) || defined(TH_PARAM) || defined(HK_PARAM) // ***Tracing Log print
	if ( m_bTracingUser )
	{
		NET_LOG_UPDATE_TRACINGCHAR TracingMsg;
		TracingMsg.nUserNum  = GetUserID();
		StringCchCopy( TracingMsg.szAccount, USR_ID_LENGTH+1, m_szUID );

		CString strTemp;
		strTemp.Format( "DropMoney!!, [%s][%s], Drop Amount:[%I64d], Have Money:[%I64d]",
			m_szUID, m_szName,  pNetMsg->lnMoney, m_lnMoney );

		StringCchCopy( TracingMsg.szLogMsg, TRACING_LOG_SIZE, strTemp.GetString() );

		m_pGLGaeaServer->SENDTOAGENT( m_dwClientID, &TracingMsg );
	}
#endif

	//	Note : �??�?����?����.
	m_pLandMan->DropMoney ( vCollisionPos, pNetMsg->lnMoney, FALSE );

	//	Note : ?���?�?�� �� �?�?��?�� �?���?
	GLMSG::SNETPC_UPDATE_MONEY NetMsg;
	NetMsg.lnMoney = m_lnMoney;
	GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsg);
	
	return S_OK;
}

// *****************************************************
// Desc: ������ ���? ���?�?
// *****************************************************
HRESULT GLChar::MsgReqInvenGrinding ( NET_MSG_GENERIC* nmg )
{
	GLMSG::SNET_INVEN_GRINDING *pNetMsg = (GLMSG::SNET_INVEN_GRINDING *)nmg;

	if ( !VALID_HOLD_ITEM() )							return S_FALSE;

	SITEMCUSTOM& sHOLDITEM = m_PutOnItems[SLOT_HOLD];
	SITEM* pHold = GLItemMan::GetInstance().GetItem ( sHOLDITEM.sNativeID );
	if ( !pHold )										return E_FAIL;

	if ( pHold->sBasicOp.emItemType != ITEM_GRINDING )			return S_FALSE;

	if ( CheckCoolTime( pHold->sBasicOp.sNativeID ) ) return E_FAIL;

	SINVENITEM* pInvenItem = m_cInventory.GetItem ( pNetMsg->wPosX, pNetMsg->wPosY );
	if ( !pInvenItem )									return E_FAIL;

	SITEM* pItem = GLItemMan::GetInstance().GetItem ( pInvenItem->sItemCustom.sNativeID );
	if ( !pItem )										return S_FALSE;

	if ( pItem->sSuitOp.gdDamage == GLPADATA(0,0) )
	{
		if ( pHold->sGrindingOp.emCLASS != EMGRINDING_CLASS_CLOTH )	return S_FALSE;
	}
	else
	{
		if ( pHold->sGrindingOp.emCLASS != EMGRINDING_CLASS_ARM )	return S_FALSE;
	}

	BOOL bGrinding = pItem->sBasicOp.emItemType==ITEM_SUIT && pItem->sSuitOp.wReModelNum>0;
	if ( !bGrinding )									return E_FAIL;

	if ( pHold->sGrindingOp.emTYPE == EMGRINDING_DAMAGE || pHold->sGrindingOp.emTYPE == EMGRINDING_DEFENSE )
	{
		if ( pInvenItem->sItemCustom.GETGRADE(pHold->sGrindingOp.emTYPE)>=GLCONST_CHAR::wGRADE_MAX )
		{
			return S_FALSE;
		}
	}
	else
	{
		if ( pInvenItem->sItemCustom.GETGRADE(pHold->sGrindingOp.emTYPE)>=GLCONST_CHAR::wGRADE_MAX_REGI )
		{
			return S_FALSE;
		}
	}
	
	//	Note : ������ ���? ���� �������� ���� ���� �?���?
	//
	
	BYTE cGrade = 0;

	cGrade = pInvenItem->sItemCustom.GETGRADE(pHold->sGrindingOp.emTYPE);

	if ( cGrade >= GRADE_HIGH && pHold->sGrindingOp.emLEVEL != EMGRINDING_LEVEL_TOP )
	{
		return E_FAIL;
	}
	else if ( cGrade >=GRADE_NORMAL && pHold->sGrindingOp.emLEVEL < EMGRINDING_LEVEL_HIGH )
	{
		return E_FAIL;
	}

	// �?���?��?���?���? �?�?�?�?���������� ����
	if ( cGrade >= GRADE_HIGH && pItem->sGrindingOp.emLEVEL != EMGRINDING_LEVEL_TOP )
	{
		return S_FALSE;
	}


	//	Note : ������ ���� ?��
	WORD wGradeNum = 1;	
	
	if ( cGrade >= GRADE_HIGH )
	{
		wGradeNum = GLCONST_CHAR::wUSE_GRADE_NUM[cGrade-GRADE_HIGH];

		if ( wGradeNum > sHOLDITEM.wTurnNum )
		{
			return E_FAIL;
		}

	}

	//	Note : ���� �������� ���?GRADE_NORMAL ���?�?�?���� �?���?
	//
	//if ( pInvenItem->sItemCustom.GETGRADE(pHold->sGrindingOp.emTYPE)<GRADE_NORMAL && pHold->sGrindingOp.bHIGH )
	//{
	//	return E_FAIL;
	//}

	//	Note : ���� ����.
	//
	bool bRESET(false), bTERMINATE(false);
	bool bAntiResetUsed(false);
	EMSLOT emAntiResetSlot = SLOT_TSIZE;
	SITEM* pAntiResetUsedItem = NULL;

	// Find the protection item in any equipped slot. Its Suit Type in
	// EditorItem controls which slot accepts it.
	for ( int i = 0; i < SLOT_NSIZE_S_2; ++i )
	{
		EMSLOT emSlot = (EMSLOT)i;
		SITEM* pAntiReset = GET_SLOT_ITEMDATA(emSlot);
		if ( pAntiReset && pAntiReset->sBasicOp.emItemType == ITEM_ANTI_RESET )
		{
			if ( !IsCoolTime(pAntiReset->sBasicOp.sNativeID) )
			{
				emAntiResetSlot = emSlot;
				pAntiResetUsedItem = pAntiReset;
				break;
			}
		}
	}
	EMANTIDISAPPEAR emANTIDISAPPEAR(EMANTIDISAPPEAR_OFF);

	// �?��?�?�??�?bANTIDISAPPEAR�� 1�� �����?�?�������� �?�?���� �����?�?
	SITEM* pITEM = GET_SLOT_ITEMDATA(SLOT_NECK);
	if ( pITEM && pITEM->sBasicOp.emItemType == ITEM_ANTI_DISAPPEAR )
	{
		if ( !IsCoolTime( pITEM->sBasicOp.sNativeID ) )	emANTIDISAPPEAR = EMANTIDISAPPEAR_ON;
	}

	SITEMCUSTOM auditAntiDisappear=m_PutOnItems[SLOT_NECK];
    SITEMCUSTOM auditAntiReset;
    if(emAntiResetSlot!=SLOT_TSIZE) auditAntiReset=m_PutOnItems[emAntiResetSlot];
    BOOL bSucceeded = DOGRINDING ( pInvenItem->sItemCustom, pHold, bRESET, bTERMINATE,
		emANTIDISAPPEAR, emAntiResetSlot != SLOT_TSIZE, bAntiResetUsed );

	CString strTemp;
	if ( bSucceeded )
	{
		strTemp.Format( ",[%s][%s], \xB5\xD5\xBA\xC7\xA1\xCA\xD3\xE0\xC3\xE7\xA8 %s [%02d_%02d] [+%d] -> [+%d], using %s [%02d_%02d]",m_szUID, m_szName, pItem->GetName(), pItem->sBasicOp.sNativeID.wMainID,pItem->sBasicOp.sNativeID.wSubID, cGrade, pInvenItem->sItemCustom.GETGRADE(pHold->sGrindingOp.emTYPE),
			pHold->GetName(), pHold->sBasicOp.sNativeID.wMainID,pHold->sBasicOp.sNativeID.wSubID );
	}
	else
	{
		strTemp.Format( ",[%s][%s], \xB5\xD5\xBA\xC7\xA1\xC5\xE9\xC1\xE0\xCB\xC5\xC7 %s [%02d_%02d] [+%d] -> [+%d], using %s [%02d_%02d]",m_szUID, m_szName, pItem->GetName(), pItem->sBasicOp.sNativeID.wMainID,pItem->sBasicOp.sNativeID.wSubID, cGrade, pInvenItem->sItemCustom.GETGRADE(pHold->sGrindingOp.emTYPE),
			pHold->GetName(), pHold->sBasicOp.sNativeID.wMainID,pHold->sBasicOp.sNativeID.wSubID );
	}

	CString strName;
	strName.Format ( "%d.csv",GetUserID() );
	CDebugSet::ToFileWithTime ( strName.GetString(),"%s", strTemp.GetString() );


	//	Note : �?�� ������ �?
	//
	DoDrugSlotItem(SLOT_HOLD, wGradeNum);

	//	Note :	�?�� �?���?�?
	//			bANTIDISAPPEAR�� false�� �?��?�?���?���?
	if( emANTIDISAPPEAR == EMANTIDISAPPEAR_USE )
	{
		DoDrugSlotItem(SLOT_NECK);
	}
    if ( bAntiResetUsed && pAntiResetUsedItem )
{
    CString strAntiResetText;
    GLMSG::SNET_SERVER_GENERALCHAT NetMsgAntiReset;

    strAntiResetText.Format(
        "#INTEXT:GRINDING_ANTI_RESET_ANNOUNCE#%s\t%s\t%s",
        m_szName,
        pItem->GetName(),
        pAntiResetUsedItem->GetName()
    );

    NetMsgAntiReset.SETTEXT(strAntiResetText.GetString());
    NetMsgAntiReset.bNotify = true;
    NetMsgAntiReset.iColor = 9;

    GLGaeaServer::GetInstance().SENDTOALLCLIENT(
        &NetMsgAntiReset
    );
}

if ( bAntiResetUsed && emAntiResetSlot != SLOT_TSIZE )
{
    DoDrugSlotItem(emAntiResetSlot);
}
AuditEvent("\xA8\xD3\xB9\xC7\xB9\xA2\xCD\xA7\xBB\xE9\xCD\xA7\xA1\xD1\xB9\xCB\xC5\xD1\xA7\xB5\xD5\xBA\xC7\xA1","antiDisappearItem:%u,%u before:%u after:%u antiResetItem:%u,%u before:%u after:%u",auditAntiDisappear.sNativeID.wMainID,auditAntiDisappear.sNativeID.wSubID,auditAntiDisappear.wTurnNum,m_PutOnItems[SLOT_NECK].wTurnNum,auditAntiReset.sNativeID.wMainID,auditAntiReset.sNativeID.wSubID,auditAntiReset.wTurnNum,emAntiResetSlot!=SLOT_TSIZE?m_PutOnItems[emAntiResetSlot].wTurnNum:0);

	//	Note : �?�?���?
	//
	GLITEMLMT::GetInstance().ReqItemConversion ( pInvenItem->sItemCustom, ID_CHAR, m_dwCharID );

	

	if ( pHold->sGrindingOp.emTYPE == EMGRINDING_DAMAGE || pHold->sGrindingOp.emTYPE == EMGRINDING_DEFENSE )
	{
		if ( bSucceeded && cGrade >= 5 )
		{
			BYTE cNewGrade = cGrade+1;
			CString strTextGen;
			GLMSG::SNET_SERVER_GENERALCHAT NetMsgGen;
			strTextGen.Format( "#INTEXT:GRINDING_UPGRADE_ANNOUNCE#%s\t%s\t%d\t%s", m_szName, pItem->GetName(), (int)cNewGrade, pHold->GetName() );
			NetMsgGen.SETTEXT ( strTextGen.GetString() );
			NetMsgGen.bNotify = true;
			NetMsgGen.iColor = 9; // GREEN_WOW
			GLGaeaServer::GetInstance().SENDTOALLCLIENT( &NetMsgGen );
			strTextGen = "";

		}
	}

	//	Note : ���� ���� ���� ��?.
	//
	AuditEvent("\xBC\xC5\xB5\xD5\xBA\xC7\xA1\xE1\xC5\xD0\xA2\xCD\xA7\xBB\xE9\xCD\xA7\xA1\xD1\xB9","item:%u,%u gen:%I64d gradeBefore:%u gradeAfter:%u success:%d reset:%d destroy:%d antiDisappearState:%d antiResetUsed:%d",pInvenItem->sItemCustom.sNativeID.wMainID,pInvenItem->sItemCustom.sNativeID.wSubID,pInvenItem->sItemCustom.lnGenNum,(unsigned)cGrade,(unsigned)pInvenItem->sItemCustom.GETGRADE(pHold->sGrindingOp.emTYPE),bSucceeded,bRESET,bTERMINATE,(int)emANTIDISAPPEAR,bAntiResetUsed);
    GLMSG::SNET_INVEN_GRINDING_FB NetMsgFB;
	NetMsgFB.bRESET = bRESET;
	NetMsgFB.bTERMINATE = bTERMINATE;
	NetMsgFB.bAntiResetUsed = bAntiResetUsed;
	NetMsgFB.emANTIDISAPPEAR = emANTIDISAPPEAR;
	NetMsgFB.emGrindFB = bSucceeded ? EMGRINDING_SUCCEED : EMGRINDING_FAIL;
	GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgFB);

	//	Note : �������� �?���??���?�?�� �?�?
	//
	if ( !bTERMINATE )
	{
		GLMSG::SNET_INVEN_ITEM_UPDATE NetItemUpdate;
		NetItemUpdate.wPosX = pNetMsg->wPosX;
		NetItemUpdate.wPosY = pNetMsg->wPosY;
		NetItemUpdate.sItemCustom = pInvenItem->sItemCustom;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetItemUpdate);
	}
	else
	{
		// ���� �?�?�� �?���?������ �?�?�� �?��?�?�����?�?
		if ( pInvenItem->sItemCustom.nidDISGUISE!=SNATIVEID(false) )
		{
			GLITEMLMT & glItemmt = GLITEMLMT::GetInstance();			
			GLItemMan & glItemMan = GLItemMan::GetInstance();

			SITEM *pONE = glItemMan.GetItem ( pInvenItem->sItemCustom.nidDISGUISE );
			if ( !pONE )		return E_FAIL;

			SITEMCUSTOM sITEM_NEW;
			sITEM_NEW.sNativeID = pInvenItem->sItemCustom.nidDISGUISE;
			CTime cTIME = CTime::GetCurrentTime();
			if ( pInvenItem->sItemCustom.tDISGUISE!=0 && pONE->sDrugOp.tTIME_LMT!= 0 )
			{
				cTIME = CTime(pInvenItem->sItemCustom.tDISGUISE);

				CTimeSpan tLMT(pONE->sDrugOp.tTIME_LMT);
				cTIME -= tLMT;
			}

			//	Note : ������ ����.
			//
			sITEM_NEW.tBORNTIME = cTIME.GetTime();
			sITEM_NEW.wTurnNum = 1;
			sITEM_NEW.cGenType = EMGEN_BILLING;
			sITEM_NEW.cChnID = (BYTE)m_pGLGaeaServer->GetServerChannel();
			sITEM_NEW.cFieldID = (BYTE)m_pGLGaeaServer->GetFieldSvrID();
			sITEM_NEW.lnGenNum = glItemmt.RegItemGen ( sITEM_NEW.sNativeID, (EMITEMGEN)sITEM_NEW.cGenType );

			/*item color, Juver, 2018/01/08 */
			sITEM_NEW.wColor1 = pInvenItem->sItemCustom.wColor1;
			sITEM_NEW.wColor2 = pInvenItem->sItemCustom.wColor2;

			//	Note : hold ������ �?���?�?���?
			WORD wInsertPosX, wInsertPosY;
			BOOL bOk = m_cInventory.FindInsrtable ( pONE->sBasicOp.wInvenSizeX, pONE->sBasicOp.wInvenSizeY, wInsertPosX, wInsertPosY );
			if ( !bOk )
			{
				// ������ �?�����?�??���?�?�?������.
				CItemDrop cDropItem;
				cDropItem.sItemCustom = sITEM_NEW;
				m_pLandMan->DropItem ( m_vPos, &(cDropItem.sItemCustom), EMGROUP_ONE, m_dwGaeaID );

				//	Note : �?���?�?���?�?�?
				glItemmt.ReqItemRoute ( sITEM_NEW, ID_CHAR, m_dwCharID, ID_CHAR, 0, EMITEM_ROUTE_GROUND, sITEM_NEW.wTurnNum );
			}else{
				//	����?�?������ �?? ����.
				m_cInventory.InsertItem ( sITEM_NEW, wInsertPosX, wInsertPosY );
				SINVENITEM *pINSERT_ITEM = m_cInventory.GetItem ( wInsertPosX, wInsertPosY );

				//	[�??���? �?���?�?�?
				GLMSG::SNETPC_INVEN_INSERT NetMsg_Inven;
				NetMsg_Inven.Data = *pINSERT_ITEM;
				GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsg_Inven);
			}			
		}

		CString strTemp;
		strTemp.Format( ",[%s][%s], Upgrading Item %s [%02d_%02d] Terminated/Vanished, using %s [%02d_%02d]",m_szUID, m_szName, pItem->GetName(), pItem->sBasicOp.sNativeID.wMainID,pItem->sBasicOp.sNativeID.wSubID,
			pHold->GetName(), pHold->sBasicOp.sNativeID.wMainID,pHold->sBasicOp.sNativeID.wSubID );

		CString strName;
		strName.Format ( "%d.csv",GetUserID() );
		CDebugSet::ToFileWithTime ( strName.GetString(),"%s", strTemp.GetString() );


		//	Note :�������� ���� ���� ���?���?
		//
		GLITEMLMT::GetInstance().ReqItemRoute ( pInvenItem->sItemCustom, ID_CHAR, m_dwCharID, ID_CHAR, 0, EMITEM_ROUTE_DELETE, pInvenItem->sItemCustom.wTurnNum );

		//	[�??���? �?? ������ ����.
		GLMSG::SNETPC_INVEN_DELETE NetMsg_Inven_Delete;
		NetMsg_Inven_Delete.wPosX = pNetMsg->wPosX;
		NetMsg_Inven_Delete.wPosY = pNetMsg->wPosY;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsg_Inven_Delete);

		//	������ ����.
		m_cInventory.DeleteItem ( pNetMsg->wPosX, pNetMsg->wPosY );
	}

	return S_OK;
}

HRESULT GLChar::MsgReqInvenResetSkSt ( NET_MSG_GENERIC* nmg )
{
	GLMSG::SNET_INVEN_RESET_SKST *pNetMsg = (GLMSG::SNET_INVEN_RESET_SKST *)nmg;

	GLMSG::SNET_INVEN_RESET_SKST_FB	MsgFB;

	SINVENITEM* pINVENITEM = m_cInventory.GetItem ( pNetMsg->wPosX, pNetMsg->wPosY );
	if ( !pINVENITEM )
	{
		MsgFB.emFB = EMREQ_RESET_SKST_FB_NOITEM;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&MsgFB);
		return E_FAIL;
	}

	if ( CheckCoolTime( pINVENITEM->sItemCustom.sNativeID ) )	return E_FAIL;



	SITEM *pITEM = GLItemMan::GetInstance().GetItem ( pINVENITEM->sItemCustom.sNativeID );
	if ( pITEM->sBasicOp.emItemType!=ITEM_SKP_STAT_RESET )
	{
		MsgFB.emFB = EMREQ_RESET_SKST_FB_NOITEM;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&MsgFB);
		return E_FAIL;
	}

	// ���� ���� ?��
	if ( !SIMPLE_CHECK_ITEM( pITEM->sBasicOp.sNativeID ) )
	{		
		MsgFB.emFB = EMREQ_RESET_SKST_FB_FAIL;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&MsgFB);		
		return E_FAIL;
	}

	enum
	{
		EMGRADE				= 31,
		EMMARBLE_MID		= 104,

		EMGRADE_MIN			= 4,
	};

	WORD wNUM(0);
	WORD wGRADE[EMGRADE];
	memset(wGRADE,0,sizeof(WORD)*EMGRADE);

	SKILL_MAP_ITER pos = m_ExpSkills.begin();
	SKILL_MAP_ITER end = m_ExpSkills.end();
	for ( ; pos!=end; ++pos )
	{
		SNATIVEID sNID ( (*pos).first );

		PGLSKILL pSKILL = GLSkillMan::GetInstance().GetData ( sNID );
		if ( !pSKILL )									continue;
		if ( EMGRADE_MIN > pSKILL->m_sBASIC.dwGRADE )	continue;

		wGRADE[pSKILL->m_sBASIC.dwGRADE] += 1;
		++wNUM;
	}

	BOOL bINSERT(TRUE);
	GLInventory cInven;
	cInven.Assign ( m_cInventory );
	for ( int i=EMGRADE_MIN; i<EMGRADE; ++i )
	for ( int j=0; j<wGRADE[i]; ++j )
	{
		SITEM *pITEM_SKILL = GLItemMan::GetInstance().GetItem ( pINVENITEM->sItemCustom.sNativeID );
		if ( !pITEM_SKILL )		continue;

		SITEMCUSTOM sITEM_NEW;
		sITEM_NEW.sNativeID = SNATIVEID(EMMARBLE_MID,i);

		//	�������� ���??�� ?��. ( �?�?�� ���?x ��, �?�?��? 1 )
		sITEM_NEW.wTurnNum = pITEM_SKILL->GETAPPLYNUM();

		BOOL bOK = cInven.InsertItem ( sITEM_NEW );
		if ( !bOK )
		{
			bINSERT = FALSE;
			break;
		}
	}

	if ( !bINSERT && !RANPARAM::bLearnSkillNoScroll )
	{
		MsgFB.wITEM_NUM = wNUM;
		MsgFB.emFB = EMREQ_RESET_SKST_FB_NOINVEN;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&MsgFB);
		return E_FAIL;
	}

	if( !RANPARAM::bLearnSkillNoScroll )
	{
		for ( int i=EMGRADE_MIN; i<EMGRADE; ++i )
		for ( int j=0; j<wGRADE[i]; ++j )
		{
			SITEM *pITEM_SKILL = GLItemMan::GetInstance().GetItem ( pINVENITEM->sItemCustom.sNativeID );
			if ( !pITEM_SKILL )		continue;

			SITEMCUSTOM sITEM_NEW;
			CTime cTIME = CTime::GetCurrentTime();

			//	������ �?�?
			sITEM_NEW.sNativeID = SNATIVEID(EMMARBLE_MID,i);
			sITEM_NEW.tBORNTIME = cTIME.GetTime();

			//	�������� ���??�� ?��. ( �?�?�� ���?x ��, �?�?��? 1 )
			sITEM_NEW.wTurnNum = pITEM_SKILL->GETAPPLYNUM();

			//	�?���?���� ���?
			sITEM_NEW.cGenType = EMGEN_INIT;
			sITEM_NEW.cChnID = (BYTE)GLGaeaServer::GetInstance().GetServerChannel();
			sITEM_NEW.cFieldID = (BYTE)GLGaeaServer::GetInstance().GetFieldSvrID();
			sITEM_NEW.lnGenNum = GLITEMLMT::GetInstance().RegItemGen ( sITEM_NEW.sNativeID, EMGEN_INIT );

			BOOL bOK;
			WORD wPosX(0), wPosY(0);
			bOK = m_cInventory.FindInsrtable ( pITEM_SKILL->sBasicOp.wInvenSizeX, pITEM_SKILL->sBasicOp.wInvenSizeY, wPosX, wPosY );
			if ( !bOK )		continue;

			bOK = m_cInventory.InsertItem ( sITEM_NEW, wPosX, wPosY );
			if ( !bOK )		continue;

			SINVENITEM *pInvenItem = m_cInventory.GetItem ( wPosX, wPosY );
			if (!pInvenItem) continue;

			//	������ ?�� �?�?����.
			GLITEMLMT::GetInstance().ReqItemRoute ( sITEM_NEW, ID_CHAR, 0, ID_CHAR, m_dwCharID, EMITEM_ROUTE_CHAR, sITEM_NEW.wTurnNum );

			//	[�??���? �?���?�?�?
			GLMSG::SNETPC_INVEN_INSERT NetMsg_Inven;
			NetMsg_Inven.Data = *pInvenItem;
			GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsg_Inven);
		}
	}

	//	Note : ��?, ���� ����.
	//
	RESET_STATS_SKILL ( pITEM->sDrugOp.wCureVolume );

	//	[�??���? �?�?������ �?��?.
	DoDrugInvenItem ( pNetMsg->wPosX, pNetMsg->wPosY );

	//	Note : ���� �?���?����.
	//
	MsgFB.emFB = EMREQ_RESET_SKST_FB_OK;
	MsgFB.wITEM_NUM = wNUM;
	MsgFB.wSTATS_POINT = pITEM->sDrugOp.wCureVolume;
	GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&MsgFB);

	return S_OK;
}


HRESULT GLChar::MsgReqCharCard ( NET_MSG_GENERIC* nmg )
{
	GLMSG::SNET_INVEN_CHARCARD *pNetMsg = (GLMSG::SNET_INVEN_CHARCARD *)nmg;

	GLMSG::SNET_INVEN_CHARCARD_FB	MsgFB;

	SINVENITEM* pINVENITEM = m_cInventory.GetItem ( pNetMsg->wPosX, pNetMsg->wPosY );
	if ( !pINVENITEM )
	{
		MsgFB.emFB = EMREQ_CHARCARD_FB_NOITEM;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&MsgFB);
		return E_FAIL;
	}

	if ( CheckCoolTime( pINVENITEM->sItemCustom.sNativeID ) )	return E_FAIL;

	SITEM *pITEM = GLItemMan::GetInstance().GetItem ( pINVENITEM->sItemCustom.sNativeID );
	if ( pITEM->sBasicOp.emItemType!=ITEM_CHARACTER_CARD )
	{
		MsgFB.emFB = EMREQ_CHARCARD_FB_NOITEM;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&MsgFB);
		return E_FAIL;
	}

	//	Note : �?���?���� ���� ����.
	//
	if ( GLGaeaServer::GetInstance().GetDBMan() )
	{
		CItemChaCreateNumIncrease *pDbAction = new CItemChaCreateNumIncrease ( m_dwUserID );
		GLGaeaServer::GetInstance().GetDBMan()->AddJob ( pDbAction );
	}

	//	[�??���? �?�?������ �?��?.
	DoDrugInvenItem ( pNetMsg->wPosX, pNetMsg->wPosY );

	//	Note : �?���� �?�?
	MsgFB.emFB = EMREQ_CHARCARD_FB_OK;
	GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&MsgFB);

	return S_OK;
}

/* Ep Card, A.a Dev 7/21/2022 */
HRESULT GLChar::MsgReqEPCard ( NET_MSG_GENERIC* nmg )
{
	GLMSG::SNET_INVEN_EP_CARD *pNetMsg = (GLMSG::SNET_INVEN_EP_CARD *)nmg;

	GLMSG::SNET_INVEN_EP_CARD_FB	MsgFB;

	SINVENITEM* pINVENITEM = m_cInventory.GetItem ( pNetMsg->wPosX, pNetMsg->wPosY );
	if ( !pINVENITEM )
	{
		MsgFB.emFB = EMREQ_EP_CARD_FB_NOITEM;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&MsgFB);
		return E_FAIL;
	}

	if ( CheckCoolTime( pINVENITEM->sItemCustom.sNativeID ) )	return E_FAIL;

	SITEM *pITEM = GLItemMan::GetInstance().GetItem ( pINVENITEM->sItemCustom.sNativeID );
	if ( pITEM->sBasicOp.emItemType!=ITEM_EP_CARD )
	{
		MsgFB.emFB = EMREQ_EP_CARD_FB_NOITEM;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&MsgFB);
		return E_FAIL;
	}

	DWORD dwPointPrice = pITEM->sBasicOp.dwSellPrice;

	//	Note : ?????? ???? ???? ????.
	//
	if ( GLGaeaServer::GetInstance().GetDBMan() )
	{
		CItemChaAddUserPoint *pDbAction = new CItemChaAddUserPoint ( m_dwUserID, dwPointPrice );
		GLGaeaServer::GetInstance().GetDBMan()->AddJob ( pDbAction );
	}
	//CDebugSet::ToFileWithTime( "����??��?����.txt", "[%d]%s used ep card [%s].", m_dwCharID, m_szName, pITEM->GetName() );

	//	[????????] ???? ?????? ????????.
	DoDrugInvenItem ( pNetMsg->wPosX, pNetMsg->wPosY );

	//	Note : ???? ???? ????.
	MsgFB.emFB = EMREQ_EP_CARD_FB_OK;
	GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&MsgFB);

	return S_OK;
}
HRESULT GLChar::MsgReqStorageCard ( NET_MSG_GENERIC* nmg )
{
	GLMSG::SNET_INVEN_STORAGECARD *pNetMsg = (GLMSG::SNET_INVEN_STORAGECARD *)nmg;

	GLMSG::SNET_INVEN_STORAGECARD_FB	MsgFB;

	SINVENITEM* pINVENITEM = m_cInventory.GetItem ( pNetMsg->wPosX, pNetMsg->wPosY );
	if ( !pINVENITEM )
	{
		MsgFB.emFB = EMREQ_STORAGECARD_FB_NOITEM;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&MsgFB);
		return E_FAIL;
	}

	if ( CheckCoolTime( pINVENITEM->sItemCustom.sNativeID ) )	return E_FAIL;

	SITEM *pITEM = GLItemMan::GetInstance().GetItem ( pINVENITEM->sItemCustom.sNativeID );
	if ( pITEM->sBasicOp.emItemType!=ITEM_STORAGE_CARD )
	{
		MsgFB.emFB = EMREQ_STORAGECARD_FB_NOITEM;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&MsgFB);
		return E_FAIL;
	}

	if ( pNetMsg->wSTORAGE < EMSTORAGE_CHANNEL_SPAN || pNetMsg->wSTORAGE>=(EMSTORAGE_CHANNEL_SPAN+EMSTORAGE_CHANNEL_SPAN_SIZE) )
	{
		MsgFB.emFB = EMREQ_STORAGECARD_FB_INVNUM;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&MsgFB);
		return E_FAIL;
	}

	//	Note : ? ���� �� ����.
	//
	int nINDEX = pNetMsg->wSTORAGE-EMSTORAGE_CHANNEL_SPAN;
	__time64_t &tTIME = m_tSTORAGE[nINDEX];

	CTime tCurTime = CTime::GetCurrentTime();
	CTime tSeedTime(tTIME);
	CTimeSpan tLMT (pITEM->sDrugOp.tTIME_LMT);
	CTimeSpan tADD(0,1,30,0);

	//	Note : ���� �?�? ���� �???�? ������ �?��?���?���?
	if ( tTIME == 0 || tSeedTime < tCurTime )
	{
		tSeedTime = tCurTime + tLMT + tADD;
	}
	//	Note : �����?? ���� ������ ������.
	else
	{
		tSeedTime = tSeedTime + tLMT + tADD;
	}

	//	Note : ���� ������, ���?�������� ����.
	tTIME = tSeedTime.GetTime();	//	m_tSTORAGE[nINDEX] = time;
	m_bSTORAGE[nINDEX] = true;

	//	Note : DB�� ���?�� ������ ����.
	//
	if ( GLGaeaServer::GetInstance().GetDBMan() )
	{
		CSetChaStorageDate *pDbAction = new CSetChaStorageDate ( m_dwUserID, nINDEX+EMSTORAGE_CHANNEL_SPAN, tTIME );
		GLGaeaServer::GetInstance().GetDBMan()->AddJob ( pDbAction );
	}

	//	[�??���? �?�?������ �?��?.
	DoDrugInvenItem ( pNetMsg->wPosX, pNetMsg->wPosY );

	//	Note : �?���?�?�?
	CTimeSpan tDX = tSeedTime - tCurTime;
	MsgFB.emFB = EMREQ_STORAGECARD_FB_OK;
	MsgFB.tSTORAGE_LIMIT = tSeedTime.GetTime();
	MsgFB.tSPAN = tDX.GetTimeSpan();
	MsgFB.wSTORAGE = pNetMsg->wSTORAGE;
	GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&MsgFB);

	return S_OK;
}

HRESULT GLChar::MsgReqInvenLine ( NET_MSG_GENERIC* nmg )
{
	GLMSG::SNET_INVEN_INVENLINE *pNetMsg = (GLMSG::SNET_INVEN_INVENLINE *)nmg;

	GLMSG::SNET_INVEN_INVENLINE_FB MsgFB;

	SINVENITEM* pINVENITEM = m_cInventory.GetItem ( pNetMsg->wPosX, pNetMsg->wPosY );
	if ( !pINVENITEM )
	{
		MsgFB.emFB = EMREQ_INVENLINE_FB_NOITEM;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&MsgFB);
		return E_FAIL;
	}

	if ( CheckCoolTime( pINVENITEM->sItemCustom.sNativeID ) )	return E_FAIL;

	SITEM *pITEM = GLItemMan::GetInstance().GetItem ( pINVENITEM->sItemCustom.sNativeID );
	if ( pITEM->sBasicOp.emItemType!=ITEM_INVEN_CARD )
	{
		MsgFB.emFB = EMREQ_INVENLINE_FB_NOITEM;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&MsgFB);
		return E_FAIL;
	}

	if ( m_wINVENLINE >= (EM_INVEN_TOTAL_SIZE_Y - EM_INVEN_DEF_SIZE_Y ) )
	{
		MsgFB.emFB = EMREQ_INVENLINE_FB_MAXLINE;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&MsgFB);
		return E_FAIL;
	}

	//	Note : �?�?���� ����.
	//
	m_wINVENLINE += 1;

	//	Note : ���� ?��?�� �?�?���� ����.
	//
	m_cInventory.SetAddLine ( GetOnINVENLINE(), true );

	//	Note : DB�� ����.
	//
	if ( GLGaeaServer::GetInstance().GetDBMan() )
	{
		CSetChaInvenNum *pDbAction = new CSetChaInvenNum ( m_dwCharID, m_wINVENLINE );
		GLGaeaServer::GetInstance().GetDBMan()->AddJob ( pDbAction );
	}

	//	[�??���? �?�?������ �?��?.
	DoDrugInvenItem ( pNetMsg->wPosX, pNetMsg->wPosY );

	//	Note : �?���?�?�?
	MsgFB.emFB = EMREQ_INVENLINE_FB_OK;
	MsgFB.wINVENLINE = m_wINVENLINE;
	GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&MsgFB);

	return S_OK;
}

// *****************************************************
// Desc: ���� ���?�?�?�� ���?( ?�? �?��? )
// *****************************************************
HRESULT GLChar::MsgReqInvenRemodelOpen ( NET_MSG_GENERIC* nmg )
{
	GLMSG::SNET_INVEN_REMODELOPEN *pNetMsg = (GLMSG::SNET_INVEN_REMODELOPEN *)nmg;

	GLMSG::SNET_INVEN_REMODELOPEN_FB MsgFB;

	SINVENITEM* pINVENITEM = m_cInventory.GetItem ( pNetMsg->wPosX, pNetMsg->wPosY );
	if ( !pINVENITEM )
	{
		MsgFB.emFB = EMREQ_REMODELOPEN_FB_NOITEM;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&MsgFB);
		return E_FAIL;
	}

	SITEM *pITEM = GLItemMan::GetInstance().GetItem ( pINVENITEM->sItemCustom.sNativeID );
	if ( pITEM->sBasicOp.emItemType!=ITEM_REMODEL )
	{
		MsgFB.emFB = EMREQ_REMODELOPEN_FB_NOITEM;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&MsgFB);
		return E_FAIL;
	}

	m_ItemRemodelPosX = pNetMsg->wPosX;
	m_ItemRemodelPosY = pNetMsg->wPosY;

	/*dmk14 reform*/
	m_sItemRemodel = pINVENITEM->sItemCustom.sNativeID;

	MsgFB.emFB = EMREQ_REMODELOPEN_FB_OK;
	
	m_bUseRebuildCard = true;

	GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&MsgFB);

	return S_OK;
}


HRESULT GLChar::MsgReqInvenGarbageOpen ( NET_MSG_GENERIC* nmg )
{
	GLMSG::SNET_INVEN_GARBAGEOPEN *pNetMsg = (GLMSG::SNET_INVEN_GARBAGEOPEN *)nmg;

	GLMSG::SNET_INVEN_GARBAGEOPEN_FB MsgFB;

	SINVENITEM* pINVENITEM = m_cInventory.GetItem ( pNetMsg->wPosX, pNetMsg->wPosY );
	if ( !pINVENITEM )
	{
		MsgFB.emFB = EMREQ_GARBAGEOPEN_FB_NOITEM;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&MsgFB);
		return E_FAIL;
	}

	SITEM *pITEM = GLItemMan::GetInstance().GetItem ( pINVENITEM->sItemCustom.sNativeID );
	if ( pITEM->sBasicOp.emItemType!=ITEM_GARBAGE_CARD )
	{
		MsgFB.emFB = EMREQ_GARBAGEOPEN_FB_NOITEM;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&MsgFB);
		return E_FAIL;
	}

	m_ItemGarbagePosX = pNetMsg->wPosX;
	m_ItemGarbagePosY = pNetMsg->wPosY;

	MsgFB.emFB = EMREQ_GARBAGEOPEN_FB_OK;

	GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&MsgFB);

	return S_OK;
}

// *****************************************************
// Desc: ���?? �?�?�� ���?( ?�? �?��? )
// *****************************************************
HRESULT GLChar::MsgReqInvenStorageOpen ( NET_MSG_GENERIC* nmg )
{
	// ?����?�? ������?�?
	if ( m_bUsedStorageCard ) return E_FAIL;

	GLMSG::SNET_INVEN_STORAGEOPEN *pNetMsg = (GLMSG::SNET_INVEN_STORAGEOPEN *)nmg;

	GLMSG::SNET_INVEN_STORAGEOPEN_FB MsgFB;

	SINVENITEM* pINVENITEM = m_cInventory.GetItem ( pNetMsg->wPosX, pNetMsg->wPosY );
	if ( !pINVENITEM )
	{
		MsgFB.emFB = EMREQ_STORAGEOPEN_FB_NOITEM;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&MsgFB);
		return E_FAIL;
	}

	if ( CheckCoolTime( pINVENITEM->sItemCustom.sNativeID ) )	return E_FAIL;

	SITEM *pITEM = GLItemMan::GetInstance().GetItem ( pINVENITEM->sItemCustom.sNativeID );
	if ( pITEM->sBasicOp.emItemType!=ITEM_STORAGE_CONNECT )
	{
		MsgFB.emFB = EMREQ_STORAGEOPEN_FB_NOITEM;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&MsgFB);
		return E_FAIL;
	}

	//	[�??���? �?�?������ �?��?.
	DoDrugInvenItem ( pNetMsg->wPosX, pNetMsg->wPosY );

	MsgFB.emFB = EMREQ_STORAGEOPEN_FB_OK;
	MsgFB.wPosX = pNetMsg->wPosX;
	MsgFB.wPosY = pNetMsg->wPosY;

	GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&MsgFB);

	// ?����?�� ��?��
	m_bUsedStorageCard = true;

	return S_OK;
}

// *****************************************************
// Desc: ���?? ���?�?�?
// *****************************************************
HRESULT GLChar::MsgReqInvenStorageClose ( NET_MSG_GENERIC* nmg )
{
	// ?����?�� ��?��
	m_bUsedStorageCard = false;

	return S_OK;
}

HRESULT GLChar::MsgReqInvenPremiumSet ( NET_MSG_GENERIC* nmg )
{
	GLMSG::SNET_INVEN_PREMIUMSET *pNetMsg = (GLMSG::SNET_INVEN_PREMIUMSET *)nmg;

	GLMSG::SNET_INVEN_PREMIUMSET_FB MsgFB;

	SINVENITEM* pINVENITEM = m_cInventory.FindPosItem ( pNetMsg->wPosX, pNetMsg->wPosY );
	if ( !pINVENITEM )
	{
		MsgFB.emFB = EMREQ_PREMIUMSET_FB_NOITEM;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&MsgFB);
		return E_FAIL;
	}

	if ( CheckCoolTime( pINVENITEM->sItemCustom.sNativeID ) )	return E_FAIL;

	SITEM *pITEM = GLItemMan::GetInstance().GetItem ( pINVENITEM->sItemCustom.sNativeID );
	if ( !pITEM || pITEM->sBasicOp.emItemType!=ITEM_PREMIUMSET )
	{
		MsgFB.emFB = EMREQ_PREMIUMSET_FB_NOITEM;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&MsgFB);
		return E_FAIL;
	}

	//	Note : �?���?���� ���� ����.
	//
	GLInventory cInvenTemp;
	cInvenTemp.SetAddLine ( m_cInventory.GETAddLine(), true );
	cInvenTemp.Assign ( m_cInventory );
	WORD rewardPosX[ITEM::SBOX::ITEM_SIZE], rewardPosY[ITEM::SBOX::ITEM_SIZE];
	const BYTE boxGenType = pINVENITEM->sItemCustom.cGenType;
	const WORD boxPosX = pINVENITEM->wPosX, boxPosY = pINVENITEM->wPosY;

	for ( int i=0; i<ITEM::SBOX::ITEM_SIZE; ++i )
	{
		SITEMCUSTOM sCUSTOM;
		sCUSTOM.sNativeID = pITEM->sBox.sITEMS[i].nidITEM;
		if ( sCUSTOM.sNativeID==SNATIVEID(false) )				continue;

		SITEM *pONE = GLItemMan::GetInstance().GetItem ( sCUSTOM.sNativeID );
		const DWORD amount = pITEM->sBox.sITEMS[i].dwAMOUNT;
		if ( !pONE || amount == 0 || amount > 65535 )
		{
			MsgFB.emFB = EMREQ_PREMIUMSET_FB_NOITEM;
			GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&MsgFB);
			return E_FAIL;
		}

		// Reserve every reward position before consuming or granting anything.
		BOOL bOK = cInvenTemp.FindInsrtable(pONE->sBasicOp.wInvenSizeX,pONE->sBasicOp.wInvenSizeY,
			rewardPosX[i],rewardPosY[i]);
		if ( bOK ) bOK = cInvenTemp.InsertItem(sCUSTOM,rewardPosX[i],rewardPosY[i]);
		if ( !bOK )
		{
			//	Note : �?���?������ ���� ������ �??�?
			//
			MsgFB.emFB = EMREQ_PREMIUMSET_FB_NOTINVEN;
			GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&MsgFB);
			return E_FAIL;
		}
	}

	// Never grant rewards/premium when the source box could not be consumed.
	if ( !DoDrugInvenItem(boxPosX,boxPosY) )
	{
		MsgFB.emFB = EMREQ_PREMIUMSET_FB_NOITEM;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&MsgFB);
		return E_FAIL;
	}

	//	Note : ���??�?�?�?�������� �����? �?��.
	//
	for ( int i=0; i<ITEM::SBOX::ITEM_SIZE; ++i )
	{
		SITEMCUSTOM sITEM_NEW;
		sITEM_NEW.sNativeID = pITEM->sBox.sITEMS[i].nidITEM;
		DWORD dwAMOUNT = pITEM->sBox.sITEMS[i].dwAMOUNT;
		if ( sITEM_NEW.sNativeID==SNATIVEID(false) )				continue;

		SITEM *pONE = GLItemMan::GetInstance().GetItem ( sITEM_NEW.sNativeID );
		if ( !pONE )											return E_FAIL;

		//	Note : ������ ����.
		//
		CTime cTIME = CTime::GetCurrentTime();
		sITEM_NEW.tBORNTIME = cTIME.GetTime();

		sITEM_NEW.wTurnNum = (WORD) dwAMOUNT;
		sITEM_NEW.cGenType = boxGenType;
		sITEM_NEW.cChnID = (BYTE)GLGaeaServer::GetInstance().GetServerChannel();
		sITEM_NEW.cFieldID = (BYTE)GLGaeaServer::GetInstance().GetFieldSvrID();
		sITEM_NEW.lnGenNum = GLITEMLMT::GetInstance().RegItemGen ( sITEM_NEW.sNativeID, (EMITEMGEN)sITEM_NEW.cGenType );

		// ������ ����?���� �?���?���� ���?���� ( ���� )
		sITEM_NEW.cDAMAGE = (BYTE)pONE->sBasicOp.wGradeAttack;
		sITEM_NEW.cDEFENSE = (BYTE)pONE->sBasicOp.wGradeDefense;

		/*item color, Juver, 2018/01/08 */
		SITEM* pitem_data_check = GLItemMan::GetInstance().GetItem( sITEM_NEW.sNativeID );
		if ( pitem_data_check && pitem_data_check->sBasicOp.bItemColor )
		{
			sITEM_NEW.wColor1 = pitem_data_check->sBasicOp.wItemColor1;
			sITEM_NEW.wColor2 = pitem_data_check->sBasicOp.wItemColor2;
		}

		//	���� �?�?����.
		if( sITEM_NEW.GENERATE_RANDOM_OPT() )
		{
			GLITEMLMT::GetInstance().ReqRandomItem( sITEM_NEW );
		}

		//	Note :.
		const WORD wInsertPosX = rewardPosX[i], wInsertPosY = rewardPosY[i];

		//	.
		if ( !m_cInventory.InsertItem ( sITEM_NEW, wInsertPosX, wInsertPosY ) ) return E_FAIL;
		SetInventoryDirty();
		SINVENITEM *pInvenItem = m_cInventory.GetItem ( wInsertPosX, wInsertPosY );
		if ( !pInvenItem )	return E_FAIL;

		//	Note : �?�?����.
		GLITEMLMT::GetInstance().ReqItemRoute ( pInvenItem->sItemCustom, ID_CHAR, 0, ID_CHAR, m_dwCharID, EMITEM_ROUTE_CHAR, pInvenItem->sItemCustom.wTurnNum );

		//	[�??���? �?���?�?�?
		GLMSG::SNETPC_INVEN_INSERT NetMsg_Inven;
		NetMsg_Inven.Data = *pInvenItem;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsg_Inven);

		/*activity system, Juver, 2017/11/03 */
		DoActivityTakeItem( sITEM_NEW.sNativeID, sITEM_NEW.wTurnNum );
	}

	//	Note : �����?�?����.
	//
	CTime tPREMIUM(m_tPREMIUM);
	CTime tCurTime = CTime::GetCurrentTime();
	CTimeSpan tLMT(pITEM->sDrugOp.tTIME_LMT);
	CTimeSpan tADD(0,1,30,0);

	if ( m_tPREMIUM==0 || tPREMIUM < tCurTime )
	{
		tPREMIUM = tCurTime + tLMT + tADD;
	}
	else
	{
		tPREMIUM = tPREMIUM + tLMT + tADD;
	}

	//	Note : �����?�?���?ON.
	//
	m_tPREMIUM = tPREMIUM.GetTime();
	m_bPREMIUM = true;

	//	Note : ���� ?��?�� �?�?���� ����.
	//
	m_cInventory.SetAddLine ( GetOnINVENLINE(), true );

	//	Note : DB�� ����.
	//
	if ( GLGaeaServer::GetInstance().GetDBMan() )
	{
		CSetPremiumTime *pDbAction = new CSetPremiumTime ( m_dwUserID, m_tPREMIUM );
		GLGaeaServer::GetInstance().GetDBMan()->AddJob ( pDbAction );
	}

	// Note : CSetPremiumTime ?�������� ���?��? ???���?�����?
	/*
	if ( GLGaeaServer::GetInstance().GetDBMan() )
	{
		CDaumSetPremiumTime *pDbAction = new CDaumSetPremiumTime ( m_dwUserID, m_tPREMIUM );
		GLGaeaServer::GetInstance().GetDBMan()->AddJob ( pDbAction );
	}
	*/
	//	[�??���? �?�?������ �?��?.
	//	Note : ������?�� ���?�?�?���?����.
	//		( ������?�� ��??�?�?�?�����?�?�?�� ���� �������?�?�? )
	//
	CTimeSpan tDX = tPREMIUM - tCurTime;
	MsgFB.emFB = EMREQ_PREMIUMSET_FB_OK;
	MsgFB.tLMT = m_tPREMIUM;
	MsgFB.tSPAN = tDX.GetTimeSpan();
	GLGaeaServer::GetInstance().SENDTOAGENT(m_dwClientID,&MsgFB);

	return S_OK;
}

HRESULT GLChar::MsgReqInvenHairChange ( NET_MSG_GENERIC* nmg )
{
	GLMSG::SNETPC_INVEN_HAIR_CHANGE *pNetMsg = (GLMSG::SNETPC_INVEN_HAIR_CHANGE *)nmg;

	GLMSG::SNETPC_INVEN_HAIR_CHANGE_FB MsgFB;

	SINVENITEM* pINVENITEM = m_cInventory.GetItem ( pNetMsg->wPosX, pNetMsg->wPosY );
	if ( !pINVENITEM )
	{
		MsgFB.emFB = EMINVEN_HAIR_CHANGE_FB_NOITEM;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&MsgFB);
		return E_FAIL;
	}

	if ( CheckCoolTime( pINVENITEM->sItemCustom.sNativeID ) )
	{
		MsgFB.emFB = EMINVEN_HAIR_CHANGE_FB_COOLTIME;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&MsgFB);
		return E_FAIL;
	}

	SITEM *pITEM = GLItemMan::GetInstance().GetItem ( pINVENITEM->sItemCustom.sNativeID );
	if ( pITEM->sBasicOp.emItemType!=ITEM_HAIR )
	{
		MsgFB.emFB = EMINVEN_HAIR_CHANGE_FB_NOITEM;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&MsgFB);
		return E_FAIL;
	}

	bool bVALIDCLASS = (NULL!=(pITEM->sBasicOp.dwReqCharClass&m_emClass));
	if ( !bVALIDCLASS )
	{
		MsgFB.emFB = EMINVEN_HAIR_CHANGE_FB_BADCLASS;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&MsgFB);
		return E_FAIL;
	}

	WORD wHAIR = pITEM->sSuitOp.wReModelNum;

	EMCHARINDEX emIndex = CharClassToIndex(m_emClass);
	const GLCONST_CHARCLASS& sCHARCONST = GLCONST_CHAR::cCONSTCLASS[emIndex];
	if ( sCHARCONST.dwHAIRNUM<=wHAIR || MAX_HAIR<=wHAIR )
	{
		MsgFB.emFB = EMINVEN_HAIR_CHANGE_FB_BADITEM;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&MsgFB);
		return E_FAIL;
	}

	if ( sCHARCONST.strHAIR_CPS[wHAIR].empty() )
	{
		MsgFB.emFB = EMINVEN_HAIR_CHANGE_FB_BADITEM;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&MsgFB);
		return E_FAIL;
	}

	//	Note : ��? ��? ��?.
	//
	m_wHair = wHAIR;

	//	Note : ?���?�?�� �?���?����.
	MsgFB.dwID = m_wHair;
	MsgFB.emFB = EMINVEN_HAIR_CHANGE_FB_OK;
	GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&MsgFB);

	//	Note : ���?������ �?�?����?�� �?�?
	GLMSG::SNETPC_INVEN_HAIR_CHANGE_BRD NetMsgBrd;
	NetMsgBrd.dwGaeaID = m_dwGaeaID;
	NetMsgBrd.dwID = m_wHair;
	SendMsgViewAround ( (NET_MSG_GENERIC*) &NetMsgBrd );

	//	[�??���? �?�?������ �?��?.
	DoDrugInvenItem ( pNetMsg->wPosX, pNetMsg->wPosY );

	return S_OK;
}

HRESULT GLChar::MsgReqInvenHairStyleChange ( NET_MSG_GENERIC* nmg )
{
	GLMSG::SNETPC_INVEN_HAIRSTYLE_CHANGE *pNetMsg = (GLMSG::SNETPC_INVEN_HAIRSTYLE_CHANGE *)nmg;

	GLMSG::SNETPC_INVEN_HAIR_CHANGE_FB MsgFB;

	SINVENITEM* pINVENITEM = m_cInventory.GetItem ( pNetMsg->wPosX, pNetMsg->wPosY );
	if ( !pINVENITEM )
	{
		MsgFB.emFB = EMINVEN_HAIR_CHANGE_FB_NOITEM;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&MsgFB);
		return E_FAIL;
	}

	if ( CheckCoolTime( pINVENITEM->sItemCustom.sNativeID ) )
	{
		MsgFB.emFB = EMINVEN_HAIR_CHANGE_FB_COOLTIME;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&MsgFB);
		return E_FAIL;
	}

	SITEM *pITEM = GLItemMan::GetInstance().GetItem ( pINVENITEM->sItemCustom.sNativeID );
	
	if ( pITEM->sBasicOp.emItemType!=ITEM_HAIR_STYLE )
	{
		MsgFB.emFB = EMINVEN_HAIR_CHANGE_FB_NOITEM;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&MsgFB);
		return E_FAIL;
	}


	bool bVALIDCLASS = (NULL!=(pITEM->sBasicOp.dwReqCharClass&m_emClass));
	if ( !bVALIDCLASS )
	{
		MsgFB.emFB = EMINVEN_HAIR_CHANGE_FB_BADCLASS;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&MsgFB);
		return E_FAIL;
	}

	//WORD wHAIR = pITEM->sSuitOp.wReModelNum;

	EMCHARINDEX emIndex = CharClassToIndex(m_emClass);
	const GLCONST_CHARCLASS& sCHARCONST = GLCONST_CHAR::cCONSTCLASS[emIndex];
	if ( sCHARCONST.dwHAIRNUM<=pNetMsg->wHairStyle || MAX_HAIR<=pNetMsg->wHairStyle )
	{
		MsgFB.emFB = EMINVEN_HAIR_CHANGE_FB_BADITEM;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&MsgFB);
		return E_FAIL;
	}

	m_wHair = pNetMsg->wHairStyle;

	//	Note : ?���?�?�� �?���?����.
	MsgFB.dwID = m_wHair;
	MsgFB.emFB = EMINVEN_HAIR_CHANGE_FB_OK;
	GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&MsgFB);

	//	Note : ���?������ �?�?����?�� �?�?
	GLMSG::SNETPC_INVEN_HAIR_CHANGE_BRD NetMsgBrd;
	NetMsgBrd.dwGaeaID = m_dwGaeaID;
	NetMsgBrd.dwID = m_wHair;
	SendMsgViewAround ( (NET_MSG_GENERIC*) &NetMsgBrd );

	//	[�??���? �?�?������ �?��?.
	DoDrugInvenItem ( pNetMsg->wPosX, pNetMsg->wPosY );

	// DB�� ����
	CSetChaHairStyle* pDBAction = new CSetChaHairStyle ( m_dwCharID, m_wHair );

	if ( GLGaeaServer::GetInstance().GetDBMan() )
	{
		GLGaeaServer::GetInstance().GetDBMan()->AddJob ( pDBAction );
	}


	return S_OK;
}

HRESULT GLChar::MsgReqInvenHairColorChange ( NET_MSG_GENERIC* nmg )
{
	GLMSG::SNETPC_INVEN_HAIRCOLOR_CHANGE *pNetMsg = (GLMSG::SNETPC_INVEN_HAIRCOLOR_CHANGE *)nmg;

	GLMSG::SNETPC_INVEN_HAIRCOLOR_CHANGE_FB MsgFB;

	SINVENITEM* pINVENITEM = m_cInventory.GetItem ( pNetMsg->wPosX, pNetMsg->wPosY );
	if ( !pINVENITEM )
	{
		MsgFB.emFB = EMINVEN_HAIR_CHANGE_FB_NOITEM;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&MsgFB);
		return E_FAIL;
	}

	if ( CheckCoolTime( pINVENITEM->sItemCustom.sNativeID ) )
	{
		MsgFB.emFB = EMINVEN_HAIR_CHANGE_FB_COOLTIME;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&MsgFB);
		return E_FAIL;
	}

	SITEM *pITEM = GLItemMan::GetInstance().GetItem ( pINVENITEM->sItemCustom.sNativeID );

	if ( pITEM->sBasicOp.emItemType!=ITEM_HAIR_COLOR )
	{
		MsgFB.emFB = EMINVEN_HAIR_CHANGE_FB_NOITEM;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&MsgFB);
		return E_FAIL;
	}

	//	Note : ��? ��? ��?.
	//
	m_wHairColor = pNetMsg->wHairColor;

	//	Note : ?���?�?�� �?���?����.
	MsgFB.wHairColor = m_wHairColor;
	MsgFB.emFB = EMINVEN_HAIR_CHANGE_FB_OK;
	GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&MsgFB);

	//	Note : ���?������ �?�?����?�� �?�?
	GLMSG::SNETPC_INVEN_HAIRCOLOR_CHANGE_BRD NetMsgBrd;
	NetMsgBrd.dwGaeaID = m_dwGaeaID;
	NetMsgBrd.wHairColor = m_wHairColor;
	SendMsgViewAround ( (NET_MSG_GENERIC*) &NetMsgBrd );

	//	[�??���? �?�?������ �?��?.
	DoDrugInvenItem ( pNetMsg->wPosX, pNetMsg->wPosY );

	// DB�� ����
	CSetChaHairColor* pDBAction = new CSetChaHairColor ( m_dwCharID, m_wHairColor );

	if ( GLGaeaServer::GetInstance().GetDBMan() )
	{
		GLGaeaServer::GetInstance().GetDBMan()->AddJob ( pDBAction );
	}

	return S_OK;
}

HRESULT GLChar::MsgReqInvenFaceChange ( NET_MSG_GENERIC* nmg )
{
	GLMSG::SNETPC_INVEN_FACE_CHANGE *pNetMsg = (GLMSG::SNETPC_INVEN_FACE_CHANGE *)nmg;

	GLMSG::SNETPC_INVEN_FACE_CHANGE_FB MsgFB;

	SINVENITEM* pINVENITEM = m_cInventory.GetItem ( pNetMsg->wPosX, pNetMsg->wPosY );
	if ( !pINVENITEM )
	{
		MsgFB.emFB = EMINVEN_FACE_CHANGE_FB_NOITEM;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&MsgFB);
		return E_FAIL;
	}

	if ( CheckCoolTime( pINVENITEM->sItemCustom.sNativeID ) )
	{
		MsgFB.emFB = EMINVEN_FACE_CHANGE_FB_COOLTIME;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&MsgFB);		
		return E_FAIL;
	}

	SITEM *pITEM = GLItemMan::GetInstance().GetItem ( pINVENITEM->sItemCustom.sNativeID );
	if ( pITEM->sBasicOp.emItemType!=ITEM_FACE )
	{
		MsgFB.emFB = EMINVEN_FACE_CHANGE_FB_NOITEM;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&MsgFB);
		return E_FAIL;
	}

	bool bVALIDCLASS = (NULL!=(pITEM->sBasicOp.dwReqCharClass&m_emClass));
	if ( !bVALIDCLASS )
	{
		MsgFB.emFB = EMINVEN_FACE_CHANGE_FB_BADCLASS;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&MsgFB);
		return E_FAIL;
	}

	WORD wFACE = pITEM->sSuitOp.wReModelNum;

	EMCHARINDEX emIndex = CharClassToIndex(m_emClass);
	const GLCONST_CHARCLASS& sCHARCONST = GLCONST_CHAR::cCONSTCLASS[emIndex];
	if ( sCHARCONST.dwHEADNUM<=wFACE || MAX_HEAD<=wFACE )
	{
		MsgFB.emFB = EMINVEN_FACE_CHANGE_FB_BADITEM;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&MsgFB);
		return E_FAIL;
	}

	if ( sCHARCONST.strHEAD_CPS[wFACE].empty() )
	{
		MsgFB.emFB = EMINVEN_FACE_CHANGE_FB_BADITEM;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&MsgFB);
		return E_FAIL;
	}

	//	Note : ���� ��? ��?.
	//
	m_wFace = wFACE;

	//	Note : ?���?�?�� �?���?����.
	MsgFB.dwID = m_wFace;
	MsgFB.emFB = EMINVEN_FACE_CHANGE_FB_OK;
	GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&MsgFB);

	//	Note : �� ������ �?�?����?�� �?�?
	GLMSG::SNETPC_INVEN_FACE_CHANGE_BRD NetMsgBrd;
	NetMsgBrd.dwGaeaID = m_dwGaeaID;
	NetMsgBrd.dwID = m_wFace;
	SendMsgViewAround ( (NET_MSG_GENERIC*) &NetMsgBrd );

	//	[�??���? �?�?������ �?��?.
	DoDrugInvenItem ( pNetMsg->wPosX, pNetMsg->wPosY );

	return S_OK;
}

HRESULT GLChar::MsgReqInvenFaceStyleChange ( NET_MSG_GENERIC* nmg )
{
	GLMSG::SNETPC_INVEN_FACESTYLE_CHANGE *pNetMsg = (GLMSG::SNETPC_INVEN_FACESTYLE_CHANGE *)nmg;

	GLMSG::SNETPC_INVEN_FACE_CHANGE_FB MsgFB;

	SINVENITEM* pINVENITEM = m_cInventory.GetItem ( pNetMsg->wPosX, pNetMsg->wPosY );
	if ( !pINVENITEM )
	{
		MsgFB.emFB = EMINVEN_FACE_CHANGE_FB_NOITEM;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&MsgFB);
		return E_FAIL;
	}

	if ( CheckCoolTime( pINVENITEM->sItemCustom.sNativeID ) )
	{		
		MsgFB.emFB = EMINVEN_FACE_CHANGE_FB_COOLTIME;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&MsgFB);
		return E_FAIL;
	}

	SITEM *pITEM = GLItemMan::GetInstance().GetItem ( pINVENITEM->sItemCustom.sNativeID );
	
	if ( pITEM->sBasicOp.emItemType!=ITEM_FACE_STYLE )
	{
		MsgFB.emFB = EMINVEN_FACE_CHANGE_FB_NOITEM;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&MsgFB);
		return E_FAIL;
	}


	bool bVALIDCLASS = (NULL!=(pITEM->sBasicOp.dwReqCharClass&m_emClass));
	if ( !bVALIDCLASS )
	{
		MsgFB.emFB = EMINVEN_FACE_CHANGE_FB_BADCLASS;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&MsgFB);
		return E_FAIL;
	}

	//WORD wHAIR = pITEM->sSuitOp.wReModelNum;

	EMCHARINDEX emIndex = CharClassToIndex(m_emClass);
	const GLCONST_CHARCLASS& sCHARCONST = GLCONST_CHAR::cCONSTCLASS[emIndex];
	if ( sCHARCONST.dwHEADNUM<=pNetMsg->wFaceStyle || MAX_HEAD<=pNetMsg->wFaceStyle )
	{
		MsgFB.emFB = EMINVEN_FACE_CHANGE_FB_BADITEM;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&MsgFB);
		return E_FAIL;
	}

	m_wFace = pNetMsg->wFaceStyle;

	//	Note : ?���?�?�� �?���?����.
	MsgFB.dwID = m_wFace;
	MsgFB.emFB = EMINVEN_FACE_CHANGE_FB_OK;
	GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&MsgFB);

	//	Note : ���?������ �?�?����?�� �?�?
	GLMSG::SNETPC_INVEN_FACE_CHANGE_BRD NetMsgBrd;
	NetMsgBrd.dwGaeaID = m_dwGaeaID;
	NetMsgBrd.dwID = m_wFace;
	SendMsgViewAround ( (NET_MSG_GENERIC*) &NetMsgBrd );

	//	[�??���? �?�?������ �?��?.
	DoDrugInvenItem ( pNetMsg->wPosX, pNetMsg->wPosY );

	// DB�� ����
	CSetChaFaceStyle* pDBAction = new CSetChaFaceStyle ( m_dwCharID, m_wFace );

	if ( GLGaeaServer::GetInstance().GetDBMan() )
	{
		GLGaeaServer::GetInstance().GetDBMan()->AddJob ( pDBAction );
	}


	return S_OK;

}


HRESULT GLChar::MsgReqInvenGenderChange( NET_MSG_GENERIC* nmg )
{
	GLMSG::SNETPC_INVEN_GENDER_CHANGE *pNetMsg = (GLMSG::SNETPC_INVEN_GENDER_CHANGE *)nmg;
	GLMSG::SNETPC_INVEN_GENDER_CHANGE_FB MsgFB;


	SINVENITEM* pINVENITEM = m_cInventory.GetItem ( pNetMsg->wPosX, pNetMsg->wPosY );
	if ( !pINVENITEM )
	{
		MsgFB.emFB = EMINVEN_GENDER_CHANGE_FB_NOITEM;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&MsgFB);
		return E_FAIL;
	}

	if ( CheckCoolTime( pINVENITEM->sItemCustom.sNativeID ) )	return E_FAIL;

	SITEM *pITEM = GLItemMan::GetInstance().GetItem ( pINVENITEM->sItemCustom.sNativeID );
	
	if ( pITEM->sBasicOp.emItemType!=ITEM_GENDER_CHANGE )
	{
		MsgFB.emFB = EMINVEN_GENDER_CHANGE_FB_ITEMTYPE;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&MsgFB);
		return E_FAIL;
	}
	EMCHARCLASS emClass;
   
	if ( m_emClass == GLCC_BRAWLER_M ){		emClass = (EMCHARCLASS) (GLCC_BRAWLER_W); }
	if ( m_emClass == GLCC_SWORDSMAN_M ){	emClass = (EMCHARCLASS) (GLCC_SWORDSMAN_W); }
	if ( m_emClass == GLCC_ARCHER_M ){		emClass = (EMCHARCLASS) (GLCC_ARCHER_W); }
	if ( m_emClass == GLCC_SHAMAN_M ){		emClass = (EMCHARCLASS) (GLCC_SHAMAN_W); }
	if ( m_emClass == GLCC_EXTREME_M ){		emClass = (EMCHARCLASS) (GLCC_EXTREME_W);}
	if ( m_emClass == GLCC_GUNNER_M ){		emClass = (EMCHARCLASS) (GLCC_GUNNER_W);}
	if ( m_emClass == GLCC_ASSASSIN_M ){	emClass = (EMCHARCLASS) (GLCC_ASSASSIN_W);}
	if ( m_emClass == GLCC_TRICKER_M ){		emClass = (EMCHARCLASS) (GLCC_TRICKER_W);}

	if ( m_emClass == GLCC_BRAWLER_W ){		emClass = (EMCHARCLASS) (GLCC_BRAWLER_M); }
	if ( m_emClass == GLCC_SWORDSMAN_W ){	emClass = (EMCHARCLASS) (GLCC_SWORDSMAN_M); }
	if ( m_emClass == GLCC_ARCHER_W ){		emClass = (EMCHARCLASS) (GLCC_ARCHER_M); }
	if ( m_emClass == GLCC_SHAMAN_W ){		emClass = (EMCHARCLASS) (GLCC_SHAMAN_M); }
	if ( m_emClass == GLCC_EXTREME_W ){		emClass = (EMCHARCLASS) (GLCC_EXTREME_M);}
	if ( m_emClass == GLCC_GUNNER_W ){		emClass = (EMCHARCLASS) (GLCC_GUNNER_M);}
	if ( m_emClass == GLCC_ASSASSIN_W ){	emClass = (EMCHARCLASS) (GLCC_ASSASSIN_M);}
	if ( m_emClass == GLCC_TRICKER_W ){		emClass = (EMCHARCLASS) (GLCC_TRICKER_M);}


	EMCHARINDEX emIndex = CharClassToIndex(emClass);
	const GLCONST_CHARCLASS& sCHARCONST = GLCONST_CHAR::cCONSTCLASS[emIndex];

	if ( pNetMsg->wFace >= sCHARCONST.dwHEADNUM || pNetMsg->wHair >= sCHARCONST.dwHAIRNUM_SELECT )
	{
		MsgFB.emFB = EMINVEN_GENDER_CHANGE_FB_NOTVALUE;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&MsgFB);
		return E_FAIL;
	}

	BOOL bDelete = DoDrugInvenItem ( pNetMsg->wPosX, pNetMsg->wPosY );
	if ( !bDelete )
	{
		SINVENITEM* pINVENITEM = m_cInventory.FindItem ( ITEM_GENDER_CHANGE );
		if ( pINVENITEM )
		{
			bDelete = DoDrugInvenItem ( pINVENITEM->wPosX, pINVENITEM->wPosY );
		}

		if ( !bDelete )
		{
			SITEMCUSTOM sHOLDITEM = GET_SLOT_ITEM( SLOT_HOLD );
			SITEM* pITEMHOLD = GLItemMan::GetInstance().GetItem( sHOLDITEM.sNativeID );
			if ( pITEMHOLD && pITEMHOLD->sBasicOp.emItemType == ITEM_GENDER_CHANGE ) 
			{
				bDelete = DoDrugSlotItem ( SLOT_HOLD );
			}
		}
	}

    m_emClass = emClass;
	m_wHair = pNetMsg->wHair;
	m_wFace = pNetMsg->wFace;	
	m_wHairColor = HAIRCOLOR::GetHairColor( emIndex, m_wHair );

	m_wSex = m_wSex ? 0 : 1;


	//	Note : ?���?�?�� �?���?����.
	MsgFB.emClass	= m_emClass;
	MsgFB.wSex		= m_wSex;
	MsgFB.wFace = m_wFace;
	MsgFB.wHair = m_wHair;
	MsgFB.wHairColor = m_wHairColor;

	MsgFB.emFB = EMINVEN_GENDER_CHANGE_FB_OK;
	GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&MsgFB);

	//	[�??���? �?�?������ �?��?.
	//DoDrugInvenItem ( pNetMsg->wPosX, pNetMsg->wPosY );

	// DB�� ����
	CSetChaGenderChange* pDBAction = new CSetChaGenderChange ( m_dwCharID, m_emClass, m_wSex, m_wFace, m_wHair, m_wHairColor );

	if ( GLGaeaServer::GetInstance().GetDBMan() )
	{
		GLGaeaServer::GetInstance().GetDBMan()->AddJob ( pDBAction );
	}

	return S_OK;
}

HRESULT GLChar::MsgReqInvenChargedItem(NET_MSG_GENERIC* nmg)
{
    if (!nmg || nmg->dwSize != sizeof(GLMSG::SNET_CHARGED_ITEM_GET)) return E_FAIL;
    GLMSG::SNET_CHARGED_ITEM_GET* msg = (GLMSG::SNET_CHARGED_ITEM_GET*)nmg;
    if (!memchr(msg->szPurKey, 0, sizeof(msg->szPurKey))) return E_FAIL;
    // Ignore repeated packets while the worker owns this claim; never queue twice.
    if (!m_strShopClaimPending.empty()) return E_FAIL;
    GLMSG::SNET_CHARGED_ITEM_GET_FB failure;
    MAPSHOP_ITER it = m_mapCharged.find(msg->szPurKey);
    if (IsValidBody() && it != m_mapCharged.end() && GLGaeaServer::GetInstance().GetDBMan())
    {
        SNATIVEID id(it->second.wItemMain, it->second.wItemSub);
        SITEM* item = GLItemMan::GetInstance().GetItem(id);
        if (item)
        {
            SITEMCUSTOM custom;
            ShopClaimStack::MakeItem(item, custom);
            ShopClaimStack::Plan plan;
            if (ShopClaimStack::Build(m_cInventory, item, custom, plan))
            {
                static LONG claimSequence = 0;
                m_dwShopClaimToken = (DWORD)InterlockedIncrement(&claimSequence);
                m_strShopClaimPending = msg->szPurKey;
                GLGaeaServer::GetInstance().GetDBMan()->AddJob(new CPurchaseItem_Get(
                    m_dwClientID, m_dwUserID, msg->szPurKey, id, msg->dwID, m_dwCharID, m_dwShopClaimToken));
                return S_OK;
            }
            failure.emFB = EMCHARGED_ITEM_GET_FB_NOINVEN;
        }
        else failure.emFB = EMCHARGED_ITEM_GET_FB_NOITEM;
    }
    GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID, &failure);
    return E_FAIL;
}
// *****************************************************
// Desc: �?�������?�?
// *****************************************************
HRESULT GLChar::MsgReqInvenRename ( NET_MSG_GENERIC* nmg )
{
	GLMSG::SNETPC_INVEN_RENAME *pNetMsg = (GLMSG::SNETPC_INVEN_RENAME*) nmg;

	GLMSG::SNETPC_INVEN_RENAME_FB MsgFB;

	SINVENITEM* pINVENITEM = m_cInventory.GetItem ( pNetMsg->wPosX, pNetMsg->wPosY );
	if ( !pINVENITEM )
	{
		MsgFB.emFB = EMINVEN_RENAME_FB_NOITEM;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&MsgFB);
		return E_FAIL;
	}

	if ( CheckCoolTime( pINVENITEM->sItemCustom.sNativeID ) )	return E_FAIL;

	SITEM *pITEM = GLItemMan::GetInstance().GetItem ( pINVENITEM->sItemCustom.sNativeID );
	if ( pITEM->sBasicOp.emItemType!=ITEM_RENAME )
	{
		MsgFB.emFB = EMINVEN_RENAME_FB_BADITEM;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&MsgFB);
		return E_FAIL;
	}
	
	// ?���?�?
	CString strChaName(pNetMsg->szName);
	//strChaName.Trim(_T(" ")); // �?�?��������

	// �����?�??, ?�����?�?4���� ���� ����, ?���� ���� �� ����.
	if ((strChaName.FindOneOf(" ") != -1) || (strChaName.GetLength() < 4)) 
	{
		MsgFB.emFB = EMINVEN_RENAME_FB_LENGTH;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&MsgFB);
		return E_FAIL;
	}

	BOOL bFILTER0 = STRUTIL::CheckString( strChaName );
	BOOL bFILTER1 = CRanFilter::GetInstance().NameFilter( strChaName );
	if ( bFILTER0 || bFILTER1 )
	{
		MsgFB.emFB = EMINVEN_RENAME_FROM_DB_BAD;
		GLGaeaServer::GetInstance().SENDTOCLIENT ( m_dwClientID, &MsgFB );
		return S_FALSE;			
	}

#ifdef TH_PARAM	
	// �����?���� ���� �? 
	if ( !m_pCheckString ) return E_FAIL;

	if ( !m_pCheckString(strChaName) )
	{
		MsgFB.emFB = EMINVEN_RENAME_FB_THAICHAR_ERROR;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&MsgFB);
		return E_FAIL;
	}
#endif

#ifdef VN_PARAM
	// ��?�� ���� ���� �? 
	if( STRUTIL::CheckVietnamString( strChaName ) )
	{
		MsgFB.emFB = EMINVEN_RENAME_FB_VNCHAR_ERROR;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&MsgFB);
		return E_FAIL;
	}

#endif 

	CDebugSet::ToFileWithTime( "_char_rename.txt", "[%d]%s -> %s", m_dwCharID, m_szName, strChaName.GetString() );

	// DB�� ������
	CRenameCharacter* pDBAction = new CRenameCharacter(m_dwClientID, 
		                                               m_dwCharID,
													   pNetMsg->szName,
													   pNetMsg->wPosX,
													   pNetMsg->wPosY);
	if ( GLGaeaServer::GetInstance().GetDBMan() )
	{
		GLGaeaServer::GetInstance().GetDBMan()->AddJob ( pDBAction );
	}

	return S_OK;
}

// *****************************************************
// Desc: �?�����?���?�?
// *****************************************************
HRESULT GLChar::MsgInvenRename ( NET_MSG_GENERIC* nmg )
{
	GLMSG::SNETPC_INVEN_RENAME_FROM_DB *pNetMsg = (GLMSG::SNETPC_INVEN_RENAME_FROM_DB *)nmg;
	
	// ?���?�?�� �?���?����.
	GLMSG::SNETPC_INVEN_RENAME_FB MsgFB;

	if( pNetMsg->emFB == EMINVEN_RENAME_FROM_DB_BAD )
	{
		MsgFB.emFB = EMINVEN_RENAME_FROM_DB_BAD;
		StringCchCopy ( MsgFB.szName, CHAR_SZNAME, pNetMsg->szName );
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&MsgFB);
		return S_FALSE;
	}
	else if ( pNetMsg->emFB == EMINVEN_RENAME_FROM_DB_FAIL )
	{
		MsgFB.emFB = EMINVEN_RENAME_FROM_DB_FAIL;
		StringCchCopy ( MsgFB.szName, CHAR_SZNAME, pNetMsg->szName );
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&MsgFB);
		return S_FALSE;
	}

	StringCchCopy ( MsgFB.szName, CHAR_SZNAME, pNetMsg->szName );
	MsgFB.emFB = EMINVEN_RENAME_FB_OK;
	GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&MsgFB);

	// �?���?�?�������?�?�?
	GLMSG::SNETPC_INVEN_RENAME_BRD NetMsgBrd;
	NetMsgBrd.dwGaeaID = m_dwGaeaID;
	StringCchCopy ( NetMsgBrd.szName, CHAR_SZNAME, pNetMsg->szName );
	SendMsgViewAround ( (NET_MSG_GENERIC*) &NetMsgBrd );

	// GLLandMan �?���?����.
	GLMSG::SNETPC_CHANGE_NAMEMAP NetMsgNameMap;
	NetMsgNameMap.dwGaeaID = m_dwGaeaID;
	StringCchCopy ( NetMsgNameMap.szOldName, CHAR_SZNAME, m_szName );
	StringCchCopy ( NetMsgNameMap.szNewName, CHAR_SZNAME, pNetMsg->szName );
	SendMsgViewAround ( (NET_MSG_GENERIC*) &NetMsgNameMap );

	// �?�������??���� ?�� �?��?�� �?�?
	GLMSG::SNETPC_INVEN_RENAME_AGTBRD NetMsgAgt;
	NetMsgAgt.dwID = m_dwGaeaID;
	StringCchCopy ( NetMsgAgt.szOldName, CHAR_SZNAME, m_szName );
	StringCchCopy ( NetMsgAgt.szNewName, CHAR_SZNAME, pNetMsg->szName );
	GLGaeaServer::GetInstance().SENDTOAGENT ( m_dwClientID, &NetMsgAgt );

	GLGaeaServer::GetInstance().ChangeNameMap ( this, m_szName, pNetMsg->szName );

	//	[�??���? �?? ������ ����.
	//DoDrugInvenItem ( pNetMsg->wPosX, pNetMsg->wPosY );
	//rename fix
	BOOL bdelete_item = DoDrugInvenItem ( pNetMsg->wPosX, pNetMsg->wPosY );
	if ( !bdelete_item )
	{
		SINVENITEM* pinven_item_card = m_cInventory.FindItem ( ITEM_RENAME );
		if ( pinven_item_card )	
			bdelete_item = DoDrugInvenItem ( pinven_item_card->wPosX, pinven_item_card->wPosY );

		if ( !bdelete_item )
		{
			SITEMCUSTOM shold_item = GET_SLOT_ITEM( SLOT_HOLD );
			SITEM* pitem_data_hold = GLItemMan::GetInstance().GetItem( shold_item.sNativeID );
			if ( pitem_data_hold && pitem_data_hold->sBasicOp.emItemType == ITEM_RENAME ) 
			{
				bdelete_item = DoDrugSlotItem ( SLOT_HOLD );
			}
		}

		if ( !bdelete_item )	
			CDebugSet::ToFileWithTime( "_changename.txt", "[%d]%s name change delete failed", m_dwCharID, m_szName );
	}

	return S_OK;
}

HRESULT GLChar::MsgReqSendSMS( NET_MSG_GENERIC* nmg )
{
	GLMSG::SNETPC_SEND_SMS *pNetMsg = (GLMSG::SNETPC_SEND_SMS*) nmg;

	GLMSG::SNETPC_SEND_SMS_FB MsgFB;

	SINVENITEM* pINVENITEM = m_cInventory.GetItem ( pNetMsg->wItemPosX, pNetMsg->wItemPosY );
	if ( !pINVENITEM )
	{
		MsgFB.emFB = EMSMS_SEND_FB_NOITEM;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&MsgFB);
		return E_FAIL;
	}

	if ( CheckCoolTime( pINVENITEM->sItemCustom.sNativeID ) )	return E_FAIL;

	SITEM *pITEM = GLItemMan::GetInstance().GetItem ( pINVENITEM->sItemCustom.sNativeID );
	if ( pITEM->sBasicOp.emItemType!=ITEM_SMS )
	{
		MsgFB.emFB = EMSMS_SEND_FB_BADITEM;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&MsgFB);
		return E_FAIL;
	}

	// DB�� ������
	CSendSMS* pDBAction = new CSendSMS( m_dwClientID,
										m_dwCharID,
										pNetMsg->dwReceiveChaNum,
										pNetMsg->szPhoneNumber,
										m_szName,
										pNetMsg->szSmsMsg,
										pNetMsg->wItemPosX,
										pNetMsg->wItemPosY );

	if( GLGaeaServer::GetInstance().GetDBMan() )
	{
		GLGaeaServer::GetInstance().GetDBMan()->AddJob( pDBAction );
	}

	return S_OK;
}

// *****************************************************
// Desc: SMS ���� ���?�?
// *****************************************************
HRESULT GLChar::MsgSendSMS( NET_MSG_GENERIC* nmg )
{
	GLMSG::SNETPC_SEND_SMS_FROM_DB *pNetMsg = (GLMSG::SNETPC_SEND_SMS_FROM_DB *)nmg;

	// ?���?�?�� �?���?����.
	GLMSG::SNETPC_SEND_SMS_FB MsgFB;

	if ( pNetMsg->emFB == EMSMS_SEND_FROM_DB_FAIL )
	{
		MsgFB.emFB = EMSMS_SEND_FROM_DB_FAIL;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&MsgFB);
		return S_FALSE;
	}

	MsgFB.emFB = EMSMS_SEND_FB_OK;
	GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&MsgFB);

	DoDrugInvenItem ( pNetMsg->wPosX, pNetMsg->wPosY );

	return TRUE;
}

HRESULT GLChar::MsgLoudSpeaker ( NET_MSG_GENERIC* nmg )
{
	GLMSG::SNETPC_CHAT_LOUDSPEAKER *pNetMsg = (GLMSG::SNETPC_CHAT_LOUDSPEAKER *) nmg;

	GLMSG::SNETPC_CHAT_LOUDSPEAKER_FB	NetMsgFB;

	bool bchannel_all(false);

	if ( UserPrivilegeRank(m_dwUserLvl) < USER_GM3 )
	{
		SINVENITEM *pINVENITEM = m_cInventory.GetItem ( pNetMsg->wPosX, pNetMsg->wPosY );
		if ( !pINVENITEM )
		{
			NetMsgFB.emFB = EMCHAT_LOUDSPEAKER_NOITEM;
			GLGaeaServer::GetInstance().SENDTOCLIENT ( m_dwClientID, &NetMsgFB );
			return S_OK;
		}

		if ( CheckCoolTime( pINVENITEM->sItemCustom.sNativeID ) )	return E_FAIL;

		SITEM *pITEM = GLItemMan::GetInstance().GetItem ( pINVENITEM->sItemCustom.sNativeID );
		if ( !pITEM )
		{
			NetMsgFB.emFB = EMCHAT_LOUDSPEAKER_NOITEM;
			GLGaeaServer::GetInstance().SENDTOCLIENT ( m_dwClientID, &NetMsgFB );
			return S_OK;
		}

		if ( pITEM->sBasicOp.emItemType!=ITEM_LOUDSPEAKER )
		{
			NetMsgFB.emFB = EMCHAT_LOUDSPEAKER_NOITEM;
			GLGaeaServer::GetInstance().SENDTOCLIENT ( m_dwClientID, &NetMsgFB );
			return S_OK;
		}

		if ( IsCHATBLOCK() )	return S_FALSE;

		/*megaphone set, Juver, 2018/01/02 */
		if ( !GLGaeaServer::GetInstance().m_bAllowMegaPhone )
		{
			NetMsgFB.emFB = EMCHAT_LOUDSPEAKER_DISABLED;
			GLGaeaServer::GetInstance().SENDTOCLIENT ( m_dwClientID, &NetMsgFB );
			return S_OK;
		}

		bchannel_all = pITEM->sBasicOp.IsCHANNEL_ALL();

		if ( m_sPMarket.IsOpen() ) 
		{
			WORD wTurn = m_cInventory.CountTurnItem( pINVENITEM->sItemCustom.sNativeID );
			WORD wMarketTurn = m_sPMarket.GetItemTurnNum( pINVENITEM->sItemCustom.sNativeID ) ;

			if ( wTurn <= wMarketTurn ) 
			{
				NetMsgFB.emFB = EMCHAT_LOUDSPEAKER_NOITEM;
				GLGaeaServer::GetInstance().SENDTOCLIENT ( m_dwClientID, &NetMsgFB );
				return S_OK;
			}
		}

		//	[�??���? �?�?������ �?��?.
		DoDrugInvenItem ( pNetMsg->wPosX, pNetMsg->wPosY );
	}

	//	Note : ?���� ���?
	//
	GLMSG::SNETPC_CHAT_LOUDSPEAKER_AGT NetMsgAgt;
	StringCbCopy( NetMsgAgt.szMSG, CHAT_MSG_SIZE+1, pNetMsg->szMSG);
	NetMsgAgt.bchannel_all = bchannel_all;
	NetMsgAgt.sItemLink = pNetMsg->sItemLink; /*item link, Juver, 2017/07/31 */
	GLGaeaServer::GetInstance().SENDTOAGENT ( m_dwClientID, &NetMsgAgt );

	return S_OK;
}


HRESULT GLChar::MsgReqRebuildResult( NET_MSG_GENERIC* nmg )	// ITEMREBUILD_MARK
{
	GLMSG::SNET_REBUILD_RESULT* pNetMsg = (GLMSG::SNET_REBUILD_RESULT*)nmg;

	switch( pNetMsg->emResult )
	{
	case EMREBUILD_RESULT_OPEN:
		{
			InitRebuildData();
			OpenRebuild();
		}
		break;

	case EMREBUILD_RESULT_SUCCESS:	
		{
			if( !m_bUseRebuildCard || m_bIsReformProcess )		
			{
				return E_FAIL;
			}

			m_bIsReformProcess = true;

			if( m_i64RebuildInput != m_i64RebuildCost || m_lnMoney < m_i64RebuildCost )
			{
				pNetMsg->emResult = EMREBUILD_RESULT_MONEY;
				GLGaeaServer::GetInstance().SENDTOCLIENT( m_dwClientID, pNetMsg );
				return S_OK;
			}

			SITEMCUSTOM sRebuildItem = GET_REBUILD_ITEM();
			SITEM* pItem = GLItemMan::GetInstance().GetItem( sRebuildItem.sNativeID );
			if( !pItem )		return E_FAIL;

			SRANDOM_GEN* pRANDOM_SET = GLItemMan::GetInstance().GetItemRandomOpt( sRebuildItem.sNativeID );
			if( !pRANDOM_SET )	return E_FAIL;

			SITEMCUSTOM sSealedCustom = GET_SEALED_ITEM();
			SITEM* sItemSealed = GLItemMan::GetInstance().GetItem( sSealedCustom.sNativeID );
			std::vector<EMRANDOM_OPT> vecLockOpt;
			int nLockOpt = 0;
			for( int i=0; i<SRANDOM_GEN::MAX_OPT; ++i )
			{
				// Keep only options that the player actually selected.  Passing
				// EMR_OPT_NULL entries makes RESETOptVALUE() treat empty slots as
				// locked, so the unlocked third/fourth options are never rerolled.
				if( pNetMsg->emLockOpt[i] != EMR_OPT_NULL )
				{
					vecLockOpt.push_back( pNetMsg->emLockOpt[i] );
					++nLockOpt;
				}
			}

			if( sItemSealed )
			{
				if( nLockOpt > sItemSealed->sSuitOp.wReModelNum )		return E_FAIL;
			}

			SINVENITEM* pItemRemodel = m_cInventory.FindItem( ITEM_REMODEL, m_sItemRemodel );
			GLMSG::SNET_INVEN_REMODELOPEN_FB MsgFB;
			if( !pItemRemodel )
			{
				MsgFB.emFB = EMREQ_REMODELOPEN_FB_NOITEM;
				GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&MsgFB);

				return E_FAIL;
			}

			//sealed
			SINVENITEM* pItemSealed = m_cInventory.FindItem( ITEM_SEALED_CARD, m_sItemSealed );
			if( !pItemSealed && nLockOpt > 0 )
			{
				MsgFB.emFB = EMREQ_REMODELOPEN_FB_NOSEALEDITEM;
				GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&MsgFB);

				return E_FAIL;
			}

			if ( CheckCoolTime( pItemRemodel->sItemCustom.sNativeID ) )	return E_FAIL;

			DoDrugInvenItem ( pItemRemodel->wPosX, pItemRemodel->wPosY );
			if( nLockOpt > 0 ) DoDrugInvenItem ( pItemSealed->wPosX, pItemSealed->wPosY );

			{
				CheckMoneyUpdate( m_lnMoney, m_i64RebuildCost, FALSE, "Rebuild Cost." );
				m_bMoneyUpdate = TRUE;

				m_lnMoney -= m_i64RebuildCost;

				GLMSG::SNETPC_UPDATE_MONEY NetMsgMoney;
				NetMsgMoney.lnMoney = m_lnMoney;
				GLGaeaServer::GetInstance().SENDTOCLIENT( m_dwClientID, &NetMsgMoney );

				GLITEMLMT::GetInstance().ReqMoneyExc( ID_CHAR, m_dwCharID, ID_CHAR, 0, -m_i64RebuildCost, EMITEM_ROUTE_NPCREMAKE );
				GLITEMLMT::GetInstance().ReqMoneyExc( ID_CHAR, m_dwCharID, ID_CHAR, 0, m_lnMoney, EMITEM_ROUTE_CHAR );
			}

			float fDestroyRate = seqrandom::getpercent();
			if( fDestroyRate < pRANDOM_SET->fD_point )
			{
				GLITEMLMT::GetInstance().ReqItemRoute( sRebuildItem, ID_CHAR, m_dwCharID, ID_CHAR, m_dwCharID, EMITEM_ROUTE_DELETE, sRebuildItem.wTurnNum );

				m_cInventory.DeleteItem( m_sRebuildItem.wPosX, m_sRebuildItem.wPosY );

				GLMSG::SNETPC_INVEN_DELETE NetMsg_Inven_Delete;
				NetMsg_Inven_Delete.wPosX = m_sRebuildItem.wPosX;
				NetMsg_Inven_Delete.wPosY = m_sRebuildItem.wPosY;
				GLGaeaServer::GetInstance().SENDTOCLIENT( m_dwClientID, &NetMsg_Inven_Delete );

				pNetMsg->emResult = EMREBUILD_RESULT_DESTROY;
				GLGaeaServer::GetInstance().SENDTOCLIENT( m_dwClientID, pNetMsg );
			}
			else
			{
				SINVENITEM* pInvenItem = m_cInventory.GetItem( m_sRebuildItem.wPosX, m_sRebuildItem.wPosY );
				if( pInvenItem )
				{
					m_sItemPrevCopy = pInvenItem->sItemCustom;
					//sealed
					if( nLockOpt > 0 )
						pInvenItem->sItemCustom.GENERATE_RANDOM_OPT( vecLockOpt );
					else
						pInvenItem->sItemCustom.GENERATE_RANDOM_OPT( false );

					// �����?�����?���?�??�?�����?�?
					GLITEMLMT::GetInstance().ReqRandomItem( sRebuildItem );

					// ���� �?����?�?������ ������ �����?��?�?
					GLMSG::SNET_INVEN_ITEM_UPDATE NetItemUpdate;
					NetItemUpdate.wPosX = m_sRebuildItem.wPosX;
					NetItemUpdate.wPosY = m_sRebuildItem.wPosY;
					NetItemUpdate.sItemCustom = pInvenItem->sItemCustom;
					GLGaeaServer::GetInstance().SENDTOCLIENT( m_dwClientID, &NetItemUpdate );

					// ���� �����?�?
					if( nLockOpt > 0 )
						pNetMsg->emResult = EMREBUILD_RESULT_SUCCESS_WITH_STAMPCARD;
					else 
						pNetMsg->emResult = EMREBUILD_RESULT_SUCCESS;

					pNetMsg->sItemCopy = m_sItemPrevCopy;
					GLGaeaServer::GetInstance().SENDTOCLIENT( m_dwClientID, pNetMsg );
				}
			}

			m_bIsReformProcess = false;
		}
		break;
	case EMREBUILD_RESULT_FAIL:
	case EMREBUILD_RESULT_DESTROY:	
	case EMREBUILD_RESULT_MONEY:	
	case EMREBUILD_RESULT_CLOSE:	
		{
			//dmk14 | 12-18-16 | rebuild test fix
			m_bUseRebuildCard = false;

			InitRebuildData();
			CloseRebuild();

			m_ItemRemodelPosX = EM_INVENSIZE_X;
			m_ItemRemodelPosY = EM_INVENSIZE_Y;

			m_sItemRemodel = NATIVEID_NULL();
			m_sItemSealed = NATIVEID_NULL();

			m_sItemPrevCopy = SITEMCUSTOM();
		}
		break;
	}

	return S_OK;
}

HRESULT GLChar::MsgReqGarbageResult( NET_MSG_GENERIC* nmg )	// ITEMREBUILD_MARK
{
	GLMSG::SNET_GARBAGE_RESULT* pNetMsg = (GLMSG::SNET_GARBAGE_RESULT*)nmg;

	//if( m_ItemGarbagePosX < EM_INVENSIZE_X && m_ItemGarbagePosY < EM_INVENSIZE_Y )
	{
		GLMSG::SNET_GARBAGE_RESULT_FB MsgFB;
		
		SINVENITEM* pINVENITEM_DEL = m_cInventory.GetItem ( pNetMsg->wPosX, pNetMsg->wPosY );

		if ( !pINVENITEM_DEL )
		{
			MsgFB.emResult = EMGARBAGE_RESULT_FB_FAIL;
			GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&MsgFB);
			return E_FAIL;
		}

		SITEM* pItem = GLItemMan::GetInstance().GetItem( pINVENITEM_DEL->sItemCustom.sNativeID );
		if( !pItem ) //|| !pItem->sBasicOp.IsGarbage() )		
		{
			MsgFB.emResult = EMGARBAGE_RESULT_FB_ITEMTYPE;
			GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&MsgFB);
			return E_FAIL;
		}

		// ��?���?? ���� ?��? �?�?������ �����?�?����.
		if ( pItem->sBasicOp.emItemType == ITEM_PET_CARD )
		{
			PGLPETFIELD pMyPet = GLGaeaServer::GetInstance().GetPET ( m_dwPetGUID );
			if ( pMyPet && pMyPet->IsValid () && pINVENITEM_DEL->sItemCustom.dwPetID == pMyPet->m_dwPetID ) 
			{
				MsgFB.emResult = EMGARBAGE_RESULT_FB_FAIL;
				GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&MsgFB);
				return E_FAIL;
			}
		}
		
		/*SINVENITEM* pINVENITEM = m_cInventory.GetItem ( m_ItemGarbagePosX, m_ItemGarbagePosY );
		if ( !pINVENITEM )
		{
			MsgFB.emResult = EMGARBAGE_RESULT_FB_NOITEM;
			GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&MsgFB);
			return E_FAIL;
		}

		if ( CheckCoolTime( pINVENITEM->sItemCustom.sNativeID ) )	return E_FAIL;

		SITEM *pITEM = GLItemMan::GetInstance().GetItem ( pINVENITEM->sItemCustom.sNativeID );
		if ( !pITEM || pITEM->sBasicOp.emItemType!=ITEM_GARBAGE_CARD )
		{
			MsgFB.emResult = EMGARBAGE_RESULT_FB_NOITEM;
			GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&MsgFB);
			return E_FAIL;
		}*/

		DoDrugInvenItem ( m_ItemGarbagePosX, m_ItemGarbagePosY );

		GLITEMLMT::GetInstance().ReqItemRoute( pINVENITEM_DEL->sItemCustom, ID_CHAR, m_dwCharID, ID_CHAR, m_dwCharID, EMITEM_ROUTE_GARBAGE, pINVENITEM_DEL->sItemCustom.wTurnNum );

        
		{
			// �� ?�� �?��
			if ( pItem->sBasicOp.emItemType == ITEM_PET_CARD && pINVENITEM_DEL->sItemCustom.dwPetID != 0 )
			{
				PGLPETFIELD pMyPet = m_pGLGaeaServer->GetPET ( m_dwPetGUID );

				if ( pMyPet && pINVENITEM_DEL->sItemCustom.dwPetID == pMyPet->m_dwPetID ) 
				{
					m_pGLGaeaServer->ReserveDropOutPet ( SDROPOUTPETINFO(pMyPet->m_dwGUID,true,false) );

						// ���� �?��?�� �?��?�?
					pMyPet->UpdateTimeLmtItem ( this );

						// �?��?�?�?��?�?
					for ( WORD i = 0; i < PET_ACCETYPE_SIZE; ++i )
					{
						CItemDrop cDropItem;
						cDropItem.sItemCustom = pMyPet->m_PutOnItems[i];
						if ( IsInsertToInven ( &cDropItem ) ) InsertToInven ( &cDropItem );
						else
						{
							if ( m_pLandMan )
							{
								m_pLandMan->DropItem ( m_vPos, 
														&(cDropItem.sItemCustom), 
														EMGROUP_ONE, 
														m_dwGaeaID );
							}
						}
					}

					CDeletePet* pDeletePet = new CDeletePet ( m_dwCharID, pINVENITEM_DEL->sItemCustom.dwPetID );
					GLDBMan* pDBMan = m_pGLGaeaServer->GetDBMan ();
					if ( pDBMan ) pDBMan->AddJob ( pDeletePet );
					
					// ���� �����?�?��?������ ?���?�?�� �?���?
					CGetRestorePetList *pGetRestorePetList = new CGetRestorePetList ( m_dwCharID, m_dwClientID );
					if ( pDBMan ) pDBMan->AddJob ( pGetRestorePetList );
				}
				else
				{
					// �?��?�� �?�� ���� DB���� �������?�?
					GLPET* pNewPet = new GLPET ();
					CGetPet* pGetPet = new CGetPet ( pNewPet, 
														pINVENITEM_DEL->sItemCustom.dwPetID, 
														m_dwClientID, 
														m_dwCharID,
														pINVENITEM_DEL->wPosX,
														pINVENITEM_DEL->wPosY,
														true );
					GLDBMan* pDBMan = m_pGLGaeaServer->GetDBMan ();
					if ( pDBMan ) pDBMan->AddJob ( pGetPet );
				}
			}
			// ?���� ���?
			if ( pItem->sBasicOp.emItemType == ITEM_VEHICLE && pINVENITEM_DEL->sItemCustom.dwVehicleID != 0 )
			{
				// �?��?�� �?�� ?���� DB���� �������?�?
				GLVEHICLE* pNewVehicle = new GLVEHICLE();
				CGetVehicle* pGetVehicle = new CGetVehicle ( pNewVehicle, 
												pINVENITEM_DEL->sItemCustom.dwVehicleID, 
												m_dwClientID,
												m_dwCharID, 
												true );
				GLDBMan* pDBMan = m_pGLGaeaServer->GetDBMan ();
				if ( pDBMan ) pDBMan->AddJob ( pGetVehicle );		
			}
		}

		{
			char szTempChar[256] = {0,};
			string str;
			sprintf( szTempChar, ",[%s][%s], Deleted Item %02d_%02d, %s x(%d/%d), GenNum(%d)", m_szUID, m_szName, 
									pINVENITEM_DEL->sItemCustom.sNativeID.wMainID,
									pINVENITEM_DEL->sItemCustom.sNativeID.wSubID,
									pItem->GetName(),
									pINVENITEM_DEL->sItemCustom.wTurnNum,
									pItem->sDrugOp.wPileNum,
									pINVENITEM_DEL->sItemCustom.lnGenNum);
			str = szTempChar;

			CString strName;
			strName.Format ( "%d.csv",m_dwUserID );
			CDebugSet::ToFileWithTime ( strName.GetString(),"%s", str.c_str() );
		}

		// �?��?���� ������ ����
		m_cInventory.DeleteItem( pNetMsg->wPosX, pNetMsg->wPosY );

		MsgFB.emResult = EMGARBAGE_RESULT_FB_OK;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&MsgFB);

		// ������ ������ ����
		GLMSG::SNETPC_INVEN_DELETE NetMsg_Inven_Delete;
		NetMsg_Inven_Delete.wPosX = pNetMsg->wPosX;
		NetMsg_Inven_Delete.wPosY = pNetMsg->wPosY;
		GLGaeaServer::GetInstance().SENDTOCLIENT( m_dwClientID, &NetMsg_Inven_Delete );	
		
		m_ItemGarbagePosX = EM_INVENSIZE_X;
		m_ItemGarbagePosY = EM_INVENSIZE_Y;

	}	

	return S_OK;
}

HRESULT GLChar::MsgReqRebuildMoveItem( NET_MSG_GENERIC* nmg )
{
	GLMSG::SNET_REBUILD_MOVE_ITEM* pNetMsg = (GLMSG::SNET_REBUILD_MOVE_ITEM*)nmg;
	GLMSG::SNET_REBUILD_MOVE_ITEM NetMsg;

	m_sRebuildItem.RESET();

	if( pNetMsg->wPosX != USHRT_MAX && pNetMsg->wPosY != USHRT_MAX )
	{
		SINVENITEM* pResistItem = m_cInventory.GetItem( pNetMsg->wPosX, pNetMsg->wPosY );
		if( pResistItem )
		{
			// ���� �������?�� �?�?�� �?�?
			SITEM* pItem = GLItemMan::GetInstance().GetItem( pResistItem->sItemCustom.sNativeID );
			if( pItem && pItem->sBasicOp.emItemType == ITEM_SUIT )
			{
				// �����?�?������ �����?�?�?�� �����?�?
				if( strlen( pItem->sRandomOpt.szNAME ) > 3 )
				{
					NetMsg.wPosX = pNetMsg->wPosX;
					NetMsg.wPosY = pNetMsg->wPosY;

					m_sRebuildItem.SET( NetMsg.wPosX, NetMsg.wPosY );
				}
			}
		}
	}
	GLGaeaServer::GetInstance().SENDTOCLIENT( m_dwClientID, &NetMsg );

	// ���� ���?����
	MsgReqRebuildCostMoney();

	/*dmk14 reform*/
	m_sItemPrevCopy = SITEMCUSTOM();

	return S_OK;
}

/*dmk14 reform*/
HRESULT GLChar::MsgReqRebuildMoveItemSealed( NET_MSG_GENERIC* nmg )
{
	GLMSG::SNET_REBUILD_MOVE_ITEMSEALED* pNetMsg = (GLMSG::SNET_REBUILD_MOVE_ITEMSEALED*)nmg;
	GLMSG::SNET_REBUILD_MOVE_ITEMSEALED NetMsg;

	m_sRebuildItemSealed = NATIVEID_NULL();
	m_sItemSealed = NATIVEID_NULL();

	if( pNetMsg->sItemSeal != NATIVEID_NULL() )
	{
		SINVENITEM* pResistItem = m_cInventory.FindItem( ITEM_SEALED_CARD, pNetMsg->sItemSeal );
		if( pResistItem )
		{
			SITEM* pItem = GLItemMan::GetInstance().GetItem( pResistItem->sItemCustom.sNativeID );
			if( pItem && pItem->sBasicOp.emItemType == ITEM_SEALED_CARD )
			{
				NetMsg.sItemSeal = pNetMsg->sItemSeal;

				m_sItemSealed = pResistItem->sItemCustom.sNativeID;
				m_sRebuildItemSealed = pResistItem->sItemCustom.sNativeID;
			}
		}
	}
	GLGaeaServer::GetInstance().SENDTOCLIENT( m_dwClientID, &NetMsg );

	MsgReqRebuildCostMoney();

	return S_OK;
}

HRESULT GLChar::MsgReqRebuildCostMoney()
{
	GLMSG::SNET_REBUILD_COST_MONEY NetMsg;

	// ���� �������� �����?�?0�� �����?�?
	if( !m_sRebuildItem.VALID() )
	{
		GLGaeaServer::GetInstance().SENDTOCLIENT( m_dwClientID, &NetMsg );
		return S_OK;
	}

	// ����? ������ �����?���������?�?�?�?���� �?�����?���?��?�?
	SITEMCUSTOM sRebuildItem = GET_REBUILD_ITEM();
	SITEM* pItem = GLItemMan::GetInstance().GetItem( sRebuildItem.sNativeID );
	if( !pItem )
	{
		GLGaeaServer::GetInstance().SENDTOCLIENT( m_dwClientID, &NetMsg );
		return S_OK;
	}

	// ����? ������ �����?���������?�?�?�?���� �?�����?���?��?�?
	SRANDOM_GEN* pRANDOM_SET = GLItemMan::GetInstance().GetItemRandomOpt( sRebuildItem.sNativeID );
	if( !pRANDOM_SET )
	{
		GLGaeaServer::GetInstance().SENDTOCLIENT( m_dwClientID, &NetMsg );
		return S_OK;
	}

	m_i64RebuildCost = (LONGLONG)( pItem->sBasicOp.dwBuyPrice * pRANDOM_SET->fS_value );

	NetMsg.i64CostMoney = m_i64RebuildCost;

	GLGaeaServer::GetInstance().SENDTOCLIENT( m_dwClientID, &NetMsg );

	return S_OK;
}

HRESULT GLChar::MsgReqRebuildInputMoney( NET_MSG_GENERIC* nmg )
{
	GLMSG::SNET_REBUILD_INPUT_MONEY* pNetMsg = (GLMSG::SNET_REBUILD_INPUT_MONEY*)nmg;

	m_i64RebuildInput = (LONGLONG)max( 0, pNetMsg->i64InputMoney );
	m_i64RebuildInput = (LONGLONG)min( m_i64RebuildInput, m_lnMoney );

	pNetMsg->i64InputMoney = m_i64RebuildInput;

	GLGaeaServer::GetInstance().SENDTOCLIENT( m_dwClientID, pNetMsg );

	return S_OK;
}

HRESULT	GLChar::MsgGiveFood ( NET_MSG_GENERIC* nmg )
{
	GLMSG::SNETPET_REQ_GIVEFOOD* pNetMsg = ( GLMSG::SNETPET_REQ_GIVEFOOD* ) nmg;
	
	GLMSG::SNETPET_REQ_GIVEFOOD_FB NetMsgFB;
	SNATIVEID sNativeID;

	SINVENITEM* pInvenItem = m_cInventory.FindPosItem ( pNetMsg->wPosX, pNetMsg->wPosY );
	if ( !pInvenItem ) 
	{
		NetMsgFB.emFB = EMPET_REQ_GIVEFOOD_FB_INVALIDCARD;
		return E_FAIL;
	}

	SITEM* pItem = GLItemMan::GetInstance().GetItem ( pInvenItem->sItemCustom.sNativeID );
	if ( !pItem ) 
	{
		NetMsgFB.emFB = EMPET_REQ_GIVEFOOD_FB_INVALIDCARD;
		return E_FAIL;
	}

	// ��?�� ���� �?
	if ( pItem->sBasicOp.emItemType != ITEM_PET_CARD )	
	{
		NetMsgFB.emFB = EMPET_REQ_GIVEFOOD_FB_INVALIDCARD;
		return E_FAIL;
	}

	SITEM* pHold = GET_SLOT_ITEMDATA ( SLOT_HOLD );
	if ( !pHold ) 
	{
		NetMsgFB.emFB = EMPET_REQ_GIVEFOOD_FB_INVALIDFOOD;
		return E_FAIL;
	}

	if ( CheckCoolTime( pHold->sBasicOp.sNativeID ) ) return E_FAIL;

	// ���?���� �?
	if ( pHold->sBasicOp.emItemType != ITEM_PET_FOOD )	
	{
		NetMsgFB.emFB = EMPET_REQ_GIVEFOOD_FB_INVALIDFOOD;
		return E_FAIL;
	}

	// ������ ������ ���� ?���� �������� �?��.
	SITEM* pPutOnItem = GLItemMan::GetInstance().GetItem ( m_PutOnItems[SLOT_HOLD].sNativeID );
	if( pHold != pPutOnItem )
	{
		NetMsgFB.emFB = EMPET_REQ_GIVEFOOD_FB_INVALIDFOOD;
		return E_FAIL;
	}

	sNativeID = pHold->sBasicOp.sNativeID;

	switch ( pHold->sDrugOp.emDrug )
	{
	case ITEM_DRUG_HP:
		{
			PGLPETFIELD pMyPet = GLGaeaServer::GetInstance().GetPET ( m_dwPetGUID );

			// Logic �� ���� �??�?
			if ( pMyPet && pMyPet->m_dwPetID == pInvenItem->sItemCustom.dwPetID )
			{
				// �� ���?�?���� �?�?
				GLITEMLMT::GetInstance().ReqPetAction(	pMyPet->m_dwPetID, 
														pInvenItem->sItemCustom.sNativeID, 
														EMPET_ACTION_FOOD_BEFORE, 
														pMyPet->m_nFull );

				bool bOK = pMyPet->IncreaseFull ( pHold->sDrugOp.wCureVolume, pHold->sDrugOp.bRatio );
				if ( !bOK ) return E_FAIL;
				
				if ( pMyPet->IsValid () )	pMyPet->m_fTIMER = 0.0f;

				DoDrugSlotItem ( SLOT_HOLD );

				// �� ���?�?���� �?�?
				GLITEMLMT::GetInstance().ReqPetAction(	pMyPet->m_dwPetID, 
														pInvenItem->sItemCustom.sNativeID, 
														EMPET_ACTION_FOOD_AFTER, 
														pMyPet->m_nFull );

				// �?���?���?�?�?�?
				NetMsgFB.emFB	   = EMPET_REQ_GIVEFOOD_FB_OK;
				NetMsgFB.dwPetID   = pMyPet->m_dwPetID;
				NetMsgFB.sNativeID = sNativeID;
				NetMsgFB.nFull	   = pMyPet->m_nFull;
				GLGaeaServer::GetInstance().SENDTOCLIENT ( m_dwClientID, &NetMsgFB );
			}
			// ���� Logic �� ���� ���?�?
			else
			{
				// �� �������� ?��
				if (pInvenItem->sItemCustom.dwPetID <= 0 )
				{
					GLGaeaServer::GetInstance().GetConsoleMsg()->Write ( LOG_TEXT_CONSOLE, "Invalid ID, PetID %d dwClientID %d", 
						pInvenItem->sItemCustom.dwPetID, m_dwClientID );
					return E_FAIL;
				}

				// ���� �������� �����?�?�����?�?�?�?DB�� �����?�?�?�?
				CGetPetFull* pDbAction = new CGetPetFull ( m_dwCharID, 
														   pInvenItem->sItemCustom.dwPetID, 
														   m_dwClientID,
														   pHold->sDrugOp.wCureVolume, 
														   pHold->sDrugOp.bRatio,
														   sNativeID,
														   pNetMsg->emPetTYPE );

				GLDBMan* pDBMan = GLGaeaServer::GetInstance().GetDBMan ();
				if ( pDBMan ) pDBMan->AddJob ( pDbAction );
			}
		}
		break;

	default:
		break;
	}

	return S_OK;
}

HRESULT GLChar::MsgGetPetFullFromDB ( NET_MSG_GENERIC* nmg )
{
	GLMSG::SNETPET_REQ_GETFULL_FROMDB_FB* pIntMsg = ( GLMSG::SNETPET_REQ_GETFULL_FROMDB_FB* ) nmg;
	switch ( pIntMsg->emFB )
	{
	case EMPET_REQ_GETFULL_FROMDB_FAIL:
		{
			GLMSG::SNETPET_REQ_GIVEFOOD_FB NetMsgFB;
			NetMsgFB.emFB = EMPET_REQ_GETFULL_FROMDB_FAIL;
			GLGaeaServer::GetInstance().SENDTOCLIENT ( m_dwClientID, &NetMsgFB );
		}
		break;

	case EMPET_REQ_GETFULL_FROMDB_OK:
		{
			//	�?�?�� ������ ?���?�?
			//	�������� �?�� ��? �?�?
			SITEM* pHold = GET_SLOT_ITEMDATA ( SLOT_HOLD );
			if ( !pHold ) 
			{
				GLGaeaServer::GetInstance().GetConsoleMsg()->Write ( LOG_TEXT_CONSOLE, 
					"Pet Give Full Error CharID : %d", m_dwCharID );
					
				return E_FAIL;
			}

			if (  pHold->sBasicOp.emItemType != ITEM_PET_FOOD || pHold->sBasicOp.sNativeID != pIntMsg->sNativeID ) 
			{
				GLGaeaServer::GetInstance().GetConsoleMsg()->Write ( LOG_TEXT_CONSOLE, 
					"Pet Give Full Error CharID : %d, Item %d/%d", m_dwCharID,
					pHold->sBasicOp.sNativeID.wMainID, pHold->sBasicOp.sNativeID.wSubID  );
					
				return E_FAIL;

			}

			// �� ������ ���� �?�?
			GLITEMLMT::GetInstance().ReqPetAction(	pIntMsg->dwPetID, 
													pIntMsg->sNativeID,
													EMPET_ACTION_FOOD_BEFORE, 
													pIntMsg->nFull );

			int nFull = pIntMsg->nFull;
			int nMaxFull = GLCONST_PET::pGLPET[pIntMsg->emType]->m_nFull;
			if ( nFull >= nMaxFull ) break;

			if ( pIntMsg->bRatio )
			{
				nFull += ( nMaxFull*pIntMsg->wCureVolume )/100;
				if ( nFull > nMaxFull ) nFull = nMaxFull;
			}
			else
			{
				nFull += pIntMsg->wCureVolume;
				if ( nFull > nMaxFull ) nFull = nMaxFull;
			}

			CSetPetFull* pDbAction = new CSetPetFull( m_dwCharID, pIntMsg->dwPetID, nFull );
			GLDBMan* pDbMan = GLGaeaServer::GetInstance().GetDBMan ();
			if ( pDbMan ) pDbMan->AddJob ( pDbAction );
			DoDrugSlotItem ( SLOT_HOLD );

			// �� ������ ���� �?�?
			GLITEMLMT::GetInstance().ReqPetAction(	pIntMsg->dwPetID,
													pIntMsg->sNativeID,
													EMPET_ACTION_FOOD_AFTER,
													nFull );

			GLMSG::SNETPET_REQ_GIVEFOOD_FB NetMsgFB;
			NetMsgFB.emFB	   = EMPET_REQ_GIVEFOOD_FB_OK;
			NetMsgFB.dwPetID   = pIntMsg->dwPetID;
			NetMsgFB.sNativeID = pIntMsg->sNativeID;
			NetMsgFB.nFull	   = nFull;
			GLGaeaServer::GetInstance().SENDTOCLIENT ( m_dwClientID, &NetMsgFB );
		}
	}

	return S_OK;
}

HRESULT GLChar::MsgReqMGameOddEvenEvent( NET_MSG_GENERIC* nmg )
{
	GLMSG::SNETPC_MGAME_ODDEVEN* pNetMsg = ( GLMSG::SNETPC_MGAME_ODDEVEN* )nmg;
	GLMSG::SNETPC_MGAME_ODDEVEN_FB NetMsgFB;

	// ?�����NPC ��?�� �?
	PGLCROW pCrow = m_pLandMan->GetCrow ( pNetMsg->dwNPCID );
	if ( !pCrow )
	{
		NetMsgFB.emResult = EMMGAME_ODDEVEN_FB_FAIL;
		GLGaeaServer::GetInstance().SENDTOCLIENT( m_dwClientID, &NetMsgFB );

		return E_FAIL;
	}

	float fDist = D3DXVec3Length ( &D3DXVECTOR3(m_vPos-pCrow->GetPosition()) );
	float fTalkRange = (float) (pCrow->GetBodyRadius() + GETBODYRADIUS() + 30);
	float fTalkableDis = fTalkRange + 20;

	// ?�����NPC ���?�?
	if ( fDist>fTalkableDis )
	{
		NetMsgFB.emResult = EMMGAME_ODDEVEN_FB_FAIL;
		GLGaeaServer::GetInstance().SENDTOCLIENT( m_dwClientID, &NetMsgFB );

		return E_FAIL;
	}

	switch( pNetMsg->emEvent )
	{
	case EMMGAME_ODDEVEN_OK:		return MGOddEvenOK(pNetMsg);
	case EMMGAME_ODDEVEN_CANCEL:	return MGOddEvenCANCEL(pNetMsg);
	case EMMGAME_ODDEVEN_SELECT:	return MGOddEvenSelect(pNetMsg);
	case EMMGAME_ODDEVEN_AGAIN_OK:	return MGOddEvenAGAIN(pNetMsg);
	case EMMGAME_ODDEVEN_SHUFFLE:	return MGOddEvenShuffle(pNetMsg);
	case EMMGAME_ODDEVEN_FINISH:	return MGOddEvenFinish(pNetMsg);
	default:
		{
			// ������ �?�?�� �??�?���� ���?
			NetMsgFB.emResult = EMMGAME_ODDEVEN_FB_FAIL;
			GLGaeaServer::GetInstance().SENDTOCLIENT( m_dwClientID, &NetMsgFB );

			return S_FALSE;
		}
		break;
	}

	return S_OK;
}


HRESULT GLChar::MsgReqItemMix( NET_MSG_GENERIC* nmg )
{
	GLMSG::SNET_INVEN_ITEM_MIX* pNetMsg = (GLMSG::SNET_INVEN_ITEM_MIX*)nmg;
	GLMSG::SNET_INVEN_ITEM_MIX_FB	NetMsgFB;

	/*product item, Juver, 2017/10/18 */
	//cannot use item-mix when product feature is on
	if ( RANPARAM::bFeatureProduct )
	{
		CDebugSet::ToFileWithTime ( "_itemmix_reject.txt", "REJECT reason=feature_product_on char=%u key=%u", (unsigned)m_dwCharID, (unsigned)pNetMsg->dwKey );
		NetMsgFB.emFB = EMITEM_MIX_FB_NOMIX;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgFB);
		return E_FAIL;
	}

	SINVENITEM* pInvenItem[ITEMMIX_ITEMNUM];
	/*ufdev itemmix 2026*/
	for ( int i = 0; i < ITEMMIX_ITEMNUM; ++i )
		pInvenItem[i] = NULL;

	//	NPC
	PGLCROW pCrow = m_pLandMan->GetCrow ( pNetMsg->dwNpcID );
	if ( !pCrow )
	{
		CDebugSet::ToFileWithTime ( "_itemmix_reject.txt", "REJECT reason=npc_missing char=%u key=%u npc=%u", (unsigned)m_dwCharID, (unsigned)pNetMsg->dwKey, (unsigned)pNetMsg->dwNpcID );
		NetMsgFB.emFB = EMITEM_MIX_FB_NONPC;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgFB);
		return E_FAIL;
	}

	float fDist = D3DXVec3Length ( &D3DXVECTOR3(m_vPos-pCrow->GetPosition()) );
	float fTalkRange = (float) (pCrow->GetBodyRadius() + GETBODYRADIUS() + 30);
	float fTalkableDis = fTalkRange + 20;

	if ( fDist>fTalkableDis )
	{
		CDebugSet::ToFileWithTime ( "_itemmix_reject.txt", "REJECT reason=npc_too_far char=%u key=%u dist=%.1f max=%.1f", (unsigned)m_dwCharID, (unsigned)pNetMsg->dwKey, fDist, fTalkableDis );
		NetMsgFB.emFB = EMITEM_MIX_FB_NONPC;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgFB);
		return E_FAIL;
	}

	//	item mix data
	const ITEM_MIX* pItemMix = GLItemMixMan::GetInstance().GetItemMix( pNetMsg->dwKey );
	if ( !pItemMix ) 
	{
		CDebugSet::ToFileWithTime ( "_itemmix_reject.txt", "REJECT reason=recipe_key_not_found_on_server char=%u key=%u", (unsigned)m_dwCharID, (unsigned)pNetMsg->dwKey );
		NetMsgFB.emFB = EMITEM_MIX_FB_NOMIX;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgFB);
		return E_FAIL;
	}

	//	money
	if( m_lnMoney < pItemMix->dwPrice )
	{
		CDebugSet::ToFileWithTime ( "_itemmix_reject.txt", "REJECT reason=no_money char=%u key=%u price=%u money=%u", (unsigned)m_dwCharID, (unsigned)pNetMsg->dwKey, (unsigned)pItemMix->dwPrice, (unsigned)m_lnMoney );
		NetMsgFB.emFB = EMITEM_MIX_FB_NOMONEY;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgFB);
		return E_FAIL;
	}

	//	get inventory items
	for ( int i =0; i < ITEMMIX_ITEMNUM; ++i ) 
	{
		if( !pNetMsg->sInvenPos[i].VALID() ) continue;
		
		pInvenItem[i] = m_cInventory.GetItem ( pNetMsg->sInvenPos[i].wPosX, pNetMsg->sInvenPos[i].wPosY );
		if ( !pInvenItem[i] ) 
		{
			CDebugSet::ToFileWithTime ( "_itemmix_reject.txt", "REJECT reason=inventory_slot_empty char=%u key=%u slot=%d", (unsigned)m_dwCharID, (unsigned)pNetMsg->dwKey, i );
			NetMsgFB.emFB = EMITEM_MIX_FB_NOITEM;
			GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgFB);
			return E_FAIL;
		}

		SITEM* pItem = GLItemMan::GetInstance().GetItem( pInvenItem[i]->sItemCustom.sNativeID );

		if ( !pItem ) 
		{
			CDebugSet::ToFileWithTime ( "_itemmix_reject.txt", "REJECT reason=item_data_missing char=%u key=%u slot=%d", (unsigned)m_dwCharID, (unsigned)pNetMsg->dwKey, i );
			NetMsgFB.emFB = EMITEM_MIX_FB_NOITEM;
			GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgFB);
			return E_FAIL;
		}
	}

	/*ufdev itemmix fix*/
	// Every reject / roll below is written to _itemmix_reject.txt for diagnosis.
	// Item-mix is checked only against the recipe in ItemMix data. The hard-coded Global260 /
	// armor-reward recipe tables are no longer applied here, so edited recipes work.

	//	check required amount
	/*ufdev itemmix fix*/
	for ( int i =0; i < ITEMMIX_ITEMNUM; ++i ) 
	{
		if ( pItemMix->sMeterialItem[i].sNID == NATIVEID_NULL() )
		{
			// an item sent for an empty recipe slot would be consumed below, so refuse it
			if ( pInvenItem[i] )
			{
				CDebugSet::ToFileWithTime ( "_itemmix_reject.txt", "REJECT reason=item_in_unused_slot char=%u key=%u slot=%d", (unsigned)m_dwCharID, (unsigned)pNetMsg->dwKey, i );
				NetMsgFB.emFB = EMITEM_MIX_FB_NOMIX;
				GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgFB);
				return E_FAIL;
			}
			continue;
		}

		// required material not supplied in this slot (was a NULL dereference)
		if ( !pInvenItem[i] )
		{
			CDebugSet::ToFileWithTime ( "_itemmix_reject.txt", "REJECT reason=material_missing char=%u key=%u slot=%d need=%d.%d x%u", (unsigned)m_dwCharID, (unsigned)pNetMsg->dwKey, i, (int)pItemMix->sMeterialItem[i].sNID.wMainID, (int)pItemMix->sMeterialItem[i].sNID.wSubID, (unsigned)pItemMix->sMeterialItem[i].nNum );
			NetMsgFB.emFB = EMITEM_MIX_FB_NOMIXNUM;
			GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgFB);
			return E_FAIL;
		}

		// the supplied item must be the recipe material, and one stack cannot fill two slots
		bool bBadInput = ( pInvenItem[i]->sItemCustom.sNativeID != pItemMix->sMeterialItem[i].sNID );
		for ( int j = 0; j < i && !bBadInput; ++j )
			if ( pInvenItem[j] == pInvenItem[i] ) bBadInput = true;
		if ( bBadInput )
		{
			CDebugSet::ToFileWithTime ( "_itemmix_reject.txt", "REJECT reason=wrong_item_or_duplicate_stack char=%u key=%u slot=%d need=%d.%d have=%d.%d", (unsigned)m_dwCharID, (unsigned)pNetMsg->dwKey, i, (int)pItemMix->sMeterialItem[i].sNID.wMainID, (int)pItemMix->sMeterialItem[i].sNID.wSubID, (int)pInvenItem[i]->sItemCustom.sNativeID.wMainID, (int)pInvenItem[i]->sItemCustom.sNativeID.wSubID );
			NetMsgFB.emFB = EMITEM_MIX_FB_NOMIX;
			GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgFB);
			return E_FAIL;
		}

		if ( pItemMix->sMeterialItem[i].nNum != pInvenItem[i]->sItemCustom.wTurnNum )
		{
			CDebugSet::ToFileWithTime ( "_itemmix_reject.txt", "REJECT reason=amount_not_equal char=%u key=%u slot=%d item=%d.%d need=%u have=%u", (unsigned)m_dwCharID, (unsigned)pNetMsg->dwKey, i, (int)pItemMix->sMeterialItem[i].sNID.wMainID, (int)pItemMix->sMeterialItem[i].sNID.wSubID, (unsigned)pItemMix->sMeterialItem[i].nNum, (unsigned)pInvenItem[i]->sItemCustom.wTurnNum );
			NetMsgFB.emFB = EMITEM_MIX_FB_NOMIXNUM;
			GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgFB);
			return E_FAIL;
		}	
	}

	//	result item data
	SITEM* pItemResult = GLItemMan::GetInstance().GetItem( pItemMix->sResultItem.sNID );
	if ( !pItemResult ) 
	{
		CDebugSet::ToFileWithTime ( "_itemmix_reject.txt", "REJECT reason=result_item_data_missing char=%u key=%u result=%d.%d", (unsigned)m_dwCharID, (unsigned)pNetMsg->dwKey, (int)pItemMix->sResultItem.sNID.wMainID, (int)pItemMix->sResultItem.sNID.wSubID );
		NetMsgFB.emFB = EMITEM_MIX_FB_NOITEM;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgFB);
		return E_FAIL;
	}

	WORD wInsertPosX, wInsertPosY;
	BOOL bOk = m_cInventory.FindInsrtable ( pItemResult->sBasicOp.wInvenSizeX, pItemResult->sBasicOp.wInvenSizeY, wInsertPosX, wInsertPosY );
	if ( !bOk )
	{
		CDebugSet::ToFileWithTime ( "_itemmix_reject.txt", "REJECT reason=inventory_full char=%u key=%u", (unsigned)m_dwCharID, (unsigned)pNetMsg->dwKey );
		NetMsgFB.emFB = EMITEM_MIX_FB_NOINVEN;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgFB);
		return E_FAIL;
	}

	//	subtract money
	if ( pItemMix->dwPrice > 0 )
	{
		CheckMoneyUpdate( m_lnMoney, pItemMix->dwPrice, FALSE, "ITEM_MIX" );
		m_bMoneyUpdate = TRUE;

		m_lnMoney -= pItemMix->dwPrice;

		GLMSG::SNETPC_UPDATE_MONEY NetMsgMoney;
		NetMsgMoney.lnMoney = m_lnMoney;
		GLGaeaServer::GetInstance().SENDTOCLIENT( m_dwClientID, &NetMsgMoney );
	}

	/*ufdev itemmix 2026*/
	float fRate = (float)pItemMix->dwRate;
	BOOL bSuccess = RANDOM_GEN( fRate );

	GLMSG::SNETPC_INVEN_DELETE NetMsg_Inven_Delete;

	/*ufdev itemmix 2026*/
	for ( int i =0; i < ITEMMIX_ITEMNUM; ++i )
	{
		if( !pNetMsg->sInvenPos[i].VALID() ) continue;
		if ( !pInvenItem[i] ) continue;

		if ( !bSuccess && pItemMix->sMeterialItem[i].bKeepOnFail )
			continue;

		GLITEMLMT::GetInstance().ReqItemRoute( pInvenItem[i]->sItemCustom, ID_CHAR, m_dwCharID, ID_CHAR, 0, 
			EMITEM_ROUTE_ITEMMIX, pInvenItem[i]->sItemCustom.wTurnNum );
		
		m_cInventory.DeleteItem( pInvenItem[i]->wPosX, pInvenItem[i]->wPosY );
		
		NetMsg_Inven_Delete.wPosX = pNetMsg->sInvenPos[i].wPosX;
		NetMsg_Inven_Delete.wPosY = pNetMsg->sInvenPos[i].wPosY;
		GLGaeaServer::GetInstance().SENDTOCLIENT( m_dwClientID, &NetMsg_Inven_Delete );	
	}

	/*ufdev itemmix 2026*/
	CDebugSet::ToFileWithTime ( "_itemmix_reject.txt", "ROLL char=%u key=%u rate=%u success=%d result=%d.%d", (unsigned)m_dwCharID, (unsigned)pNetMsg->dwKey, (unsigned)pItemMix->dwRate, (int)bSuccess, (int)pItemMix->sResultItem.sNID.wMainID, (int)pItemMix->sResultItem.sNID.wSubID );

	if ( !bSuccess )
	{
		NetMsgFB.emFB = EMITEM_MIX_FB_FAIL;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgFB);

		// ===== Global Chat + Notify (FAIL) =====
		{
			CString str;
			str.Format( "#INTEXT:ITEM_MIX_GLOBAL_FAIL#%s\t%s\t%d\t%u",
				m_szName,
				pItemResult ? pItemResult->GetName() : "Unknown",
				(int)pItemMix->sResultItem.nNum,
				(unsigned)pItemMix->dwRate);

			// 1) Global Chat
			{
				GLMSG::SNET_SERVER_GENERALCHAT msgChat;
				msgChat.bNotify = FALSE; // ?��
				msgChat.iColor  = 0;
				msgChat.SETTEXT( str.GetString() );
				GLGaeaServer::GetInstance().SENDTOAGENT( &msgChat );
			}

			// 2) Notify (Color)
			{
				GLMSG::SNET_SERVER_GENERALCHAT msgNotice;
				msgNotice.bNotify = TRUE; // ��?����
				msgNotice.iColor  = 10;   // 10 = RED
				msgNotice.SETTEXT( str.GetString() );
				GLGaeaServer::GetInstance().SENDTOAGENT( &msgNotice );
			}
		}
		// =======================================

		return S_OK;
	}

	//	create result item
	SITEMCUSTOM sITEM_NEW;
	sITEM_NEW.sNativeID = pItemMix->sResultItem.sNID;
	sITEM_NEW.cDAMAGE = pItemMix->cDAMAGE;
	sITEM_NEW.cDEFENSE = pItemMix->cDEFENSE;
	sITEM_NEW.cRESIST_FIRE = pItemMix->cRESIST_FIRE;
	sITEM_NEW.cRESIST_ICE = pItemMix->cRESIST_ICE;
	sITEM_NEW.cRESIST_ELEC = pItemMix->cRESIST_ELEC;
	sITEM_NEW.cRESIST_POISON = pItemMix->cRESIST_POISON;
	sITEM_NEW.cRESIST_SPIRIT = pItemMix->cRESIST_SPIRIT;

	sITEM_NEW.tBORNTIME = CTime::GetCurrentTime().GetTime();
	sITEM_NEW.wTurnNum = pItemMix->sResultItem.nNum;
	sITEM_NEW.cGenType = EMGEN_ITEMMIX;
	sITEM_NEW.cChnID = (BYTE)m_pGLGaeaServer->GetServerChannel();
	sITEM_NEW.cFieldID = (BYTE)m_pGLGaeaServer->GetFieldSvrID();
	sITEM_NEW.lnGenNum = GLITEMLMT::GetInstance().RegItemGen ( sITEM_NEW.sNativeID, (EMITEMGEN)sITEM_NEW.cGenType );

	/*item color, Juver, 2018/01/08 */
	SITEM* pitem_data_check = GLItemMan::GetInstance().GetItem( sITEM_NEW.sNativeID );
	if ( pitem_data_check && pitem_data_check->sBasicOp.bItemColor )
	{
		sITEM_NEW.wColor1 = pitem_data_check->sBasicOp.wItemColor1;
		sITEM_NEW.wColor2 = pitem_data_check->sBasicOp.wItemColor2;
	}

	//	random option
	if ( pItemMix->bGenerateRandomValue )
	{
		if( sITEM_NEW.GENERATE_RANDOM_OPT() )
		{
			GLITEMLMT::GetInstance().ReqRandomItem( sITEM_NEW );
		}
	}
	
	//	insert to inventory
	m_cInventory.InsertItem ( sITEM_NEW, wInsertPosX, wInsertPosY );
	SINVENITEM *pINSERT_ITEM = m_cInventory.GetItem ( wInsertPosX, wInsertPosY );

	if ( !pINSERT_ITEM )
	{
		NetMsgFB.emFB = EMITEM_MIX_FB_FAIL;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgFB);
		return E_FAIL;
	}

	GLITEMLMT::GetInstance().ReqItemRoute ( pINSERT_ITEM->sItemCustom, ID_CHAR, 0, ID_CHAR, m_dwCharID, 
		EMITEM_ROUTE_ITEMMIX, pINSERT_ITEM->sItemCustom.wTurnNum );

	//	send insert packet
	GLMSG::SNETPC_INVEN_INSERT NetMsg_Inven;
	NetMsg_Inven.Data = *pINSERT_ITEM;
	GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsg_Inven);

	//	send result feedback
	NetMsgFB.emFB = EMITEM_MIX_FB_OK;
	NetMsgFB.sNativeID	= pINSERT_ITEM->sItemCustom.sNativeID;
	NetMsgFB.wTurnNum = pINSERT_ITEM->sItemCustom.wTurnNum;
	GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgFB);

	// ===== Global Chat + Notify (SUCCESS) =====
	{
		CString str;
		str.Format( "#INTEXT:ITEM_MIX_GLOBAL_OK#%s\t%s\t%d\t%u",
			m_szName,
			pItemResult ? pItemResult->GetName() : "Unknown",
			(int)pItemMix->sResultItem.nNum,
			(unsigned)pItemMix->dwRate);

		// 1) Global Chat
		{
			GLMSG::SNET_SERVER_GENERALCHAT msgChat;
			msgChat.bNotify = FALSE; // ?��
			msgChat.iColor  = 0;
			msgChat.SETTEXT( str.GetString() );
			GLGaeaServer::GetInstance().SENDTOAGENT( &msgChat );
		}

		// 2) Notify (Color)
		{
			GLMSG::SNET_SERVER_GENERALCHAT msgNotice;
			msgNotice.bNotify = TRUE; // ��?����
			msgNotice.iColor  = 9;    // 9 = GREEN_WOW
			msgNotice.SETTEXT( str.GetString() );
			GLGaeaServer::GetInstance().SENDTOAGENT( &msgNotice );
		}
	}
	// ==========================================

	/*activity system, Juver, 2017/11/03 */
	DoActivityTakeItem( sITEM_NEW.sNativeID, sITEM_NEW.wTurnNum );
	
	return S_OK;
}



HRESULT GLChar::MsgReqInvenSort(NET_MSG_GENERIC* nmg)
{
	m_cInventory.SortItem();

	return S_OK;
}

/*Codex System, Jhoniex 2/14/2024 */
HRESULT GLChar::MsgReqRegisterCodex ( NET_MSG_GENERIC* nmg )
{
	if ( !IsValidBody() )	return E_FAIL;

	GLMSG::SNET_REGISTER_CODEX *pNetMsg = (GLMSG::SNET_REGISTER_CODEX *) nmg;

	GLMSG::SNET_REGISTER_CODEX_FB NetMsgFB;

	WORD wPosX;
	WORD wPosY;

	SINVENITEM* pInvenItem = m_cInventory.FindItem ( pNetMsg->sItemID, pNetMsg->wGrade, pNetMsg->wQuantity);
	if ( !pInvenItem )
	{
		NetMsgFB.emFB = EMREQ_REGISTER_CODEX_FB_NOITEM;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgFB);
		return E_FAIL;
	}

	wPosX = pInvenItem->wPosX;
	wPosY = pInvenItem->wPosY;

	SITEM* pItem = GLItemMan::GetInstance().GetItem ( pInvenItem->sItemCustom.sNativeID );
	if ( !pItem )
	{
		NetMsgFB.emFB = EMREQ_REGISTER_CODEX_FB_NOBOX;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgFB);
		return E_FAIL;
	}
	
	BYTE cGRADE = pInvenItem->sItemCustom.GETGRADE ( EMGRINDING_NONE );
	
	bool bReturn = false;
	
	SCODEX_CHAR_DATA_MAP_ITER iter_codex_done = m_mapCodexDone.find( pNetMsg->sActivityID );
	if ( iter_codex_done != m_mapCodexDone.end() )
	{
		NetMsgFB.emFB = EMREQ_REGISTER_CODEX_FB_INVALIDITEM;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgFB);
		return E_FAIL;
	}
	
	SCODEX_CHAR_DATA_MAP_ITER iter_codex_prog = m_mapCodexProg.find( pNetMsg->sActivityID );
	if ( iter_codex_prog != m_mapCodexProg.end() )
	{
		SCODEX_CHAR_DATA& scodex_char_data = (*iter_codex_prog).second;
		
		if ( scodex_char_data.sidProgressItem1 == pNetMsg->sItemID )
		{
			if ( scodex_char_data.dwProgressItemDone1 == 1 )
			{
				bReturn = true;
			}
		}
		if ( scodex_char_data.sidProgressItem2 == pNetMsg->sItemID )
		{
			if ( scodex_char_data.dwProgressItemDone2 == 1 )
			{
				bReturn = true;
			}
		}
		if ( scodex_char_data.sidProgressItem3 == pNetMsg->sItemID )
		{
			if ( scodex_char_data.dwProgressItemDone3 == 1 )
			{
				bReturn = true;
			}
		}
		if ( scodex_char_data.sidProgressItem4 == pNetMsg->sItemID )
		{
			if ( scodex_char_data.dwProgressItemDone4 == 1 )
			{
				bReturn = true;
			}
		}
		if ( scodex_char_data.sidProgressItem5 == pNetMsg->sItemID )
		{
			if ( scodex_char_data.dwProgressItemDone5 == 1 )
			{
				bReturn = true;
			}
		}
	}
	
	if ( bReturn ) 
	{
		NetMsgFB.emFB = EMREQ_REGISTER_CODEX_FB_INVALIDITEM;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgFB);
		return E_FAIL;
	}
	
	DoCodexRegisterItem( pNetMsg->sItemID, pNetMsg->sActivityID, pNetMsg->wQuantity, cGRADE );
	/*{
		NetMsgFB.emFB = EMREQ_REGISTER_CODEX_FB_NOBOX;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgFB);
		return E_FAIL;
	}*/

	//	���� ���� �?�?
	GLITEMLMT::GetInstance().ReqItemRoute ( pInvenItem->sItemCustom, ID_CHAR, m_dwCharID, ID_CHAR, 0, EMITEM_ROUTE_DELETE, pInvenItem->sItemCustom.wTurnNum );

	//	Note : ���� ������ ����.
	//
	m_cInventory.DeleteItem ( wPosX, wPosY );

	//	[�??���? �?? ������ ����.
	GLMSG::SNETPC_INVEN_DELETE NetMsg_Inven_Delete;
	NetMsg_Inven_Delete.wPosX = wPosX;
	NetMsg_Inven_Delete.wPosY = wPosY;
	GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsg_Inven_Delete);

	//	Note : ���?�?���������� ������.
	//
	NetMsgFB.emFB = EMREQ_REGISTER_CODEX_FB_OK;
	GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&NetMsgFB);

	return S_OK;
}


HRESULT GLChar::MsgReqMonsterHuntReset ( NET_MSG_GENERIC* nmg )
{
	if (!nmg || nmg->dwSize != sizeof(GLMSG::SNETPC_MONSTER_HUNT_RESET_REQ) || (!GLMonsterHuntField::GetInstance().IsEnabled() || !GLMonsterHuntField::GetInstance().IsDailyPartyMode())) return S_FALSE;
	GLMSG::SNETPC_MONSTER_HUNT_RESET_FB fb;
	if ( !IsValidBody() || !nmg ) { GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&fb); return E_FAIL; }
	GLMSG::SNETPC_MONSTER_HUNT_RESET_REQ* req=(GLMSG::SNETPC_MONSTER_HUNT_RESET_REQ*)nmg;
	SINVENITEM* pInven=m_cInventory.GetItem(req->wPosX,req->wPosY);
	SNATIVEID resetCard=GLMonsterHuntField::GetInstance().m_sResetCard;
	if ( !resetCard.IsValidNativeID() || !pInven || pInven->sItemCustom.sNativeID!=resetCard )
	{
		fb.byResult=3;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&fb);
		return E_FAIL;
	}

	GLDBMan* pDB=GLGaeaServer::GetInstance().GetDBMan();
	int nResult=pDB ? pDB->MonsterHuntResetDaily(m_dwUserID,GLMonsterHuntField::GetInstance().m_byDailyResetLimit,GLMonsterHuntField::GetInstance().m_bResetUnlimited):DB_ERROR;
	if ( nResult!=1 )
	{
		fb.byResult=(nResult==0)?2:4;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&fb);
		return E_FAIL;
	}

	SITEMCUSTOM routeItem=pInven->sItemCustom;
	if ( pInven->sItemCustom.wTurnNum>0 ) --pInven->sItemCustom.wTurnNum;
	SetInventoryDirty();
	GLITEMLMT::GetInstance().ReqItemRoute(routeItem,ID_CHAR,m_dwCharID,ID_CHAR,0,EMITEM_ROUTE_DELETE,1);
	if ( pInven->sItemCustom.wTurnNum==0 )
	{
		m_cInventory.DeleteItem(req->wPosX,req->wPosY);
		SetInventoryDirty();
		GLMSG::SNETPC_INVEN_DELETE del;
		del.wPosX=req->wPosX; del.wPosY=req->wPosY;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&del);
	}
	else
	{
		GLMSG::SNETPC_INVEN_DRUG_UPDATE update;
		update.wPosX=req->wPosX; update.wPosY=req->wPosY;
		update.wTurnNum=pInven->sItemCustom.wTurnNum;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&update);
	}
	fb.byResult=1;
	GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&fb);
	return S_OK;
}

HRESULT GLChar::MsgReqAbyssInvasionReset ( NET_MSG_GENERIC* nmg )
{
	if (!nmg || nmg->dwSize != sizeof(GLMSG::SNETPC_ABYSS_RESET_REQ) || !RANPARAM::bFeatureDungeon || !RANPARAM::bFeatureAbyssInvasion) return S_FALSE;
	GLMSG::SNETPC_ABYSS_RESET_FB fb;
	if ( !IsValidBody() || !nmg )
	{
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&fb);
		return E_FAIL;
	}

	GLMSG::SNETPC_ABYSS_RESET_REQ* req=(GLMSG::SNETPC_ABYSS_RESET_REQ*)nmg;
	SINVENITEM* pInven=m_cInventory.GetItem(req->wPosX,req->wPosY);
    GLAbyssInvasion config;
    if (!config.Load("AbyssInvasion.ini") || !config.IsEnabled())
    {
        fb.byResult=5;
        CDebugSet::ToFileWithTime("_dungeon_config.txt","Reset denied user:%u char:%u reason=config-load-or-disabled base:%s",
            m_dwUserID,m_dwCharID,GLOGIC::GetServerPath());
        GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&fb);
        return E_FAIL;
    }
    if (!pInven || pInven->sItemCustom.sNativeID!=config.m_sResetCard)
	{
		fb.byResult=3;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&fb);
		return E_FAIL;
	}

	GLDBMan* pDB=GLGaeaServer::GetInstance().GetDBMan();
	int nResult=pDB ? pDB->AbyssInvasionResetDaily(m_dwUserID,config.m_byDailyResetLimit,config.m_bResetUnlimited):DB_ERROR;
	CDebugSet::ToFileWithTime("_abyssinvasion.txt","Field reset card user:%u char:%u item:%u,%u result:%d",
		m_dwUserID,m_dwCharID,config.m_sResetCard.wMainID,config.m_sResetCard.wSubID,nResult);
	if ( nResult!=1 )
	{
		fb.byResult=(nResult==0)?2:4;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&fb);
		return E_FAIL;
	}

	SITEMCUSTOM routeItem=pInven->sItemCustom;
	if ( pInven->sItemCustom.wTurnNum>0 ) --pInven->sItemCustom.wTurnNum;
	SetInventoryDirty();
	GLITEMLMT::GetInstance().ReqItemRoute(routeItem,ID_CHAR,m_dwCharID,ID_CHAR,0,EMITEM_ROUTE_DELETE,1);
	if ( pInven->sItemCustom.wTurnNum==0 )
	{
		m_cInventory.DeleteItem(req->wPosX,req->wPosY);
		SetInventoryDirty();
		GLMSG::SNETPC_INVEN_DELETE del;
		del.wPosX=req->wPosX; del.wPosY=req->wPosY;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&del);
	}
	else
	{
		GLMSG::SNETPC_INVEN_DRUG_UPDATE update;
		update.wPosX=req->wPosX; update.wPosY=req->wPosY;
		update.wTurnNum=pInven->sItemCustom.wTurnNum;
		GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&update);
	}
	fb.byResult=1;
	GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID,&fb);
	return S_OK;
}
