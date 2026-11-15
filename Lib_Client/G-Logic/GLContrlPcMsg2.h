#pragma once

#include "GLContrlBaseMsg.h"
#include "GLContrlPcMsgEnum.h"


namespace GLMSG
{
	#pragma pack(1)

	/*pk info, Juver, 2017/11/17 */
	struct SNETPC_UPDATE_PK_SCORE
	{
		NET_MSG_GENERIC		nmg;
		DWORD				dwVal;
		short				uPkCombo;
		char				szName[CHAR_SZNAME];
		
		SNETPC_UPDATE_PK_SCORE ()
			: dwVal(0),
			 uPkCombo(0)
		{
			memset (szName, 0, sizeof(char) * CHAR_SZNAME);

			nmg.dwSize = sizeof(*this);
			nmg.nType = NET_MSG_GCTRL_UPDATE_PK_SCORE;
			GASSERT(nmg.dwSize<=NET_DATA_BUFSIZE);
		}
	};

	/*pk info, Juver, 2017/11/17 */
	struct SNETPC_UPDATE_PK_DEATH
	{
		NET_MSG_GENERIC		nmg;
		DWORD				dwVal;
		char				szName[CHAR_SZNAME];

		SNETPC_UPDATE_PK_DEATH ()
			: dwVal(0)
		{
			memset (szName, 0, sizeof(char) * CHAR_SZNAME);

			nmg.dwSize = sizeof(*this);
			nmg.nType = NET_MSG_GCTRL_UPDATE_PK_DEATH;
			GASSERT(nmg.dwSize<=NET_DATA_BUFSIZE);
		}
	};


	/* 7-3-23, pk resurrection - ufdev*/
	struct SNETPC_UPDATE_PK_RESU
	{
		NET_MSG_GENERIC		nmg;
		DWORD				dwVal;
		short				uPkCombo;
		char				szName[CHAR_SZNAME];

		SNETPC_UPDATE_PK_RESU ()
			: dwVal(0),
			uPkCombo(0)
		{
			memset (szName, 0, sizeof(char) * CHAR_SZNAME);

			nmg.dwSize = sizeof(*this);
			nmg.nType = NET_MSG_GCTRL_UPDATE_PK_RESU;
			GASSERT(nmg.dwSize<=NET_DATA_BUFSIZE);
		}
	};
	struct SNETPC_UPDATE_MMR
	{
		NET_MSG_GENERIC		nmg;
		DWORD				dwVal;
		char				szName[CHAR_SZNAME];

		SNETPC_UPDATE_MMR ()
			: dwVal(0)
		{
			memset (szName, 0, sizeof(char) * CHAR_SZNAME);

			nmg.dwSize = sizeof(*this);
			nmg.nType = NET_MSG_GCTRL_UPDATE_MMR;
			GASSERT(nmg.dwSize<=NET_DATA_BUFSIZE);
		}
	};

	/*change scale card, Juver, 2018/01/04 */
	struct SNETPC_INVEN_SCALE_CHANGE
	{
		NET_MSG_GENERIC		nmg;
		float				fScale;

		SNETPC_INVEN_SCALE_CHANGE () 
			: fScale(1.0f)
		{
			nmg.dwSize = sizeof(*this);
			nmg.nType = NET_MSG_GCTRL_INVEN_SCALE_CHANGE;
		}
	};

	/*change scale card, Juver, 2018/01/04 */
	struct SNETPC_INVEN_SCALE_CHANGE_FB
	{
		NET_MSG_GENERIC		nmg;

		EMFB_CHANGE_SCALE	emFB;
		float				fScale;

		SNETPC_INVEN_SCALE_CHANGE_FB ()
			: emFB(EMFB_CHANGE_SCALE_FAIL)
			, fScale(1.0f)
		{
			nmg.dwSize = sizeof(*this);
			nmg.nType = NET_MSG_GCTRL_INVEN_SCALE_CHANGE_FB;
		}
	};

	/*change scale card, Juver, 2018/01/04 */
	struct SNETPC_INVENSCALE_CHANGE_BRD : public SNETPC_BROAD
	{
		float		fScale;

		SNETPC_INVENSCALE_CHANGE_BRD ()
			: fScale(1.0f)
		{
			nmg.dwSize = sizeof(*this);
			nmg.nType = NET_MSG_GCTRL_INVEN_SCALE_CHANGE_BRD;
		}
	};

	/*item color, Juver, 2018/01/10 */
	struct SNETPC_INVEN_ITEMCOLOR_CHANGE
	{
		NET_MSG_GENERIC			nmg;

