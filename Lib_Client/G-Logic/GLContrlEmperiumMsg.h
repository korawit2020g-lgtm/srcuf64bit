#pragma once

#include "GLContrlBaseMsg.h"
#include "GLContrlEmperiumMsgEnum.h"
#include "GLPVPEmperiumData.h"

namespace GLMSG
{
#pragma pack(1)

	struct SNET_EMPERIUM_A2FC_STATE_REGISTER	
	{
		NET_MSG_GENERIC			nmg;
		float		fTime;

		SNET_EMPERIUM_A2FC_STATE_REGISTER () 
			: fTime(0.0f)
		{
			nmg.dwSize = sizeof(*this);
			nmg.nType = NET_MSG_GCTRL_EMPERIUM_A2FC_STATE_REGISTER;
			GASSERT(nmg.dwSize<=NET_DATA_BUFSIZE);
		}
	};

	struct SNET_EMPERIUM_A2FC_STATE_BATTLE
	{
		NET_MSG_GENERIC			nmg;
		float		fTime;
		WORD		wPlayerNum[EMPERIUM_SCHOOL_SIZE];

		SNET_EMPERIUM_A2FC_STATE_BATTLE () 
			: fTime(0.0f)
		{
			for( int i=0; i<EMPERIUM_SCHOOL_SIZE; ++i )
				wPlayerNum[i] = 0;

			nmg.dwSize = sizeof(*this);
			nmg.nType = NET_MSG_GCTRL_EMPERIUM_A2FC_STATE_BATTLE;
			GASSERT(nmg.dwSize<=NET_DATA_BUFSIZE);
		}
	};

	struct SNET_EMPERIUM_A2FC_STATE_REWARD
	{
		NET_MSG_GENERIC			nmg;
		float					fTime;
		DWORD					dwWinnerGuiID;
		DWORD					dwWinnerGuiIDMarkVer;
		char				strWinnerGuiIDName[EMPERIUM_CLUBNAME_STRING_SIZE];

		SNET_EMPERIUM_A2FC_STATE_REWARD () 
			: fTime(0.0f)
			, dwWinnerGuiID(CLUB_NULL)
			, dwWinnerGuiIDMarkVer(0)
		{
			memset( strWinnerGuiIDName, 0, sizeof(strWinnerGuiIDName) );	/*ufdev 13-10-69*/
			nmg.dwSize = sizeof(*this);
			nmg.nType = NET_MSG_GCTRL_EMPERIUM_A2FC_STATE_REWARD;
			GASSERT(nmg.dwSize<=NET_DATA_BUFSIZE);
		}
	};

	struct SNET_EMPERIUM_A2FC_STATE_ENDED
	{
		NET_MSG_GENERIC			nmg;

		SNET_EMPERIUM_A2FC_STATE_ENDED () 
		{
			nmg.dwSize = sizeof(*this);
			nmg.nType = NET_MSG_GCTRL_EMPERIUM_A2FC_STATE_ENDED;
			GASSERT(nmg.dwSize<=NET_DATA_BUFSIZE);
		}
	};

	struct SNET_EMPERIUM_A2C_TOBATTLE_TIME
	{
		NET_MSG_GENERIC			nmg;
		WORD					wTime;

		SNET_EMPERIUM_A2C_TOBATTLE_TIME () 
			: wTime(0)
		{
			nmg.dwSize = sizeof(*this);
			nmg.nType = NET_MSG_GCTRL_EMPERIUM_A2C_TOBATTLE_TIME;
			GASSERT(nmg.dwSize<=NET_DATA_BUFSIZE);
		}
	};

	struct SNET_EMPERIUM_A2FC_NEXTSCHED
	{
		NET_MSG_GENERIC			nmg;
		EMPERIUM_SCHED_NEXT		sScheduleNext;

