#include "StdAfx.h"
#include "./PVPEmperiumRankingPageSlot.h"

#include "./BasicTextBox.h"
#include "./GameTextControl.h"
#include "./UITextControl.h"

#include "./InnerInterface.h"

#include "../../Lib_Engine/DxCommon/DxFontMan.h"
#include "../../Lib_Engine/DxCommon/DxClubMan.h"
#include "../../Lib_Client/DxGlobalStage.h"
#include "../../Lib_Client/G-Logic/GLPVPEmperiumDefine.h"
#include "../../Lib_Client/G-Logic/GLGaeaClient.h"


#ifdef _DEBUG
#define new DEBUG_NEW
#endif

CPVPEmperiumRankingPageSlot::CPVPEmperiumRankingPageSlot ()
	: m_pTextRank(NULL)
	, m_pTextName(NULL)
	, m_pTextDamage(NULL)
	, m_pTextHeal(NULL)
	, m_pTextKill(NULL)
	, m_pTextDeath(NULL)
	, m_pTextResu(NULL)
	, m_pTextScore(NULL)
	, m_pTextPoint(NULL)
	, m_bSelf(FALSE)
	, m_pGuildImage(NULL)
	, m_dwClubID(EMPERIUM_CLUB_ID_NULL)
	, m_dwClubMarkVer(0)
{
	for( int i=0; i<EMPERIUM_SCHOOL_SIZE; ++i )
		m_pSchoolImage[i] = NULL;

	for( int i=0; i<GLCI_NUM_8CLASS; ++i )
		m_pClassImage[i] = NULL;
}

CPVPEmperiumRankingPageSlot::~CPVPEmperiumRankingPageSlot ()
{
}

