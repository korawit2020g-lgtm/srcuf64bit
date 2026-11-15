#include "stdafx.h"
#include "./GLAgentServer.h"
#include "./GLServerAIConfig.h"
#include "./GLBotSystem/PlayerJoinProbe.h"
#include "./GLITEMLMT.h"
#include "./GLSchoolFreePK.h"

#include "../DbActionLogic.h"

#include "../Lib_ClientUI/Interface/GameTextControl.h"
#include "GLClubDeathMatch.h"

/*pvp tyranny, Juver, 2017/08/24 */
#include "GLPVPTyrannyAgent.h"
#include "GLMonsterHuntAgent.h"
#include "../../FeatureWork/AbyssInvasion/GLAbyssInvasionAgent.h"

/*school wars, Juver, 2018/01/19 */
#include "GLPVPSchoolWarsAgent.h" 

/*pvp capture the flag, Juver, 2018/01/24 */
#include "GLPVPCaptureTheFlagAgent.h"

/*ufdev emperium 22-07-69*/
#include "./GLPVPEmperiumAgent.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

//	���� ����� dbman ������ db�� ������ ���� ����, �޸� �� ������.
//
class GLEmulatorDBMan : public GLDBMan
{
public:
	virtual int SaveCharacter ( LPVOID _pbuffer )		{ return 0; }
	virtual int	ReadUserInven ( SCHARDATA2* pChaData2 )	{ return 0; }

	//	�ƹ��͵� ���� �ʴ´�.
	virtual void AddJob ( CDbAction *pDbActJob )
	{
		SAFE_DELETE(pDbActJob);
	}

	//	�ƹ��͵� ���� �ʴ´�.
	virtual void AddLogJob ( CDbAction *pDbActJob )
	{
		SAFE_DELETE(pDbActJob);
	}

	//	�ƹ��͵� ���� �ʴ´�.
	virtual void AddUserJob ( CDbAction *pDbActJob )
	{
		SAFE_DELETE(pDbActJob);
	}
};

GLEmulatorDBMan g_EmulatorDBMan;

PlayerJoinProbe::Directory& PlayerJoinProbe::Runtime()
{
	static Directory directory;
	return directory;
}


GLAgentServer& GLAgentServer::GetInstance()
{
	static GLAgentServer Instance;
	return Instance;
}

GLAgentServer::GLAgentServer(void) :
	m_pMsgServer(NULL),
	m_pConsoleMsg(NULL),
	m_pDBMan(NULL),

	m_dwMaxClient(0),
	m_PCArray(NULL),

	m_fPERIOD_TIMER(0),
	m_dwFIELDSVR_NUM(0)
{

	m_WorkEvent.Init();
	m_sEventState.Init();

	for ( int c=0; c<MAX_CHANNEL_NUMBER; ++c )
	{
		for ( int i=0; i<FIELDSERVER_MAX; ++i )		m_bFIELDSVR[c][i] = false;
	}

	/////////////////////////////////////////////////////////////////////////////
	// LG-7 GlobalRanking	
	m_vecTopKill.clear();
	
	/*re-coded LG-7 Global Ranking by DevArt22*/
	m_vecTopKillBr.clear();
	m_vecTopKillSw.clear();
	m_vecTopKillAr.clear();
	m_vecTopKillSh.clear();
	m_vecTopKillEx.clear();
	m_vecTopKillSc.clear();
	m_vecTopKillAs.clear();

	/* 7-3-23, pk resurrection - ufdev*/
	m_vecTopResu.clear();

	/* 8-7-23 MMR System - ufdev */
	m_vecTopMMR.clear();

	m_vecTopRich.clear();
	m_vecTopGuild.clear();
	/////////////////////////////////////////////////////////////////////////////

	InitializeCriticalSection(&m_CSPCLock);
}

GLAgentServer::~GLAgentServer(void)
{
	SAFE_DELETE_ARRAY(m_PCArray);

	DeleteCriticalSection(&m_CSPCLock);
}

DWORD GLAgentServer::GetFieldServer ( SNATIVEID &sMapID )
{
	SMAPNODE* pMapNode = m_sMapList.FindMapNode ( sMapID );
	if ( !pMapNode )	return FIELDSERVER_MAX;

	return pMapNode->dwFieldSID;
}

PGLCHARAG GLAgentServer::GetChar ( const char* szName )
{
	CHAR_MAP_ITER name_iter = m_PCNameMap.find(szName);
	if ( name_iter == m_PCNameMap.end() )	return NULL;

	return (*name_iter).second;
}

// *****************************************************
// Desc: �������� ����� �������� PGLCHARAG ��ȯ
// *****************************************************
PGLCHARAG GLAgentServer::GetCharUA ( const char* szUAccount )
{
	CHAR_MAP_ITER name_iter = m_UAccountMap.find(szUAccount);
	if ( name_iter == m_UAccountMap.end() )	return NULL;

	return (*name_iter).second;
}

HRESULT GLAgentServer::Create ( DWORD dwMaxClient, DxMsgServer *pMsgServer, DxConsoleMsg *pConsoleMsg, GLDBMan *pDBMan, char* szMapList, F_SERVER_INFO* pFieldInfo )
{
	HRESULT hr;
	GASSERT(pMsgServer);
	GASSERT(pConsoleMsg);
	GASSERT(pDBMan);

	m_PresetTime = CTime::GetCurrentTime();
	    

	F_SERVER_INFO _sFIELDServer[FIELDSERVER_MAX];
	if ( !pFieldInfo )	pFieldInfo = _sFIELDServer;

	m_dwMaxClient = dwMaxClient;
	m_pMsgServer = pMsgServer;
	m_pConsoleMsg = pConsoleMsg;
	m_pDBMan = pDBMan;

	if ( !m_pDBMan )	m_pDBMan = &g_EmulatorDBMan;

	SAFE_DELETE_ARRAY(m_PCArray);
	m_PCArray = new PGLCHARAG[m_dwMaxClient];
	SecureZeroMemory ( m_PCArray, sizeof(PGLCHARAG)*m_dwMaxClient );

	if ( !szMapList )
	{
		hr = m_sMapList.LoadMapsListFile ( "mapslist.mst", pFieldInfo, FIELDSERVER_MAX );
		if ( FAILED(hr) )	return E_FAIL;
	}
	else
	{
		hr = m_sMapList.LoadMapsListFile ( szMapList, pFieldInfo, FIELDSERVER_MAX );
		if ( FAILED(hr) )	return E_FAIL;
	}
	
	GLITEMLMT::GetInstance().SetDBMan ( pDBMan );
	GLITEMLMT::GetInstance().SetServer ( pMsgServer, UINT_MAX );
	GLITEMLMT::GetInstance().ReadMaxKey ();

	// Reserve a bounded Gaea ID range for clientless Field AI.
	DWORD dwAIReserve = GetServerAIReserveCount ( m_dwMaxClient );
	for ( DWORD i=0; i+dwAIReserve<m_dwMaxClient; ++i )	m_FreePCGIDs.push_back ( i );
	SecureZeroMemory ( m_pLandMan, sizeof(GLAGLandMan*)*MAXLANDMID*MAXLANDSID );

	GLMapList::FIELDMAP map_list = m_sMapList.GetMapList();
	GLMapList::FIELDMAP_ITER iter = map_list.begin ();
	GLMapList::FIELDMAP_ITER iter_end = map_list.end ();
	for ( ; iter!=iter_end; ++iter )
	{
		const SMAPNODE *pMapNode = &(*iter).second;

		//	Note : LandMan ������ �ʱ�ȭ.
		//
		GLAGLandMan *pNewLandMan = new GLAGLandMan;
		pNewLandMan->SetMapID ( pMapNode->sNativeID, pMapNode->bPeaceZone!=FALSE, pMapNode->bPKZone==TRUE );

		BOOL bOk = pNewLandMan->LoadFile ( pMapNode->strFile.c_str() );
		if ( !bOk )
		{
			CString strTemp = pMapNode->strFile.c_str();
			strTemp += " File Load Fail.";
			MessageBox ( NULL, strTemp, "ERROR", MB_OK );

			SAFE_DELETE(pNewLandMan);
			continue;
		}

		InsertMap ( pNewLandMan );
	}


	m_cPartyMan.Create ( m_dwMaxClient );

	//	Note : �ɸ��� �ʱ� ���� �� �� �ʱ� ���� Gate�� ���������� �����ϴ��� ����.
	//
	for ( WORD i=0; i<GLCONST_CHAR::wSCHOOLNUM; ++i )
	{
		SNATIVEID nidSTARTMAP = GLCONST_CHAR::nidSTARTMAP[i];
		DWORD dwSTARTGATE = GLCONST_CHAR::dwSTARTGATE[i];

		GLAGLandMan* pLandMan = GetByMapID ( nidSTARTMAP );
		if ( !pLandMan )
		{
			//std::strstream strStream;
			//strStream << "Charactor Start Map Error." << std::endl;
			//strStream << "'mapslist.mst' [" << nidSTARTMAP.wMainID << "," << nidSTARTMAP.wSubID << "]";
			//strStream << " MapID ( ID:[M,S] ) not found." << std::ends;

			TCHAR szTemp[128] = {0};
			_snprintf( szTemp, 128, "Charactor Start Map Error.\n"
									"'mapslist.mst' [%u,%u] MapID ( ID:[M,S] ) not found.",
									nidSTARTMAP.wMainID,
									nidSTARTMAP.wSubID );

			MessageBox ( NULL, szTemp, "ERROR", MB_OK|MB_ICONEXCLAMATION );

			//strStream.freeze( false );	// Note : std::strstream�� freeze. �� �ϸ� Leak �߻�.
			continue;
		}

		DxLandGateMan* pGateMan = pLandMan->GetLandGateMan ();
		PDXLANDGATE pGate = pGateMan->FindLandGate ( dwSTARTGATE );
		if ( !pGate )
		{
			//std::strstream strStream;
			//strStream << "Charactor Start Map GATE not found." << std::endl;
			//strStream << pLandMan->GetFileName() << " map "  << dwSTARTGATE;
			//strStream << " GATEID must check." << std::ends;

			TCHAR szTemp[128] = {0};
			_snprintf( szTemp, 128, "Charactor Start Map GATE not found.\n"
									"%s map %u GATEID must check.",
									pLandMan->GetFileName(),
									dwSTARTGATE );

			MessageBox ( NULL, szTemp, "ERROR", MB_OK );

			//strStream.freeze( false );	// Note : std::strstream�� freeze. �� �ϸ� Leak �߻�.
			continue;
		}
	}

	//	Note : �ʵ� ���� ��ȿ�� �˻�.
	//
	m_dwFIELDSVR_NUM = 0;

	for ( int c=0; c<MAX_CHANNEL_NUMBER; ++c )
	{
		for ( int i=0; i<FIELDSERVER_MAX; ++i )		m_bFIELDSVR[c][i] = false;
	}
	
	for ( int c=0; c<MAX_CHANNEL_NUMBER; ++c )
	{
		for ( int i=0; i<FIELDSERVER_MAX; ++i )
		{
			if ( pFieldInfo[c*MAX_CHANNEL_NUMBER+i].IsValid() )
			{
				++m_dwFIELDSVR_NUM;
				m_bFIELDSVR[c][i] = true;
			}
		}
	}

	//	Note : Ŭ���� ������ db���� �о�´�.
	//
	m_cClubMan.LoadFromDB ( pDBMan, false );

	VECGUID_DB vecGuidDb;
	m_pDBMan->GetClubRegion ( vecGuidDb );
	GLGuidanceAgentMan::GetInstance().SetState ( vecGuidDb );
	GLGuidanceAgentMan::GetInstance().SetMapState();
	GLClubDeathMatchAgentMan::GetInstance().SetMapState();

	/*pvp tyranny, Juver, 2017/08/24 */
	GLPVPTyrannyAgent::GetInstance().SetMapState();
	GLMonsterHuntAgent::GetInstance().SetMapState();

	/*school wars, Juver, 2018/01/19 */
	GLPVPSchoolWarsAgent::GetInstance().SetMapState();

	/*pvp capture the flag, Juver, 2018/01/24 */
	GLPVPCaptureTheFlagAgent::GetInstance().SetMapState();

	/*ufdev emperium 22-07-69*/
	GLPVPEmperiumAgent::GetInstance().SetMapState();

	/////////////////////////////////////////////////////////////////////////////
	// LG-7 FreePK
	// �̺�Ʈ�� ���������� ���
	//m_cFreePK.RESET();
	/////////////////////////////////////////////////////////////////////////////

	// ���� ����� �̺�Ʈ�� �ʱ�ȭ
	m_WorkEvent.Init();

	/////////////////////////////////////////////////////////////////////////////
	// LG-7 GlobalRanking
	m_vecTopKill.clear();
	m_pDBMan->GetTopKill( m_vecTopKill );
	
		/*re-coded LG-7 Global Ranking by DevArt22*/
	m_vecTopKillBr.clear();
	m_pDBMan->GetTopKillBr( m_vecTopKillBr );
	
		/*re-coded LG-7 Global Ranking by DevArt22*/
	m_vecTopKillSw.clear();
	m_pDBMan->GetTopKillSw( m_vecTopKillSw );
	
		/*re-coded LG-7 Global Ranking by DevArt22*/
	m_vecTopKillAr.clear();
	m_pDBMan->GetTopKillAr( m_vecTopKillAr );
	
		/*re-coded LG-7 Global Ranking by DevArt22*/
	m_vecTopKillSh.clear();
	m_pDBMan->GetTopKillSh( m_vecTopKillSh );
	
		/*re-coded LG-7 Global Ranking by DevArt22*/
	m_vecTopKillEx.clear();
	m_pDBMan->GetTopKillEx( m_vecTopKillEx );
	
		/*re-coded LG-7 Global Ranking by DevArt22*/
	m_vecTopKillSc.clear();
	m_pDBMan->GetTopKillSc( m_vecTopKillSc );
	
		/*re-coded LG-7 Global Ranking by DevArt22*/
	m_vecTopKillAs.clear();
	m_pDBMan->GetTopKillAs( m_vecTopKillAs );

		/* 7-3-23, pk resurrection - ufdev*/
	m_vecTopResu.clear();
	m_pDBMan->GetTopResu( m_vecTopResu );

	/* 8-7-23 MMR System - ufdev */
	m_vecTopMMR.clear();
	m_pDBMan->GetTopMMR( m_vecTopMMR );

	m_vecTopRich.clear();
	m_pDBMan->GetTopRich( m_vecTopRich );
	
	m_vecTopGuild.clear();
	m_pDBMan->GetTopGuild( m_vecTopGuild );
	/////////////////////////////////////////////////////////////////////////////


	return S_OK;
}


