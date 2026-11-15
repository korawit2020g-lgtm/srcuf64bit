#include "StdAfx.h"
#include "FlyPVPRankingWindow.h"
#include "TGRankingDisplay.h"
#include "TWPRankingDisplay.h"
#include "GLGaeaClient.h"

#include "./InnerInterface.h"
#include "./BasicTextButton.h"
#include "./GameTextControl.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

CFlyPVPRankingDisplay::CFlyPVPRankingDisplay () :
		m_pButtonPlayer( NULL ),
		m_pButtonClub( NULL ),
		m_pPagePlayerRankPage( NULL ),
		m_pPageClubRankPage( NULL )
{
	
}

CFlyPVPRankingDisplay::~CFlyPVPRankingDisplay ()
{
}

CBasicTextButton* CFlyPVPRankingDisplay::CreateTextButton ( char* szButton, UIGUID ControlID, char* szText )
{
	const int nBUTTONSIZE = CBasicTextButton::SIZE19;
	CBasicTextButton* pTextButton = new CBasicTextButton;
	pTextButton->CreateSub ( this, "BASIC_TEXT_BUTTON19", UI_FLAG_XSIZE, ControlID );
	pTextButton->CreateBaseButton ( szButton, nBUTTONSIZE, CBasicButton::RADIO_FLIP, szText );
	pTextButton->SetFlip ( FALSE );
	RegisterControl ( pTextButton );
	return pTextButton;
}

void CFlyPVPRankingDisplay::CreateSubControl ()
{	
	m_pButtonPlayer = CreateTextButton ( "FLY_PVP_RANKING_PLAYER", FLY_PVP_RANKING_PLAYER, "Player Rank" );
	m_pButtonClub = CreateTextButton ( "FLY_PVP_RANKING_CLUB", FLY_PVP_RANKING_CLUB, "Club Rank" );

	m_pPagePlayerRankPage = new CTWPRankingDisplay;
	m_pPagePlayerRankPage->CreateSub ( this, "PLAYER_PVP_RANKING_PAGE" );
	m_pPagePlayerRankPage->CreateSubControl ();
	RegisterControl ( m_pPagePlayerRankPage );

	m_pPageClubRankPage = new CTGRankingDisplay;
	m_pPageClubRankPage->CreateSub ( this, "CLUB_PVP_RANKING_PAGE" );
	m_pPageClubRankPage->CreateSubControl ();
	RegisterControl ( m_pPageClubRankPage );

	
	ChangePage ( FLY_PVP_RANKING_PLAYER );

}

void CFlyPVPRankingDisplay::TranslateUIMessage ( UIGUID ControlID, DWORD dwMsg )
{
	switch ( ControlID )
	{
		case FLY_PVP_RANKING_PLAYER:
		case FLY_PVP_RANKING_CLUB:
		{
			if ( CHECK_MOUSE_IN ( dwMsg ) )
			{
				if ( UIMSG_LB_DOWN & dwMsg ) ChangePage ( ControlID );
			}
		}
		break;
	}
	CUIWindowEx::TranslateUIMessage ( ControlID, dwMsg );
}

void CFlyPVPRankingDisplay::ChangePage ( const UIGUID& cClickButton )
{
	{
		m_pButtonPlayer->SetFlip( FALSE );
		m_pButtonClub->SetFlip ( FALSE );
	}

	{
		m_pPagePlayerRankPage->SetVisibleSingle( FALSE );
		m_pPageClubRankPage->SetVisibleSingle( FALSE );
	}

	CBasicTextButton* pVisibleButton( NULL );
	CUIControl* pVisiblePage( NULL );
	
	switch ( cClickButton )
	{
		case FLY_PVP_RANKING_PLAYER:
		{
			pVisibleButton = m_pButtonPlayer;
			pVisiblePage = m_pPagePlayerRankPage;
			GLGaeaClient::GetInstance().ReqTyrannyPlayerRankingInfo();
		}break;
		case FLY_PVP_RANKING_CLUB:
		{
			pVisibleButton = m_pButtonClub;
			pVisiblePage = m_pPageClubRankPage;
			GLGaeaClient::GetInstance().ReqTyrannyGuildRankingInfo();
		}break;
	}

	if ( pVisibleButton && pVisiblePage )
	{
		pVisibleButton->SetFlip( TRUE );
		pVisiblePage->SetVisibleSingle( TRUE );
	}

}
void CFlyPVPRankingDisplay::SetVisibleSingle ( BOOL bVisible )
{
	CUIWindowEx::SetVisibleSingle( bVisible );
}
//
void CFlyPVPRankingDisplay::RefreshRanking()
{
	m_pPagePlayerRankPage->RefreshTWPRanking();
	m_pPageClubRankPage->RefreshTGRanking();
}
