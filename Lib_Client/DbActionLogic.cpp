#include "stdafx.h"
#include "./DbActionLogic.h"
#include "./G-Logic/GLGaeaServer.h"
#include "./G-Logic/GLChar.h"

#include "../Lib_Network/s_CSessionServer.h"
#include "../Lib_Network/s_CFieldServer.h"
#include "../Lib_Network/s_CAgentServer.h"
#include <map>

namespace
{
    // Accessed only by the single FIFO game-DB executor. Failed jobs retain a
    // detached snapshot, never a GLChar pointer or ownership of a socket slot.
    typedef std::map<ULONGLONG, CDbActSaveChar*> FailedPlayerSaves;
    FailedPlayerSaves g_failedPlayerSaves;

}

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

CDbActSaveChar::CDbActSaveChar () 
	: m_dwClient(UINT_MAX)
	, m_dwGaea(GAEAID_NULL)
	, m_qwPlayerSaveTicket(0)
	, m_bPlayerFence(FALSE)
	, m_dwRetryAfter(0)
{
}

CDbActSaveChar::~CDbActSaveChar()
{
}

bool CDbActSaveChar::SetInfo ( DWORD dwClient, DWORD dwGaea, SCHARDATA2 *pCHARDATA, BOOL bPlayerFence )
{
	if ( !pCHARDATA )	return false;

	m_dwClient = dwClient;
	m_dwGaea = dwGaea;
	m_sCHARDATA.Assign ( *pCHARDATA );
	m_bPlayerFence = bPlayerFence;
	m_qwPlayerSaveTicket = bPlayerFence ? GLGaeaServer::GetInstance().BeginPlayerSave(
		m_sCHARDATA.GetUserID(), m_sCHARDATA.m_dwCharID, m_sCHARDATA.m_bServerStorage) : 0;

	return true;
}

int CDbActSaveChar::Execute ( CServer* pServer )
{
	if ( pServer==NULL )			return NET_ERROR;
	if ( m_dwClient==UINT_MAX )		return NET_ERROR;
	if (!m_pDbManager) return NET_ERROR;
	if (m_bPlayerFence && (!m_qwPlayerSaveTicket ||
		!GLGaeaServer::GetInstance().StartPlayerSave(m_sCHARDATA.GetUserID(), m_qwPlayerSaveTicket)))
		return NET_ERROR;

	/*dmk14 instant map*/
	SMAPNODE* pMapNode = GLGaeaServer::GetInstance().FindMapNode( m_sCHARDATA.m_sSaveMapID );
	if( pMapNode && pMapNode->bInstantMap )
		m_sCHARDATA.m_sSaveMapID = m_sCHARDATA.m_sStartMapID;

	int auditResult=m_pDbManager->SaveCharacter(&m_sCHARDATA);
    CDebugSet::ToFileWithTime("audit_save_db.txt","%s | user:%u char:%u result:%d success:%d","\xBC\xC5\xBA\xD1\xB9\xB7\xD6\xA1\xB5\xD1\xC7\xC5\xD0\xA4\xC3\x44\x42",m_sCHARDATA.GetUserID(),m_sCHARDATA.m_dwCharID,auditResult,auditResult==DB_OK);

	if (m_bPlayerFence)
	{
		GLGaeaServer::GetInstance().CompletePlayerSave(m_sCHARDATA.GetUserID(),
			m_qwPlayerSaveTicket, auditResult == DB_OK);
		if (auditResult != DB_OK)
		{
			CDbActSaveChar* retained = new CDbActSaveChar;
			retained->m_dwClient = m_dwClient;
			retained->m_dwGaea = m_dwGaea;
			retained->m_sCHARDATA.Assign(m_sCHARDATA);
			retained->m_qwPlayerSaveTicket = m_qwPlayerSaveTicket;
			retained->m_bPlayerFence = TRUE;
			retained->m_pDbManager = m_pDbManager;
			retained->m_dwRetryAfter = GetTickCount() + 5000U;
			FailedPlayerSaves::iterator old = g_failedPlayerSaves.find(m_qwPlayerSaveTicket);
			if (old != g_failedPlayerSaves.end()) delete old->second;
			g_failedPlayerSaves[m_qwPlayerSaveTicket] = retained;
		}
		FailedPlayerSaves::iterator i = g_failedPlayerSaves.begin();
		while (i != g_failedPlayerSaves.end())
		{
			FailedPlayerSaves::iterator current = i++;
			if (!GLGaeaServer::GetInstance().HasFailedPlayerSave(
				current->second->m_sCHARDATA.GetUserID(), current->first))
			{
				delete current->second;
				g_failedPlayerSaves.erase(current);
			}
		}
	}
	else if (auditResult == DB_OK)
		GLGaeaServer::GetInstance().ResetSaveDBUserID ( m_sCHARDATA.GetUserID() );

	return auditResult == DB_OK ? NET_OK : NET_ERROR;
}

