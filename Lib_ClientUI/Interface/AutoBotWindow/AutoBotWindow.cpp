/*ufdev new bot system2026*/
#include "stdafx.h"
#include "AutoBotWindow.h"

#include "../BasicLineBox.h"
#include "../BasicTextBoxEx.h"
#include "../BasicTextButton.h"
#include "../BasicButton.h"
#include "../BasicProgressBar.h"
#include "../BasicComboBox.h"
#include "../BasicComboBoxRollOver.h"
#include "../UIEditBoxMan.h"
#include "../UIEditBox.h"
#include "../GameTextControl.h"
#include "../UITextControl.h"
#include "../InnerInterface.h"
#include "../ModalWindow.h"
#include "../ModalCallerID.h"
#include "../Lib_Engine/DxCommon/DxFontMan.h"
#include "../Lib_Engine/GUInterface/InterfaceCfg.h"
#include "../Lib_Client/G-Logic/GLGaeaClient.h"
#include "../Lib_Client/G-Logic/GLCharacter.h"
#include "../Lib_Client/G-Logic/GLPartyClient.h"
#include "../Lib_Client/G-Logic/GLItemDef.h"
#include "../Lib_Client/G-Logic/GLPetClient.h"
#include "../Lib_Client/G-Logic/GLItemMan.h"
#include "../Lib_Client/G-Logic/GLContrlInvenMsg.h"
#include "../Lib_Client/DxGlobalStage.h"
#include "../Lib_Client/dxincommand.h"
#include "../Lib_Client/G-Logic/GLBotSystem/OfflinePlayerMessages.h"
#include "BotVisuals.h"
#include "../ItemImage.h"
#include "../Lib_Client/G-Logic/GLogicData.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

const int CAutoBotWindow::nCONTROLRANGE = BOT_RANGE_MAX;

// A separate child window owns the premium controls, including its close/drag behavior.
class CAutoBotPremiumPanel : public CUIWindowEx
{
	CAutoBotWindow* m_owner;
public:
	CAutoBotPremiumPanel(CAutoBotWindow* owner) : m_owner(owner) {}
	virtual void TranslateUIMessage(UIGUID id, DWORD message)
	{
		if (id == ET_CONTROL_BUTTON)
		{
			if (CHECK_MOUSEIN_LBUPLIKE(message)) m_owner->ClosePremiumWindow();
			return;
		}
		if (id >= ET_CONTROL_NEXT) m_owner->TranslateUIMessage(id,message);
		CUIWindowEx::TranslateUIMessage(id,message);
	}
	virtual void Update(int x,int y,BYTE lb,BYTE mb,BYTE rb,int scroll,float elapsed,BOOL first)
	{
		CUIWindowEx::Update(x,y,lb,mb,rb,scroll,elapsed,first);
		if ( CHECK_LB_UP_LIKE(GetMessageEx()) ) ResetExclusiveControl();
		if ( CHECK_MOUSE_IN(GetMessageEx()) ) m_owner->AddMessageEx(GetMessageEx());
		const UIRECT p=m_owner->GetGlobalPos(), r=GetGlobalPos();
		SetLocalPos(UIRECT(r.left-p.left,r.top-p.top,r.sizeX,r.sizeY));
	}
};

namespace
{
	void BotPlace(CUIControl* control,const UIRECT& rect);
	const D3DCOLOR AUTOBOT_COLOR_ACTIVE = NS_UITEXTCOLOR::GREENYELLOW;
	const D3DCOLOR AUTOBOT_COLOR_DEFAULT = NS_UITEXTCOLOR::WHITESMOKE;

	struct SAUTOBOT_QBOX_ENTRY
	{
		int				nQType;
		const char*		szLabel;
	};

	const SAUTOBOT_QBOX_ENTRY AUTOBOT_QBOX_ENTRIES[] =
	{
		{ -1, "\xE4\xC1\xE8\xE0\xA1\xE7\xBA" },
		{  0, "\xE0\xA1\xE7\xBA" },
	};

	const int AUTOBOT_QBOX_COUNT = sizeof(AUTOBOT_QBOX_ENTRIES) / sizeof(AUTOBOT_QBOX_ENTRIES[0]);

	/*ufdev new bot system2026 - interval hotkey control tables (A/S/D) */
	const char* AUTOBOT_HOTKEY_NAME[BOT_HOTKEY_MAX] = { "A", "S", "D" };

	const UIGUID AUTOBOT_HOTKEY_TOGGLE_ID[BOT_HOTKEY_MAX] =
	{
		CAutoBotWindow::AUTOBOT_BTN_HOTKEY_A,
		CAutoBotWindow::AUTOBOT_BTN_HOTKEY_S,
		CAutoBotWindow::AUTOBOT_BTN_HOTKEY_D
	};

	const UIGUID AUTOBOT_HOTKEY_EDITMAN_ID[BOT_HOTKEY_MAX] =
	{
		CAutoBotWindow::AUTOBOT_EDIT_HOTKEY_A,
		CAutoBotWindow::AUTOBOT_EDIT_HOTKEY_S,
		CAutoBotWindow::AUTOBOT_EDIT_HOTKEY_D
	};

	const UIGUID AUTOBOT_HOTKEY_EDITBOX_ID[BOT_HOTKEY_MAX] =
	{
		CAutoBotWindow::AUTOBOT_EDIT_HOTKEY_A_BOX,
		CAutoBotWindow::AUTOBOT_EDIT_HOTKEY_S_BOX,
		CAutoBotWindow::AUTOBOT_EDIT_HOTKEY_D_BOX
	};

	const char* AUTOBOT_HOTKEY_CHECK[BOT_HOTKEY_MAX] =
	{
		"AUTOBOT_WINDOW_HOTKEY_A_CHECK",
		"AUTOBOT_WINDOW_HOTKEY_S_CHECK",
		"AUTOBOT_WINDOW_HOTKEY_D_CHECK"
	};

	const char* AUTOBOT_HOTKEY_CHECK_FLIP[BOT_HOTKEY_MAX] =
	{
		"AUTOBOT_WINDOW_HOTKEY_A_CHECK_F",
		"AUTOBOT_WINDOW_HOTKEY_S_CHECK_F",
		"AUTOBOT_WINDOW_HOTKEY_D_CHECK_F"
	};

	const char* AUTOBOT_HOTKEY_LABEL[BOT_HOTKEY_MAX] =
	{
		"AUTOBOT_WINDOW_HOTKEY_A_LABEL",
		"AUTOBOT_WINDOW_HOTKEY_S_LABEL",
		"AUTOBOT_WINDOW_HOTKEY_D_LABEL"
	};

	const char* AUTOBOT_HOTKEY_FRAME[BOT_HOTKEY_MAX] =
	{
		"AUTOBOT_WINDOW_HOTKEY_A_FRAME",
		"AUTOBOT_WINDOW_HOTKEY_S_FRAME",
		"AUTOBOT_WINDOW_HOTKEY_D_FRAME"
	};

	const char* AUTOBOT_HOTKEY_EDITMAN[BOT_HOTKEY_MAX] =
	{
		"AUTOBOT_WINDOW_HOTKEY_A_EDITMAN",
		"AUTOBOT_WINDOW_HOTKEY_S_EDITMAN",
		"AUTOBOT_WINDOW_HOTKEY_D_EDITMAN"
	};

	const char* AUTOBOT_HOTKEY_EDIT[BOT_HOTKEY_MAX] =
	{
		"AUTOBOT_WINDOW_HOTKEY_A_EDIT",
		"AUTOBOT_WINDOW_HOTKEY_S_EDIT",
		"AUTOBOT_WINDOW_HOTKEY_D_EDIT"
	};

	const char* AUTOBOT_HOTKEY_CARET[BOT_HOTKEY_MAX] =
	{
		"AUTOBOT_WINDOW_HOTKEY_A_CARET",
		"AUTOBOT_WINDOW_HOTKEY_S_CARET",
		"AUTOBOT_WINDOW_HOTKEY_D_CARET"
	};
}

CAutoBotWindow::CAutoBotWindow()
	: m_pPremiumWindow(NULL)
	, m_pPremiumButton(NULL)
	, m_pOfflineBotButton(NULL)
	, m_pOfflineAfkButton(NULL)
	, m_pPremiumTimeText(NULL)
	, m_pSkillSection(NULL)
	, m_pMacroSection(NULL)
	, m_pQBoxLockSection(NULL)
	, m_pSkillTitle(NULL)
	, m_pFollowTitle(NULL)
	, m_pMacroTitle(NULL)
	, m_pRangeLabel(NULL)
	, m_pRangeValue(NULL)
	, m_pMacroDurationValue(NULL)
	, m_pMacroStatusText(NULL)
	, m_pMacroCoordValue(NULL)
	, m_pPetFoodToggle(NULL) /*ufdev auto feed pet*/
	, m_pPetFoodToggleText(NULL) /*ufdev auto feed pet*/
	, m_pSkillButton(NULL)
	, m_pFollowButton(NULL)
	, m_pMacroAddPointButton(NULL)
	, m_pMacroStartButton(NULL)
	, m_pMacroClearButton(NULL)
	, m_pRangeBar(NULL)
	, m_pTimeBar(NULL)
	, m_pTimeText(NULL)
	, m_pRangeBarDummy(NULL)
	, m_pMacroDurationFrame(NULL)
	, m_pMacroDurationEdit(NULL)
	, m_pQBoxLockComboBox(NULL)
	, m_pQBoxLockComboBoxRollOver(NULL)
	, m_pHotKeySection(NULL)
	, m_pHotKeyTitle(NULL)
	, m_bAutoSkill(FALSE)
	, m_bAutoFollow(FALSE)
	, m_bAutoMacro(FALSE)
	, m_bAutoFeedPet(FALSE) /*ufdev auto feed pet*/
	, m_bAutoBuffCard(FALSE)
	, m_bShowRadar(FALSE) // radar display temporarily disabled
	, m_pBuffToggle(NULL)
	, m_pRadarToggle(NULL)
	, m_pPotionToggle(NULL)
	, m_fBuffCardRetry(0.0f)
	, m_wFeedCountBefore(0)
	, m_nPetFullBefore(0)
	, m_fPetFeedDelay(0.0f) /*ufdev auto feed pet*/
	, m_bWaitingForItemMove(FALSE) /*ufdev auto feed pet*/
	, m_fItemMoveWaitTime(0.0f) /*ufdev auto feed pet*/
	, m_fPetFeedCooldown(0.0f) /*ufdev auto feed pet*/
	, m_bWaitingForFeedComplete(FALSE) /*ufdev auto feed pet*/
	, m_fFeedCompleteWaitTime(0.0f) /*ufdev auto feed pet*/
	, m_wPetFoodPosX(0) /*ufdev auto feed pet*/
	, m_wPetFoodPosY(0) /*ufdev auto feed pet*/
	, m_bHasPetFoodOrigin(FALSE) /*ufdev auto feed pet*/
	, m_wPetCardPosX(0) /*ufdev auto feed pet*/
	, m_wPetCardPosY(0) /*ufdev auto feed pet*/
	, m_bNeedHoldSlotCleanup(FALSE) /*ufdev auto feed pet*/
	, m_nSkillRange(BOT_RANGE_DEFAULT)
	, m_nQBoxComboIndex(0)
	, m_dwMacroMapID(UINT_MAX)
	, m_RollOverID(NO_ID)
	, m_bFirstLBUP(FALSE)
{
	memset( m_pSkillToggle, 0, sizeof(m_pSkillToggle) );
	memset( m_pSkillToggleText, 0, sizeof(m_pSkillToggleText) );
	memset( m_pMacroCommandText, 0, sizeof(m_pMacroCommandText) );
	memset( m_pMacroDeleteButtons, 0, sizeof(m_pMacroDeleteButtons) );
	memset( m_bUseSlot, 0, sizeof(m_bUseSlot) );
	memset( m_pSupplyImage, 0, sizeof(m_pSupplyImage) );
	m_sSupplyItem[0] = m_sSupplyItem[1] = NATIVEID_NULL();
	m_bUseSlot[0] = TRUE;

	memset( m_pHotKeyToggle, 0, sizeof(m_pHotKeyToggle) );
	memset( m_pHotKeyLabel, 0, sizeof(m_pHotKeyLabel) );
	memset( m_pHotKeyFrame, 0, sizeof(m_pHotKeyFrame) );
	memset( m_pHotKeyEdit, 0, sizeof(m_pHotKeyEdit) );

	for ( int i = 0; i < BOT_HOTKEY_MAX; ++i )
	{
		m_bHotKeyActive[i] = FALSE;
		m_nHotKeyAppliedSec[i] = BOT_HOTKEY_SEC_DEFAULT;
	}
}

CAutoBotWindow::~CAutoBotWindow()
{
}

CBasicButton* CAutoBotWindow::CreateFlipButton(char* szButton, char* szButtonFlip, UIGUID ControlID)
{
	CBasicButton* pButton = new CBotAuraButton;
	pButton->CreateSub( this, szButton, UI_FLAG_DEFAULT, ControlID );
	pButton->CreateFlip( szButtonFlip, CBasicButton::RADIO_FLIP );
	pButton->SetControlNameEx( szButton );
	RegisterControl( pButton );
	return pButton;
}

