#pragma once
#include "RanLife.h"

namespace RanLife
{
    // Runtime policy only. Never serialize this structure or use it as a lease.
    // __int64 follows the existing legacy Windows compiler conventions.
    typedef unsigned __int64 AdmissionRevision;

    inline int SchoolMapSchool(UInt32 map)
    {
        if (map == 2U) return 0;
        if (map == 5U) return 1;
        if (map == 8U) return 2;
        return -1; // Other main IDs and every nonzero submap are unrestricted.
    }

    inline bool NoviceSchoolMapAllowed(UInt32 level, UInt32 school, UInt32 map)
    {
        const int required = SchoolMapSchool(map);
        return level > 1U || required < 0 ||
            (school < 3U && school == UInt32(required));
    }

    inline bool IsTrainingDummyNative(UInt32 mainID, UInt32 subID)
    {
        return mainID == 8U && subID == 21U;
    }

    struct AdmissionSettings
    {
        UInt32 initialMin, initialMax, gapMin, gapMax, retryDelay;

        AdmissionSettings(UInt32 firstMin=1000U, UInt32 firstMax=15000U,
            UInt32 nextMin=250U, UInt32 nextMax=1000U, UInt32 retry=5000U)
            : initialMin(firstMin), initialMax(firstMax), gapMin(nextMin),
              gapMax(nextMax), retryDelay(retry) {}

        bool Valid() const
        {
            // Every deadline is less than half a DWORD tick cycle away.
            // A positive global gap prevents an entire cohort in one frame.
            return initialMin <= initialMax && initialMax < 0x80000000U &&
                gapMin > 0U && gapMin <= gapMax && gapMax < 0x80000000U &&
                retryDelay > 0U && retryDelay < 0x80000000U;
        }
    };

    struct AdmissionTicket
    {
        AdmissionRevision revision;
        UInt32 due;
        bool active;
        AdmissionTicket() : revision(0), due(0), active(false) {}
    };

    class AdmissionSchedule
    {
    public:
        enum { FIRST_ID=20000, LAST_ID=20499, CAPACITY=500 };

        explicit AdmissionSchedule(UInt32 seed=0x52414E4CU,
            const AdmissionSettings& settings=AdmissionSettings())
            : m_settings(settings), m_seed(seed), m_random(StableMix(seed ^ 0x41444D49U)),
              m_globalDue(0), m_gapArmed(false) {}

        static bool ValidIdentity(UInt32 user)
        { return user >= FIRST_ID && user <= LAST_ID; }

        static bool ValidRevision(AdmissionRevision revision)
        { return revision > 0 && revision <= ((~AdmissionRevision(0)) >> 1); }

        static bool TickReady(UInt32 now, UInt32 deadline)
        { return UInt32(now-deadline) < 0x80000000U; }

        bool Observe(UInt32 user, AdmissionRevision revision, bool active, UInt32 now)
        {
            if (!ValidIdentity(user)) return false;
            AdmissionTicket& ticket=m_tickets[user-FIRST_ID];
            if (!m_settings.Valid() || !ValidRevision(revision))
            {
                ticket.active=false; // Invalid snapshots cannot admit an old ticket.
                ticket.due=0;
                return false;
            }
            if (revision < ticket.revision) return false; // Stale start/stop cannot win.
            if (!active)
            {
                ticket.revision=revision;
                ticket.active=false;
                ticket.due=0;
                return true;
            }
            if (ticket.revision == revision)
                return ticket.active; // Polling never postpones an existing deadline.
            ticket.revision=revision;
            ticket.active=true;
            const UInt32 low=UInt32(revision);
            const UInt32 high=UInt32(revision >> 32);
            const UInt32 mixed=StableMix(m_seed ^ StableMix(user) ^ low ^ StableMix(high));
            ticket.due=now+Between(mixed,m_settings.initialMin,m_settings.initialMax);
            return true;
        }

        bool Ready(UInt32 user, AdmissionRevision revision, UInt32 now) const
        {
            const AdmissionTicket* ticket=Find(user);
            return m_settings.Valid() && ValidRevision(revision) && ticket &&
                ticket->active && ticket->revision == revision &&
                TickReady(now,ticket->due) &&
                (!m_gapArmed || TickReady(now,m_globalDue));
        }

        bool TryAdmit(UInt32 user, AdmissionRevision revision, UInt32 now)
        {
            if (!Ready(user,revision,now)) return false;
            AdmissionTicket& ticket=m_tickets[user-FIRST_ID];
            // Consume before trying to create/load. Even a failed attempt burns
            // the global budget and waits a bounded retry interval. A successful
            // existing actor/session naturally skips future admission attempts.
            ticket.due=now+m_settings.retryDelay;
            m_random=m_random*1664525U+1013904223U;
            m_globalDue=now+Between(m_random,m_settings.gapMin,m_settings.gapMax);
            m_gapArmed=true;
            return true;
        }

        void Cancel(UInt32 user)
        {
            if (!ValidIdentity(user)) return;
            AdmissionTicket& ticket=m_tickets[user-FIRST_ID];
            ticket.active=false;
            ticket.due=0;
            // Keep the revision tombstone: the same/stale start must not rearm.
        }

        const AdmissionTicket* Find(UInt32 user) const
        { return ValidIdentity(user) ? &m_tickets[user-FIRST_ID] : 0; }

        UInt32 GlobalDue() const { return m_globalDue; }
        bool GapArmed() const { return m_gapArmed; }
        const AdmissionSettings& Settings() const { return m_settings; }

    private:
        static UInt32 Between(UInt32 random, UInt32 minimum, UInt32 maximum)
        { return minimum+random%(maximum-minimum+1U); }

        AdmissionSettings m_settings;
        UInt32 m_seed, m_random, m_globalDue;
        bool m_gapArmed;
        AdmissionTicket m_tickets[CAPACITY];
    };
}
