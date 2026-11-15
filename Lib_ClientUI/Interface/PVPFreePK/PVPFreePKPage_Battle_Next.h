/////////////////////////////////////////////////////////////////////////////
//	FileName	: PVPFreePKPage_Battle_Next.h
//	Project		: Lib -- RanClientUI
//	Coder		: LG-7

#pragma once

#include "../Lib_Engine/GUInterface/UIGroup.h"
#include "../Lib_Client/G-Logic/_PVPFreePK/GLPVPFreePKClient.h"

class CBasicLineBox;
class CBasicTextBox;
class CBasicTextButton;
class CPVPFreePKPage_Battle_Next : public CUIGroup
{
private:
	enum
	{
		nMAX_LBOXA		= 2,
		nMAX_LBOXB		= 8,
		nMAX_TEXTMID	= 6,
		nMAX_TEXTMIDA	= 4,
	};

	enum { TEXTBUTTON = NO_ID + 1 };

private:
	DWORD				m_dwID;

private:
	CBasicLineBox*		m_pLBoxA_[nMAX_LBOXA];
	CBasicLineBox*		m_pLBoxB_[nMAX_LBOXB];
	CBasicTextBox*		m_pTextMid_[nMAX_TEXTMID];
	CBasicTextButton*	m_pTextButton;
	CBasicTextBox*		m_pTextMidA_[nMAX_TEXTMIDA];

public:
	CPVPFreePKPage_Battle_Next();
	virtual	~CPVPFreePKPage_Battle_Next();

public:
	void CreateSubControl();
	virtual	void Update(int x, int y, BYTE LB, BYTE MB, BYTE RB, int nScroll, float fElapsedTime, BOOL bFirstControl);
	virtual	void TranslateUIMessage(UIGUID ControlID, DWORD dwMsg);

private:
	CBasicTextBox* CreateStaticControl(char* szControlKeyword, CD3DFontPar* pFont, int nAlign, const UIGUID& cID = NO_ID);
	void DefaultPos();

public:
	void SetID(DWORD dwID) { m_dwID = dwID; }
};