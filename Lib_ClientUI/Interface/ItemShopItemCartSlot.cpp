#include "StdAfx.h"
#include "ItemShopItemCartSlot.h"

#include "BasicLineBox.h"
#include "BasicTextBox.h"
#include "ItemImage.h"

#include "UITextControl.h"
#include "GameTextControl.h"
#include "GLItemMan.h"
#include "GLItem.h"

#include "../Lib_Engine/DxCommon/d3dfont.h"
#include "GLGaeaClient.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

CItemShopItemCartSlot::CItemShopItemCartSlot ()
	: m_pSelectImage(NULL)
	//, m_pTextName(NULL)
	//, m_pTextPrice(NULL)
	, m_pItemImage(NULL)
	, m_sItemShopItem( ITEMSHOP() )
{
}

CItemShopItemCartSlot::~CItemShopItemCartSlot ()
{
}

void CItemShopItemCartSlot::CreateSubControl ()
{
	CD3DFontPar* pFont8 = DxFontMan::GetInstance().LoadDxFont ( _DEFAULT_FONT, 8, _DEFAULT_FONT_FLAG );
	CD3DFontPar* pFont9S = DxFontMan::GetInstance().LoadDxFont ( _DEFAULT_FONT, 8, _DEFAULT_FONT_SHADOW_FLAG );

	CBasicLineBox* pBasicLineBox = new CBasicLineBox;
	pBasicLineBox->CreateSub ( this, "BASIC_LINE_BOX_QUEST_LIST", UI_FLAG_XSIZE | UI_FLAG_YSIZE );
	pBasicLineBox->CreateBaseBoxQuestList( "ITEM_SHOP_ITEM_CART_SLOT_BACK" );
	RegisterControl ( pBasicLineBox );

	m_pSelectImage = new CUIControl;
	m_pSelectImage->CreateSub ( this, "ITEM_SHOP_ITEM_CART_SLOT_SELECT", UI_FLAG_XSIZE | UI_FLAG_YSIZE );
	m_pSelectImage->SetVisibleSingle( FALSE );
	RegisterControl ( m_pSelectImage );

	/*m_pTextName = new CBasicTextBox;
	m_pTextName->CreateSub ( this, "ITEM_SHOP_ITEM_LIST_NODE_NAME" );
	m_pTextName->SetFont ( pFont9S );
	m_pTextName->SetTextAlign( TEXT_ALIGN_LEFT );
	RegisterControl ( m_pTextName );*/

	/*m_pTextPrice = new CBasicTextBox;
	m_pTextPrice->CreateSub ( this, "ITEM_SHOP_ITEM_LIST_NODE_PRICE" );
	m_pTextPrice->SetFont ( pFont8 );
	m_pTextPrice->SetTextAlign( TEXT_ALIGN_LEFT );
	RegisterControl ( m_pTextPrice );*/

	m_pItemImage = new CItemImage;
	m_pItemImage->CreateSub ( this, "ITEM_SHOP_ITEM_CART_SLOT_IMAGE", UI_FLAG_DEFAULT, ITEM_SHOP_SLOT_CART_IMAGE );
	m_pItemImage->CreateSubControl ();
	RegisterControl ( m_pItemImage );

}

void CItemShopItemCartSlot::TranslateUIMessage ( UIGUID ControlID, DWORD dwMsg )
{
	CUIGroup::TranslateUIMessage ( ControlID, dwMsg );

	switch( ControlID )
	{
	case ITEM_SHOP_SLOT_CART_IMAGE:
		{
			if( CHECK_MOUSE_IN ( dwMsg ) )
			{
				AddMessageEx ( UIMSG_ITEM_SHOP_SLOT_CART_IMAGE );
			}
		}break;
	};
}

void CItemShopItemCartSlot::ItemSet( ITEMSHOP sShopItem )
{
	ItemReset();

	SITEM* pITEM = GLItemMan::GetInstance().GetItem( sShopItem.sID );
	if( pITEM )
	{
		/*if( m_pTextName )		
		{
			m_pTextName->SetText( pITEM->GetName(), NS_UITEXTCOLOR::GOLD );
		}*/

		/*if( m_pTextPrice )		
		{
			CString strText;
			int nIndex;

			strText.Format( "%s %s", NS_UITEXTCONTROL::MAKE_MONEY_FORMAT( (LONGLONG)sShopItem.wItemPrice, 3, "," ), ID2GAMEWORD("ITEM_SHOP_TYPE_PRICE",sShopItem.wItemSellType) );
			nIndex = m_pTextPrice->AddTextNoSplit( strText, NS_UITEXTCOLOR::DEFAULT );

			GLCharacter* pCharacter = GLGaeaClient::GetInstance().GetCharacter();
			if( UserPrivilegeRank(pCharacter->m_dwUserLvl) >= USER_GM3 )
			{
				strText.Format( " (%d)(%d)", sShopItem.wItemSellCount, sShopItem.wItemVO );
				m_pTextPrice->AddStringNoSplit( nIndex, strText, NS_UITEXTCOLOR::DEFAULT );
			}

			if( sShopItem.wItemStock != 65535 )
			{
				strText.Format( " (%s %s)", ID2GAMEWORD( "ITEMSHOP_SELL_LIMIT_STATIC" ), NS_UITEXTCONTROL::MAKE_MONEY_FORMAT( (LONGLONG)sShopItem.wItemStock, 3, "," ) );
				m_pTextPrice->AddStringNoSplit( nIndex, strText, NS_UITEXTCOLOR::GREENYELLOW );
			}

			CTime cCurTime = GLGaeaClient::GetInstance().GetCurrentTime();
			CTime cEndTime(sShopItem.tItemEndDate);
			CTimeSpan cTimeSpan = cEndTime - cCurTime;

			if( cTimeSpan.GetDays() < 31 )
			{
				strText.Format( " (%s)", NS_UITEXTCONTROL::MakeTimeFormat(cTimeSpan, NS_UITEXTCONTROL::TIME_DHM) );
				m_pTextPrice->AddStringNoSplit( nIndex, strText, NS_UITEXTCOLOR::GREENYELLOW );
			}
		}*/

		if( m_pItemImage )		
		{
			m_pItemImage->SetItem( pITEM->sBasicOp.sICONID, pITEM->GetInventoryFile() );
		}

		m_sItemShopItem = sShopItem;
	}
}

void CItemShopItemCartSlot::ItemReset()
{
	//if( m_pTextName )	m_pTextName->ClearText();
	//if( m_pTextPrice )	m_pTextPrice->ClearText();
	if( m_pItemImage )		m_pItemImage->ResetItem();
	if( m_pSelectImage )	m_pSelectImage->SetVisibleSingle( FALSE );
	m_sItemShopItem = ITEMSHOP();
}

void CItemShopItemCartSlot::ItemSelect( BOOL bSelect )
{
	if( m_pSelectImage )
		m_pSelectImage->SetVisibleSingle( bSelect );
}