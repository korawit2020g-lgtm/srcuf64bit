/*ufdev safe*/
//==============================================================================
//  UF Safe - UFSafeGuard.exe (standalone user-mode watchdog).
//
//  Started by MiniA.exe with:  UFSafeGuard.exe <shmName> <tokenHex> <gamePid>
//
//  What it does that the in-process module cannot:
//    1. Detect a FULL-PROCESS FREEZE (e.g. Cheat Engine "Pause the process"):
//       the game's heartbeat (gameSeq) stops advancing while the process is
//       still alive -> the game was suspended to edit memory. The watchdog
//       reports and terminates the game (the game itself is frozen and cannot).
//    2. Detect a FOREIGN MEMORY HANDLE: scan the system handle table for any
//       OTHER process holding a handle to the game with VM_READ / VM_WRITE /
//       VM_OPERATION access -> a scanner/trainer (CE etc.) has opened us.
//
//  Resource use: mostly Sleep(1s). The handle scan runs every ~5s. Tiny exe.
//  Build: Win32 console/subsystem:windows app, VS2003, no MFC. No extra libs
//         beyond wininet (resolved via #pragma).
//==============================================================================
#define WIN32_LEAN_AND_MEAN
#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0500
#endif
#ifndef WINVER
#define WINVER 0x0500
#endif
#include <windows.h>
#include <wininet.h>
#include <tlhelp32.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <process.h>
#include "../UFSafeConfig.h"
#include "UFGuardShared.h"

#pragma comment(lib, "wininet.lib")

// ---- server reporting (same scheme as the in-game UFReport) ----------------
#define WD_REPORT_HOST  "ac.yourdomain.com"
#define WD_REPORT_PORT  80
#define WD_REPORT_PATH  "/ufsafe/report"

static void Report(int code, const char* detail)
{
#if UFCFG_LOCAL_LOG
    char path[MAX_PATH];
    if (GetModuleFileNameA(0, path, MAX_PATH))
    {
        char* slash = strrchr(path, '\\');
        if (slash) slash[1] = 0;
        else path[0] = 0;
        lstrcatA(path, "UFSafeGuard.log");

        FILE* f = fopen(path, "a");
        if (f)
        {
            SYSTEMTIME st;
            GetLocalTime(&st);
            fprintf(f, "[%04u-%02u-%02u %02u:%02u:%02u] code=%d detail=%s\n",
                    st.wYear, st.wMonth, st.wDay,
                    st.wHour, st.wMinute, st.wSecond,
                    code, detail ? detail : "-");
            fclose(f);
        }
    }
#endif

    char host[64]; DWORD n = sizeof(host);
    if (!GetComputerNameA(host, &n)) lstrcpynA(host, "unknown", sizeof(host));

    char url[512];
    _snprintf(url, sizeof(url), "http://%s:%d%s?c=%d&m=%s&d=%s&src=wd",
              WD_REPORT_HOST, WD_REPORT_PORT, WD_REPORT_PATH, code, host, detail);
    url[sizeof(url) - 1] = 0;

    HINTERNET hNet = InternetOpenA("ufsg", INTERNET_OPEN_TYPE_PRECONFIG, 0, 0, 0);
    if (hNet)
    {
        DWORD to = 2500;
        InternetSetOptionA(hNet, INTERNET_OPTION_CONNECT_TIMEOUT, &to, sizeof(to));
        InternetSetOptionA(hNet, INTERNET_OPTION_RECEIVE_TIMEOUT, &to, sizeof(to));
        HINTERNET hUrl = InternetOpenUrlA(hNet, url, 0, 0,
                            INTERNET_FLAG_NO_CACHE_WRITE | INTERNET_FLAG_NO_UI |
                            INTERNET_FLAG_RELOAD, 0);
        if (hUrl) { char b[32]; DWORD g = 0; InternetReadFile(hUrl, b, sizeof(b), &g); InternetCloseHandle(hUrl); }
        InternetCloseHandle(hNet);
    }
}

