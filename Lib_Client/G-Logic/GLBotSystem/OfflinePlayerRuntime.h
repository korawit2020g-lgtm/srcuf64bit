#pragma once

class GLChar;
class GLPetField;
namespace OfflinePlayer
{
    // All Field-side calls are serialized on the existing world update thread.
    // State is external to GLChar, and never restored as an offline controller.
    bool ManagedHuman(const GLChar& actor);
    // Short, exact-owner checkpoint pause; never a persistent invulnerability flag.
    bool HumanCheckpointFrozen(const GLChar& actor);
    void HumanPlayerAttack(GLChar& actor);
    bool HumanF6PotionOwner(const GLChar& actor);
    bool HumanPotionTraceDue(GLChar& actor,DWORD now);
    bool AllowHumanBotClock(const GLChar& actor);
    bool AllowHumanAfkClock(const GLChar& actor);
    bool BeforeHumanFrame(GLChar& actor,DWORD now);
    bool BeforeHumanPetFrame(GLPetField& pet,DWORD now);
    bool HumanAfkDue(GLChar& actor,DWORD now);
    bool HumanDebitUsage(GLChar& actor,DWORD seconds,int& remaining);
}
