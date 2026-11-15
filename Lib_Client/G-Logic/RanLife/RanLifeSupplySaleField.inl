// Included after the native loot helpers. No synthetic items or money.
#include "RanLifeSupplySaleField.h"
#include "RanLifeSkillMetadata.h"
namespace RanLife
{
    namespace SupplySaleDetail
    {
        inline bool Candidate(GLChar& actor,const SITEMCUSTOM& custom,SITEM& item)
        {
            // Only unneeded real monster/boss equipment and upgrade materials.
            // Consumables, ammo, quest rewards and starter items stay owned.
            return custom.cGenType==EMGEN_MOB && custom.lnGenNum>0 &&
                !custom.dwPetID && !custom.dwVehicleID && custom.nidDISGUISE==SNATIVEID(false) &&
                item.sBasicOp.IsSALE() && !item.sBasicOp.IsEVENT() && !item.IsTIMELMT() &&
                (item.sBasicOp.emItemType==ITEM_SUIT || item.sBasicOp.emItemType==ITEM_GRINDING) &&
                item.GETSELLPRICE(custom.wTurnNum)>0 && !HunterKeepLoot(actor,custom);
        }
    }
    bool SellHunterSupplyItem(GLGaeaServer& field,GLChar& actor,GLCrow& npc)
    {
        if(!SupplyDetail::Identity(actor) || actor.GetUserID()!=actor.GetRanLifeUserNum() ||
            actor.GetRanLifeFieldServer()!=&field || !HasHunterFieldStateBinding(actor) ||
            IsHunterPotionRecoveryUncertain(actor) || GetTownRole(actor)!=TOWN_HUNTER ||
            !field.IsRanLifeHuntEnabled(actor.GetRanLifeUserNum()) || field.IsReserveServerStop() || field.m_bEmptyMsg ||
            field.GetCharID(actor.m_dwCharID)!=&actor || field.GetChar(actor.m_dwGaeaID)!=&actor ||
            !actor.m_pLandMan || field.GetByMapID(actor.m_sMapID)!=actor.m_pLandMan ||
            !actor.IsSTATE(EM_GETVA_AFTER) || actor.IsSTATE(EM_REQ_LOGOUT) || actor.IsSTATE(EM_ACT_DIE) ||
            !actor.IsValidBody() || !actor.GetNowHP() || actor.IsServerAFK() ||
            actor.m_bSTATE_STUN || actor.m_bPassenger || actor.m_bVehicle || actor.m_sCONFTING.IsCONFRONTING() ||
            !actor.IsACTION(GLAT_IDLE) || actor.m_actorMove.PathIsActive() || actor.VALID_HOLD_ITEM() ||
            actor.m_sTrade.Valid() || actor.m_sPMarket.IsOpen() || IsCommerceBusy(actor) ||
            HasHunterPartySupportPending(field,actor) || HasHunterMobSkillPendingEffects(field,actor) ||
            npc.m_pLandMan!=actor.m_pLandMan || actor.m_pLandMan->GetCrow(npc.m_dwGlobID)!=&npc ||
            npc.GetCrow()!=CROW_NPC || !npc.m_pCrowData || !npc.m_pCrowData->m_sNpcTalkDlg.IsMARKET())return false;
        const D3DXVECTOR3 delta=actor.m_vPos-npc.GetPosition();
        const float distance=D3DXVec3Length(&delta),rate=actor.GET_PK_SHOP2SALE()-actor.m_pLandMan->m_fCommissionRate;
        if(!SkillMetadataFinite(distance) || distance>float(actor.GETBODYRADIUS()+npc.GetBodyRadius()+50) ||
            !SkillMetadataFinite(rate) || rate<=0.0f)return false;
        GLInventory::CELL_MAP* items=actor.m_cInventory.GetItemList();unsigned scanned=0;
        for(GLInventory::CELL_MAP_ITER i=items->begin();i!=items->end() && scanned<256U;++i,++scanned)
        {
            SINVENITEM* entry=i->second;if(!entry)continue;
            SITEM* item=GLItemMan::GetInstance().GetItem(entry->sItemCustom.sNativeID);
            if(!item || !SupplySaleDetail::Candidate(actor,entry->sItemCustom,*item))continue;
            const SITEMCUSTOM sold=entry->sItemCustom;const WORD x=entry->wPosX,y=entry->wPosY;
            const LONGLONG before=actor.m_lnMoney;
            GLMSG::SNETPC_REQ_INVEN_TO_HOLD hold;hold.wPosX=x;hold.wPosY=y;
            actor.MsgProcess((NET_MSG_GENERIC*)&hold);
            if(!actor.VALID_HOLD_ITEM())return false;
            if(HunterLootDetail::SamePhysical(actor.GET_HOLD_ITEM(),sold) && actor.GET_HOLD_ITEM().wTurnNum==sold.wTurnNum)
            {
                GLMSG::SNETPC_REQ_SALE_TO_NPC sale;sale.sNID=npc.m_sNativeID;sale.dwNPCID=npc.m_dwGlobID;
                actor.MsgProcess((NET_MSG_GENERIC*)&sale);
            }
            const bool success=!actor.VALID_HOLD_ITEM() && actor.m_lnMoney>before;
            if(actor.VALID_HOLD_ITEM())HunterLootDetail::RestoreHold(actor,x,y);
            CDebugSet::ToFileWithTime("RanLifeSupply-Field.log",
                "sell user=%u npc=%u item=%u count=%u money=%I64d->%I64d result=%s",
                actor.GetRanLifeUserNum(),npc.m_dwGlobID,sold.sNativeID.dwID,DWORD(sold.wTurnNum),
                before,actor.m_lnMoney,success?"ok":"rejected");
            return success; // One actual native sale per maintenance slice.
        }
        return false;
    }
}
