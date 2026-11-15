#include <map>
#include <vector>
#include <math.h>
#include <limits.h>
#include <stddef.h>
typedef unsigned long DWORD;
struct SNATIVEID
{
    DWORD dwID;
    SNATIVEID(DWORD value=0xffffffffUL):dwID(value){}
    bool operator==(const SNATIVEID& other)const{return dwID==other.dwID;}
    bool operator!=(const SNATIVEID& other)const{return !(*this==other);}
};
inline SNATIVEID NATIVEID_NULL(){return SNATIVEID();}
#include "RanLifeSkillMetadataFixture.inc"
#include "../Lib_Client/G-Logic/BotAttackPolicy.h"
#include "../Lib_Client/G-Logic/RanLife/RanLifeHunt.h"
#include "../Lib_Client/G-Logic/RanLife/RanLifeAdmissionPolicy.h"
#include "RanLifeSkillItemEnums.inc"

typedef int BOOL;
typedef long HRESULT;
typedef long LONG;
const BOOL TRUE=1,FALSE=0;
const HRESULT S_OK=0,E_FAIL=-1;
#define SUCCEEDED(value) ((value)>=0)
const int GLAT_IDLE=0,GLAT_MOVE=1,GLAT_ATTACK=2,GLAT_SKILL=3,GLAT_SHOCK=4;
const DWORD EM_ACT_PEACEMODE=4;
const DWORD EM_GETVA_AFTER=8,EM_REQ_LOGOUT=16,EM_ACT_DIE=32,EM_ACT_WAITING=64;
const DWORD GAEAID_NULL=0xffffffffUL;
const int SKILL_SUMMON_MAX_CLIENT_NUM=4;
#include "RanLifeSkillNativeTargetCap.inc"
const WORD EMTARGET_NET=TEST_NATIVE_TARGET_CAP;
DWORD GetTickCount(){return 1000;}
enum EMSLOT { SLOT_RIGHT=0,SLOT_LEFT=1,SLOT_TSIZE=2 };
struct SITEM
{
    struct Basic { EMITEM_TYPE emItemType;Basic():emItemType(ITEM_SUIT){} }sBasicOp;
    struct Drug { BOOL bInstance;Drug():bInstance(FALSE){} }sDrugOp;
};
struct GLPrivateMarket
{bool open;GLPrivateMarket():open(false){}bool IsOpen(){return open;}};
namespace RanLife
{struct HuntDeployment {DWORD map;HuntDeployment():map(27){}};}
enum EMCROW {CROW_PC=0,CROW_MOB=1,CROW_NPC=2};
enum EMSKILLCHECK {EMSKILL_OK=0,EMSKILL_DELAYTIME=1,EMSKILL_NOTMP=2,EMSKILL_NOTSP=3,
    EMSKILL_NOTARROW=4,EMSKILL_NOTCHARM=5,EMSKILL_NOTBULLET=6};
