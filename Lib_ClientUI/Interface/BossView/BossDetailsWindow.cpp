#include "StdAfx.h"
#include "BossDetailsWindow.h"
#include "BossListSlot.h"

#include "MobPreviewWindowRender.h"
#include <vector>
#include <algorithm>
#include <set>




#include "BasicLineBox.h"
#include "BasicTextBoxEx.h"
#include "BasicScrollBarEx.h"
#include "BasicScrollThumbFrame.h"
#include "BasicButton.h"
#include "BasicTextButton.h"

#include "../Lib_Engine/DxCommon/DxFontMan.h"
#include "UITextControl.h"
#include "GameTextControl.h"

#include "GLGaeaClient.h"
#include "InnerInterface.h"
#include "RANPARAM.h"
#include "GLMaplist.h"

#include "GLCrowData.h"

#include "ItemImage.h"

#include "GLItemMan.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif


CBossDetailsWindow::CBossDetailsWindow ()
	: m_pListTextBox(NULL)
	, m_pListScrollBar(NULL)
	, m_pTextPage(NULL)
	, m_pTextInfoLevel(NULL)
	, m_pTextInfoHP(NULL)
	, m_pTextInfoAvoid(NULL)
	, m_pTextInfoAttack(NULL)
	, m_pTextInfoGold(NULL)
	, m_nSelectIndexType(-1)
	, m_nSlotNumber(0)
	, m_nTotalItems(0)
	, m_fClickTimer(10.0f)
	, m_sDropListMobRequest( false )
	, m_pRender(NULL) 
	, m_pMobNameText(NULL)
	, m_pButtonLeft(NULL)
	, m_pButtonRight(NULL) 
{
	for( int i=0; i<BOSS_LIST_MAX_SLOT; ++i )
		m_pBossListSlot[i] = NULL;

	SecureZeroMemory ( m_pRewardItems, sizeof( m_pRewardItems ) );
}

CBossDetailsWindow::~CBossDetailsWindow ()
{
	
	m_RewardItemMap.clear();
	m_UniqueRewardItemSet.clear();
}

