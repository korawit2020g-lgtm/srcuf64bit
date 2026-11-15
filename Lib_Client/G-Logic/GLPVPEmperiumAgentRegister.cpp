#include "StdAfx.h"
#include "./GLPVPEmperiumAgent.h"
#include "./GLAgentServer.h"


#ifdef _DEBUG
#define new DEBUG_NEW
#endif

EMPERIUM_REGISTER_DATA* GLPVPEmperiumAgent::PlayerDataGet( DWORD dwCharID )
{
	if ( dwCharID == EMPERIUM_PLAYER_NULL ) return NULL;

	{
		EMPERIUM_REGISTER_DATA_MAP_ITER iterdata = m_mapPlayerDataSG.find( dwCharID );
		if( iterdata != m_mapPlayerDataSG.end() ){
			return &(*iterdata).second;
		}
	}

	{
		EMPERIUM_REGISTER_DATA_MAP_ITER iterdata = m_mapPlayerDataMP.find( dwCharID );
		if( iterdata != m_mapPlayerDataMP.end() ){
			return &(*iterdata).second;
		}
	}

	{
		EMPERIUM_REGISTER_DATA_MAP_ITER iterdata = m_mapPlayerDataPHX.find( dwCharID );
		if( iterdata != m_mapPlayerDataPHX.end() ){
			return &(*iterdata).second;
		}
	}

	return NULL;
};

EMPERIUM_REGISTER_DATA_QUEUE* GLPVPEmperiumAgent::PlayerQueueGet( DWORD dwCharID )
{
	if ( dwCharID == EMPERIUM_PLAYER_NULL ) return NULL;

	for( size_t i=0; i<m_vecPlayerDataQueueSG.size(); ++i ){
		EMPERIUM_REGISTER_DATA_QUEUE sdata = m_vecPlayerDataQueueSG[i];
		if ( sdata.sPlayerData.dwInfoCharID == dwCharID ){
			return &m_vecPlayerDataQueueSG[i];
		}
	}

	for( size_t i=0; i<m_vecPlayerDataQueueMP.size(); ++i ){
		EMPERIUM_REGISTER_DATA_QUEUE sdata = m_vecPlayerDataQueueMP[i];
		if ( sdata.sPlayerData.dwInfoCharID == dwCharID ){
			return &m_vecPlayerDataQueueMP[i];
		}
	}

	for( size_t i=0; i<m_vecPlayerDataQueuePHX.size(); ++i ){
		EMPERIUM_REGISTER_DATA_QUEUE sdata = m_vecPlayerDataQueuePHX[i];
		if ( sdata.sPlayerData.dwInfoCharID == dwCharID ){
			return &m_vecPlayerDataQueuePHX[i];
		}
	}

	return NULL;
};

BOOL GLPVPEmperiumAgent::IsPlayerFull( EMPERIUM_REGISTER_DATA_MAP& mapData  )
{
	//unlimited team members
	if ( m_wPlayerLimit == 0 )	return FALSE;

	if ( mapData.size() >= m_wPlayerLimit )
		return TRUE;

	return FALSE;
}

BOOL GLPVPEmperiumAgent::IsPlayerReg( EMPERIUM_REGISTER_DATA_MAP& mapData, DWORD dwCharID )
{
	if ( dwCharID == EMPERIUM_PLAYER_NULL )	return FALSE;

	EMPERIUM_REGISTER_DATA_MAP_ITER iterdata = mapData.find( dwCharID );
	if( iterdata != mapData.end() ){
		return TRUE;
	}

	return FALSE;
}

BOOL GLPVPEmperiumAgent::IsPlayerQueue( EMPERIUM_REGISTER_DATA_QUEUE_VEC& vecData, DWORD dwCharID )
{
	if ( dwCharID == EMPERIUM_PLAYER_NULL )	return FALSE;

	for( size_t i=0; i<vecData.size(); ++i ){
		const EMPERIUM_REGISTER_DATA_QUEUE sdata = vecData[i];
		if ( sdata.sPlayerData.dwInfoCharID == dwCharID ){
			return TRUE;
			break;
		}
	}

	return FALSE;
}

