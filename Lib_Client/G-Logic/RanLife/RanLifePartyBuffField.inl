// Include once after native GL actor/skill headers. No client UI or new wire.
#include "RanLifePartyBuffField.h"
#include "RanLifeSkillMetadata.h"
#include "RanLifeTownField.h"
#include "RanLifeSupplyField.h"
#include "RanLifeHunterBuildField.h"
#include "RanLifeHunterStateField.h"
#include "RanLifePotionRecoveryField.h"
#include "RanLifeHunterLootField.h"
#include <string.h>
namespace RanLife
{
    bool IsHunterHealingSkill(const GLSKILL* skill,WORD rank)
    {
        if(!skill || rank>=SKILL::MAX_LEVEL || !skill->m_sBASIC.dwMAXLEVEL ||
            skill->m_sBASIC.dwMAXLEVEL>SKILL::MAX_LEVEL || rank>=skill->m_sBASIC.dwMAXLEVEL ||
            skill->m_sBASIC.emROLE!=SKILL::EMROLE_NORMAL ||
            (skill->m_sBASIC.emACTION!=SKILL::EMACTION_NORMAL && skill->m_sBASIC.emACTION!=SKILL::EMACTION_BUFF) ||
            (skill->m_sBASIC.emIMPACT_SIDE!=SIDE_OUR && skill->m_sBASIC.emIMPACT_SIDE!=SIDE_ANYBODY) ||
            (skill->m_sBASIC.emIMPACT_TAR!=TAR_SELF && skill->m_sBASIC.emIMPACT_TAR!=TAR_SPEC &&
             skill->m_sBASIC.emIMPACT_TAR!=TAR_SELF_TOSPEC && skill->m_sBASIC.emIMPACT_TAR!=TAR_ZONE) ||
            (skill->m_sBASIC.emIMPACT_REALM!=REALM_SELF && skill->m_sBASIC.emIMPACT_REALM!=REALM_ZONE) ||
            skill->m_sSPECIAL_SKILL.emSSTYPE!=SKILL::EMSSTYPE_NONE ||
            skill->m_sAPPLY.emBASIC_TYPE!=SKILL::EMFOR_HP || skill->m_sAPPLY.emSTATE_BLOW!=EMBLOW_NONE ||
            skill->m_sAPPLY.dwCUREFLAG)return false;
        const SKILL::CDATA_LVL& data=skill->m_sAPPLY.sDATA_LVL[rank];
        if(!SkillMetadataFinite(data.fBASIC_VAR) || data.fBASIC_VAR<=0 ||
            !SkillMetadataFinite(data.fLIFE) || data.fLIFE<0 || !data.wTARNUM || !data.wAPPLYNUM)return false;
        for(int i=0;i<SKILL::MAX_IMPACT;++i)
        {
            const SKILL::SIMPACTS& impact=skill->m_sAPPLY.sImpacts[i];
            if(impact.emADDON==EMIMPACTA_NONE)continue;
            // Native self/targeted Shaman heals carry a brief positive
            // maximum-HP modifier as well as their direct recovery.
            if(impact.emADDON==EMIMPACTA_VARHP && SkillMetadataFinite(impact.fADDON_VAR[rank]) &&
                impact.fADDON_VAR[rank]>=0 && impact.fADDON_VAR2[rank]==1.0f)continue;
            if(impact.emADDON!=EIMPACTA_SIZE || impact.fADDON_VAR[rank]!=0.0f || impact.fADDON_VAR2[rank]!=1.0f)return false;
        }
        for(int i=0;i<SKILL::MAX_SPEC;++i)if(skill->m_sAPPLY.sSpecs[i].emSPEC!=EMSPECA_NULL)return false;
        return true;
    }
    namespace PartyBuffDetail
    {
        struct Target
        {
            DWORD character,gaea,generation;WORD healEffects;bool buffDelivered;
            char lease[37];
            Target():character(0),gaea(GAEAID_NULL),generation(0),healEffects(0),buffDelivered(false){lease[0]=0;}
        };
        struct Runtime
        {
            const GLChar* actor;
            DWORD gaea,generation,party,map,deadline,nextTry,cursor,nextFollow,followDeadline,nextRealtime;
            DWORD healCasts,buffCasts;
            Target follow;
            char lease[37];
            SNATIVEID skill;
            WORD rank,count;
            D3DXVECTOR3 center;
            bool bound,scheduled,armed,accepted,following,realtimeScheduled,buffTurn;
            Target targets[EMTARGET_NET];
            Runtime():actor(NULL),gaea(GAEAID_NULL),generation(0),party(PARTY_NULL),map(0),
                deadline(0),nextTry(0),cursor(0),nextFollow(0),followDeadline(0),nextRealtime(0),healCasts(0),buffCasts(0),skill(NATIVEID_NULL()),rank(0),count(0),
                center(0,0,0),bound(false),scheduled(false),armed(false),accepted(false),following(false),realtimeScheduled(false),buffTurn(false){lease[0]=0;}
        };
        static Runtime states[450];

