#include "stdafx.h"
#include <vector>
#include "../GLGaeaServer.h"
#include "RanLifeNames.h"
#include "RanLifeTownField.h"
#include "RanLifeAdmissionPolicy.h"
#include "RanLifeSupplyField.h"
#include "RanLifeHunterStateField.h"
#include "RanLifeHunterBuildField.h"
#include "RanLifeGMEvent.h"
#include "../../../Lib_Network/s_COdbcManager.h"
#include "../../../Lib_Network/s_CRanLifeVirtualMsg.h"
#include "RanLifeMonsterSpawn.inl"

namespace
{
    typedef std::map<const GLGaeaServer*, RanLife::ModeDeployments> MODE_DEPLOYMENT_MAP;
    MODE_DEPLOYMENT_MAP g_RanLifeModeDeployments;

    struct RanLifeRouteSettings
    {
        bool enabled, preferredOnly, fixedMap;
        DWORD lowMax, midMax, maxLevel, recheckSeconds, minLiveMobs, hysteresis;
        DWORD preferredMaps[3], staySeconds;
        RanLifeRouteSettings() : enabled(true), preferredOnly(true), fixedMap(true), lowMax(45), midMax(90), maxLevel(150),
            recheckSeconds(30), minLiveMobs(3), hysteresis(40), staySeconds(900)
        { preferredMaps[0]=30; preferredMaps[1]=27; preferredMaps[2]=227; }
        bool Preferred(DWORD map) const
        { return map==preferredMaps[0] || map==preferredMaps[1] || map==preferredMaps[2]; }
    };

    DWORD ReadRouteNumber(const char* path,const char* key,DWORD fallback,
        DWORD minimum,DWORD maximum,bool& valid)
    {
        char fallbackText[32]={0}, text[32]={0}, *end=NULL;
        _snprintf(fallbackText,sizeof(fallbackText)-1,"%u",fallback);
        const DWORD length=GetPrivateProfileStringA("Routing",key,fallbackText,
            text,sizeof(text),path);
        const unsigned long value=strtoul(text,&end,10);
        if (!length || length>=sizeof(text)-1 || !end || *end ||
            value<minimum || value>maximum) { valid=false; return fallback; }
        return DWORD(value);
    }

    const RanLifeRouteSettings& GetRouteSettings()
    {
        static RanLifeRouteSettings settings;
        static bool loaded=false;
        if (loaded) return settings;
        loaded=true;
        char path[MAX_PATH]={0};
        const DWORD length=GetModuleFileNameA(NULL,path,MAX_PATH);
        char* file=length && length<MAX_PATH ? strrchr(path,'\\') : NULL;
        if (!file || FAILED(StringCchCopyA(file+1,MAX_PATH-(file+1-path),
            "RanLifeHunt.ini"))) { settings.enabled=false; return settings; }
        bool valid=true;
        settings.enabled=ReadRouteNumber(path,"Enabled",1,0,1,valid)!=0;
        settings.lowMax=ReadRouteNumber(path,"LowMax",45,2,133,valid);
        settings.midMax=ReadRouteNumber(path,"MidMax",90,3,134,valid);
        settings.maxLevel=ReadRouteNumber(path,"MaxLevel",150,4,65534,valid);
        if (settings.maxLevel==135) settings.maxLevel=150;
        settings.recheckSeconds=ReadRouteNumber(path,"RecheckSeconds",30,10,600,valid);
        settings.minLiveMobs=ReadRouteNumber(path,"MinLiveMobs",3,1,256,valid);
        settings.hysteresis=ReadRouteNumber(path,"Hysteresis",40,0,1000,valid);
        settings.preferredOnly=ReadRouteNumber(path,"PreferredOnly",1,0,1,valid)!=0;
        settings.fixedMap=ReadRouteNumber(path,"FixedMap",1,0,1,valid)!=0;
        settings.staySeconds=ReadRouteNumber(path,"StaySeconds",900,300,3600,valid);
        const char* mainKeys[]={"Preferred1Main","Preferred2Main","Preferred3Main"};
        const char* subKeys[]={"Preferred1Sub","Preferred2Sub","Preferred3Sub"};
        const DWORD defaults[]={30,27,227};
        for (DWORD slot=0;slot<3;++slot)
        {
            const WORD main=WORD(ReadRouteNumber(path,mainKeys[slot],defaults[slot],1,65534,valid));
            const WORD sub=WORD(ReadRouteNumber(path,subKeys[slot],0,0,65534,valid));
            settings.preferredMaps[slot]=SNATIVEID(main,sub).dwID;
        }
        if (!valid || settings.lowMax>=settings.midMax ||
            settings.midMax>=settings.maxLevel)
        {
            settings=RanLifeRouteSettings(); settings.enabled=false;
            CConsoleMessage::GetInstance()->Write(
                "RanLife hunt routing config invalid; automatic routing disabled path=%s",path);
        }
        else CConsoleMessage::GetInstance()->Write(
            "RanLife hunt routing: enabled=%u tiers=1-%u/%u-%u/%u-%u recheck=%us min-mobs=%u path=%s",
            settings.enabled?1:0,settings.lowMax,settings.lowMax+1,settings.midMax,
            settings.midMax+1,settings.maxLevel,settings.recheckSeconds,
            settings.minLiveMobs,path);
        return settings;
    }

    DWORD RouteTier(DWORD level,const RanLifeRouteSettings& settings)
    { return level<=settings.lowMax ? 0U : (level<=settings.midMax ? 1U : 2U); }

    bool SameRouteTier(DWORD level,DWORD monsterLevel,
        const RanLifeRouteSettings& settings)
    { return RouteTier(level,settings)==RouteTier(monsterLevel,settings); }

