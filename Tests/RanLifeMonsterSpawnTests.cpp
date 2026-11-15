#include "../Lib_Client/G-Logic/RanLife/RanLifeMode.h"
#include "../Lib_Client/G-Logic/RanLife/RanLifeAdmissionPolicy.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h>
#include <limits>
#include <string>
#include <vector>

using namespace RanLife;
typedef unsigned long DWORD;
typedef unsigned short WORD;
typedef int BOOL;
const BOOL FALSE=0,TRUE=1;
const DWORD MAXCROW=512;
const int CROW_MOB=1,CROW_NPC=2,EMNPC_TYPE_NORMAL=0,EMCROWACT_BOSS=8;
namespace GLCONST_CHAR { static WORD wBODYRADIUS=4; }
static unsigned int checks=0;
static void Check(bool value,const char* label)
{ ++checks; if(!value){fprintf(stderr,"FAIL: %s\n",label);exit(1);} }
struct D3DXVECTOR3
{
    float x,y,z;
    D3DXVECTOR3(float a=0,float b=0,float c=0):x(a),y(b),z(c){}
    D3DXVECTOR3 operator+(const D3DXVECTOR3& p)const{return D3DXVECTOR3(x+p.x,y+p.y,z+p.z);}
    D3DXVECTOR3 operator-(const D3DXVECTOR3& p)const{return D3DXVECTOR3(x-p.x,y-p.y,z-p.z);}
};
static float D3DXVec3LengthSq(const D3DXVECTOR3* p){return p->x*p->x+p->y*p->y+p->z*p->z;}
#pragma warning(push)
#pragma warning(disable:4201)
struct SNATIVEID
{
    union { struct { WORD wMainID,wSubID; }; UInt32 dwID; };
    SNATIVEID(WORD main=0,WORD sub=0):dwID(UInt32(main)|(UInt32(sub)<<16)){}
    bool operator!=(const SNATIVEID& id)const{return dwID!=id.dwID;}
};
#pragma warning(pop)
struct GLLandMan;
struct CrowData
{
    SNATIVEID sNativeID;
    int m_emNPCType;
    struct Action { DWORD m_dwActFlag; Action():m_dwActFlag(0){} } m_sAction;
    CrowData():m_emNPCType(EMNPC_TYPE_NORMAL){}
};
struct GLCrow
{
    GLLandMan* m_pLandMan;
    DWORD m_dwRanLifeSerial;
    CrowData data;
    CrowData* m_pCrowData;
    bool m_bNpcRecall,alive,immune;
    int type;
    DWORD hp;
    WORD body;
    D3DXVECTOR3 position;
    GLCrow():m_pLandMan(NULL),m_dwRanLifeSerial(1),m_pCrowData(&data),
        m_bNpcRecall(false),alive(true),immune(false),type(CROW_MOB),hp(10),body(3){}
    int GetCrow(){return type;}
    bool IsValidBody(){return alive;}
    DWORD GetNowHP(){return hp;}
    bool IsIgnoreDamage(){return immune;}
    WORD GetBodyRadius(){return body;}
    const D3DXVECTOR3& GetPosition(){return position;}
};
typedef GLCrow* PGLCROW;
struct NavigationMesh
{
    bool ground,visible,cellValid;
    float height,projectionOffset,projectionScale;
    DWORD probes;
    D3DXVECTOR3 last;
    GLCrow* mutateSerial;
    NavigationMesh():ground(true),visible(true),cellValid(true),height(0),
        projectionOffset(0),projectionScale(1),probes(0),mutateSerial(NULL){}
    DWORD FindClosestCell(const D3DXVECTOR3&){return 0;}
    void* GetCell(DWORD){return cellValid?this:NULL;}
    void IsCollision(D3DXVECTOR3& upper,D3DXVECTOR3&,D3DXVECTOR3& result,DWORD& cell,BOOL& hit)
    {
        ++probes; hit=ground?TRUE:FALSE;cell=0;
        last=result=D3DXVECTOR3(upper.x*projectionScale+projectionOffset,height,upper.z*projectionScale);
        if(mutateSerial)++mutateSerial->m_dwRanLifeSerial;
    }
    bool LineOfSightTest(DWORD,const D3DXVECTOR3&,DWORD,const D3DXVECTOR3&){return visible;}
};
struct MapAxis
{
    void Convert2MapPos(float x,float z,int& mx,int& my)
    {mx=int(floor(x/50));my=int(floor(z/50));}
};
struct GLLandMan
{
    NavigationMesh mesh;MapAxis axis;
    bool instant,club,wall,nav;
    bool m_bGuidBattleMap,m_bClubDeathMatchMap,m_bPVPFreePKMap;
    bool m_bPVPTyrannyMap,m_bPVPSchoolWarsMap,m_bPVPCaptureTheFlagMap,m_bPVPEmperiumMap;
    PGLCROW mobs[MAXCROW];
    DWORD reads;
    GLLandMan():instant(false),club(false),wall(false),nav(true),
        m_bGuidBattleMap(false),m_bClubDeathMatchMap(false),m_bPVPFreePKMap(false),
        m_bPVPTyrannyMap(false),m_bPVPSchoolWarsMap(false),
        m_bPVPCaptureTheFlagMap(false),m_bPVPEmperiumMap(false),reads(0)
    {for(DWORD i=0;i<MAXCROW;++i)mobs[i]=NULL;}
    NavigationMesh* GetNavi(){return nav?&mesh:NULL;}
    bool IsInstantMap(){return instant;}
    bool IsClubBattleZone(){return club;}
    bool IsLayerSimpleCollision(const D3DXVECTOR3&,const D3DXVECTOR3&){return wall;}
    MapAxis& GetMapAxisInfo(){return axis;}
    PGLCROW GetCrow(DWORD id){++reads;return id<MAXCROW?mobs[id]:NULL;}
    void Add(GLCrow& mob,DWORD id){mobs[id]=&mob;mob.m_pLandMan=this;}
};
struct GLChar
{
    DWORD m_dwCharID;SNATIVEID m_sMapID;D3DXVECTOR3 position;
    bool persistent;NavigationMesh* followProbe;float followOffset;
    GLChar():m_dwCharID(190),m_sMapID(8,2),persistent(false),followProbe(NULL),followOffset(0){}
    bool IsRanLifePersistent(){return persistent;}
    D3DXVECTOR3 GetPosition(){return followProbe?followProbe->last+D3DXVECTOR3(followOffset,0,0):position;}
};
typedef GLChar* PGLCHAR;
struct GLGaeaServer
{
    GLLandMan land;bool present;SNATIVEID localMap;std::vector<PGLCHAR> actors;
    GLGaeaServer():present(true),localMap(8,2){}
    GLLandMan* GetByMapID(const SNATIVEID& id){return present&&!(id!=localMap)?&land:NULL;}
    DWORD GetMaxClient(){return DWORD(actors.size());}
    PGLCHAR GetChar(DWORD slot){return actors[slot];}
};
struct CConsoleMessage
{
    std::string last;
    static CConsoleMessage* GetInstance(){static CConsoleMessage value;return &value;}
    void Write(const char* format,...)
    {char buffer[1024];va_list args;va_start(args,format);vsnprintf(buffer,sizeof(buffer),format,args);va_end(args);last=buffer;}
};
#include "RanLifeMonsterSpawnUnderTest.inc"

