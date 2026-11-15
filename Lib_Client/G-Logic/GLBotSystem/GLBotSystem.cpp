/*ufdev new bot system2026*/
#include "stdafx.h"
#include "GLBotSystem.h"

SBOT_SKILL_CFG::SBOT_SKILL_CFG()
	: m_bActive(FALSE)
	, m_nRange(BOT_RANGE_DEFAULT)
	, m_nNextSlotCursor(0)
{
	memset( m_bUseSlot, 0, sizeof(m_bUseSlot) );
}

void SBOT_SKILL_CFG::RESET()
{
	m_bActive = FALSE;
	m_nRange = BOT_RANGE_DEFAULT;
	m_nNextSlotCursor = 0;
	memset( m_bUseSlot, 0, sizeof(m_bUseSlot) );
}

SBOT_BOX_CFG::SBOT_BOX_CFG()
	: m_bActive(FALSE)
{
	memset( m_bPickType, 0, sizeof(m_bPickType) );
	memset( m_fBlockTimer, 0, sizeof(m_fBlockTimer) );
}

void SBOT_BOX_CFG::RESET()
{
	m_bActive = FALSE;
	memset( m_bPickType, 0, sizeof(m_bPickType) );
	memset( m_fBlockTimer, 0, sizeof(m_fBlockTimer) );
}

SBOT_FOLLOW_CFG::SBOT_FOLLOW_CFG()
	: m_bActive(FALSE)
	, m_nRange(BOT_FOLLOW_RANGE_DEFAULT)
{
}

void SBOT_FOLLOW_CFG::RESET()
{
	m_bActive = FALSE;
	m_nRange = BOT_FOLLOW_RANGE_DEFAULT;
}

SBOT_MACRO_POINT::SBOT_MACRO_POINT()
	: m_bValid(FALSE)
	, m_vPos(0,0,0)
	, m_fWaitSec(1.0f)
{
}

void SBOT_MACRO_POINT::RESET()
{
	m_bValid = FALSE;
	m_vPos = D3DXVECTOR3(0,0,0);
	m_fWaitSec = 1.0f;
}

SBOT_MACRO_CFG::SBOT_MACRO_CFG()
	: m_bActive(FALSE)
	, m_dwMapID(UINT_MAX)
	, m_nPointCount(0)
	, m_nCurIndex(0)
	, m_fWaitTimer(0.0f)
	, m_bWaiting(FALSE)
{
	for ( int i = 0; i < BOT_MACRO_POINT_MAX; ++i )
		m_Points[i].RESET();
}

void SBOT_MACRO_CFG::RESET()
{
	m_bActive = FALSE;
	m_dwMapID = UINT_MAX;
	m_nPointCount = 0;
	m_nCurIndex = 0;
	m_fWaitTimer = 0.0f;
	m_bWaiting = FALSE;
	for ( int i = 0; i < BOT_MACRO_POINT_MAX; ++i )
		m_Points[i].RESET();
}

SBOT_HOTKEY_SLOT::SBOT_HOTKEY_SLOT()
	: m_bActive(FALSE)
	, m_nIntervalSec(BOT_HOTKEY_SEC_DEFAULT)
	, m_fTimer(0.0f)
{
}

void SBOT_HOTKEY_SLOT::RESET()
{
	m_bActive = FALSE;
	m_nIntervalSec = BOT_HOTKEY_SEC_DEFAULT;
	m_fTimer = 0.0f;
}

SBOT_HOTKEY_CFG::SBOT_HOTKEY_CFG()
	: m_bActive(FALSE)
{
	for ( int i = 0; i < BOT_HOTKEY_MAX; ++i )
		m_Slots[i].RESET();
}

void SBOT_HOTKEY_CFG::RESET()
{
	m_bActive = FALSE;
	for ( int i = 0; i < BOT_HOTKEY_MAX; ++i )
		m_Slots[i].RESET();
}

SBOT_SYSTEM::SBOT_SYSTEM()
	: m_bAutoQuest(FALSE)
	, m_bRunning(FALSE)
{
}

void SBOT_SYSTEM::RESET()
{
	m_Skill.RESET();
	m_Box.RESET();
	m_Follow.RESET();
	m_Macro.RESET();
	m_HotKey.RESET();
	m_bAutoQuest = FALSE;
	m_bRunning = FALSE;
}
