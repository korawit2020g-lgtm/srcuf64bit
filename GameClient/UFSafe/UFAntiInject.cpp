/*ufdev safe*/
//==============================================================================
//  UF Safe - anti-injection.
//    * ModuleBaseline(): records the set of modules present right after startup
//      (the legitimate game modules).
//    * CheckNewModules(): any module that appears later and is NOT loaded from
//      the Windows/System directories is treated as an injected DLL.
//    * CheckKnownTools(): a light, supplementary scan for well-known cheat
//      tool module/process names.
//
//  This is intentionally allow-list based on path (System32/SysWOW64/WinDir)
//  so normal Windows components that load on demand do not cause false hits.
//==============================================================================
#include "UFSafeInternal.h"
#include "Watchdog/UFGuardClient.h"
#include <tlhelp32.h>
#include <string.h>
#include <process.h>

namespace UFSafe
{
    enum { UF_MAX_BASE = 256 };

    static unsigned long s_baseHash[UF_MAX_BASE]; // hash of each baseline module path
    static int           s_baseCount = 0;

    static char s_winDir[MAX_PATH]    = {0};
    static char s_sysDir[MAX_PATH]    = {0};
    static char s_exeDir[MAX_PATH]    = {0};   // folder MiniA.exe lives in (game files)
    static int  s_dirsReady           = 0;

    // Substrings of modules that are commonly injected by LEGITIMATE software
    // (overlays, capture tools, antivirus). Allow-listed so normal players are
    // never killed. Tune this list from server logs before enabling kill.
    static const char* s_allow[] =
    {
        "discord", "overlay", "steam", "gameoverlay", "gameoverlayrenderer",
        "nvidia", "nvd3d", "nvspcap", "igdumd", "igd", "amd", "ati", "radeon",
        "rtss", "afterburner", "fraps", "bandicam", "obs",
        "easyanticheat", "battleye",                      // other AC runtimes
        "avast", "avghook", "kaspersky", "bdhk", "mbae",  // common AV hooks
        "aswhook", "nahimic", "sysfer",
        0
    };

    static void ToLowerA(char* s)
    {
        for (; *s; ++s)
            if (*s >= 'A' && *s <= 'Z') *s = (char)(*s - 'A' + 'a');
    }

    static unsigned long HashPath(const char* path)
    {
        char tmp[MAX_PATH];
        lstrcpynA(tmp, path, MAX_PATH);
        ToLowerA(tmp);
        return Crc32Calc(tmp, (unsigned long)strlen(tmp));
    }

    static void InitDirs()
    {
        if (s_dirsReady) return;
        GetWindowsDirectoryA(s_winDir, MAX_PATH);
        GetSystemDirectoryA(s_sysDir, MAX_PATH);

        // folder that MiniA.exe was launched from = the game's own files
        GetModuleFileNameA(0, s_exeDir, MAX_PATH);
        char* slash = strrchr(s_exeDir, '\\');
        if (slash) *slash = 0; else s_exeDir[0] = 0;

        ToLowerA(s_winDir);
        ToLowerA(s_sysDir);
        ToLowerA(s_exeDir);
        s_dirsReady = 1;
    }

    static int InAllowList(const char* lower)
    {
        for (int i = 0; s_allow[i]; ++i)
            if (strstr(lower, s_allow[i])) return 1;
        return 0;
    }

    // Baseline sealing: until sealed we trust the game's own folder (legit DLLs
    // are still loading during startup/login). Once sealed, the game folder is
    // NO LONGER blanket-trusted - only the modules actually present at seal time
    // are legit, so a cheat DLL dropped in the game dir and LoadLibrary'd at
    // runtime becomes "new + untrusted" and is caught.
    static DWORD s_baseTick    = 0;   // tick when the baseline was first taken
    static int   s_sealed      = 0;   // 1 = baseline finalized
    static int   s_injectArmed = 0;   // 1 = module/DLL inject checks are active
    static int   s_lastModCount = -1; // last observed module count (stability detect)
    static DWORD s_stableTick   = 0;  // tick when module count last changed

