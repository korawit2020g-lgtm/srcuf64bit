/* RSiLENT */
/** RSiLENT, CharacterPersonalExtraInfo 8,5,2022 4:00 PM **/

#pragma	once

#include "../Interface/UIWindowEx.h"
#include "GLCharDefine.h"

class	CD3DFontPar;
class	CBasicProgressBar;
class	CBasicTextBox;
class	CBasicButton;
class	CBasicComboBoxRollOver;
struct	GLCHARLOGIC;

class CBasicLineBox;
class CBasicScrollBarEx;
class CBasicTextBoxEx;
class CCharacterPersonalExtraWindow : public CUIWindowEx
{
protected:
	enum
	{

	};


public:
    CCharacterPersonalExtraWindow ();
	virtual	~CCharacterPersonalExtraWindow ();

public:
	virtual void Update ( int x, int y, BYTE LB, BYTE MB, BYTE RB, int nScroll, float fElapsedTime, BOOL bFirstControl );
	virtual	void TranslateUIMessage( UIGUID cID, DWORD dwMsg );

	virtual void SetGlobalPos(const D3DXVECTOR2& vPos);

public:
	void	CreateSubControl ();
	CBasicTextBox*	CreateUITextBox( const char* szControl, CD3DFontPar* pFont, int nTextAlign );
	CBasicLineBox*	CreateUILineBoxQuestList( char* szBaseControl );
	CBasicLineBox*	CreateUILineBoxOuterFat( char* szBaseControl );
	CBasicLineBox*	CreateUILineBoxWhiteNoBody( char* szBaseControl );
	CBasicLineBox*	CreateUILineBoxWhiteBody( char* szBaseControl );
	CUIControl*		CreateUIControl( const char* szControl );

private:
	CBasicTextBox*	CreateStaticControl ( char* szConatrolKeyword, CD3DFontPar* pFont, int nAlign, const UIGUID& cID = NO_ID );


public:
	void	SetContributionPoint( const GLCHARLOGIC& sCharData ); 
	void	SetActivitySystemPoint( const GLCHARLOGIC& sCharData ); 
	void	LoadPKInfo( const GLCHARLOGIC& sCharData );

private:
	CBasicTextBox*	m_pContributionPoint;
	CBasicTextBox*	m_pExtraActivityPoint;
	CBasicTextBox*	m_pPKScore;
	CBasicTextBox*	m_pPKDeath;
	CBasicTextBox*	m_pAcademy;
	CBasicTextBox*	m_pDepartment;
	CBasicTextBox*	m_pGcash;/* RSiLENT, Gcash 8/23/2022 2AM */

public:
	void	SetAcademy ( const GLCHARLOGIC& sCharData );
	void	SetDepartment ( const GLCHARLOGIC& sCharData );

public:
	static const int nSCHOOL_MARK = 3;
	CUIControl*	m_pSchoolMark[nSCHOOL_MARK];
	CUIControl*			m_pClassImage[GLCI_NUM_6CLASS];
};