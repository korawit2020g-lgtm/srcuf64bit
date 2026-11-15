#include "StdAfx.h"
#include "shlobj.h"

#include "GLITEMLMT.h"
#include "SUBPATH.h"
#include "DxResponseMan.h"
#include "GLGaeaServer.h"
#include "GLOGIC.h"
#include "DxLandMan.h"
#include "GLPeriod.h"
#include "seqrandom.h"
#include "GLAgentServer.h"
#include "NpcDialogueSet.h"
#include "RANPARAM.h"
#include "GLQuestMan.h"
#include "GLBusStation.h"
#include "../Lib_ClientUI/Interface/GameTextControl.h"
#include "../Lib_Engine/GUInterface/GameTextLoader.h"
#include "../Lib_ClientUI/Interface/UITextControl.h"
#include "GLGuidance.h"
#include "GLClubDeathMatch.h"
#include "DxConsoleMsg.h"
#include "DxMsgServer.h"
#include "GLAutoLevelMan.h"

#include "DxServerInstance.h"

#include "RanFilter.h"
#include "GLTaxiStation.h"
#include "GLItemMixMan.h"

/*activity system, Juver, 2017/10/21 */
#include "GLActivity.h"

/*Codex System, Jhoniex 2/14/2024 */
#include "GLCodex.h"

/*ABL system, Juver, 2017/05/29 */
#include "../Lib_Engine/Meshs/DxAttBoneData.h"
#include "../Lib_Engine/Meshs/DxAttBoneLink.h"

/*vehicle system, Juver, 2017/08/06 */
#include "../Lib_Engine/Meshs/DxVehicleData.h"

/*pvp tyranny, Juver, 2017/08/24 */
#include "GLPVPTyrannyField.h"
#include "GLPVPTyrannyAgent.h"
#include "GLMonsterHuntAgent.h"
#include "GLMonsterHuntField.h"
#include "../FeatureWork/AbyssInvasion/GLAbyssInvasionAgent.h"
#include "../FeatureWork/AbyssInvasion/GLAbyssInvasionField.h"

/*school wars, Juver, 2018/01/19 */
#include "GLPVPSchoolWarsField.h"
#include "GLPVPSchoolWarsAgent.h"

/*pvp capture the flag, Juver, 2018/01/24 */
#include "GLPVPCaptureTheFlagField.h"
#include "GLPVPCaptureTheFlagAgent.h"

/////////////////////////////////////////////////////////////////////////////
// LG-7 FreePK
#include "_PVPFreePK/GLPVPFreePKField.h"
#include "_PVPFreePK/GLPVPFreePKAgent.h"
/////////////////////////////////////////////////////////////////////////////

/*ufdev emperium 22-07-69*/
#include "./G-Logic/GLPVPEmperiumField.h"
#include "./G-Logic/GLPVPEmperiumAgent.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