		EMSLOT	emSlot;
		WORD	wColor1;
		WORD	wColor2;

		SNETPC_INVEN_ITEMCOLOR_CHANGE () 
			: emSlot(SLOT_TSIZE)
			, wColor1(0)
			, wColor2(0)
		{
			nmg.dwSize = (DWORD) sizeof(*this);
			nmg.nType = NET_MSG_GCTRL_INVEN_ITEMCOLOR_CHANGE;
		}
	};

	/*item color, Juver, 2018/01/10 */
	struct SNETPC_INVEN_ITEMCOLOR_CHANGE_FB
	{
		NET_MSG_GENERIC			nmg;
		EMFB_ITEM_COLOR_CHANGE	emFB;
		EMSLOT	emSlot;
		WORD	wColor1;
		WORD	wColor2;

		SNETPC_INVEN_ITEMCOLOR_CHANGE_FB ()
			: emFB(EMFB_ITEM_COLOR_CHANGE_FAILED)
			, emSlot(SLOT_TSIZE)
			, wColor1(0)
			, wColor2(0)
		{
			nmg.dwSize = sizeof(*this);
			nmg.nType = NET_MSG_GCTRL_INVEN_ITEMCOLOR_CHANGE_FB;
		}
	};

	/*item color, Juver, 2018/01/10 */
	struct SNETPC_INVEN_ITEMCOLOR_CHANGE_BRD : public SNETPC_BROAD
	{
		EMSLOT	emSlot;
		WORD	wColor1;
		WORD	wColor2;

		SNETPC_INVEN_ITEMCOLOR_CHANGE_BRD ()
			: emSlot(SLOT_TSIZE)
			, wColor1(0)
			, wColor2(0)
		{
			nmg.dwSize = sizeof(*this);
			nmg.nType = NET_MSG_GCTRL_INVEN_ITEMCOLOR_CHANGE_BRD;
		}
	};

	/*item wrapper, Juver, 2018/01/12 */
	struct SNETPC_INVEN_WRAP
	{
		NET_MSG_GENERIC	nmg;
		WORD			wPosX;
		WORD			wPosY;

		SNETPC_INVEN_WRAP () 
			: wPosX(0)
			, wPosY(0)
		{
			nmg.dwSize = (DWORD) sizeof(*this);
			nmg.nType = NET_MSG_GCTRL_INVEN_WRAP;
		}
	};

	/*item wrapper, Juver, 2018/01/12 */
	struct SNETPC_INVEN_WRAP_FB
	{
		NET_MSG_GENERIC		nmg;
		EMFB_ITEM_WRAP		emFB;
		
		SNETPC_INVEN_WRAP_FB ()
			: emFB(EMFB_ITEM_WRAP_FAILED)
		{
			nmg.dwSize = sizeof(*this);
			nmg.nType = NET_MSG_GCTRL_INVEN_WRAP_FB;
		}
	};

	/*item wrapper, Juver, 2018/01/12 */
	struct SNETPC_INVEN_UNWRAP
	{
		NET_MSG_GENERIC	nmg;
		WORD			wPosX;
		WORD			wPosY;

		SNETPC_INVEN_UNWRAP () 
			: wPosX(0)
			, wPosY(0)
		{
			nmg.dwSize = (DWORD) sizeof(*this);
			nmg.nType = NET_MSG_GCTRL_INVEN_UNWRAP;
		}
	};

	/*item wrapper, Juver, 2018/01/12 */
	struct SNETPC_INVEN_UNWRAP_FB
	{
		NET_MSG_GENERIC		nmg;
		EMFB_ITEM_UNWRAP	emFB;

		SNETPC_INVEN_UNWRAP_FB ()
			: emFB(EMFB_ITEM_UNWRAP_FAILED)
		{
			nmg.dwSize = sizeof(*this);
			nmg.nType = NET_MSG_GCTRL_INVEN_UNWRAP_FB;
		}
	};

	/*change school card, Juver, 2018/01/12 */
	struct SNETPC_INVEN_CHANGE_SCHOOL
	{
		NET_MSG_GENERIC	nmg;
		WORD			wSchool;

		SNETPC_INVEN_CHANGE_SCHOOL () 
			: wSchool(0)
		{
			nmg.dwSize = (DWORD) sizeof(*this);
			nmg.nType = NET_MSG_GCTRL_INVEN_CHANGE_SCHOOL;
		}
	};

	/*change school card, Juver, 2018/01/12 */
	struct SNETPC_INVEN_CHANGE_SCHOOL_FB
	{
		NET_MSG_GENERIC		nmg;
		EMFB_CHANGE_SCHOOL	emFB;

