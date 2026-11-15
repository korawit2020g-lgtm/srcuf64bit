#include "StdAfx.h"
#include "BasicEmojiTray.h"

#include "BasicEmojiSlotEx.h"
#include "../Lib_Engine/DxCommon/DxFontMan.h"
#include "./BasicButton.h"
#include "InnerInterface.h"
#include "GLItemMan.h"
#include "UITextControl.h"
#include "../Lib_Engine/GUInterface/UIKeyCheck.h"
#include "DxInputString.h"

#include "GLGaeaClient.h"
#include "ItemMove.h"
#include "d3dfont.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

const	int	CBasicEmojiTray::nOUTOFRANGE = -1;

CBasicEmojiTray::CBasicEmojiTray () :
m_pFont8 ( NULL )
{
}

CBasicEmojiTray::~CBasicEmojiTray ()
{
}

void CBasicEmojiTray::CreateSubControl ()
{
	m_pFont8 = DxFontMan::GetInstance().LoadDxFont ( _DEFAULT_FONT, 8, D3DFONT_SHADOW | D3DFONT_ASCII );

	CUIControl* pSlotBegin = new CUIControl;
	pSlotBegin->CreateSub ( this, "BASIC_EMOJI_TRAY_SLOT_BEGIN" );
	RegisterControl ( pSlotBegin );

	for ( int i = 0; i < 5; i++ )
	{
		CString strKeyword;
		strKeyword.Format ( "BASIC_EMOJI_SLOT%d", i );

		CBasicEmojiSlotEx* pSlot = new CBasicEmojiSlotEx;
		pSlot->CreateSub ( this, strKeyword.GetString(), UI_FLAG_DEFAULT, EMOJI_SLOT0 + i );
		pSlot->CreateSubControl (i );
		RegisterControl ( pSlot );
		m_pSlot[i] = pSlot;
	}

	CUIControl* pSlotEnd = new CUIControl;
	pSlotEnd->CreateSub ( this, "BASIC_EMOJI_TRAY_SLOT_END" );
	RegisterControl ( pSlotEnd );
}

void CBasicEmojiTray::TranslateUIMessage ( UIGUID ControlID, DWORD dwMsg )
{
	CUIGroup::TranslateUIMessage ( ControlID, dwMsg );

	switch ( ControlID )
	{
	case EMOJI_SLOT0:
	case EMOJI_SLOT1:
	case EMOJI_SLOT2:
	case EMOJI_SLOT3:
	case EMOJI_SLOT4:
		{
			if ( CHECK_MOUSE_IN ( dwMsg ) )
			{	
				int nEmojiIndex = 6;
				int nIndex = ControlID - EMOJI_SLOT0;
				nEmojiIndex += nIndex;
				SetSlotIndex ( nEmojiIndex );

				if ( !CInnerInterface::GetInstance().IsFirstItemSlot () ) return ;				

				//	스냅, 스킬 이미지 붙이기
				CItemMove* pItemMove = CInnerInterface::GetInstance().GetItemMove ();
				if ( !pItemMove )
				{
					GASSERT ( 0 && "CItemMove가 널입니다." );
					return ;
				}

				if ( pItemMove->GetItem () != NATIVEID_NULL () )
				{
					const UIRECT& rcSlotPotionImagePos = m_pSlot[nIndex]->GetAbsPosEmojiImage ();
					pItemMove->SetGlobalPos ( rcSlotPotionImagePos );						

					AddMessageEx ( UIMSG_MOUSEIN_EMOJISLOT );
				}

				if ( dwMsg & UIMSG_LB_UP )
				{
					const SITEMCUSTOM& sItemCustom = GLGaeaClient::GetInstance().GetCharacter()->GET_HOLD_ITEM ();
					if ( sItemCustom.sNativeID != NATIVEID_NULL () )	//	설정
					{
						GLGaeaClient::GetInstance().GetCharacter()->ReqItemQuickSet ( (WORD) nEmojiIndex );
					}
					else	//	쓰기
					{
						GLGaeaClient::GetInstance().GetCharacter()->ReqActionQ ( (WORD) nEmojiIndex );
					}
				}

				//	퀵 아이템 해제
				if ( dwMsg & UIMSG_RB_UP )
				{
					GLGaeaClient::GetInstance().GetCharacter()->ReqItemQuickReSet ( (WORD) nEmojiIndex );
				}

				//	설명 뿌리기
				SACTION_SLOT sSlot = GLGaeaClient::GetInstance().GetCharacter()->m_sACTIONQUICK[nEmojiIndex];
				if ( sSlot.sNID != NATIVEID_NULL () )
				{
					SITEM* pItem = GLItemMan::GetInstance().GetItem ( sSlot.sNID );
					if ( pItem )
					{
						DWORD dwLevel = pItem->sBasicOp.emLevel;
						CInnerInterface::GetInstance().SHOW_COMMON_LINEINFO ( pItem->GetName(), COMMENT::ITEMCOLOR[dwLevel] );
					}
				}
			}
		}
		break;
	}
}

void CBasicEmojiTray::Update ( int x, int y, BYTE LB, BYTE MB, BYTE RB, int nScroll, float fElapsedTime, BOOL bFirstControl )
{	
	if ( !IsVisible () ) return ;
	SetSlotIndex ( nOUTOFRANGE );
	CUIGroup::Update ( x, y, LB, MB, RB, nScroll, fElapsedTime, bFirstControl );
}

void 	CBasicEmojiTray::SetShotcutText ( DWORD nID, CString& strTemp )
{
	m_pSlot[nID]->SetShotcutText(strTemp );	
}
