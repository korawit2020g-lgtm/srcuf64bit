// Shared framing validation for Field, Agent and other users of CRcvMsgBuffer.
void* CRcvMsgBuffer::getMsg(bool bClient)
{
    ::EnterCriticalSection(&m_CriticalSection);
    if(m_nRcvSize < (int)sizeof(NET_MSG_GENERIC)) {
        ::LeaveCriticalSection(&m_CriticalSection); return NULL;
    }
    NET_MSG_GENERIC* msg=(NET_MSG_GENERIC*)m_pRcvBuffer;
    // Validate the claim BEFORE waiting for the body.
    if(msg->dwSize < sizeof(NET_MSG_GENERIC) || msg->dwSize > NET_DATA_BUFSIZE) {
        resetPosition(); ::LeaveCriticalSection(&m_CriticalSection); return NULL;
    }
    if(m_nRcvSize < (int)msg->dwSize) {
        ::LeaveCriticalSection(&m_CriticalSection); return NULL;
    }
    if(msg->nType == NET_MSG_COMPRESS) {
        if(msg->dwSize < sizeof(NET_COMPRESS)) {
            resetPosition(); ::LeaveCriticalSection(&m_CriticalSection); return NULL;
        }
        NET_COMPRESS* envelope=(NET_COMPRESS*)msg;
        int frameSize=(int)msg->dwSize;
        if(envelope->bCompress) {
            int outputSize=NET_DATA_BUFSIZE;
            int result=CMinLzo::GetInstance().lzoDeCompress(
                m_pRcvBuffer+sizeof(NET_COMPRESS), frameSize-sizeof(NET_COMPRESS),
                m_pDecompressBuffer, outputSize);
            int tail=m_nRcvSize-frameSize;
            if(result!=CMinLzo::MINLZO_SUCCESS || outputSize<(int)sizeof(NET_MSG_GENERIC)
                || outputSize>NET_DATA_BUFSIZE || !PacketCanAppend(outputSize,tail,NET_DATA_CLIENT_MSG_BUFSIZE)) {
                resetPosition(); ::LeaveCriticalSection(&m_CriticalSection); return NULL;
            }
            ::MoveMemory(m_pRcvBuffer+outputSize,m_pRcvBuffer+frameSize,tail);
            ::CopyMemory(m_pRcvBuffer,m_pDecompressBuffer,outputSize);
            m_nRcvSize=outputSize+tail;
        } else {
            int tail=m_nRcvSize-sizeof(NET_COMPRESS);
            ::MoveMemory(m_pRcvBuffer,m_pRcvBuffer+sizeof(NET_COMPRESS),tail);
            m_nRcvSize=tail;
        }
    }
    // A decoded/stripped header must be checked again, never recursively decoded.
    if(m_nRcvSize >= (int)sizeof(NET_MSG_GENERIC)) {
        msg=(NET_MSG_GENERIC*)m_pRcvBuffer;
        if(msg->dwSize<sizeof(NET_MSG_GENERIC) || msg->dwSize>NET_DATA_BUFSIZE || msg->nType==NET_MSG_COMPRESS) {
            resetPosition(); ::LeaveCriticalSection(&m_CriticalSection); return NULL;
        }
    }
    void* result=getOneMsg(bClient);
    ::LeaveCriticalSection(&m_CriticalSection);
    return result;
}
