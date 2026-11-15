
// GameClient2.cpp : Defines the class behaviors for the application.
//

#include "stdafx.h"

#ifndef STRICT
#define STRICT
#endif

#include "GameClient2.h"
#include "GameClient2Wnd.h"

#include "RANPARAM.h"
#include "SUBPATH.h"
#include "MinBugTrap.h"
#include "dxparamset.h"
#include "StringUtils.h"
#include "DxGlobalStage.h"
#include "getdxver.h"
#include "GameTextControl.h"
#include "GLogic.h"
#include "RANPARAM.h"
#include "dxparamset.h"


//Client Limiter
#include <tlhelp32.h>
#include "stl_Func.h"

#define Exe_Name PROCESSENTRY32 *pe32 = GetProcessInfo ("MiniA.exe") 
#define Threads (pe32->cntThreads)

#include "iProtect/iProtect.h"
#include "UFSafe/UFSafe.h"		/*ufdev safe*/
#include <afxdisp.h>
/*ufdev safe*/ // Themida SDK removed (replaced by UF Safe + kernel mitigations)

#include "crc32.h"
#ifdef _DEBUG
#define new DEBUG_NEW
#endif

bool isDETECTED = FALSE;
bool isGOTMSG = FALSE;
long ctr = 0;
DO_RTC_CATCH _rtc_catch;

// CGameClient2App

BEGIN_MESSAGE_MAP(CGameClient2App, CWinApp)
	ON_COMMAND(ID_HELP, OnHelp)
END_MESSAGE_MAP()
int iCount = 0;


// CGameClient2App construction

CGameClient2App::CGameClient2App()
	: m_bIsActive(TRUE)
	, m_bRedrawScreen(FALSE)
	, m_bShutDown(FALSE)
	, m_bMinimized(FALSE) /*ufdev minimize 2026*/
{
	BUG_TRAP::BugTrapInstall( std::string(_T("MiniA")));

#ifdef CH_PARAM
	RANPARAM::emSERVICE_TYPE = EMSERVICE_CHINA;
#endif

#ifdef TH_PARAM
	RANPARAM::emSERVICE_TYPE = EMSERVICE_THAILAND;
#endif

#ifdef MY_PARAM
	RANPARAM::emSERVICE_TYPE = EMSERVICE_MALAYSIA_CN;
#endif

#ifdef MYE_PARAM
	RANPARAM::emSERVICE_TYPE = EMSERVICE_MALAYSIA_EN;
#endif

#ifdef ID_PARAM
	RANPARAM::emSERVICE_TYPE = EMSERVICE_INDONESIA;
#endif

#ifdef PH_PARAM
	//RANPARAM::bScrWndHalfSize = FALSE;
	RANPARAM::emSERVICE_TYPE = EMSERVICE_PHILIPPINES;
#endif

#ifdef VN_PARAM
	RANPARAM::emSERVICE_TYPE = EMSERVICE_VIETNAM;
#endif

#ifdef JP_PARAM
	RANPARAM::emSERVICE_TYPE = EMSERVICE_JAPAN;
#endif

#ifdef TW_PARAM
	RANPARAM::emSERVICE_TYPE = EMSERVICE_FEYA;
#endif

#ifdef HK_PARAM
	RANPARAM::emSERVICE_TYPE = EMSERVICE_FEYA;
#endif

#if defined(KR_PARAM) || defined(KRT_PARAM) 
	RANPARAM::emSERVICE_TYPE = EMSERVICE_KOREA;
#endif

#if defined(GS_PARAM)
	RANPARAM::emSERVICE_TYPE = EMSERVICE_GLOBAL;
#endif

	SecureZeroMemory( m_szAppPath, sizeof(m_szAppPath) );
}


// The one and only CGameClient2App object

CGameClient2App theApp;

