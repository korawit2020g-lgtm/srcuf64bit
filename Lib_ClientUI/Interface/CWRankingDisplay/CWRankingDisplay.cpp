/////////////////////////////////////////////////////////////////////////////
//	FileName	: CWRankingDisplay.h
//	Project		: RanClientUILib
//	Coder		: LG-7

#include "stdafx.h"
#include "CWRankingDisplay.h"
#include "CWRankingDisplaySlot.h"
#include "CWRankingDisplaySlotSelf.h"

#include "../BasicLineBox.h"
#include "../InnerInterface.h"
#include "../GameTextControl.h"
#include "../UITextControl.h"
#include "../BasicTextBox.h"

#include "../Lib_Engine/DxCommon/DxFontMan.h"
#include "../Lib_Client/G-Logic/GLGaeaClient.h"
#include "BasicTextButton.h"
#include "BasicButton.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

CCWRankingDisplay::CCWRankingDisplay()
	: m_pText_Title1(NULL)
	, m_pRankButtonPlayer(NULL)
	, m_pRankButtonClub(NULL)
{
	memset(m_pLBox_,		NULL, sizeof(m_pLBox_));
	memset(m_pText_Title2_,	NULL, sizeof(m_pText_Title2_));
	memset(m_pText_Rank_,	NULL, sizeof(m_pText_Rank_));
	memset(m_pText_Name_,	NULL, sizeof(m_pText_Name_));
	memset(m_pText_KD_,		NULL, sizeof(m_pText_KD_));

	//memset(m_pTextRank,	NULL, sizeof(m_pTextRank));

}

CCWRankingDisplay::~CCWRankingDisplay()
{
}

