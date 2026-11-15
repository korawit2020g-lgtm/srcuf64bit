#include <winsock2.h>
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <vector>
#include <string.h>
#include "../Lib_Network/s_CLock.h"

static unsigned checks=0;
#define CHECK(x) do { ++checks; if (!(x)) { printf("FAIL %d: %s\n",__LINE__,#x); exit(1); } } while (0)
static int lockDepth=0,recvStatus=0,sendStatus=0,lastSocketError=0;
static bool syntheticOK=true,closeOK=true;
static unsigned recvCalls=0,sendCalls=0,syntheticCalls=0,closeCalls=0;
CLock::CLock() { InitializeCriticalSection(&m_CriticalSection); }
CLock::~CLock() { DeleteCriticalSection(&m_CriticalSection); }
void CLock::LockOn() { EnterCriticalSection(&m_CriticalSection); ++lockDepth; }
void CLock::LockOff() { --lockDepth; LeaveCriticalSection(&m_CriticalSection); }
struct PER_IO_OPERATION_DATA
{
    OVERLAPPED Overlapped;
    WSABUF DataBuf;
    DWORD OperationType,dwTotalBytes,dwSndBytes;
    char Buffer[128];
    PER_IO_OPERATION_DATA() : OperationType(0),dwTotalBytes(0),dwSndBytes(0)
    { ZeroMemory(&Overlapped,sizeof(Overlapped)); DataBuf.buf=Buffer; DataBuf.len=sizeof(Buffer); }
};
typedef PER_IO_OPERATION_DATA* LPPER_IO_OPERATION_DATA;
enum { NET_RESERVED_SLOT=10,NET_OK=0,NET_ERROR=-1,NET_DATA_BUFSIZE=128 };
enum { NET_RECV_POSTED=1,NET_SEND_POSTED=2,PACKET_FLOOD_OK=0,GAEAID_NULL=0xffffffffU };
static const char* WPE_REASON_QUEUE_FULL="queue-full";
static const char* WPE_REASON_INVALID_MSG_SIZE="size";
struct NET_MSG_GENERIC { DWORD dwSize; int nType; };
#define S_NETUSER_H_
class CNetUser
{
public:
    SOCKET m_Socket;
    unsigned resets;
    explicit CNetUser(SOCKET socket=SOCKET(100)) : m_Socket(socket),resets(0) {}
    SOCKET GetSOCKET() const { return m_Socket; }
    const char* GetIP() const { return "127.0.0.1"; }
    bool CloseSocket(); // Exact production implementation extracted below.
    int CloseClient() { CHECK(lockDepth==0); ++resets; m_Socket=INVALID_SOCKET; return NET_OK; }
};
class CClientManager
{
public:
    unsigned released,ipRemovals;
    bool hasPacket;
    NET_MSG_GENERIC packet;
    CClientManager() : released(0),ipRemovals(0),hasPacket(false)
    { packet.dwSize=sizeof(packet); packet.nType=101; }
    void ReleaseOperationData(PER_IO_OPERATION_DATA*) { ++released; }
    void IPRemoveClient(const char*,DWORD) { CHECK(lockDepth==0); ++ipRemovals; }
    DWORD GetMaxClient() const { return 64; }
    DWORD GetGaeaID(DWORD) const { return DWORD(GAEAID_NULL); }
    SOCKET GetSocket(DWORD) const { return SOCKET(100); }
    int addRcvMsg(DWORD,void*,DWORD) { hasPacket=true; return NET_OK; }
    void* getRcvMsg(DWORD,bool=true)
    { if (!hasPacket) return NULL; hasPacket=false; return &packet; }
    int IncPacketCount(DWORD,int) const { return PACKET_FLOOD_OK; }
    const char* GetRcvDenyReason(DWORD) const { return "denied"; }
    int EvalPacketFlood(DWORD,int,const char**) const { return 0; }
    void LogWpeFloodOnly(DWORD,const char*,const char*) {}
};
#include "../Lib_Network/OfflinePlayerTransportLifetime.h"
#include "TransportQueueDeclarationsUnderTest.inc"
class CConsoleMessage
{
public:
    static CConsoleMessage* GetInstance() { static CConsoleMessage object; return &object; }
    void Write(const char*,...) {}
};
#define _T(x) x
static int WSAAPI FakeRecv(SOCKET,LPWSABUF,DWORD,LPDWORD,LPDWORD,LPWSAOVERLAPPED,LPWSAOVERLAPPED_COMPLETION_ROUTINE)
{ CHECK(lockDepth>0); ++recvCalls; return recvStatus; }
static int WSAAPI FakeSend(SOCKET,LPWSABUF,DWORD,LPDWORD,DWORD,LPWSAOVERLAPPED,LPWSAOVERLAPPED_COMPLETION_ROUTINE)
{ CHECK(lockDepth>0); ++sendCalls; return sendStatus; }
static int WSAAPI FakeLastError() { return lastSocketError; }
static BOOL WINAPI FakeSynthetic(HANDLE,DWORD,ULONG_PTR,LPOVERLAPPED)
{ CHECK(lockDepth>0); ++syntheticCalls; return syntheticOK ? TRUE : FALSE; }
static int WSAAPI FakeShutdown(SOCKET,int) { CHECK(lockDepth>0); return 0; }
static int WSAAPI FakeClose(SOCKET) { CHECK(lockDepth>0); ++closeCalls; return closeOK ? 0 : SOCKET_ERROR; }
#define WSARecv FakeRecv
#define WSASend FakeSend
#define WSAGetLastError FakeLastError
#define PostQueuedCompletionStatus FakeSynthetic
#define shutdown FakeShutdown
#define closesocket FakeClose
#include "../Lib_Network/OfflinePlayerTransportAdapter.h"
#include "TransportCloseSocketUnderTest.inc"
#include "TransportFacadeUnderTest.inc"
#define SAFE_DELETE(p) do { delete (p); (p)=NULL; } while (0)
#include "TransportQueueImplementationUnderTest.inc"
using namespace OfflinePlayer::Transport;