    static volatile LONG s_dllInjFlag = 0; // set by LdrRegisterDllNotification callback
    static PVOID         s_dllCookie  = 0;

    // true => module is trusted: Windows dirs, an allow-listed injector
    // (overlay/AV), and (only before sealing) the game's own folder.
    static int IsTrustedPath(const char* path)
    {
        InitDirs();
        char tmp[MAX_PATH];
        lstrcpynA(tmp, path, MAX_PATH);
        ToLowerA(tmp);
        if (s_winDir[0] && strstr(tmp, s_winDir)) return 1;
        if (s_sysDir[0] && strstr(tmp, s_sysDir)) return 1;
#if UFCFG_INJECT_SEAL
        if (!s_sealed && s_exeDir[0] && strstr(tmp, s_exeDir)) return 1;
#else
        if (s_exeDir[0] && strstr(tmp, s_exeDir)) return 1;
#endif
        if (InAllowList(tmp))                     return 1;
        return 0;
    }

    static int FindBaseline(unsigned long h)
    {
        for (int i = 0; i < s_baseCount; ++i)
            if (s_baseHash[i] == h) return 1;
        return 0;
    }

    static void SnapshotModules()
    {
        s_baseCount = 0;
        HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPMODULE, GetCurrentProcessId());
        if (snap == INVALID_HANDLE_VALUE) return;

        MODULEENTRY32 me;
        me.dwSize = sizeof(me);
        if (Module32First(snap, &me))
        {
            do
            {
                if (s_baseCount < UF_MAX_BASE)
                    s_baseHash[s_baseCount++] = HashPath(me.szExePath);
            }
            while (Module32Next(snap, &me));
        }
        CloseHandle(snap);
    }

    void ModuleBaseline()
    {
#if UFCFG_ANTIINJECT
        InitDirs();
#if UFCFG_INJECT_DEFER_GAME
        s_injectArmed  = 0;
        s_sealed       = 0;
        s_baseCount    = 0;
        s_baseTick     = GetTickCount();
        s_stableTick   = s_baseTick;
        s_lastModCount = 0;
#else
        SnapshotModules();
        s_baseTick     = GetTickCount();
        s_stableTick   = s_baseTick;
        s_lastModCount = s_baseCount;
        s_sealed       = 0;
        s_injectArmed  = 1;
#endif
#endif
    }

    // Re-capture every module currently loaded as the legit set, then stop
    // trusting the game folder (see IsTrustedPath). Triggered once loading has
    // settled (right after startup/login), so all legit DLLs are included.
    static void SealBaseline()
    {
        SnapshotModules();
        s_sealed = 1;
    }

    // Called when the player enters the game world (ChangeStage -> EM_STAGE_GAME).
    // Snapshots every module loaded so far, seals, then arms inject detection.
    void OnGameEnter()
    {
#if !UFCFG_ENABLE
        return;
#else
#if UFCFG_ANTIINJECT
        SnapshotModules();
        s_baseTick     = GetTickCount();
        s_stableTick   = s_baseTick;
        s_lastModCount = s_baseCount;
#if UFCFG_INJECT_SEAL || UFCFG_INJECT_DEFER_GAME
        s_sealed = 1;
#endif
#if UFCFG_INJECT_DEFER_GAME
        s_injectArmed = 1;
#endif
#if UFCFG_DLL_NOTIFY
        InterlockedExchange(&s_dllInjFlag, 0);
#endif
#endif

#if UFCFG_WATCHDOG && UFCFG_WATCHDOG_DEFER_GAME
        GuardClientStart();
#endif

#if UFCFG_APIHOOK
        // re-snapshot ws2_32 prologues after overlays (Steam/Discord) have loaded
        ApiHookBaseline();
#endif
#endif // UFCFG_ENABLE
    }

    int CheckNewModules()
    {
#if UFCFG_ANTIINJECT
#if UFCFG_INJECT_DEFER_GAME
        if (!s_injectArmed) return UF_OK;
#endif
        HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPMODULE, GetCurrentProcessId());
        if (snap == INVALID_HANDLE_VALUE) return UF_OK;

        int hit   = UF_OK;
        int count = 0;
        MODULEENTRY32 me;
        me.dwSize = sizeof(me);
        if (Module32First(snap, &me))
        {
            do
            {
                ++count;
                unsigned long h = HashPath(me.szExePath);
                if (FindBaseline(h)) continue;          // was present at startup
                if (IsTrustedPath(me.szExePath)) continue; // OS / game / allow-listed
                hit = UF_MODULE_INJECT;                 // unknown, untrusted module
            }
            while (hit == UF_OK && Module32Next(snap, &me));
        }
        CloseHandle(snap);

