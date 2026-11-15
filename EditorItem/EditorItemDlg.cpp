
// EditorItemDlg.cpp : implementation file
//

#include "stdafx.h"
#include "EditorItem.h"
#include "EditorItemDlg.h"
#include "EditorItemIconLoader.h"

#include "DxResponseMan.h"
#include "RANPARAM.h"
#include "GLItemMan.h"
#include "DxServerInstance.h"
#include "GLOGIC.h"
#include "GLStringTable.h"

#include "SheetWithTab.h"
#include "EtcFunction.h"
#include "GLOGIC.h"
#include "DxCommon9/DXUT.h"
#include "d3dx9tex.h"
#include "DxResponseMan.h"
#include "Common/SubPath.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif


// CEditorItemDlg dialog




CEditorItemDlg::CEditorItemDlg(CWnd* pParent /*=NULL*/)
	: CDialog(CEditorItemDlg::IDD, pParent)
{
	m_hIcon = AfxGetApp()->LoadIcon(IDR_MAINFRAME);
	m_hIconBitmap = NULL; /*ufdev show icon item*/
}

void CEditorItemDlg::DoDataExchange(CDataExchange* pDX)
{
	CDialog::DoDataExchange(pDX);
	DDX_Control(pDX, IDC_STATIC_ITEM_ICON, m_staticIcon ); /*ufdev show icon item*/
}

BEGIN_MESSAGE_MAP(CEditorItemDlg, CDialog)
	ON_WM_PAINT()
	ON_WM_QUERYDRAGICON()
	ON_WM_CLOSE()
	//}}AFX_MSG_MAP
	ON_BN_CLICKED(ID_LOAD_ITEM, OnBnClickedLoadItem)
	ON_BN_CLICKED(ID_SAVE_ITEM, OnBnClickedSaveItem)
	ON_BN_CLICKED(ID_LOAD_CSV, OnBnClickedLoadCsv)
	ON_BN_CLICKED(ID_SAVE_CSV, OnBnClickedSaveCsv)
	ON_BN_CLICKED(ID_SEARCH, OnBnClickedSearch)
	ON_BN_CLICKED(ID_LOAD_CSV_ROPT, OnBnClickedLoadCsvRopt)
	ON_BN_CLICKED(ID_SAVE_CSV_ROPT, OnBnClickedSaveCsvRopt)
END_MESSAGE_MAP()


// CEditorItemDlg message handlers

BOOL CEditorItemDlg::OnInitDialog()
{
	CDialog::OnInitDialog();

	// Set the icon for this dialog.  The framework does this automatically
	//  when the application's main window is not a dialog
	SetIcon(m_hIcon, TRUE);			// Set big icon
	SetIcon(m_hIcon, FALSE);		// Set small icon

	// TODO: Add extra initialization here
	CString strAppPath;

	TCHAR szPath[MAX_PATH] = {0};
	GetModuleFileName(::AfxGetInstanceHandle(), szPath, MAX_PATH);
	strAppPath = szPath;

	if ( !strAppPath.IsEmpty() )
	{
		DWORD dwFind = strAppPath.ReverseFind ( '\\' );
		if ( dwFind != -1 )
		{
			m_strAppPath = strAppPath.Left ( dwFind );

			if ( !m_strAppPath.IsEmpty() )
				if ( m_strAppPath.GetAt(0) == '"' )
					m_strAppPath = m_strAppPath.Right ( m_strAppPath.GetLength() - 1 );

			strcpy ( m_szAppPath, m_strAppPath.GetString() );
		}
	}

	RANPARAM::LOAD( m_szAppPath );
	DxResponseMan::GetInstance().OneTimeSceneInit ( m_szAppPath, this, RANPARAM::strFontType, RANPARAM::dwLangSet, RANPARAM::strGDIFont );
	GLItemMan::GetInstance().OneTimeSceneInit();

	GMTOOL::Create ( m_szAppPath );

	CRect SheetRect;
	CWnd *pWnd;
	pWnd = GetDlgItem ( IDC_STATIC_TOOL );
	pWnd->GetWindowRect ( SheetRect );
	ScreenToClient ( &SheetRect );
	LOGFONT logfont = {0};

	CFont* pFont = GetFont();
	if ( pFont ) pFont->GetLogFont( &logfont );

	m_pSheetTab = new CsheetWithTab ( SheetRect, logfont, this );
	m_pSheetTab->Create( this, WS_CHILD|WS_VISIBLE|WS_TABSTOP, 0 );
	m_pSheetTab->ModifyStyleEx (0, WS_EX_CONTROLPARENT);
	m_pSheetTab->SetActivePage ( PAGE_TREE );

	m_vec.clear();

	ClearIconPreview(); /*ufdev show icon item*/

	return TRUE;  // return TRUE  unless you set the focus to a control
}

