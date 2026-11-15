// Actual production support selector and effect proofs, with the existing
// controlled Field/resource/HP boundary. No game, server or database startup.
#define main ExistingPartyBuffFixtureMain
#include "RanLifePartyBuffFieldTests.cpp"
#undef main

static void NextSupportPoll(GLChar& actor)
{
    actor.action=GLAT_ATTACK;
    clockTick+=1000U;
}

static void DeliverHealThenDamage(GLGaeaServer& field,GLChar& caster,GLChar& member,DWORD health)
{
    CHECK(RanLife::IsHunterHealingSkill(GLSkillMan::GetInstance().GetData(caster.lastRequest.skill_id),8));
    SSKILLACT effect=HealProof(field,caster,member,caster.lastRequest.skill_id);
    CHECK(RanLife::VerifyHunterPartyHealEffect(field,field.land,effect));
    CHECK(!RanLife::VerifyHunterPartyHealEffect(field,field.land,effect));
    // Model a delivered native heal followed by ordinary incoming damage.
    // Keeping moderate demand present must not starve missing buffs forever.
    member.hp=health;
    CHECK(!RanLife::HasHunterPartySupportPending(field,caster));
}

static void DeliverBuff(GLGaeaServer& field,GLChar& caster)
{
    const SNATIVEID id=caster.lastRequest.skill_id;
    const SCHARSKILL* learned=caster.GETLEARNED_SKILL(id);
    CHECK(learned!=NULL);
    for(WORD i=0;i<caster.lastRequest.wTARGET_NUM;++i)
    {
        GLChar* target=field.GetChar(caster.lastRequest.sTARGET_IDS[i].GETID());
        CHECK(target!=NULL);
        SSKILLACTEX effect;effect.sID.dwID=caster.m_dwGaeaID;effect.sID_TAR.dwID=target->m_dwGaeaID;
        effect.idSKILL=id;effect.wSKILL_LVL=learned->wLevel;
        RanLife::CaptureHunterPartyBuffEffect(field,field.land,effect);
        CHECK(effect.bRanLifeSupportProof);
        CHECK(RanLife::VerifyHunterPartyBuffEffect(field,field.land,effect));
        target->buffs[id.dwID]=learned->wLevel;
        CHECK(!RanLife::VerifyHunterPartyBuffEffect(field,field.land,effect));
    }
    CHECK(!RanLife::HasHunterPartySupportPending(field,caster));
}

static void TestModerateHealingAllowsOwnAndPartyBuffs()
{
    Reset();GLGaeaServer field;GLChar caster,member(20051,51);field.Add(caster);field.Add(member);
    const SNATIVEID heal=Heal(caster).m_sBASIC.sNATIVEID;
    const SNATIVEID buff=Buff(caster).m_sBASIC.sNATIVEID;
    member.hp=60;caster.action=member.action=GLAT_ATTACK;
    CHECK(RanLife::FrameHunterPartySupport(field,caster,clockTick));
    CHECK(caster.lastRequest.skill_id==heal);
    DeliverHealThenDamage(field,caster,member,60);
    NextSupportPoll(caster);
    CHECK(RanLife::FrameHunterPartySupport(field,caster,clockTick));
    CHECK(caster.lastRequest.skill_id==buff);
    CHECK(caster.lastRequest.wTARGET_NUM==2);
    DeliverBuff(field,caster);
    CHECK(caster.buffs.count(buff.dwID)==1 && member.buffs.count(buff.dwID)==1);
    CHECK(member.action==GLAT_ATTACK && member.combatStops==0 && member.casts==0);
    NextSupportPoll(caster);
    CHECK(RanLife::FrameHunterPartySupport(field,caster,clockTick));
    CHECK(caster.lastRequest.skill_id==heal);
    DeliverHealThenDamage(field,caster,member,60);
    CHECK(caster.casts==3 && caster.resourceCharges==3 && caster.combatStops==3);
}

static void TestEmergencyOverridesDueBuffThenReleasesIt()
{
    Reset();GLGaeaServer field;GLChar caster,member(20051,51);field.Add(caster);field.Add(member);
    const SNATIVEID heal=Heal(caster).m_sBASIC.sNATIVEID;
    const SNATIVEID buff=Buff(caster).m_sBASIC.sNATIVEID;
    member.hp=60;caster.action=GLAT_ATTACK;
    CHECK(RanLife::FrameHunterPartySupport(field,caster,clockTick));
    CHECK(caster.lastRequest.skill_id==heal);DeliverHealThenDamage(field,caster,member,20);
    for(unsigned emergency=0;emergency<3;++emergency)
    {
        NextSupportPoll(caster);CHECK(RanLife::FrameHunterPartySupport(field,caster,clockTick));
        CHECK(caster.lastRequest.skill_id==heal);DeliverHealThenDamage(field,caster,member,20);
    }
    member.hp=60;NextSupportPoll(caster);
    CHECK(RanLife::FrameHunterPartySupport(field,caster,clockTick));
    CHECK(caster.lastRequest.skill_id==buff);DeliverBuff(field,caster);
}

