/////////////////////////////////////////////////////////////////////////////
//	FileName	: PVPFreePKPage.cpp
//	Project		: Lib -- RanClientUI
//	Coder		: LG-7

#include "stdafx.h"
#include "PVPFreePKPage.h"
#include "PVPFreePKPage_Battle_Next.h"
#include "PVPFreePKPage_Battle_Prev.h"
#include "PVPFreePKPage_Info.h"
#include "PVPFreePKPage_Reward.h"

#include "../BasicLineBox.h"
#include "../BasicComboBox.h"
#include "../BasicTextButton.h"
#include "../BasicComboBoxRollOver.h"
#include "../GameTextControl.h"
#include "../UITextControl.h"

#include "../Lib_Engine/DxCommon/DxFontMan.h"
#include "../BasicTextBox.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

CPVPFreePKPage::CPVPFreePKPage()
	: m_RollOverID(NO_ID)
	, m_bFirstLBUP(FALSE)
	, m_pd3dDevice(NULL)
	
	, m_pTextMid(NULL)
	, m_pComboBox(NULL)
	, m_pTextLeft(NULL)
	, m_pMapImage(NULL)
	, m_pPage_Next(NULL)
	, m_pPage_Prev(NULL)
	, m_pPage_Info(NULL)
	, m_pTextButton(NULL)
	, m_pPage_Reward(NULL)
	, m_pComboBoxRollOver(NULL)
{
	memset(m_pLBoxA_, NULL, sizeof(m_pLBoxA_));
	memset(m_pLBoxB_, NULL, sizeof(m_pLBoxB_));
}

CPVPFreePKPage::~CPVPFreePKPage()
{
}

void CPVPFreePKPage::CreateSubControl()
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
		m_pLBoxB_[i]->CreateBaseBoxWhiteBlankBody("BASIC_WINDOW");
		RegisterControl(m_pLBoxB_[i]);
	}

	CD3DFontPar* pFont9		= DxFontMan::GetInstance().LoadDxFont(_DEFAULT_FONT, 9, _DEFAULT_FONT_SHADOW_FLAG);
	const int nAlignMid		= TEXT_ALIGN_CENTER_X	| TEXT_ALIGN_CENTER_Y;
	const int nAlignLeft	= TEXT_ALIGN_LEFT		| TEXT_ALIGN_CENTER_Y;

	m_pTextMid = CreateStaticControl("BASIC_WINDOW", pFont9, nAlignMid);

	m_pComboBox = new CBasicComboBox;
	m_pComboBox->CreateSub(this, "BASIC_COMBOBOX", UI_FLAG_XSIZE, COMBOBOX);
	m_pComboBox->CreateBaseComboBox("CONFT_MODAL_USABLEHP_COMBO_OPEN");
	RegisterControl(m_pComboBox);

	m_pTextLeft = CreateStaticControl("BASIC_WINDOW", pFont9, nAlignLeft);

	m_pMapImage = new CUIControl;
	m_pMapImage->CreateSub(this, "FREE_PK_MAP_IMAGE", UI_FLAG_DEFAULT);
	RegisterControl(m_pMapImage);

	m_pPage_Next = new CPVPFreePKPage_Battle_Next;
	m_pPage_Next->CreateSub(this, "BASIC_WINDOW", UI_FLAG_DEFAULT);
	m_pPage_Next->CreateSubControl();
	RegisterControl(m_pPage_Next);

	m_pPage_Prev = new CPVPFreePKPage_Battle_Prev;
	m_pPage_Prev->CreateSub(this, "BASIC_WINDOW", UI_FLAG_DEFAULT);
	m_pPage_Prev->CreateSubControl();
	RegisterControl(m_pPage_Prev);

	m_pPage_Info = new CPVPFreePKPage_Info;
	m_pPage_Info->CreateSub(this, "BASIC_WINDOW", UI_FLAG_DEFAULT);
	m_pPage_Info->CreateSubControl();
	RegisterControl(m_pPage_Info);

	m_pTextButton = new CBasicTextButton;
	m_pTextButton->CreateSub(this, "BASIC_TEXT_BUTTON22", UI_FLAG_XSIZE, TEXTBUTTON);
	m_pTextButton->CreateBaseButton("BASIC_TEXT_BUTTON22", CBasicTextButton::SIZE22, CBasicButton::CLICK_FLIP, NULL);
	RegisterControl(m_pTextButton);

	m_pPage_Reward = new CPVPFreePKPage_Reward;
	m_pPage_Reward->CreateSub(this, "BASIC_WINDOW", UI_FLAG_DEFAULT);
	m_pPage_Reward->CreateSubControl();
	m_pPage_Reward->SetVisibleSingle(FALSE);
	RegisterControl(m_pPage_Reward);

	m_pComboBoxRollOver = new CBasicComboBoxRollOver;
	m_pComboBoxRollOver->CreateSub(this, "BASIC_COMBOBOX_ROLLOVER", UI_FLAG_XSIZE | UI_FLAG_YSIZE, COMBOBOX_ROLLOVER);
	m_pComboBoxRollOver->CreateBaseComboBoxRollOver("CONFT_MODAL_USABLEHP_COMBO_ROLLOVER");
	m_pComboBoxRollOver->SetVisibleSingle(FALSE);
	RegisterControl(m_pComboBoxRollOver);

	DefaultPos();

	m_pTextMid->SetOneLineText((char*)ID2GAMEWORD("COMPETITION_BUTTON", 3), NS_UITEXTCOLOR::ORANGE);
	m_pTextLeft->SetOneLineText((char*)ID2GAMEWORD("PVP_FREE_PK_TEXTLEFT", 0));
	m_pTextButton->SetOneLineText((char*)ID2GAMEWORD("PVP_FREE_PK_TEXTBUTTON", 0));
}

