#pragma once

#include <vector>
#include "RanLife.h"

// Agent-tier virtual-session foundation only. This file deliberately contains
// no socket, database, packet-layout or GLChar dependencies. An owning server
// thread must serialize all Registry calls.
namespace RanLife
{
    static const UInt32 VIRTUAL_SESSION_LIMIT = 500;
    static const UInt32 VIRTUAL_MAILBOX_LIMIT = 32;
    // Matches the legacy wire buffer ceiling without depending on network headers.
    // Mailbox entries own their bytes; no caller-owned packet pointer is retained.
    static const UInt32 VIRTUAL_MAILBOX_PAYLOAD_LIMIT = 2048;
    static const UInt32 VIRTUAL_NAME_CAPACITY = 33;
    static const UInt32 VIRTUAL_SLOT_UNBOUND = 0xFFFFFFFFU;

    struct VirtualSessionKey
    {
        UInt32 slot, generation;
        VirtualSessionKey(UInt32 value = 0, UInt32 epoch = 0)
            : slot(value), generation(epoch) {}
        bool IsValid() const { return slot != 0 && generation != 0; }
        bool operator==(const VirtualSessionKey& other) const
        { return slot == other.slot && generation == other.generation; }
        bool operator!=(const VirtualSessionKey& other) const
        { return !(*this == other); }
    };

    struct VirtualIdentity
    {
        UInt32 userId, charId;
        char name[VIRTUAL_NAME_CAPACITY];
        VirtualIdentity();
        bool Assign(UInt32 user, UInt32 character, const char* characterName);
        bool IsValid() const;
    };

    enum VirtualSessionState
    {
        VIRTUAL_EMPTY,
        VIRTUAL_RESERVED,
        VIRTUAL_AGENT_LOADING,
        VIRTUAL_AGENT_ONLINE,
        VIRTUAL_FIELD_LOADING,
        VIRTUAL_READY,
        VIRTUAL_STOPPING,
        VIRTUAL_FAILED
    };

    enum VirtualSlotFlag
    {
        VIRTUAL_SLOT_NONE           = 0x00,
        VIRTUAL_SLOT_SESSION        = 0x01,
        VIRTUAL_SLOT_AGENT_BOUND    = 0x02,
        VIRTUAL_SLOT_ONLINE         = 0x04,
        VIRTUAL_SLOT_FIELD_ASSIGNED = 0x08,
        VIRTUAL_SLOT_READY          = 0x10,
        VIRTUAL_SLOT_STOPPING       = 0x20,
        VIRTUAL_SLOT_FAILED         = 0x40
    };

    struct VirtualSlotBinding
    {
        UInt32 agentClientSlot, agentGaeaId, fieldServerId, fieldAgentSlot;
        UInt32 flags;
        VirtualSlotBinding();
        bool Has(UInt32 flag) const { return (flags & flag) == flag; }
        bool IsAgentBound() const
        { return agentClientSlot != VIRTUAL_SLOT_UNBOUND && agentGaeaId != VIRTUAL_SLOT_UNBOUND; }
        bool IsFieldBound() const
        { return fieldServerId != VIRTUAL_SLOT_UNBOUND && fieldAgentSlot != VIRTUAL_SLOT_UNBOUND; }
    };

    enum VirtualMailboxOrigin
    {
        VIRTUAL_ORIGIN_NONE,
        VIRTUAL_ORIGIN_CONTROL,
        VIRTUAL_ORIGIN_AGENT,
        VIRTUAL_ORIGIN_FIELD
    };

    enum VirtualMailboxKind
    {
        VIRTUAL_MESSAGE_NONE,
        VIRTUAL_MESSAGE_PACKET,
        VIRTUAL_MESSAGE_WHISPER,
        VIRTUAL_MESSAGE_PARTY,
        VIRTUAL_MESSAGE_SHOP,
        VIRTUAL_MESSAGE_SYSTEM
    };

    // Adapters may translate packets into stable values and/or retain one
    // bounded packet copy. No caller-owned pointer is retained by the mailbox.
    struct VirtualMailboxMessage
    {
        VirtualSessionKey target;
        UInt32 sequence, sourceCharId, code, correlation, argument0, argument1;
        UInt32 payloadSize;
        VirtualMailboxOrigin origin;
        VirtualMailboxKind kind;
        unsigned char payload[VIRTUAL_MAILBOX_PAYLOAD_LIMIT];
        VirtualMailboxMessage();
        bool IsValid() const;
        bool AssignPayload(const void* data, UInt32 size);
    };

