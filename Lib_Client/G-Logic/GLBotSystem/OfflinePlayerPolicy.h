#pragma once

// Phase 0 only: NOT wired to disconnect/login, AFK rewards or Bot execution.
// Trusted server adapters must supply these facts after authenticating the
// sender and checking the authoritative account owner. Never deserialize these
// booleans from a client. This policy performs no I/O and grants no rewards.
// Keep real players out of m_bServerAI and the RanLife reserved identity pool.
namespace OfflinePlayer
{
    typedef unsigned long Id;
    const Id INVALID_ID = 0xffffffffUL;

    enum Mode { MODE_NONE = 0, MODE_AFK, MODE_BOT };
    enum State { ONLINE = 0, PREPARING, ARMED, OFFLINE, STOPPING, FROZEN, RELEASED };
    enum Gate
    {
        ADMIT = 0, BAD_MODE, DISABLED, NO_OPT_IN, NOT_HUMAN,
        BAD_BINDING, NOT_AUTHENTICATED, ACCOUNT_BUSY, SERVER_UNAVAILABLE,
        NOT_ALIVE, BAD_MAP, INTERACTION_BUSY, RULES_REJECTED,
        NO_BUDGET, CONTROLLER_UNAVAILABLE, ALREADY_MANAGED
    };
    enum StopReason
    {
        STOP_NONE = 0, STOP_REQUESTED, STOP_RECONNECT, STOP_SHUTDOWN,
        STOP_DEAD, STOP_MAP_CHANGED, STOP_RULES, STOP_BUDGET,
        STOP_OWNER_LOST, STOP_STORAGE, STOP_SEQUENCE, STOP_WRITERS
    };
    enum Work { NO_WORK = 0, RUN_AFK, RUN_BOT, FINALIZE, WAIT_SAVE, REMOVE_OLD_ACTOR, RECOVER };
    enum SaveKind { CHECKPOINT = 1, FINAL_SAVE };

    struct Binding
    {
        Id user, character, field, channel, actor, boot, generation;
        Binding() : user(0), character(0), field(INVALID_ID),
            channel(INVALID_ID), actor(INVALID_ID), boot(0), generation(0) {}
        bool Valid() const
        {
            return user && character && user != INVALID_ID &&
                character != INVALID_ID && field != INVALID_ID &&
                channel != INVALID_ID && actor != INVALID_ID && boot && generation;
        }
        bool Same(const Binding& other) const
        {
            return user == other.user && character == other.character &&
                field == other.field && channel == other.channel &&
                actor == other.actor && boot == other.boot &&
                generation == other.generation;
        }
    };

    struct Features
    {
        bool afk, bot;
        Features() : afk(false), bot(false) {}
        bool Enabled(Mode mode) const
        { return (mode == MODE_AFK && afk) || (mode == MODE_BOT && bot); }
    };

    struct Admission
    {
        bool optedIn, human, serverAI, persistentAI, authenticatedOwner;
        bool exclusiveAccount, serverHealthy, alive, allowedStableMap;
        bool interactionIdle, canonicalRulesPassed, budgetAvailable;
        bool serverControllerReady;
        Admission() : optedIn(false), human(false), serverAI(false),
            persistentAI(false), authenticatedOwner(false),
            exclusiveAccount(false), serverHealthy(false), alive(false),
            allowedStableMap(false), interactionIdle(false),
            canonicalRulesPassed(false), budgetAvailable(false),
            serverControllerReady(false) {}
    };

    inline Gate CheckAdmission(Mode mode, const Features& features,
        const Binding& binding, const Admission& facts)
    {
        if (mode != MODE_AFK && mode != MODE_BOT) return BAD_MODE;
        if (!features.Enabled(mode)) return DISABLED;
        if (!facts.optedIn) return NO_OPT_IN;
        if (!facts.human || facts.serverAI || facts.persistentAI) return NOT_HUMAN;
        if (!binding.Valid()) return BAD_BINDING;
        if (!facts.authenticatedOwner) return NOT_AUTHENTICATED;
        if (!facts.exclusiveAccount) return ACCOUNT_BUSY;
        if (!facts.serverHealthy) return SERVER_UNAVAILABLE;
        if (!facts.alive) return NOT_ALIVE;
        if (!facts.allowedStableMap) return BAD_MAP;
        if (!facts.interactionIdle) return INTERACTION_BUSY;
        if (!facts.canonicalRulesPassed) return RULES_REJECTED;
        if (!facts.budgetAvailable) return NO_BUDGET;
        if (!facts.serverControllerReady) return CONTROLLER_UNAVAILABLE;
        return ADMIT;
    }