struct D3DXVECTOR3
{
    float x,y,z;
    D3DXVECTOR3(float a=0,float b=0,float c=0):x(a),y(b),z(c){}
    D3DXVECTOR3 operator-(const D3DXVECTOR3& other)const{return D3DXVECTOR3(x-other.x,y-other.y,z-other.z);}
};
inline float D3DXVec3Length(const D3DXVECTOR3* value)
{return (float)sqrt(value->x*value->x+value->y*value->y+value->z*value->z);}
inline float D3DXToRadian(WORD degrees){return float(degrees)*0.01745329252f;}
inline float DXGetThetaYFromDirection(const D3DXVECTOR3& direction,const D3DXVECTOR3& origin)
{return float(atan2(direction.z,direction.x)-atan2(origin.z,origin.x));}
struct STARID
{
    EMCROW crow; DWORD id;
    STARID(EMCROW value=CROW_PC,DWORD target=0):crow(value),id(target){}
    EMCROW GETCROW()const{return crow;} DWORD GETID()const{return id;}
};
struct STARGETID
{
    EMCROW emCrow;DWORD dwID;D3DXVECTOR3 vPos;
    STARGETID(EMCROW value=CROW_PC,DWORD target=0):emCrow(value),dwID(target){}
};
struct NET_MSG_GENERIC {DWORD dwSize;};
namespace GLMSG
{
    struct SNETPC_REQ_SKILL
    {
        NET_MSG_GENERIC nmg;SNATIVEID skill_id;D3DXVECTOR3 vTARPOS;
        float fSum_TarRange,fAttVelo,fAttVeloItem;
        WORD wBodyRadius,wAttRange,wSkillRangeApply,wSkillRangeTar,wTARGET_NUM;
        STARID sTARGET_IDS[EMTARGET_NET];
        SNETPC_REQ_SKILL():fSum_TarRange(0),fAttVelo(0),fAttVeloItem(0),
            wBodyRadius(0),wAttRange(0),wSkillRangeApply(0),wSkillRangeTar(0),wTARGET_NUM(0)
        {nmg.dwSize=sizeof(*this);}
        bool ADDTARGET(EMCROW crow,DWORD target)
        {
            if(wTARGET_NUM==EMTARGET_NET)return false;
            sTARGET_IDS[wTARGET_NUM++]=STARID(crow,target);
            nmg.dwSize=sizeof(*this)-sizeof(STARID)*(EMTARGET_NET-wTARGET_NUM);
            return true;
        }
    };
    struct SNETPC_MOVESTATE_BRD {DWORD dwGaeaID,dwActState;};
}
typedef GLSKILL* PGLSKILL;
struct SCHARSKILL
{
    SNATIVEID sNativeID;WORD wLevel;
    SCHARSKILL(SNATIVEID id=SNATIVEID(),WORD level=0):sNativeID(id),wLevel(level){}
};
typedef std::map<DWORD,SCHARSKILL> SKILL_MAP;
typedef SKILL_MAP::iterator SKILL_MAP_ITER;
class GLSkillMan
{
public:
    std::map<DWORD,GLSKILL> data;
    static GLSkillMan& GetInstance(){static GLSkillMan value;return value;}
    PGLSKILL GetData(SNATIVEID id)
    {std::map<DWORD,GLSKILL>::iterator i=data.find(id.dwID);return i==data.end()?NULL:&i->second;}
};
struct GLCHARLOGIC
{
    std::map<DWORD,EMSKILLCHECK> ready;
    EMSKILLCHECK CHECHSKILL(SNATIVEID id,WORD,bool)
    {return ready.count(id.dwID)?ready[id.dwID]:EMSKILL_OK;}
};
struct Land;
struct Mob
{
    DWORD m_dwGlobID;Land* m_pLandMan;D3DXVECTOR3 position;bool valid;EMCROW type;
    Mob():m_dwGlobID(50),m_pLandMan(NULL),position(3,0,0),valid(true),type(CROW_MOB){}
    bool IsValidBody()const{return valid;}
    bool IsAction(int)const{return false;}
    EMCROW GetCrow()const{return type;}
    WORD GetBodyRadius()const{return 1;}
    const D3DXVECTOR3& GetPosition()const{return position;}
};
typedef Mob* PGLCROW;
typedef Mob GLACTOR;
struct Land
{
    Mob mob;bool peace,clubBattle,instant;
    bool m_bGuidBattleMap,m_bClubDeathMatchMap,m_bPVPFreePKMap,m_bPVPTyrannyMap,
        m_bPVPSchoolWarsMap,m_bPVPCaptureTheFlagMap,m_bPVPEmperiumMap;
    Land():peace(true),clubBattle(false),instant(false),m_bGuidBattleMap(false),
        m_bClubDeathMatchMap(false),m_bPVPFreePKMap(false),m_bPVPTyrannyMap(false),
        m_bPVPSchoolWarsMap(false),m_bPVPCaptureTheFlagMap(false),m_bPVPEmperiumMap(false)
    {mob.m_pLandMan=this;}
    bool IsPeaceZone()const{return peace;}
    bool IsClubBattleZone()const{return clubBattle;}
    bool IsInstantMap()const{return instant;}
    PGLCROW GetCrow(DWORD id){return id==mob.m_dwGlobID?&mob:NULL;}
};
struct GLChar;
struct Field
{
    GLChar* actor;bool deployed,allowHit,m_bEmptyMsg,correctChar,correctGaea,stopping;
    RanLife::HuntDeployment deployment;
    Field():actor(NULL),deployed(true),allowHit(true),m_bEmptyMsg(false),correctChar(true),correctGaea(true),stopping(false){}
    GLChar* GetCharID(DWORD){return correctChar?actor:NULL;}
    GLChar* GetChar(DWORD){return correctGaea?actor:NULL;}
    bool IsRanLifeHuntEnabled(DWORD){return deployed;}
    bool ValidateRanLifeHit(GLChar&,DWORD){return allowHit;}
    bool IsReserveServerStop()const{return stopping;}
    const RanLife::HuntDeployment* GetRanLifeDeployment(DWORD)const{return deployed?&deployment:NULL;}
};
struct Fact {SNATIVEID id;WORD rank;Fact(SNATIVEID value,WORD level):id(value),rank(level){}};
struct GLChar:GLCHARLOGIC
{
    DWORD m_dwCharID,m_dwGaeaID,m_dwActState,user;
    DWORD m_dwPetGUID,m_dwSummonGUID_FLD[SKILL_SUMMON_MAX_CLIENT_NUM],m_emClass;
    WORD m_wLevel,m_wSchool;SNATIVEID m_sMapID;SITEM* items[SLOT_TSIZE];
    bool m_bIsAFK,m_bSTATE_STUN,m_bPassenger,m_bVehicle;
    GLPrivateMarket m_sPMarket;
    struct Trade {bool active;Trade():active(false){}bool Valid()const{return active;}}m_sTrade;
    Field field;Field* m_pGLGaeaServer;Land land;Land* m_pLandMan;
    D3DXVECTOR3 m_vPos;SNATIVEID m_idACTIVESKILL;STARGETID m_TargetID;
    WORD m_wTARNUM;STARID m_sTARIDS[EMTARGET_NET];SKILL_MAP m_ExpSkills;
    struct Gauge {WORD wNow,wMax;Gauge():wNow(100),wMax(100){}}m_sHP;
    struct Move {bool active;Move():active(false){}bool PathIsActive()const{return active;}void Stop(){active=false;}}m_actorMove;
    bool persistent,valid,huntAllowed,tactical,tacticalMap,dead,longRange,rejectCast,rejectNormal,supplyReady,branchAllowed,nativeSkillGeometry;
    int role,action,attempts,normalAttempts,viewMessages;WORD baseAttackRange;
    std::vector<Fact> facts;std::map<DWORD,float> ranges;
    GLMSG::SNETPC_REQ_SKILL lastRequest;
    WORD requestedTargets,confirmedTargets,armedCount;SNATIVEID armedSkill;
    bool builderAllowed,armAllowed,confirmAllowed,mobArmed,boundarySupport,partySnapshot;
    unsigned builderCalls,armCalls,confirmCalls,cancelCalls,boundaryCalls;
    GLChar():m_dwCharID(20050),m_dwGaeaID(0),m_dwActState(EM_GETVA_AFTER),user(20050),
        m_dwPetGUID(GAEAID_NULL),m_emClass(4),m_wLevel(135),m_wSchool(0),m_sMapID(27),
        m_bIsAFK(false),m_bSTATE_STUN(false),m_bPassenger(false),m_bVehicle(false),
        m_pGLGaeaServer(&field),m_pLandMan(&land),m_wTARNUM(0),
        persistent(true),valid(true),huntAllowed(true),tactical(false),tacticalMap(false),
        dead(false),longRange(false),rejectCast(false),rejectNormal(false),supplyReady(true),branchAllowed(true),nativeSkillGeometry(false),role(0),
        action(GLAT_IDLE),attempts(0),normalAttempts(0),viewMessages(0),baseAttackRange(3),
        requestedTargets(1),confirmedTargets(0),armedCount(0),builderAllowed(true),armAllowed(true),confirmAllowed(true),mobArmed(false),boundarySupport(false),partySnapshot(false),
        builderCalls(0),armCalls(0),confirmCalls(0),cancelCalls(0),boundaryCalls(0)
    {static DWORD generation=1500;m_dwGaeaID=++generation;field.actor=this;
        for(int i=0;i<SLOT_TSIZE;++i)items[i]=NULL;
        for(int i=0;i<SKILL_SUMMON_MAX_CLIENT_NUM;++i)m_dwSummonGUID_FLD[i]=GAEAID_NULL;}
    bool IsRanLifePersistent()const{return persistent;}
    DWORD GetRanLifeUserNum()const{return user;}
    bool IsValidBody()const{return valid&&!dead&&m_sHP.wNow!=0;}
    bool IsServerAI()const{return huntAllowed;}
    const char* GetRanLifeHuntBlockReason();
    const char* GetRanLifeHuntBlockReasonOld();
    BOOL CanRunRanLifeHunt();
    EMSLOT GetCurRHand()const{return SLOT_RIGHT;}
    EMSLOT GetCurLHand()const{return SLOT_LEFT;}
    SITEM* GET_SLOT_ITEMDATA(EMSLOT slot){return items[slot];}
    bool CanRunRanLifeTactical(){return tactical&&IsValidBody();}
    bool IsRanLifeTacticalMap()const{return tacticalMap;}
    bool IsACTION(int value)const{return action==value;}
    bool IsSTATE(DWORD value)const{return (m_dwActState&value)!=0||(value==EM_ACT_DIE&&dead);}
    void ReSetSTATE(DWORD value){m_dwActState&=~value;}
    void SendMsgViewAround(NET_MSG_GENERIC*){++viewMessages;}
    SCHARSKILL* GETLEARNED_SKILL(SNATIVEID id)
    {SKILL_MAP_ITER i=m_ExpSkills.find(id.dwID);return i==m_ExpSkills.end()?NULL:&i->second;}
    bool ISHAVE_BUFF(SNATIVEID id,WORD oneBasedRank)
    {
        for(size_t i=0;i<facts.size();++i)
            if(facts[i].id==id&&oneBasedRank&&facts[i].rank>=oneBasedRank-1)return true;
        return false;
    }
    WORD GETBODYRADIUS()const{return 1;}
    WORD GETATTACKRANGE()const{return baseAttackRange;}
    float GETSUM_TARRANGE()const{return longRange?2.0f:0.0f;}
    float GETATTVELO()const{return 1.0f;}float GETATT_ITEM()const{return 0.0f;}
    WORD GETSKILLRANGE_APPLY(const GLSKILL& skill,WORD rank)const
    {return nativeSkillGeometry?skill.m_sAPPLY.sDATA_LVL[rank].wAPPLYRANGE:(WORD)ranges.find(skill.m_sBASIC.sNATIVEID.dwID)->second;}
    WORD GETSKILLRANGE_TAR(const GLSKILL& skill)const
    {return nativeSkillGeometry?skill.m_sBASIC.wTARRANGE:(WORD)ranges.find(skill.m_sBASIC.sNATIVEID.dwID)->second;}
    bool ISLONGRANGE_ARMS()const{return longRange;}
    const D3DXVECTOR3& GetPosition()const{return m_vPos;}
    bool IsSkillTargetInRange(const GLSKILL* skill,WORD rank,Mob* mob,WORD index,
        D3DXVECTOR3& origin,D3DXVECTOR3& angle,const D3DXVECTOR3& center)
    {
        if(nativeSkillGeometry)return TestNativeSkillTargetInRange(skill,rank,mob,index,origin,angle,center);
        // Canonical TAR_ZONE measures target-to-center, not caster-to-target.
        D3DXVECTOR3 distance=(skill->m_sBASIC.emIMPACT_TAR==TAR_ZONE?center:m_vPos)-mob->position;
        return D3DXVec3Length(&distance)<=ranges[skill->m_sBASIC.sNATIVEID.dwID];
    }
    HRESULT MsgReqSkill(NET_MSG_GENERIC* message)
    {
        ++attempts;lastRequest=*(GLMSG::SNETPC_REQ_SKILL*)message;
        const EMSKILLCHECK check=CHECHSKILL(lastRequest.skill_id,1,false);
        if(rejectCast||message->dwSize!=sizeof(lastRequest)||!lastRequest.wTARGET_NUM||lastRequest.wTARGET_NUM>EMTARGET_NET||
            (check!=EMSKILL_OK&&check!=EMSKILL_NOTSP))return E_FAIL;
        if(lastRequest.sTARGET_IDS[0].GETCROW()==CROW_PC&&
            (lastRequest.wTARGET_NUM!=1||lastRequest.sTARGET_IDS[0].GETID()!=m_dwGaeaID||!CanUseRanLifeSelfBuff(lastRequest.skill_id)))return E_FAIL;
        m_idACTIVESKILL=lastRequest.skill_id;
        m_TargetID=STARGETID(lastRequest.sTARGET_IDS[0].GETCROW(),lastRequest.sTARGET_IDS[0].GETID());
        m_TargetID.vPos=lastRequest.vTARPOS;
        const PGLSKILL nativeData=GLSkillMan::GetInstance().GetData(lastRequest.skill_id);
        const SCHARSKILL* learned=GETLEARNED_SKILL(lastRequest.skill_id);
        if(!nativeData || !learned)return E_FAIL;
        const WORD nativeLimit=nativeData->m_sAPPLY.sDATA_LVL[learned->wLevel].wTARNUM;
        m_wTARNUM=nativeLimit<lastRequest.wTARGET_NUM?nativeLimit:lastRequest.wTARGET_NUM;
        if(confirmedTargets && confirmedTargets<m_wTARNUM)m_wTARNUM=confirmedTargets;
        if(!m_wTARNUM)return E_FAIL;
        for(WORD i=0;i<m_wTARNUM;++i)m_sTARIDS[i]=lastRequest.sTARGET_IDS[i];
        action=GLAT_SKILL;ready[lastRequest.skill_id.dwID]=EMSKILL_DELAYTIME;
        return S_OK;
    }
    HRESULT BeginNormalAttack(EMCROW crow,DWORD id,DWORD)
    {
        ++normalAttempts;Mob* mob=land.GetCrow(id);D3DXVECTOR3 distance=m_vPos-(mob?mob->position:m_vPos);
        const float range=float(GETBODYRADIUS()+GETATTACKRANGE()+3)+(longRange?GETSUM_TARRANGE():0);
        if(rejectNormal||crow!=CROW_MOB||!mob||D3DXVec3Length(&distance)>range)return E_FAIL;
        action=GLAT_ATTACK;return S_OK;
    }
    BOOL CanUseRanLifeSelfBuff(SNATIVEID);
    BOOL IsRanLifeSelfBuffAction();
    BOOL IsRanLifeSelfBuffCast();
    BOOL TryRanLifeSelfBuff(DWORD);
    BOOL IsRanLifeMobInRange(PGLCROW);
    bool IsRanLifeOffensiveTargetInRange(const GLSKILL*,WORD,GLACTOR*,bool active=false);
    BOOL BeginRanLifeAttack(DWORD);
    BOOL StopRanLifeCombat(){++cancelCalls;mobArmed=false;armedCount=0;action=GLAT_IDLE;m_wTARNUM=0;return TRUE;}
    HRESULT TestCanonicalPeaceGate(NET_MSG_GENERIC*);
    bool TestNativeSkillTargetInRange(const GLSKILL*,WORD,GLACTOR*,WORD,
        D3DXVECTOR3&,D3DXVECTOR3&,const D3DXVECTOR3&)const;
};
inline BOOL RanLifePrepareRangedSupply(GLChar& actor){return actor.supplyReady?TRUE:FALSE;}
namespace RanLife
{
    const int TOWN_HUNTER=0,TOWN_SHOP=1,TOWN_AFK=2;
    inline int GetTownRole(const GLChar& actor){return actor.role;}
    inline bool HunterSkillBranchAllowed(const GLChar& actor,const GLSKILL*){return actor.branchAllowed;}
    inline bool IsHunterPartyBuffCast(Field&,GLChar& actor,SNATIVEID,WORD,const STARID*){return actor.partySnapshot;}
    inline bool IsHunterPartyBuffRequest(Field&,GLChar&,const GLMSG::SNETPC_REQ_SKILL&){return false;}
    inline bool TryHunterPartyBuff(Field&,GLChar&,DWORD){return false;}
    inline bool TryHunterPartySupport(Field&,GLChar&,DWORD){return false;}
}
#include "../Lib_Client/G-Logic/RanLife/RanLifeSkillField.inl"
namespace RanLife
{
    // These independent adapters have actual/native suites. This harness
    // verifies only BeginRanLifeAttack's ordering and accepted-count handling.
    inline bool PrepareHunterMobSkillRequest(Field&,GLChar& actor,const GLSKILL& skill,WORD rank,Mob& mob,GLMSG::SNETPC_REQ_SKILL& request)
    {
        ++actor.builderCalls;if(!actor.builderAllowed || !actor.requestedTargets || actor.requestedTargets>EMTARGET_NET)return false;
        if(!PrepareSkillRequest(actor,skill,rank,CROW_MOB,mob.m_dwGlobID,mob.GetPosition(),request))return false;
        for(WORD i=1;i<actor.requestedTargets;++i)if(!request.ADDTARGET(CROW_MOB,mob.m_dwGlobID+i))return false;
        request.nmg.dwSize=sizeof(request);return true;
    }
    inline bool ArmHunterMobSkillCast(Field&,GLChar& actor,const GLSKILL& skill,WORD,const GLMSG::SNETPC_REQ_SKILL& request)
    {++actor.armCalls;if(!actor.armAllowed)return false;actor.mobArmed=true;actor.armedCount=request.wTARGET_NUM;actor.armedSkill=skill.m_sBASIC.sNATIVEID;return true;}
    inline bool ConfirmHunterMobSkillCast(Field&,GLChar& actor,SNATIVEID skill,WORD,WORD count,const STARID* targets)
    {++actor.confirmCalls;return actor.confirmAllowed && actor.mobArmed && actor.armedSkill==skill && count>0 && count<=actor.armedCount && targets && targets[0].GETCROW()==CROW_MOB && targets[0].GETID()==actor.land.mob.m_dwGlobID;}
}
inline bool TryPartyBuffBeforeRanLifeAttack(GLChar& actor,DWORD)
{++actor.boundaryCalls;if(!actor.boundarySupport)return false;actor.action=GLAT_SKILL;return true;}
#pragma warning(push)
#pragma warning(disable:4238) // Existing production DX temporary-address convention.
#include "RanLifeNativeSkillGeometryUnderTest.inc"
#include "RanLifeSkillFieldUnderTest.inc"
#include "RanLifeCanonicalPeaceGateUnderTest.inc"
#pragma warning(pop)

