#pragma once
class GLChar;
namespace RanLife
{
    // An ambiguous inventory commit must never be overwritten by an older
    // live snapshot. The normal Field lifecycle retires it without saving.
    bool IsHunterPotionRecoveryUncertain(const GLChar& actor);
    bool IsHunterPvPGuildGearUncertain(const GLChar& actor);
}