		SNETPC_INVEN_CHANGE_SCHOOL_FB ()
			: emFB(EMFB_CHANGE_SCHOOL_FAILED)
		{
			nmg.dwSize = sizeof(*this);
			nmg.nType = NET_MSG_GCTRL_INVEN_CHANGE_SCHOOL_FB;
		}
	};

	/* 5-15-23 Change Color Name Card - ufdev */
	struct SNETPC_INVEN_CHANGE_COLOR_NAME
	{
		NET_MSG_GENERIC	nmg;

		WORD			wColorName;

		SNETPC_INVEN_CHANGE_COLOR_NAME () 
			: wColorName(0)
		{
			nmg.dwSize = (DWORD) sizeof(*this);
			nmg.nType = NET_MSG_GCTRL_INVEN_CHANGE_COLOR_NAME;
		}
	};

	/* 5-15-23 Change Color Name Card - ufdev */
	struct SNETPC_INVEN_CHANGE_COLOR_NAME_FB
	{
		NET_MSG_GENERIC		nmg;
		EMFB_CHANGE_COLOR_NAME	emFB;

		/* 6-29-23 Color Name Card Expiration - ufdev */
		__time64_t				tLMT;
		__time64_t				tSPAN;

		SNETPC_INVEN_CHANGE_COLOR_NAME_FB ()
			: emFB(EMFB_CHANGE_COLOR_NAME_FAILED)
			/* 6-29-23 Color Name Card Expiration - ufdev */
			, tLMT(0)
			, tSPAN(0)
		{
			nmg.dwSize = sizeof(*this);
			nmg.nType = NET_MSG_GCTRL_INVEN_CHANGE_COLOR_NAME_FB;
		}
	};

	/* 8-5-23 Change Feed Style - ufdev */
	struct SNETPC_INVEN_CHANGE_FEED_STYLE
	{
		NET_MSG_GENERIC	nmg;

		WORD			wFeedStyle;

		SNETPC_INVEN_CHANGE_FEED_STYLE () 
			: wFeedStyle(0)
		{
			nmg.dwSize = (DWORD) sizeof(*this);
			nmg.nType = NET_MSG_GCTRL_INVEN_CHANGE_FEED_STYLE;
		}
	};

	/* 8-5-23 Change Feed Style - ufdev */
	struct SNETPC_INVEN_CHANGE_FEED_STYLE_FB
	{
		NET_MSG_GENERIC		nmg;
		EMFB_CHANGE_FEED_STYLE	emFB;

		__time64_t				tLMT;
		__time64_t				tSPAN;

		SNETPC_INVEN_CHANGE_FEED_STYLE_FB ()
			: emFB(EMFB_CHANGE_FEED_STYLE_FAILED)
			, tLMT(0)
			, tSPAN(0)
		{
			nmg.dwSize = sizeof(*this);
			nmg.nType = NET_MSG_GCTRL_INVEN_CHANGE_FEED_STYLE_FB;
		}
	};

	/*equipment lock, Juver, 2018/01/13 */
	struct SNETPC_INVEN_EQUIPMENT_LOCK_ENABLE
	{
		NET_MSG_GENERIC		nmg;
		char				szPin1[CHAR_EQUIPMENT_LOCK_PASS_SIZE+1];
		char				szPin2[CHAR_EQUIPMENT_LOCK_PASS_SIZE+1];

		SNETPC_INVEN_EQUIPMENT_LOCK_ENABLE ()
		{
			memset (szPin1, 0, sizeof(char) * CHAR_EQUIPMENT_LOCK_PASS_SIZE+1);
			memset (szPin2, 0, sizeof(char) * CHAR_EQUIPMENT_LOCK_PASS_SIZE+1);

			nmg.dwSize = sizeof(*this);
			nmg.nType = NET_MSG_GCTRL_INVEN_EQUIPMENT_LOCK_ENABLE;
			GASSERT(nmg.dwSize<=NET_DATA_BUFSIZE);
		}
	};

	/*equipment lock, Juver, 2018/01/14 */
	struct SNETPC_INVEN_EQUIPMENT_LOCK_ENABLE_FB
	{
		NET_MSG_GENERIC		nmg;
		EMFB_EQUIPMENT_LOCK_ENABLE emFB;
		BOOL		bEquipmentLockEnable;

		SNETPC_INVEN_EQUIPMENT_LOCK_ENABLE_FB ()
			: emFB(EMFB_EQUIPMENT_LOCK_ENABLE_FAILED)
			, bEquipmentLockEnable(FALSE)
		{
			nmg.dwSize = sizeof(*this);
			nmg.nType = NET_MSG_GCTRL_INVEN_EQUIPMENT_LOCK_ENABLE_FB;
			GASSERT(nmg.dwSize<=NET_DATA_BUFSIZE);
		}
	};

