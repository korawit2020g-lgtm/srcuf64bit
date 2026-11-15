#include "stdafx.h"
#include "../GLGaeaServer.h"
#include "RanLifeTownField.h"
#include "RanLifeGMEvent.h"
#include "RanLifeAdmissionPolicy.h"
#include "../stl_Func.h"
#include "../GLPVPTyrannyField.h"
#include "../GLPVPSchoolWarsField.h"
#include "../GLPVPCaptureTheFlagField.h"
#include "../GLPVPEmperiumField.h"
#include "../BotAttackPolicy.h"
#include "RanLifeSkillMetadata.h"
#include "RanLifeHunterBuildField.h"
#include "RanLifeSkillField.inl"
#include "RanLifeMobTargetsField.inl"
#include "RanLifeMobSkillCastField.inl"
#include "RanLifePartyBuffField.inl"

// Implemented beside the canonical inventory maintenance helpers.
BOOL RanLifePrepareStarterEquipment(GLChar& actor);
BOOL RanLifePrepareRangedSupply(GLChar& actor);

bool GLChar::IsRanLifeOffensiveTargetInRange(const GLSKILL* skill,
        WORD level, GLACTOR* target, bool active)
    {
        if (!skill || !target || level>=SKILL::MAX_LEVEL ||
            level>=skill->m_sBASIC.dwMAXLEVEL) return false;
        // Ground spells need two independent checks. The canonical zone test
        // measures target-to-center only; centering on a distant mob must not
        // accidentally make its casting distance zero. Use the existing bot
        // approach range before submitting the same canonical skill request.
        const D3DXVECTOR3 center=active ? m_TargetID.vPos : target->GetPosition();
        if (skill->m_sBASIC.emIMPACT_TAR==TAR_ZONE)
        {
            const D3DXVECTOR3 difference=GetPosition()-center;
            const float distance=D3DXVec3Length(&difference);
            const float castRange=float(target->GetBodyRadius())+
                GETBODYRADIUS()+GETSKILLRANGE_TAR(*skill)+2.0f;
            if (!RanLife::SkillMetadataFinite(distance) || distance>castRange) return false;
        }
        D3DXVECTOR3 origin(0,0,0), angle(0,0,0);
        return IsSkillTargetInRange(skill,level,target,0,origin,angle,center);
    }

bool GLChar::IsRanLifeSupportTargetInRange(const GLSKILL* skill, WORD level,
    GLACTOR* target, WORD targetIndex, const D3DXVECTOR3& center) const
{
    if (!skill || !target || level>=SKILL::MAX_LEVEL ||
        level>=skill->m_sBASIC.dwMAXLEVEL || targetIndex>=EMTARGET_NET ||
        !RanLife::SkillMetadataFinite(center.x) || !RanLife::SkillMetadataFinite(center.y) ||
        !RanLife::SkillMetadataFinite(center.z)) return false;
    if (skill->m_sBASIC.emIMPACT_TAR==TAR_ZONE)
    {
        const D3DXVECTOR3 difference=GetPosition()-center;
        const float distance=D3DXVec3Length(&difference);
        const float castRange=float(target->GetBodyRadius())+GETBODYRADIUS()+GETSKILLRANGE_TAR(*skill)+2.0f;
        if (!RanLife::SkillMetadataFinite(distance) || distance>castRange) return false;
    }
    D3DXVECTOR3 origin=center, angle=center-GetPosition();
    return IsSkillTargetInRange(skill,level,target,targetIndex,origin,angle,center);
}

bool GLChar::IsRanLifeMobSkillTargetInRange(const GLSKILL* skill,WORD level,
    GLACTOR* target,WORD targetIndex,const D3DXVECTOR3& origin,
    const D3DXVECTOR3& angle,const D3DXVECTOR3& center) const
{
    if(!skill || !target || level>=SKILL::MAX_LEVEL || level>=skill->m_sBASIC.dwMAXLEVEL ||
        targetIndex>=EMTARGET_NET || !RanLife::SkillMetadataFinite(origin.x) ||
        !RanLife::SkillMetadataFinite(origin.y) || !RanLife::SkillMetadataFinite(origin.z) ||
        !RanLife::SkillMetadataFinite(angle.x) || !RanLife::SkillMetadataFinite(angle.y) ||
        !RanLife::SkillMetadataFinite(angle.z) || !RanLife::SkillMetadataFinite(center.x) ||
        !RanLife::SkillMetadataFinite(center.y) || !RanLife::SkillMetadataFinite(center.z))return false;
    D3DXVECTOR3 nativeOrigin=origin,nativeAngle=angle;
    return IsSkillTargetInRange(skill,level,target,targetIndex,nativeOrigin,nativeAngle,center);
}

BOOL GLChar::IsRanLifeMobSkillCast() const
{
    return m_pGLGaeaServer && RanLife::IsHunterMobSkillCast(*m_pGLGaeaServer,
        const_cast<GLChar&>(*this),m_idACTIVESKILL,m_wTARNUM,m_sTARIDS) ? TRUE : FALSE;
}

    BOOL GLChar::IsRanLifeTacticalMap () const
{
    if (!m_pLandMan) return FALSE;
    if (m_pLandMan->m_bPVPTyrannyMap)
        return GLPVPTyrannyField::GetInstance().IsBattle() ? TRUE : FALSE;
    if (m_pLandMan->m_bPVPSchoolWarsMap)
        return GLPVPSchoolWarsField::GetInstance().IsBattle() ? TRUE : FALSE;
    if (m_pLandMan->m_bPVPCaptureTheFlagMap)
        return GLPVPCaptureTheFlagField::GetInstance().IsBattle() ? TRUE : FALSE;
    if (m_pLandMan->m_bPVPEmperiumMap)
        return GLPVPEmperiumField::GetInstance().IsBattle() ? TRUE : FALSE;
    return FALSE;
}

BOOL GLChar::CanRunRanLifeTactical ()
{
    GLPrivateMarket& market = m_sPMarket;
    return IsRanLifePersistent() && RanLife::GetTownRole(*this) == RanLife::TOWN_HUNTER &&
        IsRanLifeTacticalMap() && m_pGLGaeaServer &&
        !m_bIsAFK && !m_pGLGaeaServer->IsReserveServerStop() &&
        IsSTATE(EM_GETVA_AFTER) && !IsSTATE(EM_REQ_LOGOUT) &&
        !IsSTATE(EM_ACT_DIE) && !m_bSTATE_STUN && !m_bPassenger &&
        !m_bVehicle && !market.IsOpen() && !m_pLandMan->IsPeaceZone() &&
        (IsACTION(GLAT_IDLE) || IsACTION(GLAT_MOVE) ||
         IsACTION(GLAT_ATTACK) || IsACTION(GLAT_SKILL) || IsACTION(GLAT_SHOCK));
}

BOOL GLChar::BeginRanLifeTacticalMove ( const D3DXVECTOR3& target, BOOL bRun )
{
    RanLife::Point point(target.x, target.y, target.z);
    if (!CanRunRanLifeTactical() || !point.IsValid() ||
        m_actorMove.PathIsActive()) return FALSE;
    if (IsACTION(GLAT_ATTACK) || IsACTION(GLAT_SKILL)) StopRanLifeCombat();
    if (!(IsACTION(GLAT_IDLE) || IsACTION(GLAT_MOVE))) return FALSE;
    if (bRun) SetSTATE(EM_ACT_RUN);
    else ReSetSTATE(EM_ACT_RUN);
    if (!BeginMovePath(target) || !m_actorMove.PathIsActive())
    { StopRanLifeMove(); return FALSE; }
    return TRUE;
}

