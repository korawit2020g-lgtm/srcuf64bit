/*ufdev safe*/
//==============================================================================
//  UF Safe - internal shared declarations (not part of the public API).
//  Each check returns the matching UFSafe::DetectCode, or UF_OK when clean.
//==============================================================================
#ifndef UFSAFE_INTERNAL_H
#define UFSAFE_INTERNAL_H

// Target Win2000+ so XP/2000-era APIs (OpenThread, CheckRemoteDebuggerPresent,
// etc.) are declared by the VS2003 SDK headers. Must precede <windows.h>.
#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0500
#endif
#ifndef WINVER
#define WINVER 0x0500
#endif

#include <windows.h>
#include "UFSafe.h"
#include "UFSafeConfig.h"

namespace UFSafe
{
    // ---- small utilities -----------------------------------------------------
    unsigned long Crc32Calc(const void* data, unsigned long len);
    unsigned long RandRange(unsigned long lo, unsigned long hi); // jitter helper

    // ---- anti-debug (UFAntiDebug.cpp) ---------------------------------------
    int CheckPebDebug();          // BeingDebugged + NtGlobalFlag
    int CheckRemoteDebugger();    // CheckRemoteDebuggerPresent
    int CheckNativeDebug();       // NtQIP: port / object / flags
    int CheckHwBreakpoints();     // Dr0..Dr7 across our threads

    // ---- timing (UFAntiDebug.cpp) -------------------------------------------
    void   TimingReset();         // call once at init
    int    CheckTiming();         // speed-hack / freeze-resume drift

    // ---- integrity (UFIntegrity.cpp) ----------------------------------------
    void   IntegrityBaseline();   // snapshot .text CRC at startup
    int    CheckIntegrity();      // recompute and compare
    int    CheckModIntegrity();   // verify a game DLL file CRC vs embedded known-good

    // ---- api-hook scan (UFApiHookScan.cpp) ----------------------------------
    void   ApiHookBaseline();     // record clean prologues at startup
    int    CheckApiHooks();       // detect inline hooks (WPE/RPE, RPM/WPM)

    // ---- anti-inject (UFAntiInject.cpp) -------------------------------------
    void   ModuleBaseline();      // snapshot loaded modules at startup
    void   OnGameEnter();         // refresh baseline when entering game world
    int    CheckNewModules();     // diff vs baseline
    int    CheckKnownTools();     // known cheat process/module names
    int    CheckCheatDrivers();   // known cheat kernel-driver devices (CE etc.)
    int    CheckCheatWindows();   // open cheat-tool windows on the desktop (CE etc.)
    int    CheckTestSigning();    // OS test-signing mode (allows unsigned cheat drivers)
    int    CheckKernelDebugger(); // kernel debugger attached
    void   DriverBaseline();      // snapshot loaded kernel drivers at startup
    int    CheckNewDrivers();     // new non-system driver appeared (cheat .sys)
    int    CheckInjectedThreads();// threads whose start addr is not in a module
    void   DllNotifyInit();       // register instant DLL-load callback (Vista+)
    int    CheckDllNotifyFlag();  // returns hit if the callback flagged a bad DLL
}

#endif // UFSAFE_INTERNAL_H
