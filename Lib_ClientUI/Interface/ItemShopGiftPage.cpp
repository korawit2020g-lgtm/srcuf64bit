#include "StdAfx.h"
#include "ItemShopGiftPage.h"
#include "ItemShopGiftWindow.h"
#include "ItemShopWindow.h"
#include "BasicTextBoxEx.h"
#include "BasicScrollBarEx.h"
#include "./BasicScrollThumbFrame.h"
#include "../Lib_Engine/DxCommon/DxFontMan.h"
#include "GameTextControl.h"
#include "BasicTextButton.h"
#include "./UIEditBox.h"
#include "BasicLineBox.h"
#include "InnerInterface.h"
#include "ModalWindow.h"
#include "UITextControl.h"
#include "ModalCallerID.h"
#include "BasicChat.h"
#include "../Lib_Engine/GUInterface/UIKeyCheck.h"
#include "GLGaeaClient.h"
#include "DXInputString.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

/*10-6-2023 Item Shop Gifting System - ufdev*/

const int CItemShopGiftPage::nLIMIT_CHAR = 16;

CItemShopGiftPage::CItemShopGiftPage ()
: m_nSelectIndex ( -1 )
, m_bINIT( FALSE )
, m_pListText(NULL)
, m_pListScrollBar(NULL)
, m_pButtonGift(NULL)
, m_pButtonCancel(NULL)
{
}

CItemShopGiftPage::~CItemShopGiftPage ()
{
}

HRESULT CItemShopGiftPage::InitDeviceObjects ( LPDIRECT3DDEVICEQ pd3dDevice )
{
	GASSERT( pd3dDevice );

	HRESULT hr = S_OK;
	hr = CUIGroup::InitDeviceObjects ( pd3dDevice );
	if ( FAILED ( hr ) ) return hr;

	m_bINIT = TRUE;

	LoadFriendList();

	return S_OK;
}

void CItemShopGiftPage::CreateSubControl ()
{
	CD3DFontPar* pFont9 = DxFontMan::GetInstance().LoadDxFont ( _DEFAULT_FONT, 9, _DEFAULT_FONT_FLAG );

	//	�ؽ�Ʈ �ڽ�
	{
		CBasicTextBoxEx* pTextBox = new CBasicTextBoxEx;
		pTextBox->CreateSub ( this, "ITEM_SHOP_GIFT_FRIEND_LISTBOX", UI_FLAG_DEFAULT, FRIEND_LIST_TEXTBOX );
		pTextBox->SetFont ( pFont9 );		
		pTextBox->SetLineInterval ( 3.0f );
		pTextBox->SetSensitive ( true );
		pTextBox->SetLimitLine ( 10000 );
		RegisterControl ( pTextBox );
		m_pListText = pTextBox;

		int nTotalLine = pTextBox->GetVisibleLine ();

		//	��ũ�ѹ�
		CBasicScrollBarEx* pScrollBar = new CBasicScrollBarEx;
		pScrollBar->CreateSub ( this, "BASIC_SCROLLBAR", UI_FLAG_RIGHT | UI_FLAG_YSIZE, FRIEND_LIST_SCROLLBAR );
		pScrollBar->CreateBaseScrollBar ( "ITEM_SHOP_GIFT_FRIEND_SCROLLBAR" );
		pScrollBar->GetThumbFrame()->SetState ( 1, nTotalLine );
		RegisterControl ( pScrollBar );
		m_pListScrollBar = pScrollBar;
	}

	m_pButtonGift = CreateTextButton14 ( "ITEM_SHOP_GIFT_BUTTON_SEND", FRIEND_LIST_BUTTON_GIFT, (char*)ID2GAMEWORD("ITEM_SHOP_GIFT",0) );
	m_pButtonCancel = CreateTextButton14 ( "ITEM_SHOP_GIFT_BUTTON_CANCEL", FRIEND_LIST_BUTTON_CANCEL, (char*)ID2GAMEWORD("ITEM_SHOP_GIFT",1) );
}

CBasicTextButton* CItemShopGiftPage::CreateTextButton14 ( char* szButton, UIGUID ControlID , char* szText )
{
	const int nBUTTONSIZE = CBasicTextButton::SIZE18;
	CBasicTextButton* pButton = new CBasicTextButton;
	pButton->CreateSub ( this, "BASIC_TEXT_BUTTON18", UI_FLAG_XSIZE, ControlID );
	pButton->CreateBaseButton ( szButton, nBUTTONSIZE, CBasicButton::CLICK_FLIP, szText );
	RegisterControl ( pButton );
	return pButton;
}

