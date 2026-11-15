#include "stdafx.h"
#include "RanLifeVirtualSession.h"

#include <string.h>

namespace RanLife
{
    namespace
    {
        bool NameByteValid(unsigned char value)
        {
            return value >= 0x20 && value != 0x7F;
        }

        unsigned char FoldAscii(unsigned char value)
        {
            return value >= 'A' && value <= 'Z' ?
                static_cast<unsigned char>(value - 'A' + 'a') : value;
        }

        bool NameValid(const char* value)
        {
            if (!value || !value[0]) return false;
            UInt32 length = 0;
            while (value[length])
            {
                if (length + 1 >= VIRTUAL_NAME_CAPACITY ||
                    !NameByteValid(static_cast<unsigned char>(value[length]))) return false;
                ++length;
            }
            return value[0] != ' ' && value[length - 1] != ' ';
        }

        bool NamesEqual(const char* left, const char* right)
        {
            if (!left || !right) return false;
            UInt32 index = 0;
            for (;; ++index)
            {
                const unsigned char a = FoldAscii(static_cast<unsigned char>(left[index]));
                const unsigned char b = FoldAscii(static_cast<unsigned char>(right[index]));
                if (a != b) return false;
                if (!a) return true;
            }
        }

        void CopyName(char* target, const char* source)
        {
            UInt32 index = 0;
            while (source[index])
            {
                target[index] = source[index];
                ++index;
            }
            target[index] = 0;
        }
    }

    VirtualIdentity::VirtualIdentity() : userId(0), charId(0)
    {
        name[0] = 0;
    }

    bool VirtualIdentity::Assign(UInt32 user, UInt32 character, const char* characterName)
    {
        if (!user || !character || !NameValid(characterName)) return false;
        VirtualIdentity value;
        value.userId = user;
        value.charId = character;
        CopyName(value.name, characterName);
        *this = value;
        return true;
    }

    bool VirtualIdentity::IsValid() const
    {
        return userId != 0 && charId != 0 && NameValid(name);
    }

    VirtualSlotBinding::VirtualSlotBinding()
        : agentClientSlot(VIRTUAL_SLOT_UNBOUND), agentGaeaId(VIRTUAL_SLOT_UNBOUND),
          fieldServerId(VIRTUAL_SLOT_UNBOUND), fieldAgentSlot(VIRTUAL_SLOT_UNBOUND),
          flags(VIRTUAL_SLOT_NONE)
    {}

    VirtualMailboxMessage::VirtualMailboxMessage()
        : sequence(0), sourceCharId(0), code(0), correlation(0),
          argument0(0), argument1(0), payloadSize(0), origin(VIRTUAL_ORIGIN_NONE),
          kind(VIRTUAL_MESSAGE_NONE)
    {
        payload[0] = 0;
    }

    bool VirtualMailboxMessage::IsValid() const
    {
        return origin >= VIRTUAL_ORIGIN_CONTROL && origin <= VIRTUAL_ORIGIN_FIELD &&
            kind >= VIRTUAL_MESSAGE_PACKET && kind <= VIRTUAL_MESSAGE_SYSTEM &&
            payloadSize <= VIRTUAL_MAILBOX_PAYLOAD_LIMIT;
    }

    bool VirtualMailboxMessage::AssignPayload(const void* data, UInt32 size)
    {
        if ((!data && size) || size > VIRTUAL_MAILBOX_PAYLOAD_LIMIT) return false;
        if (size) ::memcpy(payload, data, size);
        payloadSize = size;
        return true;
    }

    VirtualSessionRecord::VirtualSessionRecord()
        : state(VIRTUAL_EMPTY), failureCode(0)
    {}

    VirtualSessionRegistry::Entry::Entry()
        : generation(0), mailboxHead(0), mailboxCount(0), nextMessageSequence(0)
    {}

    void VirtualSessionRegistry::Entry::ClearMailbox()
    {
        mailboxHead = 0;
        mailboxCount = 0;
        nextMessageSequence = 0;
        for (UInt32 index = 0; index < VIRTUAL_MAILBOX_LIMIT; ++index)
            mailbox[index] = VirtualMailboxMessage();
    }

