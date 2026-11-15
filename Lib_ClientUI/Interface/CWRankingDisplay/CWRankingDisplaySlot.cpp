#include "StdAfx.h"
#include "CWRankingDisplaySlot.h"
#include "GameTextControl.h"
#include "UITextControl.h"
#include "GLGaeaClient.h"
#include "InnerInterface.h"
#include "ModalWindow.h"
#include "ModalCallerID.h"

#include "../Lib_Engine/DxCommon/DxFontMan.h"
#include "../Lib_Engine/DxCommon/DxClubMan.h"
#include "BasicTextBoxEx.h"
#include "BasicTextBox.h"
#include "BasicLineBox.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

CCWRankingDisplaySlot::CCWRankingDisplaySlot ()
:	m_pTextRank ( NULL )
,	m_pTextName	( NULL )
,	m_pTextScore ( NULL )
{
	memset( m_pIconSchool, 0, sizeof ( CUIControl* ) * CW_MAX_SCHOOL );
	memset( m_pIconClass, 0, sizeof( CUIControl* ) * CW_MAX_CLASS );
}

CCWRankingDisplaySlot::~CCWRankingDisplaySlot ()
{
}

void CCWRankingDisplaySlot::CreateSubControl ()
{
	CD3DFontPar* pFont8 = DxFontMan::GetInstance().LoadDxFont ( _DEFAULT_FONT, 8, _DEFAULT_FONT_SHADOW_FLAG );
	CD3DFontPar* pFont9 = DxFontMan::GetInstance().LoadDxFont ( _DEFAULT_FONT, 9, _DEFAULT_FONT_SHADOW_FLAG );
	int	nTextAlign = TEXT_ALIGN_CENTER_X;

	m_pLineBox = new CBasicLineBox;
	m_pLineBox->CreateSub ( this, "BASIC_LINE_BOX_QUEST_LIST", UI_FLAG_XSIZE | UI_FLAG_YSIZE );
	m_pLineBox->CreateBaseBoxQuestList ( "CW_RANKING_DISPLAY_SLOT_BASE_LINEBOX" );
	RegisterControl ( m_pLineBox );

	CString strSchoolMark[CW_MAX_SCHOOL] = 
	{
		"CW_RANKING_DISPLAY_SLOT_IMAGE_SCHOOL0",
		"CW_RANKING_DISPLAY_SLOT_IMAGE_SCHOOL1",
		"CW_RANKING_DISPLAY_SLOT_IMAGE_SCHOOL2"
	};

	for ( int i = 0; i < CW_MAX_SCHOOL; ++i )
	{
		m_pIconSchool[i] = CreateControl ( strSchoolMark[i].GetString(), nTextAlign );
		m_pIconSchool[i]->SetVisibleSingle ( FALSE );
	}
	
	std::string strClassIcon[CW_MAX_CLASS] = 
	{
		"CW_RANKING_DISPLAY_BRAWLER_MALE",
		"CW_RANKING_DISPLAY_SWORDMAN_MALE",
		"CW_RANKING_DISPLAY_ARCHER_FEMALE",
		"CW_RANKING_DISPLAY_SHAMAN_FEMALE",
		"CW_RANKING_DISPLAY_EXTREME_MALE",
		"CW_RANKING_DISPLAY_EXTREME_FEMALE",
		"CW_RANKING_DISPLAY_BRAWLER_FEMALE",
		"CW_RANKING_DISPLAY_SWORDMAN_FEMALE",
		"CW_RANKING_DISPLAY_ARCHER_MALE",
		"CW_RANKING_DISPLAY_SHAMAN_MALE",
		"CW_RANKING_DISPLAY_GUNNER_MALE",
		"CW_RANKING_DISPLAY_GUNNER_FEMALE",
	};

	for( int i = 0; i < CW_MAX_CLASS; ++i )
	{
		m_pIconClass[i] = new CUIControl;
		m_pIconClass[i]->CreateSub ( this, strClassIcon[i].c_str() );	
		m_pIconClass[i]->SetVisibleSingle ( FALSE );
		RegisterControl ( m_pIconClass[i] );
	}


	m_pTextRank = new CBasicTextBox;
	m_pTextRank->CreateSub ( this, "CW_RANKING_DISPLAY_SLOT_TEXT_BASE_RANK" );
	m_pTextRank->SetFont ( pFont8 );
	m_pTextRank->SetTextAlign ( TEXT_ALIGN_LEFT | TEXT_ALIGN_CENTER_Y );
	m_pTextRank->SetText( "", NS_UITEXTCOLOR::WHITE );
	RegisterControl ( m_pTextRank );

	m_pTextName = new CBasicTextBox;
	m_pTextName->CreateSub ( this, "CW_RANKING_DISPLAY_SLOT_TEXT_BASE_NAME" );
	m_pTextName->SetFont ( pFont8 );
	m_pTextName->SetTextAlign ( TEXT_ALIGN_LEFT | TEXT_ALIGN_CENTER_Y );
	m_pTextName->SetText( "", NS_UITEXTCOLOR::WHITE );
	RegisterControl ( m_pTextName );

	m_pTextScore = new CBasicTextBox;
	m_pTextScore->CreateSub ( this, "CW_RANKING_DISPLAY_SLOT_TEXT_BASE_SCORE" );
	m_pTextScore->SetFont ( pFont8 );
	m_pTextScore->SetTextAlign ( TEXT_ALIGN_CENTER_X | TEXT_ALIGN_CENTER_Y );
	m_pTextScore->SetText( "", NS_UITEXTCOLOR::WHITE );
	RegisterControl ( m_pTextScore );

	m_pIconGuild = new CUIControl;
	m_pIconGuild->CreateSub(this, "CW_RANKING_DISPLAY_SLOT_IMAGE_GUILD", UI_FLAG_DEFAULT);
	RegisterControl(m_pIconGuild);
	m_pIconGuild->SetUseRender(TRUE);


	CreateUILineBoxOuterBlank("CW_RANKING_DISPLAY_LINE_RANK");
	CreateUILineBoxOuterBlank("CW_RANKING_DISPLAY_LINE_BADGE");
	CreateUILineBoxOuterBlank("CW_RANKING_DISPLAY_LINE_NAME");
	CreateUILineBoxOuterBlank("CW_RANKING_DISPLAY_LINE_SCORE");

}

