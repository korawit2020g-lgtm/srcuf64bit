///////////////////////////////////////////////////////////////////////////////
// s_CClientManager.cpp
//
// * History
// 2002.05.30 jgkim Create
// 2003.02.12 jgkim Message buffering
//
// Copyright(c) Mincoms. All rights reserved.                 
// 
// * Note 
// 
///////////////////////////////////////////////////////////////////////////////

#include "stdafx.h"
#include "s_CClientManager.h"
#include "s_CConsoleMessage.h"
#include "s_CIPFilter.h"
#include "GLGaeaServer.h"
#include "../Lib_Engine/DxCommon/DebugSet.h"

namespace OfflinePlayer { namespace Transport {
namespace { Adapter g_transportAdapter; }
Adapter& SharedAdapter() { return g_transportAdapter; }
bool FinalizeIdentity(CClientManager* manager,UInt32 slot,CNetUser* user)
{
    manager->IPRemoveClient(user->GetIP(),slot);
    return user->CloseClient()==NET_OK;
}
PostOutcome Receive(CClientManager* manager,UInt32 slot,SOCKET socket,
    LPPER_IO_OPERATION_DATA io,DWORD* bytes,DWORD* flags)
{
    EndpointKey key;
    if (SharedAdapter().CaptureEndpoint(manager,slot,key))
        return SharedAdapter().PostReceive(key,io,bytes,flags);
    PostOutcome result;
    if (SharedAdapter().Enabled(manager) && slot>=NET_RESERVED_SLOT) return result;
    const int status=::WSARecv(socket,&io->DataBuf,1,bytes,flags,&io->Overlapped,NULL);
    result.error=status==SOCKET_ERROR ? ::WSAGetLastError() : 0;
    result.accepted=status!=SOCKET_ERROR || result.error==WSA_IO_PENDING;
    result.completionExpected=result.accepted;
    return result;
}
PostOutcome Send(CClientManager* manager,UInt32 slot,SOCKET socket,
    LPPER_IO_OPERATION_DATA io,DWORD bytes,HANDLE port,CompletionLease* continuation)
{
    EndpointKey key;
    if (SharedAdapter().CaptureEndpoint(manager,slot,key))
        return SharedAdapter().PostSend(key,io,bytes,port,continuation);
    PostOutcome result;
    if (SharedAdapter().Enabled(manager) && slot>=NET_RESERVED_SLOT) return result;
    const int status=::WSASend(socket,&io->DataBuf,1,&bytes,0,&io->Overlapped,NULL);
    result.error=status==SOCKET_ERROR ? ::WSAGetLastError() : 0;
    result.accepted=status!=SOCKET_ERROR || result.error==WSA_IO_PENDING;
    result.completionExpected=result.accepted;
    if (!result.accepted)
        result.completionExpected=!!::PostQueuedCompletionStatus(port,0,slot,&io->Overlapped);
    return result;
}
void ReleaseCompletionIO(CClientManager* manager,CompletionLease& lease,LPPER_IO_OPERATION_DATA io)
{
    if (!io) return;
    if (!lease.tracked || lease.retired || &io->Overlapped!=lease.operation.overlapped ||
        SharedAdapter().RetireCompletion(lease))
        manager->ReleaseOperationData(io);
}
} }

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

/*ufdev fix packet login*/
const DWORD CClientManager::LOGIN_RATE_WINDOW_MS = 10000;         
const int CClientManager::LOGIN_RATE_MAX_PER_IP = 10;
const DWORD CClientManager::LOGIN_RATE_GLOBAL_WINDOW_MS = 1000;
const int CClientManager::LOGIN_RATE_MAX_GLOBAL = 30;
const DWORD CClientManager::RATE_LIMIT_DENY_WINDOW_MS = 300000;    // 5 min
const int CClientManager::RATE_LIMIT_DENY_BLOCK_THRESHOLD = 20;

CClientManager::CClientManager(
	int nMaxClient,
	COverlapped* pSendIOCP,
	COverlapped* pRecvIOCP,
	HANDLE hIOServer)
	: m_pClient(NULL)
	, m_nMaxClient(nMaxClient)
	, m_hIOServer(hIOServer)
	//, m_pSendIOCP(NULL)
	//, m_pRecvIOCP(NULL)
	, m_pSendIOCP(pSendIOCP)
	, m_pRecvIOCP(pRecvIOCP)
	, m_dwInPacketCount(0) //< ????? ?? ??? ????
	, m_dwInPacketSize(0) //< ????? ?? ??? ??????
	, m_dwOutPacketCount(0) //< ????? ?? ??? ????
	, m_dwOutPacketSize(0) //< ????? ?? ??? ??????
	, m_dwOutCompressCount(0) //< ????? ?? ???? ??? ????
	, m_dwOutCompressSize(0) //< ????? ?? ???? ??? ???
	, m_wClientIPMax(0) //iplimit
	, m_llDenyNum(0) //iplimit

	/*dmk14 blocker*/
	, bBlockCMD(false)
	
{
	//m_pRecvIOCP = new COverlapped(m_nMaxClient);
	//m_pSendIOCP = new COverlapped(m_nMaxClient * 3);

	srand((unsigned) time(NULL));
	m_pClient = new CNetUser[m_nMaxClient];

	for ( int i=NET_RESERVED_SLOT; i<m_nMaxClient; ++i )	
	{
		m_deqSleepCID.push_back(i);
		m_mapSleepCID[i] = TRUE;
	}

	m_vecSleepCID.reserve( m_nMaxClient );

	m_vecConnectIP.clear();

	//iplimit
	m_mapClientIP.clear();
	m_setExcludeIP.clear();

	/*ufdev fix packet login*/
	m_mapIPConnectTime.clear();
	m_deqGlobalConnectTime.clear();
	m_mapIPRateLimitDenyTime.clear();

	/*dmk14 blocker*/
	m_mapClientIP_BLOCK.clear();
}

CClientManager::~CClientManager()
{
	// close all client socket
	// CloseAllClient();
	// Memory Free Client information
	if ( m_pClient != NULL )
	{	
		LockOn();
		SAFE_DELETE_ARRAY(m_pClient);
		LockOff();
	}


	//SAFE_DELETE( m_pRecvIOCP );
	//SAFE_DELETE( m_pSendIOCP );

	//iplimit
	m_mapClientIP.clear();
	m_setExcludeIP.clear();

	/*ufdev fix packet login*/
	m_mapIPConnectTime.clear();
	m_deqGlobalConnectTime.clear();
	m_mapIPRateLimitDenyTime.clear();
}

CRYPT_KEY CClientManager::GetNewCryptKey()
{
	CRYPT_KEY ck;
	// ck.nKeyDirection	= rand() % 2 + 1; // Direction Left or Right	
	// ck.nKey				= rand() % 5 + 2; // Shift amount	

	ck.nKeyDirection	= 1; // Direction Left or Right	
	ck.nKey				= 1; // Shift amount
	return ck;
}

bool CClientManager::IsAccountPass (DWORD dwClient) // ???? ????(login) ?????????? ????.
{
	return m_pClient[dwClient].IsAccountPass();
}

void CClientManager::SetAccountPass (DWORD dwClient, bool bPASS) // ???? ????(login) ??? ????.
{
	m_pClient[dwClient].SetAccountPass(bPASS);
}


CRYPT_KEY CClientManager::GetCryptKey(DWORD dwClient)
{
	//assert(dwClient<(DWORD)m_nMaxClient);

	return m_pClient[dwClient].GetCryptKey();
}

