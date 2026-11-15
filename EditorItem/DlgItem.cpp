// DlgItem.cpp : implementation file
//

#include "stdafx.h"
#include "EditorItem.h"
#include "DlgItem.h"
#include "EditorItemIconLoader.h"
#include "EtcFunction.h"
#include "GLOGIC.h"
#include "DxCommon9/DXUT.h"
#include "d3dx9tex.h"
#include "DxResponseMan.h"
#include "Common/SubPath.h"

// CDlgItem dialog

IMPLEMENT_DYNAMIC(CDlgItem, CDialog)

CDlgItem::CDlgItem(CWnd* pParent /*=NULL*/)
	: CDialog(CDlgItem::IDD, pParent)
	, m_SELECTED( NATIVEID_NULL() )
	, m_hIconBitmap( NULL ) /*ufdev show icon item*/
{
	m_vecData.clear();
	m_vecResult.clear();
}

CDlgItem::~CDlgItem()
{
}

void CDlgItem::DoDataExchange(CDataExchange* pDX)
{
	CDialog::DoDataExchange(pDX);
	DDX_Control(pDX, IDC_LIST_SELECT, m_listSELECT );
	DDX_Control(pDX, IDC_STATIC_ITEM_ICON, m_staticIcon ); /*ufdev show icon item*/
}


BEGIN_MESSAGE_MAP(CDlgItem, CDialog)
	ON_LBN_SELCHANGE(IDC_LIST_SELECT, OnLbnSelchangeListSelect)
	ON_BN_CLICKED(IDC_BUTTON_SEARCH, OnBnClickedButtonSearch)
END_MESSAGE_MAP()


// CDlgItem message handlers
BOOL CDlgItem::OnInitDialog()
{
	CDialog::OnInitDialog();

	ReadData();
	SelectionReset();
	ClearIconPreview(); /*ufdev show icon item*/

	const int nSEARCHSIZE = 4;

	std::string strSEARCH[nSEARCHSIZE] =
	{
		"Search Name",
		"Search MID",
		"Search SID",
		"Search Type",
	};

	SetWin_Combo_Init( this, IDC_COMBO_SEARCH, strSEARCH, nSEARCHSIZE );
	SetWin_Text( this, IDC_EDIT_SEARCH, "" );

	SearchData();

	return TRUE;
}

static bool IsAbsPath( const std::string& s )
{
	if ( s.size() >= 2 && s[1] == ':' ) return true;
	if ( s.size() >= 2 && s[0] == '\\' && s[1] == '\\' ) return true;
	// "\Textures\..." is relative to APP folder in this project
	if ( s.size() >= 1 && (s[0] == '\\' || s[0] == '/') ) return false;
	return false;
}

static std::string NormalizeDDSPath_DlgItem( const std::string& inPath )
{
	if ( inPath.size() <= 0 ) return "";

	if ( inPath.size() >= 2 && inPath[1] == ':' ) return inPath;
	if ( inPath.size() >= 2 && inPath[0] == '\\' && inPath[1] == '\\' ) return inPath;

	std::string rel = inPath;
	if ( rel.size() && (rel[0] == '\\' || rel[0] == '/') )
		rel = rel.substr(1);

	if ( rel.find('\\') == std::string::npos && rel.find('/') == std::string::npos )
		rel = std::string("Textures\\Gui\\") + rel;

	std::string base = SUBPATH::APP_ROOT;
	if ( base.size() && base[base.size()-1] != '\\' && base[base.size()-1] != '/' )
		base += "\\";

	return base + rel;
}

void CDlgItem::ClearIconPreview()
{
	if ( m_staticIcon.GetSafeHwnd() )
	{
		m_staticIcon.SetBitmap( NULL );
	}

	if ( m_hIconBitmap )
	{
		::DeleteObject( m_hIconBitmap );
		m_hIconBitmap = NULL;
	}
}

void CDlgItem::UpdateIconPreview( SITEM* pItem )
{
	ClearIconPreview();

	if ( !pItem ) return;
	if ( !m_staticIcon.GetSafeHwnd() ) return;

	std::string strFile = pItem->GetInventoryFile();
	if ( strFile.size() <= 0 ) return;

	std::string strDDS = NormalizeDDSPath_DlgItem( strFile ); /*ufdev show icon item*/

	m_hIconBitmap = CreateIconBitmapFromDDS( strDDS.c_str(), pItem->sBasicOp.sICONID.wMainID, pItem->sBasicOp.sICONID.wSubID, 50 ); /*ufdev show icon item*/
	if ( m_hIconBitmap )
	{
		m_staticIcon.SetBitmap( m_hIconBitmap ); /*ufdev show icon item*/
	}
}

