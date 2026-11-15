#include "stdafx.h"
#include "../GLGaeaServer.h"
#include "RanLifeTownField.h"
#include "RanLifePotionRecoveryField.h"
#include "../GLITEMLMT.h"
#include "../../../Lib_Network/s_COdbcManager.h"

namespace
{
    const DWORD RANLIFE_RUNTIME_LEASE_SECONDS = 180;
    const DWORD RANLIFE_HEARTBEAT_MILLISECONDS = 60000;
    const DWORD RANLIFE_SAVE_MILLISECONDS = 120000;

    PGLCHAR FindRanLifePersistentActor(GLGaeaServer& field, DWORD userNum)
    {
        for (DWORD i = 0; i < field.GetMaxClient(); ++i)
        {
            PGLCHAR actor = field.GetChar(i);
            if (actor && actor->IsRanLifePersistent() && actor->GetRanLifeUserNum() == userNum)
                return actor;
        }
        return NULL;
    }
}

BOOL GLChar::CanRunRanLifePilot () const
{
    // Legacy IsOpen() only reads m_bOPEN but lacks a const qualifier.
    GLPrivateMarket& market = const_cast<GLPrivateMarket&>(m_sPMarket);
    return IsServerAI() && RanLife::GetTownRole(*this) == RanLife::TOWN_HUNTER &&
        m_pLandMan && m_pGLGaeaServer &&
        !m_pGLGaeaServer->IsReserveServerStop() && !m_bPassenger && !m_bVehicle &&
        !market.IsOpen() && !m_bSTATE_STUN && !IsSTATE(EM_ACT_DIE) &&
        IsSTATE(EM_GETVA_AFTER) && (IsACTION(GLAT_IDLE) || IsACTION(GLAT_MOVE)) &&
        !m_pLandMan->m_bPVPTyrannyMap && !m_pLandMan->m_bPVPSchoolWarsMap &&
        !m_pLandMan->m_bPVPCaptureTheFlagMap && !m_pLandMan->m_bPVPEmperiumMap &&
        !m_pLandMan->IsInstantMap();
}

BOOL GLChar::BeginRanLifeMove ( const D3DXVECTOR3& target, BOOL bRun )
{
    RanLife::Point point(target.x, target.y, target.z);
    if (!CanRunRanLifePilot() || !point.IsValid() || m_actorMove.PathIsActive()) return FALSE;
    // AI has no client MsgGoto to select run mode. The shared path uses normal
    // class/equipment speed and broadcasts this state to existing clients.
    if (bRun) SetSTATE(EM_ACT_RUN);
    else ReSetSTATE(EM_ACT_RUN);
    // Actor::GotoLocation returns ground collision, not actual path success.
    if (!BeginMovePath(target) || !m_actorMove.PathIsActive())
    { StopRanLifeMove(); return FALSE; }
    return TRUE;
}

BOOL GLChar::StopRanLifeMove ()
{
    if (!IsServerAI() || !m_pLandMan) return FALSE;
    m_actorMove.Stop();
    if (IsACTION(GLAT_MOVE)) TurnAction(GLAT_IDLE);
    // Authoritative current position only, never teleport to a route marker.
    GLMSG::SNETPC_JUMP_POS_BRD position;
    position.dwGaeaID = m_dwGaeaID; position.vPOS = m_vPos;
    SendMsgViewAround((NET_MSG_GENERIC*)&position);
    GLMSG::SNET_ACTION_BRD idle;
    idle.emCrow = CROW_PC; idle.dwID = m_dwGaeaID;
    idle.emAction = m_Action;
    SendMsgViewAround((NET_MSG_GENERIC*)&idle);
    return TRUE;
}

