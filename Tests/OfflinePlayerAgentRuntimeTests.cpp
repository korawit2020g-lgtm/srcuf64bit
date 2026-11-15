#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <strsafe.h>
#include <map>
#include <vector>
#include <string>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include "../Lib_Network/s_CLock.h"
#include "../Lib_Network/OfflinePlayerTransportLifetime.h"

static unsigned checks=0;
#define CHECK(x) do { ++checks; if (!(x)) { printf("FAIL %d: %s\n",__LINE__,#x); exit(1); } } while (0)
CLock::CLock() { InitializeCriticalSection(&m_CriticalSection); }
CLock::~CLock() { DeleteCriticalSection(&m_CriticalSection); }
void CLock::LockOn() { EnterCriticalSection(&m_CriticalSection); }
void CLock::LockOff() { LeaveCriticalSection(&m_CriticalSection); }
typedef int EMNET_MSG;
enum { NET_MSG_GCTRL=10000,NET_MSG_BASE=0,NET_MSG_LOGIN_FB=10,NET_OK=0,NET_ERROR=-1,
    DB_OK=0,NET_RESERVED_SLOT=10,NET_DATA_BUFSIZE=1024,FIELDSERVER_MAX=8,MAX_CHANNEL_NUMBER=8,
    SP_MINCOMS=0,SP_TAIWAN=2,SP_CHINA=3,SP_THAILAND=6,SP_GLOBAL=7,
    EM_LOGIN_FB_SUB_SYSTEM=1,EM_LOGIN_FB_SUB_DUP=2,EM_LOGIN_FB_SUB_INCORRECT=3 };
