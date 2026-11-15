#include "StdAfx.h"
#include "DamageDisplay.h"
#include "DamageDisplayMotion.h"
#include "GLDefine.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

const float	CDamageDisplay::fDEFAULT_SCALE = DamageDisplayMotion::DisplayScale;
const float	CDamageDisplay::fDEFAULT_ACCEL = DamageDisplayMotion::Acceleration;
const float	CDamageDisplay::fMOVING_DELAY = DamageDisplayMotion::MovingDelay;
const float	CDamageDisplay::fDEFAULT_FADETIME = DamageDisplayMotion::Lifetime;
const float	CDamageDisplay::fDEFAULT_VELOCITY = DamageDisplayMotion::Velocity;

CDamageDisplay::CDamageDisplay () :
	m_pd3dDevice ( NULL ),
	m_fScale ( fDEFAULT_SCALE ),
	m_nNumberLength ( 0 ),
	m_pDUMMY ( NULL ),
	m_fVelocity ( fDEFAULT_VELOCITY ),
	m_fAccel ( fDEFAULT_ACCEL ),
	m_fImpactAmplitude ( 0.0f ),
	m_fImpactOffsetX ( 0.0f ),
	m_fImpactOffsetY ( 0.0f ),
	m_pCRITICAL (NULL),
	m_pCRUSHING_BLOW (NULL),
	m_pMISS(NULL),
	m_pMISS_RENDER(NULL),
	m_pCRITICAL_RENDER(NULL),
	m_pCRUSHING_BLOW_RENDER( NULL )
{
	memset ( m_pBLUE, 0, sizeof ( CUIControl* ) * nMAXNUMBER );
	memset ( m_pRED, 0, sizeof ( CUIControl* ) * nMAXNUMBER );
	memset ( m_pCombineArray, 0, sizeof ( CUIControl* ) * nMAXDIGIT );
}

CDamageDisplay::~CDamageDisplay ()
{
}

void CDamageDisplay::CreateSubControl ()
{
	//	BLUE
	CString strNUMBER;
	for ( int i = 0; i < nMAXNUMBER; ++i )
	{
		strNUMBER.Format( "DAMAGE_DISPLAY_NUMBER_BLUE_%d", i );
		m_pBLUE[i] = CreateControl ( strNUMBER.GetString() );
	}
	
	//	RED
	for ( int i = 0; i < nMAXNUMBER; ++i )
	{
		strNUMBER.Format( "DAMAGE_DISPLAY_NUMBER_RED_%d", i );
		m_pRED[i] = CreateControl ( strNUMBER.GetString() );
	}
	
	{	//	문자
		m_pCRITICAL = CreateControl ( "DAMAGE_DISPLAY_CRITICAL" );
		m_pMISS = CreateControl ( "DAMAGE_DISPLAY_MISS" );
		m_pDUMMY = CreateControl ( "DAMAGE_DISPLAY_DUMMY" );
		m_pCRUSHING_BLOW = CreateControl ( "DAMAGE_DISPLAY_CRUSHING_BLOW" );
	}

	{
		for ( int i = 0; i < nMAXDIGIT; ++i )
		{
			m_pCombineArray[i] = CreateControl ( "TRASHCONTROL" );			
		}

		m_pMISS_RENDER = CreateControl ( "TRASHCONTROL" );
		m_pCRITICAL_RENDER = CreateControl ( "TRASHCONTROL" );
		m_pCRUSHING_BLOW_RENDER = CreateControl( "TRASHCONTROL" );
	}
	
	// Explicit lifetime, fully opaque until removal; no engine fade-out.
	SetTransparentOption ( FALSE );
	SetFadeTime ( fDEFAULT_FADETIME );
}

CUIControl*	CDamageDisplay::CreateControl ( const char* szControl )
{
	GASSERT( szControl );

	CUIControl* pControl = new CUIControl;
	pControl->CreateSub ( this, szControl, UI_FLAG_XSIZE_PROPORTION | UI_FLAG_YSIZE_PROPORTION );
	pControl->SetVisibleSingle ( FALSE );
	pControl->SetFadeTime ( fDEFAULT_FADETIME );
	RegisterControl ( pControl );

	return pControl;
}

HRESULT CDamageDisplay::ResetRenderData ()
{
	m_pMISS_RENDER->SetVisibleSingle ( FALSE );	
	m_pCRITICAL_RENDER->SetVisibleSingle ( FALSE );
	m_pCRUSHING_BLOW_RENDER->SetVisibleSingle( FALSE );

	HRESULT hr = S_OK;
	for ( int i = 0; i < nMAXDIGIT; ++i )
	{
		hr = m_pCombineArray[i]->DeleteDeviceObjects ();
		if ( FAILED ( hr ) ) return hr;

		hr = m_pCombineArray[i]->FinalCleanup ();
		if ( FAILED ( hr ) ) return hr;

		m_pCombineArray[i]->SetUseRender( FALSE );
	}

	m_nNumberLength = 0;

	return S_OK;
}