    struct Receipt
    {
        Binding owner;
        Id sequence;
        SaveKind kind;
        Receipt() : sequence(0), kind(CHECKPOINT) {}
    };

    struct Prepared
    {
        bool checkpointCommitted, agentReserved, fieldReserved, onlineControllerStopped;
        Prepared() : checkpointCommitted(false), agentReserved(false),
            fieldReserved(false), onlineControllerStopped(false) {}
    };

    struct Detachment
    {
        bool socketGone, logoutNotQueued, reservationsCurrent, onlineControllerStopped;
        Detachment() : socketGone(false), logoutNotQueued(false),
            reservationsCurrent(false), onlineControllerStopped(false) {}
    };

    struct Runtime
    {
        bool ownerCurrent, storageHealthy, alive, sameMap, canonicalRulesPassed;
        bool budgetAvailable, reconnecting, shuttingDown, stopRequested;
        Runtime() : ownerCurrent(false), storageHealthy(false), alive(false),
            sameMap(false), canonicalRulesPassed(false), budgetAvailable(false),
            reconnecting(false), shuttingDown(false), stopRequested(false) {}
    };

    struct SavePermit
    {
        bool ownerCurrent, agentReserved, fieldReserved, controllersStopped;
        bool storageHealthy, otherWritesDrained;
        SavePermit() : ownerCurrent(false), agentReserved(false),
            fieldReserved(false), controllersStopped(false),
            storageHealthy(false), otherWritesDrained(false) {}
        bool Ready() const
        {
            return ownerCurrent && agentReserved && fieldReserved &&
                controllersStopped && storageHealthy && otherWritesDrained;
        }
    };

    // Queueing a DB job is NOT a committed save. Generation + boot + save
    // sequence + kind must accompany its result, even when a socket slot is
    // recycled. The boot value must come from a non-reused server incarnation.
    // Timeout never releases an owner. Recovery requires external reconciliation.
    // Receipt fencing protects callbacks, NOT physical DB writes. The adapter
    // must serialize/drain old jobs or enforce a DB revision-CAS before issuing
    // another snapshot. A true otherWritesDrained is authoritative evidence,
    // never a timeout guess. Account uniqueness requires an external directory.
    class Session
    {
        State state_;
        Mode mode_;
        Binding owner_;
        Id sequence_;
        StopReason reason_;
        bool saved_;
        bool saveIssued_;

        Session(const Session&);
        Session& operator=(const Session&);

        bool Matches(const Binding& owner) const
        { return owner.Valid() && owner_.Same(owner); }
        bool Matches(const Receipt& receipt, SaveKind kind) const
        {
            return Matches(receipt.owner) && receipt.sequence == sequence_ &&
                receipt.sequence != 0 && receipt.kind == kind;
        }
        void Freeze(StopReason reason)
        { state_ = FROZEN; reason_ = reason; saved_ = false; }
        bool NextSave()
        {
            if (sequence_ == INVALID_ID) { Freeze(STOP_SEQUENCE); return false; }
            ++sequence_;
            saved_ = false;
            saveIssued_ = false;
            state_ = STOPPING;
            return true;
        }

    public:
        Session() : state_(ONLINE), mode_(MODE_NONE), sequence_(0),
            reason_(STOP_NONE), saved_(false), saveIssued_(false) {}
        State GetState() const { return state_; }
        Mode GetMode() const { return mode_; }
        StopReason GetStopReason() const { return reason_; }
        bool MayLoadReplacement() const { return state_ == RELEASED; }

        Receipt ExpectedSave() const
        {
            Receipt result;
            result.owner = owner_;
            // No save acknowledgement is eligible while running or frozen.
            if (saveIssued_ && !saved_ && (state_ == PREPARING || state_ == STOPPING))
            {
                result.sequence = sequence_;
                result.kind = state_ == PREPARING ? CHECKPOINT : FINAL_SAVE;
            }
            return result;
        }

        // Cleanup-only admission after an authenticated Agent reservation.
        // It never grants permission to run Bot/AFK gameplay.
        bool BeginCancellation(const Binding& owner,StopReason reason)
        {
            if(state_!=ONLINE || !owner.Valid() || reason==STOP_NONE) return false;
            owner_=owner;mode_=MODE_NONE;sequence_=1;reason_=reason;
            saved_=false;saveIssued_=false;state_=STOPPING;
            return true;
        }

        // One successful call authorizes ONE DB enqueue by the adapter. Poll
        // and ExpectedSave do not authorize enqueues. Missing writers/holds
        // leave the session blocked, including cancellation before detach.
        bool IssueSave(const Binding& owner, const SavePermit& permit, Receipt& receipt)
        {
            if (!Matches(owner) || (state_ != PREPARING && state_ != STOPPING) ||
                saveIssued_ || saved_ || !permit.Ready()) return false;
            saveIssued_ = true;
            receipt = ExpectedSave();
            return true;
        }

