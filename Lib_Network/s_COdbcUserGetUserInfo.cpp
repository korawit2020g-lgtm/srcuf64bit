#include "stdafx.h"
#include "s_COdbcManager.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

// �븸/ȫ��/�߱�
/*11-7-23, ItemShop Reworked w/ Gift & Discount - ufdev*/
int COdbcManager::GetPoints( int nChaNum , DWORD dwUserID , DWORD dwClientID , int *PPoints , int *VPPoints )
{
	if (dwUserID <= 0 || nChaNum <= 0)
	{
		return DB_ERROR;
	}
	
	SQLRETURN	sReturn = 0;
	ODBC_STMT* pConn = m_pUserDB->GetConnection();
	if (!pConn)	return DB_ERROR;

	SQLINTEGER nUserPoint	  = 0; SQLLEN cbUserPoint	   = SQL_NTS;
	SQLINTEGER nBattlePoint	  = 0; SQLLEN cbBattlePoint	   = SQL_NTS;
	// �߱� GameTime Check�� ���ؼ� �߰�

	TCHAR szTemp[256] = {0};
	_snprintf( szTemp, 256, "SELECT UserPoint, UserPoint2 FROM UserInfo WHERE UserNum='%d'",
							dwUserID );


    sReturn = ::SQLExecDirect(pConn->hStmt, 
							  (SQLCHAR*)szTemp, 
							  SQL_NTS);

	if ((sReturn != SQL_SUCCESS) && (sReturn != SQL_SUCCESS_WITH_INFO)) 
	{
        Print(szTemp);
		Print(GetErrorString(pConn->hStmt));
		m_pUserDB->FreeConnection(pConn);

		return DB_ERROR;
	}
	else
	{
		while(true)
		{
            sReturn = ::SQLFetch(pConn->hStmt);
			if (sReturn == SQL_ERROR || sReturn == SQL_SUCCESS_WITH_INFO)
			{
                Print(szTemp);
		        Print(GetErrorString(pConn->hStmt));
				m_pUserDB->FreeConnection(pConn);
				return DB_ERROR;
			}
 			if (sReturn == SQL_SUCCESS || sReturn == SQL_SUCCESS_WITH_INFO)
			{	
				::SQLGetData(pConn->hStmt, 1, SQL_C_LONG,           &nUserPoint, 0, &cbUserPoint);
				::SQLGetData(pConn->hStmt, 2, SQL_C_LONG,           &nBattlePoint, 0, &cbBattlePoint);

				*PPoints	= nUserPoint;
				*VPPoints	= nBattlePoint;
				
			}
			else
			{
				break;
			}
        }
	}
	m_pUserDB->FreeConnection(pConn);

    return DB_OK;
}

USER_INFO_BASIC COdbcManager::GetUserInfo(
	const TCHAR* szUsrId,
	const TCHAR* szPasswd )
{
	USER_INFO_BASIC uib;	

	uib.nUserNum = 0;

	if (szUsrId != NULL)
	{
		::StringCchCopy(uib.szUserID, USR_ID_LENGTH+1, szUsrId);
	}

	//std::strstream strTemp;
	//strTemp << "SELECT UserNum, UserID, LastLoginDate ";
	//strTemp << "FROM UserInfo WITH (NOLOCK) WHERE UserID = '";
	//strTemp << szUsrId;
	//strTemp << "' AND UserPass ='";
	//strTemp << szPasswd << "'";
	//strTemp << std::ends;

	TCHAR szTemp[256] = {0};
	_snprintf( szTemp, 256, "SELECT UserNum, UserID, LastLoginDate "
							"FROM UserInfo WITH (NOLOCK) WHERE UserID = '%s' AND UserPass ='%s'",
							szUsrId, szPasswd );

	SQLRETURN	sReturn = 0;
	ODBC_STMT* pConn = m_pUserDB->GetConnection();
	if (!pConn)	return uib;

	SQLINTEGER nUserNum=0; SQLLEN cbUserNum=SQL_NTS;

	sReturn = ::SQLExecDirect(pConn->hStmt, 
							  (SQLCHAR*)szTemp, 
							  SQL_NTS);

	if ((sReturn != SQL_SUCCESS) && (sReturn != SQL_SUCCESS_WITH_INFO)) 
	{
        Print(szTemp);
		Print(GetErrorString(pConn->hStmt));

		//strTemp.freeze( false );	// Note : std::strstream�� freeze. �� �ϸ� Leak �߻�.
	}
	else
	{
		while(true)
		{
			sReturn = ::SQLFetch(pConn->hStmt);
			if (sReturn == SQL_ERROR || sReturn == SQL_SUCCESS_WITH_INFO)
			{				
				break;
			}

 			if (sReturn == SQL_SUCCESS || sReturn == SQL_SUCCESS_WITH_INFO)
			{	
				::SQLGetData(pConn->hStmt, 1, SQL_C_LONG, &nUserNum, 0, &cbUserNum);
				uib.nUserNum = nUserNum;
			}
			else
			{
				break;		
			}
		}

		//strTemp.freeze( false );	// Note : std::strstream�� freeze. �� �ϸ� Leak �߻�.
	}
	m_pUserDB->FreeConnection(pConn);

	return uib;
}

/**
* ����� ������ �����´�
* Thailand
* \param szUserID 
* \param pMsg 
* \return 
*/
int COdbcManager::ThaiGetUserInfo(
	const TCHAR* szUserID, 
	NET_LOGIN_FEEDBACK_DATA2* pMsg )
{
	SQLRETURN	sReturn = 0;
	ODBC_STMT* pConn = m_pUserDB->GetConnection();
	if (!pConn)	return DB_ERROR;

    SQLINTEGER nUserNum       = 0; SQLLEN cbUserNum       = SQL_NTS;
    SQLINTEGER nUserType      = 0; SQLLEN cbUserType      = SQL_NTS;
    SQLINTEGER nChaRemain     = 0; SQLLEN cbChaRemain     = SQL_NTS;
    SQLINTEGER nChaTestRemain = 0; SQLLEN cbChaTestRemain = SQL_NTS;
	SQLINTEGER nUserThaiFlag  = 0; SQLLEN cbUserThaiFlag  = SQL_NTS;
    
    TIMESTAMP_STRUCT sPremiumDate;   SQLLEN cbPremiumDate   = SQL_NTS;
	TIMESTAMP_STRUCT sChatBlockDate; SQLLEN cbChatBlockDate = SQL_NTS;
    
 //   std::strstream strTemp;
	//strTemp << "SELECT UserNum, UserType, PremiumDate, ChaRemain, ChaTestRemain, ChatBlockDate, UserThaiFlag FROM UserInfo WHERE UserID='" << szUserID << "'";
	//strTemp << std::ends;

	TCHAR szTemp[256] = {0};
	_snprintf( szTemp, 256, "SELECT UserNum, UserType, PremiumDate, ChaRemain, "
							"ChaTestRemain, ChatBlockDate, UserThaiFlag FROM UserInfo WHERE UserID='%s'",
							szUserID );

    sReturn = ::SQLExecDirect(pConn->hStmt, 
							  (SQLCHAR*)szTemp, 
							  SQL_NTS);

	if ((sReturn != SQL_SUCCESS) && (sReturn != SQL_SUCCESS_WITH_INFO)) 
	{
        Print(szTemp);
		Print(GetErrorString(pConn->hStmt));
		m_pUserDB->FreeConnection(pConn);

		//strTemp.freeze( false );	// Note : std::strstream�� freeze. �� �ϸ� Leak �߻�.

		return DB_ERROR;
	}
	else
	{
		while(true)
		{
            sReturn = ::SQLFetch(pConn->hStmt);
			if (sReturn == SQL_ERROR || sReturn == SQL_SUCCESS_WITH_INFO)
			{
                Print(szTemp);
		        Print(GetErrorString(pConn->hStmt));
				m_pUserDB->FreeConnection(pConn);

				//strTemp.freeze( false );	// Note : std::strstream�� freeze. �� �ϸ� Leak �߻�.
				return DB_ERROR;
			}
 			if (sReturn == SQL_SUCCESS || sReturn == SQL_SUCCESS_WITH_INFO)
			{	
				::SQLGetData(pConn->hStmt, 1, SQL_C_LONG,           &nUserNum,       0, &cbUserNum);
                ::SQLGetData(pConn->hStmt, 2, SQL_C_LONG,           &nUserType,      0, &cbUserType);
                ::SQLGetData(pConn->hStmt, 3, SQL_C_TYPE_TIMESTAMP, &sPremiumDate,   0, &cbPremiumDate);
                ::SQLGetData(pConn->hStmt, 4, SQL_C_LONG,           &nChaRemain,     0, &cbChaRemain);
                ::SQLGetData(pConn->hStmt, 5, SQL_C_LONG,           &nChaTestRemain, 0, &cbChaTestRemain);
				::SQLGetData(pConn->hStmt, 6, SQL_C_TYPE_TIMESTAMP, &sChatBlockDate, 0, &cbChatBlockDate);
				::SQLGetData(pConn->hStmt, 7, SQL_C_LONG,           &nUserThaiFlag,  0, &cbUserThaiFlag);

                pMsg->nUserNum       = nUserNum;
                pMsg->nUserType      = nUserType;
				pMsg->uChaRemain     = (USHORT) nChaRemain;
                pMsg->uChaTestRemain = (USHORT) nChaTestRemain;
				pMsg->wThaiFlag      = (WORD) nUserThaiFlag; // Thailand ����� Ÿ�� �÷���

				VerifyTimeValid( "COdbcManager::ThaiGetUserInfo", "sPremiumDate", sPremiumDate );
				VerifyTimeValid( "COdbcManager::ThaiGetUserInfo", "sChatBlockDate", sChatBlockDate );

                CTime cTemp(sPremiumDate.year, sPremiumDate.month,  sPremiumDate.day, 
                            sPremiumDate.hour, sPremiumDate.minute, sPremiumDate.second);
                pMsg->tPremiumTime   = cTemp.GetTime();

				CTime cTemp2(sChatBlockDate.year, sChatBlockDate.month,  sChatBlockDate.day,
                             sChatBlockDate.hour, sChatBlockDate.minute, sChatBlockDate.second);
				pMsg->tChatBlockTime = cTemp2.GetTime();
			}
			else
			{
				break;
			}
        }

		//strTemp.freeze( false );	// Note : std::strstream�� freeze. �� �ϸ� Leak �߻�.
	}
	m_pUserDB->FreeConnection(pConn);

	// �ذ��� �߰�
	// �ذ��� ���� ���� ���θ� üũ�ϱ� ���ؼ�
	sReturn = 0;
	pConn = m_pGameDB->GetConnection();
	if (!pConn)	return DB_ERROR;

	SQLINTEGER nExtremeM = 0; SQLLEN cbExtremeM = SQL_NTS;
	SQLINTEGER nExtremeW = 0; SQLLEN cbExtremeW = SQL_NTS;

	// �ذ��� �������� ���� üũ 
	//std::strstream strTemp1;
	//strTemp1 << "Exec sp_Extreme ";
	//strTemp1 << nUserNum;
	//strTemp1 << std::ends;

	_snprintf( szTemp, 256, "Exec sp_Extreme %d", nUserNum );

	sReturn = ::SQLExecDirect(pConn->hStmt,
							(SQLCHAR*)szTemp,
							SQL_NTS);

	if ((sReturn != SQL_SUCCESS) && (sReturn != SQL_SUCCESS_WITH_INFO)) 
	{		
		Print(szTemp);		
		Print(GetErrorString(pConn->hStmt));
		m_pGameDB->FreeConnection(pConn);

		//strTemp1.freeze( false );	// Note : std::strstream�� freeze. �� �ϸ� Leak �߻�.
		return DB_ERROR;
	}

	while (true)
	{
		sReturn = ::SQLFetch(pConn->hStmt);
		if (sReturn == SQL_ERROR || sReturn == SQL_SUCCESS_WITH_INFO)
        {
			Print(szTemp);		
			Print(GetErrorString(pConn->hStmt));
            m_pGameDB->FreeConnection(pConn);

			//strTemp1.freeze( false );	// Note : std::strstream�� freeze. �� �ϸ� Leak �߻�.
            return DB_ERROR;
		}

		if (sReturn == SQL_SUCCESS || sReturn == SQL_SUCCESS_WITH_INFO)
		{
			// Bind data
			::SQLGetData( pConn->hStmt, 1, SQL_C_LONG, &nExtremeM, 0, &cbExtremeM );
			::SQLGetData( pConn->hStmt, 2, SQL_C_LONG, &nExtremeW, 0, &cbExtremeW );
			pMsg->nExtremeM = nExtremeM;
			pMsg->nExtremeW = nExtremeW;
		}
		else
		{
			break;
		}
		Sleep( 0 );
	}

	//strTemp1.freeze( false );	// Note : std::strstream�� freeze. �� �ϸ� Leak �߻�.

	m_pGameDB->FreeConnection(pConn);

    return DB_OK;
}

