/*!
 * \file CWRankingDisplaySlot.h
 *
 * \author ufdev
 * \date September 2023
 *
 * 
 */

#pragma	once

#include "../Lib_Engine/GUInterface/UIGroup.h"

#include "GLCharDefine.h"

class CBasicTextBox;
class CBasicTextBoxEx;
class CBasicLineBox;
struct  SCW_RANKING;

class CCWRankingDisplaySlotSelf : public CUIGroup
{
private:
	enum
	{
		CW_MAX_SCHOOL		= 3,
		CW_MAX_CLASS		= 12,
	};

public:
	CCWRankingDisplaySlotSelf ();
	virtual	~CCWRankingDisplaySlotSelf ();

public:
	void	CreateSubControl ();
	virtual HRESULT Render(LPDIRECT3DDEVICEQ pd3dDevice);

protected:
	CUIControl*		CreateControl ( char* szControl );
	CUIControl*		CreateControl ( const char* szControl, WORD wAlignFlag );
	CBasicTextBoxEx*	CreateStaticControl ( char* szControlKeyword, CD3DFontPar* pFont, D3DCOLOR dwColor, int nAlign );


private:
	CBasicTextBox*	m_pTextRank;
	CBasicTextBox*	m_pTextName;
	CBasicTextBox*	m_pTextScore;

	CBasicLineBox*	m_pLineBox;

	CUIControl*		m_pIconSchool[CW_MAX_SCHOOL];
	CUIControl*		m_pIconClass[CW_MAX_CLASS];
	CUIControl*		m_pIconGuild;

	SCW_RANKING		m_sCwRanking;

public:
	void	ResetData();
	void	HideData();
	void	Init( SCW_RANKING sCwRanking, int nRank, std::string strName, DWORD dwCharID, int nChaClass, WORD wSchool,
		WORD wKill, WORD wDeath, WORD wResuNum );

};