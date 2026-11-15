#include "StdAfx.h"
#include "s_NetGlobal.h"
#include "MinLzo.h"
#include "RcvMsgBuffer.h"
#include "PacketSafety.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

const char* GARBAGE_DATA[] = { "K9IHANA", "L8IDUL", "M7HSET", "N6GNET", "O5FDASEOT"/*,
							   "P4EYEOSEOT", "Q3DILGOP", "R2CYEODELOP", "S1BAHOP", "T0AYEOL" */};

//! CRcvMsgBuffer �� ������
//! \param pMinLzo Lzo ������̺귯���� ������
CRcvMsgBuffer::CRcvMsgBuffer()
	: m_pRcvBuffer(NULL)
	, m_pOneMsg(NULL)
	, m_pDecompressBuffer(NULL)
	, m_nRcvSize(0)
{
	m_pRcvBuffer        = new BYTE[NET_DATA_CLIENT_MSG_BUFSIZE];
	m_pOneMsg           = new BYTE[NET_DATA_BUFSIZE];
	m_pDecompressBuffer = new BYTE[NET_DATA_BUFSIZE];

	::InitializeCriticalSection(&m_CriticalSection);
}
 
CRcvMsgBuffer::~CRcvMsgBuffer(void)
{
	SAFE_DELETE_ARRAY(m_pRcvBuffer);
	SAFE_DELETE_ARRAY(m_pOneMsg);
	SAFE_DELETE_ARRAY(m_pDecompressBuffer);

	::DeleteCriticalSection(&m_CriticalSection);
}

//! �޽����� ���Ź��ۿ� ������ �ִ´�.
//! \param pMsg �޽��� ������
//! \param nSize �޽��� ũ��
//! \return CMsgBuffer::BUFFER_ERROR �߸��� ������ �̰ų� �޽��� ũ�⸦ �ʰ��ϴ� �޽���
//!         �ٸ� ��� ��� �� ���� ũ�⸦ ������ �ش�.
int CRcvMsgBuffer::addRcvMsg(void* pMsg, int nSize)
{	
	if (pMsg == NULL || nSize <= 0 || nSize > CSendMsgBuffer::MAX_PACKET_SIZE)
	{
		// �߸��� ������ �̰ų� ����� �ʰ��ϴ� �޽����̴�.
		return CSendMsgBuffer::BUFFER_ERROR;
	}
	else
	{
		::EnterCriticalSection(&m_CriticalSection);
		if(!PacketCanAppend(m_nRcvSize,nSize,NET_DATA_CLIENT_MSG_BUFSIZE)) {
            resetPosition();
            ::LeaveCriticalSection(&m_CriticalSection);
            return CSendMsgBuffer::BUFFER_ERROR;
        }
        memcpy(m_pRcvBuffer+m_nRcvSize, pMsg, nSize);
		m_nRcvSize += nSize;
		::LeaveCriticalSection(&m_CriticalSection);
		return m_nRcvSize;
	}
}

/*
    ����� �޽����� ����
	NET_COMPRESS (Head)
	-------------------------------------
	|  dwSize    |	nType   | bCompress |
	-------------------------------------
	      ^            ^          ^
	�Ѹ޽���ũ��  �޽���Ÿ��   ���࿩��

	----------------------------------------------------------
	| NET_COMPRESS |   Data...                               |	
	----------------------------------------------------------
	^              ^                                         ^
	pNmc           pNmc+sizeof(NET_COMPRESS)                 pNmc+pNmc->dwSize
		           |                                         |
		           |<--- pNmc->dwSize-sizeof(NET_COMPRES) -->|
*/

//! ���ļ� ���ƿ� �޽����� �������� �Ǵ� �� �����Ͽ� �ϳ��� �����ش�.
//!
//! -------------------------------------------------------------------------------
//! | Type1 | Size1 | Data1 | Type2 | Size2 | Data2 | Type3 | Size3 | Data3 |......
//! -------------------------------------------------------------------------------
//! ^                       ^                       ^
//! m_nPos                  m_nPos+(Type1->Size)    m_nPos+(Type1->Size+Type2->Size)
//!
//! \return NULL ??????? ???? ???
//!         ??? ????? ??? ??????? ??????? ??????.
/* ufdev attack 7-2-2026 */
#include "RcvMsgBufferSafe.inl"

