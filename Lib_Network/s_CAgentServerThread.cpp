#include "stdafx.h"
#include "Psapi.h"
#pragma comment( lib, "Psapi.lib" )
//#include "./DbExecuter.h"
#include "s_CAgentServer.h"
#include "s_CIPFilter.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

/*ufdev anti wpe 15-06-69*/
void CAgentServer::AntiWpeBlockClient( DWORD dwClient, const char* szReason )
{
	if ( dwClient < NET_RESERVED_SLOT || dwClient >= (DWORD) m_pClientManager->GetMaxClient() )
		return;

	m_pClientManager->WritePacketLog( dwClient );

	const char* szChaName = NULL;
	DWORD dwGaeaID = m_pClientManager->GetGaeaID( dwClient );
	if ( dwGaeaID != GAEAID_NULL )
	{
		PGLCHARAG pChar = GLAgentServer::GetInstance().GetChar( dwGaeaID );
		if ( pChar )
			szChaName = pChar->m_szName;
	}
	m_pClientManager->WriteWpeList( dwClient, szChaName, szReason );

	TCHAR* szIP = m_pClientManager->GetClientIP( dwClient );
	if ( szIP && szIP[0] && WPE_REASON_BLOCKS_IP( szReason ) )
		CIPFilter::GetInstance()->AddIPBlock( std::string( szIP ), true );

	CloseClient( dwClient );
}

