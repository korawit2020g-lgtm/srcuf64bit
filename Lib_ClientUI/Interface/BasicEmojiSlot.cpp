#include "StdAfx.h"
#include "BasicEmojiSlot.h"

#include "../Lib_Engine/DxCommon/DxFontMan.h"
#include "./BasicTextBox.h"
#include "GLGaeaClient.h"
#include "ItemImage.h"
#include "GLItemMan.h"
#include "d3dfont.h"
#include "UITextControl.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

//const D3DCOLOR CBasicQuickPotionSlot::dwDEFAULT_TRANSPARENCY = D3DCOLOR_ARGB ( 160, 255, 255, 255 );;
//const D3DCOLOR CBasicQuickPotionSlot::dwFULL_TRANSPARENCY = D3DCOLOR_ARGB ( 255, 255, 255, 255 );;

CBasicEmojiSlot::CBasicEmojiSlot () :
	m_pEmojiMouseOver ( NULL ),
	m_pMiniText ( NULL ),
	m_pd3dDevice ( NULL ),
	m_nIndex ( 0 ),
	m_pItemImage ( NULL )
{
}

CBasicEmojiSlot::~CBasicEmojiSlot ()
{
}

void  CBasicEmojiSlot::CreateSubControl ()
{
	CreateEmojiImage ( "BASIC_QUICK_EMOJI_IMAGE" );	
	CreateMouseOver ( "BASIC_QUICK_EMOJI_SLOT_MOUSE_OVER" );
	m_pMiniText = CreateTextBox ( "BASIC_QUICK_EMOJI_SLOT_AMOUNT_SINGLE" );	
	m_pMiniText->SetTextAlign ( TEXT_ALIGN_RIGHT );
	SetSlotIndex ( 0 );
}

void CBasicEmojiSlot::CreateEmojiImage ( char* szImage )
{
	CItemImage* pItemImage = new CItemImage;
	pItemImage->CreateSub ( this, szImage );
	pItemImage->CreateSubControl ();
	pItemImage->SetUseRender ( TRUE );
	pItemImage->SetVisibleSingle ( FALSE );
	RegisterControl ( pItemImage );
    m_pItemImage = pItemImage;
}

HRESULT CBasicEmojiSlot::InitDeviceObjects ( LPDIRECT3DDEVICEQ pd3dDevice )
{
	HRESULT hr = S_OK;
	hr = CUIGroup::InitDeviceObjects ( pd3dDevice );
	if ( FAILED ( hr ) ) return hr;

	m_pd3dDevice = pd3dDevice;

	return S_OK;
}

void CBasicEmojiSlot::CreateMouseOver ( char* szMouseOver )
{
	CUIControl* pEmojiMouseOver = new CUIControl;
	pEmojiMouseOver->CreateSub ( this, szMouseOver, UI_FLAG_DEFAULT, EMOJI_MOUSE_OVER );
	pEmojiMouseOver->SetVisibleSingle ( TRUE );
    RegisterControl ( pEmojiMouseOver );
	m_pEmojiMouseOver = pEmojiMouseOver;
}

CBasicTextBox* CBasicEmojiSlot::CreateTextBox ( char* szTextBox )
{
	CD3DFontPar* pFont8 = DxFontMan::GetInstance().LoadDxFont ( _DEFAULT_FONT, 5, D3DFONT_SHADOW | D3DFONT_ASCII );

	CBasicTextBox* pTextBox = new CBasicTextBox;
	pTextBox->CreateSub ( this, szTextBox );
    pTextBox->SetFont ( pFont8 );	
	RegisterControl ( pTextBox );
	return pTextBox;
}

void CBasicEmojiSlot::SetItem ( SNATIVEID sICONINDEX, const char* szTexture )
{
	if ( m_pItemImage )
	{
		m_pItemImage->SetItem ( sICONINDEX, szTexture, m_sNativeID );
		m_pItemImage->SetVisibleSingle ( TRUE );

	}
}

void CBasicEmojiSlot::ResetItem ()
{
	if ( m_pItemImage )
	{
		m_pItemImage->SetVisibleSingle ( FALSE );
		m_pItemImage->ResetItem ();

		if ( m_pMiniText ) m_pMiniText->ClearText ();
	}
}

void CBasicEmojiSlot::Update ( int x, int y, BYTE LB, BYTE MB, BYTE RB, int nScroll, float fElapsedTime, BOOL bFirstControl )
{
	CUIGroup::Update ( x, y, LB, MB, RB, nScroll, fElapsedTime, bFirstControl );
	
	const int nIndex = GetSlotIndex ();
	SACTION_SLOT sSlot = GLGaeaClient::GetInstance().GetCharacter()->m_sACTIONQUICK[nIndex];
	if ( sSlot.sNID != NATIVEID_NULL () )
	{
		SITEM* pItem = GLItemMan::GetInstance().GetItem ( sSlot.sNID );
		if ( !pItem )
		{
			GASSERT ( 0 && "등록되지 않은 ID입니다." );
			return ;
		}

		if ( GetItemID () != sSlot.sNID ) ResetItem ();

		SetItemNativeID ( sSlot.sNID );

		SetItem ( pItem->sBasicOp.sICONID, pItem->GetInventoryFile() );
	}
	else
	{
		ResetItem ();
	}
}