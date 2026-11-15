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
//
//  ws2_32 hooks that jump into Steam/Discord/GPU overlay DLLs are ignored so
//  normal players are not killed when an overlay hooks send/recv after launch.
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

    // Same overlay/AV paths as UFAntiInject allow-list (keep in sync).
    static const char* s_hookAllow[] =
    {
        "discord", "overlay", "steam", "gameoverlay", "gameoverlayrenderer",
        "nvidia", "nvd3d", "nvspcap", "igdumd", "igd", "amd", "ati", "radeon",
        "rtss", "afterburner", "obs", "avast", "avghook", "kaspersky", "nahimic",
        0
    };

    static void ToLowerA(char* s)
    {
        for (; *s; ++s)
            if (*s >= 'A' && *s <= 'Z') *s = (char)(*s - 'A' + 'a');
    }

    static int ModulePathAllowed(const char* pathLower)
    {
        for (int i = 0; s_hookAllow[i]; ++i)
            if (strstr(pathLower, s_hookAllow[i])) return 1;
        return 0;
    }

    static int AddrInAllowedModule(const void* addr)
    {
        if (!addr) return 0;
        MEMORY_BASIC_INFORMATION mbi;
        if (!VirtualQuery(addr, &mbi, sizeof(mbi))) return 0;
        if (mbi.State != MEM_COMMIT) return 0;

        char path[MAX_PATH];
        if (!GetModuleFileNameA((HMODULE)mbi.AllocationBase, path, MAX_PATH)) return 0;
        ToLowerA(path);
        return ModulePathAllowed(path);
    }

    static BYTE* ResolveJmpDest(const BYTE* p)
    {
        if (p[0] == 0xE9)
            return (BYTE*)(p + 5 + *(const int*)(p + 1));
        if (p[0] == 0xEB)
            return (BYTE*)(p + 2 + *(const signed char*)(p + 1));
        if (p[0] == 0x68 && p[5] == 0xC3)
            return *(BYTE**)(p + 1);
        if (p[0] == 0xB8 && p[5] == 0xFF && p[6] == 0xE0)
            return *(BYTE**)(p + 1);
        return 0;
    }

    static int LooksRedirected(const BYTE* p)
    {
        if (p[0] == 0xE9) return 1;
        if (p[0] == 0xFF && p[1] == 0x25) return 1;
        if (p[0] == 0xEB) return 1;
        if (p[0] == 0x68 && p[5] == 0xC3) return 1;
        if (p[0] == 0xB8 && p[5] == 0xFF && p[6] == 0xE0) return 1;
        return 0;
    }

    // ws2_32 hooks into overlay DLLs are benign; kernel32 hooks never are.
    static int BenignWs2Hook(const HookTarget* t, const BYTE* entry)
    {
        if (lstrcmpiA(t->module, "ws2_32.dll") != 0) return 0;
        if (!LooksRedirected(entry)) return 0;
        BYTE* dest = ResolveJmpDest(entry);
        if (dest && AddrInAllowedModule(dest)) return 1;
        if (AddrInAllowedModule(entry)) return 1;
        return 0;
    }

    void ApiHookBaseline()
    {
#if UFCFG_APIHOOK
        for (int i = 0; i < UF_HOOK_TARGETS; ++i)
        {
            s_targets[i].valid = 0;

            HMODULE h = GetModuleHandleA(s_targets[i].module);
            if (!h) h = LoadLibraryA(s_targets[i].module);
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

            const BYTE* cur = s_targets[i].addr;

            if (memcmp(cur, s_targets[i].prolog, UF_PROLOG_BYTES) != 0)
            {
                if (!BenignWs2Hook(&s_targets[i], cur))
                    return UF_API_HOOK;
                continue;
            }

            if (LooksRedirected(s_targets[i].prolog))
            {
                if (!BenignWs2Hook(&s_targets[i], s_targets[i].prolog))
                    return UF_API_HOOK;
            }
        }
#endif
        return UF_OK;
    }
}
