// DlgUserLogLogin.cpp : implementation file
//

#include "stdafx.h"
#include "GMTool.h"
#include "DlgUserLogPCID.h"

#include "EtcFunction.h"
#include "HLibTimeFunctions.h"
#include "HLibDataConvert.h"
#include "Logic/GMToolOdbcBase.h"
#include "Logic/GMToolData.h"
#include "Logic/GMToolGlobal.h"
#include "PageUser.h"

// CDlgUserLogPCID dialog

IMPLEMENT_DYNAMIC(CDlgUserLogPCID, CDialog)

CDlgUserLogPCID::CDlgUserLogPCID(CWnd* pParent /*=NULL*/)
: CDialog(CDlgUserLogPCID::IDD, pParent)
, m_pParentWnd(NULL)
, m_nDialogID(-1)
, m_dwID(0)
, m_strNAME("")
{
}

CDlgUserLogPCID::CDlgUserLogPCID(int nDialogID, DWORD dwID, std::string strNAME, CWnd* pParent /*= NULL*/)
: CDialog(CDlgUserLogPCID::IDD, pParent)
, m_pParentWnd(pParent)
, m_nDialogID(nDialogID)
, m_dwID(dwID)
, m_strNAME(strNAME)
{
}

CDlgUserLogPCID::~CDlgUserLogPCID()
{
}

void CDlgUserLogPCID::DoDataExchange(CDataExchange* pDX)
{
	CDialog::DoDataExchange(pDX);
	DDX_Control(pDX, IDC_LIST_LOGPCID, m_List );
}


BEGIN_MESSAGE_MAP(CDlgUserLogPCID, CDialog)
	ON_BN_CLICKED(IDC_USERLOGPCID_BUTTON_READ_ALL, OnBnClickedUserlogPCIDButtonReadAll)
	ON_BN_CLICKED(IDC_USERLOGPCID_BUTTON_READ_PCID, OnBnClickedUserlogPCIDButtonReadPCID)
	ON_BN_CLICKED(IDC_USERLOGPCID_BUTTON_CLEAR, OnBnClickedUserlogPCIDButtonClear)
	ON_BN_CLICKED(IDCANCEL, OnBnClickedCancel)
	ON_BN_CLICKED(IDC_USERLOGPCID_BUTTON_BAN, &CDlgUserLogPCID::OnBnClickedUserlogpcidButtonBan)
	ON_BN_CLICKED(IDC_USERLOGPCID_BUTTON_READ_PCID2, &CDlgUserLogPCID::OnBnClickedUserlogpcidButtonReadPcid2)
	ON_BN_CLICKED(IDC_USERLOGPCID_BUTTON_UNBAN, &CDlgUserLogPCID::OnBnClickedUserlogpcidButtonUnban)
END_MESSAGE_MAP()


// CDlgUserLogPCID message handlers
BOOL CDlgUserLogPCID::OnInitDialog()
{
	CDialog::OnInitDialog();

	CString strWindowText;
	strWindowText.Format( "LogPCID User:(%d) %s", m_dwID, m_strNAME.c_str() );
	SetWindowText( strWindowText.GetString() );

	SetWin_Num_int( this, IDC_USERLOGPCID_EDIT_NUM, m_dwID );
	SetWin_Text( this, IDC_USERLOGPCID_EDIT_NAME, m_strNAME.c_str() );

	RECT rectCtrl;
	m_List.SetExtendedStyle ( m_List.GetExtendedStyle() | LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES );
	m_List.GetClientRect ( &rectCtrl );
	m_List.InsertColumn( 0, "PCID", LVCFMT_LEFT, ( 49* ( rectCtrl.right - rectCtrl.left ) ) / 100 );
	m_List.InsertColumn( 1, "Date", LVCFMT_LEFT, ( 49* ( rectCtrl.right - rectCtrl.left ) ) / 100 );

	return TRUE;  
}

void CDlgUserLogPCID::PostNcDestroy()
{
	CDialog::PostNcDestroy();

	if ( m_pParentWnd ){
		((CPageUser*)m_pParentWnd)->DialogDeleteID(m_nDialogID);
	}

	delete this;
}

void CDlgUserLogPCID::OnOK()
{
	if(UpdateData(true)){
		DestroyWindow();
	}
}

void CDlgUserLogPCID::OnCancel()
{
	DestroyWindow();
}

