#include "StdAfx.h"
#include "AutomaticPotionWindow.h"
#include "./BasicTextBox.h"
#include "GameTextControl.h"
#include "UITextControl.h"
#include "./BasicProgressBar.h"
#include "../Lib_Engine/DxCommon/DxFontMan.h"
#include "RANPARAM.h"
#include "DxSoundMan.h"
#include "BgmSound.h"
#include "./BasicButton.h"
#include "InnerInterface.h"
#include "../Lib_Client/G-Logic/GLGaeaClient.h"
#include "BasicTextButton.h"
#include "AutoSystemWindow/AutoPotionPage/AutoPotionTray.h"

#include "BasicLineBox.h"
#include "AutoBotWindow/BotVisuals.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

//	NOTE
//		-2000 ~ 0\xB1\xEE\xC1\xF6\xC0\xC7 \xBA\xBC\xB7\xFD\xC0\xBB \xC1\xA6\xBE\xEE\xC7\xCF\xB0\xDA\xB4\xD9\xB4\xC2 \xC0\xCC\xBE\xDF\xB1\xE2\xB0\xA1 \xB5\xC8\xB4\xD9.
const long CAutomaticPotionWindow::nCONTROLRATIO = 100;

CAutomaticPotionWindow::CAutomaticPotionWindow () :
m_pAutoPotionHPBar ( NULL ),
m_pAutoPotionMPBar ( NULL ),
m_pAutoPotionSPBar ( NULL ),
m_nHPRatio(1),
m_nMPRatio(1),
m_nSPRatio(1),
m_pButtonSave(NULL),
m_pButtonClose(NULL),
m_pButtonToggle(NULL),
m_pPotionTray(NULL)
{
}

CAutomaticPotionWindow::~CAutomaticPotionWindow ()
{
}