int CAgentServer::ListenProc(void)
{
	__try
	{
		TRACE(_T("in s_CAgentServerThread.cpp  CAgentServer::ListenProc\n"));

		LPPER_IO_OPERATION_DATA IOData = NULL;
		SOCKET	Accept;
		DWORD	dwRecvNumBytes = 0;
		DWORD	Flags = 0;
		HANDLE	hRetCode = NULL;
		int		nClientNumber = 0;
		DWORD   dwClient = 0;
		int		nRetCode = 0;

		int		nReachedErrorCnt = 0;
		int		nServerStateLog  = 0;
		bool	bReachedError = FALSE;
		int		nTest = 0;
		m_bReachedMAX = FALSE;

		while (m_bIsRunning)
		{
			Accept = ::WSAAccept(m_sServer, NULL, NULL, NULL, 0);
			// WSAAccept Error
			if (Accept == INVALID_SOCKET) 
			{
				nRetCode = ::WSAGetLastError();
				CConsoleMessage::GetInstance()->Write(_T("ERROR:WSAAccept %d"), nRetCode);
				if (nRetCode == WSAENOTSOCK || nRetCode == WSAEINTR)
				{
					break;
				}
				else
				{
					continue;
				}
			}

	
			/////////////////////////////////////////////////////////////////////////////
			sockaddr_in	sAddrIn;
			int nSize = sizeof(sockaddr_in);
			char szIp[MAX_IP_LENGTH+1] = {0};

			
			// Get client ip address and port
			::getpeername(Accept, (sockaddr *) &sAddrIn, &nSize);
			::StringCchCopy(szIp, MAX_IP_LENGTH+1, ::inet_ntoa(sAddrIn.sin_addr));

		

			// Check block ip address
			//if (SERVER_UTIL::CAddressChecker::GetInstance()->isBlock(szIp, timeGetTime()) == true)
			//{
				//::shutdown(Accept, SB_BOTH);
				//::closesocket(Accept);
				//continue;
			//}

			if ( CIPFilter::GetInstance()->IsIPBlocked( Accept ) )
			{
				::shutdown(Accept, SB_BOTH);
				::closesocket(Accept);
				continue;
			}
			

			//iplimit
			if ( !m_pClientManager->IPAllowConnect( Accept ) )
			{
				::shutdown(Accept, SB_BOTH);
				::closesocket(Accept);
				continue;
			}

			int nType = 0;
			m_bReachedMAX = FALSE;

		

			/////////////////////////////////////////////////////////////////////////////
			// Create per-handle data information structure to associate with the socket

			nClientNumber = m_pClientManager->GetFreeClientID(nType); // Get free client slot number	

			char szTempIp[256];
			strcpy( szTempIp, szIp );
			m_pClientManager->ConnectIPCheck( szTempIp );
			if (nClientNumber == NET_ERROR) 
			{
/*
				int nSocketError = 0;
				int nSocketFlag = MSG_DONTROUTE;

				NET_MSG_GENERIC nmg;
				nmg.dwSize = sizeof(NET_MSG_GENERIC);
				nmg.nType = MET_MSG_SVR_FULL;  // ผญน๖ Full

                // รึด๋ ตฟมขภฮฟ๘ ตตด...
				nSocketError = ::send(Accept,
					                  (const char *) &nmg,
					                  nmg.dwSize,
					                  nSocketFlag);

				if (nSocketError == SOCKET_ERROR)
				{
					CConsoleMessage::GetInstance()->Write(
						                                  _T("ERROR:ListenProc send %d"),
						                                  WSAGetLastError());
				}
*/
				//::shutdown(Accept, SB_BOTH);
				::closesocket(Accept);

				if( nReachedErrorCnt % 500 == 0 )
				{
					CConsoleMessage::GetInstance()->Write( _T("INFO:Reached Max Client Number vecIDSize : %d deqIDSize : %d MaxClientNum : %d CurrentClientNum : %d ReachedMaxCnt : %d"), 
															   m_pClientManager->m_vecSleepCID.size(), m_pClientManager->m_deqSleepCID.size(),	
															   m_pClientManager->GetMaxClient(), m_pClientManager->GetCurrentClientNumber(), nReachedErrorCnt );
				}

				nReachedErrorCnt++;
				
				m_bReachedMAX = TRUE;
				bReachedError = TRUE;
				continue;
			}
			if( bReachedError )
			{
				CConsoleMessage::GetInstance()->Write( _T("###### INFO:End reached Max Client Number vecIDSize : %d deqIDSize : %d MaxClientNum : %d CurrentClientNum : %d ######"), 
														m_pClientManager->m_vecSleepCID.size(), m_pClientManager->m_deqSleepCID.size(),	
														m_pClientManager->GetMaxClient(), m_pClientManager->GetCurrentClientNumber() );
				nReachedErrorCnt = 0;
			}

			bReachedError = FALSE;

			if( nServerStateLog >= 500 )
			{
				CConsoleMessage::GetInstance()->Write( _T("LISTEN_SERVER_INFO: vecIDSize %d deqIDSize %d MaxClientNum %d CurrentClientNum %d"),
															m_pClientManager->m_vecSleepCID.size(), m_pClientManager->m_deqSleepCID.size(),	
															m_pClientManager->GetMaxClient(), m_pClientManager->GetCurrentClientNumber() );
				nServerStateLog = 0;
			}else{
				nServerStateLog++;
			}

			


			//m_bReachedMAX = TRUE;


			dwClient = (DWORD) nClientNumber;

			
			// Set client information
			// ลฌถ๓ภฬพ๐ฦฎภว ip, port, มขผำฝรฐฃภป ฑโทฯวิ.
			if (m_pClientManager->SetAcceptedClient(dwClient, Accept) == NET_ERROR)
			{
				//CloseClient( dwClient );
				//::shutdown(Accept, SB_BOTH);
				//int nRetCode = ::closesocket(Accept);
				//if (nRetCode == SOCKET_ERROR)
				//{
				//	nRetCode = ::WSAGetLastError();
				//	CConsoleMessage::GetInstance()->Write(
				//									_T("CNetUser::SetAcceptedClient closesocket %d"),
				//									nRetCode);
				//}
				m_pClientManager->ReleaseClientID( dwClient );
				continue;
			}

			// IP ธฆ ธฎฝบฦฎฟก ต๎ทฯวฯฐํ block Address ภฮม๖ ฐหป็วัดู.
			/*
			if (SERVER_UTIL::CAddressChecker::GetInstance()->IsBlock(m_pClientManager->GetClientIP(dwClient)) == true)
			{
                CloseClient(dwClient);
				continue;
			}
			*/
			// SERVER_UTIL::CAddressChecker::GetInstance()->IsBlock(m_pClientManager->GetClientIP(dwClient));
			
		
			// Associate the accepted socket with the completion port
			hRetCode = ::CreateIoCompletionPort((HANDLE) Accept, 
											    m_hIOServer, 
											    (DWORD) nClientNumber, 
											    0);
			if (hRetCode == NULL) 
			{
				CConsoleMessage::GetInstance()->Write(_T("CreateIoCompletionPort Error"));				
				CloseClient(dwClient);
				continue;
			}

			// ผผผวผญน๖ฟก ว๖ภ็ มขผำภฺผ๖ ภผ
			SessionSndSvrCurState();

			// Start processing I/O on ther accepted socket
			// First WSARecv, TCP/IP Send 8 bytes (ignored byte)			
			dwRecvNumBytes = sizeof(NET_MSG_GENERIC);
	        
			//IOData = getRecvIO( dwClient );
			IOData = (LPPER_IO_OPERATION_DATA) GetFreeOverIO(NET_RECV_POSTED);

			if (IOData == NULL)
			{
				CloseClient(dwClient);
				continue;
			}
			
			IOData->dwRcvBytes		= 0;
			IOData->dwTotalBytes	= dwRecvNumBytes;
			// Head receive mode
			m_pClientManager->SetNetMode(dwClient, NET_PACKET_HEAD);
			
			// ลฌถ๓ภฬพ๐ฦฎ ธฝรม๖ นฑโ มุบ๑
            const OfflinePlayer::Transport::PostOutcome received=OfflinePlayer::Transport::Receive(
                m_pClientManager,dwClient,Accept,IOData,&dwRecvNumBytes,&Flags);
            if (!received.completionExpected)
            { ReleaseOperationData(IOData); CloseClient(dwClient); continue; }

			MsgSndCryptKey(dwClient); // Send crypt key
			MsgSndRandomNumber(dwClient); // Send random password key

			// nProtect ผญน๖ ภฮม๕ภป ป็ฟ๋วัดูธ้ มขผำศฤ นูทฮ ลฌถ๓ภฬพ๐ฦฎฟกฐิ ภฮม๕ฟ๋ ธฝรม๖ธฆ บธณฝดู.
			MsgSndGameGuardFirstCheck( dwClient );			
			
			nClientNumber = NET_ERROR;

			if( !m_bUseEventThread )	
				Sleep( 0 );
		}

		// ServerAcceptThread Running End
		CConsoleMessage::GetInstance()->Write(_T("== ListenProc End"));
	}
	__except(RecordExceptionInfo(GetExceptionInformation(), 
				_T("ExceptionAttacher.cpp - AfxWinMain")))
	{
		// Do nothing here - RecordExceptionInfo() has already done
		// everything that is needed. Actually this code won't even
		// get called unless you return EXCEPTION_EXECUTE_HANDLER from
		// the __except clause.
	}

	return 0;
}

