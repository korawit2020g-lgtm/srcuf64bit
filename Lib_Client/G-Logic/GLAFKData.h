#ifndef GLAFKDATA_H_INCLUDED__
#define GLAFKDATA_H_INCLUDED__


#if _MSC_VER > 1000
#pragma once
#endif

#include "../../Lib_Engine/G-Logic/GLDefine.h"

/*ufdev afk zone*/

struct SAFK_REWARD
{
	DWORD		dwIndex;
	SNATIVEID	sRewardID;
	bool		bMarket;
	DWORD		dwReqContribution;
	DWORD		dwMinLevel;
	DWORD		dwMaxLevel;
	float		fTime;

	SAFK_REWARD()
		: dwIndex(0)
		, sRewardID(false)
		, bMarket(false)
		, dwReqContribution(0)
		, dwMinLevel(0)
		, dwMaxLevel(0)
		, fTime(0.0f)
	{
	}
};

typedef std::map<DWORD, SAFK_REWARD>    AFK_REWARD_MAP;
typedef AFK_REWARD_MAP::iterator        AFK_REWARD_MAP_ITER;

struct SAFK_GUILD_BONUS
{
	DWORD		dwIndex;
	DWORD		dwNeedGuildCount;
	SNATIVEID	sBonusRewardID;

	SAFK_GUILD_BONUS()
		: dwIndex(0)
		, dwNeedGuildCount(0)
		, sBonusRewardID(false)
	{
	}
};

typedef std::map<DWORD, SAFK_GUILD_BONUS>    AFK_GUILD_BONUS_MAP;
typedef AFK_GUILD_BONUS_MAP::iterator        AFK_GUILD_BONUS_MAP_ITER;

class GLAFKData
{
public:
	GLAFKData();
	~GLAFKData();

	static GLAFKData& GetInstance();

public:
	AFK_REWARD_MAP m_mapAFKReward;
	DWORD m_dwMaxRoundsPerDay; // Account-wide, all zones; 0 disables the cap.
	AFK_GUILD_BONUS_MAP m_mapAFKGuildBonus;

public:
	void CleanUp();
	void LoadFile(std::string strFileName);
	SAFK_REWARD* GetAFKReward(DWORD dwIndex);
	SAFK_GUILD_BONUS* GetAFKGuildBonus(DWORD dwIndex);
};

#endif // GLAFKDATA_H_INCLUDED__
