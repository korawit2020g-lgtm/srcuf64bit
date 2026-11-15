#include "StdAfx.h"
#include "ClientTradeTrace.h"
#include "./InnerInterface.h"
#include "GMConsoleWindow.h"
#include "GMConsoleText.h"

#include "AdminMessageDisplay.h"
#include "AcademyConftDisplay.h"
#include "BasicChatRightBody.h"
#include "BasicVarTextBox.h"
#include "BasicChat.h"
#include "BasicQuickSkillSlot.h"
#include "BasicGameMenu.h"
#include "PassengerIcon.h"
#include "BasicHWOptionWindow.h"
#include "BasicEscMenu.h"
#include "BasicInfoView.h"
#include "BonusTimeGauge.h"
#include "BonusTimeDisplay.h"
#include "BusWindow.h"
#include "BlockProgramAlarm.h"
#include "ClubWindow.h"
#include "ClubMake.h"
#include "ConftDisplayMan.h"
#include "ConftConfirm.h"
#include "ConftModalWindow.h"
#include "CommonWeb.h"
#include "CharacterWindow.h"
#include "ChatMacroWindow.h"
#include "CountMsg.h"
#include "DamageDisplayMan.h"
#include "DialogueWindow.h"
#include "DxViewPort.h"
#include "DxGlobalStage.h"
#include "DxParamSet.h"
#include "EscMenuOpen.h"
#include "QBoxButton.h"
#include "FriendWindow.h"
#include "GameTextControl.h"
#include "GambleBox.h"
#include "GambleSelectBox.h"
#include "GambleAgainBox.h"
#include "GambleResultOddBox.h"
#include "GambleResultEvenBox.h"
#include "GambleAnimationBox.h"
#include "PetskinMixImage.h"
#include "GLGaeaClient.h"
#include "GLPartyClient.h"
#include "GLQuest.h"
#include "HeadChatDisplayMan.h"
#include "HairColorCard.h"
#include "HairStyleCard.h"
#include "HelpWindow.h"
#include "HelpWindowWeb.h"
#include "InventoryWindow.h"
#include "VNGainSysInventory.h"
#include "VNGainSysGauge.h"
#include "ItemBankWindow.h"
/*11-7-23, ItemShop Reworked w/ Gift & Discount - ufdev*/
#include "ItemShopWindow.h"
#include "ItemShopLayoutWindow.h"
#include "ItemShopGiftWindow.h"
#include "ItemGarbage.h"
#include "ItemMove.h"
#include "ItemShopIconMan.h"
#include "ItemShopWindowWeb.h"
#include "ItemRebuild/ItemRebuild.h"	// ITEMREBUILD_MARK
#include "KeySettingWindow.h"
#include "LargeMapWindow.h"
#include "MarketWindow.h"
#include "MiniMap.h"
#include "ClubWarPhaseDisplay.h"
#include "ModalWindow.h"
#include "ModalCallerID.h"
#include "MiniPartyWindow.h"
#include "MapMoveDisplay.h"
#include "NameDisplayMan.h"
#include "PrivateMarketWindow.h"
#include "PrivateMarketSellWindow.h"
#include "PrivateMarketMake.h"
#include "PrivateMarketShowMan.h"
#include "PtoPWindow.h"
#include "PartyWindow.h"
#include "PartyModalWindow.h"
#include "PetRebirthDialogue.h"//Monster7j
#include "PetColorCard.h"
#include "PetStyleCard.h"
#include "PetWindow.h"
#include "PetSkillWindow.h"
#include "QuestionItemDisplay.h"
#include "QuestWindow.h"
#include "QuestAlarm.h"
#include "QuestHelper.h"
#include "RebuildInventoryWindow.h"
#include "RebirthDialogue.h"
#include "ReceiveNoteWindow.h"
#include "SimpleHP.h"
#include "SimpleMessageMan.h"
#include "SystemMessageWindow.h"
#include "StorageWindow.h"
#include "StorageChargeCard.h"
#include "SkillTimeDisplay.h"
#include "SkillTrayTab.h"
#include "CompactSkillTrayLayout.h"
#include "SkillWindow.h"
#include "SkillWindowToTray.h"
#include "SubMasterSet.h"
#include "SMSSendWindow.h"
#include "TradeWindow.h"
#include "TradeInventoryWindow.h"
#include "TargetInfoDisplay.h"
#include "TargetInfoDisplayNpc.h"
#include "TargetInfoDisplayPlayer.h"
#include "UIInfoLoader.h"
#include "UILeftTopGroup.h"
#include "WaitServerDialogue.h"
#include "WeaponDisplay.h"
#include "WriteNoteWindow.h"
#include "WarningMsg.h"
#include "VehicleWindow.h"
#include "GenderChangeWindow.h"
#include "ThaiCCafeMark.h"
#include "GarbageInventoryWindow.h"
#include "ShopItemSearchWindow.h"
#include "ItemSearchResultWindow.h"
#include "AttenDanceBookWindow.h"
#include "FaceStyleCard.h"
#include "MapRequireCheck.h"
#include "ClubBattleModalWindow.h"
#include "TaxiWindow.h"
#include "ItemMixWindow.h"
#include "ItemMixInventoryWindow.h"
#include "GatherGauge.h"
#include "CdmRankingDisplay.h"
/*crowtarget*/
//#include "CrowTargetInfo.h"
//#include "CrowTargetInfoNpc.h"
//#include "CrowTargetInfoPlayer.h"

/*game stats, Juver, 2017/06/22 */
#include "GameStats.h" 

/*itemfood system, Juver, 2017/05/25 */
#include "FItemFactTimeDisplay.h" 

/*npc shop, Juver, 2017/07/25 */
#include "NPCShopWindow.h" 

/*item preview, Juver, 2017/07/27 */
#include "ItemPreviewWindow.h" 

/*pet status, Juver, 2017/07/30 */
#include "PetStatus.h" 

 /*vehicle status, Juver, 2017/07/30 */
#include "VehicleStatus.h"

/*item link, Juver, 2017/07/31 */
#include "BasicVarTextBoxItemLink.h" 

/*vehicle booster system, Juver, 2017/08/11 */
#include "VehicleBoosterDisplay.h" 

/*box contents, Juver, 2017/08/30 */
#include "InfoBoxContents.h"

/*system buffs, Juver, 2017/09/05 */
#include "SystemBuffTimeDisplay.h"

/*ufdev emperium 22-07-69*/
#include "EmperiumBuffTimeDisplay.h"

/* Competition UI, Juver, 2017/08/24 */
#include "CompetitionNotifyButton.h"
#include "CompetitionWindow.h"
#include "DungeonWindow.h"
#include "InstanceDungeonTimer.h"

/* extra notice, Juver, 2017/08/24 */
#include "ExtraNotice.h"

/*pvp tyranny, Juver, 2017/08/25 */
#include "PVPTyrannyTowerCapture.h"
#include "PVPTyrannyTowerProgress.h"
#include "PVPTyrannyRebirthDialogue.h"
#include "PVPTyrannyCaptureNotice.h"
#include "PVPTyranny2CaptureNotice.h"
#include "PVPTyrannyRankings.h"
#include "PVPTyrannyTopRankings.h"
#include "PVPTyrannyBattleNotice.h"

/*item exchange, Juver, 2017/10/12 */
#include "NPCItemExchangeWindow.h"

/*product item, Juver, 2017/10/15 */
#include "ProductButton.h"
#include "ProductWindow.h"

/*student record ui, Juver, 2017/10/30 */
#include "StudentRecordButton.h"
#include "StudentRecordWindow.h"

/*Codex System, Jhoniex 2/14/2024 */
#include "CodexWindow/StudentCodexButton.h"
#include "CodexWindow/StudentCodexWindow.h"
/*activity system, Juver, 2017/11/05 */
#include "ActivityItemWindow.h"

/*quest ui, Juver, 2017/11/06 */
#include "ModernQuestWindow.h"

/*charinfoview , Juver, 2017/11/11 */
#include "CharacterInfoViewWindow.h"

/*bike color , Juver, 2017/11/12 */
#include "BikeColorWindow.h"

/*pet skill info display, Juver, 2017/12/01 */
/*dual pet skill, Juver, 2017/12/29 */
#include "PetSkillInfoDisplay.h"
#include "PetSkillInfoDisplay2.h"

/*change scale card, Juver, 2018/01/03 */
#include "ChangeScaleWindow.h"

/*item color, Juver, 2018/01/10 */
#include "ItemColorWindow.h"

/*change school card, Juver, 2018/01/12 */
#include "ChangeSchoolWindow.h"

/* 5-15-23 Change Color Name Card - ufdev */
#include "ChangeColorNameWindow.h"

/* 8-5-23 Change Feed Style - ufdev */
#include "ChangeFeedStyleWindow.h"

/*equipment lock, Juver, 2018/01/13 */
#include "EquipmentLockEnableWindow.h"
#include "EquipmentLockInputWindow.h"
#include "EquipmentLockRecoverWindow.h"

/*item transfer card, Juver, 2018/01/18 */
#include "ItemTransferInventoryWindow.h"
#include "ItemTransferWindow.h"

/*school wars, Juver, 2018/01/19 */
#include "PVPSchoolWarsScore.h"
#include "PVPSchoolWarsRebirthDialogue.h"
#include "PVPSchoolWarsBattleNotice.h"
#include "PVPSchoolWarsTopRankings.h"
#include "PVPSchoolWarsRankings.h"

/*pvp capture the flag, Juver, 2018/02/01 */
#include "PVPCaptureTheFlagRebirthDialogue.h"
#include "PVPCaptureTheFlagTopRankings.h"
#include "PVPCaptureTheFlagBattleNotice.h"
#include "PVPCaptureTheFlagScore.h"
#include "PVPCaptureTheFlagRankings.h"
#include "PVPCaptureTheFlagHoldIcon.h"

/*ufdev emperium 22-07-69*/
#include "./PVPEmperiumHolder.h"
#include "./PVPEmperiumCrystalHolder.h"
#include "./PVPEmperiumRebirthDialogue.h"
#include "./PVPEmperiumRankings.h"
#include "./PVPEmperiumTopRankings.h"
#include "./PVPEmperiumBackNotice.h"
#include "./PVPEmperiumBack2Notice.h"
#include "./PVPEmperiumNotice.h"

/* car, cart color, Juver, 2018/02/14 */
#include "CarColorWindow.h"

#include "./BasicButton.h"
#include "../Lib_Engine/DxSound/DxSoundLib.h"

#include "PKComboDisplay.h"
#include "PKRankNotification.h"
#include "ProcessListDisplay.h" /*get process command, Juver, 2017/06/09 */

#include "ItemMallButton.h"

/*dmk14 ingame ranking*/
#include "PlayerRankingDisplay/PlayerRankingDisplay.h"

/*dmk14 new skill tab*/
#include "SkillTrayTabNew.h"
#include "BasicQuickSkillWindow.h"
#include "BasicQuickSkillWindowNew.h"

/////////////////////////////////////////////////////////////////////////////

// LG-7 CWRanking
/*8-29-23, War Ranking System reworked - ufdev*/
#include "CWRankingDisplay/CWRankingDisplay.h"
/////////////////////////////////////////////////////////////////////////////

/////////////////////////////////////////////////////////////////////////////
// LG-7 GlobalRanking
#include "GlobalRankingWindow/GlobalRankingWindow.h"
/////////////////////////////////////////////////////////////////////////////
/////////////////////////////////////////////////////////////////////////////
// LG-7 FreePK
#include "PVPFreePK/FreePKRankingDisplay.h"

/////////////////////////////////////////////////////////////////////////////
// LG-7 CharView
#include "CharViewWindow/CharViewWindow.h"
/////////////////////////////////////////////////////////////////////////////

/////////////////////////////////////////////////////////////////////////////
// LG-7 AutoSystemWindow
#include "AutoSystemWindow/AutoSystemWindow.h"
#include "AutoSystemWindow/AutoSkillPage/AutoSkillPageToTray.h"
#include "AutoSystemWindow/AutoFollowPage/AutoFollowPage.h"
#include "AutoSystemWindow/AutoFollowPage/AutoFollowPageUser.h"
/*ufdev new bot system2026*/
#include "AutoBotWindow/AutoBotWindow.h"
/////////////////////////////////////////////////////////////////////////////

/*dmk14 slot event*/
#include "SlotCountMsg.h"

/* 4-23-23 Emoji System - ufdev */
#include "BasicEmojiButton.h"
#include "UILeftLowerGroup.h"

#include "AutomaticPotionWindow.h"

/*PartySearch - Added By Bubu*/
#include "PartySearch/PartyFinderIcon.h"

#include "PartySearch/PartyFinderWindow.h"
#include "PartySearch/PartyRequestModalWindow.h"
/*multi-gate system*/
#include "./MultiMapMoveDisplay.h"


/* Boss View ufdev */
#include "BossView/BossDetailsWindow.h"
#include "BossView/BossViewerButton.h"
/*ufdev afk zone*/
#include "./AFKTimer.h"
#include "GachaSystem/GachaWindow.h"
#include "GachaSystem/GachaButton.h"
#ifdef _DEBUG
#define new DEBUG_NEW
#endif

/////////////////////////////////////////////////////////////////////////////
// LG-7 AutoSystemWindow
void CInnerInterface::SetAutoSystemWindowOpen()
	{
	if (m_pAutoSystemWindow)	ShowGroupFocus(AUTOSYSTEM_WINDOW);
	}

void CInnerInterface::SetAutoSystemWindowClose()
{
	if (m_pAutoSystemWindow)
	{
		HideGroup(AUTOSYSTEM_WINDOW);
		SetDefaultPosInterface(AUTOSYSTEM_WINDOW);
	}
}

/*ufdev new bot system2026*/
void CInnerInterface::SetAutoBotWindowOpen()
{
	if ( m_pAutoBotWindow )	ShowGroupFocus( AUTOBOT_WINDOW );
}

void CInnerInterface::SetAutoBotWindowClose()
{
	if ( m_pAutoBotWindow )
	{
		HideGroup( AUTOBOT_WINDOW );
		SetDefaultPosInterface( AUTOBOT_WINDOW );
	}
}
/////////////////////////////////////////////////////////////////////////////
/////////////////////////////////////////////////////////////////////////////
// LG-7 CWRanking
/*8-29-23, War Ranking System reworked - ufdev*/
void CInnerInterface::SetCWRankingDisplayOpen(BOOL bOpen)
{
	if (m_pCWRankingDisplay)
	{
		if (bOpen && RANPARAM::bCWRanking)
		{
			ShowGroupFocus(CW_RANKING_DISPLAY);
		}
		else
		{
			HideGroup(CW_RANKING_DISPLAY);
			m_pCWRankingDisplay->ResetAll();
		}
	}
}
/////////////////////////////////////////////////////////////////////////////

/////////////////////////////////////////////////////////////////////////////
// LG-7 GlobalRanking
void CInnerInterface::SetGlobalRankingWindowOpen(BOOL bOpen)
{
	if (m_pGlobalRankingWindow)
	{
		if (bOpen)
		{
			GLCharacter* pCharacter = GLGaeaClient::GetInstance().GetCharacter();
			if (pCharacter)
				pCharacter->ReqGlobalRanking();

			ShowGroupFocus(GLOBAL_RANKING_WINDOW);
			//HideGroup(GLOBAL_RANKING_BUTTON);
		}
		else
		{
			m_pGlobalRankingWindow->RESET();
			HideGroup(GLOBAL_RANKING_WINDOW);
			//ShowGroupBottom(GLOBAL_RANKING_BUTTON);
		}
	}
}


/////////////////////////////////////////////////////////////////////////////

/////////////////////////////////////////////////////////////////////////////
// LG-7 CharView
void CInnerInterface::SetCharViewWindowOpen(BOOL bOpen)
{
	if (m_pCharViewWindow)
	{
		if (bOpen) ShowGroupFocus(CHAR_VIEW_WINDOW);
		else
		{
			m_pCharViewWindow->RESET();
			HideGroup(CHAR_VIEW_WINDOW);
		}
	}
}
/////////////////////////////////////////////////////////////////////////////

/////////////////////////////////////////////////////////////////////////////
// LG-7 FreePK
void CInnerInterface::SetFreePKRankingDisplayOpen(BOOL bOpen)
{
	if (m_pFreePKRankingDisplay)
	{
		if (bOpen)
		{
			ShowGroupFocus(FREE_PK_RANKING_DISPLAY);
		}
		else
		{
			HideGroup(FREE_PK_RANKING_DISPLAY);
		}
	}
}
/////////////////////////////////////////////////////////////////////////////

void CInnerInterface::WAITSERVER_DIALOGUE_OPEN ( const CString& strMessage, const int nAction, const float fTimer )
{
	if ( IsVisibleGroup ( WAITSERVER_DISPLAY ) ) return ;

	ShowGroupFocus ( WAITSERVER_DISPLAY );
	m_pWaitServerDisplay->SetDisplayMessage ( strMessage, nAction, fTimer );
}

void CInnerInterface::WAITSERVER_DIALOGUE_CLOSE ()
{
	HideGroup ( WAITSERVER_DISPLAY );
}

void CInnerInterface::SetMiniMapInfo ( GLMapAxisInfo &sInfo, CString strMapName )
{
	if ( m_pMiniMap && m_pLargeMapWindow )
	{
		m_pMiniMap->SetMapAxisInfo ( sInfo, strMapName );
		m_pLargeMapWindow->SetMapAxisInfo ( sInfo, strMapName );
	}
}

const char* CInnerInterface::MakeString ( const char* szFormat, ... )
{
	const int MAX_STRLENGTH = 256;

	va_list argList;
	static	char szBuffer[MAX_STRLENGTH];

	va_start(argList, szFormat);
	StringCbVPrintf(szBuffer, MAX_STRLENGTH, szFormat, argList);
	va_end(argList);

	return szBuffer;
}

void CInnerInterface::CloseAllWindow ()
{	
	CUIFocusContainer::UICONTROL_FOCUSLIST list = GetFocusList ()->GetFocusList ();
	CUIFocusContainer::UICONTROL_FOCUSLIST_CITER citer = list.begin ();
	CUIFocusContainer::UICONTROL_FOCUSLIST_CITER citer_end = list.end ();
	for ( ; citer != citer_end; ++citer )
	{
		UIGUID cID = citer->cID;

		if ( !IsVisibleGroup ( cID ) ) continue;

		if ( cID == INVENTORY_WINDOW || cID == MARKET_WINDOW ||
			cID == STORAGE_WINDOW || cID == CLUB_STORAGE_WINDOW )
		{
			SetMarketWindowClose ();
			SetStorageWindowClose ();
			SetClubStorageWindowClose ();
		}
		else if ( cID == TRADEINVENTORY_WINDOW )
		{
			if ( IsVisibleGroup ( TRADE_WINDOW ) ) SetTradeWindowCloseReq ();
			else if ( IsVisibleGroup ( PRIVATE_MARKET_WINDOW ) ) SetPrivateMarketClose ();
		}
		else if ( cID == TRADE_WINDOW )
		{							
			SetTradeWindowCloseReq ();
		}
		else if ( cID == MINIPARTY_WINDOW )
		{
			ShowGroupBottom ( MINIPARTY_OPEN );

//			#ifdef CH_PARAM // ???? ?????????? ????
//				UpdatePotionTrayPosition();
//			#endif
		}
		/////////////////////////////////////////////////////////////////////////////
		// LG-7 AutoSystemWindow
		else if(cID == AUTOSYSTEM_WINDOW)
		{
			SetAutoSystemWindowClose();
		}
		/*ufdev new bot system2026*/
		else if ( cID == AUTOBOT_WINDOW )
		{
			SetAutoBotWindowClose();
		}
		/////////////////////////////////////////////////////////////////////////////
		else if ( cID == PRIVATE_MARKET_WINDOW )
		{
			SetPrivateMarketClose ();
		}
		else if( cID == ITEM_REBUILD_WINDOW || cID == REBUILDINVENTORY_WINDOW )	// ITEMREBUILD_MARK
		{
			CloseItemRebuildWindow();
		}
		else if( cID == ITEM_GARBAGE_WINDOW || cID == GARBAGEINVENTORY_WINDOW )	// ??????
		{
			CloseItemGarbageWindow();
		}
		else if( cID == PARTYFINDER_WINDOW )	/*PartySearch - Added By Bubu*/
		{
			ClosePartyFinderWindow();
		}
		else if( cID == ITEM_MIX_WINDOW || cID == ITEM_MIX_INVEN_WINDOW )	// ?????? ???
		{
			CloseItemMixWindow();
		}
		/*item transfer card, Juver, 2018/01/18 */
		else if( cID == ITEM_TRANSFER_WINDOW || cID == ITEM_TRANSFER_INVEN_WINDOW )
		{
			CloseItemTransferWindow();
		}
		// ??????? ?????? ???????? ?????? ???????? ??????.
		if ( cID != BASIC_CHAT_BOX && cID != BASIC_INFO_VIEW)
		{
#if defined(VN_PARAM) //vietnamtest%%%
			if( cID != VNGAINSYS_GAUGE_WINDOW )
#endif
			HideGroup ( citer->cID );
		}
	}
	
	/*item link, Juver, 2017/07/31 */
	if( IsVisibleGroup( INFO_DISPLAY_ITEM_LINK ) )
	{
		CLEAR_INFO_ITEM_LINK ();
	}

	m_bPartyStateBack = FALSE;
}

void	CInnerInterface::SetPtoPWindowOpen ( PGLCHARCLIENT pCharClient, DWORD dwGaeaID, GLCLUB & sClub )
{
	GASSERT( pCharClient );

	D3DXVECTOR3 *pPos = GLGaeaClient::GetInstance().FindCharPos( pCharClient->GetName() );
	if ( pPos )
	{
		D3DXVECTOR3 vPos = *pPos;
		vPos.y += pCharClient->GetBodyHeight();

		D3DXVECTOR3 vScreen = DxViewPort::GetInstance().ComputeVec3Project ( &vPos, NULL );

		const UIRECT& rcOriginPos = GetPtoPWindow ()->GetGlobalPos ();
		int nPosX = (int)( vScreen.x - ( rcOriginPos.sizeX * 0.5f ));
		int nPosY = (int)( vScreen.y - rcOriginPos.sizeY );
		
		GetPtoPWindow ()->SetPtoPMenu ( pCharClient, dwGaeaID, sClub );	
		GetPtoPWindow ()->SetGlobalPos ( D3DXVECTOR2( float(nPosX), float(nPosY) ) );
		ShowGroupFocus ( PTOPMENU_WINDOW );
	}
}

void CInnerInterface::SetTradeWindowOpen ( CString szPlayerName, DWORD dwTargetID )
{
	ClientTradeTrace::Scope traceScope("CInnerInterface::SetTradeWindowOpen");
	if ( IsVisibleGroup ( TRADE_WINDOW ) ) return ;

	ClientTradeTrace::ArmDetail();
	GetTradeWindow ()->SetTradeInfo ( szPlayerName, dwTargetID );
	CloseAllWindow ();	

	const long lResolution = GetResolution ();
	WORD X_RES = HIWORD ( lResolution );
	WORD Y_RES = LOWORD ( lResolution );

	{
		const UIRECT& rcTradeWindow = GetTradeWindow()->GetGlobalPos ();

		D3DXVECTOR2 vPos;
		vPos.x = ((X_RES) / 2.0f) - rcTradeWindow.sizeX;
		vPos.y = (Y_RES - rcTradeWindow.sizeY) / 2.0f;
		GetTradeWindow()->SetGlobalPos ( vPos );
	}

	{
		const UIRECT& rcTradeInventoryWindow = GetTradeInventoryWindow()->GetGlobalPos ();

		D3DXVECTOR2 vPos;
		vPos.x = (X_RES) / 2.0f;
		vPos.y = (Y_RES - rcTradeInventoryWindow.sizeY) / 2.0f;
		GetTradeInventoryWindow()->SetGlobalPos ( vPos );
	}

	ShowGroupFocus ( TRADE_WINDOW );
	ShowGroupFocus ( TRADEINVENTORY_WINDOW );
}

void CInnerInterface::SetDamage ( D3DXVECTOR3 vPos, int nDamage, DWORD dwDamageFlag, BOOL bAttack )
{
	//	????? ?????? ???????? ?????? ????? ?????? ????.
	//
	const CLIPVOLUME &CV = DxViewPort::GetInstance().GetClipVolume();
	BOOL bOK = COLLISION::IsCollisionVolume(CV,vPos,vPos);
	if ( !bOK )				return;
	
	//	?????? ???????? ???????? ???????? ????????? ????.
	//
	PLANDMANCLIENT pLandClient = GLGaeaClient::GetInstance().GetActiveMap();
	GASSERT(pLandClient&&"GLGaeaClient::GetInstance().GetActiveMap()");
	if ( !pLandClient )		return;

	DxLandMan *pLandMan = pLandClient->GetLandMan();
	GASSERT(pLandMan&&"pLandClient->GetLandMan()");
	if ( !pLandMan )		return;

	D3DXVECTOR3 vPoint1 = DxViewPort::GetInstance().GetFromPt();
	D3DXVECTOR3 vPoint2 = vPos;
	D3DXVECTOR3 vCollision;
	BOOL bCollision(FALSE);
	LPDXFRAME pDxFrame;
	pLandMan->IsCollision( vPoint1, vPoint2, vCollision, bCollision, pDxFrame, TRUE );
	if ( bCollision )		return;


	D3DXVECTOR3 vScreen = DxViewPort::GetInstance().ComputeVec3Project ( &vPos, NULL );
	const UIRECT& rcOriginPos = m_pDamageDisplayMan->GetGlobalPos ();

	//	Note : ?????? ?????? ???????? ????????.
	//	20 ?????? ?????? ????
    int nPosX = (int)( vScreen.x - ( rcOriginPos.sizeX * 0.5f ));
	int nPosY = (int)( vScreen.y - rcOriginPos.sizeY );

	static const int nMAXINTERVAL = 20;
	static const int nBASE = int(nMAXINTERVAL / 2);

	int xInterval = rand()%nMAXINTERVAL - nBASE;
	int yInterval = rand()%nMAXINTERVAL - nBASE;
	nPosX += xInterval;
	nPosY += yInterval;

	long lResolution = CUIMan::GetResolution ();
	WORD X_RES = HIWORD(lResolution);
	WORD Y_RES = LOWORD(lResolution);
	if ( ( nPosX < 0.0f ) || ( nPosY < 0.0f )  || 
		( float(X_RES) < nPosX )  || ( float(Y_RES) < nPosY ) )
	{
		return ;
	}

	if ( !RANPARAM::bHideDamageDisplay ) m_pDamageDisplayMan->SetDamage ( nPosX, nPosY, nDamage, dwDamageFlag, bAttack );
}

void CInnerInterface::SetTargetInfo ( STARGETID sTargetID )
{
	CString strName;
	D3DCOLOR dwColor = NS_UITEXTCOLOR::DEFAULT;
	GLDWDATA sHP; //original gldwdata
	
	PGLCROWCLIENT pCrow = GLGaeaClient::GetInstance().GetActiveMap()->GetCrow ( sTargetID.dwID );
	
	GLCOPY *pCOPY = GLGaeaClient::GetInstance().GetCopyActor ( sTargetID );
	if ( !pCOPY ) return;

	strName = pCOPY->GetName();
	sHP = pCOPY->GetHp();
	//Fix FPS Drop for Summon
	if ( pCOPY->GetCrow() == CROW_SUMMON )
	{
		dwColor = GLGaeaClient::GetInstance().GetMobNameColor ( sTargetID.dwID );
	}
	else if ( pCOPY->GetCrow() == CROW_MOB )
	{
		dwColor = GLGaeaClient::GetInstance().GetMobNameColor ( sTargetID.dwID );
		int fPercent2 =  (float(sHP.dwNow) / float(sHP.dwMax)) * 100;
///		if ( m_pCrowTargetInfo )	m_pCrowTargetInfo->SetTargetInfo ( sHP.dwNow, sHP.dwMax, fPercent2, pCrow->GETLEVEL(), strName, sTargetID );
//		ShowGroupBottom ( CROW_TARGET_INFO );
	}	
	else if ( pCOPY->GetCrow () == CROW_PC )
	{
//		HideGroup ( CROW_TARGET_INFO );
		bool bBRIGHTEVENT   = GLGaeaClient::GetInstance().IsBRIGHTEVENT();
		bool bSCHOOL_FREEPK = GLGaeaClient::GetInstance().IsSchoolFreePk();
		bool bPVPMap = false; /*pvp tyranny, Juver, 2017/08/25 */
	
		PLANDMANCLIENT pLand = GLGaeaClient::GetInstance().GetActiveMap();
		if ( pLand )
		{
			/*pvp tyranny, Juver, 2017/08/25 */
			/*school wars, Juver, 2018/01/19 */
			/*pvp capture the flag, Juver, 2018/01/31 */
			bPVPMap = ( pLand->m_bClubBattle ||  pLand->m_bClubDeathMatch || 
				pLand->m_bPVPTyrannyMap || pLand->m_bPVPSchoolWarsMap || pLand->m_bPVPCaptureTheFlagMap ||
				pLand->m_bPVPEmperiumMap /*ufdev emperium 22-07-69*/ );
		}

		//	???? ??? PK?? ??????, ???? ???????? ??????.
		if ( !GLGaeaClient::GetInstance().GetCharacter()->ISCONFRONT_TAR ( sTargetID ) &&
			!GLGaeaClient::GetInstance().GetCharacter()->IS_PLAYHOSTILE ( pCOPY->GetCharID() ) )
		{
			/*pvp tyranny, Juver, 2017/08/25 */
			if ( !(bBRIGHTEVENT || bSCHOOL_FREEPK || bPVPMap) )
			{
				sHP.TO_FULL ();
			}
		}

		//	??? ?? (PK_COLOR)
		PGLCHARCLIENT pCHAR = GLGaeaClient::GetInstance().GetChar ( sTargetID.dwID );
		if ( !pCHAR ) return ;

		dwColor = pCHAR->GET_PK_COLOR ();
		CString strLevel, strCombine, strParty, strGuild, strPartyJoined, strPartyM, strPartyNew, strPartyMember;
		//strHp.Format ( "%d", pCHAR->GetHp());
		//strReborn.Format ( "%d", pCHAR->GetReborn());
		strCombine.Format("%s",COMMENT::CHARCLASS[CharClassToIndex(pCHAR->GetClass())].c_str());
		strPartyJoined = (ID2GAMEWORD("TARGET_INFORMATION_TEXT",4));
		strPartyMember = (ID2GAMEWORD("TARGET_INFORMATION_TEXT",5));
		strPartyM = (ID2GAMEWORD("TARGET_INFORMATION_TEXT",6));
		//strGuildMaster = "GuildMaster";
		if(pCHAR->IsPartyMem() == true){
		strParty.Format ( "%s", strPartyJoined );
		}else{
		strParty.Format (ID2GAMEWORD("TARGET_INFORMATION_TEXT",2));
		}
		if(pCHAR->IsPartyMaster() == true){
		strPartyNew.Format ( "%s", strPartyM );
		}else if(pCHAR->IsPartyMem() == true){
			strPartyNew.Format ( "%s",strPartyMember );
		}
		if(pCHAR->GetClubName() != ""){
		strGuild.Format ( "%s", pCHAR->GetClubName());
		}else{
			strGuild.Format (ID2GAMEWORD("TARGET_INFORMATION_TEXT",0));
		}
		int fPercent3 =  (float(sHP.dwNow) / float(sHP.dwMax)) * 100;
//		if ( m_pCrowTargetInfoPlayer ) m_pCrowTargetInfoPlayer->SetTargetInfo ( sHP.dwNow, sHP.dwMax, fPercent3,pCHAR->GetSchool(), strCombine, pCHAR->GetLevel(), strPartyMember, strPartyM, strPartyNew, strPartyJoined, strParty, strGuild, strName , sTargetID );
//		ShowGroupBottom ( CROW_TARGET_INFO_PLAYER );
	}

	float fPercent = sHP.dwMax ? float(sHP.dwNow) / float(sHP.dwMax) : 0.0f;
	// EMP capture progress uses accumulated damage, rather than the tower's HP.
	if ( pCOPY->GetCrow() == CROW_MOB )
	{
		PLANDMANCLIENT pLand = GLGaeaClient::GetInstance().GetActiveMap();
		PGLCROWCLIENT pTower = pLand ? pLand->GetCrow( sTargetID.dwID ) : NULL;
		if ( pTower && pTower->m_pCrowData &&
			pTower->m_pCrowData->m_emNPCType == EMNPC_TYPE_EMPERIUM )
		{
			float fDamage = pTower->m_fEmperiumDamage;
			if ( !(fDamage >= 0.0f) ) fDamage = 0.0f;
			if ( fDamage > 100.0f ) fDamage = 100.0f;
			fPercent = fDamage / 100.0f;
			CString strProgress;
			strProgress.Format( "%s [EMP %.0f / 100%%]", strName.GetString(), floor(fDamage) );
			strName = strProgress;
		}
	}
	if ( m_pTargetInfoDisplay ) m_pTargetInfoDisplay->SetTargetInfo ( fPercent, strName, dwColor );

	//	NOTE
	//		?????? ????
	{
		// Note : ??????? ???????
		D3DXVECTOR3 vPos = pCOPY->GetPosBodyHeight();
		D3DXVECTOR3 vScreen = DxViewPort::GetInstance().ComputeVec3Project ( &vPos, NULL );	

		const UIRECT& rcOriginPos = m_pTargetInfoDisplay->GetGlobalPos ();
		int nPosX = (int)( floor(vScreen.x - ( rcOriginPos.sizeX * 0.5f )));
		int nPosY = (int)( vScreen.y - rcOriginPos.sizeY );
		if ( m_pTargetInfoDisplay )
		{
			//if ( abs ( rcOriginPos.left - nPosX ) > 1 || abs ( rcOriginPos.top - nPosY ) > 1 )
				m_pTargetInfoDisplay->SetGlobalPos ( D3DXVECTOR2 ( float ( nPosX ), float ( nPosY ) ) );
		}
		
		if ( m_pTargetInfoDisplay )
		{
			const UIRECT& rcOriginPos = m_pTargetInfoDisplay->GetGlobalPos ();
			nPosX = (int)( floor(vScreen.x - ( rcOriginPos.sizeX * 0.5f )));
			nPosY = (int)( vScreen.y - rcOriginPos.sizeY );
			m_pTargetInfoDisplay->SetGlobalPos ( D3DXVECTOR2 ( float ( nPosX ), float ( nPosY ) ) );
		}

		ShowGroupBottom ( TARGETINFO_DISPLAY );

		//	?? ?? ???
		if ( m_pNameDisplayMan )	m_pNameDisplayMan->VisibleTargetInfoCtrl ( sTargetID.emCrow, sTargetID.dwID, FALSE );
	}
	
	{
		/*pvp tyranny, Juver, 2017/08/25 */
		if ( pCOPY->GetCrow() == CROW_MOB )
		{
			PLANDMANCLIENT plandclient = GLGaeaClient::GetInstance().GetActiveMap();
			if ( plandclient )
			{
				PGLCROWCLIENT _pcrow = plandclient->GetCrow ( sTargetID.dwID );
				if ( _pcrow && _pcrow->m_pCrowData && _pcrow->m_pCrowData->m_emNPCType == EMNPC_TYPE_EVENT_TOWER )
				{
					if ( m_pPVPTyrannyTowerProgress )
						m_pPVPTyrannyTowerProgress->UpdateInfo( _pcrow->m_wTyrannyOwner, _pcrow->m_fTyrannyDamage );

					D3DXVECTOR3 vPos = pCOPY->GetPosBodyHeight();
					D3DXVECTOR3 vScreen = DxViewPort::GetInstance().ComputeVec3Project ( &vPos, NULL );	

					const UIRECT& rcOriginPos = m_pPVPTyrannyTowerProgress->GetGlobalPos ();
					int nPosX = (int)( floor(vScreen.x - ( rcOriginPos.sizeX * 0.5f )));
					int nPosY = (int)( vScreen.y - rcOriginPos.sizeY );

					if ( m_pPVPTyrannyTowerProgress )
						m_pPVPTyrannyTowerProgress->SetGlobalPos ( D3DXVECTOR2 ( float ( nPosX ), float ( nPosY ) ) );

					ShowGroupBottom ( PVP_TYRANNY_TOWER_PROGRESS );
				}
			}
		}
	}	
}
void CInnerInterface::SetTargetInfoNpc ( STARGETID sTargetID ) //Target Info for NPC
{
	CString strName;
	D3DCOLOR dwColor = NS_UITEXTCOLOR::DEFAULT;
	GLDWDATA sHP; 
		PGLCROWCLIENT pCrow = GLGaeaClient::GetInstance().GetActiveMap()->GetCrow ( sTargetID.dwID );


	GLCOPY *pCOPY = GLGaeaClient::GetInstance().GetCopyActor ( sTargetID );
	if ( !pCOPY ) return;

	strName = pCOPY->GetName();
	sHP = pCOPY->GetHp();
	
	if ( pCOPY->GetCrow() == CROW_NPC )
	{
		dwColor = GLGaeaClient::GetInstance().GetMobNameColor ( sTargetID.dwID );
	}


	float fPercent = float(sHP.dwNow) / float(sHP.dwMax);
//	if ( m_pCrowTargetInfoNpc )	m_pCrowTargetInfoNpc->SetTargetInfo ( strName );
	
	{
		D3DXVECTOR3 vPos = pCOPY->GetPosBodyHeight();
		D3DXVECTOR3 vScreen = DxViewPort::GetInstance().ComputeVec3Project ( &vPos, NULL );	

//		ShowGroupBottom ( CROW_TARGET_INFO_NPC );

	}
}

