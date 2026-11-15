#include "StdAfx.h"
#include "ItemShopWindow.h"
#include "ItemShopItemSlot.h"
#include "ItemShopRender.h"

#include "ItemShopItemCartSlot.h"

#include "BasicLineBox.h"
#include "BasicTextBoxEx.h"
#include "BasicScrollBarEx.h"
#include "./BasicScrollThumbFrame.h"
#include "./BasicButton.h"
#include "BasicTextButton.h"

#include "../Lib_Engine/DxCommon/DxFontMan.h"
#include "UITextControl.h"
#include "GameTextControl.h"

#include "GLItemMan.h"
#include "GLCrowData.h"
#include "GLGaeaClient.h"
#include "InnerInterface.h"
#include "RANPARAM.h"
#include "ModalWindow.h"
#include "ModalCallerID.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif


CItemShopWindow::CItemShopWindow ()
	: m_pListTextBox(NULL)
	, m_pListScrollBar(NULL)
	, m_pButtonPurchase(NULL)
	, m_pButtonPrev(NULL)
	, m_pButtonNext(NULL)
	, m_pTextPage(NULL)
	, m_pTextBalanceGPoint(NULL)
	, m_pTextBalanceEPoint(NULL)
	, m_pBuyConfirm(NULL)
	, m_pBuyConfirmText(NULL)
	, m_nSelectIndexType(-1)
	, m_nCurrentPage(1)
	, m_sSelectItem(NATIVEID_NULL())
	, m_sCrow(NATIVEID_NULL())
	, m_wShopType(0)
	, m_nMaxPage(1)
	, bItemShopConfirm(true)
	, m_strItemNum ("")
	, m_nBackType(-1)
	, m_nBackPage(1)
	, m_nBackItem(0)
	, bShowGPointItem ( true )
	, bShowEPointItem ( true )
	, m_pGPointItemButton(NULL)
	, m_pGPointItemText(NULL)
	, m_pEPointItemButton(NULL)
	, m_pEPointItemText(NULL)
	, m_pRender(NULL)
	, m_bPendingGiftSend(FALSE)
	, m_sPendingGiftItem(NATIVEID_NULL())
{
	for( int i=0; i<ITEM_SHOP_MAX_ITEM; ++i )
		m_pItemSlot[i] = NULL;


	m_vecItemCart.clear();

	for( int i=0; i<ITEMSHOP_MAX_CART; ++i )
		m_pItemCartSlot[i] = NULL;
}

CItemShopWindow::~CItemShopWindow ()
{
}

