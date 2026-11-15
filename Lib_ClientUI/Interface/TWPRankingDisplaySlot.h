/*!
 * \file CdmRankingDisplaySlot.h
 *
 * \author Juver
 * \date January 2018
 *
 * 
 */

#pragma	once

#include "../Lib_Engine/GUInterface/UIGroup.h"

#include "./BasicTextBox.h"
#include "GLPVPTyrannyDefine.h"
#include "./BasicProgressBar.h"

class CBasicTextBox;
class CBasicLineBox;
class CBasicProgressBar;

class CTWPRankingDisplaySlot : public CUIGroup
{
public:
	CTWPRankingDisplaySlot ();
	virtual	~CTWPRankingDisplaySlot ();

public:
	void	CreateSubControl ();

protected:
	CUIControl*		CreateControl ( const char* szControl );
	CBasicTextBox*	CreateStaticControl ( char* szControlKeyword, CD3DFontPar* pFont, D3DCOLOR D3DCOLOR, int nAlign );
	
public:
	CBasicTextBox*	m_pTextRank;
	CBasicTextBox*	m_pTextNamePlayer;
	CBasicTextBox*	m_pTextScore;
	CUIControl*		m_pSelf;


public:
	void	DataReset();
	void	DataUpdate( int nRank, std::string strName, int wKill, int wDeath, DWORD dwCHARID = UINT_MAX );
	
};