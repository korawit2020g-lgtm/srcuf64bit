/*ufdev new bot system2026*/
#pragma once

#include "../UIWindowEx.h"
#include "../Lib_Client/G-Logic/GLBotSystem/GLBotSystem.h"
#include "../Lib_Client/G-Logic/GLItemDef.h"
#include <vector>

class CBasicLineBox;
class CBasicTextBox;
class CBasicTextButton;
class CBasicButton;
class CBasicProgressBar;
class CUIControl;
class CUIEditBoxMan;
class CBasicComboBox;
class CBasicComboBoxRollOver;
class CItemImage;
class CAutoBotPremiumPanel;

enum EMAUTOBOT_MACRO_CMD
{
	AUTOBOT_MACRO_CMD_NONE = 0,
	AUTOBOT_MACRO_CMD_MOVE,
};

struct SAUTOBOT_MACRO_STEP
{
	EMAUTOBOT_MACRO_CMD	eType;
	D3DXVECTOR3			vTargetPos;
	int					nWaitSeconds;

	SAUTOBOT_MACRO_STEP()
		: eType(AUTOBOT_MACRO_CMD_NONE)
		, vTargetPos(0.0f, 0.0f, 0.0f)
		, nWaitSeconds(0)
	{}
};

class CAutoBotWindow : public CUIWindowEx
{
public:
	enum
	{
		AUTOBOT_BTN_F1 = ET_CONTROL_NEXT,
		AUTOBOT_BTN_F2,
		AUTOBOT_BTN_F3,
		AUTOBOT_BTN_F4,
		AUTOBOT_BTN_F5, /*ufdev auto feed pet*/
		AUTOBOT_BTN_SKILL_TOGGLE,
		AUTOBOT_BTN_FOLLOW_TOGGLE,
		AUTOBOT_BTN_RANGE_BAR,
		AUTOBOT_BTN_MACRO_ADD_POINT,
		AUTOBOT_BTN_MACRO_START,
		AUTOBOT_BTN_MACRO_CLEAR,
		AUTOBOT_EDIT_MACRO_SECONDS,
		AUTOBOT_EDIT_MACRO_SECONDS_BOX,
		AUTOBOT_BTN_HOTKEY_A,
		AUTOBOT_BTN_HOTKEY_S,
		AUTOBOT_BTN_HOTKEY_D,
		AUTOBOT_EDIT_HOTKEY_A,
		AUTOBOT_EDIT_HOTKEY_A_BOX,
		AUTOBOT_EDIT_HOTKEY_S,
		AUTOBOT_EDIT_HOTKEY_S_BOX,
		AUTOBOT_EDIT_HOTKEY_D,
		AUTOBOT_EDIT_HOTKEY_D_BOX,
		AUTOBOT_BTN_MACRO_DELETE_0,
		AUTOBOT_BTN_MACRO_DELETE_1,
		AUTOBOT_BTN_MACRO_DELETE_2,
		AUTOBOT_BTN_MACRO_DELETE_3,
		AUTOBOT_BTN_MACRO_DELETE_4,
		AUTOBOT_BTN_MACRO_DELETE_5,
		AUTOBOT_BTN_MACRO_DELETE_6,
		AUTOBOT_BTN_MACRO_DELETE_7,
		AUTOBOT_BTN_MACRO_DELETE_8,
		AUTOBOT_BTN_MACRO_DELETE_9,
		AUTOBOT_COMBO_QBOX_LOCK_OPEN,
		AUTOBOT_COMBO_QBOX_LOCK_ROLLOVER,
		AUTOBOT_SUPPLY_PET,
		AUTOBOT_SUPPLY_BUFF,
		AUTOBOT_BUFF_TOGGLE,
		AUTOBOT_RADAR_TOGGLE,
		AUTOBOT_POTION_TOGGLE,
		AUTOBOT_POTION_SETTINGS,
		AUTOBOT_PREMIUM_OPEN,
		AUTOBOT_PREMIUM_WINDOW,
		AUTOBOT_OFFLINE_BOT,
		AUTOBOT_OFFLINE_AFK,
	};

public:
	CAutoBotWindow();
	virtual ~CAutoBotWindow();