namespace
{
    class GaeaPilotPort : public RanLife::PilotPort
    {
    public:
        explicit GaeaPilotPort(GLGaeaServer& field) : m_field(field) {}
        PGLCHAR Find(const RanLife::Key& key, DWORD gaea)
        {
            if (!m_field.IsRanLifeBinding(key, gaea)) return NULL;
            PGLCHAR actor = m_field.GetCharID(key.id);
            return actor && actor->IsServerAI() && actor->m_dwGaeaID == gaea &&
                   m_field.GetChar(gaea) == actor ? actor : NULL;
        }
        virtual bool Read(const RanLife::Key& key, RanLife::UInt32 gaea, RanLife::PilotView& view)
        {
            PGLCHAR actor = Find(key, gaea);
            if (!actor || !actor->m_pLandMan) return false;
            view.serverAI = actor->IsServerAI(); view.ready = actor->IsSTATE(EM_GETVA_AFTER) != FALSE;
            view.alive = !actor->IsSTATE(EM_ACT_DIE) && actor->m_sHP.wNow > 0;
            view.movable = actor->CanRunRanLifePilot() != FALSE;
            view.pathActive = actor->m_actorMove.PathIsActive(); view.map = actor->m_sMapID.dwID;
            view.healthPercent = actor->m_sHP.wMax ?
                RanLife::UInt32(100.0 * actor->m_sHP.wNow / actor->m_sHP.wMax) : 0;
            view.position = RanLife::Point(actor->m_vPos.x, actor->m_vPos.y, actor->m_vPos.z);
            return true;
        }
        virtual bool BeginMove(const RanLife::Key& key, RanLife::UInt32 gaea, RanLife::UInt32 map,
                               const RanLife::Point& target)
        {
            PGLCHAR actor = Find(key, gaea);
            return actor && actor->m_sMapID.dwID == map &&
                actor->BeginRanLifeMove(D3DXVECTOR3(target.x, target.y, target.z)) != FALSE;
        }
        virtual bool StopMove(const RanLife::Key& key, RanLife::UInt32 gaea, RanLife::UInt32 map)
        {
            PGLCHAR actor = Find(key, gaea);
            return actor && actor->m_sMapID.dwID == map && actor->StopRanLifeMove() != FALSE;
        }
    private:
        GLGaeaServer& m_field;
    };
}

BOOL GLGaeaServer::StartRanLifePilot ( DWORD aiCharID, DWORD markerCharID )
{
    const RanLife::Hunt* activeHunt = m_ranLifeHunts.Get(aiCharID);
    if (activeHunt && activeHunt->Bound())
    {
        CConsoleMessage::GetInstance()->Write(
            "RanLife start denied: hunt-active actor=%u", activeHunt->Actor().id);
        return FALSE;
    }
    PGLCHAR actor = GetCharID(aiCharID);
    PGLCHAR marker = GetCharID(markerCharID);
    if (!actor)
    {
        CConsoleMessage::GetInstance()->Write(
            "RanLife start denied: actor-not-online actor=%u", aiCharID);
        return FALSE;
    }
    if (!marker)
    {
        CConsoleMessage::GetInstance()->Write(
            "RanLife start denied: marker-not-online marker=%u", markerCharID);
        return FALSE;
    }
    if (!actor->IsServerAI())
    {
        CConsoleMessage::GetInstance()->Write(
            "RanLife start denied: actor-not-server-ai actor=%u", aiCharID);
        return FALSE;
    }
    if (marker->IsServerAI())
    {
        CConsoleMessage::GetInstance()->Write(
            "RanLife start denied: marker-is-server-ai marker=%u", markerCharID);
        return FALSE;
    }
    if (marker->m_sMapID.dwID != actor->m_sMapID.dwID)
    {
        CConsoleMessage::GetInstance()->Write(
            "RanLife start denied: map-mismatch actor-map=%u marker-map=%u",
            actor->m_sMapID.dwID, marker->m_sMapID.dwID);
        return FALSE;
    }
    if (!actor->CanRunRanLifePilot())
    {
        CConsoleMessage::GetInstance()->Write(
            "RanLife start denied: actor-not-ready actor=%u ready=%d alive=%d hp=%u/%u",
            aiCharID, actor->IsSTATE(EM_GETVA_AFTER) ? 1 : 0,
            actor->IsSTATE(EM_ACT_DIE) ? 0 : 1, actor->m_sHP.wNow, actor->m_sHP.wMax);
        return FALSE;
    }
    if (!marker->IsSTATE(EM_GETVA_AFTER))
    {
        CConsoleMessage::GetInstance()->Write(
            "RanLife start denied: marker-not-ready marker=%u", markerCharID);
        return FALSE;
    }
    if (IsReserveServerStop())
    {
        CConsoleMessage::GetInstance()->Write("RanLife start denied: field-stopping");
        return FALSE;
    }
    if (actor->m_actorMove.PathIsActive())
    {
        CConsoleMessage::GetInstance()->Write(
            "RanLife start denied: actor-path-active actor=%u", aiCharID);
        return FALSE;
    }
    const D3DXVECTOR3 delta = marker->m_vPos - actor->m_vPos;
    const float distance = D3DXVec3Length(&delta);
    if (distance < 20.0f || distance > 500.0f)
    {
        CConsoleMessage::GetInstance()->Write(
            "RanLife start denied: distance=%.1f allowed=20-500 actor-pos=(%.1f,%.1f,%.1f) marker-pos=(%.1f,%.1f,%.1f)",
            distance, actor->m_vPos.x, actor->m_vPos.y, actor->m_vPos.z,
            marker->m_vPos.x, marker->m_vPos.y, marker->m_vPos.z);
        return FALSE;
    }
    GaeaPilotPort port(*this);
    RanLife::Point destination(marker->m_vPos.x, marker->m_vPos.y, marker->m_vPos.z);
    if (!m_ranLifePilot.Start(port, aiCharID, actor->m_dwGaeaID, destination, GetTickCount())) return FALSE;
    // A local actor has no client READY message; activation follows spatial registration.
    actor->ReSetSTATE(EM_ACT_WAITING);
    return TRUE;
}

