#include "StdAfx.h"
#include "StringUtils.h"

/*dmk14 string format test*/
#include "StringFormat.h"

#include "GLPeriod.h"
#include "DxGlobalStage.h"
#include "GLGaeaClient.h"
#include "GLFriendClient.h"

#include "../Lib_ClientUI/Interface/InnerInterface.h"
#include "../Lib_ClientUI/Interface/GMConsoleWindow.h"
#include "../Lib_ClientUI/Interface/AutoBotWindow/AutoBotWindow.h"
#include "../Lib_ClientUI/Interface/UITextControl.h"
/*multi-gate system*/
#include "../Lib_ClientUI/Interface/GameTextControl.h"

#include "Emoticon.h"
#include "dxincommand.h"

#include "GLLandManClient.h"

/*item link, Juver, 2017/07/31 */
#include "G-Logic/GLItemLink.h"
#include "G-Logic/GLBotSystem/GLBotSystem.h"
#include "G-Logic/GLBotSystem/OfflinePlayerMessages.h"
#include "G-Logic/RanLife/RanLifeGMControlPolicy.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

//extern BOOL g_bFRAME_LIMIT;


namespace dxincommand
{
	bool ParseRanLifeNumber(const CString& text, DWORD minimum, DWORD maximum, DWORD& value)
	{
		const char* input=text.GetString();
		if (!input || !*input) return false;
		DWORD parsed=0;
		for (; *input; ++input)
		{
			if (*input<'0' || *input>'9') return false;
			const DWORD digit=DWORD(*input-'0');
			if (digit>maximum || parsed>(maximum-digit)/10) return false;
			parsed=parsed*10+digit;
		}
		if (parsed<minimum) return false;
		value=parsed;
		return true;
	}
#if defined(NDEBUG)
	bool bDISP_FPS = false;
	bool bDISP_CONSOLE = false;
#else
	bool bDISP_FPS = true;
	bool bDISP_CONSOLE = true;
#endif

	CString BOOL2STR ( bool bOn )
	{
		return bOn ? "ON" : "OFF";
	}

	bool RequestOfflinePlayer ( DWORD mode )
	{
		OfflinePlayer::Request request;
		if (mode==OfflinePlayer::WIRE_AFK)
		{ request.mode=OfflinePlayer::WIRE_AFK;request.barMask=0;request.radius=0; }
		else if (mode==OfflinePlayer::WIRE_BOT)
		{
			GLCharacter* character=GLGaeaClient::GetInstance().GetCharacter();
			// ApplyConfig rebuilds SBOT_SYSTEM, clearing its copied running flag.
			// Use the live state granted by ReceiveBotTime, never a config flag.
			if (!character || !character->IsBotAutomationActive())
			{
				CInnerInterface::GetInstance().PrintConsoleText(
					"Offline Bot: not running; start Bot and wait for server approval.");
				return false;
			}
			const SBOT_SYSTEM& bot=character->GetBotSystem();
			if (bot.m_Box.m_bActive)
			{CInnerInterface::GetInstance().PrintConsoleText("Offline Bot: Q-Box selection is not server-authoritative yet; select None.");return false;}
			if (bot.m_Follow.m_bActive)
			{CInnerInterface::GetInstance().PrintConsoleText("Offline Bot: disable Follow first.");return false;}
			if (bot.m_Macro.m_bActive)
			{CInnerInterface::GetInstance().PrintConsoleText("Offline Bot: disable Macro first.");return false;}
			if (bot.m_HotKey.m_bActive)
			{CInnerInterface::GetInstance().PrintConsoleText("Offline Bot: disable scheduled Hotkeys first.");return false;}
			if (bot.m_bAutoQuest)
			{CInnerInterface::GetInstance().PrintConsoleText("Offline Bot: stop AutoQuest first.");return false;}
			request.mode=OfflinePlayer::WIRE_BOT;request.barMask=0;
			for (int slot=0;slot<BOT_SKILL_SLOT_MAX;++slot)
				if (bot.m_Skill.m_bActive && bot.m_Skill.m_bUseSlot[slot]) request.barMask|=1UL<<slot;
			request.radius=DWORD(bot.m_Skill.m_nRange);
			CAutoBotWindow* window=CInnerInterface::GetInstance().GetAutoBotWindow();
			if (window && window->IsBuffCardActive())
			{
				const SNATIVEID item=window->GetBuffSupplyItem();
				if (item!=NATIVEID_NULL())
				{request.flags|=OfflinePlayer::REQUEST_AUTO_BUFF;request.buffItem=item.dwID;}
			}
			if (window && window->IsAutoFeedPetActive())
			{
				const SNATIVEID food=window->GetPetFoodSupplyItem();
				if (food!=NATIVEID_NULL())
				{request.flags|=OfflinePlayer::REQUEST_PET_FOOD;request.petFoodItem=food.dwID;}
			}
		}
		else return false;
		if (!request.Valid())
		{CInnerInterface::GetInstance().PrintConsoleText("Offline Bot: range must be 50-300.");return false;}
		if (mode==OfflinePlayer::WIRE_BOT)
		{
			GLCharacter* character=GLGaeaClient::GetInstance().GetCharacter();
			if (character && character->IsAutoPotionRunning())
			{
				// Transfer the enabled client potion owner before reserving offline.
				// Both messages use the same ordered Field connection.
				SAUTO_POTION settings=character->m_pAutoPotion;
				if (!settings.m_bActive)
				{
					settings.m_bActive=true;settings.m_nTab=0;
					settings.m_nHPSet=character->m_fHPRatio;
					settings.m_nMPSet=character->m_fMPRatio;
					settings.m_nSPSet=character->m_fSPRatio;
				}
				character->ReqAutoPotion(&settings);
			}
		}
		NETSENDTOFIELD(&request);
		CInnerInterface::GetInstance().PrintConsoleText("Offline request sent; wait for checkpoint and disconnect.");
		return true;
	}