// ---- native handle enumeration (resolved dynamically) ----------------------
typedef LONG NTSTATUS_;
#define UF_SystemHandleInformation 0x10
#define UF_STATUS_INFO_LEN_MISMATCH ((NTSTATUS_)0xC0000004L)

typedef struct {
    USHORT  UniqueProcessId;
    USHORT  CreatorBackTraceIndex;
    UCHAR   ObjectTypeIndex;
    UCHAR   HandleAttributes;
    USHORT  HandleValue;
    PVOID   Object;
    ULONG   GrantedAccess;
} UF_SYSTEM_HANDLE;

typedef struct {
    ULONG            NumberOfHandles;
    UF_SYSTEM_HANDLE Handles[1];
} UF_SYSTEM_HANDLE_INFORMATION;

typedef NTSTATUS_ (WINAPI *PFN_NtQSI)(ULONG, PVOID, ULONG, PULONG);
typedef DWORD (WINAPI *PFN_GetProcessId)(HANDLE); // XP SP1+; resolved dynamically

// dangerous accesses that a scanner/trainer/suspender needs against the game
#define UF_PROCESS_VM_OPERATION   0x0008
#define UF_PROCESS_VM_READ        0x0010
#define UF_PROCESS_VM_WRITE       0x0020
#define UF_PROCESS_SUSPEND_RESUME 0x0800

static PFN_NtQSI        g_NtQSI = 0;
static PFN_GetProcessId g_GetProcessId = 0;

static DWORD GetParentProcessId(DWORD pid)
{
    DWORD parent = 0;
    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snap == INVALID_HANDLE_VALUE) return 0;

    PROCESSENTRY32 pe;
    pe.dwSize = sizeof(pe);
    if (Process32First(snap, &pe))
    {
        do
        {
            if (pe.th32ProcessID == pid)
            {
                parent = pe.th32ParentProcessID;
                break;
            }
        } while (Process32Next(snap, &pe));
    }
    CloseHandle(snap);
    return parent;
}

static void GetProcessExeName(DWORD pid, char* out, int cap)
{
    out[0] = 0;
    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snap == INVALID_HANDLE_VALUE) return;

    PROCESSENTRY32 pe;
    pe.dwSize = sizeof(pe);
    if (Process32First(snap, &pe))
    {
        do
        {
            if (pe.th32ProcessID == pid)
            {
                lstrcpynA(out, pe.szExeFile, cap);
                break;
            }
        } while (Process32Next(snap, &pe));
    }
    CloseHandle(snap);
}

// Launcher / shell / patcher often keep a process handle after CreateProcess.
// Update.EXE (Ran patcher) launches MiniA.exe with app_run after patching.
static int OwnerIsTrustedHolder(DWORD ownerPid)
{
    char name[MAX_PATH];
    GetProcessExeName(ownerPid, name, sizeof(name));
    if (!name[0]) return 0;
    for (char* p = name; *p; ++p)
        if (*p >= 'A' && *p <= 'Z') *p = (char)(*p - 'A' + 'a');

    static const char* trust[] =
    {
        "explorer.exe", "cmd.exe", "conhost.exe",
        "update.exe", "update",           // Ran patcher / launcher (Update.EXE)
        "launcher", "autopatch", "patch", "bootstrap", "updater",
        "startgame", "gamestart", "ranonline", "rlauncher", "minia",
        0
    };
    for (int i = 0; trust[i]; ++i)
    {
        if (strstr(name, trust[i])) return 1;
    }
    return 0;
}

