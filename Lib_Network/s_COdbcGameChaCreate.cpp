#include "stdafx.h"
#include "../Lib_Client/G-Logic/RanLife/RanLifeAdmissionPolicy.h"
#include "../Lib_Client/G-Logic/RanLife/RanLifeMode.h"
#include "s_COdbcManager.h"
#include "RanLifePvPGuildGuard.h"
#include "s_CDbAction.h"
#include "../Lib_Client/G-Logic/GLogicEx.h"
#include "../Lib_Client/G-Logic/GLServerAIConfig.h"
#include "../Lib_Client/G-Logic/RanLife/RanLife.h"

namespace RanLifePvPGuildGuard
{
    bool ReadCurrent(Settings& settings)
    {
        settings=Settings();
        char path[MAX_PATH]={0};
        const DWORD length=GetModuleFileNameA(NULL,path,MAX_PATH);
        char* name=length && length<MAX_PATH ? strrchr(path,'\\') : NULL;
        if (!name || FAILED(StringCchCopyA(name+1,MAX_PATH-(name+1-path),"RanLifeHunt.ini"))) return false;
        const DWORD attributes=GetFileAttributesA(path);
        if (attributes==INVALID_FILE_ATTRIBUTES || (attributes&FILE_ATTRIBUTE_DIRECTORY)) return false;
        char text[32]={0};
        const DWORD enabledLength=GetPrivateProfileStringA("PvPGuild","Enabled","",text,sizeof(text),path);
        unsigned long enabled=0;
        if (!enabledLength || enabledLength>=sizeof(text)-1 || !ParseUnsigned(text,enabled) || enabled!=1) return false;
        const char* keys[LEADER_COUNT]={"School1Leader","School2Leader","School3Leader",
            "School1Leader2","School2Leader2","School3Leader2"};
        for (unsigned i=0;i<LEADER_COUNT;++i)
        {
            text[0]=0;
            const DWORD n=GetPrivateProfileStringA("PvPGuild",keys[i],"",text,sizeof(text),path);
            if (!n || n>=sizeof(text)-1 || !ParseUnsigned(text,settings.leaders[i])) return false;
        }
        settings.valid=ValidLeaders(settings.leaders);
        return settings.valid;
    }
    static Settings LoadSnapshot()
    {
        Settings settings;
        ReadCurrent(settings);
        return settings;
    }
    const Settings& Snapshot()
    {
        static const Settings settings=LoadSnapshot();
        return settings;
    }
}

static void SetRanLifeHuntGuardReason(char* reason,size_t capacity,const char* text)
{
    if (reason && capacity) StringCchCopyA(reason,capacity,text ? text : "");
}
static bool BuildRanLifeHuntGuard(std::string& sql,char* reason,size_t reasonCapacity)
{
    const RanLifePvPGuildGuard::Settings& pinned=RanLifePvPGuildGuard::Snapshot();
    RanLifePvPGuildGuard::Settings current;
    if (!RanLifePvPGuildGuard::ReadCurrent(current) || !RanLifePvPGuildGuard::Same(pinned,current))
    {
        SetRanLifeHuntGuardReason(reason,reasonCapacity,"Hunt command stopped: PvPGuild configuration missing, invalid or changed; check six leaders and restart");
        return false;
    }
    if (!RanLifePvPGuildGuard::BuildSql(pinned,sql))
    {
        SetRanLifeHuntGuardReason(reason,reasonCapacity,"Hunt command stopped: cannot validate PvP guild configuration");
        return false;
    }
    return true;
}
#ifdef _DEBUG
#define new DEBUG_NEW
#endif
/**
* ���ο� ĳ���͸� �����Ѵ�.
*/
int COdbcManager::CreateNewCharacter(SCHARDATA2* pCharData2)
{
	return CreateCharacterWithExpectedIdentity( pCharData2, 0 );
}


int COdbcManager::CreateCharacterWithExpectedIdentity(SCHARDATA2* pCharData2,
	DWORD dwExpectedChaNum)
{
	SQLRETURN	sReturn = 0;

	DWORD dwUserNum = pCharData2->GetUserID(); // ����ڹ�ȣ
	DWORD dwSvrNum  = pCharData2->m_dwServerID; // �����׷��ȣ	
	if ( dwExpectedChaNum )
	{
		if ( !IsRanLifeReservedIdentity(dwExpectedChaNum) ||
			 dwUserNum != dwExpectedChaNum ) return DB_ERROR;
	}
	else if ( IsRanLifeReservedIdentity(dwUserNum) )
	{
		// Reserved identities may only be created through the RanLife path.
		return DB_ERROR;
	}

	TCHAR szInsert[3072] = {0};
	_snprintf( szInsert, sizeof(szInsert)-1, "INSERT INTO ChaInfo(UserNum, SGNum, ChaName, ChaTribe, ChaClass, "
		"ChaSchool, ChaHair, ChaFace, ChaLiving, "
		"ChaBright, ChaLevel, ChaMoney, ChaDex, ChaIntel, "
		"ChaStrong, ChaPower, ChaSpirit, ChaStrength, ChaStRemain, "
		"ChaAttackP, ChaDefenseP, ChaFightA, ChaShootA, ChaExp, "
		"ChaSkillPoint, ChaHP, ChaMP, ChaSP, ChaPK, "
		"ChaStartMap, ChaStartGate, ChaPosX, ChaPosY, ChaPosZ, "
		"ChaHairColor, ChaSex, ChaReExp, ChaScaleRange, ChaCP, "
		"ChaBadge, ChaEquipmentLockEnable, ChaEquipmentLockStatus, "
		"ChaColorName, ChaFeedStyle, "
		"ChaSkills, ChaSkillSlot, ChaActionSlot, ChaPutOnItems, ChaInven, ChaQuest, ChaItemFood,"
		"ChaActivity, ChaCodex ) Values ( "
		"%u,%u,'%s',%d,%d,%u,%u,%u,%d,"
		"%d,%u,%I64d,%u,%u,%u,%u,%u,%u,%u,"
		"%u,%u,%u,%u,%I64d,%u,%u,%u,%u,%u,"
		"%u,%u,%f,%f,%f,%u,%u,%I64d,%f,%u,"
		"'%s',%u,%u,"
		"%u,%u,"
		"'','','','','','','',"
		"'','' )",
		dwUserNum,
		dwSvrNum,
		pCharData2->m_szName,
		pCharData2->m_emTribe,
		pCharData2->m_emClass,

		pCharData2->m_wSchool,
		pCharData2->m_wHair,
		pCharData2->m_wFace,
		pCharData2->m_nLiving,

		pCharData2->m_nBright,
		pCharData2->m_wLevel,
		pCharData2->m_lnMoney,
		pCharData2->m_sStats.wDex,
		pCharData2->m_sStats.wInt,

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

		pCharData2->m_wHairColor,
		pCharData2->m_wSex,
		pCharData2->m_lnReExp,
		pCharData2->m_fScaleRange,
		pCharData2->m_sCombatPoint.wNow,	/*combatpoint logic, Juver, 2017/05/27 */
		pCharData2->m_szBadge,				/*activity system, Juver, 2017/11/04 */

		pCharData2->m_bEnableEquipmentLock,	/*equipment lock, Juver, 2018/01/13 */
		pCharData2->m_bEquipmentLockStatus,	/*equipment lock, Juver, 2018/01/13 */
		pCharData2->m_wColorName,	/* 5-15-23 Change Color Name Card - ufdev */
		pCharData2->m_wFeedStyle	/* 8-5-23 Change Feed Style - ufdev */

		); 
	szInsert[sizeof(szInsert)-1] = 0;

	TCHAR szTemp[4096] = {0};
	if ( dwExpectedChaNum )
	{
		// The deployment migration reseeds ChaInfo to 19999.  Hold an exclusive
		// table lock for the identity check and insert so an ordinary character
		// cannot consume an identity reserved for a RanLife actor.
		_snprintf( szTemp, sizeof(szTemp)-1,
			"SET NOCOUNT ON; SET XACT_ABORT ON; BEGIN TRAN; "
			"DECLARE @Rows bigint; SELECT @Rows=COUNT_BIG(*) FROM dbo.ChaInfo WITH(TABLOCKX,HOLDLOCK); "
			"IF CONVERT(bigint,IDENT_CURRENT(N'dbo.ChaInfo'))+CONVERT(bigint,IDENT_INCR(N'dbo.ChaInfo'))<>%u "
			"BEGIN ROLLBACK TRAN; RAISERROR('Ran Life ChaNum sequence is not aligned.',16,1); RETURN; END; "
			"%s; COMMIT TRAN;", dwExpectedChaNum, szInsert );
	}
	else
	{
		// During the one-time population build, ordinary characters must not
		// consume the reserved 20000..20499 ChaNum block.  Once all 500 AI rows
		// exist, the normal identity sequence continues at 20500.
		_snprintf( szTemp, sizeof(szTemp)-1,
			"SET NOCOUNT ON; SET XACT_ABORT ON; BEGIN TRAN; "
			"DECLARE @Rows bigint,@Next bigint; SELECT @Rows=COUNT_BIG(*) FROM dbo.ChaInfo WITH(TABLOCKX,HOLDLOCK); "
			"SET @Next=CONVERT(bigint,IDENT_CURRENT(N'dbo.ChaInfo'))+CONVERT(bigint,IDENT_INCR(N'dbo.ChaInfo')); "
			"IF @Next BETWEEN %u AND %u BEGIN ROLLBACK TRAN; "
			"RAISERROR('ChaNum is reserved for Ran Life population provisioning.',16,1); RETURN; END; "
			"%s; COMMIT TRAN;", RANLIFE_VIRTUAL_USER_BASE,
			RANLIFE_VIRTUAL_USER_LIMIT, szInsert );
	}
	szTemp[sizeof(szTemp)-1] = 0;

	ODBC_STMT* pConn2 = m_pGameDB->GetConnection();
	if (!pConn2) return DB_ERROR;

	sReturn = ::SQLExecDirect(pConn2->hStmt,
		(SQLCHAR*)szTemp, 
		SQL_NTS);

	if ((sReturn != SQL_SUCCESS) && (sReturn != SQL_SUCCESS_WITH_INFO)) 
	{
//		Print(szTemp);		
//		Print(GetErrorString(pConn2->hStmt));
		m_pGameDB->FreeConnection(pConn2);

		//strTemp.freeze( false );	// Note : std::strstream�� freeze. �� �ϸ� Leak �߻�.
		return DB_ERROR;
	}

	// �ߺ�ĳ���Ͱ� ����
	if (sReturn == SQL_ERROR) 
	{
		// Print(GetErrorString(pConn2->hStmt));
		m_pGameDB->FreeConnection(pConn2);

		//strTemp.freeze( false );	// Note : std::strstream�� freeze. �� �ϸ� Leak �߻�.
		return DB_CHA_DUF;
	}
	// m_pGameDB->FreeStmt(pStmt2);

	SQLINTEGER nChaNewNum=0; SQLLEN cbChaNewNum=SQL_NTS;
	if ( dwExpectedChaNum )
	{
		nChaNewNum = (SQLINTEGER)dwExpectedChaNum;
		pCharData2->m_dwCharID = dwExpectedChaNum;
	}
	else
	{
		// ĳ���� ��������
		// ������ ĳ������ ������ȣ�� �����´�.
		// ChaNameInfo Table�� Ʈ���ŷ� ���ؼ� SELECT cast(SCOPE_IDENTITY() as int) ���� ���
		sReturn = ::SQLExecDirect(pConn2->hStmt,
			(SQLCHAR*) "SELECT cast(SCOPE_IDENTITY() as int)", SQL_NTS);

		if ((sReturn != SQL_SUCCESS) && (sReturn != SQL_SUCCESS_WITH_INFO))
		{
			Print(GetErrorString(pConn2->hStmt));
			m_pGameDB->FreeConnection(pConn2);
			return DB_ERROR;
		}

		while(true)
		{
			sReturn = ::SQLFetch(pConn2->hStmt);
			if (sReturn == SQL_ERROR || sReturn == SQL_SUCCESS_WITH_INFO)
			{
				Print(szTemp);
				Print(GetErrorString(pConn2->hStmt));
				m_pGameDB->FreeConnection(pConn2);
				return DB_ERROR;
			}
			if (sReturn == SQL_SUCCESS || sReturn == SQL_SUCCESS_WITH_INFO)
			{
				::SQLGetData(pConn2->hStmt, 1, SQL_C_LONG, &nChaNewNum, 0, &cbChaNewNum);
				pCharData2->m_dwCharID = nChaNewNum;
			}
			else
			{
				break;
			}
			Sleep( 0 );
		}
	}
	//strTemp.freeze( false );	// Note : std::strstream�� freeze. �� �ϸ� Leak �߻�.

	m_pGameDB->FreeConnection(pConn2);

	CByteStream ByteStream;
	LPBYTE pBuffer = NULL;
	DWORD dwSize = 0;

	// Character Skill 
	pCharData2->GETEXPSKILLS_BYBUF(ByteStream);		
	ByteStream.GetBuffer(pBuffer, dwSize);
	if (pBuffer != NULL)
	{	
		//std::strstream strSkillls;
		//strSkillls << "UPDATE ChaInfo SET ChaInfo.ChaSkills=? WHERE (ChaNum=" <<  nChaNewNum << ")";
		//strSkillls << std::ends;

		TCHAR szTemp[128] = {0};
		_snprintf( szTemp, 128, "UPDATE ChaInfo SET ChaInfo.ChaSkills=? WHERE (ChaNum=%d)", nChaNewNum );
		m_pGameDB->WriteImage(szTemp, nChaNewNum, (BYTE *) pBuffer, dwSize);

		//strSkillls.freeze( false );	// Note : std::strstream�� freeze. �� �ϸ� Leak �߻�.
		pBuffer = NULL;
	}	

	// Character Skill Quick Slot
	pCharData2->GETSKILL_QUICKSLOT(ByteStream);
	ByteStream.GetBuffer(pBuffer, dwSize);
	if (pBuffer != NULL)
	{
		//std::strstream strSkillSlot;
		//strSkillSlot << "UPDATE ChaInfo SET ChaInfo.ChaSkillSlot=? WHERE (ChaNum=" <<  nChaNewNum << ")";
		//strSkillSlot << std::ends;

		TCHAR szTemp[128] = {0};
		_snprintf( szTemp, 128, "UPDATE ChaInfo SET ChaInfo.ChaSkillSlot=? WHERE (ChaNum=%d)", nChaNewNum );
		m_pGameDB->WriteImage(szTemp, nChaNewNum, (BYTE *) pBuffer, dwSize);

		//strSkillSlot.freeze( false );	// Note : std::strstream�� freeze. �� �ϸ� Leak �߻�.
		pBuffer = NULL;
	}

	// Character Action Quick Slot
	pCharData2->GETACTION_QUICKSLOT(ByteStream);		
	ByteStream.GetBuffer(pBuffer, dwSize);
	if (pBuffer != NULL)
	{
		//std::strstream strActionSlot;
		//strActionSlot << "UPDATE ChaInfo SET ChaInfo.ChaActionSlot=? WHERE (ChaNum=" <<  nChaNewNum << ")";
		//strActionSlot << std::ends;

		TCHAR szTemp[128] = {0};
		_snprintf( szTemp, 128, "UPDATE ChaInfo SET ChaInfo.ChaActionSlot=? WHERE (ChaNum=%d)", nChaNewNum );
		m_pGameDB->WriteImage(szTemp, nChaNewNum, (BYTE *) pBuffer, dwSize);

		//strActionSlot.freeze( false );	// Note : std::strstream�� freeze. �� �ϸ� Leak �߻�.
		pBuffer = NULL;
	}

	// Character Put on item
	pCharData2->GETPUTONITEMS_BYBUF(ByteStream);
	ByteStream.GetBuffer(pBuffer, dwSize);
	if (pBuffer != NULL)
	{
		//std::strstream strPutOnItems;
		//strPutOnItems << "UPDATE ChaInfo SET ChaInfo.ChaPutOnItems=? WHERE (ChaNum=" <<  nChaNewNum << ")";
		//strPutOnItems << std::ends;

		TCHAR szTemp[128] = {0};
		_snprintf( szTemp, 128, "UPDATE ChaInfo SET ChaInfo.ChaPutOnItems=? WHERE (ChaNum=%d)", nChaNewNum );
		m_pGameDB->WriteImage(szTemp, nChaNewNum, (BYTE *) pBuffer, dwSize);

		//strPutOnItems.freeze( false );	// Note : std::strstream�� freeze. �� �ϸ� Leak �߻�.
		pBuffer = NULL;
	}

	// Character Inventory
	ByteStream.ClearBuffer();
	pCharData2->GETINVENTORYE_BYBUF(ByteStream);
	ByteStream.GetBuffer(pBuffer, dwSize);	
	if (pBuffer != NULL)
	{
		//std::strstream strInven;
		//strInven << "UPDATE ChaInfo SET ChaInfo.ChaInven=? WHERE (ChaNum=" <<  nChaNewNum << ")";
		//strInven << std::ends;

		TCHAR szTemp[128] = {0};
		_snprintf( szTemp, 128, "UPDATE ChaInfo SET ChaInfo.ChaInven=? WHERE (ChaNum=%d)", nChaNewNum );
		m_pGameDB->WriteImage(szTemp, nChaNewNum, (BYTE *) pBuffer, dwSize);

		//strInven.freeze( false );	// Note : std::strstream�� freeze. �� �ϸ� Leak �߻�.
		pBuffer = NULL;
	}

	// Character Quest information
	pCharData2->GETQUESTPLAY(ByteStream);
	ByteStream.GetBuffer(pBuffer, dwSize);
	if (pBuffer != NULL)
	{
		//std::strstream strQuest;
		//strQuest << "UPDATE ChaInfo SET ChaInfo.ChaQuest=? WHERE (ChaNum=" <<  nChaNewNum << ")";
		//strQuest << std::ends;

		TCHAR szTemp[256] = {0};
		_snprintf( szTemp, 256, "UPDATE ChaInfo SET ChaInfo.ChaQuest=? WHERE (ChaNum=%d)", nChaNewNum );
		m_pGameDB->WriteImage(szTemp, nChaNewNum, (BYTE *) pBuffer, dwSize);

		//strQuest.freeze( false );	// Note : std::strstream�� freeze. �� �ϸ� Leak �߻�.
		pBuffer = NULL;
	}

	/*itemfood system, Juver, 2017/05/26 */
	pCharData2->GETITEMFOOD_BYBUF(ByteStream);
	ByteStream.GetBuffer(pBuffer, dwSize);
	if (pBuffer != NULL)
	{
		TCHAR szTemp[256] = {0};
		_snprintf( szTemp, 256, "UPDATE ChaInfo SET ChaInfo.ChaItemFood=? WHERE (ChaNum=%d)", nChaNewNum );
		m_pGameDB->WriteImage( szTemp, nChaNewNum, (BYTE *) pBuffer, dwSize );
		pBuffer = NULL;
	}	

	/*activity system, Juver, 2017/10/23 */
	pCharData2->GETACTIVITY_BYBUF(ByteStream);
	ByteStream.GetBuffer(pBuffer, dwSize);
	if (pBuffer != NULL)
	{
		TCHAR szTemp[256] = {0};
		_snprintf( szTemp, 256, "UPDATE ChaInfo SET ChaInfo.ChaActivity=? WHERE (ChaNum=%d)", nChaNewNum );
		m_pGameDB->WriteImage( szTemp, nChaNewNum, (BYTE *) pBuffer, dwSize );
		pBuffer = NULL;
	}		
	
	/*Codex System, Jhoniex 2/14/2024 */
	pCharData2->GETCODEX_BYBUF(ByteStream);
	ByteStream.GetBuffer(pBuffer, dwSize);
	if (pBuffer != NULL)
	{
		TCHAR szTemp[256] = {0};
		_snprintf( szTemp, 256, "UPDATE ChaInfo SET ChaInfo.ChaCodex=? WHERE (ChaNum=%d)", nChaNewNum );
		m_pGameDB->WriteImage( szTemp, nChaNewNum, (BYTE *) pBuffer, dwSize );
		pBuffer = NULL;
	}

	// User Inventory
	// 1. Check User Inven		
	// 2. If exist skip
	// 3. not exist, write iventory image
	bool bInven = CheckInven(CCfg::GetInstance()->GetServerGroup(), dwUserNum);
	if (!bInven)
	{
		MakeUserInven(CCfg::GetInstance()->GetServerGroup(), dwUserNum);
	}

#if defined ( TW_PARAM ) || defined ( HK_PARAM ) 
	// �븸,ȫ��
	// ĳ���� ������ Temp Table�� ĳ���� ������ �ݾ� ������ ��ȣȭ �ؼ� ������ �δ� �κ�
	int nReturn = InsertCharInfoTemp( nChaNewNum );
#endif

	return nChaNewNum;
}


