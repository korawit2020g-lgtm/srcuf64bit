#include "StdAfx.h"
#include "InventoryWindow.h"
#include "InventoryPage.h"
#include "InventoryPageWear.h"
#include "InventoryPageWearEx.h"
#include "UITextControl.h"
#include "GLGaeaClient.h"
#include "ModalWindow.h"
#include "ModalCallerID.h"
#include "GameTextControl.h"
#include "InnerInterface.h"
#include "MarketWindow.h"
#include "d3dfont.h"
#include "DxGlobalStage.h"
#include "BasicTextButton.h"
#include "BasicButtonText.h"
#include "GLItemMan.h" 

#include "./BasicButton.h"
#include "../Lib_Engine/DxCommon/DxFontMan.h"
#include "./BasicTextBox.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

// Circular page selector above the item grid, using the existing radio skin.
// The inventory page IDs and item protocol remain unchanged.
static const float INVENTORY_PAGE_BAR_HEIGHT = 24.0f;

namespace
{
	class CInventoryPageRadioButton : public CBasicButton
	{
	public:
		CInventoryPageRadioButton() : m_pSelectedCircle(NULL), m_pPageLabel(NULL) {}

		void CreateRadioImages()
		{
			m_wFlipMode = RADIO_FLIP;
			for ( int i = 0; i < 2; ++i )
			{
				CUIControl* pCircle = new CUIControl;
				pCircle->CreateSub ( this, "BASIC_WINDOW", UI_FLAG_DEFAULT );
				// Do not depend on the Trade Inventory window being loaded.
				pCircle->SetTextureName ( "ingame_description.dds" );
				pCircle->SetTexturePos ( UIRECT((90.0f + 13.0f * float(i)) / 128.0f,
					0.0f, 13.0f / 128.0f, 13.0f / 128.0f) );
				pCircle->SetLocalPos ( UIRECT(0.0f, 0.0f, 13.0f, 13.0f) );
				pCircle->SetUseRender ( TRUE );
				pCircle->SetDiffuse ( i == 0 ? D3DCOLOR_XRGB(170, 170, 170) : D3DCOLOR_XRGB(235, 225, 205) );
				pCircle->SetVisibleSingle ( i == 0 );
				RegisterControl ( pCircle );
				if ( i == 1 ) m_pSelectedCircle = pCircle;
			}
		}

		void SetPageLabel(CBasicTextBox* pLabel)
		{
			m_pPageLabel = pLabel;
			m_pPageLabel->SetUseTextColor ( 0, TRUE );
		}

		virtual void SetFlip(BOOL bFlip)
		{
			CBasicButton::SetFlip ( bFlip );
			if ( m_pSelectedCircle ) m_pSelectedCircle->SetVisibleSingle ( bFlip );
			if ( m_pPageLabel )
				m_pPageLabel->SetTextColor ( 0, bFlip ? D3DCOLOR_XRGB(242, 218, 170) : D3DCOLOR_XRGB(195, 195, 195) );
		}

	private:
		CUIControl* m_pSelectedCircle;
		CBasicTextBox* m_pPageLabel;
	};
}

CInventoryWindow::CInventoryWindow ()
	: m_pPage( NULL )
	, m_pPageWear( NULL )
	, m_pPageWearEx( NULL )
	, m_pMoneyTextBox( NULL )
	, m_nONE_VIEW_SLOT( 4 )
	, m_nInventoryPage( 0 )
	, m_bPageBarSized( FALSE )
{
	memset ( m_pPageButton, 0, sizeof(m_pPageButton) );
}

CInventoryWindow::~CInventoryWindow ()
{
}

