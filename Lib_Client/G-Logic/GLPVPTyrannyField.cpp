#include "StdAfx.h"
#include "GLPVPTyrannyField.h"
#include "GLGaeaServer.h"
#include "GLLandMan.h"
#include "GLGuildEventRanking.h"
#include "IniLoader.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

GLPVPTyrannyField& GLPVPTyrannyField::GetInstance()
{
	static GLPVPTyrannyField cInstance;
	return cInstance;
}

void GLPVPTyrannyField::LoadEvent( std::string strFile )
{
	ResetData();

	bool bok = Load( strFile );
	if ( bok )
	{
		FindScheduleFirst();
	}

	std::string strPath = GLOGIC::GetServerPath();
	strPath += strFile;
	CIniLoader cFILE;
	if ( GLOGIC::bGLOGIC_ZIPFILE ) cFILE.SetZipFile( GLOGIC::strGLOGIC_SERVER_ZIPFILE );
	if ( cFILE.open(strPath,true) )
		m_sGuildScoreSchedule.Load( cFILE, "GUILD_EVENT_SCORE" );
}

bool GLPVPTyrannyField::SetMapState ()
{
	if( m_sMap.IsValidNativeID() )
	{
		SMAPNODE *pmapnode = GLGaeaServer::GetInstance().FindMapNode ( m_sMap );
		if ( pmapnode )
			pmapnode->bPVPTyrannyZone = true;

		GLLandMan* plandman = GLGaeaServer::GetInstance().GetByMapID ( m_sMap );
		if ( plandman )
		{
			plandman->m_bPVPTyrannyMap = true;	
			m_bValidInstance = TRUE;
		}
	}

	return true;
}

bool GLPVPTyrannyField::FrameMove ( float fElaps )
{
	/*8-29-23, War Ranking System reworked - ufdev*/
	if( m_emState == TYRANNY_STATE_BATTLE )
	{
		m_fRankingUpdate += fElaps;

		if ( m_fRankingUpdate > 1.0f )
		{
			UpdateCWRanking();
			m_fRankingUpdate = 0.0f;
		}
	}


	return true;
}

void GLPVPTyrannyField::ResetData()
{
	m_emState = TYRANNY_STATE_ENDED;
	m_sScheduleNext = TYRANNY_SCHED_NEXT();
	m_vecSchedule.clear();

	m_mapPlayerDataSG.clear();
	m_mapPlayerDataMP.clear();
	m_mapPlayerDataPHX.clear();

	m_mapRewarded.clear();

	// LG-7 CWRanking
	/*8-29-23, War Ranking System reworked - ufdev*/
	m_mapCWRanking.clear();
	m_vecCWRanking.clear();
	m_mapCWResuRanking.clear();
	m_vecCWResuRanking.clear();
	m_mapClubRanking.clear();
	m_vecClubRanking.clear();

	for( int i=0; i<TYRANNY_TOWER_SIZE; ++i )
		m_sTowerData[i].wOwner = TYRANNY_SCHOOL_SIZE;

	m_bValidInstance = FALSE;
	m_bGuildScoreRound = FALSE;
	m_ullGuildScoreEventKey = 0;
}

void GLPVPTyrannyField::DoStateRegister()
{
	CTime cStart = CTime::GetCurrentTime();
	m_bGuildScoreRound = m_sGuildScoreSchedule.IsScoreRound( cStart ) ? TRUE : FALSE;
	m_ullGuildScoreEventKey = m_sGuildScoreSchedule.MakeEventKey( cStart, m_sMap.dwID );
	CDebugSet::ToFileWithTime( "_guild_event_score.txt",
		"Tyranny registration eligible:%d eventkey:%I64u",
		m_bGuildScoreRound, m_ullGuildScoreEventKey );

	//clear data at register start
	m_mapPlayerDataSG.clear();
	m_mapPlayerDataMP.clear();
	m_mapPlayerDataPHX.clear();

	m_mapRewarded.clear();

	// LG-7 CWRanking
	/*8-29-23, War Ranking System reworked - ufdev*/
	m_mapCWRanking.clear();
	m_vecCWRanking.clear();
	m_mapCWResuRanking.clear();
	m_vecCWResuRanking.clear();
	m_mapClubRanking.clear();
	m_vecClubRanking.clear();

	m_emState = TYRANNY_STATE_REGISTER;

	GLGaeaServer::GetInstance().GetConsoleMsg()->Write( "GLPVPTyrannyField Change State to Register Start" );
	CDebugSet::ToFileWithTime( "_pvptyranny.txt", "GLPVPTyrannyField Change State to Register Start" );
}

