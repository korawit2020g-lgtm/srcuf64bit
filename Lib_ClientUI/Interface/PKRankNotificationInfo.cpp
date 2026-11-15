#include "StdAfx.h"
#include "PKRankNotificationInfo.h"
#include "d3dfont.h"
#include "../Lib_Engine/GUInterface/UIGroup.h"
#include "../Lib_Engine/DxCommon/DxClubMan.h"
#include "UITextControl.h"
#include "GameTextControl.h"
#include "BasicLineBoxEx.h"
#include "BasicTextBoxEx.h"
#include "GLGaeaClient.h"
#include "BasicAnimationBox.h"
#include "SkillImage.h"

#include "InnerInterface.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

CPKRankNotificationInfo::CPKRankNotificationInfo()
: m_pKillingSkillIcon(NULL), m_sDisplayedSkill(false), m_bSkillIconValid(false), m_pNameKiller( NULL )
, m_pNameKilled( NULL )
, m_pLineBox( NULL )
, m_pKillIcon( NULL )
, m_pResuIcon ( NULL )
, m_pKilledGuildIcon ( NULL)
, m_pKillerGuildIcon ( NULL)
, m_pd3dDevice(NULL)
{
	for( int i = 0; i < RANK_INFO_ICON_CLASS; ++i )
	{
		m_pClassIconKilled[i] = NULL;
		m_pClassIconKiller[i] = NULL;
	}

	for( int i = 0; i < RANK_INFO_ICON_SCHOOL; ++i )
	{
		m_pSchoolIconKiller[i] = NULL;
		m_pSchoolIconKilled[i] = NULL;
	}
}

CPKRankNotificationInfo::~CPKRankNotificationInfo()
{
}

