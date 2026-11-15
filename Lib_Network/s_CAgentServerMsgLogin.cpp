#include "stdafx.h"
#include "s_CAgentServer.h"
#include "s_CCfg.h"
#include "UFExeCRC.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

/**
* ทฮฑืภฮ ธฝรม๖
* Thailand
* id / pwd ภิทยฝร
*/
void CAgentServer::ThaiMsgLogin (MSG_LIST* pMsg)
{
	if (m_nServiceProvider != SP_THAILAND || pMsg == NULL) return;

	// ภฬนฬ ภฮม๕ม฿ภำ...
	if (m_pClientManager->IsAccountPassing (pMsg->dwClient) == true)
	{
		return;
	}
	else // ภฮม๕ม฿ภธทฮ ผผฦร
	{
		m_pClientManager->SetAccountPassing (pMsg->dwClient, true);
	}

	THAI_NET_LOGIN_DATA* tnld = NULL;
	DWORD dwFlags    = 0;
	DWORD dwSndBytes = 0;
	DWORD dwClient   = 0;

	dwClient = pMsg->dwClient;

	tnld = reinterpret_cast<THAI_NET_LOGIN_DATA *> (pMsg->Buffer);

	/// Tea พหฐํธฎต๋ภธทฮ ฑณรผ
	/// 2005-11-15 Jgkim
	
	/*
	char* pBuffer = (char*) tnld;
	CRYPT_KEY ck;
	ck = m_pClientManager->GetCryptKey (dwClient);
	m_Bit.buf_decode (pBuffer+sizeof(NET_MSG_GENERIC), 
					  (tnld->nmg.dwSize)-sizeof(NET_MSG_GENERIC),
					  ck.nKeyDirection,
					  ck.nKey);
	*/
	m_Tea.decrypt( tnld->szUserid, USR_ID_LENGTH+1 );
	m_Tea.decrypt( tnld->szPassword, USR_PASS_LENGTH+1 );
	
	// มขผำวฯทมดย รคณฮ ฐหป็
	int nChannel = tnld->nChannel;

	// รคณฮ น๘ศฃฐก ฟรนูธฅม๖ ฐหป็วัดู.
	if (nChannel < 0 || nChannel >= m_nServerChannelNumber)
	{
		NET_LOGIN_FEEDBACK_DATA	nlfd;
		nlfd.nmg.nType = NET_MSG_LOGIN_FB;
		nlfd.nResult   = EM_LOGIN_FB_CH_FULL; // รคณฮภฬ Full ภฬถ๓ฐํ ธฝรม๖ธฆ บธณฝดู.
		SendClient (dwClient, &nlfd); // ฐแฐ๚ภผ
//		CloseClient (dwClient); // มขผำมพทแ

		CConsoleMessage::GetInstance()->WriteConsole(
			_T("ERROR:MsgLogIn Invalid Channel Number (Channel:%d)"),
			nChannel );
		return;
	}

	// วุด็ รคณฮภป มถป็วุผญ full ภฮม๖ ฐหป็วุพ฿ วัดู.
	if (IsChannelFull (nChannel) == true)
	{
		// วุด็ รคณฮภฬ full ภฬธ้ ฟฌฐแภป ฒ๗พ๎พ฿ วัดู.
		// Full ภฯ ฐๆฟ์ รณธฎวัดู.
        NET_LOGIN_FEEDBACK_DATA	nlfd;
		nlfd.nmg.nType = NET_MSG_LOGIN_FB;
		nlfd.nResult   = EM_LOGIN_FB_CH_FULL;
		SendClient (dwClient, &nlfd); // ฐแฐ๚ภผ
//		CloseClient (dwClient); // มขผำมพทแ
		CConsoleMessage::GetInstance()->Write(
			_T("CH(%d) is FULL"),
			nChannel );
		return;
	}
	else
	{
		if (m_pClientManager->GetChannel (dwClient) == -1) // ฝลฑิมขผำภฺ
		{
			// วุด็ รคณฮ ภฏภ๚ผ๖ธฆ 1 ม๕ฐกฝรลฒดู.
			IncreaseChannelUser (nChannel);
			// ลฌถ๓ภฬพ๐ฦฎฟก รคณฮน๘ศฃธฆ ผผฦรวัดู.
			m_pClientManager->SetChannel (dwClient, nChannel);
		}
		else // ฑโมธมขผำภฺ
		{
		}
	}

	// ป็ฟ๋ภฺ id ผผฦร
	m_pClientManager->SetUserID (dwClient, tnld->szUserid);		
	
	// ภฮม๕ล๋ฐ๚ ฝวฦะ ผผฦร
	m_pClientManager->SetAccountPass (dwClient, false); 

	// DB ฟก ภฮม๕ฟไรป
	CAgentThaiUserCheck* pAction = new CAgentThaiUserCheck (tnld->szUserid, 
										                    tnld->szPassword,
												            m_pClientManager->GetClientIP(dwClient),
												            m_nServerGroup,
										                    m_nServerNum,
										                    0,
										                    dwClient);
	
	COdbcManager::GetInstance()->AddUserJob ((CDbAction*) pAction);
}

void CAgentServer::ThaiMsgLogInBack( NET_LOGIN_FEEDBACK_DATA2* nlfd2 )
{
	if (ProtectOfflineLoginBack(nlfd2)) return;
	NET_LOGIN_FEEDBACK_DATA	nlfd;

	nlfd.nmg.nType = NET_MSG_LOGIN_FB;
	
	DWORD dwClient = (DWORD) nlfd2->nClient;
	DWORD dwSndBytes = 0;
	int	nUserNum   = 0;		

    // ทฮฑืภฮ ผบฐ๘
	if (nlfd2->nResult == EM_LOGIN_FB_SUB_OK)
	{
		// ทฮฑืภฮ ผบฐ๘ภฬฐํ ฟยถ๓ภฮภฬฐํ IP, ID ฐก ตฟภฯวาถง...
		if ( (m_pClientManager->IsOnline(dwClient) == true) &&
			 (strcmp(m_pClientManager->GetClientIP(dwClient), nlfd2->szIp) == 0) &&
			 (strcmp(m_pClientManager->GetUserID(dwClient),   nlfd2->szUserid) == 0))
		{
			nlfd.nResult    = nlfd2->nResult;

			if (nlfd2->uChaRemain     > MAX_CHAR_LENGTH)
			{
				CConsoleMessage::GetInstance()->Write(_T("uChaRemain Error : %hu"),nlfd2->uChaRemain);	
				nlfd2->uChaRemain     = 0;
			}
			if (nlfd2->uChaTestRemain > MAX_CHAR_LENGTH)
			{
				CConsoleMessage::GetInstance()->Write(_T("uChaTestRemain Error : %hu"),nlfd2->uChaTestRemain);	
				nlfd2->uChaTestRemain = 0;
			}

			nlfd.uChaRemain = nlfd2->uChaRemain;

			m_pClientManager->SetAccountPass  ( dwClient, true );
			m_pClientManager->SetUserNum      ( dwClient, nlfd2->nUserNum );       // ภฏภ๚น๘ศฃ
			m_pClientManager->SetLoginTime    ( dwClient );                        // ทฮฑืภฮ ฝรฐฃ
			m_pClientManager->SetUserType     ( dwClient, nlfd2->nUserType );      // ภฏภ๚ลธภิผผฦร
			m_pClientManager->SetChaRemain	  ( dwClient, nlfd2->uChaRemain );     // ธธต้ผ๖ ภึดย ฤณธฏลอ ฐนผ๖
			m_pClientManager->SetChaTestRemain( dwClient, nlfd2->uChaTestRemain ); // ลืฝบฦฎ ผญน๖ฟกผญ ธธต้ ผ๖ ภึดย ฤณธฏลอ ฐนผ๖
			m_pClientManager->SetPremiumDate  ( dwClient, nlfd2->tPremiumTime );   // วมธฎนฬพ๖ ผญบ๑ฝบ ฑโฐฃ
			m_pClientManager->SetChatBlockDate( dwClient, nlfd2->tChatBlockTime ); // รคฦร บํทฯ ฑโฐฃ
			m_pClientManager->ThaiSetFlag     ( dwClient, nlfd2->wThaiFlag );      // Thailand ป็ฟ๋ภฺ วรทกฑื
			m_pClientManager->SetThaiClass	  ( dwClient, nlfd2->nThaiCC_Class );  // Thailand ป็ฟ๋ภฺ Class Type

			/*dmk14 level required gametime*/
			m_pClientManager->SetGainGameTime ( dwClient, nlfd2->bGameTime );
			
			// DBฟกผญ ฟฌป๊ตศ ฑุฐญบฮ ณฒ/ฟฉ ปผบ ฐกดษ ผภฺธฆ ผญน๖ฐก ฐกม๖ฐํ ภึดยดู. (ณฒฟฉ ผบบฐ บฏฐๆฤซตๅฟก ต๛ธฅ ร฿ฐก)
			m_pClientManager->SetExtremeCreateDBM( dwClient, nlfd2->nExtremeM );
			m_pClientManager->SetExtremeCreateDBW( dwClient, nlfd2->nExtremeW );

			// ผบบฐ บฏฐๆ ฤซตๅ ร฿ฐกฟก ต๛ธฅ ฑุฐญบฮ ปผบ มถฐว ร฿ฐก รผลฉ ภพ๗
			
			// ฑุฐญบฮ ณฒภฺ ปผบมถฐวภฬ 0ภฬวฯภฯ ฐๆฟ์..
			if( nlfd2->nExtremeM < 0 )
			{
				nlfd2->nExtremeW += nlfd2->nExtremeM;
				nlfd2->nExtremeM = 0;
			}

			// ฑุฐญบฮ ฟฉภฺ ปผบมถฐวภฬ 0ภฬวฯภฯ ฐๆฟ์..
			if( nlfd2->nExtremeW < 0 )
			{
				nlfd2->nExtremeM += nlfd2->nExtremeW;
				nlfd2->nExtremeW = 0;
			}
			
			// ฑุฐญบฮ ร฿ฐก
			nlfd.nExtremeM = nlfd2->nExtremeM;
			nlfd.nExtremeW = nlfd2->nExtremeW;

			// ฑุฐญบฮ ณฒ/ฟฉ ปผบ ฐกดษ ผภฺธฆ ผญน๖ฐก ฐกม๖ฐํ ภึดยดู. (วุลทนๆม๖)
			m_pClientManager->SetExtremeCreateM( dwClient, nlfd2->nExtremeM );
			m_pClientManager->SetExtremeCreateW( dwClient, nlfd2->nExtremeW );

			// 18 ผผ ภฬวฯภฯถงดย ฟภดร ฐิภำวั วรทนภฬ ฝรฐฃ(บะ)ภป ฐกมฎฟอพ฿ วัดู.
			if ( nlfd2->wThaiFlag == THAI_UNDER18 )
			{
				// ฟภดร วรทนภฬวั ฝรฐฃ ฐกมฎฟภฑโ
				WORD wTodayGameTime = COdbcManager::GetInstance()->ThaiGetTodayPlayTime( nlfd2->nUserNum );
				// ฟภดร ฐิภำวรทนภฬ ฝรฐฃ(บะ) ผผฦร
				m_pClientManager->ThaiSetTodayPlayTime( dwClient, wTodayGameTime );
			}

			m_pClientManager->SetAccountPass( dwClient, true ); // ภฮม๕ล๋ฐ๚ว฿ภฝ

			SendClient( dwClient, &nlfd ); // ฐแฐ๚ภผ
			return;
		}
		// ทฮฑืภฮผบฐ๘ภฬม๖ธธ ภฬนฬ ฟภวมถ๓ภฮภฯถง...
		else if (m_pClientManager->IsOnline(dwClient) == false)
		{
			// ทฮฑืพฦฟ๔ ฝรลฒดู.
			COdbcManager::GetInstance()->UserLogoutSimple (nlfd2->szUserid);
			// COdbcManager::GetInstance()->UserLogoutSimple2(nlfd2->nUserNum);
			CConsoleMessage::GetInstance()->Write(
				_T("MsgLoginBack User Already Offline") );
	
			return;
		}
		// ทฮฑืภฮผบฐ๘, ฟยถ๓ภฮภฬม๖ธธ ip, id ฐก ฦฒธฑถง...
		else 
		{
			// ฑโมธป็ฟ๋ภฺดย ทฮฑืพฦฟ๔ ฝรลฐฐํ
			COdbcManager::GetInstance()->UserLogoutSimple (nlfd2->szUserid);
			// COdbcManager::GetInstance()->UserLogoutSimple2(nlfd2->nUserNum);

			CConsoleMessage::GetInstance()->Write(
                _T("MsgLoginBack User IP/ID Wrong(%s)"),
                nlfd2->szUserid );

			// ว๖ภ็ป็ฟ๋ภฺดย ด๋ฑโฝรลฒดู.
			// ว๖ภ็ ป็ฟ๋ภฺฐก ทฮฑืภฮ ฟไรปม฿ภฯ ฐกดษผบภฬ ภึดู.
			return;
		}
	}
	else // ทฮฑืภฮ ฝวฦะภฯถง
	{
		m_pClientManager->SetAccountPass (dwClient, false); // ภฮม๕ล๋ฐ๚ ฝวฦะ
		m_pClientManager->SetAccountPassing (dwClient, false); // ภฮม๕ล๋ฐ๚ม฿ ป๓ลย false

		// ทฮฑืภฮ ฝวฦะภฬฐํ ฟยถ๓ภฮภฬฐํ IP, ID ภฯฤก
		if ((m_pClientManager->IsOnline (dwClient) == true) &&
			(strcmp (m_pClientManager->GetClientIP (dwClient), nlfd2->szIp) == 0) &&
			(strcmp (m_pClientManager->GetUserID (dwClient), nlfd2->szUserid) == 0))
		{
			nlfd.nResult = nlfd2->nResult;
			SendClient (dwClient, &nlfd);
			return;
		}
		// ทฮฑืภฮ ฝวฦะภฬฐํ ภฬนฬ ฟภวมถ๓ภฮภฯถง...
		else if (m_pClientManager->IsOnline (dwClient) == false)
		{
			CConsoleMessage::GetInstance()->Write(
                _T("MsgLoginBack User Login Fail And Offline(%s)"),
				nlfd2->szUserid );
		
			return;
		}
		else // ทฮฑืภฮ ฝวฦะภฬฐํ ฟยถ๓ภฮภฬม๖ธธ IP, ID ฐก ภฯฤกวฯม๖ พสภปถง
		{
			// ว๖ภ็ป็ฟ๋ภฺดย ด๋ฑโ
			CConsoleMessage::GetInstance()->Write (
		                                          _T("MsgLoginBack User Login Fail And ID/PWD Wrong(%s)"),
												  nlfd2->szUserid);
			return;
		}
	}
}

//! China ทฮฑืภฮ ธฝรม๖
void CAgentServer::ChinaMsgLogin( MSG_LIST* pMsg )
{
	

	// ม฿ฑน ลฌถ๓ภฬพ๐ฦฎฐก บธณฝ ธฝรม๖ ภฮม๖ ศฎภฮวัดู.
	if (m_nServiceProvider != SP_CHINA || pMsg == NULL) return;	

	// ภฬนฬ ภฮม๕ม฿ภำ...
	if (m_pClientManager->IsAccountPassing( pMsg->dwClient ) == true)
	{
		return;
	}
	else // ภฮม๕ม฿ภธทฮ ผผฦร
	{
		m_pClientManager->SetAccountPassing( pMsg->dwClient, true );
	}

	CHINA_NET_LOGIN_DATA* pNml = NULL;
	DWORD dwFlags    = 0;
	DWORD dwSndBytes = 0;
	DWORD dwClient   = 0;

	dwClient = pMsg->dwClient;

	pNml = reinterpret_cast<CHINA_NET_LOGIN_DATA *> (pMsg->Buffer);

	if (sizeof(CHINA_NET_LOGIN_DATA) != pNml->nmg.dwSize)
	{
		CConsoleMessage::GetInstance()->Write(
			
			_T("ERROR:CHINA_NET_LOGIN_DATA Wrong Message Size") );
		return;
	}

	// บนศฃศญ
	m_Tea.decrypt( pNml->szUserid, USR_ID_LENGTH+1 );
	m_Tea.decrypt( pNml->szPassword, USR_PASS_LENGTH );
	m_Tea.decrypt( pNml->szRandomPassword, USR_RAND_PASS_LENGTH+1 );

	TCHAR szRandomPassword[USR_RAND_PASS_LENGTH+1] = {0};
	TCHAR szPassword[USR_PASS_LENGTH] = {0};
	TCHAR szUserid[USR_ID_LENGTH+1] = {0};



	TCHAR szPcID[PCID_LENGTH] = {0};
    memcpy(szPcID, pNml->szPCID, PCID_LENGTH-1);
	StringCchCopy( szUserid, USR_ID_LENGTH+1, pNml->szUserid );
	StringCchCopy( szPassword, USR_PASS_LENGTH, pNml->szPassword );
	StringCchCopy( szRandomPassword, USR_RAND_PASS_LENGTH+1, pNml->szRandomPassword );
	


	// มขผำวฯทมดย รคณฮ ฐหป็
	int nChannel = pNml->nChannel;

	// รคณฮ น๘ศฃฐก ฟรนูธฅม๖ ฐหป็วัดู.
	if (nChannel < 0 || nChannel >= m_nServerChannelNumber)
	{
		NET_LOGIN_FEEDBACK_DATA		nlfd;
		nlfd.nmg.nType = NET_MSG_LOGIN_FB;
		nlfd.nResult   = EM_LOGIN_FB_CH_FULL;
		SendClient( dwClient, &nlfd ); // ฐแฐ๚ภผ
//		CloseClient( dwClient ); // มขผำมพทแ

		CConsoleMessage::GetInstance()->Write(
			
			_T("ERROR:ChinaMsgLogin Invalid Channel Number (Channel:%d)"),
			nChannel );
		return;
	}

	// วุด็ รคณฮภป มถป็วุผญ full ภฮม๖ ฐหป็วุพ฿ วัดู.
	if (IsChannelFull( nChannel ) == true)
	{
		// วุด็ รคณฮภฬ full ภฬธ้ ฟฌฐแภป ฒ๗พ๎พ฿ วัดู.
		// Full ภฯ ฐๆฟ์ รณธฎวัดู.
        NET_LOGIN_FEEDBACK_DATA		nlfd;
		nlfd.nmg.nType = NET_MSG_LOGIN_FB;
		nlfd.nResult   = EM_LOGIN_FB_CH_FULL;
		SendClient( dwClient, &nlfd ); // ฐแฐ๚ภผ
//		CloseClient( dwClient ); // มขผำมพทแ
		CConsoleMessage::GetInstance()->Write(
			
			_T("CH(%d) is FULL"),
			nChannel );
		return;
	}
	else
	{
		if (m_pClientManager->GetChannel( dwClient ) == -1) // ฝลฑิมขผำภฺ
		{
			// วุด็ รคณฮ ภฏภ๚ผ๖ธฆ 1 ม๕ฐกฝรลฒดู.
			IncreaseChannelUser( nChannel );
			// ลฌถ๓ภฬพ๐ฦฎฟก รคณฮน๘ศฃธฆ ผผฦรวัดู.
			m_pClientManager->SetChannel( dwClient, nChannel );
		}
		else // ฑโมธมขผำภฺ
		{
			
		}
	}

	// ป็ฟ๋ภฺ id ผผฦร
	m_pClientManager->SetUserID( dwClient, szUserid );
	// DB ฟก ภฮม๕ฟไรป
	m_pClientManager->SetAccountPass( dwClient, false ); // ภฮม๕ล๋ฐ๚ ฝวฦะ ผผฦร
	
	OfflinePlayer::Transport::EndpointKey loginEndpoint;
	if (!OfflinePlayer::Transport::SharedAdapter().CaptureEndpoint(m_pClientManager,dwClient,loginEndpoint)) return;
	CAgentUserCheck* pAction = new CAgentUserCheck(
		szUserid, 
		szPassword,
		m_pClientManager->GetClientIP( dwClient ),
		szRandomPassword,
		szPcID,
		m_pClientManager->GetRandomPassNumber( dwClient ),
		m_nServerGroup,
		m_nServerNum,
		0,
		dwClient,
		static_cast<DWORD> (m_nServiceProvider),loginEndpoint.epoch );
	
	COdbcManager::GetInstance()->AddUserJob( (CDbAction*) pAction );
}