void CClientManager::SetCryptKey(DWORD dwClient, CRYPT_KEY ck)
{
	//assert(dwClient<(DWORD)m_nMaxClient);

	m_pClient[dwClient].SetCryptKey(ck);
}

void CClientManager::ResetUserID(DWORD dwClient)
{
	m_pClient[dwClient].ResetUserID();
}

bool CClientManager::IsOnline(DWORD dwClient)
{
	// assert(dwClient<(DWORD)m_nMaxClient);
	return m_pClient[dwClient].IsOnline();
}

bool CClientManager::IsOffline(DWORD dwClient)
{
	// assert(dwClient<(DWORD)m_nMaxClient);
	return m_pClient[dwClient].IsOffline();
}

// GetFreeClientID
// Return the free client slot
int	CClientManager::GetFreeClientID(int nType)
{	
	LockOn();
	if (m_deqSleepCID.empty())
	{		
		LockOff();
		// Reached Max Client Error ??????? ???????? m_vecSleepCID queue?? ????? ??
		ResetPreSleepCID();
		return NET_ERROR;
	}
	else
	{		
		int nClient = m_deqSleepCID.front();
		m_deqSleepCID.pop_front();		
		// assert ( !m_pClient[nClient].IsOnline() );
		m_mapSleepCID.erase( m_mapSleepCID.find(nClient) );
		m_pClient[nClient].SetOnLine();	

		LockOff();
		return nClient;		
	}
}

//	Note : ???? ???????? ?????? ?????.
//
void CClientManager::ConnectIPCheck(char *pszIP)
{
	LockOn();
	UINT i, iSameIPCount = 0;
	for( i = 0; i < m_vecConnectIP.size(); i++ )
	{
		if( pszIP == m_vecConnectIP[i] )
		{
			iSameIPCount++;
		}
	}

	if( iSameIPCount >= 10 )
	{
		CConsoleMessage::GetInstance()->Write( _T( "ERROR:Connect Same IP %s"), pszIP );

		for( i = 0; i < m_vecConnectIP.size(); i++ )
		{
			if( pszIP == m_vecConnectIP[i] )
			{
				m_vecConnectIP.erase( m_vecConnectIP.begin() + i );
				i--;
			}
		}
	}else{
		m_vecConnectIP.push_back(pszIP);
		if( m_vecConnectIP.size() > 30 )
			m_vecConnectIP.erase( m_vecConnectIP.begin() );
	}


	LockOff();

	//return NET_OK;
	

}

//	Note : ???? ??????? ID?? ???? ??????? ???. ( ??????? ID?? ???? ????? ????. )
//
void CClientManager::ResetPreSleepCID()
{
    std::vector<OfflinePlayer::Transport::ReleasedSlot> released;
    OfflinePlayer::Transport::SharedAdapter().Pump(this,released);
    for (size_t completed=0;completed<released.size();++completed)
        if (released[completed].recycle) ReleaseClientID(released[completed].slot);
	LockOn();
	int nTemp = -1;
	size_t vecSize = m_vecSleepCID.size();
	for ( size_t i = 0; i < vecSize; ++i )
	{
		if (nTemp != m_vecSleepCID[i] )
		{
			if( m_mapSleepCID.count(m_vecSleepCID[i]) == 0 )
			{
				m_deqSleepCID.push_back(m_vecSleepCID[i]);
				m_mapSleepCID.insert( std::make_pair( m_vecSleepCID[i], TRUE ) );

				nTemp = m_vecSleepCID[i];
			}else{
				CConsoleMessage::GetInstance()->Write( _T( "ERROR:Already CloseClient %d"), m_vecSleepCID[i] );
			}
		}else{
			CConsoleMessage::GetInstance()->Write( _T( "INFO:ResetPreSleepCID Error SleepCID %d" ), m_vecSleepCID[i] );
		}
	}
	m_vecSleepCID.clear();	
	LockOff();
}

int CClientManager::GetMaxClient()
{
	return m_nMaxClient;
}

// ????????? ??? ?????????? ????
// ????????? ip, port, ???????? ?????.
int CClientManager::SetAcceptedClient(DWORD dwClient, SOCKET sSocket)
{
	int nRetCode = 0;

	CNetUser* pData = (CNetUser*) (m_pClient+dwClient);
	
	if (pData == NULL)	return NET_ERROR;

	if (pData->SetAcceptedClient(sSocket) == NET_OK)
	{
        if (dwClient>=NET_RESERVED_SLOT && OfflinePlayer::Transport::SharedAdapter().Enabled(this) &&
            !OfflinePlayer::Transport::SharedAdapter().Bind(this,dwClient,pData,true))
        { pData->CloseClient(); return NET_ERROR; }
		//iplimit
		/*ufdev fix packet login*/
		IPAddClient( pData->GetIP(), dwClient ); 

		CConsoleMessage::GetInstance()->WriteConsole(
			_T("(Client ID:%d) (%s:%d)"),
			dwClient,
			pData->GetIP(),
			pData->GetPort() );
		return NET_OK;
	}
	else
	{
		CConsoleMessage::GetInstance()->Write(
			_T("Accept Client Failed (Client ID:%d) (%s:%d)"),
			dwClient,
			pData->GetIP(),
			pData->GetPort() );
		return NET_ERROR;
	}
}

void CClientManager::CloseAllClient()
{
	int nMaxClient = 0;
	int i = 0;
	nMaxClient = m_nMaxClient;

	for (i=0; i<nMaxClient; i++)
	{
		CloseClient(i);
	}
}


//! CloseClient
//! Close client socket 
//bool CClientManager::CloseClient(
//	DWORD dwClient )
//{
//	int nResult = 0;
//
//	if ( true == m_pClient[dwClient].CloseClient() )
//	{
//		if ( dwClient >= NET_RESERVED_SLOT )
//		{
//			LockOn();
//			m_vecSleepCID.push_back( dwClient );
//			LockOff();			
//		}
//
//		return true;
//	}
//
//	return false;
//}

//! CloseClient
//! Close client socket 
int CClientManager::CloseClient(DWORD dwClient, bool bOnlineCheck)
{	
    OfflinePlayer::Transport::EndpointKey endpoint;
    if (OfflinePlayer::Transport::SharedAdapter().CaptureEndpoint(this,dwClient,endpoint))
    {
        OfflinePlayer::Transport::SharedAdapter().RequestClose(this,dwClient);
        return NET_OK;
    }
	int nResult = 0;

	LockOn();
	if ( m_pClient[dwClient].IsOnline() || bOnlineCheck == FALSE )
	{
		//iplimit
		IPRemoveClient( m_pClient[dwClient].GetIP(), dwClient );

		// ?????? ?????.
		nResult = m_pClient[dwClient].CloseClient();

		// ??????? ????? ???????? ???? ????.
		if ( dwClient >= NET_RESERVED_SLOT )
		{
			m_vecSleepCID.push_back( dwClient );
		}
	}
	LockOff();

	return nResult;
}

int CClientManager::ReleaseClientID( DWORD dwClient )
{
	LockOn();
	if (dwClient >= NET_RESERVED_SLOT)
	{
		m_vecSleepCID.push_back(dwClient);

		LockOff();
		return NET_OK;
	}
	else
	{
		LockOff();
		return NET_ERROR;
	}
}

