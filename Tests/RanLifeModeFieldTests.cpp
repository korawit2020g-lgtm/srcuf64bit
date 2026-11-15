#include "../Lib_Client/G-Logic/RanLife/RanLifeMode.h"
#include "../Lib_Client/G-Logic/RanLife/RanLifeTown.h"
#include <map>
#include <set>
#include <vector>
#include <stdio.h>
#include <stdlib.h>

typedef unsigned long DWORD;
typedef unsigned short WORD;
typedef int BOOL;
const BOOL TRUE=1,FALSE=0;
const int DB_OK=0;
const DWORD SERVER_AI_MAX_COUNT=500;
static unsigned checks=0;
static void Check(bool pass,const char* name)
{++checks;if(!pass){fprintf(stderr,"FAIL: %s\n",name);exit(1);}}
static DWORD testTick=1234;
static DWORD GetTickCount(){return testTick;}
struct SNATIVEID
{
    DWORD dwID; WORD wMainID,wSubID;
    SNATIVEID(WORD a=0,WORD b=0):dwID(DWORD(a)|(DWORD(b)<<16)),wMainID(a),wSubID(b){}
    bool operator!=(const SNATIVEID& other)const{return dwID!=other.dwID;}
};
struct GLLandMan {bool pve,nav;GLLandMan():pve(true),nav(true){}};
struct GLChar
{
    DWORD user,m_dwCharID;SNATIVEID m_sMapID;bool persistent;unsigned stops,ready;
    GLChar(DWORD id,const SNATIVEID& map,bool ai):user(id),m_dwCharID(id),m_sMapID(map),persistent(ai),stops(0),ready(0){}
    bool IsRanLifePersistent()const{return persistent;}
    DWORD GetRanLifeUserNum()const{return user;}
    void StopRanLifeCombat(){++stops;}
};
typedef GLChar* PGLCHAR;
namespace RanLife { class Hunt { public: bool Running()const{return true;} }; }
struct FakeHuntRegistry
{
    const std::set<DWORD>* active;
    explicit FakeHuntRegistry(const std::set<DWORD>* set):active(set){}
    const RanLife::Hunt* Get(DWORD user)const
    {static RanLife::Hunt view;return active->count(user)?&view:NULL;}
};
struct SRANLIFE_DBIDENTITY
{
    DWORD dwUserNum,dwCharNum;BOOL bEnabled;
    SRANLIFE_DBIDENTITY(DWORD id=0):dwUserNum(id),dwCharNum(id),bEnabled(TRUE){}
};
struct SRANLIFE_DBDESIRED
{
    DWORD dwUserNum,dwCharNum,dwMode,dwMapID,dwRadius,dwFieldServerID,dwChannel;
    BOOL bActive; __int64 llRevision;
    SRANLIFE_DBDESIRED():dwUserNum(0),dwCharNum(0),dwMode(0),dwMapID(0),dwRadius(0),
        dwFieldServerID(0),dwChannel(0),bActive(FALSE),llRevision(0){}
};
class COdbcManager
{
public:
    bool available,readFailure;std::vector<SRANLIFE_DBIDENTITY> identities;
    std::map<DWORD,SRANLIFE_DBDESIRED> desired;
    DWORD stopOnGet;
    COdbcManager():available(true),readFailure(false),stopOnGet(0){}
    static COdbcManager* GetInstance(){static COdbcManager value;return &value;}
    bool IsRanLifeRegistryAvailable(){return available;}
    int GetRanLifeDesiredState(DWORD user,SRANLIFE_DBDESIRED& row)
    {
        if(readFailure||!available||!desired.count(user))return 1;
        if(stopOnGet==user){desired[user].bActive=FALSE;++desired[user].llRevision;stopOnGet=0;}
        row=desired[user];return DB_OK;
    }
    int ListRanLifeDesiredStates(std::vector<SRANLIFE_DBDESIRED>& rows,BOOL activeOnly=FALSE)
    {
        if(readFailure||!available)return 1;rows.clear();
        for(std::map<DWORD,SRANLIFE_DBDESIRED>::const_iterator i=desired.begin();i!=desired.end();++i)
            if(!activeOnly||i->second.bActive)rows.push_back(i->second);
        return DB_OK;
    }
    int ListRanLifeIdentities(std::vector<SRANLIFE_DBIDENTITY>& result,DWORD limit)
    {
        if(readFailure)return 1;
        result.clear();
        for(size_t i=0;i<identities.size()&&result.size()<limit;++i)result.push_back(identities[i]);
        return DB_OK;
    }
};
struct CConsoleMessage
{
    static CConsoleMessage* GetInstance(){static CConsoleMessage value;return &value;}
    void Write(const char*,...){}
};
class GLGaeaServer
{
public:
    PGLCHAR slots[600];std::map<DWORD,GLLandMan> maps;std::set<DWORD> hunting;FakeHuntRegistry m_ranLifeHunts;
    std::vector<DWORD> loads,unloads;bool stopping,canHunt;
    BOOL m_bRanLifeIntegratedActive;DWORD m_dwRanLifeIntegratedRadius,loadFail,saveFail;
    GLGaeaServer();~GLGaeaServer();
    BOOL IsReserveServerStop(){return stopping?TRUE:FALSE;}
    DWORD GetFieldSvrID(){return 0;}
    int GetServerChannel(){return 0;}
    GLLandMan* GetByMapID(const SNATIVEID& id)
    {std::map<DWORD,GLLandMan>::iterator it=maps.find(id.dwID);return it==maps.end()?NULL:&it->second;}
    DWORD GetMaxClient(){return 600;}
    PGLCHAR GetChar(DWORD slot){return slot<600?slots[slot]:NULL;}
    PGLCHAR GetCharID(DWORD id)
    {for(DWORD i=0;i<600;++i)if(slots[i]&&slots[i]->m_dwCharID==id)return slots[i];return NULL;}
    PGLCHAR Add(DWORD user,const SNATIVEID& map,bool persistent=true)
    {for(DWORD i=0;i<600;++i)if(!slots[i])return slots[i]=new GLChar(user,map,persistent);return NULL;}
    BOOL LoadRanLifePersistentAI(DWORD user,DWORD& character);
    BOOL UnloadRanLifePersistentAI(DWORD user)
    {
        if(user==saveFail)return FALSE;
        for(DWORD i=0;i<600;++i)if(slots[i]&&slots[i]->user==user)
        {delete slots[i];slots[i]=NULL;unloads.push_back(user);hunting.erase(user);ClearRanLifeDeployment(user);return TRUE;}
        return FALSE;
    }
    BOOL StartRanLifeHunt(DWORD user,DWORD)
    {if(!canHunt)return FALSE;hunting.insert(user);return TRUE;}
    BOOL StopRanLifeHunt(DWORD user){hunting.erase(user);return TRUE;}
    const RanLife::HuntDeployment* GetRanLifeDeployment(DWORD user)const;
    void ClearRanLifeDeployment(DWORD user);
    BOOL ResolveRanLifeHuntSpawn(DWORD user,RanLife::Point& position);
    BOOL IsRanLifeHuntEnabled(DWORD user)const;
    DWORD GetRanLifeActorHuntRadius(DWORD user)const;
    BOOL StartRanLifeMode(DWORD mode,DWORD first,DWORD count,DWORD map,DWORD radius,DWORD* mask);
    BOOL StopRanLifeMode(DWORD mode,DWORD map,DWORD* mask);
    void FrameMoveRanLifeDesiredPopulation(DWORD now);
};
namespace
{
    typedef std::map<const GLGaeaServer*,RanLife::ModeDeployments> MODE_DEPLOYMENT_MAP;
    MODE_DEPLOYMENT_MAP g_RanLifeModeDeployments;
    #include "RanLifeDesiredFieldHelpersUnderTest.inc"
    void NotifyRanLifeFieldReady(GLGaeaServer&,PGLCHAR actor){++actor->ready;}
    RanLife::TownSettings settings;
}
namespace RanLife
{
    const TownSettings& GetTownSettings(){return settings;}
    bool IsMonsterSpawnMap(GLLandMan* land){return land&&land->pve;}
    bool ResolveMonsterSpawn(GLGaeaServer& field,UInt32 map,UInt32 user,UInt32 radius,UInt32& seed,Point& point)
    {
        GLLandMan* land=field.GetByMapID(SNATIVEID(WORD(map&65535),WORD(map>>16)));
        if(!land||!land->pve||!land->nav||radius<50||radius>300)return false;
        NextSpawnRandom(seed);point=Point(float(user),1,float(seed%1000));return true;
    }
    void StatusTown(GLGaeaServer&){}
}
GLGaeaServer::GLGaeaServer():m_ranLifeHunts(&hunting),stopping(false),canHunt(true),m_bRanLifeIntegratedActive(FALSE),
    m_dwRanLifeIntegratedRadius(150),loadFail(0),saveFail(0)
{for(DWORD i=0;i<600;++i)slots[i]=NULL;maps[SNATIVEID(2,0).dwID]=GLLandMan();
 maps[SNATIVEID(5,0).dwID]=GLLandMan();maps[SNATIVEID(22,0).dwID]=GLLandMan();}