void CBossDetailsWindow::CreateSubControl ()
{

	CD3DFontPar* pFont9 = DxFontMan::GetInstance().LoadDxFont ( _DEFAULT_FONT, 9, _DEFAULT_FONT_SHADOW_FLAG );
	CD3DFontPar* pFont10 = DxFontMan::GetInstance().LoadDxFont ( _DEFAULT_FONT, 10, _DEFAULT_FONT_SHADOW_FLAG || _DEFAULT_FONT_FLAG ); // Locations

	//Window Result Black LineBox
	CBasicLineBox* pBasicLineBoxBlackResultParty = new CBasicLineBox;
	pBasicLineBoxBlackResultParty->CreateSub ( this, "BASIC_LINE_BOX_QUEST_LIST", UI_FLAG_XSIZE | UI_FLAG_YSIZE );
	pBasicLineBoxBlackResultParty->CreateBaseBoxQuestList ( "BOSS_DETAILS_BLACK_BODY_RESULT_WINDOW_LINE" );
	RegisterControl ( pBasicLineBoxBlackResultParty );
	//Locations Black LineBox
	CBasicLineBox* pBasicLineBoxBlackLocations = new CBasicLineBox;
	pBasicLineBoxBlackLocations->CreateSub ( this, "BASIC_LINE_BOX_QUEST_LIST", UI_FLAG_XSIZE | UI_FLAG_YSIZE );
	pBasicLineBoxBlackLocations->CreateBaseBoxQuestList ( "PARTY_SEARCH_BLACK_BODY_LOCATIONS_WINDOW_LINE" );
	RegisterControl ( pBasicLineBoxBlackLocations );
	//Locations White LineBox
	CBasicLineBox* pBasicLineBoxWhiteLocations = new CBasicLineBox;
	pBasicLineBoxWhiteLocations->CreateSub ( this, "BASIC_LINE_BOX_QUEST_LIST", UI_FLAG_XSIZE | UI_FLAG_YSIZE );
	pBasicLineBoxWhiteLocations->CreateBaseBoxWhiteBlankBody( "BOSS_DETAILS_WHITE_BODY_LOCATIONS_WINDOW_LINE" );
	RegisterControl ( pBasicLineBoxWhiteLocations );
	//Map Category White LineBox
	CBasicLineBox* pBasicLineBoxWhiteMapList = new CBasicLineBox;
	pBasicLineBoxWhiteMapList->CreateSub ( this, "BASIC_LINE_BOX_QUEST_LIST", UI_FLAG_XSIZE | UI_FLAG_YSIZE );
	pBasicLineBoxWhiteMapList->CreateBaseBoxWhiteBlankBody( "PARTY_SEARCH_WHITE_BODY_MAPLIST_WINDOW_LINE" );
	RegisterControl ( pBasicLineBoxWhiteMapList );
	//Search Button White LineBox
	CBasicLineBox* pBasicLineBoxWhiteSearchButton = new CBasicLineBox;
	pBasicLineBoxWhiteSearchButton->CreateSub ( this, "BASIC_LINE_BOX_QUEST_LIST", UI_FLAG_XSIZE | UI_FLAG_YSIZE );
	pBasicLineBoxWhiteSearchButton->CreateBaseBoxWhiteBlankBody( "PARTY_SEARCH_WHITE_BODY_SEARCH_BUTTON_WINDOW_LINE" );
	RegisterControl ( pBasicLineBoxWhiteSearchButton );
	//Window Result White LineBox
	CBasicLineBox* pBasicLineBoxWhiteResultParty = new CBasicLineBox;
	pBasicLineBoxWhiteResultParty->CreateSub ( this, "BASIC_LINE_BOX_QUEST_LIST", UI_FLAG_XSIZE | UI_FLAG_YSIZE );
	pBasicLineBoxWhiteResultParty->CreateBaseBoxWhiteBlankBody( "BOSS_DETAILS_WHITE_BODY_RESULT_WINDOW_LINE" );
	RegisterControl ( pBasicLineBoxWhiteResultParty );
	//Prev - Next White LineBox
	CBasicLineBox* pBasicLineBoxWhitePrevNext = new CBasicLineBox;
	pBasicLineBoxWhitePrevNext->CreateSub ( this, "BASIC_LINE_BOX_QUEST_LIST", UI_FLAG_XSIZE | UI_FLAG_YSIZE );
	pBasicLineBoxWhitePrevNext->CreateBaseBoxWhiteBlankBody( "PARTY_SEARCH_WHITE_BODY_PREVNEXT_WINDOW_LINE" );
	RegisterControl ( pBasicLineBoxWhitePrevNext );

	CBasicTextBox* pTextStaticDrop = new CBasicTextBox;
	pTextStaticDrop->CreateSub ( this, "BOSS_DETAILS_DROP_STATIC_TEXT" );
	pTextStaticDrop->SetFont ( pFont10 );
	pTextStaticDrop->SetTextAlign ( UI_FLAG_XSIZE | UI_FLAG_YSIZE );
	pTextStaticDrop->SetOneLineText("ดรอป", NS_UITEXTCOLOR::LIGHTSALMON);
	RegisterControl ( pTextStaticDrop );

	CBasicTextBox* pTextStaticMaps = new CBasicTextBox;
	pTextStaticMaps->CreateSub(this, "BOSS_DETAILS_MAPS_STATIC_TEXT");
	pTextStaticMaps->SetFont(pFont10);
	pTextStaticMaps->SetTextAlign(UI_FLAG_XSIZE | UI_FLAG_YSIZE);
	pTextStaticMaps->SetText("แผนที่", NS_UITEXTCOLOR::PALEGREEN);
	RegisterControl(pTextStaticMaps);

	CBasicTextBox* pTextStaticBossList = new CBasicTextBox;
	pTextStaticBossList->CreateSub(this, "BOSS_DETAILS_BOSS_LIST_STATIC_TEXT");
	pTextStaticBossList->SetFont(pFont10);
	pTextStaticBossList->SetTextAlign(UI_FLAG_XSIZE | UI_FLAG_YSIZE);
	pTextStaticBossList->SetText("รายการบอส", NS_UITEXTCOLOR::PALEGREEN);
	RegisterControl(pTextStaticBossList);

	CBasicTextBox* pTextStaticInfo = new CBasicTextBox;
	pTextStaticInfo->CreateSub ( this, "BOSS_DETAILS_INFO_STATIC_TEXT" );
	pTextStaticInfo->SetFont ( pFont10 );
	pTextStaticInfo->SetTextAlign ( UI_FLAG_XSIZE | UI_FLAG_YSIZE );
	pTextStaticInfo->SetOneLineText("ข้อมูลสถานะบอส", NS_UITEXTCOLOR::PALEGREEN);
	RegisterControl ( pTextStaticInfo );

	//Locations White LineBox
	CBasicLineBox* pLineForItems = new CBasicLineBox;
	pLineForItems->CreateSub ( this, "BASIC_LINE_BOX_BODY_OUTER_BLANK_WHITE", UI_FLAG_XSIZE | UI_FLAG_YSIZE );
	pLineForItems->CreateBaseBoxWhiteBlankBody( "BOSS_DETAILS_WHITE_BODY_ITEMS_WINDOW_LINE" );
	RegisterControl ( pLineForItems );

	//Locations White LineBox
	CBasicLineBox* pLineBoxForStaticDrop = new CBasicLineBox;
	pLineBoxForStaticDrop->CreateSub ( this, "BASIC_LINE_BOX_BODY_OUTER_BLANK_WHITE", UI_FLAG_XSIZE | UI_FLAG_YSIZE );
	pLineBoxForStaticDrop->CreateBaseBoxWhiteBlankBody( "BOSS_DETAILS_WHITE_TITLE_ITEMS_WINDOW_LINE" );
	RegisterControl ( pLineBoxForStaticDrop );

	//Locations White LineBox
	CBasicLineBox* pLineBodyBossInfo = new CBasicLineBox;
	pLineBodyBossInfo->CreateSub ( this, "BASIC_LINE_BOX_BODY_OUTER_BLANK_WHITE", UI_FLAG_XSIZE | UI_FLAG_YSIZE );
	pLineBodyBossInfo->CreateBaseBoxWhiteBlankBody( "BOSS_DETAILS_WHITE_BODY_INFO_WINDOW_LINE" );
	RegisterControl ( pLineBodyBossInfo );

	//Locations White LineBox
	CBasicLineBox* pLineTitleInformation = new CBasicLineBox;
	pLineTitleInformation->CreateSub ( this, "BASIC_LINE_BOX_BODY_OUTER_BLANK_WHITE", UI_FLAG_XSIZE | UI_FLAG_YSIZE );
	pLineTitleInformation->CreateBaseBoxWhiteBlankBody( "BOSS_DETAILS_WHITE_TITLE_INFO_WINDOW_LINE" );
	RegisterControl ( pLineTitleInformation );

	for (int v=0; v < REWARD_V_LINE_COUNT; ++v)
	{
		for (int h=0; h < REWARD_H_LINE_COUNT; ++h)
		{
			int index = v*REWARD_H_LINE_COUNT + h;  
			CString strFormat;
			strFormat.Format("MAP_WINDOW_INFO_TAP_MONSTER_REWARD%d", index + 1);
			m_pRewardItems[v][h] = CreateItemImage(strFormat.GetString(),REWARD_ITEM1 + index );
		}
	}

	
    m_pItemScrollBar = new CBasicScrollBarEx;
    m_pItemScrollBar->CreateSub(this, "BASIC_SCROLLBAR", UI_FLAG_RIGHT | UI_FLAG_YSIZE, BOSS_DETAILS_ITEM_SCROLL);
    m_pItemScrollBar->CreateBaseScrollBar("BOSS_DETAILS_DROP_SCROLLBAR");  
    RegisterControl(m_pItemScrollBar);
    m_pItemScrollBar->SetVisibleSingle(FALSE);  
	

	std::string strSlot[BOSS_LIST_MAX_SLOT] =
	{
		"BOSS_LIST_SLOT_NODE_00",
		"BOSS_LIST_SLOT_NODE_01",
		"BOSS_LIST_SLOT_NODE_02",
		"BOSS_LIST_SLOT_NODE_03",
		"BOSS_LIST_SLOT_NODE_04",
		"BOSS_LIST_SLOT_NODE_05",
		"BOSS_LIST_SLOT_NODE_06",
		"BOSS_LIST_SLOT_NODE_07",
	};

	for( int i=0; i<BOSS_LIST_MAX_SLOT; ++i )
	{
		m_pBossListSlot[i] = new CBossListSlot;
		m_pBossListSlot[i]->CreateSub ( this, strSlot[i].c_str(), UI_FLAG_DEFAULT, BOSS_DETAILS_SLOT1 + i );
		m_pBossListSlot[i]->CreateSubControl ();
		m_pBossListSlot[i]->SetVisibleSingle ( TRUE );
		RegisterControl ( m_pBossListSlot[i] );
	}


	m_pTextPage = new CBasicTextBox;
	m_pTextPage->CreateSub ( this, "PARTY_SEARCH_ALLMAP_TEXT" );
	m_pTextPage->SetFont ( pFont10 );
	m_pTextPage->SetTextAlign ( UI_FLAG_XSIZE | UI_FLAG_YSIZE );
	m_pTextPage->SetText( "แผนที่บอส" );
	RegisterControl ( m_pTextPage );

	m_pTextInfoLevel = new CBasicTextBox;
	m_pTextInfoLevel->CreateSub ( this, "BOSS_DETAILS_INFO_STATIC_LEVEL" );
	m_pTextInfoLevel->SetFont ( pFont9 );
	m_pTextInfoLevel->SetTextAlign ( UI_FLAG_XSIZE | UI_FLAG_YSIZE );
	m_pTextInfoLevel->SetTextColor(0, NS_UITEXTCOLOR::GREEN_WOW); // Change text color to green
	RegisterControl ( m_pTextInfoLevel );

	m_pTextInfoHP = new CBasicTextBox;
	m_pTextInfoHP->CreateSub ( this, "BOSS_DETAILS_INFO_STATIC_HP" );
	m_pTextInfoHP->SetFont ( pFont9 );
	m_pTextInfoHP->SetTextAlign ( UI_FLAG_XSIZE | UI_FLAG_YSIZE );
	m_pTextInfoHP->SetTextColor(0, NS_UITEXTCOLOR::GREEN_WOW); // Change text color to green
	RegisterControl ( m_pTextInfoHP );

	m_pTextInfoAttack = new CBasicTextBox;
	m_pTextInfoAttack->CreateSub ( this, "BOSS_DETAILS_INFO_STATIC_ATTACK" );
	m_pTextInfoAttack->SetFont ( pFont9 );
	m_pTextInfoAttack->SetTextAlign ( UI_FLAG_XSIZE | UI_FLAG_YSIZE );
	m_pTextInfoAttack->SetTextColor(0, NS_UITEXTCOLOR::GREEN_WOW); // Change text color to green
	RegisterControl ( m_pTextInfoAttack );

	m_pTextInfoAvoid = new CBasicTextBox;
	m_pTextInfoAvoid->CreateSub ( this, "BOSS_DETAILS_INFO_STATIC_AVOID" );
	m_pTextInfoAvoid->SetFont ( pFont9 );
	m_pTextInfoAvoid->SetTextAlign ( UI_FLAG_XSIZE | UI_FLAG_YSIZE );
	m_pTextInfoAvoid->SetTextColor(0, NS_UITEXTCOLOR::GREEN_WOW); // Change text color to green
	RegisterControl ( m_pTextInfoAvoid );

	m_pTextInfoGold = new CBasicTextBox;
	m_pTextInfoGold->CreateSub ( this, "BOSS_DETAILS_INFO_STATIC_GOLD" );
	m_pTextInfoGold->SetFont ( pFont9 );
	m_pTextInfoGold->SetTextAlign ( UI_FLAG_XSIZE | UI_FLAG_YSIZE );
	m_pTextInfoGold->SetTextColor(0, NS_UITEXTCOLOR::GREEN_WOW); // Change text color to green
	RegisterControl ( m_pTextInfoGold );

	/* MOB RENDER*/
	m_pRender = new CMobPreviewWindowRender;
	m_pRender->CreateSub(this, "MOBPREVIEW_WINDOW_MESHRENDER");
	m_pRender->CreateSubControl();
	RegisterControl(m_pRender);

	m_pMobNameText = new CBasicTextBox;
	m_pMobNameText->CreateSub(this, "MOBPREVIEW_WINDOW_MOB_NAME_TEXT", TEXT_ALIGN_CENTER_X | TEXT_ALIGN_CENTER_Y);
	m_pMobNameText->SetFont(pFont9);
	m_pMobNameText->SetTextAlign(TEXT_ALIGN_CENTER_X | TEXT_ALIGN_CENTER_Y);
	RegisterControl(m_pMobNameText);

	m_pButtonLeft = new CBasicButton;
	m_pButtonLeft->CreateSub(this, "MOBPREVIEW_WINDOW_ARROW_TURN_LEFT_DEFAULT", UI_FLAG_DEFAULT, BUTTON_LEFT);
	m_pButtonLeft->CreateFlip("MOBPREVIEW_WINDOW_ARROW_TURN_LEFT_CLICK", CBasicButton::CLICK_FLIP);
	m_pButtonLeft->CreateMouseOver("MOBPREVIEW_WINDOW_ARROW_TURN_LEFT_OVER");
	m_pButtonLeft->SetVisibleSingle(TRUE);
	RegisterControl(m_pButtonLeft);

	m_pButtonRight = new CBasicButton;
	m_pButtonRight->CreateSub(this, "MOBPREVIEW_WINDOW_ARROW_TURN_RIGHT_DEFAULT", UI_FLAG_DEFAULT, BUTTON_RIGHT);
	m_pButtonRight->CreateFlip("MOBPREVIEW_WINDOW_ARROW_TURN_RIGHT_CLICK", CBasicButton::CLICK_FLIP);
	m_pButtonRight->CreateMouseOver("MOBPREVIEW_WINDOW_ARROW_TURN_RIGHT_OVER");
	m_pButtonRight->SetVisibleSingle(TRUE);
	RegisterControl(m_pButtonRight);

	

	m_pListTextBox = new CBasicTextBoxEx;
	m_pListTextBox->CreateSub ( this, "PARTY_SEARCH_CATEGORY_TEXT", UI_FLAG_DEFAULT, BOSS_DETAILS_MAP_LIST );
	m_pListTextBox->SetFont ( pFont9 );		
	m_pListTextBox->SetLineInterval ( 3.0f );
	m_pListTextBox->SetSensitive ( true );
	m_pListTextBox->SetLimitLine ( 10000 );
	RegisterControl ( m_pListTextBox );

	int nTotalLine = m_pListTextBox->GetVisibleLine ();

	m_pListScrollBar = new CBasicScrollBarEx;
	m_pListScrollBar->CreateSub ( this, "BASIC_SCROLLBAR", UI_FLAG_RIGHT | UI_FLAG_YSIZE, BOSS_DETAILS_SCROLL );
	m_pListScrollBar->CreateBaseScrollBar ( "PARTY_SEARCH_LOCATION_CATEGORY_SCROLL" );
	m_pListScrollBar->GetThumbFrame()->SetState ( 1, nTotalLine );
	RegisterControl ( m_pListScrollBar );

	m_pTextPage = new CBasicTextBox;
	m_pTextPage->CreateSub ( this, "PARTY_SEARCH_PAGE_NUM_TEXT" );
	m_pTextPage->SetFont ( pFont9 );
	m_pTextPage->SetTextAlign ( TEXT_ALIGN_CENTER_X | TEXT_ALIGN_CENTER_Y );
	m_pTextPage->SetText( "0" );
	RegisterControl ( m_pTextPage );

	LOAD_MAP_LIST();

}

