#pragma	once

#include "UIWindowEx.h"
#include "../../Lib_Engine/Common/ServiceWebPolicy.h"

//--------------------------------------------------------------------
// HelpWindowWeb : \xC3\xD6\xC1\xD8\xC7\xF5
//--------------------------------------------------------------------
class CHelpWindowWeb : public CUIWindowEx
{
protected:
	enum
	{
		ALIGN_LEFT = 2,	// \xBF\xDE\xC2\xCA, \xC0\xA7 \xC5\xD7\xB5\xCE\xB8\xAE \xBA\xB8\xC1\xA4
		ALIGN_RIGHT = 4	// \xBF\xC0\xB8\xA5\xC2\xCA, \xBE\xC6\xB7\xA1 \xC5\xD7\xB5\xCE\xB8\xAE \xBA\xB8\xC1\xA4
	};

public:
	CHelpWindowWeb() : m_nPage(0), m_bLoaded(FALSE) { m_pages[0]=ServiceWebPolicy::DefaultTopupUrl(); m_pages[1]=""; }
	void OpenPage( int page, const char* url = NULL );
	VOID CreateWeb();
	VOID AlignWeb();

public:
	VOID SetVisibleSingle( BOOL bVisible );
	VOID Update( INT x, INT y, BYTE LB, BYTE MB, BYTE RB, INT nScroll, FLOAT fElapsedTime, BOOL bFirstControl );
	virtual	void	TranslateUIMessage ( UIGUID ControlID, DWORD dwMsg );
private:
	CString m_pages[2];
	int m_nPage;
	BOOL m_bLoaded;
};