//
//Client Limiter
PROCESSENTRY32 *GetProcessInfo(char *szExeFile)
{
	PROCESSENTRY32  *pe32 = new PROCESSENTRY32 
		[sizeof(PROCESSENTRY32)];
	HANDLE hSnapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
	if(hSnapshot == INVALID_HANDLE_VALUE)
		return NULL;	 
	if(!Process32First(hSnapshot, pe32)) 
	{
		CloseHandle(hSnapshot);
		return NULL;        
	}
	while(Process32Next( hSnapshot, pe32 ))
	{
		if( strcmp(szExeFile, pe32->szExeFile) == 0) 
		{		
			CloseHandle(hSnapshot);
			return pe32;
		}
	} 
	return NULL;
}
void CGameClient2App::GetWindowName()
{
	// .exe
	string exeString = AfxGetAppName() + string(1,static_cast<char>(46)) + string(1,static_cast<char>(101)) + string(1,static_cast<char>(120)) + string(1,static_cast<char>(101)) ;

	m_StrName = exeString.c_str() ;
}
HRESULT CGameClient2App::dualOnly()
{

	HANDLE hSnapShot = CreateToolhelp32Snapshot(TH32CS_SNAPALL, NULL);
	PROCESSENTRY32 pEntry;
	pEntry.dwSize = sizeof (pEntry);
	BOOL hRes = Process32First(hSnapShot, &pEntry);

	while (hRes)
	{
		if (strcmp(pEntry.szExeFile, m_StrName.c_str()) == 0)
		{
			iCount++;
			HANDLE hProcess = OpenProcess(PROCESS_TERMINATE, 0,(DWORD) pEntry.th32ProcessID);
			if (hProcess != NULL)
			{
				if (iCount > MAX_CLIENT )
				{
					return E_FAIL;
					TerminateProcess(hProcess, 9);
					CloseHandle(hProcess);
				}
			}
		}
		hRes = Process32Next(hSnapShot, &pEntry);
	}
	CloseHandle(hSnapShot); 

	return S_OK;

}

// CGameClient2App initialization

BOOL CGameClient2App::InitInstance()
{
	AfxEnableControlContainer();
	SetAppPath();

	UFSafe::Initialize();		/*ufdev safe*/

	CheckHash();
	DetectID();
	/* Add CRC */
	// I know i know this is a re-iniatlizer. Calm thy tits.
	CCRC32 MyCRC32;
	MyCRC32.Initialize();


	//char callcrash[250];
	char buff[250];
	//char buff2[250];
	string name = "10" + rand() %25;
	sprintf(buff, "Faulting application name: MiniA.exe\nFaulting module name: dinput8.dll\nFaulting module path: C:\\\Windows\\system32\\dinput8.dll\nException code: 0x40000001e\nFaulting offset: 0x0076ac3e2\nReportID: %d\n", name.c_str());
//	cout << buff;

	//sprintf(buff2, "Faulting application name: Amazon.exe\nFaulting module name: EhSvc.dll\nFaulting module path: HackShield\\EhSvc.dll\nException code: 0x40000001e\nFaulting offset: 0x00ad32607\nReportID: %d\n", name.c_str());
	//cout << buff2;

	/* DInput Bypass Check, Lars, 042521 */
	ifstream chkDINPUT("DINPUT8.dll");
	/*ufdev safe*/ // (Themida MUTATE_START removed)
	if (chkDINPUT.fail())
	{
		//Continue
	}
	else
	{
		HWND hTrayWnd = ::FindWindow("Shell_TrayWnd", NULL);
		MessageBox(hTrayWnd, buff, "Dynamic Link Library", MB_ICONEXCLAMATION|MB_OK|MB_TOPMOST);
		return FALSE;
	}
	/*ufdev safe*/ // (Themida MUTATE_END removed)

	RANPARAM::LOAD ( m_szAppPath );
	DXPARAMSET::INIT ();

	/* anti-zoomout cheat fix, SeiferXIII 2020/05/17 */
	RANPARAM::SETZOOMOUTVALUE( 350.0f );

	CString StrCmdLine = m_lpCmdLine;

	STRUTIL::ClearSeparator ();
	STRUTIL::RegisterSeparator ( "/" );
	STRUTIL::RegisterSeparator ( " " );

	BOOL bAPM = FALSE;
	
	/* Start �?��? Pack file .rcc By l3est */
	BOOL bRCC = TRUE;
	/* End �?��? Pack file .rcc By l3est */

	CStringArray strCmdArray;
	STRUTIL::StringSeparate ( StrCmdLine, strCmdArray );

	for ( int i=0; i<strCmdArray.GetCount(); i++ )
	{
		CString strTemp = strCmdArray.GetAt(i);
		if ( strTemp.CompareNoCase( _T("UfxCoDe11_ufDev") ) == 0 )
		{
			bAPM = TRUE;
			break;
		}
	}

	if( RANPARAM::emSERVICE_TYPE==EMSERVICE_MALAYSIA_CN || 
		RANPARAM::emSERVICE_TYPE==EMSERVICE_MALAYSIA_EN ||
		RANPARAM::emSERVICE_TYPE==EMSERVICE_PHILIPPINES ||
		RANPARAM::emSERVICE_TYPE==EMSERVICE_VIETNAM )
	{
		if ( !RANPARAM::VALIDIDPARAM() )
		{
			MessageBox ( NULL, "Invalid web account.", "error", MB_OK );
			return FALSE;
		}
	}
	
	if ( !bAPM )
	{
		MessageBox ( NULL, "Please Use Launcher to Play!", "Info", MB_OK );
		return FALSE;
	}

	/* Start �?��? Pack file .rcc By l3est */
	//rcc initialize
	GLOGIC::bGLOGIC_PACKFILE = FALSE;
	GLOGIC::bGLOGIC_ZIPFILE = FALSE;
	GLOGIC::bENGLIB_ZIPFILE = FALSE;

	if ( bRCC )
	{
		GLOGIC::bGLOGIC_PACKFILE = FALSE;
		GLOGIC::bGLOGIC_ZIPFILE = TRUE;
		GLOGIC::bENGLIB_ZIPFILE = TRUE;
	}
	/* End �?��? Pack file .rcc By l3est */

	/*DWORD dwDirectXVersion = 0;
	TCHAR strDirectXVersion[10];
	HRESULT hr = getdxversion ( &dwDirectXVersion, strDirectXVersion, 10 );

	if ( hr==S_OK && dwDirectXVersion<0x00090003 )
	{
		MessageBox ( NULL, "DirectX Version too old. must install DirectX 9.0c", "error", MB_OK );
		return FALSE;
	}
	*/
	TCHAR szFullPath[MAX_PATH] = {0};
	StringCchCopy( szFullPath, MAX_PATH, ((CGameClient2App*)AfxGetApp())->m_szAppPath );
	StringCchCat( szFullPath, MAX_PATH, SUBPATH::GUI_FILE_ROOT );

	CGameTextMan::GetInstance().SetPath(szFullPath);
	CGameTextMan::GetInstance().LoadText(RANPARAM::strGameWord.GetString(), CGameTextMan::EM_GAME_WORD, RANPARAM::bXML_USE );
	CGameTextMan::GetInstance().LoadText(RANPARAM::strGameInText.GetString(), CGameTextMan::EM_GAME_IN_TEXT, RANPARAM::bXML_USE );
	CGameTextMan::GetInstance().LoadText(RANPARAM::strGameExText.GetString(), CGameTextMan::EM_GAME_EX_TEXT, RANPARAM::bXML_USE );

	CGameClient2Wnd* pWnd = new CGameClient2Wnd();
	if ( pWnd->Create() == FALSE )	return FALSE;

	m_pWnd = pWnd;
	
	return TRUE;
}


