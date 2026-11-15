#include <assert.h>
#include <stdio.h>
#include "../Lib_Client/G-Logic/GLBotSystem/BotMacroLoop.h"
#include "../Lib_Client/G-Logic/GLBotSystem/BotPremiumClock.h"
#include "../Lib_Client/G-Logic/GLBotSystem/BotCardPolicy.h"

int main()
{
	assert(BOTCARD::HasUsableCount(1,1));
	assert(BOTCARD::HasUsableCount(0,1));
	assert(BOTCARD::HasUsableCount(0,0));
	assert(!BOTCARD::HasUsableCount(0,99));
	assert(BOTCARD::HasUsableCount(2,99));
	assert(BOTCARD::Minutes(false,0,720)==720);
	assert(BOTCARD::Minutes(true,0,720)==10080);
	assert(BOTCARD::Minutes(false,720,720)*60==43200);
	assert(BOTCARD::Minutes(true,10080,720)*60==604800);
	assert(BOTCARD::Minutes(true,1440,720)==1440);
	assert(BOTCARD::Minutes(false,480,720)==480);
	// Premium counts down even if automation is disabled; clock wrap is safe.
	assert(BOTPREMIUM::Remaining(60,1000,31000)==30);
	assert(BOTPREMIUM::Remaining(60,1000,61000)==0);
	assert(BOTPREMIUM::Remaining(60,1000,99000)==0);
	assert(BOTPREMIUM::Remaining(60,0xffffff00UL,744)==59);
	// Normal/free/paid bot time cannot unlock premium, and vice versa.
	assert(!BOTPREMIUM::Allowed(true,28800,0));
	assert(BOTPREMIUM::Allowed(true,0,1));
	assert(!BOTPREMIUM::Allowed(false,0,86400));
	assert(BOTPREMIUM::Allowed(false,1,0));
	int index=0,waiting=0;
	float remaining=0;
	// Walk through the first four points, with no pause or combat at any of them.
	for(int point=0;point<4;++point)
	{
		assert(BOTMACRO::Tick(5,5,index,waiting,remaining,1,true,60)==BOTMACRO::TRAVEL);
		assert(index==point+1 && !waiting && remaining==0);
	}
	assert(BOTMACRO::Tick(5,5,index,waiting,remaining,1,false,60)==BOTMACRO::TRAVEL);
	assert(index==4 && !waiting);
	assert(BOTMACRO::Tick(5,5,index,waiting,remaining,1,true,60)==BOTMACRO::COMBAT);
	assert(index==4 && waiting && remaining==60);
	assert(BOTMACRO::Tick(5,5,index,waiting,remaining,59,false,60)==BOTMACRO::COMBAT);
	assert(remaining==1);
	assert(BOTMACRO::Tick(5,5,index,waiting,remaining,1,false,60)==BOTMACRO::TRAVEL);
	assert(index==0 && !waiting && remaining==0);
	// A single recorded point also loops; a new cycle gets the full duration.
	assert(BOTMACRO::Tick(1,5,index,waiting,remaining,1,true,10)==BOTMACRO::COMBAT);
	assert(remaining==10);
	assert(BOTMACRO::Tick(1,5,index,waiting,remaining,20,false,10)==BOTMACRO::TRAVEL);
	assert(BOTMACRO::Tick(1,5,index,waiting,remaining,1,true,10)==BOTMACRO::COMBAT);
	assert(remaining==10);
	// Reject zero/six points and corrupt indices/waiting state without array access.
	assert(BOTMACRO::Tick(0,5,index,waiting,remaining,1,true,10)==BOTMACRO::INVALID);
	assert(BOTMACRO::Tick(6,5,index,waiting,remaining,1,true,10)==BOTMACRO::INVALID);
	index=5;
	assert(BOTMACRO::Tick(5,5,index,waiting,remaining,1,true,10)==BOTMACRO::INVALID);
	index=0; waiting=1;
	assert(BOTMACRO::Tick(5,5,index,waiting,remaining,1,true,10)==BOTMACRO::INVALID);
	index=0; waiting=0;
	assert(BOTMACRO::Tick(1,5,index,waiting,remaining,1,true,0)==BOTMACRO::COMBAT);
	assert(remaining==1);
	waiting=0;
	assert(BOTMACRO::Tick(1,5,index,waiting,remaining,1,true,9999)==BOTMACRO::COMBAT);
	assert(remaining==3600);
	puts("Bot premium macro policy: all assertions passed.");
	return 0;
}
