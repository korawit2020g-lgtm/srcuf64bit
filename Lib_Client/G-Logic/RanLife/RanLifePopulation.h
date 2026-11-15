#pragma once
#include "RanLifeHunt.h"

namespace RanLife
{
    // Field-thread-owned scheduler for the complete RanLife population.
    // A fixed table keeps allocation and iteration deterministic on the legacy
    // server. 500 entries is the product limit; frameBudget bounds work per
    // Field frame while round-robin scheduling prevents starvation.
    class HuntPopulation
    {
    public:
        enum { MAX_ACTORS = 500, DEFAULT_FRAME_BUDGET = 64, RECOVERY_DELAY = 5000 };

        HuntPopulation() : m_cursor(0), m_used(0), m_running(0), m_recovering(0) {}

        bool Start(HuntPort& port, UInt32 charID, UInt32 gaea, UInt32 radius, UInt32 now)
        {
            Slot* slot = Find(charID);
            bool acquired = false;
            if (!slot)
            {
                slot = Acquire(charID);
                if (!slot) return false;
                acquired = true;
            }
            if (slot->hunt.Running()) return false;
            bool started = false;
            if (slot->hunt.Bound())
            {
                if (!slot->recoveryPending) return false;
                started = slot->hunt.Restart(port, radius, now);
            }
            else started = slot->hunt.Start(port, charID, gaea, radius, now);
            if (!started)
            {
                if (acquired)
                {
                    slot->used = false; slot->charID = 0;
                    if (m_used) --m_used;
                }
                return false;
            }
            if (slot->recoveryPending)
            {
                slot->recoveryPending = false;
                if (m_recovering) --m_recovering;
            }
            slot->retryAt = 0;
            ++m_running;
            return true;
        }

        bool Stop(HuntPort& port, UInt32 charID)
        {
            Slot* slot = Find(charID);
            if (!slot || !slot->hunt.Bound()) return false;
            const bool wasRunning = slot->hunt.Running();
            if (slot->recoveryPending)
            {
                slot->recoveryPending = false;
                if (m_recovering) --m_recovering;
            }
            slot->retryAt = 0;
            const bool stopped = slot->hunt.Stop(port);
            if (wasRunning && !slot->hunt.Running() && m_running) --m_running;
            return stopped;
        }

        bool StopAll(HuntPort& port)
        {
            bool stopped = true;
            for (UInt32 i = 0; i < MAX_ACTORS; ++i)
            {
                if (!m_slots[i].used || !m_slots[i].hunt.Bound()) continue;
                const bool wasRunning = m_slots[i].hunt.Running();
                if (m_slots[i].recoveryPending)
                {
                    m_slots[i].recoveryPending = false;
                    if (m_recovering) --m_recovering;
                }
                m_slots[i].retryAt = 0;
                if (!m_slots[i].hunt.Stop(port)) stopped = false;
                if (wasRunning && !m_slots[i].hunt.Running() && m_running) --m_running;
            }
            return stopped;
        }

        void Forget(UInt32 charID)
        {
            Slot* slot = Find(charID);
            if (!slot) return;
            if (slot->hunt.Running() && m_running) --m_running;
            if (slot->recoveryPending && m_recovering) --m_recovering;
            slot->hunt.Forget();
            slot->used = false;
            slot->charID = 0;
            slot->recoveryPending = false;
            slot->retryAt = 0;
            if (m_used) --m_used;
        }

        void ForgetAll()
        {
            for (UInt32 i = 0; i < MAX_ACTORS; ++i)
            {
                if (!m_slots[i].used) continue;
                m_slots[i].hunt.Forget();
                m_slots[i].used = false;
                m_slots[i].charID = 0;
                m_slots[i].recoveryPending = false;
                m_slots[i].retryAt = 0;
            }
            m_cursor = m_used = m_running = m_recovering = 0;
        }

