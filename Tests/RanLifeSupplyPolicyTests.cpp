#include <stdio.h>
#include <stdlib.h>
#include "../Lib_Client/G-Logic/RanLife/RanLifeSupplyPolicy.h"
static unsigned long checks=0;
#define CHECK(value)do{++checks;if(!(value)){printf("FAIL line %d: %s\n",__LINE__,#value);exit(1);}}while(0)
int main()
{
    RanLife::HunterSupplyTrip trip;
    CHECK(!trip.active);CHECK(!trip.Matches(27,1));
    CHECK(trip.NeedRefill(0));CHECK(trip.NeedRefill(16));CHECK(!trip.NeedRefill(17));
    CHECK(!trip.Enough(599));CHECK(trip.Enough(600));
    for(unsigned int now=0;now<10000;++now)
    {
        trip.Begin(27,2,50,100,RanLife::AdmissionRevision(17),now);
        CHECK(trip.active&&trip.Matches(27,17));CHECK(!trip.Matches(27,18));
        CHECK(!trip.Matches(227,17));CHECK(trip.Ready(now+500,trip.nextAction));
        CHECK(!trip.Ready(now+499,trip.nextAction));CHECK(!trip.Ready(now+29999,trip.deadline));
        CHECK(trip.Ready(now+30000,trip.deadline));
        trip.End(now);CHECK(!trip.active&&!trip.Matches(27,17));
        CHECK(!trip.Ready(now+59999,trip.retryAfter));CHECK(trip.Ready(now+60000,trip.retryAfter));
    }
    trip.Begin(227,8,2,25,100,0xffffff00U);
    CHECK(trip.Ready(0x100U,trip.nextAction));CHECK(!trip.Ready(0xffffff01U,trip.nextAction));
    CHECK(trip.Ready(0x7500U,trip.deadline));CHECK(trip.Matches(227,100));
    trip.End(0xfffff000U);CHECK(!trip.Ready(0xfffff001U,trip.retryAfter));
    CHECK(trip.Ready(0x10000U,trip.retryAfter));
    printf("RanLife hunter supply policy: PASS %lu checks\n",checks);return 0;
}
