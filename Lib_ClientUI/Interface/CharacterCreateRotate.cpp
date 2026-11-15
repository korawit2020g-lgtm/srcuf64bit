#include "StdAfx.h"
#include "CharacterCreateRotate.h"

#include "BasicButton.h"
#include "BasicTextButton.h"
#include "BasicTextBox.h"
#include "CharacterCreatePage.h"
#include "OuterInterface.h"
#include "../Lib_Engine/DxCommon/DxFontMan.h"
#include "DxGlobalStage.h"
#include "DxLobyStage.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

CCharacterCreateRotate::CCharacterCreateRotate ()
	: m_pRotateButtonLeft( NULL )
	, m_pRotateButtonRight( NULL )
	, m_pResetViewButton( NULL )
	, m_pPreviewHint( NULL )
	, m_bPreviewControls( FALSE )
	, m_bResetViewPressed( FALSE )
{
}

CCharacterCreateRotate::~CCharacterCreateRotate ()
{
}

void CCharacterCreateRotate::CreateSubControl ()
{
	m_pRotateButtonLeft = new CBasicButton;
	m_pRotateButtonLeft->CreateSub( this, "ROTATE_CHAR_LEFT", UI_FLAG_XSIZE | UI_FLAG_YSIZE, CHARACTER_CREATE_ROTATE_LEFT );
	m_pRotateButtonLeft->CreateFlip( "ROTATE_CHAR_LEFT_F", CBasicButton::CLICK_FLIP );
	m_pRotateButtonLeft->SetAlignFlag ( UI_FLAG_LEFT );
	m_pRotateButtonLeft->SetVisibleSingle ( TRUE );
	RegisterControl( m_pRotateButtonLeft );

	m_pRotateButtonRight = new CBasicButton;
	m_pRotateButtonRight->CreateSub( this, "ROTATE_CHAR_RIGHT", UI_FLAG_XSIZE | UI_FLAG_YSIZE, CHARACTER_CREATE_ROTATE_RIGHT );
	m_pRotateButtonRight->CreateFlip( "ROTATE_CHAR_RIGHT_F", CBasicButton::CLICK_FLIP );
	m_pRotateButtonRight->SetAlignFlag ( UI_FLAG_RIGHT );
	m_pRotateButtonRight->SetVisibleSingle ( TRUE );
	RegisterControl( m_pRotateButtonRight );

	// CP874 labels keep the source ASCII and use the client's Thai font.
	m_pResetViewButton = new CBasicTextButton;
	m_pResetViewButton->CreateSub( this, "BASIC_TEXT_BUTTON22", UI_FLAG_XSIZE, CHARACTER_CREATE_RESET_VIEW );
	m_pResetViewButton->CreateBaseButton( "BASIC_TEXT_BUTTON22", CBasicTextButton::SIZE22,
		CBasicButton::CLICK_FLIP, "", _DEFAULT_FONT_SHADOW_FLAG );
	const UIRECT rcOldButton = m_pResetViewButton->GetLocalPos();
	const UIRECT rcButton( 51.0f, 38.0f, 88.0f, 22.0f );
	m_pResetViewButton->AlignSubControl( rcOldButton, rcButton );
	m_pResetViewButton->SetLocalPos( rcButton );
	// Set text only after resizing: the template's 41px text area caches wrapped lines.
	m_pResetViewButton->SetOneLineText( "\xA4\xD7\xB9\xC1\xD8\xC1\xE0\xB4\xD4\xC1" );
	m_pResetViewButton->SetVisibleSingle( FALSE );
	RegisterControl( m_pResetViewButton );

	m_pPreviewHint = new CBasicTextBox;
	m_pPreviewHint->CreateSub( this, "ROTATE_CHAR_WINDOW", UI_FLAG_DEFAULT );
	m_pPreviewHint->SetLocalPos( UIRECT( 0.0f, 0.0f, 200.0f, 36.0f ) );
	m_pPreviewHint->SetFont( DxFontMan::GetInstance().LoadDxFont( _DEFAULT_FONT, 9, _DEFAULT_FONT_SHADOW_FLAG ) );
	m_pPreviewHint->SetTextAlign( TEXT_ALIGN_CENTER_X | TEXT_ALIGN_TOP );
	m_pPreviewHint->SetText( "\xC5\xD2\xA1\xE0\xC1\xD2\xCA\xEC\xAB\xE9\xD2\xC2\xE0\xBE\xD7\xE8\xCD\xCB\xC1\xD8\xB9" );
	m_pPreviewHint->AddText( "\xE0\xC5\xD7\xE8\xCD\xB9\xC5\xE9\xCD\xE0\xC1\xD2\xCA\xEC\xE0\xBE\xD7\xE8\xCD\xAB\xD9\xC1" );
	m_pPreviewHint->SetVisibleSingle( FALSE );
	RegisterControl( m_pPreviewHint );
	SetGlobalPos( GetGlobalPos() );
}

