#include "stdafx.h"
//#include "./DbExecuter.h"
#include "tbb/task_scheduler_init.h"
#include "tbb/blocked_range.h"
#include "tbb/parallel_for.h"
#include "s_CFieldServer.h"
#include "s_CIPFilter.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

#ifndef _RELEASED
#define fRESERVATIONTIME 30.0f
#else
#define fRESERVATIONTIME 0.0f
#endif

/*ufdev anti wpe 15-06-69*/
void CFieldServer::AntiWpeBlockClient( DWORD dwClient, const char* szReason )
{
	if ( dwClient < NET_RESERVED_SLOT || dwClient >= (DWORD) m_pClientManager->GetMaxClient() )
		return;

	m_pClientManager->WritePacketLog( dwClient );

	const char* szChaName = NULL;
	DWORD dwGaeaID = m_pClientManager->GetGaeaID( dwClient );
	if ( dwGaeaID != GAEAID_NULL )
	{
		PGLCHAR pChar = GLGaeaServer::GetInstance().GetChar( dwGaeaID );
		if ( pChar )
			szChaName = pChar->m_szName;
	}
	m_pClientManager->WriteWpeList( dwClient, szChaName, szReason );

	char* szIP = m_pClientManager->GetClientIP( dwClient );
	if ( szIP && szIP[0] && WPE_REASON_BLOCKS_IP( szReason ) )
		CIPFilter::GetInstance()->AddIPBlock( std::string( szIP ), true );

	CloseClient( dwClient );
}

