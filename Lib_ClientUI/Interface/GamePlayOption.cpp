#include "StdAfx.h"
#include "GamePlayOption.h"
#include "./BasicButton.h"
#include "./BasicTextBox.h"
#include "GameTextControl.h"
#include "UITextControl.h"
#include "../Lib_Engine/DxCommon/DxFontMan.h"

#include "DxParamSet.h"
#include "RANPARAM.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

CBasicGamePlayOption::CBasicGamePlayOption () :
	m_pFont ( NULL ),
	m_pConftButton ( NULL ),
	m_pRideButton ( NULL ),
	m_pTradeButton ( NULL ),
	m_pPartyButton ( NULL ),
	m_pSimpleHPButton ( NULL ),
	m_pFriendButton ( NULL ),
	m_pMovableOnChatButton ( NULL ),
	m_pShowTipButton ( NULL ),

	/*character simple, Juver, 2017/10/01 */
	m_pCharacterSimpleButton(NULL),  
	m_bCharacterSimple(FALSE),

	/*skill effect setting, Juver, 2017/10/01 */
	m_pHideSkillEffectButton(NULL),  
	m_bHideSkillEffect(FALSE),
	/*Hide damage For juver Xcode 2025/04/24 */
	m_pHideDamageDisplayButton(NULL),
	m_bHideDamageDisplay(FALSE),

	/*charinfoview , Juver, 2017/11/12 */
	m_pPrivateStats(NULL),
	m_bPrivateStats(TRUE),
	/* 8-7-23 MMR System - ufdev */
	m_pPrivateMMR(NULL),
	m_bPrivateMMR(FALSE)
	/////////////////////////////////////////////////////////////////////////////
	// LG-7 CWRanking
	, m_pCWRankingButton(NULL)
	/////////////////////////////////////////////////////////////////////////////
{
}

CBasicGamePlayOption::~CBasicGamePlayOption ()
{
}