void CCWRankingDisplay::CreateSubControl()
{
	CD3DFontPar* pFont8		= DxFontMan::GetInstance().LoadDxFont(_DEFAULT_FONT, 8,		_DEFAULT_FONT_SHADOW_FLAG);
	CD3DFontPar* pFont9		= DxFontMan::GetInstance().LoadDxFont(_DEFAULT_FONT, 9,	_DEFAULT_FONT_SHADOW_FLAG);
	CD3DFontPar* pFont10	= DxFontMan::GetInstance().LoadDxFont(_DEFAULT_FONT, 10,	_DEFAULT_FONT_SHADOW_FLAG);
	const int nAlignMid		= TEXT_ALIGN_CENTER_X | TEXT_ALIGN_CENTER_Y;
	/*for (int i = 0; i < nMAX_LBOX; i++)
	{
		m_pLBox_[i] = new CBasicLineBox;
		m_pLBox_[i]->CreateSub(this, "BASIC_LINE_BOX_WHITE", UI_FLAG_XSIZE | UI_FLAG_YSIZE);
		m_pLBox_[i]->CreateBaseBoxWhiteBlankBody ("BASIC_LINE_BOX_WHITE");
		RegisterControl(m_pLBox_[i]);
	}*/

	/*m_pText_Title1 = new CBasicTextBox;
	m_pText_Title1 = CreateStaticControl("BASIC_WINDOW", pFont10, nAlignMid);

	for (int i = 0; i < nMAX_TEXT_TITLE2; i++)
		m_pText_Title2_[i] = CreateStaticControl("BASIC_WINDOW", pFont8, nAlignMid);

	for (int i = 0; i < nMAX_TEXT_RANK; i++)
	{
		m_pText_Rank_[i]	= CreateStaticControl("BASIC_WINDOW", pFont8, nAlignMid);
		m_pText_Name_[i]	= CreateStaticControl("BASIC_WINDOW", pFont8, nAlignMid);
		m_pText_KD_[i]		= CreateStaticControl("BASIC_WINDOW", pFont8, nAlignMid);
	}

	DefaultPos();

	for (int i = 0; i < nMAX_TEXT_TITLE2; i++)
		m_pText_Title2_[i]->SetOneLineText((char*)ID2GAMEWORD("CW_RANKING_TITLE2", i), NS_UITEXTCOLOR::LIGHTSKYBLUE);
		*/

	CBasicLineBox* pLineBox = new CBasicLineBox;
	pLineBox->CreateSub ( this, "BASIC_LINE_BOX_WHITE", UI_FLAG_XSIZE | UI_FLAG_YSIZE );
	pLineBox->CreateBaseBoxWhiteBlankBody( "CW_RANKING_DISPLAY_LINEBOX_HEAD" );
	RegisterControl ( pLineBox );	

	pLineBox = new CBasicLineBox;
	pLineBox->CreateSub ( this, "BASIC_LINE_BOX_WHITE", UI_FLAG_XSIZE | UI_FLAG_YSIZE );
	pLineBox->CreateBaseBoxWhiteBlankBody( "CW_RANKING_DISPLAY_LINEBOX_LOWER" );
	RegisterControl ( pLineBox );

	m_pRankButtonPlayer = CreateTextButton23 ( "CW_BUTTON_TAB_PLAYER_KILL", BUTTON_RANK_PLAYER,  (char*)ID2GAMEWORD ( "CLUBWAR_RANKING_DISPLAY", 1 ) );
	m_pRankButtonPlayerResu = CreateTextButton23 ( "CW_BUTTON_TAB_PLAYER_RESU", BUTTON_RANK_PLAYER_RESU,  (char*)ID2GAMEWORD ( "CLUBWAR_RANKING_DISPLAY", 2 ) );
	m_pRankButtonClub = CreateTextButton23 ( "CW_BUTTON_TAB_PLAYER_CLUB", BUTTON_RANK_CLUB,  (char*)ID2GAMEWORD ( "CLUBWAR_RANKING_DISPLAY", 3 ) );

	//m_pRankButtonPlayer->SetFlip(FALSE);
	m_pRankButtonPlayerResu->SetFlip(FALSE);
	m_pRankButtonClub->SetFlip(FALSE);

	std::string strSlots[10] = 
	{
		"CW_RANKING_DISPLAY_SLOT_0",
		"CW_RANKING_DISPLAY_SLOT_1",
		"CW_RANKING_DISPLAY_SLOT_2",
		"CW_RANKING_DISPLAY_SLOT_3",
		"CW_RANKING_DISPLAY_SLOT_4",
		"CW_RANKING_DISPLAY_SLOT_5",
		"CW_RANKING_DISPLAY_SLOT_6",
		"CW_RANKING_DISPLAY_SLOT_7",
		"CW_RANKING_DISPLAY_SLOT_8",
		"CW_RANKING_DISPLAY_SLOT_9",
	};

	for( int i = 0; i < 10 ; ++i )
	{
		m_pSlot[i] = new CCWRankingDisplaySlot;
		m_pSlot[i]->CreateSub( this, strSlots[i].c_str(), UI_FLAG_DEFAULT, CW_RANKING_DISPLAY_SLOT_0 + i );
		m_pSlot[i]->CreateSubControl ();
		RegisterControl ( m_pSlot[i] );
	}

	m_pSlotSelf = new CCWRankingDisplaySlotSelf;
	m_pSlotSelf->CreateSub( this, "CW_RANKING_DISPLAY_SLOT_SELF", UI_FLAG_DEFAULT );
	m_pSlotSelf->CreateSubControl ();
	RegisterControl ( m_pSlotSelf );
}

