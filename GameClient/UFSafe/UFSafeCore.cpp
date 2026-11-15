/*ufdev safe*/
//==============================================================================
//  UF Safe - core orchestration.
//  Runs the synchronous startup checks, records all baselines, then launches a
//  SINGLE low-priority monitor thread. The thread sleeps a randomized interval
//  between cycles and runs only a rotating subset of checks per cycle, so the
//  average CPU cost is effectively zero and there is no frame-rate impact.
//==============================================================================
#include "UFSafeInternal.h"
#include "UFNtApi.h"
#include "Watchdog/UFGuardClient.h"
#include <aclapi.h>
#include <stdlib.h>
#include <process.h>

#pragma comment(lib, "advapi32.lib")

namespace UFSafe
{
    static volatile LONG s_running    = 0;
    static HANDLE        s_thread      = 0;
    static HANDLE        s_tripThread  = 0;
    static int           s_aclApplied  = 0;   // 1 = our deny-ACE was installed

    unsigned long RandRange(unsigned long lo, unsigned long hi)
    {
        if (hi <= lo) return lo;
        return lo + (unsigned long)(rand() % (int)(hi - lo + 1));
    }

    // Run one detection result through the central response path.
    static int Fire(int code, const char* detail)
    {
        if (code != UF_OK)
        {
            UFSafe::Report(code, detail);
            return 1;
        }
        return 0;
    }

    // Cheap checks executed every cycle.
    static int RunFastChecks()
    {
        if (Fire(CheckPebDebug(),       "peb"))    return 1;
        if (Fire(CheckRemoteDebugger(), "remote")) return 1;
        if (Fire(CheckNativeDebug(),    "ntqip"))  return 1;
        if (Fire(CheckTiming(),         "timing")) return 1;
        if (Fire(CheckHwBreakpoints(),  "hwbp"))   return 1;
        if (Fire(CheckApiHooks(),       "apihook")) return 1;
        return 0;
    }

    // Medium checks - every 2nd cycle.
    static int RunMediumChecks()
    {
        if (Fire(CheckNewModules(),   "inject"))  return 1;
        if (Fire(CheckDllNotifyFlag(),"dllld"))   return 1;
        if (Fire(CheckCheatDrivers(), "cedrv"))   return 1;
        if (Fire(CheckCheatWindows(), "cewin"))   return 1;
        return 0;
    }

    // Heavier checks - every 4th cycle.
    static int RunSlowChecks()
    {
        if (Fire(CheckIntegrity(),       "textcrc")) return 1;
        if (Fire(CheckModIntegrity(),    "dllcrc"))  return 1;
        if (Fire(CheckKnownTools(),      "tool"))    return 1;
        if (Fire(CheckInjectedThreads(), "injthr"))  return 1;
        if (Fire(CheckTestSigning(),     "testsign"))return 1;
        if (Fire(CheckKernelDebugger(),  "kdbg"))    return 1;
        if (Fire(CheckNewDrivers(),      "newdrv"))  return 1;
        return 0;
    }

    static unsigned __stdcall MonitorThread(void* /*p*/)
    {
        unsigned long cycle = 0;
        while (InterlockedCompareExchange(&s_running, 1, 1) == 1)
        {
            if (RunFastChecks()) break;
            if ((cycle % 2) == 0) { if (RunMediumChecks()) break; }
            if ((cycle % 4) == 0) { if (RunSlowChecks())   break; }

            ++cycle;
            Sleep(RandRange(UFCFG_CYCLE_MIN_MS, UFCFG_CYCLE_MAX_MS));
        }
        return 0;
    }