// Returns 1 if some process OTHER than ourselves holds a handle to gamePid
// granting VM read/write/operation. Best-effort; failures are treated as clean.
// skipOwnerPid: ignore handles held by this process (e.g. launcher parent).
static int ForeignHandleToGame(DWORD gamePid, DWORD myPid, DWORD skipOwnerPid)
{
    if (!g_NtQSI) return 0;

    ULONG size = 0x10000;
    BYTE* buf = (BYTE*)malloc(size);
    if (!buf) return 0;

    NTSTATUS_ st;
    for (;;)
    {
        ULONG need = 0;
        st = g_NtQSI(UF_SystemHandleInformation, buf, size, &need);
        if (st == UF_STATUS_INFO_LEN_MISMATCH || (need > size))
        {
            ULONG ns = (need > size) ? (need + 0x10000) : (size * 2);
            BYTE* nb = (BYTE*)realloc(buf, ns);
            if (!nb) { free(buf); return 0; }
            buf = nb; size = ns;
            if (size > 0x4000000) { free(buf); return 0; } // cap 64MB, give up
            continue;
        }
        break;
    }
    if (st < 0) { free(buf); return 0; }

    UF_SYSTEM_HANDLE_INFORMATION* info = (UF_SYSTEM_HANDLE_INFORMATION*)buf;
    int hit = 0;
    const ULONG dangerous = UF_PROCESS_VM_READ | UF_PROCESS_VM_WRITE |
                            UF_PROCESS_VM_OPERATION | UF_PROCESS_SUSPEND_RESUME;

    // The handle table doesn't directly say the *target* pid of a process
    // handle, so we open each suspect handle's owner and compare. To stay cheap
    // we only inspect handles whose granted access includes a dangerous bit and
    // whose owner is neither the game nor ourselves, then verify via duplication.
    for (ULONG i = 0; i < info->NumberOfHandles; ++i)
    {
        UF_SYSTEM_HANDLE* h = &info->Handles[i];
        if ((h->GrantedAccess & dangerous) == 0) continue;
        DWORD owner = (DWORD)h->UniqueProcessId;
        if (owner == gamePid || owner == myPid) continue;
        if (skipOwnerPid && owner == skipOwnerPid) continue;
        if (OwnerIsTrustedHolder(owner)) continue;

        HANDLE hOwner = OpenProcess(PROCESS_DUP_HANDLE, FALSE, owner);
        if (!hOwner) continue;

        HANDLE dup = 0;
        if (DuplicateHandle(hOwner, (HANDLE)(DWORD_PTR)h->HandleValue,
                            GetCurrentProcess(), &dup, 0, FALSE, DUPLICATE_SAME_ACCESS))
        {
            // is this duplicated handle a process handle pointing at the game?
            DWORD targetPid = g_GetProcessId ? g_GetProcessId(dup) : 0;
            if (targetPid == gamePid)
                hit = 1;
            CloseHandle(dup);
        }
        CloseHandle(hOwner);
        if (hit) break;
    }

    free(buf);
    return hit;
}

// ---- DIRECT suspend detection ----------------------------------------------
// Catches the "suspend the whole process, edit with CE, resume" attack even for
// short suspends (the heartbeat-timeout method only catches long freezes).
// For each thread of the game we probe its suspend count without changing state:
// SuspendThread returns the PREVIOUS count, then we ResumeThread to restore it
// exactly. A previous count > 0 means someone (a suspender / CE) froze it.
// Works regardless of OS version (no struct parsing). Net effect on a running
// thread is zero (suspend+resume in the same breath).
static int AnyGameThreadSuspended(DWORD gamePid)
{
    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPTHREAD, 0);
    if (snap == INVALID_HANDLE_VALUE) return 0;

    THREADENTRY32 te;
    te.dwSize = sizeof(te);
    int suspended = 0;

    if (Thread32First(snap, &te))
    {
        do
        {
            if (te.th32OwnerProcessID != gamePid) continue;

            HANDLE h = OpenThread(THREAD_SUSPEND_RESUME, FALSE, te.th32ThreadID);
            if (!h) continue;

            DWORD prev = SuspendThread(h);          // returns previous count
            if (prev != (DWORD)-1)
            {
                ResumeThread(h);                    // restore to exactly prev
                if (prev > 0) suspended = 1;        // was already frozen
            }
            CloseHandle(h);
        }
        while (!suspended && Thread32Next(snap, &te));
    }
    CloseHandle(snap);
    return suspended;
}

