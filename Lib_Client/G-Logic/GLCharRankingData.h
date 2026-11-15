/*dmk14 ingame web*/
/*!
 * \file GLCharRankingData.h
 *
 * \author dmk14
 * \date Jan 2021
 *
 * 
 */

#ifndef GLCHARRANKINGDATA_H_
#define GLCHARRANKINGDATA_H_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

#include "GLDefine.h"

struct PLAYER_RANKING
{
	int		nIndex;   
	DWORD	dwCharID;

	EMCHARINDEX	dwClass;
	WORD	wSchool;
	WORD	wCharRanking;
	WORD	wKillNum;
	WORD	wDeathNum;
	/*dmk14 player ranking update*/
	LONGLONG	dwMoney;

	bool bRankGold;
	char szCharName[CHAR_SZNAME+1];

	PLAYER_RANKING() 
		: nIndex(-1)
		, dwCharID(0)
		, dwClass(GLCI_BRAWLER_M)
		, wSchool(0)
		, wCharRanking (0)
		, wKillNum(0)
		, wDeathNum(0)
		/*dmk14 player ranking update*/
		, dwMoney(0)
		, bRankGold( false )
	{
		memset( szCharName, 0, sizeof(char) * (CHAR_SZNAME+1) );
	}

	PLAYER_RANKING ( const PLAYER_RANKING &value )
	{
		operator=(value);
	}

	PLAYER_RANKING& operator = ( const PLAYER_RANKING& rvalue )
	{
		nIndex = rvalue.nIndex;
		dwCharID = rvalue.dwCharID;
		dwClass = rvalue.dwClass;
		wSchool = rvalue.wSchool;
		wCharRanking = rvalue.wCharRanking;		
		wKillNum = rvalue.wKillNum;
		wDeathNum = rvalue.wDeathNum;
		/*dmk14 player ranking update*/
		dwMoney = rvalue.dwMoney;
		bRankGold = rvalue.bRankGold;

		StringCchCopy( szCharName, CHAR_SZNAME+1, rvalue.szCharName );

		return *this;
	}

	bool operator < ( const PLAYER_RANKING& sSwPlayerRank )
	{	
		/*dmk14 player ranking update*/
		if( !bRankGold )
		{
			if ( wKillNum > sSwPlayerRank.wKillNum ) return true;
			else if ( wKillNum == sSwPlayerRank.wKillNum && wDeathNum < sSwPlayerRank.wDeathNum ) return true;
		}
		else
		{
			if ( dwMoney > sSwPlayerRank.dwMoney ) return true;
		}
		


		return  false;
	}

	bool operator == ( const PLAYER_RANKING& sSwPlayerRank ) 
	{
		/*dmk14 player ranking update*/
		if( bRankGold && dwMoney == sSwPlayerRank.dwMoney )									return true;
		if( wKillNum == sSwPlayerRank.wKillNum && wDeathNum == sSwPlayerRank.wDeathNum )	return true;

		return false;

	}
};

struct PLAYER_RANKING_EX
{
	EMCHARINDEX	dwClass;
	WORD	wSchool;
	WORD	wCharRanking;
	WORD	wKillNum;
	WORD	wDeathNum;
	char	szCharName[CHAR_SZNAME+1];

	/*dmk14 player ranking update*/
	LONGLONG dwMoney;
	bool	bRankGold;

	PLAYER_RANKING_EX()
		: dwClass(GLCI_BRAWLER_M)
		, wSchool(0)
		, wCharRanking(0)
		, wKillNum (0)
		, wDeathNum(0)
		/*dmk14 player ranking update*/
		, dwMoney(0)
		, bRankGold(false)
	{
		memset( szCharName, 0, sizeof(char) * (CHAR_SZNAME+1) );
	}

	void Init()
	{
		dwClass = GLCI_BRAWLER_M;
		wSchool = 0;
		wCharRanking = 0;
		wKillNum = 0;
		wDeathNum = 0;
		/*dmk14 player ranking update*/
		dwMoney = 0;
		bRankGold = false;
		StringCchCopy( szCharName, CHAR_SZNAME+1, "" );
	}
};

typedef std::vector<PLAYER_RANKING>					PLAYER_RANKING_STATUS_VEC;
typedef PLAYER_RANKING_STATUS_VEC::iterator			PLAYER_RANKING_STATUS_VEC_ITER;

typedef std::map< DWORD, PLAYER_RANKING >			PLAYER_RANKING_STATUS_MAP;
typedef PLAYER_RANKING_STATUS_MAP::iterator			PLAYER_RANKING_STATUS_MAP_ITER;

#endif // GLCHARRANKINGDATA_H_