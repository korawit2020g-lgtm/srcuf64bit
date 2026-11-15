#pragma once
#include "RanLifeHunterProgression.h"

namespace RanLife
{
    // Appearance eligibility only. The caller supplies its exact current
    // Field/map binding and active hunt-role proof. Never mutate bot state,
    // account time, premium status, AFK status or player configuration here.
    inline bool HunterAutoAppearance(bool persistent, UInt32 user, UInt32 character,
        bool fieldBound, bool huntEnabled, bool hunterRole, bool afk, bool merchant)
    {
        return HunterProgressionIdentity(persistent,user,character) &&
            fieldBound && huntEnabled && hunterRole && !afk && !merchant;
    }
}
