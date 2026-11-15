#include "../Lib_Client/G-Logic/GLBotSystem/OfflinePlayerPolicy.h"
#include <stdio.h>
#include <stdlib.h>

using namespace OfflinePlayer;
typedef char WindowsIdMustBe32Bits[sizeof(Id) == 4 ? 1 : -1];
static unsigned long checks = 0;
static void Check(bool ok, const char* message)
{
    ++checks;
    if (!ok) { printf("FAIL %lu: %s\n", checks, message); exit(1); }
}

static Binding Owner()
{
    Binding value;
    value.user = 51; value.character = 87;
    value.field = 0; value.channel = 0; value.actor = 0;
    value.boot = 73; value.generation = 1;
    return value;
}
static Features Enabled()
{ Features f; f.afk = f.bot = true; return f; }
static Admission Allowed()
{
    Admission f;
    f.optedIn = f.human = f.authenticatedOwner = f.exclusiveAccount = true;
    f.serverHealthy = f.alive = f.allowedStableMap = f.interactionIdle = true;
    f.canonicalRulesPassed = f.budgetAvailable = f.serverControllerReady = true;
    return f;
}
static Prepared Saved()
{
    Prepared f;
    f.checkpointCommitted = f.agentReserved = f.fieldReserved =
        f.onlineControllerStopped = true;
    return f;
}
static Detachment Detached()
{
    Detachment f;
    f.socketGone = f.logoutNotQueued = f.reservationsCurrent =
        f.onlineControllerStopped = true;
    return f;
}
static Runtime Runnable()
{
    Runtime f;
    f.ownerCurrent = f.storageHealthy = f.alive = f.sameMap =
        f.canonicalRulesPassed = f.budgetAvailable = true;
    return f;
}
static SavePermit Held()
{
    SavePermit f;
    f.ownerCurrent = f.agentReserved = f.fieldReserved =
        f.controllersStopped = f.storageHealthy = f.otherWritesDrained = true;
    return f;
}
static Receipt Issue(Session& s)
{
    Receipt result;
    Check(s.IssueSave(Owner(), Held(), result), "one snapshot authorized under held ownership");
    return result;
}
static void Arm(Session& s, Mode mode)
{
    Check(s.Begin(mode, Enabled(), Owner(), Allowed()) == ADMIT, "valid opt-in");
    Check(s.ConfirmPrepared(Issue(s), Saved()), "checkpoint and reservations");
    Check(s.GetState() == ARMED, "not working before socket detachment");
}
static void Start(Session& s, Mode mode)
{
    Arm(s, mode);
    Check(s.ConfirmDetached(Owner(), Detached()), "bound detachment acknowledgement");
    Check(s.GetState() == OFFLINE, "offline owner established");
}
static Binding Other(unsigned int field)
{
    Binding b = Owner();
    switch (field)
    {
    case 0: ++b.user; break;
    case 1: ++b.character; break;
    case 2: ++b.field; break;
    case 3: ++b.channel; break;
    case 4: ++b.actor; break;
    case 5: ++b.boot; break;
    default: ++b.generation; break;
    }
    return b;
}