void CAutoBotWindow::CreateSubControl()
{
	// Resize the native chrome before creating content; its factory clears size flags.
	const UIRECT oldWindow=GetLocalPos(), newWindow(oldWindow.left,oldWindow.top,400,500);
	const WORD windowFlags=GetAlignFlag();
	SetAlignFlag(windowFlags|UI_FLAG_XSIZE|UI_FLAG_YSIZE);
	AlignSubControl(oldWindow,newWindow);
	SetAlignFlag(windowFlags);
	SetLocalPos(newWindow);
	CD3DFontPar* pFont9 = DxFontMan::GetInstance().LoadDxFont( _DEFAULT_FONT, 9, _DEFAULT_FONT_SHADOW_FLAG );
	const DWORD dwHighlight = NS_UITEXTCOLOR::PALEGREEN;
	const int nAlignLeft = TEXT_ALIGN_LEFT | TEXT_ALIGN_CENTER_Y;

	m_pSkillSection = new CBasicLineBox;
	m_pSkillSection->CreateSub( this, "BASIC_LINE_BOX_OUTER", UI_FLAG_XSIZE | UI_FLAG_YSIZE );
	m_pSkillSection->CreateBaseBoxOuter( "AUTOBOT_WINDOW_SKILL_LBOX" );
	RegisterControl( m_pSkillSection );

	m_pSkillTitle = new CBasicTextBox;
	m_pSkillTitle->CreateSub( this, "AUTOBOT_WINDOW_SKILL_TEXT", UI_FLAG_DEFAULT );
	m_pSkillTitle->SetFont( pFont9 );
	m_pSkillTitle->SetTextAlign( nAlignLeft );
	m_pSkillTitle->SetOneLineText( "\xA1\xD2\xC3\xC5\xE8\xD2\xE1\xC5\xD0\xCA\xA1\xD4\xC5", dwHighlight );
	RegisterControl( m_pSkillTitle );

	m_pFollowTitle = new CBasicTextBox;
	m_pFollowTitle->CreateSub( this, "AUTOBOT_WINDOW_FOLLOW_TEXT", UI_FLAG_DEFAULT );
	m_pFollowTitle->SetFont( pFont9 );
	m_pFollowTitle->SetTextAlign( nAlignLeft );
	m_pFollowTitle->SetOneLineText( "\xE1\xB6\xBA\xCA\xA1\xD4\xC5", AUTOBOT_COLOR_DEFAULT );
	RegisterControl( m_pFollowTitle );

	static const char* szSkillBtns[4] = { "AUTOBOT_WINDOW_BUTTON_F1", "AUTOBOT_WINDOW_BUTTON_F2", "AUTOBOT_WINDOW_BUTTON_F3", "AUTOBOT_WINDOW_BUTTON_F4" };
	static const char* szSkillBtnsFlip[4] = { "AUTOBOT_WINDOW_BUTTON_F1_F", "AUTOBOT_WINDOW_BUTTON_F2_F", "AUTOBOT_WINDOW_BUTTON_F3_F", "AUTOBOT_WINDOW_BUTTON_F4_F" };
	static const char* szSkillBtnsText[4] = { "AUTOBOT_WINDOW_BUTTON_F1_TEXT", "AUTOBOT_WINDOW_BUTTON_F2_TEXT", "AUTOBOT_WINDOW_BUTTON_F3_TEXT", "AUTOBOT_WINDOW_BUTTON_F4_TEXT" };
	static const char* szSkillLabels[4] = { "F1", "F2", "F3", "F4" };

	for ( int i = 0; i < BOT_SKILL_SLOT_MAX; ++i )
	{
		m_pSkillToggle[i] = CreateFlipButton( (char*)szSkillBtns[i], (char*)szSkillBtnsFlip[i], AUTOBOT_BTN_F1 + i );

		m_pSkillToggleText[i] = new CBasicTextBox;
		m_pSkillToggleText[i]->CreateSub( this, (char*)szSkillBtnsText[i], UI_FLAG_DEFAULT );
		m_pSkillToggleText[i]->SetFont( pFont9 );
		m_pSkillToggleText[i]->SetTextAlign( TEXT_ALIGN_LEFT | TEXT_ALIGN_CENTER_Y );
		m_pSkillToggleText[i]->SetOneLineText( (char*)szSkillLabels[i], AUTOBOT_COLOR_DEFAULT );
		RegisterControl( m_pSkillToggleText[i] );
	}

	m_pSkillButton = new CBotAuraTextButton;
	m_pSkillButton->CreateSub( this, "BASIC_TEXT_BUTTON22", UI_FLAG_XSIZE, AUTOBOT_BTN_SKILL_TOGGLE );
	m_pSkillButton->CreateBaseButton( "BASIC_TEXT_BUTTON22", CBasicTextButton::SIZE22, CBasicButton::RADIO_FLIP, "Start Skill", _DEFAULT_FONT_SHADOW_FLAG );
	RegisterControl( m_pSkillButton );

	m_pPremiumButton = new CBotAuraTextButton;
	m_pPremiumButton->CreateSub(this,"BASIC_TEXT_BUTTON22",UI_FLAG_XSIZE,AUTOBOT_PREMIUM_OPEN);
	m_pPremiumButton->CreateBaseButton("BASIC_TEXT_BUTTON22",CBasicTextButton::SIZE22,
		CBasicButton::RADIO_FLIP,"\xBE\xC3\xD5\xE0\xC1\xD5\xE8\xC2\xC1",_DEFAULT_FONT_SHADOW_FLAG);
	RegisterControl(m_pPremiumButton);

	m_pRangeLabel = new CBasicTextBox;
	m_pRangeLabel->CreateSub( this, "AUTOBOT_WINDOW_RANGE_LABEL", UI_FLAG_DEFAULT );
	m_pRangeLabel->SetFont( pFont9 );
	m_pRangeLabel->SetTextAlign( nAlignLeft );
	m_pRangeLabel->SetOneLineText( "\xC3\xD0\xC2\xD0:", AUTOBOT_COLOR_DEFAULT );
	RegisterControl( m_pRangeLabel );

	m_pRangeBar = new CBasicProgressBar;
	m_pRangeBar->CreateSub( this, "BOT_BOOST_GAUGE_BACK" );
	m_pRangeBar->CreateOverImage( "BOT_BOOST_RANGE_FILL" );
	m_pRangeBar->SetAlignFlag( UI_FLAG_XSIZE | UI_FLAG_YSIZE );
	RegisterControl( m_pRangeBar );

	m_pRangeBarDummy = new CUIControl;
	m_pRangeBarDummy->CreateSub( this, "AUTOBOT_WINDOW_RANGE_BAR_DUMMY", UI_FLAG_DEFAULT, AUTOBOT_BTN_RANGE_BAR );
	RegisterControl( m_pRangeBarDummy );

	m_pRangeBar->SetPercent( (float)BOT_RANGE_DEFAULT / (float)nCONTROLRANGE );

	m_pRangeValue = new CBasicTextBox;
	m_pRangeValue->CreateSub( this, "AUTOBOT_WINDOW_RANGE_VALUE", UI_FLAG_DEFAULT );
	m_pRangeValue->SetFont( pFont9 );
	m_pRangeValue->SetTextAlign( TEXT_ALIGN_LEFT | TEXT_ALIGN_CENTER_Y );
	RegisterControl( m_pRangeValue );

	m_pTimeBar = new CBasicProgressBar;
	m_pTimeBar->CreateSub( this, "BOT_BOOST_GAUGE_BACK" );
	m_pTimeBar->CreateOverImage( "BOT_BOOST_TIME_FILL" );
	m_pTimeBar->SetAlignFlag( UI_FLAG_XSIZE | UI_FLAG_YSIZE );
	RegisterControl( m_pTimeBar );

	m_pTimeText = new CBasicTextBox;
	m_pTimeText->CreateSub( this, "AUTOBOT_WINDOW_TIME_TEXT", UI_FLAG_DEFAULT );
	m_pTimeText->SetFont( pFont9 );
	m_pTimeText->SetTextAlign( TEXT_ALIGN_LEFT | TEXT_ALIGN_CENTER_Y );
	RegisterControl( m_pTimeText );

	CreateQBoxLockControls();

	// The previous A/S/D interval macro controls are removed as well.
	// Follow and the new five-point route macro live in the Premium child window.
	CreateSupplyControls();
	// Distinct native 40-pixel buttons keep both offline actions easy to find.
	const D3DCOLOR offlineBotColor=D3DCOLOR_XRGB(125,220,255);
	const D3DCOLOR offlineAfkColor=D3DCOLOR_XRGB(255,211,110);
	m_pOfflineBotButton = new CBotAccentTextButton(offlineBotColor);
	m_pOfflineBotButton->CreateSub(this,"BASIC_TEXT_BUTTON40",UI_FLAG_XSIZE,AUTOBOT_OFFLINE_BOT);
	m_pOfflineBotButton->CreateBaseButton("BASIC_TEXT_BUTTON40",CBasicTextButton::SIZE40,
		CBasicButton::CLICK_FLIP,"Offline Bot",_DEFAULT_FONT_SHADOW_FLAG,offlineBotColor);
	m_pOfflineBotButton->SetOneLineText("Offline Bot",offlineBotColor);
	RegisterControl(m_pOfflineBotButton);
	m_pOfflineAfkButton = new CBotAccentTextButton(offlineAfkColor);
	m_pOfflineAfkButton->CreateSub(this,"BASIC_TEXT_BUTTON40",UI_FLAG_XSIZE,AUTOBOT_OFFLINE_AFK);
	m_pOfflineAfkButton->CreateBaseButton("BASIC_TEXT_BUTTON40",CBasicTextButton::SIZE40,
		CBasicButton::CLICK_FLIP,"Offline AFK",_DEFAULT_FONT_SHADOW_FLAG,offlineAfkColor);
	m_pOfflineAfkButton->SetOneLineText("Offline AFK",offlineAfkColor);
	RegisterControl(m_pOfflineAfkButton);
	ArrangeControls();
	CreateMacroControls();

	UpdateSkillButtons();
	UpdateActionButtons();
	UpdateRangeDisplay();
	UpdateTimeDisplay();
	UpdateMacroDisplay();
	UpdateHotKeyButtons();
	UpdateQBoxComboText();
}

void CAutoBotWindow::CreateQBoxLockControls()
{
	CD3DFontPar* pFont9 = DxFontMan::GetInstance().LoadDxFont( _DEFAULT_FONT, 9, _DEFAULT_FONT_SHADOW_FLAG );

	m_pQBoxLockSection = new CBasicLineBox;
	m_pQBoxLockSection->CreateSub( this, "BASIC_LINE_BOX_OUTER", UI_FLAG_DEFAULT );
	m_pQBoxLockSection->CreateBaseBoxOuter( "AUTOBOT_WINDOW_QBOX_LOCK_LBOX" );
	RegisterControl( m_pQBoxLockSection );

	CBasicTextBox* pTitle = new CBasicTextBox;
	pTitle->CreateSub( this, "AUTOBOT_WINDOW_QBOX_LOCK_TITLE", UI_FLAG_DEFAULT );
	pTitle->SetFont( pFont9 );
	pTitle->SetTextAlign( TEXT_ALIGN_LEFT | TEXT_ALIGN_CENTER_Y );
	pTitle->SetOneLineText( "\xE0\xA1\xE7\xBA\xA1\xC5\xE8\xCD\xA7", AUTOBOT_COLOR_DEFAULT );
	pTitle->SetLocalPos(UIRECT(20,161,68,20));
	RegisterControl( pTitle );

	m_pQBoxLockComboBox = new CBasicComboBox;
	m_pQBoxLockComboBox->CreateSub( this, "BASIC_COMBOBOX", UI_FLAG_XSIZE, AUTOBOT_COMBO_QBOX_LOCK_OPEN );
	m_pQBoxLockComboBox->CreateBaseComboBox( "AUTOBOT_WINDOW_QBOX_LOCK_COMBO_OPEN" );
	RegisterControl( m_pQBoxLockComboBox );

	m_pQBoxLockComboBoxRollOver = new CBasicComboBoxRollOver;
	m_pQBoxLockComboBoxRollOver->CreateSub( this, "BASIC_COMBOBOX_ROLLOVER", UI_FLAG_XSIZE | UI_FLAG_YSIZE, AUTOBOT_COMBO_QBOX_LOCK_ROLLOVER );
	m_pQBoxLockComboBoxRollOver->CreateBaseComboBoxRollOver( "AUTOBOT_WINDOW_QBOX_LOCK_COMBO_ROLLOVER" );
	m_pQBoxLockComboBoxRollOver->SetVisibleSingle( FALSE );
	m_pQBoxLockComboBoxRollOver->ClearText();
	for ( int i = 0; i < AUTOBOT_QBOX_COUNT; ++i )
		m_pQBoxLockComboBoxRollOver->AddText( AUTOBOT_QBOX_ENTRIES[i].szLabel );
	RegisterControl( m_pQBoxLockComboBoxRollOver );
}

void CAutoBotWindow::CreateHotKeyControls() /*ufdev new bot system2026*/
{
	CD3DFontPar* pFont9 = DxFontMan::GetInstance().LoadDxFont( _DEFAULT_FONT, 9, _DEFAULT_FONT_SHADOW_FLAG );
	const int nAlignLeft = TEXT_ALIGN_LEFT | TEXT_ALIGN_CENTER_Y;

	m_pHotKeySection = new CBasicLineBox;
	m_pHotKeySection->CreateSub( this, "BASIC_LINE_BOX_OUTER", UI_FLAG_XSIZE | UI_FLAG_YSIZE );
	m_pHotKeySection->CreateBaseBoxOuter( "AUTOBOT_WINDOW_HOTKEY_LBOX" );
	RegisterControl( m_pHotKeySection );

	m_pHotKeyTitle = new CBasicTextBox;
	m_pHotKeyTitle->CreateSub( this, "AUTOBOT_WINDOW_HOTKEY_TITLE", UI_FLAG_DEFAULT );
	m_pHotKeyTitle->SetFont( pFont9 );
	m_pHotKeyTitle->SetTextAlign( nAlignLeft );
	m_pHotKeyTitle->SetOneLineText( "\xCD\xD1\xB5\xE2\xB9\xC1\xD1\xB5\xD4 A/S/D (\xC7\xD4\xB9\xD2\xB7\xD5)", NS_UITEXTCOLOR::PALEGREEN );
	RegisterControl( m_pHotKeyTitle );

	char szSeconds[16];
	sprintf( szSeconds, "%d", BOT_HOTKEY_SEC_DEFAULT );

	for ( int i = 0; i < BOT_HOTKEY_MAX; ++i )
	{
		m_pHotKeyToggle[i] = CreateFlipButton( (char*)AUTOBOT_HOTKEY_CHECK[i],
			(char*)AUTOBOT_HOTKEY_CHECK_FLIP[i], AUTOBOT_HOTKEY_TOGGLE_ID[i] );

		m_pHotKeyLabel[i] = new CBasicTextBox;
		m_pHotKeyLabel[i]->CreateSub( this, (char*)AUTOBOT_HOTKEY_LABEL[i], UI_FLAG_DEFAULT );
		m_pHotKeyLabel[i]->SetFont( pFont9 );
		m_pHotKeyLabel[i]->SetTextAlign( nAlignLeft );
		m_pHotKeyLabel[i]->SetOneLineText( (char*)AUTOBOT_HOTKEY_NAME[i], AUTOBOT_COLOR_DEFAULT );
		RegisterControl( m_pHotKeyLabel[i] );

		m_pHotKeyFrame[i] = new CBasicLineBox;
		m_pHotKeyFrame[i]->CreateSub( this, "BASIC_LINE_BOX_EDIT", UI_FLAG_XSIZE | UI_FLAG_YSIZE );
		m_pHotKeyFrame[i]->CreateBaseBoxEditBox( (char*)AUTOBOT_HOTKEY_FRAME[i] );
		RegisterControl( m_pHotKeyFrame[i] );

		m_pHotKeyEdit[i] = new CUIEditBoxMan;
		m_pHotKeyEdit[i]->CreateSub( this, (char*)AUTOBOT_HOTKEY_EDITMAN[i], UI_FLAG_DEFAULT, AUTOBOT_HOTKEY_EDITMAN_ID[i] );
		m_pHotKeyEdit[i]->CreateEditBox( AUTOBOT_HOTKEY_EDITBOX_ID[i], (char*)AUTOBOT_HOTKEY_EDIT[i],
			(char*)AUTOBOT_HOTKEY_CARET[i], TRUE, UINT_MAX, pFont9, 4 );
		RegisterControl( m_pHotKeyEdit[i] );
		m_pHotKeyEdit[i]->SetEditString( AUTOBOT_HOTKEY_EDITBOX_ID[i], szSeconds );
	}

	/* Compact mode: keep the first row as the shared A/S/D control. */
	if ( m_pHotKeyLabel[0] )
		m_pHotKeyLabel[0]->SetOneLineText( "", AUTOBOT_COLOR_DEFAULT );
	for ( int i = 1; i < BOT_HOTKEY_MAX; ++i )
	{
		if ( m_pHotKeyToggle[i] ) m_pHotKeyToggle[i]->SetVisibleSingle( FALSE );
		if ( m_pHotKeyLabel[i] )  m_pHotKeyLabel[i]->SetVisibleSingle( FALSE );
		if ( m_pHotKeyFrame[i] )  m_pHotKeyFrame[i]->SetVisibleSingle( FALSE );
		if ( m_pHotKeyEdit[i] )   m_pHotKeyEdit[i]->SetVisibleSingle( FALSE );
	}
}

