#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <sql.h>
#include <sqlext.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <string>
#include <vector>
#include "OfflinePlayerAccountStore.h"
#include "OfflineStoreSqlTransitions.generated.h"

static unsigned long checks=0;
static void Require(bool value,const char* message)
{++checks;if(!value){fprintf(stderr,"FAIL: %s\n",message);exit(1);}}
static GUID Token()
{GUID value={0x12345678,0x1234,0x5678,{0x91,0xab,0xcd,0xef,1,2,3,4}};return value;}
enum Operation {STATUS=0,BY_LOGIN,BEGIN_SESSION,ADVANCE,FINISH,DEBIT,TOKEN_STATUS,OPERATION_COUNT};
static const unsigned int parameterCounts[OPERATION_COUNT]={3,3,8,4,6,5,3};
static const char* statements[OPERATION_COUNT]={
    "{call dbo.sp_OfflineSessionStatus(?,?,?)}","{call dbo.sp_OfflineSessionStatusByLogin(?,?,?)}",
    "{call dbo.sp_BeginOfflineSession(?,?,?,?,?,?,?,?)}","{call dbo.sp_AdvanceOfflineSession(?,?,?,?)}",
    "{call dbo.sp_FinishOfflineSession(?,?,?,?,?,?)}","{call dbo.sp_OfflineBotDebit(?,?,?,?,?)}",
    "{call dbo.sp_OfflineSessionStatusToken(?,?,?)}"};
