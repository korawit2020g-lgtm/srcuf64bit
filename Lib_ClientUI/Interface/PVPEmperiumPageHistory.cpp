#include "StdAfx.h"
#include "./PVPEmperiumPageHistory.h"

#include "./GameTextControl.h"
#include "./UITextControl.h"

#include "./BasicTextBox.h"
#include "./BasicLineBox.h"
#include "./BasicButton.h"
#include "./InnerInterface.h"


#include "../../Lib_Engine/DxCommon/d3dfont.h"
#include "../../Lib_Engine/DxCommon/DxClubMan.h"

#include "../../Lib_Client/DxGlobalStage.h"
#include "../../Lib_Client/G-Logic/GLGaeaClient.h"
#include "../../Lib_Client/G-Logic/GLPVPEmperiumClient.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

CPVPEmperiumPageHistory::CPVPEmperiumPageHistory ()
	: m_pTextHistoryTitleStatic(NULL)
	, m_pTextHistoryTimeStatic(NULL)
	, m_pTextHistoryAuthStatic(NULL)
	, m_pTextHistoryRewardStatic(NULL)
	, m_pTextHistoryRankingStatic(NULL)
	, m_pTextHistoryTimeText(NULL)
	, m_pTextHistoryAuthText(NULL)
	, m_pTextHistoryRankingText(NULL)
	, m_pButtonRanking(NULL)
	, m_fUpdateTime(0.0f)
	, m_pAuthGuildImage(NULL)
{
}

CPVPEmperiumPageHistory::~CPVPEmperiumPageHistory ()
{
}

void CPVPEmperiumPageHistory::CreateSubControl ()
{
	CD3DFontPar* pFont9 = DxFontMan::GetInstance().LoadDxFont ( _DEFAULT_FONT, 9, _DEFAULT_FONT_SHADOW_FLAG );

	CBasicLineBox* pLineBox = new CBasicLineBox;
	pLineBox->CreateSub ( this, "BASIC_LINE_BOX_QUEST_LIST", UI_FLAG_XSIZE | UI_FLAG_YSIZE );
	pLineBox->CreateBaseBoxQuestList ( "COMPETITION_WOE_PAGE_HISTORY_LINBOX" );
	RegisterControl ( pLineBox );

	pLineBox = new CBasicLineBox;
	pLineBox->CreateSub ( this, "BASIC_LINE_BOX_WHITE", UI_FLAG_XSIZE | UI_FLAG_YSIZE );
	pLineBox->CreateBaseBoxWhiteBlankBody ( "COMPETITION_WOE_PAGE_HISTORY_LINBOX" );
	RegisterControl ( pLineBox );
	
	m_pTextHistoryTitleStatic = CreateUITextBox( "COMPETITION_WOE_PAGE_HISTORY_TITLE_STATICTEXT", pFont9, TEXT_ALIGN_CENTER_X | TEXT_ALIGN_CENTER_Y );
	m_pTextHistoryTimeStatic = CreateUITextBox( "COMPETITION_WOE_PAGE_HISTORY_TIME_STATICTEXT", pFont9, TEXT_ALIGN_LEFT | TEXT_ALIGN_CENTER_Y );
	m_pTextHistoryAuthStatic = CreateUITextBox( "COMPETITION_WOE_PAGE_HISTORY_AUTHGUILD_STATICTEXT", pFont9, TEXT_ALIGN_LEFT | TEXT_ALIGN_CENTER_Y );
	m_pTextHistoryRewardStatic = CreateUITextBox( "COMPETITION_WOE_PAGE_HISTORY_REWARDBUFF_STATICTEXT", pFont9, TEXT_ALIGN_LEFT | TEXT_ALIGN_CENTER_Y );
	m_pTextHistoryRankingStatic = CreateUITextBox( "COMPETITION_WOE_PAGE_HISTORY_RANKING_STATICTEXT", pFont9, TEXT_ALIGN_LEFT | TEXT_ALIGN_CENTER_Y );

	m_pTextHistoryTitleStatic->AddText( ID2GAMEWORD( "COMPETITION_WOE_HISTORY", 0 ), NS_UITEXTCOLOR::WHITE );
	m_pTextHistoryTimeStatic->AddText( ID2GAMEWORD( "COMPETITION_WOE_HISTORY", 1 ), NS_UITEXTCOLOR::WHITE );
	m_pTextHistoryAuthStatic->AddText( ID2GAMEWORD( "COMPETITION_WOE_HISTORY", 2 ), NS_UITEXTCOLOR::WHITE );

	m_pTextHistoryRewardStatic->AddText( ID2GAMEWORD( "COMPETITION_WOE_HISTORY", 3 ), NS_UITEXTCOLOR::WHITE );
	m_pTextHistoryRewardStatic->SetVisibleSingle(FALSE);

	m_pTextHistoryRankingStatic->AddText( ID2GAMEWORD( "COMPETITION_WOE_HISTORY", 4 ), NS_UITEXTCOLOR::WHITE );

	m_pTextHistoryTimeText = CreateUITextBox( "COMPETITION_WOE_PAGE_HISTORY_TIME", pFont9, TEXT_ALIGN_RIGHT | TEXT_ALIGN_CENTER_Y );
	m_pTextHistoryAuthText = CreateUITextBox( "COMPETITION_WOE_PAGE_HISTORY_AUTHGUILD_TEXT", pFont9, TEXT_ALIGN_RIGHT | TEXT_ALIGN_CENTER_Y );
	m_pTextHistoryRankingText = CreateUITextBox( "COMPETITION_WOE_PAGE_HISTORY_RANKING_TEXT", pFont9, TEXT_ALIGN_RIGHT | TEXT_ALIGN_CENTER_Y );

	m_pAuthGuildImage = new CUIControl;
	m_pAuthGuildImage->CreateSub ( this, "COMPETITION_WOE_PAGE_HISTORY_AUTHGUILD_IMAGE_NONE", UI_FLAG_XSIZE | UI_FLAG_YSIZE, EMPERIUM_PAGE_INFO_HISTORY_GUILD );
	m_pAuthGuildImage->SetUseRender(TRUE);
	m_pAuthGuildImage->SetVisibleSingle( TRUE );
	RegisterControl ( m_pAuthGuildImage );

	m_pButtonRanking = new CBasicButton;
	m_pButtonRanking->CreateSub( this, "COMPETITION_WOE_PAGE_HISTORY_RANKING_BUTTON", UI_FLAG_DEFAULT, EMPERIUM_PAGE_INFO_HISTORY_BUTTON_RANKING );
	m_pButtonRanking->CreateFlip( "COMPETITION_WOE_PAGE_HISTORY_RANKING_BUTTON_FLIP", CBasicButton::MOUSEIN_FLIP );
	RegisterControl( m_pButtonRanking );
}

