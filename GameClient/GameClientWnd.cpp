#include "stdafx.h"

#ifndef STRICT
	#define STRICT
#endif

#include "DxGlobalStage.h"
#include "SUBPATH.h"
#include "RANPARAM.h"
#include "dxparamset.h"
#include "../Lib_Engine/GUInterface/Cursor.h"
#include "DxCursor.h"

#include "GameClient.h"
#include "GameClientWnd.h"
#include "BlockProg.h"
#include "GLogicData.h"
#include "GLogic.h"
#include "s_NetClient.h"
#include "rol_clipboard.h"
#include "CommonWeb.h"
#include "InnerInterface.h"
#include "UITextControl.h"
#include "../Lib_Engine/Common/ServiceWebPolicy.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

/*dmk14 otarapa anti cheat*/
CBLOCK_PROG	g_BLOCK_PROG;

HWND g_hWnd(NULL);

/////////////////////////////////////////////////////////////////////////////
// CGameClientWnd

CGameClientWnd::CGameClientWnd() :
	CD3DApplication(),
	m_bCreated(FALSE),
	m_wndSizeX(800),
	m_wndSizeY(600),
	m_hCursorDefault(FALSE),
	m_nGGTimer(0),
	m_nGGATimer(0),
	m_nGGA12Timer(0),

	m_hMutex( NULL )
{
	m_bUseDepthBuffer = TRUE;
	m_pApp = (CGameClientApp*)AfxGetApp();
}

CGameClientWnd::~CGameClientWnd()
{
}

BEGIN_MESSAGE_MAP(CGameClientWnd, CWnd)
	ON_WM_ACTIVATEAPP()
	ON_WM_SETCURSOR()
	ON_WM_KEYDOWN()
	ON_WM_SIZE()
	ON_MESSAGE(NET_NOTIFY,  OnNetNotify)
	ON_WM_SYSCOMMAND()
	ON_WM_MOUSEMOVE()
	ON_WM_GETMINMAXINFO()
	ON_WM_NCACTIVATE()
	ON_WM_TIMER()
	ON_WM_ACTIVATE()
END_MESSAGE_MAP()

// Browser events belong to the ActiveX parent, not the generated wrapper.
// Guard only HELP_ID; unrelated item-shop/class-guide controls stay unchanged.
BEGIN_EVENTSINK_MAP(CGameClientWnd, CWnd)
	ON_EVENT(CGameClientWnd, AFX_IDW_PANE_FIRST, 250, ServiceBeforeNavigate,
		VTS_DISPATCH VTS_PVARIANT VTS_PVARIANT VTS_PVARIANT VTS_PVARIANT VTS_PVARIANT VTS_PBOOL)
	ON_EVENT(CGameClientWnd, AFX_IDW_PANE_FIRST, 251, ServiceNewWindow, VTS_PDISPATCH VTS_PBOOL)
	ON_EVENT(CGameClientWnd, AFX_IDW_PANE_FIRST, 273, ServiceNewWindow3, VTS_PDISPATCH VTS_PBOOL VTS_UI4 VTS_BSTR VTS_BSTR)
END_EVENTSINK_MAP()

void CGameClientWnd::ServiceBeforeNavigate( LPDISPATCH dispatch, VARIANT* url, VARIANT* flags,
	VARIANT* frame, VARIANT* post, VARIANT* headers, BOOL* cancel )
{
	if ( !cancel || !url || url->vt!=VT_BSTR ) return;
	CString address(url->bstrVal);
	if ( address.CompareNoCase("about:blank")==0 ) return;
	if ( !ServiceWebPolicy::Allowed(address.GetString()) )
	{
		*cancel=TRUE;
		CInnerInterface::GetInstance().PrintMsgText(NS_UITEXTCOLOR::RED,"\xC5\xD4\xA7\xA1\xEC\xBA\xC3\xD4\xA1\xD2\xC3\xB9\xD5\xE9\xE4\xC1\xE8\xE4\xB4\xE9\xC3\xD1\xBA\xCD\xB9\xD8\xAD\xD2\xB5");
	}
}

