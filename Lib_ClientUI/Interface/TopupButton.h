#pragma once

#include "UIGroup.h"
class	CBasicButton;

class CTopupButton : public CUIGroup
{
public:
	CTopupButton(void);
	~CTopupButton(void);

public:
	enum
	{
		TOPUP_BUTTON	= NO_ID + 1,
	};

public:
	void	CreateSubControl ();


public:
	virtual	void	TranslateUIMessage ( UIGUID ControlID, DWORD dwMsg );
	virtual	void	Update ( int x, int y, BYTE LB, BYTE MB, BYTE RB, int nScroll, float fElapsedTime, BOOL bFirstControl );

private:
	CBasicButton*		m_pTopupButton;
	LPDIRECT3DDEVICEQ	m_pd3dDevice;

};