static const DWORD GAEAID_NULL=0xffffffffUL;
struct NET_MSG_GENERIC { DWORD dwSize; EMNET_MSG nType; };
#include "../Lib_Client/G-Logic/GLBotSystem/OfflinePlayerMessages.h"
struct MSG_LIST { DWORD dwClient,bLocalOrigin; char Buffer[NET_DATA_BUFSIZE]; };
struct NET_LOGIN_FEEDBACK_DATA
{ NET_MSG_GENERIC nmg; int nResult; NET_LOGIN_FEEDBACK_DATA() : nResult(0) {} };
struct NET_LOGIN_FEEDBACK_DATA2
{ int nClient,nUserNum; char szUserid[26],szIp[26]; };
static DWORD nowTick=0;
static DWORD FakeTick() { return nowTick; }
static std::vector<std::string> trace;
class CClientManager
{
public:
    struct Identity
    {
        DWORD user,character,gaea,fieldAgent;
        bool online,pass,passing;
        std::string id,ip;
        Identity() : user(100),character(101),gaea(10),fieldAgent(30),
            online(true),pass(true),passing(false),id("player"),ip("127.0.0.1") {}
    };
    std::map<DWORD,Identity> rows;
    unsigned closePipeCalls;
    CClientManager() : closePipeCalls(0) {}
    bool IsOnline(DWORD slot) { return rows.find(slot)!=rows.end() && rows[slot].online; }
    bool IsAccountPass(DWORD slot) { return rows[slot].pass; }
    int GetUserNum(DWORD slot) { return int(rows[slot].user); }
    int GetChaNum(DWORD slot) { return int(rows[slot].character); }
    DWORD GetGaeaID(DWORD slot) { return rows[slot].gaea; }
    DWORD GetSlotFieldAgent(DWORD slot) { return rows[slot].fieldAgent; }
    const char* GetUserID(DWORD slot) { return rows[slot].id.c_str(); }
    const char* GetClientIP(DWORD slot) { return rows[slot].ip.c_str(); }
    void SetAccountPass(DWORD slot,bool value) { rows[slot].pass=value; }
    void SetAccountPassing(DWORD slot,bool value) { rows[slot].passing=value; }
    int GetLoginTime(DWORD) { return 10; }
    int GetChinaGameTime(DWORD) { return 20; }
    int GetChinaOfflineTime(DWORD) { return 30; }
    void CloseField(DWORD);
};
namespace OfflinePlayer { namespace Transport {
class FakeAdapter
{
public:
    struct Endpoint { EndpointKey key; bool frozen,drained,ack,releaseOK;
        Endpoint() : frozen(false),drained(true),ack(false),releaseOK(true) {} };
    std::map<DWORD,Endpoint> endpoints;
    Sequence sequence;
    FakeAdapter() : sequence(0) {}
    EndpointKey Bind(CClientManager* manager,DWORD slot)
    {
        Endpoint value; value.key.manager=manager; value.key.slot=slot; value.key.epoch=++sequence;
        endpoints[slot]=value; return value.key;
    }
    bool CaptureEndpoint(CClientManager* manager,DWORD slot,EndpointKey& key)
    { std::map<DWORD,Endpoint>::iterator i=endpoints.find(slot); key=EndpointKey();
      if(i==endpoints.end() || i->second.key.manager!=manager)return false; key=i->second.key;return true; }
    Endpoint* Find(const EndpointKey& key)
    { std::map<DWORD,Endpoint>::iterator i=endpoints.find(key.slot);
      return i!=endpoints.end() && i->second.key.Same(key) ? &i->second : NULL; }
    bool FreezeRetained(const EndpointKey& key) { Endpoint* value=Find(key); if(!value)return false;value->frozen=true;return true; }
    bool CanRelease(const EndpointKey& key) { Endpoint* value=Find(key);return value && value->frozen && value->drained; }
    bool FinalSaveAcknowledged(const EndpointKey& key) { Endpoint* value=Find(key);if(!value)return false;value->ack=true;return true; }
    bool ReleaseRetained(const EndpointKey& key)
    { Endpoint* value=Find(key);if(!value || !CanRelease(key) || !value->ack || !value->releaseOK)return false;
      trace.push_back(key.slot==15 ? "release-client" : "release-pipe");endpoints.erase(key.slot);return true; }
};
static FakeAdapter fakeAdapter;
static FakeAdapter& SharedAdapter() { return fakeAdapter; }
} }
void CClientManager::CloseField(DWORD slot)
{ ++closePipeCalls; OfflinePlayer::Transport::fakeAdapter.endpoints.erase(slot+64); }
struct NativeID { DWORD dwID; NativeID() : dwID(5) {} };
struct GLCharAG
{
    DWORD m_dwUserID,m_dwCharID,m_dwGaeaID,m_dwClientID,m_dwCurFieldSvr,m_dwNextFieldSvr;
    int m_nChannel;
    NativeID m_sCurMapID;
    GLCharAG() : m_dwUserID(100),m_dwCharID(101),m_dwGaeaID(10),m_dwClientID(15),
        m_dwCurFieldSvr(0),m_dwNextFieldSvr(FIELDSERVER_MAX),m_nChannel(0) {}
    void ResetNextFieldSvr() { m_dwNextFieldSvr=FIELDSERVER_MAX; }
};
typedef GLCharAG* PGLCHARAG;
class GLAgentServer
{
public:
    std::map<DWORD,GLCharAG> actors;
    unsigned drops,replays;
    bool dropOK;
    GLAgentServer() : drops(0),replays(0),dropOK(true) {}
    static GLAgentServer& GetInstance();
    PGLCHARAG GetChar(DWORD actor)
    { std::map<DWORD,GLCharAG>::iterator i=actors.find(actor);return i==actors.end()?NULL:&i->second; }
    PGLCHARAG GetCharID(DWORD character)
    { for(std::map<DWORD,GLCharAG>::iterator i=actors.begin();i!=actors.end();++i)
        if(i->second.m_dwCharID==character)return &i->second;return NULL; }
    HRESULT DropOutPC(DWORD actor)
    { if(!dropOK || !GetChar(actor))return E_FAIL;trace.push_back("actor-gone");++drops;actors.erase(actor);return S_OK; }
    void MsgProcess(NET_MSG_GENERIC*,DWORD,DWORD) { ++replays; }
};
static GLAgentServer fakeWorld;
GLAgentServer& GLAgentServer::GetInstance() { return fakeWorld; }
class COdbcManager
{
public:
    int stage,beginResult,advanceResult,finishResult,characterResult,proof;
    bool statusError,finishCommitOnError;
    unsigned begins,advances,finishes,characterWrites,proofs,logoutMutations,byLoginReads;
    void (*statusHook)();
    void (*proofHook)();
    GUID token;
    COdbcManager() : stage(0),beginResult(1),advanceResult(1),finishResult(1),characterResult(DB_OK),
        proof(100),statusError(false),finishCommitOnError(false),begins(0),advances(0),finishes(0),
        characterWrites(0),proofs(0),logoutMutations(0),byLoginReads(0),statusHook(NULL),proofHook(NULL)
        { ZeroMemory(&token,sizeof(token));token.Data1=1; }
    static COdbcManager* GetInstance();
    int OfflineSessionStatusByLogin(const char*,DWORD& user)
    {++byLoginReads;if(statusHook)statusHook();user=stage>0?100:0;return statusError?-1:stage;}
    int OfflineSessionStatus(DWORD,GUID* output) {*output=token;return statusError?-1:stage;}
    int OfflineSessionStatusToken(DWORD,const GUID& input)
    {return statusError || memcmp(&input,&token,sizeof(token)) ? -1 : stage;}
    int CheckOfflinePlayerReconnectAuth(const char*,const char*,const char*,const char*,int,int,int)
    {++proofs;if(proofHook)proofHook();return proof;}
    int BeginOfflineSession(DWORD,DWORD,const GUID&,DWORD,DWORD,DWORD,DWORD)
    {++begins;if(beginResult==1)stage=1;return beginResult;}
    int AdvanceOfflineSession(DWORD,const GUID&,int next)
    {++advances;if(advanceResult==1)stage=next;return advanceResult;}
    int SetCharacterOffline(int)
    {++characterWrites;trace.push_back("character-offline");return characterResult;}
    int FinishOfflineSession(DWORD,const GUID&,int,int,int)
    {++finishes;trace.push_back("finish");if(stage==0)return 1;
      if(finishResult==1 || finishCommitOnError){stage=0;++logoutMutations;}return finishResult;}
};
static COdbcManager fakeDatabase;
COdbcManager* COdbcManager::GetInstance() {return &fakeDatabase;}
class CConsoleMessage
{public:static CConsoleMessage* GetInstance(){static CConsoleMessage object;return &object;}void Write(const char*,...){} };
class CAgentServer
{
public:
    CClientManager* m_pClientManager;
    int m_nMaxClient,m_nServerGroup,m_nServerNum,m_nServiceProvider;
    unsigned normalCloses,connects,decreased,sessionUpdates;
    bool connectOK;
    std::vector<OfflinePlayer::Control> sent;
    std::vector<int> replies;
    std::vector<MSG_LIST> local;
    explicit CAgentServer(CClientManager& manager) : m_pClientManager(&manager),m_nMaxClient(64),
        m_nServerGroup(0),m_nServerNum(0),m_nServiceProvider(SP_THAILAND),normalCloses(0),connects(0),decreased(0),sessionUpdates(0),connectOK(true) {}
    bool OfflinePlayerBlocks(DWORD);bool OfflinePlayerClose(DWORD);
    bool OfflineLoginCurrent(DWORD,ULONGLONG,const char*,const char*);
    bool TryOfflineLogin(DWORD,const char*,const char*,const char*,const char*,int,int,int,DWORD,ULONGLONG);
    bool ProtectOfflineLoginBack(NET_LOGIN_FEEDBACK_DATA2*);bool ProcessOfflinePlayer(MSG_LIST*);
    void QueueOfflineFieldTransition(NET_MSG_GENERIC*,DWORD,DWORD);
    void OfflinePlayerFrame();void OfflinePlayerStart();void OfflinePlayerDrainShutdown();
    void CloseClient(DWORD slot) {if(!OfflinePlayerClose(slot))++normalCloses;}
    int SendFieldSvr(int,void* message,int)
    {sent.push_back(*static_cast<OfflinePlayer::Control*>(message));return NET_OK;}
    int SendClient(DWORD,void* reply)
    {replies.push_back(static_cast<NET_LOGIN_FEEDBACK_DATA*>(reply)->nResult);return NET_OK;}
    int InsertLocalMsg(int slot,void* generic)
    {MSG_LIST message;message.dwClient=slot;message.bLocalOrigin=TRUE;
     CopyMemory(message.Buffer,generic,static_cast<NET_MSG_GENERIC*>(generic)->dwSize);local.push_back(message);return NET_OK;}
    int ConnectFieldSvr(DWORD client,DWORD,DWORD,int)
    {++connects;if(connectOK)OfflinePlayer::Transport::fakeAdapter.Bind(m_pClientManager,client+64);return connectOK?NET_OK:NET_ERROR;}
    void DecreaseChannelUser(int){++decreased;}void SessionSndSvrCurState(){++sessionUpdates;}
};
#include "OfflineAgentSourceSlotUnderTest.inc"
#define GetTickCount FakeTick
#include "../Lib_Network/OfflinePlayerAgentRuntime.inl"
#undef GetTickCount
using namespace OfflinePlayer;
static void Reset(CClientManager& manager)
{
    OfflineAgentDetail::directory.clear();OfflineAgentDetail::transitions.clear();OfflineAgentDetail::shuttingDown.clear();
    Transport::fakeAdapter=Transport::FakeAdapter();fakeDatabase=COdbcManager();fakeWorld=GLAgentServer();
    trace.clear();nowTick=1000;manager.rows[0]=CClientManager::Identity();manager.rows[15]=CClientManager::Identity();
    manager.rows[16]=CClientManager::Identity();fakeWorld.actors[10]=GLCharAG();
    Transport::fakeAdapter.Bind(&manager,15);Transport::fakeAdapter.Bind(&manager,79);Transport::fakeAdapter.Bind(&manager,16);
}
static Control Wire(DWORD action)
{Control control;control.action=action;control.mode=WIRE_BOT;control.user=100;control.character=101;
 control.field=control.channel=0;control.fieldAgent=30;control.fieldActor=45;control.map=5;
 control.boot=control.generation=1;control.token=fakeDatabase.token;return control;}