        void Frame(HuntPort& port, UInt32 now, UInt32 frameBudget = DEFAULT_FRAME_BUDGET)
        {
            if (!m_used || (!m_running && !m_recovering) || !frameBudget) return;
            UInt32 visited = 0, examined = 0;
            while (visited < frameBudget && examined < MAX_ACTORS)
            {
                const UInt32 index = m_cursor;
                m_cursor = (m_cursor + 1) % MAX_ACTORS;
                ++examined;
                Slot& slot = m_slots[index];
                if (!slot.used) continue;
                ++visited;
                if (slot.hunt.Running())
                {
                    slot.hunt.Frame(port, now);
                    if (!slot.hunt.Running())
                    {
                        if (m_running) --m_running;
                        if (!slot.recoveryPending)
                        { slot.recoveryPending = true; ++m_recovering; }
                        slot.retryAt = now + RECOVERY_DELAY;
                    }
                    continue;
                }
                if (!slot.recoveryPending || !slot.hunt.Bound() ||
                    now - slot.retryAt >= 0x80000000U) continue;
                if (slot.hunt.Restart(port, slot.hunt.Radius(), now))
                {
                    slot.recoveryPending = false;
                    slot.retryAt = 0;
                    if (m_recovering) --m_recovering;
                    ++m_running;
                }
                else slot.retryAt = now + RECOVERY_DELAY;
            }
        }

        bool IsBinding(const Key& actor, UInt32 gaea) const
        {
            const Slot* slot = FindConst(actor.id);
            return slot && slot->hunt.Actor() == actor && slot->hunt.GaeaID() == gaea;
        }

        Hunt* Get(UInt32 charID)
        {
            Slot* slot = Find(charID);
            return slot ? &slot->hunt : 0;
        }
        const Hunt* Get(UInt32 charID) const
        {
            const Slot* slot = FindConst(charID);
            return slot ? &slot->hunt : 0;
        }
        UInt32 RegisteredCount() const { return m_used; }
        UInt32 RunningCount() const { return m_running; }
        UInt32 RecoveringCount() const { return m_recovering; }
        UInt32 Capacity() const { return MAX_ACTORS; }

        const Hunt* At(UInt32 index, UInt32& charID) const
        {
            if (index >= MAX_ACTORS || !m_slots[index].used)
            { charID = 0; return 0; }
            charID = m_slots[index].charID;
            return &m_slots[index].hunt;
        }

    private:
        HuntPopulation(const HuntPopulation&);
        HuntPopulation& operator=(const HuntPopulation&);

        struct Slot
        {
            bool used;
            bool recoveryPending;
            UInt32 charID;
            UInt32 retryAt;
            Hunt hunt;
            Slot() : used(false), recoveryPending(false), charID(0), retryAt(0) {}
        };

        Slot* Find(UInt32 charID)
        {
            if (!charID) return 0;
            for (UInt32 i = 0; i < MAX_ACTORS; ++i)
                if (m_slots[i].used && m_slots[i].charID == charID) return &m_slots[i];
            return 0;
        }
        const Slot* FindConst(UInt32 charID) const
        {
            if (!charID) return 0;
            for (UInt32 i = 0; i < MAX_ACTORS; ++i)
                if (m_slots[i].used && m_slots[i].charID == charID) return &m_slots[i];
            return 0;
        }
        Slot* Acquire(UInt32 charID)
        {
            if (!charID || m_used >= MAX_ACTORS) return 0;
            for (UInt32 i = 0; i < MAX_ACTORS; ++i)
            {
                if (m_slots[i].used) continue;
                m_slots[i].used = true;
                m_slots[i].recoveryPending = false;
                m_slots[i].charID = charID;
                m_slots[i].retryAt = 0;
                ++m_used;
                return &m_slots[i];
            }
            return 0;
        }

        Slot m_slots[MAX_ACTORS];
        UInt32 m_cursor, m_used, m_running, m_recovering;
    };
}
