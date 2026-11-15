#include "StdAfx.h"
#include "PlayerRankingDisplay.h"
#include "PlayerRankingDisplayPage.h"
#include "BasicTextBox.h"
#include "d3dfont.h"
#include "GLGaeaClient.h"
#include "../UITextControl.h"
#include "../GameTextControl.h"
//#include "InnerInterface.h"
#include "../BasicTextButton.h" 

/*dmk14 player ranking update*/
#include "../BasicComboBox.h"
#include "../BasicComboBoxRollOver.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif


PlayerRankingDisplay::PlayerRankingDisplay()
	:	m_pSwPRankingText ( NULL )
	,	m_pPage_all ( NULL )
	,	m_pPage_BR (NULL )
	,	m_pPage_SW (NULL )
	,	m_pPage_AR (NULL )
	,	m_pPage_SM (NULL )
	,	m_pPage_EX (NULL )
	,	m_pCTFBaseLineBoxHead	( NULL )
	,	m_pCTFBaseLineBoxBody	( NULL )
	,	m_pCtfMyRankingPage ( NULL )
	//,	m_pClubTimeText			( NULL )
{
	memset ( m_pCtfRankingPage, 0, sizeof ( m_pCtfRankingPage ) );
}

PlayerRankingDisplay::~PlayerRankingDisplay()
{
}

void PlayerRankingDisplay::CreateSubControl ()
{
	CD3DFontPar* pFont = DxFontMan::GetInstance().LoadDxFont ( _DEFAULT_FONT, 9, _DEFAULT_FONT_SHADOW_FLAG );

	/*
	m_pPage_all = CreateTextButton23 ( "PLAYER_RANKING_BUTTON_ALL", PAGE_WHOLE, (char*)ID2GAMEWORD ( "PLAYER_RESULT_BUTTON", 0 ) );
	m_pPage_BR = CreateTextButton23 ( "PLAYER_RANKING_BUTTON_BR", PAGE_BR, (char*)ID2GAMEWORD ( "PLAYER_RESULT_BUTTON", 1 ) );
	m_pPage_SW = CreateTextButton23 ( "PLAYER_RANKING_BUTTON_SW", PAGE_SW, (char*)ID2GAMEWORD ( "PLAYER_RESULT_BUTTON", 2 ) );
	m_pPage_AR = CreateTextButton23 ( "PLAYER_RANKING_BUTTON_AR", PAGE_AR, (char*)ID2GAMEWORD ( "PLAYER_RESULT_BUTTON", 3 ) );
	m_pPage_SM = CreateTextButton23 ( "PLAYER_RANKING_BUTTON_SM", PAGE_SM, (char*)ID2GAMEWORD ( "PLAYER_RESULT_BUTTON", 4 ) );
	m_pPage_EX = CreateTextButton23 ( "PLAYER_RANKING_BUTTON_EX", PAGE_EX, (char*)ID2GAMEWORD ( "PLAYER_RESULT_BUTTON", 5 ) );
	*/

	m_pCTFBaseLineBoxHead = new CBasicLineBoxEx;
	m_pCTFBaseLineBoxHead->CreateSub ( this, "BASIC_LINE_BOX_EX_DIALOGUE_WHITE", UI_FLAG_XSIZE | UI_FLAG_YSIZE );
	m_pCTFBaseLineBoxHead->CreateBaseBoxWhiteOuter ( "PLAYER_RESULT_RANKSLOT_BASE" );
	m_pCTFBaseLineBoxHead->SetVisibleSingle ( TRUE );
	RegisterControl ( m_pCTFBaseLineBoxHead );

	m_pCTFBaseLineBoxBody = new CBasicLineBoxEx;
	m_pCTFBaseLineBoxBody->CreateSub ( this, "BASIC_LINE_BOX_EX_DIALOGUE_WHITE", UI_FLAG_XSIZE | UI_FLAG_YSIZE );
	m_pCTFBaseLineBoxBody->CreateBaseBoxWhiteOuter ( "PLAYER_RESULT_RANKSLOT_BODY" );
	m_pCTFBaseLineBoxBody->SetVisibleSingle ( TRUE );
	RegisterControl ( m_pCTFBaseLineBoxBody );

	for ( int i = 0; i < nMAXPAGE; i++ )
	{			
		m_pCtfRankingPage[i] = CreateRankPage ( PAGE_RANKING_0 + i, false );
		if(i==3)m_pCtfRankingPage[i]->SetVisibleSingle(TRUE);
		else m_pCtfRankingPage[i]->SetVisibleSingle(FALSE);
	}	

	m_pCtfMyRankingPage = CreateRankPage(PAGE_MYRANK,true);

	m_pSwPRankingText = new CBasicTextBox;
	m_pSwPRankingText->CreateSub ( this, "PLAYER_RANKING_TEXT" );
	m_pSwPRankingText->SetFont ( pFont );
	m_pSwPRankingText->SetTextAlign ( TEXT_ALIGN_LEFT );
	RegisterControl ( m_pSwPRankingText );	

	/*dmk14 player ranking update*/
	CBasicComboBox* pComboBox = NULL;
	CBasicComboBoxRollOver*	pComboBoxRollOver = NULL;

	pComboBox = new CBasicComboBox;
	pComboBox->CreateSub ( this, "BASIC_COMBOBOX", UI_FLAG_XSIZE, PKRANK_COMBO_OPEN );
	pComboBox->CreateBaseComboBox ( "PKRANK_COMBO_OPEN" );			
	RegisterControl ( pComboBox );
	m_pComboBoxTypeOpen = pComboBox;

	pComboBoxRollOver = new CBasicComboBoxRollOver;
	pComboBoxRollOver->CreateSub ( this, "BASIC_COMBOBOX_ROLLOVER", UI_FLAG_XSIZE | UI_FLAG_YSIZE, PKRANK_COMBO_ROLLOVER );
	pComboBoxRollOver->CreateBaseComboBoxRollOver ( "PKRANK_COMBO_ROLLOVER" );			
	pComboBoxRollOver->SetVisibleSingle ( FALSE );
	RegisterControl ( pComboBoxRollOver );
	m_pComboBoxTypeRollOver = pComboBoxRollOver;

	m_pComboBoxTypeRollOver->ClearText ();
	for ( int i = 0; i < nMAXRANK; i++ )
	{
		m_pComboBoxTypeRollOver->AddText( (char*)ID2GAMEWORD("RANKING_COMBO_OPTION", i) );
	}

	SetVisiblePage( 0 );
	m_pComboBoxTypeOpen->SetText ( (char*)ID2GAMEWORD("RANKING_COMBO_OPTION", 0) );
}


