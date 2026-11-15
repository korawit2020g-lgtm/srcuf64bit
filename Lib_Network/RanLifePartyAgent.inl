#include "RanLifePvPGuildGuard.h"
// Agent-only adapters. Included after virtual-client identity/settings helpers.
namespace
{
    PGLCHARAG RanLifePartyBoundActor(const RanLife::VirtualSessionRegistry& registry,
        DWORD user)
    {
        const RanLife::VirtualSessionRecord* record=registry.FindByUser(user);
        if (!record || !record->IsReady() ||
            record->identity.userId!=user ||
            !RanLife::PartyHuntIdentity(user,record->identity.charId) ||
            RanLife::HunterFieldStateAway(user,record->key.generation)) return NULL;
        PGLCHARAG actor=GLAgentServer::GetInstance().GetCharID(record->identity.charId);
        if (!actor || actor->m_dwUserID!=user || actor->m_dwCharID!=user ||
            actor->m_dwClientID!=record->binding.agentClientSlot ||
            !IsRanLifeVirtualClientIDRange(actor->m_dwClientID) ||
            actor->m_dwGaeaID!=record->binding.agentGaeaId ||
            actor->m_dwCurFieldSvr!=record->binding.fieldServerId ||
            GLAgentServer::GetInstance().GetChar(actor->m_dwGaeaID)!=actor ||
            actor->m_sCONFTING.IsCONFRONTING() || actor->m_bStartTeleport ||
            !RanLife::NoviceSchoolMapAllowed(actor->m_wLevel,actor->m_wSchool,
                actor->m_sCurMapID.dwID)) return NULL;
        return actor;
    }

    bool RanLifePartyPairAllowed(PGLCHARAG master,PGLCHARAG target,DWORD levelGap)
    {
        if (!master || !target || master==target || target->GetPartyID()!=PARTY_NULL ||
            target->m_sCurMapID!=master->m_sCurMapID ||
            target->m_dwCurFieldSvr!=master->m_dwCurFieldSvr ||
            target->m_nChannel!=master->m_nChannel ||
            (!GLCONST_CHAR::bPARTY_2OTHERSCHOOL && target->m_wSchool!=master->m_wSchool))
            return false;
        const DWORD gap=target->m_wLevel>master->m_wLevel ?
            target->m_wLevel-master->m_wLevel : master->m_wLevel-target->m_wLevel;
        return gap<=levelGap;
    }

    bool RanLifePartyDesired(const SRANLIFE_DBDESIRED& desired,PGLCHARAG actor)
    {
        return actor && desired.bActive && desired.dwMode==1 &&
            RanLife::PartyHuntIdentity(desired.dwUserNum,desired.dwCharNum) &&
            desired.dwUserNum==actor->m_dwUserID &&
            desired.dwMapID==actor->m_sCurMapID.dwID &&
            desired.dwFieldServerID==actor->m_dwCurFieldSvr &&
            desired.dwChannel==DWORD(actor->m_nChannel);
    }

    bool RanLifePartyOwnsMembers(const RanLife::VirtualSessionRegistry& registry,
        PGLCHARAG master,GLPARTY* party,const bool* huntDesired)
    {
        if (!master || !huntDesired ||
            !RanLife::PartyHuntIdentity(master->m_dwUserID,master->m_dwCharID) ||
            !huntDesired[master->m_dwUserID-20000]) return false;
        if (!party) return master->GetPartyID()==PARTY_NULL;
        if (!party->ISMASTER(master->m_dwGaeaID) || party->ISFULL() ||
            party->GETNUMBER()<2 || party->GETNUMBER()>MAXPARTY || party->ISCONFTING()) return false;
        for (GLPARTY::MEMBER_ITER i=party->m_cMEMBER.begin();i!=party->m_cMEMBER.end();++i)
        {
            PGLCHARAG member=GLAgentServer::GetInstance().GetChar(*i);
            if (!member || !RanLife::PartyHuntIdentity(member->m_dwUserID,member->m_dwCharID) ||
                !huntDesired[member->m_dwUserID-20000] ||
                RanLifePartyBoundActor(registry,member->m_dwUserID)!=member ||
                member->GetPartyID()!=master->GetPartyID() ||
                member->m_sCurMapID!=master->m_sCurMapID ||
                member->m_dwCurFieldSvr!=master->m_dwCurFieldSvr ||
                member->m_nChannel!=master->m_nChannel) return false;
        }
        return true;
    }

