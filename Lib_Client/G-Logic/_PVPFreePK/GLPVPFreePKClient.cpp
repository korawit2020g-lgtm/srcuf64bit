/////////////////////////////////////////////////////////////////////////////
//	FileName	: GLPVPFreePKClient.cpp
//	Project		: Lib -- RanClient
//	Coder		: LG-7

#include "stdafx.h"
#include "GLPVPFreePKClient.h"

#include "../Lib_Client/DxGlobalStage.h"
#include "../Lib_ClientUI/Interface/InnerInterface.h"
#include "../Lib_ClientUI/Interface/GameTextControl.h"
#include "../Lib_ClientUI/Interface/UITextControl.h"
#include "../Lib_ClientUI/Interface/CompetitionWindow.h"
#include "../Lib_ClientUI/Interface/PVPFreePK/PVPFreePKPage.h"
#include "../Lib_ClientUI/Interface/PVPFreePK/FreePKRankingDisplay.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

BOOL SortByKillClient(const SFREE_PK_RANKING& L_Rank, const SFREE_PK_RANKING& R_Rank)
{
	return L_Rank.wKill > R_Rank.wKill;
}

GLPVPFreePKClient::GLPVPFreePKClient()
{
	m_vecFreePK.clear();
}

GLPVPFreePKClient::~GLPVPFreePKClient()
{
}

void GLPVPFreePKClient::SetEventState(DWORD dwID, FREE_PK_STATE emState)
{
	GLPVPFreePK* pFreePK = Find(dwID);
	if (!pFreePK) return;

	pFreePK->m_emState = emState;

	switch (emState)
	{
	case FREE_PK_STATE_ENDED:		DoStateEnd(pFreePK->m_dwID);		break;
	case FREE_PK_STATE_REGISTER:	DoStateRegister(pFreePK->m_dwID);	break;
	case FREE_PK_STATE_BATTLE:		DoStateBattle(pFreePK->m_dwID);		break;
	case FREE_PK_STATE_REWARD:		DoStateReward(pFreePK->m_dwID);		break;
	}
}

void GLPVPFreePKClient::DoStateEnd(DWORD dwID)
{
	GLPVPFreePK* pFreePK = Find(dwID);
	if (!pFreePK) return;

	GLLandManClient* pLandMan = GLGaeaClient::GetInstance().GetActiveMap();
	if (pLandMan->GetMapID().dwID == pFreePK->m_sMap.dwID)
		pLandMan->m_bPVPFreePKMap = false;

	SMAPNODE* pMapNode = GLGaeaClient::GetInstance().FindMapNode(pFreePK->m_sMap);
	if (pMapNode)
	{
		CString strTemp;
		strTemp.Format((char*)ID2GAMEINTEXT("FREE_PK_ENDED"), pMapNode->strMapName.c_str());

		CInnerInterface::GetInstance().PrintConsoleText(strTemp);
		CInnerInterface::GetInstance().ShowExtraNotice(NS_UITEXTCOLOR::WHITE, strTemp);

		if (GLGaeaClient::GetInstance().GetActiveMap()->GetMapID() == pFreePK->m_sMap)
			CInnerInterface::GetInstance().SetFreePKRankingDisplayOpen(FALSE);
	}

	pFreePK->m_fRemain = 0.0f;
}

void GLPVPFreePKClient::DoStateRegister(DWORD dwID)
{
	GLPVPFreePK* pFreePK = Find(dwID);
	if (!pFreePK) return;

	GLLandManClient* pLandMan = GLGaeaClient::GetInstance().GetActiveMap();
	if (pLandMan->GetMapID().dwID == pFreePK->m_sMap.dwID)
		pLandMan->m_bPVPFreePKMap = true;

	SMAPNODE* pMapNode = GLGaeaClient::GetInstance().FindMapNode(pFreePK->m_sMap);
	if (pMapNode)
	{
		CString strTemp;
		strTemp.Format((char*)ID2GAMEINTEXT("FREE_PK_REG"), pMapNode->strMapName.c_str());

		CInnerInterface::GetInstance().PrintConsoleText(strTemp);
		CInnerInterface::GetInstance().ShowExtraNotice(NS_UITEXTCOLOR::WHITE, strTemp);
	}
}

