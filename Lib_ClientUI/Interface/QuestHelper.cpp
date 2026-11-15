#include "StdAfx.h"
#include "QuestHelper.h"
#include "./BasicTextBox.h"
#include "./BasicTextButton.h"
#include "d3dfont.h"
#include "GLQuestMan.h"
#include "GLQuest.h"
#include "GLQuestPlay.h"
#include "GLGaeaClient.h"
#include "GLItemMan.h"
#include "UITextControl.h"
#include "GameTextControl.h"
#include "GLCrowData.h"
#include "InnerInterface.h"
#include "AutoBotWindow/BotVisuals.h"
#include "../Lib_Client/G-Logic/AutoQuestDisplayNames.h"
#include "Global260QuestDisplay.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif


CQuestHelper::CQuestHelper()
	:	m_pQuestText ( NULL )
{
	memset( m_dwQuestID, -1 , sizeof (DWORD) * MAX_QUEST_DISPLAY );
	memset( m_pAutoButton, 0, sizeof(m_pAutoButton) );
	memset( m_dwAutoButtonQuestID, -1, sizeof(m_dwAutoButtonQuestID) );
}

CQuestHelper::~CQuestHelper()
{
}

void CQuestHelper::CreateSubControl ()
{
	CD3DFontPar* pFont = DxFontMan::GetInstance().LoadDxFont ( _DEFAULT_FONT, 9, _DEFAULT_FONT_SHADOW_FLAG );

	m_pQuestText = new CBasicTextBox;
	m_pQuestText->CreateSub ( this, "QUEST_HELPER_TEXT", UI_FLAG_DEFAULT, QUEST_HELPER_TEXTBOX );
	m_pQuestText->SetFont ( pFont );
	m_pQuestText->SetTextAlign ( TEXT_ALIGN_LEFT );
	RegisterControl ( m_pQuestText );

	for ( int i = 0; i < MAX_QUEST_DISPLAY; ++i )
	{
		m_pAutoButton[i] = new CBotAuraTextButton;
		m_pAutoButton[i]->CreateSub( this, "BASIC_TEXT_BUTTON14", UI_FLAG_XSIZE,
			QUEST_HELPER_AUTO_BUTTON_0 + i );
		m_pAutoButton[i]->CreateBaseButton( "QUEST_HELPER_AUTO_BUTTON",
			/* Thai Windows-874: ออโต้ */
			CBasicTextButton::SIZE14, CBasicButton::RADIO_FLIP, "\xCD\xCD\xE2\xB5\xE9", _DEFAULT_FONT_SHADOW_FLAG );
		m_pAutoButton[i]->SetVisibleSingle( FALSE );
		RegisterControl( m_pAutoButton[i] );
	}
}

void CQuestHelper::TranslateUIMessage ( UIGUID ControlID, DWORD dwMsg )
{
	CUIGroup::TranslateUIMessage ( ControlID, dwMsg );

	if ( ControlID >= QUEST_HELPER_AUTO_BUTTON_0 &&
		 ControlID <= QUEST_HELPER_AUTO_BUTTON_4 && CHECK_MOUSEIN_LBUPLIKE(dwMsg) )
	{
		const int nButtonIndex = ControlID - QUEST_HELPER_AUTO_BUTTON_0;
		const DWORD dwQuestID = m_dwAutoButtonQuestID[nButtonIndex];
		if ( dwQuestID != NATIVEID_NULL().dwID )
		{
			GLCharacter* pCharacter = GLGaeaClient::GetInstance().GetCharacter();
			if ( pCharacter ) pCharacter->ToggleAutoQuest( dwQuestID );
		}
	}
}

void CQuestHelper::Update ( int x, int y, BYTE LB, BYTE MB, BYTE RB, int nScroll, float fElapsedTime, BOOL bFirstControl )
{
	CUIGroup::Update ( x, y, LB, MB, RB, nScroll, fElapsedTime, bFirstControl );

	m_pQuestText->ClearText();
	for ( int i = 0; i < MAX_QUEST_DISPLAY; ++i )
	{
		m_dwAutoButtonQuestID[i] = NATIVEID_NULL().dwID;
		if ( m_pAutoButton[i] ) m_pAutoButton[i]->SetVisibleSingle( FALSE );
	}

	int nButtonIndex = 0;
	for ( int i = 0; i < MAX_QUEST_DISPLAY; ++i )
	{
		if ( m_dwQuestID[i] == NATIVEID_NULL().dwID )	continue;		
		
		if ( !UpdateQuestInfo ( m_dwQuestID[i], nButtonIndex ) )
			m_dwQuestID[i] = NATIVEID_NULL().dwID;
		else
			++nButtonIndex;
	}    
}