BOOL GLGaeaServer::SummonRanLifePersistentAI ( DWORD aiCharID, DWORD markerCharID )
{
    const RanLife::Hunt* activeHunt = m_ranLifeHunts.Get(aiCharID);
    if ((activeHunt && activeHunt->Bound()) || m_ranLifePilot.Bound())
    {
        CConsoleMessage::GetInstance()->Write("RanLife summon denied: stop-active-behavior-first");
        return FALSE;
    }

    PGLCHAR actor = GetCharID(aiCharID);
    PGLCHAR marker = GetCharID(markerCharID);
    if (!actor || !actor->IsServerAI() || !actor->IsRanLifePersistent())
    {
        CConsoleMessage::GetInstance()->Write(
            "RanLife summon denied: persistent-actor-not-online actor=%u", aiCharID);
        return FALSE;
    }
    if (!marker || marker->IsServerAI() || !marker->IsSTATE(EM_GETVA_AFTER))
    {
        CConsoleMessage::GetInstance()->Write(
            "RanLife summon denied: human-marker-not-ready marker=%u", markerCharID);
        return FALSE;
    }
    if (!actor->m_pLandMan || actor->m_pLandMan != marker->m_pLandMan ||
        actor->m_sMapID.dwID != marker->m_sMapID.dwID)
    {
        CConsoleMessage::GetInstance()->Write(
            "RanLife summon denied: map-mismatch actor-map=%u marker-map=%u",
            actor->m_sMapID.dwID, marker->m_sMapID.dwID);
        return FALSE;
    }

    const D3DXVECTOR3 destination = marker->m_vPos;
    LANDQUADNODE* destinationNode = actor->m_pLandMan->FindCellNode(
        int(destination.x), int(destination.z));
    if (!destinationNode)
    {
        CConsoleMessage::GetInstance()->Write("RanLife summon denied: marker-cell-invalid");
        return FALSE;
    }

    const D3DXVECTOR3 oldPosition = actor->m_vPos;
    LANDQUADNODE* oldNode = actor->m_pQuadNode;
    actor->StopRanLifeMove();
    D3DXVECTOR3 newPosition = destination;
    if (FAILED(actor->SetPosition(newPosition))) return FALSE;
    actor->m_vDir = marker->m_vDir;
    if (oldNode != destinationNode &&
        !actor->m_pLandMan->MoveChar(actor->m_dwGaeaID, destination))
    {
        D3DXVECTOR3 rollback = oldPosition;
        actor->SetPosition(rollback);
        CConsoleMessage::GetInstance()->Write("RanLife summon denied: spatial-move-failed");
        return FALSE;
    }

    GLMSG::SNETPC_JUMP_POS_BRD position;
    position.dwGaeaID = actor->m_dwGaeaID;
    position.vPOS = actor->m_vPos;
    position.vDir = actor->m_vDir;
    actor->SendMsgViewAround((NET_MSG_GENERIC*)&position);

    const BOOL saved = SaveRanLifePersistentAI(actor->GetRanLifeUserNum());
    CConsoleMessage::GetInstance()->Write(
        "RanLife summon position: actor=%u marker=%u map=%u pos=(%.1f,%.1f,%.1f) persisted=%d",
        aiCharID, markerCharID, actor->m_sMapID.dwID,
        actor->m_vPos.x, actor->m_vPos.y, actor->m_vPos.z, saved ? 1 : 0);
    return TRUE;
}

