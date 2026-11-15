#pragma once
#include "RanLife.h"

namespace RanLife
{
    typedef unsigned __int64 CommerceSerial;
    // Policy only: callers must independently resolve the live singleton actor,
    // persistent AI flag, configured role, item definition and canonical paths.
    inline bool CommerceAIIdentity(UInt32 user, UInt32 character)
    {
        return user == character && user >= 20000U && user <= 20499U;
    }

    inline bool CommerceEligibleMobStock(UInt32 generationType,
        __int64 generationNumber, bool exchangeAllowed, bool eventItem,
        bool pileItem, bool questItem, bool externalOwner, bool disguiseAllowed,
        bool safePileCategory=false)
    {
        // EMGEN_MOB == 5 in GLItem.h; both normal and boss drops use this type.
        // Piles require an additional category proof here and a single actual
        // stack/full custom identity proof at market OPEN and BUY.
        // External ownership covers instantiated pets/vehicles. Never mint,
        // relabel or strip metadata merely to make an item pass this policy.
        return generationType == 5U && generationNumber > 0 && exchangeAllowed &&
            !eventItem && (!pileItem || safePileCategory) && !questItem && !externalOwner && disguiseAllowed;
    }

    inline UInt32 CommerceStackUnitPrice(UInt32 total,UInt32 quantity)
    {
        if(!quantity || quantity>50000U)return 0;
        const UInt32 low=(5000U+quantity-1U)/quantity,high=50000U/quantity;
        UInt32 unit=(total+quantity-1U)/quantity;
        if(unit<low)unit=low;if(unit>high)unit=high;
        return unit;
    }
    inline bool CommerceListingPrice(__int64 unit,UInt32 quantity)
    {return quantity && quantity<=50000U && unit>0 && unit<=50000 &&
        unit*quantity>=5000 && unit*quantity<=50000;}
    inline UInt32 CommerceGearPrice(UInt32 level)
    {return level>=130U && level<=135U?1000000U:level>=120U && level<=129U?500000U:
        level>=110U && level<=119U?100000U:0U;}
    inline UInt32 CommerceUpgradePrice(bool highQuality)
    {return highQuality?350000U:250000U;}
    inline UInt32 CommerceElementPrice(UInt32 seed)
    {return 5000U+StableMix(seed^0x454C454DU)%5001U;}
    inline UInt32 CommerceRingPrice(UInt32 seed)
    {return 25000U+StableMix(seed^0x52494E47U)%10001U;}
    inline __int64 CommerceMedicinePrice(__int64 npcPack,UInt32 applies)
    {
        if(npcPack<=0 || npcPack>1000000000LL || !applies || applies>65535U)return 0;
        return (npcPack*9)/(10LL*applies);
    }

    inline UInt32 CommerceTrialPrice(UInt32 shop, UInt32 nativeID,
        CommerceSerial generationNumber, UInt32 field, UInt32 channel)
    {
        // A random-looking price remains stable for the same physical item on
        // reopening/restart. Entire item price, not a per-stack-unit multiplier.
        const UInt32 mixed=StableMix(shop ^ StableMix(nativeID) ^
            StableMix(UInt32(generationNumber)) ^
            StableMix(UInt32(generationNumber >> 32)) ^
            StableMix(field ^ (channel << 16)) ^ 0x53414C45U);
        return 5000U + mixed % 45001U;
    }

    struct CommerceChatGate
    {
        UInt32 due;
        bool armed;
        CommerceChatGate() : due(0), armed(false) {}

        bool Ready(UInt32 now) const
        { return !armed || UInt32(now-due) < 0x80000000U; }

        bool Consume(UInt32 now, UInt32 delay)
        {
            if (!delay || delay >= 0x80000000U || !Ready(now)) return false;
            due=now+delay;
            armed=true;
            return true;
        }
    };

    inline bool CommerceTryChat(CommerceChatGate& actor, CommerceChatGate& global,
        UInt32 now, UInt32 actorDelay=300000U, UInt32 globalDelay=30000U)
    {
        // Check both before consuming either. A failed global gate must not
        // postpone the actor for another five minutes. Consume before sending
        // even when the canonical megaphone path declines the request.
        if (!actorDelay || actorDelay >= 0x80000000U ||
            !globalDelay || globalDelay >= 0x80000000U ||
            !actor.Ready(now) || !global.Ready(now)) return false;
        actor.Consume(now,actorDelay);
        global.Consume(now,globalDelay);
        return true;
    }
}
