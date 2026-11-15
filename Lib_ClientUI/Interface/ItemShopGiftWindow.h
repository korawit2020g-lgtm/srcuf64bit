#pragma	once

#include "UIWindowEx.h"

/*10-6-2023 Item Shop Gifting System - ufdev*/

//	����� �޽��� ����
const DWORD UIMSG_EDIT_END1 = UIMSG_USER1;
const DWORD UIMSG_ADDNAME_TO_CHATBOX1 = UIMSG_USER2;

const DWORD UIMSG_RECEIVE_NOTE_VISIBLE1 = UIMSG_USER3;
const DWORD UIMSG_WRITE_NOTE_VISIBLE1 = UIMSG_USER4;

class	CItemShopGiftPage;
class	CBasicTextButton;
class   CBasicTextBox;
struct	SFRIEND;

class	CItemShopGiftWindow : public CUIWindowEx
{
	enum
	{
		FRIEND_NORMAL_TAB_BUTTON = ET_CONTROL_NEXT,
		FRIEND_BLOCK_TAB_BUTTON,
		RECEIVE_TAB_BUTTON,
		SEND_TAB_BUTTON,

		FRIEND_NORMAL_PAGE,
		FRIEND_BLOCK_PAGE,
		FRIEND_INBOX_PAGE,
		FRIEND_SENT_PAGE,
	};

public:
	CItemShopGiftWindow ();
	virtual ~CItemShopGiftWindow ();

public:
	void	CreateSubControl ();

public:
	virtual	void SetVisibleSingle ( BOOL bVisible );

public:
	void	LoadFriendList ();

	void	ADD_FRIEND_NAME_TO_EDITBOX ( const CString& strName );
	void	ADD_FRIEND ( const CString& strName );

	const CString& GET_FRIEND_NAME() const;
	const CString& GET_BLOCK_NAME() const;

public:
	void	EDIT_END ();

private:
	CBasicTextButton*	CreateTextButton19 ( char* szButton, UIGUID ControlID , char* szText );	
	CBasicTextBox*		CreateStaticControl ( char* szConatrolKeyword, CD3DFontPar* pFont, int nAlign, const UIGUID& cID = NO_ID );

private:
	void	ChangePage ( const UIGUID& cSetVisiblePage );

public:
	virtual	void	TranslateUIMessage ( UIGUID cID, DWORD dwMsg );

private:
	CBasicTextButton*	m_pNORMAL_TAB_BUTTON;
	CBasicTextButton*	m_pBLOCK_TAB_BUTTON;
	CBasicTextButton*	m_pRECEIVE_TAB_BUTTON;
	CBasicTextButton*	m_pSEND_TAB_BUTTON;

	CItemShopGiftPage*	m_pNormalPage;

public:
	SFRIEND & GetFriendSMSInfo();
};