	/*equipment lock, Juver, 2018/01/14 */
	struct SNETPC_INVEN_EQUIPMENT_LOCK_ENABLE_FROM_DB
	{
		NET_MSG_GENERIC				nmg;
		EMFB_EQUIPMENT_LOCK_ENABLE	emFB;
		char						szName[CHAR_SZNAME+1];
		char						szPin[CHAR_EQUIPMENT_LOCK_PASS_SIZE+1];
		
		enum { EMMSG_SIZE = sizeof(NET_MSG_GENERIC)+sizeof(DWORD)+CHAR_SZNAME+1+CHAR_EQUIPMENT_LOCK_PASS_SIZE+1};
		char				m_cBUFFER[NET_DATA_BUFSIZE-EMMSG_SIZE];

		SNETPC_INVEN_EQUIPMENT_LOCK_ENABLE_FROM_DB () :
			emFB(EMFB_EQUIPMENT_LOCK_ENABLE_FAILED)
		{
			nmg.dwSize = sizeof(*this);
			memset ( szName, 0, sizeof(char)*CHAR_SZNAME+1 );
			memset ( szPin, 0, sizeof(char)*CHAR_EQUIPMENT_LOCK_PASS_SIZE+1 );
			nmg.nType = NET_MSG_GCTRL_INVEN_EQUIPMENT_LOCK_ENABLE_FROM_DB;
		}
	};

	/*equipment lock, Juver, 2018/01/16 */
	struct SNETPC_INVEN_EQUIPMENT_LOCK_INPUT
	{
		NET_MSG_GENERIC		nmg;
		char				szPin[CHAR_EQUIPMENT_LOCK_PASS_SIZE+1];

		SNETPC_INVEN_EQUIPMENT_LOCK_INPUT ()
		{
			memset (szPin, 0, sizeof(char) * CHAR_EQUIPMENT_LOCK_PASS_SIZE+1);

			nmg.dwSize = sizeof(*this);
			nmg.nType = NET_MSG_GCTRL_INVEN_EQUIPMENT_LOCK_INPUT;
			GASSERT(nmg.dwSize<=NET_DATA_BUFSIZE);
		}
	};

	/*equipment lock, Juver, 2018/01/16 */
	struct SNETPC_INVEN_EQUIPMENT_LOCK_INPUT_FB
	{
		NET_MSG_GENERIC				nmg;
		EMFB_EQUIPMENT_LOCK_INPUT	emFB;
		BOOL						bEquipmentLockStatus;

		SNETPC_INVEN_EQUIPMENT_LOCK_INPUT_FB ()
			: emFB(EMFB_EQUIPMENT_LOCK_INPUT_FAILED)
			, bEquipmentLockStatus(FALSE)
		{
			nmg.dwSize = sizeof(*this);
			nmg.nType = NET_MSG_GCTRL_INVEN_EQUIPMENT_LOCK_INPUT_FB;
			GASSERT(nmg.dwSize<=NET_DATA_BUFSIZE);
		}
	};
	
	/*equipment lock, Juver, 2018/01/16 */
	struct SNETPC_INVEN_EQUIPMENT_LOCK_INPUT_FROM_DB
	{
		NET_MSG_GENERIC				nmg;
		EMFB_EQUIPMENT_LOCK_INPUT	emFB;
		char						szName[CHAR_SZNAME+1];
		char						szPin[CHAR_EQUIPMENT_LOCK_PASS_SIZE+1];

		enum { EMMSG_SIZE = sizeof(NET_MSG_GENERIC)+sizeof(DWORD)+CHAR_SZNAME+1+CHAR_EQUIPMENT_LOCK_PASS_SIZE+1};
		char				m_cBUFFER[NET_DATA_BUFSIZE-EMMSG_SIZE];

		SNETPC_INVEN_EQUIPMENT_LOCK_INPUT_FROM_DB () :
			emFB(EMFB_EQUIPMENT_LOCK_INPUT_FAILED)
		{
			nmg.dwSize = sizeof(*this);
			memset ( szName, 0, sizeof(char)*CHAR_SZNAME+1 );
			memset ( szPin, 0, sizeof(char)*CHAR_EQUIPMENT_LOCK_PASS_SIZE+1 );
			nmg.nType = NET_MSG_GCTRL_INVEN_EQUIPMENT_LOCK_INPUT_FROM_DB;
		}
	};

