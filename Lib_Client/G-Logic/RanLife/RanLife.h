#pragma once

// Ran Life: decision core only, not a wire/DB structure.
// C++03, value types, no renderer, sockets, GLChar pointers or heap allocation.
namespace RanLife
{
    typedef unsigned int UInt32;
    typedef char UInt32MustBeFourBytes[sizeof(UInt32) == 4 ? 1 : -1];

    // A stable character id always resolves to the same brain after restart.
    // Personalities deliberately alter decisions, not persistence/wire data.
    enum Personality
    {
        PERSONALITY_BALANCED = 0,
        PERSONALITY_AGGRESSIVE,
        PERSONALITY_CAUTIOUS,
        PERSONALITY_EXPLORER,
        PERSONALITY_COMPETITIVE,
        PERSONALITY_COUNT
    };

    inline UInt32 StableMix(UInt32 value)
    {
        value ^= value >> 16; value *= 0x7FEB352DU;
        value ^= value >> 15; value *= 0x846CA68BU;
        value ^= value >> 16;
        return value;
    }

    // The normal character creator accepts 0.88-1.12.  Thirteen stable
    // buckets cover that complete range in 0.02 steps without runtime RNG,
    // so an automatic profile keeps the same height after every restart.
    inline float AutoProfileScale(UInt32 ordinal)
    {
        const UInt32 bucket = StableMix(ordinal ^ 0x48454947U) % 13U;
        return 0.88f + float(bucket) * 0.02f;
    }

    inline Personality PersonalityFor(UInt32 stableId)
    {
        return (Personality)(StableMix(stableId ^ 0x52414E4CU) % PERSONALITY_COUNT);
    }

    inline const char* PersonalityName(Personality value)
    {
        switch (value)
        {
        case PERSONALITY_AGGRESSIVE: return "aggressive";
        case PERSONALITY_CAUTIOUS: return "cautious";
        case PERSONALITY_EXPLORER: return "explorer";
        case PERSONALITY_COMPETITIVE: return "competitive";
        default: return "balanced";
        }
    }

    inline UInt32 PersonalityMinimumHealth(Personality value)
    {
        switch (value)
        {
        case PERSONALITY_CAUTIOUS: return 55;
        case PERSONALITY_EXPLORER: return 40;
        case PERSONALITY_BALANCED: return 35;
        default: return 30;
        }
    }

    struct Key
    {
        UInt32 id, generation;
        Key(UInt32 value = 0, UInt32 epoch = 0) : id(value), generation(epoch) {}
        bool IsValid() const { return id != 0 && generation != 0; }
        bool operator==(const Key& other) const
        { return id == other.id && generation == other.generation; }
        bool operator!=(const Key& other) const { return !(*this == other); }
    };

    enum Mode { STOPPED, RUNNING, WAIT_RESULT, WAIT_OBSERVATION, BLOCKED };
    enum Goal { FARM, TOWN_SERVICE };
    enum ActionType
    {
        ACTION_NONE, TRAVEL_TO_FARM, ATTACK_MOB, PICK_UP_LOOT,
        TRAVEL_TO_TOWN, SELL_ITEM, BUY_SUPPLIES, USE_POTION, REST, REVIVE
    };
    enum Reason
    {
        REASON_NONE, MANUAL_STOP, INVALID_PROFILE, WRONG_ACTOR, INVALID_SNAPSHOT,
        STALE_SNAPSHOT, CLOCK_ERROR, DECISION_INTERVAL, NO_TARGET, NO_REVIVE,
        RESULT_PENDING, SNAPSHOT_PENDING, RESULT_UNCERTAIN, ACTION_TIMEOUT,
        OBSERVATION_TIMEOUT, RETRY_LIMIT, NO_MERCHANT, COMMERCE_DISABLED,
        NO_SAFE_SALE, PURCHASE_DENIED, SEQUENCE_EXHAUSTED
    };
    enum Outcome { SUCCEEDED, FAILED_NO_EFFECT, UNKNOWN_RESULT, CANCELLED_MOVEMENT };

    struct Profile
    {
        UInt32 farmMap, townMap, supplyItemId;
        UInt32 potionUseBelow, healthReturnBelow, potionReturnBelow;
        UInt32 potionTarget, minimumFreeSlots, purchaseBudget;
        UInt32 decisionIntervalMs, actionTimeoutMs, snapshotMaxAgeMs;
        UInt32 observationTimeoutMs, maximumFailures;
        bool allowCommerce, routePilot;
        Profile();
        bool IsValid() const;
    };

    // All facts must come from the owning Field thread, not a client packet.
    // Keys identify live generations / stable item instances, NOT grid positions.
    struct Snapshot
    {
        Key actor;
        UInt32 revision, observedAt, mapId, healthPercent, potions, freeSlots;
        bool valid, dead, atTown, atFarm, canRevive, canUsePotion;
        Key mob, loot, merchant, saleItem;
        bool mobAttackAllowed, lootAllowed, saleApproved, saleProtected;
        bool purchaseAllowed;
        UInt32 quotedSupplyQuantity, quotedSupplyPrice;
        Snapshot();
    };

    struct Action
    {
        Key actor, target, vendor;
        UInt32 sequence, observedRevision, observedMap, destinationMap;
        UInt32 issuedAt, timeoutMs, itemId, quantity, priceLimit;
        ActionType type;
        Action();
    };

    struct Result
    {
        Key actor;
        UInt32 sequence, worldRevision;
        Outcome outcome;
        Result();
    };

    // One owner thread and one controller per actor. No external effects here.
    // true from Tick() means "proposal issued", NEVER "game action succeeded".
    class Controller
    {
    public:
        Controller();
        bool Configure(const Profile& profile);
        bool Start(const Key& actor, UInt32 now);
        void Stop();
        bool Tick(UInt32 now, const Snapshot& snapshot, Action& proposal);
        bool Resolve(const Result& result, UInt32 now);
        Mode GetMode() const { return m_mode; }
        Goal GetGoal() const { return m_goal; }
        Reason GetReason() const { return m_reason; }
        bool HasPending() const { return m_hasPending; }
        const Action& GetPending() const { return m_pending; }
        UInt32 GetFailureCount() const { return m_failures; }
    private:
        Controller(const Controller&);
        Controller& operator=(const Controller&);
        bool CheckClock(UInt32 now);
        bool CheckSnapshot(UInt32 now, const Snapshot& snapshot);
        bool Issue(ActionType type, const Snapshot& snapshot, UInt32 now,
                   const Key& target, Action& proposal);
        void Block(Reason reason);
        Profile m_profile;
        Key m_actor;
        Mode m_mode;
        Goal m_goal;
        Reason m_reason;
        Action m_pending;
        bool m_configured, m_hasPending, m_hasClock, m_hasDecision;
        bool m_hasSnapshot;
        UInt32 m_lastClock, m_lastDecision, m_lastRevision, m_sequence;
        UInt32 m_requiredRevision, m_waitStarted, m_failures;
    };

    const char* ActionName(ActionType action);
    const char* ReasonName(Reason reason);
}
