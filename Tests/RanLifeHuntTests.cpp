#include "../Lib_Client/G-Logic/RanLife/RanLifeHunt.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

namespace
{
    unsigned int checks = 0;
    void Check(bool value, const char* label)
    { ++checks; if (!value) { fprintf(stderr,"FAIL: %s\n",label); exit(1); } }
    using namespace RanLife;
    struct World : HuntPort
    {
        HuntActor actor;
        HuntMob mob;
        Key lastActor;
        UInt32 moves, attacks, cancels, searches, runs, walks;
        bool lastRun;
        bool readOK, found, mobOK, moveOK, attackOK, cancelOK, wrongLease;
        World() : moves(0),attacks(0),cancels(0),searches(0),runs(0),walks(0),lastRun(true),readOK(true),found(true),
            mobOK(true),moveOK(true),attackOK(true),cancelOK(true),wrongLease(false)
        {
            actor.allowed = actor.alive = true; actor.healthPercent=100; actor.map=1;
            mob.key=MobKey(0,1); mob.position=Point(10,0,0); mob.hp=100;
            mob.alive=mob.eligible=mob.visible=true;
        }
        virtual bool ReadActor(const Key& key,UInt32,HuntActor& view)
        { lastActor=key; view=actor; return readOK; }
        virtual bool FindMob(const Key&,UInt32,UInt32,const Point&,UInt32,HuntMob& view)
        { ++searches; view=mob; return found; }
        virtual bool ReadMob(const Key&,UInt32,UInt32,const MobKey& key,HuntMob& view)
        {
            view=mob;
            if (wrongLease) ++view.key.generation;
            return mobOK && key == mob.key;
        }
        virtual bool Move(const Key&,UInt32,UInt32,const HuntMob&,bool run)
        {
            ++moves; lastRun=run;
            if(run) ++runs; else ++walks;
            actor.pathActive=moveOK; return moveOK;
        }
        virtual bool Attack(const Key&,UInt32,UInt32,const MobKey& key)
        { ++attacks; actor.attacking=attackOK; return attackOK && key == mob.key; }
        virtual bool Cancel(const Key&,UInt32)
        {
            ++cancels;
            if (cancelOK) { actor.pathActive=actor.attacking=false; }
            return cancelOK;
        }
    };

