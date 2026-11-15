#include "StdAfx.h"
#include "UILeftLowerGroup.h"

#include "BasicEmojiTray.h"
#include "BasicEmojiSlot.h"
#include "BasicLevelDisplay.h"
#include "./BasicButton.h"

#include "GLGaeaClient.h"
#include "../Lib_Engine/GUInterface/UIKeyCheck.h"
#include "DxInputString.h"
#include "InnerInterface.h"
#include "RANPARAM.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

CUILeftLowerGroup::CUILeftLowerGroup ()
{
}

CUILeftLowerGroup::~CUILeftLowerGroup ()
{
}

void CUILeftLowerGroup::CreateSubControl ()
{
	CBasicEmojiSlot* pBasicEmojiSlot = new CBasicEmojiSlot;
	pBasicEmojiSlot->CreateSub ( this, "BASIC_EMOJI_SLOT", UI_FLAG_DEFAULT, BASIC_EMOJI_SLOT );
	pBasicEmojiSlot->CreateSubControl ();
	pBasicEmojiSlot->SetVisibleSingle ( FALSE );
	RegisterControl ( pBasicEmojiSlot );	
	m_pBasicEmojiSlot = pBasicEmojiSlot;

	CBasicEmojiTray* pEmojiTray = new CBasicEmojiTray;
	pEmojiTray->CreateSub ( this, "BASIC_EMOJI_TRAY", UI_FLAG_DEFAULT, BASIC_EMOJI_TRAY );
	pEmojiTray->CreateSubControl ();
	RegisterControl ( pEmojiTray );
	m_pEmojiTray = pEmojiTray;
}

void	CUILeftLowerGroup::Update ( int x, int y, BYTE LB, BYTE MB, BYTE RB, int nScroll, float fElapsedTime, BOOL bFirstControl )
{
	CUIWindowEx::Update ( x, y, LB, MB, RB, nScroll, fElapsedTime, bFirstControl );

	const int nOUTOFRANGE = -1;
	int nIndex = nOUTOFRANGE;

	if ( nOUTOFRANGE < nIndex )
	{
		UseEmoji ( nIndex );
		if ( m_pBasicEmojiSlot ) m_pBasicEmojiSlot->SetSlotIndex ( nIndex );
	}

	//disable transfer to innerinterface
	/*bool bKEYBOARD_BLOCK = false;
	if ( CInnerInterface::GetInstance().IsVisibleGroup ( MODAL_WINDOW ) ||
		DXInputString::GetInstance().IsOn () )
	{
		bKEYBOARD_BLOCK = true;
	}

	if ( bKEYBOARD_BLOCK )
	{
		return ;
	}*/

	/*GLCharacter* const pCharacter = GLGaeaClient::GetInstance().GetCharacter ();
	if ( pCharacter )
	{
		//	Äü ¹°¾à
		const int nOUTOFRANGE = -1;
		int nIndex = nOUTOFRANGE;
		if ( UIKeyCheck::GetInstance()->CheckSimple( DIK_LCONTROL, DXKEY_PRESSED) )
		{
			if ( UIKeyCheck::GetInstance()->Check ( DIK_1, DXKEY_DOWN ) ) nIndex = 6;
			if ( UIKeyCheck::GetInstance()->Check ( DIK_2, DXKEY_DOWN ) ) nIndex = 7;
			if ( UIKeyCheck::GetInstance()->Check ( DIK_3, DXKEY_DOWN ) ) nIndex = 8;
			if ( UIKeyCheck::GetInstance()->Check ( DIK_4, DXKEY_DOWN ) ) nIndex = 9;
			if ( UIKeyCheck::GetInstance()->Check ( DIK_5, DXKEY_DOWN ) ) nIndex = 10;
		}*/

		
	//}
}

void	CUILeftLowerGroup::TranslateUIMessage ( UIGUID ControlID, DWORD dwMsg )
{
	CUIWindowEx::TranslateUIMessage ( ControlID, dwMsg );

	if ( CHECK_MOUSE_IN ( dwMsg ) ) AddMessageEx ( UIMSG_MOUSELEFT_IN );

	switch ( ControlID )
	{
	case ET_CONTROL_TITLE:
	case ET_CONTROL_TITLE_F:
		{
			if ( (dwMsg & UIMSG_LB_DUP) && CHECK_MOUSE_IN ( dwMsg ) )
			{
				CInnerInterface::GetInstance().SetDefaultPosInterface( LEFT_LOWERCONTROL_GROUP );
			}
			break;
		}			

	case BASIC_EMOJI_TRAY:
		{
			BOOL bSnap = (dwMsg & UIMSG_MOUSEIN_EMOJISLOT);
			if ( bSnap ) CInnerInterface::GetInstance().SetSnapItem ();

			if ( CHECK_MOUSEIN_LBUPLIKE ( dwMsg ) )
			{
				if ( m_pEmojiTray )
				{
					int nIndex = m_pEmojiTray->GetSlotIndex ();
					//if ( 0 <= nIndex  )
					//{
					m_pBasicEmojiSlot->SetSlotIndex ( nIndex );
					//}
				}
			}
			
		}
		break;
	}
}

void	CUILeftLowerGroup::UseEmoji( int nIndex ) 
{
	GLCharacter* const pCharacter = GLGaeaClient::GetInstance().GetCharacter ();
	if ( pCharacter )
	{
		pCharacter->ReqActionQ ( nIndex );
	}
}

void 	CUILeftLowerGroup::SetShotcutText ( DWORD nID, CString& strTemp )
{
	m_pEmojiTray->SetShotcutText( nID, strTemp );
}
