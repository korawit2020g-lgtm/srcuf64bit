#pragma once

#include <map>
#include <string>

// Real-player Agent join probes. This is not an offline controller and does
// not grant Bot/AFK rights. The Agent's serialized message thread owns this
// directory; DB workers must return messages rather than access it directly.
namespace PlayerJoinProbe
{
    typedef unsigned long Id;
    typedef unsigned __int64 Token;
    const Id INVALID_ID = 0xffffffffUL;
    enum { MAX_CHANNELS = 10, MAX_FIELDS = 10 };
    enum Result { REJECTED = 0, WAITING, READY, BUSY };

    struct Identity
    {
        Id user, character, client, actor;
        std::string name;
        Identity() : user(0), character(0), client(INVALID_ID), actor(INVALID_ID) {}
        bool Valid() const
        {
            return user && user != INVALID_ID && character && character != INVALID_ID &&
                client != INVALID_ID && actor != INVALID_ID && !name.empty();
        }
        bool Same(const Identity& other) const
        {
            return user == other.user && character == other.character &&
                client == other.client && actor == other.actor && name == other.name;
        }
    };

    inline bool SourceSlotMatches(Id sender, Id maxClients, Id channel, Id field)
    {
        if (channel >= MAX_CHANNELS || field >= MAX_FIELDS) return false;
        const Id slot = channel * MAX_CHANNELS + field;
        return sender == slot || (maxClients <= INVALID_ID - slot && sender == maxClients + slot);
    }

    struct Entry
    {
        Identity owner;
        Token token;
        bool expected[MAX_CHANNELS][MAX_FIELDS];
        bool received[MAX_CHANNELS][MAX_FIELDS];
        Id remaining;
        bool busy, complete;
        Entry() : token(0), remaining(0), busy(false), complete(false)
        {
            for (Id c = 0; c < MAX_CHANNELS; ++c)
                for (Id f = 0; f < MAX_FIELDS; ++f)
                    expected[c][f] = received[c][f] = false;
        }
    };

    class Directory
    {
        typedef std::map<Id, Entry> Entries;
        Entries entries_;
        Token serial_;
        Directory(const Directory&);
        Directory& operator=(const Directory&);
    public:
        Directory() : serial_(0) {}

        bool Begin(const Identity& owner, const bool* expected, Token& token)
        {
            token = 0;
            if (!owner.Valid() || !expected || entries_.find(owner.actor) != entries_.end() ||
                serial_ == ~Token(0)) return false;
            Entry entry;
            entry.owner = owner;
            for (Id c = 0; c < MAX_CHANNELS; ++c)
                for (Id f = 0; f < MAX_FIELDS; ++f)
                {
                    entry.expected[c][f] = expected[c * MAX_FIELDS + f];
                    if (entry.expected[c][f]) ++entry.remaining;
                }
            if (!entry.remaining) return false;
            entry.token = ++serial_;
            entries_.insert(std::make_pair(owner.actor, entry));
            token = entry.token;
            return true;
        }

        Result Accept(const Identity& owner, Token token, Id sender,
            Id maxClients, Id channel, Id field, bool busy)
        {
            if (!owner.Valid() || !token ||
                !SourceSlotMatches(sender, maxClients, channel, field)) return REJECTED;
            Entries::iterator found = entries_.find(owner.actor);
            if (found == entries_.end()) return REJECTED;
            Entry& entry = found->second;
            if (!entry.owner.Same(owner) || entry.token != token || entry.complete ||
                !entry.expected[channel][field] || entry.received[channel][field]) return REJECTED;
            entry.received[channel][field] = true;
            entry.busy = entry.busy || busy;
            --entry.remaining;
            if (entry.remaining) return WAITING;
            entry.complete = true;
            return entry.busy ? BUSY : READY;
        }

        bool Remove(const Identity& owner)
        {
            Entries::iterator found = entries_.find(owner.actor);
            if (found == entries_.end() || !found->second.owner.Same(owner)) return false;
            entries_.erase(found);
            return true;
        }

        // Cleanup never resets the monotonic serial: old replies from an earlier
        // world initialization cannot authenticate a newly allocated actor.
        void Clear() { entries_.clear(); }
    };

    // Defined in GLAgentServer.cpp; never add this state to shared GLCharAG ABI.
    Directory& Runtime();
}
