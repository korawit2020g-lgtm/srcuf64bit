/*dmk14 reform*/
#include "StdAfx.h"
#include "ItemRebuild.h"

#include "D3DFont.h"
#include "ItemImage.h"
#include "ItemMove.h"
#include "BasicTextButton.h"
#include "UITextControl.h"
#include "GameTextControl.h"
#include "InnerInterface.h"
#include "GLItemMan.h"
#include "GLGaeaClient.h"

#include "BasicLineBoxEx.h"
#include "UIInfoloader.h"
#include "BasicTextBox.h"
#include "ItemRebuildOption.h"
#include "GameTextControl.h"

#include "./BasicTextBox.h"
#include "../Lib_Engine/DxCommon/DxFontMan.h"
#include "../Lib_ClientUI/Interface/ModalWindow.h"
#include "../Lib_ClientUI/Interface/ModalCallerID.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

//--------------------------------------------------------------------
// ItemRebuild
//--------------------------------------------------------------------
CItemRebuild::CItemRebuild()	// ITEMREBUILD_MARK
	: m_pItemImage( NULL )
	, m_pItemSealImage( NULL )
	, m_pMoneyTextBox( NULL )
	, m_pOkButton(NULL)
	, m_pPrevButton(NULL)
	, m_pHelpTextBox(NULL)
	, nNumSelOpt( 0 )
	, m_wMaxRemodel( 0 )
	, sRebuildBack( NATIVEID_NULL() )
	, sSealedBack( NATIVEID_NULL() ) 
	, m_bSortOpt( false )
{
	for( int i=0;i<SRANDOM_GEN::MAX_OPT;i++)	
	{
		m_emLockOpt[i]=EMR_OPT_NULL;
		m_pOptionBefore[i]=NULL;
	}
	memset ( m_pOption, 0, sizeof ( CItemRebuildOption* ) * SRANDOM_GEN::MAX_OPT );
}

CItemRebuild::~CItemRebuild()
{
}

CItemRebuildOption* CItemRebuild::CreateCheckBox ( CString strKeyword, UIGUID ControlID )
{
	CItemRebuildOption* pCheck = new CItemRebuildOption;
	pCheck->CreateSub ( this, strKeyword.GetString (), UI_FLAG_XSIZE | UI_FLAG_YSIZE, ControlID );
	pCheck->CreateSubControl();
	pCheck->SetVisibleSingle( FALSE );
	RegisterControl ( pCheck );

	return pCheck;
}

