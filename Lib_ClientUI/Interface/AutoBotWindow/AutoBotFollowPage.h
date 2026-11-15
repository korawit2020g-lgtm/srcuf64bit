/*ufdev new bot system2026*/
#pragma once

#include "../UIWindowEx.h"
#include "../Lib_Client/G-Logic/GLBotSystem/GLBotSystem.h"

class CBasicTextBox;
class CBasicProgressBar;

class CAutoBotFollowPage : public CUIWindowEx
{
public:
	static const int nCONTROLRANGE;

	enum
	{
		AUTOBOT_FOLLOW_RANGEBAR = ET_CONTROL_NEXT
	};

public:
	CAutoBotFollowPage();
	void CreateSubControl();
	virtual void TranslateUIMessage(UIGUID ControlID, DWORD dwMsg);
	virtual void Update(int x, int y, BYTE LB, BYTE MB, BYTE RB, int nScroll, float fElapsedTime, BOOL bFirstControl);

	int GetFollowRange() const;

private:
	CBasicProgressBar*	m_pRangeBar;
	CUIControl*			m_pRangeBarDummy;
	CBasicTextBox*		m_pRangeText;
	CBasicTextBox*		m_pInfoText;
	int					m_nRange;
};