void CClientManager::Reset(DWORD dwClient)
{
    OfflinePlayer::Transport::EndpointKey endpoint;
    if (OfflinePlayer::Transport::SharedAdapter().CaptureEndpoint(this,dwClient,endpoint))
    { OfflinePlayer::Transport::SharedAdapter().RequestClose(this,dwClient); return; }
	LockOn();
	m_pClient[dwClient].Reset();
	LockOff();
}

//! Return current client number
int	CClientManager::GetCurrentClientNumber(void)
{
	return m_nMaxClient - (int) m_deqSleepCID.size();
}

int CClientManager::GetNetMode(DWORD dwClient)
{
	return m_pClient[dwClient].GetNetMode();
}

void CClientManager::SetNetMode(DWORD dwClient, int nMode)
{
	m_pClient[dwClient].SetNetMode(nMode);
}

char* CClientManager::GetClientIP(DWORD dwClient)
{
	return m_pClient[dwClient].GetIP();
}

USHORT CClientManager::GetClientPort(DWORD dwClient)
{
	return m_pClient[dwClient].GetPort();
}

int	CClientManager::addRcvMsg(DWORD dwClient, 
	                          void* pMsg, 
				              DWORD dwSize)
{
	ASSERT(pMsg);
	// ??????? ??? ?? ????? ???
	m_dwInPacketCount++;
	m_dwInPacketSize += dwSize;
	return m_pClient[dwClient].addRcvMsg(pMsg, dwSize);
}

void* CClientManager::getRcvMsg(DWORD dwClient,bool bClient)

{
	return m_pClient[dwClient].getRcvMsg(bClient);
}

// ??????? ???? ????? ???????
void CClientManager::ResetRcvBuffer(DWORD dwClient)
{
	m_pClient[dwClient].ResetRcvBuffer();
}

SOCKET CClientManager::GetSocket(DWORD dwClient)
{
	return m_pClient[dwClient].GetSOCKET();
}

void CClientManager::CloseSocket(DWORD dwClient)
{
    OfflinePlayer::Transport::EndpointKey endpoint;
    if (OfflinePlayer::Transport::SharedAdapter().CaptureEndpoint(this,dwClient,endpoint))
    { OfflinePlayer::Transport::SharedAdapter().RequestClose(this,dwClient); return; }
	m_pClient[dwClient].CloseSocket();
}

void CClientManager::SendClientFinal()
{
	DWORD dwSendSize = 0;
	for (DWORD dwClient=0; dwClient < (DWORD) m_nMaxClient; ++dwClient)
	{
        OfflinePlayer::Transport::OutboundScope outbound(this,dwClient);
        if (!outbound.Allowed()) continue;
        if (OfflinePlayer::Transport::SharedAdapter().SuppressSend(this,dwClient)) continue;
		dwSendSize = m_pClient[dwClient].getSendSize();
		if (dwSendSize > 0) 
		{
			// ????? ?????? ????
			m_dwOutCompressCount++;
			m_dwOutCompressSize += dwSendSize;
			SendClient2(dwClient, m_pClient[dwClient].getSendBuffer());
		}
	}
}

int	CClientManager::SendClient(DWORD dwClient, LPVOID pBuffer)
{
    OfflinePlayer::Transport::OutboundScope outbound(this,dwClient);
    if (!outbound.Allowed()) return NET_OK;
	if (NULL == pBuffer)	return NET_ERROR;
    if (OfflinePlayer::Transport::SharedAdapter().SuppressSend(this,dwClient)) return NET_OK;
	
	NET_MSG_GENERIC* pNmg = (NET_MSG_GENERIC*) pBuffer;	

	DWORD dwSendSize = pNmg->dwSize;
	m_dwOutPacketCount++;
	m_dwOutPacketSize += dwSendSize;

	int nResult = m_pClient[dwClient].addSendMsg(pNmg, dwSendSize);
	
	switch (nResult) 
	{
	case CSendMsgBuffer::BUFFER_ERROR:
		return NET_ERROR;
		break;

	case CSendMsgBuffer::BUFFER_ADDED:		
		break;

	case CSendMsgBuffer::BUFFER_SEND:
		dwSendSize = m_pClient[dwClient].getSendSize();
		if (dwSendSize > 0) 
		{
			// ????? ?????? ????
			m_dwOutCompressCount++;
			m_dwOutCompressSize += dwSendSize;
			SendClient2(dwClient, m_pClient[dwClient].getSendBuffer());			
		}
		break;

	case CSendMsgBuffer::BUFFER_SEND_ADD:		
		dwSendSize = m_pClient[dwClient].getSendSize();		
		if (dwSendSize > 0) 
		{
			// ????? ?????? ????
			m_dwOutCompressCount++;
			m_dwOutCompressSize += dwSendSize;
			SendClient2(dwClient, m_pClient[dwClient].getSendBuffer());			
			m_pClient[dwClient].addSendMsg(pBuffer, pNmg->dwSize);
		}
		break;

	default:
		return NET_ERROR;
		break;
	}

	return NET_OK;
}

int CClientManager::SendClient2(DWORD dwClient,LPVOID pBuffer)
{
    OfflinePlayer::Transport::OutboundScope outbound(this,dwClient);
    if (!outbound.Allowed()) return NET_OK;
    if (!pBuffer) return NET_ERROR;
    NET_MSG_GENERIC* message=static_cast<NET_MSG_GENERIC*>(pBuffer);
    const DWORD bytes=message->dwSize;
    if (bytes>NET_DATA_BUFSIZE) return NET_ERROR;
    LPPER_IO_OPERATION_DATA io=GetFreeOverIO(NET_SEND_POSTED);
    if (!io) return NET_ERROR;
    CopyMemory(io->Buffer,message,bytes);
    io->dwTotalBytes=bytes;
    return SendClient2(dwClient,io,bytes);
}

int CClientManager::SendClient2(
    DWORD dwClient,LPPER_IO_OPERATION_DATA PerIoData,DWORD dwSize)
{
    OfflinePlayer::Transport::OutboundScope outbound(this,dwClient);
    if (!outbound.Allowed()) { ReleaseOperationData(PerIoData); return NET_OK; }
    PerIoData->OperationType=NET_SEND_POSTED;
    PerIoData->DataBuf.len=static_cast<u_long>(dwSize);
    if (OfflinePlayer::Transport::SharedAdapter().SuppressSend(this,dwClient))
    { ReleaseOperationData(PerIoData); return NET_OK; }
    const SOCKET socket=GetSocket(dwClient);
    if (socket==INVALID_SOCKET)
    { ReleaseOperationData(PerIoData); CloseClient(dwClient); return NET_ERROR; }
    const OfflinePlayer::Transport::PostOutcome result=OfflinePlayer::Transport::Send(
        this,dwClient,socket,PerIoData,dwSize,m_hIOServer);
    if (!result.completionExpected) ReleaseOperationData(PerIoData);
    return result.accepted || result.suppressed ? NET_OK : NET_ERROR;
}

// Agent client-slot metadata.
DWORD CClientManager::GetSlotAgentClient(DWORD dwClient) 
{
	return m_pClient[dwClient].GetSlotAgentClient();
}

// Agent ?????????? Field ???????? ??? ????
DWORD CClientManager::GetSlotAgentField (DWORD dwClient)
{
	return m_pClient[dwClient].GetSlotAgentField();
}

// Field ?????????? Agent ???????? ??? ????
DWORD CClientManager::GetSlotFieldAgent (DWORD dwClient) 
{
	return m_pClient[dwClient].GetSlotFieldAgent();
}

// Field ?????????? Client ???? ??? ????
DWORD CClientManager::GetSlotFieldClient(DWORD dwClient) 
{
	return m_pClient[dwClient].GetSlotFieldClient();
}

