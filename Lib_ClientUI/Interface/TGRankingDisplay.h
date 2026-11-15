#pragma	once

#include "./UIWindowEx.h"

#include "GLPVPTyrannyDefine.h"

class CBasicTextBox;
class CTGRankingDisplaySlot;

class CTGRankingDisplay : public CUIWindowEx
{
	enum
	{
		CDM_RANKING_SLOT_0 = NO_ID + 1,
		CDM_RANKING_SLOT_1,
		CDM_RANKING_SLOT_2,
		CDM_RANKING_SLOT_3,
		CDM_RANKING_SLOT_4,
		CDM_RANKING_SLOT_5,
		CDM_RANKING_SLOT_6,
		CDM_RANKING_SLOT_7,
		CDM_RANKING_SLOT_8,
		CDM_RANKING_SLOT_9,
		CDM_RANKING_SLOT_OWN,
	};

private:
	CTGRankingDisplaySlot*		m_pSlot[RANKING_NUM];
	CTGRankingDisplaySlot*		m_pSlotOwn;
	
	int		m_nStart;
	int		m_nTotal;
	
public:
	CTGRankingDisplay();
	~CTGRankingDisplay();

	void	CreateSubControl ();
	virtual void Update ( int x, int y, BYTE LB, BYTE MB, BYTE RB, int nScroll, float fElapsedTime, BOOL bFirstControl );

public:
	void	RefreshTGRanking();
	void	RenderView();
};