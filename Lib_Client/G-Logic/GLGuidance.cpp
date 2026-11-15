#include "StdAfx.h"

#include <algorithm>
//#include <strstream>
#include "GLDefine.h"
//#include "gltexfile.h"
#include "IniLoader.h"
#include "GLGuildEventRanking.h"
#include "GLOGIC.h"
#include "GLGuidance.h"

#include "dbactionlogic.h"
#include "GLLandMan.h"
#include "GLGaeaServer.h"
#include "GLAgentServer.h"
#include "GLChar.h"
#include "GLCrow.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

/////////////////////////////////////////////////////////////////////////////
// LG-7 CWRanking
/*8-29-23, War Ranking System reworked - ufdev*/
BOOL SortByKill(const SCW_RANKING& L_Rank, const SCW_RANKING& R_Rank)
{
	return L_Rank.wKill > R_Rank.wKill;
}
BOOL SortByResu(const SCW_RANKING& L_Rank, const SCW_RANKING& R_Rank)
{
	return L_Rank.wResu > R_Rank.wResu;
}
/////////////////////////////////////////////////////////////////////////////

GLGuidance::GLGuidance () :
	m_dwID(UINT_MAX),
	m_dwClubMap(0),
	m_dwCLubMapGate(0),
	m_dwClubHallMap(0),

	m_fItemDropRate(0),
	m_fDefaultCommissionPer(5),

	m_dwGuidanceClub(CLUB_NULL),
	m_fCommissionPercent(0.0f),

	m_dwBattleTime(3600),

	m_bNewCommission(false),
	m_fCommissionTimer(0.0f),
	m_fNewCommissionPercent(0.0f),

	m_bNotifyOneHour(false),
	m_bNotifyHalfHour(false),
	m_bNotify10MinHour(false),
	
	m_bBattle(false),
	m_dwBattleOrder(0),
	m_dwLastBattleDay(0),
	m_dwLastBattleOrder(UINT_MAX),
	m_fBattleTimer(0.0f),
	m_bGuildScoreRound(FALSE),
	m_ullGuildScoreEventKey(0),

	m_dwCERTIFY_CHARID(0),
	m_dwCERTIFY_NPCID(0),
	m_fCERTIFY_TIMER(0),
	m_vCERTIFY_POS(0,0,0),

	m_bBattleEndCheck(false),
	m_fCHECK_TIMER(0.0f),
	m_fCHECK_TIME(0.0f)

	/////////////////////////////////////////////////////////////////////////////
	// LG-7 CWRanking
	, m_fCWRankingUpdate(0.0f)
	/////////////////////////////////////////////////////////////////////////////
{
	/*clubwar map lock, Juver, 2017/06/27 */
	for( int i=0; i<MAX_MAP_LOCK; ++i )
	{
		m_dwMapLock[i] = NATIVEID_NULL().dwID;
	}
}

GLGuidance& GLGuidance::operator= ( const GLGuidance& value )
{
	m_dwID = value.m_dwID;
	m_strName = value.m_strName;
	m_vecMaps = value.m_vecMaps;

	m_dwClubMap = value.m_dwClubMap;
	m_dwCLubMapGate = value.m_dwCLubMapGate;
	m_dwClubHallMap = value.m_dwClubHallMap;

	m_dwBattleTime = value.m_dwBattleTime;

	for ( int i=0; i<MAX_TIME; ++i )
		m_sTIME[i] = value.m_sTIME[i];

	m_vecAwardMob.clear();
	for ( size_t n=0; n<value.m_vecAwardMob.size(); ++n )
	{
		m_vecAwardMob.push_back( value.m_vecAwardMob[n] );
	}
	
	m_fItemDropRate = value.m_fItemDropRate;
	m_fDefaultCommissionPer = value.m_fDefaultCommissionPer;

	m_dwGuidanceClub = value.m_dwGuidanceClub;
	m_fCommissionPercent = value.m_fCommissionPercent;

	m_bNewCommission = value.m_bNewCommission;
	m_fCommissionTimer = value.m_fCommissionTimer;
	m_fNewCommissionPercent = value.m_fNewCommissionPercent;

	m_bNotifyOneHour = value.m_bNotifyOneHour;
	m_bNotifyHalfHour = value.m_bNotifyHalfHour;
	m_bNotify10MinHour = value.m_bNotify10MinHour;

	m_bBattle = value.m_bBattle;
	m_dwLastBattleDay = value.m_dwLastBattleDay;
	m_dwLastBattleOrder = value.m_dwLastBattleOrder;
	m_fBattleTimer = value.m_fBattleTimer;
	m_sGuildScoreSchedule = value.m_sGuildScoreSchedule;
	m_bGuildScoreRound = value.m_bGuildScoreRound;
	m_ullGuildScoreEventKey = value.m_ullGuildScoreEventKey;

	m_dwCERTIFY_CHARID = value.m_dwCERTIFY_CHARID;
	m_dwCERTIFY_NPCID = value.m_dwCERTIFY_NPCID;
	m_fCERTIFY_TIMER = value.m_fCERTIFY_TIMER;
	m_vCERTIFY_POS = value.m_vCERTIFY_POS;

	m_bBattleEndCheck = value.m_bBattleEndCheck;
	m_fCHECK_TIMER = value.m_fCHECK_TIMER;
	m_fCHECK_TIME = value.m_fCHECK_TIME;

	/*clubwar map lock, Juver, 2017/06/27 */
	for( int i=0; i<MAX_MAP_LOCK; ++i )
	{
		m_dwMapLock[i] = value.m_dwMapLock[i];
	}

	/////////////////////////////////////////////////////////////////////////////
	// LG-7 CWRanking
	/*8-29-23, War Ranking System reworked - ufdev*/
	m_mapCWRanking		= value.m_mapCWRanking;
	m_vecCWRanking		= value.m_vecCWRanking;
	m_sCWRankingReward		= value.m_sCWRankingReward;
	m_sCWGuildRankingReward	= value.m_sCWGuildRankingReward;	/*ufdev reward guild war*/
	m_fCWRankingUpdate		= value.m_fCWRankingUpdate;

	m_mapClubRanking	= value.m_mapClubRanking;
	m_vecClubRanking	= value.m_vecClubRanking;

	m_mapCWResuRanking	= value.m_mapCWResuRanking;
	m_vecCWResuRanking	= value.m_vecCWResuRanking;
	/////////////////////////////////////////////////////////////////////////////

	return *this;
}

