#include "StdAfx.h"
#include "./GLPVPEmperiumAgent.h"
#include "./GLAgentServer.h"
#include "./GLAGLandMan.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

GLPVPEmperiumAgent& GLPVPEmperiumAgent::GetInstance()
{
	static GLPVPEmperiumAgent cInstance;
	return cInstance;
}

void GLPVPEmperiumAgent::LoadEvent( std::string strFile )
{
	//if ( !RPARAM::bEventEmperium )	return;

	ResetData();

	bool bok = Load( strFile );
	if ( bok )
	{
		FindScheduleFirst();
	}
}

bool GLPVPEmperiumAgent::SetMapState ()
{
	if( m_sMap.IsValidNativeID() )
	{
		GLAGLandMan *plandman = GLAgentServer::GetInstance().GetByMapID ( m_sMap );
		if ( plandman )
			plandman->m_bPVPEmperiumMap = true;
	}

	return true;
}

bool GLPVPEmperiumAgent::FrameMove ( float fElaps )
{
	if ( GLCONST_CHAR::bPKLESS )	return false;
	if ( m_vecSchedule.empty() )	return false;

	if ( IsEnded() )
	{
		if ( m_sScheduleNext.dwIndex != EMPERIUM_SCHEDULE_NONE )
		{
			CTime ctimecur = CTime::GetCurrentTime();
			if ( m_sScheduleNext.sStartSched.wStartDay == (WORD)ctimecur.GetDayOfWeek() &&
				m_sScheduleNext.sStartSched.wStartHour == (WORD)ctimecur.GetHour() &&
				m_sScheduleNext.sStartSched.wStartMinute == (WORD)ctimecur.GetMinute() )
			{
				SetEventState( EMPERIUM_STATE_REGISTER );
			}
		}
	}


	if ( IsRegister() )
	{
		m_fTimer += fElaps;
		m_fRemain -= fElaps;

		NotifyTimeToStart( m_fRemain );	

		if ( m_fTimer >= (float)m_wRegisterTime ){
			SetEventState( EMPERIUM_STATE_BATTLE );
		}
	}

	if ( IsBattle() )
	{
		m_fTimer += fElaps;
		m_fRemain -= fElaps;

		if ( m_fTimer >= (float)m_wBattleTime ){
			SetEventState( EMPERIUM_STATE_REWARD );
		}
	}

	if ( IsReward() )
	{
		m_fTimer += fElaps;
		m_fRemain -= fElaps;

		if ( m_fTimer >= (float)m_wRewardTime ){
			SetEventState( EMPERIUM_STATE_ENDED );
		}
	}

	if ( m_bMoveIn && IsBattle() )
	{
		m_fMoveTimer += fElaps;
		m_fMoveTimerTotal += fElaps;

		if( m_fMoveTimer >= 0.2f )
		{
			MapMoveInPlayer();
			m_fMoveTimer = 0.0f;
		}

		if ( m_fMoveTimerTotal >= 300.0f )
		{
			m_bMoveIn = false;
			m_fMoveTimer = 0.0f;
			m_fMoveTimerTotal = 0.0f;
		}

		if ( m_vecPlayerMove.empty() )
		{
			m_bMoveIn = false;
			m_fMoveTimer = 0.0f;
			m_fMoveTimerTotal = 0.0f;
		}

	}

	/*if( m_bPlayerMoveToBase && IsBattle() )
	{
		m_fPlayerMoveToBaseTimer += fElaps;

		if( m_fPlayerMoveToBaseTimer >= 0.1f )
		{
			PlayerMoveToBase();
			m_fPlayerMoveToBaseTimer = 0.0f;
		}

		if ( m_vecPlayerMove.empty() )
		{
			m_bPlayerMoveToBase = false;
			m_fPlayerMoveToBaseTimer = 0.0f;
		}
	}*/

	if ( m_bMoveOut && IsEnded() )
	{
		m_fMoveTimer += fElaps;
		m_fMoveTimerTotal += fElaps;

		if( m_fMoveTimer >= 0.2f )
		{
			MapMoveOutPlayer();
			m_fMoveTimer = 0.0f;
		}

		if ( m_fMoveTimerTotal >= 300.0f )
		{
			m_bMoveOut = false;
			m_fMoveTimer = 0.0f;
			m_fMoveTimerTotal = 0.0f;
		}

		if ( m_vecPlayerMove.empty() )
		{
			m_bMoveOut = false;
			m_fMoveTimer = 0.0f;
			m_fMoveTimerTotal = 0.0f;
		}
	}

	return true;
}