void CInnerInterface::SetTargetInfoPlayer ( STARGETID sTargetID ) //Target Info for PC
{
	CString strName;
	D3DCOLOR dwColor = NS_UITEXTCOLOR::DEFAULT;
	GLDWDATA sHP; 

	PGLCHARCLIENT pCHAR = GLGaeaClient::GetInstance().GetChar ( sTargetID.dwID );
	CString strLevel, strCombine, strParty, strPartyJoined, strGuild, strPartyM, strPartyNew, strPartyMember;
	if( !pCHAR )		return;
	//strHp.Format ( "%d", pCHAR->GetHp());
	//strReborn.Format ( "%d", pCHAR->GetReborn());
	strCombine.Format("%s",COMMENT::CHARCLASS[CharClassToIndex(pCHAR->GetClass())].c_str());
	strPartyJoined = (ID2GAMEWORD("TARGET_INFORMATION_TEXT",4));//New Target Info for Party by JADev - Revised Development
		strPartyMember = (ID2GAMEWORD("TARGET_INFORMATION_TEXT",5));
		strPartyM = (ID2GAMEWORD("TARGET_INFORMATION_TEXT",6));
//		strGuildMaster = "GuildMaster";
		if(pCHAR->IsPartyMem() == true){
		strParty.Format ( "%s", strPartyJoined );
		}else{
		strParty.Format (ID2GAMEWORD("TARGET_INFORMATION_TEXT",2));
		}
		if(pCHAR->IsPartyMaster() == true){
		strPartyNew.Format ( "%s", strPartyM );
		}else if(pCHAR->IsPartyMem() == true){
			strPartyNew.Format ( "%s",strPartyMember );
		}
		if(pCHAR->GetClubName() != ""){
		strGuild.Format ( "%s", pCHAR->GetClubName());
		}else{
			strGuild.Format (ID2GAMEWORD("TARGET_INFORMATION_TEXT",0));
		}
	GLCOPY *pCOPY = GLGaeaClient::GetInstance().GetCopyActor ( sTargetID );
	if ( !pCOPY ) return;

	strName = pCOPY->GetName();
	sHP = pCOPY->GetHp();
	
	if ( pCOPY->GetCrow () == CROW_PC )
	{
		bool bBRIGHTEVENT   = GLGaeaClient::GetInstance().IsBRIGHTEVENT();
		bool bSCHOOL_FREEPK = GLGaeaClient::GetInstance().IsSchoolFreePk();
		bool bGuidBattleMap = false;
		bool bRoyalRumbleMap = false;
		bool bPVPMap = false;
	
		PLANDMANCLIENT pLand = GLGaeaClient::GetInstance().GetActiveMap();
		if ( pLand )
		{
			bPVPMap = ( pLand->m_bClubBattle ||  pLand->m_bClubDeathMatch || 
				pLand->m_bPVPTyrannyMap );
		}

		if ( !GLGaeaClient::GetInstance().GetCharacter()->ISCONFRONT_TAR ( sTargetID ) &&
			!GLGaeaClient::GetInstance().GetCharacter()->IS_PLAYHOSTILE ( pCOPY->GetCharID() ) )
		{
			if ( !(bBRIGHTEVENT || bSCHOOL_FREEPK || bPVPMap ) )
			{
				sHP.TO_FULL ();
			}
		}

		if ( !pCHAR ) return ;
		dwColor = pCHAR->GET_PK_COLOR ();
	}


	float fPercent = float(sHP.dwNow) / float(sHP.dwMax);
	int fPercent3 =  (float(sHP.dwNow) / float(sHP.dwMax)) * 100;
//	if ( m_pCrowTargetInfoPlayer ) m_pCrowTargetInfoPlayer->SetTargetInfo ( sHP.dwNow, sHP.dwMax, fPercent3,pCHAR->GetSchool(), strCombine, pCHAR->GetLevel(),strPartyMember, strPartyM, strPartyNew, strPartyJoined, strParty, strGuild, strName, sTargetID );
	//if ( m_pTargetInfoDisplayPlayer ) m_pTargetInfoDisplayPlayer->SetTargetInfoPlayer ( fPercent, strName, dwColor );

	//	NOTE
	//		??? ??
	{
		// Note : ???? ????
		D3DXVECTOR3 vPos = pCOPY->GetPosBodyHeight();
		D3DXVECTOR3 vScreen = DxViewPort::GetInstance().ComputeVec3Project ( &vPos, NULL );	

		
//		ShowGroupBottom ( CROW_TARGET_INFO_PLAYER );

		//	?? ?? ???
	}
}
void CInnerInterface::SetTargetInfoCrow ( STARGETID sTargetID ) //Crow Dispaly Info for Mobs
{
	CString strName;
	GLDWDATA sHP;

	bool bOk(FALSE);
	GLCOPY *pCOPY = GLGaeaClient::GetInstance().GetCopyActor ( sTargetID );
	if ( !pCOPY ) return;

	strName = pCOPY->GetName();
	sHP = pCOPY->GetHp();

	if ( pCOPY->GetCrow() == CROW_MOB /*|| pCOPY->GetCrow() == CROW_SUMMON */|| pCOPY->GetCrow() == CROW_NPC )
	{
		PGLCROWCLIENT pCrow = GLGaeaClient::GetInstance().GetActiveMap()->GetCrow ( sTargetID.dwID );
		if ( !pCrow ) return;
		
		int fPercent2 =  (float(sHP.dwNow) / float(sHP.dwMax)) * 100;
//		if ( m_pCrowTargetInfo )	m_pCrowTargetInfo->SetTargetInfo ( sHP.dwNow, sHP.dwMax, fPercent2, pCrow->GETLEVEL(), strName, sTargetID );

		bOk = TRUE;
	}
//	if ( bOk ) ShowGroupTop ( CROW_TARGET_INFO );
	
}
void CInnerInterface::SetTargetInfoCrowNpc ( STARGETID sTargetID ) //Crow Dispaly Info for Npc
{
	CString strName;

	bool bOk(FALSE);
	GLCOPY *pCOPY = GLGaeaClient::GetInstance().GetCopyActor ( sTargetID );
	if ( !pCOPY ) return;

	strName = pCOPY->GetName();

	if ( pCOPY->GetCrow() == CROW_MOB /*|| pCOPY->GetCrow() == CROW_SUMMON */|| pCOPY->GetCrow() == CROW_NPC )
	{
		PGLCROWCLIENT pCrow = GLGaeaClient::GetInstance().GetActiveMap()->GetCrow ( sTargetID.dwID );
		if ( !pCrow ) return;
		
//		if ( m_pCrowTargetInfoNpc )	m_pCrowTargetInfoNpc->SetTargetInfo ( strName );

		bOk = TRUE;
	}

//	if ( bOk ) ShowGroupTop ( CROW_TARGET_INFO_NPC );
}
void CInnerInterface::SetTargetInfoCrowPlayer ( STARGETID sTargetID ) //Crow Dispaly Info for PC
{
	CString strName;
	GLDWDATA sHP; 
	PGLCHARCLIENT pCHAR = GLGaeaClient::GetInstance().GetChar ( sTargetID.dwID );
	CString strLevel, strCombine, strPartyJoined, strParty, strGuild, strPartyM, strPartyNew,strPartyMember;
	strLevel.Format ( "%d", pCHAR->GetLevel());
	//strHp.format ( "%d", pCHAR->GetHp());
	strCombine.Format("%s",COMMENT::CHARCLASS[CharClassToIndex(pCHAR->GetClass())].c_str());
	strPartyJoined = (ID2GAMEWORD("TARGET_INFORMATION_TEXT",4));
	strPartyMember = (ID2GAMEWORD("TARGET_INFORMATION_TEXT",5));
		strPartyM = (ID2GAMEWORD("TARGET_INFORMATION_TEXT",6));
//		strGuildMaster = "GuildMaster";
		if(pCHAR->IsPartyMem() == true){
		strParty.Format ( "%s", strPartyJoined );
		}else{
		strParty.Format (ID2GAMEWORD("TARGET_INFORMATION_TEXT",2));
		}
		if(pCHAR->IsPartyMaster() == true){
		strPartyNew.Format ( "%s", strPartyM );
		}else if(pCHAR->IsPartyMem() == true){
			strPartyNew.Format ( "%s",strPartyMember );
		}
		if(pCHAR->GetClubName() != ""){
		strGuild.Format ( "%s", pCHAR->GetClubName());
		}else{
			strGuild.Format (ID2GAMEWORD("TARGET_INFORMATION_TEXT",0));
		}

	bool bOk(FALSE);
	GLCOPY *pCOPY = GLGaeaClient::GetInstance().GetCopyActor ( sTargetID );
	if ( !pCOPY ) return;

	strName = pCOPY->GetName();
	sHP = pCOPY->GetHp();

	if ( pCOPY->GetCrow() == CROW_PC )
	{
		//dwColor = pCHAR->GET_PK_COLOR ();
		int fPercent3 =  (float(sHP.dwNow) / float(sHP.dwMax) * 100);
		PGLCROWCLIENT pCrow = GLGaeaClient::GetInstance().GetActiveMap()->GetCrow ( sTargetID.dwID );
		if ( !pCrow ) return;
	int fPercent =  (float(sHP.dwNow) / float(sHP.dwMax)) * 100;		
//	if ( m_pCrowTargetInfoPlayer ) m_pCrowTargetInfoPlayer->SetTargetInfo ( sHP.dwNow, sHP.dwMax, fPercent3,pCHAR->GetSchool(), strCombine, pCHAR->GetLevel(),strPartyMember, strPartyM, strPartyNew, strPartyJoined, strParty, strGuild, strName, sTargetID );

		bOk = TRUE;
	}

//	if ( bOk ) ShowGroupTop ( CROW_TARGET_INFO_PLAYER );
}


void CInnerInterface::SetMarketWindowOpen ( SNATIVEID sNativeID )
{
	if ( m_pMarketWindow )
	{
		m_pMarketWindow->InitMarket ( sNativeID );
		ShowGroupFocus ( MARKET_WINDOW );
	}
}

void CInnerInterface::SetStorageWindowOpen ( DWORD dwNPCID = 0 )
{
	if ( m_pStorageWindow )
	{
		m_pStorageWindow->InitStorage ( dwNPCID );
		ShowGroupFocus ( STORAGE_WINDOW );
	}
}

void CInnerInterface::SetBusWindowOpen ( const DWORD dwGaeaID, SNpcTalk* pNpcTalk )
{
	if ( m_pBusWindow )
	{
		if ( !m_pBusWindow->SetBusData ( dwGaeaID, pNpcTalk ) )
		{
			return ;
		}

		ShowGroupFocus ( BUS_WINDOW, true );
	}
}

void CInnerInterface::SetDialogueWindowOpen ( STARGETID sCrowID, GLCHARLOGIC* pCHAR )
{
	if ( m_pDialogueWindow )
	{
		//	TO DO :
		//		?????? ???? ???????, ?? ?????? ?????? ????.
		//		?????, ???? ?????? ???????????? ??????,		
		//		?????? ???????????? ???????? ???????? ????????????.

		//	NOTE :
		//		sCrowID?? '????'????, '???? NPC'???? ?????? ?? ????.
		if ( !m_pDialogueWindow->SetDialogueData ( sCrowID, pCHAR ) )
		{
//			GASSERT ( 0 && "????! npc???? ???? ????!" );
			return;
		}
		ShowGroupFocus ( DIALOGUE_WINDOW );
	}
}

BOOL CInnerInterface::PrintMsgText ( D3DCOLOR dwColor, const char* szFormat, ... )
{	
	const int MAX_STRLENGTH = 512;

	va_list argList;
	char szBuffer[MAX_STRLENGTH];

	va_start(argList, szFormat);
	StringCbVPrintf(szBuffer, MAX_STRLENGTH, szFormat, argList);
	va_end(argList);

	if ( GetChat() )
	{
		 /*item link, Juver, 2017/07/31 */
		GetChat()->AddStringToSystemMessage ( szBuffer, dwColor, NULL );

		return TRUE;
	}
	else
	{
		return FALSE;
	}
}

BOOL CInnerInterface::PrintConsoleText ( const char* szFormat, ... )
{
	const int MAX_STRLENGTH = 512;

	va_list argList;
	char szBuffer[MAX_STRLENGTH];

	va_start(argList, szFormat);
	StringCbVPrintf(szBuffer, MAX_STRLENGTH, szFormat, argList);
	va_end(argList);

	if ( GetChat() )
	{
		 /*item link, Juver, 2017/07/31 */
		GetChat()->AddStringToChatEx ( szBuffer, CHAT_SYSTEM, NULL );
		GMConsole::AppendConsole(szBuffer);

		return TRUE;
	}
	else
	{
		return FALSE;
	}
}


BOOL CInnerInterface::PrintMsgTextDlg ( D3DCOLOR dwColor, const char* szFormat, ... )
{	
	const int MAX_STRLENGTH = 512;

	va_list argList;
	char szBuffer[MAX_STRLENGTH];

	va_start(argList, szFormat);
	StringCbVPrintf(szBuffer, MAX_STRLENGTH, szFormat, argList);
	va_end(argList);

	if ( GetChat() )
	{
		/*item link, Juver, 2017/07/31 */
		GetChat()->AddStringToSystemMessage ( szBuffer, dwColor, NULL ); 

		m_pSystemMessageWindow->SetSystemMessage ( szBuffer, dwColor );
		return TRUE;
	}
	else
	{
		return FALSE;
	}
}

BOOL CInnerInterface::PrintConsoleTextDlg ( const char* szFormat, ... )
{
	const int MAX_STRLENGTH = 512;

	va_list argList;
	char szBuffer[MAX_STRLENGTH];

	va_start(argList, szFormat);
	StringCbVPrintf(szBuffer, MAX_STRLENGTH, szFormat, argList);
	va_end(argList);

	if ( GetChat() )
	{
		/*item link, Juver, 2017/07/31 */
		GetChat()->AddStringToChatEx ( szBuffer, CHAT_SYSTEM, NULL );
		GMConsole::AppendConsole(szBuffer);

		m_pSystemMessageWindow->SetSystemMessage ( szBuffer, NS_UITEXTCOLOR::HOTPINK );
		return TRUE;
	}
	else
	{
		return FALSE;
	}
}

BOOL CInnerInterface::PrintMsgDlg ( D3DCOLOR dwColor, const char* szFormat, ... )
{
	GASSERT( szFormat );

	const int MAX_STRLENGTH = 512;

	va_list argList;
	char szBuffer[MAX_STRLENGTH];

	va_start(argList, szFormat);
	StringCbVPrintf(szBuffer, MAX_STRLENGTH, szFormat, argList);
	va_end(argList);

	GASSERT( m_pSystemMessageWindow );
	if( m_pSystemMessageWindow )
	{
		m_pSystemMessageWindow->SetSystemMessage( szBuffer, dwColor );
		return TRUE;
	}
	else return FALSE;
}

void CInnerInterface::SetTradeWindowClose ()
{
	ClientTradeTrace::Scope traceScope("CInnerInterface::SetTradeWindowClose");
	HideGroup ( TRADE_WINDOW );
	HideGroup ( TRADEINVENTORY_WINDOW );
}

void	CInnerInterface::SetTradeWindowCloseReq ()
{
	ClientTradeTrace::Scope traceScope("CInnerInterface::SetTradeWindowCloseReq");
	//	???? ???? ???
	//
	GLMSG::SNET_TRADE_CANCEL NetMsg;
	NETSEND ( (NET_MSG_GENERIC*) &NetMsg );
}

void	CInnerInterface::SetFightBegin ( const int nIndex )
{
	GetConftDisplayMan()->SetFightBegin ( nIndex );
	ShowGroupTop ( CONFT_DISPLAY_MAN );
}

void	CInnerInterface::SetFightEnd ( const int nResult )
{
	GetConftDisplayMan()->SetFightEnd ( nResult );
	ShowGroupTop ( CONFT_DISPLAY_MAN );
}

void	CInnerInterface::SetStorageWindowClose ()
{
	HideGroup ( STORAGE_WINDOW );
	HideGroup ( INVENTORY_WINDOW );
}

void	CInnerInterface::SetClubStorageWindowOpen ()
{
	if ( m_pClubStorageWindow )
	{
		m_pClubStorageWindow->InitStorage ();
		ShowGroupFocus ( CLUB_STORAGE_WINDOW );
	}
}

void	CInnerInterface::SetClubStorageWindowClose ()
{
	HideGroup ( CLUB_STORAGE_WINDOW );
	HideGroup ( INVENTORY_WINDOW );
}

void	CInnerInterface::SetMarketWindowClose ()
{
	HideGroup ( MARKET_WINDOW );
	HideGroup ( INVENTORY_WINDOW );
}

void CInnerInterface::CLEAR_TEXT ()
{
	/*item link, Juver, 2017/07/31 */
	if ( m_bITEM_INFO_ITEM_LINK_DISPLAY_MODE )
	{
		m_pInfoDisplayItemLink->ClearText ();
	}
	else if ( m_bITEM_INFO_EX_DISPLAY_MODE )
	{
		m_pInfoDisplayEx->ClearText ();
	}
	else if ( m_bITEM_INFO_EX_EX_DISPLAY_MODE )
	{
		m_pInfoDisplayExEx->ClearText ();
	}
	else
	{
		m_pInfoDisplay->ClearText ();	
	}
}

void CInnerInterface::RESET_INFO ()
{
    NS_SKILLINFO::RESET ();
	NS_ITEMINFO::RESET ();
	m_strGeneralInfoBack.Empty ();

	if( m_pInfoDisplay ) 
		m_pInfoDisplay->ClearText ();
	//Read Info
	m_sItemInfoTemp = SITEMCUSTOM();
}

/*item link, Juver, 2017/07/31 */
void CInnerInterface::RESET_INFO_ITEM_LINK ()
{
	NS_ITEMINFO::RESET ();
	m_strGeneralInfoBack.Empty ();

	if( m_pInfoDisplayItemLink ) 
		m_pInfoDisplayItemLink->ClearText ();

	//m_sItemInfoTemp = SITEMCUSTOM();
}

/*item link, Juver, 2017/07/31 */
void CInnerInterface::CLEAR_INFO_ITEM_LINK ()
{
	m_sItemInfoLinkTemp = SITEMCUSTOM();

	RESET_INFO_ITEM_LINK ();
	HideGroup( INFO_DISPLAY_ITEM_LINK );
}

/*item link, Juver, 2017/07/31 */
void CInnerInterface::SET_INFO_ITEM_LINK ( SITEMCUSTOM sITEM )
{
	m_sItemInfoLinkTemp = sITEM;
	RESET_INFO_ITEM_LINK ();
	SHOW_INFO_ITEM_LINK( m_sItemInfoLinkTemp );
}

void CInnerInterface::ADDTEXT_NOSPLIT ( const CString& strText, const D3DCOLOR& dwColor )
{
	/*item link, Juver, 2017/07/31 */
	if ( m_bITEM_INFO_ITEM_LINK_DISPLAY_MODE )
	{
		m_pInfoDisplayItemLink->AddTextNoSplit ( strText, dwColor );
	}
	else if ( m_bITEM_INFO_EX_DISPLAY_MODE )
	{
		m_pInfoDisplayEx->AddTextNoSplit ( strText, dwColor );
	}
	else if ( m_bITEM_INFO_EX_EX_DISPLAY_MODE )
	{
		m_pInfoDisplayExEx->AddTextNoSplit ( strText, dwColor );
	}
	else
	{
		m_pInfoDisplay->AddTextNoSplit ( strText, dwColor );
	}
}

void CInnerInterface::ADDTEXT_LONGESTLINE_SPLIT ( const CString& strText, const D3DCOLOR& dwColor )
{
	/*item link, Juver, 2017/07/31 */
	if ( m_bITEM_INFO_ITEM_LINK_DISPLAY_MODE )
	{
		m_pInfoDisplayItemLink->AddTextLongestLineSplit ( strText, dwColor );
	}
	else if ( m_bITEM_INFO_EX_DISPLAY_MODE )
	{
		m_pInfoDisplayEx->AddTextLongestLineSplit ( strText, dwColor );
	}
	else if ( m_bITEM_INFO_EX_EX_DISPLAY_MODE )
	{
		m_pInfoDisplayExEx->AddTextLongestLineSplit ( strText, dwColor );
	}
	else
	{
		m_pInfoDisplay->AddTextLongestLineSplit ( strText, dwColor );
	}
}


/*npc shop, Juver, 2017/07/26 */
/*product item, Juver, 2017/10/15 */
void CInnerInterface::SHOW_ITEM_INFO ( SITEMCUSTOM &sItemCustom, BOOL bShopOpen, BOOL bInMarket, BOOL bInPrivateMarket, WORD wPosX, WORD wPosY, SNATIVEID sNpcNativeID /* = SNATIVEID */,
	BOOL bNPCShop /*= FALSE*/, WORD wNPCShopType /*= 0*/, BOOL bInInventory /*= FALSE*/, BOOL bInCompoundResult/* = FALSE*/, BOOL bCompoundGenerateRandomOption/* = FALSE*/ ) 
{	
	if ( IsMouseInControl () ) return ;

	//	NOTE
	//		???? ?????? ?????? ????
	//		???? ?????? ???? ???????? ???? ?????? ??????????.
	if ( IsVisibleGroup ( INFO_DISPLAY ) ) return ;
	if ( m_etInfoType != ET_ITEM_INFO )
	{
		RESET_INFO ();
		m_etInfoType = ET_ITEM_INFO;
	}

	/*npc shop, Juver, 2017/07/26 */
	/*item link, Juver, 2017/07/31 */
	/*product item, Juver, 2017/10/15 */
	NS_ITEMINFO::LOAD ( sItemCustom, bShopOpen, bInMarket, bInPrivateMarket, FALSE, wPosX, wPosY, sNpcNativeID, 
	bNPCShop, wNPCShopType, FALSE, bInInventory, bInCompoundResult, bCompoundGenerateRandomOption ); 
	m_sItemInfoTemp = sItemCustom;	


	ShowGroupTop ( INFO_DISPLAY );

	m_bUSING_INFO_DISPLAY = true;
	m_bITEM_INFO_ITEM_LINK_DISPLAY_MODE = false; /*item link, Juver, 2017/07/31 */

	//	???? ???? ( ?????? ???? ???????? ???? ???????? ????? ?????? ???????? ???????? )
	BOOL bTRADE = IsVisibleGroup ( TRADE_WINDOW );

	 /*npc shop, Juver, 2017/07/26 */
	if ( bTRADE || bInMarket || bInPrivateMarket || bNPCShop )
	{
		for( int nSLOT = SLOT_HEADGEAR; nSLOT < SLOT_NSIZE_S_2; ++nSLOT )
		{			
			if ( GLGaeaClient::GetInstance().GetCharacter()->CHECKSLOT_ITEM ( sItemCustom.sNativeID, (EMSLOT) nSLOT ) )
			{
				SITEMCUSTOM sItemCustom = GLGaeaClient::GetInstance().GetCharacter()->GET_SLOT_ITEM ( (EMSLOT) nSLOT );
				if ( sItemCustom.sNativeID == NATIVEID_NULL () ) return ;

				m_bITEM_INFO_EX_DISPLAY_MODE = true;
				{
					//	ITEM ???? ????, ????? -1?? ???????? ????
					//
					 /*npc shop, Juver, 2017/07/26 */
					/*item link, Juver, 2017/07/31 */
					NS_ITEMINFO::LOAD ( sItemCustom, FALSE, FALSE, FALSE, TRUE, wPosX, wPosY, sNpcNativeID,
						FALSE, 0, FALSE );
				}
				m_bITEM_INFO_EX_DISPLAY_MODE = false;

				ShowGroupTop ( INFO_DISPLAY_EX );
			}
		}
	}

	/*
	SITEM*	pItem = GLItemMan::GetInstance().GetItem( sItemCustom.sNativeID );

	if ( DxInputDevice::GetInstance().GetKeyState ( DIK_LCONTROL ) & DXKEY_DOWNED )
	{
		if( strlen(pItem->sRandomOpt.szNAME) > 3 )
		{
			m_pInfoDisplayExEx->ClearText(); 
			m_bITEM_INFO_EX_EX_DISPLAY_MODE = true;
			NS_ITEMINFO::LOADRANDOMOPTION ( sItemCustom );
			m_bITEM_INFO_EX_EX_DISPLAY_MODE = false;
			ShowGroupTop ( INFO_DISPLAY_EX_EX );
		}
	}
	*/
}

/*item link, Juver, 2017/07/31 */
void CInnerInterface::SHOW_INFO_ITEM_LINK ( SITEMCUSTOM &sItemCustom )
{	
	if ( IsVisibleGroup ( INFO_DISPLAY_ITEM_LINK ) )	 return ;

	if ( m_etInfoType != ET_ITEM_INFO_LINK )
	{
		RESET_INFO_ITEM_LINK ();
		m_etInfoType = ET_ITEM_INFO_LINK;
	}

	m_bITEM_INFO_ITEM_LINK_DISPLAY_MODE = true;

	NS_ITEMINFO::LOAD ( sItemCustom, FALSE, FALSE, FALSE, FALSE, 0, 0, SNATIVEID( false ), FALSE, 0, TRUE );
	m_sItemInfoTemp = sItemCustom;

	m_bITEM_INFO_ITEM_LINK_DISPLAY_MODE = false;

	ShowGroupTop ( INFO_DISPLAY_ITEM_LINK );
}

void CInnerInterface::SHOW_SKILL_INFO ( SNATIVEID sNativeID, const BOOL bNextLevel )
{
	if ( IsMouseInControl () ) return ;

	if ( IsVisibleGroup ( INFO_DISPLAY ) ) return ;
	if ( m_etInfoType != ET_SKILL_INFO )
	{
		RESET_INFO ();
		m_etInfoType = ET_SKILL_INFO;
	}

	NS_SKILLINFO::LOAD ( sNativeID, bNextLevel );
	ShowGroupTop ( INFO_DISPLAY );

	m_bUSING_INFO_DISPLAY = true;
	m_bITEM_INFO_ITEM_LINK_DISPLAY_MODE = false; /*item link, Juver, 2017/07/31 */
}

bool CInnerInterface::BEGIN_COMMON_LINEINFO_MULTI ()
{
	if ( IsMouseInControl () ) return false;
	if ( IsVisibleGroup ( INFO_DISPLAY ) ) return false;
	if ( m_etInfoType != ET_GENERAL_INFO )
	{
		RESET_INFO ();
		m_etInfoType = ET_GENERAL_INFO;
	}

	m_strGeneralInfoBack.Empty ();
	m_pInfoDisplay->ClearText ();

	m_bUSING_INFO_DISPLAY = true;
	m_bITEM_INFO_ITEM_LINK_DISPLAY_MODE = false; /*item link, Juver, 2017/07/31 */

	return true;
}

bool CInnerInterface::ADD_COMMON_LINEINFO_MULTI ( const CString& strText, D3DCOLOR dwColor )
{
	if ( IsVisibleGroup ( INFO_DISPLAY ) ) return false;

	m_pInfoDisplay->AddTextNoSplit ( strText, dwColor );

	return true;
}

void CInnerInterface::END_COMMON_LINEINFO_MULTI ()
{
	ShowGroupTop ( INFO_DISPLAY );
}

void CInnerInterface::SHOW_COMMON_LINEINFO ( const CString& strText, D3DCOLOR dwColor )
{
	if ( IsMouseInControl () ) return ;
	if ( IsVisibleGroup ( INFO_DISPLAY ) ) return ;		
	if ( m_etInfoType != ET_GENERAL_INFO )
	{
		RESET_INFO ();
		m_etInfoType = ET_GENERAL_INFO;
	}

	if ( !strText.GetLength() ) return ;

	if ( m_strGeneralInfoBack != strText )
	{
		m_pInfoDisplay->ClearText ();
		m_pInfoDisplay->AddTextNoSplit ( strText, dwColor );

		m_strGeneralInfoBack = strText;
	}

	ShowGroupTop ( INFO_DISPLAY );

	m_bUSING_INFO_DISPLAY = true;
	m_bITEM_INFO_ITEM_LINK_DISPLAY_MODE = false; /*item link, Juver, 2017/07/31 */
}
/////////////////////////////////////////////
void CInnerInterface::SHOW_COMMON_LINEINFO_SPLIT ( const CString& strText, D3DCOLOR dwColor )
{
	if ( IsMouseInControl () ) return ;
	if ( IsVisibleGroup ( INFO_DISPLAY ) ) return ;		
	if ( m_etInfoType != ET_GENERAL_INFO )
	{
		RESET_INFO ();
		m_etInfoType = ET_GENERAL_INFO;
	}

	if ( !strText.GetLength() ) return ;

	if ( m_strGeneralInfoBack != strText )
	{	
		m_pInfoDisplay->ClearText ();

		std::string s = strText.GetString();
		std::string delimiter = ".";

		size_t pos = 0;
		std::string token;
		while ((pos = s.find(delimiter)) != std::string::npos) 
		{
			token = s.substr(0, pos);
			std::cout << token << std::endl;
			m_pInfoDisplay->AddTextNoSplit ( token.c_str(), dwColor );
			s.erase(0, pos + delimiter.length());
		}
		m_strGeneralInfoBack = strText;
	}

	ShowGroupTop ( INFO_DISPLAY );

	m_bUSING_INFO_DISPLAY = true;
	m_bITEM_INFO_ITEM_LINK_DISPLAY_MODE = false;
}
/////////////////////////////////////////////
BOOL CInnerInterface::IsPartyMember ( const char* szName )
{
	GLPARTY_CLIENT* pMaster = GLPartyClient::GetInstance().GetMaster();
	if ( pMaster )
	{
		//	??? ????

		//	NOTE
		//		?????????
		if ( !strcmp ( pMaster->m_szName, szName ) )
		{
			return TRUE;
		}
		else
		{
			//	NOTE
			//		????????
			DWORD nMEMBER_NUM = GLPartyClient::GetInstance().GetMemberNum();
			if( nMEMBER_NUM > 1 )
			{
				nMEMBER_NUM -= 1; // Note : ??????? ????
				for ( DWORD i = 0; i < nMEMBER_NUM; i++ )
				{
					GLPARTY_CLIENT *pMember = GLPartyClient::GetInstance().GetMember ( i );			
					if ( pMember )
					{
						if ( !strcmp ( pMember->m_szName, szName ) )
						{						
							return TRUE;
						}
					}
				}
			}
		}
	}

	return FALSE;
}

void CInnerInterface::ClearNameList ()
{
	if ( m_pNameDisplayMan ) m_pNameDisplayMan->ClearList ();
}

void CInnerInterface::SetAcademyFightBegin ( const int& nLMARK, const int& nLNUMBER, const int& nRMARK, const int& nRNUMBER )
{
	m_pAcademyConftDisplay->SET_MARK_L ( nLMARK );
	m_pAcademyConftDisplay->SET_MARK_R ( nRMARK );
	m_pAcademyConftDisplay->SET_NUMBER_L ( nLNUMBER );
	m_pAcademyConftDisplay->SET_NUMBER_R ( nRNUMBER );
	m_pAcademyConftDisplay->UPDATE_ALPHA ( USHRT_MAX );

	ShowGroupTop ( ACADEMY_CONFT_DISPLAY, true );

	m_bACADEMY_FIGHT_READY = true;
}

void CInnerInterface::SetAcademyUpdateNumber ( const int& nLNUMBER, const int& nRNUMBER )
{
	const int nLNUMBER_BACK = m_pAcademyConftDisplay->GET_NUMBER_L ();
	const int nRNUMBER_BACK = m_pAcademyConftDisplay->GET_NUMBER_R ();
	bool bUPDATE = false;

	if ( nLNUMBER_BACK != nLNUMBER )
	{
		m_pAcademyConftDisplay->SET_NUMBER_L ( nLNUMBER );
		bUPDATE = true;
	}
	if ( nRNUMBER_BACK != nRNUMBER )
	{
		m_pAcademyConftDisplay->SET_NUMBER_R ( nRNUMBER );
		bUPDATE = true;
	}

	if ( bUPDATE || m_bACADEMY_FIGHT_READY ) m_pAcademyConftDisplay->UPDATED_NUMBER ();

	m_bACADEMY_FIGHT_READY = false;
}

void CInnerInterface::SetAcademyFightEnd ()
{
	HideGroup ( ACADEMY_CONFT_DISPLAY, true );
}

void CInnerInterface::SetQuestWindowOpen ( DWORD dwQuestID )
{
	if ( NATIVEID_NULL().dwID != m_dwEventQuestID )
	{
		GLGaeaClient::GetInstance().GetCharacter()->ReqQuestREADINGReset ( m_dwEventQuestID );
		m_dwEventQuestID = NATIVEID_NULL().dwID;
	}

	/*quest ui, Juver, 2017/11/10 */
	if ( RANPARAM::bFeatureModernQuestWindow )
	{
		ShowGroupFocus ( MODERN_QUEST_WINDOW );
		m_pModernQuestWindow->AUTOSELECT_PAGE ( dwQuestID );	
	}
	else
	{
		ShowGroupFocus ( QUEST_WINDOW );
		m_pQuestWindow->AUTOSELECT_PAGE ( dwQuestID );	
	}
}

