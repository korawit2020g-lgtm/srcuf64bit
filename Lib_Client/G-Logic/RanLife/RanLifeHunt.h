#pragma once
#include "RanLifePilot.h"

namespace RanLife
{
    struct MobKey
    {
        UInt32 id, generation;
        MobKey(UInt32 i = 0, UInt32 g = 0) : id(i), generation(g) {}
        bool Valid() const { return generation != 0; } // Mob ID zero is valid.
        bool operator==(const MobKey& other) const
        { return id == other.id && generation == other.generation; }
    };
    struct HuntActor
    {
        UInt32 map, healthPercent;
        Point position;
        bool allowed, alive, pathActive, attacking, busy, supporting;
        HuntActor() : map(0), healthPercent(0), allowed(false), alive(false),
                      pathActive(false), attacking(false), busy(false), supporting(false) {}
        bool Safe(UInt32 minimumHealth = 30) const
        { return allowed && alive && healthPercent >= minimumHealth && healthPercent <= 100 && position.IsValid(); }
    };
    struct HuntMob
    {
        MobKey key;
        Point position;
        UInt32 hp;
        bool alive, eligible, visible, inRange;
        HuntMob() : hp(0), alive(false), eligible(false), visible(false), inRange(false) {}
    };
    class HuntPort
    {
    public:
        virtual ~HuntPort() {}
        virtual bool ReadActor(const Key&, UInt32 gaea, HuntActor&) = 0;
        virtual bool FindMob(const Key&, UInt32 gaea, UInt32 map, const Point& home, UInt32 radius, HuntMob&) = 0;
        virtual bool ReadMob(const Key&, UInt32 gaea, UInt32 map, const MobKey&, HuntMob&) = 0;
        virtual bool Move(const Key&, UInt32 gaea, UInt32 map, const HuntMob&, bool run) = 0;
        virtual bool Attack(const Key&, UInt32 gaea, UInt32 map, const MobKey&) = 0;
        virtual bool Cancel(const Key&, UInt32 gaea) = 0; // Cancels path AND unapplied hits synchronously.
    };

    // M1B: one opt-in actor using its authoritative weapon/skill range.
    class Hunt
    {
    public:
        Hunt() : m_epoch(0), m_gaea(0), m_map(0), m_radius(150), m_poll(0), m_search(0),
            m_progressAt(0), m_engagedAt(0), m_hpAt(0), m_lastHP(0), m_pathAt(0),
            m_busyAt(0), m_pauseUntil(0), m_attackDeniedAt(0), m_decisions(0), m_running(false), m_polled(false), m_searched(false),
            m_moving(false), m_busy(false), m_damageArmed(false), m_status("off"), m_swings(0), m_defeats(0) {}
        const Key& Actor() const { return m_actor; }
        UInt32 GaeaID() const { return m_gaea; }
        UInt32 Map() const { return m_map; }
        UInt32 Radius() const { return m_radius; }
        const Point& Home() const { return m_home; }
        const MobKey& Target() const { return m_target; }
        bool Bound() const { return m_actor.IsValid(); }
        bool Running() const { return m_running; }
        const char* Status() const { return m_status; }
        Personality PersonalityType() const { return PersonalityFor(m_actor.id); }
        UInt32 Swings() const { return m_swings; }
        UInt32 ObservedDefeats() const { return m_defeats; }
        bool AllowsHit(const HuntActor& actor, const HuntMob& mob) const
        {
            const float leash = float(m_radius*m_radius);
            return Bound() && Running() && m_target.Valid() && mob.key == m_target &&
                actor.Safe(MinimumHealth()) && !actor.busy && actor.map == m_map &&
                actor.position.DistanceSquared(m_home) <= leash && mob.position.IsValid() &&
                mob.alive && mob.hp > 0 && mob.eligible && mob.visible && mob.inRange &&
                mob.position.DistanceSquared(m_home) <= leash;
        }

