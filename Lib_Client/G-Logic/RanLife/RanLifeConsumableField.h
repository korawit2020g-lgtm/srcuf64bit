#pragma once
class GLChar;
namespace RanLife
{
    // One bounded native inventory batch per configured server potion interval.
    // Called by the exact persistent hunter's actor frame, independent of
    // the slower population maintenance queue and human UI feature flags.
    bool TryHunterF6Potion(GLChar& actor,unsigned long hpSet,unsigned long mpSet,unsigned long spSet,
        bool requirePlayerFeature=false);
    bool TryHunterF5BuffItem(GLChar& actor,unsigned long now);
}
