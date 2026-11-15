#include "stdafx.h"

#include "../DxCommon/DxMethods.h"
#include "../DxCommon/EDITMESHS.h"
#include "../NaviMesh/NavigationMesh.h"
#include "../Common/SerialFile.h"
#include "basestream.h"
#include "../Common/StlFunctions.h"

#include <algorithm>
#include "DxLandGateMan.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif


BOOL DxLandGateMan::m_bREND = TRUE;

/*multi-gate system*/
void DxLandGate::SetGate ( DWORD dwFlags, DWORD GateID, const D3DXVECTOR2 &vDiv )
{
	m_dwGeteFlags = dwFlags;
	m_GateID = GateID;
	m_vDiv = vDiv;
}

void DxLandGate::SetPos ( const D3DXVECTOR3 &vPos )
{
	D3DXVECTOR3 vSize = m_vMax - m_vMin;

	m_vMax = vPos + vSize/2;
	m_vMin = vPos - vSize/2;
}

void DxLandGate::SetBox ( const D3DXVECTOR3 &vMax, const D3DXVECTOR3 &vMin )
{
	GASSERT(vMax.x>=vMin.x);
	GASSERT(vMax.y>=vMin.y);
	GASSERT(vMax.z>=vMin.z);

	m_vMax = vMax;
	m_vMin = vMin;
}

D3DXVECTOR3 DxLandGate::GetGenPos ( DxLandGate::EMGENPOS_SEL emGenSel )
{
	if ( m_dwStartPNum==0 )		return D3DXVECTOR3(0,0,0);

	DWORD dwGenPos = 0;
	switch ( emGenSel )
	{
	case GEN_FIRST:
		{
			dwGenPos = 0;
		}
		break;

	case GEN_RENDUM:
		{
			if ( ++m_dwLastUsedPos < m_dwStartPNum )
			{
				dwGenPos = m_dwLastUsedPos;
			}
			else
			{
				dwGenPos = m_dwLastUsedPos = 0;
			}
		}
		break;
	};

	return m_pvStartPos[dwGenPos];
}

void DxLandGate::SetObjRotate90()
{
	D3DXMATRIX matRotate;
	D3DXMatrixRotationY( &matRotate, D3DX_PI*0.5f );

	D3DXMatrixAABBTransform( m_vMax, m_vMin, matRotate );

	for ( DWORD i=0; i<m_dwStartPNum; i++ )
	{
		D3DXVec3TransformCoord( &m_pvStartPos[i], &m_pvStartPos[i], &matRotate );
	}
}

