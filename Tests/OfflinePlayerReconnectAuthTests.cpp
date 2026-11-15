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

#define DB_ERROR -1
static unsigned long checks=0;
static void Require(bool condition, const char* message)
{
    ++checks;
    if (!condition) { fprintf(stderr,"FAIL: %s\n",message); exit(1); }
}

struct ODBC_STMT { SQLHSTMT hStmt; };
struct RecordedBinding
{
    SQLUSMALLINT number;
    SQLSMALLINT direction, valueType, parameterType, scale;
    SQLULEN width;
    SQLPOINTER value;
    SQLLEN capacity, length;
    SQLLEN* indicator;
    std::string text;
    SQLINTEGER integer;
    RecordedBinding() : number(0),direction(0),valueType(0),parameterType(0),scale(0),
        width(0),value(0),capacity(0),length(0),indicator(0),integer(0) {}
};
struct Scenario
{
    SQLRETURN prepare,execute,close,reset,bind[8];
    std::vector<SQLRETURN> more;
    std::vector<int> events;
    std::vector<RecordedBinding> bindings;
    SQLINTEGER output,earlyOutput;
    SQLLEN outputLength;
    bool available,validHandle,publish,early;
    unsigned int acquired,freed,prepares,executes,moreCalls,closes,resets;
    Scenario() : prepare(SQL_SUCCESS),execute(SQL_SUCCESS),close(SQL_SUCCESS),reset(SQL_SUCCESS),
        output(20001),earlyOutput(9),outputLength(sizeof(SQLINTEGER)),available(true),
        validHandle(true),publish(true),early(false),acquired(0),freed(0),prepares(0),
        executes(0),moreCalls(0),closes(0),resets(0)
    { for (unsigned int i=0;i<8;++i) bind[i]=SQL_SUCCESS; more.push_back(SQL_NO_DATA); }
};
static Scenario scenario;
enum { EVENT_ACQUIRE=1,EVENT_PREPARE,EVENT_BIND,EVENT_EXECUTE,EVENT_MORE,
    EVENT_CLOSE,EVENT_RESET,EVENT_FREE };

class TestUserDB
{
    ODBC_STMT connection_;
public:
    ODBC_STMT* GetConnection()
    {
        ++scenario.acquired; scenario.events.push_back(EVENT_ACQUIRE);
        connection_.hStmt=scenario.validHandle ? reinterpret_cast<SQLHSTMT>(&scenario) : SQL_NULL_HSTMT;
        return scenario.available ? &connection_ : 0;
    }
    void FreeConnection(ODBC_STMT* connection)
    {
        Require(connection==&connection_,"Only the acquired connection is released");
        Require(scenario.freed==0,"Connection is released exactly once");
        if (scenario.validHandle)
        {
            Require(scenario.closes==1 && scenario.resets==1,"Close and parameter reset precede release");
            Require(scenario.events.size()>=2 && scenario.events[scenario.events.size()-1]==EVENT_RESET &&
                scenario.events[scenario.events.size()-2]==EVENT_CLOSE,"Cleanup order is close, reset, release");
            if (scenario.reset==SQL_SUCCESS)
            {
                for (size_t i=0;i<scenario.bindings.size();++i)
                    Require(!scenario.bindings[i].value && !scenario.bindings[i].indicator,
                        "Successful reset detaches buffers before connection release");
            }
        }
        // Match today's real supervisor: FreeConnection physically destroys
        // the statement/connection, including when reset itself failed.
        for (size_t i=0;i<scenario.bindings.size();++i)
        { scenario.bindings[i].value=0; scenario.bindings[i].indicator=0; }
        ++scenario.freed; scenario.events.push_back(EVENT_FREE);
    }
};
class COdbcManager
{
public:
    TestUserDB* m_pUserDB;
    explicit COdbcManager(TestUserDB* db) : m_pUserDB(db) {}
    int CheckOfflinePlayerReconnectAuth(const char*,const char*,const char*,const char*,int,int,int);
};

