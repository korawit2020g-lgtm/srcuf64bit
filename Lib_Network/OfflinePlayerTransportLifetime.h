#pragma once
#include <map>
#include <functional>

// Transport lifetime model only: no sockets, IOCP calls, locks, DB or controller.
// A SINGLE external lock must cover every call for this core, including the
// whole BeginPost -> actual WSA call -> FinishPost interval and the whole
// Freeze -> actual CloseSocket -> Seal interval. Completion workers acquire
// that same lock before lookup/claim, so cannot claim before FinishPost.
//
// Adapter obligations cannot be proven by a pure model:
// * Bind from connection birth; keep the manager/socket identity authoritative.
// * POST_ACCEPTED means real success/PENDING; POST_SYNTHETIC means the send
//   failed immediately but PostQueuedCompletionStatus SUCCEEDED. A failed
//   receive or failed synthetic post uses POST_FAILED_NO_COMPLETION instead.
// * Never return/reuse an OVERLAPPED until Retire or failed-post retirement.
// * The handler lease spans ALL buffer access, close decisions and reposts.
// * Register the actual MSG_LIST before publishing it; QueueEnd only after
//   processing/skipping it and before returning that message to its pool.
// * A sealed socket is really closed, not merely requested to close. Release
//   additionally requires the caller's final-save/ownership acknowledgement.
// * Keep one core alive for the whole owning transport lifetime. Do not reset
//   its epochs by recreating it while any old kernel/handler/message work lives.
// * IOCP supplies only a pointer/key, not our operation token. Pointer reuse is
//   safe only if the above terminal-completion rule was obeyed; no model can
//   distinguish a forged duplicate kernel completion after pointer reuse.
namespace OfflinePlayer
{
namespace Transport
{
    typedef unsigned int UInt32;
    typedef unsigned __int64 Sequence;
    typedef unsigned __int64 SocketIdentity;
    typedef char TransportUInt32MustBeFourBytes[sizeof(UInt32)==4 ? 1 : -1];
    typedef char TransportSequenceMustBeEightBytes[sizeof(Sequence)==8 ? 1 : -1];

    enum IoKind { IO_RECEIVE=1, IO_SEND=2 };
    enum PostResult { POST_ACCEPTED=1, POST_SYNTHETIC, POST_FAILED_NO_COMPLETION };

    struct EndpointKey
    {
        const void* manager;
        UInt32 slot;
        Sequence epoch;
        EndpointKey() : manager(0), slot(0xffffffffU), epoch(0) {}
        bool Valid() const { return manager && slot!=0xffffffffU && epoch; }
        bool Same(const EndpointKey& other) const
        { return manager==other.manager && slot==other.slot && epoch==other.epoch; }
    };
    struct OperationKey
    {
        EndpointKey endpoint;
        const void* overlapped;
        Sequence token;
        IoKind kind;
        OperationKey() : overlapped(0), token(0), kind(IO_RECEIVE) {}
        bool Same(const OperationKey& other) const
        {
            return endpoint.Same(other.endpoint) && overlapped==other.overlapped &&
                token==other.token && kind==other.kind;
        }
    };
    struct HandlerKey
    {
        EndpointKey endpoint;
        Sequence token, sourceOperation;
        HandlerKey() : token(0), sourceOperation(0) {}
        bool Same(const HandlerKey& other) const
        {
            return endpoint.Same(other.endpoint) && token==other.token &&
                sourceOperation==other.sourceOperation;
        }
    };
    struct QueueKey
    {
        EndpointKey endpoint;
        const void* message;
        Sequence token;
        QueueKey() : message(0), token(0) {}
        bool Same(const QueueKey& other) const
        { return endpoint.Same(other.endpoint) && message==other.message && token==other.token; }
    };
    struct Snapshot
    {
        SocketIdentity socketIdentity;
        UInt32 io, handlers, queued, posting;
        bool frozen, sealed;
        Snapshot() : socketIdentity(0), io(0), handlers(0), queued(0), posting(0),
            frozen(false), sealed(false) {}
    };
    struct Limits
    {
        UInt32 endpoints, operations, handlers, queued;
        Sequence sequenceCeiling;
        Limits(UInt32 maxEndpoints=4096U, UInt32 maxOperations=40000U,
            UInt32 maxHandlers=40000U, UInt32 maxQueued=100000U,
            Sequence maxSequence=((~Sequence(0))>>1))
            : endpoints(maxEndpoints), operations(maxOperations), handlers(maxHandlers),
              queued(maxQueued), sequenceCeiling(maxSequence) {}
        bool Valid() const
        {
            return endpoints && endpoints<=0x7fffffffU &&
                operations && operations<=0x7fffffffU &&
                handlers && handlers<=0x7fffffffU && queued && queued<=0x7fffffffU &&
                sequenceCeiling && sequenceCeiling<=((~Sequence(0))>>1);
        }
    };

