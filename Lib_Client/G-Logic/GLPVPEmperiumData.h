/*!
 * \file GLPVPEmperiumData.h
 *
 * \author CNDev
 * \date August 2023
 *
 * 
 */

#pragma once

#include <map>
#include <set>

#include "../Lib_Engine/G-Logic/GLDefine.h"

#include "./GLCharDefine.h"
#include "./GLPVPEmperiumDefine.h"

struct EMPERIUM_SCHED
{  
	WORD	wStartDay;		//schedule day
	WORD	wStartHour;		//schedule hour (24 hour format)
	WORD	wStartMinute;	//schedule minute

	BOOL	bCombatRecord;
	BOOL	bEventRecord;

	EMPERIUM_SCHED()
		: wStartDay(0)
		, wStartHour(0)
		, wStartMinute(0)
		, bCombatRecord(FALSE)
		, bEventRecord(FALSE)
	{
	}

	bool operator < ( const EMPERIUM_SCHED& sData )
	{			
		if ( wStartDay < sData.wStartDay ) 
			return true;

		else if ( wStartDay == sData.wStartDay && 
			wStartHour < sData.wStartHour ) 
			return true;
		
		else if ( wStartDay == sData.wStartDay && 
			wStartHour == sData.wStartHour &&
			wStartMinute < sData.wStartMinute ) 
			return true;

		return  false;
	}
};

struct EMPERIUM_SCHED_NEXT
{
	DWORD	dwIndex;
	EMPERIUM_SCHED	sStartSched;
	
	WORD		wPrevStartHour;
	WORD		wPrevStartMinute;
	WORD		wPrevEndHour;
	WORD		wPrevEndMinute;

	WORD		wBattleStartHour;
	WORD		wBattleStartMinute;
	WORD		wBattleEndHour;
	WORD		wBattleEndMinute;
	
	EMPERIUM_SCHED_NEXT()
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

	void CalculateEndTime( WORD wRegisterDuration, WORD wBattleDuration, WORD wRewardDuration )
	{
		wPrevStartHour = wBattleStartHour;
		wPrevStartMinute = wBattleStartMinute;
		wPrevEndHour = wBattleEndHour;
		wPrevEndMinute = wBattleEndMinute;

		wBattleStartHour = sStartSched.wStartHour;
		wBattleStartMinute = sStartSched.wStartMinute;
		wBattleEndHour = sStartSched.wStartHour;
		wBattleEndMinute = sStartSched.wStartMinute;

		WORD wtobattleinterval = wRegisterDuration/60;
		WORD woverallinterval = ( wRegisterDuration + wBattleDuration + wRewardDuration )/60;

		wBattleStartMinute += wtobattleinterval; 
		wBattleEndMinute += woverallinterval;

		while ( wBattleStartMinute >= 60 )
		{
			wBattleStartHour += 1;
			wBattleStartMinute -= 60;
		}

		while ( wBattleStartHour >= 24 )
		{
			wBattleStartHour -= 24;
		}

		while ( wBattleEndMinute >= 60 )
		{
			wBattleEndHour += 1;
			wBattleEndMinute -= 60;
		}

		while ( wBattleEndHour >= 24 )
		{
			wBattleEndHour -= 24;
		}
	}
};

struct EMPERIUM_REGISTER_DATA
{  
	DWORD	dwInfoCharID;
	char	szInfoCharName[EMPERIUM_CHARNAME_STRING_SIZE];
	WORD	wInfoSchool;
	WORD	wInfoClass;
	DWORD	dwInfoGuiID;
	DWORD	dwInfoGuiIDMark;
	char	szInfoGuiIDName[EMPERIUM_CLUBNAME_STRING_SIZE];	/*ufdev 11-07-69*/ // was std::string (POD-safe for network transport)
	BOOL	bLateJoin;

	EMPERIUM_REGISTER_DATA()
		: dwInfoCharID(EMPERIUM_PLAYER_NULL)
		, wInfoSchool(0)
		, wInfoClass(0)
		, dwInfoGuiID(CLUB_NULL)
		, dwInfoGuiIDMark(0)
		, bLateJoin(FALSE)
	{
		memset( szInfoCharName, 0, sizeof(char) * (EMPERIUM_CHARNAME_STRING_SIZE) );
		memset( szInfoGuiIDName, 0, sizeof(char) * (EMPERIUM_CLUBNAME_STRING_SIZE) );	/*ufdev 11-07-69*/
	}

	EMPERIUM_REGISTER_DATA ( const EMPERIUM_REGISTER_DATA &value )
	{
		operator=(value);
	}