    VirtualSessionRegistry::VirtualSessionRegistry(UInt32 capacity)
        : m_capacity(capacity > VIRTUAL_SESSION_LIMIT ? VIRTUAL_SESSION_LIMIT : capacity),
          m_count(0), m_entries(m_capacity)
    {}

    UInt32 VirtualSessionRegistry::OnlineCount() const
    {
        UInt32 count = 0;
        for (UInt32 index = 0; index < m_capacity; ++index)
            if (m_entries[index].record.IsOnline()) ++count;
        return count;
    }

    UInt32 VirtualSessionRegistry::ReadyCount() const
    {
        UInt32 count = 0;
        for (UInt32 index = 0; index < m_capacity; ++index)
            if (m_entries[index].record.IsReady()) ++count;
        return count;
    }

    VirtualSessionRegistry::Entry* VirtualSessionRegistry::Resolve(const VirtualSessionKey& key)
    {
        if (!key.IsValid() || key.slot > m_capacity) return 0;
        Entry& entry = m_entries[key.slot - 1];
        return entry.record.state != VIRTUAL_EMPTY && entry.generation == key.generation ?
            &entry : 0;
    }

    const VirtualSessionRegistry::Entry* VirtualSessionRegistry::Resolve(const VirtualSessionKey& key) const
    {
        if (!key.IsValid() || key.slot > m_capacity) return 0;
        const Entry& entry = m_entries[key.slot - 1];
        return entry.record.state != VIRTUAL_EMPTY && entry.generation == key.generation ?
            &entry : 0;
    }

    VirtualSessionRegistry::Entry* VirtualSessionRegistry::FindEntryByUser(UInt32 userId)
    {
        for (UInt32 index = 0; index < m_capacity; ++index)
            if (m_entries[index].record.state != VIRTUAL_EMPTY &&
                m_entries[index].record.identity.userId == userId) return &m_entries[index];
        return 0;
    }

    const VirtualSessionRegistry::Entry* VirtualSessionRegistry::FindEntryByUser(UInt32 userId) const
    {
        for (UInt32 index = 0; index < m_capacity; ++index)
            if (m_entries[index].record.state != VIRTUAL_EMPTY &&
                m_entries[index].record.identity.userId == userId) return &m_entries[index];
        return 0;
    }

    VirtualSessionRegistry::Entry* VirtualSessionRegistry::FindEntryByChar(UInt32 charId)
    {
        for (UInt32 index = 0; index < m_capacity; ++index)
            if (m_entries[index].record.state != VIRTUAL_EMPTY &&
                m_entries[index].record.identity.charId == charId) return &m_entries[index];
        return 0;
    }

    const VirtualSessionRegistry::Entry* VirtualSessionRegistry::FindEntryByChar(UInt32 charId) const
    {
        for (UInt32 index = 0; index < m_capacity; ++index)
            if (m_entries[index].record.state != VIRTUAL_EMPTY &&
                m_entries[index].record.identity.charId == charId) return &m_entries[index];
        return 0;
    }

    VirtualSessionRegistry::Entry* VirtualSessionRegistry::FindEntryByName(const char* name)
    {
        if (!NameValid(name)) return 0;
        for (UInt32 index = 0; index < m_capacity; ++index)
            if (m_entries[index].record.state != VIRTUAL_EMPTY &&
                NamesEqual(m_entries[index].record.identity.name, name)) return &m_entries[index];
        return 0;
    }

    const VirtualSessionRegistry::Entry* VirtualSessionRegistry::FindEntryByName(const char* name) const
    {
        if (!NameValid(name)) return 0;
        for (UInt32 index = 0; index < m_capacity; ++index)
            if (m_entries[index].record.state != VIRTUAL_EMPTY &&
                NamesEqual(m_entries[index].record.identity.name, name)) return &m_entries[index];
        return 0;
    }