    class LifetimeCore
    {
        struct Address
        {
            const void* manager;
            UInt32 slot;
            Address(const void* value,UInt32 number) : manager(value),slot(number) {}
            bool operator<(const Address& other) const
            {
                if (manager!=other.manager) return std::less<const void*>()(manager,other.manager);
                return slot<other.slot;
            }
        };
        struct EndpointRecord { EndpointKey key; Snapshot state; };
        enum OperationState { OP_POSTING, OP_PENDING, OP_SYNTHETIC, OP_COMPLETING };
        struct OperationRecord
        {
            OperationKey key;
            OperationState state;
            Sequence handler;
            OperationRecord() : state(OP_POSTING), handler(0) {}
        };
        struct HandlerRecord { HandlerKey key; };
        struct QueueRecord { QueueKey key; };
        typedef std::map<Address,EndpointRecord> Endpoints;
        typedef std::map<const void*,OperationRecord,std::less<const void*> > Operations;
        typedef std::map<Sequence,HandlerRecord> Handlers;
        typedef std::map<const void*,QueueRecord,std::less<const void*> > Queues;

    public:
        explicit LifetimeCore(const Limits& limits=Limits())
            : m_limits(limits), m_epochSequence(0), m_operationSequence(0),
              m_handlerSequence(0), m_queueSequence(0) {}

        bool Bind(const void* manager,UInt32 slot,SocketIdentity socketIdentity,EndpointKey& output)
        {
            output=EndpointKey();
            const Address address(manager,slot);
            if (!m_limits.Valid() || !manager || slot==0xffffffffU ||
                m_endpoints.size()>=m_limits.endpoints || m_endpoints.find(address)!=m_endpoints.end())
                return false;
            EndpointRecord record;
            if (!Next(m_epochSequence,record.key.epoch)) return false;
            record.key.manager=manager; record.key.slot=slot;
            record.state.socketIdentity=socketIdentity; // Adapter checked INVALID_SOCKET.
            try { if (!m_endpoints.insert(std::make_pair(address,record)).second) return false; }
            catch (...) { return false; } // Nothing was posted or exposed.
            output=record.key;
            return true;
        }

        bool BeginPost(const EndpointKey& endpoint,const void* overlapped,IoKind kind,OperationKey& output)
        {
            output=OperationKey();
            EndpointRecord* owner=FindEndpoint(endpoint);
            if (!owner || owner->state.frozen || owner->state.sealed || !overlapped ||
                (kind!=IO_RECEIVE && kind!=IO_SEND) || m_operations.size()>=m_limits.operations ||
                m_operations.find(overlapped)!=m_operations.end()) return false;
            OperationRecord record;
            if (!Next(m_operationSequence,record.key.token)) return false;
            record.key.endpoint=endpoint; record.key.overlapped=overlapped; record.key.kind=kind;
            try { if (!m_operations.insert(std::make_pair(overlapped,record)).second) return false; }
            catch (...) { return false; }
            ++owner->state.io; ++owner->state.posting;
            output=record.key;
            return true;
        }

        bool FinishPost(const OperationKey& operation,PostResult result)
        {
            OperationRecord* record=FindOperationRecord(operation);
            EndpointRecord* owner=FindEndpoint(operation.endpoint);
            if (!record || !owner || record->state!=OP_POSTING || !owner->state.posting ||
                !owner->state.io || (result!=POST_ACCEPTED && result!=POST_SYNTHETIC &&
                result!=POST_FAILED_NO_COMPLETION) ||
                (result==POST_SYNTHETIC && operation.kind!=IO_SEND)) return false;
            --owner->state.posting;
            if (result==POST_FAILED_NO_COMPLETION)
            {
                --owner->state.io;
                m_operations.erase(operation.overlapped);
            }
            else record->state=result==POST_ACCEPTED ? OP_PENDING : OP_SYNTHETIC;
            return true;
        }

