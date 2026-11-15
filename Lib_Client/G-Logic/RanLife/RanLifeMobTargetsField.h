#pragma once
#include "../GLContrlSkillMsg.h"
class GLChar;class GLGaeaServer;class GLCrow;struct GLSKILL;
namespace RanLife
{
    bool PrepareHunterMobSkillRequest(GLGaeaServer& field,GLChar& actor,
        const GLSKILL& skill,WORD rank,GLCrow& primary,GLMSG::SNETPC_REQ_SKILL& request);
}
