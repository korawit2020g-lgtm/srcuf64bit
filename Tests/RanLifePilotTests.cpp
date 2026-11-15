#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../Lib_Client/G-Logic/RanLife/RanLifePilot.h"
using namespace RanLife;
static unsigned long checks = 0;
#define CHECK(x) do { ++checks; if (!(x)) { printf("FAIL %d: %s\n", __LINE__, #x); exit(1); } } while (0)

struct Port : PilotPort
{
    Pilot& pilot;
    PilotView view;
    Point destination;
    unsigned int moves, stops, reads;
    bool denyMove, denyStop, missing;
    explicit Port(Pilot& owner) : pilot(owner), moves(0), stops(0), reads(0),
                                denyMove(false), denyStop(false), missing(false)
    {
        view.map = 7; view.healthPercent = 100;
        view.serverAI = view.ready = view.alive = view.movable = true;
    }
    virtual bool Read(const Key& key, UInt32 gaea, PilotView& out)
    {
        ++reads;
        CHECK(key == pilot.Actor() && gaea == pilot.GaeaID());
        if (missing) return false;
        out = view; return true;
    }
    virtual bool BeginMove(const Key& key, UInt32 gaea, UInt32 map, const Point& target)
    {
        CHECK(key == pilot.Actor() && gaea == pilot.GaeaID());
        CHECK(view.serverAI && map == view.map && target.IsValid());
        if (denyMove) return false;
        CHECK(!view.pathActive);
        ++moves; view.pathActive = true; destination = target;
        return true;
    }
    virtual bool StopMove(const Key& key, UInt32 gaea, UInt32 map)
    {
        CHECK(key == pilot.Actor() && gaea == pilot.GaeaID());
        if (denyStop || missing || view.map != map) return false;
        ++stops; view.pathActive = false;
        return true;
    }
};

static void TestGuards()
{
    for (int variant = 0; variant < 10; ++variant)
    {
        Pilot p; Port port(p); Point target(100, 0, 0);
        if (variant == 0) port.view.serverAI = false;
        if (variant == 1) port.view.ready = false;
        if (variant == 2) port.view.alive = false;
        if (variant == 3) port.view.movable = false;
        if (variant == 4) port.view.pathActive = true;
        if (variant == 5) port.view.healthPercent = 0;
        if (variant == 6) port.missing = true;
        if (variant == 7) target.x = 19;
        if (variant == 8) target.x = 501;
        if (variant == 9) target.x = 10000001;
        CHECK(!p.Start(port, 0xF0000000U, 900, target, 1000));
        CHECK(!p.Bound() && !p.Running() && port.moves == 0);
        p.Frame(port, 1001); CHECK(port.moves == 0);
    }
    Pilot p; Port port(p);
    CHECK(!p.Start(port, 0, 900, Point(100, 0, 0), 1000));
    CHECK(p.Start(port, 0xF0000000U, 900, Point(100, 0, 0), 1000));
    CHECK(!p.Start(port, 0xF0000001U, 901, Point(100, 0, 0), 1001));
    CHECK(p.Stop(port, 1001) && !p.Bound() && port.moves == 0);
}

static void TestWalkingAndLifecycle()
{
    Pilot p; Port port(p);
    CHECK(!p.Bound() && !p.Running());
    p.Frame(port, 999); CHECK(port.reads == 0 && port.moves == 0);
    CHECK(p.Start(port, 0xF0000000U, 900, Point(100, 0, 0), 1000));
    const Key old = p.Actor();
    p.Frame(port, 1000);
    CHECK(port.moves == 1 && port.destination.x == 100);
    CHECK(p.Sequence() != 0 && p.BrainMode() == WAIT_RESULT);
    const unsigned int reads = port.reads;
    p.Frame(port, 1001); CHECK(port.reads == reads && port.moves == 1);
    for (UInt32 leg = 0; leg < 100; ++leg)
    {
        port.view.position = port.destination; port.view.pathActive = false;
        p.Frame(port, 2000 + leg * 1000);
        CHECK(p.Running() && port.moves == leg + 2);
        CHECK(port.destination.x == (leg % 2 == 0 ? 0 : 100));
    }
    CHECK(p.Stop(port, 102000));
    CHECK(!p.Bound() && !port.view.pathActive && port.stops == 1);
    p.Frame(port, 103000); CHECK(port.moves == 101);
    CHECK(p.Start(port, old.id, 900, Point(100, 0, 0), 103001));
    CHECK(p.Actor().generation > old.generation);
    p.Frame(port, 103001); CHECK(port.moves == 102);
    // DropOut lifecycle owner synchronously removes the actor; no old work resumes.
    port.view.pathActive = false;
    p.Forget(103002); CHECK(!p.Bound() && !p.Running());
    p.Frame(port, 104000); CHECK(port.moves == 102);
}

