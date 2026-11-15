// Standalone regression harness: includes exact production method bodies.
// Network, DB, clock and schedule-time arithmetic are stubbed; no live services.
#include <vector>
#include <map>
#include <cstdio>
#include <cstdlib>
#include <climits>
typedef unsigned long DWORD;
typedef unsigned short WORD;
static unsigned checks = 0;
#define CHECK(x) do { ++checks; if (!(x)) { std::printf("FAIL line %d: %s\n", __LINE__, #x); std::exit(1); } } while (0)
struct CDebugSet { static void ToFileWithTime(const char*, const char*, ...) {} };
struct CTimeSpan { CTimeSpan(int,int,int,int) {} };
struct CTime {
    int minute;
    CTime():minute(0) {}
    static CTime GetCurrentTime() { return CTime(); }
    int GetDayOfWeek() const { return 1 + minute / 1440 % 7; }
    int GetHour() const { return minute / 60 % 24; }
    int GetMinute() const { return minute % 60; }
    CTime& operator+=(const CTimeSpan&) { ++minute; return *this; }
};
void Sleep(int) {}
struct Schedule {
    WORD wStartDay, wStartHour, wStartMinute;
    int sItemRewardWIN, sItemRewardLOST;
    Schedule():wStartDay(1),wStartHour(0),wStartMinute(0),sItemRewardWIN(11),sItemRewardLOST(22) {}
};
struct Next {
    DWORD dwIndex;
    Schedule sStartSched;
    WORD wBattleStartHour, wBattleStartMinute, wBattleEndHour, wBattleEndMinute;
    unsigned calculations;
    Next():dwIndex(UINT_MAX),wBattleStartHour(0),wBattleStartMinute(0),wBattleEndHour(0),wBattleEndMinute(0),calculations(0) {}
    void CalculateEndTime(WORD,WORD,WORD) { ++calculations; }
};
#define DECLARE_EVENT(cls, prefix) \
    const DWORD prefix##_SCHEDULE_NONE = UINT_MAX; \
    typedef Next prefix##_SCHED_NEXT; \
    struct cls { \
        Next m_sScheduleNext; std::vector<Schedule> m_vecSchedule; \
        WORD m_wRegisterTime, m_wBattleTime, m_wRewardTime; \
        cls():m_wRegisterTime(120),m_wBattleTime(600),m_wRewardTime(120) {} \
        void FindScheduleFirst(); bool FindScheduleNext(); \
    };
