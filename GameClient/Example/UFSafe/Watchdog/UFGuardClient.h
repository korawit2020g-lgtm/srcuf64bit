/*ufdev safe*/
//==============================================================================
//  UF Safe - watchdog client (game side, compiled into MiniA.exe).
//  Launches UFSafeGuard.exe, shares a heartbeat with it, and reports if the
//  watchdog disappears or flags a foreign memory handle. The watchdog handles
//  the freeze case itself (the game cannot self-report while suspended).
//==============================================================================
#ifndef UFSAFE_GUARD_CLIENT_H
#define UFSAFE_GUARD_CLIENT_H

namespace UFSafe
{
    // Starts the shared memory channel + the watchdog process + heartbeat thread.
    // Safe to call once from Initialize(). Degrades silently if the watchdog
    // executable is not present (Phase 1 protections remain active).
    void GuardClientStart();

    // Stops the heartbeat thread (called from Shutdown()).
    void GuardClientStop();
}

#endif // UFSAFE_GUARD_CLIENT_H
