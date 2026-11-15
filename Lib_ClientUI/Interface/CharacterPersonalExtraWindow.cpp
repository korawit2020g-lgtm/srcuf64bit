#include "StdAfx.h"
#include "./CharacterPersonalExtraWindow.h"
#include "GLCharDefine.h"
#include "./BasicTextBox.h"
#include "./BasicProgressBar.h"
#include "./BasicButton.h"
#include "../Lib_Engine/DxCommon/d3dfont.h"
#include "BasicLineBox.h"
#include "../Interface/BasicTextButton.h"
#include "../Interface/UITextControl.h"
#include "../Interface/GameTextControl.h"
#include "../Lib_Client/G-Logic/GLGaeaClient.h"

#include "./BasicComboBoxRollOver.h"

#include "RANPARAM.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

CCharacterPersonalExtraWindow::CCharacterPersonalExtraWindow () :
	m_pPKScore(NULL),
	m_pPKDeath(NULL),
	m_pContributionPoint(NULL),
	m_pExtraActivityPoint(NULL),
	m_pAcademy( NULL ),
	m_pDepartment( NULL ),
	m_pGcash(NULL)/* RSiLENT, Gcash 8/23/2022 2AM */
{
	for ( int i = 0; i < GLCI_NUM_6CLASS; i++ )
	{
		m_pClassImage[i] = NULL;
	}
}

CCharacterPersonalExtraWindow::~CCharacterPersonalExtraWindow ()
{
}


CBasicTextBox* CCharacterPersonalExtraWindow::CreateStaticControl ( char* szControlKeyword, CD3DFontPar* pFont, int nAlign, const UIGUID& cID )
{
	CBasicTextBox* pStaticText = new CBasicTextBox;
	pStaticText->CreateSub ( this, szControlKeyword, UI_FLAG_DEFAULT, cID );
	pStaticText->SetFont ( pFont );
	pStaticText->SetTextAlign ( nAlign );	
	RegisterControl ( pStaticText );

	return pStaticText;
}

