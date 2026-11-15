// Include once after RanLifeSkillField.inl. This builds an internal native
// request only; the caller retains cast-local identity and impact proofs.
#include "RanLifeMobTargetsField.h"
#include "RanLifeMobTargetPolicy.h"
#include "RanLifeHunterStateField.h"
#include "../stl_Func.h"
#include <algorithm>
#include <math.h>
#include <limits.h>
#include <string.h>
namespace RanLife
{
    namespace MobTargetsDetail
    {
        enum Shape{SINGLE,PRIMARY_ZONE,SELF_ZONE,FAN,PIERCE,GROUND,UNSUPPORTED};
        inline Shape GetShape(const GLSKILL& skill)
        {
            if(skill.m_sBASIC.emIMPACT_REALM==REALM_KEEP_ZONE)return UNSUPPORTED;
            if(skill.m_sBASIC.emIMPACT_TAR==TAR_SELF_TOSPEC)return PIERCE;
            if(skill.m_sBASIC.emIMPACT_TAR==TAR_ZONE)
                return skill.m_sBASIC.emIMPACT_REALM>=REALM_SELF && skill.m_sBASIC.emIMPACT_REALM<REALM_SIZE?GROUND:UNSUPPORTED;
            if(skill.m_sBASIC.emIMPACT_TAR==TAR_SELF)
                return skill.m_sBASIC.emIMPACT_REALM==REALM_ZONE?SELF_ZONE:UNSUPPORTED;
            if(skill.m_sBASIC.emIMPACT_TAR!=TAR_SPEC)return UNSUPPORTED;
            if(skill.m_sBASIC.emIMPACT_REALM==REALM_SELF)return SINGLE;
            if(skill.m_sBASIC.emIMPACT_REALM==REALM_ZONE)return PRIMARY_ZONE;
            if(skill.m_sBASIC.emIMPACT_REALM==REALM_FANWIZE)return FAN;
            return UNSUPPORTED;
        }
        inline bool Position(const D3DXVECTOR3& value)
        {return MobTargetFinite(value.x) && MobTargetFinite(value.y) && MobTargetFinite(value.z);}
        inline bool Inside(const Point& home,DWORD radius,const D3DXVECTOR3& position)
        {return home.IsValid() && Position(position) && home.DistanceSquared(Point(position.x,position.y,position.z))<=float(radius*radius);}
        inline bool Owner(GLGaeaServer& field,GLChar& actor)
        {
            const char* lease=actor.GetRanLifeLeaseToken();const DWORD user=actor.GetRanLifeUserNum();
            return actor.IsRanLifePersistent() && user>=20050U && user<=20499U && actor.m_dwCharID==user &&
                actor.GetUserID()==user && lease && memchr(lease,0,37) && strlen(lease)==36 &&
                actor.GetRanLifeFieldServer()==&field && HasHunterFieldStateBinding(actor) &&
                field.GetCharID(actor.m_dwCharID)==&actor && field.GetChar(actor.m_dwGaeaID)==&actor &&
                actor.m_pLandMan && field.GetByMapID(actor.m_sMapID)==actor.m_pLandMan &&
                actor.CanRunRanLifeHunt() && !actor.VALID_HOLD_ITEM() && Position(actor.GetPosition());
        }
        inline bool Mob(GLChar& actor,GLCrow& mob)
        {
            return mob.m_dwGlobID<USHRT_MAX && mob.m_dwRanLifeSerial && mob.m_pLandMan==actor.m_pLandMan &&
                actor.m_pLandMan->GetCrow(mob.m_dwGlobID)==&mob && mob.GetCrow()==CROW_MOB &&
                mob.IsValidBody() && mob.GetNowHP()>0 && Position(mob.GetPosition()) &&
                mob.IsRanLifeTarget(actor.m_dwGaeaID) && actor.IsReActionable(&mob) &&
                !actor.m_pLandMan->IsLayerSimpleCollision(actor.GetPosition(),mob.GetPosition());
        }
        struct Candidate
        {
            GLCrow* mob;DWORD serial;float distance;
            Candidate():mob(NULL),serial(0),distance(0){}
        };
        inline bool Nearer(const Candidate& left,const Candidate& right)
        {return left.distance!=right.distance?left.distance<right.distance:left.mob->m_dwGlobID<right.mob->m_dwGlobID;}
    }

