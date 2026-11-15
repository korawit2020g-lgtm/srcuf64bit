/*!
 * \file CompetitionWindow.h
 *
 * \author Juver
 * \date June 2017
 *
 * 
 */

#pragma	once

#include "UIWindowEx.h"


class CBasicTextButton;
class CMultiModeButton;
class CPVPTyrannyPage;			/*pvp tyranny, Juver, 2017/08/25 */
class CPVPSchoolWarsPage;		/*school wars, Juver, 2018/01/19 */
class CPVPCaptureTheFlagPage;	/*pvp capture the flag, Juver, 2018/01/25 */
class CPVPEmperiumPage;			/*ufdev emperium 22-07-69*/

/////////////////////////////////////////////////////////////////////////////
// LG-7 FreePK
class CPVPFreePKPage;
/////////////////////////////////////////////////////////////////////////////

class	CCompetitionWindow : public CUIWindowEx
{
	enum
	{
		COMPETITION_WINDOW_BUTTON_CLOSE = ET_CONTROL_NEXT,
		COMPETITION_WINDOW_BUTTON_TYRANNY,
		COMPETITION_WINDOW_BUTTON_SCHOOLWARS,
		COMPETITION_WINDOW_BUTTON_CAPTURE_THE_FLAG,

		/////////////////////////////////////////////////////////////////////////////
		// LG-7 FreePK
		COMPETITION_WINDOW_BUTTON_FREE_PK,
		/////////////////////////////////////////////////////////////////////////////

		COMPETITION_WINDOW_BUTTON_EMPERIUM,					/*ufdev emperium 22-07-69*/

		COMPETITION_WINDOW_PAGE_TYRANNY,
		COMPETITION_WINDOW_PAGE_SCHOOLWARS,
		COMPETITION_WINDOW_PAGE_CAPTURE_THE_FLAG,

		/////////////////////////////////////////////////////////////////////////////
		// LG-7 FreePK
		COMPETITION_WINDOW_PAGE_FREE_PK,
		/////////////////////////////////////////////////////////////////////////////

		COMPETITION_WINDOW_PAGE_EMPERIUM,					/*ufdev emperium 22-07-69*/
	};

	enum
	{
		COMPETITION_WINDOW_TYPE_TYRANNY				= 0,
		COMPETITION_WINDOW_TYPE_SCHOOLWARS			= 1,
		COMPETITION_WINDOW_TYPE_CAPTURE_THE_FLAG	= 2,

		/////////////////////////////////////////////////////////////////////////////
		// LG-7 FreePK
		COMPETITION_WINDOW_TYPE_FREE_PK				= 3,
		/////////////////////////////////////////////////////////////////////////////

		COMPETITION_WINDOW_TYPE_EMPERIUM			= 4,	/*ufdev emperium 22-07-69*/
	};

public:
	CCompetitionWindow ();
	virtual ~CCompetitionWindow ();

public:
	void	CreateSubControl ();
	CMultiModeButton*	CreateTabButton( const char* szButtonBox, const char* szButtonText, UIGUID ControlID );

public:
	CBasicTextButton*		m_pButtonClose;
	CMultiModeButton*		m_pButtonEventTyranny;
	CMultiModeButton*		m_pButtonEventSchoolWars;
	CMultiModeButton*		m_pButtonEventCaptureTheFlag;

	/////////////////////////////////////////////////////////////////////////////
	// LG-7 FreePK
	CMultiModeButton*		m_pButtonFreePK;
	/////////////////////////////////////////////////////////////////////////////

	CMultiModeButton*		m_pButtonEventEmperium;	/*ufdev emperium 22-07-69*/

	CPVPTyrannyPage*		m_pPageTyranny;			/*pvp tyranny, Juver, 2017/08/25 */
	CPVPSchoolWarsPage*		m_pPageSchoolWars;		/*school wars, Juver, 2018/01/19 */
	CPVPCaptureTheFlagPage*	m_pPageCaptureTheFlag;	/*pvp capture the flag, Juver, 2018/01/25 */
	CPVPEmperiumPage*		m_pPageEmperium;		/*ufdev emperium 22-07-69*/

	/////////////////////////////////////////////////////////////////////////////
	// LG-7 FreePK
	CPVPFreePKPage*			m_pPageFreePK;
	/////////////////////////////////////////////////////////////////////////////

public:
	int		m_nPage;

public:
	virtual	void SetVisibleSingle ( BOOL bVisible );
	virtual	void TranslateUIMessage ( UIGUID cID, DWORD dwMsg );

public:
	void	OpenPage( int nPage );

	/////////////////////////////////////////////////////////////////////////////
	// LG-7 FreePK
	CPVPFreePKPage*	GetPVPFreePKPage()	{ return m_pPageFreePK; }
	/////////////////////////////////////////////////////////////////////////////
};