BOOL GLChar::BeginRanLifePvpAttack ( DWORD targetGaeaID, DWORD comboStep )
{
    if (!CanRunRanLifeTactical() || !IsValidBody() || !IsACTION(GLAT_IDLE) ||
        m_actorMove.PathIsActive() || m_pGLGaeaServer->m_bEmptyMsg) return FALSE;
    PGLCHAR target = m_pGLGaeaServer->GetChar(targetGaeaID);
    if (!target || target == this || target->m_pLandMan != m_pLandMan ||
        !target->IsValidBody() || target->IsSTATE(EM_ACT_DIE) ||
        !IsReActionable(target, true)) return FALSE;
    if (IsSTATE(EM_ACT_PEACEMODE))
    {
        ReSetSTATE(EM_ACT_PEACEMODE);
        GLMSG::SNETPC_MOVESTATE_BRD state;
        state.dwGaeaID = m_dwGaeaID; state.dwActState = m_dwActState;
        SendMsgViewAround((NET_MSG_GENERIC*)&state);
    }

    // Rotate through every currently usable offensive skill. The canonical
    // MsgReqSkill path still owns range, SP, cooldown, side and event rules.
    DWORD eligible = 0;
    SKILL_MAP_ITER current = m_ExpSkills.begin();
    for (; current != m_ExpSkills.end(); ++current)
    {
        const SCHARSKILL& learned = current->second;
        PGLSKILL skill = GLSkillMan::GetInstance().GetData(learned.sNativeID);
        if (!RanLife::OffensiveSkill(*this,skill,learned,true) ||
            !IsRanLifeOffensiveTargetInRange(skill,learned.wLevel,target)) continue;
        ++eligible;
    }
    if (eligible)
    {
        DWORD selectedIndex = comboStep % eligible;
        for (current = m_ExpSkills.begin(); current != m_ExpSkills.end(); ++current)
        {
            const SCHARSKILL& learned = current->second;
            PGLSKILL skill = GLSkillMan::GetInstance().GetData(learned.sNativeID);
            if (!RanLife::OffensiveSkill(*this,skill,learned,true) ||
                !IsRanLifeOffensiveTargetInRange(skill,learned.wLevel,target)) continue;
            if (selectedIndex--) continue;

            GLMSG::SNETPC_REQ_SKILL request;
            if (!RanLife::PrepareSkillRequest(*this,*skill,learned.wLevel,CROW_PC,
                targetGaeaID,target->GetPosition(),request)) return FALSE;
            if (SUCCEEDED(MsgReqSkill((NET_MSG_GENERIC*)&request)) &&
                IsACTION(GLAT_SKILL)) return TRUE;
            break;
        }
        if (!IsACTION(GLAT_IDLE)) return FALSE;
    }
    return SUCCEEDED(BeginNormalAttack(CROW_PC, targetGaeaID, 0)) &&
        IsACTION(GLAT_ATTACK);
}


float RanLife::GMEventApproachRange(GLChar& actor,GLACTOR& target,bool& canCast)
{
    canCast=false;
    const GLSKILL* selected=NULL;
    WORD rank=0;
    for(GLChar::SKILL_MAP_ITER i=actor.m_ExpSkills.begin();i!=actor.m_ExpSkills.end();++i)
    {
        const SCHARSKILL& learned=i->second;
        const GLSKILL* skill=GLSkillMan::GetInstance().GetData(learned.sNativeID);
        if(!OffensiveSkill(actor,skill,learned,false) ||
            !GMEventOffensiveSkillAllowed(actor,(std::max)(
                skill->m_sLEARN.sLVL_STEP[0].dwLEVEL,skill->m_sLEARN.sLVL_STEP[learned.wLevel].dwLEVEL)) ||
            !skill->m_sAPPLY.sDATA_LVL[learned.wLevel].wTARNUM)continue;
        const bool ready=OffensiveSkill(actor,skill,learned,true);
        if(ready && actor.IsRanLifeOffensiveTargetInRange(skill,learned.wLevel,&target))canCast=true;
        // Keep the preferred branch skill's distance while it cools down.
        if(PreferOffensiveSkill(*skill,selected,0))
        {
            selected=skill;
            rank=learned.wLevel;
        }
    }
    const float bodies=float(actor.GETBODYRADIUS())+target.GetBodyRadius();
    if(!GMEventUsesGuildProfile(actor))
    {
        float normal=bodies+actor.GETATTACKRANGE();
        if(actor.ISLONGRANGE_ARMS())normal+=actor.GETSUM_TARRANGE();
        const D3DXVECTOR3 delta=actor.GetPosition()-target.GetPosition();
        if(!BotAttackPolicy::NeedsApproach(D3DXVec3Length(&delta),normal,false))canCast=true;
    }
    if(!selected)
    {
        if(GMEventUsesGuildProfile(actor))return 0.0f;
        float normal=bodies+actor.GETATTACKRANGE();
        if(actor.ISLONGRANGE_ARMS())normal+=actor.GETSUM_TARRANGE();
        return BotAttackPolicy::StandOff(normal);
    }
    float radius=bodies+actor.GETSKILLRANGE_TAR(*selected);
    if(selected->m_sBASIC.emIMPACT_TAR==TAR_SELF && selected->m_sBASIC.emIMPACT_REALM==REALM_ZONE)
        radius=BotAttackPolicy::SelfAreaRadius(float(actor.GETBODYRADIUS()),float(actor.GETSKILLRANGE_APPLY(*selected,rank)));
    else if(selected->m_sBASIC.emIMPACT_TAR==TAR_SELF_TOSPEC ||
        (selected->m_sBASIC.emIMPACT_TAR==TAR_SPEC && selected->m_sBASIC.emIMPACT_REALM==REALM_FANWIZE))
        radius=bodies+actor.GETSKILLRANGE_APPLY(*selected,rank);
    return SkillMetadataFinite(radius) ? BotAttackPolicy::StandOff(radius) : 0.0f;
}

