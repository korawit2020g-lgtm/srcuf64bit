// Include once after GLChar, GLGaeaServer, GLAFKData and control messages.
// Root adapter must run under the exact exclusive human owner and serialize
// these calls with Field AFK countdown, reconnect, actor removal and snapshots.
// Managed due timers call RunOfflineAfkRound INSTEAD OF ordinary IsAFK().
// Canonical IsAFK(bool* success=0) must write false on entry and true only at
// its final COMPLETE reward-success block, never on flag clear/cancel/refund.
#include "OfflineAfkController.h"

namespace OfflinePlayer
{
    inline bool AfkMapAllowed(GLGaeaServer& field,GLLandMan& land,SNATIVEID id)
    {
        const SMAPNODE* node=field.FindMapNode(id);
        // AFK may legitimately run in peace/market zones. Bot-card permission
        // is unrelated. Instance, PvP and timed-event ownership is unsupported.
        return node && !node->bInstantMap && !node->bBattleZone && !node->bCDMZone &&
            !node->bClubBattleZone && !node->bFreePK && !node->bPKZone && !node->bPKMap &&
            !node->bPVPTyrannyZone && !node->bPVPSchoolWarsZone &&
            !node->bPVPCaptureTheFlagZone && !node->bPVPEmperiumZone &&
            !land.IsInstantMap() && !land.IsFreePK() && !land.IsClubBattleZone() &&
            !land.m_bGuidBattleMap && !land.m_bGuidBattleMapHall &&
            !land.m_bClubDeathMatchMap && !land.m_bPVPFreePKMap &&
            !land.m_bPVPTyrannyMap && !land.m_bPVPSchoolWarsMap &&
            !land.m_bPVPCaptureTheFlagMap && !land.m_bPVPEmperiumMap;
    }
}

OfflinePlayer::AfkStopReason GLChar::CheckOfflineAfkRules(
    const OfflinePlayer::AfkState& state,const OfflinePlayer::AfkOwner& owner)
{
    using namespace OfflinePlayer;
    if (!owner.ActorMatches(this,GetUserID(),m_dwCharID,m_dwGaeaID) ||
        (state.owner.Valid() && !state.owner.Same(owner))) return AFK_STOP_OWNER;
    if (IsServerAI() || IsRanLifePersistent()) return AFK_STOP_NOT_HUMAN;
    if (!m_pGLGaeaServer || !m_pLandMan ||
        m_pGLGaeaServer->GetCharID(m_dwCharID)!=this ||
        m_pGLGaeaServer->GetChar(m_dwGaeaID)!=this) return AFK_STOP_OWNER;
    if (m_pGLGaeaServer->IsReserveServerStop() || m_pGLGaeaServer->m_bEmptyMsg)
        return AFK_STOP_SERVER;
    if (!IsValidBody() || IsSTATE(EM_ACT_DIE) || !m_sHP.wNow) return AFK_STOP_DEAD;
    if (m_sMapID.dwID!=owner.map ||
        !AfkMapAllowed(*m_pGLGaeaServer,*m_pLandMan,m_sMapID)) return AFK_STOP_MAP;
    if (!IsSTATE(EM_GETVA_AFTER) || IsSTATE(EM_REQ_LOGOUT) || IsSTATE(EM_ACT_WAITING) ||
        m_bUsingBot || m_bPassenger || m_bVehicle || VALID_HOLD_ITEM() ||
        m_sCONFTING.IsCONFRONTING() || IsACTION(GLAT_MOVE) ||
        IsACTION(GLAT_ATTACK) || IsACTION(GLAT_SKILL) || !m_sHITARRAY.empty() ||
        !m_bAFKZone || (state.owner.Valid() && state.zone!=m_dwAFKValue)) return AFK_STOP_RULES;
    const SAFK_REWARD* reward=GLAFKData::GetInstance().GetAFKReward(m_dwAFKValue);
    if (!reward || !AfkFinite(reward->fTime) || reward->fTime<=0 ||
        (reward->bMarket && !m_sPMarket.IsOpen()) ||
        m_llContributionPoint<static_cast<LONGLONG>(reward->dwReqContribution) ||
        m_wLevel<reward->dwMinLevel || m_wLevel>reward->dwMaxLevel) return AFK_STOP_RULES;
    return AFK_STOP_NONE;
}

