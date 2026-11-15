#include "D:/srcuf64bit/GameClient/ForegroundFrameLimit.h"
#include <cstdio>
#include <stdexcept>

static unsigned checks=0;
static void Check(bool ok,const char* why){++checks;if(!ok)throw std::runtime_error(why);}
static unsigned Simulate(unsigned workMs){
    ClientForegroundLimit::Clock clock;unsigned frames=0;
    for(unsigned ms=0;ms<3000;ms+=workMs){double now=ms*0.001;if(clock.Remaining(now)<=0.0){clock.Record(now);++frames;}}
    return frames;
}
int main(){try{
    using namespace ClientForegroundLimit;
    Check(FIXED_FPS==60,"release client has built-in 60 FPS ceiling");
    Clock clock;Check(clock.Remaining(100)==0,"first foreground frame immediate");
    clock.Record(100);Check(clock.Remaining(100.005)>0.011 && clock.Remaining(100.005)<0.012,"network wake before deadline does not allow extra frame");
    Check(clock.Remaining(100.020)==0,"frame due");clock.Record(100.020);
    Check(clock.Remaining(100.020)>0.013 && clock.Remaining(100.020)<0.014,"cadence does not accumulate scheduler delay");
    clock.Record(200);Check(clock.Remaining(200)>0.016 && clock.Remaining(200)<0.017,"long stall does not cause backlog burst");
    Check(clock.Remaining(1)==0,"clock restart immediate");clock.Record(1);
    Check(clock.Remaining(1)>0.016,"clock restart records new origin");
    clock.Reset();Check(clock.Remaining(1)==0,"restore clears stale foreground deadline");
    unsigned work[]={1,2,5};
    for(unsigned r=0;r<sizeof(work)/sizeof(work[0]);++r){unsigned n=Simulate(work[r]);Check(n>=179 && n<=181,"built-in ceiling enforced over three seconds");std::printf("SIMULATED fixed=60 FPS, work_step=%ums, 3s frames=%u\n",work[r],n);}
    Check(Simulate(33)<=92,"slow render work stays below ceiling without catch-up burst");
    double first=SecondsNow();Sleep(5);Check(SecondsNow()>=first,"native foreground clock monotonic");
    std::printf("PASS %u built-in 60 FPS assertions; no external settings or game/GPU benchmark\n",checks);return 0;
}catch(const std::exception& e){std::printf("FAIL %s\n",e.what());return 1;}}
