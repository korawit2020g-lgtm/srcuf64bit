#include "RanLifeHunterStateField.h"
#include "RanLifeGMEvent.h"
#include "RanLifeSupplyField.h"
#include "../../../Lib_Network/s_CRanLifeVirtualMsg.h"
namespace RanLife
{
    namespace HunterStateDetail
    {
        struct Runtime
        {
            const GLChar* actor;DWORD gaea,generation,lastAttempt,map,desiredMap,level,flags;
            char lease[37];bool attempted,sent;
            Runtime():actor(NULL),gaea(GAEAID_NULL),generation(0),lastAttempt(0),
                map(0),desiredMap(0),level(0),flags(0),attempted(false),sent(false){lease[0]=0;}
        };
        static Runtime states[450];
        inline bool Identity(const GLChar& actor)
        {return actor.IsRanLifePersistent() && actor.GetRanLifeUserNum()>=20050 &&
            actor.GetRanLifeUserNum()<=20499 && actor.GetRanLifeUserNum()==actor.m_dwCharID &&
            actor.GetRanLifeLeaseToken() && strlen(actor.GetRanLifeLeaseToken())==36;}
        inline bool Matches(const Runtime& state,const GLChar& actor)
        {return state.actor==&actor && state.gaea==actor.m_dwGaeaID &&
            !strcmp(state.lease,actor.GetRanLifeLeaseToken());}
    }
    void BindHunterFieldState(GLGaeaServer& field,GLChar& actor,unsigned long generation)
    {
        if(!generation || !HunterStateDetail::Identity(actor) ||
            field.GetCharID(actor.m_dwCharID)!=&actor || field.GetChar(actor.m_dwGaeaID)!=&actor)return;
        HunterStateDetail::Runtime& state=HunterStateDetail::states[actor.GetRanLifeUserNum()-20050];
        if(!HunterStateDetail::Matches(state,actor) || state.generation!=generation)
        {
            state=HunterStateDetail::Runtime();state.actor=&actor;state.gaea=actor.m_dwGaeaID;
            state.generation=generation;StringCchCopyA(state.lease,37,actor.GetRanLifeLeaseToken());
        }
        // An authenticated readiness probe also requests a fresh snapshot.
        // Agent-only restart can reuse a numeric session generation while
        // this Field process retains its actor and last sent values.
        state.sent=false;state.attempted=false;
    }
    unsigned long HunterFieldStateGeneration(const GLChar& actor)
    {
        if(!HunterStateDetail::Identity(actor))return 0;
        const HunterStateDetail::Runtime& state=HunterStateDetail::states[actor.GetRanLifeUserNum()-20050];
        return HunterStateDetail::Matches(state,actor)?state.generation:0;
    }
    bool HasHunterFieldStateBinding(const GLChar& actor)
    {
        return HunterFieldStateGeneration(actor)!=0;
    }
    void PublishHunterFieldState(GLGaeaServer& field,GLChar& actor,unsigned long now)
    {
        if(!HasHunterFieldStateBinding(actor))return;
        HunterStateDetail::Runtime& state=HunterStateDetail::states[actor.GetRanLifeUserNum()-20050];
        const HuntDeployment* deployed=field.GetRanLifeDeployment(actor.GetRanLifeUserNum());
        const DWORD flags=HunterSupplyVisitFlags(actor);
        const bool structural=state.sent && deployed && (state.map!=actor.m_sMapID.dwID ||
            state.desiredMap!=deployed->map || state.flags!=flags);
        if(!structural && state.attempted && DWORD(now-state.lastAttempt)<1000)return;
        state.attempted=true;state.lastAttempt=now;
        if(!deployed || !deployed->active || actor.m_wLevel<1 || actor.m_wLevel>RanLifeGm::EVENT_MAX_LEVEL ||
            field.GetCharID(actor.m_dwCharID)!=&actor || field.GetChar(actor.m_dwGaeaID)!=&actor ||
            field.GetByMapID(actor.m_sMapID)!=actor.m_pLandMan)return;
        if(state.sent && state.map==actor.m_sMapID.dwID && state.desiredMap==deployed->map &&
            state.level==actor.m_wLevel && state.flags==flags)return;
        SRANLIFE_DBDESIRED desired;COdbcManager* db=COdbcManager::GetInstance();
        if(!db || db->GetRanLifeDesiredState(actor.GetRanLifeUserNum(),desired)!=DB_OK ||
            !desired.bActive || desired.dwMode!=MODE_HUNT || desired.dwCharNum!=actor.m_dwCharID ||
            desired.dwMapID!=deployed->map || desired.dwFieldServerID!=field.GetFieldSvrID() ||
            desired.dwChannel!=DWORD(field.GetServerChannel()) || desired.llRevision<=0 ||
            (actor.m_sMapID.dwID!=desired.dwMapID &&
                !HunterSupplyMatchesDesired(actor,desired.dwMapID,AdmissionRevision(desired.llRevision)) &&
                !(GMEventFieldDesiredMatches(field,actor,desired.dwMapID,desired.dwRadius,desired.llRevision) &&
                    GMEventFieldReadyProof(field,actor,state.generation))))return;
        SRANLIFE_FIELD_STATE message;message.dwUserNum=actor.GetRanLifeUserNum();message.dwCharNum=actor.m_dwCharID;
        message.dwGeneration=state.generation;message.dwFieldServerID=field.GetFieldSvrID();
        message.dwChannel=DWORD(field.GetServerChannel());message.dwFieldSlot=actor.m_dwGaeaID;
        message.dwDesiredMapID=desired.dwMapID;message.dwMapID=actor.m_sMapID.dwID;
        message.dwLevel=actor.m_wLevel;message.dwFlags=flags;
        message.dwRevisionLow=DWORD(desired.llRevision);message.dwRevisionHigh=DWORD(ULONGLONG(desired.llRevision)>>32);
        field.SENDTOAGENT((LPVOID)&message);
        state.map=message.dwMapID;state.desiredMap=message.dwDesiredMapID;state.level=message.dwLevel;
        state.flags=message.dwFlags;state.sent=true;
    }
}