VOID CItemRebuild::CreateSubControl()
{
	CD3DFontPar* pFont = DxFontMan::GetInstance().LoadDxFont( _DEFAULT_FONT, 9 );
	CD3DFontPar* pFontBefore = DxFontMan::GetInstance().LoadDxFont( _DEFAULT_FONT, 9 );
	//linebox
	{
		CBasicLineBoxEx* pBasicLineBox = new CBasicLineBoxEx;
		pBasicLineBox->CreateSub ( this, "BASIC_LINE_BOX_OUTER", UI_FLAG_XSIZE | UI_FLAG_YSIZE );
		pBasicLineBox->CreateBaseBoxQuestList ( "ITEM_REBUILD_LINE_BOX" );
		RegisterControl ( pBasicLineBox );
	}

	{
		m_pItemImage = new CItemImage;
		m_pItemImage->CreateSub( this, "ITEM_REBUILD_ITEM_SLOT", UI_FLAG_DEFAULT, ITEM_REBUILD_ITEM_SLOT );
		m_pItemImage->CreateSubControl();
		RegisterControl( m_pItemImage );
	}

	// Sealed card: the number of lockable options comes from sSuitOp.wReModelNum.
	{
		m_pItemSealImage = new CItemImage;
		m_pItemSealImage->CreateSub( this, "ITEM_REBUILD_SEALED_CARD_SLOT", UI_FLAG_DEFAULT, ITEM_REBUILD_ITEM_SEAL_SLOT );
		m_pItemSealImage->CreateSubControl();
		RegisterControl( m_pItemSealImage );
	}

	// ���ߵǴµ�?
	{
		CUIControl* pControl = CreateControl( "ITEM_REBUILD_MONEY_BACK" );
		pControl->SetAlignFlag( UI_FLAG_BOTTOM );

		pControl = CreateControl( "ITEM_REBUILD_MONEY_IMAGE" );
		pControl->SetAlignFlag( UI_FLAG_BOTTOM );

		CD3DFontPar* pFont = DxFontMan::GetInstance().LoadDxFont( _DEFAULT_FONT, 8, D3DFONT_SHADOW | D3DFONT_ASCII );
		m_pMoneyTextBox = CreateStaticControl( "ITEM_REBUILD_MONEY_TEXT", pFont, NS_UITEXTCOLOR::DEFAULT, TEXT_ALIGN_LEFT );
		m_pMoneyTextBox->SetAlignFlag( UI_FLAG_BOTTOM );

		m_pOptionBefore[0] = CreateStaticControl( "ITEM_REBUILD_ITEM_OPTION00", pFontBefore, NS_UITEXTCOLOR::PRIVATE, TEXT_ALIGN_LEFT );
		m_pOptionBefore[1] = CreateStaticControl( "ITEM_REBUILD_ITEM_OPTION01", pFontBefore, NS_UITEXTCOLOR::PRIVATE, TEXT_ALIGN_LEFT );
		m_pOptionBefore[2] = CreateStaticControl( "ITEM_REBUILD_ITEM_OPTION02", pFontBefore, NS_UITEXTCOLOR::PRIVATE, TEXT_ALIGN_LEFT );
		m_pOptionBefore[3] = CreateStaticControl( "ITEM_REBUILD_ITEM_OPTION03", pFontBefore, NS_UITEXTCOLOR::PRIVATE, TEXT_ALIGN_LEFT );
		
		m_pOptionBefore[0]->ClearText();
		m_pOptionBefore[1]->ClearText();
		m_pOptionBefore[2]->ClearText();
		m_pOptionBefore[3]->ClearText();
	}

	// ����, ����
	{
		m_pOkButton = new CBasicTextButton;
		m_pOkButton->CreateSub( this, "BASIC_TEXT_BUTTON14", UI_FLAG_DEFAULT, ITEM_REBUILD_OK_BUTTON );
		m_pOkButton->CreateBaseButton( "ITEM_REBUILD_OK_BUTTON", CBasicTextButton::SIZE14,
									CBasicButton::CLICK_FLIP, ID2GAMEINTEXT( "ITEM_REBUILD_OK" ) );
		m_pOkButton->SetShortcutKey( DIK_RETURN, DIK_NUMPADENTER );
		m_pOkButton->SetVisibleSingle( FALSE );
		RegisterControl( m_pOkButton );

		CBasicTextButton * pButton = new CBasicTextButton;
		pButton->CreateSub( this, "BASIC_TEXT_BUTTON14", UI_FLAG_DEFAULT, ITEM_REBUILD_CANCEL_BUTTON );
		pButton->CreateBaseButton( "ITEM_REBUILD_CANCEL_BUTTON", CBasicTextButton::SIZE14,
									CBasicButton::CLICK_FLIP, ID2GAMEINTEXT( "ITEM_REBUILD_CANCEL" ) );
		pButton->SetShortcutKey( DIK_ESCAPE );
		RegisterControl( pButton );


		CString strKeyword[ SRANDOM_GEN::MAX_OPT ] =
		{
			"ITEM_REBUILD_ITEM_OPTION00",
			"ITEM_REBUILD_ITEM_OPTION01",
			"ITEM_REBUILD_ITEM_OPTION02",
			"ITEM_REBUILD_ITEM_OPTION03"
		};

		for( int i=0;i<SRANDOM_GEN::MAX_OPT;++i )
		{
			m_pOption[i] = CreateCheckBox(  strKeyword[i].GetString(), ITEM_REBUILD_ITEM_OPTION00 + i );
		}
	}
}

