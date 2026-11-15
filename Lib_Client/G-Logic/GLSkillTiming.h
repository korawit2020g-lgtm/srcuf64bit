#pragma once
#include <float.h>

// Item attack speed is a fractional rate, not an amount of time per frame.
// Use the same clock for local/remote skill animation and authoritative hits.
namespace GLSkillTiming
{
    inline float Advance(float elapsed, float speed, float itemSpeed)
    {
        if (!_finite(elapsed) || !_finite(speed) || !_finite(itemSpeed) || elapsed <= 0.0f)
            return 0.0f;
        const float rate = speed + itemSpeed;
        return rate > 0.0f && _finite(rate) ? elapsed * rate : 0.0f;
    }
}
