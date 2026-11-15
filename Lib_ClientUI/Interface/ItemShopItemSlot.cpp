#include "StdAfx.h"
#include "ItemShopItemSlot.h"

#include "BasicLineBox.h"
#include "./BasicTextBox.h"
#include "ItemImage.h"
#include "BasicTextButton.h"

#include "UITextControl.h"
#include "GameTextControl.h"
#include "GLItemMan.h"
#include "GLItem.h"

#include "../Lib_Engine/DxCommon/d3dfont.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

CItemShopItemSlot::CItemShopItemSlot ()
	: m_pSelectImage(NULL)
	, m_pTextName(NULL)
	, m_pTextPrice(NULL)
	, m_pTextStock(NULL)
	, m_pTextDPrice(NULL)
	, m_pTextDiscount(NULL)
	, m_pItemImage(NULL)
	, m_pBuyButton(NULL)
	, m_sItemShopItem( ITEMSHOP() )
{
}

CItemShopItemSlot::~CItemShopItemSlot ()
{
}

void CItemShopItemSlot::CreateSubControl ()
{
	CD3DFontPar* pFont8 = DxFontMan::GetInstance().LoadDxFont ( _DEFAULT_FONT, 8, _DEFAULT_FONT_FLAG );
	CD3DFontPar* pFont9S = DxFontMan::GetInstance().LoadDxFont ( _DEFAULT_FONT, 9, _DEFAULT_FONT_SHADOW_FLAG );
	CD3DFontPar* pFont10 = DxFontMan::GetInstance().LoadDxFont ( _DEFAULT_FONT, 10, _DEFAULT_FONT_SHADOW_FLAG );

	CBasicLineBox* pBasicLineBox = new CBasicLineBox;
	pBasicLineBox->CreateSub ( this, "BASIC_LINE_BOX_QUEST_LIST", UI_FLAG_XSIZE | UI_FLAG_YSIZE );
	pBasicLineBox->CreateBaseBoxQuestList( "ITEM_SHOP_ITEM_LIST_NODE_BACK_RN" );
	RegisterControl ( pBasicLineBox );

	m_pSelectImage = new CUIControl;
	m_pSelectImage->CreateSub ( this, "ITEM_SHOP_ITEM_LIST_NODE_SELECT_RN", UI_FLAG_XSIZE | UI_FLAG_YSIZE );
	m_pSelectImage->SetVisibleSingle( FALSE );
	RegisterControl ( m_pSelectImage );

	m_pTextName = new CBasicTextBox;
	m_pTextName->CreateSub ( this, "ITEM_SHOP_ITEM_LIST_NODE_NAME_RN" );
	m_pTextName->SetFont ( pFont10 );
	m_pTextName->SetTextAlign( TEXT_ALIGN_LEFT );
	RegisterControl ( m_pTextName );

	m_pDiscountBanner =  new CUIControl;
	m_pDiscountBanner->CreateSub ( this, "ITEM_SHOP_ITEM_LIST_NODE_DBANNER_RN", UI_FLAG_DEFAULT );	
	m_pDiscountBanner->SetVisibleSingle( FALSE );
	RegisterControl ( m_pDiscountBanner );

	m_pTextPrice = new CBasicTextBox;
	m_pTextPrice->CreateSub ( this, "ITEM_SHOP_ITEM_LIST_NODE_PRICE_RN" );
	m_pTextPrice->SetFont ( pFont8 );
	m_pTextPrice->SetTextAlign( TEXT_ALIGN_LEFT | TEXT_ALIGN_CENTER_Y );
	RegisterControl ( m_pTextPrice );

	m_pTextStock = new CBasicTextBox;
	m_pTextStock->CreateSub ( this, "ITEM_SHOP_ITEM_LIST_NODE_STOCK_RN" );
	m_pTextStock->SetFont ( pFont8 );
	m_pTextStock->SetTextAlign( TEXT_ALIGN_LEFT | TEXT_ALIGN_CENTER_Y );
	RegisterControl ( m_pTextStock );

	m_pTextDPrice = new CBasicTextBox;
	m_pTextDPrice->CreateSub ( this, "ITEM_SHOP_ITEM_LIST_NODE_DPRICE_RN" );
	m_pTextDPrice->SetFont ( pFont8 );
	m_pTextDPrice->SetTextAlign( TEXT_ALIGN_LEFT | TEXT_ALIGN_CENTER_Y );
	RegisterControl ( m_pTextDPrice );

	m_pTextDiscount = new CBasicTextBox;
	m_pTextDiscount->CreateSub ( this, "ITEM_SHOP_ITEM_LIST_NODE_DISCOUNT_RN" );
	m_pTextDiscount->SetFont ( pFont8 );
	m_pTextDiscount->SetTextAlign( TEXT_ALIGN_LEFT | TEXT_ALIGN_CENTER_Y );
	RegisterControl ( m_pTextDiscount );

	m_pDiscountImage =  new CUIControl;
	m_pDiscountImage->CreateSub ( this, "ITEM_SHOP_ITEM_LIST_NODE_SLASHPRICE_RN", UI_FLAG_DEFAULT );	
	m_pDiscountImage->SetVisibleSingle( FALSE );
	RegisterControl ( m_pDiscountImage );

	m_pItemImage = new CItemImage;
	m_pItemImage->CreateSub ( this, "ITEM_SHOP_ITEM_LIST_NODE_IMAGE_RN", UI_FLAG_DEFAULT, ITEM_SHOP_SLOT_ITEM_IMAGE );
	m_pItemImage->CreateSubControl ();
	RegisterControl ( m_pItemImage );

}

