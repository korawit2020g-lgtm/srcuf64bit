#ifndef RANLIFE_GM_CONTROL_POLICY_H
#define RANLIFE_GM_CONTROL_POLICY_H

namespace RanLifeGm
{
    enum Action
    {
        ACTION_PARTY = 1001,
        ACTION_GUILD_CREATE = 1002,
        ACTION_EVENT_PVP = 1003,
        ACTION_EVENT_OBJECTIVE = 1004,
        ACTION_EVENT_STOP = 1005,
        ACTION_EVENT_STATUS = 1006,
        ACTION_GUILD_STATUS = 1007,
        ACTION_EVENT_PLAN = 1008,
        ACTION_EVENT_ORDER = 1009,
        ACTION_HUNT_PREFLIGHT = 1010 // private Agent-to-Field probe, never a client command
    };
    inline bool IsEvent(unsigned long action)
    { return (action >= ACTION_EVENT_PVP && action <= ACTION_EVENT_STATUS) ||
        action == ACTION_EVENT_PLAN || action == ACTION_EVENT_ORDER; }
    inline bool IsControl(unsigned long action)
    { return action >= ACTION_PARTY && action <= ACTION_EVENT_ORDER; }
    inline unsigned long MessageChunk(const char* text, unsigned long available, unsigned long limit)
    {
        if (!text || !available || !limit) return 0;
        if (available <= limit) return available;
        unsigned long split=limit;
        while (split && text[split]!=' ') --split;
        return split ? split : limit;
    }
    inline bool ValidMap(unsigned long map)
    { return (map & 65535UL) < 65535UL && (map >> 16) < 65535UL; }
    enum { EVENT_AI_FIRST = 20050, EVENT_AI_COUNT = 450, EVENT_MAX_LEVEL = 150,
        EVENT_GUILD_MIN = 8, EVENT_GUILD_DEFAULT = 16, EVENT_GUILD_MAX = 16, EVENT_GUILD_SKILL = 147 };
    inline unsigned long EventRole(unsigned long option) { return option & 7UL; }
    inline unsigned long EventSchool(unsigned long option) { return (option >> 3) & 3UL; }
    inline unsigned long EventLevel(unsigned long option) { return (option >> 5) & 255UL; }
    inline unsigned long EventSkillTier(unsigned long option) { return (option >> 13) & 255UL; }
    inline unsigned long EventTarget(unsigned long option) { return (option >> 21) & 3UL; }
    inline unsigned long EventGuildLeader(unsigned long option)
    {
        const unsigned long ordinal = option >> 23;
        return ordinal && ordinal <= EVENT_AI_COUNT ? EVENT_AI_FIRST + ordinal - 1 : 0;
    }
    inline unsigned long EventGuildOption(unsigned long leader)
    {
        return leader >= EVENT_AI_FIRST && leader < EVENT_AI_FIRST + EVENT_AI_COUNT ?
            (leader - EVENT_AI_FIRST + 1) << 23 : 0;
    }
    inline unsigned long EventProfile(unsigned long level,unsigned long skill,unsigned long school,
                                      unsigned long role,unsigned long target)
    { return role | (school << 3) | (level << 5) | (skill << 13) | (target << 21); }
    inline bool MatchesEventProfile(unsigned long option,unsigned long level,unsigned long school)
    {
        return school < 3 && (!EventSchool(option) || school + 1 == EventSchool(option)) &&
            (!EventLevel(option) || level == EventLevel(option));
    }
    inline bool ValidEventProfile(unsigned long option)
    {
        return (!(option >> 23) || (EventGuildLeader(option) && EventSkillTier(option) &&
            EventSkillTier(option) <= EVENT_GUILD_SKILL)) && EventRole(option) >= 1 && EventRole(option) <= 4 &&
            EventLevel(option) <= EVENT_MAX_LEVEL && EventSkillTier(option) <= EVENT_MAX_LEVEL;
    }
    inline bool Valid(unsigned long action, unsigned long argument,
                      unsigned long count, unsigned long option)
    {
        if (action == ACTION_GUILD_CREATE || action == ACTION_GUILD_STATUS)
            return argument >= 20050 && argument <= 20499 && !count && !option;
        if (!ValidMap(argument)) return false;
        if (action == ACTION_PARTY)
            return count >= 2 && count <= 450 && option >= 2 && option <= 8 && count >= option;
        if (action == ACTION_EVENT_PVP)
            return count >= 1 && count <= 450 && !option;
        if (action == ACTION_EVENT_OBJECTIVE)
            return count >= 1 && count <= 450 && option <= 2;
        if (action == ACTION_EVENT_PLAN)
            return ValidEventProfile(option) && (EventGuildLeader(option) ?
                (count >= EVENT_GUILD_MIN && count <= EVENT_GUILD_MAX) :
                (count >= 1 && count <= EVENT_AI_COUNT));
        if (action == ACTION_EVENT_ORDER)
            return !count && !EventLevel(option) && ValidEventProfile(option);
        if (action == ACTION_EVENT_STOP || action == ACTION_EVENT_STATUS)
            return !count && !option;
        return false;
    }
}
#endif