void CAgentServer::ChinaMsgLoginBack( NET_LOGIN_FEEDBACK_DATA2* nlfd2 )
{
	if (ProtectOfflineLoginBack(nlfd2)) return;
	NET_LOGIN_FEEDBACK_DATA		nlfd;

	nlfd.nmg.nType = NET_MSG_LOGIN_FB;
	
	DWORD	dwClient   = (DWORD) nlfd2->nClient;
	DWORD	dwSndBytes = 0;
	int		nUserNum   = 0;		

    // ทฮฑืภฮ ผบฐ๘
	if (nlfd2->nResult == EM_LOGIN_FB_SUB_OK)
	{
		// ทฮฑืภฮ ผบฐ๘ภฬฐํ ฟยถ๓ภฮภฬฐํ IP, ID ฐก ตฟภฯวาถง...
		if ((m_pClientManager->IsOnline( dwClient ) == true) &&
			(strcmp( m_pClientManager->GetClientIP( dwClient ), nlfd2->szIp ) == 0) &&
			(strcmp( m_pClientManager->GetUserID( dwClient ),   nlfd2->szUserid ) == 0))
		{
			nlfd.nResult    = nlfd2->nResult;

			if (nlfd2->uChaRemain     > MAX_CHAR_LENGTH)
			{
				CConsoleMessage::GetInstance()->Write(_T("uChaRemain Error : %hu"),nlfd2->uChaRemain);	
				nlfd2->uChaRemain     = 0;
			}
			if (nlfd2->uChaTestRemain > MAX_CHAR_LENGTH)
			{
				CConsoleMessage::GetInstance()->Write(_T("uChaTestRemain Error : %hu"),nlfd2->uChaTestRemain);	
				nlfd2->uChaTestRemain = 0;
			}

			nlfd.uChaRemain = nlfd2->uChaRemain;
			nlfd.dwGameTime = nlfd2->nChinaGameTime; //userpanel
			nlfd.uUserPoints = nlfd2->uUserPoints;
			nlfd.uBattlePoints = nlfd2->uBattlePoints;
			::StringCchCopy(nlfd.szUserEmail, USR_EMAIL+1, (const char*) nlfd2->szUserEmail);

			m_pClientManager->SetAccountPass  ( dwClient, true );
			m_pClientManager->SetUserNum      ( dwClient, nlfd2->nUserNum );       // ภฏภ๚น๘ศฃ
			m_pClientManager->SetLoginTime    ( dwClient );                        // ทฮฑืภฮ ฝรฐฃ
			m_pClientManager->SetUserType     ( dwClient, nlfd2->nUserType );      // ภฏภ๚ลธภิผผฦร
			m_pClientManager->SetChaRemain	  ( dwClient, nlfd2->uChaRemain );     // ธธต้ผ๖ ภึดย ฤณธฏลอ ฐนผ๖
			m_pClientManager->SetChaTestRemain( dwClient, nlfd2->uChaTestRemain ); // ลืฝบฦฎ ผญน๖ฟกผญ ธธต้ ผ๖ ภึดย ฤณธฏลอ ฐนผ๖
			m_pClientManager->SetPremiumDate  ( dwClient, nlfd2->tPremiumTime );   // วมธฎนฬพ๖ ผญบ๑ฝบ ฑโฐฃ
			m_pClientManager->SetChatBlockDate( dwClient, nlfd2->tChatBlockTime ); // รคฦร บํทฯ ฑโฐฃ

			/*dmk14 level required gametime*/
			m_pClientManager->SetGainGameTime ( dwClient, nlfd2->bGameTime );

			m_pClientManager->SetChinaGameTime( dwClient, nlfd2->nChinaGameTime ); // ม฿ฑน ฐิภำฝรฐฃ ผผฦร
			m_pClientManager->SetChinaOfflineTime( dwClient, nlfd2->nChinaOfflineTime ); // ม฿ฑน ฟภวมถ๓ภฮ ฝรฐฃ ผผฦร
			m_pClientManager->SetLastLoginDate( dwClient, nlfd2->tLastLoginTime ); // ม฿ฑน LastLoginDate ผผฦร
			m_pClientManager->SetChinaUserAge( dwClient, nlfd2->nChinaUserAge ); // ม฿ฑน UserAge ผผฦร
			m_pClientManager->SetUserPoint ( dwClient , nlfd2->uUserPoints ); //userpanel
			m_pClientManager->SetBattlePoint ( dwClient , nlfd2->uBattlePoints );
			m_pClientManager->SetUserEmail ( dwClient , nlfd2->szUserEmail );

			m_pClientManager->SetAccountPass( dwClient, true ); // ภฮม๕ล๋ฐ๚ว฿ภฝ

			// DBฟกผญ ฟฌป๊ตศ ฑุฐญบฮ ณฒ/ฟฉ ปผบ ฐกดษ ผภฺธฆ ผญน๖ฐก ฐกม๖ฐํ ภึดยดู. (ณฒฟฉ ผบบฐ บฏฐๆฤซตๅฟก ต๛ธฅ ร฿ฐก)
			m_pClientManager->SetExtremeCreateDBM( dwClient, nlfd2->nExtremeM );
			m_pClientManager->SetExtremeCreateDBW( dwClient, nlfd2->nExtremeW );

			// ผบบฐ บฏฐๆ ฤซตๅ ร฿ฐกฟก ต๛ธฅ ฑุฐญบฮ ปผบ มถฐว ร฿ฐก รผลฉ ภพ๗
			
			// ฑุฐญบฮ ณฒภฺ ปผบมถฐวภฬ 0ภฬวฯภฯ ฐๆฟ์..
			if( nlfd2->nExtremeM < 0 )
			{
				nlfd2->nExtremeW += nlfd2->nExtremeM;
				nlfd2->nExtremeM = 0;
			}

			// ฑุฐญบฮ ฟฉภฺ ปผบมถฐวภฬ 0ภฬวฯภฯ ฐๆฟ์..
			if( nlfd2->nExtremeW < 0 )
			{
				nlfd2->nExtremeM += nlfd2->nExtremeW;
				nlfd2->nExtremeW = 0;
			}

			// ฑุฐญบฮ ณฒ/ฟฉ ปผบ ฐกดษ ผภฺธฆ ณัฐมุดู.

			nlfd.nExtremeM = nlfd2->nExtremeM;
			nlfd.nExtremeW = nlfd2->nExtremeW;			

			// ฑุฐญบฮ ณฒ/ฟฉ ปผบ ฐกดษ ผภฺธฆ ผญน๖ฐก ฐกม๖ฐํ ภึดยดู. (วุลทนๆม๖)
			m_pClientManager->SetExtremeCreateM( dwClient, nlfd2->nExtremeM );
			m_pClientManager->SetExtremeCreateW( dwClient, nlfd2->nExtremeW );

			SendClient( dwClient, &nlfd ); // ฐแฐ๚ภผ

			// Apex ภ๛ฟ๋
			APEX_SERVER::NoticeApexProxy_UserLogin( dwClient, nlfd2->szUserid );

//			char* szIp = m_pClientManager->GetClientIP( dwClient );
//			int nIp  = inet_addr(szIp);
			
//			APEX_SERVER::NoticeApexProxy_UserIP( dwClient, nIp );
			
			return;
		}
		// ทฮฑืภฮผบฐ๘ภฬม๖ธธ ภฬนฬ ฟภวมถ๓ภฮภฯถง...
		else if (m_pClientManager->IsOnline( dwClient ) == false)
		{
			// ทฮฑืพฦฟ๔ ฝรลฒดู.
			COdbcManager::GetInstance()->UserLogoutSimple( nlfd2->szUserid );			
			CConsoleMessage::GetInstance()->Write(
				
		        _T("ChinaMsgLoginBack User Already Offline"));
			return;
		}
		// ทฮฑืภฮผบฐ๘, ฟยถ๓ภฮภฬม๖ธธ ip, id ฐก ฦฒธฑถง...
		else 
		{
			// ฑโมธป็ฟ๋ภฺดย ทฮฑืพฦฟ๔ ฝรลฐฐํ
			COdbcManager::GetInstance()->UserLogoutSimple( nlfd2->szUserid );			

			CConsoleMessage::GetInstance()->Write(
				
		        _T("MsgLoginBack User IP/ID Wrong(%s)"),
				nlfd2->szUserid );

			// ว๖ภ็ป็ฟ๋ภฺดย ด๋ฑโฝรลฒดู.
			// ว๖ภ็ ป็ฟ๋ภฺฐก ทฮฑืภฮ ฟไรปม฿ภฯ ฐกดษผบภฬ ภึดู.
			return;
		}
	}
	else // ทฮฑืภฮ ฝวฦะภฯถง
	{
		m_pClientManager->SetAccountPass( dwClient, false ); // ภฮม๕ล๋ฐ๚ ฝวฦะ
		m_pClientManager->SetAccountPassing( dwClient, false );

		// ทฮฑืภฮ ฝวฦะภฬฐํ ฟยถ๓ภฮภฬฐํ IP, ID ภฯฤก
		if ((m_pClientManager->IsOnline( dwClient ) == true) &&
			(strcmp( m_pClientManager->GetClientIP( dwClient ), nlfd2->szIp ) == 0) &&
			(strcmp( m_pClientManager->GetUserID( dwClient ), nlfd2->szUserid ) == 0))
		{
			if( nlfd2->nResult == EM_LOGIN_FB_SUB_DUP )
			{
				bool bFind = FALSE;
				int i;
				for ( i = NET_RESERVED_SLOT; i < m_nMaxClient; ++i )
				{
					// ฟยถ๓ภฮ ป๓ลยภฮฐๆฟ์
					if ( /*(strcmpi(m_pClientManager->GetUserID(i), nlfd2->szUserid) == 0) ||*/
						m_pClientManager->GetUserNum(i) == nlfd2->nUserNum )
					{
						if( i != dwClient )
						{
							CloseClient(i);
							bFind = TRUE;
							CConsoleMessage::GetInstance()->Write(_T("MsgLoginBack Duplication Login CloseClient(ID: %s ClientID: %d )"),
								nlfd2->szUserid, dwClient );
							break;
						}
					}
				}

				if( bFind == FALSE )
				{
					COdbcManager::GetInstance()->UserLogoutSimple (nlfd2->szUserid);

					CConsoleMessage::GetInstance()->Write(_T("MsgLoginBack Duplication Login UserLogoutSimple(ID: %s ClientID: %d )"),
						nlfd2->szUserid, dwClient );
				}
			}


			nlfd.nResult = nlfd2->nResult;
			SendClient( dwClient, &nlfd );
			return;
		}
		// ทฮฑืภฮ ฝวฦะภฬฐํ ภฬนฬ ฟภวมถ๓ภฮภฯถง...
		else if (m_pClientManager->IsOnline( dwClient ) == false)
		{
			CConsoleMessage::GetInstance()->Write(				
		        _T("MsgLoginBack User Login Fail And Offline(%s)"),
				nlfd2->szUserid );

			return;
		}
		else // ทฮฑืภฮ ฝวฦะภฬฐํ ฟยถ๓ภฮภฬม๖ธธ IP, ID ฐก ภฯฤกวฯม๖ พสภปถง
		{
			// ว๖ภ็ป็ฟ๋ภฺดย ด๋ฑโ
			CConsoleMessage::GetInstance()->Write(
				
		        _T("MsgLoginBack User Login Fail And ID/PWD Wrong(%s)"),
				nlfd2->szUserid );
			return;
		}
	}
}

/**
* ภฯน ทฮฑืภฮ : id / pwd ภิทยฝร
*/
void CAgentServer::MsgLogIn(MSG_LIST* pMsg)
{		
	if (pMsg == NULL)
		return;

	// ภฬนฬ ภฮม๕ม฿ภำ...
	if (m_pClientManager->IsAccountPassing(pMsg->dwClient) == true)
	{
		return;
	}
	else // ภฮม๕ม฿ภธทฮ ผผฦร
	{
		m_pClientManager->SetAccountPassing(pMsg->dwClient, true);
	}

	NET_LOGIN_DATA* pNml = NULL;
	DWORD dwFlags    = 0;
	DWORD dwSndBytes = 0;
	DWORD dwClient   = 0;

	dwClient = pMsg->dwClient;

	pNml = reinterpret_cast<NET_LOGIN_DATA *> (pMsg->Buffer);

	if (sizeof(NET_LOGIN_DATA) != pNml->nmg.dwSize)
	{
		CConsoleMessage::GetInstance()->Write(
			_T("ERROR:NET_LOGIN_DATA Wrong Message Size"));
		return;
	}

	/// พฯศฃศญ พหฐํธฎต๋ ฑณรผ
	/// 2005-11-16 Jgkim
	
	/*
	char* pBuffer = (char*) nml;
	CRYPT_KEY ck;
	ck = m_pClientManager->GetCryptKey(dwClient);	
	m_Bit.buf_decode(pBuffer+sizeof(NET_MSG_GENERIC), 
					 (nml->nmg.dwSize)-sizeof(NET_MSG_GENERIC),
					 ck.nKeyDirection,
					 ck.nKey);
	*/
	m_Tea.decrypt (pNml->szUserid, USR_ID_LENGTH+1);
	m_Tea.decrypt (pNml->szPassword, USR_PASS_LENGTH+1);
	m_Tea.decrypt (pNml->szRandomPassword, USR_RAND_PASS_LENGTH+1);
	m_Tea.decrypt (pNml->szEnCrypt, ENCRYPT_KEY+1);
	

	TCHAR szRandomPassword[USR_RAND_PASS_LENGTH+1] = {0};
	TCHAR szPassword[USR_PASS_LENGTH+1] = {0};
	TCHAR szUserid[USR_ID_LENGTH+1] = {0};
	TCHAR szEncrypt[ENCRYPT_KEY+1] = {0};

	//PCID
	TCHAR szPcID[PCID_LENGTH] = {0};
    memcpy(szPcID, pNml->szPCID, PCID_LENGTH-1);


	StringCchCopy (szUserid, USR_ID_LENGTH+1, pNml->szUserid);
	StringCchCopy (szPassword, USR_PASS_LENGTH+1, pNml->szPassword);
	StringCchCopy (szRandomPassword, USR_RAND_PASS_LENGTH+1, pNml->szRandomPassword);
	StringCchCopy (szEncrypt, ENCRYPT_KEY+1, pNml->szEnCrypt);
	 
	//PCID

	if ( _tcscmp( szEncrypt, m_szEncrypt ) )
	{

		NET_LOGIN_FEEDBACK_DATA		nlfd;
		nlfd.nmg.nType = NET_MSG_LOGIN_FB;
		nlfd.nResult   = EM_LOGIN_FB_SUB_FAIL;
		SendClient(dwClient, &nlfd); // ฐแฐ๚ภผ
		m_pClientManager->SetAccountPassing (dwClient, false); // ภฮม๕ล๋ฐ๚ม฿ ป๓ลย false

		CConsoleMessage::GetInstance()->Write(
			_T("ERROR:MsgLogIn Not Correct Encrypt UserID : %s"), pNml->szUserid );

		return;
	}

	if (UF_CheckClientExeCRC(pNml->dwExeCRC, CCfg::GetInstance()->GetClientExeCRC()) != 0)
	{
		NET_LOGIN_FEEDBACK_DATA nlfd;
		nlfd.nmg.nType = NET_MSG_LOGIN_FB;
		nlfd.nResult   = EM_LOGIN_FB_SUB_FAIL;
		SendClient(dwClient, &nlfd);
		m_pClientManager->SetAccountPassing(dwClient, false);

		CConsoleMessage::GetInstance()->Write(
			_T("ERROR:MsgLogIn Client exe CRC mismatch (client:0x%08X expected:0x%08X)"),
			pNml->dwExeCRC, CCfg::GetInstance()->GetClientExeCRC());
		return;
	}
	

	// มขผำวฯทมดย รคณฮ ฐหป็
	int nChannel = pNml->nChannel;

	// รคณฮ น๘ศฃฐก ฟรนูธฅม๖ ฐหป็วัดู.
	if (nChannel < 0 || nChannel >= m_nServerChannelNumber)
	{
		NET_LOGIN_FEEDBACK_DATA		nlfd;
		nlfd.nmg.nType = NET_MSG_LOGIN_FB;
		nlfd.nResult   = EM_LOGIN_FB_CH_FULL;
		SendClient(dwClient, &nlfd); // ฐแฐ๚ภผ
		CloseClient(dwClient); // มขผำมพทแ

		CConsoleMessage::GetInstance()->Write(
			                                  _T("ERROR:MsgLogIn Invalid Channel Number (Channel:%d)"),
			                                  nChannel);
		return;
	}

	// วุด็ รคณฮภป มถป็วุผญ full ภฮม๖ ฐหป็วุพ฿ วัดู.
	if (IsChannelFull(nChannel) == true)
	{
		// วุด็ รคณฮภฬ full ภฬธ้ ฟฌฐแภป ฒ๗พ๎พ฿ วัดู.
		// Full ภฯ ฐๆฟ์ รณธฎวัดู.
        NET_LOGIN_FEEDBACK_DATA		nlfd;
		nlfd.nmg.nType = NET_MSG_LOGIN_FB;
		nlfd.nResult   = EM_LOGIN_FB_CH_FULL;
		SendClient(dwClient, &nlfd); // ฐแฐ๚ภผ

//		CloseClient(dwClient); // มขผำมพทแ
		CConsoleMessage::GetInstance()->Write(
											  _T("CH(%d) is FULL"),
			                                  nChannel);

		/*if( m_ChannelUser[nChannel] != (m_pClientManager->GetCurrentClientNumber() - 1) )
		{
			CConsoleMessage::GetInstance()->Write( _T("INFO:Different CHUserNum(%d) and ClientNum(%d)"), m_ChannelUser[nChannel],
				m_pClientManager->GetCurrentClientNumber() );
			LockOn();
			m_ChannelUser[nChannel] = m_pClientManager->GetCurrentClientNumber() - 1;
			LockOff();

		}*/

		return;
	}
	else
	{
		if (m_pClientManager->GetChannel(dwClient) == -1) // ฝลฑิมขผำภฺ
		{
			// วุด็ รคณฮ ภฏภ๚ผ๖ธฆ 1 ม๕ฐกฝรลฒดู.
			IncreaseChannelUser(nChannel);

			/*CConsoleMessage::GetInstance()->Write(
				_T("### INCREASE_CHANNEL_USER_CLIENT_ID %d"), dwClient );*/
			// ลฌถ๓ภฬพ๐ฦฎฟก รคณฮน๘ศฃธฆ ผผฦรวัดู.
			m_pClientManager->SetChannel(dwClient,nChannel);
		}
		else // ฑโมธมขผำภฺ
		{
			
		}
	}
/*
	// WhiteRockฐ๚ภว ล๋ฝล วฯดย บฮบะภป Thread รณธฎ
	CAgentJapnaWRLogin* pAction = new CAgentJapnaWRLogin(
													szUserid,
													szPassword,
													m_pClientManager->GetClientIP(dwClient),
													m_nServerGroup,
													m_nServerNum,
													dwClient
													);

	COdbcManager::GetInstance()->AddWebJob((CDbAction*) pAction);
*/

	// ป็ฟ๋ภฺ id ผผฦร
	m_pClientManager->SetUserID(dwClient, szUserid);
	// DB ฟก ภฮม๕ฟไรป
	m_pClientManager->SetAccountPass(dwClient, false); // ภฮม๕ล๋ฐ๚ ฝวฦะ ผผฦร
	
	OfflinePlayer::Transport::EndpointKey loginEndpoint;
	if (!OfflinePlayer::Transport::SharedAdapter().CaptureEndpoint(m_pClientManager,dwClient,loginEndpoint)) return;
	CAgentUserCheck* pAction = new CAgentUserCheck( 
		szUserid, 
		szPassword,
		m_pClientManager->GetClientIP(dwClient),
		szRandomPassword,
		szPcID,
		m_pClientManager->GetRandomPassNumber(dwClient),
		m_nServerGroup,
		m_nServerNum,
		0,
		dwClient,
		static_cast<DWORD> (m_nServiceProvider),loginEndpoint.epoch );
	
	COdbcManager::GetInstance()->AddUserJob((CDbAction*) pAction);

}

void CAgentServer::GsMsgLogin( MSG_LIST* pMsg )
{
	if (pMsg == NULL)
		return;

	// ภฬนฬ ภฮม๕ม฿ภำ...
	if (m_pClientManager->IsAccountPassing(pMsg->dwClient) == true)
	{
		return;
	}
	else // ภฮม๕ม฿ภธทฮ ผผฦร
	{
		m_pClientManager->SetAccountPassing(pMsg->dwClient, true);
	}

	GS_NET_LOGIN_DATA* pNml = NULL;
	DWORD dwFlags    = 0;
	DWORD dwSndBytes = 0;
	DWORD dwClient   = 0;

	dwClient = pMsg->dwClient;

	pNml = reinterpret_cast<GS_NET_LOGIN_DATA *> (pMsg->Buffer);

	if (sizeof(GS_NET_LOGIN_DATA) != pNml->nmg.dwSize)
	{
		CConsoleMessage::GetInstance()->Write(
			_T("ERROR:GS_NET_LOGIN_DATA Wrong Message Size"));
		return;
	}

	m_Tea.decrypt (pNml->szUserid, GS_USER_ID+1);
	m_Tea.decrypt (pNml->szPassword, GS_USER_PASS+1);
	m_Tea.decrypt (pNml->szEnCrypt, ENCRYPT_KEY+1);

	TCHAR szPassword[USR_PASS_LENGTH+1] = {0};
	TCHAR szUserid[USR_ID_LENGTH+1] = {0};
	TCHAR szEncrypt[ENCRYPT_KEY+1] = {0};


	StringCchCopy (szUserid, USR_ID_LENGTH+1, pNml->szUserid);
	StringCchCopy (szPassword, USR_PASS_LENGTH+1, pNml->szPassword);
	StringCchCopy (szEncrypt, ENCRYPT_KEY+1, pNml->szEnCrypt);

	if ( _tcscmp( szEncrypt, m_szEncrypt ) )
	{

		NET_LOGIN_FEEDBACK_DATA		nlfd;
		nlfd.nmg.nType = GS_NET_MSG_LOGIN_FB;
		nlfd.nResult   = EM_LOGIN_FB_SUB_FAIL;
		SendClient(dwClient, &nlfd); // ฐแฐ๚ภผ
		m_pClientManager->SetAccountPassing (dwClient, false); // ภฮม๕ล๋ฐ๚ม฿ ป๓ลย false

		CConsoleMessage::GetInstance()->Write(
			_T("ERROR:GsMsgLogIn Not Correct Encrypt UserID : %s"), pNml->szUserid );

		return;
	}
	
	// มขผำวฯทมดย รคณฮ ฐหป็
	int nChannel = pNml->nChannel;

	// รคณฮ น๘ศฃฐก ฟรนูธฅม๖ ฐหป็วัดู.
	if (nChannel < 0 || nChannel >= m_nServerChannelNumber)
	{
		NET_LOGIN_FEEDBACK_DATA		nlfd;
		nlfd.nmg.nType = NET_MSG_LOGIN_FB;
		nlfd.nResult   = EM_LOGIN_FB_CH_FULL;
		SendClient(dwClient, &nlfd); // ฐแฐ๚ภผ
		CloseClient(dwClient); // มขผำมพทแ

		CConsoleMessage::GetInstance()->Write(
			                                  _T("ERROR:GsMsgLogIn Invalid Channel Number (Channel:%d)"),
			                                  nChannel);
		return;
	}

	// วุด็ รคณฮภป มถป็วุผญ full ภฮม๖ ฐหป็วุพ฿ วัดู.
	if (IsChannelFull(nChannel) == true)
	{
		// วุด็ รคณฮภฬ full ภฬธ้ ฟฌฐแภป ฒ๗พ๎พ฿ วัดู.
		// Full ภฯ ฐๆฟ์ รณธฎวัดู.
        NET_LOGIN_FEEDBACK_DATA		nlfd;
		nlfd.nmg.nType = NET_MSG_LOGIN_FB;
		nlfd.nResult   = EM_LOGIN_FB_CH_FULL;
		SendClient(dwClient, &nlfd); // ฐแฐ๚ภผ

//		CloseClient(dwClient); // มขผำมพทแ
		CConsoleMessage::GetInstance()->Write(
											  _T("CH(%d) is FULL"),
			                                  nChannel);
		return;
	}
	else
	{
		if (m_pClientManager->GetChannel(dwClient) == -1) // ฝลฑิมขผำภฺ
		{
			// วุด็ รคณฮ ภฏภ๚ผ๖ธฆ 1 ม๕ฐกฝรลฒดู.
			IncreaseChannelUser(nChannel);

			// ลฌถ๓ภฬพ๐ฦฎฟก รคณฮน๘ศฃธฆ ผผฦรวัดู.
			m_pClientManager->SetChannel(dwClient,nChannel);
		}
		else // ฑโมธมขผำภฺ
		{
			
		}
	}

	// ป็ฟ๋ภฺ id ผผฦร
	m_pClientManager->SetUserID(dwClient, szUserid);
	// DB ฟก ภฮม๕ฟไรป
	m_pClientManager->SetAccountPass(dwClient, false); // ภฮม๕ล๋ฐ๚ ฝวฦะ ผผฦร
	
	CAgentGsUserCheck* pAction = new CAgentGsUserCheck( 
		szUserid, 
		szPassword,
		m_pClientManager->GetClientIP(dwClient),
		m_nServerGroup,
		m_nServerNum,
		0,
		dwClient,
		static_cast<DWORD> (m_nServiceProvider) );
	
	COdbcManager::GetInstance()->AddUserJob((CDbAction*) pAction);
}