void CDbActSaveChar::RetryFailedPlayerSave ( DWORD user )
{
    for (FailedPlayerSaves::iterator i = g_failedPlayerSaves.begin();
        i != g_failedPlayerSaves.end(); ++i)
    {
        CDbActSaveChar* retained = i->second;
        if (retained->m_sCHARDATA.GetUserID() != user ||
            (LONG)(GetTickCount() - retained->m_dwRetryAfter) < 0) continue;
        if (!GLGaeaServer::GetInstance().RetryPlayerSave(user, i->first)) continue;
        CDbActSaveChar* retry = new CDbActSaveChar;
        retry->m_dwClient = retained->m_dwClient;
        retry->m_dwGaea = retained->m_dwGaea;
        retry->m_sCHARDATA.Assign(retained->m_sCHARDATA);
        retry->m_qwPlayerSaveTicket = retained->m_qwPlayerSaveTicket;
        retry->m_bPlayerFence = TRUE;
        retained->m_dwRetryAfter = GetTickCount() + 5000U;
        retained->m_pDbManager->AddJob(retry);
        return;
    }
}

/*ufdev roll back v.1*/
CDbActAutoSaveInventory::CDbActAutoSaveInventory () 
	: m_dwGaea(GAEAID_NULL)
{
}

CDbActAutoSaveInventory::~CDbActAutoSaveInventory()
{
}

bool CDbActAutoSaveInventory::SetInfo ( DWORD dwGaea, SCHARDATA2 *pCHARDATA )
{
	if ( !pCHARDATA )	return false;

	m_dwGaea = dwGaea;
	m_sCHARDATA.Assign ( *pCHARDATA );

	return true;
}

int CDbActAutoSaveInventory::Execute ( CServer* pServer )
{
	if ( pServer==NULL )			return NET_ERROR;
	if ( m_dwGaea==GAEAID_NULL )	return NET_ERROR;

	int auditResult=m_pDbManager->SaveCharacterInventoryOnly(&m_sCHARDATA);
    CDebugSet::ToFileWithTime("audit_save_db.txt","%s | user:%u char:%u result:%d success:%d","\xBC\xC5\xBA\xD1\xB9\xB7\xD6\xA1\xA1\xC3\xD0\xE0\xBB\xEB\xD2\x44\x42",m_sCHARDATA.GetUserID(),m_sCHARDATA.m_dwCharID,auditResult,auditResult==DB_OK);

	return NET_OK;
}
/*ufdev roll back v.1*/

CDbActToAgentMsg::CDbActToAgentMsg () 
	: m_dwClientID(UINT_MAX)
	, m_dwPlayerSaveUser(0)
{
	memset(m_aryMsg, 0, NET_DATA_BUFSIZE);
	NET_MSG_GENERIC *nmg = (NET_MSG_GENERIC *) m_aryMsg;
	
	nmg->dwSize = sizeof(NET_MSG_GENERIC);
	nmg->nType = NET_MSG_BASE_ZERO;
}

CDbActToAgentMsg::~CDbActToAgentMsg()
{
}
	
bool CDbActToAgentMsg::SetMsg ( DWORD dwClient, NET_MSG_GENERIC *nmg )
{
	if (nmg == NULL)
	{
		return false;
	}
	else
	{
		if (nmg->dwSize < NET_DATA_BUFSIZE) 
		{
			m_dwClientID = dwClient;
			memcpy ( m_aryMsg, nmg, sizeof(BYTE) * nmg->dwSize );
			return true;
		}
		else
		{
			return false;
		}
	}
}

