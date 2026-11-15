/////////////////////////////////////////////////////////////////////////////
//	FileName	: PVPFreePKPage_Reward.cpp
//	Project		: Lib -- RanClientUI
//	Coder		: LG-7

#include "stdafx.h"
#include "PVPFreePKPage_Reward.h"
#include "PVPFreePKPage.h"

#include "../CompetitionWindow.h"
#include "../BasicLineBox.h"
#include "../BasicTextButton.h"
#include "../InnerInterface.h"
#include "../GameTextControl.h"
#include "../ItemImage.h"

#include "../Lib_Engine/DxCommon/DxFontMan.h"
#include "../BasicTextBox.h"
#include "../Lib_Client/G-Logic/GLItemMan.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

CPVPFreePKPage_Reward::CPVPFreePKPage_Reward()
	: m_sFreePK(GLPVPFreePK())
	
	, m_pTextMid(NULL)
	, m_pTextButton(NULL)
{
	memset(m_pLBoxA_,		NULL, sizeof(m_pLBoxA_));
	memset(m_pLBoxB_,		NULL, sizeof(m_pLBoxB_));
	memset(m_pTextLeft_,	NULL, sizeof(m_pTextLeft_));
	memset(m_pItemImage_,	NULL, sizeof(m_pItemImage_));
}

CPVPFreePKPage_Reward::~CPVPFreePKPage_Reward()
{
}

void CPVPFreePKPage_Reward::CreateSubControl()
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

	m_pTextMid = CreateStaticControl("BASIC_WINDOW", pFont9, nAlignMid);

	for (int i = 0; i < FREE_PK_MAX_RANK; i++)
	{
		m_pTextLeft_[i] = CreateStaticControl("BASIC_WINDOW", pFont9, nAlignLeft);

		m_pItemImage_[i] = new CItemImage;
		m_pItemImage_[i]->CreateSub(this, "ITEM_GARBAGE_ITEM_SLOT", UI_FLAG_DEFAULT, ITEM_IMAGE_0 + i);
		m_pItemImage_[i]->CreateSubControl();
		RegisterControl(m_pItemImage_[i]);
	}

	m_pTextButton = new CBasicTextButton;
	m_pTextButton->CreateSub(this, "BASIC_TEXT_BUTTON22", UI_FLAG_XSIZE, TEXTBUTTON);
	m_pTextButton->CreateBaseButton("BASIC_TEXT_BUTTON22", CBasicTextButton::SIZE22, CBasicButton::CLICK_FLIP, NULL);
	RegisterControl(m_pTextButton);

	DefaultPos();

	m_pTextMid->SetOneLineText((char*)ID2GAMEWORD("PVP_FREE_PK_TEXTMID", 1));
	m_pTextButton->SetOneLineText((char*)ID2GAMEWORD("PVP_FREE_PK_TEXTBUTTON", 1));
}

void CPVPFreePKPage_Reward::TranslateUIMessage(UIGUID ControlID, DWORD dwMsg)
{
	switch (ControlID)
	{
	case TEXTBUTTON:
	{
		if (CHECK_MOUSEIN_LBUPLIKE(dwMsg))
		{
			CInnerInterface::GetInstance().GetCompetitionWindow()->GetPVPFreePKPage()->SetRewardInfoOpen(FALSE);
		}
	}
	break;
	}

	if (ITEM_IMAGE_0 <= ControlID && ControlID < ITEM_IMAGE_END)
	{
		int nIndex = ControlID - ITEM_IMAGE_0;

		if (CHECK_MOUSE_IN(dwMsg))
		{
			SITEM* pItem = GLItemMan::GetInstance().GetItem(m_sFreePK.m_sReward_[nIndex]);
			if (pItem)
			{
				SITEMCUSTOM sItemCustom;
				sItemCustom.sNativeID = pItem->sBasicOp.sNativeID;

				CInnerInterface::GetInstance().SHOW_ITEM_INFO(sItemCustom, FALSE, FALSE, FALSE, USHRT_MAX, USHRT_MAX);
			}
		}
	}
}

CBasicTextBox* CPVPFreePKPage_Reward::CreateStaticControl(char* szControlKeyword, CD3DFontPar* pFont, int nAlign, const UIGUID& cID)
{
	CBasicTextBox* pStaticText = new CBasicTextBox;
	pStaticText->CreateSub(this, szControlKeyword, UI_FLAG_DEFAULT, cID);
	pStaticText->SetFont(pFont);
	pStaticText->SetTextAlign(nAlign);
	RegisterControl(pStaticText);

	return pStaticText;
}