void CGameClientWnd::ServiceNewWindow( LPDISPATCH* dispatch, BOOL* cancel )
{
	if ( cancel ) *cancel=TRUE; // never spawn an external browser
}

void CGameClientWnd::ServiceNewWindow3( LPDISPATCH* dispatch, BOOL* cancel, DWORD flags, LPCTSTR context, LPCTSTR url )
{
	if ( cancel ) *cancel=TRUE;
	if ( ServiceWebPolicy::Allowed(url) )
		CCommonWeb::Get()->Navigate(CCommonWeb::HELP_ID,url,FALSE);
}

/////////////////////////////////////////////////////////////////////////////
// CGameClientWnd message handlers

BOOL CGameClientWnd::Create() 
{
	CGameClientApp *pRanClientApp = (CGameClientApp *) AfxGetApp();

	CRect rectWnd;
	LONG nWindowStyle = WS_POPUP | WS_VISIBLE;
	
	if ( RANPARAM::bScrWindowed )
	{
		m_nScreenWinX = GetSystemMetrics(SM_CXSCREEN);
		m_nScreenWinY = GetSystemMetrics(SM_CYSCREEN);

		m_wndSizeX = RANPARAM::dwScrWidth;
		m_wndSizeY = RANPARAM::dwScrHeight;

		if ( m_wndSizeX>m_nScreenWinX || m_wndSizeY>m_nScreenWinY )
		{
			m_wndSizeX = m_nScreenWinX;
			m_wndSizeY = m_nScreenWinY;
		}

		if ( RANPARAM::bScrWndFullSize )
		{
			m_wndSizeX = m_nScreenWinX;
			m_wndSizeY = m_nScreenWinY;

			//	Note : 와이드 스크린 크기를 넘어설 경우
			//			2 스크린으로 인식.
			float fScreen = m_nScreenWinX / float(m_nScreenWinY);
			if ( fScreen > (16.0f/9.0f) )
			{
				m_wndSizeX = m_nScreenWinX/2;
			}

			rectWnd = CRect( 0, 0, m_wndSizeX, m_wndSizeY );
		}
		else
		{
			if ( m_wndSizeX>=(m_nScreenWinX) || m_wndSizeY>=(m_nScreenWinY) )
			{
				m_wndSizeX = 1024;
				m_wndSizeY = 768;

				if ( m_wndSizeX>=m_nScreenWinX || m_wndSizeY>=m_nScreenWinY )
				{
					m_wndSizeX = m_nScreenWinX-40;
					m_wndSizeY = m_nScreenWinY-60;
				}
			}

			if( RANPARAM::dwScrWidth < 1024 || RANPARAM::dwScrHeight < 768 )
			{
				nWindowStyle = WS_OVERLAPPED | WS_VISIBLE | WS_CAPTION | 
					WS_SYSMENU | WS_MINIMIZEBOX | WS_CLIPCHILDREN;
			}
			else
			{
				nWindowStyle = WS_OVERLAPPED | WS_VISIBLE | WS_CAPTION | 
					WS_SYSMENU | WS_THICKFRAME | WS_MINIMIZEBOX | WS_CLIPCHILDREN;
			}

			RECT rt = {0, 0, m_wndSizeX, m_wndSizeY};
			AdjustWindowRectEx(&rt, nWindowStyle, FALSE, WS_EX_APPWINDOW);

			m_wndSizeX = rt.right - rt.left;
			m_wndSizeY = rt.bottom - rt.top;
			INT nX = (m_nScreenWinX - m_wndSizeX) / 2;
			INT nY = (m_nScreenWinY - m_wndSizeY) / 2;

			rectWnd = CRect( nX, nY, m_wndSizeX, m_wndSizeY );
		}
	}
	else
	{
		m_nScreenWinX = GetSystemMetrics(SM_CXSCREEN);
		m_nScreenWinY = GetSystemMetrics(SM_CYSCREEN);

		m_wndSizeX = m_nScreenWinX;
		m_wndSizeY = m_nScreenWinY;

		rectWnd = CRect( 0, 0, m_wndSizeX, m_wndSizeY );
	}

	if ( GetLastError() == ERROR_ALREADY_EXISTS ) 
	{ 
		return FALSE;
	}

	LPCSTR strClass = AfxRegisterWndClass(CS_DBLCLKS, ::LoadCursor(NULL, IDC_ARROW), (HBRUSH)GetStockObject(BLACK_BRUSH), AfxGetApp()->LoadIcon(IDR_MAINFRAME) );
	if( !strClass )
	{
		AfxMessageBox( _T( "Class Registration Failed\n" ) );
		return FALSE;
	}

	if ( CreateEx ( WS_EX_APPWINDOW, strClass, AfxGetAppName(), nWindowStyle, rectWnd.left, rectWnd.top, rectWnd.right, rectWnd.bottom, NULL, NULL, 0 ) == FALSE )
	{
		return FALSE;
	}

	/*dmk14 otarapa anti cheat*/
	g_BLOCK_PROG.DoSTARTTHREAD ();

	SetWindowText (_T(RANPARAM::ClientWindowTitle));

	UpdateWindow();

	CD3DApplication::SetScreen( RANPARAM::dwScrWidth, RANPARAM::dwScrHeight, RANPARAM::emScrFormat, RANPARAM::uScrRefreshHz, RANPARAM::bScrWindowed );

	if ( FAILED( CD3DApplication::Create ( m_hWnd, m_hWnd, AfxGetInstanceHandle() ) ) )
		return FALSE;
	
	m_bCreated = TRUE;
	g_hWnd = m_hWnd;

	return TRUE;
}

