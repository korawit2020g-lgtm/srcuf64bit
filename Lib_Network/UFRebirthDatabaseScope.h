#pragma once
#include "s_COdbcSupervisor.h"

// Keep native multi-statement saves and paid rebirth on the same character
// mutually exclusive across patched processes. The outer connection owns only
// an application lock. Existing save helpers use their normal connections.
namespace UFRebirth
{
    class DatabaseScope
    {
        COdbcSupervisor* database;
        ODBC_STMT* connection;
        bool locked;
        char resource[80];
        DatabaseScope(const DatabaseScope&);
        DatabaseScope& operator=(const DatabaseScope&);
    public:
        DatabaseScope(COdbcSupervisor* value,DWORD character) : database(value),connection(NULL),locked(false)
        {

            _snprintf(resource,sizeof(resource)-1,"UFRebirth.Character.%u",character);
            resource[sizeof(resource)-1]=0;
            if (!database || !character) return;
            connection=database->GetConnection();
            if (!connection) return;
            char query[320]={0};
            _snprintf(query,sizeof(query)-1,
                "SET NOCOUNT ON; DECLARE @R int; EXEC @R=sys.sp_getapplock "
                "@Resource='%s',@LockMode='Exclusive',@LockOwner='Session',@LockTimeout=5000; SELECT @R;",resource);
            SQLRETURN result=SQLExecDirect(connection->hStmt,(SQLCHAR*)query,SQL_NTS);
            if (!SQL_SUCCEEDED(result) || !SQL_SUCCEEDED(SQLFetch(connection->hStmt))) return;
            SQLINTEGER code=-999;SQLLEN length=0;
            result=SQLGetData(connection->hStmt,1,SQL_C_LONG,&code,sizeof(code),&length);
            locked=SQL_SUCCEEDED(result) && length!=SQL_NULL_DATA && code>=0;
            Reset();
        }
        ~DatabaseScope()
        {
            if (connection)
            {
                Reset();
                if (locked)
                {
                    char query[200]={0};
                    _snprintf(query,sizeof(query)-1,
                        "EXEC sys.sp_releaseapplock @Resource='%s',@LockOwner='Session';",resource);
                    SQLExecDirect(connection->hStmt,(SQLCHAR*)query,SQL_NTS);
                }
                Reset();database->FreeConnection(connection);
            }

        }
        bool Valid() const { return locked; }
        ODBC_STMT* Connection() { return connection; }
        void Reset()
        {
            if (!connection) return;
            SQLFreeStmt(connection->hStmt,SQL_CLOSE);
            SQLFreeStmt(connection->hStmt,SQL_UNBIND);
            SQLFreeStmt(connection->hStmt,SQL_RESET_PARAMS);
        }
        bool ReadState(DWORD user,DWORD character,DWORD& round,DWORD& extraStats,DWORD& extraSkills)
        {
            if (!locked) return false;
            Reset();char query[800]={0};
            _snprintf(query,sizeof(query)-1,
                "SET NOCOUNT ON; IF OBJECT_ID(N'dbo.UFPaidRebirthState',N'U') IS NULL "
                "SELECT 0,0,CONVERT(bigint,0); ELSE EXEC(N'IF EXISTS(SELECT 1 FROM dbo.UFPaidRebirthState "
                "WHERE ChaNum=%u AND UserNum<>%u) RAISERROR(''Rebirth ownership differs.'',16,1); "
                "ELSE SELECT ISNULL(MAX(RoundNum),0),"
                "ISNULL(MAX(ExtraStats),0),ISNULL(MAX(ExtraSkills),0) FROM dbo.UFPaidRebirthState "
                "WHERE UserNum=%u AND ChaNum=%u');",character,user,user,character);
            if (!SQL_SUCCEEDED(SQLExecDirect(connection->hStmt,(SQLCHAR*)query,SQL_NTS)) ||
                !SQL_SUCCEEDED(SQLFetch(connection->hStmt))) return false;
            SQLBIGINT values[3]={0};
            for (int i=0;i<3;++i)
            {
                SQLLEN length=0;
                if (!SQL_SUCCEEDED(SQLGetData(connection->hStmt,i+1,SQL_C_SBIGINT,&values[i],sizeof(values[i]),&length)) ||
                    length==SQL_NULL_DATA || values[i]<0 || values[i]>4294967295LL) return false;
            }
            if (values[0]>20) return false;
            round=DWORD(values[0]);extraStats=DWORD(values[1]);extraSkills=DWORD(values[2]);
            Reset();return true;
        }
    };
}