void GLPVPTyrannyField::DoStateBattle()
{
	//reset towers on land
	PGLLANDMAN pland = GLGaeaServer::GetInstance().GetByMapID( m_sMap );
	if ( pland )
		pland->ResetTyrannyTower();

	//reset tower owner
	for( int i=0; i<TYRANNY_TOWER_SIZE; ++i )
		m_sTowerData[i].wOwner = TYRANNY_SCHOOL_SIZE;

	m_emState = TYRANNY_STATE_BATTLE;

	GLGaeaServer::GetInstance().GetConsoleMsg()->Write( "GLPVPTyrannyField Change State to Battle Start" );
	CDebugSet::ToFileWithTime( "_pvptyranny.txt", "GLPVPTyrannyField Change State to Battle Start" );
}
/*Announce topranking */
void GLPVPTyrannyField::AnnounceClubRankingTyranny()
{
	UpdateCWRanking();
    DWORD dwParticipants=(DWORD)(m_mapPlayerDataSG.size()+m_mapPlayerDataMP.size()+m_mapPlayerDataPHX.size());

    // ????????????
    {
        CString strHeader;
        strHeader.Format(_T("\x3D\x3D\x3D\x3D\x3D\x3D\x20\xCD\xD1\xB9\xB4\xD1\xBA\xA1\xD4\xC5\xB4\xEC\x20\x54\x79\x72\x61\x6E\x6E\x79\x20\x7C\x20\xBC\xD9\xE9\xE0\xA2\xE9\xD2\xC3\xE8\xC7\xC1\x3A\x20\x25\x75\x20\xA4\xB9\x20\x3D\x3D\x3D\x3D\x3D\x3D"),dwParticipants);
        GLMSG::SNET_SERVER_GENERALCHAT NetMsgGen;
        NetMsgGen.SETTEXT(strHeader.GetString());
        NetMsgGen.bNotify = true;
        NetMsgGen.iColor = 6;
        GLGaeaServer::GetInstance().SENDTOALLCLIENT(&NetMsgGen);
    }

    // ???????????? 1-10
    int nAnnounce = m_vecClubRanking.size() < 10 ? (int)m_vecClubRanking.size() : 10;
    for (int i = 0; i < nAnnounce; ++i)
    {
        const SCW_RANKING& clubRank = m_vecClubRanking[i];
        CString strLine;
		int nPointHalf = GuildEventRankPointHalf( i+1 );
		if ( m_bGuildScoreRound && clubRank.wKill >= m_sGuildScoreSchedule.m_dwMinKills && nPointHalf > 0 )
		{
			GLDBMan* pDBMan = GLGaeaServer::GetInstance().GetDBMan();
			int nTotalHalf = pDBMan ? pDBMan->AddGuildEventScore(
				GUILD_EVENT_SCORE_TYRANNY, m_ullGuildScoreEventKey, clubRank.dwCharID,
				i+1, nPointHalf, clubRank.wKill, clubRank.wDead ) : 0;
			CDebugSet::ToFileWithTime( "_guild_event_score.txt",
				"Tyranny key:%I64u rank:%d club:%u name:%s pointHalf:%d totalHalf:%d kill:%u death:%u",
				m_ullGuildScoreEventKey, i+1, clubRank.dwCharID, clubRank.szChaName,
				nPointHalf, nTotalHalf, clubRank.wKill, clubRank.wDead );
			if ( nTotalHalf < 0 ) continue;
			if ( nTotalHalf > 0 )
				strLine.Format(_T("\xCD\xD1\xB9\xB4\xD1\xBA\x20\x25\x64\x3A\x20\x25\x73\x20\x7C\x20\xC3\xCD\xBA\xB9\xD5\xE9\x20\x2B\x25\x64\x2E\x25\x64\x20\x7C\x20\xCA\xD0\xCA\xC1\x20\x25\x64\x2E\x25\x64\x20\x7C\x20\xA6\xE8\xD2\x2F\xB5\xD2\xC2\x20\x25\x75\x2F\x25\x75"),
					i+1, clubRank.szChaName, nPointHalf/2, (nPointHalf%2)*5,
					nTotalHalf/2, (nTotalHalf%2)*5, clubRank.wKill, clubRank.wDead );
			else
				strLine.Format(_T("\xCD\xD1\xB9\xB4\xD1\xBA\x20\x25\x64\x3A\x20\x25\x73\x20\x7C\x20\xBA\xD1\xB9\xB7\xD6\xA1\xA4\xD0\xE1\xB9\xB9\xE4\xC1\xE8\xCA\xD3\xE0\xC3\xE7\xA8\x20\x7C\x20\xA6\xE8\xD2\x2F\xB5\xD2\xC2\x20\x25\x75\x2F\x25\x75"),
					i+1, clubRank.szChaName, clubRank.wKill, clubRank.wDead );
		}
		else
			strLine.Format(_T("\xCD\xD1\xB9\xB4\xD1\xBA\x20\x25\x64\x3A\x20\x25\x73\x20\x7C\x20\xA6\xE8\xD2\x20\x25\x75\x20\x7C\x20\xE4\xC1\xE8\xBC\xE8\xD2\xB9\xE0\xA1\xB3\xB1\xEC\xCA\xD0\xCA\xC1\xA4\xD0\xE1\xB9\xB9"),
				i+1, clubRank.szChaName, clubRank.wKill );

        GLMSG::SNET_SERVER_GENERALCHAT NetMsgGen;
        NetMsgGen.SETTEXT(strLine.GetString());
        NetMsgGen.bNotify = true;
        NetMsgGen.iColor = 6;
        GLGaeaServer::GetInstance().SENDTOALLCLIENT(&NetMsgGen);
    }
}