void CPVPEmperiumRankingPageSlot::CreateSubControl( BOOL bSelf )
{
	m_bSelf = bSelf;

	CD3DFontPar* pFont8 = DxFontMan::GetInstance().LoadDxFont ( _DEFAULT_FONT, 8, _DEFAULT_FONT_SHADOW_FLAG );

	DWORD dwTextColor = NS_UITEXTCOLOR::WHITE;
	if ( m_bSelf )	dwTextColor = NS_UITEXTCOLOR::GREENYELLOW;

	m_pTextRank = new CBasicTextBox;
	m_pTextRank->CreateSub ( this, "WOE_RESULT_TEXT_BASE_RANK" );
	m_pTextRank->SetFont ( pFont8 );
	m_pTextRank->SetTextAlign ( TEXT_ALIGN_CENTER_X | TEXT_ALIGN_CENTER_Y );
	m_pTextRank->SetText( "--", dwTextColor );
	RegisterControl ( m_pTextRank );

	m_pTextName = new CBasicTextBox;
	m_pTextName->CreateSub ( this, "WOE_RESULT_TEXT_BASE_NAME" );
	m_pTextName->SetFont ( pFont8 );
	m_pTextName->SetTextAlign ( TEXT_ALIGN_CENTER_X | TEXT_ALIGN_CENTER_Y );
	m_pTextName->SetText( "--", dwTextColor );
	RegisterControl ( m_pTextName );

	m_pTextDamage = new CBasicTextBox;
	m_pTextDamage->CreateSub ( this, "WOE_RESULT_TEXT_BASE_DAMAGE" );
	m_pTextDamage->SetFont ( pFont8 );
	m_pTextDamage->SetTextAlign ( TEXT_ALIGN_CENTER_X | TEXT_ALIGN_CENTER_Y );
	m_pTextDamage->SetText( "--", dwTextColor );
	RegisterControl ( m_pTextDamage );

	m_pTextHeal = new CBasicTextBox;
	m_pTextHeal->CreateSub ( this, "WOE_RESULT_TEXT_BASE_HEAL" );
	m_pTextHeal->SetFont ( pFont8 );
	m_pTextHeal->SetTextAlign ( TEXT_ALIGN_CENTER_X | TEXT_ALIGN_CENTER_Y );
	m_pTextHeal->SetText( "--", dwTextColor );
	RegisterControl ( m_pTextHeal );

	m_pTextKill = new CBasicTextBox;
	m_pTextKill->CreateSub ( this, "WOE_RESULT_TEXT_BASE_KILL" );
	m_pTextKill->SetFont ( pFont8 );
	m_pTextKill->SetTextAlign ( TEXT_ALIGN_CENTER_X | TEXT_ALIGN_CENTER_Y );
	m_pTextKill->SetText( "--", dwTextColor );
	RegisterControl ( m_pTextKill );

	m_pTextDeath = new CBasicTextBox;
	m_pTextDeath->CreateSub ( this, "WOE_RESULT_TEXT_BASE_DEATH" );
	m_pTextDeath->SetFont ( pFont8 );
	m_pTextDeath->SetTextAlign ( TEXT_ALIGN_CENTER_X | TEXT_ALIGN_CENTER_Y );
	m_pTextDeath->SetText( "--", dwTextColor );
	RegisterControl ( m_pTextDeath );

	m_pTextResu = new CBasicTextBox;
	m_pTextResu->CreateSub ( this, "WOE_RESULT_TEXT_BASE_REBIRTH" );
	m_pTextResu->SetFont ( pFont8 );
	m_pTextResu->SetTextAlign ( TEXT_ALIGN_CENTER_X | TEXT_ALIGN_CENTER_Y );
	m_pTextResu->SetText( "--", dwTextColor );
	RegisterControl ( m_pTextResu );

	m_pTextScore = new CBasicTextBox;
	m_pTextScore->CreateSub ( this, "WOE_RESULT_TEXT_BASE_SCORE" );
	m_pTextScore->SetFont ( pFont8 );
	m_pTextScore->SetTextAlign ( TEXT_ALIGN_CENTER_X | TEXT_ALIGN_CENTER_Y );
	m_pTextScore->SetText( "--", dwTextColor );
	RegisterControl ( m_pTextScore );

	m_pTextPoint = new CBasicTextBox;
	m_pTextPoint->CreateSub ( this, "WOE_RESULT_TEXT_BASE_CONTRIBUTION" );
	m_pTextPoint->SetFont ( pFont8 );
	m_pTextPoint->SetTextAlign ( TEXT_ALIGN_CENTER_X | TEXT_ALIGN_CENTER_Y );
	m_pTextPoint->SetText( "--", dwTextColor );
	RegisterControl ( m_pTextPoint );

	std::string strschool_image[EMPERIUM_SCHOOL_SIZE] = 
	{
		"WOE_RESULT_RANKSLOT_IMAGE_SCHOOL0",
		"WOE_RESULT_RANKSLOT_IMAGE_SCHOOL1",
		"WOE_RESULT_RANKSLOT_IMAGE_SCHOOL2",
	};

	std::string strclass_image[GLCI_NUM_8CLASS] = 
	{
		"WOE_RESULT_RANKSLOT_IMAGE_BRAWLER_MALE",
		"WOE_RESULT_RANKSLOT_IMAGE_SWORDMAN_MALE",
		"WOE_RESULT_RANKSLOT_IMAGE_ARCHER_FEMALE",
		"WOE_RESULT_RANKSLOT_IMAGE_SHAMAN_FEMALE",
		"WOE_RESULT_RANKSLOT_IMAGE_EXTREME_MALE",
		"WOE_RESULT_RANKSLOT_IMAGE_EXTREME_FEMALE",
		"WOE_RESULT_RANKSLOT_IMAGE_BRAWLER_FEMALE",
		"WOE_RESULT_RANKSLOT_IMAGE_SWORDMAN_FEMALE",
		"WOE_RESULT_RANKSLOT_IMAGE_ARCHER_MALE",
		"WOE_RESULT_RANKSLOT_IMAGE_SHAMAN_MALE",
		"WOE_RESULT_RANKSLOT_IMAGE_SCIENTIST_MALE",
		"WOE_RESULT_RANKSLOT_IMAGE_SCIENTIST_FEMALE",
		"WOE_RESULT_RANKSLOT_IMAGE_ASSASSIN_MALE",
		"WOE_RESULT_RANKSLOT_IMAGE_ASSASSIN_FEMALE",
		"WOE_RESULT_RANKSLOT_IMAGE_TRICKER_MALE",
		"WOE_RESULT_RANKSLOT_IMAGE_TRICKER_FEMALE",
	};

	for( int i=0; i<EMPERIUM_SCHOOL_SIZE; ++i )
	{
		m_pSchoolImage[i] = new CUIControl;
		m_pSchoolImage[i]->CreateSub ( this, strschool_image[i].c_str(), UI_FLAG_XSIZE | UI_FLAG_YSIZE );
		m_pSchoolImage[i]->SetVisibleSingle( FALSE );
		RegisterControl ( m_pSchoolImage[i] );
	}

	for( int i=0; i<GLCI_NUM_8CLASS; ++i )
	{
		m_pClassImage[i] = new CUIControl;
		m_pClassImage[i]->CreateSub ( this, strclass_image[i].c_str(), UI_FLAG_XSIZE | UI_FLAG_YSIZE );
		m_pClassImage[i]->SetVisibleSingle( FALSE );
		RegisterControl ( m_pClassImage[i] );
	}


	m_pGuildImage = new CUIControl;
	m_pGuildImage->CreateSub ( this, "WOE_RESULT_RANK_IMAGE_GUILD", UI_FLAG_XSIZE | UI_FLAG_YSIZE, WOE_RESULT_RANK_GUILD );
	//m_pGuildImage->SetVisibleSingle(FALSE);
	m_pGuildImage->SetUseRender(TRUE);
	RegisterControl ( m_pGuildImage );
}


