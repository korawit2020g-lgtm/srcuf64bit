/////////////////////////////////////////////////////////////////////////////
//	FileName	: GLPVPFreePKAgent.cpp
//	Project		: Lib -- RanClient
//	Coder		: LG-7

#include "stdafx.h"
#include "GLPVPFreePKAgent.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

BOOL SortByKillAgent(const SFREE_PK_RANKING& L_Rank, const SFREE_PK_RANKING& R_Rank)
{
	return L_Rank.wKill > R_Rank.wKill;
}

GLPVPFreePKAgent::GLPVPFreePKAgent()
{
	m_vecFreePK.clear();
}

GLPVPFreePKAgent::~GLPVPFreePKAgent()
{
}

void GLPVPFreePKAgent::DoStateEnd(DWORD dwID)
{
	GLPVPFreePK* pFreePK = Find(dwID);
	if (!pFreePK) return;

	GLAGLandMan* pLandMan = GLAgentServer::GetInstance().GetByMapID(pFreePK->m_sMap);
	if (pLandMan) pLandMan->m_bPVPFreePKMap = false;

	GLMSG::SNET_FREE_PK_A2FC_STATE_ENDED NetMsg;
	NetMsg.dwID = pFreePK->m_dwID;
	GLAgentServer::GetInstance().SENDTOCHANNEL(&NetMsg, 0);
	GLAgentServer::GetInstance().SENDTOALLCLIENT(&NetMsg);

	if (pFreePK->FindScheduleNext())
	{
		GLMSG::SNET_FREE_PK_A2FC_NEXTSCHED NetMsgSched;
		NetMsgSched.dwID			= pFreePK->m_dwID;
		NetMsgSched.sScheduleNext	= pFreePK->m_sScheduleNext;
		GLAgentServer::GetInstance().SENDTOCHANNEL(&NetMsgSched, 0);
		GLAgentServer::GetInstance().SENDTOALLCLIENT(&NetMsgSched);
	}
}

void GLPVPFreePKAgent::DoStateRegister(DWORD dwID)
{
	GLPVPFreePK* pFreePK = Find(dwID);
	if (!pFreePK) return;

	GLAGLandMan* pLandMan = GLAgentServer::GetInstance().GetByMapID(pFreePK->m_sMap);
	if (pLandMan) pLandMan->m_bPVPFreePKMap = true;

	pFreePK->m_wLastNotifyTime	= 0;
	pFreePK->m_fTimer			= 0.0f;
	pFreePK->m_fRemain			= (float)pFreePK->m_wRegisterTime;

	GLMSG::SNET_FREE_PK_A2FC_STATE_REGISTER NetMsg;
	NetMsg.dwID		= pFreePK->m_dwID;
	NetMsg.fTime	= pFreePK->m_fRemain;
	GLAgentServer::GetInstance().SENDTOCHANNEL(&NetMsg, 0);
	GLAgentServer::GetInstance().SENDTOALLCLIENT(&NetMsg);
}

void GLPVPFreePKAgent::DoStateBattle(DWORD dwID)
{
	GLPVPFreePK* pFreePK = Find(dwID);
	if (!pFreePK) return;

	pFreePK->m_fTimer	= 0.0f;
	pFreePK->m_fRemain	= (float)pFreePK->m_wBattleTime;

	GLMSG::SNET_FREE_PK_A2FC_STATE_BATTLE NetMsg;
	NetMsg.dwID		= pFreePK->m_dwID;
	NetMsg.fTime	= pFreePK->m_fRemain;
	GLAgentServer::GetInstance().SENDTOCHANNEL(&NetMsg, 0);
	GLAgentServer::GetInstance().SENDTOALLCLIENT(&NetMsg);
}

void GLPVPFreePKAgent::DoStateReward(DWORD dwID)
{
	GLPVPFreePK* pFreePK = Find(dwID);
	if (!pFreePK) return;

	pFreePK->m_fTimer	= 0.0f;
	pFreePK->m_fRemain	= (float)pFreePK->m_wRewardTime;

	GLMSG::SNET_FREE_PK_A2FC_STATE_REWARD NetMsg;
	NetMsg.dwID		= pFreePK->m_dwID;
	NetMsg.fTime	= pFreePK->m_fRemain;
	GLAgentServer::GetInstance().SENDTOCHANNEL(&NetMsg, 0);
	GLAgentServer::GetInstance().SENDTOALLCLIENT(&NetMsg);
}