        inline bool TickReady(DWORD now,DWORD due){return DWORD(now-due)<0x80000000U;}
        inline bool Identity(GLChar& actor)
        {
            const char* lease=actor.GetRanLifeLeaseToken();
            return actor.IsRanLifePersistent() && actor.GetRanLifeUserNum()>=20050U &&
                actor.GetRanLifeUserNum()<=20499U && actor.m_dwCharID==actor.GetRanLifeUserNum() &&
                actor.GetUserID()==actor.GetRanLifeUserNum() && lease &&
                memchr(lease,0,37)!=NULL && strlen(lease)==36;
        }
        inline bool Bound(GLGaeaServer& field,GLChar& actor)
        {
            return Identity(actor) && HasHunterFieldStateBinding(actor) && !IsHunterPotionRecoveryUncertain(actor) &&
                actor.GetRanLifeFieldServer()==&field && actor.m_pLandMan &&
                field.GetCharID(actor.m_dwCharID)==&actor && field.GetChar(actor.m_dwGaeaID)==&actor &&
                field.GetByMapID(actor.m_sMapID)==actor.m_pLandMan &&
                GetTownRole(actor)==TOWN_HUNTER && field.IsRanLifeHuntEnabled(actor.GetRanLifeUserNum()) &&
                !field.IsReserveServerStop() && !field.m_bEmptyMsg && actor.IsSTATE(EM_GETVA_AFTER) &&
                !actor.IsSTATE(EM_REQ_LOGOUT) && !actor.IsSTATE(EM_ACT_DIE) &&
                actor.GetNowHP()>0 && actor.IsValidBody() && !actor.IsServerAFK() &&
                !actor.m_sTrade.Valid() && !actor.m_sPMarket.IsOpen() &&
                !actor.m_bPassenger && !actor.m_bVehicle && !actor.m_sCONFTING.IsCONFRONTING() &&
                !IsHunterSupplyBusy(actor) && !IsCommerceBusy(actor);
        }
        inline Runtime* State(GLChar& actor,bool create)
        {
            if(!Identity(actor))return NULL;
            Runtime& state=states[actor.GetRanLifeUserNum()-20050U];
            const bool same=state.bound && state.actor==&actor && state.gaea==actor.m_dwGaeaID &&
                state.generation==HunterFieldStateGeneration(actor) &&
                !strcmp(state.lease,actor.GetRanLifeLeaseToken());
            if(!same)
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
            return skill && HunterSkillBranchAllowed(actor,skill) &&
                (IsHunterHealingSkill(skill,rank) ||
                 (IsSupportedSelfBuff(skill,rank,true) &&
                  !(skill->m_sBASIC.emIMPACT_TAR==TAR_SELF && skill->m_sBASIC.emIMPACT_REALM==REALM_SELF)));
        }
        inline bool PartyMember(GLGaeaServer& field,GLChar& actor,GLChar& target,DWORD party)
        {
            if(&actor==&target && party==PARTY_NULL)return Bound(field,target);
            GLPARTY_FIELD* group=field.GetParty(party);
            return party!=PARTY_NULL && actor.GetPartyID()==party && target.GetPartyID()==party &&
                group && group->m_dwPARTYID==party && group->ISMEMBER(actor.m_dwGaeaID) &&
                group->ISMEMBER(target.m_dwGaeaID) && Bound(field,target) &&
                target.m_pLandMan==actor.m_pLandMan && target.m_sMapID==actor.m_sMapID &&
                actor.IsReActionable(&target,false);
        }
        inline bool InRange(GLChar& actor,const GLSKILL& skill,WORD rank,
            GLChar& target,WORD index,const D3DXVECTOR3& center)
        {
            return SkillMetadataFinite(center.x) && SkillMetadataFinite(center.y) &&
                SkillMetadataFinite(center.z) &&
                actor.IsRanLifeSupportTargetInRange(&skill,rank,&target,index,center) &&
                !actor.m_pLandMan->IsLayerSimpleCollision(actor.GetPosition(),target.GetPosition());
        }
        inline bool Missing(GLChar& target,SNATIVEID skill,WORD rank)
        {
            if(IsHunterHealingSkill(GLSkillMan::GetInstance().GetData(skill),rank))
                return target.GetMaxHP() && DWORD(target.GetNowHP())*100U<=DWORD(target.GetMaxHP())*80U;
            return !target.ISHAVE_BUFF(skill,WORD(rank+1));
        }
        inline bool CastNeeds(GLChar& target,const Target& proof,SNATIVEID skill,WORD rank)
        {return (!IsHunterHealingSkill(GLSkillMan::GetInstance().GetData(skill),rank) || !proof.healEffects) && Missing(target,skill,rank);}
        inline bool SnapshotTarget(GLGaeaServer& field,GLChar& actor,const Runtime& state,
            const GLSKILL& skill,WORD index,GLChar*& target,bool checkMissing)
        {
            if(index>=state.count)return false;
            const Target& proof=state.targets[index];
            target=field.GetChar(proof.gaea);
            return target && target->m_dwCharID==proof.character && Identity(*target) &&
                proof.generation==HunterFieldStateGeneration(*target) &&
                !strcmp(proof.lease,target->GetRanLifeLeaseToken()) &&
                PartyMember(field,actor,*target,state.party) &&
                InRange(actor,skill,state.rank,*target,index,state.center) &&
                (!checkMissing || (IsHunterHealingSkill(&skill,state.rank) ?
                    target->GetNowHP()<target->GetMaxHP() : Missing(*target,state.skill,state.rank)));
        }
        inline bool Pending(GLGaeaServer& field,GLChar& actor,Runtime& state,
            SNATIVEID skillID,const GLSKILL*& skill)
        {
            if(!state.armed || !state.count || state.count>EMTARGET_NET ||
                TickReady(GetTickCount(),state.deadline) || !Bound(field,actor) ||
                actor.m_sMapID.dwID!=state.map || actor.GetPartyID()!=state.party ||
                state.skill!=skillID)return false;
            const SCHARSKILL* learned=actor.GETLEARNED_SKILL(skillID);
            skill=GLSkillMan::GetInstance().GetData(skillID);
            return learned && learned->wLevel==state.rank && Metadata(actor,skill,state.rank);
        }
        inline void Remember(Target& proof,GLChar& target)
        {
            proof.character=target.m_dwCharID;proof.gaea=target.m_dwGaeaID;
            proof.generation=HunterFieldStateGeneration(target);proof.healEffects=0;proof.buffDelivered=false;
            StringCchCopyA(proof.lease,37,target.GetRanLifeLeaseToken());
        }
        inline bool BuildTargets(GLGaeaServer& field,GLChar& actor,const GLSKILL& skill,
            WORD rank,Runtime& candidate)
        {
            const DWORD party=actor.GetPartyID();
            const bool heal=IsHunterHealingSkill(&skill,rank);
            if(heal && skill.m_sBASIC.emIMPACT_REALM==REALM_SELF &&
                skill.m_sBASIC.emIMPACT_TAR==TAR_SELF)
            {
                if(!Missing(actor,skill.m_sBASIC.sNATIVEID,rank))return false;
                candidate.party=party;candidate.map=actor.m_sMapID.dwID;candidate.rank=rank;
                candidate.skill=skill.m_sBASIC.sNATIVEID;candidate.center=actor.GetPosition();
                if(!InRange(actor,skill,rank,actor,0,candidate.center))return false;
                Remember(candidate.targets[0],actor);candidate.count=1;return true;
            }
            GLPARTY_FIELD* group=party==PARTY_NULL?NULL:field.GetParty(party);
            if(party==PARTY_NULL)
            {
                // A native friendly/zone skill may affect its caster alone.
                // Lack of a party must not disable the Shaman's own buffs.
                if(!Missing(actor,skill.m_sBASIC.sNATIVEID,rank))return false;
                candidate.party=PARTY_NULL;candidate.map=actor.m_sMapID.dwID;candidate.rank=rank;
                candidate.skill=skill.m_sBASIC.sNATIVEID;candidate.center=actor.GetPosition();
                if(!InRange(actor,skill,rank,actor,0,candidate.center))return false;
                Remember(candidate.targets[0],actor);candidate.count=1;return true;
            }
            if(!group || group->m_dwPARTYID!=party || !group->ISMEMBER(actor.m_dwGaeaID) ||
                group->m_cMEMBER.size()<2)return false;
            candidate.count=0;candidate.party=party;candidate.map=actor.m_sMapID.dwID;
            candidate.rank=rank;candidate.skill=skill.m_sBASIC.sNATIVEID;
            const WORD nativeLimit=skill.m_sAPPLY.sDATA_LVL[rank].wTARNUM;
            const WORD limit=nativeLimit<EMTARGET_NET?nativeLimit:WORD(EMTARGET_NET);
            if(!limit)return false;
            const bool single=skill.m_sBASIC.emIMPACT_REALM==REALM_SELF;
            if(single)
            {
                // A targeted single buff may serve any missing AI member;
                // never turn it into an invented AoE request.
                GLChar* selected=NULL;DWORD lowest=101;
                for(size_t i=0;i<group->m_cMEMBER.size() && i<MAXPARTY;++i)
                {
                    GLChar* target=field.GetChar(group->m_cMEMBER[i].first);
                    if(!target || !PartyMember(field,actor,*target,party) ||
                        !Missing(*target,candidate.skill,rank))continue;
                    candidate.center=target->GetPosition();
                    if(!InRange(actor,skill,rank,*target,0,candidate.center))continue;
                    if(!heal){Remember(candidate.targets[0],*target);candidate.count=1;return true;}
                    const DWORD percent=target->GetMaxHP()?DWORD(target->GetNowHP())*100U/target->GetMaxHP():100U;
                    if(percent<lowest){lowest=percent;selected=target;}
                }
                if(selected){candidate.center=selected->GetPosition();Remember(candidate.targets[0],*selected);candidate.count=1;return true;}
                return false;
            }
            // Canonical group/zone shapes use the caster as the primary
            // anchor, including when its own equal/stronger buff is present.
            // The per-target impact guard excludes that already-buffed anchor.
            candidate.center=actor.GetPosition();
            if(!PartyMember(field,actor,actor,party) ||
                !InRange(actor,skill,rank,actor,0,candidate.center))return false;
            Remember(candidate.targets[0],actor);candidate.count=1;
            bool missing=Missing(actor,candidate.skill,rank);
            for(size_t i=0;i<group->m_cMEMBER.size() && i<MAXPARTY && candidate.count<limit;++i)
            {
                GLChar* target=field.GetChar(group->m_cMEMBER[i].first);
                if(!target || target==&actor || !PartyMember(field,actor,*target,party) ||
                    !Missing(*target,candidate.skill,rank) ||
                    !InRange(actor,skill,rank,*target,candidate.count,candidate.center))continue;
                bool duplicate=false;
                for(WORD j=0;j<candidate.count;++j)
                    if(candidate.targets[j].gaea==target->m_dwGaeaID)duplicate=true;
                if(duplicate)continue;
                Remember(candidate.targets[candidate.count++],*target);missing=true;
            }
            return missing;
        }
        inline unsigned SupportPriority(GLGaeaServer& field,const Runtime& candidate,bool heal,bool buffTurn)
        {
            if(!heal)return buffTurn?2U:1U;
            for(WORD i=0;i<candidate.count;++i)
            {
                GLChar* target=field.GetChar(candidate.targets[i].gaea);
                if(target && target->GetMaxHP() &&
                    DWORD(target->GetNowHP())*100U<=DWORD(target->GetMaxHP())*40U)return 3U;
            }
            // After a non-emergency heal, give a ready missing buff a turn.
            // Persistent moderate damage must not starve every useful buff.
            return buffTurn?1U:2U;
        }
    }

