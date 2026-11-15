// Include in one Field translation unit after GLChar/GLGaeaServer, skill and
// control-message declarations. Root wires these GLChar members only for the
// exact authenticated human offline owner. Do not call for ordinary sockets.
#include <limits.h>
#include <time.h>
#include "OfflineBotCombat.h"

namespace OfflinePlayer
{
    inline bool BotMapAllowed(GLGaeaServer& field, GLLandMan& land, SNATIVEID id)
    {
        const SMAPNODE* node=field.FindMapNode(id);
        return node && node->bBotCardEnable && !node->bPeaceZone &&
            !node->bInstantMap && !node->bBattleZone && !node->bCDMZone &&
            !node->bClubBattleZone && !node->bFreePK &&
            !node->bPKMap && !node->bPVPTyrannyZone && !node->bPVPSchoolWarsZone &&
            !node->bPVPCaptureTheFlagZone && !node->bPVPEmperiumZone &&
            !land.IsPeaceZone() && !land.IsInstantMap() && !land.IsFreePK() &&
            !land.IsClubBattleZone() && !land.m_bGuidBattleMap &&
            !land.m_bGuidBattleMapHall && !land.m_bClubDeathMatchMap &&
            !land.m_bPVPFreePKMap && !land.m_bPVPTyrannyMap &&
            !land.m_bPVPSchoolWarsMap && !land.m_bPVPCaptureTheFlagMap &&
            !land.m_bPVPEmperiumMap;
    }

    inline bool BotMobAllowed(GLChar& actor, const BotCombatState& state, PGLCROW mob)
    {
        if (!mob || !mob->m_dwRanLifeSerial || mob->m_dwGlobID>=USHRT_MAX ||
            !mob->m_pCrowData || mob->m_pLandMan!=actor.m_pLandMan ||
            mob->m_sMapID.dwID!=state.map || mob->GetCrow()!=CROW_MOB ||
            !mob->IsValidBody() || !mob->GetNowHP() || mob->IsIgnoreDamage() ||
            mob->m_bNpcRecall || mob->m_pCrowData->m_emNPCType!=EMNPC_TYPE_NORMAL ||
            (mob->m_pCrowData->m_sAction.m_dwActFlag & EMCROWACT_BOSS) ||
            mob->m_pCrowData->sNativeID==SNATIVEID(8,21) ||
            !actor.IsReActionable(mob)) return false;
        const D3DXVECTOR3& position=mob->GetPosition();
        const BotPoint point(position.x,position.y,position.z);
        const float distance=point.DistanceSquared(state.home);
        return point.Valid() && BotFinite(distance) &&
            distance<=float(state.radius*state.radius) &&
            !actor.m_pLandMan->IsLayerSimpleCollision(actor.GetPosition(),position);
    }

    inline bool BotOffensiveSkill(const GLSKILL* skill, const SCHARSKILL* learned)
    {
        // Phase-one subset: selected offensive skills only; no ground target,
        // support/party/heal, summon, quest/follow/macro or learned-all scan.
        return skill && learned && learned->wLevel<SKILL::MAX_LEVEL &&
            learned->wLevel<skill->m_sBASIC.dwMAXLEVEL &&
            skill->m_sBASIC.dwMAXLEVEL<=SKILL::MAX_LEVEL &&
            skill->m_sBASIC.emROLE==SKILL::EMROLE_NORMAL &&
            skill->m_sBASIC.emIMPACT_SIDE==SIDE_ENEMY &&
            (skill->m_sBASIC.emIMPACT_TAR==TAR_SPEC ||
             skill->m_sBASIC.emIMPACT_TAR==TAR_SELF_TOSPEC ||
             skill->m_sBASIC.emIMPACT_TAR==TAR_SELF);
    }
}