void CInventoryWindow::CreateSubControl ()
{
	const EMCHARCLASS emCharClass = DxGlobalStage::GetInstance().GetGameStage()->GetCharJoinData().m_CharData2.m_emClass;
	const int nClassType = CharClassToIndex ( emCharClass );

	// ??????? ??? ??????? ??????? ?????? ???? ??????? ???????.
	if( nClassType == GLCI_EXTREME_W || nClassType == GLCI_EXTREME_M )
	{
		m_pPageWearEx = new CInventoryPageWearEx;
		m_pPageWearEx->CreateSub ( this, "INVENTORY_PAGE_WEAR", UI_FLAG_DEFAULT, INVENTORY_PAGEWEAR_EX );
		m_pPageWearEx->CreateSubControl ( nClassType );
		RegisterControl ( m_pPageWearEx );
	}
	else
	{
		m_pPageWear = new CInventoryPageWear;
		m_pPageWear->CreateSub ( this, "INVENTORY_PAGE_WEAR", UI_FLAG_DEFAULT, INVENTORY_PAGEWEAR );
		m_pPageWear->CreateSubControl ( nClassType );
		RegisterControl ( m_pPageWear );
	}

	m_pPage = new CInventoryPage;
	m_pPage->CreateSub ( this, "INVENTORY_PAGE", UI_FLAG_YSIZE, INVENTORY_PAGE );
	m_pPage->CreateSubControl ();
	RegisterControl ( m_pPage );

	CUIControl* pControl = CreateControl ( "INVENTORY_MONEY_BACK" );
	pControl->SetAlignFlag ( UI_FLAG_BOTTOM );

	CBasicButton* pButton = NULL;
	pButton = CreateFlipButton ( "INVENTORY_MONEY_BUTTON", "INVENTORY_MONEY_BUTTON_F", INVENTORY_MONEY_BUTTON, CBasicButton::CLICK_FLIP );
	pButton->CreateMouseOver ( "INVENTORY_MONEY_BUTTON_F" );
	pButton->SetAlignFlag ( UI_FLAG_BOTTOM );
	pButton->SetUseDynamic ( TRUE );

#if defined(VN_PARAM) //vietnamtest%%%
	pButton = CreateFlipButton ( "VNGAINSYS_INVEN_BUTTON", "VNGAINSYS_INVEN_BUTTON_F", INVENTORY_VNGAINSYS_BUTTON, CBasicButton::CLICK_FLIP );
	pButton->CreateMouseOver ( "VNGAINSYS_INVEN_BUTTON_F" );
	pButton->SetAlignFlag ( UI_FLAG_BOTTOM );
	pButton->SetUseDynamic ( TRUE );	
#endif

	pButtonSort = CreateTextButton24 ( "INVENTORY_SORT_BUTTON", INVENTORY_SORT_BUTTON,"Sort" );
	pButtonSort->SetAlignFlag ( UI_FLAG_BOTTOM );

	const UIRECT itemPage = m_pPage->GetLocalPos();
	CUIControl* pPageBar = new CUIControl;
	pPageBar->CreateSub ( this, "BASIC_WINDOW", UI_FLAG_DEFAULT );
	pPageBar->SetLocalPos ( UIRECT(itemPage.left, itemPage.top + 1.0f, itemPage.sizeX, 22.0f) );
	pPageBar->SetTextureName ( "" );
	pPageBar->SetUseRender ( TRUE );
	pPageBar->SetDiffuse ( D3DCOLOR_XRGB(48, 48, 48) );
	RegisterControl ( pPageBar );
	CD3DFontPar* pPageFont = DxFontMan::GetInstance().LoadDxFont ( _DEFAULT_FONT, 8, 0 );
	const float pageButtonWidth = 40.0f;
	const float pageButtonGap = 4.0f;
	const float pageButtonLeft = itemPage.left +
		(itemPage.sizeX - (pageButtonWidth * EM_INVEN_PAGE_COUNT +
		pageButtonGap * (EM_INVEN_PAGE_COUNT - 1))) * 0.5f;
	for ( int i = 0; i < EM_INVEN_PAGE_COUNT; ++i )
	{
		CString strPage;
		strPage.Format ( "%d", i + 1 );
		CInventoryPageRadioButton* button = new CInventoryPageRadioButton;
		button->CreateSub ( this, "BASIC_WINDOW", UI_FLAG_DEFAULT,
			INVENTORY_PAGE_BUTTON_1 + i );
		const UIRECT newButton ( pageButtonLeft + float(i) * (pageButtonWidth + pageButtonGap),
			itemPage.top + 4.0f, pageButtonWidth, 16.0f );
		button->SetLocalPos ( newButton );
		button->SetUseRender ( FALSE );

		button->CreateRadioImages();

		CBasicTextBox* pPageLabel = new CBasicTextBox;
		pPageLabel->CreateSub ( button, "BASIC_WINDOW", UI_FLAG_DEFAULT );
		pPageLabel->SetLocalPos ( UIRECT(18.0f, -1.0f, 16.0f, 15.0f) );
		pPageLabel->SetUseRender ( FALSE );
		pPageLabel->SetFont ( pPageFont );
		pPageLabel->SetTextAlign ( TEXT_ALIGN_LEFT | TEXT_ALIGN_CENTER_Y );
		pPageLabel->SetOneLineText ( strPage, D3DCOLOR_XRGB(195, 195, 195) );
		button->RegisterControl ( pPageLabel );
		button->SetPageLabel ( pPageLabel );
		RegisterControl ( button );
		m_pPageButton[i] = button;
		m_pPageButton[i]->SetFlip ( i == 0 );
	}
	m_pPage->SetLocalPos ( UIRECT(itemPage.left, itemPage.top + INVENTORY_PAGE_BAR_HEIGHT,
		itemPage.sizeX, itemPage.sizeY) );

	CD3DFontPar* pFont8 = DxFontMan::GetInstance().LoadDxFont ( _DEFAULT_FONT, 8, D3DFONT_SHADOW | D3DFONT_ASCII );
	m_pMoneyTextBox = CreateStaticControl ( "INVENTORY_MONEY_TEXT", pFont8, NS_UITEXTCOLOR::DEFAULT, TEXT_ALIGN_LEFT );
	m_pMoneyTextBox->SetAlignFlag ( UI_FLAG_BOTTOM );
}