void CCharacterCreateRotate::SetPreviewControlsVisible ( BOOL bVisible )
{
	if ( m_bPreviewControls == bVisible ) return;
	m_bPreviewControls = bVisible;
	m_bResetViewPressed = FALSE;
	m_pResetViewButton->SetVisibleSingle( bVisible );
	m_pPreviewHint->SetVisibleSingle( bVisible );

	// Keep the arrows at their existing distance above the bottom letterbox.
	const UIRECT rcOldLocal = GetLocalPos();
	const UIRECT rcOldGlobal = GetGlobalPos();
	const float fHeight = bVisible ? 62.0f : 18.0f;
	SetLocalPos( UIRECT( rcOldLocal.left, rcOldLocal.top, rcOldLocal.sizeX, fHeight ) );
	m_pRotateButtonLeft->SetLocalPos( D3DXVECTOR2( 1.0f, bVisible ? 43.0f : 1.0f ) );
	m_pRotateButtonRight->SetLocalPos( D3DXVECTOR2( 145.0f, bVisible ? 43.0f : 1.0f ) );
	SetGlobalPos( UIRECT( rcOldGlobal.left, rcOldGlobal.bottom - fHeight, rcOldLocal.sizeX, fHeight ) );
}

BOOL CCharacterCreateRotate::IsPreviewControlAt ( int x, int y )
{
	if ( !IsVisible() ) return FALSE;
	CUIControl* pControls[] = { m_pRotateButtonLeft, m_pRotateButtonRight, m_pResetViewButton, m_pPreviewHint };
	for ( int i = 0; i < 4; ++i )
	{
		CUIControl* pControl = pControls[i];
		if ( !pControl || !pControl->IsVisible() ) continue;
		const UIRECT& rc = pControl->GetGlobalPos();
		if ( x >= rc.left && x <= rc.right && y >= rc.top && y <= rc.bottom ) return TRUE;
	}
	return FALSE;
}

void CCharacterCreateRotate::Update ( int x, int y, BYTE LB, BYTE MB, BYTE RB, int nScroll, float fElapsedTime, BOOL bFirstControl )
{
	CCharacterCreatePage* pPage = COuterInterface::GetInstance().GetCharacterCreatePage();
	DxLobyStage* pPreview = DxGlobalStage::GetInstance().GetLobyStage();
	SetPreviewControlsVisible( IsVisible() && pPage && pPage->IsVisible() &&
		pPreview && pPreview->HasCreatePreview() );
	if ( !bFirstControl ) m_bResetViewPressed = FALSE;
	CUIGroup::Update( x, y, LB, MB, RB, nScroll, fElapsedTime, bFirstControl );

	// Only visible controls claim the mouse, even when the group was resized.
	DWORD dwMsg = GetMessageEx() & ~( UIMSG_MOUSEIN | UIMSG_MOUSEOUT );
	SetMessageEx( dwMsg | ( IsPreviewControlAt( x, y ) ? UIMSG_MOUSEIN : UIMSG_MOUSEOUT ) );
}

void CCharacterCreateRotate::TranslateUIMessage ( UIGUID ControlID, DWORD dwMsg )
{
	CUIGroup::TranslateUIMessage ( ControlID, dwMsg );

	switch ( ControlID )
	{
	case CHARACTER_CREATE_RESET_VIEW:
		{
			if ( dwMsg & UIMSG_LB_DOWN ) m_bResetViewPressed = CHECK_MOUSE_IN( dwMsg ) ? TRUE : FALSE;
			const BOOL bReset = CHECK_KEYFOCUSED( dwMsg ) ||
				( m_bResetViewPressed && CHECK_MOUSEIN_LBUPLIKE( dwMsg ) );
			if ( CHECK_LB_UP_LIKE( dwMsg ) ) m_bResetViewPressed = FALSE;
			if ( m_bPreviewControls && bReset )
			{
				DxLobyStage* pLobyStage = DxGlobalStage::GetInstance().GetLobyStage();
				if ( pLobyStage ) pLobyStage->ResetCreatePreviewView();
			}
		}break;

	case CHARACTER_CREATE_ROTATE_LEFT:
		{
			if ( CHECK_KEYFOCUSED ( dwMsg ) || CHECK_MOUSE_IN_LBDOWNLIKE ( dwMsg ) )
			{
				DxGlobalStage::GetInstance().GetLobyStage()->RotateChar( TRUE );
			}
		}break;

	case CHARACTER_CREATE_ROTATE_RIGHT:
		{
			if ( CHECK_KEYFOCUSED ( dwMsg ) || CHECK_MOUSE_IN_LBDOWNLIKE ( dwMsg ) )
			{
				DxGlobalStage::GetInstance().GetLobyStage()->RotateChar( FALSE );
			}
		}break;
	}
}