namespace DxFieldInstance
{
	HRESULT Create ( const char *_szAppPath, DxMsgServer *pMsgServer, DxConsoleMsg* pConsoleMsg, GLDBMan *pDBMan, int nServiceProvider, 
					 const char* szMapList, DWORD dwFieldSID, DWORD dwMaxClient, bool bPK_MODE, int nChannel, BOOL bPKLess, BOOL bUseIntelTBB,
					 DWORD dwLangSet )
	{
		HRESULT hr = S_OK;

		//	Note : ????? ?????? ????? ???? ??????? ????.
		//
		
		CString strAppPath;
		char szAppPath[MAX_PATH] = {0};
		char szFullPath[MAX_PATH] = {0};
		strAppPath = _szAppPath;
		StringCchCopy ( szAppPath, MAX_PATH, strAppPath.GetString () );

		//	Memo :	????? ???? ?????? ???????? ??? ???? ????.
		//
		TCHAR szPROFILE[MAX_PATH] = {0};

		SHGetSpecialFolderPath( NULL, szPROFILE, CSIDL_PERSONAL, FALSE );
		
		StringCchCopy ( szFullPath, MAX_PATH, szPROFILE );
		StringCchCat ( szFullPath, MAX_PATH, SUBPATH::SAVE_ROOT );
		CreateDirectory ( szFullPath, NULL );

		StringCchCopy ( szFullPath, MAX_PATH, szPROFILE );
		StringCchCat ( szFullPath, MAX_PATH, SUBPATH::DEBUGINFO_ROOT );
		CreateDirectory ( szFullPath, NULL );

		StringCchCopy ( szFullPath, MAX_PATH, szPROFILE );
		StringCchCat ( szFullPath, MAX_PATH, SUBPATH::PLAYINFO_ROOT );
		CreateDirectory ( szFullPath, NULL );

		StringCchCopy ( szFullPath, MAX_PATH, szPROFILE );
		StringCchCat ( szFullPath, MAX_PATH, SUBPATH::CAPTURE );
		CreateDirectory ( szFullPath, NULL );

		//	Note : ?? ???? ???? ????.
		//
		StringCchCopy ( szFullPath, MAX_PATH, szAppPath );
		StringCchCat ( szFullPath, MAX_PATH, SUBPATH::CACHE );
		CreateDirectory ( szFullPath, NULL );

		//	Note : ???????? ????.
		//
		CDebugSet::OneTimeSceneInit ( szAppPath );

		//	???????? ????.
		RANPARAM::LOAD ( strAppPath.GetString(), true );

		//	Note : ???? ?????.
		//

		//	Note : ?????? ???? ????.
		seqrandom::init();

		//	Note : DxBoneCollector ?? ???? ????.
		//
		StringCchCopy ( szFullPath, MAX_PATH, szAppPath );
		StringCchCat ( szFullPath, MAX_PATH, SUBPATH::OBJ_FILE_SKELETON );
		DxBoneCollector::GetInstance().OneTimeSceneInit ( szFullPath );

		//	Note : Animation ?? ???? ????.
		//
		StringCchCopy ( szFullPath, MAX_PATH, szAppPath );
		StringCchCat ( szFullPath, MAX_PATH, SUBPATH::OBJ_FILE_ANIMATION );
		DxSkinAniMan::GetInstance().OneTimeSceneInit ( szFullPath );

		//	Note : SkinObject ?? ???? ????.
		//
		StringCchCopy ( szFullPath, MAX_PATH, szAppPath );
		StringCchCat ( szFullPath, MAX_PATH, SUBPATH::OBJ_FILE_SKINOBJECT );
		DxSkinObject::SetPath ( szFullPath );
		DxSkinCharDataContainer::GetInstance().SetPath ( szFullPath );
		DxSkinPieceContainer::GetInstance().SetPath ( szFullPath );

		/*ABL system, Juver, 2017/05/29 */
		DxAttBoneDataContainer::GetInstance().SetPath ( szFullPath );
		DxAttBoneLinkContainer::GetInstance().SetPath ( szFullPath );

		/*vehicle system, Juver, 2017/08/06 */
		DxVehicleDataContainer::GetInstance().SetPath( szFullPath );

		//	Note : DxLandMan
		//
		StringCchCopy ( szFullPath, MAX_PATH, szAppPath );
		StringCchCat ( szFullPath, MAX_PATH, SUBPATH::MAP_FILE );
		DxLandMan::SetPath ( szFullPath );

		StringCchCopy ( szFullPath, MAX_PATH, szAppPath );
		StringCchCat ( szFullPath, MAX_PATH, SUBPATH::MAP_FILE );
		GLMapAxisInfo::SetPath ( szFullPath );

		//	Note : GLogic
		//
		StringCchCopy ( szFullPath, MAX_PATH, szAppPath );
		StringCchCat ( szFullPath, MAX_PATH, SUBPATH::GLOGIC_FILE );
		GLOGIC::SetPath ( szFullPath );

		StringCchCopy ( szFullPath, MAX_PATH, szAppPath );
		StringCchCat ( szFullPath, MAX_PATH, SUBPATH::GLOGIC_SERVER_FILE );
		GLOGIC::SetServerPath ( szFullPath );

		// Note : GLogic zip ???? ???? ????
		// zip ???? ?????? ??? ??? by ???
		GLOGIC::SetFullPath( GLOGIC::bGLOGIC_PACKFILE );
		GLOGIC::SetEngFullPath();
		GLOGIC::OpenPackFile( szAppPath );

		// Note : Gui, Load ServerText_kr.txt
		// By ???
		StringCchCopy ( szFullPath, MAX_PATH, szAppPath );
		StringCchCat( szFullPath, MAX_PATH, SUBPATH::GUI_FILE_ROOT );
		StringCchCat ( szFullPath, MAX_PATH, RANPARAM::strServerText.GetString() );

		CGameTextMan::GetInstance().LoadText(szFullPath, CGameTextMan::EM_SERVER_TEXT, TRUE);

		//	Note : Npc ??? ????
		StringCchCopy ( szFullPath, MAX_PATH, szAppPath );
		StringCchCat ( szFullPath, MAX_PATH, SUBPATH::NTK_FILE_ROOT );
		CNpcDialogueSet::SetPath ( szFullPath );

		//	Note : Quest ????
		StringCchCopy ( szFullPath, MAX_PATH, szAppPath );
		StringCchCat ( szFullPath, MAX_PATH, SUBPATH::QST_FILE_ROOT );
		GLQuestMan::GetInstance().SetPath ( szFullPath );

		StringCchCopy ( szFullPath, MAX_PATH, szAppPath );
		StringCchCat ( szFullPath, MAX_PATH, SUBPATH::LEVEL_FILE_ROOT );
		GLLevelFile::SetLevelPath ( szFullPath );

		//	Note : ???? ????. ???????
		//
		StringCchCopy ( szFullPath, MAX_PATH, szAppPath );
		StringCchCat ( szFullPath, MAX_PATH, SUBPATH::GLOGIC_FILE );
		GLBusStation::GetInstance().SetPath ( szFullPath );
		GLTaxiStation::GetInstance().SetPath ( szFullPath );
		GLItemMixMan::GetInstance().SetPath ( szFullPath );

		/*activity system, Juver, 2017/10/21 */
		GLActivity::GetInstance().SetPath( szFullPath );
		
		/*Codex System, Jhoniex 2/14/2024 */
	GLCodex::GetInstance().SetPath( szFullPath );

		//	Note : GLLandMan ??? ????.
		//
		StringCchCopy ( szFullPath, MAX_PATH, szAppPath );
		StringCchCat ( szFullPath, MAX_PATH, SUBPATH::GLMAP_FILE );
		GLLandMan::SetPath ( szFullPath );

		CRanFilter::GetInstance().SetCodePage( CD3DFontPar::nCodePage[dwLangSet] );
		if( !CRanFilter::GetInstance().Init(GLOGIC::bGLOGIC_ZIPFILE,
										GLOGIC::bGLOGIC_PACKFILE,
										GLOGIC::strGLOGIC_ZIPFILE.c_str(), 
										GLOGIC::GetPath() ) ) 
		{
			GASSERT( 0 && "[ERROR] : Ran Filter Initialize." );
			return E_FAIL;
		}

		pConsoleMsg->Write (  "[Gaea Server] Start" );


		StringCchCopy ( szFullPath, MAX_PATH, szAppPath );
		StringCchCat ( szFullPath, MAX_PATH, "\\" );
		GLITEMLMT::GetInstance().SetPath ( szFullPath );

		//	Note : period ???? ????.
		//
		GLPeriod::GetInstance().LoadFile ( "period.ini" );

		//	Note : ???? ?????? ????.
		//
		hr = GLogicData::GetInstance().LoadData ( TRUE );
		if ( FAILED(hr) )
		{
			pConsoleMsg->Write( _T("[GLogicData] Start Failed : GLogicData::LoadData ()") );
			return hr;
		}

		//	Note : ???????? ????.
		GLGuidanceFieldMan::GetInstance().Load ( GLCONST_CHAR::vecGUIDANCE_FILE );

		//	Note : ??? ??????? ????.
		GLClubDeathMatchFieldMan::GetInstance().Load ( GLCONST_CHAR::vecClubDM_FILE );

		/*pvp tyranny, Juver, 2017/08/24 */
		GLPVPTyrannyField::GetInstance().LoadEvent( GLCONST_CHAR::strTyrannyFile );
		GLMonsterHuntField::GetInstance().LoadEvent( GLCONST_CHAR::strMonsterHuntFile );
		GLAbyssInvasionFieldMan::GetInstance().LoadEvent("AbyssInvasion.ini");

		/*school wars, Juver, 2018/01/19 */
		GLPVPSchoolWarsField::GetInstance().LoadEvent( GLCONST_CHAR::strSchoolWarsFile );

		/*pvp capture the flag, Juver, 2018/01/24 */
		GLPVPCaptureTheFlagField::GetInstance().LoadEvent( GLCONST_CHAR::strCaptureTheFlagFile );

		/////////////////////////////////////////////////////////////////////////////
		// LG-7 FreePK
		GLPVPFreePKField::GetInstance().LoadEvent(GLCONST_CHAR::vecFreePK_FILE);
		/////////////////////////////////////////////////////////////////////////////

		/*ufdev emperium 22-07-69*/
		GLPVPEmperiumField::GetInstance().LoadEvent( GLCONST_CHAR::strEmperiumFile );

		//	Note : pk ??? ????.
		GLCONST_CHAR::bPK_MODE = bPK_MODE;
		GLCONST_CHAR::bPKLESS  = bPKLess;
		pConsoleMsg->Write (  "PK MODE : %d", bPK_MODE );

		//	Note : ???? ????.
		//
		hr = GLGaeaServer::GetInstance().Create ( dwMaxClient, pMsgServer, pConsoleMsg, pDBMan, nServiceProvider, 
												  szMapList, dwFieldSID, nChannel, bUseIntelTBB );
		if ( FAILED(hr) )
		{
			pConsoleMsg->Write (  "[Gaea Server] Start Failed : GLGaeaServer::Create ()" );
			return E_FAIL;
		}

		SPRERIODTIME sPRERIODTIME;
		GETSEEDGAMETIME ( GLPeriod::REALTIME_TO_VBR, sPRERIODTIME );
		GLPeriod::GetInstance().SetPeriod ( sPRERIODTIME );
		GLPeriod::GetInstance().UpdateWeather ( 0.0f );

		pConsoleMsg->Write (  "[Gaea Server] Start Succeeded" );
		pConsoleMsg->Write (  "[Gaea Server] ---------------" );

		return S_OK;
	}

