// Extracted production potion adapters. Native inventory/save/DB/NPC ports
// below are controlled fakes; this does not run a server or SQL connection.
#include <map>
#include <vector>
#include <string>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <math.h>
#include <limits.h>
typedef unsigned long DWORD;typedef unsigned short WORD;typedef unsigned char BYTE;
typedef __int64 LONGLONG;typedef int BOOL;typedef long HRESULT;
const HRESULT S_OK=0;
const DWORD GAEAID_NULL=0xffffffffUL;const int GLAT_IDLE=0,GLAT_ATTACK=1,EMGEN_INIT=1,EMGEN_MOB=5,ID_CHAR=1,EMITEM_ROUTE_CHAR=1;
const DWORD EM_GETVA_AFTER=1,EM_REQ_LOGOUT=2,EM_ACT_DIE=4;
#include "../Lib_Client/G-Logic/RanLife/RanLifeSupplyPolicy.h"
#include "PotionServiceNativeEnums.inc"
static __time64_t wallClock=1792900000;
static std::vector<std::string> events;
static unsigned groundObjects=0,groundCalls=0;
struct CTime{__time64_t value;explicit CTime(__time64_t t):value(t){}
    static CTime GetCurrentTime(){return CTime(wallClock);}__time64_t GetTime()const{return value;}};