void CPKRankNotificationInfo::CreateSubControl()
{
	CD3DFontPar* pFont = DxFontMan::GetInstance().LoadDxFont( _DEFAULT_FONT, 8, _DEFAULT_FONT_SHADOW_FLAG );

	m_pLineBox = new CBasicLineBox;
	m_pLineBox->CreateSub ( this, "BASIC_LINE_BOX_QUEST_LIST", UI_FLAG_XSIZE | UI_FLAG_YSIZE );
	m_pLineBox->CreateBaseBoxQuestList ( "PK_RANK_NOTIFICATION_LINEBOX" );

	RegisterControl ( m_pLineBox );

	m_pLineBoxStyleOne = new CBasicAnimationBox;
	m_pLineBoxStyleOne->CreateSubEx(this,"PK_RANK_NOTIFICATION_LINEBOX");
	m_pLineBoxStyleOne->CreateAni("PK_RANK_NOTIFICATION_STYLE1_ANIM1", CBasicAnimationBox::NORMAL_ANI);
	m_pLineBoxStyleOne->AddAni("PK_RANK_NOTIFICATION_STYLE1_ANIM2");
	m_pLineBoxStyleOne->AddAni("PK_RANK_NOTIFICATION_STYLE1_ANIM3");
	m_pLineBoxStyleOne->AddAni("PK_RANK_NOTIFICATION_STYLE1_ANIM4");
	m_pLineBoxStyleOne->SetAniTime(0.1f);
	m_pLineBoxStyleOne->SetEndTime(7.0f);
	m_pLineBoxStyleOne->SetLoop(TRUE);
	m_pLineBoxStyleOne->SetVisibleSingle(FALSE);
	RegisterControl( m_pLineBoxStyleOne );

	m_pLineBoxStyleTwo = new CBasicAnimationBox;
	m_pLineBoxStyleTwo->CreateSubEx(this,"PK_RANK_NOTIFICATION_LINEBOX");
	m_pLineBoxStyleTwo->CreateAni("PK_RANK_NOTIFICATION_STYLE2_ANIM1", CBasicAnimationBox::NORMAL_ANI);
	m_pLineBoxStyleTwo->AddAni("PK_RANK_NOTIFICATION_STYLE2_ANIM2");
	m_pLineBoxStyleTwo->AddAni("PK_RANK_NOTIFICATION_STYLE2_ANIM3");
	m_pLineBoxStyleTwo->AddAni("PK_RANK_NOTIFICATION_STYLE2_ANIM4");
	m_pLineBoxStyleTwo->SetAniTime(0.1f);
	m_pLineBoxStyleTwo->SetEndTime(7.0f);
	m_pLineBoxStyleTwo->SetLoop(TRUE);
	m_pLineBoxStyleTwo->SetVisibleSingle(FALSE);
	RegisterControl( m_pLineBoxStyleTwo );

	m_pLineBoxStyleThree = new CBasicAnimationBox;
	m_pLineBoxStyleThree->CreateSubEx(this,"PK_RANK_NOTIFICATION_LINEBOX");
	m_pLineBoxStyleThree->CreateAni("PK_RANK_NOTIFICATION_STYLE3_ANIM1", CBasicAnimationBox::NORMAL_ANI);
	m_pLineBoxStyleThree->AddAni("PK_RANK_NOTIFICATION_STYLE3_ANIM2");
	m_pLineBoxStyleThree->AddAni("PK_RANK_NOTIFICATION_STYLE3_ANIM3");
	m_pLineBoxStyleThree->AddAni("PK_RANK_NOTIFICATION_STYLE3_ANIM4");
	m_pLineBoxStyleThree->SetAniTime(0.1f);
	m_pLineBoxStyleThree->SetEndTime(7.0f);
	m_pLineBoxStyleThree->SetLoop(TRUE);
	m_pLineBoxStyleThree->SetVisibleSingle(FALSE);
	RegisterControl( m_pLineBoxStyleThree );

	m_pLineBoxStyleFour = new CBasicAnimationBox;
	m_pLineBoxStyleFour->CreateSubEx(this,"PK_RANK_NOTIFICATION_LINEBOX");
	m_pLineBoxStyleFour->CreateAni("PK_RANK_NOTIFICATION_STYLE4_ANIM1", CBasicAnimationBox::NORMAL_ANI);
	m_pLineBoxStyleFour->AddAni("PK_RANK_NOTIFICATION_STYLE4_ANIM2");
	m_pLineBoxStyleFour->AddAni("PK_RANK_NOTIFICATION_STYLE4_ANIM3");
	m_pLineBoxStyleFour->AddAni("PK_RANK_NOTIFICATION_STYLE4_ANIM4");
	m_pLineBoxStyleFour->SetAniTime(0.1f);
	m_pLineBoxStyleFour->SetEndTime(7.0f);
	m_pLineBoxStyleFour->SetLoop(TRUE);
	m_pLineBoxStyleFour->SetVisibleSingle(FALSE);
	RegisterControl( m_pLineBoxStyleFour );

	m_pLineBoxStyleFive = new CBasicAnimationBox;
	m_pLineBoxStyleFive->CreateSubEx(this,"PK_RANK_NOTIFICATION_LINEBOX");
	m_pLineBoxStyleFive->CreateAni("PK_RANK_NOTIFICATION_STYLE5_ANIM1", CBasicAnimationBox::NORMAL_ANI);
	m_pLineBoxStyleFive->AddAni("PK_RANK_NOTIFICATION_STYLE5_ANIM2");
	m_pLineBoxStyleFive->AddAni("PK_RANK_NOTIFICATION_STYLE5_ANIM3");
	m_pLineBoxStyleFive->AddAni("PK_RANK_NOTIFICATION_STYLE5_ANIM4");
	m_pLineBoxStyleFive->SetAniTime(0.1f);
	m_pLineBoxStyleFive->SetEndTime(7.0f);
	m_pLineBoxStyleFive->SetLoop(TRUE);
	m_pLineBoxStyleFive->SetVisibleSingle(FALSE);
	RegisterControl( m_pLineBoxStyleFive );

	m_pLineBoxStyleSix = new CBasicAnimationBox;
	m_pLineBoxStyleSix->CreateSubEx(this,"PK_RANK_NOTIFICATION_LINEBOX");
	m_pLineBoxStyleSix->CreateAni("PK_RANK_NOTIFICATION_STYLE6_ANIM1", CBasicAnimationBox::NORMAL_ANI);
	m_pLineBoxStyleSix->AddAni("PK_RANK_NOTIFICATION_STYLE6_ANIM2");
	m_pLineBoxStyleSix->AddAni("PK_RANK_NOTIFICATION_STYLE6_ANIM3");
	m_pLineBoxStyleSix->AddAni("PK_RANK_NOTIFICATION_STYLE6_ANIM4");
	m_pLineBoxStyleSix->SetAniTime(0.1f);
	m_pLineBoxStyleSix->SetEndTime(7.0f);
	m_pLineBoxStyleSix->SetLoop(TRUE);
	m_pLineBoxStyleSix->SetVisibleSingle(FALSE);
	RegisterControl( m_pLineBoxStyleSix );

	std::string strSchoolKiller[RANK_INFO_ICON_SCHOOL] = 
	{
		"RANK_INFO_CHARACTER_SCHOOL_1_SM",
		"RANK_INFO_CHARACTER_SCHOOL_1_HA",
		"RANK_INFO_CHARACTER_SCHOOL_1_BH",
	};

	std::string strSchoolKilled[RANK_INFO_ICON_SCHOOL] = 
	{
		"RANK_INFO_CHARACTER_SCHOOL_2_SM",
		"RANK_INFO_CHARACTER_SCHOOL_2_HA",
		"RANK_INFO_CHARACTER_SCHOOL_2_BH",
	};

	std::string strClassKiller[RANK_INFO_ICON_CLASS] = 
	{
		"RANK_INFO_CHARACTER_CLASS_1_BRAWLER_MALE",
		"RANK_INFO_CHARACTER_CLASS_1_SWORDMAN_MALE",
		"RANK_INFO_CHARACTER_CLASS_1_ARCHER_FEMALE",
		"RANK_INFO_CHARACTER_CLASS_1_SHAMAN_FEMALE",
		"RANK_INFO_CHARACTER_CLASS_1_EXTREME_MALE",
		"RANK_INFO_CHARACTER_CLASS_1_EXTREME_FEMALE",
		"RANK_INFO_CHARACTER_CLASS_1_BRAWLER_FEMALE",
		"RANK_INFO_CHARACTER_CLASS_1_SWORDMAN_FEMALE",
		"RANK_INFO_CHARACTER_CLASS_1_ARCHER_MALE",
		"RANK_INFO_CHARACTER_CLASS_1_SHAMAN_MALE",
		"RANK_INFO_CHARACTER_CLASS_1_GUNNER_MALE",
		"RANK_INFO_CHARACTER_CLASS_1_GUNNER_FEMALE",
	};

	std::string strClassKilled[RANK_INFO_ICON_CLASS] = 
	{
		"RANK_INFO_CHARACTER_CLASS_2_BRAWLER_MALE",
		"RANK_INFO_CHARACTER_CLASS_2_SWORDMAN_MALE",
		"RANK_INFO_CHARACTER_CLASS_2_ARCHER_FEMALE",
		"RANK_INFO_CHARACTER_CLASS_2_SHAMAN_FEMALE",
		"RANK_INFO_CHARACTER_CLASS_2_EXTREME_MALE",
		"RANK_INFO_CHARACTER_CLASS_2_EXTREME_FEMALE",
		"RANK_INFO_CHARACTER_CLASS_2_BRAWLER_FEMALE",
		"RANK_INFO_CHARACTER_CLASS_2_SWORDMAN_FEMALE",
		"RANK_INFO_CHARACTER_CLASS_2_ARCHER_MALE",
		"RANK_INFO_CHARACTER_CLASS_2_SHAMAN_MALE",
		"RANK_INFO_CHARACTER_CLASS_2_GUNNER_MALE",
		"RANK_INFO_CHARACTER_CLASS_2_GUNNER_FEMALE",
	};

	for( int i = 0; i < RANK_INFO_ICON_SCHOOL; ++i )
	{
		m_pSchoolIconKiller[i] = new CUIControl;
		m_pSchoolIconKiller[i]->CreateSub ( this, strSchoolKiller[i].c_str() );	
		m_pSchoolIconKiller[i]->SetVisibleSingle ( FALSE );
		RegisterControl ( m_pSchoolIconKiller[i] );

		m_pSchoolIconKilled[i] = new CUIControl;
		m_pSchoolIconKilled[i]->CreateSub ( this, strSchoolKilled[i].c_str() );	
		m_pSchoolIconKilled[i]->SetVisibleSingle ( FALSE );
		RegisterControl ( m_pSchoolIconKilled[i] );
	}

	for( int i = 0; i < RANK_INFO_ICON_CLASS; ++i )
	{
		m_pClassIconKiller[i] = new CUIControl;
		m_pClassIconKiller[i]->CreateSub ( this, strClassKiller[i].c_str() );	
		m_pClassIconKiller[i]->SetVisibleSingle ( FALSE );
		RegisterControl ( m_pClassIconKiller[i] );

		m_pClassIconKilled[i] = new CUIControl;
		m_pClassIconKilled[i]->CreateSub ( this, strClassKilled[i].c_str() );	
		m_pClassIconKilled[i]->SetVisibleSingle ( FALSE );
		RegisterControl ( m_pClassIconKilled[i] );
	}

	m_pNameKiller = new CBasicTextBoxEx;
	m_pNameKiller->CreateSub ( this, "RANK_INFO_CHARACTER_NAME_1" );
	m_pNameKiller->SetFont ( pFont );		
	m_pNameKiller->SetTextAlign( TEXT_ALIGN_CENTER_X | TEXT_ALIGN_CENTER_Y );
	RegisterControl ( m_pNameKiller );

	m_pNameKilled = new CBasicTextBoxEx;
	m_pNameKilled->CreateSub ( this, "RANK_INFO_CHARACTER_NAME_2" );
	m_pNameKilled->SetFont ( pFont );		
	m_pNameKilled->SetTextAlign( TEXT_ALIGN_CENTER_X | TEXT_ALIGN_CENTER_Y );
	RegisterControl ( m_pNameKilled );

	m_pKillIcon = new CUIControl;
	m_pKillIcon->CreateSub ( this, "RANK_INFO_CHARACTER_KILL" );
	RegisterControl ( m_pKillIcon );
	m_pKillingSkillIcon = new CSkillImage;
	m_pKillingSkillIcon->CreateSub(this, "RANK_INFO_CHARACTER_KILL");
	m_pKillingSkillIcon->SetUseTwinkle(false);
	m_pKillingSkillIcon->SetUseRender(TRUE);
	m_pKillingSkillIcon->SetTextureName(NULL);
	RegisterControl(m_pKillingSkillIcon);
	m_pKillingSkillIcon->SetVisibleSingle(FALSE);

	m_pKillerGuildIcon = new CUIControl;
	m_pKillerGuildIcon->CreateSub ( this, "RANK_INFO_CHARACTER_KILLER_GUILD_MARK", UI_FLAG_DEFAULT );
	RegisterControl ( m_pKillerGuildIcon );
	m_pKillerGuildIcon->SetUseRender(TRUE);

	m_pKilledGuildIcon = new CUIControl;
	m_pKilledGuildIcon->CreateSub ( this, "RANK_INFO_CHARACTER_KILLED_GUILD_MARK", UI_FLAG_DEFAULT );
	RegisterControl ( m_pKilledGuildIcon );
	m_pKilledGuildIcon->SetUseRender(TRUE);

	/* 7-3-23, PK Resurrection Feed - SVDev */
	m_pResuIcon = new CUIControl;
	m_pResuIcon->CreateSub ( this, "RANK_INFO_CHARACTER_RESU" );
	RegisterControl ( m_pResuIcon );
}