static unsigned long checks=0;
#define CHECK(value) do {++checks;if(!(value)){printf("FAIL line %d: %s\n",__LINE__,#value);exit(1);}}while(0)
static SNATIVEID AddSkill(GLChar& actor,DWORD id,bool buff,WORD rank=0,float range=30)
{
    GLSKILL skill;memset(&skill,0,sizeof(skill));
    skill.m_sBASIC.sNATIVEID=SNATIVEID(id);skill.m_sBASIC.dwMAXLEVEL=SKILL::MAX_LEVEL;
    skill.m_sBASIC.emROLE=SKILL::EMROLE_NORMAL;
    skill.m_sBASIC.emACTION=buff?SKILL::EMACTION_BUFF:SKILL::EMACTION_NORMAL;
    skill.m_sBASIC.emIMPACT_SIDE=buff?SIDE_OUR:SIDE_ENEMY;
    skill.m_sBASIC.emIMPACT_TAR=buff?TAR_SELF:TAR_SPEC;
    skill.m_sBASIC.emIMPACT_REALM=REALM_SELF;
    skill.m_sAPPLY.emBASIC_TYPE=buff?SKILL::EMFOR_DEFENSE:SKILL::EMFOR_HP;
    for(WORD level=0;level<SKILL::MAX_LEVEL;++level)
    {skill.m_sAPPLY.sDATA_LVL[level].fLIFE=60;skill.m_sAPPLY.sDATA_LVL[level].fBASIC_VAR=buff?10.0f:-10.0f;skill.m_sAPPLY.sDATA_LVL[level].wTARNUM=1;}
    GLSkillMan::GetInstance().data[id]=skill;
    actor.m_ExpSkills[id]=SCHARSKILL(SNATIVEID(id),rank);actor.ranges[id]=range;
    return SNATIVEID(id);
}
static void TestAdmission()
{
    GLChar actor;SNATIVEID id=AddSkill(actor,1,true);
    CHECK(actor.CanUseRanLifeSelfBuff(id));
    actor.branchAllowed=false;CHECK(!actor.CanUseRanLifeSelfBuff(id));actor.branchAllowed=true;
    actor.dead=true;CHECK(!actor.CanUseRanLifeSelfBuff(id));actor.dead=false;
    actor.m_sHP.wNow=0;CHECK(!actor.CanUseRanLifeSelfBuff(id));actor.m_sHP.wNow=100;
    actor.persistent=false;CHECK(!actor.CanUseRanLifeSelfBuff(id));actor.persistent=true;
    actor.user=20051;CHECK(!actor.CanUseRanLifeSelfBuff(id));actor.user=20050;
    actor.field.correctChar=false;CHECK(!actor.CanUseRanLifeSelfBuff(id));actor.field.correctChar=true;
    actor.field.correctGaea=false;CHECK(!actor.CanUseRanLifeSelfBuff(id));actor.field.correctGaea=true;
    actor.m_pLandMan=NULL;CHECK(!actor.CanUseRanLifeSelfBuff(id));actor.m_pLandMan=&actor.land;
    actor.m_pGLGaeaServer=NULL;CHECK(!actor.CanUseRanLifeSelfBuff(id));actor.m_pGLGaeaServer=&actor.field;
    actor.role=RanLife::TOWN_SHOP;CHECK(!actor.CanUseRanLifeSelfBuff(id));
    actor.role=RanLife::TOWN_AFK;CHECK(!actor.CanUseRanLifeSelfBuff(id));actor.role=0;
    actor.field.deployed=false;CHECK(!actor.CanUseRanLifeSelfBuff(id));actor.field.deployed=true;
    actor.huntAllowed=false;CHECK(!actor.CanUseRanLifeSelfBuff(id));
    actor.tactical=true;actor.tacticalMap=true;CHECK(!actor.CanUseRanLifeSelfBuff(id));
    CHECK(!actor.TryRanLifeSelfBuff(100));CHECK(actor.attempts==0);
    actor.action=GLAT_SKILL;actor.m_idACTIVESKILL=id;
    actor.m_TargetID=STARGETID(CROW_PC,actor.m_dwGaeaID);
    actor.m_wTARNUM=1;actor.m_sTARIDS[0]=STARID(CROW_PC,actor.m_dwGaeaID);
    CHECK(!actor.IsRanLifeSelfBuffAction());CHECK(!actor.IsRanLifeSelfBuffCast());
    actor.action=GLAT_IDLE;actor.huntAllowed=true;actor.field.deployed=false;
    CHECK(!actor.CanUseRanLifeSelfBuff(id)); // Tactical admission cannot bypass missing PvE deployment.
    CHECK(!actor.TryRanLifeSelfBuff(10000));CHECK(actor.attempts==0);
    actor.field.deployed=true;
    actor.tactical=false;actor.huntAllowed=true;actor.tacticalMap=false;
    CHECK(!actor.CanUseRanLifeSelfBuff(SNATIVEID(999)));
    actor.m_ExpSkills[999]=SCHARSKILL(SNATIVEID(999),0);CHECK(!actor.CanUseRanLifeSelfBuff(SNATIVEID(999)));
    GLSKILL& skill=GLSkillMan::GetInstance().data[1];
    skill.m_sBASIC.emROLE=SKILL::EMROLE_PASSIVE;CHECK(!actor.CanUseRanLifeSelfBuff(id));skill.m_sBASIC.emROLE=SKILL::EMROLE_NORMAL;
    skill.m_sBASIC.emIMPACT_SIDE=SIDE_ENEMY;CHECK(!actor.CanUseRanLifeSelfBuff(id));skill.m_sBASIC.emIMPACT_SIDE=SIDE_OUR;
    skill.m_sSPECIAL_SKILL.emSSTYPE=SKILL::EMSSTYPE_SUMMON;CHECK(!actor.CanUseRanLifeSelfBuff(id));skill.m_sSPECIAL_SKILL.emSSTYPE=SKILL::EMSSTYPE_NONE;
    actor.m_ExpSkills[1].wLevel=SKILL::MAX_LEVEL;CHECK(!actor.CanUseRanLifeSelfBuff(id));
}
static void TestSupportAndImpact()
{
    GLChar actor;SNATIVEID id=AddSkill(actor,10,true);
    CHECK(actor.TryRanLifeSelfBuff(100));CHECK(actor.attempts==1&&actor.action==GLAT_SKILL);
    CHECK(actor.lastRequest.nmg.dwSize==sizeof(actor.lastRequest));
    CHECK(actor.lastRequest.wTARGET_NUM==1&&actor.lastRequest.sTARGET_IDS[0].GETID()==actor.m_dwGaeaID);
    CHECK(actor.lastRequest.sTARGET_IDS[0].GETCROW()==CROW_PC);
    CHECK(actor.IsRanLifeSelfBuffCast()); // Cooldown is now consumed: impact still valid.
    actor.m_wTARNUM=2;CHECK(!actor.IsRanLifeSelfBuffCast());actor.m_wTARNUM=1;
    actor.m_sTARIDS[0]=STARID(CROW_MOB,actor.m_dwGaeaID);CHECK(!actor.IsRanLifeSelfBuffCast());
    actor.m_sTARIDS[0]=STARID(CROW_PC,actor.m_dwGaeaID+1);CHECK(!actor.IsRanLifeSelfBuffCast());
    actor.m_sTARIDS[0]=STARID(CROW_PC,actor.m_dwGaeaID);
    actor.m_TargetID.dwID++;CHECK(!actor.IsRanLifeSelfBuffCast());actor.m_TargetID.dwID--;
    actor.facts.push_back(Fact(id,0));
    CHECK(!actor.IsRanLifeSelfBuffCast()); // Applied first strike cannot loop/recast.
    CHECK(actor.IsRanLifeSelfBuffAction()); // Still busy until canonical action ends.
    actor.facts.clear();CHECK(actor.IsRanLifeSelfBuffCast());
    actor.field.deployed=false;CHECK(!actor.IsRanLifeSelfBuffCast());actor.field.deployed=true;
    actor.action=GLAT_IDLE;CHECK(!actor.IsRanLifeSelfBuffCast());
    actor.ready[id.dwID]=EMSKILL_OK;CHECK(!actor.TryRanLifeSelfBuff(101));CHECK(actor.attempts==1);
    CHECK(actor.TryRanLifeSelfBuff(5150));CHECK(actor.attempts==2);
    RanLife::SkillRuntime* state=RanLife::GetSkillRuntime(actor);
    CHECK(state&&state->buffCasts==2&&state->lastSkill==id);
    GLChar duplicated;id=AddSkill(duplicated,11,true,2);duplicated.facts.push_back(Fact(id,2));
    CHECK(!duplicated.TryRanLifeSelfBuff(100));CHECK(duplicated.attempts==0);
    GLChar stronger;id=AddSkill(stronger,12,true,2);stronger.facts.push_back(Fact(id,5));
    CHECK(!stronger.TryRanLifeSelfBuff(100));CHECK(stronger.attempts==0);
    GLChar weaker;id=AddSkill(weaker,13,true,2);weaker.facts.push_back(Fact(id,1));
    CHECK(weaker.TryRanLifeSelfBuff(100));
}
static void TestSupportGuards()
{
    GLChar actor;AddSkill(actor,20,true);AddSkill(actor,21,true);
    actor.rejectCast=true;CHECK(!actor.TryRanLifeSelfBuff(100));CHECK(actor.attempts==1);
    CHECK(!actor.TryRanLifeSelfBuff(200));CHECK(actor.attempts==1);
    CHECK(!actor.TryRanLifeSelfBuff(5150));CHECK(actor.attempts==2);
    CHECK(actor.lastRequest.skill_id==SNATIVEID(21)); // Rejected first buff does not starve the second.
    CHECK(RanLife::GetSkillRuntime(actor)->supportCursor==21);
    CHECK(RanLife::GetSkillRuntime(actor)->denied==2);
    GLChar busy;AddSkill(busy,22,true);busy.action=GLAT_SKILL;
    CHECK(!busy.TryRanLifeSelfBuff(100));busy.action=GLAT_ATTACK;CHECK(!busy.TryRanLifeSelfBuff(100));
    busy.action=GLAT_MOVE;CHECK(!busy.TryRanLifeSelfBuff(100));busy.action=GLAT_IDLE;
    busy.m_actorMove.active=true;CHECK(!busy.TryRanLifeSelfBuff(100));busy.m_actorMove.active=false;
    busy.m_sHP.wNow=59;CHECK(!busy.TryRanLifeSelfBuff(100));busy.m_sHP.wNow=60;
    CHECK(busy.TryRanLifeSelfBuff(100));
    GLChar lowMP;SNATIVEID id=AddSkill(lowMP,23,true);lowMP.ready[id.dwID]=EMSKILL_NOTMP;
    CHECK(!lowMP.TryRanLifeSelfBuff(100));CHECK(lowMP.attempts==0);
    GLChar empty;AddSkill(empty,24,true);empty.field.m_bEmptyMsg=true;
    CHECK(!empty.TryRanLifeSelfBuff(100));CHECK(empty.attempts==0);
    GLChar wrap;AddSkill(wrap,25,true);CHECK(wrap.TryRanLifeSelfBuff(0xfffffff0UL));
    wrap.action=GLAT_IDLE;wrap.ready[25]=EMSKILL_OK;
    CHECK(!wrap.TryRanLifeSelfBuff(1));CHECK(wrap.TryRanLifeSelfBuff(5040));
    GLChar zeroDeadline;AddSkill(zeroDeadline,26,true);zeroDeadline.rejectCast=true;
    const DWORD beforeZero=DWORD(0)-DWORD(5000+zeroDeadline.m_dwCharID%1000);
    CHECK(!zeroDeadline.TryRanLifeSelfBuff(beforeZero));
    CHECK(RanLife::GetSkillRuntime(zeroDeadline)->nextSupport==0);
    CHECK(!zeroDeadline.TryRanLifeSelfBuff(beforeZero+1)&&zeroDeadline.attempts==1);
    CHECK(!zeroDeadline.TryRanLifeSelfBuff(0)&&zeroDeadline.attempts==2);
}
static void TestRangeAndAttack()
{
    GLChar actor;SNATIVEID id=AddSkill(actor,30,false,0,30);actor.land.mob.position=D3DXVECTOR3(25,0,0);
    CHECK(actor.IsRanLifeMobInRange(&actor.land.mob));
    actor.ready[id.dwID]=EMSKILL_DELAYTIME;CHECK(!actor.IsRanLifeMobInRange(&actor.land.mob));
    actor.action=GLAT_SKILL;actor.m_idACTIVESKILL=id;actor.m_TargetID=STARGETID(CROW_MOB,50);
    CHECK(actor.IsRanLifeMobInRange(&actor.land.mob));
    actor.land.mob.position.x=31;CHECK(!actor.IsRanLifeMobInRange(&actor.land.mob));
    actor.land.mob.position.x=25;actor.action=GLAT_ATTACK;actor.ready[id.dwID]=EMSKILL_OK;
    CHECK(!actor.IsRanLifeMobInRange(&actor.land.mob)); // Normal swing gets no skill range.
    actor.action=GLAT_IDLE;CHECK(actor.BeginRanLifeAttack(50));
    CHECK(actor.action==GLAT_SKILL&&actor.lastRequest.skill_id==id&&actor.normalAttempts==0);
    actor.action=GLAT_IDLE;actor.ready[id.dwID]=EMSKILL_OK;actor.rejectCast=true;
    CHECK(!actor.BeginRanLifeAttack(50));CHECK(actor.normalAttempts==1); // Far normal fallback denied.
    actor.land.mob.position.x=3;CHECK(actor.BeginRanLifeAttack(50));CHECK(actor.action==GLAT_ATTACK);
    GLChar blocked;AddSkill(blocked,31,false);blocked.field.allowHit=false;
    CHECK(!blocked.BeginRanLifeAttack(50));CHECK(blocked.attempts==0&&blocked.normalAttempts==0);
    GLChar wrongMap;AddSkill(wrongMap,32,false);Land other;wrongMap.land.mob.m_pLandMan=&other;
    CHECK(!wrongMap.IsRanLifeMobInRange(&wrongMap.land.mob));
    wrongMap.land.mob.m_pLandMan=&wrongMap.land;wrongMap.land.mob.valid=false;
    CHECK(!wrongMap.IsRanLifeMobInRange(&wrongMap.land.mob));CHECK(!wrongMap.IsRanLifeMobInRange(NULL));
    GLChar passive;SNATIVEID passiveID=AddSkill(passive,33,false);passive.land.mob.position.x=25;
    GLSkillMan::GetInstance().data[passiveID.dwID].m_sBASIC.emROLE=SKILL::EMROLE_PASSIVE;
    CHECK(!passive.IsRanLifeMobInRange(&passive.land.mob));
    GLChar unlearned;unlearned.land.mob.position.x=25;CHECK(!unlearned.IsRanLifeMobInRange(&unlearned.land.mob));
    const EMIMPACT_TAR excludedTargets[]={TAR_SPECIFIC,(EMIMPACT_TAR)65535};
    for(unsigned int i=0;i<sizeof(excludedTargets)/sizeof(excludedTargets[0]);++i)
    {
        GLChar ground;SNATIVEID groundID=AddSkill(ground,34+(DWORD)i,false,0,30);
        GLSkillMan::GetInstance().data[groundID.dwID].m_sBASIC.emIMPACT_TAR=excludedTargets[i];
        ground.land.mob.position.x=25; // Geometry mock alone would admit this distance.
        CHECK(!ground.IsRanLifeMobInRange(&ground.land.mob));
        CHECK(!ground.BeginRanLifeAttack(50));
        CHECK(ground.attempts==0&&ground.normalAttempts==1); // Never submit a ground cast.
        ground.action=GLAT_SKILL;ground.m_idACTIVESKILL=groundID;
        ground.m_TargetID=STARGETID(CROW_MOB,50);ground.ready[groundID.dwID]=EMSKILL_DELAYTIME;
        CHECK(!ground.IsRanLifeMobInRange(&ground.land.mob)); // No active-impact exception.
    }
    const EMIMPACT_TAR supportedTargets[]={TAR_SPEC,TAR_SELF,TAR_SELF_TOSPEC};
    for(unsigned int i=0;i<sizeof(supportedTargets)/sizeof(supportedTargets[0]);++i)
    {
        GLChar supported;SNATIVEID supportedID=AddSkill(supported,37+(DWORD)i,false,0,30);
        GLSkillMan::GetInstance().data[supportedID.dwID].m_sBASIC.emIMPACT_TAR=supportedTargets[i];
        supported.land.mob.position.x=25;
        CHECK(supported.IsRanLifeMobInRange(&supported.land.mob));
    }
}
static void TestGroundRangeAndLowSP()
{
    GLChar actor;const SNATIVEID id=AddSkill(actor,70,false,0,30);
    GLSkillMan::GetInstance().data[id.dwID].m_sBASIC.emIMPACT_TAR=TAR_ZONE;
    actor.land.mob.position.x=25;
    CHECK(actor.IsRanLifeMobInRange(&actor.land.mob));
    actor.ready[id.dwID]=EMSKILL_NOTSP;
    CHECK(actor.IsRanLifeMobInRange(&actor.land.mob));
    CHECK(actor.BeginRanLifeAttack(50));
    CHECK(actor.action==GLAT_SKILL&&actor.lastRequest.skill_id==id);
    CHECK(actor.m_TargetID.vPos.x==25);
    // Accepted cast has consumed readiness. Retain the original center at
    // impact, so the moving target cannot drag the zone across the map.
    actor.land.mob.position.x=54;
    CHECK(actor.IsRanLifeMobInRange(&actor.land.mob));
    actor.land.mob.position.x=56;
    CHECK(!actor.IsRanLifeMobInRange(&actor.land.mob));
    actor.action=GLAT_IDLE;actor.ready[id.dwID]=EMSKILL_OK;
    actor.land.mob.position.x=35; // Cast range is 1+1+30+2 = 34.
    CHECK(!actor.IsRanLifeMobInRange(&actor.land.mob));
    CHECK(!actor.BeginRanLifeAttack(50));
    CHECK(actor.attempts==1); // A zero target-to-center distance is not permission.
    actor.land.mob.position.x=25;actor.ready[id.dwID]=EMSKILL_NOTMP;
    CHECK(!actor.IsRanLifeMobInRange(&actor.land.mob));
    CHECK(!actor.BeginRanLifeAttack(50));CHECK(actor.attempts==1);
    actor.ready[id.dwID]=EMSKILL_OK;actor.supplyReady=false;
    CHECK(actor.BeginRanLifeAttack(50)); // A legal no-ammo spell is not a normal shot.
    CHECK(actor.attempts==2);
}
static void TestRangedSupplyDoesNotSuppressSpells()
{
    GLChar mage;const SNATIVEID spell=AddSkill(mage,80,false,0,30);
    mage.supplyReady=false;mage.land.mob.position.x=25;
    CHECK(mage.BeginRanLifeAttack(50));
    CHECK(mage.attempts==1&&mage.normalAttempts==0&&mage.action==GLAT_SKILL);
    mage.action=GLAT_IDLE;mage.ready[spell.dwID]=EMSKILL_NOTCHARM;
    CHECK(!mage.BeginRanLifeAttack(50));
    CHECK(mage.attempts==1&&mage.normalAttempts==0&&mage.action==GLAT_IDLE);
    mage.supplyReady=true;mage.ready[spell.dwID]=EMSKILL_OK;
    CHECK(mage.BeginRanLifeAttack(50));
    CHECK(mage.attempts==2&&mage.normalAttempts==0);

    const EMSKILLCHECK missing[]={EMSKILL_NOTARROW,EMSKILL_NOTCHARM,EMSKILL_NOTBULLET};
    for(unsigned int i=0;i<sizeof(missing)/sizeof(missing[0]);++i)
    {
        GLChar ranged;const SNATIVEID consumes=AddSkill(ranged,90+(DWORD)i,false);
        ranged.supplyReady=false;ranged.ready[consumes.dwID]=missing[i];
        CHECK(!ranged.BeginRanLifeAttack(50));
        CHECK(ranged.attempts==0&&ranged.normalAttempts==0);
        const SNATIVEID freeSpell=AddSkill(ranged,95+(DWORD)i,false);
        CHECK(ranged.BeginRanLifeAttack(50));
        CHECK(ranged.lastRequest.skill_id==freeSpell&&ranged.normalAttempts==0);
    }
    GLChar reload;reload.supplyReady=false;
    CHECK(!reload.BeginRanLifeAttack(50));CHECK(reload.normalAttempts==0);
    reload.supplyReady=true;
    CHECK(reload.BeginRanLifeAttack(50));CHECK(reload.normalAttempts==1);
    for(unsigned int i=0;i<3;++i)
    {
        GLChar depleted;const SNATIVEID consumes=AddSkill(depleted,110+(DWORD)i,false);
        SKILL::CDATA_LVL& cost=GLSkillMan::GetInstance().data[consumes.dwID].m_sAPPLY.sDATA_LVL[0];
        if(i==0)cost.wUSE_ARROWNUM=1;else if(i==1)cost.wUSE_CHARMNUM=1;else cost.wUSE_BULLETNUM=1;
        depleted.supplyReady=false;
        CHECK(!depleted.BeginRanLifeAttack(50));CHECK(depleted.attempts==0&&depleted.normalAttempts==0);
        depleted.supplyReady=true;
        CHECK(depleted.BeginRanLifeAttack(50));CHECK(depleted.attempts==1&&depleted.normalAttempts==0);
    }
    GLChar rotation;const SNATIVEID dry=AddSkill(rotation,120,false);
    GLSkillMan::GetInstance().data[dry.dwID].m_sAPPLY.sDATA_LVL[0].wUSE_CHARMNUM=1;
    const SNATIVEID free=AddSkill(rotation,121,false);rotation.supplyReady=false;
    CHECK(rotation.BeginRanLifeAttack(50));CHECK(rotation.attempts==1);
    CHECK(rotation.lastRequest.skill_id==free); // Dry higher priority cannot block a free spell.
}
static void TestRotationAndPreparation()
{
    GLChar actor;AddSkill(actor,100,false);AddSkill(actor,200,false);AddSkill(actor,300,true);
    CHECK(actor.BeginRanLifeAttack(50));CHECK(actor.lastRequest.skill_id==SNATIVEID(100));
    actor.action=GLAT_IDLE;actor.ready[100]=EMSKILL_OK;
    CHECK(actor.BeginRanLifeAttack(50));CHECK(actor.lastRequest.skill_id==SNATIVEID(200));
    actor.action=GLAT_IDLE;actor.ready[200]=EMSKILL_OK;
    CHECK(actor.BeginRanLifeAttack(50));CHECK(actor.lastRequest.skill_id==SNATIVEID(100));
    CHECK(RanLife::GetSkillRuntime(actor)->attackCasts==3);
    GLChar rejected;AddSkill(rejected,400,false);AddSkill(rejected,500,false);
    rejected.rejectCast=true;CHECK(rejected.BeginRanLifeAttack(50));
    CHECK(rejected.lastRequest.skill_id==SNATIVEID(400));
    rejected.action=GLAT_IDLE;CHECK(rejected.BeginRanLifeAttack(50));
    CHECK(rejected.lastRequest.skill_id==SNATIVEID(500));
    CHECK(RanLife::GetSkillRuntime(rejected)->denied==2);
    GLSKILL& skill=GLSkillMan::GetInstance().data[100];GLMSG::SNETPC_REQ_SKILL request;
    CHECK(!RanLife::PrepareSkillRequest(actor,skill,0,CROW_NPC,50,D3DXVECTOR3(),request));
    CHECK(!RanLife::PrepareSkillRequest(actor,skill,0,CROW_PC,USHRT_MAX,D3DXVECTOR3(),request));
    CHECK(!RanLife::PrepareSkillRequest(actor,skill,SKILL::MAX_LEVEL,CROW_MOB,50,D3DXVECTOR3(),request));
    CHECK(RanLife::PrepareSkillRequest(actor,skill,0,CROW_MOB,50,D3DXVECTOR3(),request));
    CHECK(request.nmg.dwSize==sizeof(request)&&request.wTARGET_NUM==1);
    CHECK(!RanLife::PrepareSkillRequest(actor,skill,0,CROW_MOB,50,D3DXVECTOR3(),request));
    CHECK(RanLife::PreferSkill(200,100,100,true));CHECK(!RanLife::PreferSkill(50,200,100,true));
    CHECK(RanLife::PreferSkill(50,100,500,true));
    GLMSG::SNETPC_REQ_SKILL nonfiniteRequest;
    union FloatBits {unsigned int bits;float value;} nan;nan.bits=0x7fc00000U;
    CHECK(!RanLife::PrepareSkillRequest(actor,skill,0,CROW_MOB,50,D3DXVECTOR3(nan.value,0,0),nonfiniteRequest));
    GLChar reserved;reserved.user=reserved.m_dwCharID=19999;
    CHECK(RanLife::GetSkillRuntime(reserved)==NULL);
    reserved.user=reserved.m_dwCharID=20500;CHECK(RanLife::GetSkillRuntime(reserved)==NULL);
    reserved.user=reserved.m_dwCharID=20499;CHECK(RanLife::GetSkillRuntime(reserved)!=NULL);
    RanLife::SkillRuntime* state=RanLife::GetSkillRuntime(reserved);state->buffCasts=99;
    ++reserved.m_dwGaeaID;CHECK(RanLife::GetSkillRuntime(reserved)->buffCasts==0);
}
static void TestHighestOffensiveTier()
{
    GLChar actor;
    const SNATIVEID low=AddSkill(actor,900,false);
    const SNATIVEID high=AddSkill(actor,100,false);
    GLSkillMan::GetInstance().data[low.dwID].m_sLEARN.sLVL_STEP[0].dwLEVEL=1;
    GLSkillMan::GetInstance().data[high.dwID].m_sLEARN.sLVL_STEP[0].dwLEVEL=127;
    CHECK(actor.BeginRanLifeAttack(50));CHECK(actor.lastRequest.skill_id==high);
    actor.action=GLAT_IDLE;actor.ready[high.dwID]=EMSKILL_OK;
    CHECK(actor.BeginRanLifeAttack(50));CHECK(actor.lastRequest.skill_id==high);
    // A high-tier cooldown or missing resource still permits a legal lower tier.
    actor.action=GLAT_IDLE;
    CHECK(actor.BeginRanLifeAttack(50));CHECK(actor.lastRequest.skill_id==low);
    actor.action=GLAT_IDLE;actor.ready[high.dwID]=EMSKILL_NOTMP;actor.ready[low.dwID]=EMSKILL_OK;
    CHECK(actor.BeginRanLifeAttack(50));CHECK(actor.lastRequest.skill_id==low);
    const SNATIVEID peer=AddSkill(actor,200,false);
    GLSkillMan::GetInstance().data[peer.dwID].m_sLEARN.sLVL_STEP[0].dwLEVEL=127;
    actor.action=GLAT_IDLE;actor.ready[high.dwID]=EMSKILL_OK;
    CHECK(actor.BeginRanLifeAttack(50));CHECK(actor.lastRequest.skill_id==high);
    actor.action=GLAT_IDLE;actor.ready[high.dwID]=EMSKILL_OK;
    CHECK(actor.BeginRanLifeAttack(50));CHECK(actor.lastRequest.skill_id==peer);
    actor.action=GLAT_IDLE;actor.ready[peer.dwID]=EMSKILL_OK;
    CHECK(actor.BeginRanLifeAttack(50));CHECK(actor.lastRequest.skill_id==high);
    // An unusable high-tier arrow skill never displaces a ready spell.
    actor.action=GLAT_IDLE;actor.ready[high.dwID]=EMSKILL_NOTARROW;
    actor.ready[peer.dwID]=EMSKILL_NOTARROW;actor.ready[low.dwID]=EMSKILL_OK;
    CHECK(actor.BeginRanLifeAttack(50));CHECK(actor.lastRequest.skill_id==low);
    // A ready shorter-range high tier requests approach instead of silently
    // accepting a long-range low tier or normal attack at that distance.
    actor.action=GLAT_IDLE;actor.ready[high.dwID]=EMSKILL_OK;actor.ranges[high.dwID]=1;
    actor.ready[low.dwID]=EMSKILL_OK;
    const int beforeAttempts=actor.attempts,beforeNormal=actor.normalAttempts;
    CHECK(!actor.IsRanLifeMobInRange(&actor.land.mob));
    CHECK(!actor.BeginRanLifeAttack(50));
    CHECK(actor.attempts==beforeAttempts&&actor.normalAttempts==beforeNormal);
    actor.ranges[high.dwID]=30;
    CHECK(actor.IsRanLifeMobInRange(&actor.land.mob));
    CHECK(actor.BeginRanLifeAttack(50));CHECK(actor.lastRequest.skill_id==high);
}