BOOL GLGaeaServer::InstallRanLifeLoadout ( DWORD aiCharID, DWORD templateCharID )
{
    const RanLife::Hunt* activeHunt = m_ranLifeHunts.Get(aiCharID);
    if ((activeHunt && activeHunt->Bound()) || m_ranLifePilot.Bound())
    {
        CConsoleMessage::GetInstance()->Write(
            "RanLife loadout denied: stop-active-behavior-first");
        return FALSE;
    }

    PGLCHAR actor = GetCharID(aiCharID);
    PGLCHAR source = GetCharID(templateCharID);
    if (!actor || !actor->IsServerAI() || !actor->IsRanLifePersistent())
    {
        CConsoleMessage::GetInstance()->Write(
            "RanLife loadout denied: persistent-actor-not-online actor=%u", aiCharID);
        return FALSE;
    }
    if (!source || source->IsServerAI() || !source->IsSTATE(EM_GETVA_AFTER))
    {
        CConsoleMessage::GetInstance()->Write(
            "RanLife loadout denied: human-template-not-ready template=%u", templateCharID);
        return FALSE;
    }
    if (actor->m_emClass != source->m_emClass || actor->m_wSchool != source->m_wSchool ||
        actor->m_wSex != source->m_wSex)
    {
        CConsoleMessage::GetInstance()->Write(
            "RanLife loadout denied: identity-mismatch actor=%u template=%u",
            aiCharID, templateCharID);
        return FALSE;
    }

    for (int i=0; i<SLOT_NSIZE_S_2; ++i)
    {
        const EMSLOT slot = (EMSLOT)i;
        if (slot == SLOT_VEHICLE) continue;
        if (actor->GET_SLOT_ITEM(slot).sNativeID != NATIVEID_NULL())
        {
            CConsoleMessage::GetInstance()->Write(
                "RanLife loadout denied: actor-already-equipped actor=%u slot=%d",
                aiCharID, i);
            return FALSE;
        }
    }

    // M1B.2 is deliberately melee-only. Prefer the source's active weapon bank,
    // then the alternate bank; never copy ranged ammunition or a pet/vehicle link.
    BOOL useSub = source->IsUseArmSub();
    EMSLOT sourceR = useSub ? SLOT_RHAND_S : SLOT_RHAND;
    SITEM* sourceWeapon = source->GET_SLOT_ITEMDATA(sourceR);
    if (!sourceWeapon || sourceWeapon->sSuitOp.emAttack > ITEMATT_NEAR)
    {
        const BOOL alternateSub = useSub ? FALSE : TRUE;
        const EMSLOT alternateR = alternateSub ? SLOT_RHAND_S : SLOT_RHAND;
        SITEM* alternateWeapon = source->GET_SLOT_ITEMDATA(alternateR);
        if (alternateWeapon && alternateWeapon->sSuitOp.emAttack <= ITEMATT_NEAR)
        {
            useSub = alternateSub;
            sourceR = alternateR;
            sourceWeapon = alternateWeapon;
        }
        else sourceWeapon = NULL;
    }
    const EMSLOT sourceL = useSub ? SLOT_LHAND_S : SLOT_LHAND;

    SITEMCUSTOM generated[SLOT_NSIZE_S_2];
    bool copySlot[SLOT_NSIZE_S_2] = { false };
    int copied = 0;
    int skipped = 0;
    int meleeWeapon = 0;
    for (int i=0; i<SLOT_NSIZE_S_2; ++i)
    {
        const EMSLOT slot = (EMSLOT)i;
        if (slot == SLOT_VEHICLE || slot == SLOT_RHAND || slot == SLOT_LHAND ||
            slot == SLOT_RHAND_S || slot == SLOT_LHAND_S) continue;

        const SITEMCUSTOM& sourceItem = source->GET_SLOT_ITEM(slot);
        if (sourceItem.sNativeID == NATIVEID_NULL()) continue;
        SITEM* item = GLItemMan::GetInstance().GetItem(sourceItem.sNativeID);
        const BOOL accepted = sourceItem.nidDISGUISE != SNATIVEID(false) ?
            actor->SIMPLE_CHECK_ITEM(sourceItem.sNativeID, sourceItem.nidDISGUISE) :
            actor->SIMPLE_CHECK_ITEM(sourceItem.sNativeID);
        if (!item || !accepted || item->sSuitOp.emSuit != SLOT_2_SUIT(slot))
        {
            ++skipped;
            continue;
        }
        generated[i] = sourceItem;
        copySlot[i] = true;
    }

    if (sourceWeapon)
    {
        const EMSLOT handSlots[2] = { sourceR, sourceL };
        for (int h=0; h<2; ++h)
        {
            const EMSLOT slot = handSlots[h];
            const SITEMCUSTOM& sourceItem = source->GET_SLOT_ITEM(slot);
            if (sourceItem.sNativeID == NATIVEID_NULL()) continue;
            SITEM* item = GLItemMan::GetInstance().GetItem(sourceItem.sNativeID);
            const BOOL accepted = sourceItem.nidDISGUISE != SNATIVEID(false) ?
                actor->SIMPLE_CHECK_ITEM(sourceItem.sNativeID, sourceItem.nidDISGUISE) :
                actor->SIMPLE_CHECK_ITEM(sourceItem.sNativeID);
            if (!item || !accepted || item->sSuitOp.emSuit != SUIT_HANDHELD ||
                item->sDrugOp.bInstance || item->sSuitOp.emAttack > ITEMATT_NEAR)
            {
                ++skipped;
                continue;
            }
            generated[(int)slot] = sourceItem;
            copySlot[(int)slot] = true;
            if (slot == sourceR) meleeWeapon = 1;
        }
    }

    for (int i=0; i<SLOT_NSIZE_S_2; ++i)
    {
        if (!copySlot[i]) continue;
        SITEMCUSTOM& item = generated[i];
        item.cGenType = EMGEN_INIT;
        item.cChnID = (BYTE)GetServerChannel();
        item.cFieldID = (BYTE)GetFieldSvrID();
        item.lnGenNum = GLITEMLMT::GetInstance().RegItemGen(item.sNativeID, EMGEN_INIT);
        item.dwPetID = 0;
        item.dwVehicleID = 0;
        item.bVietnamGainItem = false;
        if (item.lnGenNum <= 0)
        {
            CConsoleMessage::GetInstance()->Write(
                "RanLife loadout denied: item-generation-failed slot=%d item=%u/%u",
                i, item.sNativeID.wMainID, item.sNativeID.wSubID);
            return FALSE;
        }
        ++copied;
    }
    if (!copied)
    {
        CConsoleMessage::GetInstance()->Write(
            "RanLife loadout denied: no-compatible-items template=%u", templateCharID);
        return FALSE;
    }

    actor->SetUseArmSub(useSub);
    for (int i=0; i<SLOT_NSIZE_S_2; ++i)
        if (copySlot[i]) actor->SLOT_ITEM(generated[i], (EMSLOT)i);
    actor->INIT_DATA(FALSE, FALSE);

    if (!SaveRanLifePersistentAI(actor->GetRanLifeUserNum()))
    {
        for (int i=0; i<SLOT_NSIZE_S_2; ++i)
            if (copySlot[i]) actor->RELEASE_SLOT_ITEM((EMSLOT)i);
        actor->SetUseArmSub(FALSE);
        actor->INIT_DATA(FALSE, FALSE);
        CConsoleMessage::GetInstance()->Write(
            "RanLife loadout failed: persistence-save actor=%u", aiCharID);
        return FALSE;
    }

    for (int i=0; i<SLOT_NSIZE_S_2; ++i)
    {
        if (!copySlot[i]) continue;
        GLMSG::SNETPC_PUTON_UPDATE_BRD update;
        update.dwGaeaID = actor->m_dwGaeaID;
        update.emSlot = (EMSLOT)i;
        update.sItemClient.Assign(generated[i]);
        actor->SendMsgViewAround((NET_MSG_GENERIC*)&update);
        GLITEMLMT::GetInstance().ReqItemRoute(generated[i], ID_CHAR, 0,
            ID_CHAR, actor->m_dwCharID, EMITEM_ROUTE_CHAR, generated[i].wTurnNum);
    }
    GLMSG::SNETPC_PUTON_CHANGE_BRD weaponBank;
    weaponBank.dwGaeaID = actor->m_dwGaeaID;
    weaponBank.bUseArmSub = actor->IsUseArmSub();
    actor->SendMsgViewAround((NET_MSG_GENERIC*)&weaponBank);

    CConsoleMessage::GetInstance()->Write(
        "RanLife loadout: ok actor=%u template=%u copied=%d skipped=%d melee-weapon=%d unique-items=1 persisted=1",
        aiCharID, templateCharID, copied, skipped, meleeWeapon);
    return TRUE;
}