HRESULT CPKRankNotificationInfo::Render(LPDIRECT3DDEVICEQ pd3dDevice)
{
	if (!CInnerInterface::GetInstance().IsVisibleGroup(PK_NOTIFICATION))
	{
		m_pKillerGuildIcon->SetVisibleSingle(FALSE);
		m_pKilledGuildIcon->SetVisibleSingle(FALSE);
		return CUIGroup::Render(pd3dDevice);
	}

	HRESULT hr = S_OK;

	m_pKillerGuildIcon->SetVisibleSingle(FALSE);
	m_pKilledGuildIcon->SetVisibleSingle(FALSE);

	{
		hr = CUIGroup::Render(pd3dDevice);
		if (FAILED(hr)) return hr;
	}

	BOOL bGuildKiller = m_sPKHistory.wGuNumKiller ? TRUE : FALSE;
	if (bGuildKiller && m_sPKHistory.wGuNumKiller > 0)
	{
		m_pKillerGuildIcon->SetVisibleSingle(TRUE);
		const int nSERVER					= GLGaeaClient::GetInstance().GetCharacter()->m_dwServerID;
		const DxClubMan::DXDATA& sMarkData	= DxClubMan::GetInstance().GetClubData(pd3dDevice, nSERVER, m_sPKHistory.wGuNumKiller, m_sPKHistory.wGuMarkVerKiller );

		m_pKillerGuildIcon->SetTexturePos(0, sMarkData.vTex_1_LU);
		m_pKillerGuildIcon->SetTexturePos(1, sMarkData.vTex_2_RU);
		m_pKillerGuildIcon->SetTexturePos(3, sMarkData.vTex_3_LD);
		m_pKillerGuildIcon->SetTexturePos(2, sMarkData.vTex_4_RD);

		const UIRECT& rcGlobalPos = m_pKillerGuildIcon->GetGlobalPos();
		m_pKillerGuildIcon->SetGlobalPos(UIRECT(
			ceil(rcGlobalPos.left),
			ceil(rcGlobalPos.top),
			ceil(rcGlobalPos.sizeX),
			ceil(rcGlobalPos.sizeY)));

		m_pKillerGuildIcon->SetTexture(sMarkData.pddsTexture);
		m_pKillerGuildIcon->Render(pd3dDevice);

	}

	BOOL bGuildKilled = m_sPKHistory.wGuNumKilled ? TRUE : FALSE;
	if (bGuildKilled && m_sPKHistory.wGuNumKilled > 0)
	{
		m_pKilledGuildIcon->SetVisibleSingle(TRUE);
		const int nSERVER					= GLGaeaClient::GetInstance().GetCharacter()->m_dwServerID;
		const DxClubMan::DXDATA& sMarkData	= DxClubMan::GetInstance().GetClubData(pd3dDevice, nSERVER, m_sPKHistory.wGuNumKilled, m_sPKHistory.wGuMarkVerKilled );

		m_pKilledGuildIcon->SetTexturePos(0, sMarkData.vTex_1_LU);
		m_pKilledGuildIcon->SetTexturePos(1, sMarkData.vTex_2_RU);
		m_pKilledGuildIcon->SetTexturePos(3, sMarkData.vTex_3_LD);
		m_pKilledGuildIcon->SetTexturePos(2, sMarkData.vTex_4_RD);

		const UIRECT& rcGlobalPos = m_pKilledGuildIcon->GetGlobalPos();
		m_pKilledGuildIcon->SetGlobalPos(UIRECT(
			ceil(rcGlobalPos.left),
			ceil(rcGlobalPos.top),
			ceil(rcGlobalPos.sizeX),
			ceil(rcGlobalPos.sizeY)));

		m_pKilledGuildIcon->SetTexture(sMarkData.pddsTexture);
		m_pKilledGuildIcon->Render(pd3dDevice);

	}

	return hr;
}