    DWORD LevelDistanceScore(DWORD actorLevel,DWORD minimum,DWORD maximum,DWORD average)
    {
        DWORD score=actorLevel>average ? actorLevel-average : average-actorLevel;
        score*=10;
        if (minimum>actorLevel+8) score+=(minimum-actorLevel-8)*25;
        if (maximum+12<actorLevel) score+=(actorLevel-maximum-12)*8;
        return score;
    }

    struct RanLifeMapLevelSnapshot
    {
        const GLLandMan* land;
        DWORD tick;
        RanLife::UInt32 minimum,maximum,average,count;
        bool valid;
        RanLifeMapLevelSnapshot() : land(NULL),tick(0),minimum(0),maximum(0),average(0),count(0),valid(false) {}
    };

    bool ReadRouteMonsterProfile(GLLandMan* land,DWORD now,RanLife::UInt32& minimum,
        RanLife::UInt32& maximum,RanLife::UInt32& average,RanLife::UInt32& count)
    {
        static std::map<DWORD,RanLifeMapLevelSnapshot> snapshots;
        RanLifeMapLevelSnapshot& sample=snapshots[land->GetMapID().dwID];
        if (sample.land!=land || DWORD(now-sample.tick)>=2000U)
        {
            sample.land=land; sample.tick=now;
            sample.valid=RanLife::ReadMonsterLevelProfile(land,sample.minimum,
                sample.maximum,sample.average,sample.count);
        }
        minimum=sample.minimum; maximum=sample.maximum;
        average=sample.average; count=sample.count;
        return sample.valid;
    }

    struct DesiredFieldState
    {
        std::vector<SRANLIFE_DBDESIRED> rows;
        RanLife::AdmissionSchedule admission, afkAdmission;
        DWORD readTick, stepTick, logTick, cursor;
        bool attempted, valid;
        DesiredFieldState() : admission(GetTickCount() ^ 0x4649454cU),
            afkAdmission(GetTickCount() ^ 0x41464b44U,
                RanLife::AdmissionSettings(20000U,20000U,20000U,30000U,5000U)),
            readTick(0), stepTick(0), logTick(0), cursor(0),
            attempted(false), valid(false) {}
    };
    std::map<const GLGaeaServer*, DesiredFieldState> g_RanLifeDesiredFields;

    void ObserveFieldAdmission(DesiredFieldState& state,
        const SRANLIFE_DBDESIRED& row, bool active, DWORD now)
    {
        state.admission.Observe(row.dwUserNum,
            static_cast<RanLife::AdmissionRevision>(row.llRevision),active,now);
        if (row.dwMode == RanLife::MODE_AFK)
            state.afkAdmission.Observe(row.dwUserNum,
                static_cast<RanLife::AdmissionRevision>(row.llRevision),active,now);
        else state.afkAdmission.Cancel(row.dwUserNum);
    }

    bool FieldAdmissionReady(DesiredFieldState& state,
        const SRANLIFE_DBDESIRED& row, DWORD now)
    {
        const RanLife::AdmissionRevision revision=
            static_cast<RanLife::AdmissionRevision>(row.llRevision);
        return state.admission.Ready(row.dwUserNum,revision,now) &&
            (row.dwMode != RanLife::MODE_AFK ||
             state.afkAdmission.Ready(row.dwUserNum,revision,now));
    }

    bool TryFieldAdmission(DesiredFieldState& state,
        const SRANLIFE_DBDESIRED& row, DWORD now)
    {
        const RanLife::AdmissionRevision revision=
            static_cast<RanLife::AdmissionRevision>(row.llRevision);
        if (row.dwMode == RanLife::MODE_AFK &&
            !state.afkAdmission.TryAdmit(row.dwUserNum,revision,now)) return false;
        return state.admission.TryAdmit(row.dwUserNum,revision,now);
    }

    bool DesiredHere(GLGaeaServer& field, const SRANLIFE_DBDESIRED& row)
    {
        return row.bActive && row.dwFieldServerID == field.GetFieldSvrID() &&
            row.dwChannel == DWORD(field.GetServerChannel());
    }

    bool RanLifeNameInRegistry(const std::vector<SRANLIFE_DBIDENTITY>& identities,
        const char* name)
    {
        for (size_t index=0; index<identities.size(); ++index)
            if (RanLife::Names::Equal(identities[index].szAIName, name)) return true;
        return false;
    }

	void NotifyRanLifeFieldReady(GLGaeaServer& field, PGLCHAR actor)
	{
		if (!actor || !actor->IsRanLifePersistent()) return;
		SRANLIFE_FIELD_READY ready(actor->GetUserID(), actor->m_dwCharID,
			field.GetFieldSvrID(), actor->m_dwGaeaID);
		// The client-addressed overload intentionally suppresses server AI.
		// This is a Field -> Agent lifecycle message, so use the server route.
		field.SENDTOAGENT(&ready);
	}
}