CBasicTextBox* CPVPEmperiumPageHistory::CreateUITextBox( const char* szControl, CD3DFontPar* pFont, int nTextAlign )
{
	CBasicTextBox* pTextBox = new CBasicTextBox;
	pTextBox->CreateSub ( this, szControl );
	pTextBox->SetFont ( pFont );
	pTextBox->SetTextAlign ( nTextAlign );
	RegisterControl ( pTextBox );
	return pTextBox;
}

CUIControl* CPVPEmperiumPageHistory::CreateUIControl( const char* szControl )
{
	CUIControl* pControl = new CUIControl;
	pControl->CreateSub ( this, szControl );
	pControl->SetVisibleSingle( TRUE );
	RegisterControl ( pControl );
	return pControl;
}

void CPVPEmperiumPageHistory::TranslateUIMessage ( UIGUID ControlID, DWORD dwMsg )
{
	CUIGroup::TranslateUIMessage ( ControlID, dwMsg );

	switch( ControlID )
	{
	case EMPERIUM_PAGE_INFO_HISTORY_BUTTON_RANKING:
		{
			if ( CHECK_MOUSEIN_LBUPLIKE(dwMsg) )
			{
				CInnerInterface::GetInstance().PVPEmperiumShowTopRanking();
			}
		}break;

	case EMPERIUM_PAGE_INFO_HISTORY_GUILD:
		{
			if ( CHECK_MOUSE_IN ( dwMsg ) )
			{
				CInnerInterface::GetInstance().SHOW_COMMON_LINEINFO( GLPVPEmperiumClient::GetInstance().m_strGuiIDNameLastWinner.c_str(), NS_UITEXTCOLOR::WHITE  );		
			}
		}
		break;
	};
}

void CPVPEmperiumPageHistory::Update ( int x, int y, BYTE LB, BYTE MB, BYTE RB, int nScroll, float fElapsedTime, BOOL bFirstControl )
{
	CUIGroup::Update ( x, y, LB, MB, RB, nScroll, fElapsedTime, bFirstControl );

	m_fUpdateTime += fElapsedTime;
	if ( m_fUpdateTime >= 0.5f )
	{
		ShowInfo();
		m_fUpdateTime = 0.0f;
	}
}