static void TestAdmission()
{
    Check(Owner().Valid(), "zero field/channel/actor are valid slots");
    Check(!Binding().Valid(), "unset identity rejected");
    Features disabled;
    for (int m = MODE_AFK; m <= MODE_BOT; ++m)
    {
        const Mode mode = static_cast<Mode>(m);
        Check(CheckAdmission(mode, disabled, Owner(), Allowed()) == DISABLED,
            "features default disabled");
        Check(CheckAdmission(mode, Enabled(), Owner(), Admission()) == NO_OPT_IN,
            "ordinary disconnect never opts in");
        Check(CheckAdmission(mode, Enabled(), Binding(), Allowed()) == BAD_BINDING,
            "no inferred identity from socket slot");
        typedef bool Admission::*Flag;
        const Flag flags[] = {
            &Admission::optedIn, &Admission::human, &Admission::authenticatedOwner,
            &Admission::exclusiveAccount, &Admission::serverHealthy, &Admission::alive,
            &Admission::allowedStableMap, &Admission::interactionIdle,
            &Admission::canonicalRulesPassed, &Admission::budgetAvailable,
            &Admission::serverControllerReady
        };
        const Gate reasons[] = { NO_OPT_IN, NOT_HUMAN, NOT_AUTHENTICATED, ACCOUNT_BUSY,
            SERVER_UNAVAILABLE, NOT_ALIVE, BAD_MAP, INTERACTION_BUSY,
            RULES_REJECTED, NO_BUDGET, CONTROLLER_UNAVAILABLE };
        for (unsigned int i = 0; i < sizeof(flags) / sizeof(flags[0]); ++i)
        {
            Session s; Admission f = Allowed(); f.*flags[i] = false;
            Check(s.Begin(mode, Enabled(), Owner(), f) == reasons[i], "ordered gate");
            Check(s.GetState() == ONLINE && s.GetMode() == MODE_NONE,
                "denied request has no ownership side effects");
            Check(!s.MayLoadReplacement(), "denial is not release of another owner");
        }
        Admission ai = Allowed(); ai.serverAI = true;
        Check(CheckAdmission(mode, Enabled(), Owner(), ai) == NOT_HUMAN, "NPC rejected");
        ai = Allowed(); ai.persistentAI = true;
        Check(CheckAdmission(mode, Enabled(), Owner(), ai) == NOT_HUMAN, "RanLife rejected");
        Features one;
        one.afk = mode == MODE_AFK; one.bot = mode == MODE_BOT;
        Check(CheckAdmission(mode, one, Owner(), Allowed()) == ADMIT, "independent flags");
        Check(CheckAdmission(mode == MODE_AFK ? MODE_BOT : MODE_AFK, one,
            Owner(), Allowed()) == DISABLED, "enabling AFK never enables Bot");
    }
    Check(CheckAdmission(MODE_NONE, Enabled(), Owner(), Allowed()) == BAD_MODE,
        "no implicit mode");
    Check(CheckAdmission(static_cast<Mode>(99), Enabled(), Owner(), Allowed()) == BAD_MODE,
        "unknown mode");
}

static void TestPrepareAndDetach()
{
    for (unsigned int mask = 0; mask < 16; ++mask)
    {
        Session s;
        Check(s.Begin(MODE_AFK, Enabled(), Owner(), Allowed()) == ADMIT, "prepare");
        Prepared f;
        f.checkpointCommitted = (mask & 1) != 0;
        f.agentReserved = (mask & 2) != 0;
        f.fieldReserved = (mask & 4) != 0;
        f.onlineControllerStopped = (mask & 8) != 0;
        const Receipt r = Issue(s);
        Check(r.sequence == 1 && r.kind == CHECKPOINT, "typed checkpoint receipt");
        Check(s.Poll(Owner(), Runnable()) == NO_WORK, "preparation cannot run");
        Check(!s.ConfirmDetached(Owner(), Detached()), "detach cannot precede checkpoint");
        Check(s.ConfirmPrepared(r, f) == (mask == 15), "all four prepare proofs required");
        Check(s.GetState() == (mask == 15 ? ARMED : PREPARING), "partial proof waits");
        Check(!s.MayLoadReplacement(), "no release while preparing");
    }
    for (unsigned int mask = 0; mask < 16; ++mask)
    {
        Session s; Arm(s, MODE_BOT);
        Detachment f;
        f.socketGone = (mask & 1) != 0;
        f.logoutNotQueued = (mask & 2) != 0;
        f.reservationsCurrent = (mask & 4) != 0;
        f.onlineControllerStopped = (mask & 8) != 0;
        Check(s.ExpectedSave().sequence == 0, "armed receipt cannot acknowledge a save");
        Check(s.Poll(Owner(), Runnable()) == NO_WORK, "armed cannot run");
        Check(s.ConfirmDetached(Owner(), f) == (mask == 15), "detachment proofs required");
        Check(s.GetState() == (mask == 15 ? OFFLINE : ARMED), "no dual controllers");
    }
}

