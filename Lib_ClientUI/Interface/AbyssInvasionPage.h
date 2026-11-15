#pragma once
#include "../Lib_Engine/GUInterface/UIGroup.h"
class CBasicTextBox; class CBasicTextButton; class CD3DFontPar;
class CAbyssInvasionPage : public CUIGroup
{
	enum { ABYSS_BUTTON_ENTER=NO_ID+1, ABYSS_BUTTON_REJOIN };
	CBasicTextBox *m_pTitle,*m_pObjective,*m_pState,*m_pDaily,*m_pRemain,*m_pLevel,*m_pWave;
	CBasicTextButton *m_pEnter,*m_pRejoin;
	float m_fUpdate;
	CBasicTextBox* CreateText(const char*,CD3DFontPar*,int);
	void UpdateInfo();
public:
	CAbyssInvasionPage();
	void CreateSubControl();
	virtual void Update(int,int,BYTE,BYTE,BYTE,int,float,BOOL);
	virtual void TranslateUIMessage(UIGUID,DWORD);
};