// Agent ?????????? Client ???? ??? ????
void CClientManager::SetSlotAgentClient(DWORD dwClient, DWORD dwSlot) 
{
	m_pClient[dwClient].SetSlotAgentClient(dwSlot);
}

// Agent ?????????? Field ???????? ??? ????
void CClientManager::SetSlotAgentField (DWORD dwClient, DWORD dwSlot) 
{
	m_pClient[dwClient].SetSlotAgentField(dwSlot);
}

// Field ?????????? Agent ???????? ??? ????
void CClientManager::SetSlotFieldAgent (DWORD dwClient, DWORD dwSlot) 
{
	m_pClient[dwClient].SetSlotFieldAgent(dwSlot);
}

// Field ?????????? Client ???? ??? ????
void CClientManager::SetSlotFieldClient(DWORD dwClient, DWORD dwSlot) 
{
	m_pClient[dwClient].SetSlotFieldClient(dwSlot);
}

void CClientManager::SetSlotType(DWORD dwClient, DWORD dwType)	
{
	m_pClient[dwClient].SetSlotType(dwType);
}

bool CClientManager::IsClientSlot(DWORD dwClient)
{
	return m_pClient[dwClient].IsClientSlot();
}

bool CClientManager::IsAgentSlot(DWORD dwClient)
{
	return m_pClient[dwClient].IsAgentSlot();
}

bool CClientManager::IsFieldSlot(DWORD dwClient)
{
	return m_pClient[dwClient].IsFieldSlot();
}

DWORD CClientManager::GetSlotType(DWORD dwClient)
{
	return m_pClient[dwClient].GetSlotType();
}

void CClientManager::ResetHeartBeat(DWORD dwClient)
{
	m_pClient[dwClient].ResetHeartBeat();
}

void CClientManager::SetHeartBeat(DWORD dwClient)
{
	m_pClient[dwClient].SetHeartBeat();
}

bool CClientManager::CheckHeartBeat(DWORD dwClient)
{
	return m_pClient[dwClient].CheckHeartBeat();
}

void CClientManager::GspSetUserID( DWORD dwClient, const TCHAR* szGspUserID )
{
	m_pClient[dwClient].GspSetUserID( szGspUserID );
}

TCHAR* CClientManager::GspGetUserID( DWORD dwClient )
{
	return m_pClient[dwClient].GspGetUserID();
}

void CClientManager::SetUserID( DWORD dwClient, const TCHAR* szUserID )
{	
	m_pClient[dwClient].SetUserID( szUserID );
}

TCHAR* CClientManager::GetUserID( DWORD dwClient )
{
	return m_pClient[dwClient].GetUserID();
}

void CClientManager::SetUserNum(DWORD dwClient, INT nUserNum)
{
	m_pClient[dwClient].SetUserNum(nUserNum);
}

void CClientManager::SetLoginTime(DWORD dwClient)
{
	m_pClient[dwClient].SetLoginTime();
}

void CClientManager::SetGaeaID(DWORD dwClient, DWORD dwGaeaID)
{
	m_pClient[dwClient].SetGaeaID(dwGaeaID);
}

/*dmk14 level required gametime*/
void CClientManager::SetGainGameTime( DWORD dwClient, bool bGain )
{
	m_pClient[dwClient].SetGainGameTime( bGain );
}

bool CClientManager::GetGainGameTime( DWORD dwClient )
{
	return m_pClient[dwClient].GetGainGameTime();
}
/*
void CClientManager::SetLastMsgTime(DWORD dwClient, DWORD dwTime)
{
	m_pClient[dwClient].SetLastMsgTime(dwTime);
}
*/

/*
DWORD CClientManager::GetLastMsgTime(DWORD dwClient)
{
	return m_pClient[dwClient].GetLastMsgTime();
}
*/

/*
void CClientManager::SetLastSaveTime(DWORD dwClient, DWORD dwTime)
{
	m_pClient[dwClient].SetLastSaveTime(dwTime);
}
*/

/*
DWORD CClientManager::GetLastSaveTime(DWORD dwClient)
{
	return m_pClient[dwClient].GetLastSaveTime();
}
*/

INT CClientManager::GetLoginTime(DWORD dwClient)
{
	CTime crtTime;
	crtTime = CTime::GetCurrentTime();
	CTimeSpan ts = crtTime - m_pClient[dwClient].GetLoginTime();
	return (INT) ts.GetTotalMinutes();
}

CTime CClientManager::GetLoginTimeEx(DWORD dwClient)
{
	return m_pClient[dwClient].GetLoginTime();	    
}

int CClientManager::GetUserNum(DWORD dwClient) 
{
	if ( dwClient >= (DWORD)m_nMaxClient ) {
		return -1;
	} else {
		return m_pClient[dwClient].GetUserNum();
	}
}

DWORD CClientManager::GetGaeaID(DWORD dwClient)
{
	return m_pClient[dwClient].GetGaeaID();
}




// ??????? ????? ???????? ??????.
bool CClientManager::IsGaming(DWORD dwClient)
{

	// ????? ??????? ????? ID ?? ?????? ?????????
	if (m_pClient[dwClient].IsOnline() && m_pClient[dwClient].GetGaeaID() != GAEAID_NULL && m_pClient[dwClient].GetSlotType() == NET_SLOT_CLIENT)
		return true;
/*
	if (m_pClient[dwClient].IsOnline() && m_pClient[dwClient].GetGaeaID() != GAEAID_NULL )
		return true;
*/
	else
		return false;
}

void CClientManager::SetChaNum(DWORD dwClient, int nChaNum)
{
	m_pClient[dwClient].SetChaNum(nChaNum);
}

int	CClientManager::GetChaNum(DWORD dwClient)
{
	return m_pClient[dwClient].GetChaNum();
}

void CClientManager::SetUserType(DWORD dwClient, int nType)
{
	m_pClient[dwClient].SetUserType(nType);
}

int CClientManager::GetUserType(DWORD dwClient)
{
	return m_pClient[dwClient].GetUserType();
}

void CClientManager::SetChaRemain(DWORD dwClient, WORD wChaNum)
{
	m_pClient[dwClient].SetChaRemain(wChaNum);
}

void CClientManager::SetChaTestRemain(DWORD dwClient, WORD wChaNum)
{
	m_pClient[dwClient].SetChaTestRemain(wChaNum);
}

WORD CClientManager::GetChaRemain(DWORD dwClient)
{
	return m_pClient[dwClient].GetChaRemain();
}

WORD CClientManager::GetChaTestRemain(DWORD dwClient)
{
	return m_pClient[dwClient].GetChaTestRemain();
}

__time64_t CClientManager::GetPremiumDate(DWORD dwClient)
{
    return m_pClient[dwClient].GetPremiumDate();
}

void CClientManager::SetPremiumDate(DWORD dwClient, __time64_t tTime)
{
    m_pClient[dwClient].SetPremiumDate(tTime);
}

__time64_t CClientManager::GetChatBlockDate(DWORD dwClient)
{
	return m_pClient[dwClient].GetChatBlockDate();
}

void CClientManager::SetChatBlockDate(DWORD dwClient, __time64_t tTime)
{
    m_pClient[dwClient].SetChatBlockDate(tTime);
}

void CClientManager::SetChannel(DWORD dwClient, int nChannel)
{
	m_pClient[dwClient].SetChannel(nChannel);
}

