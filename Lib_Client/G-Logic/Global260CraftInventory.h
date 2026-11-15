#ifndef GLOBAL260_CRAFT_INVENTORY_H_
#define GLOBAL260_CRAFT_INVENTORY_H_
#include "Global260CraftPolicy.h"
#include "GLInventory.h"
#include "GLItemMan.h"
#include "ItemCompoundMaterial.h"

namespace Global260Craft
{
    inline Result CheckCompound(const ITEM_MIX& recipe,GLInventory& inventory,WORD level,LONGLONG gold,unsigned batchCount)
    {
        const SITEM* definitions[ITEMMIX_ITEMNUM]={0};
        const SITEMCUSTOM* inputs[ITEMMIX_ITEMNUM]={0};DWORD available[ITEMMIX_ITEMNUM]={0};
        SITEM* result=GLItemMan::GetInstance().GetItem(recipe.sResultItem.sNID);
        for(int i=0;i<ITEMMIX_ITEMNUM;++i)
        {
            const SNATIVEID id=recipe.sMeterialItem[i].sNID;
            if(id==SNATIVEID(false)) continue;
            SITEM* definition=GLItemMan::GetInstance().GetItem(id);definitions[i]=definition;
            if(!definition) continue;
            SINVENITEM* selected=definition->ISPILE() ? inventory.FindItem(id) : ItemCompoundMaterial::FindSingle(inventory,id);
            if(selected) inputs[i]=&selected->sItemCustom;
            available[i]=definition->ISPILE() ? inventory.CountTurnItem(id) : ItemCompoundMaterial::CountSingle(inventory,id);
        }
        if(!DefinitionValid(recipe,result,definitions)) return INVALID_RECIPE;
        WORD x=0,y=0;
        const bool space=result->sBasicOp.wInvenSizeX<=inventory.GetSizeX() &&
            result->sBasicOp.wInvenSizeY<=inventory.GetSizeY() &&
            inventory.FindInsrtable(result->sBasicOp.wInvenSizeX,result->sBasicOp.wInvenSizeY,x,y)!=FALSE;
        return Validate(recipe,result,definitions,inputs,available,false,level,gold,space,batchCount);
    }
}
#endif
