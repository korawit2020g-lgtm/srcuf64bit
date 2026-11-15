#pragma	once

#include "./UIWindowEx.h"

#include "GLPVPTyrannyDefine.h"

class CBasicTextBox;
class CTWPRankingDisplaySlot;

class CTWPRankingDisplay : public CUIWindowEx
{
	enum
	{
		TW_PLAYER_RANKING_SLOT_0 = NO_ID + 1,
		TW_PLAYER_RANKING_SLOT_1,
		TW_PLAYER_RANKING_SLOT_2,
		TW_PLAYER_RANKING_SLOT_3,
		TW_PLAYER_RANKING_SLOT_4,
		TW_PLAYER_RANKING_SLOT_5,
		TW_PLAYER_RANKING_SLOT_6,
		TW_PLAYER_RANKING_SLOT_7,
		TW_PLAYER_RANKING_SLOT_8,
		TW_PLAYER_RANKING_SLOT_9,
		TW_PLAYER_RANKING_SLOT_OWN,
	};

private:
	CTWPRankingDisplaySlot*		m_pSlot[RANKING_NUM];
	CTWPRankingDisplaySlot*		m_pSlotOwn;
	
	int		m_nStart;
	int		m_nTotal;
	
public:
	CTWPRankingDisplay();
	~CTWPRankingDisplay();

	void	CreateSubControl ();
	virtual void Update ( int x, int y, BYTE LB, BYTE MB, BYTE RB, int nScroll, float fElapsedTime, BOOL bFirstControl );

public:
	void	RefreshTWPRanking();
	void	RenderView();
};