static void TestFences()
{
    for (unsigned int i = 0; i < 7; ++i)
    {
        Session s;
        Check(s.Begin(MODE_AFK, Enabled(), Owner(), Allowed()) == ADMIT, "prepare fence");
        Receipt bad = Issue(s); bad.owner = Other(i);
        Check(!s.ConfirmPrepared(bad, Saved()), "wrong owner checkpoint ignored");
        Check(s.ConfirmPrepared(s.ExpectedSave(), Saved()), "correct checkpoint");
        Check(!s.ConfirmDetached(Other(i), Detached()), "wrong owner detach ignored");
        Check(s.ConfirmDetached(Owner(), Detached()), "current owner detach");
        Check(s.Poll(Other(i), Runtime()) == NO_WORK, "stale event cannot freeze new owner");
        Check(!s.RequestStop(Other(i), STOP_RECONNECT), "stale stop ignored");
        Check(s.GetState() == OFFLINE, "unrelated event preserves owner");
        Check(s.RequestStop(Owner(), STOP_RECONNECT), "current owner stops");
        Receipt final = Issue(s); bad = final; bad.owner = Other(i);
        Check(!s.ConfirmFinalSave(bad, true, Held()), "wrong final-save owner");
        Check(!s.ConfirmRemoved(bad, true, true), "wrong cleanup owner");
        Check(s.ConfirmFinalSave(final, true, Held()), "actual final save");
        Check(!s.ConfirmRemoved(bad, true, true), "saved owner still fenced");
        Check(s.ConfirmRemoved(final, true, true), "cleanup allows replacement");
    }
}

static void TestStops()
{
    typedef bool Runtime::*Flag;
    const Flag flags[] = { &Runtime::shuttingDown, &Runtime::reconnecting,
        &Runtime::stopRequested, &Runtime::alive, &Runtime::sameMap,
        &Runtime::canonicalRulesPassed, &Runtime::budgetAvailable };
    const StopReason reasons[] = { STOP_SHUTDOWN, STOP_RECONNECT, STOP_REQUESTED,
        STOP_DEAD, STOP_MAP_CHANGED, STOP_RULES, STOP_BUDGET };
    for (int m = MODE_AFK; m <= MODE_BOT; ++m)
    {
        for (unsigned int i = 0; i < sizeof(flags) / sizeof(flags[0]); ++i)
        {
            Session s; Start(s, static_cast<Mode>(m));
            Check(s.Poll(Owner(), Runnable()) == (m == MODE_AFK ? RUN_AFK : RUN_BOT),
                "only selected controller runs");
            Check(s.ExpectedSave().sequence == 0, "running has no eligible save ack");
            Runtime f = Runnable(); f.*flags[i] = i < 3;
            Check(s.Poll(Owner(), f) == FINALIZE, "stop condition preempts work");
            Check(s.GetStopReason() == reasons[i], "specific stop reason");
            Check(!s.MayLoadReplacement(), "reconnect waits for final save and removal");
            const Receipt final = Issue(s);
            Check(!s.RequestStop(Owner(), STOP_REQUESTED), "repeated stop does not resave");
            Check(s.ExpectedSave().sequence == final.sequence, "stable save sequence");
            Check(s.Poll(Owner(), Runnable()) == WAIT_SAVE, "issued snapshot waits instead of enqueueing");
            Receipt duplicate;
            Check(!s.IssueSave(Owner(), Held(), duplicate), "one enqueue per operation");
            Check(!s.ConfirmRemoved(final, true, true), "queue/removal before save not proof");
            Check(s.ConfirmFinalSave(final, true, Held()), "committed final save");
            Check(s.Poll(Owner(), Runnable()) == REMOVE_OLD_ACTOR, "committed save permits cleanup only");
            Check(s.ExpectedSave().sequence == 0, "committed save no longer accepts receipts");
            Check(!s.IssueSave(Owner(), Held(), duplicate), "cleanup cannot enqueue another save");
            Check(!s.ConfirmFinalSave(final, false, Held()), "duplicate failure cannot undo success");
            Check(!s.ConfirmRemoved(final, false, true), "Field actor removal required");
            Check(!s.ConfirmRemoved(final, true, false), "Agent reservation release required");
            Check(s.ConfirmRemoved(final, true, true), "release only after both");
            Check(s.MayLoadReplacement(), "replacement load now eligible");
            Check(s.Poll(Owner(), Runnable()) == NO_WORK, "released controller cannot run");
            Check(s.Begin(MODE_BOT, Enabled(), Owner(), Allowed()) == ALREADY_MANAGED,
                "released Session cannot reuse generation");
            Check(!s.RetryFinalSave(Owner(), Held()), "released cannot retry");
        }
    }
}

