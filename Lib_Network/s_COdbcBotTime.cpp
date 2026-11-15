#include "stdafx.h"
#include "s_COdbcManager.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

int COdbcManager::BotAccountTime(int nMode, DWORD dwUser, DWORD dwSeconds, DWORD dwFreeLimit)
{
	// Bot balances belong to the account and are stored in the User DB.
	if (!m_pUserDB || !dwUser || !dwFreeLimit) return -1;
	TCHAR szSQL[256]={0};
	if (nMode == 3 || nMode == 4)
		_snprintf(szSQL,256,"{call dbo.sp_BotPremiumTime(%d,%u,%u,?)}",nMode-3,dwUser,dwSeconds);
	else if (nMode >= 0 && nMode <= 2)
		_snprintf(szSQL,256,"{call dbo.sp_BotAccountTime(%d,%u,%u,%u,?)}",nMode,dwUser,dwSeconds,dwFreeLimit);
	else return -1;
	const int nResult = m_pUserDB->ExecuteSpInt(szSQL);
	return nResult > 0 ? nResult - 1 : -1;
}
