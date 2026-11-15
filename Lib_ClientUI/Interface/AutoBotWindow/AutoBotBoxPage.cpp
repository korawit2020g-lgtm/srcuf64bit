/*ufdev new bot system2026*/
#include "stdafx.h"
#include "AutoBotBoxPage.h"
#include "../BasicTextButton.h"
#include "../GameTextControl.h"
#include "../Lib_Engine/DxCommon/DxFontMan.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

CAutoBotBoxPage::CAutoBotBoxPage()
{
	memset( m_pButtonQBox_, NULL, sizeof(m_pButtonQBox_) );
	memset( m_bPickType, 0, sizeof(m_bPickType) );
}

void CAutoBotBoxPage::CreateSubControl()
{
	const DWORD& dwWhite = NS_UITEXTCOLOR::WHITESMOKE;
	char szBtn[48];
	char szLabel[32];

	for ( int i = 0; i < BOT_QBOX_TYPE_MAX; ++i )
	{
		sprintf( szBtn, "AUTOBOT_BOX_BUTTON_%d", i );
		m_pButtonQBox_[i] = new CBasicTextButton;
		m_pButtonQBox_[i]->CreateSub( this, "BASIC_TEXT_BUTTON19", UI_FLAG_XSIZE, BUTTON_QBOX_0 + i );
		m_pButtonQBox_[i]->CreateBaseButton( szBtn, CBasicTextButton::SIZE19, CBasicButton::RADIO_FLIP, "", _DEFAULT_FONT_SHADOW_FLAG );
		RegisterControl( m_pButtonQBox_[i] );

		sprintf( szLabel, "Q%d", i + 1 );
		m_pButtonQBox_[i]->SetOneLineText( szLabel, dwWhite );
	}
}

void CAutoBotBoxPage::TranslateUIMessage(UIGUID ControlID, DWORD dwMsg)
{
	const DWORD& dwWhite = NS_UITEXTCOLOR::WHITESMOKE;

	for ( int i = 0; i < BOT_QBOX_TYPE_MAX; ++i )
	{
		if ( ControlID == BUTTON_QBOX_0 + i )
		{
			if ( CHECK_MOUSEIN_LBUPLIKE(dwMsg) )
			{
				m_bPickType[i] = !m_bPickType[i];
				char szLabel[32];
				sprintf( szLabel, "Q%d", i + 1 );
				if ( m_bPickType[i] )
					m_pButtonQBox_[i]->SetOneLineText( (char*)ID2GAMEWORD("AUTOSYSTEM_WINDOW_BUTTON", 7), dwWhite );
				else
					m_pButtonQBox_[i]->SetOneLineText( szLabel, dwWhite );
			}
			break;
		}
	}

	CUIWindowEx::TranslateUIMessage( ControlID, dwMsg );
}

BOOL CAutoBotBoxPage::IsPickType(int nType) const
{
	if ( nType < 0 || nType >= BOT_QBOX_TYPE_MAX )	return FALSE;
	return m_bPickType[nType];
}

void CAutoBotBoxPage::SetPickType(int nType, BOOL bEnable)
{
	if ( nType < 0 || nType >= BOT_QBOX_TYPE_MAX )	return;
	m_bPickType[nType] = bEnable;
}