    bool RanLifePartyPlanBinding(const RanLife::VirtualSessionRegistry& registry,
        DWORD user,RanLife::GMPartyMember& result)
    {
        const RanLife::VirtualSessionRecord* record=registry.FindByUser(user);
        PGLCHARAG actor=record ? GLAgentServer::GetInstance().GetCharID(record->identity.charId) : NULL;
        if (!record || !record->IsReady() || !actor ||
            !RanLife::PartyHuntIdentity(user,record->identity.charId) ||
            record->identity.userId!=user || actor->m_dwUserID!=user || actor->m_dwCharID!=user ||
            actor->m_dwClientID!=record->binding.agentClientSlot ||
            !IsRanLifeVirtualClientIDRange(actor->m_dwClientID) ||
            actor->m_dwGaeaID!=record->binding.agentGaeaId ||
            actor->m_dwCurFieldSvr!=record->binding.fieldServerId ||
            GLAgentServer::GetInstance().GetChar(actor->m_dwGaeaID)!=actor) return false;
        result.user=user; result.character=record->identity.charId;
        result.slot=record->key.slot; result.generation=record->key.generation;
        result.agentClient=record->binding.agentClientSlot; result.gaea=record->binding.agentGaeaId;
        result.fieldSlot=record->binding.fieldAgentSlot; result.field=actor->m_dwCurFieldSvr;
        result.map=actor->m_sCurMapID.dwID; result.channel=actor->m_nChannel;
        result.level=actor->m_wLevel; result.school=actor->m_wSchool;
        return result.Valid();
    }

    void RanLifePartyRefreshPlans(const RanLife::VirtualSessionRegistry& registry,
        RanLife::GMPartyPlans& plans,const std::vector<SRANLIFE_DBDESIRED>& desired)
    {
        if (!plans.GroupCount()) return;
        std::vector<RanLife::GMPartyMember> current;
        for (size_t i=0;i<desired.size();++i)
        {
            const SRANLIFE_DBDESIRED& row=desired[i];
            PGLCHARAG actor=GLAgentServer::GetInstance().GetCharID(row.dwCharNum);
            RanLife::GMPartyMember binding;
            if (RanLifePartyDesired(row,actor) &&
                RanLifePartyPlanBinding(registry,row.dwUserNum,binding)) current.push_back(binding);
        }
        // A generation, transport binding, map or desired-role change cancels
        // its entire reserved cohort; native parties are never disbanded here.
        plans.Prune(current);
    }

    bool RanLifePartyPlanPartyAllowed(const RanLife::VirtualSessionRegistry& registry,
        const RanLife::GMPartyPlans& plans,PGLCHARAG master,GLPARTY* party)
    {
        if (!master) return false;
        RanLife::GMPartyMember leader;
        if (!RanLifePartyPlanBinding(registry,master->m_dwUserID,leader)) return false;
        if (!party) return true;
        for (GLPARTY::MEMBER_ITER i=party->m_cMEMBER.begin();i!=party->m_cMEMBER.end();++i)
        {
            PGLCHARAG actor=GLAgentServer::GetInstance().GetChar(*i);
            RanLife::GMPartyMember member;
            if (!actor || !RanLifePartyPlanBinding(registry,actor->m_dwUserID,member) ||
                !plans.AllowsMember(leader,member)) return false;
        }
        return true;
    }

    DWORD RanLifePartyPlannedSize(const RanLife::VirtualSessionRegistry& registry,
        const RanLife::GMPartyPlans& plans,PGLCHARAG master,const RanLifePartySettings& settings)
    {
        RanLife::GMPartyMember leader;
        if (!master || !RanLifePartyPlanBinding(registry,master->m_dwUserID,leader)) return 0;
        const DWORD randomSize=RanLife::PartyTargetSize(master->m_dwCharID,master->m_sCurMapID.dwID,
            master->m_wLevel,settings.minimumSize,settings.maximumSize,MAXPARTY);
        return plans.TargetSize(leader,randomSize);
    }

