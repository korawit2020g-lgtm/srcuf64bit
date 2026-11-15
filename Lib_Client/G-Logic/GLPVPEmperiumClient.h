/*!
 * \file GLPVPEmperiumClient.h
 *
 * \author CNDev
 * \date August 2023
 *
 * 
 */

#pragma once

#include "./GLPVPEmperiumData.h"


class	GLPVPEmperiumClient
{
public:
	EMPERIUM_STATE		m_emState;
	EMPERIUM_SCHED_NEXT	m_sScheduleNext;
	
	WORD			m_wLevelReq;
	WORD			m_wPlayerLimit;

	WORD			m_wBattleTime;

	float			m_fRemain;
	bool			m_bRegistered;
	bool			m_bQueued;
	WORD			m_wQueueNum;

	DWORD			m_dwEmperiumGuiID;
	DWORD			m_dwEmperiumGuiIDMarkVer;
	std::string		m_strEmperiumGuiIDName;

	DWORD			m_dwGuiIDLastWinner;
	DWORD			m_dwGuiIDMarkVerLastWinner;
	std::string		m_strGuiIDNameLastWinner;

	EMPERIUM_PLAYER_DATA_VEC	m_vecRankingAll;
	EMPERIUM_PLAYER_DATA_VEC	m_vecRankingSG;
	EMPERIUM_PLAYER_DATA_VEC	m_vecRankingMP;
	EMPERIUM_PLAYER_DATA_VEC	m_vecRankingPHX;

	EMPERIUM_PLAYER_DATA		m_sLastTop[EMPERIUM_MINI_RANKING_NUM];

	BOOL						m_bShowStartNotice;

public:
	HRESULT MsgProcess ( NET_MSG_GENERIC* nmg );

public:
	bool	FrameMove ( float fTime, float fElapsedTime );

public:
	bool	IsRegister() { return bool(m_emState == EMPERIUM_STATE_REGISTER); }
	bool	IsEnded()	{ return bool(m_emState == EMPERIUM_STATE_ENDED); }
	bool	IsBattle()	{ return bool(m_emState == EMPERIUM_STATE_BATTLE); }
	bool	IsReward()	{ return bool(m_emState == EMPERIUM_STATE_REWARD); }
	void	SetEventState( EMPERIUM_STATE emState );
	void	DoStateRegister();
	void	DoStateBattle();
	void	DoStateReward();
	void	DoStateEnd();
	void	NotifyTimeToStart( WORD wTime );
	void	DoRegister();
	void	DoRevive();
	void	RequestEmperiumInfo();
	void	ResetScore();

	EMPERIUM_PLAYER_DATA*	GetOwnRanking();
	int		GetRankingSize( int nType );
	EMPERIUM_PLAYER_DATA_VEC&	GetRankingVector( int nType );
	void	RequestMapExit();

public:
	GLPVPEmperiumClient()
		: m_emState(EMPERIUM_STATE_ENDED)
		, m_fRemain(0.0f)
		, m_wLevelReq(1)
		, m_wPlayerLimit(1)
		, m_bRegistered(FALSE)
		, m_bQueued(FALSE)
		, m_wQueueNum(0)
		, m_bShowStartNotice(FALSE)

		, m_dwEmperiumGuiID(CLUB_NULL)
		, m_dwEmperiumGuiIDMarkVer(0)
		, m_strEmperiumGuiIDName("")

		, m_dwGuiIDLastWinner(CLUB_NULL)
		, m_dwGuiIDMarkVerLastWinner(0)
		, m_strGuiIDNameLastWinner("")
	{
	}

	~GLPVPEmperiumClient()
	{

	}

public:
	static GLPVPEmperiumClient& GetInstance();

};