CBasicLineBox* CCWRankingDisplaySlot::CreateUILineBoxOuterBlank( char* szBaseControl )
{
	CBasicLineBox* pLineBox = new CBasicLineBox;
	pLineBox->CreateSub ( this, "BASIC_LINE_BOX_BODY_OUTER_BLANK", UI_FLAG_XSIZE | UI_FLAG_YSIZE );
	pLineBox->CreateBaseBoxOuterBlank ( szBaseControl );
	RegisterControl ( pLineBox );
	return pLineBox;
}

HRESULT CCWRankingDisplaySlot::Render(LPDIRECT3DDEVICEQ pd3dDevice)
{
	if (!CInnerInterface::GetInstance().IsVisibleGroup(CW_RANKING_DISPLAY))
	{
		m_pIconGuild->SetVisibleSingle(FALSE);
		return CUIGroup::Render(pd3dDevice);
	}

	HRESULT hr = S_OK;

	m_pIconGuild->SetVisibleSingle(FALSE);

	{
		hr = CUIGroup::Render(pd3dDevice);
		if (FAILED(hr)) return hr;
	}

	GLCLUB& sCLUB = GLGaeaClient::GetInstance().GetCharacter ()->m_sCLUB;

	BOOL bGuild = m_sCwRanking.wGuNum ? TRUE : FALSE;
	if (bGuild && m_sCwRanking.wGuNum > 0)
	{
		m_pIconGuild->SetVisibleSingle(TRUE);
		const int nSERVER					= GLGaeaClient::GetInstance().GetCharacter()->m_dwServerID;
		const DxClubMan::DXDATA& sMarkData	= DxClubMan::GetInstance().GetClubData(pd3dDevice, nSERVER, m_sCwRanking.wGuNum, m_sCwRanking.wGuMarkVer);

		m_pIconGuild->SetTexturePos(0, sMarkData.vTex_1_LU);
		m_pIconGuild->SetTexturePos(1, sMarkData.vTex_2_RU);
		m_pIconGuild->SetTexturePos(3, sMarkData.vTex_3_LD);
		m_pIconGuild->SetTexturePos(2, sMarkData.vTex_4_RD);

		m_pIconGuild->SetTexture(sMarkData.pddsTexture);
		m_pIconGuild->Render(pd3dDevice);

	}

	return hr;
}

