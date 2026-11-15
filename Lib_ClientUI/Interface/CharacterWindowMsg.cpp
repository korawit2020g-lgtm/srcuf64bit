#include "StdAfx.h"
#include "./CharacterWindow.h"
#include "CharacterPersonalExtraWindow.h" /** RSiLENT, CharacterPersonalExtraInfo 8,5,2022 4:00 PM **/
#include "../G-Logic/GLGaeaClient.h"
#include "GLCharData.h"
#include "./BasicTextBox.h"
#include "./BasicButton.h"
#include "./BasicComboBoxRollOver.h"

#include "../Interface/ModalCallerID.h"
#include "../Interface/ModalWindow.h"
#include "../Interface/InnerInterface.h"
#include "../Interface/UITextControl.h"
#include "../Interface/GameTextControl.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

void CCharacterWindow::TranslateUIMessage ( UIGUID ControlID, DWORD dwMsg )
{
	CUIWindowEx::TranslateUIMessage ( ControlID, dwMsg );

	const float fBUTTON_CLICK = CBasicButton::fBUTTON_CLICK;

	switch ( ControlID )
	{
	case ET_CONTROL_TITLE:
	case ET_CONTROL_TITLE_F:
		{
			if ( (dwMsg & UIMSG_LB_DUP) && CHECK_MOUSE_IN ( dwMsg ) )
			{
				CInnerInterface::GetInstance().SetDefaultPosInterface( CHARACTER_WINDOW );
			}
		}
		break;

	case CHARACTER_EXTRA_PERSONAL_INFO_BUTTON:
		{
			if ( CHECK_MOUSE_IN ( dwMsg ) )
			{
				{
					CInnerInterface::GetInstance().SHOW_COMMON_LINEINFO( "Player Activity", NS_UITEXTCOLOR::GREENYELLOW  );				
				}
				if ( dwMsg & UIMSG_LB_UP )
				{
					CInnerInterface::GetInstance().ShowGroupFocus( CHARACTER_EXTRA_PERSONAL_INFO );
				}
			}
		}break;

	case CHARACTER_POW_BUTTON:
		{
			if ( CHECK_MOUSE_IN ( dwMsg ) )
			{
				/*activity system, Juver, 2017/11/05 */
				if ( m_pComboBoxTitleRollOver && m_pComboBoxTitleRollOver->IsVisible() )
					return;

				m_pPowText->SetUseTextColor ( 0, TRUE );
				m_pPowText->SetTextColor ( 0, NS_UITEXTCOLOR::GOLD );

				m_pPowTextStatic->SetUseTextColor ( 0, TRUE );
				m_pPowTextStatic->SetTextColor ( 0, NS_UITEXTCOLOR::GOLD );

				if ( CHECK_LB_DOWN_LIKE ( dwMsg ) )
				{
					const UIRECT& rcPos = m_pPowDiaableButton->GetGlobalPos ();				
					m_pPowButton->SetGlobalPos ( D3DXVECTOR2 ( rcPos.left + fBUTTON_CLICK, rcPos.top + fBUTTON_CLICK ) );
				}

				if ( CHECK_LB_UP_LIKE ( dwMsg ) )
				{					
					GLGaeaClient::GetInstance().GetCharacter()->ReqStatsUp ( EMPOW );
				}
			}
		}
		break;

	case CHARACTER_DEX_BUTTON:
		{
			if ( CHECK_MOUSE_IN ( dwMsg ) )
			{
				/*activity system, Juver, 2017/11/05 */
				if ( m_pComboBoxTitleRollOver && m_pComboBoxTitleRollOver->IsVisible() )
					return;

				m_pDexText->SetUseTextColor ( 0, TRUE );
				m_pDexText->SetTextColor ( 0, NS_UITEXTCOLOR::GOLD  );

				m_pDexTextStatic->SetUseTextColor ( 0, TRUE );
				m_pDexTextStatic->SetTextColor ( 0, NS_UITEXTCOLOR::GOLD  );

				if ( CHECK_LB_DOWN_LIKE ( dwMsg ) )
				{
					const UIRECT& rcPos = m_pDexDiaableButton->GetGlobalPos ();				
					m_pDexButton->SetGlobalPos ( D3DXVECTOR2 ( rcPos.left + fBUTTON_CLICK, rcPos.top + fBUTTON_CLICK ) );
				}

				if ( CHECK_LB_UP_LIKE ( dwMsg ) )
				{					
					GLGaeaClient::GetInstance().GetCharacter()->ReqStatsUp ( EMDEX );
				}
			}
		}
		break;

	case CHARACTER_SPI_BUTTON:
		{
			if ( CHECK_MOUSE_IN ( dwMsg ) )
			{
				/*activity system, Juver, 2017/11/05 */
				if ( m_pComboBoxTitleRollOver && m_pComboBoxTitleRollOver->IsVisible() )
					return;

				m_pSpiText->SetUseTextColor ( 0, TRUE );
				m_pSpiText->SetTextColor ( 0, NS_UITEXTCOLOR::GOLD  );

				m_pSpiTextStatic->SetUseTextColor ( 0, TRUE );
				m_pSpiTextStatic->SetTextColor ( 0, NS_UITEXTCOLOR::GOLD  );

				if ( CHECK_LB_DOWN_LIKE ( dwMsg ) )
				{
					const UIRECT& rcPos = m_pSpiDiaableButton->GetGlobalPos ();				
					m_pSpiButton->SetGlobalPos ( D3DXVECTOR2 ( rcPos.left + fBUTTON_CLICK, rcPos.top + fBUTTON_CLICK ) );
				}

				if ( CHECK_LB_UP_LIKE ( dwMsg ) )
				{					
					GLGaeaClient::GetInstance().GetCharacter()->ReqStatsUp ( EMSPI );
				}
			}
		}
		break;

	//case CHARACTER_INT_BUTTON:
	//	{
	//		if ( CHECK_MOUSE_IN ( dwMsg ) )
	//		{
	//			m_pIntText->SetUseTextColor ( 0, TRUE );
	//			m_pIntText->SetTextColor ( 0, NS_UITEXTCOLOR::GOLD  );

	//			m_pIntTextStatic->SetUseTextColor ( 0, TRUE );
	//			m_pIntTextStatic->SetTextColor ( 0, NS_UITEXTCOLOR::GOLD  );

	//			if ( CHECK_LB_DOWN_LIKE ( dwMsg ) )
	//			{
	//				const UIRECT& rcPos = m_pIntDiaableButton->GetGlobalPos ();				
	//				m_pIntButton->SetGlobalPos ( D3DXVECTOR2 ( rcPos.left + fBUTTON_CLICK, rcPos.top + fBUTTON_CLICK ) );
	//			}

	//			if ( CHECK_LB_UP_LIKE ( dwMsg ) )
	//			{					
	//				GLGaeaClient::GetInstance().GetCharacter()->ReqStatsUp ( EMINT );
	//			}
	//		}
	//	}
	//	break;

	case CHARACTER_STR_BUTTON:
		{
			if ( CHECK_MOUSE_IN ( dwMsg ) )
			{
				/*activity system, Juver, 2017/11/05 */
				if ( m_pComboBoxTitleRollOver && m_pComboBoxTitleRollOver->IsVisible() )
					return;

				m_pStrText->SetUseTextColor ( 0, TRUE );
				m_pStrText->SetTextColor ( 0, NS_UITEXTCOLOR::GOLD  );

				m_pStrTextStatic->SetUseTextColor ( 0, TRUE );
				m_pStrTextStatic->SetTextColor ( 0, NS_UITEXTCOLOR::GOLD  );

				if ( CHECK_LB_DOWN_LIKE ( dwMsg ) )
				{
					const UIRECT& rcPos = m_pStrDiaableButton->GetGlobalPos ();				
					m_pStrButton->SetGlobalPos ( D3DXVECTOR2 ( rcPos.left + fBUTTON_CLICK, rcPos.top + fBUTTON_CLICK ) );
				}

				if ( CHECK_LB_UP_LIKE ( dwMsg ) )
				{					
					GLGaeaClient::GetInstance().GetCharacter()->ReqStatsUp ( EMSTR );
				}
			}
		}
		break;

	case CHARACTER_STA_BUTTON:
		{
			if ( CHECK_MOUSE_IN ( dwMsg ) )
			{
				/*activity system, Juver, 2017/11/05 */
				if ( m_pComboBoxTitleRollOver && m_pComboBoxTitleRollOver->IsVisible() )
					return;

				m_pStaText->SetUseTextColor ( 0, TRUE );
				m_pStaText->SetTextColor ( 0, NS_UITEXTCOLOR::GOLD  );

				m_pStaTextStatic->SetUseTextColor ( 0, TRUE );
				m_pStaTextStatic->SetTextColor ( 0, NS_UITEXTCOLOR::GOLD  );

				if ( CHECK_LB_DOWN_LIKE ( dwMsg ) )
				{
					const UIRECT& rcPos = m_pStaDiaableButton->GetGlobalPos ();				
					m_pStaButton->SetGlobalPos ( D3DXVECTOR2 ( rcPos.left + fBUTTON_CLICK, rcPos.top + fBUTTON_CLICK ) );
				}

				if ( CHECK_LB_UP_LIKE ( dwMsg ) )
				{					
					GLGaeaClient::GetInstance().GetCharacter()->ReqStatsUp ( EMSTA );
				}
			}
		}
		break;

	case CHARACTER_PREMIUM_TEXT:
		{
			if ( CHECK_MOUSE_IN ( dwMsg ) )
			{
				bool bUseColorName = GLGaeaClient::GetInstance().GetCharacter()->m_bColorName;
				if ( bUseColorName )
				{
					if ( CInnerInterface::GetInstance().BEGIN_COMMON_LINEINFO_MULTI () )
					{
						CInnerInterface::GetInstance().ADD_COMMON_LINEINFO_MULTI ( ID2GAMEWORD("RAN_CHANGE_COLOR_NAME_WINDOW",3), NS_UITEXTCOLOR::WHITE );

						__time64_t tColorNameTime = GLGaeaClient::GetInstance().GetCharacter()->m_tColorName;
						CTime cTime ( tColorNameTime );
						CString strExpireDate = CInnerInterface::GetInstance().MakeString ( ID2GAMEWORD("RAN_CHANGE_COLOR_NAME_WINDOW",4),
							cTime.GetYear(), cTime.GetMonth(), cTime.GetDay (), cTime.GetHour (), cTime.GetMinute () );

						CInnerInterface::GetInstance().ADD_COMMON_LINEINFO_MULTI ( strExpireDate, NS_UITEXTCOLOR::GREEN_WOW );

						CInnerInterface::GetInstance().END_COMMON_LINEINFO_MULTI ();
					}					
				}
			}
		}
		break;

	case CHARACTER_BIRGHTER:
		{
			if ( CHECK_MOUSE_IN ( dwMsg ) )
			{
				GLCharacter* pCharacter = GLGaeaClient::GetInstance().GetCharacter ();

				CString strTemp;				
				strTemp.Format ( "%d", pCharacter->m_nBright );

				CInnerInterface::GetInstance().SHOW_COMMON_LINEINFO ( strTemp, NS_UITEXTCOLOR::WHITE );
			}
		}
		break;

	case CHARACTER_MOBILE_BUTTON:
		{
			if ( CHECK_MOUSEIN_LBUPLIKE ( dwMsg ) )
			{
				DoModal( ID2GAMEINTEXT( "MODAL_MOBILE_NUMBER" ), MODAL_INPUT, EDITBOX_NUMBER, MODAL_MOBILE_NUMBER );
			}
		}
		break;

		/*activity system, Juver, 2017/11/05 */
	case CHARACTER_TITLE_BUTTON:
		{
			if ( CHECK_MOUSE_IN ( dwMsg ) )
			{
				if ( dwMsg & UIMSG_LB_DOWN )
				{
					m_pComboBoxTitleRollOver->SetVisibleSingle( TRUE );
					m_pComboBoxTitleRollOver->SetScrollPercent ( 0.0f );

					m_RollOverID = CHARACTER_TITLE_COMBO_ROLLOVER;
					m_bFirstLBUP = TRUE;
				}
			}
		}break;

		/*activity system, Juver, 2017/11/05 */
	case CHARACTER_TITLE_COMBO_ROLLOVER:
		{
			if ( dwMsg & UI_MSG_COMBOBOX_ROLLOVER_SCROLL )
			{				
				DWORD dwMsg = GetMessageEx ();
				dwMsg &= ~UI_MSG_COMBOBOX_ROLLOVER_SCROLL;
				ResetMessageEx ();
				AddMessageEx ( dwMsg );

				break;
			}

			if ( CHECK_MOUSEIN_LBUPLIKE ( dwMsg ) )
			{				
				int nIndex = m_pComboBoxTitleRollOver->GetSelectIndex ();
				if ( nIndex < 0 ) return ;

				DWORD dwSelected = m_pComboBoxTitleRollOver->GetTextData( nIndex );
				GLGaeaClient::GetInstance().GetCharacter()->ReqChangeBadge( dwSelected );
			}
		}
		break;

	/* 6-29-23 Color Name Card Expiration - ufdev */
	case CHARACTER_COLOR_NAME_TEXT:
		{
			if ( CHECK_MOUSE_IN ( dwMsg ) )
			{
				bool bUseColorName = GLGaeaClient::GetInstance().GetCharacter()->m_bColorName;
				if ( bUseColorName )
				{
					if ( CInnerInterface::GetInstance().BEGIN_COMMON_LINEINFO_MULTI () )
					{
						CInnerInterface::GetInstance().ADD_COMMON_LINEINFO_MULTI ( ID2GAMEWORD("RAN_CHANGE_COLOR_NAME_WINDOW",3), NS_UITEXTCOLOR::WHITE );

						__time64_t tColorNameTime = GLGaeaClient::GetInstance().GetCharacter()->m_tColorName;
						CTime cTime ( tColorNameTime );
						CString strExpireDate = CInnerInterface::GetInstance().MakeString ( ID2GAMEWORD("RAN_CHANGE_COLOR_NAME_WINDOW",4),
							cTime.GetYear(), cTime.GetMonth(), cTime.GetDay (), cTime.GetHour (), cTime.GetMinute () );

						CInnerInterface::GetInstance().ADD_COMMON_LINEINFO_MULTI ( strExpireDate, NS_UITEXTCOLOR::GREEN_WOW );

						CInnerInterface::GetInstance().END_COMMON_LINEINFO_MULTI ();
					}					
				}
			}
		}
		break;

		/* 8-5-23 Change Feed Style - ufdev */
	case CHARACTER_FEED_STYLE_TEXT:
		{
			if ( CHECK_MOUSE_IN ( dwMsg ) )
			{
				bool bUseFeedStyle = GLGaeaClient::GetInstance().GetCharacter()->m_bFeedStyle;
				if ( bUseFeedStyle )
				{
					if ( CInnerInterface::GetInstance().BEGIN_COMMON_LINEINFO_MULTI () )
					{
						CInnerInterface::GetInstance().ADD_COMMON_LINEINFO_MULTI ( ID2GAMEWORD("RAN_CHANGE_FEED_STYLE_WINDOW",3), NS_UITEXTCOLOR::WHITE );

						__time64_t tFeedStyleTime = GLGaeaClient::GetInstance().GetCharacter()->m_tFeedStyle;
						CTime cTime ( tFeedStyleTime );
						CString strExpireDate = CInnerInterface::GetInstance().MakeString ( ID2GAMEWORD("RAN_CHANGE_FEED_STYLE_WINDOW",4),
							cTime.GetYear(), cTime.GetMonth(), cTime.GetDay (), cTime.GetHour (), cTime.GetMinute () );

						CInnerInterface::GetInstance().ADD_COMMON_LINEINFO_MULTI ( strExpireDate, NS_UITEXTCOLOR::GREEN_WOW );

						CInnerInterface::GetInstance().END_COMMON_LINEINFO_MULTI ();
					}					
				}
			}
		}
		break;
	}
}
