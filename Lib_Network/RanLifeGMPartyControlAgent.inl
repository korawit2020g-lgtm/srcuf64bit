// Included only by s_CAgentServer.cpp, on the owning Agent worker.
namespace
{
    // Diagnose only: never change desired state or assume an old Field log is current.
    bool RanLifeGMPartyDesiredTown(DWORD user)
    {
        COdbcManager* db=COdbcManager::GetInstance();
        SRANLIFE_DBDESIRED desired;
        return db && db->GetRanLifeDesiredState(user,desired)==DB_OK &&
            desired.dwUserNum==user && desired.dwCharNum==user &&
            desired.bActive && desired.dwMode==1 && desired.dwMapID==22U;
    }
    BOOL RanLifeGMPartyRejected(char* report,size_t capacity,const char* reason)
    {
        if (report && capacity)
        {
            _snprintf(report,capacity-1,"Party plan rejected: %s",reason);
            report[capacity-1]=0;
        }
        return FALSE;
    }
}

BOOL CAgentServer::RanLifeGMPartyPlan(DWORD map,DWORD count,DWORD size,
    DWORD field,int channel,char* report,size_t capacity)
{
    if (!report || !capacity) return FALSE;
    report[0]=0;
    if (count<2 || count>450 || size<2 || size>MAXPARTY ||
        (map&65535U)==65535U || (map>>16)==65535U ||
        field>=FIELDSERVER_MAX || channel<0 || channel>=MAX_CHANNEL_NUMBER)
        return RanLifeGMPartyRejected(report,capacity,"invalid map/count/size/Field/channel");

    const RanLifePartySettings& settings=GetRanLifePartySettings();
    if (!settings.enabled)
        return RanLifeGMPartyRejected(report,capacity,"Party.Enabled is disabled or invalid");
    std::vector<SRANLIFE_DBDESIRED> desired;
    COdbcManager* db=COdbcManager::GetInstance();
    if (!db || db->ListRanLifeDesiredStates(desired,TRUE)!=DB_OK)
        return RanLifeGMPartyRejected(report,capacity,"desired-state read failed; no new cohort queued");
    RanLifePartyRefreshPlans(m_RanLifeVirtualSessions,m_RanLifeGMPartyPlans,desired);
    bool huntDesired[500]={false};
    for (size_t i=0;i<desired.size();++i)
    {
        const SRANLIFE_DBDESIRED& row=desired[i];
        PGLCHARAG actor=RanLifePartyBoundActor(m_RanLifeVirtualSessions,row.dwUserNum);
        if (RanLifePartyDesired(row,actor)) huntDesired[row.dwUserNum-20000]=true;
    }

    DWORD existing=0,planned=0,busy=0,ineligible=0;
    std::vector<RanLife::GMPartyMember> candidates;
    for (DWORD user=20050;user<=20499;++user)
    {
        const RanLife::VirtualSessionRecord* record=m_RanLifeVirtualSessions.FindByUser(user);
        PGLCHARAG raw=record ? GLAgentServer::GetInstance().GetCharID(record->identity.charId) : NULL;
        if (!raw || raw->m_sCurMapID.dwID!=map || raw->m_dwCurFieldSvr!=field ||
            raw->m_nChannel!=channel) continue;
        PGLCHARAG actor=RanLifePartyBoundActor(m_RanLifeVirtualSessions,user);
        RanLife::GMPartyMember binding;
        if (!actor || !huntDesired[user-20000] ||
            !RanLifePartyPlanBinding(m_RanLifeVirtualSessions,user,binding)) { ++ineligible; continue; }
        // Never dissolve, shrink or take over an existing party (including
        // an existing AI-only party); its current membership stays intact.
        if (actor->GetPartyID()!=PARTY_NULL) { ++existing; continue; }
        if (m_RanLifeGMPartyPlans.Find(user)) { ++planned; continue; }
        if (!actor->m_mapPartyReq.empty() ||
            RanLifePartyPendingInvite(m_RanLifeVirtualSessions,user)) { ++busy; continue; }
        candidates.push_back(binding);
    }

    std::vector<RanLife::GMPartyGroup> groups;
    if (!RanLife::BuildGMPartyGroups(candidates,count,size,
        GLCONST_CHAR::bPARTY_2OTHERSCHOOL!=FALSE,settings.levelGap,groups))
        return RanLifeGMPartyRejected(report,capacity,"invalid cohort policy");
    if (!m_RanLifeGMPartyPlans.Queue(groups))
        return RanLifeGMPartyRejected(report,capacity,"cohort reservation conflict; no new cohort queued");

    const DWORD selected=DWORD(groups.size())*size;
    const DWORD leftover=count%size;
    const DWORD shortfall=(count-leftover)-selected;
    _snprintf(report,capacity-1,
        "Party plan: first-leader=%u selected=%u queued-groups=%u size=%u requested=%u leftover=%u shortfall=%u skip-party=%u skip-plan=%u skip-busy=%u ineligible=%u; %s",
        groups.empty() ? 0U : groups[0].members[0].user,
        selected,DWORD(groups.size()),size,count,leftover,shortfall,existing,planned,busy,ineligible,
        groups.empty() ? "no new cohort queued" : "native formation pending");
    report[capacity-1]=0;
    return groups.empty() ? FALSE : TRUE;
}