BOOL GLChar::BeginRanLifeEventAttack ( DWORD crow, DWORD targetID )
{
    if(!m_pGLGaeaServer || !RanLife::GMEventOwnsActor(*this) || !CanRunRanLifeTactical() ||
        !IsACTION(GLAT_IDLE) || m_actorMove.PathIsActive() || targetID>=USHRT_MAX ||
        (crow!=CROW_PC && crow!=CROW_MOB))return FALSE;
    STARGETID nativeTarget((EMCROW)crow,targetID);
    GLACTOR* target=m_pGLGaeaServer->GetTarget(m_pLandMan,nativeTarget);
    if(!target || !RanLife::GMEventTargetCandidate(*m_pGLGaeaServer,*this,*target))return FALSE;
    if(IsSTATE(EM_ACT_PEACEMODE))
    {
        ReSetSTATE(EM_ACT_PEACEMODE);GLMSG::SNETPC_MOVESTATE_BRD state;
        state.dwGaeaID=m_dwGaeaID;state.dwActState=m_dwActState;SendMsgViewAround(&state.nmg);
    }
    const bool guildProfile=RanLife::GMEventUsesGuildProfile(*this);
    const GLSKILL* chosen=NULL;const SCHARSKILL* learned=NULL;
    for(SKILL_MAP_ITER i=m_ExpSkills.begin();i!=m_ExpSkills.end();++i)
    {
        const SCHARSKILL& candidate=i->second;
        const GLSKILL* skill=GLSkillMan::GetInstance().GetData(candidate.sNativeID);
        if(RanLife::OffensiveSkill(*this,skill,candidate,true) &&
            RanLife::GMEventOffensiveSkillAllowed(*this,(std::max)(
                skill->m_sLEARN.sLVL_STEP[0].dwLEVEL,skill->m_sLEARN.sLVL_STEP[candidate.wLevel].dwLEVEL)) &&
            skill->m_sAPPLY.sDATA_LVL[candidate.wLevel].wTARNUM>0 &&
            IsRanLifeOffensiveTargetInRange(skill,candidate.wLevel,target) &&
            RanLife::PreferOffensiveSkill(*skill,chosen,0)){chosen=skill;learned=&candidate;}
    }
    if(chosen && learned)
    {
        GLMSG::SNETPC_REQ_SKILL request;const WORD rank=learned->wLevel;
        const D3DXVECTOR3 center=target->GetPosition();
        if(!RanLife::PrepareSkillRequest(*this,*chosen,rank,(EMCROW)crow,targetID,center,request))return FALSE;
        WORD limit=chosen->m_sAPPLY.sDATA_LVL[rank].wTARNUM;
        if(limit>EMTARGET_NET)limit=EMTARGET_NET;
        if(chosen->m_sBASIC.emIMPACT_TAR==TAR_SELF_TOSPEC)
        {const LONGLONG pierce=LONGLONG(chosen->m_sAPPLY.sDATA_LVL[rank].wPIERCENUM)+GETSUM_PIERCE()+1;
            if(pierce<=0)return FALSE;if(pierce<limit)limit=WORD(pierce);}
        // Native geometry and target counts decide AoE membership. Never turn
        // a flag NPC or a normal farming mob into an event objective.
        if(crow==CROW_PC)
        {
            GLCHARNODE* node=m_pLandMan->m_GlobPCList.m_pHead;
            for(DWORD scanned=0;node && scanned<m_pGLGaeaServer->GetMaxClient() && request.wTARGET_NUM<limit;node=node->pNext,++scanned)
            {
                GLChar* pc=node->Data;if(!pc || pc==target || !RanLife::GMEventTargetCandidate(*m_pGLGaeaServer,*this,*pc) ||
                    !IsRanLifeSupportTargetInRange(chosen,rank,pc,request.wTARGET_NUM,center))continue;
                request.ADDTARGET(CROW_PC,pc->m_dwGaeaID);
            }
        }
        else
        {
            for(DWORD scanned=0;scanned<MAXCROW && request.wTARGET_NUM<limit;++scanned)
            {
                GLCrow* mob=m_pLandMan->GetCrow(scanned);if(!mob || mob==target || !RanLife::GMEventTargetCandidate(*m_pGLGaeaServer,*this,*mob) ||
                    !IsRanLifeSupportTargetInRange(chosen,rank,mob,request.wTARGET_NUM,center))continue;
                request.ADDTARGET(CROW_MOB,mob->m_dwGlobID);
            }
        }
        request.nmg.dwSize=sizeof(request);
        if(!RanLife::GMEventArmSkill(*this,request.skill_id.dwID,rank,request.wTARGET_NUM,request.sTARGET_IDS,request.vTARPOS))return FALSE;
        if(SUCCEEDED(MsgReqSkill(&request.nmg)) && IsACTION(GLAT_SKILL))
        {
            if(RanLife::GMEventConfirmSkill(*this,m_idACTIVESKILL.dwID,rank,m_wTARNUM,m_sTARIDS))return TRUE;
            StopRanLifeCombat();return FALSE;
        }
        RanLife::GMEventCancelSkill(*this);
        if(!IsACTION(GLAT_IDLE))return FALSE;
    }
    return !guildProfile && SUCCEEDED(BeginNormalAttack((EMCROW)crow,targetID,0)) && IsACTION(GLAT_ATTACK);
}

const char* GLChar::GetRanLifeHuntBlockReason ()
{
    GLPrivateMarket& market = m_sPMarket;
    if (!IsServerAI()) return "not-server-ai";
    if (RanLife::GetTownRole(*this) != RanLife::TOWN_HUNTER) return "town-role";
    if (!m_pLandMan || !m_pGLGaeaServer) return "no-field";
    const RanLife::HuntDeployment* deployment=m_pGLGaeaServer->GetRanLifeDeployment(GetRanLifeUserNum());
    if (deployment && deployment->map!=m_sMapID.dwID) return "deployment-map";
    if (!RanLife::NoviceSchoolMapAllowed(m_wLevel,m_wSchool,m_sMapID.dwID))
        return "novice-school-mismatch";
    if (m_bIsAFK) return "afk";
    if (m_pGLGaeaServer->IsReserveServerStop()) return "server-stopping";
    if (!IsSTATE(EM_GETVA_AFTER)) return "not-ready";
    if (IsSTATE(EM_REQ_LOGOUT)) return "logout";
    if (IsSTATE(EM_ACT_DIE) || !m_sHP.wNow) return "dead";
    if (IsSTATE(EM_ACT_WAITING)) return "waiting";
    if (!IsValidBody()) return "invalid-body";
    if (m_bSTATE_STUN) return "stunned";
    if (m_bPassenger) return "passenger";
    if (m_bVehicle) return "vehicle";
    if (market.IsOpen()) return "market";
    if (m_sTrade.Valid()) return "trade";
    if (!(IsACTION(GLAT_IDLE) || IsACTION(GLAT_MOVE) ||
          IsACTION(GLAT_ATTACK) || IsACTION(GLAT_SKILL) || IsACTION(GLAT_SHOCK))) return "action";
    // Long-range weapons are valid. Their authoritative range is used by
    // ReadMob and BeginNormalAttack just like a normal player request.
    if (m_dwPetGUID != GAEAID_NULL) return "pet";
    for (int i=0; i<SKILL_SUMMON_MAX_CLIENT_NUM; ++i)
        if (m_dwSummonGUID_FLD[i] != GAEAID_NULL) return "summon";
    const EMSLOT slots[] = { GetCurRHand(), GetCurLHand() };
    for (int i=0; i<2; ++i)
    {
        SITEM* item = GET_SLOT_ITEMDATA(slots[i]);
        // Native arrows, charms and bullets are consumable instance items.
        // They are valid ranged supplies, not unsupported instance weapons.
        if (item && item->sDrugOp.bInstance &&
            item->sBasicOp.emItemType!=ITEM_ARROW &&
            item->sBasicOp.emItemType!=ITEM_CHARM &&
            item->sBasicOp.emItemType!=ITEM_BULLET) return "instance-weapon";
    }
    // School maps 2/0, 5/0 and 8/0 are marked as peace maps even though
    // their outer grounds contain normal PvE mobs.  Peace protects players
    // from PvP; it must not prevent a Ran Life actor from hunting CROW_MOB.
    // Tactical/PvP admission keeps its separate peace-zone guard above.
    if (m_pLandMan->IsClubBattleZone() || m_pLandMan->m_bGuidBattleMap ||
        m_pLandMan->m_bClubDeathMatchMap || m_pLandMan->m_bPVPFreePKMap)
        return "pvp-zone";
    if (m_pLandMan->m_bPVPTyrannyMap || m_pLandMan->m_bPVPSchoolWarsMap ||
        m_pLandMan->m_bPVPCaptureTheFlagMap || m_pLandMan->m_bPVPEmperiumMap)
        return "event-zone";
    if (m_pLandMan->IsInstantMap()) return "instant-map";
    return NULL;
}

BOOL GLChar::CanRunRanLifeHunt ()
{
    return GetRanLifeHuntBlockReason() == NULL ? TRUE : FALSE;
}

BOOL GLChar::CanUseRanLifeSelfBuff ( SNATIVEID skillID )
{
    if (!IsRanLifePersistent() || GetRanLifeUserNum()!=m_dwCharID ||
        !m_pGLGaeaServer || !m_pLandMan || !IsValidBody() ||
        m_pGLGaeaServer->GetCharID(m_dwCharID)!=this ||
        m_pGLGaeaServer->GetChar(m_dwGaeaID)!=this ||
        RanLife::GetTownRole(*this)!=RanLife::TOWN_HUNTER ||
        (!CanRunRanLifeHunt() && !RanLife::GMEventAllowsSupport(*this)) ||
        !m_pGLGaeaServer->IsRanLifeHuntEnabled(GetRanLifeUserNum())) return FALSE;
    const SCHARSKILL* learned=GETLEARNED_SKILL(skillID);
    PGLSKILL skill=GLSkillMan::GetInstance().GetData(skillID);
    return learned && RanLife::HunterSkillBranchAllowed(*this,skill) &&
        RanLife::IsSupportedSelfBuff(skill,learned->wLevel) ? TRUE : FALSE;
}

