// Actual SaveCharDB plus actual reserved-logout save branch; fake DB queue.
#include <stdio.h>
#include <stdlib.h>
typedef unsigned long DWORD;typedef int BOOL;
const BOOL TRUE=1,FALSE=0;const DWORD CLUB_NULL=0xffffffffUL;
static unsigned checks=0;
#define CHECK(value) do{++checks;if(!(value)){printf("FAIL %d: %s\n",__LINE__,#value);exit(1);}}while(0)
struct GLChar
{
    DWORD m_dwClientID,m_dwGaeaID,m_dwGuild,m_dwCharID,user;bool serverAI,persistent,quarantined;unsigned positionSaves;
    GLChar():m_dwClientID(100),m_dwGaeaID(50),m_dwGuild(CLUB_NULL),m_dwCharID(20058),user(20058),
        serverAI(false),persistent(false),quarantined(false),positionSaves(0){}
    bool IsServerAI()const{return serverAI;}bool IsRanLifePersistent()const{return serverAI&&persistent;}
    DWORD GetRanLifeUserNum()const{return user;}DWORD GetUserID()const{return user;}void SavePosition(){++positionSaves;}
};
typedef GLChar* PGLCHAR;
struct CDbActSaveChar
{
    bool playerFence;CDbActSaveChar():playerFence(false){}
    bool SetInfo(DWORD,DWORD,GLChar*,BOOL player){playerFence=player!=FALSE;return true;}
};
struct Queue
{
    unsigned count;bool lastFence;Queue():count(0),lastFence(false){}
    void AddJob(CDbActSaveChar* job){++count;lastFence=job->playerFence;delete job;}
};
struct GLCLUB{DWORD m_dwMasterID;unsigned saved;GLCLUB():m_dwMasterID(20058),saved(0){}void SAVESTORAGE2DB(){++saved;}};
struct ClubMan{GLCLUB club;GLCLUB* GetClub(DWORD){return &club;}};
class GLGaeaServer
{
public:
    GLChar* actor;Queue queue;Queue* m_pDBMan;ClubMan clubs;unsigned syncCalls,playerFences;bool syncResult;
    static GLGaeaServer* current;
    GLGaeaServer():actor(NULL),m_pDBMan(&queue),syncCalls(0),playerFences(0),syncResult(true){current=this;}
    static GLGaeaServer& GetInstance(){return *current;}
    PGLCHAR GetChar(DWORD id){return actor && actor->m_dwGaeaID==id?actor:NULL;}
    ClubMan& GetClubMan(){return clubs;}
    void SetSaveDBUserID(DWORD,BOOL player){if(player)++playerFences;}
    BOOL SaveRanLifePersistentAI(DWORD user){++syncCalls;CHECK(actor && actor->user==user);return syncResult && !actor->quarantined;}
    BOOL SaveCharDB(DWORD);
    void ReservedSaveBranch()
    {
        PGLCHAR pChar=actor;
#include "AIReservedSaveUnderTest.inc"
    }
};
GLGaeaServer* GLGaeaServer::current=NULL;
#include "AISaveCharUnderTest.inc"
static void TestHumanAndAI()
{
    for(int ai=0;ai<2;++ai)
    for(int persistent=0;persistent<2;++persistent)
    for(int uncertain=0;uncertain<2;++uncertain)
    for(int saveSucceeds=0;saveSucceeds<2;++saveSucceeds)
    {
        GLGaeaServer field;GLChar actor;field.actor=&actor;actor.serverAI=ai!=0;actor.persistent=persistent!=0;
        actor.quarantined=uncertain!=0;field.syncResult=saveSucceeds!=0;
        const BOOL result=field.SaveCharDB(actor.m_dwGaeaID);
        if(!ai)
        {CHECK(result==TRUE && field.queue.count==1 && field.queue.lastFence && field.playerFences==1 && actor.positionSaves==1);CHECK(!field.syncCalls);}
        else if(persistent)
        {CHECK(result==(saveSucceeds && !uncertain?TRUE:FALSE) && !field.queue.count && field.syncCalls==1);CHECK(!field.playerFences && !actor.positionSaves);}
        else
        {CHECK(result==TRUE && !field.queue.count && !field.syncCalls && !field.playerFences && !actor.positionSaves);}
        field.queue=Queue();field.syncCalls=0;
        field.ReservedSaveBranch();
        if(!ai)CHECK(field.queue.count==1 && field.queue.lastFence && !field.syncCalls);
        else CHECK(!field.queue.count && field.syncCalls==unsigned(persistent));
    }
    GLGaeaServer absent;CHECK(absent.SaveCharDB(99)==TRUE && !absent.queue.count && !absent.syncCalls);
    GLChar human;absent.actor=&human;absent.m_pDBMan=NULL;
    CHECK(absent.SaveCharDB(human.m_dwGaeaID)==TRUE && !absent.queue.count);
}
int main()
{
    TestHumanAndAI();
    printf("PASS actual AI queued-save guards checks=%u pointer-bytes=%u; native save/DB queue mocked\n",checks,unsigned(sizeof(void*)));
    return 0;
}