int CAgentServer::UpdateProc()
{
	__try
	{
		TRACE(_T("in s_CAgentServerThread.cpp  CAgentServer::UpdateProc\n"));


		DWORD nServerStateTime  = timeGetTime(); // ผญน๖ ป๓ลย ทฮฑื ฑโทฯฟ๋ ฝรฐฃ บฏผ๖
		m_dwHeartBeatTime		= nServerStateTime;
		float fFPSUdateTime		= /*3000*/FPS_UPDATE_TIME;
		m_bUpdateEnd			= false;

		HANDLE hProcess			= GetCurrentProcess(); // ธธ๐ธฎ รผลฉฟ๋ บฏผ๖
		if( hProcess != NULL )
		{				
			PROCESS_MEMORY_COUNTERS pmc;
			if( GetProcessMemoryInfo( hProcess, &pmc, sizeof(pmc)) )
			{	/* disable to less flood on agent, -RSiLENT 12/11/2020 */
				//CConsoleMessage::GetInstance()->Write( _T("SERVER_INFO: Memory %d vecIDSize %d deqIDSize %d MaxClientNum %d CurrentClientNum %d"),
				//	pmc.WorkingSetSize, m_pClientManager->m_vecSleepCID.size(), m_pClientManager->m_deqSleepCID.size(),	
				//	m_pClientManager->GetMaxClient(), m_pClientManager->GetCurrentClientNumber() );
			}
		}

		// Event นๆฝฤภว Threadธฆ ภงวั บฏผ๖
		DWORD dwNewWaitTime = 0;
		DWORD dwReturn = 0;
		DWORD dwNewTime = 0;
		DWORD dwUpdateFrameTime = 0;

		// Sleeep นๆฝฤภว Threadธฆ ภงวั บฏผ๖
		double fBeforeTime = 0.0f;
		double fCurrentTime = 0.0f;
		double fTimeDelta = 0.0f;

		m_VietnamPresetTime = CTime::GetCurrentTime();


		while (m_bIsRunning)
		{

			if( m_bUseEventThread )	
			{
				dwNewTime = ::GetTickCount();
				dwUpdateFrameTime = dwNewTime - m_dwUpdateOldTime;
				m_dwUpdateOldTime = dwNewTime;

				// ฐๆฐ๚ฝรฐฃ รผลฉ
				int nUpdateElspTime = (int) (m_dwUpdateWaitTime - dwUpdateFrameTime );
				if ( 0 >= nUpdateElspTime ) 
				{
					dwNewWaitTime = 0;
				} else {
					dwNewWaitTime = nUpdateElspTime;
				}
				dwReturn = ::WaitForSingleObject( m_hUpdateQuitEvent, dwNewWaitTime );

				if ( WAIT_OBJECT_0 == dwReturn )
				{
					break;
				}else if ( WAIT_TIMEOUT != dwReturn )
				{
					continue;
				}
			}else{
				//ว๖ภ็ ฝรฐฃภป พ๒พ๎ฟศ
				fCurrentTime = DXUtil_Timer( TIMER_GETAPPTIME );


				// ดูภฝ ทฃด๕ธต ตษ ฝรมกภป ฑธวิ
				fTimeDelta = fBeforeTime+0.001f;

				// ธธพเ ว๖ภ็ฐก รน วมทนภำภฬณช timeGetTime()ภฬ ทฃด๕ธตตษ ฝรมกภว ฝรฐฃบธดู ลฉธ้ ทฃด๕ธต
				if( fBeforeTime == 0.0f || fCurrentTime >= fTimeDelta )	
				{
					// ธภฮท็วม รณธฎ
					// ว๖ภ็ ฝรฐฃภป g_BeforeTimeฟก ณึภฝ
					fBeforeTime = fCurrentTime;
				}
				else
				{
					Sleep(0);
					continue;
				}
			}

            
			///////////////////////////////////////////////////////////////////////
			// ภฏศ ลฌถ๓ภฬพ๐ฦฎ ID มคธฎ.
			m_pClientManager->ResetPreSleepCID ();		


			///////////////////////////////////////////////////////////////////////
			// นภบ ธฝรม๖ต้ภป รณธฎวัดู.
			RecvMsgProcess();

			///////////////////////////////////////////////////////////////////////
			// Update Gaea Server

			DxAgentInstance::FrameMove();
			RanLifeVirtualFrame();

			m_pClientManager->SendClientFinal();


//#if defined( CH_PARAM ) || defined ( HK_PARAM )  || defined ( TW_PARAM ) //|| defined ( _RELEASED ) // Apex ภ๛ฟ๋
			// Apex ลฌถ๓ภฬพ๐ฦฎ มพทแ
	//		if( m_nServiceProvider == SP_CHINA || m_nServiceProvider == SP_TAIWAN )
//				|| m_nServiceProvider == SP_MINCOMS )
		//	{
		//		ApexCloseClientFinal();
		//	}
//#endif

			///////////////////////////////////////////////////////////////////////
			// วฯฦฎบ๑ฦฎ รผลฉธฆ วัดู.
			AgentSrvHeartBeatCheck( HEARTBEAT_TIME );

			///////////////////////////////////////////////////////////////////////
			// ลฌถ๓ภฬพ๐ฦฎ ป๓ลย พ๗ตฅภฬฦฎ 
			UpdateClientState();


			///////////////////////////////////////////////////////////////////////
			// ว๖ภ็ ผญน๖ภว ป๓ลยธฆ วมธฐฦฎ วัดู.
			PrintDebugMsg( fFPSUdateTime );

			///////////////////////////////////////////////////////////////////////
			// ผญน๖ ป๓ลย ทฮฑื ฑโทฯ
			DWORD dwCurrentTime = timeGetTime();
			if ((dwCurrentTime - nServerStateTime) >= SERVER_STATE_CHK_TIME )
			{					
				if( hProcess != NULL )
				{				
					PROCESS_MEMORY_COUNTERS pmc;
					if( GetProcessMemoryInfo( hProcess, &pmc, sizeof(pmc)) )
					{ /*disable to less flood on agent, -RSiLENT 12/12/2020 */
					/*	CConsoleMessage::GetInstance()->Write( _T("SERVER_INFO: Memory %d vecIDSize %d deqIDSize %d MaxClientNum %d CurrentClientNum %d"),
							pmc.WorkingSetSize, m_pClientManager->m_vecSleepCID.size(), m_pClientManager->m_deqSleepCID.size(),	
							m_pClientManager->GetMaxClient(), m_pClientManager->GetCurrentClientNumber() );*/
					}
				}
				nServerStateTime = dwCurrentTime;

			}
		}
		///////////////////////////////////////////////////////////////////////
        // UpdateThread มพทแ
		EndUpdateThread();
	}
	__except(RecordExceptionInfo(GetExceptionInformation(), 
				_T("ExceptionAttacher.cpp - AfxWinMain")))
	{
		// Do nothing here - RecordExceptionInfo() has already done
		// everything that is needed. Actually this code won't even
		// get called unless you return EXCEPTION_EXECUTE_HANDLER from
		// the __except clause.		
	}

	return 0;
}