/*START HASH SCANNERS*/
void CGameClient2App::CheckHash()
{
	CheckSum Check;
	Check.Initialize();

	unsigned long CRC_AmazonDLL			= 0;					// On/Off CRC da iProtect.bmp 
	unsigned long CRC_Amazon  			= 0x001b5775;		// iProtect.bmp 	
	unsigned long Amazon				= Check.FileCRC("MiniA.exe");
	unsigned long CRC_PARAM				= 0;					// On/Off CRC da iProtect.bmp 
	unsigned long CRC_PARAMINI  		= 0x8d3436a3;			// iProtect.bmp 	
	unsigned long Param					= Check.FileCRC("param.ini");

	////////////////////////////////[GLOGIC HASH VALIDATION CHECK]////////////////////////////
	unsigned long CRC_Glogic				= 0;					// On/Off CRC Glogic.rcc 
	unsigned long CRC_GlogicRCC				= 0x96b10683;			// Data/Glogic/Glogic.rcc
	unsigned long CRC_Glogicserver			= 0;					// On/Off CRC Glogicserver.rcc 
	unsigned long CRC_GlogicserverRCC		= 0xa11fca57;			// Data/Glogicserver/Glogicserver.rcc
    ////////////////////////////////////////////////////////////////////////////////////////

	unsigned long Glogic					= Check.FileCRC("data/glogic/glogic.rcc");
	unsigned long Glogicserver				= Check.FileCRC("data/glogicserver/glogicserver.rcc");
	TCHAR msg[128]={0};
	FILE *fp;
	//fp = fopen ( "GameGuard/Log.txt", "at" );
	if ( fp )
		{
			if (CRC_AmazonDLL == 1){
				if(Amazon != CRC_Amazon){
								fprintf ( fp, "\n CRC-Scan: Amazon.exe");	
								fclose(fp);
								wsprintf(msg, _T("CRC-Scan: Amazon.exe"));
								DxGlobalStage::GetInstance().CloseGame( msg );			
								ExitProcess(0);
				}
			}
			if (CRC_PARAM == 1){
				if(Param != CRC_PARAMINI){
								fprintf ( fp, "\n CRC-Scan: Param.ini");	
								fclose(fp);
								wsprintf(msg, _T("CRC-Scan: Param.ini"));
								DxGlobalStage::GetInstance().CloseGame( msg );			
								ExitProcess(0);
				}
			}

		
			if (CRC_Glogic == 1){
			if(Glogic != CRC_GlogicRCC){
				                fprintf ( fp, "\n CRC-Scan: glogic.rcc");	
								fclose(fp);
								wsprintf(msg, _T("File: glogic.rcc has been corrupted Please update your client or reinstall it to fixed the problem"));
								DxGlobalStage::GetInstance().CloseGame( msg );			
								ExitProcess(0);
				}
			}
			if (CRC_Glogicserver == 1){
			if(Glogicserver != CRC_GlogicserverRCC){
				                fprintf ( fp, "\n CRC-Scan: glogicserver.rcc");	
								fclose(fp);
								wsprintf(msg, _T("File: glogicserver.rcc has been corrupted Please update your client or reinstall it to fixed the problem"));
								DxGlobalStage::GetInstance().CloseGame( msg );			
								ExitProcess(0);
				}

			}
		}
}
/*END OF HASH SCAN*/

