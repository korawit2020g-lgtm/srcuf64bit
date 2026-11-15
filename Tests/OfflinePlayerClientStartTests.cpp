#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <string>
#include <vector>

struct D3DXVECTOR3 {float x,y,z;D3DXVECTOR3(float a=0,float b=0,float c=0):x(a),y(b),z(c){}};
#include "ClientStartBotTypes.generated.h"
typedef int EMNET_MSG;
enum {NET_MSG_GCTRL=10000,NET_MSG_BASE=20000};
struct NET_MSG_GENERIC {DWORD dwSize;EMNET_MSG nType;};
#include "OfflinePlayerMessages.h"
static unsigned long checks=0;
static void Require(bool value,const char* text){++checks;if(!value){fprintf(stderr,"FAIL: %s\n",text);exit(1);}}
namespace RANPARAM {static bool bUseAutoPilot=true;}
namespace NS_UITEXTCOLOR {enum {DISABLE=1,PALEGREEN=2};}
enum {AUTOSYSTEM_TYPE_SKILL=1,EMREQ_BOT_STATUS_UPDATE=2,EMACTAR_NULL=0};
namespace GLMSG {struct SNETPC_REQ_AUTOSYSTEM {int emTYPE,emREQ;BOOL bPotionActive,bPremiumBot;};}
static unsigned int approvalsRequested=0,sent=0,agentSent=0;
static unsigned int exitWaits=0;
static OfflinePlayer::Request lastRequest;
static std::string lastText;
static void SendToField(const GLMSG::SNETPC_REQ_AUTOSYSTEM*){++approvalsRequested;}
static void SendToField(const OfflinePlayer::Request* value){++sent;lastRequest=*value;}
static void SendToAgent(const OfflinePlayer::Request*){++agentSent;}
#define NETSENDTOFIELD(value) SendToField(value)
#define NETSEND(value) SendToAgent(value)
#define ID2GAMEINTEXT(value) value
class DxGlobalStage {
public:
 static DxGlobalStage& GetInstance(){static DxGlobalStage value;return value;}
 void BeginOfflineExitWait(){++exitWaits;}
};
class CInnerInterface {
public:
 static CInnerInterface& GetInstance(){static CInnerInterface value;return value;}
 void PrintConsoleText(const char* value){lastText=value;}
 void PrintMsgText(int,const char* value){lastText=value;}
};
struct SMAPNODE {bool bBotCardEnable;SMAPNODE():bBotCardEnable(true){}};
struct Land {DWORD GetMapID(){return 1;}};
typedef Land* PLANDMANCLIENT;
struct Move {bool active;Move():active(false){}bool PathIsActive(){return active;}void Stop(){active=false;}};
struct Act {int emACTAR;Act():emACTAR(0){}};
struct Reaction {void RESET(){}};
class GLCharacter {
public:
 SBOT_SYSTEM m_BotSystem;
 bool m_bRunBot,m_bBotStartPending,m_bBotPremiumMode,m_bLastBotStatusSent;
 bool m_bAutoLoot,m_bBotFLeader,m_bBotLockSpot,quest,travel;
 float m_fBotSkillDelay;Move m_actorMove;Act m_sACTAR;Reaction m_sREACTION;
 GLCharacter():m_bRunBot(false),m_bBotStartPending(false),m_bBotPremiumMode(false),m_bLastBotStatusSent(false),
  m_bAutoLoot(false),m_bBotFLeader(false),m_bBotLockSpot(false),quest(false),travel(false),m_fBotSkillDelay(0){}
 const SBOT_SYSTEM& GetBotSystem()const{return m_BotSystem;}
 bool IsAutoQuestActive(){return quest;}bool IsAutoQuestTravelAllowed(){return travel;}
 bool IsBotAutomationActive()const;
 void ReqApplyBotSystem(SBOT_SYSTEM*);
 void ReqStopBotSystem();
};
class GLGaeaClient {
public:
 GLCharacter* actor;SMAPNODE node;Land land;
 GLGaeaClient():actor(0){}
 static GLGaeaClient& GetInstance(){static GLGaeaClient value;return value;}
 GLCharacter* GetCharacter(){return actor;}
 PLANDMANCLIENT GetActiveMap(){return &land;}
 SMAPNODE* FindMapNode(DWORD){return &node;}
};
struct Args {int count;int GetSize()const{return count;}};
#include "ClientStartActual.generated.h"

