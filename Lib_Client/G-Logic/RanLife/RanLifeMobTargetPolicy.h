#pragma once
#include <float.h>
namespace RanLife
{
    inline bool MobTargetFinite(float value)
    {return value==value && value>=-FLT_MAX && value<=FLT_MAX;}

    // Field has authoritative body radii but no client model AABBs. Piercing
    // uses a finite XZ segment/body-circle intersection, including end caps.
    // Native 3D skill range and map collision remain separate requirements.
    inline bool MobSegmentBodyHit(float fromX,float fromZ,float toX,float toZ,
        float targetX,float targetZ,float radius)
    {
        if(!MobTargetFinite(fromX) || !MobTargetFinite(fromZ) || !MobTargetFinite(toX) ||
            !MobTargetFinite(toZ) || !MobTargetFinite(targetX) || !MobTargetFinite(targetZ) ||
            !MobTargetFinite(radius) || radius<0)return false;
        const double dx=double(toX)-fromX,dz=double(toZ)-fromZ;
        const double length=dx*dx+dz*dz;
        if(!(length>0.000001))return false;
        double along=((double(targetX)-fromX)*dx+(double(targetZ)-fromZ)*dz)/length;
        if(along<0)along=0;else if(along>1)along=1;
        const double x=double(targetX)-fromX-along*dx,z=double(targetZ)-fromZ-along*dz;
        return x*x+z*z<=double(radius)*radius;
    }
}