void CAutomaticPotionWindow::CreateSubControl ()
{
	const UIRECT old=GetLocalPos(), resized(old.left,old.top,310,228);
	// CreateBaseWindowLightGray clears the size flags. Enable them only while
	// resizing so the title, body and close button follow the new bounds too.
	const WORD windowAlign=GetAlignFlag();
	SetAlignFlag(windowAlign | UI_FLAG_XSIZE | UI_FLAG_YSIZE);
	AlignSubControl(old,resized);
	SetAlignFlag(windowAlign);
	SetLocalPos(resized);
	CD3DFontPar* pFont = DxFontMan::GetInstance().LoadDxFont ( _DEFAULT_FONT, 9, _DEFAULT_FONT_SHADOW_FLAG );

	CUIControl*	pDummyVolume = NULL;
	CBasicTextBox* pTextBox = NULL;
	CBasicProgressBar* pProgressBar = NULL;

	
	{
		CBasicLineBox* pLineBox = new CBasicLineBox;
		pLineBox->CreateSub ( this, "BASIC_LINE_BOX_QUEST_LIST", UI_FLAG_XSIZE | UI_FLAG_YSIZE );
		pLineBox->CreateBaseBoxQuestList ( "AUTOMATIC_POTION_WINDOW_LINEBOX" );
		// The content frame ends above the separate action-button row.
		const UIRECT boxOld=pLineBox->GetLocalPos(), boxNew(10,26,290,160);
		pLineBox->AlignSubControl(boxOld,boxNew);
		pLineBox->SetLocalPos(boxNew);
		RegisterControl ( pLineBox );

		pLineBox = new CBasicLineBox;
		pLineBox->CreateSub ( this, "BASIC_LINE_BOX_QUEST_LIST", UI_FLAG_XSIZE | UI_FLAG_YSIZE );
		pLineBox->CreateBaseBoxQuestList ( "AUTOMATIC_POTION_WINDOW_HP_TEXT_LINEBOX" );
		RegisterControl ( pLineBox );

		pLineBox = new CBasicLineBox;
		pLineBox->CreateSub ( this, "BASIC_LINE_BOX_QUEST_LIST", UI_FLAG_XSIZE | UI_FLAG_YSIZE );
		pLineBox->CreateBaseBoxQuestList ( "AUTOMATIC_POTION_WINDOW_MP_TEXT_LINEBOX" );
		RegisterControl ( pLineBox );

		pLineBox = new CBasicLineBox;
		pLineBox->CreateSub ( this, "BASIC_LINE_BOX_QUEST_LIST", UI_FLAG_XSIZE | UI_FLAG_YSIZE );
		pLineBox->CreateBaseBoxQuestList ( "AUTOMATIC_POTION_WINDOW_SP_TEXT_LINEBOX" );
		RegisterControl ( pLineBox );
	}

	{	//	\xBA\xBC\xB7\xFD \xC7\xC1\xB7\xCE\xB1\xD7\xB7\xA1\xBD\xBA\xB9\xD9
		pProgressBar = new CBasicProgressBar;
		pProgressBar->CreateSub ( this, "AUTOMATIC_POTION_WINDOW_HP_PROGRESS" );
		pProgressBar->CreateOverImage ( "AUTOMATIC_POTION_WINDOW_HP_PROGRESS_OVERIMAGE" );
		RegisterControl ( pProgressBar );
		m_pAutoPotionHPBar = pProgressBar;

		pDummyVolume = new CUIControl;
		pDummyVolume->CreateSub ( this, "AUTOMATIC_POTION_WINDOW_HP_PROGRESS_DUMMY", UI_FLAG_DEFAULT, AUTOMATIC_POTION_HP_PROGRESS );
		RegisterControl ( pDummyVolume );


		pProgressBar = new CBasicProgressBar;
		pProgressBar->CreateSub ( this, "AUTOMATIC_POTION_WINDOW_MP_PROGRESS" );
		pProgressBar->CreateOverImage ( "AUTOMATIC_POTION_WINDOW_MP_PROGRESS_OVERIMAGE" );
		RegisterControl ( pProgressBar );
		m_pAutoPotionMPBar = pProgressBar;

		pDummyVolume = new CUIControl;
		pDummyVolume->CreateSub ( this, "AUTOMATIC_POTION_WINDOW_MP_PROGRESS_DUMMY", UI_FLAG_DEFAULT, AUTOMATIC_POTION_MP_PROGRESS );
		RegisterControl ( pDummyVolume );


		pProgressBar = new CBasicProgressBar;
		pProgressBar->CreateSub ( this, "AUTOMATIC_POTION_WINDOW_SP_PROGRESS" );
		pProgressBar->CreateOverImage ( "AUTOMATIC_POTION_WINDOW_SP_PROGRESS_OVERIMAGE" );
		RegisterControl ( pProgressBar );
		m_pAutoPotionSPBar = pProgressBar;		

		pDummyVolume = new CUIControl;
		pDummyVolume->CreateSub ( this, "AUTOMATIC_POTION_WINDOW_SP_PROGRESS_DUMMY", UI_FLAG_DEFAULT, AUTOMATIC_POTION_SP_PROGRESS );
		RegisterControl ( pDummyVolume );
	}

	{	//	\xBA\xBC\xB7\xFD \xC5\xD8\xBD\xBA\xC6\xAE
		pTextBox = CreateStaticControl ( "AUTOMATIC_POTION_HP_STATIC", pFont );
		pTextBox->SetOneLineText ( ID2GAMEWORD ( "AUTOMATIC_POTION_WINDOW_TEXT", 1 ) );
		pTextBox = CreateStaticControl ( "AUTOMATIC_POTION_MP_STATIC", pFont );
		pTextBox->SetOneLineText ( ID2GAMEWORD ( "AUTOMATIC_POTION_WINDOW_TEXT", 2 ) );
		pTextBox = CreateStaticControl ( "AUTOMATIC_POTION_SP_STATIC", pFont );
		pTextBox->SetOneLineText ( ID2GAMEWORD ( "AUTOMATIC_POTION_WINDOW_TEXT", 3 ) );

		m_pRatioTextHP = new CBasicTextBox;
		m_pRatioTextHP->CreateSub ( this, "AUTOMATIC_POTION_WINDOW_HP_TEXT_VALUE" );
		m_pRatioTextHP->SetFont ( pFont );
		m_pRatioTextHP->SetTextAlign ( TEXT_ALIGN_CENTER_X | TEXT_ALIGN_CENTER_Y );
		RegisterControl ( m_pRatioTextHP );

		m_pRatioTextMP = new CBasicTextBox;
		m_pRatioTextMP->CreateSub ( this, "AUTOMATIC_POTION_WINDOW_MP_TEXT_VALUE" );
		m_pRatioTextMP->SetFont ( pFont );
		m_pRatioTextMP->SetTextAlign ( TEXT_ALIGN_CENTER_X | TEXT_ALIGN_CENTER_Y );
		RegisterControl ( m_pRatioTextMP );

		m_pRatioTextSP = new CBasicTextBox;
		m_pRatioTextSP->CreateSub ( this, "AUTOMATIC_POTION_WINDOW_SP_TEXT_VALUE" );
		m_pRatioTextSP->SetFont ( pFont );
		m_pRatioTextSP->SetTextAlign ( TEXT_ALIGN_CENTER_X | TEXT_ALIGN_CENTER_Y );
		RegisterControl ( m_pRatioTextSP );
	}

	m_pButtonSave = new CBasicTextButton;
	m_pButtonSave->CreateSub ( this, "BASIC_TEXT_BUTTON18", UI_FLAG_XSIZE, AUTOMATIC_POTION_SAVE );
	m_pButtonSave->CreateBaseButton ( "AUTOMATIC_POTION_WINDOW_OK", CBasicTextButton::SIZE18, CBasicButton::CLICK_FLIP, ID2GAMEWORD("AUTOMATIC_POTION_WINDOW_TEXT", 4 ) );
	RegisterControl ( m_pButtonSave );

	m_pButtonClose = new CBasicTextButton;
	m_pButtonClose->CreateSub ( this, "BASIC_TEXT_BUTTON18", UI_FLAG_XSIZE, AUTOMATIC_POTION_CLOSE );
	m_pButtonClose->CreateBaseButton ( "AUTOMATIC_POTION_WINDOW_CLOSE", CBasicTextButton::SIZE18, CBasicButton::CLICK_FLIP, ID2GAMEWORD("AUTOMATIC_POTION_WINDOW_TEXT", 5 ) );
	RegisterControl ( m_pButtonClose );
	const UIRECT saveOld=m_pButtonSave->GetLocalPos(), saveNew(190,194,50,22);
	m_pButtonSave->AlignSubControl(saveOld,saveNew);
	m_pButtonSave->SetLocalPos(saveNew);
	const UIRECT closeOld=m_pButtonClose->GetLocalPos(), closeNew(245,194,50,22);
	m_pButtonClose->AlignSubControl(closeOld,closeNew);
	m_pButtonClose->SetLocalPos(closeNew);

	// Use the existing Q/W/E action bar; no duplicate item slots in this window.
	m_pButtonToggle=new CBotAuraTextButton;
	m_pButtonToggle->CreateSub(this,"BASIC_TEXT_BUTTON191",UI_FLAG_XSIZE,AUTOMATIC_POTION_TOGGLE);
	m_pButtonToggle->CreateBaseButton("AUTOBOT_WINDOW_BUTTON_SKILL_TOGGLE",CBasicTextButton::SIZE19_RECT,
		CBasicButton::RADIO_FLIP,"\xE0\xC3\xD4\xE8\xC1\xBB\xD1\xEA\xC1\xC2\xD2 Q/W/E");
	const UIRECT buttonOld=m_pButtonToggle->GetLocalPos(), buttonNew(14,194,170,22);
	m_pButtonToggle->AlignSubControl(buttonOld,buttonNew);
	m_pButtonToggle->SetLocalPos(buttonNew);
	RegisterControl(m_pButtonToggle);
	CBasicTextBox* hint=CreateStaticControl("AUTOMATIC_POTION_HP_STATIC",pFont);
	hint->SetLocalPos(UIRECT(14,163,281,18));
	hint->SetTextAlign(TEXT_ALIGN_CENTER_X|TEXT_ALIGN_CENTER_Y);
	hint->SetOneLineText("\xE3\xAA\xE9\xC2\xD2\xA8\xD2\xA1\xAA\xE8\xCD\xA7 Q / W / E",NS_UITEXTCOLOR::PALEGREEN);
}