void CPVPEmperiumPageHistory::ShowInfo()
{
	/*for ( int i=0; i<EMPERIUM_SCHOOL_SIZE+1; ++i )
	{
		if ( m_pAuthSchoolImage[i] )
			m_pAuthSchoolImage[i]->SetVisibleSingle( FALSE );
	}*/
	m_pAuthGuildImage->SetVisibleSingle(FALSE);

	if ( m_pTextHistoryAuthText )
		m_pTextHistoryAuthText->ClearText();

	DWORD m_dwGuildLastWinner = GLPVPEmperiumClient::GetInstance().m_dwGuiIDLastWinner;

	if ( m_dwGuildLastWinner != CLUB_NULL )
	{
		if ( m_pAuthGuildImage )
			m_pAuthGuildImage->SetVisibleSingle( TRUE );

		if ( m_pTextHistoryAuthText )
		{
			if ( m_dwGuildLastWinner != CLUB_NULL )
				m_pTextHistoryAuthText->AddText( GLPVPEmperiumClient::GetInstance().m_strGuiIDNameLastWinner.c_str(), NS_UITEXTCOLOR::WHITE );
			else
				m_pTextHistoryAuthText->AddText( ID2GAMEWORD( "COMPETITION_WOE_HISTORY", 5 ), NS_UITEXTCOLOR::WHITE );
		}
	}

	EMPERIUM_SCHED_NEXT& sNextSched = GLPVPEmperiumClient::GetInstance().m_sScheduleNext;

	if ( m_pTextHistoryTimeText )
	{
		m_pTextHistoryTimeText->ClearText();
		if ( sNextSched.dwIndex != UINT_MAX )
		{
			CString strCombine;
			strCombine.Format ( "%02d:%02d~%02d:%02d", sNextSched.wPrevStartHour, sNextSched.wPrevStartMinute, sNextSched.wPrevEndHour, sNextSched.wPrevEndMinute );
			m_pTextHistoryTimeText->AddText( strCombine.GetString(), NS_UITEXTCOLOR::WHITE  );
		}
		else
		{
			m_pTextHistoryTimeText->AddText( "00:00~00:00", NS_UITEXTCOLOR::WHITE  );
		}
	}

	if ( m_pTextHistoryRankingText )
	{
		m_pTextHistoryRankingText->ClearText();

		EMPERIUM_PLAYER_DATA& splayer_data = GLPVPEmperiumClient::GetInstance().m_sLastTop[0];

		if( splayer_data.wRankAll != 0 && 
			splayer_data.dwInfoCharID != EMPERIUM_PLAYER_NULL )
		{
			CString strCombine;
			strCombine.Format ( "%s %s", ID2GAMEWORD( "COMPETITION_WOE_HISTORY", 6 ), splayer_data.szInfoCharName );
			m_pTextHistoryRankingText->AddText( strCombine.GetString(), NS_UITEXTCOLOR::WHITE );
		}
		else
		{
			CString strCombine;
			strCombine.Format ( "%s %s", ID2GAMEWORD( "COMPETITION_WOE_HISTORY", 6 ), ID2GAMEWORD( "COMPETITION_WOE_HISTORY", 5 ) );
			m_pTextHistoryRankingText->AddText( strCombine.GetString(), NS_UITEXTCOLOR::WHITE );
		}
		
	}
}

HRESULT CPVPEmperiumPageHistory::Render ( LPDIRECT3DDEVICEQ pd3dDevice )
{
	GASSERT( pd3dDevice );

	if ( !IsVisible () )											return S_OK;
	HRESULT hr = S_OK;

	m_pAuthGuildImage->SetVisibleSingle ( FALSE );
	{
		hr = CUIGroup::Render ( pd3dDevice );
		if( FAILED ( hr ) ) return hr;
	}

	int nID = static_cast<int>( GLPVPEmperiumClient::GetInstance().m_dwGuiIDLastWinner );
	int nServer = static_cast<int>(GLGaeaClient::GetInstance().GetCharacter()->m_dwServerID);
	DWORD dwVer = GLPVPEmperiumClient::GetInstance().m_dwGuiIDMarkVerLastWinner;

	const DxClubMan::DXDATA& sMarkData = DxClubMan::GetInstance().GetClubData ( pd3dDevice, nServer, nID, dwVer );

	m_pAuthGuildImage->SetTexturePos ( 0, sMarkData.vTex_1_LU );
	m_pAuthGuildImage->SetTexturePos ( 1, sMarkData.vTex_2_RU );
	m_pAuthGuildImage->SetTexturePos ( 3, sMarkData.vTex_3_LD );
	m_pAuthGuildImage->SetTexturePos ( 2, sMarkData.vTex_4_RD );

	m_pAuthGuildImage->SetVisibleSingle ( TRUE );

	//	만들어야함
	m_pAuthGuildImage->SetTexture ( sMarkData.pddsTexture );
	{
		hr = m_pAuthGuildImage->Render ( pd3dDevice );
		if( FAILED ( hr ) ) return hr;
	}

	return S_OK;
}