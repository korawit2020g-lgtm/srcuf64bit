#include "stdafx.h"
#include "RanLife.h"

namespace RanLife
{
    namespace
    {
        const UInt32 HALF_RANGE = 0x80000000U;
        bool Newer(UInt32 value, UInt32 previous)
        { return value != previous && value - previous < HALF_RANGE; }
        bool DurationValid(UInt32 value)
        { return value > 0 && value < HALF_RANGE; }
    }

    Profile::Profile()
        : farmMap(0), townMap(0), supplyItemId(0), potionUseBelow(60),
          healthReturnBelow(35), potionReturnBelow(3), potionTarget(20),
          minimumFreeSlots(1), purchaseBudget(1000), decisionIntervalMs(250),
          actionTimeoutMs(10000), snapshotMaxAgeMs(2000),
          observationTimeoutMs(10000), maximumFailures(3), allowCommerce(false), routePilot(false)
    {}

    bool Profile::IsValid() const
    {
        // Map 0 can be valid in RAN; route existence is the adapter's job.
        return healthReturnBelow > 0 && healthReturnBelow <= potionUseBelow &&
            potionUseBelow <= 100 && potionReturnBelow > 0 &&
            potionReturnBelow < potionTarget && potionTarget <= 10000 &&
            minimumFreeSlots > 0 && minimumFreeSlots <= 10000 &&
            maximumFailures > 0 && maximumFailures <= 100 &&
            (!allowCommerce || (supplyItemId != 0 && purchaseBudget > 0)) &&
            DurationValid(decisionIntervalMs) && DurationValid(actionTimeoutMs) &&
            DurationValid(snapshotMaxAgeMs) && DurationValid(observationTimeoutMs);
    }

    Snapshot::Snapshot()
        : revision(0), observedAt(0), mapId(0), healthPercent(100), potions(0),
          freeSlots(0), valid(false), dead(false), atTown(false), atFarm(false),
          canRevive(false), canUsePotion(false), mobAttackAllowed(false),
          lootAllowed(false), saleApproved(false), saleProtected(true),
          purchaseAllowed(false), quotedSupplyQuantity(0), quotedSupplyPrice(0)
    {}

    Action::Action()
        : sequence(0), observedRevision(0), observedMap(0), destinationMap(0),
          issuedAt(0), timeoutMs(0), itemId(0), quantity(0), priceLimit(0),
          type(ACTION_NONE)
    {}

    Result::Result()
        : sequence(0), worldRevision(0), outcome(UNKNOWN_RESULT)
    {}

    Controller::Controller()
        : m_mode(STOPPED), m_goal(FARM), m_reason(MANUAL_STOP),
          m_configured(false), m_hasPending(false), m_hasClock(false),
          m_hasDecision(false), m_hasSnapshot(false), m_lastClock(0),
          m_lastDecision(0), m_lastRevision(0), m_sequence(0),
          m_requiredRevision(0), m_waitStarted(0), m_failures(0)
    {}

    bool Controller::Configure(const Profile& profile)
    {
        if (m_mode != STOPPED || m_hasPending) return false;
        if (!profile.IsValid()) { m_reason = INVALID_PROFILE; return false; }
        m_profile = profile;
        m_configured = true;
        return true;
    }

    bool Controller::Start(const Key& actor, UInt32 now)
    {
        if (!m_configured || !actor.IsValid() || m_mode != STOPPED || m_hasPending)
            return false;
        m_actor = actor;
        m_mode = RUNNING;
        m_goal = FARM;
        m_reason = REASON_NONE;
        m_hasClock = true;
        m_lastClock = now;
        m_hasDecision = false;
        m_hasSnapshot = false;
        m_failures = 0;
        // Never reset sequence on restart: an old result must not match again.
        return true;
    }

    void Controller::Stop()
    {
        m_mode = STOPPED;
        m_reason = MANUAL_STOP;
        // In-flight effects are NOT rolled back. Retain token for reconciliation.
    }

    void Controller::Block(Reason reason)
    {
        m_mode = BLOCKED;
        m_reason = reason;
    }

    bool Controller::CheckClock(UInt32 now)
    {
        if (m_hasClock && now - m_lastClock >= HALF_RANGE)
        {
            if (m_mode != STOPPED) Block(CLOCK_ERROR);
            return false;
        }
        m_hasClock = true;
        m_lastClock = now;
        return true;
    }

    bool Controller::CheckSnapshot(UInt32 now, const Snapshot& s)
    {
        if (s.actor != m_actor) { m_reason = WRONG_ACTOR; return false; }
        if (!s.valid || s.healthPercent > 100 || (s.atTown && s.atFarm) ||
            (s.atTown && s.mapId != m_profile.townMap) ||
            (s.atFarm && s.mapId != m_profile.farmMap))
        { m_reason = INVALID_SNAPSHOT; return false; }
        // Future observations and ages >= 2^31 are rejected as stale too.
        if (now - s.observedAt > m_profile.snapshotMaxAgeMs ||
            (m_hasSnapshot && s.revision != m_lastRevision &&
             !Newer(s.revision, m_lastRevision)))
        { m_reason = STALE_SNAPSHOT; return false; }
        m_hasSnapshot = true;
        m_lastRevision = s.revision;
        return true;
    }

