#include <stdio.h>
#include <stdlib.h>
#include "../Lib_Client/G-Logic/RanLife/RanLifeHunterProgression.h"
typedef unsigned long DWORD;
static DWORD tick=1000;static unsigned potionCalls,supportCalls,busyCalls;
static bool busy,pendingMob;
struct GLChar;struct GLGaeaServer{};
namespace RanLife{
 bool IsCommerceBusy(const GLChar&){++busyCalls;return busy;}
 bool HasHunterMobSkillPendingEffects(GLGaeaServer&,GLChar&){return pendingMob;}
 void TryHunterF6Potion(GLChar&,int,int,int){++potionCalls;}
 bool FrameHunterPartySupport(GLGaeaServer&,GLChar&,DWORD){++supportCalls;return true;}
}
static DWORD GetTickCount(){return tick;}
struct GLChar{
 bool persistent;DWORD user,m_dwCharID;GLGaeaServer* m_pGLGaeaServer;
 GLChar():persistent(true),user(20058),m_dwCharID(20058),m_pGLGaeaServer(NULL){}
 bool IsRanLifePersistent(){return persistent;}DWORD GetRanLifeUserNum(){return user;}
 void Frame(){
#include "ActorFrameServicesActual.inc"
 }
};
static unsigned checks;
#define CHECK(x) do{++checks;if(!(x)){printf("FAIL line%d %s\n",__LINE__,#x);exit(1);}}while(0)
int main(){
 for(unsigned role=0;role<7;++role)for(unsigned transfer=0;transfer<2;++transfer)for(unsigned field=0;field<2;++field)for(unsigned pending=0;pending<2;++pending){
  GLChar actor;GLGaeaServer server;actor.m_pGLGaeaServer=field?&server:NULL;
  if(role==1)actor.persistent=false;if(role==2)actor.user=actor.m_dwCharID=1;
  if(role==3)actor.user=actor.m_dwCharID=20000;if(role==4)actor.user=actor.m_dwCharID=20500;
  if(role==5)actor.m_dwCharID=20059;if(role==6)actor.user=actor.m_dwCharID=20499;
  busy=transfer!=0;pendingMob=pending!=0;potionCalls=supportCalls=busyCalls=0;actor.Frame();
  const bool hunter=role==0 || role==6;
  CHECK(potionCalls==(hunter && !busy?1U:0U));
  CHECK(supportCalls==(hunter && !busy && field && !pendingMob?1U:0U));
  CHECK(busyCalls==(hunter?1U:0U));
 }
 printf("PASS actual actor-frame service ownership checks=%u pointer-bytes=%u; helper ports mocked\n",checks,unsigned(sizeof(void*)));return 0;
}
