#include "StdAfx.h"
#include "InstanceDungeonTimer.h"

#include "BasicTextBox.h"
#include "DxFontMan.h"
#include "UITextControl.h"
#include "GameTextControl.h"
#include "GLGaeaClient.h"
#include "GLCharacter.h"
#include "InnerInterface.h"
#include "GLMonsterHuntClient.h"
#include "../../FeatureWork/AbyssInvasion/GLAbyssInvasionClient.h"
#include "RANPARAM.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

namespace
{
    const float TIMER_REFRESH_SECONDS = 0.20f;
    const D3DCOLOR TIMER_TITLE_COLOR = D3DCOLOR_XRGB( 239, 205, 131 );
    const D3DCOLOR TIMER_STATUS_COLOR = D3DCOLOR_XRGB( 201, 216, 226 );
    const D3DCOLOR TIMER_TIME_COLOR = D3DCOLOR_XRGB( 126, 218, 232 );

    const char* DungeonTimerText(const char* key,const char* fallback)
    {
        const char* text=CGameTextMan::GetInstance().FindGameInText(key,fallback);
        return (text && text[0])?text:fallback;
    }
}

CInstanceDungeonTimer::CInstanceDungeonTimer()
	: m_pBackground(NULL)
	, m_pTitle(NULL)
	, m_pWave(NULL)
	, m_pTime(NULL)
	, m_emType(INSTANCE_TIMER_NONE)
	, m_dwLastRemain(UINT_MAX)
	, m_wLastWave((WORD)0xFFFF)
	, m_wLastWaveCount((WORD)0xFFFF)
	, m_fRefresh(0.0f)
	, m_bTimerVisible(FALSE)
{
    for (int i=0;i<5;++i) m_pFrame[i]=NULL;
}

CInstanceDungeonTimer::~CInstanceDungeonTimer()
{
}

void CInstanceDungeonTimer::CreateSubControl()
{
    CUIControl::SetUseRender(FALSE);
	CD3DFontPar* pFont = DxFontMan::GetInstance().LoadDxFont(
		_DEFAULT_FONT, 11, _DEFAULT_FONT_SHADOW_FLAG );

	m_pBackground = new CUIControl;
	m_pBackground->CreateSub( this, "INSTANCE_DUNGEON_TIMER_BG" );
    UIRECT frame=m_pBackground->GetLocalPos();
    if (frame.sizeY<56) frame=UIRECT(frame.left,frame.top,frame.sizeX,56);
    m_pBackground->SetLocalPos(frame);
    m_pBackground->SetTextureName("");
    m_pBackground->SetUseRender(TRUE);
    m_pBackground->SetDiffuse(D3DCOLOR_ARGB(238,17,23,31));
	RegisterControl( m_pBackground );

    const UIRECT lines[5]={
        UIRECT(frame.left,frame.top,frame.sizeX,2),
        UIRECT(frame.left,frame.bottom-1,frame.sizeX,1),
        UIRECT(frame.left,frame.top+2,1,frame.sizeY-3),
        UIRECT(frame.right-1,frame.top+2,1,frame.sizeY-3),
        UIRECT(frame.left+10,frame.top+26,frame.sizeX-20,1)};
    for (int i=0;i<5;++i)
    {
        m_pFrame[i]=new CUIControl;
        m_pFrame[i]->CreateSub(this,"INSTANCE_DUNGEON_TIMER_BG");
        m_pFrame[i]->SetTextureName("");
        m_pFrame[i]->SetUseRender(TRUE);
        m_pFrame[i]->SetLocalPos(lines[i]);
        m_pFrame[i]->SetDiffuse(i==0 ? D3DCOLOR_ARGB(255,194,156,83) : D3DCOLOR_ARGB(230,65,85,103));
        RegisterControl(m_pFrame[i]);
    }

	m_pTitle = new CBasicTextBox;
	m_pTitle->CreateSub( this, "INSTANCE_DUNGEON_TIMER_TITLE" );
	m_pTitle->SetFont( pFont );
    m_pTitle->SetUseRender(FALSE);
    m_pTitle->SetLocalPos(UIRECT(frame.left+10,frame.top+5,frame.sizeX-20,18));
	m_pTitle->SetTextAlign( TEXT_ALIGN_CENTER_X | TEXT_ALIGN_CENTER_Y );
	RegisterControl( m_pTitle );

	m_pWave = new CBasicTextBox;
	m_pWave->CreateSub( this, "INSTANCE_DUNGEON_TIMER_WAVE" );
	m_pWave->SetFont( pFont );
    m_pWave->SetUseRender(FALSE);
    m_pWave->SetLocalPos(UIRECT(frame.left+10,frame.top+29,frame.sizeX/2-14,18));
	m_pWave->SetTextAlign( TEXT_ALIGN_CENTER_X | TEXT_ALIGN_CENTER_Y );
	RegisterControl( m_pWave );

	m_pTime = new CBasicTextBox;
	m_pTime->CreateSub( this, "INSTANCE_DUNGEON_TIMER_TIME" );
	m_pTime->SetFont( pFont );
    m_pTime->SetUseRender(FALSE);
    m_pTime->SetLocalPos(UIRECT(frame.left+frame.sizeX/2,frame.top+29,frame.sizeX/2-10,18));
	m_pTime->SetTextAlign( TEXT_ALIGN_CENTER_X | TEXT_ALIGN_CENTER_Y );
	RegisterControl( m_pTime );

	SetTimerVisible( FALSE );
}