int CDbActToAgentMsg::Execute ( CServer* pServer )
{
	if (pServer == NULL)
	{
		return NET_ERROR;
	}
	else
	{
		CFieldServer* pTemp = reinterpret_cast<CFieldServer*> (pServer);
		if (m_dwPlayerSaveUser &&
			GLGaeaServer::GetInstance().FindSaveDBUserID(m_dwPlayerSaveUser))
		{
			// Do not advance a map/rebirth transition with uncommitted data.
			// Do not replay this stale transition after a later login; the
			// player retries through the ordinary fresh-read join path.
			CDebugSet::ToFileWithTime("audit_save_db.txt",
				"Player transition blocked: user=%u save=pending-or-failed", m_dwPlayerSaveUser);
			return NET_ERROR;
		}
		NET_MSG_GENERIC* message = (NET_MSG_GENERIC*)m_aryMsg;
		if (message->nType == NET_MSG_FIELDSVR_CHARCHK_FB &&
			message->dwSize == sizeof(GLMSG::SNETPC_FIELDSVR_CHARCHK_FB))
		{
			GLMSG::SNETPC_FIELDSVR_CHARCHK_FB* feedback =
				(GLMSG::SNETPC_FIELDSVR_CHARCHK_FB*)message;
			CDbActSaveChar::RetryFailedPlayerSave(feedback->dwUserID);
			// Agent prefetched character metadata before this probe. If the
			// request saw an old actor/save, force a NEW attempt/read even if
			// the save has completed while this callback waited in the queue.
			feedback->bExist = feedback->bExist || GLGaeaServer::GetInstance().IsPlayerJoinBusy(
				feedback->dwUserID, feedback->dwGaeaID) != FALSE;
		}
		pTemp->SendAgent ( m_dwClientID, m_aryMsg );
		return NET_OK;
	}
}

CDelChaFriend::CDelChaFriend(int nChaP, int nChaS)
{
    m_nChaP = nChaP;
	m_nChaS = nChaS;
}

int CDelChaFriend::Execute(CServer* pServer)
{
    m_pDbManager->DelChaFriend(m_nChaP, m_nChaS);
	return NET_OK;
}

CAddChaFriend::CAddChaFriend(int nChaP, int nChaS)
{
	m_nChaP = nChaP;
	m_nChaS = nChaS;
}

int CAddChaFriend::Execute(CServer* pServer)
{
	m_pDbManager->AddChaFriend(m_nChaP, m_nChaS);
	return NET_OK;
}

CSetChaFriend::CSetChaFriend(int nChaP, int nChaS, int nFlag)
{
    m_nChaP = nChaP;
	m_nChaS = nChaS;
	m_nFlag = nFlag;
}

int CSetChaFriend::Execute(CServer* pServer)
{
    m_pDbManager->SetChaFriend(m_nChaP, m_nChaS, m_nFlag);
	return NET_OK;
}

///////////////////////////////////////////////////////////////////////////////
// ĳ�����߰�ī�� ������
// ���������� ���������� ĳ���� ���ڸ� 1 ������Ų��.
CItemChaCreateNumIncrease::CItemChaCreateNumIncrease(int nUserNum)
{
    m_nUserNum = nUserNum;
}

int CItemChaCreateNumIncrease::Execute(CServer* pServer)
{    
	return m_pDbManager->UserChaNumIncrease(m_nUserNum);
}

/* Ep Card, A.a Dev 7/21/2022 */
CItemChaAddUserPoint::CItemChaAddUserPoint(DWORD nUserNum, DWORD dwPoint)
{
    m_nUserNum = nUserNum;
	m_dwPoint  = dwPoint;
}

int CItemChaAddUserPoint::Execute(CServer* pServer)
{    
	return m_pDbManager->UserAddUserPoints(m_nUserNum, m_dwPoint);
}