BOOL GLGaeaServer::ProvisionRanLifePopulation ( DWORD dwTemplateChaNum,
    DWORD dwTargetCount )
{
    if (!dwTargetCount || dwTargetCount > SERVER_AI_MAX_COUNT)
        return FALSE;

    COdbcManager* db = COdbcManager::GetInstance();
    if (!db || !db->IsRanLifeRegistryAvailable()) return FALSE;

    std::vector<SRANLIFE_DBIDENTITY> identities;
    if (db->ListRanLifeIdentities(identities, SERVER_AI_MAX_COUNT) != DB_OK)
        return FALSE;
    if (identities.size() >= dwTargetCount)
    {
        CConsoleMessage::GetInstance()->Write(
            "RanLife population-create: target=%u existing=%u created=0 failed=0",
            dwTargetCount, (DWORD)identities.size());
        return TRUE;
    }

    const DWORD existing = (DWORD)identities.size();
    DWORD created = 0;
    DWORD failed = 0;
    for (DWORD ordinal=0; ordinal<SERVER_AI_MAX_COUNT &&
        identities.size()<dwTargetCount; ++ordinal)
    {
        char name[CHAR_SZNAME] = {0};
        if (!RanLife::Names::Generate(ordinal, name, sizeof(name)) ||
            RanLifeNameInRegistry(identities, name)) continue;

        DWORD userNum = 0;
        DWORD charNum = 0;
        if (!ProvisionRanLifePersistentAI(dwTemplateChaNum, name, userNum, charNum, FALSE))
        {
            ++failed;
            continue;
        }

        SRANLIFE_DBIDENTITY identity;
        identity.dwUserNum = userNum;
        identity.dwCharNum = charNum;
        identity.dwTemplateCharNum = dwTemplateChaNum;
        identity.bEnabled = TRUE;
        _snprintf(identity.szAIName, sizeof(identity.szAIName)-1, "%s", name);
        identity.szAIName[sizeof(identity.szAIName)-1] = 0;
        identities.push_back(identity);
        ++created;
    }

    CConsoleMessage::GetInstance()->Write(
        "RanLife population-create: target=%u existing=%u created=%u failed=%u total=%u",
        dwTargetCount, existing, created, failed, (DWORD)identities.size());
    return identities.size() == dwTargetCount ? TRUE : FALSE;
}

BOOL GLGaeaServer::ProvisionRanLifePopulationAuto ( DWORD dwTargetCount )
{
    return ProvisionRanLifePopulation(0, dwTargetCount);
}

BOOL GLGaeaServer::StartRanLifeIntegratedPopulation ( DWORD dwTargetCount,
    DWORD dwRadius )
{
    if (!dwTargetCount || dwTargetCount > SERVER_AI_MAX_COUNT ||
        dwRadius < 50 || dwRadius > 300 || IsReserveServerStop()) return FALSE;

    COdbcManager* db = COdbcManager::GetInstance();
    if (!db || !db->IsRanLifeRegistryAvailable()) return FALSE;
    std::vector<SRANLIFE_DBIDENTITY> identities;
    if (db->ListRanLifeIdentities(identities, dwTargetCount) != DB_OK) return FALSE;

    m_bRanLifeIntegratedActive = TRUE;
    m_dwRanLifeIntegratedRadius = dwRadius;

    DWORD loaded = 0;
    DWORD running = 0;
    DWORD loadFailed = 0;
    DWORD standby = 0;
    DWORD townActors = 0;
    DWORD blockedReady = 0;
    DWORD blockedLife = 0;
    DWORD blockedWaiting = 0;
    DWORD blockedDead = 0;
    DWORD blockedStunned = 0;
    DWORD blockedAfk = 0;
    DWORD blockedInvalidBody = 0;
    DWORD blockedAction = 0;
    DWORD blockedZone = 0;
    DWORD blockedCompanion = 0;
    DWORD blockedScheduler = 0;
    for (size_t index=0; index<identities.size(); ++index)
    {
        const SRANLIFE_DBIDENTITY& identity = identities[index];
        DWORD charNum = identity.dwCharNum;
        PGLCHAR actor = GetCharID(charNum);
        if (!actor)
        {
            DWORD loadedCharNum = 0;
            if (!LoadRanLifePersistentAI(identity.dwUserNum, loadedCharNum) ||
                loadedCharNum != charNum)
            {
                ++loadFailed;
                continue;
            }
            actor = GetCharID(charNum);
        }
        if (!actor || !actor->IsRanLifePersistent())
        {
            ++loadFailed;
            continue;
        }
        ++loaded;
		// Online/readiness is a Field lifecycle fact, not proof that the PvE
		// hunt state machine could start in this exact frame.
		NotifyRanLifeFieldReady(*this, actor);

        if (RanLife::GetTownRole(*actor) != RanLife::TOWN_HUNTER)
        {
            StopRanLifeHunt(charNum);
            ++townActors;
            continue; // Intentional town presence is not a failed hunt start.
        }

        const RanLife::Hunt* hunt = m_ranLifeHunts.Get(charNum);
        if (hunt && hunt->Running())
        {
            ++running;
            continue;
        }
		if (StartRanLifeHunt(charNum, dwRadius))
		{
			++running;
		}
        else
        {
            ++standby;
            const char* reason = actor->GetRanLifeHuntBlockReason();
            if (!reason) ++blockedScheduler;
            else if (!strcmp(reason,"not-ready") || !strcmp(reason,"server-stopping") ||
                !strcmp(reason,"logout")) ++blockedReady;
            else if (!strcmp(reason,"waiting")) { ++blockedLife; ++blockedWaiting; }
            else if (!strcmp(reason,"dead")) { ++blockedLife; ++blockedDead; }
            else if (!strcmp(reason,"stunned")) { ++blockedLife; ++blockedStunned; }
            else if (!strcmp(reason,"afk")) { ++blockedLife; ++blockedAfk; }
            else if (!strcmp(reason,"invalid-body")) { ++blockedLife; ++blockedInvalidBody; }
            else if (!strcmp(reason,"action") || !strcmp(reason,"market") ||
                !strcmp(reason,"passenger") || !strcmp(reason,"vehicle")) ++blockedAction;
            else if (!strcmp(reason,"peace-zone") || !strcmp(reason,"pvp-zone") ||
                !strcmp(reason,"event-zone") || !strcmp(reason,"instant-map")) ++blockedZone;
            else if (!strcmp(reason,"pet") || !strcmp(reason,"summon") ||
                !strcmp(reason,"instance-weapon")) ++blockedCompanion;
            else ++blockedScheduler;
        }
    }

    CConsoleMessage::GetInstance()->Write(
        "RanLife integrated-start: requested=%u registry=%u loaded=%u hunting=%u standby=%u load-failed=%u radius=%u town=%u",
        dwTargetCount, (DWORD)identities.size(), loaded, running, standby,
        loadFailed, dwRadius, townActors);
    RanLife::StatusTown(*this);
    if (standby)
        CConsoleMessage::GetInstance()->Write(
            "RanLife integrated-standby: ready=%u life=%u(waiting=%u dead=%u stunned=%u afk=%u invalid=%u) action=%u zone=%u companion=%u scheduler=%u retry=automatic",
            blockedReady, blockedLife, blockedWaiting, blockedDead,
            blockedStunned, blockedAfk, blockedInvalidBody, blockedAction,
            blockedZone, blockedCompanion, blockedScheduler);

    // A loaded actor is online even if its hunt brain is temporarily waiting
    // for revive/action/zone readiness. Never roll back an otherwise complete
    // population just because all brains did not enter PvE on the same frame.
    return identities.size() == dwTargetCount && loaded == dwTargetCount &&
        loadFailed == 0 ? TRUE : FALSE;
}