CBasicTextBox* CAutomaticPotionWindow::CreateStaticControl ( char* szControlKeyword, CD3DFontPar* pFont )
{
	CBasicTextBox* pStaticText = new CBasicTextBox;
	pStaticText->CreateSub ( this, szControlKeyword );
	pStaticText->SetFont ( pFont );
	RegisterControl ( pStaticText );
	return pStaticText;
}

void CAutomaticPotionWindow::Update ( int x, int y, BYTE LB, BYTE MB, BYTE RB, int nScroll, float fElapsedTime, BOOL bFirstControl )
{
	CUIWindowEx::Update ( x, y, LB, MB, RB, nScroll, fElapsedTime, bFirstControl );
	GLCharacter* character=GLGaeaClient::GetInstance().GetCharacter();
	if ( character && m_pButtonToggle )
	{
		m_pButtonToggle->SetFlip(character->IsAutoPotionRunning());
		m_pButtonToggle->SetOneLineText(character->IsAutoPotionRunning() ? "\xCB\xC2\xD8\xB4\xBB\xD1\xEA\xC1\xC2\xD2 Q/W/E" : "\xE0\xC3\xD4\xE8\xC1\xBB\xD1\xEA\xC1\xC2\xD2 Q/W/E");
	}

	if ( bFirstControl )
	{
		if ( m_pAutoPotionHPBar && m_pAutoPotionHPBar->IsExclusiveSelfControl() )
		{
			const float fSize = m_pAutoPotionHPBar->GetGlobalPos ().sizeX;
			const float fPos = float(x) - m_pAutoPotionHPBar->GetGlobalPos ().left;
			const float fPercent = fPos / fSize;
			m_pAutoPotionHPBar->SetPercent ( fPercent );
		}

		if ( m_pAutoPotionMPBar && m_pAutoPotionMPBar->IsExclusiveSelfControl() )
		{
			const float fSize = m_pAutoPotionMPBar->GetGlobalPos ().sizeX;
			const float fPos = float(x) - m_pAutoPotionMPBar->GetGlobalPos ().left;
			const float fPercent = fPos / fSize;
			m_pAutoPotionMPBar->SetPercent ( fPercent );
		}

		if ( m_pAutoPotionSPBar && m_pAutoPotionSPBar->IsExclusiveSelfControl() )
		{
			const float fSize = m_pAutoPotionSPBar->GetGlobalPos ().sizeX;
			const float fPos = float(x) - m_pAutoPotionSPBar->GetGlobalPos ().left;
			const float fPercent = fPos / fSize;
			m_pAutoPotionSPBar->SetPercent ( fPercent );
		}
	}

	m_pRatioTextHP->ClearText();
	m_pRatioTextMP->ClearText();
	m_pRatioTextSP->ClearText();

	CString strText;

	strText.Format( "%d", m_nHPRatio);
	strText += "%";
	m_pRatioTextHP->SetText(strText, NS_UITEXTCOLOR::WHITE);

	strText.Format( "%d", m_nMPRatio);
	strText += "%";
	m_pRatioTextMP->SetText(strText, NS_UITEXTCOLOR::WHITE);

	strText.Format( "%d", m_nSPRatio);
	strText += "%";
	m_pRatioTextSP->SetText(strText, NS_UITEXTCOLOR::WHITE);
}