int CClientManager::GetChannel(DWORD dwClient)
{
	return m_pClient[dwClient].GetChannel();
}

//! nProtect GameGuard ?????? ?????? ???????? ???? ???
bool CClientManager::nProtectSetAuthQuery(DWORD dwClient)
{
	return m_pClient[dwClient].nProtectSetAuthQuery();
}
    	
//! nProtect GameGuard ?????? ???? ????????
GG_AUTH_DATA CClientManager::nProtectGetAuthQuery(DWORD dwClient)
{
	return m_pClient[dwClient].nProtectGetAuthQuery();
}

//! nProtect GameGuard ???? ???? ????????
GG_AUTH_DATA CClientManager::nProtectGetAuthAnswer( DWORD dwClient )
{
	return m_pClient[dwClient].nProtectGetAuthAnswer();
}

//! nProtect GameGuard ???? ???? ????
void CClientManager::nProtectSetAuthAnswer(DWORD dwClient, GG_AUTH_DATA& ggad)
{
	return m_pClient[dwClient].nProtectSetAuthAnswer(ggad);
}

//! nProtect GameGuard ???? ??? ????????
DWORD CClientManager::nProtectCheckAuthAnswer(DWORD dwClient)
{
	return m_pClient[dwClient].nProtectCheckAuthAnswer();
}

//! nProtect GameGuard ???? ????? ????????.
void CClientManager::nProtectResetAuth(DWORD dwClient)
{
	m_pClient[dwClient].nProtectResetAuth();
}

void CClientManager::SetRandomPassNumber(DWORD dwClient, int nNumber)
{
	m_pClient[dwClient].SetRandomPassNumber(nNumber);
}

int CClientManager::GetRandomPassNumber(DWORD dwClient)
{
	return m_pClient[dwClient].GetRandomPassNumber();
}
//userpanel
void CClientManager::SetRandomString(DWORD dwClient, const TCHAR* szRandString )
{
	m_pClient[dwClient].SetRandomString(szRandString);
}

TCHAR* CClientManager::GetRandomString(DWORD dwClient)
{
	return m_pClient[dwClient].GetRandomString();
}

LPPER_IO_OPERATION_DATA CClientManager::GetFreeOverIO(int nType)
{
    if (NET_SEND_POSTED == nType)
	{
		return m_pSendIOCP->GetFreeOverIO(nType);
	}
	else
	{
		return m_pRecvIOCP->GetFreeOverIO(nType);
	}
}

void CClientManager::ReleaseOperationData(PER_IO_OPERATION_DATA* pData)
{
	if (pData == NULL) return;

	if (NET_SEND_POSTED == pData->OperationType)
	{
		m_pSendIOCP->Release(pData);
	}
	else
	{
		m_pRecvIOCP->Release(pData);
	}
}

//! ??? ??? ?????? ???? ???.
void CClientManager::resetPacketCount()
{
	m_dwInPacketCount    = 0;
	m_dwInPacketSize     = 0;	
	m_dwOutPacketCount   = 0;
	m_dwOutPacketSize    = 0;
	m_dwOutCompressCount = 0;
	m_dwOutCompressSize  = 0;
}

// ????? ???? ???? ?????? ???????.
void CClientManager::SetExtremeCreateM( DWORD dwClient, int nExtremeM )
{	
	m_pClient[dwClient].SetExtremeCreateM( nExtremeM );
}

// ????? ???? ???? ?????? ???????.
void CClientManager::SetExtremeCreateW( DWORD dwClient, int nExtremeW )
{	
	m_pClient[dwClient].SetExtremeCreateW( nExtremeW );
}

// ????? ???? ???? ?????? ???????.
int CClientManager::GetExtremeM( DWORD dwClient )
{
	return m_pClient[dwClient].GetExtremeM();
}

// ????? ???? ???? ?????? ???????.
int CClientManager::GetExtremeW( DWORD dwClient )
{
	return m_pClient[dwClient].GetExtremeW();
}

// ????? ???? ???? ?????? ???????.
void CClientManager::SetExtremeCheckM( DWORD dwClient, int nExtremeCheckM )
{
	m_pClient[dwClient].SetExtremeCheckM( nExtremeCheckM );
}

// ????? ???? ???? ?????? ???????.
void CClientManager::SetExtremeCheckW( DWORD dwClient, int nExtremeCheckW )
{
	m_pClient[dwClient].SetExtremeCheckW( nExtremeCheckW );
}

// ????? ???? ???? ?????? ???????.
int CClientManager::GetExtremeCheckM( DWORD dwClient )
{
	return m_pClient[dwClient].GetExtremeCheckM();
}

// ????? ???? ???? ?????? ???????.
int CClientManager::GetExtremeCheckW( DWORD dwClient )
{
	return m_pClient[dwClient].GetExtremeCheckW();
}

/*ufdev anti wpe 15-06-69*/
int CClientManager::IncPacketCount( DWORD dwClient, int emType )
{
	if ( dwClient >= (DWORD)m_nMaxClient || m_pClient == NULL )
		return PACKET_FLOOD_OK;
	int nSoftMax = PACKET_FLOOD_SOFT_MAX;
	if ( GetChaNum( dwClient ) <= 0 )
		nSoftMax = PACKET_FLOOD_LOGIN_SOFT_MAX;
	return m_pClient[dwClient].IncPacketCount( emType, nSoftMax );
}

void CClientManager::LogWpeFloodOnly( DWORD dwClient, const char* szReason, const char* szChaName )
{
	if ( dwClient >= (DWORD)m_nMaxClient || m_pClient == NULL )
		return;
	if ( !m_pClient[dwClient].IsOnline() )
		return;
	m_pClient[dwClient].WritePacketLog();
	const char* pszChaName = "-";
	if ( szChaName && szChaName[0] )
		pszChaName = szChaName;
	const char* pszReason = ( szReason && szReason[0] ) ? szReason : WPE_REASON_FLOOD;
	WriteWpeList( dwClient, pszChaName, pszReason );
}

bool CClientManager::RecordFloodSoftStrike( std::string _strIP )
{
#if !PACKET_FLOOD_STRIKE_ESCALATE
	(void)_strIP;
	return false;
#else
	if ( _strIP.empty() ) return false;
	DWORD dwNow = ::GetTickCount();
	MAP_IP_CONNECT_TIME::iterator it = m_mapIPFloodStrike.find( _strIP );
	if ( it != m_mapIPFloodStrike.end() )
	{
		DEQ_CONNECT_TIME& q = it->second;
		while ( !q.empty() && (dwNow - q.front()) > PACKET_FLOOD_STRIKE_WINDOW_MS )
			q.pop_front();
		q.push_back( dwNow );
		if ( (int)q.size() >= PACKET_FLOOD_STRIKE_MAX )
		{
			m_mapIPFloodStrike.erase( it );
			return true;
		}
	}
	else
	{
		DEQ_CONNECT_TIME q;
		q.push_back( dwNow );
		m_mapIPFloodStrike.insert( std::make_pair( _strIP, q ) );
	}
	return false;
#endif
}

const char* CClientManager::ResolveFloodReason( DWORD dwClient, int nFloodLevel )
{
	if ( nFloodLevel == PACKET_FLOOD_HARD )
		return WPE_REASON_FLOOD_HARD;

#if PACKET_FLOOD_STRIKE_ESCALATE
	if ( dwClient < (DWORD)m_nMaxClient && m_pClient != NULL )
	{
		TCHAR* szIP = m_pClient[dwClient].GetIP();
		if ( szIP && szIP[0] )
		{
			std::string strIP( szIP );
			if ( RecordFloodSoftStrike( strIP ) )
				return WPE_REASON_FLOOD_HARD;
		}
	}
#endif
	return WPE_REASON_FLOOD;
}