BOOL GLGaeaServer::StopRanLifeIntegratedPopulation ()
{
    // Intent was committed by Agent (or the local console) first. A delayed
    // stop must not erase a newer start. Read errors are not an empty plan.
    COdbcManager* db=COdbcManager::GetInstance();
    std::vector<SRANLIFE_DBDESIRED> desired;
    if (!db || db->ListRanLifeDesiredStates(desired,TRUE) != DB_OK) return FALSE;
    for (size_t i=0; i<desired.size(); ++i)
        if (DesiredHere(*this,desired[i])) return FALSE;
    m_bRanLifeIntegratedActive = FALSE;
    g_RanLifeModeDeployments[this].Reset();
    const BOOL stopped = StopRanLifeHunt();
    CConsoleMessage::GetInstance()->Write(
        "RanLife integrated-stop: %s", stopped ? "ok" : "already-stopped");
    return TRUE;
}

const RanLife::HuntDeployment* GLGaeaServer::GetRanLifeDeployment ( DWORD user ) const
{
    MODE_DEPLOYMENT_MAP::const_iterator field=g_RanLifeModeDeployments.find(this);
    if (field == g_RanLifeModeDeployments.end()) return NULL;
    const RanLife::HuntDeployment* deployment=field->second.Find(user);
    return deployment && deployment->active ? deployment : NULL;
}

BOOL GLGaeaServer::UpdateRanLifeDeploymentMap ( DWORD user, DWORD oldMap, DWORD newMap )
{
    RanLife::HuntDeployment* deployment=g_RanLifeModeDeployments[this].Find(user);
    if (!deployment || !deployment->active || deployment->map!=oldMap ||
        !RanLife::ValidHuntMap(newMap)) return FALSE;
    deployment->map=newMap;
    deployment->seed=(GetTickCount() ^ (user*2654435761U) ^ newMap) | 1U;
    return TRUE;
}