void CBossDetailsWindow::Update(int x, int y, BYTE LB, BYTE MB, BYTE RB, int nScroll, float fElapsedTime, BOOL bFirstControl)
{
   
    m_pListTextBox->SetUseOverColor(FALSE);
    if (m_pListTextBox->GetCount() && 0 <= m_nSelectIndexType)
        m_pListTextBox->SetUseTextColor(m_nSelectIndexType, FALSE);

    CUIWindowEx::Update(x, y, LB, MB, RB, nScroll, fElapsedTime, bFirstControl);

    if (m_fClickTimer > 0.0f)
    {
        m_fClickTimer -= fElapsedTime;
    }

    if (m_pListTextBox->GetCount() && 0 <= m_nSelectIndexType)
    {
        m_pListTextBox->SetUseTextColor(m_nSelectIndexType, TRUE);
        m_pListTextBox->SetTextColor(m_nSelectIndexType, NS_UITEXTCOLOR::ORANGE);
    }

    
    if (m_pListScrollBar)
    {
        const int nTotalLine = m_pListTextBox->GetTotalLine();
        const int nLinePerOneView = m_pListTextBox->GetVisibleLine();
        m_pListScrollBar->GetThumbFrame()->SetState(nTotalLine, nLinePerOneView);
        if (nLinePerOneView < nTotalLine)
        {
            float fPercent = m_pListScrollBar->GetThumbFrame()->GetPercent();
            m_pListTextBox->SetCurLine((int)(fPercent * (nTotalLine - nLinePerOneView)));
        }
    }

    
    if (m_UniqueRewardItemSet.size() > 0 && m_pItemScrollBar)
    {
        
        m_pListScrollBar->SetVisibleSingle(FALSE);
        m_pItemScrollBar->SetVisibleSingle(TRUE);

        
        int totalRows = (m_nTotalItems + REWARD_H_LINE_COUNT - 1) / REWARD_H_LINE_COUNT;
        m_pItemScrollBar->GetThumbFrame()->SetState(totalRows, REWARD_V_LINE_COUNT);

        
        for (int v = 0; v < REWARD_V_LINE_COUNT; ++v)
        {
            for (int h = 0; h < REWARD_H_LINE_COUNT; ++h)
            {
                if (m_pRewardItems[v][h])
                    m_pRewardItems[v][h]->SetVisibleSingle(FALSE);
            }
        }

        
        float fPercent = m_pItemScrollBar->GetThumbFrame()->GetPercent();
        int startRow = (int)(fPercent * (totalRows - REWARD_V_LINE_COUNT));
        if (startRow < 0) startRow = 0;

        
        std::set<DWORD>::iterator it = m_UniqueRewardItemSet.begin();
        std::advance(it, startRow * REWARD_H_LINE_COUNT);

        for (int v = 0; v < REWARD_V_LINE_COUNT && it != m_UniqueRewardItemSet.end(); ++v)
        {
            for (int h = 0; h < REWARD_H_LINE_COUNT && it != m_UniqueRewardItemSet.end(); ++h)
            {
                SITEM* pItem = GLItemMan::GetInstance().GetItem(SNATIVEID(*it));
                if (pItem)
                {
                    m_pRewardItems[v][h]->SetItem(pItem->sBasicOp.sICONID, 
                                                 pItem->GetInventoryFile(), 
                                                 pItem->sBasicOp.sNativeID);
                    m_pRewardItems[v][h]->SetVisibleSingle(TRUE);
                }
                ++it;
            }
        }
    }
    else
    {
        
        m_pListScrollBar->SetVisibleSingle(TRUE);
        m_pItemScrollBar->SetVisibleSingle(FALSE);
    }
}