BOOL GLPVPEmperiumAgent::InsertQueue( EMPERIUM_REGISTER_DATA_QUEUE_VEC& vecData, DWORD dwCharID, const char* szName, WORD wClass, WORD wSchool, DWORD dwGuiID, DWORD dwGuiIDMark, std::string strGuiIDName )
//BOOL GLPVPEmperiumAgent::InsertQueue( EMPERIUM_REGISTER_DATA_QUEUE_VEC& vecData, DWORD dwCharID, const char* szName, WORD wClass, WORD wSchool )
{
	if ( !szName )							return FALSE;
	if ( dwCharID == EMPERIUM_PLAYER_NULL )	return FALSE;
	if ( wClass >= GLCI_NUM_8CLASS )		return FALSE;
	if ( wSchool >= EMPERIUM_SCHOOL_SIZE )	return FALSE;
	if ( dwGuiID == CLUB_NULL )				return FALSE;
	if ( dwGuiIDMark == 0 )					return FALSE;
	if ( strGuiIDName == "" )				return FALSE;

	EMPERIUM_REGISTER_DATA_QUEUE sdata;
	sdata.sPlayerData.dwInfoCharID = dwCharID;
	sdata.sPlayerData.wInfoClass = wClass;
	sdata.sPlayerData.wInfoSchool = wSchool;
	sdata.sPlayerData.dwInfoGuiID = dwGuiID;
	sdata.sPlayerData.dwInfoGuiIDMark	= dwGuiIDMark;
	StringCchCopy( sdata.sPlayerData.szInfoGuiIDName, EMPERIUM_CLUBNAME_STRING_SIZE, strGuiIDName.c_str() );	/*ufdev 11-07-69*/ // was strInfoGuiIDName = strGuiIDName
	sdata.wQueueNum = (WORD)vecData.size() + 1;
	StringCchCopy( sdata.sPlayerData.szInfoCharName, EMPERIUM_CHARNAME_STRING_SIZE, szName );
	vecData.push_back( sdata );

	return TRUE;
}

BOOL GLPVPEmperiumAgent::InsertRegister( EMPERIUM_REGISTER_DATA_MAP& mapData, DWORD dwCharID, const char* szName, WORD wClass, WORD wSchool, DWORD dwGuiID, DWORD dwGuiIDMark, std::string strGuiIDName, BOOL bLateJoin )
//BOOL GLPVPEmperiumAgent::InsertRegister( EMPERIUM_REGISTER_DATA_MAP& mapData, DWORD dwCharID, const char* szName, WORD wClass, WORD wSchool, BOOL bLateJoin )
{
	if ( !szName )							return FALSE;
	if ( dwCharID == EMPERIUM_PLAYER_NULL )	return FALSE;
	if ( wClass >= GLCI_NUM_8CLASS )		return FALSE;
	if ( wSchool >= EMPERIUM_SCHOOL_SIZE )	return FALSE;
	//if ( dwGuiID == CLUB_NULL )				return FALSE;
	//if ( dwGuiIDMark == 0 )					return FALSE;
	//if ( strGuiIDName == "" )				return FALSE;

	EMPERIUM_REGISTER_DATA sdata;
	sdata.dwInfoCharID = dwCharID;
	sdata.wInfoClass = wClass;
	sdata.wInfoSchool = wSchool;
	sdata.dwInfoGuiID = dwGuiID;
	sdata.dwInfoGuiIDMark = dwGuiIDMark;
	StringCchCopy( sdata.szInfoGuiIDName, EMPERIUM_CLUBNAME_STRING_SIZE, strGuiIDName.c_str() );	/*ufdev 11-07-69*/ // was strInfoGuiIDName = strGuiIDName
	sdata.bLateJoin = bLateJoin;
	StringCchCopy( sdata.szInfoCharName, EMPERIUM_CHARNAME_STRING_SIZE, szName );
	mapData.insert( std::make_pair( sdata.dwInfoCharID, sdata ) );

	return TRUE;
}

BOOL GLPVPEmperiumAgent::DeleteRegister( DWORD dwCharID, EMPERIUM_REGISTER_DATA_MAP& mapData  )
{
	if ( dwCharID == EMPERIUM_PLAYER_NULL )	return FALSE;

	EMPERIUM_REGISTER_DATA_MAP_ITER iterdata = mapData.find( dwCharID );
	if( iterdata != mapData.end() ){
		mapData.erase( iterdata );
		return TRUE;
	}

	return FALSE;
}