    void Cycle()
    {
        World world; Hunt hunt;
        Check(!hunt.Bound() && !hunt.Running(),"default off");
        UInt32 now=1000;
        Check(hunt.Start(world,0xF0000000U,900,150,now),"start existing AI");
        for (UInt32 cycle=0; cycle<100; ++cycle)
        {
            world.mob.key=MobKey(cycle%4,cycle+1);
            world.mob.position=Point(float(10+cycle%10),0,0);
            world.mob.hp=100; world.mob.alive=true; world.mob.inRange=false;
            now+=1000; hunt.Frame(world,now);
            Check(hunt.Running() && world.actor.pathActive,"normal chase");
            Check(hunt.Target()==world.mob.key,"incarnation retained, zero ID supported");
            world.actor.position=world.mob.position; world.actor.pathActive=false;
            world.mob.inRange=true;
            now+=250; hunt.Frame(world,now);
            Check(world.actor.attacking,"start actual swing");
            Check(hunt.ObservedDefeats()==cycle,"accepted swing is not kill success");
            const UInt32 attacks=world.attacks;
            now+=250; hunt.Frame(world,now);
            Check(world.attacks==attacks,"no overlapping swing");
            world.mob.hp=50; world.actor.attacking=false;
            now+=250; hunt.Frame(world,now);
            Check(world.attacks==attacks+1,"repeat only after attack animation finishes");
            world.mob.hp=0; world.mob.alive=false; world.actor.attacking=false;
            now+=250; hunt.Frame(world,now);
            Check(hunt.ObservedDefeats()==cycle+1,"observed real death, not fabricated credit");
            Check(!hunt.Target().Valid() && !world.actor.attacking && !world.actor.pathActive,"release dead target");
        }
        Check(hunt.Swings()==200 && hunt.ObservedDefeats()==100,"100 two-swing mock encounters");
        Check(hunt.Stop(world) && !hunt.Bound(),"explicit stop releases binding");
        const UInt32 attacks=world.attacks;
        now+=1000; hunt.Frame(world,now);
        Check(world.attacks==attacks,"no action after stop");
    }
    void AttackRetry()
    {
        World world; Hunt hunt;
        world.mob.inRange=true; world.attackOK=false;
        Check(hunt.Start(world,20000,1500,150,1000),"retry starts");
        hunt.Frame(world,1000);
        Check(hunt.Running() && !strcmp(hunt.Status(),"attack-wait"),
            "temporary denial retains running brain");
        Check(hunt.Swings()==0 && hunt.ObservedDefeats()==0,
            "denial fabricates no attack or kill");
        world.attackOK=true;
        hunt.Frame(world,1250);
        Check(hunt.Running() && world.actor.attacking && hunt.Swings()==1,
            "next accepted attack resumes without restart");

        World denied; Hunt bounded;
        denied.mob.inRange=true; denied.attackOK=false;
        Check(bounded.Start(denied,20001,1501,150,1000),"bounded denial starts");
        bounded.Frame(denied,1000);
        bounded.Frame(denied,6000);
        Check(bounded.Running() && !bounded.Target().Valid(),
            "persistent denial releases target after bounded wait");
        Check(denied.attacks==2 && bounded.Swings()==0 && denied.cancels==1,
            "persistent denial cancels pending work without fake swings");
        denied.actor.alive=false;
        bounded.Frame(denied,6250);
        Check(!bounded.Running(),"death still stops retry immediately");
    }
    void StartGuards()
    {
        for (int test=0; test<9; ++test)
        {
            World world; Hunt hunt;
            if(test==0) world.readOK=false;
            if(test==1) world.actor.allowed=false;
            if(test==2) world.actor.alive=false;
            if(test==3) world.actor.healthPercent=29;
            if(test==4) world.actor.healthPercent=101;
            if(test==5) world.actor.pathActive=true;
            if(test==6) world.actor.attacking=true;
            if(test==7) world.actor.busy=true;
            if(test==8) world.actor.position=Point(1.0e20f,0,0);
            Check(!hunt.Start(world,1,2,150,0),"unsafe start denied");
            Check(!hunt.Bound() && !hunt.Running(),"failed start leaves no lease");
            Check(world.moves+world.attacks==0,"start never acts");
        }
        World world; Hunt hunt;
        Check(!hunt.Start(world,0,2,150,0),"zero charID rejected");
        Check(!hunt.Start(world,1,2,49,0),"radius lower bound");
        Check(!hunt.Start(world,1,2,301,0),"radius upper bound");
        Check(hunt.Start(world,1,2,50,0),"minimum radius accepted");
        Check(!hunt.Start(world,3,4,300,0),"cannot replace bound actor");
        const Key previous=hunt.Actor();
        Check(hunt.Stop(world) && hunt.Start(world,1,2,300,0),"restart maximum radius");
        Check(hunt.Actor().generation>previous.generation,"actor incarnation advances");
    }
    void Safety()
    {
        for (int test=0; test<7; ++test)
        {
            World world; Hunt hunt;
            Check(hunt.Start(world,1,2,150,1000),"safety start");
            hunt.Frame(world,1000);
            if(test==0) world.readOK=false;
            if(test==1) world.actor.allowed=false;
            if(test==2) world.actor.alive=false;
            if(test==3) world.actor.healthPercent=29;
            if(test==4) world.actor.map=2;
            if(test==5) world.actor.position=Point(151,0,0);
            if(test==6) world.actor.position=Point(0,1.0e20f,0);
            hunt.Frame(world,1250);
            Check(!hunt.Running() && hunt.Bound(),"invalid actor stops, lease retained for review");
            Check(!world.actor.pathActive && !world.actor.attacking,"abort cancels path and hits");
            Check(hunt.Stop(world) && !hunt.Bound(),"operator can acknowledge safe stop");
        }
        for (int test=0; test<8; ++test)
        {
            World world; Hunt hunt;
            Check(hunt.Start(world,1,2,150,1000),"target safety start");
            hunt.Frame(world,1000);
            if(test==0) world.mobOK=false;
            if(test==1) ++world.mob.key.generation;
            if(test==2) world.wrongLease=true;
            if(test==3) world.mob.eligible=false;
            if(test==4) world.mob.visible=false;
            if(test==5) world.mob.position=Point(151,0,0);
            if(test==6) world.mob.position=Point(0,1.0e20f,0);
            if(test==7) { world.mob.alive=false; world.mob.hp=0; }
            hunt.Frame(world,1250);
            Check(!hunt.Target().Valid(),"lost/reused/owned/hidden/dead mob cancelled");
            Check(world.attacks==0 && !world.actor.pathActive,"no strike on unsafe mob");
            Check(hunt.ObservedDefeats()==(test==7 ? 1U:0U),"despawn/reuse is not a kill");
        }
    }
    void Failures()
    {
        World absent; Hunt search;
        absent.found=false;
        Check(search.Start(absent,1,2,150,0),"empty map start");
        for(UInt32 t=0;t<1000;t+=10) search.Frame(absent,t);
        Check(absent.searches==1 && search.Running(),"no-target scan throttled, no spin");
        Check(absent.moves+absent.attacks==0,"no fabricated target");

        for (int test=0; test<6; ++test)
        {
            World world; Hunt hunt;
            world.mob.inRange=(test!=0 && test!=1);
            if(test==0) world.moveOK=false;
            if(test==2) continue; // Temporary attack denial is tested separately.
            Check(hunt.Start(world,1,2,150,1000),"failure start");
            hunt.Frame(world,1000);
            if(test==1) hunt.Frame(world,4000); // no positional progress
            if(test==3) hunt.Frame(world,16000); // no HP progress
            if(test==4) hunt.Frame(world,61000); // overall encounter bound
            if(test==5) hunt.Frame(world,999); // regressed clock
            Check(!hunt.Running(),"failure fails closed");
            Check(!world.actor.pathActive && !world.actor.attacking,"no work escapes abort");
        }
        World healing; Hunt healingHunt;
        healing.mob.inRange=true;
        Check(healingHunt.Start(healing,1,2,150,1000),"healing target start");
        healingHunt.Frame(healing,1000);
        healing.actor.attacking=false; healing.mob.hp=80;
        healingHunt.Frame(healing,1250);
        healing.actor.attacking=false; healing.mob.hp=90;
        healingHunt.Frame(healing,1500);
        Check(healingHunt.Running() && healingHunt.Target()==healing.mob.key,
            "same-incarnation healing keeps target");
        Check(healing.attacks==3,"healing target remains attackable");
        healing.actor.attacking=false;
        healingHunt.Frame(healing,16250);
        Check(!healingHunt.Running() && strcmp(healingHunt.Status(),"no-damage-progress")==0,
            "healing does not fake damage progress");
        const Key healingLease = healingHunt.Actor();
        healing.actor.attacking=false; healing.mob.hp=100; healing.mob.inRange=true;
        Check(healingHunt.Restart(healing,200,22000),"stopped encounter can recover safely");
        Check(healingHunt.Running() && healingHunt.Actor()==healingLease && healingHunt.Radius()==200,
            "recovery retains actor generation and accepts configured radius");
        Check(strcmp(healingHunt.Status(),"searching")==0,"recovery returns to search state");
        Check(healingHunt.Stop(healing),"recovered encounter can stop normally");
        World world; Hunt hunt;
        world.mob.inRange=true;
        Check(hunt.Start(world,1,2,150,0),"stop reconciliation start");
        hunt.Frame(world,0); world.cancelOK=false;
        Check(!hunt.Stop(world) && hunt.Bound() && !hunt.Running(),"unconfirmed stop retains lease");
        Check(!hunt.Start(world,3,4,150,1),"cannot bind new actor during uncertain stop");
        world.cancelOK=true;
        Check(hunt.Stop(world) && !world.actor.attacking,"retry stop cancels actual pending hit");
        Check(hunt.Start(world,1,2,150,10),"restart after reconciliation");
        hunt.Forget();
        Check(!hunt.Bound() && !hunt.Running(),"lifecycle detaches before ID reuse");
    }
    void ChaseDamagePhases()
    {
        World world; Hunt hunt;
        world.mob.inRange=true;
        Check(hunt.Start(world,1,2,150,1000),"next-mob regression start");
        hunt.Frame(world,1000);
        world.mob.hp=0; world.mob.alive=false;
        hunt.Frame(world,1250);
        Check(hunt.ObservedDefeats()==1 && !hunt.Target().Valid(),"first mob released after observed death");
        world.mob.key=MobKey(1,1); world.mob.position=Point(100,0,0);
        world.mob.hp=100; world.mob.alive=true; world.mob.inRange=false;
        hunt.Frame(world,2250);
        for(UInt32 t=3250;t<=22250;t+=1000)
        {
            world.actor.position.x+=1.0f;
            hunt.Frame(world,t);
            Check(hunt.Running() && world.attacks==1 && world.actor.pathActive,
                "next-mob walking beyond 15 seconds is not ineffective combat");
        }
        world.actor.attacking=false; world.mob.inRange=true;
        hunt.Frame(world,22500);
        Check(hunt.Running() && world.attacks==2 && !world.actor.pathActive,
            "first attack after long chase cancels path and starts combat");
        for(UInt32 t=23500;t<=36500;t+=1000)
        {
            world.actor.attacking=false;
            hunt.Frame(world,t);
            Check(hunt.Running(),"combat gets its own 15-second damage window");
        }
        world.actor.attacking=false;
        hunt.Frame(world,37500);
        Check(!hunt.Running() && strcmp(hunt.Status(),"no-damage-progress")==0,
            "repeated accepted swings cannot reset damage watchdog");
        Check(hunt.ObservedDefeats()==1 && !world.actor.attacking && !world.actor.pathActive,
            "damage timeout cancels actions without fabricating deaths");

        World chase; Hunt chasing;
        Check(chasing.Start(chase,1,2,150,0),"continuous chase bound start");
        chasing.Frame(chase,0);
        for(UInt32 t=1000;t<45000;t+=1000)
        {
            chase.actor.position.x+=1.0f;
            chase.actor.pathActive=false; // A completed short path must not renew the chase deadline.
            chasing.Frame(chase,t);
            Check(chasing.Running() && chase.actor.pathActive,"progressing reissued chase stays active before deadline");
        }
        chase.actor.position.x+=1.0f;
        chasing.Frame(chase,45000);
        Check(!chasing.Running() && strcmp(chasing.Status(),"chase-timeout")==0,
            "reissued paths retain 45-second chase bound");
        Check(chase.attacks==0 && !chase.actor.pathActive,"chase timeout never attacks or leaks path");

        World fleeing; Hunt pursuit;
        fleeing.mob.inRange=true;
        Check(pursuit.Start(fleeing,1,2,150,0),"re-chase phase start");
        pursuit.Frame(fleeing,0);
        fleeing.actor.attacking=false; fleeing.mob.inRange=false;
        pursuit.Frame(fleeing,14000);
        for(UInt32 t=15000;t<=34000;t+=1000)
        {
            fleeing.actor.position.x+=1.0f;
            pursuit.Frame(fleeing,t);
            Check(pursuit.Running() && fleeing.attacks==1,"time pursuing escaped target is not damage time");
        }
        fleeing.mob.inRange=true;
        pursuit.Frame(fleeing,34250);
        Check(pursuit.Running() && fleeing.attacks==2,"re-entry starts a new combat window");
        pursuit.Frame(fleeing,49000);
        Check(pursuit.Running(),"fresh combat window survives just below 15 seconds");
        pursuit.Frame(fleeing,49250);
        Check(!pursuit.Running() && strcmp(pursuit.Status(),"no-damage-progress")==0,
            "re-entry still enforces ineffective combat timeout");

        World bounded; Hunt encounter;
        bounded.mob.inRange=true;
        Check(encounter.Start(bounded,1,2,150,0),"overall phase-switch bound start");
        encounter.Frame(bounded,0);
        bounded.actor.attacking=false; bounded.mob.inRange=false;
        encounter.Frame(bounded,14000);
        for(UInt32 t=15000;t<=57000;t+=1000)
        {
            bounded.actor.position.x+=1.0f;
            encounter.Frame(bounded,t);
            Check(encounter.Running(),"bounded moving chase before late first re-entry");
        }
        bounded.mob.inRange=true;
        encounter.Frame(bounded,58000);
        Check(encounter.Running() && bounded.attacks==2,"late combat re-entry accepted before overall bound");
        encounter.Frame(bounded,60000);
        Check(!encounter.Running() && strcmp(encounter.Status(),"target-timeout")==0,
            "phase changes cannot extend 60-second encounter bound");
    }
    void HitGuards()
    {
        World world; Hunt hunt;
        world.mob.inRange=true;
        Check(hunt.Start(world,1,2,150,0),"hit-policy start");
        hunt.Frame(world,0);
        Check(hunt.AllowsHit(world.actor,world.mob),"legitimate hit permitted");
        for(int test=0; test<17; ++test)
        {
            HuntActor actor=world.actor; HuntMob mob=world.mob;
            if(test==0) actor.allowed=false;
            if(test==1) actor.alive=false;
            if(test==2) actor.healthPercent=29;
            if(test==3) actor.healthPercent=101;
            if(test==4) actor.busy=true;
            if(test==5) actor.map=2;
            if(test==6) actor.position=Point(151,0,0);
            if(test==7) actor.position=Point(0,1.0e20f,0);
            if(test==8) ++mob.key.generation;
            if(test==9) ++mob.key.id;
            if(test==10) mob.alive=false;
            if(test==11) mob.hp=0;
            if(test==12) mob.eligible=false;
            if(test==13) mob.visible=false;
            if(test==14) mob.inRange=false;
            if(test==15) mob.position=Point(151,0,0);
            if(test==16) mob.position=Point(0,1.0e20f,0);
            Check(!hunt.AllowsHit(actor,mob),"actual-hit safety guard");
        }
        world.cancelOK=false;
        Check(!hunt.Stop(world),"uncertain stop before hit");
        Check(!hunt.AllowsHit(world.actor,world.mob),"no hit even if stop cannot be confirmed");
        world.cancelOK=true; Check(hunt.Stop(world),"stop acknowledged");
        Check(!hunt.AllowsHit(world.actor,world.mob),"no hit after binding released");

        for(int test=0; test<7; ++test)
        {
            World candidate; Hunt brain;
            Check(brain.Start(candidate,1,2,150,0),"candidate guard start");
            if(test==0) candidate.mob.key.generation=0;
            if(test==1) candidate.mob.hp=0;
            if(test==2) candidate.mob.alive=false;
            if(test==3) candidate.mob.eligible=false;
            if(test==4) candidate.mob.visible=false;
            if(test==5) candidate.mob.position=Point(151,0,0);
            if(test==6) candidate.mob.position=Point(0,1.0e20f,0);
            brain.Frame(candidate,0);
            Check(!brain.Running() && candidate.moves+candidate.attacks==0,"malformed candidate cannot act");
        }
    }
    void ShockAndWrap()
    {
        World world; Hunt hunt;
        world.mob.inRange=true;
        Check(hunt.Start(world,1,2,150,0xFFFFFF00U),"tick wrap start");
        hunt.Frame(world,0xFFFFFF00U);
        const UInt32 attacks=world.attacks;
        hunt.Frame(world,0x00000000U);
        Check(hunt.Running() && world.attacks==attacks,"wrap is not timeout or overlapping swing");
        world.actor.busy=true;
        hunt.Frame(world,0x00000100U);
        Check(hunt.Running() && world.attacks==attacks,"shock waits without new actions");
        world.actor.busy=false; world.actor.attacking=false; world.mob.hp=90;
        hunt.Frame(world,0x00000200U);
        Check(hunt.Running() && world.attacks==attacks+1,"resume after shock animation");
        world.actor.busy=true;
        hunt.Frame(world,0x00000300U);
        hunt.Frame(world,0x00002A10U);
        Check(!hunt.Running(),"permanent busy state bounded");
    }
    void NaturalMotion()
    {
        UInt32 runners=0,walkers=0;
        for(UInt32 charID=1;charID<=64;++charID)
        {
            World world; Hunt hunt;
            world.mob.inRange=false; world.mob.position=Point(10,0,0);
            Check(hunt.Start(world,charID,1000+charID,150,0),"gait actor starts");
            hunt.Frame(world,0);
            Check(world.moves==1,"gait actor starts one bounded path");
            if(world.lastRun) ++runners; else ++walkers;
        }
        Check(runners>0 && walkers>0,"nearby actors have deterministic mixed walk/run personalities");

        World farWorld; Hunt farHunt;
        farWorld.mob.inRange=false; farWorld.mob.position=Point(40,0,0);
        Check(farHunt.Start(farWorld,99,199,150,0),"far gait starts");
        farHunt.Frame(farWorld,0);
        Check(farWorld.lastRun,"far target always uses run gait");

        World restWorld; Hunt restHunt;
        restWorld.mob.inRange=true;
        Check(restHunt.Start(restWorld,7,17,150,0),"post-combat pause starts");
        restHunt.Frame(restWorld,0);
        restWorld.actor.attacking=false; restWorld.actor.position=Point(9,0,0);
        restWorld.mob.alive=false; restWorld.mob.hp=0;
        restHunt.Frame(restWorld,250);
        Check(strcmp(restHunt.Status(),"pausing")==0 && !restHunt.Target().Valid(),
            "observed death enters a visible human-like pause");
        Check(restHunt.Home().DistanceSquared(restWorld.actor.position)==0,
            "post-combat patrol anchor follows the actor to roam across the map");
        const UInt32 searches=restWorld.searches;
        restHunt.Frame(restWorld,499);
        Check(restWorld.searches==searches,"post-combat pause does not issue an early search");
    }
}
int main()
{
    Cycle(); AttackRetry(); StartGuards(); Safety(); Failures(); ChaseDamagePhases(); HitGuards(); ShockAndWrap(); NaturalMotion();
    printf("Ran Life Hunt: PASS (%u checks, 100 mock encounters, pointer size %u)\n",checks,unsigned(sizeof(void*)));
    return 0;
}
