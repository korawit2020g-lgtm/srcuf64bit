#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <float.h>
#include "RanLifeSkillMetadataEnums.inc"

// Only the field schema is mocked. Enum declarations/constants are extracted
// from the production headers by the runner; the policy is included unchanged.
typedef unsigned short WORD;
typedef unsigned long DWORD;
namespace SKILL
{
    struct SSKILLBASIC
    {
        DWORD dwMAXLEVEL;
        EMROLE emROLE;
        EMACTION emACTION;
        EMIMPACT_SIDE emIMPACT_SIDE;
        EMIMPACT_TAR emIMPACT_TAR;
        EMIMPACT_REALM emIMPACT_REALM;
    };
    struct CDATA_LVL { float fLIFE, fBASIC_VAR; WORD wTARNUM,wUSE_ARROWNUM,wUSE_CHARMNUM,wUSE_BULLETNUM; };
    struct SIMPACTS { EMIMPACT_ADDON emADDON; float fADDON_VAR[MAX_LEVEL],fADDON_VAR2[MAX_LEVEL]; };
    struct SSPEC { float fVAR1, fVAR2; DWORD dwFLAG; };
    struct SSPECS { EMSPEC_ADDON emSPEC; SSPEC sSPEC[MAX_LEVEL]; };
    struct SAPPLY
    {
        EMTYPES emBASIC_TYPE;
        EMSTATE_BLOW emSTATE_BLOW;
        DWORD dwCUREFLAG;
        CDATA_LVL sDATA_LVL[MAX_LEVEL];
        SIMPACTS sImpacts[MAX_IMPACT];
        SSPECS sSpecs[MAX_SPEC];
    };
    struct SSPECIAL_SKILL { EMSPECIALSKILLTYPE emSSTYPE; };
    struct SLEARN_LVL { DWORD dwLEVEL; };
    struct SLEARN { SLEARN_LVL sLVL_STEP[MAX_LEVEL]; };
}
struct GLSKILL
{
    SKILL::SSKILLBASIC m_sBASIC;
    SKILL::SAPPLY m_sAPPLY;
    SKILL::SSPECIAL_SKILL m_sSPECIAL_SKILL;
    SKILL::SLEARN m_sLEARN;
};
#define GLSKILL_H_
#include "../Lib_Client/G-Logic/RanLife/RanLifeSkillMetadata.h"

