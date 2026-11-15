#pragma	once

#include "../Lib_Engine/GUInterface/UIGroup.h"
#include "GLDefine.h"

class CPetSkillImage;

class CPetQuickSkillSlot2 : public CUIGroup
{
protected:
	enum
	{
		QUICK_SKILL_MOUSE_OVER = NO_ID + 1,
	};

public:
	CPetQuickSkillSlot2 ();
	virtual	~CPetQuickSkillSlot2 ();

public:
	virtual	void	CreateSubControl ();

public:
	UIRECT	GetAbsPosSkillImage();

protected:	
	void	CreateSkillImage ();
	void	CreateMouseOver ();
	void	UpdateSlot( SNATIVEID sNativeID );

public:
	virtual void	Update ( int x, int y, BYTE LB, BYTE MB, BYTE RB, int nScroll, float fElapsedTime, BOOL bFirstControl );

public:
	void SetSkillSlotC(BOOL value) { m_bSkillSlotC = value; }

private:
	BOOL m_bSkillSlotC;
	CPetSkillImage*		m_pSkillImage;

protected:
	CUIControl*			m_pSkillMouseOver;

private:
	LPDIRECT3DDEVICEQ	m_pd3dDevice;
};