static void Reset(GLCharacter& character){
 character=GLCharacter();GLGaeaClient::GetInstance().actor=&character;
 GLGaeaClient::GetInstance().node.bBotCardEnable=true;RANPARAM::bUseAutoPilot=true;
 approvalsRequested=sent=agentSent=exitWaits=0;lastText.clear();
}
static void Approve(GLCharacter& c){
 // Server approval is simulated; the actual IsBotAutomationActive predicate
 // and ReqApplyBotSystem/ReqStopBotSystem/command bodies are source-extracted.
 c.m_bRunBot=true;c.m_bBotStartPending=false;c.m_BotSystem.m_bRunning=TRUE;c.m_bLastBotStatusSent=true;
}
static bool Run(const char* command){Args args;args.count=1;return ActualCommand(command,args);}
static bool Old(const char* command){Args args;args.count=1;return PreviousCommand(command,args);}
static bool RouteOld(const char* command){Args args;args.count=1;return PreviousRoutingCommand(command,args);}
static void TestReapplyRegression(){
 GLCharacter c;Reset(c);SBOT_SYSTEM config;config.m_Skill.m_bActive=TRUE;config.m_Skill.m_bUseSlot[0]=TRUE;
 c.ReqApplyBotSystem(&config);
 Require(approvalsRequested==1 && c.m_bBotStartPending && !c.m_bRunBot,"Fresh config requests server approval, not local admission");
 Require(Run("/offline_bot") && sent==0 && lastText.find("not running")!=std::string::npos,"Pending server approval cannot start Offline");
 Approve(c);c.ReqApplyBotSystem(&config);
 Require(c.m_bRunBot && c.IsBotAutomationActive() && !c.m_BotSystem.m_bRunning,"Actual ApplyConfig path reproduces stale copied running flag");
 Require(approvalsRequested==1,"Approved same-mode config does not request permission twice");
 Require(Old("/offline_bot") && sent==0,"Previous actual command falsely rejects approved bot after reapply");
 Require(RouteOld("/offline_bot") && sent==0 && agentSent==1,"Previous routing sends Offline Bot to Agent instead of Field");
 Require(Run("/offline_bot") && sent==1 && agentSent==1 && lastRequest.Valid(),"Fixed actual command sends approved Offline Bot to Field");
 c.ReqApplyBotSystem(&c.m_BotSystem);
 Require(Run("/offline_bot") && sent==2,"Self-alias reapply also remains admitted");
 config.m_Follow.m_bActive=TRUE;c.ReqApplyBotSystem(&config);
 Require(approvalsRequested==2 && !c.m_bRunBot && c.m_bBotStartPending,"License mode change still requires fresh server approval");
 Require(Run("/offline_bot") && sent==2,"Mode-change pending cannot send Offline");
 c.ReqStopBotSystem();Require(!c.IsBotAutomationActive(),"Stopping bot revokes runtime activity");
 Require(Run("/offline_bot") && sent==2,"Stopped bot remains denied");
 Reset(c);config.RESET();config.m_Skill.m_bActive=TRUE;config.m_bRunning=TRUE;c.ReqApplyBotSystem(&config);
 Require(!c.m_bRunBot && c.m_bBotStartPending,"Caller-provided copied flag cannot grant running permission");
 Require(Run("/offline_bot") && sent==0,"No bypass with fabricated copied flag");
}
static void TestFlagMatrix(){
 for(unsigned int runtime=0;runtime<2;++runtime)for(unsigned int shadow=0;shadow<2;++shadow)for(unsigned int mask=0;mask<32;++mask){
  GLCharacter c;Reset(c);c.m_BotSystem.m_Skill.m_bActive=TRUE;c.m_bRunBot=runtime!=0;
  c.m_BotSystem.m_bRunning=shadow?TRUE:FALSE;
  c.m_BotSystem.m_Box.m_bActive=(mask&1)?TRUE:FALSE;c.m_BotSystem.m_Follow.m_bActive=(mask&2)?TRUE:FALSE;
  c.m_BotSystem.m_Macro.m_bActive=(mask&4)?TRUE:FALSE;c.m_BotSystem.m_HotKey.m_bActive=(mask&8)?TRUE:FALSE;
  c.m_BotSystem.m_bAutoQuest=(mask&16)?TRUE:FALSE;
  const char* expected=!runtime?"not running":(mask&1)?"Q-Box":(mask&2)?"Follow":(mask&4)?"Macro":(mask&8)?"Hotkeys":(mask&16)?"AutoQuest":"request sent";
  Require(Run("/offline_bot"),"Recognized Offline Bot command is consumed");
  Require(sent==((runtime && mask==0)?1u:0u),"All unsupported features remain denied independently of copied flag");
  Require(lastText.find(expected)!=std::string::npos,"Diagnostic identifies the first actual failed condition");
 }
}
static void TestWireAndRange(){
 for(unsigned int mask=0;mask<16;++mask){
  GLCharacter c;Reset(c);c.m_BotSystem.m_Skill.m_bActive=TRUE;Approve(c);
  for(unsigned int bit=0;bit<4;++bit)c.m_BotSystem.m_Skill.m_bUseSlot[bit]=(mask&(1u<<bit))?TRUE:FALSE;
  Require(Run("/offline_bot") && sent==1,"Every supported F1-F4 mask, including basic attack, can send");
  Require(lastRequest.mode==OfflinePlayer::WIRE_BOT && lastRequest.barMask==mask && lastRequest.radius==90 && lastRequest.Valid(),"Actual request preserves version/mode/bar mask/radius ABI");
 }
 const int ranges[]={-1,0,49,50,90,300,301,2147483647};
 for(unsigned int i=0;i<sizeof(ranges)/sizeof(ranges[0]);++i){
  GLCharacter c;Reset(c);c.m_BotSystem.m_Skill.m_bActive=TRUE;c.m_BotSystem.m_Skill.m_nRange=ranges[i];Approve(c);
  const bool expected=ranges[i]>=50 && ranges[i]<=300;
  Require(Run("/offline_bot") && sent==(expected?1u:0u),"Range boundaries remain enforced without narrowing bypass");
 }
 GLCharacter c;Reset(c);Require(RouteOld("/offline_afk") && sent==0 && agentSent==1,"Previous routing sends Offline AFK to Agent instead of Field");
 Reset(c);Require(Run("/offline_afk") && sent==1 && agentSent==0,"AFK sends to Field and does not require Bot to be running");
 Require(lastRequest.mode==OfflinePlayer::WIRE_AFK && lastRequest.barMask==0 && lastRequest.radius==0 && lastRequest.Valid(),"AFK wire remains unchanged");
 Reset(c);GLGaeaClient::GetInstance().actor=0;Require(Run("/offline_bot") && sent==0,"Missing actor is denied safely");
 Reset(c);Args args;args.count=2;Require(ActualCommand("/offline_bot",args) && sent==0,"Unexpected arguments cannot send a request");
 Require(!Run("/other") && sent==0,"Unrelated commands continue through normal dispatch");
}
static void TestConfirmedRequest(){
 GLCharacter c;Reset(c);c.m_BotSystem.m_Skill.m_bActive=TRUE;Approve(c);
 Require(RequestOfflinePlayer(OfflinePlayer::WIRE_BOT) && sent==1 && agentSent==0 && exitWaits==0,
  "Modal-confirmed Offline Bot sends only to Field before its UI callback hides the window");
 Reset(c);
 Require(RequestOfflinePlayer(OfflinePlayer::WIRE_AFK) && sent==1 && agentSent==0 && exitWaits==0,
  "Modal-confirmed Offline AFK sends only to Field before its UI callback hides the window");
}
int main(){
 Require(sizeof(OfflinePlayer::Request)==24,"No protocol/layout change");
 TestReapplyRegression();TestFlagMatrix();TestWireAndRange();TestConfirmedRequest();
 printf("Offline ClientStart actual-source regression: PASS (%lu checks), pointer=%u; game/network/approval mocked\n",checks,static_cast<unsigned int>(sizeof(void*)));
 return 0;
}
