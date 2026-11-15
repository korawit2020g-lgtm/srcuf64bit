#ifndef RANLIFE_SKILL_METADATA_H_
#define RANLIFE_SKILL_METADATA_H_

#include <float.h>
#include "../GLSkill.h"

namespace RanLife
{
    inline bool SkillMetadataFinite(float value)
    {
        return value == value && value >= -FLT_MAX && value <= FLT_MAX;
    }

    // Metadata eligibility only: callers still prove the current actor/binding,
    // exactly one self target, learned rank, resources and canonical cast state.
    // Unknown or mixed harmful effects fail closed. No cross-ID buff families
    // are inferred from dwGRADE (which is a cooldown input, not a family ID).
    inline bool IsSupportedSelfBuff(const GLSKILL* skill, WORD level, bool party=false)
    {
        if (!skill || level >= SKILL::MAX_LEVEL ||
            !skill->m_sBASIC.dwMAXLEVEL ||
            skill->m_sBASIC.dwMAXLEVEL > SKILL::MAX_LEVEL ||
            level >= skill->m_sBASIC.dwMAXLEVEL ||
            skill->m_sBASIC.emROLE != SKILL::EMROLE_NORMAL ||
            skill->m_sBASIC.emACTION != SKILL::EMACTION_BUFF ||
            skill->m_sBASIC.emIMPACT_SIDE != SIDE_OUR ||
            (skill->m_sBASIC.emIMPACT_TAR != TAR_SELF &&
             skill->m_sBASIC.emIMPACT_TAR != TAR_SPEC &&
             !(party && (skill->m_sBASIC.emIMPACT_TAR == TAR_SELF_TOSPEC ||
                         skill->m_sBASIC.emIMPACT_TAR == TAR_ZONE))) ||
            (skill->m_sBASIC.emIMPACT_REALM != REALM_SELF &&
             !(party && skill->m_sBASIC.emIMPACT_REALM == REALM_ZONE)) ||
            skill->m_sSPECIAL_SKILL.emSSTYPE != SKILL::EMSSTYPE_NONE ||
            skill->m_sAPPLY.emSTATE_BLOW != EMBLOW_NONE)
            return false;

        const bool cure=skill->m_sAPPLY.emBASIC_TYPE==SKILL::EMFOR_CURE;
        const DWORD cureFlags=skill->m_sAPPLY.dwCUREFLAG;
        // Native Shaman protection is a lasting immunity plus a cleanse of
        // the eight native harmful state blows. Never infer a persisted buff
        // from cleanse flags alone, or accept unknown state bits.
        if ((!cure && cureFlags) || (cure && (!cureFlags || (cureFlags & ~DWORD(DIS_ALL)))))
            return false;

        const SKILL::CDATA_LVL& data = skill->m_sAPPLY.sDATA_LVL[level];
        if (!SkillMetadataFinite(data.fLIFE) || data.fLIFE <= 0.0f ||
            !data.wTARNUM || !SkillMetadataFinite(data.fBASIC_VAR))
            return false;

        bool beneficial = false, lastingImmunity=false;
        switch (skill->m_sAPPLY.emBASIC_TYPE)
        {
        case SKILL::EMFOR_HP:
        case SKILL::EMFOR_MP:
        case SKILL::EMFOR_SP:
            // Spec-only buffs may retain the default neutral HP basic type.
            // Positive/negative instant resource changes are not buff casts.
            if (data.fBASIC_VAR != 0.0f) return false;
            break;
        case SKILL::EMFOR_CURE:
            // The native CURE path uses dwCUREFLAG, not this numeric value.
            // A positive lasting NONBLOW spec is required below as well.
            if (data.fBASIC_VAR < 0.0f) return false;
            break;
        case SKILL::EMFOR_VARHP:
        case SKILL::EMFOR_VARMP:
        case SKILL::EMFOR_VARSP:
        case SKILL::EMFOR_DEFENSE:
        case SKILL::EMFOR_HITRATE:
        case SKILL::EMFOR_AVOIDRATE:
        case SKILL::EMFOR_VARAP:
        case SKILL::EMFOR_VARDAMAGE:
        case SKILL::EMFOR_VARDEFENSE:
        case SKILL::EMFOR_PA:
        case SKILL::EMFOR_SA:
        case SKILL::EMFOR_MA:
        case SKILL::EMFOR_RESIST:
            if (data.fBASIC_VAR < 0.0f) return false;
            beneficial = data.fBASIC_VAR > 0.0f;
            break;
        default:
            // Includes pets and basic types not persisted by the
            // current RECEIVE_SKILLFACT implementation (e.g. basic HP_RATE).
            return false;
        }

        for (int i = 0; i < SKILL::MAX_IMPACT; ++i)
        {
            const SKILL::SIMPACTS& impact = skill->m_sAPPLY.sImpacts[i];
            if (impact.emADDON == EMIMPACTA_NONE) continue;
            // The supplied native SSF writes this enum sentinel for unused
            // slots. Native SUM_SKILLFACT has no effect for it. Admit only
            // the exact neutral representation, never arbitrary unknowns.
            if (impact.emADDON == EIMPACTA_SIZE)
            {
                for (WORD rank=0;rank<SKILL::MAX_LEVEL;++rank)
                    if (!SkillMetadataFinite(impact.fADDON_VAR[rank]) ||
                        !SkillMetadataFinite(impact.fADDON_VAR2[rank]) ||
                        impact.fADDON_VAR[rank]!=0.0f || impact.fADDON_VAR2[rank]!=1.0f)
                        return false;
                continue;
            }
            switch (impact.emADDON)
            {
            case EMIMPACTA_HITRATE:
            case EMIMPACTA_AVOIDRATE:
            case EMIMPACTA_DAMAGE:
            case EMIMPACTA_DEFENSE:
            case EMIMPACTA_VARHP:
            case EMIMPACTA_VARMP:
            case EMIMPACTA_VARSP:
            case EMIMPACTA_VARAP:
            case EMIMPACTA_DAMAGE_RATE:
            case EMIMPACTA_DEFENSE_RATE:
            case EMIMPACTA_PA:
            case EMIMPACTA_SA:
            case EMIMPACTA_MA:
            case EMIMPACTA_HP_RATE:
            case EMIMPACTA_MP_RATE:
            case EMIMPACTA_SP_RATE:
            case EMIMPACTA_RESIST:
                break;
            default:
                return false;
            }
            const float value = impact.fADDON_VAR[level];
            if (!SkillMetadataFinite(value) || value < 0.0f) return false;
            if (value > 0.0f) beneficial = true;
        }

        for (int i = 0; i < SKILL::MAX_SPEC; ++i)
        {
            const SKILL::SSPECS& specs = skill->m_sAPPLY.sSpecs[i];
            if (specs.emSPEC == EMSPECA_NULL) continue;
            const SKILL::SSPEC& value = specs.sSPEC[level];
            if (!SkillMetadataFinite(value.fVAR1) ||
                !SkillMetadataFinite(value.fVAR2)) return false;
            switch (specs.emSPEC)
            {
            case EMSPECA_NONBLOW:
                if (cure && (value.dwFLAG & ~DWORD(DIS_ALL))) return false;
                if (value.dwFLAG != 0) { beneficial=true; lastingImmunity=true; }
                break;
            case EMSPECA_PIERCE:
            case EMSPECA_TARRANGE:
            case EMSPECA_MOVEVELO:
            case EMSPECA_PSY_DAMAGE_REDUCE:
            case EMSPECA_MAGIC_DAMAGE_REDUCE:
            case EMSPECA_CHANGE_ATTACK_RANGE:
            case EMSPECA_CHANGE_APPLY_RANGE:
                if (value.fVAR1 < 0.0f) return false;
                if (value.fVAR1 > 0.0f) beneficial = true;
                break;
            case EMSPECA_ATTACKVELO:
            case EMSPECA_SKILLDELAY:
                // Canonical code subtracts ATTACKVELO; SKILLDELAY adds to
                // the delay multiplier. Negative metadata benefits both.
                if (value.fVAR1 > 0.0f) return false;
                if (value.fVAR1 < 0.0f) beneficial = true;
                break;
            case EMSPECA_PSY_DAMAGE_REFLECTION:
            case EMSPECA_MAGIC_DAMAGE_REFLECTION:
                if (value.fVAR1 < 0.0f || value.fVAR2 < 0.0f) return false;
                if (value.fVAR1 > 0.0f && value.fVAR2 > 0.0f) beneficial = true;
                break;
            default:
                // No revive, movement/teleport, removal, summon, conditional
                // defense-trigger skill, invisible, hostile or unknown specs.
                return false;
            }
        }
        return beneficial && (!cure || lastingImmunity);
    }
}

#endif