BOOL GLGaeaServer::TryRanLifeAutoRoute ( GLChar* actor, DWORD now )
{
    if (!actor || !actor->IsRanLifePersistent() || actor->m_wLevel<=1 ||
        actor->IsSTATE(EM_ACT_DIE) || !actor->IsSTATE(EM_GETVA_AFTER) ||
        !actor->IsValidBody() || actor->m_sTrade.Valid() ||
        !actor->IsACTION(GLAT_IDLE) || actor->m_actorMove.PathIsActive()) return FALSE;
    const RanLifeRouteSettings& settings=GetRouteSettings();
    if (!settings.enabled || actor->m_wLevel>settings.maxLevel) return FALSE;
    const DWORD user=actor->GetRanLifeUserNum();
    static DWORD nextCheck[500]={0}, checkedLevel[500]={0}, nextFarmMove[500]={0}, emptySince[500]={0};
    if (user<20050 || user>20499 || actor->m_dwCharID!=user || GetCharID(user)!=actor) return FALSE;
    const DWORD index=user-20000;
    if (checkedLevel[index]==actor->m_wLevel &&
        (LONG)(now-nextCheck[index])<0) return FALSE;
    checkedLevel[index]=actor->m_wLevel;
    nextCheck[index]=now+settings.recheckSeconds*1000;
    const RanLife::HuntDeployment* deployment=GetRanLifeDeployment(user);
    if (!deployment || deployment->map!=actor->m_sMapID.dwID) return FALSE;

    COdbcManager* db=COdbcManager::GetInstance();
    SRANLIFE_DBDESIRED desired;
    if (!db || db->GetRanLifeDesiredState(user,desired)!=DB_OK ||
        !desired.bActive || desired.dwMode!=RanLife::MODE_HUNT ||
        desired.dwMapID!=deployment->map || desired.dwRadius!=deployment->radius ||
        desired.dwFieldServerID!=GetFieldSvrID() ||
        desired.dwChannel!=DWORD(GetServerChannel())) return FALSE;

    const DWORD actorLevel=actor->m_wLevel;
    const DWORD currentMap=actor->m_sMapID.dwID;
    const WORD school=actor->m_wSchool;
    const WORD stagingMaps[3]={2,5,8};
    if (school<3 && actor->m_sMapID.wSubID==0 && actor->m_sMapID.wMainID==stagingMaps[school] &&
        actor->m_dwGuild!=CLUB_NULL)
    {
        // Preserve school staging while an exact configured PvP guild forms.
        // Guild cache may arrive after the actor; wait rather than route away.
        GLCLUB* club=GetClubMan().GetClub(actor->m_dwGuild);
        if (!club || RanLife::ConfiguredPvPGuildLeader(*actor,false,false)) return FALSE;
    }
    if (settings.preferredOnly && settings.Preferred(currentMap))
    {
        const RanLife::Hunt* hunt=m_ranLifeHunts.Get(actor->m_dwCharID);
        if (hunt && hunt->Running() && !hunt->Target().Valid() &&
            !strcmp(hunt->Status(),"searching"))
        {
            if (!emptySince[index]) emptySince[index]=now;
            if (DWORD(now-emptySince[index])>=60000U)
            {
                emptySince[index]=now;
                RanLife::Point at;
                if (ResolveRanLifeHuntSpawn(user,at))
                {
                    const DWORD radius=deployment->radius;
                    StopRanLifeHunt(actor->m_dwCharID); actor->StopRanLifeCombat();
                    if (RequestInvenRecallThisSvr(actor,actor->m_sMapID,UINT_MAX,
                        D3DXVECTOR3(at.x,at.y,at.z)))
                    {
                        actor->ResetAction(); actor->GetViewAround(); actor->ReSetSTATE(EM_ACT_WAITING);
                        StartRanLifeHunt(actor->m_dwCharID,radius);
                        CConsoleMessage::GetInstance()->Write(
                            "RanLife hunt reseed: user=%u map=%u/%u reason=no-local-monsters",
                            user,actor->m_sMapID.wMainID,actor->m_sMapID.wSubID);
                        return TRUE; // Same desired map/revision, new real-monster/navmesh anchor.
                    }
                    StartRanLifeHunt(actor->m_dwCharID,radius);
                }
            }
        }
        else emptySince[index]=0;
        if (!nextFarmMove[index]) nextFarmMove[index]=now+settings.staySeconds*1000;
        if ((LONG)(now-nextFarmMove[index])<0) return FALSE;
    }
    // Keep GM-selected hunting destinations unless routing is explicitly enabled.
    if (settings.fixedMap) return FALSE;
    DWORD currentScore=0xffffffffU,bestScore=0xffffffffU,bestMap=currentMap;
    VEC_LANDMAN lands=GetLandMan();
    for (VEC_LANDMAN_ITER it=lands.begin();it!=lands.end();++it)
    {
        GLLandMan* land=*it;
        if (!land || !RanLife::IsMonsterSpawnMap(land)) continue;
        const DWORD mapID=land->GetMapID().dwID;
        if (!RanLife::ValidHuntMap(mapID)) continue;
        if (settings.preferredOnly && !settings.Preferred(mapID)) continue;
        const SMAPNODE* map=FindMapNode(SNATIVEID(mapID));
        // A server-side relocation must not bypass the normal quest, level,
        // item or party admission requirements of the destination.
        if (!map || map->sLEVEL_REQUIRE.ISCOMPLETE(actor)!=EMREQUIRE_COMPLETE) continue;
        RanLife::UInt32 minimum=0,maximum=0,average=0,count=0;
        if (!ReadRouteMonsterProfile(land,now,minimum,maximum,average,count) ||
            count<settings.minLiveMobs || (!settings.preferredOnly &&
                !SameRouteTier(actorLevel,average,settings))) continue;
        DWORD score=settings.preferredOnly ?
            RanLife::StableMix(user ^ mapID ^ (now/(settings.staySeconds*1000)))%1000U :
            LevelDistanceScore(actorLevel,minimum,maximum,average);
        if (mapID==currentMap)
        {
            currentScore=score;
            if (score>=3) score-=3; else score=0; // small anti-thrash preference
        }
        if (score<bestScore || (score==bestScore &&
            ((mapID^user^actorLevel)&0xffffU)<((bestMap^user^actorLevel)&0xffffU)))
        { bestScore=score; bestMap=mapID; }
    }
    if (bestMap==currentMap || bestScore==0xffffffffU ||
        (!settings.preferredOnly && currentScore!=0xffffffffU &&
         bestScore+settings.hysteresis>=currentScore)) return FALSE;

    RanLife::UInt32 seed=(now ^ user ^ bestMap) | 1U;
    RanLife::Point point;
    if (!RanLife::ResolveMonsterSpawn(*this,bestMap,user,deployment->radius,seed,point))
        return FALSE;

    const SNATIVEID oldNative=actor->m_sMapID;
    const D3DXVECTOR3 oldPosition=actor->m_vPos;
    const SNATIVEID newNative(bestMap);
    const DWORD radius=deployment->radius;
    StopRanLifeHunt(actor->m_dwCharID);
    actor->StopRanLifeCombat();
    if (!RequestInvenRecallThisSvr(actor,newNative,UINT_MAX,
        D3DXVECTOR3(point.x,point.y,point.z)))
    {
        StartRanLifeHunt(actor->m_dwCharID,radius);
        return FALSE;
    }
    if (!UpdateRanLifeDeploymentMap(user,currentMap,bestMap))
    {
        const BOOL restored=RequestInvenRecallThisSvr(actor,oldNative,UINT_MAX,oldPosition);
        actor->ResetAction(); actor->GetViewAround(); actor->ReSetSTATE(EM_ACT_WAITING);
        if (restored) StartRanLifeHunt(actor->m_dwCharID,radius);
        else actor->StopRanLifeCombat(); // Desired-state maintenance will reconcile this actor.
        CConsoleMessage::GetInstance()->Write(
            "RanLife hunt route: user=%u reason=deployment-fence rollback=%s",
            user,restored ? "ok" : "failed-awaiting-reconcile");
        return FALSE;
    }
    actor->ResetAction();
    actor->GetViewAround();
    actor->ReSetSTATE(EM_ACT_WAITING);
    GLMSG::SNETPC_REQ_RECALL_FB feedback;
    feedback.emFB=EMREQ_RECALL_FB_OK;
    feedback.sMAPID=newNative;
    feedback.vPOS=actor->m_vPos;
    SENDTOAGENT(actor->m_dwClientID,&feedback);

    if (!db->MoveRanLifeDesiredHunt(user,desired.llRevision,currentMap,bestMap,
        radius,GetFieldSvrID(),DWORD(GetServerChannel())))
    {
        const BOOL restored=RequestInvenRecallThisSvr(actor,oldNative,UINT_MAX,oldPosition);
        UpdateRanLifeDeploymentMap(user,bestMap,currentMap);
        actor->ResetAction(); actor->GetViewAround(); actor->ReSetSTATE(EM_ACT_WAITING);
        feedback.sMAPID=actor->m_sMapID; feedback.vPOS=actor->m_vPos;
        SENDTOAGENT(actor->m_dwClientID,&feedback);
        if (restored) StartRanLifeHunt(actor->m_dwCharID,radius);
        else actor->StopRanLifeCombat();
        CConsoleMessage::GetInstance()->Write(
            "RanLife hunt route rollback: user=%u level=%u from=%u/%u to=%u/%u reason=desired-state-fence",
            user,actorLevel,oldNative.wMainID,oldNative.wSubID,
            newNative.wMainID,newNative.wSubID);
        return FALSE;
    }
    StartRanLifeHunt(actor->m_dwCharID,radius);
    nextFarmMove[index]=now+settings.staySeconds*1000;
    RanLife::PublishHunterFieldState(*this,*actor,now);
    CConsoleMessage::GetInstance()->Write(
        "RanLife hunt route: user=%u level=%u tier=%u from=%u/%u to=%u/%u score=%u previous=%u",
        user,actorLevel,RouteTier(actorLevel,settings)+1,oldNative.wMainID,
        oldNative.wSubID,newNative.wMainID,newNative.wSubID,bestScore,currentScore);
    return TRUE;
}