PlayerRankingDisplayPage* PlayerRankingDisplay::CreateRankPage( UIGUID ControlID, bool bMyRank )
{
	PlayerRankingDisplayPage* pRankPage = new PlayerRankingDisplayPage;
	if(!bMyRank) 
	{
		pRankPage->CreateSub ( this, "PLAYER_RESULT_RANKING", UI_FLAG_DEFAULT, ControlID );
		pRankPage->CreateSubControl ( 0, true );
	}
	else
	{
		pRankPage->CreateSub ( this, "PLAYER_RESULT_MYRANKING", UI_FLAG_DEFAULT, ControlID );
		pRankPage->CreateSubControl ( 0, false );
	}
	
	pRankPage->Init();
	RegisterControl ( pRankPage );
	return pRankPage;
}

CBasicTextButton*  PlayerRankingDisplay::CreateTextButton23 ( const char* szButton, UIGUID ControlID, const char* szText )
{
	const int nBUTTONSIZE = CBasicTextButton::SIZE23;
	CBasicTextButton* pTextButton = new CBasicTextButton;
	pTextButton->CreateSub ( this, "BASIC_TEXT_BUTTON23", UI_FLAG_XSIZE|UI_FLAG_YSIZE, ControlID );
	pTextButton->CreateBaseButton ( szButton, nBUTTONSIZE, CBasicButton::RADIO_FLIP, szText ,_DEFAULT_FONT_SHADOW_FLAG );
	RegisterControl ( pTextButton );
	return pTextButton;
}

