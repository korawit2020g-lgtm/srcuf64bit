//! 2002.05.30 jgkim Create
//! Copyright (c) Min Communications. All rights reserved.
#include "stdafx.h"
//#include "./DbExecuter.h"
#include "s_CAgentServer.h"
#include "s_CIPFilter.h"
#include "s_CRanLifeVirtualMsg.h"
#include "../Lib_Client/G-Logic/GLServerAIConfig.h"
#include "../Lib_Client/G-Logic/GLPVPTyrannyAgent.h"
#include "../Lib_Client/G-Logic/GLPVPSchoolWarsAgent.h"
#include "../Lib_Client/G-Logic/GLPVPCaptureTheFlagAgent.h"
#include "../Lib_Client/G-Logic/GLPVPEmperiumAgent.h"
#include "../Lib_Client/G-Logic/RanLife/RanLifeParty.h"
#include "../Lib_Client/G-Logic/RanLife/RanLifeGMGuildControl.h"
#include "../Lib_Client/G-Logic/RanLife/RanLifeHunterStateAgent.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

// #import "EGameEncrypt.dll" raw_interfaces_only, raw_native_types, no_namespace, named_guids
#if defined ( PH_PARAM ) || defined ( VN_PARAM )
	IEGameEncryptPtr    m_pMyRossoEncrypto; //! Terra Decrypt Module
#else
	IMyRossoEncryptPtr    m_pMyRossoEncrypto; //! Terra Decrypt Module
#endif

CAgentServer* g_pAgentServer = NULL;

namespace
{
	// Kept outside the real CClientManager range until the normal login/join
	// hydration chain exists. Slot zero is intentionally unused by the registry.
	const DWORD RANLIFE_VIRTUAL_CLIENT_BASE = 0xE0000000UL;

	bool IsRanLifeVirtualClientIDRange( DWORD dwClient )
	{
		return dwClient > RANLIFE_VIRTUAL_CLIENT_BASE &&
			dwClient <= RANLIFE_VIRTUAL_CLIENT_BASE + RanLife::VIRTUAL_SESSION_LIMIT;
	}

	RanLife::VirtualMailboxKind RanLifeAgentFeedbackKind( const NET_MSG_GENERIC* pMsg )
	{
		if ( pMsg->nType == NET_MSG_CHAT_FB && pMsg->dwSize >= sizeof(NET_CHAT_FB) )
		{
			const NET_CHAT_FB* pChat = reinterpret_cast<const NET_CHAT_FB*>(pMsg);
			if ( pChat->emType == CHAT_TYPE_PRIVATE ) return RanLife::VIRTUAL_MESSAGE_WHISPER;
		}

		if ( (pMsg->nType >= NET_MSG_GCTRL_PARTY_LURE &&
			pMsg->nType <= NET_MSG_GCTRL_PARTY_MASTER_RENEW) ||
			(pMsg->nType >= NET_MSG_GCTRL_PARTY_SEARCH_LURE &&
			pMsg->nType <= NET_MSG_GCTRL_PARTY_SEARCH_LURE_TAR_ANS) )
			return RanLife::VIRTUAL_MESSAGE_PARTY;

		return RanLife::VIRTUAL_MESSAGE_PACKET;
	}

	struct RanLifePartySettings
	{
		bool enabled;
		DWORD minimumSize,maximumSize,levelGap,minimumSeconds,maximumSeconds;
		RanLifePartySettings() : enabled(true), minimumSize(2), maximumSize(8),
			levelGap(10), minimumSeconds(8), maximumSeconds(15) {}
	};

	DWORD ReadPartyNumber(const char* path,const char* key,DWORD fallback,
		DWORD minimum,DWORD maximum,bool& valid)
	{
		char fallbackText[32]={0},text[32]={0},*end=NULL;
		_snprintf(fallbackText,sizeof(fallbackText)-1,"%u",fallback);
		const DWORD length=GetPrivateProfileStringA("Party",key,fallbackText,
			text,sizeof(text),path);
		const unsigned long value=strtoul(text,&end,10);
		if (!length || length>=sizeof(text)-1 || !end || *end ||
			value<minimum || value>maximum) { valid=false; return fallback; }
		return DWORD(value);
	}

	const RanLifePartySettings& GetRanLifePartySettings()
	{
		static RanLifePartySettings settings;
		static bool loaded=false;
		if (loaded) return settings;
		loaded=true;
		char path[MAX_PATH]={0};
		const DWORD length=GetModuleFileNameA(NULL,path,MAX_PATH);
		char* file=length && length<MAX_PATH ? strrchr(path,'\\') : NULL;
		if (!file || FAILED(StringCchCopyA(file+1,MAX_PATH-(file+1-path),
			"RanLifeHunt.ini"))) { settings.enabled=false; return settings; }
		bool valid=true;
		settings.enabled=ReadPartyNumber(path,"Enabled",1,0,1,valid)!=0;
		settings.minimumSize=ReadPartyNumber(path,"MinSize",2,2,MAXPARTY,valid);
		settings.maximumSize=ReadPartyNumber(path,"MaxSize",8,2,MAXPARTY,valid);
		settings.levelGap=ReadPartyNumber(path,"LevelGap",10,0,134,valid);
		settings.minimumSeconds=ReadPartyNumber(path,"InviteMinSeconds",8,2,300,valid);
		settings.maximumSeconds=ReadPartyNumber(path,"InviteMaxSeconds",15,2,300,valid);
		if (!valid || settings.minimumSize>settings.maximumSize ||
			settings.minimumSeconds>settings.maximumSeconds)
		{
			settings=RanLifePartySettings(); settings.enabled=false;
			CConsoleMessage::GetInstance()->Write(
				"RanLife party config invalid; random parties disabled path=%s",path);
		}
		else CConsoleMessage::GetInstance()->Write(
			"RanLife party config: enabled=%u size=%u-%u level-gap=%u interval=%u-%us path=%s",
			settings.enabled?1:0,settings.minimumSize,settings.maximumSize,
			settings.levelGap,settings.minimumSeconds,settings.maximumSeconds,path);
		return settings;
	}

	DWORD RanLifePartyRandom(DWORD& value)
	{ value=value*1664525U+1013904223U; return value; }
}

#include "RanLifePartyAgent.inl"
#include "RanLifeGMPartyControlAgent.inl"

CAgentServer::CAgentServer( HWND hWnd, HWND hEditBox, HWND hEditBoxInfo, HWND hEditBoxStats )
	: CServer( hWnd, hEditBox, hEditBoxInfo, hEditBoxStats )
	, m_pClientManager (NULL)
	, m_hCheckStrDLL( NULL )
	, m_pCheckString( NULL ) 
{
	m_bHeartBeat = false;

	for (int i=0; i<MAX_CHANNEL_NUMBER; ++i)
	{
		m_ChannelUser[i] = 0;
	}
}

CAgentServer::~CAgentServer()
{
	SAFE_DELETE( m_pClientManager );
}

int	CAgentServer::StartClientManager()
{	
	// Ŭ���̾�Ʈ �������� Ŭ���� ����
	SAFE_DELETE(m_pClientManager);	
	//m_pClientManager = new CClientAgent(
	//						m_nMaxClient,
	//						m_hIOServer );
	m_pClientManager = new CClientAgent(m_nMaxClient, m_pSendIOCP, m_pRecvIOCP, m_hIOServer);

	if (!m_pClientManager)
	{
		m_bIsRunning = false;
		return NET_ERROR;
	}
	return NET_OK;
}

int	CAgentServer::StartDbManager()
{
	int nRetCode;
	///////////////////////////////////////////////////////////////////////////
	// Create DB manager and Open DB
	CDbExecuter::GetInstance()->SetServer( (CServer*) this );
	CLogDbExecuter::GetInstance()->SetServer( (CServer*) this );
	CUserDbExecuter::GetInstance()->SetServer( (CServer*) this );
	CWebDbExecuter::GetInstance()->SetServer( (CServer*) this );

	COdbcManager::GetInstance()->SetServiceProvider(m_nServiceProvider);

	// User DB
	nRetCode = COdbcManager::GetInstance()->OpenUserDB(CCfg::GetInstance()->GetUserOdbcName(),
													   CCfg::GetInstance()->GetUserOdbcUser(),
													   CCfg::GetInstance()->GetUserOdbcPass(),
													   CCfg::GetInstance()->GetUserOdbcDatabase(),
													   CCfg::GetInstance()->GetUserOdbcPoolSize(),
													   CCfg::GetInstance()->GetUserOdbcResponseTime());
	if (nRetCode == DB_ERROR)
	{
		//DB_Shutdown();
		CConsoleMessage::GetInstance()->WriteDatabase( _T("ERROR:User DB Open Error") );
		m_bIsRunning = false;
		return NET_ERROR;
	}
	else
	{
		CConsoleMessage::GetInstance()->WriteDatabase( _T("User DB Open OK") );
	}
	
	// Game DB
	nRetCode = COdbcManager::GetInstance()->OpenGameDB(CCfg::GetInstance()->GetGameOdbcName(),
													   CCfg::GetInstance()->GetGameOdbcUser(),
													   CCfg::GetInstance()->GetGameOdbcPass(),
													   CCfg::GetInstance()->GetGameOdbcDatabase(),
													   CCfg::GetInstance()->GetGameOdbcPoolSize(),
													   CCfg::GetInstance()->GetGameOdbcResponseTime());
	if (nRetCode == DB_ERROR)
	{
		//DB_Shutdown();
		CConsoleMessage::GetInstance()->WriteDatabase( _T("ERROR:Game DB Open Error") );
		m_bIsRunning = false;
		return NET_ERROR;
	}
	else
	{
		CConsoleMessage::GetInstance()->WriteDatabase( _T("Game DB Open OK") );
	}	

	// Log DB
	nRetCode = COdbcManager::GetInstance()->OpenLogDB(CCfg::GetInstance()->GetLogOdbcName(),
													  CCfg::GetInstance()->GetLogOdbcUser(),
													  CCfg::GetInstance()->GetLogOdbcPass(),
													  CCfg::GetInstance()->GetLogOdbcDatabase(),
													  CCfg::GetInstance()->GetLogOdbcPoolSize(),
													  CCfg::GetInstance()->GetLogOdbcResponseTime());
	if (nRetCode == DB_ERROR)
	{
		//DB_Shutdown();
		CConsoleMessage::GetInstance()->WriteDatabase( _T("ERROR:Log DB Open Error") );
		m_bIsRunning = false;
		return NET_ERROR;
	}
	else
	{
		CConsoleMessage::GetInstance()->WriteDatabase( _T("Log DB Open OK") );
	}

	// Shop DB
	nRetCode = COdbcManager::GetInstance()->OpenShopDB(CCfg::GetInstance()->GetShopOdbcName(),
													   CCfg::GetInstance()->GetShopOdbcUser(),
													   CCfg::GetInstance()->GetShopOdbcPass(),
													   CCfg::GetInstance()->GetShopOdbcDatabase(),
													   CCfg::GetInstance()->GetShopOdbcPoolSize(),
													   CCfg::GetInstance()->GetShopOdbcResponseTime());

	if (nRetCode == DB_ERROR)
	{
		//DB_Shutdown();
		CConsoleMessage::GetInstance()->WriteDatabase( _T("ERROR:Shop DB Open Error") );
		m_bIsRunning = false;
		return NET_ERROR;
	}
	else
	{
		CConsoleMessage::GetInstance()->WriteDatabase( _T("Shop DB Open OK") );
	}

	// Terra User Database (�ʸ���/��Ʈ��)	
	if (m_nServiceProvider == SP_TERRA)
	{
		nRetCode = COdbcManager::GetInstance()->OpenTerraDB(CCfg::GetInstance()->GetTerraOdbcName(),
													        CCfg::GetInstance()->GetTerraOdbcUser(),
													        CCfg::GetInstance()->GetTerraOdbcPass(),
													        CCfg::GetInstance()->GetTerraOdbcDatabase(),
													        CCfg::GetInstance()->GetTerraOdbcPoolSize(),
													        CCfg::GetInstance()->GetTerraOdbcResponseTime());

		if (nRetCode == DB_ERROR)
		{
			//DB_Shutdown();
			CConsoleMessage::GetInstance()->WriteDatabase( _T("ERROR:Terra DB Open Error") );
			m_bIsRunning = false;
			return NET_ERROR;
		}
		else
		{
			CConsoleMessage::GetInstance()->WriteDatabase( _T("Terra DB Open OK") );
		}		
	}

	if (m_nServiceProvider == SP_MALAYSIA)
	{
		nRetCode = COdbcManager::GetInstance()->OpenTerraDB(CCfg::GetInstance()->GetTerraOdbcName(),
													        CCfg::GetInstance()->GetTerraOdbcUser(),
													        CCfg::GetInstance()->GetTerraOdbcPass(),
													        CCfg::GetInstance()->GetTerraOdbcDatabase(),
													        CCfg::GetInstance()->GetTerraOdbcPoolSize(),
													        CCfg::GetInstance()->GetTerraOdbcResponseTime());

		if (nRetCode == DB_ERROR)
		{
			//DB_Shutdown();
			CConsoleMessage::GetInstance()->WriteDatabase( _T("ERROR:Terra DB Open Error") );
			m_bIsRunning = false;
			return NET_ERROR;
		}
		else
		{
			CConsoleMessage::GetInstance()->WriteDatabase( _T("Terra DB Open OK") );
		}

		nRetCode = COdbcManager::GetInstance()->OpenMyDB(CCfg::GetInstance()->GetMyOdbcName(),
													        CCfg::GetInstance()->GetMyOdbcUser(),
													        CCfg::GetInstance()->GetMyOdbcPass(),
													        CCfg::GetInstance()->GetMyOdbcDatabase(),
													        CCfg::GetInstance()->GetMyOdbcPoolSize(),
													        CCfg::GetInstance()->GetMyOdbcResponseTime());

		if (nRetCode == DB_ERROR)
		{
			//DB_Shutdown();
			CConsoleMessage::GetInstance()->WriteDatabase( _T("ERROR:My DB Open Error") );
			m_bIsRunning = false;
			return NET_ERROR;
		}
		else
		{
			CConsoleMessage::GetInstance()->WriteDatabase( _T("My DB Open OK") );
		}
	}

	// GSP User Database
	if (m_nServiceProvider == SP_GLOBAL)
	{
		nRetCode = COdbcManager::GetInstance()->OpenGspDB(
													CCfg::GetInstance()->GetGspOdbcName(),
													CCfg::GetInstance()->GetGspOdbcUser(),
													CCfg::GetInstance()->GetGspOdbcPass(),
													CCfg::GetInstance()->GetGspOdbcDatabase(),
													CCfg::GetInstance()->GetGspOdbcPoolSize(),
													CCfg::GetInstance()->GetGspOdbcResponseTime() );

		if (nRetCode == DB_ERROR)
		{
			//DB_Shutdown();
			CConsoleMessage::GetInstance()->WriteDatabase( _T("ERROR:Gsp DB Open Error") );
			m_bIsRunning = false;
			return NET_ERROR;
		}
		else
		{
			CConsoleMessage::GetInstance()->WriteDatabase( _T("Gsp DB Open OK") );
		}
	}

	// Thailand User Database (Thailand)
	if (m_nServiceProvider == SP_THAILAND)
	{
		nRetCode = COdbcManager::GetInstance()->OpenThaiDB(CCfg::GetInstance()->GetTerraOdbcName(),
													        CCfg::GetInstance()->GetTerraOdbcUser(),
													        CCfg::GetInstance()->GetTerraOdbcPass(),
													        CCfg::GetInstance()->GetTerraOdbcDatabase(),
													        CCfg::GetInstance()->GetTerraOdbcPoolSize(),
													        CCfg::GetInstance()->GetTerraOdbcResponseTime());

		if (nRetCode == DB_ERROR)
		{
			//DB_Shutdown();
			CConsoleMessage::GetInstance()->WriteDatabase( _T("ERROR:Thai DB Open Error") );
			m_bIsRunning = false;
			return NET_ERROR;
		}
		else
		{
			CConsoleMessage::GetInstance()->WriteDatabase( _T("Thai DB Open OK") );
		}
	}

	// Korea Web User DataBase ( Korea )	
	if (m_nServiceProvider == SP_KOREA)
	{
		nRetCode = COdbcManager::GetInstance()->OpenKorDB(
													CCfg::GetInstance()->GetKorOdbcName(),
													CCfg::GetInstance()->GetKorOdbcUser(),
													CCfg::GetInstance()->GetKorOdbcPass(),
													CCfg::GetInstance()->GetKorOdbcDatabase(),
													CCfg::GetInstance()->GetKorOdbcPoolSize(),
													CCfg::GetInstance()->GetKorOdbcResponseTime() );

		if (nRetCode == DB_ERROR)
		{
			//DB_Shutdown();
			CConsoleMessage::GetInstance()->WriteDatabase( _T("ERROR:Kor DB Open Error") );
			m_bIsRunning = false;
			return NET_ERROR;
		}
		else
		{
			CConsoleMessage::GetInstance()->WriteDatabase( _T("Kor DB Open OK") );
		}
	}

	if ( m_nServiceProvider == SP_GS ) 
	{
/*
		nRetCode = COdbcManager::GetInstance()->OpenKorDB(
													CCfg::GetInstance()->GetKorOdbcName(),
													CCfg::GetInstance()->GetKorOdbcUser(),
													CCfg::GetInstance()->GetKorOdbcPass(),
													CCfg::GetInstance()->GetKorOdbcDatabase(),
													CCfg::GetInstance()->GetKorOdbcPoolSize(),
													CCfg::GetInstance()->GetKorOdbcResponseTime() );

		if (nRetCode == DB_ERROR)
		{
			//DB_Shutdown();
			CConsoleMessage::GetInstance()->WriteDatabase( _T("ERROR:Kor DB Open Error") );
			m_bIsRunning = false;
			return NET_ERROR;
		}
		else
		{
			CConsoleMessage::GetInstance()->WriteDatabase( _T("Kor DB Open OK") );
		}
*/
	}

	if (StartDatabaseThread()     == NET_ERROR) return NET_ERROR;
	if (StartLogDatabaseThread()  == NET_ERROR) return NET_ERROR;
	if (StartUserDatabaseThread() == NET_ERROR) return NET_ERROR;
	if (StartWebDatabaseThread()  == NET_ERROR) return NET_ERROR;

	return NET_OK;
}