BOOL GLChar::IsRanLifeSelfBuffAction ()
{
    if (m_pGLGaeaServer && RanLife::IsHunterPartyBuffCast(*m_pGLGaeaServer,*this,
        m_idACTIVESKILL,m_wTARNUM,m_sTARIDS)) return TRUE;
    return IsACTION(GLAT_SKILL) && CanUseRanLifeSelfBuff(m_idACTIVESKILL) &&
        m_TargetID.emCrow==CROW_PC && m_TargetID.dwID==m_dwGaeaID &&
        m_wTARNUM==1 && m_sTARIDS[0].GETCROW()==CROW_PC &&
        m_sTARIDS[0].GETID()==m_dwGaeaID ? TRUE : FALSE;
}

BOOL GLChar::IsRanLifeSelfBuffCast ()
{
    if (m_pGLGaeaServer && RanLife::IsHunterPartyBuffCast(*m_pGLGaeaServer,*this,
        m_idACTIVESKILL,m_wTARNUM,m_sTARIDS)) return TRUE;
    const SCHARSKILL* learned=GETLEARNED_SKILL(m_idACTIVESKILL);
    // End a looped support animation after its first applied buff rather than
    // paying and recasting at every loop. The action remains busy until idle.
    return learned && !ISHAVE_BUFF(m_idACTIVESKILL,learned->wLevel+1) &&
        IsRanLifeSelfBuffAction() ? TRUE : FALSE;
}

BOOL GLChar::TryRanLifeSelfBuff ( DWORD now )
{
    RanLife::SkillRuntime* state=RanLife::GetSkillRuntime(*this);
    if (!state || !m_pGLGaeaServer || m_pGLGaeaServer->m_bEmptyMsg) return FALSE;
    // A wounded support caster must still be able to heal itself/its party.
    // Native resources, geometry and immutable AI target proofs remain gates.
    if (RanLife::TryHunterPartySupport(*m_pGLGaeaServer,*this,now))
    {
        if(IsACTION(GLAT_SKILL)){++state->buffCasts;state->lastSkill=m_idACTIVESKILL;}
        return TRUE;
    }
    if (!IsACTION(GLAT_IDLE) || m_actorMove.PathIsActive() || !m_sHP.wMax ||
        DWORD(m_sHP.wNow)*100 < DWORD(m_sHP.wMax)*60) return FALSE;
    if (state->supportScheduled && LONG(now-state->nextSupport)<0) return FALSE;
    state->supportScheduled=true;
    state->nextSupport=now+5000+(m_dwCharID%1000);
    SKILL_MAP_ITER selected=m_ExpSkills.end();
    for (SKILL_MAP_ITER i=m_ExpSkills.begin(); i!=m_ExpSkills.end(); ++i)
    {
        const SCHARSKILL& learned=i->second;
        if (!CanUseRanLifeSelfBuff(learned.sNativeID) ||
            ISHAVE_BUFF(learned.sNativeID,learned.wLevel+1) ||
            GLCHARLOGIC::CHECHSKILL(learned.sNativeID,1,false)!=EMSKILL_OK) continue;
        if (RanLife::PreferSkill(learned.sNativeID.dwID,
            selected==m_ExpSkills.end() ? 0 : selected->second.sNativeID.dwID,
            state->supportCursor,selected!=m_ExpSkills.end())) selected=i;
    }
    if (selected==m_ExpSkills.end()) return FALSE;
    const SCHARSKILL& learned=selected->second;
    state->supportCursor=learned.sNativeID.dwID;
    PGLSKILL skill=GLSkillMan::GetInstance().GetData(learned.sNativeID);
    GLMSG::SNETPC_REQ_SKILL request;
    if (!RanLife::PrepareSkillRequest(*this,*skill,learned.wLevel,CROW_PC,
        m_dwGaeaID,GetPosition(),request)) return FALSE;
    if (SUCCEEDED(MsgReqSkill((NET_MSG_GENERIC*)&request)) && IsACTION(GLAT_SKILL))
    {
        ++state->buffCasts; state->lastSkill=learned.sNativeID;
        return TRUE;
    }
    ++state->denied;
    return FALSE; // One actual attempt per support interval, not a burst.
}

BOOL GLChar::IsRanLifeMobInRange ( PGLCROW mob )
{
    if (!mob || mob->m_pLandMan!=m_pLandMan || !mob->IsValidBody()) return FALSE;
    // An accepted skill consumes cooldown/resources before its impact frame.
    // Revalidate that exact active skill's geometry, not its readiness again.
    if (IsACTION(GLAT_SKILL) && m_TargetID.emCrow==CROW_MOB &&
        m_TargetID.dwID==mob->m_dwGlobID)
    {
        const SCHARSKILL* learned=GETLEARNED_SKILL(m_idACTIVESKILL);
        PGLSKILL skill=GLSkillMan::GetInstance().GetData(m_idACTIVESKILL);
        return learned && RanLife::OffensiveSkill(*this,skill,*learned,false) &&
            IsRanLifeOffensiveTargetInRange(skill,learned->wLevel,mob,true) ? TRUE : FALSE;
    }
    const float distance=D3DXVec3Length(&D3DXVECTOR3(m_vPos-mob->GetPosition()));
    if (!RanLife::SkillMetadataFinite(distance)) return FALSE;
    float normalRange=float(mob->GetBodyRadius())+GETBODYRADIUS()+GETATTACKRANGE()+2;
    if (ISLONGRANGE_ARMS()) normalRange+=GETSUM_TARRANGE();
    const bool normalInRange=!BotAttackPolicy::NeedsApproach(distance,normalRange-1.0f,false);
    if (IsACTION(GLAT_ATTACK)) return normalInRange ? TRUE : FALSE;
    // A longer normal/low-tier range must not park a hunter outside its
    // highest ready branch skill. Geometry stays canonical; approach until
    // at least one ready skill of that highest tier can reach the target.
    DWORD highestReadyTier=0;
    bool haveReady=false, highestInRange=false;
    for (SKILL_MAP_ITER i=m_ExpSkills.begin(); i!=m_ExpSkills.end(); ++i)
    {
        const SCHARSKILL& learned=i->second;
        PGLSKILL skill=GLSkillMan::GetInstance().GetData(learned.sNativeID);
        if (!RanLife::OffensiveSkill(*this,skill,learned,true)) continue;
        const DWORD tier=skill->m_sLEARN.sLVL_STEP[0].dwLEVEL;
        if (!haveReady || tier>highestReadyTier)
        { haveReady=true; highestReadyTier=tier; highestInRange=false; }
        if (tier==highestReadyTier &&
            IsRanLifeOffensiveTargetInRange(skill,learned.wLevel,mob)) highestInRange=true;
    }
    return haveReady ? (highestInRange ? TRUE : FALSE) : (normalInRange ? TRUE : FALSE);
}

namespace
{
    bool TryPartyBuffBeforeRanLifeAttack(GLChar& actor,DWORD now)
    {
        GLGaeaServer* field=actor.GetRanLifeFieldServer();
        // Every offensive idle boundary gets the same support priority as
        // maintenance. Never interrupt a live skill or re-enter hunt Stop
        // through the movement/follow controller from inside Hunt::Frame.
        return field && actor.IsACTION(GLAT_IDLE) && !actor.m_actorMove.PathIsActive() &&
            RanLife::TryHunterPartyBuff(*field,actor,now);
    }
}

