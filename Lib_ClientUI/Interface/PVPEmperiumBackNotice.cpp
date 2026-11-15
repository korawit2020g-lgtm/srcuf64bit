#include "StdAfx.h"

#include "./PVPEmperiumBackNotice.h"
#include "./InnerInterface.h"

#include "../../Lib_Client/G-Logic/GLPVPEmperiumDefine.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

CPVPEmperiumBackNotice::CPVPEmperiumBackNotice ()
: m_pImage(NULL)
, m_fTimer(0.0f)
{
}

CPVPEmperiumBackNotice::~CPVPEmperiumBackNotice ()
{
}

void CPVPEmperiumBackNotice::CreateSubControl ()
{
	m_pImage = new CUIControl;
	m_pImage->CreateSub ( this, "PVP_EMPERIUM_BACK_NOTICE_IMAGE" );
	RegisterControl ( m_pImage );
}

void CPVPEmperiumBackNotice::Update ( int x, int y, BYTE LB, BYTE MB, BYTE RB, int nScroll, float fElapsedTime, BOOL bFirstControl )
{
	if ( !IsVisible () ) return ;

	CUIGroup::Update ( x, y, LB, MB, RB, nScroll, fElapsedTime, bFirstControl );

	m_fTimer += fElapsedTime;

	//30.0f = 15seconds, elapsedtime sucks right
	if ( m_fTimer >= 30.0f )
	{
		m_fTimer = 0.0f;
		CInnerInterface::GetInstance().HideGroup( GetWndID() );
	}
}
