// Extracted production adapter. Canonical engine/DB calls are fake boundaries;
// this test does not represent an actual SQL save, trade, purchase or game run.
#include <map>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../Lib_Client/G-Logic/RanLife/RanLifeCommercePolicy.h"
typedef unsigned long DWORD;
typedef unsigned short WORD;
typedef unsigned char BYTE;
typedef int BOOL;
typedef long HRESULT;
const HRESULT S_OK=0;
#define FAILED(value) ((value)<0)
const BOOL TRUE=1,FALSE=0;
const DWORD GAEAID_NULL=0xffffffffUL;
const int GLAT_IDLE=0,GLAT_ATTACK=1;
const DWORD EM_GETVA_AFTER=1,EM_REQ_LOGOUT=2,EM_ACT_DIE=4,EM_ACT_WAITING=8;
const int ITEM_QITEM=9,ITEM_PET_CARD=10,ITEM_VEHICLE=11,ITEM_LOUDSPEAKER=12;
const int ITEM_SUIT=1,ITEM_CURE=2,ITEM_GRINDING=6;
const int ITEM_DRUG_HP=1,ITEM_DRUG_MP=2,ITEM_DRUG_SP=3;
const int SUIT_FINGER=7,EMGRINDING_RESIST_FIRE=3,EMGRINDING_RESIST_SPIRIT=7,EMGRINDING_LEVEL_HIGH=1;
const DWORD MAXCROW=8;const int CROW_NPC=2;typedef __int64 LONGLONG;
const int USER_GM3=3,CHAT_TYPE_NORMAL=0,CHAT_MSG_SIZE=255,MAX_ITEMLINK_NAME_SIZE=100;
inline int UserPrivilegeRank(DWORD value){return int(value);}
template<size_t N> static void StringCchCopy(char(&target)[N],size_t,const char* value)
{strncpy_s(target,N,value,_TRUNCATE);}
struct SNATIVEID
{
    WORD wMainID,wSubID;
    DWORD dwID;
    SNATIVEID(DWORD main=0,DWORD sub=0):wMainID(WORD(main)),wSubID(WORD(sub)),dwID(main|(sub<<16)){}
    bool operator==(const SNATIVEID& b)const{return dwID==b.dwID;}
    bool operator!=(const SNATIVEID& b)const{return !(*this==b);}
};
struct SITEMLINK
{
    bool bUSE;SNATIVEID sNativeID;__int64 lnGenNum;char szName[MAX_ITEMLINK_NAME_SIZE];
    SITEMLINK():bUSE(false),lnGenNum(0){szName[0]=0;}
};
struct SITEMCUSTOM
{
    SNATIVEID sNativeID,nidDISGUISE;
    __int64 lnGenNum;
    BYTE cGenType,cFieldID,cChnID,grade;
    DWORD dwPetID,dwVehicleID;
    WORD wTurnNum;
    SITEMCUSTOM(){memset(this,0,sizeof(*this));sNativeID=SNATIVEID(100,1);lnGenNum=55;cGenType=5;grade=7;wTurnNum=1;}
    void Convert(SITEMLINK& link){link.sNativeID=sNativeID;link.lnGenNum=lnGenNum;}
};
struct SINVENITEM
{
    SITEMCUSTOM sItemCustom;WORD wPosX,wPosY;
    SINVENITEM():wPosX(0),wPosY(0){}
};
struct SITEM
{
    struct Basic
    {
        bool exchange,eventItem;WORD wInvenSizeX,wInvenSizeY,wReqLevelDW;int emItemType;
        DWORD dwBuyPrice,dwReqContributionPoint,dwReqActivityPoint;SNATIVEID sNativeID;
        Basic():exchange(true),eventItem(false),wInvenSizeX(1),wInvenSizeY(1),wReqLevelDW(0),emItemType(0),
            dwBuyPrice(300),dwReqContributionPoint(0),dwReqActivityPoint(0),sNativeID(100,1){}
        bool IsEXCHANGE()const{return exchange;}
        bool IsEVENT()const{return eventItem;}
    }sBasicOp;
    struct Drug{int emDrug;Drug():emDrug(0){}}sDrugOp;
    struct Grinding{int emTYPE,emLEVEL;Grinding():emTYPE(1),emLEVEL(0){}}sGrindingOp;
    struct Suit{int emSuit;Suit():emSuit(0){}}sSuitOp;
    DWORD applies;
    bool timed,pile;
    SITEM():applies(1),timed(false),pile(false){}
    bool IsTIMELMT()const{return timed;}
    bool ISPILE()const{return pile;}
    DWORD GETAPPLYNUM()const{return applies;}
    const char* GetName(){return "Monster Gem";}
};
struct GLItemMan
{
    SITEM item,megaphone,material,alternate;bool valid;
    GLItemMan():valid(true){megaphone.sBasicOp.emItemType=ITEM_LOUDSPEAKER;
        material.sBasicOp.emItemType=ITEM_GRINDING;material.sBasicOp.sNativeID=SNATIVEID(11,1);material.pile=true;
        alternate.sBasicOp.sNativeID=SNATIVEID(100,2);}
    static GLItemMan& GetInstance(){static GLItemMan v;return v;}
    SITEM* GetItem(SNATIVEID id){return valid && id.dwID==SNATIVEID(100,1).dwID ? &item :
        valid && id.dwID==SNATIVEID(101,1).dwID ? &megaphone :
        valid && id.dwID==SNATIVEID(11,1).dwID ? &material :
        valid && id.dwID==SNATIVEID(100,2).dwID ? &alternate : NULL;}
};
struct GLInventory
{
    typedef std::map<DWORD,SINVENITEM*> CELL_MAP;
    typedef CELL_MAP::iterator CELL_MAP_ITER;
    CELL_MAP items;bool space;
    GLInventory():space(true){}
    CELL_MAP* GetItemList(){return &items;}
    SINVENITEM* GetItem(WORD x,WORD y){CELL_MAP_ITER i=items.find(DWORD(x)|(DWORD(y)<<16));return i==items.end()?NULL:i->second;}
    BOOL FindInsrtable(WORD,WORD,WORD& x,WORD& y){x=1;y=1;return space?TRUE:FALSE;}
    void Add(SINVENITEM* item){items[DWORD(item->wPosX)|(DWORD(item->wPosY)<<16)]=item;}
    SINVENITEM* FindItem(int type)
    {
        for(CELL_MAP_ITER i=items.begin();i!=items.end();++i)
        {SITEM* definition=GLItemMan::GetInstance().GetItem(i->second->sItemCustom.sNativeID);
            if(definition && definition->sBasicOp.emItemType==type)return i->second;}
        return NULL;
    }
    DWORD CountTurnItem(SNATIVEID id)
    {DWORD count=0;for(CELL_MAP_ITER i=items.begin();i!=items.end();++i)
        if(i->second->sItemCustom.sNativeID==id)count+=i->second->sItemCustom.wTurnNum;return count;}
};
struct SSALEITEM
{
    bool bSOLD;SNATIVEID sINVENPOS;SITEMCUSTOM sITEMCUSTOM;DWORD dwNUMBER;__int64 llPRICE;
    SSALEITEM():bSOLD(false),dwNUMBER(1),llPRICE(5000){}
};
struct GLPrivateMarket
{
    enum{EMMAX_SALE_NUM=24};
    typedef std::map<DWORD,SSALEITEM> MAPITEM;
    typedef MAPITEM::iterator MAPITEM_ITER;
    MAPITEM listed;bool open;
    GLPrivateMarket():open(false){}
    bool IsOpen(){return open;}
    MAPITEM& GetItemList(){return listed;}
    DWORD GetItemNum(){return DWORD(listed.size());}
};
struct GLTrade
{
    DWORD target;bool locked,agreed;float block;GLInventory box;
    GLTrade():target(GAEAID_NULL),locked(false),agreed(false),block(3){}
    bool Valid(){return target!=GAEAID_NULL;}
    DWORD GetTarget(){return target;}
    void Reset(){target=GAEAID_NULL;locked=false;agreed=false;block=3;box.items.clear();}
    bool IsAgreeAble(){return block<=0;}
    GLInventory& GetTradeBox(){return box;}
    void FrameMove(float elapsed){block-=elapsed;if(block<0)block=0;}
};
struct FakeMove{bool active;FakeMove():active(false){}bool PathIsActive(){return active;}};
struct FakePassenger{bool active;FakePassenger():active(false){}bool Valid(){return active;}};
struct FakeConfront{bool active;FakeConfront():active(false){}bool IsCONFRONTING(){return active;}};
struct GLLandMan;
struct FakeCrowData
{
    GLInventory sale;LONGLONG price;
    struct Talk{bool IsMARKET(){return true;}}m_sNpcTalkDlg;
    FakeCrowData():price(300){}
    DWORD GetSaleNum(){return 1;}
    GLInventory* GetSaleInven(DWORD){return &sale;}
    LONGLONG GetNpcSellPrice(DWORD){return price;}
};
struct FakeCrow{GLLandMan* m_pLandMan;FakeCrowData* m_pCrowData;int GetCrow(){return CROW_NPC;}};
typedef FakeCrow* PGLCROW;
struct GLLandMan{bool instant;float m_fCommissionRate;PGLCROW crow;
    GLLandMan():instant(false),m_fCommissionRate(0),crow(NULL){}bool IsInstantMap(){return instant;}
    PGLCROW GetCrow(DWORD id){return !id?crow:NULL;}};
