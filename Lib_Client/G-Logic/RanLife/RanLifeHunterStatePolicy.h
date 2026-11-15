#pragma once
#include "RanLifeAdmissionPolicy.h"
namespace RanLife
{
    struct HunterFieldStateAwayProof
    {
        UInt32 generation,map,desiredMap,started;
        AdmissionRevision revision;
        HunterFieldStateAwayProof():generation(0),map(0),desiredMap(0),started(0),revision(0){}
        bool Active(UInt32 currentGeneration,UInt32 now)const
        {return generation && generation==currentGeneration && UInt32(now-started)<35000U;}
        bool Matches(UInt32 currentGeneration,UInt32 currentMap,UInt32 desired,
            AdmissionRevision currentRevision,UInt32 now)const
        {return Active(currentGeneration,now) && map==currentMap && desiredMap==desired && revision==currentRevision;}
        void Observe(UInt32 currentGeneration,UInt32 currentMap,UInt32 desired,
            AdmissionRevision currentRevision,UInt32 now)
        {
            if(generation!=currentGeneration || desiredMap!=desired || revision!=currentRevision)
                started=now;
            generation=currentGeneration;map=currentMap;desiredMap=desired;revision=currentRevision;
        }
    };
    inline bool HunterFieldStateMapAllowed(UInt32 current,UInt32 desired,UInt32 flags,UInt32 school)
    {
        if(flags>2U || !current || !desired)return false;
        if(!flags)return current==desired;
        if(flags==2U)return current==desired || current==22U;
        const UInt32 schoolMaps[3]={2,5,8};
        return current==desired || (school<3U && current==schoolMaps[school]);
    }
}
