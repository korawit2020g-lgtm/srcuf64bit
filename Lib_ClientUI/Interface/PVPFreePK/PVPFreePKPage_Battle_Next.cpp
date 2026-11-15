/////////////////////////////////////////////////////////////////////////////
//	FileName	: PVPFreePKPage_Battle_Next.cpp
//	Project		: Lib -- RanClientUI
//	Coder		: LG-7

#include "stdafx.h"
#include "PVPFreePKPage_Battle_Next.h"

#include "../BasicLineBox.h"
#include "../BasicTextButton.h"
#include "../GameTextControl.h"
#include "../UITextControl.h"

#include "../Lib_Engine/DxCommon/DxFontMan.h"
#include "../BasicTextBox.h"
#include "../Lib_Client/DxGlobalStage.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

CPVPFreePKPage_Battle_Next::CPVPFreePKPage_Battle_Next()
	: m_dwID(GAEAID_NULL)
	
	, m_pTextButton(NULL)
{
	memset(m_pLBoxA_,		NULL, sizeof(m_pLBoxA_));
	memset(m_pLBoxB_,		NULL, sizeof(m_pLBoxB_));
	memset(m_pTextMid_,		NULL, sizeof(m_pTextMid_));
	memset(m_pTextMidA_,	NULL, sizeof(m_pTextMidA_));
}

CPVPFreePKPage_Battle_Next::~CPVPFreePKPage_Battle_Next()
{
}

void CPVPFreePKPage_Battle_Next::CreateSubControl()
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

	for (int i = 0; i < nMAX_TEXTMID; i++)
		m_pTextMid_[i] = CreateStaticControl("BASIC_WINDOW", pFont9, nAlignMid);

	m_pTextButton = new CBasicTextButton;
	m_pTextButton->CreateSub(this, "BASIC_TEXT_BUTTON22", UI_FLAG_XSIZE, TEXTBUTTON);
	m_pTextButton->CreateBaseButton("BASIC_TEXT_BUTTON22", CBasicTextButton::SIZE22, CBasicButton::CLICK_FLIP, NULL);
	RegisterControl(m_pTextButton);

	for (int i = 0; i < nMAX_TEXTMIDA; i++)
		m_pTextMidA_[i] = CreateStaticControl("BASIC_WINDOW", pFont9, nAlignMid);

	DefaultPos();

	m_pTextMid_[0]->SetOneLineText((char*)ID2GAMEWORD("PVP_FREE_PK_TEXTMID", 2));

	for (int i = 1; i < nMAX_TEXTMID; i++)
		m_pTextMid_[i]->SetOneLineText((char*)ID2GAMEWORD("PVP_FREE_PK_TEXTMID_A", i - 1));

	m_pTextButton->SetOneLineText((char*)ID2GAMEWORD("PVP_FREE_PK_TEXTBUTTON", 2));
}