BOOL GLPVPEmperiumAgent::DeleteQueue( DWORD dwCharID, EMPERIUM_REGISTER_DATA_QUEUE_VEC& vecData )
{
	if ( dwCharID == EMPERIUM_PLAYER_NULL )	return FALSE;

	for( size_t i=0; i<vecData.size(); ++i ){
		EMPERIUM_REGISTER_DATA_QUEUE sdata = vecData[i];
		if ( sdata.sPlayerData.dwInfoCharID == dwCharID ){
			vecData.erase( vecData.begin() + i );
			return TRUE;
			break;
		}
	}

	return FALSE;
}

void GLPVPEmperiumAgent::ProcessQueueData( EMPERIUM_REGISTER_DATA_MAP& mapData, EMPERIUM_REGISTER_DATA_QUEUE_VEC& vecData )
{
	if ( IsPlayerFull( mapData ) )	return;

	if ( vecData.size() <= 0 )	return;

	//get data from the very first vector entry
	EMPERIUM_REGISTER_DATA_QUEUE sdata = vecData[0];
	PGLCHARAG pcharmove = GLAgentServer::GetInstance().GetCharID( sdata.sPlayerData.dwInfoCharID );
	if ( pcharmove ){
		//insert to player data
		mapData.insert( std::make_pair( sdata.sPlayerData.dwInfoCharID, sdata.sPlayerData ) );

		//inform player moved from queue to registered
		GLMSG::SNETPC_EMPERIUM_A2C_QUEUE_MOVED netmsgclient;
		GLAgentServer::GetInstance().SENDTOCLIENT ( pcharmove->m_dwClientID, &netmsgclient );
	}

	//erase the entry from vector
	vecData.erase(vecData.begin());
}

void GLPVPEmperiumAgent::UpdateQueuePosition( EMPERIUM_REGISTER_DATA_QUEUE_VEC& vecData )
{
	if ( vecData.size() <= 0 )	return;

	//inform players of their current position in queue
	for( size_t i=0; i<vecData.size(); ++i ){
		EMPERIUM_REGISTER_DATA_QUEUE &sdata = vecData[i];
		sdata.wQueueNum = i + 1;

		PGLCHARAG pchar = GLAgentServer::GetInstance().GetCharID( sdata.sPlayerData.dwInfoCharID );
		if ( !pchar ) continue;

		GLMSG::SNETPC_EMPERIUM_A2C_QUEUE_UPDATE netmsgclient;
		netmsgclient.wQueueNum = sdata.wQueueNum;
		GLAgentServer::GetInstance().SENDTOCLIENT ( pchar->m_dwClientID, &netmsgclient );
	}
}

void GLPVPEmperiumAgent::ProcessQueueDataAll( EMPERIUM_REGISTER_DATA_MAP& mapData, EMPERIUM_REGISTER_DATA_QUEUE_VEC& vecData )
{
	//try to move the remaining queued players to registered
	if ( !IsPlayerFull( mapData ) )
	{
		while(1)
		{
			ProcessQueueData( mapData, vecData );
			if ( IsPlayerFull( mapData ) )
				break;

			if ( vecData.size() <= 0 )
				break;

			Sleep(0);
		}
	}

	//remove queued players
	for( size_t i=0; i<vecData.size(); ++i ){
		EMPERIUM_REGISTER_DATA_QUEUE sdata = vecData[i];

		PGLCHARAG pchar = GLAgentServer::GetInstance().GetCharID( sdata.sPlayerData.dwInfoCharID );
		if ( !pchar ) continue;

		GLMSG::SNETPC_EMPERIUM_A2C_REGISTER_FB netmsgfb;
		netmsgfb.emFB = EMPERIUM_REGISTER_FB_CANCEL_REG;
		GLAgentServer::GetInstance().SENDTOCLIENT ( pchar->m_dwClientID, &netmsgfb );
	}

	//clear
	vecData.clear();
}

