#include "D:/srcuf64bit/Lib_Engine/Common/ClientFramePacing.h"
#include <cstdio>
#include <stdexcept>
#include <vector>

static int checks=0;
static void Check(bool ok,const char* why){++checks;if(!ok)throw std::runtime_error(why);}
class CGameClientApp;
struct Simulation {
    DWORD now,start,duration;
    unsigned renderWorkMs;
    bool minimized,visible,flood,paused,reentrantClose;
    bool restored,closeSent;
    int restoreAt,closeAt,frames,renders,messages,posts,exits,loops;
    std::vector<DWORD> tickTimes;
    CGameClientApp* app;
    Simulation():now(0),start(0),duration(200),renderWorkMs(1),minimized(true),visible(true),flood(false),paused(false),reentrantClose(false),restored(false),closeSent(false),restoreAt(-1),closeAt(-1),frames(0),renders(0),messages(0),posts(0),exits(0),loops(0),app(NULL){}
} sim;
static void FakeWait(double seconds);
struct TestWindow {
    HWND GetSafeHwnd(){return reinterpret_cast<HWND>(1);}
    HRESULT FrameMove3DEnvironment(){++sim.frames;sim.tickTimes.push_back(sim.now);++sim.now;if(!sim.paused)FakeWait(0.020);return S_OK;}
    HRESULT Render3DEnvironment(){++sim.renders;sim.now+=sim.renderWorkMs;return S_OK;}
    void PostMessage(UINT,WPARAM,LPARAM){++sim.posts;}
};
class CGameClientApp {
public:
    BOOL m_bIsActive,m_bShutDown;
    TestWindow* m_pWnd;
    CGameClientApp(TestWindow* w):m_bIsActive(TRUE),m_bShutDown(FALSE),m_pWnd(w){sim.app=this;}
    int ExitInstance(){++sim.exits;m_pWnd=NULL;return 0;}
    int Run();
};
static DWORD Age(){return sim.now-sim.start;}
static void CloseApp(){sim.app->m_bShutDown=TRUE;sim.app->m_pWnd=NULL;}
static void FakeWait(double seconds){
    if(sim.reentrantClose){CloseApp();return;}
    if(sim.flood)return; // Message queue is already readable: no timer wait.
    DWORD advance=ClientFramePacing::TimeoutMilliseconds(seconds);
    if(sim.restoreAt>=0 && !sim.restored && Age()<DWORD(sim.restoreAt) && Age()+advance>DWORD(sim.restoreAt))advance=DWORD(sim.restoreAt)-Age();
    if(sim.closeAt>=0 && !sim.closeSent && Age()<DWORD(sim.closeAt) && Age()+advance>DWORD(sim.closeAt))advance=DWORD(sim.closeAt)-Age();
    sim.now+=advance;
}
namespace LoopPacing {
    typedef ClientFramePacing::BackgroundClock BackgroundClock;
    enum {MESSAGE_BATCH_LIMIT=ClientFramePacing::MESSAGE_BATCH_LIMIT,MESSAGE_BATCH_BUDGET_MS=ClientFramePacing::MESSAGE_BATCH_BUDGET_MS};
    static void WaitForMessages(double s){FakeWait(s);}
}
static DWORD FakeTick(){return sim.now;}
static BOOL FakeIconic(HWND){return sim.minimized;}
static BOOL FakeVisible(HWND){return sim.visible;}
static BOOL FakePeek(MSG* msg,HWND,UINT,UINT,UINT){
    if(++sim.loops>10000)throw std::runtime_error("run loop spins without advancing clock");
    msg->wParam=0;msg->lParam=0;
    if(Age()>=sim.duration){msg->message=WM_QUIT;msg->wParam=77;return TRUE;}
    if(sim.closeAt>=0 && !sim.closeSent && Age()>=DWORD(sim.closeAt)){sim.closeSent=true;msg->message=WM_APP+2;return TRUE;}
    if(sim.restoreAt>=0 && !sim.restored && Age()>=DWORD(sim.restoreAt)){sim.restored=true;msg->message=WM_APP+1;return TRUE;}
    if(sim.flood){msg->message=WM_APP+3;return TRUE;}
    return FALSE;
}
static BOOL FakeTranslate(const MSG*){return TRUE;}
static LRESULT FakeDispatch(const MSG* msg){
    if(msg->message==WM_APP+1){sim.minimized=false;sim.app->m_bIsActive=TRUE;}
    else if(msg->message==WM_APP+2)CloseApp();
    else if(msg->message==WM_APP+3){++sim.messages;++sim.now;}
    return 0;
}
#undef PeekMessage
#undef DispatchMessage
#define PeekMessage FakePeek
#define DispatchMessage FakeDispatch
#define TranslateMessage FakeTranslate
#define GetTickCount FakeTick
#define IsIconic FakeIconic
#define IsWindowVisible FakeVisible
#define ClientFramePacing LoopPacing
#include "ClientRunMethod.inl"
#undef ClientFramePacing
#undef PeekMessage
#undef DispatchMessage
#undef TranslateMessage
#undef GetTickCount
#undef IsIconic
#undef IsWindowVisible

