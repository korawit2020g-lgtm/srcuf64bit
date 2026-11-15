// Included in the integrated maintenance namespace after the native skill helpers.
// Grants requested by the operator apply only to exact persistent hunter identities.
struct HunterProgressionState
{
    const GLChar* actor;
    DWORD gaea, cursor, level, stats, nextRetry, skillCeiling;
    char lease[37];
    bool complete, passChanged;
    HunterProgressionState() : actor(NULL), gaea(0), cursor(0), level(0), stats(0), nextRetry(0), skillCeiling(0), complete(false), passChanged(false) { lease[0]=0; }
};

struct HunterProgressionSettings
{
    bool enabled, maxSkills, useCards, rebuildStats, repairLevelStats;
    DWORD target;
    HunterProgressionSettings() : enabled(true), maxSkills(true), useCards(true), rebuildStats(false), repairLevelStats(false), target(150) {}
};

const HunterProgressionSettings& GetHunterProgressionSettings()
{
    static HunterProgressionSettings settings;
    static bool loaded = false;
    if (loaded) return settings;
    loaded = true;
    char path[MAX_PATH] = {0};
    const DWORD length = GetModuleFileNameA(NULL,path,MAX_PATH);
    char* name = length && length < MAX_PATH ? strrchr(path,'\\') : NULL;
    if (!name || FAILED(StringCchCopyA(name+1,MAX_PATH-(name+1-path),"RanLifeHunt.ini")))
    { settings.enabled=false; return settings; }
    const UINT enabled = GetPrivateProfileIntA("Progression","Enabled",1,path);
    const UINT skills = GetPrivateProfileIntA("Progression","MaxSkills",1,path);
    const UINT cards = GetPrivateProfileIntA("Progression","UseLevelCards",1,path);
    const UINT rebuild = GetPrivateProfileIntA("Progression","RebuildStats",0,path);
    const UINT repair = GetPrivateProfileIntA("Progression","RepairLevelStats",0,path);
    settings.target = RanLife::HunterNormalizeConfiguredTarget(GetPrivateProfileIntA("Progression","TargetLevel",150,path));
    settings.enabled = enabled==1 && skills<=1 && cards<=1 && rebuild<=1 && repair<=1 && settings.target>0 && settings.target<=150;
    settings.maxSkills=skills==1; settings.useCards=cards==1; settings.rebuildStats=rebuild==1; settings.repairLevelStats=repair==1;
    return settings;
}

bool TryHunterLevelCard(GLGaeaServer& field, GLChar& actor, DWORD target, DWORD classMaximum)
{
    GLInventory::CELL_MAP* items=actor.m_cInventory.GetItemList();
    for (GLInventory::CELL_MAP_ITER it=items->begin();it!=items->end();++it)
    {
        SINVENITEM* cell=it->second;
        if (!cell) continue;
        SITEM* item=GLItemMan::GetInstance().GetItem(cell->sItemCustom.sNativeID);
        if (!item || item->sBasicOp.emItemType!=ITEM_QITEM || !item->sDrugOp.bInstance ||
            item->sQuestionItem.emType!=QUESTION_JUMP_LEVEL ||
            !RanLife::HunterLevelCardAllowed(actor.m_wLevel,target,
                item->sQuestionItem.wParam1,classMaximum)) continue;
        GLMSG::SNET_INVEN_QITEM request;
        request.wPosX=cell->wPosX; request.wPosY=cell->wPosY;
        const WORD before=actor.m_wLevel;
        field.ReqInvenQItem(actor.m_dwClientID,actor.m_dwGaeaID,&request);
        return actor.m_wLevel>before;
    }
    return false;
}

DWORD HunterStatsFingerprint(const GLChar& actor)
{
    // Temporary self/party buffs must not rewind a bounded learning pass.
    // Native learning still checks SUMSTATS at the point of each actual grant.
    return actor.m_sStats.wPow*3U ^ actor.m_sStats.wStr*17U ^
        actor.m_sStats.wSpi*257U ^ actor.m_sStats.wDex*4099U ^
        actor.m_sStats.wInt*65537U ^ actor.m_sStats.wSta*1048583U ^
        actor.m_wStatsPoint*16777619U;
}

