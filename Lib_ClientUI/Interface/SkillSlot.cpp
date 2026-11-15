//==============================================================//
//	FileName	: SkillSlot.cpp
//	Project		: RanClientUILib
//==============================================================//

#include "StdAfx.h"
#include "SkillSlot.h"
#include "GameTextControl.h"
#include "UITextControl.h"
#include "SkillImage.h"
#include "GLGaeaClient.h"
#include "InnerInterface.h"
#include "SkillWindowToTray.h"
#include "ModalWindow.h"
#include "ModalCallerID.h"
#include "../Lib_ClientUI/Interface/BasicButton.h"
#include "../Lib_ClientUI/Interface/BasicTextBox.h"
#include "../Lib_Engine/GUInterface/UIKeyCheck.h"
#include "../Lib_Engine/GUInterface/BasicButtonText.h"
#include "../Lib_Engine/DxCommon/DxFontMan.h"
#include "BasicLineBox.h"
#include "BasicLineBoxEx.h"
#include "SkillTrayTab.h"
#include "RANPARAM.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

CSkillSlot::CSkillSlot () :
	m_pNotLearnImage ( NULL ),
	m_pSkillImage ( NULL ),
	m_pSkillUpButton ( NULL ),

	m_pTextBoxLine1 ( NULL ),
	m_pTextBoxLine2 ( NULL ),

	m_sNativeID ( NATIVEID_NULL () ),
	m_bLearnSkill ( FALSE ),
	m_bCanLearn ( FALSE ),
	m_bLEVELUP_ENABLE ( FALSE ),
	m_bSKILLSLOT_MOUSE_IN ( FALSE ),
	m_wLevel ( 0 ),
	nLevel ( 0 )
{
}

CSkillSlot::~CSkillSlot ()
{
}

void CSkillSlot::CreateSubControl ( SNATIVEID sNativeID )
{
	D3DCOLOR dwColor = NS_UITEXTCOLOR::DEFAULT;
	CD3DFontPar* pFont = DxFontMan::GetInstance().LoadDxFont ( _DEFAULT_FONT, 9, _DEFAULT_FONT_FLAG );
	int nTextAlign = TEXT_ALIGN_LEFT;

	CreateControl ( "SKILL_SLOT_BACK_SKILL_IMAGE" );
	CreateControl ( "SKILL_SLOT_BACK_SKILL_TEXT_L" );
	CreateControl ( "SKILL_SLOT_BACK_SKILL_TEXT_M" );
	CreateControl ( "SKILL_SLOT_BACK_SKILL_TEXT_R" );

	if ( sNativeID != NATIVEID_NULL () )
	{
		{
			CSkillImage* pSkillImage = CreateSkillImage ();
			pSkillImage->SetSkill ( sNativeID );
			m_pSkillImage = pSkillImage;
		}

		{
			m_pTextBoxLine1 = CreateStaticControl ( "RNSKILL_SKILL_SLOT_TEXT0", pFont, dwColor, nTextAlign );
			m_pTextBoxLine2 = CreateStaticControl ( "RNSKILL_SKILL_SLOT_TEXT1", pFont, dwColor, nTextAlign );
		}

		{
			m_pNotLearnImage = CreateControl ( "SKILL_SLOT_IMAGE_NOTLEARN" );
		}

		{
			m_pSkillUpButton = CreateFlipButton ( "SKILL_SLOT_LEVEL_UP", "SKILL_SLOT_LEVEL_UP_F", "SKILL_SLOT_LEVEL_UP_OVER", SKILL_SLOT_LEVEL_UP );
		}
	}

	m_sNativeID = sNativeID;
	nLevel = 0;
}

CSkillImage* CSkillSlot::CreateSkillImage ()
{
	CSkillImage* pSkillImage = new CSkillImage;
	pSkillImage->CreateSub ( this, "SKILL_SLOT_IMAGE", UI_FLAG_DEFAULT, SKILL_SLOT_IMAGE );
	pSkillImage->CreateSubControl ();
	pSkillImage->SetUseRender ( TRUE );
	RegisterControl ( pSkillImage );
	return pSkillImage;
}

CUIControl* CSkillSlot::CreateControl ( char* szControl )
{
	CUIControl* pControl = new CUIControl;
	pControl->CreateSub ( this, szControl );
	RegisterControl ( pControl );
	return pControl;
}