void GLPVPTyrannyField::DoStateReward( WORD wSchoolWinner )
{
	if ( m_bValidInstance )
	{
		//calculate final scores
		ScoreCalculate( m_mapPlayerDataSG, wSchoolWinner );
		ScoreCalculate( m_mapPlayerDataMP, wSchoolWinner );
		ScoreCalculate( m_mapPlayerDataPHX, wSchoolWinner );

		//sort rankings per school
		CalculateRankingSchool();

		//sort overall rank
		CalculateRankingAll();

		//send rankings to all players on map
		RankingSend();
	/*Announce topranking */
		AnnounceClubRankingTyranny();

		//send contribution points
		PointSend();

		//check reward
		GetRewards( wSchoolWinner );

		//send rewards
		RewardSend();

		//check if rewards were sent
		CheckRewards();
	}
	
	m_emState = TYRANNY_STATE_REWARD;

	GLGaeaServer::GetInstance().GetConsoleMsg()->Write( "GLPVPTyrannyField Change State to Award Start" );
	CDebugSet::ToFileWithTime( "_pvptyranny.txt", "GLPVPTyrannyField Change State to Award Start" );
}

void GLPVPTyrannyField::DoStateEnd()
{
	m_mapPlayerDataSG.clear();
	m_mapPlayerDataMP.clear();
	m_mapPlayerDataPHX.clear();

	m_mapRewarded.clear();

	// LG-7 CWRanking
	/*8-29-23, War Ranking System reworked - ufdev*/
	m_mapCWRanking.clear();
	m_vecCWRanking.clear();
	m_mapCWResuRanking.clear();
	m_vecCWResuRanking.clear();
	m_mapClubRanking.clear();
	m_vecClubRanking.clear();

	m_emState = TYRANNY_STATE_ENDED;

	GLGaeaServer::GetInstance().GetConsoleMsg()->Write( "GLPVPTyrannyField Change State to Event End" );
	CDebugSet::ToFileWithTime( "_pvptyranny.txt", "GLPVPTyrannyField Change State to Event End" );
}

