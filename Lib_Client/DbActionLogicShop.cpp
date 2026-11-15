#include "stdafx.h"
#include "./DbActionLogic.h"

#include "./G-Logic/GLChar.h"
#include "./G-Logic/GLGaeaServer.h"

#include "../Lib_Network/s_CFieldServer.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

/**
* Shop ���� ������ �������� �����´�.
* ������ �������� ������ ���� �� �� �ִ� �������� �ƴϴ�.
* �������� ���������� ������ ������ �� �ִ��� �ٽ� Ȯ���ؾ� �Ѵ�.
* ���� ���� ���ſ� ��� �� ���ӳ� ĳ������ ����ȭ ����.
*/
CGetPurchaseItem::CGetPurchaseItem(
	CString strUID,
	DWORD dwCharID )
{
    m_strUID = strUID;
	m_dwCharID = dwCharID;
}

int CGetPurchaseItem::Execute(
	CServer* pServer )
{
    m_pDbManager->GetPurchaseItem( m_strUID, m_vItem );

	PGLCHAR pChar = GLGaeaServer::GetInstance().GetCharID( m_dwCharID );
	if ( pChar )
	{
		pChar->SETSHOPPURCHASE( m_vItem );
		pChar->SENDBOXITEMINFO();
	}
	
    return NET_OK;
}

/**
 * ������ ������ �� �ִ� ��ǰ���� Ȯ���Ѵ�.
 * �Է°�
 * nFlag (0 : ����, 1 : ���ſϷ�, 2 : ������ҽ�û, 3 : �������ó��)
 * ��°�
 * 1 : �������� ����
 * �̿��ǰ� : �������� ����
 */
CSetPurchaseItem::CSetPurchaseItem(
	CString strPurKey,
	int nFlag )
{
    m_strPurKey = strPurKey;
    m_nFlag = nFlag;
}

int CSetPurchaseItem::Execute(
	CServer* pServer )
{
    return m_pDbManager->SetPurchaseItem( m_strPurKey, m_nFlag );
}

/**
*	������ �������� �κ��� �ֱ⿡ �������� ��� flag ����.
*/
CPurchaseItem_Restore::CPurchaseItem_Restore(CString key, DWORD client, DWORD user, DWORD character, DWORD pos, DWORD token)
    : m_strPurKey(key), m_client(client), m_user(user), m_character(character), m_pos(pos), m_token(token)
{
}

int CPurchaseItem_Restore::Execute(CServer* server)
{
    int result = m_pDbManager->SetPurchaseItem(m_strPurKey, 0);
    CDebugSet::ToFileWithTime("ShopClaim.log", "RESTORE_DB purchase:%s result:%d", m_strPurKey.GetString(), result);
    if (server && m_client != UINT_MAX)
    {
        GLMSG::SNET_CHARGED_ITEM2_INVEN msg;
        msg.dwUserID = m_user;
        msg.dwCharID = m_character;
        msg.dwClaimToken = m_token;
        msg.dwInvenPos = m_pos;
        msg.nResult = result == 1 ? 2 : 3;
        StringCchCopy(msg.szPurKey, PURKEY_LENGTH+1, m_strPurKey.GetString());
        reinterpret_cast<CFieldServer*>(server)->InsertMsg(m_client, (char*)&msg);
    }
    return result;
}

CPurchaseItem_Get::CPurchaseItem_Get(DWORD client, DWORD user, CString key,
    SNATIVEID item, DWORD pos, DWORD character, DWORD token)
    : m_dwClient(client), m_dwUserID(user), m_strPurKey(key), m_nidITEM(item),
      m_dwInvenPos(pos), m_dwCharID(character), m_claimToken(token)
{
}

int CPurchaseItem_Get::Execute(CServer* server)
{
    if (!server) return DB_ERROR;
    int result = m_pDbManager->SetPurchaseItem(m_strPurKey, 1);
    GLMSG::SNET_CHARGED_ITEM2_INVEN msg;
    msg.dwUserID = m_dwUserID;
    msg.dwCharID = m_dwCharID;
    msg.dwClaimToken = m_claimToken;
    msg.nidITEM = m_nidITEM;
    msg.dwInvenPos = m_dwInvenPos;
    msg.nResult = result == 1 ? 1 : 0;
    StringCchCopy(msg.szPurKey, PURKEY_LENGTH+1, m_strPurKey.GetString());
    if (reinterpret_cast<CFieldServer*>(server)->InsertMsg(m_dwClient, (char*)&msg) == NET_ERROR)
    {
        // Nothing reached the Field inventory. Restore a consumed row on queue overflow.
        int restored = result == 1 ? m_pDbManager->SetPurchaseItem(m_strPurKey, 0) : 0;
        CDebugSet::ToFileWithTime("ShopClaim.log", "QUEUE_FAILED purchase:%s claim:%d restore:%d",
            m_strPurKey.GetString(), result, restored);
    }
    return result;
}
/*dmk14 topup generator*/
CGenerateTopUpCode::CGenerateTopUpCode( 
	DWORD dwEpValue,
	DWORD dwCpValue,
	DWORD dwPrice,
	DWORD dwUserID,
	DWORD dwClientID )
{
	m_dwEpValue = dwEpValue;
	m_dwCpValue = dwCpValue;
	m_dwPrice = dwPrice;
	m_dwUserID = dwUserID;
	m_dwClientID = dwClientID;
}