void CBasicGamePlayOption::CreateSubControl ()
{
	m_pFont = DxFontMan::GetInstance().LoadDxFont ( _DEFAULT_FONT, 9, _DEFAULT_FONT_FLAG );

	CBasicTextBox* pTextBox = NULL;

	{	//	�⺻ �ؽ�Ʈ		
		DWORD dwFontColor = NS_UITEXTCOLOR::DEFAULT;
		int nAlign = TEXT_ALIGN_LEFT;

		//	�ڵ� ��� �ź�
		pTextBox = CreateStaticControl ( "HWOPTION_GAMEPLAY_CONFT_STATIC", m_pFont, dwFontColor, nAlign );
		pTextBox->SetOneLineText ( ID2GAMEWORD ( "HWOPTION_GAMEPLAY_OPTION", 0 ) );

		//	�ڵ� �ŷ� �ź�
		pTextBox = CreateStaticControl ( "HWOPTION_GAMEPLAY_TRADE_STATIC", m_pFont, dwFontColor, nAlign );
		pTextBox->SetOneLineText ( ID2GAMEWORD ( "HWOPTION_GAMEPLAY_OPTION", 1 ) );

		//	�ڵ� ��Ƽ �ź�
		pTextBox = CreateStaticControl ( "HWOPTION_GAMEPLAY_PARTY_STATIC", m_pFont, dwFontColor, nAlign );
		pTextBox->SetOneLineText ( ID2GAMEWORD ( "HWOPTION_GAMEPLAY_OPTION", 2 ) );

		//	�̴� HP ǥ��
		pTextBox = CreateStaticControl ( "HWOPTION_GAMEPLAY_SIMPLEHP_STATIC", m_pFont, dwFontColor, nAlign );
		pTextBox->SetOneLineText ( ID2GAMEWORD ( "HWOPTION_GAMEPLAY_OPTION", 3 ) );

		//	�ڵ� ģ�� �ź�
		pTextBox = CreateStaticControl ( "HWOPTION_GAMEPLAY_FRIEND_STATIC", m_pFont, dwFontColor, nAlign );
		pTextBox->SetOneLineText ( ID2GAMEWORD ( "HWOPTION_GAMEPLAY_OPTION", 4 ) );

		//	����â �⺻ ��ġ��
		pTextBox = CreateStaticControl ( "HWOPTION_GAMEPLAY_DEFAULTPOS_STATIC", m_pFont, dwFontColor, nAlign );
		pTextBox->SetOneLineText ( ID2GAMEWORD ( "HWOPTION_GAMEPLAY_OPTION", 5 ) );

		//  ä��â �ձ�
		pTextBox = CreateStaticControl ( "HWOPTION_GAMEPLAY_MOVABLE_ON_CHAT_STATIC", m_pFont, dwFontColor, nAlign );
		pTextBox->SetOneLineText ( ID2GAMEWORD ( "HWOPTION_GAMEPLAY_OPTION", 6 ) );

		//  �� ����
		pTextBox = CreateStaticControl ( "HWOPTION_GAMEPLAY_SHOW_TIP_STATIC", m_pFont, dwFontColor, nAlign );
		pTextBox->SetOneLineText ( ID2GAMEWORD ( "HWOPTION_GAMEPLAY_OPTION", 7 ) );

		//  ���� ����
		pTextBox = CreateStaticControl ( "HWOPTION_GAMEPLAY_FORCED_ATTACK_STATIC", m_pFont, dwFontColor, nAlign );
		pTextBox->SetOneLineText ( ID2GAMEWORD ( "HWOPTION_GAMEPLAY_OPTION", 8 ) );

		//  �̸� �׻� ǥ��
		pTextBox = CreateStaticControl ( "HWOPTION_GAMEPLAY_NAME_DISPLAY_STATIC", m_pFont, dwFontColor, nAlign );
		pTextBox->SetOneLineText ( ID2GAMEWORD ( "HWOPTION_GAMEPLAY_OPTION", 9 ) );

		//  ��Ȱ ��ų ����
		pTextBox = CreateStaticControl ( "HWOPTION_GAMEPLAY_REVIVAL_STATIC", m_pFont, dwFontColor, nAlign );
		pTextBox->SetOneLineText ( ID2GAMEWORD ( "HWOPTION_GAMEPLAY_OPTION", 10 ) );

		/* 8-7-23 MMR System - ufdev */
		pTextBox = CreateStaticControl ( "HWOPTION_GAMEPLAY_PRIVATE_MMR_STATIC", m_pFont, dwFontColor, nAlign );
		pTextBox->SetOneLineText ( ID2GAMEWORD ( "HWOPTION_GAMEPLAY_EX", 4 ) );

		/*character simple, Juver, 2017/10/01 */
		//pTextBox = CreateStaticControl ( "HWOPTION_GAMEPLAY_CHARACTER_SIMPLE_STATIC", m_pFont, dwFontColor, nAlign );
		//pTextBox->SetOneLineText ( ID2GAMEWORD ( "HWOPTION_GAMEPLAY_EX", 0 ) );

		/*skill effect setting, Juver, 2017/10/01 */
		//pTextBox = CreateStaticControl ( "HWOPTION_GAMEPLAY_HIDE_SKILL_EFFECT_STATIC", m_pFont, dwFontColor, nAlign );
		//pTextBox->SetOneLineText ( ID2GAMEWORD ( "HWOPTION_GAMEPLAY_EX", 1 ) );

		/*Hide damage For juver Xcode 2025/04/24 */
		pTextBox = CreateStaticControl ( "HWOPTION_GAMEPLAY_HIDE_DAMAGE_DISPLAY_STATIC", m_pFont, dwFontColor, nAlign );
		pTextBox->SetOneLineText ( ID2GAMEWORD ( "HWOPTION_GAMEPLAY_EX", 5) );
	
		/*charinfoview , Juver, 2017/11/12 */
		//pTextBox = CreateStaticControl ( "HWOPTION_GAMEPLAY_PRIVATE_STATS_STATIC", m_pFont, dwFontColor, nAlign );
		//pTextBox->SetOneLineText ( ID2GAMEWORD ( "HWOPTION_GAMEPLAY_EX", 2 ) );

		//pTextBox = CreateStaticControl ( "HWOPTION_GAMEPLAY_RIDE_STATIC", m_pFont, dwFontColor, nAlign );
		//pTextBox->SetOneLineText ( ID2GAMEWORD ( "HWOPTION_GAMEPLAY_EX", 3 ) );
	}

	{	//	���
		//	��ư
		m_pConftButton = CreateFlipButton( "HWOPTION_GAMEPLAY_CONFT_BUTTON", "HWOPTION_GAMEPLAY_CONFT_BUTTON_F", HWOPTION_GAMEPLAY_CONFT_BUTTON );
		m_pTradeButton = CreateFlipButton( "HWOPTION_GAMEPLAY_TRADE_BUTTON", "HWOPTION_GAMEPLAY_TRADE_BUTTON_F", HWOPTION_GAMEPLAY_TRADE_BUTTON );
		m_pPartyButton = CreateFlipButton( "HWOPTION_GAMEPLAY_PARTY_BUTTON", "HWOPTION_GAMEPLAY_PARTY_BUTTON_F", HWOPTION_GAMEPLAY_PARTY_BUTTON );
		m_pSimpleHPButton = CreateFlipButton( "HWOPTION_GAMEPLAY_SIMPLEHP_BUTTON", "HWOPTION_GAMEPLAY_SIMPLEHP_BUTTON_F", HWOPTION_GAMEPLAY_SIMPLEHP_BUTTON );
		m_pFriendButton = CreateFlipButton( "HWOPTION_GAMEPLAY_FRIEND_BUTTON", "HWOPTION_GAMEPLAY_FRIEND_BUTTON_F", HWOPTION_GAMEPLAY_FRIEND_BUTTON );
		m_pMovableOnChatButton = CreateFlipButton( "HWOPTION_GAMEPLAY_MOVABLE_ON_CHAT_BUTTON", "HWOPTION_GAMEPLAY_MOVABLE_ON_CHAT_BUTTON_F", HWOPTION_GAMEPLAY_MOVABLE_ON_CHAT_BUTTON );
		m_pShowTipButton = CreateFlipButton( "HWOPTION_GAMEPLAY_SHOW_TIP_BUTTON", "HWOPTION_GAMEPLAY_SHOW_TIP_BUTTON_F", HWOPTION_GAMEPLAY_SHOW_TIP_BUTTON );
		m_pForcedAttackButton = CreateFlipButton( "HWOPTION_GAMEPLAY_FORCED_ATTACK_BUTTON", "HWOPTION_GAMEPLAY_FORCED_ATTACK_BUTTON_F", HWOPTION_GAMEPLAY_FORCED_ATTACK_BUTTON );
		m_pNameDisplayButton = CreateFlipButton( "HWOPTION_GAMEPLAY_NAME_DISPLAY_BUTTON", "HWOPTION_GAMEPLAY_NAME_DISPLAY_BUTTON_F", HWOPTION_GAMEPLAY_NAME_DISPLAY_BUTTON );
		m_pRevivalButton = CreateFlipButton( "HWOPTION_GAMEPLAY_REVIVAL_BUTTON", "HWOPTION_GAMEPLAY_REVIVAL_BUTTON_F", HWOPTION_GAMEPLAY_REVIVAL_BUTTON );
		/* 8-7-23 MMR System - ufdev */
		m_pPrivateMMR = CreateFlipButton( "HWOPTION_GAMEPLAY_PRIVATE_MMR_BUTTON", "HWOPTION_GAMEPLAY_PRIVATE_MMR_BUTTON_F", HWOPTION_GAMEPLAY_PRIVATE_MMR_BUTTON );
		//m_pRideButton = CreateFlipButton( "HWOPTION_GAMEPLAY_RIDE_BUTTON", "HWOPTION_GAMEPLAY_RIDE_BUTTON_F", HWOPTION_GAMEPLAY_RIDE_BUTTON );

		/*character simple, Juver, 2017/10/01 */
		//m_pCharacterSimpleButton = CreateFlipButton( "HWOPTION_GAMEPLAY_CHARACTER_SIMPLE_BUTTON", "HWOPTION_GAMEPLAY_CHARACTER_SIMPLE_BUTTON_F", HWOPTION_GAMEPLAY_CHARACTER_SIMPLE_BUTTON );

		/*skill effect setting, Juver, 2017/10/01 */
		//m_pHideSkillEffectButton = CreateFlipButton( "HWOPTION_GAMEPLAY_HIDE_SKILL_EFFECT_BUTTON", "HWOPTION_GAMEPLAY_HIDE_SKILL_EFFECT_BUTTON_F", HWOPTION_GAMEPLAY_HIDE_SKILL_EFFECT_BUTTON );

		/*Hide damage For juver Xcode 2025/04/24 */
		m_pHideDamageDisplayButton = CreateFlipButton( "HWOPTION_GAMEPLAY_HIDE_DAMAGE_DISPLAY_BUTTON", "HWOPTION_GAMEPLAY_HIDE_DAMAGE_DISPLAY_BUTTON_F", HWOPTION_GAMEPLAY_HIDE_DAMAGE_DISPLAY_BUTTON );
		/*charinfoview , Juver, 2017/11/12 */
		//m_pPrivateStats = CreateFlipButton( "HWOPTION_GAMEPLAY_PRIVATE_STATS_BUTTON", "HWOPTION_GAMEPLAY_PRIVATE_STATS_BUTTON_F", HWOPTION_GAMEPLAY_PRIVATE_STATS_BUTTON );


		/////////////////////////////////////////////////////////////////////////////
		// LG-7 CWRanking
		//m_pCWRankingButton = CreateFlipButton("HWOPTION_GAMEPLAY_CW_RANKING_BUTTON", "HWOPTION_GAMEPLAY_CW_RANKING_BUTTON_F", HWOPTION_GAMEPLAY_CW_RANKING_BUTTON);
		/////////////////////////////////////////////////////////////////////////////

		{
			CBasicButton* pButton = new CBasicButton;
			pButton->CreateSub ( this, "HWOPTION_GAMEPLAY_DEFAULTPOS_BUTTON", UI_FLAG_DEFAULT, HWOPTION_GAMEPLAY_DEFAULTPOS_BUTTON );
			pButton->CreateFlip ( "HWOPTION_GAMEPLAY_DEFAULTPOS_BUTTON_F", CBasicButton::CLICK_FLIP );				
			RegisterControl ( pButton );
		}
	}
}