	/*equipment lock, Juver, 2018/01/16 */
	struct SNETPC_INVEN_EQUIPMENT_LOCK_RECOVER
	{
		NET_MSG_GENERIC		nmg;
		SNETPC_INVEN_EQUIPMENT_LOCK_RECOVER ()
		{
			nmg.dwSize = sizeof(*this);
			nmg.nType = NET_MSG_GCTRL_INVEN_EQUIPMENT_LOCK_RECOVER;
			GASSERT(nmg.dwSize<=NET_DATA_BUFSIZE);
		}
	};

	/*equipment lock, Juver, 2018/01/16 */
	struct SNETPC_INVEN_EQUIPMENT_LOCK_RECOVER_FB
	{
		NET_MSG_GENERIC				nmg;
		EMFB_EQUIPMENT_LOCK_RECOVER	emFB;
		char						szName[CHAR_SZNAME+1];
		char						szPin[CHAR_EQUIPMENT_LOCK_PASS_SIZE+1];

		SNETPC_INVEN_EQUIPMENT_LOCK_RECOVER_FB ()
			: emFB(EMFB_EQUIPMENT_LOCK_RECOVER_FAILED)
		{
			memset ( szName, 0, sizeof(char)*CHAR_SZNAME+1 );
			memset ( szPin, 0, sizeof(char)*CHAR_EQUIPMENT_LOCK_PASS_SIZE+1 );

			nmg.dwSize = sizeof(*this);
			nmg.nType = NET_MSG_GCTRL_INVEN_EQUIPMENT_LOCK_RECOVER_FB;
			GASSERT(nmg.dwSize<=NET_DATA_BUFSIZE);
		}
	};

	/*equipment lock, Juver, 2018/01/16 */
	struct SNETPC_INVEN_EQUIPMENT_LOCK_RECOVER_FROM_DB
	{
		NET_MSG_GENERIC				nmg;
		EMFB_EQUIPMENT_LOCK_RECOVER	emFB;
		char						szName[CHAR_SZNAME+1];
		char						szPin[CHAR_EQUIPMENT_LOCK_PASS_SIZE+1];

		enum { EMMSG_SIZE = sizeof(NET_MSG_GENERIC)+sizeof(DWORD)+CHAR_SZNAME+1+CHAR_EQUIPMENT_LOCK_PASS_SIZE+1};
		char				m_cBUFFER[NET_DATA_BUFSIZE-EMMSG_SIZE];

		SNETPC_INVEN_EQUIPMENT_LOCK_RECOVER_FROM_DB () :
			emFB(EMFB_EQUIPMENT_LOCK_RECOVER_FAILED)
		{
			memset ( szName, 0, sizeof(char)*CHAR_SZNAME+1 );
			memset ( szPin, 0, sizeof(char)*CHAR_EQUIPMENT_LOCK_PASS_SIZE+1 );
			nmg.dwSize = sizeof(*this);
			nmg.nType = NET_MSG_GCTRL_INVEN_EQUIPMENT_LOCK_RECOVER_FROM_DB;
		}
	};

	/*equipment lock, Juver, 2018/01/17 */
	struct SNETPC_INVEN_EQUIPMENT_LOCK_RECOVER_CHANGE
	{
		NET_MSG_GENERIC		nmg;
		char				szPin1[CHAR_EQUIPMENT_LOCK_PASS_SIZE+1];
		char				szPin2[CHAR_EQUIPMENT_LOCK_PASS_SIZE+1];

		SNETPC_INVEN_EQUIPMENT_LOCK_RECOVER_CHANGE ()
		{
			memset (szPin1, 0, sizeof(char) * CHAR_EQUIPMENT_LOCK_PASS_SIZE+1);
			memset (szPin2, 0, sizeof(char) * CHAR_EQUIPMENT_LOCK_PASS_SIZE+1);

			nmg.dwSize = sizeof(*this);
			nmg.nType = NET_MSG_GCTRL_INVEN_EQUIPMENT_LOCK_RECOVER_CHANGE;
			GASSERT(nmg.dwSize<=NET_DATA_BUFSIZE);
		}
	};

	/*equipment lock, Juver, 2018/01/17 */
	struct SNETPC_INVEN_EQUIPMENT_LOCK_RECOVER_CHANGE_FB
	{
		NET_MSG_GENERIC						nmg;
		EMFB_EQUIPMENT_LOCK_RECOVER_CHANGE	emFB;