void CInnerInterface::REFRESH_QUEST_WINDOW ()
{
	/*quest ui, Juver, 2017/11/10 */
	if ( RANPARAM::bFeatureModernQuestWindow )
	{
		if ( IsVisibleGroup ( MODERN_QUEST_WINDOW ) )	
			m_pModernQuestWindow->REFRESH_QUEST_WINDOW ();	
	}
	else
	{
		if ( IsVisibleGroup ( QUEST_WINDOW ) )
			m_pQuestWindow->REFRESH_QUEST_WINDOW ();	
	}
}

void CInnerInterface::REFRESH_CLUB_LIST ()
{
	if ( IsVisibleGroup ( CLUB_WINDOW ) ) 
	{
		m_pClubWindow->LoadClubMemberList ();
	}
}

void CInnerInterface::REFRESH_CLUB_ALLIANCE_LIST()
{
	if ( IsVisibleGroup ( CLUB_WINDOW ) ) m_pClubWindow->LoadClubAllianceList ();
}

void CInnerInterface::REFRESH_CLUB_BATTLE_LIST()
{
	if ( IsVisibleGroup ( CLUB_WINDOW ) ) m_pClubWindow->LoadClubBattleList ();
}

void CInnerInterface::REFRESH_CLUB_STATE ()
{
	if ( IsVisibleGroup ( CLUB_WINDOW ) ) m_pClubWindow->RefreshState ();
}

void CInnerInterface::REFRESH_CLUB_NOTICE()
{
	if ( IsVisibleGroup ( CLUB_WINDOW ) ) m_pClubWindow->SetAnnouncement();
}

void CInnerInterface::REFRESH_ATTENDBOOK()
{
	if ( m_pAttendanceBookWindow ) m_pAttendanceBookWindow->RefreshAttend();
}

void CInnerInterface::SHOW_ITEM_INFO_SIMPLE ( SITEMCUSTOM &sItemCustom )
{
	if ( IsMouseInControl () ) return ;

	//	NOTE
	//		???? ?????? ?????? ????
	//		???? ?????? ???? ???????? ???? ?????? ??????????.
	if ( IsVisibleGroup ( INFO_DISPLAY ) ) return ;
	if ( m_etInfoType != ET_ITEM_INFO )
	{
		RESET_INFO ();
		m_etInfoType = ET_ITEM_INFO;
	}

	NS_ITEMINFO::LOAD_SIMPLE ( sItemCustom );
	m_sItemInfoTemp = sItemCustom;
	ShowGroupTop ( INFO_DISPLAY );

	m_bUSING_INFO_DISPLAY = true;
	m_bITEM_INFO_ITEM_LINK_DISPLAY_MODE = false; /*item link, Juver, 2017/07/31 */
}

void	CInnerInterface::UpdateStateQuestAlarm ()
{
	/*quest ui, Juver, 2017/11/06 */
	if ( !IsVisibleGroup ( QUEST_WINDOW ) && !IsVisibleGroup ( MODERN_QUEST_WINDOW ) )	//	?????????? ???? ????
	{
		GLQuestPlay& cQuestPlay = GLGaeaClient::GetInstance().GetCharacter()->m_cQuestPlay;
		if ( !cQuestPlay.GetQuestProc ().empty () )	//	???????? ???????? ????????.
		{
			if ( !IsVisibleGroup ( QUEST_ALARM ) )
			{
				ShowGroupBottom ( QUEST_ALARM );	//	?????? ?????? ????
			}
			
			DWORD dwQuestID = NATIVEID_NULL().dwID;			
			if ( cQuestPlay.GetReqREADING ( dwQuestID ) )	//	?????? ?????? ????
			{
				GLQUESTPROG* pQuestProg = cQuestPlay.FindProc ( dwQuestID );
				if ( !pQuestProg ) return ;				
				const DWORD dwEventQuestStep = pQuestProg->m_dwSTEP;

				if ( m_dwEventQuestID != dwQuestID || dwEventQuestStep != m_dwEventQuestStep )
				{
					DxSoundLib::GetInstance()->PlaySound ( "QuestAlarm" );
					m_dwEventQuestID = dwQuestID;
					m_dwEventQuestStep = dwEventQuestStep;
					
					RESET_QUEST_HELPER( dwQuestID );
				}

				m_pQuestAlarm->SET_ALARM ();
//				m_pQuestWindow->SetQuestID ( m_dwEventQuestID );

				return ;
			}
		}
		else
		{
			HideGroup ( QUEST_ALARM );
		}
	}
	else
	{
		GLQuestPlay& cQuestPlay = GLGaeaClient::GetInstance().GetCharacter()->m_cQuestPlay;
		if ( !cQuestPlay.GetQuestProc ().empty () )	//	???????? ???????? ????????.
		{
			DWORD dwQuestID = NATIVEID_NULL().dwID;
			if ( cQuestPlay.GetReqREADING ( dwQuestID ) )	//	?????? ?????? ????
			{
				GLQUESTPROG* pQuestProg = cQuestPlay.FindProc ( dwQuestID );
				if ( !pQuestProg ) return ;				
				const DWORD dwEventQuestStep = pQuestProg->m_dwSTEP;

				if ( m_dwEventQuestID != dwQuestID || dwEventQuestStep != m_dwEventQuestStep )
				{
					DxSoundLib::GetInstance()->PlaySound ( "QuestAlarm" );
					m_dwEventQuestID = dwQuestID;
					m_dwEventQuestStep = dwEventQuestStep;

					RESET_QUEST_HELPER( dwQuestID );
				}

				/*quest ui, Juver, 2017/11/11 */
				if ( RANPARAM::bFeatureModernQuestWindow )
				{
					if ( m_pModernQuestWindow )
					{
						if ( m_dwEventQuestID != m_pModernQuestWindow->GetQuestID () )
						{
							m_pQuestAlarm->SET_ALARM ();

							if ( !IsVisibleGroup ( QUEST_ALARM ) )
							{
								ShowGroupBottom ( QUEST_ALARM );
							}

							return ;
						}
					}
				}
				else
				{
					//	?????? ???????? ??????.
					if ( CQuestWindow::QUEST_LIST != m_pQuestWindow->GET_SHOW_PAGE () )
					{
						//	?????? ?????? ID?? ???? ???? ???? ???????? ID?? ????????
						if ( m_dwEventQuestID != m_pQuestWindow->GetQuestID () )
						{
							m_pQuestAlarm->SET_ALARM ();
							//						m_pQuestWindow->SetQuestID ( m_dwEventQuestID );

							if ( !IsVisibleGroup ( QUEST_ALARM ) )
							{
								ShowGroupBottom ( QUEST_ALARM );	//	?????? ?????? ????
							}

							return ;
						}
					}
				}
				
				GLGaeaClient::GetInstance().GetCharacter()->ReqQuestREADINGReset ( m_dwEventQuestID );					
				m_dwEventQuestID = NATIVEID_NULL().dwID;				
			}
		}

		HideGroup ( QUEST_ALARM );
	}

//#ifdef CH_PARAM // ???? ?????????? ????
//	UpdatePotionTrayPosition();
//#endif
}

void CInnerInterface::DOMODAL_ADD_FRIEND_REQ ( const CString& strName )
{
	if ( IsVisibleGroup ( MODAL_WINDOW ) )
	{
		return ;
	}

	m_strFriendName = strName;
	CString strCombine = MakeString ( ID2GAMEINTEXT("ADD_FRIEND_REQ"), strName );	
	DoModal ( strCombine, MODAL_QUESTION, YESNO, MODAL_ADD_FRIEND_LURE_ANS );
}
/*PartySearch - Added By Bubu*/
void CInnerInterface::DOMODAL_PARTY_SEARCH_ASK ( const CString& strName, DWORD dwGaeaID, DWORD dwLevel, DWORD dwSchool, EMCHARCLASS emRequestorClass  )
{
	if ( IsVisibleGroup ( MODAL_WINDOW ) )
	{
		return ;
	}

	m_strRequestorName = strName;
	m_dwRequestorGaeaID = dwGaeaID;
	m_dwRequestorLevel = dwLevel;
	m_dwRequestorSchool = dwSchool;
	emRequestorClass = emRequestorClass;

	CString strCombine = MakeString ( ID2GAMEINTEXT("PARTY_SEARCH_QUESTION"), strName );	
	DoModal ( strCombine, MODAL_QUESTION, YESNO, MODAL_PARTY_SEARCH_PROMPT );
}

void CInnerInterface::REFRESH_FRIEND_LIST ()
{
	/////////////////////////////////////////////////////////////////////////////
	// LG-7 AutoSystemWindow
	//if ( !IsVisibleGroup ( FRIEND_WINDOW ) ) return ;

	if (IsVisibleGroup(FRIEND_WINDOW))
	{
		m_pFriendWindow->LoadFriendList ();
		m_pChat->REFRESH_FRIEND_LIST ();
	}

	if (IsVisibleGroup(AUTOSYSTEM_WINDOW))
	{
		m_pAutoSystemWindow->GetAutoFollowPage()->RefreshFriendList();
	}
	/////////////////////////////////////////////////////////////////////////////
}

void CInnerInterface::REFRESH_FRIEND_STATE()
{
	/////////////////////////////////////////////////////////////////////////////
	// LG-7 AutoSystemWindow
	//if ( !IsVisibleGroup ( FRIEND_WINDOW ) ) return ;

	if (IsVisibleGroup(FRIEND_WINDOW))
	{
		m_pFriendWindow->LoadFriendList ();
	}

	if (IsVisibleGroup(AUTOSYSTEM_WINDOW))
	{
		m_pAutoSystemWindow->GetAutoFollowPage()->RefreshFriendList();
	}
	/////////////////////////////////////////////////////////////////////////////
}

void CInnerInterface::OPEN_MODAL ( const CString& strText, int nModalTitle, int nModalType, UIGUID CallerID, BOOL bHide )
{
	const int nMODAL_NEWID = CModalWindow::MAKE_MODAL_NEWID () + MODAL_WINDOW;	

	CModalWindow* pModalWindow = new CModalWindow;
	pModalWindow->Create ( nMODAL_NEWID, "BASIC_WINDOW", UI_FLAG_XSIZE | UI_FLAG_YSIZE );
	pModalWindow->CreateBaseModal ( "MODAL_WINDOW");
	pModalWindow->CreateSubControl ();
	pModalWindow->SetAlignFlag ( UI_FLAG_CENTER_X | UI_FLAG_CENTER_Y );
	pModalWindow->DoModal ( strText, nModalTitle, nModalType, CallerID );
	pModalWindow->SetHide ( bHide );
	pModalWindow->m_bTEST_MULTI = true;
	pModalWindow->InitDeviceObjects ( m_pd3dDevice );
	pModalWindow->RestoreDeviceObjects ( m_pd3dDevice );
	RegisterControl ( pModalWindow );	

	ShowGroupFocus ( nMODAL_NEWID );
}

void CInnerInterface::OPEN_MODALESS ( const CString& strText, int nModalTitle, int nModalType, UIGUID CallerID, BOOL bHide )
{
	const int nMODAL_NEWID = CModalWindow::MAKE_MODAL_NEWID () + MODAL_WINDOW;

	CModalWindow* pModalWindow = new CModalWindow;
	pModalWindow->Create ( nMODAL_NEWID, "BASIC_WINDOW", UI_FLAG_XSIZE | UI_FLAG_YSIZE );
	pModalWindow->CreateBaseModal ( "MODAL_WINDOW");
	pModalWindow->CreateSubControl ();
	pModalWindow->SetAlignFlag ( UI_FLAG_CENTER_X | UI_FLAG_CENTER_Y );
	pModalWindow->DoModal ( strText, nModalTitle, nModalType, CallerID );
	pModalWindow->SetHide ( bHide );
	pModalWindow->m_bTEST_MULTI = true;
	pModalWindow->SetUseModaless ( true );
	pModalWindow->InitDeviceObjects ( m_pd3dDevice );
	pModalWindow->RestoreDeviceObjects ( m_pd3dDevice );
	RegisterControl ( pModalWindow );	

	ShowGroupFocus ( nMODAL_NEWID );
}

void CInnerInterface::CLOSE_MODAL ( const UIGUID cID, bool bMakeMsg )
{		
	CUIControl* pControl = GetFocusControl ();	
	if ( pControl && pControl->GetWndID () != cID )
	{
		if ( !((CModalWindow*)pControl)->IsUseModaless () )
		{
			GASSERT ( 0 && "????, ???? ?????? ?????????? ????????." );
		}
	}
	HideGroup ( cID, bMakeMsg );
}

void	CInnerInterface::UpdateStateSimpleHP ()
{
	if ( DXPARAMSET::GetInstance().m_bSHOW_SIMPLEHP )
	{
		if ( !IsVisibleGroup ( SIMPLE_HP ) )
			ShowGroupBottom ( SIMPLE_HP );
	}
	else
	{
		if ( IsVisibleGroup ( SIMPLE_HP ) )
			HideGroup ( SIMPLE_HP );
	}

	if ( IsVisibleGroup ( SIMPLE_HP ) )
	{
		const long lResolution = GetResolution ();
		WORD X_RES = HIWORD ( lResolution );
		WORD Y_RES = LOWORD ( lResolution );

		D3DXVECTOR3 vPos = GLGaeaClient::GetInstance().GetCharacter()->GetPosition ();	

		//	NOTE
		//		?????? ????
		{
			vPos.y -= 2.0f;
			D3DXVECTOR3 vScreen = DxViewPort::GetInstance().ComputeVec3Project ( &vPos, NULL );	

			const UIRECT& rcOriginPos = m_pSimpleHP->GetGlobalPos ();
			D3DXVECTOR2 vNewPos;
			vNewPos.x = (X_RES - rcOriginPos.sizeX) / 2.0f;
			vNewPos.y = ( vScreen.y - rcOriginPos.sizeY );

			if ( fabs ( rcOriginPos.left - vNewPos.x ) > 1.0f ||
				fabs ( rcOriginPos.top - vNewPos.y ) > 1.0f ) 

			m_pSimpleHP->SetGlobalPos ( vNewPos );			
		}
	}
}

void	CInnerInterface::SetLottoOpen ( const DWORD& dwGaeaID )
{
	CString strCombine = MakeString ( ID2GAMEINTEXT("UI_LOTTO"), "2004?? 7?? 2????" );	
	DoModal ( strCombine, MODAL_INPUT, MODAL_EDITBOX_LOTTERY, MODAL_LOTTO );	
}

void	CInnerInterface::SetStorageChargeOpen ( const WORD& wPosX, const WORD& wPosY )
{
	if ( m_pStorageChargeCard )
	{
		ShowGroupFocus ( STORAGE_CHARGE_CARD );
		m_pStorageChargeCard->InitStorageChargeCard ( wPosX, wPosY );
	}
}

/*11-7-23, ItemShop Reworked w/ Gift & Discount - ufdev*/
void	CInnerInterface::SetItemShopInfo ()
{     
	if ( m_pItemShopWindow )
	{
		ShowGroupFocus ( ITEMSHOP_WINDOW_RN );
		m_pItemShopWindow->InitShop ( TRUE );
		SetItemShopGiftWindowClose();
	}
}

void	CInnerInterface::SetItemShopInfoCache ()
{     
	if ( m_pItemShopWindow )
	{
		ShowGroupFocus ( ITEMSHOP_WINDOW_RN );
		m_pItemShopWindow->InitShop ( FALSE );
		SetItemShopGiftWindowClose();
	}
}

void	CInnerInterface::SetItemShopWindowOpen ()
{
	if( m_fItemShopDelay >= 2.0f )
	{
		m_fItemShopDelay = 0.0f;
	}else{
		PrintMsgText ( NS_UITEXTCOLOR::NEGATIVE, ID2GAMEINTEXT("ITEM_SHOP_DELAY") );
		return;
	}

	ClearItemShop ();

	// ?????? ?????? ?????????? ???? ????
	GLCharacter* pCharacter = GLGaeaClient::GetInstance().GetCharacter ();
	if ( pCharacter )
	{
		pCharacter->ReqItemShopInfo ();
	}
	
	ShowGroupFocus ( ITEMSHOP_WINDOW_RN );
	SetItemShopGiftWindowClose();
}

/*11-7-23, ItemShop Reworked w/ Gift & Discount - ufdev*/
void	CInnerInterface::SetItemShopGiftWindowOpen ()
{
	if (!IsVisibleGroup(ITEMSHOP_GIFT_WINDOW))
		ShowGroupFocus(ITEMSHOP_GIFT_WINDOW);
	else
		HideGroup(ITEMSHOP_GIFT_WINDOW);

	HideGroup(ITEMSHOP_WINDOW_RN);
}

void	CInnerInterface::SetItemShopGiftWindowClose()
{
	HideGroup ( ITEMSHOP_GIFT_WINDOW );
}

void	CInnerInterface::SetItemBankInfo ()
{     
	if ( m_pItemBankWindow )
	{
		ShowGroupFocus ( ITEMBANK_WINDOW );
		m_pItemBankWindow->InitItemBank ();
	}
}

void	CInnerInterface::SetItemBankWindowOpen ()
{

	if( m_fItemBankDelay >= 2.0f )
	{
		m_fItemBankDelay = 0.0f;
	}else{
		PrintMsgText ( NS_UITEXTCOLOR::NEGATIVE, ID2GAMEINTEXT("ITEM_BANK_DELAY") );
		return;
	}

	ClearItemBank ();

	// ?????? ?????? ?????????? ???? ????
	GLCharacter* pCharacter = GLGaeaClient::GetInstance().GetCharacter ();
	if ( pCharacter )
	{
		pCharacter->ReqItemBankInfo ();
	}

	SetItemBankInfo ();
}


/*PartySearch - Added By Bubu*/
void	CInnerInterface::OpenPartyFinderWindow ()
{
	GLCharacter* pCharacter = GLGaeaClient::GetInstance().GetCharacter();
	if (pCharacter)
		pCharacter->ReqPartyFinderInfo();

}
void	CInnerInterface::SetPartyFinderInfo ()
{
	if ( m_pPartyFinderWindow )
	{
		ShowGroupFocus ( PARTYFINDER_WINDOW );
		m_pPartyFinderWindow->InitPartySearch();
	}
}

void	CInnerInterface::ClosePartyFinderWindow()
{
	HideGroup ( PARTYFINDER_WINDOW );
}
void	CInnerInterface::SetPartyRequestModalOpen (BOOL bOpen)
{
	if ( bOpen )
	{
		if ( m_pPartyReqModalWindow )
		{
			ShowGroupFocus ( PARTYREQUEST_MODAL );
		}
	}	
}
void	CInnerInterface::SetPartyRequestModalClose ()
{
	HideGroup(PARTYREQUEST_MODAL);
}
void	CInnerInterface::SetVNGainSysInfo ()
{     
	if ( m_pVNGainSysInventory )
	{
		ShowGroupFocus ( VNGAINSYS_WINDOW );
		m_pVNGainSysInventory->InitVNGainSys();
	}
}

void	CInnerInterface::SetVNGainSysWindowOpen ()
{
	if ( m_bFirstVNGainSysCall )
	{
		// ?????? ?????? ?????????? ???? ????
		//GLCharacter* pCharacter = GLGaeaClient::GetInstance().GetCharacter ();
		/*if ( pCharacter )
		{
			pCharacter->ReqVNGainSysInfo ();
		}*/
		m_bFirstVNGainSysCall = false;
	}

	SetVNGainSysInfo ();
}
	
void CInnerInterface::OpenItemRebuildWindow()	// ITEMREBUILD_MARK
{
	if( !m_pItemRebuildWindow || !m_pRebuildInventoryWindow )
		return;

	CloseAllWindow();

	const long lResolution = GetResolution();
	WORD X_RES = HIWORD( lResolution );
	WORD Y_RES = LOWORD( lResolution );
	D3DXVECTOR2 vPos;

	// RebuildInventory Window
	const UIRECT& rcInvenWindow = m_pRebuildInventoryWindow->GetGlobalPos();
	vPos.x = ( X_RES ) / 2.0f;
	vPos.y = ( Y_RES - rcInvenWindow.sizeY ) / 3.0f;
	m_pRebuildInventoryWindow->SetGlobalPos( vPos );
	ShowGroupFocus( REBUILDINVENTORY_WINDOW );

	// ItemRebuild Window
	const UIRECT& rcRebuildWindow = m_pItemRebuildWindow->GetGlobalPos();
	vPos.x = ( X_RES / 2.0f ) - rcRebuildWindow.sizeX;
	m_pItemRebuildWindow->SetGlobalPos( vPos );
	ShowGroupFocus( ITEM_REBUILD_WINDOW );

	GLGaeaClient::GetInstance().GetCharacter()->ReqRebuildOpen();
}

void CInnerInterface::CloseItemRebuildWindow()
{
	HideGroup( REBUILDINVENTORY_WINDOW );
	HideGroup( ITEM_REBUILD_WINDOW );

	GLGaeaClient::GetInstance().GetCharacter()->ReqRebuildClose();
}

void CInnerInterface::OpenItemGarbageWindow()	// ??????
{
	if( !m_pItemGarbageWindow || !m_pGarbageInventoryWindow )
		return;

	CloseAllWindow();

	const long lResolution = GetResolution();
	WORD X_RES = HIWORD( lResolution );
	WORD Y_RES = LOWORD( lResolution );
	D3DXVECTOR2 vPos;

	// RebuildInventory Window
	const UIRECT& rcInvenWindow = m_pGarbageInventoryWindow->GetGlobalPos();
	vPos.x = ( X_RES ) / 2.0f;
	vPos.y = ( Y_RES - rcInvenWindow.sizeY ) / 3.0f;
	m_pGarbageInventoryWindow->SetGlobalPos( vPos );
	ShowGroupFocus( GARBAGEINVENTORY_WINDOW );

	// ItemRebuild Window
	const UIRECT& rcRebuildWindow = m_pItemGarbageWindow->GetGlobalPos();
	vPos.x = ( X_RES / 2.0f ) - rcRebuildWindow.sizeX;
	m_pItemGarbageWindow->SetGlobalPos( vPos );
	ShowGroupFocus( ITEM_GARBAGE_WINDOW );

	GLGaeaClient::GetInstance().GetCharacter()->ReqGarbageOpen();
}

void CInnerInterface::CloseItemGarbageWindow()
{
	HideGroup( GARBAGEINVENTORY_WINDOW );
	HideGroup( ITEM_GARBAGE_WINDOW );

	GLGaeaClient::GetInstance().GetCharacter()->ReqGarbageClose();
}

void CInnerInterface::OpenItemMixWindow( DWORD dwNpcID )
{
	if( !m_pItemMixWindow || !m_pItemMixInvenWindow )
		return;

	CloseAllWindow();

	const long lResolution = GetResolution();
	WORD X_RES = HIWORD( lResolution );
	WORD Y_RES = LOWORD( lResolution );
	D3DXVECTOR2 vPos;

	const UIRECT& rcInvenWindow = m_pItemMixInvenWindow->GetGlobalPos();
	vPos.x = ( X_RES ) / 2.0f;
	vPos.y = ( Y_RES - rcInvenWindow.sizeY ) / 3.0f;
	m_pItemMixInvenWindow->SetGlobalPos( vPos );
	ShowGroupFocus( ITEM_MIX_INVEN_WINDOW );

	// ItemRebuild Window
	const UIRECT& rcRebuildWindow = m_pItemMixWindow->GetGlobalPos();
	vPos.x = ( X_RES / 2.0f ) - rcRebuildWindow.sizeX;
	m_pItemMixWindow->SetGlobalPos( vPos );
	m_pItemMixWindow->m_dwNpcID = dwNpcID;
	ShowGroupFocus( ITEM_MIX_WINDOW );
}

void CInnerInterface::CloseItemMixWindow()
{
	HideGroup( ITEM_MIX_INVEN_WINDOW );
	HideGroup( ITEM_MIX_WINDOW );

	GLGaeaClient::GetInstance().GetCharacter()->ResetItemMix();
}

void	CInnerInterface::REFRESH_ITEMBANK ()
{
	if ( m_pItemBankWindow )
	{		
		m_pItemBankWindow->InitItemBank ();
	}
}

void	CInnerInterface::REFRESH_VNGAINSYSTEM ()
{
	if ( m_pVNGainSysInventory )
	{		
		m_pVNGainSysInventory->InitVNGainSys();
	}
}

void	CInnerInterface::SetInventorySlotViewSize ( const int& nSLOT_VIEW_SIZE )
{
	if ( m_pInventoryWindow )
	{
		m_pInventoryWindow->SetOneViewSlot ( nSLOT_VIEW_SIZE );
		m_pTradeInventoryWindow->SetOneViewSlot ( nSLOT_VIEW_SIZE );
		m_pRebuildInventoryWindow->SetOneViewSlot ( nSLOT_VIEW_SIZE );	// ITEMREBUILD_MARK
	}

	/*item transfer card, Juver, 2018/01/18 */
	if ( m_pItemTransferInvenWindow )
		m_pItemTransferInvenWindow->SetOneViewSlot ( nSLOT_VIEW_SIZE );
}

int CInnerInterface::GetInventorySlotViewSize () const
{
	if ( m_pInventoryWindow )
	{
		return m_pInventoryWindow->GetOneViewSlot ();
	}

	GASSERT ( 0 && "???????? ???????? ?? ?? ????????." );
	return 0;
}

HRESULT CInnerInterface::FinalCleanup ()
{
	HRESULT hr = S_OK;

	hr = CUIMan::FinalCleanup ();
	if ( FAILED ( hr ) ) return hr;

	return S_OK;
}

void CInnerInterface::SetPrivateMarketOpen ( const bool& bOPENER, const DWORD& dwGaeaID )
{
	if ( IsVisibleGroup ( PRIVATE_MARKET_WINDOW ) ) return ;

	if ( m_pPrivateMarketWindow )
	{
		m_pPrivateMarketWindow->InitPrivateMarket ( bOPENER, dwGaeaID );
		m_pTradeInventoryWindow->SetOPENER ( bOPENER );
        
		const BOOL bTemp_STATEBACK = m_bPartyStateBack;
		CloseAllWindow ();

		//	NOTE
		//			?????? ?? ???????? ???????????? ????????,
		//			?????????? ???? ????...
		//			???????????? ???? ??????.
		//			?????? CloseAllWindow()?? ????????,
		//			???? ???? ???? ????, ????????(m_bPartyStateBack)?? ???????? ??????
		//			?????? ?? ????, ?????? ?????? ???????????? ????????
		//			???????????? ???? ????? ???? ??????.
		//			?????, CloseAllWindow()?????? m_bPartyStateBack?? true??????,
		//			???????? true?? ???????? ????.
		m_bPartyStateBack = bTemp_STATEBACK;
		//////////////////////////////////////////////////////////////////

		const long lResolution = GetResolution ();
		WORD X_RES = HIWORD ( lResolution );
		WORD Y_RES = LOWORD ( lResolution );
		{
			const UIRECT& rcPrivateMarketWindow = m_pPrivateMarketWindow->GetGlobalPos ();

			D3DXVECTOR2 vPos;
			vPos.x = ((X_RES) / 2.0f) - rcPrivateMarketWindow.sizeX;
			vPos.y = (Y_RES - rcPrivateMarketWindow.sizeY) / 2.0f;
			m_pPrivateMarketWindow->SetGlobalPos ( vPos );
		}

		{
			const UIRECT& rcTradeInventoryWindow = GetTradeInventoryWindow()->GetGlobalPos ();

			D3DXVECTOR2 vPos;
			vPos.x = (X_RES) / 2.0f;
			vPos.y = (Y_RES - rcTradeInventoryWindow.sizeY) / 2.0f;
			GetTradeInventoryWindow()->SetGlobalPos ( vPos );
		}

		ShowGroupFocus ( PRIVATE_MARKET_WINDOW );
		ShowGroupFocus ( TRADEINVENTORY_WINDOW );
	}
}

void CInnerInterface::GetPrivateMarketInfo ( bool& bOPENER, DWORD& dwGaeaID )
{	
	bOPENER = m_pPrivateMarketWindow->IsOPENER ();
	dwGaeaID = m_pPrivateMarketWindow->GetPrivateMarketID ();;
}

void CInnerInterface::SetPrivateMarketClose ()
{
	HideGroup ( PRIVATE_MARKET_WINDOW );
	HideGroup ( TRADEINVENTORY_WINDOW );
    
	if ( m_pPrivateMarketWindow->IsOPENER () )
		GLGaeaClient::GetInstance().GetCharacter()->ReqPMarketClose ();
	else
		GLGaeaClient::GetInstance().GetCharacter()->ReqPMarketInfoRelease ( m_pPrivateMarketWindow->GetPrivateMarketID () );
}

void CInnerInterface::MODAL_PRIVATE_MARKET_SELLITEM ( const bool& bCOUNTABLE, const WORD& wPosX, const WORD& wPosY )
{
	if ( m_pPrivateMarketSellWindow )
	{
		m_pPrivateMarketSellWindow->SetType ( bCOUNTABLE );
		m_pPrivateMarketSellWindow->SetCallerID ( MODAL_PRIVATE_MARKET_SELL );
		m_pPrivateMarketSellWindow->SetItemIndex ( wPosX, wPosY );
		ShowGroupFocus ( PRIVATE_MARKET_SELL_WINDOW, true );
	}
}

const	CString& CInnerInterface::GetPrivateMarketTitle ()
{
	return m_pPrivateMarketMake->GetTITLE ();
}

void	CInnerInterface::SetPrivateMarketMake ()
{	
	if( !IsVisibleGroup ( PRIVATE_MARKET_MAKE ) )
	{
		if ( m_pPrivateMarketMake )
		{
			m_pPrivateMarketMake->Init ();
		}
	}

	ShowGroupFocus ( PRIVATE_MARKET_MAKE, true ); // 
}

void	CInnerInterface::SetClubMake ( const DWORD& dwNpcID )
{
	if ( !IsVisibleGroup ( CLUB_MAKE ) )
	{
		if ( m_pClubMake )
		{
			m_pClubMake->Init ( dwNpcID );
			ShowGroupFocus ( CLUB_MAKE, true );
		}
	}	
}

CString CInnerInterface::GetdwKeyToString(int dwKey)
{
	return GetKeySettingWindow()->GetdwKeyToString(dwKey);
}

void 	CInnerInterface::SetShotcutText ( DWORD nID, CString& strTemp )
{
	if( nID >= 0 && nID < QUICK_SLOT_NUM )
	{
		m_pUILeftTopGroup->SetShotcutText( nID, strTemp );
	}
	else if( nID >= QUICK_SLOT_NUM && nID < (QUICK_SLOT_NUM + QUICK_SKILL_NUM) )
	{
		m_pSkillTrayTab->SetShotcutText( nID - ( QUICK_SLOT_NUM) , strTemp);
	}
	else if( nID >= (QUICK_SLOT_NUM + QUICK_SKILL_NUM) && 
			  nID < (QUICK_SLOT_NUM + QUICK_SKILL_NUM + MENU_SHOTCUT_NUM ))
	{
		int ranIndex = RANPARAM::KeySettingToRanparam[nID- (QUICK_SLOT_NUM + QUICK_SKILL_NUM) ];		
		int menuIndex;
		
		for (int i = 0; i < BASIC_MENU_NUM; ++i)
		{
			menuIndex = RANPARAM::BasicMenuToRanparam[i];
			if( ranIndex == menuIndex )
			{
				m_pGameMenu->SetShotcutText( i , strTemp);
				return;
			}
		}		
	}
}

void CInnerInterface::GetShotCutKey(){
	m_pKeySettingWindow->GetShotCutKey();
}

void CInnerInterface::GetChatMacro(){
	m_pChatMacroWindow->GetChatMacro();
}
void CInnerInterface::AddChatMacro(int nIndex)
{
	GetChat()->AddChatMacro (RANPARAM::ChatMacro[nIndex]);
}

void CInnerInterface::ChatLog( bool bChatLogt, int nChatLogType )
{
	GetChat()->ChatLog( bChatLogt, nChatLogType );
}

CString CInnerInterface::GET_RECORD_CHAT()
{
	if( !GetChat() ) return NULL;
	return GetChat()->GET_RECORD_CHAT();
}

void CInnerInterface::DOMODAL_CLUB_JOIN_ASK ( const DWORD& dwMasterID, const CString& strClubName, const CString& strClubMaster )
{
	m_dwClubMasterID = dwMasterID;
	
	CString strCombine = MakeString ( ID2GAMEINTEXT("CLUB_JOIN_ASK"), strClubName, strClubMaster );
	DoModal ( strCombine, MODAL_QUESTION, YESNO, MODAL_CLUB_JOIN_ASK );
}

void CInnerInterface::DOMODAL_UNION_JOIN_ASK ( const DWORD& dwMasterID, const CString& strClubMaster )
{
	m_dwClubMasterID = dwMasterID;

	CString strCombine = MakeString ( ID2GAMEINTEXT("UNION_JOIN_ASK"), strClubMaster );
	DoModal ( strCombine, MODAL_QUESTION, YESNO, MODAL_UNION_JOIN_ASK );
}

void CInnerInterface::DOMODAL_CLUB_BATTLE_ASK ( const DWORD& dwMasterID, const CString& strClubMaster, DWORD dwBattleTime, bool bAlliance )
{
	m_dwClubMasterID = dwMasterID;

	if ( bAlliance ) 
	{
		CString strCombine = MakeString ( ID2GAMEINTEXT("ALLIANCE_BATTLE_ASK"), strClubMaster, dwBattleTime/60, dwBattleTime%60 );
		DoModal ( strCombine, MODAL_QUESTION, YESNO, MODAL_ALLIANCE_BATTLE_ASK );
	}
	else
	{
		CString strCombine = MakeString ( ID2GAMEINTEXT("CLUB_BATTLE_ASK"), strClubMaster, dwBattleTime/60, dwBattleTime%60 );
		DoModal ( strCombine, MODAL_QUESTION, YESNO, MODAL_CLUB_BATTLE_ASK );
	}
}

void CInnerInterface::DOMODAL_CLUB_AUTHORITY_ASK( const CString& strClubName )
{
	CString strCombine = MakeString ( ID2GAMEINTEXT("CLUB_AUTHORITY_MEMBER_ASK"), strClubName );
	DoModal ( strCombine, MODAL_QUESTION, YESNO, MODAL_CLUB_AUTHORITY_ASK );
}

void CInnerInterface::DOMODAL_CLUB_BATTLE_ARMISTICE_ASK( const DWORD& dwClubID, const CString& strClubName, bool bAlliance )
{
	// ???? ????
	m_dwClubMasterID = dwClubID;
	CString strCombine;
	
	if ( bAlliance ) 
	{
		strCombine = MakeString ( ID2GAMEINTEXT("ALLIANCE_BATTLE_ARMISTICE_ASK"), strClubName );
		DoModal ( strCombine, MODAL_QUESTION, YESNO, MODAL_ALLIANCE_BATTLE_ARMISTICE_ASK );
	}
	else 
	{
		strCombine = MakeString ( ID2GAMEINTEXT("CLUB_BATTLE_ARMISTICE_ASK"), strClubName );
		DoModal ( strCombine, MODAL_QUESTION, YESNO, MODAL_CLUB_BATTLE_ARMISTICE_ASK );
	}
}