	HRESULT FrameMove ()
	{
		HRESULT hr;
		static float fAppTime(0.0f), fNewAppTime(0.0f), fElapsedAppTime(0.0f), fReservationTime(0.0f);

		fNewAppTime = DXUtil_Timer( TIMER_GETAPPTIME );

		if ( fAppTime == 0.0f )		fAppTime = fNewAppTime;

		if ( (fNewAppTime-fAppTime) < 0.020f )
		{
			Sleep( 0 );
			//return S_FALSE;
		}

		// fElapsedAppTime ==> 2???? ?????? ?????? ?? ?????? ???????
		// Sleep(0) ?? ??????? ???? ?????? fElapsedAppTime ?????? ????? ???? ???.
		// ?????? ?????? ?????? ?? ???? ???? ???????? ??? ???? ????!!!
		fElapsedAppTime = fNewAppTime-fAppTime;
		fAppTime = fNewAppTime;

		//	float ????? ???
		CheckControlfp();

		//	Note : ???? ????.
		GLPeriod::GetInstance().UpdateWeather ( fElapsedAppTime );
		GLPeriod::GetInstance().FrameMove ( fAppTime, fElapsedAppTime );

		//	Note : ???? ???? ????.
		GLGuidanceFieldMan::GetInstance().FrameMove ( fElapsedAppTime );

		//	Note : ?????????? ????.
		GLClubDeathMatchFieldMan::GetInstance().FrameMove ( fElapsedAppTime );

		/*pvp tyranny, Juver, 2017/08/24 */
		GLPVPTyrannyField::GetInstance().FrameMove ( fElapsedAppTime );
		GLMonsterHuntField::GetInstance().FrameMove ( fElapsedAppTime );
		GLAbyssInvasionFieldMan::GetInstance().FrameMove(fElapsedAppTime);

		/*school wars, Juver, 2018/01/19 */
		GLPVPSchoolWarsField::GetInstance().FrameMove ( fElapsedAppTime );

		/*pvp capture the flag, Juver, 2018/01/24 */
		GLPVPCaptureTheFlagField::GetInstance().FrameMove ( fElapsedAppTime );

		/////////////////////////////////////////////////////////////////////////////
		// LG-7 FreePK
		GLPVPFreePKField::GetInstance().FrameMove(fElapsedAppTime);
		/////////////////////////////////////////////////////////////////////////////

		/*ufdev emperium 22-07-69*/
		GLPVPEmperiumField::GetInstance().FrameMove ( fElapsedAppTime );

		//	Note : ????? ????.
		hr = GLGaeaServer::GetInstance().FrameMove ( fAppTime, fElapsedAppTime );
		if ( FAILED(hr) )	return hr;

		return S_OK;
	}

