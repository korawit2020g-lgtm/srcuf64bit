#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <vector>
#include "OfflineAfkController.h"

static unsigned long checks=0;
static void Require(bool value,const char* message)
{ ++checks; if (!value) { fprintf(stderr,"FAIL: %s\n",message); exit(1); } }
enum { EM_ACT_DIE=1,EM_GETVA_AFTER=2,EM_REQ_LOGOUT=4,EM_ACT_WAITING=8,
    GLAT_IDLE=0,GLAT_MOVE=1,GLAT_ATTACK=2,GLAT_SKILL=3,GLAT_DIE=4 };
struct SNATIVEID { DWORD dwID; explicit SNATIVEID(DWORD id=0):dwID(id){} };
struct NET_MSG_GENERIC { DWORD dwSize,nType; };
namespace GLMSG
{
    struct SNETPC_REQ_START_AFK_C2F
    { NET_MSG_GENERIC nmg; SNETPC_REQ_START_AFK_C2F(){nmg.dwSize=sizeof(*this);nmg.nType=1;} };
    struct SNETPC_REQ_CANCEL_AFK_C2F
    { NET_MSG_GENERIC nmg; SNETPC_REQ_CANCEL_AFK_C2F(){nmg.dwSize=sizeof(*this);nmg.nType=2;} };
}
struct SAFK_REWARD
{
    bool bMarket;
    DWORD dwReqContribution,dwMinLevel,dwMaxLevel;
    float fTime;
    SAFK_REWARD():bMarket(false),dwReqContribution(0),dwMinLevel(1),dwMaxLevel(135),fTime(30){}
};
class GLAFKData
{
public:
    SAFK_REWARD reward;
    bool available;
    GLAFKData():available(true){}
    static GLAFKData& GetInstance(){static GLAFKData data;return data;}
    SAFK_REWARD* GetAFKReward(DWORD zone){return available && zone==7 ? &reward : 0;}
};
struct SMAPNODE
{
    bool bPeaceZone,bBotCardEnable,bInstantMap,bBattleZone,bCDMZone,bClubBattleZone;
    bool bFreePK,bPKZone,bPKMap,bPVPTyrannyZone,bPVPSchoolWarsZone;
    bool bPVPCaptureTheFlagZone,bPVPEmperiumZone;
    SMAPNODE(){memset(this,0,sizeof(*this));bPeaceZone=true;}
};
struct GLLandMan
{
    bool instant,freePK,clubBattle;
    bool m_bGuidBattleMap,m_bGuidBattleMapHall,m_bClubDeathMatchMap,m_bPVPFreePKMap;
    bool m_bPVPTyrannyMap,m_bPVPSchoolWarsMap,m_bPVPCaptureTheFlagMap,m_bPVPEmperiumMap;
    GLLandMan(){memset(this,0,sizeof(*this));}
    bool IsInstantMap() const{return instant;}
    bool IsFreePK() const{return freePK;}
    bool IsClubBattleZone() const{return clubBattle;}
};
class GLChar;
class GLGaeaServer
{
public:
    GLChar* actor;
    SMAPNODE map;
    bool mapAvailable,stopping,m_bEmptyMsg,characterPresent,gaeaPresent;
    GLGaeaServer():actor(0),mapAvailable(true),stopping(false),m_bEmptyMsg(false),
        characterPresent(true),gaeaPresent(true){}
    const SMAPNODE* FindMapNode(SNATIVEID){return mapAvailable ? &map : 0;}
    GLChar* GetCharID(DWORD id){return characterPresent && id==456 ? actor : 0;}
    GLChar* GetChar(DWORD id){return gaeaPresent && id==12 ? actor : 0;}
    bool IsReserveServerStop() const{return stopping;}
};
struct Market {bool open;Market():open(false){}bool IsOpen()const{return open;}};
struct Confront {bool active;Confront():active(false){}bool IsCONFRONTING()const{return active;}};
class GLChar
{
    std::vector<int> m_sHITARRAY; // Actual controller must compile in member context.
protected:
    bool m_bIsAFK;
    float m_fAFKTimer;
    HRESULT MsgReqStartAFK(NET_MSG_GENERIC*);
    HRESULT MsgReqCancelAFK(NET_MSG_GENERIC*);
    void IsAFK(bool* successfulRound=0);
public:
    GLGaeaServer* m_pGLGaeaServer;
    GLLandMan* m_pLandMan;
    DWORD m_dwUserID,m_dwCharID,m_dwGaeaID,m_dwAFKValue,actState;
    SNATIVEID m_sMapID;
    bool ai,persistent,validBody,m_bUsingBot,m_bPassenger,m_bVehicle,hold,m_bAFKZone;
    int action;
    struct HP {WORD wNow;HP():wNow(100){}} m_sHP;
    Market m_sPMarket;
    Confront m_sCONFTING;
    LONGLONG m_llContributionPoint;
    WORD m_wLevel;
    unsigned int startCalls,cancelCalls,roundCalls,rewards,quotaReads,quotaReserves,refunds;
    bool startAllowed,cancelAllowed,quotaReadHealthy,quotaRoom,quotaReserveHealthy,space;
    bool partialFailure,insertFailure,missingReport,clearOnFailure,leaveFlag,leaveTimer;
    bool wrongStartFlag,wrongStartTimer;
    OfflinePlayer::AfkState* reentrantState;
    GLChar(GLGaeaServer* field,GLLandMan* land):m_bIsAFK(false),m_fAFKTimer(0),
        m_pGLGaeaServer(field),m_pLandMan(land),m_dwUserID(123),m_dwCharID(456),m_dwGaeaID(12),
        m_dwAFKValue(7),actState(EM_GETVA_AFTER),m_sMapID(22),ai(false),persistent(false),validBody(true),
        m_bUsingBot(false),m_bPassenger(false),m_bVehicle(false),hold(false),m_bAFKZone(true),action(GLAT_IDLE),
        m_llContributionPoint(100),m_wLevel(100),startCalls(0),cancelCalls(0),roundCalls(0),rewards(0),
        quotaReads(0),quotaReserves(0),refunds(0),startAllowed(true),cancelAllowed(true),quotaReadHealthy(true),
        quotaRoom(true),quotaReserveHealthy(true),space(true),partialFailure(false),insertFailure(false),
        missingReport(false),clearOnFailure(false),leaveFlag(false),leaveTimer(false),wrongStartFlag(false),
        wrongStartTimer(false),reentrantState(0){}
    DWORD GetUserID() const{return m_dwUserID;}
    bool IsServerAI()const{return ai;}
    bool IsRanLifePersistent()const{return persistent;}
    bool IsValidBody()const{return validBody;}
    bool IsSTATE(DWORD flag)const{return (actState & flag)!=0;}
    bool IsACTION(int value)const{return action==value;}
    bool VALID_HOLD_ITEM()const{return hold;}
    void SeedAfk(bool active,float remaining){m_bIsAFK=active;m_fAFKTimer=remaining;}
    bool Active()const{return m_bIsAFK;}
    float Timer()const{return m_fAFKTimer;}
    void QueueHit(){m_sHITARRAY.push_back(1);}
    OfflinePlayer::AfkStopReason CheckOfflineAfkRules(const OfflinePlayer::AfkState&,const OfflinePlayer::AfkOwner&);
    OfflinePlayer::AfkPhase BeginOfflineAfk(OfflinePlayer::AfkState&,const OfflinePlayer::AfkOwner&,DWORD);
    OfflinePlayer::AfkPhase FrameMoveOfflineAfk(OfflinePlayer::AfkState&,const OfflinePlayer::AfkOwner&,DWORD);
    OfflinePlayer::AfkPhase RunOfflineAfkRound(OfflinePlayer::AfkState&,const OfflinePlayer::AfkOwner&,OfflinePlayer::AfkId,DWORD);
    OfflinePlayer::AfkPhase StopOfflineAfk(OfflinePlayer::AfkState&,const OfflinePlayer::AfkOwner&,
        OfflinePlayer::AfkStopReason=OfflinePlayer::AFK_STOP_REQUESTED);
};
#include "OfflineAfkController.inl"