HRESULT DxLandGate::Load ( basestream	&SFile )
{
	DWORD dwVer, dwSize;
	SFile >> dwVer;
	SFile >> dwSize;

	 if (dwVer == VERSION) // VERSION = 0x0102 จาก DxLandGateMan.h
    {
        // โหลดข้อมูล Multi-gate ตามโครงสร้าง PROPERTY ปัจจุบัน
        SFile.ReadBuffer(&m_Prop, sizeof(PROPERTY));
        if (m_Prop.m_dwStartPNum != 0)
        {
            m_pvStartPos = new D3DXVECTOR3[m_Prop.m_dwStartPNum];
            SFile.ReadBuffer(m_pvStartPos, sizeof(D3DXVECTOR3) * m_Prop.m_dwStartPNum);
        }
    }

	else if( dwVer == 0x0103 )
	{
		PROPERTY_101 Prop;
		char	m_szDummy[67];
		memset( m_szDummy, 0, sizeof(char)*67 );

		SFile.ReadBuffer ( &m_Prop.m_szName, sizeof(char)*MAX_SZNAME );
		SFile.ReadBuffer ( &m_szDummy, sizeof(char)*67 );

		SFile >> Prop.m_GateID;
		SFile >> Prop.m_dwGeteFlags;
		SFile >> Prop.m_dwStartPNum;

		const WORD wNUM = 8;

		char	szName[MAX_SZNAME];
		memset( szName, 0, sizeof(char)*MAX_SZNAME );

		for( int i=0; i<wNUM; ++i )
		{
			SFile.ReadBuffer ( &szName, sizeof(char)*MAX_SZNAME );
		}

		float fVal = 0;
		for( int i=0; i<wNUM; ++i )
		{
			SFile >> fVal;
		}

		SNATIVEID sidToMapID[wNUM];
        for (int i = 0; i < wNUM; ++i)
        {
            SFile >> sidToMapID[i].dwID;
            m_Prop.m_ToMapID[i] = sidToMapID[i]; // เก็บ Multi-gate
        }

		DWORD dwToGATE[wNUM];
        for (int i = 0; i < wNUM; ++i)
        {
            SFile >> dwToGATE[i];
            m_Prop.m_ToGateID[i] = dwToGATE[i]; // เก็บ Multi-gate
        }


		BOOL bBOOL;
		SFile >> bBOOL;

		SFile >> Prop.m_vDiv.x;
		SFile >> Prop.m_vDiv.y;
		SFile >> Prop.m_vMin.x;
		SFile >> Prop.m_vMin.y;
		SFile >> Prop.m_vMin.z;
		SFile >> Prop.m_vMax.x;
		SFile >> Prop.m_vMax.y;
		SFile >> Prop.m_vMax.z;

		 // ตั้งค่า Multi-gate เพิ่มเติม
        m_Prop.m_dwToMapNum = 0;
        for (int i = 0; i < wNUM; ++i)
        {
            if (m_Prop.m_ToMapID[i].IsValidNativeID())
                m_Prop.m_dwToMapNum++;
            else
                break; // หยุดเมื่อเจอ MapID ที่ไม่ถูกต้อง
        }
        m_Prop.m_bNewSystem = FALSE; // หรือใช้ bBOOL ถ้าต้องการ
        for (int i = 0; i < MAX_GATE_OUT; ++i)
        {
            m_Prop.m_szNameKEY[i][0] = '\0'; // ตั้งค่า default
            m_Prop.m_dwNameINDEX[i] = GATE_OUT_INDEX_NULL;
        }

        if (m_Prop.m_dwStartPNum != 0)
        {
            m_pvStartPos = new D3DXVECTOR3[m_Prop.m_dwStartPNum];
            SFile.ReadBuffer(m_pvStartPos, sizeof(D3DXVECTOR3) * m_Prop.m_dwStartPNum);
        }
	}
	else if( dwVer == 0x0102 )
	{
		PROPERTY_101 Prop;
		char	m_szDummy[67];
		memset( m_szDummy, 0, sizeof(char)*67 );

		SFile.ReadBuffer ( &m_Prop.m_szName, sizeof(char)*MAX_SZNAME );
		SFile.ReadBuffer ( &m_szDummy, sizeof(char)*67 );

		SFile >> Prop.m_GateID;
		SFile >> Prop.m_dwGeteFlags;
		SFile >> Prop.m_dwStartPNum;
		SFile >> m_Prop.m_ToMapID[0].dwID; // เก็บใน index 0
		SFile >> Prop.m_ToGateID;

		SFile >> Prop.m_vDiv.x;
		SFile >> Prop.m_vDiv.y;
		SFile >> Prop.m_vMin.x;
		SFile >> Prop.m_vMin.y;
		SFile >> Prop.m_vMin.z;
		SFile >> Prop.m_vMax.x;
		SFile >> Prop.m_vMax.y;
		SFile >> Prop.m_vMax.z;

		// ตั้งค่า Multi-gate: ใช้ปลายทางเดียว
        m_Prop.m_dwToMapNum = 1;
        m_Prop.m_bNewSystem = FALSE;
        for (int i = 1; i < MAX_GATE_OUT; ++i)
        {
            m_Prop.m_ToMapID[i] = SNATIVEID(false);
            m_Prop.m_ToGateID[i] = 0;
            m_Prop.m_szNameKEY[i][0] = '\0';
            m_Prop.m_dwNameINDEX[i] = GATE_OUT_INDEX_NULL;
        }
        m_Prop.m_szNameKEY[0][0] = '\0';
        m_Prop.m_dwNameINDEX[0] = GATE_OUT_INDEX_NULL;

        if (m_Prop.m_dwStartPNum != 0)
        {
            m_pvStartPos = new D3DXVECTOR3[m_Prop.m_dwStartPNum];
            SFile.ReadBuffer(m_pvStartPos, sizeof(D3DXVECTOR3) * m_Prop.m_dwStartPNum);
        }
	}
	else if (dwVer == 0x0101)
    {
        SFile.ReadBuffer(&m_Prop.m_szName, sizeof(char) * 68); // 68 ในโค้ดเดิม
        SFile >> m_Prop.m_GateID;
        SFile >> m_Prop.m_dwGeteFlags;
        SFile >> m_Prop.m_dwStartPNum;
        SFile.ReadBuffer(&m_Prop.m_ToMapID[0], sizeof(SNATIVEID)); // เก็บใน index 0
        SFile >> m_Prop.m_ToGateID[0];
        SFile.ReadBuffer(&m_Prop.m_vDiv, sizeof(D3DXVECTOR2));
        SFile >> m_Prop.m_vMin;
        SFile >> m_Prop.m_vMax;

        // ตั้งค่า Multi-gate: ใช้ปลายทางเดียว
        m_Prop.m_dwToMapNum = 1;
        m_Prop.m_bNewSystem = FALSE;
        for (int i = 1; i < MAX_GATE_OUT; ++i)
        {
            m_Prop.m_ToMapID[i] = SNATIVEID(false);
            m_Prop.m_ToGateID[i] = 0;
            m_Prop.m_szNameKEY[i][0] = '\0';
            m_Prop.m_dwNameINDEX[i] = GATE_OUT_INDEX_NULL;
        }
        m_Prop.m_szNameKEY[0][0] = '\0';
        m_Prop.m_dwNameINDEX[0] = GATE_OUT_INDEX_NULL;

        if (m_Prop.m_dwStartPNum != 0)
        {
            m_pvStartPos = new D3DXVECTOR3[m_Prop.m_dwStartPNum];
            SFile.ReadBuffer(m_pvStartPos, sizeof(D3DXVECTOR3) * m_Prop.m_dwStartPNum);
        }
	}
	else if (dwVer == 0x0100)
    {
        PROPERTY_100 sProp;
        SFile.ReadBuffer(&sProp, sizeof(PROPERTY_100));

        StringCchCopy(m_Prop.m_szName, MAX_SZNAME, sProp.m_szName);
        m_Prop.m_GateID = sProp.m_GateID;
        m_Prop.m_dwGeteFlags = sProp.m_dwGeteFlags;
        m_Prop.m_dwStartPNum = sProp.m_dwStartPNum;
        m_Prop.m_ToMapID[0] = sProp.m_ToMapID; // เก็บใน index 0
        m_Prop.m_ToGateID[0] = sProp.m_ToGateID;
        m_Prop.m_vDiv = sProp.m_vDiv;
        m_Prop.m_vMin = sProp.m_vMin;
        m_Prop.m_vMax = sProp.m_vMax;

        // ตั้งค่า Multi-gate: ใช้ปลายทางเดียว
        m_Prop.m_dwToMapNum = 1;
        m_Prop.m_bNewSystem = FALSE;
        for (int i = 1; i < MAX_GATE_OUT; ++i)
        {
            m_Prop.m_ToMapID[i] = SNATIVEID(false);
            m_Prop.m_ToGateID[i] = 0;
            m_Prop.m_szNameKEY[i][0] = '\0';
            m_Prop.m_dwNameINDEX[i] = GATE_OUT_INDEX_NULL;
        }
        m_Prop.m_szNameKEY[0][0] = '\0';
        m_Prop.m_dwNameINDEX[0] = GATE_OUT_INDEX_NULL;

        if (m_Prop.m_dwStartPNum != 0)
        {
            m_pvStartPos = new D3DXVECTOR3[m_Prop.m_dwStartPNum];
            SFile.ReadBuffer(m_pvStartPos, sizeof(D3DXVECTOR3) * m_Prop.m_dwStartPNum);
        }
    }
    else
    {
        CDebugSet::ErrorVersion("DxLandGate::Load", dwVer);
        SFile.SetOffSet(SFile.GetfTell() + dwSize);
    }

    return S_OK;
}

