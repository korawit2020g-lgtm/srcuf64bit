#pragma once
// VC7/ANSI-compatible local log paths. No cwd changes or gameplay settings.
#include <windows.h>
#include <strsafe.h>
#include <string.h>
#include <stdio.h>

namespace GameErrorLogPath
{
    inline bool EnsureDirectory(const char* path)
    {
        if (CreateDirectoryA(path, NULL)) return true;
        DWORD error = GetLastError();
        if (error == ERROR_ALREADY_EXISTS)
        {
            DWORD attributes = GetFileAttributesA(path);
            if (attributes != INVALID_FILE_ATTRIBUTES && (attributes & FILE_ATTRIBUTE_DIRECTORY)) return true;
            SetLastError(ERROR_DIRECTORY);
        }
        return false;
    }

    inline bool Prepare(const char* appRoot, char* output, size_t capacity)
    {
        if (!output || !capacity) { SetLastError(ERROR_INVALID_PARAMETER); return false; }
        output[0] = 0;
        if (!appRoot || !*appRoot) { SetLastError(ERROR_INVALID_PARAMETER); return false; }
        char root[MAX_PATH] = {0};
        DWORD length = GetFullPathNameA(appRoot, MAX_PATH, root, NULL);
        if (!length || length >= MAX_PATH) { SetLastError(ERROR_BUFFER_OVERFLOW); return false; }
        for (DWORD i = 0; i < length; ++i) if (root[i] == '/') root[i] = '\\';
        while (length > 3 && root[length - 1] == '\\') root[--length] = 0;
        // Existing log writers use 256-byte filenames. Reserve room for names.
        if (length + 80 >= MAX_PATH) { SetLastError(ERROR_BUFFER_OVERFLOW); return false; }
        char data[MAX_PATH] = {0}, logs[MAX_PATH] = {0};
        if (FAILED(StringCchPrintfA(data, MAX_PATH, "%s%sData", root, root[length - 1] == '\\' ? "" : "\\")) ||
            FAILED(StringCchPrintfA(logs, MAX_PATH, "%s\\ErrorLog\\", data)) || strlen(logs) >= capacity)
        { SetLastError(ERROR_BUFFER_OVERFLOW); return false; }
        if (!EnsureDirectory(data) || !EnsureDirectory(logs)) return false;
        return SUCCEEDED(StringCchCopyA(output, capacity, logs));
    }

    inline bool FromExecutable(char* output, size_t capacity)
    {
        char module[MAX_PATH] = {0};
        DWORD length = GetModuleFileNameA(NULL, module, MAX_PATH);
        if (!length || length >= MAX_PATH) { SetLastError(ERROR_BUFFER_OVERFLOW); return false; }
        char* name = strrchr(module, '\\');
        if (!name) { SetLastError(ERROR_INVALID_NAME); return false; }
        name[1] = 0;
        return Prepare(module, output, capacity);
    }

    inline bool PrepareCrash(char* output, size_t capacity)
    {
        char logs[MAX_PATH] = {0}, crash[MAX_PATH] = {0}, process[MAX_PATH] = {0};
        if (!FromExecutable(logs, MAX_PATH)) return false;
        if (FAILED(StringCchPrintfA(crash, MAX_PATH, "%sCrash", logs)) ||
            FAILED(StringCchPrintfA(process, MAX_PATH, "%s\\MiniA-%lu\\", crash, GetCurrentProcessId())) ||
            strlen(process) >= capacity)
        { SetLastError(ERROR_BUFFER_OVERFLOW); return false; }
        if (!EnsureDirectory(crash) || !EnsureDirectory(process)) return false;
        return SUCCEEDED(StringCchCopyA(output, capacity, process));
    }
}
