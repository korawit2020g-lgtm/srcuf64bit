#include "stdafx.h"
#include "./RANPARAM.h"

#include "../Lib_Engine/Common/IniLoader.h"
#include "../Lib_Engine/DxCommon/DxFontMan.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

namespace RANPARAM
{
	//game features

	/*product item, Juver, 2017/10/18 */
	BOOL bFeatureDungeon = FALSE;
	BOOL bFeatureMonsterHunt = TRUE;
	BOOL bFeatureAbyssInvasion = TRUE;

	BOOL bFeatureProduct = FALSE;	
	BOOL bEmojiWindow = FALSE;
	BOOL bGachaWindow = FALSE;
	BOOL bFeatureBossViewer = FALSE;	
	/*quick slot delay, Juver, 2017/10/29 */
	BOOL bFeatureQuickSlotDelay = FALSE;	
	DWORD dwFeatureQuickSlotDelay = 200;

	/*student record ui, Juver, 2017/10/30 */
	BOOL bFeatureStudentRecord = FALSE;

	/*activity system, Juver, 2017/11/04 */
	BOOL bFeatureActivity = FALSE;

	/*quest ui, Juver, 2017/11/06 */
	BOOL bFeatureModernQuestWindow = FALSE;

	/*charinfoview , Juver, 2017/11/11 */
	BOOL bFeatureViewCharInfo = FALSE;

	/*register page, Juver, 2017/11/18 */
	BOOL bFeatureRegister = FALSE;
	BOOL bFeatureRegisterUseMD5 = FALSE;

	/*character delete, Juver, 2017/11/18 */
	BOOL bFeatureCharacterDelete = FALSE;
	BOOL bFeatureCharacterDeleteMD5 = FALSE;

	/*recovery exp setting, Juver, 2017/11/18 */
	BOOL bFeatureUseRecoveryEXP = FALSE;

	/*hide gm info, Juver, 2017/11/26 */
	BOOL bFeatureHideGMInfo = FALSE;

	/*skill validity check, Juver, 2017/11/27 */
	WORD wFeatureSkillRangeCheckAdd = 50;

	/*pet skill info display, Juver, 2017/12/01 */
	BOOL bFeaturePetSkilDisplay = FALSE;

	/*regional chat, Juver, 2017/12/06 */
	BOOL bFeatureRegionalChatColor = FALSE;
	BYTE nFeatureRegionalChatColorR = 0x00;
	BYTE nFeatureRegionalChatColorG = 0xCE;
	BYTE nFeatureRegionalChatColorB = 0xD1;
	DWORD dwFeatureRegionalChatCost = 10000;

	/*block back damage, Juver, 2017/12/12 */
	BOOL bFeatureBlockDamageBack = FALSE;
	float fFeatureBlockDamageBackTimer = 1.0f;

	/*clubwar verify non push or pull, Juver, 2017/12/13 */
	BOOL bFeatureClubWarVerifyDisablePushPull = FALSE;

	/*staff name in chat, Juver, 2017/12/26 */
	BOOL bFeatureChatShowStaffName = FALSE;

	/*change school card, Juver, 2018/01/12 */
	BOOL bFeatureChangeSchoolReqCleanQuest = FALSE;
	BOOL bFeatureChangeSchoolReqCleanGuild = FALSE;
	BOOL bFeatureChangeSchoolReqMaxLevel = FALSE;
	BOOL bFeatureChangeSchoolWipeQuest = FALSE;

	/*item transfer card, Juver, 2018/01/18 */
	DWORD dwFeatureItemTransferCost = 0;

	/*dmk14 storage control*/
	BOOL bStorageItemGet = TRUE;
	BOOL bStorageItemTransfer = TRUE;
	BOOL bStorageMoneyGet = TRUE;
	BOOL bStorageMoneyTransfer = TRUE;

	/*dmk14 class control*/
	BOOL bCreateGunner = FALSE;
	BOOL bCreateAssassin = FALSE;
	BOOL bCreateMagician = FALSE;

	/*dmk14 add control LG-7 System*/
	BOOL bAutoSystem = FALSE;

	/*dmk14 terrain check*/
	BOOL bTerrainCheck = FALSE;

	/*dmk14 battle ui control*/
	BOOL bUseTyrannyWar = FALSE;
	BOOL bUseSchoolWar = FALSE;
	BOOL bUseCaptureTheFlag = FALSE;
	BOOL bUseFreePK = FALSE;

    BOOL bFeatureDisplayCP = FALSE;

