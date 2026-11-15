#include "StdAfx.h"
#include "TGRankingDisplaySlot.h"
#include "../Lib_Engine/DxCommon/DxFontMan.h"
#include "BasicLineBox.h"
#include "BasicTextBox.h"
#include "GameTextControl.h"
#include "UITextControl.h"
#include "GLGaeaClient.h"


#ifdef _DEBUG
#define new DEBUG_NEW
#endif

CTGRankingDisplaySlot::CTGRankingDisplaySlot ()
	: m_pTextRank(NULL)
	, m_pTextClub(NULL)
	, m_pTextScore(NULL)
	, m_pSelf( NULL )
{
}

CTGRankingDisplaySlot::~CTGRankingDisplaySlot ()
{
}

void CTGRankingDisplaySlot::CreateSubControl ()
{
	CD3DFontPar* pFont8 = DxFontMan::GetInstance().LoadDxFont ( _DEFAULT_FONT, 8, _DEFAULT_FONT_SHADOW_FLAG );

	CBasicLineBox* pLineBox = new CBasicLineBox;
	pLineBox->CreateSub ( this, "BASIC_LINE_BOX_MINIPARTY", UI_FLAG_XSIZE | UI_FLAG_YSIZE );
	pLineBox->CreateBaseBoxQuestList( "PVP_TW_CLUBRANKING_SLOT_LINE" );
	RegisterControl ( pLineBox );

	m_pSelf = new CUIControl;
	m_pSelf->CreateSub ( this, "PVP_TW_CLUBRANKING_SLOT_SELF", UI_FLAG_DEFAULT );	
	m_pSelf->SetVisibleSingle ( FALSE );
	RegisterControl ( m_pSelf );

	m_pTextRank = CreateStaticControl ( "PVP_TW_CLUBRANKING_RANK_TEXT", pFont8, NS_UITEXTCOLOR::WHITE, TEXT_ALIGN_LEFT );
	m_pTextClub = CreateStaticControl ( "PVP_TW_CLUBRANKING_CLUB_NAME", pFont8, NS_UITEXTCOLOR::WHITE, TEXT_ALIGN_LEFT );
	m_pTextScore = CreateStaticControl ( "PVP_TW_CLUBRANKING_TEXT_SCORE", pFont8, NS_UITEXTCOLOR::WHITE, TEXT_ALIGN_LEFT );
}

CUIControl*	CTGRankingDisplaySlot::CreateControl ( const char* szControl )
{
	CUIControl* pControl = new CUIControl;
	pControl->CreateSub ( this, szControl );
	RegisterControl ( pControl );
	return pControl;
}
CBasicTextBox* CTGRankingDisplaySlot::CreateStaticControl ( char* szControlKeyword, CD3DFontPar* pFont, D3DCOLOR dwColor, int nAlign )
{
	CBasicTextBox* pStaticText = new CBasicTextBox;
	pStaticText->CreateSub ( this, szControlKeyword );
	pStaticText->SetFont ( pFont );
	pStaticText->SetTextAlign ( nAlign );
	RegisterControl ( pStaticText );
	return pStaticText;
}

void CTGRankingDisplaySlot::DataUpdate( int nNUM, std::string strClub, int nKILL, int nDEATH, DWORD dwCLUBID )
{
	DataReset();


	CString strText;

	if ( m_pTextRank )
	{
		strText.Format( "%d", nNUM );
		m_pTextRank->SetText( strText.GetString(), NS_UITEXTCOLOR::WHITE );
	}

	if ( m_pTextClub )
	{
		m_pTextClub->SetText( strClub.c_str(), NS_UITEXTCOLOR::WHITE );
	}

	if ( m_pTextScore )
	{
		strText.Format( "K:%u", nKILL );
		int nIndex = m_pTextScore->AddText( strText.GetString(), NS_UITEXTCOLOR::GREENYELLOW );
		m_pTextScore->AddString( nIndex, "/" );
		strText.Format( "D:%u", nDEATH );
		m_pTextScore->AddString( nIndex, strText.GetString(), NS_UITEXTCOLOR::ORNAGERED );
	}

	if ( dwCLUBID != CLUB_NULL )
	{
		DWORD dwClubID = GLGaeaClient::GetInstance().GetCharacter()->m_dwGuild;

		BOOL bSELF = ( dwCLUBID == dwClubID );

		if ( m_pSelf )
			m_pSelf->SetVisibleSingle( bSELF );
	}
}
void CTGRankingDisplaySlot::DataReset()
{
	if ( m_pTextRank )		m_pTextRank->ClearText();
	if ( m_pTextClub )		m_pTextClub->ClearText();
	if ( m_pTextScore )		m_pTextScore->ClearText();
}