/**
* ����� ������ �����ͼ� Agent �� ����
*/
int COdbcManager::GetUserInfo(
	const TCHAR* szUserID,
	NET_LOGIN_FEEDBACK_DATA2* pMsg )
{
	SQLRETURN	sReturn = 0;
	ODBC_STMT* pConn = m_pUserDB->GetConnection();
	if (!pConn)	return DB_ERROR;

    SQLINTEGER nUserNum       = 0; SQLLEN cbUserNum       = SQL_NTS;
    SQLINTEGER nUserType      = 0; SQLLEN cbUserType      = SQL_NTS;
    SQLINTEGER nChaRemain     = 0; SQLLEN cbChaRemain     = SQL_NTS;
    SQLINTEGER nChaTestRemain = 0; SQLLEN cbChaTestRemain = SQL_NTS;
	SQLINTEGER nUserPoint	  = 0; SQLLEN cbUserPoint	   = SQL_NTS;
	SQLINTEGER nBattlePoint	  = 0; SQLLEN cbBattlePoint	   = SQL_NTS;
	SQLCHAR vUserEmail[USR_EMAIL+RSA_ADD+1]	  = {0}; SQLLEN cbUserEmail	   = SQL_NTS; //itemmall userpanel
	SQLINTEGER nChinaGameTime = 0; SQLLEN cbChinaGameTime = SQL_NTS;
    
    
    TIMESTAMP_STRUCT sPremiumDate;   SQLLEN cbPremiumDate   = SQL_NTS;
	TIMESTAMP_STRUCT sChatBlockDate; SQLLEN cbChatBlockDate = SQL_NTS;	


    
 //   std::strstream strTemp;
	//strTemp << "SELECT UserNum, UserType, PremiumDate, ChaRemain, ChaTestRemain, ChatBlockDate FROM UserInfo WHERE UserID='" << szUserID << "'";
	//strTemp << std::ends;
	TIMESTAMP_STRUCT sLastLoginTime; SQLLEN cbLastLoginTime = SQL_NTS;	
#if defined( CH_PARAM )
	// �߱� GameTime Check�� ���ؼ� �߰�

	SQLINTEGER nChinaGameTime = 0; SQLLEN cbChinaGameTime = SQL_NTS;
	SQLINTEGER nChinaOfflineTime = 0; SQLLEN cbChinaOfflineTime = SQL_NTS;
	SQLINTEGER nChinaUserAge = 0; SQLLEN cbChinaUserAge = SQL_NTS;


	/*TCHAR szTemp[256] = {0}; 
	_snprintf( szTemp, 256, "SELECT UserNum, UserType, PremiumDate, ChaRemain, "
							"ChaTestRemain, ChatBlockDate, PlayTime, OfflineTime, LastLoginDate, UserAge FROM UserInfo WHERE UserID='%s'",
							szUserID );*/
	TCHAR szTemp[256] = {0};
	_snprintf( szTemp, 256, "SELECT UserNum, UserType, PremiumDate, ChaRemain, "
							"ChaTestRemain, ChatBlockDate, PlayTime, OfflineTime, LastLoginDate, UserAge, UserEmail , UserPoint , UserPoint2 FROM UserInfo WHERE UserID='%s'",
							szUserID );

#elif defined(_RELEASED)

	//TCHAR szTemp[256] = {0};
	//_snprintf( szTemp, 256, "SELECT UserNum, UserType, PremiumDate, ChaRemain, "
	//	"ChaTestRemain, ChatBlockDate, LastLoginDate FROM UserInfo WHERE UserID='%s'",
	//	szUserID );

	TCHAR szTemp[256] = {0};
	_snprintf( szTemp, 256, "SELECT UserNum, UserType, PremiumDate, ChaRemain, "
		"ChaTestRemain, ChatBlockDate, LastLoginDate , UserEmail , UserPoint , UserPoint2 , PlayTime FROM UserInfo WHERE UserID='%s'",
		szUserID );

#else

	/*TCHAR szTemp[256] = {0};
	_snprintf( szTemp, 256, "SELECT UserNum, UserType, PremiumDate, ChaRemain, "
		"ChaTestRemain, ChatBlockDate FROM UserInfo WHERE UserID='%s'",
		szUserID );*/


	TCHAR szTemp[256] = {0};
	_snprintf( szTemp, 256, "SELECT UserNum, UserType, PremiumDate, ChaRemain, "
		"ChaTestRemain, ChatBlockDate , UserEmail , UserPoint , UserPoint2 , PlayTime FROM UserInfo WHERE UserID='%s'",
		szUserID );
#endif

    sReturn = ::SQLExecDirect(pConn->hStmt, 
							  (SQLCHAR*)szTemp, 
							  SQL_NTS);

	if ((sReturn != SQL_SUCCESS) && (sReturn != SQL_SUCCESS_WITH_INFO)) 
	{
        Print(szTemp);
		Print(GetErrorString(pConn->hStmt));
		m_pUserDB->FreeConnection(pConn);

		//strTemp.freeze( false );	// Note : std::strstream�� freeze. �� �ϸ� Leak �߻�.

		return DB_ERROR;
	}
	else
	{
#if defined( CH_PARAM )
		while(true)
		{
            sReturn = ::SQLFetch(pConn->hStmt);
			if (sReturn == SQL_ERROR || sReturn == SQL_SUCCESS_WITH_INFO)
			{
                Print(szTemp);
		        Print(GetErrorString(pConn->hStmt));
				m_pUserDB->FreeConnection(pConn);

				//strTemp.freeze( false );	// Note : std::strstream�� freeze. �� �ϸ� Leak �߻�.
				return DB_ERROR;
			}
 			if (sReturn == SQL_SUCCESS || sReturn == SQL_SUCCESS_WITH_INFO)
			{	
				::SQLGetData(pConn->hStmt, 1, SQL_C_LONG,           &nUserNum,       0, &cbUserNum);
                ::SQLGetData(pConn->hStmt, 2, SQL_C_LONG,           &nUserType,      0, &cbUserType);
                ::SQLGetData(pConn->hStmt, 3, SQL_C_TYPE_TIMESTAMP, &sPremiumDate,   0, &cbPremiumDate);
                ::SQLGetData(pConn->hStmt, 4, SQL_C_LONG,           &nChaRemain,     0, &cbChaRemain);
                ::SQLGetData(pConn->hStmt, 5, SQL_C_LONG,           &nChaTestRemain, 0, &cbChaTestRemain);
				::SQLGetData(pConn->hStmt, 6, SQL_C_TYPE_TIMESTAMP, &sChatBlockDate, 0, &cbChatBlockDate);

				::SQLGetData(pConn->hStmt, 7, SQL_C_LONG,           &nChinaGameTime, 0, &cbChinaGameTime);
				::SQLGetData(pConn->hStmt, 8, SQL_C_LONG,           &nChinaOfflineTime, 0, &cbChinaOfflineTime);
				::SQLGetData(pConn->hStmt, 9, SQL_C_TYPE_TIMESTAMP, &sLastLoginTime, 0, &cbLastLoginTime);
				::SQLGetData(pConn->hStmt, 10, SQL_C_LONG,           &nChinaUserAge, 0, &cbChinaUserAge);
				::SQLGetData(pConn->hStmt, 11, SQL_C_CHAR, vUserEmail  ,	 USR_EMAIL+RSA_ADD+1 , &cbUserEmail);
				::SQLGetData(pConn->hStmt, 12, SQL_C_LONG,           &nUserPoint, 0, &cbUserPoint);
				::SQLGetData(pConn->hStmt, 13, SQL_C_LONG,           &nBattlePoint, 0, &cbBattlePoint); //userpanel


                pMsg->nUserNum       = nUserNum;
                pMsg->nUserType      = nUserType;
				pMsg->uChaRemain     = (USHORT) nChaRemain;
                pMsg->uChaTestRemain = (USHORT) nChaTestRemain;

				VerifyTimeValid( "COdbcManager::GetUserInfo", "sLastLoginTime", sLastLoginTime );
				VerifyTimeValid( "COdbcManager::GetUserInfo", "sPremiumDate", sPremiumDate );
				VerifyTimeValid( "COdbcManager::GetUserInfo", "sChatBlockDate", sChatBlockDate );

                CTime cTemp(sPremiumDate.year, sPremiumDate.month,  sPremiumDate.day, 
                            sPremiumDate.hour, sPremiumDate.minute, sPremiumDate.second);
                pMsg->tPremiumTime   = cTemp.GetTime();

				CTime cTemp2(sChatBlockDate.year, sChatBlockDate.month,  sChatBlockDate.day,
                             sChatBlockDate.hour, sChatBlockDate.minute, sChatBlockDate.second);
				pMsg->tChatBlockTime = cTemp2.GetTime();

				pMsg->nChinaGameTime	= nChinaGameTime;
				pMsg->nChinaOfflineTime	= nChinaOfflineTime;

				CTime cTemp3(sLastLoginTime.year, sLastLoginTime.month,  sLastLoginTime.day,
                             sLastLoginTime.hour, sLastLoginTime.minute, sLastLoginTime.second);
				pMsg->tLastLoginTime = cTemp3.GetTime();
				
				pMsg->nChinaUserAge = nChinaUserAge;
				pMsg->uUserPoints	= nUserPoint;
				pMsg->uBattlePoints	= nBattlePoint;
				::StringCchCopy(pMsg->szUserEmail, USR_EMAIL+1, (const char*) vUserEmail); //userpanel
			}
			else
			{
				break;
			}
        }
 
#else
		while(true)
		{
            sReturn = ::SQLFetch(pConn->hStmt);
			if (sReturn == SQL_ERROR || sReturn == SQL_SUCCESS_WITH_INFO)
			{
                Print(szTemp);
		        Print(GetErrorString(pConn->hStmt));
				m_pUserDB->FreeConnection(pConn);

				//strTemp.freeze( false );	// Note : std::strstream�� freeze. �� �ϸ� Leak �߻�.
				return DB_ERROR;
			}
 			if (sReturn == SQL_SUCCESS || sReturn == SQL_SUCCESS_WITH_INFO)
			{	
				::SQLGetData(pConn->hStmt, 1, SQL_C_LONG,           &nUserNum,       0, &cbUserNum);
                ::SQLGetData(pConn->hStmt, 2, SQL_C_LONG,           &nUserType,      0, &cbUserType);
                ::SQLGetData(pConn->hStmt, 3, SQL_C_TYPE_TIMESTAMP, &sPremiumDate,   0, &cbPremiumDate);
                ::SQLGetData(pConn->hStmt, 4, SQL_C_LONG,           &nChaRemain,     0, &cbChaRemain);
                ::SQLGetData(pConn->hStmt, 5, SQL_C_LONG,           &nChaTestRemain, 0, &cbChaTestRemain);
				::SQLGetData(pConn->hStmt, 6, SQL_C_TYPE_TIMESTAMP, &sChatBlockDate, 0, &cbChatBlockDate);

#if defined(_RELEASED)
				::SQLGetData(pConn->hStmt, 7, SQL_C_TYPE_TIMESTAMP, &sLastLoginTime, 0, &cbLastLoginTime);
				::SQLGetData(pConn->hStmt, 8, SQL_C_CHAR, vUserEmail  ,	 USR_EMAIL+RSA_ADD+1 , &cbUserEmail);
				::SQLGetData(pConn->hStmt, 9, SQL_C_LONG,           &nUserPoint, 0, &cbUserPoint);
				::SQLGetData(pConn->hStmt, 10, SQL_C_LONG,           &nBattlePoint, 0, &cbBattlePoint);
				::SQLGetData(pConn->hStmt, 11, SQL_C_LONG,           &nChinaGameTime, 0, &cbChinaGameTime);
#else
				
				::SQLGetData(pConn->hStmt, 7, SQL_C_CHAR, vUserEmail  ,	 USR_EMAIL+RSA_ADD+1 , &cbUserEmail);
				::SQLGetData(pConn->hStmt, 8, SQL_C_LONG,           &nUserPoint, 0, &cbUserPoint);
				::SQLGetData(pConn->hStmt, 9, SQL_C_LONG,           &nBattlePoint, 0, &cbBattlePoint);
				::SQLGetData(pConn->hStmt, 10, SQL_C_LONG,           &nChinaGameTime, 0, &cbChinaGameTime); //itemmall userpanel
#endif


                pMsg->nUserNum       = nUserNum;
                pMsg->nUserType      = nUserType;
				pMsg->uChaRemain     = (USHORT) nChaRemain;
                pMsg->uChaTestRemain = (USHORT) nChaTestRemain;

				VerifyTimeValid( "COdbcManager::GetUserInfo", "sPremiumDate", sPremiumDate );
				VerifyTimeValid( "COdbcManager::GetUserInfo", "sChatBlockDate", sChatBlockDate );

                CTime cTemp(sPremiumDate.year, sPremiumDate.month,  sPremiumDate.day, 
                            sPremiumDate.hour, sPremiumDate.minute, sPremiumDate.second);
                pMsg->tPremiumTime   = cTemp.GetTime();

				CTime cTemp2(sChatBlockDate.year, sChatBlockDate.month,  sChatBlockDate.day,
                             sChatBlockDate.hour, sChatBlockDate.minute, sChatBlockDate.second);
				pMsg->tChatBlockTime = cTemp2.GetTime();

	

#if defined(_RELEASED)
				VerifyTimeValid( "COdbcManager::GetUserInfo", "sLastLoginTime", sLastLoginTime );

				CTime cTemp3(sLastLoginTime.year, sLastLoginTime.month,  sLastLoginTime.day,
					sLastLoginTime.hour, sLastLoginTime.minute, sLastLoginTime.second);
				pMsg->tLastLoginTime = cTemp3.GetTime();
				pMsg->uUserPoints	= nUserPoint;
				pMsg->uBattlePoints	= nBattlePoint;
				pMsg->nChinaGameTime	= nChinaGameTime;
				
				::StringCchCopy(pMsg->szUserEmail, USR_ID_LENGTH+1, (const char*) vUserEmail);
#else
				
				pMsg->uUserPoints	= nUserPoint;
				pMsg->uBattlePoints	= nBattlePoint;
				pMsg->nChinaGameTime	= nChinaGameTime;
				
				::StringCchCopy(pMsg->szUserEmail, USR_ID_LENGTH+1, (const char*) vUserEmail); //itemmall userpanel
#endif

			}
			else
			{
				break;
			}
        }
#endif
		//strTemp.freeze( false );	// Note : std::strstream�� freeze. �� �ϸ� Leak �߻�.
	}
	m_pUserDB->FreeConnection(pConn);

	// �ذ��� �߰�
	// �ذ��� ���� ���� ���θ� üũ�ϱ� ���ؼ�
	sReturn = 0;
	pConn = m_pGameDB->GetConnection(); 
	if (!pConn)	return DB_ERROR;

	SQLINTEGER nExtremeM = 0; SQLLEN cbExtremeM = SQL_NTS;
	SQLINTEGER nExtremeW = 0; SQLLEN cbExtremeW = SQL_NTS;

	// �ذ��� �������� ���� üũ 
	//std::strstream strTemp1;
	//strTemp1 << "Exec sp_Extreme ";
	//strTemp1 << nUserNum;
	//strTemp1 << std::ends;

	_snprintf( szTemp, 256, "Exec sp_Extreme %d", nUserNum );

	sReturn = ::SQLExecDirect(pConn->hStmt,
							(SQLCHAR*)szTemp, 
							SQL_NTS);

	if ((sReturn != SQL_SUCCESS) && (sReturn != SQL_SUCCESS_WITH_INFO)) 
	{		
		Print(szTemp);		
		Print(GetErrorString(pConn->hStmt));
		m_pGameDB->FreeConnection(pConn);

		//strTemp1.freeze( false );	// Note : std::strstream�� freeze. �� �ϸ� Leak �߻�.
		return DB_ERROR;
	}

	while (true)
	{
		sReturn = ::SQLFetch(pConn->hStmt);
		if (sReturn == SQL_ERROR || sReturn == SQL_SUCCESS_WITH_INFO)
        {
			Print(szTemp);		
			Print(GetErrorString(pConn->hStmt));
            m_pGameDB->FreeConnection(pConn);

			//strTemp1.freeze( false );	// Note : std::strstream�� freeze. �� �ϸ� Leak �߻�.
            return DB_ERROR;
		}

		if (sReturn == SQL_SUCCESS || sReturn == SQL_SUCCESS_WITH_INFO)
		{
			// Bind data
			::SQLGetData( pConn->hStmt, 1, SQL_C_LONG, &nExtremeM, 0, &cbExtremeM );
			::SQLGetData( pConn->hStmt, 2, SQL_C_LONG, &nExtremeW, 0, &cbExtremeW );
			pMsg->nExtremeM = nExtremeM;
			pMsg->nExtremeW = nExtremeW;
		}
		else
		{
			break;
		}
		Sleep( 0 );
	}

	//strTemp1.freeze( false );	// Note : std::strstream�� freeze. �� �ϸ� Leak �߻�.
	
	/*dmk14 level required gametime*/
	sReturn = 0;
	pConn = m_pGameDB->GetConnection(); 
	if (!pConn)	return DB_ERROR;


    SQLINTEGER nChaLevel = 0; SQLLEN cbChaLevel = SQL_NTS;
	_snprintf( szTemp, 512, "SELECT ChaLevel FROM ChaInfo Where UserNum='%d' and ChaDeleted = 0", nUserNum );

	sReturn = ::SQLExecDirect(pConn->hStmt,
							(SQLCHAR*)szTemp, 
							SQL_NTS);

	if ((sReturn != SQL_SUCCESS) && (sReturn != SQL_SUCCESS_WITH_INFO)) 
	{		
		Print(szTemp);		
		Print(GetErrorString(pConn->hStmt));
		m_pGameDB->FreeConnection(pConn);

		return DB_ERROR;
	}

    while(true)
	{
		sReturn = ::SQLFetch(pConn->hStmt);
		if (sReturn == SQL_ERROR || sReturn == SQL_SUCCESS_WITH_INFO)
        {
            Print(szTemp);		
			Print(GetErrorString(pConn->hStmt));
			m_pGameDB->FreeConnection(pConn);

            return DB_ERROR;
		}

		if (sReturn == SQL_SUCCESS || sReturn == SQL_SUCCESS_WITH_INFO)
		{   
			::SQLGetData(pConn->hStmt, 1, SQL_C_LONG, &nChaLevel, 0, &cbChaLevel );
			/* Game-time gain follows the maximum level configured in default.charclass. */
			if( nChaLevel >= GLCONST_CHAR::wMAX_LEVEL )	pMsg->bGameTime = true;
		}
		else
		{
			break;
		}
		Sleep( 0 );
	}
	/*dmk14 level required gametime*/

	m_pGameDB->FreeConnection(pConn);

    return DB_OK;
}

