#pragma once
#include "PetFeedRules.h"

namespace OfflinePlayer
{
    enum PetFeedResult { PET_FEED_IDLE=0,PET_FEED_NO_FOOD,PET_FEED_COOLDOWN,PET_FEED_OK,PET_FEED_FAILED };

    inline PetFeedResult FeedHumanPet(GLChar& owner,GLPetField& pet,DWORD foodID)
    {
        if (!pet.IsValid() || pet.m_pOwner!=&owner || pet.m_dwOwner!=owner.m_dwGaeaID ||
            pet.m_dwOwnerCharID!=owner.GetCharID() || owner.m_dwPetGUID!=pet.m_dwGUID ||
            pet.m_sMapID.dwID!=owner.m_sMapID.dwID || !PetFeedRules::ShouldFeed(pet.m_nFull)) return PET_FEED_IDLE;
        SNATIVEID id;id.dwID=foodID;
        SINVENITEM* inventory=owner.m_cInventory.FindItem(id);
        if (!inventory) return PET_FEED_NO_FOOD;
        SITEM* food=GLItemMan::GetInstance().GetItem(inventory->sItemCustom.sNativeID);
        if (!food || food->sBasicOp.emItemType!=ITEM_PET_FOOD || food->sDrugOp.emDrug!=ITEM_DRUG_HP ||
            !owner.SIMPLE_CHECK_ITEM(inventory->sItemCustom.sNativeID)) return PET_FEED_NO_FOOD;
        if (food->sDrugOp.bInstance && inventory->sItemCustom.wTurnNum==0) return PET_FEED_NO_FOOD;
        if (owner.IsCoolTime(inventory->sItemCustom.sNativeID)) return PET_FEED_COOLDOWN;
        const int previous=pet.m_nFull;
        const WORD count=inventory->sItemCustom.wTurnNum;
        const WORD x=inventory->wPosX,y=inventory->wPosY;
        if (!pet.IncreaseFull(food->sDrugOp.wCureVolume,food->sDrugOp.bRatio) || pet.m_nFull<=previous)
        {pet.m_nFull=previous;return PET_FEED_FAILED;}
        // The existing inventory consumer owns item deletion, cooldown and dirty flags.
        if (!owner.DoDrugInvenItem(x,y))
        {pet.m_nFull=previous;return PET_FEED_FAILED;}
        pet.m_fTIMER=0.0f;
        CDebugSet::ToFileWithTime("OfflinePlayer-Field.log",
            "PET_FEED user=%u char=%u pet=%u food=%u fullBefore=%d fullAfter=%d countBefore=%u",
            owner.GetUserID(),owner.GetCharID(),pet.GetPetID(),foodID,previous,pet.m_nFull,(unsigned)count);
        return PET_FEED_OK;
    }
}
