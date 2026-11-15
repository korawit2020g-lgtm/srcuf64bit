// GameClient2.cpp : Defines the class behaviors for the application.
//

#include "stdafx.h"

#ifndef STRICT
#define STRICT
#endif
#include <shlwapi.h>
#include "GameClient2.h"
#include "GameClient2Wnd.h"
#include <wintrust.h>
#include "RANPARAM.h"
#include "SUBPATH.h"
#include "MinBugTrap.h"
#include "dxparamset.h"
#include "StringUtils.h"
#include "getdxver.h"
#include "GameTextControl.h"
#include "GLogic.h"
#include "Protection.h"
#include <psapi.h>        
#include <tlhelp32.h> 
#include <Windows.h>
#include <wincrypt.h>
#include <softpub.h>
#include <tchar.h>
#include <shlwapi.h>
#ifdef _DEBUG
#define new DEBUG_NEW
#endif
#pragma comment(lib, "shlwapi.lib")
#pragma comment(lib, "Wintrust.lib")
DO_RTC_CATCH _rtc_catch;


bool VerifyDigitalSignature(LPCWSTR filePath)
{
    
    LPCWSTR fileName = PathFindFileNameW(filePath);  
    if (wcscmp(fileName, L"MiniA.exe") == 0 || wcscmp(fileName, L"minia.exe") == 0)
    {
        
        return true; 
    }

    
    LONG status;
    WINTRUST_FILE_INFO fileData;
    WINTRUST_DATA trustData;
    GUID actionGUID = WINTRUST_ACTION_GENERIC_VERIFY_V2;

    memset(&fileData, 0, sizeof(fileData));
    fileData.cbStruct = sizeof(WINTRUST_FILE_INFO);
    fileData.pcwszFilePath = filePath;
    fileData.hFile = NULL;
    fileData.pgKnownSubject = NULL;

    memset(&trustData, 0, sizeof(trustData));
    trustData.cbStruct = sizeof(WINTRUST_DATA);
    trustData.dwUIChoice = WTD_UI_NONE;
    trustData.fdwRevocationChecks = WTD_REVOKE_NONE;
    trustData.dwUnionChoice = WTD_CHOICE_FILE;
    trustData.pFile = &fileData;
    trustData.dwStateAction = WTD_STATEACTION_VERIFY;
    trustData.dwProvFlags = WTD_SAFER_FLAG;

    status = WinVerifyTrust(NULL, &actionGUID, &trustData);

    
    if (status != ERROR_SUCCESS)
    {
        DWORD error = GetLastError();
        CString errorMessage;
        errorMessage.Format(_T("ไม่สามารถตรวจสอบลายเซ็นต์ของไฟล์ %s ได้ (Error Code: %lu). เกมจะปิดลงทันที."), fileName, error);
        MessageBox(NULL, errorMessage, _T("ข้อผิดพลาดในการตรวจสอบลายเซ็นต์"), MB_OK | MB_ICONERROR);

        
        PostQuitMessage(0);
        return false;  
    }

    return true;  
}


// CGameClient2App

BEGIN_MESSAGE_MAP(CGameClient2App, CWinApp)
    ON_COMMAND(ID_HELP, OnHelp)
END_MESSAGE_MAP()

CGameClient2App::CGameClient2App()
    : m_bIsActive(TRUE)
    , m_bRedrawScreen(FALSE)
    , m_bShutDown(FALSE)
{
    BUG_TRAP::BugTrapInstall(std::string(_T("MiniA")));

    #ifdef CH_PARAM
    RANPARAM::emSERVICE_TYPE = EMSERVICE_CHINA;
    #endif
    #ifdef TH_PARAM
    RANPARAM::emSERVICE_TYPE = EMSERVICE_THAILAND;
    #endif
    // ... other service types

    SecureZeroMemory(m_szAppPath, sizeof(m_szAppPath));
}

CGameClient2App theApp;

