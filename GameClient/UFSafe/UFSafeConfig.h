/*ufdev safe*/
//==============================================================================
//  UF Safe - build-time configuration.
//  Toggle modules and tune timings here.  All values chosen to keep CPU/jitter
//  negligible for normal players.
//
//  UFCFG_ENABLE = 0  -> entire UFSafe stack is a no-op (no checks, no kill,
//  no UFSafeGuard). Set back to 1 and re-enable modules below to turn on again.
//==============================================================================
#ifndef UFSAFE_CONFIG_H
#define UFSAFE_CONFIG_H

// ---- master switch (0 = fully off) -----------------------------------------
#define UFCFG_ENABLE           0

// ---- module switches (1 = on, 0 = off) -------------------------------------
#define UFCFG_PROCESS_ACL      0
#define UFCFG_MITIGATIONS      0
#define UFCFG_ACG              0
#define UFCFG_ANTIDEBUG        0
#define UFCFG_TIMING           0
#define UFCFG_INTEGRITY        0
#define UFCFG_MOD_INTEGRITY    0
#define UFCFG_APIHOOK          0
#define UFCFG_ANTIINJECT       0
#define UFCFG_KNOWN_TOOLS      0
#define UFCFG_WATCHDOG_FOREIGN 0
#define UFCFG_WATCHDOG_FREEZE  0
#define UFCFG_WATCHDOG_SUSPEND 0
#define UFCFG_DLL_NOTIFY       0
#define UFCFG_KERNEL_SCAN      0
#define UFCFG_DRIVER_SCAN      0
#define UFCFG_CHEAT_DRIVER     0
#define UFCFG_WINDOW_SCAN      0
#define UFCFG_INJ_THREAD       0
#define UFCFG_INJECT_SEAL      0
#define UFCFG_INJECT_DEFER_GAME 0
#define UFCFG_INJECT_STABLE_MS 20000
#define UFCFG_INJECT_MIN_MS    8000
#define UFCFG_INJECT_MAX_MS    180000
#define UFCFG_WATCHDOG         0
#define UFCFG_WATCHDOG_DEFER_GAME 0

// ---- response --------------------------------------------------------------
#define UFCFG_REPORT_TO_SERVER 0
#define UFCFG_LOCAL_LOG        0
#define UFCFG_RESPONSE_KILL    0

#define UFCFG_REPORT_HOST      "ac.yourdomain.com"
#define UFCFG_REPORT_PORT      80
#define UFCFG_REPORT_PATH      "/ufsafe/report"

// ---- scheduler timing (milliseconds) ---------------------------------------
#define UFCFG_CYCLE_MIN_MS     3000
#define UFCFG_CYCLE_MAX_MS     7000
#define UFCFG_TRIPWIRE_MS      600
#define UFCFG_KILL_GRACE_MS    250
#define UFCFG_TIME_DRIFT_MS    2500

#endif // UFSAFE_CONFIG_H