/**
* DAUM : ����� ������ �����ͼ� Agent �� ����
*/
int COdbcManager::DaumGetUserInfo(
	const TCHAR* szGID,
	DAUM_NET_LOGIN_FEEDBACK_DATA2* pMsg )
{
    SQLRETURN	sReturn = 0;
	ODBC_STMT* pConn = m_pUserDB->GetConnection();
	if (!pConn)	return DB_ERROR;

    SQLINTEGER nUserNum  = 0; SQLLEN cbUserNum   = SQL_NTS;
    SQLINTEGER nUserType = 0; SQLLEN cbUserType   = SQL_NTS;
    SQLINTEGER nChaRemain = 0; SQLLEN cbChaRemain = SQL_NTS;
    SQLINTEGER nChaTestRemain = 0; SQLLEN cbChaTestRemain = SQL_NTS;
    
    TIMESTAMP_STRUCT sPremiumDate;   SQLLEN cbPremiumDate   = SQL_NTS;
	TIMESTAMP_STRUCT sChatBlockDate; SQLLEN cbChatBlockDate = SQL_NTS;
    
 //   std::strstream strTemp;
	//strTemp << "SELECT UserNum, UserType, PremiumDate, ChaRemain, ChaTestRemain, ChatBlockDate FROM DaumUserInfo WHERE UserUID='" << szUID << "'";
	//strTemp << std::ends;

	TCHAR szTemp[256] = {0};
	_snprintf( szTemp, 256, "SELECT UserNum, UserType, PremiumDate, ChaRemain, "
							"ChaTestRemain, ChatBlockDate FROM DaumUserInfo WHERE UserGID='%s'",
							szGID );

    sReturn = ::SQLExecDirect(pConn->hStmt, 
							  (SQLCHAR*)szTemp, 
							  SQL_NTS);

	if ((sReturn != SQL_SUCCESS) && (sReturn != SQL_SUCCESS_WITH_INFO)) 
	{
        Print(szTemp);
		Print(GetErrorString(pConn->hStmt));
		m_pUserDB->FreeConnection(pConn);

		//strTemp.freeze( false );	// Note : std::strstream�� freeze. �� �ϸ� Leak �߻�.

		return DB_ERROR;
	}
	else
	{
		while(true)
		{
            sReturn = ::SQLFetch(pConn->hStmt);
			if (sReturn == SQL_ERROR || sReturn == SQL_SUCCESS_WITH_INFO)
			{
                Print(szTemp);
		        Print(GetErrorString(pConn->hStmt));
				m_pUserDB->FreeConnection(pConn);

				//strTemp.freeze( false );	// Note : std::strstream�� freeze. �� �ϸ� Leak �߻�.
				return DB_ERROR;
			}
 			if (sReturn == SQL_SUCCESS || sReturn == SQL_SUCCESS_WITH_INFO)
			{	
				::SQLGetData(pConn->hStmt, 1, SQL_C_LONG,           &nUserNum,       0, &cbUserNum);
                ::SQLGetData(pConn->hStmt, 2, SQL_C_LONG,           &nUserType,      0, &cbUserType);
                ::SQLGetData(pConn->hStmt, 3, SQL_C_TYPE_TIMESTAMP, &sPremiumDate,   0, &cbPremiumDate);
                ::SQLGetData(pConn->hStmt, 4, SQL_C_LONG,           &nChaRemain,     0, &cbChaRemain);
                ::SQLGetData(pConn->hStmt, 5, SQL_C_LONG,           &nChaTestRemain, 0, &cbChaTestRemain);
				::SQLGetData(pConn->hStmt, 6, SQL_C_TYPE_TIMESTAMP, &sChatBlockDate, 0, &cbChatBlockDate);

                pMsg->nUserNum  = nUserNum;
                pMsg->nUserType = nUserType;
				pMsg->uChaRemain     = (USHORT) nChaRemain;
                pMsg->uChaTestRemain = (USHORT) nChaTestRemain;


				VerifyTimeValid( "COdbcManager::DaumGetUserInfo", "sPremiumDate", sPremiumDate );
				VerifyTimeValid( "COdbcManager::DaumGetUserInfo", "sChatBlockDate", sChatBlockDate );

                CTime cTemp(sPremiumDate.year, sPremiumDate.month,  sPremiumDate.day, 
                            sPremiumDate.hour, sPremiumDate.minute, sPremiumDate.second);
                pMsg->tPremiumTime   = cTemp.GetTime();

				CTime cTemp2(sChatBlockDate.year, sChatBlockDate.month,  sChatBlockDate.day,
                             sChatBlockDate.hour, sChatBlockDate.minute, sChatBlockDate.second);
				pMsg->tChatBlockTime = cTemp2.GetTime();
			}
			else
			{
				break;
			}
        }

		//strTemp.freeze( false );	// Note : std::strstream�� freeze. �� �ϸ� Leak �߻�.
	}
	m_pUserDB->FreeConnection(pConn);

    // �ذ��� �߰�
	// �ذ��� ���� ���� ���θ� üũ�ϱ� ���ؼ�
	sReturn = 0;
	pConn = m_pGameDB->GetConnection(); 
	if (!pConn)	return DB_ERROR;

	SQLINTEGER nExtremeM = 0; SQLLEN cbExtremeM = SQL_NTS;
	SQLINTEGER nExtremeW = 0; SQLLEN cbExtremeW = SQL_NTS;

	// �ذ��� �������� ���� üũ 
	//std::strstream strTemp1;
	//strTemp1 << "Exec sp_Extreme ";
	//strTemp1 << nUserNum;
	//strTemp1 << std::ends;

	_snprintf( szTemp, 256, "Exec sp_Extreme %d", nUserNum );

	sReturn = ::SQLExecDirect(pConn->hStmt,
							(SQLCHAR*)szTemp, 
							SQL_NTS);

	if ((sReturn != SQL_SUCCESS) && (sReturn != SQL_SUCCESS_WITH_INFO)) 
	{		
		Print(szTemp);		
		Print(GetErrorString(pConn->hStmt));
		m_pGameDB->FreeConnection(pConn);

		//strTemp1.freeze( false );	// Note : std::strstream�� freeze. �� �ϸ� Leak �߻�.
		return DB_ERROR;
	}

	while (true)
	{
		sReturn = ::SQLFetch(pConn->hStmt);
		if (sReturn == SQL_ERROR || sReturn == SQL_SUCCESS_WITH_INFO)
        {
			Print(szTemp);		
			Print(GetErrorString(pConn->hStmt));
            m_pGameDB->FreeConnection(pConn);

			//strTemp1.freeze( false );	// Note : std::strstream�� freeze. �� �ϸ� Leak �߻�.
            return DB_ERROR;
		}

		if (sReturn == SQL_SUCCESS || sReturn == SQL_SUCCESS_WITH_INFO)
		{
			// Bind data
			::SQLGetData( pConn->hStmt, 1, SQL_C_LONG, &nExtremeM, 0, &cbExtremeM );
			::SQLGetData( pConn->hStmt, 2, SQL_C_LONG, &nExtremeW, 0, &cbExtremeW );
			pMsg->nExtremeM = nExtremeM;
			pMsg->nExtremeW = nExtremeW;
		}
		else
		{
			break;
		}
		Sleep( 0 );
	}
	
	//strTemp1.freeze( false );	// Note : std::strstream�� freeze. �� �ϸ� Leak �߻�.	

	m_pGameDB->FreeConnection(pConn);

	// Daum �н����� �Է��� ���ؼ� �ڵ带 �߰��Ѵ�.
	sReturn = 0;
	pConn = m_pUserDB->GetConnection();
	if (!pConn) return DB_ERROR;

	SQLINTEGER nCheckFlag = 0; SQLLEN cbCheckFlag = SQL_NTS;

	// User�� �н����� �Է� ���� �Ǵ�
	//std::strstream strTemp2;
	//strTemp2 << "SELECT CheckFlag FROM ";
	//strTemp2 << "DaumUserInfo WHERE UserUID='" << szUID << "'";
	//strTemp2 << std::ends;

	_snprintf( szTemp, 256, "SELECT CheckFlag FROM DaumUserInfo WHERE UserGID='%s'", szGID );

	sReturn = ::SQLExecDirect( pConn->hStmt, ( SQLCHAR*)szTemp, SQL_NTS );

	if( (sReturn != SQL_SUCCESS ) && (sReturn != SQL_SUCCESS_WITH_INFO ))
	{
		Print(szTemp);
		Print(GetErrorString(pConn->hStmt));
		m_pUserDB->FreeConnection( false );

		//strTemp2.freeze( false );	// Note : std::strstream�� freeze. �� �ϸ� Leak �߻�.
		return DB_ERROR;
	}

	while( true )
	{
		sReturn = ::SQLFetch( pConn->hStmt );
		if( sReturn == SQL_ERROR || sReturn == SQL_SUCCESS_WITH_INFO )
		{
			Print(szTemp);		
			Print(GetErrorString(pConn->hStmt));
            m_pUserDB->FreeConnection(pConn);

			//strTemp2.freeze( false );	// Note : std::strstream�� freeze. �� �ϸ� Leak �߻�.
            return DB_ERROR;
		}
		if( sReturn == SQL_SUCCESS || sReturn == SQL_SUCCESS_WITH_INFO )
		{
			::SQLGetData( pConn->hStmt, 1, SQL_C_LONG, &nCheckFlag, 0, &cbCheckFlag );

			pMsg->nCheckFlag = nCheckFlag;
		}
		else
		{
			break;
		}
		Sleep( 0 );
	}

	//strTemp2.freeze( false );	// Note : std::strstream�� freeze. �� �ϸ� Leak �߻�.

	m_pUserDB->FreeConnection(pConn);

    return DB_OK;
}

