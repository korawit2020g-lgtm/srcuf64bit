#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <vector>

typedef int EMNET_MSG;
enum {NET_MSG_GCTRL=10000,NET_MSG_BASE=20000,NET_OK=0,NET_ERROR=-1,DB_OK=0};
const DWORD GAEAID_NULL=DWORD(-1);
struct NET_MSG_GENERIC {DWORD dwSize;EMNET_MSG nType;};
#pragma warning(push)
#pragma warning(disable:4201)
struct SNATIVEID
{
    union {DWORD dwID;struct {WORD wMainID,wSubID;};};
    SNATIVEID() : dwID(DWORD(-1)) {}
    SNATIVEID(WORD main,WORD sub) : wMainID(main),wSubID(sub) {}
    bool operator!=(const SNATIVEID& other) const {return dwID!=other.dwID;}
};
#pragma warning(pop)
SNATIVEID NATIVEID_NULL() {return SNATIVEID();}
#include "OfflinePlayerMessages.h"

class CByteStream
{
public:
    std::vector<BYTE> bytes;
    BOOL IsEmpty() {return bytes.empty();}
};
struct Land {};
struct GLChar
{
    DWORD user,m_dwCharID,m_dwGaeaID,m_dwPetGUID;
    SNATIVEID m_sMapID;
    bool m_bGetPetFromDB,ai,persistent;
    Land* m_pLandMan;
    GLChar() : user(152),m_dwCharID(2),m_dwGaeaID(100),m_dwPetGUID(11),
        m_sMapID(27,0),m_bGetPetFromDB(false),ai(false),persistent(false),m_pLandMan(NULL) {}
    DWORD GetUserID() const {return user;}
    bool IsServerAI() const {return ai;}
    bool IsRanLifePersistent() const {return persistent;}
};
struct GLPetField
{
    DWORD m_dwGUID,m_dwOwner,m_dwOwnerCharID,petID;
    SNATIVEID m_sMapID,m_sActiveSkillID_A,m_sActiveSkillID_B,m_sActiveSkillID_C;
    GLChar* m_pOwner;
    Land* m_pLandMan;
    int m_nFull;
    bool valid,serialize;
    std::vector<BYTE> equipment;
    GLPetField() : m_dwGUID(11),m_dwOwner(100),m_dwOwnerCharID(2),petID(37),m_sMapID(27,0),
        m_sActiveSkillID_A(26,1),m_sActiveSkillID_B(26,2),m_sActiveSkillID_C(26,3),
        m_pOwner(NULL),m_pLandMan(NULL),m_nFull(10),valid(true),serialize(true)
    {equipment.push_back(42);equipment.push_back(17);}
    bool IsValid() {return valid;}
    DWORD GetPetID() {return petID;}
    BOOL GETPUTONITEMS_BYBUF(CByteStream& output) const
    {output.bytes=equipment;return serialize;}
};
typedef GLPetField* PGLPETFIELD;
struct CServer {virtual ~CServer() {}};
struct CDbAction;
struct DBCall
{
    int kind,character,pet,value,main,sub;
    std::vector<BYTE> bytes;
    DBCall(int k,int c,int p,int v=0,int m=0,int s=0) :
        kind(k),character(c),pet(p),value(v),main(m),sub(s) {}
};
struct GLDBMan
{
    std::vector<CDbAction*> jobs;
    std::vector<DBCall> calls;
    unsigned failAt;
    GLDBMan() : failAt(0) {}
    void AddJob(CDbAction* job);
    bool Fail() const {return failAt!=0 && calls.size()==failAt;}
    int SetPetFull(int character,int pet,int full)
    {calls.push_back(DBCall(1,character,pet,full));return Fail() ? -1 : DB_OK;}
    int SetPetInven(int character,int pet,CByteStream& bytes)
    {DBCall call(2,character,pet);call.bytes=bytes.bytes;calls.push_back(call);return Fail() ? -1 : DB_OK;}
    int SetPetSkill(int character,int pet,int type,int main,int sub,int costumeMain,int costumeSub,int active)
    {
        if(type!=3 || costumeMain!=0 || costumeSub!=0) abort();
        calls.push_back(DBCall(3,character,pet,active,main,sub));return Fail() ? -1 : DB_OK;
    }
    int SetPetSkill_C(int character,int pet,int main,int sub,bool active)
    {calls.push_back(DBCall(4,character,pet,active ? 1 : 0,main,sub));return Fail() ? -1 : DB_OK;}
};
struct CDbAction
{
protected:
    GLDBMan* m_pDbManager;
public:
    CDbAction() : m_pDbManager(NULL) {}
    virtual ~CDbAction() {}
    void SetDbManager(GLDBMan* database) {m_pDbManager=database;}
    virtual int Execute(CServer*)=0;
};
void GLDBMan::AddJob(CDbAction* job) {job->SetDbManager(this);jobs.push_back(job);}
struct CFieldServer : CServer
{
    unsigned callbackCount;
    DWORD target;
    int insertionResult;
    std::vector<BYTE> message;
    CFieldServer() : callbackCount(0),target(DWORD(-1)),insertionResult(NET_OK) {}
    int InsertMsg(DWORD client,const void* value)
    {
        ++callbackCount;target=client;
        const NET_MSG_GENERIC* header=static_cast<const NET_MSG_GENERIC*>(value);
        const BYTE* begin=reinterpret_cast<const BYTE*>(value);
        message.assign(begin,begin+header->dwSize);
        return insertionResult;
    }
};
struct GLGaeaServer
{
    GLChar* actor;
    GLPetField* pet;
    GLDBMan* database;
    bool characterIndexed;
    GLGaeaServer() : actor(NULL),pet(NULL),database(NULL),characterIndexed(true) {}
    static GLGaeaServer& GetInstance() {static GLGaeaServer world;return world;}
    GLChar* GetChar(DWORD gaea) {return actor && actor->m_dwGaeaID==gaea ? actor : NULL;}
    GLChar* GetCharID(DWORD character)
    {return characterIndexed && actor && actor->m_dwCharID==character ? actor : NULL;}
    GLPetField* GetPET(DWORD guid) {return pet && guid==11 ? pet : NULL;}
    GLDBMan* GetDBMan() {return database;}
};

