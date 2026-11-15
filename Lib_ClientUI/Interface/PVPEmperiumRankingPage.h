#pragma	once

#include "../../Lib_Engine/GUInterface/UIGroup.h"

class CPVPEmperiumRankingPageSlot;
class CBasicScrollBarEx;
class CBasicTextBox;

class CPVPEmperiumRankingPage : public CUIGroup
{
private:
	enum
	{
		EMPERIUM_RANKING_PAGE_SCROLLBAR = NO_ID + 1,
	};

	enum
	{
		EMPERIUM_RANKING_PAGE_MAX_SLOT = 10,
	};

public:
	CPVPEmperiumRankingPage ();
	virtual	~CPVPEmperiumRankingPage ();

public:
	void	CreateSubControl ( int nType );
	CBasicTextBox*	CreateUITextBox( const char* szControl, CD3DFontPar* pFont, int nTextAlign );

public:
	CBasicTextBox*	m_pTextRank;
	CBasicTextBox*	m_pTextSchool;
	CBasicTextBox*	m_pTextGuild;
	CBasicTextBox*	m_pTextClass;
	CBasicTextBox*	m_pTextName;
	CBasicTextBox*	m_pTextDamage;
	CBasicTextBox*	m_pTextHeal;
	CBasicTextBox*	m_pTextKill;
	CBasicTextBox*	m_pTextDeath;
	CBasicTextBox*	m_pTextResu;
	CBasicTextBox*	m_pTextScore;
	CBasicTextBox*	m_pTextPoint;

	CPVPEmperiumRankingPageSlot*		m_pSlotRank[EMPERIUM_RANKING_PAGE_MAX_SLOT];
	CPVPEmperiumRankingPageSlot*		m_pSlotRankSelf;
	CBasicScrollBarEx*				m_pScrollBar;

public:
	int		m_nType;
	int		m_nStart;
	int		m_nTotal;

public:
	virtual void Update ( int x, int y, BYTE LB, BYTE MB, BYTE RB, int nScroll, float fElapsedTime, BOOL bFirstControl );

public:
	void	RefreshRanking();
	void	RenderView();

};