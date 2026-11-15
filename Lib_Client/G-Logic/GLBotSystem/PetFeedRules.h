#pragma once
namespace PetFeedRules
{
    // Native fullness is 1000 at 100%. Preserve the online F5 threshold.
    inline bool ShouldFeed(int fullness) { return fullness>=0 && fullness<=10; }
}