void GLPVPFreePKAgent::NotifyTimeToStart(DWORD dwID, float fTime)
{
	GLPVPFreePK* pFreePK = Find(dwID);
	if (!pFreePK) return;

	WORD wremain = (WORD)pFreePK->m_fRemain;
	if (pFreePK->m_wLastNotifyTime == wremain)	return;

	bool bnotify = false;
	if (wremain > 300 && (wremain % 300 == 0))
		bnotify = true;
	else if (wremain > 0 && wremain <= 300 && (wremain % 60 == 0))
		bnotify = true;

	if (!bnotify)	return;

	pFreePK->m_wLastNotifyTime = wremain;

	GLMSG::SNET_FREE_PK_A2C_TOBATTLE_TIME NetMsg;
	NetMsg.dwID		= pFreePK->m_dwID;
	NetMsg.wTime	= wremain / 60;
	GLAgentServer::GetInstance().SENDTOALLCLIENT(&NetMsg);
}

bool GLPVPFreePKAgent::LoadEvent(std::vector<std::string>& vecFiles)
{
	m_vecFreePK.clear();

	std::vector<std::string>::size_type i = 0, j = vecFiles.size();
	for (; i < j; ++i)
	{
		GLPVPFreePK sFreePK;
		bool bOK = sFreePK.LoadEvent(vecFiles[i]);
		if (!bOK)
		{
			CDebugSet::ToLogFile("GLPVPFreePKAgent::LoadEvent fail, %s", vecFiles[i].c_str());
			continue;
		}

		sFreePK.FindScheduleFirst();

		m_vecFreePK.push_back(sFreePK);
	}

	std::sort(m_vecFreePK.begin(), m_vecFreePK.end());

	return true;
}

bool GLPVPFreePKAgent::FrameMove(float fElaps)
{
	if (GLCONST_CHAR::bPKLESS)	return false;

	FREEPK_VEC_ITER iter		= m_vecFreePK.begin();
	FREEPK_VEC_ITER iter_end	= m_vecFreePK.end();
	for (; iter != iter_end; iter++)
	{
		if ((*iter).m_vecSchedule.empty()) continue;

		if ((*iter).IsEnded())
		{
			if ((*iter).m_sScheduleNext.dwIndex != FREE_PK_SCHEDULE_NONE)
			{
				CTime ctimecur = CTime::GetCurrentTime();
				if ((*iter).m_sScheduleNext.sStartSched.wStartDay		== (WORD)ctimecur.GetDayOfWeek() &&
					(*iter).m_sScheduleNext.sStartSched.wStartHour		== (WORD)ctimecur.GetHour() &&
					(*iter).m_sScheduleNext.sStartSched.wStartMinute	== (WORD)ctimecur.GetMinute())
				{
					SetEventState((*iter).m_dwID, FREE_PK_STATE_REGISTER);
				}
			}
		}

		if ((*iter).IsRegister())
		{
			(*iter).m_fTimer	+= fElaps;
			(*iter).m_fRemain	-= fElaps;

			NotifyTimeToStart((*iter).m_dwID, (*iter).m_fRemain);

			if ((*iter).m_fTimer >= (float)(*iter).m_wRegisterTime)
			{
				SetEventState((*iter).m_dwID, FREE_PK_STATE_BATTLE);
			}
		}

		if ((*iter).IsBattle())
		{
			(*iter).m_fTimer	+= fElaps;
			(*iter).m_fRemain	-= fElaps;

			if ((*iter).m_fTimer >= (float)(*iter).m_wBattleTime)
			{
				SetEventState((*iter).m_dwID, FREE_PK_STATE_REWARD);
			}
		}

		if ((*iter).IsReward())
		{
			(*iter).m_fTimer	+= fElaps;
			(*iter).m_fRemain	-= fElaps;

			if ((*iter).m_fTimer >= (float)(*iter).m_wRewardTime)
			{
				SetEventState((*iter).m_dwID, FREE_PK_STATE_ENDED);
			}
		}
	}

	return true;
}

void GLPVPFreePKAgent::SetEventState(DWORD dwID, FREE_PK_STATE emState)
{
	GLPVPFreePK* pFreePK = Find(dwID);
	if (!pFreePK) return;

	pFreePK->m_emState = emState;

	switch (emState)
	{
	case FREE_PK_STATE_ENDED:		DoStateEnd(dwID);		break;
	case FREE_PK_STATE_REGISTER:	DoStateRegister(dwID);	break;
	case FREE_PK_STATE_BATTLE:		DoStateBattle(dwID);	break;
	case FREE_PK_STATE_REWARD:		DoStateReward(dwID);	break;
	};
}

