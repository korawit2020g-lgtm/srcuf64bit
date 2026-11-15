// DlgCharset.cpp : implementation file
//

#include "stdafx.h"
#include "GameEmulator.h"
#include "DlgCharset.h"


#include "EtcFunction.h"
#include "GLCharDefine.h"
#include "s_NetGlobal.h"
#include "GLogic.h"
#include ".\dlgcharset.h"


// CDlgCharset dialog

IMPLEMENT_DYNAMIC(CDlgCharset, CDialog)

CDlgCharset::CDlgCharset(CWnd* pParent /*=NULL*/)
	: CDialog(CDlgCharset::IDD, pParent)
	, sCharacter()
{

}

CDlgCharset::~CDlgCharset()
{
}

void CDlgCharset::DoDataExchange(CDataExchange* pDX)
{
	CDialog::DoDataExchange(pDX);
}


BEGIN_MESSAGE_MAP(CDlgCharset, CDialog)
	ON_BN_CLICKED(IDOK, OnBnClickedOk)
	ON_CBN_SELCHANGE(IDC_COMBO_SCHOOL, OnCbnSelchangeComboSearchtype)
END_MESSAGE_MAP()


// CDlgCharset message handlers
BOOL CDlgCharset::OnInitDialog()
{
	CDialog::OnInitDialog();

	SetWin_Text( this, IDC_EDIT_CHARNAME, sCharacter.strCharName.c_str() );

	CheckRadioButton( IDC_RD_NORMAL, IDC_RD_ADMIN, IDC_RD_NORMAL );

	SetWin_Combo_Init( this, IDC_COMBO_CHARSET, EMULATOR_GLOBAL::strSGClassCharset, SGCHARSET_INDEX_SIZE );
	SetWin_Combo_Init( this, IDC_COMBO_SCHOOL, EMULATOR_GLOBAL::strSchool, SCHOOL_INDEX_SIZE );

	GetCharSet();

	return TRUE;
}

void CDlgCharset::OnBnClickedOk()
{
	GetSettings();

	CDialog::OnOK();
}

void CDlgCharset::GetSettings()
{
	sCharacter = SCHARSET();
	sCharacter.nUserLevel = USER_COMMON;
	sCharacter.bMaxLevel = GetWin_Check( this, IDC_CHK_MAXLEVEL );
	sCharacter.bMaxStats = GetWin_Check( this, IDC_CHK_MAXSTATS );
	sCharacter.bMaxSkillP = GetWin_Check( this, IDC_CHK_MAXSKILLP );
	sCharacter.bAllSkills = GetWin_Check( this, IDC_CHK_ALLSKILLS );
	sCharacter.b1BGold = GetWin_Check( this, IDC_CHK_1BGOLD );
	sCharacter.b100KContrib = GetWin_Check( this, IDC_CHK_100K_CONTRIB );
	sCharacter.b100KActivity = GetWin_Check( this, IDC_CHK_100K_ACTIVITY );

	if ( IsDlgButtonChecked( IDC_RD_GM ))
	{
		sCharacter.nUserLevel =  USER_GM3;
	}
	else if ( IsDlgButtonChecked( IDC_RD_ADMIN ))
	{
		sCharacter.nUserLevel = USER_MASTER;
	}

	std::string strCharacterName = GetWin_Text( this, IDC_EDIT_CHARNAME );
	if ( strCharacterName.size() )
	{
		sCharacter.strCharName = strCharacterName.c_str();
	}

	std::string strCharSetFile = GetWin_Text( this, IDC_COMBO_CHARSET );
	if ( strCharSetFile.size() )
	{
		sCharacter.strCharSet = strCharSetFile.c_str();
	}
}

void CDlgCharset::GetCharSet()
{
	SCHOOL_INDEX emType = static_cast< SCHOOL_INDEX > ( GetWin_Combo_Sel( this, IDC_COMBO_SCHOOL ));


	switch ( emType ) 
	{
	case SCHOOL_INDEX_SG:
		{
			SetWin_Combo_Init( this, IDC_COMBO_CHARSET, EMULATOR_GLOBAL::strSGClassCharset, SGCHARSET_INDEX_SIZE );
		}break;
	case SCHOOL_INDEX_MP:
		{
			SetWin_Combo_Init( this, IDC_COMBO_CHARSET, EMULATOR_GLOBAL::strMPClassCharset, MPCHARSET_INDEX_SIZE );
		}break;
	case SCHOOL_INDEX_PH:
		{
			SetWin_Combo_Init( this, IDC_COMBO_CHARSET, EMULATOR_GLOBAL::strPHClassCharset, PHCHARSET_INDEX_SIZE );
		}break;
	};
}

void CDlgCharset::OnCbnSelchangeComboSearchtype()
{
	GetCharSet();
}