int CFieldServer::ListenProc(void)
{
	__try
	{
		TRACE(_T("in s_CFieldServerThread.cpp  CFieldServer::ListenProc\n"));
	
		LPPER_IO_OPERATION_DATA IOData = NULL;
		HANDLE	hRetCode       = NULL;		
		DWORD	dwRecvNumBytes = 0;
		DWORD	Flags          = 0;		
		int		nClientNumber  = 0;
		DWORD   dwClient       = 0;
		int		nRetCode       = 0;
		SOCKET	Accept;

		while (m_bIsRunning)
		{
			Accept = ::WSAAccept( m_sServer, NULL, NULL, NULL, 0 );
			if ( Accept == INVALID_SOCKET )
			{
				nRetCode = ::WSAGetLastError();
				CConsoleMessage::GetInstance()->Write( _T("ERROR:WSAAccept %d"), nRetCode );
				if (nRetCode == WSAENOTSOCK || nRetCode == WSAEINTR)
				{
					break;
				}
				else
				{
					continue;
				}
			}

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

			///////////////////////////////////////////////////////////////////////
			// Create per-handle data information structure to associate with the socket
			nClientNumber = m_pClientManager->GetFreeClientID(); // Get free client slot number
			if (nClientNumber == NET_ERROR) 
			{
				/*
				LINGER      lingerStruct;     
				lingerStruct.l_onoff  = 1;  
				lingerStruct.l_linger = 5;
				nRetCode = ::setsockopt(Accept, 
										SOL_SOCKET, 
										SO_LINGER, 
										(char *) &lingerStruct, 
										sizeof(lingerStruct));
				*/
				CConsoleMessage::GetInstance()->Write(_T("INFO:Reached Max Client Number"));
				//::shutdown(Accept, SB_BOTH);
				::closesocket(Accept);
				continue;
			}
			
			dwClient = (DWORD) nClientNumber;

			// Set client information
			// ลฌถ๓ภฬพ๐ฦฎภว ip, port, มขผำฝรฐฃภป ฑโทฯวิ.
			if ( m_pClientManager->SetAcceptedClient(dwClient, Accept) == NET_ERROR )
			{
				//CloseClient( dwClient );
				//::shutdown(Accept, SB_BOTH);
				//int nRetCode = ::closesocket(Accept);
				//if (nRetCode == SOCKET_ERROR)
				//{
				//	nRetCode = ::WSAGetLastError();
				//	CConsoleMessage::GetInstance()->Write(
				//		                               _T("CNetUser::SetAcceptedClient closesocket %d"),
				//		                               nRetCode);
				//}
				m_pClientManager->ReleaseClientID( dwClient );
				continue;
			}
			
			// Block ตศ มึผาถ๓ธ้
			// ฟฌฐแภป มพทแฝรลฒดู.
			//if ( SERVER_UTIL::CAddressChecker::GetInstance()->isBlock( m_pClientManager->GetClientIP(dwClient), timeGetTime() ) == true )
			//{
			//	CloseClient(dwClient);
			//	continue;
			//}

			// Associate the accepted socket with the completion port
			hRetCode = ::CreateIoCompletionPort(
							(HANDLE) Accept, 
							m_hIOServer, 
							(DWORD) nClientNumber, 
							0 );

			if (hRetCode == NULL) 
			{
				CConsoleMessage::GetInstance()->Write(_T("CreateIoCompletionPort Error"));
				CloseClient(dwClient);
				continue;
			}

			//if( !m_pClientManager->IsOnline( NET_RESERVED_SESSION ) )
			//{
			//	SessionConnectSndSvrInfo();
			//}

			//if( m_pClientManager->IsOnline( NET_RESERVED_SESSION ) )
			//{
				// ผผผวผญน๖ฟก ว๖ภ็ มขผำภฺผ๖ ภผ
				SessionSndSvrCurState();
			//}
			
			// Start processing I/O on ther accepted socket
			// First WSARecv, TCP/IP Send 8 bytes (ignored byte)
			// Client น๖ภ มคบธธฆ นดยดู.
			dwRecvNumBytes = sizeof( NET_MSG_GENERIC );
	        
			//IOData = getRecvIO( nClientNumber );
			IOData = (LPPER_IO_OPERATION_DATA) GetFreeOverIO(NET_RECV_POSTED);

			if (IOData == NULL)
			{
				CloseClient( (DWORD) nClientNumber );
				continue;
			}

			IOData->dwRcvBytes		= 0;
			IOData->dwTotalBytes	= dwRecvNumBytes;
			// Head receive mode
			m_pClientManager->SetNetMode( (DWORD) nClientNumber, NET_PACKET_HEAD );
			
			// Agent ผญน๖ฟอ ล๋ฝลฟกดย พฯศฃศญ มฆฐล
			//if (!m_pClientManager->IsAgentSlot(nClientNumber))
			//	MsgSndCryptKey(nClientNumber); // Send crypt key
					
            const OfflinePlayer::Transport::PostOutcome received=OfflinePlayer::Transport::Receive(
                m_pClientManager,dwClient,Accept,IOData,&dwRecvNumBytes,&Flags);
            if (!received.completionExpected)
            { ReleaseOperationData(IOData); CloseClient(dwClient); continue; }

			if( !m_bUseEventThread ) Sleep( 0 );
		}
		// ServerAcceptThread Running End
		CConsoleMessage::GetInstance()->Write(_T("ListenProc End"));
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

namespace PROFILE
{
	void DumpOutputToNon ();
};

int CFieldServer::Update()
{
	// CString strLog;

	__try
	{
		TRACE(_T("in s_CFieldServerThread.cpp  CFieldServer::UpdateProc\n"));

		DWORD dwMaxClient       = 0;

		DWORD dwTimeTemp		= timeGetTime();
		DWORD dwTimeS           = timeGetTime();
		DWORD dwFPSUdateTime		= /*3000*/FPS_UPDATE_TIME;

		m_dwHeartBeatStart1 = dwTimeS;
		m_dwHeartBeatStart2 = dwTimeS;
		m_dwHeartBeatTime   = dwTimeS;
		m_dwFrameTime		= dwTimeS;
		m_bUpdateEnd		= false;

		m_dwFrameCount		= 0;

		float fOldAppTime = 0, fAppTime = 0, fElapsTime = 0;
		fOldAppTime = DXUtil_Timer ( TIMER_GETAPPTIME );

		// Event นๆฝฤภว Threadธฆ ภงวั บฏผ๖
		DWORD dwNewWaitTime = 0;
		DWORD dwReturn = 0;
		DWORD dwNewTime = 0;
		DWORD dwUpdateFrameTime = 0;

		// Sleep นๆฝฤภว Threadธฆ ภงวั บฏผ๖
		double fBeforeTime = 0.0f;
		double fCurrentTime = 0.0f;
		double fTimeDelta = 0.0f;

		//	DEBUG : วมทฮฦฤภฯธต รสฑโศญ.
		PROFILE_INIT();

		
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
				// ว๖ภ็ ฝรฐฃภป พ๒พ๎ฟศ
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

			PROFILE_BLOCKSTART();
			PROFILE_BEGIN("PROFILE_BLOCKSTART");

			///////////////////////////////////////////////////////////////////////
			// ภฏศ ลฌถ๓ภฬพ๐ฦฎ ID มคธฎ.
			m_pClientManager->ResetPreSleepCID ();

			
			PROFILE_BEGIN("Messge Queue");

			///////////////////////////////////////////////////////////////////////
			// นภบ ธฝรม๖ต้ภป รณธฎวัดู.
			RecvMsgProcess();
			PROFILE_END("Messge Queue");
			

			PROFILE_BEGIN("DxFieldInstance::FrameMove");
			{				
				// Update Gaea Server
				HRESULT hr = DxFieldInstance::FrameMove();
				if ( hr!=S_FALSE ) m_dwFrameCount++;
			}
			PROFILE_END("DxFieldInstance::FrameMove");

			PROFILE_BEGIN("Message Send Final");
			{
				m_pClientManager->SendClientFinal();
			}
			PROFILE_END("Message Send Final");

			PROFILE_END("PROFILE_BLOCKSTART");
			PROFILE_BLOCKEND();

			///////////////////////////////////////////////////////////////////////
			// วฯฦฎบ๑ฦฎ รผลฉธฆ วัดู.
			FieldSrvHeartBeatCheck( dwFPSUdateTime );

			///////////////////////////////////////////////////////////////////////
			// ว๖ภ็ ผญน๖ภว ป๓ลยธฆ วมธฐฦฎ วัดู.
			PrintDebugMsg( dwFPSUdateTime );

			fAppTime    = DXUtil_Timer ( TIMER_GETAPPTIME ); //	ว๖ภ็ ฝรฐฃ.
			fElapsTime  = fAppTime - fOldAppTime;			 //	ธฝรม๖ รณธฎ รึด๋ ม๖ฟฌ ฝรฐฃ.
			fOldAppTime = fAppTime;							 //	ภฬภฝรฐฃ ภ๚ภๅ.

			

			if ( m_bReservationServerStop )
			{
				m_fReservationtime += fElapsTime;

				if ( m_fReservationtime > fRESERVATIONTIME )
				{
					PostMessage( m_hWnd, WM_FINALCLEANUPFINISH, 0, 0 );
					m_bReservationServerStop = false;
				}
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

int CFieldServer::UpdateProc()
{
	int returnValue = 0;
	BOOL bUseIntelTBB = GLGaeaServer::GetInstance().GetUseIntelTBB();
	if( bUseIntelTBB )
	{
		// ภฺตฟภธทฮ cpu ฐนผ๖ พ๒พ๎ฟภดย บฮบะ
		int threads = tbb::task_scheduler_init::automatic;
		tbb::task_scheduler_init Init(threads);
		returnValue = Update();
	}else{
		returnValue = Update();
	}


	return returnValue;
}

int CFieldServer::WorkProc()
{
	__try
	{
		TRACE(_T("in s_CFieldServerThread.cpp  CFieldServer::WorkProc\n"));

		PER_IO_OPERATION_DATA* pPerIoData = NULL;
		DWORD dwSndBytes                  = 0;
		DWORD dwRcvBytes                  = 0;
		DWORD dwByteTrans                 = 0;
		DWORD dwFlags                     = 0;
		ULONG_PTR dwClient                    = static_cast<ULONG_PTR>(-1);
		int	  nRetCode                    = 0;
		DWORD nLastError                  = 0;
		
		DWORD dwMaxClient = m_pClientManager->GetMaxClient();
		NET_MSG_GENERIC* pNmg = NULL;
        OfflinePlayer::Transport::CompletionLease transportLease;

		while (m_bIsRunning)
		{
			// Wait for I/O to complete on any socket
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
			
			// Illegal Message Skip, ภ฿ธ๘ตศ ธฝรม๖
			if ((dwClient < 0) || (dwClient >= dwMaxClient))
			{
				CConsoleMessage::GetInstance()->Write(_T("WorkProc case 1 %d"), dwClient);
				OfflinePlayer::Transport::SharedAdapter().EndCompletion(transportLease);
				continue;
			}
			
			/*
			if (nRetCode == 0)
			{
				if (pPerIoData == NULL) // Time to exit, stop thread
				{
					CConsoleMessage::GetInstance()->Write(C_MSG_FILE_CONSOLE, _T("WorkProc case 2 %d"), dwClient);
					return 0;
				}
				else // ฐญมฆมพทแ PerIoData != NULL && nRetCode == 0 && dwByteTrans == 0
				{
					m_pIOCP->Release(pPerIoData);
					CConsoleMessage::GetInstance()->Write(C_MSG_FILE_CONSOLE, _T("WorkProc case 3 %d"), dwClient);
					CloseClient(dwClient);				
					OfflinePlayer::Transport::SharedAdapter().EndCompletion(transportLease);
					continue;
				}
			}
			else // (nRetCode != 0)
			{
				if (pPerIoData == NULL) // ลฌถ๓ภฬพ๐ฦฎฐก ฐญมฆ มพทแว฿ภปถง...
				{ 
					// PostQueuedCompletionStatus post an I/O packet with 
					// a NULL CompletionKey (or if we get one for any reason).
					// It is time to exit.
					CConsoleMessage::GetInstance()->Write(C_MSG_FILE_CONSOLE, _T("WorkProc case 4 %d"), dwClient);
					CloseClient(dwClient);					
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
				nLastError = GetLastError();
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
			if (dwByteTrans == 0 &&
				(pPerIoData->OperationType == NET_RECV_POSTED || 
				pPerIoData->OperationType == NET_SEND_POSTED))
			{
				// Client Closed. Bytes Transferred 0
				m_pIOCP->Release(pPerIoData);
				CloseClient(dwClient);
				CConsoleMessage::GetInstance()->Write(C_MSG_FILE_CONSOLE, _T("WorkProc case 5 %d"), dwClient);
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
						pNmg = (NET_MSG_GENERIC*) m_pClientManager->getRcvMsg(dwClient,dwClient<NET_RESERVED_SLOT ? FALSE : TRUE);
						if (NULL == pNmg || 0 == dwClient) {
							break;
						} else {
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
										PGLCHAR pChar = GLGaeaServer::GetInstance().GetChar( dwGaeaID );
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
					//releaseRecvIO( dwClient, pPerIoData ); // OverlappedIO ธธ๐ธฎ นศฏ
					OfflinePlayer::Transport::ReleaseCompletionIO(m_pClientManager,transportLease,pPerIoData); // OverlappedIO ธธ๐ธฎ นศฏ
					
					dwRcvBytes = sizeof(NET_MSG_GENERIC);
					//pPerIoData = getRecvIO( dwClient );
					pPerIoData = (LPPER_IO_OPERATION_DATA) GetFreeOverIO(NET_RECV_POSTED);

                    if (pPerIoData==NULL)
                    { OfflinePlayer::Transport::SharedAdapter().EndCompletion(transportLease); continue; }
					
					// WSARecv ฟไรป
                    const OfflinePlayer::Transport::PostOutcome receive=OfflinePlayer::Transport::Receive(
                        m_pClientManager,dwClient,m_pClientManager->GetSocket(dwClient),
                        pPerIoData,&dwRcvBytes,&dwFlags);
                    if (!receive.completionExpected)
                    {
                        OfflinePlayer::Transport::ReleaseCompletionIO(m_pClientManager,transportLease,pPerIoData);
                        if (!receive.suppressed) CloseClient(dwClient);
                    }
				}
				break;
			// พฒฑโ ฟฯทแ ล๋บธ ภฯถง...
			case NET_SEND_POSTED :
				dwSndBytes = dwByteTrans + pPerIoData->dwSndBytes; // รั บธณฝ นูภฬฦฎผ๖				
				if (dwSndBytes >= pPerIoData->dwTotalBytes) // พฒฑโ ฟฯทแตส
				{	
					//releaseSendIO( dwClient, pPerIoData );
					OfflinePlayer::Transport::ReleaseCompletionIO(m_pClientManager,transportLease,pPerIoData);
				}
				else // พฒฑโ ฟฯทแตวม๖ พสภฝ ณฒภบ นูภฬฦฎธฆ ภผ
				{
					CConsoleMessage::GetInstance()->Write("ERROR:WorkProc Write Incompleted");
					
					pPerIoData->dwSndBytes  = dwSndBytes; // บธณฝ นูภฬฦฎผ๖ พ๗ตฅภฬฦฎ					
					pPerIoData->DataBuf.buf = pPerIoData->Buffer + dwSndBytes; // บธณปพ฿วา ตฅภฬลธ ฦ๗ภฮลอ พ๗ตฅภฬฦฎ					
					dwSndBytes              = pPerIoData->dwTotalBytes - dwSndBytes; // บธณปพ฿วา นูภฬฦฎผ๖ พ๗ตฅภฬฦฎ					
					pPerIoData->DataBuf.len = (u_long) dwSndBytes; // น๖ฦฑๆภฬ พ๗ตฅภฬฦฎ
					// ภผฟไรป					
					const OfflinePlayer::Transport::PostOutcome sent=OfflinePlayer::Transport::Send(
                        m_pClientManager,dwClient,m_pClientManager->GetSocket(dwClient),
                        pPerIoData,dwSndBytes,m_hIOServer,transportLease.tracked ? &transportLease : NULL);
                    if (!sent.completionExpected)
                        OfflinePlayer::Transport::ReleaseCompletionIO(m_pClientManager,transportLease,pPerIoData);
                    nRetCode=sent.accepted || sent.suppressed ? NET_OK : NET_ERROR;
					if (nRetCode == NET_ERROR)
					{
						CloseClient(dwClient);
						CConsoleMessage::GetInstance()->Write(_T("WorkProc case 9 %d"), dwClient);
					}
				}
				break;
			default :
                OfflinePlayer::Transport::ReleaseCompletionIO(m_pClientManager,transportLease,pPerIoData);
				CloseClient(dwClient);
				CConsoleMessage::GetInstance()->Write(_T("WorkProc case 10 %d"), dwClient);
				break;
			}	
            OfflinePlayer::Transport::SharedAdapter().EndCompletion(transportLease);
			if( !m_bUseEventThread ) Sleep( 0 );
		}
		// ServerWorkerThread Running End
		CConsoleMessage::GetInstance()->Write("WorkProc End");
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

/////////////////////////////////////////////////////////////////////////////
int CFieldServer::DatabaseProc()
{
	__try
	{
		TRACE(_T("in s_CFieldServerThread.cpp CFieldServer::DatabaseProc\n"));
		while (m_bIsRunning)
		{	
			CDbExecuter::GetInstance()->ExecuteJob();
			if( m_bUseEventThread )	Sleep( 0 );
		}

		TRACE("CFieldServer::DatabaseProc() End \n");
		CConsoleMessage::GetInstance()->Write("== Database Theread stooped");
		return NET_OK;
		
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

///////////////////////////////////////////////////////////////////////////////
int CFieldServer::LogDatabaseProc()
{
	__try
	{
		TRACE(_T("in s_CFieldServerThread.cpp CFieldServer::LogDatabaseProc\n"));
		while (m_bIsRunning)
		{	
			CLogDbExecuter::GetInstance()->ExecuteJob();
			if( !m_bUseEventThread ) Sleep( 0 );
		}

		TRACE("CFieldServer::LogDatabaseProc() End \n");
		CConsoleMessage::GetInstance()->Write("== Log Database Theread stopped");
		return NET_OK;
		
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

/////////////////////////////////////////////////////////////////////////////
int CFieldServer::UserDatabaseProc()
{
	return 0;
	/*
	__try
	{
		TRACE(_T("in s_CFieldServerThread.cpp CFieldServer::UserDatabaseProc\n"));
		while (m_bIsRunning)
		{	
			CUserDbExecuter::GetInstance()->ExecuteJob();
			Sleep( 1 );
		}

		TRACE("CFieldServer::UserDatabaseProc() End \n");
		CConsoleMessage::GetInstance()->Write("== User Database Theread stopped");
		return NET_OK;
		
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
	*/
}