void CPKRankNotificationInfo::TranslateUIMessage( UIGUID cID, DWORD dwMsg )
{
	CUIGroup::TranslateUIMessage( cID, dwMsg );
}

void CPKRankNotificationInfo::Update ( int x, int y, BYTE LB, BYTE MB, BYTE RB, int nScroll, float fElapsedTime, BOOL bFirstControl )
{
	if ( !IsVisible () ) return ;

	CUIGroup::Update ( x, y, LB, MB, RB, nScroll, fElapsedTime, bFirstControl );
}

void CPKRankNotificationInfo::SetVisibleSingle ( BOOL bVisible )
{
	CUIGroup::SetVisibleSingle ( bVisible );

	if ( bVisible )
	{
		for( int i = 0; i < RANK_INFO_ICON_SCHOOL; ++i )
		{
			m_pSchoolIconKiller[i]->SetVisibleSingle ( FALSE );
			m_pSchoolIconKilled[i]->SetVisibleSingle ( FALSE );
		}

		for( int i = 0; i < RANK_INFO_ICON_CLASS; ++i )
		{
			m_pClassIconKiller[i]->SetVisibleSingle ( FALSE );	
			m_pClassIconKilled[i]->SetVisibleSingle ( FALSE );
		}

		m_pNameKiller->ClearText();
		m_pNameKilled->ClearText();


		m_pKilledGuildIcon->SetVisibleSingle(FALSE);
		m_pKillerGuildIcon->SetVisibleSingle(FALSE);

		m_pLineBox->SetVisibleSingle ( FALSE );
		m_pLineBoxStyleOne->SetVisibleSingle(FALSE);
		m_pLineBoxStyleTwo->SetVisibleSingle(FALSE);
		m_pLineBoxStyleThree->SetVisibleSingle(FALSE);
		m_pLineBoxStyleFour->SetVisibleSingle(FALSE);
		m_pLineBoxStyleFive->SetVisibleSingle(FALSE);
		m_pLineBoxStyleSix->SetVisibleSingle(FALSE);
	}
}

