#include "StdAfx.h"
#include "BasicEmojiButton.h"
#include "./InnerInterface.h"
#include "./GameTextControl.h"
#include "./UITextControl.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

CBasicEmojiButton::CBasicEmojiButton ()
: m_pButtonImage(NULL)
{
}

CBasicEmojiButton::~CBasicEmojiButton ()
{
}

void CBasicEmojiButton::CreateSubControl ()
{
	m_pButtonImage = new CUIControl;
	m_pButtonImage->CreateSub ( this, "EMOJI_BUTTON_IMAGE", UI_FLAG_DEFAULT, EMOJI_BUTTON_IMAGE );
	m_pButtonImage->SetVisibleSingle( TRUE );
	RegisterControl ( m_pButtonImage );
}

void CBasicEmojiButton::Update ( int x, int y, BYTE LB, BYTE MB, BYTE RB, int nScroll, float fElapsedTime, BOOL bFirstControl )
{
	if ( !IsVisible () ) return ;

	CUIGroup::Update ( x, y, LB, MB, RB, nScroll, fElapsedTime, bFirstControl );
}

void CBasicEmojiButton::TranslateUIMessage ( UIGUID ControlID, DWORD dwMsg )
{
	CUIGroup::TranslateUIMessage ( ControlID, dwMsg );

	switch ( ControlID )
	{
	case EMOJI_BUTTON_IMAGE:
		{
			if ( CHECK_MOUSE_IN ( dwMsg ) ){
				CInnerInterface::GetInstance().SHOW_COMMON_LINEINFO( ID2GAMEINTEXT( "EMOJI_BUTTON_MESSAGE" ), NS_UITEXTCOLOR::WHITE  );				
			}


			if ( CHECK_MOUSEIN_LBUPLIKE ( dwMsg ) )
			{ 
				if ( CInnerInterface::GetInstance().IsVisibleGroup( LEFT_LOWERCONTROL_GROUP ) )		
					CInnerInterface::GetInstance().HideGroup ( LEFT_LOWERCONTROL_GROUP );
				else	
					CInnerInterface::GetInstance().ShowGroupFocus( LEFT_LOWERCONTROL_GROUP );	
			}
		}break;
	}
}
