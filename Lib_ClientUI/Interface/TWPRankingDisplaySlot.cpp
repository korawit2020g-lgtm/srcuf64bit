#include "StdAfx.h"
#include "TWPRankingDisplaySlot.h"
#include "../Lib_Engine/DxCommon/DxFontMan.h"
#include "BasicLineBox.h"
#include "BasicTextBox.h"
#include "GameTextControl.h"
#include "UITextControl.h"
#include "GLGaeaClient.h"


#ifdef _DEBUG
#define new DEBUG_NEW
#endif

CTWPRankingDisplaySlot::CTWPRankingDisplaySlot ()
	: m_pTextRank(NULL)
	, m_pTextNamePlayer(NULL)
	, m_pTextScore(NULL)
	, m_pSelf( NULL )
{
}

CTWPRankingDisplaySlot::~CTWPRankingDisplaySlot ()
{
}

void CTWPRankingDisplaySlot::CreateSubControl ()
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

	m_pTextRank = CreateStaticControl ( "TW_PLAYERRANKING_SLOT_NUM_TEXT", pFont8, NS_UITEXTCOLOR::WHITE, TEXT_ALIGN_LEFT );
	m_pTextNamePlayer = CreateStaticControl ( "TW_PLAYERRANKING_SLOT_NAME", pFont8, NS_UITEXTCOLOR::WHITE, TEXT_ALIGN_LEFT );
	m_pTextScore = CreateStaticControl ( "TW_PLAYERRANKING_TEXT_BASE_SCORE", pFont8, NS_UITEXTCOLOR::WHITE, TEXT_ALIGN_LEFT );
}

CUIControl*	CTWPRankingDisplaySlot::CreateControl ( const char* szControl )
{
	CUIControl* pControl = new CUIControl;
	pControl->CreateSub ( this, szControl );
	RegisterControl ( pControl );
	return pControl;
}
CBasicTextBox* CTWPRankingDisplaySlot::CreateStaticControl ( char* szControlKeyword, CD3DFontPar* pFont, D3DCOLOR dwColor, int nAlign )
{
	CBasicTextBox* pStaticText = new CBasicTextBox;
	pStaticText->CreateSub ( this, szControlKeyword );
	pStaticText->SetFont ( pFont );
	pStaticText->SetTextAlign ( nAlign );
	RegisterControl ( pStaticText );
	return pStaticText;
}
void CTWPRankingDisplaySlot::DataUpdate( int nRankNum, std::string strName, int wKill, int wDeath, DWORD dwCHARID )
{
	DataReset();

	if ( m_pTextRank )
	{
		CString strTEXT;
		if ( nRankNum != 0 )
			strTEXT.Format( "%d", nRankNum );
		else	strTEXT.Format( " ", nRankNum );
		m_pTextRank->SetText( strTEXT.GetString(), NS_UITEXTCOLOR::WHITE );
	}

	if ( m_pTextNamePlayer )
	{
		m_pTextNamePlayer->SetText( strName.c_str(), NS_UITEXTCOLOR::WHITE );
	}

	if ( m_pTextScore )
	{
		CString strTEXT;
		strTEXT.Format( "K:%u", wKill );
		int nIndex = m_pTextScore->AddText( strTEXT.GetString(), NS_UITEXTCOLOR::GREENYELLOW );
		m_pTextScore->AddString( nIndex, "/" );
		strTEXT.Format( "D:%u", wDeath );
		m_pTextScore->AddString( nIndex, strTEXT.GetString(), NS_UITEXTCOLOR::ORNAGERED );
	}

	if ( dwCHARID != UINT_MAX )
	{
		DWORD dwCharID = GLGaeaClient::GetInstance().GetCharacter()->m_dwCharID;

		BOOL bSELF = ( dwCHARID == dwCharID );

		if ( m_pSelf )
			m_pSelf->SetVisibleSingle( bSELF );
	}

}
void CTWPRankingDisplaySlot::DataReset()
{
	if ( m_pTextRank )		m_pTextRank->ClearText();
	if ( m_pTextNamePlayer )		m_pTextNamePlayer->ClearText();
	if ( m_pTextScore )		m_pTextScore->ClearText();
}