CBasicTextButton*  CInventoryWindow::CreateTextButton24 ( const char* szButton, UIGUID ControlID, const char* szText )
{
	const int nBUTTONSIZE = CBasicTextButton::SIZE14;
	CBasicTextButton* pTextButton = new CBasicTextButton;
	pTextButton->CreateSub ( this, "BASIC_TEXT_BUTTON14", UI_FLAG_XSIZE|UI_FLAG_YSIZE, ControlID );
	pTextButton->CreateBaseButton ( "INVENTORY_SORT_BUTTON", CBasicTextButton::SIZE14,CBasicButton::CLICK_FLIP, (char*)szText );
	pTextButton->SetFlip ( TRUE );
	RegisterControl ( pTextButton );
	return pTextButton;
}

void CInventoryWindow::Update ( int x, int y, BYTE LB, BYTE MB, BYTE RB, int nScroll, float fElapsedTime, BOOL bFirstControl )
{
	CUIWindowEx::Update ( x, y, LB, MB, RB, nScroll, fElapsedTime, bFirstControl );

	GLCHARLOGIC& ref_CharData = GLGaeaClient::GetInstance().GetCharacterLogic ();
	SetMoney ( ref_CharData.m_lnMoney );

	GLInventory& ref_Inventory = ref_CharData.m_cInventory;	
	m_pPage->LoadItemPage ( ref_Inventory );

	const int nPage = m_pPage->GetInventoryPage ();
	if ( nPage != m_nInventoryPage )
	{
		m_nInventoryPage = nPage;
		for ( int i = 0; i < EM_INVEN_PAGE_COUNT; ++i )
		{
			if ( m_pPageButton[i] ) m_pPageButton[i]->SetFlip ( i == nPage );
		}
	}
}

