#pragma	once

#include "../Lib_Engine/GUInterface/UIGroup.h"

class CBasicButton;
class CBasicTextButton;
class CBasicTextBox;

class CCharacterCreateRotate : public CUIGroup
{
private:
	enum
	{
		CHARACTER_CREATE_ROTATE_LEFT = NO_ID + 1,
		CHARACTER_CREATE_ROTATE_RIGHT,
		CHARACTER_CREATE_RESET_VIEW,
	};

public:
	CCharacterCreateRotate ();
	virtual	~CCharacterCreateRotate ();

public:
	void CreateSubControl ();
	BOOL IsPreviewControlAt ( int x, int y );

public:
	virtual	void TranslateUIMessage ( UIGUID ControlID, DWORD dwMsg );
	virtual void Update ( int x, int y, BYTE LB, BYTE MB, BYTE RB, int nScroll, float fElapsedTime, BOOL bFirstControl );

private:
	CBasicButton*	m_pRotateButtonLeft;
	CBasicButton*	m_pRotateButtonRight;
	CBasicTextButton* m_pResetViewButton;
	CBasicTextBox* m_pPreviewHint;
	BOOL m_bPreviewControls;
	BOOL m_bResetViewPressed;
	void SetPreviewControlsVisible ( BOOL bVisible );

};
