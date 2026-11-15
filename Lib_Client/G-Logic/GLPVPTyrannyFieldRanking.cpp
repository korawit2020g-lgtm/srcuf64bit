#include "StdAfx.h"
#include "GLPVPTyrannyField.h"
#include "GLGaeaServer.h"


#ifdef _DEBUG
#define new DEBUG_NEW
#endif

/////////////////////////////////////////////////////////////////////////////
// LG-7 CWRanking
/*8-29-23, War Ranking System reworked - ufdev*/
BOOL SortByKillTyranny(const SCW_RANKING& L_Rank, const SCW_RANKING& R_Rank)
{
	return L_Rank.wKill > R_Rank.wKill;
}
BOOL SortByResuTyranny(const SCW_RANKING& L_Rank, const SCW_RANKING& R_Rank)
{
	return L_Rank.wResu > R_Rank.wResu;
}
/////////////////////////////////////////////////////////////////////////////

/////////////////////////////////////////////////////////////////////////////
// LG-7 CWRanking
void GLPVPTyrannyField::AddCWRanking(DWORD dwKillID, DWORD dwDeathID)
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
void GLPVPTyrannyField::AddCWRankingResu(DWORD dwResuID)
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
void GLPVPTyrannyField::UpdateCWRanking()
{
	m_vecCWRanking.clear();

	MAP_CW_RANKING_ITER iter_begin	= m_mapCWRanking.begin();
	MAP_CW_RANKING_ITER iter_end	= m_mapCWRanking.end();

	for (; iter_begin != iter_end; iter_begin++)
		m_vecCWRanking.push_back((*iter_begin).second);

	if (!m_vecCWRanking.empty())
	{
		sort(m_vecCWRanking.begin(), m_vecCWRanking.end(), SortByKillTyranny);

		for (size_t i = 0; i < m_vecCWRanking.size(); i++)
			m_vecCWRanking[i].nIndex = i;

		GLMSG::SNET_REQ_CW_RANKING_FB NetMsg;
		NetMsg.dwID = m_sMap.dwID;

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

		GLGaeaServer::GetInstance().SENDTOCLIENT_ONMAP(m_sMap.dwID, &NetMsg);
	}

	m_vecCWResuRanking.clear();

	MAP_CW_RANKING_ITER iter_begin2	= m_mapCWResuRanking.begin();
	MAP_CW_RANKING_ITER iter_end2	= m_mapCWResuRanking.end();

	for (; iter_begin2 != iter_end2; iter_begin2++)
		m_vecCWResuRanking.push_back((*iter_begin2).second);

	if (!m_vecCWResuRanking.empty())
	{
		sort(m_vecCWResuRanking.begin(), m_vecCWResuRanking.end(), SortByResuTyranny);

		for (size_t i = 0; i < m_vecCWResuRanking.size(); i++)
			m_vecCWResuRanking[i].nIndex = i;

		GLMSG::SNET_REQ_CW_RESU_RANKING_FB NetMsg;
		NetMsg.dwID = m_sMap.dwID;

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

		GLGaeaServer::GetInstance().SENDTOCLIENT_ONMAP(m_sMap.dwID, &NetMsg);
	}

	//club rank
	m_vecClubRanking.clear();

	MAP_CW_RANKING_ITER iter_begin3	= m_mapClubRanking.begin();
	MAP_CW_RANKING_ITER iter_end3	= m_mapClubRanking.end();

	for (; iter_begin3 != iter_end3; iter_begin3++)
		m_vecClubRanking.push_back((*iter_begin3).second);

	if (!m_vecCWRanking.empty())
	{
		sort(m_vecClubRanking.begin(), m_vecClubRanking.end(), SortByKillTyranny);

		for (size_t i = 0; i < m_vecClubRanking.size(); i++)
			m_vecClubRanking[i].nIndex = i;

		GLMSG::SNET_REQ_CLUB_RANKING_FB NetMsg;
		NetMsg.dwID = m_sMap.dwID;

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

		GLGaeaServer::GetInstance().SENDTOCLIENT_ONMAP(m_sMap.dwID, &NetMsg);
	}
}

