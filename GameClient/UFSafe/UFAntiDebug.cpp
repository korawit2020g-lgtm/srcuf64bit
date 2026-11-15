/*ufdev safe*/
//==============================================================================
//  UF Safe - anti-debug + timing.
//  Catches user-mode debuggers, hardware breakpoints, and speed-hack / freeze
//  timing manipulation. All checks are cheap and run on the monitor thread.
//==============================================================================
#include "UFSafeInternal.h"
#include "UFNtApi.h"
#include <tlhelp32.h>

namespace UFSafe
{
    //--------------------------------------------------------------------------
    // PEB-based checks. We read the PEB through FS:[0x30] with inline asm
    // (MSVC 7.1 supports __asm; __readfsdword intrinsic is not available here).
    //--------------------------------------------------------------------------
    static BYTE* GetPebPtr()
    {
        BYTE* peb = 0;
        __asm
        {
            mov eax, fs:[0x30]
            mov peb, eax
        }
        return peb;
    }

    int CheckPebDebug()
    {
#if UFCFG_ANTIDEBUG
        BYTE* peb = GetPebPtr();
        if (peb == 0) return UF_OK;

        // PEB.BeingDebugged at offset 0x02
        if (peb[0x02] != 0)
            return UF_DBG_PEB;

        // PEB.NtGlobalFlag at offset 0x68. Heap debug flags set by a debugger:
        // FLG_HEAP_ENABLE_TAIL_CHECK(0x10) | _FREE_CHECK(0x20) | _VALIDATE_PARAMETERS(0x40)
        DWORD ntGlobalFlag = *(DWORD*)(peb + 0x68);
        if ((ntGlobalFlag & 0x70) != 0)
            return UF_DBG_PEB;
#endif
        return UF_OK;
    }

    int CheckRemoteDebugger()
    {
#if UFCFG_ANTIDEBUG
        PFN_CheckRemoteDebuggerPresent fn = Nt_CheckRemoteDebuggerPresent();
        if (fn)
        {
            BOOL present = FALSE;
            if (fn(GetCurrentProcess(), &present) && present)
                return UF_DBG_REMOTE;
        }
        // IsDebuggerPresent resolved at runtime (not declared by the VS2003 SDK
        // headers unless _WIN32_WINNT is set). Falls back to the PEB check above.
        {
            typedef BOOL (WINAPI *PFN_IsDbg)(void);
            HMODULE hK32 = GetModuleHandleA("kernel32.dll");
            PFN_IsDbg p = hK32 ? (PFN_IsDbg)GetProcAddress(hK32, "IsDebuggerPresent") : 0;
            if (p && p())
                return UF_DBG_REMOTE;
        }
#endif
        return UF_OK;
    }

    int CheckNativeDebug()
    {
#if UFCFG_ANTIDEBUG
        PFN_NtQueryInformationProcess fn = Nt_QueryInformationProcess();
        if (!fn) return UF_OK;

        HANDLE hProc = GetCurrentProcess();
        ULONG  retLen = 0;

        // ProcessDebugPort: non-zero => a debugger port is attached.
        {
            DWORD_PTR port = 0;
            if (fn(hProc, ProcessDebugPort, &port, sizeof(port), &retLen) == 0)
            {
                if (port != 0) return UF_DBG_PORT;
            }
        }

        // ProcessDebugObjectHandle: non-zero handle => debug object exists.
        {
            DWORD_PTR hDbg = 0;
            if (fn(hProc, UF_ProcessDebugObjectHandle, &hDbg, sizeof(hDbg), &retLen) == 0)
            {
                if (hDbg != 0) return UF_DBG_OBJECT;
            }
        }

        // ProcessDebugFlags: 0 => NoDebugInherit cleared => being debugged.
        {
            DWORD flags = 1;
            if (fn(hProc, UF_ProcessDebugFlags, &flags, sizeof(flags), &retLen) == 0)
            {
                if (flags == 0) return UF_DBG_FLAGS;
            }
        }
#endif
        return UF_OK;
    }

    //--------------------------------------------------------------------------
    // Hardware breakpoints: any debug register (Dr0..Dr3 / Dr7) set on any of
    // our threads indicates a hardware breakpoint placed by a debugger/CE.
    //--------------------------------------------------------------------------
    int CheckHwBreakpoints()
    {
#if UFCFG_ANTIDEBUG
        DWORD myPid = GetCurrentProcessId();
        DWORD myTid = GetCurrentThreadId();

        HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPTHREAD, 0);
        if (snap == INVALID_HANDLE_VALUE) return UF_OK;

        THREADENTRY32 te;
        te.dwSize = sizeof(te);

        int hit = UF_OK;
        if (Thread32First(snap, &te))
        {
            do
            {
                if (te.th32OwnerProcessID != myPid) continue;
                if (te.th32ThreadID == myTid)        continue; // skip self

                HANDLE hThr = OpenThread(THREAD_GET_CONTEXT, FALSE, te.th32ThreadID);
                if (!hThr) continue;

                CONTEXT ctx;
                ZeroMemory(&ctx, sizeof(ctx));
                ctx.ContextFlags = CONTEXT_DEBUG_REGISTERS;
                if (GetThreadContext(hThr, &ctx))
                {
                    if (ctx.Dr0 || ctx.Dr1 || ctx.Dr2 || ctx.Dr3 ||
                        (ctx.Dr7 & 0xFF))
                    {
                        hit = UF_DBG_HWBP;
                    }
                }
                CloseHandle(hThr);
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
    // Timing: detect speed-hacks (that scale GetTickCount/timeGetTime) and the
    // resume edge after a full-process freeze. We compare the wall-clock delta
    // against the high-resolution performance counter, which speed-hacks and
    // a from-inside view of a freeze cannot keep consistent.
    //--------------------------------------------------------------------------
    static LARGE_INTEGER s_qpcFreq;
    static LARGE_INTEGER s_qpcLast;
    static DWORD         s_tickLast;
    static int           s_timingReady = 0;

    void TimingReset()
    {
        if (!QueryPerformanceFrequency(&s_qpcFreq) || s_qpcFreq.QuadPart == 0)
        {
            s_timingReady = 0;
            return;
        }
        QueryPerformanceCounter(&s_qpcLast);
        s_tickLast    = GetTickCount();
        s_timingReady = 1;
    }

    int CheckTiming()
    {
#if UFCFG_TIMING
        if (!s_timingReady) { TimingReset(); return UF_OK; }

        LARGE_INTEGER qpcNow;
        QueryPerformanceCounter(&qpcNow);
        DWORD tickNow = GetTickCount();

        // milliseconds elapsed per each clock
        double qpcMs  = (double)(qpcNow.QuadPart - s_qpcLast.QuadPart) * 1000.0
                        / (double)s_qpcFreq.QuadPart;
        double tickMs = (double)(DWORD)(tickNow - s_tickLast); // handles wrap

        s_qpcLast  = qpcNow;
        s_tickLast = tickNow;

        double drift = tickMs - qpcMs;
        if (drift < 0) drift = -drift;

        // A normal cycle keeps both clocks within a few ms. A speed-hack or a
        // freeze-resume produces a large divergence.
        if (drift > (double)UFCFG_TIME_DRIFT_MS)
            return UF_TIME_ANOMALY;
#endif
        return UF_OK;
    }
}