CBasicButton* CBasicGamePlayOption::CreateFlipButton ( char* szButton, char* szButtonFlip, UIGUID ControlID )
{
	CBasicButton* pButton = new CBasicButton;
	pButton->CreateSub ( this, szButton, UI_FLAG_DEFAULT, ControlID );
	pButton->CreateFlip ( szButtonFlip, CBasicButton::RADIO_FLIP );
	pButton->SetControlNameEx ( szButton );
	RegisterControl ( pButton );
	return pButton;
}

CBasicTextBox* CBasicGamePlayOption::CreateStaticControl ( char* szControlKeyword, CD3DFontPar* pFont, D3DCOLOR dwColor, int nAlign )
{
	CBasicTextBox* pStaticText = new CBasicTextBox;
	pStaticText->CreateSub ( this, szControlKeyword );
	pStaticText->SetFont ( pFont );
	pStaticText->SetTextAlign ( nAlign );	
	RegisterControl ( pStaticText );
	return pStaticText;
}

void CBasicGamePlayOption::LoadConft ()
{
	m_bConft = DXPARAMSET::GetInstance().m_bDIS_CONFT;
	m_pConftButton->SetFlip ( m_bConft );
}

void CBasicGamePlayOption::LoadTrade ()
{
	m_bTrade = DXPARAMSET::GetInstance().m_bDIS_TRADE;
	m_pTradeButton->SetFlip ( m_bTrade );
}