    void CaptureHunterPartyBuffEffect(GLGaeaServer& field,GLLandMan& land,SSKILLACTEX& effect)
    {
        effect.bRanLifeSupportProof=false;
        effect.dwRanLifeSupportSourceChar=0;effect.dwRanLifeSupportTargetChar=0;
        effect.dwRanLifeSupportSourceGeneration=0;effect.dwRanLifeSupportTargetGeneration=0;
        effect.szRanLifeSupportSourceLease[0]=0;effect.szRanLifeSupportTargetLease[0]=0;
        if(effect.sID.emCrow!=CROW_PC)return;
        GLChar* source=field.GetChar(effect.sID.dwID);
        const GLSKILL* skill=GLSkillMan::GetInstance().GetData(effect.idSKILL);
        if(!source || !source->IsRanLifePersistent() || !skill ||
            (skill->m_sBASIC.emIMPACT_SIDE!=SIDE_OUR && !IsHunterHealingSkill(skill,effect.wSKILL_LVL)))return;
        // Once identified as AI support, a failed capture stays marked and
        // fails closed at delivery. It must never downgrade to the human path.
        effect.bRanLifeSupportProof=true;
        if(effect.sID_TAR.emCrow!=CROW_PC || !PartyBuffDetail::Identity(*source) ||
            source->GetRanLifeFieldServer()!=&field || source->m_pLandMan!=&land ||
            field.GetCharID(source->m_dwCharID)!=source)return;
        GLChar* target=field.GetChar(effect.sID_TAR.dwID);
        if(!target || !PartyBuffDetail::Identity(*target) || target->GetRanLifeFieldServer()!=&field ||
            target->m_pLandMan!=&land || field.GetCharID(target->m_dwCharID)!=target)return;
        effect.dwRanLifeSupportSourceChar=source->m_dwCharID;
        effect.dwRanLifeSupportTargetChar=target->m_dwCharID;
        effect.dwRanLifeSupportSourceGeneration=HunterFieldStateGeneration(*source);
        effect.dwRanLifeSupportTargetGeneration=HunterFieldStateGeneration(*target);
        StringCchCopyA(effect.szRanLifeSupportSourceLease,37,source->GetRanLifeLeaseToken());
        StringCchCopyA(effect.szRanLifeSupportTargetLease,37,target->GetRanLifeLeaseToken());
    }

