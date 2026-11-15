// Include once at global scope in RanLifeIntegratedField.cpp after native types.
#include "RanLifeHunterBuildField.h"
#include "RanLifeGMControlPolicy.h"
#include "RanLifeGMEvent.h"

namespace RanLife
{
    UInt32 ConfiguredPvPGuildLeader(const GLChar& actor,bool requireGear,bool requireOnlineMaster)
    {
        if (!HunterProgressionIdentity(actor.IsRanLifePersistent(),actor.GetRanLifeUserNum(),actor.m_dwCharID) ||
            actor.m_wSchool>=3 || actor.m_dwGuild==CLUB_NULL || !actor.GetRanLifeFieldServer()) return 0;
        struct Settings
        {
            DWORD leaders[3][2];
            bool gear;
            Settings() : gear(false)
            {
                memset(leaders,0,sizeof(leaders));
                char path[MAX_PATH]={0};
                const DWORD length=GetModuleFileNameA(NULL,path,MAX_PATH);
                char* name=length && length<MAX_PATH ? strrchr(path,'\\') : NULL;
                if (!name || FAILED(StringCchCopyA(name+1,MAX_PATH-(name+1-path),"RanLifeHunt.ini"))) return;
                if (GetPrivateProfileIntA("PvPGuild","Enabled",0,path)!=1) return;
                gear=GetPrivateProfileIntA("PvPGuild","GearEnabled",0,path)==1;
                leaders[0][0]=GetPrivateProfileIntA("PvPGuild","School1Leader",0,path);
                leaders[1][0]=GetPrivateProfileIntA("PvPGuild","School2Leader",0,path);
                leaders[2][0]=GetPrivateProfileIntA("PvPGuild","School3Leader",0,path);
                leaders[0][1]=GetPrivateProfileIntA("PvPGuild","School1Leader2",0,path);
                leaders[1][1]=GetPrivateProfileIntA("PvPGuild","School2Leader2",0,path);
                leaders[2][1]=GetPrivateProfileIntA("PvPGuild","School3Leader2",0,path);
            }
        };
        static const Settings settings;
        if (requireGear && !settings.gear) return 0;
        GLGaeaServer& field=*actor.GetRanLifeFieldServer();
        GLCLUB* club=field.GetClubMan().GetClub(actor.m_dwGuild);
        if (!club || !club->IsMember(actor.m_dwCharID)) return 0;
        for (unsigned index=0;index<2;++index)
        {
            const DWORD leader=settings.leaders[actor.m_wSchool][index];
            if (leader<RanLifeGm::EVENT_AI_FIRST || leader>=RanLifeGm::EVENT_AI_FIRST+RanLifeGm::EVENT_AI_COUNT)
                continue;
            if (!club->IsMaster(leader) || !club->IsMember(leader)) continue;
            if (!requireOnlineMaster) return leader;
            const GLChar* master=field.GetCharID(leader);
            if (master && master->IsServerAI() && master->IsRanLifePersistent() &&
                master->GetRanLifeUserNum()==leader && master->m_dwCharID==leader &&
                master->m_wSchool==actor.m_wSchool && master->m_dwGuild==actor.m_dwGuild) return leader;
        }
        return 0;
    }

    namespace HunterBuildDetail
    {
        struct ClassPlan
        {
            DWORD charClass, available;
            bool pvp;
            HunterBuildBranch mainBranch[EMSKILLCLASS_NSIZE];
            DWORD weaponTier[4][ITEMATT_NOCARE+1];
            ClassPlan() : charClass(0), available(0), pvp(false)
            {
                memset(weaponTier,0,sizeof(weaponTier));
                for (DWORD main = 0; main < EMSKILLCLASS_NSIZE; ++main)
                    mainBranch[main] = HUNTER_BUILD_COMMON;
            }
        };

        bool Identity(const GLChar& actor)
        {
            return HunterProgressionIdentity(actor.IsRanLifePersistent(),
                actor.GetRanLifeUserNum(),actor.m_dwCharID) &&
                actor.GetRanLifeLeaseToken() && strlen(actor.GetRanLifeLeaseToken()) == 36;
        }

