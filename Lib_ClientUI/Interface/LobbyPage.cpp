#include "StdAfx.h"

#include "LobbyPage.h"
#include "BasicTextButton.h"
#include "GameTextControl.h"
#include "BasicTextBoxEx.h"
#include "BasicScrollBarEx.h"
#include "./BasicScrollThumbFrame.h"
#include "UITextControl.h"
#include "../Lib_Engine/DxCommon/DxFontMan.h"
#include "ModalWindow.h"
#include "OuterInterface.h"
#include "DxGlobalStage.h"
#include "RANPARAM.h"

#include "BasicLineBox.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

CLobbyPage::CLobbyPage () 
	:	m_pServerList ( NULL )
	,	m_pAgreeButton ( NULL )
{
}

CLobbyPage::~CLobbyPage ()
{
}

void CLobbyPage::CreateSubControl ()
{
	CD3DFontPar* pFont9 = DxFontMan::GetInstance().LoadDxFont ( _DEFAULT_FONT, 9, _DEFAULT_FONT_SHADOW_FLAG );
	const int nBUTTONSIZE = CBasicTextButton::SIZE18;

	CBasicLineBox* pBasicLineBox = new CBasicLineBox;
	pBasicLineBox->CreateSub ( this, "BASIC_LINE_BOX_OUTER", UI_FLAG_XSIZE | UI_FLAG_YSIZE );
	pBasicLineBox->CreateBaseBoxOuter ( "LOBBY_PAGE_BG" );
	RegisterControl ( pBasicLineBox );

	CBasicTextButton* pAgreeButton = new CBasicTextButton;
	pAgreeButton->CreateSub ( this, "BASIC_TEXT_BUTTON18", UI_FLAG_XSIZE, BUTTON_AGREE );
	pAgreeButton->CreateBaseButton ( "LOBBY_PAGE_AGREE", nBUTTONSIZE, CBasicButton::CLICK_FLIP, (char*)ID2GAMEWORD ( "LOBBY_PAGE_WORD", 1 ) );
	RegisterControl ( pAgreeButton );

	/*
	CBasicTextBox* pTextBox = new CBasicTextBox;
	pTextBox->Create ( LOBBY_MESSAGE, "LOBBY_MESSAGE", UI_FLAG_XSIZE | UI_FLAG_YSIZE );
	pTextBox->SetFont ( pFont9 );
	pTextBox->SetTextAlign ( TEXT_ALIGN_CENTER_X | TEXT_ALIGN_CENTER_Y );
	pTextBox->SetLineInterval ( 5.0f );
	RegisterControl ( pTextBox );		
	pTextBox->AddText ( ID2GAMEEXTEXT ( "LOBBY_MESSAGE_SENTENSE" ) );
	*/

	CBasicTextBox* pTextBox = NULL;
	pTextBox = CreateStaticControl ( "LOBBY_MESSAGE", pFont9, NS_UITEXTCOLOR::WHITE, TEXT_ALIGN_CENTER_X | TEXT_ALIGN_CENTER_Y );
	pTextBox->SetOneLineText ( (char*) ID2GAMEEXTEXT ( "LOBBY_MESSAGE_SENTENSE" ) );

}

void CLobbyPage::Update ( int x, int y, BYTE LB, BYTE MB, BYTE RB, int nScroll, float fElapsedTime, BOOL bFirstControl )
{
	if ( !IsVisible () ) return ;

	CUIWindow::Update ( x, y, LB, MB, RB, nScroll, fElapsedTime, bFirstControl );

}

void CLobbyPage::TranslateUIMessage ( UIGUID ControlID, DWORD dwMsg )
{
	CUIWindow::TranslateUIMessage ( ControlID, dwMsg );

	switch ( ControlID )
	{
	case BUTTON_AGREE:
		{
			if ( CHECK_KEYFOCUSED ( dwMsg ) || CHECK_MOUSEIN_LBUPLIKE ( dwMsg ) )
			{
				COuterInterface::GetInstance().ToSelectServerPage ( GetWndID () );
			}
		}
		break;
	}

}