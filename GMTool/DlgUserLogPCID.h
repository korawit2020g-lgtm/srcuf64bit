#pragma once


// CDlgUserLogPCID dialog

class CDlgUserLogPCID : public CDialog
{
	DECLARE_DYNAMIC(CDlgUserLogPCID)

public:
	CDlgUserLogPCID(CWnd* pParent = NULL);   // standard constructor
	CDlgUserLogPCID(int nDialogID, DWORD dwID, std::string strNAME, CWnd* pParent = NULL);
	virtual ~CDlgUserLogPCID();

	BOOL Create(CWnd * pWnd){ 
		return CDialog::Create( CDlgUserLogPCID::IDD, pWnd );
	}

	// Dialog Data
	enum { IDD = IDD_DLG_USER_LOGPCID };

protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support
	virtual void PostNcDestroy();
	virtual void OnOK();
	virtual void OnCancel();

	DECLARE_MESSAGE_MAP()

public:
	CWnd*		m_pParentWnd;

private:
	int			m_nDialogID;
	DWORD		m_dwID;
	std::string m_strNAME;

public:
	CListCtrl	m_List;

public:
	virtual BOOL OnInitDialog();
	afx_msg void OnBnClickedUserlogPCIDButtonReadAll();
	afx_msg void OnBnClickedUserlogPCIDButtonReadPCID();
	afx_msg void OnBnClickedUserlogPCIDButtonClear();
	afx_msg void OnBnClickedCancel();
	afx_msg void OnBnClickedUserlogpcidButtonBan();
	afx_msg void OnBnClickedUserlogpcidButtonReadPcid2();
	afx_msg void OnBnClickedUserlogpcidButtonUnban();
};