// ---- open cheat-tool WINDOW detection (runs in the user's session) ----------
/*ufdev safe*/
#pragma comment(lib, "user32.lib")

static const char* s_wdCheatWin[] =
{
    "cheat engine", "ceserver", "ollydbg", "x64dbg", "x32dbg", "x96dbg",
    "immunity debugger", "wpe pro", "process hacker", "scylla",
    "artmoney", "tsearch", "t-search", "reclass", "memory hacking",
    0
};
static const char* s_wdSkipProc[] =
{
    "chrome.exe", "firefox.exe", "msedge.exe", "iexplore.exe", "opera.exe",
    "brave.exe", "vivaldi.exe", "explorer.exe", "code.exe", "notepad.exe",
    "notepad++.exe", "devenv.exe",
    0
};

static void WdLower(char* s) { for (; *s; ++s) if (*s>='A'&&*s<='Z') *s=(char)(*s-'A'+'a'); }

static void WdPidName(DWORD pid, char* out, int cap)
{
    out[0] = 0;
    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snap == INVALID_HANDLE_VALUE) return;
    PROCESSENTRY32 pe; pe.dwSize = sizeof(pe);
    if (Process32First(snap, &pe))
    { do { if (pe.th32ProcessID==pid) { lstrcpynA(out, pe.szExeFile, cap); break; } }
      while (Process32Next(snap, &pe)); }
    CloseHandle(snap);
}

static BOOL CALLBACK WdCheatWinEnum(HWND hWnd, LPARAM lp)
{
    if (!IsWindowVisible(hWnd)) return TRUE;
    char title[256];
    int n = GetWindowTextA(hWnd, title, sizeof(title)-1);
    if (n <= 0) return TRUE;
    title[n] = 0; WdLower(title);

    int match = 0;
    for (int i = 0; s_wdCheatWin[i]; ++i) if (strstr(title, s_wdCheatWin[i])) { match = 1; break; }
    if (!match) return TRUE;

    DWORD pid = 0; GetWindowThreadProcessId(hWnd, &pid);
    char pname[MAX_PATH]; WdPidName(pid, pname, sizeof(pname)); WdLower(pname);
    for (int j = 0; s_wdSkipProc[j]; ++j) if (strstr(pname, s_wdSkipProc[j])) return TRUE; // browser/editor

    *(int*)lp = 1;
    return FALSE;
}

static int WdCheatWindowOpen()
{
    int hit = 0;
    EnumWindows(WdCheatWinEnum, (LPARAM)&hit);
    return hit;
}

/*ufdev safe*/
static void ResolveNtApis()
{
    HMODULE hNt = GetModuleHandleA("ntdll.dll");
    if (hNt) g_NtQSI = (PFN_NtQSI)GetProcAddress(hNt, "NtQuerySystemInformation");
    HMODULE hK32 = GetModuleHandleA("kernel32.dll");
    if (hK32) g_GetProcessId = (PFN_GetProcessId)GetProcAddress(hK32, "GetProcessId");
}

// Bump guardSeq on its own timer so a slow handle scan cannot stall the heartbeat.
static volatile LONG g_wdBeatRun = 0;

static unsigned __stdcall WdBeatThread(void* p)
{
    UFGuardShared* shm = (UFGuardShared*)p;
    while (InterlockedCompareExchange(&g_wdBeatRun, 1, 1) == 1)
    {
        InterlockedIncrement(&shm->guardSeq);
        shm->guardTick = GetTickCount();
        Sleep(UFG_TICK_MS);
    }
    return 0;
}

