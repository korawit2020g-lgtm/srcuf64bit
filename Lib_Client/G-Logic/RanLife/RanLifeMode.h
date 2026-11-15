#pragma once
#include "RanLifePilot.h"

namespace RanLife
{
    enum PopulationMode { MODE_NONE=0, MODE_HUNT=1, MODE_SHOP=2, MODE_AFK=3 };
    const UInt32 MODE_FIRST_ID=20000, MODE_LAST_ID=20499, MODE_MASK_WORDS=16;

    inline PopulationMode IdentityMode(UInt32 user)
    {
        if (user < MODE_FIRST_ID || user > MODE_LAST_ID) return MODE_NONE;
        if (user < 20025) return MODE_SHOP;
        return user < 20050 ? MODE_AFK : MODE_HUNT;
    }
    inline bool ValidModeMap(UInt32 map)
    { return (map & 65535U) < 65535U && (map >> 16) < 65535U; }
    // Map 22/0 is the tax-free market, never a hunter destination.
    inline bool ValidHuntMap(UInt32 map)
    { return ValidModeMap(map) && map != 22U; }
    inline bool ValidModeRange(UInt32 mode, UInt32 first, UInt32 count)
    {
        return mode >= MODE_HUNT && mode <= MODE_AFK && count > 0 && count <= 500 &&
            first >= MODE_FIRST_ID && first <= MODE_LAST_ID && count <= MODE_LAST_ID-first+1 &&
            UInt32(IdentityMode(first)) == mode && UInt32(IdentityMode(first+count-1)) == mode;
    }
    inline void MarkModeIdentity(UInt32* mask, UInt32 user)
    {
        if (mask && user >= MODE_FIRST_ID && user <= MODE_LAST_ID)
            mask[(user-MODE_FIRST_ID)/32] |= UInt32(1) << ((user-MODE_FIRST_ID)%32);
    }
    inline UInt32 NextSpawnRandom(UInt32& state)
    { state=state*1664525U+1013904223U; return state; }

    struct HuntDeployment
    {
        bool active;
        UInt32 map, radius, seed;
        HuntDeployment() : active(false), map(0), radius(150), seed(1) {}
    };
    struct ModeDeployments
    {
        HuntDeployment hunts[500];
        HuntDeployment* Find(UInt32 user)
        { return user >= MODE_FIRST_ID && user <= MODE_LAST_ID ? &hunts[user-MODE_FIRST_ID] : 0; }
        const HuntDeployment* Find(UInt32 user) const
        { return user >= MODE_FIRST_ID && user <= MODE_LAST_ID ? &hunts[user-MODE_FIRST_ID] : 0; }
        void Reset() { for (UInt32 i=0;i<500;++i) hunts[i]=HuntDeployment(); }
    };
}