void CBasicGamePlayOption::LoadRide ()
{
	m_bRide = DXPARAMSET::GetInstance().m_bDIS_RIDE;
	//m_pRideButton->SetFlip ( m_bRide );
}

void CBasicGamePlayOption::LoadParty ()
{
	m_bParty = DXPARAMSET::GetInstance().m_bDIS_PARTY;
	m_pPartyButton->SetFlip ( m_bParty );
}

void CBasicGamePlayOption::LoadSimpleHP ()
{
	m_bSimpleHP = DXPARAMSET::GetInstance().m_bSHOW_SIMPLEHP;
	m_pSimpleHPButton->SetFlip ( m_bSimpleHP );
}

void CBasicGamePlayOption::LoadFriend ()
{
	m_bFriend = RANPARAM::bDIS_FRIEND;
	m_pFriendButton->SetFlip ( m_bFriend );
}

void CBasicGamePlayOption::LoadMovableOnChat ()
{
	m_bMovableOnChat = RANPARAM::bMOVABLE_ON_CHAT;
	m_pMovableOnChatButton->SetFlip ( m_bMovableOnChat );
}

void CBasicGamePlayOption::LoadShowTip ()
{
	m_bShowTip = RANPARAM::bSHOW_TIP;
	m_pShowTipButton->SetFlip ( m_bShowTip );
}

