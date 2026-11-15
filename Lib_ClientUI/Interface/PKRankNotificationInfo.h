#pragma	once

#include "../Lib_Engine/GUInterface/UIGroup.h"

#include "GLCharDefine.h"
#include "PKRankData.h"

class CSkillImage;
class CBasicTextBoxEx;
class CBasicLineBox;
class CBasicAnimationBox;


class CPKRankNotificationInfo : public CUIGroup
{
	enum
	{
		RANK_INFO_ICON_SCHOOL = 3,
		RANK_INFO_ICON_CLASS = GLCI_NUM_6CLASS,
	};

public:
	CPKRankNotificationInfo();
	virtual ~CPKRankNotificationInfo();

public:
	void CreateSubControl();

public:
	virtual	void TranslateUIMessage( UIGUID cID, DWORD dwMsg );
	virtual HRESULT Render(LPDIRECT3DDEVICEQ pd3dDevice);
	virtual	void SetVisibleSingle ( BOOL bVisible );
	virtual	void Update ( int x, int y, BYTE LB, BYTE MB, BYTE RB, int nScroll, float fElapsedTime, BOOL bFirstControl );

private:
	LPDIRECT3DDEVICEQ	m_pd3dDevice;

	CSkillImage* m_pKillingSkillIcon;
	SNATIVEID m_sDisplayedSkill;
	bool m_bSkillIconValid;
	SPK_HISTORY		m_sPKHistory;

public:
	CUIControl*		m_pClassIconKiller[RANK_INFO_ICON_CLASS];
	CUIControl*		m_pSchoolIconKiller[RANK_INFO_ICON_SCHOOL];

	CUIControl*		m_pClassIconKilled[RANK_INFO_ICON_CLASS];
	CUIControl*		m_pSchoolIconKilled[RANK_INFO_ICON_SCHOOL];

	CBasicTextBoxEx*	m_pNameKiller;
	CBasicTextBoxEx*	m_pNameKilled;

	CBasicLineBox*		m_pLineBox;
	CUIControl*			m_pKillIcon;
	CUIControl*			m_pResuIcon;

	CUIControl*			m_pKillerGuildIcon;
	CUIControl*			m_pKilledGuildIcon;


	/*
	CUIControl*			m_pLineBoxStyleOne;
	CUIControl*			m_pLineBoxStyleTwo;
	CUIControl*			m_pLineBoxStyleThree;
	CUIControl*			m_pLineBoxStyleFour;
	CUIControl*			m_pLineBoxStyleFive;
	CUIControl*			m_pLineBoxStyleSix;
	*/

	CBasicAnimationBox*		m_pLineBoxStyleOne;
	CBasicAnimationBox*		m_pLineBoxStyleTwo;
	CBasicAnimationBox*		m_pLineBoxStyleThree;
	CBasicAnimationBox*		m_pLineBoxStyleFour;
	CBasicAnimationBox*		m_pLineBoxStyleFive;
	CBasicAnimationBox*		m_pLineBoxStyleSix;

public:
	void SetData( SPK_HISTORY sHistory );

};