namespace
{
	// Light, texture-independent backing; never drawn over the item icon.
	class CBotSupplyFrame : public CUIControl
	{
	public:
		virtual HRESULT Render( LPDIRECT3DDEVICEQ device )
		{
			if ( !IsVisible() ) return S_OK;
			const UIRECT& r=GetGlobalPos();
			BotVisuals::Box(device,r.left,r.top,r.sizeX,r.sizeY,D3DCOLOR_ARGB(210,155,225,220));
			BotVisuals::Box(device,r.left+1,r.top+1,r.sizeX-2,r.sizeY-2,D3DCOLOR_ARGB(170,70,95,105));
			return S_OK;
		}
	};

	void BotPlace( CUIControl* control, const UIRECT& rect )
	{
		if ( !control ) return;
		const UIRECT old = control->GetLocalPos();
		control->AlignSubControl(old,rect);
		control->SetLocalPos(rect);
	}
}

void CAutoBotWindow::ArrangeControls()
{
	BotPlace(m_pTimeBar,UIRECT(20,32,360,35));
	BotPlace(m_pTimeText,UIRECT(24,38,352,22));
	m_pTimeText->SetTextAlign(TEXT_ALIGN_CENTER_X|TEXT_ALIGN_CENTER_Y);

	BotPlace(m_pSkillSection,UIRECT(12,76,376,144));
	BotPlace(m_pSkillTitle,UIRECT(20,82,350,18));
	BotPlace(m_pFollowTitle,UIRECT(20,106,90,18));
	for ( int i=0; i<4; ++i )
	{
		BotPlace(m_pSkillToggleText[i],UIRECT(124+i*62,106,24,18));
		BotPlace(m_pSkillToggle[i],UIRECT(153+i*62,110,10,10));
	}
	BotPlace(m_pRangeLabel,UIRECT(20,132,40,18));
	BotPlace(m_pRangeBar,UIRECT(64,127,250,28));
	BotPlace(m_pRangeBarDummy,UIRECT(64,127,250,28));
	BotPlace(m_pRangeValue,UIRECT(326,132,50,18));
	// The hunt panel owns this row; an extra nested frame only adds clutter.
	m_pQBoxLockSection->SetVisibleSingle(FALSE);
	BotPlace(m_pQBoxLockComboBox,UIRECT(92,160,112,22));
	BotPlace(m_pQBoxLockComboBoxRollOver,UIRECT(92,182,112,58));
	BotPlace(m_pSkillButton,UIRECT(20,190,172,22));
	BotPlace(m_pPremiumButton,UIRECT(208,190,172,22));

	BotPlace(m_pPetFoodToggle,UIRECT(20,322,10,10));
	BotPlace(m_pPetFoodToggleText,UIRECT(36,318,152,18));
	BotPlace(m_pBuffToggle,UIRECT(216,322,10,10));
	BotPlace(m_pSupplyImage[0],UIRECT(77,345,35,35));
	BotPlace(m_pSupplyImage[1],UIRECT(273,345,35,35));
	BotPlace(m_pOfflineBotButton,UIRECT(20,450,172,40));
	BotPlace(m_pOfflineAfkButton,UIRECT(208,450,172,40));
	// Native text caches line wrapping; refresh only after the final button width.
	m_pOfflineBotButton->SetOneLineText("");
	m_pOfflineBotButton->SetOneLineText("Offline Bot",D3DCOLOR_XRGB(125,220,255));
	m_pOfflineAfkButton->SetOneLineText("");
	m_pOfflineAfkButton->SetOneLineText("Offline AFK",D3DCOLOR_XRGB(255,211,110));
}

void CAutoBotWindow::CreateSupplyControls()
{
	CD3DFontPar* font = DxFontMan::GetInstance().LoadDxFont(_DEFAULT_FONT,9,_DEFAULT_FONT_SHADOW_FLAG);
	CBasicLineBox* section = new CBasicLineBox;
	section->CreateSub(this,"BASIC_LINE_BOX_OUTER",UI_FLAG_XSIZE|UI_FLAG_YSIZE);
	section->CreateBaseBoxOuter("AUTOBOT_WINDOW_MACRO_LBOX");
	BotPlace(section,UIRECT(12,314,376,104));
	RegisterControl(section);
	// Register switches and icons after their backing panels.
	m_pPetFoodToggle = CreateFlipButton("AUTOBOT_WINDOW_BUTTON_F5","AUTOBOT_WINDOW_BUTTON_F5_F",AUTOBOT_BTN_F5);
	m_pPetFoodToggleText = new CBasicTextBox;
	m_pPetFoodToggleText->CreateSub(this,"AUTOBOT_WINDOW_BUTTON_F5_TEXT",UI_FLAG_DEFAULT);
	m_pPetFoodToggleText->SetFont(font);
	m_pPetFoodToggleText->SetTextAlign(TEXT_ALIGN_LEFT|TEXT_ALIGN_CENTER_Y);
	m_pPetFoodToggleText->SetOneLineText("\xE0\xB5\xD4\xC1\xCD\xD2\xCB\xD2\xC3\xCA\xD1\xB5\xC7\xEC",AUTOBOT_COLOR_DEFAULT);
	RegisterControl(m_pPetFoodToggleText);
	m_pBuffToggle = CreateFlipButton("AUTOBOT_WINDOW_BUTTON_F5","AUTOBOT_WINDOW_BUTTON_F5_F",AUTOBOT_BUFF_TOGGLE);

	m_pHotKeySection=new CBasicLineBox;
	m_pHotKeySection->CreateSub(this,"BASIC_LINE_BOX_OUTER",UI_FLAG_XSIZE|UI_FLAG_YSIZE);
	m_pHotKeySection->CreateBaseBoxOuter("AUTOBOT_WINDOW_HOTKEY_LBOX");
	BotPlace(m_pHotKeySection,UIRECT(12,230,376,74));
	RegisterControl(m_pHotKeySection);
	CBasicTextBox* potionTitle=new CBasicTextBox;
	potionTitle->CreateSub(this,"AUTOBOT_WINDOW_SKILL_TEXT");
	potionTitle->SetFont(font);
	potionTitle->SetLocalPos(UIRECT(20,236,360,18));
	potionTitle->SetOneLineText("\xBB\xD1\xEA\xC1\xC2\xD2\xCD\xD1\xB5\xE2\xB9\xC1\xD1\xB5\xD4\xA8\xD2\xA1\xAA\xE8\xCD\xA7\x20\x51\x20\x2F\x20\x57\x20\x2F\x20\x45",AUTOBOT_COLOR_ACTIVE);
	RegisterControl(potionTitle);
	for ( int action=0; action<2; ++action )
	{
		CBasicTextButton* button=new CBotAuraTextButton;
		button->CreateSub(this,"BASIC_TEXT_BUTTON22",UI_FLAG_XSIZE,AUTOBOT_POTION_TOGGLE+action);
		button->CreateBaseButton("BASIC_TEXT_BUTTON22",CBasicTextButton::SIZE22,
			action==0?CBasicButton::RADIO_FLIP:CBasicButton::CLICK_FLIP,action==0?"\xE0\xBB\xD4\xB4\xBB\xD1\xEA\xC1\xC2\xD2":"\xB5\xD1\xE9\xA7\xA4\xE8\xD2\xBB\xD1\xEA\xC1\xC2\xD2");
		BotPlace(button,UIRECT(20+action*188,268,172,22));
		RegisterControl(button);
		if ( action==0 ) m_pPotionToggle=button;
	}
	const char* labels[3] = { "\xE3\xAA\xE9\xBA\xD1\xB5\xC3\xBA\xD1\xBF\xCD\xD1\xB5\xE2\xB9\xC1\xD1\xB5\xD4", "\xC5\xD2\xA1\xE4\xCD\xE0\xB7\xC1\xA8\xD2\xA1\xA1\xC3\xD0\xE0\xBB\xEB\xD2\xE3\xCA\xE8\xAA\xE8\xCD\xA7\x20\x2F\x20\xA4\xC5\xD4\xA1\xA2\xC7\xD2\xE0\xCD\xD2\xCD\xCD\xA1", "\xCD\xD2\xCB\xD2\xC3\xE0\xC1\xD7\xE8\xCD\xCB\xD4\xC7\xE4\xC1\xE8\xE0\xA1\xD4\xB9\x20\x33\x30\x25\x20\x2F\x20\xE3\xAA\xE9\xBA\xD1\xBF\xE0\xC1\xD7\xE8\xCD\xCB\xC1\xB4\xCD\xD2\xC2\xD8" };
	const UIRECT positions[3] = { UIRECT(232,318,148,18),
		UIRECT(20,386,360,14), UIRECT(20,400,360,14) };
	for ( int i=0; i<3; ++i )
	{
		CBasicTextBox* text = new CBasicTextBox;
		text->CreateSub(this,"AUTOBOT_WINDOW_SKILL_TEXT");
		text->SetFont(font);
		text->SetTextAlign(TEXT_ALIGN_LEFT|TEXT_ALIGN_CENTER_Y);
		text->SetOneLineText(labels[i],i==0?AUTOBOT_COLOR_DEFAULT:NS_UITEXTCOLOR::LIGHTGREY);
		text->SetLocalPos(positions[i]);
		RegisterControl(text);
	}
	for ( int slot=0; slot<2; ++slot )
	{
		CUIControl* frame = new CBotSupplyFrame;
		frame->CreateSub(this,"AUTOPOTION_SLOT_LBOX",UI_FLAG_XSIZE|UI_FLAG_YSIZE);
		BotPlace(frame,UIRECT(74+slot*196,342,41,41));
		RegisterControl(frame);
		m_pSupplyImage[slot] = new CItemImage;
		m_pSupplyImage[slot]->CreateSub(this,"ITEM_IMAGE",UI_FLAG_DEFAULT,AUTOBOT_SUPPLY_PET+slot);
		m_pSupplyImage[slot]->CreateSubControl();
		m_pSupplyImage[slot]->CreateTextBoxDownRight();
		RegisterControl(m_pSupplyImage[slot]);
	}
	CBasicLineBox* offlineSection=new CBasicLineBox;
	offlineSection->CreateSub(this,"BASIC_LINE_BOX_OUTER",UI_FLAG_XSIZE|UI_FLAG_YSIZE);
	offlineSection->CreateBaseBoxOuter("AUTOBOT_WINDOW_HOTKEY_LBOX");
	BotPlace(offlineSection,UIRECT(12,428,376,66));
	RegisterControl(offlineSection);
	CBasicTextBox* offlineTitle=new CBasicTextBox;
	offlineTitle->CreateSub(this,"AUTOBOT_WINDOW_SKILL_TEXT");
	offlineTitle->SetFont(font);
	offlineTitle->SetOneLineText("\xE0\xC5\xE8\xB9\xB5\xE8\xCD\xE1\xBA\xBA\xCD\xCD\xBF\xE4\xC5\xB9\xEC",NS_UITEXTCOLOR::GOLD);
	offlineTitle->SetLocalPos(UIRECT(20,432,360,14));
	RegisterControl(offlineTitle);
}

void CAutoBotWindow::SelectSupplyItem( int index, BOOL clear )
{
	GLCharacter* character = GLGaeaClient::GetInstance().GetCharacter();
	if ( !character || index<0 || index>1 ) return;
	if ( index==0 && (m_bWaitingForItemMove || m_bWaitingForFeedComplete || m_bNeedHoldSlotCleanup) ) return;
	if ( clear )
	{
		m_sSupplyItem[index] = NATIVEID_NULL();
		if ( index==0 ) { m_bAutoFeedPet=FALSE; m_pPetFoodToggle->SetFlip(FALSE); }
		else { m_bAutoBuffCard=FALSE; m_pBuffToggle->SetFlip(FALSE); }
		m_pSupplyImage[index]->ResetItem();
		return;
	}
	SITEM* item = GLItemMan::GetInstance().GetItem(character->GET_HOLD_ITEM().sNativeID);
	if ( !item ) return;
	const EMITEM_TYPE type = item->sBasicOp.emItemType;
	const BOOL valid = index==0 ? type==ITEM_PET_FOOD :
		(type==ITEM_FOOD || type==ITEM_BUFFCARD_BA || type==ITEM_BUFFCARD_FULL || type==ITEM_BUFFCARD_NO_BA);
	if ( !valid )
	{
		CInnerInterface::GetInstance().PrintMsgText(NS_UITEXTCOLOR::DISABLE,"\xAA\xB9\xD4\xB4\xE4\xCD\xE0\xB7\xC1\xE4\xC1\xE8\xB5\xC3\xA7\xA1\xD1\xBA\xAA\xE8\xCD\xA7\xB7\xD5\xE8\xE0\xC5\xD7\xCD\xA1");
		return;
	}
	WORD x=0,y=0;
	if ( !character->m_cInventory.FindInsrtable(item->sBasicOp.wInvenSizeX,item->sBasicOp.wInvenSizeY,x,y) )
	{
		CInnerInterface::GetInstance().PrintMsgText(NS_UITEXTCOLOR::DISABLE,"\xA1\xC3\xD8\xB3\xD2\xE0\xC7\xE9\xB9\xAA\xE8\xCD\xA7\xC7\xE8\xD2\xA7\xE3\xB9\xA1\xC3\xD0\xE0\xBB\xEB\xD2\xA1\xE8\xCD\xB9\xE0\xC5\xD7\xCD\xA1\xE4\xCD\xE0\xB7\xC1");
		return;
	}
	m_sSupplyItem[index] = item->sBasicOp.sNativeID;
	character->ReqInvenTo(x,y); // reference selection; item remains in inventory
}