HBITMAP CDlgItem::CreateIconBitmapFromDDS( const char* szDDSFile, WORD wIconX, WORD wIconY, int nDstSize )
{
	if ( !szDDSFile ) return NULL;

	IDirect3DDevice9* pd3dDevice = DXUTGetD3DDevice();
	if ( !pd3dDevice ) pd3dDevice = DxResponseMan::GetInstance().GetD3DDevice(); /*ufdev show icon item*/
	if ( !pd3dDevice ) pd3dDevice = EditorItem_GetIconLoaderDevice(); /*ufdev show icon item*/
	if ( !pd3dDevice ) return NULL;

	const int ICON_SRC_SIZE = 35; // NS_SKILL::ICON_PIXEL_X/Y
	const int srcX = (int)wIconX * ICON_SRC_SIZE;
	const int srcY = (int)wIconY * ICON_SRC_SIZE;

	if ( GetFileAttributesA( szDDSFile ) == INVALID_FILE_ATTRIBUTES ) return NULL;

	D3DXIMAGE_INFO imgInfo;
	ZeroMemory( &imgInfo, sizeof(imgInfo) );
	HRESULT hr = D3DXGetImageInfoFromFileA( szDDSFile, &imgInfo );
	if ( FAILED(hr) )
	{
		return NULL;
	}

	if ( srcX + ICON_SRC_SIZE > (int)imgInfo.Width || srcY + ICON_SRC_SIZE > (int)imgInfo.Height )
	{
		return NULL;
	}

	IDirect3DSurface9* pSurf = NULL;
	hr = pd3dDevice->CreateOffscreenPlainSurface( imgInfo.Width, imgInfo.Height, D3DFMT_A8R8G8B8, D3DPOOL_SYSTEMMEM, &pSurf, NULL );
	if ( FAILED(hr) || !pSurf ) return NULL;

	hr = D3DXLoadSurfaceFromFileA( pSurf, NULL, NULL, szDDSFile, NULL, D3DX_FILTER_NONE, 0, NULL );
	if ( FAILED(hr) )
	{
		pSurf->Release();
		return NULL;
	}

	D3DLOCKED_RECT lr;
	ZeroMemory( &lr, sizeof(lr) );
	hr = pSurf->LockRect( &lr, NULL, D3DLOCK_READONLY );
	if ( FAILED(hr) )
	{
		pSurf->Release();
		return NULL;
	}

	const int dstSize = (nDstSize > 0) ? nDstSize : ICON_SRC_SIZE;

	BITMAPINFO bmi;
	ZeroMemory( &bmi, sizeof(bmi) );
	bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
	bmi.bmiHeader.biWidth = dstSize;
	bmi.bmiHeader.biHeight = -dstSize; // top-down
	bmi.bmiHeader.biPlanes = 1;
	bmi.bmiHeader.biBitCount = 32;
	bmi.bmiHeader.biCompression = BI_RGB;

	void* pBits = NULL;
	HBITMAP hDib = CreateDIBSection( NULL, &bmi, DIB_RGB_COLORS, &pBits, NULL, 0 );
	if ( !hDib || !pBits )
	{
		pSurf->UnlockRect();
		pSurf->Release();
		if ( hDib ) DeleteObject( hDib );
		return NULL;
	}

	// nearest-neighbor scale from 35x35 -> dstSize x dstSize
	DWORD* pDst = (DWORD*)pBits;
	const BYTE* pSrcBase = (const BYTE*)lr.pBits;

	for ( int y = 0; y < dstSize; ++y )
	{
		const int sy = srcY + (y * ICON_SRC_SIZE) / dstSize;
		const DWORD* pSrcRow = (const DWORD*)(pSrcBase + (sy * lr.Pitch));
		for ( int x = 0; x < dstSize; ++x )
		{
			const int sx = srcX + (x * ICON_SRC_SIZE) / dstSize;
			pDst[y * dstSize + x] = pSrcRow[sx];
		}
	}

	pSurf->UnlockRect();
	pSurf->Release();

	return hDib;
}

