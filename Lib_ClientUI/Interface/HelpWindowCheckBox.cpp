#include "StdAfx.h"
#include "HelpWindowCheckBox.h"

#include "../Lib_Engine/DxCommon/DxFontMan.h"

#include "BasicTextBox.h"
#include "BasicButton.h"

#include "../Lib_ClientUI/Interface/GameTextControl.h"
#include "UITextControl.h"
#include "d3dfont.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

CHelpWindowCheckBox::CHelpWindowCheckBox ():
	m_pNormal(NULL),
	m_pFlip(NULL),
	m_pTextTitle(NULL),
	m_bCHECKED(FALSE)
{
}

CHelpWindowCheckBox::~CHelpWindowCheckBox ()
{
}

void CHelpWindowCheckBox::CreateSubControl()
{
	CD3DFontPar* pFont = DxFontMan::GetInstance().LoadDxFont ( _DEFAULT_FONT, 16, D3DFONT_SHADOW | D3DFONT_ASCII );

	m_pNormal = new CUIControl;
	m_pNormal->CreateSub ( this, "POPUP_DISPLAY_CHECKBOX_ON" );
	RegisterControl ( m_pNormal );
	
	m_pFlip = new CUIControl;
	m_pFlip->CreateSub ( this, "POPUP_DISPLAY_CHECKBOX_OFF" );
	RegisterControl ( m_pFlip );
	
	m_pTextTitle = new CBasicTextBox;
	m_pTextTitle->CreateSub ( this, "POPUP_DISPLAY_TEXTBOX" );
	m_pTextTitle->SetFont ( pFont );
	m_pTextTitle->SetTextAlign ( TEXT_ALIGN_LEFT );	
	RegisterControl ( m_pTextTitle );
}

void CHelpWindowCheckBox::LoadCheck( BOOL bCHECKED )
{
	m_pNormal->SetVisibleSingle(!m_bCHECKED);
	m_pFlip->SetVisibleSingle(m_bCHECKED);
}

void CHelpWindowCheckBox::SetCheck( BOOL bCHECKED )
{
	m_bCHECKED = !bCHECKED;
	m_pNormal->SetVisibleSingle(!m_bCHECKED);
	m_pFlip->SetVisibleSingle(m_bCHECKED);
}

int CHelpWindowCheckBox::SetTextTitle(CString strText, D3DCOLOR dwColor )
{
	if ( m_pTextTitle ) return m_pTextTitle->AddTextNoSplit( strText, dwColor );
	return -1;
}