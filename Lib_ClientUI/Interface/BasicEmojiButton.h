/*!
 * 
 *
 * 4-23-23 Emoji System - ufdev
 * 
 *
 * 
 */

#pragma	once

#include "../Lib_Engine/GUInterface/UIGroup.h"

class	CBasicEmojiButton : public CUIGroup
{
private:
	enum
	{
		EMOJI_BUTTON_IMAGE = NO_ID + 1,
	};

public:
	CBasicEmojiButton ();
	virtual	~CBasicEmojiButton ();

public:
	void	CreateSubControl ();

public:
	CUIControl*			m_pButtonImage;

public:
	virtual	void	Update ( int x, int y, BYTE LB, BYTE MB, BYTE RB, int nScroll, float fElapsedTime, BOOL bFirstControl );
	virtual	void	TranslateUIMessage ( UIGUID ControlID, DWORD dwMsg );
};