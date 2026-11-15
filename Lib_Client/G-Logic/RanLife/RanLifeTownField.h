#pragma once
#include "RanLifeTown.h"

class GLChar;
class GLGaeaServer;
class GLLandMan;
namespace RanLife
{
    const TownSettings& GetTownSettings();
    TownRole GetTownRole(const GLChar& actor);
    bool ResolveTownSpawn(GLGaeaServer& field, UInt32 user, UInt32 character,
        Point& position, UInt32& gate);
    void StatusTown(GLGaeaServer& field);
    bool IsMonsterSpawnMap(GLLandMan* land);
    bool ResolveMonsterSpawn(GLGaeaServer& field, UInt32 mapID, UInt32 user,
        UInt32 radius, UInt32& seed, Point& position);
}