        const ClassPlan* Plan(const GLChar& actor)
        {
            if (!Identity(actor) || !actor.m_emClass) return NULL;
            // Supported profiles use eight class masks. Retain bounded room
            // for all native classes without scanning metadata per cast.
            const bool pvp=GMEventUsesGuildProfile(actor) || IsConfiguredPvPGuildHunter(actor);
            const DWORD ceiling=pvp ? RanLifeGm::EVENT_GUILD_SKILL : 135;
            static ClassPlan plans[64];
            ClassPlan* empty = NULL;
            for (DWORD entry = 0; entry < sizeof(plans)/sizeof(plans[0]); ++entry)
            {
                if (plans[entry].charClass == DWORD(actor.m_emClass) && plans[entry].pvp==pvp) return &plans[entry];
                if (!plans[entry].charClass && !empty) empty = &plans[entry];
            }
            if (!empty) return NULL;
            empty->charClass = DWORD(actor.m_emClass);
            empty->pvp=pvp;
            DWORD tierBranches=0;
            for (WORD main = 0; main < EMSKILLCLASS_NSIZE; ++main)
            {
                DWORD weight[4] = {0,0,0,0};
                for (WORD sub = 0; sub < GLSkillMan::MAX_CLASSSKILL; ++sub)
                {
                    const GLSKILL* skill = GLSkillMan::GetInstance().GetData(main,sub);
                    if (!skill || !(actor.m_emClass & skill->m_sLEARN.dwCLASS) ||
                        !skill->m_sBASIC.dwMAXLEVEL ||
                        skill->m_sLEARN.sLVL_STEP[0].dwLEVEL > ceiling) continue;
                    const SCHARSTATS& required = skill->m_sLEARN.sLVL_STEP[0].sSTATS;
                    const HunterBuildBranch branch = HunterBuildRequirementBranch(
                        required.wPow,required.wDex,required.wSpi);
                    if (branch != HUNTER_BUILD_COMMON)
                        weight[branch] += 1U + skill->m_sLEARN.sLVL_STEP[0].dwLEVEL;
                }
                HunterBuildBranch chosen = HUNTER_BUILD_COMMON;
                DWORD largest = 0;
                for (DWORD branch = HUNTER_BUILD_POW; branch <= HUNTER_BUILD_SPI; ++branch)
                    if (weight[branch] > largest)
                    { largest = weight[branch]; chosen = (HunterBuildBranch)branch; }
                empty->mainBranch[main] = chosen;
                if (chosen != HUNTER_BUILD_COMMON) empty->available |= 1U << chosen;
            }
            for (WORD main = 0; main < EMSKILLCLASS_NSIZE; ++main)
            for (WORD sub = 0; sub < GLSkillMan::MAX_CLASSSKILL; ++sub)
            {
                const GLSKILL* skill = GLSkillMan::GetInstance().GetData(main,sub);
                if (!skill || !(actor.m_emClass & skill->m_sLEARN.dwCLASS) ||
                    !skill->m_sBASIC.dwMAXLEVEL || skill->m_sLEARN.sLVL_STEP[0].dwLEVEL > ceiling ||
                    skill->m_sBASIC.emROLE != SKILL::EMROLE_NORMAL ||
                    skill->m_sBASIC.emIMPACT_SIDE != SIDE_ENEMY) continue;
                HunterBuildBranch branch = empty->mainBranch[main];
                if (branch == HUNTER_BUILD_COMMON)
                {
                    const SCHARSTATS& required = skill->m_sLEARN.sLVL_STEP[0].sSTATS;
                    branch = HunterBuildRequirementBranch(required.wPow,required.wDex,required.wSpi);
                }
                const DWORD tier = skill->m_sLEARN.sLVL_STEP[0].dwLEVEL + 1;
                if (pvp && tier==ceiling+1 && branch!=HUNTER_BUILD_COMMON) tierBranches |= 1U << branch;
                for (DWORD build = HUNTER_BUILD_POW; build <= HUNTER_BUILD_SPI; ++build)
                {
                    if (branch != HUNTER_BUILD_COMMON && branch != HunterBuildBranch(build)) continue;
                    for (int attack = ITEMATT_NOTHING; attack <= ITEMATT_NOCARE; ++attack)
                        if ((skill->m_sBASIC.emUSE_RITEM == SKILLATT_NOCARE ||
                            CHECHSKILL_ITEM(skill->m_sBASIC.emUSE_RITEM,GLITEM_ATT(attack))) &&
                            empty->weaponTier[build][attack] < tier)
                            empty->weaponTier[build][attack] = tier;
                }
            }
            if (tierBranches)
            {
                // Shaman support remains selectable even when the highest
                // offensive tier exists only in another branch.
                if (pvp && (actor.m_emClass & GLCC_SHAMAN)) tierBranches |= 1U << HUNTER_BUILD_SPI;
                empty->available &= tierBranches;
            }
            return empty;
        }

        EMSTATS Stat(HunterBuildBranch branch)
        {
            switch (branch)
            {
            case HUNTER_BUILD_POW: return EMPOW;
            case HUNTER_BUILD_DEX: return EMDEX;
            case HUNTER_BUILD_SPI: return EMSPI;
            default: return EMSIZE;
            }
        }