        bool RanLifePartyGuildNeedsPlan(PGLCHARAG actor)
    {
        if(!actor || actor->m_wSchool>=3 || actor->m_dwGuild==CLUB_NULL)return false;
        const RanLifePvPGuildGuard::Settings& settings=RanLifePvPGuildGuard::Snapshot();
        // An invalid snapshot cannot safely distinguish a protected PvP guild.
        if(!settings.valid)return true;
        GLCLUB* club=GLAgentServer::GetInstance().GetClubMan().GetClub(actor->m_dwGuild);
        if(!club || !club->IsMember(actor->m_dwCharID))return true;
        for(unsigned i=0;i<2;++i)
        {
            const DWORD leader=DWORD(settings.leaders[actor->m_wSchool+i*3]);
            if(club->IsMaster(leader))return true;
        }
        return false;
    }
bool RanLifePartyPlanInviteAllowed(const RanLife::VirtualSessionRegistry& registry,
        const RanLife::GMPartyPlans& plans,PGLCHARAG master,PGLCHARAG target)
    {
        RanLife::GMPartyMember leader,member;
        if(!master || !target || !RanLifePartyPlanBinding(registry,master->m_dwUserID,leader) ||
            !RanLifePartyPlanBinding(registry,target->m_dwUserID,member))return false;
        if((!plans.Find(leader.user) && RanLifePartyGuildNeedsPlan(master)) ||
            (!plans.Find(member.user) && RanLifePartyGuildNeedsPlan(target)))return false;
        return plans.AllowsInvite(leader,member);
    }

    bool RanLifePartyPendingInvite(const RanLife::VirtualSessionRegistry& registry,DWORD user)
    {
        for (DWORD other=20050;other<=20499;++other)
        {
            RanLife::GMPartyMember binding;
            if (!RanLifePartyPlanBinding(registry,other,binding)) continue;
            PGLCHARAG actor=GLAgentServer::GetInstance().GetChar(binding.gaea);
            if (actor && actor->m_mapPartyReq.find(user)!=actor->m_mapPartyReq.end()) return true;
        }
        return false;
    }

    bool RanLifePartyAnswerAllowed(const RanLife::VirtualSessionRegistry& registry,
        const RanLife::GMPartyPlans& plans,const RanLife::VirtualSessionRecord& targetRecord,const GLMSG::SNET_PARTY_LURE_TAR& invite)
    {
        const RanLifePartySettings& settings=GetRanLifePartySettings();
        if (!settings.enabled) return false;
        PGLCHARAG target=RanLifePartyBoundActor(registry,targetRecord.identity.userId);
        PGLCHARAG master=GLAgentServer::GetInstance().GetChar(invite.dwMasterID);
        if (!master || RanLifePartyBoundActor(registry,master->m_dwUserID)!=master ||
            !RanLifePartyPairAllowed(master,target,settings.levelGap) ||
            invite.dwPartyID!=master->GetPartyID() ||
            master->m_mapPartyReq.find(target->m_dwCharID)==master->m_mapPartyReq.end()) return false;
        std::vector<SRANLIFE_DBDESIRED> desiredRows;
        COdbcManager* db=COdbcManager::GetInstance();
        if (!db || db->ListRanLifeDesiredStates(desiredRows,TRUE)!=DB_OK) return false;
        bool huntDesired[500]={false};
        for (size_t i=0;i<desiredRows.size();++i)
        {
            const SRANLIFE_DBDESIRED& row=desiredRows[i];
            PGLCHARAG actor=RanLifePartyBoundActor(registry,row.dwUserNum);
            if (RanLifePartyDesired(row,actor)) huntDesired[row.dwUserNum-20000]=true;
        }
        if (!huntDesired[target->m_dwUserID-20000]) return false;
        GLPARTY* party=master->GetPartyID()==PARTY_NULL ? NULL :
            GLAgentServer::GetInstance().GetParty(master->GetPartyID());
        if (!RanLifePartyOwnsMembers(registry,master,party,huntDesired)) return false;
        if (!RanLifePartyPlanPartyAllowed(registry,plans,master,party) ||
            !RanLifePartyPlanInviteAllowed(registry,plans,master,target)) return false;
        const DWORD size=RanLifePartyPlannedSize(registry,plans,master,settings);
        return size>=2 && (!party || party->GETNUMBER()<size);
    }
}