/**
* GSP ����� ������ �����´�.
* \param szUserID UserID varchar(50)
* \param pMsg
* \return 
*/
int COdbcManager::GspGetUserInfo(
	const TCHAR* szUserID,
	GSP_NET_LOGIN_FEEDBACK_DATA2* pMsg )
{
	SQLRETURN sReturn = 0;
	ODBC_STMT* pConn = m_pUserDB->GetConnection();
	if (!pConn)	return DB_ERROR;

    SQLINTEGER nUserNum  = 0; SQLLEN cbUserNum   = SQL_NTS;
    SQLINTEGER nUserType = 0; SQLLEN cbUserType   = SQL_NTS;
    SQLINTEGER nChaRemain = 0; SQLLEN cbChaRemain = SQL_NTS;
    SQLINTEGER nChaTestRemain = 0; SQLLEN cbChaTestRemain = SQL_NTS;
    
    TIMESTAMP_STRUCT sPremiumDate;   SQLLEN cbPremiumDate   = SQL_NTS;
	TIMESTAMP_STRUCT sChatBlockDate; SQLLEN cbChatBlockDate = SQL_NTS;
    
 //   std::strstream strTemp;
	//strTemp << "SELECT UserNum, UserType, PremiumDate, ChaRemain, ChaTestRemain, ChatBlockDate ";
	//strTemp << "FROM GspUserInfo WHERE UserID='" << szUserID << "'";
	//strTemp << std::ends;

	TCHAR szTemp[256] = {0};
	_snprintf( szTemp, 256, "SELECT UserNum, UserType, PremiumDate, ChaRemain, ChaTestRemain, ChatBlockDate "
							"FROM GspUserInfo WHERE UserID='%s'", szUserID );

    sReturn = ::SQLExecDirect(
					pConn->hStmt,
					(SQLCHAR*)szTemp,
					SQL_NTS );

	if ( (sReturn != SQL_SUCCESS) && (sReturn != SQL_SUCCESS_WITH_INFO) )
	{
        Print( szTemp );
		Print( GetErrorString( pConn->hStmt ) );
		m_pUserDB->FreeConnection( pConn );
		//strTemp.freeze( false );	// Note : std::strstream�� freeze. �� �ϸ� Leak �߻�.
		return DB_ERROR;
	}
	else
	{
		while (true)
		{
            sReturn = ::SQLFetch( pConn->hStmt );
			if ( (sReturn == SQL_ERROR) || (sReturn == SQL_SUCCESS_WITH_INFO) )
			{
                Print( szTemp );
		        Print( GetErrorString( pConn->hStmt ) );
				m_pUserDB->FreeConnection( pConn );

				//strTemp.freeze( false );	// Note : std::strstream�� freeze. �� �ϸ� Leak �߻�.
				return DB_ERROR;
			}
 			if ( (sReturn == SQL_SUCCESS) || (sReturn == SQL_SUCCESS_WITH_INFO) )
			{	
				::SQLGetData(pConn->hStmt, 1, SQL_C_LONG,           &nUserNum,       0, &cbUserNum);
                ::SQLGetData(pConn->hStmt, 2, SQL_C_LONG,           &nUserType,      0, &cbUserType);
                ::SQLGetData(pConn->hStmt, 3, SQL_C_TYPE_TIMESTAMP, &sPremiumDate,   0, &cbPremiumDate);
                ::SQLGetData(pConn->hStmt, 4, SQL_C_LONG,           &nChaRemain,     0, &cbChaRemain);
                ::SQLGetData(pConn->hStmt, 5, SQL_C_LONG,           &nChaTestRemain, 0, &cbChaTestRemain);
				::SQLGetData(pConn->hStmt, 6, SQL_C_TYPE_TIMESTAMP, &sChatBlockDate, 0, &cbChatBlockDate);

                pMsg->nUserNum  = nUserNum;
                pMsg->nUserType = nUserType;
				pMsg->uChaRemain     = (USHORT) nChaRemain;
                pMsg->uChaTestRemain = (USHORT) nChaTestRemain;

				VerifyTimeValid( "COdbcManager::GspGetUserInfo", "sPremiumDate", sPremiumDate );
				VerifyTimeValid( "COdbcManager::GspGetUserInfo", "sChatBlockDate", sChatBlockDate );

                CTime cTemp(sPremiumDate.year, sPremiumDate.month,  sPremiumDate.day, 
                            sPremiumDate.hour, sPremiumDate.minute, sPremiumDate.second);
                pMsg->tPremiumTime   = cTemp.GetTime();

				CTime cTemp2(sChatBlockDate.year, sChatBlockDate.month,  sChatBlockDate.day,
                             sChatBlockDate.hour, sChatBlockDate.minute, sChatBlockDate.second);
				pMsg->tChatBlockTime = cTemp2.GetTime();
			}
			else
			{
				break;
			}
        }

		//strTemp.freeze( false );	// Note : std::strstream�� freeze. �� �ϸ� Leak �߻�.
	}
	m_pUserDB->FreeConnection(pConn);
    return DB_OK;
}