bool GLGuidance::Load ( std::string strFile )
{
	if( strFile.empty() )	return FALSE;

	std::string strPath;
	strPath = GLOGIC::GetServerPath ();
	strPath += strFile;

	CIniLoader cFILE;

	if( GLOGIC::bGLOGIC_ZIPFILE )
		cFILE.SetZipFile( GLOGIC::strGLOGIC_SERVER_ZIPFILE );

	if( !cFILE.open ( strPath, true ) )
	{
		CDebugSet::ToLogFile ( "ERROR : GLGuidance::Load(), File Open %s", strFile.c_str() );
		return false;
	}

	m_sGuildScoreSchedule.Load( cFILE, "GUILD_EVENT_SCORE" );
	
	cFILE.getflag( "GUIDANCE", "ID", 0, 1, m_dwID );
	cFILE.getflag( "GUIDANCE", "NAME", 0, 1, m_strName );

	SNATIVEID nidMAP;
	cFILE.getflag( "GUIDANCE", "CLUB_MAP", 0, 2, nidMAP.wMainID );
	cFILE.getflag( "GUIDANCE", "CLUB_MAP", 1, 2, nidMAP.wSubID );
	m_dwClubMap = nidMAP.dwID;

	cFILE.getflag( "GUIDANCE", "CLUB_GATE", 0, 1, m_dwCLubMapGate );

	cFILE.getflag( "GUIDANCE", "CLUB_HALL_MAP", 0, 2, nidMAP.wMainID );
	cFILE.getflag( "GUIDANCE", "CLUB_HALL_MAP", 1, 2, nidMAP.wSubID );
	m_dwClubHallMap = nidMAP.dwID;

	cFILE.getflag( "GUIDANCE", "COMMISSION", 0, 1, m_fCommissionPercent );
	cFILE.getflag( "GUIDANCE", "ITEM_DROPRATE", 0, 1, m_fItemDropRate );

	DWORD dwNUM = cFILE.GetKeySize( "GUIDANCE", "BATTLE_TIME" );
	if( dwNUM > MAX_TIME )
	{
		CDebugSet::ToLogFile( "ERROR : GLGuidance::Load(), %s, It was wrong size of BATTLE_TIME", strFile.c_str() );
		return false;
	}

	for( DWORD i=0; i<dwNUM; ++i )
	{
		cFILE.getflag( i, "GUIDANCE", "BATTLE_TIME", 0, 3, m_sTIME[i].dwWeekDay );
		cFILE.getflag( i, "GUIDANCE", "BATTLE_TIME", 1, 3, m_sTIME[i].dwStartTime );
		cFILE.getflag( i, "GUIDANCE", "BATTLE_TIME", 2, 3, m_sTIME[i].dwStartMinute );
		if ( m_sTIME[i].dwWeekDay < 1 || m_sTIME[i].dwWeekDay > 7 ||
			 m_sTIME[i].dwStartTime > 23 || m_sTIME[i].dwStartMinute > 59 )
		{
			CDebugSet::ToLogFile( "ERROR : GLGuidance::Load(), %s, invalid BATTLE_TIME[%u]", strFile.c_str(), i );
			return false;
		}
		m_sTIME[i].bSpecial = false;
	}

	/*clubwar map lock, Juver, 2017/06/27 */
	DWORD dwnummaplock = cFILE.GetKeySize( "GUIDANCE", "MAP_LOCK" );
	for( DWORD i=0; i<dwnummaplock; ++i )
	{
		SNATIVEID sidmaplock;
		cFILE.getflag( i, "GUIDANCE", "MAP_LOCK", 0, 2, sidmaplock.wMainID );
		cFILE.getflag( i, "GUIDANCE", "MAP_LOCK", 1, 2, sidmaplock.wSubID );

		if ( i >= MAX_MAP_LOCK )	continue;
		m_dwMapLock[i] = sidmaplock.dwID;
	}


	cFILE.getflag( "GUIDANCE", "BATTLE_THE_TIME", 0, 1, m_dwBattleTime );

	m_vecMaps.clear ();

	dwNUM = cFILE.GetKeySize( "GUIDANCE", "GUIDANCE_MAP" );
	for ( DWORD i=0; i<dwNUM; ++i )
	{
		cFILE.getflag( i, "GUIDANCE", "GUIDANCE_MAP", 0, 2, nidMAP.wMainID );
		cFILE.getflag( i, "GUIDANCE", "GUIDANCE_MAP", 1, 2, nidMAP.wSubID );

		m_vecMaps.push_back ( nidMAP.dwID );
	}

	m_vecAwardMob.clear();

	dwNUM = cFILE.GetKeySize( "GUIDANCE", "AWARD_MOB" );
	for ( DWORD i=0; i<dwNUM; ++i )
	{
		SAWARD_MOB sAwardMob;

		cFILE.getflag( i, "GUIDANCE", "AWARD_MOB", 0, 4, sAwardMob.nidGenMob.wMainID );
		cFILE.getflag( i, "GUIDANCE", "AWARD_MOB", 1, 4, sAwardMob.nidGenMob.wSubID );
		cFILE.getflag( i, "GUIDANCE", "AWARD_MOB", 2, 4, sAwardMob.wGenPosX );
		cFILE.getflag( i, "GUIDANCE", "AWARD_MOB", 3, 4, sAwardMob.wGenPosY );

		m_vecAwardMob.push_back( sAwardMob );
	}

	/////////////////////////////////////////////////////////////////////////////
	// LG-7 CWRanking
	cFILE.getflag("GUIDANCE", "AWARD_ITEM_1", 0, 2, m_sCWRankingReward.sReward_[0].wMainID);
	cFILE.getflag("GUIDANCE", "AWARD_ITEM_1", 1, 2, m_sCWRankingReward.sReward_[0].wSubID);

	cFILE.getflag("GUIDANCE", "AWARD_ITEM_2", 0, 2, m_sCWRankingReward.sReward_[1].wMainID);
	cFILE.getflag("GUIDANCE", "AWARD_ITEM_2", 1, 2, m_sCWRankingReward.sReward_[1].wSubID);

	cFILE.getflag("GUIDANCE", "AWARD_ITEM_3", 0, 2, m_sCWRankingReward.sReward_[2].wMainID);
	cFILE.getflag("GUIDANCE", "AWARD_ITEM_3", 1, 2, m_sCWRankingReward.sReward_[2].wSubID);

	cFILE.getflag("GUIDANCE", "AWARD_ITEM_4", 0, 2, m_sCWRankingReward.sReward_[3].wMainID);
	cFILE.getflag("GUIDANCE", "AWARD_ITEM_4", 1, 2, m_sCWRankingReward.sReward_[3].wSubID);

	cFILE.getflag("GUIDANCE", "AWARD_ITEM_5", 0, 2, m_sCWRankingReward.sReward_[4].wMainID);
	cFILE.getflag("GUIDANCE", "AWARD_ITEM_5", 1, 2, m_sCWRankingReward.sReward_[4].wSubID);

	cFILE.getflag("GUIDANCE", "AWARD_ITEM_6", 0, 2, m_sCWRankingReward.sReward_[5].wMainID);
	cFILE.getflag("GUIDANCE", "AWARD_ITEM_6", 1, 2, m_sCWRankingReward.sReward_[5].wSubID);

	cFILE.getflag("GUIDANCE", "AWARD_ITEM_7", 0, 2, m_sCWRankingReward.sReward_[6].wMainID);
	cFILE.getflag("GUIDANCE", "AWARD_ITEM_7", 1, 2, m_sCWRankingReward.sReward_[6].wSubID);

	cFILE.getflag("GUIDANCE", "AWARD_ITEM_8", 0, 2, m_sCWRankingReward.sReward_[7].wMainID);
	cFILE.getflag("GUIDANCE", "AWARD_ITEM_8", 1, 2, m_sCWRankingReward.sReward_[7].wSubID);

	cFILE.getflag("GUIDANCE", "AWARD_ITEM_9", 0, 2, m_sCWRankingReward.sReward_[8].wMainID);
	cFILE.getflag("GUIDANCE", "AWARD_ITEM_9", 1, 2, m_sCWRankingReward.sReward_[8].wSubID);

	cFILE.getflag("GUIDANCE", "AWARD_ITEM_10", 0, 2, m_sCWRankingReward.sReward_[9].wMainID);
	cFILE.getflag("GUIDANCE", "AWARD_ITEM_10", 1, 2, m_sCWRankingReward.sReward_[9].wSubID);

	/*ufdev reward guild war*/
	cFILE.getflag("GUIDANCE", "GUILD_ITEM_1", 0, 2, m_sCWGuildRankingReward.sReward_[0].wMainID);
	cFILE.getflag("GUIDANCE", "GUILD_ITEM_1", 1, 2, m_sCWGuildRankingReward.sReward_[0].wSubID);

	cFILE.getflag("GUIDANCE", "GUILD_ITEM_2", 0, 2, m_sCWGuildRankingReward.sReward_[1].wMainID);
	cFILE.getflag("GUIDANCE", "GUILD_ITEM_2", 1, 2, m_sCWGuildRankingReward.sReward_[1].wSubID);

	cFILE.getflag("GUIDANCE", "GUILD_ITEM_3", 0, 2, m_sCWGuildRankingReward.sReward_[2].wMainID);
	cFILE.getflag("GUIDANCE", "GUILD_ITEM_3", 1, 2, m_sCWGuildRankingReward.sReward_[2].wSubID);

	cFILE.getflag("GUIDANCE", "GUILD_ITEM_4", 0, 2, m_sCWGuildRankingReward.sReward_[3].wMainID);
	cFILE.getflag("GUIDANCE", "GUILD_ITEM_4", 1, 2, m_sCWGuildRankingReward.sReward_[3].wSubID);

	cFILE.getflag("GUIDANCE", "GUILD_ITEM_5", 0, 2, m_sCWGuildRankingReward.sReward_[4].wMainID);
	cFILE.getflag("GUIDANCE", "GUILD_ITEM_5", 1, 2, m_sCWGuildRankingReward.sReward_[4].wSubID);

	cFILE.getflag("GUIDANCE", "GUILD_ITEM_6", 0, 2, m_sCWGuildRankingReward.sReward_[5].wMainID);
	cFILE.getflag("GUIDANCE", "GUILD_ITEM_6", 1, 2, m_sCWGuildRankingReward.sReward_[5].wSubID);

	cFILE.getflag("GUIDANCE", "GUILD_ITEM_7", 0, 2, m_sCWGuildRankingReward.sReward_[6].wMainID);
	cFILE.getflag("GUIDANCE", "GUILD_ITEM_7", 1, 2, m_sCWGuildRankingReward.sReward_[6].wSubID);

	cFILE.getflag("GUIDANCE", "GUILD_ITEM_8", 0, 2, m_sCWGuildRankingReward.sReward_[7].wMainID);
	cFILE.getflag("GUIDANCE", "GUILD_ITEM_8", 1, 2, m_sCWGuildRankingReward.sReward_[7].wSubID);

	cFILE.getflag("GUIDANCE", "GUILD_ITEM_9", 0, 2, m_sCWGuildRankingReward.sReward_[8].wMainID);
	cFILE.getflag("GUIDANCE", "GUILD_ITEM_9", 1, 2, m_sCWGuildRankingReward.sReward_[8].wSubID);

	cFILE.getflag("GUIDANCE", "GUILD_ITEM_10", 0, 2, m_sCWGuildRankingReward.sReward_[9].wMainID);
	cFILE.getflag("GUIDANCE", "GUILD_ITEM_10", 1, 2, m_sCWGuildRankingReward.sReward_[9].wSubID);
	/////////////////////////////////////////////////////////////////////////////

	return true;
}

bool GLGuidance::IsNewCommission ()
{
	return m_bNewCommission;
}

bool GLGuidance::IsGuidClub ( DWORD dwClubID )
{
	if ( m_dwGuidanceClub==CLUB_NULL )
	{
		return false;
	}

	if (m_dwGuidanceClub==dwClubID)
	{
		return true;
	}
	else
	{
		return false;
	}
}

bool GLGuidance::IsBattle ()
{
	return m_bBattle;
}

DWORD GLGuidance::IsBattleWeekDay ( int nDayOfWeek, DWORD dwDateKey, int nHour, int nMinute )
{
	if ( IsBattle() ) return UINT_MAX;

	for ( DWORD i=0; i<MAX_TIME; ++i )
	{
		const SBATTLE_TIME& schedule = m_sTIME[i];
		if ( schedule.dwWeekDay != (DWORD)nDayOfWeek ) continue;
		if ( schedule.dwStartTime != (DWORD)nHour ) continue;
		if ( schedule.dwStartMinute != (DWORD)nMinute ) continue;
		if ( m_dwLastBattleDay == dwDateKey && m_dwLastBattleOrder == i ) continue;
		return i;
	}
	return UINT_MAX;
}

void GLGuidance::UpdateBattleDay ( DWORD dwDateKey, DWORD dwORDER )
{
	m_dwLastBattleDay = dwDateKey;
	m_dwLastBattleOrder = dwORDER;
}
void GLGuidance::UpdateNotifyBattle ( DWORD dwORDER, int nHour, int nMinute )
{
	if ( dwORDER>=MAX_TIME ) return;
	const SBATTLE_TIME& schedule = m_sTIME[dwORDER];
	if ( schedule.dwWeekDay < 1 || schedule.dwWeekDay > 7 ) return;

	const int nNow = nHour*60 + nMinute;
	const int nStart = (int)schedule.dwStartTime*60 + (int)schedule.dwStartMinute;
	const int nRemain = nStart - nNow;
	bool* pFlag = NULL;
	if ( nRemain == 60 ) pFlag = &m_bNotifyOneHour;
	else if ( nRemain == 30 ) pFlag = &m_bNotifyHalfHour;
	else if ( nRemain == 10 ) pFlag = &m_bNotify10MinHour;
	if ( !pFlag || *pFlag ) return;

	*pFlag = true;
	GLMSG::SNET_CLUB_BATTLE_START_BRD NetMsgBrd;
	NetMsgBrd.nTIME = nRemain;
	NetMsgBrd.m_bSpecial = schedule.bSpecial;
	StringCchCopy ( NetMsgBrd.szName, GLMSG::SNET_CLUB_BATTLE_START_BRD::TEXT_LEN, m_strName.c_str() );
	GLAgentServer::GetInstance().SENDTOALLCLIENT ( &NetMsgBrd );
}
void GLGuidance::UpdateCommission ( float fElaps )
{
	m_fCommissionTimer += fElaps;
	
	if ( m_fCommissionTimer > 600.0f )
	{
		//	Note :  .
		ChangeCommission ( m_fNewCommissionPercent );

		//	Note :   ?? ?.
		GLMSG::SNET_CLUB_GUID_COMMISSION_FLD NetMsgCommissionFld;
		NetMsgCommissionFld.dwID = m_dwID;
		NetMsgCommissionFld.fCommission = m_fCommissionPercent;
		GLAgentServer::GetInstance().SENDTOALLCHANNEL ( &NetMsgCommissionFld );

		//	Note : ???? ?.
		GLMSG::SNET_CLUB_GUID_COMMISSION_BRD NetMsgBrd;
		NetMsgBrd.fCommission = m_fCommissionPercent;

		std::vector<DWORD>::size_type nSize = m_vecMaps.size();
		for ( std::vector<DWORD>::size_type i=0; i<nSize; ++i )
		{
			SNATIVEID nidMAP = (m_vecMaps[i]);
			GLAGLandMan *pLand = GLAgentServer::GetInstance().GetByMapID ( nidMAP );
			if ( !pLand )	continue;

			pLand->SENDTOALLCLIENT ( &NetMsgBrd );
		}

		//	Note : .
		m_bNewCommission = false;
		m_fCommissionTimer = 0;
		m_fNewCommissionPercent = 0;
	}
}

