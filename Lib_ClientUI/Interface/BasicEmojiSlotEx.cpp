#include "StdAfx.h"
#include "BasicEmojiSlotEx.h"

#include "./BasicTextBox.h"
#include "GLGaeaClient.h"
#include "GameTextControl.h"
#include "ItemImage.h"
#include "UITextControl.h"
#include "RANPARAM.h"
#include "InnerInterface.h"
#include "../Lib_Engine/DxCommon/DxFontMan.h"
#include "../Lib_Engine/DxCommon/d3dfont.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

CBasicEmojiSlotEx::CBasicEmojiSlotEx ()
	: m_nGSlotIndex(-1)
	, m_nSlotIndex(-1)
{
}

CBasicEmojiSlotEx::~CBasicEmojiSlotEx ()
{
}

void  CBasicEmojiSlotEx::CreateSubControl (int nIndex)
{
	CD3DFontPar* m_pFont5 = DxFontMan::GetInstance().LoadDxFont ( _DEFAULT_FONT, 5, D3DFONT_SHADOW | D3DFONT_ASCII );

	m_nGSlotIndex = nIndex + 6;

	CreateEmojiImage ( "QUICK_EMOJI_IMAGE" );
	CreateMouseOver ( "QUICK_EMOJI_MOUSE_OVER" );	
	m_pEmojiMouseOver->SetVisibleSingle ( FALSE );

	//m_pMiniText = CreateTextBox ( "BASIC_QUICK_POTION_SLOT_AMOUNT" );
	//m_pMiniText->SetTextAlign ( TEXT_ALIGN_RIGHT );
	//const D3DXVECTOR2 vPos ( m_pMiniText->GetLocalPos ().left, m_pMiniText->GetLocalPos ().top );
	//m_pMiniText->SetLocalPos ( D3DXVECTOR2 ( vPos.x-3.0f, vPos.y ) );

	CString strShotcut;
	CString strIndex;
	CBasicTextBox* pTextBox = NULL;
	{	//	오른쪽 위 shortcut
		pTextBox = CreateTextBox ( "QUICK_EMOJI_SLOT_SHORTCUT_TEXT" );
		strShotcut += "CTRL + ";
		strIndex.Format("%d",nIndex+1);
		strShotcut += strIndex;
		//strShotcut = CInnerInterface::GetInstance().GetdwKeyToString(RANPARAM::QuickSlot[nIndex]);
		pTextBox->AddText ( strShotcut, NS_UITEXTCOLOR::WHITE );
		//pTextBox->SetFont( m_pFont5 );
		m_pTextBox = pTextBox;
		m_pTextBox->SetFont(m_pFont5);
	}

	SetSlotIndex ( m_nGSlotIndex );
}

void CBasicEmojiSlotEx::SetShotcutText( CString strTemp )
{
	CD3DFontPar* m_pFont5 = DxFontMan::GetInstance().LoadDxFont ( _DEFAULT_FONT, 5, D3DFONT_SHADOW | D3DFONT_ASCII );

	m_pTextBox->SetText( strTemp, NS_UITEXTCOLOR::WHITE );
	m_pTextBox->SetFont(m_pFont5);
}


void CBasicEmojiSlotEx::Update ( int x, int y, BYTE LB, BYTE MB, BYTE RB, int nScroll, float fElapsedTime, BOOL bFirstControl )
{
	CBasicEmojiSlot::Update ( x, y, LB, MB, RB, nScroll, fElapsedTime, bFirstControl );

	int nIndex = GetSlotIndex ();
	GASSERT ( 0 <= nIndex && nIndex < EMACTIONQUICK_SIZE && "범위를 벗어납니다." );

	SACTION_SLOT sSlot = GLGaeaClient::GetInstance().GetCharacter()->m_sACTIONQUICK[nIndex];
	BOOL bSlotEmpty = (sSlot.sNID == NATIVEID_NULL ());
	DWORD dwMsg = GetMessageEx ();
	if ( m_pEmojiMouseOver )
	{
		if ( !bSlotEmpty && CHECK_MOUSE_IN ( dwMsg ) && bFirstControl )
		{
			m_pEmojiMouseOver->SetVisibleSingle ( TRUE );
		}
		else
		{
			m_pEmojiMouseOver->SetVisibleSingle ( FALSE );
		}
	}
}

UIRECT	CBasicEmojiSlotEx::GetAbsPosEmojiImage ()
{
	return m_pItemImage->GetGlobalPos ();
}