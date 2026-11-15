#include <stdio.h>
#include <limits.h>
#include <string.h>
#include <vector>

typedef unsigned long DWORD;
typedef unsigned short WORD;
typedef int BOOL;
const DWORD EMSKILLCLASS_NSIZE = 60;
enum EMCHARINDEX { GLCI_BRAWLER_M=0, GLCI_SWORDSMAN_M=1, GLCI_ARCHER_W=2,
    GLCI_SHAMAN_W=3, GLCI_EXTREME_M=4, GLCI_EXTREME_W=5, GLCI_NUM_8CLASS=16 };
enum { MAX_SCHOOL=10 };
static DWORD CharIndexToClass(EMCHARINDEX index) { return 1UL << index; }
static EMCHARINDEX CharClassToIndex(DWORD charClass)
{
    for (DWORD index=0;index<GLCI_NUM_8CLASS;++index)
        if (charClass==(1UL<<index)) return EMCHARINDEX(index);
    return GLCI_NUM_8CLASS;
}
enum EMSTATS { EMPOW, EMSTR, EMSPI, EMDEX, EMINT, EMSTA, EMSIZE };
enum { EM_REQ_LOGOUT=1, GLAT_IDLE=0 };
enum GLITEM_ATT { ITEMATT_NOTHING=0,ITEMATT_SWORD=1,ITEMATT_BOW=7,ITEMATT_NOCARE=15 };
enum GLSKILL_ATT { SKILLATT_NOTHING=0,SKILLATT_SWORD=1,SKILLATT_BOW=8,SKILLATT_NOCARE=18 };
enum {SIDE_OUR=0,SIDE_ENEMY=1};
namespace SKILL {enum {EMROLE_NORMAL=0,EMROLE_PASSIVE=1};}
static bool CHECHSKILL_ITEM(GLSKILL_ATT skill,GLITEM_ATT item)
{
    switch(skill) {case SKILLATT_NOTHING:return item==ITEMATT_NOTHING;
    case SKILLATT_SWORD:return item==ITEMATT_SWORD; case SKILLATT_BOW:return item==ITEMATT_BOW;
    case SKILLATT_NOCARE:return item==ITEMATT_NOCARE;default:return false;}
}
struct SCHARSTATS
{
    WORD wPow,wStr,wSpi,wDex,wInt,wSta;
    SCHARSTATS() : wPow(0),wStr(0),wSpi(0),wDex(0),wInt(0),wSta(0) {}
    WORD& GET(EMSTATS stat)
    {
        switch(stat) { case EMPOW:return wPow; case EMSTR:return wStr; case EMSPI:return wSpi;
        case EMDEX:return wDex; case EMINT:return wInt; default:return wSta; }
    }
};
struct SNATIVEID { WORD wMainID,wSubID; SNATIVEID() : wMainID(0),wSubID(0) {} };
struct LearnStep { DWORD dwLEVEL; SCHARSTATS sSTATS; LearnStep() : dwLEVEL(1) {} };
struct GLSKILL
{
    struct Basic { DWORD dwMAXLEVEL; SNATIVEID sNATIVEID; int emROLE,emIMPACT_SIDE; GLSKILL_ATT emUSE_RITEM;
        Basic() : dwMAXLEVEL(9),emROLE(SKILL::EMROLE_NORMAL),emIMPACT_SIDE(SIDE_ENEMY),emUSE_RITEM(SKILLATT_BOW) {} } m_sBASIC;
    struct Learn { DWORD dwCLASS; LearnStep sLVL_STEP[9]; Learn() : dwCLASS(260) {} } m_sLEARN;
};
class GLSkillMan
{
public:
    enum { MAX_CLASSSKILL=80 };
    GLSKILL* skills[60][80];
    GLSkillMan() { memset(skills,0,sizeof(skills)); }
    static GLSkillMan& GetInstance() { static GLSkillMan value; return value; }
    GLSKILL* GetData(WORD main,WORD sub) { return skills[main][sub]; }
};
struct SCHARDATA2 { WORD m_wStatsPoint; SCHARDATA2() : m_wStatsPoint(3) {} };
namespace GLCONST_CHAR
{
    DWORD dwPowMax=500,dwDexMax=500,dwSpiMax=500;
    WORD wMAX_LEVEL=135,wMAX_EXTREME_LEVEL=135,wLVL_STATS_P=3,wLVL_2ndSTATS_P=4;
    SCHARDATA2 profiles[MAX_SCHOOL][GLCI_NUM_8CLASS];
    bool present[MAX_SCHOOL][GLCI_NUM_8CLASS];
    unsigned profileReads=0;
    BOOL VAID_CHAR_DATA2(WORD school,EMCHARINDEX index) {return present[school][index];}
    SCHARDATA2& GET_CHAR_DATA2(WORD school,EMCHARINDEX index)
    {++profileReads; return profiles[school][index];}
}
struct NET_MSG_GENERIC {};
namespace GLMSG { struct SNETPC_REQ_STATSUP : NET_MSG_GENERIC { SCHARSTATS sStats; }; }
struct Busy { bool value; Busy() : value(false) {} bool Valid() const {return value;}
    bool IsOpen() const {return value;} bool PathIsActive() const {return value;}
    bool IsCONFRONTING() const {return value;} };