static void RunScenario(const char* label){
    TestWindow window;CGameClientApp app(&window);
    if(!sim.minimized)app.m_bIsActive=TRUE;
    int result=app.Run();
    Check(sim.exits==1,"ExitInstance called once");
    Check(result==(sim.closeSent||sim.reentrantClose?0:77),"quit/close exit result preserved");
    Check(sim.posts==0,"no window access/post after destruction");
    std::printf("PASS %s: updates=%d render=%d network_messages=%d loops=%d\n",label,sim.frames,sim.renders,sim.messages,sim.loops);
}
int main(){try{
    sim=Simulation();RunScenario("minimized with no incoming messages");
    Check(sim.frames>=9 && sim.frames<=11,"logic continues at bounded cadence without messages");Check(sim.renders==0,"no minimized Render/Present");
    for(size_t i=1;i<sim.tickTimes.size();++i)Check(sim.tickTimes[i]-sim.tickTimes[i-1]>=20,"background updates cannot run faster than 20ms");
    sim=Simulation();sim.flood=true;RunScenario("continuous network traffic");
    Check(sim.frames>=8,"network flood cannot starve background logic");Check(sim.messages>=180,"network messages still dispatched");Check(sim.renders==0,"network traffic cannot trigger minimized renders");
    sim=Simulation();sim.restoreAt=50;RunScenario("restore to foreground");Check(sim.frames>0 && sim.renders>0,"restore returns to foreground rendering");
    sim=Simulation();sim.visible=false;sim.minimized=false;RunScenario("hidden window");Check(sim.renders==0,"hidden window is not rendered");
    sim=Simulation();sim.paused=true;RunScenario("paused logic");Check(sim.loops<100,"paused logic does not hot-loop");
    sim=Simulation();sim.closeAt=10;RunScenario("close message while minimized");
    sim=Simulation();sim.reentrantClose=true;RunScenario("window destroyed during frame wait");
    sim=Simulation();sim.start=sim.now=0xfffffff0UL;RunScenario("GetTickCount rollover");Check(sim.frames>=9,"rollover does not stop bot/network updates");
    sim=Simulation();sim.minimized=false;RunScenario("foreground original FPS policy");Check(sim.renders==200,"no new 60 FPS clamp in outer application loop");
    sim=Simulation();sim.minimized=false;sim.renderWorkMs=33;RunScenario("foreground original slower renderer");Check(sim.renders>0 && sim.renders<=7,"existing slower render/VSync is respected without catch-up burst");
    sim=Simulation();sim.minimized=false;sim.flood=true;RunScenario("foreground input flood");Check(sim.renders>=35,"input flood cannot starve foreground rendering");Check(sim.messages>100,"input and network dispatch continues at original FPS policy");
    std::printf("PASS %d production Run-loop assertions with deterministic Win32/window mocks; not live bot/game testing\n",checks);return 0;
}catch(const std::exception& e){std::printf("FAIL %s\n",e.what());return 1;}}