///////////////////////////////////////////////////////////////////////////////
// �ش� ��Ŀ ����ð��� ���Ѵ�.
// 1 �� 5 �� ��Ŀ�� ���� �� ����.
// 2, 3, 4 �� ��Ŀ�� ����ð��� ���� �� �ִ�.
// �Է�
// nChaNum : ĳ���͹�ȣ
// nStorageNum : ���丮�� ��ȣ
// tTime : ����ð�
// ���
// -1 : DB_ERROR
//  0 : DB_OK
CSetChaStorageDate::CSetChaStorageDate(int nUserNum, int nStorageNum, __time64_t tTime)
{
    m_nUserNum    = nUserNum;
    m_nStorageNum = nStorageNum;
    m_tTime       = tTime;
}

int CSetChaStorageDate::Execute(CServer* pServer)
{
    return m_pDbManager->SetChaStorageDate(m_nUserNum, m_nStorageNum, m_tTime);
}

///////////////////////////////////////////////////////////////////////////////
// �ش� ĳ������ �κ��丮 �߰� �ټ��� �����Ѵ�.
// �Է�
// nChaNum : ĳ���͹�ȣ
// wInvenLine : �߰��ټ� 
// ���� 
// ���� 0 ���� ���� �߰��� 1 �� �Է�
// ���� ���� ���¿��� �� ���� �߰��� 2 �� �Է� (���� �ټ��� �Է��Ѵ�)
// ���� ���� ���¿��� ���� �߰��� 3 �� �Է�
// �ִ� 3������ �Է°���.
CSetChaInvenNum::CSetChaInvenNum(int nChaNum, WORD wInvenLine)
{
    m_nChaNum    = nChaNum;
    m_wInvenLine = wInvenLine;
}

int CSetChaInvenNum::Execute(CServer* pServer)
{
    return m_pDbManager->SetChaInvenNum(m_nChaNum, m_wInvenLine);
}

///////////////////////////////////////////////////////////////////////////////
// �ش� ������� �����̾� �Ⱓ�� �����Ѵ�.
CSetPremiumTime::CSetPremiumTime(int nUserNum, __time64_t tPremiumTime)
{
    m_nUserNum     = nUserNum;
    m_tPremiumTime = tPremiumTime;
}

int CSetPremiumTime::Execute(CServer* pServer)
{
    return m_pDbManager->SetPremiumTime(m_nUserNum, m_tPremiumTime);
}

///////////////////////////////////////////////////////////////////////////
// �ش������� ä�ú��Ͻð��� �����´�.
// nUserNum : ����ڹ�ȣ
CGetChatBlockTime::CGetChatBlockTime(int nUserNum)
{
	m_nUserNum = nUserNum;
}

int CGetChatBlockTime::Execute(CServer* pServer)
{
	// ������� ä�� ���Ͻð��� �����´�.
	m_pDbManager->GetChatBlockTime(m_nUserNum);
	
	return 0;
}

///////////////////////////////////////////////////////////////////////////
// �ش������� ä�ú��Ͻð��� �����Ѵ�.
// nUserNum : ����ڹ�ȣ
// tBlockTime : ä�� ���� ����ð�
CSetChatBlockTime::CSetChatBlockTime(int nUserNum, __time64_t tBlockTime)
{
	m_nUserNum = nUserNum;
	m_tBlockTime = tBlockTime;
}

int CSetChatBlockTime::Execute(CServer* pServer)
{
	return m_pDbManager->SetChatBlockTime(m_nUserNum, m_tBlockTime);
}

///////////////////////////////////////////////////////////////////////////////
// ������ȯ ī�� ����� ���� �������� �����Ѵ�.
CSetLastCallPos::CSetLastCallPos(int nChaNum, DWORD dwMapID, D3DXVECTOR3 vPos)
{
    m_nChaNum = nChaNum;
    m_dwMapID = dwMapID;
    m_vPos    = vPos;
}

int CSetLastCallPos::Execute(CServer* pServer)
{
    return m_pDbManager->SetLastCallPos(m_nChaNum, m_dwMapID, m_vPos);
}

