#include "StdAfx.h"
#include "ChangeFeedStyleWindow.h"
#include "InnerInterface.h"

#include "d3dfont.h"
#include "BasicTextButton.h"
#include "BasicLineBox.h"
#include "BasicTextBox.h"

#include "GLGaeaClient.h"
#include "UITextControl.h"
#include "GameTextControl.h"

#include "BasicAnimationBox.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

/* 8-5-23 Change Feed Style - ufdev */

CChangeFeedStyleWindow::CChangeFeedStyleWindow(void)
: m_pButtonClose(NULL)
, m_pButtonSave(NULL)
, m_pInfoTitle(NULL)
, m_pInfoDesc(NULL)
, m_nSelectedStyle( -1 )
, m_nSelectedLastStyle( -1 )
{
	for( int i=0; i<CHANGE_FEED_STYLE_WINDOW_SIZE; ++i )
	{
		m_pTypeColor_Off[i] = NULL;
		m_pTypeColor_On[i] = NULL;
		m_pTypeColor_Box[i] = NULL;
		m_pTypeColor_Focus[i] = NULL;
	}
}

CChangeFeedStyleWindow::~CChangeFeedStyleWindow(void)
{
}

void CChangeFeedStyleWindow::CreateSubControl()
{
	CD3DFontPar* pFont12 = DxFontMan::GetInstance().LoadDxFont ( _DEFAULT_FONT, 12, _DEFAULT_FONT_SHADOW_FLAG );
	CD3DFontPar* pFont15 = DxFontMan::GetInstance().LoadDxFont ( _DEFAULT_FONT, 15, _DEFAULT_FONT_SHADOW_FLAG );
	CD3DFontPar* pFont08 = DxFontMan::GetInstance().LoadDxFont ( _DEFAULT_FONT, 8, _DEFAULT_FONT_SHADOW_FLAG );
	CD3DFontPar* pFont9 = DxFontMan::GetInstance().LoadDxFont ( _DEFAULT_FONT, 8, _DEFAULT_FONT_SHADOW_FLAG );

	CBasicLineBox* pBasicLineBox = new CBasicLineBox;
	pBasicLineBox->CreateSub ( this, "BASIC_LINE_BOX_QUEST_LIST", UI_FLAG_XSIZE | UI_FLAG_YSIZE );
	pBasicLineBox->CreateBaseBoxQuestList ( "RAN_CHANGE_FEED_STYLE_WINDOW_LINE" );
	RegisterControl ( pBasicLineBox );

	/*pBasicLineBox = new CBasicLineBox;
	pBasicLineBox->CreateSub ( this, "BASIC_LINE_BOX_QUEST_LIST", UI_FLAG_XSIZE | UI_FLAG_YSIZE );
	pBasicLineBox->CreateBaseBoxQuestList ( "RAN_CHANGE_FEED_STYLE_PREVIEW_LINE" );
	RegisterControl ( pBasicLineBox );*/

	pBasicLineBox = new CBasicLineBox;
	pBasicLineBox->CreateSub ( this, "BASIC_LINE_BOX_QUEST_LIST", UI_FLAG_XSIZE | UI_FLAG_YSIZE );
	pBasicLineBox->CreateBaseBoxQuestList ( "RAN_CHANGE_FEED_STYLE_INFORMATION_LINE" );
	RegisterControl ( pBasicLineBox );



	std::string strAnimate1[CHANGE_FEED_STYLE_WINDOW_SIZE] = 
	{
		"RAN_CHANGE_FEED_STYLE_ANIMATE_GREEN1",
			"RAN_CHANGE_FEED_STYLE_ANIMATE_PINK1",
			"RAN_CHANGE_FEED_STYLE_ANIMATE_RED1",
			"RAN_CHANGE_FEED_STYLE_ANIMATE_BLUE1",
			"RAN_CHANGE_FEED_STYLE_ANIMATE_PURPLE1",
			"RAN_CHANGE_FEED_STYLE_ANIMATE_ORANGE1",
	};
	std::string strAnimate2[CHANGE_FEED_STYLE_WINDOW_SIZE] = 
	{
		"RAN_CHANGE_FEED_STYLE_ANIMATE_GREEN2",
			"RAN_CHANGE_FEED_STYLE_ANIMATE_PINK2",
			"RAN_CHANGE_FEED_STYLE_ANIMATE_RED2",
			"RAN_CHANGE_FEED_STYLE_ANIMATE_BLUE2",
			"RAN_CHANGE_FEED_STYLE_ANIMATE_PURPLE2",
			"RAN_CHANGE_FEED_STYLE_ANIMATE_ORANGE2",
	};
	std::string strAnimate3[CHANGE_FEED_STYLE_WINDOW_SIZE] = 
	{
		"RAN_CHANGE_FEED_STYLE_ANIMATE_GREEN3",
			"RAN_CHANGE_FEED_STYLE_ANIMATE_PINK3",
			"RAN_CHANGE_FEED_STYLE_ANIMATE_RED3",
			"RAN_CHANGE_FEED_STYLE_ANIMATE_BLUE3",
			"RAN_CHANGE_FEED_STYLE_ANIMATE_PURPLE3",
			"RAN_CHANGE_FEED_STYLE_ANIMATE_ORANGE3",
	};
	std::string strAnimate4[CHANGE_FEED_STYLE_WINDOW_SIZE] = 
	{
		"RAN_CHANGE_FEED_STYLE_ANIMATE_GREEN4",
			"RAN_CHANGE_FEED_STYLE_ANIMATE_PINK4",
			"RAN_CHANGE_FEED_STYLE_ANIMATE_RED4",
			"RAN_CHANGE_FEED_STYLE_ANIMATE_BLUE4",
			"RAN_CHANGE_FEED_STYLE_ANIMATE_PURPLE4",
			"RAN_CHANGE_FEED_STYLE_ANIMATE_ORANGE4",
	};

	std::string strSchoolOff[CHANGE_FEED_STYLE_WINDOW_SIZE] = 
	{
		"RAN_CHANGE_FEED_STYLE_OFF_ONE",
		"RAN_CHANGE_FEED_STYLE_OFF_TWO",
		"RAN_CHANGE_FEED_STYLE_OFF_THREE",
		"RAN_CHANGE_FEED_STYLE_OFF_FOUR",
		"RAN_CHANGE_FEED_STYLE_OFF_FIVE",
		"RAN_CHANGE_FEED_STYLE_OFF_SIX",
	};

	std::string strSchoolOn[CHANGE_FEED_STYLE_WINDOW_SIZE] = 
	{
		"RAN_CHANGE_FEED_STYLE_ON_ONE",
		"RAN_CHANGE_FEED_STYLE_ON_TWO",
		"RAN_CHANGE_FEED_STYLE_ON_THREE",
		"RAN_CHANGE_FEED_STYLE_ON_FOUR",
		"RAN_CHANGE_FEED_STYLE_ON_FIVE",
		"RAN_CHANGE_FEED_STYLE_ON_SIX",
	};

	std::string strSchoolBox[CHANGE_FEED_STYLE_WINDOW_SIZE] = 
	{
		"RAN_CHANGE_FEED_STYLE_BOX_ONE",
		"RAN_CHANGE_FEED_STYLE_BOX_TWO",
		"RAN_CHANGE_FEED_STYLE_BOX_THREE",
		"RAN_CHANGE_FEED_STYLE_BOX_FOUR",
		"RAN_CHANGE_FEED_STYLE_BOX_FIVE",
		"RAN_CHANGE_FEED_STYLE_BOX_SIX",
	};

	std::string strSchoolFocus[CHANGE_FEED_STYLE_WINDOW_SIZE] = 
	{
		"RAN_CHANGE_FEED_STYLE_FOCUS_ONE",
		"RAN_CHANGE_FEED_STYLE_FOCUS_TWO",
		"RAN_CHANGE_FEED_STYLE_FOCUS_THREE",
		"RAN_CHANGE_FEED_STYLE_FOCUS_FOUR",
		"RAN_CHANGE_FEED_STYLE_FOCUS_FIVE",
		"RAN_CHANGE_FEED_STYLE_FOCUS_SIX",
	};

	for( int i=0; i<CHANGE_FEED_STYLE_WINDOW_SIZE; ++i )
	{

		m_pTypeColor_Off[i] = new CUIControl;
		m_pTypeColor_Off[i]->CreateSub ( this, strSchoolOff[i].c_str() );	
		m_pTypeColor_Off[i]->SetVisibleSingle ( FALSE );
		RegisterControl ( m_pTypeColor_Off[i] );

		m_pTypeFeed_Animate[i] = new CBasicAnimationBox;
		m_pTypeFeed_Animate[i]->CreateSubEx(this, strSchoolFocus[i].c_str());
		m_pTypeFeed_Animate[i]->CreateAni(strAnimate1[i].c_str(), CBasicAnimationBox::NORMAL_ANI);
		m_pTypeFeed_Animate[i]->AddAni(strAnimate2[i].c_str());
		m_pTypeFeed_Animate[i]->AddAni(strAnimate3[i].c_str());
		m_pTypeFeed_Animate[i]->AddAni(strAnimate4[i].c_str());
		m_pTypeFeed_Animate[i]->SetAniTime(0.1f);
		m_pTypeFeed_Animate[i]->SetEndTime(4.0f);
		m_pTypeFeed_Animate[i]->SetLoop(TRUE);
		RegisterControl( m_pTypeFeed_Animate[i] );

		m_pTypeColor_Focus[i] = new CUIControl;
		m_pTypeColor_Focus[i]->CreateSub ( this, strSchoolFocus[i].c_str(), UI_FLAG_XSIZE | UI_FLAG_YSIZE, CHANGE_FEED_STYLE_WINDOW_SELECT_ONE + i );	
		m_pTypeColor_Focus[i]->SetVisibleSingle ( FALSE );
		RegisterControl ( m_pTypeColor_Focus[i] );

		m_pTypeColor_On[i] = new CUIControl;
		m_pTypeColor_On[i]->CreateSub ( this, strSchoolOn[i].c_str() );	
		m_pTypeColor_On[i]->SetVisibleSingle ( FALSE );
		RegisterControl ( m_pTypeColor_On[i] );

		m_pTypeColor_Box[i] = new CUIControl;
		m_pTypeColor_Box[i]->CreateSub ( this, strSchoolBox[i].c_str() );	
		m_pTypeColor_Box[i]->SetVisibleSingle ( FALSE );
		RegisterControl ( m_pTypeColor_Box[i] );
	}

	m_pInfoDesc = new CBasicTextBox;
	m_pInfoDesc->CreateSub ( this, "RAN_CHANGE_FEED_STYLE_INFORMATION_TEXT", UI_FLAG_DEFAULT );
	m_pInfoDesc->SetFont ( pFont9 );
	m_pInfoDesc->SetTextAlign ( TEXT_ALIGN_CENTER_X | TEXT_ALIGN_CENTER_Y );		
	RegisterControl ( m_pInfoDesc );	


	m_pButtonSave = new CBasicTextButton;
	m_pButtonSave->CreateSub ( this, "BASIC_TEXT_BUTTON18", UI_FLAG_XSIZE, CHANGE_FEED_STYLE_WINDOW_BUTTON_SAVE );
	m_pButtonSave->CreateBaseButton ( "RAN_CHANGE_FEED_STYLE_OK", CBasicTextButton::SIZE18, CBasicButton::CLICK_FLIP, ID2GAMEWORD("RAN_CHANGE_FEED_STYLE_WINDOW", 2 ) );
	RegisterControl ( m_pButtonSave );

	m_pButtonClose = new CBasicTextButton;
	m_pButtonClose->CreateSub ( this, "BASIC_TEXT_BUTTON18", UI_FLAG_XSIZE, CHANGE_FEED_STYLE_WINDOW_BUTTON_CANCEL );
	m_pButtonClose->CreateBaseButton ( "RAN_CHANGE_FEED_STYLE_CANCEL", CBasicTextButton::SIZE18, CBasicButton::CLICK_FLIP, ID2GAMEWORD("RAN_CHANGE_FEED_STYLE_WINDOW", 1 ) );
	RegisterControl ( m_pButtonClose );

	ResetAll();
}

