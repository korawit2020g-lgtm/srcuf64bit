#pragma once
#include "../GLContrlSkillMsg.h"
class GLChar;class GLACTOR;class GLGaeaServer;class GLLandMan;
struct GLSKILL;struct SSKILLACT;struct SSKILLACTEX;
namespace RanLife
{
    bool ArmHunterMobSkillCast(GLGaeaServer& field,GLChar& actor,const GLSKILL& skill,
        WORD rank,const GLMSG::SNETPC_REQ_SKILL& request);
    bool ConfirmHunterMobSkillCast(GLGaeaServer& field,GLChar& actor,SNATIVEID activeSkill,
        WORD rank,WORD targetCount,const STARID* targets);
    bool IsHunterMobSkillCast(GLGaeaServer& field,GLChar& actor,SNATIVEID activeSkill,
        WORD targetCount,const STARID* targets);
    bool HasHunterMobSkillPendingEffects(GLGaeaServer& field,GLChar& actor);
    void CancelHunterMobSkillCast(GLChar& actor);
    bool IsHunterMobSkillTarget(GLGaeaServer& field,GLChar& actor,SNATIVEID skill,
        WORD rank,GLACTOR& target,WORD index);
    bool InitHunterMobSkillOrigin(GLGaeaServer& field,GLChar& actor,SNATIVEID skill,
        WORD rank,D3DXVECTOR3& origin,D3DXVECTOR3& angle);
    void CaptureHunterMobSkillEffect(GLGaeaServer& field,GLLandMan& land,SSKILLACT& effect);
    bool VerifyHunterMobSkillEffect(GLGaeaServer& field,GLLandMan& land,const SSKILLACT& effect);
    void CaptureHunterMobSkillEffectEx(GLGaeaServer& field,GLLandMan& land,SSKILLACTEX& effect);
    bool VerifyHunterMobSkillEffectEx(GLGaeaServer& field,GLLandMan& land,const SSKILLACTEX& effect);
}