    bool VerifyHunterPartyBuffEffect(GLGaeaServer& field,GLLandMan& land,const SSKILLACTEX& effect)
    {
        if(!effect.bRanLifeSupportProof)return true; // Existing human/mob/summon path.
        if(effect.sID.emCrow!=CROW_PC || effect.sID_TAR.emCrow!=CROW_PC ||
            !effect.dwRanLifeSupportSourceChar || !effect.dwRanLifeSupportTargetChar ||
            effect.szRanLifeSupportSourceLease[36]!=0 || effect.szRanLifeSupportTargetLease[36]!=0)return false;
        GLChar* source=field.GetChar(effect.sID.dwID);
        GLChar* target=field.GetChar(effect.sID_TAR.dwID);
        if(!source || !target || !PartyBuffDetail::Bound(field,*source) ||
            !PartyBuffDetail::Bound(field,*target) || source->m_pLandMan!=&land || target->m_pLandMan!=&land ||
            source->m_dwCharID!=effect.dwRanLifeSupportSourceChar ||
            target->m_dwCharID!=effect.dwRanLifeSupportTargetChar ||
            effect.dwRanLifeSupportSourceGeneration!=HunterFieldStateGeneration(*source) ||
            effect.dwRanLifeSupportTargetGeneration!=HunterFieldStateGeneration(*target) ||
            strcmp(effect.szRanLifeSupportSourceLease,source->GetRanLifeLeaseToken()) ||
            strcmp(effect.szRanLifeSupportTargetLease,target->GetRanLifeLeaseToken()))return false;
        const SCHARSKILL* learned=source->GETLEARNED_SKILL(effect.idSKILL);
        if(!learned || learned->wLevel!=effect.wSKILL_LVL)return false;
        if(IsHunterHealingSkill(GLSkillMan::GetInstance().GetData(effect.idSKILL),effect.wSKILL_LVL))
        {
            PartyBuffDetail::Runtime* state=PartyBuffDetail::State(*source,false);const GLSKILL* skill=NULL;
            if(!state || !state->accepted || state->rank!=effect.wSKILL_LVL ||
                !PartyBuffDetail::Pending(field,*source,*state,effect.idSKILL,skill))return false;
            for(WORD i=0;i<state->count;++i)if(state->targets[i].gaea==target->m_dwGaeaID)
            {
                GLChar* resolved=NULL;
                if(state->targets[i].buffDelivered || !PartyBuffDetail::SnapshotTarget(field,*source,*state,*skill,i,resolved,false) || resolved!=target)return false;
                state->targets[i].buffDelivered=true;return true;
            }
            return false;
        }
        if(source==target && source->CanUseRanLifeSelfBuff(effect.idSKILL))return true;
        return IsHunterPartyBuffEffect(field,*source,effect.idSKILL,effect.wSKILL_LVL,*target);
    }

