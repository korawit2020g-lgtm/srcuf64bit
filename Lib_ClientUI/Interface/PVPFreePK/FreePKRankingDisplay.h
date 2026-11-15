/////////////////////////////////////////////////////////////////////////////
//	FileName	: FreePKRankingDisplay.h
//	Project		: Lib -- RanClientUI
//	Coder		: LG-7

#pragma once

#include "../Lib_Engine/GUInterface/UIGroup.h"
#include "../Lib_Client/G-Logic/GLGaeaClient.h"

class CBasicLineBox;
class CBasicTextBox;
class CFreePKRankingDisplay : public CUIGroup
{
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

public:
	CFreePKRankingDisplay();
	virtual ~CFreePKRankingDisplay();

public:
	void CreateSubControl();
	virtual HRESULT RestoreDeviceObjects(LPDIRECT3DDEVICEQ pd3dDevice);

private:
	CBasicTextBox* CreateStaticControl(char* szControlKeyword, CD3DFontPar* pFont, int nAlign, const UIGUID& cID = NO_ID);
	void DefaultPos();

public:
	void ResetAll();
	void SetFreePKRankingTitle(CString strTitle);
	void AddFreePKRanking(SFREE_PK_RANKING sFreePKRanking);
	void AddMyFreePKRanking(SFREE_PK_RANKING sFreePKRanking);
};