class TierApproachPort : public RanLife::HuntPort
{
public:
    GLChar& actor;unsigned moves,attacks,cancels;
    explicit TierApproachPort(GLChar& value):actor(value),moves(0),attacks(0),cancels(0){}
    virtual bool ReadActor(const RanLife::Key&,RanLife::UInt32,RanLife::HuntActor& view)
    {
        view.map=27;view.position=RanLife::Point(actor.m_vPos.x,actor.m_vPos.y,actor.m_vPos.z);
        view.allowed=actor.CanRunRanLifeHunt();view.alive=actor.IsValidBody();view.healthPercent=100;
        view.pathActive=actor.m_actorMove.active;
        view.attacking=actor.IsACTION(GLAT_ATTACK)||actor.IsACTION(GLAT_SKILL);view.busy=false;return true;
    }
    virtual bool ReadMob(const RanLife::Key&,RanLife::UInt32,RanLife::UInt32,const RanLife::MobKey& key,RanLife::HuntMob& view)
    {
        view.key=key;view.position=RanLife::Point(actor.land.mob.position.x,0,0);view.hp=100;
        view.alive=view.eligible=view.visible=true;view.inRange=actor.IsRanLifeMobInRange(&actor.land.mob)!=FALSE;return true;
    }
    virtual bool FindMob(const RanLife::Key& key,RanLife::UInt32 gaea,RanLife::UInt32 map,
        const RanLife::Point&,RanLife::UInt32,RanLife::HuntMob& view)
    {return ReadMob(key,gaea,map,RanLife::MobKey(50,1),view);}
    virtual bool Move(const RanLife::Key&,RanLife::UInt32,RanLife::UInt32,const RanLife::HuntMob&,bool)
    {++moves;actor.action=GLAT_MOVE;actor.m_actorMove.active=true;return true;}
    virtual bool Attack(const RanLife::Key&,RanLife::UInt32,RanLife::UInt32,const RanLife::MobKey& key)
    {++attacks;return actor.BeginRanLifeAttack(key.id)!=FALSE;}
    virtual bool Cancel(const RanLife::Key&,RanLife::UInt32)
    {++cancels;actor.action=GLAT_IDLE;actor.m_actorMove.active=false;return true;}
};