void CDamageDisplay::ConfigureCombatAtlas ( BOOL bCustom )
{
	// Called before device initialization. Missing optional asset keeps stock art.
	const char* texture = bCustom ? "uf_combat.dds" : "number.dds";
	for ( int i = 0; i < nMAXNUMBER; ++i )
	{
		m_pBLUE[i]->SetTextureName(texture);
		m_pRED[i]->SetTextureName(texture);
	}
	m_pCRITICAL->SetTextureName(texture);
	m_pMISS->SetTextureName(texture);
	m_pCRUSHING_BLOW->SetTextureName(bCustom ? texture : "charinven03.dds");
	m_pCRUSHING_BLOW->SetTexturePos(bCustom ? UIRECT(160.0f/256.0f,148.0f/256.0f,96.0f/256.0f,47.0f/256.0f) :
		UIRECT(0.0f,354.0f/512.0f,114.0f/512.0f,47.0f/512.0f));
}

BOOL CDamageDisplay::CloneControl ( CUIControl* const pDst, CUIControl* const pSrc )
{
	GASSERT( pDst && pSrc );
	// Words are recycled too: release the previous texture reference first.
	pDst->DeleteDeviceObjects();
	*pDst = *pSrc;
	pDst->SetTransparentOption(FALSE);
	pDst->SetDiffuseAlpha(255);

	HRESULT hr = S_OK;
	hr = pDst->InitDeviceObjects ( m_pd3dDevice );
	if ( FAILED ( hr ) ) return FALSE;

	return TRUE;
}

void CDamageDisplay::SetDamage ( int nDamage, DWORD dwDamageFlag, BOOL bAttack )
{
	ResetRenderData ();
	m_fScale = fDEFAULT_SCALE;
	m_fImpactAmplitude = DamageDisplayMotion::ImpactAmplitude(nDamage,
		(dwDamageFlag & (DAMAGE_TYPE_CRITICAL | DAMAGE_TYPE_CRUSHING_BLOW)) != 0);
	m_fImpactOffsetX = m_fImpactOffsetY = 0.0f;
	if ( m_fImpactAmplitude > 0.0f ) m_fScale = DamageDisplayMotion::SpecialTextScale;

	CString strDamage;
	strDamage.Format ( "%d", nDamage );	

	D3DXVECTOR2 vStartPos ( 0.0f, 0.0f );
	const	float	fTOP = 0.0f;

	if ( nDamage > 0 )
	{
		m_nNumberLength = strDamage.GetLength ();
		if ( nMAXDIGIT < m_nNumberLength )
		{
			GASSERT ( 0 && "숫자가 큽니다. 상수조절해야합니다." );
		}

		
		if ( dwDamageFlag & DAMAGE_TYPE_CRITICAL )
		{
//			m_fScale = 1.2f;

			CloneControl ( m_pCRITICAL_RENDER, m_pCRITICAL );

			m_pCRITICAL_RENDER->SetVisibleSingle ( TRUE );	//	critical
			UIRECT rcOriginPos = m_pCRITICAL_RENDER->GetLocalPos ();
			float fSCALE_WIDTH = floor ( rcOriginPos.sizeX * DamageDisplayMotion::SpecialTextScale );
			float fSCALE_HEIGHT = floor ( m_pDUMMY->GetLocalPos ().sizeY * DamageDisplayMotion::SpecialTextScale );
			UIRECT rcScalePos = UIRECT ( vStartPos.x, fTOP, fSCALE_WIDTH, fSCALE_HEIGHT );
			m_pCRITICAL_RENDER->SetLocalPos ( rcScalePos );

			vStartPos.x += m_pCRITICAL_RENDER->GetLocalPos ().sizeX;
			vStartPos.y = m_pCRITICAL_RENDER->GetLocalPos ().sizeY;
		}
		
		if ( dwDamageFlag & DAMAGE_TYPE_CRUSHING_BLOW )
		{

			CloneControl ( m_pCRUSHING_BLOW_RENDER, m_pCRUSHING_BLOW );

			m_pCRUSHING_BLOW_RENDER->SetVisibleSingle ( TRUE );	//	critical
			UIRECT rcOriginPos = m_pCRUSHING_BLOW_RENDER->GetLocalPos ();
			float fSCALE_WIDTH = floor ( rcOriginPos.sizeX * DamageDisplayMotion::SpecialTextScale );
			float fSCALE_HEIGHT = floor ( m_pDUMMY->GetLocalPos ().sizeY * DamageDisplayMotion::SpecialTextScale );
			UIRECT rcScalePos = UIRECT ( vStartPos.x, fTOP, fSCALE_WIDTH, fSCALE_HEIGHT );
			m_pCRUSHING_BLOW_RENDER->SetLocalPos ( rcScalePos );

			vStartPos.x += m_pCRUSHING_BLOW_RENDER->GetLocalPos ().sizeX;
			vStartPos.y = m_pCRUSHING_BLOW_RENDER->GetLocalPos ().sizeY;

		}

		for ( int i = 0; i < m_nNumberLength; i++ )
		{
			CString strNumber;
			strNumber = strDamage.Left ( 1 );
			strDamage = strDamage.Right ( strDamage.GetLength () - 1 );
			int nDIGIT = (int) atoi ( strNumber.GetString () );
            
			{
				CUIControl* pCOMBINE = m_pCombineArray[i];
				CUIControl* pCOLOR = NULL;

				if ( bAttack )	pCOLOR = m_pRED[nDIGIT];
				else			pCOLOR = m_pBLUE[nDIGIT];

				CloneControl ( pCOMBINE, pCOLOR );				
				pCOMBINE->SetVisibleSingle ( TRUE );
				{	//	Scale
					UIRECT rcOriginPos = pCOMBINE->GetLocalPos ();
					float fSCALE_WIDTH = floor ( rcOriginPos.sizeX * m_fScale );
					float fSCALE_HEIGHT = floor ( rcOriginPos.sizeY * m_fScale );
					UIRECT rcScalePos = UIRECT ( vStartPos.x, fTOP, fSCALE_WIDTH, fSCALE_HEIGHT );
					pCOMBINE->SetLocalPos ( rcScalePos );

					vStartPos.x += pCOMBINE->GetLocalPos ().sizeX;
					if ( vStartPos.y < fSCALE_HEIGHT )
					{
						vStartPos.y = fSCALE_HEIGHT;
					}
				}
			}
		}
	}
	else	//	MISS
	{

		CloneControl ( m_pMISS_RENDER, m_pMISS );
		m_pMISS_RENDER->SetVisibleSingle ( TRUE );	//	critical
		{	//	Scale
			UIRECT rcOriginPos = m_pMISS_RENDER->GetLocalPos ();
			float fSCALE_WIDTH = floor ( rcOriginPos.sizeX * m_fScale );
			float fSCALE_HEIGHT = floor ( m_pDUMMY->GetLocalPos ().sizeY * m_fScale );
			UIRECT rcScalePos = UIRECT ( vStartPos.x, fTOP, fSCALE_WIDTH, fSCALE_HEIGHT );
			m_pMISS_RENDER->SetLocalPos ( rcScalePos );

			vStartPos.x = m_pMISS_RENDER->GetLocalPos ().sizeX;
			vStartPos.y = m_pMISS_RENDER->GetLocalPos ().sizeY;
		}
	}

	const UIRECT rcOriginPos( 0.0f, 0.0f, vStartPos.x, vStartPos.y );
	SetLocalPos ( rcOriginPos );
	SetGlobalPos ( rcOriginPos );

	{	//	초기값 설정
		m_fLength = 0.0f;
		m_fCurVelocity = m_fVelocity;
		SetFadeOut ();
	}
}