CBasicButton* CSkillSlot::CreateFlipButton ( char* szButton, char* szButtonFlip, char* szMouseOver, UIGUID ControlID )
{
	CBasicButton* pButton = new CBasicButton;
	pButton->CreateSub ( this, szButton, UI_FLAG_DEFAULT, ControlID );
	pButton->CreateFlip ( szButtonFlip, CBasicButton::RADIO_FLIP );
	pButton->CreateMouseOver ( szMouseOver );
	RegisterControl ( pButton );
	return pButton;
}

CBasicTextBox* CSkillSlot::CreateStaticControl ( char* szControlKeyword, CD3DFontPar* pFont, D3DCOLOR dwColor, int nAlign )
{
	CBasicTextBox* pStaticText = new CBasicTextBox;
	pStaticText->CreateSub ( this, szControlKeyword );
	pStaticText->SetFont ( pFont );
	pStaticText->SetTextAlign ( nAlign );
	RegisterControl ( pStaticText );
	return pStaticText;
}

void CSkillSlot::Update ( int x, int y, BYTE LB, BYTE MB, BYTE RB, int nScroll, float fElapsedTime, BOOL bFirstControl )
{
	if ( !IsVisible () ) return;

	CUIGroup::Update ( x, y, LB, MB, RB, nScroll, fElapsedTime, bFirstControl );

	if ( m_sNativeID == NATIVEID_NULL () )
		return;

	PGLSKILL pSkill = GLSkillMan::GetInstance().GetData ( m_sNativeID.wMainID, m_sNativeID.wSubID );
	if ( !pSkill )
	{
		GASSERT ( 0 && "invalid skill data." );
		return;
	}

	m_bLearnSkill = FALSE;
	// Recompute every frame; an unlearned slot must not retain this after learning.
	m_bCanLearn = FALSE;

	BOOL bMASTER = GLGaeaClient::GetInstance().GetCharacter()->ISMASTER_SKILL ( m_sNativeID );

	if ( m_pTextBoxLine1 && m_pTextBoxLine2 )
	{
		SCHARSKILL* pCharSkill = GLGaeaClient::GetInstance().GetCharacter()->GETLEARNED_SKILL ( m_sNativeID );
		WORD pCharLevel = GLGaeaClient::GetInstance().GetCharacter()->m_wLevel;

		if ( pCharSkill )
		{
			//========================
			// เรียนแล้ว
			//========================
			m_bLearnSkill = TRUE;
			m_bSKILLSLOT_ACTIVE = TRUE;

			WORD wLevel = pCharSkill->wLevel + 1;
			if ( m_wLevel != wLevel )
			{
				m_wLevel = wLevel;

				m_strLine1.Format ( "%s", pSkill->GetName() );

				if ( !bMASTER )
				{
					m_strLine2.Format ( "%d %s %s. %d",
						pSkill->m_sBASIC.dwGRADE,
						(char*)ID2GAMEWORD ( "RNSKILL_SLOT", 0 ),
						(char*)ID2GAMEWORD ( "RNSKILL_SLOT", 14 ),
						wLevel + nLevel );
				}
				else
				{
					m_strLine2.Format ( "%s", (char*)ID2GAMEWORD ( "RNSKILL_SLOT", 4 ) );
				}

				m_pTextBoxLine1->ClearText ();
				m_pTextBoxLine2->ClearText ();
				m_pTextBoxLine1->SetText ( m_strLine1, NS_UITEXTCOLOR::WHITE );
				m_pTextBoxLine2->SetText ( m_strLine2, NS_UITEXTCOLOR::WHITE );

				AddMessageEx ( UIMSG_LEVEL_UP | UIMSG_TOTOPPARENT );
			}
		}
		else
		{
			//========================
			// ยังไม่เรียน
			//========================
			m_bSKILLSLOT_ACTIVE = FALSE;

			// กันค่าเก่าค้าง
			m_bCanLearn = FALSE;

			m_strLine1.Format ( "%s", pSkill->GetName() );
			m_pTextBoxLine1->ClearText ();
			m_pTextBoxLine1->SetText ( m_strLine1, NS_UITEXTCOLOR::SILVER );

			SKILL::SLEARN_LVL sLVL = pSkill->m_sLEARN.sLVL_STEP[0];
			SNATIVEID NeedSkillID = pSkill->m_sLEARN.sSKILL;

			BOOL NEEDSKILL  = FALSE;
			BOOL NEEDSTATUS = FALSE;
			BOOL NEEDLEVEL  = FALSE;
			BOOL FONT_VALID = FALSE;

			BOOL bNEEDSKP = FALSE;
			DWORD dwSkillPoint = GLGaeaClient::GetInstance().GetCharacter()->m_dwSkillPoint;

			if ( sLVL.dwSKP <= dwSkillPoint ) bNEEDSKP = TRUE;
			if ( pCharLevel < sLVL.dwLEVEL ) NEEDLEVEL = TRUE;
			if ( NeedSkillID != NATIVEID_NULL() ) NEEDSKILL = TRUE;

			const GLCHARLOGIC& sCharData = GLGaeaClient::GetInstance().GetCharacterLogic ();

			if ( sCharData.m_sSUMSTATS.wPow < sLVL.sSTATS.wPow ||
				sCharData.m_sSUMSTATS.wDex < sLVL.sSTATS.wDex ||
				sCharData.m_sSUMSTATS.wSpi < sLVL.sSTATS.wSpi ||
				sCharData.m_sSUMSTATS.wSta < sLVL.sSTATS.wSta ||
				sCharData.m_sSUMSTATS.wStr < sLVL.sSTATS.wStr ||
				sCharData.m_sSUMSTATS.wInt < sLVL.sSTATS.wInt )
			{
				NEEDSTATUS = TRUE;
			}

			if ( NEEDLEVEL && !NEEDSKILL && !NEEDSTATUS )
			{
				m_strLine2.Format ( "%s %d", (char*)ID2GAMEWORD ( "RNSKILL_SLOT", 3 ), sLVL.dwLEVEL );
			}
			else if ( NEEDLEVEL && NEEDSKILL )
			{
				m_strLine2.Format ( "%s %d / %s",
					(char*)ID2GAMEWORD ( "RNSKILL_SLOT", 3 ),
					sLVL.dwLEVEL,
					(char*)ID2GAMEWORD ( "RNSKILL_SLOT", 5 ) );
			}
			else if ( NEEDLEVEL && !NEEDSKILL && NEEDSTATUS )
			{
				if ( sCharData.m_sSUMSTATS.wPow < sLVL.sSTATS.wPow )
					m_strLine2.Format("%s. %d / %s %d",(char*)ID2GAMEWORD ( "RNSKILL_SLOT", 3 ), sLVL.dwLEVEL, ID2GAMEWORD( "RNSKILL_SLOT", 6 ), sLVL.sSTATS.wPow );
				else if ( sCharData.m_sSUMSTATS.wStr < sLVL.sSTATS.wStr )
					m_strLine2.Format("%s. %d / %s %d",(char*)ID2GAMEWORD ( "RNSKILL_SLOT", 3 ), sLVL.dwLEVEL, ID2GAMEWORD( "RNSKILL_SLOT", 9 ), sLVL.sSTATS.wStr);
				else if ( sCharData.m_sSUMSTATS.wSpi < sLVL.sSTATS.wSpi )
					m_strLine2.Format("%s. %d / %s %d",(char*)ID2GAMEWORD ( "RNSKILL_SLOT", 3 ), sLVL.dwLEVEL, ID2GAMEWORD( "RNSKILL_SLOT", 8 ), sLVL.sSTATS.wSpi);
				else if ( sCharData.m_sSUMSTATS.wDex < sLVL.sSTATS.wDex )
					m_strLine2.Format("%s. %d / %s %d",(char*)ID2GAMEWORD ( "RNSKILL_SLOT", 3 ), sLVL.dwLEVEL, ID2GAMEWORD( "RNSKILL_SLOT", 7 ), sLVL.sSTATS.wDex);
				else if ( sCharData.m_sSUMSTATS.wInt < sLVL.sSTATS.wInt )
					m_strLine2.Format("%s. %d / %s %d",(char*)ID2GAMEWORD ( "RNSKILL_SLOT", 3 ), sLVL.dwLEVEL, ID2GAMEWORD( "RNSKILL_SLOT", 11 ), sLVL.sSTATS.wInt);
				else if ( sCharData.m_sSUMSTATS.wSta < sLVL.sSTATS.wSta )
					m_strLine2.Format("%s. %d / %s %d",(char*)ID2GAMEWORD ( "RNSKILL_SLOT", 3 ), sLVL.dwLEVEL, ID2GAMEWORD( "RNSKILL_SLOT", 10 ), sLVL.sSTATS.wSta);
			}
			else if ( !NEEDLEVEL && !NEEDSKILL && NEEDSTATUS )
			{
				if ( sCharData.m_sSUMSTATS.wPow < sLVL.sSTATS.wPow )
					m_strLine2.Format("%s %d", ID2GAMEWORD( "RNSKILL_SLOT", 6 ), sLVL.sSTATS.wPow );
				else if ( sCharData.m_sSUMSTATS.wStr < sLVL.sSTATS.wStr )
					m_strLine2.Format("%s %d", ID2GAMEWORD( "RNSKILL_SLOT", 9 ), sLVL.sSTATS.wStr);
				else if ( sCharData.m_sSUMSTATS.wSpi < sLVL.sSTATS.wSpi )
					m_strLine2.Format("%s %d", ID2GAMEWORD( "RNSKILL_SLOT", 8 ), sLVL.sSTATS.wSpi);
				else if ( sCharData.m_sSUMSTATS.wDex < sLVL.sSTATS.wDex )
					m_strLine2.Format("%s %d", ID2GAMEWORD( "RNSKILL_SLOT", 7 ), sLVL.sSTATS.wDex);
				else if ( sCharData.m_sSUMSTATS.wInt < sLVL.sSTATS.wInt )
					m_strLine2.Format("%s %d", ID2GAMEWORD( "RNSKILL_SLOT", 11 ), sLVL.sSTATS.wInt);
				else if ( sCharData.m_sSUMSTATS.wSta < sLVL.sSTATS.wSta )
					m_strLine2.Format("%s %d", ID2GAMEWORD( "RNSKILL_SLOT", 10 ), sLVL.sSTATS.wSta);
			}
			else
			{
				//========================
				// ปุ่ม "เรียนสกิลใหม่" (เดิม no-scroll)
				//========================
				if ( bNEEDSKP )
				{
					FONT_VALID = TRUE;
					m_bSKILLSLOT_ACTIVE = FALSE;

					if ( RANPARAM::bLearnSkillNoScroll )
					{
						// เปิดระบบ no-scroll: กดเรียนได้
						m_bCanLearn = TRUE;
						m_strLine2.Format ( "%s %d %s. %d",
							(char*)ID2GAMEWORD ( "RNSKILL_SLOT", 0 ),
							pSkill->m_sBASIC.dwGRADE,
							(char*)ID2GAMEWORD ( "RNSKILL_SLOT", 3 ),
							nLevel );
					}
					else
					{
						// ปิดระบบ no-scroll: ต้องใช้คัมภีร์
						m_bCanLearn = FALSE;
						m_strLine2.Format ( "ต้องใช้คัมภีร์สกิลเพื่อเรียนสกิล" );
					}
				}
				else
				{
					m_bCanLearn = FALSE;
					FONT_VALID = FALSE;
					m_bSKILLSLOT_ACTIVE = FALSE;
					m_strLine2.Format ( "Skill Point %d", sLVL.dwSKP );
				}
			}

			m_pTextBoxLine2->ClearText ();
			if ( !FONT_VALID )
				m_pTextBoxLine2->SetText ( m_strLine2, NS_UITEXTCOLOR::RED );
			else
				m_pTextBoxLine2->SetText ( m_strLine2, NS_UITEXTCOLOR::SILVER );
		}
	}

	if ( m_pNotLearnImage )
		m_pNotLearnImage->SetVisibleSingle ( !m_bLearnSkill );

	if ( m_pSkillUpButton )
	{
		if ( m_bLearnSkill )
			m_bLEVELUP_ENABLE = !bMASTER && ( GLGaeaClient::GetInstance().GetCharacter()->CHECKLEARNABLE_SKILL ( m_sNativeID ) == EMSKILL_LEARN_OK );
		else
			m_bLEVELUP_ENABLE = FALSE;

		// ปิด no-scroll -> ปุ่ม Flip เฉพาะตอนอัปสกิลได้
		// เปิด no-scroll -> Flip ได้ทั้งอัปสกิล หรือเรียนสกิลใหม่
		if ( !RANPARAM::bLearnSkillNoScroll )
			m_pSkillUpButton->SetFlip ( m_bLEVELUP_ENABLE );
		else
			m_pSkillUpButton->SetFlip ( m_bLEVELUP_ENABLE || ( !m_bLearnSkill && m_bCanLearn ) );

		m_pSkillUpButton->SetVisibleMouseOver( m_bLEVELUP_ENABLE );
	}

	if ( m_bLearnSkill )
	{
		if ( m_pSkillImage )
			m_pSkillImage->SetSkillProcess ( m_sNativeID );
	}
}