HRESULT DxLandGate::Save ( CSerialFile	&SFile )
{
	DWORD dwSize = sizeof(PROPERTY) + sizeof(DWORD) + sizeof(D3DXVECTOR3)*m_dwStartPNum;

	SFile << (DWORD)VERSION;
	SFile << dwSize;

	SFile.WriteBuffer ( &m_Prop, sizeof(PROPERTY) );
		
	if ( m_Prop.m_dwStartPNum != 0 )
	{
		SFile.WriteBuffer ( m_pvStartPos, sizeof(D3DXVECTOR3)*m_Prop.m_dwStartPNum );
	}

	return S_OK;
}

void DxLandGate::operator= ( DxLandGate &LandGate )
{
	m_Prop = LandGate.m_Prop;

	SAFE_DELETE_ARRAY(m_pvStartPos);
	m_pvStartPos = new D3DXVECTOR3[m_Prop.m_dwStartPNum];
	memcpy ( m_pvStartPos, LandGate.m_pvStartPos, sizeof(D3DXVECTOR3)*m_Prop.m_dwStartPNum );
}

BOOL DxLandGate::MakeStartPos ( NavigationMesh* pNaviMesh )
{
	GASSERT(pNaviMesh);
	SAFE_DELETE_ARRAY(m_pvStartPos);

	D3DXVECTOR3 vTestUp;
	D3DXVECTOR3 vTestDown;

	D3DXVECTOR3 vCollision;
	DWORD dwCollisionID;
	BOOL bCollision;
	D3DXVECTOR3 vCenter = (m_vMax+m_vMin)/2;

	m_dwStartPNum = 0;
	std::vector<D3DXVECTOR3> PosArray;
	for ( float fX=(m_vMin.x+m_vDiv.x); fX<(m_vMax.x-m_vDiv.x); fX+=m_vDiv.x )
	for ( float fZ=(m_vMin.z+m_vDiv.y); fZ<(m_vMax.z-m_vDiv.y); fZ+=m_vDiv.y )
	{
		vTestUp = D3DXVECTOR3(fX,m_vMax.y,fZ);
		vTestDown = D3DXVECTOR3(fX,-FLT_MAX,fZ);

		pNaviMesh->IsCollision ( vTestUp, vTestDown, vCollision, dwCollisionID, bCollision );
		if ( bCollision )
		{
			PosArray.push_back ( vCollision );
			m_dwStartPNum++;
		}
	}
	
	if ( m_dwStartPNum == 0 )
	{
		vTestUp = D3DXVECTOR3(vCenter.x, m_vMax.y, vCenter.z );
		vTestDown = D3DXVECTOR3(vCenter.x, -FLT_MAX, vCenter.z );

		pNaviMesh->IsCollision ( vTestUp, vTestDown, vCollision, dwCollisionID, bCollision );
		if ( bCollision )
		{
			m_pvStartPos = new D3DXVECTOR3[1];
			m_pvStartPos[0] = vCollision;
			m_dwStartPNum = 1;
		}
		else	return FALSE;
	}
	else
	{
		//	Note : PosArray ?? ???? ????? ?????? ?????? ???? ????.
		//
		m_pvStartPos = new D3DXVECTOR3[m_dwStartPNum];
		if ( m_dwStartPNum > 1 )
		{
			std_afunc::CCompare Comp(vCenter);
			std::sort ( PosArray.begin(), PosArray.end(), Comp );

			for ( DWORD j=0; j<m_dwStartPNum; j++ )
				m_pvStartPos[j] = *(PosArray.begin()+j);
		}
	}

	return TRUE;
}