void GLPVPFreePKClient::DoStateBattle(DWORD dwID)
{
	GLPVPFreePK* pFreePK = Find(dwID);
	if (!pFreePK) return;

	SMAPNODE* pMapNode = GLGaeaClient::GetInstance().FindMapNode(pFreePK->m_sMap);
	if (pMapNode)
	{
		CString strTemp;
		strTemp.Format((char*)ID2GAMEINTEXT("FREE_PK_BATTLE"), pMapNode->strMapName.c_str());

		CInnerInterface::GetInstance().PrintConsoleText(strTemp);
		CInnerInterface::GetInstance().ShowExtraNotice(NS_UITEXTCOLOR::WHITE, strTemp);
	}
}

void GLPVPFreePKClient::DoStateReward(DWORD dwID)
{
	GLPVPFreePK* pFreePK = Find(dwID);
	if (!pFreePK) return;

	SMAPNODE* pMapNode = GLGaeaClient::GetInstance().FindMapNode(pFreePK->m_sMap);
	if (pMapNode)
	{
		CString strTemp;
		strTemp.Format((char*)ID2GAMEINTEXT("FREE_PK_REWARD"), pMapNode->strMapName.c_str());

		CInnerInterface::GetInstance().PrintConsoleText(strTemp);
		CInnerInterface::GetInstance().ShowExtraNotice(NS_UITEXTCOLOR::WHITE, strTemp);
	}
}

void GLPVPFreePKClient::NotifyTimeToStart(DWORD dwID, WORD wTime)
{
	GLPVPFreePK* pFreePK = Find(dwID);
	if (!pFreePK) return;

	if (wTime > 0)
	{
		SMAPNODE* pMapNode = GLGaeaClient::GetInstance().FindMapNode(pFreePK->m_sMap);
		if (pMapNode)
		{
			CString strTemp;
			strTemp.Format((char*)ID2GAMEINTEXT("FREE_PK_TOBATTLE"), pMapNode->strMapName.c_str(), wTime);

			CInnerInterface::GetInstance().PrintConsoleText(strTemp);
			CInnerInterface::GetInstance().ShowExtraNotice(NS_UITEXTCOLOR::WHITE, strTemp);
		}
	}
}

void GLPVPFreePKClient::DoParticipate(DWORD dwID)
{
	GLPVPFreePK* pFreePK = Find(dwID);
	if (!pFreePK) return;

	GLCharacter* pCharacter = GLGaeaClient::GetInstance().GetCharacter();
	if (pCharacter)
	{
		if (pFreePK->m_emState != FREE_PK_STATE_BATTLE)
		{
			CInnerInterface::GetInstance().PrintMsgTextDlg(NS_UITEXTCOLOR::DISABLE, ID2GAMEINTEXT("FREE_PK_PARTICIPATE_FB_NOTPOSSIBLE"));
			return;
		}

		if (DxGlobalStage::GetInstance().GetChannel() != 0)
		{
			CInnerInterface::GetInstance().PrintMsgText(NS_UITEXTCOLOR::NEGATIVE, ID2GAMEINTEXT("FREE_PK_PARTICIPATE_FB_INVALID_CHANNEL"));
			return;
		}

		if (pCharacter->m_wLevel < pFreePK->m_wLevelReq_Min || pCharacter->m_wLevel > pFreePK->m_wLevelReq_Max)
		{
			CString strTemp;
			strTemp.Format((char*)ID2GAMEINTEXT("FREE_PK_PARTICIPATE_FB_INVALID_LEVEL_REQ"), pFreePK->m_wLevelReq_Min, pFreePK->m_wLevelReq_Max);

			CInnerInterface::GetInstance().PrintMsgText(NS_UITEXTCOLOR::NEGATIVE, strTemp);
			return;
		}

		if (GLGaeaClient::GetInstance().GetActiveMap()->m_bPVPFreePKMap)
		{
			CInnerInterface::GetInstance().PrintMsgText(NS_UITEXTCOLOR::NEGATIVE, ID2GAMEINTEXT("FREE_PK_PARTICIPATE_FB_INVALID_MAP"));
			return;
		}

		GLMSG::SNETPC_FREE_PK_C2A_PARTICIPATE_REQ NetMsg;
		NetMsg.dwID		= pFreePK->m_dwID;
		NetMsg.dwCharID	= pCharacter->m_dwCharID;
		NetMsg.wLevel	= pCharacter->m_wLevel;
		NETSEND(&NetMsg);
	}
}