static bool Place(GLGaeaServer& field,Point& point,UInt32 user=20050,UInt32 radius=150)
{UInt32 seed=12345;return ResolveMonsterSpawn(field,field.localMap.dwID,user,radius,seed,point);}
static bool Logged(const char* text)
{return CConsoleMessage::GetInstance()->last.find(text)!=std::string::npos;}

int main()
{
    Point point(900,900,900);
    GLGaeaServer empty;
    Check(!Place(empty,point)&&Logged("reason=no-live-monsters"),"empty map rejects without gate fallback");
    Check(point.x==900&&point.y==900&&point.z==900,"failed resolver does not alter output");
    GLCrow npc;empty.land.Add(npc,0);npc.type=CROW_NPC;
    Check(!Place(empty,point),"NPC-only map rejected");
    GLCrow beyond;empty.land.Add(beyond,300);
    Check(Place(empty,point)&&Logged("mob=300"),"live monster beyond first 64 retained");
    Check(Logged("map=8/2")&&Logged("minimap=")&&Logged("pos=("),"exact main/sub and coordinates logged");
    const Point anchor(beyond.position.x,beyond.position.y,beyond.position.z);
    Check(point.IsValid()&&point.DistanceSquared(anchor)>=225&&point.DistanceSquared(anchor)<=6401,
        "spawn near monster but outside its body");
    Check(empty.land.reads>=MAXCROW*3,"each request scans complete monster catalogue");

    GLGaeaServer eligibility;GLCrow mob;eligibility.land.Add(mob,77);
    mob.alive=false;Check(!Place(eligibility,point),"dead body excluded");mob.alive=true;
    mob.hp=0;Check(!Place(eligibility,point),"zero HP excluded");mob.hp=10;
    mob.immune=true;Check(!Place(eligibility,point),"immune monster excluded");mob.immune=false;
    mob.m_dwRanLifeSerial=0;Check(!Place(eligibility,point),"missing incarnation excluded");mob.m_dwRanLifeSerial=1;
    mob.data.m_emNPCType=7;Check(!Place(eligibility,point),"event/NPC subtype excluded");mob.data.m_emNPCType=0;
    mob.data.m_sAction.m_dwActFlag=EMCROWACT_BOSS;Check(!Place(eligibility,point),"boss excluded");mob.data.m_sAction.m_dwActFlag=0;
    mob.m_bNpcRecall=true;Check(!Place(eligibility,point),"recalled NPC excluded");mob.m_bNpcRecall=false;
    mob.m_pCrowData=NULL;Check(!Place(eligibility,point),"missing crow data excluded");mob.m_pCrowData=&mob.data;
    mob.m_pLandMan=&empty.land;Check(!Place(eligibility,point),"different land binding excluded");mob.m_pLandMan=&eligibility.land;
    mob.position.x=std::numeric_limits<float>::quiet_NaN();Check(!Place(eligibility,point),"NaN mob position excluded");mob.position.x=0;
    mob.data.sNativeID=SNATIVEID(8,21);
    Check(!Place(eligibility,point),"training dummy is not a spawn source");
    mob.data.sNativeID=SNATIVEID(8,20);
    Check(Place(eligibility,point),"nearby native ID is not accidentally excluded");
    mob.data.sNativeID=SNATIVEID(9,21);
    Check(Place(eligibility,point),"matching sub-ID in another family remains eligible");
    mob.data.sNativeID=SNATIVEID();
    Check(Place(eligibility,point),"ordinary damageable monster admitted");

    eligibility.present=false;Check(!Place(eligibility,point),"nonlocal map rejected");eligibility.present=true;
    UInt32 seed=1;
    Check(!ResolveMonsterSpawn(eligibility,SNATIVEID(8,0).dwID,20050,150,seed,point),"different submap not silently used");
    Check(!ResolveMonsterSpawn(eligibility,0xFFFFFFFFU,20050,150,seed,point),"map sentinel invalid");
    Check(!Place(eligibility,point,20050,49)&&!Place(eligibility,point,20050,301),"radius bounds enforced");
    eligibility.land.nav=false;Check(!Place(eligibility,point),"missing navmesh rejected");eligibility.land.nav=true;
    bool* forbidden[]={&eligibility.land.instant,&eligibility.land.club,&eligibility.land.m_bGuidBattleMap,
        &eligibility.land.m_bClubDeathMatchMap,&eligibility.land.m_bPVPFreePKMap,
        &eligibility.land.m_bPVPTyrannyMap,&eligibility.land.m_bPVPSchoolWarsMap,
        &eligibility.land.m_bPVPCaptureTheFlagMap,&eligibility.land.m_bPVPEmperiumMap};
    for(unsigned int i=0;i<sizeof(forbidden)/sizeof(forbidden[0]);++i)
    {*forbidden[i]=true;Check(!Place(eligibility,point),"PvP/event/instance map excluded");*forbidden[i]=false;}
    Check(Place(eligibility,point),"ordinary and peace-school map remains eligible");

    NavigationMesh& mesh=eligibility.land.mesh;
    mesh.probes=0;mesh.ground=false;
    Check(!Place(eligibility,point)&&mesh.probes==128,"no-ground placement has bounded 128 attempts");mesh.ground=true;
    mesh.visible=false;Check(!Place(eligibility,point),"navmesh LOS wall rejected");mesh.visible=true;
    eligibility.land.wall=true;Check(!Place(eligibility,point),"layer wall rejected");eligibility.land.wall=false;
    mesh.cellValid=false;Check(!Place(eligibility,point),"invalid navcell rejected");mesh.cellValid=true;
    mesh.height=20;Check(!Place(eligibility,point),"different floor rejected");mesh.height=0;
    mesh.height=std::numeric_limits<float>::quiet_NaN();Check(!Place(eligibility,point),"NaN ground rejected");mesh.height=0;
    mesh.projectionOffset=500;Check(!Place(eligibility,point),"collision cannot project to distant floor");mesh.projectionOffset=0;
    mesh.height=8;mesh.projectionScale=0;mesh.projectionOffset=14;
    Check(!Place(eligibility,point),"vertical floor difference cannot mask overlapping horizontal bodies");
    mesh.height=0;mesh.projectionScale=1;mesh.projectionOffset=0;
    mesh.mutateSerial=&mob;mesh.probes=0;
    Check(!Place(eligibility,point)&&mesh.probes==1,"incarnation rechecked after projection");mesh.mutateSerial=NULL;

    GLChar human;human.followProbe=&mesh;eligibility.actors.push_back(&human);
    mesh.probes=0;Check(!Place(eligibility,point)&&mesh.probes==128,"human occupancy respected with bounded retries");
    human.m_sMapID=SNATIVEID(9,2);Check(Place(eligibility,point),"other-map actor does not occupy candidate");
    human.m_sMapID=eligibility.localMap;human.m_dwCharID=20050;human.persistent=true;
    Check(Place(eligibility,point),"own persistent actor ignored during respawn");
    human.persistent=false;Check(!Place(eligibility,point),"human with same number not treated as own AI");
    human.followOffset=15;
    Check(Place(eligibility,point),"default body radius allows separated 15-unit neighbor");
    GLCONST_CHAR::wBODYRADIUS=10;
    Check(!Place(eligibility,point),"configured larger body radius expands actor separation");
    human.followOffset=23;Check(Place(eligibility,point),"configured body clearance allows sufficient separation");
    Check(point.x*point.x+point.z*point.z>=441,"configured character body enlarges monster clearance");
    GLCONST_CHAR::wBODYRADIUS=4;

    GLGaeaServer spread;GLCrow clusters[4];
    clusters[0].position=D3DXVECTOR3(0,0,0);clusters[1].position=D3DXVECTOR3(1000,0,0);
    clusters[2].position=D3DXVECTOR3(0,0,1000);clusters[3].position=D3DXVECTOR3(-1000,0,-1000);
    for(DWORD i=0;i<4;++i)spread.land.Add(clusters[i],100+i);
    GLChar population[50];unsigned int hits[4]={0,0,0,0};unsigned int positive=0,negative=0;
    for(unsigned int actor=0;actor<50;++actor)
    {
        Check(Place(spread,point,20050+actor),"50 deployments fit across monster clusters");
        unsigned int selected=4;
        for(unsigned int cluster=0;cluster<4;++cluster)
        {
            const Point center(clusters[cluster].position.x,0,clusters[cluster].position.z);
            if(point.DistanceSquared(center)<6500){selected=cluster;break;}
        }
        Check(selected<4,"every spawn stays near a real monster cluster");++hits[selected];
        if(point.x>clusters[selected].position.x)++positive;else ++negative;
        for(unsigned int prior=0;prior<actor;++prior)
        {
            const D3DXVECTOR3& at=population[prior].position;
            Check(point.DistanceSquared(Point(at.x,at.y,at.z))>=144,"all AI placements separated");
        }
        population[actor].m_dwCharID=20050+actor;population[actor].m_sMapID=spread.localMap;
        population[actor].persistent=true;population[actor].position=D3DXVECTOR3(point.x,point.y,point.z);
        spread.actors.push_back(&population[actor]);
    }
    for(unsigned int cluster=0;cluster<4;++cluster)Check(hits[cluster]>0,"random distribution visits each monster cluster");
    Check(positive>5&&negative>5,"offsets scatter both sides rather than one route line");
    Point sameTick[20];bool different=false;
    for(UInt32 actor=0;actor<20;++actor)
    {
        const UInt32 user=20050+actor;
        UInt32 rootSeed=(123456U ^ (user*2654435761U)) | 1U;
        Check(ResolveMonsterSpawn(empty,empty.localMap.dwID,user,150,rootSeed,sameTick[actor]),
            "same-tick caller seeds produce valid deployment");
        if(actor>1 && sameTick[actor].DistanceSquared(sameTick[actor-2])>0.01f)different=true;
    }
    Check(different,"identity salt never cancels out same-tick caller seed");

    // Exercise reservoir replacement with more than 128 living sources.
    GLGaeaServer crowded;GLCrow many[256];bool pickedLate=false;
    for(DWORD i=0;i<256;++i){many[i].position.x=float(i)*1000;crowded.land.Add(many[i],i);}
    for(unsigned int actor=0;actor<64;++actor)
    {
        Check(Place(crowded,point,20050+actor),"large catalogue reservoir admits spawn");
        if(point.x>128000)pickedLate=true;
    }
    Check(pickedLate,"reservoir does not bias placement to first 128 monsters");
    printf("RanLife monster spawn: PASS (%u checks)\n",checks);
    return 0;
}