void GLPVPEmperiumAgent::SetEventState( EMPERIUM_STATE emState )
{
	std::string streventstate[EMPERIUM_STATE_SIZE] = 
	{
		"Event End",
		"Register Start",
		"Battle Start",
		"Award Start"
	};

	GLAgentServer::GetInstance().CONSOLEMSG_WRITE( "GLPVPEmperiumAgent Change State to '%s'", streventstate[emState].c_str() );
	CDebugSet::ToFileWithTime( "_pvpemperium.txt", "GLPVPEmperiumAgent Change State to '%s'", streventstate[emState].c_str() );

	switch( emState )
	{
	case EMPERIUM_STATE_ENDED:
		{
			DoStateEnd();
		}break;

	case EMPERIUM_STATE_REGISTER:
		{
			DoStateRegister();
		}break;

	case EMPERIUM_STATE_BATTLE:
		{
			DoStateBattle();
		}break;

	case EMPERIUM_STATE_REWARD:
		{
			DoStateReward();
		}break;
	};

	m_emState = emState;
}

void GLPVPEmperiumAgent::ResetData()
{
	m_emState = EMPERIUM_STATE_ENDED;
	m_sScheduleNext = EMPERIUM_SCHED_NEXT();
	m_vecSchedule.clear();

	for( int i=0; i<EMPERIUM_SCHOOL_SIZE; ++i )
	{
		m_sEmperiumScore[i].Reset();
		m_sEmperiumScore[i].wSchool = i;
	}

	m_sEmperiumData.dwGuiID = CLUB_NULL;
	m_sEmperiumData.dwGuiIDMarkVer = 0;
	m_sEmperiumData.strGuiIDName = "";

	m_dwGuiIDLastWinner = CLUB_NULL;
	m_dwGuiIDMarkVerLastWiner = 0;
	m_strGuiIDNameLastWinner = "";

	for( int i=0; i<EMPERIUM_MINI_RANKING_NUM; ++i )
		m_sLastTop[i] = EMPERIUM_PLAYER_DATA();

	m_vecPlayerMove.clear();
	m_mapPlayerDataSG.clear();
	m_mapPlayerDataMP.clear();
	m_mapPlayerDataPHX.clear();
	m_vecPlayerDataQueueSG.clear();
	m_vecPlayerDataQueueMP.clear();
	m_vecPlayerDataQueuePHX.clear();

	m_bMoveIn = false;
	m_bMoveOut = false;

	m_fMoveTimer = 0.0f;
	m_fMoveTimerTotal = 0.0f;

	/*PVPTyranny enemy resu, EJCode, 2018/10/21 */
	m_bDisableOtherSchoolResu = FALSE;

	/*PVPTyranny disable score self heal, EJCode, 2018/11/28 */
	m_bDisableScoreSelfHeal = FALSE;
}

void GLPVPEmperiumAgent::DoStateRegister()
{
	m_wLastNotifyTime = 0;
	m_fTimer	= 0.0f;
	m_fRemain	= (float)m_wRegisterTime;

	m_vecPlayerMove.clear();
	m_mapPlayerDataSG.clear();
	m_mapPlayerDataMP.clear();
	m_mapPlayerDataPHX.clear();
	m_vecPlayerDataQueueSG.clear();
	m_vecPlayerDataQueueMP.clear();
	m_vecPlayerDataQueuePHX.clear();

	GLMSG::SNET_EMPERIUM_A2FC_STATE_REGISTER netmsgstate;
	netmsgstate.fTime = m_fRemain;
	GLAgentServer::GetInstance().SENDTOCHANNEL ( &netmsgstate, 0 );
	GLAgentServer::GetInstance().SENDTOALLCLIENT ( &netmsgstate );

	GLMSG::SNET_EMPERIUM_A2FC_NEXTSCHED netmsgschedule;
	netmsgschedule.sScheduleNext = m_sScheduleNext;
	GLAgentServer::GetInstance().SENDTOCHANNEL( &netmsgschedule, 0 );
	GLAgentServer::GetInstance().SENDTOALLCLIENT( &netmsgschedule );
}