// �븸,ȫ��
// ĳ���� ������ Temp Table�� ĳ���� ������ �ݾ� ������ ��ȣȭ �ؼ� ������ �д�.
int	COdbcManager::InsertCharInfoTemp( int nChaNum )
{
	ODBC_STMT* pConn2 = m_pGameDB->GetConnection();
	if (!pConn2) return DB_ERROR;
	SQLRETURN	sReturn = 0;

	char szTempMoney[CHAR_TEMPMONEY];
	LONGLONG lnTempMoney = 0;
	lnTempMoney <<= 0x04;
	sprintf( szTempMoney, "%I64d", lnTempMoney );
	size_t i;
	for( i = 0; i < strlen(szTempMoney); i++ )
	{
		szTempMoney[i] += 20;
	}

	int ChaNum = nChaNum;
	int nChaLevel = 1;	

	TCHAR szTemp[256] = {0};

	_snprintf( szTemp, 256, "INSERT INTO ChaLastInfo(ChaNum, ChaLevel, ChaMoney )"
		" Values( %d,%d,'%s' )", ChaNum, nChaLevel, szTempMoney );

	sReturn = ::SQLExecDirect(pConn2->hStmt,
		(SQLCHAR*)szTemp, 
		SQL_NTS);

	if ((sReturn != SQL_SUCCESS) && (sReturn != SQL_SUCCESS_WITH_INFO)) 
	{
		Print(GetErrorString(pConn2->hStmt));
		m_pGameDB->FreeConnection(pConn2);

		return DB_ERROR;
	}

	return DB_OK;
}


// ODBC 3 uses pointer-sized indicators on x64 while the VC7.1 x86 headers use
// SQLINTEGER. Keep the source compatible with both legacy project trees.
#if defined(_WIN64)
typedef SQLLEN RANLIFE_SQLLEN;
#else
typedef SQLINTEGER RANLIFE_SQLLEN;
#endif

static bool RanLifeSqlSuccess( SQLRETURN sReturn )
{
	return sReturn == SQL_SUCCESS || sReturn == SQL_SUCCESS_WITH_INFO;
}

static bool RanLifeLeaseTokenValid( const char* szLeaseToken )
{
	if ( !szLeaseToken || strlen(szLeaseToken) != RANLIFE_LEASE_TOKEN_LENGTH-1 ) return false;
	for ( int i=0; i<RANLIFE_LEASE_TOKEN_LENGTH-1; ++i )
	{
		char c = szLeaseToken[i];
		if ( i == 8 || i == 13 || i == 18 || i == 23 )
		{
			if ( c != '-' ) return false;
		}
		else if ( !((c >= '0' && c <= '9') || (c >= 'a' && c <= 'f') || (c >= 'A' && c <= 'F')) )
		{
			return false;
		}
	}
	return true;
}

static bool RanLifeAINameValid( const char* szAIName )
{
	if ( !szAIName ) return false;
	size_t nLength = strlen( szAIName );
	if ( nLength == 0 || nLength >= CHR_ID_LENGTH ) return false;
	for ( size_t i=0; i<nLength; ++i )
	{
		unsigned char c = (unsigned char)szAIName[i];
		// CreateNewCharacter is legacy SQL text, so reject quote/control bytes here.
		if ( c < 0x20 || c == 0x7f || c == '\'' ) return false;
	}
	return true;
}


enum
{
	RANLIFE_AUTO_PROFILE_COUNT = 8,
	RANLIFE_AUTO_REPROFILE_LEASE_SECONDS = 180
};

static const EMCHARINDEX g_RanLifeAutoProfiles[RANLIFE_AUTO_PROFILE_COUNT] =
{
	GLCI_BRAWLER_M,
	GLCI_BRAWLER_W,
	GLCI_SWORDSMAN_M,
	GLCI_SWORDSMAN_W,
	GLCI_ARCHER_M,
	GLCI_ARCHER_W,
	GLCI_SHAMAN_M,
	GLCI_SHAMAN_W
};


static bool RanLifeIsEnabledAutoProfile( EMCHARINDEX emCharIndex )
{
	for ( int i=0; i<RANLIFE_AUTO_PROFILE_COUNT; ++i )
	{
		if ( g_RanLifeAutoProfiles[i] == emCharIndex ) return true;
	}
	return false;
}


static bool RanLifeBuildAutoProfile( DWORD dwUserNum, const char* szAIName,
	SCHARDATA2& sProfile )
{
	if ( !IsRanLifeReservedIdentity(dwUserNum) || !RanLifeAINameValid(szAIName) ) return false;

	const DWORD dwOrdinal = dwUserNum - RANLIFE_VIRTUAL_USER_BASE;
	WORD wSchool = WORD(dwOrdinal % GLSCHOOL_NUM);
	EMCHARINDEX emCharIndex = g_RanLifeAutoProfiles[
		(dwOrdinal / GLSCHOOL_NUM) % RANLIFE_AUTO_PROFILE_COUNT];
	bool bFound = false;
	for ( DWORD dwProbe=0; dwProbe<DWORD(GLSCHOOL_NUM*RANLIFE_AUTO_PROFILE_COUNT); ++dwProbe )
	{
		const DWORD dwProfile = dwOrdinal + dwProbe;
		wSchool = WORD(dwProfile % GLSCHOOL_NUM);
		emCharIndex = g_RanLifeAutoProfiles[
			(dwProfile / GLSCHOOL_NUM) % RANLIFE_AUTO_PROFILE_COUNT];
		if ( GLCONST_CHAR::VAID_CHAR_DATA2(wSchool, emCharIndex) )
		{
			bFound = true;
			break;
		}
	}
	if ( !bFound ) return false;

	const GLCONST_CHARCLASS& sClassData = GLCONST_CHAR::cCONSTCLASS[emCharIndex];
	const DWORD dwHairCount = sClassData.dwHAIRNUM_SELECT ?
		sClassData.dwHAIRNUM_SELECT : sClassData.dwHAIRNUM;
	const DWORD dwFaceCount = sClassData.dwHEADNUM_SELECT ?
		sClassData.dwHEADNUM_SELECT : sClassData.dwHEADNUM;
	const WORD wHair = dwHairCount ? WORD((dwOrdinal / 7) % dwHairCount) : 0;
	const WORD wFace = dwFaceCount ? WORD((dwOrdinal / 11) % dwFaceCount) : 0;
	const WORD wHairColor = WORD((dwOrdinal * 37U + 17U) & 0xFFFFU);
	const float fScale = RanLife::AutoProfileScale(dwOrdinal);

	GLCHARLOGIC sAI;
	sAI.INIT_NEW_CHAR(emCharIndex, dwUserNum,
		CCfg::GetInstance()->GetServerGroup(), szAIName,
		wSchool, wHair, wFace, wHairColor, CharIndexToGender(emCharIndex), fScale);
	sProfile.Assign(sAI);
	return true;
}

#include "RanLifeFreshProfileSqlExport.inl"

static bool RanLifeReadIdentityRow( SQLHSTMT hStmt, SRANLIFE_DBIDENTITY& sIdentity,
	char* szLeaseToken, DWORD dwTokenCapacity )
{
	sIdentity = SRANLIFE_DBIDENTITY();
	if ( szLeaseToken && dwTokenCapacity ) szLeaseToken[0] = 0;

	SQLINTEGER nUserNum = 0, nCharNum = 0, nTemplateCharNum = 0;
	SQLINTEGER nLifecycleState = 0, nEnabled = 0;
	RANLIFE_SQLLEN cbUserNum = 0, cbCharNum = 0, cbTemplateCharNum = 0;
	RANLIFE_SQLLEN cbAIName = 0, cbLifecycleState = 0, cbEnabled = 0, cbLeaseToken = 0;

	if ( !RanLifeSqlSuccess(::SQLGetData(hStmt, 1, SQL_C_LONG, &nUserNum, sizeof(nUserNum), &cbUserNum)) ||
		 cbUserNum == SQL_NULL_DATA ) return false;
	if ( !RanLifeSqlSuccess(::SQLGetData(hStmt, 2, SQL_C_LONG, &nCharNum, sizeof(nCharNum), &cbCharNum)) ) return false;
	if ( !RanLifeSqlSuccess(::SQLGetData(hStmt, 3, SQL_C_LONG, &nTemplateCharNum, sizeof(nTemplateCharNum), &cbTemplateCharNum)) ||
		 cbTemplateCharNum == SQL_NULL_DATA ) return false;
	if ( !RanLifeSqlSuccess(::SQLGetData(hStmt, 4, SQL_C_CHAR, sIdentity.szAIName,
		 sizeof(sIdentity.szAIName), &cbAIName)) || cbAIName == SQL_NULL_DATA ) return false;
	if ( !RanLifeSqlSuccess(::SQLGetData(hStmt, 5, SQL_C_LONG, &nLifecycleState,
		 sizeof(nLifecycleState), &cbLifecycleState)) || cbLifecycleState == SQL_NULL_DATA ) return false;
	if ( !RanLifeSqlSuccess(::SQLGetData(hStmt, 6, SQL_C_LONG, &nEnabled,
		 sizeof(nEnabled), &cbEnabled)) || cbEnabled == SQL_NULL_DATA ) return false;

	char szTokenBuffer[RANLIFE_LEASE_TOKEN_LENGTH] = {0};
	if ( !RanLifeSqlSuccess(::SQLGetData(hStmt, 7, SQL_C_CHAR, szTokenBuffer,
		 sizeof(szTokenBuffer), &cbLeaseToken)) ) return false;

	if ( !IsRanLifeReservedIdentity((DWORD)nUserNum) ||
		 nTemplateCharNum < 0 || nLifecycleState < 0 || nLifecycleState > 4 ||
		 !sIdentity.szAIName[0] ) return false;
	if ( cbCharNum == SQL_NULL_DATA ) nCharNum = 0;
	if ( nCharNum < 0 || (nCharNum != 0 && nCharNum != nUserNum) ) return false;

	sIdentity.dwUserNum = (DWORD)nUserNum;
	sIdentity.dwCharNum = (DWORD)nCharNum;
	sIdentity.dwTemplateCharNum = (DWORD)nTemplateCharNum;
	sIdentity.byLifecycleState = (BYTE)nLifecycleState;
	sIdentity.bEnabled = nEnabled ? TRUE : FALSE;
	sIdentity.szAIName[CHR_ID_LENGTH-1] = 0;

	if ( cbLeaseToken != SQL_NULL_DATA )
	{
		if ( !RanLifeLeaseTokenValid(szTokenBuffer) || !szLeaseToken ||
			 dwTokenCapacity < RANLIFE_LEASE_TOKEN_LENGTH ) return false;
		_snprintf( szLeaseToken, dwTokenCapacity, "%s", szTokenBuffer );
		szLeaseToken[dwTokenCapacity-1] = 0;
	}
	return true;
}

