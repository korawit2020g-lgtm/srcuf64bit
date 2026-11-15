#include <map>
#include <vector>
#include <stdio.h>
#include <stdlib.h>
#include "../Lib_Client/G-Logic/RanLife/RanLifeParty.h"
typedef unsigned long DWORD;
typedef unsigned short WORD;
typedef int BOOL;
const BOOL TRUE=1;
const int DB_OK=0,MAXPARTY=8;
const DWORD PARTY_NULL=0xffffffffUL;
struct SNATIVEID
{
    DWORD dwID;
    SNATIVEID(DWORD main=27,DWORD sub=0){dwID=(sub<<16)|main;}
    bool operator!=(const SNATIVEID& other)const{return dwID!=other.dwID;}
};
namespace RanLife
{
    struct VirtualSessionRecord
    {
        struct Key{DWORD generation;Key():generation(1){}}key;
        struct Identity {DWORD userId,charId;}identity;
        struct Binding {DWORD agentClientSlot,agentGaeaId,fieldServerId;}binding;
        bool ready;
        bool IsReady()const{return ready;}
    };
    bool g_fieldAway=false;
    bool HunterFieldStateAway(UInt32,UInt32){return g_fieldAway;}
    struct VirtualSessionRegistry
    {
        std::map<DWORD,VirtualSessionRecord> records;
        const VirtualSessionRecord* FindByUser(DWORD user)const
        {std::map<DWORD,VirtualSessionRecord>::const_iterator i=records.find(user);return i==records.end()?NULL:&i->second;}
    };
}
struct GLCharAG
{
    DWORD m_dwUserID,m_dwCharID,m_dwClientID,m_dwGaeaID,m_dwCurFieldSvr,party;
    int m_nChannel;WORD m_wLevel,m_wSchool;SNATIVEID m_sCurMapID;bool m_bStartTeleport;
    struct Confront {bool active;Confront():active(false){}bool IsCONFRONTING(){return active;}}m_sCONFTING;
    std::map<DWORD,DWORD> m_mapPartyReq;
    GLCharAG():m_dwUserID(0),m_dwCharID(0),m_dwClientID(0),m_dwGaeaID(0),m_dwCurFieldSvr(0),
        party(PARTY_NULL),m_nChannel(0),m_wLevel(135),m_wSchool(0),m_bStartTeleport(false){}
    DWORD GetPartyID(){return party;}
};
typedef GLCharAG* PGLCHARAG;
struct GLPARTY
{
    typedef std::vector<DWORD>::iterator MEMBER_ITER;
    std::vector<DWORD> m_cMEMBER;DWORD master;bool confronting;
    GLPARTY():master(0),confronting(false){}
    bool ISMASTER(DWORD id){return master==id;}
    bool ISFULL(){return m_cMEMBER.size()>=MAXPARTY;}
    DWORD GETNUMBER(){return (DWORD)m_cMEMBER.size();}
    bool ISCONFTING(){return confronting;}
};
struct GLAgentServer
{
    std::map<DWORD,PGLCHARAG> chars,gaea;
    std::map<DWORD,GLPARTY> parties;
    static GLAgentServer& GetInstance(){static GLAgentServer value;return value;}
    PGLCHARAG GetCharID(DWORD id){return chars.count(id)?chars[id]:NULL;}
    PGLCHARAG GetChar(DWORD id){return gaea.count(id)?gaea[id]:NULL;}
    GLPARTY* GetParty(DWORD id){return parties.count(id)?&parties[id]:NULL;}
};
namespace GLCONST_CHAR {bool bPARTY_2OTHERSCHOOL=true;}
struct SRANLIFE_DBDESIRED
{
    DWORD dwUserNum,dwCharNum,dwMode,dwMapID,dwFieldServerID,dwChannel;bool bActive;
    SRANLIFE_DBDESIRED():dwUserNum(0),dwCharNum(0),dwMode(1),dwMapID(27),dwFieldServerID(0),dwChannel(0),bActive(true){}
};
struct COdbcManager
{
    std::vector<SRANLIFE_DBDESIRED> rows;int status;
    COdbcManager():status(DB_OK){}
    static COdbcManager* GetInstance(){static COdbcManager value;return &value;}
    int ListRanLifeDesiredStates(std::vector<SRANLIFE_DBDESIRED>& output,BOOL){output=rows;return status;}
};
struct RanLifePartySettings
{
    bool enabled;DWORD minimumSize,maximumSize,levelGap;
    RanLifePartySettings():enabled(true),minimumSize(2),maximumSize(8),levelGap(10){}
};
RanLifePartySettings g_settings;
const RanLifePartySettings& GetRanLifePartySettings(){return g_settings;}
bool IsRanLifeVirtualClientIDRange(DWORD client)
{return client>0xE0000000UL&&client<=0xE0000000UL+500;}
namespace GLMSG {struct SNET_PARTY_LURE_TAR {DWORD dwPartyID,dwMasterID;};}
#include "../Lib_Network/RanLifePartyAgent.inl"