HRESULT DxLandGate::Render ( LPDIRECT3DDEVICEQ pd3dDevice, DWORD dwRenderColor /*= 0xffffffff*/ )
{
	EDITMESHS::RENDERAABB ( pd3dDevice, m_vMax, m_vMin, dwRenderColor );

	for ( DWORD i=0; i<m_dwStartPNum; i++ )
	{
		EDITMESHS::RENDERSPHERE ( pd3dDevice, m_pvStartPos[i], 2.0f, NULL, dwRenderColor );
	}

	return S_OK;
}
/*multi-gate system*/
char* DxLandGate::GetNameKEY( DWORD dwIndex )
{
	if ( dwIndex < MAX_GATE_OUT )
	{
		return m_szNameKEY[dwIndex];
	}

	return  m_szNameKEY[DEFAULT_GATE_OUT_INDEX];
}
/*multi-gate system*/
DWORD DxLandGate::GetNameINDEX( DWORD dwIndex )
{
	if ( dwIndex < MAX_GATE_OUT )
	{
		return m_dwNameINDEX[dwIndex];
	}

	return  m_dwNameINDEX[DEFAULT_GATE_OUT_INDEX];
}
/*multi-gate system*/
SNATIVEID DxLandGate::GetToMapID( DWORD dwIndex )
{
	if ( dwIndex < MAX_GATE_OUT )
	{
		return m_ToMapID[dwIndex];
	}

	return  m_ToMapID[DEFAULT_GATE_OUT_INDEX];
}
/*multi-gate system*/
DWORD DxLandGate::GetToGateID( DWORD dwIndex )
{
	if ( dwIndex < MAX_GATE_OUT )
	{
		return m_ToGateID[dwIndex];
	}

	return  m_ToGateID[DEFAULT_GATE_OUT_INDEX];
}
/*multi-gate system*/
void DxLandGate::SetNameKEY( DWORD dwIndex, const char* szNameKEY )
{
	if ( dwIndex < MAX_GATE_OUT )
	{
		StringCchCopy( m_szNameKEY[dwIndex], MAX_SZNAME, szNameKEY );
	}
}
/*multi-gate system*/
void DxLandGate::SetNameINDEX( DWORD dwIndex, DWORD dwNameINDEX )
{
	if ( dwIndex < MAX_GATE_OUT )
	{
		m_dwNameINDEX[dwIndex] = dwNameINDEX;
	}
}
/*multi-gate system*/
void DxLandGate::SetToMapID( DWORD dwIndex, SNATIVEID sMapID )
{
	if ( dwIndex < MAX_GATE_OUT )
	{
		m_ToMapID[dwIndex] = sMapID;
	}
}
/*multi-gate system*/
void DxLandGate::SetToGateID( DWORD dwIndex, DWORD dwGateID )
{
	if ( dwIndex < MAX_GATE_OUT )
	{
		m_ToGateID[dwIndex] = dwGateID;
	}
}
/*multi-gate system*/
void DxLandGate::CountToMap()
{
	m_dwToMapNum = 0;

	for( DWORD i=0; i<MAX_GATE_OUT; ++i )
	{
		if ( m_ToMapID[i].IsValidNativeID() )
		{
			m_dwToMapNum++;
		}
	}
}

