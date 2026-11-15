// The production save function is extracted verbatim by the runner. DB/native
// actor boundaries are mocked; each Assign deliberately poisons record padding.
#include <stdio.h>
#include <stdlib.h>
#include <stddef.h>
#include <string.h>
#include <vector>
typedef unsigned long DWORD;
typedef unsigned short WORD;
typedef unsigned char BYTE;
typedef int BOOL;
const BOOL TRUE=1,FALSE=0;
const int DB_OK=0,DB_ERROR=-1;
const DWORD RANLIFE_RUNTIME_LEASE_SECONDS=180;
static unsigned checks=0,assignments=0,serializations=0;
#define CHECK(value) do{++checks;if(!(value)){printf("FAIL %d: %s\n",__LINE__,#value);exit(1);}}while(0)

struct CByteStream
{
    std::vector<BYTE> bytes;
    void ClearBuffer(){bytes.clear();}
};
struct FakeItemCustom{__int64 born;DWORD id;WORD count;};
struct FakeSaveRecord{WORD x,y;FakeItemCustom custom;};
struct SCHARDATA2
{
    FakeSaveRecord record;bool serializeOK;
    SCHARDATA2():serializeOK(true)
    {
        memset(&record,0,sizeof(record));record.x=2;record.y=3;
        record.custom.born=123456;record.custom.id=0x00100004;record.custom.count=1;
    }
    void Assign(SCHARDATA2& source)
    {
        ++assignments;serializeOK=source.serializeOK;
        memset(&record,(assignments&1)?0x31:0x72,sizeof(record));
        record.x=source.record.x;record.y=source.record.y;
        record.custom=source.record.custom;
    }
    BOOL GETINVENTORYE_BYBUF(CByteStream& out)const
    {
        ++serializations;out.ClearBuffer();if(!serializeOK)return FALSE;
        const BYTE* begin=reinterpret_cast<const BYTE*>(&record);
        out.bytes.assign(begin,begin+sizeof(record));return TRUE;
    }
};
struct GLChar
{
    DWORD user,m_dwCharID,heartbeat,saveTick;bool persistent,uncertain;unsigned positionCalls;
    SCHARDATA2 data;
    GLChar():user(20058),m_dwCharID(20058),heartbeat(0),saveTick(0),persistent(true),uncertain(false),positionCalls(0){}
    bool IsRanLifePersistent()const{return persistent;}
    DWORD GetRanLifeUserNum()const{return user;}
    const char* GetRanLifeLeaseToken()const{return "11111111-2222-3333-4444-555555555555";}
    void SetRanLifeHeartbeatTick(DWORD tick){heartbeat=tick;}
    void SetRanLifeSaveTick(DWORD tick){saveTick=tick;}
    void SavePosition(){++positionCalls;}
    SCHARDATA2& GetCharData2(){return data;}
};
typedef GLChar* PGLCHAR;
namespace RanLife{bool IsHunterPotionRecoveryUncertain(const GLChar& actor){return actor.uncertain;}}
DWORD GetTickCount(){return 12345;}
struct COdbcManager
{
    static COdbcManager* instance;
    bool renewOK,saveOK,markOK;unsigned renewCalls,saveCalls,markCalls;
    CByteStream persisted;const SCHARDATA2* savedObject;
    COdbcManager():renewOK(true),saveOK(true),markOK(true),renewCalls(0),saveCalls(0),markCalls(0),savedObject(NULL){instance=this;}
    static COdbcManager* GetInstance(){return instance;}
    bool RenewRanLifeLease(DWORD user,DWORD field,DWORD duration,const char* lease)
    {++renewCalls;CHECK(user==20058 && field==0 && duration==180 && strlen(lease)==36);return renewOK;}
    int SaveCharacter(SCHARDATA2* data)
    {++saveCalls;savedObject=data;if(!saveOK)return DB_ERROR;return data->GETINVENTORYE_BYBUF(persisted)?DB_OK:DB_ERROR;}
    bool MarkRanLifeSaved(DWORD user,DWORD cha,DWORD field,const char* lease)
    {++markCalls;CHECK(user==20058 && cha==user && field==0 && strlen(lease)==36);return markOK;}
};
COdbcManager* COdbcManager::instance=NULL;
struct CConsoleMessage
{
    static CConsoleMessage* GetInstance(){static CConsoleMessage value;return &value;}
    void Write(const char*,...){ }
};
struct GLGaeaServer
{
    DWORD m_dwFieldSvrID;GLChar* slotActor;
    GLGaeaServer():m_dwFieldSvrID(0),slotActor(NULL){}
    DWORD GetMaxClient()const{return 2;}
    PGLCHAR GetChar(DWORD slot){return slot==0?slotActor:NULL;}
    BOOL SaveRanLifePersistentAI(DWORD user,CByteStream* savedInventory=NULL);
};
#include "PersistentFindUnderTest.inc"
#include "PersistentSaveUnderTest.inc"

