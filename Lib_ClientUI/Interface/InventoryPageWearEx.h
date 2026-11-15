#pragma	once

#include "../Lib_Engine/GUInterface/UIGroup.h"
#include "GLItem.h"

////////////////////////////////////////////////////////////////////
//	????? ????? ????
const DWORD UIMSG_MOUSEIN_WEARSLOTEX = UIMSG_USER1;
////////////////////////////////////////////////////////////////////

class CItemImage;
class CBasicTextButton;
class CBasicButton;

class	CInventoryPageWearEx : public CUIGroup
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
		ITEM_IMAGE13,
		ITEM_IMAGE14,
		ITEM_IMAGE15, /*ufdev glasses wear slot*/
		ITEM_IMAGE16, /*ufdev armor wear slot*/

		ITEM_IMAGE_SIZE = 17, /*ufdev armor wear slot*/
	
		TEXT_A_BUTTON,
		TEXT_B_BUTTON,

		/*equipment lock, Juver, 2018/01/16 */
		BUTTON_KEY_LOCK,
		BUTTON_KEY_UNLOCK,
	};

public:
	CInventoryPageWearEx ();
	virtual	~CInventoryPageWearEx ();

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

	void SetTabButton( BOOL bMain ); // ???? ????

public:
	virtual void Update ( int x, int y, BYTE LB, BYTE MB, BYTE RB, int nScroll, float fElapsedTime, BOOL bFirstControl );
	virtual	void TranslateUIMessage ( UIGUID ControlID, DWORD dwMsg );

public:
	EMSLOT	IMAGE2EMSLOT ( int nIndex );

private:
	CUIControl*		m_pMouseOver;

	CBasicTextButton* m_pAButton;
	CBasicTextButton* m_pBButton;

	CUIControl*		m_pARHandSlot;
	CUIControl*		m_pALHandSlot;
	CUIControl*		m_pBRHandSlot;
	CUIControl*		m_pBLHandSlot;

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