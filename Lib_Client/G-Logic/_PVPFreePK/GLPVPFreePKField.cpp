/////////////////////////////////////////////////////////////////////////////
//	FileName	: GLPVPFreePKField.cpp
//	Project		: Lib -- RanClient
//	Coder		: LG-7

#include "stdafx.h"
#include "GLPVPFreePKField.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

GLPVPFreePKField::GLPVPFreePKField()
{
	m_vecFreePK.clear();
}

GLPVPFreePKField::~GLPVPFreePKField()
{
}

void GLPVPFreePKField::DoStateEnd(DWORD dwID)
{
	GLPVPFreePK* pFreePK = Find(dwID);
	if (!pFreePK) return;

	pFreePK->m_emState = FREE_PK_STATE_ENDED;

	GLLandMan* pLandMan = GLGaeaServer::GetInstance().GetByMapID(pFreePK->m_sMap);
	if (pLandMan) pLandMan->m_bPVPFreePKMap = false;

	pFreePK->m_mapFreePKRanking.clear();
	pFreePK->m_vecFreePKRanking.clear();
}

void GLPVPFreePKField::DoStateRegister(DWORD dwID)
{
	GLPVPFreePK* pFreePK = Find(dwID);
	if (!pFreePK) return;

	pFreePK->m_emState = FREE_PK_STATE_REGISTER;

	GLLandMan* pLandMan = GLGaeaServer::GetInstance().GetByMapID(pFreePK->m_sMap);
	if (pLandMan)
	{
		pLandMan->m_bPVPFreePKMap = true;

		GLCHARNODE* pCharNode = pLandMan->m_GlobPCList.m_pHead;
		for (; pCharNode; pCharNode = pCharNode->pNext)
		{
			if (pCharNode->Data->m_wLevel < pFreePK->m_wLevelReq_Min || pCharNode->Data->m_wLevel > pFreePK->m_wLevelReq_Max)
			{
				PDXLANDGATE pGate = pLandMan->GetLandGateMan().FindLandGate(pFreePK->m_wOutGate_[pCharNode->Data->m_wSchool]);
				if (pGate)
				{
					D3DXVECTOR3 vGenPos = pGate->GetGenPos(DxLandGate::GEN_RENDUM);

					GLGaeaServer::GetInstance().FreePKMoveMap(pCharNode->Data->m_dwCharID, pFreePK->m_sOutMap, vGenPos);
				}			
			}
		}
	}
}

void GLPVPFreePKField::DoStateBattle(DWORD dwID)
{
	GLPVPFreePK* pFreePK = Find(dwID);
	if (!pFreePK) return;

	pFreePK->m_emState = FREE_PK_STATE_BATTLE;
}

void GLPVPFreePKField::DoStateReward(DWORD dwID)
{
	GLPVPFreePK* pFreePK = Find(dwID);
	if (!pFreePK) return;

	pFreePK->m_emState = FREE_PK_STATE_REWARD;

	if (!pFreePK->m_vecFreePKRanking.empty())
	{
		if (pFreePK->m_vecFreePKRanking.size() < FREE_PK_MAX_RANK)
		{
			for (size_t i = 0; i < pFreePK->m_vecFreePKRanking.size(); i++)
			{
				PGLCHAR pChar = GLGaeaServer::GetInstance().GetCharID(pFreePK->m_vecFreePKRanking[i].dwCharID);
				if (pChar)
				{
					SITEM* pItem = GLItemMan::GetInstance().GetItem(pFreePK->m_sReward_[i]);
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
								pChar->m_dwGaeaID);
						}
					}
				}
			}
		}
		else
		{
			for (int i = 0; i < FREE_PK_MAX_RANK; i++)
			{
				PGLCHAR pChar = GLGaeaServer::GetInstance().GetCharID(pFreePK->m_vecFreePKRanking[i].dwCharID);
				if (pChar)
				{
					SITEM* pItem = GLItemMan::GetInstance().GetItem(pFreePK->m_sReward_[i]);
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
								pChar->m_dwGaeaID);
						}
					}
				}
			}
		}
	}
}

bool GLPVPFreePKField::LoadEvent(std::vector<std::string>& vecFiles)
{
	m_vecFreePK.clear();

	std::vector<std::string>::size_type i = 0, j = vecFiles.size();
	for (; i < j; ++i)
	{
		GLPVPFreePK sFreePK;
		bool bOK = sFreePK.LoadEvent(vecFiles[i]);
		if (!bOK)
		{
			CDebugSet::ToLogFile("GLPVPFreePKField::LoadEvent fail, %s", vecFiles[i].c_str());
			continue;
		}
		else sFreePK.FindScheduleFirst();

		m_vecFreePK.push_back(sFreePK);
	}

	std::sort(m_vecFreePK.begin(), m_vecFreePK.end());

	return true;
}

