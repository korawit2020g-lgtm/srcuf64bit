#include "stdafx.h"
#include "BasicPotionAutomaticDisplay.h"

#include "BasicLineBox.h"
#include "BasicTextButton.h"
#include "BasicTextBoxEx.h"
#include "GameTextControl.h"
#include "UITextControl.h"
#include "InnerInterface.h"

#include "../Lib_Engine/DxCommon/DxFontMan.h"
#include "../Lib_ClientUI/Interface/BasicProgressBar.h"
#include "../Lib_Engine/GUInterface/UIKeyCheck.h"
#include "../Lib_Client/G-Logic/GLGaeaClient.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

const int CBasicPotionAutomaticDisplay::nMAXPOTIONRATIO = 100;

CBasicPotionAutomaticDisplay::CBasicPotionAutomaticDisplay()
	: m_nHPSet(100)
	, m_nMPSet(100)
	, m_nSPSet(100)
{
}

void CBasicPotionAutomaticDisplay::CreateSubControl()
{
	CD3DFontPar* pFont9		= DxFontMan::GetInstance().LoadDxFont(_DEFAULT_FONT, 9, _DEFAULT_FONT_SHADOW_FLAG);
	const int nAlignCenter	= TEXT_ALIGN_CENTER_X	| TEXT_ALIGN_CENTER_Y;
	const int nAlignLeft	= TEXT_ALIGN_LEFT		| TEXT_ALIGN_CENTER_Y;
	const DWORD& dwWhite	= NS_UITEXTCOLOR::WHITESMOKE;

	pProgressBar = new CBasicProgressBar;
	pProgressBar->CreateSub ( this, "BASICPOTION_AUTOMATIC_HPBAR" );
	pProgressBar->CreateOverImage("BASICPOTION_AUTOMATIC_HPBAR_OVERIMAGE");
	RegisterControl(pProgressBar);
	m_pHPPotionBar = pProgressBar;

	m_pHPPotionBar->SetPercent(1.0f);
}

void CBasicPotionAutomaticDisplay::TranslateUIMessage(UIGUID ControlID, DWORD dwMsg)
{
	switch (ControlID)
	{
	}

	CUIWindowEx::TranslateUIMessage(ControlID, dwMsg);
}

void CBasicPotionAutomaticDisplay::Update(int x, int y, BYTE LB, BYTE MB, BYTE RB, int nScroll, float fElapsedTime, BOOL bFirstControl)
{
	CUIWindowEx::Update(x, y, LB, MB, RB, nScroll, fElapsedTime, bFirstControl);
}