static unsigned long checks=0;
#define CHECK(value) do{++checks;if(!(value)){printf("FAIL line %d: %s\n",__LINE__,#value);exit(1);}}while(0)
struct World
{
    RanLife::VirtualSessionRegistry registry;std::map<DWORD,GLCharAG> actors;
    World()
    {
        GLAgentServer::GetInstance().chars.clear();GLAgentServer::GetInstance().gaea.clear();
        GLAgentServer::GetInstance().parties.clear();COdbcManager::GetInstance()->rows.clear();
        COdbcManager::GetInstance()->status=DB_OK;g_settings=RanLifePartySettings();
        GLCONST_CHAR::bPARTY_2OTHERSCHOOL=true;
        RanLife::g_fieldAway=false;
    }
    GLCharAG& Add(DWORD user)
    {
        GLCharAG& actor=actors[user];actor.m_dwUserID=actor.m_dwCharID=user;
        actor.m_dwGaeaID=user-20000+1500;actor.m_dwClientID=0xE0000000UL+user-19999;
        GLAgentServer::GetInstance().chars[user]=&actor;
        GLAgentServer::GetInstance().gaea[actor.m_dwGaeaID]=&actor;
        RanLife::VirtualSessionRecord& record=registry.records[user];
        record.identity.userId=record.identity.charId=user;record.ready=true;
        record.binding.agentClientSlot=actor.m_dwClientID;record.binding.agentGaeaId=actor.m_dwGaeaID;
        record.binding.fieldServerId=actor.m_dwCurFieldSvr;
        SRANLIFE_DBDESIRED desired;desired.dwUserNum=desired.dwCharNum=user;
        COdbcManager::GetInstance()->rows.push_back(desired);return actor;
    }
    GLMSG::SNET_PARTY_LURE_TAR Invite(GLCharAG& master,GLCharAG& target)
    {
        master.m_mapPartyReq[target.m_dwCharID]=target.m_dwCharID;
        GLMSG::SNET_PARTY_LURE_TAR message;message.dwMasterID=master.m_dwGaeaID;
        message.dwPartyID=master.GetPartyID();return message;
    }
    GLPARTY& Link(GLCharAG& master,GLCharAG& member)
    {
        master.party=member.party=1;GLPARTY& party=GLAgentServer::GetInstance().parties[1];
        party.master=master.m_dwGaeaID;party.m_cMEMBER.push_back(master.m_dwGaeaID);
        party.m_cMEMBER.push_back(member.m_dwGaeaID);return party;
    }
};
static void TestTargetDistribution()
{
    unsigned int sizes[9]={0};
    for(unsigned int user=20050;user<=20499;++user)
    {
        const unsigned int normal=RanLife::PartyTargetSize(user,2,135,2,8,8);
        const unsigned int small=RanLife::PartyTargetSize(user,27,99,2,8,8);
        const unsigned int important=RanLife::PartyTargetSize(user,27,135,2,8,8);
        CHECK(normal>=2&&normal<=5);CHECK(small>=2&&small<=5);
        CHECK(important>=2&&important<=8&&important!=6);
        CHECK(important==RanLife::PartyTargetSize(user,27,135,2,8,8));++sizes[important];
        const unsigned int capped=RanLife::PartyTargetSize(user,27,135,2,5,8);
        CHECK(capped>=2&&capped<=5);
    }
    CHECK(sizes[7]+sizes[8]>0&&sizes[7]+sizes[8]<30);
    for(unsigned int size=2;size<=5;++size)CHECK(sizes[size]>60);
    CHECK(RanLife::PartyTargetSize(20000,27,135,2,8,8)==0);
    CHECK(RanLife::PartyTargetSize(20050,27,135,1,8,8)==0);
    CHECK(RanLife::PartyTargetSize(20050,27,135,2,9,8)==0);
}
static void TestBindings()
{
    World world;GLCharAG& actor=world.Add(20050);
    CHECK(RanLifePartyBoundActor(world.registry,20050)==&actor);
    RanLife::g_fieldAway=true;CHECK(!RanLifePartyBoundActor(world.registry,20050));RanLife::g_fieldAway=false;
    world.registry.records[20050].ready=false;CHECK(!RanLifePartyBoundActor(world.registry,20050));
    world.registry.records[20050].ready=true;actor.m_dwClientID=100;CHECK(!RanLifePartyBoundActor(world.registry,20050));
    actor.m_dwClientID=0xE0000033UL;CHECK(RanLifePartyBoundActor(world.registry,20050)==&actor);
    actor.m_dwUserID=20051;CHECK(!RanLifePartyBoundActor(world.registry,20050));actor.m_dwUserID=20050;
    actor.m_dwCharID=20051;CHECK(!RanLifePartyBoundActor(world.registry,20050));actor.m_dwCharID=20050;
    ++actor.m_dwGaeaID;CHECK(!RanLifePartyBoundActor(world.registry,20050));--actor.m_dwGaeaID;
    ++actor.m_dwCurFieldSvr;CHECK(!RanLifePartyBoundActor(world.registry,20050));--actor.m_dwCurFieldSvr;
    actor.m_bStartTeleport=true;CHECK(!RanLifePartyBoundActor(world.registry,20050));actor.m_bStartTeleport=false;
    actor.m_sCONFTING.active=true;CHECK(!RanLifePartyBoundActor(world.registry,20050));actor.m_sCONFTING.active=false;
    actor.m_wLevel=1;actor.m_sCurMapID=SNATIVEID(5,0);CHECK(!RanLifePartyBoundActor(world.registry,20050));
    actor.m_sCurMapID=SNATIVEID(2,0);CHECK(RanLifePartyBoundActor(world.registry,20050)==&actor);
    CHECK(!RanLifePartyBoundActor(world.registry,20000));CHECK(!RanLifePartyBoundActor(world.registry,999999));
}
static void TestPair()
{
    World world;GLCharAG& master=world.Add(20050);GLCharAG& target=world.Add(20051);
    CHECK(RanLifePartyPairAllowed(&master,&target,10));
    CHECK(!RanLifePartyPairAllowed(&master,&master,10));CHECK(!RanLifePartyPairAllowed(&master,NULL,10));
    target.party=1;CHECK(!RanLifePartyPairAllowed(&master,&target,10));target.party=PARTY_NULL;
    target.m_nChannel=1;CHECK(!RanLifePartyPairAllowed(&master,&target,10));target.m_nChannel=0;
    target.m_dwCurFieldSvr=1;CHECK(!RanLifePartyPairAllowed(&master,&target,10));target.m_dwCurFieldSvr=0;
    target.m_sCurMapID=SNATIVEID(28,0);CHECK(!RanLifePartyPairAllowed(&master,&target,10));target.m_sCurMapID=master.m_sCurMapID;
    target.m_wLevel=124;CHECK(!RanLifePartyPairAllowed(&master,&target,10));target.m_wLevel=125;
    CHECK(RanLifePartyPairAllowed(&master,&target,10));
    target.m_wSchool=1;GLCONST_CHAR::bPARTY_2OTHERSCHOOL=false;
    CHECK(!RanLifePartyPairAllowed(&master,&target,10));GLCONST_CHAR::bPARTY_2OTHERSCHOOL=true;
    CHECK(RanLifePartyPairAllowed(&master,&target,10));
}
static void TestAnswerAndOwnedMembers()
{
    World world;GLCharAG& master=world.Add(20050);GLCharAG& target=world.Add(20051);
    GLMSG::SNET_PARTY_LURE_TAR invite=world.Invite(master,target);
    const RanLife::VirtualSessionRecord& targetRecord=world.registry.records[20051];
    CHECK(RanLifePartyAnswerAllowed(world.registry,targetRecord,invite));
    g_settings.enabled=false;CHECK(!RanLifePartyAnswerAllowed(world.registry,targetRecord,invite));g_settings.enabled=true;
    invite.dwMasterID=0;CHECK(!RanLifePartyAnswerAllowed(world.registry,targetRecord,invite));invite.dwMasterID=master.m_dwGaeaID;
    master.m_mapPartyReq.clear();CHECK(!RanLifePartyAnswerAllowed(world.registry,targetRecord,invite));world.Invite(master,target);
    COdbcManager::GetInstance()->status=-1;CHECK(!RanLifePartyAnswerAllowed(world.registry,targetRecord,invite));COdbcManager::GetInstance()->status=DB_OK;
    COdbcManager::GetInstance()->rows[0].dwMode=3;CHECK(!RanLifePartyAnswerAllowed(world.registry,targetRecord,invite));COdbcManager::GetInstance()->rows[0].dwMode=1;
    COdbcManager::GetInstance()->rows[1].bActive=false;CHECK(!RanLifePartyAnswerAllowed(world.registry,targetRecord,invite));COdbcManager::GetInstance()->rows[1].bActive=true;
    COdbcManager::GetInstance()->rows[1].dwCharNum=1;CHECK(!RanLifePartyAnswerAllowed(world.registry,targetRecord,invite));COdbcManager::GetInstance()->rows[1].dwCharNum=20051;
    COdbcManager::GetInstance()->rows[1].dwMapID=2;CHECK(!RanLifePartyAnswerAllowed(world.registry,targetRecord,invite));COdbcManager::GetInstance()->rows[1].dwMapID=27;
    GLCharAG& human=world.Add(1);invite.dwMasterID=human.m_dwGaeaID;
    CHECK(!RanLifePartyAnswerAllowed(world.registry,targetRecord,invite));invite.dwMasterID=master.m_dwGaeaID;
    GLCharAG& member=world.Add(20052);GLPARTY& party=world.Link(master,member);
    invite=world.Invite(master,target);
    bool active[500]={false};active[50]=active[51]=active[52]=true;
    CHECK(RanLifePartyOwnsMembers(world.registry,&master,&party,active));
    member.m_dwUserID=1;CHECK(!RanLifePartyOwnsMembers(world.registry,&master,&party,active));member.m_dwUserID=20052;
    member.m_nChannel=1;CHECK(!RanLifePartyOwnsMembers(world.registry,&master,&party,active));member.m_nChannel=0;
    active[52]=false;CHECK(!RanLifePartyOwnsMembers(world.registry,&master,&party,active));active[52]=true;
    party.confronting=true;CHECK(!RanLifePartyOwnsMembers(world.registry,&master,&party,active));party.confronting=false;
    const DWORD cap=RanLife::PartyTargetSize(20050,27,135,2,8,8);
    CHECK(RanLifePartyAnswerAllowed(world.registry,targetRecord,invite)==(cap>2));
    party.m_cMEMBER.push_back(123);CHECK(!RanLifePartyAnswerAllowed(world.registry,targetRecord,invite));
}
int main()
{
    TestTargetDistribution();TestBindings();TestPair();TestAnswerAndOwnedMembers();
    printf("RanLife actual Agent party adapters/policy: PASS %lu checks\n",checks);return 0;
}