		SNET_EMPERIUM_A2FC_NEXTSCHED () 
		{
			nmg.dwSize = sizeof(*this);
			nmg.nType = NET_MSG_GCTRL_EMPERIUM_A2FC_NEXTSCHED;
			GASSERT(nmg.dwSize<=NET_DATA_BUFSIZE);
		}
	};

	struct SNET_EMPERIUM_F2A_BATTLEINFO_PC
	{
		NET_MSG_GENERIC			nmg;
		DWORD		dwCharID;
		BOOL		bEmperiumMap;
		BOOL		bDisableSystemBuffs;	/*global buffs map setting, Juver, 2018/01/23 */

		SNET_EMPERIUM_F2A_BATTLEINFO_PC () 
			: dwCharID(GAEAID_NULL)
			, bEmperiumMap(FALSE)
			, bDisableSystemBuffs(FALSE)	/*global buffs map setting, Juver, 2018/01/23 */
		{
			nmg.dwSize = sizeof(*this);
			nmg.nType = NET_MSG_GCTRL_EMPERIUM_F2A_BATTLEINFO_PC;
			GASSERT(nmg.dwSize<=NET_DATA_BUFSIZE);
		}
	};

	struct SNET_EMPERIUM_A2C_BATTLEINFO_PC
	{
		NET_MSG_GENERIC			nmg;
		EMPERIUM_SCHED_NEXT		sScheduleNext;
		EMPERIUM_STATE			emState;
		float					fRemain;
		WORD					wLevelReq;
		WORD					wPlayerLimit;

		WORD					wBattleTime;

		bool					bRegistered;
		bool					bQueued;
		WORD					wQueueNum;

		SNET_EMPERIUM_A2C_BATTLEINFO_PC () 
			: emState(EMPERIUM_STATE_ENDED)
			, fRemain(0.0f)
			, wLevelReq(0)
			, wPlayerLimit(0)
			, bRegistered(false)
			, bQueued(false)
			, wQueueNum(0)
		{
			nmg.dwSize = sizeof(*this);
			nmg.nType = NET_MSG_GCTRL_EMPERIUM_A2C_BATTLEINFO_PC;
			GASSERT(nmg.dwSize<=NET_DATA_BUFSIZE);
		}
	};

	struct SNETPC_EMPERIUM_C2A_REGISTER_REQ
	{
		NET_MSG_GENERIC		nmg;
		DWORD	dwCharID;
		WORD	wLevel;
		BOOL	bRegister;

		SNETPC_EMPERIUM_C2A_REGISTER_REQ () 
			: dwCharID(EMPERIUM_PLAYER_NULL)
			, wLevel(1)
			, bRegister(FALSE)
		{
			nmg.dwSize = sizeof(*this);
			nmg.nType = NET_MSG_GCTRL_EMPERIUM_C2A_REGISTER_REQ;
			GASSERT(nmg.dwSize<=NET_DATA_BUFSIZE);
		}
	};

	struct SNETPC_EMPERIUM_A2C_REGISTER_FB
	{
		NET_MSG_GENERIC		nmg;
		EMPERIUM_REGISTER_FB emFB;
		WORD				wQueueNum;

		SNETPC_EMPERIUM_A2C_REGISTER_FB()
			: emFB(EMPERIUM_REGISTER_FB_FAILED)
			, wQueueNum(0)
		{
			nmg.dwSize = sizeof(*this);
			nmg.nType = NET_MSG_GCTRL_EMPERIUM_A2C_REGISTER_FB;
			GASSERT(nmg.dwSize<=NET_DATA_BUFSIZE);
		}
	};

	struct SNETPC_EMPERIUM_A2C_QUEUE_MOVED
	{
		NET_MSG_GENERIC		nmg;

		SNETPC_EMPERIUM_A2C_QUEUE_MOVED ()
		{
			nmg.dwSize = sizeof(*this);
			nmg.nType = NET_MSG_GCTRL_EMPERIUM_A2C_QUEUE_MOVED;
			GASSERT(nmg.dwSize<=NET_DATA_BUFSIZE);
		}
	};