void CPVPEmperiumRankingPageSlot::ResetData()
{
	if ( m_pTextRank )		m_pTextRank->ClearText();
	if ( m_pTextName )		m_pTextName->ClearText();
	if ( m_pTextDamage )	m_pTextDamage->ClearText();
	if ( m_pTextHeal )		m_pTextHeal->ClearText();
	if ( m_pTextKill )		m_pTextKill->ClearText();
	if ( m_pTextDeath )		m_pTextDeath->ClearText();
	if ( m_pTextResu )		m_pTextResu->ClearText();
	if ( m_pTextScore )		m_pTextScore->ClearText();
	if ( m_pTextPoint )		m_pTextPoint->ClearText();

	for( int i=0; i<EMPERIUM_SCHOOL_SIZE; ++i )
	{
		if ( m_pSchoolImage[i] )
			m_pSchoolImage[i]->SetVisibleSingle( FALSE );
	}

	for( int i=0; i<GLCI_NUM_8CLASS; ++i )
	{
		if ( m_pClassImage[i] )
			m_pClassImage[i]->SetVisibleSingle( FALSE );
	}

	//if ( m_pGuildImage )
	//	m_pGuildImage->SetVisibleSingle( FALSE );

	m_dwClubID = EMPERIUM_CLUB_ID_NULL;
	m_dwClubMarkVer = 0;
}

