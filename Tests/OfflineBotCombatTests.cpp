#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <math.h>
#include <float.h>
#include <time.h>
#include <map>
#include <vector>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "OfflineBotCombat.h"

struct D3DXVECTOR3
{
    float x,y,z;
    D3DXVECTOR3(float a=0,float b=0,float c=0):x(a),y(b),z(c){}
    D3DXVECTOR3 operator-(const D3DXVECTOR3& o) const {return D3DXVECTOR3(x-o.x,y-o.y,z-o.z);}
    D3DXVECTOR3 operator*(float f) const {return D3DXVECTOR3(x*f,y*f,z*f);}
};
static float D3DXVec3LengthSq(const D3DXVECTOR3* p){return p->x*p->x+p->y*p->y+p->z*p->z;}
static float D3DXVec3Length(const D3DXVECTOR3* p){return float(sqrt(D3DXVec3LengthSq(p)));}
static void D3DXVec3Normalize(D3DXVECTOR3* d,const D3DXVECTOR3* s)
{const float n=D3DXVec3Length(s);*d=*s*(1.0f/n);}
struct SNATIVEID
{
    DWORD dwID;
    SNATIVEID():dwID(0xffffffffUL){}
    SNATIVEID(WORD main,WORD sub):dwID(DWORD(main)|(DWORD(sub)<<16)){}
    bool operator==(SNATIVEID other) const {return dwID==other.dwID;}
    bool operator!=(SNATIVEID other) const {return !(*this==other);}
};
static SNATIVEID NATIVEID_NULL(){return SNATIVEID();}
enum {CROW_PC=0,CROW_MOB=1,CROW_NPC=2,GAEAID_NULL=0xffff,EMTARGET_NET=24,
    EMNPC_TYPE_NORMAL=0,EMCROWACT_BOSS=1,SIDE_ENEMY=1,SIDE_OUR=2,
    TAR_SPEC=1,TAR_SELF_TOSPEC=2,TAR_SELF=3,TAR_ZONE=4,REALM_SELF=1,REALM_FANWIZE=2,
    EMSKILL_OK=0,EMSKILL_FAIL=1,GLAT_IDLE=0,GLAT_MOVE,GLAT_ATTACK,GLAT_SKILL,GLAT_SHOCK,
    GLAT_DIE,GLAT_TALK,EM_ACT_DIE=1,EM_GETVA_AFTER=2,EM_REQ_LOGOUT=4,EM_ACT_WAITING=8,
    EM_ACT_PEACEMODE=16,EM_ACT_RUN=32};
