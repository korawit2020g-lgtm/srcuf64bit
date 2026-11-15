#pragma once

#include <string>
#include "GLAbyssInvasionData.h"
#include "RANPARAM.h"
#include "GLDungeonBuffConfig.h"

class GLAbyssInvasion
{
public:
	BOOL m_bEnabled;
	SNATIVEID m_sMap;
	WORD m_wEntryGate;
	SNATIVEID m_sOutMap;
	WORD m_wOutGate;
	WORD m_wLevelReq;
	WORD m_wPlayerLimit;
	BYTE m_byMinimumParty;
	BYTE m_byDailyEntryLimit;
	BYTE m_byDailyResetLimit;
	BOOL m_bResetUnlimited;
	BOOL m_bAllowRejoin;
	SNATIVEID m_sResetCard;
	GLDUNGEON_BUFF_CONFIG m_sDungeonBuffs;
	DWORD m_dwBattleTime;
	DWORD m_dwExitDelay;
	BOOL m_bEndOnBossKill;
	ABYSS_INVASION_WAVE_MODE m_emWaveMode;
	ABYSS_INVASION_WAVE_VEC m_vecWave;

public:
	GLAbyssInvasion();
	virtual ~GLAbyssInvasion() {}
	bool Load( const std::string& strFile );
	bool IsEnabled() const { return RANPARAM::bFeatureDungeon && RANPARAM::bFeatureAbyssInvasion && m_bEnabled == TRUE; }
	const ABYSS_INVASION_WAVE* GetWave( WORD wIndex ) const;
};

