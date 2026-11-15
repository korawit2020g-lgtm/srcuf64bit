// ReplaceContainer.h: interface for the CReplaceContainer class.
//
//////////////////////////////////////////////////////////////////////

#pragma once

#include <map>
#include <string>
#include <hash_map>

#include "../Common/basestream.h"
#include "../Common/SerialFile.h"
#include "../Common/StlFunctions.h"
#include "./DxSkinMeshContainer9.h"
#include "./DxSkinMesh9.h"
#include "./DxPieceDefine.h"
#include "./DxSkinAniMan.h"
#include "./DxSTrace.h"
#include "./DxSkinPieceMaterial.h"
#include "./DxUserSlot.h"

#ifndef DxEffChar
class DxEffChar;
#endif

typedef std::vector<DxEffChar*>						GLEFFCHAR_VEC;
typedef GLEFFCHAR_VEC::iterator						GLEFFCHAR_VEC_ITER;
typedef GLEFFCHAR_VEC::reverse_iterator				GLEFFCHAR_VEC_RITER;

enum HAT_HAIR_OPTION
{
	HAT_HAIR_NONE	= 0,	// �� ������ ���Ѵ�.
	HAT_HAIR_BASE	= 1,	// �⺻ �� �������Ѵ�.
	HAT_HAIR_NEW	= 2,	// HAT ���ý� ������ ���ο� �� ������ �Ѵ�.
	HAT_HAIR_HEAD	= 3,	// head & hair will disappear for costum made items //ufdev
	HEAD_HAIR_NEW	= 4,
};

enum ARMOR_CAPE_OPTION
{
	ARMOR_CAPE_NONE	= 0,	// �� ������ ���Ѵ�.
	ARMOR_CAPE_BASE	= 1,
	ARMOR_CAPE_NEW	= 2,	// �⺻ �� �������Ѵ�.
};

enum WAIST_PANT_OPTION
{
	WAIST_PANT_NONE	= 0,	// �� ������ ���Ѵ�.
	WAIST_PANT_BASE = 1,
	WAIST_PANT_NEW	= 2,	// �⺻ �� �������Ѵ�.
};

struct DxSkinPiece
{
public:
	enum 
	{ 
		VERSION_CPSNEW	= 0x0302,  
		VERSION_CPS		= 0x0201,  
		VERSION_ENCRYPT = 0x0200,
	};

public:
	char*				m_szFileName;

	DWORD				m_dwRef;

	char*				m_szXFileName;
	DxSkinMesh9*		m_pSkinMesh;

	char*				m_szSkeleton;
	DxSkeleton*			m_pSkeleton;

	EMPIECECHAR			m_emType;
	EMPEACEZONEWEAPON	m_emWeaponWhereBack;
	char*				m_szMeshName;
	PSMESHCONTAINER		m_pmcMesh;
	DWORD				m_dwVertexNUM;			// ���� ������ �̸�.. �־� ���´�.

	DWORD				m_dwMaterialNum;
	SMATERIAL_PIECE*	m_pMaterialPiece;

	DXSUSER_SLOT		m_dxUserSlot;
	// Note : ���� ȿ���� ����ִ����� �˾Ƴ��� Flag �ǽð� ����
	//
	DWORD				m_dwFlags;

	// Note : ȿ�� ����, Save, Load
	DWORD				m_dwFlag;

	//	Note : ���� ��ġ�� ��.
	//
	VECTRACE			m_vecTrace;

	//	Note : ��Ų ������ ������ ȿ����.
	//
	GLEFFCHAR_VEC		m_vecEFFECT;

	DWORD GetSlot() const				{ return m_emType; }

public:
	HAT_HAIR_OPTION m_emHairHairOption;
	TSTRING	m_strAddHairCps;

	/* 3-8-23 Armor & Cape Combine - ufdev */
	ARMOR_CAPE_OPTION m_emArmorCapeOption;
	TSTRING	m_strAddCapeCps;
	/* 3-8-23 Waist & Pants Combine - ufdev */
	WAIST_PANT_OPTION m_emWaistPantOption;
	TSTRING	m_strAddWaistCps;

public:
	// ���ڿ� ������ ����. �� ��� �� ���ΰ�~?
	HAT_HAIR_OPTION GetHatHairOption() const							{ return m_emHairHairOption; }
	void			SetHatHairOption( HAT_HAIR_OPTION emType )			{ m_emHairHairOption=emType; }
	BOOL			IsHatHairOption( HAT_HAIR_OPTION emType ) const		{ return m_emHairHairOption==emType ? TRUE : FALSE; }

