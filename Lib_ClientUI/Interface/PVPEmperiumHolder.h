#pragma	once

#include "../../Lib_Engine/GUInterface/UIGroup.h"
#include "../../Lib_Client/G-Logic/GLPVPEmperiumData.h"

class CBasicTextBox;

const DWORD UIMSG_PVPEMPERIUM_HOLDER_LBDUP = UIMSG_USER1;

class CPVPEmperiumHolder : public CUIGroup
{
private:
	enum
	{
		EMPERIUM_GUILD_HOLDER = NO_ID + 1,
	};

public:
	CPVPEmperiumHolder ();
	virtual	~CPVPEmperiumHolder ();

public:
	virtual void Update ( int x, int y, BYTE LB, BYTE MB, BYTE RB, int nScroll, float fElapsedTime, BOOL bFirstControl );
	virtual	void TranslateUIMessage ( UIGUID ControlID, DWORD dwMsg );
	virtual	HRESULT Render ( LPDIRECT3DDEVICEQ pd3dDevice );

public:
	void	CheckMouseState();
	void	CreateSubControl ();

private:
	BOOL		m_bCHECK_MOUSE_STATE;
	BOOL		m_bFirstGap;
	D3DXVECTOR2	m_vGap;
	int			m_nPosX;
	int			m_nPosY;
	float		m_fUpdateTime;

public:
	CUIControl*		m_pGuildHolder;

	CBasicTextBox*	m_pTextStatus;
	CBasicTextBox*	m_pTextWinner;
	CBasicTextBox*	m_pTextTimer;

public:
	void	UpdateInfo();

};