static bool RanLifeReadAffectedOne( SQLHSTMT hStmt )
{
	SQLRETURN sReturn = ::SQLFetch( hStmt );
	if ( !RanLifeSqlSuccess(sReturn) ) return false;
	SQLINTEGER nRows = 0;
	RANLIFE_SQLLEN cbRows = 0;
	sReturn = ::SQLGetData( hStmt, 1, SQL_C_LONG, &nRows, sizeof(nRows), &cbRows );
	return RanLifeSqlSuccess(sReturn) && cbRows != SQL_NULL_DATA && nRows == 1;
}


int COdbcManager::ListRanLifeIdentities( std::vector<SRANLIFE_DBIDENTITY>& vecIdentity,
	DWORD dwMaximumCount )
{
	vecIdentity.clear();
	if ( !m_pGameDB || dwMaximumCount == 0 || dwMaximumCount > 500 ) return DB_ERROR;

	ODBC_STMT* pConn = m_pGameDB->GetConnection();
	if ( !pConn ) return DB_ERROR;

	char szQuery[1024] = {0};
	_snprintf( szQuery, sizeof(szQuery)-1,
		"SELECT TOP %u UserNum,ChaNum,TemplateChaNum,CONVERT(varchar(33),AIName),"
		"LifecycleState,Enabled,CONVERT(varchar(36),LeaseToken) "
		"FROM dbo.RanLifeAI WITH(NOLOCK) "
		"WHERE Enabled=1 AND ChaNum IS NOT NULL AND LifecycleState IN(1,2) "
		"ORDER BY UserNum", dwMaximumCount );

	SQLRETURN sReturn = ::SQLExecDirect( pConn->hStmt, (SQLCHAR*)szQuery, SQL_NTS );
	if ( !RanLifeSqlSuccess(sReturn) )
	{
		Print( GetErrorString(pConn->hStmt) );
		m_pGameDB->FreeConnection( pConn );
		return DB_ERROR;
	}

	for (;;)
	{
		sReturn = ::SQLFetch( pConn->hStmt );
		if ( sReturn == SQL_NO_DATA ) break;
		if ( !RanLifeSqlSuccess(sReturn) )
		{
			Print( GetErrorString(pConn->hStmt) );
			vecIdentity.clear();
			m_pGameDB->FreeConnection( pConn );
			return DB_ERROR;
		}

		SRANLIFE_DBIDENTITY sIdentity;
		char szLeaseToken[RANLIFE_LEASE_TOKEN_LENGTH] = {0};
		if ( !RanLifeReadIdentityRow(pConn->hStmt, sIdentity, szLeaseToken,
			RANLIFE_LEASE_TOKEN_LENGTH) || !sIdentity.dwCharNum )
		{
			vecIdentity.clear();
			m_pGameDB->FreeConnection( pConn );
			return DB_ERROR;
		}
		vecIdentity.push_back( sIdentity );
	}

	m_pGameDB->FreeConnection( pConn );
	return DB_OK;
}


// Ran Life registry access is intentionally kept separate from character
// creation. Reserving an identity does not create or modify ChaInfo/UserInven.
bool COdbcManager::IsRanLifeRegistryAvailable()
{
	if ( !m_pGameDB ) return false;

	ODBC_STMT* pConn = m_pGameDB->GetConnection();
	if ( !pConn ) return false;

	const char* szQuery =
		"SELECT CASE WHEN OBJECT_ID(N'dbo.RanLifeAI',N'U') IS NOT NULL "
		"AND COL_LENGTH(N'dbo.RanLifeAI',N'UserNum') IS NOT NULL "
		"AND COL_LENGTH(N'dbo.RanLifeAI',N'ChaNum') IS NOT NULL "
		"AND COL_LENGTH(N'dbo.RanLifeAI',N'TemplateChaNum') IS NOT NULL "
		"AND COL_LENGTH(N'dbo.RanLifeAI',N'AIName') IS NOT NULL "
		"AND COL_LENGTH(N'dbo.RanLifeAI',N'LifecycleState') IS NOT NULL "
		"AND COL_LENGTH(N'dbo.RanLifeAI',N'RowVersion') IS NOT NULL "
		"THEN 1 ELSE 0 END";

	SQLRETURN sReturn = ::SQLExecDirect( pConn->hStmt, (SQLCHAR*)szQuery, SQL_NTS );
	SQLINTEGER nAvailable = 0;
	RANLIFE_SQLLEN cbAvailable = 0;
	bool bAvailable = false;

	SQLRETURN sFetch = SQL_ERROR;
	if ( sReturn == SQL_SUCCESS || sReturn == SQL_SUCCESS_WITH_INFO )
	{
		sFetch = ::SQLFetch( pConn->hStmt );
	}
	if ( sFetch == SQL_SUCCESS || sFetch == SQL_SUCCESS_WITH_INFO )
	{
		sReturn = ::SQLGetData( pConn->hStmt, 1, SQL_C_LONG,
			&nAvailable, sizeof(nAvailable), &cbAvailable );
		bAvailable = (sReturn == SQL_SUCCESS || sReturn == SQL_SUCCESS_WITH_INFO) &&
			cbAvailable != SQL_NULL_DATA && nAvailable == 1;
	}

	m_pGameDB->FreeConnection( pConn );
	return bAvailable;
}


static bool RanLifeDesiredModeValid( DWORD mode, DWORD first, DWORD count,
	DWORD mapID, DWORD radius, DWORD fieldID, DWORD channel )
{
	if (count == 0 || count > 500 || first < RANLIFE_VIRTUAL_USER_BASE ||
		first > RANLIFE_VIRTUAL_USER_LIMIT || count > RANLIFE_VIRTUAL_USER_LIMIT-first+1 ||
		fieldID >= FIELDSERVER_MAX || channel >= MAX_CHANNEL_NUMBER ||
		(mapID & 65535U) == 65535U || (mapID >> 16) == 65535U) return false;
	const DWORD last=first+count-1;
	if (mode == 1) return first >= 20050 && last <= 20499 && radius >= 50 && radius <= 300;
	if (mapID != 22 || radius != 0) return false;
	return (mode == 2 && first >= 20000 && last <= 20024) ||
		(mode == 3 && first >= 20025 && last <= 20049);
}

bool COdbcManager::IsRanLifeDesiredAvailable()
{
	if (!m_pGameDB) return false;
	ODBC_STMT* connection=m_pGameDB->GetConnection();
	if (!connection) return false;
	// A partially installed or incorrectly typed schema is not usable.
	const char* query=
		"SELECT CASE WHEN OBJECT_ID(N'dbo.RanLifeAI',N'U') IS NOT NULL AND "
		"(SELECT COUNT(*) FROM sys.columns WHERE object_id=OBJECT_ID(N'dbo.RanLifeAI') AND ("
		"(name=N'DesiredMode' AND system_type_id=48 AND is_nullable=0) OR "
		"(name=N'DesiredActive' AND system_type_id=104 AND is_nullable=0) OR "
		"(name IN(N'DesiredFieldServerID',N'DesiredChannel',N'DesiredMapMain',N'DesiredMapSub',N'DesiredRadius') "
		"AND system_type_id=56 AND is_nullable=0) OR "
		"(name=N'DesiredRevision' AND system_type_id=127 AND is_nullable=0) OR "
		"(name=N'DesiredUpdatedAt' AND system_type_id=61)))=9 THEN 1 ELSE 0 END";
	const SQLRETURN result=::SQLExecDirect(connection->hStmt,(SQLCHAR*)query,SQL_NTS);
	const bool available=RanLifeSqlSuccess(result) && RanLifeReadAffectedOne(connection->hStmt);
	m_pGameDB->FreeConnection(connection);
	return available;
}

static bool RanLifeReadDesiredRow( SQLHSTMT statement, SRANLIFE_DBDESIRED& desired )
{
	desired=SRANLIFE_DBDESIRED();
	SQLINTEGER value[10]={0};
	RANLIFE_SQLLEN length=0;
	for (SQLUSMALLINT column=1; column<=10; ++column)
	{
		const SQLRETURN result=::SQLGetData(statement,column,SQL_C_LONG,&value[column-1],
			sizeof(SQLINTEGER),&length);
		if (!RanLifeSqlSuccess(result) || length == SQL_NULL_DATA) return false;
	}
	const SQLRETURN result=::SQLGetData(statement,11,SQL_C_SBIGINT,&desired.llRevision,
		sizeof(desired.llRevision),&length);
	if (!RanLifeSqlSuccess(result) || length == SQL_NULL_DATA ||
		desired.llRevision < 0 || value[0] < 20000 || value[0] > 20499 ||
		value[1] != value[0] || value[2] < 0 || value[2] > 3 ||
		value[3] < 0 || value[3] > 65534 || value[4] < 0 || value[4] > 65534 ||
		value[5] < 0 || value[6] < 0 || value[7] < 0 ||
		(value[8] != 0 && value[8] != 1) || (value[9] != 0 && value[9] != 1)) return false;
	desired.dwUserNum=(DWORD)value[0]; desired.dwCharNum=(DWORD)value[1];
	desired.dwMode=(DWORD)value[2];
	desired.dwMapID=(DWORD)value[3] | ((DWORD)value[4] << 16);
	desired.dwRadius=(DWORD)value[5]; desired.dwFieldServerID=(DWORD)value[6];
	desired.dwChannel=(DWORD)value[7];
	desired.bActive=(value[8] && value[9]) ? TRUE : FALSE;
	if (desired.dwMode == 0)
	{
		if (value[8] || desired.dwRadius != 0 || desired.dwMapID != 0 ||
			desired.dwFieldServerID != 0 || desired.dwChannel != 0) return false;
	}
	else if (!RanLifeDesiredModeValid(desired.dwMode,desired.dwUserNum,1,
		desired.dwMapID,desired.dwRadius,desired.dwFieldServerID,desired.dwChannel)) return false;
	return true;
}

int COdbcManager::GetRanLifeDesiredState( DWORD user, SRANLIFE_DBDESIRED& row )
{
	row=SRANLIFE_DBDESIRED();
	if (!m_pGameDB || !IsRanLifeReservedIdentity(user)) return DB_ERROR;
	ODBC_STMT* connection=m_pGameDB->GetConnection();
	if (!connection) return DB_ERROR;
	char query[1024]={0};
	_snprintf(query,sizeof(query)-1,
		"SELECT UserNum,ChaNum,DesiredMode,DesiredMapMain,DesiredMapSub,DesiredRadius,"
		"DesiredFieldServerID,DesiredChannel,CONVERT(int,DesiredActive),"
		"CASE WHEN Enabled=1 AND LifecycleState IN(1,2) THEN 1 ELSE 0 END,DesiredRevision "
		"FROM dbo.RanLifeAI WITH(READCOMMITTEDLOCK) WHERE UserNum=%u "
		"AND ChaNum IS NOT NULL AND LifecycleState IN(1,2,3)",user);
	const SQLRETURN result=::SQLExecDirect(connection->hStmt,(SQLCHAR*)query,SQL_NTS);
	SRANLIFE_DBDESIRED fresh;
	const bool valid=RanLifeSqlSuccess(result) &&
		RanLifeSqlSuccess(::SQLFetch(connection->hStmt)) &&
		RanLifeReadDesiredRow(connection->hStmt,fresh) && fresh.dwUserNum == user;
	if (!RanLifeSqlSuccess(result)) Print(GetErrorString(connection->hStmt));
	m_pGameDB->FreeConnection(connection);
	if (!valid) return DB_ERROR; // Missing rows are unknown, never an implicit stop.
	row=fresh;
	return DB_OK;
}

int COdbcManager::ListRanLifeDesiredStates( std::vector<SRANLIFE_DBDESIRED>& rows,
	BOOL activeOnly )
{
	rows.clear();
	if (!m_pGameDB) return DB_ERROR;
	ODBC_STMT* connection=m_pGameDB->GetConnection();
	if (!connection) return DB_ERROR;
	// Never use NOLOCK for deployment intent: a rolled-back stop/start must not
	// become a runtime action. Publish only a fully read, validated snapshot.
	const char* query=
		"SELECT UserNum,ChaNum,DesiredMode,DesiredMapMain,DesiredMapSub,DesiredRadius,"
		"DesiredFieldServerID,DesiredChannel,CONVERT(int,DesiredActive),"
		"CASE WHEN Enabled=1 AND LifecycleState IN(1,2) THEN 1 ELSE 0 END,DesiredRevision "
		"FROM dbo.RanLifeAI WITH(READCOMMITTEDLOCK) "
		"WHERE UserNum BETWEEN 20000 AND 20499 AND ChaNum IS NOT NULL "
		"AND LifecycleState IN(1,2,3) ORDER BY UserNum";
	SQLRETURN result=::SQLExecDirect(connection->hStmt,(SQLCHAR*)query,SQL_NTS);
	std::vector<SRANLIFE_DBDESIRED> snapshot;
	bool valid=RanLifeSqlSuccess(result);
	while (valid)
	{
		result=::SQLFetch(connection->hStmt);
		if (result == SQL_NO_DATA) break;
		if (!RanLifeSqlSuccess(result)) { valid=false; break; }
		SRANLIFE_DBDESIRED desired;
		if (!RanLifeReadDesiredRow(connection->hStmt,desired)) { valid=false; break; }
		if (!activeOnly || desired.bActive) snapshot.push_back(desired);
	}
	if (!valid && !RanLifeSqlSuccess(result)) Print(GetErrorString(connection->hStmt));
	m_pGameDB->FreeConnection(connection);
	if (!valid) return DB_ERROR;
	rows.swap(snapshot);
	return DB_OK;
}

