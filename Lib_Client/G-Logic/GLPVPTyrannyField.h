/*!
 * \file GLPVPTyrannyField.h
 *
 * \author Juver
 * \date June 2017
 *
 * 
 */

#pragma once

#include "GLPVPTyranny.h"
#include "GLGuildEventScoreSchedule.h"

class	GLPVPTyrannyField : public GLPVPTyranny
{

public:
	void	LoadEvent( std::string strFile );
	bool	FrameMove ( float fElaps );
	bool	SetMapState ();

	void	ResetData();
	void	DoStateRegister();
	void	DoStateBattle();
	void	DoStateReward( WORD wSchoolWinner );
	void	DoStateEnd();
	/*global buffs map setting, Juver, 2018/01/23 */
	void	RequestInfoPC( DWORD dwCharID, BOOL bTyrannyMap, BOOL bDisableSystemBuffs );

	TYRANNY_PLAYER_DATA*		PlayerDataGet( DWORD dwCharID );

	/*Announce topranking */
	void	AnnounceClubRankingTyranny();
private:
	void	InsertPlayerData( TYRANNY_REGISTER_DATA* pPlayerData );
	void	PlayerRevive( DWORD dwGaeaID, DWORD dwCharID );

public:
	void	TowerCapture( SNATIVEID sidMob, WORD wSchool );

public:
	void	ScoreKill( DWORD dwCharKilled, DWORD dwCharKiller );
	void	ScoreDamage( DWORD dwChar, DWORD dwDamage );
	void	ScoreHeal( DWORD dwChar, DWORD dwHeal );
	void	ScoreResu( DWORD dwChar );
	void	ScoreCalculate( TYRANNY_PLAYER_DATA_MAP& mapData, WORD wSchoolWinner );

	void	CalculateRankingSchool();
	void	CalculateRankingAll();
	void	RankingSend();
	void	GetRewards( WORD wSchoolWinner );
	void	RewardSend();
	void	PointSend();
	void	CheckRewards();

	// LG-7 CWRanking
	/*8-29-23, War Ranking System reworked - ufdev*/
	void	AddCWRanking(DWORD dwKillID, DWORD dwDeathID);
	void	AddCWRankingResu(DWORD dwResuID);
	void	UpdateCWRanking();
	void	CWReward();
	void	ReqCWRanking(DWORD dwClientID, int nPage);
	void	ReqMyCWRanking(DWORD dwClientID, DWORD dwCharID, int nPage);

public:
	HRESULT MsgProcess ( NET_MSG_GENERIC* nmg, DWORD dwClientID, DWORD dwGaeaID );

private:
	TYRANNY_PLAYER_DATA_MAP			m_mapPlayerDataSG;
	TYRANNY_PLAYER_DATA_MAP			m_mapPlayerDataMP;
	TYRANNY_PLAYER_DATA_MAP			m_mapPlayerDataPHX;
	TYRANNY_REWARD_MAP				m_mapRewarded;
	BOOL							m_bValidInstance;
	GLGuildEventScoreSchedule		m_sGuildScoreSchedule;
	BOOL							m_bGuildScoreRound;
	unsigned __int64					m_ullGuildScoreEventKey;

	// LG-7 CWRanking
	/*8-29-23, War Ranking System reworked - ufdev*/
	MAP_CW_RANKING					m_mapCWRanking;
	VEC_CW_RANKING					m_vecCWRanking;
	MAP_CW_RANKING					m_mapCWResuRanking;
	VEC_CW_RANKING					m_vecCWResuRanking;
	MAP_CW_RANKING					m_mapClubRanking;
	VEC_CW_RANKING					m_vecClubRanking;

public:
	GLPVPTyrannyField()
		: m_bValidInstance(FALSE)
		, m_bGuildScoreRound(FALSE)
		, m_ullGuildScoreEventKey(0)
	{
		
	}

	~GLPVPTyrannyField()
	{

	}


public:
	static GLPVPTyrannyField& GetInstance();
};