///////////////////////////////////////////////////////////////////////////
// �ش� ĳ������ ����ġ�� �����Ѵ�.
// �Է�
// nChaNum : ĳ���͹�ȣ
// llExp : ����ġ
// ���� 
// ĳ���͹�ȣ�� 0 ���� Ŀ���Ѵ�.
// ����ġ�� 0 ���� Ŀ���Ѵ�.
CSetChaExp::CSetChaExp(int nChaNum, LONGLONG llExp) :
    m_nChaNum(0),
    m_llExp(0)
{
    m_nChaNum = nChaNum;
    m_llExp = llExp;
}

int CSetChaExp::Execute(CServer* pServer)
{
    return m_pDbManager->SetChaExp(m_nChaNum, m_llExp);
}

///////////////////////////////////////////////////////////////////////////
// �ش� ĳ������ ����ġ�� �����´�.
// �Է�
// nChaNum : ĳ���͹�ȣ
// ����
// LONGLONG : ����ġ
// ���� 
// ĳ���͹�ȣ�� 0 ���� Ŀ���Ѵ�.
// ����ġ�� 0 ���� ������ �����̴�.
CGetChaExp::CGetChaExp(int nChaNum) :
    m_nChaNum(0)
{
    m_nChaNum = nChaNum;
}

int CGetChaExp::Execute(CServer* pServer)
{
    LONGLONG llChaExp;
    llChaExp = m_pDbManager->GetChaExp(m_nChaNum);
    if (llChaExp < 0)
    {
        // ����
        return DB_ERROR;
    }
    else
    {
        // ������ ����ġ�� �۾���...

        return DB_OK;
    }
}

///////////////////////////////////////////////////////////////////////////
// ������ �������� ������ Ŭ�� ������ ���Ѵ�.
// dwRegionID : ���� ID
// dwClub : Ŭ�� ID
// fTax : ����
CSetClubRegion::CSetClubRegion(DWORD dwRegionID, DWORD dwClub, float fTax)
{
	m_dwRegionID = dwRegionID;
	m_dwClub = dwClub;
	m_fTax = fTax;
}

int CSetClubRegion::Execute(CServer* pServer)
{
	return m_pDbManager->SetClubRegion(m_dwRegionID, m_dwClub, m_fTax);
}


///////////////////////////////////////////////////////////////////////////
// �ش� ������ ���� ���¸� �����Ѵ�.
// ���� : �ش����� ID �� Ŭ�� ID �� DB ������ ��Ȯ�� ��ġ���� ������ ��ҵȴ�.
// dwRegionID : ���� ID
// dwClub : Ŭ�� ID
CDelClubRegion::CDelClubRegion(DWORD dwRegionID, DWORD dwClub)
{
	m_dwRegionID = dwRegionID;
	m_dwClub     = dwClub;
}

int CDelClubRegion::Execute(CServer* pServer)
{
	return m_pDbManager->DelClubRegion(m_dwRegionID, m_dwClub);
}

/**
* ĳ���� �̸��� �����Ѵ�.
* m_dwChaNum ĳ���͹�ȣ
* m_szCharName ������ ĳ�����̸�
*/
CRenameCharacter::CRenameCharacter(
	DWORD dwClientID, 
	DWORD dwChaNum, 
	const char* szCharName,
	WORD wPosX,
	WORD wPosY )
{	
	memset(m_szCharName, 0, sizeof(char) * CHR_ID_LENGTH);
	m_dwClient = dwClientID;
	m_dwChaNum = dwChaNum;	
	m_wPosX = wPosX;
	m_wPosY = wPosY;
	if (szCharName != NULL)
	{
		StringCchCopy(m_szCharName, CHR_ID_LENGTH, szCharName);
	}
}