void GLPVPEmperiumAgent::RequestPlayerRegister( DWORD dwCharID, WORD wLevel, BOOL bRegister )
{	
	PGLCHARAG pchar = GLAgentServer::GetInstance().GetCharID( dwCharID );
	if ( !pchar )	return;

	GLMSG::SNETPC_EMPERIUM_A2C_REGISTER_FB netmsgfb;

	//invalid charid
	if ( pchar->m_dwCharID != dwCharID ){
		netmsgfb.emFB = EMPERIUM_REGISTER_FB_INVALID_CHARID;
		GLAgentServer::GetInstance().SENDTOCLIENT ( pchar->m_dwClientID, &netmsgfb );
		return;
	}

	// /*ufdev emperium 22-07-69*/ allow register during REGISTER or BATTLE
	if ( m_emState != EMPERIUM_STATE_REGISTER && m_emState != EMPERIUM_STATE_BATTLE ){
		netmsgfb.emFB = EMPERIUM_REGISTER_FB_NOTPOSSIBLE;
		GLAgentServer::GetInstance().SENDTOCLIENT ( pchar->m_dwClientID, &netmsgfb );
		return;
	}

	// /*ufdev emperium 22-07-69*/ during battle do NOT allow unregister
	if ( m_emState == EMPERIUM_STATE_BATTLE && !bRegister ){
		netmsgfb.emFB = EMPERIUM_REGISTER_FB_NOTPOSSIBLE;
		GLAgentServer::GetInstance().SENDTOCLIENT ( pchar->m_dwClientID, &netmsgfb );
		return;
	}

	//register only available in channel 0 
	if ( pchar->m_nChannel != 0 ){
		netmsgfb.emFB = EMPERIUM_REGISTER_FB_INVALID_CHANNEL;
		GLAgentServer::GetInstance().SENDTOCLIENT ( pchar->m_dwClientID, &netmsgfb );
		return;
	}

	//player level too low
	if ( wLevel < m_wLevelReq ){
		netmsgfb.emFB = EMPERIUM_REGISTER_FB_LEVEL_LOW;
		GLAgentServer::GetInstance().SENDTOCLIENT ( pchar->m_dwClientID, &netmsgfb );
		return;
	}

	if ( bRegister && pchar->m_dwGuild == CLUB_NULL )
	{
		netmsgfb.emFB = EMPERIUM_REGISTER_FB_NO_CLUB;
		GLAgentServer::GetInstance().SENDTOCLIENT ( pchar->m_dwClientID, &netmsgfb );
		return;
	}

	// /*ufdev emperium 22-07-69*/ late register during battle, no queue
	if ( m_emState == EMPERIUM_STATE_BATTLE && bRegister )
	{
		EMPERIUM_REGISTER_DATA_MAP* pMapData = NULL;

		if ( pchar->m_wSchool == EMPERIUM_SCHOOL_SG )       pMapData = &m_mapPlayerDataSG;
		else if ( pchar->m_wSchool == EMPERIUM_SCHOOL_MP )  pMapData = &m_mapPlayerDataMP;
		else if ( pchar->m_wSchool == EMPERIUM_SCHOOL_PHX ) pMapData = &m_mapPlayerDataPHX;
		else
		{
			netmsgfb.emFB = EMPERIUM_REGISTER_FB_INVALID_SCHOOL;
			GLAgentServer::GetInstance().SENDTOCLIENT ( pchar->m_dwClientID, &netmsgfb );
			return;
		}

		if ( IsPlayerReg( *pMapData, pchar->m_dwCharID ) )
		{
			netmsgfb.emFB = EMPERIUM_REGISTER_FB_ALREADY_REG;
			GLAgentServer::GetInstance().SENDTOCLIENT ( pchar->m_dwClientID, &netmsgfb );
			return;
		}

		if ( IsPlayerFull( *pMapData ) )
		{
			netmsgfb.emFB = EMPERIUM_REGISTER_FB_INVALID_MAP;
			GLAgentServer::GetInstance().SENDTOCLIENT ( pchar->m_dwClientID, &netmsgfb );
			return;
		}

		GLClubMan &sClubMan = GLAgentServer::GetInstance().GetClubMan();
		GLCLUB *pCLUB = sClubMan.GetClub ( pchar->m_dwGuild );
		if ( !pCLUB )
		{
			netmsgfb.emFB = EMPERIUM_REGISTER_FB_NO_CLUB;
			GLAgentServer::GetInstance().SENDTOCLIENT ( pchar->m_dwClientID, &netmsgfb );
			return;
		}

		BOOL bInsert = InsertRegister(
			*pMapData,
			pchar->m_dwCharID,
			pchar->m_szName,
			CharClassToIndex( pchar->m_emClass ),
			pchar->m_wSchool,
			pCLUB->m_dwID,
			pCLUB->m_dwMarkVER,
			pCLUB->m_szName,
			TRUE );

		if ( bInsert )
		{
			EMPERIUM_REGISTER_DATA* pRegData = PlayerDataGet( pchar->m_dwCharID );
			if ( pRegData )
			{
				GLMSG::SNETPC_EMPERIUM_A2F_PLAYER_DATA net_msg_data;
				net_msg_data.ADDRANK( *pRegData );
				GLAgentServer::GetInstance().SENDTOCHANNEL( &net_msg_data, 0 );
			}

			CDebugSet::ToFileWithTime( "_pvpemperium.txt", "RequestPlayerRegister late join [%d]'%s'",
				pchar->m_dwCharID, pchar->m_szName );
		}

		netmsgfb.emFB = bInsert ? EMPERIUM_REGISTER_FB_REGISTERED : EMPERIUM_REGISTER_FB_FAILED;
		GLAgentServer::GetInstance().SENDTOCLIENT ( pchar->m_dwClientID, &netmsgfb );
		return;
	}

	if ( bRegister )
	{
		GLClubMan &sClubMan = GLAgentServer::GetInstance().GetClubMan();
		GLCLUB *pCLUB = sClubMan.GetClub ( pchar->m_dwGuild );
		if ( !pCLUB )
		{
			netmsgfb.emFB = EMPERIUM_REGISTER_FB_NO_CLUB;
			GLAgentServer::GetInstance().SENDTOCLIENT ( pchar->m_dwClientID, &netmsgfb );
			return;
		}

		if ( pchar->m_wSchool == EMPERIUM_SCHOOL_SG )
			PlayerRegister( pchar->m_dwCharID, m_mapPlayerDataSG, m_vecPlayerDataQueueSG );
		else if ( pchar->m_wSchool == EMPERIUM_SCHOOL_MP )
			PlayerRegister( pchar->m_dwCharID, m_mapPlayerDataMP, m_vecPlayerDataQueueMP );
		else if ( pchar->m_wSchool == EMPERIUM_SCHOOL_PHX )
			PlayerRegister( pchar->m_dwCharID, m_mapPlayerDataPHX, m_vecPlayerDataQueuePHX );
		else
		{
			netmsgfb.emFB = EMPERIUM_REGISTER_FB_INVALID_SCHOOL;
			GLAgentServer::GetInstance().SENDTOCLIENT ( pchar->m_dwClientID, &netmsgfb );
			return;
		}

		EMPERIUM_REGISTER_DATA* pdataregchk = PlayerDataGet( dwCharID );
		EMPERIUM_REGISTER_DATA_QUEUE* pdataqueuechk = PlayerQueueGet( dwCharID );
		if ( !pdataregchk && !pdataqueuechk ){
			CDebugSet::ToFileWithTime( "_pvpemperium.txt", "RequestPlayerRegister failed to register [%d]'%s'", 
				pchar->m_dwCharID, pchar->m_szName );
		}
	}
	else
	{
		if ( pchar->m_wSchool == EMPERIUM_SCHOOL_SG )
			CancelRegister( pchar->m_dwCharID, m_mapPlayerDataSG, m_vecPlayerDataQueueSG );
		else if ( pchar->m_wSchool == EMPERIUM_SCHOOL_MP )
			CancelRegister( pchar->m_dwCharID, m_mapPlayerDataMP, m_vecPlayerDataQueueMP );
		else if ( pchar->m_wSchool == EMPERIUM_SCHOOL_PHX )
			CancelRegister( pchar->m_dwCharID, m_mapPlayerDataPHX, m_vecPlayerDataQueuePHX );
		else
		{
			netmsgfb.emFB = EMPERIUM_REGISTER_FB_INVALID_SCHOOL;
			GLAgentServer::GetInstance().SENDTOCLIENT ( pchar->m_dwClientID, &netmsgfb );
			return;
		}

		EMPERIUM_REGISTER_DATA* pdataregchk = PlayerDataGet( dwCharID );
		EMPERIUM_REGISTER_DATA_QUEUE* pdataqueuechk = PlayerQueueGet( dwCharID );
		if ( pdataregchk || pdataqueuechk ){
			CDebugSet::ToFileWithTime( "_pvpemperium.txt", "RequestPlayerRegister failed to unregister [%d]'%s'", 
				pchar->m_dwCharID, pchar->m_szName );
		}
	}
}

