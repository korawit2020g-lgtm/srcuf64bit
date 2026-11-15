/*!
 * \file GLPVPEmperiumAgent.h
 *
 * \author CNDev
 * \date August 2023
 *
 * 
 */

#pragma once

#include "./GLPVPEmperium.h"

class	GLPVPEmperiumAgent : public GLPVPEmperium
{

public:
	void	LoadEvent( std::string strFile );
	bool	FrameMove ( float fElaps );
	bool	SetMapState ();
	void	SetEventState( EMPERIUM_STATE emState );
	void	ResetData();
	void	DoStateRegister();
	void	DoStateBattle();
	void	DoStateReward();
	void	DoStateEnd();
	void	NotifyTimeToStart( float fTime );

	/*global buffs map setting, Juver, 2018/01/23 */
	void	RequestInfoPC( DWORD dwCharID, BOOL bEmperiumMap, BOOL bDisableSystemBuffs );

public:
	EMPERIUM_REGISTER_DATA*			PlayerDataGet( DWORD dwCharID );
	EMPERIUM_REGISTER_DATA_QUEUE*	PlayerQueueGet( DWORD dwCharID );

private:
	BOOL	IsPlayerFull( EMPERIUM_REGISTER_DATA_MAP& mapData );
	BOOL	IsPlayerReg( EMPERIUM_REGISTER_DATA_MAP& mapData, DWORD dwCharID );
	BOOL	IsPlayerQueue( EMPERIUM_REGISTER_DATA_QUEUE_VEC& vecData, DWORD dwCharID );
	BOOL	InsertQueue( EMPERIUM_REGISTER_DATA_QUEUE_VEC& vecData, DWORD dwCharID, const char* szName, WORD wClass, WORD wSchool, DWORD dwGuiID, DWORD dwGuiIDMark, std::string strGuiIDName );
	BOOL	InsertRegister( EMPERIUM_REGISTER_DATA_MAP& mapData, DWORD dwCharID, const char* szName, WORD wClass, WORD wSchool, DWORD dwGuiID, DWORD dwGuiIDMark, std::string strGuiIDName, BOOL bLateJoin );
	//BOOL	InsertQueue( EMPERIUM_REGISTER_DATA_QUEUE_VEC& vecData, DWORD dwCharID, const char* szName, WORD wClass, WORD wSchool );
	//BOOL	InsertRegister( EMPERIUM_REGISTER_DATA_MAP& mapData, DWORD dwCharID, const char* szName, WORD wClass, WORD wSchool, BOOL bLateJoin );
	BOOL	DeleteRegister( DWORD dwCharID, EMPERIUM_REGISTER_DATA_MAP& mapData );
	BOOL	DeleteQueue( DWORD dwCharID, EMPERIUM_REGISTER_DATA_QUEUE_VEC& vecData );
	void	ProcessQueueData( EMPERIUM_REGISTER_DATA_MAP& mapData, EMPERIUM_REGISTER_DATA_QUEUE_VEC& vecData );
	void	UpdateQueuePosition( EMPERIUM_REGISTER_DATA_QUEUE_VEC& vecData );
	void	ProcessQueueDataAll( EMPERIUM_REGISTER_DATA_MAP& mapData, EMPERIUM_REGISTER_DATA_QUEUE_VEC& vecData );

public:
	void	RequestPlayerRegister( DWORD dwCharID, WORD wLevel, BOOL bRegister );
	void	RequestPlayerCancelRegister( DWORD dwCharID );
	void	PlayerRegister( DWORD dwCharID, EMPERIUM_REGISTER_DATA_MAP& mapData, EMPERIUM_REGISTER_DATA_QUEUE_VEC& vecData );
	void	CancelRegister( DWORD dwCharID, EMPERIUM_REGISTER_DATA_MAP& mapData, EMPERIUM_REGISTER_DATA_QUEUE_VEC& vecData );
	void	PlayerRejoinBattle( DWORD dwCharID );
	void	MapExit( DWORD dwCharID );

private:
	void	MapMoveInPlayer();
	void	MapMoveOutPlayer();
	void	QueueMoveIn();
	void	QueueMoveOut();
	void	SendPlayerData();
	void	CheckWinner();

	void	PlayerQueueMoveToBase();
	void	PlayerMoveToBase();

private:
	void	EmperiumCapture ( SNATIVEID sidMob, DWORD dwGuiID, DWORD dwGuiIDMarkVer, std::string strGuiIDName );
	void	RequestEmperiumInfo ( DWORD dwCharID );
	void	CalculateBattleBuff();

public:
	float	m_fTimer;
	float	m_fRemain;
	WORD	m_wLastNotifyTime;

	DWORD	m_dwGuiIDLastWinner;
	DWORD	m_dwGuiIDMarkVerLastWiner;
	std::string m_strGuiIDNameLastWinner;

	EMPERIUM_PLAYER_DATA m_sLastTop[EMPERIUM_MINI_RANKING_NUM];

	EMPERIUM_REGISTER_DATA_VEC		m_vecPlayerMove;
	EMPERIUM_REGISTER_DATA_MAP		m_mapPlayerDataSG;
	EMPERIUM_REGISTER_DATA_MAP		m_mapPlayerDataMP;
	EMPERIUM_REGISTER_DATA_MAP		m_mapPlayerDataPHX;

	EMPERIUM_REGISTER_DATA_QUEUE_VEC	m_vecPlayerDataQueueSG;
	EMPERIUM_REGISTER_DATA_QUEUE_VEC	m_vecPlayerDataQueueMP;
	EMPERIUM_REGISTER_DATA_QUEUE_VEC	m_vecPlayerDataQueuePHX;

	EMPERIUM_SCORE_DATA		m_sEmperiumScore[EMPERIUM_SCHOOL_SIZE];

	bool		m_bMoveIn;
	bool		m_bMoveOut;
	float		m_fMoveTimer;
	float		m_fMoveTimerTotal;

	bool		m_bPlayerMoveToBase;
	float		m_fPlayerMoveToBaseTimer;

	WORD		m_wBattleBuffLevelIndex[EMPERIUM_SCHOOL_SIZE]; 

public:
	HRESULT MsgProcess ( NET_MSG_GENERIC* nmg, DWORD dwClientID, DWORD dwGaeaID );

public:
	GLPVPEmperiumAgent()
		: m_fTimer(0.0f)
		, m_fRemain(0.0f)
		, m_wLastNotifyTime(0)
		, m_bMoveIn(false)
		, m_bMoveOut(false)
		, m_fMoveTimer(0.0f)
		, m_fMoveTimerTotal(0.0f)
		, m_bPlayerMoveToBase(false)
		, m_fPlayerMoveToBaseTimer(0.0f)
		, m_dwGuiIDLastWinner(CLUB_NULL)
		, m_dwGuiIDMarkVerLastWiner(0)
		, m_strGuiIDNameLastWinner("")
	{
		for( int i=0; i<EMPERIUM_SCHOOL_SIZE; ++i )
		{
			m_sEmperiumScore[i].Reset();
			m_sEmperiumScore[i].wSchool = i;
			m_wBattleBuffLevelIndex[i] = 0;
		}
	}

	~GLPVPEmperiumAgent()
	{

	}


public:
	static GLPVPEmperiumAgent& GetInstance();

};