// ---- child-process watchdog (launched by the game with shm/token/pid) -------
/*ufdev safe*/
static int ChildWatchdog(const char* shmName, const char* tokenHex, DWORD gamePid)
{
    // open the shared block created by the game
    HANDLE map = OpenFileMappingA(FILE_MAP_ALL_ACCESS, FALSE, shmName);
    if (!map) return 0;
    UFGuardShared* shm = (UFGuardShared*)MapViewOfFile(map, FILE_MAP_ALL_ACCESS, 0, 0, sizeof(UFGuardShared));
    if (!shm) { CloseHandle(map); return 0; }

    if (shm->magic != UFG_MAGIC || shm->gamePid != gamePid)
    { UnmapViewOfFile(shm); CloseHandle(map); return 0; }

    // verify token (defends against a spoofed shared block)
    int ok = 1;
    for (int i = 0; i < UFG_TOKEN_BYTES; ++i)
    {
        char h[3]; h[0] = tokenHex[i*2]; h[1] = tokenHex[i*2+1]; h[2] = 0;
        if (shm->token[i] != (BYTE)strtol(h, 0, 16)) { ok = 0; break; }
    }
    if (!ok) { UnmapViewOfFile(shm); CloseHandle(map); return 0; }

    HANDLE hGame = OpenProcess(SYNCHRONIZE | PROCESS_TERMINATE | PROCESS_QUERY_INFORMATION,
                               FALSE, gamePid);
    if (!hGame) { UnmapViewOfFile(shm); CloseHandle(map); return 0; }

    shm->guardPid   = GetCurrentProcessId();
    shm->guardReady = 1;

    InterlockedExchange(&g_wdBeatRun, 1);
    unsigned beatTid = 0;
    HANDLE hBeat = (HANDLE)_beginthreadex(0, 0, WdBeatThread, shm, 0, &beatTid);

#if UFCFG_WATCHDOG_FREEZE
    LONG  lastGameSeq = shm->gameSeq;
    DWORD lastMoveTk  = GetTickCount();
#endif
    DWORD lastScanTk  = 0;
    DWORD myPid       = GetCurrentProcessId();
    DWORD parentPid   = GetParentProcessId(gamePid);

    for (;;)
    {
        // game exited normally? then we're done.
        if (WaitForSingleObject(hGame, 0) == WAIT_OBJECT_0)
            break;

        DWORD now = GetTickCount();

        // ---- freeze detection ----------------------------------------------
#if UFCFG_WATCHDOG_FREEZE
        LONG gs = shm->gameSeq;
        if (gs != lastGameSeq) { lastGameSeq = gs; lastMoveTk = now; }
        else if ((DWORD)(now - lastMoveTk) > UFG_FREEZE_MS)
        {
            shm->killFlag = UFG_FLAG_FREEZE;
            Report(1008, "freeze");   // UF_PROC_FROZEN
            Sleep(800);               // let game heartbeat log wd-freeze
            TerminateProcess(hGame, 0xE0001008);
            break;
        }
#endif

        // ---- DIRECT suspend detection (every cycle, version-independent) ----
#if UFCFG_WATCHDOG_SUSPEND
        if (AnyGameThreadSuspended(gamePid))
        {
            shm->killFlag = UFG_FLAG_FREEZE;
            Report(1008, "suspend");   // UF_PROC_FROZEN
            Sleep(800);
            TerminateProcess(hGame, 0xE0001008);
            break;
        }
#endif

        // ---- open cheat-tool window on the desktop (user session) ----------
#if UFCFG_WINDOW_SCAN
        if (WdCheatWindowOpen())
        {
            Report(3011, "cewin");     // UF_CHEAT_WINDOW
            TerminateProcess(hGame, 0xE0003011);
            break;
        }
#endif

        // ---- foreign memory handle scan (throttled) ------------------------
#if UFCFG_WATCHDOG_FOREIGN
        if ((DWORD)(now - lastScanTk) > UFG_HANDLE_SCAN_MS)
        {
            lastScanTk = now;
            if (ForeignHandleToGame(gamePid, myPid, parentPid))
            {
                shm->killFlag = UFG_FLAG_FOREIGN;   // let the game self-report too
                Report(3004, "foreign");            // UF_FOREIGN_HANDLE
                // give the game a moment to log, then ensure it cannot be used
                Sleep(1200);
                TerminateProcess(hGame, 0xE0003004);
                break;
            }
        }
#endif

        Sleep(UFG_SUSPEND_SCAN_MS);
    }

    InterlockedExchange(&g_wdBeatRun, 0);
    if (hBeat) { WaitForSingleObject(hBeat, 2000); CloseHandle(hBeat); }

    shm->guardReady = 0;
    CloseHandle(hGame);
    UnmapViewOfFile(shm);
    CloseHandle(map);
    return 0;
}

