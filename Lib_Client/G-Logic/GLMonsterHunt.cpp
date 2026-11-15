#include "StdAfx.h"
#include "GLMonsterHunt.h"
#include "IniLoader.h"
#include "GLOGIC.h"
#include "GLDungeonConfig.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

GLMonsterHunt::GLMonsterHunt()
	: m_bEnabled(FALSE)
	, m_emState(MONSTER_HUNT_STATE_ENDED)
	, m_sMap(false)
	, m_wEntryGate(0)
	, m_sOutMap(false)
	, m_wOutGate(0)
	, m_wRegisterTime(60)
	, m_wBattleTime(60)
	, m_wLevelReq(1)
	, m_wPlayerLimit(1)
	, m_bAllowRejoin(TRUE)
	, m_bDailyPartyMode(FALSE)
	, m_byDailyEntryLimit(2)
	, m_byDailyResetLimit(1)
	, m_bResetUnlimited(TRUE)
	, m_byMinimumParty(2)
	, m_sResetCard(false)
{
}

bool GLMonsterHunt::Load( std::string strFile )
{
	// Reset all activation-derived data before any early return or failed read.
	m_bEnabled=FALSE;
	m_sDungeonBuffs.Reset();
	m_bResetUnlimited=TRUE;
	m_emState=MONSTER_HUNT_STATE_ENDED;
	m_bDailyPartyMode=FALSE;
	m_sMap=NATIVEID_NULL();
	m_sOutMap=NATIVEID_NULL();
	m_sResetCard=NATIVEID_NULL();
	m_vecSchedule.clear();
	m_sScheduleNext=MONSTER_HUNT_SCHED_NEXT();
	if ( !RANPARAM::bFeatureDungeon || !RANPARAM::bFeatureMonsterHunt ) return true;
	if ( strFile.empty() ) return false;

	std::string strPath = GLOGIC::GetServerPath();
	strPath += strFile;

	CIniLoader cFile;
	cFile.SetUseErrorMsgBox(FALSE);
	if ( !GLDungeonOpenConfig(cFile,strPath) )
	{
		CDebugSet::ToLogFile( "ERROR : GLMonsterHunt::Load(), File Open %s", strFile.c_str() );
		return false;
	}

	BOOL bRequested=FALSE;
	cFile.getflag("EVENT", "ENABLE", 0, 1, bRequested);
	if ( bRequested!=TRUE ) return true;
	m_sDungeonBuffs.Load(cFile);
	cFile.getflag( "EVENT", "EVENT_MAP", 0, 2, m_sMap.wMainID );
	cFile.getflag( "EVENT", "EVENT_MAP", 1, 2, m_sMap.wSubID );
	cFile.getflag( "EVENT", "EVENT_GATE", 0, 1, m_wEntryGate );
	cFile.getflag( "EVENT", "EXIT_MAP", 0, 2, m_sOutMap.wMainID );
	cFile.getflag( "EVENT", "EXIT_MAP", 1, 2, m_sOutMap.wSubID );
	cFile.getflag( "EVENT", "EXIT_GATE", 0, 1, m_wOutGate );
	cFile.getflag( "EVENT", "PLAYER_LIMIT", 0, 1, m_wPlayerLimit );
	cFile.getflag( "EVENT", "LEVEL_REQ", 0, 1, m_wLevelReq );
	cFile.getflag( "EVENT", "DURATION_REGISTER", 0, 1, m_wRegisterTime );
	cFile.getflag( "EVENT", "DURATION_BATTLE", 0, 1, m_wBattleTime );
	cFile.getflag( "EVENT", "ALLOW_REJOIN", 0, 1, m_bAllowRejoin );
	cFile.getflag( "EVENT", "DAILY_PARTY_MODE", 0, 1, m_bDailyPartyMode );
	cFile.getflag( "EVENT", "DAILY_ENTRY_LIMIT", 0, 1, m_byDailyEntryLimit );
	cFile.getflag( "EVENT", "DAILY_RESET_LIMIT", 0, 1, m_byDailyResetLimit );
	cFile.getflag("EVENT","RESET_UNLIMITED",0,1,m_bResetUnlimited);
	m_bResetUnlimited=(m_bResetUnlimited==TRUE);
	cFile.getflag( "EVENT", "MIN_PARTY_MEMBERS", 0, 1, m_byMinimumParty );
	cFile.getflag( "EVENT", "RESET_CARD", 0, 2, m_sResetCard.wMainID );
	cFile.getflag( "EVENT", "RESET_CARD", 1, 2, m_sResetCard.wSubID );

	if ( !m_sMap.IsValidNativeID() || !m_sOutMap.IsValidNativeID() ) return false;
	if ( m_wPlayerLimit < 1 ) m_wPlayerLimit = 1;
	if ( m_wLevelReq < 1 ) m_wLevelReq = 1;
	if ( m_wRegisterTime < 60 ) m_wRegisterTime = 60;
	if ( m_wBattleTime < 60 ) m_wBattleTime = 60;
	if ( m_byDailyEntryLimit < 1 ) m_byDailyEntryLimit = 2;
	// DAILY_RESET_LIMIT=0 disables card resets while preserving normal entries.
	/* 1 enables solo rooms; 2-8 keeps the original party requirement. */
	if ( m_byMinimumParty < 1 ) m_byMinimumParty = 1;
	if ( m_byMinimumParty > 8 ) m_byMinimumParty = 8;

	m_vecSchedule.clear();
	DWORD dwNum = cFile.GetKeySize( "EVENT", "BATTLE_TIME" );
	for ( DWORD i=0; i<dwNum; ++i )
	{
		MONSTER_HUNT_SCHED sched;
		cFile.getflag( i, "EVENT", "BATTLE_TIME", 0, 3, sched.wStartDay );
		cFile.getflag( i, "EVENT", "BATTLE_TIME", 1, 3, sched.wStartHour );
		cFile.getflag( i, "EVENT", "BATTLE_TIME", 2, 3, sched.wStartMinute );
		if ( sched.wStartDay < 1 || sched.wStartDay > 7 ) continue;
		if ( sched.wStartHour >= 24 || sched.wStartMinute >= 60 ) continue;
		m_vecSchedule.push_back( sched );
	}
	std::sort( m_vecSchedule.begin(), m_vecSchedule.end() );
	/* Old scheduled mode remains valid. Daily party mode does not require BATTLE_TIME. */
	if ( !m_bDailyPartyMode && m_vecSchedule.empty() ) return false;
	m_bEnabled=TRUE;
	return true;
}