bool COdbcManager::SetRanLifeDesiredRange( DWORD mode, DWORD first, DWORD count,
	DWORD mapID, DWORD radius, DWORD fieldID, DWORD channel )
{
	if (!m_pGameDB || !RanLifeDesiredModeValid(mode,first,count,mapID,radius,fieldID,channel))
		return false;
	ODBC_STMT* connection=m_pGameDB->GetConnection();
	if (!connection) return false;
	char query[4096]={0};
	_snprintf(query,sizeof(query)-1,
		"SET NOCOUNT ON; SET XACT_ABORT ON; "
		"BEGIN TRY BEGIN TRAN; DECLARE @Rows int; "
		"SELECT @Rows=COUNT(*) FROM dbo.RanLifeAI WITH(UPDLOCK,HOLDLOCK) "
		"WHERE UserNum BETWEEN %u AND %u AND ChaNum=UserNum AND Enabled=1 AND LifecycleState IN(1,2) "
		"AND DesiredRevision<9223372036854775807 AND "
		"(DesiredActive=0 OR (DesiredMode=%u AND DesiredMapMain=%u AND DesiredMapSub=%u "
		"AND DesiredRadius=%u AND DesiredFieldServerID=%u AND DesiredChannel=%u)); "
		"IF @Rows<>%u BEGIN RAISERROR('RanLife desired range is unavailable or already assigned.',16,1); END; "
		"UPDATE dbo.RanLifeAI SET DesiredMode=%u,DesiredActive=1,DesiredMapMain=%u,DesiredMapSub=%u,"
		"DesiredRadius=%u,DesiredFieldServerID=%u,DesiredChannel=%u,"
		"DesiredRevision=DesiredRevision+1,DesiredUpdatedAt=GETDATE() "
		"WHERE UserNum BETWEEN %u AND %u; "
		"IF @@ROWCOUNT<>%u BEGIN RAISERROR('RanLife desired range changed.',16,1); END; "
		"COMMIT; SELECT 1; END TRY BEGIN CATCH IF @@TRANCOUNT>0 ROLLBACK; "
		"DECLARE @Message nvarchar(2048); SET @Message=ERROR_MESSAGE(); RAISERROR(@Message,16,1); END CATCH;",
		first,first+count-1,mode,mapID & 65535U,mapID >> 16,radius,fieldID,channel,count,
		mode,mapID & 65535U,mapID >> 16,radius,fieldID,channel,first,first+count-1,count);
	const SQLRETURN result=::SQLExecDirect(connection->hStmt,(SQLCHAR*)query,SQL_NTS);
	const bool saved=RanLifeSqlSuccess(result) && RanLifeReadAffectedOne(connection->hStmt);
	if (!RanLifeSqlSuccess(result)) Print(GetErrorString(connection->hStmt));
	m_pGameDB->FreeConnection(connection);
	return saved;
}

bool COdbcManager::SetRanLifeDesiredHunt( DWORD count, DWORD mapID,
    DWORD radius, DWORD fieldID, DWORD channel, char* reason, size_t reasonCapacity )
{
    SetRanLifeHuntGuardReason(reason,reasonCapacity,"");
    if (!m_pGameDB ||
        !RanLifeDesiredModeValid(1,20050,count,mapID,radius,fieldID,channel))
    {
        SetRanLifeHuntGuardReason(reason,reasonCapacity,"Hunt request invalid or game database unavailable");
        return false;
    }
    if (mapID==22U)
    {
        SetRanLifeHuntGuardReason(reason,reasonCapacity,"Hunt stopped: market map 22/0 has no monsters" );
        return false;
    }
        std::string protectedSql;
    if (!BuildRanLifeHuntGuard(protectedSql,reason,reasonCapacity)) return false;
const int school=RanLife::SchoolMapSchool(mapID);
    ODBC_STMT* connection=m_pGameDB->GetConnection();
    if (!connection)
    {
        SetRanLifeHuntGuardReason(reason,reasonCapacity,"Hunt request failed: game database connection unavailable");
        return false;
    }
    char query[12288]={0};
    const int written=_snprintf(query,sizeof(query)-1,
        "SET NOCOUNT ON; SET XACT_ABORT ON; BEGIN TRY BEGIN TRAN; %s "
        "DECLARE @Chosen TABLE(UserNum int PRIMARY KEY); "
        "IF EXISTS(SELECT 1 FROM dbo.RanLifeAI AS E WITH(UPDLOCK,HOLDLOCK) "
        "WHERE E.DesiredActive=1 AND E.DesiredMode=1 AND E.DesiredMapMain=%u "
        "AND E.DesiredMapSub=%u AND E.DesiredFieldServerID=%u AND E.DesiredChannel=%u "
        "AND NOT EXISTS(SELECT 1 FROM @PvPReserved AS P WHERE P.UserNum=E.UserNum)) "
        "RAISERROR('Stop the existing hunt group before assigning it again.',16,1); "
        "INSERT @Chosen(UserNum) SELECT TOP(%u) R.UserNum "
        "FROM dbo.RanLifeAI AS R WITH(UPDLOCK,HOLDLOCK) "
        "INNER JOIN dbo.ChaInfo AS C WITH(UPDLOCK,HOLDLOCK) "
        "ON C.UserNum=R.UserNum AND C.ChaNum=R.ChaNum "
        "WHERE R.UserNum BETWEEN 20050 AND 20499 AND R.ChaNum=R.UserNum "
        "AND R.Enabled=1 AND R.LifecycleState IN(1,2) AND R.DesiredActive=0 "
        "AND R.DesiredRevision<9223372036854775807 AND C.ChaDeleted=0 "
        "AND (R.LeaseToken IS NULL OR R.LeaseUntil<GETDATE()) "
        "AND NOT EXISTS(SELECT 1 FROM @PvPReserved AS P WHERE P.UserNum=R.UserNum) "
        "AND (%d<0 OR C.ChaLevel>1 OR C.ChaSchool=%d) "
        "ORDER BY CASE WHEN C.ChaSchool=%d THEN 0 ELSE 1 END,R.UserNum; "
        "IF @@ROWCOUNT<>%u RAISERROR('Insufficient available characters of the required school.',16,1); "
        "UPDATE R SET DesiredMode=1,DesiredActive=1,DesiredMapMain=%u,DesiredMapSub=%u,"
        "DesiredRadius=%u,DesiredFieldServerID=%u,DesiredChannel=%u,"
        "DesiredRevision=DesiredRevision+1,DesiredUpdatedAt=GETDATE() "
        "FROM dbo.RanLifeAI AS R INNER JOIN @Chosen AS S ON S.UserNum=R.UserNum; "
        "IF @@ROWCOUNT<>%u RAISERROR('RanLife sparse assignment changed.',16,1); "
        "COMMIT; SELECT 1; END TRY BEGIN CATCH IF @@TRANCOUNT>0 ROLLBACK; "
        "DECLARE @Message nvarchar(2048); SET @Message=ERROR_MESSAGE(); "
        "RAISERROR(@Message,16,1); END CATCH;",
        protectedSql.c_str(),mapID & 65535U,mapID >> 16,fieldID,channel,count,
        school,school,school,count,mapID & 65535U,mapID >> 16,radius,fieldID,channel,count);
    if (written<0 || written>=int(sizeof(query)-1))
    {
        m_pGameDB->FreeConnection(connection);
        SetRanLifeHuntGuardReason(reason,reasonCapacity,"Hunt request failed: database query too long");
        return false;
    }
    const SQLRETURN result=::SQLExecDirect(connection->hStmt,(SQLCHAR*)query,SQL_NTS);
    const bool saved=RanLifeSqlSuccess(result) && RanLifeReadAffectedOne(connection->hStmt);
    if (!RanLifeSqlSuccess(result))
    {
        const CString error=GetErrorString(connection->hStmt);
        Print(error);
        if (error.Find("RANLIFE_PVP_GUARD_")>=0)
            SetRanLifeHuntGuardReason(reason,reasonCapacity,"Hunt stopped: configured PvP guild is missing, ambiguous or invalid");
        else if (error.Find("NativeError:208")>=0 || error.Find("NativeError:207")>=0)
            SetRanLifeHuntGuardReason(reason,reasonCapacity,"Hunt stopped: required AI or guild database schema is missing");
    }
    m_pGameDB->FreeConnection(connection);
    if (!saved && (!reason || !reasonCapacity || !reason[0]))
        SetRanLifeHuntGuardReason(reason,reasonCapacity,
            "Hunt not assigned: check target map, database and available AI");
    return saved;
}
bool COdbcManager::MoveRanLifeDesiredHunt( DWORD user, __int64 expectedRevision,
	DWORD oldMapID, DWORD newMapID, DWORD radius, DWORD fieldID, DWORD channel )
{
	if (!m_pGameDB || !IsRanLifeReservedIdentity(user) || user < 20050 ||
		expectedRevision <= 0 || expectedRevision >= 0x7fffffffffffffffLL ||
		!RanLife::ValidModeMap(oldMapID) || !RanLife::ValidModeMap(newMapID) ||
		oldMapID == newMapID || radius < 50 || radius > 300 ||
		fieldID >= FIELDSERVER_MAX || channel >= MAX_CHANNEL_NUMBER) return false;
	ODBC_STMT* connection=m_pGameDB->GetConnection();
	if (!connection) return false;
	char query[3072]={0};
	_snprintf(query,sizeof(query)-1,
		"SET NOCOUNT ON; SET XACT_ABORT ON; BEGIN TRY BEGIN TRAN; "
		"UPDATE dbo.RanLifeAI WITH(UPDLOCK,HOLDLOCK) SET "
		"DesiredMapMain=%u,DesiredMapSub=%u,DesiredRevision=DesiredRevision+1,"
		"DesiredUpdatedAt=GETDATE() WHERE UserNum=%u AND ChaNum=%u AND Enabled=1 "
		"AND LifecycleState IN(1,2) AND DesiredMode=1 AND DesiredActive=1 "
		"AND DesiredMapMain=%u AND DesiredMapSub=%u AND DesiredRadius=%u "
		"AND DesiredFieldServerID=%u AND DesiredChannel=%u AND DesiredRevision=%I64d; "
		"IF @@ROWCOUNT<>1 RAISERROR('RanLife hunt route lost its desired-state fence.',16,1); "
		"COMMIT; SELECT 1; END TRY BEGIN CATCH IF @@TRANCOUNT>0 ROLLBACK; "
		"DECLARE @Message nvarchar(2048); SET @Message=ERROR_MESSAGE(); "
		"RAISERROR(@Message,16,1); END CATCH;",
		newMapID & 65535U,newMapID >> 16,user,user,
		oldMapID & 65535U,oldMapID >> 16,radius,fieldID,channel,expectedRevision);
	const SQLRETURN result=::SQLExecDirect(connection->hStmt,(SQLCHAR*)query,SQL_NTS);
	const bool saved=RanLifeSqlSuccess(result) && RanLifeReadAffectedOne(connection->hStmt);
	if (!RanLifeSqlSuccess(result)) Print(GetErrorString(connection->hStmt));
	m_pGameDB->FreeConnection(connection);
	return saved;
}

bool COdbcManager::StopRanLifeDesiredStates( DWORD fieldID, DWORD channel,
    DWORD mode, DWORD mapID, char* reason, size_t reasonCapacity )
{
    SetRanLifeHuntGuardReason(reason,reasonCapacity,"");
    const DWORD wildcard=0xffffffffU;
    if (!m_pGameDB || (fieldID != wildcard && fieldID >= FIELDSERVER_MAX) ||
        (channel != wildcard && channel >= MAX_CHANNEL_NUMBER) || mode > 3 ||
        (mapID != wildcard && ((mapID & 65535U) == 65535U || (mapID >> 16) == 65535U)))
    {
        SetRanLifeHuntGuardReason(reason,reasonCapacity,"Stop request invalid or game database unavailable");
        return false;
    }
    const bool protectPvP=mode==1 && mapID!=wildcard;
    std::string protectedSql;
    if (protectPvP)
    {
        if (!BuildRanLifeHuntGuard(protectedSql,reason,reasonCapacity)) return false;
    }
    else protectedSql="DECLARE @PvPReserved TABLE(UserNum int NOT NULL PRIMARY KEY); ";
    ODBC_STMT* connection=m_pGameDB->GetConnection();
    if (!connection)
    {
        SetRanLifeHuntGuardReason(reason,reasonCapacity,"Stop request failed: game database connection unavailable");
        return false;
    }
    char query[12288]={0};
    const int written=_snprintf(query,sizeof(query)-1,
        "SET NOCOUNT ON; SET XACT_ABORT ON; BEGIN TRY BEGIN TRAN; %s "
        "IF EXISTS(SELECT 1 FROM dbo.RanLifeAI AS R WITH(UPDLOCK,HOLDLOCK) "
        "WHERE R.UserNum BETWEEN 20000 AND 20499 AND R.DesiredActive=1 AND R.DesiredRevision=9223372036854775807 "
        "AND (%u=4294967295 OR R.DesiredFieldServerID=%u) AND (%u=4294967295 OR R.DesiredChannel=%u) "
        "AND (%u=0 OR R.DesiredMode=%u) AND (%u=4294967295 OR (R.DesiredMapMain=%u AND R.DesiredMapSub=%u)) "
        "AND NOT EXISTS(SELECT 1 FROM @PvPReserved AS P WHERE P.UserNum=R.UserNum)) "
        "BEGIN RAISERROR('RanLife desired revision exhausted.',16,1); END; "
        "UPDATE R SET DesiredActive=0,DesiredRevision=R.DesiredRevision+1,DesiredUpdatedAt=GETDATE() "
        "FROM dbo.RanLifeAI AS R WITH(UPDLOCK,HOLDLOCK) "
        "WHERE R.UserNum BETWEEN 20000 AND 20499 AND R.DesiredActive=1 "
        "AND (%u=4294967295 OR R.DesiredFieldServerID=%u) AND (%u=4294967295 OR R.DesiredChannel=%u) "
        "AND (%u=0 OR R.DesiredMode=%u) AND (%u=4294967295 OR (R.DesiredMapMain=%u AND R.DesiredMapSub=%u)) "
        "AND NOT EXISTS(SELECT 1 FROM @PvPReserved AS P WHERE P.UserNum=R.UserNum); "
        "COMMIT; SELECT 1; END TRY BEGIN CATCH IF @@TRANCOUNT>0 ROLLBACK; "
        "DECLARE @Message nvarchar(2048); SET @Message=ERROR_MESSAGE(); RAISERROR(@Message,16,1); END CATCH;",
        protectedSql.c_str(),fieldID,fieldID,channel,channel,mode,mode,mapID,mapID & 65535U,mapID >> 16,
        fieldID,fieldID,channel,channel,mode,mode,mapID,mapID & 65535U,mapID >> 16);
    if (written<0 || written>=int(sizeof(query)-1))
    {
        m_pGameDB->FreeConnection(connection);
        SetRanLifeHuntGuardReason(reason,reasonCapacity,"Stop request failed: database query too long");
        return false;
    }
    const SQLRETURN result=::SQLExecDirect(connection->hStmt,(SQLCHAR*)query,SQL_NTS);
    const bool stopped=RanLifeSqlSuccess(result) && RanLifeReadAffectedOne(connection->hStmt);
    if (!RanLifeSqlSuccess(result))
    {
        const CString error=GetErrorString(connection->hStmt);
        Print(error);
        if (error.Find("RANLIFE_PVP_GUARD_")>=0)
            SetRanLifeHuntGuardReason(reason,reasonCapacity,"Hunt command stopped: configured PvP guild is missing, ambiguous or invalid");
        else if (error.Find("NativeError:208")>=0 || error.Find("NativeError:207")>=0)
            SetRanLifeHuntGuardReason(reason,reasonCapacity,"Hunt command stopped: required AI or guild database schema is missing");
    }
    m_pGameDB->FreeConnection(connection);
    if (!stopped && (!reason || !reasonCapacity || !reason[0]))
        SetRanLifeHuntGuardReason(reason,reasonCapacity,"Stop request failed: database update was not saved");
    return stopped;
}
int COdbcManager::ReserveRanLifeIdentity( DWORD dwTemplateChaNum, const char* szAIName, DWORD& dwUserNum )
{
	dwUserNum = 0;
	if ( !m_pGameDB || !RanLifeAINameValid(szAIName) ) return DB_ERROR;
	if ( dwTemplateChaNum > 0x7fffffff ) return DB_ERROR;

	size_t nNameLength = strlen( szAIName );

	ODBC_STMT* pConn = m_pGameDB->GetConnection();
	if ( !pConn ) return DB_ERROR;

	char szQuery[2048] = {0};
	_snprintf( szQuery, sizeof(szQuery)-1,
		"SET NOCOUNT ON; SET XACT_ABORT ON; "
		"DECLARE @AIName varchar(33),@UserNum int,@ExistingTemplate int,@ExistingState tinyint,@ExistingCha int; SET @AIName=?; "
		"IF OBJECT_ID(N'dbo.RanLifeAI',N'U') IS NULL BEGIN RAISERROR('RanLifeAI registry is unavailable.',16,1); RETURN; END; "
		"IF %u<>0 AND NOT EXISTS(SELECT 1 FROM dbo.ChaInfo WHERE ChaNum=%u AND ChaDeleted=0) BEGIN RAISERROR('Ran Life template is unavailable.',16,1); RETURN; END; "
		"IF EXISTS(SELECT 1 FROM dbo.ChaInfo WHERE ChaName=@AIName) BEGIN RAISERROR('Ran Life name already belongs to a character.',16,1); RETURN; END; "
		"BEGIN TRAN; "
		"SELECT @UserNum=UserNum,@ExistingTemplate=TemplateChaNum,@ExistingState=LifecycleState,@ExistingCha=ChaNum "
		"FROM dbo.RanLifeAI WITH(UPDLOCK,HOLDLOCK) WHERE AIName=CONVERT(nvarchar(33),@AIName); "
		"IF @UserNum IS NULL BEGIN "
		"INSERT INTO dbo.RanLifeAI(TemplateChaNum,AIName,LifecycleState,Enabled) VALUES(%u,CONVERT(nvarchar(33),@AIName),0,1); "
		"SET @UserNum=CAST(SCOPE_IDENTITY() AS int); "
		"IF @UserNum<%u OR @UserNum>%u OR "
		"EXISTS(SELECT 1 FROM dbo.ChaInfo WHERE ChaNum=@UserNum OR UserNum=@UserNum) OR "
		"EXISTS(SELECT 1 FROM dbo.UserInven WHERE UserNum=@UserNum) "
		"BEGIN ROLLBACK; RAISERROR('Ran Life reserved identity is already occupied.',16,1); RETURN; END; END "
		"ELSE IF @ExistingTemplate<>%u OR @ExistingState<>0 OR @ExistingCha IS NOT NULL BEGIN "
		"ROLLBACK; RAISERROR('Ran Life name is already reserved by another lifecycle.',16,1); RETURN; END; "
		"COMMIT; SELECT @UserNum;",
		dwTemplateChaNum, dwTemplateChaNum, dwTemplateChaNum,
		RANLIFE_VIRTUAL_USER_BASE, RANLIFE_VIRTUAL_USER_LIMIT, dwTemplateChaNum );

	SQLRETURN sReturn = ::SQLPrepare( pConn->hStmt, (SQLCHAR*)szQuery, SQL_NTS );
	if ( sReturn != SQL_SUCCESS && sReturn != SQL_SUCCESS_WITH_INFO )
	{
		Print( GetErrorString(pConn->hStmt) );
		m_pGameDB->FreeConnection( pConn );
		return DB_ERROR;
	}

	RANLIFE_SQLLEN cbName = SQL_NTS;
	sReturn = ::SQLBindParameter( pConn->hStmt, 1, SQL_PARAM_INPUT,
		SQL_C_CHAR, SQL_VARCHAR, CHR_ID_LENGTH-1, 0,
		(SQLPOINTER)szAIName, (RANLIFE_SQLLEN)nNameLength+1, &cbName );

	if ( sReturn != SQL_SUCCESS && sReturn != SQL_SUCCESS_WITH_INFO )
	{
		Print( GetErrorString(pConn->hStmt) );
		m_pGameDB->FreeConnection( pConn );
		return DB_ERROR;
	}

	sReturn = ::SQLExecute( pConn->hStmt );
	if ( sReturn != SQL_SUCCESS && sReturn != SQL_SUCCESS_WITH_INFO )
	{
		Print( GetErrorString(pConn->hStmt) );
		m_pGameDB->FreeConnection( pConn );
		return DB_ERROR;
	}

	SQLINTEGER nReservedUserNum = 0;
	RANLIFE_SQLLEN cbReservedUserNum = 0;
	sReturn = ::SQLFetch( pConn->hStmt );
	if ( sReturn == SQL_SUCCESS || sReturn == SQL_SUCCESS_WITH_INFO )
	{
		sReturn = ::SQLGetData( pConn->hStmt, 1, SQL_C_LONG,
			&nReservedUserNum, sizeof(nReservedUserNum), &cbReservedUserNum );
	}

	m_pGameDB->FreeConnection( pConn );
	if ( (sReturn != SQL_SUCCESS && sReturn != SQL_SUCCESS_WITH_INFO) ||
		 cbReservedUserNum == SQL_NULL_DATA ||
		 !IsRanLifeReservedIdentity((DWORD)nReservedUserNum) )
	{
		return DB_ERROR;
	}

	dwUserNum = (DWORD)nReservedUserNum;
	return DB_OK;
}


