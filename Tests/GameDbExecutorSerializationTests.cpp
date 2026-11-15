#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <queue>
#include <vector>
#include <stdio.h>
#include <stdlib.h>

static LONG checks=0;
#define CHECK(x) do { InterlockedIncrement(&checks); if (!(x)) { \
    printf("FAIL line %d: %s\n",__LINE__,#x); ExitProcess(1); } } while (0)
static void Join(HANDLE thread)
{ CHECK(WaitForSingleObject(thread,5000)==WAIT_OBJECT_0); CHECK(CloseHandle(thread)!=FALSE); }
class CLock;
static CLock* watchedLock=NULL;
static HANDLE contended=NULL,idleEntered=NULL,idleResume=NULL;
static bool pauseIdle=false;
class CLock
{
    CRITICAL_SECTION lock_;
public:
    CLock() { InitializeCriticalSection(&lock_); }
    virtual ~CLock() { DeleteCriticalSection(&lock_); }
    void LockOn()
    {
        if (this==watchedLock && !TryEnterCriticalSection(&lock_))
        { CHECK(SetEvent(contended)!=FALSE); EnterCriticalSection(&lock_); }
        else if (this!=watchedLock) EnterCriticalSection(&lock_);
    }
    void LockOff() { LeaveCriticalSection(&lock_); }
};
static void ExecutorSleep(DWORD delay)
{
    CHECK(delay==500);
    if (pauseIdle)
    { CHECK(SetEvent(idleEntered)!=FALSE); CHECK(WaitForSingleObject(idleResume,5000)==WAIT_OBJECT_0); }
}
class CServer : public CLock
{
public:
    std::vector<int> writes;
    void Write(int value) { LockOn(); writes.push_back(value); LockOff(); }
    std::vector<int> Copy() { LockOn(); const std::vector<int> result=writes; LockOff(); return result; }
};
class CDbAction
{ public: virtual ~CDbAction() {} virtual int Execute(CServer*)=0; };
class CDbExecuter : public CLock
{
    std::queue<CDbAction*> m_vJob;
    CServer* m_pServer;
public:
    CDbExecuter(); explicit CDbExecuter(CServer*);
    static CDbExecuter* GetInstance(); static void ReleaseInstance();
    void SetServer(CServer*); void AddJob(CDbAction*); void ExecuteJob(); void ExecuteJobLast();
    size_t Pending() { LockOn(); const size_t count=m_vJob.size(); LockOff(); return count; }
};
#define Sleep ExecutorSleep
#include "GameDbExecutionUnderTest.inc"
#undef Sleep

class WriteJob : public CDbAction
{
    int value_;
public:
    explicit WriteJob(int value) : value_(value) {}
    int Execute(CServer* server) { server->Write(value_); return 0; }
};
class BlockedOldSnapshot : public CDbAction
{
    HANDLE entered_,release_;
public:
    BlockedOldSnapshot(HANDLE entered,HANDLE release) : entered_(entered),release_(release) {}
    int Execute(CServer* server)
    {
        CHECK(SetEvent(entered_)!=FALSE);
        CHECK(WaitForSingleObject(release_,5000)==WAIT_OBJECT_0);
        server->Write(1); return 0;
    }
};
struct Call
{
    CDbExecuter* executor;
    bool drain;
    Call(CDbExecuter& target,bool last) : executor(&target),drain(last) {}
};
static DWORD WINAPI RunCall(void* data)
{ Call& call=*static_cast<Call*>(data); if (call.drain) call.executor->ExecuteJobLast(); else call.executor->ExecuteJob(); return 0; }
static HANDLE Start(Call& call)
{ HANDLE thread=CreateThread(NULL,0,RunCall,&call,0,NULL); CHECK(thread!=NULL); return thread; }
static HANDLE Event()
{ HANDLE event=CreateEvent(NULL,TRUE,FALSE,NULL); CHECK(event!=NULL); return event; }
static void TestPoppedOldCannotOvertakeFinal(bool firstDrain,bool secondDrain)
{
    CServer server; CDbExecuter executor(&server);
    HANDLE oldEntered=Event(),oldRelease=Event();
    contended=Event(); watchedLock=&g_GameDbExecutionLock;
    executor.AddJob(new BlockedOldSnapshot(oldEntered,oldRelease));
    executor.AddJob(new WriteJob(2));
    Call old(executor,firstDrain),final(executor,secondDrain);
    HANDLE oldThread=Start(old);
    CHECK(WaitForSingleObject(oldEntered,5000)==WAIT_OBJECT_0);
    HANDLE finalThread=Start(final);
    // This event is emitted only once the second thread really attempts the
    // production execution lock while the older action is already popped.
    CHECK(WaitForSingleObject(contended,5000)==WAIT_OBJECT_0);
    CHECK(server.Copy().empty());
    CHECK(executor.Pending()==1);
    CHECK(SetEvent(oldRelease)!=FALSE);
    Join(oldThread); Join(finalThread);
    const std::vector<int> writes=server.Copy();
    CHECK(writes.size()==2 && writes[0]==1 && writes[1]==2 && executor.Pending()==0);
    watchedLock=NULL;
    CHECK(CloseHandle(oldEntered)!=FALSE && CloseHandle(oldRelease)!=FALSE && CloseHandle(contended)!=FALSE);
    contended=NULL;
}
struct EnqueueCall
{
    CDbExecuter* executor;
    HANDLE done;
};
static DWORD WINAPI AddFromOtherThread(void* data)
{
    EnqueueCall& call=*static_cast<EnqueueCall*>(data);
    call.executor->AddJob(new WriteJob(4)); CHECK(SetEvent(call.done)!=FALSE); return 0;
}
class ReentrantAdd : public CDbAction
{
    CDbExecuter& executor_;
public:
    explicit ReentrantAdd(CDbExecuter& executor) : executor_(executor) {}
    int Execute(CServer* server)
    {
        server->Write(1); executor_.AddJob(new WriteJob(3));
        EnqueueCall call={&executor_,Event()};
        HANDLE producer=CreateThread(NULL,0,AddFromOtherThread,&call,0,NULL); CHECK(producer!=NULL);
        // A different thread must acquire queue lock while ExecuteJobLast is
        // still inside this action; a recursive CRITICAL_SECTION cannot fake it.
        CHECK(WaitForSingleObject(call.done,5000)==WAIT_OBJECT_0);
        Join(producer); CHECK(CloseHandle(call.done)!=FALSE); return 0;
    }
};
static void TestReentrantAddAndInitialCount(bool drain)
{
    CServer server; CDbExecuter executor(&server);
    executor.AddJob(new ReentrantAdd(executor)); executor.AddJob(new WriteJob(2));
    if (drain) executor.ExecuteJobLast(); else executor.ExecuteJob();
    std::vector<int> writes=server.Copy();
    CHECK(writes.size()==size_t(drain ? 2 : 1) && writes[0]==1);
    if (drain) CHECK(writes[1]==2);
    CHECK(executor.Pending()==size_t(drain ? 2 : 3));
    executor.ExecuteJobLast(); writes=server.Copy();
    CHECK(writes.size()==4 && writes[0]==1 && writes[1]==2 && writes[2]==3 && writes[3]==4);
    CHECK(executor.Pending()==0);
}
static void TestIdleDoesNotHoldExecutionLock()
{
    CServer server; CDbExecuter executor(&server);
    idleEntered=Event(); idleResume=Event(); pauseIdle=true;
    Call idle(executor,false); HANDLE idleThread=Start(idle);
    CHECK(WaitForSingleObject(idleEntered,5000)==WAIT_OBJECT_0);
    executor.AddJob(new WriteJob(2)); Call final(executor,true); HANDLE finalThread=Start(final);
    CHECK(WaitForSingleObject(finalThread,1000)==WAIT_OBJECT_0);
    const std::vector<int> writes=server.Copy(); CHECK(writes.size()==1 && writes[0]==2);
    CHECK(SetEvent(idleResume)!=FALSE); Join(idleThread); Join(finalThread);
    pauseIdle=false; CHECK(CloseHandle(idleEntered)!=FALSE && CloseHandle(idleResume)!=FALSE);
    idleEntered=idleResume=NULL;
}
int main()
{
    for (int repeat=0;repeat<20;++repeat)
        for (int first=0;first<2;++first) for (int second=0;second<2;++second)
            TestPoppedOldCannotOvertakeFinal(first!=0,second!=0);
    TestReentrantAddAndInitialCount(false); TestReentrantAddAndInitialCount(true);
    TestIdleDoesNotHoldExecutionLock();
    printf("GameDB FIFO execution: PASS (%ld checks), pointer=%u; actual production methods, real Windows threads/locks\n",
        checks,unsigned(sizeof(void*)));
    return 0;
}