struct SNATIVEID
{
    DWORD dwID;SNATIVEID():dwID(0){}explicit SNATIVEID(bool valid):dwID(valid?0:0xffffffffUL){}
    explicit SNATIVEID(DWORD id):dwID(id){}SNATIVEID(WORD main,WORD sub):dwID(DWORD(main)+(DWORD(sub)<<16)){}
    bool operator==(const SNATIVEID& other)const{return dwID==other.dwID;}
    bool operator!=(const SNATIVEID& other)const{return !(*this==other);}
};
struct SITEMCUSTOM
{
    SNATIVEID sNativeID,nidDISGUISE;WORD wTurnNum;__time64_t tBORNTIME;BYTE cGenType,cChnID,cFieldID;LONGLONG lnGenNum;DWORD dwPetID,dwVehicleID;
    SITEMCUSTOM():nidDISGUISE(false),wTurnNum(1),tBORNTIME(0),cGenType(0),cChnID(0),cFieldID(0),lnGenNum(0),dwPetID(0),dwVehicleID(0){}
};
struct SINVENITEM{WORD wPosX,wPosY;SITEMCUSTOM sItemCustom;SINVENITEM():wPosX(0),wPosY(0){}};
struct SITEM
{
    struct Basic{EMITEM_TYPE emItemType;DWORD dwFlags;WORD wInvenSizeX,wInvenSizeY;SNATIVEID sNativeID;
        bool sale,event;Basic():emItemType(ITEM_CURE),dwFlags(ITEM_TIMELMT),wInvenSizeX(1),wInvenSizeY(1),sale(true),event(false){}
        bool IsSALE(){return sale;}bool IsEVENT(){return event;}}sBasicOp;
    struct Drug{__time64_t tTIME_LMT;bool bInstance;WORD wPileNum;EMITEM_DRUG emDrug;
        Drug():tTIME_LMT(43200),bInstance(false),wPileNum(1),emDrug(ITEM_DRUG_HP){}}sDrugOp;
    bool IsTIMELMT(){return (sBasicOp.dwFlags&ITEM_TIMELMT)!=0 && sDrugOp.tTIME_LMT!=0;}
    LONGLONG GETSELLPRICE(WORD count){return 100000LL*count;}
};
struct GLItemMan
{
    std::map<DWORD,SITEM> items;
    static GLItemMan& GetInstance(){static GLItemMan value;return value;}
    SITEM* GetItem(SNATIVEID id){std::map<DWORD,SITEM>::iterator i=items.find(id.dwID);return i==items.end()?NULL:&i->second;}
};
class GLInventory
{
public:
    typedef std::pair<WORD,WORD> CELL_KEY;typedef std::map<CELL_KEY,SINVENITEM*> CELL_MAP;
    typedef CELL_MAP::iterator CELL_MAP_ITER;CELL_MAP items;std::map<CELL_KEY,SINVENITEM> storage;unsigned capacity;
    unsigned* insertCounter;bool* roomAllowed;bool* insertEffect;bool nativeInsertResult;
    GLInventory():capacity(16),insertCounter(NULL),roomAllowed(NULL),insertEffect(NULL),nativeInsertResult(true){}
    CELL_MAP* GetItemList(){return &items;}
    SINVENITEM* FindPosItem(WORD x,WORD y){CELL_MAP_ITER i=items.find(CELL_KEY(x,y));return i==items.end()?NULL:i->second;}
    SINVENITEM* GetItem(WORD x,WORD y){return FindPosItem(x,y);}
    bool FindInsrtable(WORD,WORD,WORD& x,WORD& y)
    {
        if((roomAllowed && !*roomAllowed) || items.size()>=capacity)return false;
        for(unsigned n=0;n<capacity;++n)if(!FindPosItem(WORD(n),0)){x=WORD(n);y=0;return true;}
        return false;
    }
    void Assign(const GLInventory& other)
    {
        items.clear();storage.clear();capacity=other.capacity;
        for(CELL_MAP::const_iterator i=other.items.begin();i!=other.items.end();++i)
            if(i->second){storage[i->first]=*i->second;items[i->first]=&storage[i->first];}
    }
    bool DeleteItem(WORD x,WORD y){const CELL_KEY key(x,y);bool found=items.erase(key)!=0;storage.erase(key);return found;}
    bool InsertItem(const SITEMCUSTOM& custom)
    {
        if(items.size()>=capacity)return false;
        for(unsigned n=0;n<capacity;++n)
        {
            const CELL_KEY key(WORD(n),WORD(0));if(items.find(key)!=items.end())continue;
            SINVENITEM& entry=storage[key];entry.wPosX=key.first;entry.wPosY=key.second;entry.sItemCustom=custom;
            items[key]=&entry;return true;
        }
        return false;
    }
    bool InsertItem(const SITEMCUSTOM& custom,WORD x,WORD y)
    {
        if(insertCounter)++*insertCounter;events.push_back("insert");
        if(!nativeInsertResult)return false;
        if(insertEffect && !*insertEffect)return true; // Model an unconfirmed native insert.
        if(items.size()>=capacity || FindPosItem(x,y))return false;
        const CELL_KEY key(x,y);SINVENITEM& entry=storage[key];entry.wPosX=x;entry.wPosY=y;entry.sItemCustom=custom;
        items[key]=&entry;return true;
    }
};
struct CItemDrop{SITEMCUSTOM sItemCustom;DWORD dwGlobID;CItemDrop():dwGlobID(0xcdcdcdcdUL){++groundObjects;}};
struct GLITEMLMT
{
    unsigned registered,routes;GLITEMLMT():registered(0),routes(0){}
    static GLITEMLMT& GetInstance(){static GLITEMLMT value;return value;}
    LONGLONG RegItemGen(SNATIVEID,int){return ++registered;}
    void ReqItemRoute(const SITEMCUSTOM&,int,DWORD,int,DWORD,int,int){++routes;}
};
struct NET_MSG_GENERIC{int kind;explicit NET_MSG_GENERIC(int k=0):kind(k){}};
namespace GLMSG
{
    struct SNET_INVEN_BOXOPEN{WORD wPosX,wPosY;};
    struct SNETPC_REQ_BUY_FROM_NPC:NET_MSG_GENERIC{SNATIVEID sNID;DWORD dwNPCID,dwChannel;WORD wPosX,wPosY,wBuyNum;};
    struct SNETPC_REQ_INVEN_TO_HOLD:NET_MSG_GENERIC{WORD wPosX,wPosY;SNETPC_REQ_INVEN_TO_HOLD():NET_MSG_GENERIC(2){}};
    struct SNETPC_REQ_SALE_TO_NPC:NET_MSG_GENERIC{SNATIVEID sNID;DWORD dwNPCID;SNETPC_REQ_SALE_TO_NPC():NET_MSG_GENERIC(3){}};
    struct SNETPC_REQ_HOLD_TO_INVEN:NET_MSG_GENERIC{WORD wPosX,wPosY;SNETPC_REQ_HOLD_TO_INVEN():NET_MSG_GENERIC(4){}};
    struct SNETPC_INVEN_INSERT{SINVENITEM Data;};
}
struct D3DXVECTOR3
{
    float x,y,z;D3DXVECTOR3(float a=0,float b=0,float c=0):x(a),y(b),z(c){}
    D3DXVECTOR3 operator-(const D3DXVECTOR3& b)const{return D3DXVECTOR3(x-b.x,y-b.y,z-b.z);}
};
static float D3DXVec3Length(const D3DXVECTOR3* value){return float(sqrt(value->x*value->x+value->y*value->y+value->z*value->z));}
class GLCrow;
struct GLLandMan{GLCrow* npc;float m_fCommissionRate;GLLandMan():npc(NULL),m_fCommissionRate(0){}GLCrow* GetCrow(DWORD);};
class GLCrow
{
public:
    GLLandMan* m_pLandMan;SNATIVEID m_sNativeID;DWORD m_dwGlobID;D3DXVECTOR3 position;
    struct Data{struct Talk{bool IsMARKET(){return true;}}m_sNpcTalkDlg;}data;Data* m_pCrowData;
    GLCrow():m_pLandMan(NULL),m_sNativeID(51,47),m_dwGlobID(47),m_pCrowData(&data){}
    int GetCrow(){return 9;}
    D3DXVECTOR3 GetPosition()const{return position;}int GetBodyRadius()const{return 5;}
};
typedef GLCrow Crow;typedef GLCrow* PGLCROW;const int CROW_NPC=9;
GLCrow* GLLandMan::GetCrow(DWORD id){return npc && npc->m_dwGlobID==id?npc:NULL;}
class GLGaeaServer;
class GLChar
{
public:
    DWORD m_dwCharID,m_dwGaeaID,m_dwClientID,user;GLLandMan* m_pLandMan;D3DXVECTOR3 m_vPos;GLInventory m_cInventory;
    LONGLONG m_lnMoney,buyDebit;bool insertAllowed,insertEffect,openEffect,buyBoxEffect,buyDebitEffect,held,idle,cooling;
    unsigned insertCalls,openCalls,buyCalls,stops,openMask,dirtyCalls;
    bool persistent,bootstrapOpenResult,bootstrapEquipResult;unsigned bootstrapOpenCalls,bootstrapEquipCalls,bootstrapChanges,attackRestarts;
    struct Busy{bool value;Busy():value(false){}bool Valid(){return value;}bool IsOpen(){return value;}bool PathIsActive(){return value;}}
        m_sTrade,m_sPMarket,m_actorMove;
    char lease[37];
    GLGaeaServer* field;SNATIVEID m_sMapID;bool m_bSTATE_STUN,m_bPassenger,m_bVehicle,afk,alive,entry,saleOK;
    unsigned sales;SITEMCUSTOM holdItem;float saleRate;
    struct Confront{bool IsCONFRONTING(){return false;}}m_sCONFTING;
    GLChar():m_dwCharID(20050),m_dwGaeaID(50),m_dwClientID(101),user(20050),m_pLandMan(NULL),m_lnMoney(500000),buyDebit(200000),insertAllowed(true),
        insertEffect(true),openEffect(true),buyBoxEffect(true),buyDebitEffect(true),held(false),idle(true),cooling(false),
        insertCalls(0),openCalls(0),buyCalls(0),stops(0),openMask(7),dirtyCalls(0),persistent(true),bootstrapOpenResult(false),
        bootstrapEquipResult(false),bootstrapOpenCalls(0),bootstrapEquipCalls(0),bootstrapChanges(0),attackRestarts(0)
    {field=NULL;m_sMapID=SNATIVEID(27,0);m_bSTATE_STUN=m_bPassenger=m_bVehicle=afk=false;alive=entry=saleOK=true;sales=0;saleRate=100;
        strcpy_s(lease,"12345678-1234-1234-1234-123456789012");
        m_cInventory.insertCounter=&insertCalls;m_cInventory.roomAllowed=&insertAllowed;m_cInventory.insertEffect=&insertEffect;}
    DWORD GetRanLifeUserNum()const{return user;}const char* GetRanLifeLeaseToken()const{return lease;}
    bool IsRanLifePersistent()const{return persistent;}
    DWORD GetUserID(){return user;}GLGaeaServer* GetRanLifeFieldServer(){return field;}
    bool IsSTATE(DWORD s){return s==EM_GETVA_AFTER?entry:s==EM_ACT_DIE?!alive:false;}
    bool IsServerAFK(){return afk;}bool IsValidBody(){return alive;}WORD GetNowHP(){return alive?100:0;}
    bool IsACTION(int a)const{return a==GLAT_IDLE?idle:!idle;}bool VALID_HOLD_ITEM()const{return held;}int GETBODYRADIUS()const{return 5;}
    const SITEMCUSTOM& GET_HOLD_ITEM(){return holdItem;}float GET_PK_SHOP2SALE(){return saleRate;}
    void StopRanLifeCombat(){++stops;}
    bool IsInsertToInven(CItemDrop*){++groundCalls;fprintf(stderr,"Forbidden synthetic ground pickup\n");abort();}
    void InsertToInven(CItemDrop*){++groundCalls;fprintf(stderr,"Forbidden synthetic ground pickup\n");abort();}
    void SetInventoryDirty(){++dirtyCalls;}
    HRESULT MsgReqInvenBoxOpen(NET_MSG_GENERIC* packet)
    {
        ++openCalls;events.push_back("open");
        GLMSG::SNET_INVEN_BOXOPEN* request=(GLMSG::SNET_INVEN_BOXOPEN*)packet;
        if(openEffect && m_cInventory.FindPosItem(request->wPosX,request->wPosY))
        {
            m_cInventory.DeleteItem(request->wPosX,request->wPosY);
            const SNATIVEID ids[3]={SNATIVEID(4,16),SNATIVEID(5,11),SNATIVEID(6,11)};
            for(unsigned i=0;i<3;++i)if(openMask&(1U<<i))
            {SITEMCUSTOM item;item.sNativeID=ids[i];item.tBORNTIME=wallClock;m_cInventory.InsertItem(item);}
        }
        return S_OK;
    }
    void MsgProcess(NET_MSG_GENERIC* packet)
    {
        if(packet->kind==2){GLMSG::SNETPC_REQ_INVEN_TO_HOLD* h=(GLMSG::SNETPC_REQ_INVEN_TO_HOLD*)packet;
            SINVENITEM* e=m_cInventory.GetItem(h->wPosX,h->wPosY);if(e&&!held){holdItem=e->sItemCustom;held=true;m_cInventory.DeleteItem(h->wPosX,h->wPosY);}return;}
        if(packet->kind==3){if(held && saleOK){++sales;m_lnMoney+=GLItemMan::GetInstance().GetItem(holdItem.sNativeID)->GETSELLPRICE(holdItem.wTurnNum);held=false;}return;}
        if(packet->kind==4){GLMSG::SNETPC_REQ_HOLD_TO_INVEN* r=(GLMSG::SNETPC_REQ_HOLD_TO_INVEN*)packet;
            if(held && m_cInventory.InsertItem(holdItem,r->wPosX,r->wPosY))held=false;return;}
        ++buyCalls;events.push_back("buy");
        GLMSG::SNETPC_REQ_BUY_FROM_NPC* request=(GLMSG::SNETPC_REQ_BUY_FROM_NPC*)packet;
        if(request->wBuyNum!=1)return;
        if(buyBoxEffect){SITEMCUSTOM box;box.sNativeID=SNATIVEID(7,3);box.tBORNTIME=wallClock;m_cInventory.InsertItem(box);}
        if(buyDebitEffect)m_lnMoney-=buyDebit;
    }
};
class GLGaeaServer
{
public:
    bool saveResult;unsigned saves,stops,packets;DWORD packetClient;SINVENITEM packetData;
    GLLandMan home,market;Crow merchant;GLChar* actor;
    GLGaeaServer():saveResult(true),saves(0),stops(0),packets(0),packetClient(0),actor(NULL){merchant.m_pLandMan=&market;market.npc=&merchant;}
    GLLandMan* GetByMapID(SNATIVEID id){return id==SNATIVEID(27,0)?&home:id==SNATIVEID(22,0)?&market:NULL;}
    GLChar* GetCharID(DWORD id){return actor && actor->m_dwCharID==id?actor:NULL;}
    GLChar* GetChar(DWORD id){return actor && actor->m_dwGaeaID==id?actor:NULL;}
    bool IsReserveServerStop(){return false;}bool IsRanLifeHuntEnabled(DWORD){return true;}bool m_bEmptyMsg=false;
    DWORD GetFieldSvrID(){return 0;}DWORD GetServerChannel(){return 0;}
    BOOL SaveRanLifePersistentAI(DWORD){++saves;events.push_back("save");return saveResult;}
    void StopRanLifeHunt(DWORD){++stops;}
    void SENDTOCLIENT(DWORD client,GLMSG::SNETPC_INVEN_INSERT* packet)
    {++packets;packetClient=client;packetData=packet->Data;}
};
struct COdbcManager
{
    static bool available;bool callResult,claimCallResult,statusCallResult;int finishResult,claimResult,statusResult;unsigned finishes,claims,statusQueries;
    COdbcManager():callResult(true),claimCallResult(true),statusCallResult(true),finishResult(1),claimResult(1),statusResult(3),finishes(0),claims(0),statusQueries(0){}
    static COdbcManager& Instance(){static COdbcManager value;return value;}
    static COdbcManager* GetInstance(){return available?&Instance():NULL;}
    bool FinishRanLifeStarterPotion(DWORD,DWORD,DWORD,DWORD,const char*,int& result)
    {++finishes;events.push_back("finish");result=finishResult;return callResult;}
    bool ClaimRanLifeStarterPotion(DWORD,DWORD,DWORD,DWORD,const char*,int& result)
    {++claims;events.push_back("claim");result=claimResult;return claimCallResult;}
    bool QueryRanLifeStarterPotionState(DWORD,DWORD,DWORD,DWORD,const char*,int& result)
    {++statusQueries;events.push_back("status");result=statusResult;return statusCallResult;}
};
bool COdbcManager::available=true;
struct CConsoleMessage{static CConsoleMessage* GetInstance(){static CConsoleMessage value;return &value;}
    void Write(const char*,...) {}};
