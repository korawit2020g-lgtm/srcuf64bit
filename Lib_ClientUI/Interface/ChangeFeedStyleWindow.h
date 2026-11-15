/*!
 * \file ChangeFeedStyleWindow.h
 *
 * \author ufdev
 * \date August 2023
 *
 * 
 */

/* 8-5-23 Change Feed Style - ufdev */

#pragma once

#include "UIWindowEx.h"
#include "GLCharDefine.h"

class CBasicTextBox;
class CBasicButton;
class CBasicTextButton;
class CBasicAnimationBox;

class CChangeFeedStyleWindow : public CUIWindowEx
{
	enum
	{
		CHANGE_FEED_STYLE_WINDOW_BUTTON_SAVE = ET_CONTROL_NEXT,
		CHANGE_FEED_STYLE_WINDOW_BUTTON_CANCEL,
		CHANGE_FEED_STYLE_WINDOW_SELECT_ONE,
		CHANGE_FEED_STYLE_WINDOW_SELECT_TWO,
		CHANGE_FEED_STYLE_WINDOW_SELECT_THREE,
		CHANGE_FEED_STYLE_WINDOW_SELECT_FOUR,
		CHANGE_FEED_STYLE_WINDOW_SELECT_FIVE,
		CHANGE_FEED_STYLE_WINDOW_SELECT_SIX,

		CHANGE_FEED_STYLE_WINDOW_SIZE = 6,
	};

public:
	CChangeFeedStyleWindow(void);
	virtual ~CChangeFeedStyleWindow(void);

public:
	void CreateSubControl();

private:
	CUIControl*		m_pTypeColor_Off[CHANGE_FEED_STYLE_WINDOW_SIZE];
	CUIControl*		m_pTypeColor_On[CHANGE_FEED_STYLE_WINDOW_SIZE];
	CUIControl*		m_pTypeColor_Box[CHANGE_FEED_STYLE_WINDOW_SIZE];
	CUIControl*		m_pTypeColor_Focus[CHANGE_FEED_STYLE_WINDOW_SIZE];

	CBasicAnimationBox* m_pTypeFeed_Animate[CHANGE_FEED_STYLE_WINDOW_SIZE];

	CBasicTextBox*	m_pInfoTitle;
	CBasicTextBox*	m_pInfoDesc;

	CBasicTextButton*	m_pButtonClose;
	CBasicTextButton*	m_pButtonSave;

public:
	int		m_nSelectedLastStyle;
	int		m_nSelectedStyle;

public:
	virtual	void Update ( int x, int y, BYTE LB, BYTE MB, BYTE RB, int nScroll, float fElapsedTime, BOOL bFirstControl );
	virtual	void TranslateUIMessage( UIGUID cID, DWORD dwMsg );
	virtual	void SetVisibleSingle ( BOOL bVisible );

	void	ResetAll();
	void	UpdateUI();
	void	StyleSelect( int nSelect );
	void	StyleMouseIn( int nSelect );
	void	SetAnimation( int nSelect );


};