CBasicTextBox* CCWRankingDisplay::CreateStaticControl(char* szControlKeyword, CD3DFontPar* pFont, int nAlign, const UIGUID& cID)
{
	CBasicTextBox* pStaticText = new CBasicTextBox;
	pStaticText->CreateSub(this, szControlKeyword, UI_FLAG_DEFAULT, cID);
	pStaticText->SetFont(pFont);
	pStaticText->SetTextAlign(nAlign);
	RegisterControl(pStaticText);

	return pStaticText;
}
/*
void CCWRankingDisplay::DefaultPos()
{
	UIRECT RcOLD;
	UIRECT RcNEW1;

	// m_pLBox_
	{
		// m_pLBox_[0]
		{
			RcOLD = m_pLBox_[0]->GetLocalPos();
			RcNEW1 = UIRECT(
				0.0f,
				0.0f,
				200.0f,
				18.0f
			);
			m_pLBox_[0]->AlignSubControl(RcOLD, RcNEW1);
			m_pLBox_[0]->SetLocalPos(RcNEW1);
			m_pLBox_[0]->SetGlobalPos(RcNEW1);
		}

		// m_pLBox_[1]
		{
			RcOLD = m_pLBox_[1]->GetLocalPos();
			RcNEW1 = UIRECT(
				m_pLBox_[0]->GetLocalPos().left,
				m_pLBox_[0]->GetLocalPos().bottom - 1.0f,
				m_pLBox_[0]->GetLocalPos().sizeX,
				m_pLBox_[0]->GetLocalPos().sizeY
			);
			m_pLBox_[1]->AlignSubControl(RcOLD, RcNEW1);
			m_pLBox_[1]->SetLocalPos(RcNEW1);
			m_pLBox_[1]->SetGlobalPos(RcNEW1);
		}

		// m_pLBox_[2]
		{
			RcOLD = m_pLBox_[2]->GetLocalPos();
			RcNEW1 = UIRECT(
				m_pLBox_[1]->GetLocalPos().left,
				m_pLBox_[1]->GetLocalPos().top,
				40.0f,
				100.0f
			);
			m_pLBox_[2]->AlignSubControl(RcOLD, RcNEW1);
			m_pLBox_[2]->SetLocalPos(RcNEW1);
			m_pLBox_[2]->SetGlobalPos(RcNEW1);
		}

		// m_pLBox_[3]
		{
			RcOLD = m_pLBox_[3]->GetLocalPos();
			RcNEW1 = UIRECT(
				m_pLBox_[2]->GetLocalPos().right - 1.0f,
				m_pLBox_[2]->GetLocalPos().top,
				100.0f,
				m_pLBox_[2]->GetLocalPos().sizeY
			);
			m_pLBox_[3]->AlignSubControl(RcOLD, RcNEW1);
			m_pLBox_[3]->SetLocalPos(RcNEW1);
			m_pLBox_[3]->SetGlobalPos(RcNEW1);
		}

		// m_pLBox_[4]
		{
			RcOLD = m_pLBox_[4]->GetLocalPos();
			RcNEW1 = UIRECT(
				m_pLBox_[3]->GetLocalPos().right - 1.0f,
				m_pLBox_[3]->GetLocalPos().top,
				60.0f + 2.0f,
				m_pLBox_[3]->GetLocalPos().sizeY
			);
			m_pLBox_[4]->AlignSubControl(RcOLD, RcNEW1);
			m_pLBox_[4]->SetLocalPos(RcNEW1);
			m_pLBox_[4]->SetGlobalPos(RcNEW1);
		}

		// m_pLBox_[5]
		{
			RcOLD = m_pLBox_[5]->GetLocalPos();
			RcNEW1 = UIRECT(
				m_pLBox_[2]->GetLocalPos().left,
				m_pLBox_[2]->GetLocalPos().bottom - m_pLBox_[1]->GetLocalPos().sizeY,
				m_pLBox_[1]->GetLocalPos().sizeX,
				m_pLBox_[1]->GetLocalPos().sizeY
			);
			m_pLBox_[5]->AlignSubControl(RcOLD, RcNEW1);
			m_pLBox_[5]->SetLocalPos(RcNEW1);
			m_pLBox_[5]->SetGlobalPos(RcNEW1);
		}
	}

	// m_pText_Title1
	{
		RcOLD = m_pText_Title1->GetLocalPos();
		RcNEW1 = UIRECT(
			m_pLBox_[0]->GetLocalPos().left,
			m_pLBox_[0]->GetLocalPos().top,
			m_pLBox_[0]->GetLocalPos().sizeX,
			m_pLBox_[0]->GetLocalPos().sizeY - 2.0f
		);
		m_pText_Title1->AlignSubControl(RcOLD, RcNEW1);
		m_pText_Title1->SetLocalPos(RcNEW1);
	}

	// m_pText_Title2_
	{
		// m_pText_Title2_[0]
		{
			RcOLD = m_pText_Title2_[0]->GetLocalPos();
			RcNEW1 = UIRECT(
				m_pLBox_[2]->GetLocalPos().left,
				m_pLBox_[2]->GetLocalPos().top,
				m_pLBox_[2]->GetLocalPos().sizeX,
				m_pLBox_[1]->GetLocalPos().sizeY - 2.0f
			);
			m_pText_Title2_[0]->AlignSubControl(RcOLD, RcNEW1);
			m_pText_Title2_[0]->SetLocalPos(RcNEW1);
		}

		// m_pText_Title2_[1]
		{
			RcOLD = m_pText_Title2_[1]->GetLocalPos();
			RcNEW1 = UIRECT(
				m_pLBox_[3]->GetLocalPos().left,
				m_pLBox_[3]->GetLocalPos().top,
				m_pLBox_[3]->GetLocalPos().sizeX,
				m_pLBox_[1]->GetLocalPos().sizeY - 2.0f
			);
			m_pText_Title2_[1]->AlignSubControl(RcOLD, RcNEW1);
			m_pText_Title2_[1]->SetLocalPos(RcNEW1);
		}

		// m_pText_Title2_[2]
		{
			RcOLD = m_pText_Title2_[2]->GetLocalPos();
			RcNEW1 = UIRECT(
				m_pLBox_[4]->GetLocalPos().left,
				m_pLBox_[4]->GetLocalPos().top,
				m_pLBox_[4]->GetLocalPos().sizeX,
				m_pLBox_[1]->GetLocalPos().sizeY - 2.0f
			);
			m_pText_Title2_[2]->AlignSubControl(RcOLD, RcNEW1);
			m_pText_Title2_[2]->SetLocalPos(RcNEW1);
		}
	}

	// m_pText_Rank_
	{
		// m_pText_Rank_[0]
		{
			RcOLD = m_pText_Rank_[0]->GetLocalPos();
			RcNEW1 = UIRECT(
				m_pLBox_[2]->GetLocalPos().left,
				m_pLBox_[1]->GetLocalPos().bottom,
				m_pLBox_[2]->GetLocalPos().sizeX,
				16.0f
			);
			m_pText_Rank_[0]->AlignSubControl(RcOLD, RcNEW1);
			m_pText_Rank_[0]->SetLocalPos(RcNEW1);
		}

		// m_pText_Rank_
		for (int i = 1; i < nMAX_TEXT_RANK; i++)
		{
			RcOLD = m_pText_Rank_[i]->GetLocalPos();
			RcNEW1 = UIRECT(
				m_pText_Rank_[i - 1]->GetLocalPos().left,
				m_pText_Rank_[i - 1]->GetLocalPos().bottom,
				m_pText_Rank_[i - 1]->GetLocalPos().sizeX,
				m_pText_Rank_[i - 1]->GetLocalPos().sizeY
			);
			m_pText_Rank_[i]->AlignSubControl(RcOLD, RcNEW1);
			m_pText_Rank_[i]->SetLocalPos(RcNEW1);
		}
	}

	// m_pLBox_
	{
		// m_pLBox_[2]
		{
			RcOLD = m_pLBox_[2]->GetLocalPos();
			RcNEW1 = UIRECT(
				m_pLBox_[2]->GetLocalPos().left,
				m_pLBox_[2]->GetLocalPos().top,
				m_pLBox_[2]->GetLocalPos().sizeX,
				m_pText_Rank_[nMAX_TEXT_RANK - 1]->GetLocalPos().top + 2.0f
			);
			m_pLBox_[2]->AlignSubControl(RcOLD, RcNEW1);
			m_pLBox_[2]->SetLocalPos(RcNEW1);
			m_pLBox_[2]->SetGlobalPos(RcNEW1);
		}

		// m_pLBox_[3]
		{
			RcOLD = m_pLBox_[3]->GetLocalPos();
			RcNEW1 = UIRECT(
				m_pLBox_[3]->GetLocalPos().left,
				m_pLBox_[3]->GetLocalPos().top,
				m_pLBox_[3]->GetLocalPos().sizeX,
				m_pLBox_[2]->GetLocalPos().sizeY
			);
			m_pLBox_[3]->AlignSubControl(RcOLD, RcNEW1);
			m_pLBox_[3]->SetLocalPos(RcNEW1);
			m_pLBox_[3]->SetGlobalPos(RcNEW1);
		}

		// m_pLBox_[4]
		{
			RcOLD = m_pLBox_[4]->GetLocalPos();
			RcNEW1 = UIRECT(
				m_pLBox_[4]->GetLocalPos().left,
				m_pLBox_[4]->GetLocalPos().top,
				m_pLBox_[4]->GetLocalPos().sizeX,
				m_pLBox_[3]->GetLocalPos().sizeY
			);
			m_pLBox_[4]->AlignSubControl(RcOLD, RcNEW1);
			m_pLBox_[4]->SetLocalPos(RcNEW1);
			m_pLBox_[4]->SetGlobalPos(RcNEW1);
		}

		// m_pLBox_[5]
		{
			RcOLD = m_pLBox_[5]->GetLocalPos();
			RcNEW1 = UIRECT(
				m_pLBox_[2]->GetLocalPos().left,
				m_pLBox_[2]->GetLocalPos().bottom - m_pLBox_[1]->GetLocalPos().sizeY,
				m_pLBox_[1]->GetLocalPos().sizeX,
				m_pLBox_[1]->GetLocalPos().sizeY
			);
			m_pLBox_[5]->AlignSubControl(RcOLD, RcNEW1);
			m_pLBox_[5]->SetLocalPos(RcNEW1);
			m_pLBox_[5]->SetGlobalPos(RcNEW1);
		}
	}

	// m_pText_Name_
	for(int i = 0; i < nMAX_TEXT_RANK; i++)
	{
		RcOLD = m_pText_Name_[i]->GetLocalPos();
		RcNEW1 = UIRECT(
			m_pLBox_[3]->GetLocalPos().left,
			m_pText_Rank_[i]->GetLocalPos().top,
			m_pLBox_[3]->GetLocalPos().sizeX,
			m_pText_Rank_[i]->GetLocalPos().sizeY
		);
		m_pText_Name_[i]->AlignSubControl(RcOLD, RcNEW1);
		m_pText_Name_[i]->SetLocalPos(RcNEW1);
	}

	// m_pText_KD_
	for (int i = 0; i < nMAX_TEXT_RANK; i++)
	{
		RcOLD = m_pText_KD_[i]->GetLocalPos();
		RcNEW1 = UIRECT(
			m_pLBox_[4]->GetLocalPos().left,
			m_pText_Rank_[i]->GetLocalPos().top,
			m_pLBox_[4]->GetLocalPos().sizeX,
			m_pText_Rank_[i]->GetLocalPos().sizeY
		);
		m_pText_KD_[i]->AlignSubControl(RcOLD, RcNEW1);
		m_pText_KD_[i]->SetLocalPos(RcNEW1);
	}

	{
		RcOLD = GetLocalPos();
		RcNEW1 = UIRECT(
			0.0f,
			0.0f,
			m_pLBox_[0]->GetLocalPos().sizeX,
			m_pLBox_[2]->GetLocalPos().bottom
		);
		SetLocalPos(RcNEW1);
		SetGlobalPos(RcNEW1);

		const LONG lResolution	= CInnerInterface::GetInstance().GetResolution();
		WORD X_RES				= HIWORD(lResolution);
		WORD Y_RES				= LOWORD(lResolution);
		const UIRECT& rcWindow	= GetGlobalPos();

		D3DXVECTOR2 vPos;
		vPos.x = X_RES - rcWindow.sizeX - 5.0f;
		vPos.y = (Y_RES - rcWindow.sizeY) / 2.0f;
		SetGlobalPos(vPos);
	}
}
*/