        bool Start(HuntPort& port, UInt32 charID, UInt32 gaea, UInt32 radius, UInt32 now)
        {
            if (Bound() || !charID || radius < 50 || radius > 300 || m_epoch == 0xFFFFFFFFU) return false;
            m_actor = Key(charID, ++m_epoch); m_gaea = gaea;
            HuntActor view;
            if (!port.ReadActor(m_actor, gaea, view) || !view.Safe(MinimumHealth()) ||
                view.pathActive || view.attacking || view.busy)
            { m_actor = Key(); m_status = "start-denied"; return false; }
            m_home = view.position; m_map = view.map; m_radius = radius;
            m_poll = now; m_search = now; m_pauseUntil = now; m_decisions = charID;
            m_running = true; m_polled = m_searched = m_moving = m_busy = m_damageArmed = false;
            m_target = MobKey(); m_swings = m_defeats = 0;
            m_progressAt = m_engagedAt = m_hpAt = m_pathAt = now;
            m_attackDeniedAt = 0;
            m_status = "searching";
            return true;
        }
        bool Restart(HuntPort& port, UInt32 radius, UInt32 now)
        {
            if (!Bound() || Running() || radius < 50 || radius > 300) return false;
            if (!port.Cancel(m_actor, m_gaea)) return false;
            HuntActor view;
            if (!port.ReadActor(m_actor, m_gaea, view) || !view.Safe(MinimumHealth()) ||
                view.pathActive || view.attacking || view.busy) return false;
            m_home = view.position; m_map = view.map; m_radius = radius;
            m_poll = now; m_search = now; m_pauseUntil = now;
            m_progressAt = m_engagedAt = m_hpAt = m_pathAt = m_busyAt = now;
            m_attackDeniedAt = 0;
            m_running = true; m_polled = m_searched = m_moving = m_busy = m_damageArmed = false;
            m_target = MobKey(); m_status = "searching";
            return true;
        }
        bool Stop(HuntPort& port)
        {
            if (!Bound()) return true;
            m_running = false;
            if (!port.Cancel(m_actor, m_gaea)) { m_status = "stop-not-confirmed"; return false; }
            m_actor = Key(); m_target = MobKey(); m_moving = m_damageArmed = false; m_status = "off";
            return true;
        }
        void Forget() // Owner only, before actor removal/ID reuse.
        { m_actor = Key(); m_target = MobKey(); m_running = m_moving = m_damageArmed = false; m_status = "detached"; }