// Read-only: reports the retained plan against current native membership.
// Does not prune plans, invite, dissolve parties or query/write the database.
// Before admitting a 16-person guild, reserve two exact native parties.
// The ordinary party worker creates them asynchronously through native invites.
BOOL CAgentServer::RanLifeGMGuildPartiesReady(DWORD leader,DWORD level,DWORD map,DWORD field,int channel,
    char* report,size_t capacity,bool* waitable,bool* blockedMember)
{
    if(waitable)*waitable=false;
    if(blockedMember)*blockedMember=false;
    if(!report || !capacity)return FALSE;
    report[0]=0;
    GLPVPTyrannyAgent& tyranny=GLPVPTyrannyAgent::GetInstance();
    GLPVPEmperiumAgent& emperium=GLPVPEmperiumAgent::GetInstance();
    GLPVPSchoolWarsAgent& schoolWars=GLPVPSchoolWarsAgent::GetInstance();
    GLPVPCaptureTheFlagAgent& flag=GLPVPCaptureTheFlagAgent::GetInstance();
    const bool phase=
        (tyranny.m_sMap.dwID==map && (tyranny.IsRegister() || tyranny.IsBattle())) ||
        (emperium.m_sMap.dwID==map && (emperium.IsRegister() || emperium.IsBattle())) ||
        (schoolWars.m_sMap.dwID==map && (schoolWars.IsRegister() || schoolWars.IsBattle())) ||
        (flag.m_sMap.dwID==map && (flag.IsRegister() || flag.IsBattle()));
    if(!phase)return RanLifeGMPartyRejected(report,capacity,"Guild parties blocked: event registration/battle is closed");
    const RanLifePartySettings& settings=GetRanLifePartySettings();
    if(!settings.enabled)
        return RanLifeGMPartyRejected(report,capacity,"Guild parties blocked: enable Party.Enabled");
    PGLCHARAG master=RanLifePartyBoundActor(m_RanLifeVirtualSessions,leader);
    if(!master)
    {
        if(waitable)*waitable=true;
        if(blockedMember)*blockedMember=true;
        char detail[180];
        _snprintf(detail,sizeof(detail)-1,"Guild parties blocked: user=%u reason=%s level=0 expected=%u",leader,RanLifeGMPartyDesiredTown(leader) ? "hunt-town" : "not-ready",level);
        detail[sizeof(detail)-1]=0;
        return RanLifeGMPartyRejected(report,capacity,detail);
    }
    if(master->m_dwCurFieldSvr!=field || master->m_nChannel!=channel || master->m_dwGuild==CLUB_NULL)
        return RanLifeGMPartyRejected(report,capacity,"Guild parties blocked: guild leader is not ready on this Field/channel");
    GLCLUB* club=GLAgentServer::GetInstance().GetClubMan().GetClub(master->m_dwGuild);
    if(!club)
    {
        // Guild cache may arrive after the actor. Wait without creating a party;
        // exact master/membership validation still runs before any side effect.
        if(waitable)*waitable=true;
        if(blockedMember)*blockedMember=true;
        char detail[180];
        _snprintf(detail,sizeof(detail)-1,"Guild parties blocked: user=%u reason=%s level=0 expected=%u",leader,RanLifeGMPartyDesiredTown(leader) ? "hunt-town" : "not-ready",level);
        detail[sizeof(detail)-1]=0;
        return RanLifeGMPartyRejected(report,capacity,detail);
    }
    if(!club->IsMaster(leader) || !club->IsMember(leader))
        return RanLifeGMPartyRejected(report,capacity,"Guild parties blocked: guild leader is not ready on this Field/channel");

    std::vector<SRANLIFE_DBDESIRED> desired;
    COdbcManager* db=COdbcManager::GetInstance();
    if(!db || db->ListRanLifeDesiredStates(desired,TRUE)!=DB_OK)
        return RanLifeGMPartyRejected(report,capacity,"Guild parties blocked: desired-state read failed");
    RanLifePartyRefreshPlans(m_RanLifeVirtualSessions,m_RanLifeGMPartyPlans,desired);
    bool huntDesired[500]={false};
    for(size_t i=0;i<desired.size();++i)
    {
        const SRANLIFE_DBDESIRED& row=desired[i];
        PGLCHARAG actor=RanLifePartyBoundActor(m_RanLifeVirtualSessions,row.dwUserNum);
        if(RanLifePartyDesired(row,actor))huntDesired[row.dwUserNum-20000]=true;
    }

    std::vector<RanLife::GMPartyMember> roster;
    PGLCHARAG actors[16]={0};
    unsigned reserved=0, existing=0;
    for(DWORD user=20050;user<=20499;++user)
    {
        if(!club->IsMember(user))continue;
        if(roster.size()>=16)
            return RanLifeGMPartyRejected(report,capacity,"Guild parties blocked: more than 16 AI guild members");
        PGLCHARAG actor=RanLifePartyBoundActor(m_RanLifeVirtualSessions,user);
        RanLife::GMPartyMember binding;
        const char* reason=NULL;
        if(!actor) reason="not-ready";
        else if(!huntDesired[user-20000]) reason="desired-or-map";
        else if(!RanLifePartyPlanBinding(m_RanLifeVirtualSessions,user,binding)) reason="binding";
        else if(actor->m_dwGuild!=master->m_dwGuild || actor->m_wSchool!=master->m_wSchool) reason="guild-school";
        else if(actor->m_dwCurFieldSvr!=field || actor->m_nChannel!=channel) reason="field-channel";
        else if(level && actor->m_wLevel!=level) reason="level";
        if(reason)
        {
            if((strcmp(reason,"not-ready")==0 || strcmp(reason,"desired-or-map")==0) &&
                RanLifeGMPartyDesiredTown(user)) reason="hunt-town";
            if(blockedMember)*blockedMember=true;
            if(waitable && (strcmp(reason,"not-ready")==0 || strcmp(reason,"desired-or-map")==0 ||
                strcmp(reason,"binding")==0 || strcmp(reason,"level")==0 || strcmp(reason,"hunt-town")==0)) *waitable=true;
            char detail[180];
            _snprintf(detail,sizeof(detail)-1,"Guild parties blocked: user=%u reason=%s level=%u expected=%u",
                user,reason,actor ? actor->m_wLevel : 0U,level);
            detail[sizeof(detail)-1]=0;
            return RanLifeGMPartyRejected(report,capacity,detail);
        }
        actors[roster.size()]=actor;
        roster.push_back(binding);
        if(actor->GetPartyID()!=PARTY_NULL)++existing;
        if(m_RanLifeGMPartyPlans.Find(user))++reserved;
    }
    if(roster.size()!=16)
        return RanLifeGMPartyRejected(report,capacity,"Guild parties blocked: guild must have exactly 16 AI members");

    // Every existing native party must contain only this exact guild roster.
    DWORD partyIDs[2]={PARTY_NULL,PARTY_NULL};
    unsigned partyCount=0,complete=0;
    for(size_t i=0;i<roster.size();++i)
    {
        PGLCHARAG actor=actors[i];
        if(actor->GetPartyID()==PARTY_NULL)continue;
        GLPARTY* party=GLAgentServer::GetInstance().GetParty(actor->GetPartyID());
        if(!party || !party->ISVAILD() || party->ISCONFTING() || party->GETNUMBER()>8 ||
            !party->ISMEMBER(actor->m_dwGaeaID))
            return RanLifeGMPartyRejected(report,capacity,"Guild parties blocked: native party is unavailable or in confrontation");
        for(GLPARTY::MEMBER_ITER member=party->m_cMEMBER.begin();member!=party->m_cMEMBER.end();++member)
        {
            bool found=false;
            for(size_t j=0;j<roster.size();++j)if(roster[j].gaea==*member){found=true;break;}
            if(!found)return RanLifeGMPartyRejected(report,capacity,"Guild parties blocked: existing party contains outsiders; existing parties retained");
        }
        bool known=false;
        for(unsigned j=0;j<partyCount;++j)if(partyIDs[j]==actor->GetPartyID())known=true;
        if(!known)
        {
            if(partyCount==2)return RanLifeGMPartyRejected(report,capacity,"Guild parties blocked: guild members already belong to more than two parties");
            partyIDs[partyCount++]=actor->GetPartyID();
            if(party->GETNUMBER()==8)++complete;
        }
    }
    if(partyCount==2 && complete==2 && existing==16)return TRUE;

    if(reserved==16)
    {
        for(size_t i=0;i<roster.size();++i)
        {
            const RanLife::GMPartyGroup* group=m_RanLifeGMPartyPlans.Find(roster[i].user);
            const RanLife::GMPartyMember* member=group ? group->Find(roster[i].user) : NULL;
            if(!group || group->members.size()!=8 || !member || !member->SameFence(roster[i]))
                return RanLifeGMPartyRejected(report,capacity,"Guild parties blocked: existing party plan changed or is not two groups of 8");
            GLPARTY* party=actors[i]->GetPartyID()==PARTY_NULL ? NULL :
                GLAgentServer::GetInstance().GetParty(actors[i]->GetPartyID());
            if(party)
                for(GLPARTY::MEMBER_ITER m=party->m_cMEMBER.begin();m!=party->m_cMEMBER.end();++m)
                {
                    bool samePlan=false;
                    for(size_t g=0;g<group->members.size();++g)
                        if(group->members[g].gaea==*m){samePlan=true;break;}
                    if(!samePlan)return RanLifeGMPartyRejected(report,capacity,"Guild parties blocked: native party conflicts with existing plan");
                }
            for(size_t j=0;j<group->members.size();++j)
            {
                bool found=false;
                for(size_t k=0;k<roster.size();++k)
                    if(group->members[j].SameFence(roster[k])){found=true;break;}
                if(!found)return RanLifeGMPartyRejected(report,capacity,"Guild parties blocked: existing party plan contains outsiders");
            }
        }
        if(waitable)*waitable=true;
        _snprintf(report,capacity-1,"Guild parties forming: members=%u/16 full=%u/2; submit event again",existing,complete);
        report[capacity-1]=0;
        return FALSE;
    }
    for(size_t i=0;i<roster.size();++i)
        if(!actors[i]->m_mapPartyReq.empty() || RanLifePartyPendingInvite(m_RanLifeVirtualSessions,roster[i].user))
        {
            if(waitable)*waitable=true;
            return RanLifeGMPartyRejected(report,capacity,"Guild parties blocked: pending party invite; retry after it finishes");
        }

    std::vector<RanLife::GMPartyGroup> groups;
    if(existing)
    {
        // Rebuild lost reservations around existing native guild-only parties.
        // Never split a native party or change its native leader.
        bool used[16]={false};
        for(unsigned p=0;p<partyCount;++p)
        {
            GLPARTY* party=GLAgentServer::GetInstance().GetParty(partyIDs[p]);
            if(!party) return RanLifeGMPartyRejected(report,capacity,"Guild parties blocked: existing party unavailable");
            RanLife::GMPartyGroup group;
            size_t leader=roster.size();
            for(size_t i=0;i<roster.size();++i)
                if(actors[i]->GetPartyID()==partyIDs[p] && party->ISMASTER(actors[i]->m_dwGaeaID))
                { if(leader!=roster.size()) return RanLifeGMPartyRejected(report,capacity,"Guild parties blocked: invalid party leader"); leader=i; }
            if(leader==roster.size()) return RanLifeGMPartyRejected(report,capacity,"Guild parties blocked: party leader is not a ready guild member");
            group.members.push_back(roster[leader]); used[leader]=true;
            for(size_t i=0;i<roster.size();++i)
            {
                if(i==leader || actors[i]->GetPartyID()!=partyIDs[p]) continue;
                if(!party->ISMEMBER(actors[i]->m_dwGaeaID) ||
                    !RanLife::GMPartyPairCompatible(roster[leader],roster[i],false,settings.levelGap))
                    return RanLifeGMPartyRejected(report,capacity,"Guild parties blocked: existing party is not together on a Hunt map");
                group.members.push_back(roster[i]); used[i]=true;
            }
            if(group.members.size()!=party->GETNUMBER())
                return RanLifeGMPartyRejected(report,capacity,"Guild parties blocked: inconsistent native party membership");
            groups.push_back(group);
        }
        // Preserve each partial native party first, then fill from unpartied
        // roster members on the same Hunt map and build any missing group.
        for(size_t p=0;p<groups.size();++p)
            for(size_t i=0;i<roster.size() && groups[p].members.size()<8;++i)
                if(!used[i] && actors[i]->GetPartyID()==PARTY_NULL &&
                    RanLife::GMPartyPairCompatible(groups[p].members[0],roster[i],false,settings.levelGap))
                { groups[p].members.push_back(roster[i]); used[i]=true; }
        while(groups.size()<2)
        {
            size_t leader=roster.size();
            for(size_t i=0;i<roster.size();++i) if(!used[i]) { leader=i; break; }
            if(leader==roster.size()) break;
            RanLife::GMPartyGroup group; group.members.push_back(roster[leader]); used[leader]=true;
            for(size_t i=0;i<roster.size() && group.members.size()<8;++i)
                if(!used[i] && actors[i]->GetPartyID()==PARTY_NULL &&
                    RanLife::GMPartyPairCompatible(group.members[0],roster[i],false,settings.levelGap))
                { group.members.push_back(roster[i]); used[i]=true; }
            groups.push_back(group);
        }
        if(groups.size()!=2 || groups[0].members.size()!=8 || groups[1].members.size()!=8)
            return RanLifeGMPartyRejected(report,capacity,"Guild parties blocked: cannot resume two groups of 8 on current Hunt maps");
    }
    else if(!RanLife::BuildGMPartyGroups(roster,16,8,false,settings.levelGap,groups) || groups.size()!=2)
        return RanLifeGMPartyRejected(report,capacity,"Guild parties blocked: cannot form two 8-person groups on current Hunt maps");

    // Partial reservations can only be replaced when every reserved member is
    // still bound to this exact roster. Stage the change before committing it.
    RanLife::GMPartyPlans staged=m_RanLifeGMPartyPlans;
    if(reserved)
    {
        for(size_t i=0;i<roster.size();++i)
        {
            const RanLife::GMPartyGroup* old=m_RanLifeGMPartyPlans.Find(roster[i].user);
            if(!old) continue;
            if(old->members.size()!=8) return RanLifeGMPartyRejected(report,capacity,"Guild parties blocked: conflicting party reservation retained");
            for(size_t j=0;j<old->members.size();++j)
            {
                bool found=false;
                for(size_t k=0;k<roster.size();++k) if(old->members[j].SameFence(roster[k])) {found=true;break;}
                if(!found) return RanLifeGMPartyRejected(report,capacity,"Guild parties blocked: conflicting party reservation retained");
            }
        }
        for(size_t i=0;i<roster.size();++i) staged.RemoveUser(roster[i].user);
    }
    if(!staged.Queue(groups))
        return RanLifeGMPartyRejected(report,capacity,"Guild parties blocked: reservation conflict; retry");
    m_RanLifeGMPartyPlans=staged;
    if(waitable)*waitable=true;
    _snprintf(report,capacity-1,"Guild parties queued: wait for two full parties of 8, then submit event again");
    report[capacity-1]=0;
    return FALSE;
}