	void CleanUp ()
	{
		//	Note : ???????? ????.
		//
		CDebugSet::FinalCleanup ();
		GLGaeaServer::GetInstance().CleanUp ();
	}
};

namespace DxAgentInstance
{
	HRESULT Create ( const char *_szAppPath, DxMsgServer *pMsgServer, DxConsoleMsg* pConsoleMsg, GLDBMan *pDBMan, char* szMapList, DWORD dwMaxClient, F_SERVER_INFO* pFieldInfo, bool bPK_MODE, BOOL bPKLess,
					 DWORD dwLangSet )
	{
		HRESULT hr = S_OK;
		pConsoleMsg->Write (  "[Gaea Server] Start" );		

		//	Note : ????? ?????? ????? ???? ??????? ????.
		//
		CString strAppPath;
		char szAppPath[MAX_PATH] = {0};
		char szFullPath[MAX_PATH] = {0};
		strAppPath = _szAppPath;
		StringCchCopy ( szAppPath, MAX_PATH, strAppPath.GetString () );

		//	Memo :	????? ???? ?????? ???????? ??? ???? ????.
		//
		TCHAR szPROFILE[MAX_PATH] = {0};

		SHGetSpecialFolderPath( NULL, szPROFILE, CSIDL_PERSONAL, FALSE );

		StringCchCopy ( szFullPath, MAX_PATH, szPROFILE );
		StringCchCat ( szFullPath, MAX_PATH, SUBPATH::SAVE_ROOT );
		CreateDirectory ( szFullPath, NULL );

		StringCchCopy ( szFullPath, MAX_PATH, szPROFILE );
		StringCchCat ( szFullPath, MAX_PATH, SUBPATH::DEBUGINFO_ROOT );
		CreateDirectory ( szFullPath, NULL );

		StringCchCopy ( szFullPath, MAX_PATH, szPROFILE );
		StringCchCat ( szFullPath, MAX_PATH, SUBPATH::PLAYINFO_ROOT );
		CreateDirectory ( szFullPath, NULL );

		StringCchCopy ( szFullPath, MAX_PATH, szPROFILE );
		StringCchCat ( szFullPath, MAX_PATH, SUBPATH::CAPTURE );
		CreateDirectory ( szFullPath, NULL );

		//	Note : ?? ???? ???? ????.
		//
		StringCchCopy ( szFullPath, MAX_PATH, szAppPath );
		StringCchCat ( szFullPath, MAX_PATH, SUBPATH::CACHE );
		CreateDirectory ( szFullPath, NULL );

		//	Note : ???????? ????.
		//
		CDebugSet::OneTimeSceneInit ( szAppPath );

		//	???????? ????.
		RANPARAM::LOAD ( strAppPath.GetString(), true );

		//	Note : ???? ?????.
		//

		//	Note : ?????? ???? ????.
		seqrandom::init();

		//	Note : DxBoneCollector ?? ???? ????.
		//
		StringCchCopy ( szFullPath, MAX_PATH, szAppPath );
		StringCchCat ( szFullPath, MAX_PATH, SUBPATH::OBJ_FILE_SKELETON );
		DxBoneCollector::GetInstance().OneTimeSceneInit ( szFullPath );

		//	Note : Animation ?? ???? ????.
		//
		StringCchCopy ( szFullPath, MAX_PATH, szAppPath );
		StringCchCat ( szFullPath, MAX_PATH, SUBPATH::OBJ_FILE_ANIMATION );
		DxSkinAniMan::GetInstance().OneTimeSceneInit ( szFullPath );

		//	Note : SkinObject ?? ???? ????.
		//
		StringCchCopy ( szFullPath, MAX_PATH, szAppPath );
		StringCchCat ( szFullPath, MAX_PATH, SUBPATH::OBJ_FILE_SKINOBJECT );
		DxSkinObject::SetPath ( szFullPath );
		DxSkinCharDataContainer::GetInstance().SetPath ( szFullPath );
		DxSkinPieceContainer::GetInstance().SetPath ( szFullPath );

		/*ABL system, Juver, 2017/05/29 */
		DxAttBoneDataContainer::GetInstance().SetPath ( szFullPath );
		DxAttBoneLinkContainer::GetInstance().SetPath ( szFullPath );

		/*vehicle system, Juver, 2017/08/06 */
		DxVehicleDataContainer::GetInstance().SetPath( szFullPath );

		//	Note : DxLandMan
		//
		StringCchCopy ( szFullPath, MAX_PATH, szAppPath );
		StringCchCat ( szFullPath, MAX_PATH, SUBPATH::MAP_FILE );
		DxLandMan::SetPath ( szFullPath );

		StringCchCopy ( szFullPath, MAX_PATH, szAppPath );
		StringCchCat ( szFullPath, MAX_PATH, SUBPATH::MAP_FILE );
		GLMapAxisInfo::SetPath ( szFullPath );

		//	Note : GLogic
		//
		StringCchCopy ( szFullPath, MAX_PATH, szAppPath );
		StringCchCat ( szFullPath, MAX_PATH, SUBPATH::GLOGIC_FILE );
		GLOGIC::SetPath ( szFullPath );

		StringCchCopy ( szFullPath, MAX_PATH, szAppPath );
		StringCchCat ( szFullPath, MAX_PATH, SUBPATH::GLOGIC_SERVER_FILE );
		GLOGIC::SetServerPath ( szFullPath );

		GLOGIC::SetFullPath( GLOGIC::bGLOGIC_PACKFILE );
		GLOGIC::SetEngFullPath();
		GLOGIC::OpenPackFile( szAppPath );

		// Note : Gui, Load ServerText_kr.txt
		// 
		StringCchCopy ( szFullPath, MAX_PATH, szAppPath );
		StringCchCat( szFullPath, MAX_PATH, SUBPATH::GUI_FILE_ROOT );
		StringCchCat ( szFullPath, MAX_PATH, RANPARAM::strServerText.GetString() );

		CGameTextMan::GetInstance().LoadText(szFullPath, CGameTextMan::EM_SERVER_TEXT, TRUE);

		//	Note : Npc ??? ????
		StringCchCopy ( szFullPath, MAX_PATH, szAppPath );
		StringCchCat ( szFullPath, MAX_PATH, SUBPATH::NTK_FILE_ROOT );
		
		CNpcDialogueSet::SetPath ( szFullPath );

		//	Note : Quest ????
		StringCchCopy ( szFullPath, MAX_PATH, szAppPath );
		StringCchCat ( szFullPath, MAX_PATH, SUBPATH::QST_FILE_ROOT );
		GLQuestMan::GetInstance().SetPath ( szFullPath );

		StringCchCopy ( szFullPath, MAX_PATH, szAppPath );
		StringCchCat ( szFullPath, MAX_PATH, SUBPATH::LEVEL_FILE_ROOT );
		GLLevelFile::SetLevelPath ( szFullPath );

		//	Note : ???? ????. ??? ????
		//
		StringCchCopy ( szFullPath, MAX_PATH, szAppPath );
		StringCchCat ( szFullPath, MAX_PATH, SUBPATH::GLOGIC_FILE );
		GLBusStation::GetInstance().SetPath ( szFullPath );
		GLTaxiStation::GetInstance().SetPath ( szFullPath );
		GLItemMixMan::GetInstance().SetPath ( szFullPath );

		/*activity system, Juver, 2017/10/21 */
		GLActivity::GetInstance().SetPath( szFullPath );
		
		/*Codex System, Jhoniex 2/14/2024 */
		GLCodex::GetInstance().SetPath( szFullPath );

		//	Note : GLLandMan ??? ????.
		//
		StringCchCopy ( szFullPath, MAX_PATH, szAppPath );
		StringCchCat ( szFullPath, MAX_PATH, SUBPATH::GLMAP_FILE );
		GLLandMan::SetPath ( szFullPath );

		//	Note : period ???? ????.
		//
		GLPeriod::GetInstance().LoadFile ( "period.ini" );

		//	Note : ???? ?????? ????.
		//
		hr = GLogicData::GetInstance().LoadData ( TRUE );
		if ( FAILED(hr) )
		{
			pConsoleMsg->Write( _T("[GLogicData] Start Failed : GLogicData::LoadData ()") );
			return hr;
		}

		//	Note : ???? ???? ????.
		//
		GLGuidanceAgentMan::GetInstance().Load ( GLCONST_CHAR::vecGUIDANCE_FILE );

		//	Note : ??? ??????? ????.
		GLClubDeathMatchAgentMan::GetInstance().Load ( GLCONST_CHAR::vecClubDM_FILE );

		/*pvp tyranny, Juver, 2017/08/24 */
		GLPVPTyrannyAgent::GetInstance().LoadEvent( GLCONST_CHAR::strTyrannyFile );
		GLMonsterHuntAgent::GetInstance().LoadEvent( GLCONST_CHAR::strMonsterHuntFile );
		GLAbyssInvasionAgent::GetInstance().LoadEvent("AbyssInvasion.ini");

		/*school wars, Juver, 2018/01/19 */
		GLPVPSchoolWarsAgent::GetInstance().LoadEvent( GLCONST_CHAR::strSchoolWarsFile );

		/*pvp capture the flag, Juver, 2018/01/24 */
		GLPVPCaptureTheFlagAgent::GetInstance().LoadEvent( GLCONST_CHAR::strCaptureTheFlagFile );

		/////////////////////////////////////////////////////////////////////////////
		// LG-7 FreePK
		GLPVPFreePKAgent::GetInstance().LoadEvent(GLCONST_CHAR::vecFreePK_FILE);
		/////////////////////////////////////////////////////////////////////////////

		/*ufdev emperium 22-07-69*/
		GLPVPEmperiumAgent::GetInstance().LoadEvent( GLCONST_CHAR::strEmperiumFile );

		// Note : ??? ???? ???? ???? ????
		//
		GLAutoLevelMan::GetInstance().LOAD( std::string("AutoLevelSet.ini") );

		//	Note : pk ??? ????.
		GLCONST_CHAR::bPK_MODE = bPK_MODE;
		GLCONST_CHAR::bPKLESS  = bPKLess;
		pConsoleMsg->Write (  "PK MODE : %d", bPK_MODE );

		//	Note : GL ??????? ???? ????.
		//
		GLAgentServer::GetInstance().Create ( dwMaxClient, pMsgServer, pConsoleMsg, pDBMan, szMapList, pFieldInfo );

		StringCchCopy ( szFullPath, MAX_PATH, szAppPath );
		StringCchCat ( szFullPath, MAX_PATH, "\\" );
		GLITEMLMT::GetInstance().SetPath ( szFullPath );

		SPRERIODTIME sPRERIODTIME;
		GETSEEDGAMETIME ( GLPeriod::REALTIME_TO_VBR, sPRERIODTIME );
		GLPeriod::GetInstance().SetPeriod ( sPRERIODTIME );
		GLPeriod::GetInstance().UpdateWeather ( 0.0f );

		CRanFilter::GetInstance().SetCodePage( CD3DFontPar::nCodePage[dwLangSet] );
		if( !CRanFilter::GetInstance().Init(GLOGIC::bGLOGIC_ZIPFILE,
										GLOGIC::bGLOGIC_PACKFILE,
										GLOGIC::strGLOGIC_ZIPFILE.c_str(), 
										GLOGIC::GetPath() ) ) 
		{
			GASSERT( 0 && "[ERROR] : Ran Filter Initialize." );
			return E_FAIL;
		}

		pConsoleMsg->Write (  "[Gaea Server] Start Succeeded" );
		pConsoleMsg->Write (  "[Gaea Server] ---------------" );

		return S_OK;
	}

