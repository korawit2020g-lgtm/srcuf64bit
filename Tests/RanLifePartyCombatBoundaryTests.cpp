// Reuse the existing native-boundary fixture; execute only the new combat
// integration cases below, with the actual support adapter and Hunt scheduler.
#define main ExistingPartyBuffFixtureMain
#include "RanLifePartyBuffFieldTests.cpp"
#undef main
#include "../Lib_Client/G-Logic/RanLife/RanLifePopulation.h"
#include "PartyAttackBoundaryUnderTest.inc"

struct SupportCombatPort:RanLife::HuntPort
{
    GLGaeaServer& field;GLChar& caster;unsigned cancels,offenseAttempts;
    bool offenseAccepted,genericBusy;int freshFault;
    SupportCombatPort(GLGaeaServer& f,GLChar& actor):field(f),caster(actor),cancels(0),offenseAttempts(0),offenseAccepted(false),genericBusy(false),freshFault(0){}
    virtual bool ReadActor(const RanLife::Key& key,RanLife::UInt32 gaea,RanLife::HuntActor& view)
    {
        if(key.id!=caster.m_dwCharID || gaea!=caster.m_dwGaeaID)return false;
        view.map=27;view.position=RanLife::Point();view.healthPercent=caster.maxHP?caster.hp*100U/caster.maxHP:0;
        view.allowed=true;view.alive=caster.hp>0;
        view.pathActive=caster.m_actorMove.active;
        view.supporting=RanLife::IsHunterPartyBuffCast(field,caster,caster.lastRequest.skill_id,
            caster.lastRequest.wTARGET_NUM,caster.lastRequest.sTARGET_IDS) ||
            RanLife::HasHunterPartySupportPending(field,caster);
        view.busy=view.supporting || genericBusy;
        view.attacking=caster.action==GLAT_SKILL && !view.busy;
        if(view.busy)
        {
            if(freshFault==1)return false;
            if(freshFault==2){view.healthPercent=0;view.alive=false;}
            if(freshFault==3)view.map=28;
            if(freshFault==4)view.position=RanLife::Point(1000,0,0);
            if(freshFault==5)view.allowed=false;
        }
        return true;
    }
    virtual bool FindMob(const RanLife::Key&,RanLife::UInt32,RanLife::UInt32,const RanLife::Point&,RanLife::UInt32,RanLife::HuntMob& mob)
    {
        mob.key=RanLife::MobKey(7,1);mob.position=RanLife::Point(10,0,0);mob.hp=100;
        mob.alive=mob.eligible=mob.visible=mob.inRange=true;return true;
    }
    virtual bool ReadMob(const RanLife::Key& key,RanLife::UInt32 gaea,RanLife::UInt32 map,const RanLife::MobKey&,RanLife::HuntMob& mob)
    {return FindMob(key,gaea,map,RanLife::Point(),150,mob);}
    virtual bool Move(const RanLife::Key&,RanLife::UInt32,RanLife::UInt32,const RanLife::HuntMob&,bool){return false;}
    virtual bool Attack(const RanLife::Key&,RanLife::UInt32,RanLife::UInt32,const RanLife::MobKey&)
    {
        // This is the exact helper invoked by native BeginRanLifeAttack before
        // any offensive request. A support cast is not a successful mob hit.
        if(TryPartyBuffBeforeRanLifeAttack(caster,clockTick))return false;
        ++offenseAttempts;return offenseAccepted;
    }
    virtual bool Cancel(const RanLife::Key&,RanLife::UInt32)
    {++cancels;return caster.StopRanLifeCombat();}
};
static void TestAgedDenialAcceptsRealPartyHeal()
{
    Reset();GLGaeaServer field;GLChar caster,member(20051,51);field.Add(caster);field.Add(member);
    member.hp=20;GLSKILL& skill=Heal(caster);SupportCombatPort port(field,caster);RanLife::HuntPopulation population;
    CHECK(population.Start(port,caster.m_dwCharID,caster.m_dwGaeaID,150,clockTick));
    caster.ready=EMSKILL_NOTMP;population.Frame(port,clockTick,1);
    CHECK(!caster.casts && !population.Get(caster.m_dwCharID)->Swings() && !port.cancels);
    clockTick+=5000;caster.ready=EMSKILL_OK;population.Frame(port,clockTick,1);
    CHECK(caster.casts==1 && caster.resourceCharges==1 && caster.action==GLAT_SKILL);
    CHECK(!port.cancels && !population.Get(caster.m_dwCharID)->Swings());
    CHECK(population.Get(caster.m_dwCharID)->Target().Valid() && population.RunningCount()==1);
    CHECK(RanLife::IsHunterPartyBuffCast(field,caster,skill.m_sBASIC.sNATIVEID,
        caster.lastRequest.wTARGET_NUM,caster.lastRequest.sTARGET_IDS));
    clockTick+=250;population.Frame(port,clockTick,1);
    CHECK(caster.resourceCharges==1 && !port.cancels && !population.Get(caster.m_dwCharID)->Swings());
    SSKILLACT effect=HealProof(field,caster,member,skill.m_sBASIC.sNATIVEID);
    CHECK(RanLife::VerifyHunterPartyHealEffect(field,field.land,effect));member.hp=90;
    CHECK(!RanLife::VerifyHunterPartyHealEffect(field,field.land,effect));
    caster.action=GLAT_IDLE;port.offenseAccepted=true;clockTick+=250;population.Frame(port,clockTick,1);
    CHECK(population.Get(caster.m_dwCharID)->Swings()==1 && !port.cancels && caster.resourceCharges==1);
}
static void TestFreshReadFencesAndBusyTimeout()
{
    for(int fault=1;fault<=5;++fault)
    {
        Reset();GLGaeaServer field;GLChar caster,member(20051,51);field.Add(caster);field.Add(member);member.hp=20;Heal(caster);
        SupportCombatPort port(field,caster);RanLife::HuntPopulation population;
        CHECK(population.Start(port,caster.m_dwCharID,caster.m_dwGaeaID,150,clockTick));
        caster.ready=EMSKILL_NOTMP;population.Frame(port,clockTick,1);
        clockTick+=5000;caster.ready=EMSKILL_OK;port.freshFault=fault;population.Frame(port,clockTick,1);
        CHECK(caster.casts==1 && port.cancels==1 && caster.action==GLAT_IDLE);
        CHECK(!population.Get(caster.m_dwCharID)->Swings() && !population.Get(caster.m_dwCharID)->Target().Valid());
        CHECK(!RanLife::IsHunterPartyBuffCast(field,caster,caster.lastRequest.skill_id,
            caster.lastRequest.wTARGET_NUM,caster.lastRequest.sTARGET_IDS));
    }
    Reset();GLGaeaServer field;GLChar caster,member(20051,51);field.Add(caster);field.Add(member);member.hp=20;Heal(caster);
    SupportCombatPort port(field,caster);RanLife::HuntPopulation population;
    CHECK(population.Start(port,caster.m_dwCharID,caster.m_dwGaeaID,150,clockTick));
    population.Frame(port,clockTick,1);CHECK(caster.casts==1 && !port.cancels);
    clockTick+=9999;population.Frame(port,clockTick,1);CHECK(!port.cancels && population.RunningCount()==1);
    clockTick+=250;population.Frame(port,clockTick,1); // Existing 250ms hunt poll boundary.
    CHECK(port.cancels==1 && !population.RunningCount() && population.RecoveringCount()==1);
}
static void TestNoPreemptionOrFollow()
{
    for(int action=1;action<=3;++action)
    {
        Reset();GLGaeaServer field;GLChar caster,member(20051,51);field.Add(caster);field.Add(member);member.hp=20;Heal(caster);
        caster.action=action;CHECK(!TryPartyBuffBeforeRanLifeAttack(caster,clockTick));
        CHECK(!caster.casts && !caster.resourceCharges && !caster.moves && caster.action==action);
    }
    Reset();GLGaeaServer field;GLChar caster,member(20051,51);field.Add(caster);field.Add(member);member.hp=20;member.position.x=300;Heal(caster);
    CHECK(!TryPartyBuffBeforeRanLifeAttack(caster,clockTick) && !caster.moves && !caster.casts);
}
static void TestLowHealthAndIdlePendingOwnership()
{
    Reset();GLGaeaServer field;GLChar caster,member(20051,51);field.Add(caster);field.Add(member);member.hp=20;GLSKILL& skill=Heal(caster);
    SupportCombatPort port(field,caster);RanLife::HuntPopulation population;
    CHECK(population.Start(port,caster.m_dwCharID,caster.m_dwGaeaID,150,clockTick));
    caster.maxHP=10000;caster.hp=1;caster.action=GLAT_ATTACK;
    CHECK(RanLife::FrameHunterPartySupport(field,caster,clockTick));
    population.Frame(port,clockTick,1);
    CHECK(population.RunningCount()==1 && !port.cancels && !population.Get(caster.m_dwCharID)->Swings());
    caster.action=GLAT_IDLE;clockTick+=500;
    CHECK(RanLife::HasHunterPartySupportPending(field,caster) && RanLife::TryHunterPartySupport(field,caster,clockTick));
    population.Frame(port,clockTick,1);
    CHECK(population.RunningCount()==1 && !port.cancels && caster.resourceCharges==1);
    SSKILLACT heal=HealProof(field,caster,caster,skill.m_sBASIC.sNATIVEID);
    CHECK(RanLife::VerifyHunterPartyHealEffect(field,field.land,heal));caster.hp=80;
    SSKILLACT other=HealProof(field,caster,member,skill.m_sBASIC.sNATIVEID);
    CHECK(RanLife::VerifyHunterPartyHealEffect(field,field.land,other));member.hp=90;
    CHECK(!RanLife::HasHunterPartySupportPending(field,caster));
    clockTick+=250;population.Frame(port,clockTick,1);
    CHECK(!population.RunningCount() && port.cancels==1); // Low HP still prohibits every offensive path.
    // A generic busy shock has no support proof and never gains that pause.
    Reset();GLGaeaServer f;GLChar a,m(20051,51);f.Add(a);f.Add(m);SupportCombatPort shock(f,a);RanLife::HuntPopulation p;
    CHECK(p.Start(shock,a.m_dwCharID,a.m_dwGaeaID,150,clockTick));a.hp=20;shock.genericBusy=true;
    p.Frame(shock,clockTick,1);CHECK(!p.RunningCount() && shock.cancels==1);
    // Death cancels even with an otherwise accepted cast snapshot.
    Reset();GLGaeaServer deadField;GLChar deadCaster,deadMember(20051,51);deadField.Add(deadCaster);deadField.Add(deadMember);
    deadMember.hp=20;Heal(deadCaster);SupportCombatPort deadPort(deadField,deadCaster);RanLife::HuntPopulation deadPopulation;
    CHECK(deadPopulation.Start(deadPort,deadCaster.m_dwCharID,deadCaster.m_dwGaeaID,150,clockTick));
    CHECK(RanLife::FrameHunterPartySupport(deadField,deadCaster,clockTick));deadCaster.hp=0;
    deadPopulation.Frame(deadPort,clockTick,1);CHECK(!deadPopulation.RunningCount() && deadPort.cancels==1);
}
int main()
{
    TestAgedDenialAcceptsRealPartyHeal();TestFreshReadFencesAndBusyTimeout();TestNoPreemptionOrFollow();TestLowHealthAndIdlePendingOwnership();
    printf("PASS actual party combat boundary+support adapter+Population checks=%lu pointer-bytes=%u; native skill/HP ports mocked\n",checks,unsigned(sizeof(void*)));
    return 0;
}
