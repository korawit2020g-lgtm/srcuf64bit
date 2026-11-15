
#include "stdafx.h"
#include "ClubWarPhaseDisplay.h"

#include "BasicTextBox.h"
#include "BasicLineBoxEx.h"

#include "../Lib_Engine/DxCommon/DxFontMan.h"
#include "GameTextControl.h"
#include "UITextControl.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

CClubWarPhaseDisplay::CClubWarPhaseDisplay()
    : m_pBG(NULL)
    , m_pText(NULL)
    , m_fRemainTime(0.0f)
{
    for( int i=0; i<4; ++i ) { m_strOwner[i] = "-"; m_pOwnerText[i] = NULL; }
}

CClubWarPhaseDisplay::~CClubWarPhaseDisplay()
{
}

void CClubWarPhaseDisplay::CreateSubControl()
{
    CD3DFontPar* pFont = DxFontMan::GetInstance().LoadDxFont( _DEFAULT_FONT, 9, _DEFAULT_FONT_SHADOW_FLAG );

    m_pBG = new CBasicLineBoxEx;
    // ResizeControl relies on the group's size flags to resize its children.
    m_pBG->CreateSub( this, "BASIC_LINE_BOX_WHITE", UI_FLAG_XSIZE | UI_FLAG_YSIZE );
    m_pBG->CreateBaseBoxWhite( "CLUBWAR_PHASE_DISPLAY_BG" );
    RegisterControl( m_pBG );

    m_pText = new CBasicTextBox;
    m_pText->CreateSub( this, "CLUBWAR_PHASE_DISPLAY_TEXT", UI_FLAG_DEFAULT );
    m_pText->SetFont( pFont );
    m_pText->SetTextAlign( TEXT_ALIGN_LEFT );
    RegisterControl( m_pText );

    for ( int i=0; i<4; ++i )
    {
        CBasicLineBoxEx* pCell = new CBasicLineBoxEx;
        pCell->CreateSub( this, "BASIC_LINE_BOX_QUEST_LIST", UI_FLAG_XSIZE | UI_FLAG_YSIZE );
        pCell->CreateBaseBoxQuestList( "CLUBWAR_PHASE_DISPLAY_CELL" );
        pCell->SetLocalPos( D3DXVECTOR2( 6.0f + i*128.0f, 29.0f ) );
        RegisterControl( pCell );

        m_pOwnerText[i] = new CBasicTextBox;
        m_pOwnerText[i]->CreateSub( this, "CLUBWAR_PHASE_DISPLAY_OWNER", UI_FLAG_DEFAULT );
        m_pOwnerText[i]->SetLocalPos( D3DXVECTOR2( 10.0f + i*128.0f, 34.0f ) );
        m_pOwnerText[i]->SetFont( pFont );
        m_pOwnerText[i]->SetTextAlign( TEXT_ALIGN_CENTER_X );
        RegisterControl( m_pOwnerText[i] );
    }

    ResetData();
}

void CClubWarPhaseDisplay::ResetData()
{
    m_fRemainTime = 0.0f;
    for( int i=0; i<4; ++i ) m_strOwner[i] = "-";
    UpdateText();
}

void CClubWarPhaseDisplay::SetBattleTime( float fRemainTime )
{
    m_fRemainTime = fRemainTime;
    UpdateText();
}

void CClubWarPhaseDisplay::SetPhaseOwner( WORD wPhase, const char* szClubName )
{
    if ( wPhase < 1 || wPhase > 4 ) return;
    if ( !szClubName ) return;

    m_strOwner[wPhase-1] = szClubName;
    UpdateText();
}

void CClubWarPhaseDisplay::UpdateText()
{
    if ( !m_pText ) return;

    DWORD remain = (DWORD)(m_fRemainTime > 0.0f ? m_fRemainTime : 0.0f);

    const DWORD PHASE_SEC = 15 * 60;

    int nPhase = 4;
    DWORD phaseRemain = 0;

    if ( remain > 2700 )      { nPhase = 1; phaseRemain = remain - 2700; }
    else if ( remain > 1800 ) { nPhase = 2; phaseRemain = remain - 1800; }
    else if ( remain > 900 )  { nPhase = 3; phaseRemain = remain - 900;  }
    else                      { nPhase = 4; phaseRemain = remain;        }

    if ( phaseRemain > PHASE_SEC ) phaseRemain = PHASE_SEC;

    CString strPhase;
    strPhase.Format( "PHASE %d %02u:%02u", nPhase, (unsigned)(phaseRemain/60), (unsigned)(phaseRemain%60) );

    m_pText->ClearText();
    CString header;
    header.Format( "CLUB WAR   %02u:%02u     |     %s", (unsigned)(remain/60), (unsigned)(remain%60), strPhase.GetString() );
    m_pText->AddTextNoSplit( header, D3DCOLOR_XRGB(255,220,110) );
    for ( int i=0; i<4; ++i )
    {
        if ( !m_pOwnerText[i] ) continue;
        CString label;
        label.Format( "P%d  |  %d MIN", i+1, (i+1)*15 );
        m_pOwnerText[i]->ClearText();
        m_pOwnerText[i]->AddTextNoSplit( label, i+1 == nPhase ? D3DCOLOR_XRGB(255,220,110) : D3DCOLOR_XRGB(180,190,205) );
        m_pOwnerText[i]->AddTextNoSplit( m_strOwner[i], m_strOwner[i] != "-" ? D3DCOLOR_XRGB(120,255,160) : NS_UITEXTCOLOR::WHITE );
    }
}