void GLPVPEmperiumAgent::RequestPlayerCancelRegister( DWORD dwCharID )
{	
	if ( dwCharID == EMPERIUM_PLAYER_NULL )	return;
	if ( m_emState != EMPERIUM_STATE_REGISTER )	return;

	EMPERIUM_REGISTER_DATA* pdatareg = PlayerDataGet( dwCharID );
	if ( pdatareg )
	{
		WORD wplayerschool = pdatareg->wInfoSchool;

		if ( wplayerschool == EMPERIUM_SCHOOL_SG && DeleteRegister( dwCharID, m_mapPlayerDataSG ) )
		{
			ProcessQueueData( m_mapPlayerDataSG, m_vecPlayerDataQueueSG );
			UpdateQueuePosition( m_vecPlayerDataQueueSG );
		}
		else if ( wplayerschool == EMPERIUM_SCHOOL_MP && DeleteRegister( dwCharID, m_mapPlayerDataMP ) )
		{
			ProcessQueueData( m_mapPlayerDataMP, m_vecPlayerDataQueueMP );
			UpdateQueuePosition( m_vecPlayerDataQueueMP );
		}
		else if ( wplayerschool == EMPERIUM_SCHOOL_PHX && DeleteRegister( dwCharID, m_mapPlayerDataPHX ) )
		{
			ProcessQueueData( m_mapPlayerDataPHX, m_vecPlayerDataQueuePHX );
			UpdateQueuePosition( m_vecPlayerDataQueuePHX );
		}
	}

	EMPERIUM_REGISTER_DATA_QUEUE* pdataqueue = PlayerQueueGet( dwCharID );
	if ( pdataqueue )
	{
		WORD wplayerschool = pdataqueue->sPlayerData.wInfoSchool;

		if ( wplayerschool == EMPERIUM_SCHOOL_SG && DeleteQueue( dwCharID, m_vecPlayerDataQueueSG ) )
		{
			ProcessQueueData( m_mapPlayerDataSG, m_vecPlayerDataQueueSG );
			UpdateQueuePosition( m_vecPlayerDataQueueSG );
		}
		else if ( wplayerschool == EMPERIUM_SCHOOL_MP && DeleteQueue( dwCharID, m_vecPlayerDataQueueMP ) )
		{
			ProcessQueueData( m_mapPlayerDataMP, m_vecPlayerDataQueueMP );
			UpdateQueuePosition( m_vecPlayerDataQueueMP );
		}
		else if ( wplayerschool == EMPERIUM_SCHOOL_PHX && DeleteQueue( dwCharID, m_vecPlayerDataQueuePHX ) )
		{
			ProcessQueueData( m_mapPlayerDataPHX, m_vecPlayerDataQueuePHX );
			UpdateQueuePosition( m_vecPlayerDataQueuePHX );
		}
	}


	EMPERIUM_REGISTER_DATA* pdataregchk = PlayerDataGet( dwCharID );
	if ( pdataregchk ){
		CDebugSet::ToFileWithTime( "_pvpemperium.txt", "RequestPlayerCancelRegister failed to delete registered [%d]'%s'", 
			pdataregchk->dwInfoCharID, pdataregchk->szInfoCharName );
	}

	EMPERIUM_REGISTER_DATA_QUEUE* pdataqueuechk = PlayerQueueGet( dwCharID );
	if ( pdataqueuechk ){
		CDebugSet::ToFileWithTime( "_pvpemperium.txt", "RequestPlayerCancelRegister failed to delete queued [%d]'%s'", 
			pdataqueuechk->sPlayerData.dwInfoCharID, pdataqueuechk->sPlayerData.szInfoCharName );
	}

	return;
}