	BOOL bUseAutoPilot = FALSE;				/*dmk14 auto pilot control*/
	BOOL bUseAutoPotion = FALSE;
	BOOL bLearnSkillNoScroll = FALSE;		/*dmk14 learn without scroll*/
	DWORD dwPkComboAnnounce = 10;			/*dmk14 kill announcement control*/

	BOOL bRemoveBuffFromUI = FALSE;

	/*dmk14 fAdminMaxZoom*/
	float fAdminMaxZoom = 800.0f;

	/*dmk14 name colors*/
	DWORD dwAdminColor = 0xffffffff;
	DWORD dwGameMasterColor = 0xffffffff;
	DWORD dwStreamerColor = 0xffffffff;
	DWORD dwGuildLeaderColor = 0xffffffff;
	DWORD dwTopPKColor = 0xffffffff;
	DWORD dwMidmanColor = 0xffffffff;
	DWORD dwSafeTimeColor = 0xffffffff;
	
	BOOL LOAD_FEATURE( const TCHAR *szRootPath )
	{
		std::string	strfeature_file(szRootPath);
		strfeature_file += "\\Config.ini";

		CIniLoader cFILE;

		if( !cFILE.open( strfeature_file, true) )
		{
			return FALSE;
		}

		// param.ini use not error msg box
		cFILE.SetUseErrorMsgBox( FALSE );

		bFeatureDungeon = FALSE;
		bFeatureMonsterHunt = TRUE;
		bFeatureAbyssInvasion = TRUE;
		cFILE.getflag("GAME_FEATURE", "bFeatureDungeon", 0, 1, bFeatureDungeon);
		cFILE.getflag("GAME_FEATURE", "bFeatureMonsterHunt", 0, 1, bFeatureMonsterHunt);
		cFILE.getflag("GAME_FEATURE", "bFeatureAbyssInvasion", 0, 1, bFeatureAbyssInvasion);
		bFeatureDungeon = (bFeatureDungeon == TRUE);
		bFeatureMonsterHunt = (bFeatureMonsterHunt == TRUE);
		bFeatureAbyssInvasion = (bFeatureAbyssInvasion == TRUE);

		/*product item, Juver, 2017/10/18 */
		cFILE.getflag ( "GAME_FEATURE", "bFeatureProduct", 0, 1, bFeatureProduct );	

		/*quick slot delay, Juver, 2017/10/29 */
		cFILE.getflag ( "GAME_FEATURE", "bFeatureQuickSlotDelay", 0, 1, bFeatureQuickSlotDelay ); 
		cFILE.getflag ( "GAME_FEATURE", "dwFeatureQuickSlotDelay", 0, 1, dwFeatureQuickSlotDelay ); 

		/*student record ui, Juver, 2017/10/30 */
		cFILE.getflag ( "GAME_FEATURE", "bFeatureStudentRecord", 0, 1, bFeatureStudentRecord );	

		/*activity system, Juver, 2017/11/04 */
		cFILE.getflag ( "GAME_FEATURE", "bFeatureActivity", 0, 1, bFeatureActivity );	

		/*quest ui, Juver, 2017/11/06 */
		cFILE.getflag ( "GAME_FEATURE", "bFeatureModernQuestWindow", 0, 1, bFeatureModernQuestWindow );	

		/*charinfoview , Juver, 2017/11/11 */
		cFILE.getflag ( "GAME_FEATURE", "bFeatureViewCharInfo", 0, 1, bFeatureViewCharInfo );	

		/*register page, Juver, 2017/11/18 */
		cFILE.getflag ( "GAME_FEATURE", "bFeatureRegister", 0, 1, bFeatureRegister );	
		cFILE.getflag ( "GAME_FEATURE", "bFeatureRegisterUseMD5", 0, 1, bFeatureRegisterUseMD5 );	

		cFILE.getflag ( "GAME_FEATURE", "bGachaWindow", 0, 1, bGachaWindow );	
		cFILE.getflag ( "GAME_FEATURE", "bEmojiWindow", 0, 1, bEmojiWindow );			
		cFILE.getflag ( "GAME_FEATURE", "bFeatureBossViewer", 0, 1, bFeatureBossViewer );	

		/*character delete, Juver, 2017/11/18 */
		cFILE.getflag ( "GAME_FEATURE", "bFeatureCharacterDelete", 0, 1, bFeatureCharacterDelete );	
		cFILE.getflag ( "GAME_FEATURE", "bFeatureCharacterDeleteMD5", 0, 1, bFeatureCharacterDeleteMD5 );	

		/*recovery exp setting, Juver, 2017/11/18 */
		cFILE.getflag ( "GAME_FEATURE", "bFeatureUseRecoveryEXP", 0, 1, bFeatureUseRecoveryEXP );	

		/*hide gm info, Juver, 2017/11/26 */	
		cFILE.getflag ( "GAME_FEATURE", "bFeatureHideGMInfo", 0, 1, bFeatureHideGMInfo );	

		/*skill validity check, Juver, 2017/11/27 */
		cFILE.getflag ( "GAME_FEATURE", "wFeatureSkillRangeCheckAdd", 0, 1, wFeatureSkillRangeCheckAdd );	

		/*pet skill info display, Juver, 2017/12/01 */
		cFILE.getflag ( "GAME_FEATURE", "bFeaturePetSkilDisplay", 0, 1, bFeaturePetSkilDisplay );	

		/*regional chat, Juver, 2017/12/06 */
		cFILE.getflag ( "GAME_FEATURE", "bFeatureRegionalChatColor", 0, 1, bFeatureRegionalChatColor );	
		cFILE.getflag ( "GAME_FEATURE", "nFeatureRegionalChatColorR", 0, 1, nFeatureRegionalChatColorR );	
		cFILE.getflag ( "GAME_FEATURE", "nFeatureRegionalChatColorG", 0, 1, nFeatureRegionalChatColorG );	
		cFILE.getflag ( "GAME_FEATURE", "nFeatureRegionalChatColorB", 0, 1, nFeatureRegionalChatColorB );	
		cFILE.getflag ( "GAME_FEATURE", "dwFeatureRegionalChatCost", 0, 1, dwFeatureRegionalChatCost );	

		/*block back damage, Juver, 2017/12/12 */
		cFILE.getflag ( "GAME_FEATURE", "bFeatureBlockDamageBack", 0, 1, bFeatureBlockDamageBack );	
		cFILE.getflag ( "GAME_FEATURE", "fFeatureBlockDamageBackTimer", 0, 1, fFeatureBlockDamageBackTimer );	

		/*clubwar verify non push or pull, Juver, 2017/12/13 */
		cFILE.getflag ( "GAME_FEATURE", "bFeatureClubWarVerifyDisablePushPull", 0, 1, bFeatureClubWarVerifyDisablePushPull );	

		/*staff name in chat, Juver, 2017/12/26 */
		cFILE.getflag ( "GAME_FEATURE", "bFeatureChatShowStaffName", 0, 1, bFeatureChatShowStaffName );	

		/*change school card, Juver, 2018/01/12 */
		cFILE.getflag ( "GAME_FEATURE", "bFeatureChangeSchoolReqCleanQuest", 0, 1, bFeatureChangeSchoolReqCleanQuest );	
		cFILE.getflag ( "GAME_FEATURE", "bFeatureChangeSchoolReqCleanGuild", 0, 1, bFeatureChangeSchoolReqCleanGuild );	
		cFILE.getflag ( "GAME_FEATURE", "bFeatureChangeSchoolReqMaxLevel", 0, 1, bFeatureChangeSchoolReqMaxLevel );	
		cFILE.getflag ( "GAME_FEATURE", "bFeatureChangeSchoolWipeQuest", 0, 1, bFeatureChangeSchoolWipeQuest );	

		/*item transfer card, Juver, 2018/01/18 */
		cFILE.getflag ( "GAME_FEATURE", "dwFeatureItemTransferCost", 0, 1, dwFeatureItemTransferCost );	
        cFILE.getflag ( "GAME_FEATURE", "bFeatureDisplayCP", 0, 1, bFeatureDisplayCP );

		/*dmk14 storage control*/
		cFILE.getflag ( "GAME_FEATURE", "bStorageItemGet", 0, 1, bStorageItemGet );
		cFILE.getflag ( "GAME_FEATURE", "bStorageItemTransfer", 0, 1, bStorageItemTransfer );
		cFILE.getflag ( "GAME_FEATURE", "bStorageMoneyGet", 0, 1, bStorageMoneyGet );
		cFILE.getflag ( "GAME_FEATURE", "bStorageMoneyTransfer", 0, 1, bStorageMoneyTransfer );

		/*dmk14 class control*/
		cFILE.getflag ( "GAME_FEATURE", "bCreateGunner", 0, 1, bCreateGunner );
		cFILE.getflag ( "GAME_FEATURE", "bCreateAssassin", 0, 1, bCreateAssassin );
		cFILE.getflag ( "GAME_FEATURE", "bCreateMagician", 0, 1, bCreateMagician );
		
		/*dmk14 add control LG-7 System*/
		cFILE.getflag ( "GAME_FEATURE", "bAutoSystem", 0, 1, bAutoSystem );
		
		/*dmk14 terrain check*/
		cFILE.getflag ( "GAME_FEATURE", "bTerrainCheck", 0, 1, bTerrainCheck );


		/*dmk14 battle ui control*/
		cFILE.getflag ( "GAME_FEATURE", "bUseTyrannyWar", 0, 1, bUseTyrannyWar );
		cFILE.getflag ( "GAME_FEATURE", "bUseSchoolWar", 0, 1, bUseSchoolWar );
		cFILE.getflag ( "GAME_FEATURE", "bUseCaptureTheFlag", 0, 1, bUseCaptureTheFlag );
		cFILE.getflag ( "GAME_FEATURE", "bUseFreePK", 0, 1, bUseFreePK );

		cFILE.getflag ( "GAME_FEATURE", "bUseAutoPilot", 0, 1, bUseAutoPilot );				/*dmk14 auto pilot control*/
		cFILE.getflag ( "GAME_FEATURE", "bUseAutoPotion", 0, 1, bUseAutoPotion );				/*dmk14 auto pilot control*/
		cFILE.getflag ( "GAME_FEATURE", "bLearnSkillNoScroll", 0, 1, bLearnSkillNoScroll );	/*dmk14 learn without scroll*/
		cFILE.getflag ( "GAME_FEATURE", "dwPkComboAnnounce", 0, 1, dwPkComboAnnounce );		/*dmk14 kill announcement control*/

		cFILE.getflag ( "GAME_FEATURE", "bRemoveBuffFromUI", 0, 1, bRemoveBuffFromUI );

		cFILE.getflag ( "GAME_FEATURE", "fAdminMaxZoom", 0, 1, fAdminMaxZoom );		/*dmk14 fAdminMaxZoom*/


		/*dmk14 name colors*/
		BYTE cR, cG, cB;
		cFILE.getflag( "GAME_FEATURE", "dwAdminColor", 0, 3, cR );
		cFILE.getflag( "GAME_FEATURE", "dwAdminColor", 1, 3, cG );
		cFILE.getflag( "GAME_FEATURE", "dwAdminColor", 2, 3, cB );
		dwAdminColor = D3DCOLOR_RGBA(cR,cG,cB,255);

		cFILE.getflag( "GAME_FEATURE", "dwGameMasterColor", 0, 3, cR );
		cFILE.getflag( "GAME_FEATURE", "dwGameMasterColor", 1, 3, cG );
		cFILE.getflag( "GAME_FEATURE", "dwGameMasterColor", 2, 3, cB );
		dwGameMasterColor = D3DCOLOR_RGBA(cR,cG,cB,255);

		cFILE.getflag( "GAME_FEATURE", "dwStreamerColor", 0, 3, cR );
		cFILE.getflag( "GAME_FEATURE", "dwStreamerColor", 1, 3, cG );
		cFILE.getflag( "GAME_FEATURE", "dwStreamerColor", 2, 3, cB );
		dwStreamerColor = D3DCOLOR_RGBA(cR,cG,cB,255);

		cFILE.getflag( "GAME_FEATURE", "dwGuildLeaderColor", 0, 3, cR );
		cFILE.getflag( "GAME_FEATURE", "dwGuildLeaderColor", 1, 3, cG );
		cFILE.getflag( "GAME_FEATURE", "dwGuildLeaderColor", 2, 3, cB );
		dwGuildLeaderColor = D3DCOLOR_RGBA(cR,cG,cB,255);

		cFILE.getflag( "GAME_FEATURE", "dwTopPKColor", 0, 3, cR );
		cFILE.getflag( "GAME_FEATURE", "dwTopPKColor", 1, 3, cG );
		cFILE.getflag( "GAME_FEATURE", "dwTopPKColor", 2, 3, cB );
		dwTopPKColor = D3DCOLOR_RGBA(cR,cG,cB,255);


		cFILE.getflag( "GAME_FEATURE", "dwMidmanColor", 0, 3, cR );
		cFILE.getflag( "GAME_FEATURE", "dwMidmanColor", 1, 3, cG );
		cFILE.getflag( "GAME_FEATURE", "dwMidmanColor", 2, 3, cB );
		dwMidmanColor = D3DCOLOR_RGBA(cR,cG,cB,255);

		cFILE.getflag( "GAME_FEATURE", "dwSafeTimeColor", 0, 3, cR );
		cFILE.getflag( "GAME_FEATURE", "dwSafeTimeColor", 1, 3, cG );
		cFILE.getflag( "GAME_FEATURE", "dwSafeTimeColor", 2, 3, cB );
		dwSafeTimeColor = D3DCOLOR_RGBA(cR,cG,cB,255);
		

		return TRUE;
	}

};