	const TSTRING& GetAddHairCps() const	{ return m_strAddHairCps; }

	/* 3-8-23 Armor & Cape Combine - ufdev */
	ARMOR_CAPE_OPTION GetArmorCapeOption() const							{ return m_emArmorCapeOption; }
	void			SetArmorCapeOption( ARMOR_CAPE_OPTION emType )			{ m_emArmorCapeOption=emType; }
	BOOL			IsArmorCapeOption( ARMOR_CAPE_OPTION emType ) const		{ return m_emArmorCapeOption==emType ? TRUE : FALSE; }
	const TSTRING& GetAddCapeCps() const	{ return m_strAddCapeCps; }

	/* 3-8-23 Waist & Pants Combine - ufdev */
	WAIST_PANT_OPTION GetWaistPantOption() const							{ return m_emWaistPantOption; }
	void			SetWaistPantOption( WAIST_PANT_OPTION emType )			{ m_emWaistPantOption=emType; }
	BOOL			IsWaistPantOption( WAIST_PANT_OPTION emType ) const		{ return m_emWaistPantOption==emType ? TRUE : FALSE; }
	const TSTRING& GetAddWaistCps() const	{ return m_strAddWaistCps; }

protected:
	void SumEffFlag ();

public:
	void SelectMesh ( PSMESHCONTAINER pmcMesh );

public:
	void AddEffList ( DxEffChar* pEffChar );
	void DelEffList ( DxEffChar* pEffChar );
	int	EffUp( DWORD dwIndex );
	int	EffDown( DWORD dwIndex );

public:
	HRESULT SetSkinMesh ( const char* szXFileName, const char* szSkeleton, LPDIRECT3DDEVICEQ pd3dDevice, const BOOL bThread );

public:
	HRESULT LoadPiece ( const char* szFile, LPDIRECT3DDEVICEQ pd3dDevice, const BOOL bThread );
	HRESULT LoadPiece_0101 ( basestream &SFile, LPDIRECT3DDEVICEQ pd3dDevice, const BOOL bThread );
	HRESULT LoadPiece_0102 ( basestream &SFile, LPDIRECT3DDEVICEQ pd3dDevice, const BOOL bThread );
	HRESULT LoadPiece_0103 ( basestream &SFile, LPDIRECT3DDEVICEQ pd3dDevice, const BOOL bThread );
	HRESULT LoadPiece_0104 ( basestream &SFile, LPDIRECT3DDEVICEQ pd3dDevice, const BOOL bThread );
	HRESULT LoadPiece_0105 ( basestream &SFile, LPDIRECT3DDEVICEQ pd3dDevice, const BOOL bThread );
	HRESULT LoadPiece_0106 ( basestream &SFile, LPDIRECT3DDEVICEQ pd3dDevice, const BOOL bThread );
	HRESULT LoadPiece_0107 ( basestream &SFile, LPDIRECT3DDEVICEQ pd3dDevice, const BOOL bThread );

	HRESULT LoadPiece_0108 ( basestream &SFile, LPDIRECT3DDEVICEQ pd3dDevice, const BOOL bThread );
	HRESULT LoadPiece_0109 ( basestream &SFile, LPDIRECT3DDEVICEQ pd3dDevice, const BOOL bThread );
	HRESULT LoadPiece_0110 ( basestream &SFile, LPDIRECT3DDEVICEQ pd3dDevice, const BOOL bThread );
	HRESULT LoadPiece_0112_0113 ( basestream &SFile, LPDIRECT3DDEVICEQ pd3dDevice, const BOOL bThread );
	HRESULT LoadPiece_0114_0115 ( basestream &SFile, LPDIRECT3DDEVICEQ pd3dDevice, const BOOL bThread );
	HRESULT LoadPiece_0116 ( basestream &SFile, LPDIRECT3DDEVICEQ pd3dDevice, const BOOL bThread );
	HRESULT LoadPiece_0200 ( basestream &SFile, LPDIRECT3DDEVICEQ pd3dDevice, const BOOL bThread );
	HRESULT LoadPiece_0201 ( basestream &SFile, LPDIRECT3DDEVICEQ pd3dDevice, const BOOL bThread );
	HRESULT LoadPiece_0301 ( basestream &SFile, LPDIRECT3DDEVICEQ pd3dDevice, const BOOL bThread );