HRESULT GLAgentServer::CreateInstantMap( SNATIVEID sDestMapID, SNATIVEID sInstantMapID, DWORD dwGaeaID, DWORD dwPartyID )
{
	GLAGLandMan	*pSrcLandMan = new GLAGLandMan;
	SMAPNODE	*pMapNode	  = m_sMapList.FindMapNode ( sDestMapID );
	GLAGLandMan *pDestLandMan = GetByMapID ( sDestMapID );

	if ( !pMapNode ) return E_FAIL;
	if( !pDestLandMan ) return E_FAIL;

	SMAPNODE smap_node;
	smap_node = *pMapNode;
	smap_node.sLEVEL_REQUIRE  = pMapNode->sLEVEL_REQUIRE;
	smap_node.sLEVEL_ETC_FUNC = pMapNode->sLEVEL_ETC_FUNC;
	smap_node.sNativeID = sInstantMapID;
	BOOL bInsert = m_sMapList.InsertMapList( smap_node );

	if ( bInsert )
	{
		m_vecInstantMapId.push_back( sInstantMapID.dwID );

		pSrcLandMan->SetMapID ( sInstantMapID, pMapNode->bPeaceZone!=FALSE, pMapNode->bPKZone==TRUE );
		pSrcLandMan->SetInstantMap ( TRUE, dwGaeaID, dwPartyID );
		*pSrcLandMan = *pDestLandMan;

		InsertMap ( pSrcLandMan );
		CDebugSet::ToFileWithTime( "instancemap.txt", "[INFO AGENT]InstanceMap insert to mapslist[%d~%d]", 
			sInstantMapID.wMainID, sInstantMapID.wSubID );
	}
	else
	{
		CDebugSet::ToFileWithTime( "instancemap.txt", "[INFO AGENT]InstanceMap insert to mapslist failed[%d~%d]", 
			sInstantMapID.wMainID, sInstantMapID.wSubID );
		return E_FAIL;
	}

	return S_OK;

}

HRESULT GLAgentServer::InsertMap ( GLAGLandMan* pNewLandMan )
{
	const SNATIVEID &sMapID = pNewLandMan->GetMapID ();

	GASSERT(sMapID.wMainID<MAXLANDMID);
	GASSERT(sMapID.wSubID<MAXLANDSID);

	SAFE_DELETE ( m_pLandMan[sMapID.wMainID][sMapID.wSubID] );

	m_pLandMan[sMapID.wMainID][sMapID.wSubID] = pNewLandMan;

	return S_OK;
}

HRESULT GLAgentServer::CleanUp ()
{
	PlayerJoinProbe::Runtime().Clear();
	m_FreePCGIDs.clear ();
	m_sMapList.CleanUp ();



	for ( WORD i=0; i<MAXLANDMID; ++i )
	for ( WORD j=0; j<MAXLANDSID; ++j )
	{
		SAFE_DELETE ( m_pLandMan[i][j] );
	}

	
	

	return S_OK;
}