void CAgentServer::GsMsgLoginBack( GS_NET_LOGIN_FEEDBACK_DATA2* nlfd2 )
{
	NET_LOGIN_FEEDBACK_DATA		nlfd;

	nlfd.nmg.nType = NET_MSG_LOGIN_FB;
	
	DWORD	dwClient   = (DWORD) nlfd2->nClient;
	DWORD	dwSndBytes = 0;
	int		nUserNum   = 0;		

	//int		nTestNum   = 100;

    // ทฮฑืภฮ ผบฐ๘
	if (nlfd2->nResult == EM_LOGIN_FB_SUB_OK)
	{
		// ทฮฑืภฮ ผบฐ๘ภฬฐํ ฟยถ๓ภฮภฬฐํ IP, ID ฐก ตฟภฯวาถง...
		if ((m_pClientManager->IsOnline(dwClient) == true) &&
			(strcmp(m_pClientManager->GetClientIP(dwClient), nlfd2->szIp) == 0) &&
			(strcmp(m_pClientManager->GetUserID(dwClient),   nlfd2->szUserid) == 0) /*&&
			nTestNum != 100*/ )
		{
			nlfd.nResult    = nlfd2->nResult;

			if (nlfd2->uChaRemain     > MAX_CHAR_LENGTH)
			{
				CConsoleMessage::GetInstance()->Write(_T("uChaRemain Error : %hu"),nlfd2->uChaRemain);	
				nlfd2->uChaRemain     = 0;
			}
			if (nlfd2->uChaTestRemain > MAX_CHAR_LENGTH)
			{
				CConsoleMessage::GetInstance()->Write(_T("uChaTestRemain Error : %hu"),nlfd2->uChaTestRemain);	
				nlfd2->uChaTestRemain = 0;
			}

			nlfd.uChaRemain = nlfd2->uChaRemain;

			m_pClientManager->SetAccountPass  (dwClient, true);
			m_pClientManager->SetUserNum      (dwClient, nlfd2->nUserNum);       // ภฏภ๚น๘ศฃ
			m_pClientManager->SetLoginTime    (dwClient);                        // ทฮฑืภฮ ฝรฐฃ
			m_pClientManager->SetUserType     (dwClient, nlfd2->nUserType);      // ภฏภ๚ลธภิผผฦร
			m_pClientManager->SetChaRemain	  (dwClient, nlfd2->uChaRemain);     // ธธต้ผ๖ ภึดย ฤณธฏลอ ฐนผ๖
			m_pClientManager->SetChaTestRemain(dwClient, nlfd2->uChaTestRemain); // ลืฝบฦฎ ผญน๖ฟกผญ ธธต้ ผ๖ ภึดย ฤณธฏลอ ฐนผ๖
			m_pClientManager->SetPremiumDate  (dwClient, nlfd2->tPremiumTime);   // วมธฎนฬพ๖ ผญบ๑ฝบ ฑโฐฃ
			m_pClientManager->SetChatBlockDate(dwClient, nlfd2->tChatBlockTime); // รคฦร บํทฯ ฑโฐฃ			

			m_pClientManager->SetAccountPass(dwClient, true); // ภฮม๕ล๋ฐ๚ว฿ภฝ

			// DBฟกผญ ฟฌป๊ตศ ฑุฐญบฮ ณฒ/ฟฉ ปผบ ฐกดษ ผภฺธฆ ผญน๖ฐก ฐกม๖ฐํ ภึดยดู. (ณฒฟฉ ผบบฐ บฏฐๆฤซตๅฟก ต๛ธฅ ร฿ฐก)
			m_pClientManager->SetExtremeCreateDBM( dwClient, nlfd2->nExtremeM );
			m_pClientManager->SetExtremeCreateDBW( dwClient, nlfd2->nExtremeW );

			// ผบบฐ บฏฐๆ ฤซตๅ ร฿ฐกฟก ต๛ธฅ ฑุฐญบฮ ปผบ มถฐว ร฿ฐก รผลฉ ภพ๗
			
			// ฑุฐญบฮ ณฒภฺ ปผบมถฐวภฬ 0ภฬวฯภฯ ฐๆฟ์..
			if( nlfd2->nExtremeM < 0 )
			{
				nlfd2->nExtremeW += nlfd2->nExtremeM;
				nlfd2->nExtremeM = 0;
			}

			// ฑุฐญบฮ ฟฉภฺ ปผบมถฐวภฬ 0ภฬวฯภฯ ฐๆฟ์..
			if( nlfd2->nExtremeW < 0 )
			{
				nlfd2->nExtremeM += nlfd2->nExtremeW;
				nlfd2->nExtremeW = 0;
			}

			nlfd.nExtremeM = nlfd2->nExtremeM = 0;
			nlfd.nExtremeW = nlfd2->nExtremeW = 0;

			// ฑุฐญบฮ ณฒ/ฟฉ ปผบ ฐกดษ ผภฺธฆ ผญน๖ฐก ฐกม๖ฐํ ภึดยดู. (วุลทนๆม๖)
			m_pClientManager->SetExtremeCreateM( dwClient, nlfd2->nExtremeM );
			m_pClientManager->SetExtremeCreateW( dwClient, nlfd2->nExtremeW );

			SendClient(dwClient, &nlfd); // ฐแฐ๚ภผ
			return;
		}
		// ทฮฑืภฮผบฐ๘ภฬม๖ธธ ภฬนฬ ฟภวมถ๓ภฮภฯถง...
		else if (m_pClientManager->IsOnline(dwClient) == false /*|| nTestNum == 100*/ )
		{
			// ทฮฑืพฦฟ๔ ฝรลฒดู.
			COdbcManager::GetInstance()->UserLogoutSimple (nlfd2->szUserid);
			// COdbcManager::GetInstance()->UserLogoutSimple2(nlfd2->nUserNum);
			CConsoleMessage::GetInstance()->Write(
		                                          _T("GsMsgLoginBack User Already Offline"));			

			nlfd.nmg.nType = NET_MSG_LOGIN_FB;
			nlfd.nResult   = EM_LOGIN_FB_SUB_ALREADYOFFLINE;
			SendClient(dwClient, &nlfd); // ฐแฐ๚ภผ

			return;
		}
		// ทฮฑืภฮผบฐ๘, ฟยถ๓ภฮภฬม๖ธธ ip, id ฐก ฦฒธฑถง...
		else 
		{
			// ฑโมธป็ฟ๋ภฺดย ทฮฑืพฦฟ๔ ฝรลฐฐํ
			COdbcManager::GetInstance()->UserLogoutSimple (nlfd2->szUserid);
			// COdbcManager::GetInstance()->UserLogoutSimple2(nlfd2->nUserNum);

			CConsoleMessage::GetInstance()->Write(
		                                          _T("GsMsgLoginBack User IP/ID Wrong(%s)"),
												  nlfd2->szUserid);			

			// ว๖ภ็ป็ฟ๋ภฺดย ด๋ฑโฝรลฒดู.
			// ว๖ภ็ ป็ฟ๋ภฺฐก ทฮฑืภฮ ฟไรปม฿ภฯ ฐกดษผบภฬ ภึดู.
			return;
		}
	}
	else // ทฮฑืภฮ ฝวฦะภฯถง
	{
		m_pClientManager->SetAccountPass(dwClient, false); // ภฮม๕ล๋ฐ๚ ฝวฦะ
		m_pClientManager->SetAccountPassing(dwClient, false);

		// ทฮฑืภฮ ฝวฦะภฬฐํ ฟยถ๓ภฮภฬฐํ IP, ID ภฯฤกวฯฐลณช ม฿บนตศ ทฮฑืภฮภฯ ฐๆฟ์
		if ((m_pClientManager->IsOnline(dwClient) == true) &&
			(strcmp(m_pClientManager->GetClientIP(dwClient), nlfd2->szIp) == 0) &&
			(strcmp(m_pClientManager->GetUserID(dwClient), nlfd2->szUserid) == 0) /*&&
			nTestNum != 100*/  )
		{
			if( nlfd2->nResult == EM_LOGIN_FB_SUB_DUP )
			{

				bool bFind = FALSE;
				int i;
				for ( i = NET_RESERVED_SLOT; i < m_nMaxClient; ++i )
				{
					// ฟยถ๓ภฮ ป๓ลยภฮฐๆฟ์
					if ( /*(strcmpi(m_pClientManager->GetUserID(i), nlfd2->szUserid) == 0) ||*/
						  m_pClientManager->GetUserNum(i) == nlfd2->nUserNum )
					{
						if( i != dwClient )
						{
							CloseClient(i);
							bFind = TRUE;
			//				CConsoleMessage::GetInstance()->Write(_T("GsMsgLoginBack Duplication Login CloseClient(ID: %s ClientID: %d )"),
//																	nlfd2->szUserid, dwClient );
							break;
						}
					}
				}

				if( bFind == FALSE )
				{
					COdbcManager::GetInstance()->UserLogoutSimple (nlfd2->szUserid);

	//				CConsoleMessage::GetInstance()->Write(_T("GsMsgLoginBack Duplication Login UserLogoutSimple(ID: %s ClientID: %d )"),
//															nlfd2->szUserid, dwClient );
				}
			}


			nlfd.nResult = nlfd2->nResult;
			SendClient(dwClient, &nlfd);
			return;
		}
		// ทฮฑืภฮ ฝวฦะภฬฐํ ภฬนฬ ฟภวมถ๓ภฮภฯถง...
		else if (m_pClientManager->IsOnline(dwClient) == false /*|| nTestNum == 100*/ )
		{
			CConsoleMessage::GetInstance()->Write(
		                                          _T("GsMsgLoginBack User Login Fail And Offline(%s)"),
												  nlfd2->szUserid);

			nlfd.nmg.nType = NET_MSG_LOGIN_FB;
			nlfd.nResult   = EM_LOGIN_FB_SUB_ALREADYOFFLINE;
			SendClient(dwClient, &nlfd); // ฐแฐ๚ภผ

			return;
		}
		else // ทฮฑืภฮ ฝวฦะภฬฐํ ฟยถ๓ภฮภฬม๖ธธ IP, ID ฐก ภฯฤกวฯม๖ พสภปถง
		{
			// ว๖ภ็ป็ฟ๋ภฺดย ด๋ฑโ
			CConsoleMessage::GetInstance()->Write(
		                                          _T("GsMsgLoginBack User Login Fail And ID/PWD Wrong(%s)"),
												  nlfd2->szUserid);
			return;
		}
	}

}

/*
* ภฯน ทฮฑืภฮ ฐแฐ๚ : id / pwd ภิทยฝร
*/
void CAgentServer::MsgLogInBack (NET_LOGIN_FEEDBACK_DATA2* nlfd2)
{
	if (ProtectOfflineLoginBack(nlfd2)) return;
	NET_LOGIN_FEEDBACK_DATA		nlfd;

	nlfd.nmg.nType = NET_MSG_LOGIN_FB;
	
	DWORD	dwClient   = (DWORD) nlfd2->nClient;
	DWORD	dwSndBytes = 0;
	int		nUserNum   = 0;		

	//int		nTestNum   = 100;

    // ทฮฑืภฮ ผบฐ๘
	if (nlfd2->nResult == EM_LOGIN_FB_SUB_OK)
	{
		// ทฮฑืภฮ ผบฐ๘ภฬฐํ ฟยถ๓ภฮภฬฐํ IP, ID ฐก ตฟภฯวาถง...
		if ((m_pClientManager->IsOnline(dwClient) == true) &&
			(strcmp(m_pClientManager->GetClientIP(dwClient), nlfd2->szIp) == 0) &&
			(strcmp(m_pClientManager->GetUserID(dwClient),   nlfd2->szUserid) == 0) /*&&
			nTestNum != 100*/ )
		{
			nlfd.nResult    = nlfd2->nResult;

			if (nlfd2->uChaRemain     > MAX_CHAR_LENGTH)
			{
				CConsoleMessage::GetInstance()->Write(_T("uChaRemain Error : %hu"),nlfd2->uChaRemain);	
				nlfd2->uChaRemain     = 0;
			}
			if (nlfd2->uChaTestRemain > MAX_CHAR_LENGTH)
			{
				CConsoleMessage::GetInstance()->Write(_T("uChaTestRemain Error : %hu"),nlfd2->uChaTestRemain);	
				nlfd2->uChaTestRemain = 0;
			}

			nlfd.uChaRemain = nlfd2->uChaRemain;

			m_pClientManager->SetAccountPass  (dwClient, true);
			m_pClientManager->SetUserNum      (dwClient, nlfd2->nUserNum);       // ภฏภ๚น๘ศฃ
			m_pClientManager->SetLoginTime    (dwClient);                        // ทฮฑืภฮ ฝรฐฃ
			m_pClientManager->SetUserType     (dwClient, nlfd2->nUserType);      // ภฏภ๚ลธภิผผฦร
			m_pClientManager->SetChaRemain	  (dwClient, nlfd2->uChaRemain);     // ธธต้ผ๖ ภึดย ฤณธฏลอ ฐนผ๖
			m_pClientManager->SetChaTestRemain(dwClient, nlfd2->uChaTestRemain); // ลืฝบฦฎ ผญน๖ฟกผญ ธธต้ ผ๖ ภึดย ฤณธฏลอ ฐนผ๖
			m_pClientManager->SetPremiumDate  (dwClient, nlfd2->tPremiumTime);   // วมธฎนฬพ๖ ผญบ๑ฝบ ฑโฐฃ
			m_pClientManager->SetChatBlockDate(dwClient, nlfd2->tChatBlockTime); // รคฦร บํทฯ ฑโฐฃ		

			/*dmk14 level required gametime*/
			m_pClientManager->SetGainGameTime ( dwClient, nlfd2->bGameTime );

			//m_pClientManager->SetUserPCID(dwClient, nlfd2->szPCID);
			//userpanel
			m_pClientManager->SetUserPoint ( dwClient , nlfd2->uUserPoints );
			m_pClientManager->SetBattlePoint ( dwClient , nlfd2->uBattlePoints );
			m_pClientManager->SetUserEmail ( dwClient , nlfd2->szUserEmail );
			m_pClientManager->SetChinaGameTime( dwClient, nlfd2->nChinaGameTime );
/*
			// ณปบฮ ลืฝบฦฎธฆ ภงวุผญ ธปทนภฬฝรพฦ User Class Typeภป ร฿ฐกวัดู.
			m_pClientManager->SetMyClass	  ( dwClient, nlfd2->nMyCC_Class );  // ธปทนภฬฝรพฦ ป็ฟ๋ภฺ Class Type
*/
//			m_pClientManager->SetThaiClass	  ( dwClient, nlfd2->nThaiCC_Class ); // ลืฝบฦฎฟ๋

			m_pClientManager->SetLastLoginDate( dwClient, nlfd2->tLastLoginTime ); // ม฿ฑน, บฃฦฎณฒ LastLoginDate ผผฦร
#if defined( VN_PARAM ) || defined(_RELEASED) //vietnamtest%%%
			m_pClientManager->SetVTGameTime( dwClient, nlfd2->nVTGameTime ); // บฃฦฎณฒ ฐิภำฝรฐฃ ผผฦร
#endif

			m_pClientManager->SetAccountPass(dwClient, true); // ภฮม๕ล๋ฐ๚ว฿ภฝ

			// DBฟกผญ ฟฌป๊ตศ ฑุฐญบฮ ณฒ/ฟฉ ปผบ ฐกดษ ผภฺธฆ ผญน๖ฐก ฐกม๖ฐํ ภึดยดู. (ณฒฟฉ ผบบฐ บฏฐๆฤซตๅฟก ต๛ธฅ ร฿ฐก)
			m_pClientManager->SetExtremeCreateDBM( dwClient, nlfd2->nExtremeM );
			m_pClientManager->SetExtremeCreateDBW( dwClient, nlfd2->nExtremeW );


			// ผบบฐ บฏฐๆ ฤซตๅ ร฿ฐกฟก ต๛ธฅ ฑุฐญบฮ ปผบ มถฐว ร฿ฐก รผลฉ ภพ๗
			
			// ฑุฐญบฮ ณฒภฺ ปผบมถฐวภฬ 0ภฬวฯภฯ ฐๆฟ์..
			if( nlfd2->nExtremeM < 0 )
			{
				nlfd2->nExtremeW += nlfd2->nExtremeM;
				nlfd2->nExtremeM = 0;
			}

			// ฑุฐญบฮ ฟฉภฺ ปผบมถฐวภฬ 0ภฬวฯภฯ ฐๆฟ์..
			if( nlfd2->nExtremeW < 0 )
			{
				nlfd2->nExtremeM += nlfd2->nExtremeW;
				nlfd2->nExtremeW = 0;
			}

			// ฑุฐญบฮ ณฒ/ฟฉ ปผบ ฐกดษ ผภฺธฆ ณัฐมุดู.
// ฑุฐญบฮ ร฿ฐก
#if	defined(_RELEASED) || defined(KRT_PARAM) || defined(KR_PARAM) || defined ( TW_PARAM ) || defined(HK_PARAM) 
			nlfd.nExtremeM = nlfd2->nExtremeM;
			nlfd.nExtremeW = nlfd2->nExtremeW;
#else
			nlfd.nExtremeM = nlfd2->nExtremeM = 0;
			nlfd.nExtremeW = nlfd2->nExtremeW = 0;
#endif
			nlfd.nCheckFlag = nlfd2->nCheckFlag; // วัฑน CheckFlag Testธฆ ภงวุผญ ร฿ฐก

			// ฑุฐญบฮ ณฒ/ฟฉ ปผบ ฐกดษ ผภฺธฆ ผญน๖ฐก ฐกม๖ฐํ ภึดยดู. (วุลทนๆม๖)
			m_pClientManager->SetExtremeCreateM( dwClient, nlfd2->nExtremeM );
			m_pClientManager->SetExtremeCreateW( dwClient, nlfd2->nExtremeW );

#if defined(_RELEASED) || defined(TW_PARAM) || defined(TH_PARAM) || defined(HK_PARAM) // ***Tracing Log print
			int nTracing = CheckTracingUser( nlfd2->szUserid, nlfd2->nUserNum );
			if( nTracing != -1 )
			{
				m_vecTracingData[nTracing].dwOnLine       = TRUE;
				m_vecTracingData[nTracing].dwUserNum      = nlfd2->nUserNum;
				m_vecTracingData[nTracing].nConnectServer = m_nServerGroup;
				m_vecTracingData[nTracing].strAccount     = nlfd2->szUserid;

				CDebugSet::ToTracingFile( nlfd2->szUserid, "############ Tracing User Login ############" );
				CDebugSet::ToTracingFile( nlfd2->szUserid, "Account: [%s], UserNum: [%u], IP: [%s]", nlfd2->szUserid, nlfd2->nUserNum, nlfd2->szIp );
				NET_UPDATE_TRACINGCHAR msg;
				msg.tracingData = m_vecTracingData[nTracing];
				msg.updateNum   = nTracing;
							
				SendSession( &msg );
			}

#endif

#if defined ( HK_PARAM )  || defined ( TW_PARAM ) //|| defined ( _RELEASED ) // Apex ภ๛ฟ๋( ศซฤแ )
			APEX_SERVER::NoticeApexProxy_UserLogin( dwClient, nlfd2->szUserid );

			char* szIp = m_pClientManager->GetClientIP( dwClient );
			int nIp  = inet_addr(szIp);

			APEX_SERVER::NoticeApexProxy_UserIP( dwClient, nIp );
#endif

			SendClient(dwClient, &nlfd); // ฐแฐ๚ภผ
			return;
		}
		// ทฮฑืภฮผบฐ๘ภฬม๖ธธ ภฬนฬ ฟภวมถ๓ภฮภฯถง...
		else if (m_pClientManager->IsOnline(dwClient) == false /*|| nTestNum == 100*/ )
		{
			// ทฮฑืพฦฟ๔ ฝรลฒดู.
			COdbcManager::GetInstance()->UserLogoutSimple (nlfd2->szUserid);
			// COdbcManager::GetInstance()->UserLogoutSimple2(nlfd2->nUserNum);
			CConsoleMessage::GetInstance()->Write(
		                                          _T("MsgLoginBack User Already Offline"));			

			nlfd.nmg.nType = NET_MSG_LOGIN_FB;
			nlfd.nResult   = EM_LOGIN_FB_SUB_ALREADYOFFLINE;
			SendClient(dwClient, &nlfd); // ฐแฐ๚ภผ

				return;
		}
		// ทฮฑืภฮผบฐ๘, ฟยถ๓ภฮภฬม๖ธธ ip, id ฐก ฦฒธฑถง...
		else 
		{
			// ฑโมธป็ฟ๋ภฺดย ทฮฑืพฦฟ๔ ฝรลฐฐํ
			COdbcManager::GetInstance()->UserLogoutSimple (nlfd2->szUserid);
			// COdbcManager::GetInstance()->UserLogoutSimple2(nlfd2->nUserNum);

			CConsoleMessage::GetInstance()->Write(
		                                          _T("MsgLoginBack User IP/ID Wrong(%s)"),
												  nlfd2->szUserid);			

			// ว๖ภ็ป็ฟ๋ภฺดย ด๋ฑโฝรลฒดู.
			// ว๖ภ็ ป็ฟ๋ภฺฐก ทฮฑืภฮ ฟไรปม฿ภฯ ฐกดษผบภฬ ภึดู.
			return;
		}
	}
	else // ทฮฑืภฮ ฝวฦะภฯถง
	{
		m_pClientManager->SetAccountPass(dwClient, false); // ภฮม๕ล๋ฐ๚ ฝวฦะ
		m_pClientManager->SetAccountPassing(dwClient, false);

		// ทฮฑืภฮ ฝวฦะภฬฐํ ฟยถ๓ภฮภฬฐํ IP, ID ภฯฤกวฯฐลณช ม฿บนตศ ทฮฑืภฮภฯ ฐๆฟ์
		if ((m_pClientManager->IsOnline(dwClient) == true) &&
			(strcmp(m_pClientManager->GetClientIP(dwClient), nlfd2->szIp) == 0) &&
			(strcmp(m_pClientManager->GetUserID(dwClient), nlfd2->szUserid) == 0) /*&&
			nTestNum != 100*/  )
		{
			if( nlfd2->nResult == EM_LOGIN_FB_SUB_DUP )
			{

				bool bFind = FALSE;
				int i;
				for ( i = NET_RESERVED_SLOT; i < m_nMaxClient; ++i )
				{
					// ฟยถ๓ภฮ ป๓ลยภฮฐๆฟ์
					if ( /*(strcmpi(m_pClientManager->GetUserID(i), nlfd2->szUserid) == 0) ||*/
						  m_pClientManager->GetUserNum(i) == nlfd2->nUserNum )
					{
						if( i != dwClient )
						{
							CloseClient(i);
							bFind = TRUE;
							CConsoleMessage::GetInstance()->Write(_T("MsgLoginBack Duplication Login CloseClient(ID: %s ClientID: %d )"),
																	nlfd2->szUserid, dwClient );
							break;
						}
					}
				}

				if( bFind == FALSE )
				{
					COdbcManager::GetInstance()->UserLogoutSimple (nlfd2->szUserid);

					CConsoleMessage::GetInstance()->Write(_T("MsgLoginBack Duplication Login UserLogoutSimple(ID: %s ClientID: %d )"),
															nlfd2->szUserid, dwClient );
				}
			}


			nlfd.nResult = nlfd2->nResult;
			SendClient(dwClient, &nlfd);
			return;
		}
		// ทฮฑืภฮ ฝวฦะภฬฐํ ภฬนฬ ฟภวมถ๓ภฮภฯถง...
		else if (m_pClientManager->IsOnline(dwClient) == false /*|| nTestNum == 100*/ )
		{
			CConsoleMessage::GetInstance()->Write(
		                                          _T("MsgLoginBack User Login Fail And Offline(%s)"),
												  nlfd2->szUserid);

			nlfd.nmg.nType = NET_MSG_LOGIN_FB;
			nlfd.nResult   = EM_LOGIN_FB_SUB_ALREADYOFFLINE;
			SendClient(dwClient, &nlfd); // ฐแฐ๚ภผ

			return;
		}
		else // ทฮฑืภฮ ฝวฦะภฬฐํ ฟยถ๓ภฮภฬม๖ธธ IP, ID ฐก ภฯฤกวฯม๖ พสภปถง
		{
			// ว๖ภ็ป็ฟ๋ภฺดย ด๋ฑโ
			CConsoleMessage::GetInstance()->Write(
		                                          _T("MsgLoginBack User Login Fail And ID/PWD Wrong(%s)"),
												  nlfd2->szUserid);
			return;
		}
	}
}


