/*!
 * \file PVPEmperiumTopRankings.h
 *
 * \author CNDev
 * \date August 2023
 *
 * 
 */

#pragma	once

#include "UIWindowEx.h"

#include "../../Lib_Client/G-Logic/GLPVPEmperiumDefine.h"

class CPVPEmperiumTopRankingsSlot;
class CBasicTextButton;
class CBasicTextBox;

class	CPVPEmperiumTopRankings : public CUIWindowEx
{
	enum
	{
		EMPERIUM_TOPRANK_BUTTON_CLOSE = ET_CONTROL_NEXT,
		EMPERIUM_TOPRANK_RANKING_SLOT_0,
		EMPERIUM_TOPRANK_RANKING_SLOT_1,
		EMPERIUM_TOPRANK_RANKING_SLOT_2,
		EMPERIUM_TOPRANK_RANKING_SLOT_3,
		EMPERIUM_TOPRANK_RANKING_SLOT_4,
		EMPERIUM_TOPRANK_RANKING_SLOT_5,
		EMPERIUM_TOPRANK_RANKING_SLOT_6,
		EMPERIUM_TOPRANK_RANKING_SLOT_7,
		EMPERIUM_TOPRANK_RANKING_SLOT_8,
		EMPERIUM_TOPRANK_RANKING_SLOT_9,
	};

public:
	CPVPEmperiumTopRankings ();
	virtual ~CPVPEmperiumTopRankings ();

public:
	void	CreateSubControl ();
	CBasicTextBox*	CreateUITextBox( const char* szControl, CD3DFontPar* pFont, int nTextAlign );

public:
	CBasicTextBox*		m_pRankText;
	CBasicTextBox*		m_pSchoolText;
	CBasicTextBox*		m_pGuildText;
	CBasicTextBox*		m_pClassText;
	CBasicTextBox*		m_pNameText;

	CPVPEmperiumTopRankingsSlot*	m_pSlot[EMPERIUM_MINI_RANKING_NUM];

	CBasicTextButton*	m_pButtonClose;

public:
	virtual	void SetVisibleSingle ( BOOL bVisible );
	virtual	void TranslateUIMessage ( UIGUID cID, DWORD dwMsg );

public:
	void	SetVisiblePage( int nPage );
	void	UpdateRankings();
};