void CBasicGamePlayOption::LoadForcedAttack ()
{
	m_bForcedAttack = RANPARAM::bFORCED_ATTACK;
	m_pForcedAttackButton->SetFlip ( m_bForcedAttack );
}

void CBasicGamePlayOption::LoadNameDisplay ()
{
	m_bNameDisplay = RANPARAM::bNAME_DISPLAY;
	m_pNameDisplayButton->SetFlip ( m_bNameDisplay );
}

void CBasicGamePlayOption::LoadRevival()
{
	m_bNon_Rebirth = RANPARAM::bNON_Rebirth;
	m_pRevivalButton->SetFlip ( m_bNon_Rebirth );
}

/*charinfoview , Juver, 2017/11/12 */
void CBasicGamePlayOption::LoadPrivateStats()
{
	m_bPrivateStats = RANPARAM::bPrivateStats;
	//m_pPrivateStats->SetFlip ( m_bPrivateStats );
}

/*character simple, Juver, 2017/10/01 */
void CBasicGamePlayOption::LoadCharacterSimple()
{
	//m_bCharacterSimple = RANPARAM::bCharacterSimple;
	//m_pCharacterSimpleButton->SetFlip ( m_bCharacterSimple );
}

/*skill effect setting, Juver, 2017/10/01 */
void CBasicGamePlayOption::LoadHideSkillEffect()
{
	//m_bHideSkillEffect = RANPARAM::bHideSkillEffect;
	//m_pHideSkillEffectButton->SetFlip ( m_bHideSkillEffect );
}

/////////////////////////////////////////////////////////////////////////////
// LG-7 CWRanking
void CBasicGamePlayOption::LoadCWRanking()
{
	m_bCWRanking = RANPARAM::bCWRanking;
	//m_pCWRankingButton->SetFlip(m_bCWRanking);
}
/////////////////////////////////////////////////////////////////////////////
	/*Hide damage For juver Xcode 2025/04/24 */
void CBasicGamePlayOption::LoadHideDamageDisplay()
{
	m_bHideDamageDisplay = RANPARAM::bHideDamageDisplay;
	m_pHideDamageDisplayButton->SetFlip ( m_bHideDamageDisplay );
}

/* 8-7-23 MMR System - ufdev */
void CBasicGamePlayOption::LoadPrivateMMR()
{
	m_bPrivateMMR = RANPARAM::bShowMMRBadge;
	m_pPrivateMMR->SetFlip ( m_bPrivateMMR );
}

void CBasicGamePlayOption::LoadCurrentOption()
{
	LoadConft();
	LoadTrade();
	LoadRide();
	LoadParty();
	LoadSimpleHP();
	LoadFriend();
	LoadMovableOnChat();
	LoadShowTip();
	LoadForcedAttack();
	LoadNameDisplay();
	LoadRevival();
	LoadCharacterSimple();	/*character simple, Juver, 2017/10/01 */
	LoadHideSkillEffect();	/*skill effect setting, Juver, 2017/10/01 */
	LoadPrivateStats();		/*charinfoview , Juver, 2017/11/12 */
	/*Hide damage For juver Xcode 2025/04/24 */	
	LoadHideDamageDisplay();	
	/////////////////////////////////////////////////////////////////////////////
	// LG-7 CWRanking
	LoadCWRanking();
	/////////////////////////////////////////////////////////////////////////////

	/* 8-7-23 MMR System - ufdev */
	LoadPrivateMMR();
}

void CBasicGamePlayOption::SetVisibleSingle( BOOL bVisible )
{
	CUIGroup::SetVisibleSingle ( bVisible );

	if( bVisible )
	{
		LoadCurrentOption();
	}
}