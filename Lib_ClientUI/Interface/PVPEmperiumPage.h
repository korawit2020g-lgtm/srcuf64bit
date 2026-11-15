#pragma	once

#include "../../Lib_Engine/GUInterface/UIGroup.h"

class CBasicTextBox;
class CBasicLineBox;
class CD3DFontPar;

class CPVPEmperiumPageBattle;
class CPVPEmperiumPageHistory;

const DWORD UIMSG_EMPERIUM_PAGE_BUTTON_CLOSE = UIMSG_USER1;

class CPVPEmperiumPage : public CUIGroup
{
private:
	enum
	{
		EMPERIUM_PAGE_INFO_BATTLE = NO_ID + 1,
		EMPERIUM_PAGE_INFO_HISTORY,
	};


public:
	CPVPEmperiumPage ();
	virtual	~CPVPEmperiumPage ();

public:
	void	CreateSubControl ();
	CBasicTextBox*	CreateUITextBox( const char* szControl, CD3DFontPar* pFont, int nTextAlign );
	CBasicLineBox*	CreateUILineBoxQuestList( char* szBaseControl );
	CBasicLineBox*	CreateUILineBoxWhiteNoBody( char* szBaseControl );
	CUIControl*		CreateUIControl( const char* szControl );

public:
	CBasicTextBox*		m_pTextMapName;

	CBasicTextBox*		m_pTextInfoTitle;
	CBasicTextBox*		m_pTextInfoGoal1;
	CBasicTextBox*		m_pTextInfoGoal2;

	CBasicTextBox*		m_pTextInfoMatch;
	CBasicTextBox*		m_pTextInfoMatch1;


	CBasicTextBox*		m_pTextReward;

	CPVPEmperiumPageBattle*		m_pInfoBattle;
	CPVPEmperiumPageHistory*	m_pInfoHistory;

public:
	float	m_fUpdateTime;

public:
	virtual void Update ( int x, int y, BYTE LB, BYTE MB, BYTE RB, int nScroll, float fElapsedTime, BOOL bFirstControl );
	virtual	void TranslateUIMessage ( UIGUID ControlID, DWORD dwMsg );

	void	UpdateInfo();
	void	SetCompetitionJoin( bool bEnable );
};