CUIControl*	CCWRankingDisplaySlot::CreateControl ( char* szControl )
{
	CUIControl* pControl = new CUIControl;
	pControl->CreateSub ( this, szControl );
	RegisterControl ( pControl );
	return pControl;
}

CUIControl*	CCWRankingDisplaySlot::CreateControl ( const char* szControl, WORD wAlignFlag )
{
	CUIControl* pControl = new CUIControl;
	pControl->CreateSub ( this, szControl, wAlignFlag );
	RegisterControl ( pControl );
	return pControl;
}

CBasicTextBoxEx* CCWRankingDisplaySlot::CreateStaticControl ( char* szControlKeyword, CD3DFontPar* pFont, D3DCOLOR dwColor, int nAlign )
{
	CBasicTextBoxEx* pStaticText = new CBasicTextBoxEx;
	pStaticText->CreateSub ( this, szControlKeyword );
	pStaticText->SetFont ( pFont );
	pStaticText->SetTextAlign ( nAlign );
	RegisterControl ( pStaticText );
	return pStaticText;
}

void CCWRankingDisplaySlot::Update ( int x, int y, BYTE LB, BYTE MB, BYTE RB, int nScroll, float fElapsedTime, BOOL bFirstControl )
{	
	if ( !IsVisible () ) return ;

	CUIGroup::Update ( x, y, LB, MB, RB, nScroll, fElapsedTime, bFirstControl );
}

void CCWRankingDisplaySlot::ResetData()
{
	m_sCwRanking = SCW_RANKING();

	for( int i = 0 ; i < CW_MAX_SCHOOL ; i++ )
		m_pIconSchool[i]->SetVisibleSingle(FALSE);

	for( int i = 0 ; i < CW_MAX_CLASS ; i++ )
		m_pIconClass[i]->SetVisibleSingle(FALSE);

	m_pTextRank->ClearText();
	m_pTextName->ClearText();
	m_pTextScore->ClearText();

	m_pLineBox->SetVisibleSingle(FALSE);
	
}

void CCWRankingDisplaySlot::HideData()
{
	for( int i = 0 ; i < CW_MAX_SCHOOL ; i++ )
		m_pIconSchool[i]->SetVisibleSingle(FALSE);

	for( int i = 0 ; i < CW_MAX_CLASS ; i++ )
		m_pIconClass[i]->SetVisibleSingle(FALSE);

}

void CCWRankingDisplaySlot::Init( SCW_RANKING sCwRanking, int nIndex, std::string strName, WORD dwCharID, WORD wSchool, int nClass, WORD wKill, WORD wDeath, WORD wResu )
{
	ResetData();

	m_sCwRanking = sCwRanking;

	CString strText;

	if ( m_pTextRank )
	{
		strText.Format( "%d", nIndex );
		m_pTextRank->AddText( strText, NS_UITEXTCOLOR::WHITE );
	}

	if ( m_pTextName )
	{
		m_pTextName->AddText( strName.c_str(), NS_UITEXTCOLOR::WHITE );
	}

	if ( m_pTextScore )
	{
		CBasicTextBox::MULTITEXT ml_Text;
		ml_Text.strText[1].Format("%d ", wKill);
		ml_Text.dwColor[1] = NS_UITEXTCOLOR::PALEGREEN;
		ml_Text.strText[2] = ": ";
		ml_Text.dwColor[2] = NS_UITEXTCOLOR::LIGHTSKYBLUE;
		ml_Text.strText[3].Format("%d ", wDeath);
		ml_Text.dwColor[3] = NS_UITEXTCOLOR::RED;
		ml_Text.strText[4] = ": ";
		ml_Text.dwColor[4] = NS_UITEXTCOLOR::LIGHTSKYBLUE;
		ml_Text.strText[5].Format("%d ", wResu);
		ml_Text.dwColor[5] = NS_UITEXTCOLOR::YELLOW;

		m_pTextScore->AddMultiText(ml_Text);
	}

	m_pIconClass[nClass]->SetVisibleSingle( TRUE );
	m_pIconSchool[wSchool]->SetVisibleSingle ( TRUE );

	m_pLineBox->SetVisibleSingle(TRUE);
}