void CPVPFreePKPage_Battle_Next::Update(int x, int y, BYTE LB, BYTE MB, BYTE RB, int nScroll, float fElapsedTime, BOOL bFirstControl)
{
	if (!IsVisible())
		return;

	CUIGroup::Update(x, y, LB, MB, RB, nScroll, fElapsedTime, bFirstControl);

	CString strTemp;

	if (m_dwID == GAEAID_NULL)
		return;

	FREEPK_VEC_ITER iter		= GLPVPFreePKClient::GetInstance().GetVecFreePK().begin();
	FREEPK_VEC_ITER iter_end	= GLPVPFreePKClient::GetInstance().GetVecFreePK().end();
	for (; iter != iter_end; iter++)
	{
		if ((*iter).m_dwID == m_dwID)
		{
			if ((*iter).m_sScheduleNext.dwIndex != UINT_MAX)
			{
				strTemp.Format("%02d : %02d", (*iter).m_sScheduleNext.wBattleStartHour, (*iter).m_sScheduleNext.wBattleStartMinute);
				if (m_pTextMidA_[0]->GetText(0) != strTemp) m_pTextMidA_[0]->SetOneLineText(strTemp);

				strTemp.Format("%02d : %02d", (*iter).m_sScheduleNext.wBattleEndHour, (*iter).m_sScheduleNext.wBattleEndMinute);
				if (m_pTextMidA_[1]->GetText(0) != strTemp) m_pTextMidA_[1]->SetOneLineText(strTemp);

				switch ((*iter).m_emState)
				{
				case FREE_PK_STATE_REGISTER:	strTemp = (char*)ID2GAMEWORD("PVP_FREE_PK_TEXTMID_A", 3); break;
				case FREE_PK_STATE_BATTLE:		strTemp = (char*)ID2GAMEWORD("PVP_FREE_PK_TEXTMID_A", 5); break;
				case FREE_PK_STATE_REWARD:		strTemp = (char*)ID2GAMEWORD("PVP_FREE_PK_TEXTMID_A", 6); break;
				default:						strTemp = (char*)ID2GAMEWORD("PVP_FREE_PK_TEXTMID_A", 2); break;
				}

				if (m_pTextMid_[3]->GetText(0) != strTemp) m_pTextMid_[3]->SetOneLineText(strTemp);

				if ((*iter).m_fRemain > 0.0f && ((*iter).m_emState == FREE_PK_STATE_REGISTER || (*iter).m_emState == FREE_PK_STATE_BATTLE || (*iter).m_emState == FREE_PK_STATE_REWARD))
				{
					DWORD dwTextColor = NS_UITEXTCOLOR::DEFAULT;
					if ((*iter).m_fRemain < 300.0f) dwTextColor = NS_UITEXTCOLOR::RED;

					strTemp.Format("%02d : %02d", (DWORD)(*iter).m_fRemain / 60, (DWORD)(*iter).m_fRemain % 60);
					if (m_pTextMidA_[2]->GetText(0) != strTemp) m_pTextMidA_[2]->SetOneLineText(strTemp, dwTextColor);
				}
				else
				{
					strTemp = "00 : 00";
					if (m_pTextMidA_[2]->GetText(0) != strTemp) m_pTextMidA_[2]->SetOneLineText(strTemp);
				}

				if (DxGlobalStage::GetInstance().GetChannel() != 0)
				{
					strTemp = (char*)ID2GAMEWORD("COMPETITION_CTF_BATTLE_TEXT", 9);
					if (m_pTextMidA_[3]->GetText(0) != strTemp) m_pTextMidA_[3]->SetOneLineText(strTemp, NS_UITEXTCOLOR::RED);
				}
				else
				{
					if ((*iter).m_emState == FREE_PK_STATE_BATTLE)
					{
						strTemp = (char*)ID2GAMEWORD("PVP_FREE_PK_TEXTMID_A", 7);
						if (m_pTextMidA_[3]->GetText(0) != strTemp) m_pTextMidA_[3]->SetOneLineText(strTemp, NS_UITEXTCOLOR::PALEGREEN);
					}
					else
					{
						strTemp = (char*)ID2GAMEWORD("COMPETITION_CTF_BATTLE_TEXT", 3);
						if (m_pTextMidA_[3]->GetText(0) != strTemp) m_pTextMidA_[3]->SetOneLineText(strTemp, NS_UITEXTCOLOR::RED);
					}
				}
			}

			break;
		}
	}
}

void CPVPFreePKPage_Battle_Next::TranslateUIMessage(UIGUID ControlID, DWORD dwMsg)
{
	switch (ControlID)
	{
	case TEXTBUTTON:
	{
		if (CHECK_MOUSEIN_LBUPLIKE(dwMsg))
		{
			GLPVPFreePKClient::GetInstance().DoParticipate(m_dwID);
		}
	}
	break;
	}
}

CBasicTextBox* CPVPFreePKPage_Battle_Next::CreateStaticControl(char* szControlKeyword, CD3DFontPar* pFont, int nAlign, const UIGUID& cID)
{
	CBasicTextBox* pStaticText = new CBasicTextBox;
	pStaticText->CreateSub(this, szControlKeyword, UI_FLAG_DEFAULT, cID);
	pStaticText->SetFont(pFont);
	pStaticText->SetTextAlign(nAlign);
	RegisterControl(pStaticText);

	return pStaticText;
}

