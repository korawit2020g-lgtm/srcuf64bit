// Actual realtime/selection/request/target/effect functions with native actor
// and resource ports mocked; no sampled Integrated maintenance is executed.
#define main ExistingPartyBuffFixtureMain
#include "RanLifePartyBuffFieldTests.cpp"
#undef main

static void TestRealtimeAttackingCasterOnly()
{
    Reset();GLGaeaServer field;GLChar caster,member(20051,51);field.Add(caster);field.Add(member);
    GLSKILL& skill=Heal(caster);caster.action=member.action=GLAT_ATTACK;member.hp=20;
    CHECK(RanLife::FrameHunterPartySupport(field,caster,clockTick));
    CHECK(caster.action==GLAT_SKILL && caster.casts==1 && caster.resourceCharges==1 && caster.combatStops==1);
    CHECK(member.action==GLAT_ATTACK && !member.combatStops && !member.casts);
    CHECK(RanLife::IsHunterPartyBuffCast(field,caster,skill.m_sBASIC.sNATIVEID,
        caster.lastRequest.wTARGET_NUM,caster.lastRequest.sTARGET_IDS));
    for(unsigned frame=1;frame<500;++frame)
        CHECK(RanLife::FrameHunterPartySupport(field,caster,clockTick+frame)); // Existing cast owns the frame, no recast.
    CHECK(caster.casts==1 && caster.resourceCharges==1 && caster.combatStops==1 && member.action==GLAT_ATTACK);
    SSKILLACT effect=HealProof(field,caster,member,skill.m_sBASIC.sNATIVEID);
    CHECK(RanLife::VerifyHunterPartyHealEffect(field,field.land,effect));member.hp=90;
    CHECK(!RanLife::VerifyHunterPartyHealEffect(field,field.land,effect));
    caster.action=GLAT_IDLE;clockTick+=500;
    CHECK(!RanLife::FrameHunterPartySupport(field,caster,clockTick));
    CHECK(caster.casts==1 && caster.resourceCharges==1 && member.action==GLAT_ATTACK);
}
static void TestNoCandidateNeverCancels()
{
    for(int deny=0;deny<10;++deny)
    {
        Reset();GLGaeaServer field;GLChar caster,member(20051,51);field.Add(caster);field.Add(member);
        Heal(caster);caster.action=GLAT_ATTACK;member.hp=20;
        if(deny==0)caster.ready=EMSKILL_NOTMP;
        if(deny==1)caster.ready=EMSKILL_DELAYTIME;
        if(deny==2)member.hp=100;
        if(deny==3)member.party=43;
        if(deny==4)member.position.x=300;
        if(deny==5)caster.branchAllowed=false;
        if(deny==6)caster.spi=false;
        if(deny==7)caster.held=true;
        if(deny==8)caster.m_sTrade.active=true;
        if(deny==9)caster.commerce=true;
        CHECK(!RanLife::FrameHunterPartySupport(field,caster,clockTick));
        clockTick+=500;CHECK(!RanLife::FrameHunterPartySupport(field,caster,clockTick));
        CHECK(caster.action==GLAT_ATTACK && !caster.combatStops && !caster.casts && !caster.resourceCharges && !caster.moves);
    }
}
static void TestPollingAndPendingProof()
{
    Reset();GLGaeaServer field;GLChar caster,member(20051,51);field.Add(caster);field.Add(member);GLSKILL& skill=Heal(caster);
    caster.action=GLAT_ATTACK;member.hp=100;
    CHECK(!RanLife::FrameHunterPartySupport(field,caster,clockTick));member.hp=20;
    clockTick+=499;CHECK(!RanLife::FrameHunterPartySupport(field,caster,clockTick) && !caster.combatStops);
    ++clockTick;CHECK(RanLife::FrameHunterPartySupport(field,caster,clockTick));
    CHECK(caster.casts==1 && caster.combatStops==1);
    // Native damage delay can outlive animation. Keep the first request proof
    // until its actual effect, even when the actor has returned to idle.
    caster.action=GLAT_IDLE;clockTick+=500;
    CHECK(RanLife::FrameHunterPartySupport(field,caster,clockTick) && caster.resourceCharges==1);
    CHECK(RanLife::TryHunterPartySupport(field,caster,clockTick)); // Maintenance cannot loot/equip over a pending native effect.
    SSKILLACT effect=HealProof(field,caster,member,skill.m_sBASIC.sNATIVEID);
    CHECK(RanLife::VerifyHunterPartyHealEffect(field,field.land,effect));member.hp=50;
    CHECK(!RanLife::VerifyHunterPartyHealEffect(field,field.land,effect));
    caster.action=GLAT_ATTACK;caster.ready=EMSKILL_DELAYTIME;clockTick+=500;
    CHECK(!RanLife::FrameHunterPartySupport(field,caster,clockTick) && caster.combatStops==1);
}
static void TestNeverInterruptSkillsMovementOrOtherBuilds()
{
    for(int deny=0;deny<5;++deny)
    {
        Reset();GLGaeaServer field;GLChar caster,member(20051,51);field.Add(caster);field.Add(member);Heal(caster);member.hp=20;
        if(deny==0)caster.action=GLAT_SKILL;
        if(deny==1){caster.action=GLAT_MOVE;caster.m_actorMove.active=true;}
        if(deny==2)caster.spi=false;
        if(deny==3)caster.persistent=false;
        if(deny==4)caster.state|=EM_ACT_DIE;
        const int action=caster.action;const bool moving=caster.m_actorMove.active;
        CHECK(!RanLife::FrameHunterPartySupport(field,caster,clockTick));
        CHECK(caster.action==action && caster.m_actorMove.active==moving && !caster.combatStops && !caster.casts);
    }
    Reset();GLGaeaServer field;GLChar caster,member(20051,51);field.Add(caster);field.Add(member);Buff(caster);caster.spi=false;
    CHECK(!RanLife::FrameHunterPartySupport(field,caster,clockTick));
    CHECK(RanLife::TryHunterPartyBuff(field,caster,clockTick)); // Existing idle buffs remain available.
}
int main()
{
    TestRealtimeAttackingCasterOnly();TestNoCandidateNeverCancels();TestPollingAndPendingProof();TestNeverInterruptSkillsMovementOrOtherBuilds();
    printf("PASS actual realtime SPI support checks=%lu pointer-bytes=%u; native skill/resources/HP mocked; other party actors continue\n",checks,unsigned(sizeof(void*)));
    return 0;
}
