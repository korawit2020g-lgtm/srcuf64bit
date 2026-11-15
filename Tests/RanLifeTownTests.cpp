#include "../Lib_Client/G-Logic/RanLife/RanLifeTown.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <vector>
#include <list>
#include <limits>

using namespace RanLife;
static unsigned int checks=0;
static void Check(bool value,const char* label)
{ ++checks; if(!value){fprintf(stderr,"FAIL: %s\n",label);exit(1);} }

typedef unsigned long DWORD;
typedef unsigned short WORD;
typedef int BOOL;
const BOOL FALSE=0,TRUE=1;
struct D3DXVECTOR3
{
    float x,y,z;
    D3DXVECTOR3(float a=0,float b=0,float c=0):x(a),y(b),z(c){}
    D3DXVECTOR3 operator-(const D3DXVECTOR3& p) const{return D3DXVECTOR3(x-p.x,y-p.y,z-p.z);}
};
static float D3DXVec3LengthSq(const D3DXVECTOR3* p){return p->x*p->x+p->y*p->y+p->z*p->z;}
struct SNATIVEID
{
    WORD main,sub;
    SNATIVEID(WORD a=0,WORD b=0):main(a),sub(b){}
    bool operator!=(const SNATIVEID& p)const{return main!=p.main||sub!=p.sub;}
};
struct Gate
{
    DWORD id,points;
    D3DXVECTOR3 start;
    Gate* m_pNext;
    Gate():id(7),points(1),start(100,3,200),m_pNext(NULL){}
    DWORD GetStartPNum(){return points;}
    D3DXVECTOR3* GetStartPos(){return points?&start:NULL;}
    DWORD GetGateID(){return id;}
};
typedef Gate* PDXLANDGATE;
struct GateMan
{
    Gate gate; bool present;
    GateMan():present(true){}
    Gate* GetListLandGate(){return present?&gate:NULL;}
    Gate* FindLandGate(DWORD id){return present&&id==gate.id?&gate:NULL;}
};
struct NavigationPath
{
    struct WAYPOINT { D3DXVECTOR3 Position; };
    typedef std::list<WAYPOINT> WAYPOINT_LIST;
    WAYPOINT_LIST points;
    WAYPOINT_LIST& WaypointList(){return points;}
};
struct NavigationMesh
{
    bool ground,visible,cellValid,routeAllowed; float height; DWORD probes;
    NavigationMesh():ground(true),visible(true),cellValid(true),routeAllowed(false),height(3),probes(0){}
    DWORD FindClosestCell(const D3DXVECTOR3&){return 0;}
    void* GetCell(DWORD){return cellValid?this:NULL;}
    void IsCollision(D3DXVECTOR3& upper,D3DXVECTOR3&,D3DXVECTOR3& result,DWORD& cell,BOOL& hit)
    {++probes;hit=ground?TRUE:FALSE;cell=0;result=D3DXVECTOR3(upper.x,height,upper.z);}
    bool LineOfSightTest(DWORD,const D3DXVECTOR3&,DWORD,const D3DXVECTOR3&){return visible;}
    bool BuildNavigationPath(NavigationPath& route,DWORD,const D3DXVECTOR3&,DWORD,const D3DXVECTOR3& end)
    {if(!routeAllowed)return false;NavigationPath::WAYPOINT point;point.Position=end;route.points.push_back(point);return true;}
};
struct MapAxis
{
    int size;float originX,originZ;
    MapAxis():size(10000),originX(0),originZ(0){}
    int GetMapSizeX(){return size;}
    int GetMapSizeY(){return size;}
    void MapPos2MiniPos(int x,int y,float& wx,float& wz){wx=originX+float(x)*50;wz=originZ+float(y)*50;}
    void Convert2MapPos(float x,float z,int& mx,int& my)
    {mx=int(floor(x-originX))/50;my=int(floor(z-originZ))/50;}
};
struct GLLandMan
{
    GateMan gates; NavigationMesh mesh; MapAxis axis; bool instant,wall;
    GLLandMan():instant(false),wall(false){}
    GateMan& GetLandGateMan(){return gates;}
    NavigationMesh* GetNavi(){return &mesh;}
    MapAxis& GetMapAxisInfo(){return axis;}
    bool IsInstantMap(){return instant;}
    bool IsLayerSimpleCollision(const D3DXVECTOR3&,const D3DXVECTOR3&){return wall;}
};
class GLChar
{
public:
    DWORD m_dwCharID; SNATIVEID m_sMapID; D3DXVECTOR3 position; bool persistent;
    GLChar():m_dwCharID(0),m_sMapID(22,0),persistent(true){}
    bool IsRanLifePersistent(){return persistent;}
    D3DXVECTOR3 GetPosition(){return position;}
};
typedef GLChar* PGLCHAR;
class GLGaeaServer
{
public:
    GLLandMan land; bool present; std::vector<PGLCHAR> actors;
    GLGaeaServer():present(true){}
    GLLandMan* GetByMapID(const SNATIVEID& id)
    {return present&&!(id!=SNATIVEID(22,0))?&land:NULL;}
    DWORD GetMaxClient(){return DWORD(actors.size());}
    PGLCHAR GetChar(DWORD slot){return actors[slot];}
};
struct CConsoleMessage
{
    static CConsoleMessage* GetInstance(){static CConsoleMessage value;return &value;}
    void Write(const char*,...){}
};
namespace TownTest { static TownSettings settings; }
namespace RanLife { const TownSettings& GetTownSettings(){return TownTest::settings;} }
#include "RanLifeTownSpawnUnderTest.inc"

