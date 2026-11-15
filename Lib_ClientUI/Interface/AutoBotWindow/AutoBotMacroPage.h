/*ufdev new bot system2026*/
#pragma once

#include "../UIWindowEx.h"
#include "../Lib_Client/G-Logic/GLBotSystem/GLBotSystem.h"

class CBasicTextButton;
class CBasicTextBox;
class CUIEditBoxMan;

class CAutoBotMacroPage : public CUIWindowEx
{
public:
	enum
	{
		BUTTON_RECORD = ET_CONTROL_NEXT,
		BUTTON_CLEAR,
		AUTOBOT_MACRO_EDITMAN,
		AUTOBOT_MACRO_EDIT_WAIT
	};

public:
	CAutoBotMacroPage();
	void CreateSubControl();
	virtual void TranslateUIMessage(UIGUID ControlID, DWORD dwMsg);

	int		GetPointCount() const;
	BOOL	GetPoint(int nIndex, D3DXVECTOR3& vPos, float& fWaitSec) const;
	void	ClearPoints();

private:
	CBasicTextButton*	m_pButtonRecord;
	CBasicTextButton*	m_pButtonClear;
	CBasicTextBox*		m_pListText;
	CUIEditBoxMan*		m_pEditBoxMan;
	SBOT_MACRO_POINT	m_Points[BOT_MACRO_POINT_MAX];
	int					m_nPointCount;

	void	RefreshList();
	float	GetWaitSeconds() const;
};
