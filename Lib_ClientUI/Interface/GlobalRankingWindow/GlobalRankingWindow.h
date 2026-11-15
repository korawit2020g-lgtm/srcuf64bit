/////////////////////////////////////////////////////////////////////////////
//	FileName	: GlobalRankingWindow.h
//	Project		: RanClientUILib
//	Coder		: LG-7

#pragma once

#include "../UIWindowEx.h"
#include "../DxGlobalStage.h"

class CBasicTextButton;
class CGlobalRankingPage;
class CGlobalRankingWindow : public CUIWindowEx
{
private:
	enum
	{
		BUTTON_TAB_0	= ET_CONTROL_NEXT,
		BUTTON_TAB_END	= BUTTON_TAB_0 + 11,
	};

private:
	BOOL m_bDelay;

private:
	/* 7-3-23, pk resurrection - ufdev*/
	CBasicTextButton*	m_pButtonTab_[11];
	CUIControl*			m_pWhiteBG;
	/* 7-3-23, pk resurrection - ufdev*/
	CGlobalRankingPage*	m_pPage_[11];

public:
	CGlobalRankingWindow();
	virtual ~CGlobalRankingWindow();

public:
	void CreateSubControl();
	virtual	void Update(int x, int y, BYTE LB, BYTE MB, BYTE RB, int nScroll, float fElapsedTime, BOOL bFirstControl);
	virtual	void TranslateUIMessage(UIGUID ControlID, DWORD dwMsg);

private:
	void DefaultPos();
	void SetPage(int nIndex);

public:
	void RESET();
	void SetRankingKill(WORD wPart, STOP_RANK_KILL sTopKill, int nIndex);
	void SetRankingKillBr(WORD wPart, STOP_RANK_KILL_BR sTopKill, int nIndex);
	void SetRankingKillSw(WORD wPart, STOP_RANK_KILL_SW sTopKill, int nIndex);
	void SetRankingKillAr(WORD wPart, STOP_RANK_KILL_AR sTopKill, int nIndex);
	void SetRankingKillSh(WORD wPart, STOP_RANK_KILL_SH sTopKill, int nIndex);
	void SetRankingKillSc(WORD wPart, STOP_RANK_KILL_SC sTopKill, int nIndex);	
	void SetRankingKillEx(WORD wPart, STOP_RANK_KILL_EX sTopKill, int nIndex);
	void SetRankingKillAs(WORD wPart, STOP_RANK_KILL_AS sTopKill, int nIndex);
	void SetRankingRich(WORD wPart, STOP_RANK_RICH sTopRich, int nIndex);
	void SetRankingGuild(WORD wPart, STOP_RANK_GUILD sTopGuild, int nIndex);

	/* 7-3-23, pk resurrection - ufdev*/
	void SetRankingResu(WORD wPart, STOP_RANK_RESU sTopResu, int nIndex);

	/* 8-7-23 MMR System - ufdev */
	void SetRankingMMR(WORD wPart, STOP_RANK_MMR sTopMMR, int nIndex);

	void SetDelay(BOOL bDelay) { m_bDelay = bDelay; }
};