    VirtualSessionRegistry::Entry* VirtualSessionRegistry::FindEntryByAgentClient(
        UInt32 agentClientSlot)
    {
        for (UInt32 index = 0; index < m_capacity; ++index)
            if (m_entries[index].record.state != VIRTUAL_EMPTY &&
                m_entries[index].record.binding.Has(VIRTUAL_SLOT_AGENT_BOUND) &&
                m_entries[index].record.binding.agentClientSlot == agentClientSlot)
                return &m_entries[index];
        return 0;
    }

    const VirtualSessionRegistry::Entry* VirtualSessionRegistry::FindEntryByAgentClient(
        UInt32 agentClientSlot) const
    {
        for (UInt32 index = 0; index < m_capacity; ++index)
            if (m_entries[index].record.state != VIRTUAL_EMPTY &&
                m_entries[index].record.binding.Has(VIRTUAL_SLOT_AGENT_BOUND) &&
                m_entries[index].record.binding.agentClientSlot == agentClientSlot)
                return &m_entries[index];
        return 0;
    }

    bool VirtualSessionRegistry::Reserve(UInt32 userId, UInt32 charId, const char* name,
                                         VirtualSessionKey& key)
    {
        key = VirtualSessionKey();
        VirtualIdentity identity;
        if (!identity.Assign(userId, charId, name) || m_count >= m_capacity ||
            FindEntryByUser(userId) || FindEntryByChar(charId) || FindEntryByName(name)) return false;

        for (UInt32 index = 0; index < m_capacity; ++index)
        {
            Entry& entry = m_entries[index];
            if (entry.record.state != VIRTUAL_EMPTY || entry.generation == 0xFFFFFFFFU) continue;
            ++entry.generation;
            entry.ClearMailbox();
            entry.record = VirtualSessionRecord();
            entry.record.key = VirtualSessionKey(index + 1, entry.generation);
            entry.record.identity = identity;
            entry.record.state = VIRTUAL_RESERVED;
            entry.record.binding.flags = VIRTUAL_SLOT_SESSION;
            ++m_count;
            key = entry.record.key;
            return true;
        }
        return false;
    }

    bool VirtualSessionRegistry::BeginAgentLoad(const VirtualSessionKey& key)
    {
        Entry* entry = Resolve(key);
        if (!entry || entry->record.state != VIRTUAL_RESERVED) return false;
        entry->record.state = VIRTUAL_AGENT_LOADING;
        return true;
    }

    bool VirtualSessionRegistry::AgentBindingInUse(const Entry* owner, UInt32 clientSlot,
                                                    UInt32 gaeaId) const
    {
        for (UInt32 index = 0; index < m_capacity; ++index)
        {
            const Entry& entry = m_entries[index];
            if (&entry == owner || entry.record.state == VIRTUAL_EMPTY ||
                !entry.record.binding.Has(VIRTUAL_SLOT_AGENT_BOUND)) continue;
            if (entry.record.binding.agentClientSlot == clientSlot ||
                entry.record.binding.agentGaeaId == gaeaId) return true;
        }
        return false;
    }

    bool VirtualSessionRegistry::MarkAgentOnline(const VirtualSessionKey& key,
                                                 UInt32 agentClientSlot, UInt32 agentGaeaId)
    {
        Entry* entry = Resolve(key);
        if (!entry || entry->record.state != VIRTUAL_AGENT_LOADING ||
            agentClientSlot == VIRTUAL_SLOT_UNBOUND || agentGaeaId == VIRTUAL_SLOT_UNBOUND ||
            AgentBindingInUse(entry, agentClientSlot, agentGaeaId)) return false;
        entry->record.binding.agentClientSlot = agentClientSlot;
        entry->record.binding.agentGaeaId = agentGaeaId;
        entry->record.binding.flags |= VIRTUAL_SLOT_AGENT_BOUND | VIRTUAL_SLOT_ONLINE;
        entry->record.state = VIRTUAL_AGENT_ONLINE;
        return true;
    }