	HRESULT SavePiece ( const char* szFile );

public:
	HRESULT InitDeviceObjects ( LPDIRECT3DDEVICEQ pd3dDevice );
	HRESULT RestoreDeviceObjects ( LPDIRECT3DDEVICEQ pd3dDevice );
	HRESULT InvalidateDeviceObjects ();
	HRESULT DeleteDeviceObjects();
	void ClearAll ();

public:
	HRESULT FrameMove ( float fTime, float fElapsedTime );
	HRESULT Render ( LPDIRECT3DDEVICEQ pd3dDevice, D3DXMATRIX &matRot, DxSkeleton* pSkeleton );
	HRESULT MeshEditRender ( LPDIRECT3DDEVICEQ pd3dDevice, D3DXMATRIX &matRot, DxSkeleton* pSkeleton );
	HRESULT RenderTEST( LPDIRECT3DDEVICEQ pd3dDevice, D3DXMATRIX &matRot, DxSkeleton* pSkeleton );

public:
	HRESULT DrawMeshContainer ( LPDIRECT3DDEVICEQ pd3dDevice, BOOL bOriginDraw=TRUE, BOOL bAlpha=FALSE, BOOL bShadow=FALSE, BOOL bAlphaTex=TRUE );
	HRESULT DrawTraceVert ( LPDIRECT3DDEVICEQ pd3dDevice );
	HRESULT DrawSelTraceVert ( LPDIRECT3DDEVICEQ pd3dDevice, const char* szSelVert );

public:
	SVERTEXINFLU* GetTracePos ( std::string strTrace );
	void SetTracePos ( std::string strTrace, SVERTEXINFLU &sVertInflu );
	void DelTracePos ( std::string strTrace );

	//	pBoneMatrice -> (����) ������ �޴� ���� ������ �������� ��쿡 ������ ����.
	HRESULT CalculateVertexInflu ( std::string strTrace, D3DXVECTOR3 &vVert, D3DXVECTOR3 &vNormal, LPD3DXMATRIX pBoneMatrice=NULL );

	HRESULT CalculateBoundingBox ( LPDIRECT3DDEVICEQ pd3dDevice, D3DXVECTOR3 &vMax, D3DXVECTOR3 &vMin );

public:
	DWORD GetVertexNUM()	{ return m_dwVertexNUM; }	// ���� ����.

public:
	void CreateCartoonMesh( LPDIRECT3DDEVICEQ pd3dDevice, float fThickness, float fSizeADD );

public:
	DxSkinPiece ();
	~DxSkinPiece ();
};
typedef DxSkinPiece*	PDXSKINPIECE;


class DxSkinPieceContainer  
{
private:
	typedef std::map<std::string,DxSkinPiece*>				PIECEMAP;
	typedef std::map<std::string,DxSkinPiece*>::iterator	PIECEMAP_ITER;

protected:
	char			m_szPath[MAX_PATH];

public:
	void			SetPath ( char* szPath )	{ StringCchCopy( m_szPath, MAX_PATH, szPath ); }
	char*			GetPath ()					{ return m_szPath; }

protected:
	LPDIRECT3DDEVICEQ	m_pd3dDevice;
	PIECEMAP			m_mapSkinPiece;

public:
	DxSkinPiece* LoadPiece ( const char* szFile, LPDIRECT3DDEVICEQ pd3dDevice, const BOOL bThread );
	HRESULT ReleasePiece ( const char* szFile );
	HRESULT DeletePiece ( const char* szFile );
	DxSkinPiece* FindPiece ( const char* szFile );

public:
	HRESULT CleanUp ();

public:
	HRESULT InitDeviceObjects ( LPDIRECT3DDEVICEQ pd3dDevice );
	HRESULT RestoreDeviceObjects ( LPDIRECT3DDEVICEQ pd3dDevice );
	HRESULT InvalidateDeviceObjects ();
	HRESULT DeleteDeviceObjects();
	HRESULT FinalCleanup();

protected:
	DxSkinPieceContainer();

public:
	virtual ~DxSkinPieceContainer();

public:
	static DxSkinPieceContainer& GetInstance();
};