BOOL GLGaeaServer::StopRanLifePilot ()
{
    const BOOL huntStopped = StopRanLifeHunt();
    GaeaPilotPort port(*this);
    return m_ranLifePilot.Stop(port, GetTickCount()) && huntStopped ? TRUE : FALSE;
}

void GLGaeaServer::StatusRanLifePilot ()
{
    StatusRanLifeHunt();
    CConsoleMessage::GetInstance()->Write("RanLife M1A: actor=%u generation=%u state=%s brain=%d reason=%s pending=%u",
        m_ranLifePilot.Actor().id, m_ranLifePilot.Actor().generation, m_ranLifePilot.Status(),
        int(m_ranLifePilot.BrainMode()), RanLife::ReasonName(m_ranLifePilot.BrainReason()), m_ranLifePilot.Sequence());
}

void GLGaeaServer::FrameMoveRanLifePilot ()
{
    FrameMoveRanLifePersistentAI();
    FrameMoveRanLifeHunt();
    if (!m_ranLifePilot.Running()) return;
    GaeaPilotPort port(*this);
    const bool wasRunning = m_ranLifePilot.Running();
    if (IsReserveServerStop()) StopRanLifePilot();
    else m_ranLifePilot.Frame(port, GetTickCount());
    if (wasRunning && !m_ranLifePilot.Running()) StatusRanLifePilot();
}

