/////////////////////////////////////////////////////////////////////////////
//	FileName	: GLPVPFreePK.cpp
//	Project		: Lib -- RanClient
//	Coder		: LG-7

#include "stdafx.h"
#include "GLPVPFreePK.h"

#include "../GLGaeaServer.h"
#include "../GLAgentServer.h"

#include "../Lib_Engine/Common/IniLoader.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

BOOL SortByKill(const SFREE_PK_RANKING& L_Rank, const SFREE_PK_RANKING& R_Rank)
{
	return L_Rank.wKill > R_Rank.wKill;
}

GLPVPFreePK::GLPVPFreePK()
	: m_dwID(UINT_MAX)
	, m_sMap(NATIVEID_NULL())
	, m_sOutMap(NATIVEID_NULL())
	, m_wLevelReq_Min(0)
	, m_wLevelReq_Max(0)
	, m_wRegisterTime(0)
	, m_wBattleTime(0)
	, m_wRewardTime(0)
	, m_sScheduleNext(FREE_PK_SCHED_NEXT())
	, m_emState(FREE_PK_STATE_ENDED)

	, m_fTimer(0.0f)
	, m_fRemain(0.0f)
	, m_wLastNotifyTime(0)

	, m_fFreePKRankingUpdate(0.0f)
{
	m_vecSchedule.clear();

	for (int i = 0; i < FREE_PK_MAX_RANK; i++)
		m_sReward_[i] = NATIVEID_NULL();

	for (int i = 0; i < GLSCHOOL_NUM; i++)
	{
		m_wSchoolGate_[i]	= 0;
		m_wOutGate_[i]		= 0;
	}

	m_mapFreePKRanking.clear();
	m_vecFreePKRanking.clear();
}

GLPVPFreePK::~GLPVPFreePK()
{
}

