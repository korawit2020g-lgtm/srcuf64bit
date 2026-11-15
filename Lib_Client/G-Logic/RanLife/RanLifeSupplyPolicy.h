#pragma once
#include "RanLifeAdmissionPolicy.h"
namespace RanLife
{
    struct HunterSupplyTrip
    {
        UInt32 originalMap,merchantMap,merchant,merchantNative,nextAction,deadline,retryAfter,failures;
        AdmissionRevision revision;
        bool active;
        HunterSupplyTrip():originalMap(0),merchantMap(0),merchant(0),merchantNative(0),
            nextAction(0),deadline(0),retryAfter(0),failures(0),revision(0),active(false){}
        bool Matches(UInt32 map,AdmissionRevision current)const
        {return active && revision>0 && map==originalMap && current==revision;}
        static bool NeedRefill(UInt32 stock){return stock<=16U;}
        static bool Enough(UInt32 stock){return stock>=600U;}
        static bool Ready(UInt32 now,UInt32 due){return UInt32(now-due)<0x80000000U;}
        void Begin(UInt32 map,UInt32 shopMap,UInt32 npc,UInt32 native,
            AdmissionRevision current,UInt32 now)
        {
            originalMap=map;merchantMap=shopMap;merchant=npc;merchantNative=native;
            revision=current;nextAction=now+500U;deadline=now+30000U;failures=0;active=true;
        }
        void End(UInt32 now){active=false;retryAfter=now+60000U;}
    };
}