void CBossDetailsWindow::TranslateUIMessage ( UIGUID ControlID, DWORD dwMsg )
{
	CUIWindowEx::TranslateUIMessage ( ControlID, dwMsg );

	switch( ControlID )
	{
	
	case BUTTON_RIGHT:
	{
		if (CHECK_MOUSE_IN_LBDOWNLIKE(dwMsg))
		{
			if (m_pRender)	m_pRender->m_vRot.x += 0.1f;
		}
	}break;
	case BUTTON_LEFT:
	{
		if (CHECK_MOUSE_IN_LBDOWNLIKE(dwMsg))
		{
			if (m_pRender)	m_pRender->m_vRot.x -= 0.1f;
		}
	}break;
	
	case BOSS_DETAILS_ITEM_SCROLL:
        {
            if (CHECK_MOUSE_IN(dwMsg))
            {
                if (m_pItemScrollBar && m_UniqueRewardItemSet.size() > 0)
                {
                    
                    int totalRows = (m_nTotalItems + REWARD_H_LINE_COUNT - 1) / REWARD_H_LINE_COUNT;
                    
                    
                    for (int v = 0; v < REWARD_V_LINE_COUNT; ++v)
                    {
                        for (int h = 0; h < REWARD_H_LINE_COUNT; ++h)
                        {
                            if (m_pRewardItems[v][h])
                                m_pRewardItems[v][h]->SetVisibleSingle(FALSE);
                        }
                    }

                    
                    float fPercent = m_pItemScrollBar->GetThumbFrame()->GetPercent();
                    int startRow = (int)(fPercent * (totalRows - REWARD_V_LINE_COUNT));
                    if (startRow < 0) startRow = 0;

                    
                    std::set<DWORD>::iterator it = m_UniqueRewardItemSet.begin();
                    std::advance(it, startRow * REWARD_H_LINE_COUNT);

                    for (int v = 0; v < REWARD_V_LINE_COUNT && it != m_UniqueRewardItemSet.end(); ++v)
                    {
                        for (int h = 0; h < REWARD_H_LINE_COUNT && it != m_UniqueRewardItemSet.end(); ++h)
                        {
                            SITEM* pItem = GLItemMan::GetInstance().GetItem(SNATIVEID(*it));
                            if (pItem)
                            {
                                m_pRewardItems[v][h]->SetItem(pItem->sBasicOp.sICONID, 
                                                            pItem->GetInventoryFile(), 
                                                            pItem->sBasicOp.sNativeID);
                                m_pRewardItems[v][h]->SetVisibleSingle(TRUE);
                            }
                            ++it;
                        }
                    }
                }
            }
        }
        break;
	case BOSS_DETAILS_MAP_LIST:
		{
			if ( CHECK_MOUSE_IN ( dwMsg ) )
			{
				int nIndex = m_pListTextBox->GetSelectPos ();

				if (nIndex == m_nSelectIndexType) return;
				if ( m_pListTextBox->GetCount () <= nIndex || nIndex < 0  ) return ;

				if ( UIMSG_LB_UP & dwMsg )
				{
					DWORD dwType = m_pListTextBox->GetTextData ( nIndex );
					m_nSelectIndexType = nIndex;
					SelectMapRequest(dwType);
					m_fClickTimer = 10.0f;
				}

				m_pListTextBox->SetUseOverColor ( TRUE );
				m_pListTextBox->SetOverColor ( nIndex, NS_UITEXTCOLOR::ORANGE );
			}
		}
		break;
	case BOSS_DETAILS_SLOT1:
	case BOSS_DETAILS_SLOT2:
	case BOSS_DETAILS_SLOT3:
	case BOSS_DETAILS_SLOT4:
	case BOSS_DETAILS_SLOT5:
	case BOSS_DETAILS_SLOT6:
	case BOSS_DETAILS_SLOT7:
	case BOSS_DETAILS_SLOT8:
		{
			if ( CHECK_MOUSE_IN ( dwMsg ) )
			{
				if ( UIMSG_LB_UP & dwMsg )
				{
					for( int i=0; i<BOSS_LIST_MAX_SLOT; ++i ){
						if(m_pBossListSlot[i]->GetWndID() == ControlID)
						{
							ResetItems ();
							SNATIVEID mobID = m_pBossListSlot[i]->GetMobID();
							//CInnerInterface::GetInstance().PreviewMob(m_pBossListSlot[i]->GetMobID());
							if (mobID == NATIVEID_NULL())
							{
								ClearRender();

							}
							else
							{
								RequestBossDropList(mobID);
								StartPreviewMob(mobID);

							}
						}
					}
				}
			}
		} break;
	};

	for (int v=0; v < REWARD_V_LINE_COUNT; ++v)
	{
		for (int h=0; h < REWARD_H_LINE_COUNT; ++h)
		{
			if( m_pRewardItems[v][h]->GetWndID() == ControlID )
			{
				if( CHECK_MOUSE_IN(dwMsg) )
				{
					SITEM* pItem = GLItemMan::GetInstance().GetItem( m_pRewardItems[v][h]->GetItemID() );
					if ( pItem )
					{
						SITEMCUSTOM sItemCustom;
						sItemCustom.sNativeID = pItem->sBasicOp.sNativeID;
						sItemCustom.cDAMAGE = pItem->sBasicOp.wGradeAttack;
						sItemCustom.cDEFENSE = pItem->sBasicOp.wGradeDefense;
						sItemCustom.wTurnNum = pItem->sDrugOp.wPileNum;
						CInnerInterface::GetInstance().SHOW_ITEM_INFO( sItemCustom, FALSE, FALSE, FALSE, 0, 0 );
					}
				}
			}
		}
	}
}