int CRcvMsgBuffer::SetGarbageNum()
{
	ZeroMemory( m_szRecvGarbageMsg, 12 );
	DWORD dwHeaderSize = sizeof(NET_MSG_GENERIC);

	int i;
	for( i = 0; i < 5; i++ )
	{
		if( ((NET_MSG_GENERIC*)m_pRcvBuffer)->dwSize >= dwHeaderSize+strlen(GARBAGE_DATA[i]) && m_pRcvBuffer[dwHeaderSize] == GARBAGE_DATA[i][0] ) 
		{
			char szTempChar[12];
			ZeroMemory( szTempChar, 12 );
			strncpy( szTempChar, (char *)&m_pRcvBuffer[dwHeaderSize], strlen(GARBAGE_DATA[i]) );
            if( strcmp( GARBAGE_DATA[i], szTempChar ) == 0 )
				break;
		}
	}

	if( i != 5 )
	{
		strcpy( m_szRecvGarbageMsg, GARBAGE_DATA[i] );
		return strlen(m_szRecvGarbageMsg);
	}

	return -1;
}

void* CRcvMsgBuffer::getOneMsg(bool bClient)
{
	NET_MSG_GENERIC* pNmg = (NET_MSG_GENERIC*) m_pRcvBuffer;

	//packet crash fix
	if ( m_nRcvSize < sizeof(NET_MSG_GENERIC) || m_nRcvSize < pNmg->dwSize )
		return NULL;

	int nOneMsgSize = pNmg->dwSize;

	//packet crash fix
	if ( nOneMsgSize > NET_DATA_BUFSIZE || nOneMsgSize < sizeof(NET_MSG_GENERIC))
		return NULL;

	int nGarbageLen = 0;

	// ?????? ?? HEADER ?? ??? ?? ????? ???? ?? ?????.
	if( bClient )
	{
		
		nGarbageLen = SetGarbageNum();
		if( nGarbageLen != -1 )
		{		
			DWORD dwHeaderSize = sizeof(NET_MSG_GENERIC);
			DWORD dwBodySize   = nOneMsgSize-dwHeaderSize;

			NET_MSG_GENERIC* pNmg2 = new NET_MSG_GENERIC;
			memcpy( pNmg2, m_pRcvBuffer, dwHeaderSize );
			pNmg2->dwSize -= nGarbageLen;

			memcpy( m_pOneMsg, pNmg2, dwHeaderSize );
			memcpy( &m_pOneMsg[dwHeaderSize], &m_pRcvBuffer[dwHeaderSize+nGarbageLen], dwBodySize-nGarbageLen );
			SAFE_DELETE( pNmg2 );
		}
	}else{
		// ??? ???? ???? ??? ??? ????...
		::CopyMemory(m_pOneMsg, m_pRcvBuffer, nOneMsgSize);
		// ??? ?? ??? ???? ?? ???.
		// ???? ??? ???...
	}
	int nMoveSize = m_nRcvSize-nOneMsgSize;
	if (nMoveSize > 0)
	{
		::MoveMemory(m_pRcvBuffer, m_pRcvBuffer+nOneMsgSize, nMoveSize);
	}
	else
	{
		// ????
		nMoveSize = 0;
	}
	// ?? ?? ????? ??? ????.
	m_nRcvSize = nMoveSize;
	if( bClient && nGarbageLen == -1 ) return NULL;

	return m_pOneMsg;
}

void CRcvMsgBuffer::resetPosition()
{
    m_nRcvSize = 0;	
}

int CRcvMsgBuffer::getRcvSize()
{
	return m_nRcvSize;
}

void CRcvMsgBuffer::reset()
{
	m_nRcvSize = 0;
	::SecureZeroMemory(m_pRcvBuffer,        NET_DATA_CLIENT_MSG_BUFSIZE);
	::SecureZeroMemory(m_pOneMsg,           NET_DATA_BUFSIZE);
	::SecureZeroMemory(m_pDecompressBuffer, NET_DATA_BUFSIZE);
}