bool COdbcManager::BindRanLifeCharacter( DWORD dwUserNum, DWORD dwChaNum, DWORD dwFieldServerID,
	const char* szLeaseToken )
{
	if ( !m_pGameDB ) return false;
	if ( !IsRanLifeReservedIdentity(dwUserNum) ) return false;
	if ( dwChaNum != dwUserNum ) return false;
	if ( dwFieldServerID > 0x7fffffff ||
		 !RanLifeLeaseTokenValid(szLeaseToken) ) return false;

	ODBC_STMT* pConn = m_pGameDB->GetConnection();
	if ( !pConn ) return false;

	char szQuery[1280] = {0};
	_snprintf( szQuery, sizeof(szQuery)-1,
		"SET NOCOUNT ON; DECLARE @Token uniqueidentifier,@Rows int; SET @Token=CONVERT(uniqueidentifier,?); "
		"UPDATE R SET ChaNum=%u,LifecycleState=1,LeaseFieldServerID=NULL,LeaseToken=NULL,LeaseUntil=NULL,"
		"LastError=NULL,UpdatedAt=GETDATE() FROM dbo.RanLifeAI AS R "
		"WHERE R.UserNum=%u AND R.Enabled=1 AND R.ChaNum IS NULL AND R.LifecycleState=0 "
		"AND R.LeaseFieldServerID=%u AND R.LeaseToken=@Token AND R.LeaseUntil>=GETDATE() "
		"AND EXISTS(SELECT 1 FROM dbo.ChaInfo WHERE ChaNum=%u AND UserNum=%u AND ChaDeleted=0 "
		"AND CONVERT(nvarchar(33),ChaName)=R.AIName); "
		"SET @Rows=@@ROWCOUNT; SELECT @Rows;",
		dwChaNum, dwUserNum, dwFieldServerID, dwChaNum, dwUserNum );

	SQLRETURN sReturn = ::SQLPrepare( pConn->hStmt, (SQLCHAR*)szQuery, SQL_NTS );
	RANLIFE_SQLLEN cbToken = SQL_NTS;
	if ( RanLifeSqlSuccess(sReturn) )
	{
		sReturn = ::SQLBindParameter( pConn->hStmt, 1, SQL_PARAM_INPUT,
			SQL_C_CHAR, SQL_VARCHAR, RANLIFE_LEASE_TOKEN_LENGTH-1, 0,
			(SQLPOINTER)szLeaseToken, RANLIFE_LEASE_TOKEN_LENGTH, &cbToken );
	}
	if ( RanLifeSqlSuccess(sReturn) ) sReturn = ::SQLExecute( pConn->hStmt );
	bool bBound = RanLifeSqlSuccess(sReturn) && RanLifeReadAffectedOne( pConn->hStmt );
	if ( !RanLifeSqlSuccess(sReturn) ) Print( GetErrorString(pConn->hStmt) );
	m_pGameDB->FreeConnection( pConn );
	return bBound;
}


int COdbcManager::GetRanLifeIdentity( DWORD dwUserNum, SRANLIFE_DBIDENTITY& sIdentity )
{
	sIdentity = SRANLIFE_DBIDENTITY();
	if ( !m_pGameDB || !IsRanLifeReservedIdentity(dwUserNum) ) return DB_ERROR;

	ODBC_STMT* pConn = m_pGameDB->GetConnection();
	if ( !pConn ) return DB_ERROR;

	char szQuery[512] = {0};
	_snprintf( szQuery, sizeof(szQuery)-1,
		"SET NOCOUNT ON; SELECT UserNum,ChaNum,TemplateChaNum,CONVERT(varchar(33),AIName),"
		"LifecycleState,CONVERT(int,Enabled),CONVERT(varchar(36),LeaseToken) "
		"FROM dbo.RanLifeAI WHERE UserNum=%u;", dwUserNum );

	SQLRETURN sReturn = ::SQLExecDirect( pConn->hStmt, (SQLCHAR*)szQuery, SQL_NTS );
	bool bRead = false;
	if ( RanLifeSqlSuccess(sReturn) && RanLifeSqlSuccess(::SQLFetch(pConn->hStmt)) )
	{
		char szUnusedToken[RANLIFE_LEASE_TOKEN_LENGTH] = {0};
		bRead = RanLifeReadIdentityRow( pConn->hStmt, sIdentity,
			szUnusedToken, sizeof(szUnusedToken) );
	}
	if ( !RanLifeSqlSuccess(sReturn) ) Print( GetErrorString(pConn->hStmt) );
	m_pGameDB->FreeConnection( pConn );
	return bRead ? DB_OK : DB_ERROR;
}


int COdbcManager::AcquireRanLifeProvisionLease( DWORD dwUserNum, DWORD dwFieldServerID,
	DWORD dwLeaseSeconds, SRANLIFE_DBIDENTITY& sIdentity,
	char* szLeaseToken, DWORD dwTokenCapacity )
{
	sIdentity = SRANLIFE_DBIDENTITY();
	if ( szLeaseToken && dwTokenCapacity ) szLeaseToken[0] = 0;
	if ( !m_pGameDB || !IsRanLifeReservedIdentity(dwUserNum) ||
		 dwFieldServerID > 0x7fffffff ||
		 dwLeaseSeconds < 15 || dwLeaseSeconds > 300 ||
		 !szLeaseToken || dwTokenCapacity < RANLIFE_LEASE_TOKEN_LENGTH ) return DB_ERROR;

	ODBC_STMT* pConn = m_pGameDB->GetConnection();
	if ( !pConn ) return DB_ERROR;

	char szQuery[1536] = {0};
	_snprintf( szQuery, sizeof(szQuery)-1,
		"SET NOCOUNT ON; DECLARE @Token uniqueidentifier; SET @Token=NEWID(); "
		"UPDATE dbo.RanLifeAI WITH(ROWLOCK,UPDLOCK) SET LeaseFieldServerID=%u,LeaseToken=@Token,"
		"LeaseUntil=DATEADD(second,%u,GETDATE()),UpdatedAt=GETDATE() "
		"WHERE UserNum=%u AND Enabled=1 AND LifecycleState=0 AND ChaNum IS NULL AND "
		"((LeaseToken IS NULL AND LeaseFieldServerID IS NULL AND LeaseUntil IS NULL) OR LeaseUntil<GETDATE()); "
		"IF @@ROWCOUNT=1 SELECT UserNum,ChaNum,TemplateChaNum,CONVERT(varchar(33),AIName),"
		"LifecycleState,CONVERT(int,Enabled),CONVERT(varchar(36),LeaseToken) "
		"FROM dbo.RanLifeAI WHERE UserNum=%u AND LeaseToken=@Token;",
		dwFieldServerID, dwLeaseSeconds, dwUserNum, dwUserNum );

	SQLRETURN sReturn = ::SQLExecDirect( pConn->hStmt, (SQLCHAR*)szQuery, SQL_NTS );
	bool bAcquired = false;
	if ( RanLifeSqlSuccess(sReturn) && RanLifeSqlSuccess(::SQLFetch(pConn->hStmt)) )
	{
		bAcquired = RanLifeReadIdentityRow( pConn->hStmt, sIdentity, szLeaseToken, dwTokenCapacity ) &&
			sIdentity.dwCharNum == 0 && sIdentity.byLifecycleState == 0 && sIdentity.bEnabled;
	}
	if ( !RanLifeSqlSuccess(sReturn) ) Print( GetErrorString(pConn->hStmt) );
	m_pGameDB->FreeConnection( pConn );
	return bAcquired ? DB_OK : DB_ERROR;
}


bool COdbcManager::RenewRanLifeProvisionLease( DWORD dwUserNum, DWORD dwFieldServerID,
	DWORD dwLeaseSeconds, const char* szLeaseToken )
{
	if ( !m_pGameDB || !IsRanLifeReservedIdentity(dwUserNum) ||
		 dwFieldServerID > 0x7fffffff ||
		 dwLeaseSeconds < 15 || dwLeaseSeconds > 300 ||
		 !RanLifeLeaseTokenValid(szLeaseToken) ) return false;

	ODBC_STMT* pConn = m_pGameDB->GetConnection();
	if ( !pConn ) return false;
	char szQuery[1024] = {0};
	_snprintf( szQuery, sizeof(szQuery)-1,
		"SET NOCOUNT ON; DECLARE @Token uniqueidentifier,@Rows int; SET @Token=CONVERT(uniqueidentifier,?); "
		"UPDATE dbo.RanLifeAI WITH(ROWLOCK) SET LeaseUntil=DATEADD(second,%u,GETDATE()),UpdatedAt=GETDATE() "
		"WHERE UserNum=%u AND Enabled=1 AND LifecycleState=0 AND ChaNum IS NULL "
		"AND LeaseFieldServerID=%u AND LeaseToken=@Token AND LeaseUntil>=GETDATE(); "
		"SET @Rows=@@ROWCOUNT; SELECT @Rows;", dwLeaseSeconds, dwUserNum, dwFieldServerID );

	SQLRETURN sReturn = ::SQLPrepare( pConn->hStmt, (SQLCHAR*)szQuery, SQL_NTS );
	RANLIFE_SQLLEN cbToken = SQL_NTS;
	if ( RanLifeSqlSuccess(sReturn) )
		sReturn = ::SQLBindParameter( pConn->hStmt, 1, SQL_PARAM_INPUT,
			SQL_C_CHAR, SQL_VARCHAR, RANLIFE_LEASE_TOKEN_LENGTH-1, 0,
			(SQLPOINTER)szLeaseToken, RANLIFE_LEASE_TOKEN_LENGTH, &cbToken );
	if ( RanLifeSqlSuccess(sReturn) ) sReturn = ::SQLExecute( pConn->hStmt );
	bool bRenewed = RanLifeSqlSuccess(sReturn) && RanLifeReadAffectedOne( pConn->hStmt );
	if ( !RanLifeSqlSuccess(sReturn) ) Print( GetErrorString(pConn->hStmt) );
	m_pGameDB->FreeConnection( pConn );
	return bRenewed;
}


