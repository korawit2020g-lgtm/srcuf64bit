#pragma once
#include "RanLife.h"

namespace RanLife
{
    struct Point
    {
        float x, y, z;
        Point(float px = 0, float py = 0, float pz = 0) : x(px), y(py), z(pz) {}
        bool IsValid() const
        { return x > -10000000 && x < 10000000 && y > -10000000 &&
                 y < 10000000 && z > -10000000 && z < 10000000; }
        float DistanceSquared(const Point& p) const
        { const float dx = x-p.x, dy = y-p.y, dz = z-p.z; return dx*dx+dy*dy+dz*dz; }
    };
    struct PilotView
    {
        UInt32 map, healthPercent;
        Point position;
        bool serverAI, ready, alive, movable, pathActive;
        PilotView() : map(0), healthPercent(0), serverAI(false), ready(false),
                      alive(false), movable(false), pathActive(false) {}
        bool Safe() const
        { return serverAI && ready && alive && movable && healthPercent > 0 &&
                 healthPercent <= 100 && position.IsValid(); }
    };
    class PilotPort
    {
    public:
        virtual ~PilotPort() {}
        virtual bool Read(const Key& actor, UInt32 gaea, PilotView& view) = 0;
        virtual bool BeginMove(const Key& actor, UInt32 gaea, UInt32 map, const Point& target) = 0;
        // true only after movement is synchronously stopped (not merely queued).
        virtual bool StopMove(const Key& actor, UInt32 gaea, UInt32 map) = 0;
    };

    // One opt-in actor, one map, two fixed markers. No spawning or persistence.
    // Generic port permits testing this exact pilot without a live Field/DB.
    class Pilot
    {
    public:
        Pilot() : m_epoch(0), m_gaea(0), m_map(0), m_revision(0), m_poll(0),
                  m_progressAt(0), m_running(false), m_polled(false), m_moving(false),
                  m_status("off") {}
        const Key& Actor() const { return m_actor; }
        UInt32 GaeaID() const { return m_gaea; }
        bool Bound() const { return m_actor.IsValid(); }
        bool Running() const { return m_running; }
        const char* Status() const { return m_status; }
        Mode BrainMode() const { return m_brain.GetMode(); }
        Reason BrainReason() const { return m_brain.GetReason(); }
        UInt32 Sequence() const { return m_brain.HasPending() ? m_brain.GetPending().sequence : 0; }

        bool Start(PilotPort& port, UInt32 charID, UInt32 gaea, const Point& farm, UInt32 now)
        {
            if (Bound() || !charID || m_epoch == 0xFFFFFFFFU || !farm.IsValid()) return false;
            m_actor = Key(charID, ++m_epoch);
            m_gaea = gaea;
            PilotView view;
            if (!port.Read(m_actor, m_gaea, view) || !view.Safe() || view.pathActive ||
                view.position.DistanceSquared(farm) < 400 ||
                view.position.DistanceSquared(farm) > 250000)
            { m_actor = Key(); m_status = "invalid-actor-or-markers"; return false; }
            Profile profile;
            profile.routePilot = true;
            profile.farmMap = profile.townMap = view.map;
            profile.actionTimeoutMs = 30000;
            profile.decisionIntervalMs = 1000;
            if (!m_brain.Configure(profile) || !m_brain.Start(m_actor, now))
            { m_actor = Key(); m_status = "brain-start-denied"; return false; }
            m_home = view.position; m_farm = farm; m_map = view.map;
            m_revision = 0; m_running = true; m_polled = false; m_moving = false;
            m_status = "running";
            return true;
        }

        bool Stop(PilotPort& port, UInt32 now)
        {
            if (!Bound()) return true;
            m_running = false;
            m_brain.Stop();
            if (m_moving && !port.StopMove(m_actor, m_gaea, m_map))
            { m_status = "stop-not-confirmed"; return false; }
            CancelReconciled(now);
            m_actor = Key(); m_status = "off";
            return true;
        }

        // Lifecycle owner only: called BEFORE actor removal/ID reuse or after
        // Stop during Field cleanup. The old actor can no longer execute work.
        void Forget(UInt32 now)
        {
            m_running = false; m_brain.Stop(); CancelReconciled(now);
            m_actor = Key(); m_status = "detached";
        }

