#include <stdio.h>
#include <stdlib.h>
#include "../Lib_Client/G-Logic/RanLife/RanLifeAdmissionPolicy.h"

using namespace RanLife;
static unsigned long checks=0;
#define CHECK(value) do { ++checks; if (!(value)) { \
    printf("FAIL line %d: %s\n",__LINE__,#value); exit(1); } } while (0)

static void TestSchoolAndDummy()
{
    const UInt32 maps[3]={2,5,8};
    for (UInt32 map=0;map<3;++map)
    {
        CHECK(SchoolMapSchool(maps[map]) == int(map));
        for (UInt32 level=0;level<4;++level)
            for (UInt32 school=0;school<5;++school)
                CHECK(NoviceSchoolMapAllowed(level,school,maps[map]) ==
                    (level > 1 || school == map));
        CHECK(!NoviceSchoolMapAllowed(1,0xffffffffU,maps[map]));
        CHECK(NoviceSchoolMapAllowed(135,0xffffffffU,maps[map]));
        CHECK(SchoolMapSchool(maps[map] | (1U << 16)) == -1);
        CHECK(NoviceSchoolMapAllowed(1,0xffffffffU,maps[map] | (1U << 16)));
    }
    CHECK(SchoolMapSchool(22) == -1);
    CHECK(NoviceSchoolMapAllowed(1,0xffffffffU,22));
    CHECK(NoviceSchoolMapAllowed(1,0xffffffffU,0xffffffffU));
    // This policy does not replace the caller's independent map validation.
    for (UInt32 main=0;main<20;++main)
        for (UInt32 sub=0;sub<40;++sub)
            CHECK(IsTrainingDummyNative(main,sub) == (main == 8 && sub == 21));
    CHECK(!IsTrainingDummyNative(65544,21));
    CHECK(!IsTrainingDummyNative(8,65557));
    CHECK(!IsTrainingDummyNative(0xffffffffU,0xffffffffU));
}

static void TestSettingsAndInvalidInputs()
{
    CHECK(AdmissionSettings().Valid());
    CHECK(AdmissionSettings(0,0,1,1,1).Valid());
    CHECK(AdmissionSettings(0,0x7fffffffU,1,0x7fffffffU,0x7fffffffU).Valid());
    const AdmissionSettings bad[]={
        AdmissionSettings(10,9), AdmissionSettings(0,0x80000000U),
        AdmissionSettings(0,0,0,1), AdmissionSettings(0,0,2,1),
        AdmissionSettings(0,0,1,0x80000000U), AdmissionSettings(0,0,1,1,0),
        AdmissionSettings(0,0,1,1,0x80000000U)
    };
    for (UInt32 i=0;i<sizeof(bad)/sizeof(bad[0]);++i)
    {
        AdmissionSchedule schedule(42,bad[i]);
        CHECK(!bad[i].Valid());
        CHECK(!schedule.Observe(20000,1,true,0));
        CHECK(!schedule.Ready(20000,1,0xffffffffU));
        CHECK(!schedule.TryAdmit(20000,1,0xffffffffU));
    }
    AdmissionSchedule schedule(42,AdmissionSettings(0,0,1,1,1));
    CHECK(!schedule.Find(19999)); CHECK(!schedule.Find(20500));
    CHECK(!schedule.Observe(0,1,true,0));
    CHECK(!schedule.Observe(19999,1,true,0));
    CHECK(!schedule.Observe(20500,1,true,0));
    CHECK(!schedule.Observe(20000,0,true,0));
    CHECK(!schedule.Observe(20000,~AdmissionRevision(0),true,0));
    CHECK(!schedule.TryAdmit(20000,1,0));
    CHECK(schedule.Observe(20000,1,true,0));
    CHECK(!schedule.Ready(20000,0,0));
    CHECK(!schedule.Ready(20000,2,0));
    CHECK(!schedule.Ready(0,1,0));
    CHECK(!schedule.Observe(20000,0,true,0));
    CHECK(!schedule.Ready(20000,1,0));
    CHECK(!schedule.Observe(20000,1,true,0));
    CHECK(schedule.Observe(20000,2,true,0));
    CHECK(schedule.Ready(20000,2,0));
    schedule.Cancel(19999); schedule.Cancel(20500);
    CHECK(schedule.Ready(20000,2,0));
}

static void TestStableJitterAndRevision()
{
    AdmissionSchedule schedule(12345), same(12345), otherSeed(54321);
    UInt32 different=0;
    for (UInt32 user=20000;user<=20499;++user)
    {
        CHECK(schedule.Observe(user,7,true,100));
        CHECK(same.Observe(user,7,true,100));
        CHECK(otherSeed.Observe(user,7,true,100));
        const UInt32 due=schedule.Find(user)->due;
        CHECK(due >= 1100 && due <= 15100);
        CHECK(due == same.Find(user)->due);
        if (due != otherSeed.Find(user)->due) ++different;
        // Repeat a snapshot after the original deadline: do not postpone it.
        CHECK(schedule.Observe(user,7,true,20000));
        CHECK(schedule.Find(user)->due == due);
        CHECK(schedule.Ready(user,7,20000));
        CHECK(!schedule.Observe(user,6,true,20000));
        CHECK(schedule.Find(user)->due == due);
        CHECK(!schedule.Observe(user,6,false,20000));
        CHECK(schedule.Find(user)->active);
    }
    CHECK(different > 450);
    CHECK(!schedule.GapArmed());
    CHECK(schedule.Observe(20000,8,true,30000));
    const UInt32 newDue=schedule.Find(20000)->due;
    CHECK(newDue >= 31000 && newDue <= 45000);
    CHECK(!schedule.Ready(20000,7,50000));
    CHECK(schedule.Observe(20000,9,false,30001));
    CHECK(!schedule.Find(20000)->active);
    CHECK(!schedule.Observe(20000,8,true,50000));
    CHECK(!schedule.Observe(20000,9,true,50000));
    CHECK(!schedule.TryAdmit(20000,9,50000));
    CHECK(schedule.Observe(20000,10,true,50000));
    schedule.Cancel(20000);
    CHECK(!schedule.TryAdmit(20000,10,100000));
    CHECK(!schedule.Observe(20000,10,true,100000));
    CHECK(schedule.Observe(20000,11,true,100000));
    CHECK(schedule.Find(20000)->due >= 101000);
    // A revision must not be truncated to its low DWORD.
    const AdmissionRevision high=(AdmissionRevision(1)<<32)+11;
    CHECK(schedule.Observe(20000,high,true,120000));
    CHECK(schedule.Find(20000)->revision == high);
    CHECK(!schedule.Ready(20000,11,200000));
    CHECK(!schedule.Observe(20000,11,true,200000));
}

static void TestRetryAndGlobalCap()
{
    AdmissionSchedule schedule(77,AdmissionSettings(0,0,250,1000,5000));
    CHECK(schedule.Observe(20000,1,true,100));
    CHECK(schedule.Observe(20001,1,true,100));
    CHECK(schedule.Ready(20000,1,100));
    CHECK(schedule.TryAdmit(20000,1,100));
    CHECK(schedule.GapArmed());
    CHECK(schedule.GlobalDue() >= 350 && schedule.GlobalDue() <= 1100);
    CHECK(schedule.Find(20000)->due == 5100);
    CHECK(!schedule.Ready(20000,1,100));
    CHECK(!schedule.TryAdmit(20000,1,100));
    CHECK(!schedule.TryAdmit(20001,1,100));
    CHECK(!schedule.TryAdmit(20001,1,schedule.GlobalDue()-1));
    CHECK(schedule.Observe(20000,1,true,1000));
    CHECK(schedule.Find(20000)->due == 5100);
    CHECK(schedule.TryAdmit(20001,1,schedule.GlobalDue()));
    CHECK(!schedule.Ready(20000,1,5099));
    CHECK(schedule.Ready(20000,1,5100));
    CHECK(schedule.TryAdmit(20000,1,5100));
    CHECK(schedule.Find(20000)->due == 10100);
    // A new revision does not reset the shared budget.
    CHECK(schedule.Observe(20002,99,true,5100));
    CHECK(!schedule.TryAdmit(20002,99,5100));

    AdmissionSchedule population(99,AdmissionSettings(0,0,3,9,5000));
    bool admitted[500]={false};
    for (UInt32 user=20000;user<=20499;++user)
        CHECK(population.Observe(user,1,true,0));
    UInt32 total=0, previous=0;
    for (UInt32 now=0;now<5000 && total<500;++now)
    {
        UInt32 thisTick=0;
        for (UInt32 user=20000;user<=20499;++user)
            if (!admitted[user-20000] && population.TryAdmit(user,1,now))
            {
                if (total) CHECK(now-previous >= 3);
                previous=now; admitted[user-20000]=true; ++total; ++thisTick;
            }
        CHECK(thisTick <= 1); // Includes the initial 500-identity command frame.
    }
    CHECK(total == 500);
}

static void TestTickWrap()
{
    const UInt32 now=0xfffffff0U;
    AdmissionSchedule schedule(1,AdmissionSettings(16,16,16,16,32));
    CHECK(schedule.Observe(20000,1,true,now));
    CHECK(schedule.Observe(20001,1,true,now));
    CHECK(schedule.Find(20000)->due == 0);
    CHECK(!schedule.Ready(20000,1,0xffffffffU));
    CHECK(schedule.Ready(20000,1,0));
    CHECK(schedule.TryAdmit(20000,1,0));
    CHECK(!schedule.Ready(20001,1,15));
    CHECK(schedule.TryAdmit(20001,1,16));
    CHECK(schedule.GlobalDue() == 32);
    CHECK(schedule.TryAdmit(20000,1,32));
    CHECK(schedule.Find(20000)->due == 64);
    CHECK(!AdmissionSchedule::TickReady(0,1));
    CHECK(AdmissionSchedule::TickReady(0,0));
    CHECK(AdmissionSchedule::TickReady(1,0));
    CHECK(!AdmissionSchedule::TickReady(0,0x80000000U));
    // The global gate may wrap to exactly zero and must remain armed.
    AdmissionSchedule globalZero(2,AdmissionSettings(0,0,16,16,32));
    CHECK(globalZero.Observe(20000,1,true,now));
    CHECK(globalZero.Observe(20001,1,true,now));
    CHECK(globalZero.TryAdmit(20000,1,now));
    CHECK(globalZero.GlobalDue() == 0 && globalZero.GapArmed());
    CHECK(!globalZero.TryAdmit(20001,1,0xffffffffU));
    CHECK(globalZero.TryAdmit(20001,1,0));
}

int main()
{
    TestSchoolAndDummy(); TestSettingsAndInvalidInputs();
    TestStableJitterAndRevision(); TestRetryAndGlobalCap(); TestTickWrap();
    printf("RanLife admission policy: PASS (%lu checks), pointer=%u; no DB/runtime deployment\n",
        checks,unsigned(sizeof(void*)));
    return 0;
}