void CChangeFeedStyleWindow::TranslateUIMessage( UIGUID cID, DWORD dwMsg )
{
	CUIWindowEx::TranslateUIMessage( cID, dwMsg );

	switch ( cID )
	{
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


	case CHANGE_FEED_STYLE_WINDOW_SELECT_ONE:
	case CHANGE_FEED_STYLE_WINDOW_SELECT_TWO:
	case CHANGE_FEED_STYLE_WINDOW_SELECT_THREE:
	case CHANGE_FEED_STYLE_WINDOW_SELECT_FOUR:
	case CHANGE_FEED_STYLE_WINDOW_SELECT_FIVE:
	case CHANGE_FEED_STYLE_WINDOW_SELECT_SIX:
		{
			if ( CHECK_MOUSE_IN ( dwMsg ) ) 
			{
				int nSelect = cID - CHANGE_FEED_STYLE_WINDOW_SELECT_ONE;
				StyleMouseIn( nSelect );

				if ( CHECK_MOUSEIN_LBUPLIKE ( dwMsg ) ){
					StyleSelect( nSelect );
					SetAnimation( nSelect );
				}
			}

		}break;

	case CHANGE_FEED_STYLE_WINDOW_BUTTON_SAVE:
		{
			if ( CHECK_MOUSEIN_LBUPLIKE ( dwMsg ) )
			{
				if ( m_nSelectedStyle >= 0 && m_nSelectedStyle < CHANGE_FEED_STYLE_WINDOW_SIZE )
				{
					if ( GLGaeaClient::GetInstance().GetCharacter()->m_wFeedStyle == (WORD)m_nSelectedStyle+1 ){
						CInnerInterface::GetInstance().PrintMsgTextDlg ( NS_UITEXTCOLOR::DISABLE, ID2GAMEINTEXT("EMFB_CHANGE_FEED_STYLE_SAME_COLOR") );
					}else{
						GLGaeaClient::GetInstance().GetCharacter()->ReqChangeFeedStyleMsg( (WORD)m_nSelectedStyle+1 );
						CInnerInterface::GetInstance().HideGroup( GetWndID() );
					}
				}else{
					CInnerInterface::GetInstance().PrintMsgTextDlg ( NS_UITEXTCOLOR::DISABLE, ID2GAMEINTEXT("EMFB_CHANGE_FEED_STYLE_NOT_SELECTED") );
				}
			}
		}break;

	case CHANGE_FEED_STYLE_WINDOW_BUTTON_CANCEL:
		{
			if ( CHECK_MOUSEIN_LBUPLIKE ( dwMsg ) ){
				CInnerInterface::GetInstance().HideGroup( GetWndID() );
			}
		}break;

	};

}

