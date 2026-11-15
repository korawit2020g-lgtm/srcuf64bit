#pragma once

namespace BOTCARD
{
enum { PREMIUM_DEFAULT_MINUTES = 7 * 24 * 60 };
// A legacy non-stackable voucher can have zero uses, but is still one item.
// Its item type forces removal after redemption, regardless of Consumable.
inline bool HasUsableCount(unsigned int count,unsigned int maxPile)
{
	return count != 0 || maxPile <= 1;
}
// Item Volume is minutes. Explicit item values override the per-type fallback.
inline unsigned int Minutes(bool premium,unsigned int configured,unsigned int normalDefault)
{
	return configured ? configured : (premium ? PREMIUM_DEFAULT_MINUTES : normalDefault);
}
}
