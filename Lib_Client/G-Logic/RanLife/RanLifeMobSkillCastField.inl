// Include once beside the Field skill adapter, after the native actor types.
#include "RanLifeMobSkillCastField.h"
#include "RanLifeGMEvent.h"
#include "RanLifeSkillMetadata.h"
#include "RanLifeHunterStateField.h"
#include "RanLifeHunterBuildField.h"
#include "RanLifeTownField.h"
#include "RanLifePotionRecoveryField.h"
#include "RanLifeHunterLootField.h"
#include "RanLifeMobSkillEffectProof.h"
#include "RanLifeMobTargetPolicy.h"
#include <string.h>
#include <math.h>
namespace RanLife
{
    namespace MobSkillDetail
    {
        struct Target
        {
            DWORD id,serial;
            Target():id(GAEAID_NULL),serial(0){}
        };
        struct Runtime
        {
            const GLChar* actor;
            DWORD gaea,generation,map,cancelEpoch,cast,deadline,huntEpoch,radius,pendingUntil;
            char lease[37];
            SNATIVEID skill;
            WORD rank,count;
            bool bound,armed,accepted,pending,geometryFrozen;
            D3DXVECTOR3 origin,angle,center,home,lineStart,lineEnd;
            Target targets[EMTARGET_NET];
            Runtime():actor(NULL),gaea(GAEAID_NULL),generation(0),map(0),cancelEpoch(1),cast(0),
                deadline(0),huntEpoch(0),radius(0),pendingUntil(0),skill(NATIVEID_NULL()),rank(0),count(0),
                bound(false),armed(false),accepted(false),pending(false),geometryFrozen(false),origin(0,0,0),angle(0,0,0),
                center(0,0,0),home(0,0,0),lineStart(0,0,0),lineEnd(0,0,0){lease[0]=0;}
        };
        static Runtime states[450];
        inline bool TickReady(DWORD now,DWORD due){return DWORD(now-due)<0x80000000U;}
        inline bool Finite(const D3DXVECTOR3& v)
        {return SkillMetadataFinite(v.x)&&SkillMetadataFinite(v.y)&&SkillMetadataFinite(v.z);}
        inline bool Identified(GLChar& actor)
        {return actor.IsServerAI() && actor.IsRanLifePersistent() &&
            actor.GetRanLifeUserNum()>=20050U && actor.GetRanLifeUserNum()<=20499U;}
        inline bool Identity(GLChar& actor)
        {
            const char* lease=actor.GetRanLifeLeaseToken();
            return Identified(actor) &&
                actor.m_dwCharID==actor.GetRanLifeUserNum() && actor.GetUserID()==actor.GetRanLifeUserNum() &&
                lease && memchr(lease,0,37)!=NULL && strlen(lease)==36;
        }
        inline bool Bound(GLGaeaServer& field,GLChar& actor)
        {
            return Identity(actor) && HasHunterFieldStateBinding(actor) &&
                !IsHunterPotionRecoveryUncertain(actor) && actor.GetRanLifeFieldServer()==&field &&
                field.GetCharID(actor.m_dwCharID)==&actor && field.GetChar(actor.m_dwGaeaID)==&actor &&
                actor.m_pLandMan && field.GetByMapID(actor.m_sMapID)==actor.m_pLandMan &&
                actor.m_pLandMan->GetMapID()==actor.m_sMapID &&
                GetTownRole(actor)==TOWN_HUNTER && field.IsRanLifeHuntEnabled(actor.GetRanLifeUserNum()) &&
                !field.IsReserveServerStop() && !field.m_bEmptyMsg && actor.CanRunRanLifeHunt() &&
                actor.IsValidBody() && actor.GetNowHP()>0 && !actor.IsSTATE(EM_ACT_DIE) &&
                !actor.m_sTrade.Valid() && !actor.m_sPMarket.IsOpen() && !IsCommerceBusy(actor);
        }
        inline Runtime* State(GLChar& actor,bool create)
        {
            if(!Identity(actor))return NULL;
            Runtime& state=states[actor.GetRanLifeUserNum()-20050U];
            if(!state.bound || state.actor!=&actor || state.gaea!=actor.m_dwGaeaID ||
                state.generation!=HunterFieldStateGeneration(actor) || strcmp(state.lease,actor.GetRanLifeLeaseToken()))
            {
                if(!create)return NULL;
                state=Runtime();state.actor=&actor;state.gaea=actor.m_dwGaeaID;
                state.generation=HunterFieldStateGeneration(actor);state.bound=true;
                StringCchCopyA(state.lease,37,actor.GetRanLifeLeaseToken());
            }
            return &state;
        }
        inline bool Metadata(GLChar& actor,const GLSKILL* skill,WORD rank)
        {
            if(!skill || rank>=SKILL::MAX_LEVEL || rank>=skill->m_sBASIC.dwMAXLEVEL ||
                !HunterSkillBranchAllowed(actor,skill) || skill->m_sBASIC.emROLE!=SKILL::EMROLE_NORMAL ||
                skill->m_sBASIC.emIMPACT_SIDE!=SIDE_ENEMY ||
                (skill->m_sBASIC.emIMPACT_TAR!=TAR_SPEC && skill->m_sBASIC.emIMPACT_TAR!=TAR_SELF &&
                 skill->m_sBASIC.emIMPACT_TAR!=TAR_SELF_TOSPEC && skill->m_sBASIC.emIMPACT_TAR!=TAR_ZONE))return false;
            const SCHARSKILL* learned=actor.GETLEARNED_SKILL(skill->m_sBASIC.sNATIVEID);
            return learned && learned->wLevel==rank && skill->m_sAPPLY.sDATA_LVL[rank].wTARNUM>0;
        }
        inline bool Bounds(GLGaeaServer& field,GLChar& actor,const Runtime& state)
        {
            Key key;Point home;DWORD radius=0;
            if(!field.GetRanLifeMobSkillBounds(actor.m_dwCharID,actor.m_dwGaeaID,key,home,radius) ||
                key.id!=actor.m_dwCharID || key.generation!=state.huntEpoch || !home.IsValid() ||
                state.radius<50U || state.radius>300U || !Finite(state.home))return false;
            const D3DXVECTOR3 difference=actor.GetPosition()-state.home;
            return Finite(difference) && D3DXVec3LengthSq(&difference)<=float(state.radius)*float(state.radius);
        }
        inline bool Current(GLGaeaServer& field,GLChar& actor,const Runtime& state,SNATIVEID skill,WORD rank)
        {
            return state.armed && state.count && state.count<=EMTARGET_NET && state.skill==skill &&
                state.rank==rank && !TickReady(GetTickCount(),state.deadline) && Bound(field,actor) &&
                state.map==actor.m_sMapID.dwID && Bounds(field,actor,state) &&
                Metadata(actor,GLSkillMan::GetInstance().GetData(skill),rank);
        }
        inline bool Mob(GLGaeaServer& field,GLChar& actor,const Runtime& state,const Target& proof,
            PGLCROW& mob)
        {
            (void)field;
            mob=actor.m_pLandMan->GetCrow(proof.id);
            if(!proof.serial || !mob || mob->m_dwRanLifeSerial!=proof.serial ||
                mob->GetCrow()!=CROW_MOB || mob->m_pLandMan!=actor.m_pLandMan ||
                !mob->IsRanLifeTarget(actor.m_dwGaeaID) || !actor.IsReActionable(mob) ||
                !mob->IsValidBody() || !mob->GetNowHP() || !Finite(mob->GetPosition()))return false;
            const D3DXVECTOR3 difference=mob->GetPosition()-state.home;
            return D3DXVec3LengthSq(&difference)<=float(state.radius)*float(state.radius) &&
                !actor.m_pLandMan->IsLayerSimpleCollision(actor.GetPosition(),mob->GetPosition());
        }
        inline void Origin(GLGaeaServer& field,GLChar& actor,const Runtime& state,
            D3DXVECTOR3& origin,D3DXVECTOR3& angle)
        {
            origin=state.origin;angle=state.angle;
            if(state.geometryFrozen || !state.count)return;
            PGLCROW primary=NULL;
            if(Mob(field,actor,state,state.targets[0],primary))
            {origin=primary->GetPosition();angle=origin-actor.GetPosition();}
        }
        inline bool Geometry(GLGaeaServer& field,GLChar& actor,const Runtime& state,
            const GLSKILL& skill,PGLCROW mob,WORD index)
        {
            if(skill.m_sBASIC.emIMPACT_TAR==TAR_SELF_TOSPEC && index>0 &&
                !MobSegmentBodyHit(state.lineStart.x,state.lineStart.z,state.lineEnd.x,state.lineEnd.z,
                    mob->GetPosition().x,mob->GetPosition().z,float(mob->GetBodyRadius())))return false;
            D3DXVECTOR3 origin,angle;Origin(field,actor,state,origin,angle);
            return actor.IsRanLifeMobSkillTargetInRange(&skill,state.rank,mob,index,
                origin,angle,state.center);
        }
        inline bool Member(const Runtime& state,DWORD id,WORD& index)
        {
            for(WORD i=0;i<state.count;++i)if(state.targets[i].id==id){index=i;return true;}
            return false;
        }
        inline void CopyVector(float* to,const D3DXVECTOR3& from){to[0]=from.x;to[1]=from.y;to[2]=from.z;}
        inline D3DXVECTOR3 Vector(const float* from){return D3DXVECTOR3(from[0],from[1],from[2]);}
        inline void Capture(GLGaeaServer& field,GLLandMan& land,const STARGETID& source,
            const STARGETID& target,SNATIVEID skill,WORD rank,float delay,MobSkillEffectProof& proof)
        {
            proof=MobSkillEffectProof();
            if(source.emCrow!=CROW_PC || target.emCrow!=CROW_MOB || skill==NATIVEID_NULL())return;
            GLChar* actor=field.GetChar(source.dwID);
            if(!actor || !Identified(*actor))return;
            proof.required=true;
            if(!Identity(*actor))return;
            Runtime* state=State(*actor,false);WORD index=0;
            if(!state || !state->accepted || !Current(field,*actor,*state,skill,rank) ||
                actor->m_pLandMan!=&land || !Member(*state,target.dwID,index) ||
                !SkillMetadataFinite(delay) || delay<0 || delay>30.0f)return;
            PGLCROW mob=NULL;
            const GLSKILL* data=GLSkillMan::GetInstance().GetData(skill);
            if(!data || !Mob(field,*actor,*state,state->targets[index],mob) ||
                !Geometry(field,*actor,*state,*data,mob,index))return;
            proof.valid=true;proof.source=actor;proof.user=actor->m_dwCharID;proof.gaea=actor->m_dwGaeaID;
            proof.generation=state->generation;proof.map=state->map;proof.cancelEpoch=state->cancelEpoch;
            proof.cast=state->cast;proof.huntEpoch=state->huntEpoch;proof.radius=state->radius;
            proof.target=target.dwID;proof.serial=state->targets[index].serial;proof.skill=skill.dwID;
            proof.rank=rank;proof.index=index;proof.deadline=GetTickCount()+DWORD(delay*1000.0f)+10000U;
            StringCchCopyA(proof.lease,37,state->lease);
            D3DXVECTOR3 origin,angle;Origin(field,*actor,*state,origin,angle);
            CopyVector(proof.origin,origin);CopyVector(proof.angle,angle);
            CopyVector(proof.center,state->center);CopyVector(proof.home,state->home);
            CopyVector(proof.lineStart,state->lineStart);CopyVector(proof.lineEnd,state->lineEnd);
            if(delay>0)
            {
                const DWORD due=GetTickCount()+DWORD(ceil(double(delay)*1000.0))+250U;
                if(!state->pending || TickReady(GetTickCount(),state->pendingUntil) ||
                    DWORD(due-state->pendingUntil)<0x80000000U)state->pendingUntil=due;
                state->pending=true;
            }
        }
        inline bool Verify(GLGaeaServer& field,GLLandMan& land,const STARGETID& source,
            const STARGETID& target,SNATIVEID skill,WORD rank,const MobSkillEffectProof& proof)
        {
            if(!proof.required)
            {
                GLChar* actor=source.emCrow==CROW_PC?field.GetChar(source.dwID):NULL;
                return !(actor && Identified(*actor) && target.emCrow==CROW_MOB && skill!=NATIVEID_NULL());
            }
            if(!proof.valid || source.emCrow!=CROW_PC || target.emCrow!=CROW_MOB ||
                proof.gaea!=source.dwID || proof.target!=target.dwID || proof.skill!=skill.dwID ||
                proof.rank!=rank || proof.index>=EMTARGET_NET || TickReady(GetTickCount(),proof.deadline))return false;
            GLChar* actor=field.GetChar(source.dwID);
            if(!actor || actor!=proof.source || actor->m_dwCharID!=proof.user || !Bound(field,*actor) ||
                actor->m_pLandMan!=&land || actor->m_sMapID.dwID!=proof.map ||
                HunterFieldStateGeneration(*actor)!=proof.generation || strcmp(actor->GetRanLifeLeaseToken(),proof.lease))return false;
            Runtime* state=State(*actor,false);
            if(!state || state->cancelEpoch!=proof.cancelEpoch)return false;
            Runtime saved=*state;saved.skill=skill;saved.rank=rank;saved.map=proof.map;
            saved.huntEpoch=proof.huntEpoch;saved.radius=proof.radius;saved.home=Vector(proof.home);
            saved.origin=Vector(proof.origin);saved.angle=Vector(proof.angle);saved.center=Vector(proof.center);
            saved.lineStart=Vector(proof.lineStart);saved.lineEnd=Vector(proof.lineEnd);saved.geometryFrozen=true;
            const GLSKILL* data=GLSkillMan::GetInstance().GetData(skill);
            Target captured;captured.id=proof.target;captured.serial=proof.serial;PGLCROW mob=NULL;
            return data && Metadata(*actor,data,rank) && Bounds(field,*actor,saved) &&
                Mob(field,*actor,saved,captured,mob) && Geometry(field,*actor,saved,*data,mob,proof.index);
        }
    }
    bool ArmHunterMobSkillCast(GLGaeaServer& field,GLChar& actor,const GLSKILL& skill,
        WORD rank,const GLMSG::SNETPC_REQ_SKILL& request)
    {
        using namespace MobSkillDetail;
        if(!Bound(field,actor) || !Metadata(actor,&skill,rank) || request.skill_id!=skill.m_sBASIC.sNATIVEID ||
            !request.wTARGET_NUM || request.wTARGET_NUM>EMTARGET_NET ||
            request.wTARGET_NUM>skill.m_sAPPLY.sDATA_LVL[rank].wTARNUM || !Finite(request.vTARPOS))return false;
        Runtime* state=State(actor,true);if(!state)return false;
        Runtime candidate=*state;candidate.armed=false;candidate.accepted=false;candidate.count=0;
        Key key;Point home;DWORD radius=0;
        if(!field.GetRanLifeMobSkillBounds(actor.m_dwCharID,actor.m_dwGaeaID,key,home,radius) ||
            key.id!=actor.m_dwCharID || !key.IsValid() || !home.IsValid() || radius<50U || radius>300U)return false;
        candidate.home=D3DXVECTOR3(home.x,home.y,home.z);candidate.huntEpoch=key.generation;candidate.radius=radius;
        candidate.map=actor.m_sMapID.dwID;candidate.rank=rank;candidate.skill=skill.m_sBASIC.sNATIVEID;
        candidate.center=request.vTARPOS;
        candidate.geometryFrozen=false;candidate.lineStart=actor.GetPosition();candidate.lineEnd=candidate.lineStart;
        if(skill.m_sBASIC.emIMPACT_TAR==TAR_SELF_TOSPEC)
        {
            PGLCROW primary=actor.m_pLandMan->GetCrow(request.sTARGET_IDS[0].GETID());
            if(!primary)return false;
            D3DXVECTOR3 direction=primary->GetPosition()-candidate.lineStart;direction.y=0;
            const float length=float(sqrt(double(D3DXVec3LengthSq(&direction))));
            const float range=float(actor.GETSKILLRANGE_APPLY(skill,rank))+actor.GETBODYRADIUS()+
                primary->GetBodyRadius()+2.0f;
            if(!SkillMetadataFinite(length) || length<=0.001f || !SkillMetadataFinite(range) || range<0)return false;
            candidate.lineEnd.x+=direction.x/length*range;candidate.lineEnd.z+=direction.z/length*range;
            if(!Finite(candidate.lineEnd))return false;
        }
        for(WORD i=0;i<request.wTARGET_NUM;++i)
        {
            if(request.sTARGET_IDS[i].GETCROW()!=CROW_MOB || request.sTARGET_IDS[i].GETID()>=USHRT_MAX)return false;
            const DWORD id=request.sTARGET_IDS[i].GETID();
            for(WORD j=0;j<i;++j)if(candidate.targets[j].id==id)return false;
            PGLCROW mob=actor.m_pLandMan->GetCrow(id);
            if(!mob)return false;
            candidate.targets[i].id=id;candidate.targets[i].serial=mob->m_dwRanLifeSerial;
            if(i==0){candidate.origin=mob->GetPosition();candidate.angle=candidate.origin-actor.GetPosition();}
            if(!Mob(field,actor,candidate,candidate.targets[i],mob) || !Geometry(field,actor,candidate,skill,mob,i))return false;
            ++candidate.count;
        }
        if(!Bounds(field,actor,candidate))return false;
        ++candidate.cast;if(!candidate.cast)++candidate.cast;
        candidate.deadline=GetTickCount()+30000U;candidate.armed=true;*state=candidate;return true;
    }
    bool ConfirmHunterMobSkillCast(GLGaeaServer& field,GLChar& actor,SNATIVEID skill,
        WORD rank,WORD count,const STARID* targets)
    {
        using namespace MobSkillDetail;Runtime* state=State(actor,false);
        if(!state || !targets || !count || count>state->count || !Current(field,actor,*state,skill,rank) ||
            targets[0].GETCROW()!=CROW_MOB || targets[0].GETID()!=state->targets[0].id)return false;
        Target accepted[EMTARGET_NET];
        for(WORD i=0;i<count;++i)
        {
            WORD original=0;
            if(targets[i].GETCROW()!=CROW_MOB || !Member(*state,targets[i].GETID(),original))return false;
            for(WORD j=0;j<i;++j)if(accepted[j].id==targets[i].GETID())return false;
            accepted[i]=state->targets[original];
        }
        for(WORD i=0;i<count;++i)state->targets[i]=accepted[i];
        state->count=count;state->accepted=true;return true;
    }
    bool IsHunterMobSkillCast(GLGaeaServer& field,GLChar& actor,SNATIVEID skill,WORD count,const STARID* targets)
    {
        using namespace MobSkillDetail;Runtime* state=State(actor,false);
        if(!state || !state->accepted || !actor.IsACTION(GLAT_SKILL) || !targets ||
            count!=state->count || !Current(field,actor,*state,skill,state->rank))return false;
        bool alive=false;
        for(WORD i=0;i<count;++i)
        {
            if(targets[i].GETCROW()!=CROW_MOB || targets[i].GETID()!=state->targets[i].id)return false;
            PGLCROW mob=NULL;if(Mob(field,actor,*state,state->targets[i],mob))alive=true;
        }
        return alive;
    }
    void CancelHunterMobSkillCast(GLChar& actor)
    {
        MobSkillDetail::Runtime* state=MobSkillDetail::State(actor,false);if(!state)return;
        ++state->cancelEpoch;if(!state->cancelEpoch)++state->cancelEpoch;
        state->armed=false;state->accepted=false;state->count=0;state->pending=false;
    }
    bool HasHunterMobSkillPendingEffects(GLGaeaServer& field,GLChar& actor)
    {
        using namespace MobSkillDetail;Runtime* state=State(actor,false);
        if(!state || !state->pending || TickReady(GetTickCount(),state->pendingUntil))return false;
        return Bound(field,actor) && actor.m_sMapID.dwID==state->map && Bounds(field,actor,*state);
    }
    bool IsHunterMobSkillTarget(GLGaeaServer& field,GLChar& actor,SNATIVEID skill,WORD rank,
        GLACTOR& target,WORD index)
    {
        using namespace MobSkillDetail;Runtime* state=State(actor,false);
        if(!state || !state->accepted || !Current(field,actor,*state,skill,rank) || index>=state->count ||
            target.GetCrow()!=CROW_MOB || target.GetCtrlID()!=state->targets[index].id)return false;
        PGLCROW mob=NULL;
        const GLSKILL* data=GLSkillMan::GetInstance().GetData(skill);
        return data && Mob(field,actor,*state,state->targets[index],mob) && mob==&target &&
            Geometry(field,actor,*state,*data,mob,index);
    }
    bool InitHunterMobSkillOrigin(GLGaeaServer& field,GLChar& actor,SNATIVEID skill,WORD rank,
        D3DXVECTOR3& origin,D3DXVECTOR3& angle)
    {
        using namespace MobSkillDetail;Runtime* state=State(actor,false);
        if(!state || !state->accepted || !Current(field,actor,*state,skill,rank))return false;
        Origin(field,actor,*state,origin,angle);return true;
    }
    void CaptureHunterMobSkillEffect(GLGaeaServer& field,GLLandMan& land,SSKILLACT& effect)
    {
        if(GMEventCaptureEffect(field,land,effect))return;
        WORD rank=0;GLChar* actor=effect.sID.emCrow==CROW_PC?field.GetChar(effect.sID.dwID):NULL;
        MobSkillDetail::Runtime* state=actor?MobSkillDetail::State(*actor,false):NULL;
        if(state)rank=state->rank;
        MobSkillDetail::Capture(field,land,effect.sID,effect.sID_TAR,effect.sDamageSkill,rank,effect.fDELAY,effect.ranLifeMobProof);
    }
    bool VerifyHunterMobSkillEffect(GLGaeaServer& field,GLLandMan& land,const SSKILLACT& effect)
    {bool handled=false;const bool valid=GMEventVerifyEffect(field,land,effect,handled);if(handled)return valid;
        return MobSkillDetail::Verify(field,land,effect.sID,effect.sID_TAR,effect.sDamageSkill,effect.ranLifeMobProof.rank,effect.ranLifeMobProof);}
    void CaptureHunterMobSkillEffectEx(GLGaeaServer& field,GLLandMan& land,SSKILLACTEX& effect)
    {if(GMEventCaptureEffectEx(field,land,effect))return;
        MobSkillDetail::Capture(field,land,effect.sID,effect.sID_TAR,effect.idSKILL,effect.wSKILL_LVL,effect.fDELAY,effect.ranLifeMobProof);}
    bool VerifyHunterMobSkillEffectEx(GLGaeaServer& field,GLLandMan& land,const SSKILLACTEX& effect)
    {bool handled=false;const bool valid=GMEventVerifyEffectEx(field,land,effect,handled);if(handled)return valid;
        return MobSkillDetail::Verify(field,land,effect.sID,effect.sID_TAR,effect.idSKILL,effect.wSKILL_LVL,effect.ranLifeMobProof);}
}