DxLandGateMan::DxLandGateMan(void) :
	m_dwNumLandGate(0),
	m_pLandGateList(NULL),
	m_pLandGateTree(NULL)
{
}

DxLandGateMan::~DxLandGateMan(void)
{
	CleanUp ();
}

void DxLandGateMan::AddLandGate ( PDXLANDGATE pLandGate )
{
	m_dwNumLandGate++;
	pLandGate->m_pNext = m_pLandGateList;
	m_pLandGateList = pLandGate;
}

void DxLandGateMan::DelLandGate ( char* szName )
{
	GASSERT(szName);
	PDXLANDGATE pCur, pBack;

	if ( !strcmp(m_pLandGateList->GetName(),szName) )
	{
		pCur = m_pLandGateList;
		m_pLandGateList = m_pLandGateList->m_pNext;

		pCur->m_pNext = NULL;
		delete pCur;

		m_dwNumLandGate--;
		return;
	}

	pCur = m_pLandGateList;
	while ( pCur )
	{
		if ( !strcmp(pCur->GetName(),szName) )
		{
			pBack->m_pNext = pCur->m_pNext;

			pCur->m_pNext = NULL;
			delete pCur;

			m_dwNumLandGate--;
			return;
		}

		pBack = pCur;
		pCur = pCur->m_pNext;
	}
}