		SNETPC_INVEN_EQUIPMENT_LOCK_RECOVER_CHANGE_FB ()
			: emFB(EMFB_EQUIPMENT_LOCK_RECOVER_CHANGE_FAILED)
		{
			nmg.dwSize = sizeof(*this);
			nmg.nType = NET_MSG_GCTRL_INVEN_EQUIPMENT_LOCK_RECOVER_CHANGE_FB;
			GASSERT(nmg.dwSize<=NET_DATA_BUFSIZE);
		}
	};

	/*equipment lock, Juver, 2018/01/18 */
	struct SNETPC_INVEN_EQUIPMENT_LOCK_RECOVER_CHANGE_FROM_DB
	{
		NET_MSG_GENERIC						nmg;
		EMFB_EQUIPMENT_LOCK_RECOVER_CHANGE	emFB;
		char								szName[CHAR_SZNAME+1];
		char								szPin[CHAR_EQUIPMENT_LOCK_PASS_SIZE+1];

		enum { EMMSG_SIZE = sizeof(NET_MSG_GENERIC)+sizeof(DWORD)+CHAR_SZNAME+1+CHAR_EQUIPMENT_LOCK_PASS_SIZE+1};
		char				m_cBUFFER[NET_DATA_BUFSIZE-EMMSG_SIZE];

		SNETPC_INVEN_EQUIPMENT_LOCK_RECOVER_CHANGE_FROM_DB () :
			emFB(EMFB_EQUIPMENT_LOCK_RECOVER_CHANGE_FAILED)
		{
			memset ( szName, 0, sizeof(char)*CHAR_SZNAME+1 );
			memset ( szPin, 0, sizeof(char)*CHAR_EQUIPMENT_LOCK_PASS_SIZE+1 );
			nmg.dwSize = sizeof(*this);
			nmg.nType = NET_MSG_GCTRL_INVEN_EQUIPMENT_LOCK_RECOVER_CHANGE_FROM_DB;
		}
	};

	/*equipment lock, Juver, 2018/01/18 */
	struct SNETPC_INVEN_EQUIPMENT_LOCK_RECOVER_DELETE
	{
		NET_MSG_GENERIC		nmg;

		SNETPC_INVEN_EQUIPMENT_LOCK_RECOVER_DELETE ()
		{
			nmg.dwSize = sizeof(*this);
			nmg.nType = NET_MSG_GCTRL_INVEN_EQUIPMENT_LOCK_RECOVER_DELETE;
			GASSERT(nmg.dwSize<=NET_DATA_BUFSIZE);
		}
	};

	/*equipment lock, Juver, 2018/01/18 */
	struct SNETPC_INVEN_EQUIPMENT_LOCK_RECOVER_DELETE_FB
	{
		NET_MSG_GENERIC						nmg;
		EMFB_EQUIPMENT_LOCK_RECOVER_DELETE	emFB;
		BOOL		bEquipmentLockEnable;
		BOOL		bEquipmentLockStatus;
		
		SNETPC_INVEN_EQUIPMENT_LOCK_RECOVER_DELETE_FB ()
			: emFB(EMFB_EQUIPMENT_LOCK_RECOVER_DELETE_FAILED)
			, bEquipmentLockEnable(FALSE)
			, bEquipmentLockStatus(FALSE)
		{
			nmg.dwSize = sizeof(*this);
			nmg.nType = NET_MSG_GCTRL_INVEN_EQUIPMENT_LOCK_RECOVER_DELETE_FB;
			GASSERT(nmg.dwSize<=NET_DATA_BUFSIZE);
		}
	};

	/*equipment lock, Juver, 2018/01/18 */
	struct SNETPC_INVEN_EQUIPMENT_LOCK_RECOVER_DELETE_FROM_DB
	{
		NET_MSG_GENERIC						nmg;
		EMFB_EQUIPMENT_LOCK_RECOVER_DELETE	emFB;
		char								szName[CHAR_SZNAME+1];

		enum { EMMSG_SIZE = sizeof(NET_MSG_GENERIC)+sizeof(DWORD)+CHAR_SZNAME+1};
		char				m_cBUFFER[NET_DATA_BUFSIZE-EMMSG_SIZE];

		SNETPC_INVEN_EQUIPMENT_LOCK_RECOVER_DELETE_FROM_DB () :
			emFB(EMFB_EQUIPMENT_LOCK_RECOVER_DELETE_FAILED)
		{
			memset ( szName, 0, sizeof(char)*CHAR_SZNAME+1 );
			nmg.dwSize = sizeof(*this);
			nmg.nType = NET_MSG_GCTRL_INVEN_EQUIPMENT_LOCK_RECOVER_DELETE_FROM_DB;
		}
	};