///////////////////////////////////////////////////////////////////////////////
// ดูภฝ : ทฮฑืภฮ
/*
void CAgentServer::DaumMsgLogin(MSG_LIST* pMsg)
{
	if (m_nServiceProvider != SP_KOREA) return;

	if (pMsg == NULL) return;

	// ภฬนฬ ภฮม๕ม฿ภำ...
	if (m_pClientManager->IsAccountPassing(pMsg->dwClient) == true)
	{
		return;
	}
	else // ภฮม๕ม฿ภธทฮ ผผฦร
	{
		m_pClientManager->SetAccountPassing(pMsg->dwClient, true);
	}

	char szDaumGID[DAUM_MAX_GID_LENGTH+1] = {0};
	char szDaumUID[DAUM_MAX_UID_LENGTH+1] = {0};
	char szDaumSSNHEAD[DAUM_MAX_SSNHEAD_LENGTH+1] = {0};
	char szDaumSEX[DAUM_MAX_SEX_LENGTH+1] = {0};

	CString strDaumGID;
	CString strDaumUID;
	CString strDaumSSNHEAD;
	CString strDaumSEX;	

	DWORD dwClient=0;

	DAUM_NET_LOGIN_DATA* pLogin = NULL;
    pLogin = reinterpret_cast<DAUM_NET_LOGIN_DATA*> (pMsg->Buffer);	

	if (pLogin == NULL) return;

	dwClient = pMsg->dwClient;

	NET_LOGIN_FEEDBACK_DATA	nlfd;	
	nlfd.nmg.nType = NET_MSG_LOGIN_FB;

	m_pClientManager->SetAccountPass(dwClient, false); // ภฮม๕ล๋ฐ๚ ฝวฦะ

	// มขผำวฯทมดย รคณฮ ฐหป็
	int nChannel = pLogin->nChannel;

	// รคณฮ น๘ศฃฐก ฟรนูธฅม๖ ฐหป็วัดู.
	if (nChannel < 0 || nChannel >= m_nServerChannelNumber)
	{
		NET_LOGIN_FEEDBACK_DATA		nlfd;
		nlfd.nmg.nType = NET_MSG_LOGIN_FB;
		nlfd.nResult   = EM_LOGIN_FB_CH_FULL;
		SendClient(dwClient, &nlfd); // ฐแฐ๚ภผ
		CloseClient(dwClient); // มขผำมพทแ

		CConsoleMessage::GetInstance()->Write(
			                                  _T("ERROR:DaumMsgLogin Invalid Channel Number (Channel:%d)"),
			                                  nChannel);
		return;
	}

	// วุด็ รคณฮภป มถป็วุผญ full ภฮม๖ ฐหป็วุพ฿ วัดู.
	if (IsChannelFull(nChannel) == true)
	{
		// วุด็ รคณฮภฬ full ภฬธ้ ฟฌฐแภป ฒ๗พ๎พ฿ วัดู.
		// Full ภฯ ฐๆฟ์ รณธฎวัดู.
        NET_LOGIN_FEEDBACK_DATA		nlfd;
		nlfd.nmg.nType = NET_MSG_LOGIN_FB;
		nlfd.nResult   = EM_LOGIN_FB_CH_FULL;
		SendClient(dwClient, &nlfd); // ฐแฐ๚ภผ
		CloseClient(dwClient); // มขผำมพทแ
		CConsoleMessage::GetInstance()->Write(
											  _T("CH(%d) is FULL"),
			                                  nChannel);
		return;
	}
	else
	{
		if (m_pClientManager->GetChannel(dwClient) == -1) // ฝลฑิมขผำภฺ
		{
			// Full ภฬ พฦดาฐๆฟ์ วุด็ รคณฮ ภฏภ๚ผ๖ธฆ 1 ม๕ฐกฝรลฒดู.
			IncreaseChannelUser(nChannel);
			// ลฌถ๓ภฬพ๐ฦฎฟก รคณฮน๘ศฃธฆ ผผฦรวัดู.
			m_pClientManager->SetChannel(dwClient,nChannel);
		} // if (m_pClientManager->GetChannel(dwClient) == -1) // ฝลฑิมขผำภฺ
		else // ฑโมธมขผำภฺ
		{
		}
	}

	try
	{
		if (m_DaumAuth.SetSource(pLogin->szParameter) == false)
		{
			// มคป๓ภ๛ภฬม๖ พสภบ ตฅภฬลอภฬฑโ ถงนฎฟก ภ฿ธ๘ตศ ป็ฟ๋ภฺภำ.
			nlfd.nResult = EM_LOGIN_FB_SUB_UNCON;
			SendClient(dwClient, &nlfd);
			CConsoleMessage::GetInstance()->Write(
				                                  _T("DaumMsgLogin SetSource Failed (%s)"),
												  pLogin->szParameter);
			return;
		}
		else
		{
			// "GID": GameID   (ป็ฟ๋ภฺฐก ม๗มข ภิทยว฿ด๘ ID) - e.g. test1     16 ภฺธฎ
			// "UID": UniqueID (ฝรฝบลภฬ บฮฟฉวั ป็ฟ๋ภฺ ID) - e.g. 15ftgr     6 ภฺธฎ
			// "SSNHEAD": ปณโฟ๙ภฯ - e.g. 731201                             6 ภฺธฎ
			// "SEX": ผบบฐ(M:ณฒภฺ, F:ฟฉภฺ)                                   1 ภฺธฎ
			// "NAMECHECK": ฝวธํศฎภฮ ฟฉบฮ(1=ว฿ภฝ, 0=พศว฿ภฝ)                  1 ภฺธฎ
			// "IP": มขผำวั IP
			// "STATUS": ป็ฟ๋ภฺ ป๓ลย(A: มคศธฟ๘, W: มุศธฟ๘(ฑโศนฟนมค), D: ลปล๐ฝลรปศธฟ๘, B: บาทฎภฏภ๚)
			
			if (m_DaumAuth.IsTimeExpired() == TRUE) 
			{
				// ภฮม๕ฝรฐฃภฬ รสฐ๚ตศ ป็ฟ๋ภฺภฬฑโ ถงนฎฟก, ภฅฟก ภ็มขผำภป วฯถ๓ดย ธฝรม๖ธฆ บธณฝดู.			
				nlfd.nResult = EM_LOGIN_FB_SUB_EXPIRED;
				SendClient(dwClient, &nlfd);				
				CConsoleMessage::GetInstance()->Write(
					                                  _T("Daum:Login time expired"));
				return;
			}
			// GIDธฆ พ๒พ๎ฟยดู.
			if (m_DaumAuth.GetData("GID", szDaumGID, DAUM_MAX_GID_LENGTH) == FALSE)
			{
				// GIDฐก พ๘ภธดฯ ฟกทฏรณธฎ.			
				nlfd.nResult = EM_LOGIN_FB_SUB_GID_ERR;
				SendClient(dwClient, &nlfd);
				CConsoleMessage::GetInstance()->Write(
					                                  _T("Daum:GID is not exist"));
				return;
			}		
			// UIDธฆ พ๒พ๎ฟยดู.
			if (m_DaumAuth.GetData("UID", szDaumUID, DAUM_MAX_UID_LENGTH) == FALSE)
			{
				// UIDฐก พ๘ภธดฯ ฟกทฏรณธฎ.			
				nlfd.nResult = EM_LOGIN_FB_SUB_UID_ERR;
				SendClient(dwClient, &nlfd);
				CConsoleMessage::GetInstance()->Write(
					                                  _T("Daum:UID is not exist"));
				return;
			}

			if (m_DaumAuth.GetData("SSNHEAD", szDaumSSNHEAD, DAUM_MAX_SSNHEAD_LENGTH) == FALSE)
			{
				// มึนฮน๘ศฃ ฟกทฏรณธฎ.			
				nlfd.nResult = EM_LOGIN_FB_SUB_SSNHEAD;
				SendClient(dwClient, &nlfd);
				CConsoleMessage::GetInstance()->Write(
					                                  _T("Daum:SSNHEAD is not exist"));
				return;
			}
			m_DaumAuth.GetData("SEX", szDaumSEX, DAUM_MAX_SEX_LENGTH);

			strDaumGID = szDaumGID;
			strDaumUID = szDaumUID;
			strDaumSSNHEAD = szDaumSSNHEAD;
			strDaumSEX = szDaumSEX;

			strDaumGID.Trim(_T(" "));
			strDaumUID.Trim(_T(" "));
			strDaumSSNHEAD.Trim(_T(" "));
			strDaumSEX.Trim(_T(" "));

			// ผบภฮภฮม๕
			if (m_bAdult)
			{
				if (SERVER_UTIL::CheckAdult(strDaumSSNHEAD,18) == false)
				{
					// ผบภฮภฮม๕ ฟกทฏรณธฎ.			
					nlfd.nResult = EM_LOGIN_FB_SUB_ADULT;
					SendClient(dwClient, &nlfd);
					CConsoleMessage::GetInstance()->Write(
						                                  _T("Daum:Adult authorize failed")); // ผบภฮภฮม๕ ฝวฦะ
					return;
				}
			}

			CConsoleMessage::GetInstance()->WriteConsole(
				_T("(UID:%s)(GID:%s)"),
				strDaumUID.GetString(), 
				strDaumGID.GetString() );

			// ป็ฟ๋ภฺ UID ผผฦร
			m_pClientManager->SetUserID(dwClient, strDaumUID.GetString());	

			// ป็ฟ๋ภฺ UID ธฆ บ๑ฑณ, ฑืฟก ธยดย ทฮฑืภฮ ววตๅน้ ตฅภฬลธธฆ ภผวัดู.
			CAgentDaumUserCheck* pAction = new CAgentDaumUserCheck(strDaumGID.GetString(),
														           strDaumUID.GetString(),
									                               strDaumSSNHEAD.GetString(),
														           strDaumSEX.GetString(),
														           m_pClientManager->GetClientIP(dwClient),
														           m_nServerGroup,
											 			           m_nServerNum,
														           0,
														           dwClient);
			COdbcManager::GetInstance()->AddUserJob((CDbAction*) pAction);
		}
	}
	catch (_com_error &e)
	{
		CConsoleMessage::GetInstance()->Write( 
			                                  _T("DAUM:DLL Exception %s"),
											  e.ErrorMessage());
	}
	catch (HRESULT hr)
	{
		_com_error error(hr);
		CConsoleMessage::GetInstance()->Write(
			                                  _T("DAUM:DLL Exception %s"),
											  error.ErrorMessage());
	}
}
*/

void CAgentServer::DaumMsgLogin(MSG_LIST* pMsg)
{
	if (m_nServiceProvider != SP_KOREA) return;

	if (pMsg == NULL) return;

	// ทฮฑืภฮ ฝรตตศฝผ๖ฐก 5ศธ ภฬป๓ภฬธ้ มขผำภป มพทแวัดู.
	if (m_pClientManager->GetLoginAttempt(pMsg->dwClient) > 5)
	{
		CConsoleMessage::GetInstance()->Write(
			
			_T("WARNING:User Login Attempt is over 5 times %s"),
			m_pClientManager->GetClientIP(pMsg->dwClient) );
		CloseClient( pMsg->dwClient ); // มขผำมพทแ		
		return;
	}

	// ภฬนฬ ภฮม๕ม฿ภำ...
	if (m_pClientManager->IsAccountPassing(pMsg->dwClient) == true)
	{
		return;
	}
	else // ภฮม๕ม฿ภธทฮ ผผฦร
	{
		m_pClientManager->SetAccountPassing(pMsg->dwClient, true);
	}

	DWORD dwClient=0;

	DAUM_NET_LOGIN_DATA* pLogin = NULL;
    pLogin = reinterpret_cast<DAUM_NET_LOGIN_DATA*> (pMsg->Buffer);	

	if (pLogin == NULL) return;

	dwClient = pMsg->dwClient;

	NET_LOGIN_FEEDBACK_DATA	nlfd;	
	nlfd.nmg.nType = NET_MSG_LOGIN_FB;

	m_pClientManager->SetAccountPass(dwClient, false); // ภฮม๕ล๋ฐ๚ ฝวฦะ

	// มขผำวฯทมดย รคณฮ ฐหป็
	int nChannel = pLogin->nChannel;

	// รคณฮ น๘ศฃฐก ฟรนูธฅม๖ ฐหป็วัดู.
	if (nChannel < 0 || nChannel >= m_nServerChannelNumber)
	{
		NET_LOGIN_FEEDBACK_DATA		nlfd;
		nlfd.nmg.nType = NET_MSG_LOGIN_FB;
		nlfd.nResult   = EM_LOGIN_FB_CH_FULL;
		SendClient(dwClient, &nlfd); // ฐแฐ๚ภผ
//		CloseClient(dwClient); // มขผำมพทแ

		CConsoleMessage::GetInstance()->Write(
			                                  _T("ERROR:DaumMsgLogin Invalid Channel Number (Channel:%d)"),
			                                  nChannel);
		return;
	}

	// วุด็ รคณฮภป มถป็วุผญ full ภฮม๖ ฐหป็วุพ฿ วัดู.
	if (IsChannelFull(nChannel) == true)
	{
		// วุด็ รคณฮภฬ full ภฬธ้ ฟฌฐแภป ฒ๗พ๎พ฿ วัดู.
		// Full ภฯ ฐๆฟ์ รณธฎวัดู.
        NET_LOGIN_FEEDBACK_DATA		nlfd;
		nlfd.nmg.nType = NET_MSG_LOGIN_FB;
		nlfd.nResult   = EM_LOGIN_FB_CH_FULL;
		SendClient(dwClient, &nlfd); // ฐแฐ๚ภผ
//		CloseClient(dwClient); // มขผำมพทแ
		CConsoleMessage::GetInstance()->Write(
											  _T("CH(%d) is FULL"),
			                                  nChannel);
		return;
	}
	else
	{
		if (m_pClientManager->GetChannel(dwClient) == -1) // ฝลฑิมขผำภฺ
		{
			// Full ภฬ พฦดาฐๆฟ์ วุด็ รคณฮ ภฏภ๚ผ๖ธฆ 1 ม๕ฐกฝรลฒดู.
			IncreaseChannelUser(nChannel);
			// ลฌถ๓ภฬพ๐ฦฎฟก รคณฮน๘ศฃธฆ ผผฦรวัดู.
			m_pClientManager->SetChannel(dwClient,nChannel);
		} // if (m_pClientManager->GetChannel(dwClient) == -1) // ฝลฑิมขผำภฺ
		else // ฑโมธมขผำภฺ
		{
		}
	}

	// UUID Check
	// UUID copy
	TCHAR szUUID[UUID_STR_LENGTH] = {0};

	if (UF_CheckClientExeCRC(pLogin->dwExeCRC, CCfg::GetInstance()->GetClientExeCRC()) != 0)
	{
		nlfd.nResult = EM_LOGIN_FB_SUB_FAIL;
		SendClient(dwClient, &nlfd);
		m_pClientManager->SetAccountPassing(dwClient, false);

		CConsoleMessage::GetInstance()->Write(
			_T("ERROR:DaumMsgLogin Client exe CRC mismatch (client:0x%08X expected:0x%08X)"),
			pLogin->dwExeCRC, CCfg::GetInstance()->GetClientExeCRC());
		return;
	}

	StringCchCopy( szUUID, UUID_STR_LENGTH, pLogin->szUUID);

	// ทฮฑืภฮ ฐ๚มคภฬ ณกณชฐํ ฐ่มคภป รผลฉวฯฑโ ภงวุผญ UUID ธฆ ผผฦรวัดู.
	// วุลทภป ล๋วุผญ ดูธฅ UUID ภฮฐอรณทณ ผำภฯ ฐกดษผบภฬ ภึดู.
	m_pClientManager->KorSetUUID( dwClient, szUUID );

	// UUIDธฆ ภฬฟ๋วุผญ ป็ฟ๋ภฺ มคบธธฆ รผลฉวัดู.
	CAgentDaumUserCheck* pAction = new CAgentDaumUserCheck(
		szUUID,
		m_pClientManager->GetClientIP(dwClient),
		m_nServerGroup,
		m_nServerNum,
		0,
		dwClient );

	COdbcManager::GetInstance()->AddUserJob((CDbAction*) pAction);	
}

