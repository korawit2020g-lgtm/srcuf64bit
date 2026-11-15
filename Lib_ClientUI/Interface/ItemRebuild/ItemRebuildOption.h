#pragma	once
/*dmk14 reform*/

#include "BasicTextBox.h"
#include "UIWindowEx.h"
#include "GLCharDefine.h"
#include "GLItem.h"

class CBasicTextBox;
class CItemRebuildOption : public CUIWindowEx
{
protected:

public:
	CItemRebuildOption ();
	virtual	~CItemRebuildOption ();
	void CreateSubControl();

public:
	void Init( bool bClear );
	void IsClicked();
	bool IsCheck()		{ return m_bFlip; }
	void SetFlip( bool bFlip );

	void SetVisibleCheckBox( BOOL bVisible );
	
	bool SetData( SITEMCUSTOM sItemCust, int nIndex );
	void ResetData();
	
	bool IsRandOptNull()	{ return (m_emOpt == EMR_OPT_NULL || m_fVal == 0 ); }
	EMRANDOM_OPT GetOpt()	{ return m_emOpt; }
private:
	bool					m_bFlip;

	CBasicButton*			m_pOptionCheckBox;
	CBasicTextBox*			m_pOptionTextBox;

	EMRANDOM_OPT			m_emOpt;
	float					m_fVal;
private:
	CBasicButton*	CreateFlipButton ( char* szButton, char* szButtonFlip );
};