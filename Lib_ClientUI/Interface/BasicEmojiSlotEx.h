/*!
 * 
 *
 * 4-23-23 Emoji System - ufdev
 * 
 *
 * 
 */

#pragma	once

#include "BasicEmojiSlot.h"

class	CBasicTextBox;

class CBasicEmojiSlotEx : public CBasicEmojiSlot
{
public:
	CBasicEmojiSlotEx ();
	virtual	~CBasicEmojiSlotEx ();
private:
	int m_nSlotIndex;
	int m_nGSlotIndex;

public:
	void	CreateSubControl (int nIndex);
	void	SetShotcutText( CString strTemp );

public:
	UIRECT	GetAbsPosEmojiImage ();
	CBasicTextBox* m_pTextBox;

public:
	virtual void Update ( int x, int y, BYTE LB, BYTE MB, BYTE RB, int nScroll, float fElapsedTime, BOOL bFirstControl );
};