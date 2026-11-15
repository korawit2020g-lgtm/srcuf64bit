// Actual idle-boundary helper; the existing native supply service is a port.
// No items, game server, network or database are created by this test.
#include <stdio.h>
#include <stdlib.h>
typedef unsigned long DWORD;
const int GLAT_IDLE=0,GLAT_ATTACK=1,GLAT_SKILL=2,GLAT_MOVE=3,GLAT_SHOCK=4;
struct GLGaeaServer{};
struct GLChar
{
    int action;bool pending,owned,offer,trip,emergency,retryReady;DWORD stock;
    unsigned maintenanceCalls,tripStarts,supportCalls,resourceCharges;
    struct Move {bool active;Move():active(false){}bool PathIsActive()const{return active;}}m_actorMove;
    GLChar():action(GLAT_IDLE),pending(false),owned(true),offer(true),trip(false),emergency(false),retryReady(true),stock(0),
        maintenanceCalls(0),tripStarts(0),supportCalls(0),resourceCharges(1){}
    bool IsACTION(int value)const{return action==value;}
};
namespace RanLife
{
    bool HasHunterPartySupportPending(GLGaeaServer&,GLChar& actor){return actor.pending;}
    bool HunterSupplyRefillDue(GLChar& actor,DWORD){return actor.owned && !actor.trip && actor.retryReady && actor.stock<=16;}
    bool HasHunterEmergencyHealReady(GLGaeaServer&,GLChar& actor){return actor.emergency;}
    bool MaintainHunterSupply(GLGaeaServer&,GLChar& actor,DWORD)
    {
        ++actor.maintenanceCalls;
        if(!actor.owned || !actor.offer || actor.stock>16)return false;
        ++actor.tripStarts;actor.trip=true;return true;
    }
}
#include "SupportSupplyBoundaryActual.inc"
static unsigned checks;
#define CHECK(value) do{++checks;if(!(value)){printf("FAIL %d %s\n",__LINE__,#value);exit(1);}}while(0)
int main()
{
    GLGaeaServer field;
    const DWORD quantities[4]={0,16,17,3000};
    for(int action=GLAT_IDLE;action<=GLAT_SHOCK;++action)
    for(unsigned path=0;path<2;++path)
    for(unsigned pending=0;pending<2;++pending)
    for(unsigned stock=0;stock<4;++stock)
    for(unsigned urgent=0;urgent<2;++urgent)
    {
        GLChar actor;actor.action=action;actor.m_actorMove.active=path!=0;actor.pending=pending!=0;actor.stock=quantities[stock];actor.emergency=urgent!=0;
        const bool idleBoundary=action==GLAT_IDLE && !path && !pending;
        const bool tripExpected=idleBoundary && actor.stock<=16 && !urgent;
        CHECK(TryHunterSupplyBeforeSupport(field,actor,1000)==tripExpected);
        CHECK(actor.maintenanceCalls==(tripExpected?1U:0U));
        CHECK(actor.tripStarts==(tripExpected?1U:0U));
        CHECK(actor.trip==tripExpected);
        CHECK(actor.action==action && actor.m_actorMove.active==(path!=0) && actor.pending==(pending!=0));
        CHECK(actor.resourceCharges==1); // Pending/native skill work was not replayed or charged again.
    }
    for(unsigned deny=0;deny<2;++deny)
    {
        GLChar actor;if(!deny)actor.offer=false;else actor.owned=false;
        CHECK(!TryHunterSupplyBeforeSupport(field,actor,1000));
        CHECK(actor.maintenanceCalls==(deny?0U:1U) && !actor.tripStarts && !actor.trip);
    }
    // This is the exact short-circuit order whose wiring is checked against
    // MaintainActor by the runner. A zero-charm, idle caster starts its refill
    // before an optional zero-charm heal can monopolize the maintenance slice.
    GLChar missing;
    if(!TryHunterSupplyBeforeSupport(field,missing,1000))++missing.supportCalls;
    CHECK(missing.trip && missing.tripStarts==1 && missing.supportCalls==0);
    GLChar sufficient;sufficient.stock=3000;
    if(!TryHunterSupplyBeforeSupport(field,sufficient,1000))++sufficient.supportCalls;
    CHECK(!sufficient.trip && sufficient.supportCalls==1);
    GLChar delayed;delayed.pending=true;
    CHECK(!TryHunterSupplyBeforeSupport(field,delayed,1000));
    CHECK(delayed.pending && !delayed.maintenanceCalls && !delayed.tripStarts);
    GLChar urgent;urgent.emergency=true;
    CHECK(!TryHunterSupplyBeforeSupport(field,urgent,1000));
    CHECK(!urgent.trip && !urgent.maintenanceCalls && urgent.resourceCharges==1);
    GLChar cooldown;cooldown.retryReady=false;
    CHECK(!TryHunterSupplyBeforeSupport(field,cooldown,1000));
    CHECK(!cooldown.trip && !cooldown.maintenanceCalls);
    printf("PASS actual idle ammo-before-support boundary: %u checks pointer-bytes=%u; native supply port mocked\n",checks,unsigned(sizeof(void*)));
    return 0;
}