namespace RanLife
{
    static DWORD generation=3;static AdmissionRevision desiredRevision=9;static bool desiredResult=true;
    static DWORD HunterFieldStateGeneration(const GLChar&){return generation;}
    namespace SupplyDetail
    {
#ifdef RANLIFE_RESTOCK_FIXTURE
#include "SupplyRuntimeUnderTest.inc"
#endif
#include "PotionSupplyIdentityUnderTest.inc"
        struct Offer{Crow* npc;DWORD channel;WORD x,y;LONGLONG price;
            Offer():npc(NULL),channel(0),x(0),y(0),price(200000){}};
        static bool Desired(GLGaeaServer&,GLChar&,HunterSupplyTrip& intent,bool)
        {intent.revision=desiredRevision;intent.originalMap=27;return desiredResult;}
    }
    namespace PotionServiceDetail
    {
#include "PotionServiceAdaptersUnderTest.inc"
        inline void Pause(GLGaeaServer& field,GLChar& actor,const char*){field.StopRanLifeHunt(actor.m_dwCharID);actor.StopRanLifeCombat();}
        inline void LogPendingInventory(GLChar&){} // Diagnostic output is not a mutation port.
        static unsigned repairCalls=0;static bool repairConsumesSlice=false;
        inline bool RepairPending(GLGaeaServer&,GLChar&,Runtime&,DWORD){++repairCalls;return repairConsumesSlice;} // Separate recovery fixture tests mutations.
        static bool StarterSlice(GLGaeaServer& field,GLChar& actor,Runtime& state,DWORD now=1000)
        {
#include "PotionPreClaimBranchUnderTest.inc"
#include "PotionStarterBranchUnderTest.inc"
#include "PotionPendingBranchUnderTest.inc"
            return false;
        }
    }
    static bool MaintainHunterPotions(GLGaeaServer& field,GLChar& actor,DWORD now)
    {
        // Controlled boundary: calls represent a due, authenticated service
        // slice. The claim/grant/pending branches themselves are extracted.
        PotionServiceDetail::Runtime& state=PotionServiceDetail::states[actor.GetRanLifeUserNum()-20050];
        state.bootstrap=false;
        return PotionServiceDetail::StarterSlice(field,actor,state,now);
    }
}
static bool TryOpenInventoryBox(GLChar& actor)
{
    ++actor.bootstrapOpenCalls;if(!actor.bootstrapOpenResult || actor.m_cInventory.items.empty())return false;
    GLInventory::CELL_MAP_ITER item=actor.m_cInventory.items.begin();actor.m_cInventory.DeleteItem(item->first.first,item->first.second);
    ++actor.bootstrapChanges;return true;
}
static bool TryEquipUpgrade(GLChar& actor)
{
    ++actor.bootstrapEquipCalls;if(!actor.bootstrapEquipResult || actor.m_cInventory.items.empty())return false;
    GLInventory::CELL_MAP_ITER item=actor.m_cInventory.items.begin();actor.m_cInventory.DeleteItem(item->first.first,item->first.second);
    ++actor.bootstrapChanges;return true;
}
struct IntegratedState{DWORD nextActionTick;IntegratedState():nextActionTick(0){}};
static const DWORD RANLIFE_MAINTENANCE_ACTION_DELAY=250;
static void IntegratedBlockedSlice(GLGaeaServer& field,GLChar& actor,IntegratedState& state,DWORD now)
{
#include "PotionIntegratedBlockUnderTest.inc"
    ++actor.attackRestarts; // Models the downstream hunt-start path, which must be unreachable on wait.
}
static unsigned checks=0;
#define CHECK(condition) do{++checks;if(!(condition)){printf("FAIL line %d: %s\n",__LINE__,#condition);exit(1);}}while(0)
static void Reset()
{
    events.clear();groundObjects=groundCalls=0;wallClock=1792900000;GLItemMan::GetInstance().items.clear();GLITEMLMT::GetInstance()=GLITEMLMT();
    COdbcManager::available=true;COdbcManager::Instance()=COdbcManager();
    RanLife::PotionServiceDetail::repairCalls=0;RanLife::PotionServiceDetail::repairConsumesSlice=false;
    RanLife::generation=3;RanLife::desiredRevision=9;RanLife::desiredResult=true;
    for(unsigned i=0;i<450;++i)RanLife::PotionServiceDetail::states[i]=RanLife::PotionServiceDetail::Runtime();
    const SNATIVEID ids[3]={SNATIVEID(4,16),SNATIVEID(5,11),SNATIVEID(6,11)};
    for(unsigned i=0;i<3;++i)GLItemMan::GetInstance().items[ids[i].dwID]=SITEM();
    SITEM& box=GLItemMan::GetInstance().items[SNATIVEID(7,3).dwID];box.sBasicOp.emItemType=ITEM_BOX;box.sBasicOp.sNativeID=SNATIVEID(7,3);
}
static void Add(GLChar& actor,SNATIVEID id,__time64_t born=0)
{SITEMCUSTOM item;item.sNativeID=id;item.tBORNTIME=born?born:wallClock;CHECK(actor.m_cInventory.InsertItem(item));}
static void Trio(GLChar& actor,__time64_t born=0)
{Add(actor,SNATIVEID(4,16),born);Add(actor,SNATIVEID(5,11),born);Add(actor,SNATIVEID(6,11),born);}
static void TestStock()
{
    using namespace RanLife::PotionServiceDetail;
    Reset();GLChar actor;CHECK(!Stock(actor,0));Add(actor,SNATIVEID(4,16));CHECK(!Stock(actor,0));
    Add(actor,SNATIVEID(5,11));CHECK(!Stock(actor,0));Add(actor,SNATIVEID(6,11));CHECK(Stock(actor,0));
    actor.cooling=true;CHECK(Stock(actor,60)); // Ownership survives transient native use cooldown.
    for(int invalid=0;invalid<5;++invalid)
    {
        Reset();GLChar a;Trio(a);SINVENITEM* hp=a.m_cInventory.FindPosItem(0,0);
        if(invalid==0)hp->sItemCustom.tBORNTIME=wallClock-43201;
        if(invalid==1)hp->sItemCustom.tBORNTIME=0;
        if(invalid==2)hp->sItemCustom.tBORNTIME=wallClock+1;
        if(invalid==3)hp->sItemCustom.wTurnNum=0;
        if(invalid==4)GLItemMan::GetInstance().items[SNATIVEID(4,16).dwID].sDrugOp.tTIME_LMT=0;
        CHECK(!Stock(a,0));
    }
    Reset();GLChar exact;Trio(exact,wallClock-43200);CHECK(Stock(exact,0) && !Stock(exact,60));
    ++wallClock;CHECK(!Stock(exact,0));
    Reset();GLChar reserve;Trio(reserve,wallClock-43140);CHECK(Stock(reserve,60));
    ++wallClock;CHECK(!Stock(reserve,60) && Stock(reserve,0));
    Reset();GLChar duplicate;Add(duplicate,SNATIVEID(4,16));Add(duplicate,SNATIVEID(4,16));Add(duplicate,SNATIVEID(5,11));
    CHECK(!Stock(duplicate,0));
}
static void TestGrantAndOpen()
{
    using namespace RanLife::PotionServiceDetail;
    Reset();GLGaeaServer field;GLChar actor;
    actor.insertAllowed=false;CHECK(!Grant(field,actor) && !actor.insertCalls && !Box(actor) && !GLITEMLMT::GetInstance().registered);
    actor.insertAllowed=true;actor.insertEffect=false;CHECK(!Grant(field,actor) && actor.insertCalls==1 && !Box(actor));
    actor.insertEffect=true;CHECK(Grant(field,actor) && actor.insertCalls==2 && Box(actor));
    CHECK(Box(actor)->sItemCustom.tBORNTIME==wallClock && Box(actor)->sItemCustom.wTurnNum==1);
    CHECK(actor.m_cInventory.items.size()==1 && actor.dirtyCalls==2 && field.packets==1 && field.packetClient==actor.m_dwClientID);
    CHECK(field.packetData.sItemCustom.sNativeID==SNATIVEID(7,3) && field.packetData.sItemCustom.cGenType==EMGEN_INIT &&
        field.packetData.sItemCustom.lnGenNum==2 && GLITEMLMT::GetInstance().routes==1 && !groundObjects && !groundCalls);
    CHECK(!Grant(field,actor) && actor.insertCalls==2 && GLITEMLMT::GetInstance().registered==2); // Existing box is never duplicated.
    actor.openEffect=false;CHECK(!Open(actor) && actor.openCalls==1 && Box(actor));
    actor.openEffect=true;CHECK(Open(actor) && !Box(actor) && Stock(actor,60));
    Reset();GLGaeaServer f;GLChar noRoom;noRoom.m_cInventory.capacity=2;
    CHECK(!Grant(f,noRoom) && !noRoom.insertCalls && !GLITEMLMT::GetInstance().registered);
    Reset();GLGaeaServer failedField;GLChar failed;failed.m_cInventory.nativeInsertResult=false;
    CHECK(!Grant(failedField,failed) && failed.insertCalls==1 && !Box(failed));
    CHECK(!failed.dirtyCalls && !failedField.packets && GLITEMLMT::GetInstance().registered==1 && !GLITEMLMT::GetInstance().routes);
    Reset();GLChar partial;Add(partial,SNATIVEID(7,3));partial.openMask=3;
    CHECK(!Open(partial) && partial.openCalls==1 && !Stock(partial,0));
}
static void TestComplete()
{
    using namespace RanLife::PotionServiceDetail;
    Reset();GLGaeaServer field;GLChar actor;Trio(actor);events.clear();Runtime state;state.starter=1;
    field.saveResult=false;CHECK(!Complete(field,actor,state));
    CHECK(field.saves==1 && !COdbcManager::Instance().finishes && !state.saved && state.starter==1);
    field.saveResult=true;COdbcManager::Instance().finishResult=0;
    CHECK(!Complete(field,actor,state) && state.saved && state.starter==1);
    CHECK(field.saves==2 && COdbcManager::Instance().finishes==1 && events.size()==3 && events[0]=="save" && events[1]=="save" && events[2]=="finish");
    COdbcManager::Instance().callResult=false;
    CHECK(!Complete(field,actor,state) && field.saves==2 && COdbcManager::Instance().finishes==2);
    COdbcManager::Instance().callResult=true;COdbcManager::Instance().finishResult=1;
    CHECK(Complete(field,actor,state) && state.starter==0 && field.saves==2 && COdbcManager::Instance().finishes==3);
    CHECK(!actor.insertCalls && !actor.openCalls); // Finish retries cannot grant or reopen inventory.
    Reset();GLGaeaServer missingField;GLChar missing;Runtime notReady;notReady.starter=1;
    CHECK(!Complete(missingField,missing,notReady) && !missingField.saves && !COdbcManager::Instance().finishes);
    Reset();GLGaeaServer noDbField;GLChar noDb;Trio(noDb);Runtime pending;pending.starter=1;COdbcManager::available=false;
    CHECK(!Complete(noDbField,noDb,pending) && noDbField.saves==1 && pending.saved && pending.starter==1);
}
static void TestStarterNoRegrant()
{
    using namespace RanLife::PotionServiceDetail;
    Reset();GLGaeaServer field;GLChar actor;Runtime state;state.starter=1;state.claimGeneration=3;state.claimRevision=9;field.saveResult=false;
    CHECK(StarterSlice(field,actor,state));CHECK(state.issued && actor.insertCalls==1 && actor.openCalls==1 && !COdbcManager::Instance().finishes);
    CHECK(StarterSlice(field,actor,state));CHECK(actor.insertCalls==1 && actor.openCalls==1 && field.saves==2);
    field.saveResult=true;COdbcManager::Instance().finishResult=0;
    CHECK(StarterSlice(field,actor,state));CHECK(state.saved && actor.insertCalls==1 && actor.openCalls==1 && field.saves==3);
    CHECK(StarterSlice(field,actor,state));CHECK(actor.insertCalls==1 && actor.openCalls==1 && field.saves==3);
    COdbcManager::Instance().finishResult=1;CHECK(!StarterSlice(field,actor,state) && state.starter==0);
    Reset();GLGaeaServer f;GLChar uncertain;uncertain.insertEffect=false;Runtime once;once.starter=1;once.claimGeneration=3;once.claimRevision=9;
    CHECK(StarterSlice(f,uncertain,once) && once.issued && uncertain.insertCalls==1);
    CHECK(StarterSlice(f,uncertain,once) && uncertain.insertCalls==1 && !f.saves && !COdbcManager::Instance().finishes);
    for(unsigned changed=0;changed<4;++changed)
    {
        Reset();GLGaeaServer guarded;GLChar a;Runtime current;current.starter=1;current.claimGeneration=3;current.claimRevision=9;
        if(changed==0)current.claimGeneration=0;if(changed==1)RanLife::generation=4;
        if(changed==2)RanLife::desiredResult=false;if(changed==3)RanLife::desiredRevision=10;
        CHECK(StarterSlice(guarded,a,current) && current.starter==2 && !a.insertCalls && !a.openCalls && !guarded.saves && !COdbcManager::Instance().finishes);
        CHECK(StarterSlice(guarded,a,current) && !a.insertCalls && !guarded.saves); // Pending review never mints a kit.
    }
}
static void TestPendingOwnedKitOnly()
{
    using namespace RanLife::PotionServiceDetail;
    Reset();GLGaeaServer field;GLChar actor;Trio(actor);events.clear();Runtime pending;pending.starter=2;
    field.saveResult=false;CHECK(StarterSlice(field,actor,pending) && !pending.saved && field.saves==1 && !COdbcManager::Instance().finishes);
    field.saveResult=true;COdbcManager::Instance().finishResult=0;
    CHECK(StarterSlice(field,actor,pending) && pending.saved && field.saves==2 && COdbcManager::Instance().finishes==1);
    COdbcManager::Instance().finishResult=1;
    CHECK(!StarterSlice(field,actor,pending) && pending.starter==0 && field.saves==2 && COdbcManager::Instance().finishes==2);
    CHECK(!actor.insertCalls && !actor.openCalls && !GLITEMLMT::GetInstance().registered && !groundObjects && !groundCalls);
    CHECK(events.size()==4 && events[0]=="save" && events[1]=="save" && events[2]=="finish" && events[3]=="finish");
    Reset();GLGaeaServer boxField;GLChar owned;Add(owned,SNATIVEID(7,3));Runtime boxPending;boxPending.starter=2;
    CHECK(!StarterSlice(boxField,owned,boxPending) && boxPending.starter==0 && owned.openCalls==1 && Stock(owned,60));
    CHECK(!owned.insertCalls && !GLITEMLMT::GetInstance().registered && boxField.saves==1 && COdbcManager::Instance().finishes==1);
    Reset();GLGaeaServer missingField;GLChar missing;Runtime absent;absent.starter=2;
    CHECK(StarterSlice(missingField,missing,absent,2500) && absent.starter==2 && absent.nextCheck==62500);
    CHECK(!missing.insertCalls && !missing.openCalls && !missingField.saves && !COdbcManager::Instance().finishes && !GLITEMLMT::GetInstance().registered);
    Add(missing,SNATIVEID(4,16));CHECK(StarterSlice(missingField,missing,absent) && !missing.insertCalls && !missingField.saves);
    Reset();GLGaeaServer uncertainField;GLChar uncertain;Runtime permission;permission.starter=1;
    permission.claimGeneration=3;permission.claimRevision=9;uncertain.m_cInventory.nativeInsertResult=false;
    CHECK(StarterSlice(uncertainField,uncertain,permission) && permission.issued && uncertain.insertCalls==1);
    CHECK(StarterSlice(uncertainField,uncertain,permission) && uncertain.insertCalls==1 && GLITEMLMT::GetInstance().registered==1);
    CHECK(!uncertainField.saves && !COdbcManager::Instance().finishes && !groundObjects && !groundCalls);
}
static void TestPaidPurchase()
{
    using namespace RanLife::PotionServiceDetail;
    for(unsigned effects=0;effects<4;++effects)
    {
        Reset();GLLandMan land;GLChar actor;actor.m_pLandMan=&land;Crow npc;npc.m_pLandMan=&land;
        RanLife::SupplyDetail::Offer offer;offer.npc=&npc;actor.buyBoxEffect=(effects&1)!=0;actor.buyDebitEffect=(effects&2)!=0;
        CHECK(Buy(actor,offer)==(effects==3));CHECK(actor.buyCalls==1);
        CHECK(actor.m_lnMoney==(actor.buyDebitEffect?300000:500000));
    }
    for(int invalid=0;invalid<9;++invalid)
    {
        Reset();GLLandMan land,other;GLChar actor;actor.m_pLandMan=&land;Crow npc;npc.m_pLandMan=&land;RanLife::SupplyDetail::Offer offer;offer.npc=&npc;
        if(invalid==0)offer.npc=NULL;if(invalid==1)npc.m_pLandMan=&other;if(invalid==2)actor.m_lnMoney=199999;
        if(invalid==3)actor.held=true;if(invalid==4)actor.idle=false;if(invalid==5)actor.m_actorMove.value=true;
        if(invalid==6)actor.m_sTrade.value=true;if(invalid==7)actor.m_sPMarket.value=true;if(invalid==8)npc.position.x=61;
        CHECK(!Buy(actor,offer) && actor.buyCalls==0 && !Box(actor));
    }
    Reset();GLLandMan land;GLChar actor;actor.m_pLandMan=&land;Crow npc;npc.m_pLandMan=&land;RanLife::SupplyDetail::Offer offer;offer.npc=&npc;
    Add(actor,SNATIVEID(7,3));CHECK(!Buy(actor,offer) && !actor.buyCalls);
}
static void TestBootstrapDoesNotStarve()
{
    using namespace RanLife::PotionServiceDetail;
    Reset();GLGaeaServer field;GLChar actor;actor.m_cInventory.capacity=4;actor.bootstrapEquipResult=true;
    for(WORD n=0;n<4;++n)Add(actor,SNATIVEID(WORD(99),n));
    CHECK(!CanClaimStarter(actor));
    Runtime& state=states[0];state.actor=&actor;state.gaea=actor.m_dwGaeaID;strcpy_s(state.lease,actor.lease);
    IntegratedState maintenance;
    for(DWORD slice=0;slice<3;++slice)
    {
        IntegratedBlockedSlice(field,actor,maintenance,1000+slice*1000);
        CHECK(state.starter==-1 && state.bootstrap && !COdbcManager::Instance().claims && !actor.insertCalls);
        CHECK(actor.bootstrapChanges==slice+1 && actor.bootstrapEquipCalls==slice+1 && actor.bootstrapOpenCalls==slice+1);
        CHECK(!actor.attackRestarts && maintenance.nextActionTick==1250+slice*1000);
    }
    CHECK(CanClaimStarter(actor));
    actor.bootstrapEquipResult=false;
    IntegratedBlockedSlice(field,actor,maintenance,5000);
    CHECK(COdbcManager::Instance().claims==1 && COdbcManager::Instance().finishes==1 && state.starter==0 && !state.bootstrap);
    CHECK(actor.insertCalls==1 && actor.openCalls==1 && Stock(actor,60) && actor.attackRestarts==1);
    Reset();GLChar complete;complete.m_cInventory.capacity=3;Trio(complete);
    CHECK(!Room(complete) && CanClaimStarter(complete)); // Full inventory with valid owned kit does not need new space.
    Reset();GLGaeaServer pendingField;GLChar pending;IntegratedState blocked;
    Runtime& review=states[0];review.actor=&pending;review.gaea=pending.m_dwGaeaID;strcpy_s(review.lease,pending.lease);review.starter=2;
    IntegratedBlockedSlice(pendingField,pending,blocked,1000);
    CHECK(review.bootstrap && !pending.insertCalls && !COdbcManager::Instance().claims && !COdbcManager::Instance().finishes && !pending.attackRestarts);
    CHECK(pending.bootstrapOpenCalls==1 && pending.bootstrapEquipCalls==1 && !pending.bootstrapChanges);
    CHECK(BootstrapRequested(pending));
    ++pending.m_dwGaeaID;CHECK(!BootstrapRequested(pending));--pending.m_dwGaeaID;
    pending.lease[0]='9';CHECK(!BootstrapRequested(pending));pending.lease[0]='1';
    GLChar replaced;CHECK(!BootstrapRequested(replaced));
    pending.persistent=false;CHECK(!BootstrapRequested(pending));pending.persistent=true;
    pending.user=pending.m_dwCharID=1;CHECK(!BootstrapRequested(pending));
    Reset();GLGaeaServer openField;GLChar open;open.bootstrapOpenResult=true;open.bootstrapEquipResult=true;
    open.m_cInventory.capacity=4;for(WORD n=0;n<4;++n)Add(open,SNATIVEID(WORD(99),n));
    Runtime& waiting=states[0];waiting.actor=&open;waiting.gaea=open.m_dwGaeaID;strcpy_s(waiting.lease,open.lease);IntegratedState onlyOne;
    IntegratedBlockedSlice(openField,open,onlyOne,1000);
    CHECK(open.bootstrapOpenCalls==1 && !open.bootstrapEquipCalls && open.bootstrapChanges==1 && !open.attackRestarts);
}
static void TestPendingDiscoveryBeforeFullKitRoom()
{
    using namespace RanLife::PotionServiceDetail;
    Reset();GLGaeaServer field;GLChar actor;Runtime state;actor.m_cInventory.capacity=3;
    Add(actor,SNATIVEID(4,16));Add(actor,SNATIVEID(5,11));
    CHECK(!CanClaimStarter(actor)); // One missing potion fits; a complete kit does not.
    COdbcManager::Instance().statusResult=2;repairConsumesSlice=true;
    CHECK(StarterSlice(field,actor,state,1000));
    CHECK(state.starter==2 && !state.bootstrap && repairCalls==1);
    CHECK(COdbcManager::Instance().statusQueries==1 && !COdbcManager::Instance().claims);
    CHECK(!actor.insertCalls && !actor.openCalls && !field.saves);
    Reset();GLGaeaServer absentField;GLChar absent;Runtime fresh;absent.m_cInventory.capacity=2;
    CHECK(StarterSlice(absentField,absent,fresh,1000));
    CHECK(fresh.starter==-1 && fresh.bootstrap && COdbcManager::Instance().statusQueries==1);
    CHECK(!COdbcManager::Instance().claims && !repairCalls && !absent.insertCalls);
    Reset();GLGaeaServer completeField;GLChar complete;Runtime finished;complete.m_cInventory.capacity=2;
    COdbcManager::Instance().statusResult=0;
    CHECK(!StarterSlice(completeField,complete,finished,1000));
    CHECK(finished.starter==0 && !finished.bootstrap && !repairCalls);
    CHECK(COdbcManager::Instance().statusQueries==1 && !COdbcManager::Instance().claims && !complete.insertCalls);
    Reset();GLGaeaServer badField;GLChar bad;Runtime blocked;bad.m_cInventory.capacity=2;
    COdbcManager::Instance().statusCallResult=false;
    CHECK(StarterSlice(badField,bad,blocked,1000));
    CHECK(blocked.starter==-1 && blocked.nextCheck==61000 && !blocked.bootstrap);
    CHECK(!COdbcManager::Instance().claims && !repairCalls && !bad.insertCalls);
}
int main()
{
    TestStock();TestGrantAndOpen();TestComplete();TestStarterNoRegrant();TestPendingOwnedKitOnly();TestPaidPurchase();TestBootstrapDoesNotStarve();TestPendingDiscoveryBeforeFullKitRoom();
    CHECK(!groundObjects && !groundCalls);
    printf("PASS potion service actual adapters checks=%u pointer-bytes=%u; fake native inventory/save/DB/NPC ports\n",checks,unsigned(sizeof(void*)));
    return 0;
}
