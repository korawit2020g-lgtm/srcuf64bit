#include <math.h>
#include <stdio.h>
#include <stdlib.h>
typedef unsigned long DWORD;typedef long long LONGLONG;typedef int EMITEM_TYPE;
const int GLAT_IDLE=0,GLAT_ATTACK=1;
namespace CDebugSet {void ToFileWithTime(const char*,const char*,...){}}
struct D3DXVECTOR3
{
    float x,y,z;D3DXVECTOR3(float a=0,float b=0,float c=0):x(a),y(b),z(c){}
    D3DXVECTOR3 operator-(const D3DXVECTOR3& other)const{return D3DXVECTOR3(x-other.x,y-other.y,z-other.z);}
};
float D3DXVec3Length(const D3DXVECTOR3* value){return (float)sqrt(value->x*value->x+value->y*value->y+value->z*value->z);}
struct NET_MSG_GENERIC {DWORD unused;};
namespace GLMSG
{
    struct SNETPC_REQ_BUY_FROM_NPC
    {NET_MSG_GENERIC message;DWORD sNID,dwNPCID,dwChannel;unsigned short wPosX,wPosY,wBuyNum;};
}
struct Land{};
struct Npc
{
    Land* m_pLandMan;D3DXVECTOR3 position;DWORD m_sNativeID,m_dwGlobID;
    Npc():m_pLandMan(NULL),position(2,0,0),m_sNativeID(77),m_dwGlobID(88){}
    const D3DXVECTOR3& GetPosition(){return position;}
    unsigned short GetBodyRadius(){return 1;}
};
typedef Npc* PGLCROW;
typedef Npc GLCrow;
struct GLChar
{
    Land land;Land* m_pLandMan;D3DXVECTOR3 m_vPos;LONGLONG m_lnMoney;
    struct Map {DWORD dwID;Map():dwID(2){}}m_sMapID;
    DWORD GetRanLifeUserNum(){return 20050;}
    struct Move{bool path;Move():path(false){}bool PathIsActive(){return path;}}m_actorMove;
    struct Trade{bool active;Trade():active(false){}bool Valid(){return active;}}m_sTrade;
    struct Market{bool open;Market():open(false){}bool IsOpen(){return open;}}m_sPMarket;
    bool held,reject,preflight;int action;DWORD stock,calls,sku;GLMSG::SNETPC_REQ_BUY_FROM_NPC last;
    GLChar():m_pLandMan(&land),m_lnMoney(10000),held(false),reject(false),preflight(true),action(GLAT_IDLE),stock(0),calls(0),sku(13){}
    bool IsACTION(int value){return action==value;}bool VALID_HOLD_ITEM(){return held;}
    unsigned short GETBODYRADIUS(){return 1;}
    void MsgProcess(NET_MSG_GENERIC* message)
    {++calls;last=*(GLMSG::SNETPC_REQ_BUY_FROM_NPC*)message;if(!reject){stock+=3000;m_lnMoney-=100;}}
};
namespace RanLife
{
    // Independently tested against the actual native pre-mutation prefix.
    struct HunterNpcPurchaseCheck{const char* reason;DWORD item;HunterNpcPurchaseCheck():reason("ok"),item(13){}};
    bool CheckHunterNpcPurchase(GLChar& a,GLCrow&,DWORD,unsigned short,unsigned short,bool,HunterNpcPurchaseCheck& check)
    {check.item=a.sku;return a.preflight;}
    struct Point{float x,y,z;Point(float a,float b,float c):x(a),y(b),z(c){}bool IsValid(){return x==x&&x>=-1e20f&&x<=1e20f;}};
    namespace SupplyDetail
    {
        struct Offer{PGLCROW npc;DWORD channel,item;unsigned short x,y;LONGLONG price;Offer():npc(NULL),channel(1),item(13),x(3),y(4),price(100){}};
        void ReportPurchase(GLChar&,GLCrow&,const HunterNpcPurchaseCheck&,const char*,bool=false){}
        DWORD Stock(GLChar& actor,EMITEM_TYPE){return actor.stock;}
        #include "RanLifeSupplyBuyUnderTest.inc"
    }
}
static unsigned long checks=0;
#define CHECK(value)do{++checks;if(!(value)){printf("FAIL line %d: %s\n",__LINE__,#value);exit(1);}}while(0)
int main()
{
    GLChar actor;Npc npc;npc.m_pLandMan=&actor.land;
    RanLife::SupplyDetail::Offer offer;offer.npc=&npc;
    CHECK(RanLife::SupplyDetail::BuyOffer(actor,offer,0));CHECK(actor.calls==1&&actor.stock==3000&&actor.m_lnMoney==9900);
    CHECK(actor.last.dwNPCID==88&&actor.last.sNID==77&&actor.last.dwChannel==1);
    CHECK(actor.last.wPosX==3&&actor.last.wPosY==4&&actor.last.wBuyNum==1);
    actor.reject=true;CHECK(!RanLife::SupplyDetail::BuyOffer(actor,offer,0));CHECK(actor.calls==2&&actor.stock==3000);
    actor.reject=false;
    offer.npc=NULL;CHECK(!RanLife::SupplyDetail::BuyOffer(actor,offer,0));offer.npc=&npc;
    Land other;npc.m_pLandMan=&other;CHECK(!RanLife::SupplyDetail::BuyOffer(actor,offer,0));npc.m_pLandMan=&actor.land;
    actor.action=GLAT_ATTACK;CHECK(!RanLife::SupplyDetail::BuyOffer(actor,offer,0));actor.action=GLAT_IDLE;
    actor.m_actorMove.path=true;CHECK(!RanLife::SupplyDetail::BuyOffer(actor,offer,0));actor.m_actorMove.path=false;
    actor.held=true;CHECK(!RanLife::SupplyDetail::BuyOffer(actor,offer,0));actor.held=false;
    actor.m_sTrade.active=true;CHECK(!RanLife::SupplyDetail::BuyOffer(actor,offer,0));actor.m_sTrade.active=false;
    actor.m_sPMarket.open=true;CHECK(!RanLife::SupplyDetail::BuyOffer(actor,offer,0));actor.m_sPMarket.open=false;
    offer.price=0;CHECK(!RanLife::SupplyDetail::BuyOffer(actor,offer,0));offer.price=-1;
    CHECK(!RanLife::SupplyDetail::BuyOffer(actor,offer,0));offer.price=10000;
    CHECK(!RanLife::SupplyDetail::BuyOffer(actor,offer,0));offer.price=100;
    npc.position.x=53;CHECK(!RanLife::SupplyDetail::BuyOffer(actor,offer,0));CHECK(actor.calls==2);
    npc.position.x=52;CHECK(RanLife::SupplyDetail::BuyOffer(actor,offer,0));CHECK(actor.calls==3);
    union FloatBits{unsigned int bits;float value;}nan;nan.bits=0x7fc00000U;npc.position.x=nan.value;
    CHECK(!RanLife::SupplyDetail::BuyOffer(actor,offer,0));CHECK(actor.calls==3);
    npc.position.x=2;actor.preflight=false;
    CHECK(!RanLife::SupplyDetail::BuyOffer(actor,offer,0));CHECK(actor.calls==3);
    actor.preflight=true;actor.sku=74;
    CHECK(!RanLife::SupplyDetail::BuyOffer(actor,offer,0));CHECK(actor.calls==3);
    printf("RanLife actual NPC supply buy adapter: PASS %lu checks\n",checks);return 0;
}
