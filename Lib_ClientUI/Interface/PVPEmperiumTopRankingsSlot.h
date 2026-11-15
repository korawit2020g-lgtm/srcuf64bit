#pragma	once

#include "../../Lib_Engine/GUInterface/UIGroup.h"

#include "../../Lib_Client/G-Logic/GLPVPEmperiumData.h"
#include "../../Lib_Client/G-Logic/GLPVPEmperiumDefine.h"
#include "../../Lib_Client/G-Logic/GLCharDefine.h"

class CBasicTextBox;

class CPVPEmperiumTopRankingsSlot : public CUIGroup
{
private:
	enum
	{
		WOE_RESULT_RANK_GUILD = NO_ID + 1,
	};

public:
	CPVPEmperiumTopRankingsSlot ();
	virtual	~CPVPEmperiumTopRankingsSlot ();

public:
	void	CreateSubControl ();
	virtual HRESULT Render(LPDIRECT3DDEVICEQ pd3dDevice);

public:
	CBasicTextBox*	m_pTextRank;
	CBasicTextBox*	m_pTextName;

	CUIControl*		m_pSchoolImage[EMPERIUM_SCHOOL_SIZE];
	CUIControl*		m_pClassImage[GLCI_NUM_8CLASS];
	CUIControl*		m_pGuildImage;

	DWORD			m_dwClubID;
	DWORD			m_dwClubMarkVer;

public:
	void	ResetData();
	void	SetData( EMPERIUM_PLAYER_DATA* pData );

private:
	EMPERIUM_PLAYER_DATA*		m_pData;

};