int CRenameCharacter::Execute (CServer* pServer)
{
	if (pServer == NULL)
	{
		return DB_ERROR;
	}
	else
	{
		int nRESULT = m_pDbManager->RenameCharacter(m_dwChaNum, m_szCharName);

		GLMSG::SNETPC_INVEN_RENAME_FROM_DB NetMsgDB2Fld;

		if ( nRESULT == DB_OK ) // �̸����� ����
		{
			NetMsgDB2Fld.emFB = EMINVEN_RENAME_FROM_DB_OK;
			NetMsgDB2Fld.wPosX = m_wPosX;
			NetMsgDB2Fld.wPosY = m_wPosY;
			//NetMsg.dwCharID = m_dwChaNum;
			StringCchCopy ( NetMsgDB2Fld.szName, CHAR_SZNAME, m_szCharName );
		}
		else if( nRESULT == -2 )
		{
			NetMsgDB2Fld.emFB = EMINVEN_RENAME_FROM_DB_BAD;
			StringCchCopy ( NetMsgDB2Fld.szName, CHAR_SZNAME, m_szCharName );
		}
		else // �̸����� ����
		{
			NetMsgDB2Fld.emFB = EMINVEN_RENAME_FROM_DB_FAIL;
			StringCchCopy ( NetMsgDB2Fld.szName, CHAR_SZNAME, m_szCharName );
		}

		CFieldServer* pTemp = reinterpret_cast<CFieldServer*> (pServer);
		pTemp->InsertMsg(m_dwClient, (char*) &NetMsgDB2Fld );
		return nRESULT;
	}
}


//! ĳ������ �Ӹ����� �����Ѵ�.
//! m_dwChaNum : ĳ���͹�ȣ
//! m_nHairColor : �Ӹ�����
CSetChaHairColor::CSetChaHairColor(
	DWORD dwChaNum,
	int nHairColor )
{
	m_dwChaNum = dwChaNum;
	m_nHairColor = nHairColor;
}

int CSetChaHairColor::Execute(CServer* pServer)
{
	return m_pDbManager->SetChaHairColor(m_dwChaNum, m_nHairColor);
}

//! ĳ������ ��Ÿ���� �����Ѵ�.
//! m_dwChaNum : ĳ���� ��ȣ
//! m_nHairStyle : ��Ÿ��
CSetChaHairStyle::CSetChaHairStyle(
	DWORD dwChaNum,
	int nHairStyle )
{
	m_dwChaNum = dwChaNum;
	m_nHairStyle = nHairStyle;
}
	
int CSetChaHairStyle::Execute(CServer* pServer)
{
	return m_pDbManager->SetChaHairStyle(m_dwChaNum, m_nHairStyle);
}

//! ĳ������ �󱼽�Ÿ���� �����Ѵ�.
//! m_dwChaNum : ĳ���� ��ȣ
//! m_nFaceStyle : �󱼽�Ÿ��
CSetChaFaceStyle::CSetChaFaceStyle(
	DWORD dwChaNum,
	int nFaceStyle )
{
	m_dwChaNum = dwChaNum;
	m_nFaceStyle = nFaceStyle;
}
	
int CSetChaFaceStyle::Execute(CServer* pServer)
{
	return m_pDbManager->SetChaFaceStyle(m_dwChaNum, m_nFaceStyle);
}


// ĳ���� ������ �����Ѵ�.
CSetChaGenderChange::CSetChaGenderChange(
	 DWORD dwChaNum, 
	 int nClass,
	 int nSex,
	 int nFace, 
	 int nHair, 
	 int nHairColor  ) 
	 : m_dwChaNum ( dwChaNum )
	 , m_nClass ( nClass )
	 , m_nSex ( nSex )
	 , m_nFace ( nFace )
	 , m_nHair ( nHair )
	 , m_nHairColor ( nHairColor )
{
}
	
int CSetChaGenderChange::Execute(CServer* pServer)
{
	return m_pDbManager->SetChaGenderChange(m_dwChaNum, m_nClass,m_nSex, m_nFace,m_nHair,m_nHairColor );
}

