#pragma	once

#include "UIOuterWindow.h"
#include "NewCreateCharEnum.h"
#include "../Lib_Client/G-Logic/GLCharDefine.h"


class CBasicTextBox;
class CBasicTextButton;
class CBasicLineBox;
class CBasicProgressBar;
class CUIEditBox;

class CSelectStylePage	: public CUIOuterWindow
{
private:
	static	const int nLIMITCHAR;

	enum
	{
		SELECT_FACE_LEFT = ET_CONTROL_NEXT,
		SELECT_FACE_RIGHT,
		SELECT_HAIR_LEFT,
		SELECT_HAIR_RIGHT,
		SELECT_HAIRCOLOR_LEFT,
		SELECT_HAIRCOLOR_RIGHT,
		SELECT_CHARSCALE_LEFT,
		SELECT_CHARSCALE_RIGHT,
		NEWCHAR_NAME_EDIT,
	};

	int					m_nSex;
	int					m_nSchool;
	int					m_nClass;
	int					m_nHair;
	int					m_nFace;

	CBasicTextBox*	m_pSchoolTextBox;
	CBasicTextBox*	m_pClassTextBox;
	CBasicTextBox*  m_pSexTextBox;
	CBasicTextBox*	m_pFaceTextBox;
	CBasicTextBox*	m_pHairTextBox;


	CBasicLineBox*	m_pHairColorLineBox;
	CBasicProgressBar*	m_pCharacterScaleBar;

//	CBasicTextButton* m_pOkButton;
//	CBasicTextButton* m_CancleButton;

	CUIEditBox*	m_pEditBox;

	LPDIRECT3DDEVICEQ	m_pd3dDevice;

	CString m_strClassHair;
	CString m_strClassFace;

protected:
	
private:
	int		m_nHairTypeBack;
	WORD	m_wHairColorBack;
	int		m_nHairColorIndex;
	float	m_fCharScaleBack;
	float	m_fCharScaleBase;

public:
	void	HairColorNext();
	void	HairColorPrev();
	void	CharacterScaleIncrease();
	void	CharacterScaleDecrease();

public:
	CSelectStylePage();
	virtual ~CSelectStylePage();


    void	SetSelectChar( int nSchool, int nSex, int nClass );
	CUIEditBox*		GetEditBox() { return m_pEditBox; }

	void	ResetAll();

	void	SELECT_STYLE_PROCESS( int nSelect );	
public:
	void	CreateSubControl ();
	CBasicButton*	CreateFlipButton ( char* szButton, char* szButtonFlip, UIGUID ControlID );

public:
	virtual void	Update ( int x, int y, BYTE LB, BYTE MB, BYTE RB, int nScroll, float fElapsedTime, BOOL bFirstControl );
	virtual	void	TranslateUIMessage ( UIGUID ControlID, DWORD dwMsg );
};