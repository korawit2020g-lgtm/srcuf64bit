#include <windows.h>
#include <d3dx9.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef HRESULT (WINAPI* GetInfoFn)(LPCSTR, D3DXIMAGE_INFO*);

int main(int argc, char** argv)
{
    if (argc != 4) { puts("Usage: test <d3dx DLL> <DDS directory> <expected count>"); return 2; }
    HMODULE module = LoadLibraryA(argv[1]);
    if (!module) { printf("Cannot load D3DX DLL: %lu\n", GetLastError()); return 3; }
    GetInfoFn getInfo = (GetInfoFn)GetProcAddress(module, "D3DXGetImageInfoFromFileA");
    if (!getInfo) { FreeLibrary(module); return 4; }
    char pattern[MAX_PATH], path[MAX_PATH];
    if (strlen(argv[2]) + 8 >= MAX_PATH) { FreeLibrary(module); return 5; }
    sprintf(pattern, "%s\\*.dds", argv[2]);
    WIN32_FIND_DATAA file;
    HANDLE search = FindFirstFileA(pattern, &file);
    if (search == INVALID_HANDLE_VALUE) { FreeLibrary(module); return 6; }
    int count = 0, failed = 0;
    do
    {
        if (file.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) continue;
        sprintf(path, "%s\\%s", argv[2], file.cFileName);
        D3DXIMAGE_INFO info;
        ZeroMemory(&info, sizeof(info));
        HRESULT result = getInfo(path, &info);
        if (FAILED(result) || info.ImageFileFormat != D3DXIFF_DDS || !info.Width || !info.Height)
        {
            printf("FAIL %s HRESULT=%08lx\n", file.cFileName, (unsigned long)result);
            ++failed;
        }
        else
        {
            printf("PASS %s %ux%u mips=%u format=%u\n", file.cFileName,
                info.Width, info.Height, info.MipLevels, (unsigned int)info.Format);
            ++count;
        }
    } while (FindNextFileA(search, &file));
    FindClose(search);
    FreeLibrary(module);
    printf("DDS checked: %d; failed: %d; expected: %d\n", count, failed, atoi(argv[3]));
    return failed || count != atoi(argv[3]) ? 1 : 0;
}