void CInstanceDungeonTimer::SetTimerVisible( BOOL bVisible )
{
	if ( m_pBackground ) m_pBackground->SetVisibleSingle( bVisible );
    for (int i=0;i<5;++i) if (m_pFrame[i]) m_pFrame[i]->SetVisibleSingle(bVisible);
	if ( m_pTitle ) m_pTitle->SetVisibleSingle( bVisible );
	if ( m_pWave ) m_pWave->SetVisibleSingle( bVisible );
	if ( m_pTime ) m_pTime->SetVisibleSingle( bVisible );
	m_bTimerVisible = bVisible;
}

void CInstanceDungeonTimer::RefreshTimer()
{
	if ( !RANPARAM::bFeatureDungeon )
	{
		m_emType = INSTANCE_TIMER_NONE;
		SetTimerVisible( FALSE );
		return;
	}
	GLCharacter* pChar = GLGaeaClient::GetInstance().GetCharacter();
	if ( !pChar )
	{
		m_emType = INSTANCE_TIMER_NONE;
		SetTimerVisible( FALSE );
		return;
	}

	DWORD dwRemain = 0;
	WORD wWave = 0;
	WORD wWaveCount = 0;
	INSTANCE_TIMER_TYPE emType = INSTANCE_TIMER_NONE;

	GLAbyssInvasionClient& abyss = GLAbyssInvasionClient::GetInstance();
	GLMonsterHuntClient& hunt = GLMonsterHuntClient::GetInstance();

	if ( RANPARAM::bFeatureAbyssInvasion && abyss.m_bInRoom && abyss.m_bRoomActive && abyss.m_dwRemain > 0 )
	{
		emType = INSTANCE_TIMER_ABYSS_INVASION;
		dwRemain = abyss.m_dwRemain;
		wWave = abyss.m_wWave;
		wWaveCount = abyss.m_wWaveCount;
	}
	else if ( RANPARAM::bFeatureMonsterHunt && hunt.IsBattle() &&
		hunt.m_bRegistered && hunt.m_fRemain > 0.0f )
	{
		emType = INSTANCE_TIMER_MONSTER_HUNT;
		dwRemain = (DWORD)(hunt.m_fRemain + 0.999f);
	}

	if ( emType == INSTANCE_TIMER_NONE )
	{
		m_emType = INSTANCE_TIMER_NONE;
		m_dwLastRemain = UINT_MAX;
		SetTimerVisible( FALSE );
		return;
	}

	if ( !m_bTimerVisible ) SetTimerVisible( TRUE );
	if ( emType == m_emType && dwRemain == m_dwLastRemain &&
		wWave == m_wLastWave && wWaveCount == m_wLastWaveCount ) return;

	m_emType = emType;
	m_dwLastRemain = dwRemain;
	m_wLastWave = wWave;
	m_wLastWaveCount = wWaveCount;

	m_pTitle->ClearText();
	m_pWave->ClearText();
	m_pTime->ClearText();

	if ( emType == INSTANCE_TIMER_ABYSS_INVASION )
	{
		m_pTitle->AddText( DungeonTimerText("ABYSS_INVASION_TITLE","\xC1\xCD\xB9\xE0\xB5\xCD\xC3\xEC\xE0\xC7\xBF"), TIMER_TITLE_COLOR );
		CString strWave;
		strWave.Format( DungeonTimerText("INSTANCE_DUNGEON_WAVE_FORMAT","\xE0\xC7\xBF\x20\x25\x75\x2F\x25\x75"), wWave, wWaveCount );
		m_pWave->AddText( strWave, TIMER_STATUS_COLOR );
	}
	else
	{
		m_pTitle->AddText( DungeonTimerText("MONSTER_HUNT_TITLE","\xE0\xC1\xD7\xCD\xA7\xCB\xD4\xC1\xD0"), TIMER_TITLE_COLOR );
		m_pWave->AddText( DungeonTimerText("MONSTER_HUNT_INSTANCE_MODE","\xB4\xD1\xB9\xE0\xA8\xD5\xE9\xC2\xB9\xCA\xE8\xC7\xB9\xB5\xD1\xC7"), TIMER_STATUS_COLOR );
	}

	CString strTime;
	strTime.Format( DungeonTimerText("INSTANCE_DUNGEON_TIME_FORMAT","\xE0\xCB\xC5\xD7\xCD\xE0\xC7\xC5\xD2\x20\x25\x30\x32\x75\x3A\x25\x30\x32\x75"), dwRemain / 60, dwRemain % 60 );
	const D3DCOLOR dwColor = dwRemain <= 60 ?
		NS_UITEXTCOLOR::NEGATIVE : TIMER_TIME_COLOR;
	m_pTime->AddText( strTime, dwColor );
}

void CInstanceDungeonTimer::Update( int x, int y, BYTE LB, BYTE MB, BYTE RB,
	int nScroll, float fElapsedTime, BOOL bFirstControl )
{
	CInnerInterface& ui = CInnerInterface::GetInstance();
	if ( ui.IsVisibleGroup( ITEMSHOP_WINDOW_RN ) ||
		ui.IsVisibleGroup( ITEMSHOP_GIFT_WINDOW ) ||
		ui.IsVisibleGroup( ITEMSHOP_WINDOW ) )
	{
		if ( m_bTimerVisible ) SetTimerVisible( FALSE );
		m_fRefresh = TIMER_REFRESH_SECONDS;
		ResetMessageEx();
		return;
	}

	CUIGroup::Update( x, y, LB, MB, RB, nScroll, fElapsedTime, bFirstControl );
	// The timer is informational and must not take pointer focus.
	ResetMessageEx();
	m_fRefresh += fElapsedTime;
	if ( m_fRefresh >= TIMER_REFRESH_SECONDS )
	{
		m_fRefresh = 0.0f;
		RefreshTimer();
	}
}