static void TestDistinctBuffsAreReachedDuringContinuousModerateDamage()
{
    Reset();GLGaeaServer field;GLChar caster,member(20051,51);field.Add(caster);field.Add(member);
    const SNATIVEID heal=Heal(caster).m_sBASIC.sNATIVEID;
    const SNATIVEID high=Buff(caster,77).m_sBASIC.sNATIVEID;
    GLSKILL& lower=Buff(caster,78);lower.m_sLEARN.sLVL_STEP[0].dwLEVEL=80;
    member.hp=60;caster.action=GLAT_ATTACK;
    CHECK(RanLife::FrameHunterPartySupport(field,caster,clockTick));
    CHECK(caster.lastRequest.skill_id==heal);DeliverHealThenDamage(field,caster,member,60);
    NextSupportPoll(caster);CHECK(RanLife::FrameHunterPartySupport(field,caster,clockTick));
    CHECK(caster.lastRequest.skill_id==high);DeliverBuff(field,caster);
    NextSupportPoll(caster);CHECK(RanLife::FrameHunterPartySupport(field,caster,clockTick));
    CHECK(caster.lastRequest.skill_id==heal);DeliverHealThenDamage(field,caster,member,60);
    NextSupportPoll(caster);CHECK(RanLife::FrameHunterPartySupport(field,caster,clockTick));
    CHECK(caster.lastRequest.skill_id==lower.m_sBASIC.sNATIVEID);DeliverBuff(field,caster);
    CHECK(caster.buffs.size()==2 && member.buffs.size()==2);
}

static void TestSoloZoneBuffProofAndCancellation()
{
    Reset();GLGaeaServer field;GLChar caster;field.Add(caster);caster.party=PARTY_NULL;
    const SNATIVEID buff=Buff(caster).m_sBASIC.sNATIVEID;
    caster.action=GLAT_ATTACK;
    CHECK(RanLife::FrameHunterPartySupport(field,caster,clockTick));
    CHECK(caster.lastRequest.skill_id==buff && caster.lastRequest.wTARGET_NUM==1);
    CHECK(caster.lastRequest.sTARGET_IDS[0].GETID()==caster.m_dwGaeaID);
    CHECK(!caster.CanUseRanLifeSelfBuff(buff)); // This must use the strong group/zone proof.
    DeliverBuff(field,caster);
    caster.action=GLAT_IDLE;clockTick+=1000;
    CHECK(!RanLife::FrameHunterPartySupport(field,caster,clockTick));
    CHECK(caster.casts==1 && caster.resourceCharges==1);
    caster.buffs.clear();caster.action=GLAT_ATTACK;clockTick+=1000;
    CHECK(RanLife::FrameHunterPartySupport(field,caster,clockTick));
    SSKILLACTEX delayed;delayed.sID.dwID=caster.m_dwGaeaID;delayed.sID_TAR.dwID=caster.m_dwGaeaID;
    delayed.idSKILL=buff;delayed.wSKILL_LVL=2;
    RanLife::CaptureHunterPartyBuffEffect(field,field.land,delayed);
    CHECK(delayed.bRanLifeSupportProof);
    CHECK(caster.StopRanLifeCombat());
    CHECK(!RanLife::VerifyHunterPartyBuffEffect(field,field.land,delayed));
    CHECK(caster.buffs.empty());
}

static void TestMalformedPartyAndExistingBuffsRemainGates()
{
    Reset();GLGaeaServer field;GLChar caster;field.Add(caster);Buff(caster);caster.party=999;
    CHECK(!RanLife::FrameHunterPartySupport(field,caster,clockTick));CHECK(caster.casts==0);
    Reset();GLGaeaServer proper;GLChar own,member(20051,51);proper.Add(own);proper.Add(member);Buff(own);
    own.buffs[77]=4;own.action=GLAT_ATTACK;
    CHECK(RanLife::FrameHunterPartySupport(proper,own,clockTick));
    CHECK(own.lastRequest.wTARGET_NUM==2);
    CHECK(!RanLife::IsHunterPartyBuffTarget(proper,own,SNATIVEID(77),own));
    CHECK(RanLife::IsHunterPartyBuffTarget(proper,own,SNATIVEID(77),member));
    SSKILLACTEX effect;effect.sID.dwID=own.m_dwGaeaID;effect.sID_TAR.dwID=member.m_dwGaeaID;
    effect.idSKILL=SNATIVEID(77);effect.wSKILL_LVL=2;
    RanLife::CaptureHunterPartyBuffEffect(proper,proper.land,effect);
    CHECK(RanLife::VerifyHunterPartyBuffEffect(proper,proper.land,effect));member.buffs[77]=2;
    CHECK(own.buffs[77]==4 && !RanLife::HasHunterPartySupportPending(proper,own));
}