PGLCHARAG GLAgentServer::CreatePC ( GLCHARAG_DATA *pchar_data, DWORD dwClientID, int nChannel, int dwThaiCCafeClass, SChinaTime chinaTime, int nMyCCafeClass )
{
	HRESULT hr = S_OK;
	if ( !pchar_data )	return NULL;

	PGLCHARAG pPChar = NULL;
	CHAR_MAP_ITER name_iter;
	CLIENTMAP_ITER client_iter;
	CLIENTMAP_ITER usernum_iter;
	GLMSG::SNETPC_FIELDSVR_CHARCHK NetMsg;	
	PlayerJoinProbe::Identity probeOwner;

	//	Note : ���� IP�� �̹� ���ӵǾ� �ִ��� �˻��մϴ�.
	//name_iter = m_PCIpMap.find(pchar_data->m_szIp);
	//if ( name_iter != m_PCIpMap.end() )
	//{
	//	PGLCHARAG pChar = (*name_iter).second;

	//	//	�����ڿ��� DropOut �޽����� �����ϴ�.
	//	GLMSG::SNET_DROP_OUT_FORCED NetMsgForced;
	//	NetMsgForced.dwCharID = pChar->m_dwCharID;
	//	NetMsgForced.emForced = EMDROPOUT_REQLOGIN;
	//	SENDTOCLIENT ( dwClientID, &NetMsgForced );

	//	//	��� �ʵ忡 ���� ���� �޼���.
	//	SENDTOALLCHANNEL ( &NetMsgForced );

	//	//	���� �����ڿ��� DropOut �޽����� �����ϴ�.
	//	SENDTOCLIENT ( pChar->m_dwClientID, &NetMsgForced );

	//	//	���� �����ڸ� DropOut ��ŵ�ϴ�.
	//	DropOutPC ( pChar->m_dwGaeaID );

	//	m_pConsoleMsg->Write( _T("ERROR:m_PCIpMap failed") );

	//	return NULL;
	//}

	//	Note : ���� ĳ���Ͱ� �̹� ���ӵǾ� �ִ��� �˻��մϴ�.
	name_iter = m_PCNameMap.find(pchar_data->m_szName);
	if ( name_iter != m_PCNameMap.end() )
	{
		PGLCHARAG pChar = (*name_iter).second;

		//	�����ڿ��� DropOut �޽����� �����ϴ�.
		GLMSG::SNET_DROP_OUT_FORCED NetMsgForced;
		NetMsgForced.dwCharID = pChar->m_dwCharID;
		NetMsgForced.emForced = EMDROPOUT_REQLOGIN;
		SENDTOCLIENT ( dwClientID, &NetMsgForced );
		
		//	��� �ʵ忡 ���� ���� �޼���.
		SENDTOALLCHANNEL ( &NetMsgForced );

		//	���� �����ڿ��� DropOut �޽����� �����ϴ�.
		SENDTOCLIENT ( pChar->m_dwClientID, &NetMsgForced );

		//	���� �����ڸ� DropOut ��ŵ�ϴ�.
		GLMonsterHuntAgent::GetInstance().RequestDuplicateLogin( pChar->m_dwCharID );
		DropOutPC ( pChar->m_dwGaeaID );
		m_pConsoleMsg->Write( _T("ERROR:m_PCNameMap failed") );

		return NULL;
	}



	name_iter = m_UAccountMap.find(pchar_data->m_szUserName);
	if ( name_iter != m_UAccountMap.end() )
	{
		PGLCHARAG pChar = (*name_iter).second;

		//	�����ڿ��� DropOut �޽����� �����ϴ�.
		GLMSG::SNET_DROP_OUT_FORCED NetMsgForced;
		NetMsgForced.dwCharID = pChar->m_dwCharID;
		NetMsgForced.emForced = EMDROPOUT_REQLOGIN;
		SENDTOCLIENT ( dwClientID, &NetMsgForced );

		//	��� �ʵ忡 ���� ���� �޼���.
		SENDTOALLCHANNEL ( &NetMsgForced );

		//	���� �����ڸ� DropOut ��ŵ�ϴ�.
		GLMonsterHuntAgent::GetInstance().RequestDuplicateLogin( pChar->m_dwCharID );
		DropOutPC ( pChar->m_dwGaeaID );

		//	���� �����ڿ��� DropOut �޽����� �����ϴ�.
		SENDTOCLIENT ( pChar->m_dwClientID, &NetMsgForced );

		m_pConsoleMsg->Write( _T("ERROR:m_UAccountMap failed") );

		return NULL;
	}

	usernum_iter = m_UserNumberMap.find(pchar_data->m_dwUserID);
	if ( usernum_iter != m_UserNumberMap.end() )
	{
		PGLCHARAG pChar = GetChar((*usernum_iter).second);

		//	�����ڿ��� DropOut �޽����� �����ϴ�.
		GLMSG::SNET_DROP_OUT_FORCED NetMsgForced;
		NetMsgForced.dwCharID = pChar->m_dwCharID;
		NetMsgForced.emForced = EMDROPOUT_REQLOGIN;
		SENDTOCLIENT ( dwClientID, &NetMsgForced );

		//	��� �ʵ忡 ���� ���� �޼���.
		SENDTOALLCHANNEL ( &NetMsgForced );

		//	���� �����ڿ��� DropOut �޽����� �����ϴ�.
		SENDTOCLIENT ( pChar->m_dwClientID, &NetMsgForced );

		//	���� �����ڸ� DropOut ��ŵ�ϴ�.
		GLMonsterHuntAgent::GetInstance().RequestDuplicateLogin( pChar->m_dwCharID );
		DropOutPC ( pChar->m_dwGaeaID );


		m_pConsoleMsg->Write( _T("ERROR:m_UserNumberMap failed") );

		return NULL;
	}


	client_iter = m_PCClientIDMAP.find(dwClientID);
	if ( client_iter != m_PCClientIDMAP.end() )
	{
		//	�����ڿ��� DropOut �޽����� �����ϴ�.
		GLMSG::SNET_DROP_OUT_FORCED NetMsgForced;
		NetMsgForced.emForced = EMDROPOUT_REQLOGIN;
		SENDTOCLIENT ( dwClientID, &NetMsgForced );

		//	���� �����ڸ� DropOut ��ŵ�ϴ�.
		DWORD dwGaeaID = (*client_iter).second;
		PGLCHARAG pDuplicateChar = GetChar( dwGaeaID );
		if ( pDuplicateChar ) GLMonsterHuntAgent::GetInstance().RequestDuplicateLogin( pDuplicateChar->m_dwCharID );
		DropOutPC ( dwGaeaID );

		m_pConsoleMsg->Write( _T("ERROR:m_PCClientIDMAP failed") );

		return NULL;
	}

	//	Note �ɸ��� ���̾� ID ����.
	//
	if ( m_FreePCGIDs.empty() )		goto _ERROR;
	DWORD dwGaeaID = m_FreePCGIDs.front();
	m_FreePCGIDs.pop_front ();

	//	Note : ĳ���� �ʱ�ȭ.
	//
	pPChar = new GLCharAG;

	pPChar->m_dwClientID = dwClientID;
	pPChar->m_nChannel = nChannel;
	pPChar->m_dwGaeaID = dwGaeaID;
	strcpy( pPChar->m_szIp, pchar_data->m_szIp );

	// �±� ���̹� ī�� ���
	pPChar->m_dwThaiCCafeClass	= dwThaiCCafeClass;
	// �����̽þ� PC�� �̺�Ʈ ���
	pPChar->m_nMyCCafeClass		= nMyCCafeClass;

	// �߱� �ð�
	pPChar->m_sChinaTime       = chinaTime;
	// �̺�Ʈ �ð� //** Add EventTime
	pPChar->m_sEventTime.loginTime		 = chinaTime.loginTime;
	pPChar->m_sEventTime.currentGameTime = 0;
	// ��Ʈ�� Ž�� ���� �ý��� �ð�
	pPChar->m_sVietnamSystem			 = pchar_data->m_sVietnamSystem;
	// ���� �������� �������� �ƴ���
	pPChar->m_bTracingUser				 = pchar_data->m_bTracingUser;
	// �α��� �ð�
	pPChar->m_tLoginTime				 = CTime::GetCurrentTime().GetTime();

	//	Note : ĳ���� ���.
	//
	hr = pPChar->CreateChar ( pchar_data );
	if ( FAILED(hr) )
	{
		DEBUGMSG_WRITE ( "pPChar->CreateChar () ȣ���� ������ ���Ͽ� ĳ���� ������ �����Ͽ����ϴ�. [%s]", pchar_data->m_szName );
		goto _ERROR;
	}

	//	Note : ���̾� Array�� ���.
	//
	m_PCArray[pPChar->m_dwGaeaID] = pPChar;
	
	//	Note : Ȱ�� ����Ʈ�� ���.
	//
	pPChar->m_pPCNode = m_PCList.ADDTAIL ( pPChar );

	//	Note : PC NAME map �� ���.
	GASSERT ( m_PCNameMap.find(pPChar->m_szName)==m_PCNameMap.end() );
	m_PCNameMap [ std::string(pPChar->m_szName) ] = pPChar;

	//	Note : UserAcount map �� ���.
	GASSERT ( m_UAccountMap.find(pPChar->m_szUserName)==m_UAccountMap.end() );
	m_UAccountMap [ std::string(pPChar->m_szUserName) ] = pPChar;

	//	Note : PC Client map �� ���.
	GASSERT ( m_PCClientIDMAP.find(pPChar->m_dwClientID)==m_PCClientIDMAP.end() );
	m_PCClientIDMAP[pPChar->m_dwClientID] = pPChar->m_dwGaeaID;

	//	Note : PC IP map �� ���.
//	GASSERT ( m_PCIpMap.find(pPChar->m_szIp)==m_PCIpMap.end() );
//	m_PCIpMap[ std::string(pPChar->m_szIp) ] = pPChar;

	//	Note : USER Number map �� ���.
	GASSERT ( m_UserNumberMap.find(pPChar->m_dwUserID)==m_UserNumberMap.end() );
	m_UserNumberMap[pPChar->m_dwUserID] = pPChar->m_dwGaeaID;

	//	Note : CID map �� ���.
	GASSERT ( m_mapCharID.find(pPChar->m_dwCharID)==m_mapCharID.end() );
	m_mapCharID[pPChar->m_dwCharID] = pPChar->m_dwGaeaID;

	//	Note : LAND ����Ʈ���� ����.
	GLAGLandMan* pNEW_LAND = GLAgentServer::GetInstance().GetByMapID ( pPChar->m_sCurMapID );
	if ( pNEW_LAND )	pNEW_LAND->DropPC ( pPChar->m_dwGaeaID );

	//	Note : �ɸ��� �ʵ� ������ ���� ���� �޼���.
	//
	NetMsg.dwClientID = pPChar->m_dwClientID;
	NetMsg.dwGaeaID = pPChar->m_dwGaeaID;

	NetMsg.dwUserID = pPChar->m_dwUserID;
	NetMsg.dwCharID = pPChar->m_dwCharID;
	StringCchCopy ( NetMsg.szName, CHAR_SZNAME, pPChar->m_szName );
	probeOwner.user = pPChar->m_dwUserID;
	probeOwner.character = pPChar->m_dwCharID;
	probeOwner.client = pPChar->m_dwClientID;
	probeOwner.actor = pPChar->m_dwGaeaID;
	probeOwner.name = pPChar->m_szName;
	if (!PlayerJoinProbe::Runtime().Begin(probeOwner, &m_bFIELDSVR[0][0], NetMsg.qwProbeToken))
	{
		DropOutPC(pPChar->m_dwGaeaID);
		pPChar = NULL;
		goto _ERROR;
	}
	SENDTOALLCHANNEL ( (NET_MSG_GENERIC*) &NetMsg );

	return pPChar;	//	�ɸ��� ���� ����.

_ERROR:
	SAFE_DELETE(pPChar);

	//	���� �õ��ڿ���  �޽����� �����ϴ�.
	GLMSG::SNETLOBBY_CHARJOIN_FB NetMsgFB;
	NetMsgFB.emCharJoinFB = EMCJOIN_FB_ERROR;
	SENDTOCLIENT ( dwClientID, &NetMsgFB );

	m_pConsoleMsg->Write( _T("ERROR:SNETLOBBY_CHARJOIN_FB failed") );

	return NULL;	//	�ɸ��� ���� ����.
}

