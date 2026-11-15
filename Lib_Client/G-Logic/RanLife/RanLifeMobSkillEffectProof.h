#pragma once

// Server memory only. Never copied into a client/Agent protocol message.
namespace RanLife
{
    struct MobSkillEffectProof
    {
        bool required,valid;
        const void* source;
        unsigned long user,gaea,generation,map,cancelEpoch,cast,deadline;
        unsigned long huntEpoch,radius,target,serial,skill;
        unsigned short rank,index;
        char lease[37];
        float origin[3],angle[3],center[3],home[3],lineStart[3],lineEnd[3];
        MobSkillEffectProof():required(false),valid(false),source(0),user(0),gaea(0),generation(0),
            map(0),cancelEpoch(0),cast(0),deadline(0),huntEpoch(0),radius(0),target(0),serial(0),
            skill(0),rank(0),index(0)
        {lease[0]=0;for(int i=0;i<3;++i)origin[i]=angle[i]=center[i]=home[i]=lineStart[i]=lineEnd[i]=0;}
    };
}