BOOL GLChar::BeginRanLifeAttack ( DWORD mobID )
{
    if (!CanRunRanLifeHunt() || !IsValidBody() || !IsACTION(GLAT_IDLE) ||
        m_actorMove.PathIsActive() || m_pGLGaeaServer->m_bEmptyMsg) return FALSE;
    if (!m_pGLGaeaServer->ValidateRanLifeHit(*this,mobID)) return FALSE;
    PGLCROW mob = m_pLandMan ? m_pLandMan->GetCrow(mobID) : NULL;
    if (!mob || !mob->IsValidBody() || mob->GetCrow() != CROW_MOB) return FALSE;
    if (TryPartyBuffBeforeRanLifeAttack(*this,GetTickCount())) return FALSE;
    if (IsSTATE(EM_ACT_PEACEMODE))
    {
        ReSetSTATE(EM_ACT_PEACEMODE);
        GLMSG::SNETPC_MOVESTATE_BRD state;
        state.dwGaeaID = m_dwGaeaID; state.dwActState = m_dwActState;
        SendMsgViewAround((NET_MSG_GENERIC*)&state);
    }

    // Use a learned offensive skill whenever the normal authoritative skill
    // checks accept it. No skill data, range, SP or target rule is bypassed;
    // the same MsgReqSkill path used by a real client applies the cast.
    SKILL_MAP_ITER selected = m_ExpSkills.end();
    RanLife::SkillRuntime* state=RanLife::GetSkillRuntime(*this);
    const DWORD cursor=state ? state->cursor : 0;
    // Observe/reload the authoritative offhand BEFORE CHECHSKILL filters all
    // bow skills as NOTARROW. A successful wear still defers consuming casts
    // for this slice; unrelated no-ammo spells remain eligible.
    const bool rangedSupplyReady=RanLifePrepareRangedSupply(*this)!=FALSE;
    DWORD highestReadyTier=0;
    bool haveReady=false;
    for (SKILL_MAP_ITER current = m_ExpSkills.begin(); current != m_ExpSkills.end(); ++current)
    {
        const SCHARSKILL& learned = current->second;
        PGLSKILL skill = GLSkillMan::GetInstance().GetData(learned.sNativeID);
        if (!RanLife::OffensiveSkill(*this,skill,learned,true))
            continue;
        const SKILL::CDATA_LVL& cost=skill->m_sAPPLY.sDATA_LVL[learned.wLevel];
        if (!rangedSupplyReady && (cost.wUSE_ARROWNUM || cost.wUSE_CHARMNUM || cost.wUSE_BULLETNUM))
            continue;
        const DWORD tier=skill->m_sLEARN.sLVL_STEP[0].dwLEVEL;
        if (!haveReady || tier>highestReadyTier)
        { haveReady=true; highestReadyTier=tier; selected=m_ExpSkills.end(); }
        if (tier<highestReadyTier) continue;
        if (!IsRanLifeOffensiveTargetInRange(skill,learned.wLevel,mob))
            continue;
        if (RanLife::PreferOffensiveSkill(*skill,
            selected==m_ExpSkills.end() ? NULL :
                GLSkillMan::GetInstance().GetData(selected->second.sNativeID),cursor))
            selected = current;
    }
    // A valid higher tier exists but needs a closer position. Do not hide
    // that approach request behind a long-range low skill or normal attack.
    if (haveReady && selected==m_ExpSkills.end()) return FALSE;
    if (selected != m_ExpSkills.end())
    {
        const SCHARSKILL& learned = selected->second;
        PGLSKILL skill = GLSkillMan::GetInstance().GetData(learned.sNativeID);
        GLMSG::SNETPC_REQ_SKILL request;
        if (!RanLife::PrepareHunterMobSkillRequest(*m_pGLGaeaServer,*this,*skill,
            learned.wLevel,*mob,request) ||
            !RanLife::ArmHunterMobSkillCast(*m_pGLGaeaServer,*this,*skill,learned.wLevel,request)) return FALSE;
        if (SUCCEEDED(MsgReqSkill((NET_MSG_GENERIC*)&request)) && IsACTION(GLAT_SKILL))
        {
            if (!RanLife::ConfirmHunterMobSkillCast(*m_pGLGaeaServer,*this,
                m_idACTIVESKILL,learned.wLevel,m_wTARNUM,m_sTARIDS))
            { StopRanLifeCombat(); return FALSE; }
            if (state) { state->cursor=learned.sNativeID.dwID;
                ++state->attackCasts; state->lastSkill=learned.sNativeID;
                state->lastTargets=m_wTARNUM;
                if(m_wTARNUM>1)++state->multiCasts; }
            return TRUE;
        }
        if (state) { ++state->denied; state->cursor=learned.sNativeID.dwID; }
        if (!IsACTION(GLAT_IDLE)) return FALSE;
    }
    // Spell readiness is authoritative per skill, not per weapon. A mage's
    // ready spell which consumes no charm must not be blocked just because
    // the normal spear attack cannot reload. Ammo-consuming skills were
    // already filtered by CHECHSKILL above. Reload only before the normal
    // fallback, and defer that fallback if its inventory state changed.
    if (!rangedSupplyReady) return FALSE;
    return SUCCEEDED(BeginNormalAttack(CROW_MOB, mobID, 0)) && IsACTION(GLAT_ATTACK);
}

BOOL GLChar::StopRanLifeCombat ()
{
    if (!IsServerAI() || !m_pLandMan) return FALSE;
    RanLife::CancelHunterMobSkillCast(*this);
    RanLife::GMEventCancelSkill(*this);
    RanLife::CancelHunterPartyBuff(*this);
    m_sHITARRAY.clear(); // No delayed hit may escape life stop or a lost lease.
    if (IsACTION(GLAT_ATTACK) || IsACTION(GLAT_SKILL)) TurnAction(GLAT_IDLE);
    m_TargetID = STARGETID(CROW_PC, GAEAID_NULL);
    GLMSG::SNETPC_ATTACK_CANCEL_BRD cancel;
    cancel.dwGaeaID = m_dwGaeaID;
    SendMsgViewAround((NET_MSG_GENERIC*)&cancel);
    return StopRanLifeMove(); // Keeps shock/death action; broadcasts current position only.
}