    bool Controller::Issue(ActionType type, const Snapshot& s, UInt32 now,
                           const Key& target, Action& proposal)
    {
        if (m_sequence == 0xFFFFFFFFU)
        { Block(SEQUENCE_EXHAUSTED); return false; }
        Action action;
        action.actor = m_actor;
        action.sequence = ++m_sequence;
        action.observedRevision = s.revision;
        action.observedMap = s.mapId;
        action.destinationMap = s.mapId;
        action.issuedAt = now;
        action.timeoutMs = m_profile.actionTimeoutMs;
        action.type = type;
        action.target = target;
        if (type == TRAVEL_TO_FARM) action.destinationMap = m_profile.farmMap;
        if (type == TRAVEL_TO_TOWN) action.destinationMap = m_profile.townMap;
        if (type == SELL_ITEM) { action.vendor = s.merchant; action.quantity = 1; }
        if (type == BUY_SUPPLIES)
        {
            action.vendor = s.merchant;
            action.itemId = m_profile.supplyItemId;
            action.quantity = m_profile.potionTarget - s.potions;
            action.priceLimit = s.quotedSupplyPrice;
        }
        if (type == USE_POTION) action.quantity = 1;
        m_pending = action;
        m_hasPending = true;
        m_mode = WAIT_RESULT;
        m_reason = RESULT_PENDING;
        proposal = action;
        return true;
    }

    bool Controller::Tick(UInt32 now, const Snapshot& s, Action& proposal)
    {
        proposal = Action();
        if (m_mode == STOPPED || m_mode == BLOCKED) return false;
        if (!CheckClock(now)) return false;
        if (m_hasPending)
        {
            if (now - m_pending.issuedAt >= m_pending.timeoutMs)
                Block(ACTION_TIMEOUT);
            else m_reason = RESULT_PENDING;
            return false;
        }
        // Missing/stale observations must not suppress the watchdog.
        if (m_mode == WAIT_OBSERVATION &&
            now - m_waitStarted >= m_profile.observationTimeoutMs)
        { Block(OBSERVATION_TIMEOUT); return false; }
        if (!CheckSnapshot(now, s)) return false;
        if (m_mode == WAIT_OBSERVATION)
        {
            if (s.revision != m_requiredRevision &&
                !Newer(s.revision, m_requiredRevision))
            { m_reason = SNAPSHOT_PENDING; return false; }
            m_mode = RUNNING;
        }
        if (m_hasDecision && now - m_lastDecision < m_profile.decisionIntervalMs)
        { m_reason = DECISION_INTERVAL; return false; }
        m_hasDecision = true;
        m_lastDecision = now;
        m_reason = REASON_NONE;

        if (s.dead)
        {
            if (!s.canRevive) { m_reason = NO_REVIVE; return false; }
            return Issue(REVIVE, s, now, Key(), proposal);
        }
        // Explicit movement-only integration mode. No invented inventory facts,
        // economy, combat or rewards; destinations are supplied by the Field.
        if (m_profile.routePilot)
        {
            if (m_goal == FARM && s.atFarm) m_goal = TOWN_SERVICE;
            else if (m_goal == TOWN_SERVICE && s.atTown) m_goal = FARM;
            return Issue(m_goal == FARM ? TRAVEL_TO_FARM : TRAVEL_TO_TOWN,
                         s, now, Key(), proposal);
        }
        if (s.healthPercent < m_profile.potionUseBelow && s.potions > 0 &&
            s.canUsePotion)
            return Issue(USE_POTION, s, now, Key(), proposal);

        const bool safeSale = s.saleItem.IsValid() && s.saleApproved && !s.saleProtected;
        if (s.freeSlots < m_profile.minimumFreeSlots ||
            s.potions < m_profile.potionReturnBelow ||
            s.healthPercent < m_profile.healthReturnBelow || (s.atTown && safeSale))
            m_goal = TOWN_SERVICE;

        if (m_goal == TOWN_SERVICE)
        {
            if (!s.atTown) return Issue(TRAVEL_TO_TOWN, s, now, Key(), proposal);
            if (s.healthPercent < m_profile.potionUseBelow)
                return Issue(REST, s, now, Key(), proposal);
            if (safeSale || s.potions < m_profile.potionTarget)
            {
                if (!m_profile.allowCommerce) { Block(COMMERCE_DISABLED); return false; }
                if (!s.merchant.IsValid()) { Block(NO_MERCHANT); return false; }
                if (safeSale) return Issue(SELL_ITEM, s, now, s.saleItem, proposal);
                const UInt32 needed = m_profile.potionTarget - s.potions;
                if (!s.purchaseAllowed || s.quotedSupplyQuantity != needed ||
                    s.quotedSupplyPrice == 0 || s.quotedSupplyPrice > m_profile.purchaseBudget)
                { Block(PURCHASE_DENIED); return false; }
                return Issue(BUY_SUPPLIES, s, now, s.merchant, proposal);
            }
            if (s.freeSlots < m_profile.minimumFreeSlots)
            { Block(NO_SAFE_SALE); return false; }
            m_goal = FARM;
        }
        if (!s.atFarm) return Issue(TRAVEL_TO_FARM, s, now, Key(), proposal);
        if (s.loot.IsValid() && s.lootAllowed && s.freeSlots >= m_profile.minimumFreeSlots)
            return Issue(PICK_UP_LOOT, s, now, s.loot, proposal);
        if (s.mob.IsValid() && s.mobAttackAllowed)
            return Issue(ATTACK_MOB, s, now, s.mob, proposal);
        m_reason = NO_TARGET;
        return false;
    }