void CInventoryWindow::TranslateUIMessage ( UIGUID ControlID, DWORD dwMsg )
{
	if ( INVENTORY_PAGE_BUTTON_1 <= ControlID && ControlID <= INVENTORY_PAGE_BUTTON_5 )
	{
		if ( CHECK_MOUSEIN_LBUPLIKE ( dwMsg ) )
			SelectInventoryPage ( ControlID - INVENTORY_PAGE_BUTTON_1 );
		return;
	}

	switch ( ControlID )
	{
	case ET_CONTROL_TITLE:
	case ET_CONTROL_TITLE_F:
		{
			if ( (dwMsg & UIMSG_LB_DUP) && CHECK_MOUSE_IN ( dwMsg ) )
			{
				CInnerInterface::GetInstance().SetDefaultPosInterface( INVENTORY_WINDOW );
			}
		}
		break;

	case INVENTORY_SORT_BUTTON:
		{
			if ( CHECK_MOUSE_IN ( dwMsg ) )
			{
				CInnerInterface::GetInstance().SHOW_COMMON_LINEINFO ( ID2GAMEWORD("INVENTORY_BUTTON_TEXT",3), NS_UITEXTCOLOR::WHITE );
			}

			if( CHECK_MOUSEIN_LBUPLIKE( dwMsg ))
			{
				GLGaeaClient::GetInstance().GetCharacter()->ReqSortItem();
			}
		}
		break;


	case INVENTORY_PAGE:
		{
			if ( CHECK_MOUSE_IN ( dwMsg ) )
			{
				int nPosX, nPosY;
				m_pPage->GetItemIndex ( &nPosX, &nPosY );

				//CDebugSet::ToView ( 1, 1, "???? : %d %d", nPosX, nPosY );

				if ( nPosX < 0 || nPosY < 0 ) return;

				SINVENITEM sInvenItem = m_pPage->GetItem ( nPosX, nPosY ); /*ufdev 20 list in box*/

				BOOL bMarketOpen = CInnerInterface::GetInstance().IsMarketWindowOpen ();
//				if ( CUIMan::GetFocusControl () == this )
				{
					if ( sInvenItem.sItemCustom.sNativeID != NATIVEID_NULL () )
					{						
						CInnerInterface::GetInstance().SHOW_ITEM_INFO ( sInvenItem.sItemCustom, bMarketOpen, FALSE, FALSE, sInvenItem.wPosX, sInvenItem.wPosY, NATIVEID_NULL(), FALSE, 0, TRUE );
					}

					/*item preview, Juver, 2017/07/27 */
					if ( DxInputDevice::GetInstance().GetKeyState ( DIK_LMENU  ) & DXKEY_DOWNED )
					{
						if ( dwMsg & UIMSG_LB_UP )
						{
							CInnerInterface::GetInstance().PreviewItem( sInvenItem.sItemCustom );
							return;
						}
					}

					/*box contents, Juver, 2017/08/30 */
					if ( DxInputDevice::GetInstance().GetKeyState ( DIK_LMENU  ) & DXKEY_DOWNED )
					{
						if ( dwMsg & UIMSG_RB_UP )
						{
							CInnerInterface::GetInstance().ShowBoxContents( sInvenItem.sItemCustom.sNativeID );
							return;
						}
					}

					/*item link, Juver, 2017/07/31 */
					if ( DxInputDevice::GetInstance().GetKeyState ( DIK_LCONTROL ) & DXKEY_DOWNED )
					{
						if ( dwMsg & UIMSG_RB_UP )
						{
							CInnerInterface::GetInstance().LinkItem( &sInvenItem.sItemCustom );
							return;
						}
					}
				}

				/* CTRL + Left Click - Sell item, Nell, 2021/02/12 */
				if ( bMarketOpen )
				{
					
					if ( DxInputDevice::GetInstance().GetKeyState ( DIK_LCONTROL ) & DXKEY_PRESSED ) 
					{
						SNATIVEID sNativeID = GLGaeaClient::GetInstance().GetCharacter()->GET_HOLD_ITEM().sNativeID;
						if ( sNativeID != NATIVEID_NULL () )
						{
						SITEM* pItemData = GLItemMan::GetInstance().GetItem ( sNativeID );
						if ( pItemData )
						{
							CMarketWindow* pMarketWindow = CInnerInterface::GetInstance().GetMarketWindow ();
							SNATIVEID sMarketID = pMarketWindow->GetMarketID ();
							int	nPageIndex = pMarketWindow->GetPageIndex ();
//							int nPosX = nOUTOFRANGE;
//							int nPosY = nOUTOFRANGE;

							GLGaeaClient::GetInstance().GetCharacter()->ReqNpcTo ( sMarketID, nPageIndex, nPosX, nPosY );
						}
						}
						
					}
				}
				/* CTRL + Left Click - Sell item END, Nell, 2021/02/12 */

				if ( dwMsg & UIMSG_LB_UP )
				{
					if ( m_bSplitItem )
					{
						m_bSplitItem = FALSE;

						WORD wSplitPosX, wSplitPosY;
						GetSplitPos ( &wSplitPosX, &wSplitPosY );
						BOOL bDiffPos = !( nPosX == wSplitPosX && nPosY == wSplitPosY );
						BOOL bSplitable = GLGaeaClient::GetInstance().GetCharacter()->IsInvenSplitItem ( wSplitPosX, wSplitPosY );
                        if ( bDiffPos && bSplitable )
						{
							DoModal ( ID2GAMEINTEXT ( "SPLIT_ITEM" ), MODAL_QUESTION, EDITBOX_NUMBER, MODAL_SPLIT_ITEM );
						}
						else
						{
							GLGaeaClient::GetInstance().GetCharacter()->ReqInvenTo ( nPosX, nPosY );
						}
					}
					return ;
				}

				if ( dwMsg & UIMSG_RB_UP )
				{
					/*rightclick wear/unwear, Juver, 2017/06/24 */
					/*dmk14 box selection - same flow as ref: RB -> ReqInvenDrug -> ShowBoxContents */
					HRESULT hrWear = GLGaeaClient::GetInstance().GetCharacter()->ReqInvenToWear( nPosX, nPosY );
					if ( hrWear != S_OK )
						GLGaeaClient::GetInstance().GetCharacter()->ReqInvenDrug ( nPosX, nPosY );

					return ;
				}

				if ( dwMsg & UIMSG_LB_DOWN )
				{
					SetSplitPos ( nPosX, nPosY );
					m_bSplitItem = TRUE;
					return ;
				}
			}
		}
		break;

	case INVENTORY_PAGEWEAR:
		{
			if ( CHECK_MOUSE_IN ( dwMsg ) )
			{
				int nIndex = m_pPageWear->GetItemIndex ();
				if ( nIndex < 0 ) return ;				

				//if ( CUIMan::GetFocusControl () == this )
				{
					SITEMCUSTOM sItemCustom = m_pPageWear->GetItem ( nIndex );
					if ( sItemCustom.sNativeID != NATIVEID_NULL () )
					{
						CInnerInterface::GetInstance().SHOW_ITEM_INFO ( sItemCustom, FALSE, FALSE, FALSE, USHRT_MAX, USHRT_MAX );
					}

					/*item preview, Juver, 2017/07/27 */
					if ( DxInputDevice::GetInstance().GetKeyState ( DIK_LMENU  ) & DXKEY_DOWNED )
					{
						if ( dwMsg & UIMSG_LB_UP )
						{
							CInnerInterface::GetInstance().PreviewItem( sItemCustom );
							return;
						}
					}

					/*item link, Juver, 2017/07/31 */
					if ( DxInputDevice::GetInstance().GetKeyState ( DIK_LCONTROL ) & DXKEY_DOWNED )
					{
						if ( dwMsg & UIMSG_RB_UP )
						{
							CInnerInterface::GetInstance().LinkItem( &sItemCustom );
							return;
						}
					}
				}

				if ( dwMsg & UIMSG_LB_UP )
				{
					EMSLOT emSlot = m_pPageWear->GetItemSlot ();
					GLGaeaClient::GetInstance().GetCharacter()->ReqSlotTo ( emSlot );
				}

				/*rightclick wear/unwear, Juver, 2017/06/24 */
				if ( dwMsg & UIMSG_RB_UP )
				{
					EMSLOT emSlot = m_pPageWear->GetItemSlot ();

					SNATIVEID sid_item_hold = GLGaeaClient::GetInstance().GetCharacter()->GET_HOLD_ITEM().sNativeID;
					if ( sid_item_hold != NATIVEID_NULL () )
					{
						BOOL bUse = GLGaeaClient::GetInstance().GetCharacter()->InvenUseToPutOn ( emSlot );
						if ( bUse )	return;
					}

					GLGaeaClient::GetInstance().GetCharacter()->ReqWearToInven ( emSlot );
					return;
				}
			}
		}
		break;

	case INVENTORY_PAGEWEAR_EX:
		{
			if ( CHECK_MOUSE_IN ( dwMsg ) )
			{
				int nIndex = m_pPageWearEx->GetItemIndex ();
				if ( nIndex < 0 ) return ;				

				//if ( CUIMan::GetFocusControl () == this )
				{
					SITEMCUSTOM sItemCustom = m_pPageWearEx->GetItem ( nIndex );
					if ( sItemCustom.sNativeID != NATIVEID_NULL () )
					{
						CInnerInterface::GetInstance().SHOW_ITEM_INFO ( sItemCustom, FALSE, FALSE, FALSE, USHRT_MAX, USHRT_MAX );
					}

					/*item preview, Juver, 2017/07/27 */
					if ( DxInputDevice::GetInstance().GetKeyState ( DIK_LMENU  ) & DXKEY_DOWNED )
					{
						if ( dwMsg & UIMSG_LB_UP )
						{
							CInnerInterface::GetInstance().PreviewItem( sItemCustom );
							return;
						}
					}

					/*item link, Juver, 2017/07/31 */
					if ( DxInputDevice::GetInstance().GetKeyState ( DIK_LCONTROL ) & DXKEY_DOWNED )
					{
						if ( dwMsg & UIMSG_RB_UP )
						{
							CInnerInterface::GetInstance().LinkItem( &sItemCustom );
							return;
						}
					}
				}

				if ( dwMsg & UIMSG_LB_UP )
				{
					EMSLOT emSlot = m_pPageWearEx->GetItemSlot ();
					GLGaeaClient::GetInstance().GetCharacter()->ReqSlotTo ( emSlot );
				}

				/*rightclick wear/unwear, Juver, 2017/06/24 */
				if ( dwMsg & UIMSG_RB_UP )
				{
					EMSLOT emSlot = m_pPageWearEx->GetItemSlot ();

					SNATIVEID sid_item_hold = GLGaeaClient::GetInstance().GetCharacter()->GET_HOLD_ITEM().sNativeID;
					if ( sid_item_hold != NATIVEID_NULL () )
					{
						BOOL bUse = GLGaeaClient::GetInstance().GetCharacter()->InvenUseToPutOn ( emSlot );
						if ( bUse )	return;
					}

					GLGaeaClient::GetInstance().GetCharacter()->ReqWearToInven ( emSlot );
					return;
				}
			}
		}
		break;

	case INVENTORY_MONEY_BUTTON:
		{
			if ( CHECK_MOUSEIN_LBUPLIKE ( dwMsg ) )
			{
				if ( CInnerInterface::GetInstance().IsStorageWindowOpen () )
				{
					DoModal ( ID2GAMEINTEXT("PLAYINTERFACE_31"), MODAL_INPUT, EDITBOX_MONEY, MODAL_SAVEMONEY );
				}
				else if ( CInnerInterface::GetInstance().IsClubStorageWindowOpen () )
				{
					DoModal ( ID2GAMEINTEXT("PLAYINTERFACE_31"), MODAL_INPUT, EDITBOX_MONEY, MODAL_CLUB_SAVEMONEY );
				}
				else
				{
					if ( GLCONST_CHAR::bMONEY_DROP2FIELD )
					{
						DoModal ( ID2GAMEINTEXT("MONEYTO_FIELD"), MODAL_INPUT, EDITBOX_MONEY, MODAL_INVENTORY_MONEY_TO_FIELD );
					}
				}
			}
		}
		break;
#if defined(VN_PARAM) //vietnamtest%%%
	case INVENTORY_VNGAINSYS_BUTTON:
		{
			if ( CHECK_MOUSE_IN ( dwMsg ) )
			{

				if ( dwMsg & UIMSG_LB_UP )
				{
					if ( !CInnerInterface::GetInstance().IsVisibleGroup ( VNGAINSYS_WINDOW ) )
					{
						CInnerInterface::GetInstance().ShowGroupFocus ( VNGAINSYS_WINDOW );
					}
					else
					{
						CInnerInterface::GetInstance().HideGroup ( VNGAINSYS_WINDOW );
					}
				}
			}
		}
		break;
#endif
	case ET_CONTROL_BUTTON:
		{
			if ( CHECK_MOUSEIN_LBUPLIKE ( dwMsg ) )
			{
				CInnerInterface::GetInstance().HideGroup ( MARKET_WINDOW );
				CInnerInterface::GetInstance().HideGroup ( STORAGE_WINDOW );
				CInnerInterface::GetInstance().HideGroup ( CLUB_STORAGE_WINDOW );
			}
		}
		break;
	}

	CUIWindowEx::TranslateUIMessage ( ControlID, dwMsg );
}