int CGenerateTopUpCode::Execute( CServer* pServer )
{
	int nResult = m_pDbManager->GenerateTopUpCode ( m_dwEpValue, m_dwCpValue, m_dwPrice, m_dwUserID, m_dwClientID );

	if( nResult != DB_ERROR )
	{	
		GLMSG::SNETPC_GEN_TOPUP_PIN_FB NetMsgFB;
		CString strCode;
		CString strPin;
		m_pDbManager->GetTopUpCode(strCode,strPin,nResult);

		::StringCchCopy(NetMsgFB.szCode, TOPUP_CODE_LENGTH+1, strCode.GetString());
		::StringCchCopy(NetMsgFB.szPin, TOPUP_PIN_LENGTH+1, strPin.GetString());
		NetMsgFB.wValue = m_dwEpValue;

        GLGaeaServer::GetInstance().SENDTOCLIENT ( m_dwClientID, &NetMsgFB );
	}

	return nResult;
}

/*11-7-23, ItemShop Reworked w/ Gift & Discount - ufdev*/
CGetPoints::CGetPoints(
    int   nChaNum,
	DWORD dwUserID,
	DWORD dwClientID )
	: m_nChaNum( nChaNum )
	, CDbAction( dwClientID )
{
	m_dwClient = dwClientID;
	m_dwUserID = dwUserID;
}

int CGetPoints::Execute( CServer* pServer )
{
	
	GLMSG::SNETPC_RETRIEVE_POINTS_FB NetMsgFB;
	int PPoints = 0, VPPoints = 0;
	int nResult = m_pDbManager->GetPoints( m_nChaNum, m_dwUserID , m_dwClient , &PPoints , &VPPoints );

	if ( nResult != DB_ERROR )
	{
/*11-3-25, ItemShop Ingame  Gift */
		PGLCHAR pChar = GLGaeaServer::GetInstance().GetCharID( m_nChaNum );
		if( pChar )
		{
			pChar->m_pPPoints = PPoints;
			pChar->m_pVPoints = VPPoints;
		}

		NetMsgFB.emFB		= EMREQ_RETRIEVE_POINTS_FB_OK;
		NetMsgFB.PPoints	= PPoints;
		NetMsgFB.VPoints	= VPPoints;
	}
	else
	{
		NetMsgFB.emFB		 = EMREQ_RETRIEVE_POINTS_FB_FAIL;
	}

	CFieldServer* pTemp = reinterpret_cast<CFieldServer*> (pServer);
	pTemp->InsertMsg ( m_dwClient, (char*) &NetMsgFB );

	return nResult;
}
CGetItemShop::CGetItemShop(
	DWORD dwCharID )
{
	m_dwCharID = dwCharID;
}

int CGetItemShop::Execute(
	CServer* pServer )
{
    m_pDbManager->GetItemShop( m_vItem );

	PGLCHAR pChar = GLGaeaServer::GetInstance().GetCharID( m_dwCharID );
	if ( pChar )
	{
		pChar->SETITEMSHOP( m_vItem );
		pChar->SENDBOXITEMSHOPINFO();
	}
	
    return NET_OK;
}

/*11-3-25, ItemShop Ingame  Gift */
CSetItemShop::CSetItemShop(
	CString strItemNum,
	DWORD dwUserID,
	BOOL bGift,
	CString strUserID)
{
    m_strItemNum	= strItemNum;
    m_dwUserID		= dwUserID;
	m_bGift			= bGift;
	m_strUserID		= m_strUserID;
}

int CSetItemShop::Execute(
	CServer* pServer )
{
    return m_pDbManager->SetItemShop( m_strItemNum, m_dwUserID, m_bGift, m_strUserID );
}