    bool VirtualSessionRegistry::BeginFieldLoad(const VirtualSessionKey& key, UInt32 fieldServerId)
    {
        Entry* entry = Resolve(key);
        if (!entry || entry->record.state != VIRTUAL_AGENT_ONLINE ||
            fieldServerId == VIRTUAL_SLOT_UNBOUND) return false;
        entry->record.binding.fieldServerId = fieldServerId;
        entry->record.binding.fieldAgentSlot = VIRTUAL_SLOT_UNBOUND;
        entry->record.binding.flags |= VIRTUAL_SLOT_FIELD_ASSIGNED;
        entry->record.state = VIRTUAL_FIELD_LOADING;
        return true;
    }

    bool VirtualSessionRegistry::FieldBindingInUse(const Entry* owner, UInt32 serverId,
                                                    UInt32 agentSlot) const
    {
        for (UInt32 index = 0; index < m_capacity; ++index)
        {
            const Entry& entry = m_entries[index];
            if (&entry == owner || entry.record.state == VIRTUAL_EMPTY ||
                !entry.record.binding.IsFieldBound()) continue;
            if (entry.record.binding.fieldServerId == serverId &&
                entry.record.binding.fieldAgentSlot == agentSlot) return true;
        }
        return false;
    }

    bool VirtualSessionRegistry::MarkReady(const VirtualSessionKey& key, UInt32 fieldAgentSlot)
    {
        Entry* entry = Resolve(key);
        if (!entry || entry->record.state != VIRTUAL_FIELD_LOADING ||
            fieldAgentSlot == VIRTUAL_SLOT_UNBOUND ||
            FieldBindingInUse(entry, entry->record.binding.fieldServerId, fieldAgentSlot)) return false;
        entry->record.binding.fieldAgentSlot = fieldAgentSlot;
        entry->record.binding.flags |= VIRTUAL_SLOT_READY;
        entry->record.state = VIRTUAL_READY;
        return true;
    }

    bool VirtualSessionRegistry::BeginStop(const VirtualSessionKey& key)
    {
        Entry* entry = Resolve(key);
        if (!entry || entry->record.state == VIRTUAL_STOPPING ||
            entry->record.state == VIRTUAL_FAILED) return false;
        entry->record.state = VIRTUAL_STOPPING;
        entry->record.binding.flags &= ~(VIRTUAL_SLOT_ONLINE | VIRTUAL_SLOT_READY);
        entry->record.binding.flags |= VIRTUAL_SLOT_STOPPING;
        entry->ClearMailbox();
        return true;
    }

    bool VirtualSessionRegistry::MarkFailed(const VirtualSessionKey& key, UInt32 failureCode)
    {
        Entry* entry = Resolve(key);
        if (!entry || !failureCode || entry->record.state == VIRTUAL_STOPPING ||
            entry->record.state == VIRTUAL_FAILED) return false;
        entry->record.state = VIRTUAL_FAILED;
        entry->record.failureCode = failureCode;
        entry->record.binding.flags &= ~(VIRTUAL_SLOT_ONLINE | VIRTUAL_SLOT_READY);
        entry->record.binding.flags |= VIRTUAL_SLOT_FAILED;
        entry->ClearMailbox();
        return true;
    }

    bool VirtualSessionRegistry::Release(const VirtualSessionKey& key)
    {
        Entry* entry = Resolve(key);
        if (!entry || (entry->record.state != VIRTUAL_STOPPING &&
            entry->record.state != VIRTUAL_FAILED &&
            entry->record.state != VIRTUAL_RESERVED)) return false;
        entry->ClearMailbox();
        entry->record = VirtualSessionRecord();
        --m_count;
        return true;
    }

    const VirtualSessionRecord* VirtualSessionRegistry::Find(const VirtualSessionKey& key) const
    {
        const Entry* entry = Resolve(key);
        return entry ? &entry->record : 0;
    }

    const VirtualSessionRecord* VirtualSessionRegistry::FindByUser(UInt32 userId) const
    {
        const Entry* entry = FindEntryByUser(userId);
        return entry ? &entry->record : 0;
    }

    const VirtualSessionRecord* VirtualSessionRegistry::FindByChar(UInt32 charId) const
    {
        const Entry* entry = FindEntryByChar(charId);
        return entry ? &entry->record : 0;
    }