    void CaptureHunterPartyHealEffect(GLGaeaServer& field,GLLandMan& land,SSKILLACT& effect)
    {
        effect.bRanLifeSupportProof=false;
        effect.dwRanLifeSupportSourceChar=0;effect.dwRanLifeSupportTargetChar=0;
        effect.dwRanLifeSupportSourceGeneration=0;effect.dwRanLifeSupportTargetGeneration=0;
        effect.szRanLifeSupportSourceLease[0]=0;effect.szRanLifeSupportTargetLease[0]=0;
        if(effect.sID.emCrow!=CROW_PC)return;
        GLChar* source=field.GetChar(effect.sID.dwID);
        if(!source || !source->IsRanLifePersistent())return;
        const SCHARSKILL* learned=source->GETLEARNED_SKILL(effect.sDamageSkill);
        const GLSKILL* skill=GLSkillMan::GetInstance().GetData(effect.sDamageSkill);
        if(!learned || !IsHunterHealingSkill(skill,learned->wLevel))return;
        effect.bRanLifeSupportProof=true;effect.wRanLifeSupportRank=learned->wLevel;
        if(effect.sID_TAR.emCrow!=CROW_PC || !PartyBuffDetail::Bound(field,*source) || source->m_pLandMan!=&land)return;
        GLChar* target=field.GetChar(effect.sID_TAR.dwID);
        if(!target || !PartyBuffDetail::Bound(field,*target) || target->m_pLandMan!=&land)return;
        effect.dwRanLifeSupportSourceChar=source->m_dwCharID;effect.dwRanLifeSupportTargetChar=target->m_dwCharID;
        effect.dwRanLifeSupportSourceGeneration=HunterFieldStateGeneration(*source);
        effect.dwRanLifeSupportTargetGeneration=HunterFieldStateGeneration(*target);
        StringCchCopyA(effect.szRanLifeSupportSourceLease,37,source->GetRanLifeLeaseToken());
        StringCchCopyA(effect.szRanLifeSupportTargetLease,37,target->GetRanLifeLeaseToken());
    }

    bool VerifyHunterPartyHealEffect(GLGaeaServer& field,GLLandMan& land,const SSKILLACT& effect)
    {
        if(!effect.bRanLifeSupportProof)return true;
        if(effect.sID.emCrow!=CROW_PC || effect.sID_TAR.emCrow!=CROW_PC || effect.nVAR_HP<=0 ||
            effect.nVAR_MP || effect.nVAR_SP || effect.nGATHER_HP || effect.nGATHER_MP || effect.nGATHER_SP ||
            effect.szRanLifeSupportSourceLease[36]!=0 || effect.szRanLifeSupportTargetLease[36]!=0)return false;
        GLChar* source=field.GetChar(effect.sID.dwID);GLChar* target=field.GetChar(effect.sID_TAR.dwID);
        if(!source || !target || !PartyBuffDetail::Bound(field,*source) || !PartyBuffDetail::Bound(field,*target) ||
            source->m_pLandMan!=&land || target->m_pLandMan!=&land ||
            source->m_dwCharID!=effect.dwRanLifeSupportSourceChar || target->m_dwCharID!=effect.dwRanLifeSupportTargetChar ||
            HunterFieldStateGeneration(*source)!=effect.dwRanLifeSupportSourceGeneration ||
            HunterFieldStateGeneration(*target)!=effect.dwRanLifeSupportTargetGeneration ||
            strcmp(source->GetRanLifeLeaseToken(),effect.szRanLifeSupportSourceLease) ||
            strcmp(target->GetRanLifeLeaseToken(),effect.szRanLifeSupportTargetLease) ||
            !IsHunterPartyBuffEffect(field,*source,effect.sDamageSkill,effect.wRanLifeSupportRank,*target))return false;
        PartyBuffDetail::Runtime* state=PartyBuffDetail::State(*source,false);
        const GLSKILL* skill=GLSkillMan::GetInstance().GetData(effect.sDamageSkill);
        if(!state || !IsHunterHealingSkill(skill,effect.wRanLifeSupportRank))return false;
        const WORD pulses=skill->m_sAPPLY.sDATA_LVL[effect.wRanLifeSupportRank].wAPPLYNUM;
        for(WORD i=0;i<state->count;++i)if(state->targets[i].gaea==target->m_dwGaeaID)
        {
            if(state->targets[i].healEffects>=pulses)return false;
            ++state->targets[i].healEffects;return true;
        }
        return false;
    }

    bool IsHunterPartyBuffRequest(GLGaeaServer& field,GLChar& actor,
        const GLMSG::SNETPC_REQ_SKILL& request)
    {
        PartyBuffDetail::Runtime* state=PartyBuffDetail::State(actor,false);
        const GLSKILL* skill=NULL;
        if(!state || request.nmg.dwSize!=sizeof(request) ||
            !PartyBuffDetail::Pending(field,actor,*state,request.skill_id,skill) ||
            request.wTARGET_NUM!=state->count ||
            memcmp(&request.vTARPOS,&state->center,sizeof(state->center)))return false;
        bool missing=false;
        for(WORD i=0;i<state->count;++i)
        {
            GLChar* target=NULL;
            if(request.sTARGET_IDS[i].GETCROW()!=CROW_PC ||
                request.sTARGET_IDS[i].GETID()!=state->targets[i].gaea ||
                !PartyBuffDetail::SnapshotTarget(field,actor,*state,*skill,i,target,false))return false;
            if(PartyBuffDetail::CastNeeds(*target,state->targets[i],state->skill,state->rank))missing=true;
        }
        return missing;
    }