void CItemShopGiftPage::LoadFriendList ()
{
	if( !m_bINIT ) return; // InitDeviceObject() ȣ�� �Ŀ� ���� �Ǿ�� �Ѵ�.

	//	ģ�� ����� �����Ѵ�.
	m_pListText->ClearText ();

	GLFriendClient::FRIENDMAP& FriendMap = GLFriendClient::GetInstance().GetFriend();

	{
		GLFriendClient::FRIENDMAP_ITER iter = FriendMap.begin ();
		GLFriendClient::FRIENDMAP_ITER iter_end = FriendMap.end ();	
		for ( ; iter != iter_end; ++iter )
		{
			SFRIEND& sFriend = (*iter).second;
			if ( sFriend.IsBLOCK() ) continue;
			if ( sFriend.bONLINE ) LoadFriend ( sFriend );
		}
	}

	{
		GLFriendClient::FRIENDMAP_ITER iter = FriendMap.begin ();
		GLFriendClient::FRIENDMAP_ITER iter_end = FriendMap.end ();	
		for ( ; iter != iter_end; ++iter )
		{
			SFRIEND& sFriend = (*iter).second;
			if ( sFriend.IsBLOCK() ) continue;
			if ( !sFriend.bONLINE ) LoadFriend ( sFriend );
		}
	}

	m_pListText->SetCurLine ( 0 );

	const int nTotal = m_pListText->GetCount ();
	const int nViewPerPage = m_pListText->GetVisibleLine ();	
	m_pListScrollBar->GetThumbFrame()->SetState ( nTotal, nViewPerPage );
	m_pListScrollBar->GetThumbFrame()->SetPercent ( 0.0f );
}

void CItemShopGiftPage::LoadFriend ( const SFRIEND& sFriend )
{
	const CString& strName = sFriend.szCharName;
	bool bOnline = sFriend.bONLINE;

	static CString strKeyword[] =
	{
		"FRIEND_ONLINE",
			"FRIEND_OFFLINE"
	};

	D3DCOLOR dwTextColor;
	int nIcon;

	if ( bOnline && sFriend.nCharFlag != EMFRIEND_BETRAY)
	{
		dwTextColor = NS_UITEXTCOLOR::WHITE;
		nIcon = ONLINE;
	}
	else
	{
		dwTextColor = NS_UITEXTCOLOR::DARKGRAY;
		nIcon = OFFLINE;
	}

	if( sFriend.nCharFlag == EMFRIEND_BETRAY ) // Note : ������ ���� ģ������ ������ ���
	{
		dwTextColor = NS_UITEXTCOLOR::FRIEND_OFF;
		nIcon = OFFLINE;
		bOnline = FALSE;
	}

	CString strTemp;

	if( CInnerInterface::GetInstance().IsCHANNEL () && bOnline )
	{
		strTemp.Format( "[%d]%s", sFriend.nCHANNEL, strName );
	}
	else
	{
		strTemp.Format( "%s", strName );
	}

	int nIndex = m_pListText->AddText ( strTemp, dwTextColor );	
	m_pListText->SetTextImage ( nIndex, strKeyword[nIcon] );	
	m_pListText->SetTextData ( nIndex, sFriend.nCharID );
}

BOOL CItemShopGiftPage::GetFriend ( const int nCharID, CString & strName )
{
	GLFriendClient::FRIENDMAP& FriendMap = GLFriendClient::GetInstance().GetFriend();

	GLFriendClient::FRIENDMAP_ITER iter = FriendMap.begin ();
	GLFriendClient::FRIENDMAP_ITER iter_end = FriendMap.end ();	
	for ( ; iter != iter_end; ++iter )
	{
		SFRIEND& sFriend = (*iter).second;
		if ( sFriend.nCharID == nCharID )
		{
			strName = sFriend.szCharName;
			return TRUE;
		}
	}

	return FALSE;
}

BOOL CItemShopGiftPage::SetFriendInfo( const int nCharID )
{
	GLFriendClient::FRIENDMAP& FriendMap = GLFriendClient::GetInstance().GetFriend();

	GLFriendClient::FRIENDMAP_ITER iter = FriendMap.begin ();
	GLFriendClient::FRIENDMAP_ITER iter_end = FriendMap.end ();	
	for ( ; iter != iter_end; ++iter )
	{
		if( (*iter).second.nCharID == nCharID )
		{
			SFRIEND& sFriend = (*iter).second;
			m_sFriend = sFriend;

			return TRUE;
		}
	}

	return FALSE;
}

