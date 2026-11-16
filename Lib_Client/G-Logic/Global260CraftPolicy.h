#ifndef GLOBAL260_CRAFT_POLICY_H_
#define GLOBAL260_CRAFT_POLICY_H_

#include "GLItem.h"
#include "GLItemMix.h"
#include "Global260AdditionalBases.h"
#include "Global260CuratedSelection.h"
#include "ArmorRewardsCraftPolicy.h"

// Read-only preflight. It never charges gold, consumes items or writes state.
namespace Global260Craft
{
    enum { FIRST_RECIPE_KEY=8, RECIPE_COUNT=518 };
    enum Result { OK, INVALID_RECIPE, LOW_LEVEL, NO_MONEY, NO_SPACE, MISSING_MATERIAL, MODIFIED_EQUIPMENT, INVALID_BATCH };

    inline bool IsManaged(const ITEM_MIX& recipe)
    {
        return ArmorRewardsCraft::IsManaged(recipe) || recipe.sResultItem.sNID.wMainID==2800 ||
            (recipe.dwKey>=FIRST_RECIPE_KEY && recipe.dwKey<FIRST_RECIPE_KEY+RECIPE_COUNT);
    }

    inline bool Pristine(const SITEMCUSTOM& item,const SITEM& definition)
    {
        const WORD color1=definition.sBasicOp.bItemColor ? definition.sBasicOp.wItemColor1 : ITEMCOLOR_WHITE;
        const WORD color2=definition.sBasicOp.bItemColor ? definition.sBasicOp.wItemColor2 : ITEMCOLOR_WHITE;
        return item.wTurnNum==1 && item.nidDISGUISE==SNATIVEID(false) && item.tDISGUISE==0 &&
            item.cDAMAGE==0 && item.cDEFENSE==0 && item.cRESIST_FIRE==0 && item.cRESIST_ICE==0 &&
            item.cRESIST_ELEC==0 && item.cRESIST_POISON==0 && item.cRESIST_SPIRIT==0 &&
            item.cOptTYPE1==0 && item.cOptTYPE2==0 && item.cOptTYPE3==0 && item.cOptTYPE4==0 &&
            item.nOptVALUE1==0 && item.nOptVALUE2==0 && item.nOptVALUE3==0 && item.nOptVALUE4==0 &&
            item.dwPetID==0 && item.dwVehicleID==0 && item.wColor1==color1 && item.wColor2==color2;
    }

