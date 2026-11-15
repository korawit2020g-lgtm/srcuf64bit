// Read-only .x syntax/data-tree validation. No rendering device or texture load.
// Compatible with the workspace's Visual C++ 7 compiler and DirectX headers.
#include <windows.h>
#include <initguid.h>
#include <d3dx9xof.h>
#include <rmxftmpl.h>
#include <rmxfguid.h>
#include <stdio.h>

typedef HRESULT (WINAPI *FileCreateProc)(ID3DXFile**);

struct Counts
{
    unsigned long nodes;
    unsigned long meshes;
    unsigned long frames;
    Counts() : nodes(0), meshes(0), frames(0) {}
};

static HRESULT Visit(ID3DXFileData* data, Counts& counts, unsigned int depth)
{
    if (depth > 256 || counts.nodes > 1000000) return E_FAIL;
    ++counts.nodes;
    if (data->IsReference()) return S_OK;
    GUID type;
    HRESULT hr = data->GetType(&type);
    if (FAILED(hr)) return hr;
    if (IsEqualGUID(type, TID_D3DRMMesh)) ++counts.meshes;
    if (IsEqualGUID(type, TID_D3DRMFrame)) ++counts.frames;
    SIZE_T size = 0;
    LPCVOID payload = NULL;
    hr = data->Lock(&size, &payload);
    if (FAILED(hr)) return hr;
    if (size && !payload) { data->Unlock(); return E_FAIL; }
    hr = data->Unlock();
    if (FAILED(hr)) return hr;
    SIZE_T children = 0;
    hr = data->GetChildren(&children);
    if (FAILED(hr) || children > 1000000) return FAILED(hr) ? hr : E_FAIL;
    for (SIZE_T i = 0; i < children; ++i)
    {
        ID3DXFileData* child = NULL;
        hr = data->GetChild(i, &child);
        if (FAILED(hr) || !child) return FAILED(hr) ? hr : E_FAIL;
        hr = Visit(child, counts, depth + 1);
        child->Release();
        if (FAILED(hr)) return hr;
    }
    return S_OK;
}

int main(int argc, char** argv)
{
    if (argc < 3) { fprintf(stderr, "Usage: ValidateXFiles absolute-d3dx9-dll file.x ...\n"); return 2; }
    HMODULE library = LoadLibraryA(argv[1]);
    if (!library) { fprintf(stderr, "D3DX DLL load failed: %lu\n", GetLastError()); return 2; }
    FileCreateProc create = (FileCreateProc)GetProcAddress(library, "D3DXFileCreate");
    if (!create) { fprintf(stderr, "D3DXFileCreate unavailable\n"); FreeLibrary(library); return 2; }
    int failures = 0;
    for (int file = 2; file < argc; ++file)
    {
        ID3DXFile* reader = NULL;
        ID3DXFileEnumObject* objects = NULL;
        Counts counts;
        HRESULT hr = create(&reader);
        if (SUCCEEDED(hr)) hr = reader->RegisterTemplates(D3DRM_XTEMPLATES, D3DRM_XTEMPLATE_BYTES);
        if (SUCCEEDED(hr)) hr = reader->CreateEnumObject(argv[file], D3DXF_FILELOAD_FROMFILE, &objects);
        if (SUCCEEDED(hr))
        {
            SIZE_T children = 0;
            hr = objects->GetChildren(&children);
            if (SUCCEEDED(hr) && children == 0) hr = E_FAIL;
            for (SIZE_T i = 0; SUCCEEDED(hr) && i < children; ++i)
            {
                ID3DXFileData* child = NULL;
                hr = objects->GetChild(i, &child);
                if (SUCCEEDED(hr) && child) hr = Visit(child, counts, 0);
                else if (SUCCEEDED(hr)) hr = E_FAIL;
                if (child) child->Release();
            }
        }
        if (objects) objects->Release();
        if (reader) reader->Release();
        if (FAILED(hr))
        {
            ++failures;
            fprintf(stderr, "FAIL\t%s\t0x%08lX\n", argv[file], (unsigned long)hr);
        }
        else printf("PASS\t%s\tnodes=%lu\tmeshes=%lu\tframes=%lu\n", argv[file], counts.nodes, counts.meshes, counts.frames);
    }
    FreeLibrary(library);
    return failures ? 1 : 0;
}
