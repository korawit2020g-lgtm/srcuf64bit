// Actual progression adapter, fake canonical level/card/skill boundaries.
#include <map>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../Lib_Client/G-Logic/RanLife/RanLifeHunterProgression.h"
typedef unsigned long DWORD;
typedef unsigned short WORD;
typedef unsigned char BYTE;
typedef int BOOL;
const int GLAT_IDLE=0,GLAT_SKILL=1,ITEM_QITEM=9,QUESTION_JUMP_LEVEL=8;
const int GLAT_ATTACK=2;
const DWORD EM_REQ_LOGOUT=2;
const int EMSKILL_LEARN_OK=0;
#include "HunterNativeDimensions.inc"
namespace SKILL{const WORD MAX_LEVEL=NATIVE_SKILL_MAX_LEVEL;}
namespace GLCONST_CHAR{WORD wMAX_LEVEL=135,wMAX_EXTREME_LEVEL=100;}
static DWORD nowTick=1000,testEpoch=0;
static DWORD GetTickCount(){return nowTick;}
struct SNATIVEID
{
    DWORD dwID;
    explicit SNATIVEID(DWORD id=0):dwID(id){}
};
struct SITEMCUSTOM{SNATIVEID sNativeID;};
struct SINVENITEM{SITEMCUSTOM sItemCustom;WORD wPosX,wPosY;SINVENITEM():wPosX(0),wPosY(0){}};
struct GLInventory
{
    typedef std::map<DWORD,SINVENITEM*> CELL_MAP;
    typedef CELL_MAP::iterator CELL_MAP_ITER;
    CELL_MAP cells;
    CELL_MAP* GetItemList(){return &cells;}
};
struct SITEM
{
    struct Basic{int emItemType;Basic():emItemType(ITEM_QITEM){}}sBasicOp;
    struct Drug{bool bInstance;Drug():bInstance(true){}}sDrugOp;
    struct Question{int emType;WORD wParam1;Question():emType(QUESTION_JUMP_LEVEL),wParam1(135){}}sQuestionItem;
};
struct GLItemMan
{
    std::map<DWORD,SITEM> items;
    static GLItemMan& GetInstance(){static GLItemMan v;return v;}
    SITEM* GetItem(SNATIVEID id){std::map<DWORD,SITEM>::iterator i=items.find(id.dwID);return i==items.end()?NULL:&i->second;}
};
struct GLSKILL
{
    struct Basic{SNATIVEID sNATIVEID;DWORD dwMAXLEVEL;Basic():dwMAXLEVEL(1){}}m_sBASIC;
    struct Learn
    {
        struct Step{DWORD dwLEVEL,dwSKP,requiredPow;Step():dwLEVEL(1),dwSKP(20),requiredPow(0){}}sLVL_STEP[SKILL::MAX_LEVEL];
        DWORD dwCLASS;Learn():dwCLASS(1){}
    }m_sLEARN;
    DWORD prerequisite;bool blocked,requiresGear,branchAllowed;
    GLSKILL():prerequisite(0),blocked(false),requiresGear(false),branchAllowed(true){}
};
typedef GLSKILL* PGLSKILL;
struct SCHARSKILL{WORD wLevel;SCHARSKILL(WORD level=0):wLevel(level){}};
struct GLSkillMan
{
    enum{MAX_CLASSSKILL=NATIVE_MAX_CLASSSKILL};
    std::map<DWORD,GLSKILL> table;DWORD scans;
    GLSkillMan():scans(0){}
    static GLSkillMan& GetInstance(){static GLSkillMan v;return v;}
    PGLSKILL GetData(WORD group,WORD index)
    {++scans;std::map<DWORD,GLSKILL>::iterator i=table.find(DWORD(group)*MAX_CLASSSKILL+index);return i==table.end()?NULL:&i->second;}
    PGLSKILL ByID(SNATIVEID id)
    {for(std::map<DWORD,GLSKILL>::iterator i=table.begin();i!=table.end();++i)
        if(i->second.m_sBASIC.sNATIVEID.dwID==id.dwID)return &i->second;return NULL;}
};
struct NET_MSG_GENERIC{int type;explicit NET_MSG_GENERIC(int value=0):type(value){}};
namespace GLMSG
{
    struct SNETPC_REQ_LEVELUP{NET_MSG_GENERIC nmg;SNETPC_REQ_LEVELUP():nmg(1){}};
    struct SNETPC_REQ_SKILLUP{NET_MSG_GENERIC nmg;SNATIVEID skill_id;SNETPC_REQ_SKILLUP():nmg(2){}};
    struct SNET_INVEN_QITEM{WORD wPosX,wPosY;};
}
struct FakeStats
{
    WORD wPow,wStr,wSpi,wDex,wInt,wSta;
    explicit FakeStats(WORD value=0):wPow(value),wStr(value),wSpi(value),wDex(value),wInt(value),wSta(value){}
};
struct GLChar
{
    DWORD user,m_dwCharID,m_dwGaeaID,m_dwClientID,m_dwSkillPoint,m_emClass,state;
    WORD m_wLevel,m_wStatsPoint;int m_CHARINDEX;
    bool persistent,held,levelReject,skillReject,desired,statReject,gear,repairAllowed;
    int action,levelCalls,skillCalls,autoLearnCalls,statCalls,combatStops,repairAttempts,repairs;
    char lease[37];
    DWORD maximumObservedPoints;
    struct Market{bool open;Market():open(false){}bool IsOpen(){return open;}}m_sPMarket;
    struct Move{bool active;Move():active(false){}bool PathIsActive(){return active;}}m_actorMove;
    struct Exp{__int64 lnNow;Exp():lnNow(0){}}m_sExperience;
    FakeStats m_sSUMSTATS,m_sStats;
    GLInventory m_cInventory;
    std::map<DWORD,SCHARSKILL> learned;
    explicit GLChar(DWORD id=20050):user(id),m_dwCharID(id),m_dwGaeaID(id),m_dwClientID(id),
        m_dwSkillPoint(10),m_emClass(1),state(0),m_wLevel(1),m_wStatsPoint(0),m_CHARINDEX(0),
        persistent(true),held(false),levelReject(false),skillReject(false),desired(true),statReject(false),gear(false),repairAllowed(true),
        action(GLAT_IDLE),levelCalls(0),skillCalls(0),autoLearnCalls(0),statCalls(0),combatStops(0),repairAttempts(0),repairs(0),maximumObservedPoints(0),m_sSUMSTATS(1)
    {_snprintf_s(lease,sizeof(lease),_TRUNCATE,"%08lx-1234-1234-1234-123456789012",testEpoch);}
    DWORD GetRanLifeUserNum()const{return user;}
    bool IsRanLifePersistent()const{return persistent;}
    const char* GetRanLifeLeaseToken()const{return lease;}
    bool VALID_HOLD_ITEM()const{return held;}
    bool IsSTATE(DWORD flag)const{return (state&flag)!=0;}
    bool IsACTION(int flag)const{return action==flag;}
    void StopRanLifeCombat(){++combatStops;action=GLAT_IDLE;m_actorMove.active=false;}
    __int64 GET_LEVELUP_EXP()const{return 1000+m_wLevel;}
    SCHARSKILL* GETLEARNED_SKILL(SNATIVEID id)
    {std::map<DWORD,SCHARSKILL>::iterator i=learned.find(id.dwID);return i==learned.end()?NULL:&i->second;}
    int CHECKLEARNABLE_SKILL(SNATIVEID id)
    {
        GLSKILL* skill=GLSkillMan::GetInstance().ByID(id);
        SCHARSKILL* own=GETLEARNED_SKILL(id);WORD next=own?WORD(own->wLevel+1):0;
        if(m_dwSkillPoint>maximumObservedPoints)maximumObservedPoints=m_dwSkillPoint;
        return !skill || skill->blocked || !(m_emClass&skill->m_sLEARN.dwCLASS) ||
            next>=skill->m_sBASIC.dwMAXLEVEL || next>=SKILL::MAX_LEVEL ||
            skill->m_sLEARN.sLVL_STEP[next].dwLEVEL>m_wLevel ||
            m_sSUMSTATS.wPow<skill->m_sLEARN.sLVL_STEP[next].requiredPow || (skill->requiresGear && !gear) ||
            m_dwSkillPoint<skill->m_sLEARN.sLVL_STEP[next].dwSKP ||
            (skill->prerequisite && !GETLEARNED_SKILL(SNATIVEID(skill->prerequisite))) ? 1:EMSKILL_LEARN_OK;
    }
    bool TryRanLifeAutoLearnSkill(SNATIVEID id)
    {
        ++autoLearnCalls;
        if(skillReject || CHECKLEARNABLE_SKILL(id)!=EMSKILL_LEARN_OK)return false;
        m_dwSkillPoint-=GLSkillMan::GetInstance().ByID(id)->m_sLEARN.sLVL_STEP[0].dwSKP;
        learned[id.dwID]=SCHARSKILL(0);return true;
    }
    void MsgProcess(NET_MSG_GENERIC* message)
    {
        if(message->type==1)
        {
            ++levelCalls;
            const WORD maximum=(m_CHARINDEX==GLCI_EXTREME_M || m_CHARINDEX==GLCI_EXTREME_W)?
                GLCONST_CHAR::wMAX_EXTREME_LEVEL:GLCONST_CHAR::wMAX_LEVEL;
            if(!levelReject && m_wLevel<maximum && m_sExperience.lnNow>=GET_LEVELUP_EXP())
            {++m_wLevel;m_wStatsPoint=WORD(m_wStatsPoint+3);m_dwSkillPoint+=3;m_sExperience.lnNow=0;}
        }
        else if(message->type==2)
        {
            ++skillCalls;SNATIVEID id=((GLMSG::SNETPC_REQ_SKILLUP*)message)->skill_id;
            SCHARSKILL* own=GETLEARNED_SKILL(id);
            if(!skillReject && own && CHECKLEARNABLE_SKILL(id)==EMSKILL_LEARN_OK)
            {++own->wLevel;m_dwSkillPoint-=GLSkillMan::GetInstance().ByID(id)->m_sLEARN.sLVL_STEP[own->wLevel].dwSKP;}
        }
    }
};
struct GLGaeaServer
{
    GLChar* actor;bool wrongBinding;int stopCalls,cardCalls;
    explicit GLGaeaServer(GLChar& value):actor(&value),wrongBinding(false),stopCalls(0),cardCalls(0){}
    GLChar* GetCharID(DWORD id){return !wrongBinding && id==actor->m_dwCharID?actor:NULL;}
    bool IsRanLifeHuntEnabled(DWORD user){return actor->user==user && actor->desired;}
    void StopRanLifeHunt(DWORD){++stopCalls;}
    void ReqInvenQItem(DWORD,DWORD,GLMSG::SNET_INVEN_QITEM*)
    {
        ++cardCalls;
        SITEM& card=GLItemMan::GetInstance().items.begin()->second;
        WORD maximum=(actor->m_CHARINDEX==GLCI_EXTREME_M || actor->m_CHARINDEX==GLCI_EXTREME_W)?
            GLCONST_CHAR::wMAX_EXTREME_LEVEL:GLCONST_CHAR::wMAX_LEVEL;
        WORD target=card.sQuestionItem.wParam1;
        if(!target || target>maximum)target=maximum;
        while(actor->m_wLevel<target)
        {actor->m_sExperience.lnNow=actor->GET_LEVELUP_EXP();GLMSG::SNETPC_REQ_LEVELUP msg;actor->MsgProcess((NET_MSG_GENERIC*)&msg);if(actor->levelReject)break;}
    }
};
static bool TryAllocateStats(GLChar& actor)
{
    ++actor.statCalls;
    if(!actor.m_wStatsPoint || actor.statReject)return false;
    --actor.m_wStatsPoint;++actor.m_sStats.wPow;++actor.m_sSUMSTATS.wPow;return true;
}
static DWORD AccountedStats(const GLChar& actor)
{
    return DWORD(actor.m_sStats.wPow)+actor.m_sStats.wStr+actor.m_sStats.wSpi+
        actor.m_sStats.wDex+actor.m_sStats.wInt+actor.m_sStats.wSta+actor.m_wStatsPoint;
}
namespace RanLife
{
    static bool HunterSkillBranchAllowed(const GLChar&,const GLSKILL* skill){return skill && skill->branchAllowed;}
    static bool TryAllocateHunterBuildStat(GLChar& actor,bool){return TryAllocateStats(actor);}
    // Fake only the native repair boundary; the extracted production adapter
    // owns opt-in settings, exact actor checks, idle timing and interruption.
    static bool TryRepairHunterLevelStats(GLChar& actor)
    {
        ++actor.repairAttempts;
        if(!actor.repairAllowed || !actor.m_wLevel)return false;
        const DWORD floor=3U+(DWORD(actor.m_wLevel)-1U)*3U,total=AccountedStats(actor);
        if(total>=floor)return false;
        const DWORD missing=floor-total;
        if(missing>65535U-actor.m_wStatsPoint)return false;
        actor.m_wStatsPoint=WORD(actor.m_wStatsPoint+missing);++actor.repairs;return true;
    }
}
#include "RanLifeHunterProgressionUnderTest.inc"
static HunterProgressionSettings testSettings;
const HunterProgressionSettings& GetHunterProgressionSettings(){return testSettings;}
static unsigned long checks=0;
#define CHECK(value) do{++checks;if(!(value)){printf("FAIL line %d: %s\n",__LINE__,#value);exit(1);}}while(0)
static void Setup()
{++testEpoch;nowTick=1000;testSettings=HunterProgressionSettings();GLSkillMan::GetInstance().table.clear();GLSkillMan::GetInstance().scans=0;GLItemMan::GetInstance().items.clear();}
static GLSKILL& Skill(DWORD index,DWORD max=1,DWORD prerequisite=0)
{
    GLSKILL& skill=GLSkillMan::GetInstance().table[index];skill=GLSKILL();
    skill.m_sBASIC.sNATIVEID=SNATIVEID(index+1);skill.m_sBASIC.dwMAXLEVEL=max;skill.prerequisite=prerequisite;
    return skill;
}
static void TestLevelsAndCards()
{
    Setup();GLChar actor(20050);GLGaeaServer field(actor);testSettings.maxSkills=false;
    CHECK(MaintainHunterProgression(field,actor));CHECK(actor.m_wLevel==5 && actor.levelCalls==4);
    CHECK(actor.m_wStatsPoint==12 && actor.m_dwSkillPoint==22);
    actor.m_wLevel=134;actor.levelCalls=0;CHECK(MaintainHunterProgression(field,actor));
    CHECK(actor.m_wLevel==135 && actor.levelCalls==1);CHECK(!MaintainHunterProgression(field,actor));
    GLChar extreme(20051);GLGaeaServer extremeField(extreme);extreme.m_CHARINDEX=GLCI_EXTREME_M;extreme.m_wLevel=99;
    CHECK(MaintainHunterProgression(extremeField,extreme));CHECK(extreme.m_wLevel==100 && extreme.levelCalls==1);
    GLChar rejected(20052);GLGaeaServer rejectField(rejected);rejected.levelReject=true;
    CHECK(!MaintainHunterProgression(rejectField,rejected));CHECK(rejected.levelCalls==1 && rejected.m_wLevel==1);
    GLChar cardActor(20053);GLGaeaServer cardField(cardActor);SINVENITEM inventory;inventory.sItemCustom.sNativeID=SNATIVEID(1);
    cardActor.m_cInventory.cells[0]=&inventory;GLItemMan::GetInstance().items[1]=SITEM();
    CHECK(MaintainHunterProgression(cardField,cardActor));CHECK(cardField.cardCalls==1 && cardActor.m_wLevel==135);
    GLChar overshoot(20054);GLGaeaServer overshootField(overshoot);overshoot.m_cInventory.cells[0]=&inventory;
    testSettings.target=90;CHECK(MaintainHunterProgression(overshootField,overshoot));
    CHECK(overshootField.cardCalls==0 && overshoot.m_wLevel==5);
}
static void TestDeniedIdentities()
{
    Setup();
    const DWORD ids[]={1,19999,20000,20024,20025,20049,20500};
    for(unsigned i=0;i<sizeof(ids)/sizeof(ids[0]);++i)
    {GLChar actor(ids[i]);GLGaeaServer field(actor);CHECK(!MaintainHunterProgression(field,actor));CHECK(actor.levelCalls==0 && field.stopCalls==0);}
    GLChar human(20060);GLGaeaServer humanField(human);human.persistent=false;
    CHECK(!MaintainHunterProgression(humanField,human));human.persistent=true;human.user=20061;
    CHECK(!MaintainHunterProgression(humanField,human));human.user=20060;humanField.wrongBinding=true;
    CHECK(!MaintainHunterProgression(humanField,human));humanField.wrongBinding=false;human.desired=false;
    CHECK(!MaintainHunterProgression(humanField,human));human.desired=true;human.held=true;
    CHECK(!MaintainHunterProgression(humanField,human));human.held=false;human.m_sPMarket.open=true;
    CHECK(!MaintainHunterProgression(humanField,human));human.m_sPMarket.open=false;human.state=EM_REQ_LOGOUT;
    CHECK(!MaintainHunterProgression(humanField,human));CHECK(human.levelCalls==0 && humanField.stopCalls==0);
}
static void TestSkillBudgetAndPoints()
{
    Setup();GLChar actor(20070);GLGaeaServer field(actor);actor.m_wLevel=135;
    Skill(0,SKILL::MAX_LEVEL);CHECK(MaintainHunterProgression(field,actor));
    CHECK(actor.autoLearnCalls==1 && actor.skillCalls==7 && actor.learned[1].wLevel==7);
    CHECK(actor.m_dwSkillPoint==10 && actor.maximumObservedPoints==20);
    CHECK(field.stopCalls==1 && actor.combatStops==1);
    CHECK(MaintainHunterProgression(field,actor));CHECK(actor.learned[1].wLevel==8 && actor.skillCalls==8);
    CHECK(actor.m_dwSkillPoint==10 && field.stopCalls==2);
    for(int attempts=0;attempts<100;++attempts){nowTick+=10;MaintainHunterProgression(field,actor);}
    CHECK(!MaintainHunterProgression(field,actor));CHECK(actor.skillCalls==8 && actor.m_dwSkillPoint==10);
}
static DWORD Granted(const GLChar& actor)
{DWORD total=0;for(std::map<DWORD,SCHARSKILL>::const_iterator i=actor.learned.begin();i!=actor.learned.end();++i)total+=1U+i->second.wLevel;return total;}
static bool Slice(GLGaeaServer& field,GLChar& actor)
{
    const DWORD scans=GLSkillMan::GetInstance().scans,granted=Granted(actor),points=actor.m_dwSkillPoint;
    const bool changed=MaintainHunterProgression(field,actor);
    CHECK(GLSkillMan::GetInstance().scans-scans<=256);
    CHECK(Granted(actor)-granted<=8);
    CHECK(actor.m_dwSkillPoint==points);
    nowTick+=10;return changed;
}
static DWORD Drain(GLGaeaServer& field,GLChar& actor)
{
    DWORD lastScanTick=nowTick;
    for(int frames=0;frames<200;++frames)
    {
        const DWORD before=GLSkillMan::GetInstance().scans,tick=nowTick;
        Slice(field,actor);
        if(GLSkillMan::GetInstance().scans==before)return lastScanTick;
        lastScanTick=tick;
    }
    CHECK(false);return 0;
}
static void TestPrerequisiteAndScanPasses()
{
    Setup();GLChar actor(20080);GLGaeaServer field(actor);actor.m_wLevel=135;
    const DWORD total=EMSKILLCLASS_NSIZE*GLSkillMan::MAX_CLASSSKILL;
    Skill(1,1,total-1);Skill(total-2,1,total);Skill(total-1,1);
    Drain(field,actor);
    CHECK(actor.learned.size()==3 && actor.GETLEARNED_SKILL(SNATIVEID(2)));
    CHECK(actor.GETLEARNED_SKILL(SNATIVEID(total-1)) && actor.GETLEARNED_SKILL(SNATIVEID(total)));
    CHECK(actor.m_dwSkillPoint==10 && field.stopCalls==3 && actor.combatStops==3);
    Setup();GLChar circular(20081);GLGaeaServer circularField(circular);circular.m_wLevel=135;
    Skill(1,1,3);Skill(2,1,2);Drain(circularField,circular);
    CHECK(!Slice(circularField,circular));CHECK(circular.learned.empty() && circular.m_dwSkillPoint==10);
    CHECK(circularField.stopCalls==0 && circular.combatStops==0);
    Setup();GLChar stats(20082);GLGaeaServer statsField(stats);stats.m_wLevel=135;stats.m_wStatsPoint=20;Skill(0,1);
    CHECK(MaintainHunterProgression(statsField,stats));CHECK(stats.statCalls==8 && stats.m_wStatsPoint==12);
    CHECK(stats.learned.empty() && stats.m_sStats.wPow==8 && stats.m_sSUMSTATS.wPow==9);
    CHECK(statsField.stopCalls==1 && stats.combatStops==1);
    CHECK(MaintainHunterProgression(statsField,stats));CHECK(stats.statCalls==16 && stats.m_wStatsPoint==4);
}
static void TestBusyAndNoOpDoNotCancel()
{
    Setup();GLChar actor(20090);GLGaeaServer field(actor);actor.m_wLevel=135;actor.m_wStatsPoint=20;Skill(0,1);
    const int actions[]={GLAT_ATTACK,GLAT_SKILL,GLAT_IDLE};
    for(unsigned i=0;i<sizeof(actions)/sizeof(actions[0]);++i)
    {
        actor.action=actions[i];actor.m_actorMove.active=i==2;
        CHECK(!Slice(field,actor));CHECK(field.stopCalls==0 && actor.combatStops==0);
        CHECK(GLSkillMan::GetInstance().scans==0 && actor.statCalls==0 && actor.m_wStatsPoint==20);
    }
    Setup();GLChar empty(20091);GLGaeaServer emptyField(empty);empty.m_wLevel=135;
    CHECK(!Slice(emptyField,empty));CHECK(GLSkillMan::GetInstance().scans==256);
    Drain(emptyField,empty);CHECK(emptyField.stopCalls==0 && empty.combatStops==0);
    Setup();GLChar blocked(20092);GLGaeaServer blockedField(blocked);blocked.m_wLevel=135;
    GLSKILL& skill=Skill(0,1);skill.blocked=true;skill.m_sLEARN.sLVL_STEP[0].dwSKP=999;
    Drain(blockedField,blocked);CHECK(blocked.learned.empty() && blocked.maximumObservedPoints==999);
    CHECK(blockedField.stopCalls==0 && blocked.combatStops==0 && blocked.m_dwSkillPoint==10);
    Setup();GLChar rejected(20093);GLGaeaServer rejectedField(rejected);rejected.m_wLevel=135;rejected.skillReject=true;Skill(0,1);
    Drain(rejectedField,rejected);CHECK(rejected.learned.empty() && rejected.m_dwSkillPoint==10);
    CHECK(rejected.autoLearnCalls==1 && rejectedField.stopCalls==1); // One native-learnable attempt, then quiet.
}
static void TestLateSkillSurvivesTemporaryBuffs()
{
    Setup();GLChar actor(20100);GLGaeaServer field(actor);actor.m_wLevel=135;
    const DWORD last=EMSKILLCLASS_NSIZE*GLSkillMan::MAX_CLASSSKILL-1;
    GLSKILL& skill=Skill(last,1);skill.m_sLEARN.sLVL_STEP[0].dwLEVEL=127;skill.m_sLEARN.sLVL_STEP[0].requiredPow=325;
    const DWORD base=HunterStatsFingerprint(actor);unsigned idleSlices=0;
    for(unsigned frame=0;frame<40 && actor.learned.empty();++frame)
    {
        actor.m_sSUMSTATS.wPow=WORD(330+frame%10);actor.m_sSUMSTATS.wDex=WORD(20+frame);
        CHECK(HunterStatsFingerprint(actor)==base);
        if(!Slice(field,actor))++idleSlices;
    }
    CHECK(actor.GETLEARNED_SKILL(SNATIVEID(last+1)) && idleSlices>=18);
    CHECK(field.stopCalls==1 && actor.combatStops==1 && actor.m_dwSkillPoint==10);
    actor.m_sStats.wDex=1;CHECK(HunterStatsFingerprint(actor)!=base);actor.m_sStats.wDex=0;
    actor.m_wStatsPoint=1;CHECK(HunterStatsFingerprint(actor)!=base);
}
static void TestCompletedRetryAndLease()
{
    Setup();GLChar actor(20110);GLGaeaServer field(actor);actor.m_wLevel=135;
    GLSKILL& skill=Skill(0,1);skill.requiresGear=true;
    const DWORD completed=Drain(field,actor);CHECK(actor.learned.empty() && field.stopCalls==0);
    actor.gear=true;const DWORD scans=GLSkillMan::GetInstance().scans;
    nowTick=completed+29999;CHECK(!Slice(field,actor));CHECK(GLSkillMan::GetInstance().scans==scans && actor.learned.empty());
    nowTick=completed+30000;CHECK(Slice(field,actor));CHECK(actor.GETLEARNED_SKILL(SNATIVEID(1)) && field.stopCalls==1);
    Setup();GLChar stats(20111);GLGaeaServer statsField(stats);stats.m_wLevel=135;
    GLSKILL& statSkill=Skill(0,1);statSkill.m_sLEARN.sLVL_STEP[0].requiredPow=100;
    const DWORD statComplete=Drain(statsField,stats);stats.m_sSUMSTATS.wPow=100;
    nowTick=statComplete+29999;CHECK(!Slice(statsField,stats));CHECK(stats.learned.empty());
    nowTick=statComplete+30000;CHECK(Slice(statsField,stats));CHECK(stats.GETLEARNED_SKILL(SNATIVEID(1)));
    Setup();GLChar lease(20112);GLGaeaServer leaseField(lease);lease.m_wLevel=135;GLSKILL& leaseSkill=Skill(0,1);leaseSkill.blocked=true;
    Drain(leaseField,lease);leaseSkill.blocked=false;lease.lease[0]=lease.lease[0]=='9'?'8':'9';
    CHECK(Slice(leaseField,lease));CHECK(lease.GETLEARNED_SKILL(SNATIVEID(1)) && lease.m_dwSkillPoint==10);
    Setup();GLChar invalid(20113);GLGaeaServer invalidField(invalid);invalid.lease[0]=0;
    CHECK(!MaintainHunterProgression(invalidField,invalid) && invalid.levelCalls==0 && invalidField.stopCalls==0);
    Setup();GLChar freePoints(20114);GLGaeaServer freeField(freePoints);freePoints.m_wLevel=135;GLSKILL& freeSkill=Skill(0,1);freeSkill.blocked=true;
    Drain(freeField,freePoints);freeSkill.blocked=false;freePoints.m_wStatsPoint=1;freePoints.statReject=true;
    CHECK(Slice(freeField,freePoints));CHECK(freePoints.GETLEARNED_SKILL(SNATIVEID(1)) && freePoints.m_wStatsPoint==1);
}
static void TestOptionalLevelStatRepair()
{
    Setup();CHECK(!testSettings.repairLevelStats);
    GLChar actor(20120);GLGaeaServer field(actor);actor.m_wLevel=135;
    actor.m_sStats.wPow=3;actor.m_sSUMSTATS.wPow=48;actor.statReject=true;
    const DWORD last=EMSKILLCLASS_NSIZE*GLSkillMan::MAX_CLASSSKILL-1;
    const SNATIVEID high(last+1);
    GLSKILL& skill=Skill(last,1);skill.m_sLEARN.sLVL_STEP[0].dwLEVEL=127;
    skill.m_sLEARN.sLVL_STEP[0].requiredPow=335;skill.m_sLEARN.sLVL_STEP[0].dwSKP=10;
    const DWORD completed=Drain(field,actor);
    CHECK(actor.repairAttempts==0 && actor.repairs==0 && AccountedStats(actor)==3);
    CHECK(actor.learned.empty() && field.stopCalls==0 && actor.combatStops==0);
    testSettings.repairLevelStats=true;nowTick=completed+1;
    const int statCalls=actor.statCalls;
    CHECK(MaintainHunterProgression(field,actor));
    CHECK(actor.repairs==1 && actor.m_wStatsPoint==402 && AccountedStats(actor)==405);
    CHECK(actor.m_sStats.wPow==3 && actor.m_sSUMSTATS.wPow==48);
    CHECK(field.stopCalls==1 && actor.combatStops==1 && actor.statCalls==statCalls);
    CHECK(actor.CHECKLEARNABLE_SKILL(high)!=EMSKILL_LEARN_OK);
    Drain(field,actor); // Repair alone cannot bypass the real learning gate.
    CHECK(actor.learned.empty() && actor.repairs==1 && actor.m_wStatsPoint==402);
    actor.statReject=false;nowTick+=30000; // Recheck a changed native stat gate at the bounded retry.
    for(unsigned frame=0;frame<51;++frame)
    {
        const WORD before=actor.m_wStatsPoint;
        CHECK(MaintainHunterProgression(field,actor));
        CHECK(before-actor.m_wStatsPoint<=8 && AccountedStats(actor)==405);
        CHECK(actor.repairs==1 && actor.learned.empty());
        if(actor.m_sSUMSTATS.wPow<335)CHECK(actor.CHECKLEARNABLE_SKILL(high)!=EMSKILL_LEARN_OK);
        nowTick+=10;
    }
    CHECK(actor.m_wStatsPoint==0 && actor.m_sStats.wPow==405 && actor.m_sSUMSTATS.wPow==450);
    CHECK(actor.CHECKLEARNABLE_SKILL(high)==EMSKILL_LEARN_OK);
    Drain(field,actor);
    CHECK(actor.GETLEARNED_SKILL(high) && actor.repairs==1 && AccountedStats(actor)==405);
    CHECK(actor.m_dwSkillPoint==10); // Skill grant restores its original budget.
    const DWORD total=AccountedStats(actor);const int repairs=actor.repairs;
    nowTick+=30000;Drain(field,actor);
    CHECK(actor.repairs==repairs && AccountedStats(actor)==total);

    Setup();testSettings.repairLevelStats=true;
    GLChar bonus(20121);GLGaeaServer bonusField(bonus);bonus.m_wLevel=135;
    bonus.m_sStats.wPow=405;bonus.m_wStatsPoint=111;bonus.statReject=true;
    CHECK(!MaintainHunterProgression(bonusField,bonus));
    CHECK(bonus.repairAttempts==1 && bonus.repairs==0 && AccountedStats(bonus)==516);
    CHECK(bonusField.stopCalls==0 && bonus.combatStops==0);
    GLChar denied(20122);GLGaeaServer deniedField(denied);denied.m_wLevel=135;
    denied.m_sStats.wPow=3;denied.repairAllowed=false;denied.statReject=true;
    CHECK(!MaintainHunterProgression(deniedField,denied));
    CHECK(denied.repairAttempts==1 && denied.repairs==0 && AccountedStats(denied)==3);

    const int actions[]={GLAT_ATTACK,GLAT_SKILL,GLAT_IDLE};
    for(unsigned i=0;i<3;++i)
    {
        GLChar busy(20123+i);GLGaeaServer busyField(busy);busy.m_wLevel=135;
        busy.m_sStats.wPow=3;busy.action=actions[i];busy.m_actorMove.active=i==2;
        CHECK(!MaintainHunterProgression(busyField,busy));
        CHECK(busy.repairAttempts==0 && busy.repairs==0 && AccountedStats(busy)==3);
        CHECK(busyField.stopCalls==0 && busy.combatStops==0);
    }
    GLChar human(20126);GLGaeaServer humanField(human);human.m_wLevel=135;human.persistent=false;
    CHECK(!MaintainHunterProgression(humanField,human));
    CHECK(human.repairAttempts==0 && human.repairs==0);
}
int main()
{
    TestLevelsAndCards();TestDeniedIdentities();TestSkillBudgetAndPoints();TestPrerequisiteAndScanPasses();
    TestBusyAndNoOpDoNotCancel();TestLateSkillSurvivesTemporaryBuffs();TestCompletedRetryAndLease();TestOptionalLevelStatRepair();
    CHECK(EMSKILLCLASS_NSIZE==60 && GLSkillMan::MAX_CLASSSKILL==80 && SKILL::MAX_LEVEL==9);
    printf("PASS extracted hunter progression adapter checks=%lu pointer-bytes=%u (fake canonical boundary)\n",checks,unsigned(sizeof(void*)));
    return 0;
}
