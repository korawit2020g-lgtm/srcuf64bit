#include "StdAfx.h"
#include "./PVPEmperiumCrystalHolder.h"

#include "./BasicProgressBar.h"
#include "./InnerInterface.h"
#include "../../Lib_Client/G-Logic/GLGaeaClient.h"
#include "../../Lib_Client/G-Logic/GLPVPEmperiumClient.h"

#include "../../Lib_Engine/DxCommon/DxClubMan.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

CPVPEmperiumCrystalHolder::CPVPEmperiumCrystalHolder ()
	: m_pEmperiumOwner(NULL)
	, m_pEmperiumStatus(NULL)
	, m_pEmperiumHolder(NULL)
{
}

CPVPEmperiumCrystalHolder::~CPVPEmperiumCrystalHolder ()
{
}

void CPVPEmperiumCrystalHolder::CreateSubControl ()
{
	m_pEmperiumStatus = new CBasicProgressBar;
	m_pEmperiumStatus->CreateSub ( this, "EMPERIUM_CRYSTAL_HOLDER_IMAGE" );
	m_pEmperiumStatus->CreateOverImage ( "EMPERIUM_CRYSTAL_HOLDER_IMAGE_OVER" );
	m_pEmperiumStatus->SetType( CBasicProgressBar::VERTICAL );
	m_pEmperiumStatus->SetPercent( 0.0f );
	RegisterControl ( m_pEmperiumStatus );

	m_pEmperiumOwner = new CUIControl;
	m_pEmperiumOwner->CreateSub ( this, "EMPERIUM_CRYSTAL_HOLDER_IMAGE_OWNER" );
	m_pEmperiumOwner->SetVisibleSingle( FALSE );
	RegisterControl ( m_pEmperiumOwner );

	m_pEmperiumHolder = new CUIControl;
	m_pEmperiumHolder->CreateSub ( this, "EMPERIUM_CRYSTAL_HOLDER_IMAGE_GUILD", UI_FLAG_XSIZE | UI_FLAG_YSIZE );
	m_pEmperiumHolder->SetUseRender(TRUE);
	m_pEmperiumHolder->SetVisibleSingle( TRUE );
	RegisterControl ( m_pEmperiumHolder );
}

void CPVPEmperiumCrystalHolder::UpdateInfo( WORD wOwner, float fDamage )
{
	if ( m_pEmperiumStatus )
		m_pEmperiumStatus->SetPercent( 0.0f );

	if ( m_pEmperiumOwner )
		m_pEmperiumOwner->SetVisibleSingle( FALSE );


	if ( wOwner != 0)
	{
		if ( m_pEmperiumOwner )
			m_pEmperiumOwner->SetVisibleSingle( TRUE );
	}

	float fpercent = fDamage;
	if ( m_pEmperiumStatus && fpercent > 0.0f )
		m_pEmperiumStatus->SetPercent( fpercent / 100.0f );
}

HRESULT CPVPEmperiumCrystalHolder::Render ( LPDIRECT3DDEVICEQ pd3dDevice )
{
	GASSERT( pd3dDevice );

	if ( !IsVisible () )											return S_OK;
	HRESULT hr = S_OK;

	m_pEmperiumHolder->SetVisibleSingle ( FALSE );
	{
		hr = CUIGroup::Render ( pd3dDevice );
		if( FAILED ( hr ) ) return hr;
	}

	int nID = static_cast<int>( GLPVPEmperiumClient::GetInstance().m_dwEmperiumGuiID );
	int nServer = static_cast<int>(GLGaeaClient::GetInstance().GetCharacter()->m_dwServerID);
	DWORD dwVer = GLPVPEmperiumClient::GetInstance().m_dwEmperiumGuiIDMarkVer;

	const DxClubMan::DXDATA& sMarkData = DxClubMan::GetInstance().GetClubData ( pd3dDevice, nServer, nID, dwVer );

	m_pEmperiumHolder->SetTexturePos ( 0, sMarkData.vTex_1_LU );
	m_pEmperiumHolder->SetTexturePos ( 1, sMarkData.vTex_2_RU );
	m_pEmperiumHolder->SetTexturePos ( 3, sMarkData.vTex_3_LD );
	m_pEmperiumHolder->SetTexturePos ( 2, sMarkData.vTex_4_RD );

	m_pEmperiumHolder->SetVisibleSingle ( TRUE );

	//	만들어야함
	m_pEmperiumHolder->SetTexture ( sMarkData.pddsTexture );
	{
		hr = m_pEmperiumHolder->Render ( pd3dDevice );
		if( FAILED ( hr ) ) return hr;
	}

	return S_OK;
}