void GLChar::StopOfflineBotCombat(OfflinePlayer::BotCombatState& state)
{
    m_sHITARRAY.clear();
    m_wTARNUM=0;
    for (WORD i=0;i<EMTARGET_NET;++i)
    { m_sTARIDS[i].wCrow=0; m_sTARIDS[i].wID=USHRT_MAX; }
    m_TargetID=STARGETID(CROW_PC,GAEAID_NULL);
    m_actorMove.Stop();
    if (IsACTION(GLAT_MOVE) || IsACTION(GLAT_ATTACK) || IsACTION(GLAT_SKILL))
        TurnAction(GLAT_IDLE);
    state.Reset();
    if (!m_pLandMan) return;
    GLMSG::SNETPC_ATTACK_CANCEL_BRD cancel;
    cancel.dwGaeaID=m_dwGaeaID;
    SendMsgViewAround((NET_MSG_GENERIC*)&cancel);
    GLMSG::SNETPC_SKILL_CANCEL_BRD skillCancel;
    skillCancel.dwGaeaID=m_dwGaeaID;
    SendMsgViewAround((NET_MSG_GENERIC*)&skillCancel);
    GLMSG::SNETPC_JUMP_POS_BRD positionMessage;
    positionMessage.dwGaeaID=m_dwGaeaID; positionMessage.vPOS=GetPosition();
    SendMsgViewAround((NET_MSG_GENERIC*)&positionMessage);
    GLMSG::SNET_ACTION_BRD idle;
    idle.emCrow=CROW_PC; idle.dwID=m_dwGaeaID; idle.emAction=m_Action;
    SendMsgViewAround((NET_MSG_GENERIC*)&idle);
}

