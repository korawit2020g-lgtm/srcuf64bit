#pragma once
// Selection policy only. The caller must supply a complete, consistent snapshot
// and must atomically recheck every proof before mutating durable desired state.
#include <algorithm>
#include <vector>

namespace RanLifeTownSelection
{
    enum { FIRST_ID=20000, LAST_ID=20499, MAX_REQUEST=99 };
    enum Mode { NONE=0, HUNT=1, SHOP=2, AFK=3 };
    enum Result
    {
        OK=0, INVALID_REQUEST, INCOMPLETE_SNAPSHOT, DUPLICATE_IDENTITY,
        INVALID_DESIRED_STATE, PROTECTED_EXISTING, WOULD_REMOVE_EXISTING,
        INSUFFICIENT_ELIGIBLE
    };

    // known covers identity ownership, desired state, guild membership,
    // live actor/session/event presence, and lease status; unknown fails closed.
    struct Candidate
    {
        unsigned user, character, desiredMode;
        bool known, identityVerified, enabled, guildMember, reserved;
        bool desiredActive, leaseActive, runtimeBusy;
        Candidate() : user(0), character(0), desiredMode(0), known(false),
            identityVerified(false), enabled(false), guildMember(false), reserved(false),
            desiredActive(false), leaseActive(false), runtimeBusy(false) {}
    };
    struct Plan
    {
        Result result;
        std::vector<unsigned> keep, assign;
        unsigned eligible;
        Plan() : result(INCOMPLETE_SNAPSHOT), eligible(0) {}
        void Fail(Result reason) { result=reason; keep.clear(); assign.clear(); eligible=0; }
    };
    inline bool ByUser(const Candidate& left,const Candidate& right)
    { return left.user<right.user; }

    // requested is the desired TOTAL count, not an increment.
    // An existing same-mode assignment is kept unchanged, even when leased.
    // This function never drops existing assignments or creates partial plans.
    inline Plan Select(const std::vector<Candidate>& snapshot,bool complete,
        unsigned requestedMode,unsigned requested)
    {
        Plan plan;
        if (requestedMode!=SHOP && requestedMode!=AFK)
        { plan.Fail(INVALID_REQUEST); return plan; }
        if (requested==0 || requested>MAX_REQUEST)
        { plan.Fail(INVALID_REQUEST); return plan; }
        if (!complete || snapshot.size()>LAST_ID-FIRST_ID+1)
        { plan.Fail(INCOMPLETE_SNAPSHOT); return plan; }

        std::vector<Candidate> rows(snapshot);
        std::sort(rows.begin(),rows.end(),ByUser);
        for (size_t i=0;i<rows.size();++i)
        {
            const Candidate& row=rows[i];
            if (!row.known || !row.identityVerified || row.user<FIRST_ID ||
                row.user>LAST_ID || row.user!=row.character)
            { plan.Fail(INCOMPLETE_SNAPSHOT); return plan; }
            if (i && rows[i-1].user==row.user)
            { plan.Fail(DUPLICATE_IDENTITY); return plan; }
            if (row.desiredMode>AFK || (row.desiredActive && row.desiredMode==NONE))
            { plan.Fail(INVALID_DESIRED_STATE); return plan; }

            if (row.desiredActive && row.desiredMode==requestedMode)
            {
                if (!row.enabled || row.guildMember || row.reserved)
                { plan.Fail(PROTECTED_EXISTING); return plan; }
                plan.keep.push_back(row.user);
            }
        }
        if (plan.keep.size()>requested)
        { plan.Fail(WOULD_REMOVE_EXISTING); return plan; }
        const size_t needed=requested-plan.keep.size();
        for (size_t i=0;i<rows.size();++i)
        {
            const Candidate& row=rows[i];
            // Inactive assignments to any mode are not silently repurposed.
            if (!row.enabled || row.guildMember || row.reserved ||
                row.desiredMode!=NONE || row.desiredActive ||
                row.leaseActive || row.runtimeBusy) continue;
            ++plan.eligible;
            if (plan.assign.size()<needed) plan.assign.push_back(row.user);
        }
        if (plan.assign.size()!=needed)
        { plan.Fail(INSUFFICIENT_ELIGIBLE); return plan; }
        plan.result=OK;
        return plan;
    }
}