        void Frame(PilotPort& port, UInt32 now)
        {
            if (!Bound() || !m_running) return;
            if (m_polled && now - m_poll < 250) return;
            m_polled = true; m_poll = now;
            PilotView view;
            if (!port.Read(m_actor, m_gaea, view) || !view.Safe() || view.map != m_map)
            { Abort(port, now, "actor-or-map-invalidated"); return; }
            ++m_revision;
            if (m_moving)
            {
                if (!view.pathActive && view.position.DistanceSquared(m_destination) <= 25)
                {
                    Result result = PendingResult(SUCCEEDED);
                    result.worldRevision = m_revision;
                    if (!m_brain.Resolve(result, now))
                    { Abort(port, now, "arrival-result-rejected"); return; }
                    m_moving = false;
                }
                else
                {
                    if (!view.pathActive)
                    { Abort(port, now, "path-interrupted"); return; }
                    if (view.position.DistanceSquared(m_progress) >= 0.25f)
                    { m_progress = view.position; m_progressAt = now; }
                    else if (now - m_progressAt >= 3000)
                    { Abort(port, now, "stuck"); return; }
                }
            }
            Snapshot snapshot;
            snapshot.actor = m_actor; snapshot.revision = m_revision;
            snapshot.observedAt = now; snapshot.valid = true; snapshot.mapId = m_map;
            snapshot.healthPercent = view.healthPercent;
            snapshot.atTown = view.position.DistanceSquared(m_home) <= 25;
            snapshot.atFarm = view.position.DistanceSquared(m_farm) <= 25;
            // Inventory/merchant/combat facts stay at their real unavailable defaults.
            Action action;
            if (!m_brain.Tick(now, snapshot, action))
            {
                if (m_brain.GetMode() == BLOCKED) Abort(port, now, "brain-blocked");
                return;
            }
            if (action.type != TRAVEL_TO_FARM && action.type != TRAVEL_TO_TOWN)
            { Abort(port, now, "unsupported-action"); return; }
            m_destination = action.type == TRAVEL_TO_FARM ? m_farm : m_home;
            if (!port.BeginMove(m_actor, m_gaea, m_map, m_destination))
            {
                // No new path for this proposal may remain running on failure.
                m_brain.Resolve(PendingResult(FAILED_NO_EFFECT), now);
                if (m_brain.GetMode() == BLOCKED) m_running = false;
                m_status = "navmesh-denied";
                return;
            }
            m_moving = true; m_progress = view.position; m_progressAt = now;
            m_status = "walking";
        }
    private:
        Pilot(const Pilot&);
        Pilot& operator=(const Pilot&);
        Result PendingResult(Outcome outcome) const
        {
            Result r; r.actor = m_actor; r.sequence = m_brain.GetPending().sequence;
            r.outcome = outcome; r.worldRevision = m_revision;
            return r;
        }
        void CancelReconciled(UInt32 now)
        {
            if (m_brain.HasPending())
            {
                ++m_revision;
                m_brain.Resolve(PendingResult(CANCELLED_MOVEMENT), now);
            }
            m_moving = false;
        }
        void Abort(PilotPort& port, UInt32 now, const char* status)
        {
            if (m_brain.HasPending()) m_brain.Resolve(PendingResult(UNKNOWN_RESULT), now);
            if (!m_moving || port.StopMove(m_actor, m_gaea, m_map)) CancelReconciled(now);
            m_running = false; m_status = status;
        }
        Controller m_brain;
        Key m_actor;
        UInt32 m_epoch, m_gaea, m_map, m_revision, m_poll, m_progressAt;
        Point m_home, m_farm, m_destination, m_progress;
        bool m_running, m_polled, m_moving;
        const char* m_status;
    };

    inline bool ParseAdminID(const char* text, UInt32& value)
    {
        if (!text || !*text) return false;
        UInt32 result = 0;
        for (; *text; ++text)
        {
            if (*text < '0' || *text > '9') return false;
            const UInt32 digit = UInt32(*text - '0');
            if (result > (0xFFFFFFFFU - digit) / 10) return false;
            result = result * 10 + digit;
        }
        if (!result) return false;
        value = result;
        return true;
    }
}