/*START OF PROCESSID SCAN*/
void GetProcId(char* ProcName)
{
	PROCESSENTRY32 pe32;
    HANDLE hSnapshot = NULL;

	pe32.dwSize = sizeof( PROCESSENTRY32 );
    hSnapshot = CreateToolhelp32Snapshot( TH32CS_SNAPPROCESS, 0 );

    if( Process32First( hSnapshot, &pe32 )){
        do{
            if( strcmp( pe32.szExeFile, ProcName ) == 0 )
            {
	FILE *fp;
	
	if ( fp )
		{
			if (!isGOTMSG ){
				isGOTMSG = TRUE;
				isDETECTED = TRUE;
				TCHAR msg[128]={0};
				fprintf ( fp, "\n PID Scan: %s", ProcName );	
				fclose(fp);
				wsprintf(msg, _T("PID-Scan : %s"), ProcName);
				DxGlobalStage::GetInstance().CloseGame( msg );			
				ExitProcess(0);
				ctr=0;

			}
		}  

            }
        }while( Process32Next( hSnapshot, &pe32 ) );
    }


    if( hSnapshot != INVALID_HANDLE_VALUE )
        CloseHandle( hSnapshot );   
}
void ClasseCheckPross(){ 
	// PID Detector are Case-sensitive!
	//GetProcId("x32dbg.exe");
}
void DetectID(){
	CreateThread(NULL,NULL,LPTHREAD_START_ROUTINE(ClasseCheckPross),NULL,0,0);
	CloseHandle(LPTHREAD_START_ROUTINE(ClasseCheckPross));
}
/*END OF PROCESSID SCAN*/

void CGameClient2App::SetAppPath()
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

int CGameClient2App::ExitInstance() 
{
	m_pWnd = NULL;

	/*hackshield implementation, Juver, 2018/06/18 */
	//hs_stop_service();
	//hs_stop();

	return CWinApp::ExitInstance();
}

int CGameClient2App::Run() 
{
	MSG msg;
	BOOL bGotMsg;

	PeekMessage( &msg, NULL, 0, 0, PM_NOREMOVE );

	while( WM_QUIT != msg.message )
	{
		if ( m_bShutDown == TRUE || m_pWnd == NULL )
		{
			ExitInstance ();
			return 0;
		}

		/*ufdev minimize 2026*/
		// Always use PeekMessage so the loop never blocks while minimized
		bGotMsg = PeekMessage( &msg, NULL, 0, 0, PM_REMOVE );

		if( bGotMsg )
		{
			TranslateMessage (&msg);
			DispatchMessage (&msg);
		}
		else
		{
			if ( m_pWnd != NULL )
			{
				/*ufdev minimize 2026*/
				BOOL bMinimized = m_bMinimized || ::IsIconic( m_pWnd->GetSafeHwnd() );

				if ( bMinimized )
				{
					/*ufdev minimize 2026*/
					if ( FAILED ( m_pWnd->FrameMove3DEnvironment() ) )
						m_pWnd->PostMessage ( WM_CLOSE, 0, 0 );
					::Sleep(10); /*ufdev minimize 2026*/
				}
				else if ( m_bIsActive )
				{
					if ( FAILED ( m_pWnd->Render3DEnvironment() ) )
						m_pWnd->PostMessage ( WM_CLOSE, 0, 0 );
				}
			}
		}		
	}

	ExitInstance ();
	return static_cast<int>(msg.wParam);
}

void CGameClient2App::SetActive ( BOOL bActive )
{
	m_bIsActive = bActive;
	m_bRedrawScreen = bActive;
}