void CChangeFeedStyleWindow::Update ( int x ,int y, BYTE LB, BYTE MB, BYTE RB, int nScroll, float fElapsedTime, BOOL bFirstControl )
{
	for( int i=0; i<CHANGE_FEED_STYLE_WINDOW_SIZE; ++i )
	{
		m_pTypeColor_Box[i]->SetVisibleSingle( FALSE );
	}

	CUIWindowEx::Update ( x, y, LB, MB, RB, nScroll, fElapsedTime, bFirstControl );

	if ( m_nSelectedStyle != m_nSelectedLastStyle )
	{
		UpdateUI();
		m_nSelectedLastStyle = m_nSelectedStyle;
	}
}

void CChangeFeedStyleWindow::SetVisibleSingle( BOOL bVisible )
{
	CUIWindowEx::SetVisibleSingle( bVisible );

	if( bVisible )
	{
		ResetAll();
	}
	else
	{

	}
}

void CChangeFeedStyleWindow::ResetAll()
{
	m_nSelectedStyle = -1;

	for( int i=0; i<CHANGE_FEED_STYLE_WINDOW_SIZE; ++i )
	{
		m_pTypeColor_Off[i]->SetVisibleSingle( TRUE );
		m_pTypeColor_On[i]->SetVisibleSingle( FALSE );
		m_pTypeColor_Box[i]->SetVisibleSingle( FALSE );
		m_pTypeColor_Focus[i]->SetVisibleSingle( TRUE );
		m_pTypeFeed_Animate[i]->SetVisibleSingle(FALSE);
	}

	m_pInfoDesc->ClearText();

}