    enum VirtualRouteResult
    {
        VIRTUAL_ROUTE_OK,
        VIRTUAL_ROUTE_NOT_FOUND,
        VIRTUAL_ROUTE_INVALID_MESSAGE,
        VIRTUAL_ROUTE_NOT_ONLINE,
        VIRTUAL_ROUTE_NOT_READY,
        VIRTUAL_ROUTE_FULL
    };

    struct VirtualSessionRecord
    {
        VirtualSessionKey key;
        VirtualIdentity identity;
        VirtualSlotBinding binding;
        VirtualSessionState state;
        UInt32 failureCode;
        VirtualSessionRecord();
        bool IsOnline() const { return binding.Has(VIRTUAL_SLOT_ONLINE); }
        bool IsReady() const { return binding.Has(VIRTUAL_SLOT_READY); }
    };

    class VirtualSessionRegistry
    {
    public:
        explicit VirtualSessionRegistry(UInt32 capacity = VIRTUAL_SESSION_LIMIT);

        UInt32 Capacity() const { return m_capacity; }
        UInt32 Count() const { return m_count; }
        UInt32 OnlineCount() const;
        UInt32 ReadyCount() const;

        bool Reserve(UInt32 userId, UInt32 charId, const char* name,
                     VirtualSessionKey& key);
        bool BeginAgentLoad(const VirtualSessionKey& key);
        bool MarkAgentOnline(const VirtualSessionKey& key,
                             UInt32 agentClientSlot, UInt32 agentGaeaId);
        bool BeginFieldLoad(const VirtualSessionKey& key, UInt32 fieldServerId);
        bool MarkReady(const VirtualSessionKey& key, UInt32 fieldAgentSlot);
        bool BeginStop(const VirtualSessionKey& key);
        bool MarkFailed(const VirtualSessionKey& key, UInt32 failureCode);
        bool Release(const VirtualSessionKey& key);

        const VirtualSessionRecord* Find(const VirtualSessionKey& key) const;
        const VirtualSessionRecord* FindByUser(UInt32 userId) const;
        const VirtualSessionRecord* FindByChar(UInt32 charId) const;
        const VirtualSessionRecord* FindByName(const char* name) const;
        const VirtualSessionRecord* FindByAgentClient(UInt32 agentClientSlot) const;

        VirtualRouteResult Post(const VirtualSessionKey& key,
                                const VirtualMailboxMessage& message);
        VirtualRouteResult PostToUser(UInt32 userId,
                                      const VirtualMailboxMessage& message);
        VirtualRouteResult PostToChar(UInt32 charId,
                                      const VirtualMailboxMessage& message);
        VirtualRouteResult PostToName(const char* name,
                                      const VirtualMailboxMessage& message);
        VirtualRouteResult PostToAgentClient(UInt32 agentClientSlot,
                                             const VirtualMailboxMessage& message);
        bool Pop(const VirtualSessionKey& key, VirtualMailboxMessage& message);
        UInt32 MailboxCount(const VirtualSessionKey& key) const;

    private:
        VirtualSessionRegistry(const VirtualSessionRegistry&);
        VirtualSessionRegistry& operator=(const VirtualSessionRegistry&);

        struct Entry
        {
            VirtualSessionRecord record;
            VirtualMailboxMessage mailbox[VIRTUAL_MAILBOX_LIMIT];
            UInt32 generation, mailboxHead, mailboxCount, nextMessageSequence;
            Entry();
            void ClearMailbox();
        };

        Entry* Resolve(const VirtualSessionKey& key);
        const Entry* Resolve(const VirtualSessionKey& key) const;
        Entry* FindEntryByUser(UInt32 userId);
        Entry* FindEntryByChar(UInt32 charId);
        Entry* FindEntryByName(const char* name);
        Entry* FindEntryByAgentClient(UInt32 agentClientSlot);
        const Entry* FindEntryByUser(UInt32 userId) const;
        const Entry* FindEntryByChar(UInt32 charId) const;
        const Entry* FindEntryByName(const char* name) const;
        const Entry* FindEntryByAgentClient(UInt32 agentClientSlot) const;
        bool AgentBindingInUse(const Entry* owner, UInt32 clientSlot, UInt32 gaeaId) const;
        bool FieldBindingInUse(const Entry* owner, UInt32 serverId, UInt32 agentSlot) const;
        VirtualRouteResult Post(Entry* entry, const VirtualMailboxMessage& message);

        UInt32 m_capacity, m_count;
        std::vector<Entry> m_entries;
    };

    const char* VirtualSessionStateName(VirtualSessionState state);
}
