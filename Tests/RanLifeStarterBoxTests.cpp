#include <map>
#include <vector>
#include <stdio.h>
#include <stdlib.h>
typedef unsigned int DWORD;
typedef unsigned short WORD;
typedef int BOOL;
const BOOL TRUE=1, FALSE=0;
enum { ITEM_BOX=12, ITEM_RANDOMITEM=22, ITEM_SUIT=1, SUIT_HANDHELD=1,
    GLAT_IDLE=30, GLAT_ATTACK, GLAT_SKILL };
struct SNATIVEID
{
    WORD wMainID,wSubID;
    explicit SNATIVEID(bool=false) : wMainID(65535),wSubID(65535) {}
    SNATIVEID(WORD main,WORD sub) : wMainID(main),wSubID(sub) {}
    bool operator==(const SNATIVEID& other) const { return wMainID==other.wMainID && wSubID==other.wSubID; }
    bool operator!=(const SNATIVEID& other) const { return !(*this==other); }
    DWORD Key() const { return DWORD(wMainID)*65536+wSubID; }
};
namespace ITEM
{
    struct Reward { SNATIVEID nidITEM; };
    struct SBOX
    {
        enum { ITEM_SIZE=4 };
        Reward sITEMS[ITEM_SIZE]; bool m_bSelect; WORD m_nMaxSelect;
        SBOX() : m_bSelect(false),m_nMaxSelect(0) {}
        bool VALID() const { return sITEMS[0].nidITEM!=SNATIVEID(false); }
    };
    struct RandomBox
    {
        std::vector<Reward> vecBOX;
        bool VALID() const { return !vecBOX.empty(); }
    };
}
struct SITEM
{
    struct Basic { SNATIVEID sNativeID; int emItemType; } sBasicOp;
    struct Suit { int emSuit; Suit() : emSuit(SUIT_HANDHELD) {} } sSuitOp;
    ITEM::SBOX sBox; ITEM::RandomBox sRandomBox;
    unsigned int classes;
    SITEM() : classes(15) { sBasicOp.emItemType=ITEM_BOX; }
};
struct GLItemMan
{
    std::map<DWORD,SITEM> items;
    static GLItemMan& GetInstance() { static GLItemMan value; return value; }
    SITEM* GetItem(const SNATIVEID& id)
    { std::map<DWORD,SITEM>::iterator it=items.find(id.Key()); return it==items.end()?NULL:&it->second; }
};
struct CConsoleMessage
{
    static CConsoleMessage* GetInstance() { static CConsoleMessage value; return &value; }
    void Write(const char*,...) {}
};
struct SINVENITEM
{
    WORD wPosX,wPosY;
    struct Custom { SNATIVEID sNativeID; WORD wTurnNum; } sItemCustom;
};
struct GLInventory
{
    typedef std::map<DWORD,SINVENITEM*> CELL_MAP;
    typedef CELL_MAP::iterator CELL_MAP_ITER;
    CELL_MAP items;
    CELL_MAP* GetItemList() { return &items; }
    SINVENITEM* FindPosItem(WORD x,WORD)
    { CELL_MAP_ITER it=items.find(x); return it==items.end()?NULL:it->second; }
};
struct NET_MSG_GENERIC { int type; };
namespace GLMSG
{
    struct SNET_INVEN_BOXOPEN
    {
        NET_MSG_GENERIC nmg; WORD wPosX,wPosY; BOOL bSelect[ITEM::SBOX::ITEM_SIZE];
        SNET_INVEN_BOXOPEN() : wPosX(0),wPosY(0)
        { nmg.type=1; for(int i=0;i<ITEM::SBOX::ITEM_SIZE;++i)bSelect[i]=FALSE; }
    };
    struct SNET_INVEN_RANDOMBOXOPEN
    {
        NET_MSG_GENERIC nmg; WORD wPosX,wPosY;
        SNET_INVEN_RANDOMBOXOPEN() : wPosX(0),wPosY(0) { nmg.type=2; }
    };
}
struct GLChar
{
    struct State { bool IsCONFRONTING() { return false; } } m_sCONFTING;
    struct Move { bool PathIsActive() { return false; } } m_actorMove;
    GLInventory m_cInventory;
    unsigned int job,requests; bool busy,acceptRequest; SNATIVEID selected;
    GLChar() : job(1),requests(0),busy(false),acceptRequest(true) {}
    bool VALID_HOLD_ITEM() { return false; }
    bool IsACTION(int action) { return action==GLAT_IDLE ? !busy : busy && action==GLAT_SKILL; }
    bool SIMPLE_CHECK_ITEM(const SNATIVEID& id)
    { SITEM* item=GLItemMan::GetInstance().GetItem(id); return item && (item->classes&job)!=0; }
    void MsgProcess(NET_MSG_GENERIC* message)
    {
        ++requests;
        if(!acceptRequest)return;
        if(message->type==1)
        {
            GLMSG::SNET_INVEN_BOXOPEN* request=(GLMSG::SNET_INVEN_BOXOPEN*)message;
            SINVENITEM* inventory=m_cInventory.FindPosItem(request->wPosX,request->wPosY);
            SITEM* item=GLItemMan::GetInstance().GetItem(inventory->sItemCustom.sNativeID);
            for(int i=0;i<ITEM::SBOX::ITEM_SIZE;++i)
                if(request->bSelect[i]) selected=item->sBox.sITEMS[i].nidITEM;
            m_cInventory.items.erase(request->wPosX);
        }
        else
        {
            GLMSG::SNET_INVEN_RANDOMBOXOPEN* request=(GLMSG::SNET_INVEN_RANDOMBOXOPEN*)message;
            SINVENITEM* inventory=m_cInventory.FindPosItem(request->wPosX,request->wPosY);
            if(inventory->sItemCustom.wTurnNum) --inventory->sItemCustom.wTurnNum;
        }
    }
};
typedef int EMCHARINDEX;
enum { GLCI_BRAWLER_M, GLCI_BRAWLER_W, GLCI_SWORDSMAN_M, GLCI_SWORDSMAN_W,
    GLCI_ARCHER_M, GLCI_ARCHER_W, GLCI_SHAMAN_M, GLCI_SHAMAN_W, GLSCHOOL_NUM=3 };
