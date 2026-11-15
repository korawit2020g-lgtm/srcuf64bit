// Included by the Field skill adapter only; no socket, UI or quickslot loop.
namespace RanLife
{
    struct SkillRuntime
    {
        const GLChar* actor;
        DWORD gaea, cursor, supportCursor, nextSupport, attackCasts, buffCasts, denied;
        DWORD multiCasts,lastTargets;
        bool supportScheduled;
        SNATIVEID lastSkill;
        SkillRuntime() : actor(NULL), gaea(0), cursor(0), supportCursor(0), nextSupport(0),
            attackCasts(0), buffCasts(0), denied(0), multiCasts(0), lastTargets(0),
            supportScheduled(false), lastSkill(NATIVEID_NULL()) {}
    };

    inline SkillRuntime* GetSkillRuntime(GLChar& actor)
    {
        const DWORD user=actor.GetRanLifeUserNum();
        if (!actor.IsRanLifePersistent() || user<20000 || user>20499 ||
            actor.m_dwCharID!=user) return NULL;
        static SkillRuntime states[500];
        SkillRuntime& state=states[user-20000];
        if (state.actor!=&actor || state.gaea!=actor.m_dwGaeaID)
        {
            state=SkillRuntime(); state.actor=&actor; state.gaea=actor.m_dwGaeaID;
        }
        return &state;
    }

    // The bot rotates ready quickslots; the clientless adapter instead rotates
    // authoritative learned IDs. Never require a player's F1-F4 configuration.
    inline bool PreferSkill(DWORD candidate, DWORD selected, DWORD cursor, bool found)
    {
        if (!found) return true;
        const bool after=candidate>cursor, selectedAfter=selected>cursor;
        return after!=selectedAfter ? after : candidate<selected;
    }

    // Native IDs and the editor's displayed order are not character-level
    // requirements. Prefer the highest learned offensive tier which passed
    // the canonical readiness/range checks; rotate only within that tier.
    inline bool PreferOffensiveSkill(const GLSKILL& candidate,
        const GLSKILL* selected, DWORD cursor)
    {
        if (!selected) return true;
        const DWORD candidateTier=candidate.m_sLEARN.sLVL_STEP[0].dwLEVEL;
        const DWORD selectedTier=selected->m_sLEARN.sLVL_STEP[0].dwLEVEL;
        if (candidateTier!=selectedTier) return candidateTier>selectedTier;
        return PreferSkill(candidate.m_sBASIC.sNATIVEID.dwID,
            selected->m_sBASIC.sNATIVEID.dwID,cursor,true);
    }

    inline bool OffensiveSkill(GLChar& actor, const GLSKILL* skill,
        const SCHARSKILL& learned, bool checkReady)
    {
        if (!(skill && HunterSkillBranchAllowed(actor,skill) && learned.wLevel<SKILL::MAX_LEVEL &&
            learned.wLevel<skill->m_sBASIC.dwMAXLEVEL &&
            skill->m_sBASIC.emROLE==SKILL::EMROLE_NORMAL &&
            skill->m_sBASIC.emIMPACT_SIDE==SIDE_ENEMY &&
            (skill->m_sBASIC.emIMPACT_TAR==TAR_SPEC ||
             skill->m_sBASIC.emIMPACT_TAR==TAR_SELF ||
             skill->m_sBASIC.emIMPACT_TAR==TAR_SELF_TOSPEC ||
             skill->m_sBASIC.emIMPACT_TAR==TAR_ZONE))) return false;
        if (!checkReady) return true;
        // Match MsgReqSkill: low SP is an accepted cast with its existing
        // low-SP penalty. Missing MP, ammo, equipment and cooldown still fail.
        const EMSKILLCHECK ready=actor.CHECHSKILL(learned.sNativeID,1,false);
        return ready==EMSKILL_OK || ready==EMSKILL_NOTSP;
    }

    inline bool PrepareSkillRequest(GLChar& actor, const GLSKILL& skill,
        WORD learnedLevel, EMCROW crow, DWORD targetID, const D3DXVECTOR3& position,
        GLMSG::SNETPC_REQ_SKILL& request)
    {
        if (learnedLevel>=SKILL::MAX_LEVEL || learnedLevel>=skill.m_sBASIC.dwMAXLEVEL ||
            (crow!=CROW_PC && crow!=CROW_MOB) || targetID>=USHRT_MAX ||
            request.wTARGET_NUM!=0 ||
            !SkillMetadataFinite(position.x) || !SkillMetadataFinite(position.y) ||
            !SkillMetadataFinite(position.z)) return false;
        request.skill_id=skill.m_sBASIC.sNATIVEID;
        request.vTARPOS=position;
        request.fSum_TarRange=actor.GETSUM_TARRANGE();
        request.wBodyRadius=actor.GETBODYRADIUS();
        request.wAttRange=actor.GETATTACKRANGE();
        request.wSkillRangeApply=actor.GETSKILLRANGE_APPLY(skill,learnedLevel);
        request.wSkillRangeTar=actor.GETSKILLRANGE_TAR(skill);
        request.fAttVelo=actor.GETATTVELO();
        request.fAttVeloItem=actor.GETATT_ITEM();
        if (!request.ADDTARGET(crow,targetID)) return false;
        // ADDTARGET compacts wire size. This is a direct in-process call to
        // the strict full-structure handler, not a changed player wire format.
        request.nmg.dwSize=sizeof(request);
        return true;
    }
}
