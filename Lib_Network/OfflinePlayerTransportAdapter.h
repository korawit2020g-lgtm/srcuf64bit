#pragma once
#include "OfflinePlayerTransportLifetime.h"
#include "s_CLock.h"
#include <vector>

class CClientManager;
struct MSG_LIST;

// Include after the complete CNetUser definition (the legacy file is not UTF-8).
// Socket adapter for the lifetime model. Only Agent/Field managers opt in.
// The single adapter lock covers registration, the real Winsock call and its
// result; completion lookup and Freeze/CloseSocket/Seal use that same lock.
// A retained endpoint never resets its CNetUser until explicit final-save ACK
// AND all kernel IO, completion handlers and queued messages have drained.
namespace OfflinePlayer { namespace Transport {
struct CompletionLease
{
    OperationKey operation;
    HandlerKey handler;
    bool tracked,retired;
    CompletionLease() : tracked(false),retired(false) {}
};
struct PostOutcome
{
    bool accepted,completionExpected,suppressed;
    int error;
    PostOutcome() : accepted(false),completionExpected(false),suppressed(false),error(0) {}
};
struct ReleasedSlot
{
    UInt32 slot;
    bool recycle;
    ReleasedSlot(UInt32 number=0,bool freeSlot=false) : slot(number),recycle(freeSlot) {}
};
bool FinalizeIdentity(CClientManager* manager,UInt32 slot,CNetUser* user);
class Adapter : public CLock
{
    struct Address
    {
        const CClientManager* manager;
        UInt32 slot;
        Address(const CClientManager* owner=0,UInt32 number=0) : manager(owner),slot(number) {}
        bool operator<(const Address& other) const
        { return manager!=other.manager ? std::less<const void*>()(manager,other.manager) : slot<other.slot; }
    };
    struct Record
    {
        EndpointKey key;
        CNetUser* user;
        bool retained,saveAck,closeRequested,recycle,finalizing,identityFinalized;
        Record() : user(0),retained(false),saveAck(false),closeRequested(false),recycle(false),
            finalizing(false),identityFinalized(false) {}
    };
    typedef std::map<Address,Record> Records;
    typedef std::map<const CClientManager*,bool,std::less<const CClientManager*> > Managers;
    typedef std::map<const CClientManager*,std::vector<ReleasedSlot>,std::less<const CClientManager*> > Released;
    LifetimeCore m_core;
    Records m_records;
    Managers m_managers;
    Released m_released;
    Adapter(const Adapter&);
    Adapter& operator=(const Adapter&);
    Record* Find(const EndpointKey& key)
    {
        Records::iterator i=m_records.find(Address(static_cast<const CClientManager*>(key.manager),key.slot));
        return i!=m_records.end() && i->second.key.Same(key) ? &i->second : 0;
    }
    bool CloseLocked(Record& record)
    {
        if (!m_core.Freeze(record.key)) return false;
        if (!record.user->CloseSocket()) return false;
        return m_core.Seal(record.key);
    }
    bool FinalizeOne(const EndpointKey& key)
    {
        LockOn(); Record* record=Find(key);
        if (!record || record->finalizing || !record->closeRequested ||
            (record->retained && !record->saveAck) || !m_core.CanRelease(key))
        { LockOff(); return false; }
        record->finalizing=true;
        CNetUser* user=record->user;
        const bool alreadyFinalized=record->identityFinalized;
        LockOff();
        // Never acquire the manager/CNetUser locks under the adapter lock.
        // The exact frozen epoch remains registered and cannot be rebound.
        bool finalized=alreadyFinalized;
        if (!finalized)
        { try { finalized=FinalizeIdentity(const_cast<CClientManager*>(
                static_cast<const CClientManager*>(key.manager)),key.slot,user); }
          catch (...) { finalized=false; } }
        LockOn(); record=Find(key);
        if (!record) { LockOff(); return false; }
        record->identityFinalized=finalized;
        if (!finalized) { record->finalizing=false; LockOff(); return false; }
        const CClientManager* manager=static_cast<const CClientManager*>(key.manager);
        try { m_released[manager].push_back(ReleasedSlot(key.slot,record->recycle)); }
        catch (...) { record->finalizing=false; LockOff(); return false; }
        if (!m_core.Release(key))
        { m_released[manager].pop_back(); record->finalizing=false; LockOff(); return false; }
        m_records.erase(Address(manager,key.slot));
        LockOff(); return true;
    }
public:
    Adapter() : m_core(Limits(16384,262144,65536,100000)) {}
    void Enable(const CClientManager* manager)
    { LockOn(); m_managers[manager]=true; LockOff(); }
    bool Enabled(const CClientManager* manager)
    { LockOn(); const bool result=m_managers.find(manager)!=m_managers.end(); LockOff(); return result; }
    bool Bind(const CClientManager* manager,UInt32 slot,CNetUser* user,bool recycle)
    {
        LockOn();
        if (!user || user->GetSOCKET()==INVALID_SOCKET || m_managers.find(manager)==m_managers.end())
        { LockOff(); return false; }
        Record record; record.user=user; record.recycle=recycle;
        if (!m_core.Bind(manager,slot,SocketIdentity(user->GetSOCKET()),record.key))
        { LockOff(); return false; }
        try { m_records.insert(std::make_pair(Address(manager,slot),record)); }
        catch (...)
        { if (m_core.Freeze(record.key) && user->CloseSocket())
          { m_core.Seal(record.key); m_core.Release(record.key); }
          LockOff(); return false; }
        LockOff(); return true;
    }
    bool CaptureEndpoint(const CClientManager* manager,UInt32 slot,EndpointKey& output)
    {
        LockOn(); output=EndpointKey();
        Records::const_iterator i=m_records.find(Address(manager,slot));
        const bool result=i!=m_records.end(); if (result) output=i->second.key;
        LockOff(); return result;
    }
    bool IsRetained(const CClientManager* manager,UInt32 slot)
    {
        LockOn(); Records::const_iterator i=m_records.find(Address(manager,slot));
        const bool result=i!=m_records.end() && i->second.retained; LockOff(); return result;
    }
    bool SuppressSend(const CClientManager* manager,UInt32 slot)
    {
        LockOn(); Records::const_iterator i=m_records.find(Address(manager,slot));
        const bool result=i!=m_records.end() && !m_core.AllowNetworkDispatch(i->second.key);
        LockOff(); return result;
    }
    bool FreezeRetained(const EndpointKey& key)
    {
        LockOn(); Record* record=Find(key);
        if (record && record->finalizing) { LockOff(); return false; }
        if (record) record->retained=true; // Failure stays held for an explicit close retry.
        const bool result=record && CloseLocked(*record);
        LockOff(); return result;
    }
    bool CanRelease(const EndpointKey& key)
    { LockOn(); const bool result=Find(key) && m_core.CanRelease(key); LockOff(); return result; }
    bool FinalSaveAcknowledged(const EndpointKey& key)
    { LockOn(); Record* record=Find(key); const bool result=record && record->retained;
      if (result) record->saveAck=true; LockOff(); return result; }
    bool ReleaseRetained(const EndpointKey& key)
    {
        LockOn(); Records::iterator i=m_records.find(Address(static_cast<const CClientManager*>(key.manager),key.slot));
        bool eligible=false;
        if (i!=m_records.end() && i->second.key.Same(key) && i->second.retained && i->second.saveAck)
        { i->second.closeRequested=true; eligible=true; }
        LockOff(); return eligible && FinalizeOne(key);
    }
    bool RequestClose(const CClientManager* manager,UInt32 slot)
    {
        LockOn(); Records::iterator i=m_records.find(Address(manager,slot));
        if (i==m_records.end()) { LockOff(); return false; }
        // Server CloseClient guards own retained endpoints. Defense in depth:
        // unsolicited closes cannot set final-save ACK or recycle an offline slot.
        EndpointKey closing;
        if (!i->second.retained && !i->second.finalizing)
        { i->second.closeRequested=true; CloseLocked(i->second); closing=i->second.key; }
        LockOff(); if (closing.Valid()) FinalizeOne(closing); return true;
    }
    void Pump(const CClientManager* manager,std::vector<ReleasedSlot>& output)
    {
        LockOn(); output.clear(); std::vector<EndpointKey> pending;
        for (Records::iterator i=m_records.begin();i!=m_records.end();)
        { Records::iterator current=i++; if (current->first.manager==manager &&
              current->second.closeRequested && !current->second.retained && !current->second.finalizing)
          { CloseLocked(current->second);
            try { pending.push_back(current->second.key); } catch (...) { break; } } }
        LockOff();
        for (size_t index=0;index<pending.size();++index) FinalizeOne(pending[index]);
        LockOn();
        Released::iterator ready=m_released.find(manager);
        if (ready!=m_released.end()) { output.swap(ready->second); m_released.erase(ready); }
        LockOff();
    }
    PostOutcome PostReceive(const EndpointKey& key,LPPER_IO_OPERATION_DATA io,DWORD* bytes,DWORD* flags)
    {
        LockOn(); PostOutcome result; Record* record=Find(key); OperationKey operation;
        if (!record || !m_core.AllowNetworkDispatch(key) ||
            !m_core.BeginPost(key,&io->Overlapped,IO_RECEIVE,operation))
        { result.suppressed=record && !m_core.AllowNetworkDispatch(key); LockOff(); return result; }
        const int status=::WSARecv(record->user->GetSOCKET(),&io->DataBuf,1,bytes,flags,&io->Overlapped,NULL);
        result.error=status==SOCKET_ERROR ? ::WSAGetLastError() : 0;
        result.accepted=status!=SOCKET_ERROR || result.error==WSA_IO_PENDING;
        result.completionExpected=result.accepted;
        m_core.FinishPost(operation,result.accepted ? POST_ACCEPTED : POST_FAILED_NO_COMPLETION);
        LockOff(); return result;
    }
    PostOutcome PostSend(const EndpointKey& key,LPPER_IO_OPERATION_DATA io,DWORD bytes,HANDLE port,
        CompletionLease* continuation=0)
    {
        LockOn(); PostOutcome result; Record* record=Find(key); OperationKey operation;
        if (!record || !m_core.AllowNetworkDispatch(key))
        {
            result.suppressed=record && !m_core.AllowNetworkDispatch(key);
            if (continuation && continuation->tracked && !continuation->retired &&
                m_core.Retire(continuation->operation)) continuation->retired=true;
            LockOff(); return result;
        }
        const bool registered=continuation ?
            (continuation->tracked && !continuation->retired &&
             m_core.Repost(continuation->handler,continuation->operation,operation)) :
            m_core.BeginPost(key,&io->Overlapped,IO_SEND,operation);
        if (!registered)
        {
            if (continuation && continuation->tracked && !continuation->retired &&
                m_core.Retire(continuation->operation)) continuation->retired=true;
            LockOff(); return result;
        }
        if (continuation) continuation->retired=true; // Ownership transferred to new post token.
        const int status=::WSASend(record->user->GetSOCKET(),&io->DataBuf,1,&bytes,0,&io->Overlapped,NULL);
        result.error=status==SOCKET_ERROR ? ::WSAGetLastError() : 0;
        result.accepted=status!=SOCKET_ERROR || result.error==WSA_IO_PENDING;
        result.completionExpected=result.accepted;
        if (!result.accepted)
            result.completionExpected=!!::PostQueuedCompletionStatus(port,0,key.slot,&io->Overlapped);
        m_core.FinishPost(operation,result.accepted ? POST_ACCEPTED :
            (result.completionExpected ? POST_SYNTHETIC : POST_FAILED_NO_COMPLETION));
        LockOff(); return result;
    }
    bool BeginCompletion(const CClientManager* manager,UInt32 slot,LPPER_IO_OPERATION_DATA io,CompletionLease& lease)
    {
        LockOn(); lease=CompletionLease();
        const bool found=io && m_core.FindOperation(manager,slot,&io->Overlapped,lease.operation);
        if (found) lease.tracked=m_core.BeginCompletion(lease.operation,lease.handler);
        LockOff(); return lease.tracked;
    }
    bool AllowCompletion(const CompletionLease& lease)
    { LockOn(); const bool result=!lease.tracked || m_core.AllowNetworkDispatch(lease.handler.endpoint); LockOff(); return result; }
    bool RetireCompletion(CompletionLease& lease)
    {
        LockOn(); bool result=!lease.tracked || lease.retired;
        if (!result) { result=m_core.Retire(lease.operation); if (result) lease.retired=true; }
        LockOff(); return result;
    }
    bool EndCompletion(CompletionLease& lease)
    {
        LockOn(); const bool result=!lease.tracked || (lease.retired && m_core.EndHandler(lease.handler));
        if (result) lease=CompletionLease(); LockOff(); return result;
    }
    bool RegisterQueuedMessage(const EndpointKey& key,const MSG_LIST* message)
    { LockOn(); QueueKey queue; const bool result=m_core.QueueBegin(key,message,queue); LockOff(); return result; }
    bool AllowQueuedDispatch(const MSG_LIST* message)
    { LockOn(); QueueKey queue; const bool tracked=m_core.FindQueue(message,queue);
      const bool result=!tracked || m_core.AllowNetworkDispatch(queue.endpoint); LockOff(); return result; }
    bool ReleaseQueuedMessage(const MSG_LIST* message)
    { LockOn(); QueueKey queue; const bool result=!m_core.FindQueue(message,queue) || m_core.QueueEnd(queue); LockOff(); return result; }
    bool ReadSnapshot(const EndpointKey& key,Snapshot& output)
    { LockOn(); const bool result=m_core.ReadSnapshot(key,output); LockOff(); return result; }
    // A synchronous outbound call is also an outstanding message reference.
    // Its exact stack object pins identity/buffers until that function returns;
    // network queues still use the actual MSG_LIST pointer, never a slot guess.
    int BeginOutbound(const CClientManager* manager,UInt32 slot,const void* call,QueueKey& output)
    {
        LockOn(); Records::const_iterator record=m_records.find(Address(manager,slot));
        int result=0;
        if (record!=m_records.end())
            result=m_core.QueueBegin(record->second.key,call,output) ? 1 : -1;
        else if (m_managers.find(manager)!=m_managers.end() && slot>=NET_RESERVED_SLOT) result=-1;
        LockOff(); return result;
    }
    void EndOutbound(const QueueKey& key)
    { LockOn(); m_core.QueueEnd(key); LockOff(); }
};

// Defined once in s_CClientManager.cpp, constructed before transport threads.
Adapter& SharedAdapter();
class OutboundScope
{
    QueueKey m_key;
    int m_state;
    OutboundScope(const OutboundScope&);
    OutboundScope& operator=(const OutboundScope&);
public:
    OutboundScope(const CClientManager* manager,UInt32 slot)
        : m_state(SharedAdapter().BeginOutbound(manager,slot,this,m_key)) {}
    ~OutboundScope() { if (m_state==1) SharedAdapter().EndOutbound(m_key); }
    bool Allowed() const { return m_state>=0; }
};
PostOutcome Receive(CClientManager* manager,UInt32 slot,SOCKET socket,
    LPPER_IO_OPERATION_DATA io,DWORD* bytes,DWORD* flags);
PostOutcome Send(CClientManager* manager,UInt32 slot,SOCKET socket,
    LPPER_IO_OPERATION_DATA io,DWORD bytes,HANDLE port,CompletionLease* continuation=0);
void ReleaseCompletionIO(CClientManager* manager,CompletionLease& lease,LPPER_IO_OPERATION_DATA io);
} }
