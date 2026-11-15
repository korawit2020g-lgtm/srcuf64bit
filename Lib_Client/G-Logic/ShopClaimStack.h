#pragma once

#include "GLInventory.h"
#include <vector>

// Shop claims only. Do not merge timed items or discard custom attributes.
namespace ShopClaimStack
{
    inline bool Compatible(const SITEMCUSTOM& a, const SITEMCUSTOM& b)
    {
        return a.sNativeID == b.sNativeID && a.nidDISGUISE == b.nidDISGUISE &&
            a.tDISGUISE == b.tDISGUISE && a.cGenType == b.cGenType &&
            a.cDAMAGE == b.cDAMAGE && a.cDEFENSE == b.cDEFENSE &&
            a.cRESIST_FIRE == b.cRESIST_FIRE && a.cRESIST_ICE == b.cRESIST_ICE &&
            a.cRESIST_ELEC == b.cRESIST_ELEC && a.cRESIST_POISON == b.cRESIST_POISON &&
            a.cRESIST_SPIRIT == b.cRESIST_SPIRIT &&
            a.cOptTYPE1 == b.cOptTYPE1 && a.cOptTYPE2 == b.cOptTYPE2 &&
            a.cOptTYPE3 == b.cOptTYPE3 && a.cOptTYPE4 == b.cOptTYPE4 &&
            a.nOptVALUE1 == b.nOptVALUE1 && a.nOptVALUE2 == b.nOptVALUE2 &&
            a.nOptVALUE3 == b.nOptVALUE3 && a.nOptVALUE4 == b.nOptVALUE4 &&
            a.dwPetID == b.dwPetID && a.dwVehicleID == b.dwVehicleID &&
            a.bVietnamGainItem == b.bVietnamGainItem &&
            a.wColor1 == b.wColor1 && a.wColor2 == b.wColor2;
    }

    inline void MakeItem(SITEM* item, SITEMCUSTOM& custom)
    {
        custom.sNativeID = item->sBasicOp.sNativeID;
        custom.wTurnNum = item->GETAPPLYNUM();
        custom.cDAMAGE = (BYTE)item->sBasicOp.wGradeAttack;
        custom.cDEFENSE = (BYTE)item->sBasicOp.wGradeDefense;
        custom.cGenType = EMGEN_BILLING;
        if (item->sBasicOp.bItemColor)
        {
            custom.wColor1 = item->sBasicOp.wItemColor1;
            custom.wColor2 = item->sBasicOp.wItemColor2;
        }
    }

    struct Part
    {
        SINVENITEM* item;
        WORD count;
        Part(SINVENITEM* p, WORD n) : item(p), count(n) {}
    };

    struct Plan
    {
        std::vector<Part> parts;
        WORD remaining, x, y;
        Plan() : remaining(0), x(0), y(0) {}
    };

    // No inventory mutation here. A purchase must fit completely before delivery.
    inline bool Build(GLInventory& inventory, SITEM* item, const SITEMCUSTOM& custom, Plan& plan)
    {
        plan.parts.clear();
        plan.remaining = custom.wTurnNum;
        if (!plan.remaining) return false;
        if (item->ISPILE())
        {
            const WORD limit = item->sDrugOp.wPileNum;
            if (!limit || plan.remaining > limit) return false;
            if (!item->IsTIMELMT() && custom.nidDISGUISE == NATIVEID_NULL() &&
                !custom.tDISGUISE && !custom.dwPetID && !custom.dwVehicleID)
            {
                GLInventory::CELL_MAP* cells = inventory.GetItemList();
                for (GLInventory::CELL_MAP::iterator it = cells->begin();
                     it != cells->end() && plan.remaining; ++it)
                {
                    SINVENITEM* p = it->second;
                    if (!p || p->wPosY + item->sBasicOp.wInvenSizeY > inventory.GetValidCellY() ||
                        !Compatible(p->sItemCustom, custom) ||
                        p->sItemCustom.wTurnNum >= limit) continue;
                    WORD count = (WORD)(limit - p->sItemCustom.wTurnNum);
                    if (count > plan.remaining) count = plan.remaining;
                    plan.parts.push_back(Part(p, count));
                    plan.remaining -= count;
                }
            }
        }
        return !plan.remaining || inventory.FindInsrtable(
            item->sBasicOp.wInvenSizeX, item->sBasicOp.wInvenSizeY, plan.x, plan.y);
    }
}