void GLPVPFreePKAgent::RequestInfoPC(DWORD dwCharID)
{
	PGLCHARAG pchar = GLAgentServer::GetInstance().GetCharID(dwCharID);
	if (!pchar)					return;
	if (m_vecFreePK.empty())	return;

	GLMSG::SNET_FREE_PK_A2C_BATTLEINFO_PC NetMsg;
	NetMsg.bBegin = TRUE;
	GLAgentServer::GetInstance().SENDTOCLIENT(pchar->m_dwClientID, &NetMsg);

	FREEPK_VEC_ITER iter		= m_vecFreePK.begin();
	FREEPK_VEC_ITER iter_end	= m_vecFreePK.end();
	for (; iter != iter_end; iter++)
	{
		GLMSG::SNET_FREE_PK_A2C_BATTLEINFO_PC_2 NetMsg2;
		NetMsg2.dwID			= (*iter).m_dwID;
		NetMsg2.sMap			= (*iter).m_sMap;
		NetMsg2.wLevelReq_Min	= (*iter).m_wLevelReq_Min;
		NetMsg2.wLevelReq_Max	= (*iter).m_wLevelReq_Max;
		NetMsg2.wBattleTime		= (*iter).m_wBattleTime;
		for (int i = 0; i < FREE_PK_MAX_RANK; i++)
			NetMsg2.sReward_[i]	= (*iter).m_sReward_[i];
		NetMsg2.emState			= (*iter).m_emState;
		NetMsg2.fRemain			= (*iter).m_fRemain;
		NetMsg2.sScheduleNext	= (*iter).m_sScheduleNext;
		GLAgentServer::GetInstance().SENDTOCLIENT(pchar->m_dwClientID, &NetMsg2);
	}

	NetMsg.bBegin = FALSE;
	GLAgentServer::GetInstance().SENDTOCLIENT(pchar->m_dwClientID, &NetMsg);
}

void GLPVPFreePKAgent::RequestPlayerRegister(DWORD dwID, DWORD dwCharID, WORD wLevel)
{
	GLPVPFreePK* pFreePK = Find(dwID);
	if (!pFreePK) return;

	PGLCHARAG pCharAG = GLAgentServer::GetInstance().GetCharID(dwCharID);
	if (!pCharAG) return;

	GLMSG::SNETPC_FREE_PK_A2C_PARTICIPATE_REQ_FB NetMsgFB;

	if (pFreePK->m_emState != FREE_PK_STATE_BATTLE)
	{
		NetMsgFB.emFB = FREE_PK_REGISTER_FB_NOT_POSSIBLE;
		GLAgentServer::GetInstance().SENDTOCLIENT(pCharAG->m_dwClientID, &NetMsgFB);
		return;
	}

	if (pCharAG->m_nChannel != 0)
	{
		NetMsgFB.emFB = FREE_PK_REGISTER_FB_INVALID_CHANNEL;
		GLAgentServer::GetInstance().SENDTOCLIENT(pCharAG->m_dwClientID, &NetMsgFB);
		return;
	}

	if (wLevel < pFreePK->m_wLevelReq_Min || wLevel > pFreePK->m_wLevelReq_Max)
	{
		NetMsgFB.emFB			= FREE_PK_REGISTER_FB_INVALID_LEVEL_REQ;
		NetMsgFB.wLevelReq_Min	= pFreePK->m_wLevelReq_Min;
		NetMsgFB.wLevelReq_Max	= pFreePK->m_wLevelReq_Max;
		GLAgentServer::GetInstance().SENDTOCLIENT(pCharAG->m_dwClientID, &NetMsgFB);
		return;
	}

	BOOL bInvalidMap			= FALSE;
	FREEPK_VEC_ITER iter		= m_vecFreePK.begin();
	FREEPK_VEC_ITER iter_end	= m_vecFreePK.end();
	for (; iter != iter_end; iter++)
	{
		if (pCharAG->m_sCurMapID.dwID == (*iter).m_sMap.dwID)
		{
			if ((*iter).IsBattle())
			{
				bInvalidMap = TRUE;
				break;
			}
		}
	}

	if (bInvalidMap)
	{
		NetMsgFB.emFB = FREE_PK_REGISTER_FB_INVALID_MAP;
		GLAgentServer::GetInstance().SENDTOCLIENT(pCharAG->m_dwClientID, &NetMsgFB);
		return;
	}

	WORD wGateID = pFreePK->m_wSchoolGate_[pCharAG->m_wSchool];

	GLAGLandMan* pLandMan = GLAgentServer::GetInstance().GetByMapID(pFreePK->m_sMap);
	if (pLandMan)
	{
		DxLandGateMan* pGateMan = pLandMan->GetLandGateMan();
		if (pGateMan)
		{
			PDXLANDGATE pGate = pGateMan->FindLandGate(wGateID);
			if (pGate)
			{
				D3DXVECTOR3 vGenPos = pGate->GetGenPos(DxLandGate::GEN_RENDUM);

				GLMSG::SNETPC_FREE_PK_A2F_MAP_MOVE NetMsg;
				NetMsg.nidMAP		= pFreePK->m_sMap;
				NetMsg.vPos			= vGenPos;
				NetMsg.bCurMapCheck	= TRUE;
				NetMsg.dwCharID		= pCharAG->m_dwCharID;
				GLAgentServer::GetInstance().SENDTOFIELDSVR(pCharAG->m_nChannel, pCharAG->m_dwCurFieldSvr, &NetMsg);
			}
		}
	}
}

