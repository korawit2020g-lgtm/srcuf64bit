// Production pickup state machine and grind-admission extraction. Native world,
// movement and canonical item messages are fake boundaries, never game/SQL.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <map>
#include "../Lib_Client/G-Logic/RanLife/RanLife.h"
#include "../Lib_Client/G-Logic/RanLife/RanLifeHunt.h"
#include "../Lib_Client/G-Logic/RanLife/RanLifeHunterLootPolicy.h"
#pragma warning(disable:4201) // Native SNATIVEID union layout fixture.
typedef unsigned long DWORD;typedef unsigned short WORD;typedef unsigned char BYTE;
typedef int BOOL;const BOOL TRUE=1,FALSE=0;
const DWORD GAEAID_NULL=0xffffffffUL,MAXITEM=1000,MAXMONEY=1000;
const int ITEM_SUIT=1,ITEM_CURE=2,ITEM_GRINDING=6,ITEM_QITEM=9;
const int GLAT_IDLE=0,GLAT_MOVE=1,GLAT_ATTACK=2,GLAT_SKILL=3,GLAT_SHOCK=4;
const DWORD EM_GETVA_AFTER=1,EM_REQ_LOGOUT=2,EM_ACT_DIE=4,EM_ACT_WAITING=8;
enum EMSLOT{SLOT_RHAND=0,SLOT_UPPER,SLOT_LOWER,SLOT_HEADGEAR,SLOT_HAND,SLOT_FOOT,SLOT_HOLD,
    SLOT_RFINGER,SLOT_LFINGER,SLOT_REARRING,SLOT_LEARRING,SLOT_TSIZE=32};
enum EMGRINDING_TYPE{EMGRINDING_NONE=0,EMGRINDING_DAMAGE=1,EMGRINDING_DEFENSE=2,
    EMGRINDING_RESIST_FIRE=3,EMGRINDING_NSIZE=8};
const int EMGRINDING_CLASS_ARM=0,EMGRINDING_CLASS_CLOTH=1;
const int EMGRINDING_LEVEL_NORMAL=0,EMGRINDING_LEVEL_HIGH=1,EMGRINDING_LEVEL_TOP=2;
const DWORD GRADE_NORMAL=4,GRADE_HIGH=9;
namespace GLCONST_CHAR{const DWORD wGRADE_MAX=15,wGRADE_MAX_REGI=15;}
const int CROW_ITEM=1,CROW_MONEY=2;
template<size_t N> void StringCchCopyA(char(&out)[N],size_t,const char* in){strncpy_s(out,N,in,_TRUNCATE);}
struct SNATIVEID
{
    union{struct{WORD wMainID,wSubID;};DWORD dwID;};
    SNATIVEID(DWORD main=0,DWORD sub=0):wMainID(WORD(main)),wSubID(WORD(sub)){}
    bool operator==(const SNATIVEID& b)const{return dwID==b.dwID;}
    bool operator!=(const SNATIVEID& b)const{return !(*this==b);}
};
struct SITEMCUSTOM
{
    SNATIVEID sNativeID,nidDISGUISE;__int64 lnGenNum,tBORNTIME;
    DWORD dwPetID,dwVehicleID;BYTE cGenType,cFieldID,cChnID;WORD wTurnNum;DWORD grade;
    SITEMCUSTOM(){memset(this,0,sizeof(*this));sNativeID=SNATIVEID(100,1);lnGenNum=1;cGenType=5;wTurnNum=1;}
    DWORD GETGRADE(EMGRINDING_TYPE)const{return grade;}
};
struct GLPADATA{WORD wLow,wHigh;GLPADATA(WORD low=0,WORD high=0):wLow(low),wHigh(high){}
    bool operator==(const GLPADATA& b)const{return wLow==b.wLow && wHigh==b.wHigh;}};
