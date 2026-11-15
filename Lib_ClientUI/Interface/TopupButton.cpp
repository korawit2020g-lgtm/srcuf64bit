#include "StdAfx.h"
#include "BasicButton.h"
#include "GLGaeaClient.h"
#include "GLCharacter.h"
#include "InnerInterface.h"
#include ".\TopupButton.h"
#include "GameTextControl.h"
#include "UITextControl.h"

CTopupButton::CTopupButton(void)
{
}

CTopupButton::~CTopupButton(void)
{
}
void CTopupButton::CreateSubControl ()
{

	m_pTopupButton = new CBasicButton;
	m_pTopupButton->CreateSub ( this,"TOPUP_BUTTON_IMAGE", UI_FLAG_DEFAULT, TOPUP_BUTTON );
	m_pTopupButton->SetUseGlobalAction ( TRUE );
	m_pTopupButton->SetVisibleSingle ( FALSE );
	RegisterControl ( m_pTopupButton );
}


void CTopupButton::Update ( int x, int y, BYTE LB, BYTE MB, BYTE RB, int nScroll, float fElapsedTime, BOOL bFirstControl )
{
	if ( !IsVisible () ) return ;

	CUIGroup::Update ( x, y, LB, MB, RB, nScroll, fElapsedTime, bFirstControl );	

	m_pTopupButton->SetVisibleSingle ( TRUE );
}

void CTopupButton::TranslateUIMessage ( UIGUID ControlID, DWORD dwMsg )
{
	switch ( ControlID )
	{
	case TOPUP_BUTTON:
		{
			if ( CHECK_MOUSE_IN ( dwMsg ) )
			{	
				CInnerInterface::GetInstance().SHOW_COMMON_LINEINFO( "Top Up", NS_UITEXTCOLOR::WHITE  );		
			}

			if ( CHECK_MOUSEIN_LBUPLIKE ( dwMsg ) )
			{
				if ( !CInnerInterface::GetInstance().IsVisibleGroup ( ITEMSHOP_WINDOW ) )
				{
					//	ItemShopAuth
					if ( CInnerInterface::GetInstance().ItemShopAuth() )
					{
						CInnerInterface::GetInstance().ShowGroupFocus ( ITEMSHOP_WINDOW );
					}
				}
				else
				{
					CInnerInterface::GetInstance().HideGroup ( ITEMSHOP_WINDOW );
				}
			}
		}
		break;
	}
}
