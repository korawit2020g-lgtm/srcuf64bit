#pragma	once

#include "UIWindowEx.h"

/* 7-13-23 Tyranny War Ranking System - ufdev */

class CBasicTextButton;
class CPVPTyrannyRankingsDisplay;
class CPVPTyrannyRankingsDisplayResu;
class CPVPTyrannyRankingsDisplayGuild;

class	CPVPTyrannyRankingsDisplayMain : public CUIWindowEx
{
	enum
	{
		BUTTON_RANKING_PLAYER = ET_CONTROL_NEXT,
		BUTTON_RANKING_PLAYER_RESU,
		BUTTON_RANKING_GUILD,

		PAGE_RANKING_PLAYER,
		PAGE_RANKING_PLAYER_RESU,
		PAGE_RANKING_GUILD,
	};

	enum
	{
		WINDOW_RANKING_PLAYER			= 0,
		WINDOW_RANKING_PLAYER_RESU		= 1,
		WINDOW_RANKING_GUILD			= 2,
	};

public:
	CPVPTyrannyRankingsDisplayMain ();
	virtual ~CPVPTyrannyRankingsDisplayMain ();

public:
	void	CreateSubControl ();
	CBasicTextButton*	CreateTextButton19 ( char* szButton, UIGUID ControlID, char* szText );

public:
	CBasicTextButton*		m_pButtonRankingPlayer;
	CBasicTextButton*		m_pButtonRankingPlayerResu;
	CBasicTextButton*		m_pButtonRankingGuild;

	CPVPTyrannyRankingsDisplay*				m_pPageRankingPlayer;
	CPVPTyrannyRankingsDisplayResu*			m_pPageRankingPlayerResu;
	CPVPTyrannyRankingsDisplayGuild*		m_pPageRankingGuild;

public:
	int		m_nPage;

public:
	virtual	void SetVisibleSingle ( BOOL bVisible );
	virtual	void TranslateUIMessage ( UIGUID cID, DWORD dwMsg );

public:
	void	OpenPage( int nPage );
	void	RefreshPage();
};