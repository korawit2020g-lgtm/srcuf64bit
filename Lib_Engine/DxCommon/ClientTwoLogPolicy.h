#pragma once
// Restrict only MiniA diagnostics; server audit/transaction logs stay intact.
#include <windows.h>
#include <string.h>
namespace ClientTwoLogPolicy
{
    inline int& State() { static int enabled = -1; return enabled; }
    inline void EnableClient() { State() = 1; }
    inline bool Limited()
    {
        int& enabled = State();
        if (enabled < 0)
        {
            char module[MAX_PATH] = {0};
            DWORD size = GetModuleFileNameA(NULL, module, MAX_PATH);
            const char* name = strrchr(module, '\\');
            enabled = size && size < MAX_PATH && name && !_stricmp(name + 1, "MiniA.exe") ? 1 : 0;
        }
        return enabled == 1;
    }
    inline const char* Canonical(const char* file)
    {
        if (!file) return NULL;
        if (!_stricmp(file,"ErrorFile.txt") || !_stricmp(file,"DebugSetErrorFile.txt")) return "ErrorFile.txt";
        if (!_stricmp(file,"ErrorCode.txt") || !_stricmp(file,"DebugSetErrorCode.txt") ||
            !_stricmp(file,"ErrorVersion.txt") || !_stricmp(file,"DebugSetErrorVersion.txt")) return "ErrorCode.txt";
        return NULL;
    }
    inline bool TargetFile(const char* file)
    {
        return file && (!strcmp(file,"ErrorFile.txt") || !strcmp(file,"ErrorCode.txt"));
    }
}