bool MaintainHunterProgression(GLGaeaServer& field, GLChar& actor)
{
    const DWORD user=actor.GetRanLifeUserNum();
    if (!RanLife::HunterProgressionIdentity(actor.IsRanLifePersistent(),user,actor.m_dwCharID) ||
        field.GetCharID(actor.m_dwCharID)!=&actor || !field.IsRanLifeHuntEnabled(user) ||
        actor.m_sPMarket.IsOpen() || actor.VALID_HOLD_ITEM() || actor.IsSTATE(EM_REQ_LOGOUT)) return false;
    const char* lease=actor.GetRanLifeLeaseToken();
    if (!lease || !memchr(lease,0,37) || strlen(lease)!=36) return false;
    const HunterProgressionSettings& settings=GetHunterProgressionSettings();
    const bool pvp=RanLife::IsConfiguredPvPGuildHunter(actor);
    if (!settings.enabled && !pvp) return false;
    const DWORD classMaximum=(actor.m_CHARINDEX==GLCI_EXTREME_M || actor.m_CHARINDEX==GLCI_EXTREME_W) ?
        GLCONST_CHAR::wMAX_EXTREME_LEVEL : GLCONST_CHAR::wMAX_LEVEL;
    const DWORD target=pvp ? (std::min)(DWORD(RanLifeGm::EVENT_MAX_LEVEL),classMaximum) :
        RanLife::HunterTargetLevel(settings.target,classMaximum);
    const DWORD skillCeiling=pvp ? RanLifeGm::EVENT_GUILD_SKILL : target;
    if (!target) return false;
    if (actor.m_wLevel<target)
    {
        field.StopRanLifeHunt(actor.m_dwCharID);
        actor.StopRanLifeCombat();
        if (settings.useCards && TryHunterLevelCard(field,actor,target,classMaximum)) return true;
        // Same sequential level/points/quest path as the existing Lv.up card,
        // with a four-level budget rather than a 134-level frame stall.
        const WORD startLevel=actor.m_wLevel;
        for (DWORD step=0;step<4 && actor.m_wLevel<target;++step)
        {
            const WORD before=actor.m_wLevel;
            actor.m_sExperience.lnNow=actor.GET_LEVELUP_EXP();
            GLMSG::SNETPC_REQ_LEVELUP request;
            actor.MsgProcess((NET_MSG_GENERIC*)&request);
            if (actor.m_wLevel<=before) break;
        }
        return actor.m_wLevel>startLevel;
    }
    if (!settings.maxSkills && !pvp) return false;
    static HunterProgressionState states[450];
    HunterProgressionState& state=states[user-20050];
    if (state.actor!=&actor || state.gaea!=actor.m_dwGaeaID || strcmp(state.lease,lease))
    {
        state=HunterProgressionState(); state.actor=&actor; state.gaea=actor.m_dwGaeaID;
        memcpy(state.lease,lease,37);
    }
    const DWORD stats=HunterStatsFingerprint(actor);
    if (state.level!=actor.m_wLevel || state.stats!=stats || state.skillCeiling!=skillCeiling)
    {
        state.cursor=0; state.complete=false; state.passChanged=false;
        state.level=actor.m_wLevel; state.stats=stats; state.skillCeiling=skillCeiling;
    }
    // Learning is idle maintenance, not a reason to cancel an accepted cast or
    // approach path. Empty metadata scans must let hunting/potions continue.
    if (!actor.IsACTION(GLAT_IDLE) || actor.m_actorMove.PathIsActive()) return false;
    // Separate explicit opt-in: old imported AI can have level135 but only
    // their level1 stat budget. Restore only the native level-based minimum.
    if ((pvp || settings.repairLevelStats) && RanLife::TryRepairHunterLevelStats(actor))
    {
        field.StopRanLifeHunt(actor.m_dwCharID);
        actor.StopRanLifeCombat();
        return true;
    }
    const DWORD now=GetTickCount();
    if (state.complete)
    {
        if (DWORD(now-state.nextRetry)>=0x80000000U) return false;
        // Equipment, permanent passives or prerequisites can change without
        // allocated stats changing. Retry safely at idle, never every frame.
        state.complete=false; state.passChanged=false; state.cursor=0;
    }
    // One stable native POW/DEX/SPI branch per hunter. An explicitly enabled
    // stat-only refund preserves the original spent+unspent point budget.
    for (DWORD allocated=0;allocated<8;++allocated)
        if (!RanLife::TryAllocateHunterBuildStat(actor,pvp || settings.rebuildStats)) break;
    if (HunterStatsFingerprint(actor)!=state.stats)
    {
        field.StopRanLifeHunt(actor.m_dwCharID);
        actor.StopRanLifeCombat();
        return true;
    }
    const DWORD total=EMSKILLCLASS_NSIZE*GLSkillMan::MAX_CLASSSKILL;
    DWORD changed=0;
    bool interrupted=false;
    for (DWORD scanned=0;scanned<256 && state.cursor<total && changed<8;++scanned)
    {
        PGLSKILL skill=GLSkillMan::GetInstance().GetData(
            WORD(state.cursor/GLSkillMan::MAX_CLASSSKILL),WORD(state.cursor%GLSkillMan::MAX_CLASSSKILL));
        if (!skill || !(actor.m_emClass&skill->m_sLEARN.dwCLASS) ||
            !RanLife::HunterSkillBranchAllowed(actor,skill)) { ++state.cursor; continue; }
        const SNATIVEID id=skill->m_sBASIC.sNATIVEID;
        SCHARSKILL* learned=actor.GETLEARNED_SKILL(id);
        const WORD next=learned ? WORD(learned->wLevel+1) : 0;
        if (next>=SKILL::MAX_LEVEL || next>=skill->m_sBASIC.dwMAXLEVEL ||
            skill->m_sLEARN.sLVL_STEP[next].dwLEVEL>skillCeiling)
        { ++state.cursor; continue; }
        const DWORD beforePoints=actor.m_dwSkillPoint;
        const DWORD cost=skill->m_sLEARN.sLVL_STEP[next].dwSKP;
        if (actor.m_dwSkillPoint<cost) actor.m_dwSkillPoint=cost;
        // Keep all native class, level, alignment, stats and prerequisite gates.
        if (actor.CHECKLEARNABLE_SKILL(id)!=EMSKILL_LEARN_OK)
        { actor.m_dwSkillPoint=beforePoints; ++state.cursor; continue; }
        if (!interrupted)
        {
            field.StopRanLifeHunt(actor.m_dwCharID);
            actor.StopRanLifeCombat();
            interrupted=true;
        }
        if (!learned) actor.TryRanLifeAutoLearnSkill(id);
        else
        {
            GLMSG::SNETPC_REQ_SKILLUP request; request.skill_id=id;
            actor.MsgProcess((NET_MSG_GENERIC*)&request);
        }
        actor.m_dwSkillPoint=beforePoints; // Explicit AI-only skill grant, no persistent points inflation.
        learned=actor.GETLEARNED_SKILL(id);
        if (!learned || learned->wLevel!=next) { ++state.cursor; continue; }
        state.passChanged=true;
        ++changed;
    }
    if (state.cursor>=total)
    {
        // A second bounded pass may unlock skills whose prerequisite was later
        // in the table. Never retry forever when all remaining gates deny.
        state.complete=!state.passChanged;
        state.passChanged=false;
        if (!state.complete) state.cursor=0;
        else state.nextRetry=now+30000U;
    }
    return changed!=0;
}