	/*item transfer card, Juver, 2018/01/18 */
	struct SNETPC_INVEN_TRANSFER_STATS
	{
		NET_MSG_GENERIC		nmg;
		SINVEN_POS			sInvenPosOLD;
		SINVEN_POS			sInvenPosNEW;

		SNETPC_INVEN_TRANSFER_STATS ()
		{
			nmg.dwSize = sizeof(*this);
			nmg.nType = NET_MSG_GCTRL_INVEN_ITEM_TRANSFER;
			GASSERT(nmg.dwSize<=NET_DATA_BUFSIZE);
		}
	};

	/*equipment lock, Juver, 2018/01/17 */
	struct SNETPC_INVEN_TRANSFER_STATS_FB
	{
		NET_MSG_GENERIC		nmg;
		EMFB_ITEM_TRANSFER	emFB;

		SNETPC_INVEN_TRANSFER_STATS_FB ()
			: emFB(EMFB_ITEM_TRANSFER_FAILED)
		{
			nmg.dwSize = sizeof(*this);
			nmg.nType = NET_MSG_GCTRL_INVEN_ITEM_TRANSFER_FB;
			GASSERT(nmg.dwSize<=NET_DATA_BUFSIZE);
		}
	};

	/* 8-7-23 MMR System - ufdev */
	struct SNETPC_CHARACTER_MMR_BADGE
	{
		NET_MSG_GENERIC		nmg;
		BOOL				bMMRBadge;

		SNETPC_CHARACTER_MMR_BADGE () 
			: bMMRBadge(FALSE)
		{
			nmg.dwSize = sizeof(*this);
			nmg.nType = NET_MSG_GCTRL_CHARACTER_MMR_BADGE;
			GASSERT(nmg.dwSize<=NET_DATA_BUFSIZE);
		}
	};

	struct SNETPC_CHARACTER_MMR_BADGE_FB
	{
		NET_MSG_GENERIC			nmg;
		BOOL					bMMRBadge;

		SNETPC_CHARACTER_MMR_BADGE_FB()
			: bMMRBadge(FALSE)
		{
			nmg.dwSize = sizeof(*this);
			nmg.nType = NET_MSG_GCTRL_CHARACTER_MMR_BADGE_FB;
			GASSERT( nmg.dwSize <= NET_DATA_BUFSIZE );
		}
	};

	struct SNETPC_CHARACTER_MMR_BADGE_BRD : public SNETPC_BROAD
	{
		BOOL				bMMRBadge;

		SNETPC_CHARACTER_MMR_BADGE_BRD ()
			: bMMRBadge(FALSE)
		{
			nmg.dwSize = sizeof(*this);
			nmg.nType = NET_MSG_GCTRL_CHARACTER_MMR_BADGE_BRD;
			GASSERT(nmg.dwSize<=NET_DATA_BUFSIZE);
		}
	};

	/*dmk14 topup generator*/
	struct SNETPC_GEN_TOPUP_PIN
	{
		NET_MSG_GENERIC		nmg;
		
		DWORD				dwEpValue;
		DWORD				dwCpValue;
		DWORD				dwPrice;

		SNETPC_GEN_TOPUP_PIN () 
			: dwEpValue(0)
			, dwCpValue(0)
			, dwPrice(0)
		{
			nmg.dwSize = sizeof(SNETPC_GEN_TOPUP_PIN);
			nmg.nType = NET_MSG_GCTRL_GEN_TOPUP_PIN;
			GASSERT(nmg.dwSize<=NET_DATA_BUFSIZE);
		}
	};

	struct SNETPC_GEN_TOPUP_PIN_FB
	{
		NET_MSG_GENERIC nmg;
		WORD			wValue;
		char			szPin[TOPUP_PIN_LENGTH+1];
		char			szCode[TOPUP_CODE_LENGTH+1];

		SNETPC_GEN_TOPUP_PIN_FB()
			: wValue(0)
		{
			nmg.dwSize  = sizeof(SNETPC_GEN_TOPUP_PIN_FB);
			nmg.nType  = NET_MSG_GCTRL_GEN_TOPUP_PIN_FB;
			memset( szPin,0,sizeof(char) * (TOPUP_PIN_LENGTH+1) );
			memset( szCode,0,sizeof(char) * (TOPUP_CODE_LENGTH+1) );
		}
	};

	struct SNETPC_VIEW_TOPUP
	{
		NET_MSG_GENERIC nmg;
		char			szCode[TOPUP_CODE_LENGTH+1];