void CPVPFreePKPage_Reward::DefaultPos()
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
				236.0f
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

	// m_pTextLeft_
	{
		// m_pTextLeft_[0]
		{
			RcOLD = m_pTextLeft_[0]->GetLocalPos();
			RcNEW = UIRECT(
				m_pLBoxA_[0]->GetLocalPos().left + 8.0f,
				m_pLBoxA_[0]->GetLocalPos().bottom + 3.0f,
				(m_pLBoxA_[0]->GetLocalPos().sizeX / 2) - 20.0f,
				35.0f
			);
			m_pTextLeft_[0]->AlignSubControl(RcOLD, RcNEW);
			m_pTextLeft_[0]->SetLocalPos(RcNEW);
		}

		// m_pTextLeft_
		for (int i = 1; i < 5; i++)
		{
			RcOLD = m_pTextLeft_[i]->GetLocalPos();
			RcNEW = UIRECT(
				m_pTextLeft_[i - 1]->GetLocalPos().left,
				m_pTextLeft_[i - 1]->GetLocalPos().bottom + 2.0f,
				m_pTextLeft_[i - 1]->GetLocalPos().sizeX,
				m_pTextLeft_[i - 1]->GetLocalPos().sizeY
			);
			m_pTextLeft_[i]->AlignSubControl(RcOLD, RcNEW);
			m_pTextLeft_[i]->SetLocalPos(RcNEW);
		}

		// m_pTextLeft_[5]
		{
			RcOLD = m_pTextLeft_[5]->GetLocalPos();
			RcNEW = UIRECT(
				m_pLBoxA_[0]->GetLocalPos().left + (m_pLBoxA_[0]->GetLocalPos().sizeX / 2),
				m_pTextLeft_[0]->GetLocalPos().top,
				m_pTextLeft_[0]->GetLocalPos().sizeX,
				m_pTextLeft_[0]->GetLocalPos().sizeY
			);
			m_pTextLeft_[5]->AlignSubControl(RcOLD, RcNEW);
			m_pTextLeft_[5]->SetLocalPos(RcNEW);
		}

		// m_pTextLeft_
		for (int i = 6; i < FREE_PK_MAX_RANK; i++)
		{
			RcOLD = m_pTextLeft_[i]->GetLocalPos();
			RcNEW = UIRECT(
				m_pTextLeft_[i - 1]->GetLocalPos().left,
				m_pTextLeft_[i - 1]->GetLocalPos().bottom + 2.0f,
				m_pTextLeft_[i - 1]->GetLocalPos().sizeX,
				m_pTextLeft_[i - 1]->GetLocalPos().sizeY
			);
			m_pTextLeft_[i]->AlignSubControl(RcOLD, RcNEW);
			m_pTextLeft_[i]->SetLocalPos(RcNEW);
		}
	}

	// m_pItemImage_
	for (int i = 0; i < FREE_PK_MAX_RANK; i++)
	{
		RcOLD = m_pItemImage_[i]->GetLocalPos();
		RcNEW = UIRECT(
			m_pTextLeft_[i]->GetLocalPos().left + 70.0f,
			m_pTextLeft_[i]->GetLocalPos().top,
			RcOLD.sizeX,
			RcOLD.sizeY
		);
		m_pItemImage_[i]->AlignSubControl(RcOLD, RcNEW);
		m_pItemImage_[i]->SetLocalPos(RcNEW);
		m_pItemImage_[i]->SetGlobalPos(RcNEW);
	}

	// m_pTextButton
	{
		RcOLD = m_pTextButton->GetLocalPos();
		RcNEW = UIRECT(
			m_pLBoxB_[1]->GetLocalPos().left + 5.0f,
			m_pLBoxB_[1]->GetLocalPos().bottom - 5.0f - RcOLD.sizeY,
			m_pLBoxB_[1]->GetLocalPos().sizeX - 10.0f,
			RcOLD.sizeY
		);
		m_pTextButton->AlignSubControl(RcOLD, RcNEW);
		m_pTextButton->SetLocalPos(RcNEW);
		m_pTextButton->SetGlobalPos(RcNEW);
	}

	SetLocalPos(m_pLBoxB_[1]->GetLocalPos());
}

void CPVPFreePKPage_Reward::SetInfo(GLPVPFreePK* pFreePK)
{
	m_sFreePK = GLPVPFreePK();

	if (!pFreePK) return;

	m_sFreePK = *pFreePK;

	for (int i = 0; i < FREE_PK_MAX_RANK; i++)
	{
		m_pTextLeft_[i]->ClearText();
		m_pItemImage_[i]->ResetItem();
	}

	CString strTemp;

	for (int i = 0; i < FREE_PK_MAX_RANK; i++)
	{
		strTemp.Format((char*)ID2GAMEWORD("PVP_FREE_PK_TEXTLEFT", 7), (i + 1));
		m_pTextLeft_[i]->SetOneLineText(strTemp);

		SITEM* pItemData = GLItemMan::GetInstance().GetItem(m_sFreePK.m_sReward_[i]);
		if (pItemData) m_pItemImage_[i]->SetItem(pItemData->sBasicOp.sICONID, pItemData->GetInventoryFile());
	}
}