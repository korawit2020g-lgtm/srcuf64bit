#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h>
#include <map>
#include <vector>
#include "../Lib_Client/G-Logic/RanLife/RanLifeAdmissionPolicy.h"
#include "../Lib_Client/G-Logic/RanLife/RanLifeRestore.h"
#include "../Lib_Client/G-Logic/RanLife/RanLifeMode.h"
#include "../Lib_Client/G-Logic/RanLife/RanLifeVirtualSession.h"
#include "AdmissionVirtualRegistryUnderTest.inc"

typedef unsigned int DWORD;
typedef int BOOL;
typedef __int64 LONGLONG;
enum { FALSE=0,TRUE=1,DB_OK=0,DB_ERROR=-1 };
static DWORD nowTick=0;
static DWORD GetTickCount() { return nowTick; }
static unsigned long checks=0;
#define CHECK(value) do { ++checks; if (!(value)) { \
    printf("FAIL line %d: %s\n",__LINE__,#value); exit(1); } } while (0)

struct SRANLIFE_DBDESIRED
{
    DWORD dwUserNum,dwCharNum,dwMode,dwMapID,dwRadius,dwFieldServerID,dwChannel;
    BOOL bActive;
    LONGLONG llRevision;
    SRANLIFE_DBDESIRED() : dwUserNum(0),dwCharNum(0),dwMode(0),dwMapID(0),
        dwRadius(0),dwFieldServerID(0),dwChannel(0),bActive(FALSE),llRevision(0) {}
};
struct SNATIVEID
{
    DWORD dwID;
    explicit SNATIVEID(DWORD value=0) : dwID(value) {}
};
class COdbcManager
{
public:
    std::map<DWORD,SRANLIFE_DBDESIRED> rows;
    bool listOK,getOK;
    DWORD listReads,keyReads;
    COdbcManager() : listOK(true),getOK(true),listReads(0),keyReads(0) {}
    static COdbcManager* GetInstance();
    int ListRanLifeDesiredStates(std::vector<SRANLIFE_DBDESIRED>& output)
    {
        ++listReads; output.clear(); if (!listOK) return DB_ERROR;
        for (std::map<DWORD,SRANLIFE_DBDESIRED>::const_iterator i=rows.begin();i!=rows.end();++i)
            output.push_back(i->second);
        return DB_OK;
    }
    int GetRanLifeDesiredState(DWORD user,SRANLIFE_DBDESIRED& output)
    {
        ++keyReads;
        std::map<DWORD,SRANLIFE_DBDESIRED>::const_iterator i=rows.find(user);
        if (!getOK || i==rows.end()) return DB_ERROR;
        output=i->second; return DB_OK;
    }
};
static COdbcManager fakeDB;
COdbcManager* COdbcManager::GetInstance() { return &fakeDB; }
class CConsoleMessage
{
public:
    static CConsoleMessage* GetInstance() { static CConsoleMessage object; return &object; }
    void Write(const char*,...) {}
};

struct GLChar
{
    DWORD user;
    SNATIVEID m_sMapID;
    bool persistent;
    GLChar() : user(0),persistent(true) {}
    bool IsRanLifePersistent() const { return persistent; }
    DWORD GetRanLifeUserNum() const { return user; }
};
typedef GLChar* PGLCHAR;
class GLGaeaServer
{
public:
    std::map<DWORD,GLChar> actors;
    std::map<DWORD,RanLife::HuntDeployment> deployments;
    std::vector<DWORD> attemptTimes,createTimes;
    DWORD creates,unloads,loadAllowedAfter;
    bool stopping,loadOK,unloadOK,linkUp;
    GLGaeaServer() : creates(0),unloads(0),loadAllowedAfter(0),
        stopping(false),loadOK(true),unloadOK(true),linkUp(true) {}
    void FrameMoveRanLifeDesiredPopulation(DWORD now);
    bool IsReserveServerStop() const { return stopping; }
    DWORD GetFieldSvrID() const { return 0; }
    int GetServerChannel() const { return 0; }
    PGLCHAR GetCharID(DWORD user)
    {
        std::map<DWORD,GLChar>::iterator i=actors.find(user);
        return i==actors.end() ? NULL : &i->second;
    }
    const RanLife::HuntDeployment* GetRanLifeDeployment(DWORD user) const
    {
        std::map<DWORD,RanLife::HuntDeployment>::const_iterator i=deployments.find(user);
        return i==deployments.end() || !i->second.active ? NULL : &i->second;
    }
    bool UnloadRanLifePersistentAI(DWORD user)
    {
        if (!unloadOK) return false;
        ++unloads; actors.erase(user); deployments.erase(user); return true;
    }
    void ClearRanLifeDeployment(DWORD user) { deployments.erase(user); }
    BOOL StartRanLifeMode(DWORD mode,DWORD user,DWORD count,DWORD map,DWORD radius,DWORD*)
    {
        CHECK(count==1 && user>=20000 && user<=20499);
        if (!GetCharID(user))
        {
            attemptTimes.push_back(nowTick);
            if (!loadOK || nowTick<loadAllowedAfter) return FALSE;
            GLChar actor; actor.user=user; actor.m_sMapID=SNATIVEID(map);
            actors[user]=actor; ++creates; createTimes.push_back(nowTick);
        }
        if (mode==RanLife::MODE_HUNT)
        {
            RanLife::HuntDeployment& deployment=deployments[user];
            deployment.active=true; deployment.map=map; deployment.radius=radius;
        }
        return TRUE;
    }
};
static GLGaeaServer fakeField;
#include "AdmissionDesiredFieldStateUnderTest.inc"

struct GLCharAG
{
    DWORD m_dwUserID,m_dwGaeaID,m_dwCurFieldSvr;
    int m_nChannel;
    SNATIVEID m_sCurMapID;
    GLCharAG() : m_dwUserID(0),m_dwGaeaID(0),m_dwCurFieldSvr(0),m_nChannel(0) {}
};
typedef GLCharAG* PGLCHARAG;
class GLAgentServer
{
public:
    std::map<DWORD,GLCharAG> actors;
    DWORD mapOwner;
    GLAgentServer() : mapOwner(0) {}
    static GLAgentServer& GetInstance();
    PGLCHARAG GetCharID(DWORD user)
    {
        std::map<DWORD,GLCharAG>::iterator i=actors.find(user);
        return i==actors.end() ? NULL : &i->second;
    }
    DWORD GetFieldServer(SNATIVEID&) const { return mapOwner; }
};
static GLAgentServer fakeAgent;
GLAgentServer& GLAgentServer::GetInstance() { return fakeAgent; }
namespace GLMSG { enum { RANLIFE_GM_STATUS=4,RANLIFE_GM_HUNT_START=7 }; }
struct SRANLIFE_GM_PENDING
{
    DWORD dwAction,dwStartedTick;
    SRANLIFE_GM_PENDING() : dwAction(0),dwStartedTick(0) {}
};
typedef std::map<DWORD,SRANLIFE_GM_PENDING> RANLIFE_GM_PENDING_MAP;
static RANLIFE_GM_PENDING_MAP g_RanLifeGmPending;
class CAgentServer;
#include "AdmissionDesiredAgentStateUnderTest.inc"
struct SRANLIFE_FIELD_READY_REQUEST
{
    DWORD user,character,generation;
    SRANLIFE_FIELD_READY_REQUEST(DWORD u,DWORD c,DWORD g) : user(u),character(c),generation(g) {}
};
class CAgentServer
{
public:
    RanLife::VirtualSessionRegistry m_RanLifeVirtualSessions;
    std::vector<DWORD> attemptTimes,createTimes;
    DWORD creates,repairs,broadcasts,probes;
    bool createOK;
    CAgentServer() : creates(0),repairs(0),broadcasts(0),probes(0),createOK(true) {}
    void RanLifeDesiredFrame();
    bool RanLifeVirtualTeardown(const RanLife::VirtualSessionKey& key,bool notifyField)
    {
        const RanLife::VirtualSessionRecord* record=m_RanLifeVirtualSessions.Find(key);
        CHECK(record);
        fakeAgent.actors.erase(record->identity.userId); ++repairs;
        if (notifyField) ++broadcasts;
        CHECK(m_RanLifeVirtualSessions.BeginStop(key));
        CHECK(m_RanLifeVirtualSessions.Release(key));
        return true;
    }
    bool RanLifeVirtualOnlineRange(DWORD user,DWORD count,DWORD field,int channel,DWORD map,DWORD* mask)
    {
        CHECK(count==1 && user>=20000 && user<=20499);
        attemptTimes.push_back(nowTick);
        if (!createOK) return false;
        CHECK(!m_RanLifeVirtualSessions.FindByUser(user));
        char name[33]={0}; sprintf_s(name,sizeof(name),"AI%u",user);
        RanLife::VirtualSessionKey key;
        CHECK(m_RanLifeVirtualSessions.Reserve(user,user,name,key));
        CHECK(m_RanLifeVirtualSessions.BeginAgentLoad(key));
        const DWORD gaea=1500+user-20000;
        CHECK(m_RanLifeVirtualSessions.MarkAgentOnline(key,1000+key.slot,gaea));
        GLCharAG& actor=fakeAgent.actors[user];
        actor.m_dwUserID=user; actor.m_dwGaeaID=gaea; actor.m_dwCurFieldSvr=field;
        actor.m_nChannel=channel; actor.m_sCurMapID=SNATIVEID(map);
        mask[(user-20000)/32]|=DWORD(1)<<((user-20000)%32);
        ++creates; createTimes.push_back(nowTick); return true;
    }
    int SendFieldSvr(int field,SRANLIFE_FIELD_READY_REQUEST* request,int channel)
    {
        ++probes;
        PGLCHAR fieldActor=fakeField.GetCharID(request->character);
        if (!fakeField.linkUp || !fieldActor) return -1;
        const RanLife::VirtualSessionRecord* record=m_RanLifeVirtualSessions.FindByUser(request->user);
        CHECK(record && record->identity.charId==request->character &&
            record->key.generation==request->generation && channel==0 && field==0);
        const RanLife::VirtualSessionKey key=record->key;
        if (!record->IsReady())
        {
            CHECK(m_RanLifeVirtualSessions.BeginFieldLoad(key,DWORD(field)));
            CHECK(m_RanLifeVirtualSessions.MarkReady(key,1500+request->user-20000));
        }
        // Simulated authenticated transport, not an extraction of the wire handler.
        RanLife::RestoreProof& proof=g_RanLifeDesiredAgents[this].proof[request->user-20000];
        if (proof.generation!=key.generation) proof.Reset(key.generation,nowTick);
        CHECK(proof.Accept(key.generation,nowTick));
        return 0;
    }
};
#include "AdmissionDesiredAgentFrameUnderTest.inc"
#include "AdmissionDesiredFieldFrameUnderTest.inc"

static void Reset()
{
    g_RanLifeDesiredAgents.clear(); g_RanLifeDesiredFields.clear(); g_RanLifeGmPending.clear();
    fakeDB=COdbcManager(); fakeAgent=GLAgentServer(); fakeField=GLGaeaServer(); nowTick=0;
}
static void Seed(DWORD registry,DWORD active)
{
    CHECK(active<=registry && registry<=500);
    for (DWORD i=0;i<registry;++i)
    {
        const DWORD user=registry==1 ? 20050 : 20000+i;
        SRANLIFE_DBDESIRED row; row.dwUserNum=row.dwCharNum=user;
        // Spread small active cohorts across the entire 500-row snapshot.
        const bool enabled=active==registry || (active==1 && i==registry-1) ||
            (active>1 && active<registry && i%50==13 && i/50<active);
        if (enabled)
        {
            row.dwMode=RanLife::IdentityMode(user); row.bActive=TRUE; row.llRevision=1;
            row.dwMapID=row.dwMode==RanLife::MODE_HUNT ? 5 : 22;
            row.dwRadius=row.dwMode==RanLife::MODE_HUNT ? 150 : 0;
        }
        fakeDB.rows[user]=row;
    }
}
static void FrameAgent(CAgentServer& agent,DWORD now)
{
    nowTick=now; const DWORD reads=fakeDB.keyReads,creates=agent.creates;
    const size_t attempts=agent.attemptTimes.size();
    agent.RanLifeDesiredFrame();
    CHECK(fakeDB.keyReads-reads<=33);
    if (now%1000) CHECK(fakeDB.keyReads-reads<=1);
    CHECK(agent.creates-creates<=1 && agent.attemptTimes.size()-attempts<=1);
}
static void FrameField(DWORD now)
{
    nowTick=now; const DWORD reads=fakeDB.keyReads,creates=fakeField.creates;
    const size_t attempts=fakeField.attemptTimes.size();
    fakeField.FrameMoveRanLifeDesiredPopulation(now);
    CHECK(fakeDB.keyReads-reads<=9);
    if (now%1000) CHECK(fakeDB.keyReads-reads<=1);
    CHECK(fakeField.creates-creates<=1 && fakeField.attemptTimes.size()-attempts<=1);
}
static void CheckGaps(const std::vector<DWORD>& times)
{
    for (size_t i=1;i<times.size();++i) CHECK(times[i]-times[i-1]>=250);
}
static void FixedAdmission(CAgentServer& agent,DWORD user)
{
    const RanLife::AdmissionSettings fixed(100,100,250,250,5000);
    g_RanLifeDesiredAgents[&agent].admission=RanLife::AdmissionSchedule(1,fixed);
    g_RanLifeDesiredFields[&fakeField].admission=RanLife::AdmissionSchedule(2,fixed);
    CHECK(g_RanLifeDesiredAgents[&agent].admission.Observe(user,1,true,0));
    CHECK(g_RanLifeDesiredFields[&fakeField].admission.Observe(user,1,true,0));
}
static void TestConvergence(DWORD registry,DWORD active)
{
    Reset(); Seed(registry,active); CAgentServer agent;
    DWORD finished=0;
    for (DWORD now=0;now<=800000;now+=100)
    {
        FrameAgent(agent,now); FrameField(now);
        if (agent.creates==active && fakeField.creates==active &&
            agent.m_RanLifeVirtualSessions.ReadyCount()==active)
        { finished=now; break; }
    }
    CHECK(finished>0 && finished<=800000);
    CHECK(agent.creates==active && fakeField.creates==active && agent.repairs==0);
    CHECK(agent.broadcasts==0 && fakeField.unloads==0);
    CHECK(agent.createTimes.front()>=1000 && agent.createTimes.front()<=15000);
    CHECK(fakeField.createTimes.front()>=1000 && fakeField.createTimes.front()<=15000);
    if (active<=10) CHECK(finished<35000); // Would fail the old 16s/63s cursor-gated jitter.
    CheckGaps(agent.attemptTimes); CheckGaps(fakeField.attemptTimes);
    printf("Convergence: registry=%u active=%u complete=%ums Agent=%u Field=%u PK=%u snapshots=%u\n",
        registry,active,finished,agent.creates,fakeField.creates,fakeDB.keyReads,fakeDB.listReads);
}
static void TestAfkFieldCadence()
{
    Reset();
    for(DWORD user=20025;user<=20027;++user)
    {
        SRANLIFE_DBDESIRED row; row.dwUserNum=row.dwCharNum=user;
        row.dwMode=RanLife::MODE_AFK; row.dwMapID=22; row.bActive=TRUE; row.llRevision=1;
        fakeDB.rows[user]=row;
    }
    for(DWORD now=0;now<20000;now+=100) FrameField(now);
    CHECK(fakeField.creates==0);
    for(DWORD now=20000;now<=90000&&fakeField.creates<3;now+=100) FrameField(now);
    CHECK(fakeField.creates==3&&fakeField.createTimes.size()==3);
    CHECK(fakeField.createTimes[0]==20000);
    for(size_t i=1;i<fakeField.createTimes.size();++i)
    {
        const DWORD gap=fakeField.createTimes[i]-fakeField.createTimes[i-1];
        CHECK(gap>=20000&&gap<=30100);
    }
}
static void TestFreshFenceAndFailedReads()
{
    Reset(); Seed(1,1); CAgentServer agent;
    FrameAgent(agent,0); FrameField(0); FixedAdmission(agent,20050);
    fakeDB.rows[20050].llRevision=2;
    FrameAgent(agent,100); FrameField(100);
    CHECK(agent.creates==0 && fakeField.creates==0);
    CHECK(g_RanLifeDesiredAgents[&agent].admission.Find(20050)->revision==2);
    CHECK(g_RanLifeDesiredFields[&fakeField].admission.Find(20050)->revision==2);
    for (DWORD now=200;now<5000;now+=100) { FrameAgent(agent,now); FrameField(now); }
    CHECK(agent.creates==0 && fakeField.creates==0); // Cached old revision cannot create.
    for (DWORD now=5000;now<=17000;now+=100) { FrameAgent(agent,now); FrameField(now); }
    CHECK(agent.creates==1 && fakeField.creates==1);

    Reset(); Seed(1,1); CAgentServer stopped;
    FrameAgent(stopped,0); FrameField(0); FixedAdmission(stopped,20050);
    fakeDB.rows[20050].bActive=FALSE; fakeDB.rows[20050].llRevision=2;
    FrameAgent(stopped,100); FrameField(100);
    CHECK(!stopped.creates && !fakeField.creates);
    CHECK(!g_RanLifeDesiredAgents[&stopped].admission.Find(20050)->active);
    CHECK(!g_RanLifeDesiredFields[&fakeField].admission.Find(20050)->active);

    Reset(); Seed(1,1); CAgentServer failing;
    FrameAgent(failing,0); FrameField(0); FixedAdmission(failing,20050);
    fakeDB.getOK=false;
    FrameAgent(failing,100); FrameField(100);
    CHECK(g_RanLifeDesiredAgents[&failing].admission.GlobalDue()==350);
    CHECK(g_RanLifeDesiredFields[&fakeField].admission.GlobalDue()==350);
    for (DWORD now=200;now<5000;now+=100) { FrameAgent(failing,now); FrameField(now); }
    CHECK(!failing.creates && !fakeField.creates);
    CHECK(g_RanLifeDesiredAgents[&failing].admission.GlobalDue()==350);
    CHECK(g_RanLifeDesiredFields[&fakeField].admission.GlobalDue()==350);
    fakeDB.listOK=false;
    const DWORD before=fakeDB.keyReads;
    for (DWORD now=5000;now<=10000;now+=100) { FrameAgent(failing,now); FrameField(now); }
    CHECK(fakeDB.keyReads==before && !failing.creates && !fakeField.creates);
    fakeDB.listOK=true; fakeDB.getOK=true;
    for (DWORD now=10100;now<=27000;now+=100) { FrameAgent(failing,now); FrameField(now); }
    CHECK(failing.creates==1 && fakeField.creates==1);
}
static void TestSlowFieldAndProvenExpiry()
{
    Reset(); Seed(1,1); CAgentServer agent; fakeField.loadAllowedAfter=180000;
    for (DWORD now=0;now<=170000;now+=100) { FrameAgent(agent,now); FrameField(now); }
    CHECK(agent.creates==1 && agent.repairs==0 && fakeField.creates==0);
    const RanLife::VirtualSessionRecord* record=agent.m_RanLifeVirtualSessions.FindByUser(20050);
    CHECK(record && !record->IsReady());
    CHECK(!g_RanLifeDesiredAgents[&agent].proof[50].proven);
    const DWORD initialGeneration=record->key.generation;
    for (DWORD now=170100;now<=210000;now+=100) { FrameAgent(agent,now); FrameField(now); }
    record=agent.m_RanLifeVirtualSessions.FindByUser(20050);
    CHECK(record && record->IsReady() && record->key.generation==initialGeneration);
    CHECK(agent.repairs==0 && agent.creates==1 && fakeField.creates==1);
    CHECK(g_RanLifeDesiredAgents[&agent].proof[50].proven);
    fakeField.linkUp=false;
    for (DWORD now=210100;now<=350000;now+=100) { FrameAgent(agent,now); FrameField(now); }
    record=agent.m_RanLifeVirtualSessions.FindByUser(20050);
    CHECK(record && record->key.generation!=initialGeneration && !record->IsReady());
    CHECK(agent.repairs==1 && agent.creates==2 && agent.broadcasts==0);
    CHECK(!g_RanLifeDesiredAgents[&agent].proof[50].proven);
    CheckGaps(agent.attemptTimes); CheckGaps(fakeField.attemptTimes);
}

int main()
{
    TestConvergence(1,1); TestConvergence(10,10);
    TestConvergence(500,1); TestConvergence(500,10);
    TestConvergence(500,500); TestAfkFieldCadence();
    TestFreshFenceAndFailedReads(); TestSlowFieldAndProvenExpiry();
    printf("RanLife admission adapters: PASS (%lu checks), pointer=%u; exact production workers/registry with fake SQL/load/transport\n",
        checks,unsigned(sizeof(void*)));
    return 0;
}
