/*!
 * \file GLPVPEmperium.h
 *
 * \author CNDev
 * \date August 2023
 *
 * 
 */

#pragma once

#include "./GLPVPEmperiumData.h"

class DxLandGate;

class	GLPVPEmperium
{
public:
	EMPERIUM_STATE		m_emState;
	SNATIVEID			m_sMap;
	
	WORD	m_wRegisterTime;
	WORD	m_wBattleTime;
	WORD	m_wRewardTime;

	WORD	m_wLevelReq;
	WORD	m_wPlayerLimit;
	WORD	m_wSchoolGate[EMPERIUM_SCHOOL_SIZE];

	DWORD		m_dwDamageDestroy;
	DWORD		m_dwDamageBase;

	SNATIVEID	m_sOutMap;
	WORD		m_wOutGate;

	float		m_fDamageVar;
	float		m_fKillVar;
	float		m_fHealVar;
	float		m_fResuVar;

	float		m_fPointVar;
	WORD		m_wBasePointWin;
	WORD		m_wBasePointLoss;
	WORD		m_wMaxRewardPoint;

	/*8-29-23, War Ranking System reworked - CNDev*/
	float		m_fRankingUpdate;

	SNATIVEID	m_sItemRewardWin;
	WORD		m_wRewardLimitScoreWin;

	SNATIVEID	m_sItemRewardLost;
	WORD		m_wRewardLimitScoreLost;

	BOOL		m_bDisableOtherSchoolResu;

	BOOL		m_bDisableScoreSelfHeal;

	EMPERIUM_CRYSTAL_DATA	m_sEmperiumData;

	BOOL					m_bBattleBuff;
	EMPERIUM_BUFF_DATA2		m_sBattleBuff[EMPERIUM_BATTLE_BUFF_NUM];

public:
	EMPERIUM_SCHED_NEXT	m_sScheduleNext;	
	EMPERIUM_SCHED_VEC	m_vecSchedule;


public:
	bool Load( std::string strFile );
	bool IsRegister() { return bool(m_emState == EMPERIUM_STATE_REGISTER); }
	bool IsEnded()	{ return bool(m_emState == EMPERIUM_STATE_ENDED); }
	bool IsBattle()	{ return bool(m_emState == EMPERIUM_STATE_BATTLE); }
	bool IsReward()	{ return bool(m_emState == EMPERIUM_STATE_REWARD); }
	
public:
	//scheduler function
	void	FindScheduleFirst();
	bool	FindScheduleNext();

	BOOL	isDisableOtherSchoolResu()	{ return m_bDisableOtherSchoolResu; }

	BOOL	isDisableScoreSelfHeal()	{ return m_bDisableScoreSelfHeal; }

	BOOL	isCombatRecord() { return m_sScheduleNext.sStartSched.bCombatRecord; }
	BOOL	isEventRecord()	{ return m_sScheduleNext.sStartSched.bEventRecord; }

public:
	GLPVPEmperium()
		: m_emState(EMPERIUM_STATE_ENDED)
		, m_sMap(false)
		, m_wRegisterTime(0)
		, m_wBattleTime(0)
		, m_wRewardTime(0)
		, m_wLevelReq(1)
		, m_wPlayerLimit(1)
		, m_sOutMap(false)
		, m_wOutGate(0)
		, m_dwDamageDestroy(2000)
		, m_dwDamageBase(1000)
		, m_fDamageVar(0.1f)
		, m_fKillVar(1.0f)
		, m_fHealVar(0.1f)
		, m_fResuVar(1.0f)
		, m_sItemRewardWin(false)
		, m_wRewardLimitScoreWin(10)
		, m_sItemRewardLost(false)
		, m_wRewardLimitScoreLost(10)
		, m_fPointVar(0.0f)
		, m_wBasePointWin(0)
		, m_wBasePointLoss(0)
		, m_wMaxRewardPoint(0)
		, m_bDisableOtherSchoolResu(FALSE)		/*PPVPSchoolWars enemy resu, EJCode, 2018/10/22 */
		, m_bDisableScoreSelfHeal(FALSE)		/*PVPSchoolWars disable score self heal, EJCode, 2018/11/28 */
		/*8-29-23, War Ranking System reworked - CNDev*/
		, m_fRankingUpdate(0.0f)
	{
		for( int i=0; i<EMPERIUM_SCHOOL_SIZE; ++i )
			m_wSchoolGate[i] = 0;

		m_sEmperiumData = EMPERIUM_CRYSTAL_DATA();

		for( int i=0; i<EMPERIUM_BATTLE_BUFF_NUM; ++i )
			m_sBattleBuff[i] = EMPERIUM_BUFF_DATA2();
	}

	virtual ~GLPVPEmperium()
	{

	}
};