PGLCHARAG GLAgentServer::CreateRanLifePC ( GLCHARAG_DATA *pchar_data,
	DWORD dwVirtualClientID, int nChannel, DWORD dwReservedGaeaID )
{
	if ( !pchar_data || pchar_data->m_dwCharID == 0 || !pchar_data->m_szName[0] ||
		 !pchar_data->m_szUserName[0] || m_PCArray == NULL ) return NULL;

	DWORD dwExpectedGaeaID = (DWORD)-1;
	if ( !GetRanLifeReservedGaeaID(m_dwMaxClient, pchar_data->m_dwUserID,
		 dwExpectedGaeaID) || dwExpectedGaeaID != dwReservedGaeaID ||
		 GetChar(dwReservedGaeaID) ||
		 m_PCNameMap.find(pchar_data->m_szName) != m_PCNameMap.end() ||
		 m_UAccountMap.find(pchar_data->m_szUserName) != m_UAccountMap.end() ||
		 m_PCClientIDMAP.find(dwVirtualClientID) != m_PCClientIDMAP.end() ||
		 m_UserNumberMap.find(pchar_data->m_dwUserID) != m_UserNumberMap.end() ||
		 m_mapCharID.find(pchar_data->m_dwCharID) != m_mapCharID.end() )
		return NULL;

	SNATIVEID sMapID = pchar_data->m_sSaveMapID;
	GLAGLandMan* pLand = GetByMapID ( sMapID );
	if ( !pLand )
	{
		sMapID = pchar_data->m_sStartMapID;
		pLand = GetByMapID ( sMapID );
	}
	if ( !pLand ) return NULL;

	PGLCHARAG pPChar = new GLCharAG;
	if ( !pPChar ) return NULL;
	pPChar->m_dwClientID = dwVirtualClientID;
	pPChar->m_nChannel = nChannel;
	pPChar->m_dwGaeaID = dwReservedGaeaID;
	pPChar->m_tLoginTime = CTime::GetCurrentTime().GetTime();
	if ( FAILED(pPChar->CreateChar(pchar_data)) )
	{
		SAFE_DELETE ( pPChar );
		return NULL;
	}
	pPChar->m_sCurMapID = sMapID;
	pPChar->m_dwCurFieldSvr = GetFieldServer ( sMapID );

	m_PCArray[dwReservedGaeaID] = pPChar;
	pPChar->m_pPCNode = m_PCList.ADDTAIL ( pPChar );
	m_PCNameMap[std::string(pPChar->m_szName)] = pPChar;
	m_UAccountMap[std::string(pPChar->m_szUserName)] = pPChar;
	m_PCClientIDMAP[pPChar->m_dwClientID] = pPChar->m_dwGaeaID;
	m_UserNumberMap[pPChar->m_dwUserID] = pPChar->m_dwGaeaID;
	m_mapCharID[pPChar->m_dwCharID] = pPChar->m_dwGaeaID;
	if ( !pLand->DropPC(pPChar->m_dwGaeaID) )
	{
		DropOutPC ( pPChar->m_dwGaeaID );
		return NULL;
	}
	return pPChar;
}

BOOL GLAgentServer::PrepareMonsterHuntRoom( SNATIVEID sBaseMapID, DWORD dwLeaderGaeaID,
	DWORD dwPartyID, SNATIVEID& sRoomMapID )
{
	PGLCHARAG pLeader=GetChar(dwLeaderGaeaID);
	if (!pLeader) return FALSE;
	if (!GLMonsterHuntAgent::GetInstance().IsEnabled()) return FALSE;
	sRoomMapID = NATIVEID_NULL();
	SMAPNODE* pMapNode = m_sMapList.FindMapNode( sBaseMapID );
	if ( !pMapNode )
	{
		CDebugSet::ToFileWithTime( "_monsterhunt.txt",
			"Prepare room failed: map node not found map:%u,%u", sBaseMapID.wMainID, sBaseMapID.wSubID );
		return FALSE;
	}
	if ( !pMapNode->bInstantMap )
	{
		CDebugSet::ToFileWithTime( "_monsterhunt.txt",
			"Prepare room failed: map is not Instant Map map:%u,%u", sBaseMapID.wMainID, sBaseMapID.wSubID );
		return FALSE;
	}
	sRoomMapID.wMainID = sBaseMapID.wMainID;
	sRoomMapID.wSubID = m_sInsertInstantMapId.InsertInduMapID();
	if ( sRoomMapID.wSubID == SNATIVEID::ID_NULL )
	{
		CDebugSet::ToFileWithTime( "_monsterhunt.txt", "Prepare room failed: no free instance map ID" );
		return FALSE;
	}
	if ( FAILED(CreateInstantMap(sBaseMapID,sRoomMapID,dwLeaderGaeaID,dwPartyID)) )
	{
		m_sInsertInstantMapId.DeleteInstantMapID( sRoomMapID.wSubID );
		sRoomMapID = NATIVEID_NULL();
		CDebugSet::ToFileWithTime( "_monsterhunt.txt",
			"Prepare room failed: CreateInstantMap failed base:%u,%u party:%u",
			sBaseMapID.wMainID, sBaseMapID.wSubID, dwPartyID );
		return FALSE;
	}
	GLAGLandMan* pRoomLand = GetByMapID( sRoomMapID );
	if(pRoomLand) pRoomLand->m_nDungeonChannel=pLeader->m_nChannel;
	if ( pRoomLand ) pRoomLand->m_bMonsterHuntMap = true;

	/* Create the physical room on the Field that owns the base map before a
	   player is recalled from another Field. */
	GLMSG::SNETREQ_CREATE_INSTANT_MAP_FLD prep;
	prep.dwGaeaID=dwLeaderGaeaID;
	prep.dwGateID=0;
	prep.sInstantMapID=sRoomMapID;
	prep.sBaseMapID=sBaseMapID;
	prep.bCreate=true;
	prep.bMonsterHuntDirect=true;
	SENDTOFIELDSVR(pLeader->m_nChannel,GetFieldServer(sBaseMapID),&prep);
	CDebugSet::ToFileWithTime("_monsterhunt.txt",
		"Target Field prepare sent map:%u,%u field:%u",
		sRoomMapID.wMainID,sRoomMapID.wSubID,GetFieldServer(sBaseMapID));
	return TRUE;
}

BOOL GLAgentServer::EnterMonsterHuntRoom( DWORD dwGaeaID, SNATIVEID sBaseMapID,
	SNATIVEID sRoomMapID, WORD wEntryGate, BOOL bCreate )
{
	if (!GLMonsterHuntAgent::GetInstance().IsEnabled()) return FALSE;
	PGLCHARAG pChar = GetChar( dwGaeaID );
	if ( !pChar || !GetByMapID(sRoomMapID) )
	{
		CDebugSet::ToFileWithTime("_monsterhunt.txt","Enter room rejected gaea:%u char-found:%d room:%u,%u room-found:%d",
			dwGaeaID,pChar!=NULL,sRoomMapID.wMainID,sRoomMapID.wSubID,GetByMapID(sRoomMapID)!=NULL);
		return FALSE;
	}
	DWORD dwTargetField=GetFieldServer(sBaseMapID);
	if ( pChar->m_dwCurFieldSvr != dwTargetField )
	{
		/* The destination instance already exists on the Field that owns the
		   base map.  Route the player through the normal cross-Field recall. */
		GLAGLandMan* pRoomLand=GetByMapID(sRoomMapID);
		DxLandGateMan* pGateMan=pRoomLand?pRoomLand->GetLandGateMan():NULL;
		PDXLANDGATE pGate=pGateMan?pGateMan->FindLandGate(wEntryGate):NULL;
		if ( !pGate )
		{
			CDebugSet::ToFileWithTime("_monsterhunt.txt",
				"Cross-field enter rejected char:%u source:%u target:%u room:%u,%u gate:%u",
				pChar->m_dwCharID,pChar->m_dwCurFieldSvr,dwTargetField,
				sRoomMapID.wMainID,sRoomMapID.wSubID,wEntryGate);
			return FALSE;
		}
		GLMSG::SNETPC_MONSTER_HUNT_MAP_MOVE msgMove;
		msgMove.dwCharID=pChar->m_dwCharID;
		msgMove.nidMAP=sRoomMapID;
		msgMove.vPos=pGate->GetGenPos(DxLandGate::GEN_RENDUM);
		SENDTOFIELDSVR(pChar->m_nChannel,pChar->m_dwCurFieldSvr,&msgMove);
		CDebugSet::ToFileWithTime("_monsterhunt.txt",
			"Cross-field enter sent char:%u source:%u target:%u room:%u,%u create:%d",
			pChar->m_dwCharID,pChar->m_dwCurFieldSvr,dwTargetField,
				sRoomMapID.wMainID,sRoomMapID.wSubID,bCreate);
		return TRUE;
	}
	GLMSG::SNETREQ_CREATE_INSTANT_MAP_FLD msg;
	msg.dwGaeaID = dwGaeaID;
	msg.dwGateID = wEntryGate;
	msg.sInstantMapID = sRoomMapID;
	msg.sBaseMapID = sBaseMapID;
	msg.bCreate = false;
	msg.bMonsterHuntDirect = true;
	SENDTOFIELDSVR( pChar->m_nChannel, pChar->m_dwCurFieldSvr, &msg );
	return TRUE;
}

void GLAgentServer::DestroyMonsterHuntRoom( SNATIVEID sRoomMapID )
{
	GLAGLandMan* room=GetByMapID(sRoomMapID);
	if (!room || !room->IsInstantMap() || room->m_bDungeonClosing) return;
	room->m_bDungeonClosing=true;
	GLMSG::SNETREQ_CREATE_INSTANT_MAP_DEL close; close.sInstantMapID=sRoomMapID;
	// Exactly one ordered TCP request: keep Agent SID allocated until Field ACK.
	SENDTOFIELDSVR(room->m_nDungeonChannel,GetFieldServer(sRoomMapID),&close);
	CDebugSet::ToFileWithTime("_dungeon_release.txt","Close requested map:%u,%u channel:%d; SID retained until Field deletion",sRoomMapID.wMainID,sRoomMapID.wSubID,room->m_nDungeonChannel);
}


