#include <stdio.h>
#include <stdlib.h>
#include "../Lib_Client/G-Logic/RanLife/RanLifeCommercePolicy.h"

using namespace RanLife;
static unsigned long checks=0;
#define CHECK(value) do { ++checks; if (!(value)) { \
    printf("FAIL line %d: %s\n",__LINE__,#value); exit(1); } } while (0)

static void TestIdentity()
{
    for (UInt32 user=19998;user<20502;++user)
    {
        CHECK(CommerceAIIdentity(user,user) == (user >= 20000 && user <= 20499));
        CHECK(!CommerceAIIdentity(user,user+1));
    }
    CHECK(!CommerceAIIdentity(0,0));
    CHECK(!CommerceAIIdentity(0xffffffffU,0xffffffffU));
    CHECK(!CommerceAIIdentity(20000,0));
}

static void TestProvenance()
{
    for (UInt32 generation=0;generation<256;++generation)
        CHECK(CommerceEligibleMobStock(generation,1,true,false,false,false,false,true) ==
            (generation == 5));
    CHECK(!CommerceEligibleMobStock(5,0,true,false,false,false,false,true));
    CHECK(!CommerceEligibleMobStock(5,-1,true,false,false,false,false,true));
    CHECK(CommerceEligibleMobStock(5,(__int64(1)<<40),true,false,false,false,false,true));
    CHECK(!CommerceEligibleMobStock(5,1,false,false,false,false,false,true));
    CHECK(!CommerceEligibleMobStock(5,1,true,true,false,false,false,true));
    CHECK(!CommerceEligibleMobStock(5,1,true,false,true,false,false,true));
    CHECK(!CommerceEligibleMobStock(5,1,true,false,false,true,false,true));
    CHECK(!CommerceEligibleMobStock(5,1,true,false,false,false,true,true));
    CHECK(!CommerceEligibleMobStock(5,1,true,false,false,false,false,false));
    for (UInt32 mask=0;mask<64;++mask)
        CHECK(CommerceEligibleMobStock(5,1,(mask&1)!=0,(mask&2)!=0,
            (mask&4)!=0,(mask&8)!=0,(mask&16)!=0,(mask&32)!=0) == (mask == 33));
}

static void TestPrices()
{
    UInt32 low=50000,high=5000,changed=0,highSerialChanged=0;
    for (UInt32 ordinal=0;ordinal<50000;++ordinal)
    {
        const UInt32 shop=20000+ordinal%25;
        const UInt32 price=CommerceTrialPrice(shop,1000+ordinal%50,ordinal+1,0,0);
        CHECK(price >= 5000 && price <= 50000);
        CHECK(price == CommerceTrialPrice(shop,1000+ordinal%50,ordinal+1,0,0));
        if (price < low) low=price;
        if (price > high) high=price;
        if (price != CommerceTrialPrice(shop+1,1000+ordinal%50,ordinal+1,0,0)) ++changed;
        if (price != CommerceTrialPrice(shop,1000+ordinal%50,
            (CommerceSerial(1)<<32)+ordinal+1,0,0)) ++highSerialChanged;
    }
    CHECK(low < 5100 && high > 49900);
    CHECK(changed > 49000 && highSerialChanged > 49000);
    for(UInt32 quantity=1;quantity<=50000;++quantity)
    {
        const UInt32 unit=CommerceStackUnitPrice(CommerceTrialPrice(20000,1,quantity,0,0),quantity);
        CHECK(CommerceListingPrice(unit,quantity));
        CHECK(__int64(unit)*quantity>=5000 && __int64(unit)*quantity<=50000);
    }
    CHECK(!CommerceStackUnitPrice(10000,0));CHECK(!CommerceStackUnitPrice(10000,50001));
    CHECK(!CommerceListingPrice(-1,1));CHECK(!CommerceListingPrice(50000,0));
    CHECK(!CommerceListingPrice(50000,2));CHECK(!CommerceListingPrice(4999,1));
    CHECK(CommerceEligibleMobStock(5,1,true,false,true,false,false,true,true));
    CHECK(!CommerceEligibleMobStock(1,1,true,false,true,false,false,true,true));
    CHECK(CommerceUpgradePrice(false)==250000 && CommerceUpgradePrice(true)==350000);
    CHECK(CommerceGearPrice(109)==0 && CommerceGearPrice(110)==100000 && CommerceGearPrice(119)==100000);
    CHECK(CommerceGearPrice(120)==500000 && CommerceGearPrice(129)==500000);
    CHECK(CommerceGearPrice(130)==1000000 && CommerceGearPrice(135)==1000000 && CommerceGearPrice(136)==0);
    for(UInt32 seed=0;seed<10000;++seed)
    {
        CHECK(CommerceElementPrice(seed)>=5000 && CommerceElementPrice(seed)<=10000);
        CHECK(CommerceRingPrice(seed)>=25000 && CommerceRingPrice(seed)<=35000);
    }
    CHECK(CommerceMedicinePrice(300,10)==27 && CommerceMedicinePrice(300,1)==270);
    CHECK(!CommerceMedicinePrice(0,1) && !CommerceMedicinePrice(100,0));
}

static void TestChatGate()
{
    CommerceChatGate actor,other,global;
    CHECK(CommerceTryChat(actor,global,0));
    CHECK(actor.armed && actor.due == 300000 && global.due == 30000);
    CHECK(!CommerceTryChat(actor,global,1));
    CHECK(!CommerceTryChat(other,global,29999));
    CHECK(!other.armed);
    CHECK(CommerceTryChat(other,global,30000));
    CHECK(!CommerceTryChat(actor,global,299999));
    CHECK(CommerceTryChat(actor,global,300000));
    CHECK(!CommerceTryChat(actor,global,300001));
    CommerceChatGate invalidActor,invalidGlobal;
    CHECK(!CommerceTryChat(invalidActor,invalidGlobal,1,0,1));
    CHECK(!CommerceTryChat(invalidActor,invalidGlobal,1,1,0));
    CHECK(!CommerceTryChat(invalidActor,invalidGlobal,1,0x80000000U,1));
    CHECK(!CommerceTryChat(invalidActor,invalidGlobal,1,1,0x80000000U));
    CHECK(!invalidActor.armed && !invalidGlobal.armed);
    CommerceChatGate wrapActor,wrapGlobal;
    CHECK(CommerceTryChat(wrapActor,wrapGlobal,0xfffffff0U,32,16));
    CHECK(!CommerceTryChat(wrapActor,wrapGlobal,15,32,16));
    CHECK(CommerceTryChat(wrapActor,wrapGlobal,16,32,16));
    CHECK(wrapActor.due == 48 && wrapGlobal.due == 32);
}

int main()
{
    TestIdentity();
    TestProvenance();
    TestPrices();
    TestChatGate();
    printf("PASS RanLife commerce policy checks=%lu pointer-bytes=%u\n",checks,
        unsigned(sizeof(void*)));
    return 0;
}
