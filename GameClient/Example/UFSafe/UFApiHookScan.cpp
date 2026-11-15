/*ufdev safe*/
//==============================================================================
//  UF Safe - API inline-hook scan (anti-WPE / anti-RPE, anti-trainer).
//
//  Packet editors such as WPE Pro / rPE work by injecting into the game and
//  placing an inline hook (a JMP at the function entry) on the Winsock
//  send/recv family so they can capture and rewrite packets before they reach
//  the server. We:
//    * snapshot the first bytes of each guarded export at startup,
//    * on each cycle, re-read them and report if they changed, and
//    * also flag an entry that ALREADY begins with a redirect at startup
//      (E9 jmp / FF25 jmp [mem] / 68..C3 push-ret / B8..FFE0 mov-jmp).
//==============================================================================
#include "UFSafeInternal.h"
#include <string.h>

namespace UFSafe
{
    enum { UF_HOOK_TARGETS = 12, UF_PROLOG_BYTES = 8 };

    struct HookTarget
    {
        const char* module;
        const char* proc;
        BYTE*       addr;
        BYTE        prolog[UF_PROLOG_BYTES];
        int         valid;
    };

    static HookTarget s_targets[UF_HOOK_TARGETS] =
    {
        { "ws2_32.dll",   "send",              0, {0}, 0 },
        { "ws2_32.dll",   "recv",              0, {0}, 0 },
        { "ws2_32.dll",   "sendto",            0, {0}, 0 },
        { "ws2_32.dll",   "recvfrom",          0, {0}, 0 },
        { "ws2_32.dll",   "WSASend",           0, {0}, 0 },
        { "ws2_32.dll",   "WSARecv",           0, {0}, 0 },
        { "ws2_32.dll",   "connect",           0, {0}, 0 },
        { "ws2_32.dll",   "closesocket",       0, {0}, 0 },
        { "kernel32.dll", "ReadProcessMemory", 0, {0}, 0 },
        { "kernel32.dll", "WriteProcessMemory",0, {0}, 0 },
        { "kernel32.dll", "OpenProcess",       0, {0}, 0 },
        { "kernel32.dll", "VirtualProtect",    0, {0}, 0 }
    };

    static int LooksRedirected(const BYTE* p)
    {
        // E9 xx xx xx xx        : relative jmp
        if (p[0] == 0xE9) return 1;
        // FF 25 xx xx xx xx     : jmp dword ptr [addr]
        if (p[0] == 0xFF && p[1] == 0x25) return 1;
        // EB xx                 : short jmp
        if (p[0] == 0xEB) return 1;
        // 68 xx xx xx xx C3     : push addr ; ret
        if (p[0] == 0x68 && p[5] == 0xC3) return 1;
        // B8 xx xx xx xx FF E0  : mov eax, addr ; jmp eax
        if (p[0] == 0xB8 && p[5] == 0xFF && p[6] == 0xE0) return 1;
        return 0;
    }

    void ApiHookBaseline()
    {
#if UFCFG_APIHOOK
        for (int i = 0; i < UF_HOOK_TARGETS; ++i)
        {
            s_targets[i].valid = 0;

            HMODULE h = GetModuleHandleA(s_targets[i].module);
            if (!h) h = LoadLibraryA(s_targets[i].module); // ws2_32 may not be loaded yet
            if (!h) continue;

            FARPROC fp = GetProcAddress(h, s_targets[i].proc);
            if (!fp) continue;

            s_targets[i].addr = (BYTE*)fp;
            memcpy(s_targets[i].prolog, fp, UF_PROLOG_BYTES);
            s_targets[i].valid = 1;
        }
#endif
    }

    int CheckApiHooks()
    {
#if UFCFG_APIHOOK
        for (int i = 0; i < UF_HOOK_TARGETS; ++i)
        {
            if (!s_targets[i].valid) continue;

            // changed since baseline -> someone hooked it at runtime (WPE etc.)
            if (memcmp(s_targets[i].addr, s_targets[i].prolog, UF_PROLOG_BYTES) != 0)
                return UF_API_HOOK;

            // already a redirect at the entry -> hooked before we started
            if (LooksRedirected(s_targets[i].prolog))
                return UF_API_HOOK;
        }
#endif
        return UF_OK;
    }
}