void CPVPFreePKPage::Update(int x, int y, BYTE LB, BYTE MB, BYTE RB, int nScroll, float fElapsedTime, BOOL bFirstControl)
{
	if (m_RollOverID == NO_ID)
	{
		CUIGroup::Update(x, y, LB, MB, RB, nScroll, fElapsedTime, bFirstControl);
	}
	else
	{
		ResetMessageEx();

		CUIControl::Update(x, y, LB, MB, RB, nScroll, fElapsedTime, bFirstControl);

		CUIControl* pControl = m_ControlContainer.FindControl(m_RollOverID);
		if (!pControl)
		{
			GASSERT(0 && "심각한 오류, 노드가 널입니다.");
			return;
		}

		pControl->Update(x, y, LB, MB, RB, nScroll, fElapsedTime, bFirstControl);

		DWORD dwControlMsg = pControl->GetMessageEx();
		NS_UIDEBUGSET::BlockBegin();
		if (dwControlMsg) TranslateUIMessage(m_RollOverID, dwControlMsg);
		NS_UIDEBUGSET::BlockEnd();

		if (!(dwControlMsg & UI_MSG_COMBOBOX_ROLLOVER_SCROLL))
		{
			DWORD dwMsg = GetMessageEx();
			if (dwMsg & UIMSG_LB_UP)
			{
				if (!m_bFirstLBUP)
				{
					m_RollOverID = NO_ID;
					pControl->SetVisibleSingle(FALSE);
				}

				m_bFirstLBUP = FALSE;
			}
		}
	}
}

void CPVPFreePKPage::TranslateUIMessage(UIGUID ControlID, DWORD dwMsg)
{
	switch (ControlID)
	{
	case COMBOBOX:
	{
		if (CHECK_MOUSE_IN_LBDOWNLIKE(dwMsg))
		{
			m_pComboBoxRollOver->SetVisibleSingle(TRUE);

			m_RollOverID = COMBOBOX_ROLLOVER;
			m_bFirstLBUP = TRUE;
		}
	}
	break;

	case TEXTBUTTON:
	{
		if (CHECK_MOUSEIN_LBUPLIKE(dwMsg))
		{
			if (!m_pPage_Reward->IsVisible())
				SetRewardInfoOpen(TRUE);
		}
	}
	break;

	case COMBOBOX_ROLLOVER:
	{
		if (dwMsg & UI_MSG_COMBOBOX_ROLLOVER_SCROLL)
		{
			DWORD dwMsg = GetMessageEx();
			dwMsg &= ~UI_MSG_COMBOBOX_ROLLOVER_SCROLL;
			ResetMessageEx();
			AddMessageEx(dwMsg);
		}

		if (CHECK_MOUSEIN_LBUPLIKE(dwMsg))
		{
			int nComboIndex = m_pComboBoxRollOver->GetSelectIndex();
			if (nComboIndex < 0) return;

			LoadList(nComboIndex);
		}
	}
	break;
	}
}

HRESULT CPVPFreePKPage::InitDeviceObjects(LPDIRECT3DDEVICEQ pd3dDevice)
{
	GASSERT(pd3dDevice);
	m_pd3dDevice = pd3dDevice;

	HRESULT hr = S_OK;
	hr = CUIGroup::InitDeviceObjects(pd3dDevice);
	if (FAILED(hr)) return hr;

	return S_OK;
}

CBasicTextBox* CPVPFreePKPage::CreateStaticControl(char* szControlKeyword, CD3DFontPar* pFont, int nAlign, const UIGUID& cID)
{
	CBasicTextBox* pStaticText = new CBasicTextBox;
	pStaticText->CreateSub(this, szControlKeyword, UI_FLAG_DEFAULT, cID);
	pStaticText->SetFont(pFont);
	pStaticText->SetTextAlign(nAlign);
	RegisterControl(pStaticText);

	return pStaticText;
}