static bool IsAbsPath_EditorItemDlg( const std::string& s )
{
	if ( s.size() >= 2 && s[1] == ':' ) return true;
	if ( s.size() >= 2 && s[0] == '\\' && s[1] == '\\' ) return true;
	// "\Textures\..." is relative to APP folder in this project
	if ( s.size() >= 1 && (s[0] == '\\' || s[0] == '/') ) return false;
	return false;
}

static std::string NormalizeDDSPath_EditorItemDlg( const std::string& inPath )
{
	if ( inPath.size() <= 0 ) return "";

	// already absolute (C:\... or \\server\...)
	if ( inPath.size() >= 2 && inPath[1] == ':' ) return inPath;
	if ( inPath.size() >= 2 && inPath[0] == '\\' && inPath[1] == '\\' ) return inPath;

	std::string rel = inPath;
	if ( rel.size() && (rel[0] == '\\' || rel[0] == '/') )
		rel = rel.substr(1);

	// if just a filename, assume under Textures\Gui\
	if ( rel.find('\\') == std::string::npos && rel.find('/') == std::string::npos )
		rel = std::string("Textures\\Gui\\") + rel;

	std::string base = SUBPATH::APP_ROOT;
	if ( base.size() && base[base.size()-1] != '\\' && base[base.size()-1] != '/' )
		base += "\\";

	return base + rel;
}

void CEditorItemDlg::ClearIconPreview()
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

void CEditorItemDlg::UpdateIconPreview( SITEM* pItem )
{
	ClearIconPreview();

	if ( !pItem ) return;
	if ( !m_staticIcon.GetSafeHwnd() ) return;

	std::string strFile = pItem->GetInventoryFile();
	if ( strFile.size() <= 0 ) return;

	std::string strDDS = NormalizeDDSPath_EditorItemDlg( strFile ); /*ufdev show icon item*/

	m_hIconBitmap = CreateIconBitmapFromDDS( strDDS.c_str(), pItem->sBasicOp.sICONID.wMainID, pItem->sBasicOp.sICONID.wSubID, 32 ); /*ufdev show icon item*/
	if ( m_hIconBitmap )
	{
		m_staticIcon.SetBitmap( m_hIconBitmap ); /*ufdev show icon item*/
	}
}

