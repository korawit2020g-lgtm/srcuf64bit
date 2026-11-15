#include "stdafx.h"

#include "./GLogicData.h"
#include "../../Lib_Engine/G-Logic/GLogic.h"
#include "../../Lib_Engine/Common/StringFile.h"
#include "../../Lib_Engine/Common/IniLoader.h"

#include "./GLAFKData.h"

/*ufdev afk zone*/

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

GLAFKData::GLAFKData()
{
	m_dwMaxRoundsPerDay = 0;
}

GLAFKData::~GLAFKData()
{

}

GLAFKData& GLAFKData::GetInstance ()
{
	static GLAFKData Instance;
	return Instance;
}

void GLAFKData::CleanUp()
{
	m_dwMaxRoundsPerDay = 0;
	m_mapAFKReward.clear();
	m_mapAFKGuildBonus.clear();
}

void GLAFKData::LoadFile( std::string strFileName )
{
	if( strFileName.empty() )		return;

	std::string strPath;
	strPath = GLOGIC::GetPath();
	strPath += strFileName;

	CIniLoader cFILE;

	if( GLOGIC::bGLOGIC_ZIPFILE )
		cFILE.SetZipFile( GLOGIC::strGLOGIC_ZIPFILE );

	std::string strSep( ",[]\t" );
	cFILE.reg_sep( strSep );

	CleanUp();

	if( !cFILE.open( strPath, true, GLOGIC::bGLOGIC_PACKFILE ) )
	{
		SAFK_REWARD sDefault;
		sDefault.dwIndex = 0;
		sDefault.sRewardID.wMainID = 1;
		sDefault.sRewardID.wSubID = 1;
		sDefault.bMarket = false;
		sDefault.dwReqContribution = 0;
		sDefault.dwMinLevel = 1;
		sDefault.dwMaxLevel = 999;
		sDefault.fTime = 60.0f;
		m_mapAFKReward.insert(std::make_pair(sDefault.dwIndex, sDefault));
		return;
	}

    int nDailyLimit = 0;
	cFILE.getflag("AFK_DAILY_LIMIT", "MAX_ROUNDS_PER_DAY", 0, 1, nDailyLimit);
	if ( nDailyLimit < 0 ) nDailyLimit = 0;
	if ( nDailyLimit > 100000 ) nDailyLimit = 100000;
	m_dwMaxRoundsPerDay = (DWORD)nDailyLimit;

	DWORD dwNUM = cFILE.GetKeySize("AFK_REWARD", "SETTING");
	for (DWORD i = 0; i < dwNUM; ++i)
	{
		SAFK_REWARD sReward;
		int nMarket = 0;

		cFILE.getflag(i, "AFK_REWARD", "SETTING", 0, 8, sReward.dwIndex);
		cFILE.getflag(i, "AFK_REWARD", "SETTING", 1, 8, sReward.sRewardID.wMainID);
		cFILE.getflag(i, "AFK_REWARD", "SETTING", 2, 8, sReward.sRewardID.wSubID);
		cFILE.getflag(i, "AFK_REWARD", "SETTING", 3, 8, nMarket);
		cFILE.getflag(i, "AFK_REWARD", "SETTING", 4, 8, sReward.dwReqContribution);
		cFILE.getflag(i, "AFK_REWARD", "SETTING", 5, 8, sReward.dwMinLevel);
		cFILE.getflag(i, "AFK_REWARD", "SETTING", 6, 8, sReward.dwMaxLevel);
		cFILE.getflag(i, "AFK_REWARD", "SETTING", 7, 8, sReward.fTime);
		sReward.bMarket = ( nMarket != 0 );

		m_mapAFKReward.insert(std::make_pair(sReward.dwIndex, sReward));
	}

	DWORD dwGuildBonusNUM = cFILE.GetKeySize("AFK_REWARD_GUILD_BONUS", "SETTING");
	for (DWORD i = 0; i < dwGuildBonusNUM; ++i)
	{
		SAFK_GUILD_BONUS sGuildBonus;
		cFILE.getflag(i, "AFK_REWARD_GUILD_BONUS", "SETTING", 0, 4, sGuildBonus.dwIndex);
		cFILE.getflag(i, "AFK_REWARD_GUILD_BONUS", "SETTING", 1, 4, sGuildBonus.dwNeedGuildCount);
		cFILE.getflag(i, "AFK_REWARD_GUILD_BONUS", "SETTING", 2, 4, sGuildBonus.sBonusRewardID.wMainID);
		cFILE.getflag(i, "AFK_REWARD_GUILD_BONUS", "SETTING", 3, 4, sGuildBonus.sBonusRewardID.wSubID);
		m_mapAFKGuildBonus.insert(std::make_pair(sGuildBonus.dwIndex, sGuildBonus));
	}

	if (m_mapAFKReward.empty())
	{
		SAFK_REWARD sDefault;
		sDefault.dwIndex = 0;
		sDefault.sRewardID.wMainID = 1;
		sDefault.sRewardID.wSubID = 1;
		sDefault.bMarket = false;
		sDefault.dwReqContribution = 0;
		sDefault.dwMinLevel = 1;
		sDefault.dwMaxLevel = 999;
		sDefault.fTime = 60.0f;
		m_mapAFKReward.insert(std::make_pair(sDefault.dwIndex, sDefault));
	}
}

SAFK_REWARD* GLAFKData::GetAFKReward(DWORD dwIndex)
{
	AFK_REWARD_MAP_ITER it = m_mapAFKReward.find(dwIndex);
	if (it != m_mapAFKReward.end())
		return &(it->second);
	if (!m_mapAFKReward.empty())
		return &(m_mapAFKReward.begin()->second);
	return NULL;
}

SAFK_GUILD_BONUS* GLAFKData::GetAFKGuildBonus(DWORD dwIndex)
{
	AFK_GUILD_BONUS_MAP_ITER it = m_mapAFKGuildBonus.find(dwIndex);
	if (it != m_mapAFKGuildBonus.end())
		return &(it->second);
	return NULL;
}