bool GLPVPFreePK::LoadEvent(std::string strFile)
{
	if (strFile.empty())	return FALSE;

	std::string strPath;
	strPath = GLOGIC::GetServerPath();
	strPath += strFile;

	CIniLoader cFILE;

	if (GLOGIC::bGLOGIC_ZIPFILE)
		cFILE.SetZipFile(GLOGIC::strGLOGIC_SERVER_ZIPFILE);

	if (!cFILE.open(strPath, true))
	{
		CDebugSet::ToLogFile("ERROR : GLPVPFreePK::Load(), File Open %s", strFile.c_str());
		return false;
	}

	cFILE.getflag("FREE_PK", "ID",					0, 1, m_dwID);
	cFILE.getflag("FREE_PK", "FREE_PK_MAP",			0, 2, m_sMap.wMainID);
	cFILE.getflag("FREE_PK", "FREE_PK_MAP",			1, 2, m_sMap.wSubID);

	for (DWORD i = 0; i < GLSCHOOL_NUM; ++i)
		cFILE.getflag("FREE_PK", "FREE_PK_GATE", i, GLSCHOOL_NUM, m_wSchoolGate_[i]);

	cFILE.getflag("FREE_PK", "FREE_PK_EXIT_MAP",	0, 2, m_sOutMap.wMainID);
	cFILE.getflag("FREE_PK", "FREE_PK_EXIT_MAP",	1, 2, m_sOutMap.wSubID);

	for (DWORD i = 0; i < GLSCHOOL_NUM; ++i)
		cFILE.getflag("FREE_PK", "FREE_PK_GATE", i, GLSCHOOL_NUM, m_wOutGate_[i]);

	cFILE.getflag("FREE_PK", "LEVEL_REQ_MIN",		0, 1, m_wLevelReq_Min);
	cFILE.getflag("FREE_PK", "LEVEL_REQ_MAX",		0, 1, m_wLevelReq_Max);
	cFILE.getflag("FREE_PK", "DURATION_REGISTER",	0, 1, m_wRegisterTime);
	cFILE.getflag("FREE_PK", "DURATION_BATTLE",		0, 1, m_wBattleTime);
	cFILE.getflag("FREE_PK", "DURATION_REWARD",		0, 1, m_wRewardTime);

	if (m_dwID < 0)							CDebugSet::MsgBoxAfx("GLPVPFreePK::Load invalid ID:%d, ID must be atleast 1", m_dwID);
	if (m_wLevelReq_Min < 1)				CDebugSet::MsgBoxAfx("GLPVPFreePK::Load invalid LevelReq_Min:%d, LevelReq must be atleast 1", m_wLevelReq_Min);
	if (m_wLevelReq_Max < 1)				CDebugSet::MsgBoxAfx("GLPVPFreePK::Load invalid LevelReq_Max:%d, LevelReq must be atleast 1", m_wLevelReq_Max);
	if (m_wLevelReq_Max < m_wLevelReq_Min)	CDebugSet::MsgBoxAfx("GLPVPFreePK::Load invalid LevelReq, LevelReq_Max must be higher than m_wLevelReq_Min");
	if (m_wRegisterTime < 62)				CDebugSet::MsgBoxAfx("GLPVPFreePK::Load invalid RegisterTime, time must be more than 62 sec:%d", m_wRegisterTime);
	if (m_wBattleTime < 62)					CDebugSet::MsgBoxAfx("GLPVPFreePK::Load invalid BattleTime, time must be more than 62 sec:%d", m_wBattleTime);
	if (m_wRewardTime < 62)					CDebugSet::MsgBoxAfx("GLPVPFreePK::Load invalid RewardTime, time must be more than 62 sec:%d", m_wRewardTime);

	m_vecSchedule.clear();
	DWORD dwnum = cFILE.GetKeySize("FREE_PK", "BATTLE_TIME");
	for (DWORD i = 0; i < dwnum; ++i)
	{
		FREE_PK_SCHED sched;
		cFILE.getflag(i, "FREE_PK", "BATTLE_TIME", 0, 3, sched.wStartDay);
		cFILE.getflag(i, "FREE_PK", "BATTLE_TIME", 1, 3, sched.wStartHour);
		cFILE.getflag(i, "FREE_PK", "BATTLE_TIME", 2, 3, sched.wStartMinute);

		if (sched.wStartDay < 1 || sched.wStartDay > 7)
		{
			CDebugSet::MsgBoxAfx("GLPVPFreePK::Load invalid startday:%d index:%d", sched.wStartDay, i);
			continue;
		}

		if (sched.wStartHour >= 24)
		{
			CDebugSet::MsgBoxAfx("GLPVPFreePK::Load invalid StartHour:%d index:%d", sched.wStartHour, i);
			continue;
		}


		if (sched.wStartMinute >= 60)
		{
			CDebugSet::MsgBoxAfx("GLPVPFreePK::Load invalid StartMinute:%d index:%d", sched.wStartMinute, i);
			continue;
		}

		m_vecSchedule.push_back(sched);
	}

	std::sort(m_vecSchedule.begin(), m_vecSchedule.end());

	char szTemp[50];
	for (int i = 0; i < FREE_PK_MAX_RANK; i++)
	{
		sprintf(szTemp, "REWARD_%d", i);
		cFILE.getflag("FREE_PK", szTemp, 0, 2, m_sReward_[i].wMainID);
		cFILE.getflag("FREE_PK", szTemp, 1, 2, m_sReward_[i].wSubID);
	}

	return true;
}

void GLPVPFreePK::FindScheduleFirst()
{
	m_sScheduleNext = FREE_PK_SCHED_NEXT();
	if (m_vecSchedule.empty())	return;

	if (m_vecSchedule.size() == 1)
	{
		m_sScheduleNext.dwIndex		= 0;
		m_sScheduleNext.sStartSched	= m_vecSchedule[0];
		m_sScheduleNext.CalculateEndTime(m_wRegisterTime, m_wBattleTime, m_wRewardTime);
	}
	else
	{
		CTime ctimecur = CTime::GetCurrentTime();

		//expensive loop
		int nminutes = 0;
		while (1)
		{
			for (size_t i = 0; i < m_vecSchedule.size(); ++i)
			{
				if (m_vecSchedule[i].wStartDay		!= (WORD)ctimecur.GetDayOfWeek())	continue;
				if (m_vecSchedule[i].wStartHour		!= (WORD)ctimecur.GetHour())		continue;
				if (m_vecSchedule[i].wStartMinute	!= (WORD)ctimecur.GetMinute())		continue;

				m_sScheduleNext.dwIndex		= i;
				m_sScheduleNext.sStartSched	= m_vecSchedule[i];
				m_sScheduleNext.CalculateEndTime(m_wRegisterTime, m_wBattleTime, m_wRewardTime);
			}

			if (m_sScheduleNext.dwIndex != FREE_PK_SCHEDULE_NONE)
				break;

			//week limit
			if (nminutes >= 11000/*10080*/)
				break;

			CTimeSpan span(0, 0, 1, 0);
			ctimecur += span;
			nminutes++;
			Sleep(0);
		}
	}
};