bool COdbcManager::ReleaseRanLifeProvisionLease( DWORD dwUserNum, DWORD dwFieldServerID,
	const char* szLeaseToken )
{
	if ( !m_pGameDB || !IsRanLifeReservedIdentity(dwUserNum) ||
		 dwFieldServerID > 0x7fffffff ||
		 !RanLifeLeaseTokenValid(szLeaseToken) ) return false;

	ODBC_STMT* pConn = m_pGameDB->GetConnection();
	if ( !pConn ) return false;
	char szQuery[1024] = {0};
	_snprintf( szQuery, sizeof(szQuery)-1,
		"SET NOCOUNT ON; DECLARE @Token uniqueidentifier,@Rows int; SET @Token=CONVERT(uniqueidentifier,?); "
		"UPDATE dbo.RanLifeAI WITH(ROWLOCK) SET LeaseFieldServerID=NULL,LeaseToken=NULL,LeaseUntil=NULL,"
		"UpdatedAt=GETDATE() WHERE UserNum=%u AND LifecycleState=0 AND ChaNum IS NULL "
		"AND LeaseFieldServerID=%u AND LeaseToken=@Token; "
		"SET @Rows=@@ROWCOUNT; SELECT @Rows;", dwUserNum, dwFieldServerID );

	SQLRETURN sReturn = ::SQLPrepare( pConn->hStmt, (SQLCHAR*)szQuery, SQL_NTS );
	RANLIFE_SQLLEN cbToken = SQL_NTS;
	if ( RanLifeSqlSuccess(sReturn) )
		sReturn = ::SQLBindParameter( pConn->hStmt, 1, SQL_PARAM_INPUT,
			SQL_C_CHAR, SQL_VARCHAR, RANLIFE_LEASE_TOKEN_LENGTH-1, 0,
			(SQLPOINTER)szLeaseToken, RANLIFE_LEASE_TOKEN_LENGTH, &cbToken );
	if ( RanLifeSqlSuccess(sReturn) ) sReturn = ::SQLExecute( pConn->hStmt );
	bool bReleased = RanLifeSqlSuccess(sReturn) && RanLifeReadAffectedOne( pConn->hStmt );
	if ( !RanLifeSqlSuccess(sReturn) ) Print( GetErrorString(pConn->hStmt) );
	m_pGameDB->FreeConnection( pConn );
	return bReleased;
}

// Bound-parameter proof implementation; intentionally no login/stop hook yet.
#include "OfflinePlayerReconnectAuth.inl"
#include "OfflinePlayerAccountStore.inl"


bool COdbcManager::SetRanLifeProvisionStage( DWORD dwUserNum, DWORD dwFieldServerID,
	const char* szLeaseToken, const char* szStage )
{
	if ( !m_pGameDB || !IsRanLifeReservedIdentity(dwUserNum) ||
		 dwFieldServerID > 0x7fffffff ||
		 !RanLifeLeaseTokenValid(szLeaseToken) || !szStage ) return false;
	if ( strcmp(szStage,"CREATE_IN_PROGRESS") != 0 && strcmp(szStage,"CREATE_COMPLETE") != 0 ) return false;

	ODBC_STMT* pConn = m_pGameDB->GetConnection();
	if ( !pConn ) return false;
	char szQuery[1024] = {0};
	_snprintf( szQuery, sizeof(szQuery)-1,
		"SET NOCOUNT ON; DECLARE @Token uniqueidentifier,@Stage varchar(32),@Rows int; "
		"SET @Token=CONVERT(uniqueidentifier,?); SET @Stage=?; "
		"UPDATE dbo.RanLifeAI WITH(ROWLOCK) SET LastError=CONVERT(nvarchar(255),@Stage),UpdatedAt=GETDATE() "
		"WHERE UserNum=%u AND Enabled=1 AND LifecycleState=0 AND ChaNum IS NULL "
		"AND LeaseFieldServerID=%u AND LeaseToken=@Token AND LeaseUntil>=GETDATE(); "
		"SET @Rows=@@ROWCOUNT; SELECT @Rows;", dwUserNum, dwFieldServerID );

	SQLRETURN sReturn = ::SQLPrepare( pConn->hStmt, (SQLCHAR*)szQuery, SQL_NTS );
	RANLIFE_SQLLEN cbToken = SQL_NTS, cbStage = SQL_NTS;
	if ( RanLifeSqlSuccess(sReturn) )
		sReturn = ::SQLBindParameter( pConn->hStmt, 1, SQL_PARAM_INPUT,
			SQL_C_CHAR, SQL_VARCHAR, RANLIFE_LEASE_TOKEN_LENGTH-1, 0,
			(SQLPOINTER)szLeaseToken, RANLIFE_LEASE_TOKEN_LENGTH, &cbToken );
	if ( RanLifeSqlSuccess(sReturn) )
		sReturn = ::SQLBindParameter( pConn->hStmt, 2, SQL_PARAM_INPUT,
			SQL_C_CHAR, SQL_VARCHAR, 32, 0,
			(SQLPOINTER)szStage, (RANLIFE_SQLLEN)strlen(szStage)+1, &cbStage );
	if ( RanLifeSqlSuccess(sReturn) ) sReturn = ::SQLExecute( pConn->hStmt );
	bool bUpdated = RanLifeSqlSuccess(sReturn) && RanLifeReadAffectedOne( pConn->hStmt );
	if ( !RanLifeSqlSuccess(sReturn) ) Print( GetErrorString(pConn->hStmt) );
	m_pGameDB->FreeConnection( pConn );
	return bUpdated;
}


bool COdbcManager::SetRanLifeProvisionError( DWORD dwUserNum, DWORD dwFieldServerID,
	const char* szLeaseToken, const char* szError )
{
	if ( !m_pGameDB || !IsRanLifeReservedIdentity(dwUserNum) ||
		 dwFieldServerID > 0x7fffffff ||
		 !RanLifeLeaseTokenValid(szLeaseToken) || !szError ) return false;
	size_t nErrorLength = strlen( szError );
	if ( nErrorLength == 0 || nErrorLength > 255 ) return false;

	ODBC_STMT* pConn = m_pGameDB->GetConnection();
	if ( !pConn ) return false;

	char szQuery[768] = {0};
	_snprintf( szQuery, sizeof(szQuery)-1,
		"SET NOCOUNT ON; DECLARE @Token uniqueidentifier,@Error varchar(255),@Rows int; "
		"SET @Token=CONVERT(uniqueidentifier,?); SET @Error=?; "
		"UPDATE dbo.RanLifeAI WITH(ROWLOCK) SET LifecycleState=4,"
		"LeaseFieldServerID=NULL,LeaseToken=NULL,LeaseUntil=NULL,"
		"LastError=CONVERT(nvarchar(255),@Error),UpdatedAt=GETDATE() "
		"WHERE UserNum=%u AND LifecycleState=0 AND ChaNum IS NULL "
		"AND LeaseFieldServerID=%u AND LeaseToken=@Token; "
		"SET @Rows=@@ROWCOUNT; SELECT @Rows;", dwUserNum, dwFieldServerID );

	SQLRETURN sReturn = ::SQLPrepare( pConn->hStmt, (SQLCHAR*)szQuery, SQL_NTS );
	RANLIFE_SQLLEN cbToken = SQL_NTS, cbError = SQL_NTS;
	if ( RanLifeSqlSuccess(sReturn) )
	{
		sReturn = ::SQLBindParameter( pConn->hStmt, 1, SQL_PARAM_INPUT,
			SQL_C_CHAR, SQL_VARCHAR, RANLIFE_LEASE_TOKEN_LENGTH-1, 0,
			(SQLPOINTER)szLeaseToken, RANLIFE_LEASE_TOKEN_LENGTH, &cbToken );
	}
	if ( RanLifeSqlSuccess(sReturn) )
	{
		sReturn = ::SQLBindParameter( pConn->hStmt, 2, SQL_PARAM_INPUT,
			SQL_C_CHAR, SQL_VARCHAR, 255, 0,
			(SQLPOINTER)szError, (RANLIFE_SQLLEN)nErrorLength+1, &cbError );
	}
	if ( RanLifeSqlSuccess(sReturn) ) sReturn = ::SQLExecute( pConn->hStmt );
	bool bMarked = RanLifeSqlSuccess(sReturn) && RanLifeReadAffectedOne( pConn->hStmt );
	if ( !RanLifeSqlSuccess(sReturn) ) Print( GetErrorString(pConn->hStmt) );
	m_pGameDB->FreeConnection( pConn );
	return bMarked;
}


int COdbcManager::ReconcileRanLifeCharacter( DWORD dwUserNum, DWORD dwFieldServerID,
	const char* szLeaseToken, DWORD& dwChaNum )
{
	dwChaNum = 0;
	if ( dwFieldServerID > 0x7fffffff ||
		 !RanLifeLeaseTokenValid(szLeaseToken) ) return RANLIFE_RECONCILE_ERROR;
	SRANLIFE_DBIDENTITY sIdentity;
	if ( GetRanLifeIdentity(dwUserNum, sIdentity) != DB_OK ||
		 !sIdentity.bEnabled || sIdentity.byLifecycleState != 0 || sIdentity.dwCharNum != 0 ||
		 !RanLifeAINameValid(sIdentity.szAIName) ) return RANLIFE_RECONCILE_ERROR;

	ODBC_STMT* pConn = m_pGameDB->GetConnection();
	if ( !pConn ) return RANLIFE_RECONCILE_ERROR;

	char szQuery[1280] = {0};
	_snprintf( szQuery, sizeof(szQuery)-1,
		"SET NOCOUNT ON; DECLARE @AIName varchar(33),@Token uniqueidentifier; "
		"SET @AIName=?; SET @Token=CONVERT(uniqueidentifier,?); "
		"IF NOT EXISTS(SELECT 1 FROM dbo.RanLifeAI WHERE UserNum=%u AND Enabled=1 "
		"AND LifecycleState=0 AND ChaNum IS NULL AND LeaseFieldServerID=%u "
		"AND LeaseToken=@Token AND LeaseUntil>=GETDATE()) "
		"BEGIN RAISERROR('Ran Life provisioning lease is not owned.',16,1); RETURN; END; "
		"SELECT COUNT(*),ISNULL(MAX(ChaNum),0),"
		"ISNULL(SUM(CASE WHEN CONVERT(nvarchar(33),ChaName)=CONVERT(nvarchar(33),@AIName) THEN 1 ELSE 0 END),0),"
		"(SELECT CASE WHEN LastError=N'CREATE_COMPLETE' THEN 1 ELSE 0 END FROM dbo.RanLifeAI WHERE UserNum=%u) "
		"FROM dbo.ChaInfo WHERE UserNum=%u AND ChaDeleted=0;",
		dwUserNum, dwFieldServerID, dwUserNum, dwUserNum );

	SQLRETURN sReturn = ::SQLPrepare( pConn->hStmt, (SQLCHAR*)szQuery, SQL_NTS );
	RANLIFE_SQLLEN cbName = SQL_NTS, cbToken = SQL_NTS;
	if ( RanLifeSqlSuccess(sReturn) )
	{
		sReturn = ::SQLBindParameter( pConn->hStmt, 1, SQL_PARAM_INPUT,
			SQL_C_CHAR, SQL_VARCHAR, CHR_ID_LENGTH-1, 0,
			(SQLPOINTER)sIdentity.szAIName, CHR_ID_LENGTH, &cbName );
	}
	if ( RanLifeSqlSuccess(sReturn) )
	{
		sReturn = ::SQLBindParameter( pConn->hStmt, 2, SQL_PARAM_INPUT,
			SQL_C_CHAR, SQL_VARCHAR, RANLIFE_LEASE_TOKEN_LENGTH-1, 0,
			(SQLPOINTER)szLeaseToken, RANLIFE_LEASE_TOKEN_LENGTH, &cbToken );
	}
	if ( RanLifeSqlSuccess(sReturn) ) sReturn = ::SQLExecute( pConn->hStmt );

	SQLINTEGER nCount = 0, nFoundChaNum = 0, nNameMatches = 0, nCreateComplete = 0;
	RANLIFE_SQLLEN cbCount = 0, cbFoundChaNum = 0, cbNameMatches = 0, cbCreateComplete = 0;
	if ( RanLifeSqlSuccess(sReturn) ) sReturn = ::SQLFetch( pConn->hStmt );
	if ( RanLifeSqlSuccess(sReturn) )
		sReturn = ::SQLGetData( pConn->hStmt, 1, SQL_C_LONG, &nCount, sizeof(nCount), &cbCount );
	if ( RanLifeSqlSuccess(sReturn) )
		sReturn = ::SQLGetData( pConn->hStmt, 2, SQL_C_LONG, &nFoundChaNum, sizeof(nFoundChaNum), &cbFoundChaNum );
	if ( RanLifeSqlSuccess(sReturn) )
		sReturn = ::SQLGetData( pConn->hStmt, 3, SQL_C_LONG, &nNameMatches, sizeof(nNameMatches), &cbNameMatches );
	if ( RanLifeSqlSuccess(sReturn) )
		sReturn = ::SQLGetData( pConn->hStmt, 4, SQL_C_LONG, &nCreateComplete, sizeof(nCreateComplete), &cbCreateComplete );

	if ( !RanLifeSqlSuccess(sReturn) ) Print( GetErrorString(pConn->hStmt) );
	m_pGameDB->FreeConnection( pConn );
	if ( !RanLifeSqlSuccess(sReturn) || cbCount == SQL_NULL_DATA ||
		 cbFoundChaNum == SQL_NULL_DATA || cbNameMatches == SQL_NULL_DATA ||
		 cbCreateComplete == SQL_NULL_DATA ) return RANLIFE_RECONCILE_ERROR;

	if ( nCount == 0 ) return RANLIFE_RECONCILE_EMPTY;
	if ( nCreateComplete != 1 )
	{
		SetRanLifeProvisionError( dwUserNum, dwFieldServerID, szLeaseToken,
			"ChaInfo exists without a completed Ran Life provisioning marker." );
		return RANLIFE_RECONCILE_ERROR;
	}
	if ( nCount != 1 || nNameMatches != 1 || nFoundChaNum <= 0 )
	{
		SetRanLifeProvisionError( dwUserNum, dwFieldServerID, szLeaseToken,
			"Reserved UserNum has ambiguous or mismatched ChaInfo ownership." );
		return RANLIFE_RECONCILE_ERROR;
	}

	dwChaNum = (DWORD)nFoundChaNum;
	if ( !BindRanLifeCharacter(dwUserNum, dwChaNum, dwFieldServerID, szLeaseToken) )
	{
		dwChaNum = 0;
		return RANLIFE_RECONCILE_ERROR;
	}
	return RANLIFE_RECONCILE_BOUND;
}