HRESULT GLChar::MsgReqStartAFK(NET_MSG_GENERIC* message)
{
    ++startCalls;
    Require(message && message->dwSize==sizeof(GLMSG::SNETPC_REQ_START_AFK_C2F) && message->nType==1,
        "Controller uses the canonical initialized start packet");
    if (!startAllowed || m_bIsAFK) return E_FAIL;
    ++quotaReads;
    if (!quotaReadHealthy || !quotaRoom){m_bIsAFK=false;m_fAFKTimer=0;return E_FAIL;}
    m_bIsAFK=!wrongStartFlag;
    m_fAFKTimer=wrongStartTimer ? 0 : GLAFKData::GetInstance().reward.fTime;
    return S_OK;
}
HRESULT GLChar::MsgReqCancelAFK(NET_MSG_GENERIC* message)
{
    ++cancelCalls;
    Require(message && message->dwSize==sizeof(GLMSG::SNETPC_REQ_CANCEL_AFK_C2F) && message->nType==2,
        "Controller uses the canonical initialized cancel packet");
    if (!cancelAllowed || !m_bIsAFK) return E_FAIL;
    m_bIsAFK=false;m_fAFKTimer=0;m_dwAFKValue=0;
    return S_OK;
}
void GLChar::IsAFK(bool* successfulRound)
{
    if(successfulRound)*successfulRound=false;
    ++roundCalls;
    if (reentrantState) StopOfflineAfk(*reentrantState,reentrantState->owner);
    if (!m_bAFKZone || !m_bIsAFK || !space) return;
    ++quotaReserves;
    if (!quotaReserveHealthy || !quotaRoom || clearOnFailure)
    {m_bIsAFK=false;m_fAFKTimer=0;return;}
    if (partialFailure){++rewards;m_bIsAFK=false;m_fAFKTimer=0;return;}
    if (insertFailure){++refunds;return;}
    ++rewards;
    m_bIsAFK=leaveFlag;m_fAFKTimer=leaveTimer ? 1.0f : 0.0f;
    if (successfulRound && !missingReport)*successfulRound=true;
}