void GLPVPEmperiumAgent::PlayerRegister( DWORD dwCharID, EMPERIUM_REGISTER_DATA_MAP& mapData, EMPERIUM_REGISTER_DATA_QUEUE_VEC& vecData )
{
	PGLCHARAG pchar = GLAgentServer::GetInstance().GetCharID( dwCharID );
	if ( !pchar )	return;

	GLMSG::SNETPC_EMPERIUM_A2C_REGISTER_FB netmsgfb;

	//player already registered
	if ( IsPlayerReg( mapData, pchar->m_dwCharID ) ){
		netmsgfb.emFB = EMPERIUM_REGISTER_FB_ALREADY_REG;
		GLAgentServer::GetInstance().SENDTOCLIENT ( pchar->m_dwClientID, &netmsgfb );
		return;
	}

	//player already queued
	if ( IsPlayerQueue( vecData, pchar->m_dwCharID ) ){
		netmsgfb.emFB = EMPERIUM_REGISTER_FB_ALREADY_QUEUE;
		GLAgentServer::GetInstance().SENDTOCLIENT ( pchar->m_dwClientID, &netmsgfb );
		return;
	}

	if ( pchar->m_dwGuild == CLUB_NULL ) {
		netmsgfb.emFB = EMPERIUM_REGISTER_FB_NO_CLUB;
		GLAgentServer::GetInstance().SENDTOCLIENT ( pchar->m_dwClientID, &netmsgfb );
		return;
	}

	if ( IsPlayerFull( mapData ) ){
		//player map is full insert to queue instead
		GLCLUB *pClub = GLAgentServer::GetInstance().GetClubMan().GetClub ( pchar->m_dwGuild );
		if( pClub )
		{
			BOOL binsert = InsertQueue( vecData, pchar->m_dwCharID, pchar->m_szName, CharClassToIndex( pchar->m_emClass ), pchar->m_wSchool, pClub->m_dwID, pClub->m_dwMarkVER, pClub->m_szName );
			if ( binsert )
			{
				netmsgfb.emFB = EMPERIUM_REGISTER_FB_QUEUED;
				netmsgfb.wQueueNum = (WORD)vecData.size();
				GLAgentServer::GetInstance().SENDTOCLIENT ( pchar->m_dwClientID, &netmsgfb );
				return;

			}
		}
		else
		{
			netmsgfb.emFB = EMPERIUM_REGISTER_FB_NO_CLUB;
			GLAgentServer::GetInstance().SENDTOCLIENT ( pchar->m_dwClientID, &netmsgfb );
			return;
		}
	}
	else
	{
		GLCLUB *pClub = GLAgentServer::GetInstance().GetClubMan().GetClub ( pchar->m_dwGuild );
		if( pClub )
		{
			BOOL binsert = InsertRegister( mapData, pchar->m_dwCharID, pchar->m_szName, CharClassToIndex( pchar->m_emClass ), pchar->m_wSchool, pClub->m_dwID, pClub->m_dwMarkVER, pClub->m_szName, FALSE);
			if ( binsert )
			{
				netmsgfb.emFB = EMPERIUM_REGISTER_FB_REGISTERED;
				GLAgentServer::GetInstance().SENDTOCLIENT ( pchar->m_dwClientID, &netmsgfb );
				return;
			}
		}
		else
		{
			netmsgfb.emFB = EMPERIUM_REGISTER_FB_NO_CLUB;
			GLAgentServer::GetInstance().SENDTOCLIENT ( pchar->m_dwClientID, &netmsgfb );
			return;
		}
	}

	netmsgfb.emFB = EMPERIUM_REGISTER_FB_FAILED;
	GLAgentServer::GetInstance().SENDTOCLIENT ( pchar->m_dwClientID, &netmsgfb );
}

