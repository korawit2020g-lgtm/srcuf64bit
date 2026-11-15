#pragma once
#include "GLInventory.h"

// Count inventory objects, not occupied grid cells or durability/charge counts.
namespace ItemCompoundMaterial
{
    inline SINVENITEM* FindSingle(GLInventory& inventory, SNATIVEID id)
    {
        GLInventory::CELL_MAP* cells = inventory.GetItemList();
        for (GLInventory::CELL_MAP::iterator it = cells->begin(); it != cells->end(); ++it)
        {
            SINVENITEM* p = it->second;
            if (p && p->sItemCustom.sNativeID == id &&
                p->sItemCustom.nidDISGUISE == SNATIVEID(false)) return p;
        }
        return NULL;
    }

    inline DWORD CountSingle(GLInventory& inventory, SNATIVEID id)
    {
        DWORD count = 0;
        GLInventory::CELL_MAP* cells = inventory.GetItemList();
        for (GLInventory::CELL_MAP::iterator it = cells->begin(); it != cells->end(); ++it)
        {
            SINVENITEM* p = it->second;
            if (p && p->sItemCustom.sNativeID == id &&
                p->sItemCustom.nidDISGUISE == SNATIVEID(false)) ++count;
        }
        return count;
    }
}