GLGaeaServer::~GLGaeaServer()
{for(DWORD i=0;i<600;++i)delete slots[i];g_RanLifeModeDeployments.erase(this);g_RanLifeDesiredFields.erase(this);}
BOOL GLGaeaServer::LoadRanLifePersistentAI(DWORD user,DWORD& character)
{
    loads.push_back(user);character=0;if(user==loadFail)return FALSE;
    const RanLife::HuntDeployment* deployment=GetRanLifeDeployment(user);
    SNATIVEID map(22,0);
    if(deployment)
    {
        RanLife::Point point;if(!ResolveRanLifeHuntSpawn(user,point))return FALSE;
        map=SNATIVEID(WORD(deployment->map&65535),WORD(deployment->map>>16));
    }
    if(!Add(user,map))return FALSE;character=user;return TRUE;
}
#include "RanLifeModeMethodsUnderTest.inc"

static bool MaskHas(const DWORD* mask,DWORD user)
{const DWORD ordinal=user-20000;return (mask[ordinal/32]&(DWORD(1)<<(ordinal%32)))!=0;}
static unsigned MaskCount(const DWORD* mask)
{unsigned count=0;for(DWORD user=20000;user<20500;++user)if(MaskHas(mask,user))++count;return count;}
static void ClearMask(DWORD* mask){for(unsigned i=0;i<16;++i)mask[i]=0;}
static void Plan(DWORD user,DWORD mode,DWORD map,DWORD radius,bool active=true,DWORD field=0,DWORD channel=0)
{
    SRANLIFE_DBDESIRED& row=COdbcManager::GetInstance()->desired[user];
    row.dwUserNum=row.dwCharNum=user;row.dwMode=mode;row.dwMapID=map;row.dwRadius=radius;
    row.dwFieldServerID=field;row.dwChannel=channel;row.bActive=active?TRUE:FALSE;++row.llRevision;
}
static void StopPlan(DWORD mode,DWORD map)
{
    COdbcManager* db=COdbcManager::GetInstance();
    for(std::map<DWORD,SRANLIFE_DBDESIRED>::iterator i=db->desired.begin();i!=db->desired.end();++i)
        if(i->second.dwMode==mode&&i->second.dwMapID==map){i->second.bActive=FALSE;++i->second.llRevision;}
}
static void ResetRegistry()
{
    COdbcManager* db=COdbcManager::GetInstance();db->available=true;db->readFailure=false;db->identities.clear();
    db->desired.clear();db->stopOnGet=0;
    for(DWORD user=20000;user<20500;++user)
    {
        db->identities.push_back(SRANLIFE_DBIDENTITY(user));
        const DWORD mode=user<20025?2:(user<20050?3:1);
        Plan(user,mode,mode!=1?22:(user>=20060&&user<20065?5:2),mode!=1?0:(user>=20060&&user<20065?200:150));
    }
    settings=RanLife::TownSettings();settings.enabled=true;settings.shops=25;settings.afk=25;
}
int main()
{
    using namespace RanLife;
    Check(sizeof(DWORD)==4&&sizeof(UInt32)==4,"wire/test mask width32");
    DWORD mask[16]={0};
    Check(IdentityMode(19999)==MODE_NONE&&IdentityMode(20500)==MODE_NONE,"reserved identity bounds");
    for(DWORD user=20000;user<20500;++user)
    {
        Check(IdentityMode(user)==(user<20025?MODE_SHOP:(user<20050?MODE_AFK:MODE_HUNT)),"disjoint role pools");
        MarkModeIdentity(reinterpret_cast<UInt32*>(mask),user);
        Check(MaskHas(mask,user),"all500 bit positions");
    }
    Check(MaskCount(mask)==500&&mask[15]==0x000FFFFFUL,"mask unused upper bits clear");
    Check(ValidModeRange(MODE_HUNT,20050,450)&&ValidModeRange(MODE_SHOP,20000,25)&&
        ValidModeRange(MODE_AFK,20025,25),"complete role ranges");
    Check(!ValidModeRange(MODE_HUNT,20049,1)&&!ValidModeRange(MODE_SHOP,20024,2)&&
        !ValidModeRange(MODE_AFK,20025,0)&&!ValidModeRange(MODE_HUNT,20499,2),"cross-role ranges rejected");
    Check(!ValidModeMap(65535)&&!ValidModeMap(0xFFFF0000UL)&&ValidModeMap(0),"packed map validity");
    ResetRegistry();GLGaeaServer field;ClearMask(mask);
    Check(field.StartRanLifeMode(MODE_HUNT,20050,10,2,150,mask)!=FALSE,"first hunt map2 starts");
    Check(MaskCount(mask)==10&&field.loads.size()==10,"only selected hunters loaded");
    for(DWORD user=20050;user<20060;++user)
    {
        Check(MaskHas(mask,user)&&field.GetCharID(user)&&field.GetRanLifeDeployment(user),"hunt accepted deployment ready");
        Check(field.GetCharID(user)->ready==1&&field.IsRanLifeHuntEnabled(user),"accepted hunt notified and enabled");
    }
    Check(!field.IsRanLifeHuntEnabled(20060),"unselected hunter never auto-retries");
    ClearMask(mask);Check(field.StartRanLifeMode(MODE_HUNT,20060,5,5,200,mask)!=FALSE,"second hunt map5 starts");
    Check(MaskCount(mask)==5&&field.GetCharID(20050)->m_sMapID.dwID==2&&
        field.GetCharID(20060)->m_sMapID.dwID==5,"hunt maps isolated");
    Check(field.GetRanLifeActorHuntRadius(20060)==200&&field.GetRanLifeActorHuntRadius(20050)==150,"per-map actor radii");
    const size_t huntLoads=field.loads.size();ClearMask(mask);
    Check(field.StartRanLifeMode(MODE_HUNT,20050,10,2,150,mask)!=FALSE&&MaskCount(mask)==10&&
        field.loads.size()==huntLoads&&field.hunting.size()==15,"same hunt request idempotent without new load");
    ClearMask(mask);Check(!field.StartRanLifeMode(MODE_HUNT,20050,10,2,200,mask)&&
        MaskCount(mask)==0&&field.GetRanLifeActorHuntRadius(20050)==150,"existing live hunt cannot silently change radius");
    Point point;Check(field.ResolveRanLifeHuntSpawn(20050,point)!=FALSE&&point.IsValid(),"assigned respawn resolver");
    Check(!field.ResolveRanLifeHuntSpawn(20080,point),"unassigned has no forced respawn");
    ClearMask(mask);Check(field.StartRanLifeMode(MODE_SHOP,20000,25,22,0,mask)!=FALSE&&MaskCount(mask)==25,"shops25 accepted");
    ClearMask(mask);Check(field.StartRanLifeMode(MODE_AFK,20025,25,22,0,mask)!=FALSE&&MaskCount(mask)==25,"AFK25 accepted");
    const size_t before=field.loads.size();ClearMask(mask);
    Check(field.StartRanLifeMode(MODE_SHOP,20000,25,22,0,mask)!=FALSE&&field.loads.size()==before,"shop restart idempotent");
    Check(field.hunting.size()==15,"town starts do not stop unrelated hunters");
    StopPlan(MODE_HUNT,5);ClearMask(mask);Check(field.StopRanLifeMode(MODE_HUNT,5,mask)!=FALSE&&MaskCount(mask)==5,"stop hunt map5 only");
    Check(field.GetCharID(20050)&&!field.GetCharID(20060)&&field.GetCharID(20000)&&field.GetCharID(20025),"map stop preserves other groups");
    StopPlan(MODE_SHOP,22);ClearMask(mask);Check(field.StopRanLifeMode(MODE_SHOP,22,mask)!=FALSE&&MaskCount(mask)==25,"stop only shops");
    Check(field.GetCharID(20025)&&field.GetCharID(20050)&&!field.GetCharID(20000),"AFK and hunts survive shop stop");
    ClearMask(mask);Check(field.StopRanLifeMode(MODE_SHOP,22,mask)!=FALSE&&MaskCount(mask)==0,"repeat empty stop safe");
    StopPlan(MODE_HUNT,2);field.saveFail=20051;ClearMask(mask);
    Check(!field.StopRanLifeMode(MODE_HUNT,2,mask)&&MaskCount(mask)==9,"partial save failure reports only unloaded");
    Check(!MaskHas(mask,20051)&&field.GetCharID(20051)&&field.GetRanLifeDeployment(20051),"failed save actor and deployment retained");
    field.saveFail=0;ClearMask(mask);Check(field.StopRanLifeMode(MODE_HUNT,2,mask)!=FALSE&&MaskCount(mask)==1,"retry saves remaining actor only");
    Check(!field.GetRanLifeDeployment(20051)&&field.GetCharID(20025),"successful stop clears only own deployment");

    ResetRegistry();GLGaeaServer bad;COdbcManager* db=COdbcManager::GetInstance();
    ClearMask(mask);Check(!bad.StartRanLifeMode(MODE_HUNT,20050,0,2,150,mask),"zero count denied");
    Check(!bad.StartRanLifeMode(MODE_HUNT,20049,1,2,150,mask),"hunt cannot claim AFK identities");
    Check(!bad.StartRanLifeMode(MODE_HUNT,20499,2,2,150,mask),"range overflow denied");
    Check(!bad.StartRanLifeMode(MODE_HUNT,20050,1,65535,150,mask),"invalid map sentinel denied");
    Check(!bad.StartRanLifeMode(MODE_HUNT,20050,1,99,150,mask),"non-local map denied");
    Check(!bad.StartRanLifeMode(MODE_HUNT,20050,1,2,0,mask)&&!bad.StartRanLifeMode(MODE_SHOP,20000,1,22,150,mask),"role radius validation");
    bad.stopping=true;Check(!bad.StartRanLifeMode(MODE_HUNT,20050,1,2,150,mask),"server stopping denied");bad.stopping=false;
    bad.maps[2].pve=false;Check(!bad.StartRanLifeMode(MODE_HUNT,20050,1,2,150,mask),"non-PVE map denied");bad.maps[2].pve=true;
    settings.shops=24;Check(!bad.StartRanLifeMode(MODE_SHOP,20000,1,22,0,mask),"conflicting town pool config denied");settings.shops=25;
    db->available=false;Check(!bad.StartRanLifeMode(MODE_HUNT,20050,1,2,150,mask),"registry unavailable denied");db->available=true;
    db->readFailure=true;Check(!bad.StartRanLifeMode(MODE_HUNT,20050,1,2,150,mask),"registry read failure denied");db->readFailure=false;
    db->identities[50].dwCharNum=9;Check(!bad.StartRanLifeMode(MODE_HUNT,20050,1,2,150,mask),"identity mismatch denied");db->identities[50].dwCharNum=20050;
    db->identities[50].bEnabled=FALSE;Check(!bad.StartRanLifeMode(MODE_HUNT,20050,1,2,150,mask),"disabled identity denied");db->identities[50].bEnabled=TRUE;
    Check(bad.loads.empty()&&MaskCount(mask)==0&&!bad.GetRanLifeDeployment(20050),"invalid preflight has no load or deployment side effects");
    bad.Add(20100,SNATIVEID(5,0));Check(!bad.StartRanLifeMode(MODE_HUNT,20100,1,2,150,mask)&&bad.GetCharID(20100)->m_sMapID.dwID==5,"preexisting wrong-map actor never moved");
    bad.Add(20101,SNATIVEID(2,0));Check(bad.StartRanLifeMode(MODE_HUNT,20101,1,2,150,mask)&&bad.GetCharID(20101)&&bad.GetRanLifeDeployment(20101),"matching SQL actor safely adopts lost deployment metadata");
    bad.loadFail=20103;ClearMask(mask);
    Check(!bad.StartRanLifeMode(MODE_HUNT,20102,3,2,150,mask)&&MaskCount(mask)==2,"partial load accepted mask precise");
    Check(MaskHas(mask,20102)&&!MaskHas(mask,20103)&&MaskHas(mask,20104)&&
        !bad.GetRanLifeDeployment(20103),"failed load deployment cleared only for failed identity");
    bad.loadFail=0;bad.canHunt=false;ClearMask(mask);
    Check(bad.StartRanLifeMode(MODE_HUNT,20105,1,2,150,mask)!=FALSE&&MaskCount(mask)==1&&
        bad.IsRanLifeHuntEnabled(20105),"loaded standby actor retained for automatic retry");
    bad.maps[2].nav=false;ClearMask(mask);
    Check(!bad.StartRanLifeMode(MODE_HUNT,20106,1,2,150,mask)&&MaskCount(mask)==0&&
        !bad.GetRanLifeDeployment(20106),"invalid fake-nav load never accepted");
    GLGaeaServer moved;ClearMask(mask);
    Check(moved.StartRanLifeMode(MODE_HUNT,20110,2,2,150,mask)!=FALSE,"assigned hunters before GM move");
    moved.GetCharID(20110)->m_sMapID=SNATIVEID(5,0);ClearMask(mask);
    Check(moved.StopRanLifeMode(MODE_HUNT,5,mask)!=FALSE&&MaskCount(mask)==0&&
        moved.GetCharID(20110),"temporary live-map move cannot change deployment ownership");
    StopPlan(MODE_HUNT,2);ClearMask(mask);Check(moved.StopRanLifeMode(MODE_HUNT,2,mask)!=FALSE&&MaskCount(mask)==2&&
        !moved.GetCharID(20110)&&!moved.GetCharID(20111),"assigned map stop includes GM-moved hunters");
    // Execute the actual production reconciliation loop with fake SQL/time.
    ResetRegistry();db->desired.clear();
    Plan(20000,MODE_SHOP,22,0);Plan(20025,MODE_AFK,22,0);Plan(20050,MODE_HUNT,2,150);
    GLGaeaServer restored;testTick=10000;restored.FrameMoveRanLifeDesiredPopulation(testTick);
    Check(restored.GetCharID(20000)&&restored.GetCharID(20025)&&restored.GetCharID(20050),"restart restores all three SQL roles without GM start");
    Check(restored.GetCharID(20050)->m_sMapID.dwID==2&&restored.hunting.count(20050),"restored hunter uses saved map and brain");
    const size_t restoredLoads=restored.loads.size();testTick+=1000;restored.FrameMoveRanLifeDesiredPopulation(testTick);
    Check(restored.loads.size()==restoredLoads,"repeat reconciliation does not duplicate actors");
    db->readFailure=true;testTick+=6000;restored.FrameMoveRanLifeDesiredPopulation(testTick);
    Check(restored.GetCharID(20050)&&restored.unloads.empty(),"SQL outage retains existing actors");
    db->readFailure=false;Plan(20050,MODE_HUNT,2,150,false);restored.saveFail=20050;
    testTick+=6000;restored.FrameMoveRanLifeDesiredPopulation(testTick);
    Check(restored.GetCharID(20050)&&restored.GetRanLifeDeployment(20050),"stop save failure keeps actor and retries");
    restored.saveFail=0;testTick+=1000;restored.FrameMoveRanLifeDesiredPopulation(testTick);
    Check(!restored.GetCharID(20050)&&!restored.GetRanLifeDeployment(20050),"durable stop unloads on successful retry");
    GLGaeaServer restarted;testTick+=1000;restarted.FrameMoveRanLifeDesiredPopulation(testTick);
    Check(!restarted.GetCharID(20050)&&restarted.GetCharID(20000)&&restarted.GetCharID(20025),"restart never resurrects stopped hunt; town roles retained");
    Plan(20050,MODE_HUNT,5,200);testTick+=6000;restored.FrameMoveRanLifeDesiredPopulation(testTick);
    Check(restored.GetCharID(20050)&&restored.GetCharID(20050)->m_sMapID.dwID==5&&
        restored.GetRanLifeDeployment(20050)->radius==200,"new assignment restores new map and radius without stale deployment");
    Plan(20050,MODE_HUNT,5,200,true,1);testTick+=6000;restored.FrameMoveRanLifeDesiredPopulation(testTick);
    Check(!restored.GetCharID(20050)&&restored.GetCharID(20000),"foreign Field assignment unloads only previous owner");
    Plan(20050,MODE_HUNT,2,150,true,0,1);testTick+=6000;restored.FrameMoveRanLifeDesiredPopulation(testTick);
    Check(!restored.GetCharID(20050),"different channel is not restored locally");
    Plan(20050,MODE_HUNT,2,150);db->stopOnGet=20050;testTick+=6000;restored.FrameMoveRanLifeDesiredPopulation(testTick);
    Check(!restored.GetCharID(20050),"fresh SQL stop overrides cached active snapshot");
    Plan(20050,MODE_HUNT,2,150);ClearMask(mask);restored.StartRanLifeMode(MODE_HUNT,20050,1,2,150,mask);
    ClearMask(mask);Check(!restored.StopRanLifeMode(MODE_HUNT,2,mask)&&restored.GetCharID(20050),"delayed stop cannot unload newer active SQL assignment");
    restored.stopping=true;Plan(20051,MODE_HUNT,2,150);testTick+=6000;restored.FrameMoveRanLifeDesiredPopulation(testTick);
    Check(!restored.GetCharID(20051),"shutdown does not create actors or clear active intent");
    restored.stopping=false;restored.loadFail=20051;testTick+=6000;restored.FrameMoveRanLifeDesiredPopulation(testTick);
    Check(!restored.GetCharID(20051)&&db->desired[20051].bActive,"lease/load failure preserves desired intent");
    restored.loadFail=0;testTick+=1000;restored.FrameMoveRanLifeDesiredPopulation(testTick);
    Check(restored.GetCharID(20051),"failed load automatically retries");
    printf("RanLife production mode Field/restart methods: PASS (%u checks); fake DB/Field/actor/nav only\n",checks);
    return 0;
}