bool GLPVPFreePKField::FrameMove(float fElaps)
{
	FREEPK_VEC_ITER iter		= m_vecFreePK.begin();
	FREEPK_VEC_ITER iter_end	= m_vecFreePK.end();
	for (; iter != iter_end; iter++)
	{
		if ((*iter).IsBattle())
		{
			(*iter).m_fFreePKRankingUpdate += fElaps;

			if ((*iter).m_fFreePKRankingUpdate > 60.0f)
			{
				(*iter).m_fFreePKRankingUpdate = 0.0f;
				(*iter).UpdateFreePKRanking();
			}
		}
	}

	return true;
}

void GLPVPFreePKField::RequestInfoPC(DWORD dwCharID)
{
	PGLCHAR pchar = GLGaeaServer::GetInstance().GetCharID(dwCharID);
	if (!pchar)	return;

	GLMSG::SNET_FREE_PK_F2A_BATTLEINFO_PC netmsg2agent;
	netmsg2agent.dwCharID = dwCharID;
	GLGaeaServer::GetInstance().SENDTOAGENT(&netmsg2agent);
}

HRESULT GLPVPFreePKField::MsgProcess(NET_MSG_GENERIC* nmg, DWORD dwClientID, DWORD dwGaeaID)
{
	if (!nmg) return E_FAIL;

	switch (nmg->nType)
	{
	case NET_MSG_GCTRL_FREE_PK_A2FC_STATE_REGISTER:
	{
		GLMSG::SNET_FREE_PK_A2FC_STATE_REGISTER* pNetMsg = (GLMSG::SNET_FREE_PK_A2FC_STATE_REGISTER*)nmg;
		DoStateRegister(pNetMsg->dwID);
	}
	break;
	case NET_MSG_GCTRL_FREE_PK_A2FC_STATE_BATTLE:
	{
		GLMSG::SNET_FREE_PK_A2FC_STATE_BATTLE* pNetMsg = (GLMSG::SNET_FREE_PK_A2FC_STATE_BATTLE*)nmg;
		DoStateBattle(pNetMsg->dwID);
	}
	break;
	case NET_MSG_GCTRL_FREE_PK_A2FC_STATE_REWARD:
	{
		GLMSG::SNET_FREE_PK_A2FC_STATE_REWARD* pNetMsg = (GLMSG::SNET_FREE_PK_A2FC_STATE_REWARD*)nmg;
		DoStateReward(pNetMsg->dwID);
	}
	break;
	case NET_MSG_GCTRL_FREE_PK_A2FC_STATE_ENDED:
	{
		GLMSG::SNET_FREE_PK_A2FC_STATE_ENDED* pNetMsg = (GLMSG::SNET_FREE_PK_A2FC_STATE_ENDED*)nmg;
		DoStateEnd(pNetMsg->dwID);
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
	case NET_MSG_GCTRL_FREE_PK_C2F_MY_RANKING_REQ:
	{
		GLMSG::SNETPC_FREE_PK_C2F_MY_RANKING_REQ* pNetMsg = (GLMSG::SNETPC_FREE_PK_C2F_MY_RANKING_REQ*)nmg;

		GLPVPFreePK* pFreePK = Find(pNetMsg->dwID);
		if (!pFreePK)								return E_FAIL;

		PGLCHAR pChar = GLGaeaServer::GetInstance().GetCharID(pNetMsg->dwCharID);
		if (!pChar)									return E_FAIL;

		if (pFreePK->m_vecFreePKRanking.empty())	return E_FAIL;

		VEC_FREE_PK_RANKING_ITER iter_begin	= pFreePK->m_vecFreePKRanking.begin();
		VEC_FREE_PK_RANKING_ITER iter_end	= pFreePK->m_vecFreePKRanking.end();
		for (; iter_begin != iter_end; iter_begin++)
		{
			if (pChar->m_dwCharID == (*iter_begin).dwCharID)
			{
				GLMSG::SNETPC_FREE_PK_F2C_MY_RANKING_REQ_FB NetMsg;
				NetMsg.dwID				= pFreePK->m_dwID;
				NetMsg.sFreePKRanking	= (*iter_begin);
				GLGaeaServer::GetInstance().SENDTOCLIENT(pChar->m_dwClientID, &NetMsg);
				break;
			}
		}
	}
	break;
	}

	return S_OK;
}

GLPVPFreePK* GLPVPFreePKField::Find(DWORD dwID)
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

GLPVPFreePK* GLPVPFreePKField::FindbyMapID(SNATIVEID sMapID)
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

GLPVPFreePKField& GLPVPFreePKField::GetInstance()
{
	static GLPVPFreePKField cInstance;
	return cInstance;
}