static void TestSaveFailuresAndReplay()
{
    for (unsigned int cause = 0; cause < 4; ++cause)
    {
        Session s; Start(s, MODE_BOT);
        Check(s.RequestStop(Owner(), STOP_RECONNECT), "drain before save");
        const Receipt old = Issue(s);
        if (cause < 2)
        {
            SavePermit f = Held(); f.ownerCurrent = cause != 1;
            Check(!s.ConfirmFinalSave(old, cause != 0, f), "failed/unowned save freezes");
        }
        else
        {
            Runtime f = Runnable();
            if (cause == 2) f.ownerCurrent = false; else f.storageHealthy = false;
            Check(s.Poll(Owner(), f) == RECOVER, "draining still rechecks ownership/storage");
        }
        Check(s.GetState() == FROZEN, "frozen after failure");
        Check(!s.MayLoadReplacement(), "DB failure must not unlock account");
        Check(s.ExpectedSave().sequence == 0, "no eligible ack while frozen");
        for (unsigned int timeout = 0; timeout < 3; ++timeout)
            Check(s.Poll(Owner(), Runnable()) == RECOVER && !s.MayLoadReplacement(),
                "time passing never proves save/removal");
        Check(!s.ConfirmFinalSave(old, true, Held()), "late success cannot thaw frozen operation");
        Check(!s.ConfirmRemoved(old, true, true), "cleanup cannot bypass freeze");
        Check(!s.RetryFinalSave(Other(6), Held()), "retry generation fence");
        SavePermit unowned = Held(); unowned.ownerCurrent = false;
        SavePermit noStorage = Held(); noStorage.storageHealthy = false;
        SavePermit pending = Held(); pending.otherWritesDrained = false;
        Check(!s.RetryFinalSave(Owner(), unowned), "retry requires reconciliation");
        Check(!s.RetryFinalSave(Owner(), noStorage), "retry requires storage");
        Check(!s.RetryFinalSave(Owner(), pending), "retry requires old writes drained");
        Check(s.RetryFinalSave(Owner(), Held()), "explicit reconciled retry");
        const Receipt next = Issue(s);
        Check(next.sequence == old.sequence + 1, "new save invalidates old receipt");
        Check(!s.ConfirmFinalSave(old, true, Held()), "old callback cannot acknowledge retry");
        Check(s.ConfirmFinalSave(next, true, Held()), "new committed save");
        Check(!s.ConfirmRemoved(old, true, true), "old cleanup receipt rejected");
        Check(s.ConfirmRemoved(next, true, true), "new operation completes");
    }
    Session s;
    Check(s.Begin(MODE_AFK, Enabled(), Owner(), Allowed()) == ADMIT, "prepare replay test");
    Receipt checkpoint = Issue(s);
    Check(s.ConfirmPrepared(checkpoint, Saved()), "checkpoint accepted once");
    Check(!s.ConfirmPrepared(checkpoint, Saved()), "duplicate prepare ignored");
    Check(s.RequestStop(Owner(), STOP_REQUESTED), "cancel before detaching drains safely");
    Check(!s.ConfirmFinalSave(checkpoint, true, Held()), "checkpoint is not final save");
    checkpoint.kind = FINAL_SAVE;
    Check(!s.ConfirmFinalSave(checkpoint, true, Held()), "kind alone cannot convert stale receipt");
    Receipt final = Issue(s); final.kind = CHECKPOINT;
    Check(!s.ConfirmFinalSave(final, true, Held()), "sequence alone cannot convert wrong kind");
    Check(!s.ConfirmDetached(Owner(), Detached()), "late detach after cancellation ignored");
}

