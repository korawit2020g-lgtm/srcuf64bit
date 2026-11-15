#include "StdAfx.h"
#include "SelectStylePage.h"
#include "GameTextControl.h"
#include "UITextControl.h"
#include "BasicTextButton.h"
#include "../Lib_Client/DxGlobalStage.h"
#include "../Lib_Client/DxLobyStage.h"
#include "ModalWindow.h"

#include "BasicTextBox.h"
#include "UIEditBox.h"
#include "../Lib_Engine/DxCommon/DxFontMan.h"
#include "OuterInterface.h"

#include "BasicLineBox.h"
#include "BasicProgressBar.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif



const int CSelectStylePage::nLIMITCHAR = 16;

CSelectStylePage::CSelectStylePage()
	: m_nSex ( 0 )
	, m_nSchool ( 0 )
	, m_nClass ( 0 )
	, m_nHair ( 0 )
	, m_nFace ( 0 )
	, m_pSchoolTextBox ( NULL )
	, m_pClassTextBox ( NULL )
	, m_pSexTextBox ( NULL )
	, m_pFaceTextBox ( NULL )
	, m_pHairTextBox ( NULL )
	, m_pEditBox ( NULL ) 
	//
	, m_fCharScaleBack( 0.0f )
	, m_fCharScaleBase( 1.0f )
	, m_pCharacterScaleBar( NULL )

{

	
}

CSelectStylePage::~CSelectStylePage()
{


}

