#include "stdafx.h"
#include "s_COdbcManager.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

/*register page, Juver, 2017/11/18 */ 
int COdbcManager::UserRegister( const TCHAR* szUser, const TCHAR* szPass, const TCHAR* szPass2, const TCHAR* szSA, const TCHAR* szMail, int nSvrGrp, int nSvrNum )
{
	CString strUser(szUser);
	strUser.Trim(_T(" "));
	strUser.Replace(_T("'"), _T("''"));

	CString strPass(szPass);
	strPass.Trim(_T(" "));
	strPass.Replace(_T("'"), _T("''"));

	CString strPass2(szPass2);
	strPass2.Trim(_T(" "));
	strPass2.Replace(_T("'"), _T("''"));

	CString strSA(szSA);
	strSA.Trim(_T(" "));
	strSA.Replace(_T("'"), _T("''"));

	CString strMail(szMail);
	strMail.Trim(_T(" "));
	strMail.Replace(_T("'"), _T("''"));

	TCHAR szTemp[1024] = {0};

	_snprintf( szTemp, 1024, "{call user_register('%s','%s','%s','%s','%s', %d, %d,?)}", 
		strUser.GetString(),
		strPass.GetString(),
		strPass2.GetString(),
		strSA.GetString(),
		strMail.GetString(),
		nSvrGrp,
		nSvrNum );

	int nReturn = m_pUserDB->ExecuteSpInt(szTemp);

	return nReturn;
}
//userpanel
int COdbcManager::UserChangePass(
	const TCHAR* szUsrID, 
	const TCHAR* szOPasswd, 
	const TCHAR* szPasswd, 
	const TCHAR* szPasswd2,
	const TCHAR* szCaptcha)
{
	CString strUserID = szUsrID;
	strUserID.Trim(_T(" "));
	strUserID.Replace(_T("'"), _T("''"));

	CString strOPasswd = szOPasswd;
	strOPasswd.Trim(_T(" "));
	strOPasswd.Replace(_T("'"), _T("''"));

	CString strPasswd = szPasswd;
	strPasswd.Trim(_T(" "));
	strPasswd.Replace(_T("'"), _T("''"));

	CString strPasswd2 = szPasswd2;
	strPasswd2.Trim(_T(" "));
	strPasswd2.Replace(_T("'"), _T("''"));

	CString strCaptcha = szCaptcha;
	strCaptcha.Trim(_T(" "));
	strCaptcha.Replace(_T("'"), _T("''"));

	TCHAR szTemp[512] = {0};

	_snprintf( szTemp, 512, "{call user_changepass('%s','%s','%s','%s',?)}", 
												strUserID.GetString(),
												strOPasswd.GetString(),
												strPasswd.GetString(),
												strPasswd2.GetString());

	int nReturn = m_pUserDB->ExecuteSpInt(szTemp);

	return nReturn;
}
int COdbcManager::UserChangePass2(
	const TCHAR* szUsrID, 
	const TCHAR* szOPasswd, 
	const TCHAR* szPasswd, 
	const TCHAR* szPasswd2,
	const TCHAR* szCaptcha)
{
	CString strUserID = szUsrID;
	strUserID.Trim(_T(" "));
	strUserID.Replace(_T("'"), _T("''"));

	CString strOPasswd = szOPasswd;
	strOPasswd.Trim(_T(" "));
	strOPasswd.Replace(_T("'"), _T("''"));

	CString strPasswd = szPasswd;
	strPasswd.Trim(_T(" "));
	strPasswd.Replace(_T("'"), _T("''"));

	CString strPasswd2 = szPasswd2;
	strPasswd2.Trim(_T(" "));
	strPasswd2.Replace(_T("'"), _T("''"));

	SQLRETURN sReturn = 0;
	ODBC_STMT* pConn = m_pUserDB->GetConnection();
	if ( !pConn ) return DB_ERROR;

	TCHAR szTemp[512] = {0};

	_snprintf( szTemp, 512,
		"SELECT UserNum, UserPoint FROM UserInfo WITH (NOLOCK) WHERE UserID='%s' AND UserPass='%s' AND UserPass2='%s'",
		strUserID.GetString(),
		strOPasswd.GetString(),
		strPasswd2.GetString() );

	sReturn = ::SQLExecDirect( pConn->hStmt, (SQLCHAR*) szTemp, SQL_NTS );
	if ( (sReturn != SQL_SUCCESS) && (sReturn != SQL_SUCCESS_WITH_INFO) )
	{
		Print( szTemp );
		Print( GetErrorString( pConn->hStmt ) );
		m_pUserDB->FreeConnection( pConn );
		return DB_ERROR;
	}

	SQLINTEGER nUserPoint = 0;
	SQLLEN cbUserPoint = SQL_NTS;

	sReturn = ::SQLFetch( pConn->hStmt );
	if ( sReturn == SQL_NO_DATA )
	{
		m_pUserDB->FreeConnection( pConn );
		return 0;
	}

	if ( sReturn == SQL_ERROR || sReturn == SQL_SUCCESS_WITH_INFO )
	{
		Print( szTemp );
		Print( GetErrorString( pConn->hStmt ) );
		m_pUserDB->FreeConnection( pConn );
		return DB_ERROR;
	}

	::SQLGetData( pConn->hStmt, 2, SQL_C_LONG, &nUserPoint, 0, &cbUserPoint );
	::SQLCloseCursor( pConn->hStmt );

	if ( nUserPoint < 50 )
	{
		m_pUserDB->FreeConnection( pConn );
		return 2;
	}

	_snprintf( szTemp, 512,
		"UPDATE UserInfo SET UserSA='%s', UserPoint = UserPoint - 50 WHERE UserID='%s' AND UserPass='%s' AND UserPass2='%s' AND UserPoint >= 50",
		strPasswd.GetString(),
		strUserID.GetString(),
		strOPasswd.GetString(),
		strPasswd2.GetString() );

	sReturn = ::SQLExecDirect( pConn->hStmt, (SQLCHAR*) szTemp, SQL_NTS );
	if ( (sReturn != SQL_SUCCESS) && (sReturn != SQL_SUCCESS_WITH_INFO) )
	{
		Print( szTemp );
		Print( GetErrorString( pConn->hStmt ) );
		m_pUserDB->FreeConnection( pConn );
		return DB_ERROR;
	}

	m_pUserDB->FreeConnection( pConn );
	return 1;
}
int COdbcManager::UserChangePin(
	const TCHAR* szUsrID, 
	const TCHAR* szOPasswd2, 
	const TCHAR* szPasswd, 
	const TCHAR* szPasswd2,
	const TCHAR* szCaptcha)
{
	CString strUserID = szUsrID;
	strUserID.Trim(_T(" "));
	strUserID.Replace(_T("'"), _T("''"));

	CString strOPasswd2 = szOPasswd2;
	strOPasswd2.Trim(_T(" "));
	strOPasswd2.Replace(_T("'"), _T("''"));

	CString strPasswd = szPasswd;
	strPasswd.Trim(_T(" "));
	strPasswd.Replace(_T("'"), _T("''"));

	CString strPasswd2 = szPasswd2;
	strPasswd2.Trim(_T(" "));
	strPasswd2.Replace(_T("'"), _T("''"));

	CString strCaptcha = szCaptcha;
	strCaptcha.Trim(_T(" "));
	strCaptcha.Replace(_T("'"), _T("''"));

	TCHAR szTemp[512] = {0};

	_snprintf( szTemp, 512, "{call user_changepin('%s','%s','%s','%s',?)}", 
												strUserID.GetString(),
												strOPasswd2.GetString(),
												strPasswd.GetString(),
												strPasswd2.GetString());

	int nReturn = m_pUserDB->ExecuteSpInt(szTemp);

	return nReturn;
}
int COdbcManager::UserChangeEmail(
	const TCHAR* szUsrID, 
	const TCHAR* szPasswd, 
	const TCHAR* szPasswd2,
	const TCHAR* szUsrEmail,
	const TCHAR* szCaptcha)
{
	CString strUserID = szUsrID;
	strUserID.Trim(_T(" "));
	strUserID.Replace(_T("'"), _T("''"));

	CString strPasswd = szPasswd;
	strPasswd.Trim(_T(" "));
	strPasswd.Replace(_T("'"), _T("''"));

	CString strPasswd2 = szPasswd2;
	strPasswd2.Trim(_T(" "));
	strPasswd2.Replace(_T("'"), _T("''"));

	CString strEmail = szUsrEmail;
	strEmail.Trim(_T(" "));
	strEmail.Replace(_T("'"), _T("''"));

	if ( strUserID.IsEmpty() || strPasswd.IsEmpty() || strPasswd2.IsEmpty() || strEmail.IsEmpty() )
		return 0;

	SQLRETURN sReturn = 0;
	ODBC_STMT* pConn = m_pUserDB->GetConnection();
	if ( !pConn ) return DB_ERROR;

	TCHAR szTemp[512] = {0};

	_snprintf( szTemp, 512,
		"SELECT UserNum FROM UserInfo WITH (NOLOCK) WHERE UserEmail='%s' AND UserID<>'%s'",
		strEmail.GetString(),
		strUserID.GetString() );

	sReturn = ::SQLExecDirect( pConn->hStmt, (SQLCHAR*) szTemp, SQL_NTS );
	if ( (sReturn != SQL_SUCCESS) && (sReturn != SQL_SUCCESS_WITH_INFO) )
	{
		Print( szTemp );
		Print( GetErrorString( pConn->hStmt ) );
		m_pUserDB->FreeConnection( pConn );
		return DB_ERROR;
	}

	sReturn = ::SQLFetch( pConn->hStmt );
	if ( sReturn != SQL_NO_DATA )
	{
		if ( sReturn == SQL_ERROR || sReturn == SQL_SUCCESS_WITH_INFO )
		{
			Print( szTemp );
			Print( GetErrorString( pConn->hStmt ) );
			m_pUserDB->FreeConnection( pConn );
			return DB_ERROR;
		}

		::SQLCloseCursor( pConn->hStmt );
		m_pUserDB->FreeConnection( pConn );
		return 3;
	}

	::SQLCloseCursor( pConn->hStmt );

	_snprintf( szTemp, 512,
		"SELECT UserNum FROM UserInfo WITH (NOLOCK) WHERE UserID='%s' AND UserPass='%s' AND UserPass2='%s'",
		strUserID.GetString(),
		strPasswd.GetString(),
		strPasswd2.GetString() );

	sReturn = ::SQLExecDirect( pConn->hStmt, (SQLCHAR*) szTemp, SQL_NTS );
	if ( (sReturn != SQL_SUCCESS) && (sReturn != SQL_SUCCESS_WITH_INFO) )
	{
		Print( szTemp );
		Print( GetErrorString( pConn->hStmt ) );
		m_pUserDB->FreeConnection( pConn );
		return DB_ERROR;
	}

	sReturn = ::SQLFetch( pConn->hStmt );
	if ( sReturn == SQL_NO_DATA )
	{
		m_pUserDB->FreeConnection( pConn );
		return 0;
	}

	if ( sReturn == SQL_ERROR || sReturn == SQL_SUCCESS_WITH_INFO )
	{
		Print( szTemp );
		Print( GetErrorString( pConn->hStmt ) );
		m_pUserDB->FreeConnection( pConn );
		return DB_ERROR;
	}

	::SQLCloseCursor( pConn->hStmt );

	_snprintf( szTemp, 512,
		"UPDATE UserInfo SET UserEmail='%s' WHERE UserID='%s' AND UserPass='%s' AND UserPass2='%s'",
		strEmail.GetString(),
		strUserID.GetString(),
		strPasswd.GetString(),
		strPasswd2.GetString() );

	sReturn = ::SQLExecDirect( pConn->hStmt, (SQLCHAR*) szTemp, SQL_NTS );
	if ( (sReturn != SQL_SUCCESS) && (sReturn != SQL_SUCCESS_WITH_INFO) )
	{
		Print( szTemp );
		Print( GetErrorString( pConn->hStmt ) );
		m_pUserDB->FreeConnection( pConn );
		return DB_ERROR;
	}

	m_pUserDB->FreeConnection( pConn );
	return 1;
}
int COdbcManager::UserTopUp(
	const TCHAR* szUsrID, 
	const TCHAR* szCode, 
	const TCHAR* szPin,
	const TCHAR* szCaptcha)
{
	CString strUserID = szUsrID;
	strUserID.Trim(_T(" "));
	strUserID.Replace(_T("'"), _T("''"));

	CString strCode = szCode;
	strCode.Trim(_T(" "));
	strCode.Replace(_T("'"), _T("''"));

	CString strPin = szPin;
	strPin.Trim(_T(" "));
	strPin.Replace(_T("'"), _T("''"));

	CString strCaptcha = szCaptcha;
	strCaptcha.Trim(_T(" "));
	strCaptcha.Replace(_T("'"), _T("''"));

	TCHAR szTemp[512] = {0};

	_snprintf( szTemp, 512, "{call user_topup('%s','%s','%s','%s',?)}", 
												strUserID.GetString(),
												strCode.GetString(),
												strPin.GetString(),
												strCaptcha.GetString());

	int nReturn = m_pUserDB->ExecuteSpInt(szTemp);

	return nReturn;
}
int COdbcManager::UserGameTimeCVT(
	const TCHAR* szUsrID, 
	const DWORD	dwGameTime,
	const TCHAR* szCaptcha)
{
	CString strUserID = szUsrID;
	strUserID.Trim(_T(" "));
	strUserID.Replace(_T("'"), _T("''"));

	CString strCaptcha = szCaptcha;
	strCaptcha.Trim(_T(" "));
	strCaptcha.Replace(_T("'"), _T("''"));


	TCHAR szTemp[512] = {0};

	_snprintf( szTemp, 512, "{call user_gametimecvt('%s',?)}", 
												strUserID.GetString());

	int nReturn = m_pUserDB->ExecuteSpInt(szTemp);

	return nReturn;
}
int COdbcManager::UserPremiumPointCVT(
	const TCHAR* szUsrID, 
	const TCHAR* szValue,
	const TCHAR* szCaptcha)
{
	CString strUserID = szUsrID;
	strUserID.Trim(_T(" "));
	strUserID.Replace(_T("'"), _T("''"));

	CString strCaptcha = szCaptcha;
	strCaptcha.Trim(_T(" "));
	strCaptcha.Replace(_T("'"), _T("''"));

	CString strValue = szValue;
	strValue.Trim(_T(" "));
	strValue.Replace(_T("'"), _T("''"));


	TCHAR szTemp[512] = {0};

	_snprintf( szTemp, 512, "{call user_premiumpointcvt('%s','%s',?)}", 
												strUserID.GetString(),strValue.GetString());

	int nReturn = m_pUserDB->ExecuteSpInt(szTemp);

	return nReturn;
}