// ?  ?.
void GLGuidance::DoBattleStart ( DWORD dwORDER, int nDay )
{
	//	Note :  ï¿½ï¿½?.
	m_bBattle = true;
	m_dwBattleOrder = dwORDER;

	UpdateBattleDay ( (DWORD)nDay, dwORDER );

	//	Note :  ?  ?? ?.
	//
	GLMSG::SNET_CLUB_CERTIFIED_FLD NetMsgGuidFld;
	NetMsgGuidFld.dwID = m_dwID;
	NetMsgGuidFld.dwCLUBID = m_dwGuidanceClub;
	GLAgentServer::GetInstance().SENDTOALLCHANNEL ( &NetMsgGuidFld );

	//	Note :   ?? ?.
	GLMSG::SNET_CLUB_GUID_COMMISSION_FLD NetMsgCommissionFld;
	NetMsgCommissionFld.dwID = m_dwID;
	NetMsgCommissionFld.fCommission = m_fCommissionPercent;
	GLAgentServer::GetInstance().SENDTOALLCHANNEL ( &NetMsgCommissionFld );

	//	Note : ???? ?.
	GLMSG::SNET_CLUB_GUID_COMMISSION_BRD NetMsgCmBrd;
	NetMsgCmBrd.fCommission = m_fCommissionPercent;

	std::vector<DWORD>::size_type nSize = m_vecMaps.size();
	for ( std::vector<DWORD>::size_type i=0; i<nSize; ++i )
	{
		SNATIVEID nidMAP = (m_vecMaps[i]);
		GLAGLandMan *pLand = GLAgentServer::GetInstance().GetByMapID ( nidMAP );
		if ( !pLand )	continue;

		pLand->SENDTOALLCLIENT ( &NetMsgCmBrd );
	}

	//	Note :   ?.
	GLMSG::SNET_CLUB_BATTLE_START_FLD NetMsgFld;
	NetMsgFld.dwID = m_dwID;
	GLAgentServer::GetInstance().SENDTOCHANNEL ( &NetMsgFld, 0 );

	//	Note :  ??? ?.
	GLMSG::SNET_CLUB_BATTLE_START_BRD NetMsgBrd;
	NetMsgBrd.nTIME = 0;
	/*dmk14 cw special*/
	NetMsgBrd.m_bSpecial = m_sTIME[ dwORDER ].bSpecial;
	StringCchCopy ( NetMsgBrd.szName, GLMSG::SNET_CLUB_BATTLE_START_BRD::TEXT_LEN, m_strName.c_str() );
	GLAgentServer::GetInstance().SENDTOALLCLIENT ( &NetMsgBrd );


	/*clubwar map lock, Juver, 2017/06/27 */
	//lock maps at event start (agent server)
	for( int i=0; i<GLGuidance::MAX_MAP_LOCK; ++i )
	{
		SNATIVEID nidmap ( m_dwMapLock[i] );
		GLAGLandMan* pLandMan = GLAgentServer::GetInstance().GetByMapID( nidmap );
		if ( pLandMan )
			pLandMan->m_bClubWarLock = true;
	}
}
/*Announce topranking */
void GLGuidance::CaptureOccupyPhase( int nPhase )
{
	if ( nPhase < 0 || nPhase >= 4 || m_bOccupyCaptured[nPhase] ) return;
	m_bOccupyCaptured[nPhase] = TRUE;
	m_dwOccupyClub[nPhase] = m_dwGuidanceClub;
	// Broadcast the same owner snapshot used for occupation scoring.
	GLCLUB* pOwner = GLGaeaServer::GetInstance().GetClubMan().GetClub( m_dwOccupyClub[nPhase] );
	GLMSG::SNET_CLUB_BATTLE_PHASE_BRD NetMsgPhase;
	NetMsgPhase.wPhase = (WORD)(nPhase + 1);
	NetMsgPhase.wRemainMin = (WORD)((3 - nPhase) * 15);
	StringCchCopy( NetMsgPhase.szClubName, CHAR_SZNAME, pOwner ? pOwner->m_szName : "-" );
	GLGaeaServer::GetInstance().SENDTOALLCLIENT( &NetMsgPhase );
	CDebugSet::ToFileWithTime( "_guild_event_score.txt",
		"ClubWar phase broadcast guidance:%u phase:%d owner:%u name:%s",
		m_dwID, nPhase+1, m_dwOccupyClub[nPhase], NetMsgPhase.szClubName );
	CDebugSet::ToFileWithTime( "_guild_event_score.txt",
		"ClubWar phase:%d owner:%u", nPhase+1, m_dwOccupyClub[nPhase] );
}

void GLGuidance::AnnounceClubRanking()
{
	std::map<DWORD,int> mapOccupy;
	for ( int nPhase=0; nPhase<4; ++nPhase )
	{
		if ( m_bOccupyCaptured[nPhase] && m_dwOccupyClub[nPhase] != CLUB_NULL )
			mapOccupy[m_dwOccupyClub[nPhase]]++;
	}

	GLMSG::SNET_SERVER_GENERALCHAT NetMsgHeader;
	NetMsgHeader.SETTEXT( "\x3D\x3D\x3D\x3D\x3D\x3D\x20\xCD\xD1\xB9\xB4\xD1\xBA\xA1\xD4\xC5\xB4\xEC\x20\xA4\xC5\xD1\xBA\xC7\xCD\xC3\xEC\x20\x3D\x3D\x3D\x3D\x3D\x3D" );
	NetMsgHeader.bNotify = true;
	NetMsgHeader.iColor = 6;
	GLGaeaServer::GetInstance().SENDTOALLCLIENT( &NetMsgHeader );

	for ( size_t i=0; i<m_vecClubRanking.size(); ++i )
	{
		const SCW_RANKING& clubRank = m_vecClubRanking[i];
		const int nRank = (int)i + 1;
		const int nKillPointHalf = GuildEventRankPointHalf( nRank );
		const int nOccupyCount = mapOccupy[clubRank.dwCharID];
		const int nOccupyPointHalf = nOccupyCount * m_sGuildScoreSchedule.m_nOccupyPointHalf;
		const int nRoundPointHalf = nKillPointHalf + nOccupyPointHalf;
		CString strLine;

		if ( m_bGuildScoreRound && clubRank.wKill >= m_sGuildScoreSchedule.m_dwMinKills && nRoundPointHalf > 0 )
		{
			GLDBMan* pDBMan = GLGaeaServer::GetInstance().GetDBMan();
			int nDbRank = nRank <= 10 ? nRank : 0;
			int nTotalHalf = pDBMan ? pDBMan->AddGuildEventScore(
				GUILD_EVENT_SCORE_CLUB_WAR, m_ullGuildScoreEventKey, clubRank.dwCharID,
				nDbRank, nRoundPointHalf, clubRank.wKill, clubRank.wDead ) : -1;
			CDebugSet::ToFileWithTime( "_guild_event_score.txt",
				"ClubWar key:%I64u rank:%d club:%u killHalf:%d occupy:%d occupyHalf:%d roundHalf:%d totalHalf:%d kill:%u death:%u",
				m_ullGuildScoreEventKey,nRank,clubRank.dwCharID,nKillPointHalf,nOccupyCount,
				nOccupyPointHalf,nRoundPointHalf,nTotalHalf,clubRank.wKill,clubRank.wDead );
			if ( i < 10 )
				strLine.Format( _T("\xCD\xD1\xB9\xB4\xD1\xBA\x20\x25\x64\x3A\x20\x25\x73\x20\x7C\x20\xA6\xE8\xD2\x20\x2B\x25\x64\x2E\x25\x64\x20\x7C\x20\xC2\xD6\xB4\x20\x25\x64\x2F\x34\x20\x2B\x25\x64\x2E\x25\x64\x20\x7C\x20\xC3\xCD\xBA\xB9\xD5\xE9\x20\x2B\x25\x64\x2E\x25\x64\x20\x7C\x20\xCA\xD0\xCA\xC1\x20\x25\x64\x2E\x25\x64\x20\x7C\x20\xA6\xE8\xD2\x2F\xB5\xD2\xC2\x20\x25\x75\x2F\x25\x75"),
					nRank,clubRank.szChaName,nKillPointHalf/2,(nKillPointHalf%2)*5,nOccupyCount,
					nOccupyPointHalf/2,(nOccupyPointHalf%2)*5,nRoundPointHalf/2,(nRoundPointHalf%2)*5,
					nTotalHalf/2,(nTotalHalf%2)*5,clubRank.wKill,clubRank.wDead );
		}
		else if ( i < 10 )
		{
			strLine.Format( _T("\xCD\xD1\xB9\xB4\xD1\xBA\x20\x25\x64\x3A\x20\x25\x73\x20\x7C\x20\xA6\xE8\xD2\x20\x25\x75\x2F\x25\x75\x20\x7C\x20\xC2\xD6\xB4\x20\x25\x64\x2F\x34\x20\x7C\x20\xE4\xC1\xE8\xBC\xE8\xD2\xB9\xE0\xA1\xB3\xB1\xEC\xCA\xD0\xCA\xC1\xA4\xD0\xE1\xB9\xB9"),
				nRank,clubRank.szChaName,clubRank.wKill,m_sGuildScoreSchedule.m_dwMinKills,nOccupyCount );
		}

		if ( i < 10 )
		{
			GLMSG::SNET_SERVER_GENERALCHAT NetMsg;
			NetMsg.SETTEXT( strLine.GetString() ); NetMsg.bNotify=true; NetMsg.iColor = 6;
			GLGaeaServer::GetInstance().SENDTOALLCLIENT( &NetMsg );
		}
	}
}

void GLGuidance::DoBattleEnd()
{
	// Preserve the finishing round before resetting its order; invalid orders are ordinary rounds.
	const bool bSpecial = (m_dwBattleOrder < MAX_TIME) ? m_sTIME[m_dwBattleOrder].bSpecial : false;

	//	Note :  .
	m_bBattle = (false);
	m_dwBattleOrder = UINT_MAX;

	m_bNotifyOneHour = (false);
	m_bNotifyHalfHour = (false);
	m_bNotify10MinHour = (false);
	m_fBattleTimer = 0.0f;

	//	Note :  ? ?.
	//
	GLCLUB *pCLUB = GLAgentServer::GetInstance().GetClubMan().GetClub(m_dwGuidanceClub);

	std::string strClubName;
	if ( pCLUB )	strClubName = pCLUB->m_szName;

	//	Note :  ? ?.
	GLMSG::SNET_CLUB_BATTLE_END_FLD NetMsgFld;
	NetMsgFld.dwID = m_dwID;
	GLAgentServer::GetInstance().SENDTOCHANNEL ( &NetMsgFld, 0 );

	//	Note :  ??? ?.
	GLMSG::SNET_CLUB_BATTLE_END_BRD NetMsgBrd;
	StringCchCopy ( NetMsgBrd.szName, GLMSG::SNET_CLUB_BATTLE_END_BRD::TEXT_LEN, m_strName.c_str() );
	StringCchCopy ( NetMsgBrd.szClubName, CHAR_SZNAME, strClubName.c_str() );
	NetMsgBrd.bSpecial = bSpecial;
	GLAgentServer::GetInstance().SENDTOALLCLIENT ( &NetMsgBrd );


	/*clubwar map lock, Juver, 2017/06/27 */
	//unlock maps at event end (agent server)
	for( int i=0; i<GLGuidance::MAX_MAP_LOCK; ++i )
	{
		SNATIVEID nidmap ( m_dwMapLock[i] );
		GLAGLandMan* pLandMan = GLAgentServer::GetInstance().GetByMapID( nidmap );
		if ( pLandMan )
			pLandMan->m_bClubWarLock = false;
	}

	m_dwBattleOrder = UINT_MAX;
}

void GLGuidance::DoCertifyEnd()
{
	m_dwCERTIFY_CHARID = 0;
	m_dwCERTIFY_NPCID = 0;
	m_fCERTIFY_TIMER = 0.0f;
	m_vCERTIFY_POS = D3DXVECTOR3(0,0,0);
}

void GLGuidance::CheckExtraGuild ( float fElaps )
{
	m_fCHECK_TIMER += fElaps;
	if ( m_fCHECK_TIMER > m_fCHECK_TIME )
	{
		if ( m_fCHECK_TIME >= 30.0f )
		{
			m_bBattleEndCheck = false;
			m_fCHECK_TIMER = 0.0f;
		}
		GLLandMan *pLandMan = GLGaeaServer::GetInstance().GetByMapID ( m_dwClubMap );
		if ( pLandMan )
		{
			/*multi-gate system*/
			pLandMan->DoGateOutPCAll ( m_dwGuidanceClub, m_dwCLubMapGate, DxLandGate::DEFAULT_GATE_OUT_INDEX );

		}
		m_fCHECK_TIME += 10.0f;
	}
}