bool CInnerInterface::SET_QUESTION_ITEM_ID ( int nID )
{
	UIGUID cID = NO_ID;
	switch ( nID )
	{
	case QUESTION_SPEED_UP:		cID = CQuestionItemDisplay::SPEED_UP;		break;
	case QUESTION_CRAZY:		cID = CQuestionItemDisplay::CRAZY_TIME;		break;
	case QUESTION_ATTACK_UP:	cID = CQuestionItemDisplay::POWER_UP;		break;
	case QUESTION_EXP_UP:		cID = CQuestionItemDisplay::EXP_TIME;		break;
	case QUESTION_EXP_GET:		cID = CQuestionItemDisplay::EXP_GET;		break;
	case QUESTION_LUCKY:		cID = CQuestionItemDisplay::LUCKY;			break;
	case QUESTION_BOMB:			cID = CQuestionItemDisplay::BOMB;			break;
	case QUESTION_MOBGEN:		cID = CQuestionItemDisplay::OH_NO;			break;
	case QUESTION_SPEED_UP_M:	cID = CQuestionItemDisplay::SPEED_UP_M;		break;
	case QUESTION_MADNESS:		cID = CQuestionItemDisplay::MADNESS;		break;
	case QUESTION_ATTACK_UP_M:	cID = CQuestionItemDisplay::ATTACK_UP_M;	break;
	case QUESTION_HEAL:			cID = CQuestionItemDisplay::HEAL;			break;
	}

	if ( cID == NO_ID ) return false;

	ShowGroupTop ( QUESTION_ITEM_DISPLAY );
	m_pQuestionItemDisplay->START ( cID );

	return true;
}

bool	CInnerInterface::SET_KEEP_QUESTION_ITEM_ID ( int nID )
{
	UIGUID cID = NO_ID;
	switch ( nID )
	{
	case QUESTION_SPEED_UP:		cID = CQuestionItemDisplay::SPEED_UP;		break;
	case QUESTION_CRAZY:		cID = CQuestionItemDisplay::CRAZY_TIME;		break;
	case QUESTION_ATTACK_UP:	cID = CQuestionItemDisplay::POWER_UP;		break;
	case QUESTION_EXP_UP:		cID = CQuestionItemDisplay::EXP_TIME;		break;
	case QUESTION_EXP_GET:		cID = CQuestionItemDisplay::EXP_GET;		break;
	case QUESTION_LUCKY:		cID = CQuestionItemDisplay::LUCKY;			break;
	case QUESTION_BOMB:			cID = CQuestionItemDisplay::BOMB;			break;
	case QUESTION_MOBGEN:		cID = CQuestionItemDisplay::OH_NO;			break;
	case QUESTION_SPEED_UP_M:	cID = CQuestionItemDisplay::SPEED_UP_M;		break;
	case QUESTION_MADNESS:		cID = CQuestionItemDisplay::MADNESS;		break;
	case QUESTION_ATTACK_UP_M:	cID = CQuestionItemDisplay::ATTACK_UP_M;	break;
	case QUESTION_HEAL:			cID = CQuestionItemDisplay::HEAL;			break;
	}

	if ( m_pQBoxButton )
		m_pQBoxButton->ResetType();

	if ( cID == NO_ID ) return false;

	RESET_KEEP_QUESTION_ITEM();

	ShowGroupTop ( QUESTION_ITEM_DISPLAY );
	m_pQuestionItemDisplay->KEEP_START ( cID );

	return true;
}

void	CInnerInterface::RESET_KEEP_QUESTION_ITEM ()
{
	if( m_pQuestionItemDisplay )
	{
		m_pQuestionItemDisplay->KEEP_STOP ();
	}
}

void	CInnerInterface::SET_CONFT_CONFIRM_VISIBLE ( bool bVisible )
{
	if ( bVisible )	ShowGroupTop( CONFT_CONFIRM );
	else			HideGroup( CONFT_CONFIRM );
}

void	CInnerInterface::SET_CONFT_CONFIRM_PERCENT ( float fPercent )
{
	if( m_pConftConfirm )
	{
		m_pConftConfirm->SetPercent ( fPercent );
	}
}

