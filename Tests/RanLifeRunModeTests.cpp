#include "../Lib_Client/G-Logic/RanLife/RanLifePilot.h"
#include <stdio.h>
#include <stdlib.h>

typedef int BOOL;
const BOOL TRUE = 1;
const BOOL FALSE = 0;
const unsigned int EM_ACT_RUN = 1;
struct D3DXVECTOR3
{
    float x, y, z;
    D3DXVECTOR3(float a,float b,float c) : x(a), y(b), z(c) {}
};
struct MoveMock
{
    bool active;
    MoveMock() : active(false) {}
    BOOL PathIsActive() const { return active ? TRUE : FALSE; }
};
struct GLChar
{
    MoveMock m_actorMove;
    unsigned int state, begins, stops;
    bool allowed, pathResult, pathActiveResult, runAtBegin;
    GLChar() : state(0), begins(0), stops(0), allowed(true),
        pathResult(true), pathActiveResult(true), runAtBegin(false) {}
    BOOL CanRunRanLifePilot() const { return allowed ? TRUE : FALSE; }
    void SetSTATE(unsigned int mask) { state |= mask; }
    void ReSetSTATE(unsigned int mask) { state &= ~mask; }
    BOOL BeginMovePath(const D3DXVECTOR3&)
    {
        ++begins; runAtBegin=(state & EM_ACT_RUN)!=0;
        m_actorMove.active=pathActiveResult;
        return pathResult ? TRUE : FALSE;
    }
    BOOL StopRanLifeMove() { ++stops; m_actorMove.active=false; return TRUE; }
    BOOL BeginRanLifeMove(const D3DXVECTOR3& target, BOOL bRun = TRUE);
};
#include "RanLifeRunUnderTest.inc"

namespace
{
    unsigned int checks=0;
    void Check(bool value,const char* label)
    { ++checks; if(!value) { fprintf(stderr,"FAIL: %s\n",label); exit(1); } }
}
int main()
{
    const D3DXVECTOR3 destination(10,0,0);
    GLChar actor;
    actor.state=8; // Preserve unrelated character flags.
    Check(actor.BeginRanLifeMove(destination)!=FALSE,"valid AI begins path");
    Check(actor.runAtBegin,"run state set before shared speed calculation/broadcast");
    Check(actor.state==9,"unrelated action flags retained");
    Check(actor.begins==1 && actor.stops==0,"one move without extra cancellation");
    Check(actor.BeginRanLifeMove(destination)==FALSE,"active path rejects duplicate move");
    Check(actor.begins==1,"duplicate move does not reissue path");
    for(int test=0;test<2;++test)
    {
        GLChar denied;
        denied.allowed=(test!=0);
        const D3DXVECTOR3 target(test==1 ? 1.0e20f : 10.0f,0,0);
        Check(denied.BeginRanLifeMove(target)==FALSE,"policy or invalid position rejected");
        Check(denied.state==0 && denied.begins==0,"rejected actor is not mutated");
    }
    for(int test=0;test<2;++test)
    {
        GLChar failed;
        failed.pathResult=(test!=0); failed.pathActiveResult=false;
        Check(failed.BeginRanLifeMove(destination)==FALSE,"navmesh rejection or missing path fails");
        Check(failed.stops==1 && !failed.m_actorMove.active,"failed move cancels path");
    }
    GLChar running;
    running.state=EM_ACT_RUN;
    Check(running.BeginRanLifeMove(destination)!=FALSE && running.runAtBegin,"already running stays running");
    GLChar walking;
    walking.state=EM_ACT_RUN;
    Check(walking.BeginRanLifeMove(destination,FALSE)!=FALSE && !walking.runAtBegin,
        "walk choice clears run state before shared speed calculation");
    printf("Ran Life Run Mode: PASS (%u checks, exact production entry, mock path/transport, pointer size %u)\n",
        checks,unsigned(sizeof(void*)));
    return 0;
}