int CAgentServer::Start()
{
	OfflinePlayerStart();
	int nRetCode = 0;
	HRESULT hResult = S_OK;

	m_bIsRunning = true;

	// ./cfg/server.cfg ������ �о� ���δ�.
	// ���� �ʱ�ȭ�� �����Ѵ�.
	if (StartCfg() == NET_ERROR) return NET_CFG_LOADERROR;

	// �� ������ �α��ο� ���õ� ��Ʈ�ѵ��� �ʱ�ȭ �Ѵ�.
	switch (m_nServiceProvider)
	{
	case SP_KOREA :
		// �������� ����Ű �ʱ�ȭ
		m_DaumAuth.Init("Ran72pCsA1yXge3psD63Uu0o3GqpAzyBjm7pcyeODYKefE37fNadf2ng34ejiPja");
		break;
	case SP_JAPAN : 
		// Excite Japan, ��ȣŰ �ʱ�ȭ
//		m_MinMd5.ExciteSetSecretKey("XQ1ftLGWZ");
		if ( !(CWhiteRock::GetInstance()->SetWhiteRockXML()) )
		{
			CConsoleMessage::GetInstance()->WriteFile(
													_T("INFO:WhiteRock XML File Load Failed") );
			return NET_ERROR;
		}
		// CFG ���Ͽ� �����ص� WhiteRock Server�̸��� Port ����
		CWhiteRock::GetInstance()->SetWhiteRockInfo( CCfg::GetInstance()->GetWhiteRockName(), CCfg::GetInstance()->GetWhiteRockPort() );
		CConsoleMessage::GetInstance()->WriteFile(
			_T("WhiteRock Address : %s, Port : %d"),CWhiteRock::GetInstance()->m_sWhiteRockName.GetString(), CWhiteRock::GetInstance()->m_nWhiteRockPort );
		break;
	case SP_TERRA :
		// EGameEncrypt.dll �ʱ�ȭ
		CoInitialize ( NULL );
#if defined ( PH_PARAM ) || defined ( VN_PARAM ) 
		hResult = m_pMyRossoEncrypto.CreateInstance(__uuidof(EGameEncrypt));
#endif

		if (FAILED(hResult))
		{
			CConsoleMessage::GetInstance()->WriteFile( _T("ERROR:m_pMyRossoEncrypto.CreateInstance FAILED") );
			return NET_ERROR;
		} // if (FAILED(hResult))
		else
		{
			CConsoleMessage::GetInstance()->WriteFile( _T("INFO:m_pMyRossoEncrypto CreateInstance SUCCESS") );
		}
		break;

	case SP_MALAYSIA:
		// Malaysia (TERRA) / EGameEncrypt.dll �ʱ�ȭ
		CoInitialize ( NULL );
		hResult = m_pMyRossoEncrypto.CreateInstance(__uuidof(MyRossoEncrypt));

		if (FAILED(hResult))
		{
			CConsoleMessage::GetInstance()->WriteFile( _T("ERROR:m_pMyRossoEncrypto.CreateInstance FAILED") );
			return NET_ERROR;
		} // if (FAILED(hResult))
		else
		{
			CConsoleMessage::GetInstance()->WriteFile( _T("INFO:m_pMyRossoEncrypto CreateInstance SUCCESS") );
		}
		break;
	case SP_CHINA:
	case SP_TAIWAN:
		{
#if defined( CH_PARAM ) || defined ( HK_PARAM ) || defined ( TW_PARAM ) // || defined ( _RELEASED ) // Apex ����
			m_ApexClose.clear();

			g_pAgentServer = this;
			APEX_SERVER::StartApexProxy();
#endif
		}
		break;
	case SP_GS:
		break;
	default :
		break;
	} // switch (m_nServiceProvider)

#ifdef TH_PARAM
	{
		m_hCheckStrDLL = LoadLibrary("ThaiCheck.dll");

		if ( m_hCheckStrDLL )
		{
			m_pCheckString = ( BOOL (_stdcall*)(CString)) GetProcAddress(m_hCheckStrDLL, "IsCompleteThaiChar");
		}
	}
#endif

	// nProtect GameGuard dll �� �ʱ�ȭ �Ѵ�.
#if defined(RAN_SERVER_NO_GAMEGUARD)
	m_bGameGuardInit = false;
	m_bGameGuardAuth = false;
	CConsoleMessage::GetInstance()->WriteFile(
		_T("INFO:GameGuard disabled for x64 server build") );
#else
	DWORD dwGGErrCode = ERROR_SUCCESS;
	dwGGErrCode = InitGameguardAuth ("", 1000, FALSE, 0x03);
	if (dwGGErrCode != ERROR_SUCCESS)
	{	
		m_bGameGuardInit = false;
		CConsoleMessage::GetInstance()->WriteFile(
			_T("INFO:nProtect GameGuard server DLL load failed") );
	}
	else
	{
		m_bGameGuardInit = true;		
		CConsoleMessage::GetInstance()->WriteFile(
			_T("INFO:nProtect GameGuard server DLL load success") );
		m_bGameGuardAuth = CCfg::GetInstance()->GemeGuardAuth();
		if (m_bGameGuardAuth == true)
		{
			CConsoleMessage::GetInstance()->WriteFile(
				_T("INFO:nProtect GameGuard Auth ON") );
		}
		else
		{
			CConsoleMessage::GetInstance()->WriteFile(
				_T("INFO:nProtect GameGuard Auth OFF") );
		}
	}
#endif
	
	// ä�� ������ �ùٸ��� üũ�Ѵ�.
	if (m_nMaxClient != (m_nMaxChannelUser * m_nServerChannelNumber))
	{
		CConsoleMessage::GetInstance()->WriteFile(
			_T("ERROR:MaxChannelUser X ServerChannelNumber = MaxClient") );
		return NET_ERROR;
	}
	
	if (StartIOCPList()		== NET_ERROR) return NET_ERROR;    	
	if (StartMsgManager()	== NET_ERROR) return NET_ERROR;
	if (StartIOCP()			== NET_ERROR) return NET_ERROR;
	if (StartClientManager()== NET_ERROR) return NET_ERROR;	
	if (StartDbManager()    == NET_ERROR) return NET_ERROR;
	if (StartWorkThread()	== NET_ERROR) return NET_ERROR;

	///////////////////////////////////////////////////////////////////////////
	//	Note : �� ����Ʈ �о��.
	DWORD dwMaxClient = CCfg::GetInstance()->GetMaxClient();
	F_SERVER_INFO* pFieldInfo = CCfg::GetInstance()->GetFieldServerArray();
	
	SERVER_UTIL::CSystemInfo SysInfo;
	DxAgentInstance::Create(SysInfo.GetAppPath(), 
		                    this,
							CConsoleMessage::GetInstance(),
							COdbcManager::GetInstance(),
							NULL,
							dwMaxClient,
							pFieldInfo,
							(bool) m_bPK,
							m_bPKLess, 
							m_dwLangSet );
	
	if (StartUpdateThread() == NET_ERROR) return NET_ERROR;
	if (StartListenThread() == NET_ERROR) return NET_ERROR;	
	
	//////////////////////////////////////////////////////////////////////////////
	// Connect to Session server
	if (SessionConnectSndSvrInfo() == NET_ERROR)
	{	
		m_bIsRunning = false;
		return NET_ERROR;
	}

	/*
	nRetCode = SessionConnect(CCfg::GetInstance()->GetSessionServerIP(), CCfg::GetInstance()->GetSessionServerPort());
	if (nRetCode != NET_OK)
	{
		CConsoleMessage::GetInstance()->Write(_T("Session Server Connection Failed"));
		m_bIsRunning = false;
		return NET_ERROR;
	}
	CConsoleMessage::GetInstance()->Write(_T("Session Server Connection OK"));

	// Send Server info to Session Server
	SessionSndSvrInfo();	
	*/
	
	//////////////////////////////////////////////////////////////////////////////
	// Connect to all field server
	FieldConnectAll();

	CConsoleMessage::GetInstance()->Write( _T("NET_MSG_BASE %d"), NET_MSG_BASE );

	CConsoleMessage::GetInstance()->WriteFile(_T("================================"));
	CConsoleMessage::GetInstance()->WriteFile(_T("Server Start OK"));
	CConsoleMessage::GetInstance()->WriteFile(_T("================================"));

	m_nStatus = S_SERVER_RUNING;

	// �˰� �ִ� �ּҿ� �ڽ��� �ּ�, Session ������ �ּҸ� ����Ѵ�.
	//SERVER_UTIL::CAddressChecker::GetInstance()->addKnownAddress(CCfg::GetInstance()->GetServerIP());
	//SERVER_UTIL::CAddressChecker::GetInstance()->addKnownAddress(CCfg::GetInstance()->GetSessionServerIP());
	CIPFilter::GetInstance()->SetServer( this );
	CIPFilter::GetInstance()->SetConsole( CConsoleMessage::GetInstance() );
	CIPFilter::GetInstance()->ListLoad();
	CIPFilter::GetInstance()->AddIPKnown( CCfg::GetInstance()->GetServerIP() );
	CIPFilter::GetInstance()->AddIPKnown( CCfg::GetInstance()->GetSessionServerIP() );

	const TCHAR* szServerName = CCfg::GetInstance()->GetServerName();
	if ( szServerName )
		SetWindowText( m_hWnd, szServerName );

	// �˰� �ִ� �ּҿ� �ʵ弭�� �ּҸ� ����Ѵ�.
	if (pFieldInfo != NULL)
	{
		for (int nCh=0; nCh<MAX_CHANNEL_NUMBER; ++nCh)
		{
			for (int nSvrNum=0; nSvrNum<FIELDSERVER_MAX; ++nSvrNum)
			{
				//SERVER_UTIL::CAddressChecker::GetInstance()->addKnownAddress(pFieldInfo[nCh*MAX_CHANNEL_NUMBER+nSvrNum].szServerIP);
				std::string strIP = pFieldInfo[nCh*MAX_CHANNEL_NUMBER+nSvrNum].szServerIP;
				if ( strIP.size() )
					CIPFilter::GetInstance()->AddIPKnown( strIP );
			}
		}
	}

	//iplimit
	if ( m_pClientManager )
	{
		m_pClientManager->IPClear();
		/*dmk14 blocker*/
		m_pClientManager->IPSetClientMax( CCfg::GetInstance()->GetIPClientMax(), true );
		m_pClientManager->IPAddExcluded( CCfg::GetInstance()->GetServerIP() );
		m_pClientManager->IPAddExcluded( CCfg::GetInstance()->GetSessionServerIP() );

		if (pFieldInfo != NULL){
			for (int nCh=0; nCh<MAX_CHANNEL_NUMBER; ++nCh){
				for (int nSvrNum=0; nSvrNum<FIELDSERVER_MAX; ++nSvrNum){
					std::string strIP = pFieldInfo[nCh*MAX_CHANNEL_NUMBER+nSvrNum].szServerIP;
					if ( strIP.size() )
						m_pClientManager->IPAddExcluded( strIP );
				}
			}
		}
	}

	// UserDB�� UserInfo Table�� UserLoginState���� �ʱ�ȭ
	InitUserLoginState();

	return NET_OK;
}