void CAutoBotWindow::UpdateSupplyItems( float elapsed )
{
	GLCharacter* character = GLGaeaClient::GetInstance().GetCharacter();
	if ( !character ) return;
	for ( int i=0; i<2; ++i )
	{
		SITEM* item = GLItemMan::GetInstance().GetItem(m_sSupplyItem[i]);
		if ( item )
		{
			// These are inventory references, not quick-use cooldown controls.
			// A native-ID cache can lock an icon before device initialization;
			// no cooldown overlay should obscure these reference slots either.
			if ( m_pSupplyImage[i]->GetItem()!=item->sBasicOp.sICONID ||
				m_pSupplyImage[i]->GetItemTextureName().Compare(item->GetInventoryFile())!=0 )
				m_pSupplyImage[i]->SetItem(item->sBasicOp.sICONID,item->GetInventoryFile());
			DWORD count=character->m_cInventory.CountTurnItem(m_sSupplyItem[i]);
			if ( character->GET_HOLD_ITEM().sNativeID==m_sSupplyItem[i] ) count+=character->GET_HOLD_ITEM().wTurnNum;
			CString amount; amount.Format("%lu",count);
			m_pSupplyImage[i]->SetTextDownRight(amount,NS_UITEXTCOLOR::WHITE);
			m_pSupplyImage[i]->SetDiffuse(count ? D3DCOLOR_XRGB(255,255,255) : D3DCOLOR_XRGB(100,100,100));
		}
		else m_pSupplyImage[i]->ResetItem();
	}
	if ( m_fBuffCardRetry>0 ) m_fBuffCardRetry -= elapsed;
	if ( !m_bAutoBuffCard || !character->IsBotAutomationActive() || !character->IsValidBody() ||
		character->VALID_HOLD_ITEM() || m_bWaitingForItemMove || m_bWaitingForFeedComplete || m_fBuffCardRetry>0 ) return;
	SINVENITEM* inventory = character->m_cInventory.FindItem(m_sSupplyItem[1]);
	if ( !inventory ) return;
	SITEM* item = GLItemMan::GetInstance().GetItem(m_sSupplyItem[1]);
	if ( !item || character->IsCoolTime(m_sSupplyItem[1]) ) return;
	const EMITEM_TYPE type = item->sBasicOp.emItemType;
	if ( type==ITEM_FOOD )
	{
		const SNATIVEID id=item->sSkillBookOp.sSkill_ID;
		if ( id==NATIVEID_NULL() || !GLSkillMan::GetInstance().GetData(id) )
		{
			m_bAutoBuffCard=FALSE;
			m_pBuffToggle->SetFlip(FALSE);
			CInnerInterface::GetInstance().PrintMsgText(NS_UITEXTCOLOR::DISABLE,"\xE4\xC1\xE8\xBE\xBA\xA2\xE9\xCD\xC1\xD9\xC5\xCA\xA1\xD4\xC5\xA2\xCD\xA7\xC2\xD2\xBA\xD1\xBF");
			return;
		}
		BOOL freeSlot=FALSE;
		for ( int effect=0; effect<FITEMFACT_SIZE; ++effect )
		{
			const SFITEMFACT& fact=character->m_sFITEMFACT[effect];
			if ( fact.sNATIVEID==id && fact.fAGE>0 ) return;
			if ( fact.bENABLE && (fact.sNATIVEID==NATIVEID_NULL() || fact.fAGE<=0) ) freeSlot=TRUE;
		}
		if ( !freeSlot ) return; // respect the native unlocked food-buff slots
		m_fBuffCardRetry=8.0f;
		character->ReqConsumeFood(inventory->wPosX,inventory->wPosY);
		return;
	}
	const int count = type==ITEM_BUFFCARD_BA ? 1 : type==ITEM_BUFFCARD_FULL ? MAX_NPC_SELFBUFF :
		type==ITEM_BUFFCARD_NO_BA ? MAX_NPC_SELFBUFF-1 : 0;
	BOOL due=FALSE, configured=FALSE;
	for ( int skill=0; skill<count; ++skill )
	{
		SNATIVEID id = type==ITEM_BUFFCARD_BA ? GLCONST_CHAR::m_sSelfBuffBAOnly.sidSkill :
			type==ITEM_BUFFCARD_FULL ? GLCONST_CHAR::m_sSelfBuffFull[skill].sidSkill : GLCONST_CHAR::m_sSelfBuffFullNoBA[skill].sidSkill;
		if ( id==NATIVEID_NULL() || !GLSkillMan::GetInstance().GetData(id) ) continue;
		configured=TRUE;
		BOOL active=FALSE;
		for ( int effect=0; effect<SKILLFACT_SIZE; ++effect )
			if ( character->m_sSKILLFACT[effect].sNATIVEID==id && character->m_sSKILLFACT[effect].fAGE>0 ) { active=TRUE; break; }
		if ( !active ) due=TRUE;
	}
	if ( !configured )
	{
		m_bAutoBuffCard=FALSE;
		m_pBuffToggle->SetFlip(FALSE);
		CInnerInterface::GetInstance().PrintMsgText(NS_UITEXTCOLOR::DISABLE,"\xBA\xD1\xB5\xC3\xBA\xD1\xBF\xE4\xC1\xE8\xBE\xBA\xA2\xE9\xCD\xC1\xD9\xC5 SELFBUFF \xE3\xB9 default.charclass");
		return;
	}
	if ( !due ) return;
	m_fBuffCardRetry=8.0f; // await authoritative inventory/effect updates
	if ( type==ITEM_BUFFCARD_BA ) character->ReqSelfBuffBAOnly(inventory->wPosX,inventory->wPosY);
	else if ( type==ITEM_BUFFCARD_FULL ) character->ReqSelfBuffFull(inventory->wPosX,inventory->wPosY);
	else if ( type==ITEM_BUFFCARD_NO_BA ) character->ReqSelfBuffFullNoBA(inventory->wPosX,inventory->wPosY);
}

void CAutoBotWindow::CreateMacroControls()
{
	CD3DFontPar* font=DxFontMan::GetInstance().LoadDxFont(_DEFAULT_FONT,9,_DEFAULT_FONT_SHADOW_FLAG);
	m_pPremiumWindow=new CAutoBotPremiumPanel(this);
	m_pPremiumWindow->CreateSub(this,"BASIC_WINDOW",UI_FLAG_DEFAULT,AUTOBOT_PREMIUM_WINDOW);
	m_pPremiumWindow->SetUseRender(FALSE);
	m_pPremiumWindow->CreateBaseWindowLightGray("BASIC_WINDOW","\xBE\xC3\xD5\xE0\xC1\xD5\xE8\xC2\xC1\xBA\xCD\xB7");
	// The window factory clears XSIZE/YSIZE. Restore them only while sizing the
	// chrome, otherwise AlignSubControl leaves the title/body at template size.
	const UIRECT frameTemplate=m_pPremiumWindow->GetLocalPos();
	const WORD frameFlags=m_pPremiumWindow->GetAlignFlag();
	m_pPremiumWindow->SetLocalPos(UIRECT(0,0,frameTemplate.sizeX,frameTemplate.sizeY));
	m_pPremiumWindow->SetAlignFlag(frameFlags|UI_FLAG_XSIZE|UI_FLAG_YSIZE);
	BotPlace(m_pPremiumWindow,UIRECT(0,0,330,390));
	m_pPremiumWindow->SetAlignFlag(frameFlags);
	m_pPremiumWindow->SetLocalPos(UIRECT(408,0,330,390));
	RegisterControl(m_pPremiumWindow);

	m_pPremiumTimeText=new CBasicTextBox;
	m_pPremiumTimeText->CreateSub(m_pPremiumWindow,"BASIC_WINDOW_TEXTBOX");
	m_pPremiumTimeText->SetFont(font);
	m_pPremiumTimeText->SetUseRender(FALSE);
	m_pPremiumTimeText->SetTextAlign(TEXT_ALIGN_CENTER_X|TEXT_ALIGN_CENTER_Y);
	BotPlace(m_pPremiumTimeText,UIRECT(16,30,298,25));
	m_pPremiumWindow->RegisterControl(m_pPremiumTimeText);

	CBasicTextBox* explanation=new CBasicTextBox;
	explanation->CreateSub(m_pPremiumWindow,"BASIC_WINDOW_TEXTBOX");
	explanation->SetFont(font);
	explanation->SetUseRender(FALSE);
	explanation->SetTextAlign(TEXT_ALIGN_CENTER_X|TEXT_ALIGN_CENTER_Y);
	BotPlace(explanation,UIRECT(16,57,298,20));
	explanation->SetOneLineText("\xE0\xC7\xC5\xD2\xB9\xD1\xBA\xB5\xE8\xCD\xE0\xB9\xD7\xE8\xCD\xA7 \xE1\xC1\xE9\xBB\xD4\xB4\xBA\xCD\xB7\xCB\xC3\xD7\xCD\xCD\xCD\xA1\xE0\xA1\xC1",NS_UITEXTCOLOR::PALEGREEN);
	m_pPremiumWindow->RegisterControl(explanation);

	m_pFollowButton=new CBotAuraTextButton;
	m_pFollowButton->CreateSub(m_pPremiumWindow,"BASIC_TEXT_BUTTON191",UI_FLAG_XSIZE,AUTOBOT_BTN_FOLLOW_TOGGLE);
	m_pFollowButton->CreateBaseButton("BASIC_TEXT_BUTTON191",CBasicTextButton::SIZE19_RECT,CBasicButton::RADIO_FLIP,
		"\xE0\xC3\xD4\xE8\xC1\xB5\xD4\xB4\xB5\xD2\xC1\xCB\xD1\xC7\xB5\xD5\xE9",_DEFAULT_FONT_SHADOW_FLAG);
	BotPlace(m_pFollowButton,UIRECT(20,82,290,24));
	m_pPremiumWindow->RegisterControl(m_pFollowButton);

	m_pMacroTitle=new CBasicTextBox;
	m_pMacroTitle->CreateSub(m_pPremiumWindow,"BASIC_WINDOW_TEXTBOX");
	m_pMacroTitle->SetFont(font);
	m_pMacroTitle->SetUseRender(FALSE);
	m_pMacroTitle->SetTextAlign(TEXT_ALIGN_LEFT|TEXT_ALIGN_CENTER_Y);
	BotPlace(m_pMacroTitle,UIRECT(20,114,290,20));
	m_pMacroTitle->SetOneLineText("\xC1\xD2\xE2\xA4\xC3\xE0\xB4\xD4\xB9\xC7\xB9 \xCA\xD9\xA7\xCA\xD8\xB4 5 \xA8\xD8\xB4",NS_UITEXTCOLOR::PALEGREEN);
	m_pPremiumWindow->RegisterControl(m_pMacroTitle);

	m_pMacroDurationValue=new CBasicTextBox;
	m_pMacroDurationValue->CreateSub(m_pPremiumWindow,"BASIC_WINDOW_TEXTBOX");
	m_pMacroDurationValue->SetFont(font);
	m_pMacroDurationValue->SetUseRender(FALSE);
	m_pMacroDurationValue->SetTextAlign(TEXT_ALIGN_LEFT|TEXT_ALIGN_CENTER_Y);
	BotPlace(m_pMacroDurationValue,UIRECT(20,138,211,22));
	m_pMacroDurationValue->SetOneLineText("\xE0\xC7\xC5\xD2\xB5\xD5\xA8\xD8\xB4\xCA\xD8\xB4\xB7\xE9\xD2\xC2 (\xC7\xD4\xB9\xD2\xB7\xD5)",AUTOBOT_COLOR_DEFAULT);
	m_pPremiumWindow->RegisterControl(m_pMacroDurationValue);

	m_pMacroDurationFrame=new CBasicLineBox;
	m_pMacroDurationFrame->CreateSub(m_pPremiumWindow,"BASIC_LINE_BOX_EDIT",UI_FLAG_XSIZE|UI_FLAG_YSIZE);
	m_pMacroDurationFrame->CreateBaseBoxEditBox("BASIC_LINE_BOX_EDIT");
	BotPlace(m_pMacroDurationFrame,UIRECT(240,138,70,22));
	m_pPremiumWindow->RegisterControl(m_pMacroDurationFrame);
	m_pMacroDurationEdit=new CUIEditBoxMan;
	m_pMacroDurationEdit->CreateSub(m_pPremiumWindow,"BASIC_WINDOW_TEXTBOX",UI_FLAG_DEFAULT,AUTOBOT_EDIT_MACRO_SECONDS);
	m_pMacroDurationEdit->SetUseRender(FALSE);
	BotPlace(m_pMacroDurationEdit,UIRECT(244,140,62,18));
	m_pMacroDurationEdit->CreateEditBox(AUTOBOT_EDIT_MACRO_SECONDS_BOX,"BASIC_WINDOW_TEXTBOX","MODAL_CARRAT",
		TRUE,UINT_MAX,font,4);
	CUIEditBox* edit=m_pMacroDurationEdit->GetEditBox(AUTOBOT_EDIT_MACRO_SECONDS_BOX);
	edit->SetUseRender(FALSE);
	edit->DoUSE_NUMBER(true);
	BotPlace(edit,UIRECT(0,0,62,18));
	m_pMacroDurationEdit->SetEditString(AUTOBOT_EDIT_MACRO_SECONDS_BOX,"60");
	m_pPremiumWindow->RegisterControl(m_pMacroDurationEdit);

	m_pMacroAddPointButton=new CBasicTextButton;
	m_pMacroAddPointButton->CreateSub(m_pPremiumWindow,"BASIC_TEXT_BUTTON191",UI_FLAG_XSIZE,AUTOBOT_BTN_MACRO_ADD_POINT);
	m_pMacroAddPointButton->CreateBaseButton("BASIC_TEXT_BUTTON191",CBasicTextButton::SIZE19_RECT,CBasicButton::CLICK_FLIP,
		"\xBA\xD1\xB9\xB7\xD6\xA1\xA8\xD8\xB4\xBB\xD1\xA8\xA8\xD8\xBA\xD1\xB9",_DEFAULT_FONT_SHADOW_FLAG);
	BotPlace(m_pMacroAddPointButton,UIRECT(20,168,180,23));
	m_pPremiumWindow->RegisterControl(m_pMacroAddPointButton);
	m_pMacroClearButton=new CBasicTextButton;
	m_pMacroClearButton->CreateSub(m_pPremiumWindow,"BASIC_TEXT_BUTTON191",UI_FLAG_XSIZE,AUTOBOT_BTN_MACRO_CLEAR);
	m_pMacroClearButton->CreateBaseButton("BASIC_TEXT_BUTTON191",CBasicTextButton::SIZE19_RECT,CBasicButton::CLICK_FLIP,
		"\xC5\xE9\xD2\xA7\xA8\xD8\xB4",_DEFAULT_FONT_SHADOW_FLAG);
	BotPlace(m_pMacroClearButton,UIRECT(210,168,100,23));
	m_pPremiumWindow->RegisterControl(m_pMacroClearButton);

	for(int i=0;i<BOT_MACRO_POINT_MAX;++i)
	{
		m_pMacroCommandText[i]=new CBasicTextBox;
		m_pMacroCommandText[i]->CreateSub(m_pPremiumWindow,"BASIC_WINDOW_TEXTBOX");
		m_pMacroCommandText[i]->SetFont(font);
		m_pMacroCommandText[i]->SetUseRender(FALSE);
		m_pMacroCommandText[i]->SetTextAlign(TEXT_ALIGN_LEFT|TEXT_ALIGN_CENTER_Y);
		BotPlace(m_pMacroCommandText[i],UIRECT(20,(float)(200+i*23),258,20));
		m_pPremiumWindow->RegisterControl(m_pMacroCommandText[i]);
		m_pMacroDeleteButtons[i]=new CBasicTextButton;
		m_pMacroDeleteButtons[i]->CreateSub(m_pPremiumWindow,"BASIC_TEXT_BUTTON191",UI_FLAG_XSIZE,AUTOBOT_BTN_MACRO_DELETE_0+i);
		m_pMacroDeleteButtons[i]->CreateBaseButton("BASIC_TEXT_BUTTON191",CBasicTextButton::SIZE19_RECT,CBasicButton::CLICK_FLIP,
			"X",_DEFAULT_FONT_SHADOW_FLAG);
		BotPlace(m_pMacroDeleteButtons[i],UIRECT(285,(float)(200+i*23),25,20));
		m_pPremiumWindow->RegisterControl(m_pMacroDeleteButtons[i]);
	}
	m_pMacroStatusText=new CBasicTextBox;
	m_pMacroStatusText->CreateSub(m_pPremiumWindow,"BASIC_WINDOW_TEXTBOX");
	m_pMacroStatusText->SetFont(font);
	m_pMacroStatusText->SetUseRender(FALSE);
	m_pMacroStatusText->SetTextAlign(TEXT_ALIGN_LEFT|TEXT_ALIGN_CENTER_Y);
	BotPlace(m_pMacroStatusText,UIRECT(20,316,145,20));
	m_pPremiumWindow->RegisterControl(m_pMacroStatusText);
	m_pMacroCoordValue=new CBasicTextBox;
	m_pMacroCoordValue->CreateSub(m_pPremiumWindow,"BASIC_WINDOW_TEXTBOX");
	m_pMacroCoordValue->SetFont(font);
	m_pMacroCoordValue->SetUseRender(FALSE);
	m_pMacroCoordValue->SetTextAlign(TEXT_ALIGN_RIGHT|TEXT_ALIGN_CENTER_Y);
	BotPlace(m_pMacroCoordValue,UIRECT(165,316,145,20));
	m_pPremiumWindow->RegisterControl(m_pMacroCoordValue);
	m_pMacroStartButton=new CBotAuraTextButton;
	m_pMacroStartButton->CreateSub(m_pPremiumWindow,"BASIC_TEXT_BUTTON191",UI_FLAG_XSIZE,AUTOBOT_BTN_MACRO_START);
	m_pMacroStartButton->CreateBaseButton("BASIC_TEXT_BUTTON191",CBasicTextButton::SIZE19_RECT,CBasicButton::RADIO_FLIP,
		"\xE0\xC3\xD4\xE8\xC1\xC1\xD2\xE2\xA4\xC3",_DEFAULT_FONT_SHADOW_FLAG);
	BotPlace(m_pMacroStartButton,UIRECT(20,346,290,25));
	m_pPremiumWindow->RegisterControl(m_pMacroStartButton);
	m_pPremiumWindow->SetVisibleSingle(FALSE);
}