int COdbcManager::UserResetPass(
	const TCHAR* szUsrID, 
	const TCHAR* szPasswd2,
	const TCHAR* szCaptcha)
{
	CString strUserID = szUsrID;
	strUserID.Trim(_T(" "));
	strUserID.Replace(_T("'"), _T("''"));

	CString strPass2 = szPasswd2;
	strPass2.Trim(_T(" "));
	strPass2.Replace(_T("'"), _T("''"));

	CString strCaptcha = szCaptcha;
	strCaptcha.Trim(_T(" "));
	strCaptcha.Replace(_T("'"), _T("''"));

	TCHAR szTemp[512] = {0};

	_snprintf( szTemp, 512, "{call user_resetpass('%s','%s',?)}", 
												strUserID.GetString(),
												strPass2.GetString());
	int nReturn = m_pUserDB->ExecuteSpInt(szTemp);

	return nReturn;
}

int COdbcManager::UserResetPass2(
	const TCHAR* szUsrID, 
	const TCHAR* szPasswd, 
	const TCHAR* szPasswd2,
	const TCHAR* szCaptcha)
{
	CString strUserID = szUsrID;
	strUserID.Trim(_T(" "));
	strUserID.Replace(_T("'"), _T("''"));

	
	CString strPass = szPasswd;
	strPass.Trim(_T(" "));
	strPass.Replace(_T("'"), _T("''"));

	CString strPass2 = szPasswd2;
	strPass2.Trim(_T(" "));
	strPass2.Replace(_T("'"), _T("''"));

	CString strCaptcha = szCaptcha;
	strCaptcha.Trim(_T(" "));
	strCaptcha.Replace(_T("'"), _T("''"));

	TCHAR szTemp[512] = {0};

	_snprintf( szTemp, 512, "{call user_resetpass2('%s','%s','%s',?)}", 
												strUserID.GetString(),
												strPass.GetString(),
												strPass2.GetString());
	int nReturn = m_pUserDB->ExecuteSpInt(szTemp);

	return nReturn;
}

