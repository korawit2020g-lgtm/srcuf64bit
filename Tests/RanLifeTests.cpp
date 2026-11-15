#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../Lib_Client/G-Logic/RanLife/RanLife.h"

using namespace RanLife;
static unsigned long checks = 0;
#define CHECK(test) do { ++checks; if (!(test)) { \
    printf("FAIL line %d: %s\n", __LINE__, #test); exit(1); } } while (0)

static Profile TestProfile()
{
    Profile p;
    p.farmMap = 1;
    p.townMap = 2;
    p.supplyItemId = 700;
    p.allowCommerce = true;
    return p;
}

static Snapshot Farm(UInt32 now = 1000)
{
    Snapshot s;
    s.actor = Key(1, 1);
    s.valid = true;
    s.revision = 10;
    s.observedAt = now;
    s.mapId = 1;
    s.atFarm = true;
    s.potions = 20;
    s.freeSlots = 10;
    s.mob = Key(100, 8);
    s.mobAttackAllowed = true;
    return s;
}

static Snapshot Town(UInt32 now = 1000)
{
    Snapshot s = Farm(now);
    s.atFarm = false;
    s.atTown = true;
    s.mapId = 2;
    s.merchant = Key(200, 1);
    return s;
}

static void Start(Controller& c, UInt32 now = 1000)
{
    CHECK(c.Configure(TestProfile()));
    CHECK(c.Start(Key(1, 1), now));
}

static Result Ack(const Action& a, Outcome outcome = SUCCEEDED)
{
    Result r;
    r.actor = a.actor;
    r.sequence = a.sequence;
    r.worldRevision = a.observedRevision + 1;
    r.outcome = outcome;
    return r;
}

static void TestDefaultsAndConfiguration()
{
    Controller c;
    Action a;
    CHECK(c.GetMode() == STOPPED && !c.HasPending());
    CHECK(!c.Tick(1000, Farm(), a) && a.type == ACTION_NONE);
    CHECK(!c.Start(Key(1, 1), 1000));
    Profile p;
    CHECK(p.IsValid() && !p.allowCommerce);
    p.potionTarget = p.potionReturnBelow;
    CHECK(!c.Configure(p));
    CHECK(c.GetReason() == INVALID_PROFILE);
    p = TestProfile(); p.potionUseBelow = 101; CHECK(!c.Configure(p));
    p = TestProfile(); p.healthReturnBelow = 0; CHECK(!c.Configure(p));
    p = TestProfile(); p.actionTimeoutMs = 0; CHECK(!c.Configure(p));
    p = TestProfile(); p.actionTimeoutMs = 0x80000000U; CHECK(!c.Configure(p));
    p = TestProfile(); p.snapshotMaxAgeMs = 0; CHECK(!c.Configure(p));
    p = TestProfile(); p.observationTimeoutMs = 0; CHECK(!c.Configure(p));
    p = TestProfile(); p.maximumFailures = 0; CHECK(!c.Configure(p));
    p = TestProfile(); p.minimumFreeSlots = 0; CHECK(!c.Configure(p));
    p = TestProfile(); p.supplyItemId = 0; CHECK(!c.Configure(p));
    p = TestProfile(); p.purchaseBudget = 0; CHECK(!c.Configure(p));
    p = TestProfile(); p.farmMap = p.townMap = 0; CHECK(c.Configure(p));
    CHECK(!c.Start(Key(0, 1), 1000));
    CHECK(!c.Start(Key(1, 0), 1000));
    Start(c);
    CHECK(!c.Configure(TestProfile()));
    CHECK(!c.Start(Key(1, 1), 1000));
}

static void TestDecisions()
{
    Action a;
    {
        Controller c; Start(c);
        Snapshot s = Farm();
        CHECK(c.Tick(1000, s, a) && a.type == ATTACK_MOB);
        CHECK(a.target == s.mob && a.actor == s.actor);
        CHECK(a.observedMap == s.mapId && a.observedRevision == s.revision);
        CHECK(a.sequence != 0 && a.timeoutMs == 10000);
    }
    {
        Controller c; Start(c);
        Snapshot s = Farm(); s.loot = Key(99, 2); s.lootAllowed = true;
        CHECK(c.Tick(1000, s, a) && a.type == PICK_UP_LOOT && a.target == s.loot);
    }
    {
        Controller c; Start(c);
        Snapshot s = Farm(); s.loot = Key(99, 2); s.lootAllowed = false;
        CHECK(c.Tick(1000, s, a) && a.type == ATTACK_MOB);
    }
    {
        Controller c; Start(c);
        Snapshot s = Farm(); s.mobAttackAllowed = false;
        CHECK(!c.Tick(1000, s, a) && c.GetReason() == NO_TARGET);
        CHECK(!c.Tick(1100, s, a) && c.GetReason() == DECISION_INTERVAL);
    }
    {
        Controller c; Start(c);
        Snapshot s = Farm(); s.mob.generation = 0;
        CHECK(!c.Tick(1000, s, a));
    }
    {
        Controller c; Start(c);
        Snapshot s = Farm(); s.freeSlots = 0;
        CHECK(c.Tick(1000, s, a) && a.type == TRAVEL_TO_TOWN);
        CHECK(a.destinationMap == TestProfile().townMap);
    }
    {
        Controller c; Start(c);
        Snapshot s = Farm(); s.potions = 2;
        CHECK(c.Tick(1000, s, a) && a.type == TRAVEL_TO_TOWN);
    }
    {
        Controller c; Start(c);
        Snapshot s = Farm(); s.healthPercent = 20; s.canUsePotion = true;
        CHECK(c.Tick(1000, s, a) && a.type == USE_POTION && a.quantity == 1);
    }
    {
        Controller c; Start(c);
        Snapshot s = Farm(); s.healthPercent = 20; s.canUsePotion = false;
        CHECK(c.Tick(1000, s, a) && a.type == TRAVEL_TO_TOWN);
    }
    {
        Controller c; Start(c);
        Snapshot s = Town(); s.healthPercent = 20;
        CHECK(c.Tick(1000, s, a) && a.type == REST);
    }
    {
        Controller c; Start(c);
        Snapshot s = Farm(); s.dead = true; s.canRevive = true;
        CHECK(c.Tick(1000, s, a) && a.type == REVIVE);
        CHECK(c.Resolve(Ack(a), 1001));
        CHECK(c.GetGoal() == TOWN_SERVICE);
        s.dead = false; s.revision++; s.observedAt = 1250;
        CHECK(c.Tick(1250, s, a) && a.type == TRAVEL_TO_TOWN);
    }
    {
        Controller c; Start(c);
        Snapshot s = Farm(); s.dead = true; s.canRevive = false;
        CHECK(!c.Tick(1000, s, a) && c.GetReason() == NO_REVIVE);
    }
    {
        Controller c; Start(c);
        Snapshot s = Town();
        CHECK(c.Tick(1000, s, a) && a.type == TRAVEL_TO_FARM);
        CHECK(a.destinationMap == TestProfile().farmMap);
    }
}

static void TestSaleAndSupplyPolicy()
{
    Action a;
    for (int variant = 0; variant < 5; ++variant)
    {
        Controller c; Start(c);
        Snapshot s = Town(); s.freeSlots = 0;
        s.saleItem = Key(300, 5); s.saleApproved = true; s.saleProtected = false;
        if (variant == 1) s.saleApproved = false;
        if (variant == 2) s.saleProtected = true;
        if (variant == 3) s.saleItem.generation = 0;
        if (variant == 4) s.merchant = Key();
        const bool proposed = c.Tick(1000, s, a);
        if (variant == 0)
        {
            CHECK(proposed && a.type == SELL_ITEM && a.target == s.saleItem);
            CHECK(a.vendor == s.merchant && a.quantity == 1);
        }
        else
        {
            CHECK(!proposed && c.GetMode() == BLOCKED);
            CHECK(c.GetReason() == (variant == 4 ? NO_MERCHANT : NO_SAFE_SALE));
        }
    }
    for (int variant = 0; variant < 7; ++variant)
    {
        Controller c; Start(c);
        Snapshot s = Town(); s.potions = 2; s.purchaseAllowed = true;
        s.quotedSupplyQuantity = 18; s.quotedSupplyPrice = 90;
        if (variant == 1) s.purchaseAllowed = false;
        if (variant == 2) s.quotedSupplyQuantity = 19;
        if (variant == 3) s.quotedSupplyPrice = 0;
        if (variant == 4) s.quotedSupplyPrice = 1001;
        if (variant == 5) s.quotedSupplyPrice = 0xFFFFFFFFU;
        if (variant == 6) s.merchant = Key();
        const bool proposed = c.Tick(1000, s, a);
        if (variant == 0)
        {
            CHECK(proposed && a.type == BUY_SUPPLIES);
            CHECK(a.itemId == 700 && a.quantity == 18 && a.priceLimit == 90);
            CHECK(a.vendor == s.merchant);
        }
        else CHECK(!proposed && c.GetMode() == BLOCKED);
    }
    Controller c;
    Profile p = TestProfile(); p.allowCommerce = false;
    CHECK(c.Configure(p) && c.Start(Key(1, 1), 1000));
    Snapshot s = Town(); s.potions = 1;
    CHECK(!c.Tick(1000, s, a) && c.GetReason() == COMMERCE_DISABLED);
}

static void TestSnapshotsAndTime()
{
    Action a;
    for (int variant = 0; variant < 8; ++variant)
    {
        Controller c; Start(c, 10000);
        Snapshot s = Farm(10000);
        if (variant == 0) s.actor.generation++;
        if (variant == 1) s.actor.id++;
        if (variant == 2) s.valid = false;
        if (variant == 3) s.observedAt = 7999;
        if (variant == 4) s.observedAt = 10001;
        if (variant == 5) s.healthPercent = 101;
        if (variant == 6) s.atTown = true;
        if (variant == 7) s.mapId = 2;
        CHECK(!c.Tick(10000, s, a) && a.type == ACTION_NONE);
        CHECK(!c.HasPending());
    }
    {
        Controller c; Start(c);
        Snapshot s = Farm(); s.mobAttackAllowed = false;
        CHECK(!c.Tick(1000, s, a));
        s.revision--; s.observedAt = 1300;
        CHECK(!c.Tick(1300, s, a) && c.GetReason() == STALE_SNAPSHOT);
        s.revision = 0x8000000AU;
        CHECK(!c.Tick(1301, s, a) && c.GetReason() == STALE_SNAPSHOT);
        s.revision = 11; s.mobAttackAllowed = true;
        CHECK(c.Tick(1302, s, a));
    }
    {
        Controller c; Start(c);
        CHECK(!c.Tick(999, Farm(999), a) && c.GetReason() == CLOCK_ERROR);
        CHECK(c.GetMode() == BLOCKED);
    }
    {
        const UInt32 start = 0xFFFFFF00U;
        Controller c; Start(c, start);
        Snapshot s = Farm(start); s.revision = 0xFFFFFFFFU;
        CHECK(c.Tick(start, s, a));
        Result r = Ack(a); CHECK(r.worldRevision == 0);
        CHECK(c.Resolve(r, start + 1));
        s.revision = 0; s.observedAt = start + 300;
        CHECK(c.Tick(start + 300, s, a));
        CHECK(a.observedRevision == 0);
    }
}

static void TestResultsAndStop()
{
    Controller c; Start(c);
    Snapshot s = Farm(); Action a;
    CHECK(c.Tick(1000, s, a));
    const Action first = a;
    for (UInt32 tick = 1001; tick < 1100; ++tick)
    {
        CHECK(!c.Tick(tick, s, a) && a.type == ACTION_NONE);
        CHECK(c.HasPending() && c.GetPending().sequence == first.sequence);
    }
    Result r = Ack(first); r.actor.generation++;
    CHECK(!c.Resolve(r, 1100));
    r = Ack(first); r.sequence++; CHECK(!c.Resolve(r, 1100));
    r = Ack(first); r.worldRevision = first.observedRevision;
    CHECK(!c.Resolve(r, 1100));
    r = Ack(first); r.outcome = Outcome(99); CHECK(!c.Resolve(r, 1100));
    CHECK(c.HasPending());
    CHECK(c.Resolve(Ack(first), 1100));
    CHECK(!c.Resolve(Ack(first), 1101));
    CHECK(!c.Tick(1300, s, a) && c.GetReason() == SNAPSHOT_PENDING);
    s.revision++; s.observedAt = 1301;
    CHECK(c.Tick(1301, s, a));
    const Action second = a;
    CHECK(second.sequence > first.sequence);
    c.Stop();
    CHECK(!c.Tick(1400, s, a) && c.GetMode() == STOPPED);
    CHECK(c.HasPending() && !c.Start(Key(1, 1), 1400));
    CHECK(!c.Configure(TestProfile()));
    CHECK(c.Resolve(Ack(second, UNKNOWN_RESULT), 1400));
    CHECK(c.HasPending() && c.GetMode() == STOPPED);
    CHECK(c.Resolve(Ack(second), 1401));
    CHECK(c.GetMode() == STOPPED && !c.HasPending());
    CHECK(c.Start(Key(1, 2), 1500));
    s.actor = Key(1, 2); s.observedAt = 1500;
    CHECK(c.Tick(1500, s, a) && a.sequence > second.sequence);
    CHECK(!c.Resolve(Ack(second), 1501));
    CHECK(c.HasPending());
}

static void TestWatchdogsAndNoDuplicateEconomy()
{
    for (int variant = 0; variant < 3; ++variant)
    {
        Controller c; Start(c);
        Snapshot s = Town(); s.potions = 1; s.purchaseAllowed = true;
        s.quotedSupplyQuantity = 19; s.quotedSupplyPrice = 95;
        Action a; CHECK(c.Tick(1000, s, a) && a.type == BUY_SUPPLIES);
        const Action buy = a;
        if (variant == 0) CHECK(c.Resolve(Ack(buy, UNKNOWN_RESULT), 1001));
        if (variant == 1) CHECK(!c.Tick(11000, Snapshot(), a));
        if (variant == 2) CHECK(c.Resolve(Ack(buy), 11000));
        CHECK(c.GetMode() == BLOCKED);
        CHECK(c.GetReason() == (variant == 0 ? RESULT_UNCERTAIN : ACTION_TIMEOUT));
        CHECK(c.HasPending() == (variant != 2));
        for (UInt32 tick = 12000; tick < 18000; tick += 250)
            CHECK(!c.Tick(tick, s, a) && a.type == ACTION_NONE);
        if (variant != 2) CHECK(c.Resolve(Ack(buy), 18001));
        CHECK(c.GetMode() == BLOCKED && !c.HasPending());
        c.Stop(); CHECK(c.Start(Key(1, 1), 18002));
    }
    {
        Controller c; Start(c);
        Action a; CHECK(c.Tick(1000, Farm(), a));
        CHECK(c.Resolve(Ack(a), 1001));
        CHECK(!c.Tick(11001, Snapshot(), a));
        CHECK(c.GetReason() == OBSERVATION_TIMEOUT && c.GetMode() == BLOCKED);
    }
    {
        Controller c; Start(c);
        Snapshot s = Farm(); Action a;
        for (UInt32 retry = 0; retry < 3; ++retry)
        {
            const UInt32 now = 1000 + retry * 250; s.observedAt = now;
            CHECK(c.Tick(now, s, a));
            CHECK(c.Resolve(Ack(a, FAILED_NO_EFFECT), now));
            CHECK(c.GetFailureCount() == retry + 1);
            if (retry < 2) CHECK(!c.Tick(now + 1, s, a));
        }
        CHECK(c.GetMode() == BLOCKED && c.GetReason() == RETRY_LIMIT);
    }
    {
        Controller c; Start(c);
        Snapshot s = Farm(); Action a;
        CHECK(c.Tick(1000, s, a));
        CHECK(c.Resolve(Ack(a, FAILED_NO_EFFECT), 1001));
        s.observedAt = 1250; CHECK(c.Tick(1250, s, a));
        CHECK(c.Resolve(Ack(a), 1251) && c.GetFailureCount() == 0);
    }
    {
        const UInt32 start = 0xFFFFFF00U;
        Controller c; Start(c, start);
        Action a; CHECK(c.Tick(start, Farm(start), a));
        CHECK(!c.Tick(start + 9999, Snapshot(), a) && c.GetMode() == WAIT_RESULT);
        CHECK(!c.Tick(start + 10000, Snapshot(), a) && c.GetMode() == BLOCKED);
    }
}

// A deliberately isolated in-memory Field. This proves decisions/contracts,
// NOT GLChar navigation, actual loot tables, DB persistence or game rendering.
struct SimulatedField
{
    Snapshot s;
    UInt32 lastSequence, completedCycles, sold, bought, money;
    SimulatedField() : s(Farm()), lastSequence(0), completedCycles(0), sold(0),
                       bought(0), money(100)
    { s.freeSlots = 1; }

    void Observe(UInt32 now)
    {
        s.observedAt = now;
        s.merchant = s.atTown ? Key(200, 1) : Key();
        s.quotedSupplyQuantity = s.potions < 20 ? 20 - s.potions : 0;
        s.quotedSupplyPrice = s.quotedSupplyQuantity;
        s.purchaseAllowed = s.atTown && money >= s.quotedSupplyPrice;
    }

    Result Execute(const Action& a, UInt32 now)
    {
        CHECK(a.actor == s.actor && a.sequence > lastSequence);
        CHECK(a.observedRevision == s.revision && a.observedMap == s.mapId);
        CHECK(now - a.issuedAt < a.timeoutMs);
        lastSequence = a.sequence;
        switch (a.type)
        {
        case ATTACK_MOB:
            CHECK(a.target == s.mob && s.atFarm && s.mobAttackAllowed);
            s.mob = Key(); s.loot = Key(400, completedCycles + 1);
            s.lootAllowed = true;
            break;
        case PICK_UP_LOOT:
            CHECK(a.target == s.loot && s.atFarm && s.freeSlots > 0);
            s.saleItem = s.loot; s.saleApproved = true; s.saleProtected = false;
            s.loot = Key(); --s.freeSlots; s.potions = 2;
            break;
        case TRAVEL_TO_TOWN:
            CHECK(a.destinationMap == TestProfile().townMap);
            s.mapId = a.destinationMap; s.atTown = true; s.atFarm = false;
            break;
        case SELL_ITEM:
            CHECK(s.atTown && a.vendor == s.merchant && a.target == s.saleItem);
            CHECK(s.saleApproved && !s.saleProtected && a.quantity == 1);
            s.saleItem = Key(); s.saleApproved = false;
            ++s.freeSlots; money += 30; ++sold;
            break;
        case BUY_SUPPLIES:
            CHECK(s.atTown && a.vendor == s.merchant && s.purchaseAllowed);
            CHECK(a.quantity == 18 && a.itemId == 700 && a.priceLimit == 18);
            CHECK(money >= a.priceLimit);
            money -= a.priceLimit; s.potions += a.quantity; ++bought;
            break;
        case TRAVEL_TO_FARM:
            CHECK(s.atTown && sold == bought && s.potions == 20 && s.freeSlots == 1);
            CHECK(a.destinationMap == TestProfile().farmMap);
            s.mapId = a.destinationMap; s.atTown = false; s.atFarm = true;
            ++completedCycles;
            s.mob = Key(100, completedCycles + 8);
            break;
        default: CHECK(false);
        }
        ++s.revision;
        Observe(now);
        Result r = Ack(a); r.worldRevision = s.revision;
        return r;
    }
};

static void TestLifeSimulation()
{
    Controller c; Start(c);
    SimulatedField world;
    UInt32 now = 1000;
    UInt32 actions = 0;
    while (world.completedCycles < 100)
    {
        world.Observe(now);
        Action a;
        CHECK(c.Tick(now, world.s, a));
        if (world.completedCycles < 2)
            printf("SIM cycle=%u action=%s\n", world.completedCycles + 1, ActionName(a.type));
        const Result r = world.Execute(a, now);
        CHECK(c.Resolve(r, now));
        CHECK(!c.Resolve(r, now)); // Duplicate ACK never applies a second result.
        CHECK(c.GetMode() == WAIT_OBSERVATION && !c.HasPending());
        CHECK(world.s.potions <= 20 && world.s.freeSlots <= 1);
        CHECK(++actions <= 600);
        now += 250;
    }
    CHECK(actions == 600 && world.sold == 100 && world.bought == 100);
    CHECK(world.money == 100 + 100 * (30 - 18));
    printf("SIM complete: 100 cycles, %u actions, %u sales, %u purchases\n",
           actions, world.sold, world.bought);
}

int main()
{
    TestDefaultsAndConfiguration();
    TestDecisions();
    TestSaleAndSupplyPolicy();
    TestSnapshotsAndTime();
    TestResultsAndStop();
    TestWatchdogsAndNoDuplicateEconomy();
    TestLifeSimulation();
    for (int action = ACTION_NONE; action <= REVIVE; ++action)
        CHECK(strcmp(ActionName(ActionType(action)), "invalid-action") != 0);
    for (int reason = REASON_NONE; reason <= SEQUENCE_EXHAUSTED; ++reason)
        CHECK(strcmp(ReasonName(Reason(reason)), "invalid-reason") != 0);
    printf("Ran Life: PASS (%lu checks, pointer size %u)\n", checks, unsigned(sizeof(void*)));
    return 0;
}