void DxLandGateMan::DelLandGate ( DWORD dwGateID )
{
	PDXLANDGATE pGATE = FindLandGate( dwGateID );
	if ( pGATE )
		DelLandGate( pGATE->GetName() );
}

PDXLANDGATE DxLandGateMan::FindLandGate ( const char* szName )
{
	GASSERT(szName);

	PDXLANDGATE pCur = m_pLandGateList;
	while ( pCur )
	{
		if ( !strcmp(szName,pCur->GetName()) )	return pCur;
		pCur = pCur->m_pNext;
	}

	return NULL;
}

PDXLANDGATE DxLandGateMan::FindLandGate ( DWORD dwGateID )
{
	PDXLANDGATE pCur = m_pLandGateList;
	while ( pCur )
	{
		if ( dwGateID == pCur->GetGateID() )	return pCur;
		pCur = pCur->m_pNext;
	}

	return NULL;
}

void DxLandGateMan::BuildTree ()
{
	COLLISION::MakeAABBTree ( m_pLandGateTree, m_pLandGateList );
}

void DxLandGateMan::SetObjRotate90()
{
	PDXLANDGATE pCur = m_pLandGateList;
	while( pCur )
	{
		pCur->SetObjRotate90();
		pCur = pCur->m_pNext;
	}
	COLLISION::MakeAABBTree( m_pLandGateTree, m_pLandGateList );
}

PDXLANDGATE DxLandGateMan::DetectGate ( const D3DXVECTOR3 &vPos )
{
	if ( !m_pLandGateTree )		return NULL;

	PDXLANDGATE pLandGate = (PDXLANDGATE) COLLISION::IsCollisonPointToOBJAABBTree ( m_pLandGateTree, vPos );

	if ( pLandGate )	return pLandGate;
	return NULL;
}

void DxLandGateMan::CleanUp ()
{
	m_dwNumLandGate = 0;
	SAFE_DELETE(m_pLandGateList);
	SAFE_DELETE(m_pLandGateTree);
}

HRESULT DxLandGateMan::Render ( LPDIRECT3DDEVICEQ pd3dDevice, DWORD dwRenderColor /*= 0xffffffff*/ )
{
	PDXLANDGATE pCur = m_pLandGateList;
	while ( pCur )
	{
		pCur->Render ( pd3dDevice, dwRenderColor );
		pCur = pCur->m_pNext;
	}

	return S_OK;
}

VOID DxLandGateMan::SaveCsvHead( std::fstream &SFile )
{
	SFile << "Gate Name" << ",";
	SFile << "Gate ID" << ",";
	SFile << "Type" << ",";
	
	SFile << "SizeA" << ",";
	SFile << "SizeB" << ",";
	/*multi-gate system*/
	for ( DWORD i=0; i<DxLandGate::MAX_GATE_OUT; ++i )
	{
		SFile << "ToMapMID " << i << ",";
		SFile << "ToMapSID " << i << ",";
		SFile << "ToGate " << i << ",";
		SFile << "NameINDEX " << i << ",";
		SFile << "NameKEY " << i << ",";
	}
	SFile << "dwToMapNum" << ",";
	SFile << "bNewSystem" << ",";
}