DECLARE_EVENT(GLPVPTyranny, TYRANNY)
DECLARE_EVENT(GLPVPSchoolWars, SCHOOLWARS)
DECLARE_EVENT(GLPVPCaptureTheFlag, CAPTURE_THE_FLAG)
DECLARE_EVENT(GLPVPEmperium, EMPERIUM)
DECLARE_EVENT(GLPVPFreePK, FREE_PK)
struct Player {
    WORD wRankAll, wInfoSchool, wInfoTeam;
    DWORD dwScoreTotal, dwInfoCharID;
    Player():wRankAll(1),wInfoSchool(0),wInfoTeam(0),dwScoreTotal(100),dwInfoCharID(1) {}
};
struct Reward { DWORD dwCharID; int sItemReward; bool bSent; };
typedef std::map<DWORD,Player> Players;
typedef Players::iterator SCHOOLWARS_PLAYER_DATA_MAP_ITER;
typedef Players::iterator CAPTURE_THE_FLAG_PLAYER_DATA_MAP_ITER;
typedef Player SCHOOLWARS_PLAYER_DATA;
typedef Player CAPTURE_THE_FLAG_PLAYER_DATA;
typedef Reward SCHOOLWARS_REWARD_DATA;
typedef Reward CAPTURE_THE_FLAG_REWARD_DATA;
const WORD SCHOOLWARS_SCHOOL_SIZE = 3;
const WORD CAPTURE_THE_FLAG_TEAM_SIZE = 2;
struct FieldFixture {
    std::map<DWORD,Reward> m_mapRewarded;
    Players m_mapPlayerDataSG,m_mapPlayerDataMP,m_mapPlayerDataPHX,m_mapPlayerDataA,m_mapPlayerDataB;
    Next m_sScheduleNext;
    std::vector<Schedule> m_vecSchedule;
    WORD m_wRewardLimitScoreWin,m_wRewardLimitScoreLost;
    FieldFixture():m_wRewardLimitScoreWin(50),m_wRewardLimitScoreLost(50) {}
};
struct GLPVPSchoolWarsField:FieldFixture { void GetRewards(WORD); };
struct GLPVPCaptureTheFlagField:FieldFixture { void GetRewards(WORD); };
#include "EventScheduleMethods.inl"
template<class T> void TestSchedule(const char* name) {
    T e;
    e.m_sScheduleNext.dwIndex = 0;
    e.m_sScheduleNext.wBattleStartHour = 12;
    e.FindScheduleFirst();
    CHECK(e.m_sScheduleNext.dwIndex == UINT_MAX);
    CHECK(e.m_sScheduleNext.wBattleStartHour == 0);
    CHECK(!e.FindScheduleNext());
    e.m_sScheduleNext.dwIndex = 0;
    CHECK(!e.FindScheduleNext()); // empty table with non-sentinel round
    CHECK(e.m_sScheduleNext.dwIndex == UINT_MAX);
    e.m_vecSchedule.resize(1);
    e.FindScheduleFirst();
    CHECK(e.m_sScheduleNext.dwIndex == 0);
    CHECK(e.FindScheduleNext()); // one entry wraps to itself
    CHECK(e.m_sScheduleNext.dwIndex == 0);
    e.m_vecSchedule.resize(3);
    e.m_vecSchedule[1].sItemRewardWIN = 101;
    e.m_vecSchedule[2].sItemRewardWIN = 102;
    CHECK(e.FindScheduleNext());
    CHECK(e.m_sScheduleNext.dwIndex == 1);
    CHECK(e.m_sScheduleNext.sStartSched.sItemRewardWIN == 101);
    CHECK(e.FindScheduleNext());
    CHECK(e.m_sScheduleNext.dwIndex == 2);
    CHECK(e.FindScheduleNext());
    CHECK(e.m_sScheduleNext.dwIndex == 0);
    DWORD bad[] = {3,UINT_MAX-1,0x80000000UL,UINT_MAX};
    for(unsigned i=0;i<4;++i) {
        e.m_sScheduleNext.dwIndex = bad[i];
        CHECK(!e.FindScheduleNext());
        CHECK(e.m_sScheduleNext.dwIndex == UINT_MAX);
    }
    e.m_vecSchedule[0].wStartDay = 2;
    e.m_vecSchedule[1].wStartDay = 3;
    e.m_vecSchedule[2].wStartMinute = 1;
    e.FindScheduleFirst();
    CHECK(e.m_sScheduleNext.dwIndex == 2); // clock scan: next minute
    e.m_vecSchedule.clear(); // simulated reload removes all schedules
    CHECK(!e.FindScheduleNext());
    CHECK(e.m_sScheduleNext.dwIndex == UINT_MAX);
    std::printf("PASS %s schedule\n",name);
}
template<class T> void TestRewards(T& e, const char* name, WORD size) {
    e.m_vecSchedule.resize(2);
    e.m_vecSchedule[1].sItemRewardWIN = 111;
    e.m_vecSchedule[1].sItemRewardLOST = 222;
    e.m_sScheduleNext.dwIndex = 1;
    e.GetRewards(0);
    CHECK(e.m_mapRewarded.size() == size);
    CHECK(e.m_mapRewarded[1].sItemReward == 111);
    CHECK(e.m_mapRewarded[2].sItemReward == 222);
    CHECK(!e.m_mapRewarded[1].bSent);
    e.GetRewards(size); CHECK(e.m_mapRewarded.empty()); // no winner
    DWORD bad[] = {2,UINT_MAX-1,0x80000000UL,UINT_MAX};
    for(unsigned i=0;i<4;++i) {
        e.m_sScheduleNext.dwIndex=bad[i];
        e.GetRewards(0); CHECK(e.m_mapRewarded.empty());
    }
    e.m_vecSchedule.clear(); e.m_sScheduleNext.dwIndex=0;
    e.GetRewards(0); CHECK(e.m_mapRewarded.empty());
    std::printf("PASS %s rewards\n",name);
}
int main() {
    static_assert(sizeof(DWORD)==4,"Windows DWORD required");
    TestSchedule<GLPVPTyranny>("Tyranny");
    TestSchedule<GLPVPSchoolWars>("SchoolWars");
    TestSchedule<GLPVPCaptureTheFlag>("CaptureTheFlag");
    TestSchedule<GLPVPEmperium>("Emperium");
    TestSchedule<GLPVPFreePK>("FreePK");
    GLPVPSchoolWarsField sw; GLPVPCaptureTheFlagField ctf;
    Player a,b,c; b.dwInfoCharID=2; b.wInfoSchool=b.wInfoTeam=1;
    c.dwInfoCharID=3; c.wInfoSchool=2;
    sw.m_mapPlayerDataSG[1]=a; sw.m_mapPlayerDataMP[2]=b; sw.m_mapPlayerDataPHX[3]=c;
    ctf.m_mapPlayerDataA[1]=a; ctf.m_mapPlayerDataB[2]=b;
    TestRewards(sw,"SchoolWars",3); TestRewards(ctf,"CaptureTheFlag",2);
    std::printf("PASS all %u assertions (production methods; stubs, no DB/network)\n",checks);
}
