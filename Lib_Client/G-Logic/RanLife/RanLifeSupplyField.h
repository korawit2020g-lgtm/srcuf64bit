#pragma once
#include "RanLifeAdmissionPolicy.h"
class GLChar;
class GLGaeaServer;
namespace RanLife
{
    bool MaintainHunterSupply(GLGaeaServer& field,GLChar& actor,unsigned long now);
    bool MaintainActiveHunterSupply(GLGaeaServer& field,GLChar& actor,unsigned long now);
    bool HunterSupplyRefillDue(GLChar& actor,unsigned long now);
    bool IsHunterSupplyBusy(const GLChar& actor);
    unsigned long HunterSupplyVisitFlags(const GLChar& actor);
    bool HunterSupplyMatchesDesired(const GLChar& actor,UInt32 desiredMap,
        AdmissionRevision desiredRevision);
}
