/*!
 * 
 *
 * 4-23-23 Emoji System - ufdev
 * 
 *
 * 
 */

#pragma	once

#include "UIWindowEx.h"
//#include "UIGroup.h"

////////////////////////////////////////////////////////////////////
//	����� �޽��� ����
const DWORD UIMSG_MOUSELEFT_IN = UIMSG_USER1;
////////////////////////////////////////////////////////////////////

class	CBasicEmojiTray;
class	CBasicEmojiSlot;

class	CUILeftLowerGroup : public CUIWindowEx
{
private:
	enum
	{
		BASIC_EMOJI_SLOT = ET_CONTROL_NEXT + 1,
		BASIC_EMOJI_TRAY
	};

public:
	CUILeftLowerGroup ();
	virtual	~CUILeftLowerGroup ();

public:
	void	CreateSubControl ();

public:
	virtual void	Update ( int x, int y, BYTE LB, BYTE MB, BYTE RB, int nScroll, float fElapsedTime, BOOL bFirstControl );
	virtual	void	TranslateUIMessage ( UIGUID ControlID, DWORD dwMsg );
	void	SetShotcutText ( DWORD nID, CString& strTemp );
	void	UseEmoji ( int nIndex );

private:
	CBasicEmojiTray*	m_pEmojiTray;
	CBasicEmojiSlot*	m_pBasicEmojiSlot;
};