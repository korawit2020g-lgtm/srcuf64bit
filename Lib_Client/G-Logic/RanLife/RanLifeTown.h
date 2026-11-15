#pragma once
#include "RanLifePilot.h"

namespace RanLife
{
    enum TownRole { TOWN_HUNTER = 0, TOWN_SHOP, TOWN_AFK };

    struct TownSettings
    {
        bool enabled;
        UInt32 firstIdentity, shops, afk, mapMain, mapSub, gate, spacing;
        UInt32 layout, plazaColumns, plazaRows, referenceSlot, perimeterMargin, centerInCell;
        int referenceX, referenceY, columnX, columnY, rowX, rowY;
        TownSettings() : enabled(false), firstIdentity(20000), shops(0), afk(0),
            mapMain(22), mapSub(0), gate(0xFFFFFFFFU), spacing(20),
            layout(0), plazaColumns(10), plazaRows(10), referenceSlot(45),
            perimeterMargin(2), centerInCell(1), referenceX(31), referenceY(16),
            columnX(-1), columnY(0), rowX(0), rowY(1) {}
        UInt32 Count() const { return shops + afk; }
        bool Valid() const
        {
            return firstIdentity >= 20000 && firstIdentity <= 20499 &&
                shops <= 500 && afk <= 500 && Count() <= 500 &&
                Count() <= 20500 - firstIdentity && (!enabled || Count() > 0) &&
                mapMain < 65535 && mapSub < 65535 && spacing >= 10 && spacing <= 100 &&
                layout <= 1 && (!layout || ValidPlaza());
        }
        bool ValidPlaza() const
        {
            return plazaColumns >= 2 && plazaColumns <= 20 && plazaRows >= 2 && plazaRows <= 20 &&
                Count() <= plazaColumns*plazaRows && referenceSlot >= 1 &&
                referenceSlot <= plazaColumns*plazaRows && perimeterMargin >= 1 &&
                perimeterMargin <= 20 && perimeterMargin*2+1 < plazaColumns &&
                perimeterMargin*2+1 < plazaRows && centerInCell <= 1 &&
                referenceX >= -100000 && referenceX <= 100000 &&
                referenceY >= -100000 && referenceY <= 100000 &&
                columnX >= -32 && columnX <= 32 && columnY >= -32 && columnY <= 32 &&
                rowX >= -32 && rowX <= 32 && rowY >= -32 && rowY <= 32 &&
                columnX*rowY-columnY*rowX != 0;
        }
        TownRole Role(UInt32 user, UInt32 character) const
        {
            if (!enabled || !Valid() || user != character || user < firstIdentity ||
                user - firstIdentity >= Count()) return TOWN_HUNTER;
            return user - firstIdentity < shops ? TOWN_SHOP : TOWN_AFK;
        }
        UInt32 SpawnAttempts(UInt32 ordinal) const
        {
            if (ordinal >= Count()) return 0;
            if (!layout) return 82;
            return plazaColumns*plazaRows;
        }
        UInt32 PlazaSlot(UInt32 ordinal, UInt32 attempt) const
        {
            if (!ValidPlaza() || ordinal >= shops || attempt >= plazaColumns*plazaRows) return 0;
            const UInt32 roleCount = shops;
            const UInt32 roleOrdinal = ordinal;
            UInt32 sampleColumns=1;
            while (sampleColumns*sampleColumns < roleCount) ++sampleColumns;
            if (sampleColumns > plazaColumns) sampleColumns=plazaColumns;
            const UInt32 minimumColumns=(roleCount+plazaRows-1)/plazaRows;
            if (sampleColumns < minimumColumns) sampleColumns=minimumColumns;
            const UInt32 sampleRows=(roleCount+sampleColumns-1)/sampleColumns;
            UInt32 column=(roleOrdinal%sampleColumns)*plazaColumns/sampleColumns;
            UInt32 row=(roleOrdinal/sampleColumns)*plazaRows/sampleRows;
            return (row*plazaColumns+column+attempt)%(plazaColumns*plazaRows)+1;
        }
        Point PlazaMapPoint(UInt32 ordinal, UInt32 attempt) const
        {
            if (!ValidPlaza() || ordinal >= Count() || attempt >= SpawnAttempts(ordinal))
                return Point(1.0e20f,0,0);
            float column=0, row=0;
            if (ordinal < shops)
            {
                const UInt32 slot=PlazaSlot(ordinal,attempt)-1;
                column=float(slot%plazaColumns);
                row=float(slot/plazaColumns);
            }
            else
            {
                // Deterministic jitter prevents AFK actors from forming rows
                // while preserving the same layout across server restarts.
                const UInt32 roleOrdinal=ordinal-shops;
                const UInt32 seed=StableMix((roleOrdinal+1)*0x9E3779B9U ^
                    (attempt+1)*0x85EBCA6BU);
                const UInt32 second=StableMix(seed^0xC2B2AE35U);
                const float spanX=float(plazaColumns-1-perimeterMargin*2);
                const float spanY=float(plazaRows-1-perimeterMargin*2);
                column=float(perimeterMargin)+float(seed&0xFFFFU)/65535.0f*spanX;
                row=float(perimeterMargin)+float(second&0xFFFFU)/65535.0f*spanY;
            }
            const float dx=column-float((referenceSlot-1)%plazaColumns);
            const float dy=row-float((referenceSlot-1)/plazaColumns);
            const float center=centerInCell ? 0.5f : 0.0f;
            return Point(float(referenceX)+dx*float(columnX)+dy*float(rowX)+center,0,
                float(referenceY)+dx*float(columnY)+dy*float(rowY)+center);
        }
        Point Candidate(const Point& anchor, UInt32 ordinal, UInt32 attempt) const
        {
            const UInt32 columns = Count() < 10 ? Count() : 10;
            if (!columns || ordinal >= Count() || attempt > 81) return Point(1.0e20f,0,0);
            const UInt32 rows = (Count() + columns - 1) / columns;
            float x = (float(ordinal % columns) - float(columns - 1) * 0.5f) * float(spacing);
            float z = (float(ordinal / columns) - float(rows - 1) * 0.5f) * float(spacing);
            if (attempt)
            {
                x += float(int((attempt - 1) % 9) - 4) * float(spacing);
                z += float(int((attempt - 1) / 9) - 4) * float(spacing);
            }
            return Point(anchor.x + x, anchor.y, anchor.z + z);
        }
    };

    inline bool ParseTownNumber(const char* text, UInt32 minimum, UInt32 maximum, UInt32& value)
    {
        if (!text || !*text || minimum > maximum) return false;
        UInt32 result = 0;
        for (const char* p = text; *p; ++p)
        {
            if (*p < '0' || *p > '9') return false;
            const UInt32 digit = UInt32(*p - '0');
            if (digit > maximum || result > (maximum - digit) / 10) return false;
            result = result * 10 + digit;
        }
        if (result < minimum) return false;
        value = result;
        return true;
    }
    inline bool ParseTownSigned(const char* text, int minimum, int maximum, int& value)
    {
        if (!text || !*text || minimum < -1000000 || maximum > 1000000 || minimum > maximum)
            return false;
        const bool negative=*text=='-';
        UInt32 magnitude=0;
        if (!ParseTownNumber(negative ? text+1 : text,0,1000000,magnitude)) return false;
        const int result=negative ? -int(magnitude) : int(magnitude);
        if (result < minimum || result > maximum) return false;
        value=result; return true;
    }
}