	HRESULT FrameMove()
	{
		static float fAppTime(0.0f), fNewAppTime(0.0f), fElapsedAppTime(0.0f);

		fNewAppTime = DXUtil_Timer( TIMER_GETAPPTIME );
		if ( fAppTime == 0.0f )		fAppTime = fNewAppTime;

		if ( (fNewAppTime-fAppTime) < 0.020f )
		{
			Sleep( 0 );
			//return S_FALSE;
		}

		// fElapsedAppTime ==> 2???? ?????? ?????? ?? ?????? ???????
		// Sleep(0) ?? ??????? ???? ?????? fElapsedAppTime ?????? ????? ???? ???.
		// ?????? ?????? ?????? ?? ???? ???? ???????? ??? ???? ????!!!
		fElapsedAppTime = fNewAppTime-fAppTime;
		fAppTime = fNewAppTime;

		//	float ????? ???
		CheckControlfp();

		//	Note : ???? ??? ????.
		GLPeriod::GetInstance().FrameMove ( fAppTime, fElapsedAppTime );

		//	Note : ???????? ????.
		GLGuidanceAgentMan::GetInstance().FrameMove ( fElapsedAppTime );

		//	Note : ??????? ??? ????.
		GLClubDeathMatchAgentMan::GetInstance().FrameMove ( fElapsedAppTime );

		/*pvp tyranny, Juver, 2017/08/24 */
		GLPVPTyrannyAgent::GetInstance().FrameMove ( fElapsedAppTime );
		GLMonsterHuntAgent::GetInstance().FrameMove ( fElapsedAppTime );
		GLAbyssInvasionAgent::GetInstance().FrameMove(fElapsedAppTime);

		/*school wars, Juver, 2018/01/19 */
		GLPVPSchoolWarsAgent::GetInstance().FrameMove ( fElapsedAppTime );

		/*pvp capture the flag, Juver, 2018/01/24 */
		GLPVPCaptureTheFlagAgent::GetInstance().FrameMove ( fElapsedAppTime );

		/////////////////////////////////////////////////////////////////////////////
		// LG-7 FreePK
		GLPVPFreePKAgent::GetInstance().FrameMove(fElapsedAppTime);
		/////////////////////////////////////////////////////////////////////////////

		/*ufdev emperium 22-07-69*/
		GLPVPEmperiumAgent::GetInstance().FrameMove ( fElapsedAppTime );

		//	Note : ??????? ????
		GLAutoLevelMan::GetInstance().FrameMove();

		//	Note : ?????(AGENT) ????.
		GLAgentServer::GetInstance().FrameMove(fAppTime,fElapsedAppTime);

		return S_OK;
	}

