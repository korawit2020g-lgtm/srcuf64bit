#pragma once
#include "RanLifeMode.h"
#include "RanLifeGMControlPolicy.h"

namespace RanLife
{
    inline bool HunterProgressionIdentity(bool persistent, UInt32 user, UInt32 character)
    { return persistent && user >= 20050 && user <= 20499 && user == character; }

    inline bool HunterLevelUpAllowed(bool configuredPvPGuild, UInt32 current)
    { (void)configuredPvPGuild; return current < UInt32(RanLifeGm::EVENT_MAX_LEVEL); }

    // All persistent hunters target 150; invalid values remain invalid.
    inline UInt32 HunterNormalizeConfiguredTarget(UInt32 configured)
    { return configured && configured <= RanLifeGm::EVENT_MAX_LEVEL ? UInt32(RanLifeGm::EVENT_MAX_LEVEL) : configured; }

    inline UInt32 HunterTargetLevel(UInt32 configured, UInt32 classMaximum)
    {
        if (!configured || configured > RanLifeGm::EVENT_MAX_LEVEL || !classMaximum) return 0;
        return configured < classMaximum ? configured : classMaximum;
    }

    inline bool HunterLevelCardAllowed(UInt32 current, UInt32 target,
        UInt32 cardTarget, UInt32 classMaximum)
    {
        const UInt32 actual = !cardTarget || cardTarget > classMaximum ? classMaximum : cardTarget;
        return actual > current && actual <= target;
    }
}