//==============================================================================
//  /*ufdev safe*/  SYSTEM-service mode
//  Installed once by an admin:  UFSafeGuard.exe --install
//  Runs as LocalSystem, watches every MiniA.exe, and applies the same suspend +
//  foreign-handle checks with SYSTEM privileges (harder to kill; can see/open
//  things a same-user watchdog cannot). Coexists with the child-process mode.
//==============================================================================
#include <winsvc.h>
#pragma comment(lib, "advapi32.lib")

#define UFG_SVC_NAME     "UFSafeGuardSvc"
#define UFG_SVC_DISPLAY  "UF Safe Guard"
#define UFG_GAME_EXE     "MiniA.exe"
#define UFG_SVC_LOOP_MS  1000

static SERVICE_STATUS_HANDLE g_ssh = 0;
static SERVICE_STATUS        g_ss;
static HANDLE                g_stopEvent = 0;

/*ufdev safe*/
static void InstallService()
{
    char path[MAX_PATH];   GetModuleFileNameA(0, path, MAX_PATH);
    char quoted[MAX_PATH+4];
    _snprintf(quoted, sizeof(quoted), "\"%s\"", path);
    quoted[sizeof(quoted)-1] = 0;

    SC_HANDLE scm = OpenSCManagerA(0, 0, SC_MANAGER_ALL_ACCESS);
    if (!scm) return;

    SC_HANDLE svc = CreateServiceA(scm, UFG_SVC_NAME, UFG_SVC_DISPLAY,
                                   SERVICE_ALL_ACCESS, SERVICE_WIN32_OWN_PROCESS,
                                   SERVICE_AUTO_START, SERVICE_ERROR_NORMAL,
                                   quoted, 0, 0, 0, 0 /*LocalSystem*/, 0);
    if (!svc) svc = OpenServiceA(scm, UFG_SVC_NAME, SERVICE_ALL_ACCESS); // already installed
    if (svc) { StartServiceA(svc, 0, 0); CloseServiceHandle(svc); }
    CloseServiceHandle(scm);
}

/*ufdev safe*/
static void UninstallService()
{
    SC_HANDLE scm = OpenSCManagerA(0, 0, SC_MANAGER_ALL_ACCESS);
    if (!scm) return;
    SC_HANDLE svc = OpenServiceA(scm, UFG_SVC_NAME, SERVICE_ALL_ACCESS);
    if (svc)
    {
        SERVICE_STATUS ss;
        ControlService(svc, SERVICE_CONTROL_STOP, &ss);
        DeleteService(svc);
        CloseServiceHandle(svc);
    }
    CloseServiceHandle(scm);
}

static void WINAPI SvcCtrlHandler(DWORD ctrl)
{
    if (ctrl == SERVICE_CONTROL_STOP || ctrl == SERVICE_CONTROL_SHUTDOWN)
    {
        g_ss.dwCurrentState = SERVICE_STOP_PENDING;
        SetServiceStatus(g_ssh, &g_ss);
        if (g_stopEvent) SetEvent(g_stopEvent);
    }
}