void CGameClientWnd::PostNcDestroy() 
{
	::UnregisterClass( AfxGetAppName(), AfxGetInstanceHandle() ); 

	Cleanup3DEnvironment();

	/*dmk14 otarapa anti cheat*/
	g_BLOCK_PROG.DoENDTHREAD ();

	CWnd::PostNcDestroy();

	m_pApp->ShutDown();

	if ( RANPARAM::bGameCursor )
	{
		::SetCursor ( NULL );
		if ( m_hCursorDefault )		::DestroyCursor ( m_hCursorDefault );
	}

	delete this;

	HWND hTrayWnd = ::FindWindow("Shell_TrayWnd", NULL);
	::SendMessage( hTrayWnd, WM_COMMAND, 416, 0 );
}

void CGameClientWnd::OnActivateApp(BOOL bActive, DWORD hTask)
{
	CWnd::OnActivateApp(bActive, hTask);
}

BOOL CGameClientWnd::OnSetCursor(CWnd* pWnd, UINT nHitTest, UINT message) 
{
	if ( RANPARAM::bGameCursor )
	{
		HCURSOR hCursl = CCursor::GetInstance().GetCurCursor();
		if ( hCursl )
		{
			CCursor::GetInstance().SetCursorNow ();
			return TRUE;
		}
	}

	return CWnd::OnSetCursor ( pWnd, nHitTest, message );
}

void CGameClientWnd::OnMouseMove(UINT nFlags, CPoint point)
{
	if ( RANPARAM::bGameCursor )
	{
		HCURSOR hCursl = CCursor::GetInstance().GetCurCursor();
		if ( hCursl )
		{
			CCursor::GetInstance().SetCursorNow ();
			return;
		}
	}

	__super::OnMouseMove(nFlags, point);
}

void CGameClientWnd::OnKeyDown(UINT nChar, UINT nRepCnt, UINT nFlags) 
{
	switch(nChar)
	{
	case VK_ESCAPE:
		break;
	};

	CWnd::OnKeyDown(nChar, nRepCnt, nFlags);
}

LRESULT CGameClientWnd::OnNetNotify(WPARAM wParam, LPARAM lParam)
{
	DxGlobalStage::GetInstance().OnNetNotify ( wParam, lParam );
	return NULL;
}
