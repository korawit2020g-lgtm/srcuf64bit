#define _CRT_SECURE_NO_WARNINGS
#include <windows.h>
#include <sql.h>
#include <sqlext.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <string>
const int RANLIFE_LEASE_TOKEN_LENGTH=37;
#ifdef _WIN64
typedef SQLLEN RANLIFE_SQLLEN;
#else
typedef SQLINTEGER RANLIFE_SQLLEN;
#endif
#include "StarterPotionLeaseValidator.inc"
static unsigned long checks=0;
#define CHECK(value) do{++checks;if(!(value)){printf("FAIL line%d: %s\n",__LINE__,#value);exit(1);}}while(0)
struct Mock
{
    int failure,prepare,bind,execute,fetch,get,code;
    bool nullValue,shortValue;std::string query,token;
    Mock():failure(0),prepare(0),bind(0),execute(0),fetch(0),get(0),code(1),nullValue(false),shortValue(false){}
}mock;
static SQLRETURN TestSQLPrepare(SQLHSTMT,SQLCHAR* query,SQLINTEGER length)
{
    ++mock.prepare;CHECK(length==SQL_NTS);mock.query=(const char*)query;
    return mock.failure==1?SQL_ERROR:SQL_SUCCESS;
}
static SQLRETURN TestSQLBindParameter(SQLHSTMT,SQLUSMALLINT number,SQLSMALLINT direction,
    SQLSMALLINT ctype,SQLSMALLINT sqltype,SQLULEN size,SQLSMALLINT digits,
    SQLPOINTER value,SQLLEN bytes,SQLLEN* indicator)
{
    ++mock.bind;CHECK(number==1&&direction==SQL_PARAM_INPUT&&ctype==SQL_C_CHAR&&sqltype==SQL_VARCHAR);
    CHECK(size==36&&digits==0&&bytes==37&&indicator&&*indicator==SQL_NTS);
    mock.token=(const char*)value;return mock.failure==2?SQL_ERROR:SQL_SUCCESS;
}
static SQLRETURN TestSQLExecute(SQLHSTMT)
{++mock.execute;return mock.failure==3?SQL_ERROR:SQL_SUCCESS;}
static SQLRETURN TestSQLFetch(SQLHSTMT)
{++mock.fetch;return mock.failure==4?SQL_NO_DATA:SQL_SUCCESS;}
static SQLRETURN TestSQLGetData(SQLHSTMT,SQLUSMALLINT column,SQLSMALLINT type,
    SQLPOINTER output,SQLLEN size,SQLLEN* indicator)
{
    ++mock.get;CHECK(column==1&&type==SQL_C_LONG&&size==SQLLEN(sizeof(SQLINTEGER)));
    if(mock.failure==5)return SQL_ERROR;
    *(SQLINTEGER*)output=mock.code;
    *indicator=mock.nullValue?SQL_NULL_DATA:mock.shortValue?3:SQLLEN(sizeof(SQLINTEGER));
    return SQL_SUCCESS;
}
#ifdef SQLPrepare
#undef SQLPrepare
#endif
#define SQLPrepare TestSQLPrepare
#define SQLBindParameter TestSQLBindParameter
#define SQLExecute TestSQLExecute
#define SQLFetch TestSQLFetch
#define SQLGetData TestSQLGetData
struct ODBC_STMT{SQLHSTMT hStmt;ODBC_STMT():hStmt((SQLHSTMT)1){}};
struct Pool
{
    int acquired,freed;bool available;ODBC_STMT statement;
    Pool():acquired(0),freed(0),available(true){}
    ODBC_STMT* GetConnection(){++acquired;return available?&statement:NULL;}
    void FreeConnection(ODBC_STMT* value){CHECK(value==&statement);++freed;}
};
struct COdbcManager
{
    Pool* m_pGameDB;
    explicit COdbcManager(Pool& pool):m_pGameDB(&pool){}
    bool ClaimRanLifeStarterPotion(DWORD,DWORD,DWORD,DWORD,const char*,int&);
    bool FinishRanLifeStarterPotion(DWORD,DWORD,DWORD,DWORD,const char*,int&);
};
#include "../Lib_Network/RanLifeStarterPotionDb.inl"
static const char* token="12345678-1234-abcd-9876-1234567890AB";
static void TestResultsAndQueries()
{
    for(int finish=0;finish<2;++finish)
    for(int code=-2;code<=4;++code)
    {
        mock=Mock();mock.code=code;Pool pool;COdbcManager db(pool);int result=99;
        const bool ok=finish?db.FinishRanLifeStarterPotion(20050,20050,0,0,token,result):
            db.ClaimRanLifeStarterPotion(20050,20050,0,0,token,result);
        const bool expected=finish?code==1:(code>=0&&code<=2);
        CHECK(ok==expected&&result==(expected?code:-1));
        CHECK(pool.acquired==1&&pool.freed==1);
        CHECK(mock.prepare==1&&mock.bind==1&&mock.execute==1&&mock.fetch==1&&mock.get==1);
        CHECK(mock.token==token&&mock.query.find(token)==std::string::npos);
        CHECK(mock.query.find(finish?"dbo.sp_FinishRanLifeStarterPotion":"dbo.sp_ClaimRanLifeStarterPotion")!=std::string::npos);
        CHECK(mock.query.find("CONVERT(uniqueidentifier,?)")!=std::string::npos);
        CHECK(mock.query.find("@UserNum=20050,@ChaNum=20050,@FieldServerID=0,@Channel=0")!=std::string::npos);
        CHECK(mock.query.find("@Result=@Result OUTPUT; SELECT @Result;")!=std::string::npos);
    }
}
static void TestInvalidAndFailure()
{
    const DWORD ids[]={0,1,19999,20000,20024,20025,20049,20500,0x7fffffffUL,0xffffffffUL};
    for(unsigned i=0;i<sizeof(ids)/sizeof(ids[0]);++i)
    {
        mock=Mock();Pool pool;COdbcManager db(pool);int result=99;
        CHECK(!db.ClaimRanLifeStarterPotion(ids[i],ids[i],0,0,token,result));
        CHECK(result==-1&&pool.acquired==0&&mock.prepare==0);
        CHECK(!db.FinishRanLifeStarterPotion(ids[i],ids[i],0,0,token,result));
    }
    const char* invalid[]={NULL,"","1234","00000000-0000-0000-0000-000000000000",
        "12345678_1234-abcd-9876-1234567890AB","12345678-1234-abcd-9876-1234567890A'",
        "12345678-1234-abcd-9876-1234567890ABX","12345678-1234-abcd-9876-1234567890AZ"};
    for(unsigned i=0;i<sizeof(invalid)/sizeof(invalid[0]);++i)
    {
        mock=Mock();Pool pool;COdbcManager db(pool);int result=99;
        CHECK(!db.ClaimRanLifeStarterPotion(20050,20050,0,0,invalid[i],result));
        CHECK(result==-1&&pool.acquired==0&&mock.bind==0);
    }
    for(int finish=0;finish<2;++finish)
    for(int failure=1;failure<=7;++failure)
    {
        mock=Mock();mock.failure=failure;mock.nullValue=failure==6;mock.shortValue=failure==7;
        Pool pool;COdbcManager db(pool);int result=99;
        CHECK(!(finish?db.FinishRanLifeStarterPotion(20499,20499,1,1,token,result):
            db.ClaimRanLifeStarterPotion(20499,20499,1,1,token,result)));
        CHECK(result==-1&&pool.acquired==1&&pool.freed==1);
    }
    mock=Mock();Pool pool;COdbcManager db(pool);int result=99;
    CHECK(!db.ClaimRanLifeStarterPotion(20050,20051,0,0,token,result));
    CHECK(!db.ClaimRanLifeStarterPotion(20050,20050,0x80000000UL,0,token,result));
    CHECK(!db.ClaimRanLifeStarterPotion(20050,20050,0,0xffffffffUL,token,result));
    CHECK(pool.acquired==0&&mock.prepare==0);
    pool.available=false;
    CHECK(!db.ClaimRanLifeStarterPotion(20050,20050,0,0,token,result));
    CHECK(result==-1&&pool.acquired==1&&pool.freed==0);
    db.m_pGameDB=NULL;
    CHECK(!db.FinishRanLifeStarterPotion(20050,20050,0,0,token,result));
    CHECK(result==-1);
}
int main()
{
    TestResultsAndQueries();TestInvalidAndFailure();
    printf("PASS starter potion native DB adapter checks=%lu pointer-bytes=%u (mock ODBC, no database)\n",checks,unsigned(sizeof(void*)));
    return 0;
}
