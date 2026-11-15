#pragma	once

#include "../Lib_Engine/GUInterface/UIGroup.h"

class	CPKComboType : public CUIGroup
{
	bool		m_bPLAY;
	float		m_fPlayedTime;
	CUIControl*	m_pImage;
	void		UpdateImagePosition();

public:
	CPKComboType ();
	virtual	~CPKComboType ();

public:
	void	CreateSubControl ( CString strKeyword );

public:
	void	START();
	void	STOP();
	bool	ISPLAYING()			{ return m_bPLAY; }
	void	RESET();

public:
	virtual void Update ( int x, int y, BYTE LB, BYTE MB, BYTE RB, int nScroll, float fElapsedTime, BOOL bFirstControl );
};