bool GLGuidance::ChangeCommission ( float fRate )
{
	if ( 0 > fRate )								fRate = 0.0f;
	if ( GLCONST_CHAR::fMAX_COMMISSION < fRate )	fRate = GLCONST_CHAR::fMAX_COMMISSION;

	m_fCommissionPercent = fRate;

	//	Note : DB ï¿½ï¿½ ?.
	CSetClubRegion *pDbAction = new CSetClubRegion ( m_dwID, m_dwGuidanceClub, m_fCommissionPercent );
	GLAgentServer::GetInstance().GetDBMan()->AddJob ( pDbAction );

	return true;
}
/*PVP command - juver 16-6-2025*/
void GLGuidanceAgentMan::ControlPVP ( bool bStart )
{
	for ( GUIDANCE_VEC::size_type i=0; i<m_vecGuidance.size(); ++i )
	{
		GLGuidance &sGuidance = m_vecGuidance[i];
		if ( bStart )
		{
			if ( !sGuidance.IsBattle() )
			{
				CTime cCurTime = CTime::GetCurrentTime();
				int nDay = cCurTime.GetDay ();
				DWORD dwDateKey = (DWORD)(cCurTime.GetYear()*10000 + cCurTime.GetMonth()*100 + nDay);

				// Manual /pvp cw must not consume a scheduled Club War slot.
				DWORD dwScheduledLastDay = sGuidance.m_dwLastBattleDay;
				DWORD dwScheduledLastOrder = sGuidance.m_dwLastBattleOrder;
				sGuidance.DoBattleStart ( 0, (int)dwDateKey );
				sGuidance.m_dwLastBattleDay = dwScheduledLastDay;
				sGuidance.m_dwLastBattleOrder = dwScheduledLastOrder;
				m_fRemainTimer = (float)m_vecGuidance[0].m_dwBattleTime;
				m_fTimer = 0.0f;
				m_bPhase45 = false;
				m_bPhase30 = false;
				m_bPhase15 = false;
				m_bPhase0  = false;
			}
		}
		else
		{
			if ( sGuidance.IsBattle() )
			{
				sGuidance.DoBattleEnd();
			}
		}
	}
}
bool GLGuidance::ChangeGuidClub ( DWORD dwClubID )
{
	m_dwGuidanceClub = dwClubID;
	m_fCommissionPercent = m_fDefaultCommissionPer;

	//	Note : DB ï¿½ï¿½ ?.
	CSetClubRegion *pDbAction = new CSetClubRegion ( m_dwID, m_dwGuidanceClub, m_fCommissionPercent );
	GLAgentServer::GetInstance().GetDBMan()->AddJob ( pDbAction );

	return true;
}

