#include "StdAfx.h"
#include "CWRankingDisplaySlotSelf.h"
#include "../Lib_Engine/DxCommon/DxFontMan.h"
#include "../Lib_Engine/DxCommon/DxClubMan.h"
#include "BasicLineBox.h"
#include "BasicTextBox.h"
#include "BasicTextBoxEx.h"
#include "GameTextControl.h"
#include "UITextControl.h"
#include "GLGaeaClient.h"
#include "InnerInterface.h"


#ifdef _DEBUG
#define new DEBUG_NEW
#endif

CCWRankingDisplaySlotSelf::CCWRankingDisplaySlotSelf ()
: m_pTextRank(NULL)
, m_pTextName(NULL)
, m_pTextScore(NULL)
, m_pIconGuild(NULL)
{
	memset( m_pIconSchool, 0, sizeof ( CUIControl* ) * CW_MAX_SCHOOL );
	memset( m_pIconClass, 0, sizeof( CUIControl* ) * CW_MAX_CLASS );
}

CCWRankingDisplaySlotSelf::~CCWRankingDisplaySlotSelf ()
{
}

void CCWRankingDisplaySlotSelf::CreateSubControl ()
{
	CD3DFontPar* pFont8 = DxFontMan::GetInstance().LoadDxFont ( _DEFAULT_FONT, 8, _DEFAULT_FONT_SHADOW_FLAG );
	CD3DFontPar* pFont9 = DxFontMan::GetInstance().LoadDxFont ( _DEFAULT_FONT, 9, _DEFAULT_FONT_SHADOW_FLAG );
	int	nTextAlign = TEXT_ALIGN_CENTER_X;

	m_pLineBox = new CBasicLineBox;
	m_pLineBox->CreateSub ( this, "BASIC_LINE_BOX_QUEST_LIST", UI_FLAG_XSIZE | UI_FLAG_YSIZE );
	m_pLineBox->CreateBaseBoxQuestList ( "CW_RANKING_DISPLAY_SLOT_BASE_LINEBOX_SELF" );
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
	m_pTextRank->CreateSub ( this, "CW_RANKING_DISPLAY_SLOT_TEXT_BASE_RANK_SELF" );
	m_pTextRank->SetFont ( pFont8 );
	m_pTextRank->SetTextAlign ( TEXT_ALIGN_LEFT | TEXT_ALIGN_CENTER_Y );
	m_pTextRank->SetText( "", NS_UITEXTCOLOR::WHITE );
	RegisterControl ( m_pTextRank );

	m_pTextName = new CBasicTextBox;
	m_pTextName->CreateSub ( this, "CW_RANKING_DISPLAY_SLOT_TEXT_BASE_NAME_SELF" );
	m_pTextName->SetFont ( pFont8 );
	m_pTextName->SetTextAlign ( TEXT_ALIGN_LEFT | TEXT_ALIGN_CENTER_Y );
	m_pTextName->SetText( "", NS_UITEXTCOLOR::WHITE );
	RegisterControl ( m_pTextName );

	m_pTextScore = new CBasicTextBox;
	m_pTextScore->CreateSub ( this, "CW_RANKING_DISPLAY_SLOT_TEXT_BASE_SCORE_SELF" );
	m_pTextScore->SetFont ( pFont8 );
	m_pTextScore->SetTextAlign ( TEXT_ALIGN_LEFT | TEXT_ALIGN_CENTER_Y );
	m_pTextScore->SetText( "", NS_UITEXTCOLOR::WHITE );
	RegisterControl ( m_pTextScore );

	m_pIconGuild = new CUIControl;
	m_pIconGuild->CreateSub(this, "CW_RANKING_DISPLAY_SLOT_IMAGE_GUILD_SELF", UI_FLAG_DEFAULT);
	RegisterControl(m_pIconGuild);
	//m_pIconGuild->SetUseRender(TRUE);
}

CUIControl*	CCWRankingDisplaySlotSelf::CreateControl ( char* szControl )
{
	CUIControl* pControl = new CUIControl;
	pControl->CreateSub ( this, szControl );
	RegisterControl ( pControl );
	return pControl;
}

CUIControl*	CCWRankingDisplaySlotSelf::CreateControl ( const char* szControl, WORD wAlignFlag )
{
	CUIControl* pControl = new CUIControl;
	pControl->CreateSub ( this, szControl, wAlignFlag );
	RegisterControl ( pControl );
	return pControl;
}

void CCWRankingDisplaySlotSelf::ResetData()
{
	m_sCwRanking = SCW_RANKING();

	if ( m_pTextRank )		m_pTextRank->ClearText();
	if ( m_pTextName )		m_pTextName->ClearText();
	if ( m_pTextScore )		m_pTextScore->ClearText();

	if ( m_pIconGuild )		m_pIconGuild->SetVisibleSingle(FALSE);

	for (int i = 0; i < CW_MAX_SCHOOL; i++ )
		m_pIconSchool[i]->SetVisibleSingle(FALSE);

	for (int i = 0; i < CW_MAX_CLASS; i++)
		m_pIconClass[i]->SetVisibleSingle(FALSE);
}
void CCWRankingDisplaySlotSelf::HideData()
{
	for( int i = 0 ; i < CW_MAX_SCHOOL ; i++ )
		m_pIconSchool[i]->SetVisibleSingle(FALSE);

	for( int i = 0 ; i < CW_MAX_CLASS ; i++ )
		m_pIconClass[i]->SetVisibleSingle(FALSE);
}

HRESULT CCWRankingDisplaySlotSelf::Render(LPDIRECT3DDEVICEQ pd3dDevice)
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

	BOOL bGuild = m_sCwRanking.wGuNum ? TRUE : FALSE;
	if (bGuild && m_sCwRanking.wGuNum > 0)
	{
		m_pIconGuild->SetVisibleSingle(TRUE);
		const int nSERVER					= GLGaeaClient::GetInstance().GetCharacter()->m_dwServerID;
		const DxClubMan::DXDATA& sMarkData	= DxClubMan::GetInstance().GetClubData(pd3dDevice, nSERVER, m_sCwRanking.wGuNum, m_sCwRanking.wGuMarkVer );

		m_pIconGuild->SetTexturePos(0, sMarkData.vTex_1_LU);
		m_pIconGuild->SetTexturePos(1, sMarkData.vTex_2_RU);
		m_pIconGuild->SetTexturePos(3, sMarkData.vTex_3_LD);
		m_pIconGuild->SetTexturePos(2, sMarkData.vTex_4_RD);

		m_pIconGuild->SetTexture(sMarkData.pddsTexture);
		m_pIconGuild->Render(pd3dDevice);

	}

	return hr;
}

void CCWRankingDisplaySlotSelf::Init( SCW_RANKING sCwRanking, int nRank, std::string strName, DWORD dwCharID, int nChaClass, WORD wSchool, WORD wKill, WORD wDeath , WORD wResu )
{
	ResetData();

	m_sCwRanking = sCwRanking;

	CString strText;

	if ( m_pTextRank )
	{
		strText.Format( "%d",nRank );
		m_pTextRank->AddText( strText.GetString(), NS_UITEXTCOLOR::WHITE );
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

	m_pIconSchool[wSchool]->SetVisibleSingle(TRUE);

	m_pIconClass[nChaClass]->SetVisibleSingle(TRUE);
}