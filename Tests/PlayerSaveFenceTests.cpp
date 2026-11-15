#include <windows.h>
#include <map>
#include <set>
#include <vector>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include "../Lib_Client/G-Logic/GLBotSystem/PlayerSaveFence.h"

static unsigned long checks;
static void Check(bool ok,const char* label)
{ ++checks; if(!ok){printf("FAIL %lu: %s\n",checks,label);exit(1);} }

const int DB_OK=0,DB_ERROR=-1,NET_OK=0,NET_ERROR=-1;
const DWORD GAEAID_NULL=0xffffffffUL,NET_DATA_BUFSIZE=4096;
const int NET_MSG_BASE_ZERO=0,NET_MSG_FIELDSVR_CHARCHK_FB=71;
static DWORD clockTick;
static DWORD FakeTick(){return clockTick;}
#define GetTickCount FakeTick
struct NET_MSG_GENERIC { DWORD dwSize; int nType; };
namespace GLMSG {
struct SNETPC_FIELDSVR_CHARCHK_FB {
    NET_MSG_GENERIC nmg;
    DWORD dwUserID,dwGaeaID; bool bExist;
    SNETPC_FIELDSVR_CHARCHK_FB():dwUserID(0),dwGaeaID(0),bExist(true)
    {nmg.dwSize=sizeof(*this);nmg.nType=NET_MSG_FIELDSVR_CHARCHK_FB;}
};
}
struct SCHARDATA2 {
    DWORD user,m_dwCharID; BOOL m_bServerStorage; int m_sSaveMapID,m_sStartMapID,stamp;
    SCHARDATA2():user(0),m_dwCharID(0),m_bServerStorage(TRUE),
        m_sSaveMapID(0),m_sStartMapID(0),stamp(0){}
    DWORD GetUserID()const{return user;}
    void Assign(const SCHARDATA2& other){*this=other;}
};
struct SMAPNODE {bool bInstantMap;};
struct CServer {virtual ~CServer(){}};
struct CFieldServer: CServer {
    std::vector<GLMSG::SNETPC_FIELDSVR_CHARCHK_FB> sent;
    void SendAgent(DWORD,const BYTE* bytes){
        sent.push_back(*(const GLMSG::SNETPC_FIELDSVR_CHARCHK_FB*)bytes);
    }
};
struct FakeDB;
struct CDbAction {
    FakeDB* m_pDbManager;
    CDbAction():m_pDbManager(NULL){}
    virtual ~CDbAction(){}
    virtual int Execute(CServer*)=0;
};
struct CDbActSaveChar: CDbAction {
    DWORD m_dwClient,m_dwGaea; SCHARDATA2 m_sCHARDATA;
    ULONGLONG m_qwPlayerSaveTicket; BOOL m_bPlayerFence; DWORD m_dwRetryAfter;
    CDbActSaveChar(); virtual ~CDbActSaveChar();
    bool SetInfo(DWORD,DWORD,SCHARDATA2*,BOOL=TRUE);
    virtual int Execute(CServer*);
    static void RetryFailedPlayerSave(DWORD);
};
struct CDbActToAgentMsg: CDbAction {
    DWORD m_dwClientID,m_dwPlayerSaveUser; BYTE m_aryMsg[NET_DATA_BUFSIZE];
    void RequirePlayerSave(DWORD user){m_dwPlayerSaveUser=user;}
    CDbActToAgentMsg(); virtual ~CDbActToAgentMsg();
    bool SetMsg(DWORD,NET_MSG_GENERIC*);
    virtual int Execute(CServer*);
};
struct FakeDB {
    bool fail;
    std::vector<CDbAction*> jobs;
    std::vector<SCHARDATA2> writes;
    FakeDB():fail(false){}
    int SaveCharacter(SCHARDATA2* snapshot){
        writes.push_back(*snapshot);return fail?DB_ERROR:DB_OK;
    }
    void AddJob(CDbAction* job){job->m_pDbManager=this;jobs.push_back(job);}
    int DrainOne(CServer* server){
        Check(!jobs.empty(),"queued job exists");
        CDbAction* job=jobs.front();jobs.erase(jobs.begin());
        int result=job->Execute(server);delete job;return result;
    }
};
struct CDebugSet {static void ToFileWithTime(const char*,const char*,...){}};
typedef std::set<DWORD>::iterator PCID_ITER;
static PlayerSave::Directory g_playerSaveFence;
struct GLGaeaServer {
    CRITICAL_SECTION m_CSPCLock; std::set<DWORD> m_reqSaveDBUserID;
    DWORD m_dwMaxClient; void* m_PCArray[64];
    GLGaeaServer():m_dwMaxClient(64){InitializeCriticalSection(&m_CSPCLock);memset(m_PCArray,0,sizeof(m_PCArray));}
    ~GLGaeaServer(){DeleteCriticalSection(&m_CSPCLock);}
    static GLGaeaServer& GetInstance(){static GLGaeaServer instance;return instance;}
    SMAPNODE* FindMapNode(int){return NULL;}
    BOOL FindSaveDBUserID(DWORD);void SetSaveDBUserID(DWORD,BOOL=TRUE);
    BOOL ResetSaveDBUserID(DWORD);
    ULONGLONG BeginPlayerSave(DWORD,DWORD,BOOL);
    BOOL StartPlayerSave(DWORD,ULONGLONG);
    BOOL CompletePlayerSave(DWORD,ULONGLONG,BOOL);
    BOOL RetryPlayerSave(DWORD,ULONGLONG);
    BOOL HasFailedPlayerSave(DWORD,ULONGLONG);
    BOOL IsPlayerJoinBusy(DWORD,DWORD);
};
#include "PlayerSaveFenceUnderTest.inc"

