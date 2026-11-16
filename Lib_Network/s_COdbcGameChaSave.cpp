#include "stdafx.h"
#include "s_COdbcManager.h"
#include "UFRebirthDatabaseScope.h"
#include "UFAccountRewardDatabaseScope.h"
#include "UFAccountRewardFieldControl.h"
#include "s_CDbAction.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

// ĳ���͸� �����Ѵ�
#include "UFRebirthDatabase.inl"
#include "UFAccountRewardDatabase.inl"

int	COdbcManager::SaveCharacter(LPVOID _pbuffer)
{	
	// Each statement is autocommitted; DB_OK requires every component.
	// A failure may leave a partial save. The caller must retain its save fence.
	if (_pbuffer == NULL || m_pGameDB == NULL) return DB_ERROR;

	SCHARDATA2* pCharData2 = reinterpret_cast<SCHARDATA2*> ( _pbuffer );
	// Only the trusted account-claim path sets this after a synchronous full
	// DB_OK, then freezes/removes the actor before another queued message.
	// The uncertain claim changed inventory only; reload its authoritative DB
	// image instead of writing this detached pre-claim snapshot or retrying it.
	if (pCharData2->m_dwAccountRewardGeneration==UFAccountReward::PresavedReloadOnly)
		return UFAccountReward::ValidIdentity(pCharData2->GetUserID(),pCharData2->m_dwCharID) &&
			pCharData2->m_wLevel>0 ? DB_OK : DB_ERROR;

	DWORD dwChaNum = pCharData2->m_dwCharID;
	UFRebirth::DatabaseScope rebirthScope(m_pGameDB,dwChaNum);
	DWORD round=0,extraStats=0,extraSkills=0;
	if (!rebirthScope.Valid() || !rebirthScope.ReadState(pCharData2->GetUserID(),dwChaNum,round,extraStats,extraSkills) ||
		round!=pCharData2->m_dwRebirthRound || extraStats!=pCharData2->m_dwRebirthExtraStats ||
		extraSkills!=pCharData2->m_dwRebirthExtraSkills) return DB_ERROR;
	DWORD rewardGeneration=0;
	if (!UFAccountReward::ReadGeneration(rebirthScope,pCharData2->GetUserID(),dwChaNum,rewardGeneration) ||
		rewardGeneration!=pCharData2->m_dwAccountRewardGeneration) return DB_ERROR;
	
	// ��ŷ�� ĳ������ ��� ������ 0 ���� ���õ� ���ɼ��� ����.	
	if (dwChaNum == 0 || pCharData2->GetUserID() == 0 || pCharData2->m_wLevel == 0)
	{
		return DB_ERROR;
	}
	
	char szNick[CHAR_SZNAME] = {0}; // Club nick name
	DWORD dwUserNum = pCharData2->GetUserID();
	DWORD dwSvrNum = pCharData2->m_dwServerID;
	DWORD dwChaID = pCharData2->m_dwCharID;	


	StringCchCopy(szNick, CHAR_SZNAME, pCharData2->m_szNick);

	// ��Ʈ�� Ž������ �ý����� �߰��� ĳ���� �����ϴ� �κ��� ����

		TCHAR szTemp[2048] = {0};
		_snprintf( szTemp, 2048, "UPDATE ChaInfo SET ChaBright=%d, ChaLevel=%u, ChaMoney=%I64d, "
					"ChaDex=%u, ChaIntel=%u, ChaSchool=%u, ChaHair=%u, ChaFace=%u, "
					"ChaLiving=%d, ChaStrong=%u, ChaPower=%u, ChaSpirit=%u, ChaStrength=%u, "
					"ChaStRemain=%u, ChaAttackP=%u, ChaDefenseP=%u, ChaFightA=%u, ChaShootA=%u, "
					"ChaExp=%I64d, ChaSkillPoint=%u, ChaHP=%u, ChaMP=%u, ChaSP=%u, ChaPK=%u, "
					"ChaStartMap=%u, ChaStartGate=%u, ChaPosX=%f, ChaPosY=%f, ChaPosZ=%f, "
					"ChaSaveMap=%d, ChaSavePosX=%f, ChaSavePosY=%f, ChaSavePosZ=%f, ChaReturnMap=%d, "
					"ChaReturnPosX=%f, ChaReturnPosY=%f, ChaReturnPosZ=%f, ChaGuName='%s', ChaReExp=%I64d, "
					"ChaSpMID = %u, ChaSpSID = %u, ChaScaleRange=%f, ChaCP=%u, ChaContributionPoint=%I64d, "
					"ChaActivityPoint=%u, ChaBadge='%s', ChaPKScore=%u, ChaPKDeath=%u, "
					"ChaEquipmentLockEnable=%u, ChaEquipmentLockStatus=%u, "
					"ChaCWKill=%u, ChaCWDeath=%u, ChaPKResu=%u, "
					"ChaColorName=%u, ChaFeedStyle=%u, "
					"ChaMMR=%u, "				
					"ChaPromisePoint=%u " 



					"WHERE ChaNum=%u", 
		pCharData2->m_nBright, 
		pCharData2->m_wLevel, 
		pCharData2->m_lnMoney, 
		pCharData2->m_sStats.wDex, 
		pCharData2->m_sStats.wInt, 
		pCharData2->m_wSchool, 
		pCharData2->m_wHair, 
		pCharData2->m_wFace, 
		pCharData2->m_nLiving, 
		pCharData2->m_sStats.wStr, 
		pCharData2->m_sStats.wPow, 
		pCharData2->m_sStats.wSpi, 
		pCharData2->m_sStats.wSta, 
		pCharData2->m_wStatsPoint, 
		pCharData2->m_wAP, 
		pCharData2->m_wDP, 
		pCharData2->m_wPA, 
		pCharData2->m_wSA,
		pCharData2->m_sExperience.lnNow, 
		pCharData2->m_dwSkillPoint, 
		pCharData2->m_sHP.dwData, 
		pCharData2->m_sMP.dwData, 
		pCharData2->m_sSP.dwData, 
		pCharData2->m_wPK, 
		pCharData2->m_sStartMapID.dwID,
		pCharData2->m_dwStartGate, 
		pCharData2->m_vStartPos.x, 
		pCharData2->m_vStartPos.y, 
		pCharData2->m_vStartPos.z,
		(int) pCharData2->m_sSaveMapID.dwID, 
		pCharData2->m_vSavePos.x, 
		pCharData2->m_vSavePos.y, 
		pCharData2->m_vSavePos.z, 
		(int) pCharData2->m_sLastCallMapID.dwID, 
		pCharData2->m_vLastCallPos.x,
		pCharData2->m_vLastCallPos.y, 
		pCharData2->m_vLastCallPos.z, 
		szNick,
		pCharData2->m_lnReExp,
		0,//jdev remove
		0,//jdev remove
		pCharData2->m_fScaleRange,
		pCharData2->m_sCombatPoint.wNow, /*combatpoint logic, Juver, 2017/05/27 */

		/*contribution point, Juver, 2017/08/23 */
		pCharData2->m_llContributionPoint, 

		/*activity point, Juver, 2017/08/23 */
		pCharData2->m_dwActivityPoint,
	
		/*activity system, Juver, 2017/11/04 */
		pCharData2->m_szBadge,

		/*pk info, Juver, 2017/11/17 */
		pCharData2->m_dwPKScore,
		pCharData2->m_dwPKDeath,



		/*equipment lock, Juver, 2018/01/13 */
		pCharData2->m_bEnableEquipmentLock,
		pCharData2->m_bEquipmentLockStatus,
		pCharData2->m_dwCWKill,
		pCharData2->m_dwCWDeath,		
		/* 7-3-23, pk resurrection - ufdev*/
		pCharData2->m_dwPKResu,

		pCharData2->m_wColorName,
		/* 8-5-23 Change Feed Style - ufdev */
		pCharData2->m_wFeedStyle,		
		
		/* 8-7-23 MMR System - ufdev */
		pCharData2->m_dwMMR,




		//simple gacha system
		pCharData2->m_wGachaPromisePoint,

		dwChaNum );
			
			

	if (m_pGameDB->ExecuteSQLChecked(szTemp, TRUE) != DB_OK)
	{
//		strTemp.freeze( false );	// Note : std::strstream�� freeze. �� �ϸ� Leak �߻�.
		return DB_ERROR;
	}

	// ĳ���� �⺻ ���� Log�� �����.
	CConsoleMessage::GetInstance()->Write( LOG_TEXT_CHARSAVE, szTemp );

//	strTemp.freeze( false );	// Note : std::strstream�� freeze. �� �ϸ� Leak �߻�.
	
	CByteStream ByteStream;
	LPBYTE pBuffer = NULL;
	DWORD dwSize = 0;
	
	// Skill 
	if (!pCharData2->GETEXPSKILLS_BYBUF(ByteStream)) return DB_ERROR;
	ByteStream.GetBuffer(pBuffer, dwSize);
	if (pBuffer == NULL || dwSize == 0) return DB_ERROR;
	{
		//std::strstream strSkills;
		//strSkills << _T("UPDATE ChaInfo SET ChaInfo.ChaSkills=? WHERE (ChaNum=" <<  dwChaNum << ")");
		//strSkills << std::ends;

		TCHAR szTemp[128] = {0};
		_snprintf( szTemp, 128, "UPDATE ChaInfo SET ChaInfo.ChaSkills=? WHERE (ChaNum=%u)", dwChaNum );

		if (m_pGameDB->WriteImage( szTemp, dwChaNum, (BYTE *) pBuffer, dwSize ) != DB_OK)
			return DB_ERROR;

		//strSkills.freeze( false );	// Note : std::strstream�� freeze. �� �ϸ� Leak �߻�.
		pBuffer = NULL;
	}

	// Skill Quick Slot	
	if (!pCharData2->GETSKILL_QUICKSLOT(ByteStream)) return DB_ERROR;
	ByteStream.GetBuffer(pBuffer, dwSize);
	if (pBuffer == NULL || dwSize == 0) return DB_ERROR;
	{
		//std::strstream strSkillSlot;
		//strSkillSlot << _T("UPDATE ChaInfo SET ChaInfo.ChaSkillSlot=? WHERE (ChaNum=" <<  dwChaNum << ")");
		//strSkillSlot << std::ends;

		TCHAR szTemp[128] = {0};
		_snprintf( szTemp, 128, "UPDATE ChaInfo SET ChaInfo.ChaSkillSlot=? WHERE (ChaNum=%u)", dwChaNum );

		if (m_pGameDB->WriteImage( szTemp, dwChaNum, (BYTE *) pBuffer, dwSize ) != DB_OK)
			return DB_ERROR;

		//strSkillSlot.freeze( false );	// Note : std::strstream�� freeze. �� �ϸ� Leak �߻�.
		pBuffer = NULL;
	}

	// 2003-11-27 : Add
	// Action Quick Slot
	if (!pCharData2->GETACTION_QUICKSLOT(ByteStream)) return DB_ERROR;
	ByteStream.GetBuffer(pBuffer, dwSize);	
	if (pBuffer == NULL || dwSize == 0) return DB_ERROR;
	{
		//std::strstream strActionSlot;
		//strActionSlot << _T("UPDATE ChaInfo SET ChaInfo.ChaActionSlot=? WHERE (ChaNum=" <<  dwChaNum << ")");
		//strActionSlot << std::ends;

		TCHAR szTemp[128] = {0};
		_snprintf( szTemp, 128, "UPDATE ChaInfo SET ChaInfo.ChaActionSlot=? WHERE (ChaNum=%u)", dwChaNum );

		if (m_pGameDB->WriteImage( szTemp, dwChaNum, (BYTE *) pBuffer, dwSize ) != DB_OK)
			return DB_ERROR;

		//strActionSlot.freeze( false );	// Note : std::strstream�� freeze. �� �ϸ� Leak �߻�.
		pBuffer = NULL;
	}

	// Put on item
	if (!pCharData2->GETPUTONITEMS_BYBUF(ByteStream)) return DB_ERROR;
	ByteStream.GetBuffer(pBuffer, dwSize);
	if (pBuffer == NULL || dwSize == 0) return DB_ERROR;
	{
		//std::strstream strPutOnItems;
		//strPutOnItems << _T("UPDATE ChaInfo SET ChaInfo.ChaPutOnItems=? WHERE (ChaNum=" <<  dwChaNum << ")");
		//strPutOnItems << std::ends;

		TCHAR szTemp[128] = {0};
		_snprintf( szTemp, 128, "UPDATE ChaInfo SET ChaInfo.ChaPutOnItems=? WHERE (ChaNum=%u)", dwChaNum );

		if (m_pGameDB->WriteImage( szTemp, dwChaNum, (BYTE *) pBuffer, dwSize ) != DB_OK)
			return DB_ERROR;

		//strPutOnItems.freeze( false );	// Note : std::strstream�� freeze. �� �ϸ� Leak �߻�.
		pBuffer = NULL;
	}	

	// Inventory
	ByteStream.ClearBuffer();
	if (!pCharData2->GETINVENTORYE_BYBUF(ByteStream)) return DB_ERROR;
	ByteStream.GetBuffer(pBuffer, dwSize);	
	if (pBuffer == NULL || dwSize == 0) return DB_ERROR;
	{
		//std::strstream strChaInven;
		//strChaInven << _T("UPDATE ChaInfo SET ChaInfo.ChaInven=? WHERE (ChaNum=" <<  dwChaNum << ")");
		//strChaInven << std::ends;

		TCHAR szTemp[128] = {0};
		_snprintf( szTemp, 128, "UPDATE ChaInfo SET ChaInfo.ChaInven=? WHERE (ChaNum=%u)", dwChaNum );

		if (m_pGameDB->WriteImage( szTemp, dwChaNum, (BYTE *) pBuffer, dwSize ) != DB_OK)
			return DB_ERROR;

		//strChaInven.freeze( false );	// Note : std::strstream�� freeze. �� �ϸ� Leak �߻�.
		pBuffer = NULL;
	}	

#if defined(VN_PARAM) //vietnamtest%%%
	// VT ADD Inventory Save
	ByteStream.ClearBuffer();
	if (!pCharData2->GETVTADDINVENTORYE_BYBUF(ByteStream)) return DB_ERROR;
	ByteStream.GetBuffer(pBuffer, dwSize);	
	if (pBuffer == NULL || dwSize == 0) return DB_ERROR;
	{
		//std::strstream strChaInven;
		//strChaInven << _T("UPDATE ChaInfo SET ChaInfo.ChaInven=? WHERE (ChaNum=" <<  dwChaNum << ")");
		//strChaInven << std::ends;

		TCHAR szTemp[128] = {0};
		_snprintf( szTemp, 128, "UPDATE ChaInfo SET ChaInfo.VTAddInven=? WHERE (ChaNum=%u)", dwChaNum );

		if (m_pGameDB->WriteImage( szTemp, dwChaNum, (BYTE *) pBuffer, dwSize ) != DB_OK)
			return DB_ERROR;

		//strChaInven.freeze( false );	// Note : std::strstream�� freeze. �� �ϸ� Leak �߻�.
		pBuffer = NULL;
	}
#endif

#if defined(TW_PARAM) || defined(_RELEASED)	|| defined(HK_PARAM) 
	// �븸 ��ŷ������ ���ؼ� �α׾ƿ� �ϱ��� ChaLevel�̶� ChaMoney �� DB�� ����

	// ������ GameMoney�� ��ȣȭ �Ѵ�.
	char szTempMoney[CHAR_TEMPMONEY];
	LONGLONG lnTempMoney = pCharData2->m_lnMoney;
	//LONGLONG lnTempValue = (dwChaNum * pCharData2->m_wLevel);

	lnTempMoney <<= 0x04;
	//lnTempMoney += lnTempValue;

	sprintf( szTempMoney, "%I64d", lnTempMoney );
	size_t i;
	for( i = 0; i < strlen(szTempMoney); i++ )
	{
		szTempMoney[i] += 20;
	}

	TCHAR szTemp1[256] = {0};
	_snprintf( szTemp1, 512, "Exec sp_InsertChaLastInfo %d, '%s', %u",
		pCharData2->m_wLevel,szTempMoney,dwChaNum );

	if (m_pGameDB->ExecuteSQLChecked(szTemp1, FALSE) != DB_OK)
	{
		//		strTemp.freeze( false );	// Note : std::strstream�� freeze. �� �ϸ� Leak �߻�.
		return DB_ERROR;
	}

	lnTempMoney = pCharData2->m_lnStorageMoney;
//	lnTempValue = (dwUserNum);

	lnTempMoney <<= 0x04;
//	lnTempMoney += lnTempValue;	

	sprintf( szTempMoney, "%I64d", lnTempMoney );
	for( i = 0; i < strlen(szTempMoney); i++ )
	{
		szTempMoney[i] += 20;
	}

	TCHAR szTemp2[256] = {0};
	_snprintf( szTemp2, 512, "Exec sp_InsertUserLastInfo %u, '%s'",
		pCharData2->GetUserID(),szTempMoney);

	if (m_pGameDB->ExecuteSQLChecked(szTemp2, FALSE) != DB_OK)
	{
		return DB_ERROR;
	}
#endif

	// Character Quest information
	if (!pCharData2->GETQUESTPLAY(ByteStream)) return DB_ERROR;
	ByteStream.GetBuffer(pBuffer, dwSize);
	if (pBuffer == NULL || dwSize == 0) return DB_ERROR;
	{
		//std::strstream strQuest;
		//strQuest << "UPDATE ChaInfo SET ChaInfo.ChaQuest=? WHERE (ChaNum=" <<  dwChaNum << ")";
		//strQuest << std::ends;

		TCHAR szTemp[256] = {0};
		_snprintf( szTemp, 256, "UPDATE ChaInfo SET ChaInfo.ChaQuest=? WHERE (ChaNum=%u)", dwChaNum );

		if (m_pGameDB->WriteImage( szTemp, dwChaNum, (BYTE *) pBuffer, dwSize ) != DB_OK)
			return DB_ERROR;

		pBuffer = NULL;
		//strQuest.freeze( false );	// Note : std::strstream�� freeze. �� �ϸ� Leak �߻�.
	}

	if (!pCharData2->GETITEMCOOLTIME_BYBUF(ByteStream)) return DB_ERROR;
	ByteStream.GetBuffer(pBuffer, dwSize);
	if (pBuffer == NULL || dwSize == 0) return DB_ERROR;
	{
		//std::strstream strQuest;
		//strQuest << "UPDATE ChaInfo SET ChaInfo.ChaQuest=? WHERE (ChaNum=" <<  dwChaNum << ")";
		//strQuest << std::ends;

		TCHAR szTemp[256] = {0};
		_snprintf( szTemp, 256, "UPDATE ChaInfo SET ChaInfo.ChaCoolTime=? WHERE (ChaNum=%u)", dwChaNum );

		if (m_pGameDB->WriteImage( szTemp, dwChaNum, (BYTE *) pBuffer, dwSize ) != DB_OK)
			return DB_ERROR;

		pBuffer = NULL;
		//strQuest.freeze( false );	// Note : std::strstream�� freeze. �� �ϸ� Leak �߻�.
	}	

	/*itemfood system, Juver, 2017/05/26 */
	if (!pCharData2->GETITEMFOOD_BYBUF(ByteStream)) return DB_ERROR;
	ByteStream.GetBuffer(pBuffer, dwSize);
	if (pBuffer == NULL || dwSize == 0) return DB_ERROR;
	{
		TCHAR szTemp[256] = {0};
		_snprintf( szTemp, 256, "UPDATE ChaInfo SET ChaInfo.ChaItemFood=? WHERE (ChaNum=%u)", dwChaNum );

		if (m_pGameDB->WriteImage( szTemp, dwChaNum, (BYTE *) pBuffer, dwSize ) != DB_OK)
			return DB_ERROR;

		pBuffer = NULL;
	}	

	/*activity system, Juver, 2017/10/23 */
	if (!pCharData2->GETACTIVITY_BYBUF(ByteStream)) return DB_ERROR;
	ByteStream.GetBuffer(pBuffer, dwSize);
	if (pBuffer == NULL || dwSize == 0) return DB_ERROR;
	{
		TCHAR szTemp[256] = {0};
		_snprintf( szTemp, 256, "UPDATE ChaInfo SET ChaInfo.ChaActivity=? WHERE (ChaNum=%u)", dwChaNum );
		if (m_pGameDB->WriteImage( szTemp, dwChaNum, (BYTE *) pBuffer, dwSize ) != DB_OK)
			return DB_ERROR;
		pBuffer = NULL;
	}	
	
	/*Codex System, Jhoniex 2/14/2024 */
	if (!pCharData2->GETCODEX_BYBUF(ByteStream)) return DB_ERROR;
	ByteStream.GetBuffer(pBuffer, dwSize);
	if (pBuffer == NULL || dwSize == 0) return DB_ERROR;
	{
		TCHAR szTemp[256] = {0};
		_snprintf( szTemp, 256, "UPDATE ChaInfo SET ChaInfo.ChaCodex=? WHERE (ChaNum=%u)", dwChaNum );
		if (m_pGameDB->WriteImage( szTemp, dwChaNum, (BYTE *) pBuffer, dwSize ) != DB_OK)
			return DB_ERROR;
		pBuffer = NULL;
	}	

    // ����� �κ��丮 ����
	if ( pCharData2->m_bServerStorage )
	{
		if (!pCharData2->GETSTORAGE_BYBUF(ByteStream)) return DB_ERROR;
		ByteStream.GetBuffer(pBuffer, dwSize);		
		if (pBuffer == NULL || dwSize == 0) return DB_ERROR;
		{
			if (WriteUserInven(CCfg::GetInstance()->GetServerGroup(),
							pCharData2->m_lnStorageMoney, 
							pCharData2->GetUserID() , 
							(BYTE *) pBuffer, 
							dwSize) != DB_OK) return DB_ERROR;
		}
	}

	return DB_OK;
}