void CPVPFreePKPage_Battle_Next::DefaultPos()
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

		// m_pLBoxA_[1]
		{
			RcOLD = m_pLBoxA_[1]->GetLocalPos();
			RcNEW = UIRECT(
				m_pLBoxA_[0]->GetLocalPos().left + 4.0f,
				m_pLBoxA_[0]->GetLocalPos().bottom + 3.0f,
				m_pLBoxA_[0]->GetLocalPos().sizeX - 8.0f,
				m_pLBoxA_[0]->GetLocalPos().sizeY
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

		// m_pLBoxB_[2]
		{
			RcOLD = m_pLBoxB_[2]->GetLocalPos();
			RcNEW = m_pLBoxA_[1]->GetLocalPos();
			m_pLBoxB_[2]->AlignSubControl(RcOLD, RcNEW);
			m_pLBoxB_[2]->SetLocalPos(RcNEW);
			m_pLBoxB_[2]->SetGlobalPos(RcNEW);
		}

		// m_pLBoxB_[3]
		{
			RcOLD = m_pLBoxB_[3]->GetLocalPos();
			RcNEW = UIRECT(
				m_pLBoxB_[2]->GetLocalPos().left,
				m_pLBoxB_[2]->GetLocalPos().top,
				100.0f,
				62.0f
			);
			m_pLBoxB_[3]->AlignSubControl(RcOLD, RcNEW);
			m_pLBoxB_[3]->SetLocalPos(RcNEW);
			m_pLBoxB_[3]->SetGlobalPos(RcNEW);
		}

		// m_pLBoxB_[4]
		{
			RcOLD = m_pLBoxB_[4]->GetLocalPos();
			RcNEW = UIRECT(
				m_pLBoxB_[3]->GetLocalPos().right - 1.0f,
				m_pLBoxB_[3]->GetLocalPos().top,
				m_pLBoxB_[3]->GetLocalPos().sizeX,
				m_pLBoxB_[3]->GetLocalPos().sizeY
			);
			m_pLBoxB_[4]->AlignSubControl(RcOLD, RcNEW);
			m_pLBoxB_[4]->SetLocalPos(RcNEW);
			m_pLBoxB_[4]->SetGlobalPos(RcNEW);
		}

		// m_pLBoxB_[5]
		{
			RcOLD = m_pLBoxB_[5]->GetLocalPos();
			RcNEW = UIRECT(
				m_pLBoxB_[4]->GetLocalPos().right - 1.0f,
				m_pLBoxB_[4]->GetLocalPos().top,
				m_pLBoxB_[4]->GetLocalPos().sizeX,
				m_pLBoxB_[4]->GetLocalPos().sizeY
			);
			m_pLBoxB_[5]->AlignSubControl(RcOLD, RcNEW);
			m_pLBoxB_[5]->SetLocalPos(RcNEW);
			m_pLBoxB_[5]->SetGlobalPos(RcNEW);
		}

		// m_pLBoxB_[6]
		{
			RcOLD = m_pLBoxB_[6]->GetLocalPos();
			RcNEW = UIRECT(
				m_pLBoxB_[5]->GetLocalPos().right - 1.0f,
				m_pLBoxB_[5]->GetLocalPos().top,
				m_pLBoxB_[5]->GetLocalPos().sizeX,
				m_pLBoxB_[5]->GetLocalPos().sizeY
			);
			m_pLBoxB_[6]->AlignSubControl(RcOLD, RcNEW);
			m_pLBoxB_[6]->SetLocalPos(RcNEW);
			m_pLBoxB_[6]->SetGlobalPos(RcNEW);
		}

		// m_pLBoxB_[7]
		{
			RcOLD = m_pLBoxB_[7]->GetLocalPos();
			RcNEW = UIRECT(
				m_pLBoxB_[6]->GetLocalPos().right - 1.0f,
				m_pLBoxB_[6]->GetLocalPos().top,
				m_pLBoxB_[6]->GetLocalPos().sizeX - 1.0f,
				m_pLBoxB_[6]->GetLocalPos().sizeY
			);
			m_pLBoxB_[7]->AlignSubControl(RcOLD, RcNEW);
			m_pLBoxB_[7]->SetLocalPos(RcNEW);
			m_pLBoxB_[7]->SetGlobalPos(RcNEW);
		}
	}

	{
	}

	// m_pTextMid_
	{
		// m_pTextMid_[0]
		{
			RcOLD = m_pTextMid_[0]->GetLocalPos();
			RcNEW = m_pLBoxA_[0]->GetLocalPos();
			m_pTextMid_[0]->AlignSubControl(RcOLD, RcNEW);
			m_pTextMid_[0]->SetLocalPos(RcNEW);
		}

		// m_pTextMid_[1]
		{
			RcOLD = m_pTextMid_[1]->GetLocalPos();
			RcNEW = UIRECT(
				m_pLBoxB_[3]->GetLocalPos().left,
				m_pLBoxB_[3]->GetLocalPos().top,
				m_pLBoxB_[3]->GetLocalPos().sizeX,
				20.0f
			);
			m_pTextMid_[1]->AlignSubControl(RcOLD, RcNEW);
			m_pTextMid_[1]->SetLocalPos(RcNEW);
		}

		// m_pTextMid_[2]
		{
			RcOLD = m_pTextMid_[2]->GetLocalPos();
			RcNEW = UIRECT(
				m_pLBoxB_[4]->GetLocalPos().left,
				m_pLBoxB_[4]->GetLocalPos().top,
				m_pLBoxB_[4]->GetLocalPos().sizeX,
				m_pTextMid_[1]->GetLocalPos().sizeY
			);
			m_pTextMid_[2]->AlignSubControl(RcOLD, RcNEW);
			m_pTextMid_[2]->SetLocalPos(RcNEW);
		}

		// m_pTextMid_[3]
		{
			RcOLD = m_pTextMid_[3]->GetLocalPos();
			RcNEW = UIRECT(
				m_pLBoxB_[5]->GetLocalPos().left,
				m_pLBoxB_[5]->GetLocalPos().top,
				m_pLBoxB_[5]->GetLocalPos().sizeX,
				m_pTextMid_[2]->GetLocalPos().sizeY
			);
			m_pTextMid_[3]->AlignSubControl(RcOLD, RcNEW);
			m_pTextMid_[3]->SetLocalPos(RcNEW);
		}

		// m_pTextMid_[4]
		{
			RcOLD = m_pTextMid_[4]->GetLocalPos();
			RcNEW = UIRECT(
				m_pLBoxB_[6]->GetLocalPos().left,
				m_pLBoxB_[6]->GetLocalPos().top,
				m_pLBoxB_[6]->GetLocalPos().sizeX,
				m_pTextMid_[3]->GetLocalPos().sizeY
			);
			m_pTextMid_[4]->AlignSubControl(RcOLD, RcNEW);
			m_pTextMid_[4]->SetLocalPos(RcNEW);
		}

		// m_pTextMid_[5]
		{
			RcOLD = m_pTextMid_[5]->GetLocalPos();
			RcNEW = UIRECT(
				m_pLBoxB_[7]->GetLocalPos().left,
				m_pLBoxB_[7]->GetLocalPos().top,
				m_pLBoxB_[7]->GetLocalPos().sizeX,
				m_pTextMid_[4]->GetLocalPos().sizeY
			);
			m_pTextMid_[5]->AlignSubControl(RcOLD, RcNEW);
			m_pTextMid_[5]->SetLocalPos(RcNEW);
		}
	}

	// m_pTextButton
	{
		RcOLD = m_pTextButton->GetLocalPos();
		RcNEW = UIRECT(
			m_pLBoxB_[7]->GetLocalPos().left + 5.0f,
			m_pLBoxB_[2]->GetLocalPos().bottom + 10.0f,
			m_pLBoxB_[7]->GetLocalPos().sizeX - 10.0f,
			RcOLD.sizeY
		);
		m_pTextButton->AlignSubControl(RcOLD, RcNEW);
		m_pTextButton->SetLocalPos(RcNEW);
		m_pTextButton->SetGlobalPos(RcNEW);
	}

	// m_pTextMidA_
	{
		// m_pTextMidA_[0]
		{
			RcOLD = m_pTextMidA_[0]->GetLocalPos();
			RcNEW = UIRECT(
				m_pTextMid_[1]->GetLocalPos().left,
				m_pTextButton->GetLocalPos().top,
				m_pTextMid_[1]->GetLocalPos().sizeX,
				m_pTextButton->GetLocalPos().sizeY
			);
			m_pTextMidA_[0]->AlignSubControl(RcOLD, RcNEW);
			m_pTextMidA_[0]->SetLocalPos(RcNEW);
		}

		// m_pTextMidA_[1]
		{
			RcOLD = m_pTextMidA_[1]->GetLocalPos();
			RcNEW = UIRECT(
				m_pTextMid_[2]->GetLocalPos().left,
				m_pTextButton->GetLocalPos().top,
				m_pTextMid_[2]->GetLocalPos().sizeX,
				m_pTextButton->GetLocalPos().sizeY
			);
			m_pTextMidA_[1]->AlignSubControl(RcOLD, RcNEW);
			m_pTextMidA_[1]->SetLocalPos(RcNEW);
		}

		// m_pTextMidA_[2]
		{
			RcOLD = m_pTextMidA_[2]->GetLocalPos();
			RcNEW = UIRECT(
				m_pTextMid_[3]->GetLocalPos().left,
				m_pTextButton->GetLocalPos().top,
				m_pTextMid_[3]->GetLocalPos().sizeX,
				m_pTextButton->GetLocalPos().sizeY
			);
			m_pTextMidA_[2]->AlignSubControl(RcOLD, RcNEW);
			m_pTextMidA_[2]->SetLocalPos(RcNEW);
		}

		// m_pTextMidA_[3]
		{
			RcOLD = m_pTextMidA_[3]->GetLocalPos();
			RcNEW = UIRECT(
				m_pTextMid_[4]->GetLocalPos().left,
				m_pTextButton->GetLocalPos().top,
				m_pTextMid_[4]->GetLocalPos().sizeX,
				m_pTextButton->GetLocalPos().sizeY
			);
			m_pTextMidA_[3]->AlignSubControl(RcOLD, RcNEW);
			m_pTextMidA_[3]->SetLocalPos(RcNEW);
		}
	}

	SetLocalPos(m_pLBoxB_[1]->GetLocalPos());
}