using namespace OfflinePlayer;
struct Fixture
{
    GLGaeaServer field;
    GLLandMan land;
    GLChar actor;
    AfkOwner owner;
    AfkState session;
    Fixture():actor(&field,&land)
    {
        GLAFKData::GetInstance()=GLAFKData();field.actor=&actor;
        owner.actor=&actor;owner.user=123;owner.character=456;owner.gaea=12;
        owner.map=22;owner.boot=1;owner.generation=9;
    }
    void Begin()
    {
        Require(actor.BeginOfflineAfk(session,owner,1000)==AFK_RUNNING,"Canonical admission succeeds");
        Require(actor.Active() && actor.Timer()==30 && session.round==1 && !session.SnapshotReady(),
            "Admission arms exactly one canonical round");
    }
    void Due()
    {
        actor.SeedAfk(true,0);
        Require(actor.FrameMoveOfflineAfk(session,owner,2000)==AFK_DUE,"Authoritative zero timer becomes due");
        Require(actor.roundCalls==0,"Polling due does not independently grant a reward");
    }
};
static float InvalidFloat(DWORD bits){union Value {DWORD bits;float number;} value;value.bits=bits;return value.number;}
static void ExpectStopped(Fixture& test,AfkStopReason reason)
{
    Require(test.session.phase==AFK_STOPPED && test.session.reason==reason && test.session.SnapshotReady(),
        "Terminal stop exposes snapshot readiness only after canonical cleanup");
    Require(!test.actor.Active() && test.actor.Timer()==0,"Stop clears AFK and timer canonically");
    const unsigned int starts=test.actor.startCalls,rounds=test.actor.roundCalls,cancels=test.actor.cancelCalls;
    for (DWORD tick=0;tick<100;++tick)
        Require(test.actor.FrameMoveOfflineAfk(test.session,test.owner,tick)==AFK_STOPPED,"Stopped sessions never auto-retry");
    Require(test.actor.startCalls==starts && test.actor.roundCalls==rounds && test.actor.cancelCalls==cancels,
        "Repeated polls do not hit quota, rewards, or cancellation again");
}
static void TestLifecycle()
{
    Fixture test;
    Require(test.actor.FrameMoveOfflineAfk(test.session,test.owner,0)==AFK_NEW && test.actor.startCalls==0,
        "Polling is not an admission/activation path");
    test.Begin();
    Require(test.actor.startCalls==1 && test.actor.quotaReads==1,"Admission uses canonical start and quota exactly once");
    Require(test.actor.BeginOfflineAfk(test.session,test.owner,1001)==AFK_RUNNING && test.actor.startCalls==1,
        "Repeated admission does not duplicate start");
    Require(test.actor.RunOfflineAfkRound(test.session,test.owner,1,1001)==AFK_RUNNING && test.actor.roundCalls==0,
        "Early round callbacks never grant");
    test.Due();
    Require(test.actor.RunOfflineAfkRound(test.session,test.owner,1,2000)==AFK_REARM_PENDING,
        "Exact successful canonical round schedules a rearm");
    Require(test.actor.rewards==1 && test.actor.quotaReserves==1 && !test.actor.Active() && test.actor.Timer()==0,
        "Reward and quota are solely canonical effects");
    Require(test.actor.RunOfflineAfkRound(test.session,test.owner,1,2000)==AFK_REARM_PENDING && test.actor.rewards==1,
        "Duplicate due callback cannot grant again");
    Require(test.actor.FrameMoveOfflineAfk(test.session,test.owner,2000)==AFK_REARM_PENDING &&
        test.actor.FrameMoveOfflineAfk(test.session,test.owner,2099)==AFK_REARM_PENDING && test.actor.startCalls==1,
        "Rearm never busy-loops in the reward frame or before minimum delay");
    Require(test.actor.FrameMoveOfflineAfk(test.session,test.owner,2100)==AFK_RUNNING &&
        test.session.round==2 && test.actor.startCalls==2,"A later tick starts exactly one new canonical round");
    test.actor.SeedAfk(true,0);
    Require(test.actor.RunOfflineAfkRound(test.session,test.owner,1,2200)==AFK_RUNNING && test.actor.rewards==1,
        "Stale prior-round token cannot reward the new due round");
    Require(test.actor.RunOfflineAfkRound(test.session,test.owner,0,2200)==AFK_RUNNING && test.actor.rewards==1,
        "Zero round token is invalid");
    Require(test.actor.StopOfflineAfk(test.session,test.owner)==AFK_STOPPED,"Explicit stop cancels AFK");
    ExpectStopped(test,AFK_STOP_REQUESTED);
    Require(test.actor.BeginOfflineAfk(test.session,test.owner,9000)==AFK_STOPPED,"New opt-in requires a new state/generation");
    test.actor.SeedAfk(true,3);
    Require(test.actor.StopOfflineAfk(test.session,test.owner)==AFK_STOPPED && !test.actor.Active() && test.actor.Timer()==0,
        "Final pre-snapshot stop rechecks canonical state even after an earlier stop");
    Fixture adopted;adopted.actor.SeedAfk(true,30);adopted.Begin();
    Require(adopted.actor.startCalls==0 && adopted.actor.quotaReads==0,"Existing valid online AFK is adopted without resetting its timer/quota");
    adopted.actor.SeedAfk(true,13);
    Require(adopted.actor.FrameMoveOfflineAfk(adopted.session,adopted.owner,2000)==AFK_RUNNING && adopted.actor.Timer()==13,
        "Controller never decrements or replaces the authoritative countdown");
}
static void TestCanonicalFailures()
{
    for (unsigned int failure=0;failure<7;++failure)
    {
        Fixture test;test.Begin();test.Due();
        if(failure==0)test.actor.space=false;
        if(failure==1)test.actor.quotaReserveHealthy=false;
        if(failure==2)test.actor.quotaRoom=false;
        if(failure==3)test.actor.partialFailure=true;
        if(failure==4)test.actor.insertFailure=true;
        if(failure==5)test.actor.missingReport=true;
        if(failure==6)test.actor.clearOnFailure=true;
        Require(test.actor.RunOfflineAfkRound(test.session,test.owner,1,2000)==AFK_STOPPED,
            "Canonical inventory/quota/SQL/partial-insert or missing-result failure stops");
        Require(test.actor.roundCalls==1 && test.actor.startCalls==1,"Failed round is attempted exactly once");
        Require(test.actor.rewards==((failure==3 || failure==5) ? 1U : 0U),
            "Partial or unreported insertion never becomes authorization to rearm");
        ExpectStopped(test,AFK_STOP_ROUND_FAILED);
    }
    for (unsigned int failure=0;failure<5;++failure)
    {
        Fixture test;
        if(failure==0)test.actor.startAllowed=false;
        if(failure==1)test.actor.quotaReadHealthy=false;
        if(failure==2)test.actor.quotaRoom=false;
        if(failure==3)test.actor.wrongStartFlag=true;
        if(failure==4)test.actor.wrongStartTimer=true;
        Require(test.actor.BeginOfflineAfk(test.session,test.owner,0)==AFK_STOPPED || test.session.phase==AFK_FROZEN,
            "Unsuccessful or malformed canonical start is never accepted");
        Require(test.actor.rewards==0 && test.actor.roundCalls==0,"Admission grants no rewards");
        if(failure==3)Require(test.session.phase==AFK_FROZEN && !test.session.SnapshotReady(),
            "False flag with nonzero timetable cannot be silently force-cleared");
        else ExpectStopped(test,AFK_STOP_START_REJECTED);
    }
    for (unsigned int failure=0;failure<2;++failure)
    {
        Fixture test;test.Begin();test.Due();
        if(failure==0)test.actor.leaveFlag=true;else test.actor.leaveTimer=true;
        Require(test.actor.RunOfflineAfkRound(test.session,test.owner,1,2000)!=AFK_REARM_PENDING,
            "Even reported success must leave the canonical round actually complete");
        Require(test.actor.rewards==1 && test.actor.startCalls==1,"Inconsistent completion never receives another start");
    }
    Fixture missing;missing.Begin();missing.actor.SeedAfk(false,0);
    Require(missing.actor.FrameMoveOfflineAfk(missing.session,missing.owner,2000)==AFK_STOPPED,
        "A cleared flag alone is not evidence of successful reward");
    ExpectStopped(missing,AFK_STOP_RESULT_MISSING);
    Fixture retry;retry.Begin();retry.Due();
    Require(retry.actor.RunOfflineAfkRound(retry.session,retry.owner,1,2000)==AFK_REARM_PENDING,"Successful round enters pending state");
    retry.actor.quotaReadHealthy=false;
    Require(retry.actor.FrameMoveOfflineAfk(retry.session,retry.owner,2100)==AFK_STOPPED,"Failed canonical rearm stops terminally");
    ExpectStopped(retry,AFK_STOP_START_REJECTED);
}
static void TestStopFailureAndReentrancy()
{
    Fixture test;test.Begin();test.actor.cancelAllowed=false;
    Require(test.actor.StopOfflineAfk(test.session,test.owner)==AFK_FROZEN && !test.session.SnapshotReady(),
        "Failed canonical cancel freezes rather than faking snapshot readiness");
    Require(test.actor.Active() && test.actor.Timer()==30 && test.actor.cancelCalls==1,
        "Controller does not directly force flags or timetable");
    for(DWORD tick=0;tick<100;++tick)Require(test.actor.FrameMoveOfflineAfk(test.session,test.owner,tick)==AFK_FROZEN,
        "Frozen cancellation never busy-retries");
    Require(test.actor.cancelCalls==1,"Only explicit trusted reconciliation may retry cancellation");
    test.actor.cancelAllowed=true;
    Require(test.actor.StopOfflineAfk(test.session,test.owner)==AFK_STOPPED && test.session.SnapshotReady(),
        "Explicit same-owner cancellation retry may finish safely");
    Fixture inRound;inRound.Begin();inRound.Due();inRound.actor.reentrantState=&inRound.session;
    Require(inRound.actor.RunOfflineAfkRound(inRound.session,inRound.owner,1,2000)==AFK_STOPPED,
        "Reentrant stop while canonical reward is executing prevents later rearm");
    Require(inRound.session.reason==AFK_STOP_BUSY && !inRound.session.inRound && inRound.actor.startCalls==1,
        "In-flight reward state is fenced and stop is finalized after canonical return");
}
static void TestOwnership()
{
    for(unsigned int mismatch=0;mismatch<8;++mismatch)
    {
        Fixture test;test.Begin();AfkOwner wrong=test.owner;
        if(mismatch==0)wrong.actor=0;if(mismatch==1)++wrong.user;if(mismatch==2)++wrong.character;
        if(mismatch==3)++wrong.gaea;if(mismatch==4)++wrong.map;if(mismatch==5)++wrong.boot;
        if(mismatch==6)++wrong.generation;if(mismatch==7)wrong.generation=0;
        Require(test.actor.RunOfflineAfkRound(test.session,wrong,1,2000)==AFK_FROZEN,
            "Wrong actor/account/map/boot/generation cannot drive the managed session");
        Require(test.actor.Active() && test.actor.startCalls==1 && test.actor.roundCalls==0 && test.actor.cancelCalls==0,
            "Stale owner never mutates the actor");
        Require(!test.session.SnapshotReady(),"Wrong owner cannot make a snapshot-ready session");
        Require(test.actor.StopOfflineAfk(test.session,test.owner)==AFK_STOPPED,
            "Exact original owner can cancel after rejecting a stale event");
    }
    Fixture target;target.Begin();Fixture stranger;
    Require(stranger.actor.StopOfflineAfk(target.session,target.owner)==AFK_FROZEN && target.actor.Active() &&
        stranger.actor.cancelCalls==0,"Foreign actor method cannot cancel the original actor");
    for(unsigned int identity=0;identity<4;++identity)
    {
        Fixture test;test.Begin();
        if(identity==0)test.field.characterPresent=false;if(identity==1)test.field.gaeaPresent=false;
        if(identity==2)++test.actor.m_dwCharID;if(identity==3)++test.actor.m_dwGaeaID;
        Require(test.actor.FrameMoveOfflineAfk(test.session,test.owner,2000)==AFK_FROZEN && test.actor.cancelCalls==0,
            "Removed/recycled actor identity is not touched by old state");
    }
    for(unsigned int kind=0;kind<2;++kind)
    {
        Fixture test;test.actor.SeedAfk(true,30);
        if(kind==0)test.actor.ai=true;else test.actor.persistent=true;
        Require(test.actor.BeginOfflineAfk(test.session,test.owner,0)==AFK_FROZEN &&
            test.actor.startCalls==0 && test.actor.cancelCalls==0 && test.actor.Active(),
            "AI identity is never admitted or reconfigured by the human controller");
    }
}
static void TestRules()
{
    for(unsigned int failure=0;failure<25;++failure)
    {
        Fixture test;test.Begin();
        if(failure==0)test.actor.validBody=false;if(failure==1)test.actor.actState|=EM_ACT_DIE;
        if(failure==2)test.actor.m_sHP.wNow=0;if(failure==3)test.actor.m_sMapID.dwID=23;
        if(failure==4)test.actor.m_dwAFKValue=8;if(failure==5)test.actor.m_bAFKZone=false;
        if(failure==6)test.actor.m_bUsingBot=true;if(failure==7)test.actor.m_bPassenger=true;
        if(failure==8)test.actor.m_bVehicle=true;if(failure==9)test.actor.hold=true;
        if(failure==10)test.actor.m_sCONFTING.active=true;if(failure==11)test.actor.action=GLAT_MOVE;
        if(failure==12)test.actor.action=GLAT_ATTACK;if(failure==13)test.actor.action=GLAT_SKILL;
        if(failure==14)test.actor.QueueHit();if(failure==15)test.actor.actState&=~DWORD(EM_GETVA_AFTER);
        if(failure==16)test.actor.actState|=EM_REQ_LOGOUT;if(failure==17)test.actor.actState|=EM_ACT_WAITING;
        if(failure==18)test.field.stopping=true;if(failure==19)test.field.m_bEmptyMsg=true;
        if(failure==20)GLAFKData::GetInstance().available=false;
        if(failure==21)GLAFKData::GetInstance().reward.bMarket=true;
        if(failure==22)GLAFKData::GetInstance().reward.dwReqContribution=101;
        if(failure==23)GLAFKData::GetInstance().reward.dwMinLevel=101;
        if(failure==24)GLAFKData::GetInstance().reward.dwMaxLevel=99;
        Require(test.actor.FrameMoveOfflineAfk(test.session,test.owner,2000)==AFK_STOPPED,
            "Death/map/zone/eligibility/action/server changes stop immediately");
        Require(test.actor.rewards==0 && test.actor.roundCalls==0 && test.actor.cancelCalls==1 && test.session.SnapshotReady(),
            "Rules failure cancels before any new reward or snapshot");
    }
    Fixture market;GLAFKData::GetInstance().reward.bMarket=true;market.actor.m_sPMarket.open=true;market.Begin();
    Require(market.field.map.bPeaceZone && !market.field.map.bBotCardEnable && market.session.phase==AFK_RUNNING,
        "Canonical market/peace AFK is allowed without Bot card permission");
    for(unsigned int flag=0;flag<23;++flag)
    {
        Fixture test;test.Begin();
        bool* flags[]={&test.field.map.bInstantMap,&test.field.map.bBattleZone,&test.field.map.bCDMZone,
            &test.field.map.bClubBattleZone,&test.field.map.bFreePK,&test.field.map.bPKZone,&test.field.map.bPKMap,
            &test.field.map.bPVPTyrannyZone,&test.field.map.bPVPSchoolWarsZone,&test.field.map.bPVPCaptureTheFlagZone,
            &test.field.map.bPVPEmperiumZone,&test.land.instant,&test.land.freePK,&test.land.clubBattle,
            &test.land.m_bGuidBattleMap,&test.land.m_bGuidBattleMapHall,&test.land.m_bClubDeathMatchMap,
            &test.land.m_bPVPFreePKMap,&test.land.m_bPVPTyrannyMap,&test.land.m_bPVPSchoolWarsMap,
            &test.land.m_bPVPCaptureTheFlagMap,&test.land.m_bPVPEmperiumMap};
        if(flag<22)*flags[flag]=true;else test.field.mapAvailable=false;
        Require(test.actor.FrameMoveOfflineAfk(test.session,test.owner,2000)==AFK_STOPPED &&
            test.session.reason==AFK_STOP_MAP && test.actor.roundCalls==0,"Every unsupported map flag blocks human offline AFK");
    }
    const float durations[]={0.0f,-1.0f,InvalidFloat(0x7fc00000),InvalidFloat(0x7f800000)};
    for(unsigned int i=0;i<sizeof(durations)/sizeof(durations[0]);++i)
    {
        Fixture test;GLAFKData::GetInstance().reward.fTime=durations[i];
        Require(test.actor.BeginOfflineAfk(test.session,test.owner,0)==AFK_STOPPED &&
            test.actor.startCalls==0 && test.actor.roundCalls==0,"Invalid duration cannot create a zero-time reward loop");
        Fixture running;running.Begin();running.actor.SeedAfk(true,durations[i]);
        if(i==0)Require(running.actor.FrameMoveOfflineAfk(running.session,running.owner,2000)==AFK_DUE,"Zero authoritative remaining time is due");
        else Require(running.actor.FrameMoveOfflineAfk(running.session,running.owner,2000)==AFK_STOPPED,
            "Invalid remaining timer is cancelled, never used for a reward");
    }
}
static void TestManyRoundsAndBoundaries()
{
    Fixture test;test.Begin();
    for(DWORD round=1;round<=500;++round)
    {
        test.actor.SeedAfk(true,0);const DWORD now=round*1000;
        Require(test.actor.RunOfflineAfkRound(test.session,test.owner,round,now)==AFK_REARM_PENDING,
            "Every complete round requires a canonical success result");
        Require(test.actor.rewards==round && test.actor.roundCalls==round && test.actor.quotaReserves==round,
            "Canonical reward and quota counts remain exactly one per round");
        Require(test.actor.FrameMoveOfflineAfk(test.session,test.owner,now+99)==AFK_REARM_PENDING,
            "Success does not immediately busy-rearm");
        Require(test.actor.FrameMoveOfflineAfk(test.session,test.owner,now+100)==AFK_RUNNING &&
            test.session.round==round+1,"Each accepted rearm advances its exact round token once");
        Require(test.actor.RunOfflineAfkRound(test.session,test.owner,round,now+101)==AFK_RUNNING &&
            test.actor.rewards==round,"Replayed prior token remains inert over repeated rounds");
    }
    Fixture wrap;wrap.Begin();wrap.actor.SeedAfk(true,0);
    Require(wrap.actor.RunOfflineAfkRound(wrap.session,wrap.owner,1,0xfffffff0UL)==AFK_REARM_PENDING,"Round completion supports DWORD tick wrap");
    Require(wrap.actor.FrameMoveOfflineAfk(wrap.session,wrap.owner,83)==AFK_REARM_PENDING &&
        wrap.actor.FrameMoveOfflineAfk(wrap.session,wrap.owner,84)==AFK_RUNNING,"Rearm deadline is wrap-safe");
    Fixture exhausted;exhausted.Begin();exhausted.session.round=AFK_MAX_ROUND;exhausted.actor.SeedAfk(true,0);
    Require(exhausted.actor.RunOfflineAfkRound(exhausted.session,exhausted.owner,AFK_MAX_ROUND,2000)==AFK_REARM_PENDING,
        "Last valid round may finish canonically");
    Require(exhausted.actor.FrameMoveOfflineAfk(exhausted.session,exhausted.owner,2100)==AFK_STOPPED &&
        exhausted.session.reason==AFK_STOP_SEQUENCE && exhausted.actor.startCalls==1,"Round sequence never wraps/reuses a callback token");
}
int main()
{
    Require(sizeof(AfkId)==4 && sizeof(DWORD)==4,"Controller IDs/ticks remain Windows four-byte types");
    TestLifecycle();TestCanonicalFailures();TestStopFailureAndReentrancy();TestOwnership();TestRules();TestManyRoundsAndBoundaries();
    printf("Offline human AFK actual module: PASS (%lu checks), pointer=%u; canonical effects/SQL/rewards are mocked, no live game\n",
        checks,static_cast<unsigned int>(sizeof(void*)));
    return 0;
}
