#pragma once

#include <vector>

#include "GLCharDefine.h"
#include "GLGuildEventScoreSchedule.h"

struct GLGUID_DB
{
	DWORD	m_dwID;				//	  ID.
	DWORD	m_dwCLUBID;			//	 Ŭ ID.
	float	m_fCommissionPer;	//	.

	GLGUID_DB () :
		m_dwID(UINT_MAX),
		m_dwCLUBID(CLUB_NULL),

		m_fCommissionPer(0)
	{
	}
};

typedef std::vector<GLGUID_DB>	VECGUID_DB;

struct SBATTLE_TIME
{
	DWORD dwWeekDay; //   ȭ     1 2 3 4 5 6 7
	DWORD dwStartTime;   // hour (0-23)
	DWORD dwStartMinute; // minute (0-59) // ð (0-23)
	/*dmk14 cw special*/
	bool bSpecial;

	SBATTLE_TIME () :
		dwWeekDay(0),
		dwStartTime(0),
		dwStartMinute(0),
		/*dmk14 cw special*/
		bSpecial(false)		
	{
	}
};

struct SAWARD_MOB
{
	SNATIVEID	nidGenMob;	//	 Ϸ Ǵ -.
	WORD		wGenPosX;	//	'  ġ.
	WORD		wGenPosY;

	SAWARD_MOB() :
		nidGenMob(0,0),
		wGenPosX(0),
		wGenPosY(0)
	{
	}
};

class GLGuidance
{
public:
	enum 
	{ 
		MAX_TIME = 64, 
		MAX_MAP_LOCK = 4, /*clubwar map lock, Juver, 2017/06/27 */
	};

public:
	DWORD				m_dwID;					//  ID.
	std::string			m_strName;				//  ̸.
	std::vector<DWORD>	m_vecMaps;				//   .

	DWORD				m_dwClubMap;			//	Ŭ . (  )
	DWORD				m_dwCLubMapGate;		//	Ŭ ʿ ִ Ա.
	DWORD				m_dwClubHallMap;		//	Ŭ . ( Ա ) 

	float				m_fItemDropRate;		//   Ȯ.
	float				m_fDefaultCommissionPer;// ⺻ .

	DWORD				m_dwGuidanceClub;		//	 Ŭ ID.
	float				m_fCommissionPercent;	//	.

	DWORD				m_dwBattleTime;
	SBATTLE_TIME		m_sTIME[MAX_TIME];		//	ð.

	DWORD				m_dwMapLock[MAX_MAP_LOCK]; /*clubwar map lock, Juver, 2017/06/27 */

	std::vector<SAWARD_MOB> m_vecAwardMob;

	bool				m_bNewCommission;		//	 Ŀ̼  .
	float				m_fCommissionTimer;		//	 Ŀ̼  Ÿ̸.
	float				m_fNewCommissionPercent;//	 Ŀ̼.

	bool				m_bNotifyOneHour;
	bool				m_bNotifyHalfHour;
	bool				m_bNotify10MinHour;
	
	bool				m_bBattle;
	DWORD				m_dwBattleOrder;
	DWORD				m_dwLastBattleDay; // YYYYMMDD
	DWORD				m_dwLastBattleOrder;
	float				m_fBattleTimer;
	GLGuildEventScoreSchedule m_sGuildScoreSchedule;
	BOOL				m_bGuildScoreRound;
	unsigned __int64		m_ullGuildScoreEventKey;
	DWORD				m_dwOccupyClub[4];
	BOOL				m_bOccupyCaptured[4];

	DWORD				m_dwCERTIFY_CHARID;
	DWORD				m_dwCERTIFY_NPCID;
	float				m_fCERTIFY_TIMER;
	D3DXVECTOR3			m_vCERTIFY_POS;

	bool				m_bBattleEndCheck;		//     
	float				m_fCHECK_TIMER;
	float				m_fCHECK_TIME;
	void				AnnounceClubRanking(); /*Announce topranking */
	void				CaptureOccupyPhase( int nPhase );

public:
	GLGuidance ();

	GLGuidance ( const GLGuidance &value )
	{
		operator= ( value );
	}

	GLGuidance& operator= ( const GLGuidance& value );

	bool operator < ( const GLGuidance& sGuidance )
	{
		return m_dwID < sGuidance.m_dwID;
	}

public:
	bool Load ( std::string strFile );

public:
	bool IsCertify()		{ return m_dwCERTIFY_CHARID!=0; }

public:
	bool IsNewCommission ();
	bool IsGuidClub ( DWORD dwClubID );

public:
	bool IsBattle ();
	DWORD IsBattleWeekDay ( int nDayOfWeek, DWORD dwDateKey, int nHour, int nMinute );
	
	// Ŭ ۽ðΰ?
	

public:
	//  Ŭ Ͼ  Ѵ.
	void UpdateBattleDay ( DWORD dwDateKey, DWORD dwORDER );
	// Ŭ   ð Ŭ̾Ʈ ˸.
	void UpdateNotifyBattle ( DWORD dwORDER, int nHour, int nMinute );
	void UpdateCommission ( float fElaps );