BOOL GLGaeaServer::LoadRanLifePersistentAI ( DWORD dwUserNum, DWORD& dwChaNum )
{
    dwChaNum = 0;
    PGLCHAR existing = FindRanLifePersistentActor(*this, dwUserNum);
    if (existing)
    {
        dwChaNum = existing->m_dwCharID;
        return TRUE;
    }

    COdbcManager* db = COdbcManager::GetInstance();
    if (!db || !db->IsRanLifeRegistryAvailable()) return FALSE;

    SRANLIFE_DBIDENTITY identity;
    char leaseToken[RANLIFE_LEASE_TOKEN_LENGTH] = {0};
    if (db->AcquireRanLifeLease(dwUserNum, m_dwFieldSvrID, RANLIFE_RUNTIME_LEASE_SECONDS,
        identity, leaseToken, sizeof(leaseToken)) != DB_OK) return FALSE;

    SCHARDATA2 data;
    if (identity.dwUserNum != dwUserNum || identity.dwCharNum == 0 ||
        db->GetCharacterInfo((int)dwUserNum, (int)identity.dwCharNum, &data) != DB_OK ||
        db->ReadUserInven(&data) != DB_OK || data.GetUserID() != dwUserNum ||
        data.m_dwCharID != identity.dwCharNum || strcmp(data.m_szName, identity.szAIName) != 0)
    {
        db->ReleaseRanLifeLease(dwUserNum, m_dwFieldSvrID, leaseToken);
        return FALSE;
    }

    BOOL reprofiled = FALSE;
    const EMCHARINDEX previousProfile = data.GETCHARINDEX();
    const WORD preservedLevel = data.m_wLevel;
    if (identity.dwTemplateCharNum == 0 &&
        db->EnsureRanLifeAutoProfile(dwUserNum, m_dwFieldSvrID, leaseToken,
            &data, reprofiled) != DB_OK)
    {
        CConsoleMessage::GetInstance()->Write(
            "RanLife persistent load denied: auto-profile-migration-failed user=%u char=%u class=%u level=%u",
            dwUserNum, identity.dwCharNum, (DWORD)data.m_emClass, (DWORD)data.m_wLevel);
        db->ReleaseRanLifeLease(dwUserNum, m_dwFieldSvrID, leaseToken);
        return FALSE;
    }
    if (reprofiled)
    {
        CConsoleMessage::GetInstance()->Write(
            "RanLife auto-profile migrated: user=%u char=%u old-index=%u new-index=%u level=%u preserved=1",
            dwUserNum, identity.dwCharNum, (DWORD)previousProfile,
            (DWORD)data.GETCHARINDEX(), (DWORD)preservedLevel);
    }

    // Existing automatic-profile rows created by M4 used scale 1.0. Apply the
    // stable height policy on load; the normal autosave persists it without a
    // direct migration query. Legacy template identities remain untouched.
    if (identity.dwTemplateCharNum == 0 && IsRanLifeReservedIdentity(dwUserNum))
        data.m_fScaleRange = RanLife::AutoProfileScale(dwUserNum - RANLIFE_VIRTUAL_USER_BASE);

    _snprintf(data.m_szUID, USR_ID_LENGTH, "RL%u", dwUserNum);
    data.m_szUID[USR_ID_LENGTH] = 0;
    if (!CreateRanLifePersistentAI(&data, leaseToken, &dwChaNum))
    {
        db->ReleaseRanLifeLease(dwUserNum, m_dwFieldSvrID, leaseToken);
        dwChaNum = 0;
        return FALSE;
    }

    PGLCHAR loaded=GetCharID(dwChaNum);
    if (loaded && UseRanLifeLoadLevelCard(*loaded))
    {
        const BOOL saved=SaveRanLifePersistentAI(dwUserNum);
        CConsoleMessage::GetInstance()->Write(
            "RanLife load card: user=%u level=150 save=%s",dwUserNum,saved ? "ok" : "pending");
    }

    CConsoleMessage::GetInstance()->Write(
        "RanLife persistent load: user=%u char=%u name=%s school=%u class=%u sex=%u scale=%.2f profile=%s lease=active",
        dwUserNum, dwChaNum, identity.szAIName, (DWORD)data.m_wSchool,
        (DWORD)data.m_emClass, (DWORD)data.m_wSex, data.m_fScaleRange,
        identity.dwTemplateCharNum == 0 ? "auto" : "template");
    return TRUE;
}

