// Actual Population/Hunt plus extracted native Start/Stop and maintenance gate.
#include "../Lib_Client/G-Logic/RanLife/RanLifePopulation.h"
#include <stdio.h>
#include <stdlib.h>
typedef RanLife::UInt32 DWORD;typedef int BOOL;
const BOOL TRUE=1,FALSE=0;
enum{GLAT_IDLE,GLAT_MOVE,GLAT_ATTACK,GLAT_SKILL,GLAT_SHOCK,EM_ACT_WAITING};
const DWORD RANLIFE_MAINTENANCE_ACTION_DELAY=250;
static unsigned checks=0;static DWORD tick=1000;
#define CHECK(value) do{++checks;if(!(value)){printf("FAIL %d: %s\n",__LINE__,#value);exit(1);}}while(0)
DWORD GetTickCount(){return tick;}
struct MoveState{bool path;MoveState():path(false){}bool PathIsActive()const{return path;}};
struct GLChar
{
    DWORD m_dwCharID,m_dwGaeaID;MoveState m_actorMove;int action;
    bool allowed,selfBuffAction,selfBuffTry,held;unsigned canRunCalls,buffCalls,waitingResets;
    GLChar():m_dwCharID(20058),m_dwGaeaID(71),action(GLAT_IDLE),allowed(true),selfBuffAction(false),selfBuffTry(false),held(false),canRunCalls(0),buffCalls(0),waitingResets(0){}
    DWORD GetRanLifeUserNum()const{return m_dwCharID;}
    bool IsACTION(int value)const{return action==value;}
    BOOL CanRunRanLifeHunt(){++canRunCalls;return allowed?TRUE:FALSE;}
    BOOL IsRanLifeSelfBuffAction(){return selfBuffAction?TRUE:FALSE;}
    BOOL TryRanLifeSelfBuff(DWORD){++buffCalls;return selfBuffTry?TRUE:FALSE;}
    BOOL VALID_HOLD_ITEM()const{return held?TRUE:FALSE;}
    void ReSetSTATE(int value){CHECK(value==EM_ACT_WAITING);++waitingResets;}
};
typedef GLChar* PGLCHAR;
struct Pilot{bool bound;Pilot():bound(false){}bool Bound()const{return bound;}RanLife::Key Actor()const{return RanLife::Key(20058,1);}};
struct State{DWORD nextActionTick;State():nextActionTick(0){}};
struct GLGaeaServer
{
    RanLife::HuntPopulation m_ranLifeHunts;Pilot m_ranLifePilot;GLChar* pc;
    bool enabled,stopping,cancelOK;unsigned actorReads,cancels,prepareCalls,getCharCalls;
    GLGaeaServer():pc(NULL),enabled(true),stopping(false),cancelOK(true),actorReads(0),cancels(0),prepareCalls(0),getCharCalls(0){}
    bool IsReserveServerStop()const{return stopping;}
    PGLCHAR GetCharID(DWORD id){++getCharCalls;return pc && pc->m_dwCharID==id?pc:NULL;}
    bool IsRanLifeHuntRegistered(DWORD id)const{return m_ranLifeHunts.Get(id)!=NULL;}
    bool IsRanLifeHuntEnabled(DWORD)const{return enabled;}
    DWORD GetRanLifeActorHuntRadius(DWORD)const{return 150;}
    BOOL StartRanLifeHunt(DWORD,DWORD);
    BOOL StopRanLifeHunt(DWORD charID=0);
};
static GLGaeaServer* preparingField=NULL;
BOOL RanLifePrepareStarterEquipment(GLChar&){CHECK(preparingField!=NULL);++preparingField->prepareCalls;return TRUE;}
struct GaeaHuntPort:RanLife::HuntPort
{
    GLGaeaServer& field;explicit GaeaHuntPort(GLGaeaServer& value):field(value){}
    virtual bool ReadActor(const RanLife::Key& key,DWORD gaea,RanLife::HuntActor& view)
    {
        ++field.actorReads;GLChar* actor=field.pc;
        if(!actor || actor->m_dwCharID!=key.id || actor->m_dwGaeaID!=gaea)return false;
        view.allowed=actor->allowed;view.alive=true;view.healthPercent=100;view.map=27;
        view.position=RanLife::Point(10,0,20);view.pathActive=actor->m_actorMove.path;
        view.attacking=actor->action==GLAT_ATTACK || actor->action==GLAT_SKILL;
        view.busy=actor->action==GLAT_SHOCK;return true;
    }
    virtual bool FindMob(const RanLife::Key&,DWORD,DWORD,const RanLife::Point&,DWORD,RanLife::HuntMob&){return false;}
    virtual bool ReadMob(const RanLife::Key&,DWORD,DWORD,const RanLife::MobKey&,RanLife::HuntMob&){return false;}
    virtual bool Move(const RanLife::Key&,DWORD,DWORD,const RanLife::HuntMob&,bool){return false;}
    virtual bool Attack(const RanLife::Key&,DWORD,DWORD,const RanLife::MobKey&){return false;}
    virtual bool Cancel(const RanLife::Key&,DWORD){++field.cancels;return field.cancelOK;}
};
#include "HuntStartUnderTest.inc"
#include "HuntStopUnderTest.inc"
static void MaintenanceAdmission(GLGaeaServer& field,GLChar& actor,State& state,DWORD now)
{
#include "HuntAdmissionUnderTest.inc"
}
static void TestRetainedSlotResume()
{
    GLGaeaServer field;GLChar actor;field.pc=&actor;preparingField=&field;State state;
    CHECK(field.StartRanLifeHunt(actor.m_dwCharID,150));
    CHECK(field.m_ranLifeHunts.RegisteredCount()==1 && field.m_ranLifeHunts.RunningCount()==1);
    const DWORD oldGeneration=field.m_ranLifeHunts.Get(actor.m_dwCharID)->Actor().generation;
    CHECK(field.StopRanLifeHunt(actor.m_dwCharID));
    CHECK(field.IsRanLifeHuntRegistered(actor.m_dwCharID) && !field.m_ranLifeHunts.Get(actor.m_dwCharID)->Bound());
    CHECK(field.m_ranLifeHunts.RunningCount()==0 && field.m_ranLifeHunts.RegisteredCount()==1);
    CHECK(!(!field.IsRanLifeHuntRegistered(actor.m_dwCharID))); // Old gate was permanently false.
    MaintenanceAdmission(field,actor,state,tick);
    CHECK(field.m_ranLifeHunts.RunningCount()==1 && field.m_ranLifeHunts.RegisteredCount()==1);
    CHECK(field.m_ranLifeHunts.Get(actor.m_dwCharID)->Actor().generation>oldGeneration);
    CHECK(state.nextActionTick==tick+250 && field.prepareCalls==1);
    const unsigned reads=field.actorReads,cancels=field.cancels,buffs=actor.buffCalls,getChars=field.getCharCalls;
    const RanLife::Key binding=field.m_ranLifeHunts.Get(actor.m_dwCharID)->Actor();
    for(unsigned repeat=0;repeat<1000;++repeat)
    {
        state.nextActionTick=0;MaintenanceAdmission(field,actor,state,tick+repeat);
        CHECK(state.nextActionTick==0 && field.m_ranLifeHunts.Get(actor.m_dwCharID)->Actor()==binding);
    }
    CHECK(field.actorReads==reads && field.cancels==cancels && actor.buffCalls==buffs && field.getCharCalls==getChars);
}
static void TestRetryFences()
{
    for(int block=0;block<10;++block)
    {
        GLGaeaServer field;GLChar actor;field.pc=&actor;preparingField=&field;State state;
        CHECK(field.StartRanLifeHunt(actor.m_dwCharID,150));CHECK(field.StopRanLifeHunt(actor.m_dwCharID));
        if(block==0)field.enabled=false;
        if(block==1)actor.m_actorMove.path=true;
        if(block==2)actor.action=GLAT_MOVE;
        if(block==3)actor.action=GLAT_ATTACK;
        if(block==4)actor.action=GLAT_SKILL;
        if(block==5)actor.action=GLAT_SHOCK;
        if(block==6)actor.allowed=false;
        if(block==7)actor.selfBuffAction=true;
        if(block==8)field.stopping=true;
        if(block==9)actor.held=true;
        const unsigned cancels=field.cancels;MaintenanceAdmission(field,actor,state,tick);
        CHECK(!field.m_ranLifeHunts.RunningCount() && field.cancels==cancels && !state.nextActionTick);
    }
    // Failed native cancellation leaves a bound unsafe slot: fail closed.
    GLGaeaServer field;GLChar actor;field.pc=&actor;preparingField=&field;State state;
    CHECK(field.StartRanLifeHunt(actor.m_dwCharID,150));field.cancelOK=false;
    CHECK(!field.StopRanLifeHunt(actor.m_dwCharID));const unsigned cancels=field.cancels;
    MaintenanceAdmission(field,actor,state,tick);
    CHECK(!field.m_ranLifeHunts.RunningCount() && field.cancels==cancels && !state.nextActionTick);
}
static void TestAutomaticRecoveryBackoff()
{
    GLGaeaServer field;GLChar actor;field.pc=&actor;preparingField=&field;State state;
    CHECK(field.StartRanLifeHunt(actor.m_dwCharID,150));
    actor.allowed=false;GaeaHuntPort port(field);field.m_ranLifeHunts.Frame(port,tick,1);
    CHECK(!field.m_ranLifeHunts.RunningCount() && field.m_ranLifeHunts.RecoveringCount()==1);
    CHECK(field.m_ranLifeHunts.Get(actor.m_dwCharID)->Bound());
    actor.allowed=true;
    const unsigned cancels=field.cancels,buffs=actor.buffCalls,getChars=field.getCharCalls;
    MaintenanceAdmission(field,actor,state,tick+1);
    CHECK(!field.m_ranLifeHunts.RunningCount() && field.m_ranLifeHunts.RecoveringCount()==1);
    CHECK(!state.nextActionTick && field.cancels==cancels && actor.buffCalls==buffs && field.getCharCalls==getChars);
    field.m_ranLifeHunts.Frame(port,tick+4999,1);
    CHECK(!field.m_ranLifeHunts.RunningCount() && field.m_ranLifeHunts.RecoveringCount()==1);
    field.m_ranLifeHunts.Frame(port,tick+5000,1);
    CHECK(field.m_ranLifeHunts.RunningCount()==1 && !field.m_ranLifeHunts.RecoveringCount());
}
int main()
{
    TestRetainedSlotResume();TestRetryFences();TestAutomaticRecoveryBackoff();
    printf("PASS actual hunt resume admission+native wrapper+Population checks=%u pointer-bytes=%u; native actor ports mocked\n",checks,unsigned(sizeof(void*)));
    return 0;
}