	struct SNETPC_EMPERIUM_A2C_QUEUE_UPDATE
	{
		NET_MSG_GENERIC		nmg;
		WORD				wQueueNum;

		SNETPC_EMPERIUM_A2C_QUEUE_UPDATE ()
			: wQueueNum(0)
		{
			nmg.dwSize = sizeof(*this);
			nmg.nType = NET_MSG_GCTRL_EMPERIUM_A2C_QUEUE_UPDATE;
			GASSERT(nmg.dwSize<=NET_DATA_BUFSIZE);
		}
	};

	struct SNETPC_EMPERIUM_A2F_MAP_MOVE
	{
		NET_MSG_GENERIC		nmg;
		SNATIVEID	nidMAP;
		DWORD		dwCharID;
		D3DXVECTOR3	vPos;
		BOOL		bCurMapCheck;

		SNETPC_EMPERIUM_A2F_MAP_MOVE () :
		nidMAP(false),
			dwCharID(GAEAID_NULL),
			vPos(0.0f,0.0f,0.0f),
			bCurMapCheck(FALSE)
		{
			nmg.dwSize = sizeof(*this);
			nmg.nType = NET_MSG_GCTRL_EMPERIUM_A2F_MAP_MOVE;
			GASSERT(nmg.dwSize<=NET_DATA_BUFSIZE);
		}
	};

	struct SNETPC_EMPERIUM_C2A_REJOIN_REQ
	{
		NET_MSG_GENERIC		nmg;
		DWORD	dwCharID;

		SNETPC_EMPERIUM_C2A_REJOIN_REQ ()
			: dwCharID(EMPERIUM_PLAYER_NULL)
		{
			nmg.dwSize = sizeof(*this);
			nmg.nType = NET_MSG_GCTRL_EMPERIUM_C2A_REJOIN_REQ;
			GASSERT(nmg.dwSize<=NET_DATA_BUFSIZE);
		}
	};

	struct SNETPC_EMPERIUM_A2C_REJOIN_FB
	{
		NET_MSG_GENERIC		nmg;
		EMPERIUM_REJOIN_FB	emFB;

		SNETPC_EMPERIUM_A2C_REJOIN_FB()
			: emFB(EMPERIUM_REJOIN_FB_FAILED)
		{
			nmg.dwSize = sizeof(*this);
			nmg.nType = NET_MSG_GCTRL_EMPERIUM_A2C_REJOIN_FB;
			GASSERT(nmg.dwSize<=NET_DATA_BUFSIZE);
		}
	};

	struct SNETPC_EMPERIUM_C2A_MAPEXIT_REQ
	{
		NET_MSG_GENERIC		nmg;
		DWORD	dwCharID;

		SNETPC_EMPERIUM_C2A_MAPEXIT_REQ ()
			: dwCharID(EMPERIUM_PLAYER_NULL)
		{
			nmg.dwSize = sizeof(*this);
			nmg.nType = NET_MSG_GCTRL_EMPERIUM_C2A_MAPEXIT_REQ;
			GASSERT(nmg.dwSize<=NET_DATA_BUFSIZE);
		}
	};

	struct SNETPC_EMPERIUM_A2F_PLAYER_DATA
	{
		NET_MSG_GENERIC		nmg;
		WORD				wRankNum;
		EMPERIUM_REGISTER_DATA	sPlayerData[EMPERIUM_PACKET_PLAYER_DATA_NUM];

		SNETPC_EMPERIUM_A2F_PLAYER_DATA () 
			: wRankNum(0)
		{
			nmg.dwSize = sizeof(*this);
			nmg.nType = NET_MSG_GCTRL_EMPERIUM_A2F_PLAYER_DATA;
			GASSERT(nmg.dwSize<=NET_DATA_BUFSIZE);
		}

