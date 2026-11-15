#define _CRT_SECURE_NO_WARNINGS
#define _SILENCE_STDEXT_HASH_DEPRECATION_WARNINGS
#include <windows.h>
#include <sql.h>
#include <sqlext.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>
#include <strstream>

// The included methods are extracted verbatim (comments removed) from production.
// Only the database/serialized-data boundary is faked. No DB is contacted.
enum { DB_OK = 0, DB_ERROR = -1, CHAR_SZNAME = 64, CHAR_TEMPMONEY = 64, LOG_TEXT_CHARSAVE = 0 };
static unsigned checks = 0;
static void Check(bool condition, const char* message)
{
    ++checks;
    if (!condition) { std::fprintf(stderr, "FAIL %u: %s\n", checks, message); std::exit(1); }
}

struct Plan
{
    const char* fault;
    int ordinal, requested, freed, live, serializers, badSerializer;
    int serializerFault, delivered, rowChecks, moreChecks;
    bool extraResult;
    std::vector<int> kinds;
    Plan() : fault(""), ordinal(0), requested(0), freed(0), live(0), serializers(0),
        badSerializer(0), serializerFault(0), delivered(0), rowChecks(0), moreChecks(0), extraResult(false) {}
} plan;
struct ODBC_STMT
{
    SQLHSTMT hStmt;
    int ordinal, kind, params, more, size;
    bool dataSent;
    ODBC_STMT() : hStmt((SQLHSTMT)this), ordinal(0), kind(0), params(0), more(0), size(0), dataSent(false) {}
};
static ODBC_STMT* Stmt(SQLHSTMT handle) { return (ODBC_STMT*)handle; }
static bool Fault(ODBC_STMT* statement, const char* name)
{ return statement->ordinal == plan.ordinal && std::strcmp(plan.fault, name) == 0; }
static void Kind(ODBC_STMT* statement, int kind)
{
    statement->kind = kind;
    plan.kinds[(size_t)statement->ordinal - 1] = kind;
}
static SQLRETURN FakeSQLExecDirect(SQLHSTMT handle, SQLCHAR* text, SQLINTEGER)
{
    ODBC_STMT* statement = Stmt(handle);
    Kind(statement, std::strstr((const char*)text, "UPDATE ChaInfo SET") ? 1 : 2);
    if (Fault(statement, "direct-error")) return SQL_ERROR;
    if (Fault(statement, "direct-info")) return SQL_SUCCESS_WITH_INFO;
    if (Fault(statement, "direct-empty")) return SQL_NO_DATA;
    return SQL_SUCCESS;
}
static SQLRETURN FakeSQLPrepare(SQLHSTMT handle, SQLCHAR*, SQLINTEGER)
{
    ODBC_STMT* statement = Stmt(handle);
    Kind(statement, 3);
    if (Fault(statement, "prepare-error")) return SQL_ERROR;
    if (Fault(statement, "prepare-invalid")) return SQL_INVALID_HANDLE;
    return Fault(statement, "prepare-info") ? SQL_SUCCESS_WITH_INFO : SQL_SUCCESS;
}
static SQLRETURN FakeSQLBindParameter(SQLHSTMT handle, SQLUSMALLINT, SQLSMALLINT,
    SQLSMALLINT, SQLSMALLINT, SQLULEN size, SQLSMALLINT, SQLPOINTER token, SQLLEN, SQLLEN* indicator)
{
    ODBC_STMT* statement = Stmt(handle);
    statement->size = (int)size;
    Check(token == (SQLPOINTER)2, "actual binary binding token");
    Check(indicator && *indicator == SQL_LEN_DATA_AT_EXEC((SQLLEN)size), "known binary length bound correctly");
    if (Fault(statement, "bind-error")) return SQL_ERROR;
    if (Fault(statement, "bind-invalid")) return SQL_INVALID_HANDLE;
    return Fault(statement, "bind-info") ? SQL_SUCCESS_WITH_INFO : SQL_SUCCESS;
}
static SQLRETURN FakeSQLExecute(SQLHSTMT handle)
{
    ODBC_STMT* statement = Stmt(handle);
    if (Fault(statement, "execute-error")) return SQL_ERROR;
    if (Fault(statement, "execute-invalid")) return SQL_INVALID_HANDLE;
    if (Fault(statement, "execute-info")) return SQL_SUCCESS_WITH_INFO;
    if (Fault(statement, "execute-empty")) return SQL_NO_DATA;
    if (Fault(statement, "execute-unstreamed")) return SQL_SUCCESS;
    return SQL_NEED_DATA;
}
static SQLRETURN FakeSQLParamData(SQLHSTMT handle, SQLPOINTER* token)
{
    ODBC_STMT* statement = Stmt(handle);
    ++statement->params;
    if (statement->params == 1)
    {
        if (Fault(statement, "param-error")) return SQL_ERROR;
        if (Fault(statement, "param-no-request")) return SQL_SUCCESS;
        *token = Fault(statement, "param-wrong-token") ? (SQLPOINTER)3 : (SQLPOINTER)2;
        return SQL_NEED_DATA;
    }
    if (Fault(statement, "param-repeat")) return SQL_NEED_DATA;
    if (Fault(statement, "param-final-error")) return SQL_ERROR;
    if (Fault(statement, "param-final-invalid")) return SQL_INVALID_HANDLE;
    if (Fault(statement, "param-final-info")) return SQL_SUCCESS_WITH_INFO;
    if (Fault(statement, "param-final-empty")) return SQL_NO_DATA;
    return SQL_SUCCESS;
}
static SQLRETURN FakeSQLPutData(SQLHSTMT handle, SQLPOINTER data, SQLLEN size)
{
    ODBC_STMT* statement = Stmt(handle);
    Check(data != NULL && size == statement->size, "complete serialized bytes delivered");
    ++plan.delivered;
    statement->dataSent = true;
    if (Fault(statement, "put-error")) return SQL_ERROR;
    if (Fault(statement, "put-invalid")) return SQL_INVALID_HANDLE;
    if (Fault(statement, "put-info")) return SQL_SUCCESS_WITH_INFO;
    return SQL_SUCCESS;
}
static SQLRETURN FakeSQLRowCount(SQLHSTMT handle, SQLLEN* rows)
{
    ODBC_STMT* statement = Stmt(handle);
    ++plan.rowChecks;
    *rows = Fault(statement, "row-zero") ? 0 : Fault(statement, "row-multi") ? 2 :
        Fault(statement, "row-unknown") ? -1 : 1;
    if (Fault(statement, "row-error")) return SQL_ERROR;
    return Fault(statement, "row-info") ? SQL_SUCCESS_WITH_INFO : SQL_SUCCESS;
}
static SQLRETURN FakeSQLMoreResults(SQLHSTMT handle)
{
    ODBC_STMT* statement = Stmt(handle);
    ++statement->more;
    ++plan.moreChecks;
    if (Fault(statement, "more-error")) return SQL_ERROR;
    if (Fault(statement, "more-info")) return SQL_SUCCESS_WITH_INFO;
    if (Fault(statement, "more-late-error")) return statement->more == 1 ? SQL_SUCCESS : SQL_ERROR;
    return plan.extraResult && statement->more == 1 ? SQL_SUCCESS : SQL_NO_DATA;
}
#undef SQLExecDirect
#undef SQLPrepare
#define SQLExecDirect FakeSQLExecDirect
#define SQLPrepare FakeSQLPrepare
#define SQLBindParameter FakeSQLBindParameter
#define SQLExecute FakeSQLExecute
#define SQLParamData FakeSQLParamData
#define SQLPutData FakeSQLPutData
#define SQLRowCount FakeSQLRowCount
#define SQLMoreResults FakeSQLMoreResults

