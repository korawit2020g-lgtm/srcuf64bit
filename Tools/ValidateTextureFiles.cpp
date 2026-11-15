// Read-only image-info validation through the target's D3DX9 DLL. VC7-compatible.
#include <windows.h>
#include <d3dx9.h>
#include <stdio.h>

typedef HRESULT (WINAPI* ImageInfoProc)(LPCSTR, D3DXIMAGE_INFO*);

int main(int argc, char** argv)
{
    if (argc < 3) { fprintf(stderr, "Usage: ValidateTextureFiles absolute-d3dx9-dll image ...\n"); return 2; }
    HMODULE library = LoadLibraryA(argv[1]);
    if (!library) { fprintf(stderr, "D3DX DLL load failed: %lu\n", GetLastError()); return 2; }
    ImageInfoProc getInfo = (ImageInfoProc)GetProcAddress(library, "D3DXGetImageInfoFromFileA");
    if (!getInfo) { FreeLibrary(library); return 2; }
    int failures = 0;
    for (int i = 2; i < argc; ++i)
    {
        D3DXIMAGE_INFO info;
        ZeroMemory(&info, sizeof(info));
        HRESULT hr = getInfo(argv[i], &info);
        if (FAILED(hr) || !info.Width || !info.Height || info.Width > 16384 || info.Height > 16384)
        {
            fprintf(stderr, "FAIL\t%s\tHRESULT=0x%08lX\n", argv[i], (unsigned long)hr);
            ++failures;
        }
        else
            printf("PASS\t%s\twidth=%u\theight=%u\tmips=%u\tformat=%u\tnative=%u\n", argv[i],
                   info.Width, info.Height, info.MipLevels, (unsigned int)info.Format, (unsigned int)info.ImageFileFormat);
    }
    FreeLibrary(library);
    return failures ? 1 : 0;
}