int COdbcManager::UserResetPin(
	const TCHAR* szUsrID, 
	const TCHAR* szUsrEmail,
	const TCHAR* szPasswd, 
	const TCHAR* szPasswd2,
	const TCHAR* szCaptcha)
{
	CString strUserID = szUsrID;
	strUserID.Trim(_T(" "));
	strUserID.Replace(_T("'"), _T("''"));

	CString strEmail = szUsrEmail;
	strEmail.Trim(_T(" "));
	strEmail.Replace(_T("'"), _T("''"));
	
	CString strPass = szPasswd;
	strPass.Trim(_T(" "));
	strPass.Replace(_T("'"), _T("''"));

	CString strPass2 = szPasswd2;
	strPass2.Trim(_T(" "));
	strPass2.Replace(_T("'"), _T("''"));

	CString strCaptcha = szCaptcha;
	strCaptcha.Trim(_T(" "));
	strCaptcha.Replace(_T("'"), _T("''"));

	TCHAR szTemp[512] = {0};

	_snprintf( szTemp, 512, "{call user_resetpin('%s','%s','%s','%s',?)}", 
												strUserID.GetString(),
												strEmail.GetString(),
												strPass.GetString(),
												strPass2.GetString());
	int nReturn = m_pUserDB->ExecuteSpInt(szTemp);

	return nReturn;
}