	EMPERIUM_REGISTER_DATA& operator = ( const EMPERIUM_REGISTER_DATA& rvalue )
	{
		dwInfoCharID		= rvalue.dwInfoCharID;
		wInfoSchool			= rvalue.wInfoSchool;
		wInfoClass			= rvalue.wInfoClass;
		dwInfoGuiID			= rvalue.dwInfoGuiID;
		dwInfoGuiIDMark		= rvalue.dwInfoGuiIDMark;
		bLateJoin			= rvalue.bLateJoin;	/*ufdev 11-07-69*/ // ensure bLateJoin is copied

		StringCchCopy( szInfoCharName, EMPERIUM_CHARNAME_STRING_SIZE, rvalue.szInfoCharName );
		StringCchCopy( szInfoGuiIDName, EMPERIUM_CLUBNAME_STRING_SIZE, rvalue.szInfoGuiIDName );	/*ufdev 11-07-69*/ // was strInfoGuiIDName = rvalue.strInfoGuiIDName

		return *this;
	}
};

struct EMPERIUM_REGISTER_DATA_QUEUE
{ 
	EMPERIUM_REGISTER_DATA sPlayerData;
	WORD	wQueueNum;

	EMPERIUM_REGISTER_DATA_QUEUE()
		: sPlayerData()
		, wQueueNum(0)
	{
	}
};

struct EMPERIUM_PLAYER_DATA
{  
	//info
	DWORD	dwInfoCharID;
	char	szInfoCharName[EMPERIUM_CHARNAME_STRING_SIZE];
	WORD	wInfoSchool;

	DWORD	dwInfoGuiID;
	DWORD	dwInfoGuiIDMark;
	char	szInfoGuiIDName[EMPERIUM_CLUBNAME_STRING_SIZE];	/*ufdev 11-07-69*/ // was std::string (POD-safe for network transport)

	WORD	wInfoClass;

	//rank
	WORD	wRankAll;
	WORD	wRankSchool;

	//score
	WORD	wScoreKill;
	WORD	wScoreDeath;
	DWORD	dwScoreDamage;
	DWORD	dwScoreHeal;
	WORD	wScoreResu;
	DWORD	dwScoreTotal;
	WORD	wRewardPoint;

	BOOL	bLateJoin;

	EMPERIUM_PLAYER_DATA()
		: dwInfoCharID(EMPERIUM_PLAYER_NULL)
		, wInfoSchool(0)
		, dwInfoGuiID(CLUB_NULL)
		, dwInfoGuiIDMark(0)
		, wInfoClass(0)

		, wRankAll(0)
		, wRankSchool(0)

		, wScoreKill(0)
		, wScoreDeath(0)
		, dwScoreDamage(0)
		, dwScoreHeal(0)
		, wScoreResu(0)
		, dwScoreTotal(0)
		, wRewardPoint(0)

		, bLateJoin(FALSE)
	{
		memset( szInfoCharName, 0, sizeof(char) * (EMPERIUM_CHARNAME_STRING_SIZE) );
		memset( szInfoGuiIDName, 0, sizeof(char) * (EMPERIUM_CLUBNAME_STRING_SIZE) );	/*ufdev 11-07-69*/
	}

	bool operator < ( const EMPERIUM_PLAYER_DATA& sData )
	{			
		if ( dwScoreTotal > sData.dwScoreTotal )
			return true;
		else if ( dwScoreTotal == sData.dwScoreTotal && wScoreDeath < sData.wScoreDeath )	
			return true;

		return  false;
	}

	EMPERIUM_PLAYER_DATA ( const EMPERIUM_PLAYER_DATA &value )
	{
		operator=(value);
	}

	EMPERIUM_PLAYER_DATA& operator = ( const EMPERIUM_PLAYER_DATA& rvalue )
	{
		dwInfoCharID	= rvalue.dwInfoCharID;
		wInfoSchool		= rvalue.wInfoSchool;
		wInfoClass		= rvalue.wInfoClass;

		dwInfoGuiID			= rvalue.dwInfoGuiID;
		dwInfoGuiIDMark		= rvalue.dwInfoGuiIDMark;

		wRankAll		= rvalue.wRankAll;
		wRankSchool		= rvalue.wRankSchool;

		wScoreKill		= rvalue.wScoreKill;
		wScoreDeath		= rvalue.wScoreDeath;
		dwScoreDamage	= rvalue.dwScoreDamage;
		dwScoreHeal		= rvalue.dwScoreHeal;
		wScoreResu		= rvalue.wScoreResu;
		dwScoreTotal	= rvalue.dwScoreTotal;
		wRewardPoint	= rvalue.wRewardPoint;
		
		StringCchCopy( szInfoCharName, EMPERIUM_CHARNAME_STRING_SIZE, rvalue.szInfoCharName );
		StringCchCopy( szInfoGuiIDName, EMPERIUM_CLUBNAME_STRING_SIZE, rvalue.szInfoGuiIDName );	/*ufdev 11-07-69*/ // was strInfoGuiIDName = rvalue.strInfoGuiIDName

		bLateJoin	= rvalue.bLateJoin;

		return *this;
	}
};

