#pragma once
#include "UFRebirthDatabaseScope.h"

namespace UFAccountReward
{
    // Use the same session application lock as native saves and paid rebirth.
    // Missing optional schema/row means the pre-feature generation, zero.
    // Ownership/schema/read errors must never turn into a zero-generation save.
    inline bool ReadGeneration(UFRebirth::DatabaseScope& scope,DWORD user,DWORD character,DWORD& generation)
    {
        if (!scope.Valid() || !user || user>2147483647U || !character || character>2147483647U) return false;
        scope.Reset();
        ODBC_STMT* connection=scope.Connection();
        char query[1100]={0};
        _snprintf(query,sizeof(query)-1,
            "SET NOCOUNT ON; IF NOT EXISTS(SELECT 1 FROM dbo.ChaInfo WHERE ChaNum=%u AND UserNum=%u) "
            "RAISERROR('Account reward character ownership differs.',16,1); "
            "ELSE IF OBJECT_ID(N'dbo.UFAccountRewardCharacter',N'U') IS NULL SELECT CONVERT(bigint,0); "
            "ELSE EXEC(N'IF EXISTS(SELECT 1 FROM dbo.UFAccountRewardCharacter WHERE ChaNum=%u AND UserNum<>%u) "
            "RAISERROR(''Account reward generation ownership differs.'',16,1); "
            "ELSE SELECT CONVERT(bigint,ISNULL(MAX(Generation),0)) FROM dbo.UFAccountRewardCharacter "
            "WHERE ChaNum=%u AND UserNum=%u');",character,user,character,user,character,user);
        if (!SQL_SUCCEEDED(SQLExecDirect(connection->hStmt,(SQLCHAR*)query,SQL_NTS)) ||
            !SQL_SUCCEEDED(SQLFetch(connection->hStmt))) return false;
        SQLBIGINT value=-1;SQLLEN length=0;
        if (!SQL_SUCCEEDED(SQLGetData(connection->hStmt,1,SQL_C_SBIGINT,&value,sizeof(value),&length)) ||
            length==SQL_NULL_DATA || value<0 || value>2147483647LL) return false;
        generation=DWORD(value);scope.Reset();return true;
    }
}
