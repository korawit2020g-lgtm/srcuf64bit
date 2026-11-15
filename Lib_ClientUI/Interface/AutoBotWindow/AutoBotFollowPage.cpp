/*ufdev new bot system2026*/
#include "stdafx.h"
#include "AutoBotFollowPage.h"
#include "../BasicTextBoxEx.h"
#include "../BasicProgressBar.h"
#include "../Lib_Engine/DxCommon/DxFontMan.h"
#include "../Lib_Client/G-Logic/GLPartyClient.h"
#include "../Lib_Client/G-Logic/GLogicData.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

const int CAutoBotFollowPage::nCONTROLRANGE = MAX_VIEWRANGE;

CAutoBotFollowPage::CAutoBotFollowPage()
	: m_pRangeBar(NULL)
	, m_pRangeBarDummy(NULL)
	, m_pRangeText(NULL)
	, m_pInfoText(NULL)
	, m_nRange(BOT_FOLLOW_RANGE_DEFAULT)
{
}

void CAutoBotFollowPage::CreateSubControl()
{
	CD3DFontPar* pFont9 = DxFontMan::GetInstance().LoadDxFont(_DEFAULT_FONT, 9, _DEFAULT_FONT_SHADOW_FLAG);
	const DWORD& dwWhite = NS_UITEXTCOLOR::WHITESMOKE;

	m_pRangeBar = new CBasicProgressBar;
	m_pRangeBar->CreateSub( this, "AUTOBOT_FOLLOW_RANGEBAR" );
	m_pRangeBar->CreateOverImage( "AUTOBOT_FOLLOW_RANGEBAR_OVERIMAGE" );
	RegisterControl( m_pRangeBar );

	m_pRangeBarDummy = new CUIControl;
	m_pRangeBarDummy->CreateSub( this, "AUTOBOT_FOLLOW_RANGEBAR_DUMMY", UI_FLAG_DEFAULT, AUTOBOT_FOLLOW_RANGEBAR );
	RegisterControl( m_pRangeBarDummy );

	m_pRangeText = new CBasicTextBox;
	m_pRangeText->CreateSub( this, "AUTOBOT_FOLLOW_RANGE_TEXT" );
	m_pRangeText->SetFont( pFont9 );
	m_pRangeText->SetTextAlign( TEXT_ALIGN_CENTER_X | TEXT_ALIGN_CENTER_Y );
	RegisterControl( m_pRangeText );

	m_pInfoText = new CBasicTextBox;
	m_pInfoText->CreateSub( this, "AUTOBOT_FOLLOW_INFO_TEXT" );
	m_pInfoText->SetFont( pFont9 );
	m_pInfoText->SetTextAlign( TEXT_ALIGN_LEFT | TEXT_ALIGN_CENTER_Y );
	RegisterControl( m_pInfoText );

	float fPercent = (float)BOT_FOLLOW_RANGE_DEFAULT / (float)nCONTROLRANGE;
	m_pRangeBar->SetPercent( fPercent );

	CString strRange;
	strRange.Format( "%d", m_nRange );
	m_pRangeText->SetOneLineText( strRange, dwWhite );
	m_pInfoText->SetOneLineText( "Party Leader Follow", dwWhite );
}

void CAutoBotFollowPage::TranslateUIMessage(UIGUID ControlID, DWORD dwMsg)
{
	const DWORD& dwWhite = NS_UITEXTCOLOR::WHITESMOKE;

	if ( ControlID == AUTOBOT_FOLLOW_RANGEBAR )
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
		if ( m_nRange < 10 )	m_nRange = 10;

		CString strRange;
		strRange.Format( "%d", m_nRange );
		m_pRangeText->SetOneLineText( strRange, dwWhite );
	}

	CUIWindowEx::TranslateUIMessage( ControlID, dwMsg );
}

void CAutoBotFollowPage::Update(int x, int y, BYTE LB, BYTE MB, BYTE RB, int nScroll, float fElapsedTime, BOOL bFirstControl)
{
	CUIWindowEx::Update( x, y, LB, MB, RB, nScroll, fElapsedTime, bFirstControl );

	GLPARTY_CLIENT* pMaster = GLPartyClient::GetInstance().GetMaster();
	if ( m_pInfoText )
	{
		if ( pMaster )
			m_pInfoText->SetOneLineText( "Leader: OK", NS_UITEXTCOLOR::PALEGREEN );
		else
			m_pInfoText->SetOneLineText( "Leader: None", NS_UITEXTCOLOR::DISABLE );
	}

	if ( m_pRangeBar && m_pRangeBar->IsExclusiveSelfControl() )
	{
		m_nRange = int( nCONTROLRANGE * m_pRangeBar->GetPercent() );
		if ( m_nRange < 10 )	m_nRange = 10;

		CString strRange;
		strRange.Format( "%d", m_nRange );
		m_pRangeText->SetOneLineText( strRange, NS_UITEXTCOLOR::WHITESMOKE );
	}
}

int CAutoBotFollowPage::GetFollowRange() const
{
	return m_nRange;
}
