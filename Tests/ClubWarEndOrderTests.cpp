#include <windows.h>
#include <strsafe.h>
#include <limits.h>
#include <string>
#include <stdio.h>

struct SNATIVEID { DWORD id; SNATIVEID(DWORD value):id(value){} };
struct GLCLUB { char m_szName[33]; };
struct GLAGLandMan { bool m_bClubWarLock; };
namespace GLMSG {
    struct SNET_CLUB_BATTLE_END_FLD { DWORD dwID; };
    struct SNET_CLUB_BATTLE_END_BRD {
        enum { TEXT_LEN=64 };
        char szName[TEXT_LEN],szClubName[33]; bool bSpecial;
    };
}
enum { CHAR_SZNAME=33 };
struct ClubMan {
    GLCLUB club; bool present;
    GLCLUB* GetClub(DWORD) { return present ? &club : NULL; }
};
struct GLAgentServer {
    ClubMan clubs; GLAGLandMan lands[4];
    int fieldMessages,clientMessages; bool lastSpecial;
    static GLAgentServer& GetInstance() { static GLAgentServer server; return server; }
    ClubMan& GetClubMan() { return clubs; }
    GLAGLandMan* GetByMapID(SNATIVEID id) { return id.id < 4 ? &lands[id.id] : NULL; }
    void SENDTOCHANNEL(GLMSG::SNET_CLUB_BATTLE_END_FLD*,int) { ++fieldMessages; }
    void SENDTOALLCLIENT(GLMSG::SNET_CLUB_BATTLE_END_BRD* msg) { ++clientMessages; lastSpecial=msg->bSpecial; }
};
struct GLGuidance {
    enum { MAX_TIME=64,MAX_MAP_LOCK=4 };
    struct BattleTime { bool bSpecial; } m_sTIME[MAX_TIME];
    bool m_bBattle,m_bNotifyOneHour,m_bNotifyHalfHour,m_bNotify10MinHour;
    DWORD m_dwBattleOrder,m_dwGuidanceClub,m_dwID,m_dwMapLock[MAX_MAP_LOCK];
    float m_fBattleTimer; std::string m_strName;
    void DoBattleEnd();
};

// Exact function extracted from production; all state transition logic is real.
#include "DoBattleEnd.inl"

#define CHECK(x) do {if(!(x)){printf("FAIL line %d\n",__LINE__);return 1;}}while(0)
int main() {
    const DWORD orders[]={0,63,0,63,64,UINT_MAX,0x80000000};
    const bool special[]={false,false,true,true,false,false,false};
    GLAgentServer& server=GLAgentServer::GetInstance();
    for(unsigned test=0;test<sizeof(orders)/sizeof(orders[0]);++test) {
        GLGuidance guidance;
        for(unsigned n=0;n<GLGuidance::MAX_TIME;++n) guidance.m_sTIME[n].bSpecial=special[test];
        guidance.m_dwBattleOrder=orders[test]; guidance.m_bBattle=true;
        guidance.m_bNotifyOneHour=guidance.m_bNotifyHalfHour=guidance.m_bNotify10MinHour=true;
        guidance.m_fBattleTimer=3601.f; guidance.m_dwGuidanceClub=0; guidance.m_dwID=4;
        guidance.m_strName="club-war";
        for(unsigned n=0;n<4;++n) {guidance.m_dwMapLock[n]=n;server.lands[n].m_bClubWarLock=true;}
        server.clubs.present=(test%2)==0;
        StringCchCopyA(server.clubs.club.m_szName,33,"test-club");
        server.fieldMessages=server.clientMessages=0;
        guidance.DoBattleEnd();
        CHECK(!guidance.m_bBattle && guidance.m_dwBattleOrder==UINT_MAX);
        CHECK(!guidance.m_bNotifyOneHour && !guidance.m_bNotifyHalfHour && !guidance.m_bNotify10MinHour);
        CHECK(guidance.m_fBattleTimer==0.f);
        CHECK(server.fieldMessages==1 && server.clientMessages==1);
        CHECK(server.lastSpecial==special[test]);
        for(unsigned n=0;n<4;++n) CHECK(!server.lands[n].m_bClubWarLock);
    }
    printf("PASS x64 production DoBattleEnd: first/last ordinary+special schedules, invalid indices, club lookup, notifications, map unlock, final state\n");
    return 0;
}