void CSelectStylePage::CreateSubControl()
{
	const int nBUTTONSIZE = CBasicTextButton::SIZE18;

	float fontSize = 1.0f;

	LONG lResolution = COuterInterface::GetInstance().GetResolution ();
	WORD X_RES = HIWORD( lResolution );

	// 해상도가 작으면 폰트 사이즈를 줄인다. 
	if ( X_RES <= 800 ) fontSize = fFontRate;


	CD3DFontPar* pFont9 = DxFontMan::GetInstance().LoadDxFont ( _DEFAULT_FONT, 9 * fontSize, _DEFAULT_FONT_FLAG );

	CreateControl ( "NEW_CHAR_SELECT_STYLE_PAGE_SCHOOLBACK_L" );
	CreateControl ( "NEW_CHAR_SELECT_STYLE_PAGE_SCHOOLBACK_R" );
	CreateControl ( "NEW_CHAR_SELECT_STYLE_PAGE_CLASSBACK_L" );
	CreateControl ( "NEW_CHAR_SELECT_STYLE_PAGE_CLASSBACK_R" );
	CreateControl ( "NEW_CHAR_SELECT_STYLE_PAGE_GENDERBACK_L" );
	CreateControl ( "NEW_CHAR_SELECT_STYLE_PAGE_GENDERBACK_R" );
	CreateControl ( "NEW_CHAR_SELECT_STYLE_PAGE_FACEBACK" );
	CreateControl ( "NEW_CHAR_SELECT_STYLE_PAGE_HAIRBACK" );
	CreateControl ( "NEW_CHAR_SELECT_STYLE_PAGE_NAMEBACK" );
	CreateControl ( "NEW_CHAR_SELECT_STYLE_PAGE_NAMEEDIT_M" );
	CreateControl ( "NEW_CHAR_SELECT_STYLE_PAGE_NAMEEDIT_L" );
	CreateControl ( "NEW_CHAR_SELECT_STYLE_PAGE_NAMEEDIT_R" );	

	CreateControl ( "NEW_CHAR_SELECT_STYLE_PAGE_SCALEBACK" );


	CreateFlipButton ( "NEW_CHAR_SELECT_STYLE_PAGE_FACE_L", "NEW_CHAR_SELECT_STYLE_PAGE_FACE_L_F", SELECT_FACE_LEFT );
	CreateFlipButton ( "NEW_CHAR_SELECT_STYLE_PAGE_FACE_R", "NEW_CHAR_SELECT_STYLE_PAGE_FACE_R_F", SELECT_FACE_RIGHT );

	CreateFlipButton ( "NEW_CHAR_SELECT_STYLE_PAGE_HAIR_L", "NEW_CHAR_SELECT_STYLE_PAGE_HAIR_L_F", SELECT_HAIR_LEFT );
	CreateFlipButton ( "NEW_CHAR_SELECT_STYLE_PAGE_HAIR_R", "NEW_CHAR_SELECT_STYLE_PAGE_HAIR_R_F", SELECT_HAIR_RIGHT );

	CreateFlipButton ( "NEW_CHAR_SELECT_STYLE_PAGE_CHARSCALE_L", "NEW_CHAR_SELECT_STYLE_PAGE_CHARSCALE_L_F", SELECT_CHARSCALE_LEFT );
	CreateFlipButton ( "NEW_CHAR_SELECT_STYLE_PAGE_CHARSCALE_R", "NEW_CHAR_SELECT_STYLE_PAGE_CHARSCALE_R_F", SELECT_CHARSCALE_RIGHT );


	m_pHairColorLineBox = new CBasicLineBox;
	m_pHairColorLineBox->CreateSub ( this, "BASIC_LINE_BOX_OUTER", UI_FLAG_XSIZE | UI_FLAG_YSIZE );
	m_pHairColorLineBox->CreateBaseBoxOuter ( "CREATE_CHAR_HAIRCOLOR_TYPE_TEXT" );
	RegisterControl ( m_pHairColorLineBox );

	m_pCharacterScaleBar = new CBasicProgressBar;
	m_pCharacterScaleBar->CreateSub ( this, "NEW_CHAR_SELECT_STYLE_PAGE_CHARSCALE_BAR" );
	m_pCharacterScaleBar->CreateOverImage ( "NEW_CHAR_SELECT_STYLE_PAGE_CHARSCALE_BAR_OVERIMAGE" );
	m_pCharacterScaleBar->SetControlNameEx ( "Character Scale" );
	RegisterControl ( m_pCharacterScaleBar );
	m_pCharacterScaleBar->SetVisibleSingle(TRUE);

	m_pSchoolTextBox = CreateStaticControl ( "NEW_CHAR_SELECT_STYLE_PAGE_SCHOOL_TEXTBOX", pFont9, NS_UITEXTCOLOR::DEFAULT, TEXT_ALIGN_LEFT | TEXT_ALIGN_CENTER_Y );
	m_pClassTextBox = CreateStaticControl ( "NEW_CHAR_SELECT_STYLE_PAGE_CLASS_TEXTBOX", pFont9, NS_UITEXTCOLOR::DEFAULT, TEXT_ALIGN_LEFT | TEXT_ALIGN_CENTER_Y );
	m_pSexTextBox = CreateStaticControl ( "NEW_CHAR_SELECT_STYLE_PAGE_GENDER_TEXTBOX", pFont9, NS_UITEXTCOLOR::DEFAULT, TEXT_ALIGN_LEFT | TEXT_ALIGN_CENTER_Y );
	m_pFaceTextBox = CreateStaticControl ( "NEW_CHAR_SELECT_STYLE_PAGE_FACE_TEXTBOX", pFont9, NS_UITEXTCOLOR::DEFAULT, TEXT_ALIGN_LEFT | TEXT_ALIGN_CENTER_Y );
	m_pHairTextBox = CreateStaticControl ( "NEW_CHAR_SELECT_STYLE_PAGE_HAIR_TEXTBOX", pFont9, NS_UITEXTCOLOR::DEFAULT, TEXT_ALIGN_LEFT | TEXT_ALIGN_CENTER_Y );

	CBasicTextBox* pTextBox = NULL;
	pTextBox = CreateStaticControl ( "NEW_CHAR_SELECT_STYLE_PAGE_SCHOOLBACK_STATIC", pFont9, NS_UITEXTCOLOR::DEFAULT, TEXT_ALIGN_CENTER_X | TEXT_ALIGN_CENTER_Y );
	pTextBox->SetOneLineText ( (char*)ID2GAMEWORD ("CREATE_CHARACTER_PAGE_STATIC", 0)  );

	pTextBox = CreateStaticControl ( "NEW_CHAR_SELECT_STYLE_PAGE_CLASSBACK_STATIC", pFont9, NS_UITEXTCOLOR::DEFAULT, TEXT_ALIGN_CENTER_X | TEXT_ALIGN_CENTER_Y );
	pTextBox->SetOneLineText ( (char*)ID2GAMEWORD ("CREATE_CHARACTER_PAGE_STATIC", 1)  );
	
	pTextBox = CreateStaticControl ( "NEW_CHAR_SELECT_STYLE_PAGE_GENDERBACK_STATIC", pFont9, NS_UITEXTCOLOR::DEFAULT, TEXT_ALIGN_CENTER_X | TEXT_ALIGN_CENTER_Y );
	pTextBox->SetOneLineText ( (char*)ID2GAMEWORD ("CREATE_CHARACTER_PAGE_STATIC", 6)  );

	pTextBox = CreateStaticControl ( "NEW_CHAR_SELECT_STYLE_PAGE_FACEBACK_STATIC", pFont9, NS_UITEXTCOLOR::DEFAULT, TEXT_ALIGN_CENTER_X | TEXT_ALIGN_CENTER_Y );
	pTextBox->SetOneLineText ( (char*)ID2GAMEWORD ("CREATE_CHARACTER_PAGE_STATIC", 2)  );

	pTextBox = CreateStaticControl ( "NEW_CHAR_SELECT_STYLE_PAGE_HAIRBACK_STATIC", pFont9, NS_UITEXTCOLOR::DEFAULT, TEXT_ALIGN_CENTER_X | TEXT_ALIGN_CENTER_Y );
	pTextBox->SetOneLineText ( (char*)ID2GAMEWORD ("CREATE_CHARACTER_PAGE_STATIC", 3)  );

	pTextBox = CreateStaticControl ( "NEW_CHAR_SELECT_STYLE_PAGE_NAMEBACK_STATIC", pFont9, NS_UITEXTCOLOR::DEFAULT, TEXT_ALIGN_CENTER_X | TEXT_ALIGN_CENTER_Y );
	pTextBox->SetOneLineText ( (char*)ID2GAMEWORD ("CREATE_CHARACTER_PAGE_STATIC", 4)  );

	pTextBox = CreateStaticControl ( "NEW_CHAR_SELECT_STYLE_PAGE_CHARSCALEBACK_STATIC", pFont9, NS_UITEXTCOLOR::DEFAULT, TEXT_ALIGN_CENTER_X | TEXT_ALIGN_CENTER_Y );
	pTextBox->SetOneLineText ( (char*)ID2GAMEWORD ("CREATE_CHARACTER_PAGE_STATIC", 5)  );

	m_pEditBox = new CUIEditBox;
	m_pEditBox->CreateSub ( this, "NEW_CREATE_CHARACTER_NAMEEDIT_BOX", UI_FLAG_DEFAULT, NEWCHAR_NAME_EDIT );
	m_pEditBox->CreateCarrat ( "NEW_CREATE_CHARACTER_NAME_CARRAT", TRUE, UINT_MAX );
	m_pEditBox->SetLimitInput ( nLIMITCHAR );
	m_pEditBox->SetFont ( pFont9 );
	RegisterControl ( m_pEditBox );


	m_strClassHair = _T("HAIR_NAME_FIGHTER");
	m_strClassFace = _T("FACE_NAME_FIGHTER");




}
CBasicButton* CSelectStylePage::CreateFlipButton ( char* szButton, char* szButtonFlip, UIGUID ControlID )
{
	CBasicButton* pButton = new CBasicButton;
	pButton->CreateSub ( this, szButton, UI_FLAG_DEFAULT, ControlID );
	pButton->CreateFlip ( szButtonFlip, CBasicButton::CLICK_FLIP );
	RegisterControl ( pButton );

	return pButton;
}