        DWORD Allocated(const SCHARSTATS& stats)
        {
            return DWORD(stats.wPow) + stats.wStr + stats.wSpi +
                stats.wDex + stats.wInt + stats.wSta;
        }

        DWORD Limit(EMSTATS stat)
        {
            switch (stat)
            {
            case EMPOW: return GLCONST_CHAR::dwPowMax;
            case EMDEX: return GLCONST_CHAR::dwDexMax;
            case EMSPI: return GLCONST_CHAR::dwSpiMax;
            default: return 0;
            }
        }

        struct RefundState
        {
            const GLChar* actor;
            DWORD gaea;
            char lease[37];
            bool reviewed;
            RefundState() : actor(NULL), gaea(0), reviewed(false) {lease[0]=0;}
        };
    }

    HunterBuildBranch HunterBuildBranchFor(const GLChar& actor)
    {
        const HunterBuildDetail::ClassPlan* plan = HunterBuildDetail::Plan(actor);
        return plan ? HunterBuildStableBranch(actor.GetRanLifeUserNum(),plan->available) : HUNTER_BUILD_COMMON;
    }

    const char* HunterBuildBranchName(const GLChar& actor)
    {
        switch (HunterBuildBranchFor(actor))
        {
        case HUNTER_BUILD_POW: return "POW";
        case HUNTER_BUILD_DEX: return "DEX";
        case HUNTER_BUILD_SPI: return "SPI";
        default: return "unavailable";
        }
    }

    bool HunterSkillBranchAllowed(const GLChar& actor, const GLSKILL* skill)
    {
        if (!skill || !(actor.m_emClass & skill->m_sLEARN.dwCLASS)) return false;
        const HunterBuildDetail::ClassPlan* plan = HunterBuildDetail::Plan(actor);
        if (!plan || !plan->available) return false;
        const WORD main = skill->m_sBASIC.sNATIVEID.wMainID;
        if (main >= EMSKILLCLASS_NSIZE) return false;
        HunterBuildBranch branch = plan->mainBranch[main];
        if (branch == HUNTER_BUILD_COMMON)
        {
            const SCHARSTATS& required = skill->m_sLEARN.sLVL_STEP[0].sSTATS;
            branch = HunterBuildRequirementBranch(required.wPow,required.wDex,required.wSpi);
        }
        return branch == HUNTER_BUILD_COMMON ||
            branch == HunterBuildStableBranch(actor.GetRanLifeUserNum(),plan->available);
    }

    UInt32 HunterWeaponSupportTier(const GLChar& actor, int itemAttack)
    {
        if (itemAttack < ITEMATT_NOTHING || itemAttack > ITEMATT_NOCARE) return 0;
        const HunterBuildDetail::ClassPlan* plan = HunterBuildDetail::Plan(actor);
        if (!plan || !plan->available) return 0;
        const HunterBuildBranch branch = HunterBuildStableBranch(actor.GetRanLifeUserNum(),plan->available);
        return plan->weaponTier[branch][itemAttack];
    }

