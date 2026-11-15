#pragma once
#include <math.h>

// Presentation only. The server remains authoritative for AFK time/rewards.
namespace AFKTimerDisplay
{
    const float Width = 220.0f;
    const float Height = 30.0f;
    const float Top = 50.0f;

    struct TimeParts
    {
        unsigned int hours, minutes, seconds;
        TimeParts(float remaining)
        {
            // Round upward to keep the last partial second visible; zero stays readable.
            const unsigned int total = remaining > 0.0f ? (unsigned int)ceil(remaining) : 0;
            hours = total / 3600;
            minutes = (total % 3600) / 60;
            seconds = total % 60;
        }
    };
}
