#pragma	once

#include "../Lib_Engine/GUInterface/UIGroup.h"
#include "../../Lib_Client/G-Logic/GLPVPEmperiumData.h"
#include "../../Lib_Client/G-Logic/GLPVPEmperiumDefine.h"
#include "../../Lib_Client/G-Logic/GLCharDefine.h"

class CBasicTextBox;

class CPVPEmperiumRankingPageSlot : public CUIGroup
{
private:
	enum
	{
		WOE_RESULT_RANK_GUILD = NO_ID + 1,
	};

public:
	CPVPEmperiumRankingPageSlot ();
	virtual	~CPVPEmperiumRankingPageSlot ();

public:
	void	CreateSubControl( BOOL bSelf );
	virtual HRESULT Render(LPDIRECT3DDEVICEQ pd3dDevice);

public:
	CBasicTextBox*	m_pTextRank;
	CBasicTextBox*	m_pTextName;
	CBasicTextBox*	m_pTextDamage;
	CBasicTextBox*	m_pTextHeal;
	CBasicTextBox*	m_pTextKill;
	CBasicTextBox*	m_pTextDeath;
	CBasicTextBox*	m_pTextResu;
	CBasicTextBox*	m_pTextScore;
	CBasicTextBox*	m_pTextPoint;

	CUIControl*		m_pSchoolImage[EMPERIUM_SCHOOL_SIZE];
	CUIControl*		m_pClassImage[GLCI_NUM_8CLASS];
	CUIControl*		m_pGuildImage;

	DWORD			m_dwClubID;
	DWORD			m_dwClubMarkVer;

public:
	BOOL	m_bSelf;
	void	ResetData();
	void	SetData( EMPERIUM_PLAYER_DATA* pData, BOOL bTotal );
};