/////////////////////////////////////////////////////////////////////////////
//	FileName	: CWRankingDisplay.h
//	Project		: RanClientUILib
//	Coder		: LG-7

#pragma once
#include "UIWindowEx.h"

class CBasicLineBox;
class CBasicTextBox;
class CBasicTextButton;
class CCWRankingDisplaySlot;
class CCWRankingDisplaySlotSelf;

struct SCW_RANKING;
class CCWRankingDisplay : public CUIWindowEx
{
	enum
	{
		CW_RANKING_DISPLAY_SLOT_0 = ET_CONTROL_NEXT,
		CW_RANKING_DISPLAY_SLOT_1,
		CW_RANKING_DISPLAY_SLOT_2,
		CW_RANKING_DISPLAY_SLOT_3,
		CW_RANKING_DISPLAY_SLOT_4,
		CW_RANKING_DISPLAY_SLOT_5,
		CW_RANKING_DISPLAY_SLOT_6,
		CW_RANKING_DISPLAY_SLOT_7,
		CW_RANKING_DISPLAY_SLOT_8,
		CW_RANKING_DISPLAY_SLOT_9,
		CW_RANKING_DISPLAY_SLOT_OWN,
		BUTTON_RANK_PLAYER,
		BUTTON_RANK_PLAYER_RESU,
		BUTTON_RANK_CLUB,
	};

private:
	enum
	{
		nMAX_LBOX			= 6,
		nMAX_TEXT_TITLE2	= 3,
		nMAX_TEXT_RANK		= 11
	};

private:
	CBasicLineBox*	m_pLBox_[nMAX_LBOX];
	CBasicTextBox*	m_pText_Title1;
	CBasicTextBox*	m_pText_Title2_[nMAX_TEXT_TITLE2];
	CBasicTextBox*	m_pText_Rank_[nMAX_TEXT_RANK];
	CBasicTextBox*	m_pText_Name_[nMAX_TEXT_RANK];
	CBasicTextBox*	m_pText_KD_[nMAX_TEXT_RANK];

	CBasicTextButton*	m_pRankButtonPlayer;
	CBasicTextButton*	m_pRankButtonPlayerResu;
	CBasicTextButton*	m_pRankButtonClub;

	CUIControl*			m_pIconClass[10];
	CCWRankingDisplaySlot*		m_pSlot[10];
	CCWRankingDisplaySlotSelf*	m_pSlotSelf;
	CBasicTextBox*		m_pTextRank[10];


public:
	CCWRankingDisplay();
	virtual ~CCWRankingDisplay();

public:
	void CreateSubControl();
	virtual	void TranslateUIMessage ( UIGUID ControlID, DWORD dwMsg );

private:
	CBasicTextBox*		CreateStaticControl(char* szControlKeyword, CD3DFontPar* pFont, int nAlign, const UIGUID& cID = NO_ID);
	CBasicTextButton*	CreateTextButton23 ( const char* szButton, UIGUID ControlID, const char* szText );
	void DefaultPos();

public:
	void ResetAll();
	void SetCWRankingTitle(CString strTitle);
	void AddCWRanking(SCW_RANKING sCWRanking);
	void AddMyCWRanking(SCW_RANKING sCWRanking);
	void RefreshRanking();
	int	 GetCurrentTabPage();
};