void GLGaeaServer::ClearRanLifeDeployment ( DWORD user )
{
    RanLife::HuntDeployment* deployment=g_RanLifeModeDeployments[this].Find(user);
    if (deployment) *deployment=RanLife::HuntDeployment();
}

BOOL GLGaeaServer::ResolveRanLifeHuntSpawn ( DWORD user, RanLife::Point& position )
{
    RanLife::HuntDeployment* deployment=g_RanLifeModeDeployments[this].Find(user);
    return deployment && deployment->active && RanLife::ResolveMonsterSpawn(*this,
        deployment->map,user,deployment->radius,deployment->seed,position) ? TRUE : FALSE;
}

BOOL GLGaeaServer::IsRanLifeHuntEnabled ( DWORD user ) const
{
    return GetRanLifeDeployment(user) || m_bRanLifeIntegratedActive ? TRUE : FALSE;
}

DWORD GLGaeaServer::GetRanLifeActorHuntRadius ( DWORD user ) const
{
    const RanLife::HuntDeployment* deployment=GetRanLifeDeployment(user);
    return deployment ? deployment->radius : m_dwRanLifeIntegratedRadius;
}

BOOL GLGaeaServer::StartRanLifeMode ( DWORD mode, DWORD first, DWORD count,
    DWORD mapID, DWORD radius, DWORD* scopedMask )
{
    if (!scopedMask || !RanLife::ValidModeRange(mode,first,count) ||
        !RanLife::ValidModeMap(mapID) || (mode==RanLife::MODE_HUNT && !RanLife::ValidHuntMap(mapID)) || IsReserveServerStop() ||
        (mode == RanLife::MODE_HUNT ? (radius < 50 || radius > 300) : radius != 0)) return FALSE;
    const RanLife::TownSettings& town=RanLife::GetTownSettings();
    const SNATIVEID destination(WORD(mapID & 65535U),WORD(mapID >> 16));
    GLLandMan* land=GetByMapID(destination);
    if (!land || (mode == RanLife::MODE_HUNT && !RanLife::IsMonsterSpawnMap(land)))
    {
        CConsoleMessage::GetInstance()->Write(
            "RanLife mode denied: mode=%u map=%u/%u reason=map-not-local-or-not-pve",
            mode,destination.wMainID,destination.wSubID);
        return FALSE;
    }
    if (mode != RanLife::MODE_HUNT && (!town.enabled || !town.Valid() ||
        town.firstIdentity != 20000 || town.shops != 25 || town.afk != 25 ||
        mapID != SNATIVEID(22,0).dwID || town.mapMain != 22 || town.mapSub != 0))
    {
        CConsoleMessage::GetInstance()->Write(
            "RanLife mode denied: mode=%u reason=requires-town-config-20000-25-25-map22",
            mode);
        return FALSE;
    }
    COdbcManager* db=COdbcManager::GetInstance();
    std::vector<SRANLIFE_DBIDENTITY> identities;
    if (!db || !db->IsRanLifeRegistryAvailable() ||
        db->ListRanLifeIdentities(identities,SERVER_AI_MAX_COUNT) != DB_OK) return FALSE;
    std::vector<DWORD> users;
    for (size_t i=0;i<identities.size();++i)
    {
        const SRANLIFE_DBIDENTITY& identity=identities[i];
        if (identity.dwUserNum < first || identity.dwUserNum-first >= count) continue;
        if (!identity.bEnabled || identity.dwCharNum != identity.dwUserNum) return FALSE;
        SRANLIFE_DBDESIRED desired;
        if (db->GetRanLifeDesiredState(identity.dwUserNum,desired) != DB_OK ||
            !DesiredHere(*this,desired) || desired.dwMode != mode ||
            desired.dwMapID != mapID || desired.dwRadius != radius) return FALSE;
        const RanLife::TownRole role=town.Role(identity.dwUserNum,identity.dwCharNum);
        if ((mode == RanLife::MODE_HUNT && role != RanLife::TOWN_HUNTER) ||
            (mode == RanLife::MODE_SHOP && role != RanLife::TOWN_SHOP) ||
            (mode == RanLife::MODE_AFK && role != RanLife::TOWN_AFK)) return FALSE;
        PGLCHAR existing=GetCharID(identity.dwCharNum);
        if (existing && (!existing->IsRanLifePersistent() ||
            existing->GetRanLifeUserNum() != identity.dwUserNum ||
            existing->m_sMapID != destination)) return FALSE;
        // A stale Field actor may survive an Agent restart. Never silently
        // move it or rewrite its live character data to another deployment.
        if (mode == RanLife::MODE_HUNT && existing)
        {
            const RanLife::HuntDeployment* active=GetRanLifeDeployment(identity.dwUserNum);
            if (active && (active->map != mapID || active->radius != radius)) return FALSE;
        }
        users.push_back(identity.dwUserNum);
    }
    if (users.size() != count) return FALSE;
    DWORD loaded=0, running=0;
    for (size_t i=0;i<users.size();++i)
    {
        const DWORD user=users[i];
        PGLCHAR actor=GetCharID(user);
        // Recheck immediately before each individual load/adoption, not only
        // against the possibly old bulk snapshot or the command preflight.
        SRANLIFE_DBDESIRED desired;
        if (db->GetRanLifeDesiredState(user,desired) != DB_OK ||
            !DesiredHere(*this,desired) || desired.dwMode != mode ||
            desired.dwMapID != mapID || desired.dwRadius != radius) continue;
        if (mode == RanLife::MODE_HUNT && !GetRanLifeDeployment(user))
        {
            RanLife::HuntDeployment* deployment=g_RanLifeModeDeployments[this].Find(user);
            deployment->active=true; deployment->map=mapID; deployment->radius=radius;
            deployment->seed=(GetTickCount() ^ (user*2654435761U)) | 1U;
        }
        if (!actor)
        {
            DWORD character=0;
            if (!LoadRanLifePersistentAI(user,character) || character != user)
            { ClearRanLifeDeployment(user); continue; }
            actor=GetCharID(character);
        }
        if (!actor || !actor->IsRanLifePersistent()) continue;
        ++loaded;
        RanLife::MarkModeIdentity(reinterpret_cast<RanLife::UInt32*>(scopedMask),user);
        NotifyRanLifeFieldReady(*this,actor);
        if (mode == RanLife::MODE_HUNT)
        {
            const RanLife::Hunt* hunt=m_ranLifeHunts.Get(user);
            if ((hunt && hunt->Running()) || StartRanLifeHunt(user,radius)) ++running;
        }
        else
        {
            StopRanLifeHunt(user);
            actor->StopRanLifeCombat();
        }
    }
    CConsoleMessage::GetInstance()->Write(
        "RanLife mode start: mode=%u map=%u/%u first=%u requested=%u loaded=%u hunting=%u sales=disabled",
        mode,destination.wMainID,destination.wSubID,first,count,loaded,running);
    RanLife::StatusTown(*this);
    return loaded == count ? TRUE : FALSE;
}