void CCWRankingDisplay::ResetAll()
{
	for ( int i = 0; i < 10; i++ )
	{
		m_pSlot[i]->ResetData();
	}

	m_pSlotSelf->Reset();
}

void CCWRankingDisplay::SetCWRankingTitle(CString strTitle)
{
}

void CCWRankingDisplay::AddCWRanking(SCW_RANKING sCWRanking)
{
	int nIndex = sCWRanking.nIndex + 1;
	m_pSlot[sCWRanking.nIndex]->Init( sCWRanking, nIndex, sCWRanking.szChaName, 
		sCWRanking.dwCharID, sCWRanking.wSchool, sCWRanking.nChaClass,
		sCWRanking.wKill, sCWRanking.wDead, sCWRanking.wResu
		);

	if ( m_pRankButtonClub->IsFlip() )
	{
		m_pSlot[sCWRanking.nIndex]->HideData();
	}
}

void CCWRankingDisplay::AddMyCWRanking(SCW_RANKING sCWRanking)
{
	CString strText = GLGaeaClient::GetInstance().GetCharacter()->m_szName;

	int nIndex = sCWRanking.nIndex + 1;
	int nChaClass = (BYTE)CharClassToIndex(GLGaeaClient::GetInstance().GetCharacter()->m_emClass);
	m_pSlotSelf->Init(sCWRanking, nIndex, sCWRanking.szChaName, sCWRanking.dwCharID,
		sCWRanking.nChaClass, sCWRanking.wSchool,
		sCWRanking.wKill,sCWRanking.wDead,sCWRanking.wResu
		);

	if ( m_pRankButtonClub->IsFlip() )
	{
		m_pSlotSelf->HideData();
	}
	
}

