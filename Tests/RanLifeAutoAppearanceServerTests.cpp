#include <stdio.h>
#include <stdlib.h>
#include "../Lib_Client/G-Logic/RanLife/RanLifeAutoAppearance.h"
typedef unsigned long DWORD;
const DWORD USER_MERCHANT=7;
struct GLChar;
struct GLGaeaServer
{
    GLChar* actor; bool correctCharacter,correctSlot,correctMap,enabled,deployed;
    GLGaeaServer():actor(NULL),correctCharacter(true),correctSlot(true),correctMap(true),enabled(true),deployed(true){}
    GLChar* GetCharID(DWORD){return correctCharacter?actor:NULL;}
    GLChar* GetChar(DWORD){return correctSlot?actor:NULL;}
    void* GetByMapID(DWORD){return correctMap?this:NULL;}
    void* GetRanLifeDeployment(DWORD){return deployed?this:NULL;}
    bool IsRanLifeHuntEnabled(DWORD){return enabled;}
};
struct GLChar
{
    bool m_bUsingBot,m_bIsAFK,persistent,hunterRole;
    DWORD m_dwUserLvl,m_dwCharID,m_dwGaeaID,m_sMapID,user;
    GLGaeaServer storage;GLGaeaServer* server;void* m_pLandMan;
    GLChar():m_bUsingBot(false),m_bIsAFK(false),persistent(true),hunterRole(true),m_dwUserLvl(0),
        m_dwCharID(20050),m_dwGaeaID(1500),m_sMapID(27),user(20050),server(&storage),m_pLandMan(&storage)
        {storage.actor=this;}
    bool IsRanLifePersistent()const{return persistent;}
    GLGaeaServer* GetRanLifeFieldServer()const{return server;}
    DWORD GetRanLifeUserNum()const{return user;}
    DWORD GetNameStatus()const;
};
namespace RanLife {const int TOWN_HUNTER=0;inline int GetTownRole(const GLChar& actor){return actor.hunterRole?0:1;}}
#include "RanLifeAutoNameServerUnderTest.inc"
static unsigned long checks=0;
#define CHECK(x) do{++checks;if(!(x)){fprintf(stderr,"FAIL line%d: %s\n",__LINE__,#x);exit(1);}}while(0)
int main()
{
    GLChar actor;CHECK(actor.GetNameStatus()==1);CHECK(!actor.m_bUsingBot);
    actor.storage.enabled=false;CHECK(actor.GetNameStatus()==0);actor.storage.enabled=true;
    actor.storage.deployed=false;CHECK(actor.GetNameStatus()==0);actor.storage.deployed=true;
    actor.storage.correctCharacter=false;CHECK(actor.GetNameStatus()==0);actor.storage.correctCharacter=true;
    actor.storage.correctSlot=false;CHECK(actor.GetNameStatus()==0);actor.storage.correctSlot=true;
    actor.storage.correctMap=false;CHECK(actor.GetNameStatus()==0);actor.storage.correctMap=true;
    actor.m_pLandMan=NULL;CHECK(actor.GetNameStatus()==0);actor.m_pLandMan=&actor.storage;
    actor.server=NULL;CHECK(actor.GetNameStatus()==0);actor.server=&actor.storage;
    actor.m_bIsAFK=true;CHECK(actor.GetNameStatus()==2);actor.m_bIsAFK=false;
    actor.m_dwUserLvl=USER_MERCHANT;CHECK(actor.GetNameStatus()==4);actor.m_dwUserLvl=0;
    actor.hunterRole=false;CHECK(actor.GetNameStatus()==0);actor.hunterRole=true;
    actor.user=20000;actor.m_dwCharID=20000;CHECK(actor.GetNameStatus()==0);
    actor.user=20025;actor.m_dwCharID=20025;CHECK(actor.GetNameStatus()==0);
    actor.user=20050;actor.m_dwCharID=20051;CHECK(actor.GetNameStatus()==0);
    actor.m_dwCharID=20050;
    actor.persistent=false;
    for(unsigned flags=0;flags<8;++flags)
    {
        actor.m_bUsingBot=(flags&1)!=0;actor.m_bIsAFK=(flags&2)!=0;
        actor.m_dwUserLvl=(flags&4)?USER_MERCHANT:0;
        CHECK(actor.GetNameStatus()==flags);CHECK(actor.m_bUsingBot==((flags&1)!=0));
    }
    printf("PASS actual GetNameStatus adapter checks=%lu; fake Field/roles; no state/quota writes\n",checks);
    return 0;
}