void CAutoBotWindow::ClosePremiumWindow()
{
	if(m_pMacroDurationEdit) m_pMacroDurationEdit->EndEdit();
	if(m_pPremiumWindow) m_pPremiumWindow->SetVisibleSingle(FALSE);
}

void CAutoBotWindow::OpenPremiumWindow()
{
	if(!m_pPremiumWindow) return;
	const UIRECT parent=GetGlobalPos();
	const float width=DxViewPort::GetInstance().GetWidth(), height=DxViewPort::GetInstance().GetHeight();
	float x=parent.right+8;
	if(x+330>width) x=parent.left-338;
	if(x<0) x=0;
	float y=parent.top;
	if(y+390>height) y=height-390;
	if(y<0) y=0;
	BotPlace(m_pPremiumWindow,UIRECT(x-parent.left,y-parent.top,330,390));
	m_pPremiumWindow->SetGlobalPos(UIRECT(x,y,330,390));
	m_pPremiumWindow->SetVisibleSingle(TRUE);
	GLCharacter* character=GLGaeaClient::GetInstance().GetCharacter();
	if(character) character->ReqBotTimeQuery();
	UpdateMacroDisplay();
}

void CAutoBotWindow::TranslateUIMessage(UIGUID ControlID, DWORD dwMsg)
{
	switch ( ControlID )
	{
	case ET_CONTROL_TITLE:
	case ET_CONTROL_TITLE_F:
		if ( (dwMsg & UIMSG_LB_DUP) && CHECK_MOUSE_IN(dwMsg) )
			CInnerInterface::GetInstance().SetDefaultPosInterface( AUTOBOT_WINDOW );
		break;

	case ET_CONTROL_BUTTON:
		if ( CHECK_MOUSEIN_LBUPLIKE(dwMsg) )
			CInnerInterface::GetInstance().SetAutoBotWindowClose();
		break;

	case AUTOBOT_BTN_F1:
	case AUTOBOT_BTN_F2:
	case AUTOBOT_BTN_F3:
	case AUTOBOT_BTN_F4:
		if ( CHECK_MOUSEIN_LBUPLIKE(dwMsg) )
			ToggleSkillSlot( ControlID - AUTOBOT_BTN_F1 );
		break;

	case AUTOBOT_BTN_F5: /*ufdev auto feed pet*/
		if ( CHECK_MOUSEIN_LBUPLIKE(dwMsg) )
		{
			m_bAutoFeedPet = !m_bAutoFeedPet;
			if ( m_pPetFoodToggle )
				m_pPetFoodToggle->SetFlip( m_bAutoFeedPet );

			if ( m_bAutoFeedPet && !CheckPetFoodAvailable() )
			{
				CInnerInterface::GetInstance().PrintMsgText( NS_UITEXTCOLOR::DISABLE, "\xA4\xD8\xB3\xE4\xC1\xE8\xC1\xD5\xCD\xD2\xCB\xD2\xC3\xCA\xD1\xB5\xC7\xEC\xE0\xC5\xD5\xE9\xC2\xA7" );
				m_bAutoFeedPet = FALSE;
				if ( m_pPetFoodToggle )
					m_pPetFoodToggle->SetFlip( FALSE );
			}
		}
		break;

	case AUTOBOT_POTION_TOGGLE:
		if ( CHECK_MOUSEIN_LBUPLIKE(dwMsg) )
		{
			GLCharacter* character=GLGaeaClient::GetInstance().GetCharacter();
			if ( character ) character->ReqToggleRunAutoPots();
		}
		break;
	case AUTOBOT_POTION_SETTINGS:
		if ( CHECK_MOUSEIN_LBUPLIKE(dwMsg) ) CInnerInterface::GetInstance().ShowGroupFocus(AUTOMATIC_POTION_WINDOW);
		break;
	case AUTOBOT_BUFF_TOGGLE:
		if ( CHECK_MOUSEIN_LBUPLIKE(dwMsg) )
		{
			m_bAutoBuffCard = !m_bAutoBuffCard && m_sSupplyItem[1] != NATIVEID_NULL();
			m_pBuffToggle->SetFlip(m_bAutoBuffCard);
		}
		break;
	case AUTOBOT_SUPPLY_PET:
	case AUTOBOT_SUPPLY_BUFF:
		if ( CHECK_MOUSE_IN(dwMsg) )
		{
			const int index = ControlID - AUTOBOT_SUPPLY_PET;
			if ( dwMsg & UIMSG_LB_UP ) SelectSupplyItem(index,FALSE);
			if ( dwMsg & UIMSG_RB_UP ) SelectSupplyItem(index,TRUE);
		}
		break;
	case AUTOBOT_BTN_SKILL_TOGGLE:
		if ( CHECK_MOUSEIN_LBUPLIKE(dwMsg) )
			ToggleAutoSkill();
		break;

	case AUTOBOT_BTN_FOLLOW_TOGGLE:
		if ( CHECK_MOUSEIN_LBUPLIKE(dwMsg) )
			ToggleAutoFollow();
		break;

	case AUTOBOT_PREMIUM_OPEN:
		if ( CHECK_MOUSEIN_LBUPLIKE(dwMsg) ) OpenPremiumWindow();
		break;

	case AUTOBOT_OFFLINE_BOT:
	case AUTOBOT_OFFLINE_AFK:
		if ( CHECK_MOUSEIN_LBUPLIKE(dwMsg) )
		{
			const BOOL bBot = ControlID == AUTOBOT_OFFLINE_BOT;
			const CString strQuestion = bBot ?
				"\xC2\xD7\xB9\xC2\xD1\xB9\xE0\xBB\xD4\xB4\x20" "Offline Bot"
				"\x20\xCB\xC3\xD7\xCD\xE4\xC1\xE8\x3F\n"
				"\xE0\xA1\xC1\xA8\xD0\xAB\xE8\xCD\xB9\xB7\xD1\xB9\xB7\xD5\x20\xE1\xC5\xD0\xBB\xD4\xB4\xE0\xC1\xD7\xE8\xCD\xE0\xAB\xD4\xC3\xEC\xBF\xE0\xC7\xCD\xC3\xEC\xBA\xD1\xB9\xB7\xD6\xA1\xCA\xD3\xE0\xC3\xE7\xA8" :
				"\xC2\xD7\xB9\xC2\xD1\xB9\xE0\xBB\xD4\xB4\x20" "Offline AFK"
				"\x20\xCB\xC3\xD7\xCD\xE4\xC1\xE8\x3F\n"
				"\xE0\xA1\xC1\xA8\xD0\xAB\xE8\xCD\xB9\xB7\xD1\xB9\xB7\xD5\x20\xE1\xC5\xD0\xBB\xD4\xB4\xE0\xC1\xD7\xE8\xCD\xE0\xAB\xD4\xC3\xEC\xBF\xE0\xC7\xCD\xC3\xEC\xBA\xD1\xB9\xB7\xD6\xA1\xCA\xD3\xE0\xC3\xE7\xA8";
			DoModal(strQuestion, MODAL_QUESTION, OKCANCEL,
				bBot ? MODAL_OFFLINE_BOT : MODAL_OFFLINE_AFK);
		}
		break;

	case AUTOBOT_BTN_RANGE_BAR:
		if ( CHECK_MOUSE_IN(dwMsg) )
		{
			if ( CHECK_LB_DOWN_LIKE(dwMsg) )		m_pRangeBar->SetExclusiveControl();
			else if ( CHECK_LB_UP_LIKE(dwMsg) )	m_pRangeBar->ResetExclusiveControl();
		}
		else if ( CHECK_LB_UP_LIKE(dwMsg) )
		{
			m_pRangeBar->ResetExclusiveControl();
		}

		m_nSkillRange = int( nCONTROLRANGE * m_pRangeBar->GetPercent() );
		if ( m_nSkillRange < BOT_RANGE_MIN )	m_nSkillRange = BOT_RANGE_MIN;
		if ( m_nSkillRange > BOT_RANGE_MAX )	m_nSkillRange = BOT_RANGE_MAX;
		UpdateRangeDisplay();
		if ( m_bAutoSkill )	ApplyConfig();
		break;

	case AUTOBOT_BTN_MACRO_ADD_POINT:
		if ( CHECK_MOUSEIN_LBUPLIKE(dwMsg) )
			AddMacroPoint();
		break;

	case AUTOBOT_BTN_HOTKEY_A:
	case AUTOBOT_BTN_HOTKEY_S:
	case AUTOBOT_BTN_HOTKEY_D:
		if ( CHECK_MOUSEIN_LBUPLIKE(dwMsg) )
			ToggleHotKey( ControlID - AUTOBOT_BTN_HOTKEY_A );
		break;

	case AUTOBOT_BTN_MACRO_START:
		if ( CHECK_MOUSEIN_LBUPLIKE(dwMsg) )
			ToggleAutoMacro();
		break;

	case AUTOBOT_BTN_MACRO_CLEAR:
		if ( CHECK_MOUSEIN_LBUPLIKE(dwMsg) )
			ClearMacroPoints();
		break;

	default:
		if ( ControlID >= AUTOBOT_BTN_MACRO_DELETE_0 && ControlID <= AUTOBOT_BTN_MACRO_DELETE_9 )
		{
			if ( CHECK_MOUSEIN_LBUPLIKE(dwMsg) )
				RemoveMacroPoint( ControlID - AUTOBOT_BTN_MACRO_DELETE_0 );
		}
		else if ( ControlID == AUTOBOT_COMBO_QBOX_LOCK_OPEN )
		{
			if ( dwMsg & UI_MSG_COMBOBOX_ROLLOVER )
			{
				if ( m_pQBoxLockComboBoxRollOver )
				{
					m_pQBoxLockComboBoxRollOver->SetVisibleSingle( TRUE );
					m_pQBoxLockComboBoxRollOver->SetScrollPercent( 0.0f );
					m_RollOverID = AUTOBOT_COMBO_QBOX_LOCK_ROLLOVER;
					m_bFirstLBUP = TRUE;
				}
			}
		}
		else if ( ControlID == AUTOBOT_COMBO_QBOX_LOCK_ROLLOVER )
		{
			if ( dwMsg & UI_MSG_COMBOBOX_ROLLOVER_SCROLL )
			{
				DWORD dwMsgEx = GetMessageEx();
				dwMsgEx &= ~UI_MSG_COMBOBOX_ROLLOVER_SCROLL;
				ResetMessageEx();
				AddMessageEx( dwMsgEx );
				break;
			}

			if ( CHECK_MOUSEIN_LBUPLIKE(dwMsg) && m_pQBoxLockComboBoxRollOver )
			{
				const int nIndex = m_pQBoxLockComboBoxRollOver->GetSelectIndex();
				if ( nIndex >= 0 && nIndex < AUTOBOT_QBOX_COUNT )
					SelectQBoxType( nIndex );
				m_RollOverID = NO_ID;
				m_pQBoxLockComboBoxRollOver->SetVisibleSingle( FALSE );
			}
		}
		break;
	}

	CUIWindowEx::TranslateUIMessage( ControlID, dwMsg );

	if ( ControlID == AUTOBOT_EDIT_MACRO_SECONDS )
	{
		if ( !CHECK_MOUSE_IN(dwMsg) && (dwMsg & UIMSG_LB_DOWN) && m_pMacroDurationEdit )
			m_pMacroDurationEdit->EndEdit();
	}

	/*ufdev new bot system2026 - commit a new interval once the edit box loses focus */
	for ( int nHotKey = 0; nHotKey < BOT_HOTKEY_MAX; ++nHotKey )
	{
		if ( ControlID != AUTOBOT_HOTKEY_EDITMAN_ID[nHotKey] )	continue;
		if ( CHECK_MOUSE_IN(dwMsg) )							continue;
		if ( !(dwMsg & UIMSG_LB_DOWN) )							continue;
		if ( !m_pHotKeyEdit[nHotKey] )							continue;

		m_pHotKeyEdit[nHotKey]->EndEdit();
		SyncHotKeySeconds();
	}
}