void CPVPFreePKPage::DefaultPos()
{
	UIRECT RcOLD;
	UIRECT RcNEW;

	// m_pLBoxA_
	{
		// m_pLBoxA_[0]
		{
			RcOLD = m_pLBoxA_[0]->GetLocalPos();
			RcNEW = UIRECT(
				5.0f,
				5.0f,
				513.0f,
				20.0f
			);
			m_pLBoxA_[0]->AlignSubControl(RcOLD, RcNEW);
			m_pLBoxA_[0]->SetLocalPos(RcNEW);
			m_pLBoxA_[0]->SetGlobalPos(RcNEW);
		}

		// m_pLBoxA_[1]
		{
			RcOLD = m_pLBoxA_[1]->GetLocalPos();
			RcNEW = UIRECT(
				m_pLBoxA_[0]->GetLocalPos().left,
				m_pLBoxA_[0]->GetLocalPos().top,
				m_pLBoxA_[0]->GetLocalPos().sizeX,
				373.0f
			);
			m_pLBoxA_[1]->AlignSubControl(RcOLD, RcNEW);
			m_pLBoxA_[1]->SetLocalPos(RcNEW);
			m_pLBoxA_[1]->SetGlobalPos(RcNEW);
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
			RcNEW = m_pLBoxA_[1]->GetLocalPos();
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

	// m_pComboBox
	{
		RcOLD = m_pComboBox->GetLocalPos();
		RcNEW = UIRECT(
			m_pLBoxA_[0]->GetLocalPos().left + 75.0f,
			m_pLBoxA_[0]->GetLocalPos().bottom + 5.0f,
			190.0f,
			RcOLD.sizeY
		);
		m_pComboBox->AlignSubControl(RcOLD, RcNEW);
		m_pComboBox->SetLocalPos(RcNEW);
		m_pComboBox->SetGlobalPos(RcNEW);
	}

	// m_pTextLeft
	{
		RcOLD = m_pTextLeft->GetLocalPos();
		RcNEW = UIRECT(
			m_pLBoxA_[0]->GetLocalPos().left + 8.0f,
			m_pComboBox->GetLocalPos().top,
			m_pComboBox->GetLocalPos().right - m_pLBoxA_[0]->GetLocalPos().left,
			m_pComboBox->GetLocalPos().sizeY
		);
		m_pTextLeft->AlignSubControl(RcOLD, RcNEW);
		m_pTextLeft->SetLocalPos(RcNEW);
	}

	// m_pLBoxB_[2]
	{
		RcOLD = m_pLBoxB_[2]->GetLocalPos();
		RcNEW = UIRECT(
			m_pLBoxA_[0]->GetLocalPos().left + 5.0f,
			m_pComboBox->GetLocalPos().bottom + 5.0f,
			256.0f + 4.0f,
			128.0f + 4.0f
		);
		m_pLBoxB_[2]->AlignSubControl(RcOLD, RcNEW);
		m_pLBoxB_[2]->SetLocalPos(RcNEW);
		m_pLBoxB_[2]->SetGlobalPos(RcNEW);
	}

	//m_pMapImage
	{
		RcOLD = m_pMapImage->GetLocalPos();
		RcNEW = UIRECT(
			m_pLBoxB_[2]->GetLocalPos().left + 2.0f,
			m_pLBoxB_[2]->GetLocalPos().top + 2.0f,
			m_pLBoxB_[2]->GetLocalPos().sizeX - 4.0f,
			m_pLBoxB_[2]->GetLocalPos().sizeY - 4.0f
		);
		m_pMapImage->AlignSubControl(RcOLD, RcNEW);
		m_pMapImage->SetLocalPos(RcNEW);
	}

	// m_pPage_Next
	{
		RcOLD = m_pPage_Next->GetLocalPos();
		RcNEW = UIRECT(
			m_pLBoxB_[2]->GetLocalPos().left,
			m_pLBoxB_[2]->GetLocalPos().bottom + 5.0f,
			RcOLD.sizeX,
			RcOLD.sizeY
		);
		m_pPage_Next->AlignSubControl(RcOLD, RcNEW);
		m_pPage_Next->SetLocalPos(RcNEW);
		m_pPage_Next->SetGlobalPos(RcNEW);
	}

	// m_pPage_Prev
	{
		RcOLD = m_pPage_Prev->GetLocalPos();
		RcNEW = UIRECT(
			m_pPage_Next->GetLocalPos().left,
			m_pPage_Next->GetLocalPos().bottom + 6.0f,
			RcOLD.sizeX,
			RcOLD.sizeY
		);
		m_pPage_Prev->AlignSubControl(RcOLD, RcNEW);
		m_pPage_Prev->SetLocalPos(RcNEW);
		m_pPage_Prev->SetGlobalPos(RcNEW);
	}

	// m_pPage_Info
	{
		RcOLD = m_pPage_Info->GetLocalPos();
		RcNEW = UIRECT(
			m_pComboBox->GetLocalPos().right + 5.0f,
			m_pComboBox->GetLocalPos().top,
			RcOLD.sizeX,
			RcOLD.sizeY
		);
		m_pPage_Info->AlignSubControl(RcOLD, RcNEW);
		m_pPage_Info->SetLocalPos(RcNEW);
		m_pPage_Info->SetGlobalPos(RcNEW);
	}

	// m_pTextButton
	{
		RcOLD = m_pTextButton->GetLocalPos();
		RcNEW = UIRECT(
			m_pPage_Info->GetLocalPos().left,
			m_pPage_Info->GetLocalPos().bottom + 5.0f,
			m_pPage_Info->GetLocalPos().sizeX,
			RcOLD.sizeY
		);
		m_pTextButton->AlignSubControl(RcOLD, RcNEW);
		m_pTextButton->SetLocalPos(RcNEW);
		m_pTextButton->SetGlobalPos(RcNEW);
	}

	// m_pPage_Reward
	{
		RcOLD = m_pPage_Reward->GetLocalPos();
		RcNEW = UIRECT(
			m_pPage_Info->GetLocalPos().left,
			m_pPage_Info->GetLocalPos().top,
			RcOLD.sizeX,
			RcOLD.sizeY
		);
		m_pPage_Reward->AlignSubControl(RcOLD, RcNEW);
		m_pPage_Reward->SetLocalPos(RcNEW);
		m_pPage_Reward->SetGlobalPos(RcNEW);
	}

	// m_pComboBoxRollOver
	{
		RcOLD = m_pComboBoxRollOver->GetLocalPos();
		RcNEW = UIRECT(
			m_pComboBox->GetLocalPos().left,
			m_pComboBox->GetLocalPos().bottom,
			m_pComboBox->GetLocalPos().sizeX,
			RcOLD.sizeY
		);
		m_pComboBoxRollOver->AlignSubControl(RcOLD, RcNEW);
		m_pComboBoxRollOver->SetLocalPos(RcNEW);
		m_pComboBoxRollOver->SetGlobalPos(RcNEW);
	}

	SetLocalPos(m_pLBoxA_[1]->GetLocalPos());
}

void CPVPFreePKPage::LoadList(int nIndex)
{
	m_pComboBoxRollOver->SetSelectIndex(nIndex);
	m_pComboBox->SetText(m_pComboBoxRollOver->GetSelectText(m_pComboBoxRollOver->GetSelectIndex()));

	m_pMapImage->UnLoadTexture();
	m_pMapImage->SetTextureName(NULL);
	m_pMapImage->SetUseRender(FALSE);

	GLPVPFreePK* pFreePK = GLPVPFreePKClient::GetInstance().Find(m_pComboBoxRollOver->GetTextData(nIndex));
	if (pFreePK)
	{
		SMAPNODE* pMapNode = GLGaeaClient::GetInstance().FindMapNode(pFreePK->m_sMap);
		if (pMapNode)
		{
			m_pMapImage->SetTextureName(pMapNode->strLoadingImageName.c_str());
			m_pMapImage->LoadTexture(m_pd3dDevice);
			m_pMapImage->SetUseRender(TRUE);

			m_pPage_Info->SetInfo(pFreePK);
			m_pPage_Reward->SetInfo(pFreePK);
			m_pPage_Next->SetID(pFreePK->m_dwID);
		}
	}
}

void CPVPFreePKPage::SetRewardInfoOpen(BOOL bOpen)
{
	m_pTextButton->SetVisibleSingle(!bOpen);
	m_pPage_Next->SetVisibleSingle(!bOpen);
	m_pPage_Info->SetVisibleSingle(!bOpen);
	m_pPage_Reward->SetVisibleSingle(bOpen);
}

void CPVPFreePKPage::RefreshUI()
{
	m_pComboBoxRollOver->ClearText();

	FREEPK_VEC_ITER iter		= GLPVPFreePKClient::GetInstance().GetVecFreePK().begin();
	FREEPK_VEC_ITER iter_end	= GLPVPFreePKClient::GetInstance().GetVecFreePK().end();
	for (; iter != iter_end; iter++)
	{
		SMAPNODE* pMapNode = GLGaeaClient::GetInstance().FindMapNode((*iter).m_sMap);
		if (pMapNode)
		{
			int nIndex = m_pComboBoxRollOver->AddText(pMapNode->strMapName.c_str());
			m_pComboBoxRollOver->SetTextData(nIndex, (*iter).m_dwID);
		}
	}

	if (!GLPVPFreePKClient::GetInstance().GetVecFreePK().empty())
		LoadList(0);
}