static void CheckStatement(SQLHSTMT statement)
{ Require(statement==reinterpret_cast<SQLHSTMT>(&scenario),"Correct statement handle"); }
static SQLRETURN FakePrepare(SQLHSTMT statement,SQLCHAR* text,SQLINTEGER size)
{
    CheckStatement(statement); ++scenario.prepares; scenario.events.push_back(EVENT_PREPARE);
    Require(size==SQL_NTS,"SQL statement is NUL terminated");
    Require(strcmp(reinterpret_cast<const char*>(text),
        "{call dbo.sp_OfflinePlayerReconnectAuth(?,?,?,?,?,?,?,?)}")==0,
        "Only the literal eight-placeholder proof procedure is prepared");
    return scenario.prepare;
}
static SQLRETURN FakeBind(SQLHSTMT statement,SQLUSMALLINT number,SQLSMALLINT direction,
    SQLSMALLINT valueType,SQLSMALLINT parameterType,SQLULEN width,SQLSMALLINT scale,
    SQLPOINTER value,SQLLEN capacity,SQLLEN* indicator)
{
    CheckStatement(statement); scenario.events.push_back(EVENT_BIND);
    Require(number>=1 && number<=8 && number==scenario.bindings.size()+1,
        "Bindings are ordered exactly one through eight");
    Require(value!=0 && indicator!=0,"Every parameter has a real buffer and pointer-sized indicator");
    RecordedBinding record;
    record.number=number; record.direction=direction; record.valueType=valueType;
    record.parameterType=parameterType; record.width=width; record.scale=scale;
    record.value=value; record.capacity=capacity; record.indicator=indicator; record.length=*indicator;
    if (direction==SQL_PARAM_INPUT && valueType==SQL_C_CHAR)
    {
        Require(*indicator>=0 && static_cast<SQLULEN>(*indicator)<=width,"No bound input exceeds SQL width");
        Require(capacity==static_cast<SQLLEN>(width+1),"Character buffer includes exactly one NUL byte");
        record.text.assign(static_cast<const char*>(value),static_cast<size_t>(*indicator));
        Require(static_cast<const char*>(value)[*indicator]==0,"Explicit byte length agrees with NUL terminator");
    }
    if (direction==SQL_PARAM_INPUT && valueType==SQL_C_SLONG)
    {
        Require(capacity==sizeof(SQLINTEGER) && *indicator==sizeof(SQLINTEGER),
            "Integer input has exact four-byte buffer and indicator");
        record.integer=*static_cast<SQLINTEGER*>(value);
    }
    scenario.bindings.push_back(record);
    return scenario.bind[number-1];
}
static void PublishOutput(SQLINTEGER value,SQLLEN length)
{
    Require(scenario.bindings.size()==8,"Output is not touched before it has been bound");
    RecordedBinding& output=scenario.bindings[7];
    Require(output.capacity==sizeof(SQLINTEGER) && output.direction==SQL_PARAM_OUTPUT,
        "Output buffer is a four-byte integer");
    *static_cast<SQLINTEGER*>(output.value)=value;
    *output.indicator=length;
}
static SQLRETURN FakeExecute(SQLHSTMT statement)
{
    CheckStatement(statement); ++scenario.executes; scenario.events.push_back(EVENT_EXECUTE);
    Require(scenario.bindings.size()==8,"Execution starts only after all eight binds succeed");
    if (scenario.early) PublishOutput(scenario.earlyOutput,sizeof(SQLINTEGER));
    return scenario.execute;
}
static SQLRETURN FakeMore(SQLHSTMT statement)
{
    CheckStatement(statement); scenario.events.push_back(EVENT_MORE);
    const unsigned int index=scenario.moreCalls++;
    const SQLRETURN result=index<scenario.more.size() ? scenario.more[index] : SQL_ERROR;
    if (result==SQL_NO_DATA && scenario.publish) PublishOutput(scenario.output,scenario.outputLength);
    return result;
}
static SQLRETURN FakeFreeStmt(SQLHSTMT statement,SQLUSMALLINT option)
{
    CheckStatement(statement);
    if (option==SQL_CLOSE)
    {
        ++scenario.closes; scenario.events.push_back(EVENT_CLOSE); return scenario.close;
    }
    Require(option==SQL_RESET_PARAMS,"Only cursor close and parameter reset are used");
    ++scenario.resets; scenario.events.push_back(EVENT_RESET);
    // A successful reset detaches all stack pointers before connection release.
    if (scenario.reset==SQL_SUCCESS)
    {
        for (size_t i=0;i<scenario.bindings.size();++i)
        { scenario.bindings[i].value=0; scenario.bindings[i].indicator=0; }
    }
    return scenario.reset;
}