OfflinePlayer::AfkPhase GLChar::StopOfflineAfk(OfflinePlayer::AfkState& state,
    const OfflinePlayer::AfkOwner& owner,OfflinePlayer::AfkStopReason reason)
{
    using namespace OfflinePlayer;
    // Never cancel another actor/new generation because an old job arrived.
    if (!state.owner.Valid() || !state.owner.Same(owner) ||
        !owner.ActorMatches(this,GetUserID(),m_dwCharID,m_dwGaeaID) ||
        IsServerAI() || IsRanLifePersistent() || !m_pGLGaeaServer ||
        m_pGLGaeaServer->GetCharID(m_dwCharID)!=this ||
        m_pGLGaeaServer->GetChar(m_dwGaeaID)!=this)
    { state.phase=AFK_FROZEN; state.reason=AFK_STOP_OWNER; return state.phase; }
    if (state.inRound)
    { state.phase=AFK_FROZEN; state.reason=AFK_STOP_BUSY; return state.phase; }
    bool cancelled=true;
    if (m_bIsAFK)
    {
        GLMSG::SNETPC_REQ_CANCEL_AFK_C2F request;
        cancelled=MsgReqCancelAFK(reinterpret_cast<NET_MSG_GENERIC*>(&request))==S_OK;
    }
    // Do not force flags/timers after canonical failure. A frozen actor must
    // not get a final snapshot, release, or generic AFK countdown dispatch.
    if (!cancelled || m_bIsAFK || !AfkFinite(m_fAFKTimer) || m_fAFKTimer!=0.0f)
    { state.phase=AFK_FROZEN; state.reason=AFK_STOP_CANCEL_FAILED; return state.phase; }
    state.phase=AFK_STOPPED;
    state.reason=reason==AFK_STOP_NONE ? AFK_STOP_REQUESTED : reason;
    state.rearmTick=0;
    return state.phase;
}

OfflinePlayer::AfkPhase GLChar::BeginOfflineAfk(OfflinePlayer::AfkState& state,
    const OfflinePlayer::AfkOwner& owner,DWORD now)
{
    using namespace OfflinePlayer;
    if (state.phase!=AFK_NEW)
    {
        if (!state.owner.Same(owner) || !owner.ActorMatches(this,GetUserID(),m_dwCharID,m_dwGaeaID))
        { state.phase=AFK_FROZEN; state.reason=AFK_STOP_OWNER; }
        return state.phase; // No automatic terminal retry.
    }
    const AfkStopReason rejected=CheckOfflineAfkRules(state,owner);
    if (rejected==AFK_STOP_OWNER || rejected==AFK_STOP_NOT_HUMAN)
    { state.phase=AFK_FROZEN; state.reason=rejected; return state.phase; }
    state.owner=owner; state.zone=m_dwAFKValue;
    if (rejected!=AFK_STOP_NONE) return StopOfflineAfk(state,owner,rejected);
    if (!m_bIsAFK)
    {
        GLMSG::SNETPC_REQ_START_AFK_C2F request;
        if (MsgReqStartAFK(reinterpret_cast<NET_MSG_GENERIC*>(&request))!=S_OK)
            return StopOfflineAfk(state,owner,AFK_STOP_START_REJECTED);
    }
    if (!m_bIsAFK || !AfkFinite(m_fAFKTimer) || m_fAFKTimer<=0.0f)
        return StopOfflineAfk(state,owner,AFK_STOP_START_REJECTED);
    const AfkStopReason after=CheckOfflineAfkRules(state,owner);
    if (after!=AFK_STOP_NONE) return StopOfflineAfk(state,owner,after);
    state.round=1; state.phase=AFK_RUNNING; state.reason=AFK_STOP_NONE;
    state.rearmTick=now;
    return state.phase;
}