HRESULT CInnerInterface::InitDeviceObjects ( LPDIRECT3DDEVICEQ pd3dDevice )
{
	TEXTURE_PRE_LOAD ( pd3dDevice );

	/////////////////////////////////////////////////////////////////////////////
	// LG-7 AutoSystemWindow
	/*dmk14 add control LG-7 System*/
	if( RANPARAM::bAutoSystem )
	{
		m_pAutoSystemWindow = new CAutoSystemWindow;
		m_pAutoSystemWindow->Create(AUTOSYSTEM_WINDOW, "BASIC_WINDOW", UI_FLAG_XSIZE | UI_FLAG_YSIZE);
		m_pAutoSystemWindow->CreateBaseWindowBlack("AUTOSYSTEM_WINDOW", (char*)ID2GAMEWORD("AUTO_SYSTEM_WINDOW") );
		m_pAutoSystemWindow->CreateSubControl();
		m_pAutoSystemWindow->SetAlignFlag(UI_FLAG_TOP | UI_FLAG_CENTER_X);
		RegisterControl(m_pAutoSystemWindow, true);
		ShowGroupFocus(AUTOSYSTEM_WINDOW);

		m_pAutoSkillPageToTray = new CAutoSkillPageToTray;
		m_pAutoSkillPageToTray->Create(AUTOSKILL_PAGE_TO_TRAY, "AUTOSKILL_PAGE_TO_TRAY");
		m_pAutoSkillPageToTray->CreateSubControl();
		RegisterControl(m_pAutoSkillPageToTray);
		ShowGroupTop(AUTOSKILL_PAGE_TO_TRAY);

		/*CBasicButton* pButton = new CBasicButton;
		pButton->Create(AUTOSYSTEM_BUTTON, "AUTOSYSTEM_BUTTON", UI_FLAG_RIGHT | UI_FLAG_BOTTOM);
		pButton->CreateFlip("AUTOSYSTEM_BUTTON_F", CBasicButton::CLICK_FLIP);
		pButton->SetUseDynamic(TRUE);
		pButton->SetUseGlobalAction(TRUE);
		RegisterControl(pButton);
		ShowGroupBottom(AUTOSYSTEM_BUTTON);*/
	}

	/*ufdev new bot system2026*/
	if ( RANPARAM::bUseAutoPilot )
	{
		m_pAutoBotWindow = new CAutoBotWindow;
		m_pAutoBotWindow->Create( AUTOBOT_WINDOW, "BASIC_WINDOW", UI_FLAG_XSIZE | UI_FLAG_YSIZE );
		m_pAutoBotWindow->CreateBaseWindowBlack( "AUTOBOT_WINDOW", "\xC3\xD0\xBA\xBA\xBA\xCD\xB7\xCD\xD1\xB5\xE2\xB9\xC1\xD1\xB5\xD4 (F5)" );
		m_pAutoBotWindow->CreateSubControl();
		m_pAutoBotWindow->SetAlignFlag( UI_FLAG_TOP | UI_FLAG_CENTER_X );
		RegisterControl( m_pAutoBotWindow, true );
		HideGroup( AUTOBOT_WINDOW );
	}

	/////////////////////////////////////////////////////////////////////////////
	// LG-7 GlobalRanking
	{
		m_pGlobalRankingWindow = new CGlobalRankingWindow;
		m_pGlobalRankingWindow->Create(GLOBAL_RANKING_WINDOW, "BASIC_WINDOW", UI_FLAG_XSIZE | UI_FLAG_YSIZE);
		m_pGlobalRankingWindow->CreateBaseWindowLightGray("BASIC_WINDOW", NULL);
		m_pGlobalRankingWindow->CreateSubControl();
		m_pGlobalRankingWindow->SetAlignFlag(UI_FLAG_CENTER_Y | UI_FLAG_CENTER_X);
		RegisterControl(m_pGlobalRankingWindow, true);
		ShowGroupFocus(GLOBAL_RANKING_WINDOW);

		CBasicButton* pGlobalRankingButton = new CBasicButton;
		// The installed GUI has no GLOBAL_RANKING_BUTTON template. Anchor to
		// Item Shop and reuse the original gray trophy in the empty HUD slot.
		pGlobalRankingButton->Create(GLOBAL_RANKING_BUTTON, "ITEMMALL_BUTTON", UI_FLAG_RIGHT | UI_FLAG_BOTTOM);
		const UIRECT rankingAnchor = pGlobalRankingButton->GetLocalPos();
		pGlobalRankingButton->SetLocalPos(UIRECT(rankingAnchor.left - 37.0f,
			rankingAnchor.top, rankingAnchor.sizeX, rankingAnchor.sizeY));
		pGlobalRankingButton->SetGlobalPos(pGlobalRankingButton->GetLocalPos());
		pGlobalRankingButton->SetTextureName("activities_gui.dds");
		pGlobalRankingButton->SetTexturePos(UIRECT(60.0f / 128.0f, 92.0f / 128.0f,
			35.0f / 128.0f, 35.0f / 128.0f));
		pGlobalRankingButton->SetUseRender(TRUE);
		pGlobalRankingButton->SetUseDynamic(TRUE);
		pGlobalRankingButton->SetUseGlobalAction(TRUE);
		RegisterControl(pGlobalRankingButton);
		ShowGroupBottom(GLOBAL_RANKING_BUTTON);
	}
	/////////////////////////////////////////////////////////////////////////////
	/////////////////////////////////////////////////////////////////////////////
	// LG-7 FreePK
	{
		m_pFreePKRankingDisplay = new CFreePKRankingDisplay;
		m_pFreePKRankingDisplay->Create(FREE_PK_RANKING_DISPLAY, "BASIC_WINDOW", UI_FLAG_RIGHT);
		m_pFreePKRankingDisplay->CreateSubControl();
		RegisterControl(m_pFreePKRankingDisplay);
		ShowGroupBottom(FREE_PK_RANKING_DISPLAY);
		HideGroup(FREE_PK_RANKING_DISPLAY);
	}
	/////////////////////////////////////////////////////////////////////////////

	/////////////////////////////////////////////////////////////////////////////
	// LG-7 CharView
	{
		m_pCharViewWindow = new CCharViewWindow;
		m_pCharViewWindow->Create(CHAR_VIEW_WINDOW, "BASIC_WINDOW", UI_FLAG_XSIZE | UI_FLAG_YSIZE);
		m_pCharViewWindow->CreateBaseWindowLightGray("BASIC_WINDOW", NULL);
		m_pCharViewWindow->CreateSubControl();
		m_pCharViewWindow->SetAlignFlag(UI_FLAG_CENTER_Y | UI_FLAG_CENTER_X);
		RegisterControl(m_pCharViewWindow, true);
		ShowGroupFocus(CHAR_VIEW_WINDOW);
	}
	/////////////////////////////////////////////////////////////////////////////

	{

		m_pKeySettingWindow = new CKeySettingWindow;
		m_pKeySettingWindow->Create ( KEY_SETTING_WINDOW, "BASIC_WINDOW", UI_FLAG_XSIZE | UI_FLAG_YSIZE );
		m_pKeySettingWindow->CreateBaseWindowBlack ( "KEY_SETTING_WINDOW", (char*)ID2GAMEWORD("KEYSETTING_WINDOW_NAME_STATIC") );
		m_pKeySettingWindow->CreateSubControl ();
		m_pKeySettingWindow->SetControlNameEx ( "????????????" );
		m_pKeySettingWindow->SetAlignFlag ( UI_FLAG_CENTER_Y | UI_FLAG_CENTER_X );
		RegisterControl ( m_pKeySettingWindow, true);
		ShowGroupFocus ( KEY_SETTING_WINDOW );
	}

	{

		m_pChatMacroWindow = new CChatMacroWindow;
		m_pChatMacroWindow->Create ( CHATMACRO_WINDOW, "BASIC_WINDOW", UI_FLAG_XSIZE | UI_FLAG_YSIZE );
		m_pChatMacroWindow->CreateBaseWindowBlack ( "CHATMACRO_WINDOW", (char*)ID2GAMEWORD("CHATMACRO_WINDOW_NAME_STATIC") );
		m_pChatMacroWindow->CreateSubControl ();
		m_pChatMacroWindow->SetControlNameEx ( "??????????" );
		m_pChatMacroWindow->SetAlignFlag ( UI_FLAG_CENTER_Y | UI_FLAG_CENTER_X );
		RegisterControl ( m_pChatMacroWindow, true );
		ShowGroupFocus ( CHATMACRO_WINDOW );
		
	}

	{
		m_pNameDisplayMan = new CNameDisplayMan;
		m_pNameDisplayMan->Create ( NAME_DISPLAY_MAN, "NAME_DISPLAY_MAN" );
		RegisterControl ( m_pNameDisplayMan );
		ShowGroupBottom ( NAME_DISPLAY_MAN );
		HideGroup( NAME_DISPLAY_MAN );

		m_pPrivateMarketShowMan = new CPrivateMarketShowMan;
		m_pPrivateMarketShowMan->Create ( PRIVATE_MARKET_SHOW_MAN, "NAME_DISPLAY_MAN" );
		RegisterControl ( m_pPrivateMarketShowMan );
		ShowGroupBottom ( PRIVATE_MARKET_SHOW_MAN );
	}

	{
		m_pTargetInfoDisplay = new CTargetInfoDisplay;
		m_pTargetInfoDisplay->Create ( TARGETINFO_DISPLAY, "TARGETINFO_DISPLAY" );
		m_pTargetInfoDisplay->CreateSubControl ();
		RegisterControl ( m_pTargetInfoDisplay );
		ShowGroupBottom ( TARGETINFO_DISPLAY );
		HideGroup( TARGETINFO_DISPLAY );
	}


	{
		m_pDamageDisplayMan = new CDamageDisplayMan;
		m_pDamageDisplayMan->Create ( DAMAGE_MAN, "DAMAGE_MAN" );
		m_pDamageDisplayMan->CreateSubControl ();
		RegisterControl ( m_pDamageDisplayMan );
		ShowGroupBottom ( DAMAGE_MAN );
	}

	{
        m_pHeadChatDisplayMan = new CHeadChatDisplayMan;
		m_pHeadChatDisplayMan->Create ( HEADCHAT_MAN, "HEADCHAT_MAN" );
		RegisterControl ( m_pHeadChatDisplayMan );
		ShowGroupBottom ( HEADCHAT_MAN );
	}

	{
		m_pUILeftTopGroup = new CUILeftTopGroup;
		m_pUILeftTopGroup->CreateEx( LEFTTOP_CONTROL_GROUP, "LEFTTOP_CONTROL_GROUP" );
		m_pUILeftTopGroup->CreateSubControl ();
		RegisterControl ( m_pUILeftTopGroup );
		ShowGroupBottom ( LEFTTOP_CONTROL_GROUP );
	}

	{

		const EMCHARCLASS emCharClass = DxGlobalStage::GetInstance().GetGameStage()->GetCharJoinData().m_CharData2.m_emClass;
		const int nClassType = CharClassToIndex ( emCharClass );

		CSkillTimeDisplay* pSkillTimeDisplay = new CSkillTimeDisplay;	

		// ???????? ???? ???????? ???????? ????UI ??? ???
		if( nClassType == GLCI_EXTREME_W || nClassType == GLCI_EXTREME_M )
		{
			pSkillTimeDisplay->Create ( SKILL_TIME_DISPLAY, "SKILL_TIME_DISPLAY_EXTREME" );
		}
		else
		{
			pSkillTimeDisplay->Create ( SKILL_TIME_DISPLAY, "SKILL_TIME_DISPLAY" );
		}
		
		pSkillTimeDisplay->CreateSubControl ();
		RegisterControl ( pSkillTimeDisplay );
		ShowGroupBottom ( SKILL_TIME_DISPLAY );


		// ?????? ???? ???? UI 
		if( nClassType == GLCI_EXTREME_W || nClassType == GLCI_EXTREME_M )
		{
			CWeaponDisplay* pWeaponDisplay = new CWeaponDisplay;
			pWeaponDisplay->Create ( WEAPON_DISPLAY, "WEAPON_DISPLAY" );
			pWeaponDisplay->CreateSubControl ();
			RegisterControl ( pWeaponDisplay );
			ShowGroupBottom ( WEAPON_DISPLAY );
		}

	}

	{	/*itemfood system, Juver, 2017/05/25 */
		CFITemFactTimeDisplay* pFItemFactTimeDisplay = new CFITemFactTimeDisplay;	
		pFItemFactTimeDisplay->Create ( FITEMFACT_TIME_DISPLAY, "LUNCHBOX_TIME_DISPLAY", UI_FLAG_RIGHT );
		pFItemFactTimeDisplay->CreateSubControl ();
		RegisterControl ( pFItemFactTimeDisplay );
		ShowGroupBottom ( FITEMFACT_TIME_DISPLAY );
	}

	{	/*system buffs, Juver, 2017/09/05 */
		CSystemBuffTimeDisplay* pSystemBuffTimeDisplay = new CSystemBuffTimeDisplay;	
		pSystemBuffTimeDisplay->Create ( SYSTEM_BUFF_TIME_DISPLAY, "SYSTEMBUFF_TIME_DISPLAY", UI_FLAG_RIGHT );
		pSystemBuffTimeDisplay->CreateSubControl ();
		RegisterControl ( pSystemBuffTimeDisplay );
		ShowGroupBottom ( SYSTEM_BUFF_TIME_DISPLAY );
	}

	{	/*ufdev emperium 22-07-69*/
		CEmperiumBuffTimeDisplay* pEmperiumBuffTimeDisplay = new CEmperiumBuffTimeDisplay;	
		pEmperiumBuffTimeDisplay->Create ( EMPERIUM_BUFF_TIME_DISPLAY, "EMPERIUM_BUFF_TIME_DISPLAY", UI_FLAG_RIGHT );
		pEmperiumBuffTimeDisplay->CreateSubControl ();
		RegisterControl ( pEmperiumBuffTimeDisplay );
		ShowGroupBottom ( EMPERIUM_BUFF_TIME_DISPLAY );
	}
	
	/*{  //crow target//
			m_pCrowTargetInfo = new CCrowTargetInfo;
			m_pCrowTargetInfo->Create ( CROW_TARGET_INFO, "RNCROW_TARGET_INFO", UI_FLAG_RIGHT | UI_FLAG_BOTTOM );
			m_pCrowTargetInfo->CreateSubControl ();
			RegisterControl ( m_pCrowTargetInfo );
			ShowGroupBottom ( CROW_TARGET_INFO );
			HideGroup( CROW_TARGET_INFO );
	}*/
	/*{ //crow target//
			m_pCrowTargetInfoNpc = new CCrowTargetInfoNpc;
			m_pCrowTargetInfoNpc->Create ( CROW_TARGET_INFO_NPC, "RNCROW_TARGET_INFO_NPC", UI_FLAG_RIGHT | UI_FLAG_BOTTOM );
			m_pCrowTargetInfoNpc->CreateSubControl ();
			RegisterControl ( m_pCrowTargetInfoNpc );
			ShowGroupBottom ( CROW_TARGET_INFO_NPC );
			HideGroup( CROW_TARGET_INFO_NPC );
	}*/
/*	{ //crow target//
			m_pCrowTargetInfoPlayer = new CCrowTargetInfoPlayer;
			m_pCrowTargetInfoPlayer->Create ( CROW_TARGET_INFO_PLAYER, "RNCROW_TARGET_INFO_PLAYER", UI_FLAG_RIGHT | UI_FLAG_BOTTOM );
			m_pCrowTargetInfoPlayer->CreateSubControl ();
			RegisterControl ( m_pCrowTargetInfoPlayer );
			ShowGroupBottom ( CROW_TARGET_INFO_PLAYER );
			HideGroup( CROW_TARGET_INFO_PLAYER );
	} */
	{
		m_pMiniMap = new CMiniMap;
		m_pMiniMap->Create ( MINIMAP, "BASIC_MINIMAP", UI_FLAG_RIGHT );
		m_pMiniMap->CreateSubControl ();
		RegisterControl ( m_pMiniMap );
		ShowGroupBottom ( MINIMAP );
	}

	{
		// Club War: independent 15/30/45/60 minute phase panel.
		m_pClubWarPhaseDisplay = new CClubWarPhaseDisplay;
		m_pClubWarPhaseDisplay->Create ( CLUBWAR_PHASE_DISPLAY, "CLUBWAR_PHASE_DISPLAY", UI_FLAG_CENTER_X | UI_FLAG_TOP );
		m_pClubWarPhaseDisplay->CreateSubControl ();
		RegisterControl ( m_pClubWarPhaseDisplay );
		HideGroup ( CLUBWAR_PHASE_DISPLAY );
	}

	{
		/*game stats, Juver, 2017/06/22 */
		m_pGameStats = new CGameStats;
		m_pGameStats->Create ( GAMESTATS_DISPLAY, "GAMESTATS_DISPLAY", UI_FLAG_CENTER_X );
		m_pGameStats->CreateSubControl ();
		RegisterControl ( m_pGameStats );
		ShowGroupBottom ( GAMESTATS_DISPLAY );
	}

	{
		/*ufdev afk zone*//*afk zone - FIX by ufdev*/
		m_pAFKTimer = new CAFKTimer;
		m_pAFKTimer->Create ( AFK_TIMER, "AFK_TIMER", UI_FLAG_CENTER_X | UI_FLAG_TOP );
		m_pAFKTimer->CreateSubControl ();
		RegisterControl ( m_pAFKTimer );
		ShowGroupTop ( AFK_TIMER );
		HideGroup ( AFK_TIMER );
	}

	{
		m_pQuestHelper = new CQuestHelper;
		m_pQuestHelper->Create ( QUEST_HELPER_DISPLAY, "QUEST_HELPER_DISPLAY", UI_FLAG_RIGHT );
		m_pQuestHelper->CreateSubControl ();
		RegisterControl ( m_pQuestHelper );
		ShowGroupBottom ( QUEST_HELPER_DISPLAY );
	}

	{
		m_pCdmRankingDisplay = new CCdmRankingDisplay;
		m_pCdmRankingDisplay->Create ( CDM_RANKING_DISPLAY, "PVP_CDM_RANKING_DISPLAY", UI_FLAG_RIGHT );
		m_pCdmRankingDisplay->CreateSubControl ();
		RegisterControl ( m_pCdmRankingDisplay );
		ShowGroupBottom ( CDM_RANKING_DISPLAY );	
		HideGroup( CDM_RANKING_DISPLAY );
	}

	{
		CBasicButton* pMiniPartyOpen = new CBasicButton;
		pMiniPartyOpen->Create ( MINIPARTY_OPEN, "MINIPARTY_OPEN", UI_FLAG_RIGHT | UI_FLAG_BOTTOM );
		pMiniPartyOpen->CreateFlip ( "MINIPARTY_OPEN_F", CBasicButton::CLICK_FLIP );
		pMiniPartyOpen->SetUseDynamic ( TRUE );
		pMiniPartyOpen->SetUseGlobalAction ( TRUE );
		RegisterControl ( pMiniPartyOpen );
		ShowGroupBottom ( MINIPARTY_OPEN );

		m_pQuestAlarm = new CQuestAlarm;
		m_pQuestAlarm->Create ( QUEST_ALARM, "QUEST_ALARM", UI_FLAG_RIGHT | UI_FLAG_BOTTOM );
		m_pQuestAlarm->CreateSubControl ();
		RegisterControl ( m_pQuestAlarm );
		ShowGroupBottom ( QUEST_ALARM );
		HideGroup ( QUEST_ALARM );

		CEscMenuOpen* pEscMenuOpen = new CEscMenuOpen;
		pEscMenuOpen->Create ( ESCMENU_OPEN, "ESCMENU_OPEN", UI_FLAG_RIGHT | UI_FLAG_BOTTOM );
		pEscMenuOpen->CreateSubControl ();
		RegisterControl ( pEscMenuOpen );		
		ShowGroupBottom ( ESCMENU_OPEN );

		m_pQBoxButton = new CQBoxButton;
		m_pQBoxButton->Create ( QBOX_BUTTON, "QBOX_BUTTON", UI_FLAG_RIGHT | UI_FLAG_BOTTOM );
		m_pQBoxButton->CreateSubControl ();
		RegisterControl ( m_pQBoxButton );		
		ShowGroupBottom ( QBOX_BUTTON );

		/*pet status, Juver, 2017/07/30 */
		m_pPetStatus = new CPetStatus;
		m_pPetStatus->Create ( PET_STATUS_INFO, "PET_STATUS_BOX", UI_FLAG_RIGHT | UI_FLAG_BOTTOM );
		m_pPetStatus->CreateSubControl ();
		RegisterControl ( m_pPetStatus );		
		ShowGroupBottom ( PET_STATUS_INFO );
		HideGroup( PET_STATUS_INFO );

		/*vehicle status, Juver, 2017/07/30 */
		m_pVehicleStatus = new CVehicleStatus;
		m_pVehicleStatus->Create ( VEHICLE_STATUS_INFO, "VEHICLE_STATUS_BOX", UI_FLAG_RIGHT | UI_FLAG_BOTTOM );
		m_pVehicleStatus->CreateSubControl ();
		RegisterControl ( m_pVehicleStatus );		
		ShowGroupBottom ( VEHICLE_STATUS_INFO );
		HideGroup( VEHICLE_STATUS_INFO );

		/* Competition UI, Juver, 2017/08/24 */
		m_pCompetitionNotifyButton = new CCompetitionNotifyButton;
		m_pCompetitionNotifyButton->Create ( COMPETITION_NOTIFY_BUTTON, "COMPETITION_NOTIFY_BUTTON", UI_FLAG_RIGHT | UI_FLAG_BOTTOM );
		m_pCompetitionNotifyButton->CreateSubControl ();
		RegisterControl ( m_pCompetitionNotifyButton );
		/*dmk14 battle ui control*/
		if ( RANPARAM::bUseTyrannyWar || 
			 RANPARAM::bUseSchoolWar || 
			 RANPARAM::bUseCaptureTheFlag || 
			 RANPARAM::bUseFreePK )	
		{
			ShowGroupBottom ( COMPETITION_NOTIFY_BUTTON );
		}
		else HideGroup ( COMPETITION_NOTIFY_BUTTON );
		

		/*PartySearch - Added By Bubu*/
		m_pPartyFinderIcon = new CPartyFinderIcon;
		m_pPartyFinderIcon->Create ( PARTYFINDER_BUTTON, "PARTY_FINDER_BUTTON", UI_FLAG_RIGHT | UI_FLAG_BOTTOM );
		m_pPartyFinderIcon->CreateSubControl ();
		RegisterControl ( m_pPartyFinderIcon );
		ShowGroupBottom ( PARTYFINDER_BUTTON );

		CItemMallButton* pItemMallButton = new CItemMallButton;
		pItemMallButton->Create ( ITEMMALL_BUTTON, "ITEMMALL_BUTTON", UI_FLAG_RIGHT | UI_FLAG_BOTTOM  );
		pItemMallButton->CreateSubControl ();
		RegisterControl ( pItemMallButton );
		ShowGroupBottom ( ITEMMALL_BUTTON );

		/*product item, Juver, 2017/10/15 */
		
		m_pProductButton = new CProductButton;
		m_pProductButton->Create ( PRODUCT_BUTTON, "RAN_PRODUCT_BUTTON", UI_FLAG_RIGHT | UI_FLAG_BOTTOM );
		m_pProductButton->CreateSubControl ();
		RegisterControl ( m_pProductButton );

		if ( RANPARAM::bFeatureProduct )
			ShowGroupBottom ( PRODUCT_BUTTON );
		else
			HideGroup ( PRODUCT_BUTTON );
		
		/*student record ui, Juver, 2017/10/30 */
		m_pStudentRecordButton = new CStudentRecordButton;
		m_pStudentRecordButton->Create ( STUDENT_RECORD_BUTTON, "RAN_STUDENTRECORD_NOTIFY_BUTTON", UI_FLAG_RIGHT | UI_FLAG_BOTTOM );
		m_pStudentRecordButton->CreateSubControl ();
		RegisterControl ( m_pStudentRecordButton );

		if ( RANPARAM::bFeatureStudentRecord )
			ShowGroupBottom ( STUDENT_RECORD_BUTTON );
		else
			HideGroup ( STUDENT_RECORD_BUTTON );


		/*Codex System, Jhoniex 2/14/2024 */
		m_pStudentCodexButton = new CStudentCodexButton;
		m_pStudentCodexButton->Create ( STUDENT_CODEX_BUTTON, "STUDENT_CODEX_BUTTON", UI_FLAG_RIGHT | UI_FLAG_BOTTOM );
		m_pStudentCodexButton->CreateSubControl ();
		RegisterControl ( m_pStudentCodexButton );
		ShowGroupBottom ( STUDENT_CODEX_BUTTON );

		CBasicButton* pGameMenuOpen = new CBasicButton;
		pGameMenuOpen->Create ( GAME_MENU_OPEN_BUTTON, "GAME_MENU_OPEN_BUTTON", UI_FLAG_RIGHT | UI_FLAG_BOTTOM );
		pGameMenuOpen->CreateFlip ( "GAME_MENU_OPEN_BUTTON_F", CBasicButton::MOUSEIN_FLIP );
		pGameMenuOpen->SetUseGlobalAction ( TRUE );
		RegisterControl ( pGameMenuOpen );
		ShowGroupBottom ( GAME_MENU_OPEN_BUTTON );
		HideGroup( GAME_MENU_OPEN_BUTTON );
		
		m_pGameMenu = new CBasicGameMenu;
		m_pGameMenu->Create ( GAME_MENU, "GAME_MENU", UI_FLAG_RIGHT | UI_FLAG_BOTTOM );
		m_pGameMenu->CreateSubControl ();
		RegisterControl ( m_pGameMenu );
		ShowGroupBottom ( GAME_MENU );
		{
			BOOL bRun = GLGaeaClient::GetInstance().GetCharacter()->IsRunMode();
			m_pGameMenu->SetFlipRunButton( bRun );
		}
	}

	{
		m_pBasicQuickSkillSlot = new CBasicQuickSkillSlot;
		m_pBasicQuickSkillSlot->Create ( BASIC_QUICK_SKILL_SLOT, "BASIC_QUICK_SKILL_SLOT" );
		m_pBasicQuickSkillSlot->CreateSubControl ();
		m_pBasicQuickSkillSlot->SetUseSkillImageTwinkle( false ); // ???? ?????? ???????? ?????? ???????? ????????.
		RegisterControl ( m_pBasicQuickSkillSlot );
		ShowGroupBottom ( BASIC_QUICK_SKILL_SLOT );

// #ifndef CH_PARAM // ???? ?????????? ????
		CBasicButton* pButton = new CBasicButton;
		pButton->Create ( QUICK_SKILL_TRAY_OPEN_BUTTON, "QUICK_SKILL_TRAY_OPEN_BUTTON" );
		pButton->CreateFlip ( "QUICK_SKILL_TRAY_OPEN_BUTTON_F", CBasicButton::MOUSEIN_FLIP );
		pButton->SetUseGlobalAction ( TRUE );
		RegisterControl ( pButton );
		ShowGroupBottom ( QUICK_SKILL_TRAY_OPEN_BUTTON );
		HideGroup ( QUICK_SKILL_TRAY_OPEN_BUTTON );
//#endif

		m_pSkillTrayTab = new CSkillTrayTab;
		m_pSkillTrayTab->CreateEx( QUICK_SKILL_TRAY_TAB_WINDOW, "QUICK_SKILL_TRAY_TAB_WINDOW" );
		m_pSkillTrayTab->CreateSubControl();
		FitVerticalSkillTrayFooter(m_pSkillTrayTab);
		RegisterControl( m_pSkillTrayTab );
		ShowGroupBottom ( QUICK_SKILL_TRAY_TAB_WINDOW );
	}

	{
		m_pChat = new CBasicChat;
		m_pChat->Create( BASIC_CHAT_BOX, "BASIC_CHAT_MINBOX", UI_FLAG_BOTTOM );
		m_pChat->CreateSubControl();
		m_pChat->SetProtectSizePoint();

		// ???? ???? ?????? ?????? ???? ???????? ????? ?????? ???????? ???????? ??????.
		{
			WORD wAlignFlag = m_pChat->GetAlignFlag ();
			m_pChat->SetAlignFlag ( UI_FLAG_YSIZE );

			CUIControl TempControl;
			TempControl.Create ( 1, "BASIC_CHAT_BOX" );
			const UIRECT& rcParentOldPos = m_pChat->GetLocalPos ();
			const UIRECT& rcParentNewPos = TempControl.GetLocalPos ();
			m_pChat->AlignSubControl ( rcParentOldPos, rcParentNewPos );
			m_pChat->SetLocalPos ( D3DXVECTOR2 ( rcParentNewPos.left, rcParentNewPos.top ) );

			m_pChat->SetAlignFlag ( wAlignFlag );
		}		
		RegisterControl ( m_pChat );
		ShowGroupFocus ( BASIC_CHAT_BOX );
	}
	
	{
		CPassenger* pPassenger = new CPassenger;		
		pPassenger->Create ( PASSENGER_ICON, "PASSENGER_ICON", UI_FLAG_CENTER_X | UI_FLAG_BOTTOM);
		pPassenger->CreateSubControl ();
		RegisterControl ( pPassenger );
		ShowGroupBottom ( PASSENGER_ICON );
	}
	
	{
		/* ep9
		m_pCharacterWindow = new CCharacterWindow;
		m_pCharacterWindow->Create ( CHARACTER_WINDOW, "BASIC_WINDOW", UI_FLAG_XSIZE | UI_FLAG_YSIZE );
		m_pCharacterWindow->CreateBaseWindowLightGray ( "CHARACTER_WINDOW_MAIN", (char*)ID2GAMEWORD("CHARACTER_NAME_STATIC") );
		m_pCharacterWindow->CreateSubControl ();
		m_pCharacterWindow->SetAlignFlag ( UI_FLAG_CENTER_Y | UI_FLAG_RIGHT );
		RegisterControl ( m_pCharacterWindow, true );
		ShowGroupFocus ( CHARACTER_WINDOW );
		*/

		/*classic*/
		m_pCharacterWindow = new CCharacterWindow;
		m_pCharacterWindow->Create ( CHARACTER_WINDOW, "BASIC_WINDOW", UI_FLAG_XSIZE | UI_FLAG_YSIZE );
		m_pCharacterWindow->CreateBaseWindowBlack ( "CHARACTER_WINDOW", (char*)ID2GAMEWORD("CHARACTER_NAME_STATIC") );
		m_pCharacterWindow->CreateSubControl ();
		m_pCharacterWindow->SetAlignFlag ( UI_FLAG_CENTER_Y | UI_FLAG_RIGHT );
		RegisterControl ( m_pCharacterWindow, true );
		ShowGroupFocus ( CHARACTER_WINDOW );
	}

	{
		CBasicHWOptionWindow* pOptionWindow = new CBasicHWOptionWindow;
		pOptionWindow->Create ( OPTION_HW_WINDOW, "BASIC_WINDOW", UI_FLAG_XSIZE | UI_FLAG_YSIZE );
		pOptionWindow->CreateBaseWindowBlack ( "HWOPTION_WINDOW", (char*)ID2GAMEWORD("HWOPTION_WINDOW_NAME_STATIC") );
		pOptionWindow->CreateSubControl ();
		pOptionWindow->SetControlNameEx ( "??????" );
		pOptionWindow->SetAlignFlag ( UI_FLAG_CENTER_Y | UI_FLAG_RIGHT );
		RegisterControl ( pOptionWindow, true );
		ShowGroupFocus ( OPTION_HW_WINDOW );
	}

	{ /* old skill ui*/
		CSkillWindow* pSkillWindow = new CSkillWindow;
		pSkillWindow->Create ( SKILL_WINDOW,  "BASIC_WINDOW", UI_FLAG_XSIZE | UI_FLAG_YSIZE );
		pSkillWindow->CreateBaseWindowLightGray ( "SKILL_WINDOW", (char*)ID2GAMEWORD("SKILL_NAME_STATIC") );
		pSkillWindow->CreateSubControl ();
		pSkillWindow->SetControlNameEx ( "Skill Window" );
		pSkillWindow->SetAlignFlag ( UI_FLAG_CENTER_Y | UI_FLAG_RIGHT );
		RegisterControl ( pSkillWindow, true );
		ShowGroupFocus ( SKILL_WINDOW );
		

		/*ep9 skill window
		CSkillWindow* pSkillWindow = new CSkillWindow;
		pSkillWindow->Create ( SKILL_WINDOW,  "BASIC_WINDOW", UI_FLAG_XSIZE | UI_FLAG_YSIZE );
		pSkillWindow->CreateBaseWindowLightGray ( "RNSKILL_WINDOW", (char*)ID2GAMEWORD("SKILL_NAME_STATIC") );
		pSkillWindow->CreateSubControl ();
		pSkillWindow->SetControlNameEx ( "Skill Window" );
		pSkillWindow->SetAlignFlag ( UI_FLAG_CENTER_Y | UI_FLAG_RIGHT );
		RegisterControl ( pSkillWindow, true );
		ShowGroupFocus ( SKILL_WINDOW );
		*/
	}

	{
		CBasicEscMenu* pEscMenu = new CBasicEscMenu;
		pEscMenu->Create ( ESC_MENU, "ESC_MENU", UI_FLAG_CENTER_X | UI_FLAG_CENTER_Y );
		pEscMenu->CreateSubControl ();
		RegisterControl ( pEscMenu );
		ShowGroupFocus ( ESC_MENU );
	}

	{
		m_pPartyWindow = new CPartyWindow;
		m_pPartyWindow->Create ( PARTY_WINDOW, "BASIC_WINDOW", UI_FLAG_XSIZE | UI_FLAG_YSIZE );
		m_pPartyWindow->CreateBaseWindowBlack ( "PARTY_WINDOW", (char*)ID2GAMEWORD("PARTY_NAME_STATIC") );
		m_pPartyWindow->CreateSubControl ();
		m_pPartyWindow->SetAlignFlag ( UI_FLAG_CENTER_Y | UI_FLAG_RIGHT );
		RegisterControl ( m_pPartyWindow, true );
		ShowGroupFocus ( PARTY_WINDOW );
	}
	/*PartySearch - Added By Bubu*/
	{
		m_pPartyFinderWindow = new CPartyFinderWindow;
		m_pPartyFinderWindow->Create ( PARTYFINDER_WINDOW, "BASIC_WINDOW", UI_FLAG_XSIZE | UI_FLAG_YSIZE );
		m_pPartyFinderWindow->CreateBaseWindowLightGray ( "PARTYFINDER_WINDOW", "\xA4\xE9\xB9\xCB\xD2\xBB\xD2\xC3\xEC\xB5\xD5\xE9" );
		m_pPartyFinderWindow ->CreateSubControl ();
		m_pPartyFinderWindow ->SetAlignFlag ( UI_FLAG_CENTER_X | UI_FLAG_CENTER_Y );
		RegisterControl ( m_pPartyFinderWindow, true );
		ShowGroupFocus ( PARTYFINDER_WINDOW );
	}
	/*PartySearch - Added By Bubu*/
	{
		m_pPartyReqModalWindow = new CPartyRequestModalWindow;
		m_pPartyReqModalWindow->Create ( PARTYREQUEST_MODAL, "BASIC_WINDOW", UI_FLAG_XSIZE | UI_FLAG_YSIZE );
		m_pPartyReqModalWindow->CreateBaseWindowLightGray ( "PARTYREQUEST_MODAL", "Party Request" );		
		m_pPartyReqModalWindow->CreateSubControl ();
		m_pPartyReqModalWindow->SetAlignFlag ( UI_FLAG_CENTER_X | UI_FLAG_CENTER_Y );
		RegisterControl ( m_pPartyReqModalWindow  );
		ShowGroupFocus ( PARTYREQUEST_MODAL );
	}
	{
		m_pMarketWindow = new CMarketWindow;
		m_pMarketWindow->Create ( MARKET_WINDOW, "BASIC_WINDOW", UI_FLAG_XSIZE | UI_FLAG_YSIZE );
		m_pMarketWindow->CreateBaseWindowLightGray ( "MARKET_WINDOW", (char*)ID2GAMEWORD("MARKET_NAME_STATIC") );
		m_pMarketWindow->CreateSubControl ();
		m_pMarketWindow->SetAlignFlag ( UI_FLAG_CENTER_Y | UI_FLAG_RIGHT );
		RegisterControl ( m_pMarketWindow, true );
		ShowGroupFocus ( MARKET_WINDOW );
	}

	{	//	????????
		m_pInventoryWindow = new CInventoryWindow;
		m_pInventoryWindow->Create ( INVENTORY_WINDOW, "BASIC_WINDOW", UI_FLAG_XSIZE | UI_FLAG_YSIZE );
		m_pInventoryWindow->CreateBaseWindowLightGray ( "INVENTORY_WINDOW", (char*)ID2GAMEWORD("INVENTORY_NAME_STATIC") );
		m_pInventoryWindow->CreateSubControl ();
		//m_pInventoryWindow->INVENTORY();
		m_pInventoryWindow->SetAlignFlag ( UI_FLAG_CENTER_Y | UI_FLAG_RIGHT );
		RegisterControl ( m_pInventoryWindow, true );
		ShowGroupFocus ( INVENTORY_WINDOW );
	}

	{	//	????
		m_pTradeWindow = new CTradeWindow;
		m_pTradeWindow->Create ( TRADE_WINDOW, "BASIC_WINDOW", UI_FLAG_XSIZE | UI_FLAG_YSIZE );
		m_pTradeWindow->CreateBaseWindowLightGray ( "TRADE_WINDOW", (char*)ID2GAMEWORD("TRADE_NAME_STATIC") );
		m_pTradeWindow->CreateSubControl ();
		m_pTradeWindow->SetAlignFlag ( UI_FLAG_CENTER_X | UI_FLAG_CENTER_Y );
		RegisterControl ( m_pTradeWindow, true );
		ShowGroupFocus ( TRADE_WINDOW );

		m_pTradeInventoryWindow = new CTradeInventoryWindow;
		m_pTradeInventoryWindow->Create ( TRADEINVENTORY_WINDOW, "BASIC_WINDOW", UI_FLAG_XSIZE | UI_FLAG_YSIZE );
		m_pTradeInventoryWindow->CreateBaseWindowLightGray ( "TRADEINVENTORY_WINDOW", (char*)ID2GAMEWORD("TRADEINVENTORY_NAME_STATIC") );
		m_pTradeInventoryWindow->CreateSubControl ();
		m_pTradeInventoryWindow->SetAlignFlag ( UI_FLAG_CENTER_X | UI_FLAG_CENTER_Y );
		RegisterControl ( m_pTradeInventoryWindow, true );
		ShowGroupFocus ( TRADEINVENTORY_WINDOW );
		HideGroup ( TRADEINVENTORY_WINDOW );
	}

	{	//	????
		m_pStorageWindow = new CStorageWindow;		
		m_pStorageWindow->Create ( STORAGE_WINDOW, "BASIC_WINDOW", UI_FLAG_XSIZE | UI_FLAG_YSIZE );
		m_pStorageWindow->CreateBaseWindowLightGray ( "STORAGE_WINDOW", (char*)ID2GAMEWORD("STORAGE_NAME_STATIC") );
		m_pStorageWindow->CreateSubControl ();
		m_pStorageWindow->SetAlignFlag ( UI_FLAG_CENTER_Y | UI_FLAG_RIGHT );
		RegisterControl ( m_pStorageWindow, true );
		ShowGroupFocus ( STORAGE_WINDOW );
	}

	{	//	????
		m_pClubStorageWindow = new CClubStorageWindow;		
		m_pClubStorageWindow->Create ( CLUB_STORAGE_WINDOW, "BASIC_WINDOW", UI_FLAG_XSIZE | UI_FLAG_YSIZE );
		m_pClubStorageWindow->CreateBaseWindowLightGray ( "STORAGE_WINDOW", (char*)ID2GAMEWORD("CLUB_STORAGE_NAME_STATIC") );
		m_pClubStorageWindow->CreateSubControl ();
		m_pClubStorageWindow->SetAlignFlag ( UI_FLAG_CENTER_Y | UI_FLAG_RIGHT );
		RegisterControl ( m_pClubStorageWindow, true );
		ShowGroupFocus ( CLUB_STORAGE_WINDOW );
	}


	{	//	???? ????
		CMiniPartyWindow* pMiniPartyWindow = new CMiniPartyWindow;
		pMiniPartyWindow->Create ( MINIPARTY_WINDOW, "BASIC_WINDOW", UI_FLAG_XSIZE | UI_FLAG_YSIZE );
		pMiniPartyWindow->CreateBaseWindowMiniParty ( "MINIPARTY_WINDOW", (char*)ID2GAMEWORD("MINIPARTY_NAME_STATIC") );
		pMiniPartyWindow->CreateSubControl ();
		pMiniPartyWindow->SetAlignFlag ( UI_FLAG_BOTTOM | UI_FLAG_RIGHT );
		RegisterControl ( pMiniPartyWindow, true );
		ShowGroupFocus ( MINIPARTY_WINDOW );
	}

	{	//	????
//		if ( 1 || "??????" )
		{
			m_pModalWindow = new CModalWindow;
			m_pModalWindow->Create ( MODAL_WINDOW, "BASIC_MODAL_WINDOW", UI_FLAG_CENTER_X | UI_FLAG_CENTER_Y );
			m_pModalWindow->CreateSubControl ();
			RegisterControl ( m_pModalWindow );
			ShowGroupFocus ( MODAL_WINDOW );
		}
//		else
//		{
//			m_pModalWindow = new CModalWindow;
//			m_pModalWindow->Create ( MODAL_WINDOW, "BASIC_WINDOW", UI_FLAG_XSIZE | UI_FLAG_YSIZE );		
//			m_pModalWindow->CreateBaseModal ( "MODAL_WINDOW");
//			m_pModalWindow->CreateSubControl ();
//			m_pModalWindow->SetAlignFlag ( UI_FLAG_CENTER_X | UI_FLAG_CENTER_Y );
//			RegisterControl ( m_pModalWindow );
////			m_pModalWindow[i] = pModalWindow;
//			ShowGroupFocus ( MODAL_WINDOW );
//
////			m_nModalWindowIndex = 0;
//		}
	}

	{
		m_pPtoPWindow = new CPtoPWindow;		
		m_pPtoPWindow->Create ( PTOPMENU_WINDOW, "BASIC_WINDOW", UI_FLAG_XSIZE | UI_FLAG_YSIZE );
//		m_pPtoPWindow->Create ( PTOPMENU_WINDOW, "PTOPMENU_WINDOW" );		
		m_pPtoPWindow->CreateSubControl ();
		m_pPtoPWindow->ResetAlignFlag ();
		RegisterControl ( m_pPtoPWindow );
		ShowGroupFocus ( PTOPMENU_WINDOW );
	}

	{
		m_pDialogueWindow = new CDialogueWindow;
		m_pDialogueWindow->Create ( DIALOGUE_WINDOW, "BASIC_WINDOW", UI_FLAG_XSIZE | UI_FLAG_YSIZE );
		m_pDialogueWindow->CreateBaseWindowBlack ( "DIALOGUE_WINDOW", (char*)ID2GAMEWORD("DIALOGUE_WINDOW_STATIC") );
		m_pDialogueWindow->CreateSubControl ();
		m_pDialogueWindow->SetAlignFlag ( UI_FLAG_CENTER_Y | UI_FLAG_RIGHT );
		RegisterControl ( m_pDialogueWindow, true );
		ShowGroupFocus ( DIALOGUE_WINDOW );
	}
	
	{	//	???? ??????
		m_pSkillWindowToTray = new CSkillWindowToTray;
		m_pSkillWindowToTray->Create ( SKILL_WINDOW_TO_TRAY, "SKILL_WINDOW_TO_TRAY" );
		m_pSkillWindowToTray->CreateSubControl ();
		RegisterControl ( m_pSkillWindowToTray );
		ShowGroupTop ( SKILL_WINDOW_TO_TRAY );
	}

	{
		m_pItemMove = new CItemMove;
		m_pItemMove->Create ( ITEM_MOVE, "ITEM_MOVE" );
		m_pItemMove->CreateSubControl ();
		RegisterControl ( m_pItemMove );
		ShowGroupTop ( ITEM_MOVE );
	}

	{
		m_pInfoDisplay = new CBasicVarTextBox;
		m_pInfoDisplay->Create ( INFO_DISPLAY, "BASIC_VAR_TEXT", UI_FLAG_XSIZE | UI_FLAG_YSIZE );
		m_pInfoDisplay->CreateSubControl ();
		m_pInfoDisplay->SetVisibleSingle ( FALSE );
		RegisterControl ( m_pInfoDisplay );
		ShowGroupTop ( INFO_DISPLAY );
	}

	{
		m_pInfoDisplayEx = new CBasicVarTextBox;
		m_pInfoDisplayEx->Create ( INFO_DISPLAY_EX, "BASIC_VAR_TEXT", UI_FLAG_XSIZE | UI_FLAG_YSIZE );
		m_pInfoDisplayEx->CreateSubControl ();
		m_pInfoDisplayEx->SetVisibleSingle ( FALSE );
		RegisterControl ( m_pInfoDisplayEx );
		ShowGroupTop ( INFO_DISPLAY_EX );
	}

	{
		m_pInfoDisplayExEx = new CBasicVarTextBox;
		m_pInfoDisplayExEx->Create ( INFO_DISPLAY_EX_EX, "BASIC_VAR_TEXT", UI_FLAG_XSIZE | UI_FLAG_YSIZE );
		m_pInfoDisplayExEx->CreateSubControl ();
		m_pInfoDisplayExEx->SetVisibleSingle ( FALSE );
		RegisterControl ( m_pInfoDisplayExEx );
		ShowGroupTop ( INFO_DISPLAY_EX_EX );
	}

	{
		/*item link, Juver, 2017/07/31 */
		m_pInfoDisplayItemLink = new CBasicVarTextBoxItemLink;
		m_pInfoDisplayItemLink->Create ( INFO_DISPLAY_ITEM_LINK, "BASIC_VAR_TEXT", UI_FLAG_XSIZE | UI_FLAG_YSIZE );
		m_pInfoDisplayItemLink->CreateSubControl ();
		m_pInfoDisplayItemLink->ShowCloseButton( TRUE );
		m_pInfoDisplayItemLink->SetVisibleSingle ( FALSE );
		RegisterControl ( m_pInfoDisplayItemLink );
		ShowGroupTop ( INFO_DISPLAY_ITEM_LINK );
	}

	{
		m_pAdminMessageDisplay = new CAdminMessageDisplay;
		m_pAdminMessageDisplay->Create ( ADMIN_MESSAGE_DISPLAY, "ADMIN_MESSAGE_DISPLAY" );
		m_pAdminMessageDisplay->CreateSubControl ();		
		RegisterControl ( m_pAdminMessageDisplay );
		ShowGroupTop ( ADMIN_MESSAGE_DISPLAY );

		CSimpleMessageMan*	pSimpleMessageMan = new CSimpleMessageMan;
		pSimpleMessageMan->Create ( SIMPLE_MESSAGE_MAN, "SIMPLE_MESSAGE_MAN" );
		pSimpleMessageMan->CreateSubControl ();		
		RegisterControl ( pSimpleMessageMan );
		ShowGroupBottom ( SIMPLE_MESSAGE_MAN );
		HideGroup ( SIMPLE_MESSAGE_MAN );
	}

	{	//	???? ???? ????
		m_pConftModalWindow = new CConftModalWindow;
		m_pConftModalWindow->Create ( CONFT_MODAL_WINDOW, "BASIC_WINDOW", UI_FLAG_XSIZE | UI_FLAG_YSIZE );		
		m_pConftModalWindow->CreateBaseModal ( "CONFT_MODAL_WINDOW");
		m_pConftModalWindow->CreateSubControl ();
		m_pConftModalWindow->SetAlignFlag ( UI_FLAG_CENTER_X | UI_FLAG_CENTER_Y );
		m_pConftModalWindow->LoadDefaultCondition ();
		RegisterControl ( m_pConftModalWindow );
		ShowGroupFocus ( CONFT_MODAL_WINDOW );
	}

	{	//	???? ???? ????
		m_pPartyModalWindow = new CPartyModalWindow;
		m_pPartyModalWindow->Create ( PARTY_MODAL_WINDOW, "BASIC_WINDOW", UI_FLAG_XSIZE | UI_FLAG_YSIZE );		
		m_pPartyModalWindow->CreateBaseModal ( "PARTY_MODAL_WINDOW");
		m_pPartyModalWindow->CreateSubControl ();
		m_pPartyModalWindow->SetAlignFlag ( UI_FLAG_CENTER_X | UI_FLAG_CENTER_Y );
		m_pPartyModalWindow->LoadDefaultCondition ();
		RegisterControl ( m_pPartyModalWindow );
		ShowGroupFocus ( PARTY_MODAL_WINDOW );
	}

	{	//	???? ???? ???? ????
		m_pPrivateMarketSellWindow = new CPrivateMarketSellWindow;
		m_pPrivateMarketSellWindow->Create ( PRIVATE_MARKET_SELL_WINDOW, "BASIC_WINDOW", UI_FLAG_XSIZE | UI_FLAG_YSIZE );		
		m_pPrivateMarketSellWindow->CreateBaseModal ( "PRIVATE_MARKET_SELL_WINDOW");
		m_pPrivateMarketSellWindow->CreateSubControl ();
		m_pPrivateMarketSellWindow->SetAlignFlag ( UI_FLAG_CENTER_X | UI_FLAG_CENTER_Y );
//		m_pPrivateMarketSellWindow->LoadDefaultCondition ();
		RegisterControl ( m_pPrivateMarketSellWindow );
		ShowGroupFocus ( PRIVATE_MARKET_SELL_WINDOW );
	}

	{
		/*multi-gate system*/
		m_pMultiMapMoveDisplay = new CMultiMapMoveDisplay;
		m_pMultiMapMoveDisplay->Create ( MULTI_MAPMOVE_DISPLAY, "MULTIMAPMOVE_WINDOW_BOX", UI_FLAG_CENTER_X | UI_FLAG_CENTER_Y );
		m_pMultiMapMoveDisplay->CreateSubControl ();
		RegisterControl ( m_pMultiMapMoveDisplay );
		ShowGroupFocus ( MULTI_MAPMOVE_DISPLAY );

		m_pMultiMapMoveDisplayDummy = new CUIControl;
		m_pMultiMapMoveDisplayDummy->Create ( MULTI_MAPMOVE_DISPLAY_DUMMY, "MULTIMAPMOVE_WINDOW_BOX", UI_FLAG_CENTER_X | UI_FLAG_CENTER_Y );
		RegisterControl ( m_pMultiMapMoveDisplayDummy );
	}

	{	//	?? ???
		m_pMapMoveDisplay = new CMapMoveDisplay;
		m_pMapMoveDisplay->Create ( MAPMOVE_DISPLAY, "BASIC_MAPMOVE_DISPLAY", UI_FLAG_CENTER_X | UI_FLAG_CENTER_Y );
		m_pMapMoveDisplay->CreateSubControl ();
		RegisterControl ( m_pMapMoveDisplay );
		ShowGroupFocus ( MAPMOVE_DISPLAY );

		m_pMapMoveDisplayDummy = new CUIControl;
		m_pMapMoveDisplayDummy->Create ( MAPMOVE_DISPLAY_DUMMY, "BASIC_MAPMOVE_DISPLAY", UI_FLAG_CENTER_X | UI_FLAG_CENTER_Y );
        RegisterControl ( m_pMapMoveDisplayDummy );

		m_pSystemMessageWindow = new CSystemMessageWindow;
		m_pSystemMessageWindow->Create ( SYSTEM_MESSAGE_WINDOW, "BASIC_SYSTEM_MESSAGE_DISPLAY", UI_FLAG_CENTER_X );
		m_pSystemMessageWindow->CreateSubControl ();
		RegisterControl ( m_pSystemMessageWindow );
		ShowGroupTop ( SYSTEM_MESSAGE_WINDOW );
		HideGroup ( SYSTEM_MESSAGE_WINDOW );

		m_pSystemMessageWindowDummy = new CUIControl;
		m_pSystemMessageWindowDummy->Create ( SYSTEM_MESSAGE_WINDOW_DUMMY, "BASIC_SYSTEM_MESSAGE_DISPLAY", UI_FLAG_CENTER_X );
        RegisterControl ( m_pSystemMessageWindowDummy );
	}

	{	
		m_pBlockProgramAlarm = new CBlockProgramAlarm;
		m_pBlockProgramAlarm->Create ( BLOCK_PROGRAM_ALARM, "BLOCK_PROGRAM_ALARM" );		
		m_pBlockProgramAlarm->CreateSubControl ();
		m_pBlockProgramAlarm->ResetAlignFlag ();
		RegisterControl ( m_pBlockProgramAlarm, true );
		ShowGroupFocus ( BLOCK_PROGRAM_ALARM );

		m_pBlockProgramAlarmDummy = new CUIControl;
		m_pBlockProgramAlarmDummy->Create ( BLOCK_PROGRAM_ALARM_DUMMY, "BLOCK_PROGRAM_ALARM", UI_FLAG_CENTER_X | UI_FLAG_CENTER_Y );
        RegisterControl ( m_pBlockProgramAlarmDummy );
	}

	{		
		m_pWaitServerDisplay = new CWaitServerDialogue;
		m_pWaitServerDisplay->Create ( WAITSERVER_DISPLAY, "WAITSERVER_DISPLAY", UI_FLAG_CENTER_X | UI_FLAG_CENTER_Y );
		m_pWaitServerDisplay->CreateSubControl ();
		RegisterControl ( m_pWaitServerDisplay );
		ShowGroupFocus ( WAITSERVER_DISPLAY );
	}

	{	//	???? ?????? ??????
		m_pConftDisplayMan = new CConftDisplayMan;
		m_pConftDisplayMan->Create ( CONFT_DISPLAY_MAN, "CONFT_DISPLAY_MAN", UI_FLAG_XSIZE | UI_FLAG_YSIZE );
		m_pConftDisplayMan->CreateSubControl ();
		RegisterControl ( m_pConftDisplayMan );
	}

	{
		// WebBrowser ???????? ?????? CHelpWindowWeb ????, ?????? CHelpWindow ???? ( ???? )
		CHelpWindowWeb* pHelpWindow = new CHelpWindowWeb;
		pHelpWindow->Create ( HELP_WINDOW, "BASIC_WINDOW", UI_FLAG_XSIZE | UI_FLAG_YSIZE );
		pHelpWindow->CreateBaseWindowBlack ( "HELP_WINDOW", "\xE0\xB5\xD4\xC1\xE0\xA7\xD4\xB9 / \xA4\xD0\xE1\xB9\xB9\xA1\xD4\xA8\xA1\xC3\xC3\xC1 (H)" );
		const UIRECT old=pHelpWindow->GetLocalPos();
		const UIRECT resized(old.left,old.top,640,480);
		pHelpWindow->AlignSubControl(old,resized);
		pHelpWindow->SetLocalPos(resized);
		pHelpWindow->CreateWeb ();
		pHelpWindow->SetAlignFlag ( UI_FLAG_CENTER_X | UI_FLAG_CENTER_Y );
		RegisterControl ( pHelpWindow, true );
		HideGroup ( HELP_WINDOW );
	}

//#if defined ( CH_PARAM ) || defined ( TH_PARAM ) || defined( PH_PARAM ) || defined ( JP_PARAM ) || defined( _RELEASED ) // ?????? ????????
	{
		if( CCommonWeb::Get()->GetCreate() )
		{
			CItemShopWindowWeb* pItemShopWindow = new CItemShopWindowWeb;
			pItemShopWindow->Create ( ITEMSHOP_WINDOW, "BASIC_WINDOW", UI_FLAG_XSIZE | UI_FLAG_YSIZE );
			pItemShopWindow->CreateBaseWindowBlack ( "ITEMSHOP_WINDOW", NULL );
			pItemShopWindow->CreateWeb ();
			pItemShopWindow->SetAlignFlag ( UI_FLAG_CENTER_X | UI_FLAG_CENTER_Y );
			RegisterControl ( pItemShopWindow, true );			
		}
		ShowGroupFocus ( ITEMSHOP_WINDOW );
	}
//#endif

	{		
		m_pQuestWindow = new CQuestWindow;
		m_pQuestWindow->Create ( QUEST_WINDOW, "BASIC_WINDOW", UI_FLAG_XSIZE | UI_FLAG_YSIZE );
		m_pQuestWindow->CreateBaseWindowBlack ( "QUEST_WINDOW", (char*)ID2GAMEWORD("QUEST_WINDOW_STATIC") );
		m_pQuestWindow->CreateSubControl ();
		m_pQuestWindow->SetAlignFlag ( UI_FLAG_CENTER_Y | UI_FLAG_RIGHT );		
		RegisterControl ( m_pQuestWindow, true );
		ShowGroupFocus ( QUEST_WINDOW );
	}

	{
		m_pSimpleHP = new CSimpleHP;
		m_pSimpleHP->Create ( SIMPLE_HP, "SIMPLE_HP" );
		m_pSimpleHP->CreateSubControl ();
		RegisterControl ( m_pSimpleHP );
		ShowGroupBottom ( SIMPLE_HP );
		HideGroup ( SIMPLE_HP );

		m_pBasicInfoView = new CBasicInfoView;
		m_pBasicInfoView->Create ( BASIC_INFO_VIEW, "BASIC_INFO_VIEW" );
		m_pBasicInfoView->CreateSubControl ();	
		RegisterControl ( m_pBasicInfoView, true );	
		ShowGroupFocus ( BASIC_INFO_VIEW );
	}

	{
		m_pBonusTimeGauge = new CBonusTimeGauge;
		m_pBonusTimeGauge->Create ( BONUSTIME_EVENT_GAUGE, "BONUSTIME_EVENT_GAUGE", UI_FLAG_RIGHT );
		m_pBonusTimeGauge->CreateSubControl ();
		RegisterControl ( m_pBonusTimeGauge );
		ShowGroupBottom ( BONUSTIME_EVENT_GAUGE );
		HideGroup ( BONUSTIME_EVENT_GAUGE );

		m_pBonusTimeDisplay = new CBonusTimeDisplay;
		m_pBonusTimeDisplay->Create ( BONUSTIME_EVENT_DISPLAY, "BONUSTIME_EVENT_DISPLAY");
		m_pBonusTimeDisplay->CreateSubControl ();
		RegisterControl ( m_pBonusTimeDisplay );
		ShowGroupTop ( BONUSTIME_EVENT_DISPLAY );
		HideGroup( BONUSTIME_EVENT_DISPLAY );
	}


	{
		m_pFriendWindow = new CFriendWindow;
		m_pFriendWindow->Create ( FRIEND_WINDOW, "BASIC_WINDOW", UI_FLAG_XSIZE | UI_FLAG_YSIZE );
		m_pFriendWindow->CreateBaseWindowBlack ( "FRIEND_WINDOW", (char*)ID2GAMEWORD("FRIEND_WINDOW_NAME_STATIC") );
		m_pFriendWindow->CreateSubControl ();
		m_pFriendWindow->SetAlignFlag ( UI_FLAG_CENTER_Y | UI_FLAG_RIGHT );
		RegisterControl ( m_pFriendWindow, true );
		ShowGroupFocus ( FRIEND_WINDOW );

		m_pClubWindow = new CClubWindow;
		m_pClubWindow->Create ( CLUB_WINDOW, "BASIC_WINDOW", UI_FLAG_XSIZE | UI_FLAG_YSIZE );
		m_pClubWindow->CreateBaseWindowBlack ( "CLUB_WINDOW", (char*)ID2GAMEWORD("CLUB_WINDOW_NAME_STATIC") );
		m_pClubWindow->CreateSubControl ();
		m_pClubWindow->SetAlignFlag ( UI_FLAG_CENTER_Y | UI_FLAG_RIGHT );		
		RegisterControl ( m_pClubWindow, true );
		ShowGroupFocus ( CLUB_WINDOW );
	}

	{
		m_pSubMasterSet = new CSubMasterSet;
		m_pSubMasterSet->Create( SUBMASTER_MAKE, "SUBMASTER_MAKE", UI_FLAG_CENTER_X | UI_FLAG_CENTER_Y );
		m_pSubMasterSet->CreateSubControl();
		RegisterControl ( m_pSubMasterSet );
		ShowGroupFocus ( SUBMASTER_MAKE );
	}

	{
		CReceiveNoteWindow* pReceiveNote = new CReceiveNoteWindow;
		pReceiveNote->Create( RECEIVE_NOTE_WINDOW, "BASIC_WINDOW", UI_FLAG_XSIZE | UI_FLAG_YSIZE );
		pReceiveNote->CreateBaseWindowLightGray( "RECEIVE_NOTE_WINDOW", (char*)ID2GAMEWORD("FRIEND_TAB_BUTTON", 5) );
		pReceiveNote->CreateSubControl();
		pReceiveNote->SetAlignFlag ( UI_FLAG_CENTER_X | UI_FLAG_CENTER_Y );		
		RegisterControl( pReceiveNote );
		ShowGroupFocus ( RECEIVE_NOTE_WINDOW );
	}

	{
		CWriteNoteWindow* pWirteNote = new CWriteNoteWindow;
		pWirteNote->Create( WRITE_NOTE_WINDOW, "BASIC_WINDOW", UI_FLAG_XSIZE | UI_FLAG_YSIZE );
		pWirteNote->CreateBaseWindowLightGray( "WRITE_NOTE_WINDOW", (char*)ID2GAMEWORD("FRIEND_TAB_BUTTON", 4) );
		pWirteNote->CreateSubControl();
		pWirteNote->SetAlignFlag ( UI_FLAG_CENTER_X | UI_FLAG_CENTER_Y );		
		RegisterControl( pWirteNote );
		ShowGroupFocus ( WRITE_NOTE_WINDOW );
	}

#if defined(KRT_PARAM)
	{
		CSMSSendWindow* pSMSSendWindow = new CSMSSendWindow;
		pSMSSendWindow->Create( SMS_SEND_WINDOW, "BASIC_WINDOW", UI_FLAG_XSIZE | UI_FLAG_YSIZE );
		pSMSSendWindow->CreateBaseWindowLightGray( "SMS_SEND_WINDOW", (char*)ID2GAMEWORD("FRIEND_BUTTON", 12) );
		pSMSSendWindow->CreateSubControl();
		pSMSSendWindow->SetAlignFlag ( UI_FLAG_CENTER_X | UI_FLAG_CENTER_Y );		
		RegisterControl( pSMSSendWindow );
		ShowGroupFocus ( SMS_SEND_WINDOW );
	}
#endif

	{
		CHairColorCard * pHairColorCard = new CHairColorCard;
		pHairColorCard->Create( HAIRCOLORCARD_WINDOW, "BASIC_WINDOW", UI_FLAG_XSIZE | UI_FLAG_YSIZE );
		pHairColorCard->CreateBaseWindowLightGray( "HAIRCOLORCARD_WINDOW", NULL );
		pHairColorCard->CreateSubControl();
		pHairColorCard->SetAlignFlag ( UI_FLAG_CENTER_X | UI_FLAG_CENTER_Y );
		{	// Note : ???? ?????? ???????? ?????? ????????.
			// ?????? ?????? ?????? ???????? ??????????
			// 80?? ???? ???????? ?????? ?????? ??????.
			// ?????? ???????? ???????? ?? ???? ???????? ???????? ?????????? ????????.
			pHairColorCard->SetTitleName( (char*)ID2GAMEWORD("HAIRCOLORCARD_WINDOW_TITLE") );
		}
		RegisterControl( pHairColorCard );
		//ShowGroupFocus( HAIRCOLORCARD_WINDOW );

		CPetColorCard * pPetColorCard = new CPetColorCard;
		pPetColorCard->Create( PETCOLORCARD_WINDOW, "BASIC_WINDOW", UI_FLAG_XSIZE | UI_FLAG_YSIZE );
		pPetColorCard->CreateBaseWindowLightGray( "HAIRCOLORCARD_WINDOW", NULL );
		pPetColorCard->CreateSubControl();
		pPetColorCard->SetAlignFlag ( UI_FLAG_CENTER_X | UI_FLAG_CENTER_Y );
		pPetColorCard->SetTitleName( (char*)ID2GAMEWORD("PETCOLORCARD_WINDOW_TITLE") );
		RegisterControl( pPetColorCard );
		//ShowGroupFocus( PETCOLORCARD_WINDOW );
	}
	
	{
		CHairStyleCard * pHairStyleCard = new CHairStyleCard;
		pHairStyleCard->Create( HAIRSTYLECARD_WINDOW, "BASIC_WINDOW", UI_FLAG_XSIZE | UI_FLAG_YSIZE );
		pHairStyleCard->CreateBaseWindowLightGray( "HAIRSTYLECARD_WINDOW", NULL );
		pHairStyleCard->CreateSubControl();
		pHairStyleCard->SetAlignFlag ( UI_FLAG_CENTER_X | UI_FLAG_CENTER_Y );
		{	// Note : ???? ?????? ???????? ?????? ????????.
			// ?????? ?????? ?????? ???????? ??????????
			// 80?? ???? ???????? ?????? ?????? ??????.
			// ?????? ???????? ???????? ?? ???? ???????? ???????? ?????????? ????????.
			pHairStyleCard->SetTitleName( (char*)ID2GAMEWORD("HAIRSTYLECARD_WINDOW_TITLE") );
		}
		RegisterControl( pHairStyleCard );

		CGenderChangeWindow * pGenderChangeWindow = new CGenderChangeWindow;
		pGenderChangeWindow->Create( GENDER_CHANGE_WINDOW, "BASIC_WINDOW", UI_FLAG_XSIZE | UI_FLAG_YSIZE );
		pGenderChangeWindow->CreateBaseWindowLightGray( "GENDER_CHANGE_WINDOW", NULL );
		pGenderChangeWindow->CreateSubControl();
		pGenderChangeWindow->SetAlignFlag ( UI_FLAG_CENTER_X | UI_FLAG_CENTER_Y );
		{	
			pGenderChangeWindow->SetTitleName( (char*)ID2GAMEWORD("GENDER_CHANGE_WINDOW_TITLE") );
		}
		RegisterControl( pGenderChangeWindow );
		

		CPetStyleCard * pPetStyleCard = new CPetStyleCard;
		pPetStyleCard->Create( PETSTYLECARD_WINDOW, "BASIC_WINDOW", UI_FLAG_XSIZE | UI_FLAG_YSIZE );
		pPetStyleCard->CreateBaseWindowLightGray( "HAIRSTYLECARD_WINDOW", NULL );
		pPetStyleCard->CreateSubControl();
		pPetStyleCard->SetAlignFlag ( UI_FLAG_CENTER_X | UI_FLAG_CENTER_Y );
		pPetStyleCard->SetTitleName( (char*)ID2GAMEWORD("PETSTYLECARD_WINDOW_TITLE") );
		RegisterControl( pPetStyleCard );
		//ShowGroupFocus( PETSTYLECARD_WINDOW );
	}

	{
		m_pLargeMapWindow = new CLargeMapWindow;
		m_pLargeMapWindow->Create ( LARGEMAP_WINDOW, "BASIC_WINDOW", UI_FLAG_XSIZE | UI_FLAG_YSIZE );
		m_pLargeMapWindow->CreateBaseWindowBlack ( "LARGEMAP_WINDOW", (char*)ID2GAMEWORD("LARGEMAP_WINDOW_STATIC") );
		m_pLargeMapWindow->CreateSubControl ();
		m_pLargeMapWindow->SetProtectSizePoint ();
		m_pLargeMapWindow->SetAlignFlag ( UI_FLAG_RIGHT | UI_FLAG_TOP );
		RegisterControl ( m_pLargeMapWindow, true );
		ShowGroupFocus ( LARGEMAP_WINDOW );
	}

	{	// ITEMREBUILD_MARK
		m_pItemRebuildWindow = new CItemRebuild;
		m_pItemRebuildWindow->Create( ITEM_REBUILD_WINDOW, "BASIC_WINDOW", UI_FLAG_XSIZE | UI_FLAG_YSIZE );
		m_pItemRebuildWindow->CreateBaseWindowLightGray( "ITEM_REBUILD_WINDOW", NULL );
		m_pItemRebuildWindow->CreateSubControl();
		m_pItemRebuildWindow->ResetAlignFlag();
		m_pItemRebuildWindow->SetAlignFlag( UI_FLAG_CENTER_X | UI_FLAG_CENTER_Y );
		m_pItemRebuildWindow->SetTitleName( ID2GAMEINTEXT("ITEMREBUILD_WINDOW_TITLE") );
		RegisterControl( m_pItemRebuildWindow, true );
		ShowGroupFocus( ITEM_REBUILD_WINDOW );
	}

	{
		m_pRebuildInventoryWindow = new CRebuildInventoryWindow;
		m_pRebuildInventoryWindow->Create( REBUILDINVENTORY_WINDOW, "BASIC_WINDOW", UI_FLAG_XSIZE | UI_FLAG_YSIZE );
		//m_pRebuildInventoryWindow->CreateBaseWindowLightGray( "REBUILDINVENTORY_WINDOW", NULL );
		m_pRebuildInventoryWindow->CreateBaseWindowLightGray( "TRADEINVENTORY_WINDOW", NULL );
		m_pRebuildInventoryWindow->CreateSubControl();
		m_pRebuildInventoryWindow->ResetAlignFlag();
		m_pRebuildInventoryWindow->SetAlignFlag( UI_FLAG_CENTER_X | UI_FLAG_CENTER_Y );
		m_pRebuildInventoryWindow->SetTitleName( ID2GAMEINTEXT("REBUILDINVENTORY_WINDOW_TITLE") );
		RegisterControl( m_pRebuildInventoryWindow, true );
		ShowGroupFocus( REBUILDINVENTORY_WINDOW );
		HideGroup( REBUILDINVENTORY_WINDOW );
	}

	{	// ITEMREBUILD_MARK
		m_pItemGarbageWindow = new CItemGarbage;
		m_pItemGarbageWindow->Create( ITEM_GARBAGE_WINDOW, "BASIC_WINDOW", UI_FLAG_XSIZE | UI_FLAG_YSIZE );
		m_pItemGarbageWindow->CreateBaseWindowLightGray( "ITEM_GARBAGE_WINDOW", NULL );
		m_pItemGarbageWindow->CreateSubControl();
		m_pItemGarbageWindow->ResetAlignFlag();
		m_pItemGarbageWindow->SetAlignFlag( UI_FLAG_CENTER_X | UI_FLAG_CENTER_Y );
		m_pItemGarbageWindow->SetTitleName( ID2GAMEINTEXT("ITEMGARBAGE_WINDOW_TITLE") );
		RegisterControl( m_pItemGarbageWindow, true );
		ShowGroupFocus( ITEM_GARBAGE_WINDOW );
	}

	{
		m_pGarbageInventoryWindow = new CGarbageInventoryWindow;
		m_pGarbageInventoryWindow->Create( GARBAGEINVENTORY_WINDOW, "BASIC_WINDOW", UI_FLAG_XSIZE | UI_FLAG_YSIZE );
		//m_pGarbageInventoryWindow->CreateBaseWindowLightGray( "GARBAGEINVENTORY_WINDOW", NULL );
		m_pGarbageInventoryWindow->CreateBaseWindowLightGray( "TRADEINVENTORY_WINDOW", NULL );
		m_pGarbageInventoryWindow->CreateSubControl();
		m_pGarbageInventoryWindow->ResetAlignFlag();
		m_pGarbageInventoryWindow->SetAlignFlag( UI_FLAG_CENTER_X | UI_FLAG_CENTER_Y );
		m_pGarbageInventoryWindow->SetTitleName( ID2GAMEINTEXT("GARBAGEINVENTORY_WINDOW_TITLE") );
		RegisterControl( m_pGarbageInventoryWindow, true );
		ShowGroupFocus( GARBAGEINVENTORY_WINDOW );
		HideGroup( GARBAGEINVENTORY_WINDOW );
	}

	

	{
	
		m_pPetRebirthDialogue = new CPetRebirthDialogue;	// Monster7j
		m_pPetRebirthDialogue->Create ( PET_REBIRTH_DIALOGUE,"BASIC_WINDOW",  UI_FLAG_XSIZE | UI_FLAG_YSIZE | UI_FLAG_CENTER_X | UI_FLAG_CENTER_Y);
		m_pPetRebirthDialogue->CreateBaseWindowLightGray ( "PET_REBIRTH_DIALOGUE", (char*)ID2GAMEWORD("PET_REBIRTH_NAME_STATIC") );
		m_pPetRebirthDialogue->CreateSubControl ();
		RegisterControl ( m_pPetRebirthDialogue ,true);
		ShowGroupFocus ( PET_REBIRTH_DIALOGUE );
	}

	{
		m_pGambleBox = new CGambleBox;	// Monster7j
		m_pGambleBox->Create ( GAMBLE_DIALOGUE,"BASIC_WINDOW",  UI_FLAG_XSIZE | UI_FLAG_YSIZE | UI_FLAG_CENTER_X | UI_FLAG_CENTER_Y);
		m_pGambleBox->CreateBaseWindowLightGray ( "GAMBLE_DIALOGUE", (char*)ID2GAMEWORD("GAMBLE_NAME_STATIC") );
		m_pGambleBox->CreateSubControl ();
		RegisterControl ( m_pGambleBox ,true);
		ShowGroupFocus ( GAMBLE_DIALOGUE );
	}
	
	{
		m_pGambleSelectBox = new CGambleSelectBox;	// Monster7j
		m_pGambleSelectBox->Create ( GAMBLE_SELECT_DIALOGUE,"BASIC_WINDOW",  UI_FLAG_XSIZE | UI_FLAG_YSIZE | UI_FLAG_CENTER_X | UI_FLAG_CENTER_Y);
		m_pGambleSelectBox->CreateBaseWindowLightGray ( "GAMBLE_SELECT_DIALOGUE", (char*)ID2GAMEWORD("GAMBLE_NAME_STATIC") );
		m_pGambleSelectBox->CreateSubControl ();
		RegisterControl ( m_pGambleSelectBox ,true);
		ShowGroupFocus ( GAMBLE_SELECT_DIALOGUE );
	}

	{
		m_pGambleAgainBox = new CGambleAgainBox;	// Monster7j
		m_pGambleAgainBox->Create ( GAMBLE_AGAIN_DIALOGUE,"BASIC_WINDOW",  UI_FLAG_XSIZE | UI_FLAG_YSIZE | UI_FLAG_CENTER_X | UI_FLAG_CENTER_Y);
		m_pGambleAgainBox->CreateBaseWindowLightGray ( "GAMBLE_AGAIN_DIALOGUE", (char*)ID2GAMEWORD("GAMBLE_NAME_STATIC") );
		m_pGambleAgainBox->CreateSubControl ();
		RegisterControl ( m_pGambleAgainBox ,true);
		ShowGroupFocus ( GAMBLE_AGAIN_DIALOGUE );
	}
	
	{
		m_pGambleAnimationBox = new CGambleAnimationBox;
		m_pGambleAnimationBox->CreateEx( GAMBLE_ANIMATION_DIALOGUE, "GAMBLE_ANIMATION_DIALOGUE" );
		m_pGambleAnimationBox->CreateSubControl();
		RegisterControl( m_pGambleAnimationBox );
		ShowGroupFocus ( GAMBLE_ANIMATION_DIALOGUE );
	}

	{
		m_pPetSkinMixImage = new CPetSkinMixImage;
		m_pPetSkinMixImage->CreateEx( PETSKIN_MIX_IMAGE_WINDOW, "PETSKIN_MIX_IMAGE_WINDOW" );
		m_pPetSkinMixImage->CreateSubControl();
		m_pPetSkinMixImage->SetAlignFlag ( UI_FLAG_CENTER_Y | UI_FLAG_CENTER_X );
		RegisterControl( m_pPetSkinMixImage );
		ShowGroupFocus ( PETSKIN_MIX_IMAGE_WINDOW );
	}

	{
		m_pGambleResultOddBox = new CGambleResultOddBox;
		m_pGambleResultOddBox->CreateEx( GAMBLE_RESULT_ODD_DIALOGUE, "GAMBLE_RESULT_ODD_DIALOGUE" );
		m_pGambleResultOddBox->CreateSubControl();
		RegisterControl( m_pGambleResultOddBox );
		ShowGroupFocus ( GAMBLE_RESULT_ODD_DIALOGUE );
	}

	{
		m_pGambleResultEvenBox = new CGambleResultEvenBox;
		m_pGambleResultEvenBox->CreateEx( GAMBLE_RESULT_EVEN_DIALOGUE, "GAMBLE_RESULT_EVEN_DIALOGUE" );
		m_pGambleResultEvenBox->CreateSubControl();
		RegisterControl( m_pGambleResultEvenBox );
		ShowGroupFocus ( GAMBLE_RESULT_EVEN_DIALOGUE );
	}

	{
		m_pBusWindow = new CBusWindow;
		m_pBusWindow->Create ( BUS_WINDOW, "BASIC_WINDOW", UI_FLAG_XSIZE | UI_FLAG_YSIZE );
		m_pBusWindow->CreateBaseWindowLightGray ( "BUS_WINDOW", (char*)ID2GAMEWORD("BUS_WINDOW_NAME_STATIC") );
		//m_pBusWindow->CreateBaseWindowBlack ( "BUS_WINDOW", (char*)ID2GAMEWORD("BUS_WINDOW_NAME_STATIC") );
		m_pBusWindow->CreateSubControl ();
		m_pBusWindow->ResetAlignFlag ();
		RegisterControl ( m_pBusWindow, true );
		ShowGroupFocus ( BUS_WINDOW );
	}

	{
		m_pAcademyConftDisplay = new CAcademyConftDisplay;
		m_pAcademyConftDisplay->Create ( ACADEMY_CONFT_DISPLAY, "ACADEMY_CONFT_DISPLAY", UI_FLAG_CENTER_X );
		m_pAcademyConftDisplay->CreateSubControl ();
		RegisterControl ( m_pAcademyConftDisplay );
		ShowGroupTop ( ACADEMY_CONFT_DISPLAY );
		HideGroup ( ACADEMY_CONFT_DISPLAY );
	}

	{	//	?????????? ????
		m_pItemBankWindow = new CItemBankWindow;		
		m_pItemBankWindow->Create ( ITEMBANK_WINDOW, "BASIC_WINDOW", UI_FLAG_XSIZE | UI_FLAG_YSIZE );
		m_pItemBankWindow->CreateBaseWindowLightGray ( "ITEMBANK_WINDOW", (char*)ID2GAMEWORD("ITEMBANK_NAME_STATIC") );
		m_pItemBankWindow->CreateSubControl ();
		m_pItemBankWindow->SetAlignFlag ( UI_FLAG_CENTER_Y | UI_FLAG_RIGHT );
		RegisterControl ( m_pItemBankWindow, true );
		ShowGroupFocus ( ITEMBANK_WINDOW );
	}

	{
		/*11-7-23, ItemShop Reworked w/ Gift & Discount - ufdev*/
		CItemShopLayoutWindow* shop = new CItemShopLayoutWindow;
		m_pItemShopWindow = shop;
		m_pItemShopWindow->Create ( ITEMSHOP_WINDOW_RN, "BASIC_WINDOW", UI_FLAG_XSIZE | UI_FLAG_YSIZE );
		m_pItemShopWindow->CreateBaseWindowLightGray ( "ITEMSHOP_WINDOW_RN", (char*)ID2GAMEWORD("ITEMSHOP_NAME_STATIC") );
		shop->CreateSubControl ();
		m_pItemShopWindow->SetAlignFlag ( UI_FLAG_CENTER_Y | UI_FLAG_RIGHT );
		RegisterControl ( m_pItemShopWindow, true );
		HideGroup ( ITEMSHOP_WINDOW_RN );

		m_pItemShopGiftWindow = new CItemShopGiftWindow;
		m_pItemShopGiftWindow->Create ( ITEMSHOP_GIFT_WINDOW, "BASIC_WINDOW", UI_FLAG_XSIZE | UI_FLAG_YSIZE );
		m_pItemShopGiftWindow->CreateBaseWindowBlackNoClose ( "ITEMSHOP_GIFT_WINDOW", "" );
		m_pItemShopGiftWindow->CreateSubControl ();
		m_pItemShopGiftWindow->SetAlignFlag ( UI_FLAG_CENTER_X | UI_FLAG_CENTER_Y );
		RegisterControl ( m_pItemShopGiftWindow, true );
		ShowGroupFocus ( ITEMSHOP_GIFT_WINDOW );
	}

#if defined(VN_PARAM) //vietnamtest%%%
	{	//	?????? ???? ???? ????????
		m_pVNGainSysInventory = new CVNGainSysInventory;		
		m_pVNGainSysInventory->Create ( VNGAINSYS_WINDOW, "BASIC_WINDOW", UI_FLAG_XSIZE | UI_FLAG_YSIZE );
		m_pVNGainSysInventory->CreateBaseWindowLightGray ( "VNGAINSYS_WINDOW", (char*)ID2GAMEWORD("VNGAINSYSTEM_NAME_STATIC") );
		m_pVNGainSysInventory->CreateSubControl ();
		m_pVNGainSysInventory->SetAlignFlag ( UI_FLAG_CENTER_Y | UI_FLAG_RIGHT );
		RegisterControl ( m_pVNGainSysInventory, true );
		ShowGroupFocus ( VNGAINSYS_WINDOW );
//		HideGroup ( VNGAINSYS_WINDOW );
	}

	{	//	?????? ???? ???? ??????
		m_pVNGainSysGauge = new CVNGainSysGauge;		
		m_pVNGainSysGauge->Create ( VNGAINSYS_GAUGE_WINDOW, "VNGAINSYS_GAUGE_WINDOW", UI_FLAG_RIGHT );
		m_pVNGainSysGauge->CreateSubControl ();
		RegisterControl ( m_pVNGainSysGauge );
		ShowGroupBottom ( VNGAINSYS_GAUGE_WINDOW );
//		ShowGroupFocus ( VNGAINSYS_GAUGE_WINDOW );
	}
#endif

	
	{	
		m_pPrivateMarketWindow = new CPrivateMarketWindow;		
		m_pPrivateMarketWindow->Create ( PRIVATE_MARKET_WINDOW, "BASIC_WINDOW", UI_FLAG_XSIZE | UI_FLAG_YSIZE );
		m_pPrivateMarketWindow->CreateBaseWindowLightGray ( "PRIVATE_MARKET_WINDOW", (char*)ID2GAMEWORD("PRIVATE_MARKET_NAME_STATIC") );
		m_pPrivateMarketWindow->CreateSubControl ();
		m_pPrivateMarketWindow->SetAlignFlag ( UI_FLAG_CENTER_Y | UI_FLAG_RIGHT );
		RegisterControl ( m_pPrivateMarketWindow, true );
		ShowGroupFocus ( PRIVATE_MARKET_WINDOW );
		HideGroup ( PRIVATE_MARKET_WINDOW );
	}

	{
		m_pStorageChargeCard = new CStorageChargeCard;
		m_pStorageChargeCard->Create ( STORAGE_CHARGE_CARD, "STORAGE_CHARGE_CARD", UI_FLAG_CENTER_X | UI_FLAG_CENTER_Y );
		m_pStorageChargeCard->CreateSubControl ();
		RegisterControl ( m_pStorageChargeCard );
		ShowGroupFocus ( STORAGE_CHARGE_CARD );
	}

	{
		m_pRebirthDialogue = new CRebirthDialogue;
		m_pRebirthDialogue->Create ( REBIRTH_DIALOGUE, "REBIRTH_DIALOGUE", UI_FLAG_CENTER_X | UI_FLAG_CENTER_Y );
		m_pRebirthDialogue->CreateSubControl ();
		RegisterControl ( m_pRebirthDialogue );
		ShowGroupFocus ( REBIRTH_DIALOGUE );
	}

	{
		CWarningMsg* pWarningMsg = new CWarningMsg;
		pWarningMsg->CreateEx( WARNING_MSG_WINDOW, "WARNING_MSG_WINDOW" );
		pWarningMsg->CreateSubControl();
		RegisterControl( pWarningMsg );
	}

	{
		m_pCountMsgWindow = new CCountMsg;
		m_pCountMsgWindow->Create( COUNT_MSG_WINDOW, "COUNT_MSG_WINDOW", UI_FLAG_CENTER_Y );
		m_pCountMsgWindow->CreateSubControl();
		RegisterControl( m_pCountMsgWindow );
	}

	{
		m_pPrivateMarketMake = new CPrivateMarketMake;
		m_pPrivateMarketMake->Create ( PRIVATE_MARKET_MAKE, "PRIVATE_MARKET_MAKE", UI_FLAG_CENTER_X | UI_FLAG_CENTER_Y );
		m_pPrivateMarketMake->CreateSubControl ();
		RegisterControl ( m_pPrivateMarketMake );
		ShowGroupFocus ( PRIVATE_MARKET_MAKE );		

		m_pClubMake = new CClubMake;
		m_pClubMake->Create ( CLUB_MAKE, "PRIVATE_MARKET_MAKE", UI_FLAG_CENTER_X | UI_FLAG_CENTER_Y );
		m_pClubMake->CreateSubControl ();
		RegisterControl ( m_pClubMake );
		ShowGroupFocus ( CLUB_MAKE );		
	}

	{
		m_pQuestionItemDisplay = new CQuestionItemDisplay;		
		m_pQuestionItemDisplay->Create ( QUESTION_ITEM_DISPLAY, "QUESTION_ITEM_DISPLAY" );
		m_pQuestionItemDisplay->CreateSubControl ();
		RegisterControl ( m_pQuestionItemDisplay );
		ShowGroupTop ( QUESTION_ITEM_DISPLAY );
	}

	{
		m_pPKComboDisplay = new CPKComboDisplay;
		m_pPKComboDisplay->Create ( PK_COMBO_DISPLAY, "PK_COMBO_DISPLAY" );
		m_pPKComboDisplay->CreateSubControl();
		RegisterControl ( m_pPKComboDisplay );
		ShowGroupTop ( PK_COMBO_DISPLAY );
		//HideGroup ( PK_COMBO_DISPLAY );
	}

	{
		m_pConftConfirm = new CConftConfirm;
		m_pConftConfirm->Create ( CONFT_CONFIRM, "CONFT_CONFIRM", UI_FLAG_CENTER_X | UI_FLAG_CENTER_Y );
		m_pConftConfirm->CreateSubControl ();
		RegisterControl ( m_pConftConfirm );
		ShowGroupTop ( CONFT_CONFIRM );
		HideGroup ( CONFT_CONFIRM );
	}

	{	//	??
		m_pPetWindow = new CPetWindow;
		m_pPetWindow->Create ( PET_WINDOW, "BASIC_WINDOW", UI_FLAG_XSIZE | UI_FLAG_YSIZE );
		m_pPetWindow->CreateBaseWindowLightGray ( "RN_PET_WINDOW", (char*)ID2GAMEWORD("PET_NAME_STATIC") );
		m_pPetWindow->CreateSubControl ();
		m_pPetWindow->SetAlignFlag ( UI_FLAG_CENTER_Y );
		RegisterControl ( m_pPetWindow, true );
		ShowGroupFocus ( PET_WINDOW );

		CPetSkillWindow* pPetSkillWindow = new CPetSkillWindow;
		pPetSkillWindow->Create ( PET_SKILL_WINDOW, "BASIC_WINDOW", UI_FLAG_XSIZE | UI_FLAG_YSIZE );
		pPetSkillWindow->CreateBaseWindowLightGray ( "PET_SKILL_WINDOW", (char*)ID2GAMEWORD("PET_NAME_STATIC", 1) );
		pPetSkillWindow->CreateSubControl ();
		pPetSkillWindow->SetAlignFlag ( UI_FLAG_CENTER_Y | UI_FLAG_RIGHT );
		RegisterControl( pPetSkillWindow, true );
		ShowGroupFocus( PET_SKILL_WINDOW );
	}

	{	// ???? 
		
		m_pVehicleWindow = new CVehicleWindow;
		m_pVehicleWindow->Create ( VEHICLE_WINDOW, "BASIC_WINDOW", UI_FLAG_XSIZE | UI_FLAG_YSIZE );
		m_pVehicleWindow->CreateBaseWindowLightGray ( "RN_VEHICLE_WINDOW", (char*)ID2GAMEWORD("VEHICLE_NAME_STATIC",0 ) );
		m_pVehicleWindow->CreateSubControl ();
		m_pVehicleWindow->SetAlignFlag ( UI_FLAG_CENTER_Y );
		RegisterControl ( m_pVehicleWindow, true );
		ShowGroupFocus ( VEHICLE_WINDOW );

	}


	{	// ?????? ????
		m_pShopItemSearchWindow = new CShopItemSearchWindow;
		m_pShopItemSearchWindow->Create ( ITEM_SHOP_SEARCH_WINDOW, "BASIC_WINDOW", UI_FLAG_XSIZE | UI_FLAG_YSIZE );
		m_pShopItemSearchWindow->CreateBaseWindowLightGray ( "ITEM_SHOP_SEARCH_WINDOW", (char*)ID2GAMEWORD("ITEM_SHOP_SEARCH_STATIC",0 ) );
		m_pShopItemSearchWindow->CreateSubControl ();
		m_pShopItemSearchWindow->SetAlignFlag ( UI_FLAG_CENTER_Y | UI_FLAG_CENTER_X );
		RegisterControl ( m_pShopItemSearchWindow, true );
		ShowGroupFocus ( ITEM_SHOP_SEARCH_WINDOW );
	
		// ?????? ???? ????
		m_pItemSearchResultWindow = new CItemSearchResultWindow;
		m_pItemSearchResultWindow->Create ( ITEM_SEARCH_RESULT_WINDOW, "BASIC_WINDOW", UI_FLAG_XSIZE | UI_FLAG_YSIZE );
		m_pItemSearchResultWindow->CreateBaseWindowLightGray ( "ITEM_SEARCH_RESULT_WINDOW", (char*)ID2GAMEWORD("ITEM_SHOP_SEARCH_STATIC",0 ) );
		m_pItemSearchResultWindow->CreateSubControl ();
		m_pItemSearchResultWindow->SetAlignFlag ( UI_FLAG_CENTER_Y | UI_FLAG_CENTER_X );
		RegisterControl ( m_pItemSearchResultWindow, true );
		ShowGroupFocus ( ITEM_SEARCH_RESULT_WINDOW );
	}


	{
		m_pBasicInfoViewDummy = new CUIControl;
        m_pBasicInfoViewDummy->Create ( NO_ID, "BASIC_INFO_VIEW" );
		RegisterControl ( m_pBasicInfoViewDummy );
		m_pBasicInfoViewDummy->SetVisibleSingle( FALSE );

		m_pLeftTopGroupDummy = new CUIControl;
//#ifndef CH_PARAM // ???? ?????????? ????
		m_pLeftTopGroupDummy->Create( NO_ID, "LEFTTOP_CONTROL_GROUP" );
//#else
//		m_pLeftTopGroupDummy->Create( NO_ID, "BASIC_QUICK_SKILL_SLOT" );
//#endif
		RegisterControl ( m_pLeftTopGroupDummy );
		m_pLeftTopGroupDummy->SetVisibleSingle( FALSE );

	}

/* // ???? ?????????? ????
#ifdef CH_PARAM
		m_pBasicPotionTrayDummy = new CUIControl;
		m_pBasicPotionTrayDummy->CreateEx( NO_ID, "LEFTTOP_CONTROL_GROUP" );
		RegisterControl ( m_pBasicPotionTrayDummy );
		m_pBasicPotionTrayDummy->SetVisibleSingle( FALSE );

		m_pQuestAlarmDummy = new CUIControl;
		m_pQuestAlarmDummy->Create( NO_ID, "QUEST_ALARM", UI_FLAG_RIGHT | UI_FLAG_BOTTOM );
		RegisterControl( m_pQuestAlarmDummy );
		m_pQuestAlarmDummy->SetVisibleSingle( FALSE );
#endif
*/

#if defined( TH_PARAM ) || defined( MYE_PARAM ) || defined(MY_PARAM)
	{	// ???? ?????????? ???
		m_pThaiCCafeMark = new CThaiCCafeMark;		
		m_pThaiCCafeMark->Create ( THAI_CCAFE_MARK, "THAI_CCAFE_MARK", UI_FLAG_RIGHT );
		m_pThaiCCafeMark->CreateSubControl ();
		RegisterControl ( m_pThaiCCafeMark );
		ShowGroupBottom ( THAI_CCAFE_MARK );	
	}
#endif

#if defined ( JP_PARAM ) || defined ( _RELEASED )
	{
		// ItemShopIcon
		m_pItemShopIconMan = new CItemShopIconMan;
		m_pItemShopIconMan->Create ( ITEM_SHOP_ICON_MAN, "ITEM_SHOP_ICON_MAN" );		
		RegisterControl ( m_pItemShopIconMan );
		ShowGroupBottom ( ITEM_SHOP_ICON_MAN );
	}
#endif 

	{
		m_pAttendanceBookWindow = new CAttendanceBookWindow;
		m_pAttendanceBookWindow->Create ( ATTENDANCE_BOOK_WINDOW, "BASIC_WINDOW", UI_FLAG_XSIZE | UI_FLAG_YSIZE );
		m_pAttendanceBookWindow->CreateBaseWindowLightGray ( "ATTENDANCE_BOOK_WINDOW", (char*)ID2GAMEWORD("ATTENDANCE_BOOK", 0) );
		m_pAttendanceBookWindow->CreateSubControl ();
		m_pAttendanceBookWindow->SetAlignFlag ( UI_FLAG_CENTER_Y | UI_FLAG_CENTER_X );
		RegisterControl ( m_pAttendanceBookWindow, true );
		ShowGroupFocus ( ATTENDANCE_BOOK_WINDOW );	
	}


	{
		CFaceStyleCard * pFaceChangeWindow = new CFaceStyleCard;
		pFaceChangeWindow->Create( FACE_CHANGE_WINDOW, "BASIC_WINDOW", UI_FLAG_XSIZE | UI_FLAG_YSIZE );
		pFaceChangeWindow->CreateBaseWindowLightGray( "FACESTYLECARD_WINDOW", NULL );
		pFaceChangeWindow->CreateSubControl();
		pFaceChangeWindow->SetAlignFlag ( UI_FLAG_CENTER_X | UI_FLAG_CENTER_Y );
		pFaceChangeWindow->SetTitleName( (char*)ID2GAMEWORD("FACE_CHANGE_WINDOW_TITLE") );
		
		RegisterControl( pFaceChangeWindow );
	}

	{
		m_pMapRequireCheckWindow = new CMapRequireCheck;
		m_pMapRequireCheckWindow->Create ( MAP_REQUIRE_CHECK, "MAP_REQUIRE_CHECK_DIALOGUE", UI_FLAG_CENTER_X | UI_FLAG_CENTER_Y );
		m_pMapRequireCheckWindow->CreateSubControl ();
		RegisterControl ( m_pMapRequireCheckWindow );
		ShowGroupFocus ( MAP_REQUIRE_CHECK );
	}


	{
		m_pClubBattleModalWindow = new CClubBattleModal;
		m_pClubBattleModalWindow->Create( CLUB_BATTLE_MODAL_WINDOW, "BASIC_WINDOW", UI_FLAG_XSIZE | UI_FLAG_YSIZE );
		m_pClubBattleModalWindow->CreateBaseWindowLightGray( "CLUB_BATTLE_MODAL_WINDOW", NULL );
		m_pClubBattleModalWindow->CreateSubControl();
		m_pClubBattleModalWindow->SetAlignFlag ( UI_FLAG_CENTER_X | UI_FLAG_CENTER_Y );
		m_pClubBattleModalWindow->SetTitleName( (char*)ID2GAMEWORD("CLUB_BATTLE_MODAL_WINDOW_TITLE") );
		
		RegisterControl( m_pClubBattleModalWindow );

	}

	{
		m_pTaxiWindow = new CTaxiWindow;
		m_pTaxiWindow->Create ( TAXI_WINDOW, "BASIC_WINDOW", UI_FLAG_XSIZE | UI_FLAG_YSIZE );
		m_pTaxiWindow->CreateBaseWindowLightGray ( "TAXI_WINDOW", (char*)ID2GAMEWORD("TAXI_WINDOW_NAME_STATIC") );
		m_pTaxiWindow->CreateSubControl ();
		m_pTaxiWindow->ResetAlignFlag ();
		RegisterControl ( m_pTaxiWindow, true );
		ShowGroupFocus ( TAXI_WINDOW );
	}

	{	// ITEMREBUILD_MARK
		m_pItemMixWindow = new CItemMixWindow;
		m_pItemMixWindow->Create( ITEM_MIX_WINDOW, "BASIC_WINDOW", UI_FLAG_XSIZE | UI_FLAG_YSIZE );
		m_pItemMixWindow->CreateBaseWindowLightGray( "ITEM_MIX_WINDOW", NULL );
		m_pItemMixWindow->CreateSubControl();
		m_pItemMixWindow->ResetAlignFlag();
		m_pItemMixWindow->SetAlignFlag( UI_FLAG_CENTER_X | UI_FLAG_CENTER_Y );
		m_pItemMixWindow->SetTitleName( ID2GAMEINTEXT("ITEM_MIX_WINDOW_TITLE") );
		RegisterControl( m_pItemMixWindow, true );
		ShowGroupFocus( ITEM_MIX_WINDOW );
	}

	{
		m_pItemMixInvenWindow = new CItemMixInvenWindow;
		m_pItemMixInvenWindow->Create( ITEM_MIX_INVEN_WINDOW, "BASIC_WINDOW", UI_FLAG_XSIZE | UI_FLAG_YSIZE );
		m_pItemMixInvenWindow->CreateBaseWindowLightGray( "ITEM_MIX_INVEN_WINDOW", NULL );
		m_pItemMixInvenWindow->CreateSubControl();
		m_pItemMixInvenWindow->ResetAlignFlag();
		m_pItemMixInvenWindow->SetAlignFlag( UI_FLAG_CENTER_X | UI_FLAG_CENTER_Y );
		m_pItemMixInvenWindow->SetTitleName( ID2GAMEINTEXT("ITEM_MIX_INVEN_WINDOW_TITLE") );
		RegisterControl( m_pItemMixInvenWindow, true );
		ShowGroupFocus( ITEM_MIX_INVEN_WINDOW );
		HideGroup( ITEM_MIX_INVEN_WINDOW );
	}

	{
		m_pGatherGauge = new CGatherGauge;
		m_pGatherGauge->Create ( GATHER_GAUGE, "GATHER_GAUGE", UI_FLAG_CENTER_X );
		m_pGatherGauge->CreateSubControl ();
		RegisterControl ( m_pGatherGauge );
		ShowGroupBottom ( GATHER_GAUGE );
		HideGroup ( GATHER_GAUGE );
	}

	{
		m_pPKRankNotification = new CPKRankNotification;
		m_pPKRankNotification->Create ( PK_NOTIFICATION, "PK_RANK_NOTIFICATION", UI_FLAG_RIGHT );
		m_pPKRankNotification->CreateSubControl ();
		RegisterControl ( m_pPKRankNotification );
		ShowGroupBottom ( PK_NOTIFICATION );
	}

	{   /*npc shop, Juver, 2017/07/25 */
		m_pNPCShopWindow = new CNPCShopWindow;
		m_pNPCShopWindow->Create( NPC_SHOP_WINDOW, "BASIC_WINDOW", UI_FLAG_XSIZE | UI_FLAG_YSIZE );
		m_pNPCShopWindow->CreateBaseWindowLightGray( "NPCSHOP_WINDOW", NULL );
		m_pNPCShopWindow->CreateSubControl();
		m_pNPCShopWindow->ResetAlignFlag();
		m_pNPCShopWindow->SetAlignFlag( UI_FLAG_CENTER_X | UI_FLAG_CENTER_Y );
		m_pNPCShopWindow->SetTitleName( ID2GAMEWORD("NPC_SHOP_TEXT", 0) );
		RegisterControl( m_pNPCShopWindow, true );
		ShowGroupFocus( NPC_SHOP_WINDOW );
		HideGroup( NPC_SHOP_WINDOW );
	}

	{	/*item preview, Juver, 2017/07/27 */
		m_pItemPreviewWindow = new CItemPreviewWindow;
		m_pItemPreviewWindow->Create( ITEMPREVIEW_WINDOW, "BASIC_WINDOW", UI_FLAG_XSIZE | UI_FLAG_YSIZE );
		m_pItemPreviewWindow->CreateBaseWindowLightGray( "ITEMPREVIEW_WINDOW", NULL );
		m_pItemPreviewWindow->CreateSubControl ();
		m_pItemPreviewWindow->ResetAlignFlag ();
		m_pItemPreviewWindow->SetTitleName( ID2GAMEWORD("ITEMPREVIEW_TITLE", 0 ) );
		RegisterControl ( m_pItemPreviewWindow );
		ShowGroupFocus ( ITEMPREVIEW_WINDOW );
		HideGroup ( ITEMPREVIEW_WINDOW );
	}


	{	/*vehicle booster system, Juver, 2017/08/11 */
		m_pVehicleBoosterDisplay = new CVehicleBoosterDisplay;
		m_pVehicleBoosterDisplay->Create ( VEHICLE_BOOSTER_DISPLAY, "RN_BOOSTER_DISPLAY", UI_FLAG_RIGHT | UI_FLAG_BOTTOM );
		m_pVehicleBoosterDisplay->CreateSubControl ();
		RegisterControl ( m_pVehicleBoosterDisplay );
		ShowGroupBottom ( VEHICLE_BOOSTER_DISPLAY );
		HideGroup ( VEHICLE_BOOSTER_DISPLAY);
	}

	{	/*box contents, Juver, 2017/08/30 */
		m_pInfoBoxContents = new CInfoBoxContents;
		m_pInfoBoxContents->Create ( INFO_BOX_CONTENTS, "INFO_BOX_CONTENTS", UI_FLAG_CENTER_X | UI_FLAG_CENTER_Y );
		m_pInfoBoxContents->CreateSubControl ();		
		RegisterControl ( m_pInfoBoxContents );
		ShowGroupFocus ( INFO_BOX_CONTENTS );
		HideGroup ( INFO_BOX_CONTENTS );
	}

	{   /* Competition UI, Juver, 2017/08/24 */
		m_pCompetitionWindow = new CCompetitionWindow;
		m_pCompetitionWindow->Create ( COMPETITION_WINDOW, "BASIC_WINDOW", UI_FLAG_XSIZE | UI_FLAG_YSIZE );
		m_pCompetitionWindow->CreateBaseWindowLightGray ( "COMPETITION_WINDOW", (char*)ID2GAMEWORD("COMPETITION_WINDOW", 0 ) );
		m_pCompetitionWindow->CreateSubControl ();
		m_pCompetitionWindow->ResetAlignFlag();
		m_pCompetitionWindow->SetAlignFlag( UI_FLAG_CENTER_X | UI_FLAG_CENTER_Y );
		RegisterControl ( m_pCompetitionWindow );
		ShowGroupFocus ( COMPETITION_WINDOW, true );
		HideGroup ( COMPETITION_WINDOW );
	}

	{
		CGMConsoleWindow* console = new CGMConsoleWindow;
		console->Create(GM_CONSOLE_WINDOW, "BASIC_WINDOW", UI_FLAG_XSIZE | UI_FLAG_YSIZE);
		console->CreateBaseWindowBlack("COMPETITION_WINDOW", const_cast<char*>(GMConsoleText::Title));
		console->CreateSubControl();
		console->ResetAlignFlag();
		console->SetAlignFlag(UI_FLAG_CENTER_X | UI_FLAG_CENTER_Y);
		RegisterControl(console);
		HideGroup(GM_CONSOLE_WINDOW);
	}

	if ( RANPARAM::bFeatureDungeon && (RANPARAM::bFeatureMonsterHunt || RANPARAM::bFeatureAbyssInvasion) )
	{
        CDungeonWindow* dungeon = new CDungeonWindow;
        dungeon->Create(DUNGEON_WINDOW, "BASIC_WINDOW", UI_FLAG_XSIZE | UI_FLAG_YSIZE);
        dungeon->CreateBaseWindowLightGray("DUNGEON_WINDOW", const_cast<char*>(CDungeonWindow::Title()));
        dungeon->CreateSubControl();
        dungeon->ResetAlignFlag();
        dungeon->SetAlignFlag(UI_FLAG_CENTER_X | UI_FLAG_CENTER_Y);
        RegisterControl(dungeon);
        ShowGroupFocus(DUNGEON_WINDOW, true);
        HideGroup(DUNGEON_WINDOW);

		CInstanceDungeonTimer* pTimer = new CInstanceDungeonTimer;
		pTimer->Create( INSTANCE_DUNGEON_TIMER, "INSTANCE_DUNGEON_TIMER", UI_FLAG_CENTER_X );
		pTimer->CreateSubControl();
		RegisterControl( pTimer );
		ShowGroupTop( INSTANCE_DUNGEON_TIMER );
	}

	if ( RANPARAM::bUseAutoPilot || (RANPARAM::bFeatureDungeon && (RANPARAM::bFeatureMonsterHunt || RANPARAM::bFeatureAbyssInvasion)) )
	{
        CDungeonLauncherButton* dungeonButton = new CDungeonLauncherButton;
        dungeonButton->Create(DUNGEON_LAUNCHER_BUTTON, "DUNGEON_LAUNCHER_BUTTON", UI_FLAG_CENTER_X | UI_FLAG_BOTTOM);
        dungeonButton->CreateSubControl();
        RegisterControl(dungeonButton);
        ShowGroupBottom(DUNGEON_LAUNCHER_BUTTON);
	}

	{	/*extra notice, Juver, 2017/06/28 */
		m_pExtraNotice = new CExtraNotice;
		m_pExtraNotice->Create ( EXTRA_NOTICE, "EXTRA_NOTICE", UI_FLAG_CENTER_X );
		m_pExtraNotice->CreateSubControl ();		
		RegisterControl ( m_pExtraNotice );
		ShowGroupTop ( EXTRA_NOTICE );
		HideGroup ( EXTRA_NOTICE );
	}


	{
		/*pvp tyranny, Juver, 2017/08/25 */
		m_pPVPTyrannyTowerCapture = new CPVPTyrannyTowerCapture;
		m_pPVPTyrannyTowerCapture->Create( PVP_TYRANNY_TOWER_CAPTURE, "TYRANNY_TOWER_CAPTURE", UI_FLAG_CENTER_X );
		m_pPVPTyrannyTowerCapture->CreateSubControl ();
		RegisterControl ( m_pPVPTyrannyTowerCapture );
		ShowGroupBottom ( PVP_TYRANNY_TOWER_CAPTURE );
		HideGroup ( PVP_TYRANNY_TOWER_CAPTURE );

		m_pPVPTyrannyTowerCaptureDummy = new CUIControl;
		m_pPVPTyrannyTowerCaptureDummy->Create ( NO_ID, "TYRANNY_TOWER_CAPTURE", UI_FLAG_CENTER_X );
		RegisterControl ( m_pPVPTyrannyTowerCaptureDummy );
		m_pPVPTyrannyTowerCaptureDummy->SetVisibleSingle( FALSE );

		m_pRebirthDialogueTyranny = new CPVPTyrannyRebirthDialogue;
		m_pRebirthDialogueTyranny->Create ( REBIRTH_DIALOGUE_TYRANNY, "TYRANNY_FORCE_REBIRTH", UI_FLAG_CENTER_X | UI_FLAG_BOTTOM );
		m_pRebirthDialogueTyranny->CreateSubControl ();
		RegisterControl ( m_pRebirthDialogueTyranny );
		ShowGroupBottom ( REBIRTH_DIALOGUE_TYRANNY );
		HideGroup ( REBIRTH_DIALOGUE_TYRANNY );

		m_pPVPTyrannyTowerProgress = new CPVPTyrannyTowerProgress;
		m_pPVPTyrannyTowerProgress->Create( PVP_TYRANNY_TOWER_PROGRESS, "TYRANNY_TOWER_PROGRESS" );
		m_pPVPTyrannyTowerProgress->CreateSubControl ();
		RegisterControl ( m_pPVPTyrannyTowerProgress );
		ShowGroupBottom ( PVP_TYRANNY_TOWER_PROGRESS );
		HideGroup ( PVP_TYRANNY_TOWER_PROGRESS );

		for( int i=0; i<TYRANNY_TOWER_SIZE; ++i )
		{
			UIGUID uiguid = PVP_TYRANNY_TOWER_CAPTURE_NOTICE_SG + i; 
			m_pPVPTyrannyNoticeCapture[i] = new CPVPTyrannyCaptureNotice;
			m_pPVPTyrannyNoticeCapture[i]->Create( uiguid , "PROGRESS_DISPLAY_CTF_BACK" , UI_FLAG_CENTER_X );
			m_pPVPTyrannyNoticeCapture[i]->CreateSubControl ( i );
			RegisterControl ( m_pPVPTyrannyNoticeCapture[i] );
			ShowGroupBottom ( uiguid );
			HideGroup ( uiguid );
		}

		for( int i=0; i<TYRANNY_TOWER_SIZE; ++i )
		{
			UIGUID uiguid = PVP_TYRANNY_TOWER_2CAPTURE_NOTICE_SG + i; 
			m_pPVPTyranny2Capture[i] = new CPVPTyranny2CaptureNotice;
			m_pPVPTyranny2Capture[i]->Create( uiguid , "NOTIFY_CTF_SPURT" , UI_FLAG_CENTER_X );
			m_pPVPTyranny2Capture[i]->CreateSubControl ( i );
			RegisterControl ( m_pPVPTyranny2Capture[i] );
			ShowGroupBottom ( uiguid );
			HideGroup ( uiguid );
		}

		m_pPVPTyranny2CaptureOwn = new CPVPTyranny2CaptureNotice;
		m_pPVPTyranny2CaptureOwn->Create( PVP_TYRANNY_TOWER_2CAPTURE_NOTICE_OWN , "NOTIFY_CTF_SPURT" , UI_FLAG_CENTER_X );
		m_pPVPTyranny2CaptureOwn->CreateSubControl( TYRANNY_TOWER_SIZE );
		RegisterControl ( m_pPVPTyranny2CaptureOwn );
		ShowGroupBottom ( PVP_TYRANNY_TOWER_2CAPTURE_NOTICE_OWN );
		HideGroup ( PVP_TYRANNY_TOWER_2CAPTURE_NOTICE_OWN );

		m_pPVPTyrannyRankings = new CPVPTyrannyRankings;
		m_pPVPTyrannyRankings->Create ( PVP_TYRANNY_RANKINGS, "BASIC_WINDOW", UI_FLAG_XSIZE | UI_FLAG_YSIZE );
		m_pPVPTyrannyRankings->CreateBaseWindowLightGray ( "CTF_RESULT_WINDOW", "" );
		m_pPVPTyrannyRankings->CreateSubControl ();
		m_pPVPTyrannyRankings->ResetAlignFlag();
		m_pPVPTyrannyRankings->SetAlignFlag( UI_FLAG_CENTER_X | UI_FLAG_CENTER_Y );
		RegisterControl ( m_pPVPTyrannyRankings );
		ShowGroupFocus ( PVP_TYRANNY_RANKINGS, true );
		HideGroup ( PVP_TYRANNY_RANKINGS );

		m_pPVPTyrannyTopRankings = new CPVPTyrannyTopRankings;
		m_pPVPTyrannyTopRankings->Create ( PVP_TYRANNY_TOPRANKINGS, "BASIC_WINDOW", UI_FLAG_XSIZE | UI_FLAG_YSIZE );
		m_pPVPTyrannyTopRankings->CreateBaseWindowLightGray ( "COMPETITION_TOPRANKING", (char*)ID2GAMEWORD("COMPETITION_TOPRANKING", 1 ) );
		m_pPVPTyrannyTopRankings->CreateSubControl ();
		m_pPVPTyrannyTopRankings->ResetAlignFlag();
		m_pPVPTyrannyTopRankings->SetAlignFlag( UI_FLAG_CENTER_X | UI_FLAG_CENTER_Y );
		RegisterControl ( m_pPVPTyrannyTopRankings );
		ShowGroupFocus ( PVP_TYRANNY_TOPRANKINGS, true );
		HideGroup ( PVP_TYRANNY_TOPRANKINGS );

		m_pPVPTyrannyBattleNoticeStart = new CPVPTyrannyBattleNotice;
		m_pPVPTyrannyBattleNoticeStart->Create( PVP_TYRANNY_BATTLE_START_NOTICE , "PROGRESS_DISPLAY_CTF_BACK1" , UI_FLAG_CENTER_X );
		m_pPVPTyrannyBattleNoticeStart->CreateSubControlStartImage();
		RegisterControl ( m_pPVPTyrannyBattleNoticeStart );
		ShowGroupBottom ( PVP_TYRANNY_BATTLE_START_NOTICE );
		HideGroup ( PVP_TYRANNY_BATTLE_START_NOTICE );

		m_pPVPTyrannyBattleNoticeEnd = new CPVPTyrannyBattleNotice;
		m_pPVPTyrannyBattleNoticeEnd->Create( PVP_TYRANNY_BATTLE_END_NOTICE , "PROGRESS_DISPLAY_CTF_BACK1" , UI_FLAG_CENTER_X );
		m_pPVPTyrannyBattleNoticeEnd->CreateSubControlEndImage();
		RegisterControl ( m_pPVPTyrannyBattleNoticeEnd );
		ShowGroupBottom ( PVP_TYRANNY_BATTLE_END_NOTICE );
		HideGroup ( PVP_TYRANNY_BATTLE_END_NOTICE );
	}


	{  /*item exchange, Juver, 2017/10/12 */
		m_pNPCItemExchangeWindow = new CNPCItemExchangeWindow;
		m_pNPCItemExchangeWindow->Create( NPC_ITEM_EXCHANGE_WINDOW, "BASIC_WINDOW", UI_FLAG_XSIZE | UI_FLAG_YSIZE );
		m_pNPCItemExchangeWindow->CreateBaseWindowLightGray( "NPC_ITEM_EXCHANGE_WINDOW", NULL );
		m_pNPCItemExchangeWindow->CreateSubControl();
		m_pNPCItemExchangeWindow->ResetAlignFlag();
		m_pNPCItemExchangeWindow->SetAlignFlag( UI_FLAG_CENTER_X | UI_FLAG_CENTER_Y );
		m_pNPCItemExchangeWindow->SetTitleName( ID2GAMEWORD("NPC_ITEM_EXCHANGE_TEXT", 0) );
		RegisterControl( m_pNPCItemExchangeWindow, true );
		ShowGroupFocus( NPC_ITEM_EXCHANGE_WINDOW );
		HideGroup( NPC_ITEM_EXCHANGE_WINDOW );
	}


	{  /*product item, Juver, 2017/10/15 */
		m_pProductWindow = new CProductWindow;
		m_pProductWindow->Create( PRODUCT_WINDOW, "BASIC_WINDOW", UI_FLAG_XSIZE | UI_FLAG_YSIZE );
		m_pProductWindow->CreateBaseWindowLightGray( "RAN_PRODUCT_WINDOW_BASE", NULL );
		m_pProductWindow->CreateSubControl();
		m_pProductWindow->ResetAlignFlag();
		m_pProductWindow->SetAlignFlag( UI_FLAG_CENTER_X | UI_FLAG_CENTER_Y );
		m_pProductWindow->SetTitleName( ID2GAMEWORD("RAN_PRODUCT_WINDOW_TEXT", 0 ) );
		RegisterControl( m_pProductWindow, true );
		ShowGroupFocus( PRODUCT_WINDOW );
		HideGroup( PRODUCT_WINDOW );
	}

	{ /*student record ui, Juver, 2017/10/30 */
		m_pStudentRecordWindow = new CStudentRecordWindow;
		m_pStudentRecordWindow->Create( STUDENT_RECORD_WINDOW, "BASIC_WINDOW", UI_FLAG_XSIZE | UI_FLAG_YSIZE );
		m_pStudentRecordWindow->CreateBaseWindowLightGray( "RAN_STUDENTRECORD_WINDOW", NULL );
		m_pStudentRecordWindow->CreateSubControl();
		m_pStudentRecordWindow->ResetAlignFlag();
		m_pStudentRecordWindow->SetAlignFlag( UI_FLAG_CENTER_X | UI_FLAG_CENTER_Y );
		m_pStudentRecordWindow->SetTitleName( ID2GAMEWORD("RAN_STUDENTRECORD_WINDOW_TITLE", 0 ) );
		RegisterControl( m_pStudentRecordWindow, true );
		ShowGroupFocus( STUDENT_RECORD_WINDOW );
		HideGroup( STUDENT_RECORD_WINDOW );
	}
	{
		m_pStudentCodexWindow = new CStudentCodexWindow;
		m_pStudentCodexWindow->Create( STUDENT_CODEX_WINDOW, "BASIC_WINDOW", UI_FLAG_XSIZE | UI_FLAG_YSIZE );
		m_pStudentCodexWindow->CreateBaseWindowLightGray( "RAN_STUDENTRECORD_WINDOW", NULL );
		m_pStudentCodexWindow->CreateSubControl();
		m_pStudentCodexWindow->ResetAlignFlag();
		m_pStudentCodexWindow->SetAlignFlag( UI_FLAG_CENTER_X | UI_FLAG_CENTER_Y );
		m_pStudentCodexWindow->SetTitleName( ID2GAMEWORD("RAN_CODEX_WINDOW_TITLE", 0 ) );
		RegisterControl( m_pStudentCodexWindow, true );
		ShowGroupFocus( STUDENT_CODEX_WINDOW );
		HideGroup( STUDENT_CODEX_WINDOW );
	}

	{ /*activity system, Juver, 2017/11/05 */
		m_pActivityItemWindow = new CActivityItemWindow;
		m_pActivityItemWindow->Create( ACTIVITY_ITEM_WINDOW, "BASIC_WINDOW", UI_FLAG_XSIZE | UI_FLAG_YSIZE );
		m_pActivityItemWindow->CreateBaseWindowLightGray( "RAN_ACTIVITY_SALESITEM_WINDOW", NULL );
		m_pActivityItemWindow->CreateSubControl();
		m_pActivityItemWindow->ResetAlignFlag();
		m_pActivityItemWindow->SetAlignFlag( UI_FLAG_CENTER_X | UI_FLAG_CENTER_Y );
		m_pActivityItemWindow->SetTitleName( ID2GAMEWORD("RAN_ACTIVITY_SALESITEM_TITLE", 0 ) );
		RegisterControl( m_pActivityItemWindow, true );
		ShowGroupFocus( ACTIVITY_ITEM_WINDOW );
		HideGroup( ACTIVITY_ITEM_WINDOW );
	}

	{	/*quest ui, Juver, 2017/11/06 */	
		m_pModernQuestWindow = new CModernQuestWindow;
		m_pModernQuestWindow->Create ( MODERN_QUEST_WINDOW, "BASIC_WINDOW", UI_FLAG_XSIZE | UI_FLAG_YSIZE );
		m_pModernQuestWindow->CreateBaseWindowLightGray ( "RAN_QUEST_WINDOW_LUXES", (char*)ID2GAMEWORD("QUEST_WINDOW_STATIC") );
		m_pModernQuestWindow->CreateSubControl ();
		m_pModernQuestWindow->SetAlignFlag ( UI_FLAG_CENTER_Y | UI_FLAG_RIGHT );		
		RegisterControl ( m_pModernQuestWindow, true );
		ShowGroupFocus ( MODERN_QUEST_WINDOW );
	}

	{	/* Boss View ufdev */
		m_pBossDetailsWindow = new CBossDetailsWindow;
		m_pBossDetailsWindow->Create( BOSS_DETAILS_WINDOW, "BASIC_WINDOW", UI_FLAG_XSIZE | UI_FLAG_YSIZE );
		m_pBossDetailsWindow->CreateBaseWindowLightGray( "BOSS_DETAILS_WINDOW", NULL );
		m_pBossDetailsWindow->CreateSubControl();
		m_pBossDetailsWindow->SetAlignFlag( UI_FLAG_CENTER_X | UI_FLAG_CENTER_Y );
		m_pBossDetailsWindow->SetTitleName( "\xBA\xCD\xCA\xC7\xD4\xC7]");
		RegisterControl( m_pBossDetailsWindow, true );
		ShowGroupFocus( BOSS_DETAILS_WINDOW );

		m_pBossViewerButton = new CBossViewerButton;
		m_pBossViewerButton->Create ( BOSS_VIEWER_BUTTON, "BOSS_VIEWER_BUTTON", UI_FLAG_RIGHT | UI_FLAG_BOTTOM );
		m_pBossViewerButton->CreateSubControl ();
		RegisterControl ( m_pBossViewerButton );
		if ( RANPARAM::bFeatureBossViewer )
		{
			ShowGroupBottom ( BOSS_VIEWER_BUTTON );
		}
		else
		{
			HideGroup ( BOSS_VIEWER_BUTTON );
		}
	}

	{	/*charinfoview , Juver, 2017/11/11 */
		m_pCharacterInfoViewWindow = new CCharacterInfoViewWindow;
		m_pCharacterInfoViewWindow->Create ( CHARACTER_INFO_VIEW_WINDOW, "BASIC_WINDOW", UI_FLAG_XSIZE | UI_FLAG_YSIZE );
		m_pCharacterInfoViewWindow->CreateBaseWindowLightGray ( "RAN_ANOTHER_CHAR_WINDOW", "" );
		m_pCharacterInfoViewWindow->CreateSubControl ();
		m_pCharacterInfoViewWindow->SetAlignFlag ( UI_FLAG_CENTER_Y | UI_FLAG_RIGHT );		
		RegisterControl ( m_pCharacterInfoViewWindow, true );
		ShowGroupFocus ( CHARACTER_INFO_VIEW_WINDOW );
	}

	{	/*bike color , Juver, 2017/11/12 */
		m_pBikeColorWindow = new CBikeColorWindow;
		m_pBikeColorWindow->Create( BIKE_COLOR_WINDOW, "BASIC_WINDOW", UI_FLAG_XSIZE | UI_FLAG_YSIZE );
		m_pBikeColorWindow->CreateBaseWindowLightGray( "RAN_BIKE_COLOR_CHANGE_WINDOW", NULL );
		m_pBikeColorWindow->CreateSubControl();
		m_pBikeColorWindow->SetAlignFlag ( UI_FLAG_CENTER_X | UI_FLAG_CENTER_Y );
		m_pBikeColorWindow->SetTitleName( (char*)ID2GAMEWORD("RAN_BIKE_COLOR_CHANGE_WINDOW", 0 ) );
		RegisterControl( m_pBikeColorWindow );
		ShowGroupFocus( BIKE_COLOR_WINDOW );
		HideGroup( BIKE_COLOR_WINDOW );
	}

	{
		/*pet skill info display, Juver, 2017/12/01 */
		/*dual pet skill, Juver, 2017/12/29 */
		if ( RANPARAM::bFeaturePetSkilDisplay )
		{
			m_pPetSkillInfoDisplay = new CPetSkillInfoDisplay;
			m_pPetSkillInfoDisplay->Create ( PET_SKILL_INFO_DISPLAY, "PET_SKILL_INFO_DISPLAY" );
			m_pPetSkillInfoDisplay->CreateSubControl ();
			RegisterControl ( m_pPetSkillInfoDisplay );
			ShowGroupBottom ( PET_SKILL_INFO_DISPLAY );
			HideGroup( PET_SKILL_INFO_DISPLAY );

			m_pPetSkillInfoDisplay2 = new CPetSkillInfoDisplay2;
			m_pPetSkillInfoDisplay2->Create ( PET_SKILL_INFO_DISPLAY2, "PET_SKILL_INFO_DISPLAY2" );
			m_pPetSkillInfoDisplay2->CreateSubControl ();
			RegisterControl ( m_pPetSkillInfoDisplay2 );
			ShowGroupBottom ( PET_SKILL_INFO_DISPLAY2 );
			HideGroup( PET_SKILL_INFO_DISPLAY2 );
		}
	}

	{	/*change scale card, Juver, 2018/01/03 */
		m_pChangeScaleWindow = new CChangeScaleWindow;
		m_pChangeScaleWindow->Create( CHANGE_SCALE_WINDOW, "BASIC_WINDOW", UI_FLAG_XSIZE | UI_FLAG_YSIZE );
		m_pChangeScaleWindow->CreateBaseWindowLightGray( "RAN_CHANGE_SCALE_WINDOW", NULL );
		m_pChangeScaleWindow->CreateSubControl();
		m_pChangeScaleWindow->SetAlignFlag ( UI_FLAG_CENTER_X | UI_FLAG_CENTER_Y );
		m_pChangeScaleWindow->SetTitleName( (char*)ID2GAMEWORD("RAN_CHANGE_SCALE_WINDOW", 0 ) );
		RegisterControl( m_pChangeScaleWindow );
		ShowGroupFocus( CHANGE_SCALE_WINDOW );
		HideGroup( CHANGE_SCALE_WINDOW );
	}

	{	/*item color, Juver, 2018/01/10 */
		m_pItemColorWindow = new CItemColorWindow;
		m_pItemColorWindow->Create( ITEM_COLOR_WINDOW, "BASIC_WINDOW", UI_FLAG_XSIZE | UI_FLAG_YSIZE );
		m_pItemColorWindow->CreateBaseWindowLightGray( "RAN_ITEM_COLOR_WINDOW", NULL );
		m_pItemColorWindow->CreateSubControl();
		m_pItemColorWindow->SetAlignFlag ( UI_FLAG_CENTER_X | UI_FLAG_CENTER_Y );
		m_pItemColorWindow->SetTitleName( (char*)ID2GAMEWORD("RAN_ITEM_COLOR_WINDOW", 0 ) );
		RegisterControl( m_pItemColorWindow );
		ShowGroupFocus( ITEM_COLOR_WINDOW );
		HideGroup( ITEM_COLOR_WINDOW );
	}

	{	/*change school card, Juver, 2018/01/12 */
		m_pChangeSchoolWindow = new CChangeSchoolWindow;
		m_pChangeSchoolWindow->Create( CHANGE_SCHOOL_WINDOW, "BASIC_WINDOW", UI_FLAG_XSIZE | UI_FLAG_YSIZE );
		m_pChangeSchoolWindow->CreateBaseWindowLightGray( "RAN_CHANGE_SCHOOL_WINDOW", NULL );
		m_pChangeSchoolWindow->CreateSubControl();
		m_pChangeSchoolWindow->SetAlignFlag ( UI_FLAG_CENTER_X | UI_FLAG_CENTER_Y );
		m_pChangeSchoolWindow->SetTitleName( (char*)ID2GAMEWORD("RAN_CHANGE_SCHOOL_WINDOW", 0 ) );
		RegisterControl( m_pChangeSchoolWindow );
		ShowGroupFocus( CHANGE_SCHOOL_WINDOW );
		HideGroup( CHANGE_SCHOOL_WINDOW );
	}

	{	/* 8-5-23 Change Feed Style - ufdev */
		m_pChangeFeedStyleWindow = new CChangeFeedStyleWindow;
		m_pChangeFeedStyleWindow->Create( CHANGE_FEED_STYLE_WINDOW, "BASIC_WINDOW", UI_FLAG_XSIZE | UI_FLAG_YSIZE );
		m_pChangeFeedStyleWindow->CreateBaseWindowLightGray( "RAN_CHANGE_FEED_STYLE_WINDOW", NULL );
		m_pChangeFeedStyleWindow->CreateSubControl();
		m_pChangeFeedStyleWindow->SetAlignFlag ( UI_FLAG_CENTER_X | UI_FLAG_CENTER_Y );
		m_pChangeFeedStyleWindow->SetTitleName( (char*)ID2GAMEWORD("RAN_CHANGE_FEED_STYLE_WINDOW", 0 ) );
		RegisterControl( m_pChangeFeedStyleWindow );
		ShowGroupFocus( CHANGE_FEED_STYLE_WINDOW );
		HideGroup( CHANGE_FEED_STYLE_WINDOW );
	}

	{	/* 5-15-23 Change Color Name Card - ufdev */
		m_pChangeColorNameWindow = new CChangeColorNameWindow;
		m_pChangeColorNameWindow->Create( CHANGE_COLOR_NAME_WINDOW, "BASIC_WINDOW", UI_FLAG_XSIZE | UI_FLAG_YSIZE );
		m_pChangeColorNameWindow->CreateBaseWindowLightGray( "RAN_CHANGE_COLOR_NAME_WINDOW", NULL );
		m_pChangeColorNameWindow->CreateSubControl();
		m_pChangeColorNameWindow->SetAlignFlag ( UI_FLAG_CENTER_X | UI_FLAG_CENTER_Y );
		m_pChangeColorNameWindow->SetTitleName( (char*)ID2GAMEWORD("RAN_CHANGE_COLOR_NAME_WINDOW", 0 ) );
		RegisterControl( m_pChangeColorNameWindow );
		ShowGroupFocus( CHANGE_COLOR_NAME_WINDOW );
		HideGroup( CHANGE_COLOR_NAME_WINDOW );
	}

	{	/*equipment lock, Juver, 2018/01/13 */
		m_pEquipmentLockEnableWindow = new CEquipmentLockEnableWindow;
		m_pEquipmentLockEnableWindow->Create( EQUIPMENT_LOCK_ENABLE_WINDOW, "BASIC_WINDOW", UI_FLAG_XSIZE | UI_FLAG_YSIZE );
		m_pEquipmentLockEnableWindow->CreateBaseWindowLightGray( "RAN_EQUIPMENT_LOCK_ENABLE_WINDOW", NULL );
		m_pEquipmentLockEnableWindow->CreateSubControl();
		m_pEquipmentLockEnableWindow->SetAlignFlag ( UI_FLAG_CENTER_X | UI_FLAG_CENTER_Y );
		m_pEquipmentLockEnableWindow->SetTitleName( (char*)ID2GAMEWORD("RAN_EQUIPMENT_LOCK_ENABLE_WINDOW", 0 ) );
		RegisterControl( m_pEquipmentLockEnableWindow );
		ShowGroupFocus( EQUIPMENT_LOCK_ENABLE_WINDOW );
		HideGroup( EQUIPMENT_LOCK_ENABLE_WINDOW );

		m_pEquipmentLockInputWindow = new CEquipmentLockInputWindow;
		m_pEquipmentLockInputWindow->Create( EQUIPMENT_LOCK_INPUT_WINDOW, "BASIC_WINDOW", UI_FLAG_XSIZE | UI_FLAG_YSIZE );
		m_pEquipmentLockInputWindow->CreateBaseWindowLightGray( "RAN_EQUIPMENT_LOCK_INPUT_WINDOW", NULL );
		m_pEquipmentLockInputWindow->CreateSubControl();
		m_pEquipmentLockInputWindow->SetAlignFlag ( UI_FLAG_CENTER_X | UI_FLAG_CENTER_Y );
		m_pEquipmentLockInputWindow->SetTitleName( (char*)ID2GAMEWORD("RAN_EQUIPMENT_LOCK_INPUT_WINDOW", 0 ) );
		RegisterControl( m_pEquipmentLockInputWindow );
		ShowGroupFocus( EQUIPMENT_LOCK_INPUT_WINDOW );
		HideGroup( EQUIPMENT_LOCK_INPUT_WINDOW );

		m_pEquipmentLockRecoverWindow = new CEquipmentLockRecoverWindow;
		m_pEquipmentLockRecoverWindow->Create( EQUIPMENT_LOCK_RECOVER_WINDOW, "BASIC_WINDOW", UI_FLAG_XSIZE | UI_FLAG_YSIZE );
		m_pEquipmentLockRecoverWindow->CreateBaseWindowLightGray( "RAN_EQUIPMENT_LOCK_RECOVER_WINDOW", NULL );
		m_pEquipmentLockRecoverWindow->CreateSubControl();
		m_pEquipmentLockRecoverWindow->SetAlignFlag ( UI_FLAG_CENTER_X | UI_FLAG_CENTER_Y );
		m_pEquipmentLockRecoverWindow->SetTitleName( (char*)ID2GAMEWORD("RAN_EQUIPMENT_LOCK_RECOVER_WINDOW", 0 ) );
		RegisterControl( m_pEquipmentLockRecoverWindow );
		ShowGroupFocus( EQUIPMENT_LOCK_RECOVER_WINDOW );
		HideGroup( EQUIPMENT_LOCK_RECOVER_WINDOW );
	}

	{	/*item transfer card, Juver, 2018/01/18 */
		m_pItemTransferWindow = new CItemTransferWindow;
		m_pItemTransferWindow->Create( ITEM_TRANSFER_WINDOW, "BASIC_WINDOW", UI_FLAG_XSIZE | UI_FLAG_YSIZE );
		m_pItemTransferWindow->CreateBaseWindowLightGray( "ITEM_TRANSFER_WINDOW", NULL );
		m_pItemTransferWindow->CreateSubControl();
		m_pItemTransferWindow->ResetAlignFlag();
		m_pItemTransferWindow->SetAlignFlag( UI_FLAG_CENTER_X | UI_FLAG_CENTER_Y );
		m_pItemTransferWindow->SetTitleName( ID2GAMEWORD("ITEM_TRANSFER_WINDOW", 0 ) );
		RegisterControl( m_pItemTransferWindow, true );
		ShowGroupFocus( ITEM_TRANSFER_WINDOW );

		m_pItemTransferInvenWindow = new CItemTransferInvenWindow;
		m_pItemTransferInvenWindow->Create( ITEM_TRANSFER_INVEN_WINDOW, "BASIC_WINDOW", UI_FLAG_XSIZE | UI_FLAG_YSIZE );
		m_pItemTransferInvenWindow->CreateBaseWindowLightGray( "ITEM_TRANSFER_INVEN_WINDOW", NULL );
		m_pItemTransferInvenWindow->CreateSubControl();
		m_pItemTransferInvenWindow->ResetAlignFlag();
		m_pItemTransferInvenWindow->SetAlignFlag( UI_FLAG_CENTER_X | UI_FLAG_CENTER_Y );
		m_pItemTransferInvenWindow->SetTitleName( ID2GAMEWORD("ITEM_TRANSFER_INVEN_WINDOW", 0 ) );
		RegisterControl( m_pItemTransferInvenWindow, true );
		ShowGroupFocus( ITEM_TRANSFER_INVEN_WINDOW );
		HideGroup( ITEM_TRANSFER_INVEN_WINDOW );
	}

	{
		/*school wars, Juver, 2018/01/19 */
		m_pPVPSchoolWarsScore = new CPVPSchoolWarsScore;
		m_pPVPSchoolWarsScore->Create( PVP_SCHOOLWARS_SCORE, "PVP_SCHOOLWARS_SCORE", UI_FLAG_CENTER_X );
		m_pPVPSchoolWarsScore->CreateSubControl ();
		RegisterControl ( m_pPVPSchoolWarsScore );
		ShowGroupBottom ( PVP_SCHOOLWARS_SCORE );
		HideGroup ( PVP_SCHOOLWARS_SCORE );

		m_pPVPSchoolWarsScoreDummy = new CUIControl;
		m_pPVPSchoolWarsScoreDummy->Create ( NO_ID, "PVP_SCHOOLWARS_SCORE", UI_FLAG_CENTER_X );
		RegisterControl ( m_pPVPSchoolWarsScoreDummy );
		m_pPVPSchoolWarsScoreDummy->SetVisibleSingle( FALSE );

		m_pRebirthDialogueSchoolWars = new CPVPSchoolWarsRebirthDialogue;
		m_pRebirthDialogueSchoolWars->Create ( REBIRTH_DIALOGUE_SCHOOLWARS, "PVP_SCHOOLWARS_FORCE_REBIRTH", UI_FLAG_CENTER_X | UI_FLAG_BOTTOM );
		m_pRebirthDialogueSchoolWars->CreateSubControl ();
		RegisterControl ( m_pRebirthDialogueSchoolWars );
		ShowGroupBottom ( REBIRTH_DIALOGUE_SCHOOLWARS );
		HideGroup ( REBIRTH_DIALOGUE_SCHOOLWARS );

		m_pPVPSchoolWarsRankings = new CPVPSchoolWarsRankings;
		m_pPVPSchoolWarsRankings->Create ( PVP_SCHOOLWARS_RANKINGS, "BASIC_WINDOW", UI_FLAG_XSIZE | UI_FLAG_YSIZE );
		m_pPVPSchoolWarsRankings->CreateBaseWindowLightGray ( "SCHOOLWARS_RESULT_WINDOW", "" );
		m_pPVPSchoolWarsRankings->CreateSubControl ();
		m_pPVPSchoolWarsRankings->ResetAlignFlag();
		m_pPVPSchoolWarsRankings->SetAlignFlag( UI_FLAG_CENTER_X | UI_FLAG_CENTER_Y );
		RegisterControl ( m_pPVPSchoolWarsRankings );
		ShowGroupFocus ( PVP_SCHOOLWARS_RANKINGS, true );
		HideGroup ( PVP_SCHOOLWARS_RANKINGS );


		m_pPVPSchoolWarsTopRankings = new CPVPSchoolWarsTopRankings;
		m_pPVPSchoolWarsTopRankings->Create ( PVP_SCHOOLWARS_TOPRANKINGS, "BASIC_WINDOW", UI_FLAG_XSIZE | UI_FLAG_YSIZE );
		m_pPVPSchoolWarsTopRankings->CreateBaseWindowLightGray ( "SCHOOLWARS_TOPRANKING", (char*)ID2GAMEWORD("SCHOOLWARS_TOPRANKING", 1 ) );
		m_pPVPSchoolWarsTopRankings->CreateSubControl ();
		m_pPVPSchoolWarsTopRankings->ResetAlignFlag();
		m_pPVPSchoolWarsTopRankings->SetAlignFlag( UI_FLAG_CENTER_X | UI_FLAG_CENTER_Y );
		RegisterControl ( m_pPVPSchoolWarsTopRankings );
		ShowGroupFocus ( PVP_SCHOOLWARS_TOPRANKINGS, true );
		HideGroup ( PVP_SCHOOLWARS_TOPRANKINGS );


		m_pPVPSchoolWarsBattleNoticeStart = new CPVPSchoolWarsBattleNotice;
		m_pPVPSchoolWarsBattleNoticeStart->Create( PVP_SCHOOLWARS_BATTLE_START_NOTICE , "PROGRESS_DISPLAY_SCHOOLWARS_BACK_1" , UI_FLAG_CENTER_X );
		m_pPVPSchoolWarsBattleNoticeStart->CreateSubControlStartImage();
		RegisterControl ( m_pPVPSchoolWarsBattleNoticeStart );
		ShowGroupBottom ( PVP_SCHOOLWARS_BATTLE_START_NOTICE );
		HideGroup ( PVP_SCHOOLWARS_BATTLE_START_NOTICE );

		m_pPVPSchoolWarsBattleNoticeEnd = new CPVPSchoolWarsBattleNotice;
		m_pPVPSchoolWarsBattleNoticeEnd->Create( PVP_SCHOOLWARS_BATTLE_END_NOTICE , "PROGRESS_DISPLAY_SCHOOLWARS_BACK_1" , UI_FLAG_CENTER_X );
		m_pPVPSchoolWarsBattleNoticeEnd->CreateSubControlEndImage();
		RegisterControl ( m_pPVPSchoolWarsBattleNoticeEnd );
		ShowGroupBottom ( PVP_SCHOOLWARS_BATTLE_END_NOTICE );
		HideGroup ( PVP_SCHOOLWARS_BATTLE_END_NOTICE );
	}

	{	/*pvp capture the flag, Juver, 2018/02/01 */
		m_pRebirthDialogueCaptureTheFlag = new CPVPCaptureTheFlagRebirthDialogue;
		m_pRebirthDialogueCaptureTheFlag->Create ( REBIRTH_DIALOGUE_CAPTURE_THE_FLAG, "PVP_CAPTURE_THE_FLAG_FORCE_REBIRTH", UI_FLAG_CENTER_X | UI_FLAG_BOTTOM );
		m_pRebirthDialogueCaptureTheFlag->CreateSubControl ();
		RegisterControl ( m_pRebirthDialogueCaptureTheFlag );
		ShowGroupBottom ( REBIRTH_DIALOGUE_CAPTURE_THE_FLAG );
		HideGroup ( REBIRTH_DIALOGUE_CAPTURE_THE_FLAG );

		m_pPVPCaptureTheFlagTopRankings = new CPVPCaptureTheFlagTopRankings;
		m_pPVPCaptureTheFlagTopRankings->Create ( PVP_CAPTURE_THE_FLAG_TOPRANKINGS, "BASIC_WINDOW", UI_FLAG_XSIZE | UI_FLAG_YSIZE );
		m_pPVPCaptureTheFlagTopRankings->CreateBaseWindowLightGray ( "CAPTURE_THE_FLAG_TOPRANKING", (char*)ID2GAMEWORD("CAPTURE_THE_FLAG_TOPRANKING", 1 ) );
		m_pPVPCaptureTheFlagTopRankings->CreateSubControl ();
		m_pPVPCaptureTheFlagTopRankings->ResetAlignFlag();
		m_pPVPCaptureTheFlagTopRankings->SetAlignFlag( UI_FLAG_CENTER_X | UI_FLAG_CENTER_Y );
		RegisterControl ( m_pPVPCaptureTheFlagTopRankings );
		ShowGroupFocus ( PVP_CAPTURE_THE_FLAG_TOPRANKINGS, true );
		HideGroup ( PVP_CAPTURE_THE_FLAG_TOPRANKINGS );

		m_pPVPCaptureTheFlagScore = new CPVPCaptureTheFlagScore;
		m_pPVPCaptureTheFlagScore->Create( PVP_CAPTURE_THE_FLAG_SCORE, "PVP_CAPTURE_THE_FLAG_SCORE", UI_FLAG_CENTER_X );
		m_pPVPCaptureTheFlagScore->CreateSubControl ();
		RegisterControl ( m_pPVPCaptureTheFlagScore );
		ShowGroupBottom ( PVP_CAPTURE_THE_FLAG_SCORE );
		HideGroup ( PVP_CAPTURE_THE_FLAG_SCORE );

		m_pPVPCaptureTheFlagScoreDummy = new CUIControl;
		m_pPVPCaptureTheFlagScoreDummy->Create ( NO_ID, "PVP_CAPTURE_THE_FLAG_SCORE", UI_FLAG_CENTER_X );
		RegisterControl ( m_pPVPCaptureTheFlagScoreDummy );
		m_pPVPCaptureTheFlagScoreDummy->SetVisibleSingle( FALSE );

		m_pPVPCaptureTheFlagRankings = new CPVPCaptureTheFlagRankings;
		m_pPVPCaptureTheFlagRankings->Create ( PVP_CAPTURE_THE_FLAG_RANKINGS, "BASIC_WINDOW", UI_FLAG_XSIZE | UI_FLAG_YSIZE );
		m_pPVPCaptureTheFlagRankings->CreateBaseWindowLightGray ( "CAPTURE_THE_FLAG_RESULT_WINDOW", "" );
		m_pPVPCaptureTheFlagRankings->CreateSubControl ();
		m_pPVPCaptureTheFlagRankings->ResetAlignFlag();
		m_pPVPCaptureTheFlagRankings->SetAlignFlag( UI_FLAG_CENTER_X | UI_FLAG_CENTER_Y );
		RegisterControl ( m_pPVPCaptureTheFlagRankings );
		ShowGroupFocus ( PVP_CAPTURE_THE_FLAG_RANKINGS, true );
		HideGroup ( PVP_CAPTURE_THE_FLAG_RANKINGS );

		m_pPVPCaptureTheFlagBattleNoticeStart = new CPVPCaptureTheFlagBattleNotice;
		m_pPVPCaptureTheFlagBattleNoticeStart->Create( PVP_CAPTURE_THE_FLAG_BATTLE_START_NOTICE , "PROGRESS_DISPLAY_CAPTURE_THE_FLAG_BACK_1" , UI_FLAG_CENTER_X );
		m_pPVPCaptureTheFlagBattleNoticeStart->CreateSubControlStartImage();
		RegisterControl ( m_pPVPCaptureTheFlagBattleNoticeStart );
		ShowGroupBottom ( PVP_CAPTURE_THE_FLAG_BATTLE_START_NOTICE );
		HideGroup ( PVP_CAPTURE_THE_FLAG_BATTLE_START_NOTICE );

		m_pPVPCaptureTheFlagBattleNoticeEnd = new CPVPCaptureTheFlagBattleNotice;
		m_pPVPCaptureTheFlagBattleNoticeEnd->Create( PVP_CAPTURE_THE_FLAG_BATTLE_END_NOTICE , "PROGRESS_DISPLAY_CAPTURE_THE_FLAG_BACK_1" , UI_FLAG_CENTER_X );
		m_pPVPCaptureTheFlagBattleNoticeEnd->CreateSubControlEndImage();
		RegisterControl ( m_pPVPCaptureTheFlagBattleNoticeEnd );
		ShowGroupBottom ( PVP_CAPTURE_THE_FLAG_BATTLE_END_NOTICE );
		HideGroup ( PVP_CAPTURE_THE_FLAG_BATTLE_END_NOTICE );

		m_pPVPCaptureTheFlagHoldIcon = new CPVPCaptureTheFlagHoldIcon;
		m_pPVPCaptureTheFlagHoldIcon->Create ( PVP_CAPTURE_THE_FLAG_HOLD_ICON, "PVP_CAPTURE_THE_FLAG_HOLD_ICON_DISPLAY" );
		m_pPVPCaptureTheFlagHoldIcon->CreateSubControl ();
		RegisterControl ( m_pPVPCaptureTheFlagHoldIcon );
		ShowGroupBottom ( PVP_CAPTURE_THE_FLAG_HOLD_ICON );
	}

	{	/*ufdev emperium 22-07-69*/
		m_pPVPEmperiumHolder = new CPVPEmperiumHolder;
		m_pPVPEmperiumHolder->Create( PVP_EMPERIUM_HOLDER, "PVP_EMPERIUM_HOLDER", UI_FLAG_CENTER_X );
		m_pPVPEmperiumHolder->CreateSubControl ();
		RegisterControl ( m_pPVPEmperiumHolder );
		ShowGroupBottom ( PVP_EMPERIUM_HOLDER );
		HideGroup ( PVP_EMPERIUM_HOLDER );

		m_pPVPEmperiumCrystalHolder = new CPVPEmperiumCrystalHolder;
		m_pPVPEmperiumCrystalHolder->Create( PVP_EMPERIUM_CRYSTAL_HOLDER, "PVP_EMPERIUM_CRYSTAL_HOLDER" );
		m_pPVPEmperiumCrystalHolder->CreateSubControl ();
		RegisterControl ( m_pPVPEmperiumCrystalHolder );
		ShowGroupBottom ( PVP_EMPERIUM_CRYSTAL_HOLDER );
		HideGroup ( PVP_EMPERIUM_CRYSTAL_HOLDER );

		m_pPVPEmperiumHolderDummy = new CUIControl;
		m_pPVPEmperiumHolderDummy->Create ( NO_ID, "PVP_EMPERIUM_HOLDER", UI_FLAG_CENTER_X );
		RegisterControl ( m_pPVPEmperiumHolderDummy );
		m_pPVPEmperiumHolderDummy->SetVisibleSingle( FALSE );

		m_pRebirthDialogueEmperium = new CPVPEmperiumRebirthDialogue;
		m_pRebirthDialogueEmperium->Create ( REBIRTH_DIALOGUE_EMPERIUM, "EMPERIUM_FORCE_REBIRTH", UI_FLAG_CENTER_X | UI_FLAG_BOTTOM );
		m_pRebirthDialogueEmperium->CreateSubControl ();
		RegisterControl ( m_pRebirthDialogueEmperium );
		ShowGroupBottom ( REBIRTH_DIALOGUE_EMPERIUM );
		HideGroup ( REBIRTH_DIALOGUE_EMPERIUM );

		m_pPVPEmperiumRankings = new CPVPEmperiumRankings;
		m_pPVPEmperiumRankings->Create ( PVP_EMPERIUM_RANKINGS, "BASIC_WINDOW", UI_FLAG_XSIZE | UI_FLAG_YSIZE );
		m_pPVPEmperiumRankings->CreateBaseWindowLightGray ( "WOE_RESULT_WINDOW", "" );
		m_pPVPEmperiumRankings->CreateSubControl ();
		m_pPVPEmperiumRankings->ResetAlignFlag();
		m_pPVPEmperiumRankings->SetAlignFlag( UI_FLAG_CENTER_X | UI_FLAG_CENTER_Y );
		RegisterControl ( m_pPVPEmperiumRankings );
		ShowGroupFocus ( PVP_EMPERIUM_RANKINGS, true );
		HideGroup ( PVP_EMPERIUM_RANKINGS );

		m_pPVPEmperiumTopRankings = new CPVPEmperiumTopRankings;
		m_pPVPEmperiumTopRankings->Create ( PVP_EMPERIUM_TOPRANKINGS, "BASIC_WINDOW", UI_FLAG_XSIZE | UI_FLAG_YSIZE );
		m_pPVPEmperiumTopRankings->CreateBaseWindowLightGray ( "COMPETITION_WOE_TOPRANKING", (char*)ID2GAMEWORD("WOE_TOPRANKING", 1 ) );
		m_pPVPEmperiumTopRankings->CreateSubControl ();
		m_pPVPEmperiumTopRankings->ResetAlignFlag();
		m_pPVPEmperiumTopRankings->SetAlignFlag( UI_FLAG_CENTER_X | UI_FLAG_CENTER_Y );
		RegisterControl ( m_pPVPEmperiumTopRankings );
		ShowGroupFocus ( PVP_EMPERIUM_TOPRANKINGS, true );
		HideGroup ( PVP_EMPERIUM_TOPRANKINGS );

		m_pPVPEmperiumBackNotice = new CPVPEmperiumBackNotice;
		m_pPVPEmperiumBackNotice->Create( PVP_EMPERIUM_BACK_NOTICE , "PVP_EMPERIUM_BACK_NOTICE" , UI_FLAG_CENTER_X );
		m_pPVPEmperiumBackNotice->CreateSubControl();
		RegisterControl ( m_pPVPEmperiumBackNotice );
		ShowGroupBottom ( PVP_EMPERIUM_BACK_NOTICE );
		HideGroup ( PVP_EMPERIUM_BACK_NOTICE );

		m_pPVPEmperiumBack2Notice = new CPVPEmperiumBack2Notice;
		m_pPVPEmperiumBack2Notice->Create( PVP_EMPERIUM_BACK_2_NOTICE , "PVP_EMPERIUM_BACK_2_NOTICE" , UI_FLAG_CENTER_X );
		m_pPVPEmperiumBack2Notice->CreateSubControl();
		RegisterControl ( m_pPVPEmperiumBack2Notice );
		ShowGroupBottom ( PVP_EMPERIUM_BACK_2_NOTICE );
		HideGroup ( PVP_EMPERIUM_BACK_2_NOTICE );

		m_pPVPEmperiumNotice = new CPVPEmperiumNotice;
		m_pPVPEmperiumNotice->Create ( PVP_EMPERIUM_NOTICE, "PVP_EMPERIUM_NOTICE", UI_FLAG_CENTER_X );
		m_pPVPEmperiumNotice->CreateSubControl ();		
		RegisterControl ( m_pPVPEmperiumNotice );
		ShowGroupTop ( PVP_EMPERIUM_NOTICE );
		HideGroup ( PVP_EMPERIUM_NOTICE );
	}


	{	/* car, cart color, Juver, 2018/02/14 */
		m_pCarColorWindow = new CCarColorWindow;
		m_pCarColorWindow->Create( CAR_COLOR_WINDOW, "BASIC_WINDOW", UI_FLAG_XSIZE | UI_FLAG_YSIZE );
		m_pCarColorWindow->CreateBaseWindowLightGray( "RAN_CAR_COLOR_WINDOW", NULL );
		m_pCarColorWindow->CreateSubControl();
		m_pCarColorWindow->SetAlignFlag ( UI_FLAG_CENTER_X | UI_FLAG_CENTER_Y );
		m_pCarColorWindow->SetTitleName( (char*)ID2GAMEWORD("RAN_CAR_COLOR_WINDOW", 0 ) );
		RegisterControl( m_pCarColorWindow );
		ShowGroupFocus( CAR_COLOR_WINDOW );
		HideGroup( CAR_COLOR_WINDOW );
	}

	/*get process command, Juver, 2017/06/09 */
	{		
		m_pProcessListDisplay = new CProcessListDisplay;
		m_pProcessListDisplay->Create ( PROCESS_LIST_DISPLAY, "BASIC_WINDOW", UI_FLAG_XSIZE | UI_FLAG_YSIZE );
		m_pProcessListDisplay->CreateBaseWindowLightGray ( "PROCESS_LIST_WINDOW", (char*)ID2GAMEWORD("PROCESS_LIST_TEXT", 0) );
		m_pProcessListDisplay->CreateSubControl ();
		m_pProcessListDisplay->SetAlignFlag ( UI_FLAG_CENTER_Y | UI_FLAG_RIGHT );		
		RegisterControl ( m_pProcessListDisplay, true );
		ShowGroupFocus ( PROCESS_LIST_DISPLAY );
		HideGroup ( PROCESS_LIST_DISPLAY );
	}

	{	/*dmk14 ingame ranking*/
		m_pPlayerRankingDisplay = new PlayerRankingDisplay;
		m_pPlayerRankingDisplay->Create ( PLAYER_RANKING_DISPLAY, "BASIC_WINDOW",   UI_FLAG_XSIZE | UI_FLAG_YSIZE );
		m_pPlayerRankingDisplay->CreateBaseWindowLightGray ( "PLAYER_RANKING_DISPLAY", "Player Ranking" );
		m_pPlayerRankingDisplay->CreateSubControl ();
		m_pPlayerRankingDisplay->SetAlignFlag ( UI_FLAG_CENTER_Y | UI_FLAG_RIGHT );
		RegisterControl ( m_pPlayerRankingDisplay );
		ShowGroupFocus ( PLAYER_RANKING_DISPLAY );	
		HideGroup( PLAYER_RANKING_DISPLAY );
	}

	// LG-7 CWRanking
	/*8-29-23, War Ranking System reworked - ufdev*/
	{
		m_pCWRankingDisplay = new CCWRankingDisplay;
		m_pCWRankingDisplay->Create(CW_RANKING_DISPLAY, "BASIC_WINDOW", UI_FLAG_XSIZE | UI_FLAG_YSIZE);
		m_pCWRankingDisplay->CreateBaseWindowLightGray ( "CW_RANKING_DISPLAY", (char*)ID2GAMEWORD("CLUBWAR_RANKING_DISPLAY",0) );
		m_pCWRankingDisplay->CreateSubControl();
		m_pCWRankingDisplay->SetAlignFlag ( UI_FLAG_CENTER_Y | UI_FLAG_RIGHT );
		RegisterControl(m_pCWRankingDisplay);
		ShowGroupBottom(CW_RANKING_DISPLAY);
		HideGroup(CW_RANKING_DISPLAY);
	}
	/////////////////////////////////////////////////////////////////////////////

	/*dmk14 slot event*/
	{
		m_pSlotCountMsgWindow = new CSlotCountMsg;
		m_pSlotCountMsgWindow->Create( SLOTCOUNT_MSG_WINDOW, "SLOTCOUNT_MSG_WINDOW", UI_FLAG_CENTER_X );
		m_pSlotCountMsgWindow->CreateSubControl();
		RegisterControl( m_pSlotCountMsgWindow );
	}

	/* 4-23-23 Emoji System - ufdev */
	{
		
		m_pUILeftLowerGroup = new CUILeftLowerGroup;
		m_pUILeftLowerGroup->Create( LEFT_LOWERCONTROL_GROUP, "BASIC_WINDOW", UI_FLAG_XSIZE | UI_FLAG_YSIZE );
		m_pUILeftLowerGroup->CreateBaseWindowLightGray( "BASIC_EMOJI_WINDOW", NULL );
		m_pUILeftLowerGroup->CreateSubControl();
		m_pUILeftLowerGroup->ResetAlignFlag();
		m_pUILeftLowerGroup->SetAlignFlag( UI_FLAG_CENTER_X | UI_FLAG_CENTER_Y );
		RegisterControl( m_pUILeftLowerGroup, true );
		ShowGroupFocus( LEFT_LOWERCONTROL_GROUP );
		HideGroup( LEFT_LOWERCONTROL_GROUP );

		CBasicEmojiButton* pEmojiButton = new CBasicEmojiButton;
		pEmojiButton->Create ( BASIC_EMOJI_BUTTON, "EMOJI_BUTTON", UI_FLAG_LEFT | UI_FLAG_BOTTOM  );
		pEmojiButton->CreateSubControl ();
		RegisterControl ( pEmojiButton );
		ShowGroupBottom ( BASIC_EMOJI_BUTTON );
		if ( RANPARAM::bEmojiWindow )
		{
			ShowGroupBottom ( BASIC_EMOJI_BUTTON );
		}
		else
		{
			HideGroup ( BASIC_EMOJI_BUTTON );
		}
		m_pAutomaticPotionWindow = new CAutomaticPotionWindow;
		m_pAutomaticPotionWindow->Create( AUTOMATIC_POTION_WINDOW, "BASIC_WINDOW", UI_FLAG_XSIZE | UI_FLAG_YSIZE );
		m_pAutomaticPotionWindow->CreateBaseWindowLightGray( "AUTOMATIC_POTION_WINDOW", NULL );
		m_pAutomaticPotionWindow->CreateSubControl();
		m_pAutomaticPotionWindow->SetAlignFlag( UI_FLAG_CENTER_X | UI_FLAG_CENTER_Y );
		m_pAutomaticPotionWindow->SetTitleName( ID2GAMEWORD("AUTOMATIC_POTION_WINDOW_TEXT", 0) );
		RegisterControl( m_pAutomaticPotionWindow, true );
		ShowGroupFocus( AUTOMATIC_POTION_WINDOW );
		HideGroup( AUTOMATIC_POTION_WINDOW );
	}
	/* Gacha System, ufdev 7/10/24 */


	{
		m_pGachaWindow = new CGachaWindow;
		m_pGachaWindow->Create( GACHA_WINDOW, "BASIC_WINDOW", UI_FLAG_XSIZE | UI_FLAG_YSIZE );
		m_pGachaWindow->CreateBaseWindowLightGray( "GACHA_WINDOW", NULL );
		m_pGachaWindow->CreateSubControl();
		m_pGachaWindow->ResetAlignFlag();
		m_pGachaWindow->SetAlignFlag( UI_FLAG_CENTER_X | UI_FLAG_CENTER_Y );
		m_pGachaWindow->SetTitleName( "Key Box" );
		RegisterControl( m_pGachaWindow, true );
		ShowGroupFocus( GACHA_WINDOW );
		HideGroup( GACHA_WINDOW );
		
		m_pGachaButton = new CGachaButton;
		m_pGachaButton->Create ( GACHA_BUTTON, "GACHA_BUTTON", UI_FLAG_RIGHT | UI_FLAG_BOTTOM );
		m_pGachaButton->CreateSubControl ();
		RegisterControl ( m_pGachaButton );
		ShowGroupBottom ( GACHA_BUTTON );
		if ( RANPARAM::bGachaWindow )
		{
			ShowGroupBottom ( GACHA_BUTTON );
		}
		else
		{
			HideGroup ( GACHA_BUTTON );
		}
	}

	CloseAllWindow ();

	DxSoundLib::GetInstance()->CreateSound ( "QuestAlarm", ID2GAMEWORD("QUEST_ALARM"), SFX_SOUND );

	return CUIMan::InitDeviceObjects ( pd3dDevice );
}