namespace
{
    class GaeaHuntPort : public RanLife::HuntPort
    {
    public:
        explicit GaeaHuntPort(GLGaeaServer& field) : m_field(field) {}
        PGLCHAR Find(const RanLife::Key& key, DWORD gaea)
        {
            if (!m_field.IsRanLifeHuntBinding(key, gaea)) return NULL;
            PGLCHAR actor = m_field.GetCharID(key.id);
            return actor && actor->IsServerAI() && actor->m_dwGaeaID == gaea &&
                m_field.GetChar(gaea) == actor ? actor : NULL;
        }
        virtual bool ReadActor(const RanLife::Key& key, RanLife::UInt32 gaea, RanLife::HuntActor& view)
        {
            PGLCHAR actor = Find(key, gaea);
            if (!actor || !actor->m_pLandMan) return false;
            view.map = actor->m_sMapID.dwID;
            view.position = RanLife::Point(actor->m_vPos.x, actor->m_vPos.y, actor->m_vPos.z);
            view.allowed = actor->CanRunRanLifeHunt() != FALSE;
            view.alive = !actor->IsSTATE(EM_ACT_DIE) && actor->m_sHP.wNow > 0;
            view.healthPercent = actor->m_sHP.wMax ? RanLife::UInt32(100.0*actor->m_sHP.wNow/actor->m_sHP.wMax) : 0;
            view.pathActive = actor->m_actorMove.PathIsActive();
            const bool support=actor->IsRanLifeSelfBuffAction()!=FALSE ||
                RanLife::HasHunterPartySupportPending(m_field,*actor);
            view.supporting=support;
            view.attacking = actor->IsACTION(GLAT_ATTACK) ||
                (actor->IsACTION(GLAT_SKILL) && !support);
            view.busy = actor->IsACTION(GLAT_SHOCK) || support || actor->IsRanLifeMobSkillCast()!=FALSE ||
                RanLife::HasHunterMobSkillPendingEffects(m_field,*actor);
            return true;
        }
        virtual bool ReadMob(const RanLife::Key& key, RanLife::UInt32 gaea, RanLife::UInt32 map,
                             const RanLife::MobKey& target, RanLife::HuntMob& view)
        {
            PGLCHAR actor = Find(key, gaea);
            if (!actor || !actor->m_pLandMan || actor->m_sMapID.dwID != map) return false;
            PGLCROW mob = actor->m_pLandMan->GetCrow(target.id);
            if (!mob || !target.Valid() || mob->m_dwRanLifeSerial != target.generation ||
                mob->m_pLandMan != actor->m_pLandMan || !mob->m_pCrowData || mob->GetCrow() != CROW_MOB) return false;
            view.key = target;
            const D3DXVECTOR3& position = mob->GetPosition();
            view.position = RanLife::Point(position.x, position.y, position.z);
            view.hp = mob->GetNowHP(); view.alive = mob->IsValidBody() && view.hp > 0;
            view.eligible = mob->IsRanLifeTarget(gaea) && actor->IsReActionable(mob);
            view.visible = !actor->m_pLandMan->IsLayerSimpleCollision(actor->GetPosition(), position);
            view.inRange = actor->IsRanLifeMobInRange(mob)!=FALSE;
            return true;
        }
        virtual bool FindMob(const RanLife::Key& key, RanLife::UInt32 gaea, RanLife::UInt32 map,
                             const RanLife::Point& home, RanLife::UInt32 radius, RanLife::HuntMob& result)
        {
            PGLCHAR actor = Find(key, gaea);
            if (!actor || !actor->CanRunRanLifeHunt() || actor->m_sMapID.dwID != map) return false;
            ARRAY_CROW* candidates = actor->m_pLandMan->DetectCROW(D3DXVECTOR3(home.x,home.y,home.z), int(radius), 64);
            if (!candidates) return false;
            RanLife::HuntMob choices[4];
            float distances[4] = { FLT_MAX, FLT_MAX, FLT_MAX, FLT_MAX };
            DWORD choiceCount = 0;
            for (size_t i=0; i<candidates->size(); ++i)
            {
                PGLCROW mob = (*candidates)[i].pCrow;
                if (!mob || !mob->IsRanLifeTarget(gaea)) continue;
                RanLife::HuntMob view;
                if (!ReadMob(key, gaea, map, RanLife::MobKey(mob->m_dwGlobID,mob->m_dwRanLifeSerial), view) ||
                    !view.alive || !view.eligible || !view.visible || !view.position.IsValid() ||
                    view.position.DistanceSquared(home) > float(radius*radius)) continue;
                const float distance = view.position.DistanceSquared(RanLife::Point(actor->m_vPos.x,actor->m_vPos.y,actor->m_vPos.z));
                DWORD insert = choiceCount < 4 ? choiceCount++ : 3;
                if (choiceCount == 4 && distance >= distances[3]) continue;
                while (insert > 0 && distance < distances[insert-1])
                {
                    if (insert < 4)
                    { distances[insert] = distances[insert-1]; choices[insert] = choices[insert-1]; }
                    --insert;
                }
                distances[insert] = distance;
                choices[insert] = view;
            }
            if (!choiceCount) return false;
            const RanLife::Personality personality = RanLife::PersonalityFor(key.id);
            DWORD selected = 0;
            if (personality == RanLife::PERSONALITY_CAUTIOUS)
                selected = choiceCount - 1; // Keeps more room to disengage.
            else if (personality == RanLife::PERSONALITY_EXPLORER)
                selected = RanLife::StableMix(key.id + map + radius) % choiceCount;
            else if (personality == RanLife::PERSONALITY_BALANCED)
                selected = RanLife::StableMix(key.id ^ map ^ radius) % choiceCount;
            else if (personality == RanLife::PERSONALITY_AGGRESSIVE && choiceCount > 1)
                selected = RanLife::StableMix(key.id + radius) % 2;
            // Competitive intentionally keeps the nearest target, even when
            // another persistent RanLife actor already engaged it.
            result = choices[selected];
            return true;
        }
        virtual bool Move(const RanLife::Key& key, RanLife::UInt32 gaea, RanLife::UInt32 map,
                          const RanLife::HuntMob& target, bool run)
        {
            PGLCHAR actor = Find(key, gaea); RanLife::HuntMob current;
            if (!actor || !ReadMob(key,gaea,map,target.key,current) || !current.alive || !current.eligible || !current.visible) return false;
            // Path to the authoritative target position; range polling stops short.
            return actor->BeginRanLifeMove(D3DXVECTOR3(current.position.x,current.position.y,current.position.z),
                run ? TRUE : FALSE) != FALSE;
        }
        virtual bool Attack(const RanLife::Key& key, RanLife::UInt32 gaea, RanLife::UInt32 map, const RanLife::MobKey& target)
        {
            PGLCHAR actor = Find(key, gaea); RanLife::HuntMob current;
            return actor && ReadMob(key,gaea,map,target,current) && current.alive && current.eligible &&
                current.visible && current.inRange && actor->BeginRanLifeAttack(target.id) != FALSE;
        }
        virtual bool Cancel(const RanLife::Key& key, RanLife::UInt32 gaea)
        {
            PGLCHAR actor = Find(key, gaea);
            if (!actor) return m_field.GetCharID(key.id) == NULL;
            // Same leased actor may already have transferred maps: cancel it there.
            return actor->StopRanLifeCombat() != FALSE;
        }
    private:
        GLGaeaServer& m_field;
    };
}

