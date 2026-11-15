#pragma	once

#include "UIWindowEx.h"
#include "../Lib_Engine/GUInterface/UIGroup.h"
#include "BasicTextBox.h"      // สำหรับ CBasicTextBox
#include "BasicTextButton.h"   // สำหรับ CBasicTextButton
#include "GLInventory.h"
class	CInventoryPage;
class	CInventoryPageWear;
class	CInventoryPageWearEx;
class	CBasicButton;

class	CInventoryWindow : public CUIWindowEx
{
protected:
	enum
	{
		INVENTORY_MONEY_BUTTON = ET_CONTROL_NEXT,
		INVENTORY_PAGE,
		INVENTORY_PAGEWEAR,
		INVENTORY_PAGEWEAR_EX,
		INVENTORY_SORT_BUTTON,
		INVENTORY_PAGE_BUTTON_1,
		INVENTORY_PAGE_BUTTON_2,
		INVENTORY_PAGE_BUTTON_3,
		INVENTORY_PAGE_BUTTON_4,
		INVENTORY_PAGE_BUTTON_5,
		INVENTORY_VNGAINSYS_BUTTON
	};

private:
	CInventoryPage*		m_pPage;
	CInventoryPageWear*	m_pPageWear;
	CInventoryPageWearEx* m_pPageWearEx;

	CBasicTextBox*		m_pMoneyTextBox;
	CBasicTextButton* pButtonSort;
	CBasicButton* m_pPageButton[EM_INVEN_PAGE_COUNT];
	int		m_nInventoryPage;
	BOOL	m_bPageBarSized;

	WORD	m_wSplitItemPosX;
	WORD	m_wSplitItemPosY;
	BOOL	m_bSplitItem;

	int		m_nONE_VIEW_SLOT;

public:
	CInventoryWindow ();
	virtual	~CInventoryWindow ();

public:
	void	CreateSubControl ();

public:
	float fSortTimer;
	void	GetSplitPos ( WORD* pwPosX, WORD* pwPosY );
	void	SetSplitPos ( WORD wPosX, WORD wPosY );

	void	SetArmSwapTabButton( BOOL bArmSub );
	CBasicTextButton*	CreateTextButton24 ( const char* szButton, UIGUID ControlID, const char* szText );
	void	SelectInventoryPage ( int nPage );
	


public:
	virtual	void Update ( int x, int y, BYTE LB, BYTE MB, BYTE RB, int nScroll, float fElapsedTime, BOOL bFirstControl );
	virtual	void TranslateUIMessage ( UIGUID ControlID, DWORD dwMsg );
	virtual	void SetVisibleSingle ( BOOL bVisible );


private:
	void	SetMoney ( LONGLONG Money );

public:
	void	SetOneViewSlot ( const int& nONE_VIEW_SLOT );
	const int& GetOneViewSlot () const						{ return m_nONE_VIEW_SLOT; }
};
