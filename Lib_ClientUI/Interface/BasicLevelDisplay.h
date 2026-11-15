#pragma	once

#include "../Lib_Engine/GUInterface/UIGroup.h"

class	CBasicTextBox;
class CBasicTextButton;

class CBasicLevelDisplay : public CUIGroup
{
public:
	CBasicLevelDisplay ();
	virtual	~CBasicLevelDisplay ();

public:
	void	CreateSubControl ();
    virtual void TranslateUIMessage(UIGUID control,DWORD message);
    CBasicTextButton* m_rebirthButton;

public:
	virtual void	Update ( int x, int y, BYTE LB, BYTE MB, BYTE RB, int nScroll, float fElapsedTime, BOOL bFirstControl );

private:
	CBasicTextBox*	m_pLevelText;
    CBasicTextBox* m_pRebirthText;
	WORD m_wLevelBACK;
    DWORD m_dwRebirthBACK;
};