class GLGaeaServer;
class GLChar
{
public:
    DWORD m_dwCharID,m_dwGaeaID,m_emClass,user;
    bool persistent,held,logout,idle;
    WORD m_wStatsPoint,m_wLevel,m_wSchool;
    EMCHARINDEX m_CHARINDEX;
    SCHARSTATS m_sStats;
    Busy m_sTrade,m_sPMarket,m_actorMove,m_sCONFTING;
    std::vector<DWORD> m_ExpSkills;
    GLGaeaServer* m_pGLGaeaServer;
    void* m_pLandMan;
    SNATIVEID m_sMapID;
    char lease[37];
    unsigned refunds,messages,updates;
    GLChar() : m_dwCharID(20050),m_dwGaeaID(1),m_emClass(4),user(20050),
        persistent(true),held(false),logout(false),idle(true),m_wStatsPoint(0),m_wLevel(135),m_wSchool(0),m_CHARINDEX(GLCI_ARCHER_W),
        m_pGLGaeaServer(NULL),m_pLandMan(this),refunds(0),messages(0),updates(0)
        {strcpy_s(lease,"12345678-1234-1234-1234-123456789012");}
    bool IsRanLifePersistent() const {return persistent;}
    DWORD GetRanLifeUserNum() const {return user;}
    const char* GetRanLifeLeaseToken() const {return lease;}
    GLGaeaServer* GetRanLifeFieldServer() const {return m_pGLGaeaServer;}
    bool VALID_HOLD_ITEM() const {return held;}
    bool IsSTATE(int) const {return logout;}
    bool IsACTION(int) const {return idle;}
    bool RESET_STATS(WORD count)
    {
        ++refunds;
        for (DWORD consumed=0;consumed<count;)
            for (int stat=0;stat<EMSIZE && consumed<count;++stat)
                if(m_sStats.GET((EMSTATS)stat))
                {--m_sStats.GET((EMSTATS)stat); ++m_wStatsPoint; ++consumed;}
        return true;
    }
    void MsgSendUpdateState() {++updates;}
    void MsgProcess(NET_MSG_GENERIC* request)
    {
        ++messages;
        GLMSG::SNETPC_REQ_STATSUP* stats=(GLMSG::SNETPC_REQ_STATSUP*)request;
        for(int stat=0;stat<EMSIZE;++stat)
        {m_sStats.GET((EMSTATS)stat)+=stats->sStats.GET((EMSTATS)stat); m_wStatsPoint-=stats->sStats.GET((EMSTATS)stat);}
    }
};
class GLGaeaServer
{
public:
    GLChar* actor;
    bool enabled,wrongChar,wrongGaea,wrongMap;
    GLGaeaServer() : actor(NULL),enabled(true),wrongChar(false),wrongGaea(false),wrongMap(false) {}
    static GLGaeaServer& GetInstance() {static GLGaeaServer field; return field;}
    GLChar* GetCharID(DWORD character) {return !wrongChar && actor && actor->m_dwCharID==character ? actor : NULL;}
    GLChar* GetChar(DWORD gaea) {return !wrongGaea && actor && actor->m_dwGaeaID==gaea ? actor : NULL;}
    void* GetByMapID(SNATIVEID) {return !wrongMap && actor ? actor->m_pLandMan : NULL;}
    bool IsRanLifeHuntEnabled(DWORD) {return enabled;}
};