VOID DxLandGateMan::SaveCsv( std::fstream &SFile )
{
	PDXLANDGATE pCur = m_pLandGateList;
	while ( pCur )
	{
		SFile << pCur->GetName() << ",";
		SFile << pCur->GetGateID() << ",";

		SFile << pCur->GetFlags() << ",";

		

		SFile << pCur->GetDiv().x << ",";
		SFile << pCur->GetDiv().y << ",";
		/*multi-gate system*/
		for ( DWORD i=0; i<DxLandGate::MAX_GATE_OUT; ++i )
		{
			SNATIVEID sMapID = pCur->GetToMapID(i);
			DWORD dwGateID = pCur->GetToGateID(i);
			DWORD dwNameINDEX = pCur->GetNameINDEX(i);
			std::string strNameKEY = pCur->GetNameKEY(i);

			SFile << sMapID.wMainID << ",";
			SFile << sMapID.wSubID << ",";
			SFile << dwGateID << ",";
			SFile << dwNameINDEX << ",";
			SFile << strNameKEY << ",";
		}

		SFile << pCur->GetToMapNum() << ",";
		SFile << pCur->GetNewSystem() << ",";

		SFile << std::endl;

		pCur = pCur->m_pNext;
	};
}

VOID DxLandGateMan::LoadCsv( CStringArray &StrArray )
{
	PDXLANDGATE pCur = new DxLandGate;

	int			iCsvCur = 0;
	DWORD	    dwFlags;
	DWORD	    dwGateID;
	
	D3DXVECTOR2 vDiv;

	pCur->SetName( StrArray[ iCsvCur++ ] );

	dwGateID = (DWORD)atoi( StrArray[ iCsvCur++ ] );
	dwFlags  = (DWORD)atoi( StrArray[ iCsvCur++ ] );



	vDiv.x = (float)atof( StrArray[ iCsvCur++ ] );
	vDiv.y = (float)atof( StrArray[ iCsvCur++ ] );



	/*multi-gate system*/
	pCur->SetGate( dwFlags, dwGateID, vDiv );

	/*multi-gate system*/
	for ( DWORD i=0; i<DxLandGate::MAX_GATE_OUT; ++i )
	{
		SNATIVEID sMapID(false);
		DWORD dwGateID(0);
		DWORD dwNameINDEX(0);
		std::string strNameKEY("");

		sMapID.wMainID = (WORD)atoi( StrArray[ iCsvCur++ ] );
		sMapID.wSubID  = (WORD)atoi( StrArray[ iCsvCur++ ] );
		dwGateID = (DWORD)atoi( StrArray[ iCsvCur++ ] );
		dwNameINDEX = (DWORD)atoi( StrArray[ iCsvCur++ ] );
		strNameKEY = std::string( StrArray[ iCsvCur++ ] );

		pCur->SetToMapID( i, sMapID );
		pCur->SetToGateID( i, dwGateID );
		pCur->SetNameINDEX( i, dwNameINDEX );
		pCur->SetNameKEY( i, strNameKEY.c_str() );
	}

	DWORD dwToMapNum = (DWORD)atoi( StrArray[ iCsvCur++ ] );
	BOOL bNewSystem = (BOOL)atoi( StrArray[ iCsvCur++ ] );
	pCur->SetToMapNum(dwToMapNum);
	pCur->SetNewSystem(bNewSystem);


	AddLandGate ( pCur );
}

HRESULT DxLandGateMan::Load ( basestream &SFile )
{
	BOOL bExist = FALSE;
	CleanUp ();

	SFile >> bExist;
	while ( bExist )
	{
		PDXLANDGATE pCur = new DxLandGate;
		pCur->Load ( SFile );
	
		AddLandGate ( pCur );

		SFile >> bExist;
	}

	BuildTree ();

	return S_OK;
}

HRESULT DxLandGateMan::Save ( CSerialFile	&SFile )
{
	PDXLANDGATE pCur = m_pLandGateList;
	while ( pCur )
	{
		SFile << TRUE;
		pCur->Save ( SFile );

		pCur = pCur->m_pNext;
	};
	
	SFile << FALSE;

	return S_OK;
}

DxLandGateMan& DxLandGateMan::operator= ( DxLandGateMan &LandGateMan )
{
	CleanUp ();

	PDXLANDGATE pCur = LandGateMan.m_pLandGateList;
	while ( pCur )
	{
		DxLandGate *pNew = new DxLandGate;
		*pNew = *pCur;
		AddLandGate ( pNew );

		pCur = pCur->m_pNext;
	}

	BuildTree();

	return *this;
}