void CBossDetailsWindow::SelectMapRequest(DWORD dwType) 
{
	GLMapList::FIELDMAP MapsList = GLGaeaClient::GetInstance().GetMapList ();
	GLMapList::FIELDMAP_ITER iter = MapsList.find ( dwType );

	m_nSlotNumber = 0;

	for( int i=0; i<BOSS_LIST_MAX_SLOT; ++i )
		m_pBossListSlot[i]->ItemReset();


	ResetItems ();

	for (int v=0; v < REWARD_V_LINE_COUNT; ++v)
	{
		for (int h=0; h < REWARD_H_LINE_COUNT; ++h)
		{
			m_pRewardItems[v][h]->ResetItem();
			m_pRewardItems[v][h]->SetVisibleSingle(FALSE);
		}
	}


	const SMAPNODE *pMapNode = &(*iter).second;
	GLGaeaClient::GetInstance().GetCharacter()->ReqBossDetails(0, pMapNode->sNativeID, NATIVEID_NULL());
}

void CBossDetailsWindow::SetVisibleSingle ( BOOL bVisible )
{
	CUIWindowEx::SetVisibleSingle( bVisible );

	if( bVisible )
	{
	}else{
		ClearRender(); 
	}
}

void CBossDetailsWindow::ClearRender()
{
	if (m_pRender)
	{
		m_pRender->ClearRender();
		m_pRender->m_bReady = false;
		m_pRender->m_sMobID = NATIVEID_NULL();
	}
	if (m_pMobNameText)
		m_pMobNameText->SetText("");

}

