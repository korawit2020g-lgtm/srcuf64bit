/*ufdev safe*/
#include "UFGuardShared.h"
#include "UFGuardClient.h"
#include "../UFSafe.h"
#include "../UFSafeConfig.h"
#include <process.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

namespace UFSafe
{
    static HANDLE          s_map      = 0;
    static UFGuardShared*  s_shm      = 0;
    static HANDLE          s_proc     = 0;   // watchdog process handle
    static HANDLE          s_beat     = 0;   // heartbeat thread
    static volatile LONG   s_run      = 0;

    static void RandHex(char* out, int hexChars)
    {
        // simple, dependency-free entropy; uniqueness per launch is enough
        DWORD x = GetTickCount() ^ (GetCurrentProcessId() << 8) ^ (GetCurrentThreadId() << 1);
        LARGE_INTEGER q; if (QueryPerformanceCounter(&q)) x ^= (DWORD)q.QuadPart;
        static const char* H = "0123456789abcdef";
        for (int i = 0; i < hexChars; ++i)
        {
            x = (x * 1103515245u) + 12345u;
            out[i] = H[(x >> 24) & 0x0F];
        }
        out[hexChars] = 0;
    }

    static unsigned __stdcall HeartbeatThread(void* /*p*/)
    {
        while (InterlockedCompareExchange(&s_run, 1, 1) == 1)
        {
            if (s_shm)
            {
                // our heartbeat
                InterlockedIncrement(&s_shm->gameSeq);
                s_shm->gameTick = GetTickCount();

                // watchdog flagged a foreign memory handle (CE/trainer attach)
                if (s_shm->killFlag == UFG_FLAG_FOREIGN)
                    UFSafe::Report(UF_FOREIGN_HANDLE, "wd-foreign");

                if (s_shm->killFlag == UFG_FLAG_FREEZE)
                    UFSafe::Report(UF_PROC_FROZEN, "wd-freeze");

                // Only treat watchdog as gone when its process has actually exited.
                // guardSeq stall alone false-positives when a scan iteration is slow
                // or AV briefly blocks the watchdog loop.
                if (s_shm->guardReady && s_proc &&
                    WaitForSingleObject(s_proc, 0) == WAIT_OBJECT_0)
                {
                    UFSafe::Report(UF_WATCHDOG_GONE, "wd-exit");
                }
            }
            Sleep(UFG_TICK_MS);
        }
        return 0;
    }

    void GuardClientStart()
    {
        static volatile LONG s_started = 0;
        if (InterlockedExchange(&s_started, 1) != 0)
            return;

        // ---- create the shared memory block ---------------------------------
        char shmName[64];
        lstrcpynA(shmName, UFG_SHM_PREFIX, sizeof(shmName));
        RandHex(shmName + lstrlenA(shmName), 8);

        s_map = CreateFileMappingA(INVALID_HANDLE_VALUE, 0, PAGE_READWRITE,
                                   0, sizeof(UFGuardShared), shmName);
        if (!s_map) return;

        s_shm = (UFGuardShared*)MapViewOfFile(s_map, FILE_MAP_ALL_ACCESS, 0, 0,
                                              sizeof(UFGuardShared));
        if (!s_shm) { CloseHandle(s_map); s_map = 0; return; }

        ZeroMemory(s_shm, sizeof(UFGuardShared));
        s_shm->gamePid = GetCurrentProcessId();

        // 16-byte token: random, shared with the watchdog via the command line
        char tokenHex[UFG_TOKEN_BYTES * 2 + 1];
        RandHex(tokenHex, UFG_TOKEN_BYTES * 2);
        for (int i = 0; i < UFG_TOKEN_BYTES; ++i)
        {
            char h[3]; h[0] = tokenHex[i*2]; h[1] = tokenHex[i*2+1]; h[2] = 0;
            s_shm->token[i] = (BYTE)strtol(h, 0, 16);
        }
        s_shm->magic = UFG_MAGIC;

        // ---- launch the watchdog (same folder as MiniA.exe), hidden ---------
        char exeDir[MAX_PATH]; GetModuleFileNameA(0, exeDir, MAX_PATH);
        char* slash = strrchr(exeDir, '\\'); if (slash) slash[1] = 0; else exeDir[0] = 0;

        char cmd[MAX_PATH + 128];
        _snprintf(cmd, sizeof(cmd), "\"%sUFSafeGuard.exe\" %s %s %lu",
                  exeDir, shmName, tokenHex, (unsigned long)GetCurrentProcessId());
        cmd[sizeof(cmd) - 1] = 0;

        STARTUPINFOA si; ZeroMemory(&si, sizeof(si)); si.cb = sizeof(si);
        si.dwFlags = STARTF_USESHOWWINDOW; si.wShowWindow = SW_HIDE;
        PROCESS_INFORMATION pi; ZeroMemory(&pi, sizeof(pi));

        if (CreateProcessA(0, cmd, 0, 0, FALSE,
                           CREATE_NO_WINDOW, 0, exeDir, &si, &pi))
        {
            s_proc = pi.hProcess;
            CloseHandle(pi.hThread);
        }
        // if the watchdog exe is missing, we simply run without it (no false alarm)

        // ---- start the heartbeat thread -------------------------------------
        InterlockedExchange(&s_run, 1);
        unsigned tid = 0;
        s_beat = (HANDLE)_beginthreadex(0, 0, HeartbeatThread, 0, 0, &tid);
        if (s_beat) SetThreadPriority(s_beat, THREAD_PRIORITY_BELOW_NORMAL);
    }

    void GuardClientStop()
    {
        InterlockedExchange(&s_run, 0);
        if (s_beat) { WaitForSingleObject(s_beat, 2000); CloseHandle(s_beat); s_beat = 0; }
        if (s_shm)  { UnmapViewOfFile(s_shm); s_shm = 0; }
        if (s_map)  { CloseHandle(s_map); s_map = 0; }
        if (s_proc) { CloseHandle(s_proc); s_proc = 0; }
    }
}
