#include "StdAfx.h"
#include "TGRankingDisplay.h"
#include "TGRankingDisplaySlot.h"
#include "./BasicTextBox.h"
#include "d3dfont.h"
#include "GLGaeaClient.h"
#include "UITextControl.h"
#include "GameTextControl.h"
#include "BasicLineBox.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif


CTGRankingDisplay::CTGRankingDisplay()
	: m_pSlotOwn(NULL)
	, m_nStart( 0 )
	, m_nTotal( 0 )
{
	for( int i=0; i<RANKING_NUM; ++i )
		m_pSlot[i] = NULL;
}

CTGRankingDisplay::~CTGRankingDisplay()
{
}

void CTGRankingDisplay::CreateSubControl ()
{
	CD3DFontPar* pFont8 = DxFontMan::GetInstance().LoadDxFont ( _DEFAULT_FONT, 9, _DEFAULT_FONT_SHADOW_FLAG );

	CBasicLineBox* pBasicLineBox = new CBasicLineBox;
	pBasicLineBox->CreateSub ( this, "BASIC_LINE_BOX_EDIT", UI_FLAG_XSIZE | UI_FLAG_YSIZE );
	pBasicLineBox->CreateBaseBoxQuestList( "PVP_TW_CLUBRANKING_PAGE_PLAYER_LINE" );
	RegisterControl ( pBasicLineBox );	

	pBasicLineBox = new CBasicLineBox;
	pBasicLineBox->CreateSub ( this, "BASIC_LINE_BOX_EDIT", UI_FLAG_XSIZE | UI_FLAG_YSIZE );
	pBasicLineBox->CreateBaseBoxQuestList( "PVP_TW_CLUBRANKING_PAGE_SELF_LINE" );
	RegisterControl ( pBasicLineBox );

	CBasicTextBox* pStaticText = new CBasicTextBox;
	pStaticText->CreateSub ( this, "PVP_TW_CLUBRANKING_RANK_TEXT_SUB" );
	pStaticText->SetFont ( pFont8 );
	pStaticText->SetTextAlign ( TEXT_ALIGN_LEFT );
	pStaticText->AddText( "Rank" , NS_UITEXTCOLOR::WHITE );
	RegisterControl ( pStaticText );

	pStaticText = new CBasicTextBox;
	pStaticText->CreateSub ( this, "PVP_TW_CLUBRANKING_CLUB_TEXT_SUB" );
	pStaticText->SetFont ( pFont8 );
	pStaticText->SetTextAlign ( TEXT_ALIGN_LEFT );
	pStaticText->AddText( "Club Name" , NS_UITEXTCOLOR::WHITE );
	RegisterControl ( pStaticText );

	pStaticText = new CBasicTextBox;
	pStaticText->CreateSub ( this, "PVP_TW_CLUBRANKING_SCORE_TEXT_SUB" );
	pStaticText->SetFont ( pFont8 );
	pStaticText->SetTextAlign ( TEXT_ALIGN_LEFT );
	pStaticText->AddText( "Score" , NS_UITEXTCOLOR::WHITE );
	RegisterControl ( pStaticText );	

	std::string strSlots[RANKING_NUM] = 
	{
		"PVP_TW_CLUBRANKING_SLOT_0",
		"PVP_TW_CLUBRANKING_SLOT_1",
		"PVP_TW_CLUBRANKING_SLOT_2",
		"PVP_TW_CLUBRANKING_SLOT_3",
		"PVP_TW_CLUBRANKING_SLOT_4",
		"PVP_TW_CLUBRANKING_SLOT_5",
		"PVP_TW_CLUBRANKING_SLOT_6",
		"PVP_TW_CLUBRANKING_SLOT_7",
		"PVP_TW_CLUBRANKING_SLOT_8",
		"PVP_TW_CLUBRANKING_SLOT_9",
	};
	
	for ( int i=0; i < RANKING_NUM; ++ i )
	{
		m_pSlot[i] = new CTGRankingDisplaySlot;
		m_pSlot[i]->CreateSub ( this, strSlots[i].c_str() );
		m_pSlot[i]->CreateSubControl ();
		RegisterControl ( m_pSlot[i] );	
		m_pSlot[i]->SetVisibleSingle( FALSE );
	}
	
	m_pSlotOwn =  new CTGRankingDisplaySlot;
	m_pSlotOwn->CreateSub ( this, "PVP_TW_CLUBRANKING_SLOT_OWN" );
	m_pSlotOwn->CreateSubControl ();
	RegisterControl ( m_pSlotOwn );	
	m_pSlotOwn->SetVisibleSingle( FALSE );
}

void CTGRankingDisplay::Update ( int x, int y, BYTE LB, BYTE MB, BYTE RB, int nScroll, float fElapsedTime, BOOL bFirstControl )
{
	if ( !IsVisible () ) return ;

	CUIWindowEx::Update ( x, y, LB, MB, RB, nScroll, fElapsedTime, bFirstControl );
}

void CTGRankingDisplay::RefreshTGRanking()
{
	if ( m_pSlotOwn )
	{
		m_pSlotOwn->DataReset();
		m_pSlotOwn->SetVisibleSingle( FALSE );
	}

	GLCLUB& sCLUB = GLGaeaClient::GetInstance().GetCharacter ()->m_sCLUB;
	CString strClubName;
	strClubName.Format( "%s", sCLUB.m_szName );		
	if ( m_pSlotOwn )
	{
		const STG_RANK_EX& sMyRank = GLGaeaClient::GetInstance().m_sMyTGRank;

		m_pSlotOwn->DataReset();
		m_pSlotOwn->SetVisibleSingle( TRUE );
		m_pSlotOwn->DataUpdate( sMyRank.wClubRanking, strClubName.GetString(), sMyRank.wKillNum, sMyRank.wDeathNum, GLGaeaClient::GetInstance().GetCharacter()->m_dwGuild );
	}
	RenderView();
}

void CTGRankingDisplay::RenderView()
{
	for ( int i=0; i < RANKING_NUM; ++ i )
	{
		if ( m_pSlot[i] )
		{
			m_pSlot[i]->DataReset();
			m_pSlot[i]->SetVisibleSingle( FALSE );
		}
	}

	TG_RANK_VEC& vecTGRank = GLGaeaClient::GetInstance().m_vecTGRank;

	int nEnd = m_nStart + RANKING_NUM;
	int nSlot = 0;

	for ( int i = (int)m_nStart; i < nEnd; ++ i )
	{
		if ( i >= (int)vecTGRank.size() )	continue;
		if ( m_pSlot[nSlot] )
		{
			STG_RANK sPRank = vecTGRank[i];
			m_pSlot[nSlot]->SetVisibleSingle( TRUE );
			m_pSlot[nSlot]->DataUpdate( sPRank.wClubRanking, sPRank.szClubName, sPRank.wKillNum, sPRank.wDeathNum, sPRank.dwClubID );
			nSlot ++ ;
		}
	}	
}