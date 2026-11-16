#pragma once
#include <windows.h>
#include <cstring>

namespace UFAccountReward
{
    enum Phase { Commit=0, Status=1 };
    enum Result { Success=0, Disabled=1, LowLevel=2, AlreadyClaimed=3,
        InvalidClass=4, NoSpace=5, Busy=6, DatabaseError=7, Indeterminate=8,
        InvalidRequest=9, DataMismatch=10, NotFound=11 };
    const DWORD MaxInventoryBytes=16U*1024U*1024U;
    struct Transaction
    {
        DWORD user,character,reward,mode,generation,classMask;
        GUID operation;
        const BYTE* before;
        const BYTE* after;
        DWORD beforeSize,afterSize,resultGeneration;
        Transaction() : user(0),character(0),reward(0),mode(Commit),generation(0),classMask(0),
            before(NULL),after(NULL),beforeSize(0),afterSize(0),resultGeneration(0)
        { ZeroMemory(&operation,sizeof(operation)); }
    };
    inline bool ValidIdentity(DWORD user,DWORD character)
    { return user>0 && user<=2147483647U && character>0 && character<=2147483647U; }
    inline bool ValidOperation(const GUID& operation)
    { const GUID empty={0};return std::memcmp(&operation,&empty,sizeof(empty))!=0; }
    inline bool ValidClass(DWORD value)
    {
        return value==1 || value==2 || value==4 || value==8 || value==64 || value==128 ||
            value==256 || value==512 || value==1024 || value==2048;
    }
}