#if UFCFG_INJECT_SEAL
        // Auto-seal once DLL loading has settled (count stable) - this happens
        // right after startup/login, before in-game cheating. After sealing, the
        // game folder is no longer blanket-trusted (see IsTrustedPath), so a
        // cheat DLL LoadLibrary'd from the game dir at runtime is caught.
#if !UFCFG_INJECT_DEFER_GAME
        if (!s_sealed && hit == UF_OK)
        {
            DWORD now = GetTickCount();
            if (count != s_lastModCount) { s_lastModCount = count; s_stableTick = now; }

            int bMin    = (DWORD)(now - s_baseTick)   > (DWORD)UFCFG_INJECT_MIN_MS;
            int bStable = (DWORD)(now - s_stableTick) > (DWORD)UFCFG_INJECT_STABLE_MS;
            int bCap    = (DWORD)(now - s_baseTick)   > (DWORD)UFCFG_INJECT_MAX_MS;

            if ( (bStable && bMin) || bCap )
                SealBaseline();   // finalize legit module set
        }
#endif
#endif
        return hit;
#else
        return UF_OK;
#endif
    }

    //--------------------------------------------------------------------------
    // Supplementary: known cheat-tool names. This is a coarse, cheap pass; the
    // real anti-scan strength comes from UFGuardedValue + integrity + hook scan.
    //--------------------------------------------------------------------------
    static const char* s_badNames[] =
    {
        "cheatengine", "cheat engine", "ceserver", "vehdebug",
        "wpe pro", "wpepro", "rpe.exe", "wpespy",
        "ollydbg", "x64dbg", "x32dbg", "ida", "scylla",
        "artmoney", "tsearch", "speedhack",
        0
    };

    static int NameStartsWith(const char* lower, const char* prefix)
    {
        size_t n = strlen(prefix);
        if (!n) return 0;
        return strncmp(lower, prefix, n) == 0;
    }

    static int NameIsBad(const char* lower)
    {
        for (int i = 0; s_badNames[i]; ++i)
        {
            // Match process *name* prefix only (e.g. "ida" -> ida.exe, not nvidia*).
            if (NameStartsWith(lower, s_badNames[i])) return 1;
        }
        return 0;
    }

    int CheckKnownTools()
    {
#if UFCFG_ANTIINJECT && UFCFG_KNOWN_TOOLS
        HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
        if (snap == INVALID_HANDLE_VALUE) return UF_OK;

        int hit = UF_OK;
        PROCESSENTRY32 pe;
        pe.dwSize = sizeof(pe);
        if (Process32First(snap, &pe))
        {
            do
            {
                char tmp[MAX_PATH];
                lstrcpynA(tmp, pe.szExeFile, MAX_PATH);
                ToLowerA(tmp);
                if (NameIsBad(tmp)) { hit = UF_TOOL_PRESENT; }
            }
            while (hit == UF_OK && Process32Next(snap, &pe));
        }
        CloseHandle(snap);
        return hit;
#else
        return UF_OK;
#endif
    }

    //--------------------------------------------------------------------------
    // Known cheat KERNEL-DRIVER device objects. Modified CE that reads/writes
    // memory via a driver bypasses user-mode handle checks; if its device is
    // openable, the driver is loaded. (Names can be randomized by "modified" CE,
    // so this is a supplementary signal, not a guarantee.)
    //--------------------------------------------------------------------------
    static const char* s_cheatDevices[] =
    {
        "\\\\.\\DBKProcList64", "\\\\.\\DBK64", "\\\\.\\DBK32", "\\\\.\\dbk",
        "\\\\.\\CEDRIVER73", "\\\\.\\CEDRIVER72", "\\\\.\\CEDRIVER",
        "\\\\.\\kprocesshacker2", "\\\\.\\TitanHide", "\\\\.\\BlackBone",
        0
    };

    int CheckCheatDrivers()
    {
#if UFCFG_CHEAT_DRIVER
        for (int i = 0; s_cheatDevices[i]; ++i)
        {
            HANDLE h = CreateFileA(s_cheatDevices[i], 0, 0, 0, OPEN_EXISTING, 0, 0);
            if (h != INVALID_HANDLE_VALUE) { CloseHandle(h); return UF_CHEAT_DRIVER; }
        }
#endif
        return UF_OK;
    }

    //--------------------------------------------------------------------------
    // Injected-thread detection: a thread whose Win32 start address is not backed
    // by a mapped module (MEM_IMAGE) is running injected/manual-mapped code
    // (CreateRemoteThread, reflective/manual map). OFF by default because some
    // packers (Themida) run threads from private memory too - test first.
    //--------------------------------------------------------------------------
    typedef LONG (WINAPI *PFN_NtQIT)(HANDLE, ULONG, PVOID, ULONG, PULONG);
    #define UF_ThreadWin32StartAddress 9

    int CheckInjectedThreads()
    {
#if UFCFG_INJ_THREAD
        HMODULE hNt = GetModuleHandleA("ntdll.dll");
        PFN_NtQIT q = hNt ? (PFN_NtQIT)GetProcAddress(hNt, "NtQueryInformationThread") : 0;
        if (!q) return UF_OK;

        DWORD myPid = GetCurrentProcessId();
        DWORD myTid = GetCurrentThreadId();

        HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPTHREAD, 0);
        if (snap == INVALID_HANDLE_VALUE) return UF_OK;

        THREADENTRY32 te; te.dwSize = sizeof(te);
        int hit = UF_OK;
        if (Thread32First(snap, &te))
        {
            do
            {
                if (te.th32OwnerProcessID != myPid) continue;
                if (te.th32ThreadID == myTid)        continue;

                HANDLE h = OpenThread(THREAD_QUERY_INFORMATION, FALSE, te.th32ThreadID);
                if (!h) continue;

                DWORD_PTR start = 0; ULONG rl = 0;
                if (q(h, UF_ThreadWin32StartAddress, &start, sizeof(start), &rl) == 0 && start)
                {
                    MEMORY_BASIC_INFORMATION mbi;
                    ZeroMemory(&mbi, sizeof(mbi));
                    if (VirtualQuery((LPCVOID)start, &mbi, sizeof(mbi)))
                    {
                        if (mbi.Type != MEM_IMAGE) hit = UF_INJECT_THREAD;
                    }
                }
                CloseHandle(h);
            }
            while (hit == UF_OK && Thread32Next(snap, &te));
        }
        CloseHandle(snap);
        return hit;