BOOL GLAgentServer::PrepareAbyssInvasionRoom( SNATIVEID sBaseMapID, DWORD dwLeaderGaeaID,
	DWORD dwPartyID, SNATIVEID& sRoomMapID )
{
	PGLCHARAG pLeader=GetChar(dwLeaderGaeaID);
	if (!pLeader) return FALSE;
	if (!GLAbyssInvasionAgent::GetInstance().IsEnabled()) return FALSE;
	sRoomMapID=NATIVEID_NULL();
	SMAPNODE* pMapNode=m_sMapList.FindMapNode(sBaseMapID);
	if ( !pMapNode || !pMapNode->bInstantMap )
	{
		CDebugSet::ToFileWithTime("_abyssinvasion.txt","Prepare room failed map:%u,%u node:%d instant:%d",
			sBaseMapID.wMainID,sBaseMapID.wSubID,pMapNode!=NULL,pMapNode?pMapNode->bInstantMap:FALSE);
		return FALSE;
	}
	sRoomMapID.wMainID=sBaseMapID.wMainID;
	sRoomMapID.wSubID=m_sInsertInstantMapId.InsertInduMapID();
	if ( sRoomMapID.wSubID==SNATIVEID::ID_NULL ) return FALSE;
	if ( CreateInstantMap(sBaseMapID,sRoomMapID,dwLeaderGaeaID,dwPartyID)<0 )
	{
		m_sInsertInstantMapId.DeleteInstantMapID(sRoomMapID.wSubID);
		sRoomMapID=NATIVEID_NULL();
		return FALSE;
	}
	GLAGLandMan* pRoomLand=GetByMapID(sRoomMapID);
	if(pRoomLand) pRoomLand->m_nDungeonChannel=pLeader->m_nChannel;
	if ( pRoomLand ) pRoomLand->m_bAbyssInvasionMap=true;

	GLMSG::SNETREQ_CREATE_INSTANT_MAP_FLD prep;
	prep.dwGaeaID=dwLeaderGaeaID;
	prep.dwGateID=0;
	prep.sInstantMapID=sRoomMapID;
	prep.sBaseMapID=sBaseMapID;
	prep.bCreate=true;
	prep.bAbyssInvasionDirect=true;
	SENDTOFIELDSVR(pLeader->m_nChannel,GetFieldServer(sBaseMapID),&prep);
	CDebugSet::ToFileWithTime("_abyssinvasion.txt",
		"Target Field prepare sent map:%u,%u field:%u",
		sRoomMapID.wMainID,sRoomMapID.wSubID,GetFieldServer(sBaseMapID));
	CDebugSet::ToFileWithTime("_abyssinvasion.txt","Prepare room ok map:%u,%u party:%u",
		sRoomMapID.wMainID,sRoomMapID.wSubID,dwPartyID);
	return TRUE;
}

BOOL GLAgentServer::EnterAbyssInvasionRoom( DWORD dwGaeaID, SNATIVEID sBaseMapID,
	SNATIVEID sRoomMapID, WORD wEntryGate, BOOL bCreate )
{
	if (!GLAbyssInvasionAgent::GetInstance().IsEnabled()) return FALSE;
	PGLCHARAG pChar=GetChar(dwGaeaID);
	if ( !pChar || !GetByMapID(sRoomMapID) ) return FALSE;
	DWORD dwTargetField=GetFieldServer(sBaseMapID);
	if ( pChar->m_dwCurFieldSvr!=dwTargetField )
	{
		/* The room is already created on the Field that owns the base map.
		   Ask the player's current Field to perform the normal cross-Field
		   recall instead of trying to create the instance on the source Field. */
		GLAGLandMan* pRoomLand=GetByMapID(sRoomMapID);
		DxLandGateMan* pGateMan=pRoomLand?pRoomLand->GetLandGateMan():NULL;
		PDXLANDGATE pGate=pGateMan?pGateMan->FindLandGate(wEntryGate):NULL;
		if ( !pGate )
		{
			CDebugSet::ToFileWithTime("_abyssinvasion.txt",
				"Cross-field enter rejected char:%u source:%u target:%u room:%u,%u gate:%u",
				pChar->m_dwCharID,pChar->m_dwCurFieldSvr,dwTargetField,
				sRoomMapID.wMainID,sRoomMapID.wSubID,wEntryGate);
			return FALSE;
		}
		GLMSG::SNETPC_ABYSS_MAP_MOVE msgMove;
		msgMove.dwCharID=pChar->m_dwCharID;
		msgMove.sMapID=sRoomMapID;
		msgMove.vPos=pGate->GetGenPos(DxLandGate::GEN_RENDUM);
		SENDTOFIELDSVR(pChar->m_nChannel,pChar->m_dwCurFieldSvr,&msgMove);
		CDebugSet::ToFileWithTime("_abyssinvasion.txt",
			"Cross-field enter sent char:%u source:%u target:%u room:%u,%u create:%d",
			pChar->m_dwCharID,pChar->m_dwCurFieldSvr,dwTargetField,
			sRoomMapID.wMainID,sRoomMapID.wSubID,bCreate);
		return TRUE;
	}
	GLMSG::SNETREQ_CREATE_INSTANT_MAP_FLD msg;
	msg.dwGaeaID=dwGaeaID;
	msg.dwGateID=wEntryGate;
	msg.sInstantMapID=sRoomMapID;
	msg.sBaseMapID=sBaseMapID;
	msg.bCreate=false;
	msg.bAbyssInvasionDirect=true;
	SENDTOFIELDSVR(pChar->m_nChannel,pChar->m_dwCurFieldSvr,&msg);
	return TRUE;
}

void GLAgentServer::DestroyAbyssInvasionRoom( SNATIVEID sRoomMapID )
{
	GLAGLandMan* room=GetByMapID(sRoomMapID);
	if (!room || !room->IsInstantMap() || room->m_bDungeonClosing) return;
	room->m_bDungeonClosing=true;
	GLMSG::SNETREQ_CREATE_INSTANT_MAP_DEL close; close.sInstantMapID=sRoomMapID;
	// Exactly one ordered TCP request: keep Agent SID allocated until Field ACK.
	SENDTOFIELDSVR(room->m_nDungeonChannel,GetFieldServer(sRoomMapID),&close);
	CDebugSet::ToFileWithTime("_dungeon_release.txt","Close requested map:%u,%u channel:%d; SID retained until Field deletion",sRoomMapID.wMainID,sRoomMapID.wSubID,room->m_nDungeonChannel);
}


static BOOL PersistDungeonDisconnectExit( PGLCHARAG pChar )
{
	if ( !pChar ) return FALSE;

	SNATIVEID sExitMap(false);
	WORD wExitGate=0;
	const char* szDungeon=NULL;
	GLAGLandMan* current=GLAgentServer::GetInstance().GetByMapID(pChar->m_sCurMapID);

	/* Save only the disconnected character at the safe exit.  Keep the Agent
	   room membership so Rejoin can return to the same live instance without
	   consuming another daily entry. */
	if ( (GLMonsterHuntAgent::GetInstance().IsRoomMember(pChar->m_dwCharID) || (current && current->m_bMonsterHuntMap)) )
	{
		sExitMap=GLMonsterHuntAgent::GetInstance().m_sOutMap;
		wExitGate=GLMonsterHuntAgent::GetInstance().m_wOutGate;
		szDungeon="MonsterHunt";
	}
	else if ( (GLAbyssInvasionAgent::GetInstance().IsRoomMember(pChar->m_dwCharID) || (current && current->m_bAbyssInvasionMap)) )
	{
		sExitMap=GLAbyssInvasionAgent::GetInstance().m_sOutMap;
		wExitGate=GLAbyssInvasionAgent::GetInstance().m_wOutGate;
		szDungeon="AbyssInvasion";
	}
	else return FALSE;

	GLAgentServer& server=GLAgentServer::GetInstance();
	DWORD dwExitField=server.GetFieldServer(sExitMap);
	GLAGLandMan* pExitLand=server.GetByMapID(sExitMap);
	DxLandGateMan* pGateMan=pExitLand?pExitLand->GetLandGateMan():NULL;
	PDXLANDGATE pGate=pGateMan?pGateMan->FindLandGate(wExitGate):NULL;
	if ( dwExitField==FIELDSERVER_MAX || !pGate )
	{
		CDebugSet::ToFileWithTime("_dungeon_disconnect.txt",
			"Disconnect exit failed dungeon:%s char:%u exit:%u,%u gate:%u field:%u land:%d gatefound:%d",
			szDungeon,pChar->m_dwCharID,sExitMap.wMainID,sExitMap.wSubID,wExitGate,
			dwExitField,pExitLand!=NULL,pGate!=NULL);
		return FALSE;
	}

	D3DXVECTOR3 vExit=pGate->GetGenPos(DxLandGate::GEN_RENDUM);
	pChar->m_sStartMapID=sExitMap;
	pChar->m_dwStartGate=wExitGate;
	pChar->m_vStartPos=vExit;
	pChar->m_sSaveMapID=sExitMap;
	pChar->m_vSavePos=vExit;

	CSaveChaPos* pSave=new CSaveChaPos(
		pChar->m_dwClientID,pChar->m_dwCharID,dwExitField,
		sExitMap.dwID,wExitGate,vExit.x,vExit.y,vExit.z,
		sExitMap.dwID,vExit.x,vExit.y,vExit.z,
		sExitMap.dwID,vExit.x,vExit.y,vExit.z);
	GLDBMan* pDB=server.GetDBMan();
	if ( pDB ) pDB->AddJob(pSave); else SAFE_DELETE(pSave);

	CDebugSet::ToFileWithTime("_dungeon_disconnect.txt",
		"Disconnect exit persisted dungeon:%s char:%u exit:%u,%u gate:%u field:%u room-preserved:1",
		szDungeon,pChar->m_dwCharID,sExitMap.wMainID,sExitMap.wSubID,wExitGate,dwExitField);
	return TRUE;
}