static void TestSaveIssuanceAndWriterDrain()
{
    for (unsigned int phase = 0; phase < 2; ++phase)
    for (unsigned int mask = 0; mask < 64; ++mask)
    {
        Session s;
        Check(s.Begin(MODE_AFK, Enabled(), Owner(), Allowed()) == ADMIT, "writer gate prepare");
        if (phase) Check(s.RequestStop(Owner(), STOP_RECONNECT), "cancel before freeze proof");
        SavePermit f;
        f.ownerCurrent = (mask & 1) != 0;
        f.agentReserved = (mask & 2) != 0;
        f.fieldReserved = (mask & 4) != 0;
        f.controllersStopped = (mask & 8) != 0;
        f.storageHealthy = (mask & 16) != 0;
        f.otherWritesDrained = (mask & 32) != 0;
        Receipt r;
        Check(s.ExpectedSave().sequence == 0, "no receipt before one-shot issuance");
        Check(s.IssueSave(Owner(), f, r) == (mask == 63), "all six save proofs required");
        if (mask != 63)
        {
            Check(!s.ConfirmFinalSave(r, true, Held()), "no callback can bypass missing issuance");
            Check(s.IssueSave(Owner(), Held(), r), "can issue after all proofs arrive");
        }
        Receipt duplicate;
        Check(!s.IssueSave(Owner(), Held(), duplicate), "repeated tick cannot duplicate write");
        Check(!s.IssueSave(Other(6), Held(), duplicate), "foreign owner cannot issue");
    }
    Session cancel;
    Check(cancel.Begin(MODE_AFK, Enabled(), Owner(), Allowed()) == ADMIT, "pending checkpoint");
    const Receipt old = Issue(cancel);
    Check(cancel.RequestStop(Owner(), STOP_RECONNECT), "cancel while checkpoint outstanding");
    SavePermit pending = Held(); pending.otherWritesDrained = false;
    Receipt next;
    Check(!cancel.IssueSave(Owner(), pending, next), "old physical checkpoint must drain");
    Check(!cancel.ConfirmPrepared(old, Saved()), "old checkpoint cannot arm canceled session");
    Check(cancel.IssueSave(Owner(), Held(), next), "issue final only after actual drain proof");
    SavePermit writing = Held(); writing.controllersStopped = false;
    Check(!cancel.ConfirmFinalSave(next, true, writing), "commit does not excuse resumed writer");
    Check(cancel.GetState() == FROZEN && cancel.GetStopReason() == STOP_WRITERS,
        "writer race requires recovery");
    Check(!cancel.MayLoadReplacement(), "writer race never unlocks");
}

