
// GameClient.cpp : Defines the class behaviors for the application.
//

#include "stdafx.h"

#ifndef STRICT
#define STRICT
#endif

#include "GameClient.h"
#include "GameClientWnd.h"
#include "../Lib_Engine/Common/ClientFramePacing.h"

#include "RANPARAM.h"
#include "SUBPATH.h"
#include "MinBugTrap.h"
#include "dxparamset.h"
#include "StringUtils.h"
#include "getdxver.h"
#include "GameTextControl.h"
#include "GLogic.h"

/* splash image*/
#include "Splash.h"
#include "GameClient2.h"
/* UFSafe disabled — see GameClient/UFSafe/UFSafeConfig.h (UFCFG_ENABLE=0)
#include "UFSafe/UFSafe.h"
#include "../Lib_Client/UFSafeNotify.h"
*/
#ifdef _DEBUG
#define new DEBUG_NEW
#endif

DO_RTC_CATCH _rtc_catch;

// CGameClientApp

BEGIN_MESSAGE_MAP(CGameClientApp, CWinApp)
	ON_COMMAND(ID_HELP, OnHelp)
END_MESSAGE_MAP()


// CGameClientApp construction

CGameClientApp::CGameClientApp()
	: m_bIsActive(TRUE)
	, m_bRedrawScreen(FALSE)
	, m_bShutDown(FALSE)
{
	BUG_TRAP::BugTrapInstall( std::string(_T("MiniA")));
	RANPARAM::emSERVICE_TYPE = EMSERVICE_KOREA;
	SecureZeroMemory( m_szAppPath, sizeof(m_szAppPath) );
}


// The one and only CGameClientApp object

CGameClientApp theApp;
CInstanceLimit g_limit(3); // Maximum simultaneous game clients.


// CGameClientApp initialization

BOOL CGameClientApp::InitInstance()
{
	/*dm1k4 splash image*/
	//CSplash splash(TEXT(".\\gameguard/splash.bmp"), RGB(128, 128, 128));
    //splash.ShowSplash();

	AfxEnableControlContainer();

	SetAppPath();
	RANPARAM::LOAD ( m_szAppPath );
	DXPARAMSET::INIT ();
	if (g_limit.Limit())
    {
		MessageBox(NULL, "Maximum 3 game clients reached.", "limit_Display", MB_OK | MB_ICONERROR);
    return FALSE;
    }
	CString StrCmdLine = m_lpCmdLine;

	STRUTIL::ClearSeparator ();
	STRUTIL::RegisterSeparator ( "/" );
	STRUTIL::RegisterSeparator ( " " );

	CStringArray strCmdArray;
	STRUTIL::StringSeparate ( StrCmdLine, strCmdArray );

	BOOL bAPM = FALSE;
	BOOL bRCC = FALSE;

	for ( int i=0; i<strCmdArray.GetCount(); i++ )
	{
		CString strTemp = strCmdArray.GetAt(i);

		/*if ( strTemp == "app_run" )
		{
			bAPM = TRUE;
		}*/

		if ( strTemp == "use_rcc" || strTemp == "USE_RCC" )
		{
			bRCC = TRUE;
		}

		if( strTemp == "app_run" ){
			bAPM = TRUE;
			RANPARAM::strCountry = "pe";
			RANPARAM::dwLangSet = 5;
			RANPARAM::strGDIFont = "Tahoma";
		}
	}

	if ( !bAPM )
	{
		MessageBox ( NULL, "Please Use Launcher to Play!", "Info", MB_OK );
		return FALSE;
	}

	/* UFSafe disabled
	UFSafe::Initialize();
	UFSafeNotify_SetGameEnter(UFSafe::OnGameEnter);
	*/

	//rcc initialize
	GLOGIC::bGLOGIC_PACKFILE = FALSE;
	GLOGIC::bGLOGIC_ZIPFILE = TRUE;
	GLOGIC::bENGLIB_ZIPFILE = TRUE;

	DWORD dwDirectXVersion = 0;
	TCHAR strDirectXVersion[10];
	HRESULT hr = getdxversion ( &dwDirectXVersion, strDirectXVersion, 10 );

	if ( hr==S_OK && dwDirectXVersion<0x00090003 )
	{
		MessageBox ( NULL, "DirectX Version too old. must install DirectX 9.0c", "error", MB_OK );
		return FALSE;
	}

	TCHAR szFullPath[MAX_PATH] = {0};
	StringCchCopy( szFullPath, MAX_PATH, ((CGameClientApp*)AfxGetApp())->m_szAppPath );
	StringCchCat( szFullPath, MAX_PATH, SUBPATH::GUI_FILE_ROOT );

	CGameTextMan::GetInstance().SetPath(szFullPath);
	CGameTextMan::GetInstance().LoadText(RANPARAM::strGameWord.GetString(), CGameTextMan::EM_GAME_WORD, RANPARAM::bXML_USE );
	CGameTextMan::GetInstance().LoadText(RANPARAM::strGameInText.GetString(), CGameTextMan::EM_GAME_IN_TEXT, RANPARAM::bXML_USE );
	CGameTextMan::GetInstance().LoadText(RANPARAM::strGameExText.GetString(), CGameTextMan::EM_GAME_EX_TEXT, RANPARAM::bXML_USE );
	/* image splash*/
	//splash.CloseSplash();

	CGameClientWnd* pWnd = new CGameClientWnd();
	if ( pWnd->Create() == FALSE )	return FALSE;

	m_pWnd = pWnd;
	
	return TRUE;
}