struct SITEM
{
    struct Basic{int emItemType;WORD wReqLevelDW,wInvenSizeX,wInvenSizeY;SNATIVEID sNativeID;
        Basic():emItemType(ITEM_SUIT),wReqLevelDW(127),wInvenSizeX(1),wInvenSizeY(1),sNativeID(100,1){}}sBasicOp;
    struct Suit{WORD wReModelNum;GLPADATA gdDamage;Suit():wReModelNum(10),gdDamage(1,5){}}sSuitOp;
    struct Grinding{EMGRINDING_TYPE emTYPE;int emCLASS,emLEVEL;
        Grinding():emTYPE(EMGRINDING_DAMAGE),emCLASS(0),emLEVEL(0){}}sGrindingOp;
};
struct SINVENITEM{SITEMCUSTOM sItemCustom;WORD wPosX,wPosY;SINVENITEM():wPosX(0),wPosY(0){}};
struct GLInventory
{
    typedef std::map<DWORD,SINVENITEM*> CELL_MAP;typedef CELL_MAP::iterator CELL_MAP_ITER;
    CELL_MAP items;bool space,overlap;GLInventory():space(true),overlap(false){}
    CELL_MAP* GetItemList(){return &items;}
    SINVENITEM* GetItem(WORD x,WORD y){const DWORD key=DWORD(x)|(DWORD(y)<<16);return items.count(key)?items[key]:NULL;}
    bool FindInsrtable(WORD,WORD,WORD& x,WORD& y){if(!space)return false;
        for(x=0;x<10;++x){y=0;if(!GetItem(x,y) && (!overlap || x!=4))return true;}return false;}
    bool IsInsertable(WORD,WORD,WORD x,WORD y){return space && !GetItem(x,y) && (!overlap || x!=4);}
    void Put(SINVENITEM* item){items[DWORD(item->wPosX)|(DWORD(item->wPosY)<<16)]=item;}
};
struct GLItemMan
{
    SITEM gear,stone,junk;bool known;
    GLItemMan():known(true){stone.sBasicOp.emItemType=ITEM_GRINDING;junk.sBasicOp.emItemType=0;}
    static GLItemMan& GetInstance(){static GLItemMan value;return value;}
    SITEM* GetItem(SNATIVEID id){return !known || id.wMainID==999?NULL:id.wMainID==100?&gear:id.wMainID==11?&stone:&junk;}
};
struct Vec{float x,y,z;Vec(float X=0,float Y=0,float Z=0):x(X),y(Y),z(Z){}};
struct Drop
{
    DWORD dwGlobID;SNATIVEID sMapID;Vec vPos;SITEMCUSTOM sItemCustom;bool owner;
    Drop(DWORD id=1,float x=5):dwGlobID(id),sMapID(27,0),vPos(x,0,0),owner(true){}
    bool IsTakeItem(DWORD,DWORD){return owner;}
};
typedef Drop* PITEMDROP;
struct Coin{DWORD dwGlobID;SNATIVEID sMapID;Vec vPos;__int64 lnAmount;bool owner;
    Coin():dwGlobID(2),sMapID(27,0),vPos(5,0,0),lnAmount(100),owner(true){}
    bool IsTakeItem(DWORD,DWORD){return owner;}};
typedef Coin* PMONEYDROP;
template<class T>struct Node{T Data;Node* pNext;Node(T data=NULL):Data(data),pNext(NULL){}};
typedef Node<PITEMDROP> ITEMDROPNODE;typedef Node<PMONEYDROP> MONEYDROPNODE;
struct QuadData{struct Items{ITEMDROPNODE* m_pHead;Items():m_pHead(NULL){}}m_ItemList;
    struct Money{MONEYDROPNODE* m_pHead;Money():m_pHead(NULL){}}m_MoneyList;};
struct LANDQUADNODE{QuadData* pData;LANDQUADNODE* pFindNext;
    LANDQUADNODE():pData(NULL),pFindNext(NULL){}};
struct BOUDRECT{BOUDRECT(int,int,int,int){}};
struct Tree{LANDQUADNODE* head;Tree():head(NULL){}LANDQUADNODE* GetRootNode(){return head;}
    void FindNodes(BOUDRECT,LANDQUADNODE*,LANDQUADNODE** result){*result=head;}};