struct SCHARDATA2 { GLInventory m_cInventory; };
namespace GLCONST_CHAR
{
    static SCHARDATA2 defaults[GLSCHOOL_NUM][8];
    bool VAID_CHAR_DATA2(WORD school,EMCHARINDEX profile) { return school<3 && profile<8; }
    SCHARDATA2& GET_CHAR_DATA2(WORD school,EMCHARINDEX profile) { return defaults[school][profile]; }
}
#include "RanLifeStarterBoxesUnderTest.inc"
static unsigned int checks=0;
static void Check(bool result,const char* name)
{ ++checks; if(!result) { fprintf(stderr,"FAIL: %s\n",name); exit(1); } }
static SITEM& Define(WORD main,WORD sub,unsigned int classes=15)
{ SITEM& item=GLItemMan::GetInstance().items[SNATIVEID(main,sub).Key()]; item.sBasicOp.sNativeID=SNATIVEID(main,sub); item.classes=classes; return item; }
static SINVENITEM Inventory(WORD main,WORD sub,WORD count=1)
{ SINVENITEM value; value.wPosX=value.wPosY=0; value.sItemCustom.sNativeID=SNATIVEID(main,sub); value.sItemCustom.wTurnNum=count; return value; }
int main()
{
    SITEM& starter=Define(110,80); starter.sBox.m_bSelect=true; starter.sBox.m_nMaxSelect=1;
    for(WORD job=0;job<4;++job)
    {
        SITEM& jobBox=Define(150,job); // Deliberately unrestricted container.
        starter.sBox.sITEMS[job].nidITEM=jobBox.sBasicOp.sNativeID;
        SITEM& weapon=Define(1,job,1U<<job); weapon.sBasicOp.emItemType=ITEM_SUIT;
        jobBox.sBox.sITEMS[0].nidITEM=weapon.sBasicOp.sNativeID;
        // Explicit job grants are neither nested nor present in class defaults.
        // Deliberately reverse ID/job order to catch accidental numeric mapping.
        Define(110,WORD(104-job)).sBox.sITEMS[0].nidITEM=weapon.sBasicOp.sNativeID;
    }
    SITEM& random=Define(119,46); random.sBasicOp.emItemType=ITEM_RANDOMITEM;
    ITEM::Reward reward; reward.nidITEM=SNATIVEID(150,0); random.sRandomBox.vecBOX.push_back(reward);
    reward.nidITEM=SNATIVEID(119,46); random.sRandomBox.vecBOX.push_back(reward); // Cycle is bounded.
    Define(999,1).sBox.sITEMS[0].nidITEM=SNATIVEID(1,0);
    Define(151,0).sBox.sITEMS[0].nidITEM=SNATIVEID(1,0);
    SINVENITEM separate=Inventory(151,0);
    GLCONST_CHAR::GET_CHAR_DATA2(2,GLCI_BRAWLER_M).m_cInventory.items[0]=&separate;
    Check(IsStarterBox(SNATIVEID(110,80)) && IsStarterBox(SNATIVEID(119,46)),"both supplied root IDs discovered");
    Check(IsStarterBox(SNATIVEID(150,3)),"nested class boxes discovered despite cycle");
    Check(IsStarterBox(SNATIVEID(151,0)),"separately granted class-default box discovered");
    Check(!IsStarterBox(SNATIVEID(999,1)),"unrelated box excluded");
    for(WORD job=0;job<4;++job)
    {
        GLChar actor; actor.job=1U<<job;
        SINVENITEM inventory=Inventory(110,80); actor.m_cInventory.items[0]=&inventory;
        Check(TryOpenInventoryBox(actor),"starter opens");
        Check(actor.requests==1 && actor.selected==SNATIVEID(150,job),"correct job box selected");
        inventory=Inventory(150,job); actor.m_cInventory.items[0]=&inventory;
        Check(TryOpenInventoryBox(actor),"matching nested job box opens");
        Check(IsStarterBox(SNATIVEID(110,WORD(104-job))),"explicit job grant discovered");
        for(WORD box=101;box<=104;++box)
        {
            inventory=Inventory(110,box); actor.m_cInventory.items[0]=&inventory;
            const unsigned int before=actor.requests;
            const bool matching=box==WORD(104-job);
            Check(TryOpenInventoryBox(actor)==matching,"explicit box follows content job compatibility");
            Check(actor.requests==before+(matching?1U:0U),"other-job explicit box remains unopened");
        }
    }
    GLChar actor; SINVENITEM inventory=Inventory(999,1); actor.m_cInventory.items[0]=&inventory;
    Check(!TryOpenInventoryBox(actor) && actor.requests==0,"unrelated inventory preserved");
    inventory=Inventory(150,1);
    Check(!TryOpenInventoryBox(actor) && actor.requests==0,"other job box preserved");
    inventory=Inventory(110,80); actor.busy=true;
    Check(!TryOpenInventoryBox(actor) && actor.requests==0,"cast cannot overlap box opening");
    actor.busy=false; actor.acceptRequest=false;
    Check(!TryOpenInventoryBox(actor),"rejected canonical request reports no success");
    actor.acceptRequest=true; inventory=Inventory(119,46,4);
    Check(TryOpenInventoryBox(actor) && inventory.sItemCustom.wTurnNum==3,"random box consumes exactly one unit");
    printf("RanLife production starter boxes: PASS (%u checks, four jobs, mock inventory downstream)\n",checks);
    return 0;
}
