/*!
 * \file PVPEmperiumRankings.h
 *
 * \author CNDev
 * \date August 2023
 *
 * 
 */

#pragma	once

#include "./UIWindowEx.h"

class CMultiModeButton;
class CBasicTextButton;
class CPVPEmperiumRankingPage;
class CBasicTextBox;

class	CPVPEmperiumRankings : public CUIWindowEx
{

	enum
	{
		EMPERIUM_RANK_BUTTON_ALL = ET_CONTROL_NEXT,
		EMPERIUM_RANK_BUTTON_SG,
		EMPERIUM_RANK_BUTTON_MP,
		EMPERIUM_RANK_BUTTON_PHX,

		EMPERIUM_RANK_PAGE_ALL,
		EMPERIUM_RANK_PAGE_SG,
		EMPERIUM_RANK_PAGE_MP,
		EMPERIUM_RANK_PAGE_PHX,

		EMPERIUM_RANK_BUTTON_CLOSE,
	};

	enum
	{
		EMPERIUM_RANK_ALL,
		EMPERIUM_RANK_SG,
		EMPERIUM_RANK_MP,
		EMPERIUM_RANK_PHX,
		EMPERIUM_RANK_SIZE,
	};

public:
	CPVPEmperiumRankings ();
	virtual ~CPVPEmperiumRankings ();

public:
	void	CreateSubControl ();
	CMultiModeButton*	CreateTabButton( const char* szButtonBox, const char* szButtonText, UIGUID ControlID );

public:
	virtual	void SetVisibleSingle ( BOOL bVisible );
	virtual	void TranslateUIMessage ( UIGUID cID, DWORD dwMsg );
	virtual void Update ( int x, int y, BYTE LB, BYTE MB, BYTE RB, int nScroll, float fElapsedTime, BOOL bFirstControl );
public:
	CMultiModeButton*		m_pButtonRank[EMPERIUM_RANK_SIZE];
	CPVPEmperiumRankingPage*	m_pPageRanking[EMPERIUM_RANK_SIZE];
	CBasicTextButton*		m_pButtonClose;
	CBasicTextBox*			m_pInfoExit;
	float		m_fUpdateTime;

public:
	int m_nPage;

public:
	void	SetVisiblePage( int nPage );
	void	UpdateRankings();
};