static void Queue(FakeDB& db,DWORD user,int stamp,BOOL storage=TRUE,BOOL human=TRUE)
{
    GLGaeaServer::GetInstance().SetSaveDBUserID(user,human);
    SCHARDATA2 data;data.user=user;data.m_dwCharID=user+1;data.stamp=stamp;data.m_bServerStorage=storage;
    CDbActSaveChar* job=new CDbActSaveChar;
    Check(job->SetInfo(3,7,&data,human),"real SetInfo snapshots");
    db.AddJob(job);
    data.stamp=999999; // retained job is detached from live actor
}
static bool Busy(DWORD user){return GLGaeaServer::GetInstance().FindSaveDBUserID(user)!=FALSE;}
static void Probe(FakeDB& db,CFieldServer& server,DWORD user,DWORD gaea=7)
{
    GLMSG::SNETPC_FIELDSVR_CHARCHK_FB feedback;feedback.dwUserID=user;feedback.dwGaeaID=gaea;feedback.bExist=false;
    CDbActToAgentMsg response;response.SetMsg(0,&feedback.nmg);
    response.Execute(&server);
    (void)db;
}
static void TestDirectory()
{
    for(unsigned int failMask=0;failMask<8;++failMask)
    {
        PlayerSave::Directory d; const DWORD user=1;
        d.Reserve(user);
        PlayerSave::Ticket a=d.Queue(user,8,true);
        d.Reserve(user);
        PlayerSave::Ticket b=d.Queue(user,8,true);
        d.Reserve(user);
        PlayerSave::Ticket c=d.Queue(user,8,true);
        Check(d.Blocked(user),"all snapshots fence account");
        const PlayerSave::Ticket tickets[]={a,b,c};
        for(unsigned int i=0;i<3;++i)
        {
            Check(d.Start(user,tickets[i]),"one physical write begins");
            Check(!d.Start(user,tickets[i]),"duplicate write cannot begin");
            Check(d.Complete(user,tickets[i],(failMask&(1U<<i))==0),"matching completion");
            Check(!d.Complete(user,tickets[i],true),"duplicate success cannot unlock");
            if(i<2)Check(d.Blocked(user),"old snapshot cannot unlock final");
        }
        Check(d.Blocked(user)==((failMask&4)!=0),"latest full coverage determines recovery");
        if(failMask&4)
        {
            Check(d.BeginRetry(user,c),"retry latest snapshot");
            Check(!d.BeginRetry(user,c),"one retry in flight");
            Check(d.Start(user,c)&&d.Complete(user,c,true),"retry success");
            Check(!d.Blocked(user),"only successful retry unlocks");
        }
        d.Retire(user);
        Check(!d.Complete(user,c,true),"retired callback ignored");
        d.Reserve(user);PlayerSave::Ticket next=d.Queue(user,8,true);
        Check(next>c,"no token reuse after retirement");
        Check(!d.Complete(user,c,true)&&d.Blocked(user),"old lifecycle cannot unlock new one");
    }
    PlayerSave::Directory d;d.Reserve(1);
    PlayerSave::Ticket a=d.Queue(1,10,true);
    Check(d.Start(1,a)&&d.Complete(1,a,false),"storage snapshot failure");
    d.Reserve(1);PlayerSave::Ticket b=d.Queue(1,10,false);
    Check(d.Start(1,b)&&d.Complete(1,b,true),"non-storage snapshot succeeds");
    Check(d.Blocked(1),"non-storage cannot cover failed storage");
    d.Reserve(1);PlayerSave::Ticket c=d.Queue(1,11,true);
    Check(d.Start(1,c)&&d.Complete(1,c,true),"different character saved");
    Check(d.Blocked(1),"another character cannot cover failed original");
    d.Reserve(1);PlayerSave::Ticket last=d.Queue(1,10,true);
    Check(d.Start(1,last)&&d.Complete(1,last,true),"original full snapshot saved");
    Check(!d.Blocked(1),"complete original coverage recovers");
}
static void TestRealJobsAndSlowSave()
{
    FakeDB db;CFieldServer server;clockTick=0;
    Queue(db,101,1);Queue(db,101,2);
    Check(db.DrainOne(&server)==NET_OK&&Busy(101),"periodic success cannot release final");
    db.fail=true;clockTick=12000;
    Check(db.DrainOne(&server)==NET_ERROR&&Busy(101),"failed final stays fenced after 10 seconds");
    GLMSG::SNETPC_FIELDSVR_CHARCHK_FB transition;
    CDbActToAgentMsg transfer;transfer.SetMsg(0,&transition.nmg);transfer.RequirePlayerSave(101);
    const size_t beforeTransfer=server.sent.size();
    Check(transfer.Execute(&server)==NET_ERROR&&server.sent.size()==beforeTransfer,
        "failed save also blocks bound map/rebirth transition callback");
    Check(db.writes.back().stamp==2,"immutable final actor snapshot");
    GLGaeaServer::GetInstance().ResetSaveDBUserID(101);
    Check(Busy(101),"legacy reset cannot override failed-save fence");
    Probe(db,server,101);
    Check(server.sent.back().bExist&&db.jobs.empty(),"retry backoff blocks flood");
    clockTick=17001;db.fail=false;
    Probe(db,server,101);
    Check(server.sent.back().bExist&&db.jobs.size()==1,"fresh reply stays busy while retry queued");
    Probe(db,server,101);
    Check(db.jobs.size()==1,"repeated login cannot duplicate retry");
    Check(db.DrainOne(&server)==NET_OK&&!Busy(101),"successful full retry releases fence");
    Probe(db,server,101);
    Check(!server.sent.back().bExist,"fresh post-save response ready");
    GLMSG::SNETPC_FIELDSVR_CHARCHK_FB staleRead;
    staleRead.dwUserID=101;staleRead.dwGaeaID=7;staleRead.bExist=true;
    CDbActToAgentMsg staleResponse;staleResponse.SetMsg(0,&staleRead.nmg);
    staleResponse.Execute(&server);
    Check(server.sent.back().bExist,"pre-commit Agent metadata requires fresh read even after successful save");
    GLGaeaServer::GetInstance().m_PCArray[7]=(void*)1;
    Probe(db,server,101);
    Check(server.sent.back().bExist,"old actor must also be absent");
    GLGaeaServer::GetInstance().m_PCArray[7]=NULL;
}
static void TestNewReservationAndStaleRetry()
{
    FakeDB db;CFieldServer server;clockTick=20;
    Queue(db,201,1);
    GLGaeaServer::GetInstance().SetSaveDBUserID(201);
    Check(db.DrainOne(&server)==NET_OK&&Busy(201),"reservation before final queue is already fenced");
    Queue(db,201,2);db.fail=true;
    Check(db.DrainOne(&server)==NET_ERROR,"retain failed final");
    clockTick=6000;Probe(db,server,201);
    Check(db.jobs.size()==1,"one retained retry queued");
    Queue(db,201,3);
    const size_t before=db.writes.size();db.fail=false;
    Check(db.DrainOne(&server)==NET_ERROR&&db.writes.size()==before,
        "superseded retry rejected BEFORE physical DB write");
    Check(db.DrainOne(&server)==NET_OK&&!Busy(201),"newest snapshot commits");
    Check(db.writes.back().stamp==3,"old retry never overwrites new snapshot");
}
static void TestIsolationAndTickWrap()
{
    FakeDB db;CFieldServer server;clockTick=0xfffffff0UL;
    Queue(db,301,1);db.fail=true;
    Check(db.DrainOne(&server)==NET_ERROR&&Busy(301),"failed account fenced");
    Queue(db,401,1);db.fail=false;
    Check(db.DrainOne(&server)==NET_OK&&!Busy(401)&&Busy(301),"other account independent");
    clockTick=4985;Probe(db,server,301);
    Check(db.jobs.size()==1,"retry deadline supports tick wrap");
    Check(db.DrainOne(&server)==NET_OK&&!Busy(301),"wrapped retry succeeds");
    Queue(db,20000,7,TRUE,FALSE);
    Check(db.DrainOne(&server)==NET_OK&&!Busy(20000),"AI uses legacy path, not player registry");
}
int main()
{
    TestDirectory();TestRealJobsAndSlowSave();TestNewReservationAndStaleRetry();
    TestIsolationAndTickWrap();
    Check(g_failedPlayerSaves.empty(),"successful recoveries release retained snapshots");
    printf("Player save fence: PASS %lu checks; actual job/callback/lock wrappers with fake DB and sockets.\n",checks);
}
