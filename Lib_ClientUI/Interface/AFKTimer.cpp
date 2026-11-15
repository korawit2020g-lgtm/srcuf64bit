#include "StdAfx.h"
#include "./BasicTextBox.h"
#include "./GameTextControl.h"
#include "./UITextControl.h"
#include "./BasicLineBoxEx.h"
#include "./InnerInterface.h"
#include "./UITextControl.h"
#include "./AFKTimer.h"
#include "./AFKTimerDisplay.h"

#include "../../Lib_Engine/DxCommon/d3dfont.h"
#include "../../Lib_Client/G-Logic/GLGaeaClient.h"
#include "../../Lib_Client/DxGlobalStage.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif


CAFKTimer::CAFKTimer()
	: m_pTextTimer( NULL )
	, m_pBGTimer( NULL )
	, m_fUpdateTimer(0.0f)
{
}

CAFKTimer::~CAFKTimer()
{
}

void CAFKTimer::CreateSubControl ()
{
	// Create() returns before assigning the ID when the GUI keyword is absent.
	// Recover before registration so ShowGroupTop(AFK_TIMER) can find this group.
	SetWndID ( ::AFK_TIMER );
	SetAlignFlag ( UI_FLAG_CENTER_X | UI_FLAG_TOP );
	SetUseRender ( FALSE );
	if ( GetLocalPos().sizeX <= 0.0f || GetLocalPos().sizeY <= 0.0f )
	{
		const UIRECT fallback ( 0.0f, AFKTimerDisplay::Top, AFKTimerDisplay::Width, AFKTimerDisplay::Height );
		SetLocalPos ( fallback );
		SetGlobalPos ( fallback );
	}

	CD3DFontPar* pFont = DxFontMan::GetInstance().LoadDxFont ( _DEFAULT_FONT, 12, _DEFAULT_FONT_SHADOW_FLAG );

	m_pBGTimer = new CUIControl;
	m_pBGTimer->CreateSub ( this, "AFK_TIMER_BACKGROUND", UI_FLAG_XSIZE | UI_FLAG_YSIZE );
	if ( m_pBGTimer->GetLocalPos().sizeX <= 0.0f || m_pBGTimer->GetLocalPos().sizeY <= 0.0f )
	{
		m_pBGTimer->SetLocalPos ( UIRECT ( 0.0f, 0.0f, GetLocalPos().sizeX, GetLocalPos().sizeY ) );
		m_pBGTimer->SetUseRender ( TRUE );
		m_pBGTimer->SetDiffuse ( D3DCOLOR_ARGB ( 220, 15, 15, 15 ) );
	}
	m_pBGTimer->SetVisibleSingle(FALSE);
	RegisterControl ( m_pBGTimer );

	m_pTextTimer = new CBasicTextBox;
	m_pTextTimer->CreateSub ( this, "AFK_TIMER_TEXT" );
	if ( m_pTextTimer->GetLocalPos().sizeX <= 0.0f || m_pTextTimer->GetLocalPos().sizeY <= 0.0f )
	{
		m_pTextTimer->SetLocalPos ( UIRECT ( 6.0f, 0.0f, GetLocalPos().sizeX - 12.0f, GetLocalPos().sizeY ) );
	}
	m_pTextTimer->SetUseRender ( FALSE );
	m_pTextTimer->SetFont ( pFont );
	m_pTextTimer->SetTextAlign ( TEXT_ALIGN_CENTER_X | TEXT_ALIGN_CENTER_Y );
	RegisterControl ( m_pTextTimer );
	UpdatePosition();
	// Propagate child geometry even if the main anchor was already at its target.
	// Use the rectangle overload: missing GUI leaves child global sizes at zero.
	const UIRECT anchor = GetGlobalPos();
	SetGlobalPos ( anchor );
}

void CAFKTimer::SetVisibleSingle ( BOOL bVisible )
{
	CUIGroup::SetVisibleSingle ( bVisible );
	if ( bVisible )
	{
		m_fUpdateTimer = 0.5f; // Refresh on the first update after the start response.
		UpdatePosition();
	}
}
void CAFKTimer::Update ( int x, int y, BYTE LB, BYTE MB, BYTE RB, int nScroll, float fElapsedTime, BOOL bFirstControl )
{
	if ( !IsVisible () ) return ;

	CUIGroup::Update ( x, y, LB, MB, RB, nScroll, fElapsedTime, bFirstControl );

	/*afk zone - FIX by ufdev*/
	UpdatePosition();

	m_fUpdateTimer += fElapsedTime;
	if ( m_fUpdateTimer >= 0.5f )
	{
		LoadData();
		m_fUpdateTimer = 0.0f;
	}
}

void CAFKTimer::TranslateUIMessage ( UIGUID ControlID, DWORD dwMsg )
{
	switch ( ControlID )
	{
	}
}
/*afk zone - FIX by ufdev*/
void CAFKTimer::UpdatePosition()
{
	const long lResolution = CUIMan::GetResolution();
	WORD X_RES = HIWORD(lResolution);

	D3DXVECTOR2 vNewPos;
	vNewPos.x = (X_RES - GetGlobalPos().sizeX) / 2.0f;
	vNewPos.y = AFKTimerDisplay::Top;

	if ( fabs(GetGlobalPos().left - vNewPos.x) > 1.0f || 
		 fabs(GetGlobalPos().top - vNewPos.y) > 1.0f )
	{
		SetGlobalPos(vNewPos);
	}
}

void CAFKTimer::LoadData()
{
	GLCharacter* pCharacter = GLGaeaClient::GetInstance().GetCharacter();
	if ( !pCharacter ) return;

	/*afk zone - FIX by ufdev*/
	if ( !pCharacter->m_bIsAFK )
	{
		if ( m_pBGTimer )
			m_pBGTimer->SetVisibleSingle(FALSE);
		if ( m_pTextTimer )
			m_pTextTimer->SetVisibleSingle(FALSE);
		return;
	}

	if ( m_pTextTimer && m_pBGTimer )
	{
		m_pTextTimer->ClearText();
		m_pBGTimer->SetVisibleSingle(TRUE);
		m_pTextTimer->SetVisibleSingle(TRUE);

		const AFKTimerDisplay::TimeParts time ( pCharacter->m_fAFKTimer );
		CString strCombine;
		strCombine.Format ( "AFK  %02u:%02u:%02u", time.hours, time.minutes, time.seconds );
		m_pTextTimer->AddText ( strCombine, NS_UITEXTCOLOR::GOLD );
	}
}