void CSelectStylePage::Update ( int x, int y, BYTE LB, BYTE MB, BYTE RB, int nScroll, float fElapsedTime, BOOL bFirstControl )
{
	CUIGroup::Update ( x, y, LB, MB, RB, nScroll, fElapsedTime, bFirstControl );

	CNetClient* pNetClient = DxGlobalStage::GetInstance().GetNetClient ();
	if ( !pNetClient->IsOnline() )		//네트워크 연결이 끊어진 경우
	{
		if ( !COuterInterface::GetInstance().IsVisibleGroup ( MODAL_WINDOW_OUTER ) )
		{
			DoModalOuter ( ID2GAMEEXTEXT ("CHARACTERSTAGE_2"), MODAL_INFOMATION, OK, OUTER_MODAL_CONNECTCLOSED );
		}
	}
	DxLobyStage *pLobyStage = DxGlobalStage::GetInstance().GetLobyStage();
	if ( pLobyStage ){
		const GLCHAR_NEWINFO& sNEWINFO = pLobyStage->GetNewCharInfo ();	
		const EMCHARINDEX& emCharIndex = sNEWINFO.m_emIndex;

		if ( m_fCharScaleBack != sNEWINFO.m_fScaleRange )
		{
			m_fCharScaleBack = sNEWINFO.m_fScaleRange;
			m_fCharScaleBase = m_fCharScaleBack;
			float fPercent = ( m_fCharScaleBack - SCALERANGE_MIN ) / ( SCALERANGE_MAX - SCALERANGE_MIN );
			m_pCharacterScaleBar->SetPercent ( fPercent );
		}

		const CString& strHairName = ID2GAMEWORD (m_strClassHair.GetString(), sNEWINFO.m_wHair );
		const CString& strFaceName = ID2GAMEWORD (m_strClassFace.GetString(), sNEWINFO.m_wFace );		
		m_pHairTextBox->SetOneLineText ( strHairName );
		m_pFaceTextBox->SetOneLineText ( strFaceName );
	}

}