///////////////////////////////////////////////////////////////////////////////
// ดูภฝ : ทฮฑืภฮ ฐแฐ๚
void CAgentServer::DaumMsgLoginBack(DAUM_NET_LOGIN_FEEDBACK_DATA2* nlfd2)
{
	if (nlfd2 == NULL) return;

	NET_LOGIN_FEEDBACK_DATA	nlfd;
	
	nlfd.nmg.nType = NET_MSG_LOGIN_FB;

	DWORD	dwClient   = static_cast<DWORD> (nlfd2->nClient);
	DWORD	dwSndBytes = 0;
	int		nUserNum   = 0;

	// ทฮฑืภฮ ฟไรปวั ลฌถ๓ภฬพ๐ฦฎฟอ ตฟภฯวัม๖ ฐหป็วัดู.
	nlfd.nmg.nType       = NET_MSG_LOGIN_FB;
	nlfd.nGameProgramVer = m_nVersion;
	nlfd.nPatchProgramVer= m_nPatchVersion;

	m_pClientManager->SetUserID(dwClient, nlfd2->szDaumGID);

	if (nlfd2->nResult == EM_LOGIN_FB_SUB_OK) // ทฮฑืภฮ ผบฐ๘ภฯถง
	{
		// ฟยถ๓ภฮภฬฐํ IP, ID ฐก ตฟภฯวาถง...
		if ((m_pClientManager->IsOnline(dwClient) == true) &&
			(strcmp(m_pClientManager->GetClientIP(dwClient), nlfd2->szIp) == 0) &&
			(strcmp(m_pClientManager->KorGetUUID(dwClient), nlfd2->szUUID) == 0))
		{
			m_pClientManager->SetAccountPass(dwClient, true); // ภฮม๕ล๋ฐ๚ ผบฐ๘

			StringCchCopy( nlfd.szDaumGID, DAUM_MAX_GID_LENGTH+1, nlfd2->szDaumGID );

			nlfd.nResult    = nlfd2->nResult;
            
			if (nlfd2->uChaRemain     > MAX_CHAR_LENGTH)
			{
				CConsoleMessage::GetInstance()->Write(_T("uChaRemain Error : %hu"),nlfd2->uChaRemain);	
				nlfd2->uChaRemain     = 0;
			}
			if (nlfd2->uChaTestRemain > MAX_CHAR_LENGTH)
			{
				CConsoleMessage::GetInstance()->Write(_T("uChaTestRemain Error : %hu"),nlfd2->uChaTestRemain);	
				nlfd2->uChaTestRemain = 0;
			}

            if (CCfg::GetInstance()->IsTestServer()) 
            {
                nlfd.uChaRemain = nlfd2->uChaTestRemain;
            }
            else 
            {
                nlfd.uChaRemain = nlfd2->uChaRemain;
            }

			
			// Daum ฦะฝบฟ๖ตๅธฆ นฑโภงวั Check Flag ฐช
			nlfd.nCheckFlag = nlfd2->nCheckFlag;

			m_pClientManager->SetAccountPass  (dwClient, true);
            m_pClientManager->SetUserNum      (dwClient, nlfd2->nUserNum);
			m_pClientManager->SetLoginTime    (dwClient);
			m_pClientManager->SetUserType     (dwClient, nlfd2->nUserType);      // ภฏภ๚ลธภิผผฦร
			m_pClientManager->SetChaRemain	  (dwClient, nlfd2->uChaRemain);     // ธธต้ผ๖ ภึดย ฤณธฏลอ ฐนผ๖
			m_pClientManager->SetChaTestRemain(dwClient, nlfd2->uChaTestRemain); // ลืฝบฦฎ ผญน๖ฟกผญ ธธต้ ผ๖ ภึดย ฤณธฏลอ ฐนผ๖
            m_pClientManager->SetPremiumDate  (dwClient, nlfd2->tPremiumTime);   // Premium ฑโฐฃ
			m_pClientManager->SetChatBlockDate(dwClient, nlfd2->tChatBlockTime); // รคฦร บํทฯ ฑโฐฃ

			// DBฟกผญ ฟฌป๊ตศ ฑุฐญบฮ ณฒ/ฟฉ ปผบ ฐกดษ ผภฺธฆ ผญน๖ฐก ฐกม๖ฐํ ภึดยดู. (ณฒฟฉ ผบบฐ บฏฐๆฤซตๅฟก ต๛ธฅ ร฿ฐก)
			m_pClientManager->SetExtremeCreateDBM( dwClient, nlfd2->nExtremeM );
			m_pClientManager->SetExtremeCreateDBW( dwClient, nlfd2->nExtremeW );

			// ผบบฐ บฏฐๆ ฤซตๅ ร฿ฐกฟก ต๛ธฅ ฑุฐญบฮ ปผบ มถฐว ร฿ฐก รผลฉ ภพ๗

			// ฑุฐญบฮ ณฒภฺ ปผบมถฐวภฬ 0ภฬวฯภฯ ฐๆฟ์..
			if( nlfd2->nExtremeM < 0 )
			{
				nlfd2->nExtremeW += nlfd2->nExtremeM;
				nlfd2->nExtremeM = 0;
			}
			// ฑุฐญบฮ ฟฉภฺ ปผบมถฐวภฬ 0ภฬวฯภฯ ฐๆฟ์..
			if( nlfd2->nExtremeW < 0 )
			{
				nlfd2->nExtremeM += nlfd2->nExtremeW;
				nlfd2->nExtremeW = 0;
			}

// ฑุฐญบฮ ณฒ/ฟฉ ปผบ ฐกดษ ผภฺธฆ ณัฐมุดู.
// ฑุฐญบฮ ร฿ฐก
#if	defined(_RELEASED) || defined(KRT_PARAM) || defined(KR_PARAM) || defined ( TW_PARAM ) || defined(HK_PARAM) 
			nlfd.nExtremeM = nlfd2->nExtremeM;
			nlfd.nExtremeW = nlfd2->nExtremeW;
#else
			nlfd.nExtremeM = nlfd2->nExtremeM = 0;
			nlfd.nExtremeW = nlfd2->nExtremeW = 0;
#endif

			// ฑุฐญบฮ ณฒ/ฟฉ ปผบ ฐกดษ ผภฺธฆ ผญน๖ฐก ฐกม๖ฐํ ภึดยดู. (วุลทนๆม๖)
			m_pClientManager->SetExtremeCreateM( dwClient, nlfd2->nExtremeM );
			m_pClientManager->SetExtremeCreateW( dwClient, nlfd2->nExtremeW );

			SendClient(dwClient, &nlfd);
		}
		// ภฬนฬ ฟภวมถ๓ภฮ
		else if (m_pClientManager->IsOnline(dwClient) == false)
		{
			m_pClientManager->SetAccountPass(dwClient, false); // ภฮม๕ล๋ฐ๚ ฝวฦะ

			COdbcManager::GetInstance()->UserLogoutSimple(nlfd2->szDaumGID);
			CConsoleMessage::GetInstance()->Write(
		                                          _T("DaumMsgLoginBack User Already Offline(%s)"),
												  nlfd2->szDaumGID);
			return;
		}
		// ทฮฑืภฮผบฐ๘, ฟยถ๓ภฮภฬม๖ธธ ip, id ฐก ฦฒธฑถง...
		else 
		{
			m_pClientManager->SetAccountPass(dwClient, false); // ภฮม๕ล๋ฐ๚ ฝวฦะ

			// ฑโมธป็ฟ๋ภฺดย ทฮฑืพฦฟ๔ ฝรลฐฐํ
			COdbcManager::GetInstance()->UserLogoutSimple(nlfd2->szDaumGID);
			CConsoleMessage::GetInstance()->Write(
		                                          _T("DaumMsgLoginBack User IP/ID Wrong(%s)"),
												  nlfd2->szDaumGID);
			// ว๖ภ็ป็ฟ๋ภฺดย ด๋ฑโฝรลฒดู. 
			// ว๖ภ็ ป็ฟ๋ภฺฐก ทฮฑืภฮ ฟไรปม฿ภฯ ฐกดษผบภฬ ภึดู.
			return;
		}
	}
	else // ทฮฑืภฮ ฝวฦะภฯถง
	{
		m_pClientManager->SetAccountPass(dwClient, false); // ภฮม๕ล๋ฐ๚ ฝวฦะ
		m_pClientManager->SetAccountPassing(dwClient, false); // ภฮม๕ม฿ false

		// ทฮฑืภฮ ฝวฦะภฬฐํ ฟยถ๓ภฮภฬฐํ IP, ID ภฯฤก
		if ((m_pClientManager->IsOnline(dwClient) == true) &&
			(strcmp(m_pClientManager->GetClientIP(dwClient), nlfd2->szIp) == 0) &&
			(strcmp(m_pClientManager->GetUserID(dwClient),   nlfd2->szDaumGID) == 0))
		{

			//if( nlfd2->nResult == EM_LOGIN_FB_SUB_DUP )
			//{

			//	bool bFind = FALSE;
			//	int i;
			//	for ( i = NET_RESERVED_SLOT; i < m_nMaxClient; ++i )
			//	{
			//		// ฟยถ๓ภฮ ป๓ลยภฮฐๆฟ์
			//		if ( (strcmpi(m_pClientManager->GetUserID(i), nlfd2->szDaumGID) == 0)  )
			//		{
			//			if( i != dwClient )
			//			{
			//				CloseClient(i);
			//				CConsoleMessage::GetInstance()->Write(_T("DaumMsgLoginBack Duplication Login CloseClient(ID: %s ClientID: %d )"),
			//														nlfd2->szDaumGID, dwClient );
			//				bFind = TRUE;
			//				break;
			//			}
			//		}
			//	}

			//	if( bFind == FALSE )
			//	{
			//		CConsoleMessage::GetInstance()->Write(_T("DaumMsgLoginBack Duplication Login UserLogoutSimple(ID: %s ClientID: %d )"),
			//												nlfd2->szDaumGID, dwClient );
			//		COdbcManager::GetInstance()->UserLogoutSimple (nlfd2->szDaumGID);
			//	}
			//}

			nlfd.nResult = nlfd2->nResult;
			SendClient(dwClient, &nlfd);
		}
		// ทฮฑืภฮ ฝวฦะภฬฐํ ภฬนฬ ฟภวมถ๓ภฮภฯถง...
		else if (m_pClientManager->IsOnline(dwClient) == false)
		{
			CConsoleMessage::GetInstance()->Write(
		                                          _T("DaumMsgLoginBack User Offline AND ID/PWD Wrong(%s)"),
												  nlfd2->szDaumGID);
			return;
		}
		else // ทฮฑืภฮ ฝวฦะภฬฐํ ฟยถ๓ภฮภฬม๖ธธ IP, ID ฐก ภฯฤกวฯม๖ พสภปถง
		{
			CConsoleMessage::GetInstance()->Write(
		                                          _T("DaumMsgLoginBack User Online ID/PWD Wrong(%s)"),
												  nlfd2->szDaumGID);
			// ว๖ภ็ป็ฟ๋ภฺดย ด๋ฑโ
			return;
		}
	}
}

///////////////////////////////////////////////////////////////////////////////
// ดูภฝ : ทฮฑืภฮ ฐแฐ๚
/*
void CAgentServer::DaumMsgLoginBack(DAUM_NET_LOGIN_FEEDBACK_DATA2* nlfd2)
{
	if (nlfd2 == NULL) return;

	NET_LOGIN_FEEDBACK_DATA	nlfd;
	
	nlfd.nmg.nType = NET_MSG_LOGIN_FB;

	DWORD	dwClient   = static_cast<DWORD> (nlfd2->nClient);
	DWORD	dwSndBytes = 0;
	int		nUserNum   = 0;	

	// ทฮฑืภฮ ฟไรปวั ลฌถ๓ภฬพ๐ฦฎฟอ ตฟภฯวัม๖ ฐหป็วัดู.	
	nlfd.nmg.nType       = NET_MSG_LOGIN_FB;
	nlfd.nGameProgramVer = m_nVersion;
	nlfd.nPatchProgramVer= m_nPatchVersion;

	if (nlfd2->nResult == EM_LOGIN_FB_SUB_OK) // ทฮฑืภฮ ผบฐ๘ภฯถง
	{
		// ฟยถ๓ภฮภฬฐํ IP, ID ฐก ตฟภฯวาถง...
		if ((m_pClientManager->IsOnline(dwClient) == true) &&
			(strcmp(m_pClientManager->GetClientIP(dwClient), nlfd2->szIp) == 0) &&
			(strcmp(m_pClientManager->GetUserID(dwClient), nlfd2->szDaumUID) == 0))
		{
			m_pClientManager->SetAccountPass(dwClient, true); // ภฮม๕ล๋ฐ๚ ผบฐ๘

			StringCchCopy( nlfd.szDaumGID, DAUM_MAX_GID_LENGTH+1, nlfd2->szDaumGID );

			nlfd.nResult    = nlfd2->nResult;
            
            if (nlfd2->uChaRemain     > MAX_CHAR_LENGTH) nlfd2->uChaRemain     = 0;
            if (nlfd2->uChaTestRemain > MAX_CHAR_LENGTH) nlfd2->uChaTestRemain = 0;

            if (CCfg::GetInstance()->IsTestServer()) 
            {
                nlfd.uChaRemain = nlfd2->uChaTestRemain;
            }
            else 
            {
                nlfd.uChaRemain = nlfd2->uChaRemain;
            }

			// ฑุฐญบฮ ณฒ/ฟฉ ปผบ ฐกดษ ผภฺธฆ ณัฐมุดู.
#if	defined(_RELEASED) || defined(KRT_PARAM)
			nlfd.nExtremeM = nlfd2->nExtremeM;
			nlfd.nExtremeW = nlfd2->nExtremeW;
#else
			nlfd.nExtremeM = nlfd2->nExtremeM = 0;
			nlfd.nExtremeW = nlfd2->nExtremeW = 0;
#endif
			// Daum ฦะฝบฟ๖ตๅธฆ นฑโภงวั Check Flag ฐช
			nlfd.nCheckFlag = nlfd2->nCheckFlag;

			m_pClientManager->SetAccountPass  (dwClient, true);
            m_pClientManager->SetUserNum      (dwClient, nlfd2->nUserNum);
			m_pClientManager->SetLoginTime    (dwClient);
			m_pClientManager->SetUserType     (dwClient, nlfd2->nUserType);      // ภฏภ๚ลธภิผผฦร
			m_pClientManager->SetChaRemain	  (dwClient, nlfd2->uChaRemain);     // ธธต้ผ๖ ภึดย ฤณธฏลอ ฐนผ๖
			m_pClientManager->SetChaTestRemain(dwClient, nlfd2->uChaTestRemain); // ลืฝบฦฎ ผญน๖ฟกผญ ธธต้ ผ๖ ภึดย ฤณธฏลอ ฐนผ๖
            m_pClientManager->SetPremiumDate  (dwClient, nlfd2->tPremiumTime);   // Premium ฑโฐฃ
			m_pClientManager->SetChatBlockDate(dwClient, nlfd2->tChatBlockTime); // รคฦร บํทฯ ฑโฐฃ

			// ฑุฐญบฮ ณฒ/ฟฉ ปผบ ฐกดษ ผภฺธฆ ผญน๖ฐก ฐกม๖ฐํ ภึดยดู. (วุลทนๆม๖)
			m_pClientManager->SetExtremeCreateM( dwClient, nlfd2->nExtremeM );
			m_pClientManager->SetExtremeCreateW( dwClient, nlfd2->nExtremeW );

			SendClient(dwClient, &nlfd);
		}
		// ภฬนฬ ฟภวมถ๓ภฮ
		else if (m_pClientManager->IsOnline(dwClient) == false)
		{
			m_pClientManager->SetAccountPass(dwClient, false); // ภฮม๕ล๋ฐ๚ ฝวฦะ

			COdbcManager::GetInstance()->UserLogoutSimple(nlfd2->szDaumUID);
			CConsoleMessage::GetInstance()->Write(
		                                          _T("DaumMsgLoginBack User Already Offline(%s)"),
												  nlfd2->szDaumUID);
			return;
		}
		// ทฮฑืภฮผบฐ๘, ฟยถ๓ภฮภฬม๖ธธ ip, id ฐก ฦฒธฑถง...
		else 
		{
			m_pClientManager->SetAccountPass(dwClient, false); // ภฮม๕ล๋ฐ๚ ฝวฦะ

			// ฑโมธป็ฟ๋ภฺดย ทฮฑืพฦฟ๔ ฝรลฐฐํ
			COdbcManager::GetInstance()->UserLogoutSimple(nlfd2->szDaumUID);
			CConsoleMessage::GetInstance()->Write(
		                                          _T("DaumMsgLoginBack User IP/ID Wrong(%s)"),
												  nlfd2->szDaumUID);
			// ว๖ภ็ป็ฟ๋ภฺดย ด๋ฑโฝรลฒดู. 
			// ว๖ภ็ ป็ฟ๋ภฺฐก ทฮฑืภฮ ฟไรปม฿ภฯ ฐกดษผบภฬ ภึดู.
			return;
		}
	}
	else // ทฮฑืภฮ ฝวฦะภฯถง
	{
		m_pClientManager->SetAccountPass(dwClient, false); // ภฮม๕ล๋ฐ๚ ฝวฦะ
		m_pClientManager->SetAccountPassing(dwClient, false); // ภฮม๕ม฿ false

		// ทฮฑืภฮ ฝวฦะภฬฐํ ฟยถ๓ภฮภฬฐํ IP, ID ภฯฤก
		if ((m_pClientManager->IsOnline(dwClient) == true) &&
			(strcmp(m_pClientManager->GetClientIP(dwClient), nlfd2->szIp) == 0) &&
			(strcmp(m_pClientManager->GetUserID(dwClient),   nlfd2->szDaumUID) == 0))
		{
			nlfd.nResult = nlfd2->nResult;
			SendClient(dwClient, &nlfd);
		}
		// ทฮฑืภฮ ฝวฦะภฬฐํ ภฬนฬ ฟภวมถ๓ภฮภฯถง...
		else if (m_pClientManager->IsOnline(dwClient) == false)
		{
			CConsoleMessage::GetInstance()->Write(
		                                          _T("DaumMsgLoginBack User Offline AND ID/PWD Wrong(%s)"),
												  nlfd2->szDaumUID);
			return;
		}
		else // ทฮฑืภฮ ฝวฦะภฬฐํ ฟยถ๓ภฮภฬม๖ธธ IP, ID ฐก ภฯฤกวฯม๖ พสภปถง
		{
			CConsoleMessage::GetInstance()->Write(
		                                          _T("DaumMsgLoginBack User Online ID/PWD Wrong(%s)"),
												  nlfd2->szDaumUID);
			// ว๖ภ็ป็ฟ๋ภฺดย ด๋ฑโ
			return;
		}
	}
}
*/

void CAgentServer::GspMsgLogin( MSG_LIST* pMsg )
{
	if (m_nServiceProvider != SP_GLOBAL) return;

	if (pMsg == NULL) return;
	
	m_pClientManager->IncLoginAttempt( pMsg->dwClient );

	// ทฮฑืภฮ ฝรตตศฝผ๖ฐก 5ศธ ภฬป๓ภฬธ้ มขผำภป มพทแวัดู.
	if (m_pClientManager->GetLoginAttempt(pMsg->dwClient) > 5)
	{
		CConsoleMessage::GetInstance()->Write(
			
			_T("WARNING:User Login Attempt is over 5 times %s"),
			m_pClientManager->GetClientIP(pMsg->dwClient) );
		CloseClient( pMsg->dwClient ); // มขผำมพทแ		
		return;
	}

	// ภฬนฬ ภฮม๕ม฿ภำ...
	if (m_pClientManager->IsAccountPassing( pMsg->dwClient ) == true)
	{
		return;
	}
	else // ภฮม๕ม฿ภธทฮ ผผฦร
	{
		m_pClientManager->SetAccountPassing( pMsg->dwClient, true );
	}	
	
	DWORD dwClient=0;

	GSP_NET_LOGIN_DATA* pLogin = NULL;
    pLogin = reinterpret_cast<GSP_NET_LOGIN_DATA*> (pMsg->Buffer);	

	if (pLogin == NULL) return;

	dwClient = pMsg->dwClient;

	NET_LOGIN_FEEDBACK_DATA	nlfd;	
	nlfd.nmg.nType = NET_MSG_LOGIN_FB;

	m_pClientManager->SetAccountPass( dwClient, false ); // ภฮม๕ล๋ฐ๚ ฝวฦะ

	// มขผำวฯทมดย รคณฮ ฐหป็
	int nChannel = pLogin->nChannel;

	// รคณฮ น๘ศฃฐก ฟรนูธฅม๖ ฐหป็วัดู.
	if (nChannel < 0 || nChannel >= m_nServerChannelNumber)
	{
		NET_LOGIN_FEEDBACK_DATA		nlfd;
		nlfd.nmg.nType = NET_MSG_LOGIN_FB;
		nlfd.nResult   = EM_LOGIN_FB_CH_FULL;
		SendClient(dwClient, &nlfd); // ฐแฐ๚ภผ
//		CloseClient(dwClient); // มขผำมพทแ

		CConsoleMessage::GetInstance()->Write(
			
			_T("ERROR:GspMsgLogin Invalid Channel Number (Channel:%d)"),
			nChannel);
		return;
	}

	// วุด็ รคณฮภป มถป็วุผญ full ภฮม๖ ฐหป็วุพ฿ วัดู.
	if (IsChannelFull( nChannel ) == true)
	{
		// วุด็ รคณฮภฬ full ภฬธ้ ฟฌฐแภป ฒ๗พ๎พ฿ วัดู.
		// Full ภฯ ฐๆฟ์ รณธฎวัดู.
        NET_LOGIN_FEEDBACK_DATA nlfd;
		nlfd.nmg.nType = NET_MSG_LOGIN_FB;
		nlfd.nResult   = EM_LOGIN_FB_CH_FULL;
		SendClient( dwClient, &nlfd ); // ฐแฐ๚ภผ
//		CloseClient( dwClient ); // มขผำมพทแ
		CConsoleMessage::GetInstance()->Write(
			
			_T("CH(%d) is FULL"),
			nChannel );
		return;
	}
	else
	{
		if (m_pClientManager->GetChannel( dwClient ) == -1) // ฝลฑิมขผำภฺ
		{
			// Full ภฬ พฦดาฐๆฟ์ วุด็ รคณฮ ภฏภ๚ผ๖ธฆ 1 ม๕ฐกฝรลฒดู.
			IncreaseChannelUser( nChannel );
			// ลฌถ๓ภฬพ๐ฦฎฟก รคณฮน๘ศฃธฆ ผผฦรวัดู.
			m_pClientManager->SetChannel( dwClient, nChannel );
		} // if (m_pClientManager->GetChannel(dwClient) == -1) // ฝลฑิมขผำภฺ
		else // ฑโมธมขผำภฺ
		{
		}
	}	

	// UUID Check
	// UUID copy	
	TCHAR szUUID[UUID_STR_LENGTH] = {0};
	StringCchCopy( szUUID, UUID_STR_LENGTH, pLogin->szUUID);

	// ทฮฑืภฮ ฐ๚มคภฬ ณกณชฐํ ฐ่มคภป รผลฉวฯฑโ ภงวุผญ UUID ธฆ ผผฦรวัดู.
	// วุลทภป ล๋วุผญ ดูธฅ UUID ภฮฐอรณทณ ผำภฯ ฐกดษผบภฬ ภึดู.
	m_pClientManager->GspSetUUID( dwClient, szUUID );

	// UUIDธฆ ภฬฟ๋วุผญ ป็ฟ๋ภฺ มคบธธฆ รผลฉวัดู.
	CAgentGspUserCheck* pAction = new CAgentGspUserCheck(
		szUUID,
		m_pClientManager->GetClientIP(dwClient),
		m_nServerGroup,
		m_nServerNum,
		0,
		dwClient );
	COdbcManager::GetInstance()->AddUserJob((CDbAction*) pAction);
}

void CAgentServer::GspMsgLoginBack( GSP_NET_LOGIN_FEEDBACK_DATA2* nlfd2 )
{
	if (nlfd2 == NULL) return;

	NET_LOGIN_FEEDBACK_DATA	nlfd;
	
	nlfd.nmg.nType = NET_MSG_LOGIN_FB;	

	DWORD	dwClient   = static_cast<DWORD> (nlfd2->nClient);
	DWORD	dwSndBytes = 0;
	int		nUserNum   = 0;	

	// ทฮฑืภฮ ฟไรปวั ลฌถ๓ภฬพ๐ฦฎฟอ ตฟภฯวัม๖ ฐหป็วัดู.
	nlfd.nmg.nType       = NET_MSG_LOGIN_FB;
	nlfd.nGameProgramVer = m_nVersion;
	nlfd.nPatchProgramVer= m_nPatchVersion;

	// GspUserID
	m_pClientManager->GspSetUserID( dwClient, nlfd2->szGspUserID );

	if (nlfd2->nResult == EM_LOGIN_FB_SUB_OK) // ทฮฑืภฮ ผบฐ๘ภฯถง
	{
		// ฟยถ๓ภฮภฬฐํ IP, Decoded TID ฐก ตฟภฯวาถง...
		if ( (m_pClientManager->IsOnline(dwClient) == true) &&
			 (strcmp( m_pClientManager->GetClientIP( dwClient ), nlfd2->szIp ) == 0) &&
			 (strcmp( m_pClientManager->GspGetUUID( dwClient ), nlfd2->szUUID) == 0) )
		{
			m_pClientManager->SetAccountPass(dwClient, true); // ภฮม๕ล๋ฐ๚ ผบฐ๘

			nlfd.nResult    = nlfd2->nResult;
            
			if (nlfd2->uChaRemain     > MAX_CHAR_LENGTH)
			{
				CConsoleMessage::GetInstance()->Write(_T("uChaRemain Error : %hu"),nlfd2->uChaRemain);	
				nlfd2->uChaRemain     = 0;
			}
			if (nlfd2->uChaTestRemain > MAX_CHAR_LENGTH)
			{
				CConsoleMessage::GetInstance()->Write(_T("uChaTestRemain Error : %hu"),nlfd2->uChaTestRemain);	
				nlfd2->uChaTestRemain = 0;
			}

            if (CCfg::GetInstance()->IsTestServer()) 
            {
                nlfd.uChaRemain = nlfd2->uChaTestRemain;
            }
            else 
            {
                nlfd.uChaRemain = nlfd2->uChaRemain;
            }

			m_pClientManager->SetAccountPass  (dwClient, true);
            m_pClientManager->SetUserNum      (dwClient, nlfd2->nUserNum);
			m_pClientManager->SetLoginTime    (dwClient);
			m_pClientManager->SetUserType     (dwClient, nlfd2->nUserType);      // ภฏภ๚ลธภิผผฦร
			m_pClientManager->SetChaRemain	  (dwClient, nlfd2->uChaRemain);     // ธธต้ผ๖ ภึดย ฤณธฏลอ ฐนผ๖
			m_pClientManager->SetChaTestRemain(dwClient, nlfd2->uChaTestRemain); // ลืฝบฦฎ ผญน๖ฟกผญ ธธต้ ผ๖ ภึดย ฤณธฏลอ ฐนผ๖
            m_pClientManager->SetPremiumDate  (dwClient, nlfd2->tPremiumTime);   // Premium ฑโฐฃ
			m_pClientManager->SetChatBlockDate(dwClient, nlfd2->tChatBlockTime); // รคฦร บํทฯ ฑโฐฃ

			SendClient(dwClient, &nlfd);
		}
		// ภฬนฬ ฟภวมถ๓ภฮ
		else if (m_pClientManager->IsOnline(dwClient) == false)
		{
			m_pClientManager->SetAccountPass( dwClient, false ); // ภฮม๕ล๋ฐ๚ ฝวฦะ

			COdbcManager::GetInstance()->UserLogoutSimple( nlfd2->szGspUserID );
			CConsoleMessage::GetInstance()->Write(
				
		        _T("GspMsgLoginBack User Already Offline(%s)"),
				nlfd2->szGspUserID );
			return;
		}
		// ทฮฑืภฮผบฐ๘, ฟยถ๓ภฮภฬม๖ธธ ip, DecodedTID ฦฒธฑถง...
		else 
		{
			m_pClientManager->SetAccountPass( dwClient, false ); // ภฮม๕ล๋ฐ๚ ฝวฦะ

			// ฑโมธป็ฟ๋ภฺดย ทฮฑืพฦฟ๔ ฝรลฐฐํ
			COdbcManager::GetInstance()->UserLogoutSimple( nlfd2->szGspUserID );
			CConsoleMessage::GetInstance()->Write(
				
				_T("GspMsgLoginBack User IP/UUID Wrong(%s:%s)"),
				nlfd2->szGspUserID,
				nlfd2->szUUID );

			// ว๖ภ็ป็ฟ๋ภฺดย ด๋ฑโฝรลฒดู. 
			// ว๖ภ็ ป็ฟ๋ภฺฐก ทฮฑืภฮ ฟไรปม฿ภฯ ฐกดษผบภฬ ภึดู.
			return;
		}
	}
	else // ทฮฑืภฮ ฝวฦะภฯถง
	{
		m_pClientManager->SetAccountPass( dwClient, false ); // ภฮม๕ล๋ฐ๚ ฝวฦะ
		m_pClientManager->SetAccountPassing( dwClient, false );

		// ทฮฑืภฮ ฝวฦะภฬฐํ ฟยถ๓ภฮภฬฐํ IP, ID ภฯฤก
		if ( (m_pClientManager->IsOnline(dwClient) == true) &&
			 (strcmp( m_pClientManager->GetClientIP( dwClient ), nlfd2->szIp ) == 0) &&
			 (strcmp( m_pClientManager->GspGetUUID( dwClient ), nlfd2->szUUID ) == 0) )
		{
			nlfd.nResult = nlfd2->nResult;
			SendClient( dwClient, &nlfd );
		}
		// ทฮฑืภฮ ฝวฦะภฬฐํ ภฬนฬ ฟภวมถ๓ภฮภฯถง...
		else if (m_pClientManager->IsOnline(dwClient) == false)
		{
			CConsoleMessage::GetInstance()->Write(
				
		        _T("GspMsgLoginBack User Offline AND Login Fail(%s)"),
				nlfd2->szGspUserID );
			return;
		}
		else // ทฮฑืภฮ ฝวฦะภฬฐํ ฟยถ๓ภฮภฬม๖ธธ IP, ID ฐก ภฯฤกวฯม๖ พสภปถง
		{
			CConsoleMessage::GetInstance()->Write(
				
		        _T("GspMsgLoginBack User Online Wrong(%s)"),
				nlfd2->szGspUserID );
			// ว๖ภ็ป็ฟ๋ภฺดย ด๋ฑโ
			return;
		}
	}
}