		BOOL ADDRANK ( const EMPERIUM_REGISTER_DATA& sRANK )
		{
			if ( wRankNum == EMPERIUM_PACKET_PLAYER_DATA_NUM )	return FALSE;
			sPlayerData[wRankNum] = sRANK;
			wRankNum++;

			nmg.dwSize = sizeof(*this) - sizeof(EMPERIUM_REGISTER_DATA) * ( EMPERIUM_PACKET_PLAYER_DATA_NUM - wRankNum );
			GASSERT(nmg.dwSize<=NET_DATA_BUFSIZE);
			return TRUE;
		}

		void Reset()
		{
			wRankNum = 0;
			for( int i=0; i<EMPERIUM_PACKET_PLAYER_DATA_NUM; ++i ){
				sPlayerData[i] = EMPERIUM_REGISTER_DATA();
			}
		}
	};


	struct SNETPC_EMPERIUM_C2F_REVIVE_REQ
	{
		NET_MSG_GENERIC		nmg;
		DWORD	dwCharID;

		SNETPC_EMPERIUM_C2F_REVIVE_REQ ()
			: dwCharID(EMPERIUM_PLAYER_NULL)
		{
			nmg.dwSize = sizeof(*this);
			nmg.nType = NET_MSG_GCTRL_EMPERIUM_C2F_REVIVE_REQ;
			GASSERT(nmg.dwSize<=NET_DATA_BUFSIZE);
		}
	};

	struct SNETPC_EMPERIUM_C2A_EMPERIUM_OWNER_INFO_REQ
	{
		NET_MSG_GENERIC		nmg;
		DWORD	dwCharID;

		SNETPC_EMPERIUM_C2A_EMPERIUM_OWNER_INFO_REQ ()
			: dwCharID(EMPERIUM_PLAYER_NULL)
		{
			nmg.dwSize = sizeof(*this);
			nmg.nType = NET_MSG_GCTRL_EMPERIUM_C2A_EMPERIUM_INFO_REQ;
			GASSERT(nmg.dwSize<=NET_DATA_BUFSIZE);
		}
	};

	struct SNETPC_EMPERIUM_A2C_EMPERIUM_OWNER_INFO
	{
		NET_MSG_GENERIC		nmg;

		DWORD				dwEmperiumGuiID;
		DWORD				dwEmperiumGuiIDMarkVer;
		char			strEmperiumGuiIDName[EMPERIUM_CLUBNAME_STRING_SIZE];

		DWORD				dwGuiIDLastWinner;
		DWORD				dwGuiIDMarkVerLastWinner;
		char			strGuiIDNameLastWinner[EMPERIUM_CLUBNAME_STRING_SIZE];

		SNETPC_EMPERIUM_A2C_EMPERIUM_OWNER_INFO ()
			: dwEmperiumGuiID(CLUB_NULL)
			, dwEmperiumGuiIDMarkVer(0)

			, dwGuiIDLastWinner(CLUB_NULL)
			, dwGuiIDMarkVerLastWinner(0)

		{
			memset( strEmperiumGuiIDName, 0, sizeof(strEmperiumGuiIDName) );	/*ufdev 13-10-69*/
			memset( strGuiIDNameLastWinner, 0, sizeof(strGuiIDNameLastWinner) );	/*ufdev 13-10-69*/
			nmg.dwSize = sizeof(*this);
			nmg.nType = NET_MSG_GCTRL_EMPERIUM_A2C_EMPERIUM_INFO;
			GASSERT(nmg.dwSize<=NET_DATA_BUFSIZE);
		}
	};

	struct SNETPC_EMPERIUM_F2A_EMPERIUM_SCORE
	{
		NET_MSG_GENERIC		nmg;
		WORD		wSchoolKilled;
		WORD		wSchoolKiller;