int CAgentServer::Stop()
{
	OfflinePlayerDrainShutdown();
	// Stop All Thread and exit
	DWORD dwExitCode = 0;	

	CConsoleMessage::GetInstance()->WriteFile(_T("== Please wait until server stop "));

    CloseAllClient();
	FieldCloseConnectAll();

	LockOn();
	m_bIsRunning = false;
	LockOff();

	if( m_bUseEventThread )	
	{
		::SetEvent( m_hUpdateQuitEvent );

		::WaitForSingleObject( m_hUpdateThread, INFINITE );
		SAFE_CLOSE_HANDLE( m_hUpdateQuitEvent );
	}else{
		while ( m_hUpdateThread )	
		{
			Sleep( 0 );
		}
	}


	CConsoleMessage::GetInstance()->WriteFile(_T("== Update Thread end"));

	//CDbExecuter::GetInstance()->endThread();
	//CLogDbExecuter::GetInstance()->endThread();
	//CUserDbExecuter::GetInstance()->endThread();

	DxAgentInstance::CleanUp();

	StopListenThread();
	StopIOCPList();
	StopWorkThread();
	StopIOCP();
	
	SessionCloseConnect();

	// Ŭ���̾�Ʈ ���� Ŭ���� ����
	SAFE_DELETE(m_pClientManager);
	CConsoleMessage::GetInstance()->WriteFile(_T("== Client Manager closed"));
	// IOCP ����
	SAFE_DELETE(m_pSendIOCP);
	SAFE_DELETE(m_pRecvIOCP);
	// Message Queue ����
	SAFE_DELETE(m_pRecvMsgManager);
	CConsoleMessage::GetInstance()->WriteFile(_T("== Message Manager closed "));
	// DB ��������
	COdbcManager::GetInstance()->ReleaseInstance();
	CConsoleMessage::GetInstance()->WriteFile(_T("== Database Manager closed OK"));
	// CFG class ����
	CCfg::GetInstance()->ReleaseInstance();	

	// nProtect GameGuard ����
#if !defined(RAN_SERVER_NO_GAMEGUARD)
	if (m_bGameGuardInit == true)
	{
		CleanupGameguardAuth();
	}
#endif

#ifdef TH_PARAM
	if ( m_hCheckStrDLL ) FreeLibrary( m_hCheckStrDLL );
#endif	

#if defined( CH_PARAM ) || defined ( HK_PARAM ) || defined ( TW_PARAM ) //|| defined ( _RELEASED ) // Apex ����	
	// Apex ����
	if( m_nServiceProvider == SP_CHINA || m_nServiceProvider == SP_TAIWAN )
//		|| m_nServiceProvider == SP_MINCOMS )
	{
		APEX_SERVER::StopApexProxy();
	}
#endif

	// Put message to console
	CConsoleMessage::GetInstance()->Write(_T("================================"));
	CConsoleMessage::GetInstance()->Write(_T("Server Stop OK"));
	CConsoleMessage::GetInstance()->Write(_T("================================"));
	
	m_nStatus = S_SERVER_STOP;

	return NET_OK;
}

int	CAgentServer::Pause()
{
	::closesocket(m_sServer);
	m_sServer = INVALID_SOCKET;
	CloseAllClient();
	m_nStatus = S_SERVER_PAUSE;
	// Put message to console
	CConsoleMessage::GetInstance()->Write( "================================");	
	CConsoleMessage::GetInstance()->Write( "Server Pause OK");	
	CConsoleMessage::GetInstance()->Write( "================================");

	return NET_OK;	
}

int CAgentServer::Resume()
{
	if (StartListenThread() == NET_OK)
	{
		m_nStatus = S_SERVER_RUNING;
		// Put message to console
		CConsoleMessage::GetInstance()->Write( "================================");	
		CConsoleMessage::GetInstance()->Write( "Server Resume OK");	
		CConsoleMessage::GetInstance()->Write( "================================");

		return NET_OK;
	}
	else
	{
		// Put message to console
		CConsoleMessage::GetInstance()->Write( "================================");	
		CConsoleMessage::GetInstance()->Write( "Server Resume Failed");	
		CConsoleMessage::GetInstance()->Write( "================================");

		return NET_ERROR;
	}
}

int	CAgentServer::ReStart()
{
	Stop();
	Start();
	return NET_OK;
}

// close all client connections
void CAgentServer::CloseAllClient()
{
	if (m_pClientManager)
	{
		for (DWORD i=NET_RESERVED_SLOT; i < (DWORD) m_pClientManager->GetMaxClient(); i++)
		{
			if (m_pClientManager->IsOnline(i))
				CloseClient(i);
		}		
	}
}

bool CAgentServer::RanLifeVirtualReserve( DWORD dwUserID, DWORD dwCharID,
	const char* szName, RanLife::VirtualSessionKey& key )
{
	return m_RanLifeVirtualSessions.Reserve( dwUserID, dwCharID, szName, key );
}

bool CAgentServer::RanLifeVirtualBindAgent( const RanLife::VirtualSessionKey& key,
	DWORD dwAgentGaeaID, DWORD* pdwVirtualClientID )
{
	const RanLife::VirtualSessionRecord* pRecord = m_RanLifeVirtualSessions.Find( key );
	if ( !pRecord ) return false;

	const DWORD dwVirtualClientID = RANLIFE_VIRTUAL_CLIENT_BASE + key.slot;
	if ( pRecord->state == RanLife::VIRTUAL_AGENT_ONLINE ||
		pRecord->state == RanLife::VIRTUAL_FIELD_LOADING ||
		pRecord->state == RanLife::VIRTUAL_READY )
	{
		const bool bSameBinding =
			pRecord->binding.agentClientSlot == dwVirtualClientID &&
			pRecord->binding.agentGaeaId == dwAgentGaeaID;
		if ( bSameBinding && pdwVirtualClientID ) *pdwVirtualClientID = dwVirtualClientID;
		return bSameBinding;
	}

	if ( pRecord->state == RanLife::VIRTUAL_RESERVED )
	{
		if ( !m_RanLifeVirtualSessions.BeginAgentLoad(key) ) return false;
	}
	else if ( pRecord->state != RanLife::VIRTUAL_AGENT_LOADING ) return false;

	if ( !m_RanLifeVirtualSessions.MarkAgentOnline(
		key, dwVirtualClientID, dwAgentGaeaID) ) return false;
	if ( pdwVirtualClientID ) *pdwVirtualClientID = dwVirtualClientID;
	return true;
}

bool CAgentServer::RanLifeVirtualMarkReady( const RanLife::VirtualSessionKey& key,
	DWORD dwFieldServerID, DWORD dwFieldAgentSlot )
{
	const RanLife::VirtualSessionRecord* pRecord = m_RanLifeVirtualSessions.Find( key );
	if ( !pRecord ) return false;

	if ( pRecord->state == RanLife::VIRTUAL_READY )
		return pRecord->binding.fieldServerId == dwFieldServerID &&
			pRecord->binding.fieldAgentSlot == dwFieldAgentSlot;

	if ( pRecord->state == RanLife::VIRTUAL_AGENT_ONLINE )
	{
		if ( !m_RanLifeVirtualSessions.BeginFieldLoad(key, dwFieldServerID) ) return false;
	}
	else if ( pRecord->state != RanLife::VIRTUAL_FIELD_LOADING ||
		pRecord->binding.fieldServerId != dwFieldServerID ) return false;

	return m_RanLifeVirtualSessions.MarkReady( key, dwFieldAgentSlot );
}

bool CAgentServer::RanLifeVirtualClose( const RanLife::VirtualSessionKey& key )
{
	const RanLife::VirtualSessionRecord* pRecord = m_RanLifeVirtualSessions.Find( key );
	if ( !pRecord ) return false;
	m_RanLifeGMPartyPlans.RemoveUser(pRecord->identity.userId);
	if ( pRecord->state != RanLife::VIRTUAL_RESERVED &&
		pRecord->state != RanLife::VIRTUAL_STOPPING &&
		pRecord->state != RanLife::VIRTUAL_FAILED &&
		!m_RanLifeVirtualSessions.BeginStop(key) ) return false;
	return m_RanLifeVirtualSessions.Release( key );
}

bool CAgentServer::RanLifeVirtualTeardown( const RanLife::VirtualSessionKey& key, bool notifyField )
{
	const RanLife::VirtualSessionRecord* pRecord =
		m_RanLifeVirtualSessions.Find( key );
	if ( !pRecord ) return false;

	// Copy all identifiers before removing the GLCharAG; DropOutPC destroys it.
	const DWORD dwUserID = pRecord->identity.userId;
	const DWORD dwCharID = pRecord->identity.charId;
	const DWORD dwGaeaID = pRecord->binding.agentGaeaId;
	SRANLIFE_FIELD_OFFLINE offline(dwUserID, dwCharID);
	if (notifyField) SendAllChannel(&offline);
	GLPVPTyrannyAgent::GetInstance().RequestPlayerCancelRegister(dwCharID);
	GLPVPSchoolWarsAgent::GetInstance().RequestPlayerCancelRegister(dwCharID);
	GLPVPCaptureTheFlagAgent::GetInstance().RequestPlayerCancelRegister(dwCharID);
	GLPVPEmperiumAgent::GetInstance().RequestPlayerCancelRegister(dwCharID);
	if ( dwGaeaID != RanLife::VIRTUAL_SLOT_UNBOUND )
	{
		PGLCHARAG pChar = GLAgentServer::GetInstance().GetChar(dwGaeaID);
		if ( pChar && pChar->m_dwUserID == dwUserID &&
			pChar->m_dwCharID == dwCharID )
		{
			// Remove every externally retained identity before destroying the
			// Agent shadow.  This prevents ghost party/event registrations.
			GLAgentServer::GetInstance().TyrannyRemoveParty(dwCharID);
			GLAgentServer::GetInstance().DropOutPC(dwGaeaID);
		}
	}
	return RanLifeVirtualClose(key);
}

bool CAgentServer::IsRanLifeVirtualClient( DWORD dwClient ) const
{
	return m_RanLifeVirtualSessions.FindByAgentClient( dwClient ) != NULL;
}

RanLife::VirtualRouteResult CAgentServer::RanLifeVirtualRouteFeedback(
	DWORD dwClient, const void* pBuffer )
{
	const RanLife::VirtualSessionRecord* pRecord =
		m_RanLifeVirtualSessions.FindByAgentClient( dwClient );
	if ( !pRecord ) return RanLife::VIRTUAL_ROUTE_NOT_FOUND;
	if ( !pBuffer ) return RanLife::VIRTUAL_ROUTE_INVALID_MESSAGE;

	const NET_MSG_GENERIC* pMsg = static_cast<const NET_MSG_GENERIC*>(pBuffer);
	if ( pMsg->dwSize < sizeof(NET_MSG_GENERIC) ||
		pMsg->dwSize > RanLife::VIRTUAL_MAILBOX_PAYLOAD_LIMIT )
		return RanLife::VIRTUAL_ROUTE_INVALID_MESSAGE;

	RanLife::VirtualMailboxMessage message;
	message.origin = RanLife::VIRTUAL_ORIGIN_AGENT;
	message.kind = RanLifeAgentFeedbackKind( pMsg );
	message.code = static_cast<RanLife::UInt32>(pMsg->nType);
	if ( pMsg->nType == NET_MSG_CHAT_FB && pMsg->dwSize >= sizeof(NET_CHAT_FB) )
		message.argument0 = static_cast<RanLife::UInt32>(
			reinterpret_cast<const NET_CHAT_FB*>(pMsg)->emType);
	if ( !message.AssignPayload(pBuffer, pMsg->dwSize) )
		return RanLife::VIRTUAL_ROUTE_INVALID_MESSAGE;
	return m_RanLifeVirtualSessions.PostToAgentClient( dwClient, message );
}

bool CAgentServer::RanLifeVirtualPop( const RanLife::VirtualSessionKey& key,
	RanLife::VirtualMailboxMessage& message )
{
	return m_RanLifeVirtualSessions.Pop( key, message );
}