void CAutoBotWindow::Update(int x, int y, BYTE LB, BYTE MB, BYTE RB, int nScroll, float fElapsedTime, BOOL bFirstControl)
{
	if ( m_RollOverID == NO_ID )
	{
		CUIWindowEx::Update( x, y, LB, MB, RB, nScroll, fElapsedTime, bFirstControl );
	}
	else
	{
		ResetMessageEx();
		CUIControl::Update( x, y, LB, MB, RB, nScroll, fElapsedTime, bFirstControl );

		CUIControl* pControl = m_ControlContainer.FindControl( m_RollOverID );
		if ( !pControl )
		{
			m_RollOverID = NO_ID;
			return;
		}

		pControl->Update( x, y, LB, MB, RB, nScroll, fElapsedTime, bFirstControl );

		DWORD dwControlMsg = pControl->GetMessageEx();
		if ( dwControlMsg ) TranslateUIMessage( m_RollOverID, dwControlMsg );

		if ( !(dwControlMsg & UI_MSG_COMBOBOX_ROLLOVER_SCROLL) )
		{
			DWORD dwMsg = GetMessageEx();
			if ( dwMsg & UIMSG_LB_UP )
			{
				if ( !m_bFirstLBUP )
				{
					m_RollOverID = NO_ID;
					pControl->SetVisibleSingle( FALSE );
				}
				m_bFirstLBUP = FALSE;
			}
		}
	}

	if ( bFirstControl && m_pRangeBar && m_pRangeBar->IsExclusiveSelfControl() )
	{
		const float fSize = m_pRangeBar->GetGlobalPos().sizeX;
		const float fPos = float(x) - m_pRangeBar->GetGlobalPos().left;
		float fPercent = ( fSize > 0.0f ) ? ( fPos / fSize ) : 0.0f;
		if ( fPercent < 0.0f ) fPercent = 0.0f;
		else if ( fPercent > 1.0f ) fPercent = 1.0f;

		m_pRangeBar->SetPercent( fPercent );
		m_nSkillRange = int( nCONTROLRANGE * fPercent );
		if ( m_nSkillRange < BOT_RANGE_MIN )	m_nSkillRange = BOT_RANGE_MIN;
		if ( m_nSkillRange > BOT_RANGE_MAX )	m_nSkillRange = BOT_RANGE_MAX;
		UpdateRangeDisplay();
		if ( m_bAutoSkill )	ApplyConfig();
	}

	GLCharacter* pRuntimeChar = GLGaeaClient::GetInstance().GetCharacter();
	if ( pRuntimeChar )
	{
		m_bAutoSkill = pRuntimeChar->GetBotSystem().m_Skill.m_bActive &&
			!pRuntimeChar->GetBotSystem().m_Macro.m_bActive && !pRuntimeChar->IsAutoQuestSkillOwned();
		m_bAutoFollow = pRuntimeChar->GetBotSystem().m_Follow.m_bActive;
		m_bAutoMacro = pRuntimeChar->GetBotSystem().m_Macro.m_bActive;
		UpdateActionButtons();
		if ( m_pPotionToggle )
		{
			m_pPotionToggle->SetFlip(pRuntimeChar->IsAutoPotionRunning());
			m_pPotionToggle->SetOneLineText(pRuntimeChar->IsAutoPotionRunning()?"\xBB\xD4\xB4\xBB\xD1\xEA\xC1\xC2\xD2":"\xE0\xBB\xD4\xB4\xBB\xD1\xEA\xC1\xC2\xD2");
		}
	}
	UpdateAutoFeedPet( fElapsedTime ); /*ufdev auto feed pet*/
	UpdateSupplyItems( fElapsedTime );
	UpdateTimeDisplay();
	if ( m_pPremiumWindow && m_pPremiumWindow->IsVisible() ) UpdateMacroDisplay();
}

void CAutoBotWindow::SetVisibleSingle(BOOL bVisible)
{
	CUIWindowEx::SetVisibleSingle( bVisible );
	if ( bVisible )
	{
		LoadFromCharacter();
		GLCharacter* pChar = GLGaeaClient::GetInstance().GetCharacter();
		if ( pChar ) pChar->ReqBotTimeQuery();
	}
	else
	{
		ClosePremiumWindow();
		SyncHotKeySeconds();
	}
}

void CAutoBotWindow::ToggleSkillSlot(int nIndex)
{
	if ( nIndex < 0 || nIndex >= BOT_SKILL_SLOT_MAX )	return;

	m_bUseSlot[nIndex] = !m_bUseSlot[nIndex];
	UpdateSkillButtons();

	BOOL bAnySlot = FALSE;
	for ( int i = 0; i < BOT_SKILL_SLOT_MAX; ++i )
	{
		if ( m_bUseSlot[i] ) { bAnySlot = TRUE; break; }
	}

	if ( !bAnySlot && (m_bAutoSkill || m_bAutoMacro) )
	{
		m_bAutoSkill = FALSE;
		m_bAutoMacro = FALSE;
		UpdateActionButtons();
		ApplyConfig();
		CInnerInterface::GetInstance().PrintMsgText( NS_UITEXTCOLOR::DISABLE, "\xA1\xC3\xD8\xB3\xD2\xE0\xC5\xD7\xCD\xA1\xAA\xE8\xCD\xA7\xCA\xA1\xD4\xC5\xCD\xC2\xE8\xD2\xA7\xB9\xE9\xCD\xC2\xCB\xB9\xD6\xE8\xA7\xE1\xB6\xBA F1-F4" );
	}
	else if ( m_bAutoSkill || m_bAutoMacro )
	{
		ApplyConfig();
	}
}

void CAutoBotWindow::ToggleAutoSkill()
{
	GLCharacter* pChar = GLGaeaClient::GetInstance().GetCharacter();
	if ( !pChar ) return;

	if ( !m_bAutoSkill )
	{
		BOOL bAnySlot = FALSE;
		for ( int i = 0; i < BOT_SKILL_SLOT_MAX; ++i )
		{
			if ( m_bUseSlot[i] ) { bAnySlot = TRUE; break; }
		}
		if ( !bAnySlot )
		{
			CInnerInterface::GetInstance().PrintMsgText( NS_UITEXTCOLOR::DISABLE, "\xA1\xC3\xD8\xB3\xD2\xE0\xC5\xD7\xCD\xA1\xAA\xE8\xCD\xA7\xCA\xA1\xD4\xC5\xCD\xC2\xE8\xD2\xA7\xB9\xE9\xCD\xC2\xCB\xB9\xD6\xE8\xA7\xE1\xB6\xBA F1-F4" );
			return;
		}
	}

	m_bAutoSkill = !m_bAutoSkill;
	if ( m_bAutoSkill ) m_bAutoMacro = FALSE;
	UpdateActionButtons();
	ApplyConfig();
}

void CAutoBotWindow::ToggleAutoFollow()
{
	GLCharacter* pChar = GLGaeaClient::GetInstance().GetCharacter();
	if ( !pChar ) return;

	if ( !m_bAutoFollow )
	{
		if ( !pChar->GetPremiumBotTimeRemaining() )
		{
			CInnerInterface::GetInstance().PrintMsgText(NS_UITEXTCOLOR::DISABLE,"\xA1\xC3\xD8\xB3\xD2\xE3\xAA\xE9\xBA\xD1\xB5\xC3\xBE\xC3\xD5\xE0\xC1\xD5\xE8\xC2\xC1\xBA\xCD\xB7\xA1\xE8\xCD\xB9");
			return;
		}
		GLPARTY_CLIENT* pLeader = GLPartyClient::GetInstance().GetMaster();
		if ( !pLeader )
		{
			CInnerInterface::GetInstance().PrintMsgText( NS_UITEXTCOLOR::DISABLE, "\xA4\xD8\xB3\xB5\xE9\xCD\xA7\xCD\xC2\xD9\xE8\xE3\xB9\xBB\xD2\xC3\xEC\xB5\xD5\xE9\xA1\xE8\xCD\xB9 \xA8\xD6\xA7\xA8\xD0\xB5\xD4\xB4\xB5\xD2\xC1\xCB\xD1\xC7\xCB\xB9\xE9\xD2\xBB\xD2\xC3\xEC\xB5\xD5\xE9\xE4\xB4\xE9" );
			return;
		}
		if ( pLeader->ISONESELF() )
		{
			CInnerInterface::GetInstance().PrintMsgText( NS_UITEXTCOLOR::DISABLE, "\xA4\xD8\xB3\xE0\xBB\xE7\xB9\xCB\xD1\xC7\xCB\xB9\xE9\xD2\xBB\xD2\xC3\xEC\xB5\xD5\xE9 \xE4\xC1\xE8\xCA\xD2\xC1\xD2\xC3\xB6\xB5\xD4\xB4\xB5\xD2\xC1\xB5\xD1\xC7\xE0\xCD\xA7\xE4\xB4\xE9" );
			return;
		}
	}

	const BOOL bStartFollow = !m_bAutoFollow;
	if ( bStartFollow )
	{
		/* Follow and Macro own movement independently and cannot run together. */
		m_bAutoMacro = FALSE;
		if ( pChar->IsAutoQuestActive() ) pChar->StopAutoQuest();
	}
	m_bAutoFollow = bStartFollow;
	UpdateActionButtons();
	UpdateMacroDisplay();
	ApplyConfig();
}

void CAutoBotWindow::ToggleAutoMacro()
{
	GLCharacter* pChar = GLGaeaClient::GetInstance().GetCharacter();
	if ( !pChar ) return;

	if ( !m_bAutoMacro )
	{
		if ( !pChar->GetPremiumBotTimeRemaining() )
		{
			CInnerInterface::GetInstance().PrintMsgText(NS_UITEXTCOLOR::DISABLE,"\xA1\xC3\xD8\xB3\xD2\xE3\xAA\xE9\xBA\xD1\xB5\xC3\xBE\xC3\xD5\xE0\xC1\xD5\xE8\xC2\xC1\xBA\xCD\xB7\xA1\xE8\xCD\xB9");
			return;
		}
		BOOL selected=FALSE;
		for(int i=0;i<BOT_SKILL_SLOT_MAX;++i) if(m_bUseSlot[i]) selected=TRUE;
		if(!selected)
		{
			CInnerInterface::GetInstance().PrintMsgText(NS_UITEXTCOLOR::DISABLE,
				"\xA1\xC3\xD8\xB3\xD2\xE0\xC5\xD7\xCD\xA1\xE1\xB6\xBA\xCA\xA1\xD4\xC5 F1-F4 \xCA\xD3\xCB\xC3\xD1\xBA\xB5\xD5\xB7\xD5\xE8\xA8\xD8\xB4\xCA\xD8\xB4\xB7\xE9\xD2\xC2");
			return;
		}
		if ( m_vecMacroSteps.empty() )
		{
			CInnerInterface::GetInstance().PrintMsgText( NS_UITEXTCOLOR::DISABLE, "\xA1\xC3\xD8\xB3\xD2\xBA\xD1\xB9\xB7\xD6\xA1\xA1\xD2\xC3\xB5\xD1\xE9\xA7\xA4\xE8\xD2\xC3\xD2\xC2\xA1\xD2\xC3\xC1\xD2\xE2\xA4\xC3\xA1\xE8\xCD\xB9" );
			return;
		}
	}

	const BOOL bStartMacro = !m_bAutoMacro;
	if ( bStartMacro )
	{
		/* Macro owns movement and enables combat only at the last point. */
		m_bAutoSkill = FALSE;
		m_bAutoFollow = FALSE;
		if ( pChar->IsAutoQuestActive() ) pChar->StopAutoQuest();
	}
	m_bAutoMacro = bStartMacro;
	UpdateActionButtons();
	UpdateMacroDisplay();
	ApplyConfig();
}

void CAutoBotWindow::SelectQBoxType(int nComboIndex)
{
	m_nQBoxComboIndex = nComboIndex;
	UpdateQBoxComboText();

	/*ufdev new bot system2026 - only apply runtime when bot features are already active */
	if ( m_bAutoSkill || m_bAutoFollow || m_bAutoMacro )
		ApplyConfig();
}

void CAutoBotWindow::UpdateSkillButtons()
{
	for ( int i = 0; i < BOT_SKILL_SLOT_MAX; ++i )
	{
		if ( m_pSkillToggle[i] )
			m_pSkillToggle[i]->SetFlip( m_bUseSlot[i] );
	}
}

void CAutoBotWindow::UpdateActionButtons()
{
	if(m_pPremiumButton) m_pPremiumButton->SetFlip(m_bAutoFollow || m_bAutoMacro);
	if ( m_pSkillButton )
	{
		m_pSkillButton->SetFlip( m_bAutoSkill );
		m_pSkillButton->SetOneLineText( m_bAutoSkill ? "\xCB\xC2\xD8\xB4\xBA\xCD\xB7 " : "\xE0\xC3\xD4\xE8\xC1\xBA\xCD\xB7",
			m_bAutoSkill ? AUTOBOT_COLOR_ACTIVE : AUTOBOT_COLOR_DEFAULT );
	}

	if ( m_pFollowButton )
	{
		m_pFollowButton->SetFlip( m_bAutoFollow );
		m_pFollowButton->SetOneLineText( m_bAutoFollow ? "\xCB\xC2\xD8\xB4\xB5\xD4\xB4\xB5\xD2\xC1" : "\xE0\xC3\xD4\xE8\xC1\xB5\xD4\xB4\xB5\xD2\xC1",
			m_bAutoFollow ? AUTOBOT_COLOR_ACTIVE : AUTOBOT_COLOR_DEFAULT );
	}

	if ( m_pMacroStartButton )
	{
		m_pMacroStartButton->SetFlip( m_bAutoMacro );
		m_pMacroStartButton->SetOneLineText( m_bAutoMacro ? "\xCB\xC2\xD8\xB4\xC1\xD2\xE2\xA4\xC3 " : "\xE0\xC3\xD4\xE8\xC1\xC1\xD2\xE2\xA4\xC3",
			m_bAutoMacro ? AUTOBOT_COLOR_ACTIVE : AUTOBOT_COLOR_DEFAULT );
	}
}