static unsigned long checks = 0;
#define CHECK(value) do { ++checks; if (!(value)) { \
    printf("FAIL line %d: %s\n", __LINE__, #value); exit(1); } } while (0)

static GLSKILL EmptyBuff()
{
    GLSKILL skill;
    memset(&skill, 0, sizeof(skill));
    skill.m_sBASIC.dwMAXLEVEL = SKILL::MAX_LEVEL;
    skill.m_sBASIC.emROLE = SKILL::EMROLE_NORMAL;
    skill.m_sBASIC.emACTION = SKILL::EMACTION_BUFF;
    skill.m_sBASIC.emIMPACT_SIDE = SIDE_OUR;
    skill.m_sBASIC.emIMPACT_TAR = TAR_SELF;
    skill.m_sBASIC.emIMPACT_REALM = REALM_SELF;
    for (WORD level = 0; level < SKILL::MAX_LEVEL; ++level)
    {
        skill.m_sAPPLY.sDATA_LVL[level].fLIFE = 60.0f;
        skill.m_sAPPLY.sDATA_LVL[level].wTARNUM = 1;
    }
    return skill;
}
static GLSKILL DefenseBuff()
{
    GLSKILL skill = EmptyBuff();
    skill.m_sAPPLY.emBASIC_TYPE = SKILL::EMFOR_DEFENSE;
    for (WORD level = 0; level < SKILL::MAX_LEVEL; ++level)
        skill.m_sAPPLY.sDATA_LVL[level].fBASIC_VAR = 10.0f;
    return skill;
}
static bool BasicSupported(int type)
{
    return type == SKILL::EMFOR_VARHP || type == SKILL::EMFOR_VARMP ||
        type == SKILL::EMFOR_VARSP || type == SKILL::EMFOR_DEFENSE ||
        type == SKILL::EMFOR_HITRATE || type == SKILL::EMFOR_AVOIDRATE ||
        type == SKILL::EMFOR_VARAP || type == SKILL::EMFOR_VARDAMAGE ||
        type == SKILL::EMFOR_VARDEFENSE || type == SKILL::EMFOR_PA ||
        type == SKILL::EMFOR_SA || type == SKILL::EMFOR_MA ||
        type == SKILL::EMFOR_RESIST;
}
static bool PositiveSpec(int type)
{
    return type == EMSPECA_PIERCE || type == EMSPECA_TARRANGE ||
        type == EMSPECA_MOVEVELO || type == EMSPECA_PSY_DAMAGE_REDUCE ||
        type == EMSPECA_MAGIC_DAMAGE_REDUCE ||
        type == EMSPECA_CHANGE_ATTACK_RANGE || type == EMSPECA_CHANGE_APPLY_RANGE;
}
static bool NegativeSpec(int type)
{
    return type == EMSPECA_ATTACKVELO || type == EMSPECA_SKILLDELAY;
}
static bool ReflectionSpec(int type)
{
    return type == EMSPECA_PSY_DAMAGE_REFLECTION || type == EMSPECA_MAGIC_DAMAGE_REFLECTION;
}

static void TestShape()
{
    CHECK(!RanLife::IsSupportedSelfBuff(NULL, 0));
    GLSKILL skill = DefenseBuff();
    for (WORD level = 0; level < SKILL::MAX_LEVEL; ++level)
        CHECK(RanLife::IsSupportedSelfBuff(&skill, level));
    CHECK(!RanLife::IsSupportedSelfBuff(&skill, SKILL::MAX_LEVEL));
    CHECK(!RanLife::IsSupportedSelfBuff(&skill, 65535));
    for (DWORD maximum = 0; maximum <= SKILL::MAX_LEVEL + 2; ++maximum)
    {
        skill = DefenseBuff(); skill.m_sBASIC.dwMAXLEVEL = maximum;
        CHECK(RanLife::IsSupportedSelfBuff(&skill, 0) == (maximum > 0 && maximum <= SKILL::MAX_LEVEL));
        CHECK(RanLife::IsSupportedSelfBuff(&skill, 4) == (maximum > 4 && maximum <= SKILL::MAX_LEVEL));
    }
    for (int value = 0; value <= SKILL::EMROLE_NSIZE; ++value)
    {
        skill = DefenseBuff(); skill.m_sBASIC.emROLE = (SKILL::EMROLE)value;
        CHECK(RanLife::IsSupportedSelfBuff(&skill, 0) == (value == SKILL::EMROLE_NORMAL));
    }
    for (int value = 0; value <= SKILL::EMACTION_NSIZE; ++value)
    {
        skill = DefenseBuff(); skill.m_sBASIC.emACTION = (SKILL::EMACTION)value;
        CHECK(RanLife::IsSupportedSelfBuff(&skill, 0) == (value == SKILL::EMACTION_BUFF));
    }
    for (int value = 0; value <= SIDE_SIZE; ++value)
    {
        skill = DefenseBuff(); skill.m_sBASIC.emIMPACT_SIDE = (EMIMPACT_SIDE)value;
        CHECK(RanLife::IsSupportedSelfBuff(&skill, 0) == (value == SIDE_OUR));
    }
    for (int value = 0; value <= TAR_SIZE; ++value)
    {
        skill = DefenseBuff(); skill.m_sBASIC.emIMPACT_TAR = (EMIMPACT_TAR)value;
        CHECK(RanLife::IsSupportedSelfBuff(&skill, 0) == (value == TAR_SELF || value == TAR_SPEC));
    }
    for (int value = 0; value <= REALM_SIZE; ++value)
    {
        skill = DefenseBuff(); skill.m_sBASIC.emIMPACT_REALM = (EMIMPACT_REALM)value;
        CHECK(RanLife::IsSupportedSelfBuff(&skill, 0) == (value == REALM_SELF));
    }
    for (int value = 0; value <= SKILL::EMSSTYPE_NSIZE; ++value)
    {
        skill = DefenseBuff(); skill.m_sSPECIAL_SKILL.emSSTYPE = (SKILL::EMSPECIALSKILLTYPE)value;
        CHECK(RanLife::IsSupportedSelfBuff(&skill, 0) == (value == SKILL::EMSSTYPE_NONE));
    }
    skill = DefenseBuff(); skill.m_sAPPLY.sDATA_LVL[0].wTARNUM = 0;
    CHECK(!RanLife::IsSupportedSelfBuff(&skill, 0));
    skill = DefenseBuff(); skill.m_sAPPLY.dwCUREFLAG = 1;
    CHECK(!RanLife::IsSupportedSelfBuff(&skill, 0));
    skill = DefenseBuff(); skill.m_sAPPLY.emSTATE_BLOW = (EMSTATE_BLOW)1;
    CHECK(!RanLife::IsSupportedSelfBuff(&skill, 0));
}

static void TestBasicsAndImpacts()
{
    for (int type = 0; type <= SKILL::FOR_TYPE_SIZE + 1; ++type)
    {
        GLSKILL skill = EmptyBuff(); skill.m_sAPPLY.emBASIC_TYPE = (SKILL::EMTYPES)type;
        skill.m_sAPPLY.sDATA_LVL[0].fBASIC_VAR = 10.0f;
        CHECK(RanLife::IsSupportedSelfBuff(&skill, 0) == BasicSupported(type));
        skill.m_sAPPLY.sDATA_LVL[0].fBASIC_VAR = -10.0f;
        CHECK(!RanLife::IsSupportedSelfBuff(&skill, 0));
        skill.m_sAPPLY.sDATA_LVL[0].fBASIC_VAR = 0.0f;
        CHECK(!RanLife::IsSupportedSelfBuff(&skill, 0)); // No persisted benefit.
    }
    for (int type = 0; type <= EIMPACTA_SIZE + 1; ++type)
    {
        GLSKILL skill = EmptyBuff();
        skill.m_sAPPLY.sImpacts[0].emADDON = (EMIMPACT_ADDON)type;
        skill.m_sAPPLY.sImpacts[0].fADDON_VAR[0] = 10.0f;
        const bool supported = type >= EMIMPACTA_HITRATE && type <= EMIMPACTA_RESIST;
        CHECK(RanLife::IsSupportedSelfBuff(&skill, 0) == supported);
        skill.m_sAPPLY.sImpacts[0].fADDON_VAR[0] = -10.0f;
        CHECK(!RanLife::IsSupportedSelfBuff(&skill, 0));
        skill.m_sAPPLY.sImpacts[0].fADDON_VAR[0] = 0.0f;
        CHECK(!RanLife::IsSupportedSelfBuff(&skill, 0));
    }
    for (int slot = 0; slot < SKILL::MAX_IMPACT; ++slot)
    {
        GLSKILL skill = DefenseBuff();
        skill.m_sAPPLY.sImpacts[slot].emADDON = EMIMPACTA_DEFENSE;
        skill.m_sAPPLY.sImpacts[slot].fADDON_VAR[0] = -1.0f;
        CHECK(!RanLife::IsSupportedSelfBuff(&skill, 0)); // Mixed harmful effect.
    }
}

static void TestSpecs()
{
    for (int type = 0; type <= EMSPECA_NSIZE + 1; ++type)
    {
        GLSKILL skill = EmptyBuff();
        SKILL::SSPECS& specs = skill.m_sAPPLY.sSpecs[0];
        specs.emSPEC = (EMSPEC_ADDON)type;
        specs.sSPEC[0].fVAR1 = 0.1f; specs.sSPEC[0].fVAR2 = 0.5f; specs.sSPEC[0].dwFLAG = 1;
        CHECK(RanLife::IsSupportedSelfBuff(&skill, 0) ==
            (PositiveSpec(type) || ReflectionSpec(type) || type == EMSPECA_NONBLOW));
        specs.sSPEC[0].fVAR1 = -0.1f;
        CHECK(RanLife::IsSupportedSelfBuff(&skill, 0) ==
            (NegativeSpec(type) || type == EMSPECA_NONBLOW));
        specs.sSPEC[0].fVAR1 = 0.0f; specs.sSPEC[0].dwFLAG = 0;
        CHECK(!RanLife::IsSupportedSelfBuff(&skill, 0));
    }
    for (int slot = 0; slot < SKILL::MAX_SPEC; ++slot)
    {
        const EMSPEC_ADDON harmful[] = { EMSPECA_REBIRTH, EMSPECA_RECBLOW,
            EMSPECA_TELEPORT, EMSPECA_POSITION_SHIFT, EMSPECA_STUN,
            EMSPECA_PROHIBIT_SKILL, EMSPECA_CONTINUOUS_DAMAGE, EMSPECA_BUFF_REMOVE,
            EMSPECA_ONWARD, EMSPECA_DEFENSE_SKILL_ACTIVE, EMSPECA_INVISIBLE,
            (EMSPEC_ADDON)65535 };
        for (unsigned int i = 0; i < sizeof(harmful)/sizeof(harmful[0]); ++i)
        {
            GLSKILL skill = DefenseBuff();
            skill.m_sAPPLY.sSpecs[slot].emSPEC = harmful[i];
            CHECK(!RanLife::IsSupportedSelfBuff(&skill, 0));
        }
    }
    GLSKILL skill = EmptyBuff();
    skill.m_sAPPLY.sSpecs[0].emSPEC = EMSPECA_PSY_DAMAGE_REFLECTION;
    skill.m_sAPPLY.sSpecs[0].sSPEC[0].fVAR1 = 0.2f;
    CHECK(!RanLife::IsSupportedSelfBuff(&skill, 0)); // Zero chance.
    skill.m_sAPPLY.sSpecs[0].sSPEC[0].fVAR2 = -0.5f;
    CHECK(!RanLife::IsSupportedSelfBuff(&skill, 0));
    skill.m_sAPPLY.sSpecs[0].sSPEC[0].fVAR2 = 0.5f;
    CHECK(RanLife::IsSupportedSelfBuff(&skill, 0));
}

static void TestNonFiniteAndRankIsolation()
{
    union FloatBits { unsigned int bits; float value; } infinity, nan;
    infinity.bits = 0x7f800000U; nan.bits = 0x7fc00000U;
    const float invalid[] = { -1.0f, 0.0f, infinity.value, -infinity.value, nan.value };
    for (unsigned int i = 0; i < sizeof(invalid)/sizeof(invalid[0]); ++i)
    {
        GLSKILL skill = DefenseBuff(); skill.m_sAPPLY.sDATA_LVL[0].fLIFE = invalid[i];
        CHECK(!RanLife::IsSupportedSelfBuff(&skill, 0));
    }
    const float nonfinite[] = { infinity.value, -infinity.value, nan.value };
    for (unsigned int i = 0; i < sizeof(nonfinite)/sizeof(nonfinite[0]); ++i)
    {
        GLSKILL skill = DefenseBuff(); skill.m_sAPPLY.sDATA_LVL[0].fBASIC_VAR = nonfinite[i];
        CHECK(!RanLife::IsSupportedSelfBuff(&skill, 0));
        skill = DefenseBuff(); skill.m_sAPPLY.sImpacts[4].emADDON = EMIMPACTA_DEFENSE;
        skill.m_sAPPLY.sImpacts[4].fADDON_VAR[0] = nonfinite[i];
        CHECK(!RanLife::IsSupportedSelfBuff(&skill, 0));
        skill = DefenseBuff(); skill.m_sAPPLY.sSpecs[4].emSPEC = EMSPECA_MOVEVELO;
        skill.m_sAPPLY.sSpecs[4].sSPEC[0].fVAR1 = nonfinite[i];
        CHECK(!RanLife::IsSupportedSelfBuff(&skill, 0));
        skill = DefenseBuff(); skill.m_sAPPLY.sSpecs[4].emSPEC = EMSPECA_MOVEVELO;
        skill.m_sAPPLY.sSpecs[4].sSPEC[0].fVAR2 = nonfinite[i];
        CHECK(!RanLife::IsSupportedSelfBuff(&skill, 0));
    }
    GLSKILL skill = DefenseBuff();
    skill.m_sAPPLY.sDATA_LVL[1].fBASIC_VAR = -10.0f;
    CHECK(RanLife::IsSupportedSelfBuff(&skill, 0));
    CHECK(!RanLife::IsSupportedSelfBuff(&skill, 1));
    skill = EmptyBuff(); skill.m_sAPPLY.sSpecs[4].emSPEC = EMSPECA_ATTACKVELO;
    skill.m_sAPPLY.sSpecs[4].sSPEC[8].fVAR1 = -0.1f;
    CHECK(!RanLife::IsSupportedSelfBuff(&skill, 0));
    CHECK(RanLife::IsSupportedSelfBuff(&skill, 8));
    CHECK(RanLife::SkillMetadataFinite(FLT_MAX));
    CHECK(RanLife::SkillMetadataFinite(-FLT_MAX));
    CHECK(!RanLife::SkillMetadataFinite(nan.value));
}

static void TestNativeNeutralImpactSentinel()
{
    GLSKILL skill=DefenseBuff();
    skill.m_sAPPLY.sImpacts[4].emADDON=EIMPACTA_SIZE;
    for(WORD rank=0;rank<SKILL::MAX_LEVEL;++rank)
        skill.m_sAPPLY.sImpacts[4].fADDON_VAR2[rank]=1.0f;
    for(WORD rank=0;rank<SKILL::MAX_LEVEL;++rank)
        CHECK(RanLife::IsSupportedSelfBuff(&skill,rank));
    skill.m_sBASIC.emIMPACT_REALM=REALM_ZONE;
    CHECK(!RanLife::IsSupportedSelfBuff(&skill,0));
    CHECK(RanLife::IsSupportedSelfBuff(&skill,0,true));
    skill.m_sAPPLY.sImpacts[4].fADDON_VAR[0]=0.5f;
    CHECK(!RanLife::IsSupportedSelfBuff(&skill,0,true));
    skill.m_sAPPLY.sImpacts[4].fADDON_VAR[0]=0;
    skill.m_sAPPLY.sImpacts[4].fADDON_VAR2[SKILL::MAX_LEVEL-1]=2.0f;
    CHECK(!RanLife::IsSupportedSelfBuff(&skill,0,true));
    skill.m_sAPPLY.sImpacts[4].fADDON_VAR2[SKILL::MAX_LEVEL-1]=1.0f;
    skill.m_sAPPLY.sImpacts[4].emADDON=(EMIMPACT_ADDON)(EIMPACTA_SIZE+1);
    CHECK(!RanLife::IsSupportedSelfBuff(&skill,0,true));
}

static GLSKILL NativeShamanProtection()
{
    // Supplied SSF 14/5: 300-second group protection plus native DIS_ALL
    // cleanse. The CURE numeric value is not an HP/damage mutation.
    GLSKILL skill=EmptyBuff();
    skill.m_sBASIC.emIMPACT_REALM=REALM_ZONE;
    skill.m_sAPPLY.emBASIC_TYPE=SKILL::EMFOR_CURE;
    skill.m_sAPPLY.dwCUREFLAG=DIS_ALL;
    skill.m_sAPPLY.sSpecs[0].emSPEC=EMSPECA_NONBLOW;
    skill.m_sAPPLY.sImpacts[4].emADDON=EIMPACTA_SIZE;
    const float nativeValues[SKILL::MAX_LEVEL]={15,30,45,60,80,100,120,140,160};
    for(WORD rank=0;rank<SKILL::MAX_LEVEL;++rank)
    {
        skill.m_sAPPLY.sDATA_LVL[rank].fLIFE=300.0f;
        skill.m_sAPPLY.sDATA_LVL[rank].fBASIC_VAR=nativeValues[rank];
        skill.m_sAPPLY.sSpecs[0].sSPEC[rank].dwFLAG=DIS_ALL;
        skill.m_sAPPLY.sImpacts[4].fADDON_VAR2[rank]=1.0f;
    }
    return skill;
}

static void TestNativePersistentCureProtection()
{
    for(WORD rank=0;rank<SKILL::MAX_LEVEL;++rank)
    {
        GLSKILL skill=NativeShamanProtection();
        CHECK(RanLife::IsSupportedSelfBuff(&skill,rank,true));
        CHECK(!RanLife::IsSupportedSelfBuff(&skill,rank)); // Group shape stays explicit.
        skill.m_sAPPLY.dwCUREFLAG=DIS_STUN;
        skill.m_sAPPLY.sSpecs[0].sSPEC[rank].dwFLAG=DIS_STUN;
        CHECK(RanLife::IsSupportedSelfBuff(&skill,rank,true));
        skill.m_sAPPLY.dwCUREFLAG=0;
        CHECK(!RanLife::IsSupportedSelfBuff(&skill,rank,true));
        skill=NativeShamanProtection();skill.m_sAPPLY.dwCUREFLAG=DWORD(DIS_ALL)|0x100U;
        CHECK(!RanLife::IsSupportedSelfBuff(&skill,rank,true));
        skill=NativeShamanProtection();skill.m_sAPPLY.sSpecs[0].sSPEC[rank].dwFLAG=DWORD(DIS_ALL)|0x100U;
        CHECK(!RanLife::IsSupportedSelfBuff(&skill,rank,true));
        skill=NativeShamanProtection();skill.m_sAPPLY.sSpecs[0].sSPEC[rank].dwFLAG=0;
        CHECK(!RanLife::IsSupportedSelfBuff(&skill,rank,true));
        skill=NativeShamanProtection();skill.m_sAPPLY.sSpecs[0].emSPEC=EMSPECA_NULL;
        skill.m_sAPPLY.sImpacts[0].emADDON=EMIMPACTA_DEFENSE;
        skill.m_sAPPLY.sImpacts[0].fADDON_VAR[rank]=1;
        CHECK(!RanLife::IsSupportedSelfBuff(&skill,rank,true)); // Other benefit is not lasting immunity.
        skill=NativeShamanProtection();skill.m_sAPPLY.sDATA_LVL[rank].fLIFE=0;
        CHECK(!RanLife::IsSupportedSelfBuff(&skill,rank,true)); // Instant cleanse remains excluded.
        skill=NativeShamanProtection();skill.m_sAPPLY.sDATA_LVL[rank].fBASIC_VAR=-1;
        CHECK(!RanLife::IsSupportedSelfBuff(&skill,rank,true));
        skill=NativeShamanProtection();skill.m_sAPPLY.sImpacts[0].emADDON=EMIMPACTA_HITRATE;
        skill.m_sAPPLY.sImpacts[0].fADDON_VAR[rank]=-2;
        CHECK(!RanLife::IsSupportedSelfBuff(&skill,rank,true));
        skill=NativeShamanProtection();skill.m_sAPPLY.sSpecs[1].emSPEC=EMSPECA_BUFF_REMOVE;
        CHECK(!RanLife::IsSupportedSelfBuff(&skill,rank,true));
        skill=NativeShamanProtection();skill.m_sAPPLY.sSpecs[1].emSPEC=(EMSPEC_ADDON)65535;
        CHECK(!RanLife::IsSupportedSelfBuff(&skill,rank,true));
        skill=NativeShamanProtection();skill.m_sBASIC.emIMPACT_SIDE=SIDE_ENEMY;
        CHECK(!RanLife::IsSupportedSelfBuff(&skill,rank,true));
        skill=NativeShamanProtection();skill.m_sBASIC.emACTION=SKILL::EMACTION_NORMAL;
        CHECK(!RanLife::IsSupportedSelfBuff(&skill,rank,true));
    }
    union FloatBits {unsigned int bits;float value;}nan,infinite;
    nan.bits=0x7fc00000U;infinite.bits=0x7f800000U;
    GLSKILL skill=NativeShamanProtection();skill.m_sAPPLY.sDATA_LVL[0].fBASIC_VAR=nan.value;
    CHECK(!RanLife::IsSupportedSelfBuff(&skill,0,true));
    skill=NativeShamanProtection();skill.m_sAPPLY.sDATA_LVL[0].fBASIC_VAR=infinite.value;
    CHECK(!RanLife::IsSupportedSelfBuff(&skill,0,true));
    skill=NativeShamanProtection();skill.m_sAPPLY.sSpecs[0].sSPEC[0].fVAR1=nan.value;
    CHECK(!RanLife::IsSupportedSelfBuff(&skill,0,true));
    skill=NativeShamanProtection();skill.m_sAPPLY.sSpecs[0].sSPEC[0].fVAR2=infinite.value;
    CHECK(!RanLife::IsSupportedSelfBuff(&skill,0,true));
    // Supplied 14/6 has a real accuracy penalty, even alongside SP recovery.
    skill=EmptyBuff();skill.m_sBASIC.emIMPACT_REALM=REALM_ZONE;
    skill.m_sAPPLY.emBASIC_TYPE=SKILL::EMFOR_VARSP;
    skill.m_sAPPLY.sDATA_LVL[8].fBASIC_VAR=.08f;
    skill.m_sAPPLY.sImpacts[0].emADDON=EMIMPACTA_HITRATE;
    skill.m_sAPPLY.sImpacts[0].fADDON_VAR[8]=-2;
    CHECK(!RanLife::IsSupportedSelfBuff(&skill,8,true));
}

int main()
{
    TestShape(); TestBasicsAndImpacts(); TestSpecs(); TestNonFiniteAndRankIsolation(); TestNativeNeutralImpactSentinel();
    TestNativePersistentCureProtection();
    printf("RanLife skill metadata: PASS %lu checks\n", checks);
    return 0;
}