void CItemShopItemSlot::LayoutWideCard ()
{
	const float width=GetLocalPos().sizeX;
	m_pItemImage->SetLocalPos(UIRECT(9,10,35,35));
	m_pTextName->SetLocalPos(UIRECT(53,5,width-97,17));
	m_pTextPrice->SetLocalPos(UIRECT(53,22,108,17));
	m_pTextStock->SetLocalPos(UIRECT(53,38,108,16));
	m_pTextDPrice->SetLocalPos(UIRECT(166,22,88,17));
	m_pTextDiscount->SetLocalPos(UIRECT(166,38,56,16));
	m_pDiscountImage->SetLocalPos(UIRECT(54,30,90,2));
	m_pDiscountBanner->SetLocalPos(UIRECT(width-38,0,38,38));

	m_pBuyButton = new CBasicTextButton;
	m_pBuyButton->CreateSub( this, "BASIC_TEXT_BUTTON18", UI_FLAG_XSIZE, ITEM_SHOP_SLOT_BUY );
	m_pBuyButton->CreateBaseButton( "ITEM_SHOP_BUTTON_CART_PURCHASE_RN", CBasicTextButton::SIZE18,
		CBasicButton::CLICK_FLIP, ID2GAMEWORD( "ITEM_SHOP_TEXT", 1 ) );
	const UIRECT original = m_pBuyButton->GetLocalPos();
	const UIRECT buttonRect( width-70, 38, 64, 18 );
	m_pBuyButton->AlignSubControl( original, buttonRect );
	m_pBuyButton->SetLocalPos( buttonRect );
	m_pBuyButton->SetAlignFlag( UI_FLAG_RIGHT );
	m_pBuyButton->SetDiffuse( D3DCOLOR_XRGB(255,100,100) );
	m_pBuyButton->SetVisibleSingle( FALSE );
	RegisterControl( m_pBuyButton );
}

void CItemShopItemSlot::TranslateUIMessage ( UIGUID ControlID, DWORD dwMsg )
{
	CUIGroup::TranslateUIMessage ( ControlID, dwMsg );

	switch ( ControlID )
	{
	case ITEM_SHOP_SLOT_BUY:
		if( CHECK_MOUSEIN_LBUPLIKE( dwMsg ) )
			AddMessageEx( UIMSG_ITEM_SHOP_SLOT_BUY );
		break;
	case ITEM_SHOP_SLOT_ITEM_IMAGE:
		{
			if ( CHECK_MOUSE_IN ( dwMsg ) )
			{
				AddMessageEx ( UIMSG_ITEM_SHOP_SLOT_ITEM_IMAGE );
			}
		}break;
	};
}