void CItemShopWindow::CreateSubControl ()
{
	CD3DFontPar* pFont9 = DxFontMan::GetInstance().LoadDxFont ( _DEFAULT_FONT, 9, _DEFAULT_FONT_SHADOW_FLAG );

	CBasicTextBox* pBasicTextBox;
	CBasicLineBox* pBasicLineBox;

	pBasicLineBox = new CBasicLineBox;
	pBasicLineBox->CreateSub ( this, "BASIC_LINE_BOX_WHITE", UI_FLAG_XSIZE | UI_FLAG_YSIZE );
	pBasicLineBox->CreateBaseBoxWhite ( "ITEMSHOP_WINDOW_LINE_RN" );
	RegisterControl ( pBasicLineBox );


	pBasicLineBox = new CBasicLineBox;
	pBasicLineBox->CreateSub ( this, "BASIC_LINE_BOX_QUEST_LIST", UI_FLAG_XSIZE | UI_FLAG_YSIZE );
	//pBasicLineBox->CreateBaseBoxQuestList ( "ITEM_SHOP_ACCOUNT_LINE_UPPER_RN" );
	RegisterControl ( pBasicLineBox );

	pBasicLineBox = new CBasicLineBox;
	pBasicLineBox->CreateSub ( this, "BASIC_LINE_BOX_QUEST_LIST", UI_FLAG_XSIZE | UI_FLAG_YSIZE );
	pBasicLineBox->CreateBaseBoxQuestList ( "ITEM_SHOP_ACCOUNT_LINE_LOWER_RN" );
	RegisterControl ( pBasicLineBox );

	pBasicLineBox = new CBasicLineBox;
	pBasicLineBox->CreateSub ( this, "BASIC_LINE_BOX_QUEST_LIST", UI_FLAG_XSIZE | UI_FLAG_YSIZE );
	//pBasicLineBox->CreateBaseBoxQuestList ( "ITEM_SHOP_CATEGORY_LINE_UPPER_RN" );
	RegisterControl ( pBasicLineBox );


	pBasicLineBox = new CBasicLineBox;
	pBasicLineBox->CreateSub ( this, "BASIC_LINE_BOX_QUEST_LIST", UI_FLAG_XSIZE | UI_FLAG_YSIZE );
	//pBasicLineBox->CreateBaseBoxQuestList ( "ITEM_SHOP_CATEGORY_LINE_LOWER_RN" );
	RegisterControl ( pBasicLineBox );

	pBasicLineBox = new CBasicLineBox;
	pBasicLineBox->CreateSub ( this, "BASIC_LINE_BOX_QUEST_LIST", UI_FLAG_XSIZE | UI_FLAG_YSIZE );
	//pBasicLineBox->CreateBaseBoxQuestList ( "ITEM_SHOP_ITEM_INFO_LINE_UPPER_RN" );
	RegisterControl ( pBasicLineBox );


	pBasicLineBox = new CBasicLineBox;
	pBasicLineBox->CreateSub ( this, "BASIC_LINE_BOX_QUEST_LIST", UI_FLAG_XSIZE | UI_FLAG_YSIZE );
	pBasicLineBox->CreateBaseBoxQuestList ( "ITEM_SHOP_ITEM_INFO_LINE_LOWER_RN" );
	RegisterControl ( pBasicLineBox );

	
	pBasicLineBox = new CBasicLineBox;
	pBasicLineBox->CreateSub ( this, "BASIC_LINE_BOX_QUEST_LIST", UI_FLAG_XSIZE | UI_FLAG_YSIZE );
	//pBasicLineBox->CreateBaseBoxQuestList ( "ITEM_SHOP_CART_INFO_LINE_UPPER_RN" );
	RegisterControl ( pBasicLineBox );


	pBasicLineBox = new CBasicLineBox;
	pBasicLineBox->CreateSub ( this, "BASIC_LINE_BOX_QUEST_LIST", UI_FLAG_XSIZE | UI_FLAG_YSIZE );
	pBasicLineBox->CreateBaseBoxQuestList ( "ITEM_SHOP_CART_INFO_LINE_LOWER_RN" );
	RegisterControl ( pBasicLineBox );

	pBasicLineBox = new CBasicLineBox;
	pBasicLineBox->CreateSub ( this, "BASIC_LINE_BOX_QUEST_LIST", UI_FLAG_XSIZE | UI_FLAG_YSIZE );
	pBasicLineBox->CreateBaseBoxQuestList ( "ITEM_SHOP_SLOT_LINE_RN" );
	RegisterControl ( pBasicLineBox );

	pBasicLineBox = new CBasicLineBox;
	pBasicLineBox->CreateSub ( this, "BASIC_LINE_BOX_QUEST_LIST", UI_FLAG_XSIZE | UI_FLAG_YSIZE );
	pBasicLineBox->CreateBaseBoxQuestList ( "ITEM_SHOP_PAGE_LINE_RN" );
	RegisterControl ( pBasicLineBox );

	
	pBasicLineBox = new CBasicLineBox;
	pBasicLineBox->CreateSub ( this, "BASIC_LINE_BOX_QUEST_LIST", UI_FLAG_XSIZE | UI_FLAG_YSIZE );
	pBasicLineBox->CreateBaseBoxQuestList ( "ITEM_SHOP_CART_LINE_RN" );
	RegisterControl ( pBasicLineBox );

	m_pListTextBox = new CBasicTextBoxEx;
	m_pListTextBox->CreateSub ( this, "ITEM_SHOP_CATEGORY_TEXT_RN", UI_FLAG_DEFAULT, ITEM_SHOP_SELECTION_TEXTBOX );
	m_pListTextBox->SetFont ( pFont9 );		
	m_pListTextBox->SetLineInterval ( 3.0f );
	m_pListTextBox->SetSensitive ( true );
	m_pListTextBox->SetLimitLine ( 10000 );
	RegisterControl ( m_pListTextBox );

	int nTotalLine = m_pListTextBox->GetVisibleLine ();

	m_pListScrollBar = new CBasicScrollBarEx;
	m_pListScrollBar->CreateSub ( this, "BASIC_SCROLLBAR", UI_FLAG_RIGHT | UI_FLAG_YSIZE, ITEM_SHOP_SELECTION_SCROLLBAR );
	m_pListScrollBar->CreateBaseScrollBar ( "ITEM_SHOP_CATEGORY_SCROLL_RN" );
	m_pListScrollBar->GetThumbFrame()->SetState ( 1, nTotalLine );
	RegisterControl ( m_pListScrollBar );

	pBasicTextBox = new CBasicTextBox;
	//pBasicTextBox->CreateSub ( this, "ITEM_SHOP_ACCOUNT_INFORMATION_TEXT" );
	pBasicTextBox->SetFont ( pFont9 );
	pBasicTextBox->SetTextAlign ( TEXT_ALIGN_CENTER_X | TEXT_ALIGN_CENTER_Y );
	pBasicTextBox->SetText( ID2GAMEWORD( "ITEM_SHOP_TEXT_INFO", 0 ), NS_UITEXTCOLOR::WHITE );	//������
	RegisterControl ( pBasicTextBox );

	pBasicTextBox = new CBasicTextBox;
	//pBasicTextBox->CreateSub ( this, "ITEM_SHOP_ITEM_CATEGORY_TEXT" );
	pBasicTextBox->SetFont ( pFont9 );
	pBasicTextBox->SetTextAlign ( TEXT_ALIGN_CENTER_X | TEXT_ALIGN_CENTER_Y );
	pBasicTextBox->SetText( ID2GAMEWORD( "ITEM_SHOP_TEXT_INFO", 1 ), NS_UITEXTCOLOR::WHITE );	//��Ǵ��������
	RegisterControl ( pBasicTextBox );


	pBasicTextBox = new CBasicTextBox;
	//pBasicTextBox->CreateSub ( this, "ITEM_SHOP_ITEM_INFORMATION_TEXT" );
	pBasicTextBox->SetFont ( pFont9 );
	pBasicTextBox->SetTextAlign ( TEXT_ALIGN_CENTER_X | TEXT_ALIGN_CENTER_Y );
	pBasicTextBox->SetText( ID2GAMEWORD( "ITEM_SHOP_TEXT_INFO", 2 ), NS_UITEXTCOLOR::WHITE );	//��������´��ͻ���?
	RegisterControl ( pBasicTextBox );


	pBasicTextBox = new CBasicTextBox;
	//pBasicTextBox->CreateSub ( this, "ITEM_SHOP_CART_INFORMATION_TEXT" );
	pBasicTextBox->SetFont ( pFont9 );
	pBasicTextBox->SetTextAlign ( TEXT_ALIGN_CENTER_X | TEXT_ALIGN_CENTER_Y );
	pBasicTextBox->SetText( ID2GAMEWORD( "ITEM_SHOP_TEXT_INFO", 3 ), NS_UITEXTCOLOR::WHITE );	//��������´��С���?
	RegisterControl ( pBasicTextBox );

	m_pTextPage = new CBasicTextBox;
	m_pTextPage->CreateSub ( this, "ITEM_SHOP_PAGE_NUM_TEXT_RN" );
	m_pTextPage->SetFont ( pFont9 );
	m_pTextPage->SetTextAlign ( TEXT_ALIGN_CENTER_X | TEXT_ALIGN_CENTER_Y );
	m_pTextPage->SetText( "0" );
	RegisterControl ( m_pTextPage );

	m_pTextBalanceGPoint = new CBasicTextBox;
	m_pTextBalanceGPoint->CreateSub ( this, "ITEM_SHOP_EP_TEXT_RN" );
	m_pTextBalanceGPoint->SetFont ( pFont9 );
	m_pTextBalanceGPoint->SetTextAlign ( TEXT_ALIGN_LEFT | TEXT_ALIGN_CENTER_Y );
	m_pTextBalanceGPoint->SetText( "--" );
	RegisterControl ( m_pTextBalanceGPoint );

	m_pTextBalanceEPoint = new CBasicTextBox;
	m_pTextBalanceEPoint->CreateSub ( this, "ITEM_SHOP_GP_TEXT_RN" );
	m_pTextBalanceEPoint->SetFont ( pFont9 );
	m_pTextBalanceEPoint->SetTextAlign ( TEXT_ALIGN_LEFT | TEXT_ALIGN_CENTER_Y );
	m_pTextBalanceEPoint->SetText( "--" );
	RegisterControl ( m_pTextBalanceEPoint );



	m_pTextTotalGPoint = new CBasicTextBox;
	m_pTextTotalGPoint->CreateSub ( this, "ITEM_SHOP_CART_TOTAL_PRICE_EPOINT_RN" );
	m_pTextTotalGPoint->SetFont ( pFont9 );
	m_pTextTotalGPoint->SetTextAlign ( TEXT_ALIGN_LEFT | TEXT_ALIGN_CENTER_Y );
	//m_pTextTotalGPoint->SetText( "--" );
	m_pTextTotalGPoint->SetText( "�С�������Թ: 0" );
	RegisterControl ( m_pTextTotalGPoint );

	m_pTextTotalEPoint = new CBasicTextBox;
	m_pTextTotalEPoint->CreateSub ( this, "ITEM_SHOP_CART_TOTAL_PRICE_GPOINT_RN" );
	m_pTextTotalEPoint->SetFont ( pFont9 );
	m_pTextTotalEPoint->SetTextAlign ( TEXT_ALIGN_LEFT | TEXT_ALIGN_CENTER_Y );
	//m_pTextTotalEPoint->SetText( "--" );
	m_pTextTotalEPoint->SetText( "�С����͹�Ź�? 0" );
	RegisterControl ( m_pTextTotalEPoint );
	std::string strSlot[ITEM_SHOP_MAX_ITEM] =
	{
		"ITEM_SHOP_ITEM_LIST_NODE_LEFT00_RN",
		"ITEM_SHOP_ITEM_LIST_NODE_LEFT01_RN",
		"ITEM_SHOP_ITEM_LIST_NODE_LEFT02_RN",
		"ITEM_SHOP_ITEM_LIST_NODE_LEFT03_RN",
		"ITEM_SHOP_ITEM_LIST_NODE_LEFT04_RN",
		"ITEM_SHOP_ITEM_LIST_NODE_LEFT05_RN",
		"ITEM_SHOP_ITEM_LIST_NODE_LEFT06_RN",
		"ITEM_SHOP_ITEM_LIST_NODE_RIGHT00_RN",
		"ITEM_SHOP_ITEM_LIST_NODE_RIGHT01_RN",
		"ITEM_SHOP_ITEM_LIST_NODE_RIGHT02_RN",
		"ITEM_SHOP_ITEM_LIST_NODE_RIGHT03_RN",
		"ITEM_SHOP_ITEM_LIST_NODE_RIGHT04_RN",
		"ITEM_SHOP_ITEM_LIST_NODE_RIGHT05_RN",
		"ITEM_SHOP_ITEM_LIST_NODE_RIGHT06_RN",
	};

	for( int i=0; i<ITEM_SHOP_MAX_ITEM; ++i )
	{
		m_pItemSlot[i] = new CItemShopItemSlot;
		m_pItemSlot[i]->CreateSub ( this, strSlot[i].c_str(), UI_FLAG_DEFAULT, ITEM_SHOP_ITEM00 + i );
		m_pItemSlot[i]->CreateSubControl ();
		m_pItemSlot[i]->SetVisibleSingle ( FALSE );
		RegisterControl ( m_pItemSlot[i] );
	}


	CreateControl( "ITEM_SHOP_ITEM_CART_RESET_BACK" );
	m_pButtonResetCart = NULL;
	m_pButtonResetCart = CreateFlipButton( "ITEM_SHOP_ITEM_CART_RESET_BUTTON", "ITEM_SHOP_ITEM_CART_RESET_BUTTON_DOWN", ITEM_SHOP_ITEM_CART_RESET_BUTTON, CBasicButton::CLICK_FLIP );
	m_pButtonResetCart->CreateMouseOver( "ITEM_SHOP_ITEM_CART_RESET_BUTTON_OVER" );
	m_pButtonResetCart->SetAlignFlag( UI_FLAG_DEFAULT );
	m_pButtonResetCart->SetUseDynamic( TRUE );


	std::string strCartSlot[ITEMSHOP_MAX_CART] =
	{
		"ITEM_SHOP_ITEM_CART00",
		"ITEM_SHOP_ITEM_CART01",
		"ITEM_SHOP_ITEM_CART02",
		"ITEM_SHOP_ITEM_CART03",
		"ITEM_SHOP_ITEM_CART04",
		"ITEM_SHOP_ITEM_CART05",
		"ITEM_SHOP_ITEM_CART06",
		"ITEM_SHOP_ITEM_CART07",
		"ITEM_SHOP_ITEM_CART08",
		"ITEM_SHOP_ITEM_CART09",
	};

	
	for( int i=0; i<ITEMSHOP_MAX_CART; ++i )
	{
		m_pItemCartSlot[i] = new CItemShopItemCartSlot;
		m_pItemCartSlot[i]->CreateSub( this, strCartSlot[i].c_str(), UI_FLAG_DEFAULT, ITEM_SHOP_CART00 + i );
		m_pItemCartSlot[i]->CreateSubControl();
		//m_pItemCartSlot[i]->SetVisibleSingle( TRUE );
		RegisterControl( m_pItemCartSlot[i] );
	}

	m_pButtonPrev = new CBasicButton;
	m_pButtonPrev->CreateSub ( this, "ITEM_SHOP_PRE_PAGE_BUTTON_RN", UI_FLAG_DEFAULT, ITEM_SHOP_PREV_BUTTON );
	m_pButtonPrev->CreateFlip ( "ITEM_SHOP_PRE_PAGE_BUTTON_F_RN", CBasicButton::CLICK_FLIP );
	m_pButtonPrev->CreateMouseOver ( "ITEM_SHOP_PRE_PAGE_BUTTON_OVER_RN" );
	RegisterControl ( m_pButtonPrev );

	m_pButtonNext = new CBasicButton;
	m_pButtonNext->CreateSub ( this, "ITEM_SHOP_NEXT_PAGE_BUTTON_RN", UI_FLAG_DEFAULT, ITEM_SHOP_NEXT_BUTTON );
	m_pButtonNext->CreateFlip ( "ITEM_SHOP_NEXT_PAGE_BUTTON_F_RN", CBasicButton::CLICK_FLIP );
	m_pButtonNext->CreateMouseOver ( "ITEM_SHOP_NEXT_PAGE_BUTTON_OVER_RN" );
	RegisterControl ( m_pButtonNext );
	
	m_pButtonPurchase = new CBasicTextButton;
	m_pButtonPurchase->CreateSub ( this, "BASIC_TEXT_BUTTON18", UI_FLAG_XSIZE, ITEM_SHOP_PURCHASE_BUTTON );
	m_pButtonPurchase->CreateBaseButton ( "ITEM_SHOP_BUTTON_CART_PURCHASE_RN", CBasicTextButton::SIZE18, CBasicButton::CLICK_FLIP, "aw" );
	RegisterControl ( m_pButtonPurchase );

	m_pButtonGift = new CBasicTextButton;
	m_pButtonGift->CreateSub ( this, "BASIC_TEXT_BUTTON18", UI_FLAG_XSIZE, ITEM_SHOP_GIFT_BUTTON );
	m_pButtonGift->CreateBaseButton ( "ITEM_SHOP_BUTTON_GIFT_RN", CBasicTextButton::SIZE18, CBasicButton::CLICK_FLIP, "aw" );
	RegisterControl ( m_pButtonGift );

	m_pBuyConfirm = new CBasicButton;
	m_pBuyConfirm->CreateSub ( this, "ITEM_SHOP_CONFIRM_BUTTON_RN", UI_FLAG_DEFAULT, ITEM_SHOP_CONFIRM_BUTTON );
	m_pBuyConfirm->CreateFlip ( "ITEM_SHOP_CONFIRM_BUTTON_ON_RN", CBasicButton::RADIO_FLIP );
	m_pBuyConfirm->SetControlNameEx ( "ITEM_SHOP_CONFIRM_BUTTON_RN" );
	m_pBuyConfirm->SetFlip( bItemShopConfirm );
	RegisterControl ( m_pBuyConfirm );

	m_pGPointItemButton = new CBasicButton;
	m_pGPointItemButton->CreateSub ( this, "ITEM_SHOP_GP_BUTTON_RN", UI_FLAG_DEFAULT, ITEM_SHOP_BP_BUTTON );
	m_pGPointItemButton->CreateFlip ( "ITEM_SHOP_GP_BUTTON_ON_RN", CBasicButton::RADIO_FLIP );
	m_pGPointItemButton->SetControlNameEx ( "ITEM_SHOP_GP_BUTTON_RN" );
	m_pGPointItemButton->SetFlip( bShowGPointItem );
	RegisterControl ( m_pGPointItemButton );

	m_pGPointItemText = new CBasicTextBox;
	m_pGPointItemText->CreateSub ( this, "ITEM_SHOP_GP_BUTTON_TEXT_RN" );
	m_pGPointItemText->SetFont ( pFont9 );
	m_pGPointItemText->SetText( ID2GAMEWORD( "ITEM_SHOP_TEXT", 4 ), NS_UITEXTCOLOR::WHITE );
	RegisterControl ( m_pGPointItemText );

	m_pEPointItemButton = new CBasicButton;
	m_pEPointItemButton->CreateSub ( this, "ITEM_SHOP_EP_BUTTON_RN", UI_FLAG_DEFAULT, ITEM_SHOP_EP_BUTTON );
	m_pEPointItemButton->CreateFlip ( "ITEM_SHOP_EP_BUTTON_ON_RN", CBasicButton::RADIO_FLIP );
	m_pEPointItemButton->SetControlNameEx ( "ITEM_SHOP_EP_BUTTON_RN" );
	m_pEPointItemButton->SetFlip( bShowEPointItem );
	RegisterControl ( m_pEPointItemButton );

	m_pEPointItemText = new CBasicTextBox;
	m_pEPointItemText->CreateSub ( this, "ITEM_SHOP_EP_BUTTON_TEXT_RN" );
	m_pEPointItemText->SetFont ( pFont9 );
	m_pEPointItemText->SetText( ID2GAMEWORD( "ITEM_SHOP_TEXT", 3 ), NS_UITEXTCOLOR::WHITE );
	RegisterControl ( m_pEPointItemText );
	
	m_pBuyConfirmText = new CBasicTextBox;
	m_pBuyConfirmText->CreateSub ( this, "ITEM_SHOP_CONFIRM_BUTTON_TEXT_RN" );
	m_pBuyConfirmText->SetFont ( pFont9 );
	m_pBuyConfirmText->SetText( ID2GAMEWORD( "NPC_SHOP_TEXT", 2 ), NS_UITEXTCOLOR::WHITE );
	RegisterControl ( m_pBuyConfirmText );
	/*ufdev todo - feels like weird if have preview in shop*/
	m_pRender = new CItemShopRender;
	m_pRender->CreateSub ( this, "ITEM_SHOP_MESHRENDER" );
	m_pRender->CreateSubControl ();
	RegisterControl ( m_pRender );
	m_pRender->SetVisibleSingle(FALSE);

	m_pButtonCartPurchase = new CBasicTextButton;
	m_pButtonCartPurchase->CreateSub ( this, "BASIC_TEXT_BUTTON40", UI_FLAG_XSIZE, ITEM_SHOP_CART_PURCHASE_BUTTON );
	m_pButtonCartPurchase->CreateBaseButton ( "ITEM_SHOP_BUTTON_PURCHASE_RN", CBasicTextButton::SIZE40, CBasicButton::CLICK_FLIP, "aw" );
	RegisterControl ( m_pButtonCartPurchase );

	m_pButtonCartGift = new CBasicTextButton;
	m_pButtonCartGift->CreateSub ( this, "BASIC_TEXT_BUTTON18", UI_FLAG_XSIZE, ITEM_SHOP_CART_GIFT_BUTTON );
	m_pButtonCartGift->CreateBaseButton ( "ITEM_SHOP_BUTTON_CART_GIFT_RN", CBasicTextButton::SIZE18, CBasicButton::CLICK_FLIP, "aw" );
	RegisterControl ( m_pButtonCartGift );
}