/////////////////////////////////////////////////////////////////////////////
// LG-7 CWRanking
/*8-29-23, War Ranking System reworked - ufdev*/
void GLGuidance::AddCWRanking(DWORD dwKillID, DWORD dwDeathID)
{
	MAP_CW_RANKING_ITER iter_find; 

	iter_find = m_mapCWRanking.find(dwKillID);
	if (iter_find != m_mapCWRanking.end())
	{
		(*iter_find).second.wKill++;
	}
	else
	{
		PGLCHAR pChar = GLGaeaServer::GetInstance().GetCharID(dwKillID);
		if (pChar)
		{
			SCW_RANKING sCWRanking;
			sCWRanking.dwCharID = dwKillID;
			sCWRanking.wKill++;

			GLClubMan& cClubMan	= GLGaeaServer::GetInstance().GetClubMan();
			GLCLUB* pCLUB		= cClubMan.GetClub(pChar->m_dwGuild);
			if ( pCLUB )
			{
				sCWRanking.wGuNum = pCLUB->m_dwID;
				sCWRanking.wGuMarkVer = pCLUB->m_dwMarkVER;
			}
			sCWRanking.nChaClass = (BYTE)CharClassToIndex( pChar->m_emClass );
			sCWRanking.wSchool = pChar->m_wSchool;

			StringCchCopy(sCWRanking.szChaName, CHAR_SZNAME, pChar->m_szName);

			m_mapCWRanking.insert(make_pair(dwKillID, sCWRanking));
		}
	}

	iter_find = m_mapCWRanking.find(dwDeathID);
	if (iter_find != m_mapCWRanking.end())
	{
		(*iter_find).second.wDead++;
	}
	else
	{
		PGLCHAR pChar = GLGaeaServer::GetInstance().GetCharID(dwDeathID);
		if (pChar)
		{
			SCW_RANKING sCWRanking;
			sCWRanking.dwCharID	= dwDeathID;
			sCWRanking.wDead++;

			GLClubMan& cClubMan	= GLGaeaServer::GetInstance().GetClubMan();
			GLCLUB* pCLUB		= cClubMan.GetClub(pChar->m_dwGuild);
			if ( pCLUB )
			{
				sCWRanking.wGuNum = pCLUB->m_dwID;
				sCWRanking.wGuMarkVer = pCLUB->m_dwMarkVER;
			}
			sCWRanking.nChaClass = (BYTE)CharClassToIndex( pChar->m_emClass );
			sCWRanking.wSchool = pChar->m_wSchool;

			StringCchCopy(sCWRanking.szChaName, CHAR_SZNAME, pChar->m_szName);

			m_mapCWRanking.insert(make_pair(dwDeathID, sCWRanking));
		}
	}

	iter_find = m_mapCWResuRanking.find(dwKillID);
	if (iter_find != m_mapCWResuRanking.end())
	{
		(*iter_find).second.wKill++;
	}
	else
	{
		PGLCHAR pChar = GLGaeaServer::GetInstance().GetCharID(dwKillID);
		if (pChar)
		{
			SCW_RANKING sCWRanking;
			sCWRanking.dwCharID = dwKillID;
			sCWRanking.wKill++;

			GLClubMan& cClubMan	= GLGaeaServer::GetInstance().GetClubMan();
			GLCLUB* pCLUB		= cClubMan.GetClub(pChar->m_dwGuild);
			if ( pCLUB )
			{
				sCWRanking.wGuNum = pCLUB->m_dwID;
				sCWRanking.wGuMarkVer = pCLUB->m_dwMarkVER;
			}
			sCWRanking.nChaClass = (BYTE)CharClassToIndex( pChar->m_emClass );
			sCWRanking.wSchool = pChar->m_wSchool;

			StringCchCopy(sCWRanking.szChaName, CHAR_SZNAME, pChar->m_szName);

			m_mapCWResuRanking.insert(make_pair(dwKillID, sCWRanking));
		}
	}

	iter_find = m_mapCWResuRanking.find(dwDeathID);
	if (iter_find != m_mapCWResuRanking.end())
	{
		(*iter_find).second.wDead++;
	}
	else
	{
		PGLCHAR pChar = GLGaeaServer::GetInstance().GetCharID(dwDeathID);
		if (pChar)
		{
			SCW_RANKING sCWRanking;
			sCWRanking.dwCharID	= dwDeathID;
			sCWRanking.wDead++;

			GLClubMan& cClubMan	= GLGaeaServer::GetInstance().GetClubMan();
			GLCLUB* pCLUB		= cClubMan.GetClub(pChar->m_dwGuild);
			if ( pCLUB )
			{
				sCWRanking.wGuNum = pCLUB->m_dwID;
				sCWRanking.wGuMarkVer = pCLUB->m_dwMarkVER;
			}
			sCWRanking.nChaClass = (BYTE)CharClassToIndex( pChar->m_emClass );
			sCWRanking.wSchool = pChar->m_wSchool;

			StringCchCopy(sCWRanking.szChaName, CHAR_SZNAME, pChar->m_szName);

			m_mapCWResuRanking.insert(make_pair(dwDeathID, sCWRanking));
		}
	}

	PGLCHAR pCharKillClub = GLGaeaServer::GetInstance().GetCharID(dwKillID);
	if (pCharKillClub && pCharKillClub->m_dwGuild != CLUB_NULL )
	{
		GLCLUB* pClub = GLGaeaServer::GetInstance().GetClubMan().GetClub( pCharKillClub->m_dwGuild );
		if ( pClub )
		{
			iter_find = m_mapClubRanking.find( pCharKillClub->m_dwGuild );
			if (iter_find != m_mapClubRanking.end())
			{
				(*iter_find).second.wKill++;
			}
			else
			{
				SCW_RANKING sCWRanking;
				sCWRanking.dwCharID = pCharKillClub->m_dwGuild;
				sCWRanking.wKill++;

				sCWRanking.wGuNum = pClub->m_dwID;
				sCWRanking.wGuMarkVer = pClub->m_dwMarkVER;

				StringCchCopy(sCWRanking.szChaName, CHAR_SZNAME, pClub->m_szName);

				m_mapClubRanking.insert(make_pair(pCharKillClub->m_dwGuild, sCWRanking));
			}
		}
	}

	PGLCHAR pCharDeathClub = GLGaeaServer::GetInstance().GetCharID(dwDeathID);
	if (pCharDeathClub && pCharDeathClub->m_dwGuild != CLUB_NULL)
	{
		GLCLUB* pClub = GLGaeaServer::GetInstance().GetClubMan().GetClub( pCharDeathClub->m_dwGuild );
		if ( pClub )
		{
			iter_find = m_mapClubRanking.find( pCharDeathClub->m_dwGuild );
			if (iter_find != m_mapClubRanking.end())
			{
				(*iter_find).second.wDead++;
			}
			else
			{
				SCW_RANKING sCWRanking;
				sCWRanking.dwCharID = pCharDeathClub->m_dwGuild;
				sCWRanking.wDead++;

				sCWRanking.wGuNum = pClub->m_dwID;
				sCWRanking.wGuMarkVer = pClub->m_dwMarkVER;

				StringCchCopy(sCWRanking.szChaName, CHAR_SZNAME, pClub->m_szName);

				m_mapClubRanking.insert(make_pair(pCharDeathClub->m_dwGuild, sCWRanking));
			}
		}
	}
}
void GLGuidance::AddCWRankingResu(DWORD dwResuID)
{
	MAP_CW_RANKING_ITER iter_find; 

	iter_find = m_mapCWRanking.find(dwResuID);
	if (iter_find != m_mapCWRanking.end())
	{
		(*iter_find).second.wResu++;
	}
	else
	{
		PGLCHAR pChar = GLGaeaServer::GetInstance().GetCharID(dwResuID);
		if (pChar)
		{
			SCW_RANKING sCWRanking;
			sCWRanking.dwCharID = dwResuID;
			sCWRanking.wResu++;

			GLClubMan& cClubMan	= GLGaeaServer::GetInstance().GetClubMan();
			GLCLUB* pCLUB		= cClubMan.GetClub(pChar->m_dwGuild);
			if ( pCLUB )
			{
				sCWRanking.wGuNum = pCLUB->m_dwID;
				sCWRanking.wGuMarkVer = pCLUB->m_dwMarkVER;
			}
			sCWRanking.nChaClass = (BYTE)CharClassToIndex( pChar->m_emClass );
			sCWRanking.wSchool = pChar->m_wSchool;

			StringCchCopy(sCWRanking.szChaName, CHAR_SZNAME, pChar->m_szName);

			m_mapCWRanking.insert(make_pair(dwResuID, sCWRanking));
		}
	}

	iter_find = m_mapCWResuRanking.find(dwResuID);
	if (iter_find != m_mapCWResuRanking.end())
	{
		(*iter_find).second.wResu++;
	}
	else
	{
		PGLCHAR pChar = GLGaeaServer::GetInstance().GetCharID(dwResuID);
		if (pChar)
		{
			SCW_RANKING sCWRanking;
			sCWRanking.dwCharID = dwResuID;
			sCWRanking.wResu++;

			GLClubMan& cClubMan	= GLGaeaServer::GetInstance().GetClubMan();
			GLCLUB* pCLUB		= cClubMan.GetClub(pChar->m_dwGuild);
			if ( pCLUB )
			{
				sCWRanking.wGuNum = pCLUB->m_dwID;
				sCWRanking.wGuMarkVer = pCLUB->m_dwMarkVER;
			}
			sCWRanking.nChaClass = (BYTE)CharClassToIndex( pChar->m_emClass );
			sCWRanking.wSchool = pChar->m_wSchool;

			StringCchCopy(sCWRanking.szChaName, CHAR_SZNAME, pChar->m_szName);

			m_mapCWResuRanking.insert(make_pair(dwResuID, sCWRanking));
		}
	}


	PGLCHAR pCharKillClub = GLGaeaServer::GetInstance().GetCharID(dwResuID);
	if (pCharKillClub && pCharKillClub->m_dwGuild != CLUB_NULL )
	{
		GLCLUB* pClub = GLGaeaServer::GetInstance().GetClubMan().GetClub( pCharKillClub->m_dwGuild );
		if ( pClub )
		{
			iter_find = m_mapClubRanking.find( pCharKillClub->m_dwGuild );
			if (iter_find != m_mapClubRanking.end())
			{
				(*iter_find).second.wResu++;
			}
			else
			{
				SCW_RANKING sCWRanking;
				sCWRanking.dwCharID = pCharKillClub->m_dwGuild;
				sCWRanking.wResu++;

				sCWRanking.wGuNum = pClub->m_dwID;
				sCWRanking.wGuMarkVer = pClub->m_dwMarkVER;
				

				StringCchCopy(sCWRanking.szChaName, CHAR_SZNAME, pClub->m_szName);

				m_mapClubRanking.insert(make_pair(pCharKillClub->m_dwGuild, sCWRanking));
			}
		}
	}
}
void GLGuidance::UpdateCWRanking()
{
	m_vecCWRanking.clear();

	MAP_CW_RANKING_ITER iter_begin	= m_mapCWRanking.begin();
	MAP_CW_RANKING_ITER iter_end	= m_mapCWRanking.end();

	for (; iter_begin != iter_end; iter_begin++)
		m_vecCWRanking.push_back((*iter_begin).second);

	if (!m_vecCWRanking.empty())
	{
		sort(m_vecCWRanking.begin(), m_vecCWRanking.end(), SortByKill);

		for (size_t i = 0; i < m_vecCWRanking.size(); i++)
			m_vecCWRanking[i].nIndex = i;

		GLMSG::SNET_REQ_CW_RANKING_FB NetMsg;
		NetMsg.dwID = m_dwClubMap;

		if (m_vecCWRanking.size() < 10)
		{
			for (size_t i = 0; i < m_vecCWRanking.size(); i++)
				NetMsg.sCWRanking_[i] = m_vecCWRanking[i];
		}
		else
		{
			for (int i = 0; i < 10; i++)
				NetMsg.sCWRanking_[i] = m_vecCWRanking[i];
		}

		GLGaeaServer::GetInstance().SENDTOCLIENT_ONMAP(m_dwClubMap, &NetMsg);
		GLGaeaServer::GetInstance().SENDTOCLIENT_ONMAP(m_dwClubHallMap, &NetMsg);
	}

	m_vecCWResuRanking.clear();

	MAP_CW_RANKING_ITER iter_begin2	= m_mapCWResuRanking.begin();
	MAP_CW_RANKING_ITER iter_end2	= m_mapCWResuRanking.end();

	for (; iter_begin2 != iter_end2; iter_begin2++)
		m_vecCWResuRanking.push_back((*iter_begin2).second);

	if (!m_vecCWResuRanking.empty())
	{
		sort(m_vecCWResuRanking.begin(), m_vecCWResuRanking.end(), SortByResu);

		for (size_t i = 0; i < m_vecCWResuRanking.size(); i++)
			m_vecCWResuRanking[i].nIndex = i;

		GLMSG::SNET_REQ_CW_RESU_RANKING_FB NetMsg;
		NetMsg.dwID = m_dwClubMap;

		if (m_vecCWResuRanking.size() < 10)
		{
			for (size_t i = 0; i < m_vecCWResuRanking.size(); i++)
				NetMsg.sCWRanking_[i] = m_vecCWResuRanking[i];
		}
		else
		{
			for (int i = 0; i < 10; i++)
				NetMsg.sCWRanking_[i] = m_vecCWResuRanking[i];
		}

		GLGaeaServer::GetInstance().SENDTOCLIENT_ONMAP(m_dwClubMap, &NetMsg);
		GLGaeaServer::GetInstance().SENDTOCLIENT_ONMAP(m_dwClubHallMap, &NetMsg);
	}

	//club rank
	m_vecClubRanking.clear();

	MAP_CW_RANKING_ITER iter_begin3	= m_mapClubRanking.begin();
	MAP_CW_RANKING_ITER iter_end3	= m_mapClubRanking.end();

	for (; iter_begin3 != iter_end3; iter_begin3++)
		m_vecClubRanking.push_back((*iter_begin3).second);

	/*ufdev reward guild war*/
	if (!m_vecClubRanking.empty())
	{
		sort(m_vecClubRanking.begin(), m_vecClubRanking.end(), SortByKill);

		for (size_t i = 0; i < m_vecClubRanking.size(); i++)
			m_vecClubRanking[i].nIndex = i;

		GLMSG::SNET_REQ_CLUB_RANKING_FB NetMsg;
		NetMsg.dwID = m_dwID;

		if (m_vecClubRanking.size() < 10)
		{
			for (size_t i = 0; i < m_vecClubRanking.size(); i++)
				NetMsg.sCWRanking_[i] = m_vecClubRanking[i];
		}
		else
		{
			for (int i = 0; i < 10; i++)
				NetMsg.sCWRanking_[i] = m_vecClubRanking[i];
		}

		GLGaeaServer::GetInstance().SENDTOCLIENT_ONMAP(m_dwClubMap, &NetMsg);
		GLGaeaServer::GetInstance().SENDTOCLIENT_ONMAP(m_dwClubHallMap, &NetMsg);
	}
}
void GLGuidance::CWReward()
{
	if (!m_vecCWRanking.empty())
	{
		if (m_vecCWRanking.size() < 10)
		{
			for (size_t i = 0; i < m_vecCWRanking.size(); i++)
			{
				PGLCHAR pChar = GLGaeaServer::GetInstance().GetCharID(m_vecCWRanking[i].dwCharID);
				if (pChar)
				{
					SITEM* pItem = GLItemMan::GetInstance().GetItem(m_sCWRankingReward.sReward_[i]);
					if (pItem)
					{
						SITEMCUSTOM sITEM_NEW;
						sITEM_NEW.sNativeID	= pItem->sBasicOp.sNativeID;
						sITEM_NEW.tBORNTIME	= CTime::GetCurrentTime().GetTime();
						sITEM_NEW.cGenType	= EMGEN_SYSTEM;
						sITEM_NEW.cChnID	= (BYTE)GLGaeaServer::GetInstance().GetServerChannel();
						sITEM_NEW.cFieldID	= (BYTE)GLGaeaServer::GetInstance().GetFieldSvrID();
						sITEM_NEW.lnGenNum	= GLITEMLMT::GetInstance().RegItemGen(sITEM_NEW.sNativeID, (EMITEMGEN)sITEM_NEW.cGenType);

						CItemDrop cDropItem;
						cDropItem.sItemCustom = sITEM_NEW;

						if (pChar->IsInsertToInvenEx(&cDropItem))
						{
							pChar->InsertToInvenEx(&cDropItem);
						}
						else
						{
							pChar->m_pLandMan->DropItem(
								pChar->m_vPos,
								&(cDropItem.sItemCustom),
								EMGROUP_ONE,
								pChar->m_dwGaeaID
							);
						}
					}
				}
			}
		}
		else
		{
			for (int i = 0; i < 10; i++)
			{
				PGLCHAR pChar = GLGaeaServer::GetInstance().GetCharID(m_vecCWRanking[i].dwCharID);
				if (pChar)
				{
					SITEM* pItem = GLItemMan::GetInstance().GetItem(m_sCWRankingReward.sReward_[i]);
					if (pItem)
					{
						SITEMCUSTOM sITEM_NEW;
						sITEM_NEW.sNativeID	= pItem->sBasicOp.sNativeID;
						sITEM_NEW.tBORNTIME	= CTime::GetCurrentTime().GetTime();
						sITEM_NEW.cGenType	= EMGEN_SYSTEM;
						sITEM_NEW.cChnID	= (BYTE)GLGaeaServer::GetInstance().GetServerChannel();
						sITEM_NEW.cFieldID	= (BYTE)GLGaeaServer::GetInstance().GetFieldSvrID();
						sITEM_NEW.lnGenNum	= GLITEMLMT::GetInstance().RegItemGen(sITEM_NEW.sNativeID, (EMITEMGEN)sITEM_NEW.cGenType);

						CItemDrop cDropItem;
						cDropItem.sItemCustom = sITEM_NEW;

						if (pChar->IsInsertToInvenEx(&cDropItem))
						{
							pChar->InsertToInvenEx(&cDropItem);
						}
						else
						{
							pChar->m_pLandMan->DropItem(
								pChar->m_vPos,
								&(cDropItem.sItemCustom),
								EMGROUP_ONE,
								pChar->m_dwGaeaID
							);
						}
					}
				}
			}
		}
	}
}
void GLGuidance::CWGUILDReward()
{
	/*ufdev reward guild war*/
	if (m_vecClubRanking.empty()) return;

	const int nRankCount = (m_vecClubRanking.size() < 10) ? (int)m_vecClubRanking.size() : 10;
	GLClubMan& cClubMan = GLGaeaServer::GetInstance().GetClubMan();

	for (int i = 0; i < nRankCount; ++i)
	{
		SITEM* pItem = GLItemMan::GetInstance().GetItem(m_sCWGuildRankingReward.sReward_[i]);
		if (!pItem) continue;

		GLCLUB* pClub = cClubMan.GetClub(m_vecClubRanking[i].dwCharID);
		if (!pClub) continue;

		CLUBMEMBERS_ITER pos = pClub->m_mapMembers.begin();
		CLUBMEMBERS_ITER end = pClub->m_mapMembers.end();
		for (; pos != end; ++pos)
		{
			PGLCHAR pChar = GLGaeaServer::GetInstance().GetCharID((*pos).second.dwID);
			if (!pChar) continue;

			SITEMCUSTOM sITEM_NEW;
			sITEM_NEW.sNativeID	= pItem->sBasicOp.sNativeID;
			sITEM_NEW.tBORNTIME	= CTime::GetCurrentTime().GetTime();
			sITEM_NEW.cGenType	= EMGEN_SYSTEM;
			sITEM_NEW.cChnID	= (BYTE)GLGaeaServer::GetInstance().GetServerChannel();
			sITEM_NEW.cFieldID	= (BYTE)GLGaeaServer::GetInstance().GetFieldSvrID();
			sITEM_NEW.lnGenNum	= GLITEMLMT::GetInstance().RegItemGen(sITEM_NEW.sNativeID, (EMITEMGEN)sITEM_NEW.cGenType);

			CItemDrop cDropItem;
			cDropItem.sItemCustom = sITEM_NEW;

			if (pChar->IsInsertToInvenEx(&cDropItem))
			{
				pChar->InsertToInvenEx(&cDropItem);
			}
			else if (pChar->m_pLandMan)
			{
				pChar->m_pLandMan->DropItem(
					pChar->m_vPos,
					&(cDropItem.sItemCustom),
					EMGROUP_ONE,
					pChar->m_dwGaeaID
				);
			}
		}
	}
}
void GLGuidance::ReqCWRanking(DWORD dwClientID, int nPage)
{
	if( nPage==3 )
	{
		if( m_vecClubRanking.empty() )	return;

		GLMSG::SNET_REQ_CLUB_RANKING_FB NetMsg;
		NetMsg.dwID = m_dwID;

		if (m_vecClubRanking.size() < 10)
		{
			for (size_t i = 0; i < m_vecClubRanking.size(); i++)
				NetMsg.sCWRanking_[i] = m_vecClubRanking[i];
		}
		else
		{
			for (int i = 0; i < 10; i++)
				NetMsg.sCWRanking_[i] = m_vecClubRanking[i];
		}

		
		GLGaeaServer::GetInstance().SENDTOCLIENT(dwClientID, &NetMsg);

		UpdateCWRanking();
	}
	else if (nPage == 2)
	{
		if (m_vecCWResuRanking.empty()) return;

		GLMSG::SNET_REQ_CW_RESU_RANKING_FB NetMsg;
		NetMsg.dwID = m_dwClubMap;

		if (m_vecCWResuRanking.size() < 10)
		{
			for (size_t i = 0; i < m_vecCWResuRanking.size(); i++)
				NetMsg.sCWRanking_[i] = m_vecCWResuRanking[i];
		}
		else
		{
			for (int i = 0; i < 10; i++)
				NetMsg.sCWRanking_[i] = m_vecCWResuRanking[i];
		}

		GLGaeaServer::GetInstance().SENDTOCLIENT(dwClientID, &NetMsg);

		UpdateCWRanking();
	}
	else
	{
		if (m_vecCWRanking.empty()) return;

		GLMSG::SNET_REQ_CW_RANKING_FB NetMsg;
		NetMsg.dwID = m_dwClubMap;

		if (m_vecCWRanking.size() < 10)
		{
			for (size_t i = 0; i < m_vecCWRanking.size(); i++)
				NetMsg.sCWRanking_[i] = m_vecCWRanking[i];
		}
		else
		{
			for (int i = 0; i < 10; i++)
				NetMsg.sCWRanking_[i] = m_vecCWRanking[i];
		}

		GLGaeaServer::GetInstance().SENDTOCLIENT(dwClientID, &NetMsg);

		UpdateCWRanking();
	}	
}
void GLGuidance::ReqMyCWRanking(DWORD dwClientID, DWORD dwCharID, int nPage)
{
	if (m_vecCWRanking.empty()) return;

	VEC_CW_RANKING_ITER iter_begin	= m_vecCWRanking.begin();
	VEC_CW_RANKING_ITER iter_end	= m_vecCWRanking.end();

	if( nPage == 3 )	
	{
		iter_begin = m_vecClubRanking.begin();
		iter_end = m_vecClubRanking.end();
	}
	else if ( nPage == 2)
	{
		iter_begin = m_vecCWResuRanking.begin();
		iter_end = m_vecCWResuRanking.end();
	}

	for (; iter_begin != iter_end; iter_begin++)
	{
		if (dwCharID == (*iter_begin).dwCharID)
		{
			if( nPage == 3 )
			{

				GLMSG::SNET_REQ_MY_CLUB_RANKING_FB NetMsg;
				NetMsg.sCWRanking = (*iter_begin);
				GLGaeaServer::GetInstance().SENDTOCLIENT(dwClientID, &NetMsg);
			}
			else if( nPage == 2 )
			{

				GLMSG::SNET_REQ_MY_CW_RESU_RANKING_FB NetMsg;
				NetMsg.sCWRanking = (*iter_begin);
				GLGaeaServer::GetInstance().SENDTOCLIENT(dwClientID, &NetMsg);
			}
			else
			{
				GLMSG::SNET_REQ_MY_CW_RANKING_FB NetMsg;
				NetMsg.sCWRanking = (*iter_begin);
				GLGaeaServer::GetInstance().SENDTOCLIENT(dwClientID, &NetMsg);
			}
			break;
		}
	}
	//UpdateCWRanking();
}
/////////////////////////////////////////////////////////////////////////////