void CAutomaticPotionWindow::TranslateUIMessage ( UIGUID ControlID, DWORD dwMsg )
{
	switch ( ControlID )
	{
	case AUTOMATIC_POTION_TOGGLE:
		if ( CHECK_MOUSEIN_LBUPLIKE(dwMsg) )
		{
			GLCharacter* character=GLGaeaClient::GetInstance().GetCharacter();
			if ( character )
			{
				character->SetHPRatio(m_nHPRatio);
				character->SetMPRatio(m_nMPRatio);
				character->SetSPRatio(m_nSPRatio);
				character->ReqToggleRunAutoPots();
			}
		}
		break;
	case ET_CONTROL_TITLE:
	case ET_CONTROL_TITLE_F:
		{
			if ( (dwMsg & UIMSG_LB_DUP) && CHECK_MOUSE_IN ( dwMsg ) ){
				CInnerInterface::GetInstance().SetDefaultPosInterface( GetWndID() );
			}
		}break;

	case ET_CONTROL_BUTTON:
		{
			if( CHECK_MOUSEIN_LBUPLIKE( dwMsg ) )
			{
				CInnerInterface::GetInstance().HideGroup( GetWndID() );
			}
		}break;

	case AUTOMATIC_POTION_HP_PROGRESS:
		{
			if ( CHECK_MOUSE_IN ( dwMsg ) )		//	\xC4\xC1\xC6\xAE\xB7\xD1 \xB3\xBB\xBA\xCE\xBF\xA1 \xB8\xB6\xBF\xEC\xBD\xBA\xB0\xA1 \xC0\xA7\xC4\xA1\xC7\xCF\xB0\xED,
			{
				if ( CHECK_LB_DOWN_LIKE ( dwMsg ) )	//	\xB8\xB6\xBF\xEC\xBD\xBA\xB8\xA6 \xC1\xC2\xC5\xAC\xB8\xAF\xC0\xB8\xB7\xCE \xB4\xAD\xB7\xB6\xC0\xBB \xB6\xA7,
				{			
					m_pAutoPotionHPBar->SetExclusiveControl();	//	\xB4\xDC\xB5\xB6 \xC4\xC1\xC6\xAE\xB7\xD1\xB7\xCE \xB5\xEE\xB7\xCF\xC7\xCF\xB0\xED,
				}
				else if ( CHECK_LB_UP_LIKE ( dwMsg ) )	//	\xC1\xC2\xC5\xAC\xB8\xAF\xC7\xDF\xB4\xF8\xB0\xCD\xC0\xBB \xB3\xF5\xC0\xB8\xB8\xE9
				{
					m_pAutoPotionHPBar->ResetExclusiveControl();	//	\xB4\xDC\xB5\xB6 \xC4\xC1\xC6\xAE\xB7\xD1\xC0\xBB \xC7\xD8\xC1\xA6\xC7\xCF\xB0\xED
				}
			}
			else if ( CHECK_LB_UP_LIKE ( dwMsg ) )		//	\xC4\xC1\xC6\xAE\xB7\xD1 \xBF\xB5\xBF\xAA\xB9\xDB\xBF\xA1\xBC\xAD \xB9\xF6\xC6\xB0\xC0\xBB \xB6\xBC\xB4\xC2 \xB0\xE6\xBF\xEC\xB0\xA1
			{											//	\xB9\xDF\xBB\xFD\xC7\xCF\xB4\xF5\xB6\xF3\xB5\xB5
				m_pAutoPotionHPBar->ResetExclusiveControl();		//	\xB4\xDC\xB5\xB6 \xC4\xC1\xC6\xAE\xB7\xD1\xC0\xBB \xC7\xD8\xC1\xA6\xC7\xCF\xB0\xED,
			}

			int	nHPRatio = int(nCONTROLRATIO * m_pAutoPotionHPBar->GetPercent());
			if ( nHPRatio < 1 )	nHPRatio = 1;
			m_nHPRatio	=	nHPRatio;
		}
		break;

	case AUTOMATIC_POTION_MP_PROGRESS:
		{
			if ( CHECK_MOUSE_IN ( dwMsg ) )		//	\xC4\xC1\xC6\xAE\xB7\xD1 \xB3\xBB\xBA\xCE\xBF\xA1 \xB8\xB6\xBF\xEC\xBD\xBA\xB0\xA1 \xC0\xA7\xC4\xA1\xC7\xCF\xB0\xED,
			{
				if ( CHECK_LB_DOWN_LIKE ( dwMsg ) )	//	\xB8\xB6\xBF\xEC\xBD\xBA\xB8\xA6 \xC1\xC2\xC5\xAC\xB8\xAF\xC0\xB8\xB7\xCE \xB4\xAD\xB7\xB6\xC0\xBB \xB6\xA7,
				{			
					m_pAutoPotionMPBar->SetExclusiveControl();	//	\xB4\xDC\xB5\xB6 \xC4\xC1\xC6\xAE\xB7\xD1\xB7\xCE \xB5\xEE\xB7\xCF\xC7\xCF\xB0\xED,
				}
				else if ( CHECK_LB_UP_LIKE ( dwMsg ) )	//	\xC1\xC2\xC5\xAC\xB8\xAF\xC7\xDF\xB4\xF8\xB0\xCD\xC0\xBB \xB3\xF5\xC0\xB8\xB8\xE9
				{
					m_pAutoPotionMPBar->ResetExclusiveControl();	//	\xB4\xDC\xB5\xB6 \xC4\xC1\xC6\xAE\xB7\xD1\xC0\xBB \xC7\xD8\xC1\xA6\xC7\xCF\xB0\xED
				}
			}
			else if ( CHECK_LB_UP_LIKE ( dwMsg ) )		//	\xC4\xC1\xC6\xAE\xB7\xD1 \xBF\xB5\xBF\xAA\xB9\xDB\xBF\xA1\xBC\xAD \xB9\xF6\xC6\xB0\xC0\xBB \xB6\xBC\xB4\xC2 \xB0\xE6\xBF\xEC\xB0\xA1
			{											//	\xB9\xDF\xBB\xFD\xC7\xCF\xB4\xF5\xB6\xF3\xB5\xB5
				m_pAutoPotionMPBar->ResetExclusiveControl();		//	\xB4\xDC\xB5\xB6 \xC4\xC1\xC6\xAE\xB7\xD1\xC0\xBB \xC7\xD8\xC1\xA6\xC7\xCF\xB0\xED,
			}

			int	nMPRatio = int(nCONTROLRATIO * m_pAutoPotionMPBar->GetPercent());
			if ( nMPRatio < 1 )	nMPRatio = 1;
			m_nMPRatio	=	nMPRatio;
		}
		break;

	case AUTOMATIC_POTION_SP_PROGRESS:
		{
			if ( CHECK_MOUSE_IN ( dwMsg ) )		//	\xC4\xC1\xC6\xAE\xB7\xD1 \xB3\xBB\xBA\xCE\xBF\xA1 \xB8\xB6\xBF\xEC\xBD\xBA\xB0\xA1 \xC0\xA7\xC4\xA1\xC7\xCF\xB0\xED,
			{
				if ( CHECK_LB_DOWN_LIKE ( dwMsg ) )	//	\xB8\xB6\xBF\xEC\xBD\xBA\xB8\xA6 \xC1\xC2\xC5\xAC\xB8\xAF\xC0\xB8\xB7\xCE \xB4\xAD\xB7\xB6\xC0\xBB \xB6\xA7,
				{			
					m_pAutoPotionSPBar->SetExclusiveControl();	//	\xB4\xDC\xB5\xB6 \xC4\xC1\xC6\xAE\xB7\xD1\xB7\xCE \xB5\xEE\xB7\xCF\xC7\xCF\xB0\xED,
				}
				else if ( CHECK_LB_UP_LIKE ( dwMsg ) )	//	\xC1\xC2\xC5\xAC\xB8\xAF\xC7\xDF\xB4\xF8\xB0\xCD\xC0\xBB \xB3\xF5\xC0\xB8\xB8\xE9
				{
					m_pAutoPotionSPBar->ResetExclusiveControl();	//	\xB4\xDC\xB5\xB6 \xC4\xC1\xC6\xAE\xB7\xD1\xC0\xBB \xC7\xD8\xC1\xA6\xC7\xCF\xB0\xED
				}
			}
			else if ( CHECK_LB_UP_LIKE ( dwMsg ) )		//	\xC4\xC1\xC6\xAE\xB7\xD1 \xBF\xB5\xBF\xAA\xB9\xDB\xBF\xA1\xBC\xAD \xB9\xF6\xC6\xB0\xC0\xBB \xB6\xBC\xB4\xC2 \xB0\xE6\xBF\xEC\xB0\xA1
			{											//	\xB9\xDF\xBB\xFD\xC7\xCF\xB4\xF5\xB6\xF3\xB5\xB5
				m_pAutoPotionSPBar->ResetExclusiveControl();		//	\xB4\xDC\xB5\xB6 \xC4\xC1\xC6\xAE\xB7\xD1\xC0\xBB \xC7\xD8\xC1\xA6\xC7\xCF\xB0\xED,
			}

			int	nSPRatio = int(nCONTROLRATIO * m_pAutoPotionSPBar->GetPercent());
			if ( nSPRatio < 1 )	nSPRatio = 1;
			m_nSPRatio	=	nSPRatio;
		}
		break;

	case AUTOMATIC_POTION_SAVE:
		{
			if ( CHECK_MOUSEIN_LBUPLIKE ( dwMsg ) )
			{
				CString strText;
				strText.Format(ID2GAMEINTEXT("EMFB_AUTOPOTION_HP_SET"), m_nHPRatio);
				strText += "%%";
				GLGaeaClient::GetInstance().GetCharacter()->SetHPRatio(m_nHPRatio);
				CInnerInterface::GetInstance().PrintMsgText ( NS_UITEXTCOLOR::GREENYELLOW, strText);

				strText.Format(ID2GAMEINTEXT("EMFB_AUTOPOTION_MP_SET"), m_nMPRatio);
				strText += "%%";
				GLGaeaClient::GetInstance().GetCharacter()->SetMPRatio(m_nMPRatio);
				CInnerInterface::GetInstance().PrintMsgText ( NS_UITEXTCOLOR::GREENYELLOW, strText);

				strText.Format(ID2GAMEINTEXT("EMFB_AUTOPOTION_SP_SET"), m_nSPRatio);
				strText += "%%";
				GLGaeaClient::GetInstance().GetCharacter()->SetSPRatio(m_nSPRatio);
				CInnerInterface::GetInstance().PrintMsgText ( NS_UITEXTCOLOR::GREENYELLOW, strText);
				GLCharacter* character=GLGaeaClient::GetInstance().GetCharacter();
				if ( character->m_pAutoPotion.m_bActive )
				{
					SAUTO_POTION settings=character->m_pAutoPotion;
					settings.m_nTab=0; // this window displays Q/W/E
					settings.m_nHPSet=m_nHPRatio;
					settings.m_nMPSet=m_nMPRatio;
					settings.m_nSPSet=m_nSPRatio;
					character->ReqAutoPotion(&settings);
				}
			}
		}
		break;

	case AUTOMATIC_POTION_TRAY:
		{
			if ( dwMsg & UIMSG_MOUSEIN_AUTOPOTIONSLOT )
				CInnerInterface::GetInstance().SetSnapItem();
		}
		break;

	case AUTOMATIC_POTION_CLOSE:
		{
			if ( CHECK_MOUSEIN_LBUPLIKE ( dwMsg ) ){
				CInnerInterface::GetInstance().HideGroup( GetWndID() );
			}
		}break;
	}

	/* Keep the standard title drag/focus behavior of CUIWindowEx. */
	CUIWindowEx::TranslateUIMessage( ControlID, dwMsg );
}