void CItemShopItemSlot::ItemSet( ITEMSHOP sShopItem )
{
	ItemReset();

	SITEM* pITEM = GLItemMan::GetInstance().GetItem( sShopItem.sID );
	if ( pITEM )
	{
		if ( m_pTextName )		
		{
			m_pTextName->AddOneLineText( pITEM->GetName(), TRUE, NS_UITEXTCOLOR::WHITE );
		}

		if ( sShopItem.wItemDiscount > 0 )
		{
			if ( m_pTextPrice )		
			{
				CString strTemp;
				strTemp.Format(NS_UITEXTCONTROL::MAKE_MONEY_FORMAT( (LONGLONG)sShopItem.wItemPrice, 3, "," ));
				strTemp += " ";
				strTemp += ID2GAMEWORD("ITEM_SHOP_TYPE_PRICE",sShopItem.wItemCurrency-1);
				m_pTextPrice->SetText( strTemp.GetString(), NS_UITEXTCOLOR::DARKGRAY );
			}

			if ( m_pTextDPrice )		
			{
				CString strTemp;
				//WORD wDiscountedPrice = sShopItem.wItemPrice - ((sShopItem.wItemPrice*sShopItem.wItemDiscount)/100);
				WORD wDiscountedPrice = sShopItem.GetTotalPrice();
				strTemp.Format(NS_UITEXTCONTROL::MAKE_MONEY_FORMAT( (LONGLONG)wDiscountedPrice, 3, "," ));
				strTemp += " ";
				strTemp += ID2GAMEWORD("ITEM_SHOP_TYPE_PRICE",sShopItem.wItemCurrency-1);
				m_pTextDPrice->SetText( strTemp.GetString(), NS_UITEXTCOLOR::GREENYELLOW );

				m_pTextDPrice->SetVisibleSingle(TRUE);
			}

			if ( m_pTextDiscount )		
			{
				CString strTemp;
				strTemp.Format(NS_UITEXTCONTROL::MAKE_MONEY_FORMAT( (LONGLONG)sShopItem.wItemDiscount, 3, "," ));
				strTemp += "% ";
				strTemp += ID2GAMEWORD("ITEM_SHOP_TYPE_PRICE",3);
				m_pTextDiscount->SetText( strTemp.GetString(), NS_UITEXTCOLOR::RED );

				m_pTextDiscount->SetVisibleSingle(TRUE);
			}

			m_pDiscountImage->SetVisibleSingle(TRUE);
			m_pDiscountBanner->SetVisibleSingle(TRUE);
		}
		else
		{
			if ( m_pTextPrice )		
			{
				CString strTemp;
				strTemp.Format(NS_UITEXTCONTROL::MAKE_MONEY_FORMAT( (LONGLONG)sShopItem.wItemPrice, 3, "," ));
				strTemp += " ";
				strTemp += ID2GAMEWORD("ITEM_SHOP_TYPE_PRICE",sShopItem.wItemCurrency-1);
				m_pTextPrice->SetText( strTemp.GetString(), NS_UITEXTCOLOR::WHITE );
			}

			m_pTextDPrice->SetVisibleSingle(FALSE);
			m_pTextDiscount->SetVisibleSingle(FALSE);
			m_pDiscountImage->SetVisibleSingle(FALSE);
			m_pDiscountBanner->SetVisibleSingle(FALSE);
		}

		if ( m_pTextStock )		
		{
			CString strTemp;
			strTemp.Format(NS_UITEXTCONTROL::MAKE_MONEY_FORMAT( (LONGLONG)sShopItem.wItemStock, 3, "," ));
			strTemp += " ";
			strTemp += ID2GAMEWORD("ITEM_SHOP_TYPE_PRICE",2);
			m_pTextStock->SetText( strTemp.GetString(), NS_UITEXTCOLOR::WHITE );
		}


		if ( m_pItemImage )		
		{
			m_pItemImage->SetItem( pITEM->sBasicOp.sICONID, pITEM->GetInventoryFile() );
		}

		m_sItemShopItem = sShopItem;
		if( m_pBuyButton )
			m_pBuyButton->SetVisibleSingle( !sShopItem.strItemNum.IsEmpty() );
	}
}

void CItemShopItemSlot::ItemReset()
{
	if ( m_pTextName )	m_pTextName->ClearText();
	if ( m_pTextPrice )	m_pTextPrice->ClearText();
	if ( m_pTextStock )	m_pTextStock->ClearText();
	if ( m_pTextDPrice ) m_pTextDPrice->ClearText();
	if ( m_pTextDiscount ) m_pTextDiscount->ClearText();
	if ( m_pItemImage )	m_pItemImage->ResetItem();
	if ( m_pSelectImage )	m_pSelectImage->SetVisibleSingle( FALSE );
	if ( m_pBuyButton ) m_pBuyButton->SetVisibleSingle( FALSE );
	if ( m_pDiscountImage ) m_pDiscountImage->SetVisibleSingle( FALSE );
	if ( m_pDiscountBanner ) m_pDiscountBanner->SetVisibleSingle( FALSE );
	m_sItemShopItem = ITEMSHOP();
}

void CItemShopItemSlot::ItemSelect( BOOL bSelect )
{
	if ( m_pSelectImage )
		m_pSelectImage->SetVisibleSingle( bSelect );
}