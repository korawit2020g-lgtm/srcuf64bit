/////////////////////////////////////////////////////////////////////////////
//	FileName	: PVPFreePKPage_Battle_Prev.cpp
//	Project		: Lib -- RanClientUI
//	Coder		: LG-7

#include "stdafx.h"
#include "PVPFreePKPage_Battle_Prev.h"

#include "../BasicLineBox.h"
#include "../GameTextControl.h"

#include "../Lib_Engine/DxCommon/DxFontMan.h"
#include "../BasicTextBox.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

CPVPFreePKPage_Battle_Prev::CPVPFreePKPage_Battle_Prev()
	: m_pTextMid(NULL)
{
	memset(m_pLBoxA_, NULL, sizeof(m_pLBoxA_));
	memset(m_pLBoxB_, NULL, sizeof(m_pLBoxB_));
}

CPVPFreePKPage_Battle_Prev::~CPVPFreePKPage_Battle_Prev()
{
}

void CPVPFreePKPage_Battle_Prev::CreateSubControl()
{
	for (int i = 0; i < nMAX_LBOXA; i++)
	{
		m_pLBoxA_[i] = new CBasicLineBox;
		m_pLBoxA_[i]->CreateSub(this, "BASIC_LINE_BOX_QUEST_LIST", UI_FLAG_XSIZE | UI_FLAG_YSIZE);
		m_pLBoxA_[i]->CreateBaseBoxQuestList("BASIC_WINDOW");
		RegisterControl(m_pLBoxA_[i]);
	}

	for (int i = 0; i < nMAX_LBOXB; i++)
	{
		m_pLBoxB_[i] = new CBasicLineBox;
		m_pLBoxB_[i]->CreateSub(this, "BASIC_LINE_BOX_WHITE", UI_FLAG_XSIZE | UI_FLAG_YSIZE);
		m_pLBoxB_[i]->CreateBaseBoxWhiteBlankBody("BASIC_LINE_BOX_WHITE");
		RegisterControl(m_pLBoxB_[i]);
	}

	CD3DFontPar* pFont9 = DxFontMan::GetInstance().LoadDxFont(_DEFAULT_FONT, 9, _DEFAULT_FONT_SHADOW_FLAG);
	const int nAlignMid = TEXT_ALIGN_CENTER_X | TEXT_ALIGN_CENTER_Y;

	m_pTextMid = CreateStaticControl("BASIC_WINDOW", pFont9, nAlignMid);

	DefaultPos();

	m_pTextMid->SetOneLineText((char*)ID2GAMEWORD("PVP_FREE_PK_TEXTMID", 3));
}

CBasicTextBox* CPVPFreePKPage_Battle_Prev::CreateStaticControl(char* szControlKeyword, CD3DFontPar* pFont, int nAlign, const UIGUID& cID)
{
	CBasicTextBox* pStaticText = new CBasicTextBox;
	pStaticText->CreateSub(this, szControlKeyword, UI_FLAG_DEFAULT, cID);
	pStaticText->SetFont(pFont);
	pStaticText->SetTextAlign(nAlign);
	RegisterControl(pStaticText);

	return pStaticText;
}

void CPVPFreePKPage_Battle_Prev::DefaultPos()
{
	UIRECT RcOLD;
	UIRECT RcNEW;

	// m_pLBoxA_
	{
		// m_pLBoxA_[0]
		{
			RcOLD = m_pLBoxA_[0]->GetLocalPos();
			RcNEW = UIRECT(
				0.0f,
				0.0f,
				503.0f,
				20.0f
			);
			m_pLBoxA_[0]->AlignSubControl(RcOLD, RcNEW);
			m_pLBoxA_[0]->SetLocalPos(RcNEW);
			m_pLBoxA_[0]->SetGlobalPos(RcNEW);
		}
	}

	// m_pLBoxB_
	{
		// m_pLBoxB_[0]
		{
			RcOLD = m_pLBoxB_[0]->GetLocalPos();
			RcNEW = m_pLBoxA_[0]->GetLocalPos();
			m_pLBoxB_[0]->AlignSubControl(RcOLD, RcNEW);
			m_pLBoxB_[0]->SetLocalPos(RcNEW);
			m_pLBoxB_[0]->SetGlobalPos(RcNEW);
		}

		// m_pLBoxB_[1]
		{
			RcOLD = m_pLBoxB_[1]->GetLocalPos();
			RcNEW = UIRECT(
				m_pLBoxB_[0]->GetLocalPos().left,
				m_pLBoxB_[0]->GetLocalPos().top,
				m_pLBoxB_[0]->GetLocalPos().sizeX,
				89.0f
			);
			m_pLBoxB_[1]->AlignSubControl(RcOLD, RcNEW);
			m_pLBoxB_[1]->SetLocalPos(RcNEW);
			m_pLBoxB_[1]->SetGlobalPos(RcNEW);
		}
	}

	// m_pTextMid
	{
		RcOLD = m_pTextMid->GetLocalPos();
		RcNEW = m_pLBoxA_[0]->GetLocalPos();
		m_pTextMid->AlignSubControl(RcOLD, RcNEW);
		m_pTextMid->SetLocalPos(RcNEW);
	}

	SetLocalPos(m_pLBoxB_[1]->GetLocalPos());
}