void CAutomaticPotionWindow::LoadAutoPotionConfig ()
{
	int nRatio = 1;
	float fPercent = 0.0f;

	GLCharacter* character=GLGaeaClient::GetInstance().GetCharacter();
	int m_fHPRatio = character->m_pAutoPotion.m_bActive ? character->m_pAutoPotion.m_nHPSet : character->m_fHPRatio;
	int m_fMPRatio = character->m_pAutoPotion.m_bActive ? character->m_pAutoPotion.m_nMPSet : character->m_fMPRatio;
	int m_fSPRatio = character->m_pAutoPotion.m_bActive ? character->m_pAutoPotion.m_nSPSet : character->m_fSPRatio;

	if ( m_fHPRatio < 1 )
		nRatio = 1;
	else
		nRatio = m_fHPRatio;
	fPercent = float(nRatio) / float(nCONTROLRATIO);
	m_nHPRatio=nRatio;
	m_pAutoPotionHPBar->SetPercent ( fPercent );

	if ( m_fMPRatio < 1 )
		nRatio = 1;
	else
		nRatio = m_fMPRatio;
	fPercent = float(nRatio) / float(nCONTROLRATIO);
	m_nMPRatio=nRatio;
	m_pAutoPotionMPBar->SetPercent ( fPercent );

	if ( m_fSPRatio < 1 )
		nRatio = 1;
	else
		nRatio = m_fSPRatio;
	fPercent = float(nRatio) / float(nCONTROLRATIO);
	m_nSPRatio=nRatio;
	m_pAutoPotionSPBar->SetPercent ( fPercent );
}

void CAutomaticPotionWindow::SetVisibleSingle( BOOL bVisible )
{
	CUIWindowEx::SetVisibleSingle ( bVisible );

	if( bVisible )
	{
		LoadAutoPotionConfig();
	}
}
