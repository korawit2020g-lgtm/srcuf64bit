/////////////////////////////////////////////////////////////////////////////
//	FileName	: GLPVPFreePKDefine.h
//	Project		: Lib -- RanClient
//	Coder		: LG-7

#pragma once

#include "../Lib_Engine/G-Logic/GLDefine.h"
#include "../Lib_Client/G-Logic/GLCharDefine.h"

#define FREE_PK_SCHEDULE_NONE	UINT_MAX
#define FREE_PK_MAX_RANK		10

enum FREE_PK_STATE
{
	FREE_PK_STATE_ENDED		= 0,
	FREE_PK_STATE_REGISTER	= 1,
	FREE_PK_STATE_BATTLE	= 2,
	FREE_PK_STATE_REWARD	= 3,

	FREE_PK_STATE_SIZE		= 4,
};