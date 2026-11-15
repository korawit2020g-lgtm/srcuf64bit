// Read-only native X mesh/material inventory for exact CPS mesh selection.
// No D3D device, rendering, original asset mutation, or network access.
#include <windows.h>
#include <initguid.h>
#include <d3dx9xof.h>
#include <rmxftmpl.h>
#include <rmxfguid.h>
#include <cstdio>
#include <string>
#include <vector>
#include <set>
#include <stdexcept>
#include <cstring>

typedef HRESULT (WINAPI *CreateProc)(ID3DXFile**);
struct Material { std::string name; std::set<std::string> textures; };
struct Mesh { std::string name,frame,nativeName; unsigned count,vertices,faces; std::set<unsigned> used; std::vector<Material> materials; Mesh():count(0),vertices(0),faces(0){} };
struct Inventory { unsigned nodes,frames; std::vector<Mesh> meshes; Inventory():nodes(0),frames(0){} };

static void Check(HRESULT h,const char* what){if(FAILED(h))throw std::runtime_error(what);}
static void J(const std::string& s){putchar('"');for(size_t i=0;i<s.size();++i){unsigned char c=(unsigned char)s[i];if(c=='"'||c=='\\'){putchar('\\');putchar(c);}else if(c<32||c>=127)printf("\\u%04x",unsigned(c));else putchar(c);}putchar('"');}
static std::string Name(ID3DXFileData* d){SIZE_T n=0;Check(d->GetName(NULL,&n),"name length");if(n>65536)throw std::runtime_error("name budget");if(!n)return std::string();std::vector<char> b(n+1,0);Check(d->GetName(&b[0],&n),"name");return std::string(&b[0]);}
static DWORD U32(const unsigned char* p){DWORD v;memcpy(&v,p,4);return v;}

static ID3DXFileData* Resolve(ID3DXFileData* d)
{
    d->AddRef();if(!d->IsReference())return d;
    ID3DXFileEnumObject* e=NULL;ID3DXFileData* target=NULL;
    Check(d->GetEnum(&e),"reference enum");
    std::string name=Name(d);
    HRESULT h=e->GetDataObjectByName(name.c_str(),&target);e->Release();d->Release();
    Check(h,"material reference lookup");if(!target)throw std::runtime_error("null material reference");return target;
}

static void MaterialData(ID3DXFileData* input,Material& material)
{
    ID3DXFileData* d=Resolve(input);
    try {
        GUID t;Check(d->GetType(&t),"material type");if(!IsEqualGUID(t,TID_D3DRMMaterial))throw std::runtime_error("non-material child");
        material.name=Name(d);SIZE_T children=0;Check(d->GetChildren(&children),"material children");
        for(SIZE_T i=0;i<children;++i){ID3DXFileData* c=NULL;Check(d->GetChild(i,&c),"material child");
            GUID ct;HRESULT h=c->GetType(&ct);if(FAILED(h)){c->Release();Check(h,"material child type");}
            if(IsEqualGUID(ct,TID_D3DRMTextureFilename)){
                SIZE_T size=0;LPCVOID p=NULL;h=c->Lock(&size,&p);
                if(FAILED(h)){c->Release();Check(h,"texture string lock");}
                bool valid=size>0&&size<=4096&&p&&((const char*)p)[size-1]==0&&memchr(p,0,size-1)==NULL;
                if(valid&&*(const char*)p)material.textures.insert((const char*)p);
                c->Unlock();if(!valid){c->Release();throw std::runtime_error("texture string bounds");}
            }
            c->Release();
        }
    }catch(...){d->Release();throw;}d->Release();
}

static void MeshData(ID3DXFileData* d,Mesh& mesh)
{
    SIZE_T bytes=0;LPCVOID raw=NULL;Check(d->Lock(&bytes,&raw),"mesh geometry lock");
    bool valid=raw&&bytes>=8;DWORD vertices=0,faces=0;if(valid){vertices=U32((const unsigned char*)raw);valid=vertices<10000000&&bytes>=SIZE_T(8)+SIZE_T(vertices)*12;}
    if(valid)faces=U32((const unsigned char*)raw+4+vertices*12);d->Unlock();if(!valid)throw std::runtime_error("mesh geometry bounds");mesh.vertices=vertices;mesh.faces=faces;
    SIZE_T children=0;Check(d->GetChildren(&children),"mesh children");
    unsigned lists=0;
    for(SIZE_T i=0;i<children;++i){ID3DXFileData* c=NULL;Check(d->GetChild(i,&c),"mesh child");GUID t;HRESULT h=c->GetType(&t);
        if(FAILED(h)){c->Release();Check(h,"mesh child type");}
        if(IsEqualGUID(t,TID_D3DRMMeshMaterialList)){
            if(++lists>1){c->Release();throw std::runtime_error("duplicate material list");}
            SIZE_T size=0;LPCVOID payload=NULL;h=c->Lock(&size,&payload);if(FAILED(h)){c->Release();Check(h,"material list lock");}
            bool valid=payload&&size>=8;DWORD count=0,faces=0;
            if(valid){count=U32((const unsigned char*)payload);faces=U32((const unsigned char*)payload+4);valid=count<65536&&faces<10000000&&size==SIZE_T(8)+SIZE_T(faces)*4;}
            if(valid){mesh.count=count;for(DWORD f=0;f<faces;++f){DWORD index=U32((const unsigned char*)payload+8+f*4);if(index>=count){valid=false;break;}mesh.used.insert(index);}}
            c->Unlock();if(!valid){c->Release();throw std::runtime_error("material list bounds/index");}
            SIZE_T n=0;Check(c->GetChildren(&n),"material count");if(n!=count){c->Release();throw std::runtime_error("material object count mismatch");}
            mesh.materials.resize(count);
            for(SIZE_T j=0;j<n;++j){ID3DXFileData* m=NULL;Check(c->GetChild(j,&m),"material object");try{MaterialData(m,mesh.materials[j]);}catch(...){m->Release();c->Release();throw;}m->Release();}
            if(mesh.used.empty()&&count)mesh.used.insert(0);
        }
        c->Release();
    }
    if(!lists){mesh.count=1;mesh.used.insert(0);mesh.materials.resize(1);}
}