    const VirtualSessionRecord* VirtualSessionRegistry::FindByName(const char* name) const
    {
        const Entry* entry = FindEntryByName(name);
        return entry ? &entry->record : 0;
    }

    const VirtualSessionRecord* VirtualSessionRegistry::FindByAgentClient(
        UInt32 agentClientSlot) const
    {
        const Entry* entry = FindEntryByAgentClient(agentClientSlot);
        return entry ? &entry->record : 0;
    }

    VirtualRouteResult VirtualSessionRegistry::Post(Entry* entry,
                                                     const VirtualMailboxMessage& message)
    {
        if (!entry) return VIRTUAL_ROUTE_NOT_FOUND;
        if (!message.IsValid()) return VIRTUAL_ROUTE_INVALID_MESSAGE;
        if (!entry->record.IsOnline()) return VIRTUAL_ROUTE_NOT_ONLINE;
        if (message.origin == VIRTUAL_ORIGIN_FIELD && !entry->record.IsReady())
            return VIRTUAL_ROUTE_NOT_READY;
        if (entry->mailboxCount >= VIRTUAL_MAILBOX_LIMIT) return VIRTUAL_ROUTE_FULL;

        UInt32 sequence = entry->nextMessageSequence + 1;
        if (!sequence) sequence = 1;
        entry->nextMessageSequence = sequence;
        const UInt32 tail = (entry->mailboxHead + entry->mailboxCount) % VIRTUAL_MAILBOX_LIMIT;
        entry->mailbox[tail] = message;
        entry->mailbox[tail].target = entry->record.key;
        entry->mailbox[tail].sequence = sequence;
        ++entry->mailboxCount;
        return VIRTUAL_ROUTE_OK;
    }

    VirtualRouteResult VirtualSessionRegistry::Post(const VirtualSessionKey& key,
                                                     const VirtualMailboxMessage& message)
    {
        return Post(Resolve(key), message);
    }

    VirtualRouteResult VirtualSessionRegistry::PostToUser(UInt32 userId,
                                                           const VirtualMailboxMessage& message)
    {
        return Post(FindEntryByUser(userId), message);
    }

    VirtualRouteResult VirtualSessionRegistry::PostToChar(UInt32 charId,
                                                           const VirtualMailboxMessage& message)
    {
        return Post(FindEntryByChar(charId), message);
    }

    VirtualRouteResult VirtualSessionRegistry::PostToName(const char* name,
                                                           const VirtualMailboxMessage& message)
    {
        return Post(FindEntryByName(name), message);
    }

    VirtualRouteResult VirtualSessionRegistry::PostToAgentClient(
        UInt32 agentClientSlot, const VirtualMailboxMessage& message)
    {
        return Post(FindEntryByAgentClient(agentClientSlot), message);
    }

    bool VirtualSessionRegistry::Pop(const VirtualSessionKey& key,
                                     VirtualMailboxMessage& message)
    {
        Entry* entry = Resolve(key);
        if (!entry || !entry->mailboxCount) return false;
        message = entry->mailbox[entry->mailboxHead];
        entry->mailbox[entry->mailboxHead] = VirtualMailboxMessage();
        entry->mailboxHead = (entry->mailboxHead + 1) % VIRTUAL_MAILBOX_LIMIT;
        --entry->mailboxCount;
        return true;
    }

    UInt32 VirtualSessionRegistry::MailboxCount(const VirtualSessionKey& key) const
    {
        const Entry* entry = Resolve(key);
        return entry ? entry->mailboxCount : 0;
    }

    const char* VirtualSessionStateName(VirtualSessionState state)
    {
        switch (state)
        {
        case VIRTUAL_EMPTY: return "empty";
        case VIRTUAL_RESERVED: return "reserved";
        case VIRTUAL_AGENT_LOADING: return "agent-loading";
        case VIRTUAL_AGENT_ONLINE: return "agent-online";
        case VIRTUAL_FIELD_LOADING: return "field-loading";
        case VIRTUAL_READY: return "ready";
        case VIRTUAL_STOPPING: return "stopping";
        case VIRTUAL_FAILED: return "failed";
        }
        return "invalid";
    }
}