bool CAgentServer::RanLifeVirtualOnlinePopulation( DWORD dwMaximumCount )
{
	if ( dwMaximumCount == 0 || dwMaximumCount > RanLife::VIRTUAL_SESSION_LIMIT )
		return false;

	std::vector<SRANLIFE_DBIDENTITY> identities;
	if ( COdbcManager::GetInstance()->ListRanLifeIdentities(
		identities, dwMaximumCount) != DB_OK )
	{
		CConsoleMessage::GetInstance()->Write(
			"RanLife Agent online: registry-read-failed requested=%u", dwMaximumCount);
		return false;
	}

	DWORD online = 0;
	DWORD failed = 0;
	for ( size_t index=0; index<identities.size(); ++index )
	{
		const SRANLIFE_DBIDENTITY& identity = identities[index];
		const RanLife::VirtualSessionRecord* existing =
			m_RanLifeVirtualSessions.FindByUser(identity.dwUserNum);
		if ( existing )
		{
			PGLCHARAG pExisting = GLAgentServer::GetInstance().GetCharID(
				identity.dwCharNum);
			if ( existing->IsOnline() && pExisting &&
				pExisting->m_dwGaeaID == existing->binding.agentGaeaId )
			{
				++online;
				continue;
			}
			++failed;
			continue;
		}

		RanLife::VirtualSessionKey key;
		if ( !RanLifeVirtualReserve(identity.dwUserNum, identity.dwCharNum,
			identity.szAIName, key) )
		{
			++failed;
			continue;
		}

		DWORD gaeaID = (DWORD)-1;
		GLCHARAG_DATA data;
		if ( !GetRanLifeReservedGaeaID(GLAgentServer::GetInstance().GetMaxClient(),
			identity.dwUserNum, gaeaID) ||
			COdbcManager::GetInstance()->GetCharacterInfo((int)identity.dwUserNum,
				(int)identity.dwCharNum, &data) != DB_OK ||
			data.m_dwUserID != identity.dwUserNum ||
			data.m_dwCharID != identity.dwCharNum ||
			strcmp(data.m_szName, identity.szAIName) != 0 )
		{
			RanLifeVirtualClose(key);
			++failed;
			continue;
		}

		_snprintf(data.m_szUserName, sizeof(data.m_szUserName)-1,
			"RL%u", identity.dwUserNum);
		data.m_szUserName[sizeof(data.m_szUserName)-1] = 0;
		_snprintf(data.m_szIp, sizeof(data.m_szIp)-1, "127.0.0.1");
		data.m_szIp[sizeof(data.m_szIp)-1] = 0;

		const DWORD virtualClientID = RANLIFE_VIRTUAL_CLIENT_BASE + key.slot;
		PGLCHARAG pAgentChar = GLAgentServer::GetInstance().CreateRanLifePC(
			&data, virtualClientID, 0, gaeaID);
		if ( !pAgentChar || !RanLifeVirtualBindAgent(key, gaeaID, NULL) )
		{
			if ( pAgentChar ) GLAgentServer::GetInstance().DropOutPC(gaeaID);
			RanLifeVirtualClose(key);
			++failed;
			continue;
		}
		++online;
	}

	// Request a generation-bound Field proof. This also recovers readiness if
	// Agent is restarted after the persistent actors are already in Field.
	for ( size_t index=0; index<identities.size(); ++index )
	{
		const RanLife::VirtualSessionRecord* record =
			m_RanLifeVirtualSessions.FindByUser(identities[index].dwUserNum);
		if ( !record || !record->IsOnline() || record->IsReady() ) continue;
		SRANLIFE_FIELD_READY_REQUEST request(record->identity.userId,
			record->identity.charId, record->key.generation);
		SendAllChannel(&request);
	}

	CConsoleMessage::GetInstance()->Write(
		"RanLife Agent online: requested=%u registry=%u online=%u failed=%u capacity=%u",
		dwMaximumCount, (DWORD)identities.size(), online, failed,
		m_RanLifeVirtualSessions.Capacity());
	return online == dwMaximumCount && failed == 0;
}

bool CAgentServer::RanLifeVirtualSelectHuntRange(DWORD count, DWORD& firstIdentity) const
{
	firstIdentity=0;
	if (!count || count>450) return false;
	std::vector<SRANLIFE_DBIDENTITY> identities;
	if (COdbcManager::GetInstance()->ListRanLifeIdentities(identities,500)!=DB_OK) return false;
	bool available[500]={false};
	for (size_t index=0; index<identities.size(); ++index)
	{
		const SRANLIFE_DBIDENTITY& identity=identities[index];
		if (identity.dwUserNum>=20050 && identity.dwUserNum<=20499 &&
			identity.dwCharNum==identity.dwUserNum &&
			!m_RanLifeVirtualSessions.FindByUser(identity.dwUserNum))
			available[identity.dwUserNum-20000]=true;
	}
	DWORD consecutive=0;
	std::vector<SRANLIFE_DBDESIRED> desired;
	if (COdbcManager::GetInstance()->ListRanLifeDesiredStates(desired,TRUE)!=DB_OK) return false;
	for (size_t i=0; i<desired.size(); ++i)
		if (desired[i].dwUserNum>=20000 && desired[i].dwUserNum<=20499)
			available[desired[i].dwUserNum-20000]=false;
	for (DWORD ordinal=50; ordinal<500; ++ordinal)
	{
		consecutive=available[ordinal] ? consecutive+1 : 0;
		if (consecutive==count) { firstIdentity=20001+ordinal-count; return true; }
	}
	return false;
}

bool CAgentServer::RanLifeVirtualOnlineRange(DWORD firstIdentity, DWORD count,
	DWORD fieldID, int channel, DWORD mapID, DWORD* newlyCreatedMask)
{
	if (!newlyCreatedMask || firstIdentity<20000 || firstIdentity>20499 ||
		!count || count>20500-firstIdentity || fieldID>=FIELDSERVER_MAX || channel<0) return false;
	for (DWORD word=0; word<16; ++word) newlyCreatedMask[word]=0;
	std::vector<SRANLIFE_DBIDENTITY> identities;
	if (COdbcManager::GetInstance()->ListRanLifeIdentities(identities,500)!=DB_OK) return false;
	DWORD online=0;
	for (size_t index=0; index<identities.size(); ++index)
	{
		const SRANLIFE_DBIDENTITY& identity=identities[index];
		if (identity.dwUserNum<firstIdentity || identity.dwUserNum-firstIdentity>=count) continue;
		if (identity.dwCharNum!=identity.dwUserNum) return false;
		const RanLife::VirtualSessionRecord* existing=m_RanLifeVirtualSessions.FindByUser(identity.dwUserNum);
		if (existing)
		{
			PGLCHARAG actor=GLAgentServer::GetInstance().GetCharID(identity.dwCharNum);
			if (!existing->IsReady() || existing->binding.fieldServerId!=fieldID ||
				!actor || actor->m_dwGaeaID!=existing->binding.agentGaeaId ||
				actor->m_dwCurFieldSvr!=fieldID || actor->m_nChannel!=channel) return false;
			++online;
			continue;
		}
		RanLife::VirtualSessionKey key;
		if (!RanLifeVirtualReserve(identity.dwUserNum,identity.dwCharNum,identity.szAIName,key)) return false;
		DWORD gaeaID=(DWORD)-1;
		GLCHARAG_DATA data;
		if (!GetRanLifeReservedGaeaID(GLAgentServer::GetInstance().GetMaxClient(),identity.dwUserNum,gaeaID) ||
			COdbcManager::GetInstance()->GetCharacterInfo((int)identity.dwUserNum,(int)identity.dwCharNum,&data)!=DB_OK ||
			data.m_dwUserID!=identity.dwUserNum || data.m_dwCharID!=identity.dwCharNum ||
			strcmp(data.m_szName,identity.szAIName)!=0)
		{
			RanLifeVirtualClose(key);
			return false;
		}
		_snprintf(data.m_szUserName,sizeof(data.m_szUserName)-1,"RL%u",identity.dwUserNum);
		data.m_szUserName[sizeof(data.m_szUserName)-1]=0;
		_snprintf(data.m_szIp,sizeof(data.m_szIp)-1,"127.0.0.1");
		data.m_szIp[sizeof(data.m_szIp)-1]=0;
		data.m_sSaveMapID=SNATIVEID(mapID);
		PGLCHARAG actor=GLAgentServer::GetInstance().CreateRanLifePC(&data,
			RANLIFE_VIRTUAL_CLIENT_BASE+key.slot,channel,gaeaID);
		if (!actor || !RanLifeVirtualBindAgent(key,gaeaID,NULL))
		{
			if (actor) GLAgentServer::GetInstance().DropOutPC(gaeaID);
			RanLifeVirtualClose(key);
			return false;
		}
		const DWORD ordinal=identity.dwUserNum-20000;
		newlyCreatedMask[ordinal/32]|=DWORD(1)<<(ordinal%32);
		SRANLIFE_FIELD_READY_REQUEST ready(identity.dwUserNum,identity.dwCharNum,key.generation);
		SendFieldSvr((int)fieldID,&ready,channel);
		++online;
	}
	return online==count;
}

void CAgentServer::RanLifeVirtualOfflineMask(const DWORD* identityMask, bool notifyField)
{
	if (!identityMask) return;
	for (DWORD ordinal=0; ordinal<500; ++ordinal)
	{
		if (!(identityMask[ordinal/32] & (DWORD(1)<<(ordinal%32)))) continue;
		const RanLife::VirtualSessionRecord* record=m_RanLifeVirtualSessions.FindByUser(20000+ordinal);
		if (!record) continue;
		const RanLife::VirtualSessionKey key=record->key;
		RanLifeVirtualTeardown(key,notifyField);
	}
}

void CAgentServer::RanLifeVirtualOfflinePopulation()
{
	DWORD removed = 0;
	for ( DWORD ordinal=0; ordinal<RanLife::VIRTUAL_SESSION_LIMIT; ++ordinal )
	{
		const DWORD userNum = RANLIFE_VIRTUAL_USER_BASE + ordinal;
		const RanLife::VirtualSessionRecord* pRecord =
			m_RanLifeVirtualSessions.FindByUser(userNum);
		if ( !pRecord ) continue;
		const RanLife::VirtualSessionKey key = pRecord->key;
		if ( RanLifeVirtualTeardown(key) ) ++removed;
	}
	CConsoleMessage::GetInstance()->Write(
		"RanLife Agent offline: removed=%u remaining=%u", removed,
		m_RanLifeVirtualSessions.Count());
}

void CAgentServer::RanLifeVirtualStatus() const
{
	CConsoleMessage::GetInstance()->Write(
		"RanLife Agent status: sessions=%u online=%u ready=%u capacity=%u",
		m_RanLifeVirtualSessions.Count(), m_RanLifeVirtualSessions.OnlineCount(),
		m_RanLifeVirtualSessions.ReadyCount(), m_RanLifeVirtualSessions.Capacity());
}

void CAgentServer::RanLifeVirtualPartyFrame(DWORD now)
{
	const RanLifePartySettings& settings=GetRanLifePartySettings();
	if (!settings.enabled) return;
	static DWORD nextTick=0;
	static DWORD randomState=GetTickCount() ^ 0x50415254U;
	if ((LONG)(now-nextTick)<0) return;
	const DWORD span=settings.maximumSeconds-settings.minimumSeconds+1;
	nextTick=now+(settings.minimumSeconds+(RanLifePartyRandom(randomState)%span))*1000;

	std::vector<SRANLIFE_DBDESIRED> desiredRows;
	COdbcManager* db=COdbcManager::GetInstance();
	if (!db || db->ListRanLifeDesiredStates(desiredRows,TRUE)!=DB_OK) return;
	RanLifePartyRefreshPlans(m_RanLifeVirtualSessions,m_RanLifeGMPartyPlans,desiredRows);
	bool huntDesired[500]={false};
	for (size_t i=0;i<desiredRows.size();++i)
	{
		const SRANLIFE_DBDESIRED& row=desiredRows[i];
		PGLCHARAG actor=RanLifePartyBoundActor(m_RanLifeVirtualSessions,row.dwUserNum);
		if (RanLifePartyDesired(row,actor)) huntDesired[row.dwUserNum-20000]=true;
	}

	struct PartyActor
	{
		const RanLife::VirtualSessionRecord* record;
		PGLCHARAG actor;
		PartyActor() : record(NULL), actor(NULL) {}
	};
	PartyActor actors[450];
	DWORD count=0;
	for (DWORD ordinal=50;ordinal<RanLife::VIRTUAL_SESSION_LIMIT;++ordinal)
	{
		if (!huntDesired[ordinal]) continue;
		const RanLife::VirtualSessionRecord* record=
			m_RanLifeVirtualSessions.FindByUser(RANLIFE_VIRTUAL_USER_BASE+ordinal);
		if (!record || !record->IsReady()) continue;
		PGLCHARAG actor=RanLifePartyBoundActor(m_RanLifeVirtualSessions,record->identity.userId);
		if (!actor) continue;
		actors[count].record=record; actors[count].actor=actor; ++count;
	}
	if (count<2) return;

	const DWORD start=RanLifePartyRandom(randomState)%count;
	// Reserved cohort leaders get the first opportunity, while the ordinary
	// party worker still runs when no planned invitation is currently possible.
	for (DWORD pass=0;pass<2;++pass)
	for (DWORD checked=0;checked<count;++checked)
	{
		PartyActor& masterEntry=actors[(start+checked)%count];
		PGLCHARAG master=masterEntry.actor;
		if (!master || !master->m_mapPartyReq.empty()) continue;
		const RanLife::GMPartyGroup* planned=m_RanLifeGMPartyPlans.Find(master->m_dwUserID);
		const bool plannedLeader=planned && !planned->members.empty() &&
			planned->members[0].user==master->m_dwUserID;
		if ((pass==0) != plannedLeader) continue;
		GLPARTY* party=master->GetPartyID()==PARTY_NULL ? NULL :
			GLAgentServer::GetInstance().GetParty(master->GetPartyID());
		if (!RanLifePartyOwnsMembers(m_RanLifeVirtualSessions,master,party,huntDesired)) continue;
		if (!RanLifePartyPlanPartyAllowed(m_RanLifeVirtualSessions,m_RanLifeGMPartyPlans,master,party)) continue;
		const DWORD targetSize=RanLifePartyPlannedSize(m_RanLifeVirtualSessions,
			m_RanLifeGMPartyPlans,master,settings);
		if (targetSize<2) continue;
		if (party && party->GETNUMBER()>=targetSize) continue;

		DWORD candidate=0xffffffffU,seen=0;
		for (DWORD i=0;i<count;++i)
		{
			PGLCHARAG target=actors[i].actor;
			if (!RanLifePartyPairAllowed(master,target,settings.levelGap)) continue;
			if (!RanLifePartyPlanInviteAllowed(m_RanLifeVirtualSessions,m_RanLifeGMPartyPlans,master,target)) continue;
			++seen;
			if (RanLifePartyRandom(randomState)%seen==0) candidate=i;
		}
		if (candidate==0xffffffffU) continue;
		PGLCHARAG target=actors[candidate].actor;
		GLMSG::SNET_PARTY_LURE invite;
		invite.dwGaeaID=target->m_dwGaeaID;
		invite.sOption.emGET_ITEM=EMPTYITEMOPT_ROUND;
		invite.sOption.emGET_MONEY=EMPTYMONEYOPT_EQUAL;
		if (SUCCEEDED(GLAgentServer::GetInstance().MsgProcess((NET_MSG_GENERIC*)&invite,
			masterEntry.record->binding.agentClientSlot,master->m_dwGaeaID)))
		{
			CConsoleMessage::GetInstance()->Write(
				"RanLife party invite: master=%u target=%u map=%u/%u levels=%u/%u target-size=%u",
				master->m_dwCharID,target->m_dwCharID,master->m_sCurMapID.wMainID,
				master->m_sCurMapID.wSubID,master->m_wLevel,target->m_wLevel,targetSize);
		}
		return; // At most one canonical invite per randomized interval.
	}
}

