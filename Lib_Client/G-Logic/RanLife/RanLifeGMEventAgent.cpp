#include "stdafx.h"
#include "RanLifeGMEvent.h"
#include "RanLifeGMEventPolicy.h"
#include "RanLifeVirtualSession.h"
#include "../../../Lib_Network/s_COdbcManager.h"
#include "../GLAgentServer.h"
#include "../GLPVPTyrannyAgent.h"
#include "../GLPVPSchoolWarsAgent.h"
#include "../GLPVPCaptureTheFlagAgent.h"
#include "../GLPVPEmperiumAgent.h"
#include <stdio.h>
namespace RanLife
{
namespace GMEventAgentDetail
{
    using namespace RanLifeGmEvent;
    struct Plan
    {
        DWORD map,homeMap,homeRadius,exitTick,operation; LONGLONG homeRevision;
        VirtualSessionKey key; bool owned,participated,exitPending,wasEnrolled;
        Plan():map(0),homeMap(0),homeRadius(0),exitTick(0),operation(0),homeRevision(0),owned(false),participated(false),exitPending(false),wasEnrolled(false){}
    };
    Plan plans[450];
    Event Resolve(DWORD map)
    {
        GLPVPTyrannyAgent& t=GLPVPTyrannyAgent::GetInstance();
        GLPVPSchoolWarsAgent& s=GLPVPSchoolWarsAgent::GetInstance();
        GLPVPCaptureTheFlagAgent& c=GLPVPCaptureTheFlagAgent::GetInstance();
        GLPVPEmperiumAgent& e=GLPVPEmperiumAgent::GetInstance();
        if(!t.m_vecSchedule.empty() && t.m_sMap.dwID==map)return TYRANNY;
        if(!s.m_vecSchedule.empty() && s.m_sMap.dwID==map)return SCHOOL_WARS;
        if(!c.m_vecSchedule.empty() && c.m_sMap.dwID==map)return CAPTURE_FLAG;
        if(!e.m_vecSchedule.empty() && e.m_sMap.dwID==map)return EMPERIUM;
        return EVENT_NONE;
    }
    bool Registration(Event e)
    {
        switch(e){case TYRANNY:return GLPVPTyrannyAgent::GetInstance().IsRegister();
        case SCHOOL_WARS:return GLPVPSchoolWarsAgent::GetInstance().IsRegister();
        case CAPTURE_FLAG:return GLPVPCaptureTheFlagAgent::GetInstance().IsRegister();
        case EMPERIUM:return GLPVPEmperiumAgent::GetInstance().IsRegister();default:return false;}
    }
    bool Battle(Event e)
    {
        switch(e){case TYRANNY:return GLPVPTyrannyAgent::GetInstance().IsBattle();
        case SCHOOL_WARS:return GLPVPSchoolWarsAgent::GetInstance().IsBattle();
        case CAPTURE_FLAG:return GLPVPCaptureTheFlagAgent::GetInstance().IsBattle();
        case EMPERIUM:return GLPVPEmperiumAgent::GetInstance().IsBattle();default:return false;}
    }
    bool Ended(Event e)
    {
        switch(e){case TYRANNY:return GLPVPTyrannyAgent::GetInstance().IsEnded();
        case SCHOOL_WARS:return GLPVPSchoolWarsAgent::GetInstance().IsEnded();
        case CAPTURE_FLAG:return GLPVPCaptureTheFlagAgent::GetInstance().IsEnded();
        case EMPERIUM:return GLPVPEmperiumAgent::GetInstance().IsEnded();default:return false;}
    }
    bool Enrolled(Event e,DWORD id)
    {
        switch(e){case TYRANNY:return GLPVPTyrannyAgent::GetInstance().PlayerDataGet(id)!=NULL || GLPVPTyrannyAgent::GetInstance().PlayerQueueGet(id)!=NULL;
        case SCHOOL_WARS:return GLPVPSchoolWarsAgent::GetInstance().PlayerDataGet(id)!=NULL || GLPVPSchoolWarsAgent::GetInstance().PlayerQueueGet(id)!=NULL;
        case CAPTURE_FLAG:return GLPVPCaptureTheFlagAgent::GetInstance().PlayerDataGet(id)!=NULL;
        case EMPERIUM:return GLPVPEmperiumAgent::GetInstance().PlayerDataGet(id)!=NULL || GLPVPEmperiumAgent::GetInstance().PlayerQueueGet(id)!=NULL;default:return false;}
    }
    void Cancel(Event e,DWORD id)
    {
        // Native cancellation is REGISTER-only. During battle STOP only stops
        // the AI controller; native membership/rewards/exit remain native-owned.
        switch(e){case TYRANNY:GLPVPTyrannyAgent::GetInstance().RequestPlayerCancelRegister(id);break;
        case SCHOOL_WARS:GLPVPSchoolWarsAgent::GetInstance().RequestPlayerCancelRegister(id);break;
        case CAPTURE_FLAG:GLPVPCaptureTheFlagAgent::GetInstance().RequestPlayerCancelRegister(id);break;
        case EMPERIUM:GLPVPEmperiumAgent::GetInstance().RequestPlayerCancelRegister(id);break;default:break;}
    }
    GLCharAG* Ready(const VirtualSessionRegistry& registry,GLCharAG& admin,DWORD user,Event event)
    {
        const VirtualSessionRecord* record=registry.FindByUser(user);
        GLCharAG* actor=GLAgentServer::GetInstance().GetCharID(user);
        if(!record || !record->key.IsValid() || !record->IsReady() || !record->IsOnline() ||
            record->state!=VIRTUAL_READY || record->identity.userId!=user || record->identity.charId!=user ||
            !record->binding.IsAgentBound() || !record->binding.IsFieldBound() || !actor ||
            actor->m_dwUserID!=user || actor->m_dwCharID!=user ||
            actor->m_dwClientID!=record->binding.agentClientSlot || actor->m_dwGaeaID!=record->binding.agentGaeaId ||
            actor->m_dwCurFieldSvr!=record->binding.fieldServerId || actor->m_dwCurFieldSvr!=admin.m_dwCurFieldSvr ||
            actor->m_nChannel!=0 || admin.m_nChannel!=0 || actor->m_wSchool>=3)return NULL;
        if(Battle(event) && event==SCHOOL_WARS && !GLPVPSchoolWarsAgent::GetInstance().PlayerDataGet(user))return NULL;
        if(Battle(event) && event==CAPTURE_FLAG && !GLPVPCaptureTheFlagAgent::GetInstance().PlayerDataGet(user))return NULL;
        for(int other=TYRANNY;other<=EMPERIUM;++other)
            if(other!=event && Enrolled(Event(other),user))return NULL;
        GLAGLandMan* current=GLAgentServer::GetInstance().GetByMapID(actor->m_sCurMapID);
        if(!current || current->IsInstantMap())return NULL;
        if((event==TYRANNY || event==EMPERIUM) &&
            (actor->m_dwGuild==CLUB_NULL || !GLAgentServer::GetInstance().GetClubMan().GetClub(actor->m_dwGuild)))return NULL;
        if(event==TYRANNY && actor->m_wLevel<GLPVPTyrannyAgent::GetInstance().m_wLevelReq)return NULL;
        if(event==SCHOOL_WARS && (actor->m_wLevel<GLPVPSchoolWarsAgent::GetInstance().m_wLevelReq ||
            actor->m_llContributionPoint<GLPVPSchoolWarsAgent::GetInstance().m_llContriReq))return NULL;
        if(event==CAPTURE_FLAG && (actor->m_wLevel<GLPVPCaptureTheFlagAgent::GetInstance().m_wLevelReq ||
            actor->m_llContributionPoint<GLPVPCaptureTheFlagAgent::GetInstance().m_llContributionReq))return NULL;
        if(event==EMPERIUM && actor->m_wLevel<GLPVPEmperiumAgent::GetInstance().m_wLevelReq)return NULL;
        return actor;
    }
    bool Capacity(Event e,const DWORD* users,DWORD count)
    {
        if(e==CAPTURE_FLAG)
        {
            GLPVPCaptureTheFlagAgent& c=GLPVPCaptureTheFlagAgent::GetInstance();
            size_t a=c.m_mapPlayerDataA.size(),b=c.m_mapPlayerDataB.size();
            for(DWORD i=0;i<count;++i)if(!Enrolled(e,users[i])){if(a<=b)++a;else ++b;}
            return a<=c.m_wPlayerLimit && b<=c.m_wPlayerLimit;
        }
        if(!Battle(e))return true; // Native register queues own normal overflow.
        size_t size[3]={0,0,0};DWORD limit=0;
        if(e==TYRANNY){GLPVPTyrannyAgent& c=GLPVPTyrannyAgent::GetInstance();
            size[0]=c.m_mapPlayerDataSG.size();size[1]=c.m_mapPlayerDataMP.size();size[2]=c.m_mapPlayerDataPHX.size();limit=c.m_wPlayerLimit;}
        if(e==EMPERIUM){GLPVPEmperiumAgent& c=GLPVPEmperiumAgent::GetInstance();
            size[0]=c.m_mapPlayerDataSG.size();size[1]=c.m_mapPlayerDataMP.size();size[2]=c.m_mapPlayerDataPHX.size();limit=c.m_wPlayerLimit;}
        for(DWORD i=0;i<count;++i)if(!Enrolled(e,users[i]))
        {GLCharAG* actor=GLAgentServer::GetInstance().GetCharID(users[i]);if(!actor || actor->m_wSchool>=3)return false;++size[actor->m_wSchool];}
        return size[0]<=limit && size[1]<=limit && size[2]<=limit;
    }
    void Register(Event e,GLCharAG& actor)
    {
        if(Enrolled(e,actor.m_dwCharID))return;
        switch(e)
        {
        case TYRANNY:GLPVPTyrannyAgent::GetInstance().RequestPlayerRegister(actor.m_dwCharID,actor.m_wLevel,TRUE);break;
        case SCHOOL_WARS:GLPVPSchoolWarsAgent::GetInstance().RequestPlayerRegister(actor.m_dwCharID,actor.m_wLevel,actor.m_llContributionPoint,TRUE);break;
        case CAPTURE_FLAG:{GLPVPCaptureTheFlagAgent& c=GLPVPCaptureTheFlagAgent::GetInstance();
            const WORD team=c.m_mapPlayerDataA.size()<=c.m_mapPlayerDataB.size()?CAPTURE_THE_FLAG_TEAM_A:CAPTURE_THE_FLAG_TEAM_B;
            c.RequestPlayerRegister(actor.m_dwCharID,actor.m_wLevel,actor.m_llContributionPoint,TRUE,team);break;}
        case EMPERIUM:GLPVPEmperiumAgent::GetInstance().RequestPlayerRegister(actor.m_dwCharID,actor.m_wLevel,TRUE);break;
        default:break;
        }
    }
    void Rejoin(Event e,DWORD id)
    {
        if(e==TYRANNY)GLPVPTyrannyAgent::GetInstance().PlayerRejoinBattle(id);
        else if(e==EMPERIUM)GLPVPEmperiumAgent::GetInstance().PlayerRejoinBattle(id);
    }
    bool Report(char* out,size_t size,const char* text)
    {if(out && size){_snprintf(out,size-1,"%s",text);out[size-1]=0;}return false;}
}
bool GMEventAgentOwns(const VirtualSessionRegistry& registry,DWORD user)
{
    using namespace GMEventAgentDetail;
    if(user<20050 || user>20499)return false;
    Plan& plan=plans[user-20050];const VirtualSessionRecord* record=registry.FindByUser(user);
    if(!plan.owned || !record || record->key!=plan.key || !record->IsOnline())return false;
    GLCharAG* actor=GLAgentServer::GetInstance().GetCharID(user);
    if(!actor || actor->m_dwUserID!=user || actor->m_dwCharID!=user ||
        actor->m_dwGaeaID!=record->binding.agentGaeaId || actor->m_dwClientID!=record->binding.agentClientSlot ||
        actor->m_dwCurFieldSvr!=record->binding.fieldServerId || actor->m_nChannel!=0)return false;
    const Event event=Resolve(plan.map);
    bool reward=false;
    switch(event){case TYRANNY:reward=GLPVPTyrannyAgent::GetInstance().IsReward();break;
    case SCHOOL_WARS:reward=GLPVPSchoolWarsAgent::GetInstance().IsReward();break;
    case CAPTURE_FLAG:reward=GLPVPCaptureTheFlagAgent::GetInstance().IsReward();break;
    case EMPERIUM:reward=GLPVPEmperiumAgent::GetInstance().IsReward();break;default:break;}
    if(Enrolled(event,user) && (Registration(event) || Battle(event) || reward))
    {
        if(actor->m_sCurMapID.dwID==plan.map && (Battle(event) || reward))plan.participated=true;
        return true;
    }
    // Native ENDED clears participant tables before its 0.2-second-per-player
    // exit queue (300-second native deadline). Preserve this exact old lease's
    // map proof while the native queue drains; never exempt another map/round.
    if(Ended(event) && actor->m_sCurMapID.dwID==plan.map && plan.participated)
    {
        const DWORD now=GetTickCount();if(!plan.exitPending){plan.exitPending=true;plan.exitTick=now;}
        return DWORD(now-plan.exitTick)<330000U;
    }
    return false;
}
bool GMEventAgentMapMatches(const VirtualSessionRegistry& registry,DWORD user,DWORD proposedMap)
{
    if(user<20050 || user>20499 || GMEventAgentDetail::plans[user-20050].map!=proposedMap || !GMEventAgentOwns(registry,user))return false;
    // The authenticated Field snapshot can precede native recall feedback, so
    // proposedMap is not required to equal the Agent's older cached map yet.
    GMEventAgentDetail::Plan& plan=GMEventAgentDetail::plans[user-20050];
    const GMEventAgentDetail::Event event=GMEventAgentDetail::Resolve(plan.map);
    if(GMEventAgentDetail::Battle(event))plan.participated=true;
    return true;
}
bool GMEventAgentDesiredMatches(const VirtualSessionRegistry& registry,DWORD user,DWORD map,DWORD radius,LONGLONG revision)
{
    if(!GMEventAgentOwns(registry,user))return false;
    const GMEventAgentDetail::Plan& plan=GMEventAgentDetail::plans[user-20050];
    return revision>0 && plan.homeMap==map && plan.homeRadius==radius && plan.homeRevision==revision;
}
bool GMEventAgentPreflight(CAgentServer&,const VirtualSessionRegistry& registry,GLCharAG* admin,
    DWORD action,DWORD map,DWORD count,DWORD kind,char* report,size_t reportSize,DWORD* firstIdentity,
    DWORD* generations,DWORD operation)
{
    using namespace GMEventAgentDetail;
    if(firstIdentity)*firstIdentity=0;
    const bool profiled=action==RanLifeGm::ACTION_EVENT_PLAN;
    const bool order=action==RanLifeGm::ACTION_EVENT_ORDER;
    if(!admin || !RanLifeGm::IsEvent(action) || !RanLifeGm::Valid(action,map,count,kind) ||
        (profiled && (!generations || !operation)))
        return Report(report,reportSize,"event invalid arguments");
    const Event event=Resolve(map);
    if(event==EVENT_NONE)return Report(report,reportSize,"event blocked: map is not a configured scheduled native event");
    SNATIVEID destination;destination.dwID=map;
    GLAGLandMan* destinationLand=GLAgentServer::GetInstance().GetByMapID(destination);
    if(!destinationLand || destinationLand->IsInstantMap() ||
        GLAgentServer::GetInstance().GetFieldServer(destination)!=admin->m_dwCurFieldSvr)
        return Report(report,reportSize,"event blocked: destination must be native and on the GM/current AI Field");
    if((profiled || order) && !ProfileTarget(event,RanLifeGm::EventTarget(kind)))
        return Report(report,reportSize,"event blocked: tower requires Tyranny; crystal requires Emperium");
    if(order && !Registration(event) && !Battle(event))
        return Report(report,reportSize,"event order blocked: native event is not registering or in battle");
    if(!Start(action))
    {
        DWORD owned=0;
        for(DWORD user=20050;user<=20499;++user)
        {
            Plan& plan=plans[user-20050];const VirtualSessionRecord* record=registry.FindByUser(user);
            if(!plan.owned || plan.map!=map || !record || record->key!=plan.key)continue;
            ++owned;
            if(action==RanLifeGm::ACTION_EVENT_STOP && Registration(event))
            {Cancel(event,user);if(!Enrolled(event,user))plan.owned=false;}
            // BATTLE/REWARD membership remains native-owned after STOP. Keep
            // the exact virtual generation exempt from PvE desired-map repair
            // until native event exit/end; Field owns the paused combat state.
        }
        if(report && reportSize){_snprintf(report,reportSize-1,"event agent map=%u owned=%u register=%u battle=%u",map,owned,Registration(event)?1:0,Battle(event)?1:0);report[reportSize-1]=0;}
        return true;
    }
    if(!Entry(event,Registration(event),Battle(event)) &&
        !(Battle(event) && (event==SCHOOL_WARS || event==CAPTURE_FLAG)))
        return Report(report,reportSize,"event blocked: registration closed; SchoolWars/CTF require REGISTER, no forced late join");
    if(action==RanLifeGm::ACTION_EVENT_OBJECTIVE && !Objective(event,kind))
        return Report(report,reportSize,"objective blocked: native damage objectives are Tyranny tower / Emperium crystal; flags use native interaction");
    DWORD users[RanLifeGm::EVENT_AI_COUNT];
    const DWORD end=RanLifeGm::EVENT_AI_FIRST+RanLifeGm::EVENT_AI_COUNT;
    DWORD selected=0;
    DWORD guild=CLUB_NULL;
    WORD school=0;
    const DWORD leader=RanLifeGm::EventGuildLeader(kind);
    GLCLUB* club=NULL;
    if(leader)
    {
        GLCharAG* master=Ready(registry,*admin,leader,event);
        if(master)club=GLAgentServer::GetInstance().GetClubMan().GetClub(master->m_dwGuild);
        if(!master || !club || !club->IsMaster(leader) || !club->IsMember(leader))
            return Report(report,reportSize,"event guild blocked: enter the online AI guild master's character ID");
        guild=master->m_dwGuild;
        school=master->m_wSchool;
    }
    if(profiled)
    {
        for(DWORD user=RanLifeGm::EVENT_AI_FIRST;user<end && selected<count;++user)
        {
            GLCharAG* actor=Ready(registry,*admin,user,event);
            if(!actor || GMEventAgentOwns(registry,user) ||
                !RanLifeGm::MatchesEventProfile(kind,actor->m_wLevel,actor->m_wSchool) ||
                (club && (actor->m_dwGuild!=guild || actor->m_wSchool!=school || !club->IsMember(user))))continue;
            users[selected]=user;
            if(Capacity(event,users,selected+1))++selected;
        }
        if(selected!=count)
        {
            if(report && reportSize)
            {
                _snprintf(report,reportSize-1,"event plan blocked: ready matching=%u requested=%u; check level/school/guild, event limits and /ranlife_list",selected,count);
                report[reportSize-1]=0;
            }
            return false;
        }
    }
    else
    {
        for(DWORD candidate=RanLifeGm::EVENT_AI_FIRST;Cohort(candidate,count);++candidate)
        {
            bool ready=true;
            for(DWORD i=0;i<count;++i)
            {
                users[i]=candidate+i;
                if(!Ready(registry,*admin,users[i],event) ||
                    (plans[users[i]-RanLifeGm::EVENT_AI_FIRST].operation && GMEventAgentOwns(registry,users[i])))
                {ready=false;break;}
            }
            if(ready && Capacity(event,users,count)){selected=count;break;}
        }
        if(!selected)return Report(report,reportSize,"event blocked: no full contiguous ready same-field/channel0 hunter cohort meeting native level/contribution/guild/capacity rules");
    }
    SRANLIFE_DBDESIRED snapshots[RanLifeGm::EVENT_AI_COUNT];
    COdbcManager* db=COdbcManager::GetInstance();
    for(DWORD i=0;i<count;++i)
    {
        if(!db || db->GetRanLifeDesiredState(users[i],snapshots[i])!=DB_OK || !snapshots[i].bActive ||
            snapshots[i].dwMode!=1 || snapshots[i].dwUserNum!=users[i] || snapshots[i].dwCharNum!=users[i] ||
            snapshots[i].dwFieldServerID!=admin->m_dwCurFieldSvr || snapshots[i].dwChannel!=0 ||
            snapshots[i].dwRadius<50 || snapshots[i].dwRadius>300 || snapshots[i].llRevision<=0)
            return Report(report,reportSize,"event blocked: current durable hunt assignment unavailable or changed");
    }
    bool prior[RanLifeGm::EVENT_AI_COUNT];
    for(DWORD i=0;i<count;++i)prior[i]=Enrolled(event,users[i]);
    for(DWORD i=0;i<count;++i)
    {
        GLCharAG* actor=Ready(registry,*admin,users[i],event);
        if(actor)Register(event,*actor);
        if(!actor || !Enrolled(event,users[i]))
        {
            for(DWORD j=0;j<=i;++j)if(!prior[j])Cancel(event,users[j]);
            return Report(report,reportSize,"event native registration rejected; no forced membership");
        }
    }
    for(DWORD i=0;i<count;++i)
    {
        const DWORD index=users[i]-RanLifeGm::EVENT_AI_FIRST;
        Plan& plan=plans[index];plan=Plan();plan.owned=true;plan.map=map;plan.key=registry.FindByUser(users[i])->key;
        plan.homeMap=snapshots[i].dwMapID;plan.homeRadius=snapshots[i].dwRadius;plan.homeRevision=snapshots[i].llRevision;
        GLCharAG* actor=GLAgentServer::GetInstance().GetCharID(users[i]);
        plan.participated=actor && actor->m_sCurMapID.dwID==map && Battle(event);
        if(profiled)
        {
            generations[index]=plan.key.generation;
            plan.operation=operation;
            plan.wasEnrolled=prior[i];
        }
    }
    if(firstIdentity && !profiled)*firstIdentity=users[0];
    if(report && reportSize)
    {
        _snprintf(report,reportSize-1,"event native-registered=%u first=%u map=%u phase=%s",
            count,users[0],map,Battle(event)?"BATTLE":"REGISTER; waiting native team/spawn");
        report[reportSize-1]=0;
    }
    return true;
}
void GMEventAgentFinishPlan(const VirtualSessionRegistry& registry,DWORD operation,bool accepted)
{
    using namespace GMEventAgentDetail;
    if(!operation)return;
    for(DWORD i=0;i<RanLifeGm::EVENT_AI_COUNT;++i)
    {
        Plan& plan=plans[i];
        if(!plan.owned || plan.operation!=operation)continue;
        plan.operation=0;
        if(accepted)continue;
        const DWORD user=RanLifeGm::EVENT_AI_FIRST+i;
        const VirtualSessionRecord* record=registry.FindByUser(user);
        if(!record || record->key!=plan.key){plan=Plan();continue;}
        const Event event=Resolve(plan.map);
        if(!plan.wasEnrolled && Registration(event))Cancel(event,user);
        // A BATTLE registration belongs to the native event and cannot be undone.
        // Preserve its exact map/exit proof if native admission already succeeded.
        if(!Enrolled(event,user) || Registration(event))plan=Plan();
    }
}

}