void CAutoBotWindow::UpdateRangeDisplay()
{
	if ( m_pRangeValue )
	{
		CString strRange;
		strRange.Format( "%d", m_nSkillRange );
		m_pRangeValue->SetOneLineText( strRange, AUTOBOT_COLOR_DEFAULT );
	}
}

void CAutoBotWindow::UpdateTimeDisplay()
{
	GLCharacter* pChar = GLGaeaClient::GetInstance().GetCharacter();
	if ( !pChar || !pChar->IsBotTimeQueryLoaded() || !pChar->IsBotTimeQueryOK() )
	{
		if ( m_pTimeBar ) m_pTimeBar->SetPercent( 0.0f );
		if ( m_pTimeText )
		{
			m_pTimeText->SetOneLineText(
				pChar && pChar->IsBotTimeQueryLoaded() ?
				"\xE2\xCB\xC5\xB4\xE0\xC7\xC5\xD2\xBF\xC3\xD5\xE4\xC1\xE8\xCA\xD3\xE0\xC3\xE7\xA8" :
				"\xA1\xD3\xC5\xD1\xA7\xB5\xC3\xC7\xA8\xCA\xCD\xBA\xE0\xC7\xC5\xD2\xBF\xC3\xD5\x2E\x2E\x2E",
				NS_UITEXTCOLOR::DISABLE );
		}
		return;
	}
	const DWORD dwRemaining = pChar ? pChar->GetBotTimeRemaining() : 0;
	float fPercent = (float)dwRemaining / (float)BOT_DAILY_FREE_SECONDS;
	if ( fPercent < 0.0f ) fPercent = 0.0f;
	if ( fPercent > 1.0f ) fPercent = 1.0f;
	if ( m_pTimeBar ) m_pTimeBar->SetPercent( fPercent );

	if ( m_pTimeText )
	{
		const DWORD dwHours = dwRemaining / 3600;
		const DWORD dwMinutes = ( dwRemaining % 3600 ) / 60;
		CString strTime;
		strTime.Format( "\xE0\xCB\xC5\xD7\xCD %lu \xAA\xD1\xE8\xC7\xE2\xC1\xA7 %02lu \xB9\xD2\xB7\xD5  (%.0f%%)", dwHours, dwMinutes, fPercent*100.0f );
		m_pTimeText->SetOneLineText( strTime, dwRemaining ? NS_UITEXTCOLOR::WHITESMOKE : NS_UITEXTCOLOR::DISABLE );
	}
}

void CAutoBotWindow::UpdateMacroDisplay()
{
	GLCharacter* character=GLGaeaClient::GetInstance().GetCharacter();
	const DWORD remaining=character ? character->GetPremiumBotTimeRemaining() : 0;
	if(m_pPremiumTimeText)
	{
		CString timeText;
		timeText.Format("\xBE\xC3\xD5\xE0\xC1\xD5\xE8\xC2\xC1\xE0\xCB\xC5\xD7\xCD %lu \xAA\xD1\xE8\xC7\xE2\xC1\xA7 %02lu \xB9\xD2\xB7\xD5 %02lu \xC7\xD4\xB9\xD2\xB7\xD5",
			remaining/3600,(remaining%3600)/60,remaining%60);
		m_pPremiumTimeText->SetOneLineText(remaining ? (const char*)timeText :
			"\xC2\xD1\xA7\xE4\xC1\xE8\xC1\xD5\xE0\xC7\xC5\xD2\xBE\xC3\xD5\xE0\xC1\xD5\xE8\xC2\xC1 \xE3\xAA\xE9\xBA\xD1\xB5\xC3\xE0\xBE\xD7\xE8\xCD\xBB\xC5\xB4\xC5\xE7\xCD\xA1",
			remaining ? AUTOBOT_COLOR_ACTIVE : NS_UITEXTCOLOR::DISABLE);
	}
	for ( int i = 0; i < BOT_MACRO_POINT_MAX; ++i )
	{
		if ( !m_pMacroCommandText[i] ) continue;

		if ( i < (int)m_vecMacroSteps.size() )
		{
			CString strLine;
			strLine.Format( "\xA8\xD8\xB4 %d  X%.0f Z%.0f  %s",
				i+1,
				m_vecMacroSteps[i].vTargetPos.x,
				m_vecMacroSteps[i].vTargetPos.z,
				i+1==(int)m_vecMacroSteps.size() ? "\xB5\xD5\xB7\xD5\xE8\xB9\xD5\xE8" : "\xE0\xB4\xD4\xB9\xBC\xE8\xD2\xB9" );
			m_pMacroCommandText[i]->SetOneLineText( strLine, AUTOBOT_COLOR_DEFAULT );
		}
		else
		{
			m_pMacroCommandText[i]->SetOneLineText( "", AUTOBOT_COLOR_DEFAULT );
		}

		if ( m_pMacroDeleteButtons[i] )
			m_pMacroDeleteButtons[i]->SetVisibleSingle( i < (int)m_vecMacroSteps.size() );
	}

	if ( m_pMacroStatusText )
	{
		CString strStatus;
		strStatus.Format( "\xA8\xD3\xB9\xC7\xB9\xA8\xD8\xB4 (%d/%d)", (int)m_vecMacroSteps.size(), BOT_MACRO_POINT_MAX );
		m_pMacroStatusText->SetOneLineText( strStatus, AUTOBOT_COLOR_DEFAULT );
	}

	if ( m_pMacroCoordValue )
	{
		GLCharacter* pChar = GLGaeaClient::GetInstance().GetCharacter();
		if ( pChar )
		{
			D3DXVECTOR3 vPos = pChar->GetPosition();
			CString strCoord;
			strCoord.Format( "\xB5\xD3\xE1\xCB\xB9\xE8\xA7 X%.0f Z%.0f", vPos.x, vPos.z );
			m_pMacroCoordValue->SetOneLineText( strCoord, AUTOBOT_COLOR_DEFAULT );
		}
	}
}

void CAutoBotWindow::UpdateHotKeyButtons() /*ufdev new bot system2026*/
{
	for ( int i = 0; i < BOT_HOTKEY_MAX; ++i )
	{
		if ( m_pHotKeyToggle[i] )
			m_pHotKeyToggle[i]->SetFlip( m_bHotKeyActive[i] );

		if ( m_pHotKeyLabel[i] )
			m_pHotKeyLabel[i]->SetOneLineText( i == 0 ? "" : (char*)AUTOBOT_HOTKEY_NAME[i],
				m_bHotKeyActive[i] ? AUTOBOT_COLOR_ACTIVE : AUTOBOT_COLOR_DEFAULT );
	}
}

void CAutoBotWindow::UpdateQBoxComboText()
{
	if ( !m_pQBoxLockComboBox ) return;

	if ( m_nQBoxComboIndex >= 0 && m_nQBoxComboIndex < AUTOBOT_QBOX_COUNT )
		m_pQBoxLockComboBox->SetText( AUTOBOT_QBOX_ENTRIES[m_nQBoxComboIndex].szLabel );
}

void CAutoBotWindow::AddMacroPoint()
{
	if ( m_bAutoMacro )
	{
		CInnerInterface::GetInstance().PrintMsgText( NS_UITEXTCOLOR::DISABLE, "\xA1\xC3\xD8\xB3\xD2\xCB\xC2\xD8\xB4\xC1\xD2\xE2\xA4\xC3\xA1\xE8\xCD\xB9" );
		return;
	}

	if ( (int)m_vecMacroSteps.size() >= BOT_MACRO_POINT_MAX )
	{
		CInnerInterface::GetInstance().PrintMsgText(NS_UITEXTCOLOR::DISABLE,"\xBA\xD1\xB9\xB7\xD6\xA1\xC1\xD2\xE2\xA4\xC3\xE4\xB4\xE9\xCA\xD9\xA7\xCA\xD8\xB4 5 \xA8\xD8\xB4");
		return;
	}

	GLCharacter* pChar = GLGaeaClient::GetInstance().GetCharacter();
	if ( !pChar ) return;

	SAUTOBOT_MACRO_STEP step;
	PLANDMANCLIENT land=GLGaeaClient::GetInstance().GetActiveMap();
	if(!land) return;
	if(!m_vecMacroSteps.empty() && land->GetMapID().dwID != m_dwMacroMapID)
	{
		CInnerInterface::GetInstance().PrintMsgText(NS_UITEXTCOLOR::DISABLE,
			"\xA8\xD8\xB4\xC1\xD2\xE2\xA4\xC3\xB5\xE9\xCD\xA7\xCD\xC2\xD9\xE8\xE3\xB9\xE1\xBC\xB9\xB7\xD5\xE8\xE0\xB4\xD5\xC2\xC7\xA1\xD1\xB9 \xA1\xC3\xD8\xB3\xD2\xC5\xE9\xD2\xA7\xA8\xD8\xB4\xE0\xA1\xE8\xD2\xA1\xE8\xCD\xB9");
		return;
	}
	m_dwMacroMapID=land->GetMapID().dwID;
	step.eType = AUTOBOT_MACRO_CMD_MOVE;
	step.vTargetPos = pChar->GetPosition();
	step.nWaitSeconds = (int)GetMacroWaitSeconds();
	m_vecMacroSteps.push_back( step );

	UpdateMacroDisplay();
	ApplyConfig(); // Store the route without enabling its active flag.
}

int CAutoBotWindow::GetHotKeySeconds(int nIndex) const /*ufdev new bot system2026*/
{
	if ( nIndex < 0 || nIndex >= BOT_HOTKEY_MAX )	return BOT_HOTKEY_SEC_DEFAULT;
	/* All three background hotkeys use the first visible interval field. */
	if ( m_pHotKeySection ) nIndex = 0;
	/* The A/S/D controls are hidden, but their last applied intervals must remain
	   active in the runtime instead of being replaced by the default values. */
	if ( !m_pHotKeyEdit[nIndex] )
	{
		int nSeconds = m_nHotKeyAppliedSec[nIndex];
		if ( nSeconds < BOT_HOTKEY_SEC_MIN ) nSeconds = BOT_HOTKEY_SEC_MIN;
		if ( nSeconds > BOT_HOTKEY_SEC_MAX ) nSeconds = BOT_HOTKEY_SEC_MAX;
		return nSeconds;
	}

	int nSeconds = BOT_HOTKEY_SEC_DEFAULT;
	CString strSeconds = m_pHotKeyEdit[nIndex]->GetEditString( AUTOBOT_HOTKEY_EDITBOX_ID[nIndex] );
	if ( !strSeconds.IsEmpty() )
		nSeconds = atoi( strSeconds.GetString() );

	if ( nSeconds < BOT_HOTKEY_SEC_MIN )	nSeconds = BOT_HOTKEY_SEC_MIN;
	if ( nSeconds > BOT_HOTKEY_SEC_MAX )	nSeconds = BOT_HOTKEY_SEC_MAX;
	return nSeconds;
}

void CAutoBotWindow::SyncHotKeySeconds() /*ufdev new bot system2026*/
{
	BOOL bChanged = FALSE;

	for ( int i = 0; i < BOT_HOTKEY_MAX; ++i )
	{
		if ( !m_bHotKeyActive[i] )	continue;

		const int nSeconds = GetHotKeySeconds( i );
		if ( nSeconds == m_nHotKeyAppliedSec[i] )	continue;

		m_nHotKeyAppliedSec[i] = nSeconds;
		bChanged = TRUE;
	}

	if ( bChanged )	ApplyConfig();
}

void CAutoBotWindow::ToggleHotKey(int nIndex) /*ufdev new bot system2026*/
{
	if ( nIndex < 0 || nIndex >= BOT_HOTKEY_MAX )	return;

	GLCharacter* pChar = GLGaeaClient::GetInstance().GetCharacter();
	if ( !pChar ) return;

	const BOOL bActive = !m_bHotKeyActive[0];
	const int nSeconds = GetHotKeySeconds( 0 );
	for ( int i = 0; i < BOT_HOTKEY_MAX; ++i )
	{
		m_bHotKeyActive[i] = bActive;
		m_nHotKeyAppliedSec[i] = nSeconds;
	}

	UpdateHotKeyButtons();
	ApplyConfig();
}

void CAutoBotWindow::RemoveMacroPoint(int nIndex)
{
	if ( nIndex < 0 || nIndex >= (int)m_vecMacroSteps.size() ) return;

	if ( m_bAutoMacro )
	{
		m_bAutoMacro = FALSE;
		UpdateActionButtons();
	}

	m_vecMacroSteps.erase( m_vecMacroSteps.begin() + nIndex );
	UpdateMacroDisplay();
	ApplyConfig();
}

void CAutoBotWindow::ClearMacroPoints()
{
	if ( m_bAutoMacro )
	{
		m_bAutoMacro = FALSE;
		UpdateActionButtons();
	}

	m_vecMacroSteps.clear();
	UpdateMacroDisplay();
	m_dwMacroMapID=UINT_MAX;
	ApplyConfig();
}

float CAutoBotWindow::GetMacroWaitSeconds() const
{
	float fWait = 60.0f;
	if ( m_pMacroDurationEdit )
	{
		CString strWait = m_pMacroDurationEdit->GetEditString( AUTOBOT_EDIT_MACRO_SECONDS_BOX );
		if ( !strWait.IsEmpty() )
			fWait = (float)atof( strWait.GetString() );
	}
	if ( fWait < 1.0f )		fWait = 1.0f;
	if ( fWait > 3600.0f )	fWait = 3600.0f;
	return fWait;
}