class COdbcSupervisor
{
public:
    ODBC_STMT* GetConnection()
    {
        ++plan.requested;
        plan.kinds.push_back(0);
        if (plan.requested == plan.ordinal && std::strcmp(plan.fault, "connect") == 0) return NULL;
        ODBC_STMT* statement = new ODBC_STMT;
        statement->ordinal = plan.requested;
        ++plan.live;
        return statement;
    }
    void FreeConnection(ODBC_STMT* statement)
    { Check(statement != NULL, "release only acquired connection"); ++plan.freed; --plan.live; delete statement; }
    void Print(const char*) {}
    const char* GetErrorString(SQLHSTMT) { return "injected"; }
    int ExecuteSQLChecked(const TCHAR*, BOOL);
    int ExecuteSQL(const TCHAR* text) { return ExecuteSQLChecked(text, FALSE); }
    int WriteImage(const TCHAR*, int, BYTE*, int);
    int WriteImage(std::strstream&, int, BYTE*, int);
};
class CByteStream
{
public:
    int component;
    BYTE data[4];
    CByteStream() : component(0) { std::memset(data, 0x5a, sizeof(data)); }
    void ClearBuffer() { component = 0; }
    void GetBuffer(LPBYTE& buffer, DWORD& size)
    {
        buffer = component == plan.badSerializer && plan.serializerFault == 2 ? NULL : data;
        size = component == plan.badSerializer && plan.serializerFault == 3 ? 0 : (DWORD)sizeof(data);
    }
};
struct SCHARDATA2
{
    struct Stats { WORD wDex, wInt, wStr, wPow, wSpi, wSta; } m_sStats;
    struct Data { DWORD dwData; } m_sHP, m_sMP, m_sSP;
    struct Native { DWORD dwID; } m_sStartMapID, m_sSaveMapID, m_sLastCallMapID;
    struct Vector { float x,y,z; } m_vStartPos, m_vSavePos, m_vLastCallPos;
    struct Experience { LONGLONG lnNow; } m_sExperience;
    struct Combat { WORD wNow; } m_sCombatPoint;
    DWORD m_dwCharID, m_dwUserID, m_dwServerID, m_dwSkillPoint, m_dwStartGate;
    DWORD m_dwActivityPoint, m_dwPKScore, m_dwPKDeath, m_dwCWKill, m_dwCWDeath, m_dwPKResu, m_dwMMR;
    WORD m_wLevel, m_wSchool, m_wHair, m_wFace, m_wStatsPoint, m_wAP, m_wDP, m_wPA, m_wSA, m_wPK;
    WORD m_wColorName, m_wFeedStyle, m_wGachaPromisePoint;
    int m_nBright, m_nLiving;
    float m_fScaleRange;
    LONGLONG m_lnMoney, m_lnStorageMoney, m_lnReExp, m_llContributionPoint;
    char m_szNick[CHAR_SZNAME], m_szBadge[CHAR_SZNAME];
    BOOL m_bServerStorage, m_bEnableEquipmentLock, m_bEquipmentLockStatus;
    SCHARDATA2() { std::memset(this, 0, sizeof(*this)); m_dwUserID=7; m_dwCharID=9; m_wLevel=1; }
    DWORD GetUserID() const { return m_dwUserID; }
    BOOL Serialize(CByteStream& stream) const
    {
        stream.component = ++plan.serializers;
        return !(plan.serializers == plan.badSerializer && plan.serializerFault == 1);
    }
#define SERIALIZER(name) BOOL name(CByteStream& stream) const { return Serialize(stream); }
    SERIALIZER(GETEXPSKILLS_BYBUF) SERIALIZER(GETSKILL_QUICKSLOT) SERIALIZER(GETACTION_QUICKSLOT)
    SERIALIZER(GETPUTONITEMS_BYBUF) SERIALIZER(GETINVENTORYE_BYBUF) SERIALIZER(GETVTADDINVENTORYE_BYBUF)
    SERIALIZER(GETQUESTPLAY) SERIALIZER(GETITEMCOOLTIME_BYBUF) SERIALIZER(GETITEMFOOD_BYBUF)
    SERIALIZER(GETACTIVITY_BYBUF) SERIALIZER(GETCODEX_BYBUF) SERIALIZER(GETSTORAGE_BYBUF)
#undef SERIALIZER
};
struct CCfg { static CCfg* GetInstance() { static CCfg cfg; return &cfg; } int GetServerGroup() { return 0; } };
struct CConsoleMessage
{
    static CConsoleMessage* GetInstance() { static CConsoleMessage console; return &console; }
    void Write(int, const char*) {}
};
static void StringCchCopy(char* output, size_t size, const char* input) { strncpy_s(output,size,input,_TRUNCATE); }
class COdbcManager
{
public:
    COdbcSupervisor* m_pGameDB;
    explicit COdbcManager(COdbcSupervisor* database) : m_pGameDB(database) {}
    void Print(const char*) {}
    const char* GetErrorString(SQLHSTMT) { return "injected"; }
    int SaveCharacter(LPVOID);
    int SaveCharacterLegacy(LPVOID);
    int WriteUserInven(int,LONGLONG,DWORD,BYTE*,int);
};
#pragma warning(push)
#pragma warning(disable:4456) // Pre-existing legacy per-column szTemp shadowing.
#include "PlayerFullSaveUnderTest.inc"
#pragma warning(pop)