CBasicTextButton*  CCWRankingDisplay::CreateTextButton23 ( const char* szButton, UIGUID ControlID, const char* szText )
{
	const int nBUTTONSIZE = CBasicTextButton::SIZE19;
	CBasicTextButton* pTextButton = new CBasicTextButton;
	pTextButton->CreateSub ( this, "BASIC_TEXT_BUTTON19", UI_FLAG_XSIZE|UI_FLAG_YSIZE, ControlID );
	pTextButton->CreateBaseButtonEx ( szButton, nBUTTONSIZE, CBasicButton::RADIO_FLIP, szText, _DEFAULT_FONT_SHADOW_FLAG, NS_UITEXTCOLOR::WHITE );
	RegisterControl ( pTextButton );
	return pTextButton;
}

void CCWRankingDisplay::TranslateUIMessage ( UIGUID ControlID, DWORD dwMsg )
{
	CUIWindowEx::TranslateUIMessage ( ControlID, dwMsg );
	switch ( ControlID )
	{
	case ET_CONTROL_TITLE:
	case ET_CONTROL_TITLE_F:
		{
			if ( (dwMsg & UIMSG_LB_DUP) && CHECK_MOUSE_IN ( dwMsg ) ){
				CInnerInterface::GetInstance().SetDefaultPosInterface( GetWndID() );
			}
		}break;

	case BUTTON_RANK_PLAYER:
		{
			if ( CHECK_KEYFOCUSED ( dwMsg ) || CHECK_MOUSEIN_LBUPLIKE ( dwMsg ) )
			{
				m_pRankButtonPlayer->SetFlip(TRUE);
				m_pRankButtonPlayerResu->SetFlip(FALSE);
				m_pRankButtonClub->SetFlip(FALSE);

				GLCharacter* pCharacter = GLGaeaClient::GetInstance().GetCharacter();
				if (pCharacter)	pCharacter->ReqCWRanking();
				//RefreshRanking();
			}
		}
		break;
	case BUTTON_RANK_PLAYER_RESU:
		{
			if ( CHECK_KEYFOCUSED ( dwMsg ) || CHECK_MOUSEIN_LBUPLIKE ( dwMsg ) )
			{
				m_pRankButtonPlayer->SetFlip(FALSE);
				m_pRankButtonPlayerResu->SetFlip(TRUE);
				m_pRankButtonClub->SetFlip(FALSE);

				GLCharacter* pCharacter = GLGaeaClient::GetInstance().GetCharacter();
				if (pCharacter)	pCharacter->ReqCWRanking();
				//RefreshRanking();
			}
		}
		break;
	case BUTTON_RANK_CLUB:
		{
			if ( CHECK_KEYFOCUSED ( dwMsg ) || CHECK_MOUSEIN_LBUPLIKE ( dwMsg ) )
			{
				m_pRankButtonPlayer->SetFlip(FALSE);
				m_pRankButtonPlayerResu->SetFlip(FALSE);
				m_pRankButtonClub->SetFlip(TRUE);

				GLCharacter* pCharacter = GLGaeaClient::GetInstance().GetCharacter();
				if (pCharacter)	pCharacter->ReqCWRanking();
				//RefreshRanking();
			}
		}
		break;
	}
}