    // Lock the OWN-process security descriptor so other user-mode processes
    // cannot open MiniA.exe with memory/thread-tampering rights. A renamed CE,
    // trainer, or injector that calls OpenProcess(PROCESS_VM_READ/WRITE/...) is
    // denied at the kernel access check -> it cannot scan or edit our memory.
    // We only DENY the dangerous rights to Everyone; SYNCHRONIZE/TERMINATE/QUERY
    // stay allowed so the UFSafeGuard watchdog still works, and the game's own
    // self-access uses the pseudo-handle which bypasses the DACL.
    // NOTE: a kernel-driver CE bypasses ACLs (kernel ignores them) - that is the
    // documented user-mode limit; this stops the common user-mode tools.
    static void HardenProcessAcl()
    {
#if UFCFG_PROCESS_ACL
        PSID pEveryone = 0;
        SID_IDENTIFIER_AUTHORITY world = SECURITY_WORLD_SID_AUTHORITY;
        if (!AllocateAndInitializeSid(&world, 1, SECURITY_WORLD_RID,
                                      0,0,0,0,0,0,0, &pEveryone))
            return;

        PACL                 pOld = 0;
        PSECURITY_DESCRIPTOR pSD  = 0;
        if (GetSecurityInfo(GetCurrentProcess(), SE_KERNEL_OBJECT,
                            DACL_SECURITY_INFORMATION, 0, 0, &pOld, 0, &pSD)
            == ERROR_SUCCESS)
        {
            EXPLICIT_ACCESSA ea;
            ZeroMemory(&ea, sizeof(ea));
            ea.grfAccessPermissions = PROCESS_VM_READ | PROCESS_VM_WRITE |
                                      PROCESS_VM_OPERATION | PROCESS_CREATE_THREAD |
                                      PROCESS_DUP_HANDLE | PROCESS_SUSPEND_RESUME |
                                      PROCESS_SET_INFORMATION;
            ea.grfAccessMode  = DENY_ACCESS;
            ea.grfInheritance = NO_INHERITANCE;
            ea.Trustee.TrusteeForm  = TRUSTEE_IS_SID;
            ea.Trustee.TrusteeType  = TRUSTEE_IS_WELL_KNOWN_GROUP;
            ea.Trustee.ptstrName    = (LPSTR)pEveryone;

            PACL pNew = 0;
            if (SetEntriesInAclA(1, &ea, pOld, &pNew) == ERROR_SUCCESS)
            {
                if (SetSecurityInfo(GetCurrentProcess(), SE_KERNEL_OBJECT,
                                    DACL_SECURITY_INFORMATION, 0, 0, pNew, 0)
                    == ERROR_SUCCESS)
                    s_aclApplied = 1;
                LocalFree(pNew);
            }
            if (pSD) LocalFree(pSD);
        }
        FreeSid(pEveryone);
#endif
    }

    // KERNEL-enforced process mitigations (Win8+) via SetProcessMitigationPolicy.
    // We ask from user-mode; the KERNEL enforces - the closest thing to a driver
    // without writing/signing one. Applied going forward (blocks future loads).
    //   * ExtensionPointDisable: kernel refuses legacy injection (AppInit_DLLs,
    //     SetWindowsHookEx / global hooks).
    //   * ImageLoad NoRemoteImages | NoLowMandatoryLabelImages: kernel refuses to
    //     load DLLs from network shares or low-integrity (sandbox/temp) locations.
    // Unavailable APIs/OS -> silent no-op.
    static void ApplyMitigations()
    {
#if UFCFG_MITIGATIONS
        typedef BOOL (WINAPI *PFN_SPMP)(int, PVOID, SIZE_T);
        HMODULE hK = GetModuleHandleA("kernel32.dll");
        PFN_SPMP fn = hK ? (PFN_SPMP)GetProcAddress(hK, "SetProcessMitigationPolicy") : 0;
        if (!fn) return;   // pre-Win8

        DWORD pol;
        pol = 0x1;        fn(6,  &pol, sizeof(pol));  // ProcessExtensionPointDisablePolicy
        pol = 0x1 | 0x2;  fn(10, &pol, sizeof(pol));  // ProcessImageLoadPolicy: NoRemote|NoLowLabel

#if UFCFG_ACG
        // Arbitrary Code Guard: kernel forbids making memory executable -> blocks
        // manual-map / shellcode injection. Requires Themida OFF (it is). Will
        // CRASH the process if any module does runtime codegen -> test first.
        pol = 0x1;        fn(2,  &pol, sizeof(pol));  // ProcessDynamicCodePolicy: ProhibitDynamicCode
#endif
#endif
    }