#define SQLPrepareA FakePrepare
#define SQLBindParameter FakeBind
#define SQLExecute FakeExecute
#define SQLMoreResults FakeMore
#define SQLFreeStmt FakeFreeStmt
#include "OfflinePlayerReconnectAuth.inl"
#undef SQLPrepareA
#undef SQLBindParameter
#undef SQLExecute
#undef SQLMoreResults
#undef SQLFreeStmt

static TestUserDB userDB;
static COdbcManager manager(&userDB);
static void Reset() { scenario=Scenario(); manager.m_pUserDB=&userDB; }
static int Invoke()
{ return manager.CheckOfflinePlayerReconnectAuth("sample-user","sample-pass","127.0.0.1","123456",9,1,0); }
static void CheckReleased()
{
    Require(scenario.acquired==1 && scenario.freed==1,"Acquired connection is always released");
    Require(!scenario.events.empty() && scenario.events[scenario.events.size()-1]==EVENT_FREE,
        "Release is the last database action");
    for (size_t i=0;i<scenario.bindings.size();++i)
        Require(!scenario.bindings[i].value && !scenario.bindings[i].indicator,
            "No stack binding survives reset");
}
static void CheckBindingContract()
{
    Require(scenario.prepares==1 && scenario.executes==1 && scenario.bindings.size()==8,
        "One prepared call and all eight bindings");
    const SQLSMALLINT expectedTypes[8]={SQL_CHAR,SQL_CHAR,SQL_CHAR,SQL_INTEGER,SQL_INTEGER,
        SQL_VARCHAR,SQL_VARCHAR,SQL_INTEGER};
    const SQLULEN expectedWidths[8]={25,25,25,10,10,6,2,10};
    for (unsigned int i=0;i<8;++i)
    {
        const RecordedBinding& binding=scenario.bindings[i];
        Require(binding.direction==(i==7 ? SQL_PARAM_OUTPUT : SQL_PARAM_INPUT),"Correct parameter direction");
        Require(binding.valueType==((i==3 || i==4 || i==7) ? SQL_C_SLONG : SQL_C_CHAR),
            "Correct C parameter type");
        Require(binding.parameterType==expectedTypes[i] && binding.width==expectedWidths[i] && binding.scale==0,
            "Exact SQL parameter type, width, and zero scale");
    }
    Require(scenario.bindings[3].integer==1 && scenario.bindings[4].integer==0,"Group and server retain order");
    Require(scenario.bindings[7].length==SQL_NULL_DATA,"Output starts as unknown/NULL");
}

