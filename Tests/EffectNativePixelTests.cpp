#include <windows.h>
#include <d3dx9.h>
#include <cstdio>
#include <cstring>
#include <vector>
#include <stdexcept>
#include "D:/srcuf/Lib_Engine/Common/CMemPool.h"
#include "D:/srcuf/Lib_Engine/DxCommon/DxVertexFVF.h"
#include "D:/srcuf/Lib_Engine/DxCommon/DxEffectStateCache.h"
typedef LPDIRECT3DDEVICE9 LPDIRECT3DDEVICEQ;
typedef LPDIRECT3DTEXTURE9 LPDIRECT3DTEXTUREQ;
typedef LPDIRECT3DVERTEXBUFFER9 LPDIRECT3DVERTEXBUFFERQ;
#define SAFE_RELEASE(p) do{if(p){(p)->Release();(p)=NULL;}}while(0)
#define SAFE_DELETE(p) do{delete (p);(p)=NULL;}while(0)
struct CDebugSet { static void ToView(int,int,const char*,int){} };
#define private public
#define protected public
namespace Before {
#include "BeforeDynamicVB.h"
DxDynamicVB::BIGVB DxDynamicVB::m_sVB;
LPDIRECT3DINDEXBUFFER9 DxDynamicVB::m_pIBuffer = NULL;
#include "BeforeEffectMethods.inl"
}
namespace After {
#include "AfterDynamicVB.h"
DxDynamicVB::BIGVB DxDynamicVB::m_sVB;
LPDIRECT3DINDEXBUFFER9 DxDynamicVB::m_pIBuffer = NULL;
#include "AfterEffectMethods.inl"
}
#undef private
#undef protected
static int checks=0;
static void Check(bool ok,const char* why){++checks;if(!ok)throw std::runtime_error(why);}
static void Hr(HRESULT result,const char* why){if(FAILED(result)){std::printf("HRESULT=%08lx ",static_cast<unsigned long>(result));throw std::runtime_error(why);}}
static IDirect3DDevice9* device=NULL;
static IDirect3DTexture9* textures[2]={NULL,NULL};
static IDirect3DVertexBuffer9* vertices=NULL;
static IDirect3DIndexBuffer9* indices=NULL;
static IDirect3DSurface9* target=NULL;
static IDirect3DSurface9* staging=NULL;
static IDirect3DSurface9* depth=NULL;
static D3DXMATRIX transforms[2];
static D3DMATERIAL9 material;
static const unsigned WIDTH=128,HEIGHT=128,MAX_QUADS=32;
static void BaselineState(){
    D3DXMATRIX identity;D3DXMatrixIdentity(&identity);
    Hr(device->SetTransform(D3DTS_WORLD,&identity),"world");
    Hr(device->SetTransform(D3DTS_VIEW,&identity),"view");
    Hr(device->SetTransform(D3DTS_PROJECTION,&identity),"projection");
    Hr(device->SetVertexShader(NULL),"fixed vertex processing");
    Hr(device->SetPixelShader(NULL),"fixed pixel processing");
    Hr(device->SetRenderState(D3DRS_ZENABLE,TRUE),"depth test");
    Hr(device->SetRenderState(D3DRS_ZWRITEENABLE,TRUE),"depth writes");
    Hr(device->SetRenderState(D3DRS_ALPHABLENDENABLE,FALSE),"blend disabled baseline");
    Hr(device->SetRenderState(D3DRS_SRCBLEND,D3DBLEND_SRCALPHA),"source blend");
    Hr(device->SetRenderState(D3DRS_DESTBLEND,D3DBLEND_INVSRCALPHA),"destination blend");
    Hr(device->SetRenderState(D3DRS_ALPHATESTENABLE,FALSE),"alpha baseline");
    Hr(device->SetRenderState(D3DRS_LIGHTING,FALSE),"lighting baseline");
    Hr(device->SetRenderState(D3DRS_CULLMODE,D3DCULL_NONE),"cull baseline");
    Hr(device->SetRenderState(D3DRS_BLENDOP,D3DBLENDOP_ADD),"blend op");
    Hr(device->SetRenderState(D3DRS_DEPTHBIAS,0),"depth bias");
    Hr(device->SetTextureStageState(0,D3DTSS_COLOROP,D3DTOP_MODULATE),"color op");
    Hr(device->SetTextureStageState(0,D3DTSS_COLORARG1,D3DTA_TEXTURE),"texture color");
    Hr(device->SetTextureStageState(0,D3DTSS_COLORARG2,D3DTA_DIFFUSE),"diffuse color");
    Hr(device->SetTextureStageState(0,D3DTSS_ALPHAOP,D3DTOP_MODULATE),"alpha op");
    Hr(device->SetTextureStageState(0,D3DTSS_ALPHAARG1,D3DTA_TEXTURE),"texture alpha");
    Hr(device->SetTextureStageState(0,D3DTSS_ALPHAARG2,D3DTA_DIFFUSE),"diffuse alpha");
    Hr(device->SetTextureStageState(1,D3DTSS_COLOROP,D3DTOP_DISABLE),"second stage disabled");
    Hr(device->SetSamplerState(0,D3DSAMP_MINFILTER,D3DTEXF_POINT),"min filter");
    Hr(device->SetSamplerState(0,D3DSAMP_MAGFILTER,D3DTEXF_POINT),"mag filter");
    Hr(device->SetMaterial(&material),"material");
}
template<class Data> static void Common(Data* d,unsigned i){d->nVertexCount=i*4;d->nFaceCount=2;d->pTex=textures[i%2];}
template<class Data> static void Blend(Data* d,unsigned i){
    d->sDESTBLEND.SetValue(i%4==0?D3DBLEND_INVSRCALPHA:D3DBLEND_ONE);
    d->sCOLOROP.SetValue(i%3==0?D3DTOP_MODULATE2X:D3DTOP_MODULATE);
    if(i%5==0)d->sALPHABLENDENABLE.SetValue(TRUE);
}
template<class Data> static void Sequence(Data* d,unsigned i){Common(d,i);Blend(d,i);d->bChangeMatrix=i%3==0;d->matWorld=transforms[i%2];d->sCULLMODE.SetValue(D3DCULL_NONE);}
template<class Data> static void Ground(Data* d,unsigned i){Common(d,i);Blend(d,i);d->matWorld=transforms[i%2];d->dwFVF=D3DFVF_XYZ|D3DFVF_DIFFUSE|D3DFVF_TEX2;d->pMaterial=&material;}
template<class Data> static void Blur(Data* d,unsigned i){Common(d,i);Blend(d,i);d->pmatWorld=i%3?&transforms[i%2]:NULL;}
template<class Data> static void Character(Data* d,unsigned i){Common(d,i);d->nFaceCount=1;d->bAlphaTex=i%3==0;}
#define FILL_NATIVE(ns) \
static void Fill(ns::OPTMSingleSequence::DATA* d,unsigned i){Sequence(d,i);} \
static void Fill(ns::OPTMSingleParticle::DATA* d,unsigned i){Sequence(d,i);} \
static void Fill(ns::OPTMSingleGround::DATA* d,unsigned i){Ground(d,i);} \
static void Fill(ns::OPTMSingleBlurSys::DATA* d,unsigned i){Blur(d,i);} \
static void Fill(ns::OPTMCharParticle::DATA* d,unsigned i){Character(d,i);}
FILL_NATIVE(Before)
FILL_NATIVE(After)
template<class Queue> static std::vector<DWORD> Render(unsigned count){
    BaselineState();Queue queue;queue.OnResetDevice(device);
    Hr(device->Clear(0,NULL,D3DCLEAR_TARGET|D3DCLEAR_ZBUFFER,D3DCOLOR_XRGB(7,11,19),1.0f,0),"clear");
    for(unsigned i=count;i>0;--i){typename Queue::DATA* d=queue.GetData();Fill(d,i-1);queue.InsertData(d);}
    Hr(device->BeginScene(),"begin scene");queue.Render(device);Hr(device->EndScene(),"end scene");
    Hr(device->GetRenderTargetData(target,staging),"read rendered pixels");
    D3DLOCKED_RECT locked;Hr(staging->LockRect(&locked,NULL,D3DLOCK_READONLY),"lock pixels");
    std::vector<DWORD> pixels;pixels.reserve(WIDTH*HEIGHT);
    for(unsigned y=0;y<HEIGHT;++y){const DWORD* row=reinterpret_cast<const DWORD*>(static_cast<const BYTE*>(locked.pBits)+y*locked.Pitch);for(unsigned x=0;x<WIDTH;++x)pixels.push_back(row[x]&0xffffff);}
    Hr(staging->UnlockRect(),"unlock pixels");queue.OnLostDevice();return pixels;
}
template<class B,class A> static void Compare(const char* label,unsigned count){
    std::vector<DWORD> before=Render<B>(count),after=Render<A>(count);Check(before==after,"native D3D9 RGB pixels differ");
    unsigned changed=0;DWORD hash=2166136261UL;
    for(size_t i=0;i<after.size();++i){if(after[i]!=0x070b13)++changed;hash=(hash^after[i])*16777619UL;}
    Check(count==0?changed==0:changed>0,"pixel comparison must not pass on an unexpectedly blank effect");
    std::printf("PIXEL IDENTICAL %s quads=%u changed_pixels=%u RGB_FNV=%08lx\n",label,count,changed,static_cast<unsigned long>(hash));
}
static void Resources(){
    D3DXMatrixIdentity(&transforms[0]);transforms[1]=transforms[0];transforms[1]._41=0.08f;
    std::memset(&material,0,sizeof(material));material.Diffuse.r=material.Diffuse.g=material.Diffuse.b=material.Diffuse.a=1;
    for(unsigned t=0;t<2;++t){
        Hr(device->CreateTexture(8,8,1,0,D3DFMT_A8R8G8B8,D3DPOOL_MANAGED,&textures[t],NULL),"fixture texture");
        D3DLOCKED_RECT l;Hr(textures[t]->LockRect(0,&l,NULL,0),"texture lock");
        for(unsigned y=0;y<8;++y){DWORD* row=reinterpret_cast<DWORD*>(static_cast<BYTE*>(l.pBits)+y*l.Pitch);for(unsigned x=0;x<8;++x)row[x]=D3DCOLOR_ARGB(40+((x+y)%4)*45,t?32:160,t?180:70,100+x*10);}
        Hr(textures[t]->UnlockRect(0),"texture unlock");
    }
    Hr(device->CreateVertexBuffer(MAX_QUADS*4*sizeof(VERTEXCOLORTEX2),D3DUSAGE_WRITEONLY,D3DFVF_XYZ|D3DFVF_DIFFUSE|D3DFVF_TEX2,D3DPOOL_MANAGED,&vertices,NULL),"fixture vertex buffer");
    VERTEXCOLORTEX2* v=NULL;Hr(vertices->Lock(0,0,reinterpret_cast<void**>(&v),0),"vertex lock");
    for(unsigned i=0;i<MAX_QUADS;++i){
        const float size=0.8f-i*0.015f;const float x[4]={-size,size,-size,size},y[4]={size,size,-size,-size};
        for(unsigned j=0;j<4;++j){v[i*4+j].vPos=D3DXVECTOR3(x[j],y[j],0.5f-i*0.003f);v[i*4+j].dwColor=D3DCOLOR_ARGB(180,240,220,200);v[i*4+j].vTex01=D3DXVECTOR2(j%2?1.f:0.f,j/2?1.f:0.f);v[i*4+j].vTex02=v[i*4+j].vTex01;}
    }
    Hr(vertices->Unlock(),"vertex unlock");
    Hr(device->CreateIndexBuffer(MAX_QUADS*6*sizeof(WORD),D3DUSAGE_WRITEONLY,D3DFMT_INDEX16,D3DPOOL_MANAGED,&indices,NULL),"fixture index buffer");
    WORD* index=NULL;Hr(indices->Lock(0,0,reinterpret_cast<void**>(&index),0),"index lock");
    const unsigned pattern[6]={0,1,2,1,3,2};for(unsigned i=0;i<MAX_QUADS;++i)for(unsigned j=0;j<6;++j)index[i*6+j]=static_cast<WORD>(i*4+pattern[j]);Hr(indices->Unlock(),"index unlock");
    Before::DxDynamicVB::m_sVB.pVB=After::DxDynamicVB::m_sVB.pVB=vertices;
    Before::DxDynamicVB::m_pIBuffer=After::DxDynamicVB::m_pIBuffer=indices;
    Hr(device->CreateRenderTarget(WIDTH,HEIGHT,D3DFMT_A8R8G8B8,D3DMULTISAMPLE_NONE,0,FALSE,&target,NULL),"offscreen render target");
    Hr(device->CreateDepthStencilSurface(WIDTH,HEIGHT,D3DFMT_D24S8,D3DMULTISAMPLE_NONE,0,TRUE,&depth,NULL),"offscreen depth");
    Hr(device->CreateOffscreenPlainSurface(WIDTH,HEIGHT,D3DFMT_A8R8G8B8,D3DPOOL_SYSTEMMEM,&staging,NULL),"pixel staging");
    Hr(device->SetRenderTarget(0,target),"bind render target");Hr(device->SetDepthStencilSurface(depth),"bind depth");
}
int main(int argc,char** argv){
    HWND window=CreateWindowExA(0,"STATIC","RAN effect regression (hidden)",WS_POPUP,0,0,WIDTH,HEIGHT,NULL,NULL,GetModuleHandle(NULL),NULL);
    IDirect3D9* d3d=Direct3DCreate9(D3D_SDK_VERSION);int result=1;
    try{
        Check(window!=NULL && d3d!=NULL,"native D3D9 initialization");
        D3DADAPTER_IDENTIFIER9 adapter;Hr(d3d->GetAdapterIdentifier(D3DADAPTER_DEFAULT,0,&adapter),"adapter");std::printf("Native adapter: %s\n",adapter.Description);
        D3DPRESENT_PARAMETERS pp;std::memset(&pp,0,sizeof(pp));pp.Windowed=TRUE;pp.SwapEffect=D3DSWAPEFFECT_DISCARD;pp.hDeviceWindow=window;pp.BackBufferWidth=WIDTH;pp.BackBufferHeight=HEIGHT;pp.BackBufferFormat=D3DFMT_UNKNOWN;
        const bool mixed=argc>1 && std::strcmp(argv[1],"mixed")==0;
        Hr(d3d->CreateDevice(D3DADAPTER_DEFAULT,D3DDEVTYPE_HAL,window,mixed?D3DCREATE_MIXED_VERTEXPROCESSING:D3DCREATE_HARDWARE_VERTEXPROCESSING,&pp,&device),"native device");
        std::printf("Vertex mode: %s; initial software processing=%s\n",mixed?"MIXED (client policy)":"HARDWARE",device->GetSoftwareVertexProcessing()?"yes":"no");Resources();
        const unsigned counts[]={0,1,16};for(unsigned i=0;i<3;++i){
            Compare<Before::OPTMSingleSequence,After::OPTMSingleSequence>("sequence",counts[i]);
            Compare<Before::OPTMSingleGround,After::OPTMSingleGround>("ground",counts[i]);
            Compare<Before::OPTMSingleBlurSys,After::OPTMSingleBlurSys>("blur",counts[i]);
            Compare<Before::OPTMSingleParticle,After::OPTMSingleParticle>("particle",counts[i]);
            Compare<Before::OPTMCharParticle,After::OPTMCharParticle>("character particle",counts[i]);
        }
        std::printf("PASS %d native D3D9 pixel assertions; hidden offscreen synthetic fixtures, not live game testing\n",checks);result=0;
    }catch(const std::exception& error){std::printf("FAIL %s\n",error.what());}
    SAFE_RELEASE(staging);SAFE_RELEASE(depth);SAFE_RELEASE(target);SAFE_RELEASE(indices);SAFE_RELEASE(vertices);SAFE_RELEASE(textures[0]);SAFE_RELEASE(textures[1]);SAFE_RELEASE(device);SAFE_RELEASE(d3d);if(window)DestroyWindow(window);return result;
}