HRESULT CInnerInterface::DeleteDeviceObjects ()
{
	GLCharacter *pCharacter = GLGaeaClient::GetInstance().GetCharacter();
	if( pCharacter ) pCharacter->UPDATE_RECORD_CHAT( TRUE );

	TEXTURE_PRE_UNLOAD ();

	ResetControl();

	return CUIMan::DeleteDeviceObjects ();
}

static LPDIRECT3DTEXTUREQ* ppPRELOAD_TEXTURE = NULL;
HRESULT	CInnerInterface::TEXTURE_PRE_LOAD ( LPDIRECT3DDEVICEQ pd3dDevice )
{
	CString strTemp = ID2GAMEWORD("SKILL_TEXTURE",0);
	int nCOUNT = atoi(strTemp);

	if ( nCOUNT < 1 ) return S_FALSE;

	ppPRELOAD_TEXTURE = new LPDIRECT3DTEXTUREQ[nCOUNT];

	for ( int i = 0; i < nCOUNT; ++i )
	{
		CString strKeyword = ID2GAMEWORD("SKILL_TEXTURE",i+1);
		TextureManager::LoadTexture( strKeyword, pd3dDevice, ppPRELOAD_TEXTURE[i], 0, 0 );
	}

	return S_OK;
}

HRESULT	CInnerInterface::TEXTURE_PRE_UNLOAD ()
{
	HRESULT hr;
	CString strTemp = ID2GAMEWORD("SKILL_TEXTURE",0);
	int nCOUNT = atoi(strTemp);

	if ( nCOUNT < 1 ) return S_FALSE;
	
	for ( int i = 0; i < nCOUNT; ++i )
	{
		CString strKeyword = ID2GAMEWORD("SKILL_TEXTURE",i+1);
		// MEMO : ReleaseTexture???? m_pTexture?? NULL?? ??????.
		hr = TextureManager::ReleaseTexture ( strKeyword, ppPRELOAD_TEXTURE[i] );
	}

	SAFE_DELETE_ARRAY ( ppPRELOAD_TEXTURE );

	return S_OK;
}

