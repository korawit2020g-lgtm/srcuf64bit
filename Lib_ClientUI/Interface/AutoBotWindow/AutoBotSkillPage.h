/*ufdev new bot system2026*/
#pragma once

#include "../UIWindowEx.h"
#include "../Lib_Client/G-Logic/GLBotSystem/GLBotSystem.h"

class CBasicLineBox;
class CBasicTextButton;
class CBasicTextBox;
class CBasicProgressBar;

class CAutoBotSkillPage : public CUIWindowEx
{
public:
	static const int nCONTROLRANGE;

	enum
	{
		BUTTON_F1 = ET_CONTROL_NEXT,
		BUTTON_F2,
		BUTTON_F3,
		BUTTON_F4,
		AUTOBOT_SKILL_RANGEBAR
	};

public:
	CAutoBotSkillPage();
	void CreateSubControl();
	virtual void TranslateUIMessage(UIGUID ControlID, DWORD dwMsg);
	virtual void Update(int x, int y, BYTE LB, BYTE MB, BYTE RB, int nScroll, float fElapsedTime, BOOL bFirstControl);

	BOOL	IsSlotEnabled(int nSlot) const;
	int		GetRange() const;
	void	SetSlotEnabled(int nSlot, BOOL bEnable);
	void	SetRange(int nRange);

private:
	CBasicTextButton*	m_pButtonF_[BOT_SKILL_SLOT_MAX];
	CBasicProgressBar*	m_pRangeBar;
	CUIControl*			m_pRangeBarDummy;
	CBasicTextBox*		m_pRangeText;
	BOOL				m_bUseSlot[BOT_SKILL_SLOT_MAX];
	int					m_nRange;
};
