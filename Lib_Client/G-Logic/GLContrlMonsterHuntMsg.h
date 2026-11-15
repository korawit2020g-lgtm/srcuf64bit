#pragma once

#include "GLContrlBaseMsg.h"
#include "GLContrlMonsterHuntMsgEnum.h"
#include "GLMonsterHuntData.h"

namespace GLMSG
{
	#pragma pack(1)
	struct SNET_MONSTER_HUNT_STATE_REGISTER
	{
		NET_MSG_GENERIC nmg;
		float fTime;
		SNET_MONSTER_HUNT_STATE_REGISTER() : fTime(0) { nmg.dwSize=sizeof(*this); nmg.nType=NET_MSG_GCTRL_MONSTER_HUNT_A2FC_STATE_REGISTER; }
	};

	struct SNET_MONSTER_HUNT_STATE_BATTLE
	{
		NET_MSG_GENERIC nmg;
		float fTime;
		WORD wPlayerNum;
		SNET_MONSTER_HUNT_STATE_BATTLE() : fTime(0), wPlayerNum(0) { nmg.dwSize=sizeof(*this); nmg.nType=NET_MSG_GCTRL_MONSTER_HUNT_A2FC_STATE_BATTLE; }
	};

	struct SNET_MONSTER_HUNT_STATE_ENDED
	{
		NET_MSG_GENERIC nmg;
		SNET_MONSTER_HUNT_STATE_ENDED() { nmg.dwSize=sizeof(*this); nmg.nType=NET_MSG_GCTRL_MONSTER_HUNT_A2FC_STATE_ENDED; }
	};

	struct SNET_MONSTER_HUNT_TIME
	{
		NET_MSG_GENERIC nmg;
		float fTime;
		SNET_MONSTER_HUNT_TIME() : fTime(0) { nmg.dwSize=sizeof(*this); nmg.nType=NET_MSG_GCTRL_MONSTER_HUNT_A2C_TIME; }
	};

	struct SNET_MONSTER_HUNT_NEXTSCHED
	{
		NET_MSG_GENERIC nmg;
		MONSTER_HUNT_SCHED_NEXT sScheduleNext;
		SNET_MONSTER_HUNT_NEXTSCHED() { nmg.dwSize=sizeof(*this); nmg.nType=NET_MSG_GCTRL_MONSTER_HUNT_A2FC_NEXTSCHED; }
	};

	struct SNETPC_MONSTER_HUNT_REGISTER_REQ
	{
		NET_MSG_GENERIC nmg;
		DWORD dwCharID;
		WORD wLevel;
		BOOL bRegister;
		SNETPC_MONSTER_HUNT_REGISTER_REQ() : dwCharID(MONSTER_HUNT_PLAYER_NULL), wLevel(1), bRegister(TRUE) { nmg.dwSize=sizeof(*this); nmg.nType=NET_MSG_GCTRL_MONSTER_HUNT_C2A_REGISTER_REQ; }
	};

	struct SNETPC_MONSTER_HUNT_REGISTER_FB
	{
		NET_MSG_GENERIC nmg;
		MONSTER_HUNT_REGISTER_FB emFB;
		SNETPC_MONSTER_HUNT_REGISTER_FB() : emFB(MONSTER_HUNT_REGISTER_FB_FAILED) { nmg.dwSize=sizeof(*this); nmg.nType=NET_MSG_GCTRL_MONSTER_HUNT_A2C_REGISTER_FB; }
	};

	struct SNETPC_MONSTER_HUNT_REJOIN_REQ
	{
		NET_MSG_GENERIC nmg;
		DWORD dwCharID;
		SNETPC_MONSTER_HUNT_REJOIN_REQ() : dwCharID(MONSTER_HUNT_PLAYER_NULL) { nmg.dwSize=sizeof(*this); nmg.nType=NET_MSG_GCTRL_MONSTER_HUNT_C2A_REJOIN_REQ; }
	};

	struct SNETPC_MONSTER_HUNT_REJOIN_FB
	{
		NET_MSG_GENERIC nmg;
		MONSTER_HUNT_REJOIN_FB emFB;
		SNETPC_MONSTER_HUNT_REJOIN_FB() : emFB(MONSTER_HUNT_REJOIN_FB_FAILED) { nmg.dwSize=sizeof(*this); nmg.nType=NET_MSG_GCTRL_MONSTER_HUNT_A2C_REJOIN_FB; }
	};

	struct SNETPC_MONSTER_HUNT_MAPEXIT_REQ
	{
		NET_MSG_GENERIC nmg;
		DWORD dwCharID;
		SNETPC_MONSTER_HUNT_MAPEXIT_REQ() : dwCharID(MONSTER_HUNT_PLAYER_NULL) { nmg.dwSize=sizeof(*this); nmg.nType=NET_MSG_GCTRL_MONSTER_HUNT_C2A_MAPEXIT_REQ; }
	};