BOOL GLGaeaServer::StartRanLifeHunt ( DWORD aiCharID, DWORD radius )
{
    if ((m_ranLifePilot.Bound() && m_ranLifePilot.Actor().id == aiCharID) || IsReserveServerStop()) return FALSE;
    const RanLife::Hunt* current=m_ranLifeHunts.Get(aiCharID);
    // Attached brains, including timed auto-recovery, belong to Population.Frame.
    // An explicit maintenance Stop clears Bound while retaining its table slot.
    if (current && current->Bound()) return FALSE;
    PGLCHAR actor = GetCharID(aiCharID);
    if (!actor || !actor->CanRunRanLifeHunt()) return FALSE;
    if (actor->IsRanLifeSelfBuffAction()) return FALSE;
    // Starter box and wear requests run before the first hunting frame. A
    // successful inventory action defers admission until the next retry.
    if (!m_ranLifeHunts.Get(aiCharID) && !RanLifePrepareStarterEquipment(*actor)) return FALSE;
    if (actor->TryRanLifeSelfBuff(GetTickCount())) return FALSE;
    GaeaHuntPort port(*this);
    if (!m_ranLifeHunts.Start(port,aiCharID,actor->m_dwGaeaID,radius,GetTickCount())) return FALSE;
    actor->ReSetSTATE(EM_ACT_WAITING);
    return TRUE;
}
BOOL GLGaeaServer::StopRanLifeHunt ( DWORD charID )
{
    GaeaHuntPort port(*this);
    return (charID ? m_ranLifeHunts.Stop(port,charID) : m_ranLifeHunts.StopAll(port)) ? TRUE : FALSE;
}
void GLGaeaServer::StatusRanLifeHunt ()
{
    CConsoleMessage::GetInstance()->Write("RanLife population: registered=%u running=%u recovering=%u capacity=%u",
        m_ranLifeHunts.RegisteredCount(),m_ranLifeHunts.RunningCount(),
        m_ranLifeHunts.RecoveringCount(),m_ranLifeHunts.Capacity());
    for (RanLife::UInt32 i=0; i<m_ranLifeHunts.Capacity(); ++i)
    {
        RanLife::UInt32 charID=0;
        const RanLife::Hunt* hunt=m_ranLifeHunts.At(i,charID);
        if (!hunt || !hunt->Bound()) continue;
        CConsoleMessage::GetInstance()->Write("RanLife hunt: actor=%u generation=%u personality=%s state=%s map=%u radius=%u mob=%u incarnation=%u swings=%u observed-dead=%u",
            charID,hunt->Actor().generation,RanLife::PersonalityName(hunt->PersonalityType()),hunt->Status(),hunt->Map(),hunt->Radius(),
            hunt->Target().id,hunt->Target().generation,hunt->Swings(),hunt->ObservedDefeats());
    }
    DWORD loaded=0, unregistered=0, dead=0, notReady=0, lowHP=0;
    DWORD unarmed=0, noAmmo=0, casting=0, swings=0, defeats=0, town=0;
    for (DWORD slot=0; slot<GetMaxClient(); ++slot)
    {
        PGLCHAR actor=GetChar(slot);
        if (!actor || !actor->IsRanLifePersistent()) continue;
        ++loaded;
        if (RanLife::GetTownRole(*actor) != RanLife::TOWN_HUNTER) { ++town; continue; }
        const RanLife::Hunt* hunt=m_ranLifeHunts.Get(actor->m_dwCharID);
        if (!hunt || !hunt->Bound()) ++unregistered;
        if (hunt) { swings+=hunt->Swings(); defeats+=hunt->ObservedDefeats(); }
        if (actor->IsSTATE(EM_ACT_DIE) || !actor->m_sHP.wNow) ++dead;
        else if (!actor->IsSTATE(EM_GETVA_AFTER) || actor->IsSTATE(EM_ACT_WAITING)) ++notReady;
        else if (DWORD(actor->m_sHP.wNow)*100 < DWORD(actor->m_sHP.wMax)*
            RanLife::PersonalityMinimumHealth(RanLife::PersonalityFor(actor->m_dwCharID))) ++lowHP;
        if (actor->IsACTION(GLAT_SKILL)) ++casting;
        SITEM* weapon=actor->GET_SLOT_ITEMDATA(actor->GetCurRHand());
        SITEM* ammo=actor->GET_SLOT_ITEMDATA(actor->GetCurLHand());
        if (!weapon) ++unarmed;
        else if ((weapon->sSuitOp.emAttack==ITEMATT_BOW &&
                  (!ammo || ammo->sBasicOp.emItemType!=ITEM_ARROW)) ||
                 (weapon->sSuitOp.emAttack==ITEMATT_SPEAR &&
                  (!ammo || ammo->sBasicOp.emItemType!=ITEM_CHARM)) ||
                 ((weapon->sSuitOp.emAttack==ITEMATT_GUN ||
                   weapon->sSuitOp.emAttack==ITEMATT_RAILGUN ||
                   weapon->sSuitOp.emAttack==ITEMATT_PORTALGUN) &&
                  (!ammo || ammo->sBasicOp.emItemType!=ITEM_BULLET)) ||
                 (ammo && (ammo->sBasicOp.emItemType==ITEM_ARROW ||
                           ammo->sBasicOp.emItemType==ITEM_CHARM ||
                           ammo->sBasicOp.emItemType==ITEM_BULLET) &&
                  !actor->GET_SLOT_ITEM(actor->GetCurLHand()).wTurnNum)) ++noAmmo;
    }
    CConsoleMessage::GetInstance()->Write(
        "RanLife hunt health: loaded=%u unregistered=%u dead=%u not-ready=%u low-hp=%u unarmed=%u no-ammo=%u casting=%u swings=%u observed-dead=%u town=%u",
        loaded,unregistered,dead,notReady,lowHP,unarmed,noAmmo,casting,swings,defeats,town);
    DWORD learnedCount=0, selfBuffs=0, activeBuffs=0, attackCasts=0, buffCasts=0, denied=0, skillDetails=0, multiCasts=0;
    DWORD supportHeals=0,supportBuffs=0,supportRows=0;
    for (DWORD slot=0; slot<GetMaxClient(); ++slot)
    {
        PGLCHAR actor=GetChar(slot);
        if (!actor || !actor->IsRanLifePersistent() ||
            RanLife::GetTownRole(*actor)!=RanLife::TOWN_HUNTER) continue;
        learnedCount+=(DWORD)actor->m_ExpSkills.size();
        DWORD offensive=0,readyOffensive=0,highestTier=0,wrongWeapon=0,missingSupply=0,noMP=0,nativeBuffs=0,selfMissing=0;
        DWORD readyBuffs=0,noCharmBuffs=0,noMPBuffs=0,otherNotReadyBuffs=0;
        for (GLChar::SKILL_MAP_ITER i=actor->m_ExpSkills.begin(); i!=actor->m_ExpSkills.end(); ++i)
        {
            const SCHARSKILL& learned=i->second;
            PGLSKILL data=GLSkillMan::GetInstance().GetData(learned.sNativeID);
            if(RanLife::HunterSkillBranchAllowed(*actor,data) &&
                RanLife::IsSupportedSelfBuff(data,learned.wLevel,true))
            {
                ++nativeBuffs;
                if(!actor->ISHAVE_BUFF(learned.sNativeID,learned.wLevel+1))++selfMissing;
                const EMSKILLCHECK ready=actor->CHECHSKILL(learned.sNativeID,1,false);
                if(ready==EMSKILL_OK || ready==EMSKILL_NOTSP)++readyBuffs;
                else if(ready==EMSKILL_NOTCHARM)++noCharmBuffs;
                else if(ready==EMSKILL_NOTMP)++noMPBuffs;
                else ++otherNotReadyBuffs;
            }
            if (RanLife::OffensiveSkill(*actor,data,learned,false))
            {
                ++offensive;
                const DWORD tier=data->m_sLEARN.sLVL_STEP[0].dwLEVEL;
                if(tier>highestTier)highestTier=tier;
                const EMSKILLCHECK ready=actor->CHECHSKILL(learned.sNativeID,1,false);
                if(ready==EMSKILL_OK || ready==EMSKILL_NOTSP)++readyOffensive;
                else if(ready==EMSKILL_NOTITEM)++wrongWeapon;
                else if(ready==EMSKILL_NOTARROW || ready==EMSKILL_NOTCHARM || ready==EMSKILL_NOTBULLET)++missingSupply;
                else if(ready==EMSKILL_NOTMP)++noMP;
            }
            if (!RanLife::IsSupportedSelfBuff(GLSkillMan::GetInstance().GetData(
                learned.sNativeID),learned.wLevel)) continue;
            ++selfBuffs;
            if (actor->ISHAVE_BUFF(learned.sNativeID,learned.wLevel+1)) ++activeBuffs;
        }
        RanLife::SkillRuntime* state=RanLife::GetSkillRuntime(*actor);
        RanLife::PartyBuffDetail::Runtime* support=RanLife::PartyBuffDetail::State(*actor,false);
        if(support){supportHeals+=support->healCasts;supportBuffs+=support->buffCasts;}
        if((actor->m_emClass&GLCC_SHAMAN) && RanLife::HunterBuildBranchFor(*actor)==RanLife::HUNTER_BUILD_SPI && supportRows<12U)
        {
            ++supportRows;
            CConsoleMessage::GetInstance()->Write(
                "RanLife support actor: user=%u class=%u build=SPI native-buffs=%u self-missing=%u ready-buffs=%u no-charm=%u no-mp=%u not-ready=%u heal-casts=%u buff-casts=%u last=%u/%u buff-turn=%u map=%u/%u",
                actor->GetRanLifeUserNum(),DWORD(actor->m_emClass),nativeBuffs,selfMissing,
                readyBuffs,noCharmBuffs,noMPBuffs,otherNotReadyBuffs,
                support?support->healCasts:0U,support?support->buffCasts:0U,
                support?DWORD(support->skill.wMainID):65535U,support?DWORD(support->skill.wSubID):65535U,
                support&&support->buffTurn?1U:0U,DWORD(actor->m_sMapID.wMainID),DWORD(actor->m_sMapID.wSubID));
        }
        if (state) { attackCasts+=state->attackCasts; buffCasts+=state->buffCasts; denied+=state->denied;
            multiCasts+=state->multiCasts; }
        if(skillDetails<12)
        {
            ++skillDetails;
            SITEM* right=actor->GET_SLOT_ITEMDATA(actor->GetCurRHand());
            PGLSKILL last=state?GLSkillMan::GetInstance().GetData(state->lastSkill):NULL;
            const RanLife::Hunt* actorHunt=m_ranLifeHunts.Get(actor->m_dwCharID);
            const char* block=actor->GetRanLifeHuntBlockReason();
            CConsoleMessage::GetInstance()->Write(
                "RanLife skill actor: user=%u class=%u build=%s level=%u offensive=%u ready=%u highest-tier=%u wrong-weapon=%u missing-supply=%u no-mp=%u weapon-type=%d last=%u/%u last-tier=%u last-targets=%u multi-casts=%u pow=%u dex=%u spi=%u free-stats=%u casts=%u denied=%u hunt=%s block=%s hp=%u/%u map=%u/%u",
                actor->GetRanLifeUserNum(),DWORD(actor->m_emClass),RanLife::HunterBuildBranchName(*actor),DWORD(actor->m_wLevel),
                offensive,readyOffensive,highestTier,wrongWeapon,missingSupply,noMP,
                right?int(right->sSuitOp.emAttack):-1,
                state?DWORD(state->lastSkill.wMainID):0,state?DWORD(state->lastSkill.wSubID):0,
                last?last->m_sLEARN.sLVL_STEP[0].dwLEVEL:0,
                state?state->lastTargets:0,state?state->multiCasts:0,
                DWORD(actor->m_sSUMSTATS.wPow),DWORD(actor->m_sSUMSTATS.wDex),DWORD(actor->m_sSUMSTATS.wSpi),
                DWORD(actor->m_wStatsPoint),state?state->attackCasts:0,state?state->denied:0,
                actorHunt?actorHunt->Status():"unregistered",block?block:"ok",
                DWORD(actor->m_sHP.wNow),DWORD(actor->m_sHP.wMax),
                DWORD(actor->m_sMapID.wMainID),DWORD(actor->m_sMapID.wSubID));
        }
    }
    CConsoleMessage::GetInstance()->Write(
        "RanLife skills: learned=%u self-buff-skills=%u active-self-buffs=%u pve-casts=%u buff-casts=%u cast-denied=%u multi-casts=%u",
        learnedCount,selfBuffs,activeBuffs,attackCasts,buffCasts,denied,multiCasts);
    CConsoleMessage::GetInstance()->Write("RanLife support: heal-casts=%u buff-casts=%u",supportHeals,supportBuffs);
}
bool GLGaeaServer::GetRanLifeMobSkillBounds(DWORD charID,DWORD gaeaID,
    RanLife::Key& actorKey,RanLife::Point& home,DWORD& radius) const
{
    const RanLife::Hunt* hunt=m_ranLifeHunts.Get(charID);
    if(!hunt || !hunt->Bound() || !hunt->Running() || hunt->GaeaID()!=gaeaID)return false;
    actorKey=hunt->Actor();home=hunt->Home();radius=hunt->Radius();
    return actorKey.id==charID && actorKey.IsValid() && home.IsValid() && radius>=50U && radius<=300U;
}