int CClientManager::EvalPacketFlood( DWORD dwClient, int nFloodLevel, const char** outReason )
{
	if ( outReason )
		*outReason = WPE_REASON_FLOOD;
	if ( nFloodLevel == PACKET_FLOOD_OK )
		return 0;
	if ( outReason )
		*outReason = ResolveFloodReason( dwClient, nFloodLevel );
	if ( nFloodLevel == PACKET_FLOOD_HARD )
		return PACKET_FLOOD_DISCONNECT_HARD ? 2 : 1;
	if ( nFloodLevel == PACKET_FLOOD_SOFT )
		return PACKET_FLOOD_DISCONNECT_SOFT ? 2 : 1;
	return 0;
}

void CClientManager::WritePacketLog( DWORD dwClient )
{
	if ( dwClient >= (DWORD)m_nMaxClient || m_pClient == NULL )
		return;
	m_pClient[dwClient].WritePacketLog();
}

/*ufdev anti wpe 15-06-69*/
void CClientManager::WriteWpeList( DWORD dwClient, const char* szChaName, const char* szReason )
{
	if ( dwClient >= (DWORD)m_nMaxClient || m_pClient == NULL )
		return;
	if ( !m_pClient[dwClient].IsOnline() )
		return;

	TCHAR* szUserID = GetUserID( dwClient );
	if ( !szUserID || !szUserID[0] )
		szUserID = GspGetUserID( dwClient );

	TCHAR* szIP = m_pClient[dwClient].GetIP();
	int nChaNum = GetChaNum( dwClient );

	const char* pszChaName = "-";
	if ( szChaName && szChaName[0] )
		pszChaName = szChaName;

	const char* pszReason = ( szReason && szReason[0] ) ? szReason : WPE_REASON_UNKNOWN;

	CDebugSet::ToFileWithTime( "wpelist.txt", "Reason:%s UserID:%s ChaNum:%d ChaName:%s IP:%s",
		pszReason,
		szUserID ? szUserID : "-",
		nChaNum,
		pszChaName,
		szIP && szIP[0] ? szIP : "-" );
}

const char* CClientManager::GetRcvDenyReason( DWORD dwClient )
{
	if ( dwClient >= (DWORD)m_nMaxClient || m_pClient == NULL )
		return WPE_REASON_UNKNOWN;

	const char* szReason = m_pClient[dwClient].GetLastRcvDenyReason();
	if ( szReason && szReason[0] )
		return szReason;

	return WPE_REASON_UNKNOWN;
}

// ???? ???? ??? ???? DB???? ????? ????? ???? ???? ????

// DB?? ????? ????? ???? ???? ?????? ???????.
void CClientManager::SetExtremeCreateDBM( DWORD dwClient, int nExtremeDBM )
{
	m_pClient[dwClient].SetExtremeCreateDBM( nExtremeDBM );
}

// DB?? ????? ????? ???? ???? ?????? ???????.
void CClientManager::SetExtremeCreateDBW( DWORD dwClient, int nExtremeDBW )
{
	m_pClient[dwClient].SetExtremeCreateDBW( nExtremeDBW );
	
}

// DB?? ????? ????? ???? ???? ?????? ???????.
int CClientManager::GetExtremeDBM(DWORD dwClient)
{
	return m_pClient[dwClient].GetExtremeDBM();
}

// DB?? ????? ????? ???? ???? ?????? ???????.
int CClientManager::GetExtremeDBW(DWORD dwClient)
{
	return m_pClient[dwClient].GetExtremeDBW();
}

//// ?????? ??? ?????? ?????? ???????
//void CClientManager::SetConnectionFieldInfo( DWORD dwClient, DWORD dwGaeaID, NET_MSG_GENERIC* nmg )
//{
//	m_pClient[dwClient].SetConnectionFieldInfo( dwGaeaID, nmg );
//}
//	
//// ?????? ??? ?????? ?????? ????????? ???????.
//void CClientManager::ResetConnectionFieldInfo( DWORD dwClient)
//{
//	m_pClient[dwClient].ResetConnectionFieldInfo();
//}
//
//// ?????? ??????? ?? ????????? GaeaID?? ???????.
//DWORD CClientManager::GetClientGaeaID( DWORD dwClient )
//{
//	return m_pClient[dwClient].GetClientGaeaID();
//}
//
//// ??????? ?????? ???? ???????.
//NET_MSG_GENERIC * CClientManager::GetNetMsg( DWORD dwClient )
//{
//	return m_pClient[dwClient].GetNetMsg();
//}

// ??? User Class Type?? ???????.
void CClientManager::SetThaiClass( DWORD dwClient, int nThaiCC_Class )
{
	m_pClient[dwClient].SetThaiClass( nThaiCC_Class );
}

// ??? User Class Type?? ???????.
int CClientManager::GetThaiClass( DWORD dwClient )
{
	return m_pClient[dwClient].GetThaiClass();
}

// ???????? PC?? ????
// ???????? User Class Type?? ???????.
void CClientManager::SetMyClass( DWORD dwClient, int nMyCC_Class )
{
	m_pClient[dwClient].SetMyClass( nMyCC_Class );
}

// ???????? User Class Type?? ???????.
int CClientManager::GetMyClass( DWORD dwClient )
{
	return m_pClient[dwClient].GetMyClass();
}

// ??? GameTime?? ?????? ???.
void CClientManager::SetChinaGameTime( DWORD dwClient, int nChinaGameTime )
{
	m_pClient[dwClient].SetChinaGameTime( nChinaGameTime );
}

/*11-7-23, ItemShop Reworked w/ Gift & Discount - ufdev*/
void CClientManager::SetBattlePoint( DWORD dwClient, USHORT uBattlePoint )
{
	m_pClient[dwClient].SetBattlePoint( uBattlePoint );
}

void CClientManager::SetUserPoint( DWORD dwClient, DWORD uUserPoint )
{
	m_pClient[dwClient].SetUserPoint( uUserPoint );
}
//Userpanel
void CClientManager::SetUserEmail( DWORD dwClient, const TCHAR* strEmail )
{
	m_pClient[dwClient].SetUserEmail( strEmail );
}

int	CClientManager::GetUserPoint (DWORD dwClient )
{
	return m_pClient[dwClient].GetUserPoint();
}

int	CClientManager::GetBattlePoint (DWORD dwClient )
{
	return m_pClient[dwClient].GetBattlePoint();
}
//Userpanel
TCHAR*	CClientManager::GetUserEmail (DWORD dwClient )
{
	return m_pClient[dwClient].GetUserEmail();
}
//userpanel end
// ??? GameTime?? ?????? ???.
int CClientManager::GetChinaGameTime( DWORD dwClient )
{
	return m_pClient[dwClient].GetChinaGameTime();
}

// ??? OfflineTime?? ?????? ???.
void CClientManager::SetChinaOfflineTime( DWORD dwClient, int nChinaOfflineTime )
{
	m_pClient[dwClient].SetChinaOfflineTime( nChinaOfflineTime );
}

// ??? OfflineTime?? ?????? ???.
int CClientManager::GetChinaOfflineTime( DWORD dwClient )
{
	return m_pClient[dwClient].GetChinaOfflineTime();
}