static void TestNativeAmmoAdmission()
{
    CHECK(ITEM_ARROW==1&&ITEM_CHARM==7&&ITEM_BULLET==57);
    const EMITEM_TYPE supplies[]={ITEM_ARROW,ITEM_CHARM,ITEM_BULLET};
    const EMSKILLCHECK missing[]={EMSKILL_NOTARROW,EMSKILL_NOTCHARM,EMSKILL_NOTBULLET};
    const DWORD classes[]={4,256,8,512,2,128};
    for(unsigned type=0;type<3;++type)
    for(unsigned hand=0;hand<2;++hand)
    for(unsigned classIndex=0;classIndex<6;++classIndex)
    {
        GLChar actor;actor.m_emClass=classes[classIndex];
        SITEM ammunition;ammunition.sBasicOp.emItemType=supplies[type];
        ammunition.sDrugOp.bInstance=TRUE;actor.items[hand]=&ammunition;
        // These are native consumable supplies. The old full admission
        // method rejects them before Hunt registration or any skill attempt.
        CHECK(!strcmp(actor.GetRanLifeHuntBlockReasonOld(),"instance-weapon"));
        CHECK(actor.GetRanLifeHuntBlockReason()==NULL);
        CHECK(actor.CanRunRanLifeHunt());
        const SNATIVEID high=AddSkill(actor,1500+type*100+hand*20+classIndex,false,8);
        GLSKILL& skill=GLSkillMan::GetInstance().data[high.dwID];
        skill.m_sLEARN.sLVL_STEP[0].dwLEVEL=127;
        SKILL::CDATA_LVL& cost=skill.m_sAPPLY.sDATA_LVL[8];
        if(type==0)cost.wUSE_ARROWNUM=1;
        else if(type==1)cost.wUSE_CHARMNUM=1;
        else cost.wUSE_BULLETNUM=1;
        TierApproachPort port(actor);RanLife::Hunt hunt;
        CHECK(hunt.Start(port,actor.m_dwCharID,actor.m_dwGaeaID,150,100));
        hunt.Frame(port,100);
        CHECK(port.attacks==1&&actor.attempts==1&&actor.action==GLAT_SKILL);
        CHECK(actor.lastRequest.skill_id==high&&actor.normalAttempts==0);
        // Admission does not waive canonical missing/depleted-ammo results.
        actor.action=GLAT_IDLE;actor.ready[high.dwID]=missing[type];actor.supplyReady=false;
        CHECK(actor.CanRunRanLifeHunt()); // Reload adapter remains admissible.
        CHECK(!actor.BeginRanLifeAttack(50));
        CHECK(actor.attempts==1&&actor.normalAttempts==0);
        SITEM unsupported;unsupported.sBasicOp.emItemType=ITEM_SUIT;
        unsupported.sDrugOp.bInstance=TRUE;actor.items[1-hand]=&unsupported;
        CHECK(!strcmp(actor.GetRanLifeHuntBlockReason(),"instance-weapon"));
        CHECK(!actor.CanRunRanLifeHunt());
    }
    // Only the three named native supply types are exempt. Check all native
    // item kinds in the current bounded range, plus unknown/corrupt values.
    for(int kind=-1;kind<=100;++kind)
    for(int hand=0;hand<2;++hand)
    {
        GLChar actor;SITEM item;item.sBasicOp.emItemType=(EMITEM_TYPE)kind;
        item.sDrugOp.bInstance=TRUE;actor.items[hand]=&item;
        const bool supply=kind==ITEM_ARROW||kind==ITEM_CHARM||kind==ITEM_BULLET;
        CHECK((actor.GetRanLifeHuntBlockReason()==NULL)==supply);
        CHECK((actor.CanRunRanLifeHunt()!=FALSE)==supply);
        item.sDrugOp.bInstance=FALSE;
        CHECK(actor.GetRanLifeHuntBlockReason()==NULL);
    }
    GLChar guard;SITEM arrow;arrow.sBasicOp.emItemType=ITEM_ARROW;arrow.sDrugOp.bInstance=TRUE;
    guard.items[SLOT_LEFT]=&arrow;
    guard.dead=true;CHECK(!guard.CanRunRanLifeHunt());guard.dead=false;
    guard.m_sHP.wNow=0;CHECK(!guard.CanRunRanLifeHunt());guard.m_sHP.wNow=100;
    guard.m_dwActState=0;CHECK(!guard.CanRunRanLifeHunt());guard.m_dwActState=EM_GETVA_AFTER;
    guard.m_dwActState|=EM_ACT_WAITING;CHECK(!guard.CanRunRanLifeHunt());guard.m_dwActState=EM_GETVA_AFTER;
    guard.m_bIsAFK=true;CHECK(!guard.CanRunRanLifeHunt());guard.m_bIsAFK=false;
    guard.role=RanLife::TOWN_SHOP;CHECK(!guard.CanRunRanLifeHunt());guard.role=RanLife::TOWN_HUNTER;
    guard.m_dwPetGUID=1;CHECK(!guard.CanRunRanLifeHunt());guard.m_dwPetGUID=GAEAID_NULL;
    guard.m_dwSummonGUID_FLD[0]=1;CHECK(!guard.CanRunRanLifeHunt());guard.m_dwSummonGUID_FLD[0]=GAEAID_NULL;
    guard.field.deployment.map=22;CHECK(!guard.CanRunRanLifeHunt());guard.field.deployment.map=27;
    guard.land.instant=true;CHECK(!guard.CanRunRanLifeHunt());guard.land.instant=false;
    guard.land.m_bPVPFreePKMap=true;CHECK(!guard.CanRunRanLifeHunt());guard.land.m_bPVPFreePKMap=false;
    CHECK(guard.CanRunRanLifeHunt()); // Ordinary school PvE/PK guards stay unchanged.
}