/**
 * Terra Login message
 * \param pMsg Login message
 */
void CAgentServer::TerraMsgLogin(MSG_LIST* pMsg)
{
	if (m_nServiceProvider != SP_TERRA && m_nServiceProvider != SP_MALAYSIA ) return;

	if (pMsg == NULL) return;

	m_pClientManager->IncLoginAttempt(pMsg->dwClient);

	// ทฮฑืภฮ ฝรตตศฝผ๖ฐก 5ศธ ภฬป๓ภฬธ้ มขผำภป มพทแวัดู.
	if (m_pClientManager->GetLoginAttempt(pMsg->dwClient) > 5)
	{
		CConsoleMessage::GetInstance()->Write(
			                                  _T("WARNING:User Login Attempt is over 5 times %s"),
											  m_pClientManager->GetClientIP(pMsg->dwClient));
		CloseClient(pMsg->dwClient); // มขผำมพทแ		
		return;
	}

	// ภฬนฬ ภฮม๕ม฿ภำ...
	if (m_pClientManager->IsAccountPassing(pMsg->dwClient) == true)
	{
		return;
	}
	else // ภฮม๕ม฿ภธทฮ ผผฦร
	{
		m_pClientManager->SetAccountPassing(pMsg->dwClient, true);
	}

	CString strTID;
	
	DWORD dwClient=0;

	TERRA_NET_LOGIN_DATA* pLogin = NULL;
    pLogin = reinterpret_cast<TERRA_NET_LOGIN_DATA*> (pMsg->Buffer);	

	if (pLogin == NULL) return;

	dwClient = pMsg->dwClient;

	NET_LOGIN_FEEDBACK_DATA	nlfd;	
	nlfd.nmg.nType = NET_MSG_LOGIN_FB;

	m_pClientManager->SetAccountPass(dwClient, false); // ภฮม๕ล๋ฐ๚ ฝวฦะ

	// มขผำวฯทมดย รคณฮ ฐหป็
	int nChannel = pLogin->nChannel;

	// รคณฮ น๘ศฃฐก ฟรนูธฅม๖ ฐหป็วัดู.
	if (nChannel < 0 || nChannel >= m_nServerChannelNumber)
	{
		NET_LOGIN_FEEDBACK_DATA		nlfd;
		nlfd.nmg.nType = NET_MSG_LOGIN_FB;
		nlfd.nResult   = EM_LOGIN_FB_CH_FULL;
		SendClient(dwClient, &nlfd); // ฐแฐ๚ภผ
//		CloseClient(dwClient); // มขผำมพทแ

		CConsoleMessage::GetInstance()->Write(
			                                  _T("ERROR:TerraMsgLogin Invalid Channel Number (Channel:%d)"),
			                                  nChannel);
		return;
	}

	// วุด็ รคณฮภป มถป็วุผญ full ภฮม๖ ฐหป็วุพ฿ วัดู.
	if (IsChannelFull(nChannel) == true)
	{
		// วุด็ รคณฮภฬ full ภฬธ้ ฟฌฐแภป ฒ๗พ๎พ฿ วัดู.
		// Full ภฯ ฐๆฟ์ รณธฎวัดู.
        NET_LOGIN_FEEDBACK_DATA nlfd;
		nlfd.nmg.nType = NET_MSG_LOGIN_FB;
		nlfd.nResult   = EM_LOGIN_FB_CH_FULL;
		SendClient(dwClient, &nlfd); // ฐแฐ๚ภผ
//		CloseClient(dwClient); // มขผำมพทแ
		CConsoleMessage::GetInstance()->Write( _T("CH(%d) is FULL"), nChannel );

		/*if( m_ChannelUser[nChannel] != m_pClientManager->GetCurrentClientNumber() )
		{
			CConsoleMessage::GetInstance()->Write( _T("INFO:Different CHUserNum(%d) and ClientNum(%d)"), m_ChannelUser[nChannel],
				m_pClientManager->GetCurrentClientNumber() );
			LockOn();
			m_ChannelUser[nChannel] = m_pClientManager->GetCurrentClientNumber();
			LockOff();

		}*/

		return;
	}
	else
	{
		if (m_pClientManager->GetChannel(dwClient) == -1) // ฝลฑิมขผำภฺ
		{
			// Full ภฬ พฦดาฐๆฟ์ วุด็ รคณฮ ภฏภ๚ผ๖ธฆ 1 ม๕ฐกฝรลฒดู.
			IncreaseChannelUser(nChannel);
			// ลฌถ๓ภฬพ๐ฦฎฟก รคณฮน๘ศฃธฆ ผผฦรวัดู.
			m_pClientManager->SetChannel(dwClient,nChannel);
		} // if (m_pClientManager->GetChannel(dwClient) == -1) // ฝลฑิมขผำภฺ
		else // ฑโมธมขผำภฺ
		{
		}
	}

	char szDecodedTID[TERRA_TID_DECODE+1] = {0}; // Decoded TID

	// Encoding ตศ นฎภฺฟญภป Decoding วัดู.
	if (TerraGetDecodedTID(pLogin->szTID, szDecodedTID) == NET_ERROR) 
	{ 		
		// Decoding ฝวฦะฝร ฤฺต๙
		NET_LOGIN_FEEDBACK_DATA nlfd;
		nlfd.nmg.nType = NET_MSG_LOGIN_FB;
		nlfd.nResult   = EM_LOGIN_FB_SUB_FAIL;
		SendClient(dwClient, &nlfd); // ฐแฐ๚ภผ
		CloseClient(dwClient); // มขผำมพทแ
		CConsoleMessage::GetInstance()->Write(
                                              _T("ERROR:TerraGetDecodedTID %s"),
											  pLogin->szTID);
		return;
	}
	else
	{
		// ทฮฑืภฮ ฐ๚มคภฬ ณกณชฐํ ฐ่มคภป รผลฉวฯฑโ ภงวุผญ TID ธฆ ผผฦรวัดู.
		m_pClientManager->TerraSetDecodedTID(dwClient, szDecodedTID);

		// Decoding ตศ TID ธฆ ภฬฟ๋วุผญ ป็ฟ๋ภฺ มคบธธฆ รผลฉวัดู.
		CAgentTerraUserCheck* pAction = new CAgentTerraUserCheck(szDecodedTID,
																 m_pClientManager->GetClientIP(dwClient),
																 m_nServerGroup,
											 					 m_nServerNum,
																 0,
																 dwClient);
		COdbcManager::GetInstance()->AddUserJob((CDbAction*) pAction);
	}
}

/**
* Terra Login message back
* \param nlfd2 ทฮฑืภฮ Feedback data
*/
void CAgentServer::TerraMsgLoginBack(TERRA_NET_LOGIN_FEEDBACK_DATA2* nlfd2)
{
	if (nlfd2 == NULL) return;

	NET_LOGIN_FEEDBACK_DATA	nlfd;
	
	nlfd.nmg.nType = NET_MSG_LOGIN_FB;

	DWORD	dwClient   = static_cast<DWORD> (nlfd2->nClient);
	DWORD	dwSndBytes = 0;
	int		nUserNum   = 0;	

	// ทฮฑืภฮ ฟไรปวั ลฌถ๓ภฬพ๐ฦฎฟอ ตฟภฯวัม๖ ฐหป็วัดู.	
	nlfd.nmg.nType       = NET_MSG_LOGIN_FB;
	nlfd.nGameProgramVer = m_nVersion;
	nlfd.nPatchProgramVer= m_nPatchVersion;

	// TLoginName 
	m_pClientManager->SetUserID(dwClient, nlfd2->szTerraTLoginName);

	if (nlfd2->nResult == EM_LOGIN_FB_SUB_OK) // ทฮฑืภฮ ผบฐ๘ภฯถง
	{
		// ฟยถ๓ภฮภฬฐํ IP, Decoded TID ฐก ตฟภฯวาถง...
		if ((m_pClientManager->IsOnline(dwClient) == true) &&
			(strcmp(m_pClientManager->GetClientIP(dwClient), nlfd2->szIp) == 0) &&
			(strcmp(m_pClientManager->TerraGetDecodedTID(dwClient), nlfd2->szTerraDecodedTID) == 0))
		{
			m_pClientManager->SetAccountPass(dwClient, true); // ภฮม๕ล๋ฐ๚ ผบฐ๘

			StringCchCopy( nlfd.szDaumGID, DAUM_MAX_GID_LENGTH+1, nlfd2->szTerraTLoginName );

			nlfd.nResult    = nlfd2->nResult;
            
			if (nlfd2->uChaRemain     > MAX_CHAR_LENGTH)
			{
				CConsoleMessage::GetInstance()->Write(_T("uChaRemain Error : %hu"),nlfd2->uChaRemain);	
				nlfd2->uChaRemain     = 0;
			}
			if (nlfd2->uChaTestRemain > MAX_CHAR_LENGTH)
			{
				CConsoleMessage::GetInstance()->Write(_T("uChaTestRemain Error : %hu"),nlfd2->uChaTestRemain);	
				nlfd2->uChaTestRemain = 0;
			}

            if (CCfg::GetInstance()->IsTestServer()) 
            {
                nlfd.uChaRemain = nlfd2->uChaTestRemain;
            }
            else 
            {
                nlfd.uChaRemain = nlfd2->uChaRemain;
            }

			// ธปทนภฬม๖พฦ ฦะฝบฟ๖ตๅธฆ นฑโภงวั Check Flag ฐช
			nlfd.nCheckFlag = nlfd2->nCheckFlag;

			m_pClientManager->SetAccountPass  (dwClient, true);
            m_pClientManager->SetUserNum      (dwClient, nlfd2->nUserNum);
			m_pClientManager->SetLoginTime    (dwClient);
			m_pClientManager->SetUserType     (dwClient, nlfd2->nUserType);      // ภฏภ๚ลธภิผผฦร
			m_pClientManager->SetChaRemain	  (dwClient, nlfd2->uChaRemain);     // ธธต้ผ๖ ภึดย ฤณธฏลอ ฐนผ๖
			m_pClientManager->SetChaTestRemain(dwClient, nlfd2->uChaTestRemain); // ลืฝบฦฎ ผญน๖ฟกผญ ธธต้ ผ๖ ภึดย ฤณธฏลอ ฐนผ๖
            m_pClientManager->SetPremiumDate  (dwClient, nlfd2->tPremiumTime);   // Premium ฑโฐฃ
			m_pClientManager->SetChatBlockDate(dwClient, nlfd2->tChatBlockTime); // รคฦร บํทฯ ฑโฐฃ
#if	defined( MYE_PARAM ) || defined( MY_PARAM ) 
			m_pClientManager->SetMyClass	  ( dwClient, nlfd2->nMyCC_Class );  // ธปทนภฬฝรพฦ ป็ฟ๋ภฺ Class Type
#endif
			// DBฟกผญ ฟฌป๊ตศ ฑุฐญบฮ ณฒ/ฟฉ ปผบ ฐกดษ ผภฺธฆ ผญน๖ฐก ฐกม๖ฐํ ภึดยดู. (ณฒฟฉ ผบบฐ บฏฐๆฤซตๅฟก ต๛ธฅ ร฿ฐก)
			m_pClientManager->SetExtremeCreateDBM( dwClient, nlfd2->nExtremeM );
			m_pClientManager->SetExtremeCreateDBW( dwClient, nlfd2->nExtremeW );

			// ผบบฐ บฏฐๆ ฤซตๅ ร฿ฐกฟก ต๛ธฅ ฑุฐญบฮ ปผบ มถฐว ร฿ฐก รผลฉ ภพ๗
			
			// ฑุฐญบฮ ณฒภฺ ปผบมถฐวภฬ 0ภฬวฯภฯ ฐๆฟ์..
			if( nlfd2->nExtremeM < 0 )
			{
				nlfd2->nExtremeW += nlfd2->nExtremeM;
				nlfd2->nExtremeM = 0;
			}

			// ฑุฐญบฮ ฟฉภฺ ปผบมถฐวภฬ 0ภฬวฯภฯ ฐๆฟ์..
			if( nlfd2->nExtremeW < 0 )
			{
				nlfd2->nExtremeM += nlfd2->nExtremeW;
				nlfd2->nExtremeW = 0;
			}

			// ฑุฐญบฮ ร฿ฐก
#if	defined( MYE_PARAM ) || defined ( MY_PARAM ) || defined ( PH_PARAM )
			nlfd.nExtremeM = nlfd2->nExtremeM;
			nlfd.nExtremeW = nlfd2->nExtremeW;
#else
			nlfd.nExtremeM = nlfd2->nExtremeM = 0;
			nlfd.nExtremeW = nlfd2->nExtremeW = 0;
#endif

			// ฑุฐญบฮ ณฒ/ฟฉ ปผบ ฐกดษ ผภฺธฆ ผญน๖ฐก ฐกม๖ฐํ ภึดยดู. (วุลทนๆม๖)
			m_pClientManager->SetExtremeCreateM( dwClient, nlfd2->nExtremeM );
			m_pClientManager->SetExtremeCreateW( dwClient, nlfd2->nExtremeW );

#if defined( VN_PARAM ) //vietnamTEst%%%
			m_pClientManager->SetVTGameTime( dwClient, nlfd2->nVTGameTime ); // บฃฦฎณฒ ฐิภำฝรฐฃ ผผฦร
			m_pClientManager->SetLastLoginDate( dwClient, nlfd2->tLastLoginTime ); // บฃฦฎณฒ LastLoginDate ผผฦร
#endif			
			SendClient(dwClient, &nlfd);
		}
		// ภฬนฬ ฟภวมถ๓ภฮ
		else if ( m_pClientManager->IsOnline(dwClient) == false )
		{
			m_pClientManager->SetAccountPass(dwClient, false); // ภฮม๕ล๋ฐ๚ ฝวฦะ

			COdbcManager::GetInstance()->UserLogoutSimple(nlfd2->szTerraTLoginName);
			CConsoleMessage::GetInstance()->Write(
		                                          _T("TerraMsgLoginBack User Already Offline(%s)"),
												  nlfd2->szTerraTLoginName);

			// ภฮม๕ล๋ฐ๚ ฝวฦะฝร บฮฟฉนภบ IDฐชฟก ด๋วั CloseClientภว ศฃรโฟฉบฮฐก พึธลวฯดู.
			nlfd.nmg.nType = NET_MSG_LOGIN_FB;
			nlfd.nResult   = EM_LOGIN_FB_SUB_ALREADYOFFLINE;
			SendClient(dwClient, &nlfd); // ทฮฑืภฮ ฝวฦะ ภผ
	
			return;
		}
		// ทฮฑืภฮผบฐ๘, ฟยถ๓ภฮภฬม๖ธธ ip, DecodedTID ฦฒธฑถง...
		else 
		{
			m_pClientManager->SetAccountPass(dwClient, false); // ภฮม๕ล๋ฐ๚ ฝวฦะ

			// ฑโมธป็ฟ๋ภฺดย ทฮฑืพฦฟ๔ ฝรลฐฐํ
			COdbcManager::GetInstance()->UserLogoutSimple(nlfd2->szTerraTLoginName);
			CConsoleMessage::GetInstance()->Write(
		                                          _T("TerraMsgLoginBack User IP/DecodedTID Wrong(%s)"),
												  nlfd2->szTerraTLoginName);

			// ภฮม๕ล๋ฐ๚ ฝวฦะฝร บฮฟฉนภบ IDฐชฟก ด๋วั CloseClientภว ศฃรโฟฉบฮฐก พึธลวฯดู.
			CloseClient( dwClient );

			// ว๖ภ็ป็ฟ๋ภฺดย ด๋ฑโฝรลฒดู. 
			// ว๖ภ็ ป็ฟ๋ภฺฐก ทฮฑืภฮ ฟไรปม฿ภฯ ฐกดษผบภฬ ภึดู.
			return;
		}
	}
	else // ทฮฑืภฮ ฝวฦะภฯถง
	{
		m_pClientManager->SetAccountPass(dwClient, false); // ภฮม๕ล๋ฐ๚ ฝวฦะ
		m_pClientManager->SetAccountPassing(dwClient, false);

		// ทฮฑืภฮ ฝวฦะภฬฐํ ฟยถ๓ภฮภฬฐํ IP, ID ภฯฤก
		if ((m_pClientManager->IsOnline(dwClient) == true) &&
			(strcmp(m_pClientManager->GetClientIP(dwClient), nlfd2->szIp) == 0) &&
			(strcmp(m_pClientManager->TerraGetDecodedTID(dwClient), nlfd2->szTerraDecodedTID) == 0))
		{
			if( nlfd2->nResult == EM_LOGIN_FB_SUB_DUP )
			{

				bool bFind = FALSE;
				int i;
				for ( i = NET_RESERVED_SLOT; i < m_nMaxClient; ++i )
				{
					// ฟยถ๓ภฮ ป๓ลยภฮฐๆฟ์
					if (m_pClientManager->GetUserNum(i) == nlfd2->nUserNum )
					{
						if( i != dwClient )
						{
							CloseClient(i);
							bFind = TRUE;
							CConsoleMessage::GetInstance()->Write(_T("TerraMsgLoginBack Duplication Login CloseClient(ID: %s UserNum: %d ClientID: %d )"),
								nlfd2->szTerraTLoginName, nlfd2->nUserNum, dwClient );
							break;
						}
					}
				}

				if( bFind == FALSE )
				{
					COdbcManager::GetInstance()->UserLogoutSimple (nlfd2->szTerraTLoginName);

					CConsoleMessage::GetInstance()->Write(_T("TerraMsgLoginBack Duplication Login UserLogoutSimple(ID: %s UserNum: %d ClientID: %d )"),
						nlfd2->szTerraTLoginName, nlfd2->nUserNum, dwClient );
				}
			}

			nlfd.nResult = nlfd2->nResult;
			SendClient(dwClient, &nlfd);
		}
		// ทฮฑืภฮ ฝวฦะภฬฐํ ภฬนฬ ฟภวมถ๓ภฮภฯถง...
		else if (m_pClientManager->IsOnline(dwClient) == false)
		{
			CConsoleMessage::GetInstance()->Write(
		                                          _T("TerraMsgLoginBack User Offline AND Login Fail(%s)"),
												  nlfd2->szTerraTLoginName);

			// ภฮม๕ล๋ฐ๚ ฝวฦะฝร บฮฟฉนภบ IDฐชฟก ด๋วั CloseClientภว ศฃรโฟฉบฮฐก พึธลวฯดู.
			nlfd.nmg.nType = NET_MSG_LOGIN_FB;
			nlfd.nResult   = EM_LOGIN_FB_SUB_ALREADYOFFLINE;
			SendClient(dwClient, &nlfd); // ทฮฑืภฮ ฝวฦะ ภผ

		
			return;
		}
		else // ทฮฑืภฮ ฝวฦะภฬฐํ ฟยถ๓ภฮภฬม๖ธธ IP, ID ฐก ภฯฤกวฯม๖ พสภปถง
		{
			CConsoleMessage::GetInstance()->Write(
		                                          _T("TerraMsgLoginBack User Online Wrong(%s)"),
												  nlfd2->szTerraTLoginName);
			// ว๖ภ็ป็ฟ๋ภฺดย ด๋ฑโ
			return;
		}
	}
}