void GLPVPEmperiumAgent::DoStateBattle()
{
	m_fTimer	= 0.0f;
	m_fRemain	= (float)m_wBattleTime;

	m_sEmperiumData.dwGuiID = CLUB_NULL;
	m_sEmperiumData.dwGuiIDMarkVer = 0;
	m_sEmperiumData.strGuiIDName = "";

	//reset emperium scores
	for( int i=0; i<EMPERIUM_SCHOOL_SIZE; ++i )
	{
		m_sEmperiumScore[i].Reset();
		m_sEmperiumScore[i].wSchool = i;
	}

	m_dwGuiIDLastWinner = CLUB_NULL;
	m_dwGuiIDMarkVerLastWiner = 0;
	m_strGuiIDNameLastWinner = "";

	for( int i=0; i<EMPERIUM_MINI_RANKING_NUM; ++i )
		m_sLastTop[i] = EMPERIUM_PLAYER_DATA();

	ProcessQueueDataAll( m_mapPlayerDataSG, m_vecPlayerDataQueueSG );
	ProcessQueueDataAll( m_mapPlayerDataMP, m_vecPlayerDataQueueMP );
	ProcessQueueDataAll( m_mapPlayerDataPHX, m_vecPlayerDataQueuePHX );

	CalculateBattleBuff();
	SendPlayerData();
	QueueMoveIn();

	GLMSG::SNET_EMPERIUM_A2FC_STATE_BATTLE netmsgstate;
	netmsgstate.fTime = m_fRemain;
	netmsgstate.wPlayerNum[EMPERIUM_SCHOOL_SG] = (WORD)m_mapPlayerDataSG.size();
	netmsgstate.wPlayerNum[EMPERIUM_SCHOOL_MP] = (WORD)m_mapPlayerDataMP.size();
	netmsgstate.wPlayerNum[EMPERIUM_SCHOOL_PHX] = (WORD)m_mapPlayerDataPHX.size();
	GLAgentServer::GetInstance().SENDTOCHANNEL ( &netmsgstate, 0 );
	GLAgentServer::GetInstance().SENDTOALLCLIENT ( &netmsgstate );
}

void GLPVPEmperiumAgent::DoStateReward()
{
	m_fTimer	= 0.0f;
	m_fRemain	= (float)m_wRewardTime;

	//get the winner
	CheckWinner();

	GLMSG::SNET_EMPERIUM_A2FC_STATE_REWARD netmsgstate;
	netmsgstate.fTime = m_fRemain;
	netmsgstate.dwWinnerGuiID = m_dwGuiIDLastWinner;
	netmsgstate.dwWinnerGuiIDMarkVer = m_dwGuiIDMarkVerLastWiner;
	StringCchCopy( netmsgstate.strWinnerGuiIDName, EMPERIUM_CLUBNAME_STRING_SIZE, m_strGuiIDNameLastWinner.c_str() );
	GLAgentServer::GetInstance().SENDTOCHANNEL ( &netmsgstate, 0 );
	GLAgentServer::GetInstance().SENDTOALLCLIENT ( &netmsgstate );
}

void GLPVPEmperiumAgent::DoStateEnd()
{
	GLMSG::SNET_EMPERIUM_A2FC_STATE_ENDED netmsgstate;
	GLAgentServer::GetInstance().SENDTOCHANNEL ( &netmsgstate, 0 );
	GLAgentServer::GetInstance().SENDTOALLCLIENT ( &netmsgstate );

	if ( FindScheduleNext() )
	{
		GLMSG::SNET_EMPERIUM_A2FC_NEXTSCHED netmsgschedule;
		netmsgschedule.sScheduleNext = m_sScheduleNext;
		GLAgentServer::GetInstance().SENDTOCHANNEL( &netmsgschedule, 0 );
		GLAgentServer::GetInstance().SENDTOALLCLIENT( &netmsgschedule );
	}

	QueueMoveOut();

	m_mapPlayerDataSG.clear();
	m_mapPlayerDataMP.clear();
	m_mapPlayerDataPHX.clear();
	m_vecPlayerDataQueueSG.clear();
	m_vecPlayerDataQueueMP.clear();
	m_vecPlayerDataQueuePHX.clear();
}

void GLPVPEmperiumAgent::NotifyTimeToStart( float fTime )
{
	WORD wremain = (WORD)m_fRemain;
	if( m_wLastNotifyTime == wremain )	return;

	bool bnotify = false;
	if ( wremain > 300 && ( wremain%300 == 0 ) )	
		bnotify = true;
	else if ( wremain > 0 && wremain <= 300 && ( wremain%60 == 0 ) )
		bnotify = true;

	if ( !bnotify )	return;

	m_wLastNotifyTime = wremain;

	GLMSG::SNET_EMPERIUM_A2C_TOBATTLE_TIME netmsgclient;
	netmsgclient.wTime = wremain / 60;
	GLAgentServer::GetInstance().SENDTOALLCLIENT ( &netmsgclient );
}

