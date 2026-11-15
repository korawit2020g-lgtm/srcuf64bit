#pragma	once

#include "../Lib_Engine/GUInterface/UIGroup.h"
#include "GLDefine.h"
#include "GLCharDefine.h"
#include "GLCharData.h"


class	CBasicLineBox;
class	CBasicLineBoxEx;
class	CBasicTextBoxEx;

class	CPlayerKillSlot : public CUIGroup
{
protected:
	enum
	{
		nSCHOOLMARK		= 3,
	};

public:
	CPlayerKillSlot ();
	virtual	~CPlayerKillSlot ();

public:
	void	CreateSubControl();
	void	Init( SPLAYER_KILL_FEED sKILLFEED );

protected:
	CUIControl*		CreateControl ( const char* szControl );
	CBasicTextBoxEx*	CreateStaticControl ( char* szControlKeyword, CD3DFontPar* pFont, D3DCOLOR dwColor, int nAlign );

private:
	CUIControl*					m_pLineBoxBG;

	CBasicTextBoxEx*			m_pPlayerKiller;
	CBasicTextBoxEx*			m_pPlayerVictim;
	CUIControl*					m_pKillIco;
	CUIControl*					m_pSchoolKiller[nSCHOOLMARK];
	CUIControl*					m_pSchoolVictim[nSCHOOLMARK];
	CUIControl*					m_pClassImgKiller[ GLCI_NUM_6CLASS ];
	CUIControl*					m_pClassImgVictim[ GLCI_NUM_6CLASS ];
};