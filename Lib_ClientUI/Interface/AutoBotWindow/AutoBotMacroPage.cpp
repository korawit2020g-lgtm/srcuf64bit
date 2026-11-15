/*ufdev new bot system2026*/
#include "stdafx.h"
#include "AutoBotMacroPage.h"
#include "../BasicTextButton.h"
#include "../BasicTextBoxEx.h"
#include "../UIEditBoxMan.h"
#include "../Lib_Engine/DxCommon/DxFontMan.h"
#include "../Lib_Engine/Common/DxInputString.h"
#include "../Lib_Client/G-Logic/GLGaeaClient.h"
#include "../Lib_Client/G-Logic/GLCharacter.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

CAutoBotMacroPage::CAutoBotMacroPage()
	: m_pButtonRecord(NULL)
	, m_pButtonClear(NULL)
	, m_pListText(NULL)
	, m_pEditBoxMan(NULL)
	, m_nPointCount(0)
{
	for ( int i = 0; i < BOT_MACRO_POINT_MAX; ++i )
		m_Points[i].RESET();
}

void CAutoBotMacroPage::CreateSubControl()
{
	CD3DFontPar* pFont9 = DxFontMan::GetInstance().LoadDxFont(_DEFAULT_FONT, 9, _DEFAULT_FONT_SHADOW_FLAG);
	const DWORD& dwWhite = NS_UITEXTCOLOR::WHITESMOKE;

	m_pButtonRecord = new CBasicTextButton;
	m_pButtonRecord->CreateSub( this, "BASIC_TEXT_BUTTON24", UI_FLAG_XSIZE, BUTTON_RECORD );
	m_pButtonRecord->CreateBaseButton( "AUTOBOT_MACRO_BUTTON_RECORD", CBasicTextButton::SIZE24, CBasicButton::CLICK_FLIP, "Record", _DEFAULT_FONT_SHADOW_FLAG );
	RegisterControl( m_pButtonRecord );

	m_pButtonClear = new CBasicTextButton;
	m_pButtonClear->CreateSub( this, "BASIC_TEXT_BUTTON24", UI_FLAG_XSIZE, BUTTON_CLEAR );
	m_pButtonClear->CreateBaseButton( "AUTOBOT_MACRO_BUTTON_CLEAR", CBasicTextButton::SIZE24, CBasicButton::CLICK_FLIP, "Clear", _DEFAULT_FONT_SHADOW_FLAG );
	RegisterControl( m_pButtonClear );

	m_pListText = new CBasicTextBox;
	m_pListText->CreateSub( this, "AUTOBOT_MACRO_LIST_TEXT" );
	m_pListText->SetFont( pFont9 );
	m_pListText->SetTextAlign( TEXT_ALIGN_LEFT | TEXT_ALIGN_TOP );
	RegisterControl( m_pListText );

	m_pEditBoxMan = new CUIEditBoxMan;
	m_pEditBoxMan->CreateSub( this, "AUTOBOT_MACRO_EDITMAN", UI_FLAG_DEFAULT, AUTOBOT_MACRO_EDITMAN );
	m_pEditBoxMan->CreateEditBox( AUTOBOT_MACRO_EDIT_WAIT, "AUTOBOT_MACRO_EDIT_WAIT", "AUTOBOT_MACRO_CARRAT", TRUE, UINT_MAX, pFont9, 3 );
	RegisterControl( m_pEditBoxMan );

	m_pEditBoxMan->SetEditString( AUTOBOT_MACRO_EDIT_WAIT, "3" );
	RefreshList();
}

void CAutoBotMacroPage::TranslateUIMessage(UIGUID ControlID, DWORD dwMsg)
{
	if ( ControlID == BUTTON_RECORD )
	{
		if ( CHECK_MOUSEIN_LBUPLIKE(dwMsg) )
		{
			if ( m_nPointCount >= BOT_MACRO_POINT_MAX )
				return;

			GLCharacter* pChar = GLGaeaClient::GetInstance().GetCharacter();
			if ( !pChar )	return;

			m_Points[m_nPointCount].m_bValid = TRUE;
			m_Points[m_nPointCount].m_vPos = pChar->GetPosition();
			m_Points[m_nPointCount].m_fWaitSec = GetWaitSeconds();
			++m_nPointCount;
			RefreshList();
		}
	}
	else if ( ControlID == BUTTON_CLEAR )
	{
		if ( CHECK_MOUSEIN_LBUPLIKE(dwMsg) )
		{
			ClearPoints();
		}
	}

	CUIWindowEx::TranslateUIMessage( ControlID, dwMsg );
}

int CAutoBotMacroPage::GetPointCount() const
{
	return m_nPointCount;
}

BOOL CAutoBotMacroPage::GetPoint(int nIndex, D3DXVECTOR3& vPos, float& fWaitSec) const
{
	if ( nIndex < 0 || nIndex >= m_nPointCount )	return FALSE;
	if ( !m_Points[nIndex].m_bValid )				return FALSE;

	vPos = m_Points[nIndex].m_vPos;
	fWaitSec = m_Points[nIndex].m_fWaitSec;
	return TRUE;
}

void CAutoBotMacroPage::ClearPoints()
{
	m_nPointCount = 0;
	for ( int i = 0; i < BOT_MACRO_POINT_MAX; ++i )
		m_Points[i].RESET();
	RefreshList();
}

void CAutoBotMacroPage::RefreshList()
{
	if ( !m_pListText )	return;

	m_pListText->ClearText();
	const DWORD& dwWhite = NS_UITEXTCOLOR::WHITESMOKE;

	for ( int i = 0; i < m_nPointCount; ++i )
	{
		CString strLine;
		strLine.Format( "%d: %.0f,%.0f,%.0f (%ds)", i + 1,
			m_Points[i].m_vPos.x, m_Points[i].m_vPos.y, m_Points[i].m_vPos.z,
			(int)m_Points[i].m_fWaitSec );
		m_pListText->AddText( strLine, dwWhite );
	}
}

float CAutoBotMacroPage::GetWaitSeconds() const
{
	if ( !m_pEditBoxMan )	return 3.0f;

	CString strWait = m_pEditBoxMan->GetEditString( AUTOBOT_MACRO_EDIT_WAIT );
	float fWait = (float)atof( strWait.GetString() );
	if ( fWait < 1.0f )		fWait = 1.0f;
	if ( fWait > 300.0f )	fWait = 300.0f;
	return fWait;
}
