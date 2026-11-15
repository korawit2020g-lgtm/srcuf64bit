#pragma	once

#include "BasicTextBox.h"
#include "UIWindowEx.h"
#include "GLCharDefine.h"

class CBasicTextBox;
class CHelpWindowCheckBox : public CUIWindowEx
{
public:
	CHelpWindowCheckBox ();
	virtual	~CHelpWindowCheckBox ();
	void CreateSubControl();

private:
	CUIControl*				m_pNormal;
	CUIControl*				m_pFlip;
	CBasicTextBox*			m_pTextTitle;

public:
	void					SetCheck( BOOL bCHECKED );
	void					LoadCheck( BOOL bCHECKED );
	void					ClearText() { m_pTextTitle->ClearText(); }
	BOOL					m_bCHECKED;
	BOOL					IsCHECKED() { return m_bCHECKED; }

	int						SetTextTitle(CString strText, D3DCOLOR dwColor = NS_UITEXTUTIL::ENABLE );
};