void CAgentServer::RanLifeVirtualFrame()
{
	OfflinePlayerFrame();
	RanLifeDesiredFrame();
	RanLifeVirtualPartyFrame(GetTickCount());
	RanLifeAutoGuildFrame(GetTickCount());
	RanLifeGMGuild::Poll(*this,m_RanLifeVirtualSessions,GetTickCount());
	// Consume at most one message per actor and 64 total per update tick.
	DWORD handled = 0;
	for ( DWORD ordinal=0; ordinal<RanLife::VIRTUAL_SESSION_LIMIT && handled<64; ++ordinal )
	{
		const RanLife::VirtualSessionRecord* pRecord =
			m_RanLifeVirtualSessions.FindByUser(RANLIFE_VIRTUAL_USER_BASE + ordinal);
		if ( !pRecord || !pRecord->IsReady() ) continue;
		const RanLife::VirtualSessionKey key = pRecord->key;
		const DWORD virtualClientID = pRecord->binding.agentClientSlot;
		const DWORD gaeaID = pRecord->binding.agentGaeaId;
		RanLife::VirtualMailboxMessage message;
		if ( !RanLifeVirtualPop(key, message) ) continue;
		++handled;

		if ( message.code == NET_MSG_GCTRL_PARTY_LURE_TAR &&
			message.payloadSize == sizeof(GLMSG::SNET_PARTY_LURE_TAR) )
		{
			const GLMSG::SNET_PARTY_LURE_TAR* invite =
				reinterpret_cast<const GLMSG::SNET_PARTY_LURE_TAR*>(message.payload);
			if (!RanLifePartyAnswerAllowed(m_RanLifeVirtualSessions,m_RanLifeGMPartyPlans,*pRecord,*invite)) continue;
			GLMSG::SNET_PARTY_LURE_TAR_ANS answer;
			answer.emAnswer = EMPARTY_LURE_OK;
			answer.dwPartyID = invite->dwPartyID;
			answer.dwMasterID = invite->dwMasterID;
			answer.sOption = invite->sOption;
			GLAgentServer::GetInstance().MsgProcess(
				(NET_MSG_GENERIC*)&answer, virtualClientID, gaeaID);
		}
		else if ( message.code == NET_MSG_CHAT_FB &&
			message.payloadSize == sizeof(NET_CHAT_FB) )
		{
			const NET_CHAT_FB* whisper =
				reinterpret_cast<const NET_CHAT_FB*>(message.payload);
			// Answer human whispers once through the normal Agent chat path.
			// Do not auto-answer another virtual actor or two bots could loop.
			if ( whisper->emType == CHAT_TYPE_PRIVATE && whisper->szName[0] &&
				!m_RanLifeVirtualSessions.FindByName(whisper->szName) )
			{
				static const char* replies[] =
				{
					"Hi! I am training right now.",
					"Hello, see you in game.",
					"I am busy farming. Party invite is okay.",
					"Hi! Good luck and have fun."
				};
				NET_CHAT reply;
				reply.emType = CHAT_TYPE_PRIVATE;
				StringCchCopy(reply.szName, CHR_ID_LENGTH+1, whisper->szName);
				StringCchCopy(reply.szChatMsg, CHAT_MSG_SIZE,
					replies[pRecord->identity.charId %
						(sizeof(replies)/sizeof(replies[0]))]);
				GLAgentServer::GetInstance().MsgProcess(
					(NET_MSG_GENERIC*)&reply, virtualClientID, gaeaID);
			}
		}
	}

	// Join one of the server's real scheduled activities in bounded cohorts.
	// The existing event managers retain all level, contribution, capacity,
	// queue and map-transfer validation.
	static DWORD s_dwEventTick = 0;
	static DWORD s_dwEventCursor = 0;
	const DWORD now = GetTickCount();
	if ( (LONG)(now - s_dwEventTick) < 5000 ) return;
	s_dwEventTick = now;
	for ( DWORD checked=0; checked<16; ++checked )
	{
		const DWORD ordinal = s_dwEventCursor++ % RanLife::VIRTUAL_SESSION_LIMIT;
		const RanLife::VirtualSessionRecord* pRecord =
			m_RanLifeVirtualSessions.FindByUser(RANLIFE_VIRTUAL_USER_BASE + ordinal);
		if ( !pRecord || !pRecord->IsReady() ) continue;
		PGLCHARAG pChar = GLAgentServer::GetInstance().GetCharID(
			pRecord->identity.charId);
		if ( !pChar ) continue;
		// Explicit SQL deployments stay on their assigned PvE/town map. Event
		// enrollment is not an implicit permission to move a durable group.
		SRANLIFE_DBDESIRED desired;
		if (ordinal<50 || COdbcManager::GetInstance()->GetRanLifeDesiredState(
			pRecord->identity.userId,desired)!=DB_OK || desired.llRevision>0) continue;

		switch ( ordinal % 3 )
		{
		case 0:
			if ( GLPVPTyrannyAgent::GetInstance().IsRegister() &&
				!GLPVPTyrannyAgent::GetInstance().PlayerDataGet(pChar->m_dwCharID) &&
				!GLPVPTyrannyAgent::GetInstance().PlayerQueueGet(pChar->m_dwCharID) )
				GLPVPTyrannyAgent::GetInstance().RequestPlayerRegister(
					pChar->m_dwCharID, pChar->m_wLevel, TRUE);
			break;
		case 1:
			if ( GLPVPSchoolWarsAgent::GetInstance().IsRegister() &&
				!GLPVPSchoolWarsAgent::GetInstance().PlayerDataGet(pChar->m_dwCharID) &&
				!GLPVPSchoolWarsAgent::GetInstance().PlayerQueueGet(pChar->m_dwCharID) )
				GLPVPSchoolWarsAgent::GetInstance().RequestPlayerRegister(
					pChar->m_dwCharID, pChar->m_wLevel,
					pChar->m_llContributionPoint, TRUE);
			break;
		default:
			if ( GLPVPCaptureTheFlagAgent::GetInstance().IsRegister() &&
				!GLPVPCaptureTheFlagAgent::GetInstance().PlayerDataGet(pChar->m_dwCharID) )
				GLPVPCaptureTheFlagAgent::GetInstance().RequestPlayerRegister(
					pChar->m_dwCharID, pChar->m_wLevel,
					pChar->m_llContributionPoint, TRUE,
					(WORD)(ordinal % CAPTURE_THE_FLAG_TEAM_SIZE));
			break;
		}
	}
}

int CAgentServer::SendClient(DWORD dwClient, LPVOID pBuffer)
{
	// Virtual IDs never fall through to CClientManager; no real socket exists.
	if ( IsRanLifeVirtualClientIDRange(dwClient) )
	{
		return RanLifeVirtualRouteFeedback(dwClient, pBuffer) == RanLife::VIRTUAL_ROUTE_OK ?
			NET_OK : NET_ERROR;
	}

	if (dwClient >= (DWORD) m_nMaxClient || pBuffer == NULL)
	{		
		return NET_ERROR;	
	}
	else
	{
		if (m_pClientManager->IsOnline(dwClient))
		{				
			return m_pClientManager->SendClient(dwClient, pBuffer);
		}
		else
		{			
			return NET_ERROR;
		}
	}
}

// dwClient : Agent's client slot number
int CAgentServer::SendField(
	DWORD dwClient,
	LPVOID pBuffer )
{
	if (dwClient >= (DWORD) m_nMaxClient || pBuffer == NULL)
	{
		return NET_ERROR;
	}
	else
	{
		if (m_pClientManager->IsOnline(dwClient))
		{
			return m_pClientManager->SendField( dwClient+(DWORD) m_nMaxClient, pBuffer );
		}
		else
		{
			return NET_ERROR;
		}
	}
}

void CAgentServer::SendAllClient(LPVOID pBuffer)
{
	DWORD dwMaxClient;
	DWORD dwStartClient;

	dwStartClient = NET_RESERVED_SLOT;
	dwMaxClient = (DWORD) m_nMaxClient;

	CConsoleMessage::GetInstance()->WriteConsole(_T("Message to all player"));

	for (dwStartClient; dwStartClient < dwMaxClient; ++dwStartClient)
	{
		// �������̸� �޽����� ������
		if (m_pClientManager->IsGaming(dwStartClient))		
			SendClient(dwStartClient, pBuffer);
	}
}

void CAgentServer::SendAllClientChannel( LPVOID pBuffer, int nServerChannel)
{
	if ((pBuffer == NULL) || 
		(nServerChannel < 0) || 
		(nServerChannel >= m_nServerChannelNumber))
	{
		CConsoleMessage::GetInstance()->WriteConsole(_T("ERROR:SendAllClientChannel CH:%d"), nServerChannel);
		return;
	}

	DWORD dwMaxClient;
	DWORD dwStartClient;

	dwStartClient = NET_RESERVED_SLOT;
	dwMaxClient = (DWORD) m_nMaxClient;

	CConsoleMessage::GetInstance()->WriteConsole(_T("Message to CH %d players"), nServerChannel);

	for (dwStartClient; dwStartClient < dwMaxClient; dwStartClient++ )
	{
		// �������̰� ä���� ��ġ�Ѵٸ� �޽����� ������.
		if (m_pClientManager->IsGaming(dwStartClient) && 
			m_pClientManager->GetChannel(dwStartClient) == nServerChannel)		
			SendClient(dwStartClient, pBuffer);
	}
}