BOOL CGameClient2App::InitInstance()
{
    AfxEnableControlContainer();
    SetAppPath();

    
    WCHAR filePath[MAX_PATH];
    GetModuleFileNameW(NULL, filePath, MAX_PATH);

    if (!VerifyDigitalSignature(filePath))
    {
        MessageBox(NULL, _T("Digital signature is invalid or missing."), _T("ระบบตรวจสอบความปลอดภัย"), MB_OK);
        return FALSE; 
    }

    // Hackshield initialization
    if (!hs_start() || !hs_start_service())
    {
        // MessageBox(NULL, "Hackshield initialization failed.", "Error", MB_OK);
        // return FALSE;
    }

    
    RANPARAM::LOAD(m_szAppPath);
    DXPARAMSET::INIT();

    RunAntiCheat();
    RANPARAM::SETZOOMOUTVALUE(350.0f);

    CString strCmdLine = m_lpCmdLine;
    STRUTIL::ClearSeparator();
    STRUTIL::RegisterSeparator("/");
    STRUTIL::RegisterSeparator(" ");

    CStringArray strCmdArray;
    STRUTIL::StringSeparate(strCmdLine, strCmdArray);

    BOOL bAPM = FALSE;
    for (int i = 0; i < strCmdArray.GetCount(); i++)
    {
        CString strTemp = strCmdArray.GetAt(i);
        if (strTemp.CompareNoCase("U4x7bY1w_ufDev") == 0)
        {
            bAPM = TRUE;
            break;
        }
    }

    if (!bAPM)
    {
        MessageBox(NULL, "Please use the launcher to play!", "Info", MB_OK);
        return FALSE;
    }

    GLOGIC::bGLOGIC_PACKFILE = FALSE;
    GLOGIC::bGLOGIC_ZIPFILE = TRUE;
    GLOGIC::bENGLIB_ZIPFILE = TRUE;

    DWORD dwDirectXVersion = 0;
    TCHAR strDirectXVersion[10];
    HRESULT hr = getdxversion(&dwDirectXVersion, strDirectXVersion, 10);

    if (hr == S_OK && dwDirectXVersion < 0x00090003)
    {
        MessageBox(NULL, "DirectX Version too old. Must install DirectX 9.0c", "Error", MB_OK);
        return FALSE;
    }

    TCHAR szFullPath[MAX_PATH] = { 0 };
    StringCchCopy(szFullPath, MAX_PATH, m_szAppPath);
    StringCchCat(szFullPath, MAX_PATH, SUBPATH::GUI_FILE_ROOT);

    CGameTextMan::GetInstance().SetPath(szFullPath);
    CGameTextMan::GetInstance().LoadText(RANPARAM::strGameWord.GetString(), CGameTextMan::EM_GAME_WORD, RANPARAM::bXML_USE);
    CGameTextMan::GetInstance().LoadText(RANPARAM::strGameInText.GetString(), CGameTextMan::EM_GAME_IN_TEXT, RANPARAM::bXML_USE);
    CGameTextMan::GetInstance().LoadText(RANPARAM::strGameExText.GetString(), CGameTextMan::EM_GAME_EX_TEXT, RANPARAM::bXML_USE);

    CGameClient2Wnd* pWnd = new CGameClient2Wnd();
    if (!pWnd->Create())
    {
        delete pWnd;
        return FALSE;
    }

    m_pWnd = pWnd;

    return TRUE;
}



bool CheckForKnownCheatSignatures()
{
    const BYTE cheatSignature[] = {
        0x7A, 0x4C, 0xA2, 0x9F, 0x5B, 0x1E, 0xD8, 0x3C,
        0xE1, 0xC4, 0xA7, 0x0F, 0x3D, 0x8E, 0xE2, 0x5A,
        0xC3, 0x77, 0xB4, 0x8A, 0xF9, 0x9D, 0x02, 0xE6  
    };
    const DWORD signatureLength = sizeof(cheatSignature) / sizeof(BYTE);
    
    
    HANDLE hProcess = GetCurrentProcess();
    SYSTEM_INFO sysInfo;
    GetSystemInfo(&sysInfo);
    LPVOID startAddress = sysInfo.lpMinimumApplicationAddress;
    LPVOID endAddress = sysInfo.lpMaximumApplicationAddress;

    for (LPVOID address = startAddress; address < endAddress; address = (LPBYTE)address + 4096) 
    {
        BYTE buffer[4096];
        SIZE_T bytesRead;
        if (ReadProcessMemory(hProcess, address, buffer, sizeof(buffer), &bytesRead) && bytesRead >= signatureLength)
        {
            for (SIZE_T i = 0; i <= bytesRead - signatureLength; i++)
            {
                if (memcmp(buffer + i, cheatSignature, signatureLength) == 0)
                {
                    return true; 
                }
            }
        }
    }
    return false;
}