bool GLGuidanceMan::Load ( std::vector<std::string> &vecFiles )
{
	std::vector<std::string>::size_type i = 0, j = vecFiles.size();
	for( ; i < j; ++i )
	{
		GLGuidance sGuidance;
		bool bOK = sGuidance.Load( vecFiles[i] );
		if( !bOK )
		{
			CDebugSet::ToLogFile ( "sGuidance.Load() fail, %s", vecFiles[i].c_str() );
		}

		m_vecGuidance.push_back ( sGuidance );
	}

	std::sort( m_vecGuidance.begin(), m_vecGuidance.end() );

	return true;
}

GLGuidance* GLGuidanceMan::Find ( DWORD dwID )
{
	GLGuidance cObj;
	cObj.m_dwID = dwID;

	GUIDANCE_VEC_ITER pos = std::lower_bound ( m_vecGuidance.begin(), m_vecGuidance.end(), cObj );
	if ( pos==m_vecGuidance.end() )
	{
		return NULL;
	}
	else
	{
		return &(*pos);
	}
}

bool GLGuidanceMan::SetState ( VECGUID_DB &vecGUID )
{
	for ( VECGUID_DB::size_type i=0; i<vecGUID.size(); ++i )
	{
		const GLGUID_DB &sGUID = vecGUID[i];
		
		// ? ? DB  ? ?  ? ??.
		GLGuidance* pGuid = Find ( sGUID.m_dwID );
		if ( !pGuid )
		{			
			//std::strstream strSTREAM;
			//strSTREAM << "GLGuidance::Find() fail, " << sGUID.m_dwID << std::ends;

			TCHAR szTemp[128] = {0};
			_snprintf( szTemp, 128, "GLGuidance::Find() fail, %u", sGUID.m_dwID );

			MessageBox ( NULL, szTemp, "ERROR", MB_OK );
			//strSTREAM.freeze( false );	// Note : std::strstream freeze.  ? Leak ?.
			continue;
		}

		pGuid->m_dwGuidanceClub = sGUID.m_dwCLUBID;
		pGuid->m_fCommissionPercent = sGUID.m_fCommissionPer;
	}

	return true;
}

bool GLGuidanceMan::IsBattle ()
{
	for ( GUIDANCE_VEC::size_type i=0; i<m_vecGuidance.size(); ++i )
	{
		GLGuidance &sGuidance = m_vecGuidance[i];
	
		if ( sGuidance.m_bBattle )		return true;
	}

	return false;
}

bool GLGuidanceMan::IsCheckExtraGuild ()
{
	for ( GUIDANCE_VEC::size_type i=0; i<m_vecGuidance.size(); ++i )
	{
		GLGuidance &sGuidance = m_vecGuidance[i];
	
		if ( sGuidance.m_bBattleEndCheck )		return true;
	}

	return false;
}

GLGuidanceAgentMan& GLGuidanceAgentMan::GetInstance()
{
	static GLGuidanceAgentMan cInstance;
	return cInstance;
}

GLGuidance* GLGuidanceAgentMan::FindByClubID ( DWORD dwClubID )
{
	for ( GUIDANCE_VEC::size_type i=0; i<m_vecGuidance.size(); ++i )
	{
		GLGuidance &sGuidance = m_vecGuidance[i];

		if ( sGuidance.m_dwGuidanceClub == dwClubID )	return &sGuidance;
	}

	return NULL;
}

DWORD GLGuidanceAgentMan::GetGuidID ( DWORD dwClubID )
{
	for ( GUIDANCE_VEC::size_type i=0; i<m_vecGuidance.size(); ++i )
	{
		GLGuidance &sGuidance = m_vecGuidance[i];

		if ( sGuidance.m_dwGuidanceClub == dwClubID )		return sGuidance.m_dwID;
	}

	return UINT_MAX;
}

bool GLGuidanceAgentMan::SetMapState ()
{
	for ( GUIDANCE_VEC::size_type i=0; i<m_vecGuidance.size(); ++i )
	{
		GLGuidance &sGuidance = m_vecGuidance[i];

		//	Note :  ? ? .
		for ( std::vector<DWORD>::size_type m=0; m<sGuidance.m_vecMaps.size(); ++m )
		{
			SNATIVEID nidMAP ( sGuidance.m_vecMaps[m] );
			GLAGLandMan *pLandMan = GLAgentServer::GetInstance().GetByMapID ( nidMAP );
			if ( !pLandMan )	continue;

			pLandMan->m_dwClubMapID = sGuidance.m_dwID;
		}

		//	Note :  ?  ?.
		SNATIVEID nidHallMAP ( sGuidance.m_dwClubHallMap );
		GLAGLandMan *pLandMan = GLAgentServer::GetInstance().GetByMapID ( nidHallMAP );
		if ( pLandMan )
		{
			pLandMan->m_dwClubMapID = sGuidance.m_dwID;
		}

		//	Note :  ? .
		SNATIVEID nidMAP ( sGuidance.m_dwClubMap );
		pLandMan = GLAgentServer::GetInstance().GetByMapID ( nidMAP );
		if ( pLandMan )
		{
			pLandMan->m_dwClubMapID = sGuidance.m_dwID;
			pLandMan->m_bGuidBattleMap = true;
		}
	}

	return true;
}

bool GLGuidanceAgentMan::ChangeGuidClub ( DWORD dwID, DWORD dwClubID )
{
	GLGuidance *pGuid = Find ( dwID );
	if ( !pGuid )				return false;

	pGuid->ChangeGuidClub ( dwClubID );

	return true;
}

bool GLGuidanceAgentMan::ChangeCommission ( DWORD dwID, float fRate )
{
	GLGuidance *pGuid = Find ( dwID );
	if ( !pGuid )				return false;

	pGuid->ChangeCommission ( fRate );

	return true;
}

bool GLGuidanceAgentMan::FrameMove ( float fElapsedAppTime )
{
	//   ?ï¿?
	if ( GLCONST_CHAR::bPKLESS ) return false;

	GLGuidance* pBattleGuidance = NULL;
	for ( GUIDANCE_VEC::size_type i=0; i<m_vecGuidance.size(); ++i )
	{
		GLGuidance &sGuidance = m_vecGuidance[i];
		if ( sGuidance.IsBattle() ) pBattleGuidance = &sGuidance;

		if ( sGuidance.IsNewCommission() )
		{
			sGuidance.UpdateCommission ( fElapsedAppTime );
		}

		CTime cCurTime = CTime::GetCurrentTime();
		int nDayOfWeek = cCurTime.GetDayOfWeek ();
		int nDay = cCurTime.GetDay ();
		int nHour = cCurTime.GetHour();
		int nMinute = cCurTime.GetMinute ();

		DWORD dwDateKey = (DWORD)(cCurTime.GetYear()*10000 + cCurTime.GetMonth()*100 + nDay);
		DWORD dwORDER = sGuidance.IsBattleWeekDay(nDayOfWeek,dwDateKey,nHour,nMinute);
		if ( dwORDER!=UINT_MAX )
		{
			sGuidance.DoBattleStart ( dwORDER, (int)dwDateKey );
			m_fRemainTimer = (float)sGuidance.m_dwBattleTime;
			pBattleGuidance = &sGuidance;
			m_fTimer = 0.0f;
			m_bPhase45 = false;
			m_bPhase30 = false;
			m_bPhase15 = false;
			m_bPhase0  = false;
		}
		else
		{
			for ( DWORD iSchedule=0; iSchedule<GLGuidance::MAX_TIME; ++iSchedule )
			{
				if ( sGuidance.m_sTIME[iSchedule].dwWeekDay == (DWORD)nDayOfWeek )
					sGuidance.UpdateNotifyBattle( iSchedule, nHour, nMinute );
			}
		}
		if ( sGuidance.IsBattle() )
		{
			sGuidance.m_fBattleTimer += fElapsedAppTime;
			if ( sGuidance.m_fBattleTimer > float(sGuidance.m_dwBattleTime) )
			{
				// Field server broadcasts the captured phase owner.
				sGuidance.DoBattleEnd();
			}
}
	}

	// ???  ï¿??.
	if ( !m_vecGuidance.empty() )
	{
		if ( pBattleGuidance && pBattleGuidance->IsBattle() )
		{
			GLMSG::SNET_CLUB_BATTLE_REMAIN_BRD NetMsgBrd;

			// ? 
			if ( m_fRemainTimer == pBattleGuidance->m_dwBattleTime )
			{
				NetMsgBrd.dwTime = (DWORD)m_fRemainTimer;
				GLAgentServer::GetInstance().SENDTOALLCLIENT ( &NetMsgBrd );
			}

			m_fTimer += fElapsedAppTime;
			m_fRemainTimer -= fElapsedAppTime;


			// Phase ownership is broadcast by CaptureOccupyPhase on the field server.
			if ( m_fTimer > 600.0f )
			{
				NetMsgBrd.dwTime = (DWORD)m_fRemainTimer;
				GLAgentServer::GetInstance().SENDTOALLCLIENT ( &NetMsgBrd );
				m_fTimer = 0.0f;
			}
		}
	}

	return true;
}

GLGuidanceFieldMan& GLGuidanceFieldMan::GetInstance()
{
	static GLGuidanceFieldMan cInstance;
	return cInstance;
}

