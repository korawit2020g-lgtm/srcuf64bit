#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <cstdio>
int wmain(int argc,wchar_t** argv)
{
    if(argc<5)return 2;
    SetErrorMode(SEM_FAILCRITICALERRORS|SEM_NOGPFAULTERRORBOX);
    if(!SetDllDirectoryW(argv[3]))return 3;
    ACTCTXW description={0};description.cbSize=sizeof(description);
    description.dwFlags=ACTCTX_FLAG_RESOURCE_NAME_VALID|ACTCTX_FLAG_ASSEMBLY_DIRECTORY_VALID;
    description.lpSource=argv[1];description.lpResourceName=MAKEINTRESOURCEW(1);
    description.lpAssemblyDirectory=argv[2];
    HANDLE context=CreateActCtxW(&description);
    if(context==INVALID_HANDLE_VALUE){fwprintf(stderr,L"CONTEXT_FAIL %lu\n",GetLastError());return 4;}
    ULONG_PTR cookie=0;
    if(!ActivateActCtx(context,&cookie)){ReleaseActCtx(context);return 5;}
    // Map the EXE as data only. Resolve all imported symbols without calling
    // its entry point, server startup, configuration loader or database code.
    HMODULE image=LoadLibraryExW(argv[1],NULL,LOAD_LIBRARY_AS_IMAGE_RESOURCE|LOAD_LIBRARY_AS_DATAFILE_EXCLUSIVE);
    if(!image)return 8;
    const BYTE* base=reinterpret_cast<const BYTE*>(reinterpret_cast<ULONG_PTR>(image)&~ULONG_PTR(3));
    const IMAGE_DOS_HEADER* imageDos=reinterpret_cast<const IMAGE_DOS_HEADER*>(base);
    const IMAGE_NT_HEADERS* imageNt=reinterpret_cast<const IMAGE_NT_HEADERS*>(base+imageDos->e_lfanew);
    unsigned imports=0;
    DWORD importRva=imageNt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT].VirtualAddress;
    if(importRva){
        const IMAGE_IMPORT_DESCRIPTOR* descriptor=reinterpret_cast<const IMAGE_IMPORT_DESCRIPTOR*>(base+importRva);
        for(unsigned i=0;descriptor->Name && i<256;++i,++descriptor){
            const char* name=reinterpret_cast<const char*>(base+descriptor->Name);
            HMODULE dependency=LoadLibraryA(name);
            if(!dependency){fprintf(stderr,"IMPORT_DLL_FAIL %s error=%lu\n",name,GetLastError());return 9;}
            DWORD thunkRva=descriptor->OriginalFirstThunk?descriptor->OriginalFirstThunk:descriptor->FirstThunk;
            const IMAGE_THUNK_DATA* thunk=reinterpret_cast<const IMAGE_THUNK_DATA*>(base+thunkRva);
            for(unsigned j=0;thunk->u1.AddressOfData && j<65536;++j,++thunk){
                const char* symbol=NULL;
                if(IMAGE_SNAP_BY_ORDINAL(thunk->u1.Ordinal))
                    symbol=MAKEINTRESOURCEA(IMAGE_ORDINAL(thunk->u1.Ordinal));
                else symbol=reinterpret_cast<const IMAGE_IMPORT_BY_NAME*>(base+thunk->u1.AddressOfData)->Name;
                if(!GetProcAddress(dependency,symbol)){
                    fprintf(stderr,"IMPORT_SYMBOL_FAIL %s error=%lu\n",name,GetLastError());return 10;
                }
                ++imports;
            }
        }
    }
    FreeLibrary(image);
    wprintf(L"#IMPORTS_OK\t%u\n",imports);
    for(int i=4;i<argc;++i){
        HMODULE module=LoadLibraryW(argv[i]);
        if(!module){fwprintf(stderr,L"LOAD_FAIL %ls error=%lu\n",argv[i],GetLastError());return 6;}
        wchar_t path[32768]={0};
        if(!GetModuleFileNameW(module,path,32768))return 7;
        const IMAGE_DOS_HEADER* dos=reinterpret_cast<const IMAGE_DOS_HEADER*>(module);
        const IMAGE_NT_HEADERS* headers=reinterpret_cast<const IMAGE_NT_HEADERS*>(
            reinterpret_cast<const BYTE*>(module)+dos->e_lfanew);
        wprintf(L"%ls\t0x%04x\t%ls\n",argv[i],unsigned(headers->FileHeader.Machine),path);
    }
    DeactivateActCtx(0,cookie);ReleaseActCtx(context);
    return 0;
}