void CChangeFeedStyleWindow::UpdateUI()
{
	const GLCHARLOGIC& sCharData = GLGaeaClient::GetInstance().GetCharacterLogic ();

	for( int i=0; i<CHANGE_FEED_STYLE_WINDOW_SIZE; ++i )
	{
		m_pTypeColor_Off[i]->SetVisibleSingle( TRUE );
		m_pTypeColor_On[i]->SetVisibleSingle( FALSE );
	}

	m_pInfoDesc->ClearText();

	if ( m_nSelectedStyle >= 0 && m_nSelectedStyle < CHANGE_FEED_STYLE_WINDOW_SIZE )
	{
		m_pTypeColor_On[m_nSelectedStyle]->SetVisibleSingle( TRUE );

		m_pInfoDesc->SetText ( ID2GAMEINTEXT("CHANGE_FEED_STYLE_INFORMATION"), NS_UITEXTCOLOR::WHITE );
	}
}

void CChangeFeedStyleWindow::StyleSelect( int nSelect )
{
	if ( nSelect < 0 )	return;
	if ( nSelect >= CHANGE_FEED_STYLE_WINDOW_SIZE )	return;
	if ( nSelect == m_nSelectedStyle )	return;

	m_nSelectedStyle = nSelect;
}

void CChangeFeedStyleWindow::StyleMouseIn( int nSelect )
{
	if ( nSelect < 0 )	return;
	if ( nSelect >= CHANGE_FEED_STYLE_WINDOW_SIZE )	return;
	m_pTypeColor_Box[nSelect]->SetVisibleSingle( TRUE );
}

void CChangeFeedStyleWindow::SetAnimation(int nSelect)
{
	if ( nSelect < 0 )	return;
	if ( nSelect >= CHANGE_FEED_STYLE_WINDOW_SIZE )	return;
	m_pTypeFeed_Animate[nSelect]->InitAnimateFrame();
	m_pTypeFeed_Animate[nSelect]->SetPause(FALSE);
	m_pTypeFeed_Animate[nSelect]->SetVisibleSingle( TRUE );
}