#pragma once

#include "../Lib_Engine/GUInterface/UIGroup.h"

class CBasicTextBox;
class CBasicTextButton;
class CD3DFontPar;

class CMonsterHuntPage : public CUIGroup
{
private:
	enum
	{
		MONSTER_HUNT_BUTTON_REGISTER = NO_ID + 1,
		MONSTER_HUNT_BUTTON_REJOIN,
	};

public:
	CMonsterHuntPage();
	virtual ~CMonsterHuntPage();
	void CreateSubControl();
	virtual void Update( int x, int y, BYTE LB, BYTE MB, BYTE RB, int nScroll, float fElapsedTime, BOOL bFirstControl );
	virtual void TranslateUIMessage( UIGUID ControlID, DWORD dwMsg );

private:
	CBasicTextBox* CreateText( const char* szControl, CD3DFontPar* pFont, int nAlign );
	void UpdateInfo();

	CBasicTextBox* m_pTitle;
	CBasicTextBox* m_pObjective;
	CBasicTextBox* m_pState;
	CBasicTextBox* m_pNextTime;
	CBasicTextBox* m_pRemainTime;
	CBasicTextBox* m_pPlayerLimit;
	CBasicTextBox* m_pLevelReq;
	CBasicTextButton* m_pRegister;
	CBasicTextButton* m_pRejoin;
	float m_fUpdateTime;
};
