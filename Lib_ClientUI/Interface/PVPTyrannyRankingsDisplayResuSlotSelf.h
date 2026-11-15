/*!
 * \file PVPTyrannyRankingsDisplayGuildSlot.h
 *
 * \author ufdev
 * \date July 2023
 *
 * 
 */

#pragma	once

#include "../Lib_Engine/GUInterface/UIGroup.h"

#include "GLPVPTyrannyDefine.h"

/* 7-13-23 Tyranny War Ranking System - ufdev */

class CBasicTextBox;
class CBasicLineBox;

class CPVPTyrannyRankingsDisplayResuSlotSelf : public CUIGroup
{
private:
	enum
	{
		PVP_TYRANNY_RANKING_DISPLAY_ICON_CLASS = GLCI_NUM_8CLASS,
	};

public:
	CPVPTyrannyRankingsDisplayResuSlotSelf ();
	virtual	~CPVPTyrannyRankingsDisplayResuSlotSelf ();

public:
	void	CreateSubControl ();
	virtual HRESULT Render(LPDIRECT3DDEVICEQ pd3dDevice);

public:
	CBasicTextBox*	m_pTextRank;
	CBasicTextBox*	m_pTextName;
	CBasicTextBox*	m_pTextScoreKill;
	CBasicTextBox*	m_pTextScoreDeath;
	CBasicTextBox*	m_pTextScoreResu;

	CBasicLineBox*	m_pLineBox;


private:
	CUIControl*		m_pIconGuild;
	CUIControl*		m_pIconKill[PVP_TYRANNY_RANKING_DISPLAY_ICON_CLASS];
	CUIControl*		m_pIconDeath;
	CUIControl*		m_pIconResu;
	CUIControl*		m_pIconClass[PVP_TYRANNY_RANKING_DISPLAY_ICON_CLASS];


public:
	void	ResetData();
	void	SetData( int nRank, std::string strName, DWORD dwCharID, int nChaClass,
		WORD wKill, WORD wDeath, WORD wResuNum );

};