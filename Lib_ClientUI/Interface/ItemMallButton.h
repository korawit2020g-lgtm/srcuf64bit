#pragma once

#include "UIGroup.h"
class	CBasicButton;

class CItemMallButton : public CUIGroup
{
public:
	CItemMallButton(void);
	~CItemMallButton(void);

public:
	enum
	{
		ITEMMALL_BUTTON	= NO_ID + 1,
	};

public:
	void	CreateSubControl ();


public:
	virtual	void	TranslateUIMessage ( UIGUID ControlID, DWORD dwMsg );
	virtual	void	Update ( int x, int y, BYTE LB, BYTE MB, BYTE RB, int nScroll, float fElapsedTime, BOOL bFirstControl );

private:
	CBasicButton*		m_pItemMallButton;
	LPDIRECT3DDEVICEQ	m_pd3dDevice;
	
};

