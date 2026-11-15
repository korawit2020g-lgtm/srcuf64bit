#include "StdAfx.h"
#include "BasicLevelDisplay.h"
#include "./BasicTextBox.h"
#include "../Lib_Engine/DxCommon/DxFontMan.h"
#include "GLGaeaClient.h"
#include "UITextControl.h"
#include "d3dfont.h"
#include "BasicTextButton.h"

CBasicLevelDisplay::CBasicLevelDisplay ()
	: m_rebirthButton(NULL), m_pLevelText ( NULL )
    , m_pRebirthText(NULL)
	, m_wLevelBACK(0)
    , m_dwRebirthBACK(UINT_MAX)
{
}

CBasicLevelDisplay::~CBasicLevelDisplay ()
{
	m_wLevelBACK = 0;
}

void CBasicLevelDisplay::CreateSubControl ()
{	
	CD3DFontPar* pFont8 = DxFontMan::GetInstance().LoadDxFont ( _DEFAULT_FONT, 8, D3DFONT_SHADOW | D3DFONT_ASCII );

	CBasicTextBox* pLevelText = new CBasicTextBox;
	pLevelText->CreateSub ( this, "BASIC_LEVEL_DISPLAY_TEXT" );
    pLevelText->SetFont ( pFont8 );
	pLevelText->SetTextAlign ( TEXT_ALIGN_CENTER_X );
	RegisterControl ( pLevelText );
	m_pLevelText = pLevelText;	
    const float rebirthLeft=GetLocalPos().sizeX+6.0f;
    const UIRECT rebirthFrame[5]={UIRECT(rebirthLeft,0,76,16),
        UIRECT(rebirthLeft,0,76,1),UIRECT(rebirthLeft,15,76,1),
        UIRECT(rebirthLeft,1,1,14),UIRECT(rebirthLeft+75,1,1,14)};
    for (int i=0;i<5;++i)
    {
        CUIControl* edge=new CUIControl;
        edge->CreateSub(this,"BASIC_LEVEL_DISPLAY_TEXT");
        edge->SetTextureName("");
        edge->SetUseRender(TRUE);
        edge->SetLocalPos(rebirthFrame[i]);
        edge->SetDiffuse(i==0 ? D3DCOLOR_ARGB(235,17,23,31) : D3DCOLOR_ARGB(255,126,115,86));
        RegisterControl(edge);
    }
    m_pRebirthText=new CBasicTextBox;
    m_pRebirthText->CreateSub(this,"BASIC_LEVEL_DISPLAY_TEXT");
    m_pRebirthText->SetFont(pFont8);
    m_pRebirthText->SetUseRender(FALSE);
    m_pRebirthText->SetLocalPos(UIRECT(rebirthLeft,0,76,16));
    m_pRebirthText->SetTextAlign(TEXT_ALIGN_CENTER_X|TEXT_ALIGN_CENTER_Y);
    RegisterControl(m_pRebirthText);
    m_rebirthButton=new CBasicTextButton;
    m_rebirthButton->CreateSub(this,"BASIC_TEXT_BUTTON16",UI_FLAG_XSIZE,1901);
    m_rebirthButton->CreateBaseButton("BASIC_TEXT_BUTTON16",CBasicTextButton::SIZE16,CBasicButton::CLICK_FLIP,"Reborn",D3DFONT_SHADOW|D3DFONT_ASCII);
    const UIRECT buttonOld=m_rebirthButton->GetLocalPos(), buttonNew(rebirthLeft+80,0,66,16);
    m_rebirthButton->AlignSubControl(buttonOld,buttonNew);
    m_rebirthButton->SetLocalPos(buttonNew);
    m_rebirthButton->SetAlignText(TEXT_ALIGN_CENTER_X|TEXT_ALIGN_CENTER_Y);
    RegisterControl(m_rebirthButton);
}

void CBasicLevelDisplay::Update ( int x, int y, BYTE LB, BYTE MB, BYTE RB, int nScroll, float fElapsedTime, BOOL bFirstControl )
{
    GLCharacter* character=GLGaeaClient::GetInstance().GetCharacter();
    character->ReqPaidRebirthInfo();
    if (m_dwRebirthBACK!=character->m_dwRebirthRound)
    {
        m_dwRebirthBACK=character->m_dwRebirthRound;
        CString label;label.Format("reborn: %u",m_dwRebirthBACK);
        m_pRebirthText->SetOneLineText(label,NS_UITEXTCOLOR::GOLD);
    }
    CUIGroup::Update(x,y,LB,MB,RB,nScroll,fElapsedTime,bFirstControl);
	const WORD& wLevel = character->m_wLevel;

	if( m_wLevelBACK != wLevel )
	{
		m_wLevelBACK = wLevel;


		CString strLevel;
		strLevel.Format( "%d", m_wLevelBACK );	
		m_pLevelText->SetOneLineText( strLevel, NS_UITEXTCOLOR::GOLD /*PLUSOPTION*/ );
	}
}

void CBasicLevelDisplay::TranslateUIMessage(UIGUID control,DWORD message)
{
    CUIGroup::TranslateUIMessage(control,message);
    if (control==1901 && CHECK_MOUSE_IN(message))
        AddMessageEx(UIMSG_MOUSEIN);
    if (control==1901 && CHECK_MOUSEIN_LBUPLIKE(message))
        GLGaeaClient::GetInstance().GetCharacter()->ReqPaidRebirth();
}
