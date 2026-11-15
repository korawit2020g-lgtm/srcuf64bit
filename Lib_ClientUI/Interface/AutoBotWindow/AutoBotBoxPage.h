/*ufdev new bot system2026*/
#pragma once

#include "../UIWindowEx.h"
#include "../Lib_Client/G-Logic/GLBotSystem/GLBotSystem.h"

class CBasicTextButton;

class CAutoBotBoxPage : public CUIWindowEx
{
public:
	enum
	{
		BUTTON_QBOX_0 = ET_CONTROL_NEXT
	};

public:
	CAutoBotBoxPage();
	void CreateSubControl();
	virtual void TranslateUIMessage(UIGUID ControlID, DWORD dwMsg);

	BOOL	IsPickType(int nType) const;
	void	SetPickType(int nType, BOOL bEnable);

private:
	CBasicTextButton*	m_pButtonQBox_[BOT_QBOX_TYPE_MAX];
	BOOL				m_bPickType[BOT_QBOX_TYPE_MAX];
};
