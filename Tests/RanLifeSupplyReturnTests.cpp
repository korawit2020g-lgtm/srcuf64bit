// Actual supply state/desired/return/maintenance; fake native travel/NPC ports.
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include "../Lib_Client/G-Logic/RanLife/RanLifeSupplyPolicy.h"
#include "../Lib_Client/G-Logic/RanLife/RanLifePilot.h"
typedef unsigned long DWORD;typedef unsigned short WORD;typedef int BOOL;typedef int EMITEM_TYPE;
const DWORD GAEAID_NULL=0xffffffffUL,EM_REQ_LOGOUT=1,EM_GETVA_AFTER=2;
const int ITEM_ARROW=1,TOWN_HUNTER=0,MODE_HUNT=1,EMREQUIRE_COMPLETE=0;
const BOOL FALSE=0,TRUE=1;
namespace CDebugSet {static unsigned calls;void ToFileWithTime(const char*,const char*,...){++calls;}}
static DWORD clockTick=1000;static DWORD GetTickCount(){return clockTick;}
static void StringCchCopyA(char* dest,size_t size,const char* source){strncpy_s(dest,size,source,_TRUNCATE);}
struct SNATIVEID{DWORD dwID;explicit SNATIVEID(DWORD id=0):dwID(id){}};
struct D3DXVECTOR3
{float x,y,z;D3DXVECTOR3(float a=0,float b=0,float c=0):x(a),y(b),z(c){}D3DXVECTOR3 operator-(const D3DXVECTOR3& other)const{return D3DXVECTOR3(x-other.x,y-other.y,z-other.z);}};
static float D3DXVec3Length(const D3DXVECTOR3*){return 0;}
struct GLLandMan;
struct Crow
{GLLandMan* m_pLandMan;DWORD m_dwGlobID;SNATIVEID m_sNativeID;D3DXVECTOR3 position;
 Crow():m_pLandMan(NULL),m_dwGlobID(50),m_sNativeID(77){}const D3DXVECTOR3& GetPosition(){return position;}WORD GetBodyRadius(){return 1;}};
typedef Crow* PGLCROW;
struct GLLandMan{PGLCROW npc;GLLandMan():npc(NULL){}PGLCROW GetCrow(DWORD id){return npc&&npc->m_dwGlobID==id?npc:NULL;}};
struct SMAPNODE{DWORD dwFieldSID;struct Require{int ISCOMPLETE(void*)const{return EMREQUIRE_COMPLETE;}}sLEVEL_REQUIRE;SMAPNODE():dwFieldSID(0){}};
class GLGaeaServer;
struct GLChar
{
    DWORD m_dwCharID,m_dwGaeaID,generation,stock,state,equipped,reloads;WORD m_wSchool,m_wLevel;SNATIVEID m_sMapID;D3DXVECTOR3 m_vPos;
    GLLandMan* m_pLandMan;GLGaeaServer* field;bool persistent,body,afk,m_bPassenger,m_bVehicle,m_bSTATE_STUN,held,ranged,commerce,buyBlocked;unsigned sales;int role;
    char lease[37];
    struct Trade{bool active;Trade():active(false){}bool Valid(){return active;}}m_sTrade;
    struct Market{bool open;Market():open(false){}bool IsOpen(){return open;}}m_sPMarket;
    struct Confront{bool active;Confront():active(false){}bool IsCONFRONTING(){return active;}}m_sCONFTING;
    GLChar():m_dwCharID(20050),m_dwGaeaID(50),generation(7),stock(600),state(EM_GETVA_AFTER),equipped(0),reloads(0),m_wSchool(0),m_wLevel(135),
        m_sMapID(2),m_pLandMan(NULL),field(NULL),persistent(true),body(true),afk(false),m_bPassenger(false),m_bVehicle(false),
        m_bSTATE_STUN(false),held(false),ranged(true),commerce(false),buyBlocked(false),sales(0),role(TOWN_HUNTER){strcpy_s(lease,"12345678-1234-1234-1234-123456789012");}
    bool IsRanLifePersistent()const{return persistent;}DWORD GetRanLifeUserNum()const{return m_dwCharID;}
    const char* GetRanLifeLeaseToken()const{return lease;}GLGaeaServer* GetRanLifeFieldServer()const{return field;}
    bool IsValidBody(){return body;}bool IsServerAFK(){return afk;}bool VALID_HOLD_ITEM(){return held;}
    bool IsSTATE(DWORD value){return (state&value)!=0;}WORD GETBODYRADIUS(){return 1;}
    void StopRanLifeCombat(){}void StopRanLifeMove(){}
};
BOOL RanLifePrepareRangedSupply(GLChar& actor){++actor.reloads;if(actor.held)return FALSE;actor.equipped=actor.stock;return TRUE;}
namespace RanLife{struct HuntDeployment{bool active;DWORD map;HuntDeployment():active(true),map(27){}};}
struct SRANLIFE_DBDESIRED
{DWORD dwUserNum,dwCharNum,dwMode,dwMapID,dwFieldServerID,dwChannel;__int64 llRevision;bool bActive;
 SRANLIFE_DBDESIRED():dwUserNum(20050),dwCharNum(20050),dwMode(MODE_HUNT),dwMapID(27),dwFieldServerID(0),dwChannel(0),llRevision(7),bActive(true){}};
