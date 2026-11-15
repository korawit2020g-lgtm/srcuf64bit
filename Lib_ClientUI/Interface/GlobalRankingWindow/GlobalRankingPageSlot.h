/////////////////////////////////////////////////////////////////////////////
//	FileName	: GlobalRankingPageSlot.h
//	Project		: RanClientUILib
//	Coder		: LG-7

#pragma once

#include "../Lib_Engine/GUInterface/UIGroup.h"
#include "DxGlobalStage.h"

class CBasicLineBox;
class CBasicTextBox;
class CGlobalRankingPageSlot : public CUIGroup
{
private:
	enum
	{
		DUMMY = NO_ID + 1,
		CLASS_DUMMY,
		SCHOOL_DUMMY,
		GUILD_DUMMY,
		MMR_DUMMY
	};

	/* 7-4-23, club ranking reworked - ufdev */
	enum { nMAX_TEXT = 9 };

	/* 8-7-23 MMR System - ufdev */
	enum { nMMRBadge = 8 };

private:
	int					m_nIndex1;
	int					m_nIndex2;
	BOOL				m_bGuild;
	int					m_nSize;
	BOOL				m_bHaveData;
	LPDIRECT3DDEVICEQ	m_pd3dDevice;

private:
	/* 7-4-23, club ranking reworked - ufdev */
	CBasicLineBox*	m_pLBoxA_[10];
	CBasicLineBox*	m_pLBoxB_[10];
	CUIControl*		m_pDummy;
	CBasicTextBox*	m_pText_[nMAX_TEXT];
	CUIControl*		m_pClassImage;
	CUIControl*		m_pSchoolImage;
	CUIControl*		m_pGuildImage;
	CUIControl*		m_pMMRImage;
	STOP_RANK_KILL	m_sTopKill;
	STOP_RANK_KILL_BR	m_sTopKillBr;
	STOP_RANK_KILL_SW	m_sTopKillSw;
	STOP_RANK_KILL_AR	m_sTopKillAr;
	STOP_RANK_KILL_SH	m_sTopKillSh;
	STOP_RANK_KILL_SC	m_sTopKillSc;	
	STOP_RANK_KILL_EX	m_sTopKillEx;

	STOP_RANK_KILL_AS	m_sTopKillAs;

	/* 7-3-23, pk resurrection - ufdev*/
	STOP_RANK_RESU	m_sTopResu;

	/* 8-7-23 MMR System - ufdev */
	STOP_RANK_MMR	m_sTopMMR;

	STOP_RANK_RICH	m_sTopRich;
	STOP_RANK_GUILD	m_sTopGuild;

public:
	CGlobalRankingPageSlot();
	virtual ~CGlobalRankingPageSlot();

public:
	void CreateSubControl(int nIndex1, int nIndex2, BOOL bGuild);
	virtual	void TranslateUIMessage(UIGUID ControlID, DWORD dwMsg);
	virtual HRESULT InitDeviceObjects(LPDIRECT3DDEVICEQ pd3dDevice);
	virtual HRESULT Render(LPDIRECT3DDEVICEQ pd3dDevice);

private:
	CBasicTextBox* CreateStaticControl(char* szControlKeyword, CD3DFontPar* pFont, int nAlign, const UIGUID& cID = NO_ID);
	void DefaultPos();

public:
	void RESET();
	void SetRankingKill(STOP_RANK_KILL sTopKill);
	void SetRankingKillBr(STOP_RANK_KILL_BR sTopKill);
	void SetRankingKillSw(STOP_RANK_KILL_SW sTopKill);
	void SetRankingKillAr(STOP_RANK_KILL_AR sTopKill);
	void SetRankingKillSh(STOP_RANK_KILL_SH sTopKill);
	void SetRankingKillSc(STOP_RANK_KILL_SC sTopKill);
	void SetRankingKillEx(STOP_RANK_KILL_EX sTopKill);

	void SetRankingKillAs(STOP_RANK_KILL_AS sTopKill);
	void SetRankingRich(STOP_RANK_RICH sTopRich);
	void SetRankingGuild(STOP_RANK_GUILD sTopGuild);

	/* 7-3-23, pk resurrection - ufdev*/
	void SetRankingResu(STOP_RANK_RESU sTopResu);

	/* 8-7-23 MMR System - ufdev */
	void SetRankingMMR(STOP_RANK_MMR sTopMMR);
	int RankCalculation ( WORD wMMR );

	BOOL IsHaveData() { return m_bHaveData; }
};