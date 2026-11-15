#pragma once

// Fail closed. This check is a point-in-time probe, not a reservation: the
// Field must revalidate during actual admission after the Agent commits SQL.
namespace RanLifeHuntPreflight
{
    enum Result { ALLOWED=0, INVALID_REQUEST, FIELD_STOPPING,
        MAP_UNAVAILABLE_OR_DISALLOWED, NO_LIVE_REACHABLE_POSITION };

    template<class FieldProbe>
    Result Evaluate(FieldProbe& field, unsigned operation, bool validAdmin,
        unsigned map, unsigned count, unsigned radius, unsigned first)
    {
        if (!operation || !validAdmin || first || !count || count>450U ||
            radius<50U || radius>300U || !field.ValidMap(map))
            return INVALID_REQUEST;
        if (field.Stopping()) return FIELD_STOPPING;
        if (!field.EligibleMap(map)) return MAP_UNAVAILABLE_OR_DISALLOWED;
        if (!field.LiveSpawnPosition(map,radius,operation)) return NO_LIVE_REACHABLE_POSITION;
        return ALLOWED;
    }
}