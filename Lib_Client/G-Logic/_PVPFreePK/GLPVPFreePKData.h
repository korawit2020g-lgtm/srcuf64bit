/////////////////////////////////////////////////////////////////////////////
//	FileName	: GLPVPFreePKData.h
//	Project		: Lib -- RanClient
//	Coder		: LG-7

#pragma once

#include "GLPVPFreePKDefine.h"

struct FREE_PK_SCHED
{
	WORD	wStartDay;
	WORD	wStartHour;
	WORD	wStartMinute;

	FREE_PK_SCHED()
		: wStartDay(0)
		, wStartHour(0)
		, wStartMinute(0)
	{
	}

	BOOL operator < (const FREE_PK_SCHED& sData)
	{
		if (wStartDay < sData.wStartDay)			return TRUE;
		else if (wStartDay == sData.wStartDay &&
			wStartHour < sData.wStartHour)			return TRUE;
		else if (wStartDay == sData.wStartDay &&
			wStartHour == sData.wStartHour &&
			wStartMinute < sData.wStartMinute)		return TRUE;

		return  FALSE;
	}
};
typedef std::vector<FREE_PK_SCHED>	FREE_PK_SCHED_VEC;

struct FREE_PK_SCHED_NEXT
{
	DWORD			dwIndex;
	FREE_PK_SCHED	sStartSched;

	WORD			wPrevStartHour;
	WORD			wPrevStartMinute;
	WORD			wPrevEndHour;
	WORD			wPrevEndMinute;

	WORD			wBattleStartHour;
	WORD			wBattleStartMinute;
	WORD			wBattleEndHour;
	WORD			wBattleEndMinute;

	FREE_PK_SCHED_NEXT()
		: dwIndex(UINT_MAX)
		, wPrevStartHour(0)
		, wPrevStartMinute(0)
		, wPrevEndHour(0)
		, wPrevEndMinute(0)
		, wBattleStartHour(0)
		, wBattleStartMinute(0)
		, wBattleEndHour(0)
		, wBattleEndMinute(0)
	{
	};

	void CalculateEndTime(WORD wRegisterDuration, WORD wBattleDuration, WORD wRewardDuration)
	{
		wPrevStartHour = wBattleStartHour;
		wPrevStartMinute = wBattleStartMinute;
		wPrevEndHour = wBattleEndHour;
		wPrevEndMinute = wBattleEndMinute;

		wBattleStartHour = sStartSched.wStartHour;
		wBattleStartMinute = sStartSched.wStartMinute;
		wBattleEndHour = sStartSched.wStartHour;
		wBattleEndMinute = sStartSched.wStartMinute;

		WORD wtobattleinterval = wRegisterDuration / 60;
		WORD woverallinterval = (wRegisterDuration + wBattleDuration + wRewardDuration) / 60;

		wBattleStartMinute += wtobattleinterval;
		wBattleEndMinute += woverallinterval;

		while (wBattleStartMinute >= 60)
		{
			wBattleStartHour += 1;
			wBattleStartMinute -= 60;
		}

		while (wBattleStartHour >= 24)
		{
			wBattleStartHour -= 24;
		}

		while (wBattleEndMinute >= 60)
		{
			wBattleEndHour += 1;
			wBattleEndMinute -= 60;
		}

		while (wBattleEndHour >= 24)
		{
			wBattleEndHour -= 24;
		}
	}
};

struct SFREE_PK_RANKING
{
	int		nIndex;
	DWORD	dwCharID;
	WORD	wKill;
	WORD	wDead;
	char	szChaName[CHAR_SZNAME];

	SFREE_PK_RANKING()
		: nIndex(-1)
		, dwCharID(GAEAID_NULL)
		, wKill(0)
		, wDead(0)
	{
		SecureZeroMemory(szChaName, sizeof(char) * CHAR_SZNAME);
	}
};

typedef std::map<DWORD, SFREE_PK_RANKING>	MAP_FREE_PK_RANKING;
typedef MAP_FREE_PK_RANKING::iterator		MAP_FREE_PK_RANKING_ITER;

typedef std::vector<SFREE_PK_RANKING>		VEC_FREE_PK_RANKING;
typedef VEC_FREE_PK_RANKING::iterator		VEC_FREE_PK_RANKING_ITER;