void CItemShopWindow::Update ( int x, int y, BYTE LB, BYTE MB, BYTE RB, int nScroll, float fElapsedTime, BOOL bFirstControl )
{
	m_pListTextBox->SetUseOverColor ( FALSE );
	if ( m_pListTextBox->GetCount () && 0 <= m_nSelectIndexType )
		m_pListTextBox->SetUseTextColor ( m_nSelectIndexType, FALSE );

	CUIWindowEx::Update ( x, y, LB, MB, RB, nScroll, fElapsedTime, bFirstControl );

	if ( m_pListTextBox->GetCount () && 0 <= m_nSelectIndexType )
	{
		m_pListTextBox->SetUseTextColor ( m_nSelectIndexType, TRUE );
		m_pListTextBox->SetTextColor ( m_nSelectIndexType, NS_UITEXTCOLOR::ORANGE );
	}

	CBasicScrollThumbFrame* const pThumbFrame = m_pListScrollBar->GetThumbFrame ();
	const int nTotalLine = m_pListTextBox->GetTotalLine ();
	const int nLinePerOneView = m_pListTextBox->GetVisibleLine ();
	pThumbFrame->SetState ( nTotalLine, nLinePerOneView );
	if ( nLinePerOneView < nTotalLine )
	{
		const int nMovableLine = nTotalLine - nLinePerOneView;
		float fPercent = pThumbFrame->GetPercent ();
		int nPos = (int)floor(fPercent * nMovableLine);
		m_pListTextBox->SetCurLine ( nPos );			
	}
	if ( m_pTextBalanceGPoint )
	{
		m_pTextBalanceGPoint->ClearText();

		GLCHARLOGIC& ref_CharData = GLGaeaClient::GetInstance().GetCharacterLogic ();

		CString strMoney;
		strMoney = NS_UITEXTCONTROL::MAKE_MONEY_FORMAT( ref_CharData.m_pVPoints, 3, "," );
		//m_pTextBalanceGPoint->SetText( strMoney.GetString(), NS_UITEXTCOLOR::DARKORANGE );

		CBasicTextBox::STEXTMULTIWORDVEC vectext;
		CString strGPointStatic;
		strGPointStatic.Format(ID2GAMEWORD("ITEM_SHOP_TYPE",2));
		strGPointStatic += " ";

		CBasicTextBox::STEXTMULTIWORD word_gpoint;
		word_gpoint.strWord = strGPointStatic.GetString();
		word_gpoint.dwColor = NS_UITEXTCOLOR::WHITE;
		vectext.push_back( word_gpoint );

		CBasicTextBox::STEXTMULTIWORD word_gpointbal;
		word_gpointbal.strWord = strMoney.GetString();
		word_gpointbal.dwColor = NS_UITEXTCOLOR::DARKORANGE;
		vectext.push_back( word_gpointbal );

		m_pTextBalanceGPoint->AddMultiTextNoSplit( vectext );
	}

	if ( m_pTextBalanceEPoint )
	{
		m_pTextBalanceEPoint->ClearText();

		GLCHARLOGIC& ref_CharData = GLGaeaClient::GetInstance().GetCharacterLogic ();

		CString strMoney;
		strMoney = NS_UITEXTCONTROL::MAKE_MONEY_FORMAT( ref_CharData.m_pPPoints, 3, "," );
		//m_pTextBalanceGPoint->SetText( strMoney.GetString(), NS_UITEXTCOLOR::WHITE );

		CBasicTextBox::STEXTMULTIWORDVEC vectext;
		CString strEPointStatic;
		strEPointStatic.Format(ID2GAMEWORD("ITEM_SHOP_TYPE",1));
		strEPointStatic += " ";

		CBasicTextBox::STEXTMULTIWORD word_epoint;
		word_epoint.strWord = strEPointStatic.GetString();
		word_epoint.dwColor = NS_UITEXTCOLOR::WHITE;
		vectext.push_back( word_epoint );

		CBasicTextBox::STEXTMULTIWORD word_epointbal;
		word_epointbal.strWord = strMoney.GetString();
		word_epointbal.dwColor = NS_UITEXTCOLOR::DARKORANGE;
		vectext.push_back( word_epointbal );

		m_pTextBalanceEPoint->AddMultiTextNoSplit( vectext );
	}
}
void CItemShopWindow::TranslateUIMessage ( UIGUID ControlID, DWORD dwMsg )
{
	CUIWindowEx::TranslateUIMessage ( ControlID, dwMsg );

	switch( ControlID )
	{
	case ET_CONTROL_TITLE:
	case ET_CONTROL_TITLE_F:
		{
			if ( (dwMsg & UIMSG_LB_DUP) && CHECK_MOUSE_IN ( dwMsg ) )
			{
				CInnerInterface::GetInstance().SetDefaultPosInterface( ITEMSHOP_WINDOW );
			}
		}break;
	case ET_CONTROL_BUTTON:
		{
			if ( CHECK_MOUSEIN_LBUPLIKE ( dwMsg ) )
			{
				GLGaeaClient::GetInstance().GetCharacter()->ReqItemShopOpen( false );
				CInnerInterface::GetInstance().HideGroup ( GetWndID () );
			}
		}
		break;
	case ITEM_SHOP_ITEM00:
	case ITEM_SHOP_ITEM01:
	case ITEM_SHOP_ITEM02:
	case ITEM_SHOP_ITEM03:
	case ITEM_SHOP_ITEM04:
	case ITEM_SHOP_ITEM05:
	case ITEM_SHOP_ITEM06:
	case ITEM_SHOP_ITEM07:
	case ITEM_SHOP_ITEM08:
	case ITEM_SHOP_ITEM09:
	case ITEM_SHOP_ITEM10:
	case ITEM_SHOP_ITEM11:
	case ITEM_SHOP_ITEM12:
	case ITEM_SHOP_ITEM13:
		{
			const int nSelect = ControlID - ITEM_SHOP_ITEM00;
			if ( dwMsg & UIMSG_ITEM_SHOP_SLOT_BUY )
			{
				if ( m_pItemSlot[nSelect] && m_pItemSlot[nSelect]->IsVisible() )
				{
					SelectItem( nSelect );
					m_nBackItem = nSelect;
					PurchaseSelectedItem();
				}
				return;
			}
			if ( CHECK_MOUSE_IN ( dwMsg ) )
			{
				if ( m_pItemSlot[nSelect] )
				{
					SITEMCUSTOM sitemcustom;
					ITEMSHOP sshop_item = m_pItemSlot[nSelect]->ItemGet();
					sitemcustom.sNativeID = sshop_item.sID;
					SITEM* pitem_data = GLItemMan::GetInstance().GetItem( sitemcustom.sNativeID );
					if ( pitem_data )
					{
						if ( pitem_data->ISPILE() )
						sitemcustom.wTurnNum = pitem_data->GETAPPLYNUM();

						sitemcustom.cDAMAGE = (BYTE)pitem_data->sBasicOp.wGradeAttack;
						sitemcustom.cDEFENSE = (BYTE)pitem_data->sBasicOp.wGradeDefense;

						if ( UIMSG_ITEM_SHOP_SLOT_ITEM_IMAGE & dwMsg )
						{
							CInnerInterface::GetInstance().SHOW_ITEM_INFO( sitemcustom, FALSE, FALSE, FALSE, NULL, NULL, NATIVEID_NULL() );
						}
						else
						{
							CInnerInterface::GetInstance().SHOW_COMMON_LINEINFO(
								ID2GAMEINTEXT( "ITEM_SHOP_ADD_TO_CARD_TOOLTIP" ),
								NS_UITEXTCOLOR::WHITESMOKE );
						}
					}

					if ( CHECK_LB_UP_LIKE ( dwMsg ) )	
					{
						SelectItem(nSelect);
						m_nBackItem = nSelect;
						/*ufdev todo - feels like weird if have preview in shop*/
						//StartPreview(sitemcustom);
					}

					/*item preview, Juver, 2017/07/27 */
					if ( DxInputDevice::GetInstance().GetKeyState ( DIK_LMENU  ) & DXKEY_DOWNED )
					{
						if ( dwMsg & UIMSG_LB_UP )
						{
							CInnerInterface::GetInstance().PreviewItem( sitemcustom );
							return;
						}
					}

					/*box contents, Juver, 2017/08/30 */
					if ( DxInputDevice::GetInstance().GetKeyState ( DIK_LMENU  ) & DXKEY_DOWNED )
					{
						if ( dwMsg & UIMSG_RB_UP )
						{
							CInnerInterface::GetInstance().ShowBoxContents( sitemcustom.sNativeID );
							return;
						}
					}

				
					if( dwMsg & UIMSG_RB_UP )
					{
						AddToCart( nSelect);
					}
				}
			}
		}break;

	
	case ITEM_SHOP_ITEM_CART_RESET_BUTTON:
		{
			if( CHECK_MOUSE_IN( dwMsg ) )
			{
				CInnerInterface::GetInstance().SHOW_COMMON_LINEINFO(
					ID2GAMEINTEXT( "ITEM_SHOP_RESET_CARD_TOOLTIP" ),
					NS_UITEXTCOLOR::WHITESMOKE );

				if( CHECK_LB_UP_LIKE( dwMsg ) )	
				{
					m_vecItemCart.clear();
					UpdateCart();
				}
			}
		}break;


	case ITEM_SHOP_CART00:
	case ITEM_SHOP_CART01:
	case ITEM_SHOP_CART02:
	case ITEM_SHOP_CART03:
	case ITEM_SHOP_CART04:
	case ITEM_SHOP_CART05:
	case ITEM_SHOP_CART06:
	case ITEM_SHOP_CART07:
	case ITEM_SHOP_CART08:
	case ITEM_SHOP_CART09:
		{
			if( CHECK_MOUSE_IN( dwMsg ) )
			{
				int nSelect = ControlID - ITEM_SHOP_CART00;

				if( m_pItemCartSlot[nSelect] )
				{
					ITEMSHOP sCartItem = m_pItemCartSlot[nSelect]->ItemGet();
					SITEMCUSTOM sCartItemCustom(sCartItem.sID);

					SITEM* pCartItemData = GLItemMan::GetInstance().GetItem( sCartItemCustom.sNativeID );
					if( pCartItemData )
					{
						if( pCartItemData->ISPILE() )
						sCartItemCustom.wTurnNum = pCartItemData->GETAPPLYNUM();

						sCartItemCustom.cDAMAGE = (BYTE)pCartItemData->sBasicOp.wGradeAttack;
						sCartItemCustom.cDEFENSE = (BYTE)pCartItemData->sBasicOp.wGradeDefense;

						if( UIMSG_ITEM_SHOP_SLOT_ITEM_IMAGE & dwMsg )
						{
							CInnerInterface::GetInstance().SHOW_ITEM_INFO( sCartItemCustom, FALSE, FALSE, FALSE, NULL, NULL, NATIVEID_NULL() );
						}
					}

					/*item preview, Juver, 2017/07/27 */
					if ( DxInputDevice::GetInstance().GetKeyState ( DIK_LMENU  ) & DXKEY_DOWNED )
					{
						if ( dwMsg & UIMSG_LB_UP )
						{
							CInnerInterface::GetInstance().PreviewItem( sCartItemCustom );
							return;
						}
					}

					/*box contents, Juver, 2017/08/30 */
					if ( DxInputDevice::GetInstance().GetKeyState ( DIK_LMENU  ) & DXKEY_DOWNED )
					{
						if ( dwMsg & UIMSG_RB_UP )
						{
							CInnerInterface::GetInstance().ShowBoxContents( sCartItemCustom.sNativeID );
							return;
						}
					}

					if( dwMsg & UIMSG_RB_UP )
					{
						DeleteFromCart( nSelect);
					}
				}
			}
		}break;

	case ITEM_SHOP_PREV_BUTTON:
		{
			if ( CHECK_MOUSE_IN ( dwMsg ) )
			{
				if ( CHECK_LB_UP_LIKE ( dwMsg ) )	
				{
					m_nCurrentPage --;
					if ( m_nCurrentPage < 1 )
						m_nCurrentPage = 1;
					ShowItem( m_nCurrentPage );
				}
			}
		}break;

	case ITEM_SHOP_NEXT_BUTTON:
		{
			if ( CHECK_MOUSE_IN ( dwMsg ) )
			{
				if ( CHECK_LB_UP_LIKE ( dwMsg ) )	
				{
					if ( m_nCurrentPage >= m_nMaxPage )	return;

					m_nCurrentPage ++;
					ShowItem( m_nCurrentPage );
				}
			}
		}break;

	case ITEM_SHOP_SELECTION_TEXTBOX:
		{
			if ( CHECK_MOUSE_IN ( dwMsg ) )
			{
				int nIndex = m_pListTextBox->GetSelectPos ();
				if ( m_pListTextBox->GetCount () <= nIndex || nIndex < 0  ) return ;

				if ( UIMSG_LB_UP & dwMsg )
				{
					DWORD dwType = m_pListTextBox->GetTextData ( nIndex );
					m_nSelectIndexType = nIndex;
					SelectType( dwType );
				}

				m_pListTextBox->SetUseOverColor ( TRUE );
				m_pListTextBox->SetOverColor ( nIndex, NS_UITEXTCOLOR::ORANGE );
			}
		}
		break;

	case ITEM_SHOP_BP_BUTTON:
		{
			if ( CHECK_MOUSEIN_LBUPLIKE ( dwMsg ) )
			{
				bShowGPointItem = !bShowGPointItem;
				m_pGPointItemButton->SetFlip( bShowGPointItem );
				InitShop( TRUE );
			}
		}break;
	case ITEM_SHOP_EP_BUTTON:
		{
			if ( CHECK_MOUSEIN_LBUPLIKE ( dwMsg ) )
			{
				bShowEPointItem = !bShowEPointItem;
				m_pEPointItemButton->SetFlip( bShowEPointItem );
				InitShop( TRUE );
			}
		}break;

	case ITEM_SHOP_CONFIRM_BUTTON:
		{
			if ( CHECK_MOUSEIN_LBUPLIKE ( dwMsg ) )
			{
				//RANPARAM::bItemShopConfirm = !RANPARAM::bItemShopConfirm;
				bItemShopConfirm = !bItemShopConfirm;
				m_pBuyConfirm->SetFlip( bItemShopConfirm );
			}
		}break;

	case ITEM_SHOP_GIFT_BUTTON:
		{
			if ( CHECK_MOUSEIN_LBUPLIKE ( dwMsg ) )
			{
				SITEM* pItem = GLItemMan::GetInstance().GetItem( m_sSelectItem );
				if ( pItem )
				{
			
					m_bCartMode = FALSE;

					m_pItemName = pItem->GetName();
					CInnerInterface::GetInstance().SetItemShopGiftWindowOpen();
				}
			}
		}
		break;

	case ITEM_SHOP_PURCHASE_BUTTON:
		if ( CHECK_MOUSEIN_LBUPLIKE ( dwMsg ) )
			PurchaseSelectedItem();
		break;


	case ITEM_SHOP_CART_GIFT_BUTTON:
		{
			if ( CHECK_MOUSEIN_LBUPLIKE ( dwMsg ) )
			{
				if ( CheckCart(TRUE) )
				{
					m_bCartMode = TRUE;
					CInnerInterface::GetInstance().SetItemShopGiftWindowOpen();
				}
			}
		}
		break;


	case ITEM_SHOP_CART_PURCHASE_BUTTON:
		{
			if ( CHECK_MOUSEIN_LBUPLIKE ( dwMsg ) )
			{
				if ( bItemShopConfirm )
				{
					if ( CheckCart() )
					{
						m_bCartMode = TRUE;

						CString strQuestion = CInnerInterface::GetInstance().MakeString( ID2GAMEINTEXT("ITEM_SHOP_CART_PURCHASE_QUESTION") );
						DoModal( strQuestion.GetString(),  MODAL_INFOMATION, YESNO, MODAL_ITEMSHOP_BUYITEM );	
						return;
					}
				}
				else
				{
					if ( CheckCart() )
					{
						m_bCartMode = TRUE;
						GLGaeaClient::GetInstance().GetCharacter()->ReqBuyItemCart();
						return;
					}
				}
			}
		}break;
	};
}