void CPKRankNotificationInfo::SetData( SPK_HISTORY sHistory )
{
	if ( sHistory.cClassKiller >= RANK_INFO_ICON_CLASS )	return;
	if ( sHistory.cClassKilled >= RANK_INFO_ICON_CLASS )	return;

	if ( sHistory.cSchoolKiller >= RANK_INFO_ICON_SCHOOL )	return;
	if ( sHistory.cSchoolKilled >= RANK_INFO_ICON_SCHOOL )	return;

	m_sPKHistory = sHistory;
	const SNATIVEID sIconSkill = sHistory.bResu ? NATIVEID_NULL() : sHistory.sKillingSkill;
	if ( sIconSkill != m_sDisplayedSkill )
	{
		// Release the preceding atlas before changing its texture name.
		m_pKillingSkillIcon->ResetSkill();
		m_sDisplayedSkill = sIconSkill;
		PGLSKILL pSkill = sIconSkill == NATIVEID_NULL() ? NULL : GLSkillMan::GetInstance().GetData(sIconSkill);
		m_bSkillIconValid = pSkill && !pSkill->m_sEXT_DATA.strICONFILE.empty();
		if ( m_bSkillIconValid ) m_pKillingSkillIcon->SetSkill(sIconSkill);
	}
	m_pKillingSkillIcon->SetVisibleSingle(m_bSkillIconValid);

	m_pSchoolIconKiller[sHistory.cSchoolKiller]->SetVisibleSingle ( TRUE );
	m_pSchoolIconKilled[sHistory.cSchoolKilled]->SetVisibleSingle ( TRUE );

	m_pClassIconKiller[sHistory.cClassKiller]->SetVisibleSingle ( TRUE );	
	m_pClassIconKilled[sHistory.cClassKilled]->SetVisibleSingle ( TRUE );

	m_pNameKiller->SetText( sHistory.szCharKiller );
	m_pNameKilled->SetText( sHistory.szCharKilled );

	/* 7-3-23, PK Resurrection Feed - SVDev */
	if ( sHistory.bResu )
	{
		m_pKillIcon->SetVisibleSingle(FALSE);
		m_pResuIcon->SetVisibleSingle(TRUE);
	}
	else
	{
		m_pKillIcon->SetVisibleSingle(!m_bSkillIconValid);
		m_pResuIcon->SetVisibleSingle(FALSE);
	}

	DWORD dwCharID = GLGaeaClient::GetInstance().GetCharacter()->m_dwCharID;
	DWORD dwFeedStyle = GLGaeaClient::GetInstance().GetCharacter()->m_wFeedStyle;

	if ( sHistory.bResu )
	{
		if ( sHistory.wFeedStyle != 0)
		{
			m_pLineBox->SetVisibleSingle ( FALSE );
			if ( sHistory.wFeedStyle == 1)	
			{
				m_pLineBoxStyleOne->SetVisibleSingle(TRUE);
				m_pLineBoxStyleTwo->SetVisibleSingle(FALSE);
				m_pLineBoxStyleThree->SetVisibleSingle(FALSE);
				m_pLineBoxStyleFour->SetVisibleSingle(FALSE);
				m_pLineBoxStyleFive->SetVisibleSingle(FALSE);
				m_pLineBoxStyleSix->SetVisibleSingle(FALSE);
			}
			else if ( sHistory.wFeedStyle == 2)	
			{
				m_pLineBoxStyleOne->SetVisibleSingle(FALSE);
				m_pLineBoxStyleTwo->SetVisibleSingle(TRUE);
				m_pLineBoxStyleThree->SetVisibleSingle(FALSE);
				m_pLineBoxStyleFour->SetVisibleSingle(FALSE);
				m_pLineBoxStyleFive->SetVisibleSingle(FALSE);
				m_pLineBoxStyleSix->SetVisibleSingle(FALSE);
			}
			else if ( sHistory.wFeedStyle == 3)	
			{
				m_pLineBoxStyleOne->SetVisibleSingle(FALSE);
				m_pLineBoxStyleTwo->SetVisibleSingle(FALSE);
				m_pLineBoxStyleThree->SetVisibleSingle(TRUE);
				m_pLineBoxStyleFour->SetVisibleSingle(FALSE);
				m_pLineBoxStyleFive->SetVisibleSingle(FALSE);
				m_pLineBoxStyleSix->SetVisibleSingle(FALSE);
			}
			else if ( sHistory.wFeedStyle == 4)	
			{
				m_pLineBoxStyleOne->SetVisibleSingle(FALSE);
				m_pLineBoxStyleTwo->SetVisibleSingle(FALSE);
				m_pLineBoxStyleThree->SetVisibleSingle(FALSE);
				m_pLineBoxStyleFour->SetVisibleSingle(TRUE);
				m_pLineBoxStyleFive->SetVisibleSingle(FALSE);
				m_pLineBoxStyleSix->SetVisibleSingle(FALSE);
			}
			else if ( sHistory.wFeedStyle == 5)	
			{
				m_pLineBoxStyleOne->SetVisibleSingle(FALSE);
				m_pLineBoxStyleTwo->SetVisibleSingle(FALSE);
				m_pLineBoxStyleThree->SetVisibleSingle(FALSE);
				m_pLineBoxStyleFour->SetVisibleSingle(FALSE);
				m_pLineBoxStyleFive->SetVisibleSingle(TRUE);
				m_pLineBoxStyleSix->SetVisibleSingle(FALSE);
			}
			else if ( sHistory.wFeedStyle == 6)	
			{
				m_pLineBoxStyleOne->SetVisibleSingle(FALSE);
				m_pLineBoxStyleTwo->SetVisibleSingle(FALSE);
				m_pLineBoxStyleThree->SetVisibleSingle(FALSE);
				m_pLineBoxStyleFour->SetVisibleSingle(FALSE);
				m_pLineBoxStyleFive->SetVisibleSingle(FALSE);
				m_pLineBoxStyleSix->SetVisibleSingle(TRUE);
			}
		}
		else
		{
			if ( dwCharID == sHistory.dwKilled )
			{
				m_pLineBox->SetVisibleSingle ( TRUE );
				m_pLineBox->SetUseRender ( TRUE );
				m_pLineBox->SetDiffuse( NS_UITEXTCOLOR::LIGHTYELLOW );
				m_pLineBoxStyleOne->SetVisibleSingle(FALSE);
				m_pLineBoxStyleTwo->SetVisibleSingle(FALSE);
				m_pLineBoxStyleThree->SetVisibleSingle(FALSE);
				m_pLineBoxStyleFour->SetVisibleSingle(FALSE);
				m_pLineBoxStyleFive->SetVisibleSingle(FALSE);
				m_pLineBoxStyleSix->SetVisibleSingle(FALSE);
			}
			else if ( dwCharID == sHistory.dwKiller )
			{
				m_pLineBox->SetVisibleSingle ( TRUE );
				m_pLineBox->SetUseRender ( TRUE );
				m_pLineBox->SetDiffuse( NS_UITEXTCOLOR::LIGHTYELLOW );
				m_pLineBoxStyleOne->SetVisibleSingle(FALSE);
				m_pLineBoxStyleTwo->SetVisibleSingle(FALSE);
				m_pLineBoxStyleThree->SetVisibleSingle(FALSE);
				m_pLineBoxStyleFour->SetVisibleSingle(FALSE);
				m_pLineBoxStyleFive->SetVisibleSingle(FALSE);
				m_pLineBoxStyleSix->SetVisibleSingle(FALSE);
			}
			else
			{
				m_pLineBox->SetVisibleSingle ( TRUE );
				m_pLineBox->SetUseRender ( FALSE );
				m_pLineBoxStyleOne->SetVisibleSingle(FALSE);
				m_pLineBoxStyleTwo->SetVisibleSingle(FALSE);
				m_pLineBoxStyleThree->SetVisibleSingle(FALSE);
				m_pLineBoxStyleFour->SetVisibleSingle(FALSE);
				m_pLineBoxStyleFive->SetVisibleSingle(FALSE);
				m_pLineBoxStyleSix->SetVisibleSingle(FALSE);
			}
		}
	}
	else
	{
		if ( sHistory.wFeedStyle != 0)
		{
			m_pLineBox->SetVisibleSingle ( FALSE );

			if ( sHistory.wFeedStyle == 1)	
			{
				m_pLineBoxStyleOne->SetVisibleSingle(TRUE);
				m_pLineBoxStyleTwo->SetVisibleSingle(FALSE);
				m_pLineBoxStyleThree->SetVisibleSingle(FALSE);
				m_pLineBoxStyleFour->SetVisibleSingle(FALSE);
				m_pLineBoxStyleFive->SetVisibleSingle(FALSE);
				m_pLineBoxStyleSix->SetVisibleSingle(FALSE);
			}
			else if ( sHistory.wFeedStyle == 2)	
			{
				m_pLineBoxStyleOne->SetVisibleSingle(FALSE);
				m_pLineBoxStyleTwo->SetVisibleSingle(TRUE);
				m_pLineBoxStyleThree->SetVisibleSingle(FALSE);
				m_pLineBoxStyleFour->SetVisibleSingle(FALSE);
				m_pLineBoxStyleFive->SetVisibleSingle(FALSE);
				m_pLineBoxStyleSix->SetVisibleSingle(FALSE);
			}
			else if ( sHistory.wFeedStyle == 3)	
			{
				m_pLineBoxStyleOne->SetVisibleSingle(FALSE);
				m_pLineBoxStyleTwo->SetVisibleSingle(FALSE);
				m_pLineBoxStyleThree->SetVisibleSingle(TRUE);
				m_pLineBoxStyleFour->SetVisibleSingle(FALSE);
				m_pLineBoxStyleFive->SetVisibleSingle(FALSE);
				m_pLineBoxStyleSix->SetVisibleSingle(FALSE);
			}
			else if ( sHistory.wFeedStyle == 4)	
			{
				m_pLineBoxStyleOne->SetVisibleSingle(FALSE);
				m_pLineBoxStyleTwo->SetVisibleSingle(FALSE);
				m_pLineBoxStyleThree->SetVisibleSingle(FALSE);
				m_pLineBoxStyleFour->SetVisibleSingle(TRUE);
				m_pLineBoxStyleFive->SetVisibleSingle(FALSE);
				m_pLineBoxStyleSix->SetVisibleSingle(FALSE);
			}
			else if ( sHistory.wFeedStyle == 5)	
			{
				m_pLineBoxStyleOne->SetVisibleSingle(FALSE);
				m_pLineBoxStyleTwo->SetVisibleSingle(FALSE);
				m_pLineBoxStyleThree->SetVisibleSingle(FALSE);
				m_pLineBoxStyleFour->SetVisibleSingle(FALSE);
				m_pLineBoxStyleFive->SetVisibleSingle(TRUE);
				m_pLineBoxStyleSix->SetVisibleSingle(FALSE);
			}
			else if ( sHistory.wFeedStyle == 6)	
			{
				m_pLineBoxStyleOne->SetVisibleSingle(FALSE);
				m_pLineBoxStyleTwo->SetVisibleSingle(FALSE);
				m_pLineBoxStyleThree->SetVisibleSingle(FALSE);
				m_pLineBoxStyleFour->SetVisibleSingle(FALSE);
				m_pLineBoxStyleFive->SetVisibleSingle(FALSE);
				m_pLineBoxStyleSix->SetVisibleSingle(TRUE);
			}
		}
		else
		{
			if ( dwCharID == sHistory.dwKilled )
			{
				m_pLineBox->SetVisibleSingle ( TRUE );
				m_pLineBox->SetUseRender ( TRUE );
				m_pLineBox->SetDiffuse( NS_UITEXTCOLOR::DISABLE );
				m_pLineBoxStyleOne->SetVisibleSingle(FALSE);
				m_pLineBoxStyleTwo->SetVisibleSingle(FALSE);
				m_pLineBoxStyleThree->SetVisibleSingle(FALSE);
				m_pLineBoxStyleFour->SetVisibleSingle(FALSE);
				m_pLineBoxStyleFive->SetVisibleSingle(FALSE);
				m_pLineBoxStyleSix->SetVisibleSingle(FALSE);
			}
			else if ( dwCharID == sHistory.dwKiller )
			{
				m_pLineBox->SetVisibleSingle ( TRUE );
				m_pLineBox->SetUseRender ( TRUE );
				m_pLineBox->SetDiffuse( NS_UITEXTCOLOR::GREENYELLOW );
				m_pLineBoxStyleOne->SetVisibleSingle(FALSE);
				m_pLineBoxStyleTwo->SetVisibleSingle(FALSE);
				m_pLineBoxStyleThree->SetVisibleSingle(FALSE);
				m_pLineBoxStyleFour->SetVisibleSingle(FALSE);
				m_pLineBoxStyleFive->SetVisibleSingle(FALSE);
				m_pLineBoxStyleSix->SetVisibleSingle(FALSE);
			}
			else
			{
				m_pLineBox->SetVisibleSingle ( TRUE );
				m_pLineBox->SetUseRender ( FALSE );
				m_pLineBoxStyleOne->SetVisibleSingle(FALSE);
				m_pLineBoxStyleTwo->SetVisibleSingle(FALSE);
				m_pLineBoxStyleThree->SetVisibleSingle(FALSE);
				m_pLineBoxStyleFour->SetVisibleSingle(FALSE);
				m_pLineBoxStyleFive->SetVisibleSingle(FALSE);
				m_pLineBoxStyleSix->SetVisibleSingle(FALSE);
			}
		}
	}
}