	void CreateSubControl();
	virtual void TranslateUIMessage(UIGUID ControlID, DWORD dwMsg);
	virtual void Update(int x, int y, BYTE LB, BYTE MB, BYTE RB, int nScroll, float fElapsedTime, BOOL bFirstControl);
	virtual void SetVisibleSingle(BOOL bVisible);

	BOOL IsAutoSkillActive() const { return m_bAutoSkill; } /*ufdev auto feed pet*/
	BOOL IsAutoFeedPetActive() const { return m_bAutoFeedPet || m_bHasPetFoodOrigin; }
	BOOL IsBuffCardActive() const { return m_bAutoBuffCard; }
	SNATIVEID GetBuffSupplyItem() const { return m_sSupplyItem[1]; }
	SNATIVEID GetPetFoodSupplyItem() const { return m_sSupplyItem[0]; }
	BOOL ShowRadar() const { return m_bShowRadar; }
	int GetRadarRange() const { return m_nSkillRange; }

private:
	friend class CAutoBotPremiumPanel;
	void ClosePremiumWindow();
	CBasicButton* CreateFlipButton(char* szButton, char* szButtonFlip, UIGUID ControlID);
	void CreateQBoxLockControls();
	void CreateMacroControls();
	void OpenPremiumWindow();
	void CreateHotKeyControls();
	void CreateSupplyControls();
	void ArrangeControls();
	void SelectSupplyItem( int index, BOOL clear );
	void UpdateSupplyItems( float elapsed );

	void ToggleSkillSlot(int nIndex);
	void ToggleAutoSkill();
	void ToggleAutoFollow();
	void ToggleAutoMacro();
	void ToggleHotKey(int nIndex);
	void SelectQBoxType(int nComboIndex);

	void UpdateSkillButtons();
	void UpdateActionButtons();
	void UpdateRangeDisplay();
	void UpdateTimeDisplay();
	void UpdateMacroDisplay();
	void UpdateHotKeyButtons();
	void UpdateQBoxComboText();

	int GetHotKeySeconds(int nIndex) const;
	void SyncHotKeySeconds();

	void AddMacroPoint();
	void RemoveMacroPoint(int nIndex);
	void ClearMacroPoints();
	float GetMacroWaitSeconds() const;

	void LoadFromCharacter();
	void ApplyConfig();

	BOOL CheckPetFoodAvailable(); /*ufdev auto feed pet*/
	BOOL CheckPetHunger(); /*ufdev auto feed pet*/
	void AutoFeedPet(); /*ufdev auto feed pet*/
	void UpdateAutoFeedPet(float fElapsedTime); /*ufdev auto feed pet*/

private:
	CAutoBotPremiumPanel* m_pPremiumWindow;
	CBasicTextButton* m_pPremiumButton;
	CBasicTextButton* m_pOfflineBotButton;
	CBasicTextButton* m_pOfflineAfkButton;
	CBasicTextBox* m_pPremiumTimeText;
	CBasicLineBox*			m_pSkillSection;
	CBasicLineBox*			m_pMacroSection;
	CBasicLineBox*			m_pQBoxLockSection;
	CBasicTextBox*			m_pSkillTitle;
	CBasicTextBox*			m_pFollowTitle;
	CBasicTextBox*			m_pMacroTitle;
	CBasicTextBox*			m_pRangeLabel;
	CBasicTextBox*			m_pRangeValue;
	CBasicTextBox*			m_pMacroDurationValue;
	CBasicTextBox*			m_pMacroStatusText;
	CBasicTextBox*			m_pMacroCoordValue;
	CBasicTextBox*			m_pMacroCommandText[BOT_MACRO_POINT_MAX];
	CBasicButton*			m_pSkillToggle[BOT_SKILL_SLOT_MAX];
	CBasicTextBox*			m_pSkillToggleText[BOT_SKILL_SLOT_MAX];
	CBasicButton*			m_pPetFoodToggle; /*ufdev auto feed pet*/
	CBasicTextBox*			m_pPetFoodToggleText; /*ufdev auto feed pet*/
	CBasicTextButton*		m_pSkillButton;
	CBasicTextButton*		m_pFollowButton;
	CBasicTextButton*		m_pMacroAddPointButton;
	CBasicTextButton*		m_pMacroStartButton;
	CBasicTextButton*		m_pMacroClearButton;
	CBasicTextButton*		m_pMacroDeleteButtons[BOT_MACRO_POINT_MAX];
	CBasicProgressBar*		m_pRangeBar;
	CBasicProgressBar*		m_pTimeBar;
	CBasicTextBox*			m_pTimeText;
	CUIControl*				m_pRangeBarDummy;
	CBasicLineBox*			m_pMacroDurationFrame;
	CUIEditBoxMan*			m_pMacroDurationEdit;
	CBasicComboBox*			m_pQBoxLockComboBox;
	CBasicComboBoxRollOver*	m_pQBoxLockComboBoxRollOver;