void GLPVPEmperiumAgent::CancelRegister( DWORD dwCharID, EMPERIUM_REGISTER_DATA_MAP& mapData, EMPERIUM_REGISTER_DATA_QUEUE_VEC& vecData )
{
	PGLCHARAG pchar = GLAgentServer::GetInstance().GetCharID( dwCharID );
	if ( !pchar )	return;

	GLMSG::SNETPC_EMPERIUM_A2C_REGISTER_FB netmsgfb;

	//if exist in registered, remove
	BOOL bdelete = DeleteRegister( pchar->m_dwCharID, mapData );
	if ( bdelete ){
		netmsgfb.emFB = EMPERIUM_REGISTER_FB_CANCEL_REG;
		GLAgentServer::GetInstance().SENDTOCLIENT ( pchar->m_dwClientID, &netmsgfb );
		ProcessQueueData( mapData, vecData );
		UpdateQueuePosition( vecData );
		return;
	}

	//not exist in registered, must be in queue vector
	bdelete = DeleteQueue( pchar->m_dwCharID, vecData );
	if ( bdelete ){
		netmsgfb.emFB = EMPERIUM_REGISTER_FB_CANCEL_REG;
		GLAgentServer::GetInstance().SENDTOCLIENT ( pchar->m_dwClientID, &netmsgfb );
		ProcessQueueData( mapData, vecData );
		UpdateQueuePosition( vecData );
		return;
	}

	//fail to delete
	if ( !bdelete ){
		netmsgfb.emFB = EMPERIUM_REGISTER_FB_CANCEL_FAIL;
		GLAgentServer::GetInstance().SENDTOCLIENT ( pchar->m_dwClientID, &netmsgfb );
		return;
	}
}

