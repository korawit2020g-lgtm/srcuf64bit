/////////////////////////////////////////////////////////////////////////////
//	FileName	: GLAutoSystemMsg.h
//	Project		: Lib -- RanClient
//	Coder		: LG-7

#pragma once

#include "GLAutoSystem.h"
#include "../GLContrlBaseMsg.h"

enum EMTYPE
{
	AUTOSYSTEM_TYPE_NONE	= 0,
	AUTOSYSTEM_TYPE_POTION	= 1,
	AUTOSYSTEM_TYPE_FOLLOW	= 2,
	AUTOSYSTEM_TYPE_SKILL	= 3	/*ufdev new bot system2026*/
};

enum EMREQ
{
	EMREQ_NONE					= 0,
	EMREQ_POTION_DELAY			= 1,
	EMREQ_FOLLOW				= 2,
	EMREQ_FOLLOW_UPDATE			= 3,
	EMREQ_FOLLOW_START			= 4,
	EMREQ_FOLLOW_STOP			= 5,
	EMREQ_FOLLOW_STOP_NO_USER	= 6,
	EMREQ_BOT_STATUS_UPDATE		= 7,	/*ufdev new bot system2026*/
	EMREQ_BOT_TIME_QUERY			= 8,
	EMREQ_BOT_TIME_SYNC			= 9,
	EMREQ_BOT_TIME_CARD			= 10,
	EMREQ_BOT_PREMIUM_CARD		= 11,
	EMREQ_BOT_CARD_INVALID		= 12,
	EMREQ_BOT_CARD_DATABASE_ERROR	= 13,
	EMREQ_BOT_CARD_CONSUME_ERROR	= 14
};

namespace GLMSG
{
#pragma pack(1)

	struct SNETPC_REQ_AUTOSYSTEM
	{
		NET_MSG_GENERIC	nmg;
		EMTYPE			emTYPE;
		EMREQ			emREQ;

		BOOL			bPotionActive;
		int				nPotionTab;
		int				nHPSet;
		int				nMPSet;
		int				nSPSet;
		float			fAutoPotDelay;
		WORD			wPosX;
		WORD			wPosY;
	
		SAUTO_FOLLOW	sAutoFollow;
		BOOL			bPremiumBot;

		SNETPC_REQ_AUTOSYSTEM()
			: emTYPE(AUTOSYSTEM_TYPE_NONE)
			, emREQ(EMREQ_NONE)

			, bPotionActive(FALSE)
			, nPotionTab(-1)
			, nHPSet(-1)
			, nMPSet(-1)
			, nSPSet(-1)			
			, fAutoPotDelay(0.0f)
			, wPosX(USHRT_MAX)
			, wPosY(USHRT_MAX)
			, bPremiumBot(FALSE)
		{
			sAutoFollow.RESET();

			nmg.dwSize	= sizeof(*this);
			nmg.nType	= NET_MSG_GCTRL_REQ_AUTOSYSTEM;
			GASSERT(nmg.dwSize <= NET_DATA_BUFSIZE);
		}
	};

	/*ufdev new bot system2026 - broadcast (BOT) tag to nearby players */
	struct SNETPC_BOT_STATUS_BRD : public SNETPC_BROAD
	{
		BOOL			bUsingBot;

		SNETPC_BOT_STATUS_BRD()
			: bUsingBot(FALSE)
		{
			nmg.dwSize = sizeof(*this);
			nmg.nType = NET_MSG_GCTRL_BOT_STATUS_BRD;
			GASSERT(nmg.dwSize <= NET_DATA_BUFSIZE);
		}
	};

	struct SNETPC_REQ_AUTOSYSTEM_FB
	{
		NET_MSG_GENERIC	nmg;
		EMTYPE			emTYPE;
		EMREQ			emREQ;

		float			fAutoPotDelay;
		BOOL			bBotAllowed;
		DWORD			dwBotTimeRemaining;
		DWORD			dwPremiumBotTimeRemaining;
		BOOL			bPremiumBot;

		SAUTO_FOLLOW	sAutoFollow;

		SNETPC_REQ_AUTOSYSTEM_FB()
			: emTYPE(AUTOSYSTEM_TYPE_NONE)
			, emREQ(EMREQ_NONE)

			, fAutoPotDelay(0.0f)
			, bBotAllowed(FALSE)
			, dwBotTimeRemaining(0)
			, dwPremiumBotTimeRemaining(0)
			, bPremiumBot(FALSE)
		{
			sAutoFollow.RESET();

			nmg.dwSize = sizeof(*this);
			nmg.nType = NET_MSG_GCTRL_REQ_AUTOSYSTEM_FB;
			GASSERT(nmg.dwSize <= NET_DATA_BUFSIZE);
		}
	};

#pragma pack()
};
