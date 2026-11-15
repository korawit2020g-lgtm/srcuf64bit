#include "StdAfx.h"
#include "MonsterHuntPage.h"
#include "BasicTextBox.h"
#include "BasicTextButton.h"
#include "BasicLineBox.h"
#include "BasicLineBoxEx.h"
#include "d3dfont.h"
#include "GameTextControl.h"
#include "UITextControl.h"
#include "GLMonsterHuntClient.h"
#include "RANPARAM.h"

namespace
{
	const char* MonsterHuntText( const char* szKey, const char* szFallback )
	{
		const char* szText = ID2GAMEINTEXT( szKey );
		return (szText && szText[0]) ? szText : szFallback;
	}
}

CMonsterHuntPage::CMonsterHuntPage()
	: m_pTitle(NULL), m_pObjective(NULL), m_pState(NULL), m_pNextTime(NULL), m_pRemainTime(NULL)
	, m_pPlayerLimit(NULL), m_pLevelReq(NULL), m_pRegister(NULL), m_pRejoin(NULL)
	, m_fUpdateTime(0.0f) {}

CMonsterHuntPage::~CMonsterHuntPage() {}

CBasicTextBox* CMonsterHuntPage::CreateText( const char* szControl, CD3DFontPar* pFont, int nAlign )
{
	CBasicTextBox* pText = new CBasicTextBox;
	pText->CreateSub( this, szControl );
	pText->SetFont( pFont );
	pText->SetTextAlign( nAlign );
	RegisterControl( pText );
	return pText;
}

