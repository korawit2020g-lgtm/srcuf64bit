/////////////////////////////////////////////////////////////////////////////
//	FileName	: GLContrlFreePKMsg.h
//	Project		: Lib -- RanClient
//	Coder		: LG-7

#pragma once

#include "GLContrlBaseMsg.h"

#include "GLPVPFreePKData.h"
#include "GLContrlFreePKMsgEnum.h"

namespace GLMSG
{
#pragma pack(1)

	struct SNET_FREE_PK_A2FC_STATE_REGISTER
	{
		NET_MSG_GENERIC	nmg;

		DWORD			dwID;
		float			fTime;

		SNET_FREE_PK_A2FC_STATE_REGISTER()
			: dwID(GAEAID_NULL)
			, fTime(0.0f)
		{
			nmg.dwSize	= sizeof(*this);
			nmg.nType	= NET_MSG_GCTRL_FREE_PK_A2FC_STATE_REGISTER;
			GASSERT(nmg.dwSize <= NET_DATA_BUFSIZE);
		}
	};

	struct SNET_FREE_PK_A2FC_STATE_BATTLE
	{
		NET_MSG_GENERIC	nmg;

		DWORD			dwID;
		float			fTime;

		SNET_FREE_PK_A2FC_STATE_BATTLE()
			: dwID(GAEAID_NULL)
			, fTime(0.0f)
		{
			nmg.dwSize	= sizeof(*this);
			nmg.nType	= NET_MSG_GCTRL_FREE_PK_A2FC_STATE_BATTLE;
			GASSERT(nmg.dwSize <= NET_DATA_BUFSIZE);
		}
	};

	struct SNET_FREE_PK_A2FC_STATE_REWARD
	{
		NET_MSG_GENERIC	nmg;

		DWORD			dwID;
		float			fTime;

		SNET_FREE_PK_A2FC_STATE_REWARD()
			: dwID(GAEAID_NULL)
			, fTime(0.0f)
		{
			nmg.dwSize	= sizeof(*this);
			nmg.nType	= NET_MSG_GCTRL_FREE_PK_A2FC_STATE_REWARD;
			GASSERT(nmg.dwSize <= NET_DATA_BUFSIZE);
		}
	};

	struct SNET_FREE_PK_A2FC_STATE_ENDED
	{
		NET_MSG_GENERIC	nmg;

		DWORD			dwID;

		SNET_FREE_PK_A2FC_STATE_ENDED()
			: dwID(GAEAID_NULL)
		{
			nmg.dwSize	= sizeof(*this);
			nmg.nType	= NET_MSG_GCTRL_FREE_PK_A2FC_STATE_ENDED;
			GASSERT(nmg.dwSize <= NET_DATA_BUFSIZE);
		}
	};

	struct SNET_FREE_PK_A2C_TOBATTLE_TIME
	{
		NET_MSG_GENERIC	nmg;

		DWORD			dwID;
		WORD			wTime;

		SNET_FREE_PK_A2C_TOBATTLE_TIME()
			: dwID(GAEAID_NULL)
			, wTime(0)
		{
			nmg.dwSize	= sizeof(*this);
			nmg.nType	= NET_MSG_GCTRL_FREE_PK_A2C_TOBATTLE_TIME;
			GASSERT(nmg.dwSize <= NET_DATA_BUFSIZE);
		}
	};

	struct SNET_FREE_PK_A2FC_NEXTSCHED
	{
		NET_MSG_GENERIC		nmg;

		DWORD				dwID;
		FREE_PK_SCHED_NEXT	sScheduleNext;

		SNET_FREE_PK_A2FC_NEXTSCHED()
			: dwID(GAEAID_NULL)
			, sScheduleNext(FREE_PK_SCHED_NEXT())
		{
			nmg.dwSize	= sizeof(*this);
			nmg.nType	= NET_MSG_GCTRL_FREE_PK_A2FC_NEXTSCHED;
			GASSERT(nmg.dwSize <= NET_DATA_BUFSIZE);
		}
	};

	struct SNET_FREE_PK_F2A_BATTLEINFO_PC
	{
		NET_MSG_GENERIC	nmg;

		DWORD			dwCharID;

		SNET_FREE_PK_F2A_BATTLEINFO_PC()
			: dwCharID(GAEAID_NULL)
		{
			nmg.dwSize	= sizeof(*this);
			nmg.nType	= NET_MSG_GCTRL_FREE_PK_F2A_BATTLEINFO_PC;
			GASSERT(nmg.dwSize <= NET_DATA_BUFSIZE);
		}
	};

	struct SNET_FREE_PK_A2C_BATTLEINFO_PC
	{
		NET_MSG_GENERIC	nmg;

		BOOL			bBegin;

		SNET_FREE_PK_A2C_BATTLEINFO_PC()
			: bBegin(TRUE)
		{
			nmg.dwSize	= sizeof(*this);
			nmg.nType	= NET_MSG_GCTRL_FREE_PK_A2C_BATTLEINFO_PC;
			GASSERT(nmg.dwSize <= NET_DATA_BUFSIZE);
		}
	};

	struct SNET_FREE_PK_A2C_BATTLEINFO_PC_2
	{
		NET_MSG_GENERIC		nmg;

		DWORD				dwID;
		SNATIVEID			sMap;
		WORD				wLevelReq_Min;
		WORD				wLevelReq_Max;
		WORD				wBattleTime;
		SNATIVEID			sReward_[FREE_PK_MAX_RANK];
		FREE_PK_STATE		emState;
		float				fRemain;
		FREE_PK_SCHED_NEXT	sScheduleNext;