        bool FindOperation(const void* manager,UInt32 slot,const void* overlapped,OperationKey& output) const
        {
            output=OperationKey();
            Operations::const_iterator i=m_operations.find(overlapped);
            if (i==m_operations.end() || i->second.key.endpoint.manager!=manager ||
                i->second.key.endpoint.slot!=slot ||
                (i->second.state!=OP_PENDING && i->second.state!=OP_SYNTHETIC)) return false;
            output=i->second.key;
            return true;
        }

        bool BeginCompletion(const OperationKey& operation,HandlerKey& output)
        {
            output=HandlerKey();
            OperationRecord* record=FindOperationRecord(operation);
            EndpointRecord* owner=FindEndpoint(operation.endpoint);
            if (!record || !owner || (record->state!=OP_PENDING && record->state!=OP_SYNTHETIC) ||
                m_handlers.size()>=m_limits.handlers) return false;
            HandlerRecord handler;
            if (!Next(m_handlerSequence,handler.key.token)) return false;
            handler.key.endpoint=operation.endpoint; handler.key.sourceOperation=operation.token;
            try { if (!m_handlers.insert(std::make_pair(handler.key.token,handler)).second) return false; }
            catch (...) { return false; }
            record->state=OP_COMPLETING; record->handler=handler.key.token;
            ++owner->state.handlers;
            output=handler.key;
            return true;
        }

        bool Retire(const OperationKey& operation)
        {
            OperationRecord* record=FindOperationRecord(operation);
            EndpointRecord* owner=FindEndpoint(operation.endpoint);
            if (!record || !owner || record->state!=OP_COMPLETING || !record->handler ||
                !owner->state.io || m_handlers.find(record->handler)==m_handlers.end()) return false;
            --owner->state.io;
            m_operations.erase(operation.overlapped);
            return true;
        }

        bool Repost(const HandlerKey& handler,const OperationKey& oldOperation,OperationKey& output)
        {
            // In-place key replacement is safe, including a refused repost:
            // the caller must still retain the old key to retire that object.
            const OperationKey previous=oldOperation;
            if (&output!=&oldOperation) output=OperationKey();
            OperationRecord* record=FindOperationRecord(previous);
            EndpointRecord* owner=FindEndpoint(previous.endpoint);
            if (!FindHandler(handler) || !record || !owner || owner->state.frozen || owner->state.sealed ||
                previous.kind!=IO_SEND || record->state!=OP_COMPLETING ||
                record->handler!=handler.token || !handler.endpoint.Same(previous.endpoint) ||
                handler.sourceOperation!=previous.token) return false;
            Sequence token=0;
            if (!Next(m_operationSequence,token)) return false;
            // Keep the same IO owner counted across a partial-send repost.
            // The old handler still owns its separate continuation lease.
            record->key.token=token; record->state=OP_POSTING; record->handler=0;
            ++owner->state.posting;
            output=record->key;
            return true;
        }

        bool EndHandler(const HandlerKey& handler)
        {
            if (!FindHandler(handler)) return false;
            EndpointRecord* owner=FindEndpoint(handler.endpoint);
            if (!owner || !owner->state.handlers) return false;
            // Never orphan an IO object still being handled; retire or transfer it first.
            for (Operations::const_iterator i=m_operations.begin();i!=m_operations.end();++i)
                if (i->second.state==OP_COMPLETING && i->second.handler==handler.token) return false;
            --owner->state.handlers;
            m_handlers.erase(handler.token);
            return true;
        }

        bool QueueBegin(const EndpointKey& endpoint,const void* message,QueueKey& output)
        {
            output=QueueKey();
            EndpointRecord* owner=FindEndpoint(endpoint);
            if (!owner || owner->state.frozen || owner->state.sealed || !message ||
                m_queues.size()>=m_limits.queued || m_queues.find(message)!=m_queues.end()) return false;
            QueueRecord record;
            if (!Next(m_queueSequence,record.key.token)) return false;
            record.key.endpoint=endpoint; record.key.message=message;
            try { if (!m_queues.insert(std::make_pair(message,record)).second) return false; }
            catch (...) { return false; }
            ++owner->state.queued;
            output=record.key;
            return true;
        }

