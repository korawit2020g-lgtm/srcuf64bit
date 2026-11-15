/*dmk14 reform*/
#include "StdAfx.h"
#include "../Lib_Engine/DxCommon/DxFontMan.h"
#include "BasicTextBox.h"
#include "BasicButton.h"
#include "GameTextControl.h"
#include "UITextControl.h"
#include "ItemRebuildOption.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

CItemRebuildOption::CItemRebuildOption()
	: m_pOptionTextBox( NULL )
	, m_pOptionCheckBox( NULL )
	, m_bFlip( false )
	, m_emOpt( EMR_OPT_NULL )
	, m_fVal( 0.0f )
{
}

CItemRebuildOption::~CItemRebuildOption()
{
}

void CItemRebuildOption::CreateSubControl()
{
	CD3DFontPar* pFont = DxFontMan::GetInstance().LoadDxFont ( _DEFAULT_FONT, 9 );
	
	m_pOptionCheckBox = CreateFlipButton( "ITEM_REBUILD_CHECKBOX_OFF", "ITEM_REBUILD_CHECKBOX_ON" );
	
	m_pOptionTextBox = new CBasicTextBox;
	m_pOptionTextBox->CreateSub ( this, "ITEM_REBUILD_RENEWAL_RANDOM_OPTION_TEXT_BOX" );
	m_pOptionTextBox->SetFont ( pFont );
	m_pOptionTextBox->SetTextAlign ( TEXT_ALIGN_LEFT );	
	RegisterControl ( m_pOptionTextBox );

}

CBasicButton* CItemRebuildOption::CreateFlipButton ( char* szButton, char* szButtonFlip )
{
	CBasicButton* pButton = new CBasicButton;
	pButton->CreateSub ( this, szButton, UI_FLAG_DEFAULT );
	pButton->CreateFlip ( szButtonFlip, CBasicButton::RADIO_FLIP );
	pButton->SetControlNameEx ( szButton );
	RegisterControl ( pButton );
	return pButton;
}

void CItemRebuildOption::SetVisibleCheckBox( BOOL bVisible )
{
	m_pOptionCheckBox->SetVisibleSingle( bVisible );
}

void CItemRebuildOption::Init( bool bClear )
{
	m_emOpt = EMR_OPT_NULL;
	m_fVal = 0.0f;
	m_bFlip = false;
	m_pOptionCheckBox->SetFlip( FALSE );
	if( bClear ) m_pOptionTextBox->ClearText();
}

void CItemRebuildOption::ResetData()
{
	m_emOpt = EMR_OPT_NULL;
	m_fVal = 0.0f;
}

void CItemRebuildOption::IsClicked()
{
	m_bFlip = !m_bFlip;
	m_pOptionCheckBox->SetFlip ( m_bFlip );
}

void CItemRebuildOption::SetFlip( bool bSetFlip )
{
	m_bFlip = bSetFlip;
	m_pOptionCheckBox->SetFlip( bSetFlip );
}

bool CItemRebuildOption::SetData( SITEMCUSTOM sItemCust, int nIndex )
{
	m_pOptionTextBox->ClearText();

	switch( nIndex )
	{
	case 0:
		{
			m_emOpt = sItemCust.GETOptTYPE1();
			m_fVal = sItemCust.GETOptVALUE1();
		}
		break;
	case 1:
		{
			m_emOpt = sItemCust.GETOptTYPE2();
			m_fVal = sItemCust.GETOptVALUE2();
		}
		break;
	case 2:
		{
			m_emOpt = sItemCust.GETOptTYPE3();
			m_fVal = sItemCust.GETOptVALUE3();
		}
		break;
	case 3:
		{
			m_emOpt = sItemCust.GETOptTYPE4();
			m_fVal = sItemCust.GETOptVALUE4();
		}
		break;
	}

	if( m_fVal == 0.0f )	return false;

	CString strDescText;
	strDescText.Format( "%s: ", ID2GAMEWORD("ITEM_RANDOM_OPTION", m_emOpt ) );
	if( m_fVal > 0.0f) strDescText += _T('+');
	strDescText.AppendFormat( "%.2f", m_fVal );
	if( sItemCust.IsPerRandOpt( m_emOpt ) ) strDescText += _T('%');

	m_pOptionTextBox->SetText( strDescText, NS_UITEXTCOLOR::PRIVATE );

	return true;
}