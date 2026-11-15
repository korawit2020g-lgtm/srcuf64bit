/*ufdev safe*/
//==============================================================================
//  UF Safe - build-time configuration.
//  Toggle modules and tune timings here.  All values chosen to keep CPU/jitter
//  negligible for normal players.
//==============================================================================
#ifndef UFSAFE_CONFIG_H
#define UFSAFE_CONFIG_H

// ---- module switches (1 = on, 0 = off) -------------------------------------
#define UFCFG_PROCESS_ACL      1   // lock own-process ACL: deny other processes VM_READ/
                                   //  WRITE/OPERATION/CREATE_THREAD/SUSPEND -> user-mode CE
                                   //  can't attach/scan/edit. (kernel-driver CE bypasses ACL)
#define UFCFG_MITIGATIONS      1   // KERNEL-enforced mitigations via SetProcessMitigationPolicy
                                   //  (Win8+): block legacy hook/AppInit injection + remote/
                                   //  low-integrity DLL loads. No driver needed; kernel enforces.
#define UFCFG_ACG              0   // KERNEL-enforced Arbitrary Code Guard (ProcessDynamicCode):
                                   //  blocks creating/altering executable memory -> kills manual-
                                   //  map / shellcode injection at the kernel. NEEDS Themida OFF
                                   //  (done). *** TEST FIRST: if ANY component does runtime code
                                   //  generation the process will crash on launch. Enable (=1)
                                   //  only after verifying the game runs fine on a test machine.
#define UFCFG_ANTIDEBUG        1   // debugger / hardware-breakpoint detection
#define UFCFG_TIMING           1   // speed-hack / freeze-resume timing checks
#define UFCFG_INTEGRITY        1   // self .text CRC (anti code-patch / bypass)
#define UFCFG_MOD_INTEGRITY    1   // verify game DLL files vs embedded CRCs (UFModList.h)
#define UFCFG_APIHOOK          1   // inline-hook scan on ws2_32 (anti-WPE/RPE)
#define UFCFG_ANTIINJECT       1   // module baseline diff + known-tool scan
#define UFCFG_DLL_NOTIFY       1   // instant DLL-load detection (LdrRegisterDllNotification)
#define UFCFG_CHEAT_DRIVER     1   // detect known cheat kernel-driver devices (CE etc.)
#define UFCFG_KERNEL_SCAN      1   // detect kernel-cheat ENVIRONMENT: test-signing mode +
                                   //  kernel debugger attached (what kernel-mode CE needs).
                                   //  Closest user-mode signal to a kernel-driver cheat.
#define UFCFG_DRIVER_SCAN      1   // flag NEW kernel drivers loaded mid-session from a
                                   //  non-system path (e.g. a cheat .sys). Tune allowlist
                                   //  if a legit driver false-positives.
#define UFCFG_WINDOW_SCAN      1   // scan open desktop windows for cheat-tool titles (CE,
                                   //  debuggers...) even if the .exe was renamed. Skips
                                   //  browsers so a web page titled "cheat engine" is safe.
#define UFCFG_INJ_THREAD       0   // detect threads running from non-module memory
                                   //  -> may FALSE-POSITIVE with Themida; test before enabling
#define UFCFG_INJECT_SEAL      1   // after startup, stop blanket-trusting the game folder
                                   //  so a cheat DLL dropped in the game dir + LoadLibrary at
                                   //  runtime is caught (uses the real loaded-module baseline)
// Auto-seal triggers when DLL loading has "settled" (module count unchanged for
// STABLE_MS) - i.e. right after startup/login finishes, before in-game cheating.
// No cross-module game hook needed (Lib_Network/Lib_Client are shared with the
// server and cannot call UFSafe).
#define UFCFG_INJECT_STABLE_MS 20000   // seal after module count stable this long
#define UFCFG_INJECT_MIN_MS    8000    // never seal before this (let startup begin)
#define UFCFG_INJECT_MAX_MS    180000  // hard cap: seal by this time no matter what
#define UFCFG_WATCHDOG         1   // launch UFSafeGuard.exe (freeze + foreign-handle)

// ---- response --------------------------------------------------------------
#define UFCFG_REPORT_TO_SERVER 0   // POST detection to server endpoint
#define UFCFG_LOCAL_LOG        1   // write UFSafe.log locally (debug only; OFF in prod)
#define UFCFG_RESPONSE_KILL    1   // silently terminate on detection

// Server endpoint that receives detection logs (replace with your real host).
// A short GET with query params is used so no server library is required.
#define UFCFG_REPORT_HOST      "ac.yourdomain.com"
#define UFCFG_REPORT_PORT      80
#define UFCFG_REPORT_PATH      "/ufsafe/report"

// ---- scheduler timing (milliseconds) ---------------------------------------
// The monitor runs ONE low-priority thread that sleeps between cycles. Each
// cycle runs only a small rotating subset of checks, so average CPU is ~0%.
#define UFCFG_CYCLE_MIN_MS     3000   // minimum sleep between monitor cycles
#define UFCFG_CYCLE_MAX_MS     7000   // maximum sleep (random in [min,max])

// Fast tripwire: a separate tiny thread that runs only the cheapest checks very
// frequently, so "touch -> close" is near-instant (debugger attach + ACL strip).
#define UFCFG_TRIPWIRE_MS      600    // tripwire poll interval (cheap checks only)

// Grace before the silent exit. Small = "close immediately" while still letting
// the server report fire (best effort). Set 0 for instant close (no log).
#define UFCFG_KILL_GRACE_MS    250

// Timing-anomaly threshold: allowed drift (ms) between wall clock and the
// high-resolution counter over one cycle before it is treated as speed-hack.
#define UFCFG_TIME_DRIFT_MS    1200

#endif // UFSAFE_CONFIG_H
