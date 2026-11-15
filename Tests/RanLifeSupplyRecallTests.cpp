// Production Recall/proof + canonical ISCOMPLETE; native relocation/SQL ports fake.
#include <map>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <limits.h>
#include "../Lib_Client/G-Logic/RanLife/RanLifeSupplyPolicy.h"
#include "../Lib_Client/G-Logic/RanLife/RanLifePilot.h"
typedef unsigned long DWORD;typedef unsigned short WORD;typedef int BOOL;
const DWORD GAEAID_NULL=0xffffffffUL,EM_REQ_LOGOUT=1,EM_GETVA_AFTER=2,EM_ACT_WAITING=4,EM_ACT_DIE=8;
const BOOL FALSE=0,TRUE=1;const int TOWN_HUNTER=0,MODE_HUNT=1,DB_OK=0,EMREQ_RECALL_FB_OK=0;
namespace CDebugSet{void ToFileWithTime(const char*,const char*,...){}}
enum EMCDT_SIGN{EMSIGN_SAME,EMSIGN_HIGHER,EMSIGN_LOWER,EMSIGN_SAMEHIGHER,EMSIGN_SAMELOWER,EMSIGN_ALWAYS,EMSIGN_FROMTO};
enum EMREQFAIL{EMREQUIRE_COMPLETE,EMREQUIRE_LEVEL,EMREQUIRE_ITEM,EMREQUIRE_SKILL,EMREQUIRE_QUEST_COM,
 EMREQUIRE_QUEST_ACT,EMREQUIRE_LIVING,EMREQUIRE_BRIGHT,EMREQUIRE_ACTIVITY_POINT,EMREQUIRE_CONTRIBUTION_POINT};