void CInventoryWindow::SetMoney ( LONGLONG Money )
{
	//	???????
	CString strTemp = NS_UITEXTCONTROL::MAKE_MONEY_FORMAT ( Money, 3, "," );
	m_pMoneyTextBox->SetOneLineText ( strTemp );
}

void CInventoryWindow::GetSplitPos ( WORD* pwPosX, WORD* pwPosY )
{
	*pwPosX = m_wSplitItemPosX;
	*pwPosY = m_wSplitItemPosY;
}

void CInventoryWindow::SetSplitPos ( WORD wPosX, WORD wPosY )
{
	m_wSplitItemPosX = wPosX;
	m_wSplitItemPosY = wPosY;
}

void	CInventoryWindow::SetOneViewSlot ( const int& nONE_VIEW_SLOT )
{
	const int nPageViewSlot = EM_INVEN_PAGE_SIZE_Y;
	CUIControl TempControl;
	TempControl.Create ( 1, "INVENTORY_ITEM_SLOT0" );

	CUIControl TempControl2;
	TempControl2.Create ( 2, "INVENTORY_ITEM_SLOT1" );

	const UIRECT& rcTempGlobalPos = TempControl.GetGlobalPos ();
	D3DXVECTOR2 vONE_SLOT_SIZE ( rcTempGlobalPos.sizeX, rcTempGlobalPos.sizeY );

	const UIRECT& rcTempGlobalPos2 = TempControl2.GetGlobalPos ();

	const float fSlotGap = rcTempGlobalPos2.top - rcTempGlobalPos.bottom;

	const float fOldSizeY = (vONE_SLOT_SIZE.y+fSlotGap) * m_nONE_VIEW_SLOT;
	const float fNewSizeY = (vONE_SLOT_SIZE.y+fSlotGap) * nPageViewSlot;
	const float fPageBarSizeY = m_bPageBarSized ? 0.0f : INVENTORY_PAGE_BAR_HEIGHT;
	const float fDIFF_SIZE_Y = fNewSizeY - fOldSizeY + fPageBarSizeY;

	const UIRECT& rcGlobalPos = GetGlobalPos ();
	UIRECT rcNewGlobalPos ( rcGlobalPos.left, rcGlobalPos.top,
		rcGlobalPos.sizeX, rcGlobalPos.sizeY + fDIFF_SIZE_Y );

	WORD wFlagAlignBACK = GetAlignFlag ();
	SetAlignFlag ( UI_FLAG_YSIZE );
	
	AlignSubControl ( rcGlobalPos, rcNewGlobalPos );
	// The added header belongs to the window, not the grid's hit area.
	// Keep ten full item rows and the money/sort footer clear of the page.
	if ( !m_bPageBarSized )
	{
		const UIRECT page = m_pPage->GetLocalPos();
		m_pPage->SetLocalPos ( UIRECT(page.left, page.top, page.sizeX,
			page.sizeY - INVENTORY_PAGE_BAR_HEIGHT) );
	}
	SetGlobalPos ( rcNewGlobalPos );
	
	SetAlignFlag ( wFlagAlignBACK );

	m_pPage->SetOneViewSlot ( nPageViewSlot );
	m_nONE_VIEW_SLOT = nPageViewSlot;
	m_bPageBarSized = TRUE;
	SelectInventoryPage ( m_nInventoryPage );
}

