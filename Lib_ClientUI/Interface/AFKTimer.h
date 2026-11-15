#pragma	once

#include "../../Lib_Engine/GUInterface/UIGroup.h"
#include "../../Lib_Engine/GUInterface/UIMan.h"

#include "../../Lib_Client/G-Logic/GLCrowData.h"

class CBasicButton;
class CBasicTextBox;

class CAFKTimer : public CUIGroup
{
public:
	enum
	{
		AFK_TIMER = NO_ID + 1,
	};

public:
	CAFKTimer();
	virtual ~CAFKTimer();

	void	CreateSubControl ();
	virtual void SetVisibleSingle ( BOOL bVisible );
	virtual	void	TranslateUIMessage ( UIGUID ControlID, DWORD dwMsg );
	virtual	void Update ( int x, int y, BYTE LB, BYTE MB, BYTE RB, int nScroll, float fElapsedTime, BOOL bFirstControl );

private:
	CUIControl*		m_pBGTimer;
	CBasicTextBox*	m_pTextTimer;
	float			m_fUpdateTimer;

	void	LoadData();
	void	UpdatePosition(); /*afk zone - FIX by ufdev*/
};
