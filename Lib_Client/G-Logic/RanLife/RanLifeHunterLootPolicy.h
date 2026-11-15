#pragma once
#include "RanLife.h"
namespace RanLife
{
    inline UInt32 HunterLootGradeCap(bool elemental,UInt32 nativeMaximum)
    {
        const UInt32 cap=elemental?5U:6U;
        return nativeMaximum<cap?nativeMaximum:cap;
    }
    inline UInt32 HunterLootBoundedMetric(__int64 value,UInt32 cap)
    {return value<=0?0U:value>cap?cap:UInt32(value);}
    inline __int64 HunterLootEquipmentRank(UInt32 level,__int64 physical,__int64 magic,
        __int64 defense,__int64 hp,__int64 hpPercent,__int64 accuracy,__int64 resist)
    {
        if(level>135U)level=135U;
        __int64 combat=HunterLootBoundedMetric(physical,200000U)*1000LL+
            HunterLootBoundedMetric(magic,200000U)*1000LL+
            HunterLootBoundedMetric(defense,200000U)*800LL+
            HunterLootBoundedMetric(hp,1000000U)*10LL+
            HunterLootBoundedMetric(hpPercent,10000U)*10000LL+
            HunterLootBoundedMetric(accuracy,200000U)*20LL+
            HunterLootBoundedMetric(resist,200000U)*50LL;
        if(combat>999999999LL)combat=999999999LL;
        return (level>=110U?1000000000000LL:0LL)+level*1000000000LL+combat;
    }
}