#include "OfflinePlayerPetSave.inl"

static unsigned assertions=0;
static void Check(bool condition,const char* description,int line)
{++assertions;if(!condition){printf("FAIL line %d: %s\n",line,description);exit(1);}}
#define CHECK(test) Check((test),#test,__LINE__)

struct Fixture
{
    Land land,foreignLand;
    GLChar actor;
    GLPetField pet;
    GLDBMan database;
    CFieldServer field;
    OfflinePlayer::Control owner;
    Fixture()
    {
        actor.m_pLandMan=&land;pet.m_pOwner=&actor;pet.m_pLandMan=&land;
        GLGaeaServer& world=GLGaeaServer::GetInstance();world.actor=&actor;world.pet=&pet;
        world.database=&database;world.characterIndexed=true;
        owner.user=actor.user;owner.character=actor.m_dwCharID;owner.fieldActor=actor.m_dwGaeaID;
        owner.map=actor.m_sMapID.dwID;owner.mode=OfflinePlayer::WIRE_BOT;
        owner.field=2;owner.channel=1;owner.boot=7;owner.generation=3;owner.token.Data1=99;
    }
    ~Fixture()
    {for(size_t i=0;i<database.jobs.size();++i)delete database.jobs[i];}
    OfflinePetSaveDetail::Snapshot Capture()
    {OfflinePetSaveDetail::Snapshot snapshot;CHECK(snapshot.Capture(actor));return snapshot;}
    int Execute(CServer* server=NULL)
    {
        CHECK(!database.jobs.empty());
        CDbAction* job=database.jobs.front();database.jobs.erase(database.jobs.begin());
        const int code=job->Execute(server ? server : &field);delete job;return code;
    }
    OfflinePetSaveDetail::Result Result()
    {
        CHECK(field.message.size()==sizeof(OfflinePetSaveDetail::Result));
        OfflinePetSaveDetail::Result result;memcpy(&result,&field.message[0],sizeof(result));return result;
    }
};

