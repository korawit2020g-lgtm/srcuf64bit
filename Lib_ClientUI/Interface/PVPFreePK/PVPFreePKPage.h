/////////////////////////////////////////////////////////////////////////////
//	FileName	: PVPFreePKPage.h
//	Project		: Lib -- RanClientUI
//	Coder		: LG-7

#pragma once

#include "../Lib_Engine/GUInterface/UIGroup.h"
#include "../Lib_Client/G-Logic/_PVPFreePK/GLPVPFreePKClient.h"

class CBasicLineBox;
class CBasicTextBox;
class CBasicComboBox;
class CPVPFreePKPage_Battle_Next;
class CPVPFreePKPage_Battle_Prev;
class CPVPFreePKPage_Info;
class CBasicTextButton;
class CPVPFreePKPage_Reward;
class CBasicComboBoxRollOver;
class CPVPFreePKPage : public CUIGroup
{
private:
	enum
	{
		nMAX_LBOXA = 2,
		nMAX_LBOXB = 3
	};

	enum
	{
		COMBOBOX = NO_ID + 1,
		TEXTBUTTON,
		COMBOBOX_ROLLOVER
	};

private:
	UIGUID						m_RollOverID;
	BOOL						m_bFirstLBUP;
	LPDIRECT3DDEVICEQ			m_pd3dDevice;

private:
	CBasicLineBox*				m_pLBoxA_[nMAX_LBOXA];
	CBasicLineBox*				m_pLBoxB_[nMAX_LBOXB];
	CBasicTextBox*				m_pTextMid;
	CBasicComboBox*				m_pComboBox;
	CBasicTextBox*				m_pTextLeft;
	CUIControl*					m_pMapImage;
	CPVPFreePKPage_Battle_Next* m_pPage_Next;
	CPVPFreePKPage_Battle_Prev* m_pPage_Prev;
	CPVPFreePKPage_Info*		m_pPage_Info;
	CBasicTextButton*			m_pTextButton;
	CPVPFreePKPage_Reward*		m_pPage_Reward;
	CBasicComboBoxRollOver*		m_pComboBoxRollOver;

public:
	CPVPFreePKPage();
	virtual	~CPVPFreePKPage();

public:
	void CreateSubControl();
	virtual	void Update(int x, int y, BYTE LB, BYTE MB, BYTE RB, int nScroll, float fElapsedTime, BOOL bFirstControl);
	virtual	void TranslateUIMessage(UIGUID ControlID, DWORD dwMsg);
	virtual HRESULT InitDeviceObjects(LPDIRECT3DDEVICEQ pd3dDevice);

private:
	CBasicTextBox* CreateStaticControl(char* szControlKeyword, CD3DFontPar* pFont, int nAlign, const UIGUID& cID = NO_ID);
	void DefaultPos();
	void LoadList(int nIndex);

public:
	void SetRewardInfoOpen(BOOL bOpen);
	void RefreshUI();
};

/*
class CPVPFreePKPage : public CUIGroup
{
private:
	BOOL						m_bFirstInit;

private:
	void Init();
};*/