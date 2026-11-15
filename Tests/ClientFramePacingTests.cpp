#include "D:/srcuf64bit/Lib_Engine/Common/ClientFramePacing.h"
#include <cstdio>
#include <stdexcept>
#include <limits>

static unsigned checks=0;
static void Check(bool ok,const char* reason){++checks;if(!ok)throw std::runtime_error(reason);}
static double Now(){LARGE_INTEGER f,t;QueryPerformanceFrequency(&f);QueryPerformanceCounter(&t);return double(t.QuadPart)/double(f.QuadPart);}
static double CpuMilliseconds(){FILETIME a,b,k,u;GetProcessTimes(GetCurrentProcess(),&a,&b,&k,&u);ULARGE_INTEGER kt,ut;kt.LowPart=k.dwLowDateTime;kt.HighPart=k.dwHighDateTime;ut.LowPart=u.dwLowDateTime;ut.HighPart=u.dwHighDateTime;return double(kt.QuadPart+ut.QuadPart)/10000.0;}
static void Drain(){MSG msg;while(PeekMessage(&msg,NULL,0,0,PM_REMOVE)){};}
static DWORD WINAPI Sender(void* id){Sleep(5);PostThreadMessage(*static_cast<DWORD*>(id),WM_APP+10,0,0);return 0;}