BOOL IsHookedDLL(const char* dllName)
{
    HMODULE hModule = GetModuleHandleA(dllName);
    if (!hModule)
    {
        
        return TRUE;
    }

    MODULEINFO modInfo;
    
    if (!GetModuleInformation(GetCurrentProcess(), hModule, &modInfo, sizeof(MODULEINFO)))
    {
        
        return FALSE;
    }

    
    if (modInfo.SizeOfImage < 1024 * 50) 
    {
        return TRUE;
    }

    return FALSE;
}



BOOL IsHookedFunction(LPVOID funcAddress)
{
    MEMORY_BASIC_INFORMATION mbi;
    
    VirtualQuery(funcAddress, &mbi, sizeof(MEMORY_BASIC_INFORMATION));

    
    if (mbi.Protect == PAGE_EXECUTE_READ || mbi.Protect == PAGE_EXECUTE_READWRITE)
    {
        return FALSE; 
    }
    return TRUE; 
}



void CheckForDLLHooks()
{
    
    const char* dllsToCheck[] = { "user32.dll", "kernel32.dll", "d3d9.dll", "ntdll.dll" };

    for (int i = 0; i < sizeof(dllsToCheck) / sizeof(dllsToCheck[0]); ++i)
    {
        if (IsHookedDLL(dllsToCheck[i]))
        {
            
            MessageBox(NULL, "Illegal modification detected. Game will close.", "Security Alert", MB_OK);
            PostQuitMessage(0);
        }
    }

    
    if (IsHookedFunction((LPVOID)MessageBoxA))
    {
        MessageBox(NULL, "Function hook detected. Game will close.", "Security Alert", MB_OK);
        PostQuitMessage(0);
    }
}


void CGameClient2App::RunAntiCheat()
{

    CheckForDLLHooks();

    
    CProtection& cProtection = CProtection::GetInstance();

    if (cProtection.Pesudo_IsDebuggerPresent())
    {
        m_pWnd->PostMessage(WM_CLOSE, 0, 0);
    }

    if (cProtection.CONTEXTDebug.Dr0 || cProtection.CONTEXTDebug.Dr1 ||
        cProtection.CONTEXTDebug.Dr2 || cProtection.CONTEXTDebug.Dr3)
    {
        m_pWnd->PostMessage(WM_CLOSE, 0, 0);
    }
}
int CGameClient2App::ExitInstance()
{
    
    hs_stop();
    
    
    if (m_pWnd == NULL) {
    ExitInstance();
    return 0;
}

    
    return CWinApp::ExitInstance();
}


void CGameClient2App::SetAppPath()
{
    
    HMODULE hModule = GetModuleHandle(NULL);
    if (hModule != NULL)
    {
        
        GetModuleFileName(hModule, m_szAppPath, MAX_PATH);
        
        PathRemoveFileSpec(m_szAppPath);
        m_strAppPath = m_szAppPath; 
    }
    else
    {
        
        MessageBox(NULL, _T("Failed to get application path."), _T("Error"), MB_OK);
    }
}

void CGameClient2App::SetActive(BOOL bActive)
{
    m_bIsActive = bActive; 
}

int CGameClient2App::Run()
{
    MSG msg;
    BOOL bGotMsg;

    PeekMessage(&msg, NULL, 0, 0, PM_NOREMOVE);

    while (WM_QUIT != msg.message)
    {
        
        RunAntiCheat();

        if (m_bShutDown == TRUE || m_pWnd == NULL)
        {
            ExitInstance();
            return 0;
        }

        if (m_bIsActive)
            bGotMsg = PeekMessage(&msg, NULL, 0, 0, PM_REMOVE);
        else
            bGotMsg = GetMessage(&msg, NULL, 0, 0);

        if (bGotMsg)
        {
            TranslateMessage(&msg);
            DispatchMessage(&msg);

            if (!m_bIsActive && !m_bShutDown)
            {
                if (FAILED(m_pWnd->FrameMove3DEnvironment()))
                    m_pWnd->PostMessage(WM_CLOSE, 0, 0);
            }
        }
        else
        {
            if (m_bIsActive)
            {
                if (FAILED(m_pWnd->Render3DEnvironment()))
                    m_pWnd->PostMessage(WM_CLOSE, 0, 0);
            }
        }
    }

    ExitInstance();
    return static_cast<int>(msg.wParam);
}