void GLMonsterHunt::FindScheduleFirst()
{
	m_sScheduleNext = MONSTER_HUNT_SCHED_NEXT();
	if ( !IsEnabled() || m_vecSchedule.empty() ) return;

	CTime timeCur = CTime::GetCurrentTime();
	for ( int minute=0; minute<11000; ++minute )
	{
		for ( size_t i=0; i<m_vecSchedule.size(); ++i )
		{
			const MONSTER_HUNT_SCHED& sched = m_vecSchedule[i];
			if ( sched.wStartDay == (WORD)timeCur.GetDayOfWeek() &&
				sched.wStartHour == (WORD)timeCur.GetHour() &&
				sched.wStartMinute == (WORD)timeCur.GetMinute() )
			{
				m_sScheduleNext.dwIndex = (DWORD)i;
				m_sScheduleNext.sStartSched = sched;
				m_sScheduleNext.CalculateEndTime( m_wRegisterTime, m_wBattleTime );
				return;
			}
		}
		timeCur += CTimeSpan(0, 0, 1, 0);
		Sleep(0);
	}
}

bool GLMonsterHunt::FindScheduleNext()
{
	if ( !IsEnabled() ) return false;
	if ( m_sScheduleNext.dwIndex == MONSTER_HUNT_SCHEDULE_NONE || m_vecSchedule.empty() ) return false;
	DWORD dwIndex = m_sScheduleNext.dwIndex + 1;
	if ( dwIndex >= (DWORD)m_vecSchedule.size() ) dwIndex = 0;
	m_sScheduleNext.dwIndex = dwIndex;
	m_sScheduleNext.sStartSched = m_vecSchedule[dwIndex];
	m_sScheduleNext.CalculateEndTime( m_wRegisterTime, m_wBattleTime );
	return true;
}