void CGameClientApp::SetAppPath()
{
	CString strAppPath;

	TCHAR szPath[MAX_PATH] = {0};
	GetModuleFileName(::AfxGetInstanceHandle(), szPath, MAX_PATH);
	strAppPath = szPath;

	if ( !strAppPath.IsEmpty() )
	{
		DWORD dwFind = strAppPath.ReverseFind ( '\\' );
		if ( dwFind != -1 )
		{
			m_strAppPath = strAppPath.Left ( dwFind );

			if ( !m_strAppPath.IsEmpty() )
				if ( m_strAppPath.GetAt(0) == '"' )
					m_strAppPath = m_strAppPath.Right ( m_strAppPath.GetLength()-1 );

			StringCchCopy ( m_szAppPath, MAX_PATH, m_strAppPath.GetString() );
		}
	}else {
		MessageBox ( NULL, "SetAppPath Error", "Error", MB_OK );
		return;
	}
}

int CGameClientApp::ExitInstance() 
{
	m_pWnd = NULL;

	return CWinApp::ExitInstance();
}

int CGameClientApp::Run() 
{
	MSG msg = {0};
	ClientFramePacing::BackgroundClock backgroundClock;

	while( WM_QUIT != msg.message )
	{
		if ( m_bShutDown == TRUE || m_pWnd == NULL )
		{
			ExitInstance ();
			return 0;
		}

		// Bound the batch so continuous network/input traffic cannot starve logic.
		int messages = 0;
		const DWORD messageStart = ::GetTickCount();
		while ( messages < ClientFramePacing::MESSAGE_BATCH_LIMIT &&
			PeekMessage( &msg, NULL, 0, 0, PM_REMOVE ) )
		{
			if ( msg.message == WM_QUIT ) break;
			TranslateMessage (&msg);
			DispatchMessage (&msg);
			++messages;
			if ( m_bShutDown || m_pWnd == NULL ) break;
			if ( ::GetTickCount() - messageStart >= ClientFramePacing::MESSAGE_BATCH_BUDGET_MS ) break;
		}
		if ( msg.message == WM_QUIT ) break;
		if ( m_bShutDown || m_pWnd == NULL ) continue;

		const HWND window = m_pWnd->GetSafeHwnd();
		const bool background = !m_bIsActive || ::IsIconic(window) || !::IsWindowVisible(window);
		HRESULT hr = S_OK;
		if ( background )
		{
			const DWORD now = ::GetTickCount();
			if ( backgroundClock.Remaining(now) == 0 )
			{
				backgroundClock.Record(now);
				hr = m_pWnd->FrameMove3DEnvironment(); // Network/bot logic, no Render/Present.
			}
			if ( !m_bShutDown && m_pWnd != NULL )
				ClientFramePacing::WaitForMessages(backgroundClock.Remaining(::GetTickCount()) * 0.001);
		}
		else
		{
			backgroundClock.Reset();
			hr = m_pWnd->Render3DEnvironment(); // Restore original D3D/VSync FPS policy.
		}
		if ( FAILED(hr) && !m_bShutDown && m_pWnd != NULL )
			m_pWnd->PostMessage ( WM_CLOSE, 0, 0 );
	}

	ExitInstance ();
	return static_cast<int>(msg.wParam);
}

void CGameClientApp::SetActive ( BOOL bActive )
{
	m_bIsActive = bActive;
	m_bRedrawScreen = bActive;
}
