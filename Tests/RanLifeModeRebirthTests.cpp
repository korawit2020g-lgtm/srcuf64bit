#include "../Lib_Client/G-Logic/RanLife/RanLifeMode.h"
#include <stdio.h>
#include <stdlib.h>
typedef unsigned long DWORD;
typedef unsigned short WORD;
typedef int BOOL;
typedef long HRESULT;
const BOOL FALSE=0,TRUE=1;
const HRESULT S_OK=0,S_FALSE=1;
const int EM_ACT_DIE=1,GLAT_IDLE=2,SKILL_SUMMON_MAX_CLIENT_NUM=2;
#define DEBUGMSG_WRITE(...) ((void)0)
struct D3DXVECTOR3 {float x,y,z;D3DXVECTOR3(float a=0,float b=0,float c=0):x(a),y(b),z(c){}};
struct SNATIVEID {DWORD dwID;SNATIVEID(DWORD id=0):dwID(id){}};
struct NET_MSG_GENERIC {};
struct SDROPOUTPETINFO {SDROPOUTPETINFO(DWORD,bool,bool){}};
namespace GLMSG {
struct SNETPC_REQ_REVIVE_DEATHTIMER_FB {};
struct SNETPC_REQ_REBIRTH : NET_MSG_GENERIC {bool bRegenEntryFailed;};
struct SNETPC_REQ_REBIRTH_FB {SNATIVEID sMapID;D3DXVECTOR3 vPos;WORD wNowHP,wNowMP,wNowSP;bool bRegenEntryFailed;};
}
namespace GLCONST_CHAR { SNATIVEID nidSTARTMAP[3];DWORD dwSTARTGATE[3]; }
struct Land {SNATIVEID GetMapID(){return SNATIVEID(8);}};
struct GLCHARLOGIC {static int recoveries;static void INIT_RECOVER(){++recoveries;}};
int GLCHARLOGIC::recoveries=0;
struct GLGaeaServer {
    RanLife::HuntDeployment deployment;
    bool assigned,placement;int attempts,clientMessages;
    GLGaeaServer():assigned(true),placement(true),attempts(0),clientMessages(0){deployment.active=true;deployment.map=8;}
    static GLGaeaServer& GetInstance(){static GLGaeaServer value;return value;}
    const RanLife::HuntDeployment* GetRanLifeDeployment(DWORD){return assigned?&deployment:NULL;}
    BOOL RequestReBirth(DWORD,const SNATIVEID& map,DWORD,const D3DXVECTOR3&)
    {++attempts;return placement&&map.dwID==deployment.map;}
    template<class T>void SENDTOCLIENT(DWORD,T*){++clientMessages;}
    template<class T>void SENDTOAGENT(DWORD,T*){}
    void ReserveDropOutPet(const SDROPOUTPETINFO&){}
    void SaveVehicle(DWORD,DWORD,bool){}
    void ReserveDropOutSummon(DWORD){}
};
struct GLChar:GLCHARLOGIC {
    bool dead,persistent,m_bDeathTimer;DWORD m_dwClientID,m_dwGaeaID,m_dwStartGate,m_dwPetGUID,m_dwSummonGUID_FLD[2];
    WORD m_wSchool;float m_fGenAge;SNATIVEID m_sStartMapID;D3DXVECTOR3 m_vStartPos,m_vPos;Land land;Land* m_pLandMan;
    struct Gauge {WORD wNow;Gauge():wNow(0){}} m_sHP,m_sMP,m_sSP;
    int legacy,penalties;
    GLChar():dead(true),persistent(true),m_bDeathTimer(false),m_dwClientID(7),m_dwGaeaID(1500),
        m_dwStartGate(99),m_dwPetGUID(0),m_wSchool(0),m_fGenAge(10),m_sStartMapID(2),m_pLandMan(&land),legacy(0),penalties(0)
        {m_dwSummonGUID_FLD[0]=m_dwSummonGUID_FLD[1]=0;}
    bool IsSTATE(int)const{return dead;}
    void ReSetSTATE(int){dead=false;}
    bool IsRanLifePersistent()const{return persistent;}
    DWORD GetRanLifeUserNum(){return 20050;}
    void DoReBirth2StartMap(){++legacy;}
    void TurnAction(int){}
    void ReBirthDecExp(){++penalties;}
    D3DXVECTOR3 GetPosition(){return m_vPos;}
    HRESULT MsgReqReBirth(NET_MSG_GENERIC*);
};
#include "RanLifeModeRebirthUnderTest.inc"
static unsigned checks=0;
static void Check(bool value,const char* reason){++checks;if(!value){fprintf(stderr,"FAIL: %s\n",reason);exit(1);}}
int main()
{
    GLGaeaServer& server=GLGaeaServer::GetInstance();
    GLMSG::SNETPC_REQ_REBIRTH request;request.bRegenEntryFailed=false;
    GLChar actor;
    server.placement=false;
    Check(actor.MsgReqReBirth(&request)==S_FALSE,"unavailable monster position defers rebirth");
    Check(actor.dead&&GLCHARLOGIC::recoveries==0&&actor.penalties==0,"failed placement does not clear death/recover/penalize");
    Check(actor.legacy==0&&server.attempts==1,"scoped no-gate failure never redirects to school");
    server.placement=true;
    request.bRegenEntryFailed=true;
    Check(actor.MsgReqReBirth(&request)==S_OK,"scoped canonical rebirth succeeds without any gate");
    Check(!actor.dead&&GLCHARLOGIC::recoveries==1&&actor.penalties==1,"successful placement keeps canonical recovery and EXP penalty");
    Check(actor.legacy==0&&actor.m_sStartMapID.dwID==2&&actor.m_dwStartGate==99,"scoped rebirth preserves checkpoint and skips legacy gate fallback");
    Check(server.attempts==2,"one authoritative placement per scoped attempt");
    GLChar timer;timer.m_bDeathTimer=true;
    Check(timer.MsgReqReBirth(&request)==FALSE&&timer.dead&&server.attempts==2,"death timer remains authoritative");
    GLChar human;human.persistent=false;request.bRegenEntryFailed=false;
    Check(human.MsgReqReBirth(&request)==S_OK&&human.legacy==1&&server.attempts==2,"human rebirth remains unchanged");
    GLChar legacy;server.assigned=false;
    Check(legacy.MsgReqReBirth(&request)==S_OK&&legacy.legacy==1,"unscoped persistent rebirth remains unchanged");
    GLChar alive;alive.dead=false;server.assigned=true;
    Check(alive.MsgReqReBirth(&request)==S_OK&&server.attempts==2,"living actor cannot request scoped rebirth");
    printf("RanLife production scoped rebirth: PASS (%u checks, mock Field)\n",checks);
    return 0;
}