HRESULT GLAgentServer::DropOutPC ( DWORD dwGaeaID )
{
	PGLCHARAG pPChar = GetChar(dwGaeaID);
	if ( !pPChar )	return E_FAIL;
	PersistDungeonDisconnectExit(pPChar);
	PlayerJoinProbe::Identity probeOwner;
	probeOwner.user = pPChar->m_dwUserID;
	probeOwner.character = pPChar->m_dwCharID;
	probeOwner.client = pPChar->m_dwClientID;
	probeOwner.actor = pPChar->m_dwGaeaID;
	probeOwner.name = pPChar->m_szName;
	PlayerJoinProbe::Runtime().Remove(probeOwner);

	//	Note : Ȱ�� ����Ʈ���� ����.
	//
	if ( pPChar->m_pPCNode )
		m_PCList.DELNODE ( pPChar->m_pPCNode );

	//	Note : ���̾� ID ��ȯ.
	//
	if ( !IsServerAIReservedGaeaID(m_dwMaxClient, dwGaeaID) )
		m_FreePCGIDs.push_back ( dwGaeaID );
	m_PCArray[dwGaeaID] = NULL;

	//	Note : �ɸ��� �̸� ����.
	//
	{
		CHAR_MAP_ITER iter = m_PCNameMap.find(pPChar->m_szName);
		if ( iter!=m_PCNameMap.end() )			m_PCNameMap.erase(iter);
	}

	//	Note : ĳ���� IP ����.
	//
	{
//		CHAR_MAP_ITER iter = m_PCIpMap.find(pPChar->m_szIp);
//		if ( iter!=m_PCIpMap.end() )			m_PCIpMap.erase(iter);
	}

	//	Note : User Account ����.
	//
	{
		CHAR_MAP_ITER iter = m_UAccountMap.find(pPChar->m_szUserName);
		if ( iter!=m_UAccountMap.end() )		m_UAccountMap.erase(iter);
	}

	//	Note : PC Client map ���� ����.
	{
		CLIENTMAP_ITER iter = m_PCClientIDMAP.find(pPChar->m_dwClientID);
		if ( iter!=m_PCClientIDMAP.end() )		m_PCClientIDMAP.erase(iter);
	}

	//	Note : PC UserNumber map ���� ����.
	{
		CLIENTMAP_ITER iter = m_UserNumberMap.find(pPChar->m_dwUserID);
		if ( iter!=m_UserNumberMap.end() )		m_UserNumberMap.erase(iter);
	}

	//	Note : CID map ���� ����.
	{
		CLIENTMAP_ITER iter = m_mapCharID.find(pPChar->m_dwCharID);
		if ( iter!=m_mapCharID.end() )		m_mapCharID.erase(iter);
	}

	//	Note : LAND ����Ʈ���� ����.
	GLAGLandMan* pOLD_LAND = GLAgentServer::GetInstance().GetByMapID ( pPChar->m_sCurMapID );
	if ( pOLD_LAND )	pOLD_LAND->DropOutPC ( pPChar->m_dwGaeaID );
/*
	//	�����ڿ��� DropOut �޽����� �����ϴ�.
	GLMSG::SNET_DROP_OUT_FORCED NetMsgForced;
	NetMsgForced.emForced = EMDROPOUT_REQLOGIN;
	SendField ( dwGaeaID, &NetMsgForced );
*/
	//	Note : �޸� ����.
	//
	SAFE_DELETE(pPChar);

	return S_OK;
}

BOOL GLAgentServer::ReserveDropOutPC ( DWORD dwGaeaID )
{
	EnterCriticalSection(&m_CSPCLock);
	{
		m_RegDropOutPC.push_back ( dwGaeaID );
	}
	LeaveCriticalSection(&m_CSPCLock);

	return TRUE;
}

BOOL GLAgentServer::ClearReservedDropOutPC ()
{
	EnterCriticalSection(&m_CSPCLock);
	{
		PCGID_ITER iter = m_RegDropOutPC.begin ();
		PCGID_ITER iter_end = m_RegDropOutPC.end ();
		for ( ; iter!=iter_end; ++iter )
		{
			DWORD dwGaeaID = (*iter);

			PGLCHARAG pChar = GetChar(dwGaeaID);
			if ( !pChar )
			{
				//DEBUGMSG_WRITE ( "ĳ���͸� ���ӿ��� DropOut �õ��� GID %d �� ã�� ���߽��ϴ�.", dwGaeaID );
				continue;
			}

			/*pvp tyranny, Juver, 2017/08/24 */
			GLPVPTyrannyAgent::GetInstance().RequestPlayerCancelRegister( pChar->m_dwCharID );

			/*monster hunt: use the same disconnect rule as Tyranny*/
			GLMonsterHuntAgent::GetInstance().RequestPlayerCancelRegister( pChar->m_dwCharID );

			/*school wars, Juver, 2018/01/19 */
			GLPVPSchoolWarsAgent::GetInstance().RequestPlayerCancelRegister( pChar->m_dwCharID );

			/*pvp capture the flag, Juver, 2018/01/28 */
			GLPVPCaptureTheFlagAgent::GetInstance().RequestPlayerCancelRegister( pChar->m_dwCharID );

			/*ufdev emperium 22-07-69*/
			GLPVPEmperiumAgent::GetInstance().RequestPlayerCancelRegister( pChar->m_dwCharID );

			//	GLAgentServer DropOut Char.
			DropOutPC ( dwGaeaID );
		}

		m_RegDropOutPC.clear ();
	}
	LeaveCriticalSection(&m_CSPCLock);

	return TRUE;
}

HRESULT GLAgentServer::FrameMove ( float fTime, float fElapsedTime )
{
	//	Note : ĳ���� ����.
	//
	for ( DWORD i=0; i<m_dwMaxClient; ++i )
	{
		PGLCHARAG pChar = m_PCArray[i];
		if ( pChar )
		{
			pChar->FrameMove ( fTime, fElapsedTime );
		}
	}

	/////////////////////////////////////////////////////////////////////////////
	// LG-7 FreePK
	// ������ ������ �ʴ� ���������̸�� ( GM �������� ���� )
	//m_cFreePK.FrameMove( fElapsedTime );
	/////////////////////////////////////////////////////////////////////////////

	//	Note : ���� ����Ʈ�� ��ϵ� �ɸ��� ������Ʈ �������ֱ�.
	//
	ClearReservedDropOutPC ();

	//	Note : ��Ƽ ������Ʈ.
	//
	m_cPartyMan.FrameMove ( fTime, fElapsedTime );

	//	Note : �ð� ����� ��ũ�� ���߱� ���� ������Ʈ �Լ�.
	//
	m_fPERIOD_TIMER += fElapsedTime;
	if ( m_fPERIOD_TIMER > 60.0f )
	{
		m_fPERIOD_TIMER = 0.0f;
		
		GLMSG::SNET_PERIOD NetPeriod;
		NetPeriod.sPRERIODTIME = GLPeriod::GetInstance().GetPeriod();
		SENDTOALLCHANNEL ( &NetPeriod );
	}

	// Ŭ�� ����
	m_cClubMan.FrameMoveAgent( fTime, fElapsedTime );

	if( m_sEventState.bEventStart && m_sEventState.dwEventEndMinute != 0 )
	{
		CTimeSpan timeSpan = CTimeSpan( 0, 0, m_sEventState.dwEventEndMinute, 0 );
		CTime endTime = m_sEventState.EventStartTime + timeSpan;
		CTime currentTime = CTime::GetCurrentTime();

		if( endTime.GetMonth()  == currentTime.GetMonth() && 
			endTime.GetDay()    == currentTime.GetDay() && 
			endTime.GetHour()   == currentTime.GetHour() && 
			endTime.GetMinute() == currentTime.GetMinute() )
		{
			m_sEventState.bEventStart      = false;
			m_sEventState.dwEventEndMinute = 0;

			GLMSG::SNET_GM_LIMIT_EVENT_END nmg;
			SENDTOALLCHANNEL ( &nmg );
		}
	}


	//	Note : �п��� ���� pk �ý��� ����.
	//	
	GLSchoolFreePK::GetInstance().FrameMove ( fElapsedTime );

	return S_OK;
}