#include "../Lib_Client/G-Logic/RanLife/RanLifeHunterBuildField.inl"

static unsigned checks=0;
static void Check(bool value,const char* label)
{++checks; if(!value){fprintf(stderr,"FAIL %s\n",label); throw label;}}
static void Skill(GLSKILL& skill,WORD main,WORD sub,WORD pow,WORD dex,WORD spi,DWORD level=127)
{
    skill.m_sBASIC.sNATIVEID.wMainID=main;skill.m_sBASIC.sNATIVEID.wSubID=sub;
    skill.m_sLEARN.sLVL_STEP[0].dwLEVEL=level;
    skill.m_sLEARN.sLVL_STEP[0].sSTATS.wPow=pow;
    skill.m_sLEARN.sLVL_STEP[0].sSTATS.wDex=dex;
    skill.m_sLEARN.sLVL_STEP[0].sSTATS.wSpi=spi;
    GLSkillMan::GetInstance().skills[main][sub]=&skill;
}
static EMSTATS Selected(const GLChar& actor)
{
    const RanLife::HunterBuildBranch b=RanLife::HunterBuildBranchFor(actor);
    return b==RanLife::HUNTER_BUILD_POW ? EMPOW : b==RanLife::HUNTER_BUILD_DEX ? EMDEX : EMSPI;
}
static void Bind(GLChar& actor)
{
    GLGaeaServer& field=GLGaeaServer::GetInstance();
    field.actor=&actor;field.enabled=true;field.wrongChar=field.wrongGaea=field.wrongMap=false;
    actor.m_pGLGaeaServer=&field;
}
static void FloorDenied(GLChar& actor,const char* label)
{
    const WORD free=actor.m_wStatsPoint;
    const DWORD spent=RanLife::HunterBuildDetail::Allocated(actor.m_sStats);
    const unsigned updates=actor.updates,refunds=actor.refunds,messages=actor.messages;
    Check(!RanLife::TryRepairHunterLevelStats(actor),label);
    Check(actor.m_wStatsPoint==free && RanLife::HunterBuildDetail::Allocated(actor.m_sStats)==spent &&
        actor.updates==updates && actor.refunds==refunds && actor.messages==messages,"floor refusal does not mutate or call native stat consumers");
}
static void TestLevelFloor()
{
    for(unsigned school=0;school<MAX_SCHOOL;++school)
    for(unsigned index=0;index<GLCI_NUM_8CLASS;++index)
    {GLCONST_CHAR::present[school][index]=true;GLCONST_CHAR::profiles[school][index].m_wStatsPoint=3;}
    GLChar actor;Bind(actor);actor.m_sStats.wDex=3;actor.m_ExpSkills.push_back(123);
    Check(RanLife::TryRepairHunterLevelStats(actor),"level135 missing native points repaired");
    Check(actor.m_wStatsPoint==402 && actor.m_sStats.wDex==3 && actor.updates==1,"only missing402 added to restore total405");
    Check(!actor.messages && !actor.refunds && actor.m_ExpSkills.size()==1 && actor.m_ExpSkills[0]==123,"no reset, skills, items or native point awards reconstructed");
    FloorDenied(actor,"repeated level135 repair is idempotent");
    GLChar reload;Bind(reload);reload.m_sStats=actor.m_sStats;reload.m_wStatsPoint=actor.m_wStatsPoint;
    reload.lease[0]='9';FloorDenied(reload,"new actor and lease retain floor without duplicate grant");
    Bind(actor);
    while(RanLife::TryAllocateHunterBuildStat(actor,false)) {}
    Check(RanLife::HunterBuildDetail::Allocated(actor.m_sStats)==405 && !actor.m_wStatsPoint,"repair uses canonical allocator with exact budget");
    FloorDenied(actor,"allocated repaired budget is not awarded again");
    GLChar already;Bind(already);already.m_sStats.wPow=405;
    FloorDenied(already,"already native-awarded total405 unchanged");
    already.m_sStats.wPow=500;already.m_wStatsPoint=7;
    FloorDenied(already,"extra or quest points above floor preserved");
    Check(already.m_sStats.wPow==500 && already.m_wStatsPoint==7,"existing extras never reduced");
    GLChar level;Bind(level);level.m_wLevel=134;level.m_sStats.wPow=3;
    Check(RanLife::TryRepairHunterLevelStats(level) && level.m_wStatsPoint==399,"native level134 floor402");
    ++level.m_wLevel;
    Check(RanLife::TryRepairHunterLevelStats(level) && level.m_wStatsPoint==402,"level increase repairs only new3 deficit");
    ++level.m_wStatsPoint;level.m_wStatsPoint+=2;
    FloorDenied(level,"native point award and extras never duplicated");
    level.m_wLevel=134;FloorDenied(level,"lower current level never removes larger budget");
    GLChar nativeIncrease;Bind(nativeIncrease);nativeIncrease.m_wLevel=134;nativeIncrease.m_wStatsPoint=402;
    ++nativeIncrease.m_wLevel;nativeIncrease.m_wStatsPoint+=3;
    FloorDenied(nativeIncrease,"normal native level increase already included");
    GLChar initial;Bind(initial);initial.m_wLevel=1;
    Check(RanLife::TryRepairHunterLevelStats(initial) && initial.m_wStatsPoint==3,"level1 uses native starter points only");
    FloorDenied(initial,"starter repair idempotent");
    initial.m_wSchool=9;GLCONST_CHAR::profiles[9][GLCI_ARCHER_W].m_wStatsPoint=7;
    Check(RanLife::TryRepairHunterLevelStats(initial) && initial.m_wStatsPoint==7,"actual school/class profile starter points used");
    GLChar extreme;Bind(extreme);extreme.m_CHARINDEX=GLCI_EXTREME_M;extreme.m_emClass=CharIndexToClass(extreme.m_CHARINDEX);
    extreme.m_sStats.wPow=3;
    Check(RanLife::TryRepairHunterLevelStats(extreme) && extreme.m_wStatsPoint==536,"Extreme native4 points per level rather than normal3");
    Check(extreme.m_sStats.wPow+extreme.m_wStatsPoint==539,"Extreme floor correct");
    extreme.m_CHARINDEX=GLCI_EXTREME_W;extreme.m_emClass=CharIndexToClass(extreme.m_CHARINDEX);
    FloorDenied(extreme,"female Extreme uses same native rate and no duplicate grant");
    GLChar blocked;Bind(blocked);
    blocked.persistent=false;FloorDenied(blocked,"human denied");blocked.persistent=true;
    for(DWORD user=20000;user<20050;++user)
    {blocked.user=blocked.m_dwCharID=user;FloorDenied(blocked,"shop and AFK identities denied");}
    blocked.user=blocked.m_dwCharID=20500;FloorDenied(blocked,"outside hunter identity denied");
    blocked.user=20050;blocked.m_dwCharID=20051;FloorDenied(blocked,"character-user mismatch denied");
    blocked.m_dwCharID=20050;blocked.m_sTrade.value=true;FloorDenied(blocked,"trade denied");blocked.m_sTrade.value=false;
    blocked.m_sPMarket.value=true;FloorDenied(blocked,"market denied");blocked.m_sPMarket.value=false;
    blocked.held=true;FloorDenied(blocked,"held item denied");blocked.held=false;
    blocked.logout=true;FloorDenied(blocked,"logout denied");blocked.logout=false;
    blocked.idle=false;FloorDenied(blocked,"attack and skill actions denied");blocked.idle=true;
    blocked.m_actorMove.value=true;FloorDenied(blocked,"navigation denied");blocked.m_actorMove.value=false;
    blocked.m_sCONFTING.value=true;FloorDenied(blocked,"confrontation denied");blocked.m_sCONFTING.value=false;
    blocked.m_pGLGaeaServer=NULL;FloorDenied(blocked,"wrong Field instance denied");Bind(blocked);
    GLGaeaServer::GetInstance().wrongChar=true;FloorDenied(blocked,"exact character registration required");Bind(blocked);
    GLGaeaServer::GetInstance().wrongGaea=true;FloorDenied(blocked,"exact Gaea registration required");Bind(blocked);
    GLGaeaServer::GetInstance().wrongMap=true;FloorDenied(blocked,"exact map registration required");Bind(blocked);
    GLGaeaServer::GetInstance().enabled=false;FloorDenied(blocked,"stopped hunter denied");Bind(blocked);
    blocked.m_pLandMan=NULL;FloorDenied(blocked,"missing land denied");blocked.m_pLandMan=&blocked;
    blocked.lease[0]=0;FloorDenied(blocked,"empty lease denied");strcpy_s(blocked.lease,"short");FloorDenied(blocked,"short lease denied");
    memset(blocked.lease,'x',sizeof(blocked.lease));FloorDenied(blocked,"unterminated lease denied without scanning beyond bound");
    strcpy_s(blocked.lease,"12345678-1234-1234-1234-123456789012");
    const unsigned profileReads=GLCONST_CHAR::profileReads;
    blocked.m_wSchool=MAX_SCHOOL;FloorDenied(blocked,"school bounds before profile accessor");blocked.m_wSchool=0;
    blocked.m_CHARINDEX=GLCI_NUM_8CLASS;FloorDenied(blocked,"class index bounds before profile accessor");blocked.m_CHARINDEX=GLCI_ARCHER_W;
    blocked.m_emClass=0;FloorDenied(blocked,"invalid class denied before native conversion");blocked.m_emClass=3;FloorDenied(blocked,"mixed class mask denied");
    blocked.m_emClass=CharIndexToClass(GLCI_SHAMAN_W);FloorDenied(blocked,"class index mismatch denied");blocked.m_emClass=CharIndexToClass(GLCI_ARCHER_W);
    GLCONST_CHAR::present[0][GLCI_ARCHER_W]=false;FloorDenied(blocked,"missing native profile denied");GLCONST_CHAR::present[0][GLCI_ARCHER_W]=true;
    Check(GLCONST_CHAR::profileReads==profileReads,"invalid profiles never dereferenced");
    blocked.m_wLevel=0;FloorDenied(blocked,"zero level denied");blocked.m_wLevel=136;FloorDenied(blocked,"over135 denied");blocked.m_wLevel=135;
    GLCONST_CHAR::wMAX_LEVEL=134;FloorDenied(blocked,"native normal level cap respected");GLCONST_CHAR::wMAX_LEVEL=135;
    blocked.m_CHARINDEX=GLCI_EXTREME_M;blocked.m_emClass=CharIndexToClass(GLCI_EXTREME_M);
    GLCONST_CHAR::wMAX_EXTREME_LEVEL=134;FloorDenied(blocked,"native Extreme level cap respected");GLCONST_CHAR::wMAX_EXTREME_LEVEL=135;
    blocked.m_CHARINDEX=GLCI_ARCHER_W;blocked.m_emClass=CharIndexToClass(GLCI_ARCHER_W);
    GLCONST_CHAR::wLVL_STATS_P=USHRT_MAX;FloorDenied(blocked,"large native rate cannot overflow WORD budget");GLCONST_CHAR::wLVL_STATS_P=3;
    GLCONST_CHAR::profiles[0][GLCI_ARCHER_W].m_wStatsPoint=USHRT_MAX;FloorDenied(blocked,"native floor at full reset sentinel denied");
    GLCONST_CHAR::profiles[0][GLCI_ARCHER_W].m_wStatsPoint=3;
    blocked.m_sStats.wPow=USHRT_MAX;FloorDenied(blocked,"current sentinel allocated value denied");
    blocked.m_sStats.wDex=USHRT_MAX;FloorDenied(blocked,"sum beyond WORD range denied");blocked.m_sStats=SCHARSTATS();
    blocked.m_wStatsPoint=USHRT_MAX;FloorDenied(blocked,"free sentinel denied");blocked.m_wStatsPoint=0;
    blocked.user=blocked.m_dwCharID=20499;
    Check(RanLife::TryRepairHunterLevelStats(blocked) && blocked.m_wStatsPoint==405,"last exact hunter identity included");
    GLCONST_CHAR::dwPowMax=GLCONST_CHAR::dwDexMax=GLCONST_CHAR::dwSpiMax=0;
    FloorDenied(blocked,"floor does not bypass native per-stat caps");
    Check(!RanLife::TryAllocateHunterBuildStat(blocked,false) && blocked.m_wStatsPoint==405,"restored free points still obey native allocator caps");
    GLCONST_CHAR::dwPowMax=GLCONST_CHAR::dwDexMax=GLCONST_CHAR::dwSpiMax=500;
}
int main()
{
    try
    {
        GLSKILL dex,pow,spi,spiStarter,common,balanced,tooHigh;
        Skill(dex,8,9,0,325,0); Skill(pow,9,9,305,0,0); Skill(spi,10,14,0,0,350);
        Skill(spiStarter,10,0,0,0,0,1); Skill(common,11,0,0,0,0,4);
        Skill(balanced,11,9,9,9,0,1); Skill(tooHigh,7,10,0,0,500,147);
        DWORD distribution[4]={0,0,0,0};
        for(DWORD user=20050;user<=20499;++user)
        {
            GLChar actor; actor.user=actor.m_dwCharID=user;
            const RanLife::HunterBuildBranch branch=RanLife::HunterBuildBranchFor(actor);
            ++distribution[branch];
            Check(branch==RanLife::HunterBuildBranchFor(actor),"stable across calls");
            Check(RanLife::HunterSkillBranchAllowed(actor,&pow)==(branch==RanLife::HUNTER_BUILD_POW),"one POW branch");
            Check(RanLife::HunterSkillBranchAllowed(actor,&dex)==(branch==RanLife::HUNTER_BUILD_DEX),"one DEX branch");
            Check(RanLife::HunterSkillBranchAllowed(actor,&spi)==(branch==RanLife::HUNTER_BUILD_SPI),"one SPI branch");
            Check(RanLife::HunterSkillBranchAllowed(actor,&spiStarter)==(branch==RanLife::HUNTER_BUILD_SPI),"zero-stat novice inherits native main");
            Check(RanLife::HunterSkillBranchAllowed(actor,&common),"common support allowed");
            Check(RanLife::HunterSkillBranchAllowed(actor,&balanced),"balanced common skill allowed");
        }
        Check(distribution[0]==0 && distribution[1]>100 && distribution[2]>100 && distribution[3]>100,"all supported branches distributed");
        GLChar actor; GLGaeaServer::GetInstance().actor=&actor;
        actor.m_pGLGaeaServer=&GLGaeaServer::GetInstance();
        Check(RanLife::HunterWeaponSupportTier(actor,ITEMATT_BOW)==128,"native level127 bow tier");
        Check(RanLife::HunterWeaponSupportTier(actor,ITEMATT_SWORD)==0,"price cannot make wrong-family weapon skill compatible");
        Check(RanLife::HunterWeaponSupportTier(actor,-1)==0 && RanLife::HunterWeaponSupportTier(actor,19)==0,"weapon enum bounds");
        actor.m_wStatsPoint=400;
        const EMSTATS selected=Selected(actor);
        while(RanLife::TryAllocateHunterBuildStat(actor,false)) {}
        Check(actor.m_sStats.GET(selected)==400 && !actor.m_wStatsPoint,"all genuine points to one branch");
        Check(actor.messages==400 && !actor.refunds,"canonical point consumer only");
        actor.m_wStatsPoint=1; GLCONST_CHAR::dwPowMax=GLCONST_CHAR::dwDexMax=GLCONST_CHAR::dwSpiMax=400;
        Check(!RanLife::TryAllocateHunterBuildStat(actor,false) && actor.m_wStatsPoint==1,"native stat caps checked before consumer");
        GLCONST_CHAR::dwPowMax=GLCONST_CHAR::dwDexMax=GLCONST_CHAR::dwSpiMax=500;
        actor.m_sStats=SCHARSTATS(); actor.m_sStats.GET(selected==EMPOW ? EMDEX : EMPOW)=90;
        actor.m_wStatsPoint=310; actor.m_ExpSkills.push_back(123); actor.m_ExpSkills.push_back(456);
        Check(RanLife::TryAllocateHunterBuildStat(actor,true),"explicit old-build stat refund");
        Check(actor.refunds==1 && actor.m_wStatsPoint==400 && actor.m_sStats.GET(selected)==0,"refund preserves exact real budget");
        Check(actor.m_ExpSkills.size()==2 && actor.m_ExpSkills[0]==123 && actor.m_ExpSkills[1]==456,"skills retained");
        Check(RanLife::TryAllocateHunterBuildStat(actor,true) && actor.refunds==1 && actor.m_wStatsPoint==399,"refund never repeats within actor generation");
        GLChar old; old.user=old.m_dwCharID=20051; ++old.m_dwGaeaID; GLGaeaServer::GetInstance().actor=&old;
        old.m_pGLGaeaServer=&GLGaeaServer::GetInstance();
        const EMSTATS oldSelected=Selected(old); const EMSTATS other=oldSelected==EMPOW ? EMDEX : EMPOW;
        old.m_sStats.GET(other)=20;old.m_wStatsPoint=3;
        Check(RanLife::TryAllocateHunterBuildStat(old,false) && old.m_sStats.GET(other)==20 && old.refunds==0,"no opt-in no refund");
        old.m_sTrade.value=true;
        Check(!RanLife::TryAllocateHunterBuildStat(old,true),"trade protected");old.m_sTrade.value=false;
        old.m_sPMarket.value=true;
        Check(!RanLife::TryAllocateHunterBuildStat(old,true),"shop protected");old.m_sPMarket.value=false;
        old.held=true;Check(!RanLife::TryAllocateHunterBuildStat(old,true),"cursor protected");old.held=false;
        old.logout=true;Check(!RanLife::TryAllocateHunterBuildStat(old,true),"logout protected");old.logout=false;
        old.idle=false;Check(!RanLife::TryAllocateHunterBuildStat(old,true),"combat protected");old.idle=true;
        old.m_actorMove.value=true;Check(!RanLife::TryAllocateHunterBuildStat(old,true),"movement protected");old.m_actorMove.value=false;
        GLGaeaServer::GetInstance().actor=&actor;
        Check(!RanLife::TryAllocateHunterBuildStat(old,true),"exact field ownership");
        GLGaeaServer::GetInstance().actor=&old;
        old.m_sStats=SCHARSTATS();old.m_sStats.wPow=USHRT_MAX;old.m_wStatsPoint=0;
        Check(!RanLife::TryAllocateHunterBuildStat(old,true) && !old.refunds,"full reset sentinel prohibited");
        old.m_sStats=SCHARSTATS();old.m_sStats.GET(other)=4;old.m_wStatsPoint=1;
        Check(RanLife::TryAllocateHunterBuildStat(old,true) && old.refunds==1,"refund first lease");
        old.m_sStats.GET(other)=4; old.lease[0]='9';
        Check(RanLife::TryAllocateHunterBuildStat(old,true) && old.refunds==2,"new lease recognized despite recycled pointer and Gaea ID");
        for(DWORD user=19999;user<=20501;++user)
        {
            old.user=old.m_dwCharID=user;old.persistent=false;
            Check(!RanLife::HunterSkillBranchAllowed(old,&pow),"real-player skill untouched");
            Check(!RanLife::TryAllocateHunterBuildStat(old,true),"real-player stats untouched");
            old.persistent=true;
            if(user<20050 || user>20499) Check(!RanLife::HunterSkillBranchAllowed(old,&common),"town/outside identities excluded");
        }
        GLSKILL shamanPow,shamanSpi;
        Skill(shamanPow,12,10,295,0,0);Skill(shamanSpi,13,12,0,0,385);
        shamanPow.m_sLEARN.dwCLASS=shamanSpi.m_sLEARN.dwCLASS=8;
        GLChar shaman;shaman.m_emClass=8;
        Check(RanLife::HunterBuildBranchFor(shaman)!=RanLife::HUNTER_BUILD_DEX,"unsupported class branch never selected");
        Check(!RanLife::HunterSkillBranchAllowed(shaman,&dex),"other-class skills denied");
        TestLevelFloor();
        printf("PASS %u checks: native-metadata branch selection, exact-budget stats adapter, optional native level-floor repair, identity/action/cap guards\n",checks);
        puts("Actual new Field helper compiled with fake native ports; no live DB, real reset, skill-save or game assertions.");
        return 0;
    }
    catch(...) {return 1;}
}