/*11-3-25, ItemShop Ingame  Gift */
CItemShop_Get::CItemShop_Get(
	DWORD dwClient,
	DWORD dwUserID,
	CString strPurKey,
	BOOL bGift,
	CString strUserID )
	:  CDbAction( dwClient )
{	
	m_dwUserID  = dwUserID;
	m_dwClient  = dwClient;
	m_strPurKey = strPurKey;
	m_bGift		= bGift;
	m_strUserID = strUserID;
}

int CItemShop_Get::Execute(
	CServer* pServer )
{
	GLMSG::SNET_ITEMSHOP_ITEM_BUY NetMsg;
	int nRET = m_pDbManager->SetItemShop( m_strPurKey, m_dwUserID, m_bGift, m_strUserID );
	if ( nRET == 1 )
	{
		NetMsg.dwUserID = m_dwUserID;
		NetMsg.bBuy = true;
	}
	else NetMsg.bBuy = false;

	CFieldServer* pTemp = reinterpret_cast<CFieldServer*> (pServer);
	if ( pTemp ) 
	{
		pTemp->InsertMsg ( m_dwClient, (char*) &NetMsg );
	}
	return nRET;
}

/*11-3-25, ItemShop Ingame  Gift */
CItemShop_Cart::CItemShop_Cart( DWORD dwCharDbNum, DWORD dwTarDbNum, DWORD* dwProductNum )
{	
	m_CharDbNum	= dwCharDbNum;
	m_TarDbNum	= dwTarDbNum;

	for( int i=0; i<ITEMSHOP_MAX_CART; ++i )
	{
		m_dwProductNum[i] = dwProductNum[i];
	}
}

int CItemShop_Cart::Execute(
	CServer* pServer )
{
	int nRet;
	bool bInsert = false;
	int nInsert = 0;
	CString strProductNum;
	CString strFriendName;
	BOOL bGift = FALSE;

	PGLCHAR pChar = GLGaeaServer::GetInstance().GetCharID( m_CharDbNum );
	if( !pChar )
		return nRet;

	PGLCHAR pTarChar = GLGaeaServer::GetInstance().GetCharID( m_TarDbNum );
	if( !pTarChar )
		return nRet;

	if( pChar->m_dwCharID != pTarChar->m_dwCharID )
	{
		bGift = TRUE;
		strFriendName.Format( "%s", pTarChar->m_szName );
	}

	GLMSG::SNET_ITEMSHOP_F2C_BUY_FB NetMsg;

	for( int i=0; i<ITEMSHOP_MAX_CART; ++i )
	{
		//get shop item data
		ITEMSHOP* pShopItemData = pChar->GETITEMSHOPDATA( m_dwProductNum[i] );
		if( !pShopItemData )
			continue;

		//check valid item data
		SITEM* pItem = GLItemMan::GetInstance().GetItem( pShopItemData->sID );
		if( !pItem )
			continue;

		strProductNum.Format( "%d", m_dwProductNum[i] );

		nRet = m_pDbManager->SetItemShop( strProductNum, pChar->GetUserID(), bGift, strFriendName );
		if( nRet == 1 || nRet == 2 )
		{
			NetMsg.sItemID[nInsert++] = pItem->sBasicOp.sNativeID;
			bInsert = true;

			CDebugSet::ToFileWithTime( "LOG_ITEMSHOP.csv",
				",Buyer,%d,%s,Target,%d,%s,Item,%03d_%03d,%s",
				m_CharDbNum, pChar->m_szName,
				m_TarDbNum, pTarChar->m_szName,
				pItem->sBasicOp.sNativeID.wMainID, pItem->sBasicOp.sNativeID.wSubID, pItem->GetName() );
		}
		else
		{
			break;
		}
		Sleep(10);
	}

	if( bInsert )
	{
		NetMsg.emFB			= EMREQ_ITEMSHOP_BUY_ITEM_FB_OK;
		NetMsg.dwCharDbNum	= m_CharDbNum;
		NetMsg.dwTarDbNum	= m_TarDbNum;
		StringCchCopy( NetMsg.szName, CHAR_SZNAME, pTarChar->m_szName );
	}
	else
	{
		NetMsg.emFB = EMREQ_ITEMSHOP_BUY_ITEM_FB_FAIL;
	}

	GLGaeaServer::GetInstance().SENDTOCLIENT( pChar->m_dwClientID, &NetMsg );

	if( m_CharDbNum != m_TarDbNum )
	{
		StringCchCopy( NetMsg.szName, CHAR_SZNAME, pChar->m_szName );
		GLGaeaServer::GetInstance().SENDTOCLIENT( pTarChar->m_dwClientID, &NetMsg );
	}

	return nRet;
}