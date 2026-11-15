/////////////////////////////////////////////////////////////////////////////
//	FileName	: PVPFreePKPage_Info.h
//	Project		: Lib -- RanClientUI
//	Coder		: LG-7

#pragma once

#include "../Lib_Engine/GUInterface/UIGroup.h"
#include "../Lib_Client/G-Logic/_PVPFreePK/GLPVPFreePKClient.h"

class CBasicLineBox;
class CBasicTextBox;
class CPVPFreePKPage_Info : public CUIGroup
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
	CBasicTextBox*	m_pTextLeft;

public:
	CPVPFreePKPage_Info();
	virtual	~CPVPFreePKPage_Info();

public:
	void CreateSubControl();

private:
	CBasicTextBox* CreateStaticControl(char* szControlKeyword, CD3DFontPar* pFont, int nAlign, const UIGUID& cID = NO_ID);
	void DefaultPos();

public:
	void SetInfo(GLPVPFreePK* pFreePK);
};