/*global buffs map setting, Juver, 2018/01/23 */
void GLPVPEmperiumAgent::RequestInfoPC( DWORD dwCharID, BOOL bEmperiumMap, BOOL bDisableSystemBuffs )
{
	PGLCHARAG pchar = GLAgentServer::GetInstance().GetCharID( dwCharID );
	if ( !pchar )	return;

	//event info
	GLMSG::SNET_EMPERIUM_A2C_BATTLEINFO_PC netmsgclient;
	netmsgclient.emState = m_emState;
	netmsgclient.fRemain = m_fRemain;
	netmsgclient.sScheduleNext = m_sScheduleNext;
	netmsgclient.wLevelReq = m_wLevelReq;
	netmsgclient.wPlayerLimit = m_wPlayerLimit;
	netmsgclient.wBattleTime = m_wBattleTime;

	//register info
	EMPERIUM_REGISTER_DATA* pplayerdata = PlayerDataGet( dwCharID );
	if ( pplayerdata ){
		netmsgclient.bRegistered = true;
	}

	EMPERIUM_REGISTER_DATA_QUEUE* pplayerqueue = PlayerQueueGet( dwCharID );
	if ( pplayerqueue ){
		netmsgclient.bRegistered = true;
		netmsgclient.bQueued = true;
		netmsgclient.wQueueNum = pplayerqueue->wQueueNum;
	}

	GLAgentServer::GetInstance().SENDTOCLIENT ( pchar->m_dwClientID, &netmsgclient );

	//last rankinfo
	GLMSG::SNETPC_EMPERIUM_A2C_RANKINFO_PC netmsglastrank;
	netmsglastrank.dwGuiIDLastWinner = m_dwGuiIDLastWinner;
	netmsglastrank.dwGuiIDMarkVerLastWinner = m_dwGuiIDMarkVerLastWiner;
	StringCchCopy( netmsglastrank.strGuiIDNameLastWinner, EMPERIUM_CLUBNAME_STRING_SIZE, m_strGuiIDNameLastWinner.c_str() );

	for( int i=0; i<EMPERIUM_MINI_RANKING_NUM; ++i )
		netmsglastrank.sPlayerData[i] = m_sLastTop[i];

	GLAgentServer::GetInstance().SENDTOCLIENT ( pchar->m_dwClientID, &netmsglastrank );

	if ( bEmperiumMap )
	{
		if ( m_bBattleBuff )
		{
			GLMSG::SNETPC_EMPERIUM_A2F_BUFF_BATTLE netmsgbuff;
			netmsgbuff.dwCharID = pchar->m_dwCharID;

			for ( int i=0; i<EMPERIUM_BATTLE_BUFF_NUM; ++i )
			{
				WORD _wLevel = m_wBattleBuffLevelIndex[pchar->m_wSchool];
				netmsgbuff.sBattleBuff[i].sidSkill = m_sBattleBuff[i].sidSkill;
				netmsgbuff.sBattleBuff[i].wLevel = m_sBattleBuff[i].wLevel[_wLevel];
			}

			GLAgentServer::GetInstance().SENDTOFIELDSVR ( pchar->m_nChannel, pchar->m_dwCurFieldSvr, &netmsgbuff );
		}
	}
}

void GLPVPEmperiumAgent::CalculateBattleBuff()
{
	//reset buff level
	for( int i=0; i<EMPERIUM_SCHOOL_SIZE; ++i )
		m_wBattleBuffLevelIndex[i] = 0;

	if ( m_wPlayerLimit > 0 )
	{
		{	//sg
			int nPlayerCnt = (int)m_mapPlayerDataSG.size();
			float fPercent = ((float)nPlayerCnt/(float)m_wPlayerLimit) * 10.0f; //1~10 %
			m_wBattleBuffLevelIndex[0] = static_cast <WORD> (std::floor(fPercent) );
		}

		{	//mp
			int nPlayerCnt = (int)m_mapPlayerDataMP.size();
			float fPercent = ((float)nPlayerCnt/(float)m_wPlayerLimit) * 10.0f; //1~10 %
			m_wBattleBuffLevelIndex[1] = static_cast <WORD> (std::floor(fPercent) );
		}

		{	//phx
			int nPlayerCnt = (int)m_mapPlayerDataPHX.size();
			float fPercent = ((float)nPlayerCnt/(float)m_wPlayerLimit) * 10.0f; //1~10 %
			m_wBattleBuffLevelIndex[2] = static_cast <WORD> (std::floor(fPercent) );
		}
	}

	for( int i=0; i<EMPERIUM_SCHOOL_SIZE; ++i )
	{
		if( m_wBattleBuffLevelIndex[i] >= 0 && m_wBattleBuffLevelIndex[i] < EMPERIUM_BATTLE_BUFF_LEVEL_NUM )
		{
			CDebugSet::ToFileWithTime( "_pvpemperium.txt", "GLPVPEmperiumAgent player buff levels index:%d level:%d", i, m_wBattleBuffLevelIndex[i] );
		}
		else
		{
			WORD wLast = m_wBattleBuffLevelIndex[i];
			m_wBattleBuffLevelIndex[i] = EMPERIUM_BATTLE_BUFF_LEVEL_NUM -1 ;
			CDebugSet::ToFileWithTime( "_pvpemperium.txt", "GLPVPEmperiumAgent player wrong buff levels index:%d level:%d corrected to level:%d", i, wLast, m_wBattleBuffLevelIndex[i] );
		}
	}
}