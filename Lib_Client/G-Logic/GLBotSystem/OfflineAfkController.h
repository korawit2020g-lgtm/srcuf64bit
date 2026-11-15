#pragma once

#include <float.h>

// Human AFK orchestration only. The trusted offline owner directory supplies
// these values; never populate an owner from packet fields or UI assertions.
// No character fields/layout, account locking, transport, SQL, rewards, or
// countdown implementation live here. Existing Field countdown stays owner.
namespace OfflinePlayer
{
    typedef unsigned long AfkId;
    const AfkId AFK_INVALID_ID=0xffffffffUL;
    const AfkId AFK_MAX_ROUND=0xfffffffeUL;
    const AfkId AFK_REARM_DELAY_MS=100;

    enum AfkPhase
    {
        AFK_NEW=0, AFK_RUNNING, AFK_DUE, AFK_REARM_PENDING,
        AFK_STOPPED, AFK_FROZEN
    };
    enum AfkStopReason
    {
        AFK_STOP_NONE=0, AFK_STOP_REQUESTED, AFK_STOP_OWNER,
        AFK_STOP_NOT_HUMAN, AFK_STOP_SERVER, AFK_STOP_DEAD,
        AFK_STOP_MAP, AFK_STOP_RULES, AFK_STOP_START_REJECTED,
        AFK_STOP_ROUND_FAILED, AFK_STOP_RESULT_MISSING,
        AFK_STOP_SEQUENCE, AFK_STOP_CANCEL_FAILED, AFK_STOP_BUSY
    };
    inline bool AfkFinite(float value)
    { return value==value && value>=-FLT_MAX && value<=FLT_MAX; }

    struct AfkOwner
    {
        const void* actor;
        AfkId user,character,gaea,map,boot,generation;
        AfkOwner() : actor(0),user(0),character(0),gaea(AFK_INVALID_ID),
            map(AFK_INVALID_ID),boot(0),generation(0) {}
        bool Valid() const
        {
            return actor && user && character && user!=AFK_INVALID_ID &&
                character!=AFK_INVALID_ID && gaea!=AFK_INVALID_ID &&
                map!=AFK_INVALID_ID && boot && generation &&
                boot!=AFK_INVALID_ID && generation!=AFK_INVALID_ID;
        }
        bool Same(const AfkOwner& other) const
        {
            return actor==other.actor && user==other.user && character==other.character &&
                gaea==other.gaea && map==other.map && boot==other.boot &&
                generation==other.generation;
        }
        bool ActorMatches(const void* pointer,AfkId account,AfkId characterID,AfkId actorID) const
        { return Valid() && actor==pointer && user==account && character==characterID && gaea==actorID; }
    };

    struct AfkState
    {
        AfkOwner owner;
        AfkId zone,round,rearmTick;
        AfkPhase phase;
        AfkStopReason reason;
        bool inRound;
        AfkState() : zone(AFK_INVALID_ID),round(0),rearmTick(0),
            phase(AFK_NEW),reason(AFK_STOP_NONE),inRound(false) {}
        // Allocate a NEW state for each boot/generation; do not reset/rebind an
        // old session while a timer callback, save, or owner reservation lives.
        bool SnapshotReady() const
        { return phase==AFK_STOPPED && !inRound; }
    };
}
