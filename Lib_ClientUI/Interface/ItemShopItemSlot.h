

#pragma	once

#include "../Lib_Engine/GUInterface/UIGroup.h"
#include "../Lib_Engine/G-logic/GLdefine.h"
#include "GLCharData.h"

class CBasicLineBox;
class CBasicTextBox;
class CBasicTextButton;
class CItemImage;

const DWORD UIMSG_ITEM_SHOP_SLOT_ITEM_IMAGE = UIMSG_USER1;
const DWORD UIMSG_ITEM_SHOP_SLOT_BUY = UIMSG_USER2;

class	CItemShopItemSlot : public CUIGroup
{
	enum
	{
		ITEM_SHOP_SLOT_ITEM_IMAGE = NO_ID + 1,
		ITEM_SHOP_SLOT_BUY,
	};


public:
	CItemShopItemSlot ();
	virtual	~CItemShopItemSlot ();

public:
	void	CreateSubControl ();
	void	LayoutWideCard ();

public:
	virtual	void TranslateUIMessage ( UIGUID ControlID, DWORD dwMsg );

private:
	CUIControl*		m_pSelectImage;
	CBasicTextBox*	m_pTextName;
	CBasicTextBox*	m_pTextPrice;
	CBasicTextBox*	m_pTextDPrice;

	CBasicTextBox*	m_pTextStock;
	CBasicTextBox*	m_pTextDiscount;

	CUIControl*		m_pDiscountImage;
	CUIControl*		m_pDiscountBanner;

	CItemImage*		m_pItemImage;
	CBasicTextButton* m_pBuyButton;

private:
	ITEMSHOP  m_sItemShopItem;

public:
	void	ItemSet( ITEMSHOP sShopItem );
	void	ItemReset();
	void	ItemSelect( BOOL bSelect );
	ITEMSHOP	ItemGet()	{	return m_sItemShopItem;	}

};