void CItemShopGiftPage::TranslateUIMessage ( UIGUID cID, DWORD dwMsg )
{
	CUIGroup::TranslateUIMessage ( cID, dwMsg );

	switch ( cID )
	{
	case FRIEND_LIST_TEXTBOX:
		{
			if ( CHECK_MOUSE_IN ( dwMsg ) )
			{
				const int nIndex = m_pListText->GetSelectPos ();
				if ( nIndex < 0 || m_pListText->GetCount () <= nIndex ) return ;

				m_pListText->SetUseOverColor ( TRUE );
				m_pListText->SetOverColor ( nIndex, NS_UITEXTCOLOR::DARKORANGE );

				if( UIMSG_LB_UP & dwMsg )
				{
					m_nSelectIndex = nIndex;

					int nCharID = m_pListText->GetTextData ( m_nSelectIndex );
					if( !GetFriend( nCharID, m_strSelectName ) ) m_strSelectName.Empty();
				}
			}
		}
		break;

	case FRIEND_LIST_BUTTON_GIFT:
		{
			if ( CHECK_MOUSEIN_LBUPLIKE ( dwMsg ) )
			{
				if ( m_nSelectIndex < 0 ) return ;

				int nCharID = m_pListText->GetTextData ( m_nSelectIndex );

				CString strName;
				if( GetFriend( nCharID, strName ) ) MOVETO_FRIEND ( strName ); //	ģ������ �̵�
			}
		}
		break;

	case FRIEND_LIST_BUTTON_CANCEL:
		{
			if ( CHECK_MOUSEIN_LBUPLIKE ( dwMsg ) )
			{
				CInnerInterface::GetInstance().SetItemShopGiftWindowClose();
			}
		}
		break;
	}
}

void CItemShopGiftPage::MOVETO_FRIEND ( const CString& strName )
{
	if ( !strName.GetLength () ) return ;

	m_strSelectName = strName;

	if( CInnerInterface::GetInstance().GetItemShop()->IsCartMode() )
	{
		CString strCombine = CInnerInterface::GetInstance().MakeString ( ID2GAMEINTEXT("ITEM_SHOP_CART_SEND_GIFT_QUESTION"), strName );
		DoModal ( strCombine, MODAL_QUESTION, YESNO, MODAL_ITEMSHOP_GIFTITEM );
	}
	else
	{
		CString strItemName = CInnerInterface::GetInstance().GetItemShop()->m_pItemName;

		CString strCombine = CInnerInterface::GetInstance().MakeString ( ID2GAMEINTEXT("ITEM_SHOP_GIFT_ITEM"), strName, strItemName );
		DoModal ( strCombine, MODAL_QUESTION, YESNO, MODAL_ITEMSHOP_GIFTITEM );
	}
}

void CItemShopGiftPage::Update ( int x, int y, BYTE LB, BYTE MB, BYTE RB, int nScroll, float fElapsedTime, BOOL bFirstControl )
{
	m_pListText->SetUseOverColor ( FALSE );
	if ( 0 <= m_nSelectIndex && m_nSelectIndex < m_pListText->GetCount () )
		m_pListText->SetUseTextColor ( m_nSelectIndex, FALSE );

	CUIGroup::Update ( x, y, LB, MB, RB, nScroll, fElapsedTime, bFirstControl );


	if ( 0 <= m_nSelectIndex && m_nSelectIndex < m_pListText->GetCount () )
	{
		m_pListText->SetUseTextColor ( m_nSelectIndex, TRUE );
		m_pListText->SetTextColor ( m_nSelectIndex, NS_UITEXTCOLOR::ORANGE );
	}

	{
		CBasicScrollThumbFrame* const pThumbFrame = m_pListScrollBar->GetThumbFrame ();

		const int nTotalLine = m_pListText->GetTotalLine ();
		const int nLinePerOneView = m_pListText->GetVisibleLine ();
		CDebugSet::ToView ( 1, 10, "���̴� ���� %d", nLinePerOneView );
		pThumbFrame->SetState ( nTotalLine, nLinePerOneView );
		if ( nLinePerOneView < nTotalLine )
		{
			const int nMovableLine = nTotalLine - nLinePerOneView;
			float fPercent = pThumbFrame->GetPercent ();
			int nPos = (int)floor(fPercent * nMovableLine);
			m_pListText->SetCurLine ( nPos );			
		}
	}
}

void CItemShopGiftPage::SetVisibleSingle ( BOOL bVisible )
{
	CUIGroup::SetVisibleSingle ( bVisible );

	if( bVisible )
	{
		LoadFriendList ();

		m_nSelectIndex = -1;
	}
}