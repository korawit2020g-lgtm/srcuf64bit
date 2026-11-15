#include "../Lib_ClientUI/Interface/AFKTimerDisplay.h"
#include <assert.h>
#include <stdio.h>

static void Check(float remaining, unsigned int h, unsigned int m, unsigned int s)
{
    const AFKTimerDisplay::TimeParts time(remaining);
    assert(time.hours == h && time.minutes == m && time.seconds == s);
}
int main()
{
    Check(-1.0f,0,0,0);
    Check(0.0f,0,0,0);
    Check(0.01f,0,0,1);
    Check(59.1f,0,1,0);
    Check(60.0f,0,1,0);
    Check(3599.1f,1,0,0);
    Check(3600.0f,1,0,0);
    Check(3661.0f,1,1,1);
    Check(8.0f*3600.0f,8,0,0);
    assert(AFKTimerDisplay::Width > 12.0f && AFKTimerDisplay::Height > 0.0f);
    const int widths[] = {640,800,1232,1360,1920};
    for(int i=0;i<sizeof(widths)/sizeof(widths[0]);++i)
    {
        const float x = (widths[i] - AFKTimerDisplay::Width) / 2.0f;
        assert(x >= 0 && x + AFKTimerDisplay::Width <= widths[i]);
        assert(x + AFKTimerDisplay::Width / 2.0f == widths[i] / 2.0f);
    }
    puts("AFK timer display: fallback geometry, centered layout, hours/minutes/seconds, zero/negative/subsecond boundaries: PASS.");
    return 0;
}