static void TestCapture()
{
    using namespace OfflinePetSaveDetail;
    {
        Fixture f;Snapshot s=f.Capture();
        CHECK(s.pet==37 && s.full==10 && s.character==2 && s.user==152);
        CHECK(s.actor==100 && s.map==f.actor.m_sMapID.dwID);
        CHECK(s.skillA.dwID==f.pet.m_sActiveSkillID_A.dwID);
        CHECK(s.equipment.bytes==f.pet.equipment);
        f.pet.equipment[0]=9;f.pet.m_nFull=800;CHECK(s.equipment.bytes[0]==42 && s.full==10);
        f.actor.m_dwPetGUID=GAEAID_NULL;CHECK(s.Capture(f.actor));CHECK(s.pet==0 && s.equipment.IsEmpty());
    }
    for(unsigned failure=0;failure<17;++failure)
    {
        Fixture f;Snapshot s=f.Capture();
        switch(failure)
        {
        case 0:f.actor.user=0;break;
        case 1:f.actor.m_dwCharID=0;break;
        case 2:f.actor.ai=true;break;
        case 3:f.actor.persistent=true;break;
        case 4:f.actor.m_pLandMan=NULL;break;
        case 5:GLGaeaServer::GetInstance().actor=NULL;break;
        case 6:GLGaeaServer::GetInstance().characterIndexed=false;break;
        case 7:f.actor.m_bGetPetFromDB=true;break;
        case 8:GLGaeaServer::GetInstance().pet=NULL;break;
        case 9:f.pet.m_dwGUID=19;break;
        case 10:f.pet.m_pOwner=NULL;break;
        case 11:f.pet.m_dwOwner=700;break;
        case 12:f.pet.m_dwOwnerCharID=700;break;
        case 13:f.pet.m_sMapID=SNATIVEID(2,0);break;
        case 14:f.pet.m_pLandMan=&f.foreignLand;break;
        case 15:f.pet.petID=0;break;
        default:f.pet.m_nFull=-1;break;
        }
        CHECK(!s.Capture(f.actor));CHECK(s.pet==0 && s.equipment.IsEmpty());
    }
    {
        Fixture f;Snapshot s;f.pet.serialize=false;CHECK(!s.Capture(f.actor));
        f.pet.serialize=true;f.pet.equipment.clear();CHECK(!s.Capture(f.actor));
    }
    {
        Fixture f;Snapshot s;f.pet.valid=false;f.pet.m_pLandMan=NULL;f.pet.m_nFull=0;
        CHECK(s.Capture(f.actor));CHECK(s.pet==37 && s.full==0);
    }
}

static void TestQueueAndDetachedSave()
{
    using namespace OfflinePetSaveDetail;
    Fixture f;Snapshot s=f.Capture();
    CHECK(Queue(&f.field,f.owner,s,17));CHECK(f.database.jobs.size()==1);
    // The job owns its byte/skill snapshot; no GLChar/GLPet survives in it.
    s.equipment.bytes[0]=6;s.full=999;s.skillA=SNATIVEID(26,70);
    GLGaeaServer::GetInstance().actor=NULL;GLGaeaServer::GetInstance().pet=NULL;
    CHECK(f.Execute()==NET_OK);CHECK(f.database.calls.size()==5);
    const DBCall& full=f.database.calls[0];CHECK(full.kind==1 && full.value==10);
    const DBCall& equipment=f.database.calls[1];CHECK(equipment.kind==2 && equipment.bytes[0]==42);
    const DBCall& a=f.database.calls[2];CHECK(a.kind==3 && a.main==26 && a.sub==1 && a.value==1);
    const DBCall& b=f.database.calls[3];CHECK(b.kind==3 && b.main==26 && b.sub==2 && b.value==2);
    const DBCall& c=f.database.calls[4];CHECK(c.kind==4 && c.main==26 && c.sub==3 && c.value==1);
    for(size_t i=0;i<f.database.calls.size();++i)
        CHECK(f.database.calls[i].character==2 && f.database.calls[i].pet==37);
    const Result result=f.Result();CHECK(result.success && result.sequence==17);
    CHECK(result.owner.SameOwner(f.owner));CHECK(f.field.callbackCount==1 && f.field.target==0);
    CHECK(result.nmg.nType==NET_MSG_OFFLINE_PET_SAVE_LOCAL);
}

