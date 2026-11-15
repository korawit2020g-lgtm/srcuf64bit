// Actual D3DX mesh hierarchy load against a NULLREF D3D9 device.
// Creates no visible window, loads no textures, modifies no asset files.
#include <windows.h>
#include <d3d9.h>
#include <d3dx9.h>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

struct Row {std::string name;unsigned materials,faces,vertices;};
static void J(const char* s){putchar('"');if(s)for(const unsigned char* p=(const unsigned char*)s;*p;++p){if(*p=='"'||*p=='\\'){putchar('\\');putchar(*p);}else if(*p<32||*p>=127)printf("\\u%04x",unsigned(*p));else putchar(*p);}putchar('"');}
static char* Copy(const char* s){if(!s)return NULL;size_t n=strlen(s)+1;char* p=new char[n];memcpy(p,s,n);return p;}
struct Allocator:public ID3DXAllocateHierarchy {
    std::vector<Row> rows;
    STDMETHOD(CreateFrame)(LPCSTR name,LPD3DXFRAME* frame){if(!frame)return E_POINTER;*frame=new D3DXFRAME;memset(*frame,0,sizeof(D3DXFRAME));(*frame)->Name=Copy(name);D3DXMATRIX m;memset(&m,0,sizeof(m));m._11=m._22=m._33=m._44=1;(*frame)->TransformationMatrix=m;return S_OK;}
    STDMETHOD(CreateMeshContainer)(LPCSTR name,CONST D3DXMESHDATA* mesh,CONST D3DXMATERIAL* materials,CONST D3DXEFFECTINSTANCE*,DWORD count,CONST DWORD* adjacency,LPD3DXSKININFO skin,LPD3DXMESHCONTAINER* output){
        if(!output||!mesh||mesh->Type!=D3DXMESHTYPE_MESH)return E_FAIL;
        *output=new D3DXMESHCONTAINER;memset(*output,0,sizeof(D3DXMESHCONTAINER));LPD3DXMESHCONTAINER p=*output;p->Name=Copy(name);p->MeshData=*mesh;p->MeshData.pMesh->AddRef();
        p->NumMaterials=count;p->pMaterials=count?new D3DXMATERIAL[count]:NULL;
        for(DWORD i=0;i<count;++i){p->pMaterials[i]=materials[i];p->pMaterials[i].pTextureFilename=Copy(materials[i].pTextureFilename);}
        DWORD faces=mesh->pMesh->GetNumFaces();p->pAdjacency=faces?new DWORD[faces*3]:NULL;if(faces&&adjacency)memcpy(p->pAdjacency,adjacency,faces*3*sizeof(DWORD));
        p->pSkinInfo=skin;if(skin)skin->AddRef();Row row;row.name=name?name:"";row.materials=count;row.faces=faces;row.vertices=mesh->pMesh->GetNumVertices();rows.push_back(row);return S_OK;
    }
    STDMETHOD(DestroyFrame)(LPD3DXFRAME frame){if(frame){delete[] frame->Name;delete frame;}return S_OK;}
    STDMETHOD(DestroyMeshContainer)(LPD3DXMESHCONTAINER p){if(!p)return S_OK;delete[] p->Name;for(DWORD i=0;i<p->NumMaterials;++i)delete[] p->pMaterials[i].pTextureFilename;delete[] p->pMaterials;delete[] p->pAdjacency;if(p->pSkinInfo)p->pSkinInfo->Release();if(p->MeshData.pMesh)p->MeshData.pMesh->Release();delete p;return S_OK;}
};
typedef IDirect3D9* (WINAPI *CreateD3DProc)(UINT);
typedef HRESULT (WINAPI *LoadProc)(LPCSTR,DWORD,LPDIRECT3DDEVICE9,LPD3DXALLOCATEHIERARCHY,LPD3DXLOADUSERDATA,LPD3DXFRAME*,LPD3DXANIMATIONCONTROLLER*);
typedef HRESULT (WINAPI *DestroyProc)(LPD3DXFRAME,LPD3DXALLOCATEHIERARCHY);
static void NativeNames(LPD3DXFRAME frame,LPD3DXFRAME parent,std::vector<Row>& rows){if(!frame)return;
    if(frame->pMeshContainer){if((!frame->Name||!strlen(frame->Name))&&parent&&parent->Name){std::string n=parent->Name;n+="[Mesh]";delete[] frame->Name;frame->Name=Copy(n.c_str());}
        for(LPD3DXMESHCONTAINER m=frame->pMeshContainer;m;m=m->pNextMeshContainer){if(!m->Name||!strlen(m->Name)){delete[] m->Name;m->Name=Copy(frame->Name);}Row row;row.name=m->Name?m->Name:"";row.materials=m->NumMaterials;row.faces=m->MeshData.pMesh->GetNumFaces();row.vertices=m->MeshData.pMesh->GetNumVertices();rows.push_back(row);}}
    NativeNames(frame->pFrameSibling,parent,rows);NativeNames(frame->pFrameFirstChild,frame,rows);}