        bool FindQueue(const void* message,QueueKey& output) const
        {
            output=QueueKey();
            Queues::const_iterator i=m_queues.find(message);
            if (i==m_queues.end()) return false;
            output=i->second.key;
            return true;
        }

        bool QueueEnd(const QueueKey& queue)
        {
            Queues::iterator i=m_queues.find(queue.message);
            EndpointRecord* owner=FindEndpoint(queue.endpoint);
            if (i==m_queues.end() || !i->second.key.Same(queue) || !owner || !owner->state.queued)
                return false;
            --owner->state.queued;
            m_queues.erase(i);
            return true;
        }

        bool Freeze(const EndpointKey& endpoint)
        {
            EndpointRecord* owner=FindEndpoint(endpoint);
            if (!owner || owner->state.posting) return false;
            owner->state.frozen=true;
            return true;
        }

        bool Seal(const EndpointKey& endpoint)
        {
            EndpointRecord* owner=FindEndpoint(endpoint);
            if (!owner || !owner->state.frozen || owner->state.posting) return false;
            owner->state.sealed=true; // The trusted adapter has actually closed this socket.
            return true;
        }

        bool AllowNetworkDispatch(const EndpointKey& endpoint) const
        {
            const EndpointRecord* owner=FindEndpoint(endpoint);
            return owner && !owner->state.frozen && !owner->state.sealed;
        }

        bool CanRelease(const EndpointKey& endpoint) const
        {
            const EndpointRecord* owner=FindEndpoint(endpoint);
            return owner && owner->state.frozen && owner->state.sealed &&
                !owner->state.io && !owner->state.handlers && !owner->state.queued && !owner->state.posting;
        }

        bool Release(const EndpointKey& endpoint)
        {
            if (!CanRelease(endpoint)) return false;
            m_endpoints.erase(Address(endpoint.manager,endpoint.slot));
            return true;
        }

        bool ReadSnapshot(const EndpointKey& endpoint,Snapshot& output) const
        {
            output=Snapshot();
            const EndpointRecord* owner=FindEndpoint(endpoint);
            if (!owner) return false;
            output=owner->state;
            return true;
        }

        UInt32 EndpointCount() const { return UInt32(m_endpoints.size()); }
        UInt32 OperationCount() const { return UInt32(m_operations.size()); }
        UInt32 HandlerCount() const { return UInt32(m_handlers.size()); }
        UInt32 QueueCount() const { return UInt32(m_queues.size()); }

    private:
        LifetimeCore(const LifetimeCore&);
        LifetimeCore& operator=(const LifetimeCore&);

        bool Next(Sequence& current,Sequence& output)
        {
            if (current>=m_limits.sequenceCeiling) return false;
            output=++current;
            return true;
        }
        EndpointRecord* FindEndpoint(const EndpointKey& endpoint)
        {
            if (!endpoint.Valid()) return 0;
            Endpoints::iterator i=m_endpoints.find(Address(endpoint.manager,endpoint.slot));
            return i!=m_endpoints.end() && i->second.key.Same(endpoint) ? &i->second : 0;
        }
        const EndpointRecord* FindEndpoint(const EndpointKey& endpoint) const
        {
            if (!endpoint.Valid()) return 0;
            Endpoints::const_iterator i=m_endpoints.find(Address(endpoint.manager,endpoint.slot));
            return i!=m_endpoints.end() && i->second.key.Same(endpoint) ? &i->second : 0;
        }
        OperationRecord* FindOperationRecord(const OperationKey& operation)
        {
            Operations::iterator i=m_operations.find(operation.overlapped);
            return i!=m_operations.end() && i->second.key.Same(operation) ? &i->second : 0;
        }
        const HandlerRecord* FindHandler(const HandlerKey& handler) const
        {
            Handlers::const_iterator i=m_handlers.find(handler.token);
            return i!=m_handlers.end() && i->second.key.Same(handler) ? &i->second : 0;
        }

        Limits m_limits;
        Sequence m_epochSequence,m_operationSequence,m_handlerSequence,m_queueSequence;
        Endpoints m_endpoints;
        Operations m_operations;
        Handlers m_handlers;
        Queues m_queues;
    };
}
}