// ����������
int COdbcManager::TerraGetUserInfo(
	const TCHAR* szTLoginName, 
	TERRA_NET_LOGIN_FEEDBACK_DATA2* pMsg )
{
	SQLRETURN sReturn = 0;
	ODBC_STMT* pConn = m_pUserDB->GetConnection();
	if (!pConn)	return DB_ERROR;

    SQLINTEGER nUserNum  = 0; SQLLEN cbUserNum   = SQL_NTS;
    SQLINTEGER nUserType = 0; SQLLEN cbUserType   = SQL_NTS;
    SQLINTEGER nChaRemain = 0; SQLLEN cbChaRemain = SQL_NTS;
    SQLINTEGER nChaTestRemain = 0; SQLLEN cbChaTestRemain = SQL_NTS;
    
    TIMESTAMP_STRUCT sPremiumDate;   SQLLEN cbPremiumDate   = SQL_NTS;
	TIMESTAMP_STRUCT sChatBlockDate; SQLLEN cbChatBlockDate = SQL_NTS;
    
 //   std::strstream strTemp;
	//strTemp << "SELECT UserNum, UserType, PremiumDate, ChaRemain, ChaTestRemain, ChatBlockDate ";
	//strTemp << "FROM TerraUserInfo WHERE TLoginName='" << szTLoginName << "'";
	//strTemp << std::ends;

#if defined( VN_PARAM ) //vietnamtest%%%
// ��Ʈ�� Ž�� ���� �ý��� �߰�

	SQLINTEGER nVTGameTime = 0; SQLLEN cbVTGameTime = SQL_NTS;
	TIMESTAMP_STRUCT sLastLoginTime; SQLLEN cbLastLoginTime = SQL_NTS;	

	TCHAR szTemp[256] = {0};
	_snprintf( szTemp, 256, "SELECT UserNum, UserType, PremiumDate, ChaRemain, "
			   "ChaTestRemain, ChatBlockDate, GameTime, LastLoginDate FROM TerraUserInfo WHERE TLoginName='%s'", 
			   szTLoginName );
#else

	TCHAR szTemp[256] = {0};
	_snprintf( szTemp, 256, "SELECT UserNum, UserType, PremiumDate, ChaRemain, ChaTestRemain, ChatBlockDate "
							"FROM TerraUserInfo WHERE TLoginName='%s'", szTLoginName );
#endif

    sReturn = ::SQLExecDirect(pConn->hStmt, 
							  (SQLCHAR*)szTemp, 
							  SQL_NTS);

	if ((sReturn != SQL_SUCCESS) && (sReturn != SQL_SUCCESS_WITH_INFO)) 
	{
        Print(szTemp);
		Print(GetErrorString(pConn->hStmt));
		m_pUserDB->FreeConnection(pConn);

		//strTemp.freeze( false );	// Note : std::strstream�� freeze. �� �ϸ� Leak �߻�.

		return DB_ERROR;
	}
	else
	{
#if defined( VN_PARAM ) //vietnamtest%%%
		while(true)
		{
			sReturn = ::SQLFetch(pConn->hStmt);
			if (sReturn == SQL_ERROR || sReturn == SQL_SUCCESS_WITH_INFO)
			{
				Print(szTemp);
				Print(GetErrorString(pConn->hStmt));
				m_pUserDB->FreeConnection(pConn);

				//strTemp.freeze( false );	// Note : std::strstream�� freeze. �� �ϸ� Leak �߻�.
				return DB_ERROR;
			}
			if (sReturn == SQL_SUCCESS || sReturn == SQL_SUCCESS_WITH_INFO)
			{	
				::SQLGetData(pConn->hStmt, 1, SQL_C_LONG,           &nUserNum,       0, &cbUserNum);
				::SQLGetData(pConn->hStmt, 2, SQL_C_LONG,           &nUserType,      0, &cbUserType);
				::SQLGetData(pConn->hStmt, 3, SQL_C_TYPE_TIMESTAMP, &sPremiumDate,   0, &cbPremiumDate);
				::SQLGetData(pConn->hStmt, 4, SQL_C_LONG,           &nChaRemain,     0, &cbChaRemain);
				::SQLGetData(pConn->hStmt, 5, SQL_C_LONG,           &nChaTestRemain, 0, &cbChaTestRemain);
				::SQLGetData(pConn->hStmt, 6, SQL_C_TYPE_TIMESTAMP, &sChatBlockDate, 0, &cbChatBlockDate);

				::SQLGetData(pConn->hStmt, 7, SQL_C_LONG,           &nVTGameTime, 0, &cbVTGameTime);
				::SQLGetData(pConn->hStmt, 8, SQL_C_TYPE_TIMESTAMP, &sLastLoginTime, 0, &cbLastLoginTime);

				pMsg->nUserNum       = nUserNum;
				pMsg->nUserType      = nUserType;
				pMsg->uChaRemain     = (USHORT) nChaRemain;
				pMsg->uChaTestRemain = (USHORT) nChaTestRemain;


				VerifyTimeValid( "COdbcManager::TerraGetUserInfo", "sPremiumDate", sPremiumDate );
				VerifyTimeValid( "COdbcManager::TerraGetUserInfo", "sChatBlockDate", sChatBlockDate );
				VerifyTimeValid( "COdbcManager::TerraGetUserInfo", "sLastLoginTime", sLastLoginTime );
		
				CTime cTemp(sPremiumDate.year, sPremiumDate.month,  sPremiumDate.day, 
					sPremiumDate.hour, sPremiumDate.minute, sPremiumDate.second);
				pMsg->tPremiumTime   = cTemp.GetTime();

				CTime cTemp2(sChatBlockDate.year, sChatBlockDate.month,  sChatBlockDate.day,
					sChatBlockDate.hour, sChatBlockDate.minute, sChatBlockDate.second);
				pMsg->tChatBlockTime = cTemp2.GetTime();

				pMsg->nVTGameTime	= nVTGameTime;

				CTime cTemp3(sLastLoginTime.year, sLastLoginTime.month,  sLastLoginTime.day,
					sLastLoginTime.hour, sLastLoginTime.minute, sLastLoginTime.second);
				pMsg->tLastLoginTime = cTemp3.GetTime();
			}
			else
			{
				break;
			}
		}
#else
		while(true)
		{
            sReturn = ::SQLFetch(pConn->hStmt);
			if (sReturn == SQL_ERROR || sReturn == SQL_SUCCESS_WITH_INFO)
			{
                Print(szTemp);
		        Print(GetErrorString(pConn->hStmt));
				m_pUserDB->FreeConnection(pConn);

				//strTemp.freeze( false );	// Note : std::strstream�� freeze. �� �ϸ� Leak �߻�.
				return DB_ERROR;
			}
 			if (sReturn == SQL_SUCCESS || sReturn == SQL_SUCCESS_WITH_INFO)
			{	
				::SQLGetData(pConn->hStmt, 1, SQL_C_LONG,           &nUserNum,       0, &cbUserNum);
                ::SQLGetData(pConn->hStmt, 2, SQL_C_LONG,           &nUserType,      0, &cbUserType);
                ::SQLGetData(pConn->hStmt, 3, SQL_C_TYPE_TIMESTAMP, &sPremiumDate,   0, &cbPremiumDate);
                ::SQLGetData(pConn->hStmt, 4, SQL_C_LONG,           &nChaRemain,     0, &cbChaRemain);
                ::SQLGetData(pConn->hStmt, 5, SQL_C_LONG,           &nChaTestRemain, 0, &cbChaTestRemain);
				::SQLGetData(pConn->hStmt, 6, SQL_C_TYPE_TIMESTAMP, &sChatBlockDate, 0, &cbChatBlockDate);

                pMsg->nUserNum  = nUserNum;
                pMsg->nUserType = nUserType;
				pMsg->uChaRemain     = (USHORT) nChaRemain;
                pMsg->uChaTestRemain = (USHORT) nChaTestRemain;

				VerifyTimeValid( "COdbcManager::TerraGetUserInfo", "sPremiumDate", sPremiumDate );
				VerifyTimeValid( "COdbcManager::TerraGetUserInfo", "sChatBlockDate", sChatBlockDate );

                CTime cTemp(sPremiumDate.year, sPremiumDate.month,  sPremiumDate.day, 
                            sPremiumDate.hour, sPremiumDate.minute, sPremiumDate.second);
                pMsg->tPremiumTime   = cTemp.GetTime();

				CTime cTemp2(sChatBlockDate.year, sChatBlockDate.month,  sChatBlockDate.day,
                             sChatBlockDate.hour, sChatBlockDate.minute, sChatBlockDate.second);
				pMsg->tChatBlockTime = cTemp2.GetTime();
			}
			else
			{
				break;
			}
        }
#endif
		//strTemp.freeze( false );	// Note : std::strstream�� freeze. �� �ϸ� Leak �߻�.
	}
	m_pUserDB->FreeConnection(pConn);

	// �ذ��� �߰�
	// �ذ��� ���� ���� ���θ� üũ�ϱ� ���ؼ�
	sReturn = 0;
	pConn = m_pGameDB->GetConnection(); 
	if (!pConn)	return DB_ERROR;

	SQLINTEGER nExtremeM = 0; SQLLEN cbExtremeM = SQL_NTS;
	SQLINTEGER nExtremeW = 0; SQLLEN cbExtremeW = SQL_NTS;

	// �ذ��� �������� ���� üũ 
	//std::strstream strTemp1;
	//strTemp1 << "Exec sp_Extreme ";
	//strTemp1 << nUserNum;
	//strTemp1 << std::ends;

	_snprintf( szTemp, 256, "Exec sp_Extreme %d", nUserNum );

	sReturn = ::SQLExecDirect(pConn->hStmt,
							(SQLCHAR*)szTemp, 
							SQL_NTS);

	if ((sReturn != SQL_SUCCESS) && (sReturn != SQL_SUCCESS_WITH_INFO)) 
	{		
		Print(szTemp);		
		Print(GetErrorString(pConn->hStmt));
		m_pGameDB->FreeConnection(pConn);

		//strTemp1.freeze( false );	// Note : std::strstream�� freeze. �� �ϸ� Leak �߻�.
		return DB_ERROR;
	}

	while (true)
	{
		sReturn = ::SQLFetch(pConn->hStmt);
		if (sReturn == SQL_ERROR || sReturn == SQL_SUCCESS_WITH_INFO)
        {
			Print(szTemp);		
			Print(GetErrorString(pConn->hStmt));
            m_pGameDB->FreeConnection(pConn);

			//strTemp1.freeze( false );	// Note : std::strstream�� freeze. �� �ϸ� Leak �߻�.
            return DB_ERROR;
		}

		if (sReturn == SQL_SUCCESS || sReturn == SQL_SUCCESS_WITH_INFO)
		{
			// Bind data
			::SQLGetData( pConn->hStmt, 1, SQL_C_LONG, &nExtremeM, 0, &cbExtremeM );
			::SQLGetData( pConn->hStmt, 2, SQL_C_LONG, &nExtremeW, 0, &cbExtremeW );
			pMsg->nExtremeM = nExtremeM;
			pMsg->nExtremeW = nExtremeW;
		}
		else
		{
			break;
		}
		Sleep( 0 );
	}

	//strTemp1.freeze( false );	// Note : std::strstream�� freeze. �� �ϸ� Leak �߻�.

	m_pGameDB->FreeConnection(pConn);
/*	
	// ���������� �н����� �Է��� ���ؼ� �ڵ带 �߰��Ѵ�.
	sReturn = 0;
	pConn = m_pUserDB->GetConnection();
	if (!pConn) return DB_ERROR;

	SQLINTEGER nCheckFlag = 0; SQLLEN cbCheckFlag = SQL_NTS;

	// User�� �н����� �Է� ���� �Ǵ�
	//std::strstream strTemp1;
	//strTemp1 << "SELECT CheckFlag FROM ";
	//strTemp1 << "TerraUserInfo WHERE TLoginName='" << szTLoginName << "'";
	//strTemp1 << std::ends;

	_snprintf( szTemp, 256, "SELECT CheckFlag FROM "
							"TerraUserInfo WHERE TLoginName='%s'",
							szTLoginName );

	sReturn = ::SQLExecDirect( pConn->hStmt, ( SQLCHAR*)szTemp, SQL_NTS );

	if( (sReturn != SQL_SUCCESS ) && (sReturn != SQL_SUCCESS_WITH_INFO ))
	{
		Print(szTemp);
		Print(GetErrorString(pConn->hStmt));
		m_pUserDB->FreeConnection( false );

		//strTemp1.freeze( false );	// Note : std::strstream�� freeze. �� �ϸ� Leak �߻�.
		return DB_ERROR;
	}

	while( true )
	{
		sReturn = ::SQLFetch( pConn->hStmt );
		if( sReturn == SQL_ERROR || sReturn == SQL_SUCCESS_WITH_INFO )
		{
			Print(szTemp);		
			Print(GetErrorString(pConn->hStmt));
            m_pUserDB->FreeConnection(pConn);

			//strTemp1.freeze( false );	// Note : std::strstream�� freeze. �� �ϸ� Leak �߻�.
            return DB_ERROR;
		}
		if( sReturn == SQL_SUCCESS || sReturn == SQL_SUCCESS_WITH_INFO )
		{
			::SQLGetData( pConn->hStmt, 1, SQL_C_LONG, &nCheckFlag, 0, &cbCheckFlag );

			pMsg->nCheckFlag = nCheckFlag;
		}
		else
		{
			break;
		}
		Sleep( 0 );
	}

	//strTemp1.freeze( false );	// Note : std::strstream�� freeze. �� �ϸ� Leak �߻�.

	m_pUserDB->FreeConnection(pConn);
*/
    return DB_OK;
}