HRESULT GLPVPFreePKClient::MsgProcess(NET_MSG_GENERIC* nmg)
{
	if (!nmg) return E_FAIL;

	switch (nmg->nType)
	{
	case NET_MSG_GCTRL_FREE_PK_A2FC_STATE_REGISTER:
	{
		GLMSG::SNET_FREE_PK_A2FC_STATE_REGISTER* pNetMsg = (GLMSG::SNET_FREE_PK_A2FC_STATE_REGISTER*)nmg;

		GLPVPFreePK* pFreePK = Find(pNetMsg->dwID);
		if (!pFreePK) return E_FAIL;

		SetEventState(pFreePK->m_dwID, FREE_PK_STATE_REGISTER);
		pFreePK->m_fRemain = pNetMsg->fTime;

		CInnerInterface::GetInstance().SetCompetitionButtonAlarm(TRUE);
	}
	break;
	case NET_MSG_GCTRL_FREE_PK_A2FC_STATE_BATTLE:
	{
		GLMSG::SNET_FREE_PK_A2FC_STATE_BATTLE* pNetMsg = (GLMSG::SNET_FREE_PK_A2FC_STATE_BATTLE*)nmg;

		GLPVPFreePK* pFreePK = Find(pNetMsg->dwID);
		if (!pFreePK) return E_FAIL;

		SetEventState(pFreePK->m_dwID, FREE_PK_STATE_BATTLE);
		pFreePK->m_fRemain = pNetMsg->fTime;
	}
	break;
	case NET_MSG_GCTRL_FREE_PK_A2FC_STATE_REWARD:
	{
		GLMSG::SNET_FREE_PK_A2FC_STATE_REWARD* pNetMsg = (GLMSG::SNET_FREE_PK_A2FC_STATE_REWARD*)nmg;

		GLPVPFreePK* pFreePK = Find(pNetMsg->dwID);
		if (!pFreePK) return E_FAIL;

		SetEventState(pFreePK->m_dwID, FREE_PK_STATE_REWARD);
		pFreePK->m_fRemain = pNetMsg->fTime;
	}
	break;
	case NET_MSG_GCTRL_FREE_PK_A2FC_STATE_ENDED:
	{
		GLMSG::SNET_FREE_PK_A2FC_STATE_ENDED* pNetMsg = (GLMSG::SNET_FREE_PK_A2FC_STATE_ENDED*)nmg;

		GLPVPFreePK* pFreePK = Find(pNetMsg->dwID);
		if (!pFreePK) return E_FAIL;

		SetEventState(pFreePK->m_dwID, FREE_PK_STATE_ENDED);
	}
	break;
	case NET_MSG_GCTRL_FREE_PK_A2C_TOBATTLE_TIME:
	{
		GLMSG::SNET_FREE_PK_A2C_TOBATTLE_TIME* pNetMsg = (GLMSG::SNET_FREE_PK_A2C_TOBATTLE_TIME*)nmg;
		NotifyTimeToStart(pNetMsg->dwID, pNetMsg->wTime);
	}
	break;
	case NET_MSG_GCTRL_FREE_PK_A2FC_NEXTSCHED:
	{
		GLMSG::SNET_FREE_PK_A2FC_NEXTSCHED* pNetMsg = (GLMSG::SNET_FREE_PK_A2FC_NEXTSCHED*)nmg;

		GLPVPFreePK* pFreePK = Find(pNetMsg->dwID);
		if (!pFreePK) return E_FAIL;

		pFreePK->m_sScheduleNext = pNetMsg->sScheduleNext;
	}
	break;
	case NET_MSG_GCTRL_FREE_PK_A2C_BATTLEINFO_PC:
	{
		GLMSG::SNET_FREE_PK_A2C_BATTLEINFO_PC* pNetMsg = (GLMSG::SNET_FREE_PK_A2C_BATTLEINFO_PC*)nmg;

		if (pNetMsg->bBegin) m_vecFreePK.clear();
		else
		{
			if (!m_vecFreePK.empty())
			{
				std::sort(m_vecFreePK.begin(), m_vecFreePK.end());

				CInnerInterface::GetInstance().GetCompetitionWindow()->GetPVPFreePKPage()->RefreshUI();
			}
		}
	}
	break;
	case NET_MSG_GCTRL_FREE_PK_A2C_BATTLEINFO_PC_2:
	{
		GLMSG::SNET_FREE_PK_A2C_BATTLEINFO_PC_2* pNetMsg = (GLMSG::SNET_FREE_PK_A2C_BATTLEINFO_PC_2*)nmg;

		GLPVPFreePK* pFreePK = Find(pNetMsg->dwID);
		if (!pFreePK)
		{
			GLPVPFreePK sFreePK;
			sFreePK.m_dwID			= pNetMsg->dwID;
			sFreePK.m_sMap			= pNetMsg->sMap;
			sFreePK.m_wLevelReq_Min	= pNetMsg->wLevelReq_Min;
			sFreePK.m_wLevelReq_Max	= pNetMsg->wLevelReq_Max;
			sFreePK.m_wBattleTime	= pNetMsg->wBattleTime;
			for (int i = 0; i < FREE_PK_MAX_RANK; i++)
				sFreePK.m_sReward_[i] = pNetMsg->sReward_[i];
			sFreePK.m_emState		= pNetMsg->emState;
			sFreePK.m_fRemain		= pNetMsg->fRemain;
			sFreePK.m_sScheduleNext	= pNetMsg->sScheduleNext;

			m_vecFreePK.push_back(sFreePK);
		}
	}
	break;
	case NET_MSG_GCTRL_FREE_PK_A2C_PARTICIPATE_REQ_FB:
	{
		GLMSG::SNETPC_FREE_PK_A2C_PARTICIPATE_REQ_FB* pNetMsg = (GLMSG::SNETPC_FREE_PK_A2C_PARTICIPATE_REQ_FB*)nmg;

		switch (pNetMsg->emFB)
		{
		case FREE_PK_REGISTER_FB_NOT_POSSIBLE:
		{
			CInnerInterface::GetInstance().PrintMsgTextDlg(NS_UITEXTCOLOR::DISABLE, ID2GAMEINTEXT("FREE_PK_PARTICIPATE_FB_NOTPOSSIBLE"));
		}
		break;
		case FREE_PK_REGISTER_FB_INVALID_CHANNEL:
		{
			CInnerInterface::GetInstance().PrintMsgTextDlg(NS_UITEXTCOLOR::DISABLE, ID2GAMEINTEXT("FREE_PK_PARTICIPATE_FB_INVALID_CHANNEL"));
		}
		break;
		case FREE_PK_REGISTER_FB_INVALID_LEVEL_REQ:
		{
			CString strTemp;
			strTemp.Format((char*)ID2GAMEINTEXT("FREE_PK_PARTICIPATE_FB_INVALID_LEVEL_REQ"), pNetMsg->wLevelReq_Min, pNetMsg->wLevelReq_Max);

			CInnerInterface::GetInstance().PrintMsgText(NS_UITEXTCOLOR::NEGATIVE, strTemp);
		}
		break;
		case FREE_PK_REGISTER_FB_INVALID_MAP:
		{
			CInnerInterface::GetInstance().PrintMsgText(NS_UITEXTCOLOR::NEGATIVE, ID2GAMEINTEXT("FREE_PK_PARTICIPATE_FB_INVALID_MAP"));
		}
		break;
		}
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
				std::sort(pFreePK->m_vecFreePKRanking.begin(), pFreePK->m_vecFreePKRanking.end(), SortByKillClient);

			SMAPNODE* pMapNode = GLGaeaClient::GetInstance().FindMapNode(pFreePK->m_sMap);
			if (pMapNode)
			{
				CInnerInterface::GetInstance().GetFreePKRankingDisplay()->ResetAll();
				CInnerInterface::GetInstance().GetFreePKRankingDisplay()->SetFreePKRankingTitle(pMapNode->strMapName.c_str());
			}

			for (int i = 0; i < FREE_PK_MAX_RANK; i++)
			{
				if (pNetMsg->sFreePKRanking_[i].nIndex >= 0)
					CInnerInterface::GetInstance().GetFreePKRankingDisplay()->AddFreePKRanking(pNetMsg->sFreePKRanking_[i]);
			}

			GLCharacter* pCharacter = GLGaeaClient::GetInstance().GetCharacter();
			if (pCharacter) pCharacter->ReqMyFreePKRanking(pFreePK->m_dwID);
		}
	}
	break;
	case NET_MSG_GCTRL_FREE_PK_F2C_MY_RANKING_REQ_FB:
	{
		GLMSG::SNETPC_FREE_PK_F2C_MY_RANKING_REQ_FB* pNetMsg = (GLMSG::SNETPC_FREE_PK_F2C_MY_RANKING_REQ_FB*)nmg;

		GLPVPFreePK* pFreePK = Find(pNetMsg->dwID);
		if (pFreePK)
		{
			if (pNetMsg->sFreePKRanking.nIndex >= 0)
				CInnerInterface::GetInstance().GetFreePKRankingDisplay()->AddMyFreePKRanking(pNetMsg->sFreePKRanking);

			if (GLGaeaClient::GetInstance().GetActiveMap()->GetMapID() == pFreePK->m_sMap)
				CInnerInterface::GetInstance().SetFreePKRankingDisplayOpen(TRUE);
		}
	}
	break;
	}

	return S_OK;
}