void CItemShopWindow::PurchaseSelectedItem()
{
	SITEM* pItem = GLItemMan::GetInstance().GetItem( m_sSelectItem );
	if ( !pItem || m_strItemNum.IsEmpty() ) return;

	m_bCartMode = FALSE;
	if ( bItemShopConfirm )
	{
		CString question = CInnerInterface::GetInstance().MakeString(
			ID2GAMEINTEXT("NPCSHOP_PURCHASE_QUESTION"), pItem->GetName() );
		DoModal( question.GetString(), MODAL_INFOMATION, YESNO, MODAL_ITEMSHOP_BUYITEM );
	}
	else
	{
		GLGaeaClient::GetInstance().GetCharacter()->ReqBuyItem( m_strItemNum, "", false );
	}
}

void CItemShopWindow::SetVisibleSingle ( BOOL bVisible )
{
	CUIWindowEx::SetVisibleSingle( bVisible );

	if( bVisible )
	{
	}
	else
	{
		GLGaeaClient::GetInstance().GetCharacter()->ReqItemShopOpen( false );
		ClearRender();
	}
}

void CItemShopWindow::InitShop( bool bReset )
{
	if( bReset ) 
	{
		ResetShop();

		m_mapItem = GLGaeaClient::GetInstance().GetCharacter()->m_mapItemShop;
		for( int i = 0; i < ITEM_SHOP_MAX_CATEGORY; ++i )
		{
			CString strTemp;
	
			if ( i != 0 && i != 13 && i != 14)
			{
				strTemp.Format( "%s(%d)", ID2GAMEWORD("ITEMSHOP_MENU_BUTTON",i), GLGaeaClient::GetInstance().GetCharacter()->m_cInvenItemShop[i].GetNumItems() );
			}
			else
			{
				strTemp.Format( "%s", ID2GAMEWORD("ITEMSHOP_MENU_BUTTON",i) );
			}

			int nIndex = m_pListTextBox->AddText ( strTemp.GetString(), NS_UITEXTCOLOR::WHITE );
			m_pListTextBox->SetTextData ( nIndex, i );
		}

		//select first line 
		if ( m_pListTextBox->GetCount () > 0 )
		{
			m_pListTextBox->SetSelectPos( 0 );
			int nIndex = m_pListTextBox->GetSelectPos ();
			if ( m_pListTextBox->GetCount () <= nIndex || nIndex < 0  ) return;
			DWORD dwType = m_pListTextBox->GetTextData ( nIndex );
			m_nSelectIndexType = nIndex;
			SelectType( dwType );
			m_pListTextBox->SetUseOverColor ( TRUE );
			m_pListTextBox->SetOverColor ( nIndex, NS_UITEXTCOLOR::ORANGE );
		}
	} 
	else
	{
		m_nBackPage = m_nCurrentPage;
		SelectType( m_nBackType );
		m_nCurrentPage = m_nBackPage;
		ShowItem( m_nCurrentPage );
		SelectItem( m_nBackItem );
	}
}

