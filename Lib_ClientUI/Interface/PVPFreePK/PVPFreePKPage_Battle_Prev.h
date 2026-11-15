/////////////////////////////////////////////////////////////////////////////
//	FileName	: PVPFreePKPage_Battle_Prev.h
//	Project		: Lib -- RanClientUI
//	Coder		: LG-7

#pragma once

#include "../Lib_Engine/GUInterface/UIGroup.h"
#include "../Lib_Client/G-Logic/_PVPFreePK/GLPVPFreePKClient.h"

class CBasicLineBox;
class CBasicTextBox;
class CPVPFreePKPage_Battle_Prev : public CUIGroup
{
private:
	enum
	{
		nMAX_LBOXA = 1,
		nMAX_LBOXB = 2,
	};

private:
	CBasicLineBox*	m_pLBoxA_[nMAX_LBOXA];
	CBasicLineBox*	m_pLBoxB_[nMAX_LBOXB];
	CBasicTextBox*	m_pTextMid;

public:
	CPVPFreePKPage_Battle_Prev();
	virtual	~CPVPFreePKPage_Battle_Prev();

public:
	void CreateSubControl();

private:
	CBasicTextBox* CreateStaticControl(char* szControlKeyword, CD3DFontPar* pFont, int nAlign, const UIGUID& cID = NO_ID);
	void DefaultPos();
};