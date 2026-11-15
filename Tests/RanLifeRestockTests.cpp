// Real maintenance/visit/sale adapters. Native NPC handler, world and DB are
// controlled ports; no game process or database is used by this test.
#define RANLIFE_RESTOCK_FIXTURE
#define main ExistingPotionFixtureMain
#define MaintainHunterPotions FixtureMaintainHunterPotions
#include "RanLifePotionServiceTests.cpp"
#undef MaintainHunterPotions
#undef main
const BOOL TRUE=1,FALSE=0;
static void StringCchCopyA(char* out,size_t size,const char* in){strncpy_s(out,size,in,_TRUNCATE);}
static unsigned publishes=0;
namespace CDebugSet{void ToFileWithTime(const char*,const char*,...){}}
namespace RanLife
{
    const int TOWN_HUNTER=1;
    static bool bound=true,offerAvailable=true,healPending=false,mobPending=false;
    static int GetTownRole(GLChar&){return TOWN_HUNTER;}
    static bool HasHunterFieldStateBinding(GLChar&){return bound;}
    static bool IsCommerceBusy(GLChar&){return false;}
    static bool HasHunterPartySupportPending(GLGaeaServer&,GLChar&){return healPending;}
    static bool HasHunterMobSkillPendingEffects(GLGaeaServer&,GLChar&){return mobPending;}
    static bool SkillMetadataFinite(float f){return _finite(double(f))!=0;}
    static void PublishHunterFieldState(GLGaeaServer&,GLChar&,DWORD){++publishes;}
    namespace ConsumableDetail{static bool Ready(GLChar& a,bool){return a.persistent && !a.held && a.alive;}}
    namespace SupplyDetail
    {
        static Runtime states[450];
        static Runtime* Current(GLChar& a){Runtime& s=states[0];return s.actor==&a && s.gaea==a.m_dwGaeaID?&s:NULL;}
        static bool TripCurrent(GLChar&,Runtime& s,DWORD now){return s.trip.active && !HunterSupplyTrip::Ready(now,s.trip.deadline+5000U);}
        static bool GroundNearMerchant(GLLandMan*,PGLCROW,GLChar&,D3DXVECTOR3& p){p=D3DXVECTOR3();return true;}
        static bool Recall(GLGaeaServer& f,GLChar& a,DWORD map,const D3DXVECTOR3&){a.m_sMapID=SNATIVEID(map);a.m_pLandMan=f.GetByMapID(a.m_sMapID);return a.m_pLandMan!=NULL;}
        static bool Return(GLGaeaServer& f,GLChar& a,Runtime& s,DWORD now){a.m_sMapID=SNATIVEID(DWORD(s.trip.originalMap));a.m_pLandMan=f.GetByMapID(a.m_sMapID);s.trip.End(now);return true;}
    }
    static bool IsHunterSupplyBusy(GLChar& a){return SupplyDetail::Current(a) && SupplyDetail::Current(a)->trip.active;}
    static bool IsHunterPotionRecoveryUncertain(GLChar& a){return PotionServiceDetail::states[0].actor==&a && PotionServiceDetail::states[0].recoveryUncertain;}
    static bool HunterKeepLoot(GLChar&,const SITEMCUSTOM& c){return c.sNativeID==SNATIVEID(99,9);}
    namespace HunterLootDetail
    {
        static bool SamePhysical(const SITEMCUSTOM& a,const SITEMCUSTOM& b){return a.sNativeID==b.sNativeID && a.lnGenNum==b.lnGenNum && a.cGenType==b.cGenType;}
        static bool RestoreHold(GLChar& a,WORD x,WORD y){GLMSG::SNETPC_REQ_HOLD_TO_INVEN r;r.wPosX=x;r.wPosY=y;a.MsgProcess(&r);return !a.held;}
    }
    bool SellHunterSupplyItem(GLGaeaServer&,GLChar&,GLCrow&);
    namespace PotionServiceDetail
    {
        static bool Enabled(){return true;}
        static bool Catalog(){return true;}
        static void RemoveExpired(GLGaeaServer&,GLChar&){}
        static bool Offer(GLChar&,GLLandMan* land,SupplyDetail::Offer& out){out.npc=offerAvailable && land?land->npc:NULL;return out.npc!=NULL;}
#include "PotionRestockHelpersUnderTest.inc"
    }
#include "PotionMaintainUnderTest.inc"
}
#include "SupplySaleUnderTest.inc"
static RanLife::PotionServiceDetail::Runtime& SeedRestock(GLGaeaServer& f,GLChar& a,int starter=0)
{
    Reset();RanLife::bound=RanLife::offerAvailable=true;RanLife::healPending=RanLife::mobPending=false;publishes=0;
    f.actor=&a;a.field=&f;a.m_pLandMan=&f.home;a.m_sMapID=SNATIVEID(27,0);
    RanLife::SupplyDetail::states[0]=RanLife::SupplyDetail::Runtime();
    RanLife::PotionServiceDetail::Runtime& s=RanLife::PotionServiceDetail::states[0];s=RanLife::PotionServiceDetail::Runtime();
    s.actor=&a;s.gaea=a.m_dwGaeaID;s.starter=starter;strcpy_s(s.lease,a.lease);
    SITEM gear;gear.sBasicOp.emItemType=ITEM_SUIT;gear.sBasicOp.dwFlags=0;
    GLItemMan::GetInstance().items[SNATIVEID(99,1).dwID]=gear;
    GLItemMan::GetInstance().items[SNATIVEID(99,9).dwID]=gear;
    return s;
}
static void MobGear(GLChar& a,WORD sub=1)
{
    Add(a,SNATIVEID(99,sub));
    GLInventory::CELL_MAP& items=*a.m_cInventory.GetItemList();
    for(GLInventory::CELL_MAP_ITER i=items.begin();i!=items.end();++i)
        if(i->second->sItemCustom.sNativeID==SNATIVEID(99,sub) && !i->second->sItemCustom.lnGenNum)
        {i->second->sItemCustom.cGenType=EMGEN_MOB;i->second->sItemCustom.lnGenNum=100+i->first.first;break;}
}
static bool Step(GLGaeaServer& f,GLChar& a,DWORD now){return RanLife::MaintainHunterPotions(f,a,now);}
static void TestFullBagSaleThenPaidKit()
{
    GLGaeaServer f;GLChar a;SeedRestock(f,a);a.m_lnMoney=10;a.m_cInventory.capacity=5;
    for(unsigned i=0;i<5;++i)MobGear(a);
    CHECK(Step(f,a,1000));CHECK(a.m_sMapID==SNATIVEID(22,0));CHECK(!a.sales && !a.buyCalls);
    CHECK(Step(f,a,1500));CHECK(a.sales==1 && a.m_lnMoney==100010 && a.buyCalls==0);
    CHECK(Step(f,a,2000));CHECK(a.sales==2 && a.m_lnMoney==200010);
    CHECK(Step(f,a,2500));CHECK(a.sales==3 && a.buyCalls==0); // Room for all three native contents.
    CHECK(Step(f,a,3000));CHECK(a.buyCalls==1 && a.openCalls==1 && RanLife::PotionServiceDetail::Stock(a,60));
    CHECK(a.m_lnMoney==100010 && f.saves>=3);
    CHECK(Step(f,a,3500));CHECK(a.m_sMapID==SNATIVEID(27,0) && !RanLife::IsHunterSupplyBusy(a));
    CHECK(!Step(f,a,3600));CHECK(a.sales==3 && a.buyCalls==1 && !a.held);
}
static void TestMissingOfferDoesNotStopHunt()
{
    GLGaeaServer f;GLChar a;SeedRestock(f,a);RanLife::offerAvailable=false;a.m_lnMoney=100;
    CHECK(!Step(f,a,1000));CHECK(!f.stops && !a.stops && !a.buyCalls);
    for(DWORD n=1100;n<61000;n+=250){CHECK(!Step(f,a,n));CHECK(!f.stops && !a.stops);}
    CHECK(!a.insertCalls && !a.sales);
}
static void TestNoLootReturnsAndRetriesWithoutBlocking()
{
    GLGaeaServer f;GLChar a;SeedRestock(f,a);a.m_lnMoney=1;
    CHECK(Step(f,a,1000));CHECK(Step(f,a,1500));CHECK(a.m_sMapID==SNATIVEID(27,0));
    const unsigned stops=f.stops;
    for(DWORD n=1600;n<60000;n+=250)CHECK(!Step(f,a,n));
    CHECK(f.stops==stops && !a.sales && !a.buyCalls && a.m_lnMoney==1);
}
static void TestFullKitCanSellWithoutBuyingAnother()
{
    GLGaeaServer f;GLChar a;SeedRestock(f,a);Trio(a);a.m_cInventory.capacity=7;
    for(unsigned n=0;n<4;++n)MobGear(a);
    CHECK(Step(f,a,1000));for(DWORD n=1500;n<=3000;n+=500)CHECK(Step(f,a,n));
    CHECK(a.sales==3 && a.m_sMapID==SNATIVEID(27,0) && !a.buyCalls && !a.openCalls);
    CHECK(RanLife::PotionServiceDetail::Stock(a,60));
}
static void TestPendingAndUncertainReceipts()
{
    GLGaeaServer f;GLChar a;RanLife::PotionServiceDetail::Runtime& s=SeedRestock(f,a,2);a.m_cInventory.capacity=4;
    for(unsigned n=0;n<4;++n)MobGear(a);
    CHECK(Step(f,a,1000));for(DWORD n=1500;n<=3000;n+=500)CHECK(Step(f,a,n));
    CHECK(a.sales==3 && !a.buyCalls && !a.insertCalls && !COdbcManager::Instance().claims && !COdbcManager::Instance().finishes && s.starter==2);
    GLGaeaServer uncertain;GLChar b;RanLife::PotionServiceDetail::Runtime& u=SeedRestock(uncertain,b,2);u.recoveryUncertain=true;
    CHECK(Step(uncertain,b,1000));CHECK(!b.sales && !b.buyCalls && b.m_sMapID==SNATIVEID(27,0));
}
static void TestSaleSaveFenceAndAmmoRetry()
{
    GLGaeaServer f;GLChar a;SeedRestock(f,a);a.m_lnMoney=1;MobGear(a);MobGear(a);
    RanLife::SupplyDetail::Runtime& trip=RanLife::SupplyDetail::states[0];trip.actor=&a;trip.gaea=a.m_dwGaeaID;strcpy_s(trip.lease,a.lease);trip.trip.retryAfter=45000;
    CHECK(Step(f,a,1000));CHECK(Step(f,a,1500));CHECK(a.sales==1);
    f.saveResult=false;CHECK(Step(f,a,2000));CHECK(a.sales==1 && !a.buyCalls);
    f.saveResult=true;CHECK(Step(f,a,2500));CHECK(a.sales==2);
    CHECK(Step(f,a,3000));CHECK(Step(f,a,3500));CHECK(trip.trip.retryAfter==45000);
    CHECK(!RanLife::PotionServiceDetail::states[0].paidSavePending);
}
static void TestProtectedItemsAndNativeRejection()
{
    GLGaeaServer f;GLChar a;SeedRestock(f,a);a.m_sMapID=SNATIVEID(22,0);a.m_pLandMan=&f.market;
    MobGear(a,9);Trio(a);CHECK(!RanLife::SellHunterSupplyItem(f,a,f.merchant));CHECK(!a.sales);
    MobGear(a);a.saleOK=false;const size_t count=a.m_cInventory.items.size();const LONGLONG gold=a.m_lnMoney;
    CHECK(!RanLife::SellHunterSupplyItem(f,a,f.merchant));CHECK(!a.held && a.m_cInventory.items.size()==count && a.m_lnMoney==gold);
    a.saleOK=true;a.persistent=false;CHECK(!RanLife::SellHunterSupplyItem(f,a,f.merchant));a.persistent=true;
    RanLife::mobPending=true;CHECK(!RanLife::SellHunterSupplyItem(f,a,f.merchant));RanLife::mobPending=false;
    a.m_sTrade.value=true;CHECK(!RanLife::SellHunterSupplyItem(f,a,f.merchant));a.m_sTrade.value=false;
    CHECK(RanLife::SellHunterSupplyItem(f,a,f.merchant));CHECK(a.sales==1 && !a.held && a.m_lnMoney==gold+100000);
}
static void TestSaleProtectionCategories()
{
    for(unsigned bad=0;bad<12;++bad)
    {
        GLGaeaServer f;GLChar a;SeedRestock(f,a);SITEM item=GLItemMan::GetInstance().items[SNATIVEID(99,1).dwID];
        SITEMCUSTOM custom;custom.sNativeID=SNATIVEID(99,1);custom.cGenType=EMGEN_MOB;custom.lnGenNum=1;
        CHECK(RanLife::SupplySaleDetail::Candidate(a,custom,item));
        switch(bad){case 0:custom.cGenType=EMGEN_INIT;break;case 1:custom.lnGenNum=0;break;
        case 2:custom.dwPetID=1;break;case 3:custom.dwVehicleID=1;break;case 4:custom.nidDISGUISE=SNATIVEID(99,1);break;
        case 5:item.sBasicOp.sale=false;break;case 6:item.sBasicOp.event=true;break;
        case 7:item.sBasicOp.dwFlags=ITEM_TIMELMT;break;case 8:item.sBasicOp.emItemType=ITEM_CURE;break;
        case 9:item.sBasicOp.emItemType=ITEM_ARROW;break;case 10:item.sBasicOp.emItemType=ITEM_QITEM;break;
        case 11:custom.sNativeID=SNATIVEID(99,9);break;}
        CHECK(!RanLife::SupplySaleDetail::Candidate(a,custom,item));
    }
}
int main()
{
    ExistingPotionFixtureMain();
    TestFullBagSaleThenPaidKit();TestMissingOfferDoesNotStopHunt();TestNoLootReturnsAndRetriesWithoutBlocking();
    TestFullKitCanSellWithoutBuyingAnother();TestPendingAndUncertainReceipts();TestSaleSaveFenceAndAmmoRetry();TestProtectedItemsAndNativeRejection();TestSaleProtectionCategories();
    printf("PASS actual restock coordinator and NPC sale: %u checks; controlled native handler/world/DB\n",checks);return 0;
}