// ����ڸ� �α׾ƿ� ��Ų��.
//bool CAgentServer::CloseClient(
//	DWORD dwClient )
//{
//	LockOn();
//
//	if (dwClient<0) return false;
//	
//	int		nUserNum = 0;
//	int		nGameTime= 0;
//	int		nChaNum  = 0;
//	DWORD	dwGaeaID = 0;
//	int     nChannel = 0;
//	char*	szUserID = "";
//	bool    bReturn = false;
//
//	// ������ �������
//	if ( dwClient < NET_RESERVED_SLOT )
//	{
//		if ( dwClient == m_dwSession && m_bIsRunning == true )
//		{
//			if ( true == m_pClientManager->CloseClient( m_dwSession ) )
//			{
//				bReturn = true;
//				// Session �������� ����� ����Ǿ���.
//				// �Ϲ����� ��찡 �ƴϴ�.
//				// Session ������ �ٽ� ������ �õ��Ѵ�.
//				CConsoleMessage::GetInstance()->Write(
//					_T("INFO:Session Server Connection was closed. try to reconect") );
//				
//				// ������ ������ ��� �ٷ� �ٽ� ���� �õ� ���� �ʴ´�. Heart Beat���� �ٽ� üũ�ϱ� �����̴�.
//				SessionConnectSndSvrInfo();
//
//				CConsoleMessage::GetInstance()->Write(_T("================================"));
//				CConsoleMessage::GetInstance()->Write(_T("Session Server Connection Closed"));
//				CConsoleMessage::GetInstance()->Write(_T("================================"));				
//			}
//		}
//		else
//		{
//			if ( true == m_pClientManager->CloseClient( dwClient ) )
//			{
//				bReturn = true;
//				// �ʵ弭���� ���� �����
//				CConsoleMessage::GetInstance()->Write(
//					_T("INFO:Field Server Connection was closed. %d"),
//					dwClient );
//				
//				// ������ ����̶�� �ʵ弭���� �ٽ� ����õ��� �Ѵ�.
//				if ( m_bIsRunning == true )
//				{
//					FieldConnectAll();
//				}
//			}
//		}
//	}
//	else if ( dwClient >= NET_RESERVED_SLOT &&
//		      dwClient < (DWORD) m_nMaxClient ) // client ���� ����
//	{
//		bool bAccountPass = false;
//		TCHAR szUserID[GSP_USERID] = {0};
//
//		nUserNum = m_pClientManager->GetUserNum(dwClient);
//		::StringCchCopy( szUserID, GSP_USERID, m_pClientManager->GetUserID(dwClient) );
//		nChannel = m_pClientManager->GetChannel(dwClient);
//
//		if ( nUserNum > 0 )
//		{				
//			nGameTime = m_pClientManager->GetLoginTime(dwClient);
//			dwGaeaID  = m_pClientManager->GetGaeaID(dwClient);
//			nChaNum = m_pClientManager->GetChaNum(dwClient);
//			bAccountPass = m_pClientManager->IsAccountPass(dwClient);
//		}
//
//		if ( true == m_pClientManager->CloseClient(dwClient) )
//		{
//			bReturn = true;
//
//			// ä�� �����ڼ��� ���ҽ�Ų��.
//			DecreaseChannelUser(nChannel);
//			SessionSndSvrCurState();
//
//			if ( nUserNum > 0 )
//			{
//				///////////////////////////////////////////////////////////////////////////
//				// ����ڸ� �α׾ƿ� ��Ų��.
//				// ������ ����� ���¿��� Close �������� logout ��Ų��.
//				if ( bAccountPass  == true)
//				{
//					CUserLogout* pAction5 = new CUserLogout(
//													szUserID, 
//													nUserNum, 
//													nGameTime, 
//													nChaNum,
//													m_nServerGroup,
//													m_nServerNum );
//					COdbcManager::GetInstance()->AddUserJob( (CDbAction*) pAction5 );
//
//					if( m_nServiceProvider == SP_CHINA )
//					{
//						APEX_SERVER::NoticeApexProxy_UserLogout( dwClient, szUserID );
//					}
//				}
//
//				///////////////////////////////////////////////////////////////////////////
//				// ĳ���͸� �����Ѵ�				
//				if (dwGaeaID != GAEAID_NULL)
//				{
//					// ���̾Ƽ��� ĳ���� ��� ����
//					GLAgentServer::GetInstance().ReserveDropOutPC(dwGaeaID); // lock
//					
//					// ĳ���� ���� ��������
//					CSetCharacterOffline* pDBAction3 = new CSetCharacterOffline(nChaNum);
//					COdbcManager::GetInstance()->AddJob(pDBAction3);
//				}
//				else
//				{
//					CConsoleMessage::GetInstance()->WriteConsole(
//															_T("CloseClient[ID:%d] Invalid Gaea ID"),
//															dwClient );
//				}				
//			}
//			
//			// �ʵ弭���� ��������
//			m_pClientManager->CloseField( dwClient );
//		}
//	}
//	else if ( dwClient >= (DWORD) m_nMaxClient &&
//		      dwClient < (DWORD) (m_nMaxClient*2) ) // Field �������� �������
//	{
//		// CConsoleMessage::GetInstance()->Write(_T("INFO:%d Field Server Connection was closed"), dwClient);
//		// m_pClientManager->CloseField(dwClient); // �ʵ弭���� ��������
//
//		if( true == m_pClientManager->CloseField( dwClient ) )
//		{
//			bReturn = true;
//
//			DWORD dwRealID = (DWORD)(dwClient - m_nMaxClient );
//			DWORD dwGaeaID = m_pClientManager->GetClientGaeaID( dwRealID );
//
//			if( dwGaeaID == GAEAID_NULL)
//			{
//				//CConsoleMessage::GetInstance()->Write(
//				//	_T("CloseClient dwGaeaID == GAEAID_NULL!!!") );
//			}
//			else
//			{
//				NET_MSG_GENERIC NetMsg;
//				memcpy( &NetMsg, m_pClientManager->GetNetMsg( dwRealID ), sizeof(NET_MSG_GENERIC) );
//
//				m_pClientManager->ResetConnectionFieldInfo( dwRealID );
//
//				PGLCHARAG pChar = GLAgentServer::GetInstance().GetChar ( dwGaeaID );
//
//				//CConsoleMessage::GetInstance()->Write(
//				//	_T("CloseClient ClientID[%u], GaeaID[%u]"), dwRealID, dwGaeaID );
//
//				if ( pChar && pChar->m_dwNextFieldSvr != FIELDSERVER_MAX )
//				{
//					//	���ο� �ʵ� ������ ������ �Ѵ�.
//					if ( ConnectFieldSvr(	dwRealID, 
//											pChar->m_dwNextFieldSvr, 
//											dwGaeaID,
//											pChar->m_nChannel) == NET_OK )
//					{
//						//	������Ʈ ������ �޽��� ����.
//						GLAgentServer::GetInstance().MsgProcess( &NetMsg, dwRealID, dwGaeaID );
//						//pChar->ResetNextFieldSvr (); //	������ �ʵ弭�� ������ ����.
//					}
//				}
//			}
//		}
//	}
//	else // ��������!
//	{
//		CConsoleMessage::GetInstance()->Write(
//			_T("ERROR:Unknown connection closed") );
//	}
//
//	LockOff();
//	return bReturn;
//}

void CAgentServer::CloseClient( DWORD dwClient )
{
	if (OfflinePlayerClose(dwClient)) return;
	// Logical close must not invoke socket, logout, channel or DB paths.
	if ( IsRanLifeVirtualClientIDRange(dwClient) )
	{
		const RanLife::VirtualSessionRecord* pRecord =
			m_RanLifeVirtualSessions.FindByAgentClient( dwClient );
		if ( pRecord ) RanLifeVirtualTeardown( pRecord->key );
		return;
	}

	int		nUserNum = 0;
	int		nGameTime= 0;
	int		nChaNum  = 0;
	DWORD	dwGaeaID = 0;
	int     nChannel = 0;
	char*	szUserID = "";
	int		nTotalGameTime = 0;
	int		nOfflineTime = 0;
	int		temp = 0;

	LockOn();
	{
		if ((m_pClientManager->IsOnline(dwClient) == false) || (dwClient < 0))
		{
			LockOff();
			return;
		}


		// ������ �������
		if ((dwClient < NET_RESERVED_SLOT) && (dwClient >= 0))
		{
			if (dwClient == NET_RESERVED_SESSION && m_bIsRunning == true)
			{
				// Session �������� ����� ����Ǿ���.
				// �Ϲ����� ��찡 �ƴϴ�.
				// Session ������ �ٽ� ������ �õ��Ѵ�.
				CConsoleMessage::GetInstance()->Write(
					_T("INFO:Session Server Connection was closed. try to reconect") );
				m_pClientManager->CloseClient( NET_RESERVED_SESSION );
				
				// ������ ������ ��� �ٷ� �ٽ� ���� �õ� ���� �ʴ´�. Heart Beat���� �ٽ� üũ�ϱ� �����̴�.
				//SessionConnectSndSvrInfo();

				CConsoleMessage::GetInstance()->Write(_T("================================"));
				CConsoleMessage::GetInstance()->Write(_T("Session Server Connection Failed"));
				CConsoleMessage::GetInstance()->Write(_T("================================"));

			}
			else
			{
				// �ʵ弭���� ���� �����
				CConsoleMessage::GetInstance()->Write(
					_T("INFO:Field Server Connection was closed. try to reconect %d"),
					dwClient );
				m_pClientManager->CloseClient( dwClient );
				// ������ ����̶�� �ʵ弭���� �ٽ� ����õ��� �Ѵ�.
				//if ( m_bIsRunning == true )
				//{
				//	FieldConnectAll();
				//}

			}
		}
		else if ((dwClient >= NET_RESERVED_SLOT) && (dwClient < (DWORD) m_nMaxClient)) // client ���� ����
		{
			nUserNum = m_pClientManager->GetUserNum(dwClient);
			szUserID = m_pClientManager->GetUserID(dwClient);
			nChannel = m_pClientManager->GetChannel(dwClient);

			// ä�� �����ڼ��� ���ҽ�Ų��.
			DecreaseChannelUser(nChannel);

			// ��ϵ� IP ����Ʈ�� �����Ѵ�.
			// SERVER_UTIL::CAddressChecker::GetInstance()->Delete(m_pClientManager->GetClientIP(dwClient));

			// ������ ����� ���¿��� Close �������� logout ��Ų��.
			/*
			if (m_pClientManager->IsAccountPass(dwClient) == true)
			{
				// ����ڸ� �α׾ƿ� ��Ų��.		
				CUserLogoutSimple* pAction1 = new CUserLogoutSimple(szUserID);
				COdbcManager::GetInstance()->AddLogJob((CDbAction*) pAction1);

				CUserLogoutSimple2* pAction2 = new CUserLogoutSimple2(nUserNum);
				COdbcManager::GetInstance()->AddLogJob((CDbAction*) pAction2);				
			}
			*/

			if ( nUserNum > 0 )
			{
				dwGaeaID  = m_pClientManager->GetGaeaID(dwClient);
				nChaNum   = m_pClientManager->GetChaNum(dwClient);

				/*dmk14 level required gametime*/
				/*dmk14 gametime fix char login time based*/
				PGLCHARAG pChar = GLAgentServer::GetInstance().GetChar(dwGaeaID);
				if( pChar && m_pClientManager->GetGainGameTime( dwClient ) )
				{
					
					CTime crtTime = CTime::GetCurrentTime();
					CTime ctrLogin = pChar->m_tLoginTime;
					CTimeSpan ts = crtTime - ctrLogin;

					nGameTime = (INT) ts.GetTotalMinutes();
					CConsoleMessage::GetInstance()->WriteConsole( _T("Character Logout %s(%d) PlayTime(%d)"), pChar->m_szName, pChar->m_dwCharID, (INT) ts.GetTotalMinutes() );
				}

#if defined(_RELEASED) || defined(TW_PARAM) || defined(TH_PARAM) || defined(HK_PARAM) // ***Tracing Log print
				int nTracing = CheckTracingUser( m_pClientManager->GetUserID(dwClient), m_pClientManager->GetUserNum(dwClient) );
				if( nTracing != -1 )
				{
					CDebugSet::ToTracingFile( m_vecTracingData[nTracing].strAccount.c_str(), "Account: [%s], UserNum: [%u], IP: [%s]", 
											  m_pClientManager->GetUserID(dwClient), m_pClientManager->GetUserNum(dwClient), 
											  m_pClientManager->GetClientIP(dwClient) );
					CDebugSet::ToTracingFile( m_vecTracingData[nTracing].strAccount.c_str(), "############ Tracing User Logoff ############" );

					NET_UPDATE_TRACINGCHAR msg;
					m_vecTracingData[nTracing].dwOnLine = FALSE;
					msg.tracingData = m_vecTracingData[nTracing];
					msg.updateNum   = nTracing;
					SendSession( &msg );
				}
#endif
				nGameTime = m_pClientManager->GetLoginTime(dwClient);
				dwGaeaID  = m_pClientManager->GetGaeaID(dwClient);
				nChaNum   = m_pClientManager->GetChaNum(dwClient);
#if defined(VN_PARAM) //vietnamtest%%%
				// ������ �α׿��� �ð�
				CTime lastOffTime = m_pClientManager->GetLastLoginDate(dwClient);
				CTime crtTime	  = CTime::GetCurrentTime();
				// �⵵, ��, ��¥�� �ٸ��� �ʱ�ȭ �Ѵ�.
				if( lastOffTime.GetYear() != crtTime.GetYear() ||
					lastOffTime.GetMonth() != crtTime.GetMonth() ||
					lastOffTime.GetDay() != crtTime.GetDay()  )
				{
					m_pClientManager->SetVTGameTime(dwClient, 0 );
//					CConsoleMessage::GetInstance()->Write( _T("INFO:Vietnam Accumulation Time Init ###Close Client### Last Off Time Month %d, Day %d" ), 
//													lastOffTime.GetMonth(), lastOffTime.GetDay());

					temp = 0;
				}else{
					temp  = m_pClientManager->GetVTGameTime(dwClient);
				}

				CTime tLogin = m_pClientManager->GetLoginTimeEx( dwClient );

				if( tLogin.GetYear() != crtTime.GetYear() ||
					tLogin.GetMonth() != crtTime.GetMonth() ||
					tLogin.GetDay() != crtTime.GetDay()  )

				{
					// �������� ���� �ð� ( �� ) 
					int nMidTime =  ( crtTime.GetHour() * 60 ) + crtTime.GetMinute();

					// nGameTime�� nMidTime���� ũ�ٸ� ����� �ʱ�ȭ�� �̷������ �ʾҴٴ� ����̴�.
					if ( nGameTime > nMidTime )
					{	
						nGameTime = nMidTime;				
					}	

				}

#else
				temp  = m_pClientManager->GetChinaGameTime(dwClient);
#endif 				
				nTotalGameTime = nGameTime+temp;
				nOfflineTime = m_pClientManager->GetChinaOfflineTime(dwClient);

				///////////////////////////////////////////////////////////////////////////
				// ����ڸ� �α׾ƿ� ��Ų��.
				// ������ ����� ���¿��� Close �������� logout ��Ų��.
				if (m_pClientManager->IsAccountPass(dwClient) == true)
				{
					CUserLogout* pAction5 = new CUserLogout(szUserID, 
						nUserNum, 
						nGameTime, 
						nChaNum,
						m_nServerGroup,
						m_nServerNum,
						nTotalGameTime,
						nOfflineTime);
					COdbcManager::GetInstance()->AddLogJob((CDbAction*) pAction5);

#if defined( CH_PARAM ) || defined ( HK_PARAM ) || defined ( TW_PARAM ) //|| defined ( _RELEASED ) // Apex ����
					if( m_nServiceProvider == SP_CHINA || m_nServiceProvider == SP_TAIWAN )
//						|| m_nServiceProvider == SP_MINCOMS )
					{
						APEX_SERVER::NoticeApexProxy_UserLogout( dwClient, szUserID );
					}
#endif

#if defined ( JP_PARAM ) //  || defined( _RELEASED ) // �Ϻ� WhiteRock���� ���
					//m_CWhiteRock.SendLogoutXML( m_pClientManager->JPGetUUID(dwClient) );
						CAgentJapnaWRLogout* pAction = new CAgentJapnaWRLogout(
																	m_pClientManager->JPGetUUID(dwClient) );

					COdbcManager::GetInstance()->AddWebJob((CDbAction*) pAction);
#endif
				}

				///////////////////////////////////////////////////////////////////////////
				// ĳ���͸� �����Ѵ�				
				if (dwGaeaID != GAEAID_NULL)
				{
					// ���̾Ƽ��� ĳ���� ��� ����
					GLAgentServer::GetInstance().ReserveDropOutPC(dwGaeaID); // lock

					// ĳ���� ���� �������� 
					CSetCharacterOffline* pDBAction3 = new CSetCharacterOffline(m_pClientManager->GetChaNum(dwClient));
					COdbcManager::GetInstance()->AddJob(pDBAction3);
				}
				else
				{
					CConsoleMessage::GetInstance()->WriteConsole( _T("ERROR:%d Invalid Gaea ID"), dwClient );
//					CConsoleMessage::GetInstance()->Write( _T("ERROR:%d Invalid Gaea ID"), dwClient );
				}				

			}
			m_pClientManager->CloseClient(dwClient); // Ŭ���̾�Ʈ�� ��������
			m_pClientManager->CloseField (dwClient); // �ʵ弭���� ��������			

			SessionSndSvrCurState();

			// ���� ���� Reached Max Client �����̸�...
			if( m_bReachedMAX )
			{
				CConsoleMessage::GetInstance()->Write( _T("########### CloseClient Run2 %d ########### "), dwClient );
				m_bReachedMAX = FALSE;
			}

		}
		else if ((dwClient >= (DWORD) m_nMaxClient) && (dwClient < (DWORD) (m_nMaxClient*2))) // Field �������� �������
		{
			// CConsoleMessage::GetInstance()->Write(_T("INFO:%d Field Server Connection was closed"), dwClient);
			// m_pClientManager->CloseField(dwClient); // �ʵ弭���� ��������
		}
		else // ��������!
		{
			CConsoleMessage::GetInstance()->Write(_T("ERROR:Unknown reason connection close"));
		}


		

	}

	LockOff();
}

