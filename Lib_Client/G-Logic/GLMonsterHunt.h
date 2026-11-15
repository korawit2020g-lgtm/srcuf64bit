#pragma once

#include "GLMonsterHuntData.h"
#include "GLDefine.h"
#include "RANPARAM.h"
#include "GLDungeonBuffConfig.h"

class GLMonsterHunt
{
public:
	BOOL m_bEnabled;
	MONSTER_HUNT_STATE m_emState;
	SNATIVEID m_sMap;
	WORD m_wEntryGate;
	SNATIVEID m_sOutMap;
	WORD m_wOutGate;
	WORD m_wRegisterTime;
	WORD m_wBattleTime;
	WORD m_wLevelReq;
	WORD m_wPlayerLimit;
	BOOL m_bAllowRejoin;
	BOOL m_bDailyPartyMode;
	BYTE m_byDailyEntryLimit;
	BYTE m_byDailyResetLimit;
	BOOL m_bResetUnlimited;
	BYTE m_byMinimumParty;
	SNATIVEID m_sResetCard;
	GLDUNGEON_BUFF_CONFIG m_sDungeonBuffs;

	MONSTER_HUNT_SCHED_NEXT m_sScheduleNext;
	MONSTER_HUNT_SCHED_VEC m_vecSchedule;

public:
	bool Load( std::string strFile );
	void FindScheduleFirst();
	bool FindScheduleNext();

	bool IsEnabled() const { return RANPARAM::bFeatureDungeon && RANPARAM::bFeatureMonsterHunt && m_bEnabled == TRUE; }
	bool IsRegister() const { return m_emState == MONSTER_HUNT_STATE_REGISTER; }
	bool IsBattle() const { return m_emState == MONSTER_HUNT_STATE_BATTLE; }
	bool IsEnded() const { return m_emState == MONSTER_HUNT_STATE_ENDED; }
	bool IsDailyPartyMode() const { return m_bDailyPartyMode == TRUE; }

	GLMonsterHunt();
	virtual ~GLMonsterHunt() {}
};
