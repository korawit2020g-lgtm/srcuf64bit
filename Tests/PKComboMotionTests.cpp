#include "../Lib_ClientUI/Interface/PKComboMotion.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>

int main()
{
    using namespace PKComboMotion;
    assert(Alpha(0.0f) == 255 && Alpha(SlideDuration * 0.5f) == 255);
    assert(Alpha(Lifetime - 0.001f) == 255 && Alpha(Lifetime) == 0);
    assert(!IsAlive(-0.1f) && !IsAlive(Lifetime + 10.0f));
    assert(SlideOffset(0.0f) == 40.0f && SlideOffset(-1.0f) == 40.0f);
    assert(SlideOffset(SlideDuration) == 0.0f && SlideOffset(Lifetime) == 0.0f);
    assert(fabs(SlideOffset(SlideDuration * 0.5f) - 10.0f) < 0.001f);
    const int rates[] = {20,30,60,120,144,240};
    for (int i = 0; i < sizeof(rates)/sizeof(rates[0]); ++i)
    {
        float previous = SlideOffset(0.0f);
        for (int frame = 1; frame <= rates[i] * 4; ++frame)
        {
            const float elapsed = float(frame) / rates[i];
            const float offset = SlideOffset(elapsed);
            assert(offset >= 0.0f && offset <= previous);
            assert(offset <= SlideDistance);
            assert(!IsAlive(elapsed) || Alpha(elapsed) == 255);
            if (elapsed >= SlideDuration) assert(offset == 0.0f);
            previous = offset;
        }
    }
    // Restart always begins below the anchor, with full opacity and no inherited drift.
    assert(SlideOffset(0.0f) == SlideDistance && Alpha(0.0f) == 255);
    puts("PK combo motion: opaque lifetime, upward ease-out, stable hold, FPS-independent placement and restart: PASS.");
    return 0;
}
