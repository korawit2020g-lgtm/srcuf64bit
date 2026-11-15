// Compile with the generated include containing the production validator.
#include "../Lib_Client/G-Logic/RanLife/RanLifePopulation.h"
#include <stdio.h>
#include <stdlib.h>

typedef unsigned int DWORD;
typedef int BOOL;
const BOOL TRUE=1, FALSE=0;
const DWORD GAEAID_NULL=0xFFFFFFFFU;
enum { CROW_PC, CROW_MOB, EM_ACT_DIE };
struct Target { int emCrow; DWORD dwID; Target() : emCrow(CROW_PC), dwID(GAEAID_NULL) {} };
struct GLChar
{
    DWORD m_dwCharID, m_dwGaeaID;
    void* m_pLandMan;
    bool persistent, tactical, alive, enemy, selfBuff;
    Target target;
    GLChar() : m_dwCharID(20000), m_dwGaeaID(1500), m_pLandMan(this),
        persistent(true), tactical(false), alive(true), enemy(true), selfBuff(false) {}
    bool IsRanLifeSelfBuffCast() { return selfBuff; }
    bool IsRanLifePersistent() const { return persistent; }
    const Target& GetTargetID() const { return target; }
    bool CanRunRanLifeTactical() { return tactical; }
    bool IsValidBody() const { return alive; }
    bool IsSTATE(int) const { return !alive; }
    bool IsReActionable(GLChar*, bool) { return enemy; }
};
typedef GLChar* PGLCHAR;
struct World : RanLife::HuntPort
{
    RanLife::HuntActor actor;
    RanLife::HuntMob mob;
    World()
    {
        actor.map=5; actor.allowed=actor.alive=true; actor.healthPercent=100;
        mob.key=RanLife::MobKey(0,1); mob.position=RanLife::Point(1,0,0);
        mob.hp=100; mob.alive=mob.eligible=mob.visible=mob.inRange=true;
    }
    virtual bool ReadActor(const RanLife::Key&,DWORD,RanLife::HuntActor& view)
    { view=actor; return true; }
    virtual bool FindMob(const RanLife::Key&,DWORD,DWORD,const RanLife::Point&,DWORD,RanLife::HuntMob& view)
    { view=mob; return true; }
    virtual bool ReadMob(const RanLife::Key&,DWORD,DWORD,const RanLife::MobKey&,RanLife::HuntMob& view)
    { view=mob; return true; }
    virtual bool Move(const RanLife::Key&,DWORD,DWORD,const RanLife::HuntMob&,bool) { return true; }
    virtual bool Attack(const RanLife::Key&,DWORD,DWORD,const RanLife::MobKey&) { return true; }
    virtual bool Cancel(const RanLife::Key&,DWORD) { return true; }
};
struct GLGaeaServer
{
    RanLife::HuntPopulation m_ranLifeHunts;
    World world;
    GLChar* pc;
    GLGaeaServer() : pc(NULL) {}
    PGLCHAR GetChar(DWORD) { return pc; }
    BOOL ValidateRanLifeHit(const GLChar&,DWORD mobID=GAEAID_NULL);
};
struct GaeaHuntPort : World
{
    GLGaeaServer& field;
    explicit GaeaHuntPort(GLGaeaServer& value) : field(value) {}
    virtual bool ReadActor(const RanLife::Key& key,DWORD gaea,RanLife::HuntActor& view)
    { return field.world.ReadActor(key,gaea,view); }
    virtual bool ReadMob(const RanLife::Key& key,DWORD gaea,DWORD map,
        const RanLife::MobKey& mobKey,RanLife::HuntMob& view)
    { return field.world.ReadMob(key,gaea,map,mobKey,view); }
};
#include "RanLifeHitValidatorUnderTest.inc"

static unsigned int checks=0;
static void Check(bool result,const char* name)
{ ++checks; if(!result) { fprintf(stderr,"FAIL: %s\n",name); exit(1); } }
int main()
{
    GLGaeaServer field; GLChar actor;
    Check(field.m_ranLifeHunts.Start(field.world,20000,1500,150,1000),"start binding");
    field.m_ranLifeHunts.Frame(field.world,1000);
    Check(field.ValidateRanLifeHit(actor,0)!=FALSE,
        "explicit mob zero is valid after cancel reset target to PC/null");
    Check(!field.ValidateRanLifeHit(actor),"PC/null never becomes a delayed mob hit");
    actor.target.emCrow=CROW_MOB; actor.target.dwID=0;
    Check(field.ValidateRanLifeHit(actor)!=FALSE,"delayed mob hit uses locked target");
    Check(!field.ValidateRanLifeHit(actor,7),"other mob ID denied");
    ++field.world.mob.key.generation;
    Check(!field.ValidateRanLifeHit(actor,0),"reused mob incarnation denied");
    --field.world.mob.key.generation;
    field.world.mob.visible=false;
    Check(!field.ValidateRanLifeHit(actor,0),"blocked LOS denied");
    field.world.mob.visible=true;
    ++actor.m_dwGaeaID;
    Check(!field.ValidateRanLifeHit(actor,0),"wrong actor incarnation denied");
    --actor.m_dwGaeaID;

    GLChar enemy; enemy.m_pLandMan=actor.m_pLandMan;
    field.pc=&enemy; actor.tactical=true; actor.target.emCrow=CROW_PC; actor.target.dwID=9;
    Check(field.ValidateRanLifeHit(actor)!=FALSE,"event enemy remains valid PvP target");
    actor.enemy=false;
    Check(!field.ValidateRanLifeHit(actor),"friendly PvP target denied");
    actor.tactical=false; actor.enemy=true;
    Check(!field.ValidateRanLifeHit(actor),"PvP outside active event denied");
    Check(field.ValidateRanLifeHit(actor,0)!=FALSE,"explicit mob ignores stale prior PC target");

    field.m_ranLifeHunts.ForgetAll();
    actor.target.emCrow=CROW_MOB;
    Check(!field.ValidateRanLifeHit(actor,0),"unbound explicit attack denied");
    actor.persistent=false;
    Check(field.ValidateRanLifeHit(actor)!=FALSE,"legacy non-bound delayed path preserved");
    actor.persistent=true;actor.selfBuff=true;
    Check(field.ValidateRanLifeHit(actor)!=FALSE,"proven beneficial self cast reaches delayed skill path");
    Check(!field.ValidateRanLifeHit(actor,0),"self-buff proof never authorizes explicit mob hit");
    actor.selfBuff=false;actor.target.emCrow=CROW_PC;actor.target.dwID=actor.m_dwGaeaID;
    field.pc=&actor;actor.tactical=true;
    Check(!field.ValidateRanLifeHit(actor),"unproven self/hostile PC cast stays rejected");
    printf("RanLife production hit validator: PASS (%u checks)\n",checks);
    return 0;
}
