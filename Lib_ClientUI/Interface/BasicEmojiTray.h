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
#include "GLCharData.h"

////////////////////////////////////////////////////////////////////
//	����� �޽��� ����
const DWORD UIMSG_MOUSEIN_EMOJISLOT = UIMSG_USER1;
//const DWORD UIMSG_TRAY_CLOSE_LBUP = UIMSG_USER2;
////////////////////////////////////////////////////////////////////


class	CBasicTextBox;
class	CD3DFontPar;
class	CBasicEmojiSlotEx;

class CBasicEmojiTray : public CUIGroup
{
private:
	static	const	int		nOUTOFRANGE;

private:
	enum
	{
		EMOJI_SLOT0 = NO_ID + 1,
		EMOJI_SLOT1,
		EMOJI_SLOT2,
		EMOJI_SLOT3,
		EMOJI_SLOT4
	};

public:
	CBasicEmojiTray ();
	virtual	~CBasicEmojiTray ();

public:
	void	CreateSubControl ();

public:
	virtual void	Update ( int x, int y, BYTE LB, BYTE MB, BYTE RB, int nScroll, float fElapsedTime, BOOL bFirstControl );
	virtual	void	TranslateUIMessage ( UIGUID ControlID, DWORD dwMsg );

public:
	int		GetSlotIndex ()						{ return m_nIndex; }
	void	SetSlotIndex ( int nIndex )			{ m_nIndex = nIndex; }
	void 	SetShotcutText ( DWORD nID, CString& strTemp );

private:
	CD3DFontPar*	m_pFont8;

private:
	int					m_nIndex;

private:
	CBasicEmojiSlotEx*	m_pSlot[5];
};