struct SNATIVEID
{
    DWORD dwID;WORD wMainID,wSubID;
    explicit SNATIVEID(DWORD id=0):dwID(id),wMainID(WORD(id)),wSubID(WORD(id>>16)){}
    explicit SNATIVEID(bool valid):dwID(valid?0:0xffffffffUL),wMainID(valid?0:65535),wSubID(valid?0:65535){}
    SNATIVEID(WORD main,WORD sub):dwID(DWORD(main)|(DWORD(sub)<<16)),wMainID(main),wSubID(sub){}
    bool operator==(const SNATIVEID& x)const{return dwID==x.dwID;}bool operator!=(const SNATIVEID& x)const{return dwID!=x.dwID;}
};
struct D3DXVECTOR3{float x,y,z;D3DXVECTOR3(float a=0,float b=0,float c=0):x(a),y(b),z(c){}};
struct SINVENITEM{};struct SITEMCUSTOM{SNATIVEID sNativeID;};
enum EMSLOT{SLOT_0,SLOT_1,SLOT_TSIZE};
struct GLQUESTPROG{bool m_bCOMPLETE;GLQUESTPROG():m_bCOMPLETE(true){}};
struct QuestPort
{
    GLQUESTPROG completed,active;bool hasCompleted,hasActive;DWORD completedID,activeID;
    QuestPort():hasCompleted(false),hasActive(false),completedID(0),activeID(0){}
    GLQUESTPROG* FindEnd(DWORD id){return hasCompleted&&id==completedID?&completed:NULL;}
    GLQUESTPROG* FindProc(DWORD id){return hasActive&&id==activeID?&active:NULL;}
};
struct InventoryPort
{bool present;SNATIVEID id;SINVENITEM cell;InventoryPort():present(false){}SINVENITEM* FindItem(SNATIVEID x){return present&&id==x?&cell:NULL;}};
struct SCHARDATA2{typedef std::map<DWORD,int>::iterator SKILL_MAP_ITER;};
struct GLCHARLOGIC
{
    WORD m_wLevel;int m_nLiving,m_nBright;DWORD m_dwActivityPoint;__int64 m_llContributionPoint;
    InventoryPort m_cInventory;std::map<DWORD,int> m_ExpSkills;QuestPort m_cQuestPlay;bool worn;SITEMCUSTOM wear;
    GLCHARLOGIC():m_wLevel(135),m_nLiving(0),m_nBright(0),m_dwActivityPoint(0),m_llContributionPoint(0),worn(false){}
    bool VALID_SLOT_ITEM(EMSLOT){return worn;}const SITEMCUSTOM& GET_SLOT_ITEM(EMSLOT){return wear;}
};
struct SLEVEL_REQUIRE
{
    EMCDT_SIGN m_signLevel;WORD m_wLevel,m_wLevel2;SNATIVEID m_sActQuestID,m_sComQuestID,m_sSkillID,m_sItemID;
    EMCDT_SIGN m_signBright;int m_nBright;EMCDT_SIGN m_signLiving;int m_nLiving;bool m_bPartyMbr;
    EMCDT_SIGN m_signContributionPoint,m_signActivityPoint;DWORD m_dwContributionPoint,m_dwActivityPoint;
    SLEVEL_REQUIRE():m_signLevel(EMSIGN_ALWAYS),m_wLevel(0),m_wLevel2(0),m_sActQuestID(false),m_sComQuestID(false),
      m_sSkillID(false),m_sItemID(false),m_signBright(EMSIGN_ALWAYS),m_nBright(0),m_signLiving(EMSIGN_ALWAYS),m_nLiving(0),
      m_bPartyMbr(false),m_signContributionPoint(EMSIGN_ALWAYS),m_signActivityPoint(EMSIGN_ALWAYS),m_dwContributionPoint(0),m_dwActivityPoint(0){}
    EMREQFAIL ISCOMPLETE(GLCHARLOGIC*)const;
};
#include "RanLifeNativeRequirementUnderTest.inc"
struct GLLandMan{bool pve;GLLandMan():pve(true){}};
struct SMAPNODE{DWORD dwFieldSID;SLEVEL_REQUIRE sLEVEL_REQUIRE;SMAPNODE():dwFieldSID(0){}};
class GLGaeaServer;
struct GLChar:GLCHARLOGIC
{
    DWORD m_dwCharID,m_dwGaeaID,m_dwClientID,user,userID,generation,state;WORD m_wSchool;SNATIVEID m_sMapID;
    D3DXVECTOR3 m_vPos;GLLandMan* m_pLandMan;GLGaeaServer* field;
    bool persistent,serverAI,body,afk,m_bPassenger,m_bVehicle,m_bSTATE_STUN,held,commerce;int role;
    unsigned stopped,reset,view;char lease[37];
    struct Trade{bool active;Trade():active(false){}bool Valid(){return active;}}m_sTrade;
    struct Market{bool open;Market():open(false){}bool IsOpen(){return open;}}m_sPMarket;
    struct Confront{bool active;Confront():active(false){}bool IsCONFRONTING(){return active;}}m_sCONFTING;
    GLChar():m_dwCharID(20050),m_dwGaeaID(50),m_dwClientID(100),user(20050),userID(20050),generation(7),
      state(EM_GETVA_AFTER),m_wSchool(0),m_sMapID(DWORD(2)),m_pLandMan(NULL),field(NULL),persistent(true),serverAI(true),body(true),afk(false),
      m_bPassenger(false),m_bVehicle(false),m_bSTATE_STUN(false),held(false),commerce(false),role(TOWN_HUNTER),stopped(0),reset(0),view(0)
      {strcpy_s(lease,"12345678-1234-1234-1234-123456789012");}
    bool IsRanLifePersistent()const{return persistent;}bool IsServerAI()const{return serverAI;}
    DWORD GetRanLifeUserNum()const{return user;}DWORD GetUserID()const{return userID;}
    const char* GetRanLifeLeaseToken()const{return lease;}GLGaeaServer* GetRanLifeFieldServer()const{return field;}
    bool IsValidBody(){return body;}bool IsServerAFK(){return afk;}bool VALID_HOLD_ITEM(){return held;}
    bool IsSTATE(DWORD flag){return(state&flag)!=0;}void StopRanLifeCombat(){++stopped;}
    void ResetAction(){++reset;}void GetViewAround(){++view;}void ReSetSTATE(DWORD flag){state&=~flag;}
};
namespace GLMSG{struct SNETPC_REQ_RECALL_FB{int emFB;SNATIVEID sMAPID;D3DXVECTOR3 vPOS;};}
namespace RanLife{struct HuntDeployment{bool active;DWORD map;HuntDeployment():active(true),map(27){}};}
struct SRANLIFE_DBDESIRED
{DWORD dwUserNum,dwCharNum,dwMode,dwMapID,dwFieldServerID,dwChannel;__int64 llRevision;bool bActive;
 SRANLIFE_DBDESIRED():dwUserNum(20050),dwCharNum(20050),dwMode(MODE_HUNT),dwMapID(27),dwFieldServerID(0),dwChannel(0),llRevision(7),bActive(true){}};
