#pragma once
#include "../GLContrlSkillMsg.h"
class GLChar;
class GLGaeaServer;
class GLLandMan;
struct SSKILLACTEX;
struct SSKILLACT;
struct GLSKILL;
namespace RanLife
{
    bool IsHunterHealingSkill(const GLSKILL* skill,WORD rank);
    void CaptureHunterPartyHealEffect(GLGaeaServer& field,GLLandMan& land,SSKILLACT& effect);
    bool VerifyHunterPartyHealEffect(GLGaeaServer& field,GLLandMan& land,const SSKILLACT& effect);
    void CaptureHunterPartyBuffEffect(GLGaeaServer& field,GLLandMan& land,SSKILLACTEX& effect);
    bool VerifyHunterPartyBuffEffect(GLGaeaServer& field,GLLandMan& land,const SSKILLACTEX& effect);
    bool TryHunterPartyBuff(GLGaeaServer& field,GLChar& actor,DWORD now);
    bool FrameHunterPartySupport(GLGaeaServer& field,GLChar& actor,DWORD now);
    bool HasHunterPartySupportPending(GLGaeaServer& field,GLChar& actor);
    bool HasHunterEmergencyHealReady(GLGaeaServer& field,GLChar& actor);
    bool TryHunterPartySupport(GLGaeaServer& field,GLChar& actor,DWORD now);
    bool IsHunterPartyBuffRequest(GLGaeaServer& field,GLChar& actor,
        const GLMSG::SNETPC_REQ_SKILL& request);
    bool IsHunterPartyBuffCast(GLGaeaServer& field,GLChar& actor,
        SNATIVEID activeSkill,WORD targetCount,const STARID* targets);
    bool IsHunterPartyBuffTarget(GLGaeaServer& field,GLChar& actor,
        SNATIVEID activeSkill,GLChar& target);
    bool IsHunterPartyBuffEffect(GLGaeaServer& field,GLChar& actor,
        SNATIVEID skill,WORD rank,GLChar& target);
    void CancelHunterPartyBuff(GLChar& actor);
}
