/*ufdev new bot system2026*/
#include "stdafx.h"
#include "AutoBotSkillPage.h"
#include "../BasicLineBox.h"
#include "../BasicTextButton.h"
#include "../BasicTextBoxEx.h"
#include "../BasicProgressBar.h"
#include "../GameTextControl.h"
#include "../Lib_Engine/DxCommon/DxFontMan.h"
#include "../Lib_Client/G-Logic/GLBotSystem/GLBotSystem.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

const int CAutoBotSkillPage::nCONTROLRANGE = BOT_RANGE_MAX;

CAutoBotSkillPage::CAutoBotSkillPage()
	: m_pRangeBar(NULL)
	, m_pRangeBarDummy(NULL)
	, m_pRangeText(NULL)
	, m_nRange(BOT_RANGE_DEFAULT)
{
	memset( m_pButtonF_, NULL, sizeof(m_pButtonF_) );
	memset( m_bUseSlot, 0, sizeof(m_bUseSlot) );
	m_bUseSlot[0] = TRUE;
}

void CAutoBotSkillPage::CreateSubControl()
{
	CD3DFontPar* pFont9 = DxFontMan::GetInstance().LoadDxFont(_DEFAULT_FONT, 9, _DEFAULT_FONT_SHADOW_FLAG);
	const DWORD& dwWhite = NS_UITEXTCOLOR::WHITESMOKE;

	char szBtn[32];
	for ( int i = 0; i < BOT_SKILL_SLOT_MAX; ++i )
	{
		sprintf( szBtn, "AUTOBOT_SKILL_BUTTON_F%d", i + 1 );
		m_pButtonF_[i] = new CBasicTextButton;
		m_pButtonF_[i]->CreateSub( this, "BASIC_TEXT_BUTTON23", UI_FLAG_XSIZE, BUTTON_F1 + i );
		m_pButtonF_[i]->CreateBaseButton( szBtn, CBasicTextButton::SIZE23, CBasicButton::RADIO_FLIP, "", _DEFAULT_FONT_SHADOW_FLAG );
		RegisterControl( m_pButtonF_[i] );

		sprintf( szBtn, "F%d", i + 1 );
		m_pButtonF_[i]->SetOneLineText( szBtn, dwWhite );
	}

	m_pRangeBar = new CBasicProgressBar;
	m_pRangeBar->CreateSub( this, "AUTOBOT_SKILL_RANGEBAR" );
	m_pRangeBar->CreateOverImage( "AUTOBOT_SKILL_RANGEBAR_OVERIMAGE" );
	RegisterControl( m_pRangeBar );

	m_pRangeBarDummy = new CUIControl;
	m_pRangeBarDummy->CreateSub( this, "AUTOBOT_SKILL_RANGEBAR_DUMMY", UI_FLAG_DEFAULT, AUTOBOT_SKILL_RANGEBAR );
	RegisterControl( m_pRangeBarDummy );

	m_pRangeText = new CBasicTextBox;
	m_pRangeText->CreateSub( this, "AUTOBOT_SKILL_RANGE_TEXT" );
	m_pRangeText->SetFont( pFont9 );
	m_pRangeText->SetTextAlign( TEXT_ALIGN_CENTER_X | TEXT_ALIGN_CENTER_Y );
	RegisterControl( m_pRangeText );

	float fPercent = (float)BOT_RANGE_DEFAULT / (float)nCONTROLRANGE;
	m_pRangeBar->SetPercent( fPercent );
	m_nRange = BOT_RANGE_DEFAULT;

	CString strRange;
	strRange.Format( "%d", m_nRange );
	m_pRangeText->SetOneLineText( strRange, dwWhite );
}

void CAutoBotSkillPage::TranslateUIMessage(UIGUID ControlID, DWORD dwMsg)
{
	const DWORD& dwWhite = NS_UITEXTCOLOR::WHITESMOKE;

	for ( int i = 0; i < BOT_SKILL_SLOT_MAX; ++i )
	{
		if ( ControlID == BUTTON_F1 + i )
		{
			if ( CHECK_MOUSEIN_LBUPLIKE(dwMsg) )
			{
				m_bUseSlot[i] = !m_bUseSlot[i];
				if ( m_bUseSlot[i] )
					m_pButtonF_[i]->SetOneLineText( (char*)ID2GAMEWORD("AUTOSYSTEM_WINDOW_BUTTON", 7), dwWhite );
				else
				{
					char szBtn[8];
					sprintf( szBtn, "F%d", i + 1 );
					m_pButtonF_[i]->SetOneLineText( szBtn, dwWhite );
				}
			}
			break;
		}
	}

	if ( ControlID == AUTOBOT_SKILL_RANGEBAR )
	{
		if ( CHECK_MOUSE_IN(dwMsg) )
		{
			if ( CHECK_LB_DOWN_LIKE(dwMsg) )		m_pRangeBar->SetExclusiveControl();
			else if ( CHECK_LB_UP_LIKE(dwMsg) )	m_pRangeBar->ResetExclusiveControl();
		}
		else if ( CHECK_LB_UP_LIKE(dwMsg) )
		{
			m_pRangeBar->ResetExclusiveControl();
		}

		m_nRange = int( nCONTROLRANGE * m_pRangeBar->GetPercent() );
		if ( m_nRange < BOT_RANGE_MIN )	m_nRange = BOT_RANGE_MIN;
		if ( m_nRange > BOT_RANGE_MAX )	m_nRange = BOT_RANGE_MAX;

		CString strRange;
		strRange.Format( "%d", m_nRange );
		m_pRangeText->SetOneLineText( strRange, dwWhite );
	}

	CUIWindowEx::TranslateUIMessage( ControlID, dwMsg );
}

void CAutoBotSkillPage::Update(int x, int y, BYTE LB, BYTE MB, BYTE RB, int nScroll, float fElapsedTime, BOOL bFirstControl)
{
	CUIWindowEx::Update( x, y, LB, MB, RB, nScroll, fElapsedTime, bFirstControl );

	if ( m_pRangeBar && m_pRangeBar->IsExclusiveSelfControl() )
	{
		const float fPercent = m_pRangeBar->GetPercent();
		m_nRange = int( nCONTROLRANGE * fPercent );
		if ( m_nRange < BOT_RANGE_MIN )	m_nRange = BOT_RANGE_MIN;
		if ( m_nRange > BOT_RANGE_MAX )	m_nRange = BOT_RANGE_MAX;

		CString strRange;
		strRange.Format( "%d", m_nRange );
		m_pRangeText->SetOneLineText( strRange, NS_UITEXTCOLOR::WHITESMOKE );
	}
}

BOOL CAutoBotSkillPage::IsSlotEnabled(int nSlot) const
{
	if ( nSlot < 0 || nSlot >= BOT_SKILL_SLOT_MAX )	return FALSE;
	return m_bUseSlot[nSlot];
}

int CAutoBotSkillPage::GetRange() const
{
	return m_nRange;
}

void CAutoBotSkillPage::SetSlotEnabled(int nSlot, BOOL bEnable)
{
	if ( nSlot < 0 || nSlot >= BOT_SKILL_SLOT_MAX )	return;
	m_bUseSlot[nSlot] = bEnable;
}

void CAutoBotSkillPage::SetRange(int nRange)
{
	m_nRange = nRange;
	if ( m_pRangeBar )
		m_pRangeBar->SetPercent( (float)nRange / (float)nCONTROLRANGE );
}