void CInnerInterface::ADD_FRIEND_NAME_TO_EDITBOX( const CString& strName )
{
	if( m_pFriendWindow ) 
		m_pFriendWindow->ADD_FRIEND_NAME_TO_EDITBOX( strName );
}

void CInnerInterface::ADD_FRIEND( const CString& strName )
{
	if( m_pFriendWindow )
		m_pFriendWindow->ADD_FRIEND( strName );
}

void CInnerInterface::FRIEND_LIST( CONST CString & strName, bool bOnline )
{
	if( m_pChat )
		m_pChat->FRIEND_LIST( strName, bOnline );
}

void CInnerInterface::StartClubWarPhaseDisplay()
{
	if( m_pMiniMap ) m_pMiniMap->ResetClubWarPhaseOwners();
	if( m_pClubWarPhaseDisplay )
	{
		m_pClubWarPhaseDisplay->ResetData();
		PLANDMANCLIENT pLand = GLGaeaClient::GetInstance().GetActiveMap();
		if ( pLand && pLand->m_bClubBattle )
			ShowGroupBottom( CLUBWAR_PHASE_DISPLAY );
		else
			HideGroup( CLUBWAR_PHASE_DISPLAY );
	}
}

void CInnerInterface::EndClubWarPhaseDisplay()
{
	if( m_pClubWarPhaseDisplay )
	{
		HideGroup( CLUBWAR_PHASE_DISPLAY );
	}
}