BOOL GLGaeaServer::ProvisionRanLifePersistentAI ( DWORD dwTemplateChaNum, const char* szAIName,
    DWORD& dwUserNum, DWORD& dwChaNum, BOOL bLoadAfterProvision )
{
    dwUserNum = 0;
    dwChaNum = 0;
    COdbcManager* db = COdbcManager::GetInstance();
    if (!db || !db->IsRanLifeRegistryAvailable() || !szAIName || !szAIName[0]) return FALSE;
    if (db->ReserveRanLifeIdentity(dwTemplateChaNum, szAIName, dwUserNum) != DB_OK) return FALSE;

    SRANLIFE_DBIDENTITY identity;
    char provisionToken[RANLIFE_LEASE_TOKEN_LENGTH] = {0};
    if (db->AcquireRanLifeProvisionLease(dwUserNum, m_dwFieldSvrID, 300,
        identity, provisionToken, sizeof(provisionToken)) != DB_OK) return FALSE;
    if (db->ProvisionRanLifeCharacter(dwUserNum, m_dwFieldSvrID,
        provisionToken, dwChaNum) != DB_OK) return FALSE;

    // Population provisioning is a database operation. Loading every newly
    // created actor here couples registry size to this Field's live slot limit
    // (the previous path stopped at 348/500). Runtime start loads only the
    // requested online population later.
    if (!bLoadAfterProvision) return TRUE;

    DWORD loadedChaNum = 0;
    if (!LoadRanLifePersistentAI(dwUserNum, loadedChaNum)) return FALSE;
    dwChaNum = loadedChaNum;
    return TRUE;
}

BOOL GLGaeaServer::SaveRanLifePersistentAI ( DWORD dwUserNum, CByteStream* savedInventory )
{
    PGLCHAR actor = FindRanLifePersistentActor(*this, dwUserNum);
    if (!actor) return FALSE;
    if (RanLife::IsHunterPotionRecoveryUncertain(*actor)) return FALSE;
    COdbcManager* db = COdbcManager::GetInstance();
    if (!db || !db->RenewRanLifeLease(dwUserNum, m_dwFieldSvrID,
        RANLIFE_RUNTIME_LEASE_SECONDS, actor->GetRanLifeLeaseToken())) return FALSE;

    DWORD now = GetTickCount();
    actor->SetRanLifeHeartbeatTick(now);
    actor->SetRanLifeSaveTick(now);
    actor->SavePosition();
    SCHARDATA2 snapshot;
    snapshot.Assign(actor->GetCharData2());
    // Raw native inventory records contain padding. Capture the same snapshot
    // passed to SaveCharacter; a second Assign may produce different bytes.
    // The caller must ignore this image unless the entire save succeeds.
    if (savedInventory && !snapshot.GETINVENTORYE_BYBUF(*savedInventory)) return FALSE;
    if (db->SaveCharacter(&snapshot) != DB_OK) return FALSE;
    if (!db->MarkRanLifeSaved(dwUserNum, actor->m_dwCharID,
        m_dwFieldSvrID, actor->GetRanLifeLeaseToken())) return FALSE;

    CConsoleMessage::GetInstance()->Write(
        "RanLife persistent save: user=%u char=%u result=ok", dwUserNum, actor->m_dwCharID);
    return TRUE;
}

BOOL GLGaeaServer::UnloadRanLifePersistentAI ( DWORD dwUserNum )
{
    PGLCHAR actor = FindRanLifePersistentActor(*this, dwUserNum);
    if (!actor || !SaveRanLifePersistentAI(dwUserNum)) return FALSE;
    DWORD charNum = actor->m_dwCharID;
    if (!COdbcManager::GetInstance()->ReleaseRanLifeLease(dwUserNum, m_dwFieldSvrID,
        actor->GetRanLifeLeaseToken())) return FALSE;
    actor->ClearRanLifePersistent();
    if (!DespawnServerAI(charNum)) return FALSE;
    CConsoleMessage::GetInstance()->Write(
        "RanLife persistent unload: user=%u char=%u result=ok", dwUserNum, charNum);
    return TRUE;
}

void GLGaeaServer::StatusRanLifePersistentAI ()
{
    DWORD count = 0;
    for (DWORD i = 0; i < GetMaxClient(); ++i)
    {
        PGLCHAR actor = GetChar(i);
        if (!actor || !actor->IsRanLifePersistent()) continue;
        ++count;
        CConsoleMessage::GetInstance()->Write(
            "RanLife persistent: user=%u char=%u name=%s map=%u pos=(%.1f,%.1f,%.1f) gaea=%u ready=%d lease=active",
            actor->GetRanLifeUserNum(), actor->m_dwCharID, actor->m_szName, actor->m_sMapID.dwID,
            actor->m_vPos.x, actor->m_vPos.y, actor->m_vPos.z, actor->m_dwGaeaID,
            actor->IsSTATE(EM_GETVA_AFTER) ? 1 : 0);
    }
    CConsoleMessage::GetInstance()->Write("RanLife persistent count=%u", count);
}

