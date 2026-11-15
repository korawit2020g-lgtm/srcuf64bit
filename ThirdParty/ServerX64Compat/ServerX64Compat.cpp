#include <windows.h>
#include <stdio.h>

#include "dxfile.h"
#include "dxerr9.h"
#include "ijl.h"
#include "vorbis/vorbisfile.h"
#include "tbb/task_scheduler_init.h"

extern "C" const char* WINAPI DXGetErrorString9A(HRESULT hr)
{
    static __declspec(thread) char buffer[32];
    sprintf_s(buffer, "HRESULT 0x%08lX", static_cast<unsigned long>(hr));
    return buffer;
}

extern "C" const WCHAR* WINAPI DXGetErrorString9W(HRESULT hr)
{
    static __declspec(thread) WCHAR buffer[32];
    swprintf_s(buffer, L"HRESULT 0x%08lX", static_cast<unsigned long>(hr));
    return buffer;
}

extern "C" HRESULT WINAPI DXTraceW(
    const char* strFile,
    DWORD dwLine,
    HRESULT hr,
    const WCHAR* strMsg,
    BOOL bPopMsgBox)
{
    WCHAR buffer[1024];
    swprintf_s(
        buffer,
        L"%S(%lu): %s (HRESULT 0x%08lX)\n",
        strFile ? strFile : "",
        static_cast<unsigned long>(dwLine),
        strMsg ? strMsg : L"DirectX error",
        static_cast<unsigned long>(hr));
    OutputDebugStringW(buffer);
    if (bPopMsgBox)
        MessageBoxW(NULL, buffer, L"DirectX error", MB_OK | MB_ICONERROR);
    return hr;
}

extern "C" HRESULT WINAPI DirectXFileCreate(LPDIRECTXFILE* directXFile)
{
    if (directXFile)
        *directXFile = NULL;
    return E_NOTIMPL;
}

extern "C" IJLERR __stdcall ijlInit(JPEG_CORE_PROPERTIES*)
{
    return IJL_INVALID_ENCODER;
}

extern "C" IJLERR __stdcall ijlFree(JPEG_CORE_PROPERTIES*)
{
    return IJL_OK;
}

extern "C" IJLERR __stdcall ijlWrite(JPEG_CORE_PROPERTIES*, IJLIOTYPE)
{
    return IJL_INVALID_ENCODER;
}

extern "C" int ov_clear(OggVorbis_File*) { return -1; }
extern "C" int ov_open(FILE*, OggVorbis_File*, char*, long) { return -1; }
extern "C" long ov_bitrate(OggVorbis_File*, int) { return -1; }
extern "C" long ov_streams(OggVorbis_File*) { return 0; }
extern "C" double ov_time_total(OggVorbis_File*, int) { return 0.0; }
extern "C" vorbis_info* ov_info(OggVorbis_File*, int) { return NULL; }
extern "C" long ov_read(OggVorbis_File*, char*, int, int, int, int, int*) { return 0; }

void tbb::task_scheduler_init::initialize(int)
{
    my_scheduler = NULL;
}

void tbb::task_scheduler_init::terminate()
{
    my_scheduler = NULL;
}
