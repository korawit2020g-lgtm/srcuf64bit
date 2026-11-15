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
class CCharacterWindow : public CUIWindowEx
{
protected:
	enum
	{
		CHARACTER_POW_BUTTON = ET_CONTROL_NEXT,
		CHARACTER_DEX_BUTTON,
		CHARACTER_SPI_BUTTON,
		CHARACTER_INT_BUTTON,
		CHARACTER_STR_BUTTON,
		CHARACTER_STA_BUTTON,
		CHARACTER_MOBILE_BUTTON,
		CHARACTER_EXTRA_PERSONAL_INFO_BUTTON,
		CHARACTER_PREMIUM_TEXT,

		CHARACTER_BIRGHTER,

		/*activity system, Juver, 2017/11/05 */
		CHARACTER_TITLE_BUTTON,
		CHARACTER_TITLE_COMBO_ROLLOVER,
		/* 21-12-66 Color Name Card Expiration - by PKW* */
		CHARACTER_COLOR_NAME_TEXT,

		/* 8-5-23 Change Feed Style - ufdev */
		CHARACTER_FEED_STYLE_TEXT,
	};

public:
    CCharacterWindow ();
	virtual	~CCharacterWindow ();

public:
	virtual void Update ( int x, int y, BYTE LB, BYTE MB, BYTE RB, int nScroll, float fElapsedTime, BOOL bFirstControl );
	virtual	void TranslateUIMessage ( UIGUID ControlID, DWORD dwMsg );
	virtual	void SetVisibleSingle ( BOOL bVisible );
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

private:
	void	SetPointControl ( BOOL bPointUsable );

private:	//	�̸�,Ŭ����
	void	SetName ( const GLCHARLOGIC& sCharData );

private:	//	����ġ
	void	SetEXP( const GLCHARLOGIC& sCharData );

private:	//	Stat
	void	SetLevel ( const GLCHARLOGIC& sCharData );
	void	SetPow ( const GLCHARLOGIC& sCharData );
	void	SetDex ( const GLCHARLOGIC& sCharData );
	void	SetSpi ( const GLCHARLOGIC& sCharData );
	void	SetInt ( const GLCHARLOGIC& sCharData );
	void	SetStr ( const GLCHARLOGIC& sCharData );
	void	SetSta ( const GLCHARLOGIC& sCharData );
	void	SetPoint ( const GLCHARLOGIC& sCharData );

private:	//	Status
	void	SetDamage ( const GLCHARLOGIC& sCharData );
	void	SetDefense ( const GLCHARLOGIC& sCharData );
	void	SetReqPa ( const GLCHARLOGIC& sCharData );
	void	SetReqSa ( const GLCHARLOGIC& sCharData );
	void	SetReqMa ( const GLCHARLOGIC& sCharData );
	void	SetHitRate ( const GLCHARLOGIC& sCharData );
	void	SetHP ( const GLCHARLOGIC& sCharData );
	void	SetMP ( const GLCHARLOGIC& sCharData );
	void	SetSP ( const GLCHARLOGIC& sCharData );
	void	SetCP ( const GLCHARLOGIC& sCharData ); /*combatpoint logic, Juver, 2017/05/29 */
	void	SetAvoidRate ( const GLCHARLOGIC& sCharData );
	void	SetPremium ();

private:	//	���׷�
	void	SetFireResi ( const GLCHARLOGIC& sCharData );
	void	SetColdResi ( const GLCHARLOGIC& sCharData );
	void	SetElectricResi ( const GLCHARLOGIC& sCharData );
	void	SetPoisonResi ( const GLCHARLOGIC& sCharData );
	void	SetSpiritResi ( const GLCHARLOGIC& sCharData );

private:	//	��ȸ ����
//	void	SetPK ( const GLCHARLOGIC& sCharData );
	void	SetBright ( const GLCHARLOGIC& sCharData );
	void	SetPKState ( const GLCHARLOGIC& sCharData );
	void	SetGrade ( const GLCHARLOGIC& sCharData );
	void	SetActivityPoint ( const GLCHARLOGIC& sCharData );	//	��Ȱ����
	void	SetAcademy ( const GLCHARLOGIC& sCharData );		//	�б�
	void	SetDepartment ( const GLCHARLOGIC& sCharData );		//	�μ�
	/* 6-29-23 Color Name Card Expiration - ufdev */
	void	SetColorName ();

	/* 8-5-23 Change Feed Style - ufdev */
	void	SetFeedStyle ();

public:
	void	SetPhoneNumber( const CString & strPhoneNumber );

public:
	/*contribution point, Juver, 2017/08/23 */
	void	SetContributionPoint( const GLCHARLOGIC& sCharData ); 

	/*activity point, Juver, 2017/08/23 */
	void	SetActivitySystemPoint( const GLCHARLOGIC& sCharData ); 

public:
	/*activity system, Juver, 2017/11/05 */
	void	LoadBadge( const GLCHARLOGIC& sCharData );