struct GLLandMan
{
    Tree tree;std::map<DWORD,PITEMDROP> items;std::map<DWORD,PMONEYDROP> money;bool blocked;
    GLLandMan():blocked(false){}
    Tree* GetLandTree(){return &tree;}
    PITEMDROP GetItem(DWORD id){return items.count(id)?items[id]:NULL;}
    PMONEYDROP GetMoney(DWORD id){return money.count(id)?money[id]:NULL;}
    bool IsLayerSimpleCollision(Vec,Vec){return blocked;}
};
enum MsgKind{TAKE=0,UNWEAR,HOLD,WEAR,RESTORE,SLOTRESTORE,GRIND};
struct NET_MSG_GENERIC{int kind;NET_MSG_GENERIC(int k=0):kind(k){}};
namespace GLMSG{
 struct SNETPC_REQ_FIELD_TO_INVEN:NET_MSG_GENERIC{int emCrow;DWORD dwID;bool bPet;};
 struct SNETPC_REQ_WEAR_TO_INVEN:NET_MSG_GENERIC{EMSLOT emSlot;SNETPC_REQ_WEAR_TO_INVEN():NET_MSG_GENERIC(UNWEAR){}};
 struct SNETPC_REQ_INVEN_TO_HOLD:NET_MSG_GENERIC{WORD wPosX,wPosY;SNETPC_REQ_INVEN_TO_HOLD():NET_MSG_GENERIC(HOLD){}};
 struct SNETPC_REQ_INVEN_TO_WEAR:NET_MSG_GENERIC{EMSLOT emSlot;WORD wPosX,wPosY;SNETPC_REQ_INVEN_TO_WEAR():NET_MSG_GENERIC(WEAR){}};
 struct SNETPC_REQ_HOLD_TO_INVEN:NET_MSG_GENERIC{WORD wPosX,wPosY;SNETPC_REQ_HOLD_TO_INVEN():NET_MSG_GENERIC(RESTORE){}};
 struct SNETPC_REQ_HOLD_TO_SLOT:NET_MSG_GENERIC{EMSLOT emSlot;SNETPC_REQ_HOLD_TO_SLOT():NET_MSG_GENERIC(SLOTRESTORE){}};
 struct SNET_INVEN_GRINDING:NET_MSG_GENERIC{WORD wPosX,wPosY;SNET_INVEN_GRINDING():NET_MSG_GENERIC(GRIND){}};
}
struct GLGaeaServer;
namespace RanLife{enum TownRole{TOWN_HUNTER,TOWN_SHOP,TOWN_AFK};
    struct HuntDeployment{bool active;DWORD map,radius,seed;HuntDeployment():active(true),map(27),radius(500),seed(1){}};}
