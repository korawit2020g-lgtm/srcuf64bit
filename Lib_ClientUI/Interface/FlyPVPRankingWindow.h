#pragma	once

#include "./UIWindowEx.h"

class	CBasicTextButton;
class	CTGRankingDisplay;
class	CTWPRankingDisplay;


class	CFlyPVPRankingDisplay : public CUIWindowEx
{
public:
	enum
	{
		FLY_PVP_RANKING_PLAYER = ET_CONTROL_NEXT,
		FLY_PVP_RANKING_CLUB,
	};

public:
	CFlyPVPRankingDisplay ();
	virtual	~CFlyPVPRankingDisplay ();

public:
	CBasicTextButton*	CreateTextButton ( char* szButton, UIGUID ControlID, char* szText );
	void CreateSubControl ();

private:
	void	ChangePage ( const UIGUID& cSetVisiblePage );

private:
	int								m_nActivePage;
	CUIControl*						m_pBackGround;
	CBasicTextButton*				m_pButtonPlayer;
	CBasicTextButton*				m_pButtonClub;
	CTWPRankingDisplay*				m_pPagePlayerRankPage;
	CTGRankingDisplay*				m_pPageClubRankPage;

public:
	virtual	void TranslateUIMessage ( UIGUID ControlID, DWORD dwMsg );
	virtual	void SetVisibleSingle ( BOOL bVisible );

public:
	void	RefreshRanking();

};