void CCharacterPersonalExtraWindow::CreateSubControl ()
{
	CD3DFontPar* pFont8Shadow = DxFontMan::GetInstance().LoadDxFont ( _DEFAULT_FONT, 8, D3DFONT_SHADOW | D3DFONT_ASCII );
	CD3DFontPar* pFont = DxFontMan::GetInstance().LoadDxFont ( _DEFAULT_FONT, 9, _DEFAULT_FONT_SHADOW_EX_FLAG );
	CD3DFontPar* pFont10		= DxFontMan::GetInstance().LoadDxFont( _DEFAULT_FONT, 10, D3DFONT_SHADOW );
	CD3DFontPar* pFont11		= DxFontMan::GetInstance().LoadDxFont(_DEFAULT_FONT, 11, _DEFAULT_FONT_SHADOW_EX_FLAG);
	CD3DFontPar* pFont12		= DxFontMan::GetInstance().LoadDxFont(_DEFAULT_FONT, 12, _DEFAULT_FONT_SHADOW_EX_FLAG);
	CD3DFontPar* pFont13		= DxFontMan::GetInstance().LoadDxFont(_DEFAULT_FONT, 13, _DEFAULT_FONT_SHADOW_EX_FLAG);
	
	CreateUILineBoxWhiteBody( "CHARACTER_EXTRA_PERSONAL_INFO_LINEBOX_WHITE_MAINBODY" );
	//Basic Informations
	CreateUILineBoxOuterFat( "CHARACTER_EXTRA_PERSONAL_INFO_LINEBOX_BASIC_INFORMATIONS" );
	CreateUILineBoxOuterFat( "CHARACTER_EXTRA_PERSONAL_INFO_LINEBOX_BASIC_INFORMATIONS" );
	CreateUILineBoxOuterFat( "CHARACTER_EXTRA_PERSONAL_INFO_LINEBOX_BASIC_INFORMATIONS" );

	CreateUILineBoxOuterFat( "CHARACTER_EXTRA_PERSONAL_INFO_LINEBOX_MULTIKILLS_INFORMATIONS" );
	CreateUILineBoxOuterFat( "CHARACTER_EXTRA_PERSONAL_INFO_LINEBOX_MULTIKILLS_INFORMATIONS" );
	CreateUILineBoxOuterFat( "CHARACTER_EXTRA_PERSONAL_INFO_LINEBOX_MULTIKILLS_INFORMATIONS" );

	CreateUILineBoxOuterFat( "CHARACTER_EXTRA_PERSONAL_INFO_LINEBOX_TEMPORARY_INFORMATIONS" );
	CreateUILineBoxOuterFat( "CHARACTER_EXTRA_PERSONAL_INFO_LINEBOX_TEMPORARY_INFORMATIONS" );
	CreateUILineBoxOuterFat( "CHARACTER_EXTRA_PERSONAL_INFO_LINEBOX_TEMPORARY_INFORMATIONS" );

	CreateUILineBoxOuterFat( "CHARACTER_EXTRA_PERSONAL_INFO_LINEBOX_PVPRECORD_INFORMATIONS" );
	CreateUILineBoxOuterFat( "CHARACTER_EXTRA_PERSONAL_INFO_LINEBOX_PVPRECORD_INFORMATIONS" );
	CreateUILineBoxOuterFat( "CHARACTER_EXTRA_PERSONAL_INFO_LINEBOX_PVPRECORD_INFORMATIONS" );


	CreateUILineBoxOuterFat( "CHARACTER_EXTRA_PERSONAL_INFO_LINEBOX_MINIBOSSGOLDLOOT_INFORMATIONS" );
	CreateUILineBoxOuterFat( "CHARACTER_EXTRA_PERSONAL_INFO_LINEBOX_MINIBOSSGOLDLOOT_INFORMATIONS" );
	CreateUILineBoxOuterFat( "CHARACTER_EXTRA_PERSONAL_INFO_LINEBOX_MINIBOSSGOLDLOOT_INFORMATIONS" );

	CreateUILineBoxQuestList( "CHARACTER_EXTRA_PERSONAL_INFO_LINEBOX_BASIC_INFORMATIONS_BODY" );
	CreateUILineBoxQuestList( "CHARACTER_EXTRA_PERSONAL_INFO_LINEBOX_MULTIKILLS_INFORMATIONS_BODY" );
	CreateUILineBoxQuestList( "CHARACTER_EXTRA_PERSONAL_INFO_LINEBOX_TEMPORARY_INFORMATIONS_BODY" );
	CreateUILineBoxQuestList( "CHARACTER_EXTRA_PERSONAL_INFO_LINEBOX_PVPRECORD_INFORMATIONS_BODY" );
	CreateUILineBoxQuestList( "CHARACTER_EXTRA_PERSONAL_INFO_LINEBOX_MINIBOSSGOLDLOOT_INFORMATIONS_BODY" );

	CreateUILineBoxWhiteNoBody( "CHARACTER_EXTRA_PERSONAL_INFO_LINEBOX_WHITE_BODY" );


	const int nAlignLeft = TEXT_ALIGN_LEFT;
	const int nAlignCenter = TEXT_ALIGN_CENTER_X;	
	const DWORD& dwWhite = NS_UITEXTCOLOR::WHITE;
	const DWORD& dwBrightGreen = NS_UITEXTCOLOR::BRIGHTGREEN;
	const DWORD& dwGoldenRod = NS_UITEXTCOLOR::GOLD;
	const DWORD& dwSubTitle = NS_UITEXTCOLOR::PALEGOLDENROD;
	const DWORD& dwForestGreen = NS_UITEXTCOLOR::FORESTGREEN;

	CBasicTextBox* pTextBox = NULL;
	{
		// PVP RECORD
		pTextBox = CreateStaticControl ( "CHARACTER_EXTRA_PERSONAL_PVPRECORD_INFORMATION_STATIC", pFont10, nAlignLeft );
		pTextBox->AddText ( ID2GAMEWORD("RSILENT", 27 ), dwGoldenRod );
		// TW
		pTextBox = CreateStaticControl ( "CHARACTER_EXTRA_PERSONAL_TW_STATIC", pFont, nAlignLeft );
		pTextBox->AddText ( ID2GAMEWORD("RSILENT", 0), dwWhite );
		pTextBox = CreateStaticControl ( "CHARACTER_EXTRA_PERSONAL_SW_STATIC", pFont, nAlignLeft );
		pTextBox->AddText ( ID2GAMEWORD("RSILENT", 1), dwWhite );
		pTextBox = CreateStaticControl ( "CHARACTER_EXTRA_PERSONAL_CDM_STATIC", pFont, nAlignLeft );
		pTextBox->AddText ( ID2GAMEWORD("RSILENT", 2), dwWhite );
		pTextBox = CreateStaticControl ( "CHARACTER_EXTRA_PERSONAL_CW_STATIC", pFont, nAlignLeft );
		pTextBox->AddText ( ID2GAMEWORD("RSILENT", 3), dwWhite );
		pTextBox = CreateStaticControl ( "CHARACTER_EXTRA_PERSONAL_CTF_STATIC", pFont, nAlignLeft );
		pTextBox->AddText ( ID2GAMEWORD("RSILENT", 4), dwWhite );
		// Basic Informations
		pTextBox = CreateStaticControl ( "CHARACTER_EXTRA_PERSONAL_BASIC_INFORMATION_STATIC", pFont10, nAlignLeft );
		pTextBox->AddText ( ID2GAMEWORD("RSILENT", 5), dwGoldenRod );
		/* PK Score */
		pTextBox = CreateStaticControl ( "CHARACTER_EXTRA_PERSONAL_INFO_PK_SCORE_STATIC", pFont, nAlignLeft );
		pTextBox->AddText ( ID2GAMEWORD("RSILENT", 6), dwWhite );
		m_pPKScore = CreateStaticControl ( "CHARACTER_EXTRA_PERSONAL_INFO_PK_SCORE_TEXT", pFont, nAlignLeft );
		/* PK Death */
		pTextBox = CreateStaticControl ( "CHARACTER_EXTRA_PERSONAL_INFO_PK_DEATH_STATIC", pFont, nAlignLeft );
		pTextBox->AddText ( ID2GAMEWORD("RSILENT", 7), dwWhite );
		m_pPKDeath = CreateStaticControl ( "CHARACTER_EXTRA_PERSONAL_INFO_PK_DEATH_TEXT", pFont, nAlignLeft );
		/* Contributions P. */
		pTextBox = CreateStaticControl ( "CHARACTER_EXTRA_PERSONAL_CONTRIBUTION_STATIC", pFont, nAlignLeft );
		pTextBox->AddText ( ID2GAMEWORD("RSILENT", 8), dwWhite );
		m_pContributionPoint = CreateStaticControl ( "CHARACTER_EXTRA_PERSONAL_CONTRIBUTION_TEXT", pFont, nAlignLeft );
		/* Activity P. */
		pTextBox = CreateStaticControl ( "CHARACTER_EXTRA_PERSONAL_ACTIVITY_STATIC", pFont, nAlignLeft );
		pTextBox->AddText ( ID2GAMEWORD("RSILENT", 9), dwWhite );
		m_pExtraActivityPoint = CreateStaticControl ( "CHARACTER_EXTRA_PERSONAL_ACTIVITY_TEXT", pFont, nAlignLeft );
		// Total Play Time
		pTextBox = CreateStaticControl ( "CHARACTER_EXTRA_PERSONAL_TOTAL_PLAYTIME_STATIC", pFont10, nAlignLeft );
		pTextBox->AddText ( ID2GAMEWORD("RSILENT", 10), dwWhite );
		// GCash Earn
		//pTextBox = CreateStaticControl ( "CHARACTER_EXTRA_PERSONAL_TOTAL_GCASH_STATIC", pFont10, nAlignLeft );
		//pTextBox->AddText ( ID2GAMEWORD("RSILENT", 11), dwWhite );
		//m_pGcash = CreateStaticControl ( "CHARACTER_EXTRA_PERSONAL_INFO_GCASH_TEXT", pFont, nAlignLeft );
		// MULTIKILLS
		pTextBox = CreateStaticControl ( "CHARACTER_EXTRA_PERSONAL_MULTIKILLS_INFORMATION_STATIC", pFont10, nAlignLeft );
		pTextBox->AddText ( ID2GAMEWORD("RSILENT", 12), dwGoldenRod );
		//
		pTextBox = CreateStaticControl ( "CHARACTER_EXTRA_PERSONAL_DOUBLEKILL_STATIC", pFont, nAlignLeft );
		pTextBox->AddText ( ID2GAMEWORD("RSILENT", 13), dwWhite );
		pTextBox = CreateStaticControl ( "CHARACTER_EXTRA_PERSONAL_TRIPLEKILL_STATIC", pFont, nAlignLeft );
		pTextBox->AddText ( ID2GAMEWORD("RSILENT", 14), dwWhite );
		pTextBox = CreateStaticControl ( "CHARACTER_EXTRA_PERSONAL_ULTRAKILL_STATIC", pFont, nAlignLeft );
		pTextBox->AddText ( ID2GAMEWORD("RSILENT", 15), dwWhite );
		pTextBox = CreateStaticControl ( "CHARACTER_EXTRA_PERSONAL_KILLINGSPREE_STATIC", pFont, nAlignLeft );
		pTextBox->AddText ( ID2GAMEWORD("RSILENT", 16), dwWhite );
		pTextBox = CreateStaticControl ( "CHARACTER_EXTRA_PERSONAL_MEGAKILL_STATIC", pFont, nAlignLeft );
		pTextBox->AddText ( ID2GAMEWORD("RSILENT", 17), dwWhite );
		pTextBox = CreateStaticControl ( "CHARACTER_EXTRA_PERSONAL_DOMINATING_STATIC", pFont, nAlignLeft );
		pTextBox->AddText ( ID2GAMEWORD("RSILENT", 18), dwWhite );
		pTextBox = CreateStaticControl ( "CHARACTER_EXTRA_PERSONAL_GODLIKE_STATIC", pFont, nAlignLeft );
		pTextBox->AddText ( ID2GAMEWORD("RSILENT", 19), dwWhite );
		pTextBox = CreateStaticControl ( "CHARACTER_EXTRA_PERSONAL_MONSTERKILL_STATIC", pFont, nAlignLeft );
		pTextBox->AddText ( ID2GAMEWORD("RSILENT", 20), dwWhite );
		pTextBox = CreateStaticControl ( "CHARACTER_EXTRA_PERSONAL_UNSTOPPABLE_STATIC", pFont, nAlignLeft );
		pTextBox->AddText ( ID2GAMEWORD("RSILENT", 21), dwWhite );
		pTextBox = CreateStaticControl ( "CHARACTER_EXTRA_PERSONAL_OWNAGE_STATIC", pFont, nAlignLeft );
		pTextBox->AddText ( ID2GAMEWORD("RSILENT", 22), dwWhite );
		pTextBox = CreateStaticControl ( "CHARACTER_EXTRA_PERSONAL_RAMPAGE_STATIC", pFont, nAlignLeft );
		pTextBox->AddText ( ID2GAMEWORD("RSILENT", 23), dwWhite );
		pTextBox = CreateStaticControl ( "CHARACTER_EXTRA_PERSONAL_HOLYSHIT_STATIC", pFont, nAlignLeft );
		pTextBox->AddText ( ID2GAMEWORD("RSILENT", 24), dwWhite );
		pTextBox = CreateStaticControl ( "CHARACTER_EXTRA_PERSONAL_WHICKEDSICK_STATIC", pFont, nAlignLeft );
		pTextBox->AddText ( ID2GAMEWORD("RSILENT", 25), dwWhite );
		pTextBox = CreateStaticControl ( "CHARACTER_EXTRA_PERSONAL_COMBOWHORE_STATIC", pFont, nAlignLeft );
		pTextBox->AddText ( ID2GAMEWORD("RSILENT", 26), dwWhite );
		//School
		pTextBox = CreateStaticControl ( "CHARACTER_EXTRA_PERSONAL_ACADEMY_STATIC", pFont, nAlignLeft );
		pTextBox->AddText ( ID2GAMEWORD("RSILENT", 28), dwWhite );
		m_pAcademy = CreateStaticControl ( "CHARACTER_EXTRA_PERSONAL_ACADEMY_TEXT", pFont, nAlignLeft );
		//Class
		pTextBox = CreateStaticControl ( "CHARACTER_EXTRA_PERSONAL_DEPARTMENT_STATIC", pFont, nAlignLeft );
		pTextBox->AddText ( ID2GAMEWORD("RSILENT", 29), dwWhite );
		m_pDepartment = CreateStaticControl ( "CHARACTER_EXTRA_PERSONAL_DEPARTMENT_TEXT", pFont, nAlignLeft );
		//
		// MINI-GOLD
		pTextBox = CreateStaticControl ( "CHARACTER_EXTRA_PERSONAL_INFO_MINIBOSSGOLDLOOT_STATIC", pFont10, nAlignLeft );
		pTextBox->AddText ( ID2GAMEWORD("RSILENT", 32), dwGoldenRod );
		pTextBox = CreateStaticControl ( "CHARACTER_EXTRA_PERSONAL_INFO_MINIBOSS_STATIC", pFont, nAlignLeft );
		pTextBox->AddText ( ID2GAMEWORD("RSILENT", 30), dwWhite );
		pTextBox = CreateStaticControl ( "CHARACTER_EXTRA_PERSONAL_INFO_GOLDLOOT_STATIC", pFont, nAlignLeft );
		pTextBox->AddText ( ID2GAMEWORD("RSILENT", 31), dwWhite );
		pTextBox = CreateStaticControl ( "CHARACTER_EXTRA_PERSONAL_INFO_BIGBOSS_STATIC", pFont, nAlignLeft );
		pTextBox->AddText ( ID2GAMEWORD("RSILENT", 33), dwWhite );

	}
	{
		CUIControl	TempControl;
		TempControl.Create ( 1, "CHARACTER_EXTRA_PERSONAL_SCHOOL_MARK" );

		const UIRECT& rcLocalPos = TempControl.GetLocalPos ();

		CString strSchoolMark[] = 
		{
			"CHARACTER_EXTRA_PERSONAL_SCHOOL_LOGO_0",
			"CHARACTER_EXTRA_PERSONAL_SCHOOL_LOGO_1",
			"CHARACTER_EXTRA_PERSONAL_SCHOOL_LOGO_2"
		};

		for ( int i = 0; i < nSCHOOL_MARK; ++i )
		{
			m_pSchoolMark[i] = CreateControl ( strSchoolMark[i].GetString() );
			m_pSchoolMark[i]->SetLocalPos ( rcLocalPos );
			m_pSchoolMark[i]->SetVisibleSingle ( FALSE );
		}
	}

	std::string strclass_image[GLCI_NUM_6CLASS] = 
	{
		"CHARACTER_EXTRA_PERSONAL_CLASS_IMAGE0",
		"CHARACTER_EXTRA_PERSONAL_CLASS_IMAGE1",
		"CHARACTER_EXTRA_PERSONAL_CLASS_IMAGE2",
		"CHARACTER_EXTRA_PERSONAL_CLASS_IMAGE3",
		"CHARACTER_EXTRA_PERSONAL_CLASS_IMAGE4",
		"CHARACTER_EXTRA_PERSONAL_CLASS_IMAGE5",
		"CHARACTER_EXTRA_PERSONAL_CLASS_IMAGE6",
		"CHARACTER_EXTRA_PERSONAL_CLASS_IMAGE7",
		"CHARACTER_EXTRA_PERSONAL_CLASS_IMAGE8",
		"CHARACTER_EXTRA_PERSONAL_CLASS_IMAGE9",
		"CHARACTER_EXTRA_PERSONAL_CLASS_IMAGE10",
		"CHARACTER_EXTRA_PERSONAL_CLASS_IMAGE11"
	};

	for( int i=0; i< GLCI_NUM_6CLASS; ++i )
	{
		m_pClassImage[i] = new CUIControl;
		m_pClassImage[i]->CreateSub ( this, strclass_image[i].c_str(), UI_FLAG_XSIZE | UI_FLAG_YSIZE );
		m_pClassImage[i]->SetVisibleSingle( FALSE );
		RegisterControl ( m_pClassImage[i] );
	}
}