void CMonsterHuntPage::CreateSubControl()
{
	CD3DFontPar* pFont = DxFontMan::GetInstance().LoadDxFont( _DEFAULT_FONT, 9, _DEFAULT_FONT_SHADOW_FLAG );

	/* Match the Tyranny page: separate header, information and status panels. */
	const char* szPanels[] =
	{
		"MONSTER_HUNT_PAGE_LINEBOX_HEAD",
		"MONSTER_HUNT_PAGE_LINEBOX_BODY",
		"MONSTER_HUNT_PAGE_LINEBOX_BOTTOM"
	};
	for ( int i=0; i<3; ++i )
	{
		if ( i == 0 )
		{
			CBasicLineBoxEx* pHeader = new CBasicLineBoxEx;
			pHeader->CreateSub( this, szPanels[i], UI_FLAG_DEFAULT );
			pHeader->CreateBaseBoxDialogueBlackBack( const_cast<char*>(szPanels[i]) );
			RegisterControl( pHeader );
		}
		else
		{
			CBasicLineBox* pBackground = new CBasicLineBox;
			pBackground->CreateSub( this, "BASIC_LINE_BOX_QUEST_LIST", UI_FLAG_XSIZE|UI_FLAG_YSIZE );
			pBackground->CreateBaseBoxQuestList( const_cast<char*>(szPanels[i]) );
			RegisterControl( pBackground );
		}

		CBasicLineBox* pBorder = new CBasicLineBox;
		pBorder->CreateSub( this, "BASIC_LINE_BOX_WHITE", UI_FLAG_XSIZE|UI_FLAG_YSIZE );
		pBorder->CreateBaseBoxWhiteBlankBody( const_cast<char*>(szPanels[i]) );
		RegisterControl( pBorder );
	}

	m_pTitle = CreateText( "MONSTER_HUNT_PAGE_TITLE", pFont, TEXT_ALIGN_LEFT|TEXT_ALIGN_CENTER_Y );
	m_pObjective = CreateText( "MONSTER_HUNT_PAGE_OBJECTIVE", pFont, TEXT_ALIGN_LEFT );
	m_pState = CreateText( "MONSTER_HUNT_PAGE_STATE", pFont, TEXT_ALIGN_LEFT|TEXT_ALIGN_CENTER_Y );
	m_pNextTime = CreateText( "MONSTER_HUNT_PAGE_NEXT_TIME", pFont, TEXT_ALIGN_LEFT|TEXT_ALIGN_CENTER_Y );
	m_pRemainTime = CreateText( "MONSTER_HUNT_PAGE_REMAIN_TIME", pFont, TEXT_ALIGN_LEFT|TEXT_ALIGN_CENTER_Y );
	m_pLevelReq = CreateText( "MONSTER_HUNT_PAGE_LEVEL_REQ", pFont, TEXT_ALIGN_LEFT|TEXT_ALIGN_CENTER_Y );
	m_pTitle->AddText( MonsterHuntText("MONSTER_HUNT_TITLE","Monster Hunt"), NS_UITEXTCOLOR::ORANGE );
	m_pObjective->AddText( MonsterHuntText("MONSTER_HUNT_OBJECTIVE","Hunt monsters together until the event time ends."), NS_UITEXTCOLOR::WHITE );

	CBasicLineBox* pImageBorder = new CBasicLineBox;
	pImageBorder->CreateSub( this, "BASIC_LINE_BOX_WHITE", UI_FLAG_XSIZE|UI_FLAG_YSIZE );
	pImageBorder->CreateBaseBoxWhiteBlankBody( "MONSTER_HUNT_PAGE_IMAGE_BOX" );
	RegisterControl( pImageBorder );
	CUIControl* pEventImage = new CUIControl;
	pEventImage->CreateSub( this, "MONSTER_HUNT_PAGE_EVENT_IMAGE", UI_FLAG_XSIZE|UI_FLAG_YSIZE );
	RegisterControl( pEventImage );

	CBasicLineBox* pDetailBackground = new CBasicLineBox;
	pDetailBackground->CreateSub( this, "BASIC_LINE_BOX_QUEST_LIST", UI_FLAG_XSIZE|UI_FLAG_YSIZE );
	pDetailBackground->CreateBaseBoxQuestList( "MONSTER_HUNT_PAGE_DETAIL_BOX" );
	RegisterControl( pDetailBackground );
	CBasicLineBox* pDetailBorder = new CBasicLineBox;
	pDetailBorder->CreateSub( this, "BASIC_LINE_BOX_WHITE", UI_FLAG_XSIZE|UI_FLAG_YSIZE );
	pDetailBorder->CreateBaseBoxWhiteBlankBody( "MONSTER_HUNT_PAGE_DETAIL_BOX" );
	RegisterControl( pDetailBorder );

	CBasicTextBox* pDetailTitle = CreateText( "MONSTER_HUNT_PAGE_DETAIL_TITLE", pFont, TEXT_ALIGN_LEFT );
	CBasicTextBox* pDetail1 = CreateText( "MONSTER_HUNT_PAGE_DETAIL_1", pFont, TEXT_ALIGN_LEFT );
	CBasicTextBox* pDetail2 = CreateText( "MONSTER_HUNT_PAGE_DETAIL_2", pFont, TEXT_ALIGN_LEFT );
	CBasicTextBox* pDetail3 = CreateText( "MONSTER_HUNT_PAGE_DETAIL_3", pFont, TEXT_ALIGN_LEFT );
	pDetailTitle->AddText( MonsterHuntText("MONSTER_HUNT_DETAIL_TITLE","Event Details"), NS_UITEXTCOLOR::ORANGE );
	pDetail1->AddText( MonsterHuntText("MONSTER_HUNT_DETAIL_1","Hunt the boss and monsters together."), NS_UITEXTCOLOR::WHITE );
	pDetail2->AddText( MonsterHuntText("MONSTER_HUNT_DETAIL_2","PvE only - players cannot attack each other."), NS_UITEXTCOLOR::WHITE );
	pDetail3->AddText( MonsterHuntText("MONSTER_HUNT_DETAIL_3","Remain in the map until the event ends."), NS_UITEXTCOLOR::WHITE );

	m_pRegister = new CBasicTextButton;
	m_pRegister->CreateSub( this, "BASIC_TEXT_BUTTON22", UI_FLAG_XSIZE, MONSTER_HUNT_BUTTON_REGISTER );
	m_pRegister->CreateBaseButton( "MONSTER_HUNT_PAGE_REGISTER_BUTTON", CBasicTextButton::SIZE22, CBasicButton::CLICK_FLIP, MonsterHuntText("MONSTER_HUNT_REGISTER_BUTTON","Register") );
	RegisterControl( m_pRegister );

	m_pRejoin = new CBasicTextButton;
	m_pRejoin->CreateSub( this, "BASIC_TEXT_BUTTON22", UI_FLAG_XSIZE, MONSTER_HUNT_BUTTON_REJOIN );
	m_pRejoin->CreateBaseButton( "MONSTER_HUNT_PAGE_REJOIN_BUTTON", CBasicTextButton::SIZE22, CBasicButton::CLICK_FLIP, MonsterHuntText("MONSTER_HUNT_REJOIN_BUTTON","Rejoin") );
	RegisterControl( m_pRejoin );
}

void CMonsterHuntPage::TranslateUIMessage( UIGUID ControlID, DWORD dwMsg )
{
	CUIGroup::TranslateUIMessage( ControlID, dwMsg );
	if ( !RANPARAM::bFeatureDungeon || !RANPARAM::bFeatureMonsterHunt ) return;
	if ( !CHECK_MOUSEIN_LBUPLIKE(dwMsg) ) return;
	if ( ControlID == MONSTER_HUNT_BUTTON_REGISTER )
		GLMonsterHuntClient::GetInstance().RequestRegister( !GLMonsterHuntClient::GetInstance().m_bRegistered );
	else if ( ControlID == MONSTER_HUNT_BUTTON_REJOIN )
		GLMonsterHuntClient::GetInstance().RequestRejoin();
}

