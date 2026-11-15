#pragma	once

#include "../../Lib_Engine/GUInterface/UIGroup.h"

#include "../../Lib_Client/G-Logic/GLPVPEmperiumData.h"

class	CBasicProgressBar;

class CPVPEmperiumCrystalHolder : public CUIGroup
{
private:
	enum
	{
	};

public:
	CPVPEmperiumCrystalHolder ();
	virtual	~CPVPEmperiumCrystalHolder ();

public:
	void	CreateSubControl ();
	virtual	HRESULT Render ( LPDIRECT3DDEVICEQ pd3dDevice );

	CBasicProgressBar*	m_pEmperiumStatus;
	CUIControl*			m_pEmperiumOwner;
	CUIControl*			m_pEmperiumHolder;

public:
	void	UpdateInfo( WORD wOwner, float fDamage );

}; 