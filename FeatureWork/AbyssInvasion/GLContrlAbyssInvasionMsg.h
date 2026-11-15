#pragma once

#include "GLContrlBaseMsg.h"
#include "GLContrlAbyssInvasionMsgEnum.h"

namespace GLMSG
{
	#pragma pack(1)
	struct SNETPC_ABYSS_ENTER_REQ
	{
		NET_MSG_GENERIC nmg;
		DWORD dwCharID;
		SNETPC_ABYSS_ENTER_REQ() : dwCharID(UINT_MAX)
		{ nmg.dwSize=sizeof(*this); nmg.nType=(EMNET_MSG)NET_MSG_GCTRL_ABYSS_C2A_ENTER_REQ; }
	};

	struct SNETPC_ABYSS_ENTER_FB
	{
		NET_MSG_GENERIC nmg;
		BYTE byResult;
		SNETPC_ABYSS_ENTER_FB() : byResult(0)
		{ nmg.dwSize=sizeof(*this); nmg.nType=(EMNET_MSG)NET_MSG_GCTRL_ABYSS_A2C_ENTER_FB; }
	};

	struct SNETPC_ABYSS_REJOIN_REQ
	{
		NET_MSG_GENERIC nmg;
		DWORD dwCharID;
		SNETPC_ABYSS_REJOIN_REQ() : dwCharID(UINT_MAX)
		{ nmg.dwSize=sizeof(*this); nmg.nType=(EMNET_MSG)NET_MSG_GCTRL_ABYSS_C2A_REJOIN_REQ; }
	};

	struct SNETPC_ABYSS_REJOIN_FB
	{
		NET_MSG_GENERIC nmg;
		BYTE byResult;
		SNETPC_ABYSS_REJOIN_FB() : byResult(0)
		{ nmg.dwSize=sizeof(*this); nmg.nType=(EMNET_MSG)NET_MSG_GCTRL_ABYSS_A2C_REJOIN_FB; }
	};

	struct SNETPC_ABYSS_INFO_REQ
	{
		NET_MSG_GENERIC nmg;
		DWORD dwCharID;
		SNETPC_ABYSS_INFO_REQ() : dwCharID(UINT_MAX)
		{ nmg.dwSize=sizeof(*this); nmg.nType=(EMNET_MSG)NET_MSG_GCTRL_ABYSS_C2A_INFO_REQ; }
	};

	struct SNETPC_ABYSS_INFO_FB
	{
		NET_MSG_GENERIC nmg;
		BOOL bEnabled;
		BOOL bInRoom;
		BOOL bRoomActive;
		WORD wLevelReq;
		BYTE byEntryRemain;
		BYTE byEntryLimit;
		BYTE byResetRemain;
		BYTE byResetLimit;
		BOOL bResetUnlimited;
		WORD wWave;
		WORD wWaveCount;
		DWORD dwRemain;
		SNETPC_ABYSS_INFO_FB() : bEnabled(FALSE), bInRoom(FALSE), bRoomActive(FALSE), wLevelReq(1),
			byEntryRemain(0), byEntryLimit(0), byResetRemain(0), byResetLimit(0), bResetUnlimited(FALSE),
			wWave(0), wWaveCount(0), dwRemain(0)
		{ nmg.dwSize=sizeof(*this); nmg.nType=(EMNET_MSG)NET_MSG_GCTRL_ABYSS_A2C_INFO_FB; }
	};

	struct SNETPC_ABYSS_ROOM_ACK
	{
		NET_MSG_GENERIC nmg;
		DWORD dwCharID;
		SNATIVEID sRoomMap;
		BOOL bSuccess;
		SNETPC_ABYSS_ROOM_ACK() : dwCharID(UINT_MAX), sRoomMap(false), bSuccess(FALSE)
		{ nmg.dwSize=sizeof(*this); nmg.nType=(EMNET_MSG)NET_MSG_GCTRL_ABYSS_F2A_ROOM_ACK; }
	};

	struct SNETPC_ABYSS_ROOM_START
	{
		NET_MSG_GENERIC nmg;
		DWORD dwRoomKey;
		SNATIVEID sRoomMap;
		SNETPC_ABYSS_ROOM_START() : dwRoomKey(UINT_MAX), sRoomMap(false)
		{ nmg.dwSize=sizeof(*this); nmg.nType=(EMNET_MSG)NET_MSG_GCTRL_ABYSS_A2F_ROOM_START; }
	};

	struct SNETPC_ABYSS_WAVE_STATE
	{
		NET_MSG_GENERIC nmg;
		SNATIVEID sRoomMap;
		WORD wWave;
		WORD wWaveCount;
		DWORD dwRemain;
		SNETPC_ABYSS_WAVE_STATE() : sRoomMap(false), wWave(0), wWaveCount(0), dwRemain(0)
		{ nmg.dwSize=sizeof(*this); nmg.nType=(EMNET_MSG)NET_MSG_GCTRL_ABYSS_F2A_WAVE_STATE; }
	};

	struct SNETPC_ABYSS_MAP_MOVE
	{
		NET_MSG_GENERIC nmg;
		DWORD dwCharID;
		SNATIVEID sMapID;
		D3DXVECTOR3 vPos;
		BOOL bCurMapCheck;
		SNETPC_ABYSS_MAP_MOVE() : dwCharID(UINT_MAX), sMapID(false), vPos(0,0,0), bCurMapCheck(TRUE)
		{ nmg.dwSize=sizeof(*this); nmg.nType=(EMNET_MSG)NET_MSG_GCTRL_ABYSS_A2F_MAP_MOVE; }
	};

	struct SNETPC_ABYSS_ROOM_END
	{
		NET_MSG_GENERIC nmg;
		DWORD dwRoomKey;
		SNATIVEID sRoomMap;
		SNETPC_ABYSS_ROOM_END() : dwRoomKey(UINT_MAX), sRoomMap(false)
		{ nmg.dwSize=sizeof(*this); nmg.nType=(EMNET_MSG)NET_MSG_GCTRL_ABYSS_F2A_ROOM_END; }
	};

	struct SNETPC_ABYSS_RESET_REQ
	{
		NET_MSG_GENERIC nmg;
		WORD wPosX;
		WORD wPosY;
		SNETPC_ABYSS_RESET_REQ() : wPosX(0), wPosY(0)
		{ nmg.dwSize=sizeof(*this); nmg.nType=(EMNET_MSG)NET_MSG_GCTRL_ABYSS_C2F_RESET_REQ; }
	};

	struct SNETPC_ABYSS_RESET_FB
	{
		NET_MSG_GENERIC nmg;
		BYTE byResult;
		SNETPC_ABYSS_RESET_FB() : byResult(4)
		{ nmg.dwSize=sizeof(*this); nmg.nType=(EMNET_MSG)NET_MSG_GCTRL_ABYSS_F2C_RESET_FB; }
	};
	#pragma pack()
}