struct GLChar
{
    DWORD m_dwCharID,m_dwGaeaID,m_dwPartyID,user,state,generation;GLGaeaServer* field;
    bool persistent,body,afk,m_bPassenger,m_bVehicle,m_bSTATE_STUN,held,allowed,insert,bound,uncertain;
    int action;char lease[37];RanLife::TownRole role;SNATIVEID m_sMapID;Vec m_vPos;
    GLLandMan* m_pLandMan;
    struct Move{bool active;Move():active(false){}bool PathIsActive(){return active;}}m_actorMove;
    struct Trade{bool valid;Trade():valid(false){}bool Valid(){return valid;}}m_sTrade;
    struct Market{bool open;Market():open(false){}bool IsOpen(){return open;}}m_sPMarket;
    struct Confront{bool active;Confront():active(false){}bool IsCONFRONTING(){return active;}}m_sCONFTING;
    struct HP{WORD wNow,wMax;HP():wNow(100),wMax(100){}}m_sHP;
    bool commerce,supply,moveOkay;int takes,coins,starts,stops,upgrades;
    GLInventory m_cInventory;std::map<EMSLOT,SITEMCUSTOM> slots;SITEMCUSTOM holdItem;
    bool restoreFail,wearFail,grindFail,grindDestroy;int grinds,dirty;
    GLChar():m_dwCharID(20050),m_dwGaeaID(50),m_dwPartyID(1),user(20050),state(EM_GETVA_AFTER),generation(1),field(NULL),
        persistent(true),body(true),afk(false),m_bPassenger(false),m_bVehicle(false),m_bSTATE_STUN(false),held(false),allowed(true),insert(true),bound(true),uncertain(false),
        action(GLAT_IDLE),role(RanLife::TOWN_HUNTER),m_sMapID(27,0),m_pLandMan(NULL),
        commerce(false),supply(false),moveOkay(true),takes(0),coins(0),starts(0),stops(0),upgrades(0),
        restoreFail(false),wearFail(false),grindFail(false),grindDestroy(false),grinds(0),dirty(0)
    {strcpy_s(lease,"12345678-1234-1234-1234-123456789abc");}
    DWORD GetRanLifeUserNum()const{return user;}DWORD GetUserID()const{return user;}
    bool IsRanLifePersistent()const{return persistent;}const char* GetRanLifeLeaseToken()const{return lease;}
    GLGaeaServer* GetRanLifeFieldServer()const{return field;}
    bool IsSTATE(DWORD flag)const{return (state&flag)!=0;}bool IsACTION(int a)const{return action==a;}
    bool IsValidBody()const{return body;}bool IsServerAFK()const{return afk;}
    bool CanRunRanLifeHunt(){return allowed;}bool VALID_HOLD_ITEM(){return held;}
    EMSLOT GetCurRHand(){return SLOT_RHAND;}
    bool VALID_SLOT_ITEM(EMSLOT slot){return slots.count(slot)!=0;}
    SITEMCUSTOM& GET_SLOT_ITEM(EMSLOT slot){return slot==SLOT_HOLD?holdItem:slots[slot];}
    SITEMCUSTOM& GET_HOLD_ITEM(){return holdItem;}
    SITEM* GET_SLOT_ITEMDATA(EMSLOT slot){return (slot==SLOT_HOLD?held:VALID_SLOT_ITEM(slot))?
        GLItemMan::GetInstance().GetItem(GET_SLOT_ITEM(slot).sNativeID):NULL;}
    bool IsCoolTime(SNATIVEID){return false;}void SetInventoryDirty(){++dirty;}
    bool IsInsertToInven(PITEMDROP){return insert;}DWORD GetBodyRadius(){return 0;}
    void StopRanLifeCombat(){action=GLAT_IDLE;m_actorMove.active=false;}
    void StopRanLifeMove(){++stops;action=GLAT_IDLE;m_actorMove.active=false;}
    bool BeginRanLifeMove(Vec,BOOL){++starts;if(!moveOkay)return false;action=GLAT_MOVE;m_actorMove.active=true;return true;}
    void MsgProcess(NET_MSG_GENERIC* raw)
    {
        if(raw->kind==UNWEAR){EMSLOT slot=((GLMSG::SNETPC_REQ_WEAR_TO_INVEN*)raw)->emSlot;
            if(!held && slots.count(slot)){holdItem=slots[slot];held=true;slots.erase(slot);WORD x=0,y=0;
                if(m_cInventory.FindInsrtable(1,1,x,y)){SINVENITEM* cell=new SINVENITEM;cell->wPosX=x;cell->wPosY=y;
                    cell->sItemCustom=holdItem;m_cInventory.Put(cell);held=false;}}return;}
        if(raw->kind==HOLD){GLMSG::SNETPC_REQ_INVEN_TO_HOLD* m=(GLMSG::SNETPC_REQ_INVEN_TO_HOLD*)raw;
            SINVENITEM* cell=m_cInventory.GetItem(m->wPosX,m->wPosY);if(!held && cell){holdItem=cell->sItemCustom;held=true;
                m_cInventory.items.erase(DWORD(m->wPosX)|(DWORD(m->wPosY)<<16));}return;}
        if(raw->kind==WEAR){GLMSG::SNETPC_REQ_INVEN_TO_WEAR* m=(GLMSG::SNETPC_REQ_INVEN_TO_WEAR*)raw;
            SINVENITEM* cell=m_cInventory.GetItem(m->wPosX,m->wPosY);if(!held && cell){holdItem=cell->sItemCustom;held=true;
                m_cInventory.items.erase(DWORD(m->wPosX)|(DWORD(m->wPosY)<<16));if(!wearFail && !slots.count(m->emSlot)){slots[m->emSlot]=holdItem;held=false;}}return;}
        if(raw->kind==RESTORE){GLMSG::SNETPC_REQ_HOLD_TO_INVEN* m=(GLMSG::SNETPC_REQ_HOLD_TO_INVEN*)raw;
            if(held && !restoreFail && m_cInventory.IsInsertable(1,1,m->wPosX,m->wPosY)){SINVENITEM* cell=new SINVENITEM;
                cell->wPosX=m->wPosX;cell->wPosY=m->wPosY;cell->sItemCustom=holdItem;m_cInventory.Put(cell);held=false;}return;}
        if(raw->kind==SLOTRESTORE){EMSLOT slot=((GLMSG::SNETPC_REQ_HOLD_TO_SLOT*)raw)->emSlot;
            if(held && !slots.count(slot)){slots[slot]=holdItem;held=false;}return;}
        GLMSG::SNETPC_REQ_FIELD_TO_INVEN* take=(GLMSG::SNETPC_REQ_FIELD_TO_INVEN*)raw;
        if(take->emCrow==CROW_ITEM && m_pLandMan->GetItem(take->dwID)){++takes;m_pLandMan->items.erase(take->dwID);}
        if(take->emCrow==CROW_MONEY && m_pLandMan->GetMoney(take->dwID)){++coins;m_pLandMan->money.erase(take->dwID);}
    }
    void MsgReqInvenGrinding(NET_MSG_GENERIC* raw)
    {
        GLMSG::SNET_INVEN_GRINDING* m=(GLMSG::SNET_INVEN_GRINDING*)raw;
        SINVENITEM* target=m_cInventory.GetItem(m->wPosX,m->wPosY);if(!held || !target)return;
        ++grinds;if(holdItem.wTurnNum)--holdItem.wTurnNum;if(!holdItem.wTurnNum)held=false;
        if(grindDestroy)m_cInventory.items.erase(DWORD(m->wPosX)|(DWORD(m->wPosY)<<16));
        else if(!grindFail)++target->sItemCustom.grade;
    }
};
struct GLGaeaServer
{
    GLChar* actor;GLLandMan* land;RanLife::HuntDeployment deployment;bool enabled,stop,m_bEmptyMsg;int stopped;
    GLGaeaServer(GLChar& a,GLLandMan& l):actor(&a),land(&l),enabled(true),stop(false),m_bEmptyMsg(false),stopped(0){a.field=this;a.m_pLandMan=&l;}
    const RanLife::HuntDeployment* GetRanLifeDeployment(DWORD){return &deployment;}
    GLChar* GetCharID(DWORD id){return actor && actor->m_dwCharID==id?actor:NULL;}
    GLChar* GetChar(DWORD id){return actor && actor->m_dwGaeaID==id?actor:NULL;}
    GLLandMan* GetByMapID(SNATIVEID map){return actor && actor->m_sMapID==map?land:NULL;}
    bool IsRanLifeHuntEnabled(DWORD){return enabled;}bool IsReserveServerStop(){return stop;}
    void StopRanLifeHunt(DWORD){++stopped;}
};
namespace RanLife{
    __int64 HunterEquipmentScore(const SITEMCUSTOM& custom,const SITEM& item)
    {return __int64(item.sBasicOp.wReqLevelDW)*1000+custom.grade;} // Score boundary; actual scorer native-compiled separately.
    unsigned HunterJewelrySlot(GLChar&,bool);
    inline TownRole GetTownRole(const GLChar& a){return a.role;}
    inline bool IsCommerceBusy(const GLChar& a){return a.commerce;}
    inline bool IsHunterSupplyBusy(const GLChar& a){return a.supply;}
    inline bool HasHunterFieldStateBinding(const GLChar& a){return a.bound;}
    inline DWORD HunterFieldStateGeneration(const GLChar& a){return a.generation;}
    inline bool IsHunterPotionRecoveryUncertain(const GLChar& a){return a.uncertain;}
}
struct CConsoleMessage{static CConsoleMessage* GetInstance(){static CConsoleMessage c;return &c;}void Write(const char*,...){}};
#include "RanLifeHunterLootAdapterUnderTest.inc"
static DWORD checks=0;
#define CHECK(x) do{++checks;if(!(x)){printf("FAIL %d: %s\n",__LINE__,#x);exit(1);}}while(0)
struct World
{
    GLChar actor;GLLandMan land;GLGaeaServer field;QuadData data;LANDQUADNODE node;Drop drop;ITEMDROPNODE entry;
    World():field(actor,land),entry(&drop)
    {for(DWORD i=0;i<450;++i)RanLife::HunterLootDetail::states[i]=RanLife::HunterLootDetail::Runtime();
        GLItemMan::GetInstance()=GLItemMan();node.pData=&data;data.m_ItemList.m_pHead=&entry;land.tree.head=&node;land.items[drop.dwGlobID]=&drop;}
};
static void TestPickups()
{
    {World w;w.actor.action=GLAT_ATTACK;CHECK(RanLife::MaintainHunterLoot(w.field,w.actor,0));CHECK(w.actor.takes==1 && w.field.stopped==1);}
    {World w;w.actor.action=GLAT_SKILL;CHECK(!RanLife::MaintainHunterLoot(w.field,w.actor,0));CHECK(w.actor.takes==0 && !w.field.stopped);}
    {World w;w.drop.owner=false;CHECK(!RanLife::MaintainHunterLoot(w.field,w.actor,0));CHECK(!w.actor.takes);}
    {World w;w.land.items.clear();CHECK(!RanLife::MaintainHunterLoot(w.field,w.actor,0));CHECK(!w.actor.takes);}
    {World w;w.drop.dwGlobID=MAXITEM;CHECK(!RanLife::MaintainHunterLoot(w.field,w.actor,0));CHECK(!w.actor.takes);}
    {World w;w.land.blocked=true;CHECK(!RanLife::MaintainHunterLoot(w.field,w.actor,0));CHECK(!w.actor.takes);}
    {World w;w.actor.insert=false;CHECK(!RanLife::MaintainHunterLoot(w.field,w.actor,0));CHECK(!w.actor.takes);}
    {World w;w.actor.insert=false;GLItemMan::GetInstance().gear.sBasicOp.emItemType=ITEM_QITEM;
        CHECK(RanLife::MaintainHunterLoot(w.field,w.actor,0));CHECK(w.actor.takes==1);}
    {World w;w.drop.vPos.x=81;CHECK(!RanLife::MaintainHunterLoot(w.field,w.actor,0));CHECK(!w.actor.starts);}
    {World w;w.data.m_ItemList.m_pHead=NULL;Coin coin;MONEYDROPNODE entry(&coin);w.data.m_MoneyList.m_pHead=&entry;w.land.money[2]=&coin;
        CHECK(RanLife::MaintainHunterLoot(w.field,w.actor,0));CHECK(w.actor.coins==1 && !w.actor.takes);}
}
static void TestCoinFairness()
{
    {World w;Coin coin;MONEYDROPNODE money(&coin);w.data.m_MoneyList.m_pHead=&money;
        for(DWORD turn=0;turn<4;++turn){w.land.items[w.drop.dwGlobID]=&w.drop;w.land.money[coin.dwGlobID]=&coin;
            CHECK(RanLife::MaintainHunterLoot(w.field,w.actor,turn*1000));}
        CHECK(w.actor.coins==2 && w.actor.takes==2);}
    {World w;Drop drops[64];ITEMDROPNODE nodes[64];
        for(DWORD i=0;i<64;++i){drops[i].dwGlobID=10+i;drops[i].owner=false;nodes[i].Data=&drops[i];
            nodes[i].pNext=i==63?NULL:&nodes[i+1];w.land.items[10+i]=&drops[i];}
        w.data.m_ItemList.m_pHead=&nodes[0];
        CHECK(!RanLife::MaintainHunterLoot(w.field,w.actor,0)); // Rotate to item-first.
        Coin coin;MONEYDROPNODE money(&coin);w.data.m_MoneyList.m_pHead=&money;w.land.money[2]=&coin;
        CHECK(RanLife::MaintainHunterLoot(w.field,w.actor,1000));CHECK(w.actor.coins==1 && !w.actor.takes);}
    {World w;Coin coin;coin.owner=false;MONEYDROPNODE money(&coin);w.data.m_MoneyList.m_pHead=&money;w.land.money[2]=&coin;
        CHECK(RanLife::MaintainHunterLoot(w.field,w.actor,0));CHECK(w.actor.coins==0 && w.actor.takes==1);}
}
static void TestJewelrySlots()
{
    using namespace RanLife;World w;GLChar& a=w.actor;SITEMCUSTOM low,high;low.grade=1;high.grade=9;
    CHECK(HunterJewelrySlot(a,true)==SLOT_RFINGER);CHECK(HunterJewelrySlot(a,false)==SLOT_REARRING);
    a.slots[SLOT_RFINGER]=high;a.slots[SLOT_REARRING]=high;
    CHECK(HunterJewelrySlot(a,true)==SLOT_LFINGER);CHECK(HunterJewelrySlot(a,false)==SLOT_LEARRING);
    a.slots[SLOT_LFINGER]=low;a.slots[SLOT_LEARRING]=low;
    CHECK(HunterJewelrySlot(a,true)==SLOT_LFINGER);CHECK(HunterJewelrySlot(a,false)==SLOT_LEARRING);
    a.slots[SLOT_RFINGER]=low;a.slots[SLOT_LFINGER]=high;
    a.slots[SLOT_REARRING]=low;a.slots[SLOT_LEARRING]=high;
    CHECK(HunterJewelrySlot(a,true)==SLOT_RFINGER);CHECK(HunterJewelrySlot(a,false)==SLOT_REARRING);
    a.slots[SLOT_RFINGER].sNativeID=SNATIVEID(999,1);CHECK(HunterJewelrySlot(a,true)==SLOT_RFINGER);
    a.slots[SLOT_RFINGER]=high;a.slots[SLOT_LFINGER].sNativeID=SNATIVEID(999,1);CHECK(HunterJewelrySlot(a,true)==SLOT_LFINGER);
    a.slots[SLOT_RFINGER]=low;a.slots[SLOT_LFINGER]=low;CHECK(HunterJewelrySlot(a,true)==SLOT_RFINGER);
}
static void TestOwnership()
{
    for(DWORD bit=0;bit<16;++bit)
    {
        World w;
        switch(bit){case 0:w.actor.persistent=false;break;case 1:w.actor.user=1;break;case 2:w.actor.m_dwCharID=20051;break;
        case 3:w.actor.field=NULL;break;case 4:w.actor.m_pLandMan=NULL;break;case 5:w.field.enabled=false;break;
        case 6:w.field.deployment.active=false;break;case 7:w.field.deployment.map=22;break;case 8:w.actor.bound=false;break;
        case 9:w.actor.role=RanLife::TOWN_AFK;break;case 10:w.actor.lease[0]=0;break;case 11:w.field.stop=true;break;
        case 12:w.field.m_bEmptyMsg=true;break;case 13:w.actor.role=RanLife::TOWN_SHOP;break;case 14:w.actor.allowed=false;break;
        case 15:w.actor.uncertain=true;break;}
        CHECK(!RanLife::MaintainHunterLoot(w.field,w.actor,0));CHECK(!w.actor.takes && !w.actor.starts);
    }
}
static void TestChase()
{
    {World w;w.drop.vPos.x=60;CHECK(RanLife::MaintainHunterLoot(w.field,w.actor,0));CHECK(w.actor.starts==1 && !w.actor.takes);
        w.actor.m_vPos.x=50;CHECK(RanLife::MaintainHunterLoot(w.field,w.actor,100));CHECK(w.actor.takes==1 && w.actor.stops==1);}
    {World w;w.drop.vPos.x=60;CHECK(RanLife::MaintainHunterLoot(w.field,w.actor,0));
        ++w.drop.sItemCustom.lnGenNum;CHECK(RanLife::MaintainHunterLoot(w.field,w.actor,1));CHECK(!w.actor.takes && w.actor.stops==1);}
    {World w;w.drop.vPos.x=60;CHECK(RanLife::MaintainHunterLoot(w.field,w.actor,0));
        ++w.actor.generation;CHECK(RanLife::MaintainHunterLoot(w.field,w.actor,1));CHECK(w.actor.stops==1);}
    {World w;w.drop.vPos.x=60;CHECK(RanLife::MaintainHunterLoot(w.field,w.actor,0));
        CHECK(RanLife::MaintainHunterLoot(w.field,w.actor,5000));CHECK(w.actor.stops==1 && !w.actor.takes);}
    {World w;w.drop.vPos.x=60;CHECK(RanLife::MaintainHunterLoot(w.field,w.actor,0));
        w.actor.m_vPos.x=101;CHECK(RanLife::MaintainHunterLoot(w.field,w.actor,1));CHECK(w.actor.stops==1);}
    {World w;w.drop.vPos.x=60;w.actor.m_sHP.wNow=49;CHECK(!RanLife::MaintainHunterLoot(w.field,w.actor,0));CHECK(!w.actor.starts);}
    {World w;w.drop.vPos.x=60;w.actor.moveOkay=false;CHECK(!RanLife::MaintainHunterLoot(w.field,w.actor,0));CHECK(w.actor.starts==1);}
    {World w;w.drop.vPos.x=60;CHECK(RanLife::MaintainHunterLoot(w.field,w.actor,0));w.actor.lease[0]='a';
        CHECK(!RanLife::MaintainHunterLoot(w.field,w.actor,1));CHECK(!w.actor.stops);}
}
static void TestGrindAndScores()
{
    using namespace RanLife;SITEM gear,stone;stone.sBasicOp.emItemType=ITEM_GRINDING;SITEMCUSTOM custom;
    SITEMCUSTOM other=custom;++other.cFieldID;CHECK(!HunterLootDetail::SamePhysical(custom,other));
    other=custom;++other.cChnID;CHECK(!HunterLootDetail::SamePhysical(custom,other));
    other=custom;++other.grade;CHECK(HunterLootDetail::SamePhysical(custom,other));
    CHECK(HunterLootDetail::GrindMatches(custom,gear,stone));
    custom.grade=4;CHECK(!HunterLootDetail::GrindMatches(custom,gear,stone));stone.sGrindingOp.emLEVEL=1;
    CHECK(HunterLootDetail::GrindMatches(custom,gear,stone));custom.grade=6;CHECK(!HunterLootDetail::GrindMatches(custom,gear,stone));
    custom.grade=0;stone.sGrindingOp.emCLASS=EMGRINDING_CLASS_CLOTH;CHECK(!HunterLootDetail::GrindMatches(custom,gear,stone));
    gear.sSuitOp.gdDamage=GLPADATA();stone.sGrindingOp.emTYPE=EMGRINDING_DEFENSE;CHECK(HunterLootDetail::GrindMatches(custom,gear,stone));
    stone.sGrindingOp.emTYPE=EMGRINDING_RESIST_FIRE;custom.grade=4;CHECK(HunterLootDetail::GrindMatches(custom,gear,stone));
    custom.grade=5;CHECK(!HunterLootDetail::GrindMatches(custom,gear,stone));custom.grade=0;
    gear.sBasicOp.wReqLevelDW=109;CHECK(!HunterLootDetail::GrindMatches(custom,gear,stone));
    gear.sBasicOp.wReqLevelDW=136;CHECK(!HunterLootDetail::GrindMatches(custom,gear,stone));
    CHECK(HunterLootEquipmentRank(110,0,0,0,0,0,0,0)>HunterLootEquipmentRank(109,200000,200000,200000,1000000,10000,200000,200000));
    for(DWORD level=0;level<=135;++level)
    {CHECK(HunterLootEquipmentRank(level,1,1,1,1,1,1,1)>HunterLootEquipmentRank(level,0,0,0,0,0,0,0));
        CHECK(HunterLootEquipmentRank(level,-1,-1,-1,-1,-1,-1,-1)==HunterLootEquipmentRank(level,0,0,0,0,0,0,0));}
    for(DWORD max=0;max<20;++max){CHECK(HunterLootGradeCap(false,max)<=6 && HunterLootGradeCap(false,max)<=max);
        CHECK(HunterLootGradeCap(true,max)<=5 && HunterLootGradeCap(true,max)<=max);}
}
static void TestActualUpgradeAdapter()
{
    using namespace RanLife;
    for(DWORD outcome=0;outcome<4;++outcome)
    {
        World w;w.data.m_ItemList.m_pHead=NULL;SITEMCUSTOM gear;gear.grade=3;w.actor.slots[SLOT_RHAND]=gear;
        SINVENITEM stone;stone.wPosX=4;stone.sItemCustom.sNativeID=SNATIVEID(11,0);stone.sItemCustom.wTurnNum=2;
        w.actor.m_cInventory.Put(&stone);w.actor.grindFail=outcome==1;w.actor.grindDestroy=outcome==2;
        w.actor.restoreFail=outcome==3;
        CHECK(MaintainHunterLoot(w.field,w.actor,0));CHECK(w.actor.grinds==1 && w.actor.dirty==1);
        CHECK(w.field.stopped==1);
        if(outcome==3){CHECK(w.actor.held && HunterLootDetail::states[0].repair);
            w.actor.restoreFail=false;CHECK(MaintainHunterLoot(w.field,w.actor,1));CHECK(!w.actor.held && !HunterLootDetail::states[0].repair);}
        CHECK(w.actor.VALID_SLOT_ITEM(SLOT_RHAND)==(outcome!=2));
        if(outcome!=2)CHECK(w.actor.GET_SLOT_ITEM(SLOT_RHAND).grade==(outcome==1?3U:4U));
        SINVENITEM* remaining=HunterLootDetail::FindPhysical(w.actor,stone.sItemCustom);
        CHECK(remaining && remaining->sItemCustom.wTurnNum==1);
        CHECK(!MaintainHunterLoot(w.field,w.actor,1000));CHECK(w.actor.grinds==1); // Cooldown prevents retry flood.
    }
    {World w;w.data.m_ItemList.m_pHead=NULL;SITEMCUSTOM gear;w.actor.slots[SLOT_RHAND]=gear;
        SINVENITEM stone;stone.sItemCustom.sNativeID=SNATIVEID(11,0);w.actor.m_cInventory.Put(&stone);
        w.actor.m_cInventory.space=false;CHECK(!MaintainHunterLoot(w.field,w.actor,0));CHECK(!w.actor.grinds && !w.actor.held);}
    {World w;w.actor.held=true;w.actor.holdItem.sNativeID=SNATIVEID(11,0);w.actor.m_cInventory.overlap=true;
        CHECK(HunterLootDetail::RestoreHold(w.actor,4,0));CHECK(!w.actor.held);
        CHECK(!w.actor.m_cInventory.GetItem(4,0) && w.actor.m_cInventory.GetItem(0,0));}
}
int main(){TestPickups();TestCoinFairness();TestJewelrySlots();TestOwnership();TestChase();TestGrindAndScores();
    TestActualUpgradeAdapter();
    printf("PASS actual loot pickup/native-grind adapters checks=%lu pointer-bytes=%u (fake movement/native item/RNG boundary)\n",checks,unsigned(sizeof(void*)));return 0;}