void CMonsterHuntPage::Update( int x, int y, BYTE LB, BYTE MB, BYTE RB, int nScroll, float fElapsedTime, BOOL bFirstControl )
{
	CUIGroup::Update( x, y, LB, MB, RB, nScroll, fElapsedTime, bFirstControl );
	m_fUpdateTime += fElapsedTime;
	if ( m_fUpdateTime >= 0.5f ) { UpdateInfo(); m_fUpdateTime=0.0f; }
}

void CMonsterHuntPage::UpdateInfo()
{
	GLMonsterHuntClient& eventData = GLMonsterHuntClient::GetInstance();
	const char* stateKey = "MONSTER_HUNT_STATE_ENDED";
	if ( eventData.m_emState == MONSTER_HUNT_STATE_REGISTER ) stateKey="MONSTER_HUNT_STATE_REGISTER";
	else if ( eventData.m_emState == MONSTER_HUNT_STATE_BATTLE ) stateKey="MONSTER_HUNT_STATE_BATTLE";

	const char* stateFallback = "Closed";
	if ( eventData.m_emState == MONSTER_HUNT_STATE_REGISTER ) stateFallback="Registration Open";
	else if ( eventData.m_emState == MONSTER_HUNT_STATE_BATTLE ) stateFallback="Hunting In Progress";
	if ( m_pState ) { m_pState->ClearText(); m_pState->AddText(MonsterHuntText(stateKey,stateFallback),NS_UITEXTCOLOR::WHITE); }
	if ( m_pNextTime )
	{
		CString text;
		if ( eventData.m_bDailyPartyMode )
		{
			if ( eventData.m_bResetUnlimited )
			{
				text.Format( MonsterHuntText("MONSTER_HUNT_DAILY_STATUS_UNLIMITED","Entries: %d/%d  Reset cards: unlimited"),
					eventData.m_byEntryRemain,eventData.m_byEntryLimit );
			}
			else
			{
				text.Format( MonsterHuntText("MONSTER_HUNT_DAILY_STATUS","Entries: %d/%d  Reset: %d/%d"),
					eventData.m_byEntryRemain,eventData.m_byEntryLimit,
					eventData.m_byResetRemain,eventData.m_byResetLimit );
			}
		}
		else
		{
			text.Format("%02d:%02d - %02d:%02d",eventData.m_sScheduleNext.wBattleStartHour,eventData.m_sScheduleNext.wBattleStartMinute,eventData.m_sScheduleNext.wBattleEndHour,eventData.m_sScheduleNext.wBattleEndMinute);
		}
		m_pNextTime->ClearText(); m_pNextTime->AddText(text.GetString(),NS_UITEXTCOLOR::WHITE);
	}
	if ( m_pRemainTime )
	{
		m_pRemainTime->ClearText();
		if ( eventData.m_emState == MONSTER_HUNT_STATE_REGISTER || eventData.m_emState == MONSTER_HUNT_STATE_BATTLE )
		{
			int nRemain = (int)(eventData.m_fRemain + 0.999f);
			if ( nRemain < 0 ) nRemain = 0;
			const char* szKey = eventData.m_emState == MONSTER_HUNT_STATE_REGISTER ? "MONSTER_HUNT_REGISTER_TIME_REMAIN" : "MONSTER_HUNT_BATTLE_TIME_REMAIN";
			const char* szFallback = eventData.m_emState == MONSTER_HUNT_STATE_REGISTER ? "Registration closes in: %02d:%02d" : "Event ends in: %02d:%02d";
			CString text; text.Format( MonsterHuntText(szKey,szFallback), nRemain/60, nRemain%60 );
			m_pRemainTime->AddText( text.GetString(), NS_UITEXTCOLOR::YELLOW );
		}
	}
	if ( m_pLevelReq ) { CString text; text.Format(MonsterHuntText("MONSTER_HUNT_LEVEL_REQ","Required level: %d"),eventData.m_wLevelReq); m_pLevelReq->ClearText(); m_pLevelReq->AddText(text.GetString(),NS_UITEXTCOLOR::WHITE); }
	if ( m_pRegister )
	{
		m_pRegister->SetOneLineText( MonsterHuntText("MONSTER_HUNT_REGISTER_BUTTON","Register") );
		m_pRegister->SetVisibleSingle( !eventData.m_bRegistered );
	}
	if ( m_pRejoin ) m_pRejoin->SetVisibleSingle( eventData.m_bRegistered && eventData.IsBattle() );
}