int CAgentServer::WorkProc()
{
	__try
	{
		TRACE(_T("in s_CAgentServerThread.cpp  CAgentServer::WorkProc\n"));

		PER_IO_OPERATION_DATA* pPerIoData = NULL;
		DWORD dwSndBytes   = 0;
		DWORD dwRcvBytes   = 0;
		DWORD dwByteTrans  = 0;
		DWORD Flags        = 0;
		ULONG_PTR dwClient     = static_cast<ULONG_PTR>(-1);
		int	  nRetCode     = 0;		
		DWORD dwMaxClient  = m_pClientManager->GetMaxClient();
		DWORD dwMaxClient2 = dwMaxClient*2;
		int   nLastErr(0);
		NET_MSG_GENERIC* pNmg = NULL;
        OfflinePlayer::Transport::CompletionLease transportLease;

		while (m_bIsRunning)
		{	
			nRetCode = GetQueuedCompletionStatus(m_hIOServer,
				                                 &dwByteTrans, 
				                                 &dwClient,
				                                 (LPOVERLAPPED *) &pPerIoData,			
				                                 INFINITE);
	 
			
			// ผญน๖ธฆ มพทแวฯฑโ ภงวุผญ มพทแรณธฎ ท็ฦพภป ศฃรโว฿ภปถง...
			if (dwClient == m_dwCompKey && pPerIoData == NULL && dwByteTrans == 0)
			{
				break;
			}
			
			// Illegal Message Skip. case 1
			if ((dwClient < 0) || (dwClient >= dwMaxClient2))
			{
				CConsoleMessage::GetInstance()->Write( _T("WorkProc case 1 %d"), dwClient);
				OfflinePlayer::Transport::SharedAdapter().EndCompletion(transportLease);
				continue;
			}

			/*
			if (nRetCode == 0)
			{	
				if (PerIoData == NULL) // Time to exit, stop thread. case 2
				{
					CConsoleMessage::GetInstance()->Write( _T("WorkProc case 2 %d"), dwClient);
					return 0;
				}
				else // ฐญมฆมพทแ PerIoData != NULL && nRetCode == 0 && dwByteTrans == 0. case 3
				{
					m_pIOCP->Release(PerIoData);
					// CConsoleMessage::GetInstance()->Write( _T("WorkProc case 3 %d"), dwClient);
					// if ( dwClient < dwMaxClient )
					CloseClient(dwClient);
					OfflinePlayer::Transport::SharedAdapter().EndCompletion(transportLease);
					continue;
				}
			}
			else // (nRetCode != 0)
			{
				if (PerIoData == NULL) // ลฌถ๓ภฬพ๐ฦฎฐก ฐญมฆ มพทแว฿ภปถง.... case 4
				{ 
					// PostQueuedCompletionStatus post an I/O packet with 
					// a NULL CompletionKey (or if we get one for any reason).
					// It is time to exit.
					CloseClient(dwClient);
					CConsoleMessage::GetInstance()->Write( _T("WorkProc case 4 %d"), dwClient);
					OfflinePlayer::Transport::SharedAdapter().EndCompletion(transportLease);
					continue;
				}				
			}
			*/
			
			
			
            transportLease=OfflinePlayer::Transport::CompletionLease();
            if (dwClient>=NET_RESERVED_SLOT && pPerIoData &&
                !OfflinePlayer::Transport::SharedAdapter().BeginCompletion(
                    m_pClientManager,dwClient,pPerIoData,transportLease))
                continue; // Unknown/duplicate pointer: never return it to the pool.
            if (!OfflinePlayer::Transport::SharedAdapter().AllowCompletion(transportLease))
            {
                OfflinePlayer::Transport::ReleaseCompletionIO(m_pClientManager,transportLease,pPerIoData);
                OfflinePlayer::Transport::SharedAdapter().EndCompletion(transportLease);
                continue;
            }

			if (nRetCode == 0) // ฐญมฆมพทแ
			{
				// 64 น๘ ฟกทฏภฬธ้ นซมถฐว มพทแ
				nLastErr = GetLastError();
				//releaseIO( dwClient, pPerIoData );				
				CloseClient( dwClient );
				OfflinePlayer::Transport::ReleaseCompletionIO(m_pClientManager,transportLease,pPerIoData);
				OfflinePlayer::Transport::SharedAdapter().EndCompletion(transportLease);
				continue;
			}

			if (nRetCode != 0 && pPerIoData == NULL)
			{
				CloseClient(dwClient);
				OfflinePlayer::Transport::SharedAdapter().EndCompletion(transportLease);
				continue;
			}
			

			/*
			// ลฌถ๓ภฬพ๐ฦฎยสฟกผญ มคป๓ภ๛ภธทฮ socket ภป close ว฿ภปถง... 
			if (dwByteTrans == 0)
			{
				if (dwClient < dwMaxClient) // case 5
				{
					CloseClient(dwClient);
					CConsoleMessage::GetInstance()->Write( _T("WorkProc case 5 %d"), dwClient);
				}
				else // case 6
				{
					CConsoleMessage::GetInstance()->Write( _T("WorkProc case 6 %d"), dwClient);
				}
				// Client Closed. Bytes Transferred 0
				m_pIOCP->Release(PerIoData);
				OfflinePlayer::Transport::SharedAdapter().EndCompletion(transportLease);
				continue;
			}
			*/

			if (dwByteTrans == 0) // มคป๓มพทแ
			{
				//releaseIO( dwClient, pPerIoData );
				CloseClient( dwClient );
				OfflinePlayer::Transport::ReleaseCompletionIO(m_pClientManager,transportLease,pPerIoData);
				OfflinePlayer::Transport::SharedAdapter().EndCompletion(transportLease);
				continue;
			}

			switch (pPerIoData->OperationType)
			{
			// ภะฑโ ฟฯทแ ล๋บธภฯถง...
			case NET_RECV_POSTED :
				{
					/*ufdev anti wpe 15-06-69*/
					int nAddRet = m_pClientManager->addRcvMsg(dwClient, pPerIoData->Buffer, dwByteTrans);
					if ( nAddRet == NET_ERROR )
					{
						AntiWpeBlockClient( dwClient, m_pClientManager->GetRcvDenyReason( dwClient ) );
						OfflinePlayer::Transport::ReleaseCompletionIO(m_pClientManager,transportLease,pPerIoData);
						OfflinePlayer::Transport::SharedAdapter().EndCompletion(transportLease);
						continue;
					}

					while (true) {
						// Get one Message
						pNmg = (NET_MSG_GENERIC*) m_pClientManager->getRcvMsg(dwClient);
						if (NULL == pNmg) {
							break;
						}
						else {
							if ( dwClient >= NET_RESERVED_SLOT &&
								 dwClient < (DWORD) m_pClientManager->GetMaxClient() )
							{
								int nFlood = m_pClientManager->IncPacketCount( dwClient, (int) pNmg->nType );
								if ( nFlood != PACKET_FLOOD_OK )
								{
									const char* szReason = NULL;
									const char* szChaName = NULL;
									DWORD dwGaeaID = m_pClientManager->GetGaeaID( dwClient );
									if ( dwGaeaID != GAEAID_NULL )
									{
										PGLCHARAG pChar = GLAgentServer::GetInstance().GetChar( dwGaeaID );
										if ( pChar ) szChaName = pChar->m_szName;
									}
									int nAct = m_pClientManager->EvalPacketFlood( dwClient, nFlood, &szReason );
									if ( nAct == 1 )
										m_pClientManager->LogWpeFloodOnly( dwClient, szReason, szChaName );
									else if ( nAct == 2 )
										AntiWpeBlockClient( dwClient, szReason );
									break;
								}
							}
							if ( !(transportLease.tracked ?
                                m_pRecvMsgManager->MsgQueueInsertTransport(dwClient,pNmg,pNmg->dwSize,transportLease.handler.endpoint) :
                                m_pRecvMsgManager->MsgQueueInsert(dwClient,pNmg,pNmg->dwSize)) )
							{
								if (!OfflinePlayer::Transport::SharedAdapter().AllowCompletion(transportLease)) break;
                                const char* szReason = WPE_REASON_QUEUE_FULL;
								if ( pNmg->dwSize <= 0 || pNmg->dwSize > NET_DATA_BUFSIZE )
									szReason = WPE_REASON_INVALID_MSG_SIZE;
								AntiWpeBlockClient( dwClient, szReason );
								break;
							}
						}
					}

					// OverlappedIO ธธ๐ธฎ นศฏ
					//releaseRecvIO( dwClient, pPerIoData );
					OfflinePlayer::Transport::ReleaseCompletionIO(m_pClientManager,transportLease,pPerIoData);
					// WSARecv ฟไรป
					Flags = 0;
					dwRcvBytes = sizeof(NET_MSG_GENERIC);
					//pPerIoData = getRecvIO( dwClient );
					pPerIoData = (LPPER_IO_OPERATION_DATA) GetFreeOverIO(NET_RECV_POSTED);
					
                    if (pPerIoData==NULL)
                    { OfflinePlayer::Transport::SharedAdapter().EndCompletion(transportLease); continue; }

                    const OfflinePlayer::Transport::PostOutcome receive=OfflinePlayer::Transport::Receive(
                        m_pClientManager,dwClient,m_pClientManager->GetSocket(dwClient),
                        pPerIoData,&dwRcvBytes,&Flags);
                    if (!receive.completionExpected)
                    {
                        OfflinePlayer::Transport::ReleaseCompletionIO(m_pClientManager,transportLease,pPerIoData);
                        if (!receive.suppressed) CloseClient(dwClient);
                    }
				}
				break;
			// พฒฑโ ฟฯทแ ล๋บธ ภฯถง...
			case NET_SEND_POSTED :
				// รั บธณฝ นูภฬฦฎผ๖				
				dwSndBytes = dwByteTrans + pPerIoData->dwSndBytes;
				// พฒฑโ ฟฯทแตส
				if (dwSndBytes >= pPerIoData->dwTotalBytes)
				{
					//releaseSendIO( dwClient, pPerIoData );
					OfflinePlayer::Transport::ReleaseCompletionIO(m_pClientManager,transportLease,pPerIoData);
				}
				else // พฒฑโ ฟฯทแตวม๖ พสภฝ ณฒภบ นูภฬฦฎธฆ ภผ
				{
					CConsoleMessage::GetInstance()->Write( 
														_T("ERROR:WorkProc have bytes, not send completed"));
					
					pPerIoData->dwSndBytes  = dwSndBytes; // บธณฝ นูภฬฦฎผ๖ พ๗ตฅภฬฦฎ
					pPerIoData->DataBuf.buf = pPerIoData->Buffer + dwSndBytes; // บธณปพ฿วา ตฅภฬลธ ฦ๗ภฮลอ พ๗ตฅภฬฦฎ				
					dwSndBytes              = (DWORD) pPerIoData->dwTotalBytes - dwSndBytes; // บธณปพ฿วา นูภฬฦฎผ๖ พ๗ตฅภฬฦฎ				
					pPerIoData->DataBuf.len = (u_long) dwSndBytes; // น๖ฦฑๆภฬ พ๗ตฅภฬฦฎ
					
					// ภผฟไรป
					const OfflinePlayer::Transport::PostOutcome sent=OfflinePlayer::Transport::Send(
                        m_pClientManager,dwClient,m_pClientManager->GetSocket(dwClient),
                        pPerIoData,dwSndBytes,m_hIOServer,transportLease.tracked ? &transportLease : NULL);
                    if (!sent.completionExpected)
                        OfflinePlayer::Transport::ReleaseCompletionIO(m_pClientManager,transportLease,pPerIoData);
                    nRetCode=sent.accepted || sent.suppressed ? NET_OK : NET_ERROR;
					if (nRetCode == NET_ERROR) // case 9
					{
						CloseClient(dwClient);
						CConsoleMessage::GetInstance()->Write( _T("WorkProc case 9 %d"), dwClient);
					}
				}
				break;
			default : // case 10				
                OfflinePlayer::Transport::ReleaseCompletionIO(m_pClientManager,transportLease,pPerIoData);
				CloseClient(dwClient);
				CConsoleMessage::GetInstance()->Write( _T("WorkProc case 10 %d"), dwClient);
				break;
			}
            OfflinePlayer::Transport::SharedAdapter().EndCompletion(transportLease);
			if( !m_bUseEventThread ) 
				Sleep( 0 );
		}
		// ServerWorkerThread Running End
		CConsoleMessage::GetInstance()->Write(_T("WorkProc End"));
	}
	__except(RecordExceptionInfo(GetExceptionInformation(), 
				_T("ExceptionAttacher.cpp - AfxWinMain")))
	{
		// Do nothing here - RecordExceptionInfo() has already done
		// everything that is needed. Actually this code won't even
		// get called unless you return EXCEPTION_EXECUTE_HANDLER from
		// the __except clause.
	}
	return 0;
}