    // Tripwire: verify the deny-ACE we installed is still present. If a cheater
    // (with admin) strips our ACL so a tool can OpenProcess(VM_*) us, this catches
    // it -> close. Only meaningful if we actually applied the ACL.
    static int CheckAclIntact()
    {
#if UFCFG_PROCESS_ACL
        if (!s_aclApplied) return UF_OK;

        PACL                 pDacl = 0;
        PSECURITY_DESCRIPTOR pSD   = 0;
        int found = 0;
        if (GetSecurityInfo(GetCurrentProcess(), SE_KERNEL_OBJECT,
                            DACL_SECURITY_INFORMATION, 0, 0, &pDacl, 0, &pSD)
            == ERROR_SUCCESS && pDacl)
        {
            for (WORD i = 0; i < pDacl->AceCount; ++i)
            {
                ACCESS_DENIED_ACE* ace = 0;
                if (GetAce(pDacl, i, (void**)&ace) &&
                    ace->Header.AceType == ACCESS_DENIED_ACE_TYPE &&
                    (ace->Mask & PROCESS_VM_READ))
                { found = 1; break; }
            }
            if (pSD) LocalFree(pSD);
        }
        if (!found) return UF_FOREIGN_HANDLE;   // ACL stripped -> someone forcing access
#endif
        return UF_OK;
    }

    // Fast, cheap tripwire loop for near-instant "touch -> close".
    static unsigned __stdcall TripwireThread(void* /*p*/)
    {
        while (InterlockedCompareExchange(&s_running, 1, 1) == 1)
        {
            if (Fire(CheckPebDebug(),   "tw-peb")) break;
            if (Fire(CheckAclIntact(),  "tw-acl")) break;
            if (Fire(CheckApiHooks(),   "tw-apihook")) break;
            Sleep(UFCFG_TRIPWIRE_MS);
        }
        return 0;
    }

    void Initialize()
    {
#if !UFCFG_ENABLE
        return; // UFSafe fully disabled
#else
        if (InterlockedExchange(&s_running, 1) != 0)
            return; // already initialized

        srand(GetTickCount() ^ (unsigned)GetCurrentThreadId());

        HardenProcessAcl();   // block user-mode OpenProcess(VM_*) before anything else
        ApplyMitigations();   // kernel-enforced anti-injection mitigations (Win8+)

        // resolve native APIs + capture all baselines BEFORE any cheat can act
        NtApiInit();
        TimingReset();
        IntegrityBaseline();
        ApiHookBaseline();
        ModuleBaseline();
        DriverBaseline();  // snapshot loaded kernel drivers
        DllNotifyInit();   // instant DLL-load detection (Vista+)

        // synchronous startup: fast checks only; slow/heavy checks run on monitor thread
        if (RunFastChecks()) return;

#if UFCFG_WATCHDOG && !UFCFG_WATCHDOG_DEFER_GAME
        GuardClientStart();   // external watchdog: freeze + foreign-handle
#endif

        // launch the single background monitor at reduced priority
        unsigned tid = 0;
        s_thread = (HANDLE)_beginthreadex(0, 0, MonitorThread, 0, 0, &tid);
        if (s_thread)
            SetThreadPriority(s_thread, THREAD_PRIORITY_BELOW_NORMAL);

        // launch the fast tripwire (near-instant "touch -> close")
        unsigned tid2 = 0;
        s_tripThread = (HANDLE)_beginthreadex(0, 0, TripwireThread, 0, 0, &tid2);
        if (s_tripThread)
            SetThreadPriority(s_tripThread, THREAD_PRIORITY_BELOW_NORMAL);
#endif // UFCFG_ENABLE
    }

    void Shutdown()
    {
#if !UFCFG_ENABLE
        return;
#else
#if UFCFG_WATCHDOG
        GuardClientStop();
#endif
        InterlockedExchange(&s_running, 0);
        if (s_thread)
        {
            WaitForSingleObject(s_thread, 3000);
            CloseHandle(s_thread);
            s_thread = 0;
        }
        if (s_tripThread)
        {
            WaitForSingleObject(s_tripThread, 3000);
            CloseHandle(s_tripThread);
            s_tripThread = 0;
        }
#endif // UFCFG_ENABLE
    }
}

// Plain-C entry point.
extern "C" void UFSafe_Initialize(void)
{
    UFSafe::Initialize();
}