int main()
{
    TownSettings& settings=TownTest::settings;
    settings.enabled=true;settings.shops=25;settings.afk=25;
    Check(settings.Valid(),"25/25 policy valid");
    unsigned int shops=0,afk=0,hunters=0;
    for(UInt32 id=20000;id<20500;++id)
    {
        const TownRole role=settings.Role(id,id);
        if(role==TOWN_SHOP)++shops;else if(role==TOWN_AFK)++afk;else ++hunters;
        Check(settings.Role(id,id+1)==TOWN_HUNTER,"mismatched ownership excluded");
    }
    Check(shops==25&&afk==25&&hunters==450,"exact reserved identity counts");
    Check(settings.Role(19999,19999)==TOWN_HUNTER,"ordinary identity untouched");
    Check(settings.Role(20500,20500)==TOWN_HUNTER,"upper identity bound");
    settings.firstIdentity=20451;Check(!settings.Valid(),"count cannot overflow identity reserve");
    settings.firstIdentity=20000;settings.shops=0xFFFFFFFFU;Check(!settings.Valid(),"count overflow rejected");
    settings.shops=25;settings.enabled=false;Check(settings.Role(20000,20000)==TOWN_HUNTER,"disabled default opt out");
    settings.enabled=true;
    UInt32 number=77;
    Check(ParseTownNumber("4294967295",0,0xFFFFFFFFU,number)&&number==0xFFFFFFFFU,"full unsigned gate sentinel");
    Check(!ParseTownNumber("4294967296",0,0xFFFFFFFFU,number),"number overflow rejected");
    Check(!ParseTownNumber("-1",0,500,number)&&!ParseTownNumber("25x",0,500,number),"malformed config rejected");
    Check(!ParseTownNumber("",0,500,number)&&!ParseTownNumber("501",0,500,number),"empty/out-of-range rejected");
    GLGaeaServer field; GLChar actors[50]; Point point; UInt32 gate=0;
    for(UInt32 i=0;i<50;++i)
    {
        Check(ResolveTownSpawn(field,20000+i,20000+i,point,gate),"walkable town placement");
        Check(point.IsValid()&&gate==7,"real gate/ground retained");
        for(UInt32 previous=0;previous<i;++previous)
        {
            const Point old(actors[previous].position.x,actors[previous].position.y,actors[previous].position.z);
            Check(point.DistanceSquared(old)>=225.0f,"50 actors have separated positions");
        }
        actors[i].m_dwCharID=20000+i;actors[i].position=D3DXVECTOR3(point.x,point.y,point.z);
        field.actors.push_back(&actors[i]);
    }
    GLGaeaServer blocked;
    blocked.present=false;Check(!ResolveTownSpawn(blocked,20000,20000,point,gate),"missing map never falls back to school");
    blocked.present=true;blocked.land.gates.present=false;
    Check(!ResolveTownSpawn(blocked,20000,20000,point,gate),"missing gate rejected");
    blocked.land.gates.present=true;blocked.land.mesh.ground=false;
    Check(!ResolveTownSpawn(blocked,20000,20000,point,gate)&&blocked.land.mesh.probes==82,"no-ground search bounded");
    blocked.land.mesh.ground=true;blocked.land.mesh.visible=false;
    Check(!ResolveTownSpawn(blocked,20000,20000,point,gate),"no shortcut through navmesh barriers");
    blocked.land.mesh.visible=true;blocked.land.wall=true;
    Check(!ResolveTownSpawn(blocked,20000,20000,point,gate),"layer collision rejected");
    blocked.land.wall=false;blocked.land.mesh.height=30;
    Check(!ResolveTownSpawn(blocked,20000,20000,point,gate),"different floor rejected");
    blocked.land.mesh.height=3;blocked.land.instant=true;
    Check(!ResolveTownSpawn(blocked,20000,20000,point,gate),"instance map rejected");
    blocked.land.instant=false;settings.gate=99;
    Check(!ResolveTownSpawn(blocked,20000,20000,point,gate),"explicit invalid gate not silently changed");
    settings.gate=0xFFFFFFFFU;
    GLGaeaServer humanWorld;GLChar human;human.persistent=false;human.m_dwCharID=190;
    Check(ResolveTownSpawn(humanWorld,20000,20000,point,gate),"initial candidate exists");
    human.position=D3DXVECTOR3(point.x,point.y,point.z);humanWorld.actors.push_back(&human);
    Check(ResolveTownSpawn(humanWorld,20000,20000,point,gate),"human occupied point avoided");
    const Point humanPosition(human.position.x,human.position.y,human.position.z);
    Check(point.DistanceSquared(humanPosition)>=225.0f&&human.m_dwCharID==190&&!human.persistent,
        "human remains unchanged and separated");
    Check(!ResolveTownSpawn(humanWorld,190,190,point,gate),"nonreserved human cannot use town spawn");
    settings.layout=1;settings.spacing=35;
    Check(settings.Valid(),"calibrated plaza settings valid");
    // All three user-supplied calibration cells, not inferred screen pixels.
    settings.shops=100;settings.afk=0;
    const Point slot45=settings.PlazaMapPoint(44,0);
    const Point slot46=settings.PlazaMapPoint(45,0);
    const Point slot55=settings.PlazaMapPoint(54,0);
    Check(slot45.x==31.5f&&slot45.z==16.5f,"slot 45 matches minimap 31/16");
    Check(slot46.x==30.5f&&slot46.z==16.5f,"slot 46 matches minimap 30/16");
    Check(slot55.x==31.5f&&slot55.z==17.5f,"slot 55 matches minimap 31/17");
    settings.shops=25;settings.afk=25;
    bool slots[101]={false}; Point preferredAfk[25];
    GLGaeaServer plaza;GLChar town[50];
    plaza.land.axis.originX=-4000;plaza.land.axis.originZ=750;
    for(UInt32 i=0;i<50;++i)
    {
        const Point mini=settings.PlazaMapPoint(i,0);
        if(i<25)
        {
            const UInt32 slot=settings.PlazaSlot(i,0);
            Check(slot>0&&slot<=100&&!slots[slot],"25 shops use distinct numbered cells");
            slots[slot]=true;
            Check(((slot-1)%10)%2==0&&((slot-1)/10)%2==0,"shops use the first 5x5 cell pattern");
        }
        else
        {
            Check(settings.PlazaSlot(i,0)==0,"AFK uses jitter rather than numbered grid slots");
            Check(mini.x>=28.5f&&mini.x<=33.5f&&mini.z>=14.5f&&mini.z<=19.5f,
                "AFK preferred point stays in the reduced central plaza area");
            Check(fabs((mini.x-floor(mini.x))-0.5f)>0.001f&&
                fabs((mini.z-floor(mini.z))-0.5f)>0.001f,"AFK preferred point is not cell-center aligned");
            for(UInt32 previous=0;previous<i-25;++previous)
                Check(fabs(mini.x-preferredAfk[previous].x)>0.001f&&
                    fabs(mini.z-preferredAfk[previous].z)>0.001f,"AFK actors share neither X nor Y rows");
            preferredAfk[i-25]=mini;
        }
        Check(ResolveTownSpawn(plaza,20000+i,20000+i,point,gate),"all 50 plaza actors can be placed");
        const float mx=(point.x-plaza.land.axis.originX)/50;
        const float my=(point.z-plaza.land.axis.originZ)/50;
        if(i<25) Check(mx>=26.5f&&mx<=35.5f&&my>=12.5f&&my<=21.5f,
            "shops remain in numbered plaza after projection");
        else Check(mx>=28.5f&&mx<=33.5f&&my>=14.5f&&my<=19.5f,
            "AFK remains in reduced central plaza after projection");
        for(UInt32 previous=0;previous<i;++previous)
        {
            const Point old(town[previous].position.x,town[previous].position.y,town[previous].position.z);
            Check(point.DistanceSquared(old)>=689.0625f,"shop and AFK bodies do not overlap");
        }
        town[i].m_dwCharID=20000+i;town[i].position=D3DXVECTOR3(point.x,point.y,point.z);
        plaza.actors.push_back(&town[i]);
    }
    GLGaeaServer detour;detour.land.mesh.visible=false;detour.land.mesh.routeAllowed=true;
    for(UInt32 i=0;i<50;++i)
    {
        Check(ResolveTownSpawn(plaza,20000+i,20000+i,point,gate),"respawn/reload reuses validated role placement");
        const Point previous(town[i].position.x,town[i].position.y,town[i].position.z);
        Check(point.DistanceSquared(previous)<0.01f,"self occupancy does not displace actor into another role");
    }
    GLGaeaServer noPlaza;noPlaza.land.mesh.ground=false;
    Check(!ResolveTownSpawn(noPlaza,20000,20000,point,gate)&&noPlaza.land.mesh.probes==100,
        "unusable shop cells fail closed after 100 probes, never gate fallback");
    noPlaza.land.mesh.probes=0;
    Check(!ResolveTownSpawn(noPlaza,20025,20025,point,gate)&&noPlaza.land.mesh.probes==100,
        "unusable AFK plaza cells fail closed after 100 probes");
    noPlaza.land.mesh.ground=true;noPlaza.land.mesh.height=std::numeric_limits<float>::quiet_NaN();
    Check(!ResolveTownSpawn(noPlaza,20000,20000,point,gate),"nonfinite ground never becomes an actor position");
    Check(ResolveTownSpawn(detour,20000,20000,point,gate),"reachable plaza need not have direct gate LOS");
    detour.land.wall=true;
    Check(!ResolveTownSpawn(detour,20000,20000,point,gate),"route layer collisions remain enforced");
    detour.land.wall=false;detour.land.axis.size=0;
    Check(!ResolveTownSpawn(detour,20000,20000,point,gate),"missing map-axis calibration rejected");
    GLGaeaServer occupiedPlaza;
    Check(ResolveTownSpawn(occupiedPlaza,20000,20000,point,gate),"shop preferred cell exists");
    human.position=D3DXVECTOR3(point.x,point.y,point.z);occupiedPlaza.actors.push_back(&human);
    Check(ResolveTownSpawn(occupiedPlaza,20000,20000,point,gate),"occupied cell chooses another plaza cell");
    const Point occupied(human.position.x,human.position.y,human.position.z);
    Check(point.DistanceSquared(occupied)>=689.0625f,"fallback does not overlap human");
    settings.rowX=-1;settings.rowY=0;
    Check(!settings.Valid(),"collinear calibration rejected");
    settings.rowX=0;settings.rowY=1;settings.plazaColumns=4;settings.plazaRows=4;
    Check(!settings.Valid(),"too few shop cells rejected");
    settings.plazaColumns=settings.plazaRows=10;
    int signedNumber=0;
    Check(ParseTownSigned("-1",-32,32,signedNumber)&&signedNumber==-1,"signed direction parsing");
    Check(!ParseTownSigned("--1",-32,32,signedNumber)&&!ParseTownSigned("-33",-32,32,signedNumber),
        "invalid signed directions rejected");
    Check(!ParseTownSigned("nan",-32,32,signedNumber)&&!ParseTownSigned("1.5",-32,32,signedNumber),
        "nonintegral/nonfinite calibration rejected");
    printf("RanLife town policy and production spawn: PASS (%u checks, mock navmesh/Field)\n",checks);
    return 0;
}
