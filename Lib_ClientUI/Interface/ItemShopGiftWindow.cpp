#include "StdAfx.h"
#include "ItemShopGiftWindow.h"

#include "ItemShopGiftPage.h"

#include "GameTextControl.h"
#include "BasicTextButton.h"
#include "InnerInterface.h"
#include "BasicLineBox.h"
#include "GLGaeaClient.h"
#include "BasicTextBox.h"

#include "../Lib_Engine/DxCommon/DxFontMan.h"
#include "UITextControl.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

/*10-6-2023 Item Shop Gifting System - ufdev*/

CItemShopGiftWindow::CItemShopGiftWindow ()
	: m_pNORMAL_TAB_BUTTON( NULL )
    , m_pBLOCK_TAB_BUTTON( NULL )
	, m_pRECEIVE_TAB_BUTTON( NULL )
	, m_pSEND_TAB_BUTTON( NULL )
	, m_pNormalPage( NULL )
{
}

CItemShopGiftWindow::~CItemShopGiftWindow ()
{
}

void CItemShopGiftWindow::CreateSubControl ()
{
	D3DCOLOR dwColor = NS_UITEXTCOLOR::DEFAULT;
	CD3DFontPar* pFont = DxFontMan::GetInstance().LoadDxFont ( _DEFAULT_FONT, 12, _DEFAULT_FONT_SHADOW_FLAG );

	CBasicLineBox* pBasicLineBox = new CBasicLineBox;
	pBasicLineBox->CreateSub ( this, "BASIC_LINE_BOX_BODY_OUTER", UI_FLAG_XSIZE | UI_FLAG_YSIZE );
	pBasicLineBox->CreateBaseBoxOuterWhite( "ITEM_SHOP_GIFT_WINDOW_LINEBOX" );
	RegisterControl ( pBasicLineBox );

	pBasicLineBox = new CBasicLineBox;
	pBasicLineBox->CreateSub ( this, "BASIC_LINE_BOX_BODY_OUTER", UI_FLAG_XSIZE | UI_FLAG_YSIZE );
	pBasicLineBox->CreateBaseBoxOuterWhite( "ITEM_SHOP_GIFT_WINDOW_FRIEND_LINEBOX" );
	RegisterControl ( pBasicLineBox );

	CBasicTextBox* pTextBox = NULL;
	pTextBox = CreateStaticControl ( "ITEM_SHOP_GIFT_ITEM_SELECT_STATIC", pFont, TEXT_ALIGN_CENTER_X | TEXT_ALIGN_CENTER_Y );
	pTextBox->AddText ( ID2GAMEINTEXT("ITEM_SHOP_GIFT_ITEM_SELECT"), NS_UITEXTCOLOR::WHITE );

	m_pNormalPage = new CItemShopGiftPage;
	m_pNormalPage->CreateSub ( this, "ITEM_SHOP_GIFT_FRIEND_PAGE", UI_FLAG_DEFAULT, FRIEND_NORMAL_PAGE );
	m_pNormalPage->CreateSubControl ();
	RegisterControl ( m_pNormalPage );

	//ChangePage ( FRIEND_NORMAL_TAB_BUTTON );
}

CBasicTextBox* CItemShopGiftWindow::CreateStaticControl ( char* szControlKeyword, CD3DFontPar* pFont, int nAlign, const UIGUID& cID )
{
	CBasicTextBox* pStaticText = new CBasicTextBox;
	pStaticText->CreateSub ( this, szControlKeyword, UI_FLAG_DEFAULT, cID );
	pStaticText->SetFont ( pFont );
	pStaticText->SetTextAlign ( nAlign );	
	RegisterControl ( pStaticText );

	return pStaticText;
}

CBasicTextButton* CItemShopGiftWindow::CreateTextButton19 ( char* szButton, UIGUID ControlID , char* szText )
{
	CBasicTextButton* pTextButton = new CBasicTextButton;
	pTextButton->CreateSub ( this, "BASIC_TEXT_BUTTON191", UI_FLAG_XSIZE, ControlID );
	pTextButton->CreateBaseButton ( szButton, CBasicTextButton::SIZE19_RECT, CBasicButton::RADIO_FLIP, szText );
	pTextButton->SetAlignFlag ( UI_FLAG_BOTTOM );
	pTextButton->SetFlip ( TRUE );
	RegisterControl ( pTextButton );

	return pTextButton;
}

void CItemShopGiftWindow::TranslateUIMessage ( UIGUID cID, DWORD dwMsg )
{
	CUIWindowEx::TranslateUIMessage ( cID, dwMsg );

	switch ( cID )
	{
	case ET_CONTROL_TITLE:
	case ET_CONTROL_TITLE_F:
		{
			if ( (dwMsg & UIMSG_LB_DUP) && CHECK_MOUSE_IN ( dwMsg ) )
			{
				CInnerInterface::GetInstance().SetDefaultPosInterface( ITEMSHOP_GIFT_WINDOW );
			}
		}
		break;
	/*case FRIEND_NORMAL_TAB_BUTTON:
		{
			if ( CHECK_MOUSE_IN ( dwMsg ) )
			{
				if ( UIMSG_LB_DOWN & dwMsg ) ChangePage ( cID );
			}
		}
		break;*/
	}
}

/*
void CItemShopGiftWindow::ChangePage ( const UIGUID& cClickButton )
{
	{
		m_pNORMAL_TAB_BUTTON->SetFlip( FALSE );
	}

	{
		m_pNormalPage->SetVisibleSingle( FALSE );
	}

	CBasicTextButton* pVisibleButton( NULL );
	CUIControl* pVisiblePage( NULL );

	switch ( cClickButton )
	{
	case FRIEND_NORMAL_TAB_BUTTON:
		{
			pVisibleButton = m_pNORMAL_TAB_BUTTON;
			pVisiblePage = m_pNormalPage;
		}
		break;
	}

	if ( pVisibleButton && pVisiblePage )
	{
		pVisibleButton->SetFlip( TRUE );
		pVisiblePage->SetVisibleSingle( TRUE );
	}
}
*/

void  CItemShopGiftWindow::LoadFriendList ()
{
	if ( m_pNormalPage->IsVisible () )	m_pNormalPage->LoadFriendList ();
}

const CString& CItemShopGiftWindow::GET_FRIEND_NAME () const
{
	return m_pNormalPage->GET_FRIEND_NAME ();
}

void CItemShopGiftWindow::SetVisibleSingle ( BOOL bVisible )
{
	CUIGroup::SetVisibleSingle ( bVisible );

	if( bVisible )
	{
		GLGaeaClient::GetInstance().GetCharacter()->ReqFriendWindowOpen( true );

		if( m_pNormalPage->IsVisible() )		m_pNormalPage->SetVisibleSingle( TRUE );
	}
	else
	{
		GLGaeaClient::GetInstance().GetCharacter()->ReqFriendWindowOpen( false );
	}
}

SFRIEND & CItemShopGiftWindow::GetFriendSMSInfo()
{ 
	return m_pNormalPage->GetFriendInfo(); 
}