#ifndef RANLIFE_GM_EVENT_H
#define RANLIFE_GM_EVENT_H
#include <windows.h>
#include <stddef.h>
#include "RanLifeGMControlPolicy.h"
class CAgentServer;
class GLGaeaServer;
class GLChar;
class GLCharAG;
class GLACTOR;
class GLLandMan;
struct D3DXVECTOR3;
struct SLEVEL_REQUIRE;
struct STARGETID;
struct SSKILLACT;
struct SSKILLACTEX;
namespace RanLife
{
    class VirtualSessionRegistry;
    // Legacy starts retain contiguous IDs. Profiled starts carry an exact ready
    // generation per selected identity, indexed by user minus EVENT_AI_FIRST.
    bool GMEventAgentPreflight(CAgentServer& agent,const VirtualSessionRegistry& registry,
        GLCharAG* admin,DWORD action,DWORD map,DWORD count,DWORD kind,
        char* report,size_t reportSize,DWORD* firstIdentity=NULL,DWORD* generations=NULL,DWORD operation=0);
    void GMEventAgentFinishPlan(const VirtualSessionRegistry& registry,DWORD operation,bool accepted);
    bool GMEventAgentOwns(const VirtualSessionRegistry& registry,DWORD user);
    bool GMEventAgentMapMatches(const VirtualSessionRegistry& registry,DWORD user,DWORD proposedMap);
    bool GMEventAgentDesiredMatches(const VirtualSessionRegistry& registry,DWORD user,DWORD map,DWORD radius,LONGLONG revision);
    bool GMEventFieldReadyProof(GLGaeaServer& field,GLChar& actor,DWORD generation);
    bool GMEventFieldDesiredMatches(GLGaeaServer& field,const GLChar& actor,DWORD map,DWORD radius,LONGLONG revision);
    bool GMEventNativeMapMoveAllowed(GLGaeaServer& field,GLChar& actor,DWORD eventMap,DWORD targetMap);

    bool GMEventNativeRebirth(GLGaeaServer& field,GLChar& actor,DWORD map,DWORD gate);
    void GMEventSetSkillRebirth(GLChar& actor,bool enabled);
    void GMEventRecordDeath(GLGaeaServer& field,GLChar& victim,const STARGETID& assault);
    float GMEventApproachRange(GLChar& actor,GLACTOR& target,bool& canCast);
    BOOL GMEventFieldCommand(GLGaeaServer& field,DWORD action,DWORD map,DWORD count,
        DWORD kind,char* report,size_t reportSize,DWORD firstIdentity=0,const DWORD* generations=NULL);
    bool GMEventOffensiveSkillAllowed(const GLChar& actor,DWORD tier);
    bool GMEventUsesGuildProfile(const GLChar& actor);
    bool GMEventGuildMeetsMapRequirement(GLGaeaServer& field,GLChar& actor,
        DWORD targetMap,const SLEVEL_REQUIRE& requirement);
    // true owns this actor for this frame, including registration wait and stop.
    bool GMEventFrameActor(GLGaeaServer& field,GLChar& actor,DWORD now);
    bool GMEventTargetCandidate(GLGaeaServer& field,GLChar& actor,GLACTOR& target);
    void GMEventCancelSkill(GLChar& actor);
    bool GMEventOwnsActor(const GLChar& actor);
    bool GMEventAllowsSupport(const GLChar& actor);
    bool GMEventAllowsHit(GLGaeaServer& field,const GLChar& actor,DWORD mobID);
    bool GMEventSkillOrigin(GLChar& actor,DWORD skill,WORD rank,D3DXVECTOR3& origin,D3DXVECTOR3& angle);
    bool GMEventSkillTarget(GLGaeaServer& field,GLChar& actor,DWORD skill,
        WORD rank,GLACTOR& target,WORD index);
    bool GMEventArmSkill(GLChar& actor,DWORD skill,WORD rank,
        WORD count,const void* targets,const D3DXVECTOR3& center);
    bool GMEventConfirmSkill(GLChar& actor,DWORD skill,WORD rank,WORD count,const void* targets);
    bool GMEventCaptureEffect(GLGaeaServer& field,GLLandMan& land,SSKILLACT& effect);
    bool GMEventCaptureEffectEx(GLGaeaServer& field,GLLandMan& land,SSKILLACTEX& effect);
    bool GMEventVerifyEffect(GLGaeaServer& field,GLLandMan& land,const SSKILLACT& effect,bool& handled);
    bool GMEventVerifyEffectEx(GLGaeaServer& field,GLLandMan& land,const SSKILLACTEX& effect,bool& handled);
}
#endif
