#include "StdAfx.h"
#include "TWPRankingDisplay.h"
#include "TWPRankingDisplaySlot.h"
#include "./BasicTextBox.h"
#include "d3dfont.h"
#include "GLGaeaClient.h"
#include "UITextControl.h"
#include "GameTextControl.h"
#include "BasicLineBox.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif


CTWPRankingDisplay::CTWPRankingDisplay()
	: m_pSlotOwn(NULL)
	, m_nStart( 0 )
	, m_nTotal( 0 )
{
	for( int i=0; i<RANKING_NUM; ++i )
		m_pSlot[i] = NULL;
}

CTWPRankingDisplay::~CTWPRankingDisplay()
{
}

void CTWPRankingDisplay::CreateSubControl ()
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
	pStaticText->CreateSub ( this, "TW_PLAYERRANKING_SLOT_NUM_SUB" );
	pStaticText->SetFont ( pFont8 );
	pStaticText->SetTextAlign ( TEXT_ALIGN_LEFT );
	pStaticText->AddText( "Rank" , NS_UITEXTCOLOR::WHITE );
	RegisterControl ( pStaticText );

	pStaticText = new CBasicTextBox;
	pStaticText->CreateSub ( this, "TW_PLAYERRANKING_TEXT_BASE_NAME_SUB" );
	pStaticText->SetFont ( pFont8 );
	pStaticText->SetTextAlign ( TEXT_ALIGN_LEFT );
	pStaticText->AddText( "Club Name" , NS_UITEXTCOLOR::WHITE );
	RegisterControl ( pStaticText );

	pStaticText = new CBasicTextBox;
	pStaticText->CreateSub ( this, "TW_PLAYERRANKING_TEXT_BASE_SCORE_SUB" );
	pStaticText->SetFont ( pFont8 );
	pStaticText->SetTextAlign ( TEXT_ALIGN_LEFT );
	pStaticText->AddText( "Score" , NS_UITEXTCOLOR::WHITE );
	RegisterControl ( pStaticText );	

	std::string strSlots[RANKING_NUM] = 
	{
		"TW_PLAYERRANKING_SLOT_00",
		"TW_PLAYERRANKING_SLOT_01",
		"TW_PLAYERRANKING_SLOT_02",
		"TW_PLAYERRANKING_SLOT_03",
		"TW_PLAYERRANKING_SLOT_04",
		"TW_PLAYERRANKING_SLOT_05",
		"TW_PLAYERRANKING_SLOT_06",
		"TW_PLAYERRANKING_SLOT_07",
		"TW_PLAYERRANKING_SLOT_08",
		"TW_PLAYERRANKING_SLOT_09",
	};
	
	for ( int i=0; i < RANKING_NUM; ++ i )
	{
		m_pSlot[i] = new CTWPRankingDisplaySlot;
		m_pSlot[i]->CreateSub ( this, strSlots[i].c_str() );
		m_pSlot[i]->CreateSubControl ();
		RegisterControl ( m_pSlot[i] );	
		m_pSlot[i]->SetVisibleSingle( FALSE );
	}
	
	m_pSlotOwn =  new CTWPRankingDisplaySlot;
	m_pSlotOwn->CreateSub ( this, "TW_PLAYERRANKING_SLOT_MYSCORE" );
	m_pSlotOwn->CreateSubControl ();
	RegisterControl ( m_pSlotOwn );	
	m_pSlotOwn->SetVisibleSingle( FALSE );
}

void CTWPRankingDisplay::Update ( int x, int y, BYTE LB, BYTE MB, BYTE RB, int nScroll, float fElapsedTime, BOOL bFirstControl )
{
	if ( !IsVisible () ) return ;
	
	CUIWindowEx::Update ( x, y, LB, MB, RB, nScroll, fElapsedTime, bFirstControl );
}

void CTWPRankingDisplay::RefreshTWPRanking()
{
	if ( m_pSlotOwn )
	{
		m_pSlotOwn->DataReset();
		m_pSlotOwn->SetVisibleSingle( FALSE );
	}

	if ( m_pSlotOwn )
	{
		const STWP_RANK_PLAYER_EX& sSelfPlayerRank = GLGaeaClient::GetInstance().m_sMySelfPlayerRank;
		CString strName = GLGaeaClient::GetInstance().GetCharacter()->m_szName;
		
		m_pSlotOwn->DataReset();
		m_pSlotOwn->SetVisibleSingle( TRUE );
		m_pSlotOwn->DataUpdate( sSelfPlayerRank.wRanking, strName.GetString(), sSelfPlayerRank.wKillNum, sSelfPlayerRank.wDeathNum, GLGaeaClient::GetInstance().GetCharacter()->m_dwCharID );
	}

	RenderView();
}

void CTWPRankingDisplay::RenderView()
{
	for ( int i=0; i < RANKING_NUM; ++ i )
	{
		if ( m_pSlot[i] )
		{
			m_pSlot[i]->DataReset();
			m_pSlot[i]->SetVisibleSingle( FALSE );
		}
	}

	TWP_RANK_VEC& vecPlayerRank = GLGaeaClient::GetInstance().m_vecTwPRank;

	int nEnd = m_nStart + RANKING_NUM;
	int nSlot = 0;

	for ( int i = (int)m_nStart; i < nEnd; ++ i )
	{
		if ( i >= (int)vecPlayerRank.size() )	continue;
		if ( m_pSlot[nSlot] )
		{
			STWP_RANK_PLAYER sPRank = vecPlayerRank[i];
			m_pSlot[nSlot]->SetVisibleSingle( TRUE );
			m_pSlot[nSlot]->DataUpdate( sPRank.wRanking, sPRank.szName, sPRank.wKillNum, sPRank.wDeathNum, sPRank.dwCharID );
			nSlot ++ ;
		}
	}
}