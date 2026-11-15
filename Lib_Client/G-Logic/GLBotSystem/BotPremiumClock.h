#pragma once

namespace BOTPREMIUM
{
// Windows DWORD arithmetic intentionally supports a GetTickCount wrap.
inline unsigned long Remaining(unsigned long seconds,unsigned long syncedTick,unsigned long nowTick)
{
	const unsigned long elapsed=(nowTick-syncedTick)/1000;
	return elapsed<seconds ? seconds-elapsed : 0;
}
inline bool Allowed(bool premium,unsigned long normalSeconds,unsigned long premiumSeconds)
{
	return premium ? premiumSeconds>0 : normalSeconds>0;
}
}
