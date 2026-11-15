#pragma	once

#include "../../Lib_Engine/GUInterface/UIGroup.h"

#include "../../Lib_Client/G-Logic/GLPVPEmperiumData.h"

class CBasicTextBox;
class CBasicLineBox;
class CD3DFontPar;
class CBasicButton;

class CPVPEmperiumPageHistory : public CUIGroup
{
private:
	enum
	{
		EMPERIUM_PAGE_INFO_HISTORY_BUTTON_RANKING = NO_ID + 1,
		EMPERIUM_PAGE_INFO_HISTORY_BUFF,
		EMPERIUM_PAGE_INFO_HISTORY_GUILD,
	};

public:
	CPVPEmperiumPageHistory ();
	virtual	~CPVPEmperiumPageHistory ();

public:
	void	CreateSubControl ();
	CBasicTextBox*	CreateUITextBox( const char* szControl, CD3DFontPar* pFont, int nTextAlign );
	CUIControl*		CreateUIControl( const char* szControl );

public:
	CBasicTextBox*		m_pTextHistoryTitleStatic;
	CBasicTextBox*		m_pTextHistoryTimeStatic;
	CBasicTextBox*		m_pTextHistoryAuthStatic;
	CBasicTextBox*		m_pTextHistoryRewardStatic;
	CBasicTextBox*		m_pTextHistoryRankingStatic;

	CBasicTextBox*		m_pTextHistoryTimeText;
	CBasicTextBox*		m_pTextHistoryAuthText;
	CBasicTextBox*		m_pTextHistoryRankingText;

	CUIControl*			m_pAuthGuildImage;

	CBasicButton*		m_pButtonRanking;

public:
	virtual void Update ( int x, int y, BYTE LB, BYTE MB, BYTE RB, int nScroll, float fElapsedTime, BOOL bFirstControl );
	virtual	void TranslateUIMessage ( UIGUID ControlID, DWORD dwMsg );
	virtual	HRESULT Render ( LPDIRECT3DDEVICEQ pd3dDevice );

	float	m_fUpdateTime;

	void	ShowInfo();
};