static void Send(CAgentServer& server,const Control& control,DWORD source=0,bool local=false)
{MSG_LIST message;message.dwClient=source;message.bLocalOrigin=local;
 CopyMemory(message.Buffer,&control,sizeof(control));CHECK(server.ProcessOfflinePlayer(&message));}
static OfflineAgentDetail::Owner& Owner(CAgentServer& server)
{CHECK(OfflineAgentDetail::directory[&server].find(100)!=OfflineAgentDetail::directory[&server].end());
 return OfflineAgentDetail::directory[&server][100];}
static void Frame(CAgentServer& server) {nowTick+=1000;server.OfflinePlayerFrame();}
static void Prepare(CAgentServer& server) {Send(server,Wire(CONTROL_PREPARE));Frame(server);CHECK(Owner(server).phase==1);}
static ULONGLONG LoginEpoch()
{return Transport::fakeAdapter.endpoints[16].key.epoch;}
static CClientManager* rebindManager=NULL;
static void RebindLoginEndpoint()
{Transport::fakeAdapter.Bind(rebindManager,16);}
static void TestSourceAndOwnerFences()
{
    CClientManager manager;Reset(manager);CAgentServer server(manager);
    Send(server,Wire(CONTROL_PREPARE),15);CHECK(OfflineAgentDetail::directory[&server].empty());
    Send(server,Wire(CONTROL_PREPARE),0,true);CHECK(OfflineAgentDetail::directory[&server].empty());
    Control bad=Wire(CONTROL_PREPARE);bad.token.Data1=0;Send(server,bad);CHECK(OfflineAgentDetail::directory[&server].empty());
    bad=Wire(CONTROL_PREPARE);bad.user=20000;Send(server,bad);CHECK(OfflineAgentDetail::directory[&server].empty());
    bad=Wire(CONTROL_PREPARE);bad.character=102;Send(server,bad);CHECK(OfflineAgentDetail::directory[&server].empty());
    Prepare(server);bad=Wire(CONTROL_STOP);++bad.generation;Send(server,bad);CHECK(!Owner(server).stop);
    Send(server,Wire(CONTROL_SAVED));CHECK(Owner(server).phase==1 && fakeWorld.drops==0);
    Reset(manager);CAgentServer unsupported(manager);unsupported.m_nServiceProvider=SP_GLOBAL;
    Send(unsupported,Wire(CONTROL_PREPARE));
    CHECK(OfflineAgentDetail::directory[&unsupported].empty() &&
        unsupported.sent.back().action==CONTROL_REJECTED);
}
static void TestPreclaimCloseAndAmbiguousClaim()
{
    CClientManager manager;Reset(manager);CAgentServer server(manager);
    Send(server,Wire(CONTROL_PREPARE));CHECK(server.OfflinePlayerClose(15));
    CHECK(!Transport::fakeAdapter.endpoints[15].frozen);
    fakeDatabase.beginResult=0;Frame(server);
    CHECK(OfflineAgentDetail::directory[&server].empty() && server.normalCloses==1);
    CHECK(!Transport::fakeAdapter.endpoints[15].frozen);
    Reset(manager);CAgentServer uncertain(manager);Send(uncertain,Wire(CONTROL_PREPARE));
    fakeDatabase.beginResult=-1;Frame(uncertain);CHECK(Owner(uncertain).phase==0);
    CHECK(uncertain.OfflinePlayerBlocks(15) && uncertain.OfflinePlayerBlocks(79));
    fakeDatabase.beginResult=1;Frame(uncertain);CHECK(Owner(uncertain).phase==1);
}
static void TestReloginAndFullRelease()
{
    CClientManager manager;Reset(manager);CAgentServer server(manager);Prepare(server);
    Send(server,Wire(CONTROL_ARM));CHECK(Owner(server).phase==2);
    Transport::fakeAdapter.endpoints[15].drained=false;Frame(server);CHECK(Owner(server).phase==2);
    Transport::fakeAdapter.endpoints[15].drained=true;Frame(server);CHECK(Owner(server).phase==3);
    CHECK(server.TryOfflineLogin(16,"player","valid","127.0.0.1","",0,0,0,SP_THAILAND,LoginEpoch()));
    CHECK(server.local.size()==1 && fakeDatabase.proofs==1);
    MSG_LIST auth=server.local[0];CHECK(server.ProcessOfflinePlayer(&auth));CHECK(Owner(server).stop);
    Frame(server);CHECK(Owner(server).phase==4 && fakeWorld.drops==0 && fakeDatabase.finishes==0);
    fakeDatabase.stage=4;Send(server,Wire(CONTROL_SAVED));CHECK(Owner(server).phase==5);
    Transport::fakeAdapter.endpoints[79].drained=false;Frame(server);
    CHECK(fakeWorld.drops==0 && fakeDatabase.finishes==0);
    Transport::fakeAdapter.endpoints[79].drained=true;Transport::fakeAdapter.endpoints[79].releaseOK=false;
    fakeDatabase.finishResult=-1;fakeDatabase.finishCommitOnError=true;Frame(server);
    CHECK(Owner(server).removed && Owner(server).characterOffline && Owner(server).phase==5);
    CHECK(fakeWorld.drops==1 && fakeDatabase.logoutMutations==1 && fakeDatabase.stage==0);
    Frame(server);CHECK(Owner(server).phase==6 && Owner(server).clientReleased && !Owner(server).pipeReleased);
    CHECK(fakeWorld.drops==1 && fakeDatabase.logoutMutations==1 && server.decreased==1);
    manager.rows[15].user=999;Transport::fakeAdapter.Bind(&manager,15);
    CHECK(!server.OfflinePlayerBlocks(15) && !server.OfflinePlayerClose(15));
    CHECK(!Transport::fakeAdapter.endpoints[15].frozen);
    Transport::fakeAdapter.endpoints[79].releaseOK=true;Frame(server);
    CHECK(OfflineAgentDetail::directory[&server].empty());
    CHECK(server.decreased==1 && server.sent.back().action==CONTROL_RELEASE);
    CHECK(trace.size()>=5 && trace[0]=="actor-gone" && trace[1]=="character-offline" && trace[2]=="finish");
    Send(server,Wire(CONTROL_SAVED));CHECK(server.sent.back().action==CONTROL_RELEASE);
}
static void TestAuthenticationAndEpochFences()
{
    CClientManager manager;Reset(manager);CAgentServer server(manager);Prepare(server);
    fakeDatabase.proof=999;
    CHECK(server.TryOfflineLogin(16,"player","wrong","127.0.0.1","",0,0,0,SP_THAILAND,LoginEpoch()));
    MSG_LIST auth=server.local.back();CHECK(server.ProcessOfflinePlayer(&auth));CHECK(!Owner(server).stop);
    fakeDatabase.proof=100;server.TryOfflineLogin(16,"player","valid","127.0.0.1","",0,0,0,SP_THAILAND,LoginEpoch());
    auth=server.local.back();Transport::fakeAdapter.Bind(&manager,16);
    CHECK(server.ProcessOfflinePlayer(&auth) && !Owner(server).stop);
    server.TryOfflineLogin(16,"player","valid","127.0.0.1","",0,0,0,SP_THAILAND,LoginEpoch());auth=server.local.back();
    auth.bLocalOrigin=FALSE;CHECK(server.ProcessOfflinePlayer(&auth) && !Owner(server).stop);
    auth.bLocalOrigin=TRUE;
    reinterpret_cast<AuthResult*>(auth.Buffer)->token.Data1=2;
    CHECK(server.ProcessOfflinePlayer(&auth) && !Owner(server).stop);
    const unsigned proofs=fakeDatabase.proofs;
    server.TryOfflineLogin(16,"player","valid","127.0.0.1","",0,0,0,SP_GLOBAL,LoginEpoch());
    CHECK(fakeDatabase.proofs==proofs);auth=server.local.back();
    CHECK(server.ProcessOfflinePlayer(&auth) && !Owner(server).stop);
    NET_LOGIN_FEEDBACK_DATA2 legacy={0};legacy.nClient=16;legacy.nUserNum=100;
    StringCchCopyA(legacy.szUserid,26,"player");StringCchCopyA(legacy.szIp,26,"127.0.0.1");
    CHECK(server.ProtectOfflineLoginBack(&legacy) && !Owner(server).stop);
    fakeDatabase.statusError=true;
    CHECK(server.TryOfflineLogin(16,"player","valid","127.0.0.1","",0,0,0,SP_THAILAND,LoginEpoch()));
    CHECK(!Owner(server).stop);fakeDatabase.statusError=false;fakeDatabase.stage=0;
    CHECK(!server.TryOfflineLogin(16,"player","valid","127.0.0.1","",0,0,0,SP_THAILAND,LoginEpoch()));
}
static void TestBirthEpochAndInFlightSqlFences()
{
    CClientManager manager;Reset(manager);CAgentServer server(manager);Prepare(server);
    rebindManager=&manager;
    const ULONGLONG birthEpoch=LoginEpoch();
    CHECK(server.OfflineLoginCurrent(16,birthEpoch,"player","127.0.0.1"));
    CHECK(!server.OfflineLoginCurrent(16,0,"player","127.0.0.1"));
    CHECK(!server.OfflineLoginCurrent(16,birthEpoch,"other","127.0.0.1"));
    CHECK(!server.OfflineLoginCurrent(16,birthEpoch,"player","127.0.0.2"));
    CHECK(!server.OfflineLoginCurrent(64,birthEpoch,"player","127.0.0.1"));
    manager.rows[16].online=false;
    CHECK(!server.OfflineLoginCurrent(16,birthEpoch,"player","127.0.0.1"));
    manager.rows[16].online=true;
    // A queued DB job belongs to its original connection, even if the slot,
    // account and source IP are identical after accept/reuse.
    RebindLoginEndpoint();CHECK(LoginEpoch()!=birthEpoch);
    CHECK(server.TryOfflineLogin(16,"player","valid","127.0.0.1","",0,0,0,SP_THAILAND,birthEpoch));
    CHECK(fakeDatabase.byLoginReads==0 && fakeDatabase.proofs==0 && server.local.empty());
    CHECK(!Owner(server).stop);

    Reset(manager);Prepare(server);fakeDatabase.statusHook=RebindLoginEndpoint;
    const ULONGLONG beforeStatus=LoginEpoch();
    CHECK(server.TryOfflineLogin(16,"player","valid","127.0.0.1","",0,0,0,SP_THAILAND,beforeStatus));
    CHECK(fakeDatabase.byLoginReads==1 && fakeDatabase.proofs==0 && server.local.empty());
    CHECK(!Owner(server).stop);

    Reset(manager);Prepare(server);fakeDatabase.proofHook=RebindLoginEndpoint;
    const ULONGLONG beforeProof=LoginEpoch();
    CHECK(server.TryOfflineLogin(16,"player","valid","127.0.0.1","",0,0,0,SP_THAILAND,beforeProof));
    CHECK(fakeDatabase.byLoginReads==1 && fakeDatabase.proofs==1 && server.local.empty());
    CHECK(!Owner(server).stop);

    // Proven SQL absence permits legacy verification only for the same endpoint.
    Reset(manager);Prepare(server);fakeDatabase.stage=0;fakeDatabase.statusHook=RebindLoginEndpoint;
    const ULONGLONG beforeAbsent=LoginEpoch();
    CHECK(server.TryOfflineLogin(16,"player","valid","127.0.0.1","",0,0,0,SP_THAILAND,beforeAbsent));
    CHECK(fakeDatabase.byLoginReads==1 && fakeDatabase.proofs==0 && server.local.empty());
    CHECK(!Owner(server).stop);
    rebindManager=NULL;
}
static void TestTransitionEpochAndNoEarlyReuse()
{
    CClientManager manager;Reset(manager);CAgentServer server(manager);
    fakeWorld.actors[10].m_dwNextFieldSvr=1;
    NET_MSG_GENERIC message={sizeof(message),123};
    server.QueueOfflineFieldTransition(&message,15,10);
    // Model an old dedicated pipe still carrying completions after close.
    Transport::fakeAdapter.Bind(&manager,79);Frame(server);CHECK(server.connects==0);
    Transport::fakeAdapter.endpoints.erase(79);Frame(server);
    CHECK(server.connects==1 && fakeWorld.replays==1);
    CHECK(OfflineAgentDetail::transitions[&server].empty());
    fakeWorld.actors[10].m_dwNextFieldSvr=2;server.QueueOfflineFieldTransition(&message,15,10);
    Transport::fakeAdapter.Bind(&manager,15);Frame(server);
    CHECK(server.connects==1 && OfflineAgentDetail::transitions[&server].empty());
    server.OfflinePlayerDrainShutdown();
    Control control=Wire(CONTROL_PREPARE);Send(server,control);
    CHECK(OfflineAgentDetail::directory[&server].empty() && server.sent.back().action==CONTROL_REJECTED);
}
int main()
{
    TestSourceAndOwnerFences();TestPreclaimCloseAndAmbiguousClaim();TestReloginAndFullRelease();
    TestAuthenticationAndEpochFences();TestBirthEpochAndInFlightSqlFences();TestTransitionEpochAndNoEarlyReuse();
    printf("Offline Agent runtime: PASS (%u checks), pointer=%u; exact runtime/wire, fake SQL/transport/actor boundaries\n",checks,unsigned(sizeof(void*)));
    return 0;
}