        Gate Begin(Mode mode, const Features& features,
            const Binding& owner, const Admission& facts)
        {
            // A Session instance is never rebound/reused, including after release.
            // The directory must allocate a new generation and a new instance.
            if (state_ != ONLINE) return ALREADY_MANAGED;
            const Gate result = CheckAdmission(mode, features, owner, facts);
            if (result != ADMIT) return result;
            owner_ = owner;
            mode_ = mode;
            sequence_ = 1;
            reason_ = STOP_NONE;
            saved_ = false;
            saveIssued_ = false;
            state_ = PREPARING;
            return ADMIT;
        }

        bool ConfirmPrepared(const Receipt& receipt, const Prepared& facts)
        {
            if (state_ != PREPARING || !saveIssued_ || !Matches(receipt, CHECKPOINT)) return false;
            if (!facts.checkpointCommitted || !facts.agentReserved ||
                !facts.fieldReserved || !facts.onlineControllerStopped) return false;
            state_ = ARMED;
            saveIssued_ = false;
            return true;
        }

        bool ConfirmDetached(const Binding& owner, const Detachment& facts)
        {
            if (state_ != ARMED || !Matches(owner)) return false;
            if (!facts.socketGone || !facts.logoutNotQueued ||
                !facts.reservationsCurrent || !facts.onlineControllerStopped) return false;
            state_ = OFFLINE;
            return true;
        }

        bool RequestStop(const Binding& owner, StopReason reason)
        {
            if (!Matches(owner) || reason == STOP_NONE ||
                state_ == ONLINE || state_ == RELEASED) return false;
            // Repeated requests do not issue a second save or clear a freeze.
            if (state_ == STOPPING || state_ == FROZEN) return false;
            reason_ = reason;
            return NextSave();
        }

        Work Poll(const Binding& owner, const Runtime& facts)
        {
            if (!Matches(owner)) return NO_WORK; // stale/replayed worker event
            if (state_ == FROZEN) return RECOVER;
            if (state_ != OFFLINE && state_ != STOPPING) return NO_WORK;
            // No mutation/save is safe without ownership or working storage.
            if (!facts.ownerCurrent) { Freeze(STOP_OWNER_LOST); return RECOVER; }
            if (!facts.storageHealthy) { Freeze(STOP_STORAGE); return RECOVER; }
            if (state_ == STOPPING)
                return saved_ ? REMOVE_OLD_ACTOR : (saveIssued_ ? WAIT_SAVE : FINALIZE);
            StopReason reason = STOP_NONE;
            if (facts.shuttingDown) reason = STOP_SHUTDOWN;
            else if (facts.reconnecting) reason = STOP_RECONNECT;
            else if (facts.stopRequested) reason = STOP_REQUESTED;
            else if (!facts.alive) reason = STOP_DEAD;
            else if (!facts.sameMap) reason = STOP_MAP_CHANGED;
            else if (!facts.canonicalRulesPassed) reason = STOP_RULES;
            else if (!facts.budgetAvailable) reason = STOP_BUDGET;
            if (reason != STOP_NONE)
            {
                RequestStop(owner, reason);
                return state_ == FROZEN ? RECOVER : FINALIZE;
            }
            return mode_ == MODE_AFK ? RUN_AFK : RUN_BOT;
        }

        bool ConfirmFinalSave(const Receipt& receipt, bool committed, const SavePermit& permit)
        {
            if (state_ != STOPPING || !saveIssued_ || saved_ || !Matches(receipt, FINAL_SAVE))
                return false;
            if (!permit.ownerCurrent || !permit.agentReserved || !permit.fieldReserved)
            { Freeze(STOP_OWNER_LOST); return false; }
            if (!permit.controllersStopped || !permit.otherWritesDrained)
            { Freeze(STOP_WRITERS); return false; }
            if (!permit.storageHealthy) { Freeze(STOP_STORAGE); return false; }
            if (!committed) { Freeze(STOP_STORAGE); return false; }
            saved_ = true;
            return true;
        }

        bool RetryFinalSave(const Binding& owner, const SavePermit& reconciled)
        {
            if (state_ != FROZEN || !Matches(owner) || !reconciled.Ready()) return false;
            return NextSave();
        }

        bool ConfirmRemoved(const Receipt& receipt, bool oldActorGone,
            bool agentReservationGone)
        {
            if (state_ != STOPPING || !saved_ || !Matches(receipt, FINAL_SAVE) ||
                !oldActorGone || !agentReservationGone) return false;
            state_ = RELEASED;
            return true;
        }
    };
}