struct GLCHAR_TEST { char m_szName[8]; };
typedef GLCHAR_TEST* PGLCHAR;
typedef GLCHAR_TEST* PGLCHARAG;
class GLAgentServer
{ public: static GLAgentServer& GetInstance() { static GLAgentServer object; return object; }
  PGLCHARAG GetChar(DWORD) { return NULL; } };
class GLGaeaServer
{ public: static GLGaeaServer& GetInstance() { static GLGaeaServer object; return object; }
  PGLCHAR GetChar(DWORD) { return NULL; } };
struct CompletionEvent
{
    DWORD slot,bytes;
    LPPER_IO_OPERATION_DATA io;
    BOOL success;
    CompletionEvent(DWORD s,DWORD b,LPPER_IO_OPERATION_DATA p,BOOL ok)
        : slot(s),bytes(b),io(p),success(ok) {}
};
static std::vector<CompletionEvent> completionEvents;
static size_t completionCursor=0;
static BOOL FakeCompletion(HANDLE,DWORD* bytes,DWORD* slot,OVERLAPPED** io,DWORD)
{
    CHECK(completionCursor<completionEvents.size());
    const CompletionEvent& event=completionEvents[completionCursor++];
    *bytes=event.bytes; *slot=event.slot;
    *io=event.io ? &event.io->Overlapped : NULL; return event.success;
}
#ifdef _WIN64
static BOOL FakeCompletion(HANDLE port,DWORD* bytes,ULONG_PTR* slot,OVERLAPPED** io,DWORD wait)
{ DWORD narrow=0; const BOOL result=FakeCompletion(port,bytes,&narrow,io,wait); *slot=narrow; return result; }
#endif
static int RecordExceptionInfo(EXCEPTION_POINTERS*,const char*) { CHECK(false); return EXCEPTION_EXECUTE_HANDLER; }
#define TRACE(x) ((void)0)
#define MAXDWORD 0xffffffff
#define GetQueuedCompletionStatus FakeCompletion
class WorkerFixture
{
public:
    CClientManager* m_pClientManager;
    CSMsgManager* m_pRecvMsgManager;
    bool m_bIsRunning,m_bUseEventThread;
    DWORD m_dwCompKey;
    HANDLE m_hIOServer;
    LPPER_IO_OPERATION_DATA nextReceive;
    unsigned closes,denials;
    WorkerFixture(CClientManager& manager,CSMsgManager& queue) : m_pClientManager(&manager),
        m_pRecvMsgManager(&queue),m_bIsRunning(true),m_bUseEventThread(true),m_dwCompKey(9000),
        m_hIOServer(NULL),nextReceive(NULL),closes(0),denials(0) {}
    void CloseClient(DWORD) { ++closes; }
    void ReleaseOperationData(LPPER_IO_OPERATION_DATA io) { m_pClientManager->ReleaseOperationData(io); }
    LPPER_IO_OPERATION_DATA GetFreeOverIO(int)
    { LPPER_IO_OPERATION_DATA result=nextReceive; nextReceive=NULL; return result; }
    void AntiWpeBlockClient(DWORD,const char*) { ++denials; }
};
class CAgentServer : public WorkerFixture
{ public: CAgentServer(CClientManager& m,CSMsgManager& q) : WorkerFixture(m,q) {} int WorkProc(); };
class CFieldServer : public WorkerFixture
{ public: CFieldServer(CClientManager& m,CSMsgManager& q) : WorkerFixture(m,q) {} int WorkProc(); };
// Existing Win32 workers initialize DWORD with -1; preserve exact production
// tokens and suppress that legacy signed-conversion warning only in this scope.
#pragma warning(push)
#pragma warning(disable:4245)
#include "TransportAgentWorkerUnderTest.inc"
#include "TransportFieldWorkerUnderTest.inc"
#pragma warning(pop)

