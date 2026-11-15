/*ufdev safe*/
//==============================================================================
//  UF Safe - watchdog shared protocol.
//  Shared between MiniA.exe (game side) and UFSafeGuard.exe (watchdog side).
//  Communication is a small named shared-memory block + a 16-byte token that
//  the game passes to the watchdog on the command line. Both sides verify the
//  token so a third party cannot trivially spoof the channel.
//
//  Design goals: tiny, lock-free (single writer per field), poll-based at ~1s
//  so CPU is effectively idle.
//==============================================================================
#ifndef UFSAFE_GUARD_SHARED_H
#define UFSAFE_GUARD_SHARED_H

#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0500
#endif
#ifndef WINVER
#define WINVER 0x0500
#endif

#include <windows.h>

#define UFG_MAGIC          0x55465347   // 'UFSG'
#define UFG_SHM_PREFIX      "UFSG_"      // + random hex (per launch)
#define UFG_TOKEN_BYTES     16

// Heartbeat / freeze tuning (milliseconds).
#define UFG_TICK_MS         1000         // game side bumps its seq every ~1s
#define UFG_SUSPEND_SCAN_MS 500          // watchdog loop + direct suspend probe cadence
#define UFG_FREEZE_MS       3000         // heartbeat stalled this long => suspended (backup)
#define UFG_GUARD_GONE_MS   6000         // (legacy) seq-stall threshold; unused
#define UFG_HANDLE_SCAN_MS  3000         // foreign-handle scan cadence

// killFlag reason values written by the watchdog for the game to read.
#define UFG_FLAG_NONE       0
#define UFG_FLAG_FOREIGN    1            // foreign VM handle to the game
#define UFG_FLAG_FREEZE     2            // (informational; watchdog acts itself)

#pragma pack(push, 4)
struct UFGuardShared
{
    volatile LONG  magic;                // UFG_MAGIC once initialized
    DWORD          gamePid;
    DWORD          guardPid;

    volatile LONG  gameSeq;              // game heartbeat counter
    volatile LONG  guardSeq;             // watchdog heartbeat counter
    volatile DWORD gameTick;             // GetTickCount at last game beat
    volatile DWORD guardTick;            // GetTickCount at last guard beat

    volatile LONG  killFlag;             // watchdog -> game notification
    volatile LONG  guardReady;           // 1 once watchdog has attached

    BYTE           token[UFG_TOKEN_BYTES];
};
#pragma pack(pop)

#endif // UFSAFE_GUARD_SHARED_H
