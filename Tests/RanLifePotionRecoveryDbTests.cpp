#define _CRT_SECURE_NO_WARNINGS
#include <windows.h>
#include <sql.h>
#include <sqlext.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <string>
#include <vector>
const int RANLIFE_LEASE_TOKEN_LENGTH=37;
#ifdef _WIN64
typedef SQLLEN RANLIFE_SQLLEN;
#else
typedef SQLINTEGER RANLIFE_SQLLEN;
#endif
#include "RecoveryLeaseValidator.inc"
static unsigned long checks=0;
#define CHECK(value) do{++checks;if(!(value)){printf("FAIL line%d: %s\n",__LINE__,#value);exit(1);}}while(0)
struct Binding{SQLPOINTER value;SQLLEN bytes;SQLLEN* indicator;Binding():value(NULL),bytes(0),indicator(NULL){}};
struct Mock
{
    int failure,timeout,prepare,bind,execute,fetch,get,code;SQLLEN resultLength;bool info;
    Binding bindings[4];std::string query,token;std::vector<BYTE> before,after;
    Mock():failure(0),timeout(0),prepare(0),bind(0),execute(0),fetch(0),get(0),code(1),resultLength(sizeof(SQLINTEGER)),info(false){}
    SQLRETURN Success()const{return info?SQL_SUCCESS_WITH_INFO:SQL_SUCCESS;}
}mock;
static SQLRETURN TestSQLSetStmtAttr(SQLHSTMT,SQLINTEGER attr,SQLPOINTER value,SQLINTEGER length)
{++mock.timeout;CHECK(attr==SQL_ATTR_QUERY_TIMEOUT && (ULONG_PTR)value==15 && length==0);return mock.failure==1?SQL_ERROR:mock.Success();}
static SQLRETURN TestSQLPrepare(SQLHSTMT,SQLCHAR* query,SQLINTEGER length)
{++mock.prepare;CHECK(length==SQL_NTS);mock.query=(const char*)query;return mock.failure==2?SQL_ERROR:mock.Success();}
static SQLRETURN TestSQLBindParameter(SQLHSTMT,SQLUSMALLINT number,SQLSMALLINT direction,
    SQLSMALLINT ctype,SQLSMALLINT sqltype,SQLULEN size,SQLSMALLINT digits,
    SQLPOINTER value,SQLLEN bytes,SQLLEN* indicator)
{
    ++mock.bind;CHECK(number==mock.bind && number>=1 && number<=3 && direction==SQL_PARAM_INPUT && digits==0 && value && indicator);
    if(number==1)
    {CHECK(ctype==SQL_C_CHAR && sqltype==SQL_VARCHAR && size==36 && bytes==37 && *indicator==SQL_NTS);mock.token=(const char*)value;}
    else CHECK(ctype==SQL_C_BINARY && sqltype==SQL_LONGVARBINARY && size==SQLULEN(bytes) && bytes>0 && *indicator==bytes);
    mock.bindings[number].value=value;mock.bindings[number].bytes=bytes;mock.bindings[number].indicator=indicator;
    return mock.failure==int(number)+2?SQL_ERROR:mock.Success();
}
static SQLRETURN TestSQLExecute(SQLHSTMT)
{
    ++mock.execute;CHECK(mock.bind==3);
    for(unsigned i=2;i<=3;++i)CHECK(mock.bindings[i].indicator && *mock.bindings[i].indicator==mock.bindings[i].bytes);
    const BYTE* before=(const BYTE*)mock.bindings[2].value;const BYTE* after=(const BYTE*)mock.bindings[3].value;
    mock.before.assign(before,before+mock.bindings[2].bytes);mock.after.assign(after,after+mock.bindings[3].bytes);
    return mock.failure==6?SQL_ERROR:mock.Success();
}
static SQLRETURN TestSQLFetch(SQLHSTMT){++mock.fetch;return mock.failure==7?SQL_NO_DATA:mock.Success();}
static SQLRETURN TestSQLGetData(SQLHSTMT,SQLUSMALLINT column,SQLSMALLINT type,SQLPOINTER output,SQLLEN size,SQLLEN* indicator)
{
    ++mock.get;CHECK(column==1 && type==SQL_C_LONG && size==SQLLEN(sizeof(SQLINTEGER)) && output && indicator);
    if(mock.failure==8)return SQL_ERROR;
    *(SQLINTEGER*)output=mock.code;*indicator=mock.resultLength;return mock.Success();
}
#ifdef SQLPrepare
#undef SQLPrepare
#endif
#ifdef SQLSetStmtAttr
#undef SQLSetStmtAttr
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
    int acquired,freed;bool available;ODBC_STMT statement;
    Pool():acquired(0),freed(0),available(true){}
    ODBC_STMT* GetConnection(){++acquired;return available?&statement:NULL;}
    void FreeConnection(ODBC_STMT* connection){CHECK(connection==&statement);++freed;}
};
struct COdbcManager
{
    Pool* m_pGameDB;explicit COdbcManager(Pool& pool):m_pGameDB(&pool){}
    bool ClaimRanLifeStarterPotion(DWORD,DWORD,DWORD,DWORD,const char*,int&);
    bool FinishRanLifeStarterPotion(DWORD,DWORD,DWORD,DWORD,const char*,int&);
    int CommitRanLifePotionRecovery(DWORD,DWORD,DWORD,DWORD,const char*,const BYTE*,DWORD,const BYTE*,DWORD,DWORD,DWORD,BOOL);
};
#include "../Lib_Network/RanLifeStarterPotionDb.inl"
#include "../Lib_Network/RanLifePotionRecoveryDb.inl"
static const char* token="12345678-1234-abcd-9876-1234567890AB";
static const BYTE beforeImage[]={0,1,0xff,0x80,0,0x27,0x3f};
static const BYTE afterImage[]={0,1,0xff,0x80,0,0x27,0x3f,0,0x7f,0x81};
static int Commit(COdbcManager& db)
{return db.CommitRanLifePotionRecovery(20058,20058,0,1,token,beforeImage,sizeof(beforeImage),afterImage,sizeof(afterImage),7,2,TRUE);}
static void TestResultAndBinaryBinding()
{
    for(int code=-2;code<=4;++code)
    for(int info=0;info<2;++info)
    {
        mock=Mock();mock.code=code;mock.info=info!=0;Pool pool;COdbcManager db(pool);
        CHECK(Commit(db)==(code>=0 && code<=2?code:-1));
        CHECK(pool.acquired==1 && pool.freed==1 && mock.timeout==1 && mock.prepare==1 && mock.bind==3 && mock.execute==1 && mock.fetch==1 && mock.get==1);
        CHECK(mock.before==std::vector<BYTE>(beforeImage,beforeImage+sizeof(beforeImage)) && mock.after==std::vector<BYTE>(afterImage,afterImage+sizeof(afterImage)));
        CHECK(mock.query.find(token)==std::string::npos && mock.token==token);
        CHECK(mock.query.find("dbo.sp_RepairRanLifePotionInventory")!=std::string::npos && mock.query.find("CONVERT(uniqueidentifier,?)")!=std::string::npos);
        CHECK(mock.query.find("@UserNum=20058,@ChaNum=20058,@FieldServerID=0,@Channel=1")!=std::string::npos);
        CHECK(mock.query.find("@Before=?,@After=?,@MissingMask=7,@CaseCode=2,@ConsumedBox=1")!=std::string::npos);
        CHECK(mock.query.find("@Result=@Result OUTPUT; SELECT @Result;")!=std::string::npos);
    }
    for(DWORD mask=1;mask<=7;++mask)
    for(DWORD code=1;code<=4;++code)
    for(BOOL box=FALSE;box<=TRUE;++box)
    {
        mock=Mock();Pool pool;COdbcManager db(pool);
        CHECK(db.CommitRanLifePotionRecovery(20499,20499,0x7fffffffUL,0x7fffffffUL,token,
            beforeImage,sizeof(beforeImage),afterImage,sizeof(afterImage),mask,code,box)==1);
        CHECK(pool.freed==1 && mock.bind==3);
    }
}
static void TestArgumentsAndBounds()
{
    const DWORD users[]={0,1,19999,20000,20025,20049,20500,0xffffffffUL};
    for(unsigned i=0;i<sizeof(users)/sizeof(users[0]);++i)
    {
        mock=Mock();Pool pool;COdbcManager db(pool);
        CHECK(db.CommitRanLifePotionRecovery(users[i],users[i],0,0,token,beforeImage,1,afterImage,1,1,1,FALSE)==-1);
        CHECK(!pool.acquired && !mock.timeout && !mock.prepare);
    }
    const char* invalid[]={NULL,"","short","00000000-0000-0000-0000-000000000000","12345678_1234-abcd-9876-1234567890AB",
        "12345678-1234-abcd-9876-1234567890A'","12345678-1234-abcd-9876-1234567890ABX","12345678-1234-abcd-9876-1234567890AZ"};
    for(unsigned i=0;i<sizeof(invalid)/sizeof(invalid[0]);++i)
    {mock=Mock();Pool pool;COdbcManager db(pool);CHECK(db.CommitRanLifePotionRecovery(20058,20058,0,0,invalid[i],beforeImage,1,afterImage,1,1,1,FALSE)==-1);CHECK(!pool.acquired);}
    for(int invalidCase=0;invalidCase<15;++invalidCase)
    {
        mock=Mock();Pool pool;COdbcManager db(pool);DWORD cha=20058,field=0,channel=0,bs=1,as=1,mask=1,code=1;BOOL consumed=FALSE;
        const BYTE* before=beforeImage;const BYTE* after=afterImage;
        if(invalidCase==0)cha=20059;if(invalidCase==1)field=0x80000000UL;if(invalidCase==2)channel=0xffffffffUL;
        if(invalidCase==3)before=NULL;if(invalidCase==4)after=NULL;if(invalidCase==5)bs=0;if(invalidCase==6)as=0;
        if(invalidCase==7)bs=2097153;if(invalidCase==8)as=2097153;if(invalidCase==9)mask=0;if(invalidCase==10)mask=8;
        if(invalidCase==11)code=0;if(invalidCase==12)code=5;if(invalidCase==13)consumed=2;if(invalidCase==14)consumed=-1;
        CHECK(db.CommitRanLifePotionRecovery(20058,cha,field,channel,token,before,bs,after,as,mask,code,consumed)==-1);
        CHECK(!pool.acquired && !mock.timeout && !mock.execute);
    }
    mock=Mock();Pool pool;COdbcManager db(pool);std::vector<BYTE> before(2097152,0),after(2097152,0xff);
    CHECK(db.CommitRanLifePotionRecovery(20050,20050,0,0,token,&before[0],DWORD(before.size()),&after[0],DWORD(after.size()),1,1,FALSE)==1);
    CHECK(mock.before==before && mock.after==after && pool.freed==1);
    mock=Mock();pool=Pool();pool.available=false;CHECK(Commit(db)==-1 && pool.acquired==1 && !pool.freed && !mock.timeout);
    db.m_pGameDB=NULL;CHECK(Commit(db)==-1 && !mock.timeout);
}
static void TestFailuresAndResultLengths()
{
    for(int failure=1;failure<=8;++failure)
    {
        mock=Mock();mock.failure=failure;Pool pool;COdbcManager db(pool);
        CHECK(Commit(db)==-1 && pool.acquired==1 && pool.freed==1);
        CHECK(mock.timeout==1);
        CHECK(mock.prepare==(failure==1?0:1));
        CHECK(mock.execute==(failure<=5?0:1));CHECK(mock.fetch==(failure<=6?0:1));CHECK(mock.get==(failure<=7?0:1));
    }
    const SQLLEN lengths[]={SQL_NULL_DATA,SQL_NO_TOTAL,0,1,3,5,100};
    for(unsigned i=0;i<sizeof(lengths)/sizeof(lengths[0]);++i)
    {mock=Mock();mock.resultLength=lengths[i];Pool pool;COdbcManager db(pool);CHECK(Commit(db)==-1 && pool.freed==1);}
}
int main()
{
    TestResultAndBinaryBinding();TestArgumentsAndBounds();TestFailuresAndResultLengths();
    printf("PASS recovery DB actual adapter checks=%lu pointer-bytes=%u; mock ODBC, no database\n",checks,unsigned(sizeof(void*)));
    return 0;
}
