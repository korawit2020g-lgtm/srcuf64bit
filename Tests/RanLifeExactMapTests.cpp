// Extracted production AI helper and guards; legacy metadata lookup is faked.
#include <map>
#include <set>
#include <stdio.h>
#include <stdlib.h>
typedef unsigned long DWORD;
const DWORD FIELDSERVER_MAX=8;
const int NET_OK=0;
struct SNATIVEID{DWORD dwID;explicit SNATIVEID(DWORD id=0):dwID(id){}};
struct GLAGLandMan{};
class GLAgentServer
{
public:
    std::set<DWORD> lands;std::map<DWORD,DWORD> mainFields;GLAGLandMan land;
    static GLAgentServer& GetInstance(){static GLAgentServer value;return value;}
    GLAGLandMan* GetByMapID(SNATIVEID& id){return lands.count(id.dwID)?&land:NULL;}
    DWORD GetFieldServer(SNATIVEID& id)
    {std::map<DWORD,DWORD>::iterator i=mainFields.find(id.dwID&65535U);return i==mainFields.end()?FIELDSERVER_MAX:i->second;}
    void Add(DWORD main,DWORD sub,DWORD field){lands.insert(main|(sub<<16));mainFields[main]=field;}
};
namespace RanLife{struct VirtualSessionKey{DWORD generation;};}
#include "ExactMapHelperUnderTest.inc"
class Flow;
static void SendRanLifeGmText(Flow&,DWORD,const char*);
class Flow
{
public:
    struct Desired{bool bActive;DWORD dwMapID,dwFieldServerID;}desired;
    struct Record{RanLife::VirtualSessionKey key;}value;
    unsigned accepted,teardowns,fieldUnloads,sqlStarts,sqlStops,denials;bool notified;
    Flow():accepted(0),teardowns(0),fieldUnloads(0),sqlStarts(0),sqlStops(0),denials(0),notified(true)
    {desired.bActive=true;desired.dwMapID=100U<<16;desired.dwFieldServerID=0;value.key.generation=5;}
    void RanLifeVirtualTeardown(const RanLife::VirtualSessionKey&,bool notifyField)
    {++teardowns;notified=notifyField;if(notifyField)++fieldUnloads;}
    void Restore(bool hasSession)
    {
        const Record* record=hasSession?&value:NULL;
        for(int once=0;once<1;++once)
        {
#include "ExactMapRestoreGuardUnderTest.inc"
            ++accepted;
        }
    }
    int Command(bool scopedStart,DWORD mapID,DWORD targetField)
    {
        struct Request{DWORD dwTemplateCharID;}packet;packet.dwTemplateCharID=mapID;
        const Request* request=&packet;const DWORD dwClient=1;
        if(scopedStart)
        {
#include "ExactMapStartGuardUnderTest.inc"
            ++sqlStarts;
        }
        else ++sqlStops;
        return NET_OK;
    }
};
static void SendRanLifeGmText(Flow& flow,DWORD,const char*){++flow.denials;}
static unsigned long checks=0;
#define CHECK(value) do{++checks;if(!(value)){printf("FAIL line%d: %s\n",__LINE__,#value);exit(1);}}while(0)
static void TestExactOwnership()
{
    GLAgentServer& server=GLAgentServer::GetInstance();server.lands.clear();server.mainFields.clear();
    server.Add(0,0,0);server.Add(27,0,0);server.Add(30,0,0);server.Add(227,0,0);server.Add(22,0,0);
    SNATIVEID invalid(100U<<16);CHECK(server.GetFieldServer(invalid)==0); // Legacy alias reproduces the bug.
    CHECK(!RanLifeExactMapMatches(server,invalid.dwID,0));
    CHECK(RanLifeExactMapMatches(server,0,0));CHECK(RanLifeExactMapMatches(server,27,0));
    CHECK(RanLifeExactMapMatches(server,30,0));CHECK(RanLifeExactMapMatches(server,227,0));
    CHECK(RanLifeExactMapMatches(server,22,0));CHECK(!RanLifeExactMapMatches(server,27,1));
    CHECK(!RanLifeExactMapMatches(server,0,FIELDSERVER_MAX));
    CHECK(!RanLifeExactMapMatches(server,999,0));
    // Existing exact dynamic submaps remain eligible; no global map semantics change.
    server.Add(27,1,0);CHECK(RanLifeExactMapMatches(server,27U|(1U<<16),0));
    for(DWORD main=1;main<=64;++main)
    {
        const DWORD field=main%FIELDSERVER_MAX;server.Add(main,0,field);
        for(DWORD owner=0;owner<FIELDSERVER_MAX;++owner)
        {
            CHECK(RanLifeExactMapMatches(server,main,owner)==(owner==field));
            CHECK(!RanLifeExactMapMatches(server,main|(100U<<16),owner));
        }
    }
}
static void TestProductionGuards()
{
    GLAgentServer& server=GLAgentServer::GetInstance();server.lands.clear();server.mainFields.clear();
    server.Add(0,0,0);server.Add(27,0,0);
    Flow existing;existing.Restore(true);
    CHECK(existing.teardowns==1 && !existing.notified && existing.fieldUnloads==0 && existing.accepted==0);
    CHECK(existing.sqlStarts==0 && existing.sqlStops==0);CHECK(existing.desired.bActive);
    Flow missing;missing.Restore(false);CHECK(missing.teardowns==0 && missing.accepted==0);
    Flow stopped;stopped.desired.bActive=false;stopped.Restore(true);
    CHECK(stopped.teardowns==0 && stopped.accepted==1); // Existing inactive-state reconciliation remains reachable.
    Flow valid;valid.desired.dwMapID=27;valid.Restore(true);CHECK(valid.teardowns==0 && valid.accepted==1);
    Flow wrongField;wrongField.desired.dwMapID=27;wrongField.desired.dwFieldServerID=1;wrongField.Restore(true);
    CHECK(wrongField.teardowns==1 && !wrongField.notified && wrongField.accepted==0);
    Flow badStart;CHECK(badStart.Command(true,100U<<16,0)==NET_OK);
    CHECK(badStart.denials==1 && badStart.sqlStarts==0 && badStart.sqlStops==0);
    Flow badStop;CHECK(badStop.Command(false,100U<<16,0)==NET_OK);
    CHECK(badStop.sqlStops==1 && badStop.sqlStarts==0 && badStop.denials==0);
    Flow goodStart;goodStart.Command(true,27,0);CHECK(goodStart.sqlStarts==1 && goodStart.denials==0);
}
int main(){TestExactOwnership();TestProductionGuards();printf("PASS extracted exact-map helper+guards checks=%lu pointer-bytes=%u; fake Agent/topology/SQL boundary\n",checks,unsigned(sizeof(void*)));return 0;}