HRESULT GLPVPFreePKAgent::MsgProcess(NET_MSG_GENERIC* nmg, DWORD dwClientID, DWORD dwGaeaID)
{
	if (!nmg) return E_FAIL;

	switch (nmg->nType)
	{
	case NET_MSG_GCTRL_FREE_PK_F2A_BATTLEINFO_PC:
	{
		GLMSG::SNET_FREE_PK_F2A_BATTLEINFO_PC* pNetMsg = (GLMSG::SNET_FREE_PK_F2A_BATTLEINFO_PC*)nmg;
		RequestInfoPC(pNetMsg->dwCharID);
	}
	break;
	case NET_MSG_GCTRL_FREE_PK_C2A_PARTICIPATE_REQ:
	{
		GLMSG::SNETPC_FREE_PK_C2A_PARTICIPATE_REQ* pNetMsg = (GLMSG::SNETPC_FREE_PK_C2A_PARTICIPATE_REQ*)nmg;
		if (pNetMsg->dwID == GAEAID_NULL)		return E_FAIL;
		if (pNetMsg->dwCharID == GAEAID_NULL)	return E_FAIL;

		RequestPlayerRegister(pNetMsg->dwID, pNetMsg->dwCharID, pNetMsg->wLevel);
	}
	break;
	case NET_MSG_GCTRL_FREE_PK_F2AC_RANKING_UPDATE:
	{
		GLMSG::SNETPC_FREE_PK_F2AC_RANKING_UPDATE* pNetMsg = (GLMSG::SNETPC_FREE_PK_F2AC_RANKING_UPDATE*)nmg;

		GLPVPFreePK* pFreePK = Find(pNetMsg->dwID);
		if (pFreePK)
		{
			pFreePK->m_vecFreePKRanking.clear();

			for (int i = 0; i < FREE_PK_MAX_RANK; i++)
			{
				if (pNetMsg->sFreePKRanking_[i].dwCharID != GAEAID_NULL)
					pFreePK->m_vecFreePKRanking.push_back(pNetMsg->sFreePKRanking_[i]);
			}

			if (!pFreePK->m_vecFreePKRanking.empty())
				std::sort(pFreePK->m_vecFreePKRanking.begin(), pFreePK->m_vecFreePKRanking.end(), SortByKillAgent);

			GLAgentServer::GetInstance().SENDTOALLCLIENT(pNetMsg, 0);
		}
	}
	break;
	}

	return S_OK;
}

GLPVPFreePK* GLPVPFreePKAgent::Find(DWORD dwID)
{
	FREEPK_VEC_ITER iter		= m_vecFreePK.begin();
	FREEPK_VEC_ITER iter_end	= m_vecFreePK.end();
	for (; iter != iter_end; iter++)
	{
		if ((*iter).m_dwID == dwID)
			return &(*iter);
	}

	return NULL;
}

GLPVPFreePKAgent& GLPVPFreePKAgent::GetInstance()
{
	static GLPVPFreePKAgent cInstance;
	return cInstance;
}