VOID CItemRebuild::Update( INT x, INT y, BYTE LB, BYTE MB, BYTE RB, INT nScroll, FLOAT fElapsedTime, BOOL bFirstControl )
{
	CUIWindowEx::Update ( x, y, LB, MB, RB, nScroll, fElapsedTime, bFirstControl );

	GLCHARLOGIC& ref_CharData = GLGaeaClient::GetInstance().GetCharacterLogic();

	SITEMCUSTOM sSealedCustom = GLGaeaClient::GetInstance().GetCharacter()->GET_SEALED_ITEM();
	if( m_pItemSealImage )
	{
		if( sSealedCustom.sNativeID == NATIVEID_NULL() )
		{
			if( sSealedBack != NATIVEID_NULL() ) Init( true );
			sSealedBack = NATIVEID_NULL();
			m_wMaxRemodel = 0;
			m_pItemSealImage->ResetItem();
		}
		else
		{
			if( sSealedBack != sSealedCustom.sNativeID )
			{
				sSealedBack = sSealedCustom.sNativeID;
				Init( true );
			}

			SITEM* pSealedItem = GLItemMan::GetInstance().GetItem( sSealedCustom.sNativeID );
			if( pSealedItem )
			{
				m_wMaxRemodel = pSealedItem->sSuitOp.wReModelNum;
				m_pItemSealImage->SetItem( pSealedItem->sBasicOp.sICONID, pSealedItem->GetInventoryFile() );
			}
			else
			{
				m_wMaxRemodel = 0;
				m_pItemSealImage->ResetItem();
			}
		}
	}
	
	//if( m_pHelpTextBox ) 
	//{
	//	m_pHelpTextBox->ClearText();
	//	m_pHelpTextBox->AddText( ID2GAMEINTEXT( "ITEM_REBUILD_USE_REBUILD" ), NS_UITEXTCOLOR::DEFAULT );
	//}

	SITEMCUSTOM sItemCustom = GLGaeaClient::GetInstance().GetCharacter()->GET_REBUILD_ITEM();
	if( m_pItemImage )
	{
		if( sItemCustom.sNativeID == NATIVEID_NULL() )
		{
			m_pItemImage->ResetItem();

			Init( true );
		}
		else
		{
			if( sRebuildBack != sItemCustom.sNativeID )
			{
				sRebuildBack = sItemCustom.sNativeID;
				Init( true );
			}

			SITEM* pItem = GLItemMan::GetInstance().GetItem( sItemCustom.sNativeID );
			if( pItem )
			{
				m_pItemImage->SetItem( pItem->sBasicOp.sICONID, pItem->GetInventoryFile() );

				/*if( m_pHelpTextBox ) 
				{
					m_pHelpTextBox->ClearText();
					m_pHelpTextBox->AddText( ID2GAMEINTEXT( "ITEM_REBUILD_USE_ITEM" ), NS_UITEXTCOLOR::DEFAULT );
				}*/
			}
			else m_pItemImage->ResetItem();

			// Keep UI rows aligned with the four stored random-option slots.
			for( int i=0;i<SRANDOM_GEN::MAX_OPT;i++)
			{
				m_pOption[i]->ResetData();
				m_pOption[i]->SetData( sItemCustom, i );
			}

			for( int i=0;i<SRANDOM_GEN::MAX_OPT;i++)
			{
				if( m_pOption[i]->IsRandOptNull() )	
					m_pOption[i]->SetVisibleSingle( FALSE );
				else 
					m_pOption[i]->SetVisibleSingle( TRUE );
			}

			EMRANDOM_OPT emOldLock[ SRANDOM_GEN::MAX_OPT ];
			for( int i=0; i<SRANDOM_GEN::MAX_OPT; ++i ) emOldLock[i] = m_emLockOpt[i];

			nNumSelOpt = 0;
			for( int i=0; i<SRANDOM_GEN::MAX_OPT; ++i )
			{
				m_emLockOpt[i] = EMR_OPT_NULL;
				bool bLocked = false;
				for( int j=0; j<SRANDOM_GEN::MAX_OPT; ++j )
				{
					if( emOldLock[j] != EMR_OPT_NULL && m_pOption[i]->GetOpt() == emOldLock[j] )
					{
						bLocked = true;
						break;
					}
				}
				m_pOption[i]->SetFlip( bLocked );
				if( bLocked )
				{
					m_emLockOpt[i] = m_pOption[i]->GetOpt();
					++nNumSelOpt;
				}
			}

			for( int i=0; i<SRANDOM_GEN::MAX_OPT; ++i )
			{
				BOOL bShowCheck = !m_pOption[i]->IsRandOptNull();
				if( nNumSelOpt >= m_wMaxRemodel && !m_pOption[i]->IsCheck() ) bShowCheck = FALSE;
				m_pOption[i]->SetVisibleCheckBox( bShowCheck );
			}
			m_bSortOpt = false;
		}
	}

	LONGLONG i64RebuildCost = GLGaeaClient::GetInstance().GetCharacter()->GetRebuildInput();

	if( i64RebuildCost > 0 || sItemCustom.sNativeID != NATIVEID_NULL() ) 
		m_pOkButton->SetVisibleSingle( TRUE );
	else
		m_pOkButton->SetVisibleSingle( FALSE );

	if( m_pMoneyTextBox )
	{
		CString strTemp = NS_UITEXTCONTROL::MAKE_MONEY_FORMAT( i64RebuildCost, 3, "," );
		m_pMoneyTextBox->SetOneLineText( strTemp );
	}
}

