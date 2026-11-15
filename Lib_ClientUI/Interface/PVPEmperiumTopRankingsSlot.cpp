#include "StdAfx.h"
#include "./PVPEmperiumTopRankingsSlot.h"

#include "./BasicLineBox.h"
#include "./BasicTextBox.h"
#include "./GameTextControl.h"
#include "./UITextControl.h"

#include "./InnerInterface.h"

#include "../../Lib_Engine/DxCommon/DxFontMan.h"
#include "../../Lib_Engine/DxCommon/DxClubMan.h"

#include "../../Lib_Client/DxGlobalStage.h"
#include "../../Lib_Client/G-Logic/GLGaeaClient.h"
#include "../../Lib_Client/G-Logic/GLPVPEmperiumDefine.h"


#ifdef _DEBUG
#define new DEBUG_NEW
#endif

CPVPEmperiumTopRankingsSlot::CPVPEmperiumTopRankingsSlot ()
	: m_pTextRank(NULL)
	, m_pTextName(NULL)
	, m_pGuildImage(NULL)
	, m_dwClubID(EMPERIUM_CLUB_ID_NULL)
	, m_dwClubMarkVer(0)
{
	for( int i=0; i<EMPERIUM_SCHOOL_SIZE; ++i )
		m_pSchoolImage[i] = NULL;

	for( int i=0; i<GLCI_NUM_8CLASS; ++i )
		m_pClassImage[i] = NULL;
}

CPVPEmperiumTopRankingsSlot::~CPVPEmperiumTopRankingsSlot ()
{
}

void CPVPEmperiumTopRankingsSlot::CreateSubControl ()
{
	CD3DFontPar* pFont8 = DxFontMan::GetInstance().LoadDxFont ( _DEFAULT_FONT, 8, _DEFAULT_FONT_FLAG );

	m_pTextRank = new CBasicTextBox;
	m_pTextRank->CreateSub ( this, "WOE_RESULT_TEXT_BASE_RANK" );
	m_pTextRank->SetFont ( pFont8 );
	m_pTextRank->SetTextAlign ( TEXT_ALIGN_CENTER_X | TEXT_ALIGN_CENTER_Y );
	m_pTextRank->SetText( "--", NS_UITEXTCOLOR::WHITE );
	RegisterControl ( m_pTextRank );

	m_pTextName = new CBasicTextBox;
	m_pTextName->CreateSub ( this, "WOE_RESULT_TEXT_BASE_NAME" );
	m_pTextName->SetFont ( pFont8 );
	m_pTextName->SetTextAlign ( TEXT_ALIGN_CENTER_X | TEXT_ALIGN_CENTER_Y );
	m_pTextName->SetText( "--", NS_UITEXTCOLOR::WHITE );
	RegisterControl ( m_pTextName );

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
	m_pGuildImage->SetUseRender( TRUE );
	RegisterControl ( m_pGuildImage );
}

void CPVPEmperiumTopRankingsSlot::ResetData()
{
	if ( m_pTextRank )		m_pTextRank->ClearText();
	if ( m_pTextName )		m_pTextName->ClearText();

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

	m_dwClubID = EMPERIUM_CLUB_ID_NULL;
	m_dwClubMarkVer = 0;
}

void CPVPEmperiumTopRankingsSlot::SetData( EMPERIUM_PLAYER_DATA* pData )
{
	ResetData();

	if ( !pData )	return;

	CString strText;

	if ( m_pTextRank )
	{
		strText.Format( "%u", pData->wRankAll );
		m_pTextRank->AddText( strText.GetString(), NS_UITEXTCOLOR::WHITE );
	}

	if ( m_pTextName )
	{
		strText.Format( "%s", pData->szInfoCharName );
		m_pTextName->AddText( strText.GetString(), NS_UITEXTCOLOR::WHITE );
	}

	if ( pData->wInfoSchool <EMPERIUM_SCHOOL_SIZE )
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

HRESULT CPVPEmperiumTopRankingsSlot::Render(LPDIRECT3DDEVICEQ pd3dDevice)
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

		m_pGuildImage->SetVisibleSingle(TRUE);
	}
	else
	{
		m_pGuildImage->SetVisibleSingle ( FALSE );
	}

	return hr;
}