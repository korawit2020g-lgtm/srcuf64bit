#ifndef S_CRANLIFEVIRTUALMSG_H_
#define S_CRANLIFEVIRTUALMSG_H_

#if _MSC_VER > 1000
#pragma once
#endif

// Private server-side messages used by Ran Life.  These packets are never
// accepted as client traffic.  The admin message is additionally protected by
// MSG_LIST::bLocalOrigin; the ready message only travels Field -> Agent.
// 3991-3995 belong to the human Offline Player protocol/local DB results.
// Keep these two IDs distinct: Offline dispatch runs before RanLife dispatch.
// Agent and Field must be updated together; packet layouts remain unchanged.
static const EMNET_MSG NET_MSG_RANLIFE_FIELD_READY =
	EMNET_MSG(NET_MSG_BASE + 3997);
static const EMNET_MSG NET_MSG_RANLIFE_FIELD_OFFLINE =
	EMNET_MSG(NET_MSG_BASE + 3996);
static const EMNET_MSG NET_MSG_RANLIFE_FIELD_READY_REQUEST =
	EMNET_MSG(NET_MSG_BASE + 3989);
static const EMNET_MSG NET_MSG_RANLIFE_AGENT_ADMIN_LOCAL =
	EMNET_MSG(NET_MSG_BASE + 3998);
static const EMNET_MSG NET_MSG_RANLIFE_FIELD_STATE =
	EMNET_MSG(NET_MSG_BASE + 3990);

#pragma pack(push,4)
struct SRANLIFE_FIELD_STATE
{
	NET_MSG_GENERIC nmg;
	DWORD dwVersion,dwUserNum,dwCharNum,dwGeneration,dwFieldServerID,dwChannel;
	DWORD dwFieldSlot,dwDesiredMapID,dwMapID,dwLevel,dwFlags,dwRevisionLow,dwRevisionHigh;
	enum { VERSION=1, SUPPLY_VISIT=1, POTION_VISIT=2 };
	SRANLIFE_FIELD_STATE():dwVersion(VERSION),dwUserNum(0),dwCharNum(0),dwGeneration(0),
		dwFieldServerID(0),dwChannel(0),dwFieldSlot(0),dwDesiredMapID(0),dwMapID(0),
		dwLevel(0),dwFlags(0),dwRevisionLow(0),dwRevisionHigh(0)
	{nmg.dwSize=sizeof(*this);nmg.nType=NET_MSG_RANLIFE_FIELD_STATE;}
};
typedef char RanLifeFieldStateFixedSize[sizeof(SRANLIFE_FIELD_STATE)==sizeof(NET_MSG_GENERIC)+13*sizeof(DWORD)?1:-1];
#pragma pack(pop)

enum ERANLIFE_AGENT_ADMIN_ACTION
{
	RANLIFE_AGENT_ADMIN_ONLINE = 1,
	RANLIFE_AGENT_ADMIN_OFFLINE,
	RANLIFE_AGENT_ADMIN_STATUS
};

struct SRANLIFE_AGENT_ADMIN_LOCAL
{
	NET_MSG_GENERIC nmg;
	DWORD dwAction;
	DWORD dwCount;

	SRANLIFE_AGENT_ADMIN_LOCAL( DWORD dwAdminAction = 0, DWORD dwPopulation = 0 )
		: dwAction(dwAdminAction), dwCount(dwPopulation)
	{
		nmg.dwSize = sizeof(SRANLIFE_AGENT_ADMIN_LOCAL);
		nmg.nType = NET_MSG_RANLIFE_AGENT_ADMIN_LOCAL;
	}
};

struct SRANLIFE_FIELD_READY
{
	NET_MSG_GENERIC nmg;
	DWORD dwUserNum;
	DWORD dwCharNum;
	DWORD dwFieldServerID;
	DWORD dwFieldAgentSlot;
	DWORD dwGeneration;

	SRANLIFE_FIELD_READY( DWORD dwUser = 0, DWORD dwChar = 0,
		DWORD dwFieldServer = 0, DWORD dwFieldSlot = 0,
		DWORD dwSessionGeneration = 0 )
		: dwUserNum(dwUser), dwCharNum(dwChar),
		  dwFieldServerID(dwFieldServer), dwFieldAgentSlot(dwFieldSlot),
		  dwGeneration(dwSessionGeneration)
	{
		nmg.dwSize = sizeof(SRANLIFE_FIELD_READY);
		nmg.nType = NET_MSG_RANLIFE_FIELD_READY;
	}
};

struct SRANLIFE_FIELD_READY_REQUEST
{
	NET_MSG_GENERIC nmg;
	DWORD dwUserNum;
	DWORD dwCharNum;
	DWORD dwGeneration;

	SRANLIFE_FIELD_READY_REQUEST( DWORD dwUser = 0, DWORD dwChar = 0,
		DWORD dwSessionGeneration = 0 )
		: dwUserNum(dwUser), dwCharNum(dwChar),
		  dwGeneration(dwSessionGeneration)
	{
		nmg.dwSize = sizeof(SRANLIFE_FIELD_READY_REQUEST);
		nmg.nType = NET_MSG_RANLIFE_FIELD_READY_REQUEST;
	}
};

struct SRANLIFE_FIELD_OFFLINE
{
	NET_MSG_GENERIC nmg;
	DWORD dwUserNum;
	DWORD dwCharNum;

	SRANLIFE_FIELD_OFFLINE( DWORD dwUser = 0, DWORD dwChar = 0 )
		: dwUserNum(dwUser), dwCharNum(dwChar)
	{
		nmg.dwSize = sizeof(SRANLIFE_FIELD_OFFLINE);
		nmg.nType = NET_MSG_RANLIFE_FIELD_OFFLINE;
	}
};

#endif // S_CRANLIFEVIRTUALMSG_H_