void GLGaeaServer::FrameMoveRanLifePersistentAI ()
{
    static DWORD lastMaintenance = 0;
    DWORD now = GetTickCount();
    FrameMoveRanLifeDesiredPopulation(now);
    FrameMoveRanLifeIntegratedMaintenance(now);
    // Retire an ambiguous commit in this very lifecycle pass, before another
    // combat/trade frame can mutate the old in-memory inventory. Do not wait
    // for the ordinary one-second lease/autosave sweep.
    for (DWORD slot=0;slot<GetMaxClient();++slot)
    {
        PGLCHAR uncertain=GetChar(slot);
        if (!uncertain || !uncertain->IsRanLifePersistent() ||
            !RanLife::IsHunterPotionRecoveryUncertain(*uncertain)) continue;
        const DWORD reload=uncertain->m_dwCharID;
        CConsoleMessage::GetInstance()->Write(
            "RanLife inventory commit uncertain; reloading without save: user=%u char=%u",
            uncertain->GetRanLifeUserNum(),reload);
        uncertain->ClearRanLifePersistent();
        DespawnServerAI(reload);
    }
    if (now - lastMaintenance < 1000) return;
    lastMaintenance = now;

    std::vector<DWORD> lostLeaseChars;
    for (DWORD i = 0; i < GetMaxClient(); ++i)
    {
        PGLCHAR actor = GetChar(i);
        if (!actor || !actor->IsRanLifePersistent()) continue;
        if (RanLife::IsHunterPotionRecoveryUncertain(*actor))
        { lostLeaseChars.push_back(actor->m_dwCharID); continue; }
        if (now - actor->GetRanLifeHeartbeatTick() >= RANLIFE_HEARTBEAT_MILLISECONDS)
        {
            if (!COdbcManager::GetInstance()->RenewRanLifeLease(actor->GetRanLifeUserNum(),
                m_dwFieldSvrID, RANLIFE_RUNTIME_LEASE_SECONDS, actor->GetRanLifeLeaseToken()))
            {
                lostLeaseChars.push_back(actor->m_dwCharID);
                continue;
            }
            actor->SetRanLifeHeartbeatTick(now);
        }
        if (now - actor->GetRanLifeSaveTick() >= RANLIFE_SAVE_MILLISECONDS)
        {
            actor->SetRanLifeSaveTick(now);
            if (!SaveRanLifePersistentAI(actor->GetRanLifeUserNum()))
                CConsoleMessage::GetInstance()->Write(
                    "RanLife persistent autosave failed: user=%u char=%u",
                    actor->GetRanLifeUserNum(), actor->m_dwCharID);
        }
    }

    for (size_t i = 0; i < lostLeaseChars.size(); ++i)
    {
        PGLCHAR actor = GetCharID(lostLeaseChars[i]);
        if (!actor || !actor->IsRanLifePersistent()) continue;
        CConsoleMessage::GetInstance()->Write(
            RanLife::IsHunterPotionRecoveryUncertain(*actor) ?
            "RanLife inventory commit uncertain; reloading without save: user=%u char=%u" :
            "RanLife persistent lease lost; despawning without save: user=%u char=%u",
            actor->GetRanLifeUserNum(), actor->m_dwCharID);
        actor->ClearRanLifePersistent();
        DespawnServerAI(lostLeaseChars[i]);
    }
}

void GLGaeaServer::ShutdownRanLifePersistentAI ()
{
    // Create() calls CleanUp() before OneTimeSceneInit() allocates m_PCArray.
    // Nothing can be persistent at that point, and GetChar() would dereference
    // the null array, so leave the startup cleanup path immediately.
    if (!m_PCArray) return;

    std::vector<DWORD> users;
    for (DWORD i = 0; i < GetMaxClient(); ++i)
    {
        PGLCHAR actor = GetChar(i);
        if (actor && actor->IsRanLifePersistent()) users.push_back(actor->GetRanLifeUserNum());
    }
    for (size_t i = 0; i < users.size(); ++i)
    {
        if (UnloadRanLifePersistentAI(users[i])) continue;
        PGLCHAR actor = FindRanLifePersistentActor(*this, users[i]);
        if (!actor) continue;
        DWORD charNum = actor->m_dwCharID;
        CConsoleMessage::GetInstance()->Write(
            "RanLife persistent shutdown fallback: user=%u char=%u lease expires naturally",
            users[i], charNum);
        actor->ClearRanLifePersistent();
        DespawnServerAI(charNum);
    }
}

void GLGaeaServer::ForgetRanLifePilot ( DWORD charID )
{
    ForgetRanLifeHunt(charID);
    if (m_ranLifePilot.Actor().id != charID) return;
    StopRanLifePilot();
    m_ranLifePilot.Forget(GetTickCount());
}