bool  CQuestHelper::UpdateQuestInfo ( DWORD dwQuestID, int nButtonIndex )
{
	GLQuestPlay& cQuestPlay = GLGaeaClient::GetInstance().GetCharacter ()->m_cQuestPlay;
	GLQUESTPROG* pQuestProg = cQuestPlay.FindProc ( dwQuestID );
	if ( !pQuestProg ) return false;

	GLQUEST* pQuest = GLQuestMan::GetInstance().Find ( dwQuestID );
	if ( !pQuest ) return false;	

	const DWORD dwSTEP = pQuestProg->m_dwSTEP;
	GLQUEST_STEP* pQuestStep = pQuest->GetSTEP ( dwSTEP );
	if ( !pQuestStep ) return false;

	GLQUESTPROG_STEP& sSTEP_PROG = pQuestProg->m_sSTEP_PROG;	

	CString strTitle;
	strTitle.Format( "%s:%s ", ID2GAMEWORD("QUEST_HELPER_TEXT",0), pQuest->GetTITLE() );

	GLCharacter* pCharacter = GLGaeaClient::GetInstance().GetCharacter();
	const BOOL bAutoQuest = pCharacter && pCharacter->GetAutoQuestID() == dwQuestID;
	const int nTitleIndex = m_pQuestText->AddText( strTitle,
		bAutoQuest ? NS_UITEXTCOLOR::PALEGREEN : NS_UITEXTCOLOR::LIGHTSKYBLUE );

	if ( nButtonIndex >= 0 && nButtonIndex < (int)MAX_QUEST_DISPLAY && m_pAutoButton[nButtonIndex] )
	{
		UIRECT rcTitle;
		if ( m_pQuestText->GetPartInfo( nTitleIndex, rcTitle ) )
		{
			const UIRECT& rcHelper = GetGlobalPos();
			m_pAutoButton[nButtonIndex]->SetLocalPos( UIRECT( 0.0f,
				rcTitle.top - rcHelper.top, 38.0f, 14.0f ) );
		}
		m_dwAutoButtonQuestID[nButtonIndex] = dwQuestID;
		m_pAutoButton[nButtonIndex]->SetFlip( bAutoQuest );
		/* Thai Windows-874: หยุด / ออโต้ */
		m_pAutoButton[nButtonIndex]->SetOneLineText( bAutoQuest ? "\xCB\xC2\xD8\xB4" : "\xCD\xCD\xE2\xB5\xE9",
			bAutoQuest ? NS_UITEXTCOLOR::PALEGREEN : NS_UITEXTCOLOR::WHITE );
		m_pAutoButton[nButtonIndex]->SetVisibleSingle( TRUE );
	}

	if ( pQuestStep->IsNEED_QITEM() )
	{
		SNATIVEID dwItemID;
		DWORD dwMaxNum = 0;
		DWORD dwCurNum = 0;	
		CString strItem;

		for ( size_t i = 0 ; i < pQuestStep->m_vecMOBGEN_QITEM.size(); ++i )
		{
			dwCurNum = 0;
			dwItemID = pQuestStep->m_vecMOBGEN_QITEM[i].sNID;
			dwMaxNum = pQuestStep->m_vecMOBGEN_QITEM[i].wNUM;			
			SITEM* pItem = GLItemMan::GetInstance().GetItem( dwItemID );
			if ( !pItem ) continue;
			
			
			GLInventory::CELL_MAP *ItemList = pQuestProg->m_sINVENTORY.GetItemList ();
			GLInventory::CELL_MAP_ITER iter = ItemList->begin();
			GLInventory::CELL_MAP_ITER iter_end = ItemList->end();

			for ( ; iter!=iter_end; ++iter )
			{
				SINVENITEM* pInvenItem = (*iter).second;				
				SITEMCUSTOM &ref_ItemCustom = pInvenItem->sItemCustom;

				if ( ref_ItemCustom.sNativeID == dwItemID )
				{
					dwCurNum += ref_ItemCustom.wTurnNum;
				}
			}		
			
			strItem.Format ( "%s:%s %d/%d", ID2GAMEWORD("QUEST_HELPER_TEXT",1),pItem->GetName(),dwCurNum,dwMaxNum); 
			m_pQuestText->AddText( strItem, NS_UITEXTCOLOR::LIGHTSKYBLUE );

		}
	}

	if ( pQuestStep->IsNEED_MOBKILL() )
	{		
		CString strMob;

        if (Global260QuestDisplay::IsGather(dwQuestID,*pQuestStep) && pCharacter)
        {
            const Global260QuestDisplay::Materials state=Global260QuestDisplay::ReadMaterials(pCharacter->m_cInventory);
            for(unsigned material=0;material<3;++material)
                m_pQuestText->AddText(Global260QuestDisplay::MaterialLine(state,material).c_str(),
                    Global260QuestDisplay::MaterialComplete(state,material) ? NS_UITEXTCOLOR::PALEGREEN : NS_UITEXTCOLOR::LIGHTSKYBLUE);
        }
        else
        {
            const DWORD dwMobId=pQuestStep->m_dwNID_MOBKILL;
            PCROWDATA pCrowData=GLCrowDataMan::GetInstance().GetCrowData(dwMobId);
            // Scripted objectives have a description instead of a physical Crow.
            const char* caption=pCrowData ? pCrowData->GetName() : pQuestStep->m_strOBJ_MOBKILL.c_str();
            strMob.Format("%s:%s %u/%u",ID2GAMEWORD("QUEST_HELPER_TEXT",1),caption,
                sSTEP_PROG.m_dwNUM_MOBKILL,pQuestStep->m_dwNUM_MOBKILL);
            m_pQuestText->AddText(strMob,NS_UITEXTCOLOR::LIGHTSKYBLUE);
        }
	}

	if ( pQuestStep->IsNEED_REACHZONE() && !sSTEP_PROG.m_bREACH_ZONE )
	{
		CString strZone;
		const CString mapName=AutoQuestDisplayNames::Map(pQuestStep->m_sMAPID_REACH);
		strZone.Format( "\xE4\xBB\xC2\xD1\xA7: %s X%u Y%u", mapName.GetString(),
			pQuestStep->m_wPOSX_REACH, pQuestStep->m_wPOSY_REACH );
		m_pQuestText->AddText( strZone, NS_UITEXTCOLOR::LIGHTSKYBLUE );
	}

	if ( pQuestStep->IsNEED_NPCTALK() && !sSTEP_PROG.m_bTALK )
	{
		PCROWDATA pNpcData = GLCrowDataMan::GetInstance().GetCrowData( pQuestStep->m_dwNID_NPCTALK );
		if ( pNpcData )
		{
			CString strNpc;
			strNpc.Format( "%s:%s", ID2GAMEWORD("QUEST_HELPER_TEXT",1), pNpcData->GetName() );
			m_pQuestText->AddText( strNpc, NS_UITEXTCOLOR::LIGHTSKYBLUE );
		}
	}

	return true;

}