/**
* Excite ����� ������ �����´�.�Ϻ�.
* \param szUserID UserID varchar(20)
* \param pMsg
* \return 
*/
int COdbcManager::ExciteGetUserInfo(
		const TCHAR* szUserID,
		EXCITE_NET_LOGIN_FEEDBACK_DATA2* pMsg )
{
	SQLRETURN sReturn = 0;
	ODBC_STMT* pConn = m_pUserDB->GetConnection();
	if (!pConn)	return DB_ERROR;


    SQLINTEGER nUserNum  = 0; SQLLEN cbUserNum   = SQL_NTS;
    SQLINTEGER nUserType = 0; SQLLEN cbUserType   = SQL_NTS;
    SQLINTEGER nChaRemain = 0; SQLLEN cbChaRemain = SQL_NTS;
    SQLINTEGER nChaTestRemain = 0; SQLLEN cbChaTestRemain = SQL_NTS;
    
    TIMESTAMP_STRUCT sPremiumDate;   SQLLEN cbPremiumDate   = SQL_NTS;
	TIMESTAMP_STRUCT sChatBlockDate; SQLLEN cbChatBlockDate = SQL_NTS;
    
 //   std::strstream strTemp;
	//strTemp << "SELECT UserNum, UserType, PremiumDate, ChaRemain, ChaTestRemain, ChatBlockDate ";
	//strTemp << "FROM ExciteUserInfo WHERE UserID='" << szUserID << "'";
	//strTemp << std::ends;

	TCHAR szTemp[256] = {0};
	_snprintf( szTemp, 256, "SELECT UserNum, UserType, PremiumDate, ChaRemain, ChaTestRemain, ChatBlockDate "
							"FROM ExciteUserInfo WHERE UserID='%s'",
							szUserID );

    sReturn = ::SQLExecDirect(pConn->hStmt, 
							  (SQLCHAR*)szTemp, 
							  SQL_NTS);

	if ((sReturn != SQL_SUCCESS) && (sReturn != SQL_SUCCESS_WITH_INFO)) 
	{
        Print(szTemp);
		Print(GetErrorString(pConn->hStmt));
		m_pUserDB->FreeConnection(pConn);	

		//strTemp.freeze( false );	// Note : std::strstream�� freeze. �� �ϸ� Leak �߻�.

		return DB_ERROR;
	}
	else

	{
		while(true)

		{
            sReturn = ::SQLFetch(pConn->hStmt);
			if (sReturn == SQL_ERROR || sReturn == SQL_SUCCESS_WITH_INFO)
			{
                Print(szTemp);
		        Print(GetErrorString(pConn->hStmt));
				m_pUserDB->FreeConnection(pConn);

				//strTemp.freeze( false );	// Note : std::strstream�� freeze. �� �ϸ� Leak �߻�.
				return DB_ERROR;
			}
 			if (sReturn == SQL_SUCCESS || sReturn == SQL_SUCCESS_WITH_INFO)
			{	
				::SQLGetData(pConn->hStmt, 1, SQL_C_LONG,           &nUserNum,       0, &cbUserNum);
                ::SQLGetData(pConn->hStmt, 2, SQL_C_LONG,           &nUserType,      0, &cbUserType);
                ::SQLGetData(pConn->hStmt, 3, SQL_C_TYPE_TIMESTAMP, &sPremiumDate,   0, &cbPremiumDate);
                ::SQLGetData(pConn->hStmt, 4, SQL_C_LONG,           &nChaRemain,     0, &cbChaRemain);
                ::SQLGetData(pConn->hStmt, 5, SQL_C_LONG,           &nChaTestRemain, 0, &cbChaTestRemain);
				::SQLGetData(pConn->hStmt, 6, SQL_C_TYPE_TIMESTAMP, &sChatBlockDate, 0, &cbChatBlockDate);

                pMsg->nUserNum  = nUserNum;
                pMsg->nUserType = nUserType;
				pMsg->uChaRemain     = (USHORT) nChaRemain;
                pMsg->uChaTestRemain = (USHORT) nChaTestRemain;

				VerifyTimeValid( "COdbcManager::ExciteGetUserInfo", "sPremiumDate", sPremiumDate );
				VerifyTimeValid( "COdbcManager::ExciteGetUserInfo", "sChatBlockDate", sChatBlockDate );
 
                CTime cTemp(sPremiumDate.year, sPremiumDate.month,  sPremiumDate.day, 
                            sPremiumDate.hour, sPremiumDate.minute, sPremiumDate.second);
                pMsg->tPremiumTime   = cTemp.GetTime();
		
				CTime cTemp2(sChatBlockDate.year, sChatBlockDate.month,  sChatBlockDate.day,
                             sChatBlockDate.hour, sChatBlockDate.minute, sChatBlockDate.second);
				pMsg->tChatBlockTime = cTemp2.GetTime();
			}
			else
			{
				break;
			}
        }

		//strTemp.freeze( false );	// Note : std::strstream�� freeze. �� �ϸ� Leak �߻�.
	}
	m_pUserDB->FreeConnection(pConn);
	
	// �Ϻ� �н����� �Է��� ���ؼ� �ڵ带 �߰��Ѵ�.
	sReturn = 0;
	pConn = m_pUserDB->GetConnection();
	if (!pConn) return DB_ERROR;

	SQLINTEGER nCheckFlag = 0; SQLLEN cbCheckFlag = SQL_NTS;

	// User�� �н����� �Է� ���� �Ǵ�
	_snprintf( szTemp, 256, "SELECT CheckFlag FROM "
							"ExciteUserInfo WHERE UserID='%s'",
							szUserID );

	sReturn = ::SQLExecDirect( pConn->hStmt, ( SQLCHAR*)szTemp, SQL_NTS );

	if( (sReturn != SQL_SUCCESS ) && (sReturn != SQL_SUCCESS_WITH_INFO ))
	{
		Print(szTemp);
		Print(GetErrorString(pConn->hStmt));
		m_pUserDB->FreeConnection( false );

		return DB_ERROR;
	}

	while( true )
	{
		sReturn = ::SQLFetch( pConn->hStmt );
		if( sReturn == SQL_ERROR || sReturn == SQL_SUCCESS_WITH_INFO )
		{
			Print(szTemp);		
			Print(GetErrorString(pConn->hStmt));
            m_pUserDB->FreeConnection(pConn);

            return DB_ERROR;
		}
		if( sReturn == SQL_SUCCESS || sReturn == SQL_SUCCESS_WITH_INFO )
		{
			::SQLGetData( pConn->hStmt, 1, SQL_C_LONG, &nCheckFlag, 0, &cbCheckFlag );

			pMsg->nCheckFlag = nCheckFlag;
		}
		else
		{
			break;
		}
		Sleep( 0 );
	}	

	m_pUserDB->FreeConnection(pConn);

    return DB_OK;
}

