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
#include "PotionStatusLeaseValidator.inc"
static unsigned long checks=0;
#define CHECK(v) do{++checks;if(!(v)){printf("FAIL line%d: %s\n",__LINE__,#v);exit(1);}}while(0)
struct Mock
{
    int failure,timeout,prepare,bind,execute,fetch,get,code;bool nullValue,shortValue,info;
    std::string query,token;
    Mock():failure(0),timeout(0),prepare(0),bind(0),execute(0),fetch(0),get(0),code(2),nullValue(false),shortValue(false),info(false){}
}mock;
static SQLRETURN Success(){return mock.info?SQL_SUCCESS_WITH_INFO:SQL_SUCCESS;}
static SQLRETURN TestSQLSetStmtAttr(SQLHSTMT,SQLINTEGER attribute,SQLPOINTER value,SQLINTEGER length)
{
    ++mock.timeout;CHECK(attribute==SQL_ATTR_QUERY_TIMEOUT && value==(SQLPOINTER)15 && length==0);
    return mock.failure==1?SQL_ERROR:Success();
}
static SQLRETURN TestSQLPrepare(SQLHSTMT,SQLCHAR* query,SQLINTEGER length)
{
    ++mock.prepare;CHECK(length==SQL_NTS);mock.query=(const char*)query;
    return mock.failure==2?SQL_ERROR:Success();
}
static SQLRETURN TestSQLBindParameter(SQLHSTMT,SQLUSMALLINT number,SQLSMALLINT direction,
    SQLSMALLINT ctype,SQLSMALLINT sqltype,SQLULEN size,SQLSMALLINT digits,
    SQLPOINTER value,SQLLEN bytes,SQLLEN* indicator)
{
    ++mock.bind;CHECK(number==1 && direction==SQL_PARAM_INPUT && ctype==SQL_C_CHAR && sqltype==SQL_VARCHAR);
    CHECK(size==36 && digits==0 && bytes==37 && indicator && *indicator==SQL_NTS);
    mock.token=(const char*)value;return mock.failure==3?SQL_ERROR:Success();
}
static SQLRETURN TestSQLExecute(SQLHSTMT){++mock.execute;return mock.failure==4?SQL_ERROR:Success();}
static SQLRETURN TestSQLFetch(SQLHSTMT){++mock.fetch;return mock.failure==5?SQL_NO_DATA:Success();}
static SQLRETURN TestSQLGetData(SQLHSTMT,SQLUSMALLINT column,SQLSMALLINT type,SQLPOINTER output,SQLLEN size,SQLLEN* length)
{
    ++mock.get;CHECK(column==1 && type==SQL_C_LONG && size==SQLLEN(sizeof(SQLINTEGER)));
    if(mock.failure==6)return SQL_ERROR;
    *(SQLINTEGER*)output=mock.code;*length=mock.nullValue?SQL_NULL_DATA:mock.shortValue?3:SQLLEN(sizeof(SQLINTEGER));
    return Success();
}
#ifdef SQLPrepare
#undef SQLPrepare
#endif
#define SQLSetStmtAttr TestSQLSetStmtAttr
#define SQLPrepare TestSQLPrepare
#define SQLBindParameter TestSQLBindParameter
#define SQLExecute TestSQLExecute
#define SQLFetch TestSQLFetch
#define SQLGetData TestSQLGetData
struct ODBC_STMT{SQLHSTMT hStmt;ODBC_STMT():hStmt((SQLHSTMT)1){}};
struct Pool
{
    int acquired,freed;bool available;ODBC_STMT connection;
    Pool():acquired(0),freed(0),available(true){}
    ODBC_STMT* GetConnection(){++acquired;return available?&connection:NULL;}
    void FreeConnection(ODBC_STMT* value){CHECK(value==&connection);++freed;}
};
struct COdbcManager
{
    Pool* m_pGameDB;explicit COdbcManager(Pool& pool):m_pGameDB(&pool){}
    bool QueryRanLifeStarterPotionState(DWORD,DWORD,DWORD,DWORD,const char*,int&);
};
#include "PotionStatusArguments.inc"
#include "../Lib_Network/RanLifePotionStatusDb.inl"
static const char* token="12345678-1234-abcd-9876-1234567890AB";
static void TestResultAndReadOnlyScope()
{
    for(int code=-3;code<=6;++code)for(int info=0;info<2;++info)
    {
        mock=Mock();mock.code=code;mock.info=info!=0;Pool pool;COdbcManager db(pool);int result=99;
        const bool ok=db.QueryRanLifeStarterPotionState(20058,20058,0,1,token,result);
        const bool expected=code==0 || code==2 || code==3;
        CHECK(ok==expected && result==(expected?code:-1));CHECK(pool.acquired==1 && pool.freed==1);
        CHECK(mock.timeout==1 && mock.prepare==1 && mock.bind==1 && mock.execute==1 && mock.fetch==1 && mock.get==1);
        CHECK(mock.token==token && mock.query.find(token)==std::string::npos);
        CHECK(mock.query.find("CONVERT(uniqueidentifier,?)")!=std::string::npos);
        CHECK(mock.query.find("R.UserNum=20058 AND R.ChaNum=20058")!=std::string::npos);
        CHECK(mock.query.find("R.DesiredFieldServerID=0 AND R.DesiredChannel=1")!=std::string::npos);
        CHECK(mock.query.find("R.LeaseFieldServerID=0 AND R.LeaseToken=")!=std::string::npos);
        CHECK(mock.query.find("R.LeaseUntil>=GETDATE()")!=std::string::npos);
        CHECK(mock.query.find("C.UserNum=R.UserNum AND C.ChaNum=R.ChaNum AND C.ChaDeleted=0")!=std::string::npos);
        CHECK(mock.query.find("ChaNum=20058 AND KitVersion=1 AND State=2) THEN 0")!=std::string::npos);
        CHECK(mock.query.find("ChaNum=20058 AND KitVersion=1 AND State=1) THEN 2")!=std::string::npos);
        CHECK(mock.query.find("THEN 3")!=std::string::npos);
        const char* forbidden[]={"INSERT","UPDATE","DELETE","MERGE","EXEC","NOLOCK","sp_Claim"};
        for(unsigned i=0;i<sizeof(forbidden)/sizeof(forbidden[0]);++i)CHECK(mock.query.find(forbidden[i])==std::string::npos);
    }
}
static void TestIdentityAndErrors()
{
    const DWORD invalid[]={0,1,19999,20000,20024,20025,20049,20500,0x7fffffffUL,0xffffffffUL};
    for(unsigned i=0;i<sizeof(invalid)/sizeof(invalid[0]);++i)
    {mock=Mock();Pool pool;COdbcManager db(pool);int result=99;
        CHECK(!db.QueryRanLifeStarterPotionState(invalid[i],invalid[i],0,0,token,result));
        CHECK(result==-1 && !pool.acquired && !mock.timeout);}
    const char* bad[]={NULL,"","1234","00000000-0000-0000-0000-000000000000",
        "12345678_1234-abcd-9876-1234567890AB","12345678-1234-abcd-9876-1234567890A'",
        "12345678-1234-abcd-9876-1234567890ABX","12345678-1234-abcd-9876-1234567890AZ"};
    for(unsigned i=0;i<sizeof(bad)/sizeof(bad[0]);++i)
    {mock=Mock();Pool pool;COdbcManager db(pool);int result=99;
        CHECK(!db.QueryRanLifeStarterPotionState(20058,20058,0,0,bad[i],result));CHECK(result==-1 && !pool.acquired);}
    for(int failure=1;failure<=8;++failure)
    {mock=Mock();mock.failure=failure;mock.nullValue=failure==7;mock.shortValue=failure==8;
        Pool pool;COdbcManager db(pool);int result=99;
        CHECK(!db.QueryRanLifeStarterPotionState(20499,20499,1,1,token,result));CHECK(result==-1 && pool.freed==1);
        if(failure==1)CHECK(!mock.prepare && !mock.bind && !mock.execute);}
    mock=Mock();Pool pool;COdbcManager db(pool);int result=99;
    CHECK(!db.QueryRanLifeStarterPotionState(20058,20059,0,0,token,result));
    CHECK(!db.QueryRanLifeStarterPotionState(20058,20058,0x80000000UL,0,token,result));
    CHECK(!db.QueryRanLifeStarterPotionState(20058,20058,0,0xffffffffUL,token,result));CHECK(!pool.acquired);
    pool.available=false;CHECK(!db.QueryRanLifeStarterPotionState(20058,20058,0,0,token,result));CHECK(pool.acquired==1 && !pool.freed);
    db.m_pGameDB=NULL;CHECK(!db.QueryRanLifeStarterPotionState(20058,20058,0,0,token,result));CHECK(result==-1);
}
int main(int argc,char** argv)
{
    TestResultAndReadOnlyScope();TestIdentityAndErrors();
    if(argc==2){mock=Mock();Pool pool;COdbcManager db(pool);int result=-1;
        CHECK(db.QueryRanLifeStarterPotionState(20058,20058,0,1,token,result));
        FILE* file=fopen(argv[1],"wb");CHECK(file!=NULL);CHECK(fwrite(mock.query.data(),1,mock.query.size(),file)==mock.query.size());fclose(file);}
    printf("PASS actual read-only potion-status ODBC adapter checks=%lu pointer-bytes=%u (mock ODBC; no database)\n",checks,unsigned(sizeof(void*)));return 0;
}