struct COdbcManager
{SRANLIFE_DBDESIRED desired;int result;bool available;unsigned reads;COdbcManager():result(DB_OK),available(true),reads(0){}
 static COdbcManager* Raw(){static COdbcManager db;return &db;}static COdbcManager* GetInstance(){return Raw()->available?Raw():NULL;}
 int GetRanLifeDesiredState(DWORD,SRANLIFE_DBDESIRED& row){++reads;row=desired;return result;}};
class GLGaeaServer
{
public:
    GLLandMan home,school,alternate;SMAPNODE metadata;GLChar* actor;RanLife::HuntDeployment deployment;
    bool stopping,wrongChar,wrongGaea,missingLand,missingMetadata,nativeAccept,huntEnabled,m_bEmptyMsg;
    unsigned recalls,sent;DWORD lastMap,fieldID,channel;
    GLGaeaServer():actor(NULL),stopping(false),wrongChar(false),wrongGaea(false),missingLand(false),missingMetadata(false),nativeAccept(true),huntEnabled(true),m_bEmptyMsg(false),
      recalls(0),sent(0),lastMap(0),fieldID(0),channel(0){}
    void Add(GLChar& a){actor=&a;a.field=this;a.m_pLandMan=&school;}
    GLChar* GetCharID(DWORD id){return !wrongChar&&actor&&actor->m_dwCharID==id?actor:NULL;}
    GLChar* GetChar(DWORD id){return !wrongGaea&&actor&&actor->m_dwGaeaID==id?actor:NULL;}
    GLLandMan* GetByMapID(SNATIVEID id){return missingLand?NULL:id.dwID==deployment.map?&home:id.dwID==2?&school:id.dwID==30?&alternate:NULL;}
    const SMAPNODE* FindMapNode(SNATIVEID id){return missingMetadata||!GetByMapID(id)?NULL:&metadata;}
    DWORD GetFieldSvrID(){return fieldID;}int GetServerChannel(){return int(channel);}bool IsReserveServerStop(){return stopping;}
    bool IsRanLifeHuntEnabled(DWORD){return huntEnabled;}const RanLife::HuntDeployment* GetRanLifeDeployment(DWORD){return &deployment;}
    BOOL RequestInvenRecallThisSvr(GLChar* a,SNATIVEID map,DWORD,const D3DXVECTOR3& position)
    {++recalls;lastMap=map.dwID;if(!nativeAccept)return FALSE;a->m_sMapID=map;a->m_pLandMan=GetByMapID(map);a->m_vPos=position;return TRUE;}
    void SENDTOAGENT(DWORD,GLMSG::SNETPC_REQ_RECALL_FB*){++sent;}
};
namespace RanLife
{
    int GetTownRole(const GLChar& a){return a.role;}
    unsigned long HunterFieldStateGeneration(const GLChar& a){return a.generation;}
    bool HasHunterFieldStateBinding(const GLChar& a){return a.generation!=0;}
    bool IsMonsterSpawnMap(GLLandMan* land){return land&&land->pve;}
    namespace SupplyDetail
    {
#include "RanLifeSupplyRecallUnderTest.inc"
    }
}
static unsigned checks=0;
#define CHECK(x)do{++checks;if(!(x)){printf("FAIL line%d: %s\n",__LINE__,#x);exit(1);}}while(0)
static RanLife::SupplyDetail::Runtime& Seed(GLGaeaServer& f,GLChar& a,DWORD map=27)
{
    *COdbcManager::Raw()=COdbcManager();f.Add(a);f.deployment.map=map;COdbcManager::Raw()->desired.dwMapID=map;
    f.metadata.sLEVEL_REQUIRE.m_signLevel=EMSIGN_SAMEHIGHER;f.metadata.sLEVEL_REQUIRE.m_wLevel=WORD(map==30?100:130);
    f.metadata.sLEVEL_REQUIRE.m_sComQuestID=SNATIVEID(WORD(map==30?309:1205),0);
    RanLife::SupplyDetail::Runtime& r=RanLife::SupplyDetail::states[0];r=RanLife::SupplyDetail::Runtime();
    r.actor=&a;r.gaea=a.m_dwGaeaID;r.generation=a.generation;strcpy_s(r.lease,a.lease);r.trip.Begin(map,2,50,77,7,1000);r.restoreRequired=true;return r;
}
static bool Move(GLGaeaServer& f,GLChar& a,RanLife::SupplyDetail::Runtime* r,DWORD now=1500,DWORD map=0)
{return RanLife::SupplyDetail::Recall(f,a,map?map:f.deployment.map,D3DXVECTOR3(4,0,4),r,now);}
static void TestNativeQuestAndScopedReturn()
{
    const DWORD maps[]={27,30,227};
    for(unsigned i=0;i<3;++i){GLGaeaServer f;GLChar a;RanLife::SupplyDetail::Runtime& r=Seed(f,a,maps[i]);
      CHECK(f.metadata.sLEVEL_REQUIRE.ISCOMPLETE(&a)==EMREQUIRE_QUEST_COM);
      CHECK(!RanLife::SupplyDetail::Recall(f,a,maps[i],D3DXVECTOR3(4,0,4)));CHECK(f.recalls==0&&a.stopped==0);
      CHECK(Move(f,a,&r));CHECK(f.recalls==1&&f.lastMap==maps[i]&&f.sent==1);CHECK(a.reset==1&&a.view==1);
      CHECK(f.metadata.sLEVEL_REQUIRE.m_sComQuestID==SNATIVEID(WORD(maps[i]==30?309:1205),0));
      CHECK(!a.m_cQuestPlay.hasCompleted&&a.m_cQuestPlay.FindEnd(f.metadata.sLEVEL_REQUIRE.m_sComQuestID.dwID)==NULL);
    }
    GLGaeaServer f;GLChar a;Seed(f,a);a.m_cQuestPlay.hasCompleted=true;a.m_cQuestPlay.completedID=SNATIVEID(WORD(1205),0).dwID;
    CHECK(f.metadata.sLEVEL_REQUIRE.ISCOMPLETE(&a)==EMREQUIRE_COMPLETE);
    CHECK(RanLife::SupplyDetail::Recall(f,a,27,D3DXVECTOR3(4,0,4)));CHECK(f.recalls==1);
    GLGaeaServer human;GLChar player;Seed(human,player);player.persistent=false;player.serverAI=false;
    player.m_cQuestPlay.hasCompleted=true;player.m_cQuestPlay.completedID=SNATIVEID(WORD(1205),0).dwID;
    CHECK(RanLife::SupplyDetail::Recall(human,player,27,D3DXVECTOR3(4,0,4)));CHECK(human.recalls==1);
}
static void TestRemainingNativeRequirements()
{
    for(unsigned requirement=0;requirement<9;++requirement){GLGaeaServer f;GLChar a;RanLife::SupplyDetail::Runtime& r=Seed(f,a);
      if(requirement==0)a.m_wLevel=129;
      if(requirement==1)f.metadata.sLEVEL_REQUIRE.m_sItemID=SNATIVEID(WORD(4),16);
      if(requirement==2)f.metadata.sLEVEL_REQUIRE.m_sSkillID=SNATIVEID(WORD(14),8);
      if(requirement==3)f.metadata.sLEVEL_REQUIRE.m_sActQuestID=SNATIVEID(WORD(25),1);
      if(requirement==4){f.metadata.sLEVEL_REQUIRE.m_signBright=EMSIGN_SAMEHIGHER;f.metadata.sLEVEL_REQUIRE.m_nBright=10;}
      if(requirement==5){f.metadata.sLEVEL_REQUIRE.m_signLiving=EMSIGN_SAMEHIGHER;f.metadata.sLEVEL_REQUIRE.m_nLiving=10;}
      if(requirement==6){f.metadata.sLEVEL_REQUIRE.m_signActivityPoint=EMSIGN_SAMEHIGHER;f.metadata.sLEVEL_REQUIRE.m_dwActivityPoint=10;}
      if(requirement==7){f.metadata.sLEVEL_REQUIRE.m_signContributionPoint=EMSIGN_SAMEHIGHER;f.metadata.sLEVEL_REQUIRE.m_dwContributionPoint=10;}
      if(requirement==8){f.metadata.sLEVEL_REQUIRE.m_signLevel=EMSIGN_FROMTO;f.metadata.sLEVEL_REQUIRE.m_wLevel2=134;}
      CHECK(!Move(f,a,&r));CHECK(f.recalls==0&&a.stopped==0);CHECK(!a.m_cQuestPlay.hasCompleted);
    }
}
static void TestProofFences()
{
    for(unsigned fence=0;fence<48;++fence){GLGaeaServer f;GLChar a;RanLife::SupplyDetail::Runtime& r=Seed(f,a);
      GLGaeaServer other;GLLandMan unrelated;DWORD now=1500,map=27;D3DXVECTOR3 destination(4,0,4);
      if(fence==0)a.persistent=false;
      if(fence==1)a.serverAI=false;
      if(fence==2)a.user=20049;
      if(fence==3)a.user=20500;
      if(fence==4)++a.m_dwCharID;
      if(fence==5)++a.userID;
      if(fence==6)++a.m_dwGaeaID;
      if(fence==7)a.lease[0]='9';
      if(fence==8)a.lease[35]=0;
      if(fence==9)++a.generation;
      if(fence==10)r.generation=0;
      if(fence==11)r.trip.active=false;
      if(fence==12)now=36000;
      if(fence==13)a.role=1;
      if(fence==14)a.field=&other;
      if(fence==15)f.wrongChar=true;
      if(fence==16)f.wrongGaea=true;
      if(fence==17)a.m_pLandMan=&unrelated;
      if(fence==18)f.stopping=true;
      if(fence==19)a.state|=EM_REQ_LOGOUT;
      if(fence==20)a.body=false;
      if(fence==21)a.afk=true;
      if(fence==22)a.m_bPassenger=true;
      if(fence==23)a.m_bVehicle=true;
      if(fence==24)a.m_bSTATE_STUN=true;
      if(fence==25)a.m_sTrade.active=true;
      if(fence==26)a.m_sPMarket.open=true;
      if(fence==27)a.held=true;
      if(fence==28)a.m_sCONFTING.active=true;
      if(fence==29)f.m_bEmptyMsg=true;
      if(fence==30)a.generation=0;
      if(fence==31)f.deployment.active=false;
      if(fence==32)f.huntEnabled=false;
      if(fence==33)COdbcManager::Raw()->result=-1;
      if(fence==34)COdbcManager::Raw()->available=false;
      if(fence==35)COdbcManager::Raw()->desired.bActive=false;
      if(fence==36)COdbcManager::Raw()->desired.dwMode=2;
      if(fence==37)++COdbcManager::Raw()->desired.dwUserNum;
      if(fence==38)++COdbcManager::Raw()->desired.dwCharNum;
      if(fence==39)++COdbcManager::Raw()->desired.dwMapID;
      if(fence==40)++COdbcManager::Raw()->desired.llRevision;
      if(fence==41)++COdbcManager::Raw()->desired.dwFieldServerID;
      if(fence==42)++COdbcManager::Raw()->desired.dwChannel;
      if(fence==43)f.home.pve=false;
      if(fence==44)++f.metadata.dwFieldSID;
      if(fence==45)f.missingMetadata=true;
      if(fence==46)f.missingLand=true;
      if(fence==47)a.m_sMapID=SNATIVEID(DWORD(3));
      CHECK(!RanLife::SupplyDetail::Recall(f,a,map,destination,&r,now));CHECK(f.recalls==0&&a.stopped==0&&f.sent==0);
    }
    GLGaeaServer f;GLChar a;RanLife::SupplyDetail::Runtime& r=Seed(f,a);
    RanLife::SupplyDetail::Runtime copy=r;CHECK(!Move(f,a,&copy));CHECK(f.recalls==0);
    CHECK(!Move(f,a,&r,36000));CHECK(Move(f,a,&r,35999));CHECK(f.recalls==1);
    GLGaeaServer failed;GLChar b;RanLife::SupplyDetail::Runtime& trip=Seed(failed,b);failed.nativeAccept=false;
    CHECK(!Move(failed,b,&trip));CHECK(failed.recalls==1&&b.stopped==1&&b.reset==0&&b.view==0&&failed.sent==0);
    CHECK(b.m_sMapID.dwID==2&&trip.trip.active); // Failed native relocation does not publish fake success.
    GLGaeaServer outside;GLChar c;RanLife::SupplyDetail::Runtime& proof=Seed(outside,c);
    CHECK(outside.GetByMapID(SNATIVEID(DWORD(30)))!=NULL);
    CHECK(!RanLife::SupplyDetail::Recall(outside,c,30,D3DXVECTOR3(4,0,4),&proof,1500));CHECK(outside.recalls==0);
    CHECK(!RanLife::SupplyDetail::Recall(outside,c,27,D3DXVECTOR3(0.0f,0.0f,1.0e30f),&proof,1500));CHECK(outside.recalls==0);
    GLGaeaServer changed;GLChar d;RanLife::SupplyDetail::Runtime& bad=Seed(changed,d);bad.trip.originalMap=30;
    CHECK(!Move(changed,d,&bad));CHECK(changed.recalls==0);
}
int main(){TestNativeQuestAndScopedReturn();TestRemainingNativeRequirements();TestProofFences();
 printf("RanLife actual Recall + native ISCOMPLETE: PASS %u checks pointer-bytes=%u; fake SQL/relocation ports, no game/DB\n",checks,unsigned(sizeof(void*)));return 0;}
