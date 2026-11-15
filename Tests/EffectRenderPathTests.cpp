#include <windows.h>
#include <d3dx9.h>
#include <cstdio>
#include <cstring>
#include <map>
#include <vector>
#include <stdexcept>
#include "D:/srcuf/Lib_Engine/Common/CMemPool.h"
#include "D:/srcuf/Lib_Engine/DxCommon/DxVertexFVF.h"
#include "D:/srcuf/Lib_Engine/DxCommon/DxEffectStateCache.h"

static int checks = 0;
static void Check(bool ok, const char* text) { ++checks; if (!ok) throw std::runtime_error(text); }
struct DeviceState {
    std::map<DWORD,DWORD> render, textureStage;
    D3DXMATRIX world;
    void* texture; void* stream; void* indices;
    DWORD fvf, offset, stride;
    D3DMATERIAL9 material;
    DeviceState() : texture(reinterpret_cast<void*>(5)), stream(reinterpret_cast<void*>(9)), indices(reinterpret_cast<void*>(11)), fvf(77), offset(12), stride(19) {
        D3DXMatrixIdentity(&world); world._41 = 13;
        std::memset(&material, 0, sizeof(material));
        for (DWORD i=0; i<256; ++i) render[i] = 1000+i;
        for (DWORD i=0; i<64; ++i) textureStage[i] = 2000+i;
    }
    bool operator==(const DeviceState& other) const {
        return render==other.render && textureStage==other.textureStage &&
            !std::memcmp(&world,&other.world,sizeof(world)) && texture==other.texture &&
            stream==other.stream && indices==other.indices && fvf==other.fvf &&
            offset==other.offset && stride==other.stride && !std::memcmp(&material,&other.material,sizeof(material));
    }
};
struct Draw {
    DeviceState state;
    int primitive, base;
    UINT first, vertices, start, faces;
    bool indexed;
    bool operator==(const Draw& other) const {
        return state==other.state && primitive==other.primitive && base==other.base && first==other.first &&
            vertices==other.vertices && start==other.start && faces==other.faces && indexed==other.indexed;
    }
};
struct FakeDevice;
struct FakeStateBlock {
    FakeDevice* device;
    std::map<DWORD,DWORD> render, texture;
    HRESULT Capture(); HRESULT Apply(); ULONG Release() { delete this; return 0; }
};
struct FakeDevice {
    DeviceState state;
    std::vector<Draw> draws;
    unsigned calls, setRS, setTSS, setTex, getState, captures, applies;
    bool recording, failNext;
    FakeStateBlock* block;
    FakeDevice() : recording(false), failNext(false), block(NULL) { ResetCounters(); }
    void ResetCounters() { calls=setRS=setTSS=setTex=getState=captures=applies=0; draws.clear(); }
    HRESULT SetRenderState(D3DRENDERSTATETYPE type,DWORD value) {
        ++calls; ++setRS; if(failNext){failNext=false;return E_FAIL;}
        if(recording)block->render[type]=value;else state.render[type]=value;return S_OK;
    }
    HRESULT SetTextureStageState(DWORD stage,D3DTEXTURESTAGESTATETYPE type,DWORD value) {
        Check(stage==0,"only texture stage 0 is modified");++calls;++setTSS;
        if(failNext){failNext=false;return E_FAIL;}
        if(recording)block->texture[type]=value;else state.textureStage[type]=value;return S_OK;
    }
    HRESULT GetRenderState(D3DRENDERSTATETYPE type,DWORD* value){++calls;++getState;*value=state.render[type];return S_OK;}
    HRESULT GetTextureStageState(DWORD,D3DTEXTURESTAGESTATETYPE type,DWORD* value){++calls;++getState;*value=state.textureStage[type];return S_OK;}
    HRESULT SetTransform(D3DTRANSFORMSTATETYPE,const D3DXMATRIX* matrix){++calls;state.world=*matrix;return S_OK;}
    HRESULT SetTexture(DWORD,void* texture){++calls;++setTex;state.texture=texture;return S_OK;}
    HRESULT SetFVF(DWORD value){++calls;state.fvf=value;return S_OK;}
    HRESULT SetStreamSource(UINT,void* buffer,UINT offset,UINT stride){++calls;state.stream=buffer;state.offset=offset;state.stride=stride;return S_OK;}
    HRESULT SetIndices(void* indices){++calls;state.indices=indices;return S_OK;}
    HRESULT SetMaterial(const D3DMATERIAL9* material){++calls;state.material=*material;return S_OK;}
    HRESULT BeginStateBlock(){recording=true;block=new FakeStateBlock;block->device=this;return S_OK;}
    HRESULT EndStateBlock(FakeStateBlock** output){*output=block;block=NULL;recording=false;return S_OK;}
    HRESULT DrawPrimitive(D3DPRIMITIVETYPE type,UINT first,UINT faces){
        ++calls;Draw draw={state,type,0,first,0,0,faces,false};draws.push_back(draw);return S_OK;
    }
    HRESULT DrawIndexedPrimitive(D3DPRIMITIVETYPE type,INT base,UINT first,UINT vertices,UINT start,UINT faces){
        ++calls;Draw draw={state,type,base,first,vertices,start,faces,true};draws.push_back(draw);return S_OK;
    }
};
HRESULT FakeStateBlock::Capture(){
    ++device->calls;++device->captures;
    for(std::map<DWORD,DWORD>::iterator i=render.begin();i!=render.end();++i)i->second=device->state.render[i->first];
    for(std::map<DWORD,DWORD>::iterator i=texture.begin();i!=texture.end();++i)i->second=device->state.textureStage[i->first];return S_OK;
}
HRESULT FakeStateBlock::Apply(){
    ++device->calls;++device->applies;
    for(std::map<DWORD,DWORD>::iterator i=render.begin();i!=render.end();++i)device->state.render[i->first]=i->second;
    for(std::map<DWORD,DWORD>::iterator i=texture.begin();i!=texture.end();++i)device->state.textureStage[i->first]=i->second;return S_OK;
}
typedef FakeDevice* LPDIRECT3DDEVICEQ;
typedef void* LPDIRECT3DTEXTUREQ;
typedef void* LPDIRECT3DVERTEXBUFFERQ;
#define LPDIRECT3DSTATEBLOCK9 FakeStateBlock*
#define LPDIRECT3DINDEXBUFFER9 void*
#define SAFE_RELEASE(p) do { if(p){(p)->Release();(p)=NULL;} } while(0)
#define SAFE_DELETE(p) do { delete (p);(p)=NULL; } while(0)
struct CDebugSet { static void ToView(int,int,const char*,int) {} };
#define private public
#define protected public
namespace Before {
#include "BeforeDynamicVB.h"
DxDynamicVB::BIGVB DxDynamicVB::m_sVB;
void* DxDynamicVB::m_pIBuffer = reinterpret_cast<void*>(22);
#include "BeforeEffectMethods.inl"
}
namespace After {
#include "AfterDynamicVB.h"
DxDynamicVB::BIGVB DxDynamicVB::m_sVB;
void* DxDynamicVB::m_pIBuffer = reinterpret_cast<void*>(22);
#include "AfterEffectMethods.inl"
}
#undef private
#undef protected

