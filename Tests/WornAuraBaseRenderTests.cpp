#include <windows.h>
#include <algorithm>
#include <vector>
#include <string.h>
#include <stdio.h>
#include "../Lib_Engine/Meshs/SkinPieceBaseVisibility.h"

typedef void* LPDIRECT3DDEVICEQ;
struct D3DXMATRIX { float values[16]; };
typedef D3DXMATRIX* LPD3DXMATRIX;
struct Bone { D3DXMATRIX matCombined; };
struct DxSkeleton { Bone* pBoneRoot; };
struct SMeshContainer { void* pSkinInfo; D3DXMATRIX** ppBoneMatrixPtrs; };
struct CHARSETTING
{
    SMeshContainer* pMeshContainerBase;
    void* pmtrlPiece;
    void* pmtrlSpecular;
    BOOL bWorldIdentity;
    int emRDOP;
};
enum { CTOP_BASE=0, EMCF_SHADOW=1, EMEFFSO_SINGLE_EFF=11, EMEFFSO_GLOW=12 };
struct DxSkinMesh9
{
    int stateCalls, skinDraws, frameDraws;
    DxSkinMesh9() : stateCalls(0), skinDraws(0), frameDraws(0) {}
    void SetDrawState(BOOL,BOOL,BOOL,BOOL,BOOL,float) { ++stateCalls; }
    void DrawMeshContainer(LPDIRECT3DDEVICEQ,const CHARSETTING&) { ++skinDraws; }
    void DrawFrameMesh(LPDIRECT3DDEVICEQ,SMeshContainer*,void*,D3DXMATRIX*) { ++frameDraws; }
};
struct DxEffChar
{
    DWORD order;
    int skeletonCalls, renderCalls;
    LPD3DXMATRIX lastMatrix;
    DxEffChar(DWORD value) : order(value), skeletonCalls(0), renderCalls(0), lastMatrix(NULL) {}
    DWORD GetStateOrder() const { return order; }
    void SetSkeleton(DxSkeleton*) { ++skeletonCalls; }
    void RenderEff(LPDIRECT3DDEVICEQ,LPD3DXMATRIX matrix,float) { ++renderCalls; lastMatrix=matrix; }
};
typedef std::vector<DxEffChar*>::iterator GLEFFCHAR_VEC_ITER;
struct DXEFFCHAR_OPER
{
    bool operator()(DxEffChar* lhs,DWORD rhs) const { return lhs->GetStateOrder()<rhs; }
};
struct DxCharPart
{
    SMeshContainer* m_pmcMesh;
    BOOL m_bRender;
    DWORD m_dwFlag;
    char m_szFileName[64];
    DxSkinMesh9* m_pSkinMesh;
    void* m_pMaterialPiece;
    D3DXMATRIX m_matCombine;
    std::vector<DxEffChar*> m_vecEFFECT;
    DxCharPart() : m_pmcMesh(NULL),m_bRender(TRUE),m_dwFlag(0),m_pSkinMesh(NULL),m_pMaterialPiece(NULL) { m_szFileName[0]=0; }
    HRESULT DrawMeshContainer(LPDIRECT3DDEVICEQ,BOOL,BOOL,BOOL,BOOL,float=0.f);
    HRESULT RenderShadow(LPDIRECT3DDEVICEQ,DxSkeleton*,float);
    void RenderEff(LPDIRECT3DDEVICEQ,DxSkeleton*,const float);
};

// These definitions are extracted verbatim from the actual production CPP.
#include "WornAuraDraw.inl"
#include "WornAuraShadow.inl"
#include "WornAuraEff.inl"

#define CHECK(value) do { if(!(value)) { printf("FAIL line %d\n",__LINE__); return 1; } } while(0)
int main()
{
    DxSkinMesh9 renderer;
    D3DXMATRIX matrix;
    D3DXMATRIX* matrixPtr=&matrix;
    SMeshContainer mesh={reinterpret_cast<void*>(1),&matrixPtr};
    Bone bone;
    DxSkeleton skeleton={&bone};
    DxCharPart part;
    part.m_pmcMesh=&mesh;
    part.m_pSkinMesh=&renderer;
    part.m_dwFlag=3;
    strcpy(part.m_szFileName,"jv_ran_aura53.aps");
    CHECK(part.DrawMeshContainer(NULL,TRUE,FALSE,FALSE,TRUE)==S_OK);
    CHECK(part.RenderShadow(NULL,&skeleton,0.f)==S_OK);
    CHECK(renderer.stateCalls==0 && renderer.skinDraws==0 && renderer.frameDraws==0);
    mesh.pSkinInfo=NULL;
    CHECK(part.DrawMeshContainer(NULL,TRUE,FALSE,FALSE,TRUE)==S_OK);
    CHECK(renderer.stateCalls==0 && renderer.frameDraws==0);
    DxEffChar aura(EMEFFSO_SINGLE_EFF), later(EMEFFSO_GLOW);
    part.m_vecEFFECT.push_back(&aura);
    part.m_vecEFFECT.push_back(&later);
    part.RenderEff(NULL,&skeleton,1.f);
    CHECK(aura.renderCalls==1 && aura.skeletonCalls==1 && aura.lastMatrix==&part.m_matCombine);
    CHECK(later.renderCalls==0);
    mesh.pSkinInfo=reinterpret_cast<void*>(1);
    part.RenderEff(NULL,&skeleton,1.f);
    CHECK(aura.renderCalls==2 && aura.lastMatrix==&bone.matCombined);
    // A different piece with identical flags still draws normally.
    strcpy(part.m_szFileName,"other.aps");
    CHECK(part.DrawMeshContainer(NULL,TRUE,FALSE,FALSE,TRUE)==S_OK);
    CHECK(part.RenderShadow(NULL,&skeleton,0.f)==S_OK);
    CHECK(renderer.skinDraws==2 && renderer.stateCalls==2);
    mesh.pSkinInfo=NULL;
    CHECK(part.DrawMeshContainer(NULL,TRUE,FALSE,FALSE,TRUE)==S_OK);
    CHECK(renderer.frameDraws==1);
    // Original aura flags (no opt-in bit) retain original rendering.
    strcpy(part.m_szFileName,"jv_ran_aura53.aps");
    part.m_dwFlag=1;
    CHECK(part.DrawMeshContainer(NULL,TRUE,FALSE,FALSE,TRUE)==S_OK);
    CHECK(renderer.frameDraws==2);
    // The newly inspected base follows the same worn draw/shadow/effect path.
    strcpy(part.m_szFileName,"ryg_eff_zgmhq.aps");
    part.m_dwFlag=3;
    CHECK(part.DrawMeshContainer(NULL,TRUE,FALSE,FALSE,TRUE)==S_OK);
    CHECK(part.RenderShadow(NULL,&skeleton,0.f)==S_OK);
    CHECK(renderer.frameDraws==2 && renderer.skinDraws==2);
    const int beforeEffect=aura.renderCalls;
    part.RenderEff(NULL,&skeleton,1.f);
    CHECK(aura.renderCalls==beforeEffect+1);
    printf("PASS production worn draw/shadow skip for exact flagged aura; single effect still renders; other pieces unchanged\n");
    return 0;
}