void CCWRankingDisplay::RefreshRanking()
{
	ResetAll();

	int nRankNum = GLGaeaClient::GetInstance().m_vecCwRanking.size();
	VEC_CW_RANKING vecRanking = GLGaeaClient::GetInstance().m_vecCwRanking;

	if( m_pRankButtonClub->IsFlip() )
	{
		nRankNum = 0;
		vecRanking.clear();

		nRankNum = GLGaeaClient::GetInstance().m_vecClubRanking.size();
		vecRanking = GLGaeaClient::GetInstance().m_vecClubRanking;
	}
	else if ( m_pRankButtonPlayerResu->IsFlip() )
	{
		nRankNum = 0;
		vecRanking.clear();

		nRankNum = GLGaeaClient::GetInstance().m_vecCwResuRanking.size();
		vecRanking = GLGaeaClient::GetInstance().m_vecCwResuRanking;
	}
    
	for ( int i=0; i<nRankNum; ++i )
	{
		if ( i >= RANKING_NUM )	break;
		AddCWRanking( vecRanking[i] );
	}

}

int CCWRankingDisplay::GetCurrentTabPage()
{
	if( m_pRankButtonPlayer->IsFlip() )	return 1;
	if( m_pRankButtonPlayerResu->IsFlip() )	return 2;
	if( m_pRankButtonClub->IsFlip() )	return 3;

	return 0;
}