static void ResetAPI()
{
    recvStatus=sendStatus=0; lastSocketError=0; syntheticOK=closeOK=true;
    recvCalls=sendCalls=syntheticCalls=closeCalls=0; CHECK(lockDepth==0);
}
static EndpointKey Bind(Adapter& adapter,CClientManager& manager,CNetUser& user,DWORD slot=15)
{
    adapter.Enable(&manager); CHECK(adapter.Bind(&manager,slot,&user,true));
    EndpointKey key; CHECK(adapter.CaptureEndpoint(&manager,slot,key)); return key;
}
static Snapshot Read(Adapter& adapter,const EndpointKey& key)
{ Snapshot result; CHECK(adapter.ReadSnapshot(key,result)); return result; }
static void Finish(Adapter& adapter,CClientManager& manager,CompletionLease& lease,PER_IO_OPERATION_DATA& io)
{
    CHECK(adapter.RetireCompletion(lease)); manager.ReleaseOperationData(&io);
    CHECK(adapter.EndCompletion(lease));
}
static void TestFrozenDrainAndFinalSave()
{
    ResetAPI(); Adapter adapter; CClientManager manager; CNetUser user;
    const EndpointKey key=Bind(adapter,manager,user);
    PER_IO_OPERATION_DATA recv,send; DWORD bytes=8,flags=0;
    CHECK(adapter.PostReceive(key,&recv,&bytes,&flags).completionExpected);
    CHECK(adapter.PostSend(key,&send,8,NULL).completionExpected);
    MSG_LIST queued; CHECK(adapter.RegisterQueuedMessage(key,&queued));
    CHECK(adapter.AllowQueuedDispatch(&queued));
    CompletionLease handling; CHECK(adapter.BeginCompletion(&manager,15,&recv,handling));
    CHECK(adapter.RetireCompletion(handling)); manager.ReleaseOperationData(&recv);
    CHECK(adapter.FreezeRetained(key)); CHECK(user.GetSOCKET()==INVALID_SOCKET && !user.resets);
    CHECK(!adapter.AllowCompletion(handling) && !adapter.AllowQueuedDispatch(&queued));
    CHECK(adapter.SuppressSend(&manager,15));
    CHECK(!adapter.CanRelease(key) && !adapter.ReleaseRetained(key));
    CHECK(adapter.FinalSaveAcknowledged(key)); CHECK(!adapter.ReleaseRetained(key));
    CHECK(!adapter.PostReceive(key,&recv,&bytes,&flags).completionExpected);
    CHECK(adapter.PostSend(key,&recv,8,NULL).suppressed);
    CHECK(adapter.RequestClose(&manager,15)); CHECK(!user.resets);
    CHECK(adapter.ReleaseQueuedMessage(&queued)); CHECK(!adapter.CanRelease(key));
    CHECK(adapter.EndCompletion(handling)); CHECK(!adapter.CanRelease(key));
    CompletionLease sendLease; CHECK(adapter.BeginCompletion(&manager,15,&send,sendLease));
    Finish(adapter,manager,sendLease,send); CHECK(adapter.CanRelease(key));
    CHECK(adapter.ReleaseRetained(key)); CHECK(user.resets==1 && manager.ipRemovals==1);
    CHECK(!adapter.ReleaseRetained(key));
    std::vector<ReleasedSlot> released; adapter.Pump(&manager,released);
    CHECK(released.size()==1 && released[0].slot==15 && released[0].recycle);
    adapter.Pump(&manager,released); CHECK(released.empty());
    user.m_Socket=SOCKET(101); const EndpointKey next=Bind(adapter,manager,user);
    CHECK(next.epoch!=key.epoch && !adapter.FreezeRetained(key));
    CHECK(adapter.FreezeRetained(next) && adapter.FinalSaveAcknowledged(next));
    CHECK(adapter.ReleaseRetained(next));
}
static void TestPostFailuresAndPartialRepost()
{
    ResetAPI(); Adapter adapter; CClientManager manager; CNetUser user;
    EndpointKey key=Bind(adapter,manager,user); PER_IO_OPERATION_DATA io;
    DWORD bytes=8,flags=0;
    recvStatus=SOCKET_ERROR; lastSocketError=WSAECONNRESET;
    CHECK(!adapter.PostReceive(key,&io,&bytes,&flags).completionExpected);
    CHECK(Read(adapter,key).io==0);
    recvStatus=0; sendStatus=SOCKET_ERROR;
    PostOutcome failed=adapter.PostSend(key,&io,8,NULL);
    CHECK(!failed.accepted && failed.completionExpected && syntheticCalls==1);
    CompletionLease first; CHECK(adapter.BeginCompletion(&manager,15,&io,first));
    Finish(adapter,manager,first,io);
    syntheticOK=false; failed=adapter.PostSend(key,&io,8,NULL);
    CHECK(!failed.completionExpected && Read(adapter,key).io==0);
    sendStatus=0; syntheticOK=true;
    CHECK(adapter.PostSend(key,&io,8,NULL).accepted);
    CompletionLease partial; CHECK(adapter.BeginCompletion(&manager,15,&io,partial));
    const OperationKey old=partial.operation;
    CHECK(adapter.PostSend(key,&io,4,NULL,&partial).completionExpected && partial.retired);
    CHECK(Read(adapter,key).io==1 && Read(adapter,key).handlers==1);
    CompletionLease next; CHECK(adapter.BeginCompletion(&manager,15,&io,next));
    CHECK(next.operation.token!=old.token);
    CHECK(adapter.RetireCompletion(next)); manager.ReleaseOperationData(&io);
    CHECK(adapter.EndCompletion(next));
    CHECK(adapter.FreezeRetained(key) && !adapter.CanRelease(key));
    CHECK(adapter.EndCompletion(partial) && adapter.CanRelease(key));
    CHECK(adapter.FinalSaveAcknowledged(key) && adapter.ReleaseRetained(key));
}
static void TestFailedRealCloseAndNormalClose()
{
    ResetAPI(); Adapter adapter; CClientManager manager; CNetUser user;
    EndpointKey key=Bind(adapter,manager,user); closeOK=false; lastSocketError=WSAEWOULDBLOCK;
    CHECK(!adapter.FreezeRetained(key));
    CHECK(user.GetSOCKET()==SOCKET(100) && !Read(adapter,key).sealed);
    CHECK(adapter.IsRetained(&manager,15) && !adapter.CanRelease(key));
    closeOK=true; CHECK(adapter.FreezeRetained(key));
    CHECK(adapter.CanRelease(key) && !adapter.ReleaseRetained(key));
    CHECK(adapter.FinalSaveAcknowledged(key) && adapter.ReleaseRetained(key));
    user.m_Socket=SOCKET(102); key=Bind(adapter,manager,user);
    PER_IO_OPERATION_DATA io; DWORD bytes=8,flags=0;
    CHECK(adapter.PostReceive(key,&io,&bytes,&flags).accepted);
    CHECK(adapter.RequestClose(&manager,15) && user.resets==1);
    std::vector<ReleasedSlot> released; adapter.Pump(&manager,released); CHECK(released.size()==1);
    CompletionLease pending; CHECK(adapter.BeginCompletion(&manager,15,&io,pending));
    Finish(adapter,manager,pending,io); adapter.Pump(&manager,released);
    CHECK(user.resets==2 && manager.ipRemovals==2 && released.size()==1);
    CHECK(!adapter.CaptureEndpoint(&manager,15,key));
}
static void TestNoSlotOnlyOrPointerOnlyClaim()
{
    ResetAPI(); Adapter adapter; CClientManager manager,other; CNetUser user;
    EndpointKey key=Bind(adapter,manager,user); PER_IO_OPERATION_DATA io;
    DWORD bytes=8,flags=0; CHECK(adapter.PostReceive(key,&io,&bytes,&flags).accepted);
    CompletionLease lease,duplicate;
    CHECK(!adapter.BeginCompletion(&other,15,&io,lease));
    CHECK(!adapter.BeginCompletion(&manager,16,&io,lease));
    CHECK(adapter.BeginCompletion(&manager,15,&io,lease));
    CHECK(!adapter.BeginCompletion(&manager,15,&io,duplicate));
    CHECK(adapter.FreezeRetained(key));
    CHECK(adapter.PostSend(key,&io,4,NULL,&lease).suppressed && lease.retired);
    CHECK(adapter.EndCompletion(lease));
    CHECK(adapter.CanRelease(key) && adapter.FinalSaveAcknowledged(key) && adapter.ReleaseRetained(key));
}
static void TestPendingAndOutboundScope()
{
    ResetAPI(); Adapter& adapter=SharedAdapter(); CClientManager manager; CNetUser user;
    EndpointKey key=Bind(adapter,manager,user); PER_IO_OPERATION_DATA io;
    DWORD bytes=8,flags=0; recvStatus=SOCKET_ERROR; lastSocketError=WSA_IO_PENDING;
    CHECK(adapter.PostReceive(key,&io,&bytes,&flags).accepted);
    CompletionLease receive; CHECK(adapter.BeginCompletion(&manager,15,&io,receive));
    Finish(adapter,manager,receive,io);
    sendStatus=SOCKET_ERROR; CHECK(adapter.PostSend(key,&io,8,NULL).accepted && !syntheticCalls);
    CompletionLease send; CHECK(adapter.BeginCompletion(&manager,15,&io,send));
    Finish(adapter,manager,send,io);
    {
        OutboundScope outbound(&manager,15); CHECK(outbound.Allowed());
        CHECK(Read(adapter,key).queued==1);
        CHECK(adapter.FreezeRetained(key) && adapter.FinalSaveAcknowledged(key));
        CHECK(!adapter.CanRelease(key) && !adapter.ReleaseRetained(key));
        OutboundScope suppressed(&manager,15); CHECK(!suppressed.Allowed());
    }
    CHECK(adapter.CanRelease(key) && adapter.ReleaseRetained(key));
    CHECK(manager.ipRemovals==1 && user.resets==1);
}
static void TestActualQueuePublicationAndRetirement()
{
    ResetAPI(); Adapter& adapter=SharedAdapter(); CClientManager manager; CNetUser user;
    EndpointKey key=Bind(adapter,manager,user); CSMsgManager queue(2);
    const unsigned message=0x12345678;
    CHECK(queue.MsgQueueInsertTransport(15,const_cast<unsigned*>(&message),sizeof(message),key));
    CHECK(Read(adapter,key).queued==1);
    queue.MsgQueueFlip(); MSG_LIST* item=queue.GetMsg();
    CHECK(item && item->dwClient==15 && !item->bLocalOrigin);
    CHECK(*reinterpret_cast<const unsigned*>(item->Buffer)==message);
    CHECK(adapter.AllowQueuedDispatch(item));
    CHECK(adapter.FreezeRetained(key) && adapter.FinalSaveAcknowledged(key));
    CHECK(!adapter.AllowQueuedDispatch(item) && !adapter.CanRelease(key));
    CHECK(!adapter.ReleaseRetained(key));
    CHECK(queue.GetMsg()==NULL); // Handler returned; central exact-pointer retirement.
    CHECK(adapter.CanRelease(key) && adapter.ReleaseRetained(key));
    user.m_Socket=SOCKET(101); key=Bind(adapter,manager,user);
    CHECK(queue.MsgQueueInsertTransport(15,const_cast<unsigned*>(&message),sizeof(message),key));
    queue.MsgQueueFlip(); CHECK(queue.GetMsg()!=NULL);
    CHECK(adapter.FreezeRetained(key) && adapter.FinalSaveAcknowledged(key));
    CHECK(!adapter.CanRelease(key));
    queue.MsgQueueFlip(); // No next GetMsg: buffer reset must retire before node reuse.
    CHECK(adapter.CanRelease(key) && adapter.ReleaseRetained(key));
    user.m_Socket=SOCKET(102); key=Bind(adapter,manager,user);
    CHECK(adapter.FreezeRetained(key));
    CHECK(!queue.MsgQueueInsertTransport(15,const_cast<unsigned*>(&message),sizeof(message),key));
    CHECK(Read(adapter,key).queued==0 && adapter.FinalSaveAcknowledged(key));
    CHECK(adapter.ReleaseRetained(key));
}
template<class Worker> static void TestActualWorker(int scenario)
{
    ResetAPI(); Adapter& adapter=SharedAdapter(); CClientManager manager; CNetUser user;
    EndpointKey key=Bind(adapter,manager,user); CSMsgManager queue(2); Worker worker(manager,queue);
    PER_IO_OPERATION_DATA original,reposted; DWORD bytes=8,flags=0;
    const bool sending=scenario==3;
    original.OperationType=sending ? NET_SEND_POSTED : NET_RECV_POSTED;
    original.dwTotalBytes=8;
    if (scenario!=5)
        CHECK(sending ? adapter.PostSend(key,&original,8,NULL).accepted :
            adapter.PostReceive(key,&original,&bytes,&flags).accepted);
    if (scenario==4) CHECK(adapter.FreezeRetained(key));
    if (scenario==0) { reposted.OperationType=NET_RECV_POSTED; worker.nextReceive=&reposted; }
    completionEvents.clear(); completionCursor=0;
    completionEvents.push_back(CompletionEvent(15,scenario==1 ? 0 : (sending ? 4 : 8),&original,scenario==2 ? FALSE : TRUE));
    completionEvents.push_back(CompletionEvent(worker.m_dwCompKey,0,NULL,TRUE));
    CHECK(worker.WorkProc()==0 && completionCursor==2 && !worker.denials);
    Snapshot state=Read(adapter,key); CHECK(state.handlers==0);
    CHECK(worker.closes==unsigned(scenario==1 || scenario==2));
    if (scenario==5) CHECK(manager.released==0 && state.io==0);
    else if (sending) CHECK(manager.released==0 && state.io==1 && sendCalls==2);
    else CHECK(manager.released==1);
    if (scenario!=4) CHECK(adapter.FreezeRetained(key));
    if (state.io)
    {
        CompletionLease outstanding;
        PER_IO_OPERATION_DATA& pending=sending ? original : reposted;
        CHECK(adapter.BeginCompletion(&manager,15,&pending,outstanding));
        Finish(adapter,manager,outstanding,pending);
    }
    queue.MsgQueueFlip();
    while (queue.GetMsg()) {}
    CHECK(adapter.CanRelease(key));
    CHECK(adapter.FinalSaveAcknowledged(key) && adapter.ReleaseRetained(key));
}
int main()
{
    TestFrozenDrainAndFinalSave(); TestPostFailuresAndPartialRepost();
    TestFailedRealCloseAndNormalClose(); TestNoSlotOnlyOrPointerOnlyClaim();
    TestActualQueuePublicationAndRetirement();
    TestPendingAndOutboundScope();
    for (int scenario=0;scenario<6;++scenario)
    { TestActualWorker<CAgentServer>(scenario); TestActualWorker<CFieldServer>(scenario); }
    CHECK(lockDepth==0);
    printf("Offline transport adapter: PASS (%u checks), pointer=%u; actual adapter/CloseSocket/facade, fake Winsock\n",checks,unsigned(sizeof(void*)));
    return 0;
}