		SNETPC_EMPERIUM_F2A_EMPERIUM_SCORE ()
			: wSchoolKilled(EMPERIUM_SCHOOL_SIZE)
			, wSchoolKiller(EMPERIUM_SCHOOL_SIZE)
		{
			nmg.dwSize = sizeof(*this);
			nmg.nType = NET_MSG_GCTRL_EMPERIUM_F2A_EMPERIUM_SCORE;
			GASSERT(nmg.dwSize<=NET_DATA_BUFSIZE);
		}
	};

	struct SNETPC_EMPERIUM_A2F_EMPERIUM_WINNER
	{
		NET_MSG_GENERIC		nmg;
		DWORD				dwGuiIDLastWinner;
		DWORD				dwGuiIDMarkVerLastWinner;
		char			strGuiIDNameLastWinner[EMPERIUM_CLUBNAME_STRING_SIZE];

		SNETPC_EMPERIUM_A2F_EMPERIUM_WINNER ()
			: dwGuiIDLastWinner(CLUB_NULL)
			, dwGuiIDMarkVerLastWinner(0)
		{
			memset( strGuiIDNameLastWinner, 0, sizeof(strGuiIDNameLastWinner) );	/*ufdev 13-10-69*/
			nmg.dwSize = sizeof(*this);
			nmg.nType = NET_MSG_GCTRL_EMPERIUM_A2F_EMPERIUM_WINNER;
			GASSERT(nmg.dwSize<=NET_DATA_BUFSIZE);
		}
	};

	struct SNETPC_EMPERIUM_F2C_EMPERIUM_WINNER
	{
		NET_MSG_GENERIC		nmg;
		DWORD				dwGuiIDLastWinner;
		DWORD				dwGuiIDMarkVerLastWinner;
		char			strGuiIDNameLastWinner[EMPERIUM_CLUBNAME_STRING_SIZE];

		SNETPC_EMPERIUM_F2C_EMPERIUM_WINNER ()
			: dwGuiIDLastWinner(CLUB_NULL)
			, dwGuiIDMarkVerLastWinner(0)
		{
			memset( strGuiIDNameLastWinner, 0, sizeof(strGuiIDNameLastWinner) );	/*ufdev 13-10-69*/
			nmg.dwSize = sizeof(*this);
			nmg.nType = NET_MSG_GCTRL_EMPERIUM_F2C_EMPERIUM_WINNER;
			GASSERT(nmg.dwSize<=NET_DATA_BUFSIZE);
		}
	};

	struct SNETPC_EMPERIUM_F2C_RANKING_UPDATE
	{
		NET_MSG_GENERIC		nmg;
		WORD				wRankNum;
		EMPERIUM_PLAYER_DATA	sPlayerData[EMPERIUM_PACKET_RANK_NUM];

		SNETPC_EMPERIUM_F2C_RANKING_UPDATE () 
			: wRankNum(0)
		{
			nmg.dwSize = sizeof(*this);
			nmg.nType = NET_MSG_GCTRL_EMPERIUM_F2C_RANKING_UPDATE;
			GASSERT(nmg.dwSize<=NET_DATA_BUFSIZE);
		}

		BOOL ADDRANK ( const EMPERIUM_PLAYER_DATA& sRANK )
		{
			if ( wRankNum == EMPERIUM_PACKET_RANK_NUM )	return FALSE;

			sPlayerData[wRankNum] = sRANK;	/*ufdev 11-07-69*/ // operator= now copies szInfoGuiIDName; removed buggy line that always wrote sPlayerData[0]

			wRankNum++;

			nmg.dwSize = sizeof(*this) - sizeof(EMPERIUM_PLAYER_DATA) * ( EMPERIUM_PACKET_RANK_NUM - wRankNum );
			GASSERT(nmg.dwSize<=NET_DATA_BUFSIZE);
			return TRUE;
		}

		void Reset()
		{
			wRankNum = 0;
			for( int i=0; i<EMPERIUM_PACKET_RANK_NUM; ++i ){
				sPlayerData[i] = EMPERIUM_PLAYER_DATA();
			}
		}
	};

