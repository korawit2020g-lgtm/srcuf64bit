#pragma once

#include <float.h>

// Human-player combat only. The authenticated offline-session directory owns
// this state and must stop it before release/save, reconnect or shutdown.
// No account reservation, time debit, SQL, inventory or AI identity is here.
namespace OfflinePlayer
{
    typedef unsigned long BotId;
    const BotId BOT_INVALID_ID = 0xffffffffUL;
    enum { BOT_OFFLINE_SLOTS = 40, BOT_OFFLINE_SCAN = 64 };

    struct BotConfig
    {
        BotId barMask, radius,boxMask,flags,buffItem,petFoodItem;
        BotConfig() : barMask(1), radius(90),boxMask(0),flags(0),buffItem(BOT_INVALID_ID),petFoodItem(BOT_INVALID_ID) {}
        bool Valid() const
        { return barMask <= 15 && radius >= 50 && radius <= 300 && boxMask==0 &&
            (flags&~BotId(3))==0 && ((flags&1)==0 || buffItem!=BOT_INVALID_ID) &&
            ((flags&2)==0 || petFoodItem!=BOT_INVALID_ID); }
        bool UsesSlot(unsigned slot) const
        { return slot < BOT_OFFLINE_SLOTS && (barMask & (1UL << (slot/10))) != 0; }
    };

    inline bool BotFinite(float value)
    { return value == value && value >= -FLT_MAX && value <= FLT_MAX; }

    struct BotPoint
    {
        float x,y,z;
        BotPoint(float a=0,float b=0,float c=0) : x(a),y(b),z(c) {}
        bool Valid() const { return BotFinite(x) && BotFinite(y) && BotFinite(z); }
        float DistanceSquared(const BotPoint& other) const
        { const float a=x-other.x,b=y-other.y,c=z-other.z; return a*a+b*b+c*c; }
    };

    struct BotCombatState
    {
        const void* actor;
        BotId user, character, gaea, map, targetID, incarnation;
        BotId barMask, radius, cursor, nextTick, skillID, attackKind;
        BotId rejectedID, rejectedIncarnation, retryTick, nextBuffTick;
        BotPoint home;
        bool initialized, scheduled, rejected;
        BotCombatState() { Reset(); }
        void ClearTarget()
        { targetID=BOT_INVALID_ID; incarnation=0; skillID=BOT_INVALID_ID; attackKind=0; }
        void Reset()
        {
            actor=0; user=character=0; gaea=map=BOT_INVALID_ID;
            barMask=radius=cursor=nextTick=retryTick=nextBuffTick=0;
            rejectedID=BOT_INVALID_ID; rejectedIncarnation=0;
            home=BotPoint(); initialized=scheduled=rejected=false;
            ClearTarget();
        }
    };
}
