#pragma	once

#include "../../Lib_Engine/GUInterface/UIGroup.h"

class CPVPEmperiumBackNotice : public CUIGroup
{
private:
	enum
	{

	};


public:
	CPVPEmperiumBackNotice ();
	virtual	~CPVPEmperiumBackNotice ();

public:
	void	CreateSubControl ();

public:
	virtual void Update ( int x, int y, BYTE LB, BYTE MB, BYTE RB, int nScroll, float fElapsedTime, BOOL bFirstControl );

	CUIControl*		m_pImage;

	float			m_fTimer;
};