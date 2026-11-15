/////////////////////////////////////////////////////////////////////////////
//	FileName	: PVPFreePKPage_Reward.h
//	Project		: Lib -- RanClientUI
//	Coder		: LG-7

#pragma once

#include "../Lib_Engine/GUInterface/UIGroup.h"
#include "../Lib_Client/G-Logic/_PVPFreePK/GLPVPFreePKClient.h"

class CBasicLineBox;
class CBasicTextBox;
class CItemImage;
class CBasicTextButton;
class CPVPFreePKPage_Reward : public CUIGroup
{
private:
	enum
	{
		nMAX_LBOXA = 1,
		nMAX_LBOXB = 2,
	};

	enum
	{
		ITEM_IMAGE_0 = NO_ID + 1,
		ITEM_IMAGE_END = ITEM_IMAGE_0 + FREE_PK_MAX_RANK,

		TEXTBUTTON
	};

private:
	GLPVPFreePK			m_sFreePK;

private:
	CBasicLineBox*		m_pLBoxA_[nMAX_LBOXA];
	CBasicLineBox*		m_pLBoxB_[nMAX_LBOXB];
	CBasicTextBox*		m_pTextMid;
	CBasicTextBox*		m_pTextLeft_[FREE_PK_MAX_RANK];
	CItemImage*			m_pItemImage_[FREE_PK_MAX_RANK];
	CBasicTextButton*	m_pTextButton;

public:
	CPVPFreePKPage_Reward();
	virtual	~CPVPFreePKPage_Reward();

public:
	void CreateSubControl();
	virtual	void TranslateUIMessage(UIGUID ControlID, DWORD dwMsg);

private:
	CBasicTextBox* CreateStaticControl(char* szControlKeyword, CD3DFontPar* pFont, int nAlign, const UIGUID& cID = NO_ID);
	void DefaultPos();

public:
	void SetInfo(GLPVPFreePK* pFreePK);
};