/**
* Encoding ตศ TID ฟกผญ Decoding ตศ TID ธฆ พ๒ดยดู.
* \param szEncodedTID Encoding ตศ TID
* \param szDecodedTID Decoding ตศ TID
* \return
*/
int CAgentServer::TerraGetDecodedTID(char* szEncodedTID, char* szDecodedTID)
{
	if (szEncodedTID == NULL || szDecodedTID == NULL || m_pMyRossoEncrypto == NULL)
	{
		CConsoleMessage::GetInstance()->Write(
			                                  _T("ERROR:szEncodedTID == NULL || szDecodedTID == NULL || m_pMyRossoEncrypto == NULL"));
		return NET_ERROR;
	} // if (szEncodedTID == NULL || szDecodedTID == NULL || m_pMyRossoEncrypto == NULL)

	_bstr_t bstrEncodedTID = szEncodedTID;
	_bstr_t bstrRestore;
	_bstr_t bstrDest;
	HRESULT hResult;

	hResult = m_pMyRossoEncrypto->Decode(bstrEncodedTID, bstrDest.GetAddress());

	if (FAILED(hResult))
	{
		CConsoleMessage::GetInstance()->Write(
			                                  _T("ERROR:m_pMyRossoEncrypto->Decode()"));
		return NET_ERROR;
	}
	else
	{
		StringCchCopy ( szDecodedTID, TERRA_TID_DECODE+1, (char*) bstrDest );
		// Test Code Start
		/*
		FILE* fFile = fopen("TerraTid.txt", "a+");
		fprintf(fFile, "Encoded TID:%s \n", szEncodedTID);
		fprintf(fFile, "Decoded TID:%s \n", szDecodedTID);	
		fclose(fFile);
		*/
		// Test Code End
		return NET_OK;
	}
}

void CAgentServer::ExciteMsgLogin(MSG_LIST* pMsg)
{
	if (m_nServiceProvider != SP_JAPAN) return;

	if (pMsg == NULL) return;

	// ภฬนฬ ภฮม๕ม฿ภำ...
	if (m_pClientManager->IsAccountPassing(pMsg->dwClient) == true)
	{
		return;
	}
	else // ภฮม๕ม฿ภธทฮ ผผฦร
	{
		m_pClientManager->SetAccountPassing(pMsg->dwClient, true);
	}

	DWORD dwClient=0;

	EXCITE_NET_LOGIN_DATA* pLogin = NULL;
    pLogin = reinterpret_cast<EXCITE_NET_LOGIN_DATA*> (pMsg->Buffer);	

	if (pLogin == NULL) return;

	dwClient = pMsg->dwClient;

	NET_LOGIN_FEEDBACK_DATA	nlfd;
	nlfd.nmg.nType = NET_MSG_LOGIN_FB;

	m_pClientManager->SetAccountPass(dwClient, false); // ภฮม๕ล๋ฐ๚ ฝวฦะ

	// มขผำวฯทมดย รคณฮ ฐหป็
	int nChannel = pLogin->nChannel;

	// รคณฮ น๘ศฃฐก ฟรนูธฅม๖ ฐหป็วัดู.
	if (nChannel < 0 || nChannel >= m_nServerChannelNumber)
	{
		NET_LOGIN_FEEDBACK_DATA		nlfd;
		nlfd.nmg.nType = NET_MSG_LOGIN_FB;
		nlfd.nResult   = EM_LOGIN_FB_CH_FULL;
		SendClient(dwClient, &nlfd); // ฐแฐ๚ภผ
//		CloseClient(dwClient); // มขผำมพทแ

		CConsoleMessage::GetInstance()->Write(
			                                  _T("ERROR:ExciteMsgLogin Invalid Channel Number (Channel:%d)"),
			                                  nChannel);
		return;
	}

	// วุด็ รคณฮภป มถป็วุผญ full ภฮม๖ ฐหป็วุพ฿ วัดู.
	if (IsChannelFull(nChannel) == true)
	{
		// วุด็ รคณฮภฬ full ภฬธ้ ฟฌฐแภป ฒ๗พ๎พ฿ วัดู.
		// Full ภฯ ฐๆฟ์ รณธฎวัดู.
        NET_LOGIN_FEEDBACK_DATA		nlfd;
		nlfd.nmg.nType = NET_MSG_LOGIN_FB;
		nlfd.nResult   = EM_LOGIN_FB_CH_FULL;
		SendClient(dwClient, &nlfd); // ฐแฐ๚ภผ
//		CloseClient(dwClient); // มขผำมพทแ
		CConsoleMessage::GetInstance()->Write(
											  _T("CH(%d) is FULL"),
			                                  nChannel);
		return;
	}
	else
	{
		if (m_pClientManager->GetChannel(dwClient) == -1) // ฝลฑิมขผำภฺ
		{
			// Full ภฬ พฦดาฐๆฟ์ วุด็ รคณฮ ภฏภ๚ผ๖ธฆ 1 ม๕ฐกฝรลฒดู.
			IncreaseChannelUser(nChannel);
			// ลฌถ๓ภฬพ๐ฦฎฟก รคณฮน๘ศฃธฆ ผผฦรวัดู.
			m_pClientManager->SetChannel(dwClient,nChannel);
		} // if (m_pClientManager->GetChannel(dwClient) == -1) // ฝลฑิมขผำภฺ
		else // ฑโมธมขผำภฺ
		{
		}
	}

	CString strUserID = pLogin->szUID;	
	CString strTDate = pLogin->szTDATE;	

	bool bMd5Result = false;
	bMd5Result = m_MinMd5.ExciteGetMd5(pLogin->szUID,
		                               pLogin->szTDATE,
						               pLogin->szMD5);
	if (bMd5Result == false)
	{
		// มคป๓ภ๛ภฬม๖ พสภบ ตฅภฬลอภฬฑโ ถงนฎฟก ภ฿ธ๘ตศ ป็ฟ๋ภฺภำ.
		nlfd.nResult = EM_LOGIN_FB_SUB_UNCON;
		SendClient(dwClient, &nlfd);
		CConsoleMessage::GetInstance()->Write(
			                                  _T("ExciteMsgLogin ExciteGetMd5 false (%s)"),
											  pLogin->szUID);
		return;
	} // if (bMd5Result == FALSE)

	bool bDateCheck = false;
	bDateCheck = m_MinMd5.ExciteCheckDate(strTDate);
	if (bDateCheck == false)
	{
		// ภฮม๕ฝรฐฃภฬ รสฐ๚ตศ ป็ฟ๋ภฺภฬฑโ ถงนฎฟก, ภฅฟก ภ็มขผำภป วฯถ๓ดย ธฝรม๖ธฆ บธณฝดู.			
		nlfd.nResult = EM_LOGIN_FB_SUB_EXPIRED;
		SendClient(dwClient, &nlfd);
		CConsoleMessage::GetInstance()->Write(
			                                  _T("ExciteMsgLogin time expired (%s)"),
											  pLogin->szTDATE);
		return;
	} // if (bDateCheck == FALSE)	

	// ป็ฟ๋ภฺ ID ผผฦร
	m_pClientManager->SetUserID(dwClient, strUserID.GetString());

	// ป็ฟ๋ภฺ UID ธฆ บ๑ฑณ, ฑืฟก ธยดย ทฮฑืภฮ ววตๅน้ ตฅภฬลธธฆ ภผวัดู.
	CAgentExciteUserCheck* pAction = new CAgentExciteUserCheck(strUserID.GetString(),
														    m_pClientManager->GetClientIP(dwClient),
														    m_nServerGroup,
											 			    m_nServerNum,
														    0,
														    dwClient);
	COdbcManager::GetInstance()->AddUserJob((CDbAction*) pAction);
}

void CAgentServer::ExciteMsgLoginBack(EXCITE_NET_LOGIN_FEEDBACK_DATA2* nlfd2)
{
	if (nlfd2 == NULL) return;

	NET_LOGIN_FEEDBACK_DATA	nlfd;
	
	nlfd.nmg.nType = NET_MSG_LOGIN_FB;

	DWORD	dwClient   = static_cast<DWORD> (nlfd2->nClient);
	DWORD	dwSndBytes = 0;
	int		nUserNum   = 0;	

	// ทฮฑืภฮ ฟไรปวั ลฌถ๓ภฬพ๐ฦฎฟอ ตฟภฯวัม๖ ฐหป็วัดู.	
	nlfd.nmg.nType       = NET_MSG_LOGIN_FB;
	nlfd.nGameProgramVer = m_nVersion;
	nlfd.nPatchProgramVer= m_nPatchVersion;

	if (nlfd2->nResult == EM_LOGIN_FB_SUB_OK) // ทฮฑืภฮ ผบฐ๘ภฯถง
	{
		// ฟยถ๓ภฮภฬฐํ IP, ID ฐก ตฟภฯวาถง...
		if ((m_pClientManager->IsOnline(dwClient) == true) &&
			(strcmp(m_pClientManager->GetClientIP(dwClient), nlfd2->szIp) == 0) &&
			(strcmp(m_pClientManager->GetUserID(dwClient), nlfd2->szExciteUserID) == 0))
		{
			m_pClientManager->SetAccountPass(dwClient, true); // ภฮม๕ล๋ฐ๚ ผบฐ๘

			nlfd.nResult    = nlfd2->nResult;
            
			if (nlfd2->uChaRemain     > MAX_CHAR_LENGTH)
			{
				CConsoleMessage::GetInstance()->Write(_T("uChaRemain Error : %hu"),nlfd2->uChaRemain);	
				nlfd2->uChaRemain     = 0;
			}
			if (nlfd2->uChaTestRemain > MAX_CHAR_LENGTH)
			{
				CConsoleMessage::GetInstance()->Write(_T("uChaTestRemain Error : %hu"),nlfd2->uChaTestRemain);	
				nlfd2->uChaTestRemain = 0;
			}

            if (CCfg::GetInstance()->IsTestServer()) 
            {
                nlfd.uChaRemain = nlfd2->uChaTestRemain;
            }
            else 
            {
                nlfd.uChaRemain = nlfd2->uChaRemain;
            }

			nlfd.nCheckFlag = nlfd2->nCheckFlag;

			m_pClientManager->SetAccountPass  (dwClient, true);
            m_pClientManager->SetUserNum      (dwClient, nlfd2->nUserNum);
			m_pClientManager->SetLoginTime    (dwClient);
			m_pClientManager->SetUserType     (dwClient, nlfd2->nUserType);      // ภฏภ๚ลธภิผผฦร
			m_pClientManager->SetChaRemain	  (dwClient, nlfd2->uChaRemain);     // ธธต้ผ๖ ภึดย ฤณธฏลอ ฐนผ๖
			m_pClientManager->SetChaTestRemain(dwClient, nlfd2->uChaTestRemain); // ลืฝบฦฎ ผญน๖ฟกผญ ธธต้ ผ๖ ภึดย ฤณธฏลอ ฐนผ๖
            m_pClientManager->SetPremiumDate  (dwClient, nlfd2->tPremiumTime);   // Premium ฑโฐฃ
			m_pClientManager->SetChatBlockDate(dwClient, nlfd2->tChatBlockTime); // รคฦร บํทฯ ฑโฐฃ

			SendClient(dwClient, &nlfd);
		}
		// ภฬนฬ ฟภวมถ๓ภฮ
		else if (m_pClientManager->IsOnline(dwClient) == false)
		{
			m_pClientManager->SetAccountPass(dwClient, false); // ภฮม๕ล๋ฐ๚ ฝวฦะ

			COdbcManager::GetInstance()->UserLogoutSimple(nlfd2->szExciteUserID);
			CConsoleMessage::GetInstance()->Write(
		                                          _T("ExciteMsgLoginBack User Already Offline(%s)"),
												  nlfd2->szExciteUserID);
			return;
		}
		// ทฮฑืภฮผบฐ๘, ฟยถ๓ภฮภฬม๖ธธ ip, id ฐก ฦฒธฑถง...
		else
		{
			m_pClientManager->SetAccountPass(dwClient, false); // ภฮม๕ล๋ฐ๚ ฝวฦะ

			// ฑโมธป็ฟ๋ภฺดย ทฮฑืพฦฟ๔ ฝรลฐฐํ
			COdbcManager::GetInstance()->UserLogoutSimple(nlfd2->szExciteUserID);
			CConsoleMessage::GetInstance()->Write(
		                                          _T("ExciteMsgLoginBack User IP/ID Wrong(%s)"),
												  nlfd2->szExciteUserID);
			// ว๖ภ็ป็ฟ๋ภฺดย ด๋ฑโฝรลฒดู. 
			// ว๖ภ็ ป็ฟ๋ภฺฐก ทฮฑืภฮ ฟไรปม฿ภฯ ฐกดษผบภฬ ภึดู.
			return;
		}
	}
	else // ทฮฑืภฮ ฝวฦะภฯถง
	{
		m_pClientManager->SetAccountPass(dwClient, false); // ภฮม๕ล๋ฐ๚ ฝวฦะ
		m_pClientManager->SetAccountPassing(dwClient, false); // ภฮม๕ม฿ false

		// ทฮฑืภฮ ฝวฦะภฬฐํ ฟยถ๓ภฮภฬฐํ IP, ID ภฯฤกวฯฐลณช ม฿บนตศ ทฮฑืภฮภฯ ฐๆฟ์
		if ((m_pClientManager->IsOnline(dwClient) == true) &&
			(strcmp(m_pClientManager->GetClientIP(dwClient), nlfd2->szIp) == 0) &&
			(strcmp(m_pClientManager->GetUserID(dwClient),   nlfd2->szExciteUserID) == 0))
		{

			if( nlfd2->nResult == EM_LOGIN_FB_SUB_DUP )
			{

				bool bFind = FALSE;
				int i;
				for ( i = NET_RESERVED_SLOT; i < m_nMaxClient; ++i )
				{
					// ฟยถ๓ภฮ ป๓ลยภฮฐๆฟ์
					if (m_pClientManager->GetUserNum(i) == nlfd2->nUserNum )
					{
						if( i != dwClient )
						{
							CloseClient(i);
							bFind = TRUE;
							CConsoleMessage::GetInstance()->Write(_T("ExciteMsgLoginBack Duplication Login CloseClient(ID: %s UserNum: %d ClientID: %d )"),
								nlfd2->szExciteUserID, nlfd2->nUserNum, dwClient );
							break;
						}
					}
				}

				if( bFind == FALSE )
				{
					COdbcManager::GetInstance()->UserLogoutSimple (nlfd2->szExciteUserID);

					CConsoleMessage::GetInstance()->Write(_T("ExciteMsgLoginBack Duplication Login UserLogoutSimple(ID: %s UserNum: %d ClientID: %d )"),
						nlfd2->szExciteUserID, nlfd2->nUserNum, dwClient );
				}
			}


			nlfd.nResult = nlfd2->nResult;
			SendClient(dwClient, &nlfd);
			return;
		}
		// ทฮฑืภฮ ฝวฦะภฬฐํ ภฬนฬ ฟภวมถ๓ภฮภฯถง...
		else if (m_pClientManager->IsOnline(dwClient) == false)
		{
			CConsoleMessage::GetInstance()->Write(
		                                          _T("ExciteMsgLoginBack User Offline AND ID/PWD Wrong(%s)"),
												  nlfd2->szExciteUserID);
			return;
		}
		else // ทฮฑืภฮ ฝวฦะภฬฐํ ฟยถ๓ภฮภฬม๖ธธ IP, ID ฐก ภฯฤกวฯม๖ พสภปถง
		{
			CConsoleMessage::GetInstance()->Write(
		                                          _T("ExciteMsgLoginBack User Online ID/PWD Wrong(%s)"),
												  nlfd2->szExciteUserID);
			// ว๖ภ็ป็ฟ๋ภฺดย ด๋ฑโ
			return;
		}
	}
}


/**
* ภฯบปGonzo ทฮฑืภฮ : id / pwd ภิทยฝร
*/
void CAgentServer::JapanMsgLogin(MSG_LIST* pMsg)
{
	if (m_nServiceProvider != SP_JAPAN) return;

	if (pMsg == NULL)
		return;

	// ภฬนฬ ภฮม๕ม฿ภำ...
	if (m_pClientManager->IsAccountPassing(pMsg->dwClient) == true)
	{
		return;
	}
	else // ภฮม๕ม฿ภธทฮ ผผฦร
	{
		m_pClientManager->SetAccountPassing(pMsg->dwClient, true);
	}

	JAPAN_NET_LOGIN_DATA* pNml = NULL;
	DWORD dwFlags    = 0;
	DWORD dwSndBytes = 0;
	DWORD dwClient   = 0;

	dwClient = pMsg->dwClient;

	pNml = reinterpret_cast<JAPAN_NET_LOGIN_DATA *> (pMsg->Buffer);

	if (sizeof(JAPAN_NET_LOGIN_DATA) != pNml->nmg.dwSize)
	{
		CConsoleMessage::GetInstance()->Write(
			_T("ERROR:JAPAN_NET_LOGIN_DATA Wrong Message Size"));
		return;
	}

	// Tea พหฐํธฎม๒ภธทฮ พฯศฃศญตศ ฦะลถ บนศฃศญ
	m_Tea.decrypt (pNml->szUserid, JAPAN_USER_ID+1);
	m_Tea.decrypt (pNml->szPassword, JAPAN_USER_PASS+1);
	m_Tea.decrypt (pNml->szEnCrypt, ENCRYPT_KEY+1);

	TCHAR szPassword[USR_PASS_LENGTH+1] = {0};
	TCHAR szUserid[USR_ID_LENGTH+1] = {0};
	TCHAR szEncrypt[ENCRYPT_KEY+1] = {0};

	StringCchCopy (szUserid, JAPAN_USER_ID+1, pNml->szUserid);
	StringCchCopy (szPassword, JAPAN_USER_PASS+1, pNml->szPassword);
	StringCchCopy (szEncrypt, ENCRYPT_KEY+1, pNml->szEnCrypt);

	if ( _tcscmp( szEncrypt, m_szEncrypt ) )
	{

		NET_LOGIN_FEEDBACK_DATA		nlfd;
		nlfd.nmg.nType = NET_MSG_LOGIN_FB;
		nlfd.nResult   = EM_LOGIN_FB_SUB_FAIL;
		SendClient(dwClient, &nlfd); // ฐแฐ๚ภผ
		m_pClientManager->SetAccountPassing (dwClient, false); // ภฮม๕ล๋ฐ๚ม฿ ป๓ลย false

		CConsoleMessage::GetInstance()->Write(
			_T("ERROR:MsgLogIn Not Correct Encrypt UserID : %s"), pNml->szUserid );

		return;
	}
	
	// มขผำวฯทมดย รคณฮ ฐหป็
	int nChannel = pNml->nChannel;

	// รคณฮ น๘ศฃฐก ฟรนูธฅม๖ ฐหป็วัดู.
	if (nChannel < 0 || nChannel >= m_nServerChannelNumber)
	{
		NET_LOGIN_FEEDBACK_DATA		nlfd;
		nlfd.nmg.nType = NET_MSG_LOGIN_FB;
		nlfd.nResult   = EM_LOGIN_FB_CH_FULL;
		SendClient(dwClient, &nlfd); // ฐแฐ๚ภผ
		CloseClient(dwClient); // มขผำมพทแ

		CConsoleMessage::GetInstance()->Write(
			                                  _T("ERROR:MsgLogIn Invalid Channel Number (Channel:%d)"),
			                                  nChannel);
		return;
	}

	// วุด็ รคณฮภป มถป็วุผญ full ภฮม๖ ฐหป็วุพ฿ วัดู.
	if (IsChannelFull(nChannel) == true)
	{
		// วุด็ รคณฮภฬ full ภฬธ้ ฟฌฐแภป ฒ๗พ๎พ฿ วัดู.
		// Full ภฯ ฐๆฟ์ รณธฎวัดู.
        NET_LOGIN_FEEDBACK_DATA		nlfd;
		nlfd.nmg.nType = NET_MSG_LOGIN_FB;
		nlfd.nResult   = EM_LOGIN_FB_CH_FULL;
		SendClient(dwClient, &nlfd); // ฐแฐ๚ภผ

		CConsoleMessage::GetInstance()->Write(_T("CH(%d) is FULL"), nChannel);

		return;
	}
	else
	{
		if (m_pClientManager->GetChannel(dwClient) == -1) // ฝลฑิมขผำภฺ
		{
			// วุด็ รคณฮ ภฏภ๚ผ๖ธฆ 1 ม๕ฐกฝรลฒดู.
			IncreaseChannelUser(nChannel);
			// ลฌถ๓ภฬพ๐ฦฎฟก รคณฮน๘ศฃธฆ ผผฦรวัดู.
			m_pClientManager->SetChannel(dwClient,nChannel);
		}
		else // ฑโมธมขผำภฺ
		{
			
		}
	}

	// WhiteRockฐ๚ภว ล๋ฝล วฯดย บฮบะภป Thread รณธฎ
	CAgentJapnaWRLogin* pAction = new CAgentJapnaWRLogin(
													szUserid,
													szPassword,
													m_pClientManager->GetClientIP(dwClient),
													m_nServerGroup,
													m_nServerNum,
													dwClient
													);

	COdbcManager::GetInstance()->AddWebJob((CDbAction*) pAction);
/*
	// ป็ฟ๋ภฺ id ผผฦร
	m_pClientManager->SetUserID(dwClient, szUserid);
	// DB ฟก ภฮม๕ฟไรป
	m_pClientManager->SetAccountPass(dwClient, false); // ภฮม๕ล๋ฐ๚ ฝวฦะ ผผฦร
	
	CAgentJapanUserCheck* pAction = new CAgentJapanUserCheck( 
		szUserid, 
		m_pClientManager->GetClientIP(dwClient),
		m_nServerGroup,
		m_nServerNum,
		0,
		dwClient);
	
	COdbcManager::GetInstance()->AddUserJob((CDbAction*) pAction);
*/
}

// ภฯบป Gonzo Japan WhiteRock ฝรฝบลฐ๚ภว ล๋ฝล ฝวฦะ
void CAgentServer::JapanWRFailed( DWORD dwClient, int nResult )
{
	DWORD dwClientNum = 0;
	dwClientNum = dwClient;

	NET_LOGIN_FEEDBACK_DATA		nlfd;
	nlfd.nmg.nType = NET_MSG_LOGIN_FB;
	
	if( HTTP_STATUS_BAD_GATEWAY == nResult ) nlfd.nResult = EM_LOGIN_FB_SUB_INCORRECT; // ID, PW บาภฯฤกทฮ ทฮฑืภฮ ฝวฦะ
	else if( HTTP_STATUS_ALREADY_LOGIN == nResult ) nlfd.nResult = EM_LOGIN_FB_SUB_DUP; // ม฿บนทฮฑืภฮ
	else nlfd.nResult = EM_LOGIN_FB_SUB_SYSTEM; // ฝรฝบล ฟกทฏทฮ ทฮฑืภฮ ฝวฦะ

	SendClient(dwClientNum, &nlfd); // ฐแฐ๚ภผ
	m_pClientManager->SetAccountPassing (dwClientNum, false); // ภฮม๕ล๋ฐ๚ม฿ ป๓ลย false
	return;
}