//! ĳ������ ��ġ������ �����Ѵ�.
//! \param dwChaNum ĳ���� ��ȣ
//! \param dwStartmapID �����ϴ� �� ��ȣ
//! \param dwStartGate �����ϴ� ����Ʈ ��ȣ
//! \param fStartPosX �����ϴ� X ��ǥ
//! \param fStartPosY �����ϴ� Y ��ǥ
//! \param fStartPosZ �����ϴ� Z ��ǥ
//! \param dwSaveMapID ���������� �÷����� �� ��ȣ
//! \param fSavePosX ���������� �÷����� X ��ǥ
//! \param fSavePosY ���������� �÷����� Y ��ǥ
//! \param fSavePosZ ���������� �÷����� Z ��ǥ
//! \param dwLastCallMapID ���� ��ȯī�忡 ����� �� ��ȣ
//! \param fLastCallPosX ���� ��ȯī�忡 ����� X ��ǥ
//! \param fLastCallPosY ���� ��ȯī�忡 ����� Y ��ǥ
//! \param fLastCallPosZ ���� ��ȯī�忡 ����� Z ��ǥ
//! \return DB_OK, DB_ERROR
CSaveChaPos::CSaveChaPos(
	DWORD dwClientID,
	DWORD dwChaNum,
	DWORD dwFieldServer,
	DWORD dwStartMapID,
	DWORD dwStartGate,
	FLOAT fStartPosX,
	FLOAT fStartPosY,
	FLOAT fStartPosZ,
	DWORD dwSaveMapID,
	FLOAT fSavePosX,
	FLOAT fSavePosY,
	FLOAT fSavePosZ,
	DWORD dwLastCallMapID,
	FLOAT fLastCallPosX,
	FLOAT fLastCallPosY,
	FLOAT fLastCallPosZ )
 	: m_dwChaNum(dwChaNum)
	, m_dwFieldServer(dwFieldServer)
	, m_dwStartMapID(dwStartMapID)
	, m_dwStartGate(dwStartGate)
	, m_fStartPosX(fStartPosX)
	, m_fStartPosY(fStartPosY)
	, m_fStartPosZ(fStartPosZ)
	, m_dwSaveMapID(dwSaveMapID)
	, m_fSavePosX(fSavePosX)
	, m_fSavePosY(fSavePosY)
	, m_fSavePosZ(fSavePosZ)
	, m_dwLastCallMapID(dwLastCallMapID)
	, m_fLastCallPosX(fLastCallPosX)
	, m_fLastCallPosY(fLastCallPosY)
	, m_fLastCallPosZ(fLastCallPosZ)
{
	m_dwClient = dwClientID;
}

int CSaveChaPos::Execute(CServer* pServer)
{

	int nResult = m_pDbManager->SaveChaPos(m_dwChaNum,
								m_dwStartMapID,
								m_dwStartGate,
								m_fStartPosX,
								m_fStartPosY,
								m_fStartPosZ,
								m_dwSaveMapID,
								m_fSavePosX,
								m_fSavePosY,
								m_fSavePosZ,
								m_dwLastCallMapID,
								m_fLastCallPosX,
								m_fLastCallPosY,
								m_fLastCallPosZ);

	GLMSG::SNETPC_SAVECHARPOSRST_FROMDB NetMsgDb2Agt;

	if ( nResult == DB_OK )
	{
		NetMsgDb2Agt.emFB		   = EMSAVECHARPOS_FB_OK;
		NetMsgDb2Agt.dwCharID	   = m_dwChaNum;
		NetMsgDb2Agt.dwFieldServer = m_dwFieldServer;
	}

	CAgentServer* pTemp = reinterpret_cast<CAgentServer*> (pServer);
	pTemp->InsertMsg ( m_dwClient, (char*) &NetMsgDb2Agt );

	return nResult;
}

CInsertUserAttend::CInsertUserAttend( 
    DWORD dwUserID
  , int nComboAttend
  , int nAttendReward )
{
	m_dwUserID = dwUserID;
	m_nComboAttend = nComboAttend;
	m_nAttendReward = nAttendReward;
}

int CInsertUserAttend::Execute( CServer* pServer )
{
	return m_pDbManager->InsertUserAttend ( m_dwUserID, m_nComboAttend, m_nAttendReward );
}

CInsertAttendItem::CInsertAttendItem( 
	const CString& strPurKey, 
	const CString& strUserID, 
	int nItemMID, 
	int nItemSID )
{
	m_strPurKey = strPurKey;
	m_strUserID = strUserID;
	m_nItemMID = nItemMID;
	m_nItemSID = nItemSID;
}

int CInsertAttendItem::Execute( CServer* pServer )
{
	return m_pDbManager->InsertAttendItem ( m_strPurKey, m_strUserID, m_nItemMID, m_nItemSID );
}