void CDlgItem::ReadData()
{
	m_vecData.clear();
	for ( int MID = 0; MID < GLItemMan::MAX_MID; MID++ )
	{
		for ( int SID = 0; SID < GLItemMan::MAX_SID; SID++ )
		{
			SITEM* pItem = GLItemMan::GetInstance().GetItem ( MID, SID );
			if ( !pItem )	continue;

			m_vecData.push_back( pItem->sBasicOp.sNativeID );
		}
	}
}

void CDlgItem::ShowData()
{
	m_listSELECT.ResetContent();
	m_listSELECT.SetRedraw( FALSE );

	for( int i = 0; i < (int) m_vecResult.size(); ++ i )
	{
		SNATIVEID sID = m_vecResult[i];
		SITEM* pItem = GLItemMan::GetInstance().GetItem ( sID );
		if ( !pItem )	continue;

		CString strNAME;
		strNAME.Format ( "[%03d/%03d] %s", sID.wMainID, sID.wSubID, pItem->GetName() );

		int nIndex = m_listSELECT.AddString ( strNAME );
		m_listSELECT.SetItemData ( nIndex, pItem->sBasicOp.sNativeID.dwID );
	}

	m_listSELECT.SetRedraw( TRUE );
}

void CDlgItem::SelectionReset()
{
	m_SELECTED = NATIVEID_NULL();
	SetWin_Num_int( this, IDC_EDIT_SEL_MID, m_SELECTED.wMainID );
	SetWin_Num_int( this, IDC_EDIT_SEL_SID, m_SELECTED.wSubID );
	SetWin_Text( this, IDC_EDIT_SEL_NAME, "" );
	ClearIconPreview(); /*ufdev show icon item*/
}

void CDlgItem::OnLbnSelchangeListSelect()
{
	int nSel = m_listSELECT.GetCurSel();

	if ( nSel < 0 ) return;

	DWORD dwData = (DWORD) m_listSELECT.GetItemData ( nSel );
	SNATIVEID sID;
	sID.dwID = dwData;

	SITEM* pITEM = GLItemMan::GetInstance().GetItem( sID );
	if ( pITEM )
	{
		m_SELECTED = pITEM->sBasicOp.sNativeID;
		SetWin_Num_int( this, IDC_EDIT_SEL_MID, m_SELECTED.wMainID );
		SetWin_Num_int( this, IDC_EDIT_SEL_SID, m_SELECTED.wSubID );
		SetWin_Text( this, IDC_EDIT_SEL_NAME, pITEM->GetName() );
		UpdateIconPreview( pITEM ); /*ufdev show icon item*/
	}
	else
	{
		SelectionReset();
	}
}

void CDlgItem::OnBnClickedButtonSearch()
{
	SearchData();
}

void CDlgItem::SearchData()
{
	int nSEARCH =  GetWin_Combo_Sel( this, IDC_COMBO_SEARCH );
	std::string strSEARCH = GetWin_Text( this, IDC_EDIT_SEARCH );

	m_vecResult.clear();

	if ( strSEARCH.size() <= 0 )
	{
		m_vecResult = m_vecData;
	}
	else
	{
		for( int i = 0; i < (int)m_vecData.size(); ++ i )
		{
			SNATIVEID sID = m_vecData[i];
			SITEM* pItem = GLItemMan::GetInstance().GetItem ( sID );
			if ( !pItem )	continue;

			CString strFIND;
			switch( nSEARCH )
			{
			case 0:
				{
					strFIND.Format( "%s", pItem->GetName() );
				}break;
			case 1:
				{
					strFIND.Format( "%d", pItem->sBasicOp.sNativeID.wMainID );
				}break;
			case 2:
				{
					strFIND.Format( "%d", pItem->sBasicOp.sNativeID.wSubID );
				}break;
			case 3:
				{
					strFIND.Format( "%d", pItem->sBasicOp.emItemType );
				}break;
			};

			if ( strFIND.GetLength() <= 0 )	continue;

			std::string strSEARCH1 = strSEARCH.c_str();
			std::string strSEARCH2 = strFIND.GetString();
			std::transform ( strSEARCH1.begin(), strSEARCH1.end(), strSEARCH1.begin(), tolower );
			std::transform ( strSEARCH2.begin(), strSEARCH2.end(), strSEARCH2.begin(), tolower );

			unsigned found = strSEARCH2.find(strSEARCH1.c_str());
			if (found!=std::string::npos)
			{
				m_vecResult.push_back( sID );
			}
		}
	}

	ShowData();
}