void GLPVPTyrannyField::ReqCWRanking(DWORD dwClientID, int nPage)
{
	if( nPage==3 )
	{
		if( m_vecClubRanking.empty() )	return;

		GLMSG::SNET_REQ_CLUB_RANKING_FB NetMsg;
		NetMsg.dwID = m_sMap.dwID;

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
		NetMsg.dwID = m_sMap.dwID;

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
		NetMsg.dwID = m_sMap.dwID;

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
void GLPVPTyrannyField::ReqMyCWRanking(DWORD dwClientID, DWORD dwCharID, int nPage)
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

void GLPVPTyrannyField::InsertPlayerData( TYRANNY_REGISTER_DATA* pPlayerData )
{
	if ( !pPlayerData )			return;
	if ( pPlayerData->dwInfoCharID == TYRANNY_PLAYER_NULL )
	{
		CDebugSet::ToFileWithTime( "_pvptyranny.txt", "GLPVPTyrannyField invalid ID:%d %s", pPlayerData->dwInfoCharID, pPlayerData->szInfoCharName );
		return;
	}

	TYRANNY_PLAYER_DATA* pdata = PlayerDataGet( pPlayerData->dwInfoCharID );
	if ( pdata )
	{
		CDebugSet::ToFileWithTime( "_pvptyranny.txt", "GLPVPTyrannyField char:%d %s already exist", pPlayerData->dwInfoCharID, pPlayerData->szInfoCharName );
		return;
	}
		
	if ( pPlayerData->wInfoSchool >= TYRANNY_SCHOOL_SIZE )
	{
		CDebugSet::ToFileWithTime( "_pvptyranny.txt", "GLPVPTyrannyField char:%d %s invalid school %d", pPlayerData->dwInfoCharID, pPlayerData->szInfoCharName, pPlayerData->wInfoSchool );
		return;
	}

	if ( pPlayerData->wInfoClass >= GLCI_NUM_8CLASS )
	{
		CDebugSet::ToFileWithTime( "_pvptyranny.txt", "GLPVPTyrannyField char:%d %s invalid class %d", pPlayerData->dwInfoCharID, pPlayerData->szInfoCharName, pPlayerData->wInfoClass );
		return;
	}

	TYRANNY_PLAYER_DATA sdata;
	sdata.dwInfoCharID	= pPlayerData->dwInfoCharID;
	sdata.wInfoClass	= pPlayerData->wInfoClass;
	sdata.wInfoSchool	= pPlayerData->wInfoSchool;
	StringCchCopy( sdata.szInfoCharName, TYRANNY_CHARNAME_STRING_SIZE, pPlayerData->szInfoCharName );

	switch ( sdata.wInfoSchool )
	{
	case TYRANNY_SCHOOL_SG:
		{
			m_mapPlayerDataSG.insert( std::make_pair( sdata.dwInfoCharID, sdata ) );
		}break;

	case TYRANNY_SCHOOL_MP:
		{
			m_mapPlayerDataMP.insert( std::make_pair( sdata.dwInfoCharID, sdata ) );
		}break;

	case TYRANNY_SCHOOL_PHX:
		{
			m_mapPlayerDataPHX.insert( std::make_pair( sdata.dwInfoCharID, sdata ) );
		}break;
	};
}

void GLPVPTyrannyField::ScoreKill( DWORD dwCharKilled, DWORD dwCharKiller )
{
	if ( m_emState != TYRANNY_STATE_BATTLE )	return;

	TYRANNY_PLAYER_DATA* pplayerkilled = PlayerDataGet( dwCharKilled );
	TYRANNY_PLAYER_DATA* pplayerkiller = PlayerDataGet( dwCharKiller );

	if ( pplayerkilled && pplayerkiller )
	{
		pplayerkilled->wScoreDeath ++;
		pplayerkiller->wScoreKill ++;

		GLMSG::SNETPC_TYRANNY_F2A_TOWER_SCORE netmsgagent;
		netmsgagent.wSchoolKilled = pplayerkilled->wInfoSchool;
		netmsgagent.wSchoolKiller = pplayerkiller->wInfoSchool;
		GLGaeaServer::GetInstance().SENDTOAGENT( &netmsgagent );

		//CDebugSet::ToFileWithTime( "_pvptyrannyscore.txt", "player:[%u]%s add death", pplayerkilled->dwInfoCharID, pplayerkilled->szInfoCharName );
		//CDebugSet::ToFileWithTime( "_pvptyrannyscore.txt", "player:[%u]%s add kill", pplayerkiller->dwInfoCharID, pplayerkiller->szInfoCharName );
	}
}

void GLPVPTyrannyField::ScoreDamage( DWORD dwChar, DWORD dwDamage )
{
	if ( m_emState != TYRANNY_STATE_BATTLE )	return;

	TYRANNY_PLAYER_DATA* pplayerdata = PlayerDataGet( dwChar );
	if ( pplayerdata )
	{
		pplayerdata->dwScoreDamage += dwDamage;
		//CDebugSet::ToFileWithTime( "_pvptyrannyscore.txt", "player:[%u]%s add damage %u", pplayerdata->dwInfoCharID, pplayerdata->szInfoCharName, dwDamage );
	}
}

void GLPVPTyrannyField::ScoreHeal( DWORD dwChar, DWORD dwHeal )
{
	if ( m_emState != TYRANNY_STATE_BATTLE )	return;

	TYRANNY_PLAYER_DATA* pplayerdata = PlayerDataGet( dwChar );
	if ( pplayerdata )
	{
		pplayerdata->dwScoreHeal += dwHeal;
		//CDebugSet::ToFileWithTime( "_pvptyrannyscore.txt", "player:[%u]%s add heal %u", pplayerdata->dwInfoCharID, pplayerdata->szInfoCharName, dwHeal );
	}
}

void GLPVPTyrannyField::ScoreResu( DWORD dwChar )
{
	if ( m_emState != TYRANNY_STATE_BATTLE )	return;

	TYRANNY_PLAYER_DATA* pplayerdata = PlayerDataGet( dwChar );
	if ( pplayerdata )
	{
		pplayerdata->wScoreResu ++;
		//CDebugSet::ToFileWithTime( "_pvptyrannyscore.txt", "player:[%u]%s add resu", pplayerdata->dwInfoCharID, pplayerdata->szInfoCharName );
	}
}

void GLPVPTyrannyField::ScoreCalculate(TYRANNY_PLAYER_DATA_MAP& mapData, WORD wSchoolWinner )
{
	for( TYRANNY_PLAYER_DATA_MAP_ITER iterplayer = mapData.begin(); iterplayer != mapData.end(); ++ iterplayer )
	{
		TYRANNY_PLAYER_DATA& splayer_data = (*iterplayer).second;

		//calculate score
		float ftotal_score = 0.0f;
		ftotal_score += float( splayer_data.dwScoreDamage * m_fDamageVar );
		ftotal_score += float( splayer_data.dwScoreHeal * m_fHealVar );
		ftotal_score += float( splayer_data.wScoreKill * m_fKillVar );
		ftotal_score += float( splayer_data.wScoreResu * m_fResuVar );
		splayer_data.dwScoreTotal = (DWORD)ftotal_score;

		/*dmk14 level req reward*/
		bool bReward  = false;
		PGLCHAR pGLChar = GLGaeaServer::GetInstance().GetCharID( splayer_data.dwInfoCharID );
		if( pGLChar && pGLChar->GetLevel() >= m_wRewardLvlReq )	bReward = true;

		//calculate points
		if ( splayer_data.dwScoreTotal > 0 && bReward )
		{
			//base point
			WORD wpoint_base = m_wBasePointLoss;
			if ( wSchoolWinner != TYRANNY_SCHOOL_SIZE &&
				splayer_data.wInfoSchool == wSchoolWinner )
			{
				wpoint_base = m_wBasePointWin;
			}

			//point gained from score
			wpoint_base += WORD( splayer_data.dwScoreTotal * m_fPointVar );

			//point limit
			if ( wpoint_base >= m_wMaxRewardPoint )
				wpoint_base = m_wMaxRewardPoint;

			splayer_data.wRewardPoint = wpoint_base;
		}
		else
		{
			//no reward point for no score
			splayer_data.wRewardPoint = 0;
		}
	}
}

void GLPVPTyrannyField::CalculateRankingSchool( )
{
	
	{	//sg rank
		TYRANNY_PLAYER_DATA_VEC vecdata;
		vecdata.reserve( m_mapPlayerDataSG.size() );

		for( TYRANNY_PLAYER_DATA_MAP_ITER iterplayer = m_mapPlayerDataSG.begin(); 
			iterplayer != m_mapPlayerDataSG.end(); ++ iterplayer ){
			const TYRANNY_PLAYER_DATA& splayerdata = (*iterplayer).second;
			vecdata.push_back( splayerdata );
		}

		std::sort( vecdata.begin(), vecdata.end() );	

		for( size_t i=0; i<vecdata.size(); ++i )
			vecdata[i].wRankSchool = i+1;

		for( size_t i=0; i<vecdata.size(); ++i )
		{
			const TYRANNY_PLAYER_DATA& splayer_data = vecdata[i];

			TYRANNY_PLAYER_DATA* prank_player = PlayerDataGet( splayer_data.dwInfoCharID );
			if ( prank_player && prank_player->dwInfoCharID == splayer_data.dwInfoCharID )
				prank_player->wRankSchool = splayer_data.wRankSchool;
		}
	}

	{	//mp rank
		TYRANNY_PLAYER_DATA_VEC vecdata;
		vecdata.reserve( m_mapPlayerDataMP.size() );

		for( TYRANNY_PLAYER_DATA_MAP_ITER iterplayer = m_mapPlayerDataMP.begin();
			iterplayer != m_mapPlayerDataMP.end(); ++ iterplayer ){
			const TYRANNY_PLAYER_DATA& splayerdata = (*iterplayer).second;
			vecdata.push_back( splayerdata );
		}

		std::sort( vecdata.begin(), vecdata.end() );	

		for( size_t i=0; i<vecdata.size(); ++i )
			vecdata[i].wRankSchool = i+1;

		for( size_t i=0; i<vecdata.size(); ++i )
		{
			const TYRANNY_PLAYER_DATA& splayer_data = vecdata[i];

			TYRANNY_PLAYER_DATA* prank_player = PlayerDataGet( splayer_data.dwInfoCharID );
			if ( prank_player && prank_player->dwInfoCharID == splayer_data.dwInfoCharID )
				prank_player->wRankSchool = splayer_data.wRankSchool;
		}
	}
	
	{	//phx rank
		TYRANNY_PLAYER_DATA_VEC vecdata;
		vecdata.reserve( m_mapPlayerDataPHX.size() );

		for( TYRANNY_PLAYER_DATA_MAP_ITER iterplayer = m_mapPlayerDataPHX.begin(); 
			iterplayer != m_mapPlayerDataPHX.end(); ++ iterplayer ){
			const TYRANNY_PLAYER_DATA& splayerdata = (*iterplayer).second;
			vecdata.push_back( splayerdata );
		}

		std::sort( vecdata.begin(), vecdata.end() );	

		for( size_t i=0; i<vecdata.size(); ++i )
			vecdata[i].wRankSchool = i+1;

		for( size_t i=0; i<vecdata.size(); ++i )
		{
			const TYRANNY_PLAYER_DATA& splayer_data = vecdata[i];

			TYRANNY_PLAYER_DATA* prank_player = PlayerDataGet( splayer_data.dwInfoCharID );
			if ( prank_player && prank_player->dwInfoCharID == splayer_data.dwInfoCharID )
				prank_player->wRankSchool = splayer_data.wRankSchool;
		}
	}
}

void GLPVPTyrannyField::CalculateRankingAll()
{
	TYRANNY_PLAYER_DATA_VEC vecdata;
	vecdata.reserve( m_mapPlayerDataSG.size() + m_mapPlayerDataMP.size() + m_mapPlayerDataPHX.size() );

	for( TYRANNY_PLAYER_DATA_MAP_ITER iterplayer = m_mapPlayerDataSG.begin(); 
		iterplayer != m_mapPlayerDataSG.end(); ++ iterplayer ){
		const TYRANNY_PLAYER_DATA& splayerdata = (*iterplayer).second;
		vecdata.push_back( splayerdata );
	}

	for( TYRANNY_PLAYER_DATA_MAP_ITER iterplayer = m_mapPlayerDataMP.begin(); 
		iterplayer != m_mapPlayerDataMP.end(); ++ iterplayer ){
		const TYRANNY_PLAYER_DATA& splayerdata = (*iterplayer).second;
		vecdata.push_back( splayerdata );
	}

	for( TYRANNY_PLAYER_DATA_MAP_ITER iterplayer = m_mapPlayerDataPHX.begin(); 
		iterplayer != m_mapPlayerDataPHX.end(); ++ iterplayer ){
		const TYRANNY_PLAYER_DATA& splayerdata = (*iterplayer).second;
		vecdata.push_back( splayerdata );
	}

	std::sort( vecdata.begin(), vecdata.end() );	

	for( size_t i=0; i<vecdata.size(); ++i )
		vecdata[i].wRankAll = i+1;

	for( size_t i=0; i<vecdata.size(); ++i )
	{
		const TYRANNY_PLAYER_DATA& splayer_data = vecdata[i];

		TYRANNY_PLAYER_DATA* prank_player = PlayerDataGet( splayer_data.dwInfoCharID );
		if ( prank_player && prank_player->dwInfoCharID == splayer_data.dwInfoCharID )
			prank_player->wRankAll = splayer_data.wRankAll;
	}
}

void GLPVPTyrannyField::RankingSend()
{
	TYRANNY_PLAYER_DATA_VEC vecdata;
	vecdata.reserve( m_mapPlayerDataSG.size() + m_mapPlayerDataMP.size() + m_mapPlayerDataPHX.size() );

	for( TYRANNY_PLAYER_DATA_MAP_ITER iterplayer = m_mapPlayerDataSG.begin(); 
		iterplayer != m_mapPlayerDataSG.end(); ++ iterplayer ){
			const TYRANNY_PLAYER_DATA& splayerdata = (*iterplayer).second;
			vecdata.push_back( splayerdata );
	}

	for( TYRANNY_PLAYER_DATA_MAP_ITER iterplayer = m_mapPlayerDataMP.begin(); 
		iterplayer != m_mapPlayerDataMP.end(); ++ iterplayer ){
			const TYRANNY_PLAYER_DATA& splayerdata = (*iterplayer).second;
			vecdata.push_back( splayerdata );
	}

	for( TYRANNY_PLAYER_DATA_MAP_ITER iterplayer = m_mapPlayerDataPHX.begin(); 
		iterplayer != m_mapPlayerDataPHX.end(); ++ iterplayer ){
			const TYRANNY_PLAYER_DATA& splayerdata = (*iterplayer).second;
			vecdata.push_back( splayerdata );
	}

	GLMSG::SNETPC_TYRANNY_F2C_RANKING_UPDATE	netmsg_ranking;
	GLMSG::SNETPC_TYRANNY_F2A_RANKINFO_PC	netmsg_ranking_agent;

	WORD wNum = 0;
	for ( size_t i=0; i<vecdata.size(); ++i )
	{
		const TYRANNY_PLAYER_DATA& splayer_data = vecdata[i];
		netmsg_ranking.ADDRANK( splayer_data );
		if ( netmsg_ranking.wRankNum == TYRANNY_PACKET_RANK_NUM )
		{
			GLGaeaServer::GetInstance().SENDTOCLIENT_ONMAP( m_sMap.dwID, &netmsg_ranking );
			wNum += netmsg_ranking.wRankNum;
			netmsg_ranking.Reset();
		}

		if ( splayer_data.wRankAll > 0 && splayer_data.wRankAll <= TYRANNY_MINI_RANKING_NUM )
			netmsg_ranking_agent.ADDRANK( splayer_data );
	}

	if ( netmsg_ranking.wRankNum != 0 )
	{
		GLGaeaServer::GetInstance().SENDTOCLIENT_ONMAP( m_sMap.dwID, &netmsg_ranking );
		wNum += netmsg_ranking.wRankNum;
		netmsg_ranking.Reset();
	}

	GLGaeaServer::GetInstance().GetConsoleMsg()->Write( "GLPVPTyrannyField Send Rank num: %u", wNum );
	CDebugSet::ToFileWithTime( "_pvptyranny.txt", "GLPVPTyrannyField Send Rank num: %u", wNum );

	if ( netmsg_ranking_agent.wRankNum > 0 )	
	{
		GLGaeaServer::GetInstance().SENDTOAGENT( &netmsg_ranking_agent );
		GLGaeaServer::GetInstance().GetConsoleMsg()->Write( "GLPVPTyrannyField Send to agent rank num: %u", netmsg_ranking_agent.wRankNum );
		CDebugSet::ToFileWithTime( "_pvptyranny.txt", "GLPVPTyrannyField Send to agent rank num: %u", netmsg_ranking_agent.wRankNum );
		netmsg_ranking_agent.wRankNum = 0;
	}

	GLMSG::SNETPC_TYRANNY_F2C_RANKING_END	netmsg_ranking_end;
	netmsg_ranking_end.wPlayerNum[TYRANNY_SCHOOL_SG] = (WORD)m_mapPlayerDataSG.size();
	netmsg_ranking_end.wPlayerNum[TYRANNY_SCHOOL_MP] = (WORD)m_mapPlayerDataMP.size();
	netmsg_ranking_end.wPlayerNum[TYRANNY_SCHOOL_PHX] = (WORD)m_mapPlayerDataPHX.size();
	GLGaeaServer::GetInstance().SENDTOCLIENT_ONMAP( m_sMap.dwID, &netmsg_ranking_end );
}