BOOL GLGaeaServer::StopRanLifeMode ( DWORD mode, DWORD mapID, DWORD* scopedMask )
{
    if (!scopedMask || mode < RanLife::MODE_HUNT || mode > RanLife::MODE_AFK ||
        !RanLife::ValidModeMap(mapID)) return FALSE;
    const SNATIVEID destination(WORD(mapID & 65535U),WORD(mapID >> 16));
    if (!GetByMapID(destination)) return FALSE;
    std::vector<DWORD> users;
    for (DWORD slot=0;slot<GetMaxClient();++slot)
    {
        PGLCHAR actor=GetChar(slot);
        if (!actor || !actor->IsRanLifePersistent() ||
            actor->GetRanLifeUserNum() != actor->m_dwCharID ||
            RanLife::UInt32(RanLife::IdentityMode(actor->GetRanLifeUserNum())) != mode) continue;
        const RanLife::HuntDeployment* deployment=GetRanLifeDeployment(actor->GetRanLifeUserNum());
        const DWORD ownedMap=mode == RanLife::MODE_HUNT && deployment ? deployment->map : actor->m_sMapID.dwID;
        if (ownedMap != mapID) continue;
        users.push_back(actor->GetRanLifeUserNum());
    }
    DWORD stopped=0;
    for (size_t i=0;i<users.size();++i)
    {
        const DWORD user=users[i];
        PGLCHAR actor=GetCharID(user);
        if (!actor) continue;
        SRANLIFE_DBDESIRED desired;
        COdbcManager* db=COdbcManager::GetInstance();
        if (!db || db->GetRanLifeDesiredState(user,desired) != DB_OK ||
            desired.bActive) continue; // A newer start wins over old stop traffic.
        StopRanLifeHunt(user);
        actor->StopRanLifeCombat();
        // A failed save leaves this identity and its Agent session intact.
        // The acknowledged mask contains only successfully saved/unloaded IDs.
        if (!UnloadRanLifePersistentAI(user)) continue;
        ClearRanLifeDeployment(user);
        RanLife::MarkModeIdentity(reinterpret_cast<RanLife::UInt32*>(scopedMask),user);
        ++stopped;
    }
    CConsoleMessage::GetInstance()->Write(
        "RanLife mode stop: mode=%u map=%u/%u requested=%u unloaded=%u failed=%u",
        mode,destination.wMainID,destination.wSubID,(DWORD)users.size(),stopped,
        (DWORD)users.size()-stopped);
    return stopped == users.size() ? TRUE : FALSE;
}