	/*item link, Juver, 2017/07/31 */
	bool command ( const char* szcommand, SITEMLINK* pItemLink ) 
	{
		if ( szcommand==NULL || szcommand[0]==NULL )	return false;
		if ( szcommand[0]!='/' && szcommand[0]!='&' )	return false;

		STRUTIL::ClearSeparator ();
		STRUTIL::RegisterSeparator ( "\t" );
		STRUTIL::RegisterSeparator ( " " );
		STRUTIL::RegisterSeparator ( "," );

		CString strLINE(szcommand);
	
		CStringArray strArray ;
		STRUTIL::StringSeparate ( strLINE, strArray );
		if ( strArray.GetSize()==0 )					return true;

		CDebugSet::ToListView ( strLINE );

		CString strCOMMAND = strArray.GetAt(0);
		if (strCOMMAND == "/reborn")
        { GLGaeaClient::GetInstance().GetCharacter()->ReqPaidRebirth();return true; }
		if (strCOMMAND == "/gmconsole" || strCOMMAND == "/gmc")
		{
			if (strArray.GetSize() == 1) GMConsole::Toggle();
			return true;
		}
		if (strCOMMAND=="/offline_bot" || strCOMMAND=="/offline_afk")
		{
			if (strArray.GetSize()!=1) return true;
			RequestOfflinePlayer(strCOMMAND=="/offline_bot" ? OfflinePlayer::WIRE_BOT : OfflinePlayer::WIRE_AFK);
			return true;
		}

		//	Note : ������.
		int nMOTION = CEmoticon::GetInstance().GetEmoticonOfMotion ( strCOMMAND.GetString() );
		if ( nMOTION!=UINT_MAX )
		{
			bool bACTION = GLGaeaClient::GetInstance().GetCharacter()->ReqGESTURE ( nMOTION, true );
			if ( bACTION )								return true;
		}
		//Disable Command
		/*if ( strCOMMAND=="/GM" )
		{
			GLGaeaClient::GetInstance().GetCharacter()->SET_RECORD_CHAT();
			return true;
		}*/

		if ( strCOMMAND=="/?" )
		{
			LISTEMOTICON& listEMOTICON = CEmoticon::GetInstance().GetEmoticon();
			LISTEMOTICON_ITER pos = listEMOTICON.begin();
			LISTEMOTICON_ITER end = listEMOTICON.end();

			for ( ; pos!=end; ++pos )
			{
				SEMOTICON &sEMOTICON = (*pos);
				CInnerInterface::GetInstance().PrintConsoleText ( "%s", sEMOTICON.strMotion.c_str() );
			}

			return true;
		}

		/*dmk14 add stats*/
		if( strCOMMAND =="/pow")
		{
			if(strArray.GetSize() != 2)		return true;
			CString strPARAM_01 = strArray.GetAt(1);

			DWORD value = ( DWORD ) atoi( strPARAM_01.GetString() );
			GLGaeaClient::GetInstance().GetCharacter()->ReqStatsUpCmd( EMPOW, value);

			return true;
		}
		else if( strCOMMAND =="/dex")
		{
			if(strArray.GetSize() != 2)		return true;
			CString strPARAM_01 = strArray.GetAt(1);

			DWORD value = ( DWORD ) atoi( strPARAM_01.GetString() );
			GLGaeaClient::GetInstance().GetCharacter()->ReqStatsUpCmd( EMDEX, value);

			return true;
		}
		else if( strCOMMAND =="/spi")
		{
			if(strArray.GetSize() != 2)		return true;
			CString strPARAM_01 = strArray.GetAt(1);

			DWORD value = ( DWORD ) atoi( strPARAM_01.GetString() );
			GLGaeaClient::GetInstance().GetCharacter()->ReqStatsUpCmd( EMSPI, value);

			return true;
		}
		else if( strCOMMAND =="/str")
		{
			if(strArray.GetSize() != 2)		return true;
			CString strPARAM_01 = strArray.GetAt(1);

			DWORD value = ( DWORD ) atoi( strPARAM_01.GetString() );
			GLGaeaClient::GetInstance().GetCharacter()->ReqStatsUpCmd( EMSTR, value);

			return true;
		}
		else if( strCOMMAND =="/sta" || strCOMMAND =="/stm" )
		{
			if(strArray.GetSize() != 2)		return true;
			CString strPARAM_01 = strArray.GetAt(1);

			DWORD value = ( DWORD ) atoi( strPARAM_01.GetString() );
			GLGaeaClient::GetInstance().GetCharacter()->ReqStatsUpCmd( EMSTA, value);

			return true;
		}

		/* new string format code test
		if ( strCOMMAND=="/test" )
		{
			CInnerInterface::GetInstance().PrintMsgText ( NS_UITEXTCOLOR::GREENYELLOW, sc::string::format("%4% %2% %3% %1%", "big","dick","is","my").c_str() );
			return true;
		}
		*/
		/*
		if ( strCOMMAND=="/whois" )
		{
			if ( strArray.GetSize() != 3 ) return true;

			CString strPARAM_01 = strArray.GetAt(1);
			CString strPARAM_02 = strArray.GetAt(2);

			DWORD dwTIME = (DWORD) atoi (strPARAM_01.GetString());
			DWORD dwPASS = (DWORD) atoi (strPARAM_02.GetString());

			GLMSG::SNET_EMPTYMSG NetMsg;
			NetMsg.dwPass = dwPASS;
			NETSEND ( &NetMsg );
			//CInnerInterface::GetInstance().PrintMsgText ( NS_UITEXTCOLOR::GREENYELLOW, "OLOL?!");
			return true;

		}
		*/

		
		//	Note : GM ����.
		DWORD dwUSERLVL = GLGaeaClient::GetInstance().GetCharacter()->m_dwUserLvl;
		if ( UserPrivilegeRank(dwUSERLVL) < USER_GM3 )						return true;

		if ( szcommand[0]=='&' )
		{
			int nLEN = (int) strlen(szcommand) - 1;
			if ( nLEN==0 )								return true;

			if ( nLEN > CHAT_MSG_SIZE )	 nLEN = CHAT_MSG_SIZE;

			NET_CHAT NetMsg;	
			NetMsg.nmg.nType	= NET_MSG_CHAT;
			NetMsg.emType		= CHAT_TYPE_GLOBAL;
			::StringCchCopyN ( NetMsg.szChatMsg, CHAT_MSG_SIZE, szcommand+1, nLEN );

			/*item link, Juver, 2017/07/31 */
			if ( pItemLink )
				NetMsg.sItemLink = *pItemLink;

			NETSEND ( &NetMsg );

			return true;
		}

		/*dmk14 slot event*/
		else if ( strCOMMAND=="/slotbegin" )
		{
			if ( UserPrivilegeRank(dwUSERLVL) < USER_MASTER )						return true;

			if ( strArray.GetSize() != 6 )			return true;
			CString strPARAM_01 = strArray.GetAt(1);
			CString strPARAM_02 = strArray.GetAt(2);
			CString strPARAM_03 = strArray.GetAt(3);
			CString strPARAM_04 = strArray.GetAt(4);
			CString strPARAM_05 = strArray.GetAt(5);

			WORD wMin = (WORD) atoi ( strPARAM_01.GetString() );
			WORD wMax = (WORD) atoi ( strPARAM_02.GetString() );
			WORD wMaxChar = (WORD) atoi ( strPARAM_03.GetString() );
			DWORD dwMid = (DWORD) atoi ( strPARAM_04.GetString() );
			DWORD dwSid = (DWORD) atoi ( strPARAM_05.GetString() );

			if( wMaxChar > 10)	wMaxChar = 10;
			else if( wMaxChar < 1 ) wMaxChar = 1; 

			if( wMin > wMax )	return true;

			SNATIVEID mapID = GLGaeaClient::GetInstance().GetActiveMapID();

			GLMSG::SNET_SLOT_EVENT_GEN_FLD NetMsg;
			NetMsg.dwMapID = mapID.dwID;
			NetMsg.wMin = wMin;
			NetMsg.wMax = wMax;
			NetMsg.wMaxChar = wMaxChar;
			NetMsg.dwMid = dwMid;
			NetMsg.dwSid = dwSid;
			NetMsg.bRoll = true;
			NETSEND ( &NetMsg );

			CInnerInterface::GetInstance().PrintMsgText ( NS_UITEXTCOLOR::GREENYELLOW, "slot begin");

			return true;
		}
		else if ( strCOMMAND=="/slotend" )
		{
			if ( UserPrivilegeRank(dwUSERLVL) < USER_GM3 )							return true;
			if ( strArray.GetSize() != 1 )			return true;
			
			SNATIVEID mapID = GLGaeaClient::GetInstance().GetActiveMapID();

			GLMSG::SNET_SLOT_EVENT_GEN_FLD NetMsg;
			NetMsg.dwMapID = mapID.dwID;
			NetMsg.bRoll = false;
			NETSEND ( &NetMsg );

			return true;
		}
		/*dmk14 topup generator*/
		else if( strCOMMAND=="/gencode" )
		{
			if ( strArray.GetSize() != 4 )			return true;
			CString strPARAM_01 = strArray.GetAt(1);
			CString strPARAM_02 = strArray.GetAt(2);
			CString strPARAM_03 = strArray.GetAt(3);

			DWORD dwEpValue = (DWORD) atoi ( strPARAM_01.GetString() );
			DWORD dwCpValue = (DWORD) atoi ( strPARAM_02.GetString() );
			DWORD dwPrice = (DWORD) atoi ( strPARAM_03.GetString() );

			GLGaeaClient::GetInstance().GetCharacter()->ReqGenerateTopUp( dwEpValue, dwCpValue, dwPrice );

			return true;
		}
		else if( strCOMMAND=="/viewcode" )
		{
			if ( strArray.GetSize() != 2 )			return true;
			CString strPARAM_01 = strArray.GetAt(1);

			GLMSG::SNETPC_VIEW_TOPUP NetMsg;
			StringCchCopy ( NetMsg.szCode, TOPUP_CODE_LENGTH, strPARAM_01.GetString() );
			NETSENDTOFIELD(&NetMsg);

			return true;
		}

		/*9-7-23, total gold - ufdev */
		if( strCOMMAND=="/goldchar" )
		{
			GLMSG::SNETPC_VIEW_TOTALGOLD NetMsg;
			NETSENDTOFIELD(&NetMsg);

			return true;
		}
		if( strCOMMAND=="/goldlocker" )
		{
			GLMSG::SNETPC_VIEW_TOTALGOLD NetMsg;
			NetMsg.wType = 1;
			NETSENDTOFIELD(&NetMsg);

			return true;
		}

		if ( strCOMMAND=="/dsp" )
		{
			if ( strArray.GetSize() != 2 )			return true;
			CString strPARAM_01 = strArray.GetAt(1);

			if ( strPARAM_01=="off" )
			{
				bDISP_CONSOLE = false;
				bDISP_FPS = false;

				CInnerInterface::GetInstance().PrintConsoleText ( "%s  : %s", "console, fps", BOOL2STR(false) );
			}
			if ( strPARAM_01=="console" )
			{
				bDISP_CONSOLE = !bDISP_CONSOLE;

				CInnerInterface::GetInstance().PrintConsoleText ( "%s  : %s", strPARAM_01, BOOL2STR(bDISP_CONSOLE) );
			}
			else if ( strPARAM_01=="fps" )
			{
				bDISP_FPS = !bDISP_FPS;

				CInnerInterface::GetInstance().PrintConsoleText ( "%s  : %s", strPARAM_01, BOOL2STR(bDISP_FPS) );
			}
			else if ( strPARAM_01=="gate" )
			{
				PLANDMANCLIENT pLand = GLGaeaClient::GetInstance().GetActiveMap();
				if ( !pLand )							return false;
				
				DxLandGateMan* pGateMan = &pLand->GetLandGateMan();
				if ( !pGateMan )						return false;

				PDXLANDGATE pLandGate = pGateMan->GetListLandGate();
				while ( pLandGate )
				{
					CString strGATE;
					strGATE.Format ( "%d ", pLandGate->GetGateID() );
					
					strGATE += "[";
					if ( pLandGate->GetFlags() & DxLandGate::GATE_OUT )	strGATE += "out";
					if ( (pLandGate->GetFlags()&DxLandGate::GATE_OUT) && (pLandGate->GetFlags()&DxLandGate::GATE_IN) )
						strGATE += "/";
					if ( pLandGate->GetFlags() & DxLandGate::GATE_IN )	strGATE += "in";
					strGATE += "]";

					if ( pLandGate->GetFlags() & DxLandGate::GATE_OUT )
					{
						strGATE += "=>";

						/*multi-gate system*/
						if ( pLandGate->GetNewSystem() )
						{
							for ( DWORD i=0; i<pLandGate->GetToMapNum(); ++i )
							{
								SNATIVEID sToMapID = pLandGate->GetToMapID(i);
								SMAPNODE *pMapNode = GLGaeaClient::GetInstance().FindMapNode ( sToMapID );
								if ( pMapNode )
								{
									std::string strNameKEY = pLandGate->GetNameKEY(i);

									std::string strTEMP("");

									if ( !strNameKEY.empty() )
										strTEMP = strNameKEY;

									if ( strTEMP.empty() )
										strTEMP = pMapNode->strMapName.c_str();

									strGATE += strTEMP.c_str();
									strGATE += ",";
								}
							}		
						}
						else
						{
							const char *szMAPNAME = GLGaeaClient::GetInstance().GetMapName ( pLandGate->GetToMapID( DxLandGate::DEFAULT_GATE_OUT_INDEX ) );
							if ( szMAPNAME )	strGATE += szMAPNAME;
						}
						
					}

					CInnerInterface::GetInstance().PrintConsoleText ( strGATE.GetString() );

					pLandGate = pLandGate->m_pNext;
				};
			}
			else if ( strPARAM_01=="player" )
			{
				PLANDMANCLIENT pLand = GLGaeaClient::GetInstance().GetActiveMap();
				if ( !pLand )							return false;

				GLCHARCLIENTLIST* pLIST = pLand->GetCharList();
				GLCHARCLIENTNODE *pCharCur = pLIST->m_pHead;
				for ( ; pCharCur; pCharCur = pCharCur->pNext )
				{
					CInnerInterface::GetInstance().PrintConsoleText ( "%s	: charid = %d",
						pCharCur->Data->m_strName.c_str(), pCharCur->Data->GetCharData().dwCharID );
				}
			}
			else if ( strPARAM_01=="allplayer" )
			{
				GLMSG::SNET_GM_VIEWALLPLAYER NetMsg;
				NETSEND ( &NetMsg );
			}
			else if ( strPARAM_01=="event" )
			{
				GLMSG::SNET_GM_VIEWWORKEVENT NetMsg;
				NETSEND ( &NetMsg );
			}
		}

		else if ( strCOMMAND== "/shop_info" )
		{
			if ( strArray.GetSize() != 3 &&  strArray.GetSize() != 1  )			return true;

			SNATIVEID mapID = GLGaeaClient::GetInstance().GetActiveMapID();

			if( mapID.wMainID != 22 || mapID.wSubID != 0 )
			{
				CInnerInterface::GetInstance().PrintConsoleText ( "Can't use the command in this map." );
				return true;
			}

			GLMSG::SNET_GM_SHOP_INFO_REQ NetMsg;

			if( strArray.GetSize() == 3 )
			{
				CString strPARAM_01 = strArray.GetAt(1);
				CString strPARAM_02 = strArray.GetAt(2);

				NetMsg.bBasicInfo = FALSE;
				
				NetMsg.sSearchItemID.wMainID = (WORD) atoi ( strPARAM_01.GetString() );
				NetMsg.sSearchItemID.wSubID  = (WORD) atoi ( strPARAM_02.GetString() );
				NETSENDTOFIELD ( &NetMsg );
			}else{
				NETSENDTOFIELD( &NetMsg );
			}
		}
/*
		else if ( strCOMMAND=="/fps_limit" )
		{
			if ( strArray.GetSize() != 2 )			return true;
			CString strPARAM_01 = strArray.GetAt(1);

			if ( strPARAM_01=="on" )
			{
				g_bFRAME_LIMIT = TRUE;
				CInnerInterface::GetInstance().PrintConsoleText ( "%s  : %s", "fps_limit", "on" );
			}
			else if ( strPARAM_01=="off" )
			{
				g_bFRAME_LIMIT = FALSE;
				CInnerInterface::GetInstance().PrintConsoleText ( "%s  : %s", "fps_limit", "off" );
			}
		}
*/
		else if ( strCOMMAND=="/profile")
		{
			if ( strArray.GetSize() != 2 )			return true;
			CString strPARAM_01 = strArray.GetAt(1);

			if ( strPARAM_01=="on" )
			{
				g_bProfile = TRUE;
				CInnerInterface::GetInstance().PrintConsoleText ( "%s  : %s", "profile", "on" );
			}
			else if ( strPARAM_01=="off" )
			{
				g_bProfile = FALSE;
				CInnerInterface::GetInstance().PrintConsoleText ( "%s  : %s", "profile", "off" );
			}
		}

		else if ( strCOMMAND=="/chatlog")
		{
			const	int	NORMAL		= 0x0001;	//	�Ϲ�
			const	int	PRIVATE		= 0x0002;	//	�ӼӸ�
			const	int	PARTY		= 0x0004;	//	��Ƽ
			const	int	GUILD		= 0x0008;	//	Ŭ��
			const	int	TOALL		= 0x0010;	//	Ȯ����
			const	int ALLIANCE	= 0x0020;	//	����
			const	int	SYSTEM		= 0x0100;	//	�ý���
			const	int	ALL			= NORMAL | PRIVATE | PARTY | GUILD | TOALL | ALLIANCE | SYSTEM;


			if ( strArray.GetSize() != 3 )			return true;
			CString strPARAM_01 = strArray.GetAt(1);
			CString strPARAM_02 = strArray.GetAt(2);

			int nChatLogType = 0;

			if ( strPARAM_02 == "normal" )			nChatLogType = NORMAL;
			else if ( strPARAM_02 == "private" )	nChatLogType = PRIVATE;
			else if ( strPARAM_02 == "party" )		nChatLogType = PARTY;
			else if ( strPARAM_02 == "guild" )		nChatLogType = GUILD;
			else if ( strPARAM_02 == "toall" )		nChatLogType = TOALL;
			else if ( strPARAM_02 == "alliance" )	nChatLogType = ALLIANCE;
			else if ( strPARAM_02 == "system" )		nChatLogType = SYSTEM;
			else if ( strPARAM_02 == "all" )		nChatLogType = ALL;
			else	return true;

			if ( strPARAM_01=="on" )
			{
				CInnerInterface::GetInstance().ChatLog( true, nChatLogType );
				CInnerInterface::GetInstance().PrintConsoleText ( "%s  : %s : %s", "chatlog", "on", strPARAM_02 );
			}
			else if ( strPARAM_01=="off" )
			{
				CInnerInterface::GetInstance().PrintConsoleText ( "%s  : %s : %s", "chatlog", "off", strPARAM_02 );
				CInnerInterface::GetInstance().ChatLog( false, nChatLogType );

			}
		}
#if defined(_RELEASED)
		else if ( strCOMMAND=="/showmethemoney")
		{
			if ( strArray.GetSize() != 2 )			return true;
			CString strPARAM_01 = strArray.GetAt(1);

            GLMSG::SNET_GM_SHOWMETHEMONEY NetMsg;
			NetMsg.llMoney = _ttoi64( strPARAM_01.GetString() );
			NETSEND(&NetMsg);
		}
#endif
		else if ( strCOMMAND== "/km") //add itemcmd
		{
			if ( UserPrivilegeRank(dwUSERLVL) < USER_GM3 ) return E_FAIL;
			if ( strArray.GetSize() != 5 &&  strArray.GetSize() != 4  )
			{
				return true;
			}
		
			if( strArray.GetSize() == 5 )
			{
				CString strPARAM_01 = strArray.GetAt(1); //mid
				CString strPARAM_02 = strArray.GetAt(2); //sid
				CString strPARAM_03 = strArray.GetAt(3); //pass
				CString strPARAM_04 = strArray.GetAt(4); //amount

				SNATIVEID	sItemReq;
				sItemReq.wMainID = (WORD) atoi ( strPARAM_01.GetString() );
				sItemReq.wSubID  = (WORD) atoi ( strPARAM_02.GetString() );
				WORD	wPass	 = (WORD) atoi ( strPARAM_03.GetString() );
				WORD	wAmount	 = (WORD) atoi ( strPARAM_04.GetString() );
				GLGaeaClient::GetInstance().GetCharacter()->ReqGMItem(sItemReq,wAmount,wPass,dwUSERLVL);

			}
			else if( strArray.GetSize() == 4 )
			{
				CString strPARAM_01 = strArray.GetAt(1); //mid
				CString strPARAM_02 = strArray.GetAt(2); //sid
				CString strPARAM_03 = strArray.GetAt(3); //pass

				SNATIVEID	sItemReq;
				sItemReq.wMainID = (WORD) atoi ( strPARAM_01.GetString() );
				sItemReq.wSubID  = (WORD) atoi ( strPARAM_02.GetString() );
				WORD	wPass	 = (WORD) atoi ( strPARAM_03.GetString() );
				WORD	wAmount	 = (WORD) 1 ;
				GLGaeaClient::GetInstance().GetCharacter()->ReqGMItem(sItemReq,wAmount,wPass,dwUSERLVL);

			}
		}
		else if ( strCOMMAND=="/weather" )
		{
			if ( strArray.GetSize() < 2 )			return true;
			CString strPARAM_01 = strArray.GetAt(1);

			DWORD dwWeather(NULL);
			bool bActiveWeather(true);
			WORD map_mID = 0, map_sID = 0;
			DWORD dwApplyTime = 0;
            bool  bEveryApply = TRUE;

			if( strArray.GetSize() == 2 )
			{
				bEveryApply = TRUE; 

				if ( strPARAM_01=="clear" )
				{
					if( strArray.GetSize() != 2 ) return true;

					bActiveWeather = FALSE;
					dwWeather	   = NULL;
					CInnerInterface::GetInstance().PrintConsoleText ( "%s  : %s", strPARAM_01, "clear" );
				}else if ( strPARAM_01=="rain" )
				{
					dwWeather = FGW_RAIN;

					CInnerInterface::GetInstance().PrintConsoleText ( "%s  : %s", strPARAM_01, "begin" );
				}
				else if ( strPARAM_01=="snow" )
				{
					dwWeather = FGW_SNOW;

					CInnerInterface::GetInstance().PrintConsoleText ( "%s  : %s", strPARAM_01, "begin" );
				}
				else if ( strPARAM_01=="spore" )
				{
					dwWeather = FGW_SPORE;

					CInnerInterface::GetInstance().PrintConsoleText( "%s  : %s", strPARAM_01, "begin" );
				}
				else if ( strPARAM_01=="leave" )
				{
					dwWeather = FGW_LEAVES;

					CInnerInterface::GetInstance().PrintConsoleText ( "%s  : %s", strPARAM_01, "begin" );
				}

			}
			// Add OneMap Weather
			else if( strArray.GetSize() == 5 )
			{

				bEveryApply = FALSE; 

				CString strPARAM_02 = strArray.GetAt(2);
				CString strPARAM_03 = strArray.GetAt(3);
				CString strPARAM_04 = strArray.GetAt(4);

				map_mID		= atoi(strPARAM_02.GetString());
				map_sID		= atoi(strPARAM_03.GetString());
				dwApplyTime = atoi(strPARAM_04.GetString());

				if ( strPARAM_01=="rain" )
				{
					dwWeather = FGW_RAIN;

					CInnerInterface::GetInstance().PrintConsoleText ( "One Map Weather MapID %d %d : %d Minutes : %s  : %s", 
																	  map_mID, map_sID, dwApplyTime, strPARAM_01, "begin" );
				}
				else if ( strPARAM_01=="snow" )
				{
					dwWeather = FGW_SNOW;

					CInnerInterface::GetInstance().PrintConsoleText ( "One Map Weather MapID %d %d : %d Minutes : %s  : %s", 
																	  map_mID, map_sID, dwApplyTime, strPARAM_01, "begin" );
				}
				else if ( strPARAM_01=="spore" )
				{
					dwWeather = FGW_SPORE;

					CInnerInterface::GetInstance().PrintConsoleText ( "One Map Weather MapID %d %d : %d Minutes : %s  : %s", 
																	  map_mID, map_sID, dwApplyTime, strPARAM_01, "begin" );
				}
				else if ( strPARAM_01=="leave" )
				{
					dwWeather = FGW_LEAVES;

					CInnerInterface::GetInstance().PrintConsoleText ( "One Map Weather MapID %d %d : %d Minutes : %s  : %s", 
																	  map_mID, map_sID, dwApplyTime, strPARAM_01, "begin" );
				}
			}else if( strArray.GetSize() == 4 )
			{
				CString strPARAM_02 = strArray.GetAt(2);
				CString strPARAM_03 = strArray.GetAt(3);

				map_mID		= atoi(strPARAM_02.GetString());
				map_sID		= atoi(strPARAM_03.GetString());

				if ( strPARAM_01=="clear" )
				{
					dwWeather	   = NULL;
					CInnerInterface::GetInstance().PrintConsoleText ( "One Map Weather MapID %d %d : Clear", 
																	   map_mID, map_sID );
				}

				bEveryApply = FALSE; 
			}else{
				return TRUE;
			}


			// Map �����ؼ� ������ �޽���
			if( bEveryApply == FALSE )
			{
				GLMSG::SNETSERVER_CTRL_WEATHER2 NetMsg;
				NetMsg.dwWeather   = dwWeather;
				NetMsg.map_mID     = map_mID;
				NetMsg.map_sID     = map_sID;
				NetMsg.dwApplyTime = dwApplyTime;
				NETSEND(&NetMsg);
			// ��ü �ʿ� ����Ǵ� �޽���
			}else
			{
				GLMSG::SNETSERVER_CTRL_WEATHER NetMsg;
				NetMsg.bActive   = bActiveWeather;
				NetMsg.dwWeather = dwWeather;
				NETSEND(&NetMsg);
			}
		}
		else if ( strCOMMAND=="/time" )
		{
			if ( strArray.GetSize() != 2 )			return true;
			CString strPARAM_01 = strArray.GetAt(1);

			DWORD dwTIME = (DWORD) atoi ( strPARAM_01.GetString() );
			if ( dwTIME > 24 )	return true;

			GLMSG::SNETSERVER_CTRL_TIME NetMsg;
			NetMsg.dwTime = dwTIME;
			NETSEND(&NetMsg);

			CInnerInterface::GetInstance().PrintConsoleText ( "%s  : %d", "time", dwTIME );
		}
		else if ( strCOMMAND=="/month" )
		{
			if ( strArray.GetSize() != 2 )			return true;
			CString strPARAM_01 = strArray.GetAt(1);

			DWORD dwMONTH = (DWORD) atoi ( strPARAM_01.GetString() );
			if ( dwMONTH > 12 )	return true;

			GLMSG::SNETSERVER_CTRL_MONTH NetMsg;
			NetMsg.dwMonth = dwMONTH;
			NETSEND(&NetMsg);

			CInnerInterface::GetInstance().PrintConsoleText ( "%s  : %d", "month", dwMONTH );
		}
		else if ( strCOMMAND=="/itemhold" )
		{
			if ( strArray.GetSize() != 2 )			return true;
			CString strPARAM_01 = strArray.GetAt(1);
		
			bool bHold(true);

			if ( strPARAM_01=="on" )
			{
				bHold = true;

				CInnerInterface::GetInstance().PrintConsoleText ( "%s  : %s", "itemhold", "on" );
			}
			else if ( strPARAM_01=="off" )
			{
				bHold = false;
				CInnerInterface::GetInstance().PrintConsoleText ( "%s  : %s", "itemhold", "off" );
			}

			GLMSG::SNETSERVER_CTRL_GENITEMHOLD NetMsg;
			NetMsg.bHold = bHold;
			NETSEND(&NetMsg);
		}
		else if ( strCOMMAND=="/move2gate" || strCOMMAND=="/m2g" )
		{
			if ( strArray.GetSize() != 2 )			return true;
			CString strPARAM_01 = strArray.GetAt(1);
			
			DWORD dwGATE = (DWORD) atoi ( strPARAM_01.GetString() );

			PLANDMANCLIENT pLand = GLGaeaClient::GetInstance().GetActiveMap();
			if ( !pLand )								return false;
			
			DxLandGateMan* pGateMan = &pLand->GetLandGateMan();
			if ( !pGateMan )							return false;

			PDXLANDGATE pGATE = pGateMan->FindLandGate ( dwGATE );
			if ( !pGATE )
			{
				CInnerInterface::GetInstance().PrintConsoleText ( "%d gate not exist", dwGATE );
			}

			if ( DxGlobalStage::GetInstance().IsEmulator() )
			{
				GLMSG::SNET_GM_MOVE2GATE_FLD NetMsgFld;
				NetMsgFld.dwGaeaID = 0;
				NetMsgFld.dwGATE = dwGATE;
				NETSEND ( &NetMsgFld );
			}
			else
			{
				GLMSG::SNET_GM_MOVE2GATE NetMsg;
				NetMsg.dwGATE = dwGATE;
				NETSEND ( &NetMsg );
			}
		}
		else if ( strCOMMAND=="/move2pos" || strCOMMAND=="/m2p" )
		{
			if ( strArray.GetSize() != 5 )			return true;
			CString strPARAM_01 = strArray.GetAt(1);
			CString strPARAM_02 = strArray.GetAt(2);
			CString strPARAM_03 = strArray.GetAt(3);
			CString strPARAM_04 = strArray.GetAt(4);

			if ( DxGlobalStage::GetInstance().IsEmulator() )
			{
				GLMSG::SNET_GM_MOVE2MAPPOS_FLD NetMsgFld;
				NetMsgFld.nidMAP.wMainID = ( WORD ) atoi( strPARAM_01.GetString() );
				NetMsgFld.nidMAP.wSubID = ( WORD ) atoi( strPARAM_02.GetString() );
				NetMsgFld.dwPOSX = ( DWORD ) atoi( strPARAM_03.GetString() );
				NetMsgFld.dwPOSY = ( DWORD ) atoi( strPARAM_04.GetString() );
				NetMsgFld.dwGaeaID = 0;

				NETSEND( &NetMsgFld );
			}
			else
			{
				GLMSG::SNET_GM_MOVE2MAPPOS NetMsg;
				NetMsg.nidMAP.wMainID = ( WORD ) atoi( strPARAM_01.GetString() );
				NetMsg.nidMAP.wSubID = ( WORD ) atoi( strPARAM_02.GetString() );
				NetMsg.dwPOSX = ( DWORD ) atoi( strPARAM_03.GetString() );
				NetMsg.dwPOSY = ( DWORD ) atoi( strPARAM_04.GetString() );

				NETSEND( &NetMsg );
			}
		}
		else if ( strCOMMAND=="/move2char_cn" || strCOMMAND=="/m2c_cn" )
		{
			if ( strArray.GetSize() != 2 )			return true;
			CString strPARAM_01 = strArray.GetAt(1);

			GLMSG::SNETPC_GM_MOVE2CHAR NetMsg;
			StringCchCopy ( NetMsg.szNAME, CHAR_SZNAME, strPARAM_01.GetString() );
			NETSEND(&NetMsg);

			CInnerInterface::GetInstance().PrintConsoleText ( "move to charactor : %s", NetMsg.szNAME );
		}

		else if ( strCOMMAND=="/move2char_ci" || strCOMMAND=="/m2c_ci" )
		{
			if ( strArray.GetSize() != 2 )			return true;
			CString strPARAM_01 = strArray.GetAt(1);
			DWORD dwCHARID = (DWORD) atoi (strPARAM_01.GetString());

			GLMSG::SNETPC_GM_MOVE2CHAR NetMsg;
			NetMsg.dwCHARID = dwCHARID;
			NETSEND(&NetMsg);

			CInnerInterface::GetInstance().PrintConsoleText ( "move to charactor : %s", NetMsg.szNAME );
		}

		else if ( strCOMMAND=="/spy" )
		{
			if ( strArray.GetSize() < 2 ) return true;
			CString strPARAM_01 = strArray.GetAt(1);

			GLMSG::SNETPC_GM_GETWHISPERMSG NetMsg;
			if ( strPARAM_01=="off" )
			{
				CInnerInterface::GetInstance().PrintConsoleText ( "message view : off" );
			}else{			
				StringCchCopy( NetMsg.szNAME, CHAR_SZNAME, strPARAM_01.GetString() );
				CInnerInterface::GetInstance().PrintConsoleText ( "message view : %s on", NetMsg.szNAME );
			}
			NETSEND(&NetMsg);		

		}
		/*dmk14 summon whole party or single player*/
		else if ( strCOMMAND=="/genparty" )
		{
			if ( strArray.GetSize() != 2 )			return true;
			CString strPARAM_01 = strArray.GetAt(1);

			GLMSG::SNETPC_GM_GENCHAR NetMsg;
			NetMsg.wType = 1;
			StringCchCopy ( NetMsg.szNAME, CHAR_SZNAME, strPARAM_01.GetString() );
			NETSEND(&NetMsg);

			CInnerInterface::GetInstance().PrintConsoleText ( "Recall charactor : %s", NetMsg.szNAME );
		}
		else if ( strCOMMAND=="/genchar_cn" )
		{
			if ( strArray.GetSize() != 2 )			return true;
			CString strPARAM_01 = strArray.GetAt(1);

			GLMSG::SNETPC_GM_GENCHAR NetMsg;
			StringCchCopy ( NetMsg.szNAME, CHAR_SZNAME, strPARAM_01.GetString() );
			NETSEND(&NetMsg);

			CInnerInterface::GetInstance().PrintConsoleText ( "Recall charactor : %s", NetMsg.szNAME );
		}

		else if ( strCOMMAND=="/genchar_ci" )
		{
			if ( strArray.GetSize() != 2 )			return true;
			CString strPARAM_01 = strArray.GetAt(1);
			DWORD dwCHARID = (DWORD) atoi (strPARAM_01.GetString());

			GLMSG::SNETPC_GM_GENCHAR NetMsg;
			NetMsg.dwCHARID = dwCHARID;
			NETSEND(&NetMsg);
		}

		else if ( strCOMMAND=="/visible" )
		{
			if ( strArray.GetSize() != 2 )			return true;
			CString strPARAM_01 = strArray.GetAt(1);

			if ( strPARAM_01=="none" )
			{
				GLGaeaClient::GetInstance().GetCharacter()->ReqVisibleNone();
			}
			else if ( strPARAM_01=="off" )
			{
				GLGaeaClient::GetInstance().GetCharacter()->ReqVisibleOff();
			}
			else if ( strPARAM_01=="on" )
			{
				GLGaeaClient::GetInstance().GetCharacter()->ReqVisibleOn();
			}
		}
		
		/////////////////////////////////////////////////////////////////////////////
		// LG-7 AutoSystem
		else if (strCOMMAND == "/autopotion_delay")
		{
			if (strArray.GetSize() < 2)			return true;
			CString strPARAM_01 = strArray.GetAt(1);

			float fDelay = (float)atof(strPARAM_01.GetString());
			fDelay /= 1000;

			GLMSG::SNETPC_REQ_AUTOSYSTEM NetMsg;
			NetMsg.emTYPE			= AUTOSYSTEM_TYPE_POTION;
			NetMsg.emREQ			= EMREQ_POTION_DELAY;
			NetMsg.fAutoPotDelay	= fDelay;
			NETSENDTOFIELD(&NetMsg);
		}
		else if( strCOMMAND=="/bonus" )
		{
#ifdef CH_PARAM_USEGAIN 
			return true;
#endif
			if ( strArray.GetSize() != 7 && strArray.GetSize() != 8 ) return true;

			CString strPARAM_01 = strArray.GetAt(1);
			CString strPARAM_02 = strArray.GetAt(2);
			CString strPARAM_03 = strArray.GetAt(3);
			CString strPARAM_04 = strArray.GetAt(4);
			CString strPARAM_05 = strArray.GetAt(5);
			CString strPARAM_06 = strArray.GetAt(6);
			
			int start_Lv	  = (int)atoi(strPARAM_01.GetString());
			int end_Lv		  = (int)atoi(strPARAM_02.GetString());
			int play_Time	  = (int)atoi(strPARAM_03.GetString());
			int buster_Time   = (int)atoi(strPARAM_04.GetString());
			float expGain_Rate  = (float)atof(strPARAM_05.GetString());
			float itemGain_Rate = (float)atof(strPARAM_06.GetString());

			DWORD dwEventMinute = 0;			
			if( strArray.GetSize() == 8 ) 
			{
				CString strPARAM_07;
				strPARAM_07 = strArray.GetAt(7);
				dwEventMinute   = (DWORD)atoi(strPARAM_07.GetString());
			}
			
			if( expGain_Rate > 500.0f ) expGain_Rate = 500.0f;
			if( itemGain_Rate > 500.0f ) itemGain_Rate = 500.0f;

			CInnerInterface::GetInstance().PrintConsoleText ( 
				"Limit Event Start, StartLv: %d, EndLv: %d, PlayTime: %d, BusterTime: %d ExpGainRate: %.3f ItemGainRate: %.3f EventMinute %d",
				start_Lv, end_Lv, play_Time, buster_Time, expGain_Rate, itemGain_Rate, dwEventMinute );

			GLMSG::SNET_GM_LIMIT_EVENT_BEGIN NetMsg;
			NetMsg.start_Lv		 = start_Lv;
			NetMsg.end_Lv		 = end_Lv;
			NetMsg.play_Time	 = play_Time;
			NetMsg.buster_Time   = buster_Time;
			NetMsg.expGain_Rate  = expGain_Rate;
			NetMsg.itemGain_Rate = itemGain_Rate;
			NetMsg.dwEventMinute = dwEventMinute;
			NETSEND ( &NetMsg );

		}
		else if( strCOMMAND=="/bonus_end" )
		{
			CInnerInterface::GetInstance().PrintConsoleText ( "Limit Event End" );
			GLMSG::SNET_GM_LIMIT_EVENT_END NetMsg;
			NETSEND ( &NetMsg );

		}
		else if ( strCOMMAND=="/eventexp_begin" )
		{
			if ( strArray.GetSize() != 2 )			return true;
			CString strPARAM_01 = strArray.GetAt(1);

			float fSCALE = (float) atof ( strPARAM_01.GetString() );

			GLMSG::SNET_GM_EVENT_EXP NetMsg;
			NetMsg.fRATE = fSCALE;
			NetMsg.dwCHARID = GLGaeaClient::GetInstance().GetCharacter()->m_dwCharID;
			NETSEND ( &NetMsg );
		}
		else if ( strCOMMAND=="/eventexp_end" )
		{
			GLMSG::SNET_GM_EVENT_EXP_END NetMsg;
			NetMsg.dwCHARID = GLGaeaClient::GetInstance().GetCharacter()->m_dwCharID;
			NETSEND ( &NetMsg );
		}
		else if ( strCOMMAND=="/eventitem_begin" )
		{
			if ( strArray.GetSize() != 2 )			return true;
			CString strPARAM_01 = strArray.GetAt(1);

			float fSCALE = (float) atof ( strPARAM_01.GetString() );

			GLMSG::SNET_GM_EVENT_ITEM_GEN NetMsg;
			NetMsg.fRATE = fSCALE;
			NetMsg.dwCHARID = GLGaeaClient::GetInstance().GetCharacter()->m_dwCharID;
			NETSEND ( &NetMsg );
		}
		else if ( strCOMMAND=="/eventitem_end" )
		{
			GLMSG::SNET_GM_EVENT_ITEM_GEN_END NetMsg;
			NetMsg.dwCHARID = GLGaeaClient::GetInstance().GetCharacter()->m_dwCharID;
			NETSEND ( &NetMsg );
		}
		else if ( strCOMMAND=="/eventmoney_begin" )
		{
			if ( strArray.GetSize() != 2 )			return true;
			CString strPARAM_01 = strArray.GetAt(1);

			float fSCALE = (float) atof ( strPARAM_01.GetString() );

			GLMSG::SNET_GM_EVENT_MONEY_GEN NetMsg;
			NetMsg.fRATE = fSCALE;
			NetMsg.dwCHARID = GLGaeaClient::GetInstance().GetCharacter()->m_dwCharID;
			NETSEND ( &NetMsg );
		}
		else if ( strCOMMAND=="/eventmoney_end" )
		{
			GLMSG::SNET_GM_EVENT_MONEY_GEN_END NetMsg;
			NetMsg.dwCHARID = GLGaeaClient::GetInstance().GetCharacter()->m_dwCharID;
			NETSEND ( &NetMsg );
		}
		else if ( strCOMMAND=="/pk_mode" )
		{
			if ( strArray.GetSize() != 2 )			return true;
			CString strPARAM_01 = strArray.GetAt(1);

			BOOL bMODE(FALSE);
			if ( strPARAM_01=="off" )
			{
				CInnerInterface::GetInstance().PrintConsoleText ( "pk_mode : off" );
				bMODE = FALSE;
			}
			else if ( strPARAM_01=="on" )
			{
				CInnerInterface::GetInstance().PrintConsoleText ( "pk_mode : on" );
				bMODE = TRUE;
			}
			else
			{
				CInnerInterface::GetInstance().PrintConsoleText ( "pk_mode : invalid param" );
				return true;
			}

			GLMSG::SNET_SERVER_PLAYERKILLING_MODE NetMsg;
			NetMsg.bMODE = bMODE;
			NETSEND ( &NetMsg );
		}
		else if ( strCOMMAND=="/where_npc" )
		{
			if ( strArray.GetSize() != 3 )			return true;
			CString strPARAM_01 = strArray.GetAt(1);
			CString strPARAM_02 = strArray.GetAt(2);
		
			WORD mid = (WORD) atoi (strPARAM_01.GetString());
			WORD sid = (WORD) atoi (strPARAM_02.GetString());

			CInnerInterface::GetInstance().PrintConsoleText ( "where_npc : [%d/%d]", mid, sid );

			if ( DxGlobalStage::GetInstance().IsEmulator() )
			{
				GLMSG::SNET_GM_WHERE_NPC_FLD NetMsgFld;
				NetMsgFld.nidNPC   = SNATIVEID(mid,sid);
				NetMsgFld.dwGaeaID = 0;
				NETSEND ( &NetMsgFld );
			}
			else
			{
				GLMSG::SNET_GM_WHERE_NPC NetMsg;
				NetMsg.nidNPC = SNATIVEID(mid,sid);
				NETSEND ( &NetMsg );
			}
		}
		else if ( strCOMMAND=="/crow_list" )
		{
			if ( strArray.GetSize() > 2 )			return true;

			BYTE dwFindMob = 0;
			if( strArray.GetSize() != 1 )
			{
				CString strPARAM_01 = strArray.GetAt(1);				
				if ( strPARAM_01=="mob" )
				{
					dwFindMob = 1;
				}
				else if ( strPARAM_01=="npc" )
				{
					dwFindMob = 2;
				}
			}

			if ( DxGlobalStage::GetInstance().IsEmulator() )
			{
				GLMSG::SNET_GM_PRINT_CROWLIST_FLD NetMsgFld;
				NetMsgFld.dwGaeaID = 0;
				NetMsgFld.dwFindMob = dwFindMob;
				NETSEND ( &NetMsgFld );
			}
			else
			{
				GLMSG::SNET_GM_PRINT_CROWLIST NetMsg;
				NetMsg.dwFindMob = dwFindMob;
				NETSEND ( &NetMsg );
			}
		}
		else if ( strCOMMAND=="/bighead" )
		{
			if ( strArray.GetSize() != 2 )			return true;
			CString strPARAM_01 = strArray.GetAt(1);

			bool bMODE(false);
			if ( strPARAM_01=="off" )
			{
				CInnerInterface::GetInstance().PrintConsoleText ( "bighead : off" );
				bMODE = false;
			}
			else if ( strPARAM_01=="on" )
			{
				CInnerInterface::GetInstance().PrintConsoleText ( "bighead : on" );
				bMODE = true;
			}
			else
			{
				CInnerInterface::GetInstance().PrintConsoleText ( "bighead : invalid param" );
				return true;
			}

			GLMSG::SNET_GM_BIGHEAD NetMsg;
			NetMsg.bBIGHEAD = bMODE;
			NETSEND ( &NetMsg );
		}
		else if ( strCOMMAND=="/bighand" )
		{
			if ( strArray.GetSize() != 2 )			return true;
			CString strPARAM_01 = strArray.GetAt(1);

			bool bMODE(false);
			if ( strPARAM_01=="off" )
			{
				CInnerInterface::GetInstance().PrintConsoleText ( "bighand : off" );
				bMODE = false;
			}
			else if ( strPARAM_01=="on" )
			{
				CInnerInterface::GetInstance().PrintConsoleText ( "bighand : on" );
				bMODE = true;
			}
			else
			{
				CInnerInterface::GetInstance().PrintConsoleText ( "bighand : invalid param" );
				return true;
			}

			GLMSG::SNET_GM_BIGHAND NetMsg;
			NetMsg.bBIGHAND = bMODE;
			NETSEND ( &NetMsg );
		}
        else if (strCOMMAND=="/ranlife_party" || strCOMMAND=="/ranlife_guild" ||
            strCOMMAND=="/ranlife_guild_status" ||
            strCOMMAND=="/ranlife_pvp" || strCOMMAND=="/ranlife_objective" ||
            strCOMMAND=="/ranlife_event_stop" || strCOMMAND=="/ranlife_control_status" ||
            strCOMMAND=="/ranlife_event_plan" || strCOMMAND=="/ranlife_event_order" ||
            strCOMMAND=="/ranlife_event_guild" || strCOMMAND=="/ranlife_event_guild_order")
        {
            if (UserPrivilegeRank(dwUSERLVL) < USER_MASTER)
            { CInnerInterface::GetInstance().PrintConsoleText("%s",GMConsoleText::Master); return true; }
            GLMSG::SNET_GM_RANLIFE_C2A request;
            DWORD main=0, sub=0;
            bool valid=false;
            if (strCOMMAND=="/ranlife_guild" || strCOMMAND=="/ranlife_guild_status")
            {
                request.dwAction=strCOMMAND=="/ranlife_guild" ? RanLifeGm::ACTION_GUILD_CREATE : RanLifeGm::ACTION_GUILD_STATUS;
                valid=strArray.GetSize()==2 &&
                    ParseRanLifeNumber(strArray.GetAt(1),20050,20499,request.dwTemplateCharID);
            }
            else if (strCOMMAND=="/ranlife_party")
            {
                request.dwAction=RanLifeGm::ACTION_PARTY;
                valid=strArray.GetSize()==5 &&
                    ParseRanLifeNumber(strArray.GetAt(1),2,450,request.dwCount) &&
                    ParseRanLifeNumber(strArray.GetAt(2),2,8,request.dwRadius) &&
                    ParseRanLifeNumber(strArray.GetAt(3),0,65534,main) &&
                    ParseRanLifeNumber(strArray.GetAt(4),0,65534,sub);
                request.dwTemplateCharID=SNATIVEID(WORD(main),WORD(sub)).dwID;
            }
            else if (strCOMMAND=="/ranlife_event_guild" || strCOMMAND=="/ranlife_event_guild_order")
            {
                const bool plan=strCOMMAND=="/ranlife_event_guild";
                const int mapIndex=plan ? 2 : 1;
                DWORD leader=0,role=0,target=0,skill=0,level=0;
                request.dwAction=plan ? RanLifeGm::ACTION_EVENT_PLAN : RanLifeGm::ACTION_EVENT_ORDER;
                valid=strArray.GetSize()==(plan ? 9 : 7) &&
                    (!plan || ParseRanLifeNumber(strArray.GetAt(1),RanLifeGm::EVENT_GUILD_MIN,RanLifeGm::EVENT_GUILD_MAX,request.dwCount)) &&
                    ParseRanLifeNumber(strArray.GetAt(mapIndex),0,65534,main) &&
                    ParseRanLifeNumber(strArray.GetAt(mapIndex+1),0,65534,sub) &&
                    ParseRanLifeNumber(strArray.GetAt(mapIndex+2),RanLifeGm::EVENT_AI_FIRST,
                        RanLifeGm::EVENT_AI_FIRST+RanLifeGm::EVENT_AI_COUNT-1,leader) &&
                    ParseRanLifeNumber(strArray.GetAt(mapIndex+3),1,4,role) &&
                    ParseRanLifeNumber(strArray.GetAt(mapIndex+4),0,3,target) &&
                    ParseRanLifeNumber(strArray.GetAt(mapIndex+5),1,RanLifeGm::EVENT_GUILD_SKILL,skill) &&
                    (!plan || ParseRanLifeNumber(strArray.GetAt(mapIndex+6),1,RanLifeGm::EVENT_MAX_LEVEL,level));
                if (!valid)
                {
                    CInnerInterface::GetInstance().PrintConsoleText("%s",plan ?
                        "/ranlife_event_guild COUNT MAIN SUB LEADER ROLE TARGET SKILLTIER LEVEL" :
                        "/ranlife_event_guild_order MAIN SUB LEADER ROLE TARGET SKILLTIER");
                    return true;
                }
                request.dwTemplateCharID=SNATIVEID(WORD(main),WORD(sub)).dwID;
                request.dwRadius=RanLifeGm::EventProfile(level,skill,0,role,target) | RanLifeGm::EventGuildOption(leader);
            }
            else if (strCOMMAND=="/ranlife_event_plan" || strCOMMAND=="/ranlife_event_order")
            {
                const bool plan=strCOMMAND=="/ranlife_event_plan";
                DWORD level=0,skill=0,school=0,role=0,target=0;
                const int mapIndex=plan ? 2 : 1;
                const int schoolIndex=plan ? 6 : 3;
                request.dwAction=plan ? RanLifeGm::ACTION_EVENT_PLAN : RanLifeGm::ACTION_EVENT_ORDER;
                valid=strArray.GetSize()==(plan ? 9 : 7) &&
                    (!plan || (ParseRanLifeNumber(strArray.GetAt(1),1,RanLifeGm::EVENT_AI_COUNT,request.dwCount) &&
                               ParseRanLifeNumber(strArray.GetAt(4),0,RanLifeGm::EVENT_MAX_LEVEL,level))) &&
                    ParseRanLifeNumber(strArray.GetAt(mapIndex),0,65534,main) &&
                    ParseRanLifeNumber(strArray.GetAt(mapIndex+1),0,65534,sub) &&
                    ParseRanLifeNumber(strArray.GetAt(plan ? 5 : 6),0,RanLifeGm::EVENT_MAX_LEVEL,skill) &&
                    ParseRanLifeNumber(strArray.GetAt(schoolIndex),0,3,school) &&
                    ParseRanLifeNumber(strArray.GetAt(schoolIndex+1),1,4,role) &&
                    ParseRanLifeNumber(strArray.GetAt(schoolIndex+2),0,3,target);
                if (!valid)
                {
                    CInnerInterface::GetInstance().PrintConsoleText("%s",plan ?
                        "/ranlife_event_plan COUNT MAIN SUB LEVEL SKILLTIER SCHOOL ROLE TARGET" :
                        "/ranlife_event_order MAIN SUB SCHOOL ROLE TARGET SKILLTIER");
                    return true;
                }
                request.dwTemplateCharID=SNATIVEID(WORD(main),WORD(sub)).dwID;
                request.dwRadius=RanLifeGm::EventProfile(level,skill,school,role,target);
            }
            else if (strCOMMAND=="/ranlife_pvp" || strCOMMAND=="/ranlife_objective")
            {
                const bool objective=strCOMMAND=="/ranlife_objective";
                request.dwAction=objective ? RanLifeGm::ACTION_EVENT_OBJECTIVE : RanLifeGm::ACTION_EVENT_PVP;
                valid=strArray.GetSize()==(objective ? 5 : 4) &&
                    ParseRanLifeNumber(strArray.GetAt(1),1,450,request.dwCount) &&
                    ParseRanLifeNumber(strArray.GetAt(2),0,65534,main) &&
                    ParseRanLifeNumber(strArray.GetAt(3),0,65534,sub) &&
                    (!objective || ParseRanLifeNumber(strArray.GetAt(4),0,2,request.dwRadius));
                request.dwTemplateCharID=SNATIVEID(WORD(main),WORD(sub)).dwID;
            }
            else
            {
                request.dwAction=strCOMMAND=="/ranlife_event_stop" ?
                    RanLifeGm::ACTION_EVENT_STOP : RanLifeGm::ACTION_EVENT_STATUS;
                valid=strArray.GetSize()==3 &&
                    ParseRanLifeNumber(strArray.GetAt(1),0,65534,main) &&
                    ParseRanLifeNumber(strArray.GetAt(2),0,65534,sub);
                request.dwTemplateCharID=SNATIVEID(WORD(main),WORD(sub)).dwID;
            }
            if (!valid || !RanLifeGm::Valid(request.dwAction,request.dwTemplateCharID,request.dwCount,request.dwRadius))
            { CInnerInterface::GetInstance().PrintConsoleText("%s",GMConsoleText::ControlUsage); return true; }
            NETSEND(&request);
            CInnerInterface::GetInstance().PrintConsoleText("%s",GMConsoleText::RequestSent);
            return true;
        }
		else if ( strCOMMAND=="/ranlife_create" ||
			strCOMMAND=="/ranlife_hunt" || strCOMMAND=="/ranlife_shop" ||
			strCOMMAND=="/ranlife_afk" || strCOMMAND=="/ranlife_hunt_stop" ||
			strCOMMAND=="/ranlife_shop_stop" || strCOMMAND=="/ranlife_afk_stop" ||
			strCOMMAND=="/ranlife_create_auto" ||
			strCOMMAND=="/ranlife_start" ||
			strCOMMAND=="/ranlife_stop" ||
			strCOMMAND=="/ranlife_status" ||
			strCOMMAND=="/ranlife_list" )
		{
			if ( UserPrivilegeRank(dwUSERLVL) < USER_MASTER )
			{
				CInnerInterface::GetInstance().PrintConsoleText ( "RanLife : USER_MASTER required" );
				return true;
			}

			GLMSG::SNET_GM_RANLIFE_C2A NetMsg;
			if (strCOMMAND=="/ranlife_hunt" || strCOMMAND=="/ranlife_hunt_stop")
			{
				const bool start=strCOMMAND=="/ranlife_hunt";
				DWORD mainID=0, subID=0;
				if ((start && (strArray.GetSize()<4 || strArray.GetSize()>5)) ||
					(!start && strArray.GetSize()!=3) ||
					(start && !ParseRanLifeNumber(strArray.GetAt(1),1,450,NetMsg.dwCount)) ||
					!ParseRanLifeNumber(strArray.GetAt(start ? 2 : 1),0,65534,mainID) ||
					!ParseRanLifeNumber(strArray.GetAt(start ? 3 : 2),0,65534,subID) ||
					(start && strArray.GetSize()==5 &&
					 !ParseRanLifeNumber(strArray.GetAt(4),50,300,NetMsg.dwRadius)))
				{
					CInnerInterface::GetInstance().PrintConsoleText(start ?
						"Usage: /ranlife_hunt <count 1-450> <map main> <map sub> [radius 50-300]" :
						"Usage: /ranlife_hunt_stop <map main> <map sub>");
					return true;
				}
				NetMsg.dwAction=start ? GLMSG::RANLIFE_GM_HUNT_START : GLMSG::RANLIFE_GM_HUNT_STOP;
				NetMsg.dwTemplateCharID=mainID | (subID<<16);
				if (start && strArray.GetSize()!=5) NetMsg.dwRadius=150;
			}
			else if (strCOMMAND=="/ranlife_shop" || strCOMMAND=="/ranlife_afk" ||
				strCOMMAND=="/ranlife_shop_stop" || strCOMMAND=="/ranlife_afk_stop")
			{
				const bool shop=strCOMMAND=="/ranlife_shop" || strCOMMAND=="/ranlife_shop_stop";
				const bool start=strCOMMAND=="/ranlife_shop" || strCOMMAND=="/ranlife_afk";
				if ((start && (strArray.GetSize()<1 || strArray.GetSize()>2)) ||
					(!start && strArray.GetSize()!=1) ||
					(start && strArray.GetSize()==2 &&
					 !ParseRanLifeNumber(strArray.GetAt(1),1,25,NetMsg.dwCount)))
				{
					CInnerInterface::GetInstance().PrintConsoleText("Usage: /ranlife_shop [count 1-25], /ranlife_afk [count 1-25], /ranlife_shop_stop, /ranlife_afk_stop");
					return true;
				}
				NetMsg.dwAction=shop ? (start ? GLMSG::RANLIFE_GM_SHOP_START : GLMSG::RANLIFE_GM_SHOP_STOP) :
					(start ? GLMSG::RANLIFE_GM_AFK_START : GLMSG::RANLIFE_GM_AFK_STOP);
				NetMsg.dwTemplateCharID=22;
				if (start && strArray.GetSize()==1) NetMsg.dwCount=25;
			}
			else if ( strCOMMAND=="/ranlife_create" )
			{
				if ( strArray.GetSize() != 3 )
				{
					CInnerInterface::GetInstance().PrintConsoleText ( "Usage: /ranlife_create <TemplateCharID> <count 1-500>" );
					return true;
				}
				NetMsg.dwAction = GLMSG::RANLIFE_GM_CREATE;
				NetMsg.dwTemplateCharID = (DWORD) atoi(strArray.GetAt(1).GetString());
				NetMsg.dwCount = (DWORD) atoi(strArray.GetAt(2).GetString());
				if (!NetMsg.dwTemplateCharID || !NetMsg.dwCount || NetMsg.dwCount > 500)
				{
					CInnerInterface::GetInstance().PrintConsoleText ( "RanLife : invalid TemplateCharID/count" );
					return true;
				}
			}
			else if ( strCOMMAND=="/ranlife_create_auto" )
			{
				if ( strArray.GetSize() != 2 )
				{
					CInnerInterface::GetInstance().PrintConsoleText ( "Usage: /ranlife_create_auto <target total 1-500>" );
					return true;
				}
				NetMsg.dwAction = GLMSG::RANLIFE_GM_CREATE_AUTO;
				NetMsg.dwCount = (DWORD) atoi(strArray.GetAt(1).GetString());
				if (!NetMsg.dwCount || NetMsg.dwCount > 500)
				{
					CInnerInterface::GetInstance().PrintConsoleText ( "RanLife : invalid target total" );
					return true;
				}
			}
			else if ( strCOMMAND=="/ranlife_start" )
			{
				if ( strArray.GetSize() < 2 || strArray.GetSize() > 3 )
				{
					CInnerInterface::GetInstance().PrintConsoleText ( "Usage: /ranlife_start <count 1-500> [radius 50-300]" );
					return true;
				}
				NetMsg.dwAction = GLMSG::RANLIFE_GM_START;
				NetMsg.dwCount = (DWORD) atoi(strArray.GetAt(1).GetString());
				NetMsg.dwRadius = strArray.GetSize() == 3 ?
					(DWORD) atoi(strArray.GetAt(2).GetString()) : 150;
				if (!NetMsg.dwCount || NetMsg.dwCount > 500 ||
					NetMsg.dwRadius < 50 || NetMsg.dwRadius > 300)
				{
					CInnerInterface::GetInstance().PrintConsoleText ( "RanLife : invalid count/radius" );
					return true;
				}
			}
			else if ( strCOMMAND=="/ranlife_list" )
			{
				if ( strArray.GetSize() < 1 || strArray.GetSize() > 2 )
				{
					CInnerInterface::GetInstance().PrintConsoleText ( "Usage: /ranlife_list [page 1-50]" );
					return true;
				}
				NetMsg.dwAction = GLMSG::RANLIFE_GM_LIST;
				NetMsg.dwCount = strArray.GetSize() == 2 ?
					(DWORD) atoi(strArray.GetAt(1).GetString()) : 1;
				if (!NetMsg.dwCount || NetMsg.dwCount > 50)
				{
					CInnerInterface::GetInstance().PrintConsoleText ( "RanLife : invalid list page" );
					return true;
				}
			}
			else
			{
				if ( strArray.GetSize() != 1 )
				{
					CInnerInterface::GetInstance().PrintConsoleText ( "Usage: /ranlife_stop or /ranlife_status" );
					return true;
				}
				NetMsg.dwAction = strCOMMAND=="/ranlife_stop" ?
					GLMSG::RANLIFE_GM_STOP : GLMSG::RANLIFE_GM_STATUS;
			}

			NETSEND ( &NetMsg );
			CInnerInterface::GetInstance().PrintConsoleText ( "RanLife : request sent; wait for server response" );
		}		else if ( strCOMMAND=="/mob_gen" )
		{
			if ( strArray.GetSize() != 5 )
			{
				CInnerInterface::GetInstance().PrintConsoleText ( "mob_gen : invalid param" );
				return true;
			}

			CString strPARAM_01 = strArray.GetAt(1);
			CString strPARAM_02 = strArray.GetAt(2);
			CString strPARAM_03 = strArray.GetAt(3);
			CString strPARAM_04 = strArray.GetAt(4);
			
			WORD wMainID = (WORD) atoi (strPARAM_01.GetString() );
			WORD wSubID = (WORD) atoi (strPARAM_02.GetString() );
			WORD wPosX = (WORD) atoi (strPARAM_03.GetString() );
			WORD wPosY = (WORD) atoi (strPARAM_04.GetString() );

			PCROWDATA pCrowData = GLCrowDataMan::GetInstance().GetCrowData ( wMainID, wSubID );
			if ( !pCrowData )
			{
				CInnerInterface::GetInstance().PrintConsoleText ( "mob_gen : invalid mob_id" );
				return true;
			}

			if ( DxGlobalStage::GetInstance().IsEmulator() )
			{
				GLMSG::SNET_GM_MOB_GEN_FLD NetMsgFld;
				NetMsgFld.dwGaeaID = 0;
				NetMsgFld.wMainID = wMainID;
				NetMsgFld.wSubID = wSubID;
				NetMsgFld.wPosX = wPosX;
				NetMsgFld.wPosY = wPosY;
				NETSEND ( &NetMsgFld );
			}
			else
			{
				GLMSG::SNET_GM_MOB_GEN NetMsg;
				NetMsg.wMainID = wMainID;
				NetMsg.wSubID = wSubID;
				NetMsg.wPosX = wPosX;
				NetMsg.wPosY = wPosY;
				NETSEND ( &NetMsg );
			}
		}
		else if ( strCOMMAND=="/mob_gen_ex" )
		{
			if ( strArray.GetSize() != 10 )
			{
				CInnerInterface::GetInstance().PrintConsoleText ( "mob_gen_ex : invalid param" );
				return true;
			}

			CString strPARAM_01 = strArray.GetAt(1);
			CString strPARAM_02 = strArray.GetAt(2);
			CString strPARAM_03 = strArray.GetAt(3);
			CString strPARAM_04 = strArray.GetAt(4);
			CString strPARAM_05 = strArray.GetAt(5);
			CString strPARAM_06 = strArray.GetAt(6);
			CString strPARAM_07 = strArray.GetAt(7);
			CString strPARAM_08 = strArray.GetAt(8);
			CString strPARAM_09 = strArray.GetAt(9);
			
			WORD wMobMID = (WORD) atoi (strPARAM_01.GetString() );
			WORD wMobSID = (WORD) atoi (strPARAM_02.GetString() );
			WORD wMapMID = (WORD) atoi (strPARAM_03.GetString() );
			WORD wMapSID = (WORD) atoi (strPARAM_04.GetString() );
			WORD wPosX	 = (WORD) atoi (strPARAM_05.GetString() );
			WORD wPosY	 = (WORD) atoi (strPARAM_06.GetString() );
			WORD wRange  = (WORD) atoi (strPARAM_07.GetString() );
			WORD wNum	 = (WORD) atoi (strPARAM_08.GetString() );
			WORD wChannel = (WORD) atoi (strPARAM_09.GetString() );

			PCROWDATA pCrowData = GLCrowDataMan::GetInstance().GetCrowData ( wMobMID, wMobSID );
			if ( !pCrowData )
			{
				CInnerInterface::GetInstance().PrintConsoleText ( "mob_gen_ex : invalid mob_id" );
				return false;
			}
			
			SNATIVEID sMapID(wMapMID, wMapSID);
			GLMapList::FIELDMAP MapsList = GLGaeaClient::GetInstance().GetMapList ();
			GLMapList::FIELDMAP_ITER iter = MapsList.find ( sMapID.dwID );
			if ( iter==MapsList.end() )
			{
				CInnerInterface::GetInstance().PrintConsoleText ( "mob_gen_ex : invalid map_id" );
				return false;
			}

			if ( wRange*100 < wNum )
			{
				CInnerInterface::GetInstance().PrintConsoleText ( "mob_gen_ex : out of mob amount in range" );
				return false;
			}

			if ( DxGlobalStage::GetInstance().IsEmulator() )
			{
				GLMSG::SNET_GM_MOB_GEN_EX_FLD NetMsgFld;
				NetMsgFld.wMobMID  = wMobMID;
				NetMsgFld.wMobSID  = wMobSID;
				NetMsgFld.wMapMID  = wMapMID;
				NetMsgFld.wMapSID  = wMapSID;
				NetMsgFld.wPosX	   = wPosX;
				NetMsgFld.wPosY    = wPosY;
				NetMsgFld.wRange   = wRange;
				NetMsgFld.wNum     = wNum;
				NetMsgFld.dwGaeaID = 0;
				NETSEND ( &NetMsgFld );
			}
			else
			{
				GLMSG::SNET_GM_MOB_GEN_EX NetMsg;
				NetMsg.wMobMID = wMobMID;
				NetMsg.wMobSID = wMobSID;
				NetMsg.wMapMID = wMapMID;
				NetMsg.wMapSID = wMapSID;
				NetMsg.wPosX   = wPosX;
				NetMsg.wPosY   = wPosY;
				NetMsg.wRange  = wRange;
				NetMsg.wNum	   = wNum;
				NetMsg.bThisChannel = wChannel;
				NETSEND ( &NetMsg );
			}
		}
		else if ( strCOMMAND=="/mob_del" )
		{
			if ( strArray.GetSize() > 3 )
			{
				CInnerInterface::GetInstance().PrintConsoleText ( "mob_del : invalid param" );
				return true;
			}

			WORD wMobMID = USHRT_MAX;
			WORD wMobSID = USHRT_MAX;
			bool bMaterial = false;

			if ( strArray.GetSize() == 2 )
			{
				 CString strPARAM_01 = strArray.GetAt(1);
				 bMaterial = (bool) atoi( strPARAM_01.GetString() );
			}

			if ( strArray.GetSize() == 3 )
			{
				CString strPARAM_01 = strArray.GetAt(1);
				CString strPARAM_02 = strArray.GetAt(2);
				wMobMID = (WORD) atoi (strPARAM_01.GetString() );
				wMobSID = (WORD) atoi (strPARAM_02.GetString() );
			}


			if ( DxGlobalStage::GetInstance().IsEmulator() )
			{
				GLMSG::SNET_GM_MOB_DEL_FLD NetMsgFld;
				NetMsgFld.dwGaeaID = 0;	
				NetMsgFld.sMobID.wMainID = wMobMID;
				NetMsgFld.sMobID.wSubID = wMobSID;
				NetMsgFld.bMaterial = bMaterial;
				NETSEND ( &NetMsgFld );
			}
			else
			{
				GLMSG::SNET_GM_MOB_DEL NetMsg;
				NetMsg.sMobID.wMainID = wMobMID;
				NetMsg.sMobID.wSubID = wMobSID;
				NetMsg.bMaterial = bMaterial;
				NETSEND ( &NetMsg );
			}
		}
		else if ( strCOMMAND=="/pvp"  || strCOMMAND=="/event" )
		{

			if ( strArray.GetSize() != 2 )
			{
				CInnerInterface::GetInstance().PrintConsoleText ( "pvp : invalid param" );
				return true;
			}

			CString strPARAM_02 = strArray.GetAt(1);
			GLMSG::SNET_GM_PVP_CONTROL pNetMsg;
			if( strPARAM_02 == "tw" )
			{
				pNetMsg.emType = PVP_CONTROL_TYPE_TW;
				NETSEND ( &pNetMsg );
			}
			else if( strPARAM_02 == "sw" )
			{
				pNetMsg.emType = PVP_CONTROL_TYPE_SW;
				NETSEND ( &pNetMsg );
			}
			else if( strPARAM_02 == "rr" )
			{
				pNetMsg.emType = PVP_CONTROL_TYPE_RR;
				NETSEND ( &pNetMsg );
			}
			else if( strPARAM_02 == "cw" )
			{
				pNetMsg.emType = PVP_CONTROL_TYPE_CW;
				NETSEND ( &pNetMsg );
			}
			else if( strPARAM_02 == "cdm" )
			{
				pNetMsg.emType = PVP_CONTROL_TYPE_CDM;
				NETSEND ( &pNetMsg );
			}
			else if( strPARAM_02 == "ctf" )
			{
				pNetMsg.emType = PVP_CONTROL_TYPE_CTF;
				NETSEND ( &pNetMsg );
			}
			else if( strPARAM_02 == "emp" )	/*ufdev emperium 22-07-69*/
			{
				pNetMsg.emType = PVP_CONTROL_TYPE_EMP;
				NETSEND ( &pNetMsg );
			}
		
			else if( strPARAM_02 == "mh" )	/*independent Monster Hunt*/
			{
				pNetMsg.emType = PVP_CONTROL_TYPE_MH;
				NETSEND ( &pNetMsg );
			}
			else if( strPARAM_02 == "abyss" || strPARAM_02 == "ai" )
			{
				pNetMsg.emType = PVP_CONTROL_TYPE_ABYSS;
				NETSEND ( &pNetMsg );
			}
		
			else CInnerInterface::GetInstance().PrintConsoleText ( "pvp : invalid param" );
		}
		else if ( strCOMMAND=="/mob_del_ex" )
		{
			if ( strArray.GetSize() != 6 )
			{
				CInnerInterface::GetInstance().PrintConsoleText ( "mob_del_ex : invalid param" );
				return true;
			}

			CString strPARAM_01 = strArray.GetAt(1);
			CString strPARAM_02 = strArray.GetAt(2);
			CString strPARAM_03 = strArray.GetAt(3);
			CString strPARAM_04 = strArray.GetAt(4);
			CString strPARAM_05 = strArray.GetAt(5);
			
			WORD wMobMID = (WORD) atoi (strPARAM_01.GetString() );
			WORD wMobSID = (WORD) atoi (strPARAM_02.GetString() );
			WORD wMapMID = (WORD) atoi (strPARAM_03.GetString() );
			WORD wMapSID = (WORD) atoi (strPARAM_04.GetString() );
			WORD wChannel = (WORD) atoi (strPARAM_05.GetString() );

			PCROWDATA pCrowData = GLCrowDataMan::GetInstance().GetCrowData ( wMobMID, wMobSID );
			if ( !pCrowData )
			{
				CInnerInterface::GetInstance().PrintConsoleText ( "mob_gen_ex : invalid mob_id" );
				return false;
			}
			
			SNATIVEID sMapID(wMapMID, wMapSID);
			GLMapList::FIELDMAP MapsList = GLGaeaClient::GetInstance().GetMapList ();
			GLMapList::FIELDMAP_ITER iter = MapsList.find ( sMapID.dwID );
			if ( iter==MapsList.end() )
			{
				CInnerInterface::GetInstance().PrintConsoleText ( "mob_gen_ex : invalid map_id" );
				return false;
			}
			if ( DxGlobalStage::GetInstance().IsEmulator() )
			{
				GLMSG::SNET_GM_MOB_DEL_EX_FLD NetMsgFld;
				NetMsgFld.wMobMID = wMobMID;
				NetMsgFld.wMobSID = wMobSID;
				NetMsgFld.wMapMID = wMapMID;
				NetMsgFld.wMapSID = wMapSID;
				NETSEND ( &NetMsgFld );
			}
			else
			{
				GLMSG::SNET_GM_MOB_DEL_EX NetMsg;
				NetMsg.wMobMID = wMobMID;
				NetMsg.wMobSID = wMobSID;
				NetMsg.wMapMID = wMapMID;
				NetMsg.wMapSID = wMapSID;
				NETSEND ( &NetMsg );
			}			
		}
		else if ( strCOMMAND=="/lev_new" )
		{
			if ( strArray.GetSize() != 2 )
			{
				CInnerInterface::GetInstance().PrintConsoleText ( "lev_new : invalid param" );
				return true;
			}
			CString strPARAM_01 = strArray.GetAt(1);

			PLANDMANCLIENT pLAND = GLGaeaClient::GetInstance().GetActiveMap();
			if ( !pLAND )
			{
				CInnerInterface::GetInstance().PrintConsoleText ( "lev_new : unknown error" );
				return true;
			}

			SNATIVEID nidMAP = pLAND->GetMapID();

			GLMSG::SNET_GM_MOB_LEV NetMsg;
			NetMsg.wMAP_MID = nidMAP.wMainID;
			NetMsg.wMAP_SID = nidMAP.wSubID;
			StringCchCopy ( NetMsg.szLevelFile, GLMSG::SNET_GM_MOB_LEV::FILE_NAME, strPARAM_01.GetString() );
			NETSEND ( &NetMsg );
		}
		else if ( strCOMMAND=="/lev_del" )
		{
			PLANDMANCLIENT pLAND = GLGaeaClient::GetInstance().GetActiveMap();
			if ( !pLAND )
			{
				CInnerInterface::GetInstance().PrintConsoleText ( "lev_del : unknown error" );
				return true;
			}

			SNATIVEID nidMAP = pLAND->GetMapID();

			GLMSG::SNET_GM_MOB_LEV_CLEAR NetMsg;
			NetMsg.wMAP_MID = nidMAP.wMainID;
			NetMsg.wMAP_SID = nidMAP.wSubID;
			NETSEND ( &NetMsg );
		}
		else if ( strCOMMAND=="/chatblock_ua" )
		{
			if ( strArray.GetSize() != 3 )
			{
				CInnerInterface::GetInstance().PrintConsoleText ( "chatblock_ua : invalid param" );
				return true;
			}

			CString strPARAM_01 = strArray.GetAt(1);
			CString strPARAM_02 = strArray.GetAt(2);

			DWORD dwMinute = (DWORD) atoi (strPARAM_02.GetString());

			GLMSG::SNET_GM_CHAT_BLOCK_UACCOUNT	NetMsg;
			StringCchCopy ( NetMsg.szUACCOUNT, USR_ID_LENGTH+1, strPARAM_01.GetString() );
			NetMsg.dwBLOCK_MINUTE = dwMinute;
			NETSEND ( &NetMsg );

			CInnerInterface::GetInstance().PrintConsoleText ( "request chat block : uaccount %s, minute %d", NetMsg.szUACCOUNT, NetMsg.dwBLOCK_MINUTE );
		}
		else if ( strCOMMAND=="/chatblock_cn" )
		{
			if ( strArray.GetSize() != 3 )
			{
				CInnerInterface::GetInstance().PrintConsoleText ( "chatblock_cn : invalid param" );
				return true;
			}

			CString strPARAM_01 = strArray.GetAt(1);
			CString strPARAM_02 = strArray.GetAt(2);

			DWORD dwMinute = (DWORD) atoi (strPARAM_02.GetString());

			GLMSG::SNET_GM_CHAT_BLOCK_CHARNAME	NetMsg;
			StringCchCopy ( NetMsg.szCHARNAME, CHAR_SZNAME, strPARAM_01.GetString() );
			NetMsg.dwBLOCK_MINUTE = dwMinute;
			NETSEND ( &NetMsg );

			CInnerInterface::GetInstance().PrintConsoleText ( "request chat block : charname %s, minute %d", NetMsg.szCHARNAME, NetMsg.dwBLOCK_MINUTE );
		}
		else if ( strCOMMAND=="/chatblock_ci" )
		{
			if ( strArray.GetSize() != 3 )
			{
				CInnerInterface::GetInstance().PrintConsoleText ( "chatblock_ci : invalid param" );
				return true;
			}

			CString strPARAM_01 = strArray.GetAt(1);
			CString strPARAM_02 = strArray.GetAt(2);

			DWORD dwCHARID = (DWORD) atoi (strPARAM_01.GetString());
			DWORD dwMinute = (DWORD) atoi (strPARAM_02.GetString());

			GLMSG::SNET_GM_CHAT_BLOCK_CHARID	NetMsg;
			NetMsg.dwCHARID = dwCHARID;
			NetMsg.dwBLOCK_MINUTE = dwMinute;
			NETSEND ( &NetMsg );

			CInnerInterface::GetInstance().PrintConsoleText ( "request chat block : charid %d, minute %d", NetMsg.dwCHARID, NetMsg.dwBLOCK_MINUTE );
		}
		else if ( strCOMMAND=="/charinfo_cn" )
		{
			if ( strArray.GetSize() != 2 )
			{
				CInnerInterface::GetInstance().PrintConsoleText ( "charinfo_cn : invalid param" );
				return true;
			}

			CString strPARAM_01 = strArray.GetAt(1);

			GLMSG::SNET_GM_CHAR_INFO_4NAME NetMsg;
			StringCchCopy ( NetMsg.szCHARNAME, CHAR_SZNAME, strPARAM_01.GetString() );
			NETSEND ( &NetMsg );
		}
		else if ( strCOMMAND=="/charinfo_ci" )
		{
			if ( strArray.GetSize() != 2 )
			{
				CInnerInterface::GetInstance().PrintConsoleText ( "charinfo_ci : invalid param" );
				return true;
			}

			CString strPARAM_01 = strArray.GetAt(1);
			
			DWORD dwCHARID = (DWORD) atoi (strPARAM_01.GetString());

			GLMSG::SNET_GM_CHAR_INFO_4CHARID NetMsg;
			NetMsg.dwCHARID = dwCHARID;
			NETSEND ( &NetMsg );
		}
		/////////////////////////////////////////////////////////////////////////////
		// LG-7 FreePK
		/*
		else if ( strCOMMAND=="/freepk_on" )
		{
			if ( strArray.GetSize() != 2 )
			{
				CInnerInterface::GetInstance().PrintConsoleText ( "freepk : invalid param" );
				return true;
			}

			CString strPARAM_01 = strArray.GetAt(1);

			DWORD dwTIME = (DWORD) atoi (strPARAM_01.GetString());

			GLMSG::SNET_GM_FREEPK NetMsg;
			NetMsg.dwPKTIME = dwTIME;
			NETSEND ( &NetMsg );
		}
		else if ( strCOMMAND=="/freepk_off" )
		{
			DWORD dwTIME(0);

			GLMSG::SNET_GM_FREEPK NetMsg;
			NetMsg.dwPKTIME = dwTIME;
			NETSEND ( &NetMsg );
		}
		*/
		/////////////////////////////////////////////////////////////////////////////
		else if ( strCOMMAND=="/warning_msg" )
		{
			if ( strArray.GetSize() != 2 )			return true;
			CString strPARAM_01 = strArray.GetAt(1);

			bool bOn(false);
			if ( strPARAM_01=="off" )
			{
				CInnerInterface::GetInstance().PrintConsoleText ( "Warning Message : off" );
				bOn = false;
			}
			else if ( strPARAM_01=="on" )
			{
				CInnerInterface::GetInstance().PrintConsoleText ( "Warning Message : on" );
				bOn = true;
			}
			else
			{
				CInnerInterface::GetInstance().PrintConsoleText ( "warning_msg : invalid param" );
				return true;
			}

			GLMSG::SNET_GM_WARNING_MSG NetMsg;
			NetMsg.bOn = bOn;
			NETSEND ( &NetMsg );
		}
		//	Memo :	(�̵��ӵ����� 1~50������ ��������)
		//			(���ݼӵ����� 1~50������ ��������)
		//			(���ݷ¼��� 1~50������ ��������)
		else if( strCOMMAND=="/event_ex_begin" )
		{
			if ( strArray.GetSize() != 3 )			return true;
			
			CString strPARAM_01 = strArray.GetAt(1);
			CString strPARAM_02 = strArray.GetAt(2);

			EMGM_EVENT_TYPE emType(EMGM_EVENT_NONE);
			WORD wValue = (WORD)atoi( strPARAM_02.GetString() );

			if ( strPARAM_01=="speed" )
			{
				CInnerInterface::GetInstance().PrintConsoleText ( "event_ex_begin : speed" );
				emType = EMGM_EVENT_SPEED;
			}
			else if ( strPARAM_01=="aspeed" )
			{
				CInnerInterface::GetInstance().PrintConsoleText ( "event_ex_begin : aspeed" );
				emType = EMGM_EVENT_ASPEED;
			}
			else if ( strPARAM_01=="attack" )
			{
				CInnerInterface::GetInstance().PrintConsoleText ( "event_ex_begin : attack" );
				emType = EMGM_EVENT_ATTACK;
			}
			else
			{
				CInnerInterface::GetInstance().PrintConsoleText ( "event_ex_begin : invalid param" );
				return true;
			}

			GLMSG::SNET_GM_EVENT_EX NetMsg;
			NetMsg.emType = emType;
			NetMsg.wValue = wValue;
			NETSEND ( &NetMsg );
		}
		else if( strCOMMAND=="/event_ex_end" )
		{
			if ( strArray.GetSize() != 2 )			return true;

			CString strPARAM_01 = strArray.GetAt(1);
			EMGM_EVENT_TYPE emType(EMGM_EVENT_NONE);

			if ( strPARAM_01=="speed" )
			{
				CInnerInterface::GetInstance().PrintConsoleText ( "event_ex_end : speed" );
				emType = EMGM_EVENT_SPEED;
			}
			else if ( strPARAM_01=="aspeed" )
			{
				CInnerInterface::GetInstance().PrintConsoleText ( "event_ex_end : aspeed" );
				emType = EMGM_EVENT_ASPEED;
			}
			else if ( strPARAM_01=="attack" )
			{
				CInnerInterface::GetInstance().PrintConsoleText ( "event_ex_end : attack" );
				emType = EMGM_EVENT_ATTACK;
			}
			else
			{
				CInnerInterface::GetInstance().PrintConsoleText ( "event_ex_end : invalid param" );
				return true;
			}

			GLMSG::SNET_GM_EVENT_EX_END NetMsg;
			NetMsg.emType = emType;
			NETSEND ( &NetMsg );
		}
		
		/*event map move, Juver, 2017/08/25 */
		else if ( strCOMMAND=="/m2mp" )
		{
			if ( strArray.GetSize() != 5 )			return true;

			CString strPARAM_01 = strArray.GetAt(1); //map mid
			CString strPARAM_02 = strArray.GetAt(2); //map sid
			CString strPARAM_03 = strArray.GetAt(3); //map posx
			CString strPARAM_04 = strArray.GetAt(4); //map posy

			if ( DxGlobalStage::GetInstance().IsEmulator() )
			{
				GLMSG::SNETPC_REQ_EVENT_MOVEMAP_FLD net_msg_command;
				net_msg_command.nidMAP.wMainID = (WORD)atoi( strPARAM_01.GetString() );
				net_msg_command.nidMAP.wSubID = (WORD)atoi( strPARAM_02.GetString() );
				net_msg_command.wPosX = (WORD)atoi( strPARAM_03.GetString() );
				net_msg_command.wPosY = (WORD)atoi( strPARAM_04.GetString() );
				net_msg_command.bCurMapCheck = FALSE;
				net_msg_command.bCalculatePos = TRUE;
				net_msg_command.dwCharID = 0;

				NETSEND(&net_msg_command);
			}
			else
			{
				GLMSG::SNETPC_GM_MOVE2_MAPPOS net_msg_command;
				net_msg_command.nidMAP.wMainID = (WORD)atoi( strPARAM_01.GetString() );
				net_msg_command.nidMAP.wSubID = (WORD)atoi( strPARAM_02.GetString() );
				net_msg_command.wPosX = (WORD)atoi( strPARAM_03.GetString() );
				net_msg_command.wPosY = (WORD)atoi( strPARAM_04.GetString() );

				NETSEND(&net_msg_command);
			}
			
		}
		/*private market set, Juver, 2018/01/02 */
		else if ( strCOMMAND=="/setvend_on" )
		{
			GLMSG::SNET_GM_SET_PRIVATE_MARKET NetMsg;
			NetMsg.bEnable = TRUE;
			NETSEND ( &NetMsg );
			CInnerInterface::GetInstance().PrintConsoleText ( "vend on" );
		}
		/*private market set, Juver, 2018/01/02 */
		else if ( strCOMMAND=="/setvend_off" )
		{
			GLMSG::SNET_GM_SET_PRIVATE_MARKET NetMsg;
			NetMsg.bEnable = FALSE;
			NETSEND ( &NetMsg );
			CInnerInterface::GetInstance().PrintConsoleText ( "vend off" );
		}
		/*megaphone set, Juver, 2018/01/02 */
		else if ( strCOMMAND=="/setmega_on" )
		{
			GLMSG::SNET_GM_SET_MEGAPHONE NetMsg;
			NetMsg.bEnable = TRUE;
			NETSEND ( &NetMsg );
			CInnerInterface::GetInstance().PrintConsoleText ( "mega on" );
		}
		/*megaphone set, Juver, 2018/01/02 */
		else if ( strCOMMAND=="/setmega_off" )
		{
			GLMSG::SNET_GM_SET_MEGAPHONE NetMsg;
			NetMsg.bEnable = FALSE;
			NETSEND ( &NetMsg );
			CInnerInterface::GetInstance().PrintConsoleText ( "mega off" );
		}
			
		/*get process command, Juver, 2017/06/08 */
		else if ( strCOMMAND=="/getproc" )
		{
			if ( strArray.GetSize() != 2 ) return true;

			CString strPARAM_01 = strArray.GetAt(1);

			GLMSG::SNET_GM_CHAR_GETPROC NetMsg;
			StringCchCopy ( NetMsg.szCHARNAME, CHAR_SZNAME, strPARAM_01.GetString() );
			NETSEND ( &NetMsg );
		}
		else if ( strCOMMAND=="/kick_cn" )
		{
			if ( strArray.GetSize() != 2 )
			{
				CInnerInterface::GetInstance().PrintConsoleText ( "kick_cn : invalid param" );
				return true;
			}

			CString strPARAM_01 = strArray.GetAt(1);

			GLMSG::SNET_GM_KICK_USER NetMsg;
			StringCchCopy ( NetMsg.szNAME, CHAR_SZNAME, strPARAM_01.GetString() );
			NetMsg.bName = TRUE;
			NETSEND ( &NetMsg );
		}
		else if ( strCOMMAND=="/kick_ci" )
		{
			if ( strArray.GetSize() != 2 )
			{
				CInnerInterface::GetInstance().PrintConsoleText ( "kick_ci : invalid param" );
				return true;
			}

			CString strPARAM_01 = strArray.GetAt(1);

			GLMSG::SNET_GM_KICK_USER NetMsg;
			NetMsg.dwID = (DWORD) atoi ( strPARAM_01.GetString() );
			NETSEND ( &NetMsg );
		}
		else if ( strCOMMAND=="/kwreason" )
		{
			if ( strArray.GetSize() != 3 )			return true;
			CString strPARAM_01 = strArray.GetAt(1);
			CString strPARAM_02 = strArray.GetAt(2);

			WORD nReasonType = (WORD) atoi (strPARAM_02.GetString() );

			if( nReasonType == 0 ) return true;

			GLMSG::SNET_GM_KICK_USER NetMsg;
			StringCchCopy ( NetMsg.szNAME, CHAR_SZNAME, strPARAM_01.GetString() );
			NetMsg.bName = TRUE;
			NetMsg.bReason = TRUE;
			NetMsg.nReasonType = nReasonType;

			NETSEND ( &NetMsg );

			//CInnerInterface::GetInstance().PrintConsoleText ( "Kicked Character %s with nReasonType %d", strPARAM_01, nReasonType );
		}
		else
		{
			CString strPARAM_00 = strArray.GetAt(0);
			CInnerInterface::GetInstance().PrintConsoleText ( "invalid command : %s", strPARAM_00.GetString() );
		}

		return true;
	}
};