static void CoreTests(){
    using namespace ClientFramePacing;
    BackgroundClock clock;
    Check(clock.Remaining(100)==0,"first background update immediate");
    clock.Record(100);
    for(DWORD i=0;i<20;++i)Check(clock.Remaining(100+i)==20-i,"background cadence");
    Check(clock.Remaining(120)==0,"20ms update due");
    Check(clock.Remaining(500)==0,"late update due without catch-up burst");
    clock.Record(0xfffffff0UL);
    Check(clock.Remaining(3)==1,"tick counter rollover before deadline");
    Check(clock.Remaining(4)==0,"tick counter rollover deadline");
    clock.Reset();Check(clock.Remaining(4)==0,"restore resets background cadence");
    Check(TimeoutMilliseconds(-1)==0,"negative wait rejected");
    Check(TimeoutMilliseconds(0)==0,"zero wait rejected");
    Check(TimeoutMilliseconds(std::numeric_limits<double>::quiet_NaN())==0,"NaN wait rejected");
    Check(TimeoutMilliseconds(0.000001)==1,"tiny wait never becomes Sleep(0)");
    Check(TimeoutMilliseconds(0.020)==20,"20ms timeout retained");
    Check(TimeoutMilliseconds(0.033)==33,"foreground frame limit retained");
    Check(TimeoutMilliseconds(100)==1000,"large timeout bounded");
    Check(AdvanceFrameTime(5.0,0.0,0.033)==5.0,"first foreground frame starts at current time");
    Check(AdvanceFrameTime(5.04,5.0,0.033)>5.032 && AdvanceFrameTime(5.04,5.0,0.033)<5.034,"scheduler jitter does not accumulate in deadline");
    Check(AdvanceFrameTime(10.0,5.0,0.033)==10.0,"restore/long stall does not trigger catch-up burst");
    Check(AdvanceFrameTime(4.0,5.0,0.033)==4.0,"clock reset handled");
    Drain();
    MessageWaiter waiter;
    Check(waiter.HasTimer(),"native timer created");
    double start=Now();waiter.Wait(0.020);double elapsed=Now()-start;
    Check(elapsed>=0.005 && elapsed<0.250,"native wait really blocks for deadline");
    PostThreadMessage(GetCurrentThreadId(),WM_APP+1,0,0);
    MSG msg;Check(PeekMessage(&msg,NULL,0,0,PM_NOREMOVE)!=0,"queued message exists");
    start=Now();waiter.Wait(0.200);
    Check(Now()-start<0.100,"seen but unread message wakes timer immediately");
    Check(PeekMessage(&msg,NULL,0,0,PM_REMOVE)!=0 && msg.message==WM_APP+1,"wait does not consume network/input message");
    PostThreadMessage(GetCurrentThreadId(),WM_QUIT,123,0);
    waiter.Wait(0.200);
    Check(PeekMessage(&msg,NULL,0,0,PM_REMOVE)!=0 && msg.message==WM_QUIT && msg.wParam==123,"quit and exit code preserved");
    DWORD threadId=GetCurrentThreadId();HANDLE sender=CreateThread(NULL,0,Sender,&threadId,0,NULL);
    Check(sender!=NULL,"sender created");
    start=Now();waiter.Wait(0.200);
    Check(Now()-start<0.150,"incoming message interrupts native wait");
    WaitForSingleObject(sender,1000);CloseHandle(sender);Drain();
    MessageWaiter regular(true,false);
    Check(regular.HasTimer() && !regular.UsesHighResolutionTimer(),"older-Windows ordinary timer fallback");
    start=Now();regular.Wait(0.005);Check(Now()-start<0.200,"ordinary timer fallback returns");
    MessageWaiter noTimer(false);
    Check(!noTimer.HasTimer(),"timer-creation failure fixture");
    start=Now();noTimer.Wait(0.010);Check(Now()-start>=0.002,"no-timer fallback blocks rather than spins");
    PostThreadMessage(threadId,WM_APP+2,0,0);start=Now();noTimer.Wait(0.200);
    Check(Now()-start<0.100,"no-timer fallback still wakes for messages");Drain();
    DWORD handlesBefore=0,handlesAfter=0;GetProcessHandleCount(GetCurrentProcess(),&handlesBefore);
    for(int i=0;i<100;++i){MessageWaiter temporary;}
    GetProcessHandleCount(GetCurrentProcess(),&handlesAfter);
    Check(handlesAfter<=handlesBefore+1,"timer handles released");
    std::printf("PASS %u frame pacing assertions; high-resolution timer=%s\n",checks,waiter.UsesHighResolutionTimer()?"yes":"no");
}
struct Sample{double cpu,wall;unsigned frames,waitCalls;};
static Sample Benchmark(bool modern){
    ClientFramePacing::MessageWaiter waiter;
    const double begin=Now(),cpu=CpuMilliseconds();double previous=begin;
    Sample sample={0,0,0,0};
    while(Now()-begin<3.0){
        const double now=Now();
        if(now>=previous+0.033){previous=modern?ClientFramePacing::AdvanceFrameTime(now,previous,0.033):now;++sample.frames;}
        else{++sample.waitCalls;if(modern)waiter.Wait(previous+0.033-now);else Sleep(0);}
    }
    sample.cpu=CpuMilliseconds()-cpu;sample.wall=Now()-begin;return sample;
}
int main(){try{
    CoreTests();Drain();
    Sample before=Benchmark(false),after=Benchmark(true);
    std::printf("MICROBENCHMARK_ONLY old: CPU_ms=%.3f wall_ms=%.3f frames=%u wait_calls=%u\n",before.cpu,before.wall*1000,before.frames,before.waitCalls);
    std::printf("MICROBENCHMARK_ONLY new: CPU_ms=%.3f wall_ms=%.3f frames=%u wait_calls=%u\n",after.cpu,after.wall*1000,after.frames,after.waitCalls);
    Check(after.frames>=before.frames*0.90,"native frame throughput does not regress more than 10 percent");
    Check(after.frames<=after.wall/0.033+1,"nominal foreground frame cap is not exceeded");
    Check(after.waitCalls<before.waitCalls/10,"busy polling eliminated");
    Check(before.cpu<50 || after.cpu<before.cpu*0.5,"waiting CPU substantially reduced on measurable baseline");
    std::printf("PASS %u total assertions; not a live game CPU/GPU/RAM benchmark\n",checks);return 0;
}catch(const std::exception& error){std::printf("FAIL %s\n",error.what());return 1;}}
