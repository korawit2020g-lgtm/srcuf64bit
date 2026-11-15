#pragma	once

#include "../Lib_Engine/GUInterface/UIGroup.h"

class CBasicTextBox;
class CBasicTextButton;

const DWORD	MAX_QUEST_DISPLAY = 5;

class CQuestHelper : public CUIGroup
{
private:
	enum
	{
		QUEST_HELPER_TEXTBOX = NO_ID + 1,
		QUEST_HELPER_AUTO_BUTTON_0,
		QUEST_HELPER_AUTO_BUTTON_1,
		QUEST_HELPER_AUTO_BUTTON_2,
		QUEST_HELPER_AUTO_BUTTON_3,
		QUEST_HELPER_AUTO_BUTTON_4,
	};

	CBasicTextBox*		m_pQuestText;
	CBasicTextButton*	m_pAutoButton[MAX_QUEST_DISPLAY];
	DWORD				m_dwAutoButtonQuestID[MAX_QUEST_DISPLAY];

public:
	DWORD			m_dwQuestID[MAX_QUEST_DISPLAY];


public:
	CQuestHelper();
	~CQuestHelper();

	void	CreateSubControl ();
	virtual void Update ( int x, int y, BYTE LB, BYTE MB, BYTE RB, int nScroll, float fElapsedTime, BOOL bFirstControl );
	virtual void TranslateUIMessage ( UIGUID ControlID, DWORD dwMsg );

public:	
	void	SetQuestID( DWORD dwQuestID );
	void	ReSetQuestID ( DWORD dwQuestID, bool bUserRemove = false );

	bool	UpdateQuestInfo ( DWORD dwQuestID, int nButtonIndex );

	bool	IsQuestPrint();
	bool	IsSameQuest( DWORD dwQuestID );
};