void GLPVPEmperiumAgent::SendPlayerData()
{
	EMPERIUM_REGISTER_DATA_VEC vecdata;
	vecdata.reserve( m_mapPlayerDataSG.size() + m_mapPlayerDataMP.size() + m_mapPlayerDataPHX.size() );

	for( EMPERIUM_REGISTER_DATA_MAP_ITER iterplayer = m_mapPlayerDataSG.begin(); 
		iterplayer != m_mapPlayerDataSG.end(); ++ iterplayer )
	{
		const EMPERIUM_REGISTER_DATA& splayerdata = (*iterplayer).second;
		vecdata.push_back( splayerdata );
	}

	for( EMPERIUM_REGISTER_DATA_MAP_ITER iterplayer = m_mapPlayerDataMP.begin(); 
		iterplayer != m_mapPlayerDataMP.end(); ++ iterplayer )
	{
		const EMPERIUM_REGISTER_DATA& splayerdata = (*iterplayer).second;
		vecdata.push_back( splayerdata );
	}

	for( EMPERIUM_REGISTER_DATA_MAP_ITER iterplayer = m_mapPlayerDataPHX.begin(); 
		iterplayer != m_mapPlayerDataPHX.end(); ++ iterplayer )
	{
		const EMPERIUM_REGISTER_DATA& splayerdata = (*iterplayer).second;
		vecdata.push_back( splayerdata );
	}

	WORD wNum = 0;
	GLMSG::SNETPC_EMPERIUM_A2F_PLAYER_DATA	net_msg_data;
	for ( size_t i=0; i<vecdata.size(); ++i )
	{
		const EMPERIUM_REGISTER_DATA& splayer_data = vecdata[i];
		net_msg_data.ADDRANK( splayer_data );
		if ( net_msg_data.wRankNum == EMPERIUM_PACKET_PLAYER_DATA_NUM )
		{
			GLAgentServer::GetInstance().SENDTOCHANNEL( &net_msg_data, 0 );
			wNum += net_msg_data.wRankNum;
			net_msg_data.Reset();
		}
	}

	if ( net_msg_data.wRankNum != 0 )
	{
		GLAgentServer::GetInstance().SENDTOCHANNEL( &net_msg_data, 0 );
		wNum += net_msg_data.wRankNum;
		net_msg_data.Reset();
	}
				
	CDebugSet::ToFileWithTime( "_pvpemperium.txt", "GLPVPEmperiumAgent Send PlayerData num: %u", wNum );
	GLAgentServer::GetInstance().CONSOLEMSG_WRITE( "GLPVPEmperiumAgent Send PlayerData num: %u", wNum );
}