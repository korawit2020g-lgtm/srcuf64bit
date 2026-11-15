#pragma once
#include "RanLife.h"

namespace RanLife
{
    // Worker-owned readiness evidence, not durable intent or a lease token.
    // All intervals are shorter than a tick cycle; subtraction handles wrap.
    struct RestoreProof
    {
        UInt32 generation, lastProof, lastProbe;
        bool proven;

        RestoreProof() : generation(0), lastProof(0), lastProbe(0), proven(false) {}

        void Reset(UInt32 nextGeneration, UInt32 now)
        {
            generation = nextGeneration;
            lastProof = lastProbe = now;
            proven = false;
        }
        bool Accept(UInt32 proofGeneration, UInt32 now)
        {
            if (!proofGeneration || proofGeneration != generation) return false;
            proven = true;
            lastProof = now;
            return true;
        }
        bool Expired(UInt32 currentGeneration, UInt32 now) const
        {
            return currentGeneration != 0 && currentGeneration == generation &&
                UInt32(now - lastProof) >= 45000U;
        }
        bool ProbeDue(UInt32 now) const
        { return UInt32(now - lastProbe) >= 10000U; }
        void SentProbe(UInt32 now) { lastProbe = now; }
    };

    enum RestoreAction
    {
        RESTORE_KEEP = 0,
        RESTORE_CREATE_SHADOW,
        RESTORE_PROBE_SHADOW,
        RESTORE_RESET_SHADOW,
        RESTORE_DROP_SHADOW
    };

    // A failed read is never interpreted as an explicit stop. The owner must
    // freshly fence CREATE/DROP against SQL intent before applying this result.
    // RESET removes only the Agent shadow: no Field offline broadcast, SQL
    // intent update, inventory mutation or lease clearing belongs here.
    inline RestoreAction DecideRestoreShadow(bool snapshotValid,
        bool desiredManaged, bool desiredActive, bool hasSession,
        bool sessionOnline, bool bindingMatches, bool proofExpired, bool probeDue)
    {
        if (!snapshotValid || !desiredManaged) return RESTORE_KEEP;
        if (!desiredActive) return hasSession ? RESTORE_DROP_SHADOW : RESTORE_KEEP;
        if (!hasSession) return RESTORE_CREATE_SHADOW;
        if (!sessionOnline || !bindingMatches || proofExpired) return RESTORE_RESET_SHADOW;
        return probeDue ? RESTORE_PROBE_SHADOW : RESTORE_KEEP;
    }
}