struct EMPERIUM_CRYSTAL_DATA
{ 
	SNATIVEID	sidCrow;
	DWORD		dwGuiID;
	DWORD		dwGuiIDMarkVer;
	std::string	strGuiIDName;

	EMPERIUM_CRYSTAL_DATA()
		: sidCrow( NATIVEID_NULL().dwID)
		, dwGuiID(CLUB_NULL)
		, dwGuiIDMarkVer(0)
		, strGuiIDName("")
	{
	}
};

struct EMPERIUM_SCORE_DATA
{ 
	WORD	wSchool;
	WORD	wCapture;
	WORD	wKills;
	WORD	wDeaths;

	EMPERIUM_SCORE_DATA()
		: wSchool(EMPERIUM_SCHOOL_SIZE)
		, wCapture(0)
		, wKills(0)
		, wDeaths(0)
	{
	}

	bool operator < ( const EMPERIUM_SCORE_DATA& sData )
	{			
		if ( wCapture > sData.wCapture )
			return true;
		else if ( wCapture == sData.wCapture && wKills > sData.wKills )	
			return true;
		else if ( wCapture == sData.wCapture && wKills == sData.wKills && wDeaths < sData.wDeaths )	
			return true;

		return  false;
	}

	void Reset()
	{
		wCapture = 0;
		wKills = 0;
		wDeaths = 0;
	}
};

struct EMPERIUM_REWARD_DATA
{ 
	DWORD		dwCharID;
	SNATIVEID	sItemReward;
	bool		bSent;

	EMPERIUM_REWARD_DATA()
		: dwCharID(EMPERIUM_PLAYER_NULL)
		, bSent( FALSE )
	{
	};
};

struct EMPERIUM_BUFF_DATA
{ 
	SNATIVEID	sidSkill;
	WORD		wLevel;

	EMPERIUM_BUFF_DATA()
		: sidSkill(NATIVEID_NULL())
		, wLevel(0)
	{
	};
};

struct EMPERIUM_BUFF_DATA2
{ 
	SNATIVEID	sidSkill;
	WORD		wLevel[EMPERIUM_BATTLE_BUFF_LEVEL_NUM];

	EMPERIUM_BUFF_DATA2()
		: sidSkill(NATIVEID_NULL())
	{
		for( int i=0; i<EMPERIUM_BATTLE_BUFF_LEVEL_NUM; ++i )
			wLevel[i] = 0;
	};
};

typedef std::vector<EMPERIUM_SCHED>					EMPERIUM_SCHED_VEC;

typedef std::map<DWORD,EMPERIUM_REGISTER_DATA>		EMPERIUM_REGISTER_DATA_MAP;
typedef EMPERIUM_REGISTER_DATA_MAP::iterator		EMPERIUM_REGISTER_DATA_MAP_ITER;
typedef std::vector<EMPERIUM_REGISTER_DATA>			EMPERIUM_REGISTER_DATA_VEC;
typedef std::vector<EMPERIUM_REGISTER_DATA_QUEUE>	EMPERIUM_REGISTER_DATA_QUEUE_VEC;

typedef std::map<DWORD,EMPERIUM_PLAYER_DATA>		EMPERIUM_PLAYER_DATA_MAP;
typedef EMPERIUM_PLAYER_DATA_MAP::iterator			EMPERIUM_PLAYER_DATA_MAP_ITER;
typedef std::vector<EMPERIUM_PLAYER_DATA>			EMPERIUM_PLAYER_DATA_VEC;

typedef std::vector<EMPERIUM_SCORE_DATA>			EMPERIUM_SCORE_DATA_VEC;
typedef std::map<DWORD,EMPERIUM_REWARD_DATA>		EMPERIUM_REWARD_MAP;
typedef EMPERIUM_REWARD_MAP::iterator				EMPERIUM_REWARD_MAP_ITER;