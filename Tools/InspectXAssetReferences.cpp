// Read-only DirectX X data-tree and material texture-reference inspection.
// No renderer, D3D device, game process, data mutation, or network access.
#include <windows.h>
#include <initguid.h>
#include <d3dx9xof.h>
#include <rmxftmpl.h>
#include <rmxfguid.h>
#include <stdio.h>
#include <string>
#include <set>

typedef HRESULT (WINAPI *FileCreateProc)(ID3DXFile**);
struct Counts {
    unsigned long nodes, meshes, frames;
    std::set<std::string> textures;
    Counts() : nodes(0), meshes(0), frames(0) {}
};

static void J(const char* value)
{
    putchar('"');
    for (const unsigned char* p = (const unsigned char*)value; *p; ++p) {
        if (*p == '\\' || *p == '"') { putchar('\\'); putchar(*p); }
        else if (*p < 32 || *p >= 127) printf("\\u%04x", unsigned(*p));
        else putchar(*p);
    }
    putchar('"');
}

static HRESULT Visit(ID3DXFileData* data, Counts& c, unsigned depth)
{
    if (depth > 256 || c.nodes > 1000000) return E_FAIL;
    ++c.nodes;
    if (data->IsReference()) return S_OK;
    GUID type;
    HRESULT hr = data->GetType(&type);
    if (FAILED(hr)) return hr;
    if (IsEqualGUID(type,TID_D3DRMMesh)) ++c.meshes;
    if (IsEqualGUID(type,TID_D3DRMFrame)) ++c.frames;
    SIZE_T size = 0;
    LPCVOID payload = NULL;
    hr = data->Lock(&size,&payload);
    if (FAILED(hr)) return hr;
    if (size && !payload) { data->Unlock(); return E_FAIL; }
    if (IsEqualGUID(type,TID_D3DRMTextureFilename)) {
        char text[4096];
        // The D3DX9 X-data API returns this single STRING inline, including NUL.
        // Copy only its locked size; no unchecked pointer dereference or scan.
        if (!size || size>sizeof(text) || ((const char*)payload)[size-1]!=0 ||
            memchr(payload,0,size-1)!=NULL) { data->Unlock(); return E_FAIL; }
        memcpy(text,payload,size);
        if (*text) c.textures.insert(text);
    }
    hr = data->Unlock();
    if (FAILED(hr)) return hr;
    SIZE_T children = 0;
    hr = data->GetChildren(&children);
    if (FAILED(hr) || children > 1000000) return FAILED(hr) ? hr : E_FAIL;
    for (SIZE_T i=0; i<children; ++i) {
        ID3DXFileData* child = NULL;
        hr = data->GetChild(i,&child);
        if (FAILED(hr) || !child) return FAILED(hr) ? hr : E_FAIL;
        hr = Visit(child,c,depth+1);
        child->Release();
        if (FAILED(hr)) return hr;
    }
    return S_OK;
}

int main(int argc,char** argv)
{
    if (argc<3) return 2;
    HMODULE library=LoadLibraryA(argv[1]);
    if(!library) { fprintf(stderr,"D3DX DLL load failed: %lu\n",GetLastError()); return 2; }
    FileCreateProc create=(FileCreateProc)GetProcAddress(library,"D3DXFileCreate");
    if(!create) { FreeLibrary(library); return 2; }
    unsigned failures=0;
    for(int file=2;file<argc;++file) {
        ID3DXFile* reader=NULL;
        ID3DXFileEnumObject* objects=NULL;
        Counts counts;
        HRESULT hr=create(&reader);
        if(SUCCEEDED(hr)) hr=reader->RegisterTemplates(D3DRM_XTEMPLATES,D3DRM_XTEMPLATE_BYTES);
        if(SUCCEEDED(hr)) hr=reader->CreateEnumObject(argv[file],D3DXF_FILELOAD_FROMFILE,&objects);
        if(SUCCEEDED(hr)) {
            SIZE_T children=0;
            hr=objects->GetChildren(&children);
            if(SUCCEEDED(hr) && !children) hr=E_FAIL;
            for(SIZE_T i=0;SUCCEEDED(hr) && i<children;++i) {
                ID3DXFileData* child=NULL;
                hr=objects->GetChild(i,&child);
                if(SUCCEEDED(hr) && child) hr=Visit(child,counts,0);
                else if(SUCCEEDED(hr)) hr=E_FAIL;
                if(child) child->Release();
            }
        }
        if(objects) objects->Release();
        if(reader) reader->Release();
        if(FAILED(hr)) ++failures;
        printf("{\"status\":\"%s\",\"path\":",FAILED(hr)?"FAIL":"PASS");J(argv[file]);
        printf(",\"hresult\":\"0x%08lX\",\"nodes\":%lu,\"meshes\":%lu,\"frames\":%lu,\"textures\":[",(unsigned long)hr,counts.nodes,counts.meshes,counts.frames);
        bool comma=false;
        for(std::set<std::string>::const_iterator i=counts.textures.begin();i!=counts.textures.end();++i) {
            if(comma) putchar(',');J(i->c_str());comma=true;
        }
        puts("]}");
    }
    FreeLibrary(library);
    return failures?1:0;
}
