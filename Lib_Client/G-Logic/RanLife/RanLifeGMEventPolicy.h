#ifndef RANLIFE_GM_EVENT_POLICY_H
#define RANLIFE_GM_EVENT_POLICY_H
#include "RanLifeGMControlPolicy.h"
namespace RanLifeGmEvent
{
    enum Event { EVENT_NONE=0,TYRANNY,SCHOOL_WARS,CAPTURE_FLAG,EMPERIUM };
    // Native school exits in the RAN RETURN battle maps. Other maps keep their own movement rules.
    inline unsigned long SchoolExitGate(Event event,unsigned long map,unsigned long school,unsigned index)
    {
        if(school>=3)return 0xffffffffUL;
        static const unsigned long tyranny[3][2]={{2,18},{0,1},{6,24}};
        if(event==TYRANNY && map==222 && index<2)return tyranny[school][index];
        if(event==EMPERIUM && map==191 && index==0)return 7+school;
        return 0xffffffffUL;
    }
    inline bool Start(unsigned long action)
    {return action==RanLifeGm::ACTION_EVENT_PVP || action==RanLifeGm::ACTION_EVENT_OBJECTIVE || action==RanLifeGm::ACTION_EVENT_PLAN;}
    inline bool Cohort(unsigned long first,unsigned long count)
    {return first>=20050UL && first<=20499UL && count>=1UL && count<=450UL && count<=20500UL-first;}
    inline bool Entry(Event event,bool registration,bool battle)
    {return event!=EVENT_NONE && (registration || (battle && (event==TYRANNY || event==EMPERIUM)));}
    inline bool Objective(Event event,unsigned long kind)
    {return (event==TYRANNY && (kind==0 || kind==1)) || (event==EMPERIUM && (kind==0 || kind==2));}
    inline bool ProfileTarget(Event event,unsigned long target)
    {
        return event != EVENT_NONE && (target <= 1 ||
            (target == 2 && event == TYRANNY) || (target == 3 && event == EMPERIUM));
    }
    inline bool Lease(const char* lease)
    {
        if(!lease)return false;
        for(unsigned i=0;i<36;++i)if(!lease[i])return false;
        return lease[36]==0;
    }
    inline bool Target(bool active,bool participant,bool sameMap,bool alive,
        bool nativeEnemy,unsigned long serial,unsigned long expectedSerial)
    {return active && participant && sameMap && alive && nativeEnemy && serial && serial==expectedSerial;}
}
#endif