static D3DXMATRIX matrices[2];
static D3DMATERIAL9 materials[2];
template<class Data> static void Common(Data* data,unsigned i) {
    data->nVertexCount=i*4;data->nFaceCount=2;
    data->pTex=i%5==0?NULL:reinterpret_cast<void*>(100+i%3);
}
template<class Data> static void States(Data* data,unsigned i,bool repeated) {
    if(repeated)data->pTex=reinterpret_cast<void*>(100+i%3);
    if(repeated || i%3){data->sDESTBLEND.SetValue(repeated?D3DBLEND_ONE:(i%2?D3DBLEND_ONE:D3DBLEND_ZERO));}
    if(repeated || i%4)data->sCOLOROP.SetValue(repeated?D3DTOP_MODULATE2X:(i%2?D3DTOP_MODULATE2X:D3DTOP_MODULATE4X));
    if(i%7==0)data->sZWRITEENABLE.SetValue(TRUE);
    if(i%11==0)data->sALPHABLENDENABLE.SetValue(FALSE);
}
template<class Data> static void FillSequence(Data* d,unsigned i,bool r){Common(d,i);States(d,i,r);d->bChangeMatrix=i%4==0;d->matWorld=matrices[i%2];if(i%3)d->sCULLMODE.SetValue(i%2?D3DCULL_NONE:D3DCULL_CW);}
template<class Data> static void FillGround(Data* d,unsigned i,bool r){Common(d,i);States(d,i,r);d->matWorld=matrices[i%2];d->dwFVF=i%2?D3DFVF_XYZ:D3DFVF_XYZ|D3DFVF_DIFFUSE;d->pMaterial=i%3?&materials[i%2]:NULL;if(i%4)d->sALPHAREF.SetValue(i%2?3:9);if(i%5)d->sLIGHTING.SetValue(i%2);}
template<class Data> static void FillBlur(Data* d,unsigned i,bool r){Common(d,i);States(d,i,r);d->pmatWorld=i%4?&matrices[i%2]:NULL;}
template<class Data> static void FillChar(Data* d,unsigned i,int alpha){Common(d,i);d->bAlphaTex=alpha==2 || (alpha==1 && i%3==0);if(alpha==2)d->pTex=reinterpret_cast<void*>(100+i%3);}
#define FILL_OVERLOADS(ns) \
static void Fill(ns::OPTMSingleSequence::DATA* d,unsigned i,int,bool r,int){FillSequence(d,i,r);} \
static void Fill(ns::OPTMSingleParticle::DATA* d,unsigned i,int,bool r,int){FillSequence(d,i,r);} \
static void Fill(ns::OPTMSingleGround::DATA* d,unsigned i,int,bool r,int){FillGround(d,i,r);} \
static void Fill(ns::OPTMSingleBlurSys::DATA* d,unsigned i,int,bool r,int){FillBlur(d,i,r);} \
static void Fill(ns::OPTMCharParticle::DATA* d,unsigned i,int,bool,int a){FillChar(d,i,a);}
FILL_OVERLOADS(Before)
FILL_OVERLOADS(After)
struct Results { std::vector<Draw> draws;DeviceState state;unsigned calls,sets,queries,texture,captures; };
template<class Queue> static Results Run(unsigned count,int kind,bool repeated,int alpha=0){
    FakeDevice device;Queue queue;queue.OnResetDevice(&device);
    device.ResetCounters();
    for(unsigned frame=0;frame<3;++frame){
        device.state.render[D3DRS_DESTBLEND]=800+frame;
        device.state.textureStage[D3DTSS_COLOROP]=900+frame;
        device.state.texture=reinterpret_cast<void*>(90+frame);
        device.state.world._41=70.0f+frame;
        for(unsigned i=count;i>0;--i){typename Queue::DATA* d=queue.GetData();unsigned index=i-1;
            Fill(d,index,kind,repeated,alpha);queue.InsertData(d);
        }
        queue.Render(&device);
        Check(device.draws.size()==count*(frame+1),"every queued effect still draws");
        Check(queue.m_pDataHead==NULL,"queue drained");
        Check(queue.m_pDataPool->GetAmount()==count,"all nodes returned to production memory pool");
    }
    Results result={device.draws,device.state,device.calls,device.setRS+device.setTSS,device.getState,device.setTex,device.captures};
    queue.OnLostDevice();return result;
}
template<class B,class A> static void Compare(const char* label,unsigned count,bool repeat,int alpha=0){
    Results before=Run<B>(count,0,repeat,alpha),after=Run<A>(count,0,repeat,alpha);
    Check(before.draws==after.draws,"draw order, geometry, transforms, texture, alpha and blend states match baseline");
    Check(before.state==after.state,"final device state matches baseline including empty queues");
    Check(after.calls<=before.calls,"no extra D3D calls in fixture");
    if(!count)Check(after.captures==0,"empty queues skip state blocks without leaking device state");
    if(count==256 && repeat)Check(after.sets<before.sets*0.8,"repeated effect state updates measurably reduced");
    if(count && repeat)Check(after.texture+3==before.texture,"one redundant null texture bind removed per non-null-first pass");
    std::printf("A/B %s nodes=%u calls=%u->%u state_sets=%u->%u queries=%u->%u texture_binds=%u->%u\n",label,count,before.calls,after.calls,before.sets,after.sets,before.queries,after.queries,before.texture,after.texture);
}
static void CacheTests(){
    FakeDevice d;DxEffectStateCache cache;
    cache.SetRenderState(&d,D3DRS_CULLMODE,1);cache.SetRenderState(&d,D3DRS_CULLMODE,1);Check(d.setRS==1,"duplicate render state skipped");
    cache.SetRenderState(&d,D3DRS_CULLMODE,2);Check(d.setRS==2 && d.state.render[D3DRS_CULLMODE]==2,"changed state forwarded");
    cache.Reset();cache.SetRenderState(&d,D3DRS_CULLMODE,2);Check(d.setRS==3,"reset invalidates cached state");
    d.failNext=true;cache.SetRenderState(&d,D3DRS_CULLMODE,3);cache.SetRenderState(&d,D3DRS_CULLMODE,2);Check(d.setRS==5,"failure invalidates previous assumption");
    cache.Reset();d.ResetCounters();for(DWORD i=0;i<20;++i)cache.SetRenderState(&d,static_cast<D3DRENDERSTATETYPE>(i),i);Check(d.setRS==20,"full cache forwards new states safely");
    cache.SetRenderState(&d,static_cast<D3DRENDERSTATETYPE>(19),19);Check(d.setRS==21,"uncached overflow is never suppressed");
    cache.Reset();d.ResetCounters();cache.SetTextureStageState(&d,D3DTSS_COLOROP,4);cache.SetTextureStageState(&d,D3DTSS_COLOROP,4);Check(d.setTSS==1,"texture stage duplicate skipped");
    d.failNext=true;cache.SetTextureStageState(&d,D3DTSS_COLOROP,8);cache.SetTextureStageState(&d,D3DTSS_COLOROP,4);Check(d.setTSS==3,"failed texture update invalidates cache");
}
int main(){try{
    D3DXMatrixIdentity(&matrices[0]);matrices[1]=matrices[0];matrices[1]._41=17;matrices[1]._42=-19;
    std::memset(materials,0,sizeof(materials));materials[0].Diffuse.r=1;materials[1].Diffuse.b=1;
    CacheTests();
    const unsigned sizes[]={0,1,2,32,256};
    for(unsigned i=0;i<sizeof(sizes)/sizeof(sizes[0]);++i){
        for(int repeat=0;repeat<2;++repeat){
            Compare<Before::OPTMSingleSequence,After::OPTMSingleSequence>("sequence",sizes[i],repeat!=0);
            Compare<Before::OPTMSingleGround,After::OPTMSingleGround>("ground",sizes[i],repeat!=0);
            Compare<Before::OPTMSingleBlurSys,After::OPTMSingleBlurSys>("blur",sizes[i],repeat!=0);
            Compare<Before::OPTMSingleParticle,After::OPTMSingleParticle>("particle",sizes[i],repeat!=0);
        }
        for(int alpha=0;alpha<3;++alpha)Compare<Before::OPTMCharParticle,After::OPTMCharParticle>("character particle",sizes[i],false,alpha);
    }
    std::printf("PASS %d production effect-path assertions; deterministic device mocks, not live GPU/game testing\n",checks);return 0;
}catch(const std::exception& error){std::printf("FAIL %s\n",error.what());return 1;}}