	void CheckExtraGuild ( float fElaps );

public:
	// Ŭ  Ѵ.
	void DoBattleStart ( DWORD dwORDER, int nDay );
	void DoBattleEnd();

	void DoCertifyEnd();

public:
	bool ChangeGuidClub ( DWORD dwClubID );
	bool ChangeCommission ( float fRate );

	/////////////////////////////////////////////////////////////////////////////
	// LG-7 CWRanking
	/*8-29-23, War Ranking System reworked - ufdev*/
public:
	MAP_CW_RANKING		m_mapCWRanking;
	VEC_CW_RANKING		m_vecCWRanking;
	SCW_RANKING_REWARD	m_sCWRankingReward;
	SCW_RANKING_REWARD	m_sCWGuildRankingReward;	/*ufdev reward guild war*/
	float				m_fCWRankingUpdate;

	MAP_CW_RANKING		m_mapClubRanking;
	VEC_CW_RANKING		m_vecClubRanking;

	MAP_CW_RANKING		m_mapCWResuRanking;
	VEC_CW_RANKING		m_vecCWResuRanking;

	void AddCWRanking(DWORD dwKillID, DWORD dwDeathID);
	void AddCWRankingResu(DWORD dwResuID);
	void UpdateCWRanking();
	void CWReward();
	void CWGUILDReward();	/*ufdev reward guild war*/
	void ReqCWRanking(DWORD dwClientID, int nPage);
	void ReqMyCWRanking(DWORD dwClientID, DWORD dwCharID, int nPage);
	/////////////////////////////////////////////////////////////////////////////
};

class GLGuidanceMan
{
public:
	typedef std::vector<GLGuidance>		GUIDANCE_VEC;
	typedef GUIDANCE_VEC::iterator		GUIDANCE_VEC_ITER;
	typedef std::pair<GUIDANCE_VEC_ITER,GUIDANCE_VEC_ITER>	GUIDANCE_VEC_PAIR;

protected:
	std::vector<GLGuidance>		m_vecGuidance;

public:
	bool Load ( std::vector<std::string> &vecFiles );
	bool SetState ( VECGUID_DB &vecGUID );

public:
	GLGuidance* Find ( DWORD dwID );
	bool IsBattle ();
	bool IsCheckExtraGuild ();

public:
	GLGuidanceMan ()
	{
	}

public:
	//static GLGuidanceMan& GetInstance();
};

class GLGuidanceAgentMan : public GLGuidanceMan
{
protected:
	float m_fRemainTimer, m_fTimer;
	bool  m_bPhase45;
	bool  m_bPhase30;
	bool  m_bPhase15;

	bool  m_bPhase0;
public:
	bool ChangeGuidClub ( DWORD dwID, DWORD dwClubID );
	bool ChangeCommission ( DWORD dwID, float fRate );

public:
	GLGuidance* FindByClubID ( DWORD dwClubID );

public:
	bool SetMapState ();

public:
	DWORD GetGuidID ( DWORD dwClubID );
	DWORD GetRemainTime () { return (DWORD)m_fRemainTimer; }

public:
	bool FrameMove ( float fElapsedAppTime );
	void ControlPVP ( bool bStart );


public:
	GLGuidanceAgentMan ()
		: m_fRemainTimer(0)
		, m_fTimer(0)
		, m_bPhase45(false)
		, m_bPhase30(false)
		, m_bPhase15(false)
		, m_bPhase0(false)
	{
	}

public:
	static GLGuidanceAgentMan& GetInstance();
};

enum EMCHECKCERTIFY
{
	EMCHECKCERTIFY_FAIL			= 0,
	EMCHECKCERTIFY_OK			= 1,
	EMCHECKCERTIFY_DOING		= 2,
	EMCHECKCERTIFY_OTHERDOING	= 3,
	EMCHECKCERTIFY_NOTBATTLE	= 4,
};

class GLGuidanceFieldMan : public GLGuidanceMan
{
protected:

public:
	bool SetMapState ();

public:
	bool BeginBattle ( DWORD dwID );
	bool EndBattle ( DWORD dwID );

public:
	bool ChangeGuidClub ( DWORD dwID, DWORD dwClubID );
	bool ChangeCommission ( DWORD dwID, float fRate );

	bool DoCertify ( DWORD dwID, DWORD dwCHARID, DWORD dwNPCID, const D3DXVECTOR3 &vPOS );

public:
	DWORD GetGuidID ( DWORD dwClubID );
	EMCHECKCERTIFY CheckCertify ( DWORD dwID, DWORD dwCHARID );
	const std::string GetName ( DWORD dwID );

	void CheckExtraGuild ( float fElaps );

public:
	bool FrameMove ( float fElaps );

protected:
	GLGuidanceFieldMan ()
	{
	}

public:
	static GLGuidanceFieldMan& GetInstance();
};