// Watch every MiniA.exe with SYSTEM rights and terminate on tamper.
/*ufdev safe*/
static void ServiceMonitorLoop()
{
    DWORD myPid    = GetCurrentProcessId();
    DWORD lastScan = 0;

    while (WaitForSingleObject(g_stopEvent, UFG_SVC_LOOP_MS) == WAIT_TIMEOUT)
    {
        int doScan = ((DWORD)(GetTickCount() - lastScan) > UFG_HANDLE_SCAN_MS);
        if (doScan) lastScan = GetTickCount();

        HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
        if (snap == INVALID_HANDLE_VALUE) continue;

        PROCESSENTRY32 pe; pe.dwSize = sizeof(pe);
        if (Process32First(snap, &pe))
        {
            do
            {
                if (lstrcmpiA(pe.szExeFile, UFG_GAME_EXE) != 0) continue;
                DWORD pid = pe.th32ProcessID;

                HANDLE hGame = OpenProcess(SYNCHRONIZE | PROCESS_TERMINATE |
                                           PROCESS_QUERY_INFORMATION, FALSE, pid);
                if (!hGame) continue;

                int bad = 0;
#if UFCFG_WATCHDOG_SUSPEND
                if (AnyGameThreadSuspended(pid))
                { Report(1008, "svc-suspend"); bad = 1; }
#endif
#if UFCFG_WATCHDOG_FOREIGN
                else if (doScan && ForeignHandleToGame(pid, myPid, 0))
                { Report(3004, "svc-foreign"); bad = 1; }
#endif

                if (bad) TerminateProcess(hGame, 0xE0009000);
                CloseHandle(hGame);
            }
            while (Process32Next(snap, &pe));
        }
        CloseHandle(snap);
    }
}

static void WINAPI SvcMain(DWORD, LPSTR*)
{
    g_ssh = RegisterServiceCtrlHandlerA(UFG_SVC_NAME, SvcCtrlHandler);
    if (!g_ssh) return;

    ZeroMemory(&g_ss, sizeof(g_ss));
    g_ss.dwServiceType  = SERVICE_WIN32_OWN_PROCESS;
    g_ss.dwCurrentState = SERVICE_START_PENDING;
    SetServiceStatus(g_ssh, &g_ss);

    g_stopEvent = CreateEventA(0, TRUE, FALSE, 0);
    ResolveNtApis();

    g_ss.dwCurrentState     = SERVICE_RUNNING;
    g_ss.dwControlsAccepted = SERVICE_ACCEPT_STOP | SERVICE_ACCEPT_SHUTDOWN;
    SetServiceStatus(g_ssh, &g_ss);

    ServiceMonitorLoop();

    g_ss.dwCurrentState = SERVICE_STOPPED;
    SetServiceStatus(g_ssh, &g_ss);
    if (g_stopEvent) { CloseHandle(g_stopEvent); g_stopEvent = 0; }
}

//==============================================================================
//  /*ufdev safe*/  entry point - mode dispatch
//    UFSafeGuard.exe --install / --uninstall   -> manage the SYSTEM service
//    UFSafeGuard.exe <shm> <token> <pid>       -> child watchdog (game-launched)
//    UFSafeGuard.exe   (started by the SCM)     -> run as the service
//==============================================================================
int APIENTRY WinMain(HINSTANCE, HINSTANCE, LPSTR, int)
{
    if (__argc >= 2)
    {
        if (lstrcmpiA(__argv[1], "--install")   == 0) { InstallService();   return 0; }
        if (lstrcmpiA(__argv[1], "--uninstall") == 0) { UninstallService(); return 0; }
    }

    ResolveNtApis();

    if (__argc == 4)   // game-launched child watchdog
        return ChildWatchdog(__argv[1], __argv[2], (DWORD)strtoul(__argv[3], 0, 10));

    // started by the Service Control Manager -> run as a service
    SERVICE_TABLE_ENTRYA ste[2];
    ste[0].lpServiceName = (LPSTR)UFG_SVC_NAME;
    ste[0].lpServiceProc = SvcMain;
    ste[1].lpServiceName = 0;
    ste[1].lpServiceProc = 0;
    StartServiceCtrlDispatcherA(ste);
    return 0;
}