#else
        return UF_OK;
#endif
    }

    //--------------------------------------------------------------------------
    // Instant DLL-load detection via LdrRegisterDllNotification (Vista+). Fires
    // the moment any DLL is mapped - catches LoadLibrary-based injection even if
    // it loads then unloads quickly (which the periodic module diff can miss).
    // The callback (runs under loader lock) does only string checks and sets a
    // flag; the monitor thread turns it into a report. XP: silently unavailable
    // (the polling module diff still covers it).
    //--------------------------------------------------------------------------
    typedef struct _UF_USTR { USHORT Length; USHORT MaximumLength; PWSTR Buffer; } UF_USTR;
    typedef struct _UF_LDR_NOTIF {
        ULONG Flags; const UF_USTR* FullDllName; const UF_USTR* BaseDllName;
        PVOID DllBase; ULONG SizeOfImage;
    } UF_LDR_NOTIF;
    typedef VOID (CALLBACK *UF_PLDR_NOTIF)(ULONG, const UF_LDR_NOTIF*, PVOID);
    typedef LONG (NTAPI *PFN_LdrReg)(ULONG, UF_PLDR_NOTIF, PVOID, PVOID*);

    // Report from a worker thread: the loader callback runs under the loader lock
    // and must not call TerminateProcess (or Sleep) inline.
    static unsigned __stdcall DllNotifyReportThread(void* /*p*/)
    {
        UFSafe::Report(UF_DLL_LOADED, "dllld");
        return 0;
    }

    static VOID CALLBACK UFDllNotifyCb(ULONG reason, const UF_LDR_NOTIF* d, PVOID)
    {
        if (reason != 1 || !d || !d->FullDllName || !d->FullDllName->Buffer) return; // 1=LOADED
        char path[MAX_PATH];
        int n = WideCharToMultiByte(CP_ACP, 0, d->FullDllName->Buffer,
                                    d->FullDllName->Length / 2, path, MAX_PATH - 1, 0, 0);
        if (n <= 0) return;
        path[n] = 0;
#if UFCFG_INJECT_DEFER_GAME
        if (!s_injectArmed) return;
#endif
        if (!IsTrustedPath(path))
        {
            InterlockedExchange(&s_dllInjFlag, 1);
            unsigned tid = 0;
            unsigned long h = (unsigned long)_beginthreadex(0, 0, DllNotifyReportThread, 0, 0, &tid);
            if (h) CloseHandle((HANDLE)h);
        }
    }

    void DllNotifyInit()
    {
#if UFCFG_DLL_NOTIFY
        InitDirs(); // cache trusted dirs before any callback can run
        HMODULE hNt = GetModuleHandleA("ntdll.dll");
        if (!hNt) return;
        PFN_LdrReg reg = (PFN_LdrReg)GetProcAddress(hNt, "LdrRegisterDllNotification");
        if (reg) reg(0, UFDllNotifyCb, 0, &s_dllCookie); // no-op on XP
#endif
    }

    int CheckDllNotifyFlag()
    {
#if UFCFG_DLL_NOTIFY
#if UFCFG_INJECT_DEFER_GAME
        if (!s_injectArmed) return UF_OK;
#endif
        if (InterlockedExchange(&s_dllInjFlag, 0)) return UF_DLL_LOADED;
#endif
        return UF_OK;
    }

    //--------------------------------------------------------------------------
    // Open-window scan: detect a cheat tool by its WINDOW TITLE even if the .exe
    // was renamed (e.g. CE renamed to steam.exe still shows "Cheat Engine 7.x").
    // To avoid false hits on a browser/editor showing those words, we skip
    // windows whose owning process is a browser/editor.
    //--------------------------------------------------------------------------
    static const char* s_cheatWindows[] =
    {
        "cheat engine", "ceserver", "ollydbg", "x64dbg", "x32dbg", "x96dbg",
        "immunity debugger", "wpe pro", "process hacker", "scylla",
        "artmoney", "tsearch", "t-search", "reclass", "memory hacking",
        0
    };
    static const char* s_winSkipProc[] =
    {
        "chrome.exe", "firefox.exe", "msedge.exe", "iexplore.exe", "opera.exe",
        "brave.exe", "vivaldi.exe", "explorer.exe", "code.exe", "notepad.exe",
        "notepad++.exe", "devenv.exe",
        0
    };

    static void PidToProcName(DWORD pid, char* out, int cap)
    {
        out[0] = 0;
        HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
        if (snap == INVALID_HANDLE_VALUE) return;
        PROCESSENTRY32 pe; pe.dwSize = sizeof(pe);
        if (Process32First(snap, &pe))
        {
            do {
                if (pe.th32ProcessID == pid)
                { lstrcpynA(out, pe.szExeFile, cap); break; }
            } while (Process32Next(snap, &pe));
        }
        CloseHandle(snap);
    }

    static int TitleIsCheat(const char* lower)
    {
        for (int i = 0; s_cheatWindows[i]; ++i)
            if (strstr(lower, s_cheatWindows[i])) return 1;
        return 0;
    }

    //--------------------------------------------------------------------------
    // Phase 3: window-class behavioral scan (resists renamed/retitled tools).
    //
    // We keep this conservative: match only classes that are strongly associated
    // with CE / memory editors, and still apply the "skip trusted hosts" filter
    // (browsers/editors) to avoid false positives.
    //--------------------------------------------------------------------------
    static const char* s_cheatWinClasses[] =
    {
        // Cheat Engine (Delphi/VCL) common top-level/major tool windows
        "tceform", "tmainformce", "tprocesslist", "tprocesslistform",
        "tmemorybrowser", "tmemoryviewform", "tmemoryviewer",
        "tfoundlist", "taddresslist", "tadvancedoptions",
        "tstructuredissect", "taobscan", "taobscanner",

        // ReClass variants often use these names in UI layers
        "reclass", "reclassnet",
        0
    };

    static int ClassIsCheat(const char* lowerClass)
    {
        for (int i = 0; s_cheatWinClasses[i]; ++i)
            if (strstr(lowerClass, s_cheatWinClasses[i])) return 1;
        return 0;
    }

    static BOOL CALLBACK CheatWinChildEnum(HWND hWnd, LPARAM lp)
    {
        // Child scan: look for CE-specific tool subwindows. This helps when the
        // top-level window class is generic but its key panes are not.
        char cls[128];
        int n = GetClassNameA(hWnd, cls, sizeof(cls) - 1);
        if (n <= 0) return TRUE;
        cls[n] = 0;
        ToLowerA(cls);
        if (ClassIsCheat(cls))
        {
            *(int*)lp = 1;
            return FALSE;
        }
        return TRUE;
    }

    static BOOL CALLBACK CheatWinEnum(HWND hWnd, LPARAM lp)
    {
        if (!IsWindowVisible(hWnd)) return TRUE;

        // First: class-based detection (survives renamed/retitled tools).
        // Use a conservative class allow-list to reduce false positives.
        char wcls[128];
        int cn = GetClassNameA(hWnd, wcls, sizeof(wcls) - 1);
        if (cn > 0)
        {
            wcls[cn] = 0;
            ToLowerA(wcls);
            if (ClassIsCheat(wcls))
            {
                DWORD pid = 0;
                GetWindowThreadProcessId(hWnd, &pid);
                char pname[MAX_PATH]; PidToProcName(pid, pname, sizeof(pname));
                ToLowerA(pname);
                for (int i = 0; s_winSkipProc[i]; ++i)
                    if (strstr(pname, s_winSkipProc[i])) return TRUE; // trusted host -> ignore

                *(int*)lp = 1;
                return FALSE;
            }
        }

        // Second: child-window class scan for CE subpanes (handles generic top-levels).
        // Only do this if the parent has a real caption OR is a top-level window
        // (we are enumerating top-levels anyway) - keep cost low.
        int chHit = 0;
        EnumChildWindows(hWnd, CheatWinChildEnum, (LPARAM)&chHit);
        if (chHit)
        {
            DWORD pid = 0;
            GetWindowThreadProcessId(hWnd, &pid);
            char pname[MAX_PATH]; PidToProcName(pid, pname, sizeof(pname));
            ToLowerA(pname);
            for (int i = 0; s_winSkipProc[i]; ++i)
                if (strstr(pname, s_winSkipProc[i])) return TRUE; // trusted host -> ignore

            *(int*)lp = 1;
            return FALSE;
        }

        char title[256];
        int n = GetWindowTextA(hWnd, title, sizeof(title) - 1);
        if (n <= 0) return TRUE;
        title[n] = 0;
        ToLowerA(title);
        if (!TitleIsCheat(title)) return TRUE;

        // suspicious title - make sure it is not a browser/editor showing the words
        DWORD pid = 0;
        GetWindowThreadProcessId(hWnd, &pid);
        char pname[MAX_PATH]; PidToProcName(pid, pname, sizeof(pname));
        ToLowerA(pname);
        for (int i = 0; s_winSkipProc[i]; ++i)
            if (strstr(pname, s_winSkipProc[i])) return TRUE;   // trusted host -> ignore

        *(int*)lp = 1;     // a real cheat-tool window
        return FALSE;      // stop enumerating
    }

    int CheckCheatWindows()
    {
#if UFCFG_WINDOW_SCAN
        int hit = 0;
        EnumWindows(CheatWinEnum, (LPARAM)&hit);
        if (hit) return UF_CHEAT_WINDOW;
#endif
        return UF_OK;
    }

    //--------------------------------------------------------------------------
    // KERNEL-cheat ENVIRONMENT detection (closest user-mode gets to a driver).
    // We cannot stop a kernel driver reading our memory, but we CAN detect the
    // conditions a kernel-mode CE needs and refuse to run.
    //--------------------------------------------------------------------------
    typedef LONG (WINAPI *PFN_NtQSI)(ULONG, PVOID, ULONG, PULONG);

    static PFN_NtQSI s_ntqsi     = 0;
    static int       s_ntqsiInit = 0;
    static PFN_NtQSI NtQSI()
    {
        if (!s_ntqsiInit)
        {
            s_ntqsiInit = 1;
            HMODULE h = GetModuleHandleA("ntdll.dll");
            if (h) s_ntqsi = (PFN_NtQSI)GetProcAddress(h, "NtQuerySystemInformation");
        }
        return s_ntqsi;
    }

    // SystemCodeIntegrityInformation = 103
    typedef struct { ULONG Length; ULONG CodeIntegrityOptions; } UF_SCI;
    int CheckTestSigning()
    {
#if UFCFG_KERNEL_SCAN
        PFN_NtQSI q = NtQSI();
        if (!q) return UF_OK;
        UF_SCI sci; sci.Length = sizeof(sci); sci.CodeIntegrityOptions = 0;
        if (q(103, &sci, sizeof(sci), 0) == 0)
        {
            // 0x02 = CODEINTEGRITY_OPTION_TESTSIGN (unsigned drivers allowed)
            if (sci.CodeIntegrityOptions & 0x02) return UF_TESTSIGNING;
        }
#endif
        return UF_OK;
    }

    // SystemKernelDebuggerInformation = 35
    typedef struct { BYTE KdEnabled; BYTE KdNotPresent; } UF_SKDI;
    int CheckKernelDebugger()
    {
#if UFCFG_KERNEL_SCAN
        PFN_NtQSI q = NtQSI();
        if (!q) return UF_OK;
        UF_SKDI skdi; skdi.KdEnabled = 0; skdi.KdNotPresent = 1;
        if (q(35, &skdi, sizeof(skdi), 0) == 0)
        {
            if (skdi.KdEnabled && !skdi.KdNotPresent) return UF_KERNEL_DBG;
        }
#endif
        return UF_OK;
    }

    //--------------------------------------------------------------------------
    // Loaded kernel-driver enumeration (SystemModuleInformation = 11). Baseline
    // at startup; flag a NEW driver that loads later from a non-system path
    // (a cheat .sys is usually dropped to temp/user space).
    //--------------------------------------------------------------------------
    enum { UF_MAX_DRV = 600 };
    static unsigned long s_drvBase[UF_MAX_DRV];
    static int           s_drvCount = 0;
    static int           s_drvReady = 0;

    typedef struct {
        ULONG  Reserved1; ULONG Reserved2;
        PVOID  ImageBase; ULONG ImageSize; ULONG Flags;
        USHORT LoadOrderIndex; USHORT InitOrderIndex; USHORT LoadCount; USHORT NameOffset;
        CHAR   ImageName[256];
    } UF_DRVINFO;
    typedef struct { ULONG Count; UF_DRVINFO Drv[1]; } UF_DRVLIST;

    static int DriverPathIsSystem(const char* lower)
    {
        // typical: \SystemRoot\System32\drivers\xxx.sys  or  \Windows\...
        if (strstr(lower, "\\system32\\drivers\\")) return 1;
        if (strstr(lower, "\\systemroot\\"))         return 1;
        if (strstr(lower, "\\windows\\"))            return 1;
        return 0;
    }

    // Enumerate drivers; for each call 'cb' style inline. Returns malloc'd buffer
    // (caller frees) or 0. *pcount set.
    static UF_DRVLIST* QueryDrivers()
    {
        PFN_NtQSI q = NtQSI();
        if (!q) return 0;
        ULONG size = 0x10000;
        BYTE* buf = (BYTE*)HeapAlloc(GetProcessHeap(), 0, size);
        if (!buf) return 0;
        for (;;)
        {
            ULONG need = 0;
            LONG st = q(11, buf, size, &need);
            if (st == (LONG)0xC0000004 || need > size)   // INFO_LENGTH_MISMATCH
            {
                ULONG ns = (need > size) ? (need + 0x4000) : (size * 2);
                BYTE* nb = (BYTE*)HeapReAlloc(GetProcessHeap(), 0, buf, ns);
                if (!nb || ns > 0x800000) { HeapFree(GetProcessHeap(), 0, buf); return 0; }
                buf = nb; size = ns; continue;
            }
            if (st < 0) { HeapFree(GetProcessHeap(), 0, buf); return 0; }
            break;
        }
        return (UF_DRVLIST*)buf;
    }

    void DriverBaseline()
    {
#if UFCFG_DRIVER_SCAN
        UF_DRVLIST* dl = QueryDrivers();
        if (!dl) return;
        s_drvCount = 0;
        for (ULONG i = 0; i < dl->Count && s_drvCount < UF_MAX_DRV; ++i)
            s_drvBase[s_drvCount++] = HashPath(dl->Drv[i].ImageName);
        s_drvReady = 1;
        HeapFree(GetProcessHeap(), 0, dl);
#endif
    }

    static int DrvInBaseline(unsigned long h)
    {
        for (int i = 0; i < s_drvCount; ++i)
            if (s_drvBase[i] == h) return 1;
        return 0;
    }

    int CheckNewDrivers()
    {
#if UFCFG_DRIVER_SCAN
        if (!s_drvReady) return UF_OK;
        UF_DRVLIST* dl = QueryDrivers();
        if (!dl) return UF_OK;

        int hit = UF_OK;
        for (ULONG i = 0; i < dl->Count; ++i)
        {
            unsigned long h = HashPath(dl->Drv[i].ImageName);
            if (DrvInBaseline(h)) continue;            // present at startup

            char tmp[260];
            lstrcpynA(tmp, dl->Drv[i].ImageName, sizeof(tmp));
            ToLowerA(tmp);
            if (DriverPathIsSystem(tmp)) continue;     // OS driver dir (legit on-demand)
            if (InAllowList(tmp))        continue;     // allow-listed vendor driver

            hit = UF_DRIVER_NEW;                        // new, non-system driver -> cheat .sys
            break;
        }
        HeapFree(GetProcessHeap(), 0, dl);
        return hit;
#else
        return UF_OK;
#endif
    }
}
