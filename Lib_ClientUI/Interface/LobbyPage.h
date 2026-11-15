#pragma	once

#include "UIOuterWindow.h"
#include "s_NetGlobal.h"

class	CBasicTextBoxEx;

class CLobbyPage : public CUIOuterWindow
{
private:
	enum
	{
		BUTTON_AGREE = ET_CONTROL_NEXT,
		LOBBY_MESSAGE,
	};
public:
	CLobbyPage ();
	virtual	~CLobbyPage ();

public:
	virtual void Update ( int x, int y, BYTE LB, BYTE MB, BYTE RB, int nScroll, float fElapsedTime, BOOL bFirstControl );
	virtual	void TranslateUIMessage ( UIGUID ControlID, DWORD dwMsg );

public:
	void	CreateSubControl ();

private:
	CBasicTextBoxEx*		m_pServerList;
	CBasicButton *			m_pAgreeButton;
};