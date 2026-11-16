#pragma once
#include "../../Lib_Network/s_NetGlobal.h"
#include <windows.h>
#include <cstring>

namespace UFRebirth
{
    const EMNET_MSG RequestType=EMNET_MSG(NET_MSG_BASE+3876);
    const EMNET_MSG ReplyType=EMNET_MSG(NET_MSG_BASE+3877);
    enum { RequiredLevel=260, ResetLevel=200, Cost=50, Limit=20, Version=1 };
    enum Phase { Preview=0, Commit=1, Status=2 };
    enum Result { Success=0, Disabled, WrongLevel, LimitReached, Unsafe,
        InsufficientPoints, QuoteExpired, DatabaseError, Indeterminate, Busy, InvalidSettings };
    inline bool SameOperation(const GUID& a,const GUID& b)
    { return std::memcmp(&a,&b,sizeof(GUID))==0; }
    inline bool ValidOperation(const GUID& value)
    { const GUID empty={0}; return !SameOperation(value,empty); }
    inline bool ValidIdentity(unsigned user,unsigned character)
    { return user>0 && user<=2147483647U && character>0 && character<=2147483647U; }

#pragma pack(push,1)
    struct Request
    {
        NET_MSG_GENERIC nmg;
        DWORD version,phase,nonce,round;
        GUID operation;
        Request() : version(Version),phase(Preview),nonce(0),round(0)
        { ZeroMemory(&operation,sizeof(operation));nmg.nType=RequestType;nmg.dwSize=sizeof(*this); }
    };
    struct Reply
    {
        NET_MSG_GENERIC nmg;
        DWORD version,phase,nonce,result,character,round,extraStats,extraSkills,level;
        LONGLONG points,onlinePoints;
        GUID operation;
        Reply() : version(Version),phase(Preview),nonce(0),result(DatabaseError),character(0),
            round(0),extraStats(0),extraSkills(0),level(0),points(0),onlinePoints(0)
        { ZeroMemory(&operation,sizeof(operation));nmg.nType=ReplyType;nmg.dwSize=sizeof(*this); }
    };
#pragma pack(pop)
    typedef char RequestWireSize[(sizeof(Request)==40)?1:-1];
    typedef char ReplyWireSize[(sizeof(Reply)==76)?1:-1];
    struct State
    {
        Reply quote;
        DWORD tick,nonce;
        bool quoted,completed,uncertain;
        State() : tick(0),nonce(0),quoted(false),completed(false),uncertain(false) {}
    };
    struct Transaction
    {
        DWORD user,character,round,mode,stats[6],remaining,skillPoints,statsPerLevel,skillsPerLevel;
        GUID operation;
        Reply reply;
        Transaction() : user(0),character(0),round(0),mode(Preview),remaining(0),skillPoints(0),
            statsPerLevel(0),skillsPerLevel(0)
        { ZeroMemory(stats,sizeof(stats));ZeroMemory(&operation,sizeof(operation)); }
    };
}
