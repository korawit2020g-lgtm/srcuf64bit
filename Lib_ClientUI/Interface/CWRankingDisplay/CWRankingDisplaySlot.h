#pragma	once

#include "../Lib_Engine/GUInterface/UIGroup.h"
#include "GLDefine.h"
#include "GLCharDefine.h"

class	CBasicLineBox;
class	CBasicLineBoxEx;
class	CBasicTextBoxEx;
class	CBasicTextBox;
struct  SCW_RANKING;

class	CCWRankingDisplaySlot : public CUIGroup
{
protected:
	enum
	{
		CW_MAX_SCHOOL		= 3,
		CW_MAX_CLASS		= 12,
	};

public:
	CCWRankingDisplaySlot ();
	virtual	~CCWRankingDisplaySlot ();

public:
	void	CreateSubControl();
	void	Init ( SCW_RANKING sCwRanking, int nIndex, std::string strName, WORD dwCharID, WORD wSchool, int nClass, WORD wKill, WORD wDeath, WORD wResu );
	void	ResetData();
	void	HideData();

public:
	virtual void Update ( int x, int y, BYTE LB, BYTE MB, BYTE RB, int nScroll, float fElapsedTime, BOOL bFirstControl );
	virtual HRESULT Render(LPDIRECT3DDEVICEQ pd3dDevice);

protected:
	CUIControl*		CreateControl ( char* szControl );
	CUIControl*		CreateControl ( const char* szControl, WORD wAlignFlag );
	CBasicTextBoxEx*	CreateStaticControl ( char* szControlKeyword, CD3DFontPar* pFont, D3DCOLOR dwColor, int nAlign );

private:
	CBasicLineBox*		CreateUILineBoxOuterBlank( char* szBaseControl );

private:
	CBasicTextBox*	m_pTextRank;
	CBasicTextBox*	m_pTextName;
	CBasicTextBox*	m_pTextScore;

	CBasicLineBox*	m_pLineBox;

	CUIControl*		m_pIconSchool[CW_MAX_SCHOOL];
	CUIControl*		m_pIconClass[CW_MAX_CLASS];
	CUIControl*		m_pIconGuild;

	SCW_RANKING		m_sCwRanking;
};