void CItemShopWindow::ResetShop()
{
	//m_mapType.clear();
	m_mapItem.clear();
	m_vecItem.clear();
	m_wShopType = 0;
	m_strItemNum = "";


	m_vecItemCart.clear();
	UpdateCart();

	/*ufdev gifted list*/
	ClearPendingGiftSend();

	m_nCurrentPage = 1;
	m_nSelectIndexType = -1;
	m_sSelectItem = NATIVEID_NULL();
	m_sCrow = NATIVEID_NULL();
	m_nMaxPage = 1;

	m_nBackType = 0;
	m_nBackPage = 1;
	m_nBackItem = 0;

	for ( int i=0; i<ITEM_SHOP_MAX_ITEM; ++i )
	{
		m_pItemSlot[i]->ItemReset();
		m_pItemSlot[i]->SetVisibleSingle( FALSE );
	}

	m_pListTextBox->ClearText();

	if ( m_pButtonPurchase )
		m_pButtonPurchase->SetOneLineText( ID2GAMEWORD( "ITEM_SHOP_TEXT", 1 ) );

	if ( m_pButtonGift )
		m_pButtonGift->SetOneLineText( ID2GAMEWORD( "ITEM_SHOP_GIFT", 2 ) );


	if ( m_pButtonCartPurchase )
		m_pButtonCartPurchase->SetOneLineText( "\xAB\xD7\xE9\xCD\xB7\xD1\xE9\xA7\xB5\xD0\xA1\xC3\xE9\xD2" );


	if ( m_pButtonCartGift )
		m_pButtonCartGift->SetOneLineText( "\xCA\xE8\xA7\xB7\xD1\xE9\xA7\xB5\xD0\xA1\xC3\xE9\xD2" );

	SetTitleName( ID2GAMEWORD( "ITEM_SHOP_TEXT", 0 ) );
}

