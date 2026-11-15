#include "StdAfx.h"

#include "ItemBankWindow.h"
#include "ItemBankPage.h"
#include "./BasicButton.h"
#include "GLGaeaClient.h"
#include "./BasicTextBox.h"
#include "InnerInterface.h"
#include "ModalCallerID.h"
#include "../Lib_Engine/DxCommon/DxFontMan.h"
#include "ModalWindow.h"
#include "UITextControl.h"
#include "GameTextControl.h"
#include "BasicTextButton.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

CItemBankWindow::CItemBankWindow () :
	m_pPage ( NULL ), m_pReceiveAll(NULL), m_bReceiveAll(false), m_claimDelay(0), m_claimFailures(0)
{
}

CItemBankWindow::~CItemBankWindow ()
{
}

#include "ItemBankClaimAll.inl"

void CItemBankWindow::CreateSubControl ()
{	
//	CreateTextButton ( "ITEMBANK_REFRESH_BUTTON", ITEMBANK_REFRESH_BUTTON, const_cast<char*>(ID2GAMEWORD("ITEMBANK_REFRESH_BUTTON")) );

	CItemBankPage* pItemBankPage = new CItemBankPage;
	pItemBankPage->CreateSub ( this, "ITEMBANK_PAGE", UI_FLAG_DEFAULT, ITEMBANK_PAGE );
	pItemBankPage->CreateSubControl ();	
	RegisterControl ( pItemBankPage );
    m_pPage = pItemBankPage;
    // Add a footer without changing the inventory grid or requiring new XML.
    const UIRECT page = m_pPage->GetLocalPos();
    UIRECT window = GetGlobalPos();
    const float bottom = page.top + page.sizeY;
    window.sizeY = bottom + 34.0f;
    window.bottom = window.top + window.sizeY;
    const UIRECT oldLocal = GetLocalPos();
    UIRECT newLocal(oldLocal.left, oldLocal.top, oldLocal.sizeX, window.sizeY);
    const WORD oldFlags = GetAlignFlag();
    SetAlignFlag(oldFlags | UI_FLAG_YSIZE);
    AlignSubControl(oldLocal, newLocal);
    SetAlignFlag(oldFlags);
    SetGlobalPos(window);
    CBasicTextButton* button = new CBasicTextButton;
    button->CreateSub(this, "BASIC_TEXT_BUTTON22", UI_FLAG_XSIZE, ITEMBANK_RECEIVE_ALL);
    button->CreateBaseButton("BASIC_TEXT_BUTTON22", CBasicTextButton::SIZE22,
        CBasicButton::CLICK_FLIP, SHOP_RECEIVE_ALL);
    RegisterControl(button);
    const UIRECT oldButton = button->GetLocalPos();
    const UIRECT newButton(page.left, bottom + 5.0f, page.sizeX, 22.0f);
    button->AlignSubControl(oldButton, newButton);
    button->SetLocalPos(newButton);
    button->SetGlobalPos(UIRECT(window.left + page.left, window.top + bottom + 5.0f, page.sizeX, 22.0f));
    m_pReceiveAll = button;
}

CBasicTextButton*  CItemBankWindow::CreateTextButton ( char* szButton, UIGUID ControlID, char* szText )
{
	const int nBUTTONSIZE = CBasicTextButton::SIZE14;
	CBasicTextButton* pTextButton = new CBasicTextButton;
	pTextButton->CreateSub ( this, "BASIC_TEXT_BUTTON14", UI_FLAG_XSIZE, ControlID );
	pTextButton->CreateBaseButton ( szButton, nBUTTONSIZE, CBasicButton::CLICK_FLIP, szText );
	RegisterControl ( pTextButton );

	return pTextButton;
}


void CItemBankWindow::InitItemBank ()
{
	m_pPage->UnLoadItemPage ();

	GLCharacter* pCharacter = GLGaeaClient::GetInstance().GetCharacter();
	m_pPage->LoadItemPage ( pCharacter->m_cInvenCharged );
}

void CItemBankWindow::ClearItemBank()
{ 
    m_bReceiveAll = false;
    m_claimQueue.clear();
	m_pPage->UnLoadItemPage ();
}

void CItemBankWindow::TranslateUIMessage ( UIGUID ControlID, DWORD dwMsg )
{
	CUIWindowEx::TranslateUIMessage ( ControlID, dwMsg );

	
	if ( ET_CONTROL_TITLE == ControlID || ET_CONTROL_TITLE_F == ControlID ) 
	{
		if ( (dwMsg & UIMSG_LB_DUP) && CHECK_MOUSE_IN ( dwMsg ) )
		{
			CInnerInterface::GetInstance().SetDefaultPosInterface( ITEMBANK_WINDOW );
			return;
		}		
	}
    else if (ITEMBANK_RECEIVE_ALL == ControlID)
    {
        if (CHECK_MOUSE_IN(dwMsg) && (dwMsg & UIMSG_LB_UP)) StartReceiveAll();
    }
    else if ( ITEMBANK_PAGE == ControlID )
	{
		if ( CHECK_MOUSE_IN ( dwMsg ) )
		{
			int nPosX, nPosY;
			m_pPage->GetItemIndex ( &nPosX, &nPosY );

			//CDebugSet::ToView ( 1, 3, "[itembank] Page:%d %d / %d", nPosX, nPosY );

			if ( nPosX < 0 || nPosY < 0 ) return ;

			SINVENITEM sInvenItem = m_pPage->GetItem ( nPosX, nPosY );
			if ( sInvenItem.sItemCustom.sNativeID != NATIVEID_NULL () )
			{
				CInnerInterface::GetInstance().SHOW_ITEM_INFO ( sInvenItem.sItemCustom, FALSE, FALSE, FALSE, sInvenItem.wPosX, sInvenItem.wPosY );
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

			if ( dwMsg & UIMSG_LB_UP )
			{
				if (!m_bReceiveAll) GLGaeaClient::GetInstance().GetCharacter()->ReqChargedItemTo ( static_cast<WORD>(nPosX), static_cast<WORD>(nPosY) );
				return ;
			}
		}
	}
}