bool CAgentServer::IsFieldOnline(DWORD dwClient)
{
    return m_pClientManager->IsFieldOnline(dwClient);
}

bool CAgentServer::IsSlotOnline ( DWORD dwClient )
{
	return m_pClientManager->IsOnline(dwClient);
}

void CAgentServer::CloseField(
	DWORD dwClient )
{
    if ((dwClient >= (DWORD) m_nMaxClient) && (dwClient < (DWORD) (m_nMaxClient*2)))
    {
		m_pClientManager->CloseField(dwClient-m_nMaxClient);
    }
    else
    {
        m_pClientManager->CloseField(dwClient);
    }
}

int CAgentServer::ConnectFieldSvr(
	DWORD dwClient,
	int nFieldServer,
	DWORD dwGaeaID,
	int nServerChannel )
{
	return m_pClientManager->ConnectFieldServer ( dwClient, nFieldServer, dwGaeaID, nServerChannel );
}

int CAgentServer::ExecuteCommand(char* strCmd)
{
	// ��ū���� �и��� �и���.
	// space
	char seps[]   = " ";
	char *token;
	
	// Establish string and get the first token
	token = strtok(strCmd, seps);
	while (token != NULL)
	{
		if (strcmp(token, "life") == 0)
		{
			char* action = strtok(NULL, seps);
			if (!action || strcmp(action, "help") == 0)
			{
				CConsoleMessage::GetInstance()->Write(
					"RanLife Agent: life online <count 1-500> | offline | status");
				return 0;
			}
			if (strcmp(action, "online") == 0)
			{
				char* countText = strtok(NULL, seps);
				char* countEnd = NULL;
				unsigned long countValue = countText ? strtoul(countText, &countEnd, 10) : 0;
				RanLife::UInt32 count = (RanLife::UInt32)countValue;
				if (!countText || !countEnd || *countEnd != 0 || count == 0 ||
					count > RanLife::VIRTUAL_SESSION_LIMIT || strtok(NULL, seps))
				{
					CConsoleMessage::GetInstance()->Write(
						"RanLife Agent online: invalid count (1-500)");
					return 0;
				}
				SRANLIFE_AGENT_ADMIN_LOCAL request(
					RANLIFE_AGENT_ADMIN_ONLINE, count);
				return InsertLocalMsg(0, &request);
			}
			if (strcmp(action, "offline") == 0 && !strtok(NULL, seps))
			{
				SRANLIFE_AGENT_ADMIN_LOCAL request(
					RANLIFE_AGENT_ADMIN_OFFLINE, 0);
				return InsertLocalMsg(0, &request);
			}
			if (strcmp(action, "status") == 0 && !strtok(NULL, seps))
			{
				SRANLIFE_AGENT_ADMIN_LOCAL request(
					RANLIFE_AGENT_ADMIN_STATUS, 0);
				return InsertLocalMsg(0, &request);
			}
			CConsoleMessage::GetInstance()->Write(
				"RanLife Agent: life online <count 1-500> | offline | status");
			return 0;
		}
		if (strcmp(token, "print_ip") == 0)
		{
			// SERVER_UTIL::CAddressChecker::GetInstance()->Save();
			return 0;
		}
		if (strcmp(token, "print_freeslot") == 0)
		{
			m_pClientManager->SaveFreeSlot();			
			return 0;
		}
		if (strcmp(token, "print_info") == 0)
		{
			// SERVER_UTIL::CAddressChecker::GetInstance()->Save();
			m_pClientManager->SaveFreeSlot();
			return 0;
		}		
		// ���� ä�� �޽���, global
		if (strcmp(token, "chat") == 0)
		{
			token = strtok(NULL, seps);
			if (token)
			{
				MsgSndChatGlobal(token);
				return 0;
			}
			else
			{
				return 0;
			}
		}
		//	Memo :	PROFILE ���.
		if( strcmp(token, "profile_on") == 0 )
		{
			g_bProfile = TRUE;
			CConsoleMessage::GetInstance()->Write("PROFILE ON");
			return 0;
		}
		//	Memo :	PROFILE ������.
		if( strcmp(token, "profile_off") == 0 )
		{
			g_bProfile = FALSE;
			CConsoleMessage::GetInstance()->Write("PROFILE OFF");
			return 0;
		}

		if (strcmp(token, "ipfilter_add_block") == 0)
		{
			token = strtok(NULL, seps);
			if (token){
				CIPFilter::GetInstance()->AddIPBlock( std::string(token), true );
				return 0;
			}else{
				return 0;
			}
		}

		if (strcmp(token, "ipfilter_add_known") == 0)
		{
			token = strtok(NULL, seps);
			if (token){
				CIPFilter::GetInstance()->AddIPKnown( std::string(token), true );
				return 0;
			}else{
				return 0;
			}
		}

		if (strcmp(token, "ipfilter_del_block") == 0)
		{
			token = strtok(NULL, seps);
			if (token){
				CIPFilter::GetInstance()->RemoveIPBlock( std::string(token), true );
				return 0;
			}else{
				return 0;
			}
		}

		if (strcmp(token, "ipfilter_del_known") == 0)
		{
			token = strtok(NULL, seps);
			if (token){
				CIPFilter::GetInstance()->RemoveIPKnown( std::string(token), true );
				return 0;
			}else{
				return 0;
			}
		}

		if( strcmp(token, "ipfilter_save") == 0 )
		{
			CIPFilter::GetInstance()->DoListSave();
			return 0;
		}

		//iplimit
		if( strcmp(token, "iplimit_on") == 0 )
		{
			if ( m_pClientManager ){
				/*dmk14 blocker*/
				m_pClientManager->IPSetClientMax( CCfg::GetInstance()->GetIPClientMax(), true );
			}
			return 0;
		}

		if( strcmp(token, "iplimit_off") == 0 )
		{
			if ( m_pClientManager ){
				m_pClientManager->IPSetClientMax(0);
			}
			return 0;
		}

		if (strcmp(token, "iplimit_ip_remove") == 0)
		{
			token = strtok(NULL, seps);
			if (token){
				if ( m_pClientManager ){
					m_pClientManager->IPRemove( std::string(token) );
				}
				return 0;
			}else{
				return 0;
			}
		}

		if (strcmp(token, "iplimit_ip_clear") == 0)
		{
			if ( m_pClientManager ){
				m_pClientManager->IPClear();	
			}

			return 0;
		}

		if (strcmp(token, "iplimit_exclude_add") == 0)
		{
			token = strtok(NULL, seps);
			if (token){
				if ( m_pClientManager ){
					m_pClientManager->IPAddExcluded( std::string(token) );
				}

				return 0;
			}else{
				return 0;
			}
		}

		if (strcmp(token, "iplimit_exclude_del") == 0)
		{
			token = strtok(NULL, seps);
			if (token){
				if ( m_pClientManager ){
					m_pClientManager->IPRemoveExcluded( std::string(token) );
				}

				return 0;
			}else{
				return 0;
			}
		}

		// Get next token
		token = strtok(NULL, seps);
	}	
	return 0;
}

void CAgentServer::InitUserLoginState()
{
	int nServerGroup	= 0;
//	int nServerNumber	= 0;

	nServerGroup	= CCfg::GetInstance()->GetServerGroup();
//	nServerNumber	= CCfg::GetInstance()->GetServerNumber();

//	CUserLogoutSvr* pAction = new CUserLogoutSvr( nServerGroup, nServerNumber );
//		COdbcManager::GetInstance()->AddLogJob((CDbAction*) pAction);
	COdbcManager::GetInstance()->AllServerUserLogout(m_nServerGroup);
}

int CAgentServer::CheckTracingUser( const char *pUserAccount, const int nUserNum )
{

	int i;
	for( i = 0; i < m_vecTracingData.size(); i++ )
	{
		STracingData data = m_vecTracingData[i];
		if( strcmpi( data.strAccount.c_str(), pUserAccount ) == 0 ||
			data.dwUserNum  == nUserNum )
		{
			return i;
		}
	}

	return -1;
}

void CAgentServer::RecvMsgProcess()
{
	MSG_LIST* pMsg = NULL;	

	// Flip Messge Queue
	m_pRecvMsgManager->MsgQueueFlip();

	// Get Messages and Processing message
	pMsg = m_pRecvMsgManager->GetMsg();
	while (pMsg != NULL)
	{
		// �޽��� ó��
		MsgProcess(pMsg);					
		pMsg = m_pRecvMsgManager->GetMsg(); // �����޽��� ��������
	}

}

void CAgentServer::AgentSrvHeartBeatCheck( DWORD dwUdpateTime )
{
	DWORD dwCurrentTime	= timeGetTime();
	DWORD dwN               = 0;	           // ���޻���� ���Ӳ��⸦ ���� ���� ����
	/////////////////////////////////////////////////////////////////////////////
	// User Connection Check
	if ((dwCurrentTime - m_dwHeartBeatTime) > SESSION_CHECK_TIME)
	{
		if ( m_bHeartBeat )
		{	
			NET_HEARTBEAT_SERVER_REQ HeartbeatServerRequest;

			// Session Server Connection Check
			if( m_pClientManager->IsOnline( NET_RESERVED_SESSION ) )
			{
				m_pClientManager->ResetHeartBeat( NET_RESERVED_SESSION );
				SendSession( &HeartbeatServerRequest );
			}
			else
			{
				CConsoleMessage::GetInstance()->Write(_T("================================"));
				CConsoleMessage::GetInstance()->Write(_T("Session Server Connection Failed"));
				CConsoleMessage::GetInstance()->Write(_T("Reconnecting Session Server."));
				CConsoleMessage::GetInstance()->Write(_T("================================"));

				//SessionReconnect();
				SessionConnectSndSvrInfo();
			}

			// Field Server Connection Check
			// ������ ä�� ������ �ʵ弭�� ������ �����´�.
			int nMaxFiledNumber = CCfg::GetInstance()->GetMaxFieldNumber();
			for ( int nChannel=0; nChannel<m_nServerChannelNumber; nChannel++ )
			{
				for ( int nFieldNumber=0; nFieldNumber <= nMaxFiledNumber; nFieldNumber++ )
				{
					DWORD dwFieldSlotNumber = nChannel*MAX_CHANNEL_NUMBER+nFieldNumber;
					m_pClientManager->ResetHeartBeat( dwFieldSlotNumber );
					SendClient( dwFieldSlotNumber, &HeartbeatServerRequest );
				}
			}
		}
		else
		{
			// Session Check
			if ( true == m_pClientManager->IsOnline( NET_RESERVED_SESSION ) &&
				false == m_pClientManager->CheckHeartBeat( NET_RESERVED_SESSION ) )
			{
				CloseClient( NET_RESERVED_SESSION );
			}

			// Field Server Connection Check
			// ������ ä�� ������ �ʵ弭�� ������ �����´�.
			int nMaxFiledNumber = CCfg::GetInstance()->GetMaxFieldNumber();
			for ( int nChannel=0; nChannel<m_nServerChannelNumber; nChannel++ )
			{
				for ( int nFieldNumber=0; nFieldNumber <= nMaxFiledNumber; nFieldNumber++ )
				{
					DWORD dwFieldSlotNumber = nChannel*MAX_CHANNEL_NUMBER+nFieldNumber;
					if ( true == m_pClientManager->IsOnline( dwFieldSlotNumber ) &&
						false == m_pClientManager->CheckHeartBeat( dwFieldSlotNumber ) )
					{
						CloseClient( dwFieldSlotNumber );
					}							
				}
			}
		}

		if (m_bGameGuardInit == true && m_bGameGuardAuth ==true)
		{
			// GameGuard Check
			if (m_bHeartBeat)
			{
				CConsoleMessage::GetInstance()->WriteInfo(_T("Send GameGuardAuth Request"));
				// ���Ӱ��� ������ �޽���
				NET_GAMEGUARD_AUTH nga;
				for (dwN = NET_RESERVED_SLOT; dwN < m_nMaxClient; ++dwN)
				{
					if ( IsRanLifeVirtualClient(dwN) ) continue;
					m_pClientManager->ResetHeartBeat( dwN );
					MsgSndGameGuard( dwN, nga );
				}
			}
			else
			{
				CConsoleMessage::GetInstance()->WriteInfo(_T("Check GameGuardAuth"));
				DWORD dwResult = 0;
				for (dwN = NET_RESERVED_SLOT; dwN < m_nMaxClient; ++dwN)
				{
					if ( IsRanLifeVirtualClient(dwN) ) continue;
					if (m_pClientManager->IsOnline(dwN))
					{
						dwResult = m_pClientManager->nProtectCheckAuthAnswer( dwN );
						if (dwResult != 0 && false == m_pClientManager->CheckHeartBeat(dwN) )
						{

							WriteNprotectLog( dwN, dwResult );
							CloseClient(dwN);
						}
					}
				}
			}
		}
		else
		{
			// Hearbeat Check
			if (m_bHeartBeat)
			{	
				CConsoleMessage::GetInstance()->WriteInfo(_T("Send Heartbeat Request"));

				NET_HEARTBEAT_CLIENT_REQ HeartbeatClientRequest;

				for ( dwN = NET_RESERVED_SLOT; dwN < m_nMaxClient; ++dwN )
				{
					if ( IsRanLifeVirtualClient(dwN) ) continue;
					// �¶��� �����ΰ��
					if (m_pClientManager->IsOnline( dwN ))
					{
						m_pClientManager->ResetHeartBeat( dwN );
						SendClient( dwN, &HeartbeatClientRequest );								
						/*
						if (m_pClientManager->IsFieldOnline(dwN))
						SendField(dwN, &nmg);
						*/
					}
				}
			}
			else
			{
				CConsoleMessage::GetInstance()->WriteInfo(_T("Check Heartbeat"));
				for ( dwN = NET_RESERVED_SLOT; dwN < m_nMaxClient; ++dwN )
				{	
					if ( IsRanLifeVirtualClient(dwN) ) continue;
					if ( true == m_pClientManager->IsOnline(dwN) &&
						false == m_pClientManager->CheckHeartBeat(dwN) )
					{
						CloseClient(dwN);
					}
				}
			} // bHeartBeat
		}
		m_bHeartBeat = !m_bHeartBeat;
		m_dwHeartBeatTime = dwCurrentTime;
	} // HeartBeat check time

}