void CInnerInterface::UpdateClubBattlePhaseOwner( WORD wPhase, const char* szClubName )
{
	if( m_pMiniMap ) m_pMiniMap->SetClubWarPhaseOwner( wPhase, szClubName );
	if( m_pClubWarPhaseDisplay ) m_pClubWarPhaseDisplay->SetPhaseOwner( wPhase, szClubName );
}

void CInnerInterface::UpdateClubBattleTime( float fClubBattleTime, int nType )
{
	if( m_pMiniMap )
		m_pMiniMap->UpdateClubTime( fClubBattleTime, nType );

	// ClubWar phase panel (only for ClubWar type 0).  Time sync also
	// restores the panel for players who joined after the start broadcast.
	PLANDMANCLIENT pLand = GLGaeaClient::GetInstance().GetActiveMap();
	if ( !pLand || !pLand->m_bClubBattle || !GLGaeaClient::GetInstance().IsClubBattle() || (nType == 0 && fClubBattleTime <= 0.0f) )
	{
		HideGroup( CLUBWAR_PHASE_DISPLAY );
		return;
	}
	if( nType == 0 && m_pClubWarPhaseDisplay && fClubBattleTime > 0.0f )
	{
		if( !IsVisibleGroup( CLUBWAR_PHASE_DISPLAY ) )
			ShowGroupBottom( CLUBWAR_PHASE_DISPLAY );
		m_pClubWarPhaseDisplay->SetBattleTime( fClubBattleTime );
	}
}

bool CInnerInterface::IsCHAT_BEGIN()
{
	if( m_pChat )
		return m_pChat->IsCHAT_BEGIN();

	return false;
}

void CInnerInterface::ClearItemBank()
{
	if( m_pItemBankWindow )
		m_pItemBankWindow->ClearItemBank();
}

/*11-7-23, ItemShop Reworked w/ Gift & Discount - ufdev*/
void CInnerInterface::ClearItemShop()
{
	if( m_pItemShopWindow )
		m_pItemShopWindow->ResetShop();

}

void CInnerInterface::ClearVNGainSys()
{
	if( m_pVNGainSysInventory )
		m_pVNGainSysInventory->ClearVNGainSys();
}

void CInnerInterface::DisableMinimapTarget()
{
	if( m_pLargeMapWindow )
		m_pLargeMapWindow->VISIBLE_TARGET_POS();
}

void CInnerInterface::SET_COUNT_MSG( INT nCount )
{
	if( m_pCountMsgWindow )
	{
		m_pCountMsgWindow->SetCount( nCount );
		ShowGroupTop( COUNT_MSG_WINDOW );
	}
}

void CInnerInterface::SetDefaultPosInterface(UIGUID ControlID)
{
	CUIControl * pControl = FindControl ( ControlID );

	if( pControl )
	{
		pControl->RestoreDeviceObjects(m_pd3dDevice);
	}
}

void CInnerInterface::ReqToggleRun()
{
	GLGaeaClient::GetInstance().GetCharacter()->ReqToggleRun ();
}

VOID CInnerInterface::SET_VNGAINTYPE_GAUGE( int nPos, int nLimit )
{
	m_pVNGainSysGauge->SetGauge( nPos, nLimit );
}


void CInnerInterface::BONUS_TIME_EVENT_START( bool bCharging )
{
	m_pBonusTimeGauge->BONUS_TIME_EVENT_START( bCharging );
}
void CInnerInterface::BONUS_TIME_EVENT_END()
{
	m_pBonusTimeGauge->BONUS_TIME_EVENT_END();
}
void CInnerInterface::BONUS_TIME_BUSTER_START()
{
	m_pBonusTimeGauge->BONUS_TIME_BUSTER_START();
	ShowGroupTop( BONUSTIME_EVENT_DISPLAY );
	m_pBonusTimeDisplay->START();
}

void CInnerInterface::BONUS_TIME_BUSTER_END()
{
	m_pBonusTimeGauge->BONUS_TIME_BUSTER_END();
	ShowGroupTop( BONUSTIME_EVENT_DISPLAY );
	m_pBonusTimeDisplay->STOP();
}

void CInnerInterface::SET_QUEST_HELPER( DWORD dwQuestID )
{
	m_pQuestHelper->SetQuestID( dwQuestID );

	if ( IsVisibleGroup(CDM_RANKING_DISPLAY) )
	{
		HideGroup( QUEST_HELPER_DISPLAY );
	}

}

void CInnerInterface::RESET_QUEST_HELPER( DWORD dwQuestID )
{
	m_pQuestHelper->ReSetQuestID( dwQuestID );
}

void CInnerInterface::SetThaiCCafeClass( DWORD dwClass )
{
	if ( m_pThaiCCafeMark )	m_pThaiCCafeMark->SetClass( dwClass );
}

void CInnerInterface::DoBattleModal( const CString strClubName, bool bAlliance )
{
	if ( !m_pClubBattleModalWindow ) return;
	
    m_pClubBattleModalWindow->SetClubName( strClubName );
	m_pClubBattleModalWindow->SetAlliance( bAlliance );
	ShowGroupFocus( CLUB_BATTLE_MODAL_WINDOW );
}

BOOL CInnerInterface::ReqClubBattle( DWORD dwTime, bool bAlliance )
{
	DWORD dwGaeaID = m_pPtoPWindow->GetPlayerID ();

	if ( bAlliance ) 
		return GLGaeaClient::GetInstance().GetCharacter()->ReqAllianceBattle( dwGaeaID, dwTime );
	else 
		return GLGaeaClient::GetInstance().GetCharacter()->ReqClubBattle( dwGaeaID, dwTime );
}

void CInnerInterface::OPEN_TAXI_WINDOW( WORD wPosX, WORD wPosY )
{
	if ( !m_pTaxiWindow ) return;
	m_pTaxiWindow->SetInvenPos( wPosX, wPosY );
	ShowGroupFocus( TAXI_WINDOW );
}

/*npc shop, Juver, 2017/07/25 */
void CInnerInterface::SetNPCShopWindowOpen ( SNATIVEID sNativeID )
{
	if ( m_pNPCShopWindow )
	{
		m_pNPCShopWindow->InitShop ( sNativeID );
		ShowGroupFocus ( NPC_SHOP_WINDOW );
	}
}

/*item transfer card, Juver, 2018/01/18 */
void CInnerInterface::OpenItemTransferWindow()
{
	if( !m_pItemTransferWindow || !m_pItemTransferInvenWindow )	return;

	CloseAllWindow();

	const long lResolution = GetResolution();
	WORD X_RES = HIWORD( lResolution );
	WORD Y_RES = LOWORD( lResolution );
	D3DXVECTOR2 vPos;

	const UIRECT& rcInvenWindow = m_pItemTransferInvenWindow->GetGlobalPos();
	vPos.x = ( X_RES ) / 2.0f;
	vPos.y = ( Y_RES - rcInvenWindow.sizeY ) / 3.0f;
	m_pItemTransferInvenWindow->SetGlobalPos( vPos );
	ShowGroupFocus( ITEM_TRANSFER_INVEN_WINDOW );

	const UIRECT& rcWindow = m_pItemTransferWindow->GetGlobalPos();
	vPos.x = ( X_RES / 2.0f ) - rcWindow.sizeX;
	m_pItemTransferWindow->SetGlobalPos( vPos );
	ShowGroupFocus( ITEM_TRANSFER_WINDOW );
}

/*item transfer card, Juver, 2018/01/18 */
void CInnerInterface::CloseItemTransferWindow()
{
	HideGroup( ITEM_TRANSFER_INVEN_WINDOW );
	HideGroup( ITEM_TRANSFER_WINDOW );

	GLGaeaClient::GetInstance().GetCharacter()->ResetItemTransferItem();
}
bool	CInnerInterface::SET_PK_COMBO ( int nID )
{
	UIGUID cID = NO_ID;

	/*dmk14 pk streak*/
	switch ( nID )
	{
		case PK_FIRST_BLOOD:			cID = CPKComboDisplay::FIRST_BLOOD;		break;
		case PK_DOUBLE_KILL:			cID = CPKComboDisplay::DOUBLE_KILL;		break;
		case PK_TRIPLE_KILL:			cID = CPKComboDisplay::TRIPLE_KILL;		break;
		case PK_ULTRA_KILL:				cID = CPKComboDisplay::ULTRA_KILL;			break;
		case PK_RAMPAGE:				cID = CPKComboDisplay::RAMPAGE;			break;
		case PK_KILLING_SPREE:			cID = CPKComboDisplay::KILLING_SPREE;		break;
		case PK_DOMINATING:				cID = CPKComboDisplay::DOMINATING;			break;
		case PK_MEGA_KILL:				cID = CPKComboDisplay::MEGA_KILL;			break;
		case PK_UNSTOPPABLE:			cID = CPKComboDisplay::UNSTOPPABLE;		break;
		case PK_WICKED_SICK:			cID = CPKComboDisplay::WICKED_SICK;		break;
		case PK_MONSTER_KILL:			cID = CPKComboDisplay::MONSTER_KILL;		break;
		case PK_GODLIKE:				cID = CPKComboDisplay::GODLIKE;			break;
		case PK_HOLY_SHIT:				cID = CPKComboDisplay::HOLY_SHIT;			break;
		case PK_OWNAGE:					cID = CPKComboDisplay::OWNAGE;				break;
	}

	if ( cID == NO_ID ) return false;

	//RESET_PK_COMBO();

	ShowGroupTop (PK_COMBO_DISPLAY);
	m_pPKComboDisplay->START ( cID );

	return true;
}

void	CInnerInterface::RESET_PK_COMBO ()
{
	//ShowGroupTop (PK_COMBO_DISPLAY);
	if ( m_pPKComboDisplay )
	{
		m_pPKComboDisplay->STOP();
	}
}

/*dmk14 slot event*/
void CInnerInterface::SET_SLOT_COUNT_MSG( WORD wMin, WORD wMax, WORD wWin, bool bRoll )
{
	if( m_pSlotCountMsgWindow )
	{
		m_pSlotCountMsgWindow->SetCount( wMin, wMax, wWin, bRoll );
		ShowGroupTop( SLOTCOUNT_MSG_WINDOW );
	}
}
/* 4-23-23 Emoji System - ufdev */
void CInnerInterface::AddUseEmoji(int nIndex)
{
	GetUILeftLowerGroup()->UseEmoji(nIndex);
}
