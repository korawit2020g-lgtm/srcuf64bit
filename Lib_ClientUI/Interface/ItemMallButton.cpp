#include "StdAfx.h"
#include "BasicButton.h"
#include "GLGaeaClient.h"
#include "GLCharacter.h"
#include "InnerInterface.h"
#include ".\ItemMallButton.h"
#include "GameTextControl.h"
#include "UITextControl.h"

CItemMallButton::CItemMallButton(void)
{
}

CItemMallButton::~CItemMallButton(void)
{
}
void CItemMallButton::CreateSubControl ()
{
	
	m_pItemMallButton = new CBasicButton;
	m_pItemMallButton->CreateSub ( this,"ITEMMALL_BUTTON_IMAGE", UI_FLAG_DEFAULT, ITEMMALL_BUTTON );
	m_pItemMallButton->SetUseGlobalAction ( TRUE );
	m_pItemMallButton->SetVisibleSingle ( FALSE );
	RegisterControl ( m_pItemMallButton );
}


void CItemMallButton::Update ( int x, int y, BYTE LB, BYTE MB, BYTE RB, int nScroll, float fElapsedTime, BOOL bFirstControl )
{
	if ( !IsVisible () ) return ;

	CUIGroup::Update ( x, y, LB, MB, RB, nScroll, fElapsedTime, bFirstControl );	

	m_pItemMallButton->SetVisibleSingle ( TRUE );
}

void CItemMallButton::TranslateUIMessage ( UIGUID ControlID, DWORD dwMsg )
{
	switch ( ControlID )
	{
	case ITEMMALL_BUTTON:
		{
			if ( CHECK_MOUSE_IN ( dwMsg ) )
			{	
				CInnerInterface::GetInstance().SHOW_COMMON_LINEINFO( "Item Shop", NS_UITEXTCOLOR::WHITE  );		
			}

			if ( CHECK_MOUSEIN_LBUPLIKE ( dwMsg ) )
			{
				if ( !CInnerInterface::GetInstance().IsVisibleGroup ( ITEMSHOP_WINDOW ) )
				{
					CInnerInterface::GetInstance().SetItemShopWindowOpen ();
				}
			}
		}
		break;
	}
}
