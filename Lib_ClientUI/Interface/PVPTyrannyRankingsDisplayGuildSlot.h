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

class CPVPTyrannyRankingsDisplayGuildSlot : public CUIGroup
{
private:
	enum
	{
	};

public:
	CPVPTyrannyRankingsDisplayGuildSlot ();
	virtual	~CPVPTyrannyRankingsDisplayGuildSlot ();

public:
	void	CreateSubControl ();
	virtual HRESULT Render(LPDIRECT3DDEVICEQ pd3dDevice);

public:
	CBasicTextBox*	m_pTextRank;
	CBasicTextBox*	m_pTextClub;
	CBasicTextBox*	m_pTextScoreKill;
	CBasicTextBox*	m_pTextScoreDeath;
	CBasicTextBox*	m_pTextScoreResu;


private:
	STYRANNY_CLUB_RANK	m_sTyrannyClubRank;
	CUIControl*		m_pIconGuild;
	CUIControl*		m_pIconKill;
	CUIControl*		m_pIconDeath;
	CUIControl*		m_pIconResu;

	CBasicLineBox*	m_pLineBox;


public:
	void	ResetData();
	void	SetData( STYRANNY_CLUB_RANK sTyrannyClubRank, int nRank, std::string strClub, DWORD dwClubID, WORD wGuMarkVer, WORD wKill, WORD wDeath, WORD wResuNum );

};