void CInventoryWindow::SelectInventoryPage ( int nPage )
{
	if ( nPage < 0 ) nPage = 0;
	if ( nPage >= EM_INVEN_PAGE_COUNT ) nPage = EM_INVEN_PAGE_COUNT - 1;
	m_nInventoryPage = nPage;
	if ( m_pPage ) m_pPage->SetInventoryPage ( nPage );
	for ( int i = 0; i < EM_INVEN_PAGE_COUNT; ++i )
	{
		if ( m_pPageButton[i] ) m_pPageButton[i]->SetFlip ( i == nPage );
	}
}

void CInventoryWindow::SetVisibleSingle ( BOOL bVisible )
{
	CUIWindowEx::SetVisibleSingle( bVisible );

	if( bVisible )
	{
		if( m_pPageWearEx )
		{
			if( GLGaeaClient::GetInstance().GetCharacter()->IsUseArmSub() )
			{
				m_pPageWearEx->SetTabButton( FALSE );
			}
			else
			{
				m_pPageWearEx->SetTabButton( TRUE );
			}

		}
	}
}

void CInventoryWindow::SetArmSwapTabButton( BOOL bArmSub )
{
	if( m_pPageWearEx )
	{
		m_pPageWearEx->SetTabButton( bArmSub );
	}
}
