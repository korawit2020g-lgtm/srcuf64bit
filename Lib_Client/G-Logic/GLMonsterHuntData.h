#pragma once

#include <vector>
#include "GLMonsterHuntDefine.h"

struct MONSTER_HUNT_SCHED
{
	WORD wStartDay;
	WORD wStartHour;
	WORD wStartMinute;

	MONSTER_HUNT_SCHED() : wStartDay(0), wStartHour(0), wStartMinute(0) {}

	bool operator < ( const MONSTER_HUNT_SCHED& value ) const
	{
		if ( wStartDay != value.wStartDay ) return wStartDay < value.wStartDay;
		if ( wStartHour != value.wStartHour ) return wStartHour < value.wStartHour;
		return wStartMinute < value.wStartMinute;
	}
};

struct MONSTER_HUNT_SCHED_NEXT
{
	DWORD dwIndex;
	MONSTER_HUNT_SCHED sStartSched;
	WORD wBattleStartHour;
	WORD wBattleStartMinute;
	WORD wBattleEndHour;
	WORD wBattleEndMinute;

	MONSTER_HUNT_SCHED_NEXT()
		: dwIndex(MONSTER_HUNT_SCHEDULE_NONE)
		, wBattleStartHour(0), wBattleStartMinute(0)
		, wBattleEndHour(0), wBattleEndMinute(0) {}

	void CalculateEndTime( WORD wRegisterDuration, WORD wBattleDuration )
	{
		wBattleStartHour = sStartSched.wStartHour;
		wBattleStartMinute = sStartSched.wStartMinute + (wRegisterDuration / 60);
		wBattleEndHour = sStartSched.wStartHour;
		wBattleEndMinute = sStartSched.wStartMinute + ((wRegisterDuration + wBattleDuration) / 60);

		while ( wBattleStartMinute >= 60 ) { ++wBattleStartHour; wBattleStartMinute -= 60; }
		while ( wBattleStartHour >= 24 ) wBattleStartHour -= 24;
		while ( wBattleEndMinute >= 60 ) { ++wBattleEndHour; wBattleEndMinute -= 60; }
		while ( wBattleEndHour >= 24 ) wBattleEndHour -= 24;
	}
};

typedef std::vector<MONSTER_HUNT_SCHED> MONSTER_HUNT_SCHED_VEC;

struct MONSTER_HUNT_REGISTER_DATA
{
	DWORD dwCharID;
	char szCharName[MONSTER_HUNT_CHARNAME_SIZE];

	MONSTER_HUNT_REGISTER_DATA() : dwCharID(MONSTER_HUNT_PLAYER_NULL)
	{
		memset( szCharName, 0, sizeof(szCharName) );
	}
};

