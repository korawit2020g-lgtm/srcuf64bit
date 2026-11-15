#include "../Lib_Client/G-Logic/RanLife/RanLifePopulation.h"
#include <stdio.h>
#include <stdlib.h>
typedef unsigned long DWORD;
typedef int BOOL;
const BOOL TRUE=1,FALSE=0;
const DWORD GAEAID_NULL=0xffffffffUL,EM_ACT_DIE=1;
const int GLAT_IDLE=0,GLAT_ATTACK=1,GLAT_SKILL=2,CROW_MOB=1,CROW_PC=0;
struct Target {int emCrow;DWORD dwID;Target():emCrow(CROW_MOB),dwID(10){}};
struct GLChar {
 DWORD m_dwCharID,m_dwGaeaID;void* m_pLandMan;int action;
 bool persistent,proof,selfBuff,tactical,body,reaction;Target target;
 GLChar():m_dwCharID(20050),m_dwGaeaID(1500),m_pLandMan(this),action(GLAT_IDLE),
  persistent(true),proof(false),selfBuff(false),tactical(false),body(true),reaction(true){}
 bool IsRanLifePersistent()const{return persistent;}bool IsACTION(int a)const{return action==a;}
 BOOL IsRanLifeMobSkillCast()const{return proof;}BOOL IsRanLifeSelfBuffCast(){return selfBuff;}
 const Target& GetTargetID()const{return target;}bool CanRunRanLifeTactical(){return tactical;}
 bool IsValidBody()const{return body;}bool IsSTATE(DWORD)const{return !body;}
 bool IsReActionable(GLChar*,bool){return reaction;}
};
typedef GLChar* PGLCHAR;
struct GLGaeaServer {
 RanLife::HuntPopulation m_ranLifeHunts;RanLife::HuntActor snapshot;RanLife::HuntMob victim;
 GLChar* caster;GLChar* enemy;bool readActor,readMob;unsigned mobReads,cancels;
 GLGaeaServer():caster(NULL),enemy(NULL),readActor(true),readMob(true),mobReads(0),cancels(0){
  snapshot.allowed=snapshot.alive=true;snapshot.healthPercent=100;snapshot.map=27;
  victim.key=RanLife::MobKey(10,1);victim.position=RanLife::Point(10,0,0);victim.hp=100;
  victim.alive=victim.eligible=victim.visible=victim.inRange=true;}
 PGLCHAR GetChar(DWORD id){return enemy&&enemy->m_dwGaeaID==id?enemy:NULL;}
 bool GetRanLifeMobSkillBounds(DWORD,DWORD,RanLife::Key&,RanLife::Point&,DWORD&)const;
 BOOL ValidateRanLifeHit(const GLChar&,DWORD=GAEAID_NULL);
};
struct GaeaHuntPort:RanLife::HuntPort {
 GLGaeaServer& f;GaeaHuntPort(GLGaeaServer& field):f(field){}
 virtual bool ReadActor(const RanLife::Key&,RanLife::UInt32,RanLife::HuntActor& v){v=f.snapshot;return f.readActor;}
 virtual bool FindMob(const RanLife::Key&,RanLife::UInt32,RanLife::UInt32,const RanLife::Point&,RanLife::UInt32,RanLife::HuntMob& m){m=f.victim;return f.readMob;}
 virtual bool ReadMob(const RanLife::Key&,RanLife::UInt32,RanLife::UInt32,const RanLife::MobKey&,RanLife::HuntMob& m){++f.mobReads;m=f.victim;return f.readMob;}
 virtual bool Move(const RanLife::Key&,RanLife::UInt32,RanLife::UInt32,const RanLife::HuntMob&,bool){return true;}
 virtual bool Attack(const RanLife::Key&,RanLife::UInt32,RanLife::UInt32,const RanLife::MobKey&){return true;}
 virtual bool Cancel(const RanLife::Key&,RanLife::UInt32){++f.cancels;return true;}
};
#include "MobAdmissionActual.inc"
static unsigned checks;
#define CHECK(v) do{++checks;if(!(v)){printf("FAIL %d %s\n",__LINE__,#v);exit(1);}}while(0)
struct Fixture {
 GLGaeaServer field;GLChar actor;GaeaHuntPort port;
 Fixture():port(field){field.caster=&actor;CHECK(field.m_ranLifeHunts.Start(port,actor.m_dwCharID,actor.m_dwGaeaID,150,1000));
  field.m_ranLifeHunts.Frame(port,1001);}
};
int main(){
 {Fixture f;RanLife::Key key;RanLife::Point home;DWORD radius=0;
  CHECK(f.field.GetRanLifeMobSkillBounds(20050,1500,key,home,radius));CHECK(key.id==20050&&key.IsValid()&&radius==150);
  CHECK(!f.field.GetRanLifeMobSkillBounds(20050,1501,key,home,radius));CHECK(!f.field.GetRanLifeMobSkillBounds(1,1500,key,home,radius));
  f.actor.action=GLAT_SKILL;f.actor.proof=true;f.field.snapshot.busy=true;
  f.field.victim.hp=0;f.field.victim.alive=false;f.field.readMob=false;
  CHECK(f.field.ValidateRanLifeHit(f.actor));CHECK(f.field.mobReads==0); // Surviving secondary is independently verified by native hooks.
  f.actor.proof=false;CHECK(!f.field.ValidateRanLifeHit(f.actor));
  f.actor.proof=true;f.field.snapshot.healthPercent=1;CHECK(!f.field.ValidateRanLifeHit(f.actor));
  f.field.snapshot.healthPercent=100;f.field.snapshot.map=22;CHECK(!f.field.ValidateRanLifeHit(f.actor));
  f.field.snapshot.map=27;f.field.snapshot.position.x=151;CHECK(!f.field.ValidateRanLifeHit(f.actor));
  f.field.snapshot.position.x=0;f.field.snapshot.allowed=false;CHECK(!f.field.ValidateRanLifeHit(f.actor));
  f.field.snapshot.allowed=true;f.field.readActor=false;CHECK(!f.field.ValidateRanLifeHit(f.actor));
  f.field.readActor=true;++f.actor.m_dwGaeaID;CHECK(!f.field.ValidateRanLifeHit(f.actor));}
 {Fixture f;f.actor.action=GLAT_ATTACK;CHECK(f.field.ValidateRanLifeHit(f.actor));
  CHECK(f.field.ValidateRanLifeHit(f.actor,10));CHECK(!f.field.ValidateRanLifeHit(f.actor,11));
  f.field.victim.key.generation=2;CHECK(!f.field.ValidateRanLifeHit(f.actor));f.field.victim.key.generation=1;
  f.field.snapshot.busy=true;CHECK(!f.field.ValidateRanLifeHit(f.actor));f.field.snapshot.busy=false;
  f.field.victim.alive=false;f.field.victim.hp=0;CHECK(!f.field.ValidateRanLifeHit(f.actor));}
 {Fixture f;f.actor.action=GLAT_SKILL;f.actor.proof=true;
  CHECK(f.field.m_ranLifeHunts.Stop(f.port,20050));CHECK(!f.field.ValidateRanLifeHit(f.actor));
  RanLife::Key key;RanLife::Point home;DWORD radius=0;CHECK(!f.field.GetRanLifeMobSkillBounds(20050,1500,key,home,radius));}
 {GLGaeaServer field;GLChar human;human.persistent=false;CHECK(field.ValidateRanLifeHit(human));CHECK(!field.ValidateRanLifeHit(human,10));
  human.selfBuff=true;CHECK(field.ValidateRanLifeHit(human));}
 {Fixture f;GLChar enemy;enemy.m_dwGaeaID=99;enemy.m_pLandMan=f.actor.m_pLandMan;f.field.enemy=&enemy;
  f.actor.target.emCrow=CROW_PC;f.actor.target.dwID=99;f.actor.tactical=true;
  CHECK(f.field.ValidateRanLifeHit(f.actor));enemy.body=false;CHECK(!f.field.ValidateRanLifeHit(f.actor));}
 printf("PASS actual AoE admission/bounds with real Hunt/Population: %u checks; native actor/port seams mocked\n",checks);return 0;
}