static void TestNativeShortTierApproach()
{
    GLChar actor;actor.nativeSkillGeometry=true;actor.baseAttackRange=80;
    actor.land.mob.position.x=50;
    const SNATIVEID low=AddSkill(actor,612,false,8);
    const SNATIVEID high=AddSkill(actor,1012,false,8);
    GLSKILL& oldSkill=GLSkillMan::GetInstance().data[low.dwID];
    GLSKILL& topSkill=GLSkillMan::GetInstance().data[high.dwID];
    // Values decoded from the actual supplied skill.ssf: shaman POW12/6
    // (Learn87,SPEC/FAN,Tar45,Apply70,Angle100) and POW12/10
    // (Learn127,SPEC/ZONE,Tar20,Apply40,Angle260), both at native rank8.
    oldSkill.m_sLEARN.sLVL_STEP[0].dwLEVEL=87;oldSkill.m_sBASIC.wTARRANGE=45;
    oldSkill.m_sBASIC.emIMPACT_REALM=REALM_FANWIZE;
    oldSkill.m_sAPPLY.sDATA_LVL[8].wAPPLYRANGE=70;oldSkill.m_sAPPLY.sDATA_LVL[8].wAPPLYANGLE=100;
    topSkill.m_sLEARN.sLVL_STEP[0].dwLEVEL=127;topSkill.m_sBASIC.wTARRANGE=20;
    topSkill.m_sBASIC.emIMPACT_REALM=REALM_ZONE;
    topSkill.m_sAPPLY.sDATA_LVL[8].wAPPLYRANGE=40;topSkill.m_sAPPLY.sDATA_LVL[8].wAPPLYANGLE=260;
    CHECK(actor.IsRanLifeOffensiveTargetInRange(&oldSkill,8,&actor.land.mob));
    CHECK(!actor.IsRanLifeOffensiveTargetInRange(&topSkill,8,&actor.land.mob));
    CHECK(!actor.IsRanLifeMobInRange(&actor.land.mob)); // Normal range84 cannot override high skill36.
    CHECK(!actor.BeginRanLifeAttack(50));CHECK(actor.attempts==0&&actor.normalAttempts==0);
    actor.action=GLAT_MOVE;actor.m_actorMove.active=true;
    CHECK(!actor.IsRanLifeMobInRange(&actor.land.mob));
    actor.action=GLAT_IDLE;actor.m_actorMove.active=false;
    TierApproachPort port(actor);RanLife::Hunt hunt;
    CHECK(hunt.Start(port,actor.m_dwCharID,actor.m_dwGaeaID,150,100));
    hunt.Frame(port,100);CHECK(port.moves==1&&port.attacks==0);
    actor.m_vPos.x=20; // Distance30: enter the unchanged native high-tier36 range.
    hunt.Frame(port,350);CHECK(port.cancels==1&&port.attacks==1&&actor.lastRequest.skill_id==high);
    CHECK(actor.attempts==1&&actor.normalAttempts==0&&actor.action==GLAT_SKILL);
    // Cooldown after acceptance cannot revoke this exact active geometry.
    CHECK(actor.ready[high.dwID]==EMSKILL_DELAYTIME);
    actor.land.mob.position.x=56;CHECK(actor.IsRanLifeMobInRange(&actor.land.mob));
    actor.land.mob.position.x=57;CHECK(!actor.IsRanLifeMobInRange(&actor.land.mob));
    actor.action=GLAT_ATTACK;actor.land.mob.position.x=60;
    CHECK(actor.IsRanLifeMobInRange(&actor.land.mob)); // Active normal swing retains its own range.
    actor.action=GLAT_IDLE;actor.m_vPos.x=0;actor.land.mob.position.x=50;
    CHECK(actor.IsRanLifeMobInRange(&actor.land.mob)); // Highest tier is genuinely cooling down.
    CHECK(actor.BeginRanLifeAttack(50));CHECK(actor.lastRequest.skill_id==low);
    actor.action=GLAT_IDLE;actor.ready[high.dwID]=EMSKILL_NOTMP;actor.ready[low.dwID]=EMSKILL_OK;
    CHECK(actor.IsRanLifeMobInRange(&actor.land.mob));
    CHECK(actor.BeginRanLifeAttack(50));CHECK(actor.lastRequest.skill_id==low);
    actor.action=GLAT_IDLE;actor.ready[high.dwID]=EMSKILL_OK;
    actor.ready[low.dwID]=EMSKILL_OK;
    const SNATIVEID peer=AddSkill(actor,2012,false,8,80);
    GLSKILL& equalTier=GLSkillMan::GetInstance().data[peer.dwID];
    equalTier.m_sLEARN.sLVL_STEP[0].dwLEVEL=127;equalTier.m_sBASIC.wTARRANGE=80;
    CHECK(actor.IsRanLifeMobInRange(&actor.land.mob)); // Any ready skill of the highest tier may reach.
    CHECK(actor.BeginRanLifeAttack(50));CHECK(actor.lastRequest.skill_id==peer);
}