static void Visit(ID3DXFileData* d,Inventory& r,unsigned depth,const std::string& parentFrame)
{
    if(depth>256||++r.nodes>1000000)throw std::runtime_error("tree budget");
    if(d->IsReference())return;GUID type;Check(d->GetType(&type),"node type");std::string frame=parentFrame;
    if(IsEqualGUID(type,TID_D3DRMFrame)){++r.frames;frame=Name(d);
        if(frame.empty()&&!parentFrame.empty()){SIZE_T children=0;Check(d->GetChildren(&children),"unnamed frame children");for(SIZE_T i=0;i<children;++i){ID3DXFileData* child=NULL;Check(d->GetChild(i,&child),"unnamed frame child");GUID ct;HRESULT h=child->GetType(&ct);child->Release();Check(h,"unnamed frame child type");if(IsEqualGUID(ct,TID_D3DRMMesh)){frame=parentFrame+"[Mesh]";break;}}}}
    if(IsEqualGUID(type,TID_D3DRMMesh)){Mesh m;m.name=Name(d);m.frame=frame;m.nativeName=m.name.empty()?frame:m.name;MeshData(d,m);r.meshes.push_back(m);}
    SIZE_T size=0;LPCVOID payload=NULL;Check(d->Lock(&size,&payload),"node lock");bool valid=!size||payload;d->Unlock();if(!valid)throw std::runtime_error("null node payload");
    SIZE_T n=0;Check(d->GetChildren(&n),"node children");if(n>1000000)throw std::runtime_error("child budget");
    for(SIZE_T i=0;i<n;++i){ID3DXFileData* c=NULL;Check(d->GetChild(i,&c),"child");try{Visit(c,r,depth+1,frame);}catch(...){c->Release();throw;}c->Release();}
}

int main(int argc,char** argv)
{
    if(argc<3)return 2;HMODULE module=LoadLibraryA(argv[1]);if(!module)return 3;CreateProc create=(CreateProc)GetProcAddress(module,"D3DXFileCreate");if(!create){FreeLibrary(module);return 3;}
    unsigned failures=0;
    for(int file=2;file<argc;++file){ID3DXFile* reader=NULL;ID3DXFileEnumObject* objects=NULL;Inventory result;std::string error;
        try{Check(create(&reader),"file create");Check(reader->RegisterTemplates(D3DRM_XTEMPLATES,D3DRM_XTEMPLATE_BYTES),"register templates");Check(reader->CreateEnumObject(argv[file],D3DXF_FILELOAD_FROMFILE,&objects),"open X tree");SIZE_T n=0;Check(objects->GetChildren(&n),"root count");if(!n)throw std::runtime_error("empty X tree");
            for(SIZE_T i=0;i<n;++i){ID3DXFileData* d=NULL;Check(objects->GetChild(i,&d),"root object");try{Visit(d,result,0,std::string());}catch(...){d->Release();throw;}d->Release();}
        }catch(const std::exception& e){error=e.what();++failures;}
        if(objects)objects->Release();if(reader)reader->Release();
        printf("{\"status\":\"%s\",\"path\":",error.empty()?"PASS":"FAIL");J(argv[file]);printf(",\"error\":");J(error);printf(",\"nodes\":%u,\"frames\":%u,\"meshes\":[",result.nodes,result.frames);
        for(size_t i=0;i<result.meshes.size();++i){if(i)putchar(',');const Mesh& m=result.meshes[i];printf("{\"name\":");J(m.name);printf(",\"frame\":");J(m.frame);printf(",\"nativeName\":");J(m.nativeName);printf(",\"vertices\":%u,\"faces\":%u,\"runtimeMesh\":%s,\"materialCount\":%u,\"usedMaterialIndices\":[",m.vertices,m.faces,(m.vertices&&m.faces)?"true":"false",m.count);bool comma=false;for(std::set<unsigned>::const_iterator u=m.used.begin();u!=m.used.end();++u){if(comma)putchar(',');printf("%u",*u);comma=true;}printf("],\"materials\":[");
            for(size_t j=0;j<m.materials.size();++j){if(j)putchar(',');printf("{\"index\":%u,\"name\":",unsigned(j));J(m.materials[j].name);printf(",\"textures\":[");comma=false;for(std::set<std::string>::const_iterator t=m.materials[j].textures.begin();t!=m.materials[j].textures.end();++t){if(comma)putchar(',');J(*t);comma=true;}printf("]}");}printf("]}");}
        puts("]}");
    }FreeLibrary(module);return failures?1:0;
}
