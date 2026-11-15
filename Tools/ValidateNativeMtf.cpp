// Validate staged MTFs using the actual legacy decrypt method + game D3DX DLL.
// Does not create a rendering device or change game files.
#include <windows.h>
#include <d3dx9.h>
#include <stdio.h>
#include <string.h>
#include <vector>
#include "../Lib_Engine/DxCommon/MemoryTexture.h"
#define SAFE_DELETE_ARRAY(value) { if(value) { delete[] value; value=NULL; } }
#include "NativeMtfDecrypt.inl"

typedef HRESULT (WINAPI* InfoProc)(LPCVOID,UINT,D3DXIMAGE_INFO*);

static bool Read(const char* path,std::vector<BYTE>& bytes)
{
    FILE* stream=fopen(path,"rb");
    if(!stream) return false;
    fseek(stream,0,SEEK_END);
    long size=ftell(stream);
    fseek(stream,0,SEEK_SET);
    if(size<=0 || size>32*1024*1024) { fclose(stream); return false; }
    bytes.resize(size);
    bool ok=fread(&bytes[0],1,size,stream)==(size_t)size;
    fclose(stream);
    return ok;
}

int main(int argc,char** argv)
{
    if(argc<4 || (argc-2)%2) return 2;
    HMODULE library=LoadLibraryA(argv[1]);
    if(!library) return 2;
    InfoProc getInfo=(InfoProc)GetProcAddress(library,"D3DXGetImageInfoFromFileInMemory");
    if(!getInfo) { FreeLibrary(library); return 2; }
    int failures=0;
    for(int index=2;index<argc;index+=2)
    {
        std::vector<BYTE> expected;
        bool ok=Read(argv[index+1],expected);
        FILE* file=fopen(argv[index],"rb");
        CMemoryTexture texture;
        int type=-1;
        ok=ok && file && texture.DecryptTexture(file,type);
        if(file) fclose(file);
        ok=ok && type==0 && texture.GetSize()==(int)expected.size();
        if(ok) ok=memcmp(texture.GetData(),&expected[0],expected.size())==0;
        D3DXIMAGE_INFO info;
        ZeroMemory(&info,sizeof(info));
        HRESULT hr=ok ? getInfo(texture.GetData(),texture.GetSize(),&info) : E_FAIL;
        ok=ok && SUCCEEDED(hr) && info.Width && info.Height;
        if(ok) printf("PASS native decrypt + exact PNG bytes + D3DX: %s %ux%u\n",argv[index],info.Width,info.Height);
        else { ++failures; printf("FAIL %s HRESULT=0x%08lX\n",argv[index],(unsigned long)hr); }
    }
    FreeLibrary(library);
    return failures ? 1 : 0;
}
