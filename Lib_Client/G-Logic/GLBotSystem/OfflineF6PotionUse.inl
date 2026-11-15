// Member-scope implementation for GLChar::AutoPotionReaction. Only an exact
// running human Offline Bot enters this branch; saves/checkpoints never do.
if (!RANPARAM::bUseAutoPotion || nIndex<0 || nIndex>=EMACTIONQUICK_SIZE ||
    !IsValidBody() || !m_sHP.wNow || m_bProhibitPotion) return;
const SACTION_SLOT& action=m_sACTIONQUICK[nIndex];
if (!action.VALID() || action.wACT!=EMACT_SLOT_DRUG) return;
SITEM* item=GLItemMan::GetInstance().GetItem(action.sNID);
if (!item || item->sBasicOp.emItemType!=ITEM_CURE ||
    !SIMPLE_CHECK_ITEM(item->sBasicOp.sNativeID)) return;
if (!F6PotionRules::ShouldUse(item->sDrugOp.emDrug,m_sHP.wNow,m_sHP.wMax,
    m_sMP.wNow,m_sMP.wMax,m_sSP.wNow,m_sSP.wMax,m_pAutoPotion.m_nHPSet,
    m_pAutoPotion.m_nMPSet,m_pAutoPotion.m_nSPSet,
    m_pLandMan && !m_pLandMan->m_bPVPTyrannyMap)) return;
SINVENITEM* inventory=m_cInventory.FindItem(action.sNID);
if (!inventory || IsCoolTime(action.sNID)) return;
const DWORD beforeHP=m_sHP.wNow;
const DWORD itemID=action.sNID.dwID;
const WORD beforeCount=inventory->sItemCustom.wTurnNum;
GLMSG::SNETPC_REQ_INVENDRUG request;
request.wPosX=inventory->wPosX;request.wPosY=inventory->wPosY;
// Same authoritative use/combined recovery/consumption/cooldown as online F6.
const HRESULT used=MsgReqInvenDrug(reinterpret_cast<NET_MSG_GENERIC*>(&request));
if (OfflinePlayer::HumanPotionTraceDue(*this,GetTickCount()))
{
    SINVENITEM* after=m_cInventory.FindPosItem(request.wPosX,request.wPosY);
    const WORD afterCount=after && after->sItemCustom.sNativeID.dwID==itemID ? after->sItemCustom.wTurnNum : 0;
    CDebugSet::ToFileWithTime("OfflinePlayer-Field.log",
        "POTION_RESULT user=%u char=%u slot=%d item=%u result=%ld hpBefore=%u hpAfter=%u countBefore=%u countAfter=%u",
        GetUserID(),m_dwCharID,nIndex,itemID,(long)used,beforeHP,(DWORD)m_sHP.wNow,
        (unsigned)beforeCount,(unsigned)afterCount);
}
