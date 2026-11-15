/////////////////////////////////////////////////////////////////////////////
//	FileName	: GLPVPFreePK.h
//	Project		: Lib -- RanClient
//	Coder		: LG-7

#pragma once

#include "GLPVPFreePKData.h"

class GLPVPFreePK
{
public:
	DWORD				m_dwID;
	SNATIVEID			m_sMap;
	WORD				m_wSchoolGate_[GLSCHOOL_NUM];
	SNATIVEID			m_sOutMap;
	WORD				m_wOutGate_[GLSCHOOL_NUM];
	WORD				m_wLevelReq_Min;
	WORD				m_wLevelReq_Max;
	WORD				m_wRegisterTime;
	WORD				m_wBattleTime;
	WORD				m_wRewardTime;
	FREE_PK_SCHED_VEC	m_vecSchedule;
	SNATIVEID			m_sReward_[FREE_PK_MAX_RANK];

	FREE_PK_SCHED_NEXT	m_sScheduleNext;
	FREE_PK_STATE		m_emState;

	float				m_fTimer;
	float				m_fRemain;
	WORD				m_wLastNotifyTime;

public:
	GLPVPFreePK();
	~GLPVPFreePK();

	bool operator < (const GLPVPFreePK& sFreePK)
	{
		return m_dwID < sFreePK.m_dwID;
	}

public:
	bool LoadEvent(std::string strFile);
	void FindScheduleFirst();
	bool FindScheduleNext();

public:
	bool IsEnded()		{ return bool(m_emState == FREE_PK_STATE_ENDED); }
	bool IsRegister()	{ return bool(m_emState == FREE_PK_STATE_REGISTER); }
	bool IsBattle()		{ return bool(m_emState == FREE_PK_STATE_BATTLE); }
	bool IsReward()		{ return bool(m_emState == FREE_PK_STATE_REWARD); }

public:
	MAP_FREE_PK_RANKING	m_mapFreePKRanking;
	VEC_FREE_PK_RANKING	m_vecFreePKRanking;
	float				m_fFreePKRankingUpdate;

public:
	void AddFreePKRanking(DWORD dwKillID, DWORD dwDeathID);
	void UpdateFreePKRanking();
};

typedef std::vector<GLPVPFreePK>	FREEPK_VEC;
typedef FREEPK_VEC::iterator		FREEPK_VEC_ITER;