namespace SKILL {enum {MAX_LEVEL=9,EMROLE_NORMAL=0,EMROLE_PASSIVE=1};}
namespace RANPARAM {static bool bUseAutoPilot=true;}
struct STARGETID
{int emCrow;DWORD dwID;STARGETID(int c=CROW_PC,DWORD id=GAEAID_NULL):emCrow(c),dwID(id){}};
struct STARID
{WORD wCrow,wID;int GETCROW() const{return wCrow;}DWORD GETID() const{return wID;}};
struct SCHARSKILL {SNATIVEID sNativeID;WORD wLevel;};
struct GLSKILL
{
    struct Basic {DWORD dwMAXLEVEL;int emROLE,emIMPACT_SIDE,emIMPACT_TAR,emIMPACT_REALM;} m_sBASIC;
    float range;
    GLSKILL():range(50){m_sBASIC.dwMAXLEVEL=9;m_sBASIC.emROLE=SKILL::EMROLE_NORMAL;
        m_sBASIC.emIMPACT_SIDE=SIDE_ENEMY;m_sBASIC.emIMPACT_TAR=TAR_SPEC;m_sBASIC.emIMPACT_REALM=REALM_SELF;}
};
struct GLSkillMan
{
    std::map<DWORD,GLSKILL> skills;
    static GLSkillMan& GetInstance(){static GLSkillMan s;return s;}
    GLSKILL* GetData(SNATIVEID id){std::map<DWORD,GLSKILL>::iterator i=skills.find(id.dwID);return i==skills.end()?NULL:&i->second;}
};
struct NET_MSG_GENERIC {DWORD dwSize;int type;};
namespace GLMSG
{
    struct SNETPC_ATTACK_CANCEL_BRD {NET_MSG_GENERIC nmg;DWORD dwGaeaID;};
    struct SNETPC_SKILL_CANCEL_BRD {NET_MSG_GENERIC nmg;DWORD dwGaeaID;};
    struct SNETPC_JUMP_POS_BRD {NET_MSG_GENERIC nmg;DWORD dwGaeaID;D3DXVECTOR3 vPOS;};
    struct SNET_ACTION_BRD {NET_MSG_GENERIC nmg;int emCrow;DWORD dwID;int emAction;};
    struct SNETPC_MOVESTATE_BRD {NET_MSG_GENERIC nmg;DWORD dwGaeaID,dwActState;};
    struct SNETPC_REQ_SKILL
    {
        NET_MSG_GENERIC nmg;SNATIVEID skill_id;D3DXVECTOR3 vTARPOS;
        float fSum_TarRange,fAttVelo,fAttVeloItem;
        WORD wBodyRadius,wAttRange,wSkillRangeApply,wSkillRangeTar,wTARGET_NUM;
        STARID targets[EMTARGET_NET];
        SNETPC_REQ_SKILL():wTARGET_NUM(0){nmg.dwSize=sizeof(*this);}
        BOOL ADDTARGET(int crow,DWORD id)
        {if(wTARGET_NUM>=EMTARGET_NET)return FALSE;targets[wTARGET_NUM].wCrow=WORD(crow);
            targets[wTARGET_NUM++].wID=WORD(id);nmg.dwSize=63+DWORD(wTARGET_NUM)*4;return TRUE;}
    };
}
struct SMAPNODE
{
    bool bBotCardEnable,bPeaceZone,bInstantMap,bBattleZone,bCDMZone,bClubBattleZone,bFreePK,bPKZone,bPKMap;
    bool bPVPTyrannyZone,bPVPSchoolWarsZone,bPVPCaptureTheFlagZone,bPVPEmperiumZone;
    SMAPNODE(){memset(this,0,sizeof(*this));bBotCardEnable=true;}
};
struct GLLandMan;
struct GLCrow
{
    struct Data {int m_emNPCType;SNATIVEID sNativeID;struct Action{DWORD m_dwActFlag;}m_sAction;} data;
    DWORD m_dwGlobID,m_dwRanLifeSerial,hp;GLLandMan* m_pLandMan;SNATIVEID m_sMapID;
    bool m_bNpcRecall,valid,ignore,react;int crow;D3DXVECTOR3 position;Data* m_pCrowData;
    GLCrow():m_dwGlobID(1),m_dwRanLifeSerial(1),hp(100),m_pLandMan(NULL),m_bNpcRecall(false),
        valid(true),ignore(false),react(true),crow(CROW_MOB),position(8,0,0),m_pCrowData(&data)
    {data.m_emNPCType=EMNPC_TYPE_NORMAL;data.sNativeID=SNATIVEID(1,1);data.m_sAction.m_dwActFlag=0;}
    int GetCrow() const{return crow;}BOOL IsValidBody() const{return valid?TRUE:FALSE;}
    DWORD GetNowHP() const{return hp;}BOOL IsIgnoreDamage() const{return ignore?TRUE:FALSE;}
    const D3DXVECTOR3& GetPosition() const{return position;}WORD GetBodyRadius() const{return 1;}
};
typedef GLCrow* PGLCROW;
struct SFIELDCROW{PGLCROW pCrow;};
typedef std::vector<SFIELDCROW> ARRAY_CROW;
struct GLLandMan
{
    bool peace,instant,freepk,club,blocked;
    bool m_bGuidBattleMap,m_bGuidBattleMapHall,m_bClubDeathMatchMap,m_bPVPFreePKMap;
    bool m_bPVPTyrannyMap,m_bPVPSchoolWarsMap,m_bPVPCaptureTheFlagMap,m_bPVPEmperiumMap;
    ARRAY_CROW mobs;unsigned detects;
    GLLandMan():peace(false),instant(false),freepk(false),club(false),blocked(false),
        m_bGuidBattleMap(false),m_bGuidBattleMapHall(false),m_bClubDeathMatchMap(false),
        m_bPVPFreePKMap(false),m_bPVPTyrannyMap(false),m_bPVPSchoolWarsMap(false),
        m_bPVPCaptureTheFlagMap(false),m_bPVPEmperiumMap(false),detects(0){}
    BOOL IsPeaceZone() const{return peace;}BOOL IsInstantMap() const{return instant;}
    BOOL IsFreePK() const{return freepk;}BOOL IsClubBattleZone() const{return club;}
    BOOL IsLayerSimpleCollision(const D3DXVECTOR3&,const D3DXVECTOR3&) const{return blocked;}
    PGLCROW GetCrow(DWORD id){for(size_t i=0;i<mobs.size();++i)if(mobs[i].pCrow->m_dwGlobID==id)return mobs[i].pCrow;return NULL;}
    ARRAY_CROW* DetectCROW(const D3DXVECTOR3&,int,DWORD){++detects;return &mobs;}
};
struct GLChar;
struct GLGaeaServer
{
    SMAPNODE map;GLChar* bound;bool m_bEmptyMsg,stopping,hasMap,hasChar;
    GLGaeaServer():bound(NULL),m_bEmptyMsg(false),stopping(false),hasMap(true),hasChar(true){}
    SMAPNODE* FindMapNode(SNATIVEID){return hasMap?&map:NULL;}
    GLChar* GetCharID(DWORD){return hasChar?bound:NULL;}
    GLChar* GetChar(DWORD){return hasChar?bound:NULL;}
    BOOL IsReserveServerStop() const{return stopping;}
};
struct Tests;
struct GLChar
{
    friend struct Tests;
    DWORD m_dwCharID,m_dwGaeaID,user;SNATIVEID m_sMapID;GLLandMan* m_pLandMan;
    D3DXVECTOR3 position;GLGaeaServer* m_pGLGaeaServer;
private:
    std::vector<int> m_sHITARRAY;WORD m_wTARNUM;STARID m_sTARIDS[EMTARGET_NET];STARGETID m_TargetID;
    int m_Action;DWORD flags;bool serverAI,persistent,body,hold;
    bool m_bUsingBot,m_bUsingPremiumBot,m_bSTATE_STUN,m_bPassenger,m_bVehicle;
    DWORD m_dwBotTimeRemaining,m_dwPremiumBotExpiresAt;
    struct HP {WORD wNow;}m_sHP;
    struct Market {bool open;bool IsOpen() const{return open;}}m_sPMarket;
    struct Confront {bool active;bool IsCONFRONTING() const{return active;}}m_sCONFTING;
    struct Move {bool active;void Stop(){active=false;}bool PathIsActive() const{return active;}}m_actorMove;
    SNATIVEID m_sSKILLQUICK[40],m_idACTIVESKILL;
    std::map<DWORD,SCHARSKILL> learned;bool ready,allowSkill,allowAttack,allowMove,longrange;
    unsigned skillCalls,normalCalls,moveCalls,broadcasts,resources;SNATIVEID lastSkill;DWORD capturedSize;
    BOOL BeginMovePath(const D3DXVECTOR3&){++moveCalls;m_actorMove.active=allowMove;m_Action=GLAT_MOVE;return allowMove;}
    HRESULT BeginNormalAttack(int crow,DWORD id,DWORD)
    {++normalCalls;if(!allowAttack)return E_FAIL;m_TargetID=STARGETID(crow,id);m_Action=GLAT_ATTACK;m_sHITARRAY.push_back(1);return S_OK;}
    void TurnAction(int action){m_Action=action;}
    bool IsSkillTargetInRange(const GLSKILL* skill,WORD,GLCrow* target,WORD,D3DXVECTOR3&,D3DXVECTOR3&,const D3DXVECTOR3&) const
    {const D3DXVECTOR3 delta=position-target->position;return D3DXVec3Length(&delta)<=skill->range;}
public:
    GLChar():m_dwCharID(123),m_dwGaeaID(4),user(77),m_sMapID(9,0),m_pLandMan(NULL),m_pGLGaeaServer(NULL),
        m_wTARNUM(0),m_Action(GLAT_IDLE),flags(EM_GETVA_AFTER),serverAI(false),persistent(false),body(true),hold(false),
        m_bUsingBot(true),m_bUsingPremiumBot(false),m_bSTATE_STUN(false),m_bPassenger(false),m_bVehicle(false),
        m_dwBotTimeRemaining(100),m_dwPremiumBotExpiresAt(0),ready(true),allowSkill(true),allowAttack(true),
        allowMove(true),longrange(false),skillCalls(0),normalCalls(0),moveCalls(0),broadcasts(0),resources(100),capturedSize(0)
    {m_sHP.wNow=100;m_sPMarket.open=false;m_sCONFTING.active=false;m_actorMove.active=false;memset(m_sTARIDS,0,sizeof(m_sTARIDS));}
    BOOL FrameMoveOfflineBot(OfflinePlayer::BotCombatState&,const OfflinePlayer::BotConfig&,DWORD);
    void StopOfflineBotCombat(OfflinePlayer::BotCombatState&);
    bool IsServerAI() const{return serverAI;}bool IsRanLifePersistent() const{return persistent;}
    DWORD GetUserID() const{return user;}const D3DXVECTOR3& GetPosition() const{return position;}
    BOOL IsValidBody() const{return body;}BOOL IsSTATE(DWORD mask) const{return (flags&mask)!=0;}
    void SetSTATE(DWORD mask){flags|=mask;}void ReSetSTATE(DWORD mask){flags&=~mask;}DWORD GetSTATE(){return flags;}
    BOOL IsACTION(int action) const{return m_Action==action;}BOOL VALID_HOLD_ITEM() const{return hold;}
    bool IsReActionable(GLCrow* mob){return mob->react;}
    WORD GETBODYRADIUS() const{return 1;}WORD GETATTACKRANGE() const{return 10;}
    BOOL ISLONGRANGE_ARMS() const{return longrange;}float GETSUM_TARRANGE() const{return longrange?50.0f:0.0f;}
    WORD GETSKILLRANGE_APPLY(const GLSKILL& s,WORD) const{return WORD(s.range);}
    WORD GETSKILLRANGE_TAR(const GLSKILL& s) const{return WORD(s.range);}
    float GETATTVELO() const{return 1.0f;}float GETATT_ITEM() const{return 0;}
    SCHARSKILL* GETLEARNED_SKILL(SNATIVEID id){std::map<DWORD,SCHARSKILL>::iterator i=learned.find(id.dwID);return i==learned.end()?NULL:&i->second;}
    int CHECHSKILL(SNATIVEID,int,bool){return ready&&resources?EMSKILL_OK:EMSKILL_FAIL;}
    void SendMsgViewAround(NET_MSG_GENERIC*){++broadcasts;}
    HRESULT MsgReqSkill(NET_MSG_GENERIC* packet)
    {++skillCalls;capturedSize=packet->dwSize;GLMSG::SNETPC_REQ_SKILL* p=(GLMSG::SNETPC_REQ_SKILL*)packet;
        if(!allowSkill||!resources||packet->dwSize!=sizeof(*p)||!p->wTARGET_NUM)return E_FAIL;
        --resources;lastSkill=p->skill_id;m_idACTIVESKILL=p->skill_id;
        m_TargetID=STARGETID(p->targets[0].GETCROW(),p->targets[0].GETID());m_Action=GLAT_SKILL;m_sHITARRAY.push_back(1);return S_OK;}
};
#include "OfflineBotCombat.inl"