namespace GLMSG
{
    struct SNET_TRADE_CANCEL{};
    struct SNET_TRADE_AGREE{};
    struct SNET_TRADE_LOCK{};
    struct SNET_TRADE{DWORD dwTargetID;};
    struct SNET_TRADE_TAR_ANS{DWORD dwMasterID;int emAns;};
    struct SNET_TRADE_ITEM_REGIST{WORD wPosX,wPosY,wInvenX,wInvenY;};
    struct SNETPC_PMARKET_CLOSE{};
    struct SNETPC_PMARKET_TITLE{char szPMarketTitle[CHAT_MSG_SIZE+1];};
    struct SNETPC_PMARKET_REGITEM{WORD wPosX,wPosY;DWORD dwNum;__int64 llMoney;};
    struct SNETPC_PMARKET_OPEN{};
    struct SNETPC_CHAT_LOUDSPEAKER{WORD wPosX,wPosY;SITEMLINK sItemLink;char szMSG[CHAT_MSG_SIZE+1];};
}
struct NET_MSG_GENERIC{};
struct NET_CHAT{int emType;char szChatMsg[CHAT_MSG_SIZE+1];};
struct SMAPNODE{bool bOpenPrivateMarket;SMAPNODE():bOpenPrivateMarket(true){}};
const int EMTRADE_OK=1;
namespace RanLife{enum TownRole{TOWN_HUNTER,TOWN_SHOP,TOWN_AFK};}
struct GLGaeaServer;
struct GLChar
{
    DWORD m_dwCharID,m_dwGaeaID,m_dwClientID,user,state,m_dwUserLvl;
    bool persistent,validBody,hold,m_bSTATE_STUN,m_bPassenger,m_bVehicle,enabled,hunt,supplyBusy;
    int action;RanLife::TownRole role;SNATIVEID m_sMapID;
    char m_szName[24];int titleCalls,registrationCalls,openCalls,closeCalls,megaphoneCalls;
    __int64 lastPrice;SITEMLINK lastLink;bool keepLoot,uncertain,pending,pendingMob;char lastTitle[256];GLGaeaServer* field;
    struct HP{WORD wNow,wMax;HP():wNow(100),wMax(100){}}m_sHP;
    GLLandMan land;GLLandMan* m_pLandMan;
    FakeMove m_actorMove;FakePassenger m_sPassenger;FakeConfront m_sCONFTING;
    GLPrivateMarket m_sPMarket;
    GLTrade m_sTrade;GLInventory m_cInventory;
    GLChar(DWORD id=20050,DWORD gaea=50):m_dwCharID(id),m_dwGaeaID(gaea),m_dwClientID(gaea),
        user(id),state(EM_GETVA_AFTER),m_dwUserLvl(0),persistent(true),validBody(true),hold(false),
        m_bSTATE_STUN(false),m_bPassenger(false),m_bVehicle(false),enabled(true),hunt(true),supplyBusy(false),
        action(GLAT_IDLE),role(id<20025?RanLife::TOWN_SHOP:RanLife::TOWN_HUNTER),
        m_sMapID(id<20025?22:27,0),titleCalls(0),registrationCalls(0),openCalls(0),closeCalls(0),
        megaphoneCalls(0),lastPrice(0),keepLoot(false),uncertain(false),pending(false),pendingMob(false),field(NULL),m_pLandMan(&land){strcpy_s(m_szName,"AI shop");lastTitle[0]=0;}
    bool IsRanLifePersistent()const{return persistent;}
    DWORD GetRanLifeUserNum()const{return m_dwCharID;}
    DWORD GetUserID()const{return user;}
    bool IsValidBody()const{return validBody;}
    bool IsSTATE(DWORD flag)const{return (state&flag)!=0;}
    bool IsACTION(int flag)const{return action==flag;}
    bool VALID_HOLD_ITEM()const{return hold;}
    bool CanRunRanLifeHunt(){return enabled && !m_sTrade.Valid();}
    float GET_PK_SHOP2BUY(){return 100;}
    GLGaeaServer* GetRanLifeFieldServer(){return field;}
    void StopRanLifeCombat(){action=GLAT_IDLE;m_actorMove.active=false;}
    void MsgPMarketClose(NET_MSG_GENERIC*){++closeCalls;m_sPMarket.open=false;m_sPMarket.listed.clear();}
    bool IsCHATBLOCK(){return false;}
    void MsgPMarketTitle(NET_MSG_GENERIC* raw){++titleCalls;m_sPMarket.listed.clear();strcpy_s(lastTitle,((GLMSG::SNETPC_PMARKET_TITLE*)raw)->szPMarketTitle);}
    void MsgPMarketReqItem(NET_MSG_GENERIC* raw)
    {
        ++registrationCalls;GLMSG::SNETPC_PMARKET_REGITEM* request=(GLMSG::SNETPC_PMARKET_REGITEM*)raw;
        SINVENITEM* item=m_cInventory.GetItem(request->wPosX,request->wPosY);
        if(!item)return;
        SSALEITEM sale;sale.sINVENPOS=SNATIVEID(item->wPosX,item->wPosY);sale.sITEMCUSTOM=item->sItemCustom;
        sale.dwNUMBER=request->dwNum;sale.llPRICE=request->llMoney;
        m_sPMarket.listed[DWORD(m_sPMarket.listed.size())]=sale;lastPrice=request->llMoney;
    }
    void MsgPMarketOpen(NET_MSG_GENERIC*){++openCalls;m_sPMarket.open=!m_sPMarket.listed.empty();}
    HRESULT MsgLoudSpeaker(NET_MSG_GENERIC* raw)
    {
        GLMSG::SNETPC_CHAT_LOUDSPEAKER* message=(GLMSG::SNETPC_CHAT_LOUDSPEAKER*)raw;
        SINVENITEM* mega=m_cInventory.GetItem(message->wPosX,message->wPosY);
        if(!mega || !mega->sItemCustom.wTurnNum)return S_OK;
        --mega->sItemCustom.wTurnNum;++megaphoneCalls;lastLink=message->sItemLink;return S_OK;
    }
};
namespace RanLife{
    inline TownRole GetTownRole(const GLChar& a){return a.role;}
    inline bool IsHunterSupplyBusy(const GLChar& a){return a.supplyBusy;}
    bool HunterKeepLoot(GLChar& a,const SITEMCUSTOM&){return a.keepLoot;}
    bool IsHunterPotionRecoveryUncertain(const GLChar& a){return a.uncertain;}
    bool HasHunterPartySupportPending(GLGaeaServer&,GLChar& a){return a.role==TOWN_HUNTER && a.pending;}
    bool HasHunterMobSkillPendingEffects(GLGaeaServer&,GLChar& a){return a.role==TOWN_HUNTER && a.pendingMob;}
}
struct CConsoleMessage
{
    static CConsoleMessage* GetInstance(){static CConsoleMessage v;return &v;}
    void Write(const char*,...){}
};
struct GLGaeaServer
{
    GLChar* hunter;GLChar* shop;GLChar* replacement;GLChar* extraHunter;GLChar* activeHunter;
    int requestCalls,answerCalls,registerCalls,lockCalls,agreeCalls,cancelCalls,saveCalls;
    bool saveOkay,failStart,failCommit,duplicateCommit;
    bool m_bAllowMegaPhone,m_bAllowPrivateMarket,stopping;int chatCalls;SMAPNODE map;
    SINVENITEM registered;
    GLLandMan* schools[3];
    GLGaeaServer(GLChar& h,GLChar& s):hunter(&h),shop(&s),replacement(NULL),extraHunter(NULL),activeHunter(&h),requestCalls(0),answerCalls(0),
        registerCalls(0),lockCalls(0),agreeCalls(0),cancelCalls(0),saveCalls(0),
        saveOkay(true),failStart(false),failCommit(false),duplicateCommit(false),
        m_bAllowMegaPhone(true),m_bAllowPrivateMarket(true),stopping(false),chatCalls(0)
        {h.field=this;s.field=this;schools[0]=schools[1]=schools[2]=NULL;}
    GLChar* GetCharID(DWORD id){return hunter && hunter->m_dwCharID==id ? hunter :
        shop && shop->m_dwCharID==id ? shop : extraHunter && extraHunter->m_dwCharID==id ? extraHunter : NULL;}
    GLChar* GetChar(DWORD id){return hunter && hunter->m_dwGaeaID==id ? hunter :
        shop && shop->m_dwGaeaID==id ? shop : extraHunter && extraHunter->m_dwGaeaID==id ? extraHunter :
        replacement && replacement->m_dwGaeaID==id ? replacement : NULL;}
    bool IsRanLifeHuntEnabled(DWORD id){GLChar* a=GetCharID(id);return a && a->enabled;}
    void StopRanLifeHunt(DWORD id){GetCharID(id)->hunt=false;}
    BOOL SaveRanLifePersistentAI(DWORD){++saveCalls;return saveOkay?TRUE:FALSE;}
    SMAPNODE* FindMapNode(SNATIVEID){return &map;}
    BOOL IsReserveServerStop(){return stopping?TRUE:FALSE;}
    GLLandMan* GetByMapID(SNATIVEID id){return id==SNATIVEID(22,0)?shop->m_pLandMan:
        id==SNATIVEID(2,0)?schools[0]:id==SNATIVEID(5,0)?schools[1]:id==SNATIVEID(8,0)?schools[2]:NULL;}
    void MsgProcess(NET_MSG_GENERIC*,DWORD,DWORD){++chatCalls;}
    BOOL RequestTrade(DWORD,DWORD id,GLMSG::SNET_TRADE*){++requestCalls;activeHunter=GetChar(id);return failStart?FALSE:TRUE;}
    BOOL RequestTradeTarAns(DWORD,DWORD,GLMSG::SNET_TRADE_TAR_ANS*)
    {++answerCalls;activeHunter->m_sTrade.target=shop->m_dwGaeaID;shop->m_sTrade.target=activeHunter->m_dwGaeaID;return TRUE;}
    BOOL RequestTradeItemResist(DWORD,DWORD,GLMSG::SNET_TRADE_ITEM_REGIST* msg)
    {++registerCalls;registered=*activeHunter->m_cInventory.GetItem(msg->wInvenX,msg->wInvenY);return TRUE;}
    BOOL RequestTradeLock(DWORD,DWORD id,GLMSG::SNET_TRADE_LOCK*)
    {++lockCalls;GetChar(id)->m_sTrade.locked=true;return TRUE;}
    BOOL RequestTradeAgree(DWORD,DWORD id,GLMSG::SNET_TRADE_AGREE*)
    {
        ++agreeCalls;
        if(failCommit)return FALSE;
        GLChar* actor=GetChar(id);
        if(!actor->m_sTrade.locked || !actor->m_sTrade.IsAgreeAble())return FALSE;
        actor->m_sTrade.agreed=true;
        if(activeHunter->m_sTrade.agreed && shop->m_sTrade.agreed)
        {
            if(!duplicateCommit)activeHunter->m_cInventory.items.clear();
            shop->m_cInventory.Add(&registered);
            activeHunter->m_sTrade.Reset();shop->m_sTrade.Reset();
        }
        return TRUE;
    }
    BOOL RequestTradeCancel(DWORD,DWORD,GLMSG::SNET_TRADE_CANCEL*)
    {++cancelCalls;activeHunter->m_sTrade.Reset();shop->m_sTrade.Reset();return TRUE;}
};
#include "../Lib_Client/G-Logic/RanLife/RanLifeCommerceStockField.h"
#include "RanLifeCommerceAdapterUnderTest.inc"
static unsigned long checks=0;
#define CHECK(value) do{++checks;if(!(value)){printf("FAIL line %d: %s\n",__LINE__,#value);exit(1);}}while(0)
static void Reset()
{
    RanLife::CommerceDetail::Runtime()=RanLife::CommerceDetail::State();
    GLItemMan::GetInstance().valid=true;
    GLItemMan::GetInstance().item=SITEM();
    GLItemMan::GetInstance().material.sBasicOp.emItemType=ITEM_GRINDING;
    GLItemMan::GetInstance().material.pile=true;
}
static void Elapse(GLChar& hunter,GLChar& shop,float time)
{hunter.m_sTrade.FrameMove(time);shop.m_sTrade.FrameMove(time);}
static void TestCommitAndTimer()
{
    Reset();GLChar hunter,shop(20000,10);GLGaeaServer field(hunter,shop);SINVENITEM item;
    hunter.m_cInventory.Add(&item);shop.m_sPMarket.open=true;
    CHECK(RanLife::CommerceDetail::Begin(field,hunter,shop,item,100));
    CHECK(field.requestCalls==1 && field.answerCalls==1 && field.registerCalls==1 && field.lockCalls==2);
    CHECK(!hunter.hunt && !shop.m_sPMarket.open);
    RanLife::CommerceDetail::Advance(field,100);
    CHECK(field.agreeCalls==0 && field.saveCalls==0);
    Elapse(hunter,shop,2.9f);RanLife::CommerceDetail::Advance(field,3000);
    CHECK(field.agreeCalls==0);
    Elapse(hunter,shop,0.2f);RanLife::CommerceDetail::Advance(field,3200);
    CHECK(field.agreeCalls==2 && field.saveCalls==2);
    CHECK(hunter.m_cInventory.items.empty() && shop.m_cInventory.items.size()==1);
    CHECK(!memcmp(&field.registered.sItemCustom,&item.sItemCustom,sizeof(SITEMCUSTOM)));
    CHECK(RanLife::CommerceDetail::Runtime().transfer.phase==0);
    CHECK(!hunter.m_sTrade.Valid() && !shop.m_sTrade.Valid());
}
static void TestAdmissionAndStock()
{
    Reset();GLChar hunter,shop(20000,10);GLGaeaServer field(hunter,shop);SINVENITEM item;
    hunter.m_cInventory.Add(&item);
    hunter.uncertain=true;CHECK(!RanLife::CommerceDetail::Begin(field,hunter,shop,item,0));hunter.uncertain=false;
    hunter.m_sHP.wNow=0;CHECK(!RanLife::CommerceDetail::Begin(field,hunter,shop,item,0));hunter.m_sHP.wNow=100;
    shop.m_bVehicle=true;CHECK(!RanLife::CommerceDetail::Begin(field,hunter,shop,item,0));shop.m_bVehicle=false;
    shop.m_actorMove.active=true;CHECK(!RanLife::CommerceDetail::Begin(field,hunter,shop,item,0));shop.m_actorMove.active=false;
    hunter.m_sCONFTING.active=true;CHECK(!RanLife::CommerceDetail::Begin(field,hunter,shop,item,0));hunter.m_sCONFTING.active=false;
    shop.hold=true;CHECK(!RanLife::CommerceDetail::Begin(field,hunter,shop,item,0));shop.hold=false;
    hunter.state|=EM_ACT_WAITING;CHECK(!RanLife::CommerceDetail::Begin(field,hunter,shop,item,0));hunter.state&=~EM_ACT_WAITING;
    item.sItemCustom.cGenType=1;CHECK(!RanLife::CommerceDetail::Begin(field,hunter,shop,item,0));item.sItemCustom.cGenType=5;
    GLItemMan::GetInstance().item.pile=true;CHECK(!RanLife::CommerceDetail::Stock(item));GLItemMan::GetInstance().item.pile=false;
    GLItemMan::GetInstance().item.timed=true;CHECK(!RanLife::CommerceDetail::Stock(item));GLItemMan::GetInstance().item.timed=false;
    shop.m_cInventory.space=false;CHECK(!RanLife::CommerceDetail::Begin(field,hunter,shop,item,0));shop.m_cInventory.space=true;
    hunter.supplyBusy=true;CHECK(!RanLife::CommerceDetail::Begin(field,hunter,shop,item,0));hunter.supplyBusy=false;
    hunter.pendingMob=true;CHECK(!RanLife::CommerceDetail::Begin(field,hunter,shop,item,0));
    CHECK(hunter.hunt && !RanLife::CommerceDetail::Runtime().transfer.phase);
    RanLife::CommerceDetail::SelectTransfer(field,0);
    CHECK(field.requestCalls==0 && hunter.hunt);hunter.pendingMob=false;
    CHECK(field.requestCalls==0 && field.saveCalls==0 && hunter.m_cInventory.items.size()==1);
    CHECK(RanLife::CommerceDetail::Find(field,20050)==&hunter);
    hunter.persistent=false;CHECK(!RanLife::CommerceDetail::Find(field,20050));hunter.persistent=true;
    hunter.user=1;CHECK(!RanLife::CommerceDetail::Find(field,20050));hunter.user=20050;
    CHECK(!RanLife::CommerceDetail::Find(field,1));
    CHECK(!RanLife::CommerceDetail::Find(field,20050,49));
}
static void TestCancelContexts()
{
    for(int variation=0;variation<5;++variation)
    {
        Reset();GLChar hunter,shop(20000,10);GLGaeaServer field(hunter,shop);SINVENITEM item;
        hunter.m_cInventory.Add(&item);CHECK(RanLife::CommerceDetail::Begin(field,hunter,shop,item,100));
        if(variation==0)shop.role=RanLife::TOWN_AFK;
        if(variation==1)hunter.m_sMapID=SNATIVEID(28,0);
        if(variation==2)item.sItemCustom.grade=9;
        if(variation==3)hunter.enabled=false;
        RanLife::CommerceDetail::Advance(field,variation==4?15101:101);
        CHECK(RanLife::CommerceDetail::Runtime().transfer.phase==0);
        CHECK(field.cancelCalls==1 && field.agreeCalls==0 && field.saveCalls==0);
        CHECK(hunter.m_cInventory.items.size()==1 && shop.m_cInventory.items.empty());
    }
    Reset();GLChar hunter,shop(20000,10),player(7,10);GLGaeaServer field(hunter,shop);SINVENITEM item;
    hunter.m_cInventory.Add(&item);CHECK(RanLife::CommerceDetail::Begin(field,hunter,shop,item,100));
    field.shop=NULL;field.replacement=&player;player.m_sTrade.target=123;
    RanLife::CommerceDetail::Advance(field,101);
    CHECK(!hunter.m_sTrade.Valid());CHECK(player.m_sTrade.target==123);
    CHECK(field.cancelCalls==0 && field.saveCalls==0 && hunter.m_cInventory.items.size()==1);
}
static void TestSaveRetryAndUncertainResult()
{
    Reset();GLChar hunter,shop(20000,10);GLGaeaServer field(hunter,shop);SINVENITEM item;
    hunter.m_cInventory.Add(&item);CHECK(RanLife::CommerceDetail::Begin(field,hunter,shop,item,10));
    field.saveOkay=false;Elapse(hunter,shop,3.1f);RanLife::CommerceDetail::Advance(field,3110);
    CHECK(RanLife::CommerceDetail::Runtime().transfer.phase==2 && field.saveCalls==2);
    CHECK(hunter.m_cInventory.items.empty() && shop.m_cInventory.items.size()==1);
    field.saveOkay=true;RanLife::CommerceDetail::Advance(field,8109);CHECK(field.saveCalls==2);
    RanLife::CommerceDetail::Advance(field,8110);CHECK(field.saveCalls==4);
    CHECK(RanLife::CommerceDetail::Runtime().transfer.phase==0 && field.agreeCalls==2);
    Reset();hunter=GLChar();shop=GLChar(20000,10);hunter.m_pLandMan=&hunter.land;shop.m_pLandMan=&shop.land;
    GLGaeaServer uncertain(hunter,shop);hunter.m_cInventory.Add(&item);uncertain.duplicateCommit=true;
    CHECK(RanLife::CommerceDetail::Begin(uncertain,hunter,shop,item,0));
    Elapse(hunter,shop,3.1f);RanLife::CommerceDetail::Advance(uncertain,3100);
    CHECK(RanLife::CommerceDetail::Runtime().halted);
    CHECK(uncertain.saveCalls==0);
}
static void TestShopAndMegaphone()
{
    Reset();GLChar other(20001,11),shop(20000,10);GLGaeaServer field(other,shop);
    SINVENITEM item,starter,mega;starter.wPosX=1;starter.sItemCustom.cGenType=1;
    shop.m_cInventory.Add(&item);shop.m_cInventory.Add(&starter);
    RanLife::CommerceDetail::MaintainShop(field,shop,100);
    CHECK(shop.titleCalls==1 && shop.registrationCalls==1 && shop.openCalls==1);
    CHECK(shop.m_sPMarket.IsOpen() && shop.m_sPMarket.GetItemNum()==1);
    CHECK(shop.lastPrice>=5000 && shop.lastPrice<=50000);
    CHECK(shop.m_cInventory.items.size()==2);
    CHECK(RanLife::CommerceDetail::ListedStock(shop)==&item);
    RanLife::CommerceDetail::Advertise(field,shop,100);
    CHECK(shop.megaphoneCalls==0);
    mega.wPosX=2;mega.sItemCustom.sNativeID=SNATIVEID(101,1);mega.sItemCustom.cGenType=1;
    mega.sItemCustom.wTurnNum=3;shop.m_cInventory.Add(&mega);
    RanLife::CommerceDetail::Advertise(field,shop,100);
    CHECK(shop.megaphoneCalls==1 && mega.sItemCustom.wTurnNum==2);
    CHECK(shop.lastLink.bUSE && shop.lastLink.sNativeID==item.sItemCustom.sNativeID);
    CHECK(shop.lastLink.lnGenNum==item.sItemCustom.lnGenNum);
    CHECK(RanLife::CommerceDetail::Runtime().responseActor==other.m_dwCharID);
    RanLife::CommerceDetail::Respond(field,101);CHECK(field.chatCalls==0);
    RanLife::CommerceDetail::Respond(field,10000);CHECK(field.chatCalls==1);
    RanLife::CommerceDetail::Advertise(field,shop,101);CHECK(shop.megaphoneCalls==1);
    shop.m_dwUserLvl=USER_GM3;RanLife::CommerceDetail::Advertise(field,shop,400000);
    CHECK(shop.megaphoneCalls==1 && mega.sItemCustom.wTurnNum==2);
    shop.m_dwUserLvl=0;
    shop.m_sPMarket.listed.begin()->second.bSOLD=true;
    shop.m_cInventory.items.erase(0); // Fake successful player purchase boundary.
    RanLife::CommerceDetail::MaintainShop(field,shop,400001);
    CHECK(shop.closeCalls==1 && !shop.m_sPMarket.IsOpen());
    CHECK(field.saveCalls==1 && shop.registrationCalls==1);
}
static void TestSinglePileAndNativeProof()
{
    Reset();GLChar hunter,shop(20000,10);GLGaeaServer field(hunter,shop);SINVENITEM item,other;
    SITEM& def=GLItemMan::GetInstance().item;def.pile=true;def.sBasicOp.emItemType=ITEM_GRINDING;
    item.sItemCustom.wTurnNum=137;shop.m_cInventory.Add(&item);
    CHECK(RanLife::CommerceDetail::Stock(item));
    RanLife::CommerceDetail::MaintainShop(field,shop,0);
    CHECK(shop.m_sPMarket.IsOpen());SSALEITEM sale=shop.m_sPMarket.listed.begin()->second;
    CHECK(sale.dwNUMBER==137 && sale.llPRICE==250000 && sale.llPRICE*137==34250000);
    CHECK(RanLife::CommerceListingValid(shop,sale,137));
    CHECK(RanLife::CommerceListingValid(shop,sale,1));
    CHECK(!RanLife::CommerceListingValid(shop,sale,138));
    --item.sItemCustom.wTurnNum;--sale.dwNUMBER;
    CHECK(RanLife::CommerceListingValid(shop,sale,1)); // Actual native DoSale/delete-pile remaining count.
    CHECK(RanLife::CommerceListingValid(shop,sale,136));
    CHECK(!RanLife::CommerceListingValid(shop,sale,137));
    ++item.sItemCustom.wTurnNum;++sale.dwNUMBER;
    other.wPosX=1;other.sItemCustom.cGenType=1;shop.m_cInventory.Add(&other);
    CHECK(shop.m_cInventory.CountTurnItem(item.sItemCustom.sNativeID)>=sale.dwNUMBER); // Old aggregate-count negative control.
    CHECK(!RanLife::CommerceListingValid(shop,sale,1)); // Mixed-source same-native-ID stack.
    shop.m_cInventory.items.erase(1);--item.sItemCustom.wTurnNum;
    CHECK(!RanLife::CommerceListingValid(shop,sale,1)); // Quantity changed after listing.
    ++item.sItemCustom.wTurnNum;++item.sItemCustom.grade;
    CHECK(!RanLife::CommerceListingValid(shop,sale,1));--item.sItemCustom.grade;
    shop.hold=true;CHECK(!RanLife::CommerceListingValid(shop,sale,1));shop.hold=false;
    shop.m_sTrade.target=5;CHECK(!RanLife::CommerceListingValid(shop,sale,1));shop.m_sTrade.Reset();
    def.timed=true;CHECK(!RanLife::CommerceListingValid(shop,sale,1));def.timed=false;
    item.sItemCustom.cGenType=1;CHECK(!RanLife::CommerceListingValid(shop,sale,1));item.sItemCustom.cGenType=5;
    def.sBasicOp.emItemType=ITEM_CURE;def.sDrugOp.emDrug=ITEM_DRUG_HP;
    FakeCrowData data;data.sale.Add(&item);FakeCrow crow;crow.m_pLandMan=&shop.land;crow.m_pCrowData=&data;shop.land.crow=&crow;
    sale.llPRICE=270;
    CHECK(RanLife::CommerceListingValid(shop,sale,1));
    def.sDrugOp.emDrug=99;CHECK(!RanLife::CommerceListingValid(shop,sale,1));
    def.sBasicOp.emItemType=ITEM_GRINDING;hunter.m_cInventory.Add(&other);
    other.sItemCustom.cGenType=5;
    CHECK(!RanLife::CommerceDetail::Begin(field,hunter,shop,other,1)); // Avoid canonical stack merge.
    shop.m_cInventory.items.clear();hunter.keepLoot=true;
    CHECK(!RanLife::CommerceDetail::Begin(field,hunter,shop,other,1));hunter.keepLoot=false;
    CHECK(RanLife::CommerceDetail::Begin(field,hunter,shop,other,1));
    CHECK(strstr(shop.lastTitle,"AI shop")==NULL && strstr(shop.lastTitle,"Monster")==NULL);
    // Native legacy aggregate-count test would accept the mixed-source case;
    // shared actual OPEN/BUY proof explicitly rejects it above.
}
static void TestNativeCategoryPrices()
{
    Reset();GLChar shop(20000,10);SITEM item;SITEMCUSTOM custom;
    item.sBasicOp.emItemType=ITEM_SUIT;
    item.sBasicOp.wReqLevelDW=110;CHECK(RanLife::CommerceItemUnitPrice(shop,custom,item,1)==100000);
    item.sBasicOp.wReqLevelDW=119;CHECK(RanLife::CommerceItemUnitPrice(shop,custom,item,1)==100000);
    item.sBasicOp.wReqLevelDW=120;CHECK(RanLife::CommerceItemUnitPrice(shop,custom,item,1)==500000);
    item.sBasicOp.wReqLevelDW=129;CHECK(RanLife::CommerceItemUnitPrice(shop,custom,item,1)==500000);
    item.sBasicOp.wReqLevelDW=130;CHECK(RanLife::CommerceItemUnitPrice(shop,custom,item,1)==1000000);
    item.sBasicOp.wReqLevelDW=135;CHECK(RanLife::CommerceItemUnitPrice(shop,custom,item,1)==1000000);
    item.sBasicOp.wReqLevelDW=120;item.sSuitOp.emSuit=SUIT_FINGER;
    const LONGLONG ring=RanLife::CommerceItemUnitPrice(shop,custom,item,1);CHECK(ring>=25000 && ring<=35000);
    item.sSuitOp.emSuit=0;CHECK(RanLife::CommerceItemUnitPrice(shop,custom,item,1)==500000);
    item.sBasicOp.emItemType=ITEM_GRINDING;
    for(DWORD sub=0;sub<=6;++sub)
    {custom.sNativeID=SNATIVEID(11,sub);const LONGLONG p=RanLife::CommerceItemUnitPrice(shop,custom,item,2);
        CHECK(p==((sub==4 || sub==6)?350000:250000));}
    item.sGrindingOp.emTYPE=EMGRINDING_RESIST_FIRE;
    CHECK(RanLife::CommerceItemUnitPrice(shop,custom,item,999)>=5000);
    CHECK(RanLife::CommerceItemUnitPrice(shop,custom,item,999)<=10000);
    CHECK(!RanLife::CommerceItemUnitPrice(shop,custom,item,0));
    CHECK(!RanLife::CommerceItemUnitPrice(shop,custom,item,50001));
    item.sBasicOp.emItemType=ITEM_CURE;item.sDrugOp.emDrug=ITEM_DRUG_MP;item.applies=10;
    CHECK(!RanLife::CommerceItemUnitPrice(shop,custom,item,1)); // No native catalog: do not invent a quote.
    SINVENITEM offer;FakeCrowData data;data.sale.Add(&offer);FakeCrow crow;
    crow.m_pLandMan=&shop.land;crow.m_pCrowData=&data;shop.land.crow=&crow;
    CHECK(RanLife::CommerceItemUnitPrice(shop,custom,item,999)==27);
    data.price=0;CHECK(RanLife::CommerceItemUnitPrice(shop,custom,item,999)==27);
    item.sBasicOp.dwReqContributionPoint=1;CHECK(!RanLife::CommerceItemUnitPrice(shop,custom,item,1));
    item.sBasicOp.dwReqContributionPoint=0;shop.land.crow=NULL;
    GLChar hunter;GLGaeaServer field(hunter,shop);GLLandMan school;
    crow.m_pLandMan=&school;school.crow=&crow;field.schools[1]=&school;
    CHECK(RanLife::CommerceItemUnitPrice(shop,custom,item,999)==27); // Native offer on loaded5/0, no offer22/0.
    field.schools[1]=NULL;CHECK(!RanLife::CommerceItemUnitPrice(shop,custom,item,999));
}
static void TestDeliverableSelection()
{
    Reset();GLChar hunter,shop(20000,10);GLGaeaServer field(hunter,shop);SINVENITEM stone,other,existing;
    stone.sItemCustom.sNativeID=SNATIVEID(11,1);other.sItemCustom.sNativeID=SNATIVEID(100,2);other.wPosX=1;
    existing.sItemCustom.sNativeID=stone.sItemCustom.sNativeID;
    hunter.m_cInventory.Add(&stone);hunter.m_cInventory.Add(&other);shop.m_cInventory.Add(&existing);
    CHECK(!RanLife::CommerceDetail::CanReceive(field,shop,stone));
    CHECK(RanLife::CommerceDetail::CanReceive(field,shop,other));
    CHECK(!field.requestCalls && !shop.closeCalls); // Probes never mutate native trade/market.
    RanLife::CommerceDetail::SelectTransfer(field,0);
    CHECK(field.requestCalls==1 && field.registerCalls==1);
    CHECK(field.registered.sItemCustom.sNativeID==other.sItemCustom.sNativeID);
    CHECK(RanLife::CommerceDetail::Runtime().transfer.item.sNativeID==other.sItemCustom.sNativeID);
    Reset();GLChar h2,s2(20000,10);GLGaeaServer f2(h2,s2);h2.m_cInventory.Add(&other);h2.m_cInventory.Add(&stone);
    RanLife::CommerceDetail::SelectTransfer(f2,0);CHECK(f2.requestCalls==1 && f2.registered.sItemCustom.sNativeID==stone.sItemCustom.sNativeID);
    Reset();GLChar h3,s3(20000,10);GLGaeaServer f3(h3,s3);h3.m_cInventory.Add(&other);s3.m_cInventory.space=false;
    RanLife::CommerceDetail::SelectTransfer(f3,0);CHECK(!f3.requestCalls && !f3.registerCalls);
    s3.m_cInventory.space=true;h3.m_sTrade.box.space=false;RanLife::CommerceDetail::SelectTransfer(f3,1000);
    CHECK(!f3.requestCalls && !f3.registerCalls);
}
static void TestPendingCasterFence()
{
    Reset();GLChar hunter,shop(20000,10);GLGaeaServer field(hunter,shop);SINVENITEM item;
    hunter.m_cInventory.Add(&item);hunter.pending=true;
    CHECK(!RanLife::CommerceDetail::Begin(field,hunter,shop,item,0));
    CHECK(hunter.IsACTION(GLAT_IDLE) && !field.requestCalls && hunter.hunt && !shop.closeCalls);
    RanLife::CommerceDetail::SelectTransfer(field,0);
    CHECK(!field.requestCalls && !field.registerCalls && hunter.hunt);
    GLChar other(20051,51);SINVENITEM otherItem;other.m_cInventory.Add(&otherItem);other.field=&field;field.extraHunter=&other;
    RanLife::CommerceDetail::Runtime().hunterCursor=0; // Begin the next sweep with both actors loaded.
    RanLife::CommerceDetail::SelectTransfer(field,1000);
    CHECK(field.requestCalls==1 && field.registerCalls==1 && field.activeHunter==&other);
    CHECK(hunter.hunt && hunter.pending && !other.hunt);
    Reset();GLChar h2,s2(20000,10);GLGaeaServer f2(h2,s2);h2.m_cInventory.Add(&item);s2.pending=true;
    CHECK(RanLife::CommerceDetail::Begin(f2,h2,s2,item,0)); // Only a validated hunter caster owns support.
}
int main()
{
    TestCommitAndTimer();TestAdmissionAndStock();TestCancelContexts();TestSaveRetryAndUncertainResult();TestShopAndMegaphone();TestSinglePileAndNativeProof();TestNativeCategoryPrices();TestDeliverableSelection();TestPendingCasterFence();
    printf("PASS extracted RanLife commerce trade/market/chat adapters checks=%lu pointer-bytes=%u (fake canonical/DB boundary)\n",checks,unsigned(sizeof(void*)));
    return 0;
}
