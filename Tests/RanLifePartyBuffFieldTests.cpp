// Production metadata + production party adapter; fake Field/native skill boundary.
#include <map>
#include <vector>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
typedef unsigned long DWORD;
typedef unsigned short WORD;
struct SNATIVEID
{
    DWORD dwID;SNATIVEID(DWORD id=0xffffffffUL):dwID(id){}
    bool operator==(const SNATIVEID& b)const{return dwID==b.dwID;}
    bool operator!=(const SNATIVEID& b)const{return !(*this==b);}
};
static SNATIVEID NATIVEID_NULL(){return SNATIVEID();}
#include "RanLifePartyBuffMetadataFixture.inc"
typedef GLSKILL* PGLSKILL;
static void StringCchCopyA(char* target,size_t length,const char* value)
{strncpy_s(target,length,value,_TRUNCATE);}
typedef long HRESULT;
const HRESULT S_OK=0,E_FAIL=-1;
#define SUCCEEDED(value) ((value)>=0)
const DWORD GAEAID_NULL=0xffffffffUL,PARTY_NULL=0xffffffffUL;
const WORD EMTARGET_NET=8,MAXPARTY=8;
const int GLAT_IDLE=0,GLAT_SKILL=1,GLAT_MOVE=2,GLAT_ATTACK=3,CROW_PC=0,CROW_MOB=1,TRUE=1;
const DWORD EM_GETVA_AFTER=1,EM_REQ_LOGOUT=2,EM_ACT_DIE=4;
static DWORD clockTick=1000;
static DWORD GetTickCount(){return clockTick;}
struct D3DXVECTOR3
{
    float x,y,z;D3DXVECTOR3(float a=0,float b=0,float c=0):x(a),y(b),z(c){}
    D3DXVECTOR3 operator-(const D3DXVECTOR3& b)const{return D3DXVECTOR3(x-b.x,y-b.y,z-b.z);}
};
static float D3DXVec3Length(const D3DXVECTOR3* value){return float(sqrt(value->x*value->x+value->y*value->y+value->z*value->z));}
struct STARID
{
    int crow;DWORD id;
    STARID(int type=CROW_PC,DWORD value=GAEAID_NULL):crow(type),id(value){}
    int GETCROW()const{return crow;}DWORD GETID()const{return id;}
};
struct STARGETID{int emCrow;DWORD dwID;STARGETID():emCrow(CROW_PC),dwID(GAEAID_NULL){}};
struct SSKILLACTEX
{
    STARGETID sID,sID_TAR;SNATIVEID idSKILL;WORD wSKILL_LVL;
    bool bRanLifeSupportProof;DWORD dwRanLifeSupportSourceChar,dwRanLifeSupportTargetChar;
    DWORD dwRanLifeSupportSourceGeneration,dwRanLifeSupportTargetGeneration;
    char szRanLifeSupportSourceLease[37],szRanLifeSupportTargetLease[37];
    SSKILLACTEX():wSKILL_LVL(0),bRanLifeSupportProof(false),dwRanLifeSupportSourceChar(0),
        dwRanLifeSupportTargetChar(0),dwRanLifeSupportSourceGeneration(0),dwRanLifeSupportTargetGeneration(0)
        {szRanLifeSupportSourceLease[0]=0;szRanLifeSupportTargetLease[0]=0;}
};
struct SSKILLACT
{
    STARGETID sID,sID_TAR;SNATIVEID sDamageSkill;int nVAR_HP,nVAR_MP,nVAR_SP,nGATHER_HP,nGATHER_MP,nGATHER_SP;
    bool bRanLifeSupportProof;DWORD dwRanLifeSupportSourceChar,dwRanLifeSupportTargetChar;
    DWORD dwRanLifeSupportSourceGeneration,dwRanLifeSupportTargetGeneration;WORD wRanLifeSupportRank;
    char szRanLifeSupportSourceLease[37],szRanLifeSupportTargetLease[37];
    SSKILLACT():nVAR_HP(0),nVAR_MP(0),nVAR_SP(0),nGATHER_HP(0),nGATHER_MP(0),nGATHER_SP(0),bRanLifeSupportProof(false),
        dwRanLifeSupportSourceChar(0),dwRanLifeSupportTargetChar(0),dwRanLifeSupportSourceGeneration(0),
        dwRanLifeSupportTargetGeneration(0),wRanLifeSupportRank(0){szRanLifeSupportSourceLease[0]=0;szRanLifeSupportTargetLease[0]=0;}
};
struct NET_MSG_GENERIC{DWORD dwSize;};
namespace GLMSG
{
    struct SNETPC_REQ_SKILL
    {
        NET_MSG_GENERIC nmg;SNATIVEID skill_id;D3DXVECTOR3 vTARPOS;
        float fSum_TarRange,fAttVelo,fAttVeloItem;WORD wBodyRadius,wAttRange,wSkillRangeApply,wSkillRangeTar,wTARGET_NUM;
        STARID sTARGET_IDS[EMTARGET_NET];
        SNETPC_REQ_SKILL():fSum_TarRange(0),fAttVelo(0),fAttVeloItem(0),wBodyRadius(0),wAttRange(0),
            wSkillRangeApply(0),wSkillRangeTar(0),wTARGET_NUM(0){nmg.dwSize=sizeof(*this);}
        bool ADDTARGET(int type,DWORD id)
        {if(wTARGET_NUM==EMTARGET_NET)return false;sTARGET_IDS[wTARGET_NUM++]=STARID(type,id);nmg.dwSize=sizeof(*this)-sizeof(STARID)*(EMTARGET_NET-wTARGET_NUM);return true;}
    };
}
struct SCHARSKILL
{
    SNATIVEID sNativeID;WORD wLevel;SCHARSKILL(SNATIVEID id=SNATIVEID(),WORD rank=0):sNativeID(id),wLevel(rank){}
};
typedef std::map<DWORD,SCHARSKILL> SKILL_MAP;
typedef SKILL_MAP::iterator SKILL_MAP_ITER;
enum EMSKILLCHECK{EMSKILL_OK,EMSKILL_NOTSP,EMSKILL_NOTMP,EMSKILL_DELAYTIME};
struct GLSkillMan
{
    std::map<DWORD,GLSKILL> skills;
    static GLSkillMan& GetInstance(){static GLSkillMan v;return v;}
    GLSKILL* GetData(SNATIVEID id){std::map<DWORD,GLSKILL>::iterator i=skills.find(id.dwID);return i==skills.end()?NULL:&i->second;}
};
class GLChar;
struct GLPARTY_FIELD
{
    DWORD m_dwPARTYID;std::vector<std::pair<DWORD,int> > m_cMEMBER;
    GLPARTY_FIELD():m_dwPARTYID(42){}
    bool ISMEMBER(DWORD gaea){for(size_t i=0;i<m_cMEMBER.size();++i)if(m_cMEMBER[i].first==gaea)return true;return false;}
};
struct GLLandMan
{
    bool wall;GLLandMan():wall(false){}
    bool IsLayerSimpleCollision(const D3DXVECTOR3&,const D3DXVECTOR3&){return wall;}
};
class GLGaeaServer;
class GLChar
{
public:
    typedef SKILL_MAP::iterator SKILL_MAP_ITER;
    DWORD m_dwCharID,m_dwGaeaID,user,party,state,hp,maxHP,generation;
    SNATIVEID m_sMapID;GLGaeaServer* m_pGLGaeaServer;GLLandMan* m_pLandMan;
    bool persistent,enabled,validBody,afk,m_bPassenger,m_bVehicle,supply,held,branchAllowed,m_bSTATE_STUN,spi,moveAccepted,offenseAllowed,quarantined,commerce,rejectCast,refillDue;
    int action,casts,resourceCharges,moves,combatStops;EMSKILLCHECK ready;
    char lease[37];D3DXVECTOR3 position;STARGETID locked;
    struct Trade{bool active;Trade():active(false){}bool Valid(){return active;}}m_sTrade;
    struct Market{bool open;Market():open(false){}bool IsOpen(){return open;}}m_sPMarket;
    struct Confront{bool active;Confront():active(false){}bool IsCONFRONTING(){return active;}}m_sCONFTING;
    struct Move{bool active;Move():active(false){}bool PathIsActive(){return active;}}m_actorMove;
    SKILL_MAP m_ExpSkills;std::map<DWORD,WORD> buffs;GLMSG::SNETPC_REQ_SKILL lastRequest;
    explicit GLChar(DWORD id=20050,DWORD gaea=50):m_dwCharID(id),m_dwGaeaID(gaea),user(id),party(42),
        state(EM_GETVA_AFTER),hp(100),maxHP(100),generation(1),m_sMapID(27),m_pGLGaeaServer(NULL),m_pLandMan(NULL),
        persistent(true),enabled(true),validBody(true),afk(false),m_bPassenger(false),m_bVehicle(false),
        supply(false),held(false),branchAllowed(true),m_bSTATE_STUN(false),spi(true),moveAccepted(true),offenseAllowed(true),quarantined(false),commerce(false),rejectCast(false),refillDue(false),action(GLAT_IDLE),casts(0),resourceCharges(0),moves(0),combatStops(0),ready(EMSKILL_OK)
    {strcpy_s(lease,"12345678-1234-1234-1234-123456789012");}
    DWORD GetRanLifeUserNum()const{return m_dwCharID;}
    DWORD GetUserID(){return user;}
    GLGaeaServer* GetRanLifeFieldServer()const{return m_pGLGaeaServer;}
    const char* GetRanLifeLeaseToken()const{return lease;}
    bool IsRanLifePersistent()const{return persistent;}
    DWORD GetPartyID()const{return party;}
    bool IsSTATE(DWORD flag)const{return (state&flag)!=0;}
    bool IsACTION(int value)const{return action==value;}
    DWORD GetNowHP()const{return hp;}
    DWORD GetMaxHP()const{return maxHP;}
    bool IsValidBody()const{return validBody;}
    bool IsServerAFK()const{return afk;}
    bool VALID_HOLD_ITEM()const{return held;}
    bool CanRunRanLifeHunt()const{return enabled && !supply && offenseAllowed;}
    bool StopRanLifeMove(){m_actorMove.active=false;action=GLAT_IDLE;return true;}
    bool BeginRanLifeMove(const D3DXVECTOR3&,int){if(!moveAccepted)return false;++moves;m_actorMove.active=true;action=GLAT_MOVE;return true;}
    bool StopRanLifeCombat();
    bool CanUseRanLifeSelfBuff(SNATIVEID id);
    const D3DXVECTOR3& GetPosition()const{return position;}
    const STARGETID& GetTargetID()const{return locked;}
    bool IsReActionable(GLChar*,bool){return true;}
    bool IsRanLifeSupportTargetInRange(const GLSKILL* skill,WORD,GLChar* target,WORD,const D3DXVECTOR3& center)const
    {
        const D3DXVECTOR3 difference=target->position-(skill->m_sBASIC.emIMPACT_REALM==REALM_ZONE?center:position);
        return difference.x*difference.x+difference.y*difference.y+difference.z*difference.z<=10000.0f;
    }
    bool ISHAVE_BUFF(SNATIVEID id,WORD level)
    {std::map<DWORD,WORD>::iterator i=buffs.find(id.dwID);return i!=buffs.end() && i->second>=WORD(level-1);}
    SCHARSKILL* GETLEARNED_SKILL(SNATIVEID id){SKILL_MAP_ITER i=m_ExpSkills.find(id.dwID);return i==m_ExpSkills.end()?NULL:&i->second;}
    EMSKILLCHECK CHECHSKILL(SNATIVEID,int,bool){return ready;}
    float GETSUM_TARRANGE()const{return 0;}WORD GETBODYRADIUS()const{return 3;}
    WORD GETATTACKRANGE()const{return 10;}WORD GETSKILLRANGE_APPLY(const GLSKILL&,WORD)const{return 100;}
    WORD GETSKILLRANGE_TAR(const GLSKILL&)const{return 100;}float GETATTVELO()const{return 1;}float GETATT_ITEM()const{return 1;}
    HRESULT MsgReqSkill(NET_MSG_GENERIC* raw);
};
class GLGaeaServer
{
public:
    GLLandMan land,otherLand;GLPARTY_FIELD party;std::map<DWORD,GLChar*> actors;bool stopping,m_bEmptyMsg;
    GLGaeaServer():stopping(false),m_bEmptyMsg(false){}
    void Add(GLChar& actor)
    {actors[actor.m_dwGaeaID]=&actor;actor.m_pGLGaeaServer=this;actor.m_pLandMan=&land;party.m_cMEMBER.push_back(std::make_pair(actor.m_dwGaeaID,0));}
    GLChar* GetChar(DWORD gaea){std::map<DWORD,GLChar*>::iterator i=actors.find(gaea);return i==actors.end()?NULL:i->second;}
    GLChar* GetCharID(DWORD id){for(std::map<DWORD,GLChar*>::iterator i=actors.begin();i!=actors.end();++i)if(i->second->m_dwCharID==id)return i->second;return NULL;}
    GLLandMan* GetByMapID(SNATIVEID id){return id.dwID==27?&land:&otherLand;}
    bool IsRanLifeHuntEnabled(DWORD id){GLChar* actor=GetCharID(id);return actor && actor->enabled;}
    bool IsReserveServerStop()const{return stopping;}
    GLPARTY_FIELD* GetParty(DWORD id){return id==party.m_dwPARTYID?&party:NULL;}
    void StopRanLifeHunt(DWORD){}
};
namespace RanLife
{
    enum TownRole{TOWN_HUNTER,TOWN_AFK,TOWN_SHOP};
    inline TownRole GetTownRole(const GLChar& actor){return actor.m_dwCharID<20050?TOWN_AFK:TOWN_HUNTER;}
    inline bool IsHunterSupplyBusy(const GLChar& actor){return actor.supply;}
    inline bool HunterSupplyRefillDue(GLChar& actor,DWORD){return actor.refillDue;}
    inline bool IsCommerceBusy(const GLChar& actor){return actor.commerce;}
    inline bool HunterSkillBranchAllowed(const GLChar& actor,const GLSKILL*){return actor.branchAllowed;}
    enum HunterBuildBranch{HUNTER_BUILD_POW=1,HUNTER_BUILD_SPI=3};
    inline HunterBuildBranch HunterBuildBranchFor(const GLChar& actor){return actor.spi?HUNTER_BUILD_SPI:HUNTER_BUILD_POW;}
    inline DWORD HunterFieldStateGeneration(const GLChar& actor){return actor.persistent?actor.generation:0;}
    inline bool HasHunterFieldStateBinding(const GLChar& actor){return HunterFieldStateGeneration(actor)!=0;}
    inline bool IsHunterPotionRecoveryUncertain(const GLChar& actor){return actor.quarantined;}
    inline bool PreferSkill(DWORD candidate,DWORD selected,DWORD cursor,bool found)
    {if(!found)return true;const bool after=candidate>cursor,other=selected>cursor;return after!=other?after:candidate<selected;}
}
#include "RanLifePartyBuffAdapterUnderTest.inc"
bool GLChar::StopRanLifeCombat(){++combatStops;RanLife::CancelHunterPartyBuff(*this);return StopRanLifeMove();}
bool GLChar::CanUseRanLifeSelfBuff(SNATIVEID id)
{
    const SCHARSKILL* learned=GETLEARNED_SKILL(id);
    return enabled && persistent && branchAllowed && learned &&
        RanLife::IsSupportedSelfBuff(GLSkillMan::GetInstance().GetData(id),learned->wLevel);
}
HRESULT GLChar::MsgReqSkill(NET_MSG_GENERIC* raw)
{
    GLMSG::SNETPC_REQ_SKILL& request=*(GLMSG::SNETPC_REQ_SKILL*)raw;
    if(!RanLife::IsHunterPartyBuffRequest(*m_pGLGaeaServer,*this,request))return E_FAIL;
    if(rejectCast)return E_FAIL;
    lastRequest=request;++casts;++resourceCharges;action=GLAT_SKILL;locked.emCrow=CROW_PC;
    locked.dwID=request.sTARGET_IDS[0].GETID();return S_OK;
}
static unsigned long checks=0;
#define CHECK(value) do{++checks;if(!(value)){printf("FAIL line %d: %s\n",__LINE__,#value);exit(1);}}while(0)
static void Reset()
{
    for(unsigned i=0;i<450;++i)RanLife::PartyBuffDetail::states[i]=RanLife::PartyBuffDetail::Runtime();
    GLSkillMan::GetInstance().skills.clear();clockTick=1000;
}
static GLSKILL& Buff(GLChar& caster,DWORD id=77,WORD rank=2)
{
    GLSKILL& skill=GLSkillMan::GetInstance().skills[id];memset(&skill,0,sizeof(skill));
    skill.m_sBASIC.sNATIVEID=SNATIVEID(id);skill.m_sBASIC.dwMAXLEVEL=SKILL::MAX_LEVEL;
    skill.m_sBASIC.emROLE=SKILL::EMROLE_NORMAL;skill.m_sBASIC.emACTION=SKILL::EMACTION_BUFF;
    skill.m_sBASIC.emIMPACT_SIDE=SIDE_OUR;skill.m_sBASIC.emIMPACT_TAR=TAR_SELF;
    skill.m_sBASIC.emIMPACT_REALM=REALM_ZONE;skill.m_sAPPLY.emBASIC_TYPE=SKILL::EMFOR_DEFENSE;
    skill.m_sLEARN.sLVL_STEP[0].dwLEVEL=127;
    for(WORD i=0;i<SKILL::MAX_LEVEL;++i){skill.m_sAPPLY.sDATA_LVL[i].fLIFE=60;
        skill.m_sAPPLY.sDATA_LVL[i].fBASIC_VAR=10;skill.m_sAPPLY.sDATA_LVL[i].wTARNUM=EMTARGET_NET;skill.m_sAPPLY.sDATA_LVL[i].wAPPLYNUM=1;}
    caster.m_ExpSkills[id]=SCHARSKILL(SNATIVEID(id),rank);return skill;
}
static void TestImmutableDelayedOrigin()
{
    Reset();GLGaeaServer field;GLChar caster,member(20051,51);field.Add(caster);field.Add(member);Buff(caster);
    CHECK(RanLife::TryHunterPartyBuff(field,caster,clockTick));caster.action=GLAT_IDLE;
    SSKILLACTEX proof;proof.sID.dwID=caster.m_dwGaeaID;proof.sID_TAR.dwID=member.m_dwGaeaID;
    proof.idSKILL=SNATIVEID(77);proof.wSKILL_LVL=2;
    RanLife::CaptureHunterPartyBuffEffect(field,field.land,proof);
    CHECK(proof.bRanLifeSupportProof && proof.dwRanLifeSupportSourceChar==caster.m_dwCharID &&
        proof.dwRanLifeSupportTargetChar==member.m_dwCharID);
    CHECK(RanLife::VerifyHunterPartyBuffEffect(field,field.land,proof));
    field.actors.erase(caster.m_dwGaeaID);CHECK(!RanLife::VerifyHunterPartyBuffEffect(field,field.land,proof));
    GLChar human(1,caster.m_dwGaeaID);human.persistent=false;field.Add(human);
    CHECK(!RanLife::VerifyHunterPartyBuffEffect(field,field.land,proof));
    field.actors[caster.m_dwGaeaID]=&caster;
    caster.lease[0]='9';CHECK(!RanLife::VerifyHunterPartyBuffEffect(field,field.land,proof));caster.lease[0]='1';
    CHECK(RanLife::VerifyHunterPartyBuffEffect(field,field.land,proof));
    GLChar replacement(20052,member.m_dwGaeaID);field.Add(replacement);
    CHECK(!RanLife::VerifyHunterPartyBuffEffect(field,field.land,proof));
    field.actors[member.m_dwGaeaID]=&member;member.lease[0]='9';
    CHECK(!RanLife::VerifyHunterPartyBuffEffect(field,field.land,proof));member.lease[0]='1';
    CHECK(RanLife::VerifyHunterPartyBuffEffect(field,field.land,proof));
    CHECK(!RanLife::VerifyHunterPartyBuffEffect(field,field.otherLand,proof));
    SSKILLACTEX wrongRank=proof;wrongRank.wSKILL_LVL=1;
    CHECK(!RanLife::VerifyHunterPartyBuffEffect(field,field.land,wrongRank));
    RanLife::CancelHunterPartyBuff(caster);CHECK(!RanLife::VerifyHunterPartyBuffEffect(field,field.land,proof));

    // Capture failures remain tagged rather than falling through to human rules.
    SSKILLACTEX invalidTarget=proof;invalidTarget.sID_TAR.dwID=human.m_dwGaeaID;
    field.actors[human.m_dwGaeaID]=&human;
    field.actors[caster.m_dwGaeaID]=&caster;
    invalidTarget.sID_TAR.dwID=999;
    RanLife::CaptureHunterPartyBuffEffect(field,field.land,invalidTarget);
    CHECK(invalidTarget.bRanLifeSupportProof && invalidTarget.dwRanLifeSupportTargetChar==0);
    CHECK(!RanLife::VerifyHunterPartyBuffEffect(field,field.land,invalidTarget));
    SSKILLACTEX humanEffect;humanEffect.sID.dwID=999;humanEffect.sID_TAR.dwID=member.m_dwGaeaID;
    humanEffect.idSKILL=SNATIVEID(77);field.actors[999]=&human;
    RanLife::CaptureHunterPartyBuffEffect(field,field.land,humanEffect);
    CHECK(!humanEffect.bRanLifeSupportProof && RanLife::VerifyHunterPartyBuffEffect(field,field.land,humanEffect));

    // Ordinary self buffs retain the existing native self eligibility path.
    GLSKILL& self=Buff(caster,78);self.m_sBASIC.emIMPACT_REALM=REALM_SELF;
    SSKILLACTEX selfEffect;selfEffect.sID.dwID=caster.m_dwGaeaID;selfEffect.sID_TAR.dwID=caster.m_dwGaeaID;
    selfEffect.idSKILL=SNATIVEID(78);selfEffect.wSKILL_LVL=2;
    RanLife::CaptureHunterPartyBuffEffect(field,field.land,selfEffect);
    CHECK(selfEffect.bRanLifeSupportProof && RanLife::VerifyHunterPartyBuffEffect(field,field.land,selfEffect));
    caster.branchAllowed=false;CHECK(!RanLife::VerifyHunterPartyBuffEffect(field,field.land,selfEffect));
}
static void TestOnlyPartyAIAndLifecycle()
{
    Reset();GLGaeaServer field;GLChar caster,member(20051,51),human(1,52),far(20052,53),dead(20053,54);
    field.Add(caster);field.Add(member);field.Add(human);field.Add(far);field.Add(dead);
    human.persistent=false;far.position.x=500;dead.hp=0;Buff(caster);
    CHECK(RanLife::TryHunterPartyBuff(field,caster,clockTick));
    CHECK(caster.casts==1 && caster.resourceCharges==1 && caster.lastRequest.wTARGET_NUM==2);
    CHECK(caster.lastRequest.nmg.dwSize==sizeof(caster.lastRequest));
    CHECK(caster.lastRequest.sTARGET_IDS[0].GETID()==caster.m_dwGaeaID);
    CHECK(caster.lastRequest.sTARGET_IDS[1].GETID()==member.m_dwGaeaID);
    CHECK(RanLife::IsHunterPartyBuffCast(field,caster,SNATIVEID(77),2,caster.lastRequest.sTARGET_IDS));
    CHECK(RanLife::IsHunterPartyBuffTarget(field,caster,SNATIVEID(77),member));
    CHECK(!RanLife::IsHunterPartyBuffTarget(field,caster,SNATIVEID(77),human));
    CHECK(!RanLife::IsHunterPartyBuffEffect(field,caster,SNATIVEID(77),1,member));
    caster.action=GLAT_IDLE;
    CHECK(!RanLife::IsHunterPartyBuffCast(field,caster,SNATIVEID(77),2,caster.lastRequest.sTARGET_IDS));
    CHECK(RanLife::IsHunterPartyBuffEffect(field,caster,SNATIVEID(77),2,member));
    member.party=43;CHECK(!RanLife::IsHunterPartyBuffEffect(field,caster,SNATIVEID(77),2,member));member.party=42;
    member.position.x=500;CHECK(!RanLife::IsHunterPartyBuffEffect(field,caster,SNATIVEID(77),2,member));member.position.x=0;
    member.lease[0]='9';CHECK(!RanLife::IsHunterPartyBuffEffect(field,caster,SNATIVEID(77),2,member));member.lease[0]='1';
    member.m_sMapID=SNATIVEID(28);member.m_pLandMan=&field.otherLand;
    CHECK(!RanLife::IsHunterPartyBuffEffect(field,caster,SNATIVEID(77),2,member));member.m_sMapID=SNATIVEID(27);member.m_pLandMan=&field.land;
    field.land.wall=true;CHECK(!RanLife::IsHunterPartyBuffEffect(field,caster,SNATIVEID(77),2,member));field.land.wall=false;
    CHECK(RanLife::IsHunterPartyBuffEffect(field,caster,SNATIVEID(77),2,member));
    RanLife::CancelHunterPartyBuff(caster);CHECK(!RanLife::IsHunterPartyBuffEffect(field,caster,SNATIVEID(77),2,member));
}
static void TestStrongerAndForgery()
{
    Reset();GLGaeaServer field;GLChar caster,member(20051,51),stronger(20052,52);
    field.Add(caster);field.Add(member);field.Add(stronger);Buff(caster);
    caster.buffs[77]=4;stronger.buffs[77]=5;
    CHECK(RanLife::TryHunterPartyBuff(field,caster,clockTick));CHECK(caster.lastRequest.wTARGET_NUM==2);
    CHECK(!RanLife::IsHunterPartyBuffTarget(field,caster,SNATIVEID(77),caster));
    CHECK(!RanLife::IsHunterPartyBuffTarget(field,caster,SNATIVEID(77),stronger));
    GLMSG::SNETPC_REQ_SKILL forged=caster.lastRequest;forged.sTARGET_IDS[1]=STARID(CROW_PC,stronger.m_dwGaeaID);
    CHECK(!RanLife::IsHunterPartyBuffRequest(field,caster,forged));
    forged=caster.lastRequest;forged.skill_id=SNATIVEID(78);CHECK(!RanLife::IsHunterPartyBuffRequest(field,caster,forged));
    forged=caster.lastRequest;forged.vTARPOS.x=100;CHECK(!RanLife::IsHunterPartyBuffRequest(field,caster,forged));
    forged=caster.lastRequest;forged.nmg.dwSize=1;CHECK(!RanLife::IsHunterPartyBuffRequest(field,caster,forged));
    STARID duplicates[2]={STARID(CROW_PC,caster.m_dwGaeaID),STARID(CROW_PC,caster.m_dwGaeaID)};
    CHECK(!RanLife::IsHunterPartyBuffCast(field,caster,SNATIVEID(77),2,duplicates));
    member.buffs[77]=2;
    CHECK(!RanLife::IsHunterPartyBuffCast(field,caster,SNATIVEID(77),2,caster.lastRequest.sTARGET_IDS));
    CHECK(!RanLife::IsHunterPartyBuffEffect(field,caster,SNATIVEID(77),2,member));
}
static void TestRulesAndShapes()
{
    for(int deny=0;deny<8;++deny)
    {
        Reset();GLGaeaServer field;GLChar caster,member(20051,51);field.Add(caster);field.Add(member);GLSKILL& skill=Buff(caster);
        if(deny==0)caster.ready=EMSKILL_NOTMP;
        if(deny==1)caster.ready=EMSKILL_DELAYTIME;
        if(deny==2)caster.branchAllowed=false;
        if(deny==3)caster.persistent=false;
        if(deny==4)caster.supply=true;
        if(deny==5)skill.m_sBASIC.emIMPACT_SIDE=SIDE_ENEMY;
        if(deny==6)skill.m_sAPPLY.sDATA_LVL[2].fBASIC_VAR=-1;
        if(deny==7)caster.held=true;
        CHECK(!RanLife::TryHunterPartyBuff(field,caster,clockTick));CHECK(caster.casts==0 && caster.resourceCharges==0);
    }
    Reset();GLGaeaServer field;GLChar caster,member(20051,51);field.Add(caster);field.Add(member);GLSKILL& skill=Buff(caster);
    skill.m_sBASIC.emIMPACT_TAR=TAR_SPEC;skill.m_sBASIC.emIMPACT_REALM=REALM_SELF;
    caster.buffs[77]=2;caster.ready=EMSKILL_NOTSP;
    CHECK(RanLife::TryHunterPartyBuff(field,caster,clockTick));CHECK(caster.lastRequest.wTARGET_NUM==1);
    CHECK(caster.lastRequest.sTARGET_IDS[0].GETID()==member.m_dwGaeaID);
    CHECK(RanLife::IsHunterPartyBuffTarget(field,caster,SNATIVEID(77),member));
    clockTick+=15000;CHECK(!RanLife::IsHunterPartyBuffEffect(field,caster,SNATIVEID(77),2,member));
}
static GLSKILL& Heal(GLChar& caster,DWORD id=14U+(8U<<16),bool group=true)
{
    GLSKILL& skill=Buff(caster,id,8);
    skill.m_sBASIC.emACTION=SKILL::EMACTION_NORMAL;skill.m_sAPPLY.emBASIC_TYPE=SKILL::EMFOR_HP;
    skill.m_sBASIC.emIMPACT_TAR=group?TAR_SELF:TAR_SPEC;skill.m_sBASIC.emIMPACT_REALM=group?REALM_ZONE:REALM_SELF;
    skill.m_sBASIC.emIMPACT_SIDE=group?SIDE_OUR:SIDE_ANYBODY;
    if(!group)
    {
        skill.m_sAPPLY.sImpacts[0].emADDON=EMIMPACTA_VARHP;
        for(WORD rank=0;rank<SKILL::MAX_LEVEL;++rank)
        {skill.m_sAPPLY.sImpacts[0].fADDON_VAR[rank]=0.55f;skill.m_sAPPLY.sImpacts[0].fADDON_VAR2[rank]=1.0f;}
    }
    skill.m_sLEARN.sLVL_STEP[0].dwLEVEL=group?67:17;
    for(WORD rank=0;rank<SKILL::MAX_LEVEL;++rank)
    {skill.m_sAPPLY.sDATA_LVL[rank].fLIFE=group?0.0f:1.0f;skill.m_sAPPLY.sDATA_LVL[rank].fBASIC_VAR=group?1000.0f:260.0f;
     skill.m_sAPPLY.sDATA_LVL[rank].wAPPLYNUM=1;skill.m_sAPPLY.sDATA_LVL[rank].wTARNUM=group?9:1;}
    return skill;
}
static SSKILLACT HealProof(GLGaeaServer& field,GLChar& caster,GLChar& target,SNATIVEID id)
{
    SSKILLACT effect;effect.sID.dwID=caster.m_dwGaeaID;effect.sID_TAR.dwID=target.m_dwGaeaID;effect.sDamageSkill=id;effect.nVAR_HP=30;
    RanLife::CaptureHunterPartyHealEffect(field,field.land,effect);return effect;
}
static void TestNativeHealsAndProof()
{
    Reset();GLGaeaServer field;GLChar caster,member(20051,51),human(1,52),other(20052,53);
    field.Add(caster);field.Add(member);field.Add(human);field.Add(other);human.persistent=false;other.party=43;
    caster.hp=50;member.hp=20;human.hp=1;other.hp=1;caster.offenseAllowed=false;
    GLSKILL& skill=Heal(caster);CHECK(RanLife::IsHunterHealingSkill(&skill,8));
    CHECK(!RanLife::IsSupportedSelfBuff(&skill,8,true)); // Native instant heal was excluded by buff-only metadata.
    CHECK(RanLife::TryHunterPartySupport(field,caster,clockTick) && caster.casts==1 && caster.resourceCharges==1);
    CHECK(caster.lastRequest.wTARGET_NUM==2 && caster.lastRequest.sTARGET_IDS[1].GETID()==member.m_dwGaeaID);
    SSKILLACT effect=HealProof(field,caster,member,skill.m_sBASIC.sNATIVEID);
    CHECK(effect.bRanLifeSupportProof && effect.dwRanLifeSupportSourceGeneration==1 && effect.dwRanLifeSupportTargetGeneration==1);
    SSKILLACT denied=effect;denied.nVAR_HP=-1;CHECK(!RanLife::VerifyHunterPartyHealEffect(field,field.land,denied));
    denied=effect;denied.nVAR_MP=1;CHECK(!RanLife::VerifyHunterPartyHealEffect(field,field.land,denied));
    ++member.generation;CHECK(!RanLife::VerifyHunterPartyHealEffect(field,field.land,effect));--member.generation;
    member.party=43;CHECK(!RanLife::VerifyHunterPartyHealEffect(field,field.land,effect));member.party=42;
    member.lease[0]='9';CHECK(!RanLife::VerifyHunterPartyHealEffect(field,field.land,effect));member.lease[0]='1';
    CHECK(RanLife::VerifyHunterPartyHealEffect(field,field.land,effect));member.hp=50; // Mock the canonical native HP application.
    CHECK(!RanLife::VerifyHunterPartyHealEffect(field,field.land,effect)); // Native APPLYNUM1 cannot be replayed.
    SSKILLACT self=HealProof(field,caster,caster,skill.m_sBASIC.sNATIVEID);
    CHECK(RanLife::VerifyHunterPartyHealEffect(field,field.land,self));caster.hp=80;
    CHECK(!RanLife::IsHunterPartyBuffCast(field,caster,skill.m_sBASIC.sNATIVEID,caster.lastRequest.wTARGET_NUM,caster.lastRequest.sTARGET_IDS));
    SSKILLACT wrongTarget=HealProof(field,caster,human,skill.m_sBASIC.sNATIVEID);
    CHECK(wrongTarget.bRanLifeSupportProof && !RanLife::VerifyHunterPartyHealEffect(field,field.land,wrongTarget));
    SSKILLACT humanHeal;humanHeal.sID.dwID=human.m_dwGaeaID;humanHeal.sID_TAR.dwID=member.m_dwGaeaID;
    humanHeal.sDamageSkill=skill.m_sBASIC.sNATIVEID;humanHeal.nVAR_HP=20;
    RanLife::CaptureHunterPartyHealEffect(field,field.land,humanHeal);
    CHECK(!humanHeal.bRanLifeSupportProof && RanLife::VerifyHunterPartyHealEffect(field,field.land,humanHeal));
    Reset();GLGaeaServer targeted;GLChar triage,less(20051,51),most(20052,52);targeted.Add(triage);targeted.Add(less);targeted.Add(most);
    less.hp=60;most.hp=20;GLSKILL& single=Heal(triage,14U+(2U<<16),false);
    CHECK(RanLife::TryHunterPartyBuff(targeted,triage,clockTick));CHECK(triage.lastRequest.wTARGET_NUM==1 && triage.lastRequest.sTARGET_IDS[0].GETID()==most.m_dwGaeaID);
    SSKILLACT direct=HealProof(targeted,triage,most,single.m_sBASIC.sNATIVEID);
    CHECK(RanLife::VerifyHunterPartyHealEffect(targeted,targeted.land,direct));
    most.hp=most.maxHP;
    SSKILLACTEX nativeModifier;nativeModifier.sID.dwID=triage.m_dwGaeaID;nativeModifier.sID_TAR.dwID=most.m_dwGaeaID;
    nativeModifier.idSKILL=single.m_sBASIC.sNATIVEID;nativeModifier.wSKILL_LVL=8;
    RanLife::CaptureHunterPartyBuffEffect(targeted,targeted.land,nativeModifier);
    CHECK(RanLife::VerifyHunterPartyBuffEffect(targeted,targeted.land,nativeModifier));
    CHECK(!RanLife::VerifyHunterPartyBuffEffect(targeted,targeted.land,nativeModifier));
    single.m_sAPPLY.sImpacts[0].fADDON_VAR[8]=-0.1f;CHECK(!RanLife::IsHunterHealingSkill(&single,8));
    Reset();GLGaeaServer solo;GLChar own;solo.Add(own);own.party=PARTY_NULL;own.hp=20;
    GLSKILL& selfSkill=Heal(own,14,false);selfSkill.m_sBASIC.emIMPACT_SIDE=SIDE_OUR;selfSkill.m_sBASIC.emIMPACT_TAR=TAR_SELF;
    CHECK(RanLife::TryHunterPartySupport(solo,own,clockTick) && own.lastRequest.wTARGET_NUM==1 && own.lastRequest.sTARGET_IDS[0].GETID()==own.m_dwGaeaID);
    SSKILLACT alone=HealProof(solo,own,own,selfSkill.m_sBASIC.sNATIVEID);CHECK(RanLife::VerifyHunterPartyHealEffect(solo,solo.land,alone));
}
static void TestHealGatesAndFollow()
{
    for(int deny=0;deny<10;++deny)
    {
        Reset();GLGaeaServer field;GLChar actor,member(20051,51);field.Add(actor);field.Add(member);member.hp=20;GLSKILL& skill=Heal(actor);
        if(deny==0)actor.ready=EMSKILL_NOTMP;if(deny==1)actor.ready=EMSKILL_DELAYTIME;if(deny==2)actor.branchAllowed=false;
        if(deny==3)actor.generation=0;if(deny==4)actor.m_bSTATE_STUN=true;if(deny==5)field.m_bEmptyMsg=true;
        if(deny==6)skill.m_sAPPLY.sDATA_LVL[8].fBASIC_VAR=-100;if(deny==7)member.hp=100;
        if(deny==8)actor.quarantined=true;if(deny==9)member.quarantined=true;
        CHECK(!RanLife::TryHunterPartySupport(field,actor,clockTick) && !actor.casts && !actor.moves);
    }
    Reset();GLGaeaServer field;GLChar actor,member(20051,51);field.Add(actor);field.Add(member);member.hp=20;member.position.x=300;Heal(actor);
    CHECK(RanLife::TryHunterPartySupport(field,actor,clockTick) && actor.moves==1 && !actor.casts && actor.position.x==0);
    clockTick+=1000;CHECK(RanLife::TryHunterPartySupport(field,actor,clockTick) && actor.moves==1 && !actor.casts);
    actor.position.x=250;clockTick+=1000;
    CHECK(RanLife::TryHunterPartySupport(field,actor,clockTick) && actor.casts==1 && !actor.m_actorMove.active && actor.position.x==250);
    for(int deny=0;deny<4;++deny)
    {
        Reset();GLGaeaServer f;GLChar a,m(20051,51);f.Add(a);f.Add(m);m.hp=20;m.position.x=300;Heal(a);
        if(deny==0)a.spi=false;if(deny==1)a.moveAccepted=false;if(deny==2)m.position.x=700;if(deny==3)m.party=43;
        CHECK(!RanLife::TryHunterPartySupport(f,a,clockTick) && !a.moves && !a.casts);
    }
    Reset();GLGaeaServer expire;GLChar a,m(20051,51);expire.Add(a);expire.Add(m);m.hp=20;m.position.x=300;Heal(a);
    CHECK(RanLife::TryHunterPartySupport(expire,a,clockTick));clockTick+=10000;
    CHECK(!RanLife::TryHunterPartySupport(expire,a,clockTick) && !a.m_actorMove.active);
    Reset();GLGaeaServer finished;GLChar healer,healed(20051,51);finished.Add(healer);finished.Add(healed);healed.hp=20;healed.position.x=300;Heal(healer);
    CHECK(RanLife::TryHunterPartySupport(finished,healer,clockTick));healed.hp=100;clockTick+=1000;
    CHECK(!RanLife::TryHunterPartySupport(finished,healer,clockTick) && !healer.m_actorMove.active && !healer.casts);
}
int main()
{
    TestOnlyPartyAIAndLifecycle();TestStrongerAndForgery();TestRulesAndShapes();TestImmutableDelayedOrigin();
    TestNativeHealsAndProof();TestHealGatesAndFollow();
    printf("PASS actual party-buff adapter+metadata checks=%lu pointer-bytes=%u; fake Field/native skill/effect boundary\n",checks,unsigned(sizeof(void*)));
    return 0;
}
