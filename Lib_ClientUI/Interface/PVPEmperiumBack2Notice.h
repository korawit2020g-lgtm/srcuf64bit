#pragma	once

#include "../../Lib_Engine/GUInterface/UIGroup.h"

class CPVPEmperiumBack2Notice : public CUIGroup
{
private:
	enum
	{

	};


public:
	CPVPEmperiumBack2Notice ();
	virtual	~CPVPEmperiumBack2Notice ();

public:
	void	CreateSubControl ();

public:
	virtual void Update ( int x, int y, BYTE LB, BYTE MB, BYTE RB, int nScroll, float fElapsedTime, BOOL bFirstControl );

	CUIControl*		m_pImage;

	float			m_fTimer;
};