	/*pk info, Juver, 2017/11/17 */
	void	LoadPKInfo( const GLCHARLOGIC& sCharData );

private:
	CBasicTextBox*		m_pNameText;

private:
	CBasicTextBox*	m_pPremiumTextStatic;

private:	//	����ġ
	CBasicProgressBar*	m_pEXP;
	CBasicTextBox*		m_pEXPText;

private:	//	Stats
	CBasicButton*	m_pPowButton;
	CBasicButton*	m_pDexButton;
	CBasicButton*	m_pSpiButton;
	CBasicButton*	m_pIntButton;
	CBasicButton*	m_pStrButton;
	CBasicButton*	m_pStaButton;

	CUIControl*	m_pPowDiaableButton;
	CUIControl*	m_pDexDiaableButton;
	CUIControl*	m_pSpiDiaableButton;
	CUIControl*	m_pIntDiaableButton;
	CUIControl*	m_pStrDiaableButton;
	CUIControl*	m_pStaDiaableButton;

	CBasicTextBox*	m_pPowText;
	CBasicTextBox*	m_pDexText;
	CBasicTextBox*	m_pSpiText;
	CBasicTextBox*	m_pIntText;
	CBasicTextBox*	m_pStrText;
	CBasicTextBox*	m_pStaText;

	CBasicTextBox*	m_pPowTextStatic;
	CBasicTextBox*	m_pDexTextStatic;
	CBasicTextBox*	m_pSpiTextStatic;
	CBasicTextBox*	m_pIntTextStatic;
	CBasicTextBox*	m_pStrTextStatic;
	CBasicTextBox*	m_pStaTextStatic;

	CUIControl*	m_pPointDisable;
	CUIControl*	m_pPointEnable;
	CBasicTextBox*	m_pPointText;	

private:	//	Status
	CBasicTextBox*	m_pLevelText;
	CBasicTextBox*	m_pDamageText;
	CBasicTextBox*	m_pDefenseText;
	CBasicTextBox*	m_pReqPaText;
	CBasicTextBox*	m_pReqSaText;	
	CBasicTextBox*	m_pReqMaText;	
	CBasicTextBox*	m_pHPText;
	CBasicTextBox*	m_pMPText;
	CBasicTextBox*	m_pSPText;
	CBasicTextBox*	m_pCPText; /*combatpoint logic, Juver, 2017/05/29 */
	CBasicTextBox*	m_pHitRateText;
	CBasicTextBox*	m_pAvoidRateText;
	CBasicTextBox*	m_pPremiumText;
	/* 21-12-66 Color Name Card Expiration - by PKW* */
	CBasicTextBox*	m_pColorNameStatic;
	CBasicTextBox*	m_pColorNameText;

	/* 8-5-23 Change Feed Style - ufdev */
	CBasicTextBox*	m_pFeedStyleStatic;
	CBasicTextBox*	m_pFeedStyleText;

private:	//	���׷�
	CBasicTextBox*	m_pFireText;
	CBasicTextBox*	m_pColdText;
	CBasicTextBox*	m_pElectricText;
	CBasicTextBox*	m_pPoisonText;
	CBasicTextBox*	m_pSpiritText;

private:	//	��ȸ ����
	CBasicTextBox*	m_pAcademy;
	CBasicTextBox*	m_pActivityPoint;
	CBasicTextBox*	m_pPKStateText;

	CBasicTextBox*	m_pDepartment;
	CUIControl*		m_pBrightFrame;
	CUIControl*		m_pBrightSlider;
	CBasicTextBox*	m_pGradeText;

	CBasicTextBox*  m_pMobileText;

	/*contribution point, Juver, 2017/08/23 */
	CBasicTextBox*	m_pContributionPoint;

	/*activity point, Juver, 2017/08/23 */
	CBasicTextBox*	m_pExtraActivityPoint;

	/*activity system, Juver, 2017/11/05 */
	CBasicButton*			m_pButtonTitle;
	CBasicButton*			m_pButtonPersonalExtraWindow;
	CBasicComboBoxRollOver*	m_pComboBoxTitleRollOver;

	/*pk info, Juver, 2017/11/17 */
	CBasicTextBox*	m_pPKScore;
	CBasicTextBox*	m_pPKDeath;

	/* 7-3-23, pk resurrection - ufdev*/
	CBasicTextBox*	m_pPKResu;

	/* 8-7-23 MMR System - ufdev */
	CBasicTextBox*	m_pMMR;
	

private:
	static const int nSCHOOL_MARK = 3;
	CUIControl*	m_pSchoolMark[nSCHOOL_MARK];
	CUIControl*			m_pClassImage[GLCI_NUM_8CLASS];
	UIGUID	m_RollOverID;
	BOOL	m_bFirstLBUP;

};