void CItemShopWindow::SelectType( DWORD dwType )
{
	m_nBackType = (int)dwType;

	m_vecItem.clear();
	m_nCurrentPage = 1;

	for( ITEMMAPSHOP_ITER iter = m_mapItem.begin();
		iter != m_mapItem.end(); ++iter )
	{
		ITEMSHOP& shop_item = (*iter).second;
		if ( dwType == 13 )
		{
			if ( shop_item.wItemDiscount <= 0 ) continue;;
		}
		else if ( dwType != 0 )	
		{
			if ( shop_item.wItemCtg != dwType )	continue;
			if ( shop_item.wItemCurrency <= 0 || shop_item.wItemCurrency > 2 )	continue;
		}

		if ( !bShowGPointItem && shop_item.wItemCurrency == 1 ) continue;
		if ( !bShowEPointItem && shop_item.wItemCurrency == 2 ) continue;
		m_vecItem.push_back( shop_item );
	}

	//std::sort( m_vecItem.begin(), m_vecItem.end() );

	/* Ceiling division: an exact multiple must not create an empty page. */
		m_nMaxPage = (int)m_vecItem.size() > 0
		? ( (int)m_vecItem.size() + ITEM_SHOP_MAX_ITEM - 1 ) / ITEM_SHOP_MAX_ITEM
		: 1;

	ShowItem( m_nCurrentPage );
}

void CItemShopWindow::ShowItem( int nPage )
{
	CDebugSet::ToFileWithTime( "ItemShopTrace.log", "ShowItem page:%d max:%d items:%d", nPage, m_nMaxPage, (int)m_vecItem.size() );
	for ( int i=0; i< ITEM_SHOP_MAX_ITEM; ++ i )
	{
		m_pItemSlot[i]->ItemReset();
		m_pItemSlot[i]->SetVisibleSingle( FALSE );
	}

	SelectItem( ITEM_SHOP_MAX_ITEM );

	if ( nPage < 1 )	return;

	int nEnd = nPage * ITEM_SHOP_MAX_ITEM;
	int nStart = nEnd - ITEM_SHOP_MAX_ITEM;
	int nSlot = 0;

	for ( int i=nStart; i<nEnd; ++i )
	{
		if ( i < 0 || i >= (int)m_vecItem.size() )	continue;
		if ( nSlot >= ITEM_SHOP_MAX_ITEM ) break;

		if ( m_pItemSlot[nSlot] )
		{
			m_pItemSlot[nSlot]->SetVisibleSingle( TRUE );
		CDebugSet::ToFileWithTime( "ItemShopTrace.log", "ItemSet begin page:%d index:%d slot:%d product:%u item:%u~%u category:%u currency:%u", nPage, i, nSlot, m_vecItem[i].dwProductNum, m_vecItem[i].sID.wMainID, m_vecItem[i].sID.wSubID, m_vecItem[i].wItemCtg, m_vecItem[i].wItemCurrency );
			SITEM* pShopItem = GLItemMan::GetInstance().GetItem( m_vecItem[i].sID );
		if ( !pShopItem )
		{
			CDebugSet::ToFileWithTime( "ItemShopTrace.log", "ItemSet skipped invalid item page:%d index:%d product:%u item:%u~%u", nPage, i, m_vecItem[i].dwProductNum, m_vecItem[i].sID.wMainID, m_vecItem[i].sID.wSubID );
			continue;
		}
			m_pItemSlot[nSlot]->ItemSet( m_vecItem[i] );
		CDebugSet::ToFileWithTime( "ItemShopTrace.log", "ItemSet done page:%d index:%d slot:%d", nPage, i, nSlot );
			nSlot ++;
		}
	}

	if ( m_pTextPage )
	{
		CString strTemp;
		strTemp.Format( "%d", nPage );
		m_pTextPage->ClearText();
		m_pTextPage->SetText( strTemp.GetString() );
	}
}