    bool TryRepairHunterLevelStats(GLChar& actor)
    {
        const char* lease = actor.GetRanLifeLeaseToken();
        if (!lease || !memchr(lease,0,37) || !HunterBuildDetail::Identity(actor)) return false;
        GLGaeaServer& field = GLGaeaServer::GetInstance();
        if (actor.GetRanLifeFieldServer() != &field || field.GetCharID(actor.m_dwCharID) != &actor ||
            field.GetChar(actor.m_dwGaeaID) != &actor || !actor.m_pLandMan ||
            field.GetByMapID(actor.m_sMapID) != actor.m_pLandMan ||
            !field.IsRanLifeHuntEnabled(actor.GetRanLifeUserNum()) ||
            actor.m_sTrade.Valid() || actor.m_sPMarket.IsOpen() || actor.VALID_HOLD_ITEM() ||
            actor.IsSTATE(EM_REQ_LOGOUT) || !actor.IsACTION(GLAT_IDLE) ||
            actor.m_actorMove.PathIsActive() || actor.m_sCONFTING.IsCONFRONTING()) return false;
        // Validate before either native profile accessor: the accessor asserts
        // bounds and dereferences its profile pointer without a null check.
        if (actor.m_wSchool >= MAX_SCHOOL || DWORD(actor.m_CHARINDEX) >= GLCI_NUM_8CLASS ||
            CharIndexToClass(actor.m_CHARINDEX) != actor.m_emClass || !actor.m_wLevel ||
            actor.m_wLevel > (IsConfiguredPvPGuildHunter(actor) ? RanLifeGm::EVENT_MAX_LEVEL : 135)) return false;
        const EMCHARINDEX index = CharClassToIndex(actor.m_emClass);
        const bool extreme = index == GLCI_EXTREME_M || index == GLCI_EXTREME_W;
        const DWORD maximum = extreme ? GLCONST_CHAR::wMAX_EXTREME_LEVEL : GLCONST_CHAR::wMAX_LEVEL;
        if (actor.m_wLevel > maximum || !GLCONST_CHAR::VAID_CHAR_DATA2(actor.m_wSchool,index)) return false;
        const SCHARDATA2& profile = GLCONST_CHAR::GET_CHAR_DATA2(actor.m_wSchool,index);
        const DWORD perLevel = extreme ? GLCONST_CHAR::wLVL_2ndSTATS_P : GLCONST_CHAR::wLVL_STATS_P;
        // This is only the starter/level portion of native RESET_STATS. Never
        // reconstruct quest awards or reset any allocated points/skills.
        const DWORD minimum = DWORD(profile.m_wStatsPoint) + (DWORD(actor.m_wLevel)-1) * perLevel;
        const DWORD allocated = HunterBuildDetail::Allocated(actor.m_sStats);
        const DWORD current = allocated + actor.m_wStatsPoint;
        if (minimum >= USHRT_MAX || current >= USHRT_MAX || current >= minimum) return false;
        const DWORD repaired = DWORD(actor.m_wStatsPoint) + minimum - current;
        if (repaired >= USHRT_MAX) return false;
        actor.m_wStatsPoint = WORD(repaired);
        actor.MsgSendUpdateState();
        return true;
    }

    bool TryAllocateHunterBuildStat(GLChar& actor, bool allowRespec)
    {
        if (!HunterBuildDetail::Identity(actor)) return false;
        GLGaeaServer& field = GLGaeaServer::GetInstance();
        if (actor.GetRanLifeFieldServer() != &field || field.GetCharID(actor.m_dwCharID) != &actor ||
            field.GetChar(actor.m_dwGaeaID) != &actor || !actor.m_pLandMan ||
            field.GetByMapID(actor.m_sMapID) != actor.m_pLandMan ||
            !field.IsRanLifeHuntEnabled(actor.GetRanLifeUserNum()) ||
            actor.m_sTrade.Valid() || actor.m_sPMarket.IsOpen() || actor.VALID_HOLD_ITEM() ||
            actor.IsSTATE(EM_REQ_LOGOUT) || !actor.IsACTION(GLAT_IDLE) ||
            actor.m_actorMove.PathIsActive() || actor.m_sCONFTING.IsCONFRONTING()) return false;
        const EMSTATS stat = HunterBuildDetail::Stat(HunterBuildBranchFor(actor));
        if (stat == EMSIZE) return false;
        if (allowRespec)
        {
            static HunterBuildDetail::RefundState states[450];
            HunterBuildDetail::RefundState& state = states[actor.GetRanLifeUserNum()-20050];
            if (state.actor != &actor || state.gaea != actor.m_dwGaeaID ||
                strcmp(state.lease,actor.GetRanLifeLeaseToken()))
            {
                state = HunterBuildDetail::RefundState(); state.actor = &actor; state.gaea = actor.m_dwGaeaID;
                memcpy(state.lease,actor.GetRanLifeLeaseToken(),37);
            }
            if (!state.reviewed)
            {
                const DWORD spent = HunterBuildDetail::Allocated(actor.m_sStats);
                // USHRT_MAX is the native full-reset sentinel, which would
                // reconstruct rewards. Never enter that branch or overflow.
                if (spent >= USHRT_MAX || spent + actor.m_wStatsPoint >= USHRT_MAX) return false;
                state.reviewed = true;
                if (spent && spent != actor.m_sStats.GET(stat))
                {
                    const DWORD budget = spent + actor.m_wStatsPoint;
                    if (!actor.RESET_STATS(WORD(spent))) return false;
                    if (HunterBuildDetail::Allocated(actor.m_sStats) + actor.m_wStatsPoint != budget)
                        return false;
                    actor.MsgSendUpdateState();
                    return true;
                }
            }
        }
        if (!actor.m_wStatsPoint || actor.m_sStats.GET(stat) >= HunterBuildDetail::Limit(stat) ||
            actor.m_sStats.GET(stat) == USHRT_MAX) return false;
        GLMSG::SNETPC_REQ_STATSUP request;
        request.sStats.GET(stat) = 1;
        const WORD before = actor.m_wStatsPoint;
        actor.MsgProcess((NET_MSG_GENERIC*)&request);
        return actor.m_wStatsPoint < before;
    }
}