	CBasicLineBox*			m_pHotKeySection;
	CBasicTextBox*			m_pHotKeyTitle;
	CBasicButton*			m_pHotKeyToggle[BOT_HOTKEY_MAX];
	CBasicTextBox*			m_pHotKeyLabel[BOT_HOTKEY_MAX];
	CBasicLineBox*			m_pHotKeyFrame[BOT_HOTKEY_MAX];
	CUIEditBoxMan*			m_pHotKeyEdit[BOT_HOTKEY_MAX];

	BOOL					m_bUseSlot[BOT_SKILL_SLOT_MAX];
	BOOL					m_bAutoSkill;
	BOOL					m_bAutoFollow;
	BOOL					m_bAutoMacro;
	BOOL					m_bAutoFeedPet; /*ufdev auto feed pet*/
	BOOL m_bAutoBuffCard;
	BOOL m_bShowRadar;
	CBasicButton* m_pBuffToggle;
	CBasicButton* m_pRadarToggle;
	CBasicTextButton* m_pPotionToggle;
	CItemImage* m_pSupplyImage[2];
	SNATIVEID m_sSupplyItem[2];
	float m_fBuffCardRetry;
	WORD m_wFeedCountBefore;
	int m_nPetFullBefore;
	float					m_fPetFeedDelay; /*ufdev auto feed pet*/
	BOOL					m_bWaitingForItemMove; /*ufdev auto feed pet*/
	float					m_fItemMoveWaitTime; /*ufdev auto feed pet*/
	float					m_fPetFeedCooldown; /*ufdev auto feed pet*/
	BOOL					m_bWaitingForFeedComplete; /*ufdev auto feed pet*/
	float					m_fFeedCompleteWaitTime; /*ufdev auto feed pet*/
	WORD					m_wPetFoodPosX; /*ufdev auto feed pet*/
	WORD					m_wPetFoodPosY; /*ufdev auto feed pet*/
	BOOL					m_bHasPetFoodOrigin; /*ufdev auto feed pet*/
	WORD					m_wPetCardPosX; /*ufdev auto feed pet*/
	WORD					m_wPetCardPosY; /*ufdev auto feed pet*/
	BOOL					m_bNeedHoldSlotCleanup; /*ufdev auto feed pet*/
	int						m_nSkillRange;
	int						m_nQBoxComboIndex;
	BOOL					m_bHotKeyActive[BOT_HOTKEY_MAX];
	int						m_nHotKeyAppliedSec[BOT_HOTKEY_MAX];
	std::vector<SAUTOBOT_MACRO_STEP> m_vecMacroSteps;
	DWORD m_dwMacroMapID;

	UIGUID					m_RollOverID;
	BOOL					m_bFirstLBUP;

	static const int		nCONTROLRANGE;
};
