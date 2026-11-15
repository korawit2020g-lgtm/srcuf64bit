// Actual request builder, native range function and support-range wrapper.
// Actor/world/collision ports are mocked; native enums and wire cap extracted.
#include <map>
#include <vector>
#include <algorithm>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <limits.h>
typedef unsigned long DWORD;typedef unsigned short WORD;typedef __int64 LONGLONG;typedef int BOOL;
const int TRUE=1,FALSE=0;const int GLAT_MOVE=2;const WORD USHRT_MAX_VALUE=65535;
#include "MobNativeEnums.inc"
#include "../Lib_Client/G-Logic/RanLife/RanLifePilot.h"
#include "../Lib_Client/G-Logic/RanLife/RanLifeMobTargetPolicy.h"
struct D3DXVECTOR3
{
    float x,y,z;D3DXVECTOR3(float a=0,float b=0,float c=0):x(a),y(b),z(c){}
    D3DXVECTOR3 operator-(const D3DXVECTOR3& b)const{return D3DXVECTOR3(x-b.x,y-b.y,z-b.z);}
};
float D3DXVec3Length(const D3DXVECTOR3* p){return float(sqrt(double(p->x)*p->x+double(p->y)*p->y+double(p->z)*p->z));}
float D3DXToRadian(WORD degrees){return float(degrees)*3.14159265358979323846f/180.0f;}
float DXGetThetaYFromDirection(const D3DXVECTOR3& a,const D3DXVECTOR3& b)
{return float(atan2(double(a.z)*b.x-double(a.x)*b.z,double(a.x)*b.x+double(a.z)*b.z));}
struct SNATIVEID{DWORD dwID;SNATIVEID(DWORD id=27):dwID(id){}bool operator==(const SNATIVEID& b)const{return dwID==b.dwID;}};
namespace SKILL
{
    enum{MAX_LEVEL=9,EMROLE_NORMAL=0};
    struct CDATA_LVL{WORD wTARNUM,wAPPLYNUM,wPIERCENUM,wAPPLYANGLE;CDATA_LVL():wTARNUM(24),wAPPLYNUM(1),wPIERCENUM(23),wAPPLYANGLE(90){}};
}
struct GLSKILL
{
    struct Basic{DWORD dwMAXLEVEL;int emROLE;EMIMPACT_SIDE emIMPACT_SIDE;EMIMPACT_TAR emIMPACT_TAR;EMIMPACT_REALM emIMPACT_REALM;SNATIVEID sNATIVEID;
        Basic():dwMAXLEVEL(9),emROLE(0),emIMPACT_SIDE(SIDE_ENEMY),emIMPACT_TAR(TAR_SPEC),emIMPACT_REALM(REALM_ZONE),sNATIVEID(77){}}m_sBASIC;
    struct Apply{SKILL::CDATA_LVL sDATA_LVL[9];}m_sAPPLY;
};
namespace GLMSG
{
    struct SNETPC_REQ_SKILL
    {
        struct Header{DWORD dwSize;Header():dwSize(0){}}nmg;
        struct Target{EMCROW crow;DWORD id;EMCROW GETCROW()const{return crow;}DWORD GETID()const{return id;}}sTARGET_IDS[EMTARGET_NET];
        WORD wTARGET_NUM,wBodyRadius,wAttRange,wSkillRangeApply,wSkillRangeTar;float fSum_TarRange,fAttVelo,fAttVeloItem;
        SNATIVEID skill_id;D3DXVECTOR3 vTARPOS;
        SNETPC_REQ_SKILL():wTARGET_NUM(0),wBodyRadius(0),wAttRange(0),wSkillRangeApply(0),wSkillRangeTar(0),fSum_TarRange(0),fAttVelo(0),fAttVeloItem(0){}
        BOOL ADDTARGET(EMCROW crow,DWORD id){if(wTARGET_NUM==EMTARGET_NET)return FALSE;sTARGET_IDS[wTARGET_NUM].crow=crow;sTARGET_IDS[wTARGET_NUM++].id=id;nmg.dwSize=DWORD(sizeof(*this)-(EMTARGET_NET-wTARGET_NUM)*sizeof(Target));return TRUE;}
    };
}
class GLGaeaServer;class GLCrow;
struct CrowEntry{GLCrow* pCrow;explicit CrowEntry(GLCrow* p=NULL):pCrow(p){}};
typedef std::vector<CrowEntry> ARRAY_CROW;
struct GLLandMan
{
    std::map<DWORD,GLCrow*> mobs;ARRAY_CROW candidates;unsigned queries;DWORD requestedMax;bool blocked,overLimit;
    GLLandMan():queries(0),requestedMax(0),blocked(false),overLimit(false){}
    GLCrow* GetCrow(DWORD id){std::map<DWORD,GLCrow*>::iterator i=mobs.find(id);return i==mobs.end()?NULL:i->second;}
    bool IsLayerSimpleCollision(const D3DXVECTOR3&,const D3DXVECTOR3&)const{return blocked;}
    ARRAY_CROW* DetectCROW(const D3DXVECTOR3&,int,DWORD maximum)
    {++queries;requestedMax=maximum;return &candidates;}
};
struct GLACTOR
{
    D3DXVECTOR3 position;WORD body;bool moving;
    GLACTOR():body(3),moving(false){}virtual ~GLACTOR(){}
    const D3DXVECTOR3& GetPosition()const{return position;}WORD GetBodyRadius()const{return body;}bool IsAction(int action)const{return moving && action==GLAT_MOVE;}
};
class GLCrow:public GLACTOR
{
public:
    DWORD m_dwGlobID,m_dwRanLifeSerial,hp;GLLandMan* m_pLandMan;bool eligible,alive;EMCROW kind;unsigned checks;
    GLCrow(DWORD id=1,float x=20,float z=0):m_dwGlobID(id),m_dwRanLifeSerial(1),hp(100),m_pLandMan(NULL),eligible(true),alive(true),kind(CROW_MOB),checks(0){position=D3DXVECTOR3(x,0,z);}
    EMCROW GetCrow()const{return kind;}bool IsValidBody()const{return alive;}DWORD GetNowHP()const{return hp;}
    bool IsRanLifeTarget(DWORD){++checks;return eligible;}
};
class GLChar:public GLACTOR
{
public:
    D3DXVECTOR3& m_vPos;
    DWORD m_dwCharID,m_dwGaeaID,user;GLGaeaServer* field;GLLandMan* m_pLandMan;SNATIVEID m_sMapID;
    bool persistent,ready,held,branch,binding;char lease[37];WORD apply,range;int pierce;
    GLChar():m_vPos(position),m_dwCharID(20050),m_dwGaeaID(50),user(20050),field(NULL),m_pLandMan(NULL),persistent(true),ready(true),held(false),branch(true),binding(true),apply(50),range(80),pierce(0)
    {body=5;strcpy_s(lease,"11111111-2222-3333-4444-555555555555");}
    bool IsRanLifePersistent()const{return persistent;}DWORD GetRanLifeUserNum()const{return user;}DWORD GetUserID()const{return user;}
    const char* GetRanLifeLeaseToken()const{return lease;}GLGaeaServer* GetRanLifeFieldServer()const{return field;}
    bool CanRunRanLifeHunt()const{return ready;}bool VALID_HOLD_ITEM()const{return held;}bool IsReActionable(GLCrow*)const{return true;}
    float GETSUM_TARRANGE()const{return 0;}WORD GETBODYRADIUS()const{return body;}WORD GETATTACKRANGE()const{return 10;}
    WORD GETSKILLRANGE_APPLY(const GLSKILL&,WORD)const{return apply;}WORD GETSKILLRANGE_TAR(const GLSKILL&)const{return range;}
    float GETATTVELO()const{return 1;}float GETATT_ITEM()const{return 1;}int GETSUM_PIERCE()const{return pierce;}
    bool IsSkillTargetInRange(const GLSKILL*,WORD,GLACTOR*,WORD,D3DXVECTOR3&,D3DXVECTOR3&,const D3DXVECTOR3&)const;
    bool IsRanLifeSupportTargetInRange(const GLSKILL*,WORD,GLACTOR*,WORD,const D3DXVECTOR3&)const;
};
class GLGaeaServer
{
public:
    GLChar actor;GLLandMan land,other;bool bounds;RanLife::Point home;DWORD radius;
    GLGaeaServer():bounds(true),radius(300){actor.field=this;actor.m_pLandMan=&land;}
    GLChar* GetCharID(DWORD id){return actor.m_dwCharID==id?&actor:NULL;}GLChar* GetChar(DWORD gaea){return actor.m_dwGaeaID==gaea?&actor:NULL;}
    GLLandMan* GetByMapID(SNATIVEID id){return id.dwID==27?&land:&other;}
    bool GetRanLifeMobSkillBounds(DWORD id,DWORD gaea,RanLife::Key& key,RanLife::Point& origin,DWORD& out)const
    {if(!bounds || id!=actor.m_dwCharID || gaea!=actor.m_dwGaeaID)return false;key=RanLife::Key(id,1);origin=home;out=radius;return true;}
    void Add(GLCrow& mob){mob.m_pLandMan=&land;land.mobs[mob.m_dwGlobID]=&mob;land.candidates.push_back(CrowEntry(&mob));}
};
namespace RanLife
{
    bool SkillMetadataFinite(float value){return MobTargetFinite(value);}
    bool HunterSkillBranchAllowed(const GLChar& actor,const GLSKILL*){return actor.branch;}
    bool HasHunterFieldStateBinding(const GLChar& actor){return actor.binding;}
}
#include "MobNativeRangeUnderTest.inc"
#include "MobRangeBridgeUnderTest.inc"
namespace RanLife{
#include "MobPreparePrimaryUnderTest.inc"
}
#include "MobTargetsUnderTest.inc"
static unsigned assertions=0;
#define CHECK(value) do{++assertions;if(!(value)){printf("FAIL %d: %s\n",__LINE__,#value);exit(1);}}while(0)
static bool Has(const GLMSG::SNETPC_REQ_SKILL& request,DWORD id)
{for(WORD i=0;i<request.wTARGET_NUM;++i)if(request.sTARGET_IDS[i].GETID()==id)return true;return false;}
static bool Build(GLGaeaServer& field,GLCrow& primary,GLSKILL& skill,GLMSG::SNETPC_REQ_SKILL& request)
{return RanLife::PrepareHunterMobSkillRequest(field,field.actor,skill,8,primary,request);}
static void TestNativeShapes()
{
    CHECK(EMTARGET_NET==24);
    for(int shape=0;shape<6;++shape)
    {
        GLGaeaServer field;GLSKILL skill;GLCrow primary(1,20),near(2,30,2),side(3,0,30),behind(4,-20),far(5,150);field.Add(primary);field.Add(near);field.Add(side);field.Add(behind);field.Add(far);
        if(shape==0)skill.m_sBASIC.emIMPACT_REALM=REALM_SELF;
        if(shape==1){primary.position.x=80;near.position.x=90;}
        if(shape==2)skill.m_sBASIC.emIMPACT_TAR=TAR_SELF;
        if(shape==3)skill.m_sBASIC.emIMPACT_REALM=REALM_FANWIZE;
        if(shape==4)skill.m_sBASIC.emIMPACT_TAR=TAR_SELF_TOSPEC;
        if(shape==5){skill.m_sBASIC.emIMPACT_TAR=TAR_ZONE;primary.position.x=80;near.position.x=90;}
        GLMSG::SNETPC_REQ_SKILL request;CHECK(Build(field,primary,skill,request));CHECK(request.sTARGET_IDS[0].GETID()==1 && request.nmg.dwSize==sizeof(request));
        if(shape==0)CHECK(request.wTARGET_NUM==1 && !field.land.queries);
        if(shape==1 || shape==5)CHECK(Has(request,2) && !Has(request,3) && !Has(request,4));
        if(shape==2)CHECK(Has(request,2) && Has(request,3) && Has(request,4) && request.vTARPOS.x==0);
        if(shape==3)CHECK(Has(request,2) && !Has(request,3) && !Has(request,4));
        if(shape==4)CHECK(Has(request,2) && !Has(request,3) && !Has(request,4));
        CHECK(!Has(request,5));
    }
}
static void TestLineAndCaps()
{
    CHECK(RanLife::MobSegmentBodyHit(0,0,60,0,30,3,3));CHECK(!RanLife::MobSegmentBodyHit(0,0,60,0,30,3.01f,3));
    CHECK(RanLife::MobSegmentBodyHit(0,0,60,0,63,0,3));CHECK(!RanLife::MobSegmentBodyHit(0,0,60,0,63.01f,0,3));
    CHECK(!RanLife::MobSegmentBodyHit(0,0,60,0,-4,0,3));CHECK(!RanLife::MobSegmentBodyHit(0,0,0,0,0,0,3));
    GLGaeaServer field;GLSKILL skill;skill.m_sBASIC.emIMPACT_TAR=TAR_SELF_TOSPEC;skill.m_sAPPLY.sDATA_LVL[8].wPIERCENUM=1;field.actor.pierce=1;
    GLCrow primary(1,20),a(2,30,3),b(3,63),c(4,40),side(5,30,4);field.Add(primary);field.Add(side);field.Add(b);field.Add(c);field.Add(a);
    GLMSG::SNETPC_REQ_SKILL request;CHECK(Build(field,primary,skill,request));CHECK(request.wTARGET_NUM==3 && Has(request,2) && Has(request,4) && !Has(request,5));
    field.actor.pierce=10;GLMSG::SNETPC_REQ_SKILL more;CHECK(Build(field,primary,skill,more) && Has(more,3));
    primary.position=D3DXVECTOR3();GLMSG::SNETPC_REQ_SKILL zero;CHECK(!Build(field,primary,skill,zero));
    GLGaeaServer crowded;GLSKILL area;GLCrow first(1,20);crowded.Add(first);std::vector<GLCrow> mobs;
    for(unsigned i=0;i<300;++i)mobs.push_back(GLCrow(i+2,20.0f+float(i)*0.01f));
    for(unsigned i=0;i<mobs.size();++i)crowded.Add(mobs[i]);
    area.m_sAPPLY.sDATA_LVL[8].wTARNUM=65535;area.m_sAPPLY.sDATA_LVL[8].wAPPLYNUM=9;
    GLMSG::SNETPC_REQ_SKILL cap;CHECK(Build(crowded,first,area,cap));CHECK(cap.wTARGET_NUM==24 && crowded.land.requestedMax==256);
    for(unsigned i=255;i<mobs.size();++i)CHECK(mobs[i].checks==0);
    for(WORD i=0;i<cap.wTARGET_NUM;++i)for(WORD j=0;j<i;++j)CHECK(cap.sTARGET_IDS[i].GETID()!=cap.sTARGET_IDS[j].GETID());
}
static void TestFences()
{
    for(int deny=0;deny<15;++deny)
    {
        GLGaeaServer field;GLSKILL skill;GLCrow primary;field.Add(primary);
        if(deny==0)field.actor.persistent=false;if(deny==1)field.actor.branch=false;if(deny==2)field.actor.binding=false;
        if(deny==3)field.actor.held=true;if(deny==4)field.actor.user=1;if(deny==5)field.actor.lease[0]=0;
        if(deny==6)field.bounds=false;if(deny==7)primary.m_dwRanLifeSerial=0;if(deny==8)primary.eligible=false;
        if(deny==9)primary.kind=CROW_NPC;if(deny==10)primary.hp=0;if(deny==11)field.land.blocked=true;
        if(deny==12)primary.position.x=301;if(deny==13)skill.m_sBASIC.emIMPACT_REALM=REALM_KEEP_ZONE;
        if(deny==14)field.actor.position.x=301;
        GLMSG::SNETPC_REQ_SKILL request;CHECK(!Build(field,primary,skill,request));
    }
    GLGaeaServer field;GLSKILL skill;GLCrow primary,bad(2,25),good(3,30);field.Add(primary);field.Add(bad);field.Add(good);bad.eligible=false;
    field.land.candidates.push_back(CrowEntry(&good));GLMSG::SNETPC_REQ_SKILL request;CHECK(Build(field,primary,skill,request));CHECK(request.wTARGET_NUM==2 && Has(request,3) && !Has(request,2));
    GLMSG::SNETPC_REQ_SKILL rank;CHECK(!RanLife::PrepareHunterMobSkillRequest(field,field.actor,skill,9,primary,rank));
}
int main(){TestNativeShapes();TestLineAndCaps();TestFences();printf("PASS actual mob target builder/native geometry checks=%u pointer-bytes=%u; world/actor ports mocked\n",assertions,unsigned(sizeof(void*)));return 0;}