void CAutoBotWindow::LoadFromCharacter()
{
	GLCharacter* pChar = GLGaeaClient::GetInstance().GetCharacter();
	if ( !pChar ) return;

	const SBOT_SYSTEM& bot = pChar->GetBotSystem();

	m_bAutoSkill = bot.m_Skill.m_bActive && !bot.m_Macro.m_bActive && !pChar->IsAutoQuestSkillOwned();
	m_bAutoFollow = bot.m_Follow.m_bActive;
	m_bAutoMacro = bot.m_Macro.m_bActive;
	m_nSkillRange = bot.m_Skill.m_nRange;
	if ( m_nSkillRange < BOT_RANGE_MIN )	m_nSkillRange = BOT_RANGE_DEFAULT;

	for ( int i = 0; i < BOT_SKILL_SLOT_MAX; ++i )
		m_bUseSlot[i] = bot.m_Skill.m_bUseSlot[i];

	m_nQBoxComboIndex = bot.m_Box.m_bActive ? 1 : 0;
	for ( int i = 0; i < BOT_QBOX_TYPE_MAX; ++i )
	{
		if ( bot.m_Box.m_bPickType[i] ) { m_nQBoxComboIndex = 1; break; }
	}

	m_vecMacroSteps.clear();
	m_dwMacroMapID=bot.m_Macro.m_dwMapID;
	for ( int i = 0; i < bot.m_Macro.m_nPointCount && i < BOT_MACRO_POINT_MAX; ++i )
	{
		if ( !bot.m_Macro.m_Points[i].m_bValid ) continue;
		SAUTOBOT_MACRO_STEP step;
		step.eType = AUTOBOT_MACRO_CMD_MOVE;
		step.vTargetPos = bot.m_Macro.m_Points[i].m_vPos;
		step.nWaitSeconds = (int)bot.m_Macro.m_Points[i].m_fWaitSec;
		m_vecMacroSteps.push_back( step );
	}
	if ( !m_vecMacroSteps.empty() && m_pMacroDurationEdit )
	{
		char seconds[16];
		sprintf(seconds,"%d",max(1,m_vecMacroSteps.back().nWaitSeconds));
		m_pMacroDurationEdit->SetEditString(AUTOBOT_EDIT_MACRO_SECONDS_BOX,seconds);
	}

	/*ufdev new bot system2026 - restore interval hotkey settings */
	for ( int i = 0; i < BOT_HOTKEY_MAX; ++i )
	{
		m_bHotKeyActive[i] = FALSE;

		int nSeconds = bot.m_HotKey.m_Slots[i].m_nIntervalSec;
		if ( nSeconds < BOT_HOTKEY_SEC_MIN || nSeconds > BOT_HOTKEY_SEC_MAX )
			nSeconds = BOT_HOTKEY_SEC_DEFAULT;
		m_nHotKeyAppliedSec[i] = nSeconds;

		if ( m_pHotKeyEdit[i] )
		{
			char szSeconds[16];
			sprintf( szSeconds, "%d", nSeconds );
			m_pHotKeyEdit[i]->SetEditString( AUTOBOT_HOTKEY_EDITBOX_ID[i], szSeconds );
		}
	}

	/* Opening F5 is read-only: never reapply a config or start a bot here. */
	for ( int i = 0; i < BOT_HOTKEY_MAX; ++i )
	{
		m_bHotKeyActive[i] = FALSE;
		m_nHotKeyAppliedSec[i] = m_nHotKeyAppliedSec[0];
	}

	if ( m_pRangeBar )
		m_pRangeBar->SetPercent( (float)m_nSkillRange / (float)nCONTROLRANGE );

	UpdateSkillButtons();
	UpdateActionButtons();
	UpdateRangeDisplay();
	UpdateTimeDisplay();
	UpdateMacroDisplay();
	UpdateHotKeyButtons();
	UpdateQBoxComboText();
}

void CAutoBotWindow::ApplyConfig()
{
	GLCharacter* pChar = GLGaeaClient::GetInstance().GetCharacter();
	if ( !pChar ) return;

	SBOT_SYSTEM sBot;
	sBot.RESET();
	const BOOL bAutoQuest = pChar->IsAutoQuestActive();

	sBot.m_Skill.m_bActive = ( m_bAutoSkill || m_bAutoMacro || bAutoQuest ) ? TRUE : FALSE;
	sBot.m_Skill.m_nRange = m_nSkillRange;
	BOOL bAnySkillSlot = FALSE;
	for ( int i = 0; i < BOT_SKILL_SLOT_MAX; ++i )
	{
		sBot.m_Skill.m_bUseSlot[i] = m_bUseSlot[i];
		if ( m_bUseSlot[i] ) bAnySkillSlot = TRUE;
	}
	if ( bAutoQuest && !bAnySkillSlot ) sBot.m_Skill.m_bUseSlot[0] = TRUE;

	if ( m_nQBoxComboIndex == 1 )
	{
		for ( int i = 0; i < BOT_QBOX_TYPE_MAX; ++i )
			sBot.m_Box.m_bPickType[i] = TRUE;
		sBot.m_Box.m_bActive = sBot.m_Skill.m_bActive;
	}

	sBot.m_Follow.m_bActive = m_bAutoFollow;
	sBot.m_Follow.m_nRange = BOT_FOLLOW_RANGE_DEFAULT;
	sBot.m_bAutoQuest = bAutoQuest;

	sBot.m_Macro.m_bActive = m_bAutoMacro;
	sBot.m_Macro.m_dwMapID = m_dwMacroMapID;
	sBot.m_Macro.m_nPointCount = min((int)m_vecMacroSteps.size(),BOT_MACRO_POINT_MAX);
	for(int i=0;i<sBot.m_Macro.m_nPointCount;++i)
	{
		sBot.m_Macro.m_Points[i].m_bValid=TRUE;
		sBot.m_Macro.m_Points[i].m_vPos=m_vecMacroSteps[i].vTargetPos;
		sBot.m_Macro.m_Points[i].m_fWaitSec=i==sBot.m_Macro.m_nPointCount-1 ? GetMacroWaitSeconds() : 0;
		m_vecMacroSteps[i].nWaitSeconds=(int)sBot.m_Macro.m_Points[i].m_fWaitSec;
	}

	/* Scheduled A/S/D macros have been replaced by typed supply policies. */
	sBot.m_HotKey.RESET();

	pChar->ReqApplyBotSystem( &sBot );
}

void CAutoBotWindow::UpdateAutoFeedPet(float elapsed)
{
	GLCharacter* character=GLGaeaClient::GetInstance().GetCharacter();
	if ( !character ) return;
	if ( m_fPetFeedCooldown>0 ) m_fPetFeedCooldown-=elapsed;
	const BOOL running=m_bAutoFeedPet && character->IsBotAutomationActive() && character->IsValidBody();
	const SITEMCUSTOM& hold=character->GET_HOLD_ITEM();
	PGLPETCLIENT pet=GLGaeaClient::GetInstance().GetPetClient();

	// Acknowledge the move before feeding. Do not assume a 300ms server reply.
	if ( m_bWaitingForItemMove )
	{
		m_fItemMoveWaitTime+=elapsed;
		if ( hold.sNativeID==m_sSupplyItem[0] && hold.sNativeID!=NATIVEID_NULL() )
		{
			m_bWaitingForItemMove=FALSE;
			SINVENITEM* card=character->m_cInventory.FindItemByGenNumber(character->m_llPetCardGenNum,
				character->m_sPetCardNativeID,character->m_cPetCardGenType);
			if ( running && pet && pet->IsVALID() && card && pet->m_dwPetID==card->sItemCustom.dwPetID )
			{
				m_wFeedCountBefore=hold.wTurnNum;
				m_nPetFullBefore=pet->m_nFull;
				pet->ReqGiveFood(card->wPosX,card->wPosY);
				m_bWaitingForFeedComplete=TRUE;
				m_fFeedCompleteWaitTime=0;
			}
			else m_bNeedHoldSlotCleanup=TRUE;
		}
		else if ( m_fItemMoveWaitTime<8.0f ) return;
		else { m_bWaitingForItemMove=FALSE; m_fPetFeedCooldown=8; }
	}

	if ( m_bWaitingForFeedComplete )
	{
		m_fFeedCompleteWaitTime+=elapsed;
		const BOOL confirmed=hold.sNativeID!=m_sSupplyItem[0] || hold.wTurnNum<m_wFeedCountBefore ||
			(pet && pet->IsVALID() && pet->m_nFull>m_nPetFullBefore);
		if ( !confirmed && running && m_fFeedCompleteWaitTime<8 ) return;
		m_bWaitingForFeedComplete=FALSE;
		m_bNeedHoldSlotCleanup=TRUE;
		m_fItemMoveWaitTime=0;
		m_fPetFeedCooldown=8;
	}

	if ( m_bHasPetFoodOrigin )
	{
		if ( hold.sNativeID==NATIVEID_NULL() )
		{
			m_bHasPetFoodOrigin=FALSE;
			m_bNeedHoldSlotCleanup=FALSE;
			m_bWaitingForItemMove=FALSE;
			return;
		}
		// A manually replaced held item is not owned by this controller.
		if ( hold.sNativeID!=m_sSupplyItem[0] )
		{
			m_bHasPetFoodOrigin=FALSE;
			m_bNeedHoldSlotCleanup=FALSE;
			return;
		}
		if ( !m_bWaitingForItemMove && !m_bWaitingForFeedComplete ) m_bNeedHoldSlotCleanup=TRUE;
	}

	if ( m_bNeedHoldSlotCleanup && m_bHasPetFoodOrigin )
	{
		m_fItemMoveWaitTime-=elapsed;
		if ( m_fItemMoveWaitTime>0 ) return;
		SITEM* food=GLItemMan::GetInstance().GetItem(hold.sNativeID);
		WORD x=m_wPetFoodPosX,y=m_wPetFoodPosY;
		if ( food && (character->m_cInventory.IsInsertable(food->sBasicOp.wInvenSizeX,food->sBasicOp.wInvenSizeY,x,y) ||
			character->m_cInventory.FindInsrtable(food->sBasicOp.wInvenSizeX,food->sBasicOp.wInvenSizeY,x,y)) )
			character->ReqInvenTo(x,y);
		m_fItemMoveWaitTime=8; // wait for authoritative return acknowledgement
		return;
	}
	if ( running && !m_bHasPetFoodOrigin && !character->VALID_HOLD_ITEM() && m_fPetFeedCooldown<=0 )
	{
		m_fPetFeedDelay+=elapsed;
		if ( m_fPetFeedDelay>=0.5f ) { m_fPetFeedDelay=0; AutoFeedPet(); }
	}
}

BOOL CAutoBotWindow::CheckPetFoodAvailable() /*ufdev auto feed pet*/
{
	GLCharacter* pChar = GLGaeaClient::GetInstance().GetCharacter();
	if ( !pChar )
		return FALSE;

	SINVENITEM* pInvenItem = m_sSupplyItem[0] == NATIVEID_NULL() ? NULL : pChar->m_cInventory.FindItem( m_sSupplyItem[0] );

	SITEM* pHoldItem = GLItemMan::GetInstance().GetItem( pChar->m_PutOnItems[SLOT_HOLD].sNativeID );
	if ( pHoldItem && pHoldItem->sBasicOp.emItemType == ITEM_PET_FOOD )
		return TRUE;

	if ( !pInvenItem )
		return FALSE;

	SITEM* pItem = GLItemMan::GetInstance().GetItem( pInvenItem->sItemCustom.sNativeID );
	if ( !pItem || pItem->sBasicOp.emItemType != ITEM_PET_FOOD )
		return FALSE;

	if ( pChar->CheckCoolTime( pItem->sBasicOp.sNativeID ) )
		return FALSE;

	return TRUE;
}

BOOL CAutoBotWindow::CheckPetHunger() /*ufdev auto feed pet*/
{
	PGLPETCLIENT pMyPet = GLGaeaClient::GetInstance().GetPetClient();
	if ( !pMyPet || !pMyPet->IsVALID() )
		return FALSE;

	// m_nFull scale: 0-1000 (same as PetStatus.cpp \xFF 100 = 10%)
	return ( pMyPet->m_nFull <= 300 ); // 30% on native pet fullness scale
}

void CAutoBotWindow::AutoFeedPet() /*ufdev auto feed pet*/
{
	GLCharacter* pChar = GLGaeaClient::GetInstance().GetCharacter();
	if ( !pChar || !m_bAutoFeedPet )
		return;
	if ( pChar->VALID_HOLD_ITEM() && !m_bHasPetFoodOrigin ) return;

	if ( !CheckPetFoodAvailable() )
	{
		SINVENITEM* pInvenItem = pChar->m_cInventory.FindItem( ITEM_PET_FOOD );
		SITEM* pHoldItem = GLItemMan::GetInstance().GetItem( pChar->m_PutOnItems[SLOT_HOLD].sNativeID );
		BOOL bHoldHasFood = ( pHoldItem && pHoldItem->sBasicOp.emItemType == ITEM_PET_FOOD );

		if ( !pInvenItem && !bHoldHasFood )
		{
			m_bAutoFeedPet = FALSE;
			if ( m_pPetFoodToggle )
				m_pPetFoodToggle->SetFlip( FALSE );
		}
		return;
	}

	if ( !CheckPetHunger() )
		return;

	PGLPETCLIENT pMyPet = GLGaeaClient::GetInstance().GetPetClient();
	if ( !pMyPet || !pMyPet->IsVALID() )
		return;

	if ( pChar->m_sPetCardNativeID == NATIVEID_NULL() )
		return;

	SINVENITEM* pPetCardItem = pChar->m_cInventory.FindItemByGenNumber(
		pChar->m_llPetCardGenNum,
		pChar->m_sPetCardNativeID,
		pChar->m_cPetCardGenType );

	if ( !pPetCardItem )
		return;

	SITEM* pPetCard = GLItemMan::GetInstance().GetItem( pPetCardItem->sItemCustom.sNativeID );
	if ( !pPetCard || pPetCard->sBasicOp.emItemType != ITEM_PET_CARD )
		return;

	if ( pPetCardItem->sItemCustom.sNativeID != pChar->m_sPetCardNativeID )
		return;

	if ( pMyPet->m_dwPetID != pPetCardItem->sItemCustom.dwPetID )
		return;

	SINVENITEM* pPetFoodItem = m_sSupplyItem[0] == NATIVEID_NULL() ? NULL : pChar->m_cInventory.FindItem( m_sSupplyItem[0] );
	if ( pPetFoodItem )
	{
		SITEM* pFoodItem = GLItemMan::GetInstance().GetItem( pPetFoodItem->sItemCustom.sNativeID );
		if ( pFoodItem && pFoodItem->sBasicOp.emItemType == ITEM_PET_FOOD )
		{
			if ( !pChar->CheckCoolTime( pFoodItem->sBasicOp.sNativeID ) )
			{
				pChar->ReqInvenTo( pPetFoodItem->wPosX, pPetFoodItem->wPosY );
				m_bWaitingForItemMove = TRUE;
				m_fItemMoveWaitTime = 0.0f;
				m_wPetFoodPosX = pPetFoodItem->wPosX;
				m_wPetFoodPosY = pPetFoodItem->wPosY;
				m_bHasPetFoodOrigin = TRUE;
				return;
			}
		}
	}

	SITEM* pHoldItem = GLItemMan::GetInstance().GetItem( pChar->m_PutOnItems[SLOT_HOLD].sNativeID );
	if ( pHoldItem && pHoldItem->sBasicOp.emItemType == ITEM_PET_FOOD )
	{
		pMyPet->ReqGiveFood( pPetCardItem->wPosX, pPetCardItem->wPosY );
		m_bWaitingForItemMove = FALSE;
		m_fItemMoveWaitTime = 0.0f;
		m_bWaitingForFeedComplete = TRUE;
		m_fFeedCompleteWaitTime = 0.0f;
		m_fPetFeedCooldown = 2.0f;
		m_wPetCardPosX = pPetCardItem->wPosX;
		m_wPetCardPosY = pPetCardItem->wPosY;
	}
}