    bool IsHunterPartyBuffCast(GLGaeaServer& field,GLChar& actor,SNATIVEID activeSkill,
        WORD targetCount,const STARID* targets)
    {
        PartyBuffDetail::Runtime* state=PartyBuffDetail::State(actor,false);
        const GLSKILL* skill=NULL;
        if(!state || !state->accepted || !targets || !targetCount || targetCount>state->count ||
            !actor.IsACTION(GLAT_SKILL) || actor.GetTargetID().emCrow!=CROW_PC ||
            actor.GetTargetID().dwID!=state->targets[0].gaea ||
            !PartyBuffDetail::Pending(field,actor,*state,activeSkill,skill))return false;
        bool missing=false;
        for(WORD i=0;i<targetCount;++i)
        {
            if(targets[i].GETCROW()!=CROW_PC)return false;
            WORD found=state->count;
            for(WORD j=0;j<state->count;++j)
                if(targets[i].GETID()==state->targets[j].gaea){found=j;break;}
            for(WORD j=0;j<i;++j)if(targets[j].GETID()==targets[i].GETID())return false;
            GLChar* target=NULL;
            if(found==state->count || !PartyBuffDetail::SnapshotTarget(field,actor,*state,*skill,found,target,false))return false;
            if(PartyBuffDetail::CastNeeds(*target,state->targets[found],state->skill,state->rank))missing=true;
        }
        return missing; // Ends a support animation loop after its effects apply.
    }

    bool IsHunterPartyBuffTarget(GLGaeaServer& field,GLChar& actor,
        SNATIVEID activeSkill,GLChar& target)
    {
        PartyBuffDetail::Runtime* state=PartyBuffDetail::State(actor,false);
        const GLSKILL* skill=NULL;
        if(!state || !state->accepted || !actor.IsACTION(GLAT_SKILL) ||
            !PartyBuffDetail::Pending(field,actor,*state,activeSkill,skill))return false;
        for(WORD i=0;i<state->count;++i)
            if(state->targets[i].gaea==target.m_dwGaeaID)
            {
                GLChar* resolved=NULL;
                return PartyBuffDetail::SnapshotTarget(field,actor,*state,*skill,i,resolved,true) && resolved==&target;
            }
        return false;
    }

    bool IsHunterPartyBuffEffect(GLGaeaServer& field,GLChar& actor,
        SNATIVEID skillID,WORD rank,GLChar& target)
    {
        PartyBuffDetail::Runtime* state=PartyBuffDetail::State(actor,false);
        const GLSKILL* skill=NULL;
        if(!state || !state->accepted || state->rank!=rank ||
            !PartyBuffDetail::Pending(field,actor,*state,skillID,skill))return false;
        // Native land effects can arrive after the animation returns to idle.
        // A stopped cast is explicitly revoked by StopRanLifeCombat's hook.
        for(WORD i=0;i<state->count;++i)
            if(state->targets[i].gaea==target.m_dwGaeaID)
            {
                GLChar* resolved=NULL;
                return PartyBuffDetail::SnapshotTarget(field,actor,*state,*skill,i,resolved,true) && resolved==&target;
            }
        return false;
    }

    void CancelHunterPartyBuff(GLChar& actor)
    {
        PartyBuffDetail::Runtime* state=PartyBuffDetail::State(actor,false);
        if(state){state->armed=false;state->accepted=false;state->count=0;}
    }

    bool HasHunterPartySupportPending(GLGaeaServer& field,GLChar& actor)
    {
        PartyBuffDetail::Runtime* state=PartyBuffDetail::State(actor,false);
        const GLSKILL* skill=NULL;
        if(!state || !state->accepted || !PartyBuffDetail::Pending(field,actor,*state,state->skill,skill))return false;
        const bool heal=IsHunterHealingSkill(skill,state->rank);
        for(WORD i=0;i<state->count;++i)
        {
            GLChar* target=NULL;
            if(PartyBuffDetail::SnapshotTarget(field,actor,*state,*skill,i,target,true) &&
                (!heal || state->targets[i].healEffects<skill->m_sAPPLY.sDATA_LVL[state->rank].wAPPLYNUM))return true;
        }
        return false;
    }

    bool HasHunterEmergencyHealReady(GLGaeaServer& field,GLChar& actor)
    {
        if(!PartyBuffDetail::Bound(field,actor) || actor.m_bSTATE_STUN || actor.VALID_HOLD_ITEM() ||
            !actor.IsACTION(GLAT_IDLE) || actor.m_actorMove.PathIsActive())return false;
        unsigned scanned=0;
        for(GLChar::SKILL_MAP_ITER i=actor.m_ExpSkills.begin();i!=actor.m_ExpSkills.end() && scanned<512U;++i,++scanned)
        {
            const SCHARSKILL& learned=i->second;
            const GLSKILL* skill=GLSkillMan::GetInstance().GetData(learned.sNativeID);
            if(!IsHunterHealingSkill(skill,learned.wLevel) || !PartyBuffDetail::Metadata(actor,skill,learned.wLevel))continue;
            const EMSKILLCHECK ready=actor.CHECHSKILL(learned.sNativeID,1,false);
            if(ready!=EMSKILL_OK && ready!=EMSKILL_NOTSP)continue;
            PartyBuffDetail::Runtime candidate;
            if(PartyBuffDetail::BuildTargets(field,actor,*skill,learned.wLevel,candidate) &&
                PartyBuffDetail::SupportPriority(field,candidate,true,false)==3U)return true;
        }
        return false;
    }

