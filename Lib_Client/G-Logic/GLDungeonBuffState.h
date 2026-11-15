#pragma once
#include "GLDefine.h"

// Field-only ownership, never part of SCHARDATA or the network protocol.
template <unsigned int Capacity> struct GLDUNGEON_BUFF_STATE
{
    struct SLOT
    {
        SNATIVEID sidSkill;
        WORD wLevel;
        bool bOwned;
        SLOT() : sidSkill(false), wLevel(0), bOwned(false) {}
    };
    SLOT slots[Capacity];
    SNATIVEID sidAdmission;
    BYTE byDungeon; // 1: Monster Hunt, 2: Abyss; set only by Agent admission.

    GLDUNGEON_BUFF_STATE() : sidAdmission(false), byDungeon(0) {}
    void Invalidate(unsigned int slot)
    {
        if (slot<Capacity) slots[slot]=SLOT();
    }
    void Reset()
    {
        for (unsigned int i=0; i<Capacity; ++i) Invalidate(i);
        sidAdmission=NATIVEID_NULL();
        byDungeon=0;
    }
    bool Owns(unsigned int slot, SNATIVEID skill, WORD rank) const
    {
        return slot<Capacity && slots[slot].bOwned &&
            slots[slot].sidSkill==skill && slots[slot].wLevel==rank;
    }
    void Claim(unsigned int slot, SNATIVEID skill, WORD rank)
    {
        if (slot>=Capacity) return;
        slots[slot].sidSkill=skill;
        slots[slot].wLevel=rank;
        slots[slot].bOwned=true;
    }
};
