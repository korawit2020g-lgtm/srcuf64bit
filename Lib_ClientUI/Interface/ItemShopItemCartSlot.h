

#pragma	once

#include "../Lib_Engine/GUInterface/UIGroup.h"
#include "GLdefine.h"
#include "GLCharData.h"

class CBasicLineBox;
class CBasicTextBox;
class CItemImage;

const DWORD UIMSG_ITEM_SHOP_SLOT_CART_IMAGE = UIMSG_USER1;

class	CItemShopItemCartSlot : public CUIGroup
{
	enum
	{
		ITEM_SHOP_SLOT_CART_IMAGE = NO_ID + 1,
	};


public:
	CItemShopItemCartSlot ();
	virtual	~CItemShopItemCartSlot ();

public:
	void	CreateSubControl ();

public:
	virtual	void TranslateUIMessage ( UIGUID ControlID, DWORD dwMsg );

private:
	CUIControl*		m_pSelectImage;
	//CBasicTextBox*	m_pTextName;
	//CBasicTextBox*	m_pTextPrice;
	CItemImage*		m_pItemImage;

private:
	ITEMSHOP  m_sItemShopItem;

public:
	void	ItemSet( ITEMSHOP sShopItem );
	void	ItemReset();
	void	ItemSelect( BOOL bSelect );
	ITEMSHOP	ItemGet()	{	return m_sItemShopItem;	}

};