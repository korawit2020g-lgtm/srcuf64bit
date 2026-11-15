#pragma once

// VC7-compatible presentation only: one opaque image slides up, then holds.
namespace PKComboMotion
{
    const float Lifetime = 3.4f;
    const float SlideDuration = 0.35f;
    const float SlideDistance = 40.0f;

    inline bool IsAlive(float elapsed) { return elapsed >= 0.0f && elapsed < Lifetime; }
    inline unsigned int Alpha(float elapsed) { return IsAlive(elapsed) ? 255 : 0; }
    inline float SlideOffset(float elapsed)
    {
        if (elapsed <= 0.0f) return SlideDistance;
        if (elapsed >= SlideDuration) return 0.0f;
        const float remaining = 1.0f - elapsed / SlideDuration;
        return SlideDistance * remaining * remaining; // ease-out; positive Y starts below.
    }
}