const int DB_OK=0;
struct COdbcManager
{SRANLIFE_DBDESIRED desired;unsigned reads;COdbcManager():reads(0){}static COdbcManager* GetInstance(){static COdbcManager db;return &db;}
 int GetRanLifeDesiredState(DWORD,SRANLIFE_DBDESIRED& row){++reads;row=desired;return DB_OK;}};
class GLGaeaServer
{
public:
    GLLandMan home,school;Crow npc;SMAPNODE metadata;GLChar* actor;RanLife::HuntDeployment deployment;
    bool stopping,wrongBinding;unsigned recalls,buyCalls,published,failedRecalls;DWORD lastRecall;
    GLGaeaServer():actor(NULL),stopping(false),wrongBinding(false),recalls(0),buyCalls(0),published(0),failedRecalls(0),lastRecall(0)
    {npc.m_pLandMan=&school;school.npc=&npc;}
    void Add(GLChar& value){actor=&value;value.field=this;value.m_pLandMan=GetByMapID(value.m_sMapID);}
    GLChar* GetCharID(DWORD id){return !wrongBinding && actor&&actor->m_dwCharID==id?actor:NULL;}
    GLChar* GetChar(DWORD id){return !wrongBinding && actor&&actor->m_dwGaeaID==id?actor:NULL;}
    GLLandMan* GetByMapID(SNATIVEID id){return id.dwID==27?&home:id.dwID==2?&school:NULL;}
    bool IsReserveServerStop(){return stopping;}DWORD GetFieldSvrID(){return 0;}int GetServerChannel(){return 0;}
    bool IsRanLifeHuntEnabled(DWORD){return deployment.active;}
    const RanLife::HuntDeployment* GetRanLifeDeployment(DWORD){return &deployment;}
    const SMAPNODE* FindMapNode(SNATIVEID id){return GetByMapID(id)?&metadata:NULL;}
    bool ResolveRanLifeHuntSpawn(DWORD,RanLife::Point& point){point=RanLife::Point(5,0,5);return true;}
    void StopRanLifeHunt(DWORD){}
};
struct CConsoleMessage{static CConsoleMessage* GetInstance(){static CConsoleMessage v;return &v;}void Write(const char*,...){}};
namespace RanLife
{
    static int GetTownRole(const GLChar& a){return a.role;}
    static unsigned long HunterFieldStateGeneration(const GLChar& a){return a.generation;}
    static bool HasHunterFieldStateBinding(const GLChar& a){return a.generation!=0;}
    static void PublishHunterFieldState(GLGaeaServer& field,GLChar&,unsigned long){++field.published;}
    static bool IsCommerceBusy(const GLChar& a){return a.commerce;}
    struct HunterNpcPurchaseCheck{const char* reason;HunterNpcPurchaseCheck():reason("ok"){}};
    static bool CheckHunterNpcPurchase(GLChar& a,Crow&,DWORD,WORD,WORD,bool,HunterNpcPurchaseCheck& c)
    {c.reason=a.buyBlocked?"space":"ok";return !a.buyBlocked;}
    static bool SellHunterSupplyItem(GLGaeaServer&,GLChar& a,Crow&){++a.sales;a.buyBlocked=false;return true;}
    namespace SupplyDetail
    {
        struct Runtime;
        struct Offer{PGLCROW npc;DWORD channel;WORD x,y;Offer():npc(NULL),channel(0),x(0),y(0){}};
        static bool SupplyType(GLChar& a,EMITEM_TYPE& type){type=ITEM_ARROW;return a.ranged;}
        static DWORD Stock(GLChar& a,EMITEM_TYPE){return a.stock;}
        static DWORD EquippedStock(GLChar& a,EMITEM_TYPE){return a.equipped;}
        static bool ReadOffer(GLChar&,PGLCROW npc,EMITEM_TYPE,Offer& offer,bool=false){offer.npc=npc;return npc!=NULL;}
        static bool FindOffer(GLChar&,GLLandMan* land,EMITEM_TYPE,bool,Offer& offer,bool=false){offer.npc=land?land->npc:NULL;return offer.npc!=NULL;}
        static bool GroundNearMerchant(GLLandMan*,PGLCROW,GLChar&,D3DXVECTOR3& position){position=D3DXVECTOR3(10,0,10);return true;}
        static bool BuyOffer(GLChar& a,const Offer&,EMITEM_TYPE){++a.field->buyCalls;if(a.buyBlocked)return false;a.stock+=600;return true;}
        static bool Recall(GLGaeaServer& field,GLChar& a,DWORD map,const D3DXVECTOR3& position,Runtime* =NULL,DWORD=0)
        {++field.recalls;field.lastRecall=map;if(field.failedRecalls){--field.failedRecalls;return false;}
            a.m_sMapID=SNATIVEID(map);a.m_pLandMan=field.GetByMapID(a.m_sMapID);a.m_vPos=position;return true;}
#include "RanLifeSupplyReturnDetailUnderTest.inc"
    }
#include "RanLifeSupplyMaintainUnderTest.inc"
}
static unsigned long checks=0;
#define CHECK(value)do{++checks;if(!(value)){printf("FAIL line%d: %s\n",__LINE__,#value);exit(1);}}while(0)
static RanLife::SupplyDetail::Runtime& Seed(GLGaeaServer& field,GLChar& actor)
{
    clockTick=1000;*COdbcManager::GetInstance()=COdbcManager();field.Add(actor);
    RanLife::SupplyDetail::Runtime& runtime=RanLife::SupplyDetail::states[0];runtime=RanLife::SupplyDetail::Runtime();
    runtime.actor=&actor;runtime.gaea=actor.m_dwGaeaID;runtime.generation=actor.generation;strcpy_s(runtime.lease,actor.lease);
    runtime.trip.Begin(27,2,50,77,7,clockTick);runtime.originalPosition=D3DXVECTOR3(4,0,4);return runtime;
}
static void TestFailedReturnThenRecovery()
{
    GLGaeaServer field;GLChar actor;RanLife::SupplyDetail::Runtime& state=Seed(field,actor);field.failedRecalls=1;
    clockTick=1500;CHECK(RanLife::MaintainHunterSupply(field,actor,clockTick));
    CHECK(field.recalls==1 && actor.m_sMapID.dwID==2 && state.restoreRequired && state.trip.active);
    CHECK(RanLife::IsHunterSupplyBusy(actor) && RanLife::HunterSupplyMatchesDesired(actor,27,7));
    clockTick=1999;CHECK(RanLife::MaintainHunterSupply(field,actor,clockTick) && field.recalls==1);
    clockTick=2000;CHECK(RanLife::MaintainHunterSupply(field,actor,clockTick));
    CHECK(field.recalls==2 && field.lastRecall==27 && actor.m_sMapID.dwID==27);
    CHECK(!state.restoreRequired && !state.trip.active && !RanLife::IsHunterSupplyBusy(actor));
    CHECK(!RanLife::HunterSupplyMatchesDesired(actor,27,7) && field.buyCalls==0);
    GLGaeaServer changed;GLChar noWeapon;Seed(changed,noWeapon);noWeapon.ranged=false;
    clockTick=1200;CHECK(RanLife::MaintainHunterSupply(changed,noWeapon,clockTick) && changed.recalls==0);
    clockTick=1500;CHECK(RanLife::MaintainHunterSupply(changed,noWeapon,clockTick) && changed.recalls==1 && noWeapon.m_sMapID.dwID==27);
}
static void TestInterruptedVisit()
{
    for(int reason=0;reason<4;++reason)
    {
        GLGaeaServer field;GLChar actor;RanLife::SupplyDetail::Runtime& state=Seed(field,actor);
        if(reason==0)actor.m_bSTATE_STUN=true;if(reason==1)actor.m_sTrade.active=true;
        if(reason==2)actor.held=true;if(reason==3)actor.m_sCONFTING.active=true;
        clockTick=1500;CHECK(RanLife::MaintainHunterSupply(field,actor,clockTick));
        CHECK(state.restoreRequired && state.trip.active && field.recalls==0);
        CHECK(RanLife::HunterSupplyMatchesDesired(actor,27,7));
        actor.m_bSTATE_STUN=false;actor.m_sTrade.active=false;actor.held=false;actor.m_sCONFTING.active=false;
        clockTick=2000;CHECK(RanLife::MaintainHunterSupply(field,actor,clockTick));
        CHECK(actor.m_sMapID.dwID==27 && field.recalls==1 && !state.trip.active);
    }
}
static void TestExpiryAndFences()
{
    GLGaeaServer field;GLChar actor;RanLife::SupplyDetail::Runtime& state=Seed(field,actor);actor.m_bSTATE_STUN=true;
    clockTick=35999;CHECK(RanLife::MaintainHunterSupply(field,actor,clockTick));CHECK(RanLife::HunterSupplyMatchesDesired(actor,27,7));
    clockTick=36000;CHECK(!RanLife::HunterSupplyMatchesDesired(actor,27,7) && !RanLife::IsHunterSupplyBusy(actor));
    CHECK(!RanLife::MaintainHunterSupply(field,actor,clockTick));CHECK(!state.trip.active && !state.restoreRequired && field.recalls==0);
    for(int fence=0;fence<7;++fence)
    {
        GLGaeaServer f;GLChar a;RanLife::SupplyDetail::Runtime& runtime=Seed(f,a);
        if(fence==0)++COdbcManager::GetInstance()->desired.llRevision;
        if(fence==1)COdbcManager::GetInstance()->desired.bActive=false;
        if(fence==2)++a.generation;if(fence==3)a.role=1;
        if(fence==4){a.m_sMapID=SNATIVEID(5);a.m_pLandMan=&f.school;}
        if(fence==5)f.wrongBinding=true;if(fence==6)a.state|=EM_REQ_LOGOUT;
        clockTick=1500;CHECK(!RanLife::MaintainHunterSupply(f,a,clockTick));
        CHECK(!runtime.trip.active && !runtime.restoreRequired && f.recalls==0);
    }
    GLGaeaServer g;GLChar b;Seed(g,b);b.lease[0]='9';
    CHECK(!RanLife::IsHunterSupplyBusy(b) && !RanLife::HunterSupplyMatchesDesired(b,27,7));
    GLGaeaServer h;GLChar c;Seed(h,c);++c.m_dwGaeaID;
    CHECK(!RanLife::IsHunterSupplyBusy(c) && !RanLife::HunterSupplyMatchesDesired(c,27,7));
    GLGaeaServer wrap;GLChar d;RanLife::SupplyDetail::Runtime& wrapped=Seed(wrap,d);
    const DWORD begin=0xfffff000U;wrapped.trip.Begin(27,2,50,77,7,begin);
    clockTick=begin+34999U;CHECK(RanLife::HunterSupplyMatchesDesired(d,27,7));
    clockTick=begin+35000U;CHECK(!RanLife::HunterSupplyMatchesDesired(d,27,7));
}
static void TestSameMapSpatialReturnAndExclusiveOwner()
{
    GLGaeaServer field;GLChar actor;RanLife::SupplyDetail::Runtime& trip=Seed(field,actor);
    field.deployment.map=2;COdbcManager::GetInstance()->desired.dwMapID=2;
    trip.trip.Begin(2,2,50,77,7,1000);trip.originalPosition=D3DXVECTOR3(80,0,80);actor.m_vPos=D3DXVECTOR3(10,0,10);
    actor.stock=3000;clockTick=1500;
    CHECK(RanLife::MaintainActiveHunterSupply(field,actor,clockTick));
    CHECK(field.recalls==1 && field.lastRecall==2 && !trip.trip.active);
    CHECK(actor.m_vPos.x==5 && actor.m_vPos.z==5); // Same-map native recall actually restores a hunt spawn.
    CHECK(actor.reloads==1 && actor.equipped==3000);
    CHECK(!RanLife::MaintainActiveHunterSupply(field,actor,1501));
    GLGaeaServer blocked;GLChar held;RanLife::SupplyDetail::Runtime& pending=Seed(blocked,held);
    blocked.deployment.map=2;COdbcManager::GetInstance()->desired.dwMapID=2;pending.trip.Begin(2,2,50,77,7,1000);
    held.held=true;clockTick=1500;CHECK(RanLife::MaintainActiveHunterSupply(blocked,held,clockTick));
    CHECK(pending.restoreRequired && pending.trip.active && blocked.recalls==0);
    held.held=false;blocked.failedRecalls=1;clockTick=2000;
    CHECK(RanLife::MaintainActiveHunterSupply(blocked,held,clockTick));
    CHECK(pending.restoreRequired && pending.trip.active && blocked.recalls==1);
    clockTick=2500;CHECK(RanLife::MaintainActiveHunterSupply(blocked,held,clockTick));
    CHECK(!pending.trip.active && blocked.recalls==2 && held.reloads==1);
    GLGaeaServer potion;GLChar other;RanLife::SupplyDetail::Runtime& medicine=Seed(potion,other);medicine.potionTrip=true;
    CHECK(!RanLife::MaintainActiveHunterSupply(potion,other,1500));CHECK(medicine.trip.active && potion.recalls==0);
    GLGaeaServer stale;GLChar changed;Seed(stale,changed);++changed.generation;
    CHECK(RanLife::MaintainActiveHunterSupply(stale,changed,1500));CHECK(stale.recalls==0);
    CHECK(!RanLife::MaintainActiveHunterSupply(stale,changed,1501));
}
static void TestReadOnlyRefillDue()
{
    GLGaeaServer field;GLChar actor;RanLife::SupplyDetail::Runtime& state=Seed(field,actor);
    actor.stock=0;CHECK(!RanLife::HunterSupplyRefillDue(actor,1000)); // Existing trip keeps its owner.
    state.trip.active=false;state.trip.retryAfter=1000;
    CHECK(RanLife::HunterSupplyRefillDue(actor,1000));actor.stock=16;CHECK(RanLife::HunterSupplyRefillDue(actor,1000));
    actor.stock=17;CHECK(!RanLife::HunterSupplyRefillDue(actor,1000));actor.stock=0;
    state.trip.retryAfter=2000;CHECK(!RanLife::HunterSupplyRefillDue(actor,1999));CHECK(RanLife::HunterSupplyRefillDue(actor,2000));
    actor.ranged=false;CHECK(!RanLife::HunterSupplyRefillDue(actor,2000));actor.ranged=true;
    actor.role=1;CHECK(!RanLife::HunterSupplyRefillDue(actor,2000));actor.role=TOWN_HUNTER;
    actor.generation=0;CHECK(!RanLife::HunterSupplyRefillDue(actor,2000));actor.generation=7;
    state.trip.retryAfter=0xfffffff0U;CHECK(!RanLife::HunterSupplyRefillDue(actor,0xffffffefU));
    CHECK(RanLife::HunterSupplyRefillDue(actor,0x10U));CHECK(field.recalls==0 && field.buyCalls==0);
}
static void TestSaleBeforeAmmoPurchase()
{
    GLGaeaServer field;GLChar actor;Seed(field,actor);actor.stock=0;actor.buyBlocked=true;
    clockTick=1500;CHECK(RanLife::MaintainHunterSupply(field,actor,clockTick));
    CHECK(actor.sales==1 && field.buyCalls==0 && actor.stock==0);
    clockTick=2000;CHECK(RanLife::MaintainHunterSupply(field,actor,clockTick));
    CHECK(actor.sales==1 && field.buyCalls==1 && actor.stock==600);
    clockTick=2500;CHECK(RanLife::MaintainHunterSupply(field,actor,clockTick));
    CHECK(actor.m_sMapID.dwID==27 && actor.reloads==1 && actor.equipped==600);
}
int main(){TestFailedReturnThenRecovery();TestInterruptedVisit();TestExpiryAndFences();TestSameMapSpatialReturnAndExclusiveOwner();TestReadOnlyRefillDue();TestSaleBeforeAmmoPurchase();printf("RanLife actual supply return/maintenance: PASS %lu checks pointer-bytes=%u; fake native travel/SQL reads\n",checks,unsigned(sizeof(void*)));return 0;}