// ??? LastLoginDate?? ??????? ?????? ???.
void CClientManager::SetLastLoginDate( DWORD dwClient, __time64_t tTime )
{
	m_pClient[dwClient].SetLastLoginDate( tTime );
}

__time64_t CClientManager::GetLastLoginDate( DWORD dwClient )
{
	return m_pClient[dwClient].GetLastLoginDate();
}

// ??? UserAge?? ?????? ???.
void CClientManager::SetChinaUserAge( DWORD dwClient, int nChinaUserAge )
{
	m_pClient[dwClient].SetChinaUserAge( nChinaUserAge );
}

// ??? UserAge?? ?????? ???.
int CClientManager::GetChinaUserAge( DWORD dwClient )
{
	return m_pClient[dwClient].GetChinaUserAge();
}

void CClientManager::SetVTGameTime( DWORD dwClient, int nVTGameTime )
{
	m_pClient[dwClient].SetVTGameTime( nVTGameTime );
}

// ????? GameTime?? ?????? ???.
int CClientManager::GetVTGameTime( DWORD dwClient )
{
	return m_pClient[dwClient].GetVTGameTime();
}


/*
//! ??? ??? ??? ?????
int CClientManager::incRecvCount( DWORD dwClient )
{
	return m_pClient[dwClient].incRecvCount();
}

int CClientManager::decRecvCount( DWORD dwClient )
{
	return m_pClient[dwClient].decRecvCount();
}

int CClientManager::getRecvCount( DWORD dwClient )
{
	return m_pClient[dwClient].getRecvCount();
}

//! ?????? ??? ??? ?????
int CClientManager::incSendCount( DWORD dwClient )
{
	//CConsoleMessage::GetInstance()->Write("CClientManager::incSendCount");
	return m_pClient[dwClient].incSendCount();
}

int CClientManager::decSendCount( DWORD dwClient )
{
	return m_pClient[dwClient].decSendCount();
}

int CClientManager::getSendCount( DWORD dwClient )
{
	return m_pClient[dwClient].getSendCount();
}

PER_IO_OPERATION_DATA* CClientManager::getSendIO(
	DWORD dwClient )
{
	PER_IO_OPERATION_DATA* pData = m_pSendIOCP->GetFreeOverIO( NET_SEND_POSTED );
	if (pData != NULL)
	{
		//CConsoleMessage::GetInstance()->Write("CClientManager::getSendIO");
		m_pClient[dwClient].incSendCount();
	}
	return pData;
}

PER_IO_OPERATION_DATA* CClientManager::getRecvIO(
	DWORD dwClient )
{
	PER_IO_OPERATION_DATA* pData = m_pRecvIOCP->GetFreeOverIO( NET_RECV_POSTED );
	if (pData != NULL)
	{
		m_pClient[dwClient].incRecvCount();
	}
	return pData;
}

void CClientManager::releaseIO(
	DWORD dwClient,
	PER_IO_OPERATION_DATA* pData )
{
    if (pData == NULL) return;

	if (NET_SEND_POSTED == pData->OperationType)
	{
		releaseSendIO( dwClient, pData );
	}
	else
	{
		releaseRecvIO( dwClient, pData );
	}
}

void CClientManager::releaseSendIO(
	DWORD dwClient,
	PER_IO_OPERATION_DATA* pData )
{
	m_pClient[dwClient].decSendCount();
	m_pSendIOCP->Release( pData );
}

void CClientManager::releaseRecvIO(
	DWORD dwClient,
	PER_IO_OPERATION_DATA* pData )
{
	m_pClient[dwClient].decRecvCount();
	m_pRecvIOCP->Release( pData );
}
*/

/*ufdev fix packet login*/
int CClientManager::LoginRateLimitAllow( std::string _strIP )
{
	DWORD dwNow = ::GetTickCount();
	// Global rate: max N new connections per second
	while ( !m_deqGlobalConnectTime.empty() && (dwNow - m_deqGlobalConnectTime.front()) > LOGIN_RATE_GLOBAL_WINDOW_MS )
		m_deqGlobalConnectTime.pop_front();
	if ( (int)m_deqGlobalConnectTime.size() >= LOGIN_RATE_MAX_GLOBAL )
		return LOGIN_RATE_DENY_GLOBAL;
	// Per-IP rate: max M new connections per 10 seconds
	MAP_IP_CONNECT_TIME::iterator it = m_mapIPConnectTime.find( _strIP );
	if ( it != m_mapIPConnectTime.end() ){
		DEQ_CONNECT_TIME& q = it->second;
		while ( !q.empty() && (dwNow - q.front()) > LOGIN_RATE_WINDOW_MS )
			q.pop_front();
		if ( (int)q.size() >= LOGIN_RATE_MAX_PER_IP )
			return LOGIN_RATE_DENY_PER_IP;
		q.push_back( dwNow );
	} else {
		DEQ_CONNECT_TIME q;
		q.push_back( dwNow );
		m_mapIPConnectTime.insert( std::make_pair( _strIP, q ) );
	}
	m_deqGlobalConnectTime.push_back( dwNow );
	return LOGIN_RATE_OK;
}

/*ufdev fix packet login*/
void CClientManager::LoginRateLimitRecordDeny( std::string _strIP )
{
	if ( _strIP.empty() ) return;
	DWORD dwNow = ::GetTickCount();
	MAP_IP_CONNECT_TIME::iterator it = m_mapIPRateLimitDenyTime.find( _strIP );
	if ( it != m_mapIPRateLimitDenyTime.end() ){
		DEQ_CONNECT_TIME& q = it->second;
		while ( !q.empty() && (dwNow - q.front()) > RATE_LIMIT_DENY_WINDOW_MS )
			q.pop_front();
		q.push_back( dwNow );
		if ( (int)q.size() >= RATE_LIMIT_DENY_BLOCK_THRESHOLD ){
			if ( CIPFilter::GetInstance() )
			{
				CIPFilter::GetInstance()->AddIPBlock( _strIP, true );
				CConsoleMessage::GetInstance()->Write( _T( "Login rate limit: auto-block IP (repeat attacker): %s"), _strIP.c_str() );
			}
			m_mapIPRateLimitDenyTime.erase( it );
		}
	} else {
		DEQ_CONNECT_TIME q;
		q.push_back( dwNow );
		m_mapIPRateLimitDenyTime.insert( std::make_pair( _strIP, q ) );
	}
}

//iplimit
void CClientManager::IPSetClientMax( WORD _wMAX, bool bEnableBlock )
{
	m_wClientIPMax = _wMAX;
	bBlockCMD = bEnableBlock;	/*dmk14 blocker*/
	if ( m_wClientIPMax == 0 ){
		CConsoleMessage::GetInstance()->Write( _T( "IPLimit set to no limit"), m_wClientIPMax );
	}
	else{
		CConsoleMessage::GetInstance()->Write( _T( "IPLimit Max client per ip :%d"), m_wClientIPMax );
	}
}

BOOL CClientManager::IPAllowConnect( SOCKET _s )
{
	/*ufdev fix packet login*/
	sockaddr_in	sAddrIn;
	int nSize = sizeof(sockaddr_in);
	char szIp[MAX_IP_LENGTH+1] = {0};
	::getpeername(_s, (sockaddr *) &sAddrIn, &nSize);
	::StringCchCopy(szIp, MAX_IP_LENGTH+1, ::inet_ntoa(sAddrIn.sin_addr));
	return IPAllowConnect( szIp );
}