void CQuestHelper::SetQuestID( DWORD dwQuestID )
{
	if ( dwQuestID == NATIVEID_NULL().dwID )	return;

	if ( IsSameQuest(dwQuestID) )
	{
		ReSetQuestID ( dwQuestID, true );
		
		GLQUEST* pQuest = GLQuestMan::GetInstance().Find ( dwQuestID );
		CInnerInterface::GetInstance().PrintMsgTextDlg( NS_UITEXTCOLOR::LIGHTSKYBLUE, ID2GAMEINTEXT( "QUEST_HELPER_DEL" ), pQuest->GetTITLE() );
		return;
	}

	for ( int i = 0; i < MAX_QUEST_DISPLAY; ++i )
	{
		if ( m_dwQuestID[i] == NATIVEID_NULL().dwID )
		{
			m_dwQuestID[i] = dwQuestID;
			SetVisibleSingle( TRUE );
			
			GLQUEST* pQuest = GLQuestMan::GetInstance().Find ( dwQuestID );
			
			CInnerInterface::GetInstance().PrintMsgTextDlg( NS_UITEXTCOLOR::LIGHTSKYBLUE, ID2GAMEINTEXT( "QUEST_HELPER_ADD" ), pQuest->GetTITLE() );
			return;
		}
	}

	CInnerInterface::GetInstance().PrintMsgTextDlg( NS_UITEXTCOLOR::NEGATIVE, ID2GAMEINTEXT( "QUEST_HELPER_ERROR" ));
    	
	return;
}

void CQuestHelper::ReSetQuestID ( DWORD dwQuestID, bool bUserRemove )
{
	if ( dwQuestID == NATIVEID_NULL().dwID )	return;

	GLCharacter* pCharacter = GLGaeaClient::GetInstance().GetCharacter();
    // New-quest alarms must not remove an active production quest the user tracked.
    // Explicit untracking and completion/give-up still remove the entry.
    if (!bUserRemove && pCharacter && Global260ProductionQuests::IsQuest(dwQuestID))
    {
        GLQUESTPROG* active=pCharacter->m_cQuestPlay.FindProc(dwQuestID);
        if(active && !active->m_bCOMPLETE) return;
    }
	if ( pCharacter && pCharacter->GetAutoQuestID() == dwQuestID )
	{
		/* Quest alarms reset the helper on every step change.  Keep the active
		   quest tracked so kill/item completion can continue to its NPC step.
		   Explicit user removal and deleted quests still stop Auto Quest. */
		if ( !bUserRemove && pCharacter->m_cQuestPlay.FindProc( dwQuestID ) )
			return;
		pCharacter->StopAutoQuest();
	}

	for ( int i = 0; i < MAX_QUEST_DISPLAY; ++i )
	{
		if ( m_dwQuestID[i] == dwQuestID )
		{
			m_dwQuestID[i] = NATIVEID_NULL().dwID;

			break;
		}
	}

	if ( !IsQuestPrint() )	SetVisibleSingle( FALSE );
}

bool CQuestHelper::IsQuestPrint()
{
	for ( int i = 0; i < MAX_QUEST_DISPLAY; ++i )
	{
		if ( m_dwQuestID[i] != NATIVEID_NULL().dwID )	return true;			
	}

	return false;
}

bool CQuestHelper::IsSameQuest( DWORD dwQuestID )
{
	for ( int i = 0; i < MAX_QUEST_DISPLAY; ++i )
	{
		if ( m_dwQuestID[i] == dwQuestID )	return true;			
	}

	return false;

}

