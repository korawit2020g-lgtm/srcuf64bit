#include <map>
#include <stdio.h>
#include <stdlib.h>
typedef unsigned int DWORD;
const DWORD GAEAID_NULL=0xFFFFFFFFU;
enum { CROW_PC=1, CROW_MOB=2 };
struct STARGETID
{
    int emCrow; DWORD dwID;
    STARGETID(int crow=CROW_PC,DWORD id=GAEAID_NULL):emCrow(crow),dwID(id){}
};
struct SDAMAGELOG
{
    DWORD dwGaeaID,dwUserID;
    SDAMAGELOG(DWORD actor=0,DWORD user=0):dwGaeaID(actor),dwUserID(user){}
};
typedef std::map<DWORD,SDAMAGELOG> DAMAGELOG;
typedef DAMAGELOG::iterator DAMAGELOG_ITER;
struct GLChar
{
    bool ai,persistent;
    explicit GLChar(bool value,bool saved=false):ai(value),persistent(saved){}
    bool IsServerAI()const{return ai;}
    bool IsRanLifePersistent()const{return ai&&persistent;}
};
typedef GLChar* PGLCHAR;
struct GLGaeaServer
{
    std::map<DWORD,PGLCHAR> actors;
    static GLGaeaServer& GetInstance(){static GLGaeaServer field;return field;}
    PGLCHAR GetChar(DWORD id)
    { std::map<DWORD,PGLCHAR>::iterator i=actors.find(id); return i==actors.end()?NULL:i->second; }
};
struct GLCrow
{
    STARGETID m_sAssault;
    DAMAGELOG m_cDamageLog,m_cSummonDamageLog,m_cDamageLogParty;
    unsigned int downstreamCalls;
    GLCrow():downstreamCalls(0){}
    void GenerateReward();
    void GenerateReward_20060417(){++downstreamCalls;}
};
#include "RanLifeRewardUnderTest.inc"
namespace
{
    unsigned int checks=0;
    void Check(bool value,const char* label)
    {++checks;if(!value){fprintf(stderr,"FAIL: %s\n",label);exit(1);}}
    void AddTransientAI(GLCrow& mob)
    { mob.m_cDamageLog[900]=SDAMAGELOG(900,0xF0000000U); mob.m_sAssault=STARGETID(CROW_PC,900); }
    void AddPersistentAI(GLCrow& mob)
    { mob.m_cDamageLog[901]=SDAMAGELOG(901,1500000000U); mob.m_sAssault=STARGETID(CROW_PC,901); }
    void AddHuman(GLCrow& mob)
    { mob.m_cDamageLog[1]=SDAMAGELOG(1,153); mob.m_sAssault=STARGETID(CROW_PC,1); }
}
int main()
{
    GLChar ai(true),persistentAI(true,true),human(false);
    GLGaeaServer& field=GLGaeaServer::GetInstance();
    field.actors[900]=&ai; field.actors[901]=&persistentAI; field.actors[1]=&human;
    {
        GLCrow mob; AddHuman(mob); mob.GenerateReward();
        Check(mob.downstreamCalls==1,"human reward still dispatches");
        Check(mob.m_cDamageLog.size()==1 && mob.m_sAssault.dwID==1,"human credit unchanged");
    }
    {
        GLCrow mob; AddTransientAI(mob); mob.m_cDamageLogParty[GAEAID_NULL]=SDAMAGELOG(); mob.GenerateReward();
        Check(mob.downstreamCalls==0,"AI-only kill never reaches reward/DB sink");
        Check(mob.m_cDamageLog.empty() && mob.m_cDamageLogParty.empty(),"AI logs cleared");
        Check(mob.m_sAssault.dwID==GAEAID_NULL,"AI last-hit quest/exp credit cleared");
    }
    {
        GLCrow mob; AddTransientAI(mob); field.actors.erase(900); mob.GenerateReward();
        Check(mob.downstreamCalls==0,"despawned AI credit still filtered");
        Check(mob.m_sAssault.dwID==GAEAID_NULL,"despawned AI last-hit cleared");
        field.actors[900]=&ai;
    }
    {
        GLCrow mob; AddHuman(mob); AddTransientAI(mob); mob.GenerateReward();
        Check(mob.downstreamCalls==1 && mob.m_cDamageLog.size()==1,"shared fight keeps human contribution");
        Check(mob.m_cDamageLog.find(900)==mob.m_cDamageLog.end(),"shared fight removes transient ID");
        Check(mob.m_sAssault.dwID==GAEAID_NULL,"shared fight cannot grant AI last-hit credit");
    }
    {
        GLCrow mob; AddTransientAI(mob); AddHuman(mob); mob.GenerateReward();
        Check(mob.downstreamCalls==1 && mob.m_sAssault.dwID==1,"human last hit preserved");
    }
    {
        GLCrow mob; mob.m_sAssault=STARGETID(CROW_PC,900); mob.GenerateReward();
        Check(mob.downstreamCalls==0,"AI zero-damage/no-log last hit is also suppressed");
        Check(mob.m_sAssault.dwID==GAEAID_NULL,"zero-damage AI credit cleared");
    }
    {
        GLCrow mob; mob.GenerateReward();
        Check(mob.downstreamCalls==1,"non-AI empty-log behavior preserved");
    }
    {
        GLCrow mob; AddTransientAI(mob); mob.m_cSummonDamageLog[5]=SDAMAGELOG(5,153); mob.GenerateReward();
        Check(mob.downstreamCalls==1 && mob.m_cSummonDamageLog.size()==1,"human summon contribution preserved");
    }
    {
        GLCrow mob; mob.m_cDamageLog[1]=SDAMAGELOG(1,0xEFFFFFFFU); mob.GenerateReward();
        Check(mob.downstreamCalls==1 && mob.m_cDamageLog.size()==1,"non-reserved user range not filtered");
    }
    {
        GLCrow mob; AddPersistentAI(mob); mob.GenerateReward();
        Check(mob.downstreamCalls==1,"persistent Ran Life kill reaches normal reward pipeline");
        Check(mob.m_cDamageLog.size()==1 && mob.m_sAssault.dwID==901,
            "persistent Ran Life damage and last-hit credit preserved");
    }
    printf("Ran Life Reward Guard: PASS (%u checks, exact production entry, mock downstream only)\n",checks);
    return 0;
}