struct ODBC_STMT {SQLHSTMT hStmt;};
struct Binding
{
    SQLUSMALLINT number;SQLSMALLINT direction,cType,sqlType,scale;
    SQLULEN width;SQLPOINTER value;SQLLEN capacity,length;SQLLEN* indicator;
    SQLINTEGER integer;GUID guid;std::string text;
    Binding():number(0),direction(0),cType(0),sqlType(0),scale(0),width(0),value(0),
        capacity(0),length(0),indicator(0),integer(0){memset(&guid,0,sizeof(guid));}
};
struct Scenario
{
    Operation operation;SQLRETURN prepare,execute,close,reset,bind[8];
    std::vector<SQLRETURN> more;std::vector<Binding> bindings;std::vector<int> events;
    SQLINTEGER result,user;GUID token;
    SQLLEN resultLength,userLength,tokenLength;
    bool available,validHandle,publish,early;
    unsigned int acquired,freed,prepares,executes,moreCalls,closes,resets;
    explicit Scenario(Operation op=STATUS):operation(op),prepare(SQL_SUCCESS),execute(SQL_SUCCESS),
        close(SQL_SUCCESS),reset(SQL_SUCCESS),result(1),user(123),token(Token()),
        resultLength(sizeof(SQLINTEGER)),userLength(sizeof(SQLINTEGER)),tokenLength(sizeof(GUID)),
        available(true),validHandle(true),publish(true),early(false),acquired(0),freed(0),prepares(0),
        executes(0),moreCalls(0),closes(0),resets(0)
    {for(unsigned int i=0;i<8;++i)bind[i]=SQL_SUCCESS;more.push_back(SQL_NO_DATA);}
};
static Scenario scenario;
enum {ACQUIRE_EVENT=1,PREPARE_EVENT,BIND_EVENT,EXECUTE_EVENT,MORE_EVENT,CLOSE_EVENT,RESET_EVENT,FREE_EVENT};
class COdbcSupervisor
{
    ODBC_STMT statement_;
public:
    ODBC_STMT* GetConnection()
    {
        ++scenario.acquired;scenario.events.push_back(ACQUIRE_EVENT);
        statement_.hStmt=scenario.validHandle ? reinterpret_cast<SQLHSTMT>(&scenario) : SQL_NULL_HSTMT;
        return scenario.available ? &statement_ : 0;
    }
    void FreeConnection(ODBC_STMT* value)
    {
        Require(value==&statement_ && scenario.freed==0,"Only acquired connection is physically released once");
        if(scenario.validHandle)
        {
            Require(scenario.closes==1 && scenario.resets==1,"Cursor close and reset occur before release");
            Require(scenario.events.size()>1 && scenario.events[scenario.events.size()-1]==RESET_EVENT &&
                scenario.events[scenario.events.size()-2]==CLOSE_EVENT,"Cleanup order is close then reset then free");
            if(scenario.reset==SQL_SUCCESS)
                for(size_t i=0;i<scenario.bindings.size();++i)
                    Require(!scenario.bindings[i].value && !scenario.bindings[i].indicator,"Reset detaches stack bindings before release");
        }
        // The current real supervisor destroys physical statement/connection;
        // even a failed reset cannot leave live pointers in a fake pool.
        for(size_t i=0;i<scenario.bindings.size();++i)
        {scenario.bindings[i].value=0;scenario.bindings[i].indicator=0;}
        ++scenario.freed;scenario.events.push_back(FREE_EVENT);
    }
};
class COdbcManager
{
public:
    COdbcSupervisor* m_pUserDB;
    explicit COdbcManager(COdbcSupervisor* db):m_pUserDB(db){}
    int OfflineSessionStatus(DWORD,GUID* =0);
    int OfflineSessionStatusByLogin(const char*,DWORD&);
    int OfflineSessionStatusToken(DWORD,const GUID&);
    int BeginOfflineSession(DWORD,DWORD,const GUID&,DWORD,DWORD,DWORD,DWORD);
    int AdvanceOfflineSession(DWORD,const GUID&,int);
    int FinishOfflineSession(DWORD,const GUID&,int,int,int);
    int DebitOfflineBotTime(DWORD,DWORD,DWORD,const GUID&);
};
static void CheckHandle(SQLHSTMT value)
{Require(value==reinterpret_cast<SQLHSTMT>(&scenario),"Correct bound statement handle");}
static SQLRETURN FakePrepare(SQLHSTMT value,SQLCHAR* text,SQLINTEGER length)
{
    CheckHandle(value);++scenario.prepares;scenario.events.push_back(PREPARE_EVENT);
    Require(length==SQL_NTS && strcmp(reinterpret_cast<const char*>(text),statements[scenario.operation])==0,
        "Only exact literal UserDB procedure placeholders are prepared");return scenario.prepare;
}
static SQLRETURN FakeBind(SQLHSTMT value,SQLUSMALLINT number,SQLSMALLINT direction,SQLSMALLINT cType,
    SQLSMALLINT sqlType,SQLULEN width,SQLSMALLINT scale,SQLPOINTER data,SQLLEN size,SQLLEN* indicator)
{
    CheckHandle(value);scenario.events.push_back(BIND_EVENT);
    Require(number==scenario.bindings.size()+1 && number<=parameterCounts[scenario.operation],"Exact ordinal binding order");
    Require(data && indicator && scale==0,"Every binding has data, pointer-sized indicator, zero scale");
    Binding item;item.number=number;item.direction=direction;item.cType=cType;item.sqlType=sqlType;
    item.width=width;item.scale=scale;item.value=data;item.capacity=size;item.length=*indicator;item.indicator=indicator;
    Require(direction==SQL_PARAM_INPUT || direction==SQL_PARAM_OUTPUT,"No in/out or unknown binding direction");
    if(cType==SQL_C_SLONG)
    {
        Require(sqlType==SQL_INTEGER && width==10 && size==sizeof(SQLINTEGER),"Integer ABI and SQL precision are exact");
        if(direction==SQL_PARAM_INPUT){Require(*indicator==sizeof(SQLINTEGER),"Int input length is four bytes");item.integer=*static_cast<SQLINTEGER*>(data);}
    }
    else if(cType==SQL_C_GUID)
    {
        Require(sqlType==SQL_GUID && width==36 && size==sizeof(GUID),"GUID is bound as native SQL_C_GUID/SQL_GUID, not text");
        if(direction==SQL_PARAM_INPUT){Require(*indicator==sizeof(GUID),"Native GUID length is sixteen bytes");item.guid=*static_cast<GUID*>(data);}
    }
    else
    {
        Require(scenario.operation==BY_LOGIN && number==1 && cType==SQL_C_CHAR && sqlType==SQL_CHAR &&
            width==25 && size==26 && direction==SQL_PARAM_INPUT,"Only login lookup uses char25 input");
        Require(*indicator>0 && *indicator<=25,"Login bytes fit exact SQL width");
        item.text.assign(static_cast<char*>(data),static_cast<size_t>(*indicator));
        Require(static_cast<char*>(data)[*indicator]==0,"Bound login length matches its NUL terminator");
    }
    if(direction==SQL_PARAM_OUTPUT)Require(*indicator==SQL_NULL_DATA,"Every output starts unknown, never as success");
    scenario.bindings.push_back(item);return scenario.bind[number-1];
}
static void Publish(SQLINTEGER result,bool terminal)
{
    Require(scenario.bindings.size()==parameterCounts[scenario.operation],"Outputs appear only after all inputs are bound");
    Binding& output=scenario.bindings.back();
    Require(output.direction==SQL_PARAM_OUTPUT && output.cType==SQL_C_SLONG,"Last parameter is integer output");
    *static_cast<SQLINTEGER*>(output.value)=result;*output.indicator=scenario.resultLength;
    if(scenario.operation==STATUS)
    {
        Binding& token=scenario.bindings[1];Require(token.direction==SQL_PARAM_OUTPUT && token.cType==SQL_C_GUID,"Status token is native GUID output");
        GUID earlyToken={0};*static_cast<GUID*>(token.value)=terminal ? scenario.token : earlyToken;*token.indicator=scenario.tokenLength;
    }
    if(scenario.operation==BY_LOGIN)
    {
        Binding& user=scenario.bindings[1];Require(user.direction==SQL_PARAM_OUTPUT && user.cType==SQL_C_SLONG,"Login user is integer output");
        *static_cast<SQLINTEGER*>(user.value)=terminal ? scenario.user : 999;*user.indicator=scenario.userLength;
    }
}
static SQLRETURN FakeExecute(SQLHSTMT value)
{
    CheckHandle(value);++scenario.executes;scenario.events.push_back(EXECUTE_EVENT);
    Require(scenario.bindings.size()==parameterCounts[scenario.operation],"Execution follows all bindings");
    if(scenario.early)Publish(777,false);return scenario.execute;
}
static SQLRETURN FakeMore(SQLHSTMT value)
{
    CheckHandle(value);scenario.events.push_back(MORE_EVENT);const unsigned int at=scenario.moreCalls++;
    const SQLRETURN result=at<scenario.more.size() ? scenario.more[at] : SQL_ERROR;
    if(result==SQL_NO_DATA && scenario.publish)Publish(scenario.result,true);return result;
}
static SQLRETURN FakeFree(SQLHSTMT value,SQLUSMALLINT option)
{
    CheckHandle(value);
    if(option==SQL_CLOSE){++scenario.closes;scenario.events.push_back(CLOSE_EVENT);return scenario.close;}
    Require(option==SQL_RESET_PARAMS,"Only close and parameter reset are used");
    ++scenario.resets;scenario.events.push_back(RESET_EVENT);
    if(scenario.reset==SQL_SUCCESS)for(size_t i=0;i<scenario.bindings.size();++i)
    {scenario.bindings[i].value=0;scenario.bindings[i].indicator=0;}
    return scenario.reset;
}
#define SQLPrepareA FakePrepare
#define SQLBindParameter FakeBind
#define SQLExecute FakeExecute
#define SQLMoreResults FakeMore
#define SQLFreeStmt FakeFree
#include "OfflinePlayerAccountStore.inl"
#undef SQLPrepareA
#undef SQLBindParameter
#undef SQLExecute
#undef SQLMoreResults
#undef SQLFreeStmt