/**
* Japan(Gonzo) ����� ������ �����´�.
* \param szUserID UserID varchar(16)
* \param pMsg
* \return 
*/
int COdbcManager::JapanGetUserInfo( const TCHAR* szUserID, JAPAN_NET_LOGIN_FEEDBACK_DATA2* pMsg )
{
	SQLRETURN sReturn = 0;
	ODBC_STMT* pConn = m_pUserDB->GetConnection();
	if (!pConn)	return DB_ERROR;


    SQLINTEGER nUserNum  = 0; SQLLEN cbUserNum   = SQL_NTS;
    SQLINTEGER nUserType = 0; SQLLEN cbUserType   = SQL_NTS;
    SQLINTEGER nChaRemain = 0; SQLLEN cbChaRemain = SQL_NTS;
    SQLINTEGER nChaTestRemain = 0; SQLLEN cbChaTestRemain = SQL_NTS;
    
    TIMESTAMP_STRUCT sPremiumDate;   SQLLEN cbPremiumDate   = SQL_NTS;
	TIMESTAMP_STRUCT sChatBlockDate; SQLLEN cbChatBlockDate = SQL_NTS; 

	TCHAR szTemp[256] = {0};
	_snprintf( szTemp, 256, "SELECT UserNum, UserType, PremiumDate, ChaRemain, ChaTestRemain, ChatBlockDate "
							"FROM JapanUserInfo WHERE UserID='%s'",
							szUserID );

    sReturn = ::SQLExecDirect(pConn->hStmt, 
							  (SQLCHAR*)szTemp, 
							  SQL_NTS);

	if ((sReturn != SQL_SUCCESS) && (sReturn != SQL_SUCCESS_WITH_INFO))
	{
        Print(szTemp);
		Print(GetErrorString(pConn->hStmt));
		m_pUserDB->FreeConnection(pConn);

		return DB_ERROR;
	}
	else

	{
		while(true)

		{
            sReturn = ::SQLFetch(pConn->hStmt);
			if (sReturn == SQL_ERROR || sReturn == SQL_SUCCESS_WITH_INFO)
			{
                Print(szTemp);
		        Print(GetErrorString(pConn->hStmt));
				m_pUserDB->FreeConnection(pConn);
				
				return DB_ERROR;
			}
 			if (sReturn == SQL_SUCCESS || sReturn == SQL_SUCCESS_WITH_INFO)
			{	
				::SQLGetData(pConn->hStmt, 1, SQL_C_LONG,           &nUserNum,       0, &cbUserNum);
                ::SQLGetData(pConn->hStmt, 2, SQL_C_LONG,           &nUserType,      0, &cbUserType);
                ::SQLGetData(pConn->hStmt, 3, SQL_C_TYPE_TIMESTAMP, &sPremiumDate,   0, &cbPremiumDate);
                ::SQLGetData(pConn->hStmt, 4, SQL_C_LONG,           &nChaRemain,     0, &cbChaRemain);
                ::SQLGetData(pConn->hStmt, 5, SQL_C_LONG,           &nChaTestRemain, 0, &cbChaTestRemain);
				::SQLGetData(pConn->hStmt, 6, SQL_C_TYPE_TIMESTAMP, &sChatBlockDate, 0, &cbChatBlockDate);

                pMsg->nUserNum  = nUserNum;
                pMsg->nUserType = nUserType;
				pMsg->uChaRemain     = (USHORT) nChaRemain;
                pMsg->uChaTestRemain = (USHORT) nChaTestRemain;

				VerifyTimeValid( "COdbcManager::JapanGetUserInfo", "sPremiumDate", sPremiumDate );
				VerifyTimeValid( "COdbcManager::JapanGetUserInfo", "sChatBlockDate", sChatBlockDate );
 
                CTime cTemp(sPremiumDate.year, sPremiumDate.month,  sPremiumDate.day, 
                            sPremiumDate.hour, sPremiumDate.minute, sPremiumDate.second);
                pMsg->tPremiumTime   = cTemp.GetTime();

				CTime cTemp2(sChatBlockDate.year, sChatBlockDate.month,  sChatBlockDate.day,
                             sChatBlockDate.hour, sChatBlockDate.minute, sChatBlockDate.second);
				pMsg->tChatBlockTime = cTemp2.GetTime();
			}
			else
			{
				break;
			}
        }

		//strTemp.freeze( false );	// Note : std::strstream�� freeze. �� �ϸ� Leak �߻�.
	}
	m_pUserDB->FreeConnection(pConn);

	// �ذ��� ���� ���� ���θ� üũ�ϱ� ���ؼ�
	sReturn = 0;
	pConn = m_pGameDB->GetConnection(); 
	if (!pConn)	return DB_ERROR;

	SQLINTEGER nExtremeM = 0; SQLLEN cbExtremeM = SQL_NTS;
	SQLINTEGER nExtremeW = 0; SQLLEN cbExtremeW = SQL_NTS;

	// �ذ��� �������� ���� üũ 
	_snprintf( szTemp, 256, "Exec sp_Extreme %d", nUserNum );

	sReturn = ::SQLExecDirect(pConn->hStmt,
							(SQLCHAR*)szTemp, 
							SQL_NTS);

	if ((sReturn != SQL_SUCCESS) && (sReturn != SQL_SUCCESS_WITH_INFO)) 
	{		
		Print(szTemp);		
		Print(GetErrorString(pConn->hStmt));
		m_pGameDB->FreeConnection(pConn);
		
		return DB_ERROR;
	}

	while (true)
	{
		sReturn = ::SQLFetch(pConn->hStmt);
		if (sReturn == SQL_ERROR || sReturn == SQL_SUCCESS_WITH_INFO)
        {
			Print(szTemp);
			Print(GetErrorString(pConn->hStmt));
            m_pGameDB->FreeConnection(pConn);

            return DB_ERROR;
		}

		if (sReturn == SQL_SUCCESS || sReturn == SQL_SUCCESS_WITH_INFO)
		{
			// Bind data
			::SQLGetData( pConn->hStmt, 1, SQL_C_LONG, &nExtremeM, 0, &cbExtremeM );
			::SQLGetData( pConn->hStmt, 2, SQL_C_LONG, &nExtremeW, 0, &cbExtremeW );
			pMsg->nExtremeM = nExtremeM;
			pMsg->nExtremeW = nExtremeW;
		}
		else
		{
			break;
		}
		Sleep( 0 );
	}

	m_pGameDB->FreeConnection(pConn);

    return DB_OK;
}

