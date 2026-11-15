/*!
 * \file GLPVPEmperiumDefine.h
 *
 * \author CNDev
 * \date August 2023
 *
 * 
 */

#include "./GLCharDefine.h"

#pragma once

#define EMPERIUM_SCHEDULE_NONE				UINT_MAX
#define EMPERIUM_CHARNAME_STRING_SIZE		33			//similar to CHAR_SZNAME
#define EMPERIUM_PLAYER_NULL				0xFFFFFFFF	//similar to GAEAID_NULL
#define EMPERIUM_MINI_RANKING_NUM			10			//top rankings size
#define EMPERIUM_REVIVE_TIME				5.0f		//revive time
#define EMPERIUM_PACKET_PLAYER_DATA_NUM		32			//agent to field player data
#define EMPERIUM_PACKET_RANK_NUM			26			//field to client ranking data

#define EMPERIUM_CLUB_ID_NULL				0

#define	EMPERIUM_TOTAL_BUFF_NUM				10
#define EMPERIUM_REWARD_BUFF_NUM			1
#define EMPERIUM_BATTLE_BUFF_NUM			2
#define EMPERIUM_BATTLE_BUFF_LEVEL_NUM		10

#define EMPERIUM_CLUBNAME_STRING_SIZE		33			//similar to CHAR_SZNAME

enum EMPERIUM_STATE 
{
	EMPERIUM_STATE_ENDED		= 0,
	EMPERIUM_STATE_REGISTER	= 1,
	EMPERIUM_STATE_BATTLE	= 2,
	EMPERIUM_STATE_REWARD	= 3,
	EMPERIUM_STATE_SIZE		= 4,
};

enum 
{
	EMPERIUM_SCHOOL_SG	= 0,
	EMPERIUM_SCHOOL_MP	= 1,
	EMPERIUM_SCHOOL_PHX	= 2,
	EMPERIUM_SCHOOL_SIZE	= 3,
};