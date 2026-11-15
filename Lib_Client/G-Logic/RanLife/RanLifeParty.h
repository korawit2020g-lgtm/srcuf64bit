#pragma once
#include "RanLifeAdmissionPolicy.h"

namespace RanLife
{
    inline bool PartyHuntIdentity(UInt32 user, UInt32 character)
    { return user>=20050U && user<=20499U && character==user; }

    // Fixed for this leader/map rather than rerolled every invite: repeatedly
    // polling a two-person party must not eventually inflate it to the cap.
    // Large cohorts are exceptional and reserved for high-level field maps.
    inline UInt32 PartyTargetSize(UInt32 leader, UInt32 map, UInt32 level,
        UInt32 minimum, UInt32 maximum, UInt32 engineCap)
    {
        if (!PartyHuntIdentity(leader,leader) || minimum<2U || minimum>maximum ||
            engineCap<2U || maximum>engineCap) return 0;
        const UInt32 mixed=StableMix(leader ^ StableMix(map) ^ 0x50545953U);
        const UInt32 roll=mixed%100U;
        UInt32 size=2U+(mixed/100U)%4U;
        if (level>=100U && SchoolMapSchool(map)<0 && roll>=97U && maximum>=7U)
            size=7U+(mixed/10000U)%2U;
        if (size<minimum) size=minimum;
        if (size>maximum) size=maximum;
        return size;
    }
}
