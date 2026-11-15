#pragma once

#include "UIWindowEx.h"

class CBasicLineBox;
class CBasicTextButton;
class CBasicProgressBar;
class CBasicTextBox;
class CBasicPotionAutomaticDisplay : public CUIWindowEx
{
public:
	static const int nMAXPOTIONRATIO;

protected:
	enum
	{
		nMAXLBOX		= 9,
		nMAXBUTTON		= 2,
		nMAXBG			= 1,
		nMAXPAGE		= 2,
		nMAXBAR			= 3,
		nMAXTEXT_MID	= 4,
		nMAXTEXT_LEFT	= 12,
		nMAXCONTROL		= 3
	};

public:
	CBasicPotionAutomaticDisplay();
	void CreateSubControl();
	virtual	void TranslateUIMessage(UIGUID ControlID, DWORD dwMsg);
	virtual void Update(int x, int y, BYTE LB, BYTE MB, BYTE RB, int nScroll, float fElapsedTime, BOOL bFirstControl);

private:
	CBasicProgressBar*	m_pHPPotionBar;

};