VOID CItemRebuild::TranslateUIMessage( UIGUID ControlID, DWORD dwMsg )
{
	switch( ControlID )
	{
	case ITEM_REBUILD_ITEM_SLOT:
		if( CHECK_MOUSE_IN( dwMsg ) )
		{
			CItemMove* pItemMove = CInnerInterface::GetInstance().GetItemMove();
			if( !pItemMove )
			{
				GASSERT( 0 && "CItemRebuild::TranslateUIMessage, pItemMove == NULL" );
				break;
			}

			SNATIVEID sItem = pItemMove->GetItem();
			if( sItem != NATIVEID_NULL() )
			{
				const UIRECT& rcSlotPos = m_pItemImage->GetGlobalPos();
				pItemMove->SetGlobalPos( rcSlotPos );
				CInnerInterface::GetInstance().SetSnapItem();
			}

			if( dwMsg & UIMSG_LB_UP )
				GLGaeaClient::GetInstance().GetCharacter()->ReqRebuildMoveItem();

			SITEMCUSTOM sItemCustom = GLGaeaClient::GetInstance().GetCharacter()->GET_REBUILD_ITEM();
			if( sItemCustom.sNativeID != NATIVEID_NULL() )
			{
				CInnerInterface::GetInstance().SHOW_ITEM_INFO( sItemCustom, FALSE, FALSE, FALSE, USHRT_MAX, USHRT_MAX );
			}
			else
				CInnerInterface::GetInstance().SHOW_COMMON_LINEINFO( ID2GAMEINTEXT( "ITEM_REBUILD_ITEM_SLOT_TOOLTIP" ) , NS_UITEXTCOLOR::WHITE );
		}
		break;
	case ITEM_REBUILD_ITEM_SEAL_SLOT:
		if( CHECK_MOUSE_IN( dwMsg ) )
		{
			CItemMove* pItemMove = CInnerInterface::GetInstance().GetItemMove();
			if( !pItemMove ) break;

			SNATIVEID sItem = pItemMove->GetItem();
			if( sItem != NATIVEID_NULL() )
			{
				const UIRECT& rcSlotPos = m_pItemSealImage->GetGlobalPos();
				pItemMove->SetGlobalPos( rcSlotPos );
				CInnerInterface::GetInstance().SetSnapItem();
			}

			if( dwMsg & UIMSG_LB_UP )
				GLGaeaClient::GetInstance().GetCharacter()->ReqRebuildMoveItemSealed();

			SITEMCUSTOM sSeal = GLGaeaClient::GetInstance().GetCharacter()->GET_SEALED_ITEM();
			if( sSeal.sNativeID != NATIVEID_NULL() )
				CInnerInterface::GetInstance().SHOW_ITEM_INFO( sSeal, FALSE, FALSE, FALSE, USHRT_MAX, USHRT_MAX );
			else
				CInnerInterface::GetInstance().SHOW_COMMON_LINEINFO( ID2GAMEINTEXT( "ITEM_REBUILD_SEALED_CARD_SLOT_TOOLTIP" ), NS_UITEXTCOLOR::WHITE );
		}
		break;
	case ITEM_REBUILD_OK_BUTTON:
		if( CHECK_KEYFOCUSED( dwMsg ) || CHECK_MOUSEIN_LBUPLIKE( dwMsg ) )
		{
			DoModal( ID2GAMEINTEXT("ITEM_REBUILD_OKQUESTION"), MODAL_QUESTION, YESNO, MODAL_ITEMREBUILD_OKQUESTION );
			SetMessageEx( dwMsg &= ~UIMSG_KEY_FOCUSED ); 
		}
		break;
	case ITEM_REBUILD_CANCEL_BUTTON:
		{
			if( CHECK_KEYFOCUSED( dwMsg ) || CHECK_MOUSEIN_LBUPLIKE( dwMsg ) )
				CInnerInterface::GetInstance().CloseItemRebuildWindow();
		}
		break;
	case ITEM_REBUILD_ITEM_OPTION00:
	case ITEM_REBUILD_ITEM_OPTION01:
	case ITEM_REBUILD_ITEM_OPTION02:
	case ITEM_REBUILD_ITEM_OPTION03:
		{
			if( CHECK_MOUSE_IN( dwMsg ) )
			{
				int nIndex = ControlID - ITEM_REBUILD_ITEM_OPTION00;
				if( dwMsg & UIMSG_LB_UP )
				{
					if( m_pOption[ nIndex ]->IsRandOptNull() )								break;
					if( !m_pOption[ nIndex ]->IsCheck() && nNumSelOpt >= m_wMaxRemodel )	break; 

					m_pOption[ nIndex ]->IsClicked();

					if( m_pOption[ nIndex ]->IsCheck() ) 
					{
						m_emLockOpt[ nIndex ] = m_pOption[ nIndex ]->GetOpt();
						nNumSelOpt++;
					}
					else 
					{
						m_emLockOpt[ nIndex ] = EMR_OPT_NULL;
						nNumSelOpt--;
					}
				}
			}
		}
		break;
	case ET_CONTROL_BUTTON:
		if( CHECK_MOUSEIN_LBUPLIKE( dwMsg ) )
			CInnerInterface::GetInstance().CloseItemRebuildWindow();
		break;
	}

	CUIWindowEx::TranslateUIMessage( ControlID, dwMsg );
}

void CItemRebuild::Init( bool bClear )
{
	nNumSelOpt = 0;
	m_wMaxRemodel = 0;

	for( int i=0;i<SRANDOM_GEN::MAX_OPT;i++)	
	{
		if( bClear ) 
		{
			m_pOption[ i ]->SetVisibleCheckBox( FALSE );
			m_pOptionBefore[ i ]->ClearText();
			m_emLockOpt[ i ] = EMR_OPT_NULL;
		}
		m_pOption[ i ]->Init( bClear );
	}
}