BOOL GLGaeaServer::ValidateRanLifeHit ( const GLChar& actor, DWORD mobID )
{
    // Only an exact learned self buff or an armed same-party AI buff may
    // bypass enemy targeting. Every delayed party effect is fenced again.
    if (mobID==GAEAID_NULL && const_cast<GLChar&>(actor).IsRanLifeSelfBuffCast())
        return TRUE;
    if (RanLife::GMEventOwnsActor(actor))
        return RanLife::GMEventAllowsHit(*this,actor,mobID) ? TRUE : FALSE;
    // A confirmed mob spell owns its exact canonical target list. It may
    // finish on surviving secondaries after the primary died; each damage
    // target and queued effect is independently fenced by its mob serial.
    if (mobID==GAEAID_NULL && actor.IsRanLifePersistent() && actor.IsACTION(GLAT_SKILL) &&
        actor.GetTargetID().emCrow==CROW_MOB)
    {
        if(!actor.IsRanLifeMobSkillCast())return FALSE;
        const RanLife::Hunt* castHunt=m_ranLifeHunts.Get(actor.m_dwCharID);
        GaeaHuntPort port(*this);RanLife::HuntActor view;
        return castHunt && castHunt->Bound() && castHunt->Running() &&
            castHunt->GaeaID()==actor.m_dwGaeaID &&
            port.ReadActor(castHunt->Actor(),actor.m_dwGaeaID,view) &&
            view.Safe(RanLife::PersonalityMinimumHealth(castHunt->PersonalityType())) &&
            view.map==castHunt->Map() &&
            view.position.DistanceSquared(castHunt->Home())<=float(castHunt->Radius()*castHunt->Radius());
    }
    // Tactical PvP is admitted only while the real event controller says the
    // battle is active and the original server reaction rules still identify
    // the locked PC as an enemy. This branch also protects delayed skill hits.
    // An explicit mob start is independent of the previous actor target.
    // StopRanLifeCombat resets that target to CROW_PC/GAEAID_NULL.
    if (mobID == GAEAID_NULL && actor.IsRanLifePersistent() &&
        actor.GetTargetID().emCrow == CROW_PC)
    {
        GLChar& tacticalActor = const_cast<GLChar&>(actor);
        if (!tacticalActor.CanRunRanLifeTactical()) return FALSE;
        PGLCHAR target = GetChar(actor.GetTargetID().dwID);
        return target && target != &actor && target->m_pLandMan == actor.m_pLandMan &&
            target->IsValidBody() && !target->IsSTATE(EM_ACT_DIE) &&
            tacticalActor.IsReActionable(target, true);
    }
    const RanLife::Hunt* hunt=m_ranLifeHunts.Get(actor.m_dwCharID);
    if (!hunt || !hunt->Bound())
        return mobID == GAEAID_NULL; // Preserve non-M1B AI, deny unbound M1B starts.
    if (!hunt->Running() || actor.m_dwGaeaID != hunt->GaeaID()) return FALSE;
    if (mobID == GAEAID_NULL)
    {
        if (actor.GetTargetID().emCrow != CROW_MOB) return FALSE;
        mobID = actor.GetTargetID().dwID;
    }
    if (mobID != hunt->Target().id) return FALSE;
    GaeaHuntPort port(*this); RanLife::HuntActor view; RanLife::HuntMob mob;
    return port.ReadActor(hunt->Actor(),actor.m_dwGaeaID,view) &&
        port.ReadMob(hunt->Actor(),actor.m_dwGaeaID,view.map,hunt->Target(),mob) &&
        hunt->AllowsHit(view,mob);
}
void GLGaeaServer::FrameMoveRanLifeHunt ()
{
    if (!m_ranLifeHunts.RunningCount() && !m_ranLifeHunts.RecoveringCount()) return;
    GaeaHuntPort port(*this);
    if (IsReserveServerStop()) StopRanLifeHunt();
    else m_ranLifeHunts.Frame(port,GetTickCount());
}
void GLGaeaServer::ForgetRanLifeHunt ( DWORD charID )
{
    RanLife::Hunt* hunt=m_ranLifeHunts.Get(charID);
    if (!hunt) return;
    if (hunt->Bound()) StopRanLifeHunt(charID);
    m_ranLifeHunts.Forget(charID);
}
