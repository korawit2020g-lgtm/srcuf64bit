#pragma once
#include "RanLifeHunterProgression.h"

class GLChar;
struct GLSKILL;

namespace RanLife
{
    enum HunterBuildBranch
    {
        HUNTER_BUILD_COMMON = 0,
        HUNTER_BUILD_POW = 1,
        HUNTER_BUILD_DEX = 2,
        HUNTER_BUILD_SPI = 3
    };

    // Equal mixed requirements are common; a zero-stat starter inherits its
    // native skill main group's branch in the Field adapter.
    inline HunterBuildBranch HunterBuildRequirementBranch(UInt32 pow, UInt32 dex, UInt32 spi)
    {
        if (pow > dex && pow > spi) return HUNTER_BUILD_POW;
        if (dex > pow && dex > spi) return HUNTER_BUILD_DEX;
        if (spi > pow && spi > dex) return HUNTER_BUILD_SPI;
        return HUNTER_BUILD_COMMON;
    }

    inline HunterBuildBranch HunterBuildStableBranch(UInt32 user, UInt32 availableMask)
    {
        UInt32 count = 0;
        for (UInt32 branch = HUNTER_BUILD_POW; branch <= HUNTER_BUILD_SPI; ++branch)
            if (availableMask & (1U << branch)) ++count;
        if (!count) return HUNTER_BUILD_COMMON;
        UInt32 hash = user * 2654435761U;
        hash ^= hash >> 16;
        UInt32 selected = hash % count;
        for (UInt32 branch = HUNTER_BUILD_POW; branch <= HUNTER_BUILD_SPI; ++branch)
            if (availableMask & (1U << branch))
            {
                if (!selected) return (HunterBuildBranch)branch;
                --selected;
            }
        return HUNTER_BUILD_COMMON;
    }

    UInt32 ConfiguredPvPGuildLeader(const GLChar& actor,bool requireGear,bool requireOnlineMaster=true);
    inline bool IsConfiguredPvPGuildHunter(const GLChar& actor)
    { return ConfiguredPvPGuildLeader(actor,false)!=0; }
    HunterBuildBranch HunterBuildBranchFor(const GLChar& actor);
    const char* HunterBuildBranchName(const GLChar& actor);
    bool HunterSkillBranchAllowed(const GLChar& actor, const GLSKILL* skill);
    // Zero means no compatible native offensive skill in this actor's branch;
    // otherwise the value is the highest base learning level plus one.
    UInt32 HunterWeaponSupportTier(const GLChar& actor, int itemAttack);
    // Caller must explicitly opt in. Restore only a missing native starter
    // plus level stat budget; existing extra/quest points remain untouched.
    bool TryRepairHunterLevelStats(GLChar& actor);
    // Explicit opt-in permits one stat-only refund per actor generation.
    // Learned skills, level rewards and the original point budget are retained.
    bool TryAllocateHunterBuildStat(GLChar& actor, bool allowRespec);
}