void CSkillSlot::TranslateUIMessage ( UIGUID ControlID, DWORD dwMsg )
{
	switch ( ControlID )
	{
	case SKILL_SLOT_IMAGE:
		{
			if ( CHECK_MOUSE_IN ( dwMsg ) )
			{
				AddMessageEx ( UIMSG_MOUSEIN_SKILLIMAGE | UIMSG_TOTOPPARENT );
			}

			if ( CHECK_MOUSE_IN ( dwMsg ) && m_bLearnSkill )
			{
				if ( dwMsg & UIMSG_LB_DOWN )
				{
					PGLSKILL pSkill = GLSkillMan::GetInstance().GetData ( m_sNativeID.wMainID, m_sNativeID.wSubID );
					if ( !pSkill )
					{
						GASSERT ( 0 && "invalid skill data." );
						return;
					}

					// passive skill เอาไปใส่ tray ไม่ได้
					if ( pSkill->m_sBASIC.emROLE == SKILL::EMROLE_PASSIVE ) return;

					CSkillWindowToTray* pSkillWindowToTray = CInnerInterface::GetInstance().GetSkillWindowToTray ();
					if ( !pSkillWindowToTray ) return;

					pSkillWindowToTray->SetSkill ( m_sNativeID );
					CInnerInterface::GetInstance().HideGroup ( QUICK_SKILL_TRAY_OPEN_BUTTON );
					CInnerInterface::GetInstance().ShowGroupBottom ( QUICK_SKILL_TRAY_TAB_WINDOW );
				}
			}
		}
		break;

	case SKILL_SLOT_LEVEL_UP:
		{
			// Do not show an upgrade hint or act on stale button state for a mastered skill.
			if ( GLGaeaClient::GetInstance().GetCharacter()->ISMASTER_SKILL ( m_sNativeID ) ) return;

			if ( CHECK_MOUSE_IN ( dwMsg ) )
			{
				if ( m_bLearnSkill )
					AddMessageEx ( UIMSG_MOUSEIN_BUTTON | UIMSG_TOTOPPARENT );
				else
					AddMessageEx ( UIMSG_MOUSEIN_BUTTON2 | UIMSG_TOTOPPARENT );

				//=====================================================
				// 1) อัปสกิล (ที่เรียนแล้ว) ต้องมาก่อนเสมอ
				//=====================================================
				if ( m_bLEVELUP_ENABLE && (dwMsg & UIMSG_LB_UP) )
				{
					SCHARSKILL* pCharSkill = GLGaeaClient::GetInstance().GetCharacter()->GETLEARNED_SKILL ( m_sNativeID );
					BOOL bMASTER = GLGaeaClient::GetInstance().GetCharacter()->ISMASTER_SKILL ( m_sNativeID );

					if ( pCharSkill && !bMASTER )
					{
						PGLSKILL pSkill = GLSkillMan::GetInstance().GetData ( m_sNativeID.wMainID, m_sNativeID.wSubID );
						if ( !pSkill )
						{
							GASSERT ( 0 && "" );
							return;
						}

						CInnerInterface::GetInstance().SetSkillUpID ( m_sNativeID.dwID );

						CString strLevelUp = CInnerInterface::GetInstance().MakeString(
							ID2GAMEINTEXT("SKILL_LEVEL_UP_CONFIRM"),
							pSkill->GetName()
						);

						DoModal ( strLevelUp, MODAL_QUESTION, YESNO, MODAL_SKILL_LEVEL_UP_CONFIRM );
					}

					return; // กันไหลไปชนส่วนเรียนสกิลใหม่
				}

				//=====================================================
				// 2) เรียนสกิลใหม่แบบ no-scroll (เฉพาะตอนยังไม่เรียน)
				//=====================================================
				if ( !m_bLearnSkill && (dwMsg & UIMSG_LB_UP) )
				{
					// ปิดระบบ no-scroll -> แจ้งเตือนและไม่ส่งคำสั่ง
					if ( !RANPARAM::bLearnSkillNoScroll )
					{
						CInnerInterface::GetInstance().PrintMsgText(
							NS_UITEXTCOLOR::DISABLE,
							"ระบบเรียนสกิลแบบไม่ใช้คัมภีร์ถูกปิด: กรุณาใช้คัมภีร์สกิล"
						);
						return;
					}

					// เปิดระบบแล้วค่อยส่งเมื่อเรียนได้จริง
					if ( m_bCanLearn )
					{
						GLGaeaClient::GetInstance().GetCharacter()->ReqNonInvenSkill( m_sNativeID );
						return;
					}
				}
			}
		}
		break;
	}

	CUIGroup::TranslateUIMessage( ControlID, dwMsg );
}