HBITMAP CEditorItemDlg::CreateIconBitmapFromDDS( const char* szDDSFile, WORD wIconX, WORD wIconY, int nDstSize )
{
	if ( !szDDSFile ) return NULL;

	IDirect3DDevice9* pd3dDevice = DXUTGetD3DDevice();
	if ( !pd3dDevice ) pd3dDevice = DxResponseMan::GetInstance().GetD3DDevice(); /*ufdev show icon item*/
	if ( !pd3dDevice ) pd3dDevice = EditorItem_GetIconLoaderDevice(); /*ufdev show icon item*/
	if ( !pd3dDevice ) return NULL;

	const int ICON_SRC_SIZE = 35;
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
	bmi.bmiHeader.biHeight = -dstSize;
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

void CEditorItemDlg::ShowSelectedItemIcon( SITEM* pItem )
{
	UpdateIconPreview( pItem ); /*ufdev show icon item*/
}

// If you add a minimize button to your dialog, you will need the code below
//  to draw the icon.  For MFC applications using the document/view model,
//  this is automatically done for you by the framework.

void CEditorItemDlg::OnPaint()
{
	if (IsIconic())
	{
		CPaintDC dc(this); // device context for painting

		SendMessage(WM_ICONERASEBKGND, reinterpret_cast<WPARAM>(dc.GetSafeHdc()), 0);

		// Center icon in client rectangle
		int cxIcon = GetSystemMetrics(SM_CXICON);
		int cyIcon = GetSystemMetrics(SM_CYICON);
		CRect rect;
		GetClientRect(&rect);
		int x = (rect.Width() - cxIcon + 1) / 2;
		int y = (rect.Height() - cyIcon + 1) / 2;

		// Draw the icon
		dc.DrawIcon(x, y, m_hIcon);
	}
	else
	{
		CDialog::OnPaint();
	}
}

// The system calls this function to obtain the cursor to display while the user drags
//  the minimized window.
HCURSOR CEditorItemDlg::OnQueryDragIcon()
{
	return static_cast<HCURSOR>(m_hIcon);
}

void CEditorItemDlg::PostNcDestroy()
{
	SAFE_DELETE ( m_pSheetTab );
	GLItemMan::GetInstance().FinalCleanup ();
	DxResponseMan::GetInstance().FinalCleanup ();
	EditorItem_ShutdownIconLoaderDevice(); /*ufdev show icon item*/
	GMTOOL::CleanUp ();
	CDialog::PostNcDestroy();
}

bool CEditorItemDlg::DataLoad()
{
	CString szFilter = "Item Setting File (*.isf)|*.isf|";
	CFileDialog dlg(TRUE,".isf",NULL,OFN_HIDEREADONLY|OFN_OVERWRITEPROMPT, szFilter, this);

	dlg.m_ofn.lpstrInitialDir = GLOGIC::GetPath ();
	if ( dlg.DoModal() == IDOK )
	{
		HRESULT hr = GLItemMan::GetInstance().LoadFile ( dlg.GetFileName().GetString(), TRUE, TRUE );
		if ( FAILED ( hr ) )
		{
			MessageBox ( "Failure to load Item Setting File." );
		}

		GLStringTable::GetInstance().CLEAR( GLStringTable::ITEM );
		if( !GLStringTable::GetInstance().LOADFILE( GLItemMan::GetInstance()._STRINGTABLE, GLStringTable::ITEM ) )
		{
			MessageBox ( "Failure to load Item String Table." );
		}

		m_vec.clear();

		if ( m_pSheetTab )
			m_pSheetTab->ActivePageTree( TRUE );
	}
	return true;
}

bool CEditorItemDlg::DataSave()
{
	CString szFilter = "Item Setting File (*.isf)|*.isf|";
	CFileDialog dlg(FALSE,".isf",NULL,OFN_HIDEREADONLY|OFN_OVERWRITEPROMPT, szFilter, this);

	dlg.m_ofn.lpstrInitialDir = GLOGIC::GetPath ();
	if ( dlg.DoModal() == IDOK )
	{
		HRESULT hr;
		hr = GLItemMan::GetInstance().SaveFile ( dlg.GetFileName().GetString() );
		if ( FAILED ( hr ) )
		{
			MessageBox ( "Failure to Save File" );
			return false;
		}

		if ( !GLStringTable::GetInstance().SAVEFILE( GLStringTable::ITEM ) )
		{
			MessageBox ( "Failure to Save File" );
			return false;
		}

		return true;
	}

	return false;
}

void CEditorItemDlg::OnClose()
{
	if ( GLItemMan::GetInstance().IsModify() )
	{
		int nret = MessageBox ( "Press the 'YES' Button to Save.", "Caution", MB_YESNOCANCEL );
		switch ( nret )
		{
		case IDYES:
			if ( !DataSave () )	return;
			break;

		case IDNO:
			break;

		case IDCANCEL:
			return;
		};
	}

	CDialog::OnClose();
}

void CEditorItemDlg::OnBnClickedLoadItem()
{
	DataLoad();
}

void CEditorItemDlg::OnBnClickedSaveItem()
{
	DataSave();
}

void CEditorItemDlg::OnBnClickedLoadCsv()
{
	if( GLItemMan::GetInstance().LoadCsvFile( this ) == S_OK )
	{
		m_vec.clear();

		if ( m_pSheetTab )
			m_pSheetTab->ActivePageTree( TRUE );

		GLStringTable::GetInstance().CLEAR( GLStringTable::ITEM );
		GLStringTable::GetInstance().LOADFILE( GLItemMan::GetInstance()._STRINGTABLE, GLStringTable::ITEM );
		MessageBox( _T("CSV Load Success"), _T("Success"), MB_OK );
	}
}

void CEditorItemDlg::OnBnClickedSaveCsv()
{
	if( GLItemMan::GetInstance().SaveCsvFile( this ) == S_OK )
		MessageBox( _T("CSV Save Success"), _T("Success"), MB_OK );
}

void CEditorItemDlg::OnBnClickedSearch()
{
	if ( m_pSheetTab )
	{
		m_SearchDlg.SetContainer( &m_vec );
		if ( m_SearchDlg.DoModal() == IDOK )
		{
			if ( m_pSheetTab )
			{
				if ( m_pSheetTab->GetActivePage () != &m_pSheetTab->m_PageTree )
				{
					m_pSheetTab->m_PageEdit1.ItemClear();
					m_pSheetTab->m_PageEdit2.ItemClear ();
					m_pSheetTab->ActivePageTree( TRUE );
				}

				m_pSheetTab->m_PageTree.SelectTree( m_SearchDlg.m_sID.wMainID, m_SearchDlg.m_sID.wSubID );
			}
		}
	}
}

void CEditorItemDlg::OnBnClickedLoadCsvRopt()
{
	if( GLItemMan::GetInstance().LoadRandomOptCsvFile( this ) == S_OK )
	{
		MessageBox( _T("CSV RandomOpt Load Success"), _T("Success"), MB_OK );
	}
}

void CEditorItemDlg::OnBnClickedSaveCsvRopt()
{
	if( GLItemMan::GetInstance().SaveRandomOptCsvFile( this ) == S_OK )
		MessageBox( _T("CSV RandomOpt Save Success"), _T("Success"), MB_OK );
}