BOOL CClientManager::IPAllowConnect( std::string _strIP )
{
	if ( _strIP.empty() )
		return TRUE;

	LockOn();

	/*ufdev fix packet login*/
	int nRateLimit = LoginRateLimitAllow( _strIP );
	if ( nRateLimit != LOGIN_RATE_OK ){
		if ( nRateLimit == LOGIN_RATE_DENY_PER_IP )
			CConsoleMessage::GetInstance()->Write( _T( "Login rate limit exceeded per-IP (IP:%s)"), _strIP.c_str() );
		else
			CConsoleMessage::GetInstance()->Write( _T( "Login rate limit exceeded global (IP:%s)"), _strIP.c_str() );
		m_llDenyNum++;
		if ( nRateLimit == LOGIN_RATE_DENY_PER_IP )
			LoginRateLimitRecordDeny( _strIP );
		LockOff();
		return FALSE;
	}

	if ( m_wClientIPMax == 0 ){
		LockOff();
		return TRUE;
	}

	if ( m_mapClientIP.empty() ){
		LockOff();
		return TRUE;
	}

	if ( IPExcluded( _strIP ) ){
		LockOff();
		return TRUE;
	}


	MAP_CLIENTIP_ITER iterip = m_mapClientIP.find( _strIP );
	if ( iterip != m_mapClientIP.end() ){
		SET_CLIENTID setClientID = (*iterip).second;
		if ( setClientID.size() >= m_wClientIPMax ){
			CConsoleMessage::GetInstance()->Write( _T( "IPLimit reached max client IP%s"), _strIP.c_str() );
			m_llDenyNum ++;

			/*dmk14 blocker*/
			if( bBlockCMD )
			{
				MAP_CLIENTIP_ITER iteripblock = m_mapClientIP_BLOCK.find( _strIP );
				if ( iteripblock == m_mapClientIP_BLOCK.end() )
				{
					CConsoleMessage::GetInstance()->Write( _T( "Block IP: %s"), _strIP.c_str() );

					char jblock[125];
					sprintf(jblock,"netsh advfirewall firewall add rule name=\"%s\" dir=in interface=any action=block remoteip=%s/32", _strIP.c_str(), _strIP.c_str() );
					WinExec(jblock, SW_HIDE);

					m_mapClientIP_BLOCK.insert( std::make_pair( _strIP, setClientID ) );
				}
			}
			

			LockOff();
			return FALSE;
		}
	}

	LockOff();
	return TRUE;
}

void CClientManager::IPAddClient( std::string _strIP, DWORD _dwClientID )
{
	if ( _strIP.empty() )
		return;

	/*if ( dwClientID >= m_nMaxClient )
	return;*/

	LockOn();

	if ( IPExcluded( _strIP ) ){
		LockOff();
		return;
	}

	MAP_CLIENTIP_ITER iterip = m_mapClientIP.find( _strIP );
	if ( iterip != m_mapClientIP.end() ){
		SET_CLIENTID &setClientID = (*iterip).second;
		setClientID.insert( _dwClientID );
	}
	else{
		SET_CLIENTID setClientID;
		setClientID.insert( _dwClientID );
		m_mapClientIP.insert( std::make_pair( _strIP, setClientID ) );
	}

	LockOff();
}

void CClientManager::IPRemoveClient( std::string _strIP, DWORD _dwClientID )
{
	if ( _strIP.empty() )
		return;

	/*if ( dwClientID >= m_nMaxClient )
	return;*/

	LockOn();

	if ( IPExcluded( _strIP ) ){
		LockOff();
		return;
	}

	MAP_CLIENTIP_ITER iterip = m_mapClientIP.find( _strIP );
	if ( iterip != m_mapClientIP.end() ){
		SET_CLIENTID &setClientID = (*iterip).second;

		SET_CLIENTID_ITER iterclient = setClientID.find( _dwClientID ); 
		if ( iterclient != setClientID.end() ){
			setClientID.erase( iterclient );
			IPDoCheck( _strIP );
		}	
	}

	LockOff();
}

void CClientManager::IPRemove( std::string _strIP )
{
	if ( _strIP.empty() )
		return;

	LockOn();

	if ( IPExcluded( _strIP ) ){
		LockOff();
		return;
	}

	MAP_CLIENTIP_ITER iterip = m_mapClientIP.find( _strIP );
	if ( iterip != m_mapClientIP.end() ){
		m_mapClientIP.erase( iterip );
		CConsoleMessage::GetInstance()->Write(_T("IPLimit Remove IP:%s"), _strIP.c_str());
	}

	LockOff();
}

BOOL CClientManager::IPExcluded( std::string _strIP )
{
	if ( _strIP.empty() )
		return FALSE;

	if ( m_setExcludeIP.empty() ){
		return FALSE;
	}

	SET_CLIENTIP_ITER iterip = m_setExcludeIP.find( _strIP ); 
	if ( iterip != m_setExcludeIP.end() ){
		return TRUE;
	}

	return FALSE;
}

void CClientManager::IPDoCheck( std::string _strIP )
{
	if ( _strIP.empty() )
		return;

	MAP_CLIENTIP_ITER iterip = m_mapClientIP.find( _strIP );
	if ( iterip != m_mapClientIP.end() ){
		SET_CLIENTID &setClientID = (*iterip).second;
		if ( setClientID.empty() ){
			m_mapClientIP.erase( iterip );
		}
	}
}

void CClientManager::IPAddExcluded( std::string _strIP )
{
	if ( _strIP.empty() )
		return;

	LockOn();

	MAP_CLIENTIP_ITER iterip = m_mapClientIP.find( _strIP );
	if ( iterip != m_mapClientIP.end() ){
		m_mapClientIP.erase( iterip );
	}

	SET_CLIENTIP_ITER iterexcluded = m_setExcludeIP.find( _strIP ); 
	if ( iterexcluded == m_setExcludeIP.end() ){
		m_setExcludeIP.insert( _strIP );
		CConsoleMessage::GetInstance()->Write(_T("IPLimit exclude add IP:%s"), _strIP.c_str() );
	}

	LockOff();
}

void CClientManager::IPRemoveExcluded( std::string _strIP )
{
	if ( _strIP.empty() )
		return;

	LockOn();

	SET_CLIENTIP_ITER iterip = m_setExcludeIP.find( _strIP ); 
	if ( iterip != m_setExcludeIP.end() ){
		m_setExcludeIP.erase( iterip );
		CConsoleMessage::GetInstance()->Write(_T("IPLimit exclude remove IP:%s"), _strIP.c_str() );
	}

	LockOff();
}

DWORD CClientManager::IPGetCount()
{
	return (DWORD)m_mapClientIP.size();
}

DWORD CClientManager::IPGetTotalClient()
{
	if ( m_mapClientIP.empty() )
		return 0;

	DWORD dwTOTALSIZE = 0;
	for( MAP_CLIENTIP_ITER iterip = m_mapClientIP.begin();
		iterip != m_mapClientIP.end();
		++ iterip ){

		SET_CLIENTID setClientID = (*iterip).second;
		dwTOTALSIZE += DWORD( setClientID.size());
	}

	return dwTOTALSIZE;
}

DWORD CClientManager::IPGetExcludedCount()
{
	return (DWORD)m_setExcludeIP.size();
}

void CClientManager::IPClear()
{
	LockOn();
	m_mapClientIP.clear();
	m_llDenyNum = 0;
	CConsoleMessage::GetInstance()->Write(_T("IPLimit clear all IP"));
	LockOff();
}

ULONGLONG CClientManager::IPGetDenyNum()
{
	return m_llDenyNum;
}