void GLGaeaServer::FrameMoveRanLifeDesiredPopulation ( DWORD now )
{
    if (IsReserveServerStop()) return;
    DesiredFieldState& state=g_RanLifeDesiredFields[this];
    COdbcManager* db=COdbcManager::GetInstance();
    if (!state.attempted || DWORD(now-state.readTick)>=5000)
    {
        state.attempted=true; state.readTick=now;
        std::vector<SRANLIFE_DBDESIRED> fresh;
        state.valid=db && db->ListRanLifeDesiredStates(fresh) == DB_OK;
        if (state.valid)
        {
            state.rows.swap(fresh);
            for (size_t i=0;i<state.rows.size();++i)
                ObserveFieldAdmission(state,state.rows[i],
                    DesiredHere(*this,state.rows[i]),now);
        }
        else if (!state.logTick || DWORD(now-state.logTick)>=60000)
        {
            state.logTick=now;
            CConsoleMessage::GetInstance()->Write(
                "RanLife restore paused: SQL desired-state unavailable; existing actors retained");
        }
    }
    if (!state.valid || state.rows.empty()) return;
    const DWORD maintenance=DWORD(now-state.stepTick)>=1000 ? 8U : 0U;
    if (maintenance) state.stepTick=now;
    // The 8-row/second maintenance sweep does not delay admission tickets.
    // Choose one due missing actor from <=500 cached rows, then recheck SQL.
    DWORD candidate=DWORD(-1),longestWait=0;
    for (DWORD i=0;i<state.rows.size();++i)
    {
        const SRANLIFE_DBDESIRED& row=state.rows[i];
        if (!DesiredHere(*this,row) || !row.dwMode || GetCharID(row.dwCharNum) ||
            !FieldAdmissionReady(state,row,now)) continue;
        const RanLife::AdmissionTicket* ticket=state.admission.Find(row.dwUserNum);
        const DWORD waited=now-ticket->due;
        if (candidate==DWORD(-1) || waited>longestWait)
        { candidate=i; longestWait=waited; }
    }
    if (candidate!=DWORD(-1))
    {
        const SRANLIFE_DBDESIRED& selected=state.rows[candidate];
        if (!TryFieldAdmission(state,selected,now)) candidate=DWORD(-1);
    }
    const DWORD admissions=candidate!=DWORD(-1) ? 1U : 0U;
    for (DWORD checked=0; checked<maintenance+admissions &&
        checked<state.rows.size()+admissions; ++checked)
    {
        const bool admission=admissions && checked==0;
        const SRANLIFE_DBDESIRED& cached=state.rows[admission ? candidate :
            state.cursor++ % state.rows.size()];
        if (!cached.dwMode || !cached.llRevision) continue; // No guessed migration.
        SRANLIFE_DBDESIRED desired;
        if (!db || db->GetRanLifeDesiredState(cached.dwUserNum,desired) != DB_OK)
            continue; // Failed reads never mean stopped.
        PGLCHAR actor=GetCharID(desired.dwCharNum);
        ObserveFieldAdmission(state,desired,DesiredHere(*this,desired),now);
        if (actor && (!actor->IsRanLifePersistent() ||
            actor->GetRanLifeUserNum()!=desired.dwUserNum)) continue;
        const RanLife::HuntDeployment* deployment=GetRanLifeDeployment(desired.dwUserNum);
        const bool here=DesiredHere(*this,desired);
        const bool supplyVisit=actor && here && desired.dwMode==RanLife::MODE_HUNT &&
            deployment && deployment->map==desired.dwMapID && deployment->radius==desired.dwRadius &&
            RanLife::HunterSupplyMatchesDesired(*actor,desired.dwMapID,
                static_cast<RanLife::AdmissionRevision>(desired.llRevision));
        const bool eventOwned=actor && RanLife::GMEventOwnsActor(*actor);
        const bool eventAssignment=eventOwned && here && desired.dwMode==RanLife::MODE_HUNT &&
            RanLife::GMEventFieldDesiredMatches(*this,*actor,desired.dwMapID,desired.dwRadius,desired.llRevision);
        const bool eventVisit=eventAssignment &&
            RanLife::GMEventFieldReadyProof(*this,*actor,RanLife::HunterFieldStateGeneration(*actor));
        const bool same=actor && (actor->m_sMapID.dwID==desired.dwMapID || supplyVisit || eventVisit) &&
            (!deployment || (deployment->map==desired.dwMapID &&
                deployment->radius==desired.dwRadius)) && (!eventOwned || eventAssignment);
        if (actor && (!here || !same))
        {
            // Canonical unload saves first and retains the actor on failure.
            // Never steal/reset leases to make the other owner start faster.
            if (!UnloadRanLifePersistentAI(desired.dwUserNum)) continue;
            ClearRanLifeDeployment(desired.dwUserNum);
            actor=NULL;
        }
        if (!here)
        {
            if (!actor) ClearRanLifeDeployment(desired.dwUserNum);
            continue;
        }
        if (actor && (desired.dwMode!=RanLife::MODE_HUNT || deployment)) continue;
        if (!actor && (!admission || desired.llRevision!=cached.llRevision)) continue;
        DWORD mask[16]={0};
        StartRanLifeMode(desired.dwMode,desired.dwUserNum,1,desired.dwMapID,
            desired.dwRadius,mask);
    }
}

void GLGaeaServer::QueryRanLifeIntegratedStatus ( DWORD& dwRegistry,
    DWORD& dwLoaded, DWORD& dwRegistered, DWORD& dwRunning )
{
    dwRegistry = 0;
    dwLoaded = 0;
    dwRegistered = m_ranLifeHunts.RegisteredCount();
    dwRunning = m_ranLifeHunts.RunningCount();

    COdbcManager* db = COdbcManager::GetInstance();
    std::vector<SRANLIFE_DBIDENTITY> identities;
    if (db && db->IsRanLifeRegistryAvailable() &&
        db->ListRanLifeIdentities(identities, SERVER_AI_MAX_COUNT) == DB_OK)
        dwRegistry = (DWORD)identities.size();

    for (DWORD slot=0; slot<GetMaxClient(); ++slot)
    {
        PGLCHAR actor = GetChar(slot);
        if (actor && actor->IsRanLifePersistent()) ++dwLoaded;
    }
}

void GLGaeaServer::StatusRanLifeIntegratedPopulation ()
{
    StatusRanLifePersistentAI();
    StatusRanLifeHunt();
    RanLife::StatusTown(*this);
}
