#pragma	once

#include "UIWindowEx.h"
#include <map>
#include <string>

class	CItemBankPage;
class	CBasicTextBox;
class	CBasicTextButton;

class	CItemBankWindow : public CUIWindowEx	
{
protected:
	enum
	{
		ITEMBANK_REFRESH_BUTTON = ET_CONTROL_NEXT,
		ITEMBANK_PAGE,
        ITEMBANK_RECEIVE_ALL,
	};

    CItemBankPage* m_pPage;
    CBasicTextButton* m_pReceiveAll;
    bool m_bReceiveAll;
    float m_claimDelay;
    DWORD m_claimFailures;
    std::map<DWORD, std::string> m_claimQueue;
    void StartReceiveAll();

public:
	CItemBankWindow ();
	virtual	~CItemBankWindow ();

public:
    void CreateSubControl ();
    virtual void Update(int x, int y, BYTE LB, BYTE MB, BYTE RB, int scroll, float elapsed, BOOL first);
    virtual void SetVisibleSingle(BOOL visible);

public:
	virtual	void TranslateUIMessage ( UIGUID ControlID, DWORD dwMsg );

public:
	void	InitItemBank ();
	void	ClearItemBank();

	CBasicTextButton*	CreateTextButton ( char* szButton, UIGUID ControlID, char* szText );
};