	struct SNETPC_EMPERIUM_F2C_RANKING_END
	{
		NET_MSG_GENERIC		nmg;
		WORD		wPlayerNum[EMPERIUM_SCHOOL_SIZE];

		SNETPC_EMPERIUM_F2C_RANKING_END ()
		{
			for( int i=0; i<EMPERIUM_SCHOOL_SIZE; ++i ){
				wPlayerNum[i] = 0;
			}

			nmg.dwSize = sizeof(*this);
			nmg.nType = NET_MSG_GCTRL_EMPERIUM_F2C_RANKING_END;
			GASSERT(nmg.dwSize<=NET_DATA_BUFSIZE);
		}
	};

	struct SNETPC_EMPERIUM_F2A_RANKINFO_PC
	{
		NET_MSG_GENERIC		nmg;
		WORD				wRankNum;
		EMPERIUM_PLAYER_DATA	sPlayerData[EMPERIUM_MINI_RANKING_NUM];

		SNETPC_EMPERIUM_F2A_RANKINFO_PC () 
			: wRankNum(0)
		{
			nmg.dwSize = sizeof(NET_MSG_GENERIC) + sizeof(WORD);
			nmg.nType = NET_MSG_GCTRL_EMPERIUM_F2A_RANKINFO_PC;
			GASSERT(nmg.dwSize<=NET_DATA_BUFSIZE);
		}

		bool ADDRANK ( const EMPERIUM_PLAYER_DATA& sRANK )
		{
			if ( EMPERIUM_MINI_RANKING_NUM==wRankNum )		return false;

			sPlayerData[wRankNum] = sRANK;

			++wRankNum;

			nmg.dwSize = sizeof(NET_MSG_GENERIC) + sizeof(WORD) + sizeof(EMPERIUM_PLAYER_DATA)*wRankNum;
			GASSERT(nmg.dwSize<=NET_DATA_BUFSIZE);

			return true;
		}
	};

	struct SNETPC_EMPERIUM_A2C_RANKINFO_PC
	{
		NET_MSG_GENERIC		nmg;
		DWORD				dwGuiIDLastWinner;
		DWORD				dwGuiIDMarkVerLastWinner;
		char			strGuiIDNameLastWinner[EMPERIUM_CLUBNAME_STRING_SIZE];

		EMPERIUM_PLAYER_DATA	sPlayerData[EMPERIUM_MINI_RANKING_NUM];

		SNETPC_EMPERIUM_A2C_RANKINFO_PC () 
			: dwGuiIDLastWinner(CLUB_NULL)
			, dwGuiIDMarkVerLastWinner(0)
		{
			memset( strGuiIDNameLastWinner, 0, sizeof(strGuiIDNameLastWinner) );	/*ufdev 13-10-69*/
			nmg.dwSize = sizeof(*this);
			nmg.nType = NET_MSG_GCTRL_EMPERIUM_A2C_RANKINFO_PC;
			GASSERT(nmg.dwSize<=NET_DATA_BUFSIZE);
		}
	};

	struct SNETPC_EMPERIUM_A2F_BUFF_BATTLE
	{
		NET_MSG_GENERIC		nmg;
		DWORD				dwCharID;

		EMPERIUM_BUFF_DATA	sBattleBuff[EMPERIUM_BATTLE_BUFF_NUM];

		SNETPC_EMPERIUM_A2F_BUFF_BATTLE ()
			: dwCharID(GAEAID_NULL)
		{
			for( int i=0; i<EMPERIUM_BATTLE_BUFF_NUM; ++i )
				sBattleBuff[i] = EMPERIUM_BUFF_DATA();

			nmg.dwSize = sizeof(*this);
			nmg.nType = NET_MSG_GCTRL_EMPERIUM_A2F_BUFF_BATTLE;
			GASSERT(nmg.dwSize<=NET_DATA_BUFSIZE);
		}
	};

