#include <assert.h>
#include <stdio.h>
#include "../Lib_Client/G-Logic/ItemUsePolicy.h"

int main()
{
	// Reusable buff cards remain until their existing item lifetime expires.
	assert(!ITEMUSE::ConsumesOne(false,false,false));
	assert(ITEMUSE::ConsumesOne(true,false,false));
	assert(ITEMUSE::ConsumesOne(false,true,false));
	// Boxes and both bot vouchers cannot grant rewards without consumption.
	assert(ITEMUSE::ConsumesOne(false,false,true));
	assert(ITEMUSE::ConsumesOne(true,false,true));
	assert(ITEMUSE::RemainingAfterUse(0)==0);
	assert(ITEMUSE::RemainingAfterUse(1)==0);
	assert(ITEMUSE::RemainingAfterUse(2)==1);
	assert(ITEMUSE::RemainingAfterUse(65535)==65534);
	puts("Item use policy: all assertions passed.");
	return 0;
}