BOOL GLChar::FrameMoveOfflineBot(OfflinePlayer::BotCombatState& state,
    const OfflinePlayer::BotConfig& config, DWORD now)
{
    using namespace OfflinePlayer;
    const BotPoint current(GetPosition().x,GetPosition().y,GetPosition().z);
    if (!config.Valid() || IsServerAI() || IsRanLifePersistent() ||
        !GetUserID() || !m_dwCharID || !m_pGLGaeaServer || !m_pLandMan ||
        m_pGLGaeaServer->GetCharID(m_dwCharID)!=this ||
        m_pGLGaeaServer->GetChar(m_dwGaeaID)!=this ||
        !current.Valid() || !RANPARAM::bUseAutoPilot ||
        m_pGLGaeaServer->IsReserveServerStop() || m_pGLGaeaServer->m_bEmptyMsg ||
        !m_bUsingBot || (m_bUsingPremiumBot ?
            m_dwPremiumBotExpiresAt<=DWORD(time(NULL)) : m_dwBotTimeRemaining==0) ||
        !IsValidBody() || IsSTATE(EM_ACT_DIE) || !m_sHP.wNow ||
        !IsSTATE(EM_GETVA_AFTER) || IsSTATE(EM_REQ_LOGOUT) ||
        IsSTATE(EM_ACT_WAITING) || m_bPassenger || m_bVehicle ||
        VALID_HOLD_ITEM() || m_sPMarket.IsOpen() || m_sCONFTING.IsCONFRONTING() ||
        !BotMapAllowed(*m_pGLGaeaServer,*m_pLandMan,m_sMapID))
    {
        CDebugSet::ToFileWithTime("OfflinePlayer-Field.log",
            "BOT_RULE user=%u char=%u map=%u config=%u autopilot=%u bot=%u premium=%u remaining=%u expires=%u now=%u body=%u hp=%u entered=%u logout=%u waiting=%u action=%u passenger=%u vehicle=%u held=%u market=%u confrontation=%u mapAllowed=%u",
            GetUserID(),m_dwCharID,m_sMapID.dwID,config.Valid(),RANPARAM::bUseAutoPilot,
            m_bUsingBot,m_bUsingPremiumBot,m_dwBotTimeRemaining,m_dwPremiumBotExpiresAt,DWORD(time(NULL)),
            IsValidBody(),m_sHP.wNow,IsSTATE(EM_GETVA_AFTER),IsSTATE(EM_REQ_LOGOUT),IsSTATE(EM_ACT_WAITING),
            (unsigned)m_Action,m_bPassenger,m_bVehicle,VALID_HOLD_ITEM(),m_sPMarket.IsOpen(),
            m_sCONFTING.IsCONFRONTING(),m_pGLGaeaServer && m_pLandMan?BotMapAllowed(*m_pGLGaeaServer,*m_pLandMan,m_sMapID):false);
        StopOfflineBotCombat(state); return FALSE;
    }

    if (!state.initialized)
    {
        CDebugSet::ToFileWithTime("OfflinePlayer-Field.log",
            "BOT_STARTED user=%u char=%u map=%u hp=%u maxHP=%u potion=%u tab=%d hpSet=%d mpSet=%d spSet=%d autoSystem=%u blockHP=%u",
            GetUserID(),m_dwCharID,m_sMapID.dwID,m_sHP.wNow,m_sHP.wMax,
            m_pAutoPotion.m_bActive,m_pAutoPotion.m_nTab,m_pAutoPotion.m_nHPSet,
            m_pAutoPotion.m_nMPSet,m_pAutoPotion.m_nSPSet,RANPARAM::bAutoSystem,
            m_pLandMan->IsBlockHPPotion());
        state.Reset(); state.initialized=true; state.actor=this;
        state.user=GetUserID(); state.character=m_dwCharID;
        state.gaea=m_dwGaeaID; state.map=m_sMapID.dwID;
        state.home=current; state.radius=config.radius; state.barMask=config.barMask;
    }
    const float homeDistance=current.DistanceSquared(state.home);
    if (state.actor!=this || state.user!=GetUserID() || state.character!=m_dwCharID ||
        state.gaea!=m_dwGaeaID || state.map!=m_sMapID.dwID ||
        state.radius!=config.radius || state.barMask!=config.barMask ||
        !state.home.Valid() || !BotFinite(homeDistance) ||
        homeDistance>float(state.radius*state.radius))
    {
        CDebugSet::ToFileWithTime("OfflinePlayer-Field.log",
            "BOT_ANCHOR user=%u char=%u map=%u stateMap=%u distanceSquared=%f radius=%u",
            GetUserID(),m_dwCharID,m_sMapID.dwID,state.map,homeDistance,state.radius);
        StopOfflineBotCombat(state); return FALSE;
    }

    PGLCROW mob=state.targetID==BOT_INVALID_ID?NULL:m_pLandMan->GetCrow(state.targetID);
    bool validTarget=BotMobAllowed(*this,state,mob) &&
        mob->m_dwRanLifeSerial==state.incarnation;
    if (validTarget && (IsACTION(GLAT_ATTACK) || IsACTION(GLAT_SKILL)))
    {
        validTarget=m_TargetID.emCrow==CROW_MOB && m_TargetID.dwID==state.targetID;
        if (IsACTION(GLAT_ATTACK))
        {
            const D3DXVECTOR3 delta=GetPosition()-mob->GetPosition();
            const float distance=D3DXVec3Length(&delta);
            float reach=float(GETBODYRADIUS())+mob->GetBodyRadius()+GETATTACKRANGE()+2.0f;
            if (ISLONGRANGE_ARMS()) reach+=GETSUM_TARRANGE();
            validTarget=validTarget && state.attackKind==1 && BotFinite(distance) &&
                BotFinite(reach) && distance<=reach;
        }
        else
        {
            const SCHARSKILL* learnedSkill=GETLEARNED_SKILL(m_idACTIVESKILL);
            const GLSKILL* skill=GLSkillMan::GetInstance().GetData(m_idACTIVESKILL);
            D3DXVECTOR3 origin(0,0,0),angle(0,0,0);
            validTarget=validTarget && state.attackKind==2 &&
                state.skillID==m_idACTIVESKILL.dwID && BotOffensiveSkill(skill,learnedSkill) &&
                IsSkillTargetInRange(skill,learnedSkill->wLevel,mob,0,origin,angle,mob->GetPosition());
        }
    }
    if ((!validTarget || m_bSTATE_STUN) && (state.targetID!=BOT_INVALID_ID ||
        IsACTION(GLAT_ATTACK) || IsACTION(GLAT_SKILL) || m_actorMove.PathIsActive()))
    {
        // A lost target cancels immediately, even inside the decision throttle.
        // Preserve the original anchor/binding; do not drift by re-anchoring.
        const BotCombatState saved=state;
        StopOfflineBotCombat(state); state=saved; state.ClearTarget();
        mob=NULL; validTarget=false;
    }
    if (m_bSTATE_STUN || IsACTION(GLAT_SHOCK)) return TRUE;
    if (state.scheduled && LONG(now-state.nextTick)<0) return TRUE;
    state.scheduled=true; state.nextTick=now+100;
    if (!IsACTION(GLAT_IDLE) && !IsACTION(GLAT_MOVE) &&
        !IsACTION(GLAT_ATTACK) && !IsACTION(GLAT_SKILL))
    {
        CDebugSet::ToFileWithTime("OfflinePlayer-Field.log","BOT_ACTION user=%u char=%u map=%u action=%u",
            GetUserID(),m_dwCharID,m_sMapID.dwID,(unsigned)m_Action);
        StopOfflineBotCombat(state); return FALSE;
    }
    if (IsACTION(GLAT_ATTACK) || IsACTION(GLAT_SKILL)) return TRUE;
    state.attackKind=0; state.skillID=BOT_INVALID_ID;

    if (!validTarget)
    {
        ARRAY_CROW* candidates=m_pLandMan->DetectCROW(
            D3DXVECTOR3(state.home.x,state.home.y,state.home.z),int(config.radius),BOT_OFFLINE_SCAN);
        float best=FLT_MAX;
        if (candidates)
        for (size_t i=0;i<candidates->size() && i<BOT_OFFLINE_SCAN;++i)
        {
            PGLCROW candidate=(*candidates)[i].pCrow;
            if (!BotMobAllowed(*this,state,candidate)) continue;
            if (state.rejected && candidate->m_dwGlobID==state.rejectedID &&
                candidate->m_dwRanLifeSerial==state.rejectedIncarnation &&
                LONG(now-state.retryTick)<0) continue;
            const D3DXVECTOR3& p=candidate->GetPosition();
            const float distance=BotPoint(p.x,p.y,p.z).DistanceSquared(current);
            if (BotFinite(distance) && distance<best)
            { mob=candidate; best=distance; }
        }
        if (!mob) { state.nextTick=now+500; return TRUE; }
        state.targetID=mob->m_dwGlobID; state.incarnation=mob->m_dwRanLifeSerial;
    }

    const D3DXVECTOR3 target=mob->GetPosition();
    const D3DXVECTOR3 targetDelta=GetPosition()-target;
    const float distance=D3DXVec3Length(&targetDelta);
    if (!BotFinite(distance)) { StopOfflineBotCombat(state); return FALSE; }
    float normalRange=float(mob->GetBodyRadius())+GETBODYRADIUS()+GETATTACKRANGE()+2.0f;
    if (ISLONGRANGE_ARMS()) normalRange+=GETSUM_TARRANGE();
    if (!BotFinite(normalRange) || normalRange<=0)
    { StopOfflineBotCombat(state); return FALSE; }
    float approachRange=normalRange;
    SNATIVEID selected=NATIVEID_NULL();
    WORD selectedLevel=0;
    const DWORD scanStart=state.cursor%BOT_OFFLINE_SLOTS;
    for (DWORD offset=0;offset<BOT_OFFLINE_SLOTS;++offset)
    {
        const WORD slot=WORD((scanStart+offset)%BOT_OFFLINE_SLOTS);
        if (!config.UsesSlot(slot)) continue;
        const SNATIVEID id=m_sSKILLQUICK[slot];
        const SCHARSKILL* learnedSkill=GETLEARNED_SKILL(id);
        const GLSKILL* skill=GLSkillMan::GetInstance().GetData(id);
        if (!BotOffensiveSkill(skill,learnedSkill) ||
            CHECHSKILL(id,1,false)!=EMSKILL_OK) continue;
        float reach=skill->m_sBASIC.emIMPACT_TAR==TAR_SELF ?
            float(GETBODYRADIUS())+GETSKILLRANGE_APPLY(*skill,learnedSkill->wLevel) :
            float(GETBODYRADIUS())+mob->GetBodyRadius()+GETSKILLRANGE_TAR(*skill);
        if (skill->m_sBASIC.emIMPACT_REALM==REALM_FANWIZE)
            reach=float(GETBODYRADIUS())+mob->GetBodyRadius()+GETSKILLRANGE_APPLY(*skill,learnedSkill->wLevel);
        if (BotFinite(reach) && reach>approachRange) approachRange=reach;
        D3DXVECTOR3 origin(0,0,0),angle(0,0,0);
        if (!IsSkillTargetInRange(skill,learnedSkill->wLevel,mob,0,origin,angle,target)) continue;
        selected=id; selectedLevel=learnedSkill->wLevel;
        state.cursor=(DWORD(slot)+1)%BOT_OFFLINE_SLOTS;
        break;
    }

    if (selected!=NATIVEID_NULL() || distance<=normalRange)
    {
        if (m_actorMove.PathIsActive() || IsACTION(GLAT_MOVE))
        {
            const BotCombatState saved=state;
            StopOfflineBotCombat(state); state=saved;
        }
        if (IsSTATE(EM_ACT_PEACEMODE))
        {
            ReSetSTATE(EM_ACT_PEACEMODE);
            GLMSG::SNETPC_MOVESTATE_BRD movementState;
            movementState.dwGaeaID=m_dwGaeaID; movementState.dwActState=GetSTATE();
            SendMsgViewAround((NET_MSG_GENERIC*)&movementState);
        }
        if (selected!=NATIVEID_NULL())
        {
            const GLSKILL* skill=GLSkillMan::GetInstance().GetData(selected);
            GLMSG::SNETPC_REQ_SKILL request;
            request.skill_id=selected; request.vTARPOS=target;
            request.fSum_TarRange=GETSUM_TARRANGE(); request.wBodyRadius=GETBODYRADIUS();
            request.wAttRange=GETATTACKRANGE();
            request.wSkillRangeApply=GETSKILLRANGE_APPLY(*skill,selectedLevel);
            request.wSkillRangeTar=GETSKILLRANGE_TAR(*skill);
            request.fAttVelo=GETATTVELO(); request.fAttVeloItem=GETATT_ITEM();
            request.ADDTARGET(CROW_MOB,mob->m_dwGlobID);
            request.nmg.dwSize=sizeof(request); // Direct local object, not a wire schema change.
            if (MsgReqSkill((NET_MSG_GENERIC*)&request)==S_OK && IsACTION(GLAT_SKILL))
            { state.attackKind=2; state.skillID=selected.dwID; return TRUE; }
        }
        // Skill-only bot: wait for a usable skill instead of a normal-attack fallback.
        return TRUE;
    }
    if (m_actorMove.PathIsActive()) return TRUE;
    D3DXVECTOR3 direction=target-GetPosition();
    if (D3DXVec3LengthSq(&direction)<0.01f) return TRUE;
    D3DXVec3Normalize(&direction,&direction);
    D3DXVECTOR3 destination=target-direction*(approachRange*0.8f);
    destination.y=target.y;
    const BotPoint destinationPoint(destination.x,destination.y,destination.z);
    SetSTATE(EM_ACT_RUN);
    if (!destinationPoint.Valid() ||
        destinationPoint.DistanceSquared(state.home)>float(config.radius*config.radius) ||
        !BeginMovePath(destination) || !m_actorMove.PathIsActive())
    {
        const BotCombatState saved=state;
        StopOfflineBotCombat(state); state=saved;
        state.rejected=true; state.rejectedID=state.targetID;
        state.rejectedIncarnation=state.incarnation; state.retryTick=now+2000;
        state.ClearTarget();
    }
    return TRUE;
}