/*global buffs map setting, Juver, 2018/01/23 */
void GLPVPTyrannyField::RequestInfoPC( DWORD dwCharID, BOOL bTyrannyMap, BOOL bDisableSystemBuffs )
{
	PGLCHAR pchar = GLGaeaServer::GetInstance().GetCharID( dwCharID );
	if ( !pchar )	return;

	GLMSG::SNET_TYRANNY_F2A_BATTLEINFO_PC netmsg2agent;
	netmsg2agent.dwCharID = dwCharID;
	netmsg2agent.bTyrannyMap = bTyrannyMap;
	netmsg2agent.bDisableSystemBuffs = bDisableSystemBuffs;
	GLGaeaServer::GetInstance().SENDTOAGENT( &netmsg2agent );
}

TYRANNY_PLAYER_DATA* GLPVPTyrannyField::PlayerDataGet( DWORD dwCharID )
{
	if ( dwCharID == TYRANNY_PLAYER_NULL ) return NULL;

	{
		TYRANNY_PLAYER_DATA_MAP_ITER iterdata = m_mapPlayerDataSG.find( dwCharID );
		if( iterdata != m_mapPlayerDataSG.end() ){
			return &(*iterdata).second;
		}
	}

	{
		TYRANNY_PLAYER_DATA_MAP_ITER iterdata = m_mapPlayerDataMP.find( dwCharID );
		if( iterdata != m_mapPlayerDataMP.end() ){
			return &(*iterdata).second;
		}
	}

	{
		TYRANNY_PLAYER_DATA_MAP_ITER iterdata = m_mapPlayerDataPHX.find( dwCharID );
		if( iterdata != m_mapPlayerDataPHX.end() ){
			return &(*iterdata).second;
		}
	}

	return NULL;
};

void GLPVPTyrannyField::PlayerRevive( DWORD dwGaeaID, DWORD dwCharID )
{
	PGLCHAR pchar = GLGaeaServer::GetInstance().GetCharID( dwCharID );
	if ( !pchar )	return;

	GLMSG::SNETPC_REQ_REVIVE_FB netmsgclient;

	if ( m_emState != TYRANNY_STATE_BATTLE &&
		m_emState != TYRANNY_STATE_REWARD )
	{
		netmsgclient.emFB = EMREQ_REVIVE_FB_FAIL;
		GLGaeaServer::GetInstance().SENDTOCLIENT( pchar->m_dwClientID, &netmsgclient );
		return;
	}
	
	BOOL brevive = pchar->PVPTyrannyRevive( m_wSchoolGate[pchar->m_wSchool] );
	if ( !brevive )
	{
		netmsgclient.emFB = EMREQ_REVIVE_FB_FAIL;
		GLGaeaServer::GetInstance().SENDTOCLIENT( pchar->m_dwClientID, &netmsgclient );
	}
}

