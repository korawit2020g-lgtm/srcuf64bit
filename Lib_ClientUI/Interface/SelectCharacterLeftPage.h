#pragma	once

#include "../Lib_Engine/GUInterface/UIGroup.h"

class CSelectCharacterCard;
class CBasicTextButton;
class CBasicTextBox;
class CBasicLineBox;
struct SCHARINFO_LOBBY;

const DWORD UIMSG_MOUSEIN_SELECT_CHARACTERLEFTPAGE = UIMSG_USER1;

class CSelectCharacterLeftPage : public CUIGroup
{
private:
	enum
	{
		SELECT_CHARACTER_NEW = NO_ID + 1,
		SELECT_CHARACTER_DELETE,
		/*dmk14 ingame web*/
		SELECT_CHARACTER_CHANGEPASS,
		SELECT_CHARACTER_CHANGEPIN,
		SELECT_CHARACTER_RESETPIN,
		SELECT_CHARACTER_TOPUP,
		SELECT_CHARACTER_CLAIM_GAMETIME,
		SELECT_CHARACTER_CHANGEMAIL,
	};

public:
	CSelectCharacterLeftPage ();
	virtual	~CSelectCharacterLeftPage ();

public:
	void CreateSubControl ();

public:
	virtual void Update ( int x, int y, BYTE LB, BYTE MB, BYTE RB, int nScroll, float fElapsedTime, BOOL bFirstControl );
	virtual	void TranslateUIMessage ( UIGUID ControlID, DWORD dwMsg );

public:
	SCHARINFO_LOBBY * GetDelCharInfo()				{ return m_pDelCharInfo; }

private:
	SCHARINFO_LOBBY* m_pDelCharInfo;
	CSelectCharacterCard* m_pSelectCharacterCard;
	CBasicTextButton* m_pNewButton;

	/*dmk14 ingame web*/
	CBasicTextButton*	m_pChangePass;
	CBasicTextButton*	m_pChangePin;
	CBasicTextButton*	m_pGameTimeClaim;
	CBasicTextButton*	m_pResetPin;
	CBasicTextButton*	m_pTopUp;
	CBasicTextButton*	m_pChangeMail;
	CBasicTextBox*		m_pPassStatic;
	CBasicTextBox*		m_pPinStatic;
	CBasicTextBox*		m_pGameTimeStatic;
	CBasicTextBox*		m_pPremiumPointStatic;
	CBasicTextBox*		m_pEmailStatic;
	CBasicTextBox*		m_pNameStatic;
	CBasicLineBox*		m_pBasicLineBox;
	CBasicLineBox*		m_pBasicLineBoxServer;
	CBasicLineBox*		m_pBasicLineBoxSelect;
};