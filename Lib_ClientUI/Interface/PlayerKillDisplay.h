#pragma	once

#include "../Lib_Engine/GUInterface/UIGroup.h"
#include "GLCharData.h"
class	CPlayerKillSlot;

class	CPlayerKillDisplay : public CUIGroup
{
protected:
	CPlayerKillSlot* CreateKillSlot( CString strKeyword );
public:
	CPlayerKillDisplay ();
	virtual	~CPlayerKillDisplay ();

public:
	virtual	void Update ( int x, int y, BYTE LB, BYTE MB, BYTE RB, int nScroll, float fElapsedTime, BOOL bFirstControl );
	void	CreateSubControl ();

	CPlayerKillSlot* m_pKillSlot[PLAYERKILL_FEED_SIZE];
};