#include <cstdio>
#include <map>
#include "../Lib_Client/G-Logic/RanLife/RanLifePopulation.h"

using namespace RanLife;

namespace
{
    int failures = 0;
    void Check(bool condition, const char* message)
    {
        if (condition) return;
        ++failures;
        std::printf("FAIL: %s\n", message);
    }

    class PopulationPort : public HuntPort
    {
    public:
        std::map<UInt32, UInt32> gaeaByChar;
        std::map<UInt32, UInt32> readsByChar;
        bool invalidCandidate;

        PopulationPort() : invalidCandidate(false) {}

        virtual bool ReadActor(const Key& key, UInt32 gaea, HuntActor& view)
        {
            if (gaeaByChar[key.id] != gaea) return false;
            ++readsByChar[key.id];
            view.map = 5;
            view.healthPercent = 100;
            view.position = Point(float(key.id % 20), 0, float(key.id % 30));
            view.allowed = view.alive = true;
            return true;
        }
        virtual bool FindMob(const Key&, UInt32, UInt32, const Point&, UInt32, HuntMob& mob)
        {
            if (!invalidCandidate) return false;
            mob = HuntMob();
            mob.position = Point(10,0,0); mob.hp = 100;
            mob.alive = mob.eligible = mob.visible = true;
            return true;
        }
        virtual bool ReadMob(const Key&, UInt32, UInt32, const MobKey&, HuntMob&)
        { return false; }
        virtual bool Move(const Key&, UInt32, UInt32, const HuntMob&, bool) { return false; }
        virtual bool Attack(const Key&, UInt32, UInt32, const MobKey&) { return false; }
        virtual bool Cancel(const Key&, UInt32) { return true; }
    };
}

int main()
{
    PopulationPort port;
    HuntPopulation population;
    const UInt32 firstChar = 1000;
    for (UInt32 i = 0; i < HuntPopulation::MAX_ACTORS; ++i)
    {
        const UInt32 charID = firstChar + i;
        const UInt32 gaea = 2000 + i;
        port.gaeaByChar[charID] = gaea;
        Check(population.Start(port, charID, gaea, 150, 100) , "attach up to 500 actors");
    }
    Check(population.RegisteredCount() == 500, "registered count is 500");
    Check(population.RunningCount() == 500, "running count is 500");
    port.gaeaByChar[9999] = 9999;
    Check(!population.Start(port, 9999, 9999, 150, 100), "reject actor 501");

    // Eight bounded frames service every actor without scanning work forever.
    for (UInt32 frame = 0; frame < 8; ++frame)
        population.Frame(port, 400 + frame * 250, 64);
    for (UInt32 i = 0; i < HuntPopulation::MAX_ACTORS; ++i)
        Check(port.readsByChar[firstChar + i] >= 2, "round-robin reaches every actor");

    const Hunt* first = population.Get(firstChar);
    Check(first && population.IsBinding(first->Actor(), first->GaeaID()), "binding identifies exact live generation");
    Check(population.Stop(port, firstChar), "stop one actor");
    Check(population.RunningCount() == 499, "single stop updates running count");
    Check(population.StopAll(port), "stop remaining actors");
    Check(population.RunningCount() == 0, "stop all reaches zero");

    population.Forget(firstChar);
    Check(population.RegisteredCount() == 499, "forget releases capacity");
    Check(population.Start(port, 9999, 9999, 150, 5000), "released slot can be reused");
    Check(population.RegisteredCount() == 500, "capacity restored to 500");

    PopulationPort recoveryPort;
    HuntPopulation recovery;
    recoveryPort.gaeaByChar[77] = 88;
    recoveryPort.invalidCandidate = true;
    Check(recovery.Start(recoveryPort,77,88,150,100),"recovery actor starts");
    recovery.Frame(recoveryPort,100,1);
    Check(recovery.RunningCount()==0 && recovery.RecoveringCount()==1,
        "terminal hunt enters bounded recovery queue");
    recoveryPort.invalidCandidate = false;
    recovery.Frame(recoveryPort,5099,1);
    Check(recovery.RunningCount()==0 && recovery.RecoveringCount()==1,
        "recovery observes five-second backoff");
    recovery.Frame(recoveryPort,5100,1);
    Check(recovery.RunningCount()==1 && recovery.RecoveringCount()==0,
        "eligible actor resumes automatically after backoff");
    Check(recovery.Stop(recoveryPort,77),"explicit stop succeeds after recovery");
    recovery.Frame(recoveryPort,20000,1);
    Check(recovery.RunningCount()==0 && recovery.RecoveringCount()==0,
        "explicit stop never auto-restarts");

    if (failures) return 1;
    std::printf("PASS: 500-actor bounded RanLife population scheduler\n");
    return 0;
}