static unsigned checks=0;
static void Check(bool ok,const char* label){++checks;if(!ok){fprintf(stderr,"FAIL: %s\n",label);exit(1);}}
struct Fixture
{
    GLLandMan land;GLGaeaServer field;GLCrow mob;GLChar actor;
    OfflinePlayer::BotCombatState state;OfflinePlayer::BotConfig config;
    Fixture(){field.bound=&actor;actor.m_pGLGaeaServer=&field;actor.m_pLandMan=&land;mob.m_pLandMan=&land;
        mob.m_sMapID=actor.m_sMapID;SFIELDCROW v;v.pCrow=&mob;land.mobs.push_back(v);config.barMask=0;}
};
struct Tests
{
    static SNATIVEID AddSkill(Fixture& f,unsigned slot,WORD sub,float range=50)
    {SNATIVEID id(2,sub);GLSKILL s;s.range=range;GLSkillMan::GetInstance().skills[id.dwID]=s;
        SCHARSKILL l;l.sNativeID=id;l.wLevel=0;f.actor.learned[id.dwID]=l;f.actor.m_sSKILLQUICK[slot]=id;return id;}
    static void CheckStopped(Fixture& f)
    {Check(!f.state.initialized&&!f.actor.m_actorMove.active&&f.actor.m_sHITARRAY.empty(),"stop clears controller/path/private hit queue");
        Check(f.actor.m_wTARNUM==0&&f.actor.m_TargetID.dwID==GAEAID_NULL,"stop clears targets");
        for(unsigned i=0;i<EMTARGET_NET;++i)Check(f.actor.m_sTARIDS[i].wID==USHRT_MAX,"stop clears every packed target");}
    static void Run()
    {
        for(DWORD mask=0;mask<32;++mask)for(DWORD radius=49;radius<302;++radius)
        {OfflinePlayer::BotConfig c;c.barMask=mask;c.radius=radius;Check(c.Valid()==(mask<=15&&radius>=50&&radius<=300),"config exact mask/radius bounds");}
        OfflinePlayer::BotConfig c;c.pickup=true;Check(!c.Valid(),"unsupported pickup rejected rather than ignored");
        for(unsigned mask=0;mask<16;++mask){c.pickup=false;c.barMask=mask;for(unsigned slot=0;slot<=40;++slot)
            Check(c.UsesSlot(slot)==(slot<40&&(mask&(1U<<(slot/10)))!=0),"selected authoritative quickslot bar boundaries");}
        {
            Fixture f;Check(f.actor.FrameMoveOfflineBot(f.state,f.config,1000)!=FALSE,"valid human basic bot runs");
            Check(f.actor.normalCalls==1&&!f.actor.skillCalls&&f.actor.m_Action==GLAT_ATTACK,"bar zero uses canonical normal only");
            Check(!f.actor.serverAI&&!f.actor.persistent&&f.actor.resources==100,"no AI conversion or direct resource mutation");
            f.actor.StopOfflineBotCombat(f.state);CheckStopped(f);Check(f.actor.broadcasts>=4,"stop broadcasts cancel/position/action");
        }
        {
            Fixture f;f.actor.flags|=EM_ACT_PEACEMODE;f.actor.FrameMoveOfflineBot(f.state,f.config,1000);
            Check(!f.actor.IsSTATE(EM_ACT_PEACEMODE)&&f.actor.broadcasts==1,"drawn weapon state broadcast before clientless attack");
        }
        {
            Fixture f;f.config.barMask=2;f.mob.position.x=35;SNATIVEID selected=AddSkill(f,10,1);
            AddSkill(f,0,2);Check(f.actor.FrameMoveOfflineBot(f.state,f.config,1000)!=FALSE,"selected second bar skill runs");
            Check(f.actor.skillCalls==1&&f.actor.lastSkill==selected&&f.actor.normalCalls==0,"no disabled-bar or unselected learned skill");
            Check(f.actor.resources==99&&f.actor.capturedSize==sizeof(GLMSG::SNETPC_REQ_SKILL),"canonical stub alone debits; full local packet");
            f.mob.m_dwRanLifeSerial++;f.actor.FrameMoveOfflineBot(f.state,f.config,1001);
            Check(f.actor.m_sHITARRAY.empty()&&f.state.targetID==OfflinePlayer::BOT_INVALID_ID,"incarnation change cancels before throttle");
            Check(f.state.home.x==0&&f.state.initialized,"target loss cannot move the anchor");
        }
        {
            Fixture f;f.config.barMask=1;f.mob.position.x=35;SNATIVEID a=AddSkill(f,0,3),b=AddSkill(f,1,4);
            f.actor.allowSkill=false;f.actor.FrameMoveOfflineBot(f.state,f.config,1000);
            Check(f.actor.skillCalls==1&&f.actor.resources==100&&f.state.cursor==1,"rejected skill advances cursor with no direct debit");
            f.actor.allowSkill=true;f.actor.FrameMoveOfflineBot(f.state,f.config,1100);
            Check(f.actor.lastSkill==b&&f.actor.lastSkill!=a,"failed candidate does not block next ready quickslot");
            f.land.blocked=true;f.actor.FrameMoveOfflineBot(f.state,f.config,1101);
            Check(f.actor.m_sHITARRAY.empty(),"LOS loss cancels before throttle");
        }
        for(unsigned variant=0;variant<6;++variant)
        {
            Fixture f;f.config.barMask=1;SNATIVEID id=AddSkill(f,0,WORD(10+variant));
            GLSKILL& skill=GLSkillMan::GetInstance().skills[id.dwID];
            if(variant==0)f.actor.ready=false;if(variant==1)f.actor.learned.erase(id.dwID);
            if(variant==2)skill.m_sBASIC.emROLE=SKILL::EMROLE_PASSIVE;
            if(variant==3)skill.m_sBASIC.emIMPACT_TAR=TAR_ZONE;
            if(variant==4)skill.m_sBASIC.emIMPACT_SIDE=SIDE_OUR;
            if(variant==5)f.actor.learned[id.dwID].wLevel=SKILL::MAX_LEVEL;
            f.actor.FrameMoveOfflineBot(f.state,f.config,1000);
            Check(!f.actor.skillCalls&&f.actor.normalCalls==1,"canonical readiness/learned/rank/type gate preserves basic fallback");
        }
        {
            Fixture f;f.mob.position.x=80;f.actor.FrameMoveOfflineBot(f.state,f.config,1000);
            Check(f.actor.moveCalls==1&&f.actor.m_actorMove.active,"far target uses canonical nav, no teleport");
            Check(f.actor.position.x==0&&!f.actor.normalCalls&&!f.actor.skillCalls,"approach does not fabricate damage or position");
            f.mob.position.x=8;f.actor.FrameMoveOfflineBot(f.state,f.config,1100);
            Check(!f.actor.m_actorMove.active&&f.actor.normalCalls==1,"in-range target stops path before canonical attack");
        }
        {
            Fixture f;f.mob.position.x=80;f.actor.allowMove=false;f.actor.FrameMoveOfflineBot(f.state,f.config,1000);
            Check(f.state.rejected&&f.state.targetID==OfflinePlayer::BOT_INVALID_ID,"failed nav bounded backoff");
            f.actor.FrameMoveOfflineBot(f.state,f.config,1100);Check(f.actor.moveCalls==1,"failed target not spammed during backoff");
        }
        for(unsigned variant=0;variant<11;++variant)
        {
            Fixture f;if(variant==0)f.mob.crow=CROW_NPC;if(variant==1)f.mob.hp=0;
            if(variant==2)f.mob.valid=false;if(variant==3)f.mob.ignore=true;if(variant==4)f.mob.react=false;
            if(variant==5)f.mob.m_bNpcRecall=true;if(variant==6)f.mob.data.m_sAction.m_dwActFlag=EMCROWACT_BOSS;
            if(variant==7)f.mob.data.sNativeID=SNATIVEID(8,21);if(variant==8)f.mob.m_dwRanLifeSerial=0;
            if(variant==9)f.mob.m_dwGlobID=USHRT_MAX;if(variant==10)f.mob.m_sMapID=SNATIVEID(10,0);
            Check(f.actor.FrameMoveOfflineBot(f.state,f.config,1000)!=FALSE,"no eligible mob remains idle valid session");
            Check(!f.actor.moveCalls&&!f.actor.normalCalls&&!f.actor.skillCalls,"NPC/dead/immune/boss/dummy/recycled/wrong-map excluded");
        }
        {
            Fixture f;GLCrow invalid;invalid.valid=false;invalid.m_pLandMan=&f.land;invalid.m_sMapID=f.actor.m_sMapID;
            SFIELDCROW bad;bad.pCrow=&invalid;f.land.mobs.assign(64,bad);SFIELDCROW good;good.pCrow=&f.mob;f.land.mobs.push_back(good);
            f.actor.FrameMoveOfflineBot(f.state,f.config,1000);Check(!f.actor.normalCalls,"candidate processing bounded to 64 even oversized detector result");
        }
        for(unsigned variant=0;variant<26;++variant)
        {
            Fixture f;f.actor.FrameMoveOfflineBot(f.state,f.config,1000);
            if(variant==0)f.actor.serverAI=true;if(variant==1)f.actor.persistent=true;if(variant==2)f.actor.m_bUsingBot=false;
            if(variant==3)f.actor.m_dwBotTimeRemaining=0;if(variant==4)f.actor.m_bUsingPremiumBot=true;
            if(variant==5)f.actor.flags|=EM_ACT_DIE;if(variant==6)f.actor.m_sHP.wNow=0;
            if(variant==7)f.actor.flags|=EM_REQ_LOGOUT;if(variant==8)f.actor.flags|=EM_ACT_WAITING;
            if(variant==9)f.actor.m_bVehicle=true;if(variant==10)f.actor.m_bPassenger=true;
            if(variant==11)f.actor.hold=true;if(variant==12)f.actor.m_sPMarket.open=true;
            if(variant==13)f.actor.m_sCONFTING.active=true;if(variant==14)f.actor.flags&=~DWORD(EM_GETVA_AFTER);
            if(variant==15)f.actor.m_sMapID=SNATIVEID(11,0);if(variant==16)++f.actor.user;
            if(variant==17)++f.actor.m_dwCharID;if(variant==18)++f.actor.m_dwGaeaID;
            if(variant==19)f.field.bound=NULL;if(variant==20)f.actor.position.x=100;
            if(variant==21)f.field.stopping=true;if(variant==22)f.field.m_bEmptyMsg=true;
            if(variant==23)f.config.pickup=true;if(variant==24)f.config.barMask=16;
            if(variant==25)f.config.radius=100;
            Check(f.actor.FrameMoveOfflineBot(f.state,f.config,1001)==FALSE,"hard owner/time/zone/config failure stops before throttle");CheckStopped(f);
        }
        for(unsigned variant=0;variant<25;++variant)
        {
            Fixture f;bool* flags[]={&f.field.map.bPeaceZone,&f.field.map.bInstantMap,&f.field.map.bBattleZone,
                &f.field.map.bCDMZone,&f.field.map.bClubBattleZone,&f.field.map.bFreePK,&f.field.map.bPKZone,&f.field.map.bPKMap,
                &f.field.map.bPVPTyrannyZone,&f.field.map.bPVPSchoolWarsZone,&f.field.map.bPVPCaptureTheFlagZone,&f.field.map.bPVPEmperiumZone,
                &f.land.peace,&f.land.instant,&f.land.freepk,&f.land.club,&f.land.m_bGuidBattleMap,&f.land.m_bGuidBattleMapHall,
                &f.land.m_bClubDeathMatchMap,&f.land.m_bPVPFreePKMap,&f.land.m_bPVPTyrannyMap,&f.land.m_bPVPSchoolWarsMap,
                &f.land.m_bPVPCaptureTheFlagMap,&f.land.m_bPVPEmperiumMap};
            if(variant<24)*flags[variant]=true;else f.field.map.bBotCardEnable=false;
            Check(f.actor.FrameMoveOfflineBot(f.state,f.config,1000)==FALSE,"runtime and map metadata both enforce PvE bot restrictions");
        }
        {
            Fixture f;f.actor.FrameMoveOfflineBot(f.state,f.config,0xffffffc0UL);
            f.actor.m_bSTATE_STUN=true;f.actor.FrameMoveOfflineBot(f.state,f.config,0xffffffc1UL);
            Check(f.actor.m_sHITARRAY.empty(),"stun cancels pending hits even inside wrapped throttle");
            unsigned before=f.actor.broadcasts;f.actor.FrameMoveOfflineBot(f.state,f.config,0xffffffc2UL);
            Check(f.actor.broadcasts==before,"sustained stun does not spam cancel broadcasts");
            f.actor.m_bSTATE_STUN=false;f.actor.FrameMoveOfflineBot(f.state,f.config,35);Check(f.actor.normalCalls==1,"wrapped deadline not yet due");
            f.actor.FrameMoveOfflineBot(f.state,f.config,36);Check(f.actor.normalCalls==2,"wrapped deadline runs when due");
        }
        {
            Fixture f;f.actor.m_bUsingPremiumBot=true;f.actor.m_dwBotTimeRemaining=0;
            f.actor.m_dwPremiumBotExpiresAt=DWORD(time(NULL))+60;
            Check(f.actor.FrameMoveOfflineBot(f.state,f.config,1000)!=FALSE,"valid premium clock independent from normal balance");
        }
    }
};
int main(){Tests::Run();printf("Offline human Bot combat actual module: PASS (%u checks), pointer=%lu; canonical effects/transport/SQL are mocked, no live game\n",checks,(unsigned long)sizeof(void*));return 0;}
