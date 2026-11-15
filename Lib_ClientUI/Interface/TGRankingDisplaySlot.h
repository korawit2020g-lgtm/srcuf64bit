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
#include "GLCharDefine.h"
#include "./BasicTextBox.h"
#include "GLPVPTyrannyDefine.h"
#include "./BasicProgressBar.h"

class CBasicTextBox;
class CBasicLineBox;
class CBasicProgressBar;
class GLCLUB;

class CTGRankingDisplaySlot : public CUIGroup
{
public:
	CTGRankingDisplaySlot ();
	virtual	~CTGRankingDisplaySlot ();

public:
	void	CreateSubControl ();

protected:
	CUIControl*		CreateControl ( const char* szControl );
	CBasicTextBox*	CreateStaticControl ( char* szControlKeyword, CD3DFontPar* pFont, D3DCOLOR D3DCOLOR, int nAlign );
	
public:
	CBasicTextBox*	m_pTextRank;
	CBasicTextBox*	m_pTextClub;
	CBasicTextBox*	m_pTextScore;
	CUIControl*		m_pSelf;


public:
	void	DataReset();
	void	DataUpdate( int nNUM, std::string strClub, int nKILL, int nDEATH, DWORD dwCLUBID = CLUB_NULL );
	
};