/*ufdev roll back v.1*/
// ĳ���� �κ��丮�� �����Ѵ� (Inventory Only)
int	COdbcManager::SaveCharacterInventoryOnly(LPVOID _pbuffer)
{	
	if (_pbuffer == NULL || m_pGameDB == NULL) return DB_ERROR;

	SCHARDATA2* pCharData2 = reinterpret_cast<SCHARDATA2*> ( _pbuffer );
	// Only the trusted account-claim path sets this after a synchronous full
	// DB_OK, then freezes/removes the actor before another queued message.
	// The uncertain claim changed inventory only; reload its authoritative DB
	// image instead of writing this detached pre-claim snapshot or retrying it.
	if (pCharData2->m_dwAccountRewardGeneration==UFAccountReward::PresavedReloadOnly)
		return UFAccountReward::ValidIdentity(pCharData2->GetUserID(),pCharData2->m_dwCharID) &&
			pCharData2->m_wLevel>0 ? DB_OK : DB_ERROR;

	DWORD dwChaNum = pCharData2->m_dwCharID;
	UFRebirth::DatabaseScope rewardScope(m_pGameDB,dwChaNum);
	DWORD rewardGeneration=0;
	if (!UFAccountReward::ReadGeneration(rewardScope,pCharData2->GetUserID(),dwChaNum,rewardGeneration) ||
		rewardGeneration!=pCharData2->m_dwAccountRewardGeneration) return DB_ERROR;
	
	// ��ŷ�� ĳ������ ��� ������ 0 ���� ���õ� ���ɼ��� ����.	
	if (dwChaNum == 0 || pCharData2->m_wLevel == 0)
	{
		return DB_ERROR;
	}
	
	CByteStream ByteStream;
	LPBYTE pBuffer = NULL;
	DWORD dwSize = 0;
	
	// Inventory
	ByteStream.ClearBuffer();
	pCharData2->GETINVENTORYE_BYBUF(ByteStream);
	ByteStream.GetBuffer(pBuffer, dwSize);	
	if (pBuffer != NULL)
	{
		TCHAR szTemp[128] = {0};
		_snprintf( szTemp, 128, "UPDATE ChaInfo SET ChaInfo.ChaInven=? WHERE (ChaNum=%u)", dwChaNum );

		int nResult = m_pGameDB->WriteImage( szTemp, dwChaNum, (BYTE *) pBuffer, dwSize );		

		pBuffer = NULL;

		if (nResult != DB_OK)
		{
			return DB_ERROR;
		}
	}

	return DB_OK;
}
/*ufdev roll back v.1*/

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
int	COdbcManager::SaveChaPos(
	DWORD dwChaNum, 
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
{

	TCHAR szTemp[512] = {0};
	_snprintf( szTemp, 512, "UPDATE ChaInfo SET "
							 "ChaStartMap=%d"
							 ", ChaStartGate=%d"
							 ", ChaPosX=%f"
							 ", ChaPosY=%f"
							 ", ChaPosZ=%f"
							 ", ChaSaveMap=%d"
							 ", ChaSavePosX=%f"
							 ", ChaSavePosY=%f"
							 ", ChaSavePosZ=%f"
							 ", ChaReturnMap=%d"
							 ", ChaReturnPosX=%f"
							 ", ChaReturnPosY=%f"
							 ", ChaReturnPosZ=%f"
							 " WHERE ChaNum=%u",
							(int) dwStartMapID,
							(int) dwStartGate,
							fStartPosX,
							fStartPosY,
							fStartPosZ,
							(int) dwSaveMapID,
							fSavePosX,
							fSavePosY,
							fSavePosZ,
							(int) dwLastCallMapID,
							fLastCallPosX,
							fLastCallPosY,
							fLastCallPosZ,
							dwChaNum );

	if (m_pGameDB->ExecuteSQL(szTemp) != DB_OK)
	{
		//strTemp.freeze( false );	// Note : std::strstream�� freeze. �� �ϸ� Leak �߻�.
		return DB_ERROR;
	}
	else
	{
		//strTemp.freeze( false );	// Note : std::strstream�� freeze. �� �ϸ� Leak �߻�.
		return DB_OK;
	}
}