bool GLPVPFreePK::FindScheduleNext()
{
	if (m_sScheduleNext.dwIndex == FREE_PK_SCHEDULE_NONE)	return false;
	// A stale round must not index an empty or reloaded schedule.
	if ( m_sScheduleNext.dwIndex >= m_vecSchedule.size() )
	{
		CDebugSet::ToFileWithTime( "_pvpfreepk.txt", "FindScheduleNext rejected invalid index:%u size:%u", m_sScheduleNext.dwIndex, (DWORD)m_vecSchedule.size() );
		m_sScheduleNext = FREE_PK_SCHED_NEXT();
		return false;
	}

	DWORD dwnewidx = m_sScheduleNext.dwIndex + 1;
	if (dwnewidx >= (DWORD)m_vecSchedule.size())	dwnewidx = 0;

	m_sScheduleNext.dwIndex = dwnewidx;
	m_sScheduleNext.sStartSched = m_vecSchedule[dwnewidx];
	m_sScheduleNext.CalculateEndTime(m_wRegisterTime, m_wBattleTime, m_wRewardTime);

	return true;
};

void GLPVPFreePK::AddFreePKRanking(DWORD dwKillID, DWORD dwDeathID)
{
	MAP_FREE_PK_RANKING_ITER iter_find;

	iter_find = m_mapFreePKRanking.find(dwKillID);
	if (iter_find != m_mapFreePKRanking.end())
	{
		(*iter_find).second.wKill++;
	}
	else
	{
		PGLCHAR pChar = GLGaeaServer::GetInstance().GetCharID(dwKillID);
		if (pChar)
		{
			SFREE_PK_RANKING sFreePKRanking;
			sFreePKRanking.dwCharID = dwKillID;
			sFreePKRanking.wKill++;
			StringCchCopy(sFreePKRanking.szChaName, CHAR_SZNAME, pChar->m_szName);

			m_mapFreePKRanking.insert(make_pair(dwKillID, sFreePKRanking));
		}
	}

	iter_find = m_mapFreePKRanking.find(dwDeathID);
	if (iter_find != m_mapFreePKRanking.end())
	{
		(*iter_find).second.wDead++;
	}
	else
	{
		PGLCHAR pChar = GLGaeaServer::GetInstance().GetCharID(dwDeathID);
		if (pChar)
		{
			SFREE_PK_RANKING sFreePKRanking;
			sFreePKRanking.dwCharID = dwDeathID;
			sFreePKRanking.wDead++;
			StringCchCopy(sFreePKRanking.szChaName, CHAR_SZNAME, pChar->m_szName);

			m_mapFreePKRanking.insert(make_pair(dwDeathID, sFreePKRanking));
		}
	}
}

void GLPVPFreePK::UpdateFreePKRanking()
{
	m_vecFreePKRanking.clear();

	MAP_FREE_PK_RANKING_ITER iter_begin	= m_mapFreePKRanking.begin();
	MAP_FREE_PK_RANKING_ITER iter_end	= m_mapFreePKRanking.end();

	for (; iter_begin != iter_end; iter_begin++)
		m_vecFreePKRanking.push_back((*iter_begin).second);

	if (!m_vecFreePKRanking.empty())
	{
		sort(m_vecFreePKRanking.begin(), m_vecFreePKRanking.end(), SortByKill);

		for (size_t i = 0; i < m_vecFreePKRanking.size(); i++)
			m_vecFreePKRanking[i].nIndex = i;

		GLMSG::SNETPC_FREE_PK_F2AC_RANKING_UPDATE NetMsg;
		NetMsg.dwID = m_dwID;

		if (m_vecFreePKRanking.size() < FREE_PK_MAX_RANK)
		{
			for (size_t i = 0; i < m_vecFreePKRanking.size(); i++)
				NetMsg.sFreePKRanking_[i] = m_vecFreePKRanking[i];
		}
		else
		{
			for (int i = 0; i < FREE_PK_MAX_RANK; i++)
				NetMsg.sFreePKRanking_[i] = m_vecFreePKRanking[i];
		}

		GLGaeaServer::GetInstance().SENDTOAGENT(&NetMsg);
	}
}
