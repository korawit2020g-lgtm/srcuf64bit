#pragma	once

#include "UIWindowEx.h"

class	CBasicProgressBar;
class	CBasicTextBox;
class	CBasicButton;
class   CBasicTextButton;
class	CAutoPotionTray;

class	CAutomaticPotionWindow : public CUIWindowEx
{
public:
	static	const long nCONTROLRATIO;

protected:
	enum
	{
		AUTOMATIC_POTION_HP_PROGRESS = ET_CONTROL_NEXT,
		AUTOMATIC_POTION_MP_PROGRESS,
		AUTOMATIC_POTION_SP_PROGRESS,
		AUTOMATIC_POTION_TRAY,
		AUTOMATIC_POTION_SAVE,
		AUTOMATIC_POTION_CLOSE,
		AUTOMATIC_POTION_TOGGLE
	};

public:
	CAutomaticPotionWindow ();
	virtual	~CAutomaticPotionWindow ();

public:
	void	CreateSubControl ();

public:
	virtual void Update ( int x, int y, BYTE LB, BYTE MB, BYTE RB, int nScroll, float fElapsedTime, BOOL bFirstControl );
	virtual	void TranslateUIMessage ( UIGUID ControlID, DWORD dwMsg );
	virtual	void SetVisibleSingle ( BOOL bVisible );

private:
	CBasicTextBox*	CreateStaticControl ( char* szControlKeyword, CD3DFontPar* pFont );

	CBasicTextBox*	m_pRatioTextHP;
	CBasicTextBox*	m_pRatioTextMP;
	CBasicTextBox*	m_pRatioTextSP;

public:
	void	LoadAutoPotionConfig ();

private:
	CBasicProgressBar*		m_pAutoPotionHPBar;
	CBasicProgressBar*		m_pAutoPotionMPBar;
	CBasicProgressBar*		m_pAutoPotionSPBar;

	int m_nHPRatio;
	int m_nMPRatio;
	int m_nSPRatio;

	CBasicTextButton*	m_pButtonSave;
	CBasicTextButton*	m_pButtonClose;
	CBasicTextButton* m_pButtonToggle;
	CAutoPotionTray*	m_pPotionTray;

private:
	D3DXVECTOR2		m_vMousePos;

public:
	BOOL m_bSndMuteSfx;
	BOOL m_bSndMuteMap;
	BOOL m_bSndMuteMusic;
};