static void TestRealtimeYieldsOnlyNoncriticalWorkToDueRefill()
{
    Reset();GLGaeaServer field;GLChar caster,member(20051,51);field.Add(caster);field.Add(member);
    const SNATIVEID heal=Heal(caster).m_sBASIC.sNATIVEID;
    const SNATIVEID buff=Buff(caster).m_sBASIC.sNATIVEID;
    caster.refillDue=true;member.hp=60;caster.action=GLAT_IDLE;
    CHECK(!RanLife::HasHunterEmergencyHealReady(field,caster));
    CHECK(!RanLife::FrameHunterPartySupport(field,caster,clockTick));
    CHECK(caster.casts==0 && caster.resourceCharges==0 && caster.combatStops==0);
    // The real supply service clears due while its bounded visit/retry clock
    // owns this work. Even an unavailable offer must not block healing forever.
    caster.refillDue=false;clockTick+=1000;
    CHECK(RanLife::FrameHunterPartySupport(field,caster,clockTick));
    CHECK(caster.lastRequest.skill_id==heal);
    caster.refillDue=true;caster.action=GLAT_IDLE;clockTick+=1000;
    CHECK(RanLife::FrameHunterPartySupport(field,caster,clockTick));
    CHECK(caster.casts==1 && caster.resourceCharges==1); // Accepted pending heal still owns the caster.
    DeliverHealThenDamage(field,caster,member,60);
    clockTick+=1000;
    CHECK(!RanLife::FrameHunterPartySupport(field,caster,clockTick)); // Missing noncritical buff yields too.
    CHECK(caster.casts==1 && caster.resourceCharges==1);
    caster.refillDue=false;clockTick+=1000;
    CHECK(RanLife::FrameHunterPartySupport(field,caster,clockTick));
    CHECK(caster.lastRequest.skill_id==buff);DeliverBuff(field,caster);
    Reset();GLGaeaServer danger;GLChar urgent,injured(20051,51);danger.Add(urgent);danger.Add(injured);
    const SNATIVEID emergencyHeal=Heal(urgent).m_sBASIC.sNATIVEID;Buff(urgent);
    urgent.refillDue=true;urgent.action=GLAT_IDLE;injured.hp=20;
    CHECK(RanLife::HasHunterEmergencyHealReady(danger,urgent));
    CHECK(RanLife::FrameHunterPartySupport(danger,urgent,clockTick));
    CHECK(urgent.lastRequest.skill_id==emergencyHeal && urgent.casts==1 && urgent.resourceCharges==1);
    CHECK(injured.combatStops==0); // Shopping cannot outrank a ready urgent heal.
}

#ifdef SUPPORT_TEST_REJECT_CAST
static void TestRejectedBuffGivesHealingAnotherOpportunity()
{
    Reset();GLGaeaServer field;GLChar caster,member(20051,51);field.Add(caster);field.Add(member);
    const SNATIVEID heal=Heal(caster).m_sBASIC.sNATIVEID;Buff(caster);member.hp=60;caster.action=GLAT_ATTACK;
    CHECK(RanLife::FrameHunterPartySupport(field,caster,clockTick));
    DeliverHealThenDamage(field,caster,member,60);NextSupportPoll(caster);caster.rejectCast=true;
    CHECK(!RanLife::FrameHunterPartySupport(field,caster,clockTick));
    CHECK(caster.casts==1 && caster.resourceCharges==1);
    caster.rejectCast=false;NextSupportPoll(caster);
    CHECK(RanLife::FrameHunterPartySupport(field,caster,clockTick));
    CHECK(caster.lastRequest.skill_id==heal && caster.casts==2 && caster.resourceCharges==2);
}
#endif

int main()
{
    TestModerateHealingAllowsOwnAndPartyBuffs();TestEmergencyOverridesDueBuffThenReleasesIt();
    TestDistinctBuffsAreReachedDuringContinuousModerateDamage();TestSoloZoneBuffProofAndCancellation();
    TestMalformedPartyAndExistingBuffsRemainGates();
    TestRealtimeYieldsOnlyNoncriticalWorkToDueRefill();
#ifdef SUPPORT_TEST_REJECT_CAST
    TestRejectedBuffGivesHealingAnotherOpportunity();
#endif
    printf("PASS actual support balance/self-zone/cancellation: %lu checks pointer-bytes=%u; native skill/resource/HP/Field ports mocked\n",checks,unsigned(sizeof(void*)));
    return 0;
}