static void TestTierAmmoFallback()
{
    const EMSKILLCHECK missing[]={EMSKILL_NOTARROW,EMSKILL_NOTCHARM,EMSKILL_NOTBULLET};
    for(unsigned i=0;i<3;++i)
    {
        GLChar actor;actor.baseAttackRange=80;actor.land.mob.position.x=50;
        const SNATIVEID low=AddSkill(actor,1300+i*10,false,0,80);
        const SNATIVEID high=AddSkill(actor,1301+i*10,false,0,10);
        GLSkillMan::GetInstance().data[low.dwID].m_sLEARN.sLVL_STEP[0].dwLEVEL=87;
        GLSKILL& top=GLSkillMan::GetInstance().data[high.dwID];top.m_sLEARN.sLVL_STEP[0].dwLEVEL=127;
        if(i==0)top.m_sAPPLY.sDATA_LVL[0].wUSE_ARROWNUM=1;
        else if(i==1)top.m_sAPPLY.sDATA_LVL[0].wUSE_CHARMNUM=1;
        else top.m_sAPPLY.sDATA_LVL[0].wUSE_BULLETNUM=1;
        actor.ready[high.dwID]=missing[i];actor.supplyReady=false;
        CHECK(actor.IsRanLifeMobInRange(&actor.land.mob));
        CHECK(actor.BeginRanLifeAttack(50));CHECK(actor.lastRequest.skill_id==low);
        actor.action=GLAT_IDLE;actor.ready[low.dwID]=EMSKILL_OK;actor.ready[high.dwID]=EMSKILL_OK;
        // A canonical inventory wear is deliberately one-slice deferred.
        CHECK(actor.BeginRanLifeAttack(50));CHECK(actor.lastRequest.skill_id==low);
        actor.action=GLAT_IDLE;actor.supplyReady=true;actor.ready[low.dwID]=EMSKILL_OK;
        CHECK(!actor.IsRanLifeMobInRange(&actor.land.mob));
        const int attempts=actor.attempts,normal=actor.normalAttempts;
        CHECK(!actor.BeginRanLifeAttack(50));CHECK(actor.attempts==attempts&&actor.normalAttempts==normal);
        actor.land.mob.position.x=5;
        CHECK(actor.IsRanLifeMobInRange(&actor.land.mob));
        CHECK(actor.BeginRanLifeAttack(50));CHECK(actor.lastRequest.skill_id==high);
    }
}
static GLMSG::SNETPC_REQ_SKILL PeaceRequest(SNATIVEID skill,EMCROW crow,DWORD target)
{
    GLMSG::SNETPC_REQ_SKILL request;
    request.skill_id=skill;request.ADDTARGET(crow,target);request.nmg.dwSize=sizeof(request);
    return request;
}
static void TestCanonicalPeaceGate()
{
    GLChar actor;SNATIVEID buff=AddSkill(actor,600,true);
    GLMSG::SNETPC_REQ_SKILL request=PeaceRequest(buff,CROW_PC,actor.m_dwGaeaID);
    CHECK(actor.TestCanonicalPeaceGate((NET_MSG_GENERIC*)&request)==S_OK);
    CHECK(actor.TestCanonicalPeaceGate(NULL)==E_FAIL);
    request.nmg.dwSize=sizeof(request)-1;
    CHECK(actor.TestCanonicalPeaceGate((NET_MSG_GENERIC*)&request)==E_FAIL);
    request.nmg.dwSize=sizeof(request)+1;
    CHECK(actor.TestCanonicalPeaceGate((NET_MSG_GENERIC*)&request)==E_FAIL);
    request=PeaceRequest(buff,CROW_PC,actor.m_dwGaeaID+1);
    CHECK(actor.TestCanonicalPeaceGate((NET_MSG_GENERIC*)&request)==E_FAIL);
    request=PeaceRequest(buff,CROW_PC,actor.m_dwGaeaID);
    request.ADDTARGET(CROW_PC,actor.m_dwGaeaID);request.nmg.dwSize=sizeof(request);
    CHECK(actor.TestCanonicalPeaceGate((NET_MSG_GENERIC*)&request)==E_FAIL);
    request=PeaceRequest(buff,CROW_PC,actor.m_dwGaeaID);
    request.ADDTARGET(CROW_MOB,50);request.nmg.dwSize=sizeof(request);
    CHECK(actor.TestCanonicalPeaceGate((NET_MSG_GENERIC*)&request)==E_FAIL);
    request=PeaceRequest(buff,CROW_PC,actor.m_dwGaeaID);
    request.ADDTARGET(CROW_NPC,50);request.nmg.dwSize=sizeof(request);
    CHECK(actor.TestCanonicalPeaceGate((NET_MSG_GENERIC*)&request)==E_FAIL);
    request=PeaceRequest(buff,CROW_PC,actor.m_dwGaeaID);
    actor.dead=true;CHECK(actor.TestCanonicalPeaceGate((NET_MSG_GENERIC*)&request)==E_FAIL);actor.dead=false;
    actor.user=20051;CHECK(actor.TestCanonicalPeaceGate((NET_MSG_GENERIC*)&request)==E_FAIL);actor.user=20050;
    actor.role=RanLife::TOWN_SHOP;CHECK(actor.TestCanonicalPeaceGate((NET_MSG_GENERIC*)&request)==E_FAIL);actor.role=0;
    actor.field.correctChar=false;CHECK(actor.TestCanonicalPeaceGate((NET_MSG_GENERIC*)&request)==E_FAIL);actor.field.correctChar=true;
    actor.persistent=false;CHECK(actor.TestCanonicalPeaceGate((NET_MSG_GENERIC*)&request)==E_FAIL);actor.persistent=true;
    request.skill_id=SNATIVEID(9999);CHECK(actor.TestCanonicalPeaceGate((NET_MSG_GENERIC*)&request)==E_FAIL);
    request.skill_id=AddSkill(actor,601,false);CHECK(actor.TestCanonicalPeaceGate((NET_MSG_GENERIC*)&request)==E_FAIL);
    request=PeaceRequest(SNATIVEID(601),CROW_MOB,50);
    CHECK(actor.TestCanonicalPeaceGate((NET_MSG_GENERIC*)&request)==S_OK);
    request.ADDTARGET(CROW_MOB,51);request.nmg.dwSize=sizeof(request);
    CHECK(actor.TestCanonicalPeaceGate((NET_MSG_GENERIC*)&request)==S_OK); // Later canonical target/geometry checks still apply.
    request.ADDTARGET(CROW_NPC,52);request.nmg.dwSize=sizeof(request);
    CHECK(actor.TestCanonicalPeaceGate((NET_MSG_GENERIC*)&request)==E_FAIL);
    request=PeaceRequest(SNATIVEID(601),CROW_MOB,50);
    request.ADDTARGET(CROW_PC,actor.m_dwGaeaID);request.nmg.dwSize=sizeof(request);
    CHECK(actor.TestCanonicalPeaceGate((NET_MSG_GENERIC*)&request)==E_FAIL);
    request=PeaceRequest(SNATIVEID(601),CROW_MOB,50);request.wTARGET_NUM=EMTARGET_NET+1;
    CHECK(actor.TestCanonicalPeaceGate((NET_MSG_GENERIC*)&request)==E_FAIL);
    request=PeaceRequest(SNATIVEID(601),CROW_MOB,50);request.wTARGET_NUM=0;
    CHECK(actor.TestCanonicalPeaceGate((NET_MSG_GENERIC*)&request)==E_FAIL);
    request=PeaceRequest(SNATIVEID(601),CROW_MOB,50);actor.field.allowHit=false;
    CHECK(actor.TestCanonicalPeaceGate((NET_MSG_GENERIC*)&request)==E_FAIL);actor.field.allowHit=true;
    actor.persistent=false;CHECK(actor.TestCanonicalPeaceGate((NET_MSG_GENERIC*)&request)==E_FAIL);
    actor.land.peace=false;CHECK(actor.TestCanonicalPeaceGate((NET_MSG_GENERIC*)&request)==S_OK); // Ordinary non-peace prefix unchanged.
    actor.persistent=true;actor.land.peace=true;actor.m_actorMove.active=true;
    request=PeaceRequest(buff,CROW_PC,actor.m_dwGaeaID);
    CHECK(actor.TestCanonicalPeaceGate((NET_MSG_GENERIC*)&request)==S_OK);
    CHECK(!actor.m_actorMove.active); // Existing canonical stop-path behavior preserved.

    // Compact requests use exactly the same peace/admission policy.
    request.nmg.dwSize=static_cast<DWORD>(offsetof(GLMSG::SNETPC_REQ_SKILL,sTARGET_IDS)+sizeof(STARID));
    CHECK(actor.TestCanonicalPeaceGate((NET_MSG_GENERIC*)&request)==S_OK);
    actor.persistent=false;
    CHECK(actor.TestCanonicalPeaceGate((NET_MSG_GENERIC*)&request)==E_FAIL);
    actor.land.peace=false;
    CHECK(actor.TestCanonicalPeaceGate((NET_MSG_GENERIC*)&request)==S_OK);
    actor.m_actorMove.active=true;
    --request.nmg.dwSize;
    CHECK(actor.TestCanonicalPeaceGate((NET_MSG_GENERIC*)&request)==E_FAIL);
    CHECK(actor.m_actorMove.active); // Malformed input cannot stop movement.
    request.nmg.dwSize=sizeof(request);request.wTARGET_NUM=EMTARGET_NET+1;
    CHECK(actor.TestCanonicalPeaceGate((NET_MSG_GENERIC*)&request)==E_FAIL);
    CHECK(actor.m_actorMove.active); // Full-size corrupt counts are also rejected first.
}
static void TestAoEAcceptanceAccounting()
{
    CHECK(EMTARGET_NET==24);
    for(WORD requested=1;requested<=EMTARGET_NET;requested=WORD(requested==1?4:requested==4?24:25))
    for(int subset=0;subset<2;++subset)
    {
        GLChar actor;const SNATIVEID id=AddSkill(actor,900+requested+DWORD(subset)*30,false);
        GLSkillMan::GetInstance().data[id.dwID].m_sAPPLY.sDATA_LVL[0].wTARNUM=EMTARGET_NET;
        actor.requestedTargets=requested;actor.confirmedTargets=subset?1:requested;
        CHECK(actor.BeginRanLifeAttack(50));
        const WORD accepted=subset?1:requested;RanLife::SkillRuntime* runtime=RanLife::GetSkillRuntime(actor);
        CHECK(actor.lastRequest.wTARGET_NUM==requested && actor.m_wTARNUM==accepted);
        CHECK(actor.builderCalls==1 && actor.armCalls==1 && actor.confirmCalls==1 && !actor.cancelCalls);
        CHECK(runtime->attackCasts==1 && runtime->lastTargets==accepted && runtime->multiCasts==DWORD(accepted>1));
        CHECK(actor.attempts==1 && !actor.normalAttempts);
    }
    for(int rejected=0;rejected<4;++rejected)
    {
        GLChar actor;const SNATIVEID id=AddSkill(actor,1000+DWORD(rejected),false);
        GLSkillMan::GetInstance().data[id.dwID].m_sAPPLY.sDATA_LVL[0].wTARNUM=4;actor.requestedTargets=4;
        if(rejected==0)actor.builderAllowed=false;
        if(rejected==1)actor.armAllowed=false;
        if(rejected==2)actor.confirmAllowed=false;
        if(rejected==3){actor.rejectCast=true;actor.rejectNormal=true;}
        CHECK(!actor.BeginRanLifeAttack(50));RanLife::SkillRuntime* runtime=RanLife::GetSkillRuntime(actor);
        CHECK(!runtime->attackCasts && !runtime->multiCasts && !runtime->lastTargets);
        if(rejected<2)CHECK(!actor.attempts && !actor.confirmCalls);
        if(rejected==2)CHECK(actor.attempts==1 && actor.confirmCalls==1 && actor.cancelCalls==1 && actor.action==GLAT_IDLE && !actor.mobArmed);
        if(rejected==3)CHECK(actor.attempts==1 && !actor.confirmCalls && runtime->denied==1);
    }
    GLChar support;AddSkill(support,1100,false);support.boundarySupport=true;
    CHECK(!support.BeginRanLifeAttack(50) && support.action==GLAT_SKILL && !support.builderCalls && !support.attempts);
    CHECK(!RanLife::GetSkillRuntime(support)->attackCasts);
    GLChar nativeCap;const SNATIVEID limited=AddSkill(nativeCap,1102,false);nativeCap.requestedTargets=8;
    GLSkillMan::GetInstance().data[limited.dwID].m_sAPPLY.sDATA_LVL[0].wTARNUM=2;
    CHECK(nativeCap.BeginRanLifeAttack(50) && nativeCap.lastRequest.wTARGET_NUM==8 && nativeCap.m_wTARNUM==2);
    CHECK(RanLife::GetSkillRuntime(nativeCap)->lastTargets==2 && RanLife::GetSkillRuntime(nativeCap)->multiCasts==1);
    GLChar snapshot;AddSkill(snapshot,1101,true);snapshot.partySnapshot=true;
    CHECK(snapshot.IsRanLifeSelfBuffAction() && snapshot.IsRanLifeSelfBuffCast());
}
int main()
{
    TestAdmission();TestSupportAndImpact();TestSupportGuards();TestRangeAndAttack();TestGroundRangeAndLowSP();TestRangedSupplyDoesNotSuppressSpells();TestRotationAndPreparation();TestHighestOffensiveTier();TestNativeAmmoAdmission();TestNativeShortTierApproach();TestTierAmmoFallback();TestCanonicalPeaceGate();TestAoEAcceptanceAccounting();
    printf("RanLife production skill Field adapters: PASS %lu checks\n",checks);
    return 0;
}
