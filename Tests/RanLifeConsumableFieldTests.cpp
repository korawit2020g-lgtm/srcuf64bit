// Actual adapter/shared F6 decision code; fake native item-use boundary.
#include <map>
#include <set>
#include <vector>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <limits.h>
#include <limits>
typedef unsigned long DWORD;typedef unsigned short WORD;typedef long HRESULT;
const HRESULT S_OK=0,S_FALSE=1,E_FAIL=-1;
#include "ConsumableEnums.inc"
#include "../Lib_Client/G-Logic/F6PotionRules.h"
#include "../Lib_Client/G-Logic/GLBotSystem/BotCardPolicy.h"
#include "../Lib_Client/G-Logic/RanLife/RanLifeConsumableField.h"
#include "../Lib_Client/G-Logic/RanLife/RanLifeHunterProgression.h"
struct SNATIVEID
{
    DWORD dwID;SNATIVEID(DWORD id=0xffffffffUL):dwID(id){}
    bool operator==(const SNATIVEID& b)const{return dwID==b.dwID;}bool operator!=(const SNATIVEID& b)const{return !(*this==b);}
};
static SNATIVEID NATIVEID_NULL(){return SNATIVEID();}
const DWORD GAEAID_NULL=0xffffffffUL,EM_GETVA_AFTER=1,EM_REQ_LOGOUT=2,EM_ACT_DIE=4,EM_ACT_WAITING=8;
const int GLAT_IDLE=0,GLAT_ATTACK=1,SKILLFACT_SIZE=8,FITEMFACT_SIZE=3,MAX_NPC_SELFBUFF=3;
namespace SKILL{const WORD MAX_LEVEL=9;}
namespace RANPARAM{static bool bUseAutoPotion=true;}
static DWORD nowTick=1000;static DWORD GetTickCount(){return nowTick;}
static __time64_t wallClock=1792900000;
struct CTime
{
    __time64_t value;explicit CTime(__time64_t time):value(time){}
    static CTime GetCurrentTime(){return CTime(wallClock);}
    __time64_t GetTime()const{return value;}
};
static void StringCchCopyA(char* dest,size_t length,const char* source){strncpy_s(dest,length,source,_TRUNCATE);}
struct SITEM
{
    struct Basic{EMITEM_TYPE emItemType;DWORD dwFlags;Basic():emItemType(ITEM_CURE),dwFlags(0){}}sBasicOp;
    struct Drug{EMITEM_DRUG emDrug;WORD wPileNum,wCureVolume;bool bInstance,bRatio;__time64_t tTIME_LMT;
        Drug():emDrug(ITEM_DRUG_NONE),wPileNum(99),wCureVolume(0),bInstance(true),bRatio(false),tTIME_LMT(0){}}sDrugOp;
    struct Book{SNATIVEID sSkill_ID;}sSkillBookOp;
    bool IsTIMELMT(){return (sBasicOp.dwFlags&ITEM_TIMELMT)!=0 && sDrugOp.tTIME_LMT!=0;}
};
struct SINVENITEM
{
    WORD wPosX,wPosY;struct Custom{SNATIVEID sNativeID;WORD wTurnNum;__time64_t tBORNTIME;
        Custom():wTurnNum(5),tBORNTIME(0){}}sItemCustom;
    SINVENITEM():wPosX(0),wPosY(0){}
};
struct GLInventory
{
    typedef std::map<DWORD,SINVENITEM*> CELL_MAP;typedef CELL_MAP::iterator CELL_MAP_ITER;CELL_MAP items;
    CELL_MAP* GetItemList(){return &items;}
    SINVENITEM* FindPosItem(WORD x,WORD y){CELL_MAP_ITER i=items.find(DWORD(x)+DWORD(y)*256U);return i==items.end()?NULL:i->second;}
    void Add(SINVENITEM& item){items[DWORD(item.wPosX)+DWORD(item.wPosY)*256U]=&item;}
};
struct GLItemMan
{
    std::map<DWORD,SITEM> items;static GLItemMan& GetInstance(){static GLItemMan v;return v;}
    SITEM* GetItem(SNATIVEID id){std::map<DWORD,SITEM>::iterator i=items.find(id.dwID);return i==items.end()?NULL:&i->second;}
};
struct GLSKILL{struct Basic{DWORD dwMAXLEVEL;Basic():dwMAXLEVEL(9){}}m_sBASIC;};
struct GLSkillMan
{
    std::map<DWORD,GLSKILL> skills;static GLSkillMan& GetInstance(){static GLSkillMan v;return v;}
    GLSKILL* GetData(SNATIVEID id){std::map<DWORD,GLSKILL>::iterator i=skills.find(id.dwID);return i==skills.end()?NULL:&i->second;}
};
struct SSKILLFACT{SNATIVEID sNATIVEID;WORD wLEVEL;float fAGE;SSKILLFACT():wLEVEL(0),fAGE(0){}};
struct SFITEMFACT{bool bENABLE;SNATIVEID sNATIVEID;float fAGE;SFITEMFACT():bENABLE(false),fAGE(0){}};
namespace GLCONST_CHAR
{
    struct Buff{SNATIVEID sidSkill;WORD wLevel;Buff():wLevel(2){}};
    static Buff m_sSelfBuffBAOnly,m_sSelfBuffFull[MAX_NPC_SELFBUFF],m_sSelfBuffFullNoBA[MAX_NPC_SELFBUFF-1];
}
struct NET_MSG_GENERIC{WORD x,y;};
namespace GLMSG
{
    struct SNETPC_REQ_INVENDRUG{WORD wPosX,wPosY;};
    struct SNETPC_REQ_SELFBUFF_BA_ONLY{WORD wPosX,wPosY;};
    struct SNETPC_REQ_SELFBUFF_FULL{WORD wPosX,wPosY;};
    struct SNETPC_REQ_SELFBUFF_FULL_NO_BA{WORD wPosX,wPosY;};
    struct SNET_INVEN_CONSUME_FOOD{WORD wPosX,wPosY;};
}
struct GLLandMan
{
    bool blocked,lunch,m_bPVPTyrannyMap;GLLandMan():blocked(false),lunch(false),m_bPVPTyrannyMap(false){}
    bool IsBlockHPPotion(){return blocked;}bool IsLunchBoxForbid(){return lunch;}
};
class GLGaeaServer;
class GLChar
{
public:
    DWORD m_dwCharID,m_dwGaeaID,user,state;SNATIVEID m_sMapID;GLLandMan* m_pLandMan;GLGaeaServer* field;
    bool persistent,enabled,body,afk,m_bPassenger,m_bVehicle,held,supply,m_bProhibitPotion,m_bSTATE_STUN,eligible,consume,deleteOnUse,heal;
    char lease[37];int action,attempts,lastHandler;HRESULT nativeResult;WORD lastX,lastY;
    struct Resource{WORD wNow,wMax;Resource():wNow(100),wMax(100){}}m_sHP,m_sMP,m_sSP;
    struct Trade{bool value;Trade():value(false){}bool Valid(){return value;}}m_sTrade;
    struct Market{bool value;Market():value(false){}bool IsOpen(){return value;}}m_sPMarket;
    struct Confront{bool value;Confront():value(false){}bool IsCONFRONTING(){return value;}}m_sCONFTING;
    struct Move{bool value;Move():value(false){}bool PathIsActive(){return value;}}m_actorMove;
    GLInventory m_cInventory;std::set<DWORD> cooling,rejectedItems;std::vector<DWORD> attemptedItems;
    SSKILLFACT m_sSKILLFACT[SKILLFACT_SIZE];SFITEMFACT m_sFITEMFACT[FITEMFACT_SIZE];
    GLChar():m_dwCharID(20050),m_dwGaeaID(50),user(20050),state(EM_GETVA_AFTER),m_sMapID(27),m_pLandMan(NULL),field(NULL),
        persistent(true),enabled(true),body(true),afk(false),m_bPassenger(false),m_bVehicle(false),held(false),supply(false),
        m_bProhibitPotion(false),m_bSTATE_STUN(false),eligible(true),consume(true),deleteOnUse(false),heal(false),action(GLAT_IDLE),attempts(0),lastHandler(0),nativeResult(S_OK),lastX(0),lastY(0)
    {strcpy_s(lease,"12345678-1234-1234-1234-123456789012");}
    bool IsRanLifePersistent()const{return persistent;}DWORD GetRanLifeUserNum()const{return m_dwCharID;}DWORD GetUserID(){return user;}
    const char* GetRanLifeLeaseToken()const{return lease;}GLGaeaServer* GetRanLifeFieldServer()const{return field;}
    bool IsSTATE(DWORD value){return (state&value)!=0;}bool IsACTION(int value){return action==value;}
    bool IsValidBody(){return body;}WORD GetNowHP(){return m_sHP.wNow;}bool IsServerAFK(){return afk;}bool VALID_HOLD_ITEM(){return held;}
    bool IsCoolTime(SNATIVEID id){return cooling.count(id.dwID)!=0;}
    bool SIMPLE_CHECK_ITEM(SNATIVEID){return eligible;}
    static void Increase(Resource& resource,WORD amount)
    {DWORD increased=DWORD(resource.wNow)+amount;resource.wNow=WORD(increased>resource.wMax?resource.wMax:increased);}
    HRESULT Use(NET_MSG_GENERIC* request,int handler)
    {
        ++attempts;lastHandler=handler;lastX=request->x;lastY=request->y;
        SINVENITEM* item=m_cInventory.FindPosItem(lastX,lastY);
        SITEM* metadata=item?GLItemMan::GetInstance().GetItem(item->sItemCustom.sNativeID):NULL;
        if(item)attemptedItems.push_back(item->sItemCustom.sNativeID.dwID);
        if(nativeResult==S_OK && item && metadata && !rejectedItems.count(item->sItemCustom.sNativeID.dwID))
        {
            if(heal && handler==1)
            {
                switch(metadata->sDrugOp.emDrug)
                {
                case ITEM_DRUG_HP:case ITEM_DRUG_HP_CURE:Increase(m_sHP,metadata->sDrugOp.wCureVolume);break;
                case ITEM_DRUG_MP:Increase(m_sMP,metadata->sDrugOp.wCureVolume);break;
                case ITEM_DRUG_SP:Increase(m_sSP,metadata->sDrugOp.wCureVolume);break;
                case ITEM_DRUG_HP_MP:Increase(m_sHP,metadata->sDrugOp.wCureVolume);Increase(m_sMP,metadata->sDrugOp.wCureVolume);break;
                case ITEM_DRUG_MP_SP:Increase(m_sMP,metadata->sDrugOp.wCureVolume);Increase(m_sSP,metadata->sDrugOp.wCureVolume);break;
                case ITEM_DRUG_HP_MP_SP:case ITEM_DRUG_HP_MP_SP_CURE:
                    Increase(m_sHP,metadata->sDrugOp.wCureVolume);Increase(m_sMP,metadata->sDrugOp.wCureVolume);Increase(m_sSP,metadata->sDrugOp.wCureVolume);break;
                default:break;
                }
            }
            if(consume && metadata->sDrugOp.bInstance)
            {if(deleteOnUse)m_cInventory.items.erase(DWORD(lastX)+DWORD(lastY)*256U);
                else if(item->sItemCustom.wTurnNum)--item->sItemCustom.wTurnNum;}
        }
        return nativeResult;
    }
    HRESULT MsgReqInvenDrug(NET_MSG_GENERIC* request){return Use(request,1);}
    HRESULT MsgReqSelfBuffBAOnly(NET_MSG_GENERIC* request){return Use(request,2);}
    HRESULT MsgReqSelfBuffFull(NET_MSG_GENERIC* request){return Use(request,3);}
    HRESULT MsgReqSelfBuffFullNoBA(NET_MSG_GENERIC* request){return Use(request,4);}
    HRESULT MsgReqConsumeFood(NET_MSG_GENERIC* request){return Use(request,5);}
    void RunHunterPotionFrame();
};
class GLGaeaServer
{
public:
    GLLandMan land;GLChar* actor;bool m_bEmptyMsg,stopping,wrongMap;float potionDelay;
    GLGaeaServer():actor(NULL),m_bEmptyMsg(false),stopping(false),wrongMap(false),potionDelay(0.5f){}
    void Add(GLChar& a){actor=&a;a.field=this;a.m_pLandMan=&land;}
    GLChar* GetCharID(DWORD id){return actor && actor->m_dwCharID==id?actor:NULL;}
    GLChar* GetChar(DWORD id){return actor && actor->m_dwGaeaID==id?actor:NULL;}
    GLLandMan* GetByMapID(SNATIVEID){return wrongMap?NULL:&land;}
    bool IsRanLifeHuntEnabled(DWORD){return actor && actor->enabled;}bool IsReserveServerStop(){return stopping;}
    float GetAutoPotionDelay(){return potionDelay;}
};
namespace RanLife
{
    enum TownRole{TOWN_HUNTER,TOWN_SHOP,TOWN_AFK};
    static TownRole role=TOWN_HUNTER;
    static bool IsCommerceBusy(const GLChar&){return false;} // Actor-frame commerce fence has its separate production fixture.
    static TownRole GetTownRole(const GLChar&){return role;}static bool IsHunterSupplyBusy(const GLChar& a){return a.supply;}
}
#include "ConsumableAdapterUnderTest.inc"
void GLChar::RunHunterPotionFrame()
{
#include "ConsumableFrameHookUnderTest.inc"
}
static unsigned long checks=0;
#define CHECK(value) do{++checks;if(!(value)){printf("FAIL %d: %s\n",__LINE__,#value);exit(1);}}while(0)
static void Reset()
{
    for(unsigned i=0;i<450;++i)RanLife::ConsumableDetail::states[i]=RanLife::ConsumableDetail::Runtime();
    GLItemMan::GetInstance().items.clear();GLSkillMan::GetInstance().skills.clear();nowTick=1000;wallClock=1792900000;RANPARAM::bUseAutoPotion=true;RanLife::role=RanLife::TOWN_HUNTER;
    GLCONST_CHAR::m_sSelfBuffBAOnly=GLCONST_CHAR::Buff();
    for(int i=0;i<MAX_NPC_SELFBUFF;++i)GLCONST_CHAR::m_sSelfBuffFull[i]=GLCONST_CHAR::Buff();
    for(int i=0;i<MAX_NPC_SELFBUFF-1;++i)GLCONST_CHAR::m_sSelfBuffFullNoBA[i]=GLCONST_CHAR::Buff();
}
static SITEM& Add(GLChar& a,SINVENITEM& inventory,DWORD id,WORD x,EMITEM_TYPE type,EMITEM_DRUG drug=ITEM_DRUG_NONE)
{
    inventory.sItemCustom.sNativeID=SNATIVEID(id);inventory.wPosX=x;a.m_cInventory.Add(inventory);
    SITEM& item=GLItemMan::GetInstance().items[id];item.sBasicOp.emItemType=type;item.sDrugOp.emDrug=drug;return item;
}
static void TestF6()
{
    Reset();GLGaeaServer field;GLChar a;field.Add(a);SINVENITEM hp,combo,wrong;
    Add(a,hp,1,0,ITEM_CURE,ITEM_DRUG_HP);Add(a,combo,2,1,ITEM_CURE,ITEM_DRUG_HP_MP_SP_CURE);
    Add(a,wrong,3,2,ITEM_ARROW,ITEM_DRUG_HP_MP_SP);a.m_sHP.wNow=60;a.m_sMP.wNow=30;a.m_sSP.wNow=30;a.action=GLAT_ATTACK;
    CHECK(RanLife::TryHunterF6Potion(a,60,30,30));CHECK(a.attempts==1 && a.lastX==1 && combo.sItemCustom.wTurnNum==4 && hp.sItemCustom.wTurnNum==5);
    CHECK(!RanLife::TryHunterF6Potion(a,60,30,30) && a.attempts==1);
    nowTick+=500;a.cooling.insert(2);CHECK(RanLife::TryHunterF6Potion(a,60,30,30));CHECK(a.lastX==0 && a.attempts==2);
    nowTick+=500;field.land.blocked=true;CHECK(!RanLife::TryHunterF6Potion(a,60,30,30) && a.attempts==2);
    field.land.blocked=false;nowTick+=500;a.nativeResult=S_FALSE;CHECK(!RanLife::TryHunterF6Potion(a,60,30,30));CHECK(a.attempts==3 && hp.sItemCustom.wTurnNum==4);
    nowTick+=500;RANPARAM::bUseAutoPotion=false;CHECK(!RanLife::TryHunterF6Potion(a,60,30,30,true) && a.attempts==3);
    a.nativeResult=S_OK;CHECK(RanLife::TryHunterF6Potion(a,60,30,30) && a.attempts==4 && !RANPARAM::bUseAutoPotion);
    Reset();GLGaeaServer f;GLChar b;f.Add(b);SINVENITEM cure;Add(b,cure,4,0,ITEM_CURE,ITEM_DRUG_HP_CURE);
    b.m_sHP.wNow=609;b.m_sHP.wMax=1000;CHECK(RanLife::TryHunterF6Potion(b,60,30,30)); // same floored F6 percentage
    nowTick+=500;cure.sItemCustom.wTurnNum=0;CHECK(!RanLife::TryHunterF6Potion(b,60,30,30));
    const EMITEM_DRUG types[]={ITEM_DRUG_MP,ITEM_DRUG_SP,ITEM_DRUG_HP_MP,ITEM_DRUG_MP_SP,ITEM_DRUG_HP,ITEM_DRUG_HP_MP_SP};
    for(unsigned i=0;i<sizeof(types)/sizeof(types[0]);++i)
    {
        Reset();GLGaeaServer g;GLChar c;g.Add(c);SINVENITEM p;Add(c,p,5,0,ITEM_CURE,types[i]);
        c.m_sHP.wNow=60;c.m_sMP.wNow=30;c.m_sSP.wNow=30;
        CHECK(RanLife::TryHunterF6Potion(c,60,30,30) && c.attempts==1 && p.sItemCustom.wTurnNum==4);
    }
}
static void Configure(DWORD id)
{GLCONST_CHAR::m_sSelfBuffBAOnly.sidSkill=SNATIVEID(id);GLSkillMan::GetInstance().skills[id]=GLSKILL();}
static void TestF5()
{
    Reset();GLGaeaServer field;GLChar a;field.Add(a);SINVENITEM card;Add(a,card,10,3,ITEM_BUFFCARD_BA);Configure(100);
    CHECK(RanLife::TryHunterF5BuffItem(a,nowTick));CHECK(a.lastHandler==2 && card.sItemCustom.wTurnNum==4);
    CHECK(!RanLife::TryHunterF5BuffItem(a,nowTick+7999) && a.attempts==1);
    a.m_sSKILLFACT[0].sNATIVEID=SNATIVEID(100);a.m_sSKILLFACT[0].wLEVEL=2;a.m_sSKILLFACT[0].fAGE=60;
    CHECK(!RanLife::TryHunterF5BuffItem(a,nowTick+8000) && a.attempts==1);
    a.m_sSKILLFACT[0].fAGE=0;CHECK(RanLife::TryHunterF5BuffItem(a,nowTick+16000));CHECK(a.attempts==2);
    a.lease[0]='9';CHECK(RanLife::TryHunterF5BuffItem(a,nowTick+16001)); // new incarnation resets schedule/cache
    Reset();GLGaeaServer f;GLChar b;f.Add(b);SINVENITEM full;Add(b,full,11,0,ITEM_BUFFCARD_FULL);
    Configure(100);GLCONST_CHAR::m_sSelfBuffFull[0]=GLCONST_CHAR::m_sSelfBuffBAOnly;GLCONST_CHAR::m_sSelfBuffFull[1].sidSkill=SNATIVEID(101);
    GLSkillMan::GetInstance().skills[101]=GLSKILL();b.m_sSKILLFACT[0].sNATIVEID=SNATIVEID(100);b.m_sSKILLFACT[0].wLEVEL=5;b.m_sSKILLFACT[0].fAGE=60;
    CHECK(!RanLife::TryHunterF5BuffItem(b,nowTick) && b.attempts==0);
    b.m_sSKILLFACT[0].wLEVEL=2;CHECK(RanLife::TryHunterF5BuffItem(b,nowTick+8000));CHECK(b.lastHandler==3);
    Reset();GLGaeaServer g;GLChar c;g.Add(c);SINVENITEM noBA;Add(c,noBA,12,0,ITEM_BUFFCARD_NO_BA);
    GLCONST_CHAR::m_sSelfBuffFullNoBA[0].sidSkill=SNATIVEID(102);GLSkillMan::GetInstance().skills[102]=GLSKILL();
    CHECK(RanLife::TryHunterF5BuffItem(c,nowTick) && c.lastHandler==4);
    c.action=GLAT_ATTACK;CHECK(!RanLife::TryHunterF5BuffItem(c,nowTick+8000));
    c.action=GLAT_IDLE;c.m_actorMove.value=true;CHECK(!RanLife::TryHunterF5BuffItem(c,nowTick+8000));
    c.m_actorMove.value=false;c.nativeResult=S_FALSE;
    CHECK(!RanLife::TryHunterF5BuffItem(c,nowTick+8000) && c.attempts==2 && noBA.sItemCustom.wTurnNum==4);
    CHECK(!RanLife::TryHunterF5BuffItem(c,nowTick+8001) && c.attempts==2);
    c.m_cInventory.items.clear();CHECK(!RanLife::TryHunterF5BuffItem(c,nowTick+16000) && c.attempts==2);
}
static void TestFoodAndGuards()
{
    Reset();GLGaeaServer field;GLChar a;field.Add(a);SINVENITEM food;SITEM& item=Add(a,food,20,0,ITEM_FOOD);
    item.sSkillBookOp.sSkill_ID=SNATIVEID(200);GLSkillMan::GetInstance().skills[200]=GLSKILL();
    CHECK(!RanLife::TryHunterF5BuffItem(a,nowTick) && a.attempts==0);
    a.m_sFITEMFACT[0].bENABLE=true;CHECK(RanLife::TryHunterF5BuffItem(a,nowTick+8000));CHECK(a.lastHandler==5);
    a.m_sFITEMFACT[0].sNATIVEID=SNATIVEID(200);a.m_sFITEMFACT[0].fAGE=60;
    CHECK(!RanLife::TryHunterF5BuffItem(a,nowTick+16000));
    a.m_sFITEMFACT[0].fAGE=0;field.land.lunch=true;CHECK(!RanLife::TryHunterF5BuffItem(a,nowTick+24000));
    for(int deny=0;deny<13;++deny)
    {
        Reset();GLGaeaServer f;GLChar b;f.Add(b);SINVENITEM p;Add(b,p,1,0,ITEM_CURE,ITEM_DRUG_HP);b.m_sHP.wNow=40;
        if(deny==0)b.persistent=false;if(deny==1)b.m_dwCharID=1;if(deny==2)b.user=2;if(deny==3)b.m_sPMarket.value=true;
        if(deny==4)b.m_sTrade.value=true;if(deny==5)b.held=true;if(deny==6)RanLife::role=RanLife::TOWN_AFK;
        if(deny==7)f.wrongMap=true;if(deny==8)b.enabled=false;if(deny==9)b.state|=EM_REQ_LOGOUT;
        if(deny==10)b.lease[0]=0;if(deny==11)b.m_bProhibitPotion=true;
        if(deny==12)RanLife::role=RanLife::TOWN_SHOP;
        CHECK(!RanLife::TryHunterF6Potion(b,60,30,30) && b.attempts==0);
    }
    Reset();GLGaeaServer f;GLChar b;f.Add(b);SINVENITEM card;Add(b,card,10,0,ITEM_BUFFCARD_BA);Configure(100);
    b.m_sTrade.value=true;CHECK(!RanLife::TryHunterF5BuffItem(b,nowTick) && b.attempts==0);
    b.m_sTrade.value=false;b.held=true;CHECK(!RanLife::TryHunterF5BuffItem(b,nowTick) && b.attempts==0);
    b.held=false;GLCONST_CHAR::m_sSelfBuffBAOnly.wLevel=SKILL::MAX_LEVEL;
    CHECK(!RanLife::TryHunterF5BuffItem(b,nowTick) && b.attempts==0);
    Reset();GLGaeaServer g;GLChar c;g.Add(c);SINVENITEM potion,buff;
    Add(c,potion,1,0,ITEM_CURE,ITEM_DRUG_HP);Add(c,buff,10,1,ITEM_BUFFCARD_BA);Configure(100);
    c.supply=true;c.m_sHP.wNow=40;
    CHECK(RanLife::TryHunterF6Potion(c,60,30,30) && c.attempts==1);
    CHECK(!RanLife::TryHunterF5BuffItem(c,nowTick) && c.attempts==1);
}
static void TestConsumptionProof()
{
    Reset();GLGaeaServer f;GLChar a;f.Add(a);SINVENITEM potion,card;
    Add(a,potion,1,0,ITEM_CURE,ITEM_DRUG_HP);Add(a,card,10,1,ITEM_BUFFCARD_BA);Configure(100);a.m_sHP.wNow=40;
    a.consume=false;
    CHECK(!RanLife::TryHunterF6Potion(a,60,30,30) && a.attempts==1 && potion.sItemCustom.wTurnNum==5);
    CHECK(!RanLife::TryHunterF5BuffItem(a,nowTick) && a.attempts==2 && card.sItemCustom.wTurnNum==5);
    a.consume=true;a.deleteOnUse=true;nowTick+=500;
    CHECK(RanLife::TryHunterF6Potion(a,60,30,30) && !a.m_cInventory.FindPosItem(0,0));
    CHECK(RanLife::TryHunterF5BuffItem(a,nowTick+8000) && !a.m_cInventory.FindPosItem(1,0));
    Reset();GLGaeaServer g;GLChar b;g.Add(b);SINVENITEM p,c;
    Add(b,p,1,0,ITEM_CURE,ITEM_DRUG_HP);Add(b,c,10,1,ITEM_BUFFCARD_BA);Configure(100);b.m_sHP.wNow=40;b.eligible=false;
    CHECK(!RanLife::TryHunterF6Potion(b,60,30,30) && b.attempts==0);
    CHECK(!RanLife::TryHunterF5BuffItem(b,nowTick) && b.attempts==0);
}
static SITEM& TimedPotion(GLChar& actor,SINVENITEM& inventory,WORD main,WORD sub,EMITEM_DRUG drug,WORD cure,WORD x=0)
{
    SITEM& item=Add(actor,inventory,DWORD(main)+(DWORD(sub)<<16),x,ITEM_CURE,drug);
    item.sBasicOp.dwFlags=0xA0;item.sDrugOp.bInstance=false;item.sDrugOp.wPileNum=1;
    item.sDrugOp.bRatio=false;item.sDrugOp.tTIME_LMT=43200;item.sDrugOp.wCureVolume=cure;
    inventory.sItemCustom.wTurnNum=1;inventory.sItemCustom.tBORNTIME=wallClock-600;
    actor.heal=true;return item;
}
static void TestTimedReusablePotions()
{
    // Actual loose/RCC item.isf 0x301 SDRUG0x102 metadata: one reusable
    // non-ratio cure per type, 43200 seconds after native NPC purchase birth.
    const WORD main[3]={4,5,6},sub[3]={16,11,11},cure[3]={230,200,90};
    const EMITEM_DRUG drug[3]={ITEM_DRUG_HP,ITEM_DRUG_MP,ITEM_DRUG_SP};
    for(unsigned type=0;type<3;++type)
    {
        Reset();GLGaeaServer field;GLChar actor;field.Add(actor);SINVENITEM inventory;
        SITEM& item=TimedPotion(actor,inventory,main[type],sub[type],drug[type],cure[type]);
        actor.m_sHP.wNow=actor.m_sMP.wNow=actor.m_sSP.wNow=80;
        actor.m_sHP.wMax=actor.m_sMP.wMax=actor.m_sSP.wMax=1200;
        CHECK(item.IsTIMELMT() && item.sDrugOp.tTIME_LMT==43200 && !item.sDrugOp.bInstance && item.sDrugOp.wPileNum==1);
        CHECK(RanLife::TryHunterF6Potion(actor,60,30,30) && actor.attempts==1);
        CHECK(actor.m_sHP.wNow==(type==0?80+cure[type]:80) && actor.m_sMP.wNow==(type==1?80+cure[type]:80) &&
            actor.m_sSP.wNow==(type==2?80+cure[type]:80));
        CHECK(inventory.sItemCustom.wTurnNum==1 && actor.m_cInventory.FindPosItem(0,0)==&inventory);
        nowTick+=500;CHECK(RanLife::TryHunterF6Potion(actor,60,30,30) && inventory.sItemCustom.wTurnNum==1);
        nowTick+=500;actor.heal=false;actor.m_sHP.wNow=actor.m_sMP.wNow=actor.m_sSP.wNow=80;
        CHECK(!RanLife::TryHunterF6Potion(actor,60,30,30) && actor.attempts==3); // S_OK without change is not proof.
    }
    for(int invalid=0;invalid<6;++invalid)
    {
        Reset();GLGaeaServer field;GLChar actor;field.Add(actor);SINVENITEM inventory;
        SITEM& item=TimedPotion(actor,inventory,4,16,ITEM_DRUG_HP,230);actor.m_sHP.wNow=40;
        if(invalid==0)inventory.sItemCustom.tBORNTIME=wallClock-43201;
        if(invalid==1)inventory.sItemCustom.tBORNTIME=0;
        if(invalid==2)inventory.sItemCustom.tBORNTIME=-1;
        if(invalid==3)inventory.sItemCustom.tBORNTIME=wallClock+1;
        if(invalid==4)item.sDrugOp.tTIME_LMT=0;
        if(invalid==5)item.sDrugOp.tTIME_LMT=-1;
        CHECK(!RanLife::TryHunterF6Potion(actor,60,30,30) && actor.attempts==0 && inventory.sItemCustom.wTurnNum==1);
    }
    Reset();GLGaeaServer field;GLChar actor;field.Add(actor);SINVENITEM inventory;
    TimedPotion(actor,inventory,4,16,ITEM_DRUG_HP,230);actor.m_sHP.wNow=80;actor.m_sHP.wMax=1200;
    inventory.sItemCustom.tBORNTIME=wallClock-43200;
    CHECK(RanLife::TryHunterF6Potion(actor,60,30,30)); // Native expiry removes only when now > born + lifetime.
    ++wallClock;nowTick+=500;
    CHECK(!RanLife::TryHunterF6Potion(actor,60,30,30) && actor.attempts==1);
    Reset();GLGaeaServer boundary;GLChar b;boundary.Add(b);SINVENITEM huge;
    SITEM& hugeItem=TimedPotion(b,huge,4,16,ITEM_DRUG_HP,230);b.m_sHP.wNow=80;b.m_sHP.wMax=1200;
    wallClock=LLONG_MAX-1;huge.sItemCustom.tBORNTIME=LLONG_MAX-2;hugeItem.sDrugOp.tTIME_LMT=43200;
    CHECK(RanLife::TryHunterF6Potion(b,60,30,30)); // No born+lifetime signed overflow.
    nowTick+=500;wallClock=LLONG_MAX;huge.sItemCustom.tBORNTIME=1;hugeItem.sDrugOp.tTIME_LMT=LLONG_MAX-1;
    CHECK(RanLife::TryHunterF6Potion(b,60,30,30)); // Exact maximal valid elapsed boundary.
    nowTick+=500;hugeItem.sDrugOp.tTIME_LMT=LLONG_MAX-2;
    CHECK(!RanLife::TryHunterF6Potion(b,60,30,30) && b.attempts==2);
    for(int deny=0;deny<5;++deny)
    {
        Reset();GLGaeaServer f;GLChar a;f.Add(a);SINVENITEM p;TimedPotion(a,p,4,16,ITEM_DRUG_HP,230);a.m_sHP.wNow=40;
        if(deny==0)a.persistent=false;if(deny==1)a.user=20051;if(deny==2)RanLife::role=RanLife::TOWN_AFK;
        if(deny==3)a.lease[0]=0;if(deny==4)memset(a.lease,'x',sizeof(a.lease));
        CHECK(!RanLife::TryHunterF6Potion(a,60,30,30) && a.attempts==0);
    }
    Reset();GLGaeaServer f5;GLChar cardActor;f5.Add(cardActor);SINVENITEM card;
    SITEM& metadata=Add(cardActor,card,10,0,ITEM_BUFFCARD_BA);Configure(100);
    metadata.sBasicOp.dwFlags=ITEM_TIMELMT;metadata.sDrugOp.tTIME_LMT=43200;card.sItemCustom.tBORNTIME=wallClock-43201;
    CHECK(!RanLife::TryHunterF5BuffItem(cardActor,nowTick) && cardActor.attempts==0);
}
static void TestPerFramePacing()
{
    Reset();GLGaeaServer field;GLChar actor;field.Add(actor);SINVENITEM potion;
    Add(actor,potion,1,0,ITEM_CURE,ITEM_DRUG_HP);actor.m_sHP.wNow=40;actor.action=GLAT_ATTACK;
    RANPARAM::bUseAutoPotion=false;
    actor.RunHunterPotionFrame();CHECK(actor.attempts==1 && potion.sItemCustom.wTurnNum==4);
    for(unsigned elapsed=1;elapsed<500;++elapsed){nowTick=1000+elapsed;actor.RunHunterPotionFrame();}
    CHECK(actor.attempts==1 && potion.sItemCustom.wTurnNum==4); // Actor frames do not multiply use.
    nowTick=1500;actor.RunHunterPotionFrame();CHECK(actor.attempts==2 && potion.sItemCustom.wTurnNum==3);
    actor.RunHunterPotionFrame();CHECK(actor.attempts==2); // No duplicate from a second caller at same tick.
    nowTick=2000;actor.RunHunterPotionFrame();CHECK(actor.attempts==3 && potion.sItemCustom.wTurnNum==2);
    const float values[]={0.05f,0.25f,0.5f,10.0f,0.0f,-1.0f,1000.0f,
        std::numeric_limits<float>::infinity(),std::numeric_limits<float>::quiet_NaN()};
    const DWORD intervals[]={50,250,500,10000,500,500,500,500,500};
    for(unsigned i=0;i<sizeof(values)/sizeof(values[0]);++i)
    {
        Reset();GLGaeaServer f;GLChar a;f.Add(a);SINVENITEM p;Add(a,p,1,0,ITEM_CURE,ITEM_DRUG_HP);a.m_sHP.wNow=40;
        f.potionDelay=values[i];a.RunHunterPotionFrame();CHECK(a.attempts==1);
        nowTick=1000+intervals[i]-1;a.RunHunterPotionFrame();CHECK(a.attempts==1 && p.sItemCustom.wTurnNum==4);
        ++nowTick;a.RunHunterPotionFrame();CHECK(a.attempts==2 && p.sItemCustom.wTurnNum==3);
    }
    Reset();GLGaeaServer wrapField;GLChar wrap;wrapField.Add(wrap);SINVENITEM wrapped;
    Add(wrap,wrapped,1,0,ITEM_CURE,ITEM_DRUG_HP);wrap.m_sHP.wNow=40;nowTick=0xffffff00UL;
    wrap.RunHunterPotionFrame();nowTick+=499;wrap.RunHunterPotionFrame();CHECK(wrap.attempts==1);
    ++nowTick;wrap.RunHunterPotionFrame();CHECK(wrap.attempts==2);
    Reset();GLGaeaServer humanField;GLChar human;humanField.Add(human);SINVENITEM humanPotion;
    Add(human,humanPotion,1,0,ITEM_CURE,ITEM_DRUG_HP);human.m_sHP.wNow=40;human.persistent=false;
    human.RunHunterPotionFrame();CHECK(human.attempts==0 && humanPotion.sItemCustom.wTurnNum==5);
}
static void TestNativeTimedBatch()
{
    Reset();GLGaeaServer field;GLChar actor;field.Add(actor);SINVENITEM hp,mp,sp;
    TimedPotion(actor,hp,4,16,ITEM_DRUG_HP,230,0);TimedPotion(actor,mp,5,11,ITEM_DRUG_MP,200,1);TimedPotion(actor,sp,6,11,ITEM_DRUG_SP,90,2);
    actor.m_sHP.wMax=actor.m_sMP.wMax=actor.m_sSP.wMax=1200;actor.m_sHP.wNow=actor.m_sMP.wNow=actor.m_sSP.wNow=80;
    CHECK(RanLife::TryHunterF6Potion(actor,60,30,30) && actor.attempts==3);
    CHECK(actor.m_sHP.wNow==310 && actor.m_sMP.wNow==280 && actor.m_sSP.wNow==170);
    CHECK(actor.attemptedItems.size()==3 && actor.attemptedItems[0]==hp.sItemCustom.sNativeID.dwID &&
        actor.attemptedItems[1]==mp.sItemCustom.sNativeID.dwID && actor.attemptedItems[2]==sp.sItemCustom.sNativeID.dwID);
    CHECK(hp.sItemCustom.wTurnNum==1 && mp.sItemCustom.wTurnNum==1 && sp.sItemCustom.wTurnNum==1);
    CHECK(!RanLife::TryHunterF6Potion(actor,60,30,30) && actor.attempts==3);
    // Incoming damage keeps HP low at every check; MP/SP still receive
    // their own canonical attempt once each in every timed batch.
    for(unsigned batch=1;batch<=3;++batch)
    {
        nowTick+=500;actor.m_sHP.wNow=actor.m_sMP.wNow=actor.m_sSP.wNow=80;
        CHECK(RanLife::TryHunterF6Potion(actor,60,30,30) && actor.attempts==int((batch+1)*3));
        CHECK(actor.m_sHP.wNow==310 && actor.m_sMP.wNow==280 && actor.m_sSP.wNow==170);
    }
    for(unsigned mask=3;mask<=7;mask+=4)
    {
        Reset();GLGaeaServer f;GLChar a;f.Add(a);SINVENITEM one,two,three,combo;
        Add(a,one,1,0,ITEM_CURE,ITEM_DRUG_HP);Add(a,two,2,1,ITEM_CURE,ITEM_DRUG_MP);Add(a,three,3,2,ITEM_CURE,ITEM_DRUG_SP);
        Add(a,combo,4,3,ITEM_CURE,mask==7?ITEM_DRUG_HP_MP_SP:ITEM_DRUG_HP_MP);
        a.m_sHP.wNow=60;a.m_sMP.wNow=a.m_sSP.wNow=30;
        CHECK(RanLife::TryHunterF6Potion(a,60,30,30) && a.attempts==(mask==7?1:2));
        CHECK(combo.sItemCustom.wTurnNum==4 && one.sItemCustom.wTurnNum==5 && two.sItemCustom.wTurnNum==5);
        CHECK(three.sItemCustom.wTurnNum==(mask==7?5:4));
    }
    Reset();GLGaeaServer rejected;GLChar b;rejected.Add(b);SINVENITEM h,m,s;
    TimedPotion(b,h,4,16,ITEM_DRUG_HP,230,0);TimedPotion(b,m,5,11,ITEM_DRUG_MP,200,1);TimedPotion(b,s,6,11,ITEM_DRUG_SP,90,2);
    b.m_sHP.wMax=b.m_sMP.wMax=b.m_sSP.wMax=1200;b.m_sHP.wNow=b.m_sMP.wNow=b.m_sSP.wNow=80;
    b.rejectedItems.insert(h.sItemCustom.sNativeID.dwID);
    CHECK(RanLife::TryHunterF6Potion(b,60,30,30) && b.attempts==3 && b.m_sHP.wNow==80 && b.m_sMP.wNow==280 && b.m_sSP.wNow==170);
    nowTick+=500;b.rejectedItems.clear();b.heal=false;b.m_sHP.wNow=b.m_sMP.wNow=b.m_sSP.wNow=80;
    CHECK(!RanLife::TryHunterF6Potion(b,60,30,30) && b.attempts==6); // No-effect success still false, no repeated resource retries.
    Reset();GLGaeaServer deleted;GLChar c;deleted.Add(c);SINVENITEM dh,dm,ds;
    Add(c,dh,1,0,ITEM_CURE,ITEM_DRUG_HP);Add(c,dm,2,1,ITEM_CURE,ITEM_DRUG_MP);Add(c,ds,3,2,ITEM_CURE,ITEM_DRUG_SP);
    c.deleteOnUse=true;c.m_sHP.wNow=60;c.m_sMP.wNow=c.m_sSP.wNow=30;
    CHECK(RanLife::TryHunterF6Potion(c,60,30,30) && c.attempts==3 && c.m_cInventory.items.empty());
    Reset();GLGaeaServer blocked;GLChar d;blocked.Add(d);SINVENITEM bh,bm,bs;
    TimedPotion(d,bh,4,16,ITEM_DRUG_HP,230,0);TimedPotion(d,bm,5,11,ITEM_DRUG_MP,200,1);TimedPotion(d,bs,6,11,ITEM_DRUG_SP,90,2);
    d.m_sHP.wMax=d.m_sMP.wMax=d.m_sSP.wMax=1200;d.m_sHP.wNow=d.m_sMP.wNow=d.m_sSP.wNow=80;blocked.land.blocked=true;
    CHECK(RanLife::TryHunterF6Potion(d,60,30,30) && d.attempts==2 && d.m_sHP.wNow==80 && d.m_sMP.wNow==280 && d.m_sSP.wNow==170);
}
int main(){TestF6();TestF5();TestFoodAndGuards();TestConsumptionProof();TestTimedReusablePotions();TestPerFramePacing();TestNativeTimedBatch();printf("PASS actual consumable adapter checks=%lu pointer-bytes=%u; fake native use\n",checks,unsigned(sizeof(void*)));return 0;}