OfflinePlayer::AfkPhase GLChar::FrameMoveOfflineAfk(OfflinePlayer::AfkState& state,
    const OfflinePlayer::AfkOwner& owner,DWORD now)
{
    using namespace OfflinePlayer;
    if (state.owner.Valid() && (!state.owner.Same(owner) ||
        !owner.ActorMatches(this,GetUserID(),m_dwCharID,m_dwGaeaID)))
    { state.phase=AFK_FROZEN; state.reason=AFK_STOP_OWNER; return state.phase; }
    if (state.phase==AFK_NEW || state.phase==AFK_STOPPED || state.phase==AFK_FROZEN)
        return state.phase;
    const AfkStopReason rejected=CheckOfflineAfkRules(state,owner);
    if (rejected!=AFK_STOP_NONE) return StopOfflineAfk(state,owner,rejected);
    if (state.inRound)
    { state.phase=AFK_FROZEN; state.reason=AFK_STOP_BUSY; return state.phase; }
    if (state.phase==AFK_REARM_PENDING)
    {
        if (m_bIsAFK || !AfkFinite(m_fAFKTimer) || m_fAFKTimer!=0.0f)
            return StopOfflineAfk(state,owner,AFK_STOP_RESULT_MISSING);
        if (static_cast<DWORD>(now-state.rearmTick)<AFK_REARM_DELAY_MS) return state.phase;
        if (state.round>=AFK_MAX_ROUND) return StopOfflineAfk(state,owner,AFK_STOP_SEQUENCE);
        GLMSG::SNETPC_REQ_START_AFK_C2F request;
        if (MsgReqStartAFK(reinterpret_cast<NET_MSG_GENERIC*>(&request))!=S_OK ||
            !m_bIsAFK || !AfkFinite(m_fAFKTimer) || m_fAFKTimer<=0.0f)
            return StopOfflineAfk(state,owner,AFK_STOP_START_REJECTED);
        const AfkStopReason after=CheckOfflineAfkRules(state,owner);
        if (after!=AFK_STOP_NONE) return StopOfflineAfk(state,owner,after);
        ++state.round; state.phase=AFK_RUNNING;
        return state.phase;
    }
    if (!m_bIsAFK || !AfkFinite(m_fAFKTimer) || m_fAFKTimer<0.0f)
        return StopOfflineAfk(state,owner,AFK_STOP_RESULT_MISSING);
    if (m_fAFKTimer==0.0f) state.phase=AFK_DUE;
    return state.phase;
}

OfflinePlayer::AfkPhase GLChar::RunOfflineAfkRound(OfflinePlayer::AfkState& state,
    const OfflinePlayer::AfkOwner& owner,OfflinePlayer::AfkId expectedRound,DWORD now)
{
    using namespace OfflinePlayer;
    // A timer job carries the captured round, boot and generation. Replaying
    // an old completed round cannot grant, cancel, or advance the next one.
    if (!expectedRound || expectedRound!=state.round ||
        (state.phase!=AFK_RUNNING && state.phase!=AFK_DUE)) return state.phase;
    const AfkStopReason rejected=CheckOfflineAfkRules(state,owner);
    if (rejected!=AFK_STOP_NONE) return StopOfflineAfk(state,owner,rejected);
    if (state.inRound)
    { state.phase=AFK_FROZEN; state.reason=AFK_STOP_BUSY; return state.phase; }
    if (!m_bIsAFK || !AfkFinite(m_fAFKTimer) || m_fAFKTimer<0.0f)
        return StopOfflineAfk(state,owner,AFK_STOP_RESULT_MISSING);
    if (m_fAFKTimer>0.0f) return state.phase;
    bool successfulRound=false;
    state.inRound=true;
    IsAFK(&successfulRound); // Sole canonical reward/quota/inventory path.
    state.inRound=false;
    if (state.phase==AFK_FROZEN) return StopOfflineAfk(state,owner,state.reason);
    const AfkStopReason after=CheckOfflineAfkRules(state,owner);
    if (after!=AFK_STOP_NONE) return StopOfflineAfk(state,owner,after);
	if (!successfulRound) return StopOfflineAfk(state,owner,AFK_STOP_ROUND_FAILED);
    if (m_bIsAFK || !AfkFinite(m_fAFKTimer) || m_fAFKTimer!=0.0f)
        return StopOfflineAfk(state,owner,AFK_STOP_RESULT_MISSING);
    state.phase=AFK_REARM_PENDING; state.rearmTick=now;
    return state.phase;
}