void CBossDetailsWindow::StartPreviewMob(SNATIVEID sMobID)
{
	GLCharacter* pCharacter = GLGaeaClient::GetInstance().GetCharacter();
	if (!pCharacter)		return;

	if (!m_pRender)	return;

	if (sMobID == NATIVEID_NULL())
	{
		ClearRender();
		return;

	}

	SCROWDATA* pCROW = GLCrowDataMan::GetInstance().GetCrowData(sMobID);

	if (pCROW)
	{

		CString strTmp;
		strTmp.Format("< %s >", pCROW->GetName());
		if (m_pMobNameText)
			m_pMobNameText->SetOneLineText(strTmp, NS_UITEXTCOLOR::CHARTREUSE);



		ClearRender();
		m_pRender->m_bReady = true;
		m_pRender->m_sMobID = sMobID;

	}
	else
	{
		ClearRender();
		

	}

	
}

struct MAPNODE_SORT
{
	bool operator()( const SMAPNODE* a, const SMAPNODE* b ) const
	{
		WORD aMain = a->sNativeID.wMainID;
		WORD bMain = b->sNativeID.wMainID;
		if ( aMain != bMain ) return aMain < bMain;

		WORD aSub = a->sNativeID.wSubID;
		WORD bSub = b->sNativeID.wSubID;
		if ( aSub != bSub ) return aSub < bSub;

		return a->strMapName < b->strMapName;
	}
};