void CCharacterPersonalExtraWindow::SetGlobalPos(const D3DXVECTOR2& vPos)
{
	CUIGroup::SetGlobalPos( vPos );

	const GLCHARLOGIC& sCharData = GLGaeaClient::GetInstance().GetCharacterLogic ();	
}

void CCharacterPersonalExtraWindow::TranslateUIMessage ( UIGUID cID, DWORD dwMsg )
{
	CUIWindowEx::TranslateUIMessage ( cID, dwMsg );

	switch ( cID )
	{
	}
}
CBasicLineBox* CCharacterPersonalExtraWindow::CreateUILineBoxQuestList( char* szBaseControl )
{
	CBasicLineBox* pLineBox = new CBasicLineBox;
	pLineBox->CreateSub ( this, "BASIC_LINE_BOX_BODY_QUEST_LIST", UI_FLAG_XSIZE | UI_FLAG_YSIZE );
	pLineBox->CreateBaseBoxQuestList ( szBaseControl );
	RegisterControl ( pLineBox );
	return pLineBox;
}
CBasicLineBox* CCharacterPersonalExtraWindow::CreateUILineBoxOuterFat( char* szBaseControl )
{
	CBasicLineBox* pLineBox = new CBasicLineBox;
	pLineBox->CreateSub ( this, "BASIC_LINE_BOX_BODY_OUTER_FAT", UI_FLAG_XSIZE | UI_FLAG_YSIZE );
	pLineBox->CreateBaseBoxOuterFat ( szBaseControl );
	RegisterControl ( pLineBox );
	return pLineBox;
}
CBasicLineBox* CCharacterPersonalExtraWindow::CreateUILineBoxWhiteNoBody( char* szBaseControl )
{
	CBasicLineBox* pLineBox = new CBasicLineBox;
	pLineBox->CreateSub ( this, "BASIC_LINE_BOX_WHITE", UI_FLAG_XSIZE | UI_FLAG_YSIZE );
	pLineBox->CreateBaseBoxWhiteBlankBody ( szBaseControl );
	RegisterControl ( pLineBox );

	return pLineBox;
}
CBasicLineBox* CCharacterPersonalExtraWindow::CreateUILineBoxWhiteBody( char* szBaseControl )
{
	CBasicLineBox* pLineBox = new CBasicLineBox;
	pLineBox->CreateSub ( this, "BASIC_LINE_BOX_BODY_WHITE", UI_FLAG_XSIZE | UI_FLAG_YSIZE );
	pLineBox->CreateBaseBoxWhite ( szBaseControl );
	RegisterControl ( pLineBox );

	return pLineBox;
}