CThaiCafeClassCheck::CThaiCafeClassCheck( const DWORD dwClientID, const DWORD dwCClassType, const TCHAR *pszIP )
{
	m_dwClient	   = dwClientID;
	m_dwCClassType = dwCClassType;
	StringCchCopy(m_szIp, MAX_IP_LENGTH+1, pszIP);
}

int CThaiCafeClassCheck::Execute( CServer* pserver )
{
	int nResult = m_pDbManager->ThaiUserClassCheck( m_szIp );
	if( nResult != m_dwCClassType )
	{
		GLMSG::SNET_CYBERCAFECLASS_UPDATE NetMsg;
		NetMsg.dwCyberCafeClass = nResult;

		CAgentServer* pTemp1 = reinterpret_cast<CAgentServer*> (pserver);
		pTemp1->InsertMsg ( m_dwClient, (char*) &NetMsg );
	}
	return nResult;
}

CMyCafeClassCheck::CMyCafeClassCheck( const DWORD dwClientID, const DWORD dwCClassType, const TCHAR *pszIP )
{
	m_dwClient	   = dwClientID;
	m_dwCClassType = dwCClassType;
	StringCchCopy(m_szIp, MAX_IP_LENGTH+1, pszIP);
}

int CMyCafeClassCheck::Execute( CServer* pserver )
{
	int nResult = m_pDbManager->MyUserClassCheck( m_szIp );
	if( nResult != m_dwCClassType )
	{
		GLMSG::SNET_CYBERCAFECLASS_UPDATE NetMsg;
		NetMsg.dwCyberCafeClass = nResult;

		CAgentServer* pTemp1 = reinterpret_cast<CAgentServer*> (pserver);
		pTemp1->InsertMsg ( m_dwClient, (char*) &NetMsg );
	}
	return nResult;
}

CUpdateUserMoneyAdd::CUpdateUserMoneyAdd( const DWORD dwUserID, const LONGLONG lnUserMoney )
{
	m_dwUserID = dwUserID;
	m_lnUserMoney = lnUserMoney;
}

int CUpdateUserMoneyAdd::Execute( CServer* pserver )
{
	return m_pDbManager->UpdateUserMoneyAdd ( m_dwUserID, m_lnUserMoney );
}

CUpdateUserLastInfoAdd::CUpdateUserLastInfoAdd( const DWORD dwUserID, const LONGLONG lnUserMoney )
{
	m_dwUserID = dwUserID;
	m_lnUserMoney = lnUserMoney;
}

int CUpdateUserLastInfoAdd::Execute( CServer* pserver )
{
	return m_pDbManager->UpdateUserLastInfoAdd ( m_dwUserID, m_lnUserMoney );
}

/*dmk14 level date log*/
CUpdateLevelUpTime::CUpdateLevelUpTime(int nCharNum, WORD wLevel, __time64_t tLevelTime)
{
	m_nCharNum = nCharNum;
	m_wLevel = wLevel;
	m_tLevelTime = tLevelTime;
}

int CUpdateLevelUpTime::Execute(CServer* pServer)
{
	return m_pDbManager->UpdateLevelUpTime(m_nCharNum, m_wLevel, m_tLevelTime);
}
/* 6-29-23 Color Name Card Expiration - ufdev */
CSetColorNameTime::CSetColorNameTime(int nCharNum, __time64_t tColorNameTime)
{
	m_nCharNum     = nCharNum;
	m_tColorNameTime = tColorNameTime;
}

int CSetColorNameTime::Execute(CServer* pServer)
{
	return m_pDbManager->SetColorNameTime(m_nCharNum, m_tColorNameTime);
}

/* 8-5-23 Change Feed Style - SVDev */
CSetFeedStyleTime::CSetFeedStyleTime(int nCharNum, __time64_t tFeedStyleTime)
{
	m_nCharNum     = nCharNum;
	m_tFeedStyleTime = tFeedStyleTime;
}

int CSetFeedStyleTime::Execute(CServer* pServer)
{
	return m_pDbManager->SetFeedStyleTime(m_nCharNum, m_tFeedStyleTime);
}