	void CleanUp ()
	{
		//	Note : ???????? ????.
		//
		CDebugSet::FinalCleanup ();

		GLAgentServer::GetInstance().CleanUp ();
	}
};

namespace GMTOOL
{
    HRESULT Create ( const char* szAppPath )
    {
        HRESULT hr = S_OK;

		//	Note : ???? ??????? ????.
		//
		char szFullPath[MAX_PATH] = {0};

		//	Note : ?????? ???? ????.
		seqrandom::init();

		//	Note : ???????? ????.
		//
		CDebugSet::OneTimeSceneInit ( szAppPath );

		//	Note : DxBoneCollector ?? ???? ????.
		//
		StringCchCopy ( szFullPath, MAX_PATH, szAppPath );
		StringCchCat ( szFullPath, MAX_PATH, SUBPATH::OBJ_FILE_SKELETON );
		DxBoneCollector::GetInstance().OneTimeSceneInit ( szFullPath );

		//	Note : Animation ?? ???? ????.
		//
		StringCchCopy ( szFullPath, MAX_PATH, szAppPath );
		StringCchCat ( szFullPath, MAX_PATH, SUBPATH::OBJ_FILE_ANIMATION );
		DxSkinAniMan::GetInstance().OneTimeSceneInit ( szFullPath );

		//	Note : SkinObject ?? ???? ????.
		//
		StringCchCopy ( szFullPath, MAX_PATH, szAppPath );
		StringCchCat ( szFullPath, MAX_PATH, SUBPATH::OBJ_FILE_SKINOBJECT );
		DxSkinObject::SetPath ( szFullPath );
		DxSkinCharDataContainer::GetInstance().SetPath ( szFullPath );
		DxSkinPieceContainer::GetInstance().SetPath ( szFullPath );

		/*ABL system, Juver, 2017/05/29 */
		DxAttBoneDataContainer::GetInstance().SetPath ( szFullPath );
		DxAttBoneLinkContainer::GetInstance().SetPath ( szFullPath );

		/*vehicle system, Juver, 2017/08/06 */
		DxVehicleDataContainer::GetInstance().SetPath( szFullPath );

		//	Note : DxLandMan
		//
		StringCchCopy ( szFullPath, MAX_PATH, szAppPath );
		StringCchCat ( szFullPath, MAX_PATH, SUBPATH::MAP_FILE );
		DxLandMan::SetPath ( szFullPath );

		StringCchCopy ( szFullPath, MAX_PATH, szAppPath );
		StringCchCat ( szFullPath, MAX_PATH, SUBPATH::GLOGIC_FILE );
		GLOGIC::SetPath ( szFullPath );

		StringCchCopy( szFullPath, MAX_PATH, szAppPath );
		StringCchCat( szFullPath, MAX_PATH, SUBPATH::GLOGIC_SERVER_FILE );
		GLOGIC::SetServerPath ( szFullPath );

		// Note : GLogic zip ???? ???? ????
		// zip ???? ?????? ??? ??? by ???
		GLOGIC::SetFullPath( GLOGIC::bGLOGIC_PACKFILE );
		GLOGIC::SetEngFullPath();
		GLOGIC::OpenPackFile( szAppPath );

		//	Note : Npc ??? ????
		StringCchCopy ( szFullPath, MAX_PATH, szAppPath );
		StringCchCat ( szFullPath, MAX_PATH, SUBPATH::NTK_FILE_ROOT );
		
		CNpcDialogueSet::SetPath ( szFullPath );

		//	Note : Quest ????
		StringCchCopy ( szFullPath, MAX_PATH, szAppPath );
		StringCchCat ( szFullPath, MAX_PATH, SUBPATH::QST_FILE_ROOT );
		GLQuestMan::GetInstance().SetPath ( szFullPath );

		StringCchCopy ( szFullPath, MAX_PATH, szAppPath );
		StringCchCat ( szFullPath, MAX_PATH, SUBPATH::LEVEL_FILE_ROOT );
		GLLevelFile::SetLevelPath ( szFullPath );

		//	Note : ???? ????. ??? ????
		//
		StringCchCopy ( szFullPath, MAX_PATH, szAppPath );
		StringCchCat ( szFullPath, MAX_PATH, SUBPATH::GLOGIC_FILE );
		GLBusStation::GetInstance().SetPath ( szFullPath );
		GLTaxiStation::GetInstance().SetPath ( szFullPath );
		GLItemMixMan::GetInstance().SetPath ( szFullPath );

		/*activity system, Juver, 2017/10/21 */
		GLActivity::GetInstance().SetPath( szFullPath );
		
		/*Codex System, Jhoniex 2/14/2024 */
		GLCodex::GetInstance().SetPath( szFullPath );

		//	Note : GLLandMan ??? ????.
		//
		StringCchCopy ( szFullPath, MAX_PATH, szAppPath );
		StringCchCat ( szFullPath, MAX_PATH, SUBPATH::GLMAP_FILE );
		GLLandMan::SetPath ( szFullPath );

		//	Note : ???? ?????? ????.
		//
		hr = GLogicData::GetInstance().LoadData ( TRUE, TRUE );
		if ( FAILED(hr) )	return hr;

        return S_OK;
    }

	void CleanUp ()
	{
		CDebugSet::FinalCleanup ();
	}
};