    inline bool DefinitionValid(const ITEM_MIX& recipe,const SITEM* result,const SITEM* const definitions[ITEMMIX_ITEMNUM])
    {
        if(ArmorRewardsCraft::IsManaged(recipe)) return ArmorRewardsCraft::DefinitionValid(recipe,result,definitions);
        const WORD sub=recipe.sResultItem.sNID.wSubID;
        const bool finalTier=(sub%2)!=0;
        if(!result || recipe.sResultItem.sNID.wMainID!=2800 || sub>=RECIPE_COUNT || !IsCuratedSub(sub) ||
            result->sBasicOp.sNativeID!=recipe.sResultItem.sNID || recipe.dwKey!=FIRST_RECIPE_KEY+sub ||
            recipe.sResultItem.nNum!=1 || recipe.dwRate!=(finalTier?60U:70U) || recipe.dwPrice!=(finalTier?500000U:100000U) ||
            recipe.wLevelReq!=260 || recipe.bGenerateRandomValue || recipe.dwData1 || recipe.dwData2 ||
            recipe.cDAMAGE || recipe.cDEFENSE || recipe.cRESIST_FIRE || recipe.cRESIST_ICE ||
            recipe.cRESIST_ELEC || recipe.cRESIST_POISON || recipe.cRESIST_SPIRIT ||
            result->sBasicOp.emItemType!=ITEM_SUIT || result->sBasicOp.wReqLevelDW!=260 ||
            result->sBasicOp.dwFlags!=(TRADE_GARBAGE|TRADE_EVENT_SGL) || result->sBasicOp.bItemTransfer ||
            !result->sBasicOp.wInvenSizeX || !result->sBasicOp.wInvenSizeY)
            return false;
        if(sub>=362 && result->sBasicOp.dwReqCharClass!=ADDITIONAL_BASES[(sub-362)/2].classes) return false;
        unsigned equipment=0,materials=0;const SITEM* base=NULL;
        for(int i=0;i<ITEMMIX_ITEMNUM;++i)
        {
            const ITEMMIX_DATA& row=recipe.sMeterialItem[i];
            if(row.sNID==SNATIVEID(false)) { if(row.nNum || row.bKeepOnFail) return false;continue; }
            if(!row.nNum || !definitions[i] || definitions[i]->sBasicOp.sNativeID!=row.sNID) return false;
            for(int j=0;j<i;++j) if(recipe.sMeterialItem[j].sNID==row.sNID) return false;
            if(definitions[i]->sBasicOp.emItemType==ITEM_SUIT)
            {
                if(row.nNum!=1 || row.bKeepOnFail!=(finalTier?TRUE:FALSE)) return false;
                if(finalTier && (row.sNID.wMainID!=2800 || row.sNID.wSubID!=sub-1)) return false;
                if(!finalTier) {
                    if(definitions[i]->sSuitOp.emSuit>=SUIT_UPPER && definitions[i]->sSuitOp.emSuit<=SUIT_FOOT &&
                        definitions[i]->sBasicOp.wReqLevelDW<195) return false;
                    if(sub<362) {
                        if(row.sNID.wMainID==2800 || definitions[i]->sBasicOp.wReqLevelDW!=195 ||
                            (definitions[i]->sBasicOp.dwFlags&ITEM_DISGUISE)) return false;
                    } else {
                        const AdditionalBase& allowed=ADDITIONAL_BASES[(sub-362)/2];
                        if(row.sNID.wMainID!=allowed.mainID || row.sNID.wSubID!=allowed.subID ||
                            (definitions[i]->sBasicOp.dwFlags&ITEM_DISGUISE)) return false;
                    }
                }
                base=definitions[i];++equipment;
            }
            else
            {
                if(row.bKeepOnFail || definitions[i]->sBasicOp.emItemType!=ITEM_MATERIALS || row.sNID.wMainID!=950) return false;
                unsigned expected=0;
                if(row.sNID.wSubID==260) expected=finalTier?60:20;
                else if(row.sNID.wSubID==261 || row.sNID.wSubID==262) expected=finalTier?30:5;
                else return false;
                if(row.nNum!=expected) return false;++materials;
            }
        }
        return equipment==1 && materials==3 && base &&
            (sub<362 ? base->sBasicOp.dwReqCharClass==result->sBasicOp.dwReqCharClass :
             (base->sBasicOp.dwReqCharClass & result->sBasicOp.dwReqCharClass)==result->sBasicOp.dwReqCharClass) &&
            base->sSuitOp.emSuit==result->sSuitOp.emSuit;
    }

    inline Result Validate(const ITEM_MIX& recipe,const SITEM* result,const SITEM* const definitions[ITEMMIX_ITEMNUM],
        const SITEMCUSTOM* const inputs[ITEMMIX_ITEMNUM],const DWORD available[ITEMMIX_ITEMNUM],
        bool exactStacks,WORD level,LONGLONG gold,bool hasSpace,unsigned batchCount)
    {
        if(!DefinitionValid(recipe,result,definitions)) return INVALID_RECIPE;
        if(batchCount!=1) return INVALID_BATCH;
        if(level<recipe.wLevelReq) return LOW_LEVEL;
        if(gold<0 || gold<recipe.dwPrice) return NO_MONEY;
        if(!hasSpace) return NO_SPACE;
        for(int i=0;i<ITEMMIX_ITEMNUM;++i)
        {
            const ITEMMIX_DATA& row=recipe.sMeterialItem[i];
            if(row.sNID==SNATIVEID(false)) { if(inputs[i]) return MISSING_MATERIAL;continue; }
            if(!inputs[i] || inputs[i]->sNativeID!=row.sNID || available[i]<row.nNum ||
                (exactStacks && available[i]!=row.nNum)) return MISSING_MATERIAL;
            for(int j=0;j<i;++j) if(inputs[j]==inputs[i]) return MISSING_MATERIAL;
            if(definitions[i]->sBasicOp.emItemType==ITEM_SUIT && !Pristine(*inputs[i],*definitions[i])) return MODIFIED_EQUIPMENT;
        }
        return OK;
    }
}
#endif