// Database thread function
int CAgentServer::DatabaseProc()
{
	__try
	{
		while (m_bUpdateEnd == false)
		{
			CDbExecuter::GetInstance()->ExecuteJob();
			if( !m_bUseEventThread ) 
				Sleep( 0 );
		}

		TRACE(_T("CAgentServer::DatabaseProc\n"));
		CConsoleMessage::GetInstance()->Write(_T("== Database Thread Stopped"));
		return NET_OK;

	}
	__except(RecordExceptionInfo(GetExceptionInformation(), 
				_T("ExceptionAttacher.cpp - AfxWinMain")))
	{
		// Do nothing here - RecordExceptionInfo() has already done
		// everything that is needed. Actually this code won't even
		// get called unless you return EXCEPTION_EXECUTE_HANDLER from
		// the __except clause.
		return NET_ERROR;
	}	
}

// Log Database thread function
int CAgentServer::LogDatabaseProc()
{
	__try
	{
		while (m_bUpdateEnd == false)
		{	
			CLogDbExecuter::GetInstance()->ExecuteJob();
			if( !m_bUseEventThread ) 
				Sleep( 0 );
		}

		TRACE(_T("CAgentServer::LogDatabaseProc\n"));
		CConsoleMessage::GetInstance()->Write(_T("== LogDatabase Thread Stopped"));
		return NET_OK;

	}
	__except(RecordExceptionInfo(GetExceptionInformation(), 
				_T("ExceptionAttacher.cpp - AfxWinMain")))
	{
		// Do nothing here - RecordExceptionInfo() has already done
		// everything that is needed. Actually this code won't even
		// get called unless you return EXCEPTION_EXECUTE_HANDLER from
		// the __except clause.
		return NET_ERROR;
	}
}