bool GLGuidanceFieldMan::SetMapState ()
{
//	GLLANDMANLIST& cLandList = GLGaeaServer::GetInstance().GetLandManList();

	/*GLLANDMANNODE* pLandManNode = cLandList.m_pHead;
	for ( ; pLandManNode; pLandManNode = pLandManNode->pNext )
	{
		PGLLANDMAN pLand = pLandManNode->Data;

		pLand->m_bGuidBattleMap = false;
		pLand->m_bGuidBattleMapHall = false;
		
		SMAPNODE *pMAPNODE = GLGaeaServer::GetInstance().FindMapNode ( pLand->GetMapID() );
		if ( pMAPNODE && pMAPNODE->bCommission )
		{
			pLand->m_fCommissionRate = GLCONST_CHAR::fDEFAULT_COMMISSION;
		}
		else
		{
			pLand->m_fCommissionRate = 0.0f;
		}
	}*/

	for ( GUIDANCE_VEC::size_type i=0; i<m_vecGuidance.size(); ++i )
	{
		GLGuidance &sGuidance = m_vecGuidance[i];

		//	Note :  ? ? .
		for ( std::vector<DWORD>::size_type m=0; m<sGuidance.m_vecMaps.size(); ++m )
		{
			SNATIVEID nidMAP ( sGuidance.m_vecMaps[m] );

			GLLandMan *pLandMan = GLGaeaServer::GetInstance().GetByMapID ( nidMAP );
			if ( !pLandMan )	continue;

			pLandMan->m_dwClubMapID = sGuidance.m_dwID;
			pLandMan->m_pGuidance = GLGuidanceFieldMan::GetInstance().Find ( sGuidance.m_dwID );

			pLandMan->m_dwGuidClubID = sGuidance.m_dwGuidanceClub;
			pLandMan->m_fCommissionRate = sGuidance.m_fCommissionPercent;
		}

		//	Note :  ?  ?.
		SNATIVEID nidHallMAP ( sGuidance.m_dwClubHallMap );
		GLLandMan *pLandMan = GLGaeaServer::GetInstance().GetByMapID ( nidHallMAP );
		if ( pLandMan )
		{
			pLandMan->m_dwClubMapID = sGuidance.m_dwID;
			pLandMan->m_pGuidance = GLGuidanceFieldMan::GetInstance().Find ( sGuidance.m_dwID );

			pLandMan->m_bGuidBattleMapHall = true;
			pLandMan->m_dwGuidClubID = sGuidance.m_dwGuidanceClub;
			pLandMan->m_fCommissionRate = sGuidance.m_fCommissionPercent;	
		}

		//	Note :  ? .
		SNATIVEID nidMAP ( sGuidance.m_dwClubMap );
		SMAPNODE *pMAPNODE = GLGaeaServer::GetInstance().FindMapNode ( nidMAP );
		if ( pMAPNODE )
		{
			pMAPNODE->bBattleZone = TRUE;
		}

		pLandMan = GLGaeaServer::GetInstance().GetByMapID ( nidMAP );
		if ( pLandMan )
		{
			pLandMan->m_dwClubMapID = sGuidance.m_dwID;
			pLandMan->m_pGuidance = GLGuidanceFieldMan::GetInstance().Find ( sGuidance.m_dwID );

			pLandMan->m_bGuidBattleMap = true;
			pLandMan->m_dwGuidClubID = sGuidance.m_dwGuidanceClub;
			pLandMan->m_fCommissionRate = sGuidance.m_fCommissionPercent;	
		}
	}

	return true;
}

bool GLGuidanceFieldMan::BeginBattle ( DWORD dwID )
{
	GLGuidance *pGuid = Find ( dwID );
	if ( !pGuid )	return false;

	/////////////////////////////////////////////////////////////////////////////
	// LG-7 CWRanking
	/*8-29-23, War Ranking System reworked - ufdev*/
	pGuid->m_mapCWRanking.clear();
	pGuid->m_vecCWRanking.clear();

	pGuid->m_mapClubRanking.clear();
	pGuid->m_vecClubRanking.clear();

	pGuid->m_mapCWResuRanking.clear();
	pGuid->m_vecCWResuRanking.clear();
	/////////////////////////////////////////////////////////////////////////////

	pGuid->m_fBattleTimer = 0.0f;
	for(int nPhase=0;nPhase<4;++nPhase){pGuid->m_dwOccupyClub[nPhase]=CLUB_NULL;pGuid->m_bOccupyCaptured[nPhase]=FALSE;}
	pGuid->m_bBattle = true;
	CTime cStart = CTime::GetCurrentTime();
	pGuid->m_bGuildScoreRound = pGuid->m_sGuildScoreSchedule.IsScoreRound(cStart) ? TRUE : FALSE;
	pGuid->m_ullGuildScoreEventKey = pGuid->m_sGuildScoreSchedule.MakeEventKey(cStart,pGuid->m_dwID);
	CDebugSet::ToFileWithTime( "_guild_event_score.txt",
		"ClubWar start eligible:%d eventkey:%I64u guidance:%u",
		pGuid->m_bGuildScoreRound, pGuid->m_ullGuildScoreEventKey, pGuid->m_dwID );

	/*clubwar map lock, Juver, 2017/06/27 */
	//lock maps at event start (field server)
	for( int i=0; i<GLGuidance::MAX_MAP_LOCK; ++i )
	{
		SNATIVEID nidmap ( pGuid->m_dwMapLock[i] );
		GLLandMan* pLandMan = GLGaeaServer::GetInstance().GetByMapID( nidmap );
		if ( pLandMan )
			pLandMan->m_bClubWarLock = true;
	}

	//	Note :   .

	return true;
}

bool GLGuidanceFieldMan::EndBattle ( DWORD dwID )
{
	GLGuidance *pGuid = Find ( dwID );
	if ( !pGuid )	return false;

	pGuid->m_bBattle = false;

	// ï¿?
	pGuid->m_bBattleEndCheck = true;
	pGuid->m_fCHECK_TIME = 10.0f;

	/////////////////////////////////////////////////////////////////////////////
	// LG-7 CWRanking
	pGuid->CaptureOccupyPhase(3);
	pGuid->UpdateCWRanking();
	pGuid->CWReward();
	pGuid->CWGUILDReward();	/*ufdev reward guild war*/
	pGuid->AnnounceClubRanking();/*Announce topranking */
	/////////////////////////////////////////////////////////////////////////////

	GLLandMan *pLandMan = GLGaeaServer::GetInstance().GetByMapID ( pGuid->m_dwClubMap );
	if ( pLandMan )
	{
		/*multi-gate system*/
		pLandMan->DoGateOutPCAll ( pGuid->m_dwGuidanceClub, pGuid->m_dwCLubMapGate, DxLandGate::DEFAULT_GATE_OUT_INDEX );

		//	Note :   ?.
		for ( size_t n=0; n < pGuid->m_vecAwardMob.size(); ++n )
		{
			pLandMan->DropCrow( pGuid->m_vecAwardMob[n].nidGenMob, 
								pGuid->m_vecAwardMob[n].wGenPosX, 
								pGuid->m_vecAwardMob[n].wGenPosY );
		}
	}

	/*clubwar map lock, Juver, 2017/06/27 */
	//unlock maps at event end (field server)
	for( int i=0; i<GLGuidance::MAX_MAP_LOCK; ++i )
	{
		SNATIVEID nidmap ( pGuid->m_dwMapLock[i] );
		GLLandMan* pLandMan = GLGaeaServer::GetInstance().GetByMapID( nidmap );
		if ( pLandMan )
			pLandMan->m_bClubWarLock = false;
	}

	return true;
}

bool GLGuidanceFieldMan::ChangeGuidClub ( DWORD dwID, DWORD dwClubID )
{
	GLGuidance *pGuid = Find ( dwID );
	if ( !pGuid )	return false;

	pGuid->m_dwGuidanceClub = dwClubID;
	pGuid->m_fCommissionPercent = pGuid->m_fDefaultCommissionPer;

	//	Note :  ? ? .
	for ( std::vector<DWORD>::size_type m=0; m<pGuid->m_vecMaps.size(); ++m )
	{
		SNATIVEID nidMAP ( pGuid->m_vecMaps[m] );
		GLLandMan *pLandMan = GLGaeaServer::GetInstance().GetByMapID ( nidMAP );
		if ( !pLandMan )	continue;

		pLandMan->m_dwGuidClubID = pGuid->m_dwGuidanceClub;
		pLandMan->m_fCommissionRate = pGuid->m_fCommissionPercent;
	}

	//	Note :  ?  ?.
	SNATIVEID nidHallMAP ( pGuid->m_dwClubHallMap );
	GLLandMan *pLandMan = GLGaeaServer::GetInstance().GetByMapID ( nidHallMAP );
	if ( pLandMan )
	{
		pLandMan->m_dwGuidClubID = pGuid->m_dwGuidanceClub;
		pLandMan->m_fCommissionRate = pGuid->m_fCommissionPercent;	
	}

	//	Note :  ? .
	SNATIVEID nidMAP ( pGuid->m_dwClubMap );
	pLandMan = GLGaeaServer::GetInstance().GetByMapID ( nidMAP );
	if ( pLandMan )
	{
		pLandMan->m_dwGuidClubID = pGuid->m_dwGuidanceClub;
		pLandMan->m_fCommissionRate = pGuid->m_fCommissionPercent;	
	}

	return true;
}

bool GLGuidanceFieldMan::ChangeCommission ( DWORD dwID, float fRate )
{
	GLGuidance *pGuid = Find ( dwID );
	if ( !pGuid )	return false;

	if ( 0 > fRate )								fRate = 0.0f;
	if ( GLCONST_CHAR::fMAX_COMMISSION < fRate )	fRate = GLCONST_CHAR::fMAX_COMMISSION;

	pGuid->m_fCommissionPercent = fRate;

	//	Note :  ? ? .
	for ( std::vector<DWORD>::size_type m=0; m<pGuid->m_vecMaps.size(); ++m )
	{
		SNATIVEID nidMAP ( pGuid->m_vecMaps[m] );
		GLLandMan *pLandMan = GLGaeaServer::GetInstance().GetByMapID ( nidMAP );
		if ( !pLandMan )	continue;

		pLandMan->m_fCommissionRate = pGuid->m_fCommissionPercent;
	}

	//	Note :  ?  ?.
	SNATIVEID nidHallMAP ( pGuid->m_dwClubHallMap );
	GLLandMan *pLandMan = GLGaeaServer::GetInstance().GetByMapID ( nidHallMAP );
	if ( pLandMan )
	{
		pLandMan->m_fCommissionRate = pGuid->m_fCommissionPercent;	
	}

	//	Note :  ? .
	SNATIVEID nidMAP ( pGuid->m_dwClubMap );
	pLandMan = GLGaeaServer::GetInstance().GetByMapID ( nidMAP );
	if ( pLandMan )
	{
		pLandMan->m_fCommissionRate = pGuid->m_fCommissionPercent;	
	}

	return true;
}

bool GLGuidanceFieldMan::DoCertify ( DWORD dwID, DWORD dwCHARID, DWORD dwNPCID, const D3DXVECTOR3 &vPOS )
{
	GLGuidance *pGuid = Find ( dwID );
	if ( !pGuid )	return false;

	pGuid->m_dwCERTIFY_CHARID = dwCHARID;
	pGuid->m_dwCERTIFY_NPCID = dwNPCID;
	pGuid->m_fCERTIFY_TIMER = 0.0f;
	pGuid->m_vCERTIFY_POS = vPOS;

	return true;
}

EMCHECKCERTIFY GLGuidanceFieldMan::CheckCertify ( DWORD dwID, DWORD dwCHARID )
{
	GLGuidance *pGuid = Find ( dwID );
	if ( !pGuid )				return EMCHECKCERTIFY_FAIL;

	if ( pGuid->IsCertify() )
	{
		if ( pGuid->m_dwCERTIFY_CHARID==dwCHARID )	return EMCHECKCERTIFY_DOING;
		else										return EMCHECKCERTIFY_OTHERDOING;
	}

	if ( !pGuid->m_bBattle )	return EMCHECKCERTIFY_NOTBATTLE;

	return EMCHECKCERTIFY_OK;
}

const std::string GLGuidanceFieldMan::GetName ( DWORD dwID )
{
	GLGuidance *pGuid = Find ( dwID );
	if ( !pGuid )				return "";

	return pGuid->m_strName;
}

DWORD GLGuidanceFieldMan::GetGuidID ( DWORD dwClubID )
{
	for ( GUIDANCE_VEC::size_type i=0; i<m_vecGuidance.size(); ++i )
	{
		GLGuidance &sGuidance = m_vecGuidance[i];

		if ( sGuidance.m_dwGuidanceClub == dwClubID )		return sGuidance.m_dwID;
	}

	return UINT_MAX;
}