static void TestSuccessAndDenial()
{
    const SQLINTEGER outputs[]={0,1,20000,20499,INT_MAX};
    for (unsigned int i=0;i<sizeof(outputs)/sizeof(outputs[0]);++i)
    {
        Reset(); scenario.output=outputs[i];
        Require(Invoke()==outputs[i],"Only explicit zero or authenticated positive int is returned");
        Require(scenario.moreCalls==1,"Output is read only after terminal drain");
        CheckBindingContract(); CheckReleased();
    }
    Reset(); scenario.early=true; scenario.earlyOutput=111; scenario.output=222;
    scenario.more.clear(); scenario.more.push_back(SQL_SUCCESS); scenario.more.push_back(SQL_SUCCESS);
    scenario.more.push_back(SQL_NO_DATA);
    Require(Invoke()==222,"Provisional output before SQLMoreResults is not accepted");
    Require(scenario.moreCalls==3,"All intermediate results are drained"); CheckReleased();
    Reset(); scenario.publish=false;
    Require(Invoke()==DB_ERROR,"Missing output publication is not an explicit denial"); CheckReleased();
    Reset(); scenario.more.assign(63,SQL_SUCCESS); scenario.more.push_back(SQL_NO_DATA);
    Require(Invoke()==20001 && scenario.moreCalls==64,"Bounded final terminal result is accepted"); CheckReleased();
    Reset(); scenario.more.assign(64,SQL_SUCCESS); scenario.more.push_back(SQL_NO_DATA);
    scenario.early=true;
    Require(Invoke()==DB_ERROR && scenario.moreCalls==64,"Excessive results fail closed without trusting early output");
    CheckReleased();
}
static void TestBoundDataAndSpaces()
{
    Reset();
    Require(manager.CheckOfflinePlayerReconnectAuth("  x';--  ","  p' ;  "," ip with spaces "," '9  ",99,1,0)==20001,
        "Punctuation remains bound data");
    Require(scenario.bindings[0].text=="x';--" && scenario.bindings[1].text=="p' ;",
        "Only leading/trailing ASCII spaces are trimmed; apostrophes are not SQL-escaped");
    Require(scenario.bindings[2].text==" ip with spaces " && scenario.bindings[5].text=="'9" &&
        scenario.bindings[6].text=="99","IP is untrimmed, proof trimmed, index encoded in varchar2");
    CheckBindingContract(); CheckReleased();
    Reset();
    Require(manager.CheckOfflinePlayerReconnectAuth("\tID\t","\tPASS\t","x","\t1\t",0,0,INT_MAX)==20001,
        "Non-space bytes remain valid bound bytes");
    Require(scenario.bindings[0].text=="\tID\t" && scenario.bindings[1].text=="\tPASS\t" &&
        scenario.bindings[5].text=="\t1\t" && scenario.bindings[6].text=="0",
        "Tabs are not trimmed and index zero uses one digit");
    Require(scenario.bindings[3].integer==0 && scenario.bindings[4].integer==INT_MAX,
        "Integer boundary values are not narrowed"); CheckReleased();
    Reset();
    const char legacyID[]={' ',static_cast<char>(0xa1),static_cast<char>(0xc2),' ',0};
    Require(manager.CheckOfflinePlayerReconnectAuth(legacyID,"pass","ip","      ",9,1,0)==20001,
        "Legacy codepage bytes are not recoded");
    Require(scenario.bindings[0].text.size()==2 &&
        static_cast<unsigned char>(scenario.bindings[0].text[0])==0xa1 &&
        static_cast<unsigned char>(scenario.bindings[0].text[1])==0xc2,"Exact non-ASCII bytes are preserved");
    Require(scenario.bindings[5].text.empty(),"All-space proof becomes empty but is not locally rejected"); CheckReleased();
    for (int index=0;index<100;++index)
    {
        Reset(); Require(manager.CheckOfflinePlayerReconnectAuth("id","pass","ip","",index,1,0)==20001,
            "Every permitted numeric dynamic-password index binds");
        char expected[3]={0};
        if (index>=10) { expected[0]=static_cast<char>('0'+index/10); expected[1]=static_cast<char>('0'+index%10); }
        else expected[0]=static_cast<char>('0'+index);
        Require(scenario.bindings[6].text==expected,"Numeric index retains its exact decimal value"); CheckReleased();
    }
    for (unsigned int length=1;length<=25;++length)
    {
        const std::string value(length,'A'); Reset();
        Require(manager.CheckOfflinePlayerReconnectAuth(value.c_str(),value.c_str(),value.c_str(),"123456",9,1,0)==20001,
            "Every nonempty char25 boundary length is accepted without padding/truncation");
        Require(scenario.bindings[0].text==value && scenario.bindings[1].text==value &&
            scenario.bindings[2].text==value,"Exact char25 payload lengths survive binding"); CheckReleased();
    }
    for (unsigned int length=0;length<=6;++length)
    {
        const std::string value(length,'7'); Reset();
        Require(manager.CheckOfflinePlayerReconnectAuth("id","pass","ip",value.c_str(),9,1,0)==20001,
            "Every varchar6 proof length including empty is accepted");
        Require(scenario.bindings[5].text==value,"Exact proof length survives binding"); CheckReleased();
    }
}
static void RequireInvalid(const char* id,const char* pass,const char* ip,const char* proof,
    int index,int group,int server)
{
    Reset();
    Require(manager.CheckOfflinePlayerReconnectAuth(id,pass,ip,proof,index,group,server)==DB_ERROR,
        "Invalid request is not authenticated or misreported as explicit SQL denial");
    Require(scenario.acquired==0 && scenario.freed==0 && scenario.bindings.empty(),
        "Invalid input never obtains a connection");
}
static void TestInputValidation()
{
    RequireInvalid(0,"pass","ip","",9,1,0); RequireInvalid("id",0,"ip","",9,1,0);
    RequireInvalid("id","pass",0,"",9,1,0); RequireInvalid("id","pass","ip",0,9,1,0);
    RequireInvalid("","pass","ip","",9,1,0); RequireInvalid("id","","ip","",9,1,0);
    RequireInvalid("id","pass","","",9,1,0); RequireInvalid("   ","pass","ip","",9,1,0);
    RequireInvalid("id","   ","ip","",9,1,0);
    const std::string tooLong(26,'A');
    RequireInvalid(tooLong.c_str(),"pass","ip","",9,1,0);
    RequireInvalid("id",tooLong.c_str(),"ip","",9,1,0);
    RequireInvalid("id","pass",tooLong.c_str(),"",9,1,0);
    RequireInvalid("id","pass","ip","1234567",9,1,0);
    RequireInvalid("id","pass","ip","",-1,1,0); RequireInvalid("id","pass","ip","",100,1,0);
    RequireInvalid("id","pass","ip","",INT_MAX,1,0);
    RequireInvalid("id","pass","ip","",9,-1,0); RequireInvalid("id","pass","ip","",9,1,-1);
    RequireInvalid("id","pass","ip","",INT_MIN,1,0);
    RequireInvalid("id","pass","ip","",9,INT_MIN,0); RequireInvalid("id","pass","ip","",9,1,INT_MIN);
    Reset(); manager.m_pUserDB=0;
    Require(Invoke()==DB_ERROR && scenario.acquired==0,"Missing account DB fails before dereferencing it");
    Reset(); scenario.available=false;
    Require(Invoke()==DB_ERROR && scenario.acquired==1 && scenario.freed==0,"No connection fails closed without fake release");
    Reset(); scenario.validHandle=false;
    Require(Invoke()==DB_ERROR && scenario.prepares==0 && scenario.closes==0 && scenario.resets==0,
        "Invalid statement handle is never used"); CheckReleased();
}
static void TestOdbcFailures()
{
    const SQLRETURN failures[]={SQL_ERROR,SQL_INVALID_HANDLE,SQL_SUCCESS_WITH_INFO,SQL_NO_DATA,
        SQL_STILL_EXECUTING,SQL_NEED_DATA,static_cast<SQLRETURN>(12345)};
    for (unsigned int i=0;i<sizeof(failures)/sizeof(failures[0]);++i)
    {
        Reset(); scenario.prepare=failures[i];
        Require(Invoke()==DB_ERROR && scenario.bindings.empty() && scenario.executes==0,
            "Every non-success prepare status fails closed"); CheckReleased();
        for (unsigned int binding=0;binding<8;++binding)
        {
            Reset(); scenario.bind[binding]=failures[i];
            Require(Invoke()==DB_ERROR && scenario.bindings.size()==binding+1 && scenario.executes==0,
                "Every non-success bind stops execution and resets partial bindings"); CheckReleased();
        }
        Reset(); scenario.execute=failures[i]; scenario.early=true;
        Require(Invoke()==DB_ERROR && scenario.moreCalls==0,"Every non-success execute status ignores provisional output");
        CheckReleased();
        if (failures[i]!=SQL_NO_DATA)
        {
            Reset(); scenario.more[0]=failures[i]; scenario.early=true;
            Require(Invoke()==DB_ERROR,"Every nonterminal/warning/unknown result status fails closed"); CheckReleased();
            Reset(); scenario.more.clear(); scenario.more.push_back(SQL_SUCCESS); scenario.more.push_back(failures[i]);
            scenario.early=true;
            Require(Invoke()==DB_ERROR && scenario.moreCalls==2,"A later drain failure does not expose early output"); CheckReleased();
        }
        Reset(); scenario.close=failures[i];
        Require(Invoke()==DB_ERROR && scenario.resets==1,"Close failure still resets parameters and rejects result"); CheckReleased();
        Reset(); scenario.reset=failures[i];
        Require(Invoke()==DB_ERROR,"Reset warning or failure rejects result before physical connection destruction"); CheckReleased();
    }
    const SQLLEN lengths[]={SQL_NULL_DATA,0,1,3,5,SQL_NO_TOTAL,SQL_NTS,2147483647};
    for (unsigned int i=0;i<sizeof(lengths)/sizeof(lengths[0]);++i)
    {
        Reset(); scenario.outputLength=lengths[i];
        Require(Invoke()==DB_ERROR,"NULL, truncation, unknown, and non-four-byte output indicators are rejected"); CheckReleased();
    }
    const SQLINTEGER invalidValues[]={-1,-2,INT_MIN};
    for (unsigned int i=0;i<sizeof(invalidValues)/sizeof(invalidValues[0]);++i)
    {
        Reset(); scenario.output=invalidValues[i];
        Require(Invoke()==DB_ERROR,"Negative output cannot be an authenticated account or explicit denial"); CheckReleased();
    }
}
static void TestGuardedInputBounds()
{
    SYSTEM_INFO info; GetSystemInfo(&info);
    const SIZE_T page=info.dwPageSize;
    char* allocation=static_cast<char*>(VirtualAlloc(0,page*2,MEM_RESERVE|MEM_COMMIT,PAGE_READWRITE));
    Require(allocation!=0,"Guarded input allocation succeeds");
    DWORD previous=0;
    Require(VirtualProtect(allocation+page,page,PAGE_NOACCESS,&previous)!=0,"Second input page is inaccessible");
    for (unsigned int parameter=0;parameter<4;++parameter)
    {
        const unsigned int maximum=parameter==3 ? 6 : 25;
        char* input=allocation+page-(maximum+1);
        memset(input,'A',maximum+1);
        const char* values[4]={"id","pass","ip","proof"}; values[parameter]=input;
        RequireInvalid(values[0],values[1],values[2],values[3],9,1,0);
        input[maximum]=0; Reset();
        Require(manager.CheckOfflinePlayerReconnectAuth(values[0],values[1],values[2],values[3],9,1,0)==20001,
            "Max-sized NUL-terminated input is read only inside its exact allocation"); CheckReleased();
    }
    Require(VirtualFree(allocation,0,MEM_RELEASE)!=0,"Guarded input allocation is released");
}
int main()
{
    Require(sizeof(SQLINTEGER)==4 && sizeof(SQLLEN)==sizeof(void*),"Actual ODBC integer/indicator ABI matches architecture");
    TestSuccessAndDenial(); TestBoundDataAndSpaces(); TestInputValidation();
    TestOdbcFailures(); TestGuardedInputBounds();
    printf("PASS: %lu checks; actual reconnect proof member implementation; %u-bit ODBC ABI; no live database\n",
        checks,static_cast<unsigned int>(sizeof(void*)*8));
    return 0;
}