static void TestFailuresAndRetry()
{
    using namespace OfflinePetSaveDetail;
    for(unsigned failedCall=1;failedCall<=5;++failedCall)
    {
        Fixture f;Snapshot s=f.Capture();f.database.failAt=failedCall;
        CHECK(Queue(&f.field,f.owner,s,5));CHECK(f.Execute()==NET_OK);
        CHECK(f.database.calls.size()==failedCall);CHECK(!f.Result().success);
        // Retrying identical absolute state is safe; no inventory consumption.
        f.database.failAt=0;f.database.calls.clear();
        CHECK(Queue(&f.field,f.owner,s,6));CHECK(f.Execute()==NET_OK);
        CHECK(f.database.calls.size()==5);CHECK(f.Result().success && f.Result().sequence==6);
        CHECK(f.pet.m_nFull==10 && f.pet.equipment[0]==42);
    }
    {
        Fixture f;Snapshot s=f.Capture();Save job(&f.field,f.owner,s,4);
        CHECK(job.Execute(&f.field)==NET_OK);CHECK(!f.Result().success);CHECK(f.database.calls.empty());
    }
    {
        Fixture f;Snapshot s=f.Capture();CFieldServer foreign;
        CHECK(Queue(&f.field,f.owner,s,4));CHECK(f.Execute(&foreign)==NET_ERROR);
        CHECK(f.field.callbackCount==0 && foreign.callbackCount==0 && f.database.calls.empty());
    }
    {
        Fixture f;Snapshot s=f.Capture();f.field.insertionResult=NET_ERROR;
        CHECK(Queue(&f.field,f.owner,s,4));CHECK(f.Execute()==NET_ERROR);
        CHECK(f.database.calls.size()==5 && f.field.callbackCount==1);
    }
    {
        Fixture f;Snapshot s=f.Capture();
        s.skillA=s.skillB=s.skillC=NATIVEID_NULL();
        CHECK(Queue(&f.field,f.owner,s,4));CHECK(f.Execute()==NET_OK);
        CHECK(f.database.calls.size()==2 && f.Result().success);
    }
}

static void TestQueueAdmission()
{
    using namespace OfflinePetSaveDetail;
    for(unsigned failure=0;failure<11;++failure)
    {
        Fixture f;Snapshot s=f.Capture();OfflinePlayer::Control owner=f.owner;
        CFieldServer* field=&f.field;DWORD sequence=1;
        switch(failure)
        {
        case 0:field=NULL;break;
        case 1:sequence=0;break;
        case 2:s.pet=0;break;
        case 3:s.character=0;break;
        case 4:s.full=-1;break;
        case 5:++owner.user;break;
        case 6:++owner.character;break;
        case 7:++owner.fieldActor;break;
        case 8:owner.mode=3;break;
        case 9:s.equipment.bytes.clear();break;
        default:GLGaeaServer::GetInstance().database=NULL;break;
        }
        CHECK(!Queue(field,owner,s,sequence));CHECK(f.database.jobs.empty());
    }
}

static void TestStoppedMapChange()
{
    using namespace OfflinePetSaveDetail;
    Fixture f;
    const DWORD admittedMap=f.owner.map;
    // A GM move stops the session, but the saved pet must match its current
    // owner map. Its result still identifies the original offline session.
    f.actor.m_sMapID=SNATIVEID(2,0);f.pet.m_sMapID=f.actor.m_sMapID;
    Snapshot snapshot=f.Capture();CHECK(snapshot.map!=admittedMap);
    CHECK(Queue(&f.field,f.owner,snapshot,9));CHECK(f.Execute()==NET_OK);
    const Result result=f.Result();CHECK(result.success);
    CHECK(result.owner.map==admittedMap && result.owner.SameOwner(f.owner));
}

int main()
{
    TestCapture();TestQueueAndDetachedSave();TestFailuresAndRetry();TestQueueAdmission();TestStoppedMapChange();
    printf("PASS: %u assertions against actual pet-save runtime; canonical DB/Field are mocks, no live SQL/game.\n",assertions);
    return 0;
}