static void TestFailureModes()
{
    for (int variant = 0; variant < 6; ++variant)
    {
        Pilot p; Port port(p);
        CHECK(p.Start(port, 1, 900, Point(100, 0, 0), 1000));
        p.Frame(port, 1000); CHECK(port.moves == 1);
        if (variant == 0) port.view.alive = false;
        if (variant == 1) port.view.movable = false;
        if (variant == 2) port.view.map = 8;
        if (variant == 3) port.view.pathActive = false;
        if (variant == 4) port.missing = true;
        p.Frame(port, variant == 5 ? 4000 : 1250);
        CHECK(!p.Running() && p.Bound());
        CHECK(p.BrainMode() == BLOCKED);
        for (UInt32 tick = 5000; tick < 10000; tick += 250) p.Frame(port, tick);
        CHECK(port.moves == 1);
        if (variant == 2 || variant == 4)
        {
            CHECK(!p.Stop(port, 10000));
            CHECK(p.Bound() && !p.Running());
            p.Forget(10001); CHECK(!p.Bound());
        }
        else CHECK(p.Stop(port, 10000) && !p.Bound());
    }
    {
        Pilot p; Port port(p); port.denyMove = true;
        CHECK(p.Start(port, 1, 900, Point(100, 0, 0), 1000));
        p.Frame(port, 1000); p.Frame(port, 2000); p.Frame(port, 3000);
        CHECK(!p.Running() && p.BrainMode() == BLOCKED && port.moves == 0);
        CHECK(p.Stop(port, 4000));
    }
    {
        Pilot p; Port port(p);
        CHECK(p.Start(port, 1, 900, Point(100, 0, 0), 1000));
        p.Frame(port, 1000); port.denyStop = true;
        CHECK(!p.Stop(port, 1001) && p.Bound());
        CHECK(!p.Start(port, 2, 901, Point(100, 0, 0), 1002));
        port.denyStop = false;
        CHECK(p.Stop(port, 1003) && !p.Bound());
    }
    {
        const UInt32 now = 0xFFFFFF00U;
        Pilot p; Port port(p);
        CHECK(p.Start(port, 1, 900, Point(100, 0, 0), now));
        p.Frame(port, now); port.view.position.x = 100; port.view.pathActive = false;
        p.Frame(port, now + 1000);
        CHECK(p.Running() && port.moves == 2);
        CHECK(p.Stop(port, now + 1001));
    }
}

static void TestCancellationAndParser()
{
    UInt32 value = 9;
    CHECK(ParseAdminID("4294967295", value) && value == 0xFFFFFFFFU);
    CHECK(ParseAdminID("1", value) && value == 1);
    CHECK(ParseAdminID("00001", value) && value == 1);
    const char* invalid[] = { NULL, "", "0", "-1", "+1", " 1", "1 ", "1x", "4294967296", "99999999999999999" };
    for (unsigned int n = 0; n < sizeof(invalid)/sizeof(invalid[0]); ++n)
    { value = 7; CHECK(!ParseAdminID(invalid[n], value) && value == 7); }
    Controller c; Profile profile; profile.routePilot = true;
    CHECK(c.Configure(profile) && c.Start(Key(1, 1), 1000));
    Snapshot s; s.valid = true; s.actor = Key(1, 1); s.observedAt = 1000;
    Action a; CHECK(c.Tick(1000, s, a) && a.type == TRAVEL_TO_FARM);
    Result r; r.actor = a.actor; r.sequence = a.sequence; r.worldRevision = 1;
    r.outcome = CANCELLED_MOVEMENT;
    CHECK(!c.Resolve(r, 1001)); // Only a stopped/quarantined movement can be reconciled.
    c.Stop(); CHECK(c.Resolve(r, 1001) && !c.HasPending());

    Controller buyer; profile.routePilot = false; profile.allowCommerce = true;
    profile.supplyItemId = 700;
    CHECK(buyer.Configure(profile) && buyer.Start(Key(2, 1), 1000));
    s.actor = Key(2, 1); s.atTown = true; s.freeSlots = 1; s.merchant = Key(100, 1);
    s.purchaseAllowed = true; s.quotedSupplyPrice = 20; s.quotedSupplyQuantity = 20;
    CHECK(buyer.Tick(1000, s, a) && a.type == BUY_SUPPLIES);
    r.actor = a.actor; r.sequence = a.sequence;
    buyer.Stop(); CHECK(!buyer.Resolve(r, 1001) && buyer.HasPending());
}

int main()
{
    TestGuards(); TestWalkingAndLifecycle(); TestFailureModes(); TestCancellationAndParser();
    printf("Ran Life Pilot: PASS (%lu checks, pointer size %u)\n", checks, unsigned(sizeof(void*)));
    return 0;
}