int COdbcManager::PrepareRanLifeCharacterData( DWORD dwUserNum, DWORD dwFieldServerID,
	const char* szLeaseToken, SCHARDATA2* pCharData2 )
{
	if ( !pCharData2 || dwFieldServerID > 0x7fffffff ||
		 !RanLifeLeaseTokenValid(szLeaseToken) ) return DB_ERROR;
	SRANLIFE_DBIDENTITY sIdentity;
	if ( GetRanLifeIdentity(dwUserNum, sIdentity) != DB_OK ||
		 !sIdentity.bEnabled || sIdentity.byLifecycleState != 0 || sIdentity.dwCharNum != 0 ||
		 !RanLifeAINameValid(sIdentity.szAIName) ) return DB_ERROR;

	DWORD dwRecoveredChaNum = 0;
	if ( ReconcileRanLifeCharacter(dwUserNum, dwFieldServerID, szLeaseToken,
		dwRecoveredChaNum) != RANLIFE_RECONCILE_EMPTY ) return DB_ERROR;

	// TemplateChaNum=0 is the schema marker for deterministic automatic
	// profiles. The registry identity (not runtime randomness) supplies a stable
	// school, class/gender and appearance after every restart.
	if ( sIdentity.dwTemplateCharNum == 0 )
	{
		return RanLifeBuildAutoProfile(dwUserNum, sIdentity.szAIName, *pCharData2) ?
			DB_OK : DB_ERROR;
	}

	ODBC_STMT* pConn = m_pGameDB->GetConnection();
	if ( !pConn ) return DB_ERROR;
	char szQuery[384] = {0};
	_snprintf( szQuery, sizeof(szQuery)-1,
		"SET NOCOUNT ON; SELECT COUNT(*),ISNULL(MIN(UserNum),0) FROM dbo.ChaInfo "
		"WHERE ChaNum=%u AND ChaDeleted=0;", sIdentity.dwTemplateCharNum );
	SQLRETURN sReturn = ::SQLExecDirect( pConn->hStmt, (SQLCHAR*)szQuery, SQL_NTS );
	SQLINTEGER nTemplateCount = 0, nTemplateUserNum = 0;
	RANLIFE_SQLLEN cbTemplateCount = 0, cbTemplateUserNum = 0;
	if ( RanLifeSqlSuccess(sReturn) ) sReturn = ::SQLFetch( pConn->hStmt );
	if ( RanLifeSqlSuccess(sReturn) )
		sReturn = ::SQLGetData( pConn->hStmt, 1, SQL_C_LONG, &nTemplateCount, sizeof(nTemplateCount), &cbTemplateCount );
	if ( RanLifeSqlSuccess(sReturn) )
		sReturn = ::SQLGetData( pConn->hStmt, 2, SQL_C_LONG, &nTemplateUserNum, sizeof(nTemplateUserNum), &cbTemplateUserNum );
	if ( !RanLifeSqlSuccess(sReturn) ) Print( GetErrorString(pConn->hStmt) );
	m_pGameDB->FreeConnection( pConn );
	if ( !RanLifeSqlSuccess(sReturn) || nTemplateCount != 1 || nTemplateUserNum <= 0 ||
		 cbTemplateCount == SQL_NULL_DATA || cbTemplateUserNum == SQL_NULL_DATA ) return DB_ERROR;

	SCHARDATA2 sTemplate;
	if ( GetCharacterInfo(nTemplateUserNum, (int)sIdentity.dwTemplateCharNum, &sTemplate) != DB_OK ) return DB_ERROR;

	// Use the same class/school defaults and initialization path as ordinary
	// character creation.  The registry owns the AI name; template 189 supplies
	// only the class, school and appearance selectors.
	GLCHARLOGIC sAI;
	sAI.INIT_NEW_CHAR( sTemplate.GETCHARINDEX(), dwUserNum,
		CCfg::GetInstance()->GetServerGroup(), sIdentity.szAIName,
		sTemplate.m_wSchool, sTemplate.m_wHair, sTemplate.m_wFace,
		sTemplate.m_wHairColor, sTemplate.m_wSex, sTemplate.m_fScaleRange );

	pCharData2->Assign( sAI );
	return DB_OK;
}


int COdbcManager::EnsureRanLifeAutoProfile( DWORD dwUserNum, DWORD dwFieldServerID,
	const char* szLeaseToken, SCHARDATA2* pCharData2, BOOL& bReprofiled )
{
	bReprofiled = FALSE;
	if ( !pCharData2 || !m_pGameDB || !IsRanLifeReservedIdentity(dwUserNum) ||
		 dwFieldServerID > 0x7fffffff || !RanLifeLeaseTokenValid(szLeaseToken) ||
		 pCharData2->GetUserID() != dwUserNum || pCharData2->m_dwCharID != dwUserNum ) return DB_ERROR;

	SRANLIFE_DBIDENTITY sIdentity;
	if ( GetRanLifeIdentity(dwUserNum, sIdentity) != DB_OK ||
		 !sIdentity.bEnabled || sIdentity.byLifecycleState != 2 ||
		 sIdentity.dwTemplateCharNum != 0 || sIdentity.dwCharNum != dwUserNum ||
		 strcmp(sIdentity.szAIName, pCharData2->m_szName) != 0 ) return DB_ERROR;

	SCHARDATA2 sDefaults;
	if ( !RanLifeBuildAutoProfile(dwUserNum, sIdentity.szAIName, sDefaults) ) return DB_ERROR;
	const EMCHARINDEX emCurrentProfile = pCharData2->GETCHARINDEX();
	const EMCHARINDEX emRequiredProfile = sDefaults.GETCHARINDEX();
	if ( RanLifeIsEnabledAutoProfile(emCurrentProfile) &&
		 emCurrentProfile == emRequiredProfile &&
		 pCharData2->m_wSex == sDefaults.m_wSex &&
		 pCharData2->m_wSchool == sDefaults.m_wSchool ) return DB_OK;
	if ( pCharData2->m_wLevel < 1 ) return DB_ERROR;
	const WORD wPreservedLevel = pCharData2->m_wLevel;
	const EMCHARCLASS emPreviousClass = pCharData2->m_emClass;
	const WORD wPreviousSex = pCharData2->m_wSex;
	if ( !RenewRanLifeLease(dwUserNum, dwFieldServerID,
		 RANLIFE_AUTO_REPROFILE_LEASE_SECONDS, szLeaseToken) ) return DB_ERROR;

	// Recheck the persisted level/class/sex under the active lease before
	// SaveCharacter writes the migrated profile.  A stale snapshot fails closed.
	ODBC_STMT* pGuardConn = m_pGameDB->GetConnection();
	if ( !pGuardConn ) return DB_ERROR;
	char szGuardQuery[1280] = {0};
	_snprintf( szGuardQuery, sizeof(szGuardQuery)-1,
		"SET NOCOUNT ON; DECLARE @Token uniqueidentifier; SET @Token=CONVERT(uniqueidentifier,?); "
		"SELECT CASE WHEN EXISTS(SELECT 1 FROM dbo.ChaInfo AS C "
		"INNER JOIN dbo.RanLifeAI AS R ON R.UserNum=C.UserNum AND R.ChaNum=C.ChaNum "
		"WHERE C.UserNum=%u AND C.ChaNum=%u AND C.ChaDeleted=0 AND C.ChaLevel=%u "
		"AND C.ChaClass=%d AND C.ChaSex=%u AND R.Enabled=1 AND R.TemplateChaNum=0 "
		"AND R.LifecycleState=2 AND R.LeaseFieldServerID=%u "
		"AND R.LeaseToken=@Token AND R.LeaseUntil>=GETDATE()) THEN 1 ELSE 0 END;",
		dwUserNum, dwUserNum, (DWORD)wPreservedLevel, (int)emPreviousClass,
		(DWORD)wPreviousSex, dwFieldServerID );
	SQLRETURN sGuardReturn = ::SQLPrepare( pGuardConn->hStmt,
		(SQLCHAR*)szGuardQuery, SQL_NTS );
	RANLIFE_SQLLEN cbGuardToken = SQL_NTS;
	if ( RanLifeSqlSuccess(sGuardReturn) )
		sGuardReturn = ::SQLBindParameter( pGuardConn->hStmt, 1, SQL_PARAM_INPUT,
			SQL_C_CHAR, SQL_VARCHAR, RANLIFE_LEASE_TOKEN_LENGTH-1, 0,
			(SQLPOINTER)szLeaseToken, RANLIFE_LEASE_TOKEN_LENGTH, &cbGuardToken );
	if ( RanLifeSqlSuccess(sGuardReturn) ) sGuardReturn = ::SQLExecute(pGuardConn->hStmt);
	const bool bEligible = RanLifeSqlSuccess(sGuardReturn) &&
		RanLifeReadAffectedOne(pGuardConn->hStmt);
	if ( !RanLifeSqlSuccess(sGuardReturn) ) Print( GetErrorString(pGuardConn->hStmt) );
	m_pGameDB->FreeConnection( pGuardConn );
	if ( !bEligible ) return DB_ERROR;

	const ULONGLONG ullEarnedLevels = (ULONGLONG)(wPreservedLevel - 1);
	const ULONGLONG ullStatPoints = (ULONGLONG)sDefaults.m_wStatsPoint +
		ullEarnedLevels * (ULONGLONG)GLCONST_CHAR::wLVL_STATS_P;
	const ULONGLONG ullSkillPoints = (ULONGLONG)sDefaults.m_dwSkillPoint +
		ullEarnedLevels * (ULONGLONG)GLCONST_CHAR::wLVL_SKILL_P;
	if ( ullStatPoints > 0xFFFFULL || ullSkillPoints > 0xFFFFFFFFULL ) return DB_ERROR;

	// Preserve level/EXP, money, inventory, quests, position and all unrelated
	// life progress.  Rebuild only profession-bound identity, base stats, skill
	// tree/points and equipped starter gear so no incompatible old class state
	// survives the conversion.
	SCHARDATA2 sMigrated;
	sMigrated.Assign(*pCharData2);
	sMigrated.m_emTribe = sDefaults.m_emTribe;
	sMigrated.m_emClass = sDefaults.m_emClass;
	sMigrated.m_wSchool = sDefaults.m_wSchool;
	sMigrated.m_wSex = sDefaults.m_wSex;
	sMigrated.m_wHair = sDefaults.m_wHair;
	sMigrated.m_wHairColor = sDefaults.m_wHairColor;
	sMigrated.m_wFace = sDefaults.m_wFace;
	sMigrated.m_fScaleRange = sDefaults.m_fScaleRange;
	sMigrated.m_sStats = sDefaults.m_sStats;
	sMigrated.m_wStatsPoint = (WORD)ullStatPoints;
	sMigrated.m_dwSkillPoint = (DWORD)ullSkillPoints;
	sMigrated.m_wAP = sDefaults.m_wAP;
	sMigrated.m_wDP = sDefaults.m_wDP;
	sMigrated.m_wPA = sDefaults.m_wPA;
	sMigrated.m_wSA = sDefaults.m_wSA;
	sMigrated.m_wMA = sDefaults.m_wMA;
	sMigrated.m_ExpSkills = sDefaults.m_ExpSkills;
	memcpy(sMigrated.m_PutOnItems, sDefaults.m_PutOnItems,
		sizeof(SITEMCUSTOM)*SLOT_TSIZE);
	sMigrated.m_wSKILLQUICK_ACT = sDefaults.m_wSKILLQUICK_ACT;
	memcpy(sMigrated.m_sSKILLQUICK, sDefaults.m_sSKILLQUICK,
		sizeof(SNATIVEID)*EMSKILLQUICK_SIZE);
	memcpy(sMigrated.m_sACTIONQUICK, sDefaults.m_sACTIONQUICK,
		sizeof(SACTION_SLOT)*EMACTIONQUICK_SIZE);
	sMigrated.m_sStartMapID = sDefaults.m_sStartMapID;
	sMigrated.m_dwStartGate = sDefaults.m_dwStartGate;
	sMigrated.m_vStartPos = sDefaults.m_vStartPos;
	sMigrated.m_dwCharID = dwUserNum;
	if ( SaveCharacter(&sMigrated) != DB_OK ) return DB_ERROR;

	ODBC_STMT* pConn = m_pGameDB->GetConnection();
	if ( !pConn ) return DB_ERROR;
	char szQuery[1536] = {0};
	_snprintf( szQuery, sizeof(szQuery)-1,
		"SET NOCOUNT ON; DECLARE @Token uniqueidentifier,@Rows int; SET @Token=CONVERT(uniqueidentifier,?); "
		"UPDATE C WITH(ROWLOCK) SET ChaTribe=%d,ChaClass=%d,ChaSex=%u,ChaHairColor=%u "
		"FROM dbo.ChaInfo AS C INNER JOIN dbo.RanLifeAI AS R "
		"ON R.UserNum=C.UserNum AND R.ChaNum=C.ChaNum "
		"WHERE C.UserNum=%u AND C.ChaNum=%u AND C.ChaDeleted=0 AND C.ChaLevel=%u "
		"AND C.ChaClass=%d AND C.ChaSex=%u "
		"AND R.Enabled=1 AND R.TemplateChaNum=0 AND R.LifecycleState=2 "
		"AND R.LeaseFieldServerID=%u AND R.LeaseToken=@Token AND R.LeaseUntil>=GETDATE(); "
		"SET @Rows=@@ROWCOUNT; SELECT @Rows;",
		(int)sMigrated.m_emTribe, (int)sMigrated.m_emClass,
		(DWORD)sMigrated.m_wSex, (DWORD)sMigrated.m_wHairColor,
		dwUserNum, dwUserNum, (DWORD)wPreservedLevel, (int)emPreviousClass,
		(DWORD)wPreviousSex, dwFieldServerID );

	SQLRETURN sReturn = ::SQLPrepare( pConn->hStmt, (SQLCHAR*)szQuery, SQL_NTS );
	RANLIFE_SQLLEN cbToken = SQL_NTS;
	if ( RanLifeSqlSuccess(sReturn) )
		sReturn = ::SQLBindParameter( pConn->hStmt, 1, SQL_PARAM_INPUT,
			SQL_C_CHAR, SQL_VARCHAR, RANLIFE_LEASE_TOKEN_LENGTH-1, 0,
			(SQLPOINTER)szLeaseToken, RANLIFE_LEASE_TOKEN_LENGTH, &cbToken );
	if ( RanLifeSqlSuccess(sReturn) ) sReturn = ::SQLExecute( pConn->hStmt );
	const bool bUpdated = RanLifeSqlSuccess(sReturn) && RanLifeReadAffectedOne(pConn->hStmt);
	if ( !RanLifeSqlSuccess(sReturn) ) Print( GetErrorString(pConn->hStmt) );
	m_pGameDB->FreeConnection( pConn );
	if ( !bUpdated ) return DB_ERROR;

	pCharData2->Assign(sMigrated);
	bReprofiled = TRUE;
	return DB_OK;
}


bool COdbcManager::VerifyRanLifeCharacterStorage( DWORD dwUserNum, DWORD dwChaNum,
	DWORD dwFieldServerID, const char* szLeaseToken )
{
	if ( !m_pGameDB || !IsRanLifeReservedIdentity(dwUserNum) ||
		 dwChaNum == 0 || dwChaNum > 0x7fffffff ||
		 dwFieldServerID > 0x7fffffff ||
		 !RanLifeLeaseTokenValid(szLeaseToken) ) return false;

	ODBC_STMT* pConn = m_pGameDB->GetConnection();
	if ( !pConn ) return false;
	char szQuery[2048] = {0};
	_snprintf( szQuery, sizeof(szQuery)-1,
		"SET NOCOUNT ON; DECLARE @Token uniqueidentifier; SET @Token=CONVERT(uniqueidentifier,?); "
		"SELECT CASE WHEN EXISTS(SELECT 1 FROM dbo.RanLifeAI AS R "
		"INNER JOIN dbo.ChaInfo AS C ON C.ChaNum=%u AND C.UserNum=R.UserNum AND C.ChaDeleted=0 "
		"WHERE R.UserNum=%u AND R.Enabled=1 AND R.LifecycleState=0 AND R.ChaNum IS NULL "
		"AND R.LeaseFieldServerID=%u AND R.LeaseToken=@Token AND R.LeaseUntil>=GETDATE() "
		"AND CONVERT(nvarchar(33),C.ChaName)=R.AIName "
		"AND ISNULL(DATALENGTH(C.ChaSkills),0)>0 AND ISNULL(DATALENGTH(C.ChaSkillSlot),0)>0 "
		"AND ISNULL(DATALENGTH(C.ChaActionSlot),0)>0 AND ISNULL(DATALENGTH(C.ChaPutOnItems),0)>0 "
		"AND ISNULL(DATALENGTH(C.ChaInven),0)>0 AND ISNULL(DATALENGTH(C.ChaQuest),0)>0 "
		"AND ISNULL(DATALENGTH(C.ChaItemFood),0)>0 AND ISNULL(DATALENGTH(C.ChaActivity),0)>0 "
		"AND ISNULL(DATALENGTH(C.ChaCodex),0)>0 "
		"AND EXISTS(SELECT 1 FROM dbo.UserInven AS U WHERE U.UserNum=R.UserNum AND U.SGNum=%u)) "
		"THEN 1 ELSE 0 END;", dwChaNum, dwUserNum, dwFieldServerID,
		CCfg::GetInstance()->GetServerGroup() );

	SQLRETURN sReturn = ::SQLPrepare( pConn->hStmt, (SQLCHAR*)szQuery, SQL_NTS );
	RANLIFE_SQLLEN cbToken = SQL_NTS;
	if ( RanLifeSqlSuccess(sReturn) )
		sReturn = ::SQLBindParameter( pConn->hStmt, 1, SQL_PARAM_INPUT,
			SQL_C_CHAR, SQL_VARCHAR, RANLIFE_LEASE_TOKEN_LENGTH-1, 0,
			(SQLPOINTER)szLeaseToken, RANLIFE_LEASE_TOKEN_LENGTH, &cbToken );
	if ( RanLifeSqlSuccess(sReturn) ) sReturn = ::SQLExecute( pConn->hStmt );
	SQLINTEGER nComplete = 0;
	RANLIFE_SQLLEN cbComplete = 0;
	if ( RanLifeSqlSuccess(sReturn) ) sReturn = ::SQLFetch( pConn->hStmt );
	if ( RanLifeSqlSuccess(sReturn) )
		sReturn = ::SQLGetData( pConn->hStmt, 1, SQL_C_LONG, &nComplete, sizeof(nComplete), &cbComplete );
	if ( !RanLifeSqlSuccess(sReturn) ) Print( GetErrorString(pConn->hStmt) );
	m_pGameDB->FreeConnection( pConn );
	return RanLifeSqlSuccess(sReturn) && cbComplete != SQL_NULL_DATA && nComplete == 1;
}