// User Database thread function
int CAgentServer::UserDatabaseProc()
{
	__try
	{
		while (m_bUpdateEnd == false)
		{	
			CUserDbExecuter::GetInstance()->ExecuteJob();
			if( !m_bUseEventThread ) 
				Sleep( 0 );
		}

		TRACE(_T("CAgentServer::UserDatabaseProc\n"));
		CConsoleMessage::GetInstance()->Write(_T("== UserDatabase Thread Stopped"));
		return NET_OK;

	}
	__except(RecordExceptionInfo(GetExceptionInformation(), 
				_T("ExceptionAttacher.cpp - AfxWinMain")))
	{
		// Do nothing here - RecordExceptionInfo() has already done
		// everything that is needed. Actually this code won't even
		// get called unless you return EXCEPTION_EXECUTE_HANDLER from
		// the __except clause.
		return NET_ERROR;
	}
}


// User Database thread function
int CAgentServer::WebDatabaseProc()
{
	__try
	{
		while (m_bUpdateEnd == false)
		{
			CWebDbExecuter::GetInstance()->ExecuteJob();
			if( !m_bUseEventThread )
				Sleep( 0 );
		}

		TRACE(_T("CAgentServer::WebDatabaseProc\n"));
		CConsoleMessage::GetInstance()->Write(_T("== WebDatabase Thread Stopped"));
		return NET_OK;

	}
	__except(RecordExceptionInfo(GetExceptionInformation(), 
				_T("ExceptionAttacher.cpp - AfxWinMain")))
	{
		// Do nothing here - RecordExceptionInfo() has already done
		// everything that is needed. Actually this code won't even
		// get called unless you return EXCEPTION_EXECUTE_HANDLER from
		// the __except clause.
		return NET_ERROR;
	}
}