int main(int argc,char** argv){if(argc<3)return 2;HMODULE d3d=LoadLibraryA("d3d9.dll"),dx=LoadLibraryA(argv[1]);if(!d3d||!dx)return 3;CreateD3DProc create=(CreateD3DProc)GetProcAddress(d3d,"Direct3DCreate9");LoadProc load=(LoadProc)GetProcAddress(dx,"D3DXLoadMeshHierarchyFromXA");DestroyProc destroy=(DestroyProc)GetProcAddress(dx,"D3DXFrameDestroy");if(!create||!load||!destroy)return 3;
    IDirect3D9* api=create(D3D_SDK_VERSION);if(!api)return 3;D3DPRESENT_PARAMETERS p;memset(&p,0,sizeof(p));p.Windowed=TRUE;p.SwapEffect=D3DSWAPEFFECT_DISCARD;p.hDeviceWindow=GetDesktopWindow();p.BackBufferWidth=p.BackBufferHeight=16;p.BackBufferFormat=D3DFMT_UNKNOWN;IDirect3DDevice9* device=NULL;HRESULT hr=api->CreateDevice(D3DADAPTER_DEFAULT,D3DDEVTYPE_NULLREF,p.hDeviceWindow,D3DCREATE_SOFTWARE_VERTEXPROCESSING,&p,&device);if(FAILED(hr)){printf("{\"device\":\"NULLREF\",\"status\":\"FAIL\",\"hresult\":\"0x%08lX\"}\n",(unsigned long)hr);api->Release();return 4;}
    unsigned failures=0;for(int i=2;i<argc;++i){Allocator allocator;LPD3DXFRAME root=NULL;LPD3DXANIMATIONCONTROLLER anim=NULL;hr=load(argv[i],D3DXMESH_MANAGED,device,&allocator,NULL,&root,&anim);if(SUCCEEDED(hr)){allocator.rows.clear();NativeNames(root,NULL,allocator.rows);}printf("{\"device\":\"NULLREF\",\"status\":\"%s\",\"hresult\":\"0x%08lX\",\"path\":",FAILED(hr)?"FAIL":"PASS",(unsigned long)hr);J(argv[i]);printf(",\"meshes\":[");for(size_t j=0;j<allocator.rows.size();++j){if(j)putchar(',');const Row& r=allocator.rows[j];printf("{\"name\":");J(r.name.c_str());printf(",\"materialCount\":%u,\"faces\":%u,\"vertices\":%u}",r.materials,r.faces,r.vertices);}puts("]}");if(anim)anim->Release();if(root)destroy(root,&allocator);if(FAILED(hr))++failures;}
    device->Release();api->Release();FreeLibrary(dx);FreeLibrary(d3d);return failures?1:0;}
