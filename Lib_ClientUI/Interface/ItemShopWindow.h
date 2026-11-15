#pragma	once

#include "UIWindowEx.h"
#include "GLCharDefine.h"
#include "GLCharData.h"

class	CBasicTextBoxEx;
class	CBasicScrollBarEx;
class	CBasicTextButton;
class	CBasicButton;

class	CItemShopItemSlot;
class   CItemShopRender;

class	CItemShopItemCartSlot;

class CItemShopWindow : public CUIWindowEx
{
public:
	enum
	{
		ITEM_SHOP_SELECTION_TEXTBOX = ET_CONTROL_NEXT,
		ITEM_SHOP_SELECTION_SCROLLBAR,
		ITEM_SHOP_PURCHASE_BUTTON,
		ITEM_SHOP_GIFT_BUTTON,
		ITEM_SHOP_PREV_BUTTON,
		ITEM_SHOP_NEXT_BUTTON,
		ITEM_SHOP_CONFIRM_BUTTON,
		ITEM_SHOP_BP_BUTTON,
		ITEM_SHOP_EP_BUTTON,
		ITEM_SHOP_ITEM00,
		ITEM_SHOP_ITEM01,
		ITEM_SHOP_ITEM02,
		ITEM_SHOP_ITEM03,
		ITEM_SHOP_ITEM04,
		ITEM_SHOP_ITEM05,
		ITEM_SHOP_ITEM06,
		ITEM_SHOP_ITEM07,
		ITEM_SHOP_ITEM08,
		ITEM_SHOP_ITEM09,
		ITEM_SHOP_ITEM10,
		ITEM_SHOP_ITEM11,
		ITEM_SHOP_ITEM12,
		ITEM_SHOP_ITEM13,


		ITEM_SHOP_CART00,
		ITEM_SHOP_CART01,
		ITEM_SHOP_CART02,
		ITEM_SHOP_CART03,
		ITEM_SHOP_CART04,
		ITEM_SHOP_CART05,
		ITEM_SHOP_CART06,
		ITEM_SHOP_CART07,
		ITEM_SHOP_CART08,
		ITEM_SHOP_CART09,
		ITEM_SHOP_ITEM_CART_RESET_BUTTON,
		ITEM_SHOP_CART_PURCHASE_BUTTON,
		ITEM_SHOP_CART_GIFT_BUTTON,
	};

	enum
	{
		ITEM_SHOP_MAX_ITEM = 14,
		ITEM_SHOP_MAX_CATEGORY = 14
	};

public:
	CItemShopWindow ();
	virtual	~CItemShopWindow ();

public:
	void	CreateSubControl ();


	CString				m_pItemName;

private:
	CBasicTextBoxEx*	m_pListTextBox;
	CBasicScrollBarEx*	m_pListScrollBar;
	CBasicTextButton*	m_pButtonPurchase;
	CBasicTextButton*	m_pButtonGift;
	CBasicButton*		m_pButtonPrev;
	CBasicButton*		m_pButtonNext;
	CBasicTextBox*		m_pTextPage;
	//CBasicTextBox*		m_pTextStaticBattlePoint;
	//CBasicTextBox*		m_pTextStaticEPoint;
	CBasicTextBox*		m_pTextBalanceGPoint;
	CBasicTextBox*		m_pTextBalanceEPoint;
	CItemShopItemSlot*	m_pItemSlot[ITEM_SHOP_MAX_ITEM];
	CBasicButton*		m_pGPointItemButton;
	CBasicTextBox*		m_pGPointItemText;
	CBasicButton*		m_pEPointItemButton;
	CBasicTextBox*		m_pEPointItemText;
	CBasicButton*		m_pBuyConfirm;
	CBasicTextBox*		m_pBuyConfirmText;
	bool				bItemShopConfirm;

	CItemShopRender*	m_pRender;

private:
	void	ClearRender();
	void	PurchaseSelectedItem();
	void	StartPreview( SITEMCUSTOM sItem );
private:
	int	m_nSelectIndexType;
	int	m_nCurrentPage;
	SNATIVEID	m_sSelectItem;
	CString		m_strItemNum;
	SNATIVEID	m_sCrow;
	int m_nMaxPage;
	bool bShowGPointItem;
	bool bShowEPointItem;

	int m_nBackPage;
	int m_nBackType;
	int m_nBackItem;

private:
	//SITEM_SHOP_TYPE_MAP	m_mapType;
	ITEMMAPSHOP	m_mapItem;
	VECITEMSHOP	m_vecItem;
	WORD				m_wShopType;

public:
	void InitShop( bool bReset );
	void ResetShop();
	void SelectType( DWORD dwType );
	void ShowItem( int nPage );
	void SelectItem( int nSelect );
	const CString& GetPurKey() { return m_strItemNum; }

private:

	CBasicTextBox*		m_pTextTotalGPoint;
	CBasicTextBox*		m_pTextTotalEPoint;
	CBasicTextButton*	m_pButtonCartPurchase;
	CBasicTextButton*	m_pButtonCartGift;
	CBasicButton*		m_pButtonResetCart;
	CItemShopItemCartSlot*	m_pItemCartSlot[ITEMSHOP_MAX_CART];

	BOOL				m_bCartMode;
	std::vector<DWORD>	m_vecItemCart;
	//std::vector<std::string>	m_vecItemCart;

	void AddToCart( int nItem );
	void DeleteFromCart( int nItem );
	void UpdateCart();
	BOOL CheckCart( BOOL bGift=FALSE );

public:

	BOOL IsCartMode()	{ return m_bCartMode; }
	std::vector<DWORD> GetItemCart() { return m_vecItemCart; }
	//std::vector<std::string> GetItemCart() { return m_vecItemCart; }

	/*ufdev gifted list*/
	void SetPendingGiftSend( const CString& strRecipient );
	BOOL HasPendingGiftSend()	{ return m_bPendingGiftSend; }
	void ShowPendingGiftSendResult();
	void ClearPendingGiftSend();
	void ShowGiftSendResult( const CString& strRecipient, SNATIVEID* pItemID );
	void ClearCartAfterGift();

private:
	BOOL			m_bPendingGiftSend;
	CString			m_strPendingGiftRecipient;
	SNATIVEID		m_sPendingGiftItem;

public:
	virtual	void Update ( int x, int y, BYTE LB, BYTE MB, BYTE RB, int nScroll, float fElapsedTime, BOOL bFirstControl );
	virtual	void TranslateUIMessage ( UIGUID ControlID, DWORD dwMsg );
	virtual	void SetVisibleSingle ( BOOL bVisible );
};