		SNET_FREE_PK_A2C_BATTLEINFO_PC_2()
			: dwID(GAEAID_NULL)
			, sMap(NATIVEID_NULL())
			, wLevelReq_Min(0)
			, wLevelReq_Max(0)
			, wBattleTime(0)
			, emState(FREE_PK_STATE_ENDED)
			, fRemain(0.0f)
			, sScheduleNext(FREE_PK_SCHED_NEXT())
		{
			nmg.dwSize	= sizeof(*this);
			nmg.nType	= NET_MSG_GCTRL_FREE_PK_A2C_BATTLEINFO_PC_2;
			GASSERT(nmg.dwSize <= NET_DATA_BUFSIZE);

			for (int i = 0; i < FREE_PK_MAX_RANK; i++)
				sReward_[i] = NATIVEID_NULL();
		}
	};

	struct SNETPC_FREE_PK_C2A_PARTICIPATE_REQ
	{
		NET_MSG_GENERIC		nmg;

		DWORD				dwID;
		DWORD				dwCharID;
		WORD				wLevel;

		SNETPC_FREE_PK_C2A_PARTICIPATE_REQ()
			: dwID(GAEAID_NULL)
			, dwCharID(GAEAID_NULL)
			, wLevel(0)
		{
			nmg.dwSize	= sizeof(*this);
			nmg.nType	= NET_MSG_GCTRL_FREE_PK_C2A_PARTICIPATE_REQ;
			GASSERT(nmg.dwSize <= NET_DATA_BUFSIZE);
		}
	};

	struct SNETPC_FREE_PK_A2C_PARTICIPATE_REQ_FB
	{
		NET_MSG_GENERIC		nmg;

		FREE_PK_REGISTER_FB	emFB;
		WORD				wLevelReq_Min;
		WORD				wLevelReq_Max;

		SNETPC_FREE_PK_A2C_PARTICIPATE_REQ_FB()
			: emFB(FREE_PK_REGISTER_FB_NONE)
			, wLevelReq_Min(0)
			, wLevelReq_Max(0)
		{
			nmg.dwSize	= sizeof(*this);
			nmg.nType	= NET_MSG_GCTRL_FREE_PK_A2C_PARTICIPATE_REQ_FB;
			GASSERT(nmg.dwSize <= NET_DATA_BUFSIZE);
		}
	};

	struct SNETPC_FREE_PK_A2F_MAP_MOVE
	{
		NET_MSG_GENERIC	nmg;

		SNATIVEID		nidMAP;
		DWORD			dwCharID;
		D3DXVECTOR3		vPos;
		BOOL			bCurMapCheck;

		SNETPC_FREE_PK_A2F_MAP_MOVE()
			: nidMAP(false)
			, dwCharID(GAEAID_NULL)
			, vPos(0.0f, 0.0f, 0.0f)
			, bCurMapCheck(FALSE)
		{
			nmg.dwSize	= sizeof(*this);
			nmg.nType	= NET_MSG_GCTRL_FREE_PK_A2F_MAP_MOVE;
			GASSERT(nmg.dwSize <= NET_DATA_BUFSIZE);
		}
	};

	struct SNETPC_FREE_PK_F2AC_RANKING_UPDATE
	{
		NET_MSG_GENERIC		nmg;

		DWORD				dwID;
		SFREE_PK_RANKING	sFreePKRanking_[FREE_PK_MAX_RANK];

		SNETPC_FREE_PK_F2AC_RANKING_UPDATE()
			: dwID(GAEAID_NULL)
		{
			nmg.dwSize	= sizeof(*this);
			nmg.nType	= NET_MSG_GCTRL_FREE_PK_F2AC_RANKING_UPDATE;
			GASSERT(nmg.dwSize <= NET_DATA_BUFSIZE);

			for (int i = 0; i < FREE_PK_MAX_RANK; i++)
				sFreePKRanking_[i] = SFREE_PK_RANKING();
		}
	};

	struct SNETPC_FREE_PK_C2F_MY_RANKING_REQ
	{
		NET_MSG_GENERIC	nmg;

		DWORD			dwID;
		DWORD			dwCharID;

		SNETPC_FREE_PK_C2F_MY_RANKING_REQ()
			: dwID(GAEAID_NULL)
			, dwCharID(GAEAID_NULL)
		{
			nmg.dwSize	= sizeof(*this);
			nmg.nType	= NET_MSG_GCTRL_FREE_PK_C2F_MY_RANKING_REQ;
			GASSERT(nmg.dwSize <= NET_DATA_BUFSIZE);
		}
	};

	struct SNETPC_FREE_PK_F2C_MY_RANKING_REQ_FB
	{
		NET_MSG_GENERIC		nmg;

		DWORD				dwID;
		SFREE_PK_RANKING	sFreePKRanking;

		SNETPC_FREE_PK_F2C_MY_RANKING_REQ_FB()
			: dwID(GAEAID_NULL)
			, sFreePKRanking(SFREE_PK_RANKING())
		{
			nmg.dwSize	= sizeof(*this);
			nmg.nType	= NET_MSG_GCTRL_FREE_PK_F2C_MY_RANKING_REQ_FB;
			GASSERT(nmg.dwSize <= NET_DATA_BUFSIZE);
		}
	};

#pragma pack()
}