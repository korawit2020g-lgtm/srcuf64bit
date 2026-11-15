#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h>
#include <map>
#include <vector>
#include "../Lib_Client/G-Logic/RanLife/RanLifeRestore.h"
#include "../Lib_Client/G-Logic/RanLife/RanLifeVirtualSession.h"
#include "RanLifeVirtualRegistryUnderTest.inc"

typedef unsigned int DWORD;
typedef int BOOL;
typedef __int64 LONGLONG;
enum { FALSE=0, TRUE=1, DB_OK=0, DB_ERROR=-1, FIELDSERVER_MAX=10, MAX_CHANNEL_NUMBER=10 };
static DWORD nowTick=0;
static DWORD GetTickCount() { return nowTick; }
static unsigned long checks=0;
#define CHECK(value) do { ++checks; if (!(value)) { \
    printf("FAIL line %d: %s\n", __LINE__, #value); exit(1); } } while (0)

struct SRANLIFE_DBDESIRED
{
    DWORD dwUserNum, dwCharNum, dwMode, dwMapID, dwRadius, dwFieldServerID, dwChannel;
    BOOL bActive;
    LONGLONG llRevision;
    SRANLIFE_DBDESIRED() : dwUserNum(0), dwCharNum(0), dwMode(0), dwMapID(0),
        dwRadius(0), dwFieldServerID(0), dwChannel(0), bActive(FALSE), llRevision(0) {}
};
struct SNATIVEID
{
    DWORD dwID;
    explicit SNATIVEID(DWORD value) : dwID(value) {}
};
struct GLCharAG
{
    DWORD m_dwUserID, m_dwGaeaID, m_dwCurFieldSvr;
    int m_nChannel;
    GLCharAG() : m_dwUserID(0), m_dwGaeaID(0), m_dwCurFieldSvr(0), m_nChannel(0) {}
};
typedef GLCharAG* PGLCHARAG;
class GLAgentServer
{
public:
    std::map<DWORD,GLCharAG> actors;
    DWORD mapOwner;
    GLAgentServer() : mapOwner(0) {}
    static GLAgentServer& GetInstance();
    PGLCHARAG GetCharID(DWORD id)
    {
        std::map<DWORD,GLCharAG>::iterator found=actors.find(id);
        return found==actors.end() ? NULL : &found->second;
    }
    DWORD GetFieldServer(SNATIVEID&) const { return mapOwner; }
};
static GLAgentServer fakeAgent;
GLAgentServer& GLAgentServer::GetInstance() { return fakeAgent; }

class COdbcManager
{
public:
    std::map<DWORD,SRANLIFE_DBDESIRED> rows;
    bool listOK, getOK;
    DWORD listReads, keyReads;
    COdbcManager() : listOK(true), getOK(true), listReads(0), keyReads(0) {}
    static COdbcManager* GetInstance();
    int ListRanLifeDesiredStates(std::vector<SRANLIFE_DBDESIRED>& result)
    {
        ++listReads; result.clear();
        if (!listOK) return DB_ERROR;
        for (std::map<DWORD,SRANLIFE_DBDESIRED>::const_iterator i=rows.begin(); i!=rows.end(); ++i)
            result.push_back(i->second);
        return DB_OK;
    }
    int GetRanLifeDesiredState(DWORD user, SRANLIFE_DBDESIRED& result)
    {
        ++keyReads;
        std::map<DWORD,SRANLIFE_DBDESIRED>::const_iterator found=rows.find(user);
        if (!getOK || found==rows.end()) return DB_ERROR;
        result=found->second;
        return DB_OK;
    }
};
static COdbcManager fakeDB;
COdbcManager* COdbcManager::GetInstance() { return &fakeDB; }
class CConsoleMessage
{
public:
    static CConsoleMessage* GetInstance() { static CConsoleMessage console; return &console; }
    void Write(const char*,...) {}
};
namespace GLMSG { enum { RANLIFE_GM_STATUS=4, RANLIFE_GM_HUNT_START=7 }; }
struct SRANLIFE_GM_PENDING
{
    DWORD dwAction, dwStartedTick;
    SRANLIFE_GM_PENDING() : dwAction(0), dwStartedTick(0) {}
};
typedef std::map<DWORD,SRANLIFE_GM_PENDING> RANLIFE_GM_PENDING_MAP;
static RANLIFE_GM_PENDING_MAP g_RanLifeGmPending;
class CAgentServer;
#include "RanLifeDesiredAgentStateUnderTest.inc"
struct SRANLIFE_FIELD_READY_REQUEST
{
    DWORD user, character, generation;
    SRANLIFE_FIELD_READY_REQUEST(DWORD u, DWORD c, DWORD g) : user(u), character(c), generation(g) {}
};
class CAgentServer
{
public:
    RanLife::VirtualSessionRegistry m_RanLifeVirtualSessions;
    bool fieldAlive;
    DWORD creates, repairs, broadcasts, probes, lastProbeField, lastProbeChannel;
    CAgentServer() : fieldAlive(true), creates(0), repairs(0), broadcasts(0),
        probes(0), lastProbeField(0), lastProbeChannel(0) {}
    void RanLifeDesiredFrame();
    bool RanLifeVirtualTeardown(const RanLife::VirtualSessionKey& key, bool notifyField)
    {
        const RanLife::VirtualSessionRecord* record=m_RanLifeVirtualSessions.Find(key);
        if (!record) return false;
        const DWORD user=record->identity.userId;
        ++repairs;
        if (notifyField) ++broadcasts;
        fakeAgent.actors.erase(user);
        CHECK(m_RanLifeVirtualSessions.BeginStop(key));
        CHECK(m_RanLifeVirtualSessions.Release(key));
        return true;
    }
    bool RanLifeVirtualOnlineRange(DWORD user, DWORD count, DWORD field, int channel,
        DWORD map, DWORD* created)
    {
        CHECK(count==1 && map<65535U && user>=20000 && user<=20499);
        if (m_RanLifeVirtualSessions.FindByUser(user)) return false;
        char name[33]={0};
        sprintf_s(name,sizeof(name),"AI%u",user);
        RanLife::VirtualSessionKey key;
        CHECK(m_RanLifeVirtualSessions.Reserve(user,user,name,key));
        CHECK(m_RanLifeVirtualSessions.BeginAgentLoad(key));
        const DWORD gaea=1500+user-20000;
        CHECK(m_RanLifeVirtualSessions.MarkAgentOnline(key,1000+key.slot,gaea));
        GLCharAG& actor=fakeAgent.actors[user];
        actor.m_dwUserID=user; actor.m_dwGaeaID=gaea;
        actor.m_dwCurFieldSvr=field; actor.m_nChannel=channel;
        created[(user-20000)/32] |= DWORD(1)<<((user-20000)%32);
        ++creates;
        return true;
    }
    int SendFieldSvr(int field, SRANLIFE_FIELD_READY_REQUEST* request, int channel)
    {
        ++probes; lastProbeField=DWORD(field); lastProbeChannel=DWORD(channel);
        if (!fieldAlive) return -1;
        const RanLife::VirtualSessionRecord* record=m_RanLifeVirtualSessions.FindByUser(request->user);
        CHECK(record && record->identity.charId==request->character);
        CHECK(record->key.generation==request->generation);
        const RanLife::VirtualSessionKey key=record->key;
        if (!record->IsReady())
        {
            CHECK(m_RanLifeVirtualSessions.BeginFieldLoad(key,DWORD(field)));
            CHECK(m_RanLifeVirtualSessions.MarkReady(key,1500+request->user-20000));
        }
        // Fake transport supplies a current proof. Actual wire authentication
        // is not simulated here; the runner separately checks its source guards.
        RanLife::RestoreProof& proof=g_RanLifeDesiredAgents[this].proof[request->user-20000];
        if (proof.generation!=key.generation) proof.Reset(key.generation,nowTick);
        CHECK(proof.Accept(key.generation,nowTick));
        return 0;
    }
};
#include "RanLifeDesiredAgentFrameUnderTest.inc"

static SRANLIFE_DBDESIRED Desired(DWORD user, DWORD mode, DWORD map, DWORD channel=0)
{
    SRANLIFE_DBDESIRED row;
    row.dwUserNum=row.dwCharNum=user; row.dwMode=mode; row.dwMapID=map;
    row.dwRadius=mode==1 ? 150 : 0; row.dwChannel=channel;
    row.bActive=TRUE; row.llRevision=1;
    return row;
}
static void Reset()
{
    fakeDB=COdbcManager(); fakeAgent=GLAgentServer();
    g_RanLifeDesiredAgents.clear(); g_RanLifeGmPending.clear(); nowTick=0;
}
static void Frame(CAgentServer& agent,DWORD tick)
{ nowTick=tick; agent.RanLifeDesiredFrame(); }
static const RanLife::VirtualSessionRecord* Record(CAgentServer& agent,DWORD user)
{ return agent.m_RanLifeVirtualSessions.FindByUser(user); }

static void TestAgentRestartAndFieldRestart()
{
    Reset(); fakeDB.rows[20050]=Desired(20050,1,5);
    {
        CAgentServer before;
        Frame(before,1000);
        CHECK(before.creates==1 && before.m_RanLifeVirtualSessions.ReadyCount()==1);
        Frame(before,2000);
        CHECK(before.creates==1 && before.probes==1); // Stable READY is retained.
    }
    // Only Agent state restarts; fake durable SQL and the Field remain intact.
    g_RanLifeDesiredAgents.clear(); fakeAgent.actors.clear();
    CAgentServer after;
    Frame(after,3000);
    CHECK(after.creates==1 && after.m_RanLifeVirtualSessions.ReadyCount()==1);
    CHECK(fakeDB.rows[20050].bActive && after.broadcasts==0);
    const DWORD firstGeneration=Record(after,20050)->key.generation;
    after.fieldAlive=false; // A previous READY must not survive forever.
    Frame(after,13000);
    CHECK(after.probes==2 && after.repairs==0);
    Frame(after,47000);
    CHECK(after.repairs==0 && Record(after,20050)->key.generation==firstGeneration);
    Frame(after,48000);
    CHECK(after.repairs==1 && after.creates==2 && after.broadcasts==0);
    CHECK(Record(after,20050)->key.generation!=firstGeneration);
    CHECK(!Record(after,20050)->IsReady());
    CHECK(!g_RanLifeDesiredAgents[&after].proof[50].Accept(firstGeneration,48001));
    after.fieldAlive=true;
    Frame(after,58000);
    CHECK(after.m_RanLifeVirtualSessions.ReadyCount()==1 && after.creates==2);
    CHECK(fakeDB.rows[20050].dwMapID==5 && fakeDB.rows[20050].llRevision==1);
}

static void TestStopUsesFreshIntentAndDoesNotResurrect()
{
    Reset(); fakeDB.rows[20000]=Desired(20000,2,22);
    fakeDB.rows[20025]=Desired(20025,3,22);
    CAgentServer agent;
    Frame(agent,1000);
    CHECK(agent.m_RanLifeVirtualSessions.Count()==2 && agent.creates==2);
    fakeDB.rows[20000].bActive=FALSE; ++fakeDB.rows[20000].llRevision;
    Frame(agent,2000); // Bulk snapshot is still older than the explicit STOP.
    CHECK(!Record(agent,20000) && Record(agent,20025));
    CHECK(agent.broadcasts==0 && !fakeDB.rows[20000].bActive);
    Frame(agent,6000);
    CHECK(agent.creates==2 && !Record(agent,20000));
    // A new Agent starts only the still-active AFK group, not the stopped shop.
    fakeAgent.actors.clear(); g_RanLifeDesiredAgents.clear();
    CAgentServer restarted;
    Frame(restarted,7000);
    CHECK(restarted.creates==1 && !Record(restarted,20000) && Record(restarted,20025));
    CHECK(restarted.lastProbeChannel==0 && restarted.lastProbeField==0);
}

static void TestUnknownDBAndMissingRowPreserveSessions()
{
    Reset(); fakeDB.rows[20050]=Desired(20050,1,2);
    CAgentServer agent;
    Frame(agent,1000);
    fakeDB.listOK=false;
    Frame(agent,6000);
    CHECK(Record(agent,20050) && agent.repairs==0);
    Frame(agent,60000);
    CHECK(Record(agent,20050) && agent.repairs==0); // TTL does not override failed SQL.
    fakeDB.listOK=true; fakeDB.getOK=false;
    Frame(agent,65000);
    CHECK(Record(agent,20050) && agent.repairs==0);
    fakeDB.getOK=true; fakeDB.rows.clear();
    Frame(agent,70000);
    CHECK(Record(agent,20050) && agent.repairs==0); // Missing row is unknown, not OFF.
    CHECK(fakeDB.listReads>=4 && fakeDB.keyReads>=2);
}

static void TestOwnershipBindingPendingAndBudget()
{
    Reset(); fakeDB.rows[20050]=Desired(20050,1,8,2);
    CAgentServer agent;
    fakeAgent.mapOwner=1;
    Frame(agent,1000);
    CHECK(agent.creates==0); // Desired owner0 no longer owns this map.
    fakeAgent.mapOwner=0;
    Frame(agent,2000);
    CHECK(agent.creates==1 && fakeAgent.actors[20050].m_nChannel==2);
    fakeAgent.actors[20050].m_nChannel=0;
    Frame(agent,3000);
    CHECK(agent.repairs==1 && agent.creates==2 && agent.broadcasts==0);
    CHECK(fakeAgent.actors[20050].m_nChannel==2 && agent.lastProbeChannel==2);
    fakeDB.rows[20051]=Desired(20051,1,8,2);
    SRANLIFE_GM_PENDING pending;
    pending.dwAction=GLMSG::RANLIFE_GM_HUNT_START; pending.dwStartedTick=5000;
    g_RanLifeGmPending[123]=pending;
    Frame(agent,6000);
    CHECK(!Record(agent,20051));
    Frame(agent,34999);
    CHECK(!Record(agent,20051));
    Frame(agent,35000);
    CHECK(Record(agent,20051)); // Expiry means reconcile durable intent, not failure.

    Reset();
    for (DWORD i=0;i<40;++i) fakeDB.rows[20050+i]=Desired(20050+i,1,2);
    CAgentServer bounded;
    Frame(bounded,1000);
    CHECK(bounded.creates==32 && fakeDB.keyReads==32);
    Frame(bounded,1999);
    CHECK(bounded.creates==32 && fakeDB.keyReads==32);
    Frame(bounded,2000);
    CHECK(bounded.creates==40 && bounded.m_RanLifeVirtualSessions.Count()==40);
    CHECK(fakeDB.keyReads==64 && bounded.broadcasts==0);
}

int main()
{
    TestAgentRestartAndFieldRestart();
    TestStopUsesFreshIntentAndDoesNotResurrect();
    TestUnknownDBAndMissingRowPreserveSessions();
    TestOwnershipBindingPendingAndBudget();
    printf("RanLife extracted Agent restore: PASS (%lu checks; fake DB/transport, real policy and registry)\n",checks);
    return 0;
}