int COdbcManager::ProvisionRanLifeCharacter( DWORD dwUserNum, DWORD dwFieldServerID,
	const char* szLeaseToken, DWORD& dwChaNum )
{
	dwChaNum = 0;
	DWORD dwRecoveredChaNum = 0;
	int nReconcile = ReconcileRanLifeCharacter( dwUserNum, dwFieldServerID,
		szLeaseToken, dwRecoveredChaNum );
	if ( nReconcile == RANLIFE_RECONCILE_BOUND )
	{
		dwChaNum = dwRecoveredChaNum;
		return DB_OK;
	}
	if ( nReconcile != RANLIFE_RECONCILE_EMPTY ) return DB_ERROR;

	SCHARDATA2 sAI;
	if ( PrepareRanLifeCharacterData(dwUserNum, dwFieldServerID, szLeaseToken, &sAI) != DB_OK )
	{
		ReleaseRanLifeProvisionLease( dwUserNum, dwFieldServerID, szLeaseToken );
		return DB_ERROR;
	}

	if ( !RenewRanLifeProvisionLease(dwUserNum, dwFieldServerID, 300, szLeaseToken) ||
		 !SetRanLifeProvisionStage(dwUserNum, dwFieldServerID, szLeaseToken, "CREATE_IN_PROGRESS") )
	{
		return DB_ERROR;
	}

	int nCreatedChaNum = CreateCharacterWithExpectedIdentity( &sAI, dwUserNum );
	if ( nCreatedChaNum <= 0 || (DWORD)nCreatedChaNum != dwUserNum )
	{
		DWORD dwIgnoredChaNum = 0;
		int nAfterFailure = ReconcileRanLifeCharacter( dwUserNum, dwFieldServerID,
			szLeaseToken, dwIgnoredChaNum );
		if ( nAfterFailure == RANLIFE_RECONCILE_EMPTY )
		{
			SetRanLifeProvisionError( dwUserNum, dwFieldServerID, szLeaseToken,
				"CreateNewCharacter failed before a complete character was recorded." );
		}
		return DB_ERROR;
	}

	if ( !RenewRanLifeProvisionLease(dwUserNum, dwFieldServerID, 300, szLeaseToken) ) return DB_ERROR;
	if ( !VerifyRanLifeCharacterStorage(dwUserNum, (DWORD)nCreatedChaNum,
		dwFieldServerID, szLeaseToken) )
	{
		SetRanLifeProvisionError( dwUserNum, dwFieldServerID, szLeaseToken,
			"Created character failed Ran Life storage completeness verification." );
		return DB_ERROR;
	}
	if ( !SetRanLifeProvisionStage(dwUserNum, dwFieldServerID, szLeaseToken, "CREATE_COMPLETE") )
		return DB_ERROR;
	if ( !BindRanLifeCharacter(dwUserNum, (DWORD)nCreatedChaNum, dwFieldServerID, szLeaseToken) )
	{
		return DB_ERROR;
	}

	dwChaNum = (DWORD)nCreatedChaNum;
	return DB_OK;
}


int COdbcManager::AcquireRanLifeLease( DWORD dwUserNum, DWORD dwFieldServerID, DWORD dwLeaseSeconds,
	SRANLIFE_DBIDENTITY& sIdentity, char* szLeaseToken, DWORD dwTokenCapacity )
{
	sIdentity = SRANLIFE_DBIDENTITY();
	if ( szLeaseToken && dwTokenCapacity ) szLeaseToken[0] = 0;
	if ( !m_pGameDB || !IsRanLifeReservedIdentity(dwUserNum) ||
		 dwFieldServerID > 0x7fffffff ||
		 dwLeaseSeconds < 15 || dwLeaseSeconds > 300 ||
		 !szLeaseToken || dwTokenCapacity < RANLIFE_LEASE_TOKEN_LENGTH ) return DB_ERROR;

	ODBC_STMT* pConn = m_pGameDB->GetConnection();
	if ( !pConn ) return DB_ERROR;

	char szQuery[1536] = {0};
	_snprintf( szQuery, sizeof(szQuery)-1,
		"SET NOCOUNT ON; DECLARE @Token uniqueidentifier,@Rows int; SET @Token=NEWID(); "
		"UPDATE dbo.RanLifeAI WITH(ROWLOCK,UPDLOCK) SET LeaseFieldServerID=%u,LeaseToken=@Token,"
		"LeaseUntil=DATEADD(second,%u,GETDATE()),LifecycleState=2,LastError=NULL,UpdatedAt=GETDATE() "
		"WHERE UserNum=%u AND Enabled=1 AND ChaNum IS NOT NULL AND "
		"((LifecycleState=1 AND LeaseToken IS NULL AND LeaseFieldServerID IS NULL AND LeaseUntil IS NULL) OR "
		"(LifecycleState=2 AND LeaseUntil<GETDATE())); "
		"SET @Rows=@@ROWCOUNT; IF @Rows=1 SELECT UserNum,ChaNum,TemplateChaNum,"
		"CONVERT(varchar(33),AIName),LifecycleState,CONVERT(int,Enabled),CONVERT(varchar(36),LeaseToken) "
		"FROM dbo.RanLifeAI WHERE UserNum=%u AND LeaseToken=@Token;",
		dwFieldServerID, dwLeaseSeconds, dwUserNum, dwUserNum );

	SQLRETURN sReturn = ::SQLExecDirect( pConn->hStmt, (SQLCHAR*)szQuery, SQL_NTS );
	bool bAcquired = false;
	if ( RanLifeSqlSuccess(sReturn) && RanLifeSqlSuccess(::SQLFetch(pConn->hStmt)) )
	{
		bAcquired = RanLifeReadIdentityRow( pConn->hStmt, sIdentity, szLeaseToken, dwTokenCapacity ) &&
			sIdentity.dwCharNum != 0 && sIdentity.byLifecycleState == 2 && sIdentity.bEnabled;
	}
	if ( !RanLifeSqlSuccess(sReturn) ) Print( GetErrorString(pConn->hStmt) );
	m_pGameDB->FreeConnection( pConn );
	return bAcquired ? DB_OK : DB_ERROR;
}


bool COdbcManager::RenewRanLifeLease( DWORD dwUserNum, DWORD dwFieldServerID, DWORD dwLeaseSeconds,
	const char* szLeaseToken )
{
	if ( !m_pGameDB || !IsRanLifeReservedIdentity(dwUserNum) ||
		 dwFieldServerID > 0x7fffffff ||
		 dwLeaseSeconds < 15 || dwLeaseSeconds > 300 ||
		 !RanLifeLeaseTokenValid(szLeaseToken) ) return false;

	ODBC_STMT* pConn = m_pGameDB->GetConnection();
	if ( !pConn ) return false;

	char szQuery[1024] = {0};
	_snprintf( szQuery, sizeof(szQuery)-1,
		"SET NOCOUNT ON; DECLARE @Token uniqueidentifier,@Rows int; SET @Token=CONVERT(uniqueidentifier,?); "
		"UPDATE dbo.RanLifeAI WITH(ROWLOCK) SET LeaseUntil=DATEADD(second,%u,GETDATE()),UpdatedAt=GETDATE() "
		"WHERE UserNum=%u AND Enabled=1 AND LifecycleState=2 AND ChaNum IS NOT NULL "
		"AND LeaseFieldServerID=%u AND LeaseToken=@Token AND LeaseUntil>=GETDATE(); "
		"SET @Rows=@@ROWCOUNT; SELECT @Rows;",
		dwLeaseSeconds, dwUserNum, dwFieldServerID );

	SQLRETURN sReturn = ::SQLPrepare( pConn->hStmt, (SQLCHAR*)szQuery, SQL_NTS );
	RANLIFE_SQLLEN cbToken = SQL_NTS;
	if ( RanLifeSqlSuccess(sReturn) )
	{
		sReturn = ::SQLBindParameter( pConn->hStmt, 1, SQL_PARAM_INPUT,
			SQL_C_CHAR, SQL_VARCHAR, RANLIFE_LEASE_TOKEN_LENGTH-1, 0,
			(SQLPOINTER)szLeaseToken, RANLIFE_LEASE_TOKEN_LENGTH, &cbToken );
	}
	if ( RanLifeSqlSuccess(sReturn) ) sReturn = ::SQLExecute( pConn->hStmt );
	bool bRenewed = RanLifeSqlSuccess(sReturn) && RanLifeReadAffectedOne( pConn->hStmt );
	if ( !RanLifeSqlSuccess(sReturn) ) Print( GetErrorString(pConn->hStmt) );
	m_pGameDB->FreeConnection( pConn );
	return bRenewed;
}


bool COdbcManager::MarkRanLifeSaved( DWORD dwUserNum, DWORD dwChaNum, DWORD dwFieldServerID,
	const char* szLeaseToken )
{
	if ( !m_pGameDB || !IsRanLifeReservedIdentity(dwUserNum) ||
		 dwChaNum == 0 || dwChaNum > 0x7fffffff ||
		 dwFieldServerID > 0x7fffffff ||
		 !RanLifeLeaseTokenValid(szLeaseToken) ) return false;

	ODBC_STMT* pConn = m_pGameDB->GetConnection();
	if ( !pConn ) return false;
	char szQuery[1024] = {0};
	_snprintf( szQuery, sizeof(szQuery)-1,
		"SET NOCOUNT ON; DECLARE @Token uniqueidentifier,@Rows int; SET @Token=CONVERT(uniqueidentifier,?); "
		"UPDATE dbo.RanLifeAI WITH(ROWLOCK) SET LastSavedAt=GETDATE(),UpdatedAt=GETDATE() "
		"WHERE UserNum=%u AND ChaNum=%u AND Enabled=1 AND LifecycleState=2 "
		"AND LeaseFieldServerID=%u AND LeaseToken=@Token AND LeaseUntil>=GETDATE(); "
		"SET @Rows=@@ROWCOUNT; SELECT @Rows;",
		dwUserNum, dwChaNum, dwFieldServerID );

	SQLRETURN sReturn = ::SQLPrepare( pConn->hStmt, (SQLCHAR*)szQuery, SQL_NTS );
	RANLIFE_SQLLEN cbToken = SQL_NTS;
	if ( RanLifeSqlSuccess(sReturn) )
		sReturn = ::SQLBindParameter( pConn->hStmt, 1, SQL_PARAM_INPUT,
			SQL_C_CHAR, SQL_VARCHAR, RANLIFE_LEASE_TOKEN_LENGTH-1, 0,
			(SQLPOINTER)szLeaseToken, RANLIFE_LEASE_TOKEN_LENGTH, &cbToken );
	if ( RanLifeSqlSuccess(sReturn) ) sReturn = ::SQLExecute( pConn->hStmt );
	bool bMarked = RanLifeSqlSuccess(sReturn) && RanLifeReadAffectedOne( pConn->hStmt );
	if ( !RanLifeSqlSuccess(sReturn) ) Print( GetErrorString(pConn->hStmt) );
	m_pGameDB->FreeConnection( pConn );
	return bMarked;
}


bool COdbcManager::ReleaseRanLifeLease( DWORD dwUserNum, DWORD dwFieldServerID, const char* szLeaseToken )
{
	if ( !m_pGameDB || !IsRanLifeReservedIdentity(dwUserNum) ||
		 dwFieldServerID > 0x7fffffff ||
		 !RanLifeLeaseTokenValid(szLeaseToken) ) return false;

	ODBC_STMT* pConn = m_pGameDB->GetConnection();
	if ( !pConn ) return false;

	char szQuery[1024] = {0};
	_snprintf( szQuery, sizeof(szQuery)-1,
		"SET NOCOUNT ON; DECLARE @Token uniqueidentifier,@Rows int; SET @Token=CONVERT(uniqueidentifier,?); "
		"UPDATE dbo.RanLifeAI WITH(ROWLOCK) SET LeaseFieldServerID=NULL,LeaseToken=NULL,LeaseUntil=NULL,"
		"LifecycleState=CASE WHEN Enabled=1 THEN 1 ELSE 3 END,UpdatedAt=GETDATE() "
		"WHERE UserNum=%u AND LifecycleState=2 AND LeaseFieldServerID=%u AND LeaseToken=@Token; "
		"SET @Rows=@@ROWCOUNT; SELECT @Rows;",
		dwUserNum, dwFieldServerID );

	SQLRETURN sReturn = ::SQLPrepare( pConn->hStmt, (SQLCHAR*)szQuery, SQL_NTS );
	RANLIFE_SQLLEN cbToken = SQL_NTS;
	if ( RanLifeSqlSuccess(sReturn) )
	{
		sReturn = ::SQLBindParameter( pConn->hStmt, 1, SQL_PARAM_INPUT,
			SQL_C_CHAR, SQL_VARCHAR, RANLIFE_LEASE_TOKEN_LENGTH-1, 0,
			(SQLPOINTER)szLeaseToken, RANLIFE_LEASE_TOKEN_LENGTH, &cbToken );
	}
	if ( RanLifeSqlSuccess(sReturn) ) sReturn = ::SQLExecute( pConn->hStmt );
	bool bReleased = RanLifeSqlSuccess(sReturn) && RanLifeReadAffectedOne( pConn->hStmt );
	if ( !RanLifeSqlSuccess(sReturn) ) Print( GetErrorString(pConn->hStmt) );
	m_pGameDB->FreeConnection( pConn );
	return bReleased;
}

#include "RanLifeStarterPotionDb.inl"
#include "RanLifePotionStatusDb.inl"
#include "RanLifePotionRecoveryDb.inl"
#include "RanLifePvPGuildGearDb.inl"