bool GLAgentServer::StartPartyConfront ( const  DWORD dwPartyA, const DWORD dwPartyB,
										const SNATIVEID &sMapID, const SCONFT_OPTION &sOption,
										const DWORD* pMBR_A, const DWORD* pMBR_B, const D3DXVECTOR3 vPos)
{
	GLPARTY *pPartyA = m_cPartyMan.GetParty(dwPartyA);
	GLPARTY *pPartyB = m_cPartyMan.GetParty(dwPartyB);
	if ( !pPartyA || !pPartyB )		return false;

	GLPARTY::MEMBER_ITER iter, iter_end;

	WORD wSCHOOL_A = pPartyA->GetMASTER_SCHOOL();
	WORD wSCHOOL_B = pPartyB->GetMASTER_SCHOOL();

	SCONFT_OPTION sOPT_A = sOption;
	SCONFT_OPTION sOPT_B = sOption;

	sOPT_A.wMY_SCHOOL = wSCHOOL_A;
	sOPT_A.wTAR_SCHOOL = wSCHOOL_B;

	sOPT_B.wMY_SCHOOL = wSCHOOL_B;
	sOPT_B.wTAR_SCHOOL = wSCHOOL_A;

	int i(0);

	//	Note : A �� '��Ƽ���' �ʱ�ȭ.
	//
	pPartyA->m_conftCURRENT.clear();
	pPartyA->m_conftSTART.clear();

	for ( i=0; i<MAXPARTY; ++i )
	{
		DWORD dwMBR = pMBR_A[i];
		if ( dwMBR == GAEAID_NULL )				continue;

		PGLCHARAG pChar = GetChar ( dwMBR );
		if ( !pChar )							continue;
		if ( pChar->m_sCurMapID != sMapID )		continue;

		//	Note : ��Ƽ���� ������� ����.
		//
		pChar->m_sCONFTING.RESET();
		pChar->m_sCONFTING.emTYPE = EMCONFT_PARTY;
		pChar->m_sCONFTING.dwTAR_ID = dwPartyB;
		pChar->m_sCONFTING.sOption = sOPT_A;

		pPartyA->ADDCONFT_MEMBER ( dwMBR );
	}

	if ( pPartyA->GETCONFT_NUM()==0 )			return false;
	
	//	Note : B �� '��Ƽ���' �ʱ�ȭ.
	//
	pPartyB->m_conftCURRENT.clear();
	pPartyB->m_conftSTART.clear();

	for ( i=0; i<MAXPARTY; ++i )
	{
		DWORD dwMBR = pMBR_B[i];
		if ( dwMBR == GAEAID_NULL )				continue;

		PGLCHARAG pChar = GetChar ( dwMBR );
		if ( !pChar )							continue;
		if ( pChar->m_sCurMapID != sMapID )		continue;

		//	Note : ��Ƽ���� ������� ����.
		//
		pChar->m_sCONFTING.RESET();
		pChar->m_sCONFTING.emTYPE = EMCONFT_PARTY;
		pChar->m_sCONFTING.dwTAR_ID = dwPartyA;
		pChar->m_sCONFTING.sOption = sOPT_B;

		pPartyB->ADDCONFT_MEMBER ( dwMBR );
	}

	if ( pPartyB->GETCONFT_NUM()==0 )		return false;

	//	Note : �б��� ��Ƽ ������� �˻�.
	//
	bool bSCHOOL(false);
	if ( sOption.bSCHOOL )
	{
		if ( wSCHOOL_A!=wSCHOOL_B )
		{
			bool bSAME_SCHOOL = pPartyA->IsSAME_SCHOOL() && pPartyB->IsSAME_SCHOOL();
			bool bCONFT_NUM = pPartyA->GETCONFT_NUM()>=GLCONST_CHAR::wCONFRONT_SCHOOL_LIMIT_NUM && pPartyB->GETCONFT_NUM()>=GLCONST_CHAR::wCONFRONT_SCHOOL_LIMIT_NUM;
			if ( bSAME_SCHOOL && bCONFT_NUM )
			{
				bSCHOOL = true;
			}
		}
	}
	sOPT_A.bSCHOOL = sOPT_B.bSCHOOL = bSCHOOL;

	//	Note : ��Ƽ��� ���� �ʱ�ȭ.
	//
	pPartyA->m_conftOPTION = sOPT_A;
	pPartyA->m_dwconftPARTYID = dwPartyB;
	pPartyA->m_fconftTIMER = 0.0f;
	pPartyA->SETCONFT_MEMBER();

	pPartyB->m_conftOPTION = sOPT_B;
	pPartyB->m_dwconftPARTYID = dwPartyA;
	pPartyB->m_fconftTIMER = 0.0f;
	pPartyB->SETCONFT_MEMBER();

	//	Note : �б��� ��Ƽ ����� ���۵Ǿ����ϴ�. ��� �÷��̾�� �޽��� ����.
	//
	if ( sOPT_A.bSCHOOL )
	{
		CString strTEXT;
		const char *szMAP_NAME = m_sMapList.GetMapName ( sMapID );
		if ( szMAP_NAME )
		{
			/*strTEXT.Format ( ID2SERVERTEXT("EMCONFRONT_START_PARTY"),
				szMAP_NAME, GLCONST_CHAR::GETSCHOOLNAME(wSCHOOL_A), GLCONST_CHAR::GETSCHOOLNAME(wSCHOOL_B) );*/
			GLMSG::SNET_EMCONFRONT_START_PARTY NetMsgStartParty;
			StringCchCopy ( NetMsgStartParty.szMapName, CHAR_SZNAME, szMAP_NAME );	
			StringCchCopy ( NetMsgStartParty.szGuild1, CHAR_SZNAME, GLCONST_CHAR::GETSCHOOLNAME(wSCHOOL_A) );	
			StringCchCopy ( NetMsgStartParty.szGuild2, CHAR_SZNAME, GLCONST_CHAR::GETSCHOOLNAME(wSCHOOL_B) );	
			SENDTOALLCLIENT ( &NetMsgStartParty );
		}

		/*GLMSG::SNET_SERVER_GENERALCHAT NetMsg;
		NetMsg.SETTEXT ( strTEXT.GetString() );
		
		SENDTOALLCLIENT ( &NetMsg );*/
	}

	//	Note : �ʵ忡 ��� �ʱ�ȭ �޽���.
	//		�޽����� ���۵� my, tar school �� ������ �ʴ´�.
	GLMSG::SNETPC_CONFRONTPTY_START2_FLD NetMsgFld;
	NetMsgFld.sMapID = sMapID;
	NetMsgFld.dwPARTY_A= dwPartyA;
	NetMsgFld.dwPARTY_B= dwPartyB;
	NetMsgFld.sOption = sOPT_A;
	NetMsgFld.vPos = vPos;

	int nindex(0);
	iter = pPartyA->m_conftCURRENT.begin();
	iter_end = pPartyA->m_conftCURRENT.end();
	for ( ; iter!=iter_end; ++iter )
	{
		NetMsgFld.dwPARTY_A_MEMBER[nindex++] = (*iter);
	}

	nindex = (0);
	iter = pPartyB->m_conftCURRENT.begin();
	iter_end = pPartyB->m_conftCURRENT.end();
	for ( ; iter!=iter_end; ++iter )
	{
		NetMsgFld.dwPARTY_B_MEMBER[nindex++] = (*iter);
	}

	GLAgentServer::GetInstance().SENDTOALLCHANNEL ( &NetMsgFld );

	return true;
}

void GLAgentServer::ResetFieldInfo ()
{
	m_cPartyMan.DelPartyAll ();
}

void GLAgentServer::ChangeNameMap ( PGLCHARAG pChar, const char* pszOldName, const char* pszNewName )
{
	CHAR_MAP_ITER name_iter = m_PCNameMap.find ( pChar->m_szName );
	if ( name_iter != m_PCNameMap.end() )
	{
		m_PCNameMap.erase ( name_iter );
	}
	
	StringCchCopy ( pChar->m_szName, CHAR_SZNAME, pszNewName );

	m_PCNameMap.insert ( std::make_pair ( pChar->m_szName, pChar ) );	
}

void GLAgentServer::ChangeNameMap ( PGLCHARAG pChar, const TCHAR* pszPhoneNumber )
{
	CHAR_MAP_ITER name_iter = m_PCNameMap.find( pChar->m_szName );
	if ( name_iter != m_PCNameMap.end() )
	{
		StringCchCopy( name_iter->second->m_szPhoneNumber, SMS_RECEIVER, pszPhoneNumber );
	}
}

// *****************************************************
// Desc: ���� �ʵ弭�� ���� ���� ���� 
// *****************************************************
void GLAgentServer::GameJoinToFieldSvr ( NET_MSG_GENERIC* nmg, DWORD dwClientID, DWORD dwGaeaID )
{
	GLMSG::SNETPC_SAVECHARPOSRST_FROMDB* pNetMsg = (GLMSG::SNETPC_SAVECHARPOSRST_FROMDB*)nmg; // (DB->Agent)

	PGLCHARAG pChar = GetCharID ( pNetMsg->dwCharID );
	if ( !pChar )	return;

	if ( m_pMsgServer->ConnectFieldSvr ( pChar->m_dwClientID, pNetMsg->dwFieldServer, pChar->m_dwGaeaID, pChar->m_nChannel ) != NET_OK )
	{
        //	ĳ���Ͱ� ������ �ʵ弭���� ������ ������
		DEBUGMSG_WRITE ( "Can't connect field. FIELDID : %d, CID[%d] name %s",
			pNetMsg->dwFieldServer, pChar->m_dwClientID, pChar->m_szName );
		return;
	}

	//	ĳ���� ���� ���� ����
	NET_GAME_JOIN_FIELDSVR NetJoinField;
	NetJoinField.emType				= EMJOINTYPE_FIRST;
	NetJoinField.dwSlotAgentClient	= pChar->m_dwClientID;
	StringCchCopy ( NetJoinField.szUID, DAUM_MAX_UID_LENGTH+1, pChar->m_szUserName );
	NetJoinField.nUserNum			= pChar->m_dwUserID;
	NetJoinField.dwUserLvl			= pChar->m_dwUserLvl;
	NetJoinField.nChaNum			= pChar->m_dwCharID;
	NetJoinField.dwGaeaID			= pChar->m_dwGaeaID;
    NetJoinField.tPREMIUM			= pChar->m_tPREMIUM;
	NetJoinField.tCHATBLOCK			= pChar->m_tCHATBLOCK;

	NetJoinField.sStartMap			= pChar->m_sStartMapID;
	NetJoinField.dwStartGate		= pChar->m_dwStartGate;
	NetJoinField.vStartPos			= pChar->m_vStartPos;

	NetJoinField.dwActState			= pChar->m_dwActState;
	NetJoinField.bUseArmSub			= pChar->m_bUseArmSub;

	NetJoinField.dwThaiCCafeClass	= pChar->m_dwThaiCCafeClass;
	NetJoinField.nMyCCafeClass		= pChar->m_nMyCCafeClass;					// �����̽þ� PC�� �̺�Ʈ

	NetJoinField.sChinaTime			= pChar->m_sChinaTime;
	NetJoinField.sVietnamGainSystem = pChar->m_sVietnamSystem;

	SENDTOFIELD ( pChar->m_dwClientID, &NetJoinField );

	//	Note : �ɸ����� ���� ���� �ʵ弭�� �� ���� �� ID ����.
	//
	pChar->SetCurrentField ( pNetMsg->dwFieldServer, pChar->m_sStartMapID );
}

void GLAgentServer::ClubBattlePartyCheck( DWORD dwClubID, DWORD dwClubIDTar )
{
	GLCLUB *pCLUB = m_cClubMan.GetClub ( dwClubID );
	if ( !pCLUB )	return;

	PGLCHARAG pCHAR = NULL;
	CLUBMEMBERS_ITER pos = pCLUB->m_mapMembers.begin();
	CLUBMEMBERS_ITER end = pCLUB->m_mapMembers.end();
	for ( ; pos!=end; ++pos )
	{
		pCHAR = GetCharID ( (*pos).first );
		if ( !pCHAR )
		{
			continue;
		}
		else
		{
			if ( pCHAR->GetPartyID()==PARTY_NULL ) continue;
			
			GLPARTY* pParty = m_cPartyMan.GetParty ( pCHAR->m_dwPartyID );
			
			if( pParty && pParty->ISVAILD() )
			{
				GLPARTY::MEMBER_ITER iter = pParty->m_cMEMBER.begin();

				bool bPartyDel = false;

				PGLCHARAG pMemChar = NULL;
				for ( ; iter != pParty->m_cMEMBER.end(); )
				{
					pMemChar = GLAgentServer::GetInstance().GetChar ( (*iter) );					

					if ( pMemChar &&  pMemChar->m_dwGuild == dwClubIDTar )
					{
						// ��ûŬ������ ��Ƽ���� ���
						if ( pParty->ISMASTER(pMemChar->m_dwGaeaID) )
						{
							m_cPartyMan.DelParty( pParty->m_dwPARTYID );
							break;
						}
						// �Ѵ� �ƴҰ��
						else
						{
							// B ĳ���� Ż��
							GLMSG::SNET_PARTY_DEL NetMsgDel;
							NetMsgDel.dwPartyID = pParty->m_dwPARTYID;
							NetMsgDel.dwDelMember = pMemChar->m_dwGaeaID;

							SENDTOPARTY ( pParty->m_dwPARTYID, (NET_MSG_GENERIC*) &NetMsgDel );

							//	Note : ��Ƽ���� Ż�� ���� �ʵ� ������ �˸�.
							//
							SENDTOALLCHANNEL ( &NetMsgDel );

							//	Note : ��Ƽ Ż�� ó��.
							//
							pMemChar->ReSetPartyID ();
							iter = pParty->m_cMEMBER.erase(iter);
							pParty->DELCONFT_MEMBER (  pMemChar->m_dwGaeaID );	

							continue;
						}
					}

					++iter;
				}
			}
		}
	}
}