	struct SNETPC_EMPERIUM_F2A_EMPERIUM_CAPTURE
	{
		NET_MSG_GENERIC	nmg;
		SNATIVEID		sidMob;
		DWORD			dwEmperiumGuiID;
		DWORD			dwEmperiumGuiIDMarkVer;
		char		strEmperiumGuiIDName[EMPERIUM_CLUBNAME_STRING_SIZE];

		SNETPC_EMPERIUM_F2A_EMPERIUM_CAPTURE()
			: sidMob(NATIVEID_NULL())
			, dwEmperiumGuiID(CLUB_NULL)
			, dwEmperiumGuiIDMarkVer(0)
		{
			memset( strEmperiumGuiIDName, 0, sizeof(strEmperiumGuiIDName) );	/*ufdev 13-10-69*/

			nmg.dwSize	= sizeof(*this);
			nmg.nType	= NET_MSG_GCTRL_EMPERIUM_F2A_EMPERIUM_CAPTURE;
		}
	};

	struct SNETPC_EMPERIUM_A2F_EMPERIUM_CAPTURE
	{
		NET_MSG_GENERIC		nmg;
		DWORD				dwEmperiumGuiID;
		DWORD				dwEmperiumGuiIDMarkVer;
		char			strEmperiumGuiIDName[EMPERIUM_CLUBNAME_STRING_SIZE];

		DWORD				m_dwGuiID;
		DWORD				m_dwMarkVer;
		char			m_strGuiIDName[EMPERIUM_CLUBNAME_STRING_SIZE];

		SNETPC_EMPERIUM_A2F_EMPERIUM_CAPTURE ()
			: dwEmperiumGuiID(CLUB_NULL)
			, dwEmperiumGuiIDMarkVer(0)

			, m_dwGuiID(CLUB_NULL)
			, m_dwMarkVer(0)
		{
			memset( strEmperiumGuiIDName, 0, sizeof(strEmperiumGuiIDName) );	/*ufdev 13-10-69*/
			memset( m_strGuiIDName, 0, sizeof(m_strGuiIDName) );	/*ufdev 13-10-69*/
			nmg.dwSize = sizeof(*this);
			nmg.nType = NET_MSG_GCTRL_EMPERIUM_A2F_EMPERIUM_CAPTURE;
			GASSERT(nmg.dwSize<=NET_DATA_BUFSIZE);
		}
	};

	struct SNETPC_EMPERIUM_F2C_EMPERIUM_CAPTURE
	{
		NET_MSG_GENERIC		nmg;
		DWORD				dwEmperiumGuiID;
		DWORD				dwEmperiumGuiIDMarkVer;
		char			strEmperiumGuiIDName[EMPERIUM_CLUBNAME_STRING_SIZE];

		DWORD				dwGuiID;
		DWORD				dwGuiIDMarkVer;
		char			strGuiIDName[EMPERIUM_CLUBNAME_STRING_SIZE];

		SNETPC_EMPERIUM_F2C_EMPERIUM_CAPTURE ()
			: dwEmperiumGuiID(CLUB_NULL)
			, dwEmperiumGuiIDMarkVer(0)

			, dwGuiID(CLUB_NULL)
			, dwGuiIDMarkVer(0)
		{
			memset( strEmperiumGuiIDName, 0, sizeof(strEmperiumGuiIDName) );	/*ufdev 13-10-69*/
			memset( strGuiIDName, 0, sizeof(strGuiIDName) );	/*ufdev 13-10-69*/
			nmg.dwSize = sizeof(*this);
			nmg.nType = NET_MSG_GCTRL_EMPERIUM_F2C_EMPERIUM_CAPTURE;
			GASSERT(nmg.dwSize<=NET_DATA_BUFSIZE);
		}
	};



#pragma pack()
};