	struct SNETPC_MONSTER_HUNT_MAP_MOVE
	{
		NET_MSG_GENERIC nmg;
		DWORD dwCharID;
		SNATIVEID nidMAP;
		D3DXVECTOR3 vPos;
		BOOL bCurMapCheck;
		SNETPC_MONSTER_HUNT_MAP_MOVE() : dwCharID(MONSTER_HUNT_PLAYER_NULL), nidMAP(false), vPos(0,0,0), bCurMapCheck(TRUE) { nmg.dwSize=sizeof(*this); nmg.nType=NET_MSG_GCTRL_MONSTER_HUNT_A2F_MAP_MOVE; }
	};

	struct SNETPC_MONSTER_HUNT_PLAYER_DATA
	{
		NET_MSG_GENERIC nmg;
		MONSTER_HUNT_REGISTER_DATA sPlayer;
		SNETPC_MONSTER_HUNT_PLAYER_DATA() { nmg.dwSize=sizeof(*this); nmg.nType=NET_MSG_GCTRL_MONSTER_HUNT_A2F_PLAYER_DATA; }
	};

	struct SNET_MONSTER_HUNT_F2A_BATTLEINFO_PC
	{
		NET_MSG_GENERIC nmg;
		DWORD dwCharID;
		BOOL bMonsterHuntMap;
		SNET_MONSTER_HUNT_F2A_BATTLEINFO_PC() : dwCharID(MONSTER_HUNT_PLAYER_NULL), bMonsterHuntMap(FALSE) { nmg.dwSize=sizeof(*this); nmg.nType=NET_MSG_GCTRL_MONSTER_HUNT_F2A_BATTLEINFO_PC; }
	};

	struct SNET_MONSTER_HUNT_A2C_BATTLEINFO_PC
	{
		NET_MSG_GENERIC nmg;
		MONSTER_HUNT_STATE emState;
		MONSTER_HUNT_SCHED_NEXT sScheduleNext;
		float fTime;
		BOOL bRegistered;
		WORD wLevelReq;
		WORD wPlayerLimit;
		BYTE byEntryRemain;
		BYTE byEntryLimit;
		BYTE byResetRemain;
		BYTE byResetLimit;
		BOOL bDailyPartyMode;
		BOOL bResetUnlimited;
		SNET_MONSTER_HUNT_A2C_BATTLEINFO_PC()
			: emState(MONSTER_HUNT_STATE_ENDED), fTime(0), bRegistered(FALSE)
			, wLevelReq(1), wPlayerLimit(1), byEntryRemain(0), byEntryLimit(0)
			, byResetRemain(0), byResetLimit(0), bDailyPartyMode(FALSE), bResetUnlimited(FALSE)
		{ nmg.dwSize=sizeof(*this); nmg.nType=NET_MSG_GCTRL_MONSTER_HUNT_A2C_BATTLEINFO_PC; }
	};

	struct SNETPC_MONSTER_HUNT_INFO_REQ
	{
		NET_MSG_GENERIC nmg;
		DWORD dwCharID;
		SNETPC_MONSTER_HUNT_INFO_REQ() : dwCharID(MONSTER_HUNT_PLAYER_NULL)
		{
			nmg.dwSize=sizeof(*this);
			nmg.nType=NET_MSG_GCTRL_MONSTER_HUNT_C2A_INFO_REQ;
		}
	};

	struct SNETPC_MONSTER_HUNT_RESET_REQ
	{
		NET_MSG_GENERIC nmg;
		WORD wPosX;
		WORD wPosY;
		SNETPC_MONSTER_HUNT_RESET_REQ() : wPosX(0), wPosY(0)
		{ nmg.dwSize=sizeof(*this); nmg.nType=NET_MSG_GCTRL_MONSTER_HUNT_C2F_RESET_REQ; }
	};

	struct SNETPC_MONSTER_HUNT_RESET_FB
	{
		NET_MSG_GENERIC nmg;
		BYTE byResult; /* 1=success, 2=already used, 3=invalid item, 4=db error */
		SNETPC_MONSTER_HUNT_RESET_FB() : byResult(4)
		{ nmg.dwSize=sizeof(*this); nmg.nType=NET_MSG_GCTRL_MONSTER_HUNT_F2C_RESET_FB; }
	};

	struct SNETPC_MONSTER_HUNT_ROOM_ACK
	{
		NET_MSG_GENERIC nmg;
		DWORD dwCharID;
		SNATIVEID sRoomMap;
		BOOL bSuccess;
		SNETPC_MONSTER_HUNT_ROOM_ACK() : dwCharID(MONSTER_HUNT_PLAYER_NULL), sRoomMap(false), bSuccess(FALSE)
		{ nmg.dwSize=sizeof(*this); nmg.nType=NET_MSG_GCTRL_MONSTER_HUNT_F2A_ROOM_ACK; }
	};
	#pragma pack()
}