// ภฯบป Gonzo Japan WhiteRock ฝรฝบลฐ๚ภว ล๋ฝล ผบฐ๘
void CAgentServer::JapanWRSuccess( DWORD dwClient, CString strUserID,
									int nServerGroup, int nServerNum, CString strUUID, int nUserNum )
{
	TCHAR szUserID[JAPAN_USER_ID+1] = {0};
	int nSGroup = 0;
	int nSNum = 0;
	int nUserNumber = 0;
	DWORD dwClientNum = 0;
	TCHAR szUUID[UUID_STR_LENGTH] = {0};

	StringCchCopy( szUserID, JAPAN_USER_ID+1, strUserID);
	nSGroup = nServerGroup;
	nSNum = nServerNum;
	dwClientNum = dwClient;
	nUserNumber = nUserNum;
	StringCchCopy( szUUID, UUID_STR_LENGTH, strUUID);

	m_pClientManager->JPSetUUID( dwClientNum, szUUID );

	// ป็ฟ๋ภฺ id ผผฦร
	m_pClientManager->SetUserID(dwClientNum, szUserID);
	// DB ฟก ภฮม๕ฟไรป
	m_pClientManager->SetAccountPass(dwClientNum, false); // ภฮม๕ล๋ฐ๚ ฝวฦะ ผผฦร
	
	CAgentJapanUserCheck* pAction = new CAgentJapanUserCheck( 
		szUserID, 
		m_pClientManager->GetClientIP(dwClientNum),
		nSGroup,
		nSNum,
		0,
		dwClientNum,
		nUserNumber);
	
	COdbcManager::GetInstance()->AddUserJob((CDbAction*) pAction);
}

/*
* ภฯบป ทฮฑืภฮ ฐแฐ๚ : id / pwd ภิทยฝร
*/
void CAgentServer::JapanMsgLoginBack (JAPAN_NET_LOGIN_FEEDBACK_DATA2* nlfd2)
{
	NET_LOGIN_FEEDBACK_DATA		nlfd;

	nlfd.nmg.nType = NET_MSG_LOGIN_FB;
	
	DWORD	dwClient   = (DWORD) nlfd2->nClient;
	DWORD	dwSndBytes = 0;
	int		nUserNum   = 0;

    // ทฮฑืภฮ ผบฐ๘
	if (nlfd2->nResult == EM_LOGIN_FB_SUB_OK)
	{
		// ทฮฑืภฮ ผบฐ๘ภฬฐํ ฟยถ๓ภฮภฬฐํ IP, ID ฐก ตฟภฯวาถง...
		if ((m_pClientManager->IsOnline(dwClient) == true) &&
			(strcmp(m_pClientManager->GetClientIP(dwClient), nlfd2->szIp) == 0) &&
			(strcmp(m_pClientManager->GetUserID(dwClient),   nlfd2->JapanUserID) == 0) )
		{
			nlfd.nResult    = nlfd2->nResult;

			if (nlfd2->uChaRemain     > MAX_CHAR_LENGTH)
			{
				CConsoleMessage::GetInstance()->Write(_T("uChaRemain Error : %hu"),nlfd2->uChaRemain);	
				nlfd2->uChaRemain     = 0;
			}
			if (nlfd2->uChaTestRemain > MAX_CHAR_LENGTH)
			{
				CConsoleMessage::GetInstance()->Write(_T("uChaTestRemain Error : %hu"),nlfd2->uChaTestRemain);	
				nlfd2->uChaTestRemain = 0;
			}

			nlfd.uChaRemain = nlfd2->uChaRemain;

			m_pClientManager->SetAccountPass  (dwClient, true);
			m_pClientManager->SetUserNum      (dwClient, nlfd2->nUserNum);       // ภฏภ๚น๘ศฃ
			m_pClientManager->SetLoginTime    (dwClient);                        // ทฮฑืภฮ ฝรฐฃ
			m_pClientManager->SetUserType     (dwClient, nlfd2->nUserType);      // ภฏภ๚ลธภิผผฦร
			m_pClientManager->SetChaRemain	  (dwClient, nlfd2->uChaRemain);     // ธธต้ผ๖ ภึดย ฤณธฏลอ ฐนผ๖
			m_pClientManager->SetChaTestRemain(dwClient, nlfd2->uChaTestRemain); // ลืฝบฦฎ ผญน๖ฟกผญ ธธต้ ผ๖ ภึดย ฤณธฏลอ ฐนผ๖
			m_pClientManager->SetPremiumDate  (dwClient, nlfd2->tPremiumTime);   // วมธฎนฬพ๖ ผญบ๑ฝบ ฑโฐฃ
			m_pClientManager->SetChatBlockDate(dwClient, nlfd2->tChatBlockTime); // รคฦร บํทฯ ฑโฐฃ

			m_pClientManager->SetAccountPass(dwClient, true); // ภฮม๕ล๋ฐ๚ว฿ภฝ

			// DBฟกผญ ฟฌป๊ตศ ฑุฐญบฮ ณฒ/ฟฉ ปผบ ฐกดษ ผภฺธฆ ผญน๖ฐก ฐกม๖ฐํ ภึดยดู. (ณฒฟฉ ผบบฐ บฏฐๆฤซตๅฟก ต๛ธฅ ร฿ฐก)
			m_pClientManager->SetExtremeCreateDBM( dwClient, nlfd2->nExtremeM );
			m_pClientManager->SetExtremeCreateDBW( dwClient, nlfd2->nExtremeW );

			// ผบบฐ บฏฐๆ ฤซตๅ ร฿ฐกฟก ต๛ธฅ ฑุฐญบฮ ปผบ มถฐว ร฿ฐก รผลฉ ภพ๗

			// ฑุฐญบฮ ณฒภฺ ปผบมถฐวภฬ 0ภฬวฯภฯ ฐๆฟ์..
			if( nlfd2->nExtremeM < 0 )
			{
				nlfd2->nExtremeW += nlfd2->nExtremeM;
				nlfd2->nExtremeM = 0;
			}
			// ฑุฐญบฮ ฟฉภฺ ปผบมถฐวภฬ 0ภฬวฯภฯ ฐๆฟ์..
			if( nlfd2->nExtremeW < 0 )
			{
				nlfd2->nExtremeM += nlfd2->nExtremeW;
				nlfd2->nExtremeW = 0;
			}

			// ฑุฐญบฮ ณฒ/ฟฉ ปผบ ฐกดษ ผภฺธฆ ณัฐมุดู.
			// ฑุฐญบฮ ร฿ฐกฐก ตวธ้ ภฬ ฤฺตๅธฆ ณึดยดู.
			nlfd.nExtremeM = nlfd2->nExtremeM;
			nlfd.nExtremeW = nlfd2->nExtremeW;

			// ฑุฐญบฮ ณฒ/ฟฉ ปผบ ฐกดษ ผภฺธฆ ผญน๖ฐก ฐกม๖ฐํ ภึดยดู. (วุลทนๆม๖)
			m_pClientManager->SetExtremeCreateM( dwClient, nlfd2->nExtremeM );
			m_pClientManager->SetExtremeCreateW( dwClient, nlfd2->nExtremeW );

			SendClient(dwClient, &nlfd); // ฐแฐ๚ภผ

			// UUIDธฆ ลฌถ๓ภฬพ๐ฦฎฟก ณัฐมุดู.
			JAPAN_NET_LOGIN_UUID netMsg;

			StringCchCopy( netMsg.szUUID, UUID_STR_LENGTH, m_pClientManager->JPGetUUID( dwClient ) ); 
			SendClient(dwClient, &netMsg );	

			return;
		}
		// ทฮฑืภฮผบฐ๘ภฬม๖ธธ ภฬนฬ ฟภวมถ๓ภฮภฯถง...
		else if ( m_pClientManager->IsOnline(dwClient) == false )
		{
			// ทฮฑืพฦฟ๔ ฝรลฒดู.
			COdbcManager::GetInstance()->UserLogoutSimple (nlfd2->JapanUserID);
			CConsoleMessage::GetInstance()->Write(
		                                          _T("MsgLoginBack User Already Offline"));

			nlfd.nmg.nType = NET_MSG_LOGIN_FB;
			nlfd.nResult   = EM_LOGIN_FB_SUB_ALREADYOFFLINE;
			SendClient(dwClient, &nlfd); // ฐแฐ๚ภผ
			return;
		}
		// ทฮฑืภฮผบฐ๘, ฟยถ๓ภฮภฬม๖ธธ ip, id ฐก ฦฒธฑถง...
		else 
		{
			// ฑโมธป็ฟ๋ภฺดย ทฮฑืพฦฟ๔ ฝรลฐฐํ
			COdbcManager::GetInstance()->UserLogoutSimple (nlfd2->JapanUserID);			

			CConsoleMessage::GetInstance()->Write(
		                                          _T("MsgLoginBack User IP/ID Wrong(%s)"),
												  nlfd2->JapanUserID);

			// ว๖ภ็ป็ฟ๋ภฺดย ด๋ฑโฝรลฒดู.
			// ว๖ภ็ ป็ฟ๋ภฺฐก ทฮฑืภฮ ฟไรปม฿ภฯ ฐกดษผบภฬ ภึดู.
			return;
		}
	}
	else // ทฮฑืภฮ ฝวฦะภฯถง
	{
		m_pClientManager->SetAccountPass(dwClient, false); // ภฮม๕ล๋ฐ๚ ฝวฦะ
		m_pClientManager->SetAccountPassing(dwClient, false);

		// ทฮฑืภฮ ฝวฦะภฬฐํ ฟยถ๓ภฮภฬฐํ IP, ID ภฯฤกวฯฐลณช ม฿บนตศ ทฮฑืภฮภฯ ฐๆฟ์
		if ((m_pClientManager->IsOnline(dwClient) == true) &&
			(strcmp(m_pClientManager->GetClientIP(dwClient), nlfd2->szIp) == 0) &&
			(strcmp(m_pClientManager->GetUserID(dwClient), nlfd2->JapanUserID) == 0) )
		{
			if( nlfd2->nResult == EM_LOGIN_FB_SUB_DUP )
			{

				bool bFind = FALSE;
				int i;
				for ( i = NET_RESERVED_SLOT; i < m_nMaxClient; ++i )
				{
					// ฟยถ๓ภฮ ป๓ลยภฮฐๆฟ์
					if ( m_pClientManager->GetUserNum(i) == nlfd2->nUserNum )
					{
						if( i != dwClient )
						{
							CloseClient(i);
							bFind = TRUE;
							CConsoleMessage::GetInstance()->Write(_T("MsgLoginBack Duplication Login CloseClient(ID: %s ClientID: %d )"),
																	nlfd2->JapanUserID, dwClient );
							break;
						}
					}
				}

				if( bFind == FALSE )
				{
					COdbcManager::GetInstance()->UserLogoutSimple (nlfd2->JapanUserID);

					CConsoleMessage::GetInstance()->Write(_T("MsgLoginBack Duplication Login UserLogoutSimple(ID: %s ClientID: %d )"),
															nlfd2->JapanUserID, dwClient );
				}
			}

			nlfd.nResult = nlfd2->nResult;
			SendClient(dwClient, &nlfd);
			return;
		}
		// ทฮฑืภฮ ฝวฦะภฬฐํ ภฬนฬ ฟภวมถ๓ภฮภฯถง...
		else if (m_pClientManager->IsOnline(dwClient) == false )
		{
			CConsoleMessage::GetInstance()->Write(
		                                          _T("MsgLoginBack User Login Fail And Offline(%s)"),
												  nlfd2->JapanUserID);

			nlfd.nmg.nType = NET_MSG_LOGIN_FB;
			nlfd.nResult   = EM_LOGIN_FB_SUB_ALREADYOFFLINE;
			SendClient(dwClient, &nlfd); // ฐแฐ๚ภผ

			return;
		}
		else // ทฮฑืภฮ ฝวฦะภฬฐํ ฟยถ๓ภฮภฬม๖ธธ IP, ID ฐก ภฯฤกวฯม๖ พสภปถง
		{
			// ว๖ภ็ป็ฟ๋ภฺดย ด๋ฑโ
			CConsoleMessage::GetInstance()->Write(
		                                          _T("MsgLoginBack User Login Fail And ID/PWD Wrong(%s)"),
												  nlfd2->JapanUserID);
			return;
		}
	}
}


/**
 * Excite Password Check message
 * \param pMsg Password Check message
 */
void CAgentServer::ExciteMsgPassCheck(MSG_LIST* pMsg)
{
	if (pMsg == NULL) return;

	DWORD dwClient=0;

	EXCITE_NET_PASSCHECK_DATA* pPassCheck = NULL;
    pPassCheck = reinterpret_cast<EXCITE_NET_PASSCHECK_DATA*> (pMsg->Buffer);

	if (pPassCheck == NULL) return;

	dwClient = pMsg->dwClient;

	TCHAR szExciteUserID[EXCITE_SEC_ID+1];
	TCHAR szUserPass[EXCITE_SEC_PASS+1];

	int nCheckFlag = pPassCheck->nCheckFlag;

	StringCchCopy( szExciteUserID, EXCITE_SEC_ID+1, pPassCheck->szExciteUserID );
	StringCchCopy( szUserPass, EXCITE_SEC_PASS+1, pPassCheck->szUserPass );	

	// UserIDธฆ ภฬฟ๋วุผญ ป็ฟ๋ภฺ ฦะฝบฟ๖ตๅธฆ รผลฉวัดู.
	CAgentExcitePassCheck* pAction = new CAgentExcitePassCheck( m_pClientManager->GetUserID(dwClient),
															  szExciteUserID,
															  szUserPass,
															  nCheckFlag,
															  0,
															  dwClient );

	COdbcManager::GetInstance()->AddUserJob((CDbAction*) pAction);
}



/**
 * Excite Password Check message
 * \param nlfd2 Password Check Feedback data
 */
void CAgentServer::ExciteMsgPassCheckBack(EXCITE_NET_PASSCHECK_FEEDBACK_DATA2* nlfd2)
{
	if (nlfd2 == NULL) return;

	NET_PASSCHECK_FEEDBACK_DATA	nlfd;
	
	DWORD	dwClient   = static_cast<DWORD> (nlfd2->nClient);
	DWORD	dwSndBytes = 0;
	int		nUserNum   = 0;		

	if (nlfd2->nResult == EM_LOGIN_FB_SUB_OK) // ทฮฑืภฮ ผบฐ๘ภฯถง
	{
		nlfd.nResult    = nlfd2->nResult;
		SendClient(dwClient, &nlfd);
	}
	// ภฬนฬ ฟภวมถ๓ภฮ
	else if (m_pClientManager->IsOnline(dwClient) == false)
	{
		m_pClientManager->SetAccountPass(dwClient, false); // ภฮม๕ล๋ฐ๚ ฝวฦะ
		COdbcManager::GetInstance()->UserLogoutSimple(nlfd2->szExciteUserID);
		CConsoleMessage::GetInstance()->Write( _T("ExciteMsgPassCheckBack User Already Offline(%s)"),
													nlfd2->szExciteUserID);
		return;
	}
	// ทฮฑืภฮ ฝวฦะ
	else if( nlfd2->nResult == EM_LOGIN_FB_SUB_FAIL )
	{
		nlfd.nResult    = nlfd2->nResult;
		SendClient(dwClient, &nlfd);
		CConsoleMessage::GetInstance()->Write( _T("ExciteMsgPassCheckBack Login Error(%s)"),
													nlfd2->szExciteUserID);
		return;
	}
	else if( nlfd2->nResult == EM_LOGIN_FB_SUB_SECID_ALREADY )	// พฦตฺ ม฿บน
	{
		nlfd.nResult = nlfd2->nResult;
		SendClient(dwClient, &nlfd);		
		return;	
	}	

	// รสฑโ ภิทย ผบฐ๘
	else if( nlfd2->nResult == EM_LOGIN_FB_SUB_PASS_OK )
	{
		nlfd.nResult	= nlfd2->nResult;
		SendClient(dwClient, &nlfd);		
		return;
	}
	else // ทฮฑืภฮ ฝวฦะภฯถง
	{
		nlfd.nResult = nlfd2->nResult;
		SendClient(dwClient, &nlfd);
		CConsoleMessage::GetInstance()->Write( _T("ExciteMsgPassCheckBack Login Fail(%s)"),
													nlfd2->szExciteUserID);
		return;	
	}
}



/**
 * Terra Password Check message
 * \param pMsg Password Check message
 */
void CAgentServer::TerraMsgPassCheck(MSG_LIST* pMsg)
{
	//	Memo :	ธปทนภฬม๖พฦ, วัฑนฟกผญ ป็ฟ๋ตศดู.
	//if (m_nServiceProvider != SP_TERRA) return;

	if (pMsg == NULL) return;

	DWORD dwClient=0;

	TERRA_NET_PASSCHECK_DATA* pPassCheck = NULL;
    pPassCheck = reinterpret_cast<TERRA_NET_PASSCHECK_DATA*> (pMsg->Buffer);

	if (pPassCheck == NULL) return;

	dwClient = pMsg->dwClient;

	TCHAR szTLoginName[TERRA_TLOGIN_NAME+1];
	TCHAR szUserPass[TERRA_USERPASS+1];

	int nCheckFlag = pPassCheck->nCheckFlag;

	StringCchCopy( szTLoginName, TERRA_TLOGIN_NAME+1, pPassCheck->szTLoginName );
	StringCchCopy( szUserPass, TERRA_USERPASS+1, pPassCheck->szUserPass );	

	// TLoginNameภป ภฬฟ๋วุผญ ป็ฟ๋ภฺ ฦะฝบฟ๖ตๅธฆ รผลฉวัดู.
	CAgentTerraPassCheck* pAction = new CAgentTerraPassCheck( szTLoginName,
															  szUserPass,
															  nCheckFlag,
															  0,
															  dwClient );

	COdbcManager::GetInstance()->AddUserJob((CDbAction*) pAction);
}

/**
 * Terra Password Check message
 * \param nlfd2 Password Check Feedback data
 */
void CAgentServer::TerraMsgPassCheckBack(TERRA_NET_PASSCHECK_FEEDBACK_DATA2* nlfd2)
{
	if (nlfd2 == NULL) return;

	NET_PASSCHECK_FEEDBACK_DATA	nlfd;
	
	DWORD	dwClient   = static_cast<DWORD> (nlfd2->nClient);
	DWORD	dwSndBytes = 0;
	int		nUserNum   = 0;		

	if (nlfd2->nResult == EM_LOGIN_FB_SUB_OK) // ทฮฑืภฮ ผบฐ๘ภฯถง
	{
		nlfd.nResult    = nlfd2->nResult;
		SendClient(dwClient, &nlfd);
	}
	// ภฬนฬ ฟภวมถ๓ภฮ
	else if (m_pClientManager->IsOnline(dwClient) == false)
	{
		m_pClientManager->SetAccountPass(dwClient, false); // ภฮม๕ล๋ฐ๚ ฝวฦะ
		COdbcManager::GetInstance()->UserLogoutSimple(nlfd2->szTerraTLoginName);
		CConsoleMessage::GetInstance()->Write( _T("TerraMsgPassCheckBack User Already Offline(%s)"),
													nlfd2->szTerraTLoginName);
		return;
	}
	// ทฮฑืภฮ ฝวฦะ
	else if( nlfd2->nResult == EM_LOGIN_FB_SUB_FAIL )
	{
		nlfd.nResult    = nlfd2->nResult;
		SendClient(dwClient, &nlfd);
		CConsoleMessage::GetInstance()->Write( _T("TerraMsgPassCheckBack Login Error(%s)"),
													nlfd2->szTerraTLoginName);
		return;
	}
	// รสฑโ ภิทย ผบฐ๘
	else if( nlfd2->nResult == EM_LOGIN_FB_SUB_PASS_OK )
	{
		nlfd.nResult	= nlfd2->nResult;
		SendClient(dwClient, &nlfd);		
		return;

	}
	else // ทฮฑืภฮ ฝวฦะภฯถง
	{
		nlfd.nResult = nlfd2->nResult;
		SendClient(dwClient, &nlfd);
		CConsoleMessage::GetInstance()->Write( _T("TerraMsgPassCheckBack Login Fail(%s)"),
													nlfd2->szTerraTLoginName);
		return;	
	}
}



/**
 * Daum Password Check message
 * \param pMsg Password Check message
 */
void CAgentServer::DaumMsgPassCheck(MSG_LIST* pMsg)
{
	//	Memo :	ธปทนภฬม๖พฦ, วัฑนฟกผญ ป็ฟ๋ตศดู.
	if (m_nServiceProvider != SP_KOREA) return;

	if (pMsg == NULL) return;

	DAUM_NET_PASSCHECK_DATA* pPassCheck = NULL;
    pPassCheck = reinterpret_cast<DAUM_NET_PASSCHECK_DATA*> (pMsg->Buffer);

	if (pPassCheck == NULL) return;

	// TLoginNameภป ภฬฟ๋วุผญ ป็ฟ๋ภฺ ฦะฝบฟ๖ตๅธฆ รผลฉวัดู.
	CAgentDaumPassCheck* pAction = new CAgentDaumPassCheck(	pPassCheck->szDaumGID,
															pPassCheck->szUserPass,
															pPassCheck->nCheckFlag,
															0,
															pMsg->dwClient );

	COdbcManager::GetInstance()->AddUserJob((CDbAction*) pAction);
}

/**
 * Daum Password Check message
 * \param nlfd2 Password Check Feedback data
 */
void CAgentServer::DaumMsgPassCheckBack(DAUM_NET_PASSCHECK_FEEDBACK_DATA2* nlfd2)
{
	if (nlfd2 == NULL) return;

	NET_PASSCHECK_FEEDBACK_DATA	nlfd;
	
	DWORD dwClient = static_cast<DWORD> (nlfd2->nClient);

	if (nlfd2->nResult == EM_LOGIN_FB_SUB_OK) // ทฮฑืภฮ ผบฐ๘ภฯถง
	{
		nlfd.nResult = nlfd2->nResult;
		SendClient(dwClient, &nlfd);
	}
	// ภฬนฬ ฟภวมถ๓ภฮ
	else if (m_pClientManager->IsOnline(dwClient) == false)
	{
		m_pClientManager->SetAccountPass(dwClient, false); // ภฮม๕ล๋ฐ๚ ฝวฦะ
		COdbcManager::GetInstance()->UserLogoutSimple(m_pClientManager->GetUserID(dwClient));
		CConsoleMessage::GetInstance()->Write( _T("DaumMsgPassCheckBack User Already Offline(%s)"), nlfd2->szDaumGID );
		return;
	}
	// ทฮฑืภฮ ฝวฦะ
	else if( nlfd2->nResult == EM_LOGIN_FB_SUB_FAIL )
	{
		nlfd.nResult = nlfd2->nResult;
		SendClient(dwClient, &nlfd);
		CConsoleMessage::GetInstance()->Write( _T("DaumMsgPassCheckBack Login Error(%s)"),nlfd2->szDaumGID );
		return;
	}
	// รสฑโ ภิทย ผบฐ๘
	else if( nlfd2->nResult == EM_LOGIN_FB_SUB_PASS_OK )
	{
		nlfd.nResult = nlfd2->nResult;
		SendClient(dwClient, &nlfd);		
		return;

	}
	else // ทฮฑืภฮ ฝวฦะภฯถง
	{
		nlfd.nResult = nlfd2->nResult;
		SendClient(dwClient, &nlfd);
		CConsoleMessage::GetInstance()->Write( _T("DaumMsgPassCheckBack Login Fail(%s)"), nlfd2->szDaumGID);
		return;	
	}
}

