#pragma once

// Include after GLItemDef.h. Shared by online F6 and the human Offline Bot.
namespace F6PotionRules
{
    const float CHECK_INTERVAL = 0.1f;

    inline int Percent(int current,int maximum)
    { return maximum>0 ? int(float(current)/float(maximum)*100.0f) : 100; }

    inline int Threshold(int value)
    { return value<1 ? 1 : value>100 ? 100 : value; }

    inline bool ShouldUse(EMITEM_DRUG drug,int hpNow,int hpMax,int mpNow,int mpMax,
        int spNow,int spMax,int hpSet,int mpSet,int spSet,bool hpAllowed)
    {
        const bool hp=drug==ITEM_DRUG_HP || drug==ITEM_DRUG_HP_MP || drug==ITEM_DRUG_HP_MP_SP;
        const bool mp=drug==ITEM_DRUG_MP || drug==ITEM_DRUG_HP_MP ||
            drug==ITEM_DRUG_MP_SP || drug==ITEM_DRUG_HP_MP_SP;
        const bool sp=drug==ITEM_DRUG_SP || drug==ITEM_DRUG_MP_SP || drug==ITEM_DRUG_HP_MP_SP;
        return (hp && hpAllowed && Percent(hpNow,hpMax)<=Threshold(hpSet)) ||
            (mp && Percent(mpNow,mpMax)<=Threshold(mpSet)) ||
            (sp && Percent(spNow,spMax)<=Threshold(spSet));
    }
}