static COdbcSupervisor database;
static COdbcManager manager(&database);
static GUID returnedToken;
static DWORD returnedUser=0;
static void Reset(Operation operation)
{scenario=Scenario(operation);manager.m_pUserDB=&database;returnedToken=Token();returnedUser=999;}
static int Invoke()
{
    const GUID token=Token();
    switch(scenario.operation)
    {
    case STATUS:return manager.OfflineSessionStatus(123,&returnedToken);
    case BY_LOGIN:return manager.OfflineSessionStatusByLogin("sample-user",returnedUser);
    case BEGIN_SESSION:return manager.BeginOfflineSession(123,456,token,1,22,1,0);
    case ADVANCE:return manager.AdvanceOfflineSession(123,token,2);
    case FINISH:return manager.FinishOfflineSession(123,token,10,20,30);
    case DEBIT:return manager.DebitOfflineBotTime(123,15,3600,token);
    case TOKEN_STATUS:return manager.OfflineSessionStatusToken(123,token);
    default:return -99;
    }
}
static void Released()
{
    Require(scenario.acquired==1 && scenario.freed==1,"Acquired database connection is always released");
    Require(scenario.events.back()==FREE_EVENT,"Connection release is the final database action");
    for(size_t i=0;i<scenario.bindings.size();++i)Require(!scenario.bindings[i].value && !scenario.bindings[i].indicator,
        "No output/input stack pointer survives statement destruction");
}
static void TestSuccessContracts()
{
    for(int value=0;value<=4;++value)
    {
        Reset(STATUS);scenario.result=value;if(!value)memset(&scenario.token,0,sizeof(GUID));
        Require(Invoke()==value,"Status returns exactly released or durable state1..4");
        Require(OfflinePlayer::AccountStoreGuidValid(returnedToken)==(value!=0),"Released status never leaks an old owner token");Released();
        Reset(BY_LOGIN);scenario.result=value;if(!value)scenario.user=0;
        Require(Invoke()==value && returnedUser==(value ? 123U : 0U),"Login lookup returns exact active account or unknown/no-owner zero");Released();
        Reset(TOKEN_STATUS);scenario.result=value;
        Require(Invoke()==value,"Exact-token history may explicitly report released0 or unfinished1..4");Released();
    }
    for(int op=BEGIN_SESSION;op<=FINISH;++op)for(int value=0;value<=1;++value)
    {Reset(static_cast<Operation>(op));scenario.result=value;Require(Invoke()==value,"Mutation returns only confirmed or denied");Released();}
    const SQLINTEGER balances[]={-2,-1,0,1,3600,INT_MAX};
    for(unsigned int i=0;i<sizeof(balances)/sizeof(balances[0]);++i)
    {Reset(DEBIT);scenario.result=balances[i];Require(Invoke()==balances[i],"Debit preserves explicit insufficient/error/zero/positive balance");Released();}
    for(int op=0;op<OPERATION_COUNT;++op)
    {
        Reset(static_cast<Operation>(op));scenario.early=true;scenario.more.clear();
        scenario.more.push_back(SQL_SUCCESS);scenario.more.push_back(SQL_SUCCESS);scenario.more.push_back(SQL_NO_DATA);
        Require(Invoke()==1 && scenario.moreCalls==3,"Provisional output before terminal drain is ignored");
        if(op==STATUS)Require(memcmp(&returnedToken,&scenario.token,sizeof(GUID))==0,"Only final GUID output is exposed");
        if(op==BY_LOGIN)Require(returnedUser==123,"Only final user output is exposed");Released();
        Reset(static_cast<Operation>(op));scenario.publish=false;
        Require(Invoke()==-1,"Unpublished output is not accepted as denial/success");Released();
        Reset(static_cast<Operation>(op));scenario.more.assign(64,SQL_SUCCESS);scenario.early=true;
        Require(Invoke()==-1 && scenario.moreCalls==64,"Excessive result streams fail closed");Released();
    }
    const GUID token=Token();Reset(BEGIN_SESSION);Require(Invoke()==1,"Begin binds canonical claim");
    Require(scenario.bindings[0].integer==123 && scenario.bindings[1].integer==456 &&
        memcmp(&scenario.bindings[2].guid,&token,sizeof(GUID))==0 && scenario.bindings[3].integer==1 &&
        scenario.bindings[4].integer==22 && scenario.bindings[5].integer==1 && scenario.bindings[6].integer==0,
        "Begin positional inputs are exact and never caller strings");
    Reset(FINISH);Require(Invoke()==1 && scenario.bindings[2].integer==10 && scenario.bindings[3].integer==20 &&
        scenario.bindings[4].integer==30,"Finish binds times only, never user ID/character/group/server from caller");
    Reset(DEBIT);Require(Invoke()==1 && scenario.bindings[1].integer==15 && scenario.bindings[2].integer==3600 &&
        memcmp(&scenario.bindings[3].guid,&token,sizeof(GUID))==0,"Debit operation identity includes user/seconds/limit/native GUID");
    Reset(BY_LOGIN);Require(manager.OfflineSessionStatusByLogin("  x';--  ",returnedUser)==1 &&
        scenario.bindings[0].text=="x';--","Login ASCII-space normalization preserves injection-like text as bound bytes");
    Reset(BY_LOGIN);Require(manager.OfflineSessionStatusByLogin("\tMiXeD\t",returnedUser)==1 &&
        scenario.bindings[0].text=="\tMiXeD\t","Wrapper leaves case/collation and non-space bytes to SQL");
}
static void NoConnection(int value)
{Require(value==-1 && scenario.acquired==0 && scenario.freed==0,"Invalid input never reaches database");}
static void TestInputAndRange()
{
    const GUID valid=Token();GUID nil={0};
    const DWORD badUsers[]={0,0x80000000UL,0xffffffffUL};
    for(unsigned int i=0;i<sizeof(badUsers)/sizeof(badUsers[0]);++i)
    {
        const DWORD user=badUsers[i];
        Reset(STATUS);NoConnection(manager.OfflineSessionStatus(user,&returnedToken));
        Require(!OfflinePlayer::AccountStoreGuidValid(returnedToken),"Status output is cleared even for invalid input");
        Reset(BEGIN_SESSION);NoConnection(manager.BeginOfflineSession(user,456,valid,1,22,1,0));
        Reset(ADVANCE);NoConnection(manager.AdvanceOfflineSession(user,valid,2));
        Reset(FINISH);NoConnection(manager.FinishOfflineSession(user,valid,0,0,0));
        Reset(DEBIT);NoConnection(manager.DebitOfflineBotTime(user,1,1,valid));
        Reset(TOKEN_STATUS);NoConnection(manager.OfflineSessionStatusToken(user,valid));
    }
    Reset(BEGIN_SESSION);NoConnection(manager.BeginOfflineSession(123,0,valid,1,22,1,0));
    Reset(BEGIN_SESSION);NoConnection(manager.BeginOfflineSession(123,456,nil,1,22,1,0));
    Reset(BEGIN_SESSION);NoConnection(manager.BeginOfflineSession(123,456,valid,0,22,1,0));
    Reset(BEGIN_SESSION);NoConnection(manager.BeginOfflineSession(123,456,valid,3,22,1,0));
    Reset(BEGIN_SESSION);NoConnection(manager.BeginOfflineSession(123,456,valid,1,0x80000000UL,1,0));
    Reset(BEGIN_SESSION);NoConnection(manager.BeginOfflineSession(123,456,valid,1,22,0xffffffffUL,0));
    Reset(BEGIN_SESSION);NoConnection(manager.BeginOfflineSession(123,456,valid,1,22,1,0x80000000UL));
    Reset(ADVANCE);NoConnection(manager.AdvanceOfflineSession(123,nil,2));
    Reset(FINISH);NoConnection(manager.FinishOfflineSession(123,nil,0,0,0));
    Reset(DEBIT);NoConnection(manager.DebitOfflineBotTime(123,1,1,nil));
    Reset(TOKEN_STATUS);NoConnection(manager.OfflineSessionStatusToken(123,nil));
    for(int stage=-1;stage<=6;++stage)
    {
        Reset(ADVANCE);const int result=manager.AdvanceOfflineSession(123,valid,stage);
        if(stage<1 || stage>4)NoConnection(result);else Require(result==1,"Every declared durable stage binds without narrowing");
    }
    Reset(FINISH);NoConnection(manager.FinishOfflineSession(123,valid,-1,0,0));
    Reset(FINISH);NoConnection(manager.FinishOfflineSession(123,valid,0,-1,0));
    Reset(FINISH);NoConnection(manager.FinishOfflineSession(123,valid,0,0,-1));
    Reset(DEBIT);NoConnection(manager.DebitOfflineBotTime(123,1,0,valid));
    Reset(DEBIT);NoConnection(manager.DebitOfflineBotTime(123,0xffffffffUL,1,valid));
    Reset(DEBIT);NoConnection(manager.DebitOfflineBotTime(123,1,0x80000000UL,valid));
    Reset(DEBIT);Require(manager.DebitOfflineBotTime(INT_MAX,0,INT_MAX,valid)==1,"Signed-int input maxima and zero-second canonical debit are supported");
    Reset(FINISH);Require(manager.FinishOfflineSession(INT_MAX,valid,INT_MAX,INT_MAX,INT_MAX)==1,"Time inputs preserve int range");
    const char* invalidNames[]={0,"","   ","12345678901234567890123456"};
    for(unsigned int i=0;i<sizeof(invalidNames)/sizeof(invalidNames[0]);++i)
    {Reset(BY_LOGIN);NoConnection(manager.OfflineSessionStatusByLogin(invalidNames[i],returnedUser));Require(returnedUser==0,"Failed lookup never retains a prior user");}
    Reset(STATUS);scenario.result=0;Require(Invoke()==-1,"Inconsistent released state with non-nil token is rejected");
    Reset(STATUS);memset(&scenario.token,0,sizeof(GUID));Require(Invoke()==-1,"Active state without token is rejected");
    Reset(BY_LOGIN);scenario.result=0;Require(Invoke()==-1 && returnedUser==0,"Released lookup with stale user is rejected");
    Reset(BY_LOGIN);scenario.user=0;Require(Invoke()==-1 && returnedUser==0,"Active lookup without positive user is rejected");
    Reset(TOKEN_STATUS);scenario.result=-1;Require(Invoke()==-1,"Missing exact-token history is never interpreted as released");
    for(int op=0;op<OPERATION_COUNT;++op)
    {
        Reset(static_cast<Operation>(op));scenario.result=op==DEBIT ? -3 : 5;
        Require(Invoke()==-1,"Out-of-contract output values fail closed");
        Reset(static_cast<Operation>(op));manager.m_pUserDB=0;NoConnection(Invoke());
        Reset(static_cast<Operation>(op));scenario.available=false;
        Require(Invoke()==-1 && scenario.acquired==1 && scenario.freed==0,"Connection acquisition failure cannot authorize state");
        Reset(static_cast<Operation>(op));scenario.validHandle=false;
        Require(Invoke()==-1 && scenario.prepares==0 && scenario.closes==0,"Invalid handle is never used");Released();
    }
}
static void TestFailures()
{
    const SQLRETURN failures[]={SQL_ERROR,SQL_INVALID_HANDLE,SQL_SUCCESS_WITH_INFO,SQL_NO_DATA,
        SQL_STILL_EXECUTING,SQL_NEED_DATA,static_cast<SQLRETURN>(12345)};
    for(int op=0;op<OPERATION_COUNT;++op)for(unsigned int failure=0;failure<sizeof(failures)/sizeof(failures[0]);++failure)
    {
        const Operation operation=static_cast<Operation>(op);const SQLRETURN status=failures[failure];
        Reset(operation);scenario.prepare=status;
        Require(Invoke()==-1 && scenario.bindings.empty() && scenario.executes==0,"Prepare warning/error/unknown fails closed");Released();
        for(unsigned int binding=0;binding<parameterCounts[op];++binding)
        {
            Reset(operation);scenario.bind[binding]=status;
            Require(Invoke()==-1 && scenario.bindings.size()==binding+1 && scenario.executes==0,
                "Every partial bind failure resets without execution");Released();
        }
        Reset(operation);scenario.execute=status;scenario.early=true;
        Require(Invoke()==-1,"Execute warning/error/unknown never exposes early output");Released();
        if(status!=SQL_NO_DATA)
        {
            Reset(operation);scenario.more.clear();scenario.more.push_back(SQL_SUCCESS);scenario.more.push_back(status);scenario.early=true;
            Require(Invoke()==-1 && scenario.moreCalls==2,"Drain failure after intermediate result ignores provisional output");Released();
        }
        Reset(operation);scenario.close=status;Require(Invoke()==-1 && scenario.resets==1,"Close failure still resets, rejects result");Released();
        Reset(operation);scenario.reset=status;Require(Invoke()==-1,"Reset failure is rejected before physical connection destruction");Released();
    }
    const SQLLEN invalidSizes[]={SQL_NULL_DATA,SQL_NO_TOTAL,0,1,3,5,15,17,SQL_NTS};
    for(int op=0;op<OPERATION_COUNT;++op)for(unsigned int i=0;i<sizeof(invalidSizes)/sizeof(invalidSizes[0]);++i)
    {
        Reset(static_cast<Operation>(op));scenario.resultLength=invalidSizes[i];
        Require(Invoke()==-1,"Integer output NULL/truncation/unknown length fails closed");Released();
        if(op==STATUS){Reset(STATUS);scenario.tokenLength=invalidSizes[i];Require(Invoke()==-1,"GUID output must be exactly sixteen bytes");Released();}
        if(op==BY_LOGIN){Reset(BY_LOGIN);scenario.userLength=invalidSizes[i];Require(Invoke()==-1,"User output must be exactly four bytes");Released();}
    }
}
static void TestGuardedLogin()
{
    SYSTEM_INFO info;GetSystemInfo(&info);const SIZE_T size=info.dwPageSize;
    char* allocation=static_cast<char*>(VirtualAlloc(0,size*2,MEM_COMMIT|MEM_RESERVE,PAGE_READWRITE));
    Require(allocation!=0,"Guarded login allocation succeeds");DWORD old=0;
    Require(VirtualProtect(allocation+size,size,PAGE_NOACCESS,&old)!=0,"Login guard page is inaccessible");
    char* input=allocation+size-26;memset(input,'x',26);Reset(BY_LOGIN);
    NoConnection(manager.OfflineSessionStatusByLogin(input,returnedUser));
    input[25]=0;Reset(BY_LOGIN);
    Require(manager.OfflineSessionStatusByLogin(input,returnedUser)==1 && scenario.bindings[0].text.size()==25,
        "Exactly sized char25 input is safe at a no-access boundary");Released();
    Require(VirtualFree(allocation,0,MEM_RELEASE)!=0,"Guarded login allocation released");
}
int main()
{
    Require(sizeof(SQLINTEGER)==4 && sizeof(GUID)==16 && sizeof(SQLLEN)==sizeof(void*),"Actual Windows ODBC ABI across architectures");
    TestSuccessContracts();TestInputAndRange();TestFailures();TestGuardedLogin();
    for(int current=-1;current<=5;++current)for(int next=-1;next<=5;++next)
    {
        const bool expected=(current>=1 && current<=4 && current==next) ||
            (current==1 && (next==2 || next==3)) || (current==2 && next==3) || (current==3 && next==4);
        Require(SourceSqlAdvanceAllowed(current,next)==expected,"Actual extracted SQL transition predicate matches the exact lifecycle");
    }
    Require(SourceSqlAdvanceAllowed(1,3) && !SourceSqlAdvanceAllowed(4,2),
        "Early cancellation/relogin stops preparing1 directly at3; finalsaved4 never reactivates");
    printf("Offline account store actual helpers: PASS (%lu checks), pointer=%u; ODBC mocked, SQL NOT executed\n",
        checks,static_cast<unsigned int>(sizeof(void*)));
    return 0;
}