void CAgentServer::UpdateClientState()
{
	///////////////////////////////////////////////////////////////////////
	// ��Ʈ�� �� 12�ð� ������ ��ü �ð��� �ʱ�ȭ ��
#if defined(VN_PARAM) //vietnamtest%%%
	{
		CTime crtTime = CTime::GetCurrentTime();
		if( m_VietnamPresetTime.GetDay() != crtTime.GetDay() ||
			m_VietnamPresetTime.GetMonth() != crtTime.GetMonth() ||
			m_VietnamPresetTime.GetYear() != crtTime.GetYear()  )
		{
			DWORD dwGaeaID;
			m_VietnamPresetTime	= CTime::GetCurrentTime();

			for (DWORD dwVNCount = NET_RESERVED_SLOT; dwVNCount < m_nMaxClient; ++dwVNCount)
			{
				if( m_pClientManager->IsOnline(dwVNCount) )
				{
					dwGaeaID = m_pClientManager->GetGaeaID(dwVNCount);
					PGLCHARAG pChar = GLAgentServer::GetInstance().GetChar(dwGaeaID);

					// �κ� ������� pChar�� ���̴�. 
					m_pClientManager->SetVTGameTime(dwVNCount,0);
					m_pClientManager->SetLoginTime(dwVNCount);

					if( pChar == NULL )
					{
						CConsoleMessage::GetInstance()->Write( _T("ERROR:pChar Is Null.. dwGaeaID %d, dwVNCount %d VTGameTime %d"), 
							dwGaeaID, dwVNCount, m_pClientManager->GetVTGameTime(dwVNCount) );
						continue;
					}

					pChar->m_sVietnamSystem.gameTime   = 0;
					pChar->m_sVietnamSystem.loginTime  = m_VietnamPresetTime.GetTime();
				}
			} 

			GLMSG::SNETPC_VIETNAM_ALLINITTIME NetMsg;
			NetMsg.initTime = m_VietnamPresetTime.GetTime();
			//					GLAgentServer::GetInstance().MsgProcess( &NetMsg );
			SendAllChannel ( &NetMsg );
			CConsoleMessage::GetInstance()->Write( _T("INFO:-=-=-=-=Init Vietnam Time=-=-=-=-=-") );
		}	
	}

#endif
}

void CAgentServer::PrintDebugMsg( DWORD dwUdpateTime )
{
	DWORD dwCurrentTime = timeGetTime();
	///////////////////////////////////////////////////////////////////////
	// ������ ����
	if ((dwCurrentTime - m_dwFrameTime) >= dwUdpateTime )
	{		
		// DB ��������				
		// COdbcManager::GetInstance()->CheckConnection();

		float fFrame = ((float)((m_dwFrameCount * dwUdpateTime) /(float)(timeGetTime() - m_dwFrameTime)));			
		m_dwFrameCount = 0;				

		// ���� ����ڼ� ���÷���

		// ������ ���� ���÷���
		CConsoleMessage::GetInstance()->WriteInfo(
			_T("Update %d FPS Avg %d msec User %d/%d"),
			(int) (fFrame/(dwUdpateTime/1000)),
			(int) (dwUdpateTime/fFrame),
			(int) m_pClientManager->GetCurrentClientNumber(),
			(int) m_pClientManager->GetMaxClient() );

		// ��Ŷ ó���� ���÷���
		CConsoleMessage::GetInstance()->WriteInfo(
			_T("In Packet Count %d/sec Traffic %d(bytes)/sec"),
			(int) (m_pClientManager->getInPacketCount() / (dwUdpateTime/1000)),
			(int) (m_pClientManager->getInPacketSize() / (dwUdpateTime/1000)) );

		CConsoleMessage::GetInstance()->WriteInfo(
			_T("Out Packet Count %d/sec Traffic %d(bytes)/sec"),
			(int) (m_pClientManager->getOutPacketCount() / (dwUdpateTime/1000)),
			(int) (m_pClientManager->getOutPacketSize() / (dwUdpateTime/1000)) );

		CConsoleMessage::GetInstance()->WriteInfo(
			_T("Compress Count %d/sec Traffic %d(bytes)/sec"),
			(int) (m_pClientManager->getOutCompressCount() / (dwUdpateTime/1000)),
			(int) (m_pClientManager->getOutCompressSize() / (dwUdpateTime/1000)) );

		// Message Queue / IOCP �޸� ��뷮 ���÷���
		//CConsoleMessage::GetInstance()->WriteInfo(
		//	_T("Msg Queue Size %d Send %d Recv %d"), 
		//	m_pRecvMsgManager->m_pMsgBack->GetCount(),
		//	m_pClientManager->getSendUseCount(),
		//	m_pClientManager->getRecvUseCount() );
		CConsoleMessage::GetInstance()->WriteInfo(
			_T("Msg Queue Size %d Send %d/%d Recv %d/%d"), 
			m_pRecvMsgManager->m_pMsgBack->GetCount(),
			m_pSendIOCP->GetUseCount(),
			m_pSendIOCP->GetUnUseCount(),
			m_pRecvIOCP->GetUseCount(),
			m_pRecvIOCP->GetUnUseCount() );

		// ä�κ� ����ڼ� ���÷���
		CConsoleMessage::GetInstance()->WriteInfo(
			_T("CH[%d %d %d %d %d %d %d %d %d %d]"),
			m_ChannelUser[0],
			m_ChannelUser[1],
			m_ChannelUser[2],
			m_ChannelUser[3],
			m_ChannelUser[4],
			m_ChannelUser[5],
			m_ChannelUser[6],
			m_ChannelUser[7],
			m_ChannelUser[8],
			m_ChannelUser[9] );

		//				CConsoleMessage::GetInstance()->Write( _T("INFO:Channel User Number: %d deqIDSize : %d CurrentClientNum : %d "), 
		//														m_ChannelUser[0],
		//														m_pClientManager->m_deqSleepCID.size(),	m_pClientManager->GetCurrentClientNumber() );

		//stats line
		CConsoleMessage::GetInstance()->WriteStats( _T("IPFILTER IPKnown :%u KnownRef:%I64u"),
			CIPFilter::GetInstance()->GetIPKnownNum(), CIPFilter::GetInstance()->GetRefKnown() );

		CConsoleMessage::GetInstance()->WriteStats( _T("IPFILTER IPBlock :%u BlockRef:%I64u"),
			CIPFilter::GetInstance()->GetIPBlockNum(), CIPFilter::GetInstance()->GetRefBlocked() );

		//iplimit
		CConsoleMessage::GetInstance()->WriteStats( _T("IPLIMIT IP:%u Client:%u Excluded:%u Denied:%I64u"),
			m_pClientManager->IPGetCount(), m_pClientManager->IPGetTotalClient(), 
			m_pClientManager->IPGetExcludedCount(), m_pClientManager->IPGetDenyNum());

		CConsoleMessage::GetInstance()->WriteStats( _T("INSTANCE %u"), 
			GLAgentServer::GetInstance().GetInstantMapNum2() );

		CConsoleMessage::GetInstance()->WriteStats( _T("..") );
		CConsoleMessage::GetInstance()->WriteStats( _T(".") );

		// ��Ŷī���� ����
		m_pClientManager->resetPacketCount();

		m_dwFrameTime = timeGetTime();
	}
	else
	{
		m_dwFrameCount++;
	}	
}

void CAgentServer::EndUpdateThread()
{
	// Last db action
	COdbcManager::GetInstance()->SetAllCharacterOffline(); // ��� ĳ���͸� ������������ �����.
	COdbcManager::GetInstance()->AllServerUserLogout(m_nServerGroup);
	CDbExecuter::GetInstance()->ExecuteJobLast();
	CLogDbExecuter::GetInstance()->ExecuteJobLast();
	CUserDbExecuter::GetInstance()->ExecuteJobLast();
	CWebDbExecuter::GetInstance()->ExecuteJobLast();
	CConsoleMessage::GetInstance()->Write(_T("= Last Database Job Executed"));

	TRACE ( "[UpdateProc End]\n" );

	//	������Ʈ ������ �����.
	CloseHandle( m_hUpdateThread );
	m_hUpdateThread = NULL;
	m_bUpdateEnd	= true;
}

void CAgentServer::IPFilterCleanIP( std::string _strIP )
{
	if ( !m_pClientManager )	return;
	if ( !_strIP.size() )		return;

	for( int i=NET_RESERVED_SLOT; i<m_nMaxClient; ++i )
	{
		if( !m_pClientManager->IsOnline(i) )	continue;

		std::string strClientIP = m_pClientManager->GetClientIP( i );
		if ( !strClientIP.size() )	continue;

		if ( strClientIP.compare( _strIP ) == 0)
		{
			// Do not drop players already in-game on this IP (caf?/NAT collateral).
			if ( m_pClientManager->GetChaNum( i ) > 0 )
				continue;
			if ( m_pClientManager->GetGaeaID( i ) != GAEAID_NULL )
				continue;

			CConsoleMessage::GetInstance()->Write(_T("IPFILTER Drop Client:%d IP:%s"), i, _strIP.c_str());
			CloseClient( i );
		}
	}
}

//! -----------------------------------------------------------------------
//! I/O operation memory
//int CAgentServer::StopIOCPList()
//{
//	/*
//	DWORD dwCount = 0;
//	
//	dwCount = m_pClientManager->getSendUseCount();
//
//	for (DWORD i=0; i<dwCount; ++i)
//	{
//		::PostQueuedCompletionStatus(
//			m_hIOServer,
//			0,
//			m_dwCompKey,
//			NULL );
//	}
//	Sleep( 1000 );
//
//	nCount = m_pSendIOCP->GetUseCount();
//	for (int i=0; i<nCount; i++) 
//	{
//		::PostQueuedCompletionStatus(m_hIOServer,
//							0,
//							m_dwCompKey, 
//							NULL);
//	}
//	Sleep( 1000 );
//	*/
//
//	return NET_OK;
//}

/*
PER_IO_OPERATION_DATA* CAgentServer::getSendIO(
	DWORD dwClient )
{
	return m_pClientManager->getSendIO( dwClient );
}

PER_IO_OPERATION_DATA* CAgentServer::getRecvIO(
	DWORD dwClient )
{
	return m_pClientManager->getRecvIO( dwClient );
}

void CAgentServer::releaseSendIO(
	DWORD dwClient,
	PER_IO_OPERATION_DATA* pData )
{
	m_pClientManager->releaseSendIO( dwClient, pData );
}

void CAgentServer::releaseRecvIO(
	DWORD dwClient,
	PER_IO_OPERATION_DATA* pData )
{
	m_pClientManager->releaseRecvIO( dwClient, pData );
}

void CAgentServer::releaseIO(
	DWORD dwClient,
	PER_IO_OPERATION_DATA* pData )
{
	if (NULL != pData)
	{
		if (NET_SEND_POSTED == pData->OperationType)
		{
			releaseSendIO( dwClient, pData );
		}
		else
		{
			releaseRecvIO( dwClient, pData );
		}
	}
}
*/
