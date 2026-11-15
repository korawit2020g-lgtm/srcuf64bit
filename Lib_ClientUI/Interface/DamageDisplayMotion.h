#pragma once

#include <math.h>

// VC7-compatible presentation policy. No combat values or camera movement.
namespace DamageDisplayMotion
{
    const float DisplayScale = 0.50f;
    const float SpecialTextScale = 0.65f;
    const float Lifetime = 0.70f;
    const float MovingDelay = 0.0f;
    const float Velocity = 90.0f;
    const float Acceleration = 0.0f;
    const float ImpactDuration = 0.42f;

    inline bool IsAlive(float elapsed) { return elapsed >= 0.0f && elapsed < Lifetime; }
    inline unsigned int DisplayAlpha(float elapsed) { return IsAlive(elapsed) ? 255 : 0; }

    struct Offset
    {
        float x, y;
        Offset(float px = 0.0f, float py = 0.0f) : x(px), y(py) {}
    };

    inline float ImpactAmplitude(int damage, bool specialHit)
    {
        if (!specialHit || damage <= 0) return 0.0f;
        return 10.0f + 8.0f * (damage < 10000 ? float(damage) / 10000.0f : 1.0f);
    }

    inline Offset ImpactOffset(float elapsed, float amplitude)
    {
        if (amplitude <= 0.0f || elapsed <= 0.0f || elapsed >= ImpactDuration)
            return Offset();
        // Positive Y is DOWN: punch downward, rebound, then damped settling.
        float punch;
        if (elapsed < 0.06f) punch = elapsed / 0.06f;
        else if (elapsed < 0.14f) punch = 1.0f - 1.25f * (elapsed - 0.06f) / 0.08f;
        else punch = -0.25f * (1.0f - (elapsed - 0.14f) / (ImpactDuration - 0.14f));
        // Shake starts AFTER the downward impact; larger, longer, two-axis shake.
        const float shakeTime = elapsed > 0.06f ? elapsed - 0.06f : 0.0f;
        const float envelope = shakeTime > 0.0f ? (ImpactDuration - elapsed) / (ImpactDuration - 0.06f) : 0.0f;
        const float phase = 6.283185307f * shakeTime;
        return Offset(amplitude * 0.85f * envelope * float(sin(phase * 10.0f)),
            amplitude * (punch + 0.65f * envelope * float(sin(phase * 13.0f))));
    }

    inline Offset ImpactStep(float elapsed, float amplitude, float& previousX, float& previousY)
    {
        const Offset current = ImpactOffset(elapsed, amplitude);
        const Offset delta(current.x - previousX, current.y - previousY);
        previousX = current.x;
        previousY = current.y;
        return delta;
    }

    inline float RiseStep(float totalTime, float deltaTime, float delay,
        float acceleration, float& velocity)
    {
        if (deltaTime <= 0.0f) return 0.0f;
        const float end = totalTime < Lifetime ? totalTime : Lifetime;
        const float previous = totalTime - deltaTime;
        const float begin = previous > delay ? previous : delay;
        const float activeTime = end > begin ? end - begin : 0.0f;
        const float distance = velocity * activeTime + 0.5f * acceleration * activeTime * activeTime;
        velocity += acceleration * activeTime;
        return distance;
    }

    struct Rect
    {
        float x, y, width, height;
        Rect(float px, float py, float w, float h) : x(px), y(py), width(w), height(h) {}
    };
    inline float Clamp(float value, float maximum)
    {
        if (maximum < 0.0f) maximum = 0.0f;
        return value < 0.0f ? 0.0f : (value > maximum ? maximum : value);
    }
    inline Rect PlaceAnchored(float x, float y, float w, float h, float screenW, float screenH)
    {
        return Rect(Clamp(x - w * 0.5f, screenW - w), Clamp(y - h - 8.0f, screenH - h), w, h);
    }
}