void CBossDetailsWindow::LOAD_MAP_LIST()
{
	if ( !m_pListTextBox ) return;

	m_pListTextBox->ClearText();

	GLMapList::FIELDMAP MapsList = GLGaeaClient::GetInstance().GetMapList();

	std::vector<const SMAPNODE*> v;
	v.reserve( MapsList.size() );

	for ( GLMapList::FIELDMAP_ITER it = MapsList.begin(); it != MapsList.end(); ++it )
	{
		const SMAPNODE* p = &it->second;
		if ( !p ) continue;

		// แสดงเฉพาะแผนที่ที่เปิด Boss Enable Tracker ใน EditorMapsList
		if ( !p->bBossMap ) continue;

		v.push_back( p );
	}

	std::sort( v.begin(), v.end(), MAPNODE_SORT() );

	for ( size_t i=0; i<v.size(); ++i )
	{
		const SMAPNODE* p = v[i];

		// ???????????
		int idx = m_pListTextBox->AddText( p->strMapName.c_str(), NS_UITEXTCOLOR::WHITE );
		m_pListTextBox->SetTextData( idx, p->sNativeID.dwID );
	}
}




void CBossDetailsWindow::SetSlotItem ( SNATIVEID sMobID, float fTimer, BOOL isAlive ) 
{
	if (m_nSlotNumber >= BOSS_LIST_MAX_SLOT) return;

	if( m_pBossListSlot[m_nSlotNumber] )
	{
		PCROWDATA pCROW = GLCrowDataMan::GetInstance().GetCrowData( sMobID );
		if(pCROW)
		{
			m_pBossListSlot[m_nSlotNumber]->ItemSet( pCROW->GetName(), fTimer, isAlive );
			m_pBossListSlot[m_nSlotNumber]->SetMobID( sMobID );
			m_nSlotNumber++;
		}
	}
}

void CBossDetailsWindow::RequestBossDropList (SNATIVEID sMobID)
{
	m_sDropListMobRequest = sMobID;

	SCROWDATA* pCROW = GLCrowDataMan::GetInstance().GetCrowData ( sMobID );
	if ( pCROW )
		SetBossInformation( pCROW );

	GLCharacter* pChar = GLGaeaClient::GetInstance().GetCharacter();
	if ( pChar )
		pChar->ReqBossDetailsDrop( sMobID );
}