void CItemShopWindow::SelectItem( int nSelect )
{
	for ( int i=0; i< ITEM_SHOP_MAX_ITEM; ++ i )
	{
		if ( m_pItemSlot[i] )
			m_pItemSlot[i]->ItemSelect( FALSE );
	}

	if ( nSelect >= 0 && nSelect < ITEM_SHOP_MAX_ITEM )
	{
		if ( m_pItemSlot[nSelect] )
		{
			if ( m_pItemSlot[nSelect]->IsVisible() )
				m_pItemSlot[nSelect]->ItemSelect( TRUE );

			m_sSelectItem = m_pItemSlot[nSelect]->ItemGet().sID;

			m_strItemNum = m_pItemSlot[nSelect]->ItemGet().strItemNum;

			m_wShopType = m_pItemSlot[nSelect]->ItemGet().wItemCurrency - 1;

			DWORD dwPrice = 0;
			SITEM* pItem = GLItemMan::GetInstance().GetItem( m_sSelectItem );
			if ( pItem )
			{
				CString strTemp;
				if ( m_pItemSlot[nSelect]->ItemGet().wItemDiscount > 0 )
				{
					WORD wDiscountedPrice = m_pItemSlot[nSelect]->ItemGet().wItemPrice - ((m_pItemSlot[nSelect]->ItemGet().wItemPrice*m_pItemSlot[nSelect]->ItemGet().wItemDiscount)/100);
					strTemp.Format( "%s %s", ID2GAMEWORD( "ITEM_SHOP_TEXT", 1 ), NS_UITEXTCONTROL::MAKE_MONEY_FORMAT( (LONGLONG)wDiscountedPrice, 3, "," ).GetString() );
					strTemp += ID2GAMEWORD("ITEM_SHOP_TYPE",m_pItemSlot[nSelect]->ItemGet().wItemCurrency-1);
				}
				else
				{
					strTemp.Format( "%s %s", ID2GAMEWORD( "ITEM_SHOP_TEXT", 1 ), NS_UITEXTCONTROL::MAKE_MONEY_FORMAT( (LONGLONG)m_pItemSlot[nSelect]->ItemGet().wItemPrice, 3, "," ).GetString() );
					strTemp += ID2GAMEWORD("ITEM_SHOP_TYPE",m_pItemSlot[nSelect]->ItemGet().wItemCurrency-1);
				}
				if ( m_pButtonPurchase )	
					m_pButtonPurchase->SetOneLineText( strTemp.GetString() );	
			}

			// Database currency 1 is Online Point (the legacy enum name is reversed).
			if ( m_pItemSlot[nSelect]->ItemGet().wItemCurrency == ITEMSHOP::EMITEMSHOP_PREMIUM )
			{
				if ( m_pButtonGift )
					m_pButtonGift->SetVisibleSingle(FALSE);
			}
			else
			{
				if ( m_pButtonGift )
					m_pButtonGift->SetVisibleSingle(TRUE);
			}
		}
	}
	else
	{
		m_sSelectItem = NATIVEID_NULL();

		if ( m_pButtonPurchase )
			m_pButtonPurchase->SetOneLineText( ID2GAMEWORD( "ITEM_SHOP_TEXT", 1 ) );
	}

}


void CItemShopWindow::ClearRender()
{
	if ( m_pRender )
		m_pRender->ClearRender();
}

/*ufdev todo - feels like weird if have preview in shop*/
void CItemShopWindow::StartPreview( SITEMCUSTOM sItem )
{
	GLCharacter* pCharacter = GLGaeaClient::GetInstance().GetCharacter();
	if ( !pCharacter )		return;

	if ( !m_pRender )	return;

	m_pRender->m_sPreviewData.wFace = pCharacter->m_wFace;
	m_pRender->m_sPreviewData.wHair = pCharacter->m_wHair;
	m_pRender->m_sPreviewData.wHairColor = pCharacter->m_wHairColor;

	m_pRender->m_sPreviewData.sPutOn[EMITEM_PREVIEW_SLOT_HEAD] = pCharacter->m_PutOnItems[SLOT_HEADGEAR]; //head
	m_pRender->m_sPreviewData.sPutOn[EMITEM_PREVIEW_SLOT_UPPER] = pCharacter->m_PutOnItems[SLOT_UPPER]; //upper
	m_pRender->m_sPreviewData.sPutOn[EMITEM_PREVIEW_SLOT_LOWER] = pCharacter->m_PutOnItems[SLOT_LOWER]; //lower
	m_pRender->m_sPreviewData.sPutOn[EMITEM_PREVIEW_SLOT_HAND] = pCharacter->m_PutOnItems[SLOT_HAND]; //hand
	m_pRender->m_sPreviewData.sPutOn[EMITEM_PREVIEW_SLOT_FOOT] = pCharacter->m_PutOnItems[SLOT_FOOT]; //foot
	m_pRender->m_sPreviewData.sPutOn[EMITEM_PREVIEW_SLOT_WEAPON] = pCharacter->m_PutOnItems[ pCharacter->IsUseArmSub()? SLOT_RHAND_S : SLOT_RHAND ]; //weapon

	SITEM* pItemCheck = GLItemMan::GetInstance().GetItem( sItem.sNativeID );
	if ( !pItemCheck )	return;

	if ( pItemCheck->sBasicOp.emItemType == ITEM_SUIT )
	{
		bool bCan = CInnerInterface::GetInstance().PreviewItemCheckWear( pItemCheck->sBasicOp.sNativeID );
		if ( !bCan )	return;

		int nSlotNum = -1;
		switch ( pItemCheck->sSuitOp.emSuit )
		{
		case SUIT_HEADGEAR:		nSlotNum = EMITEM_PREVIEW_SLOT_HEAD;	break;
		case SUIT_UPPER:		nSlotNum = EMITEM_PREVIEW_SLOT_UPPER;	break;
		case SUIT_LOWER:		nSlotNum = EMITEM_PREVIEW_SLOT_LOWER;	break;
		case SUIT_HAND:			nSlotNum = EMITEM_PREVIEW_SLOT_HAND;	break;
		case SUIT_FOOT:			nSlotNum = EMITEM_PREVIEW_SLOT_FOOT;	break;
		case SUIT_HANDHELD:		nSlotNum = EMITEM_PREVIEW_SLOT_WEAPON;	break;
		};

		if ( nSlotNum >= 0 )	m_pRender->m_sPreviewData.sPutOn[nSlotNum] = sItem;
	}
	else if ( pItemCheck->sBasicOp.emItemType == ITEM_BOX )
	{
		for ( int i=0; i<ITEM::SBOX::ITEM_SIZE; ++i )
		{
			SITEMCUSTOM sItemCustomBox;
			sItemCustomBox.sNativeID = pItemCheck->sBox.sITEMS[i].nidITEM;

			SITEM* pItemBox = GLItemMan::GetInstance().GetItem( sItemCustomBox.sNativeID );
			if( pItemBox )
			{
				if ( pItemBox->sBasicOp.emItemType != ITEM_SUIT )	continue;

				bool bCan = CInnerInterface::GetInstance().PreviewItemCheckWear( pItemBox->sBasicOp.sNativeID );
				if ( !bCan )	continue;

				int nSlotNum = -1;
				switch ( pItemBox->sSuitOp.emSuit )
				{
				case SUIT_HEADGEAR:		nSlotNum = EMITEM_PREVIEW_SLOT_HEAD;	break;
				case SUIT_UPPER:		nSlotNum = EMITEM_PREVIEW_SLOT_UPPER;	break;
				case SUIT_LOWER:		nSlotNum = EMITEM_PREVIEW_SLOT_LOWER;	break;
				case SUIT_HAND:			nSlotNum = EMITEM_PREVIEW_SLOT_HAND;	break;
				case SUIT_FOOT:			nSlotNum = EMITEM_PREVIEW_SLOT_FOOT;	break;
				case SUIT_HANDHELD:		nSlotNum = EMITEM_PREVIEW_SLOT_WEAPON;	break;
				}

				if ( nSlotNum >= 0 )	m_pRender->m_sPreviewData.sPutOn[nSlotNum] = sItemCustomBox;
			}
		}
	}

	ClearRender();
	m_pRender->m_bReady = true;
}	



void CItemShopWindow::AddToCart( int nItem )
{
	if( nItem < 0 || nItem >= ITEMSHOP_MAX_ITEM )
		return;

	if( m_pItemSlot[nItem] )
	{
		DWORD dwProductNum	= m_pItemSlot[nItem]->ItemGet().dwProductNum;
		//std::string strItemNum	= m_pItemSlot[nItem]->ItemGet().strItemNum;

		if( m_vecItemCart.size() < ITEMSHOP_MAX_CART )
			m_vecItemCart.push_back( dwProductNum );

		UpdateCart();
	}
}


void CItemShopWindow::DeleteFromCart( int nItem )
{
	if( nItem < 0 || nItem >= m_vecItemCart.size() )
		return;

	if( m_pItemCartSlot[nItem] )
	{
		m_vecItemCart.erase(m_vecItemCart.begin()+nItem);

		UpdateCart();
	}
}