bool GLPVPFreePKClient::FrameMove(float fTime, float fElapsedTime)
{
	if (m_vecFreePK.empty()) return true;

	FREEPK_VEC_ITER iter		= m_vecFreePK.begin();
	FREEPK_VEC_ITER iter_end	= m_vecFreePK.end();
	for (; iter != iter_end; iter++)
	{
		if ((*iter).m_emState == FREE_PK_STATE_REGISTER	||
			(*iter).m_emState == FREE_PK_STATE_BATTLE	||
			(*iter).m_emState == FREE_PK_STATE_REWARD)
		{
			if ((*iter).m_fRemain > 0.0f)
				(*iter).m_fRemain -= fElapsedTime;
		}
	}

	return true;
}

GLPVPFreePK* GLPVPFreePKClient::Find(DWORD dwID)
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

GLPVPFreePK* GLPVPFreePKClient::FindbyMapID(SNATIVEID sMapID)
{
	FREEPK_VEC_ITER iter		= m_vecFreePK.begin();
	FREEPK_VEC_ITER iter_end	= m_vecFreePK.end();
	for (; iter != iter_end; iter++)
	{
		if ((*iter).m_sMap == sMapID)
			return &(*iter);
	}

	return NULL;
}

GLPVPFreePKClient& GLPVPFreePKClient::GetInstance()
{
	static GLPVPFreePKClient cInstance;
	return cInstance;
}