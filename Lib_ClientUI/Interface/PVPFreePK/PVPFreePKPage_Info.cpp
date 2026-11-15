/////////////////////////////////////////////////////////////////////////////
//	FileName	: PVPFreePKPage_Info.cpp
//	Project		: Lib -- RanClientUI
//	Coder		: LG-7

#include "stdafx.h"
#include "PVPFreePKPage_Info.h"

#include "../BasicLineBox.h"
#include "../GameTextControl.h"

#include "../Lib_Engine/DxCommon/DxFontMan.h"
#include "../BasicTextBox.h"

CPVPFreePKPage_Info::CPVPFreePKPage_Info()
	: m_pTextMid(NULL)
	, m_pTextLeft(NULL)
{
	memset(m_pLBoxA_, NULL, sizeof(m_pLBoxA_));
	memset(m_pLBoxB_, NULL, sizeof(m_pLBoxB_));
}

CPVPFreePKPage_Info::~CPVPFreePKPage_Info()
{
}

void CPVPFreePKPage_Info::CreateSubControl()
{
	for (int i = 0; i < nMAX_LBOXA; i++)
	{
		m_pLBoxA_[i] = new CBasicLineBox;
		m_pLBoxA_[i]->CreateSub(this, "BASIC_LINE_BOX_QUEST_LIST", UI_FLAG_XSIZE | UI_FLAG_YSIZE);
		m_pLBoxA_[i]->CreateBaseBoxQuestList("BASIC_LINE_BOX_QUEST_LIST");
		RegisterControl(m_pLBoxA_[i]);
	}

	for (int i = 0; i < nMAX_LBOXB; i++)
	{
		m_pLBoxB_[i] = new CBasicLineBox;
		m_pLBoxB_[i]->CreateSub(this, "BASIC_LINE_BOX_WHITE", UI_FLAG_XSIZE | UI_FLAG_YSIZE);
		m_pLBoxB_[i]->CreateBaseBoxWhiteBlankBody("BASIC_LINE_BOX_WHITE");
		RegisterControl(m_pLBoxB_[i]);
	}

	CD3DFontPar* pFont9		= DxFontMan::GetInstance().LoadDxFont(_DEFAULT_FONT, 9, _DEFAULT_FONT_SHADOW_FLAG);
	const int nAlignMid		= TEXT_ALIGN_CENTER_X	| TEXT_ALIGN_CENTER_Y;
	const int nAlignLeft	= TEXT_ALIGN_LEFT		| TEXT_ALIGN_CENTER_Y;

	m_pTextMid	= CreateStaticControl("BASIC_WINDOW", pFont9, nAlignMid);
	m_pTextLeft	= CreateStaticControl("BASIC_WINDOW", pFont9, nAlignLeft);

	DefaultPos();

	m_pTextMid->SetOneLineText((char*)ID2GAMEWORD("PVP_FREE_PK_TEXTMID", 0));
}

CBasicTextBox* CPVPFreePKPage_Info::CreateStaticControl(char* szControlKeyword, CD3DFontPar* pFont, int nAlign, const UIGUID& cID)
{
	CBasicTextBox* pStaticText = new CBasicTextBox;
	pStaticText->CreateSub(this, szControlKeyword, UI_FLAG_DEFAULT, cID);
	pStaticText->SetFont(pFont);
	pStaticText->SetTextAlign(nAlign);
	RegisterControl(pStaticText);

	return pStaticText;
}

void CPVPFreePKPage_Info::DefaultPos()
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
				238.0f,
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
				127.0f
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

	// m_pTextLeft
	{
		RcOLD = m_pTextLeft->GetLocalPos();
		RcNEW = UIRECT(
			m_pLBoxB_[1]->GetLocalPos().left + 8.0f,
			m_pLBoxA_[0]->GetLocalPos().bottom + 3.0f,
			m_pLBoxA_[0]->GetLocalPos().sizeX - 16.0f,
			m_pLBoxB_[1]->GetLocalPos().bottom - m_pLBoxA_[0]->GetLocalPos().bottom - 6.0f
		);
		m_pTextLeft->AlignSubControl(RcOLD, RcNEW);
		m_pTextLeft->SetLocalPos(RcNEW);
	}

	SetLocalPos(m_pLBoxB_[1]->GetLocalPos());
}

void CPVPFreePKPage_Info::SetInfo(GLPVPFreePK* pFreePK)
{
	m_pTextLeft->ClearText();
	m_pTextLeft->AddOneLineText((char*)ID2GAMEWORD("PVP_FREE_PK_TEXTLEFT", 1));
	m_pTextLeft->AddOneLineText((char*)ID2GAMEWORD("PVP_FREE_PK_TEXTLEFT", 2));
	m_pTextLeft->AddOneLineText((char*)ID2GAMEWORD("PVP_FREE_PK_TEXTLEFT", 3));

	if (!pFreePK) return;

	CString strTemp;
	strTemp.Format((char*)ID2GAMEWORD("PVP_FREE_PK_TEXTLEFT", 4), pFreePK->m_wLevelReq_Min);
	m_pTextLeft->AddOneLineText(strTemp);

	strTemp.Format((char*)ID2GAMEWORD("PVP_FREE_PK_TEXTLEFT", 5), pFreePK->m_wLevelReq_Max);
	m_pTextLeft->AddOneLineText(strTemp);

	strTemp.Format((char*)ID2GAMEWORD("PVP_FREE_PK_TEXTLEFT", 6), (pFreePK->m_wBattleTime / 60));
	m_pTextLeft->AddOneLineText(strTemp);
}