HRESULT CDamageDisplay::InitDeviceObjects ( LPDIRECT3DDEVICEQ pd3dDevice )
{
	GASSERT( pd3dDevice );
	m_pd3dDevice = pd3dDevice;
	return CUIGroup::InitDeviceObjects( pd3dDevice );	
}

void CDamageDisplay::Update ( int x, int y, BYTE LB, BYTE MB, BYTE RB, int nScroll, float fElapsedTime, BOOL bFirstControl )
{	
	if ( !IsVisible () ) return ;
	if ( fElapsedTime > 0.0f ) m_fFadeElapsedTime += fElapsedTime;
	if ( !DamageDisplayMotion::IsAlive(m_fFadeElapsedTime) )
	{
		SetVisibleSingle(FALSE);
		return;
	}

	CUIGroup::Update ( x, y, LB, MB, RB, nScroll, fElapsedTime, bFirstControl );
	UpdatePos ( fElapsedTime );
}

void CDamageDisplay::UpdatePos ( float fElapsedTime )
{
	const float fTotalElapsedTime = GetFadeElapsedTime ();	

	const float fStep = DamageDisplayMotion::RiseStep(fTotalElapsedTime,
		fElapsedTime, m_fImpactAmplitude > 0.0f ? DamageDisplayMotion::Lifetime : fMOVING_DELAY,
		m_fAccel, m_fCurVelocity);
	m_fLength += fStep;

	const UIRECT& rcOriginPos = GetGlobalPos ();
	const DamageDisplayMotion::Offset impact = DamageDisplayMotion::ImpactStep(
		fTotalElapsedTime, m_fImpactAmplitude, m_fImpactOffsetX, m_fImpactOffsetY);
	D3DXVECTOR2 vPos ( rcOriginPos.left + impact.x, rcOriginPos.top - fStep + impact.y );
	//CDebugSet::ToView ( 1, 8, "%f", vPos.y );
	SetGlobalPos ( vPos );
}

BOOL CDamageDisplay::SetFadeOut ()
{
	// Retain the legacy entry point, but start an opaque display lifetime.
	m_fFadeElapsedTime = 0.0f;
	m_fVisibleRate = 1.0f;
	SetDiffuseAlpha(255);
	return TRUE;
}
