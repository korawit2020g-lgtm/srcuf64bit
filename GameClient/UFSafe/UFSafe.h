/*ufdev safe*/
//==============================================================================
//  UF Safe - In-process protection module for MiniA.exe
//  Public interface.  Compiler target: Visual C++ 7.1 (VS2003), user-mode only.
//
//  Integration (one line, early in CGameClient2App::InitInstance):
//      #include "UFSafe/UFSafe.h"
//      UFSafe::Initialize();
//==============================================================================
#ifndef UFSAFE_PUBLIC_H
#define UFSAFE_PUBLIC_H

namespace UFSafe
{
    // Detection reason codes (sent to server log, never shown to the player).
    enum DetectCode
    {
        UF_OK               = 0,

        // --- debugging / freezing ---
        UF_DBG_PEB          = 1001,   // PEB.BeingDebugged / NtGlobalFlag
        UF_DBG_REMOTE       = 1002,   // CheckRemoteDebuggerPresent
        UF_DBG_PORT         = 1003,   // NtQIP ProcessDebugPort
        UF_DBG_OBJECT       = 1004,   // NtQIP ProcessDebugObjectHandle
        UF_DBG_FLAGS        = 1005,   // NtQIP ProcessDebugFlags
        UF_DBG_HWBP         = 1006,   // hardware breakpoint (Dr0..Dr7)
        UF_TIME_ANOMALY     = 1007,   // speed-hack / freeze-resume timing jump
        UF_PROC_FROZEN      = 1008,   // watchdog: whole process suspended (CE pause)

        // --- code / api tampering ---
        UF_CODE_PATCH       = 2001,   // .text section CRC mismatch (bypass/patch)
        UF_API_HOOK         = 2002,   // inline hook on a guarded API (WPE/RPE etc.)
        UF_DLL_TAMPER       = 2003,   // a game DLL file's CRC != embedded known-good

        // --- injection ---
        UF_MODULE_INJECT    = 3001,   // unknown module appeared after baseline
        UF_TOOL_PRESENT     = 3002,   // known cheat tool process/module detected
        UF_WATCHDOG_GONE    = 3003,   // watchdog process was killed
        UF_FOREIGN_HANDLE   = 3004,   // another process opened our memory (CE/trainer)
        UF_CHEAT_DRIVER     = 3005,   // known cheat kernel driver device present
        UF_INJECT_THREAD    = 3006,   // thread running from non-module memory (inject)
        UF_DLL_LOADED       = 3007,   // untrusted DLL load detected at load time
        UF_TESTSIGNING      = 3008,   // OS in test-signing mode (allows unsigned drivers)
        UF_KERNEL_DBG       = 3009,   // a kernel debugger is attached
        UF_DRIVER_NEW       = 3010,   // a new non-system kernel driver appeared (cheat driver)
        UF_CHEAT_WINDOW     = 3011,   // a cheat-tool window is open (CE etc.) on the desktop

        // --- value tampering ---
        UF_VALUE_TAMPER     = 4001    // UFGuardedValue checksum mismatch (CE edit)
    };

    // Call once, as early as possible in process startup (after CRT/MFC init).
    // Runs the synchronous startup checks and launches the single monitor thread.
    void Initialize();

    // Optional graceful stop of the monitor thread (normally never needed).
    void Shutdown();

    // Call when the player enters the game world (after ChangeStage -> EM_STAGE_GAME).
    // Refreshes the module baseline and arms inject detection (see UFCFG_INJECT_DEFER_GAME).
    void OnGameEnter();

    // Central response path. Any module calls this on a positive detection:
    // fire-and-forget log to the server, then a silent, slightly-delayed exit.
    // Safe to call from any thread.
    void Report(int code, const char* detail);
}

// Plain-C entry point for translation units that cannot see the namespace.
extern "C" void UFSafe_Initialize(void);

#endif // UFSAFE_PUBLIC_H