void CBossDetailsWindow::ApplyBossDropFromServer ( SNATIVEID sMobID, const SNATIVEID* pItems, WORD wCount )
{
	if ( sMobID.dwID != m_sDropListMobRequest.dwID )
		return;

	m_RewardItemMap.clear();
	m_UniqueRewardItemSet.clear();

	for ( WORD i = 0; i < wCount; ++i )
	{
		SITEM* pItem = GLItemMan::GetInstance().GetItem( pItems[i] );
		if ( !pItem )
			continue;

		if ( m_RewardItemMap.find( pItem->sBasicOp.sNativeID.dwID ) != m_RewardItemMap.end() )
			continue;

		m_RewardItemMap.insert( std::make_pair( pItem->sBasicOp.sNativeID.dwID, pItem->sBasicOp.sNativeID ) );
		m_UniqueRewardItemSet.insert( pItem->sBasicOp.sNativeID.dwID );
	}

	m_nTotalItems = (int)m_UniqueRewardItemSet.size();

	if ( m_pItemScrollBar )
		m_pItemScrollBar->GetThumbFrame()->SetPercent( 0.0f );

	for (int v=0; v < REWARD_V_LINE_COUNT; ++v)
	{
		for (int h=0; h < REWARD_H_LINE_COUNT; ++h)
		{
			size_t index = (size_t)(v * REWARD_H_LINE_COUNT + h);
			if ( index >= m_UniqueRewardItemSet.size() )
			{
				m_pRewardItems[v][h]->SetVisibleSingle(FALSE);
				continue;
			}

			std::set<DWORD>::iterator it = m_UniqueRewardItemSet.begin();
			std::advance( it, index );

			SITEM* pItem = GLItemMan::GetInstance().GetItem( SNATIVEID(*it) );
			if ( !pItem )
				continue;

			m_pRewardItems[v][h]->SetItem( pItem->sBasicOp.sICONID, pItem->GetInventoryFile(), pItem->sBasicOp.sNativeID );
			m_pRewardItems[v][h]->SetVisibleSingle(TRUE);
		}
	}
}
void CBossDetailsWindow::SetBossInformation( SCROWDATA* pCROW )
{
	if( m_pTextInfoLevel )
	{
		CString level;
		level.Format("เลเวล: %d", pCROW->m_wLevel);

		m_pTextInfoLevel->SetOneLineText(level, NS_UITEXTCOLOR::PALEGOLDENROD);
	}

	if( m_pTextInfoHP )
	{
		CString hp;
		hp.Format("เลือด: %d", pCROW->m_dwHP);

		m_pTextInfoHP->SetOneLineText(hp, NS_UITEXTCOLOR::PALEGOLDENROD);
	}

	if ( m_pTextInfoAttack )
	{
		CString attack;
		attack.Format("ดาเมจ: %d ~ %d", pCROW->m_sCrowAttack->sDamage.wLow, pCROW->m_sCrowAttack->sDamage.wHigh);

		m_pTextInfoAttack->SetOneLineText(attack, NS_UITEXTCOLOR::PALEGOLDENROD);
	}

	if ( m_pTextInfoAvoid )
	{
		CString avoid;
		avoid.Format("หลบหลีก: %d", pCROW->m_wAvoidRate);

		m_pTextInfoAvoid->SetOneLineText(avoid, NS_UITEXTCOLOR::PALEGOLDENROD);
	}

	if ( m_pTextInfoGold )
	{
		CString gold;
		gold.Format("เงิน: %d", pCROW->m_sGenerate.m_dwGenMoney);

		m_pTextInfoGold->SetOneLineText(gold, NS_UITEXTCOLOR::PALEGOLDENROD);
	}
}
void CBossDetailsWindow::ResetItems () 
{
	m_RewardItemMap.clear();
	m_UniqueRewardItemSet.clear();
	m_sDropListMobRequest = SNATIVEID( false );
	m_nTotalItems = 0;

	if( m_pTextInfoLevel )
	{
		
		m_pTextInfoLevel->ClearText();
	}

	if( m_pTextInfoHP )
	{
		
		m_pTextInfoHP->ClearText();
	}

	if ( m_pTextInfoAttack )
	{
		
		m_pTextInfoAttack->ClearText();
	}

	if ( m_pTextInfoAvoid )
	{
		
		m_pTextInfoAvoid->ClearText();
	}

	if ( m_pTextInfoGold )
	{
		
		m_pTextInfoGold->ClearText();
	}
}
CItemImage*	CBossDetailsWindow::CreateItemImage ( const char* szControl, UIGUID ControlID )
{
	CItemImage* pItemImage = new CItemImage;
	pItemImage->CreateSub ( this, szControl, UI_FLAG_DEFAULT, ControlID );
	pItemImage->CreateSubControl ();
	RegisterControl ( pItemImage );

	return pItemImage;
}
