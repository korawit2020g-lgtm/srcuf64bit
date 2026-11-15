#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../Lib_Client/G-Logic/RanLife/RanLifeVirtualSession.h"

using namespace RanLife;

static unsigned long checks = 0;
#define CHECK(value) do { ++checks; if (!(value)) { \
    printf("FAIL line %d: %s\n", __LINE__, #value); exit(1); } } while (0)

static VirtualMailboxMessage AgentMessage(UInt32 code)
{
    VirtualMailboxMessage message;
    message.origin = VIRTUAL_ORIGIN_AGENT;
    message.kind = VIRTUAL_MESSAGE_PACKET;
    message.code = code;
    return message;
}

static VirtualMailboxMessage FieldMessage(UInt32 code)
{
    VirtualMailboxMessage message = AgentMessage(code);
    message.origin = VIRTUAL_ORIGIN_FIELD;
    return message;
}

static void MakeOnline(VirtualSessionRegistry& registry, const VirtualSessionKey& key,
                       UInt32 clientSlot, UInt32 gaeaId)
{
    CHECK(registry.BeginAgentLoad(key));
    CHECK(registry.MarkAgentOnline(key, clientSlot, gaeaId));
}

static void MakeReady(VirtualSessionRegistry& registry, const VirtualSessionKey& key,
                      UInt32 clientSlot, UInt32 gaeaId,
                      UInt32 fieldServer, UInt32 fieldSlot)
{
    MakeOnline(registry, key, clientSlot, gaeaId);
    CHECK(registry.BeginFieldLoad(key, fieldServer));
    CHECK(registry.MarkReady(key, fieldSlot));
}

static void TestIdentityAndCapacity()
{
    VirtualSessionRegistry registry(2);
    VirtualSessionKey first, second, rejected(9, 9);
    CHECK(registry.Capacity() == 2 && registry.Count() == 0);
    CHECK(registry.Reserve(1500000000U, 196, "lilNii", first));
    CHECK(first.IsValid() && registry.Count() == 1);
    CHECK(!registry.Reserve(1500000000U, 197, "unique-a", rejected));
    CHECK(!rejected.IsValid());
    CHECK(!registry.Reserve(1500000001U, 196, "unique-b", rejected));
    CHECK(!registry.Reserve(1500000001U, 197, "LILNII", rejected));
    CHECK(!registry.Reserve(1500000001U, 197, " leading", rejected));
    CHECK(!registry.Reserve(1500000001U, 197, "trailing ", rejected));
    CHECK(registry.Reserve(1500000001U, 197, "Mizuki", second));
    CHECK(!registry.Reserve(1500000002U, 198, "third", rejected));
    CHECK(registry.Count() == 2);
    CHECK(registry.FindByUser(1500000000U)->key == first);
    CHECK(registry.FindByChar(197)->key == second);
    CHECK(registry.FindByName("mizuki")->key == second);
    CHECK(registry.FindByName(0) == 0);

    VirtualSessionRegistry clamped(999);
    CHECK(clamped.Capacity() == VIRTUAL_SESSION_LIMIT);
}

static void TestLifecycleAndGeneration()
{
    VirtualSessionRegistry registry(1);
    VirtualSessionKey key;
    CHECK(registry.Reserve(1, 10, "alpha", key));
    CHECK(registry.Find(key)->state == VIRTUAL_RESERVED);
    CHECK(!registry.MarkAgentOnline(key, 100, 0));
    CHECK(!registry.MarkReady(key, 200));
    CHECK(registry.BeginAgentLoad(key));
    CHECK(!registry.BeginAgentLoad(key));
    CHECK(registry.MarkAgentOnline(key, 100, 0));
    CHECK(registry.Find(key)->IsOnline());
    CHECK(registry.OnlineCount() == 1 && registry.ReadyCount() == 0);
    CHECK(registry.BeginFieldLoad(key, 0));
    CHECK(registry.MarkReady(key, 200));
    CHECK(registry.Find(key)->state == VIRTUAL_READY);
    CHECK(registry.Find(key)->binding.IsFieldBound());
    CHECK(registry.ReadyCount() == 1);
    CHECK(!registry.Release(key));
    CHECK(registry.BeginStop(key));
    CHECK(!registry.Find(key)->IsOnline() && !registry.Find(key)->IsReady());
    CHECK(registry.Find(key)->binding.Has(VIRTUAL_SLOT_STOPPING));
    CHECK(registry.Release(key) && registry.Count() == 0);
    CHECK(registry.Find(key) == 0);

    VirtualSessionKey replacement;
    CHECK(registry.Reserve(1, 10, "alpha", replacement));
    CHECK(replacement.slot == key.slot && replacement.generation > key.generation);
    CHECK(registry.Find(key) == 0 && registry.Find(replacement) != 0);
}

static void TestBindingUniquenessAndFailure()
{
    VirtualSessionRegistry registry(3);
    VirtualSessionKey a, b, c;
    CHECK(registry.Reserve(1, 11, "a", a));
    CHECK(registry.Reserve(2, 12, "b", b));
    CHECK(registry.Reserve(3, 13, "c", c));
    CHECK(registry.BeginAgentLoad(a));
    CHECK(registry.BeginAgentLoad(b));
    CHECK(registry.BeginAgentLoad(c));
    CHECK(registry.MarkAgentOnline(a, 100, 0));
    CHECK(!registry.MarkAgentOnline(b, 100, 1));
    CHECK(!registry.MarkAgentOnline(b, 101, 0));
    CHECK(registry.MarkAgentOnline(b, 101, 1));
    CHECK(registry.MarkAgentOnline(c, 102, 2));
    CHECK(registry.BeginFieldLoad(a, 7));
    CHECK(registry.BeginFieldLoad(b, 7));
    CHECK(registry.BeginFieldLoad(c, 8));
    CHECK(registry.MarkReady(a, 300));
    CHECK(!registry.MarkReady(b, 300));
    CHECK(registry.MarkReady(b, 301));
    CHECK(registry.MarkReady(c, 300)); // Same slot is valid on another Field.
    CHECK(registry.MarkFailed(b, 77));
    CHECK(registry.Find(b)->state == VIRTUAL_FAILED);
    CHECK(registry.Find(b)->failureCode == 77);
    CHECK(!registry.MarkFailed(b, 78));
    CHECK(registry.Release(b));
}

static void TestMailboxRouting()
{
    VirtualSessionRegistry registry(1);
    VirtualSessionKey key;
    CHECK(registry.Reserve(10, 20, "mailbox", key));
    CHECK(registry.Post(key, AgentMessage(1)) == VIRTUAL_ROUTE_NOT_ONLINE);
    MakeOnline(registry, key, 100, 10);
    CHECK(registry.PostToUser(10, AgentMessage(1)) == VIRTUAL_ROUTE_OK);
    CHECK(registry.PostToChar(20, AgentMessage(2)) == VIRTUAL_ROUTE_OK);
    CHECK(registry.PostToName("MAILBOX", AgentMessage(3)) == VIRTUAL_ROUTE_OK);
    CHECK(registry.PostToChar(999, AgentMessage(4)) == VIRTUAL_ROUTE_NOT_FOUND);
    CHECK(registry.Post(key, FieldMessage(5)) == VIRTUAL_ROUTE_NOT_READY);
    VirtualMailboxMessage invalid;
    CHECK(registry.Post(key, invalid) == VIRTUAL_ROUTE_INVALID_MESSAGE);

    VirtualMailboxMessage received;
    CHECK(registry.Pop(key, received));
    CHECK(received.target == key && received.sequence == 1 && received.code == 1);
    CHECK(registry.Pop(key, received));
    CHECK(received.sequence == 2 && received.code == 2);
    CHECK(registry.Pop(key, received));
    CHECK(received.sequence == 3 && received.code == 3);
    CHECK(!registry.Pop(key, received));

    CHECK(registry.BeginFieldLoad(key, 7));
    CHECK(registry.MarkReady(key, 200));
    for (UInt32 index = 0; index < VIRTUAL_MAILBOX_LIMIT; ++index)
        CHECK(registry.Post(key, FieldMessage(100 + index)) == VIRTUAL_ROUTE_OK);
    CHECK(registry.MailboxCount(key) == VIRTUAL_MAILBOX_LIMIT);
    CHECK(registry.Post(key, FieldMessage(999)) == VIRTUAL_ROUTE_FULL);
    for (UInt32 index = 0; index < VIRTUAL_MAILBOX_LIMIT; ++index)
    {
        CHECK(registry.Pop(key, received));
        CHECK(received.code == 100 + index);
    }
    CHECK(registry.MailboxCount(key) == 0);
    CHECK(registry.Post(key, AgentMessage(7)) == VIRTUAL_ROUTE_OK);
    CHECK(registry.BeginStop(key));
    CHECK(registry.MailboxCount(key) == 0);
    CHECK(registry.Post(key, AgentMessage(8)) == VIRTUAL_ROUTE_NOT_ONLINE);
}

static void TestAgentClientMailboxBridge()
{
    VirtualSessionRegistry registry(1);
    VirtualSessionKey key;
    CHECK(registry.Reserve(77, 88, "agent-mailbox", key));
    MakeReady(registry, key, 0xE0000001U, 900, 5, 42);
    CHECK(registry.FindByAgentClient(0xE0000001U)->key == key);
    CHECK(registry.FindByAgentClient(0xE0000002U) == 0);

    const unsigned char whisperPacket[] = { 8, 0, 0, 0, 101, 0, 0, 0, 'h', 'i' };
    VirtualMailboxMessage whisper = AgentMessage(101);
    whisper.kind = VIRTUAL_MESSAGE_WHISPER;
    whisper.argument0 = 4;
    CHECK(whisper.AssignPayload(whisperPacket, sizeof(whisperPacket)));
    CHECK(registry.PostToAgentClient(0xE0000001U, whisper) == VIRTUAL_ROUTE_OK);

    const unsigned char partyPacket[] = { 12, 0, 0, 0, 42, 0, 0, 0, 7, 0, 0, 0 };
    VirtualMailboxMessage party = AgentMessage(42);
    party.kind = VIRTUAL_MESSAGE_PARTY;
    CHECK(party.AssignPayload(partyPacket, sizeof(partyPacket)));
    CHECK(registry.PostToAgentClient(0xE0000001U, party) == VIRTUAL_ROUTE_OK);
    CHECK(registry.PostToAgentClient(0xE0000002U, party) == VIRTUAL_ROUTE_NOT_FOUND);

    VirtualMailboxMessage received;
    CHECK(registry.Pop(key, received));
    CHECK(received.kind == VIRTUAL_MESSAGE_WHISPER && received.code == 101);
    CHECK(received.argument0 == 4 && received.payloadSize == sizeof(whisperPacket));
    CHECK(::memcmp(received.payload, whisperPacket, sizeof(whisperPacket)) == 0);
    CHECK(registry.Pop(key, received));
    CHECK(received.kind == VIRTUAL_MESSAGE_PARTY && received.code == 42);
    CHECK(received.payloadSize == sizeof(partyPacket));
    CHECK(::memcmp(received.payload, partyPacket, sizeof(partyPacket)) == 0);

    VirtualMailboxMessage oversized = AgentMessage(999);
    CHECK(!oversized.AssignPayload(partyPacket, VIRTUAL_MAILBOX_PAYLOAD_LIMIT + 1));
    oversized.payloadSize = VIRTUAL_MAILBOX_PAYLOAD_LIMIT + 1;
    CHECK(registry.PostToAgentClient(0xE0000001U, oversized) ==
        VIRTUAL_ROUTE_INVALID_MESSAGE);
}

static void TestFiveHundredSessions()
{
    VirtualSessionRegistry registry;
    VirtualSessionKey keys[VIRTUAL_SESSION_LIMIT];
    char name[32];
    for (UInt32 index = 0; index < VIRTUAL_SESSION_LIMIT; ++index)
    {
        ::memcpy(name, "ranlife-000", 12);
        name[8] = static_cast<char>('0' + (index / 100) % 10);
        name[9] = static_cast<char>('0' + (index / 10) % 10);
        name[10] = static_cast<char>('0' + index % 10);
        name[11] = 0;
        CHECK(registry.Reserve(1500000000U + index, 10000 + index, name, keys[index]));
        MakeReady(registry, keys[index], 1000 + index, index, index % 4, 2000 + index);
        VirtualMailboxMessage message = AgentMessage(index + 1);
        message.kind = VIRTUAL_MESSAGE_WHISPER;
        CHECK(registry.PostToName(name, message) == VIRTUAL_ROUTE_OK);
    }
    CHECK(registry.Count() == VIRTUAL_SESSION_LIMIT);
    CHECK(registry.OnlineCount() == VIRTUAL_SESSION_LIMIT);
    CHECK(registry.ReadyCount() == VIRTUAL_SESSION_LIMIT);
    VirtualSessionKey overflow;
    CHECK(!registry.Reserve(1600000000U, 99999, "overflow", overflow));
    for (UInt32 index = 0; index < VIRTUAL_SESSION_LIMIT; ++index)
    {
        VirtualMailboxMessage message;
        CHECK(registry.Pop(keys[index], message));
        CHECK(message.code == index + 1 && message.sequence == 1);
    }
}

int main()
{
    TestIdentityAndCapacity();
    TestLifecycleAndGeneration();
    TestBindingUniquenessAndFailure();
    TestMailboxRouting();
    TestAgentClientMailboxBridge();
    TestFiveHundredSessions();
    printf("Ran Life Virtual Session: PASS (%lu checks, capacity %u)\n",
           checks, unsigned(VIRTUAL_SESSION_LIMIT));
    return 0;
}