    bool Controller::Resolve(const Result& result, UInt32 now)
    {
        if (!m_hasPending || result.actor != m_actor ||
            result.sequence != m_pending.sequence ||
            (result.outcome != SUCCEEDED && result.outcome != FAILED_NO_EFFECT &&
             result.outcome != UNKNOWN_RESULT && result.outcome != CANCELLED_MOVEMENT)) return false;
        if (result.outcome == CANCELLED_MOVEMENT &&
            ((m_mode != STOPPED && m_mode != BLOCKED) ||
             (m_pending.type != TRAVEL_TO_FARM && m_pending.type != TRAVEL_TO_TOWN))) return false;
        if ((result.outcome == SUCCEEDED || result.outcome == CANCELLED_MOVEMENT) &&
            !Newer(result.worldRevision, m_pending.observedRevision)) return false;
        if (!CheckClock(now)) return false;

        // A late response may reconcile an effect, but must not auto-resume a block.
        if (m_mode == WAIT_RESULT && now - m_pending.issuedAt >= m_pending.timeoutMs)
            Block(ACTION_TIMEOUT);
        if (result.outcome == UNKNOWN_RESULT)
        {
            if (m_mode != STOPPED) Block(RESULT_UNCERTAIN);
            return true;
        }
        const ActionType completed = m_pending.type;
        m_hasPending = false;
        m_pending = Action();
        if (m_mode == STOPPED || m_mode == BLOCKED) return true;
        if (result.outcome == FAILED_NO_EFFECT)
        {
            if (++m_failures >= m_profile.maximumFailures) Block(RETRY_LIMIT);
            else { m_mode = RUNNING; m_reason = REASON_NONE; }
            return true;
        }
        m_failures = 0;
        if (completed == REVIVE) m_goal = TOWN_SERVICE;
        m_requiredRevision = result.worldRevision;
        m_waitStarted = now;
        m_mode = WAIT_OBSERVATION;
        m_reason = SNAPSHOT_PENDING;
        return true;
    }

    const char* ActionName(ActionType action)
    {
        switch (action)
        {
        case ACTION_NONE: return "none";
        case TRAVEL_TO_FARM: return "travel-to-farm";
        case ATTACK_MOB: return "attack-mob";
        case PICK_UP_LOOT: return "pick-up-loot";
        case TRAVEL_TO_TOWN: return "travel-to-town";
        case SELL_ITEM: return "sell-item";
        case BUY_SUPPLIES: return "buy-supplies";
        case USE_POTION: return "use-potion";
        case REST: return "rest";
        case REVIVE: return "revive";
        }
        return "invalid-action";
    }

    const char* ReasonName(Reason reason)
    {
        switch (reason)
        {
        case REASON_NONE: return "none";
        case MANUAL_STOP: return "manual-stop";
        case INVALID_PROFILE: return "invalid-profile";
        case WRONG_ACTOR: return "wrong-actor";
        case INVALID_SNAPSHOT: return "invalid-snapshot";
        case STALE_SNAPSHOT: return "stale-snapshot";
        case CLOCK_ERROR: return "clock-error";
        case DECISION_INTERVAL: return "decision-interval";
        case NO_TARGET: return "no-target";
        case NO_REVIVE: return "no-revive";
        case RESULT_PENDING: return "result-pending";
        case SNAPSHOT_PENDING: return "snapshot-pending";
        case RESULT_UNCERTAIN: return "result-uncertain";
        case ACTION_TIMEOUT: return "action-timeout";
        case OBSERVATION_TIMEOUT: return "observation-timeout";
        case RETRY_LIMIT: return "retry-limit";
        case NO_MERCHANT: return "no-merchant";
        case COMMERCE_DISABLED: return "commerce-disabled";
        case NO_SAFE_SALE: return "no-safe-sale";
        case PURCHASE_DENIED: return "purchase-denied";
        case SEQUENCE_EXHAUSTED: return "sequence-exhausted";
        }
        return "invalid-reason";
    }
}