/**
* ����� ������ �����ͼ� Agent �� ����
*/
int COdbcManager::GsGetUserInfo(
	const TCHAR* szUserID,
	GS_NET_LOGIN_FEEDBACK_DATA2* pMsg )
{
	SQLRETURN	sReturn = 0;
	ODBC_STMT* pConn = m_pUserDB->GetConnection();
	if (!pConn)	return DB_ERROR;

    SQLINTEGER nUserNum       = 0; SQLLEN cbUserNum       = SQL_NTS;
    SQLINTEGER nUserType      = 0; SQLLEN cbUserType      = SQL_NTS;
    SQLINTEGER nChaRemain     = 0; SQLLEN cbChaRemain     = SQL_NTS;
    SQLINTEGER nChaTestRemain = 0; SQLLEN cbChaTestRemain = SQL_NTS;
    
    TIMESTAMP_STRUCT sPremiumDate;   SQLLEN cbPremiumDate   = SQL_NTS;
	TIMESTAMP_STRUCT sChatBlockDate; SQLLEN cbChatBlockDate = SQL_NTS;	

    
 //   std::strstream strTemp;
	//strTemp << "SELECT UserNum, UserType, PremiumDate, ChaRemain, ChaTestRemain, ChatBlockDate FROM UserInfo WHERE UserID='" << szUserID << "'";
	//strTemp << std::ends;

	TCHAR szTemp[256] = {0};
	_snprintf( szTemp, 256, "SELECT UserNum, UserType, PremiumDate, ChaRemain, "
		"ChaTestRemain, ChatBlockDate FROM GSUserInfo WHERE UserID='%s'",
		szUserID );

    sReturn = ::SQLExecDirect(pConn->hStmt, 
							  (SQLCHAR*)szTemp, 
							  SQL_NTS);

	if ((sReturn != SQL_SUCCESS) && (sReturn != SQL_SUCCESS_WITH_INFO)) 
	{
        Print(szTemp);
		Print(GetErrorString(pConn->hStmt));
		m_pUserDB->FreeConnection(pConn);

		//strTemp.freeze( false );	// Note : std::strstream�� freeze. �� �ϸ� Leak �߻�.

		return DB_ERROR;
	}
	else
	{
		while(true)
		{
            sReturn = ::SQLFetch(pConn->hStmt);
			if (sReturn == SQL_ERROR || sReturn == SQL_SUCCESS_WITH_INFO)
			{
                Print(szTemp);
		        Print(GetErrorString(pConn->hStmt));
				m_pUserDB->FreeConnection(pConn);

				//strTemp.freeze( false );	// Note : std::strstream�� freeze. �� �ϸ� Leak �߻�.
				return DB_ERROR;
			}
 			if (sReturn == SQL_SUCCESS || sReturn == SQL_SUCCESS_WITH_INFO)
			{	
				::SQLGetData(pConn->hStmt, 1, SQL_C_LONG,           &nUserNum,       0, &cbUserNum);
                ::SQLGetData(pConn->hStmt, 2, SQL_C_LONG,           &nUserType,      0, &cbUserType);
                ::SQLGetData(pConn->hStmt, 3, SQL_C_TYPE_TIMESTAMP, &sPremiumDate,   0, &cbPremiumDate);
                ::SQLGetData(pConn->hStmt, 4, SQL_C_LONG,           &nChaRemain,     0, &cbChaRemain);
                ::SQLGetData(pConn->hStmt, 5, SQL_C_LONG,           &nChaTestRemain, 0, &cbChaTestRemain);
				::SQLGetData(pConn->hStmt, 6, SQL_C_TYPE_TIMESTAMP, &sChatBlockDate, 0, &cbChatBlockDate);

                pMsg->nUserNum       = nUserNum;
                pMsg->nUserType      = nUserType;
				pMsg->uChaRemain     = (USHORT) nChaRemain;
                pMsg->uChaTestRemain = (USHORT) nChaTestRemain;

				VerifyTimeValid( "COdbcManager::GsGetUserInfo", "sPremiumDate", sPremiumDate );
				VerifyTimeValid( "COdbcManager::GsGetUserInfo", "sChatBlockDate", sChatBlockDate );

                CTime cTemp(sPremiumDate.year, sPremiumDate.month,  sPremiumDate.day, 
                            sPremiumDate.hour, sPremiumDate.minute, sPremiumDate.second);
                pMsg->tPremiumTime   = cTemp.GetTime();

				CTime cTemp2(sChatBlockDate.year, sChatBlockDate.month,  sChatBlockDate.day,
                             sChatBlockDate.hour, sChatBlockDate.minute, sChatBlockDate.second);
				pMsg->tChatBlockTime = cTemp2.GetTime();
			}
			else
			{
				break;
			}
        }
		//strTemp.freeze( false );	// Note : std::strstream�� freeze. �� �ϸ� Leak �߻�.
	}
	m_pUserDB->FreeConnection(pConn);

	// �ذ��� �߰�
	// �ذ��� ���� ���� ���θ� üũ�ϱ� ���ؼ�
	sReturn = 0;
	pConn = m_pGameDB->GetConnection(); 
	if (!pConn)	return DB_ERROR;

	SQLINTEGER nExtremeM = 0; SQLLEN cbExtremeM = SQL_NTS;
	SQLINTEGER nExtremeW = 0; SQLLEN cbExtremeW = SQL_NTS;

	// �ذ��� �������� ���� üũ 
	//std::strstream strTemp1;
	//strTemp1 << "Exec sp_Extreme ";
	//strTemp1 << nUserNum;
	//strTemp1 << std::ends;

	_snprintf( szTemp, 256, "Exec sp_Extreme %d", nUserNum );

	sReturn = ::SQLExecDirect(pConn->hStmt,
							(SQLCHAR*)szTemp, 
							SQL_NTS);

	if ((sReturn != SQL_SUCCESS) && (sReturn != SQL_SUCCESS_WITH_INFO)) 
	{		
		Print(szTemp);		
		Print(GetErrorString(pConn->hStmt));
		m_pGameDB->FreeConnection(pConn);

		//strTemp1.freeze( false );	// Note : std::strstream�� freeze. �� �ϸ� Leak �߻�.
		return DB_ERROR;
	}

	while (true)
	{
		sReturn = ::SQLFetch(pConn->hStmt);
		if (sReturn == SQL_ERROR || sReturn == SQL_SUCCESS_WITH_INFO)
        {
			Print(szTemp);		
			Print(GetErrorString(pConn->hStmt));
            m_pGameDB->FreeConnection(pConn);

			//strTemp1.freeze( false );	// Note : std::strstream�� freeze. �� �ϸ� Leak �߻�.
            return DB_ERROR;
		}

		if (sReturn == SQL_SUCCESS || sReturn == SQL_SUCCESS_WITH_INFO)
		{
			// Bind data
			::SQLGetData( pConn->hStmt, 1, SQL_C_LONG, &nExtremeM, 0, &cbExtremeM );
			::SQLGetData( pConn->hStmt, 2, SQL_C_LONG, &nExtremeW, 0, &cbExtremeW );
			pMsg->nExtremeM = nExtremeM;
			pMsg->nExtremeW = nExtremeW;
		}
		else
		{
			break;
		}
		Sleep( 0 );
	}

	//strTemp1.freeze( false );	// Note : std::strstream�� freeze. �� �ϸ� Leak �߻�.

	m_pGameDB->FreeConnection(pConn);

    return DB_OK;
}

/**
* �±�:�ش� ������� ���� �����÷��� �ð�(��)�� �����´�.
* \param nUserNum 
* \return 
*/
WORD COdbcManager::ThaiGetTodayPlayTime( int nUserNum )
{
	//std::strstream strTemp;
	//strTemp << "{call Thai_GetGameTime(";
	//strTemp << nUserNum << ", ?)}";
	//strTemp << std::ends;

	TCHAR szTemp[128] = {0};
	_snprintf( szTemp, 128, "{call Thai_GetGameTime(%d,?)}", nUserNum );

	int nReturn = m_pUserDB->ExecuteSpInt(szTemp);
	//strTemp.freeze( false );	// Note : std::strstream�� freeze. �� �ϸ� Leak �߻�.
	
	if (nReturn == DB_ERROR)
	{
		return 0;
	}
	else
	{
		return (WORD) nReturn;
	}
}
