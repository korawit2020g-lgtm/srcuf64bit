#pragma once

namespace PETSLOTS
{
	enum UNLOCK { UNLOCK_NONE = 0, UNLOCK_B = 1, UNLOCK_C = 2 };
	inline UNLOCK NextUnlock(bool hasB, bool hasC)
	{
		if (!hasB) return UNLOCK_B;
		if (!hasC) return UNLOCK_C;
		return UNLOCK_NONE;
	}
}
