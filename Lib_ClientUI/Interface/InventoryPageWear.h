#pragma	once

#include "../Lib_Engine/GUInterface/UIGroup.h"
#include "GLItem.h"

const DWORD UIMSG_MOUSEIN_WEARSLOT = UIMSG_USER1;
////////////////////////////////////////////////////////////////////

class	CItemImage;
class	CBasicButton;

class	CInventoryPageWear : public CUIGroup
{
private:
static	const	int	nOUTOFRANGE;

private:
	enum
	{
		ITEM_IMAGE0 = NO_ID + 1,
		ITEM_IMAGE1,
		ITEM_IMAGE2,
		ITEM_IMAGE3,
		ITEM_IMAGE4,
		ITEM_IMAGE5,
		ITEM_IMAGE6,
		ITEM_IMAGE7,
		ITEM_IMAGE8,
		ITEM_IMAGE9,
		ITEM_IMAGE10,
		ITEM_IMAGE11,
		ITEM_IMAGE12,
		ITEM_IMAGE13, // Add slot Belt
		ITEM_IMAGE14, /*ufdev glasses wear slot*/
		ITEM_IMAGE15, /*ufdev armor wear slot*/
		ITEM_IMAGE16, /*card wear slot*/

		ITEM_IMAGE_SIZE = 17, /*card wear slot*/

		/*equipment lock, Juver, 2018/01/16 */
		BUTTON_KEY_LOCK,
		BUTTON_KEY_UNLOCK,
	};

public:
	CInventoryPageWear ();
	virtual	~CInventoryPageWear ();

public:
	void	CreateSubControl ( int nClassType );

private:
	CUIControl*	CreateControl ( const char* szControl );
	CItemImage*	CreateItemImage ( const char* szControl, UIGUID ControlID );

public:
	void	SetItemIndex ( int nIndex )				{ m_nIndex = nIndex; }
	int		GetItemIndex ()							{ return m_nIndex; }

	EMSLOT	GetItemSlot ();

public:
	void	LoadItem ( int nIndex, SITEMCUSTOM& ref_sItemCustom );
	SITEMCUSTOM&	GetItem ( int nIndex );
	void	UnLoadItem ( int nIndex );

public:
	virtual void Update ( int x, int y, BYTE LB, BYTE MB, BYTE RB, int nScroll, float fElapsedTime, BOOL bFirstControl );
	virtual	void TranslateUIMessage ( UIGUID ControlID, DWORD dwMsg );

public:
	EMSLOT	IMAGE2EMSLOT ( int nIndex );

private:
	CUIControl*		m_pMouseOver;

//	CUIControl*		m_pSlotDisplay;
//	CUIControl*		m_pSlotBlockDisplay;

private:
	CUIControl*	m_pSlotDisplay[ITEM_IMAGE_SIZE];
	CItemImage*	m_pItemImage[ITEM_IMAGE_SIZE];
	SITEMCUSTOM	m_ItemCustomArray[ITEM_IMAGE_SIZE];

	/*equipment lock, Juver, 2018/01/16 */
	CBasicButton*	m_pButtonLock;
	CBasicButton*	m_pButtonUnlock;

private:
	int		m_nIndex;	
};