static void Reset(const char* fault="", int ordinal=0)
{ Check(plan.live == 0, "previous operation released all handles"); plan = Plan(); plan.fault=fault; plan.ordinal=ordinal; }
static void ExpectReleased()
{ Check(plan.live==0, "all acquired database connections released"); }
static void FullSaveCases()
{
    COdbcSupervisor database;
    COdbcManager manager(&database);
    SCHARDATA2 character;
    character.m_bServerStorage=TRUE;
    Reset();
    Check(manager.SaveCharacter(&character)==DB_OK, "complete full save accepted");
    const std::vector<int> kinds=plan.kinds;
    const int serializers=plan.serializers;
    const int statements=plan.requested;
    Check(plan.delivered==serializers, "each serialized component actually delivered");
    Check(plan.rowChecks==serializers+1, "scalar and each binary update prove one affected row");
    ExpectReleased();
    Reset(); plan.extraResult=true;
    Check(manager.SaveCharacter(&character)==DB_OK, "successful trailing procedure results drained");
    Check(plan.moreChecks==statements*2, "every result stream fully drained");
    ExpectReleased();
    const char* common[]={"connect","more-error","more-info","more-late-error"};
    const char* direct[]={"direct-error","direct-info","direct-empty"};
    const char* row[]={"row-zero","row-multi","row-unknown","row-error","row-info"};
    const char* blob[]={"prepare-error","prepare-invalid","bind-error","bind-invalid",
        "execute-error","execute-invalid","execute-info","execute-empty","execute-unstreamed",
        "param-error","param-no-request","param-wrong-token","param-repeat","param-final-error",
        "param-final-invalid","param-final-info","param-final-empty","put-error","put-invalid","put-info"};
    for(int ordinal=1;ordinal<=statements;++ordinal)
    {
        const int kind=kinds[(size_t)ordinal-1];
        for(size_t set=0;set<4;++set)
        {
            const char** faults=common;
            size_t count=sizeof(common)/sizeof(common[0]);
            if(set==1) { if(kind==3) continue; faults=direct; count=sizeof(direct)/sizeof(direct[0]); }
            if(set==2) { if(kind==2) continue; faults=row; count=sizeof(row)/sizeof(row[0]); }
            if(set==3) { if(kind!=3) continue; faults=blob; count=sizeof(blob)/sizeof(blob[0]); }
            for(size_t fault=0;fault<count;++fault)
            {
                Reset(faults[fault],ordinal);
                Check(manager.SaveCharacter(&character)==DB_ERROR, "any failed save component blocks full-save success");
                Check(plan.requested==ordinal, "save fails before issuing later statements");
                ExpectReleased();
            }
        }
    }
    for(int component=1;component<=serializers;++component) for(int failure=1;failure<=3;++failure)
    {
        Reset(); plan.badSerializer=component; plan.serializerFault=failure;
        Check(manager.SaveCharacter(&character)==DB_ERROR, "failed/null/empty required serialization blocks save");
        Check(plan.serializers==component, "serialization failure stops snapshot writes");
        ExpectReleased();
    }
    character.m_bServerStorage=FALSE;
    Reset();
    Check(manager.SaveCharacter(&character)==DB_OK, "optional unopened storage is not saved");
    Check(plan.serializers==serializers-1 && plan.requested==statements-2, "unopened storage issues no money/blob writes");
    Reset();
    Check(manager.SaveCharacter(NULL)==DB_ERROR && plan.requested==0, "null snapshot rejected");
    character.m_dwCharID=0;
    Check(manager.SaveCharacter(&character)==DB_ERROR && plan.requested==0, "zero character rejected");
    character.m_dwCharID=9; character.m_dwUserID=0;
    Check(manager.SaveCharacter(&character)==DB_ERROR && plan.requested==0, "zero account rejected");
    character.m_dwUserID=7; character.m_wLevel=0;
    Check(manager.SaveCharacter(&character)==DB_ERROR && plan.requested==0, "zero level rejected");
    character.m_wLevel=1; manager.m_pGameDB=NULL;
    Check(manager.SaveCharacter(&character)==DB_ERROR && plan.requested==0, "missing database rejected");
    manager.m_pGameDB=&database;
    // Negative proof: the original full-save body ignores a truthful blob failure.
    Reset("put-error",2);
    Check(manager.SaveCharacterLegacy(&character)==DB_OK, "legacy false success reproduced under same injected blob failure");
    Reset("put-error",2);
    Check(manager.SaveCharacter(&character)==DB_ERROR, "fixed actual saver closes reproduced false success");
    ExpectReleased();
}
static void BinaryOverloadCases()
{
    COdbcSupervisor database;
    BYTE data[4]={1,2,3,4};
    const char* faults[]={"connect","prepare-error","bind-error","execute-error","execute-info",
        "execute-empty","execute-unstreamed","param-error","param-no-request","param-wrong-token",
        "param-repeat","param-final-error","param-final-info","param-final-empty","put-error",
        "put-info","row-zero","row-multi","row-unknown","row-error","row-info","more-error","more-info","more-late-error"};
    for(int overload=0;overload<2;++overload)
    {
        std::strstream sql; sql<<"UPDATE ChaInfo SET ChaSkills=? WHERE ChaNum=9"<<std::ends;
        Reset();
        int result=overload ? database.WriteImage(sql,9,data,sizeof(data)) : database.WriteImage("UPDATE",9,data,sizeof(data));
        Check(result==DB_OK && plan.delivered==1 && plan.rowChecks==1, "actual image overload completes all checks");
        for(size_t fault=0;fault<sizeof(faults)/sizeof(faults[0]);++fault)
        {
            Reset(faults[fault],1);
            result=overload ? database.WriteImage(sql,9,data,sizeof(data)) : database.WriteImage("UPDATE",9,data,sizeof(data));
            Check(result==DB_ERROR, "actual image overload propagates each transport/completion error");
            ExpectReleased();
        }
        Reset("prepare-info",1);
        Check((overload ? database.WriteImage(sql,9,data,sizeof(data)) : database.WriteImage("UPDATE",9,data,sizeof(data)))==DB_OK, "non-write prepare info preserves existing handling");
        Reset("bind-info",1);
        Check((overload ? database.WriteImage(sql,9,data,sizeof(data)) : database.WriteImage("UPDATE",9,data,sizeof(data)))==DB_OK, "non-write bind info preserves existing handling");
        Reset();
        Check((overload ? database.WriteImage(sql,9,NULL,4) : database.WriteImage("UPDATE",9,NULL,4))==DB_ERROR, "null binary pointer rejected");
        Check((overload ? database.WriteImage(sql,9,data,0) : database.WriteImage("UPDATE",9,data,0))==DB_ERROR, "zero binary length rejected");
        Check((overload ? database.WriteImage(sql,9,data,-1) : database.WriteImage("UPDATE",9,data,-1))==DB_ERROR, "negative binary length rejected");
        Check(plan.requested==0, "invalid binary never accesses DB");
        sql.freeze(false);
    }
    Reset();
    Check(database.WriteImage((const TCHAR*)NULL,9,data,4)==DB_ERROR, "null SQL rejected");
    Check(database.WriteImage("",9,data,4)==DB_ERROR, "empty SQL rejected");
    Check(database.ExecuteSQLChecked(NULL,TRUE)==DB_ERROR, "strict scalar null SQL rejected");
    Check(database.ExecuteSQLChecked("",TRUE)==DB_ERROR, "strict scalar empty SQL rejected");
    Check(plan.requested==0, "invalid SQL never accesses DB");
    COdbcManager manager(&database);
    Check(manager.WriteUserInven(0,0,0,data,4)==DB_ERROR, "zero storage owner rejected");
    Check(manager.WriteUserInven(0,0,7,NULL,4)==DB_ERROR, "null storage bytes rejected");
    Check(manager.WriteUserInven(0,0,7,data,0)==DB_ERROR, "empty storage bytes rejected");
    Check(manager.WriteUserInven(0,0,7,data,-1)==DB_ERROR, "negative storage length rejected");
    manager.m_pGameDB=NULL;
    Check(manager.WriteUserInven(0,0,7,data,4)==DB_ERROR, "missing storage DB rejected");
    Check(plan.requested==0, "invalid storage never accesses DB");
}
int main()
{
    FullSaveCases();
    BinaryOverloadCases();
    ExpectReleased();
    std::printf("PlayerFullSave actual-method failure injection: %u checks PASS (%u-bit, VN=%d, TW=%d)\n",
        checks,(unsigned)(sizeof(void*)*8),
#if defined(VN_PARAM)
        1,
#else
        0,
#endif
#if defined(TW_PARAM)
        1
#else
        0
#endif
    );
    return 0;
}