    bool TryHunterPartyBuff(GLGaeaServer& field,GLChar& actor,DWORD now)
    {
        const bool spi=HunterBuildBranchFor(actor)==HUNTER_BUILD_SPI;
        const bool attacking=spi && actor.IsACTION(GLAT_ATTACK);
        if(!PartyBuffDetail::Bound(field,actor) || actor.m_bSTATE_STUN ||
            (!actor.IsACTION(GLAT_IDLE) && !attacking) || actor.m_actorMove.PathIsActive() ||
            actor.VALID_HOLD_ITEM())return false;
        PartyBuffDetail::Runtime* state=PartyBuffDetail::State(actor,true);
        if(!state || (state->scheduled && !PartyBuffDetail::TickReady(now,state->nextTry)))return false;
        // A delayed native effect still owns its request proof after animation
        // idle. Do not spend again or overwrite that proof before delivery.
        if(HasHunterPartySupportPending(field,actor))return true;
        state->scheduled=true;state->nextTry=now+(spi?500U:1000U);
        state->armed=false;state->accepted=false;
        GLChar::SKILL_MAP_ITER selected=actor.m_ExpSkills.end();
        PartyBuffDetail::Runtime best;
        DWORD bestTier=0;bool bestHeal=false,bestEventHeal=false;unsigned bestPriority=0,scanned=0;
        const bool eventSupport=GMEventAllowsSupport(actor);
        for(GLChar::SKILL_MAP_ITER i=actor.m_ExpSkills.begin();i!=actor.m_ExpSkills.end() && scanned<512U;++i,++scanned)
        {
            const SCHARSKILL& learned=i->second;
            PGLSKILL skill=GLSkillMan::GetInstance().GetData(learned.sNativeID);
            if(!PartyBuffDetail::Metadata(actor,skill,learned.wLevel))continue;
            const EMSKILLCHECK ready=actor.CHECHSKILL(learned.sNativeID,1,false);
            if(ready!=EMSKILL_OK && ready!=EMSKILL_NOTSP)continue;
            PartyBuffDetail::Runtime candidate;
            if(!PartyBuffDetail::BuildTargets(field,actor,*skill,learned.wLevel,candidate))continue;
            const bool heal=IsHunterHealingSkill(skill,learned.wLevel);
            const unsigned priority=PartyBuffDetail::SupportPriority(field,candidate,heal,state->buffTurn);
            const DWORD tier=skill->m_sLEARN.sLVL_STEP[0].dwLEVEL;
            const bool eventHeal=eventSupport && heal && learned.sNativeID==SNATIVEID(14,8);
            const bool preferred=selected==actor.m_ExpSkills.end() || priority>bestPriority ||
                (priority==bestPriority && ((eventHeal && !bestEventHeal) ||
                 (eventHeal==bestEventHeal && (tier>bestTier || (tier==bestTier &&
                  PreferSkill(learned.sNativeID.dwID,selected->second.sNativeID.dwID,state->cursor,true))))));
            if(preferred)
            {selected=i;best=candidate;bestTier=tier;bestHeal=heal;bestEventHeal=eventHeal;bestPriority=priority;}
        }
        if(selected==actor.m_ExpSkills.end())return false;
        // Realtime self-heal otherwise wins every idle frame before the
        // sampled maintenance can buy the charms that buffs require. Yield
        // one idle opportunity when refill is due; emergency heals still win.
        if(spi && bestPriority<3U && actor.IsACTION(GLAT_IDLE) && HunterSupplyRefillDue(actor,now))return false;
        // Prove a ready beneficial skill and its current targets first. Stop
        // only this caster's normal attack, before arming the new cast proof;
        // StopRanLifeCombat revokes old support proofs itself.
        if(attacking && (!actor.StopRanLifeCombat() || !actor.IsACTION(GLAT_IDLE) ||
            actor.m_actorMove.PathIsActive() || !PartyBuffDetail::Bound(field,actor)))return false;
        state->cursor=selected->second.sNativeID.dwID;
        state->party=best.party;state->map=best.map;state->skill=best.skill;
        state->rank=best.rank;state->count=best.count;state->center=best.center;
        for(WORD i=0;i<best.count;++i)state->targets[i]=best.targets[i];
        state->deadline=now+15000U;state->armed=true;
        PGLSKILL skill=GLSkillMan::GetInstance().GetData(state->skill);
        GLMSG::SNETPC_REQ_SKILL request;
        request.skill_id=state->skill;request.vTARPOS=state->center;
        request.fSum_TarRange=actor.GETSUM_TARRANGE();request.wBodyRadius=actor.GETBODYRADIUS();
        request.wAttRange=actor.GETATTACKRANGE();request.wSkillRangeApply=actor.GETSKILLRANGE_APPLY(*skill,state->rank);
        request.wSkillRangeTar=actor.GETSKILLRANGE_TAR(*skill);request.fAttVelo=actor.GETATTVELO();
        request.fAttVeloItem=actor.GETATT_ITEM();
        for(WORD i=0;i<state->count;++i)
            if(!request.ADDTARGET(CROW_PC,state->targets[i].gaea)){state->armed=false;return false;}
        request.nmg.dwSize=sizeof(request);
        if(!IsHunterPartyBuffRequest(field,actor,request)){state->armed=false;return false;}
        if(SUCCEEDED(actor.MsgReqSkill((NET_MSG_GENERIC*)&request)) && actor.IsACTION(GLAT_SKILL))
        {
            state->accepted=true;state->buffTurn=bestHeal;
            if(bestHeal)++state->healCasts;else ++state->buffCasts;
            return true;
        }
        if(!bestHeal)state->buffTurn=false; // A rejected buff cannot lock healing out.
        state->armed=false;return false;
    }