static void TestInvalidBindings()
{
    typedef Id Binding::*Part;
    const Part parts[] = { &Binding::user, &Binding::character, &Binding::field,
        &Binding::channel, &Binding::actor, &Binding::boot, &Binding::generation };
    for (unsigned int i = 0; i < sizeof(parts) / sizeof(parts[0]); ++i)
    {
        Binding invalid = Owner(); invalid.*parts[i] = INVALID_ID;
        // Boot/generation UINT_MAX are valid last incarnation values, not slots.
        if (i < 5)
            Check(CheckAdmission(MODE_AFK, Enabled(), invalid, Allowed()) == BAD_BINDING,
                "sentinel identity/slot rejected");
        if (i == 0 || i == 1 || i >= 5)
        {
            invalid = Owner(); invalid.*parts[i] = 0;
            Check(CheckAdmission(MODE_AFK, Enabled(), invalid, Allowed()) == BAD_BINDING,
                "zero user/character/incarnation rejected");
        }
    }
}

static void TestFailClosedRuntimeAndRestart()
{
    for (unsigned int i = 0; i < 2; ++i)
    {
        Session s; Start(s, MODE_AFK);
        Runtime f = Runnable();
        if (!i) f.ownerCurrent = false; else f.storageHealthy = false;
        Check(s.Poll(Owner(), f) == RECOVER, "run stops immediately on lost proof");
        Check(s.GetStopReason() == (!i ? STOP_OWNER_LOST : STOP_STORAGE), "recovery reason");
        Check(s.Poll(Owner(), Runnable()) == RECOVER, "fresh facts alone do not restart");
        Check(!s.RequestStop(Owner(), STOP_REQUESTED), "stop does not thaw quarantine");
    }
    Session freshBoot;
    Check(freshBoot.Poll(Owner(), Runnable()) == NO_WORK, "restart never auto-resumes player");
    Check(!freshBoot.ConfirmDetached(Owner(), Detached()), "old socket cannot bootstrap new process");
    Check(!freshBoot.ConfirmFinalSave(Receipt(), true, Held()), "old save cannot unlock new process");
    Check(!freshBoot.MayLoadReplacement(), "empty policy is not directory ownership proof");
}

int main()
{
    {
        Session cancellation;
        Binding bad;
        Check(!cancellation.BeginCancellation(bad,STOP_REQUESTED),"cleanup rejects invalid binding");
        Check(!cancellation.BeginCancellation(Owner(),STOP_NONE),"cleanup requires stop reason");
        Check(cancellation.BeginCancellation(Owner(),STOP_RULES),"cleanup binds accepted reservation only");
        Check(cancellation.GetMode()==MODE_NONE,"cleanup never grants gameplay mode");
        Check(cancellation.Poll(Owner(),Runnable())==FINALIZE,"cleanup only finalizes");
        Check(!cancellation.BeginCancellation(Owner(),STOP_REQUESTED),"cleanup cannot rebind");
        Receipt receipt;SavePermit notDrained=Held();notDrained.otherWritesDrained=false;
        Check(!cancellation.IssueSave(Owner(),notDrained,receipt),"cleanup still requires writer drain");
        Check(cancellation.IssueSave(Owner(),Held(),receipt),"cleanup issues one final snapshot");
        Check(receipt.kind==FINAL_SAVE,"cleanup receipt is final, never checkpoint");
        Check(!cancellation.ConfirmRemoved(receipt,true,true),"cleanup cannot release before save");
        Check(cancellation.ConfirmFinalSave(receipt,true,Held()),"cleanup acknowledges save");
        Check(!cancellation.ConfirmRemoved(receipt,true,false),"cleanup waits Agent reservation release");
        Check(cancellation.ConfirmRemoved(receipt,true,true),"cleanup releases only after both proofs");
    }
    TestAdmission();
    TestPrepareAndDetach();
    TestFences();
    TestStops();
    TestSaveFailuresAndReplay();
    TestSaveIssuanceAndWriterDrain();
    TestInvalidBindings();
    TestFailClosedRuntimeAndRestart();
    printf("OfflinePlayer phase-0 policy: PASS %lu checks; no transport/DB/rewards/controller integration.\n", checks);
    return 0;
}