void GLPVPTyrannyField::GetRewards( WORD wSchoolWinner )
{
	m_mapRewarded.clear();

	if ( wSchoolWinner >= TYRANNY_SCHOOL_SIZE )	return;

	for( TYRANNY_PLAYER_DATA_MAP_ITER iterplayer = m_mapPlayerDataSG.begin(); 
		iterplayer != m_mapPlayerDataSG.end(); ++ iterplayer )
	{
		const TYRANNY_PLAYER_DATA& splayerdata = (*iterplayer).second;
		if ( splayerdata.wRankAll == 0 )						continue;
		//if ( splayerdata.dwScoreTotal < m_wRewardLimitScore )	continue;
		//if ( splayerdata.wInfoSchool != wSchoolWinner )		continue;
		if ( splayerdata.wInfoSchool == wSchoolWinner && splayerdata.dwScoreTotal < m_wRewardLimitScoreWin )			continue;
		if ( splayerdata.wInfoSchool != wSchoolWinner && splayerdata.dwScoreTotal < m_wRewardLimitScoreLost )			continue;

		TYRANNY_REWARD_DATA sdata;
		sdata.dwCharID = splayerdata.dwInfoCharID;
		sdata.sItemReward = (splayerdata.wInfoSchool == wSchoolWinner) ? m_sItemRewardWin:m_sItemRewardLost;
		sdata.bSent = false;
		m_mapRewarded.insert( std::make_pair( sdata.dwCharID, sdata ) );
	}

	for( TYRANNY_PLAYER_DATA_MAP_ITER iterplayer = m_mapPlayerDataMP.begin(); 
		iterplayer != m_mapPlayerDataMP.end(); ++ iterplayer )
	{
		const TYRANNY_PLAYER_DATA& splayerdata = (*iterplayer).second;
		if ( splayerdata.wRankAll == 0 )						continue;
		//if ( splayerdata.dwScoreTotal < m_wRewardLimitScore )	continue;
		//if ( splayerdata.wInfoSchool != wSchoolWinner )		continue;
		if ( splayerdata.wInfoSchool == wSchoolWinner && splayerdata.dwScoreTotal < m_wRewardLimitScoreWin )			continue;
		if ( splayerdata.wInfoSchool != wSchoolWinner && splayerdata.dwScoreTotal < m_wRewardLimitScoreLost )			continue;

		TYRANNY_REWARD_DATA sdata;
		sdata.dwCharID = splayerdata.dwInfoCharID;
		sdata.sItemReward = (splayerdata.wInfoSchool == wSchoolWinner) ? m_sItemRewardWin:m_sItemRewardLost;
		sdata.bSent = false;
		m_mapRewarded.insert( std::make_pair( sdata.dwCharID, sdata ) );
	}

	for( TYRANNY_PLAYER_DATA_MAP_ITER iterplayer = m_mapPlayerDataPHX.begin(); 
		iterplayer != m_mapPlayerDataPHX.end(); ++ iterplayer )
	{
		const TYRANNY_PLAYER_DATA& splayerdata = (*iterplayer).second;
		if ( splayerdata.wRankAll == 0 )						continue;
		//if ( splayerdata.dwScoreTotal < m_wRewardLimitScore )	continue;
		//if ( splayerdata.wInfoSchool != wSchoolWinner )		continue;
		if ( splayerdata.wInfoSchool == wSchoolWinner && splayerdata.dwScoreTotal < m_wRewardLimitScoreWin )			continue;
		if ( splayerdata.wInfoSchool != wSchoolWinner && splayerdata.dwScoreTotal < m_wRewardLimitScoreLost )			continue;

		TYRANNY_REWARD_DATA sdata;
		sdata.dwCharID = splayerdata.dwInfoCharID;
		sdata.sItemReward = (splayerdata.wInfoSchool == wSchoolWinner) ? m_sItemRewardWin:m_sItemRewardLost;
		sdata.bSent = false;
		m_mapRewarded.insert( std::make_pair( sdata.dwCharID, sdata ) );
	}
}

void GLPVPTyrannyField::RewardSend()
{
	if ( m_mapRewarded.empty() )				return;

	for( TYRANNY_REWARD_MAP_ITER iterreward = m_mapRewarded.begin();
		iterreward != m_mapRewarded.end();
		++ iterreward )
	{
		TYRANNY_REWARD_DATA &sReward = (*iterreward).second; 
		PGLCHAR pChar = GLGaeaServer::GetInstance().GetCharID( sReward.dwCharID );
		if ( !pChar )	continue;

		SITEM* pitem_reward = GLItemMan::GetInstance().GetItem( sReward.sItemReward );
		if ( !pitem_reward )	continue;

		SITEMCUSTOM sITEM_NEW;
		sITEM_NEW.sNativeID = sReward.sItemReward;
		sITEM_NEW.tBORNTIME = CTime::GetCurrentTime().GetTime();
		sITEM_NEW.cGenType = EMGEN_SYSTEM;
		sITEM_NEW.cChnID = (BYTE)GLGaeaServer::GetInstance().GetServerChannel();
		sITEM_NEW.cFieldID = (BYTE)GLGaeaServer::GetInstance().GetFieldSvrID();
		sITEM_NEW.lnGenNum = GLITEMLMT::GetInstance().RegItemGen ( sITEM_NEW.sNativeID, (EMITEMGEN)sITEM_NEW.cGenType );

		/*item color, Juver, 2018/01/08 */
		SITEM* pitem_data_check = GLItemMan::GetInstance().GetItem( sITEM_NEW.sNativeID );
		if ( pitem_data_check && pitem_data_check->sBasicOp.bItemColor )
		{
			sITEM_NEW.wColor1 = pitem_data_check->sBasicOp.wItemColor1;
			sITEM_NEW.wColor2 = pitem_data_check->sBasicOp.wItemColor2;
		}

		CItemDrop cDropItem;
		cDropItem.sItemCustom = sITEM_NEW;
		if ( pChar->IsInsertToInvenEx ( &cDropItem ) )
		{
			pChar->InsertToInvenEx ( &cDropItem );
			GLITEMLMT::GetInstance().ReqItemRoute ( sITEM_NEW, ID_CLUB, pChar->m_dwGuild, ID_CHAR, pChar->m_dwCharID, EMITEM_ROUTE_SYSTEM, sITEM_NEW.wTurnNum );
			sReward.bSent = TRUE;

			/*ufdev log regis and reward tyranny*/
			CDebugSet::ToFileWithTime( "RewardTyranny.txt", "ChaNum:%u ChaName:%s ItemName:%s", pChar->m_dwCharID, pChar->m_szName, pitem_reward->GetName() );
		}
	}
}