CBasicTextButton*  PlayerRankingDisplay::CreateTextButton ( const char* szButton, UIGUID ControlID, const char* szText )
{
	const int nBUTTONSIZE = CBasicTextButton::SIZE19;
	CBasicTextButton* pTextButton = new CBasicTextButton;
	pTextButton->CreateSub ( this, "BASIC_TEXT_BUTTON19", UI_FLAG_XSIZE, ControlID );
	pTextButton->CreateBaseButton ( szButton, nBUTTONSIZE, CBasicButton::RADIO_FLIP, szText );
	pTextButton->SetFlip(FALSE);
	RegisterControl ( pTextButton );
	return pTextButton;
}

void PlayerRankingDisplay::Update ( int x, int y, BYTE LB, BYTE MB, BYTE RB, int nScroll, float fElapsedTime, BOOL bFirstControl )
{
	CUIWindowEx::Update ( x, y, LB, MB, RB, nScroll, fElapsedTime, bFirstControl );
}


void PlayerRankingDisplay::TranslateUIMessage( UIGUID ControlID, DWORD dwMsg )
{
	CUIWindowEx::TranslateUIMessage ( ControlID, dwMsg );

	switch ( ControlID )
	{
		/*dmk14 player ranking update*/
		case PKRANK_COMBO_OPEN:
		{
			if ( CHECK_MOUSE_IN ( dwMsg ) )
			{
				if ( dwMsg & UIMSG_LB_DOWN )
				{
					if( !m_pComboBoxTypeRollOver->IsVisible() )	m_pComboBoxTypeRollOver->SetVisibleSingle ( TRUE );
					else										m_pComboBoxTypeRollOver->SetVisibleSingle ( FALSE );
					m_pComboBoxTypeRollOver->SetScrollPercent ( 0.0f );				
				}
			}
		}
		break;

		case PKRANK_COMBO_ROLLOVER:
			{
				if ( CHECK_MOUSEIN_LBUPLIKE ( dwMsg ) )
				{				
					int nIndex = m_pComboBoxTypeRollOver->GetSelectIndex ();
					if ( nIndex < 0 ) return ;

					m_pComboBoxTypeRollOver->SetVisibleSingle ( FALSE );
					m_pComboBoxTypeOpen->SetText ( (char*)ID2GAMEWORD("RANKING_COMBO_OPTION", nIndex) );
					
					SetVisiblePage( nIndex );
				}
			}
			break;
	}
}

void PlayerRankingDisplay::SetVisiblePage( int page )
{

	/*dmk14 player ranking update*/
	EMCHARCLASS emClass = GLCC_NONE;
	switch (page )
	{
		case 0: emClass = GLCC_NONE;		break;
		case 1: emClass = GLCC_BRAWLER;		break;
		case 2: emClass = GLCC_SWORDSMAN;	break;
		case 3: emClass = GLCC_ARCHER;		break;
		case 4: emClass = GLCC_SHAMAN;		break;
		//case 5: emClass = GLCC_EXTREME;		break;
		//case 6: emClass = GLCC_GUNNER;		break;
		default: emClass = GLCC_NONE;		break;
	}

	bool bRankGold = false;
	if( page == 5 || page == 7 )		bRankGold = true;

	GLGaeaClient::GetInstance().ReqPlayerRankingInfo( emClass, bRankGold );

	/*
	m_pPage_all->SetFlip(false);
	m_pPage_BR->SetFlip(false);
    m_pPage_SW->SetFlip(false);
	m_pPage_AR->SetFlip(false);
	m_pPage_SM->SetFlip(false);
	m_pPage_EX->SetFlip(false);
	
	//for ( int i = 0; i < nMAXPAGE; i++ )
	//	m_pCtfRankingPage[i]->SetVisibleSingle( FALSE );

	if( page == 0 )	m_pPage_all->SetFlip(true);
	if( page == 1 )	m_pPage_BR->SetFlip(true);
	if( page == 2 )	m_pPage_SW->SetFlip(true);
	if( page == 3 )	m_pPage_AR->SetFlip(true);
	if( page == 4 )	m_pPage_SM->SetFlip(true);
	if( page == 5 )	m_pPage_EX->SetFlip(true);
	*/
}

/*dmk14 player ranking update*/
void PlayerRankingDisplay::RefreshSwPRanking( bool bRankGold )
{
	for ( int i = 0; i < nMAXPAGE; i++ )
		m_pCtfRankingPage[i]->RefreshRankSlot( false,i, bRankGold );
	m_pCtfMyRankingPage->RefreshRankSlot( true,0, bRankGold );
}