void GLAgentServer::AllianceBattlePartyCheck( DWORD dwClubID, DWORD dwClubIDTar )
{
	GLCLUB *pCLUB = m_cClubMan.GetClub ( dwClubID );
	if ( !pCLUB )	return;

	CLUB_ALLIANCE_ITER pos = pCLUB->m_setAlliance.begin();
	CLUB_ALLIANCE_ITER end = pCLUB->m_setAlliance.end();
	for ( ; pos!=end; ++pos )
	{

		const GLCLUBALLIANCE &sALLIANCE = *pos;
		GLCLUB* pClubP = m_cClubMan.GetClub ( sALLIANCE.m_dwID );
		if ( !pClubP ) continue;
		
		PGLCHARAG pCHAR = NULL;
		CLUBMEMBERS_ITER pos = pClubP->m_mapMembers.begin();
		CLUBMEMBERS_ITER end = pClubP->m_mapMembers.end();
		for ( ; pos!=end; ++pos )
		{
			pCHAR = GetCharID ( (*pos).first );
			if ( !pCHAR )
			{
				continue;
			}
			else
			{
				if ( pCHAR->GetPartyID()==PARTY_NULL ) continue;
				
				GLPARTY* pParty = m_cPartyMan.GetParty ( pCHAR->m_dwPartyID );
				
				if( pParty && pParty->ISVAILD() )
				{
					GLPARTY::MEMBER_ITER iter = pParty->m_cMEMBER.begin();

					bool bPartyDel = false;

					PGLCHARAG pMemChar = NULL;
					for ( ; iter != pParty->m_cMEMBER.end(); )
					{
						pMemChar = GLAgentServer::GetInstance().GetChar ( (*iter) );
						
						if ( pMemChar )
						{
							GLCLUB* pClubS =  m_cClubMan.GetClub ( pMemChar->m_dwGuild );
							
							if ( pClubS && pClubS->m_dwAlliance == dwClubIDTar )
							{
								// ��ûŬ������ ��Ƽ���� ���
								if ( pParty->ISMASTER(pMemChar->m_dwGaeaID) )
								{
									m_cPartyMan.DelParty( pParty->m_dwPARTYID );
									break;
								}
								// �Ѵ� �ƴҰ��
								else
								{
									// B ĳ���� Ż��
									GLMSG::SNET_PARTY_DEL NetMsgDel;
									NetMsgDel.dwPartyID = pParty->m_dwPARTYID;
									NetMsgDel.dwDelMember = pMemChar->m_dwGaeaID;

									SENDTOPARTY ( pParty->m_dwPARTYID, (NET_MSG_GENERIC*) &NetMsgDel );

									//	Note : ��Ƽ���� Ż�� ���� �ʵ� ������ �˸�.
									//
									SENDTOALLCHANNEL ( &NetMsgDel );

									//	Note : ��Ƽ Ż�� ó��.
									//
									pMemChar->ReSetPartyID ();
									iter = pParty->m_cMEMBER.erase(iter);
									pParty->DELCONFT_MEMBER (  pMemChar->m_dwGaeaID );	

									continue;
								}
							}
							
							++iter;
							continue;
						}

						++iter;
					}
				}
			}
		}
		
	}

	return;
}


HRESULT GLAgentServer::StartClubBattle( DWORD dwClubID, GLCLUBBATTLE sClubBattle )
{
	// ���� Ŭ����Ʋ ���� �߰�
	GLCLUB* pClubP = m_cClubMan.GetClub( dwClubID );
	GLCLUB* pClubS = m_cClubMan.GetClub( sClubBattle.m_dwCLUBID );
	if( !pClubP || !pClubS ) return S_FALSE;

	//	�ʵ忡 �˸�.
	GLMSG::SNET_CLUB_BATTLE_BEGIN_FLD NetMsgFld;
	NetMsgFld.dwChiefClubID = pClubP->m_dwID;
	NetMsgFld.dwIndianClubID = pClubS->m_dwID;
	NetMsgFld.tStartTime = sClubBattle.m_tStartTime;	
	NetMsgFld.tEndTime = sClubBattle.m_tEndTime;	
	NetMsgFld.bAlliance = sClubBattle.m_bAlliance;
	GLAgentServer::GetInstance().SENDTOALLCHANNEL ( &NetMsgFld );	

	//	Ŭ���̾�Ʈ�鿡 �˸�. 
	GLMSG::SNET_CLUB_BATTLE_BEGIN_CLT2 NetMsgClt;
	NetMsgClt.dwClubID = pClubP->m_dwID;	
	StringCchCopy ( NetMsgClt.szClubName, CHAR_SZNAME, pClubP->m_szName );	
	NetMsgClt.tStartTime = sClubBattle.m_tStartTime;	
	NetMsgClt.tEndTime = sClubBattle.m_tEndTime;	
	NetMsgClt.bAlliance = sClubBattle.m_bAlliance;	

	CString strText;

	if ( sClubBattle.m_bAlliance )
	{
		CLUB_ALLIANCE_ITER pos = pClubP->m_setAlliance.begin();
		CLUB_ALLIANCE_ITER end = pClubP->m_setAlliance.end();
		for ( ; pos!=end; ++pos )
		{
			const GLCLUBALLIANCE &sALLIANCE = *pos;
			GLCLUB* pClub = m_cClubMan.GetClub ( sALLIANCE.m_dwID );
			
			if ( !pClub ) continue;
			
			pClub->ADDBATTLECLUB( sClubBattle );
		}

		sClubBattle.m_dwCLUBID = pClubP->m_dwID;
		StringCchCopy ( sClubBattle.m_szClubName, CHAR_SZNAME, pClubP->m_szName );

		pos = pClubS->m_setAlliance.begin();
		end = pClubS->m_setAlliance.end();
		for ( ; pos!=end; ++pos )
		{
			const GLCLUBALLIANCE &sALLIANCE = *pos;
			GLCLUB* pClub = m_cClubMan.GetClub ( sALLIANCE.m_dwID );
			
			if ( !pClub ) continue;
			
			pClub->ADDBATTLECLUB( sClubBattle );
		}

		GLAgentServer::GetInstance().SENDTOALLIANCECLIENT ( pClubS->m_dwID, &NetMsgClt );	
		
		NetMsgClt.dwClubID = pClubS->m_dwID;	
		StringCchCopy ( NetMsgClt.szClubName, CHAR_SZNAME, pClubS->m_szName  );	
		GLAgentServer::GetInstance().SENDTOALLIANCECLIENT ( pClubP->m_dwID, &NetMsgClt );

		GLAgentServer::GetInstance().AllianceBattlePartyCheck( pClubS->m_dwID, pClubP->m_dwID );
		//strText.Format( ID2SERVERTEXT( "ALLIANCE_BATTLE_BEGIN" ), pClubP->m_szName, pClubS->m_szName );
		GLMSG::SNET_ALLIANCE_BATTLE_BEGIN NetMsg;
		StringCchCopy ( NetMsg.szParty1, CHAR_SZNAME, pClubP->m_szName );	
		StringCchCopy ( NetMsg.szParty2, CHAR_SZNAME, pClubS->m_szName );	
		GLAgentServer::GetInstance().SENDTOALLCLIENT ( &NetMsg );
	}
	else
	{	
		pClubP->ADDBATTLECLUB( sClubBattle );
		
		// ����� Ŭ����Ʋ ���� �߰�
		sClubBattle.m_dwCLUBID = pClubP->m_dwID;
		StringCchCopy ( sClubBattle.m_szClubName, CHAR_SZNAME, pClubP->m_szName );
		pClubS->ADDBATTLECLUB( sClubBattle );


		GLAgentServer::GetInstance().SENDTOCLUBCLIENT ( pClubS->m_dwID, &NetMsgClt );
		
		NetMsgClt.dwClubID = pClubS->m_dwID;	
		StringCchCopy ( NetMsgClt.szClubName, CHAR_SZNAME, pClubS->m_szName  );	
		GLAgentServer::GetInstance().SENDTOCLUBCLIENT ( pClubP->m_dwID, &NetMsgClt );

		GLAgentServer::GetInstance().ClubBattlePartyCheck( pClubS->m_dwID, pClubP->m_dwID );
		//strText.Format( ID2SERVERTEXT( "CLUB_BATTLE_BEGIN" ), pClubP->m_szName, pClubS->m_szName );
		GLMSG::SNET_CLUB_BATTLE_BEGIN NetMsg;
		StringCchCopy ( NetMsg.szGuild1, CHAR_SZNAME, pClubP->m_szName );	
		StringCchCopy ( NetMsg.szGuild2, CHAR_SZNAME, pClubS->m_szName );	
		GLAgentServer::GetInstance().SENDTOALLCLIENT ( &NetMsg );
	}	

	//GLMSG::SNET_SERVER_GENERALCHAT NetMsg;
	//NetMsg.SETTEXT ( strText.GetString() );
	//GLAgentServer::GetInstance().SENDTOALLCLIENT ( &NetMsg );

	return S_OK;
}