void GLPVPTyrannyField::PointSend()
{
	TYRANNY_PLAYER_DATA_VEC vecdata;
	vecdata.reserve( m_mapPlayerDataSG.size() + m_mapPlayerDataMP.size() + m_mapPlayerDataPHX.size() );

	for( TYRANNY_PLAYER_DATA_MAP_ITER iterplayer = m_mapPlayerDataSG.begin(); 
		iterplayer != m_mapPlayerDataSG.end(); ++ iterplayer ){
			const TYRANNY_PLAYER_DATA& splayerdata = (*iterplayer).second;
			if ( splayerdata.wRewardPoint == 0 )	continue;
			vecdata.push_back( splayerdata );
	}

	for( TYRANNY_PLAYER_DATA_MAP_ITER iterplayer = m_mapPlayerDataMP.begin(); 
		iterplayer != m_mapPlayerDataMP.end(); ++ iterplayer ){
			const TYRANNY_PLAYER_DATA& splayerdata = (*iterplayer).second;
			if ( splayerdata.wRewardPoint == 0 )	continue;
			vecdata.push_back( splayerdata );
	}

	for( TYRANNY_PLAYER_DATA_MAP_ITER iterplayer = m_mapPlayerDataPHX.begin(); 
		iterplayer != m_mapPlayerDataPHX.end(); ++ iterplayer ){
			const TYRANNY_PLAYER_DATA& splayerdata = (*iterplayer).second;
			if ( splayerdata.wRewardPoint == 0 )	continue;
			vecdata.push_back( splayerdata );
	}

	for ( size_t i=0; i<vecdata.size(); ++i )
	{
		const TYRANNY_PLAYER_DATA& splayer_data = vecdata[i];

		PGLCHAR pchar = GLGaeaServer::GetInstance().GetCharID( splayer_data.dwInfoCharID );
		if ( !pchar ) continue;

		pchar->m_llContributionPoint += splayer_data.wRewardPoint;

		GLMSG::SNETPC_UPDATE_CONTRIBUTION_POINT netmsgclient;
		netmsgclient.bNotice = true;
		netmsgclient.llPoint = pchar->m_llContributionPoint;
		GLGaeaServer::GetInstance().SENDTOCLIENT( pchar->m_dwClientID, &netmsgclient );
	}
}

void GLPVPTyrannyField::CheckRewards()
{
	for( TYRANNY_REWARD_MAP_ITER iterreward = m_mapRewarded.begin();
		iterreward != m_mapRewarded.end();
		++ iterreward )
	{
		TYRANNY_REWARD_DATA &sReward = (*iterreward).second; 

		if( !sReward.bSent )
		{
			CDebugSet::ToFileWithTime( "_pvptyranny.txt", "GLPVPTyrannyField Failed to insert reward to :%d item[%d~%d]", sReward.dwCharID, sReward.sItemReward.wMainID, sReward.sItemReward.wSubID );
		}
	}
}

void GLPVPTyrannyField::TowerCapture( SNATIVEID sidMob, WORD wSchool )
{
	if ( wSchool >= TYRANNY_SCHOOL_SIZE )		return;
	if ( m_emState != TYRANNY_STATE_BATTLE )	return;

	GLMSG::SNETPC_TYRANNY_F2A_TOWER_CAPTURE netmsgagent;
	netmsgagent.sidMob = sidMob;
	netmsgagent.wSchool = wSchool;
	GLGaeaServer::GetInstance().SENDTOAGENT( &netmsgagent );
}