void CItemShopWindow::UpdateCart()
{
	GLCharacter* pChar = GLGaeaClient::GetInstance().GetCharacter();
	if( !pChar )
		return;

	for( int i=0; i< ITEMSHOP_MAX_CART; ++i )
		m_pItemCartSlot[i]->ItemReset();

	DWORD wTotalUserPoint	= 0;
	WORD wTotalOnlinePoint	= 0;
	BOOL bCanSendGift		= TRUE;

	int nItemCartSize = m_vecItemCart.size();
	for( int i=0; i< nItemCartSize; ++i )
	{
		if( i >= ITEMSHOP_MAX_CART )
			continue;

		//ITEMMAPSHOP_ITER iter = pChar->m_mapItemShop.find( m_vecItemCart[i] );
		//if( iter != pChar->m_mapItemShop.end() )
		ITEMSHOP* pShopItemData = pChar->GETITEMSHOPDATA( m_vecItemCart[i] );
		if( pShopItemData )
		{
			//ITEMSHOP pShopItemData = (*iter).second;
			m_pItemCartSlot[i]->ItemSet( *pShopItemData );

			WORD wSumPrice = pShopItemData->wItemPrice - ((pShopItemData->wItemPrice*pShopItemData->wItemDiscount)/100);

			if( pShopItemData->wItemCurrency == ITEMSHOP::EMITEMSHOP_PREMIUM )
			{

				wTotalUserPoint += wSumPrice;
				bCanSendGift = FALSE;
			}
			else if( pShopItemData->wItemCurrency == ITEMSHOP::EMITEMSHOP_ONLINE )
			{
				wTotalOnlinePoint += wSumPrice;
			}

		}
	}

	if ( m_pTextTotalEPoint )
	{
		m_pTextTotalEPoint->ClearText();

		CString strMoney;
		strMoney = NS_UITEXTCONTROL::MAKE_MONEY_FORMAT( wTotalUserPoint, 3, "," );

		CBasicTextBox::STEXTMULTIWORDVEC vectext;
		CString strPointStatic;
		//strPointStatic.Format(ID2GAMEWORD("ITEM_SHOP_TYPE",1));
		strPointStatic.Format(ID2GAMEWORD("ITEM_SHOP_TYPE",4));
		strPointStatic += " ";

		CBasicTextBox::STEXTMULTIWORD word_point;
		word_point.strWord = strPointStatic.GetString();
		word_point.dwColor = NS_UITEXTCOLOR::WHITE;
		vectext.push_back( word_point );

		CBasicTextBox::STEXTMULTIWORD word_epointbal;
		word_epointbal.strWord = strMoney.GetString();
		word_epointbal.dwColor = NS_UITEXTCOLOR::WHITE;
		vectext.push_back( word_epointbal );

		m_pTextTotalEPoint->AddMultiTextNoSplit( vectext );
	}


	if ( m_pTextTotalGPoint )
	{
		m_pTextTotalGPoint->ClearText();

		CString strMoney;
		strMoney = NS_UITEXTCONTROL::MAKE_MONEY_FORMAT( wTotalOnlinePoint, 3, "," );

		CBasicTextBox::STEXTMULTIWORDVEC vectext;
		CString strPointStatic;
		//strPointStatic.Format(ID2GAMEWORD("ITEM_SHOP_TYPE",2));
		strPointStatic.Format(ID2GAMEWORD("ITEM_SHOP_TYPE",3));
		strPointStatic += " ";

		CBasicTextBox::STEXTMULTIWORD word_point;
		word_point.strWord = strPointStatic.GetString();
		word_point.dwColor = NS_UITEXTCOLOR::WHITE;
		vectext.push_back( word_point );

		CBasicTextBox::STEXTMULTIWORD word_epointbal;
		word_epointbal.strWord = strMoney.GetString();
		word_epointbal.dwColor = NS_UITEXTCOLOR::WHITE;
		vectext.push_back( word_epointbal );

		m_pTextTotalGPoint->AddMultiTextNoSplit( vectext );
	}




}


BOOL CItemShopWindow::CheckCart( BOOL bGift )
{
	if( m_vecItemCart.size() == 0 )
		return FALSE;

	GLCharacter* pChar = GLGaeaClient::GetInstance().GetCharacter();
	if( !pChar )	return FALSE;

	DWORD wTotalUserPoint	= 0;
	WORD wTotalOnlinePoint	= 0;
	BOOL bCanSendGift		= TRUE;
	int nItemCartIndex		= 0;

	int nItemCartSize = m_vecItemCart.size();
	for( int i=0; i< nItemCartSize; ++i )
	{
		if( i >= ITEMSHOP_MAX_CART )
			continue;

		//get shop item data
		ITEMSHOP* pShopItemData = pChar->GETITEMSHOPDATA( m_vecItemCart[i] );
		if( !pShopItemData )
		{
			CInnerInterface::GetInstance().PrintMsgText(
				NS_UITEXTCOLOR::DISABLE,
				ID2GAMEINTEXT("ITEMSHOP_BUY_ITEM_FB_NOITEM") );

			return FALSE;
		}

		//check item data
		SITEM* pItem = GLItemMan::GetInstance().GetItem( pShopItemData->sID );
		if( !pItem )
		{
			CInnerInterface::GetInstance().PrintMsgText(
				NS_UITEXTCOLOR::DISABLE,
				ID2GAMEINTEXT("ITEMSHOP_BUY_ITEM_FB_NOITEM") );

			return FALSE;
		}

		if( pShopItemData->wItemCurrency == ITEMSHOP::EMITEMSHOP_PREMIUM )
		{
			wTotalUserPoint += pShopItemData->GetTotalPrice();
			bCanSendGift = FALSE;
		}
		else if( pShopItemData->wItemCurrency == ITEMSHOP::EMITEMSHOP_ONLINE )
		{
			wTotalOnlinePoint += pShopItemData->GetTotalPrice();
		}
	}





	if( bGift )
	{
		if( !bCanSendGift )
		{
			CInnerInterface::GetInstance().PrintMsgText(
				NS_UITEXTCOLOR::DISABLE,
				ID2GAMEINTEXT("ITEMSHOP_BUY_ITEM_FB_FAIL") );

			return FALSE;
		}
	}

	return TRUE;
}

/*ufdev gifted list*/
void CItemShopWindow::SetPendingGiftSend( const CString& strRecipient )
{
	m_bPendingGiftSend = TRUE;
	m_strPendingGiftRecipient = strRecipient;
	m_sPendingGiftItem = m_sSelectItem;
}

/*ufdev gifted list*/
void CItemShopWindow::ClearPendingGiftSend()
{
	m_bPendingGiftSend = FALSE;
	m_strPendingGiftRecipient.Empty();
	m_sPendingGiftItem = NATIVEID_NULL();
}

/*ufdev gifted list*/
void CItemShopWindow::ShowPendingGiftSendResult()
{
	if( !m_bPendingGiftSend )
		return;

	CString strRecipient = m_strPendingGiftRecipient;
	SNATIVEID sItemList[ITEMSHOP_MAX_CART];
	for( int i=0; i<ITEMSHOP_MAX_CART; ++i )
		sItemList[i] = NATIVEID_NULL();
	sItemList[0] = m_sPendingGiftItem;
	ClearPendingGiftSend();

	ShowGiftSendResult( strRecipient, sItemList );
}

/*ufdev gifted list*/
void CItemShopWindow::ShowGiftSendResult( const CString& strRecipient, SNATIVEID* pItemID )
{
	if( strRecipient.IsEmpty() || !pItemID )
		return;

	BOOL bHasItem = FALSE;
	for( int i=0; i<ITEMSHOP_MAX_CART; ++i )
	{
		if( pItemID[i] != NATIVEID_NULL() )
		{
			bHasItem = TRUE;
			break;
		}
	}
	if( !bHasItem )
		return;

	CString strHeader = CInnerInterface::GetInstance().MakeString(
		ID2GAMEINTEXT("ITEMSHOP_GIFT_SEND_SUCCESS_HEADER"), strRecipient );
	CInnerInterface::GetInstance().PrintMsgText( NS_UITEXTCOLOR::YELLOW, strHeader );

	for( int i=0; i<ITEMSHOP_MAX_CART; ++i )
	{
		if( pItemID[i] == NATIVEID_NULL() )
			continue;

		SITEM* pItem = GLItemMan::GetInstance().GetItem( pItemID[i] );
		if( !pItem )
			continue;

		CString strLine = CInnerInterface::GetInstance().MakeString(
			ID2GAMEINTEXT("ITEMSHOP_GIFT_SEND_SUCCESS_ITEM"), pItem->GetName() );
		CInnerInterface::GetInstance().PrintMsgText( NS_UITEXTCOLOR::WHITE, strLine );
	}

	CInnerInterface::GetInstance().SetItemShopGiftWindowClose();
}

/*ufdev gifted list*/
void CItemShopWindow::ClearCartAfterGift()
{
	m_vecItemCart.clear();
	UpdateCart();
}