void CSelectStylePage::TranslateUIMessage ( UIGUID ControlID, DWORD dwMsg )
{
	CUIGroup::TranslateUIMessage ( ControlID, dwMsg );

	//DxLobyStage *pLobyStage = DxGlobalStage::GetInstance().GetLobyStage();

	switch ( ControlID )
	{
	case SELECT_FACE_LEFT:
		{
			if ( CHECK_MOUSEIN_LBUPLIKE ( dwMsg ) )
			{
				DxGlobalStage::GetInstance().GetLobyStage()->ShiftCharFace(DxLobyStage::EM_PREV);
			}
		}
		break;

	case SELECT_FACE_RIGHT:
		{
			if ( CHECK_MOUSEIN_LBUPLIKE ( dwMsg ) )
			{
				DxGlobalStage::GetInstance().GetLobyStage()->ShiftCharFace(DxLobyStage::EM_NEXT);
			}
		}
		break;

	case SELECT_HAIR_LEFT:
		{
			if ( CHECK_MOUSEIN_LBUPLIKE ( dwMsg ) )
			{
				DxGlobalStage::GetInstance().GetLobyStage()->ShiftCharHair(DxLobyStage::EM_PREV);
			}
		}
		break;

	case SELECT_HAIR_RIGHT:
		{
			if ( CHECK_MOUSEIN_LBUPLIKE ( dwMsg ) )
			{
				DxGlobalStage::GetInstance().GetLobyStage()->ShiftCharHair(DxLobyStage::EM_NEXT);
			}
		}
		break;

	case SELECT_CHARSCALE_RIGHT:
		{
			if ( CHECK_MOUSEIN_LBUPLIKE ( dwMsg ) ){
				CharacterScaleIncrease();
			}
		}break;

	case SELECT_CHARSCALE_LEFT:
		{
			if ( CHECK_MOUSEIN_LBUPLIKE ( dwMsg ) ){
				CharacterScaleDecrease();
			}
		}break;

	case NEWCHAR_NAME_EDIT:
		{
			if ( CHECK_MOUSEIN_LBUPLIKE ( dwMsg ) )
			{
				ResetAll ();
			}
		}
		break;
	}
}

void CSelectStylePage::ResetAll ()
{
	m_fCharScaleBase = 1.0f;
	m_fCharScaleBack = 0.0f;
	m_pCharacterScaleBar->SetPercent( 50.0f );

	m_pEditBox->EndEdit();
	m_pEditBox->ClearEdit();		
	if( !m_pEditBox->IsBegin() )
	{
		m_pEditBox->BeginEdit();
	}
}

void CSelectStylePage::SetSelectChar( int nSchool, int nSex, int nClass )
{
//	m_nSchool = nSchool;
//	m_nSex = nSex;
//	m_nClass = nClass;
//	m_nFace = 0;
//	m_nHair = 0;

	m_pSchoolTextBox->SetText( ID2GAMEEXTEXT("NEW_CHAR_SELECT_SCHOOL_NAME",nSchool ), NS_UITEXTCOLOR::WHITE );	
	m_pClassTextBox->SetText( ID2GAMEEXTEXT("NEW_CHAR_SELECT_CLASS_NAME",nClass ), NS_UITEXTCOLOR::WHITE );	
	m_pSexTextBox->SetText( ID2GAMEEXTEXT("NEW_CHAR_SELECT_SEX_NAME", nSex), NS_UITEXTCOLOR::WHITE );	
	ResetAll();
}

void CSelectStylePage::CharacterScaleIncrease()
{
	m_fCharScaleBase += 0.015f;
	if ( m_fCharScaleBase >= SCALERANGE_MAX ){
		m_fCharScaleBase = SCALERANGE_MAX;
	}

	DxLobyStage *pLobyStage = DxGlobalStage::GetInstance().GetLobyStage();
	if ( pLobyStage ){
		pLobyStage->SelCharScaleRange( m_fCharScaleBase );
	}
}

void CSelectStylePage::CharacterScaleDecrease()
{
	m_fCharScaleBase -= 0.015f;
	if ( m_fCharScaleBase <= SCALERANGE_MIN ){
		m_fCharScaleBase = SCALERANGE_MIN;
	}

	DxLobyStage *pLobyStage = DxGlobalStage::GetInstance().GetLobyStage();
	if ( pLobyStage ){
		pLobyStage->SelCharScaleRange( m_fCharScaleBase );
	}
}