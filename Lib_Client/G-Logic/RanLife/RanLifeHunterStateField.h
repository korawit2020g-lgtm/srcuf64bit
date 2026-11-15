#pragma once
class GLChar;class GLGaeaServer;
namespace RanLife
{
    void BindHunterFieldState(GLGaeaServer& field,GLChar& actor,unsigned long generation);
    bool HasHunterFieldStateBinding(const GLChar& actor);
    unsigned long HunterFieldStateGeneration(const GLChar& actor);
    void PublishHunterFieldState(GLGaeaServer& field,GLChar& actor,unsigned long now);
}
