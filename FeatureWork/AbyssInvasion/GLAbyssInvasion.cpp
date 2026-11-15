#include "StdAfx.h"
#include "GLAbyssInvasion.h"
#include "IniLoader.h"
#include "GLOGIC.h"
#include "GLDungeonConfig.h"

GLAbyssInvasion::GLAbyssInvasion()
	: m_bEnabled(FALSE), m_sMap(false), m_wEntryGate(0)
	, m_sOutMap(false), m_wOutGate(0), m_wLevelReq(150)
	, m_wPlayerLimit(100), m_byMinimumParty(1)
	, m_byDailyEntryLimit(3), m_byDailyResetLimit(1), m_bResetUnlimited(TRUE)
	, m_bAllowRejoin(TRUE), m_sResetCard(false)
	, m_dwBattleTime(1800), m_dwExitDelay(30)
	, m_bEndOnBossKill(FALSE)
	, m_emWaveMode(ABYSS_INVASION_WAVE_BY_ROOM_TIME)
{
}

const ABYSS_INVASION_WAVE* GLAbyssInvasion::GetWave( WORD wIndex ) const
{
	if ( wIndex >= (WORD)m_vecWave.size() ) return NULL;
	return &m_vecWave[wIndex];
}

bool GLAbyssInvasion::Load( const std::string& strFile )
{
	m_bEnabled = FALSE;
	m_sDungeonBuffs.Reset();
	m_bResetUnlimited=TRUE;
	m_vecWave.clear();
	m_sMap=NATIVEID_NULL(); m_sOutMap=NATIVEID_NULL(); m_sResetCard=NATIVEID_NULL();
	if ( !RANPARAM::bFeatureDungeon || !RANPARAM::bFeatureAbyssInvasion ) return true;
	if ( strFile.empty() ) return false;

	std::string strPath = GLOGIC::GetServerPath();
	strPath += strFile;
	CIniLoader file;
	// Missing WAVE_n sections are the normal end of the wave list.
	// The legacy loader displays a modal error for a missing section unless
	// error message boxes are disabled, so probing WAVE_4..WAVE_32 would stop
	// Agent/Field startup for a valid three-wave configuration.
	file.SetUseErrorMsgBox( FALSE );
	if ( !GLDungeonOpenConfig(file,strPath) ) return false;

	BOOL bRequested=FALSE;
	file.getflag("EVENT", "ENABLE", 0, 1, bRequested);
	if ( bRequested!=TRUE ) return true;
	m_sDungeonBuffs.Load(file);
	file.getflag("EVENT", "EVENT_MAP", 0, 2, m_sMap.wMainID);
	file.getflag("EVENT", "EVENT_MAP", 1, 2, m_sMap.wSubID);
	file.getflag("EVENT", "EVENT_GATE", 0, 1, m_wEntryGate);
	file.getflag("EVENT", "EXIT_MAP", 0, 2, m_sOutMap.wMainID);
	file.getflag("EVENT", "EXIT_MAP", 1, 2, m_sOutMap.wSubID);
	file.getflag("EVENT", "EXIT_GATE", 0, 1, m_wOutGate);
	file.getflag("EVENT", "PLAYER_LIMIT", 0, 1, m_wPlayerLimit);
	file.getflag("EVENT", "LEVEL_REQ", 0, 1, m_wLevelReq);
	file.getflag("EVENT", "MIN_PARTY_MEMBERS", 0, 1, m_byMinimumParty);
	file.getflag("EVENT", "DAILY_ENTRY_LIMIT", 0, 1, m_byDailyEntryLimit);
	file.getflag("EVENT", "DAILY_RESET_LIMIT", 0, 1, m_byDailyResetLimit);
	file.getflag("EVENT","RESET_UNLIMITED",0,1,m_bResetUnlimited);
	m_bResetUnlimited=(m_bResetUnlimited==TRUE);
	file.getflag("EVENT", "ALLOW_REJOIN", 0, 1, m_bAllowRejoin);
	file.getflag("EVENT", "RESET_CARD", 0, 2, m_sResetCard.wMainID);
	file.getflag("EVENT", "RESET_CARD", 1, 2, m_sResetCard.wSubID);
	file.getflag("EVENT", "DURATION_BATTLE", 0, 1, m_dwBattleTime);
	file.getflag("EVENT", "EXIT_DELAY", 0, 1, m_dwExitDelay);
	file.getflag("EVENT", "END_ON_BOSS_KILL", 0, 1, m_bEndOnBossKill);
	int nWaveMode=(int)m_emWaveMode;
	file.getflag("EVENT", "WAVE_MODE", 0, 1, nWaveMode);
	m_emWaveMode=(ABYSS_INVASION_WAVE_MODE)nWaveMode;

	if ( !m_sMap.IsValidNativeID() || !m_sOutMap.IsValidNativeID() ) return false;
	if ( !m_sResetCard.IsValidNativeID() ) return false;
	if ( m_byDailyEntryLimit < 1 ) m_byDailyEntryLimit=3;
	if ( m_byMinimumParty < 1 ) m_byMinimumParty=1;
	if ( m_byMinimumParty > 8 ) m_byMinimumParty=8;
	if ( m_dwBattleTime < 60 ) m_dwBattleTime=60;
	if ( m_emWaveMode!=ABYSS_INVASION_WAVE_BY_ROOM_TIME &&
		 m_emWaveMode!=ABYSS_INVASION_WAVE_AFTER_CLEAR ) return false;

	for ( WORD w=1; w<=ABYSS_INVASION_MAX_WAVES; ++w )
	{
		char section[32];
		StringCchPrintfA(section,32,"WAVE_%u",w);
		DWORD count=file.GetKeySize(section,"MONSTER");
		DWORD bosses=file.GetKeySize(section,"BOSS");
		if ( count==0 && bosses==0 ) continue;
		ABYSS_INVASION_WAVE wave;
		wave.wWave=w;
		file.getflag(section,"START_AFTER",0,1,wave.dwStartAfter);
		file.getflag(section,"TIME_LIMIT",0,1,wave.dwTimeLimit);
		file.getflag(section,"SPREAD_RADIUS",0,1,wave.fSpreadRadius);
		if ( wave.fSpreadRadius<0.0f ) wave.fSpreadRadius=0.0f;
		for ( DWORD type=0; type<2; ++type )
		{
			const char* key=type==0?"MONSTER":"BOSS";
			DWORD size=type==0?count:bosses;
			for ( DWORD i=0; i<size && wave.vecSpawn.size()<ABYSS_INVASION_MAX_SPAWNS; ++i )
			{
				ABYSS_INVASION_SPAWN spawn;
				file.getflag(i,section,key,0,6,spawn.sCrowID.wMainID);
				file.getflag(i,section,key,1,6,spawn.sCrowID.wSubID);
				file.getflag(i,section,key,2,6,spawn.wCount);
				file.getflag(i,section,key,3,6,spawn.vPosition.x);
				file.getflag(i,section,key,4,6,spawn.vPosition.y);
				file.getflag(i,section,key,5,6,spawn.vPosition.z);
				spawn.bBoss=type==1?TRUE:FALSE;
				if ( spawn.sCrowID.IsValidNativeID() && spawn.wCount>0 ) wave.vecSpawn.push_back(spawn);
			}
		}
		if ( !wave.vecSpawn.empty() ) m_vecWave.push_back(wave);
	}
	if ( m_vecWave.empty() ) return false;
	m_bEnabled=TRUE;
	return true;
}
