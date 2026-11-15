/*!
 * \file GLPVPEmperiumField.h
 *
 * \author CNDev
 * \date August 2023
 *
 * 
 */

#pragma once

#include "./GLPVPEmperium.h"
#include "GLGuildEventScoreSchedule.h"

class	GLPVPEmperiumField : public GLPVPEmperium
{

public:
	void	LoadEvent( std::string strFile );
	bool	FrameMove ( float fElaps );
	bool	SetMapState ();

	void	ResetData();
	void	DoStateRegister();
	void	DoStateBattle();
	void	DoStateReward( DWORD dwGuiIDWinner );
	void	DoStateEnd();
	/*global buffs map setting, Juver, 2018/01/23 */
	void	RequestInfoPC( DWORD dwCharID, BOOL bEmperiumMap, BOOL bDisableSystemBuffs );

	EMPERIUM_PLAYER_DATA*		PlayerDataGet( DWORD dwCharID );

	/*ufdev emperium 22-07-69*/ /*Announce topranking */
	void	AnnounceClubRankingEmperium();

private:
	void	InsertPlayerData( EMPERIUM_REGISTER_DATA* pPlayerData );
	void	PlayerRevive( DWORD dwGaeaID, DWORD dwCharID );

public:
	void	EmperiumCapture ( SNATIVEID sidMob, DWORD dwGuiID, DWORD dwGuiIDMarkVer, std::string strGuiIDName );

public:
	void	ScoreKill( DWORD dwCharKilled, DWORD dwCharKiller );
	void	ScoreDamage( DWORD dwChar, DWORD dwDamage );
	void	ScoreHeal( DWORD dwChar, DWORD dwHeal, DWORD dwCharHealer );
	void	ScoreResu( DWORD dwChar );
	void	ScoreCalculate( EMPERIUM_PLAYER_DATA_MAP& mapData, DWORD dwGuiIDWinner );

	void	CalculateRankingSchool();
	void	CalculateRankingAll();
	void	RankingSend();
	void	GetRewards( DWORD dwGuiIDWinner );
	void	RewardSend();
	void	PointSend();
	void	CheckRewards();

	// LG-7 CWRanking
	/*8-29-23, War Ranking System reworked - CNDev*/
	void	AddCWRanking(DWORD dwKillID, DWORD dwDeathID);
	void	AddCWRankingResu(DWORD dwResuID);
	void	UpdateCWRanking();
	void	CWReward();
	void	ReqCWRanking(DWORD dwClientID, int nPage);
	void	ReqMyCWRanking(DWORD dwClientID, DWORD dwCharID, int nPage);

public:
	HRESULT MsgProcess ( NET_MSG_GENERIC* nmg, DWORD dwClientID, DWORD dwGaeaID );

private:
	EMPERIUM_PLAYER_DATA_MAP			m_mapPlayerDataSG;
	EMPERIUM_PLAYER_DATA_MAP			m_mapPlayerDataMP;
	EMPERIUM_PLAYER_DATA_MAP			m_mapPlayerDataPHX;
	EMPERIUM_REWARD_MAP				m_mapRewarded;
	BOOL							m_bValidInstance;
	GLGuildEventScoreSchedule		m_sGuildScoreSchedule;
	BOOL							m_bGuildScoreRound;
	unsigned __int64					m_ullGuildScoreEventKey;

	// LG-7 CWRanking
	/*8-29-23, War Ranking System reworked - CNDev*/
	MAP_CW_RANKING					m_mapCWRanking;
	VEC_CW_RANKING					m_vecCWRanking;
	MAP_CW_RANKING					m_mapCWResuRanking;
	VEC_CW_RANKING					m_vecCWResuRanking;
	MAP_CW_RANKING					m_mapClubRanking;
	VEC_CW_RANKING					m_vecClubRanking;

public:
	GLPVPEmperiumField()
		: m_bValidInstance(FALSE)
		, m_bGuildScoreRound(FALSE)
		, m_ullGuildScoreEventKey(0)
	{
		
	}

	~GLPVPEmperiumField()
	{

	}


public:
	static GLPVPEmperiumField& GetInstance();
};