bool GLGuidanceFieldMan::FrameMove ( float fElaps )
{
	for ( GUIDANCE_VEC::size_type i=0; i<m_vecGuidance.size(); ++i )
	{
		GLGuidance &sGuidance = m_vecGuidance[i];

		sGuidance.m_fCERTIFY_TIMER += fElaps;

		if ( sGuidance.IsCertify() )
		{
			//   
			PGLCHAR pCHAR = GLGaeaServer::GetInstance().GetCharID ( sGuidance.m_dwCERTIFY_CHARID );
			if ( !pCHAR )
			{
				sGuidance.DoCertifyEnd();
				continue;
			}

			// ? ..
			if ( !pCHAR->m_pLandMan )
			{
				sGuidance.DoCertifyEnd();
				pCHAR->SetClubWarVerify( FALSE ); /*clubwar verify non push or pull, Juver, 2017/12/13 */
				continue;
			}

			// ?  (  ? ?  )
			if ( pCHAR->m_dwGuild == CLUB_NULL )
			{
				GLMSG::SNET_CLUB_CD_CERTIFY_FB NetMsgFb;
				NetMsgFb.emFB = EMCDCERTIFY_FAIL;
				GLGaeaServer::GetInstance().SENDTOCLIENT ( pCHAR->m_dwClientID, &NetMsgFb );

				sGuidance.DoCertifyEnd();
				pCHAR->SetClubWarVerify( FALSE ); /*clubwar verify non push or pull, Juver, 2017/12/13 */
				continue;
			}

			// ? ?? ? (??, ??)
			if ( pCHAR->m_sMapID.dwID!=sGuidance.m_dwClubMap )
			{
				//	Note :   ?.
				// ???
				GLMSG::SNET_CLUB_CD_CERTIFY_FB NetMsgFb;
				NetMsgFb.emFB = EMCDCERTIFY_ING_DISTANCE;
				GLGaeaServer::GetInstance().SENDTOCLIENT ( pCHAR->m_dwClientID, &NetMsgFb );

				// ?
				GLMSG::SNET_CLUB_CD_CERTIFY_ING_BRD NetMsgBrd;
				NetMsgBrd.emFB = EMCDCERTIFY_ING_DISTANCE;
				std::string strZone = GetName ( pCHAR->m_pLandMan->m_dwClubMapID );
				GLCLUB* pCLUB = GLGaeaServer::GetInstance().GetClubMan().GetClub ( pCHAR->m_dwGuild );
				if ( pCLUB->IsAlliance() )
				{
					GLCLUB* pCHIEFCLUB = GLGaeaServer::GetInstance().GetClubMan().GetClub ( pCLUB->m_dwAlliance );
					StringCchCopy ( NetMsgBrd.szAlliance, CHAR_SZNAME, pCHIEFCLUB->m_szName );
				}
					
				StringCchCopy ( NetMsgBrd.szZone, GLMSG::SNET_CLUB_CD_CERTIFY_BRD::TEXT_LEN, strZone.c_str() );
				StringCchCopy ( NetMsgBrd.szClub, CHAR_SZNAME, pCLUB->m_szName );
				StringCchCopy ( NetMsgBrd.szName, CHAR_SZNAME, pCHAR->m_szName );
				GLGaeaServer::GetInstance().SENDTOAGENT ( &NetMsgBrd );

				sGuidance.DoCertifyEnd();
				pCHAR->SetClubWarVerify( FALSE ); /*clubwar verify non push or pull, Juver, 2017/12/13 */
				continue;
			}
			
			//  
			if ( !pCHAR->IsValidBody() )
			{
				// ???
				GLMSG::SNET_CLUB_CD_CERTIFY_FB NetMsgFb;
				NetMsgFb.emFB = EMCDCERTIFY_ING_DIE;
				GLGaeaServer::GetInstance().SENDTOCLIENT ( pCHAR->m_dwClientID, &NetMsgFb );

				// ?

				GLMSG::SNET_CLUB_CD_CERTIFY_ING_BRD NetMsgBrd;
				NetMsgBrd.emFB = EMCDCERTIFY_ING_DIE;
				std::string strZone = GetName ( pCHAR->m_pLandMan->m_dwClubMapID );
				GLCLUB* pCLUB = GLGaeaServer::GetInstance().GetClubMan().GetClub ( pCHAR->m_dwGuild );
				if ( pCLUB->IsAlliance() )
				{
					GLCLUB* pCHIEFCLUB = GLGaeaServer::GetInstance().GetClubMan().GetClub ( pCLUB->m_dwAlliance );
					StringCchCopy ( NetMsgBrd.szAlliance, CHAR_SZNAME, pCHIEFCLUB->m_szName );
				}
					
				StringCchCopy ( NetMsgBrd.szZone, GLMSG::SNET_CLUB_CD_CERTIFY_BRD::TEXT_LEN, strZone.c_str() );
				StringCchCopy ( NetMsgBrd.szClub, CHAR_SZNAME, pCLUB->m_szName );
				StringCchCopy ( NetMsgBrd.szName, CHAR_SZNAME, pCHAR->m_szName );
				GLGaeaServer::GetInstance().SENDTOAGENT ( &NetMsgBrd );

				sGuidance.DoCertifyEnd();
				pCHAR->SetClubWarVerify( FALSE ); /*clubwar verify non push or pull, Juver, 2017/12/13 */
				continue;
			}

			PGLCROW pCROW = pCHAR->m_pLandMan->GetCrow ( sGuidance.m_dwCERTIFY_NPCID );

			D3DXVECTOR3 vDist1 = pCROW->GetPosition() - pCHAR->GetPosition();
			float fDist1 = D3DXVec3Length ( &vDist1 );

			D3DXVECTOR3 vDist2 = pCHAR->m_vPos - sGuidance.m_vCERTIFY_POS;
			float fDist2 = D3DXVec3Length ( &vDist2 );

			if ( fDist1 > GLCONST_CHAR::fCDCERTIFY_DIST || fDist2 > GLCONST_CHAR::fCDCERTIFY_DIST2 )
			{
				//	Note :   ?.
				// ???
				GLMSG::SNET_CLUB_CD_CERTIFY_FB NetMsgFb;
				NetMsgFb.emFB = EMCDCERTIFY_ING_DISTANCE;
				GLGaeaServer::GetInstance().SENDTOCLIENT ( pCHAR->m_dwClientID, &NetMsgFb );

				// ?
				GLMSG::SNET_CLUB_CD_CERTIFY_ING_BRD NetMsgBrd;
				NetMsgBrd.emFB = EMCDCERTIFY_ING_DISTANCE;
				std::string strZone = GetName ( pCHAR->m_pLandMan->m_dwClubMapID );
				GLCLUB* pCLUB = GLGaeaServer::GetInstance().GetClubMan().GetClub ( pCHAR->m_dwGuild );
				if ( pCLUB->IsAlliance() )
				{
					GLCLUB* pCHIEFCLUB = GLGaeaServer::GetInstance().GetClubMan().GetClub ( pCLUB->m_dwAlliance );
					StringCchCopy ( NetMsgBrd.szAlliance, CHAR_SZNAME, pCHIEFCLUB->m_szName );
				}
					
				StringCchCopy ( NetMsgBrd.szZone, GLMSG::SNET_CLUB_CD_CERTIFY_BRD::TEXT_LEN, strZone.c_str() );
				StringCchCopy ( NetMsgBrd.szClub, CHAR_SZNAME, pCLUB->m_szName );
				StringCchCopy ( NetMsgBrd.szName, CHAR_SZNAME, pCHAR->m_szName );
				GLGaeaServer::GetInstance().SENDTOAGENT ( &NetMsgBrd );

				sGuidance.DoCertifyEnd();
				pCHAR->SetClubWarVerify( FALSE ); /*clubwar verify non push or pull, Juver, 2017/12/13 */
				continue;
			}

			if ( !sGuidance.m_bBattle )
			{
				//	Note :  ï¿??.
				// ???
				GLMSG::SNET_CLUB_CD_CERTIFY_FB NetMsgFb;
				NetMsgFb.emFB = EMCDCERTIFY_ING_TIMEOUT;
				GLGaeaServer::GetInstance().SENDTOCLIENT ( pCHAR->m_dwClientID, &NetMsgFb );

				// ?
				GLMSG::SNET_CLUB_CD_CERTIFY_ING_BRD NetMsgBrd;
				NetMsgBrd.emFB = EMCDCERTIFY_ING_TIMEOUT;
				std::string strZone = GetName ( pCHAR->m_pLandMan->m_dwClubMapID );
				GLCLUB* pCLUB = GLGaeaServer::GetInstance().GetClubMan().GetClub ( pCHAR->m_dwGuild );
				if ( pCLUB->IsAlliance() )
				{
					GLCLUB* pCHIEFCLUB = GLGaeaServer::GetInstance().GetClubMan().GetClub ( pCLUB->m_dwAlliance );
					StringCchCopy ( NetMsgBrd.szAlliance, CHAR_SZNAME, pCHIEFCLUB->m_szName );
				}
					
				StringCchCopy ( NetMsgBrd.szZone, GLMSG::SNET_CLUB_CD_CERTIFY_BRD::TEXT_LEN, strZone.c_str() );
				StringCchCopy ( NetMsgBrd.szClub, CHAR_SZNAME, pCLUB->m_szName );
				StringCchCopy ( NetMsgBrd.szName, CHAR_SZNAME, pCHAR->m_szName );
				GLGaeaServer::GetInstance().SENDTOAGENT ( &NetMsgBrd );

				sGuidance.DoCertifyEnd();
				pCHAR->SetClubWarVerify( FALSE ); /*clubwar verify non push or pull, Juver, 2017/12/13 */
				continue;
			}

			if ( sGuidance.m_fCERTIFY_TIMER >= GLCONST_CHAR::fCDCERTIFY_TIME )
			{
				//	Note :  ?.
				GLMSG::SNET_CLUB_CD_CERTIFY_FB NetMsgFB;
				NetMsgFB.emFB = EMCDCERTIFY_COMPLETE;
				GLGaeaServer::GetInstance().SENDTOCLIENT ( pCHAR->m_dwClientID, &NetMsgFB );

				//	Note : ? ?.
				GLMSG::SNET_CLUB_CERTIFIED_AGT NetMsg;
				NetMsg.dwID = sGuidance.m_dwID;
				NetMsg.dwCLUBID = pCHAR->m_dwGuild;
				GLGaeaServer::GetInstance().SENDTOAGENT ( &NetMsg );

				//	Note :  .
				GLLandMan *pLandMan = GLGaeaServer::GetInstance().GetByMapID ( sGuidance.m_dwClubMap );
				if ( pLandMan )
				{
					pLandMan->DoGateOutPCAll ( pCHAR->m_dwGuild, sGuidance.m_dwCLubMapGate, DxLandGate::DEFAULT_GATE_OUT_INDEX );
				}

				sGuidance.DoCertifyEnd();
				pCHAR->SetClubWarVerify( FALSE ); /*clubwar verify non push or pull, Juver, 2017/12/13 */
			}
		}
		/////////////////////////////////////////////////////////////////////////////
		// LG-7 CWRanking
		if (sGuidance.IsBattle())
		{
			sGuidance.m_fBattleTimer += fElaps;
			if(sGuidance.m_fBattleTimer>=900.0f)sGuidance.CaptureOccupyPhase(0);
			if(sGuidance.m_fBattleTimer>=1800.0f)sGuidance.CaptureOccupyPhase(1);
			if(sGuidance.m_fBattleTimer>=2700.0f)sGuidance.CaptureOccupyPhase(2);
			sGuidance.m_fCWRankingUpdate += fElaps;

			if (sGuidance.m_fCWRankingUpdate > 1.0f)
			{
				sGuidance.m_fCWRankingUpdate = 0.0f;
				sGuidance.UpdateCWRanking();
			}
		}
		/////////////////////////////////////////////////////////////////////////////
	}

	return true;
}

void GLGuidanceFieldMan::CheckExtraGuild ( float fElaps )
{
	for ( GUIDANCE_VEC::size_type i=0; i<m_vecGuidance.size(); ++i )
	{
		GLGuidance &sGuidance = m_vecGuidance[i];
		if ( sGuidance.m_bBattleEndCheck )
		{
			sGuidance.CheckExtraGuild( fElaps );
		}
	}
}
