#include <stdio.h>
#include <stdlib.h>
#include "../Lib_Client/G-Logic/RanLife/RanLifeRestore.h"
#include "../Lib_Client/G-Logic/RanLife/RanLifeMode.h"

using namespace RanLife;

static unsigned long checks = 0;
#define CHECK(value) do { ++checks; if (!(value)) { \
    printf("FAIL line %d: %s\n", __LINE__, #value); exit(1); } } while (0)

static void TestProofBoundaries()
{
    RestoreProof proof;
    CHECK(proof.generation == 0 && !proof.proven);
    CHECK(!proof.Accept(0, 1));
    CHECK(!proof.Accept(1, 1));
    CHECK(!proof.Expired(0, 45000));
    CHECK(!proof.Expired(1, 45000));
    proof.Reset(7, 100);
    CHECK(proof.generation == 7 && !proof.proven);
    CHECK(proof.lastProof == 100 && proof.lastProbe == 100);
    CHECK(!proof.ProbeDue(10099));
    CHECK(proof.ProbeDue(10100));
    CHECK(!proof.Expired(7, 45099));
    CHECK(proof.Expired(7, 45100));
    CHECK(!proof.Expired(0, 45100));
    CHECK(!proof.Expired(8, 45100));
    CHECK(!proof.Accept(0, 45100));
    CHECK(!proof.Accept(6, 45100));
    CHECK(proof.lastProof == 100 && !proof.proven);
    CHECK(proof.Accept(7, 45100));
    CHECK(proof.proven && proof.lastProof == 45100);
    CHECK(!proof.Expired(7, 90099));
    CHECK(proof.Expired(7, 90100));
    proof.SentProbe(50000);
    CHECK(proof.lastProbe == 50000);
    CHECK(proof.lastProof == 45100 && proof.proven);
    CHECK(!proof.ProbeDue(59999));
    CHECK(proof.ProbeDue(60000));
    proof.Reset(8, 100000);
    CHECK(!proof.proven && proof.lastProof == 100000 && proof.lastProbe == 100000);
    CHECK(!proof.Accept(7, 100001)); // Delayed evidence from the old shadow.
    CHECK(!proof.proven && proof.lastProof == 100000);
    CHECK(proof.Accept(8, 100002));
    proof.Reset(0, 200000);
    CHECK(!proof.Accept(0, 200001));
    CHECK(!proof.Expired(0, 245000));
}

static void TestProofTickWrapAndIsolation()
{
    RestoreProof first, second;
    const UInt32 nearWrap = 0xfffffff0U;
    first.Reset(1, nearWrap);
    second.Reset(2, nearWrap);
    CHECK(!first.ProbeDue(UInt32(nearWrap + 9999U)));
    CHECK(first.ProbeDue(UInt32(nearWrap + 10000U)));
    CHECK(!first.Expired(1, UInt32(nearWrap + 44999U)));
    CHECK(first.Expired(1, UInt32(nearWrap + 45000U)));
    CHECK(first.Accept(1, UInt32(nearWrap + 45000U)));
    CHECK(!first.Expired(1, UInt32(nearWrap + 45001U)));
    CHECK(second.Expired(2, UInt32(nearWrap + 45001U)));
    CHECK(!second.proven && second.lastProof == nearWrap);
    first.SentProbe(UInt32(nearWrap + 45001U));
    CHECK(!first.ProbeDue(UInt32(nearWrap + 55000U)));
    CHECK(first.ProbeDue(UInt32(nearWrap + 55001U)));
    CHECK(second.ProbeDue(UInt32(nearWrap + 55000U)));
    CHECK(!first.Accept(2, UInt32(nearWrap + 55001U)));
    CHECK(!first.Expired(2, UInt32(nearWrap + 100000U)));
}

static void TestDecisionTruthTable()
{
    for (UInt32 bits = 0; bits < 256; ++bits)
    {
        const bool valid = (bits & 1U) != 0;
        const bool managed = (bits & 2U) != 0;
        const bool active = (bits & 4U) != 0;
        const bool session = (bits & 8U) != 0;
        const bool online = (bits & 16U) != 0;
        const bool binding = (bits & 32U) != 0;
        const bool expired = (bits & 64U) != 0;
        const bool probe = (bits & 128U) != 0;
        const RestoreAction action = DecideRestoreShadow(valid, managed, active,
            session, online, binding, expired, probe);
        if (!valid || !managed) CHECK(action == RESTORE_KEEP);
        else if (!active) CHECK(action == (session ? RESTORE_DROP_SHADOW : RESTORE_KEEP));
        else if (!session) CHECK(action == RESTORE_CREATE_SHADOW);
        else if (!online || !binding || expired) CHECK(action == RESTORE_RESET_SHADOW);
        else CHECK(action == (probe ? RESTORE_PROBE_SHADOW : RESTORE_KEEP));
        // No stale readiness bit may override explicit SQL stop or failed reads.
        if (action == RESTORE_DROP_SHADOW) CHECK(valid && managed && !active && session);
        if (action == RESTORE_CREATE_SHADOW) CHECK(valid && managed && active && !session);
        if (action == RESTORE_RESET_SHADOW) CHECK(valid && managed && active && session);
    }
}

// This model uses in-memory intent only. It tests policy interactions and
// fresh-read fencing; it is not a database/Agent/Field integration test.
struct ModelIntent
{
    bool managed, active;
    PopulationMode mode;
    UInt32 map, channel, radius, revision;
    ModelIntent() : managed(false), active(false), mode(MODE_NONE),
        map(0), channel(0), radius(0), revision(0) {}
};

struct ModelShadow
{
    bool present, online, binding;
    UInt32 generation, fieldOfflineBroadcasts;
    RestoreProof proof;
    ModelShadow() : present(false), online(false), binding(false),
        generation(0), fieldOfflineBroadcasts(0) {}

    RestoreAction Step(bool snapshotOK, const ModelIntent& snapshot,
        bool freshOK, const ModelIntent& fresh, UInt32 now)
    {
        RestoreAction action = DecideRestoreShadow(snapshotOK, snapshot.managed,
            snapshot.active, present, online, binding,
            proof.Expired(generation, now), proof.ProbeDue(now));
        if (action == RESTORE_CREATE_SHADOW || action == RESTORE_DROP_SHADOW)
        {
            // Simulate the owner's required fresh per-key intent check.
            if (!freshOK || fresh.managed != snapshot.managed ||
                fresh.active != snapshot.active || fresh.revision != snapshot.revision ||
                fresh.mode != snapshot.mode || fresh.map != snapshot.map ||
                fresh.channel != snapshot.channel || fresh.radius != snapshot.radius)
                return RESTORE_KEEP;
        }
        if (action == RESTORE_CREATE_SHADOW)
        {
            present = online = binding = true;
            ++generation;
            proof.Reset(generation, now);
        }
        else if (action == RESTORE_RESET_SHADOW || action == RESTORE_DROP_SHADOW)
        {
            present = online = false;
            // No Field OFFLINE broadcast and no durable-intent mutation.
        }
        else if (action == RESTORE_PROBE_SHADOW) proof.SentProbe(now);
        return action;
    }
};

static ModelIntent Intent(PopulationMode mode, UInt32 map, UInt32 channel,
    UInt32 radius, UInt32 revision)
{
    ModelIntent result;
    result.managed = result.active = true;
    result.mode = mode; result.map = map; result.channel = channel;
    result.radius = radius; result.revision = revision;
    return result;
}

static void TestRestartAndFreshFenceModel()
{
    ModelIntent desired = Intent(MODE_HUNT, 5, 0, 150, 1);
    ModelShadow shadow;
    CHECK(shadow.Step(true, desired, true, desired, 100) == RESTORE_CREATE_SHADOW);
    CHECK(shadow.present && !shadow.proof.proven);
    CHECK(shadow.proof.Accept(shadow.generation, 101));
    CHECK(shadow.Step(true, desired, true, desired, 10100) == RESTORE_PROBE_SHADOW);
    CHECK(shadow.present && shadow.proof.lastProbe == 10100);
    // Field restart: socket is up again but the previous READY is not proof.
    CHECK(shadow.Step(true, desired, true, desired, 45101) == RESTORE_RESET_SHADOW);
    CHECK(!shadow.present && desired.active && shadow.fieldOfflineBroadcasts == 0);
    CHECK(shadow.Step(true, desired, true, desired, 45102) == RESTORE_CREATE_SHADOW);
    CHECK(shadow.generation == 2 && !shadow.proof.Accept(1, 45103));
    CHECK(shadow.proof.Accept(2, 45104));
    // A failed snapshot or fresh SQL read is not STOP.
    CHECK(shadow.Step(false, ModelIntent(), false, ModelIntent(), 50000) == RESTORE_KEEP);
    CHECK(shadow.present && desired.active);
    shadow.binding = false;
    CHECK(shadow.Step(true, desired, true, desired, 50001) == RESTORE_RESET_SHADOW);
    CHECK(shadow.Step(true, desired, false, ModelIntent(), 50002) == RESTORE_KEEP);
    CHECK(!shadow.present && desired.active);
    // An explicit stop wins against a queued create from an older snapshot.
    const ModelIntent oldStart = desired;
    desired.active = false; ++desired.revision;
    CHECK(shadow.Step(true, oldStart, true, desired, 50003) == RESTORE_KEEP);
    CHECK(!shadow.present && !desired.active);
    CHECK(shadow.Step(true, desired, true, desired, 50004) == RESTORE_KEEP);
    // Restarting the Agent must not resurrect this stopped identity.
    shadow = ModelShadow();
    CHECK(shadow.Step(true, desired, true, desired, 60000) == RESTORE_KEEP);
    // Stale STOP cannot drop an identity explicitly restarted meanwhile.
    const ModelIntent oldStop = desired;
    desired.active = true; ++desired.revision;
    CHECK(shadow.Step(true, desired, true, desired, 60001) == RESTORE_CREATE_SHADOW);
    CHECK(shadow.Step(true, oldStop, true, desired, 60002) == RESTORE_KEEP);
    CHECK(shadow.present);
    // Current STOP drops only the shadow; no destructive Field side effect.
    desired.active = false; ++desired.revision;
    CHECK(shadow.Step(true, desired, true, desired, 60003) == RESTORE_DROP_SHADOW);
    CHECK(!shadow.present && shadow.fieldOfflineBroadcasts == 0);
    CHECK(shadow.Step(true, desired, true, desired, 60004) == RESTORE_KEEP);
}

static void TestIndependentRolesAndDurableRestartModel()
{
    ModelIntent desired[3];
    desired[0] = Intent(MODE_HUNT, 8, 1, 200, 1);
    desired[1] = Intent(MODE_SHOP, 22, 0, 0, 2);
    desired[2] = Intent(MODE_AFK, 22, 0, 0, 3);
    ModelShadow shadows[3];
    for (UInt32 role = 0; role < 3; ++role)
    {
        CHECK(shadows[role].Step(true, desired[role], true, desired[role], 100) == RESTORE_CREATE_SHADOW);
        CHECK(shadows[role].proof.Accept(shadows[role].generation, 101));
    }
    desired[1].active = false; ++desired[1].revision;
    CHECK(shadows[1].Step(true, desired[1], true, desired[1], 102) == RESTORE_DROP_SHADOW);
    CHECK(shadows[0].present && shadows[2].present);
    // Persisted intent survives a modelled full process restart. No GM action.
    for (UInt32 role = 0; role < 3; ++role) shadows[role] = ModelShadow();
    UInt32 created = 0;
    for (UInt32 role = 0; role < 3; ++role)
        if (shadows[role].Step(true, desired[role], true, desired[role], 100000) == RESTORE_CREATE_SHADOW)
            ++created;
    CHECK(created == 2 && shadows[0].present && !shadows[1].present && shadows[2].present);
    CHECK(desired[0].mode == MODE_HUNT && desired[0].map == 8 && desired[0].channel == 1 && desired[0].radius == 200);
    CHECK(desired[1].mode == MODE_SHOP && desired[1].map == 22 && !desired[1].active);
    CHECK(desired[2].mode == MODE_AFK && desired[2].map == 22 && desired[2].active);
    // A map/channel edit between snapshot and action must fail its fresh fence.
    ModelIntent changed = desired[1]; changed.active = true; ++changed.revision;
    ModelIntent moved = changed; moved.map = 5; ++moved.revision;
    CHECK(shadows[1].Step(true, changed, true, moved, 100001) == RESTORE_KEEP);
    moved = changed; moved.channel = 1; ++moved.revision;
    CHECK(shadows[1].Step(true, changed, true, moved, 100002) == RESTORE_KEEP);
    CHECK(!shadows[1].present);
    ModelIntent unmanaged = desired[0]; unmanaged.managed = false;
    CHECK(shadows[0].Step(true, unmanaged, true, unmanaged, 200000) == RESTORE_KEEP);
    CHECK(shadows[0].present);
}

int main()
{
    TestProofBoundaries();
    TestProofTickWrapAndIsolation();
    TestDecisionTruthTable();
    TestRestartAndFreshFenceModel();
    TestIndependentRolesAndDurableRestartModel();
    printf("RanLife restore policy: PASS (%lu checks; pure policy and in-memory model only)\n", checks);
    return 0;
}