        void Frame(HuntPort& port, UInt32 now)
        {
            if (!Running() || !Bound()) return;
            if (now - m_poll >= 0x80000000U) { Abort(port, "clock-regressed"); return; }
            if (m_polled && now - m_poll < 250) return;
            m_polled = true; m_poll = now;
            HuntActor actor;
            if (!port.ReadActor(m_actor, m_gaea, actor) ||
                !actor.Safe(actor.busy && actor.supporting ? 0U : MinimumHealth()) || actor.map != m_map ||
                actor.position.DistanceSquared(m_home) > float(m_radius*m_radius))
            { Abort(port, "actor-map-health-or-leash"); return; }
            if (actor.busy)
            {
                if (!m_busy) { m_busy = true; m_busyAt = now; }
                if (now - m_busyAt >= 10000) Abort(port, "actor-busy-timeout");
                return; // Shock animation is not permission to issue another swing.
            }
            m_busy = false;
            HuntMob mob;
            if (m_target.Valid())
            {
                const bool found = port.ReadMob(m_actor, m_gaea, m_map, m_target, mob);
                if (!found || !(mob.key == m_target) || !mob.position.IsValid() || !mob.alive || !mob.hp ||
                    !mob.eligible || !mob.visible || mob.position.DistanceSquared(m_home) > float(m_radius*m_radius))
                {
                    const bool defeated = found && mob.key == m_target && !mob.alive && mob.hp == 0;
                    if (defeated)
                    {
                        ++m_defeats;
                        // The next local search follows the actor instead of returning to one
                        // permanent farming point. This produces gradual, bounded map roaming.
                        m_home = actor.position;
                        m_pauseUntil = now + PauseDelay();
                    }
                    if (!ClearTarget(port)) return;
                    m_status = defeated ? "pausing" : "searching";
                    m_search = now; m_searched = defeated ? false : true;
                    return;
                }
                if (now - m_engagedAt >= 60000) { Abort(port, "target-timeout"); return; }
                // Travel is bounded separately: do not spend the damage window while out of range.
                // Re-entry arms a fresh window only after the next accepted attack.
                if (!mob.inRange) m_damageArmed = false;
                // The incarnation key already distinguishes a respawn/reused slot. A live mob may
                // legitimately regenerate or be healed, so accept the new baseline without treating
                // it as damage progress; the existing 15-second guard still stops ineffective combat.
                if (mob.hp != m_lastHP)
                {
                    if (m_damageArmed && mob.hp < m_lastHP) m_hpAt = now;
                    m_lastHP = mob.hp;
                }
                if (m_damageArmed && now - m_hpAt >= 15000) { Abort(port, "no-damage-progress"); return; }
            }
            else
            {
                if (actor.attacking || actor.pathActive) { Abort(port, "unowned-action"); return; }
                if (m_pauseUntil && !TickReady(now, m_pauseUntil))
                { m_status = "pausing"; return; }
                m_pauseUntil = 0;
                if (m_searched && now - m_search < SearchDelay()) return;
                m_searched = true; m_search = now;
                ++m_decisions;
                if (!port.FindMob(m_actor, m_gaea, m_map, m_home, m_radius, mob))
                { m_status = "searching"; return; }
                if (!mob.key.Valid() || !mob.alive || !mob.hp || !mob.eligible || !mob.visible ||
                    !mob.position.IsValid() || mob.position.DistanceSquared(m_home) > float(m_radius*m_radius))
                { Abort(port, "invalid-candidate"); return; }
                m_target = mob.key; m_lastHP = mob.hp; m_engagedAt = now;
                m_attackDeniedAt = 0; m_damageArmed = false;
            }
            if (actor.attacking) { m_status = "attacking"; return; }
            if (mob.inRange)
            {
                if (m_moving || actor.pathActive)
                {
                    if (!port.Cancel(m_actor, m_gaea)) { Abort(port, "cancel-path-failed"); return; }
                    m_moving = false;
                }
                if (!port.Attack(m_actor, m_gaea, m_map, m_target))
                {
                    // The native attack boundary may have accepted a party
                    // support cast instead. Re-read the exact actor before
                    // treating FALSE as denial; an old retry timer must not
                    // cancel that accepted cast or count it as a mob swing.
                    HuntActor current;
                    if (port.ReadActor(m_actor,m_gaea,current) &&
                        current.Safe(current.busy && current.supporting ? 0U : MinimumHealth()) &&
                        current.map==m_map && current.position.DistanceSquared(m_home)<=float(m_radius*m_radius) &&
                        current.busy)
                    {
                        m_attackDeniedAt=0;
                        if (!m_busy) { m_busy=true; m_busyAt=now; }
                        m_status="supporting";
                        return;
                    }
                    // A normal attack/skill can be rejected for one frame while
                    // an animation, resource or server cooldown finishes.  Do
                    // not tear down the whole brain for that transient result.
                    if (!m_attackDeniedAt) m_attackDeniedAt = now;
                    if (now - m_attackDeniedAt >= 5000)
                    {
                        if (!ClearTarget(port)) return;
                        m_search = now; m_searched = true; m_status = "searching";
                    }
                    else m_status = "attack-wait";
                    return;
                }
                m_attackDeniedAt = 0;
                if (!m_damageArmed) { m_damageArmed = true; m_hpAt = now; }
                ++m_swings; m_status = "attacking";
                return; // Accepted animation is NOT a successful damage/kill ACK.
            }
            if (m_moving)
            {
                if (actor.position.DistanceSquared(m_progress) >= 0.25f)
                { m_progress = actor.position; m_progressAt = now; }
                else if (now - m_progressAt >= 3000) { Abort(port, "stuck"); return; }
                if (now - m_pathAt >= 45000) { Abort(port, "chase-timeout"); return; }
                if (actor.pathActive) return;
                if (!port.Cancel(m_actor, m_gaea)) { Abort(port, "cancel-path-failed"); return; }
            }
            else m_pathAt = now;
            const float travel = mob.position.DistanceSquared(actor.position);
            UInt32 runChance = 65;
            if (PersonalityType() == PERSONALITY_AGGRESSIVE ||
                PersonalityType() == PERSONALITY_COMPETITIVE) runChance = 90;
            else if (PersonalityType() == PERSONALITY_CAUTIOUS) runChance = 45;
            else if (PersonalityType() == PERSONALITY_EXPLORER) runChance = 75;
            const bool run = travel > 1225.0f ||
                (Variation(m_target.id ^ m_target.generation, 100) < runChance);
            if (!port.Move(m_actor, m_gaea, m_map, mob, run)) { Abort(port, "navmesh-denied"); return; }
            m_moving = true; m_progress = actor.position; m_progressAt = now; m_status = "chasing";
        }
    private:
        Hunt(const Hunt&);
        Hunt& operator=(const Hunt&);
        bool ClearTarget(HuntPort& port)
        {
            if (!port.Cancel(m_actor, m_gaea)) { Abort(port, "cancel-not-confirmed"); return false; }
            m_target = MobKey(); m_attackDeniedAt = 0; m_moving = m_damageArmed = false;
            return true;
        }
        void Abort(HuntPort& port, const char* reason)
        {
            m_running = false;
            if (!port.Cancel(m_actor, m_gaea)) m_status = "stop-not-confirmed";
            else { m_moving = m_damageArmed = false; m_target = MobKey(); m_status = reason; }
            // Binding retained until explicit stop or lifecycle detach.
        }
        static bool TickReady(UInt32 now, UInt32 deadline)
        { return now - deadline < 0x80000000U; }
        UInt32 Variation(UInt32 salt, UInt32 span) const
        {
            UInt32 value = m_actor.id ^ (m_actor.generation * 0x9E3779B9U) ^
                (m_decisions * 0x85EBCA6BU) ^ salt;
            value ^= value >> 16; value *= 0x7FEB352DU;
            value ^= value >> 15; value *= 0x846CA68BU; value ^= value >> 16;
            return span ? value % span : 0;
        }
        UInt32 MinimumHealth() const
        { return PersonalityMinimumHealth(PersonalityType()); }
        UInt32 PauseDelay() const
        {
            UInt32 base = 250, span = 651;
            if (PersonalityType() == PERSONALITY_AGGRESSIVE) { base = 100; span = 301; }
            else if (PersonalityType() == PERSONALITY_CAUTIOUS) { base = 650; span = 1001; }
            else if (PersonalityType() == PERSONALITY_EXPLORER) { base = 350; span = 1301; }
            else if (PersonalityType() == PERSONALITY_COMPETITIVE) { base = 75; span = 226; }
            return base + Variation(m_defeats, span);
        }
        UInt32 SearchDelay() const
        {
            UInt32 base = 1000, span = 1001;
            if (PersonalityType() == PERSONALITY_AGGRESSIVE) { base = 500; span = 601; }
            else if (PersonalityType() == PERSONALITY_CAUTIOUS) { base = 1400; span = 1201; }
            else if (PersonalityType() == PERSONALITY_EXPLORER) { base = 700; span = 1601; }
            else if (PersonalityType() == PERSONALITY_COMPETITIVE) { base = 350; span = 451; }
            return base + Variation(0x51EA5EEDU, span);
        }
        Key m_actor;
        MobKey m_target;
        UInt32 m_epoch, m_gaea, m_map, m_radius, m_poll, m_search, m_progressAt;
        UInt32 m_engagedAt, m_hpAt, m_lastHP, m_pathAt, m_busyAt, m_pauseUntil, m_attackDeniedAt, m_decisions;
        Point m_home, m_progress;
        bool m_running, m_polled, m_searched, m_moving, m_busy, m_damageArmed;
        const char* m_status;
        UInt32 m_swings, m_defeats;
    };
}