    bool FrameHunterPartySupport(GLGaeaServer& field,GLChar& actor,DWORD now)
    {
        if(!PartyBuffDetail::Bound(field,actor) || HunterBuildBranchFor(actor)!=HUNTER_BUILD_SPI ||
            actor.m_bSTATE_STUN || actor.VALID_HOLD_ITEM())return false;
        if(HasHunterPartySupportPending(field,actor))return true;
        if(actor.m_actorMove.PathIsActive() ||
            (!actor.IsACTION(GLAT_IDLE) && !actor.IsACTION(GLAT_ATTACK)))return false;
        PartyBuffDetail::Runtime* state=PartyBuffDetail::State(actor,true);
        if(!state || (state->realtimeScheduled && !PartyBuffDetail::TickReady(now,state->nextRealtime)))return false;
        state->realtimeScheduled=true;state->nextRealtime=now+500U;
        return TryHunterPartyBuff(field,actor,now);
    }

    bool TryHunterPartySupport(GLGaeaServer& field,GLChar& actor,DWORD now)
    {
        if(!PartyBuffDetail::Bound(field,actor) || actor.m_bSTATE_STUN || actor.VALID_HOLD_ITEM())return false;
        if(HasHunterPartySupportPending(field,actor))return true;
        PartyBuffDetail::Runtime* state=PartyBuffDetail::State(actor,true);if(!state)return false;
        if(state->following)
        {
            GLChar* target=field.GetChar(state->follow.gaea);
            const bool valid=target && target->m_dwCharID==state->follow.character &&
                state->follow.generation==HunterFieldStateGeneration(*target) &&
                state->map==actor.m_sMapID.dwID &&
                PartyBuffDetail::PartyMember(field,actor,*target,state->party) &&
                !strcmp(state->follow.lease,target->GetRanLifeLeaseToken()) &&
                !PartyBuffDetail::TickReady(now,state->followDeadline);
            if(!valid){actor.StopRanLifeMove();state->following=false;return false;}
            bool inRange=false,needed=false;
            unsigned scanned=0;
            for(GLChar::SKILL_MAP_ITER i=actor.m_ExpSkills.begin();i!=actor.m_ExpSkills.end() && scanned<512U;++i,++scanned)
            {
                const GLSKILL* skill=GLSkillMan::GetInstance().GetData(i->second.sNativeID);
                if(!PartyBuffDetail::Metadata(actor,skill,i->second.wLevel) ||
                    !PartyBuffDetail::Missing(*target,i->second.sNativeID,i->second.wLevel))continue;
                needed=true;
                if(PartyBuffDetail::InRange(actor,*skill,i->second.wLevel,*target,0,
                    skill->m_sBASIC.emIMPACT_REALM==REALM_ZONE?actor.GetPosition():target->GetPosition()))
                {inRange=true;break;}
            }
            if(!needed){actor.StopRanLifeMove();state->following=false;state->scheduled=false;}
            else if(inRange){actor.StopRanLifeMove();state->following=false;state->scheduled=false;}
            else if(actor.m_actorMove.PathIsActive())return true;
            else {state->following=false;return false;}
        }
        if(TryHunterPartyBuff(field,actor,now))return true;
        if(HunterBuildBranchFor(actor)!=HUNTER_BUILD_SPI || !actor.IsACTION(GLAT_IDLE) ||
            actor.m_actorMove.PathIsActive() || !PartyBuffDetail::TickReady(now,state->nextFollow))return false;
        state->nextFollow=now+1000U;
        GLPARTY_FIELD* party=field.GetParty(actor.GetPartyID());if(!party || party->m_cMEMBER.size()<2)return false;
        GLChar* selected=NULL;float nearest=600.0f;unsigned scanned=0;
        for(GLChar::SKILL_MAP_ITER i=actor.m_ExpSkills.begin();i!=actor.m_ExpSkills.end() && scanned<512U;++i,++scanned)
        {
            const GLSKILL* skill=GLSkillMan::GetInstance().GetData(i->second.sNativeID);
            if(!PartyBuffDetail::Metadata(actor,skill,i->second.wLevel) ||
                (skill->m_sBASIC.emIMPACT_TAR==TAR_SELF && skill->m_sBASIC.emIMPACT_REALM==REALM_SELF))continue;
            const EMSKILLCHECK ready=actor.CHECHSKILL(i->second.sNativeID,1,false);
            if(ready!=EMSKILL_OK && ready!=EMSKILL_NOTSP)continue;
            for(size_t member=0;member<party->m_cMEMBER.size() && member<MAXPARTY;++member)
            {
                GLChar* target=field.GetChar(party->m_cMEMBER[member].first);
                if(!target || target==&actor || !PartyBuffDetail::PartyMember(field,actor,*target,actor.GetPartyID()) ||
                    !PartyBuffDetail::Missing(*target,i->second.sNativeID,i->second.wLevel))continue;
                const D3DXVECTOR3 delta=target->GetPosition()-actor.GetPosition();const float distance=D3DXVec3Length(&delta);
                if(!SkillMetadataFinite(distance) || distance<=0 || distance>=nearest ||
                    PartyBuffDetail::InRange(actor,*skill,i->second.wLevel,*target,0,
                        skill->m_sBASIC.emIMPACT_REALM==REALM_ZONE?actor.GetPosition():target->GetPosition()))continue;
                nearest=distance;selected=target;
            }
        }
        if(!selected)return false;
        field.StopRanLifeHunt(actor.m_dwCharID);actor.StopRanLifeCombat();
        const bool eventSupport=GMEventAllowsSupport(actor);
        if(!(eventSupport ? actor.BeginRanLifeTacticalMove(selected->GetPosition(),TRUE) :
            actor.BeginRanLifeMove(selected->GetPosition(),TRUE)))return false;
        state->party=actor.GetPartyID();state->map=actor.m_sMapID.dwID;
        PartyBuffDetail::Remember(state->follow,*selected);state->followDeadline=now+10000U;state->following=true;
        return true;
    }
}