    bool PrepareHunterMobSkillRequest(GLGaeaServer& field,GLChar& actor,
        const GLSKILL& skill,WORD rank,GLCrow& primary,GLMSG::SNETPC_REQ_SKILL& request)
    {
        using namespace MobTargetsDetail;
        if(!Owner(field,actor) || !Mob(actor,primary) || request.wTARGET_NUM ||
            rank>=SKILL::MAX_LEVEL || rank>=skill.m_sBASIC.dwMAXLEVEL ||
            skill.m_sBASIC.emROLE!=SKILL::EMROLE_NORMAL || skill.m_sBASIC.emIMPACT_SIDE!=SIDE_ENEMY ||
            !HunterSkillBranchAllowed(actor,&skill))return false;
        const Shape shape=GetShape(skill);if(shape==UNSUPPORTED)return false;
        Key actorKey;Point home;DWORD huntRadius=0;
        if(!field.GetRanLifeMobSkillBounds(actor.m_dwCharID,actor.m_dwGaeaID,actorKey,home,huntRadius) ||
            !actorKey.IsValid() || actorKey.id!=actor.m_dwCharID || huntRadius<50U || huntRadius>300U ||
            !Inside(home,huntRadius,actor.GetPosition()) || !Inside(home,huntRadius,primary.GetPosition()))return false;
        const SKILL::CDATA_LVL& data=skill.m_sAPPLY.sDATA_LVL[rank];
        WORD limit=data.wTARNUM<EMTARGET_NET?data.wTARNUM:WORD(EMTARGET_NET);
        if(!limit)return false;if(shape==SINGLE)limit=1;
        if(shape==PIERCE)
        {
            const LONGLONG pierce=LONGLONG(data.wPIERCENUM)+actor.GETSUM_PIERCE()+1;
            if(pierce<=0)return false;if(pierce<limit)limit=WORD(pierce);
        }
        const D3DXVECTOR3 primaryPosition=primary.GetPosition(),casterPosition=actor.GetPosition();
        const D3DXVECTOR3 center=(shape==SELF_ZONE || shape==FAN || shape==PIERCE)?casterPosition:primaryPosition;
        const float apply=float(actor.GETSKILLRANGE_APPLY(skill,rank));
        float radius=apply+actor.GETBODYRADIUS()+2.0f;
        if(shape==FAN || shape==PIERCE)radius+=primary.GetBodyRadius();
        if(shape==GROUND)radius=apply;
        if(!MobTargetFinite(radius) || radius<0 || radius>float(INT_MAX-1))return false;
        D3DXVECTOR3 lineEnd=casterPosition;
        if(shape==PIERCE)
        {
            D3DXVECTOR3 direction=primaryPosition-casterPosition;direction.y=0;
            const float length=D3DXVec3Length(&direction);
            if(!MobTargetFinite(length) || length<=0.001f)return false;
            lineEnd.x+=direction.x/length*radius;lineEnd.z+=direction.z/length*radius;
            if(!Position(lineEnd))return false;
        }
        if(!actor.IsRanLifeSupportTargetInRange(&skill,rank,&primary,0,primaryPosition))return false;
        const D3DXVECTOR3 castPosition=shape==SELF_ZONE?casterPosition:primaryPosition;
        if(!PrepareSkillRequest(actor,skill,rank,CROW_MOB,primary.m_dwGlobID,castPosition,request))return false;
        if(limit==1)return true;
        const D3DXVECTOR3 queryCenter=shape==PIERCE?D3DXVECTOR3(home.x,home.y,home.z):center;
        const int queryRadius=shape==PIERCE?int(huntRadius):int(ceil(radius));
        ARRAY_CROW* found=actor.m_pLandMan->DetectCROW(queryCenter,queryRadius,256U);
        Candidate choices[256];unsigned count=0;
        if(found)for(size_t i=0;i<found->size() && i<256U;++i)
        {
            GLCrow* mob=(*found)[i].pCrow;
            if(!mob || mob==&primary || !Mob(actor,*mob) || !Inside(home,huntRadius,mob->GetPosition()))continue;
            bool duplicate=false;for(unsigned j=0;j<count;++j)if(choices[j].mob->m_dwGlobID==mob->m_dwGlobID)duplicate=true;
            if(duplicate)continue;
            const D3DXVECTOR3 delta=mob->GetPosition()-center;const float distance=D3DXVec3Length(&delta);
            if(!MobTargetFinite(distance) || (shape!=PIERCE && distance>radius))continue;
            if(shape==PIERCE && !MobSegmentBodyHit(casterPosition.x,casterPosition.z,lineEnd.x,lineEnd.z,
                mob->GetPosition().x,mob->GetPosition().z,float(mob->GetBodyRadius())))continue;
            choices[count].mob=mob;choices[count].serial=mob->m_dwRanLifeSerial;choices[count].distance=distance;++count;
        }
        std::sort(choices,choices+count,Nearer);
        for(unsigned i=0;i<count && request.wTARGET_NUM<limit;++i)
        {
            GLCrow* mob=choices[i].mob;
            if(!Mob(actor,*mob) || mob->m_dwRanLifeSerial!=choices[i].serial ||
                !actor.IsRanLifeSupportTargetInRange(&skill,rank,mob,request.wTARGET_NUM,primaryPosition))continue;
            if(!request.ADDTARGET(CROW_MOB,mob->m_dwGlobID))return false;
        }
        request.nmg.dwSize=sizeof(request);return true;
    }
}
