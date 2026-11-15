/*ufdev new bot system2026*/
#ifndef GLBOTSYSTEM_H_
#define GLBOTSYSTEM_H_

#pragma once

#include "../Lib_Engine/G-Logic/GLDefine.h"

enum
{
	BOT_SKILL_SLOT_MAX	= 4,
	BOT_SKILL_SLOTS_PER_BAR = 10, /*ufdev new bot system2026 - F1-F4 quick skill bar size */
	BOT_MACRO_POINT_MAX	= 5,
	BOT_QBOX_TYPE_MAX	= 12,
	BOT_RANGE_DEFAULT	= 90,
	BOT_RANGE_MIN		= 1,
	BOT_RANGE_MAX		= 300,
	BOT_FOLLOW_RANGE_DEFAULT = 45,
	BOT_DAILY_FREE_SECONDS = 4 * 60 * 60,
	BOT_CARD_DEFAULT_MINUTES = 12 * 60, /* wCureVolume is minutes; zero uses this fallback */
	BOT_TIME_SAVE_INTERVAL = 60
};

/*ufdev new bot system2026 - hotkey A/S/D map to QuickSlot 3/4/5 */
enum
{
	BOT_MACRO_QUICKSLOT_A	= 3,
	BOT_MACRO_QUICKSLOT_S	= 4,
	BOT_MACRO_QUICKSLOT_D	= 5,
};

/*ufdev new bot system2026 - interval driven hotkey press (A/S/D) */
enum
{
	BOT_HOTKEY_MAX			= 3,
	BOT_HOTKEY_SEC_MIN		= 1,
	BOT_HOTKEY_SEC_MAX		= 3600,
	BOT_HOTKEY_SEC_DEFAULT	= 60,
};

struct SBOT_SKILL_CFG
{
	BOOL	m_bActive;
	BOOL	m_bUseSlot[BOT_SKILL_SLOT_MAX];
	int		m_nRange;
	int		m_nNextSlotCursor; /*ufdev new bot system2026 - round-robin quick slot cursor */

	SBOT_SKILL_CFG();
	void	RESET();
};

struct SBOT_BOX_CFG
{
	BOOL	m_bActive;
	BOOL	m_bPickType[BOT_QBOX_TYPE_MAX];
	float	m_fBlockTimer[BOT_QBOX_TYPE_MAX];

	SBOT_BOX_CFG();
	void	RESET();
};

struct SBOT_FOLLOW_CFG
{
	BOOL	m_bActive;
	int		m_nRange;

	SBOT_FOLLOW_CFG();
	void	RESET();
};

struct SBOT_MACRO_POINT
{
	BOOL			m_bValid;
	D3DXVECTOR3		m_vPos;
	float			m_fWaitSec;

	SBOT_MACRO_POINT();
	void	RESET();
};

struct SBOT_MACRO_CFG
{
	BOOL				m_bActive;
	SBOT_MACRO_POINT	m_Points[BOT_MACRO_POINT_MAX];
	DWORD				m_dwMapID;
	int					m_nPointCount;
	int					m_nCurIndex;
	float				m_fWaitTimer;
	BOOL				m_bWaiting;

	SBOT_MACRO_CFG();
	void	RESET();
};

/*ufdev new bot system2026 - one timer per hotkey; m_fTimer counts down to the next press */
struct SBOT_HOTKEY_SLOT
{
	BOOL	m_bActive;
	int		m_nIntervalSec;
	float	m_fTimer;

	SBOT_HOTKEY_SLOT();
	void	RESET();
};

struct SBOT_HOTKEY_CFG
{
	BOOL				m_bActive;
	SBOT_HOTKEY_SLOT	m_Slots[BOT_HOTKEY_MAX];

	SBOT_HOTKEY_CFG();
	void	RESET();
};

struct SBOT_SYSTEM
{
	SBOT_SKILL_CFG		m_Skill;
	SBOT_BOX_CFG		m_Box;
	SBOT_FOLLOW_CFG		m_Follow;
	SBOT_MACRO_CFG		m_Macro;
	SBOT_HOTKEY_CFG		m_HotKey;
	BOOL				m_bAutoQuest;
	BOOL				m_bRunning;

	SBOT_SYSTEM();
	void	RESET();
};

#endif
