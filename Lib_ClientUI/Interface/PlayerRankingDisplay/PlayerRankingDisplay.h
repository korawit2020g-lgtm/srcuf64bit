#pragma	once

#include "../UIWindowEx.h"
#include "../BasicLineBoxEx.h"

class	CBasicTextBox;
class	CBasicTextButton;
class	PlayerRankingDisplayPage;

/*dmk14 player ranking update*/
class	CBasicComboBox;
class	CBasicComboBoxRollOver;

class PlayerRankingDisplay : public CUIWindowEx
{
protected:
	enum
	{
		PAGE_WHOLE = ET_CONTROL_NEXT,
		PAGE_BR,
		PAGE_SW,
		PAGE_AR,
		PAGE_SM,
		PAGE_EX,
		BUTTON_CLOSE,
		PAGE_RANKING_0,
		PAGE_RANKING_1,
		PAGE_RANKING_2,
		PAGE_RANKING_3,
		PAGE_RANKING_4,
		PAGE_MYRANK,
		PKRANK_COMBO_OPEN,
		PKRANK_COMBO_ROLLOVER,
	};

	enum
	{
		nMAXPAGE = 5,
		nMAXRANK = 6,

	};

private:
	CBasicTextBox*			m_pSwPRankingText;
	CBasicTextButton*		m_pPage_all;
	CBasicTextButton*		m_pPage_BR;
	CBasicTextButton*		m_pPage_SW;
	CBasicTextButton*		m_pPage_AR;
	CBasicTextButton*		m_pPage_SM;
	CBasicTextButton*		m_pPage_EX;

	CBasicLineBoxEx*		m_pCTFBaseLineBoxHead;
	CBasicLineBoxEx*		m_pCTFBaseLineBoxBody;

	PlayerRankingDisplayPage*		m_pCtfRankingPage[nMAXPAGE];;
	PlayerRankingDisplayPage*		m_pCtfMyRankingPage;

	/*dmk14 player ranking update*/
	CBasicComboBox*				m_pComboBoxTypeOpen;
	CBasicComboBoxRollOver*		m_pComboBoxTypeRollOver;


	PlayerRankingDisplayPage*		CreateRankPage ( UIGUID ControlID, bool bMyRank );

public:
	PlayerRankingDisplay();
	~PlayerRankingDisplay();

	void	CreateSubControl ();
	CBasicTextButton*	CreateTextButton23 ( const char* szButton, UIGUID ControlID, const char* szText );
	CBasicTextButton*	CreateTextButton ( const char* szButton, UIGUID ControlID, const char* szText );
	virtual void Update ( int x, int y, BYTE LB, BYTE MB, BYTE RB, int nScroll, float fElapsedTime, BOOL bFirstControl );
	virtual	void TranslateUIMessage ( UIGUID ControlID, DWORD dwMsg );

public:	
	/*dmk14 player ranking update*/
	void	RefreshSwPRanking( bool bRankGold );
	void	SetVisiblePage(int page);
};