		SNETPC_VIEW_TOPUP()
		{
			nmg.dwSize  = sizeof(SNETPC_VIEW_TOPUP);
			nmg.nType  = NET_MSG_GCTRL_VIEW_TOPUP;
			memset( szCode,0,sizeof(char) * (TOPUP_CODE_LENGTH+1) );
		}
	};

	struct SNETPC_VIEW_TOPUP_FB
	{
		NET_MSG_GENERIC nmg;
		WORD			wValue;
		WORD			wStatus;
		char			szCode[TOPUP_CODE_LENGTH+1];
		char			szUser[USR_ID_LENGTH+1];

		SNETPC_VIEW_TOPUP_FB()
			: wValue(0)
			, wStatus(0)
		{
			nmg.dwSize  = sizeof(SNETPC_VIEW_TOPUP_FB);
			nmg.nType  = NET_MSG_GCTRL_VIEW_TOPUP_FB;
			memset( szCode,0,sizeof(char) * (TOPUP_CODE_LENGTH+1) );
			memset( szUser,0,sizeof(char) * (USR_ID_LENGTH+1) );
		}
	};

	/*9-7-23, total gold - ufdev */
	struct SNETPC_VIEW_TOTALGOLD
	{
		NET_MSG_GENERIC nmg;
		WORD			wType;

		SNETPC_VIEW_TOTALGOLD()
		{
			nmg.dwSize  = sizeof(SNETPC_VIEW_TOTALGOLD);
			nmg.nType  = NET_MSG_GCTRL_VIEW_TOTALGOLD;
		}
	};

	struct SNETPC_VIEW_TOTALGOLD_FB
	{
		NET_MSG_GENERIC nmg;
		LONGLONG		lnTotalGold;
		BOOL			bLocker;

		SNETPC_VIEW_TOTALGOLD_FB()
			: lnTotalGold(0)
			, bLocker(FALSE)
		{
			nmg.dwSize  = sizeof(SNETPC_VIEW_TOTALGOLD_FB);
			nmg.nType  = NET_MSG_GCTRL_VIEW_TOTALGOLD_FB;
		}
	};

	/*dmk14 remove active buff selection*/
	struct SNETPC_REQ_DISABLESKILLEFF
	{
		NET_MSG_GENERIC		nmg;
		DWORD				dwSKILL;

		SNETPC_REQ_DISABLESKILLEFF () :
			dwSKILL(0)
		{
			nmg.dwSize = sizeof(*this);
			nmg.nType = NET_MSG_GCTRL_REQ_DISABLESKILLEFF;
		}
	};

	struct SNETPC_REQ_DISABLESKILLEFF_FB
	{
		NET_MSG_GENERIC		nmg;
		DWORD				dwSKILL;

		SNETPC_REQ_DISABLESKILLEFF_FB () :
			dwSKILL(0)
		{
			nmg.dwSize = sizeof(*this);
			nmg.nType = NET_MSG_GCTRL_REQ_DISABLESKILLEFF_FB;
		}
	};

	struct SNETPC_REQ_DISABLESKILLEFF_BRD : public SNETPC_BROAD
	{
		DWORD dwSKILL;

		SNETPC_REQ_DISABLESKILLEFF_BRD ():
			dwSKILL(0)
		{
			nmg.dwSize = sizeof(*this);
			nmg.nType = NET_MSG_GCTRL_REQ_DISABLESKILLEFF_BRD;
		}
	};

	struct SNETPC_REQ_DISABLEITEMFACT
	{
		NET_MSG_GENERIC		nmg;
		DWORD				dwSKILL;

		SNETPC_REQ_DISABLEITEMFACT () :
			dwSKILL(0)
		{
			nmg.dwSize = sizeof(*this);
			nmg.nType = NET_MSG_GCTRL_REQ_DISABLEITEMFACT;
		}
	};

	struct SNETPC_REQ_DISABLEITEMFACT_FB
	{
		NET_MSG_GENERIC		nmg;
		DWORD				dwSKILL;

		SNETPC_REQ_DISABLEITEMFACT_FB () :
			dwSKILL(0)
		{
			nmg.dwSize = sizeof(*this);
			nmg.nType = NET_MSG_GCTRL_REQ_DISABLEITEMFACT_FB;
		}
	};

	struct SNETPC_REQ_DISABLEITEMFACT_BRD : public SNETPC_BROAD
	{
		DWORD dwSKILL;

		SNETPC_REQ_DISABLEITEMFACT_BRD ():
			dwSKILL(0)
		{
			nmg.dwSize = sizeof(*this);
			nmg.nType = NET_MSG_GCTRL_REQ_DISABLEITEMFACT_BRD;
		}
	};

	// Revert to default structure packing
	#pragma pack()
};
