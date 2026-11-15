#pragma once
#include <float.h>

namespace BotAttackPolicy
{
inline float SelfAreaRadius( float bodyRadius, float applicationRange )
{
	return bodyRadius + applicationRange;
}
inline bool NeedsApproach( float distance, float radius, bool blocked )
{
	return !_finite(distance) || !_finite(radius) || distance > radius + 1.0f || blocked;
}
inline float StandOff( float radius ) { return radius > 2.0f ? radius - 2.0f : 0.0f; }
}