void CPVPEmperiumRankingPageSlot::SetData( EMPERIUM_PLAYER_DATA* pData, BOOL bTotal )
{
	ResetData();

	if ( !pData )	return;

	CString strText;

	DWORD dwTextColor = NS_UITEXTCOLOR::WHITE;

	if ( m_bSelf )	dwTextColor = NS_UITEXTCOLOR::GREENYELLOW;

	if ( m_pTextRank )
	{
		WORD wRankNum = (bTotal)? pData->wRankAll:pData->wRankSchool;
		strText.Format( "%u", wRankNum );
		m_pTextRank->AddText( strText.GetString(), dwTextColor );
	}

	if ( m_pTextName )
	{
		strText.Format( "%s", pData->szInfoCharName );
		m_pTextName->AddText( strText.GetString(), dwTextColor );
	}

	if ( m_pTextDamage )
	{
		strText.Format( "%u", pData->dwScoreDamage );
		m_pTextDamage->AddText( strText.GetString(), dwTextColor );
	}

	if ( m_pTextHeal )
	{
		strText.Format( "%u", pData->dwScoreHeal );
		m_pTextHeal->AddText( strText.GetString(), dwTextColor );
	}

	if ( m_pTextKill )
	{
		strText.Format( "%u", pData->wScoreKill );
		m_pTextKill->AddText( strText.GetString(), dwTextColor );
	}

	if ( m_pTextDeath )
	{
		strText.Format( "%u", pData->wScoreDeath );
		m_pTextDeath->AddText( strText.GetString(), dwTextColor );
	}

	if ( m_pTextResu )
	{
		strText.Format( "%u", pData->wScoreResu );
		m_pTextResu->AddText( strText.GetString(), dwTextColor );
	}

	if ( m_pTextScore )
	{
		strText.Format( "%u", pData->dwScoreTotal );
		m_pTextScore->AddText( strText.GetString(), dwTextColor );
	}

	if ( m_pTextPoint )
	{
		strText.Format( "+%u", pData->wRewardPoint );
		m_pTextPoint->AddText( strText.GetString(), dwTextColor );
	}

	if ( pData->wInfoSchool < EMPERIUM_SCHOOL_SIZE )
	{
		if ( m_pSchoolImage[pData->wInfoSchool] )
			m_pSchoolImage[pData->wInfoSchool]->SetVisibleSingle( TRUE );
	}

	if ( pData->wInfoClass < GLCI_NUM_8CLASS )
	{
		if ( m_pClassImage[pData->wInfoClass] )
			m_pClassImage[pData->wInfoClass]->SetVisibleSingle( TRUE );
	}

	m_dwClubID = pData->dwInfoGuiID;
	m_dwClubMarkVer = pData->dwInfoGuiIDMark;
}

HRESULT CPVPEmperiumRankingPageSlot::Render(LPDIRECT3DDEVICEQ pd3dDevice)
{
	GASSERT( pd3dDevice );

	if ( !IsVisible () ) return S_OK;

	HRESULT hr = S_OK;

	m_pGuildImage->SetVisibleSingle ( FALSE );
	{
		hr = CUIGroup::Render ( pd3dDevice );
		if ( FAILED ( hr ) ) return hr;
	}
	m_pGuildImage->SetVisibleSingle ( TRUE );

	if ( m_dwClubID != EMPERIUM_CLUB_ID_NULL )
	{
		const int nSERVER = GLGaeaClient::GetInstance().GetCharacter()->m_dwServerID;
		const DxClubMan::DXDATA& sMarkData = DxClubMan::GetInstance().GetClubData ( pd3dDevice, nSERVER, m_dwClubID, m_dwClubMarkVer );

		m_pGuildImage->SetTexturePos ( 0, sMarkData.vTex_1_LU );
		m_pGuildImage->SetTexturePos ( 1, sMarkData.vTex_2_RU );
		m_pGuildImage->SetTexturePos ( 3, sMarkData.vTex_3_LD );
		m_pGuildImage->SetTexturePos ( 2, sMarkData.vTex_4_RD );

		const UIRECT& rcGlobalPos = m_pGuildImage->GetGlobalPos ();
		m_pGuildImage->SetGlobalPos( UIRECT( ceil(rcGlobalPos.left), ceil(rcGlobalPos.top), ceil(rcGlobalPos.sizeX), ceil(rcGlobalPos.sizeY) ) );

		m_pGuildImage->SetTexture ( sMarkData.pddsTexture );
		hr = m_pGuildImage->Render ( pd3dDevice );
	}
	else
	{
		m_pGuildImage->SetVisibleSingle ( FALSE );
	}

	return hr;
}