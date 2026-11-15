#pragma once

namespace ITEMUSE
{
// Reusable/time-limited buff cards follow the original Consumable setting.
// Reward boxes and bot-time vouchers are one-use even in legacy item files.
inline bool ConsumesOne(bool consumable, bool questItem, bool redeemable)
{
	return consumable || questItem || redeemable;
}

inline unsigned short RemainingAfterUse(unsigned short count)
{
	// Legacy single items may carry zero uses. Remove them, never underflow.
	return count ? (unsigned short)(count - 1) : 0;
}
}
