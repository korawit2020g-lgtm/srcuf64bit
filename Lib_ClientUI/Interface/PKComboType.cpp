#include "StdAfx.h"
#include "PKComboType.h"
#include "PKComboMotion.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

CPKComboType::CPKComboType () :
    m_bPLAY ( false ),
    m_fPlayedTime ( 0.0f ),
    m_pImage ( NULL )
{
}

CPKComboType::~CPKComboType ()
{
}

void CPKComboType::CreateSubControl ( CString strKeyword )
{
	SetUseRender ( FALSE ); // The group is an anchor, not a second copy of the image.
	m_pImage = new CUIControl;
	m_pImage->CreateSub ( this, strKeyword.GetString(), UI_FLAG_DEFAULT, NO_ID );
	m_pImage->SetVisibleSingle ( FALSE );
	m_pImage->SetTransparentOption ( FALSE );
	m_pImage->SetDiffuseAlpha ( 255 );
	RegisterControl ( m_pImage );
}

void	CPKComboType::START()
{
	RESET ();
	m_bPLAY = true;
	if ( m_pImage )
	{
		UpdateImagePosition();
		m_pImage->SetVisibleSingle ( TRUE );
	}
}

void	CPKComboType::RESET()
{
	m_fPlayedTime = 0.0f;
	m_bPLAY = false;
	if ( m_pImage )
	{
		m_pImage->SetVisibleSingle ( FALSE );
		m_pImage->SetDiffuseAlpha ( 255 );
	}
}

void CPKComboType::STOP()
{
	RESET ();
}

void CPKComboType::UpdateImagePosition()
{
	const float offset = PKComboMotion::SlideOffset ( m_fPlayedTime );
	m_pImage->SetLocalPos ( D3DXVECTOR2 ( 0.0f, offset ) );
	const UIRECT& anchor = GetGlobalPos();
	m_pImage->SetGlobalPos ( D3DXVECTOR2 ( anchor.left, anchor.top + offset ) );
}

void CPKComboType::Update ( int x, int y, BYTE LB, BYTE MB, BYTE RB, int nScroll, float fElapsedTime, BOOL bFirstControl )
{
	CUIGroup::Update ( x, y, LB, MB, RB, nScroll, fElapsedTime, bFirstControl );

	if ( !ISPLAYING() || !m_pImage ) return;
	if ( fElapsedTime > 0.0f ) m_fPlayedTime += fElapsedTime;
	if ( !PKComboMotion::IsAlive ( m_fPlayedTime ) )
	{
		STOP ();
		return;
	}

	m_pImage->SetDiffuseAlpha ( (WORD)PKComboMotion::Alpha ( m_fPlayedTime ) );
	UpdateImagePosition();
}