void CDlgUserLogPCID::OnBnClickedUserlogPCIDButtonReadAll()
{
	SGMTOOL_DATA_USER_PCID_VEC vecLog;
	CGMToolOdbcBase::GetInstance()->UserPCIDLOGRead( m_dwID, vecLog );

	if ( vecLog.size() <= 0 ){
		CDebugSet::MsgBox( GetSafeHwnd(), "No Results!" );
		return;
	}

	m_List.DeleteAllItems();

	m_List.SetRedraw( FALSE );

	for( size_t i=0; i<vecLog.size(); ++i){
		SGMTOOL_DATA_USER_PCID sLog = vecLog[i];
		m_List.InsertItem( i, sLog.szLogPCID );
		m_List.SetItemText( i, 1, _HLIB::cstring_timet12( sLog.tLogDate ).GetString() );
	}

	m_List.SetRedraw( TRUE );
}

void CDlgUserLogPCID::OnBnClickedUserlogPCIDButtonReadPCID()
{
	SGMTOOL_DATA_USER_PCID_MAP mapLog;
	CGMToolOdbcBase::GetInstance()->UserPCIDLOGRead( m_dwID, mapLog );

	if ( mapLog.size() <= 0 ){
		CDebugSet::MsgBox( GetSafeHwnd(), "No Results!" );
		return;
	}

	m_List.DeleteAllItems();

	m_List.SetRedraw( FALSE );

	SGMTOOL_DATA_USER_PCID_MAP_ITER iter = mapLog.begin();
	for( int i=0; iter != mapLog.end(); ++ iter, ++ i ){
		const SGMTOOL_DATA_USER_PCID sLog = (*iter).second;
		m_List.InsertItem( i, sLog.szLogPCID );
		m_List.SetItemText( i, 1, _HLIB::cstring_timet12( sLog.tLogDate ).GetString() );
	}

	m_List.SetRedraw( TRUE );
}

void CDlgUserLogPCID::OnBnClickedUserlogPCIDButtonClear()
{
	if ( CDebugSet::MsgBoxYesNo( GetSafeHwnd(), "Delete all login log for user:(%d)%s ?", m_dwID, m_strNAME.c_str()) == IDYES ){
		CGMToolOdbcBase::GetInstance()->UserPCIDLOGErase( m_dwID );
		m_List.DeleteAllItems();
	}
}

void CDlgUserLogPCID::OnBnClickedCancel()
{
	OnCancel();
}

void CDlgUserLogPCID::OnBnClickedUserlogpcidButtonBan()
{
	int nSelect = m_List.GetNextItem(-1, LVNI_ALL | LVNI_SELECTED);
	if( nSelect == -1 ) {
		CDebugSet::MsgBoxAfx( "Nothing Selected!" );
		return;
	}

	std::string strPCID = m_List.GetItemText( nSelect, 0 );

	int nReturn = CGMToolOdbcBase::GetInstance()->UserPCIDBlockSet( strPCID.c_str() );
	if ( nReturn == DB_OK ){
		CDebugSet::MsgBoxAfx( "Block User PCID: %s Done!", strPCID.c_str() );
	}else{
		CDebugSet::MsgBoxAfx( "Block User PCID Failed! Check Logs!" );
	}

}

void CDlgUserLogPCID::OnBnClickedUserlogpcidButtonReadPcid2()
{
	int nSelect = m_List.GetNextItem(-1, LVNI_ALL | LVNI_SELECTED);
	if( nSelect == -1 ) {
		CDebugSet::MsgBoxAfx( "Nothing Selected!" );
		return;
	}

	std::string strPCID = m_List.GetItemText( nSelect, 0 );

	if(OpenClipboard())
	{
		//set text to clipboard
		HGLOBAL clipbuffer;
		char * buffer;
		EmptyClipboard();
		clipbuffer = GlobalAlloc(GMEM_DDESHARE, strlen( strPCID.c_str() )+1);
		buffer = (char*)GlobalLock(clipbuffer);
		strcpy(buffer, strPCID.c_str());
		GlobalUnlock(clipbuffer);
		SetClipboardData(CF_TEXT,clipbuffer);
		CloseClipboard();

		CDebugSet::MsgBoxAfx( "Copy User PCID: %s Done!", strPCID.c_str() );
	}
}

void CDlgUserLogPCID::OnBnClickedUserlogpcidButtonUnban()
{
	int nSelect = m_List.GetNextItem(-1, LVNI_ALL | LVNI_SELECTED);
	if( nSelect == -1 ) {
		CDebugSet::MsgBoxAfx( "Nothing Selected!" );
		return;
	}

	std::string strPCID = m_List.GetItemText( nSelect, 0 );

	int nReturn = CGMToolOdbcBase::GetInstance()->UserPCIDUnBlockSet( strPCID.c_str() );
	if ( nReturn == DB_OK ){
		CDebugSet::MsgBoxAfx( "Un-Block User PCID: %s Done!", strPCID.c_str() );
	}else{
		CDebugSet::MsgBoxAfx( "Un-Block User PCID Failed! Check Logs!" );
	}
}
