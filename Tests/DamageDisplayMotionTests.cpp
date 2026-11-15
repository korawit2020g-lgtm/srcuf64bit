#include "../Lib_ClientUI/Interface/DamageDisplayMotion.h"
#include <assert.h>
#include <stdio.h>

int main()
{
    using namespace DamageDisplayMotion;
    assert(DisplayScale == 0.50f && SpecialTextScale == 0.65f);
    assert(DisplayAlpha(0.0f)==255 && DisplayAlpha(0.35f)==255);
    assert(DisplayAlpha(Lifetime-0.001f)==255 && DisplayAlpha(Lifetime)==0);
    assert(!IsAlive(Lifetime+10.0f));
    assert(ImpactAmplitude(5000,false) == 0.0f);
    assert(ImpactAmplitude(0,true) == 0.0f);
    assert(ImpactAmplitude(-1,true) == 0.0f);
    assert(ImpactAmplitude(2147483647,true) == 18.0f);
    assert(ImpactAmplitude(4000,true) > ImpactAmplitude(1000,true));
    const float amplitude = ImpactAmplitude(4000,true);
    assert(ImpactOffset(0.04f,amplitude).y > amplitude * 0.5f); // punch DOWN
    assert(ImpactOffset(0.17f,amplitude).y < 0.0f); // rebound UP
    assert(ImpactOffset(ImpactDuration,amplitude).x == 0.0f);
    assert(ImpactOffset(ImpactDuration,amplitude).y == 0.0f);
    bool left = false, right = false;
    for (int tick = 0; tick < 100; ++tick)
    {
        Offset p = ImpactOffset(tick * 0.004f,amplitude);
        assert(fabs(p.x) <= amplitude && fabs(p.y) <= amplitude * 1.65f);
        left = left || p.x < -0.1f;
        right = right || p.x > 0.1f;
    }
    assert(left && right);
    const int rates[] = {20,30,60,120,144,240};
    const float active = Lifetime - MovingDelay;
    const float expected = Velocity * active + 0.5f * Acceleration * active * active;
    for (int i = 0; i < sizeof(rates)/sizeof(rates[0]); ++i)
    {
        const int fps = rates[i];
        float velocity = Velocity, distance = 0.0f;
        float previousX = 0.0f, previousY = 0.0f, positionX = 600.0f, positionY = 340.0f;
        for (int frame = 1; frame <= fps; ++frame)
        {
            const float elapsed = float(frame) / fps;
            const float rise = RiseStep(elapsed,1.0f/fps,MovingDelay,Acceleration,velocity);
            distance += rise;
            const Offset delta = ImpactStep(elapsed,amplitude,previousX,previousY);
            positionX += delta.x;
            positionY += delta.y - rise;
            const Offset offset = ImpactOffset(elapsed,amplitude);
            assert(fabs(positionX - 600.0f - offset.x) < 0.003f);
            assert(fabs(positionY - (340.0f-distance) - offset.y) < 0.003f);
        }
        assert(fabs(distance - expected) < 0.003f);
        assert(fabs(positionX - 600.0f) < 0.003f);
        // Special hits impact in place, rather than following normal upward rise.
        velocity=Velocity;
        assert(RiseStep(0.4f,1.0f/fps,Lifetime,Acceleration,velocity)==0.0f);
        // Recycled normal/MISS labels have no inherited shake.
        previousX = previousY = 0.0f;
        Offset normal = ImpactStep(0.04f,0.0f,previousX,previousY);
        assert(normal.x == 0.0f && normal.y == 0.0f);
    }
    float velocity = Velocity;
    assert(RiseStep(0.01f,0.01f,MovingDelay,Acceleration,velocity) > 0.0f);
    assert(RiseStep(0.4f,-0.1f,MovingDelay,Acceleration,velocity) == 0.0f);
    velocity = Velocity;
    assert(fabs(RiseStep(1.0f,1.0f,MovingDelay,Acceleration,velocity) - expected) < 0.003f);
    const float screens[][2] = {{640,480},{1232,852},{1360,768},{1920,1080}};
    for (int screen = 0; screen < 4; ++screen)
    {
        const float w = screens[screen][0], h = screens[screen][1];
        for (int corner = 0; corner < 4; ++corner)
        {
            Rect r = PlaceAnchored(corner % 2 ? w : 0,corner / 2 ? h : 0,288,47,w,h);
            assert(r.x >= 0 && r.y >= 0 && r.x+r.width <= w && r.y+r.height <= h);
        }
        for (int hit = 0; hit < 100; ++hit)
        {
            Rect r = PlaceAnchored(w*0.5f,h*0.65f,200,47,w,h);
            assert(r.x+r.width*0.5f == w*0.5f);
        }
    }
    puts("Combat motion: normal 50%, special 65%, opaque lifetime, immediate straight rise, stronger downward impact/shake, no drift and anchored placement passed.");
    return 0;
}
