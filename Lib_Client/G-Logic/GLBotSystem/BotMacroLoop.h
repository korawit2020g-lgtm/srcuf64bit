#pragma once

// VC7-compatible, engine-independent route policy. Combat is only at the last point.
namespace BOTMACRO
{
enum PHASE { INVALID, TRAVEL, COMBAT };
inline PHASE Tick(int count, int limit, int& index, int& waiting, float& remaining,
	float elapsed, bool arrived, float combatSeconds)
{
	if (count <= 0 || count > limit || index < 0 || index >= count) return INVALID;
	if (waiting)
	{
		if (index != count-1) return INVALID;
		if (elapsed > 0) remaining -= elapsed;
		if (remaining > 0) return COMBAT;
		waiting = 0;
		remaining = 0;
		index = 0;
		return TRAVEL;
	}
	if (!arrived) return TRAVEL;
	if (index != count-1) { ++index; return TRAVEL; }
	waiting = 1;
	remaining = combatSeconds < 1 ? 1 : (combatSeconds > 3600 ? 3600 : combatSeconds);
	return COMBAT;
}
}
