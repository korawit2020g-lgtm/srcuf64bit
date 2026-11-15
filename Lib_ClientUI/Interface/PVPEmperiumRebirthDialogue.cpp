#include "StdAfx.h"
#include "./PVPEmperiumRebirthDialogue.h"
#include "./BasicLineBox.h"
#include "./BasicTextBox.h"
#include "./BasicProgressBar.h"
#include "./InnerInterface.h"

#include "./GameTextControl.h"
#include "./UITextControl.h"
#include "./BasicLineBox.h"

#include "../../Lib_Client/G-Logic/GLPVPEmperiumData.h"
#include "../../Lib_Client/G-Logic/GLPVPEmperiumClient.h"
#include "../../Lib_Engine/DxCommon/d3dfont.h"

#include <time.h>

#ifdef _DEBUG
#define new DEBUG_NEW
#endif


CPVPEmperiumRebirthDialogue::CPVPEmperiumRebirthDialogue ()
: m_pTextDesc(NULL)
, m_pTimer(NULL)
{
	timeStart = CTime::GetCurrentTime().GetTime();
}

CPVPEmperiumRebirthDialogue::~CPVPEmperiumRebirthDialogue ()
{
}

void CPVPEmperiumRebirthDialogue::CreateSubControl ()
{
	CD3DFontPar* pFont = DxFontMan::GetInstance().LoadDxFont ( _DEFAULT_FONT, 12, _DEFAULT_FONT_SHADOW_FLAG );

	CUIControl* pControl = new CUIControl;
	pControl->CreateSub ( this, "EMPERIUM_FORCE_REBIRTH_WATCH_ICON" );
	RegisterControl ( pControl );

	m_pTimer = new CBasicProgressBar;
	m_pTimer->CreateSub ( this, "EMPERIUM_FORCE_REBIRTH_BLANK_LINE" );
	m_pTimer->CreateOverImage ( "EMPERIUM_FORCE_REBIRTH_GAUGE_LINE" );
	RegisterControl ( m_pTimer );

	m_pTextDesc = new CBasicTextBox;
	m_pTextDesc->CreateSub ( this, "EMPERIUM_FORCE_REBIRTH_TEXT" );
	m_pTextDesc->SetFont ( pFont );
	m_pTextDesc->SetTextAlign ( TEXT_ALIGN_CENTER_X | TEXT_ALIGN_CENTER_Y  );
	RegisterControl ( m_pTextDesc );
}

void CPVPEmperiumRebirthDialogue::Update ( int x, int y, BYTE LB, BYTE MB, BYTE RB, int nScroll, float fElapsedTime, BOOL bFirstControl )
{
	if ( !IsVisible () ) return ;

	CUIWindow::Update ( x, y, LB, MB, RB, nScroll, fElapsedTime, bFirstControl );

	float fseconds = (float)difftime( CTime::GetCurrentTime().GetTime(), timeStart );

	if ( fseconds >= EMPERIUM_REVIVE_TIME )
	{
		GLPVPEmperiumClient::GetInstance().DoRevive();
		timeStart = CTime::GetCurrentTime().GetTime();
	}

	float fremain = EMPERIUM_REVIVE_TIME - fseconds;
	float fpercentage = fremain / EMPERIUM_REVIVE_TIME;

	if ( m_pTimer )
		m_pTimer->SetPercent( fpercentage );

	if ( m_pTextDesc )
	{
		CString strtime = CInnerInterface::GetInstance().MakeString ( ID2GAMEINTEXT("EMPERIUM_REBIRTH_TIMER"), (int)fremain );

		m_pTextDesc->ClearText();
		m_pTextDesc->AddText( strtime, NS_UITEXTCOLOR::WHITE );
	}
}