static void TestSameSnapshot()
{
    CHECK(offsetof(FakeSaveRecord,custom)>sizeof(WORD)*2);
    assignments=0;serializations=0;
    GLGaeaServer field;GLChar actor;field.slotActor=&actor;COdbcManager db;
    // This reproduces the old caller: independently Assign a before-image.
    SCHARDATA2 independent;independent.Assign(actor.GetCharData2());CByteStream oldBefore;
    CHECK(independent.GETINVENTORYE_BYBUF(oldBefore));
    CHECK(field.SaveRanLifePersistentAI(actor.user));
    CHECK(oldBefore.bytes!=db.persisted.bytes);
    CHECK(independent.record.custom.id==actor.data.record.custom.id && independent.record.x==actor.data.record.x);
    // New caller obtains bytes from the exact object passed to SaveCharacter.
    CByteStream exact;const unsigned beforeAssignments=assignments;
    CHECK(field.SaveRanLifePersistentAI(actor.user,&exact));
    CHECK(assignments==beforeAssignments+1 && exact.bytes==db.persisted.bytes);
    CHECK(!exact.bytes.empty() && actor.positionCalls==2 && actor.heartbeat==12345 && actor.saveTick==12345);
    // Ordinary one-argument calls still work and do not request extra capture.
    const unsigned beforeSerializations=serializations;
    CHECK(field.SaveRanLifePersistentAI(actor.user));
    CHECK(serializations==beforeSerializations+1);
}
static void TestFailureFences()
{
    for(int output=0;output<2;++output)
    for(int failure=0;failure<9;++failure)
    {
        GLGaeaServer field;GLChar actor;field.slotActor=&actor;COdbcManager db;CByteStream image;
        image.bytes.push_back(0xee);const unsigned beforeAssignments=assignments;
        if(failure==1)field.slotActor=NULL;
        if(failure==2)actor.persistent=false;
        if(failure==3)actor.uncertain=true;
        if(failure==4)COdbcManager::instance=NULL;
        if(failure==5)db.renewOK=false;
        if(failure==6)actor.data.serializeOK=false;
        if(failure==7)db.saveOK=false;
        if(failure==8)db.markOK=false;
        const BOOL result=field.SaveRanLifePersistentAI(actor.user,output?&image:NULL);
        CHECK(result==(failure==0?TRUE:FALSE));
        if(failure>=1 && failure<=5)CHECK(assignments==beforeAssignments && !db.saveCalls && !db.markCalls);
        if(failure==6 && output)CHECK(!db.saveCalls && !db.markCalls && image.bytes.empty());
        if(failure==7)CHECK(db.saveCalls==1 && !db.markCalls);
        if(failure==8)CHECK(db.saveCalls==1 && db.markCalls==1);
        if(output && failure==0)CHECK(image.bytes==db.persisted.bytes && db.saveCalls==1 && db.markCalls==1);
        // A FALSE result must never be treated as permission to publish image.
        if(output && (failure==7 || failure==8))CHECK(!image.bytes.empty() && result==FALSE);
    }
    GLGaeaServer field;GLChar human;human.persistent=false;field.slotActor=&human;COdbcManager db;
    CHECK(!field.SaveRanLifePersistentAI(human.user) && !db.renewCalls);
    human.persistent=true;CHECK(!field.SaveRanLifePersistentAI(20100) && !db.renewCalls);
}
int main()
{
    TestSameSnapshot();TestFailureFences();
    printf("PASS actual persistent save snapshot checks=%u pointer-bytes=%u; actor/DB boundaries mocked\n",checks,unsigned(sizeof(void*)));
    return 0;
}