BOOL CAgentServer::RanLifeGMPartyStatus(DWORD map,DWORD field,int channel,
    char* report,size_t capacity)
{
    if (!report || !capacity) return FALSE;
    report[0]=0;
    if ((map&65535U)==65535U || (map>>16)==65535U ||
        field>=FIELDSERVER_MAX || channel<0 || channel>=MAX_CHANNEL_NUMBER)
        return RanLifeGMPartyRejected(report,capacity,"invalid status map/Field/channel");
    DWORD selected=0,queued=0,formed=0,nativeMembers=0,stale=0,sizeMask=0;
    char leaders[64]={0}; DWORD leaderCount=0;
    const std::vector<RanLife::GMPartyGroup>& groups=m_RanLifeGMPartyPlans.Groups();
    for (size_t i=0;i<groups.size();++i)
    {
        const RanLife::GMPartyGroup& group=groups[i];
        if (group.members.empty() || group.members[0].map!=map ||
            group.members[0].field!=field || group.members[0].channel!=channel) continue;
        selected+=DWORD(group.members.size()); sizeMask|=1U<<group.members.size();
        bool current=true;
        for (size_t j=0;j<group.members.size();++j)
        {
            RanLife::GMPartyMember member;
            if (!RanLifePartyPlanBinding(m_RanLifeVirtualSessions,group.members[j].user,member) ||
                !group.members[j].SameFence(member)) current=false;
        }
        if (!current) { ++stale; continue; }
        PGLCHARAG master=GLAgentServer::GetInstance().GetCharID(group.members[0].character);
        GLPARTY* party=master ? GLAgentServer::GetInstance().GetParty(master->GetPartyID()) : NULL;
        if (!party || !party->ISMASTER(master->m_dwGaeaID) ||
            !RanLifePartyPlanPartyAllowed(m_RanLifeVirtualSessions,m_RanLifeGMPartyPlans,master,party))
        { ++queued; continue; }
        // Display only native masters whose entire selected binding is current.
        // A queued cohort without a native party does not yet have a master ID.
        if (leaderCount<8)
        {
            const size_t length=strlen(leaders);
            _snprintf(leaders+length,sizeof(leaders)-length-1,"%s%u",
                leaderCount ? "," : "",master->m_dwUserID);
            ++leaderCount;
        }
        const DWORD number=party->GETNUMBER(); nativeMembers+=number;
        if (number==group.members.size()) ++formed; else ++queued;
    }
    char sizes[32]={0}; size_t used=0;
    for (DWORD size=2;size<=8;++size)
        if (sizeMask&(1U<<size))
        { _snprintf(sizes+used,sizeof(sizes)-used-1,"%s%u",used ? "," : "",size); used=strlen(sizes); }
    if (!used) StringCchCopyA(sizes,sizeof(sizes),"none");
    if (!leaderCount) StringCchCopyA(leaders,sizeof(leaders),"none");
    _snprintf(report,capacity-1,
        "Party control: leaders(first8)=%s selected=%u queued=%u formed=%u native-members=%u target-sizes=%s stale=%u; map=%u/%u Field=%u channel=%d",
        leaders,selected,queued,formed,nativeMembers,sizes,stale,map&65535U,map>>16,field,channel);
    report[capacity-1]=0;
    return TRUE;
}
