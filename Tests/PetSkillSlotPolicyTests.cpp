#include <assert.h>
#include <stdio.h>
#include "../Lib_Client/G-Logic/PetSkillSlotPolicy.h"

int main()
{
	using namespace PETSLOTS;
	assert(NextUnlock(false, false) == UNLOCK_B);
	assert(NextUnlock(true, false) == UNLOCK_C);
	assert(NextUnlock(true, true) == UNLOCK_NONE);
	assert(NextUnlock(false, true) == UNLOCK_B);
	bool b = false, c = false;
	int consumed = 0;
	for (int attempt = 0; attempt < 5; ++attempt)
	{
		UNLOCK next = NextUnlock(b, c);
		if (next == UNLOCK_NONE) continue;
		++consumed;
		if (next == UNLOCK_B) b = true;
		else c = true;
	}
	assert(b && c && consumed == 2);
	assert(NextUnlock(true, false) == UNLOCK_C); // Existing B pets are preserved.
	puts("Pet skill slots: first B, second C, full slots consume no card: PASS");
	return 0;
}
