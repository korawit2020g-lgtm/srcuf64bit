#include <stdio.h>
#include <stdlib.h>
#include "PotionDrugEnum.h"
#include "F6PotionRules.h"
#include "AutoPotionRules.h"

static unsigned g_checks = 0;
static void Check(bool value, const char* label)
{
    ++g_checks;
    if (!value)
    {
        fprintf(stderr, "FAIL: %s\n", label);
        exit(1);
    }
}

static bool Use(EMITEM_DRUG drug, int hp, int mp, int sp, bool hpAllowed = true,
    int hpSet = 50, int mpSet = 50, int spSet = 50)
{
    return F6PotionRules::ShouldUse(drug, hp, 100, mp, 100, sp, 100,
        hpSet, mpSet, spSet, hpAllowed);
}

int main()
{
    for (int localSlot = 0; localSlot < 3; ++localSlot)
    {
        Check(AutoPotionRules::QuickSlot(0, localSlot) == localSlot,
            "first tray maps Q/W/E to canonical slots 0/1/2");
        Check(AutoPotionRules::QuickSlot(1, localSlot) == 6 + localSlot,
            "second tray maps Q/W/E to potion-only slots 6/7/8");
    }
    Check(AutoPotionRules::QuickSlot(-1, 0) == -1, "negative tray rejected");
    Check(AutoPotionRules::QuickSlot(2, 0) == -1, "unknown tray rejected");
    Check(AutoPotionRules::QuickSlot(0, -1) == -1, "negative local slot rejected");
    Check(AutoPotionRules::QuickSlot(1, 3) == -1, "local slot above E rejected");
    Check(F6PotionRules::CHECK_INTERVAL > 0.099f &&
        F6PotionRules::CHECK_INTERVAL < 0.101f, "F6 checks every 0.1 seconds");

    // A combined drug must trigger on any one depleted resource, even if
    // another resource is full. HP denial suppresses only the HP trigger.
    const EMITEM_DRUG supported[] = {ITEM_DRUG_HP, ITEM_DRUG_MP, ITEM_DRUG_SP,
        ITEM_DRUG_HP_MP, ITEM_DRUG_MP_SP, ITEM_DRUG_HP_MP_SP};
    const unsigned resourceMasks[] = {1, 2, 4, 3, 6, 7};
    for (unsigned type = 0; type < sizeof(supported) / sizeof(supported[0]); ++type)
    {
        for (unsigned depleted = 0; depleted < 8; ++depleted)
        {
            const int hp = (depleted & 1) ? 50 : 51;
            const int mp = (depleted & 2) ? 50 : 51;
            const int sp = (depleted & 4) ? 50 : 51;
            Check(Use(supported[type], hp, mp, sp) ==
                ((depleted & resourceMasks[type]) != 0),
                "six F6 drug types respect inclusive resource thresholds");
            Check(Use(supported[type], hp, mp, sp, false) ==
                ((depleted & resourceMasks[type] & ~1U) != 0),
                "HP restriction leaves MP/SP combined-drug triggers active");
        }
    }

    const EMITEM_DRUG excluded[] = {ITEM_DRUG_NONE, ITEM_DRUG_CURE,
        ITEM_DRUG_CALL_SCHOOL, ITEM_DRUG_CALL_REGEN, ITEM_DRUG_CALL_LASTCALL,
        ITEM_DRUG_CALL_REVIVE, ITEM_DRUG_HP_CURE, ITEM_DRUG_HP_MP_SP_CURE,
        ITEM_DRUG_CALL_TELEPORT, ITEM_DRUG_CP, ITEM_DRUG_SIZE};
    for (unsigned type = 0; type < sizeof(excluded) / sizeof(excluded[0]); ++type)
        Check(!Use(excluded[type], 0, 0, 0),
            "F6 does not add unsupported cure/teleport/revive/CP drugs");

    Check(!Use(static_cast<EMITEM_DRUG>(-1), 0, 0, 0), "invalid negative drug rejected");
    Check(!Use(static_cast<EMITEM_DRUG>(999), 0, 0, 0), "unknown drug rejected");
    Check(Use(ITEM_DRUG_HP, 1, 100, 100, true, -20), "threshold below 1 clamps to 1");
    Check(!Use(ITEM_DRUG_HP, 2, 100, 100, true, 0), "clamped threshold not unconditional");
    Check(Use(ITEM_DRUG_HP, 100, 100, 100, true, 200), "threshold above 100 clamps to 100");
    Check(!Use(ITEM_DRUG_HP, 101, 100, 100, true, 200), "above-full HP not always eligible");
    Check(F6PotionRules::ShouldUse(ITEM_DRUG_HP, 509, 1000, 100, 100, 100, 100,
        50, 50, 50, true), "legacy integer percentage truncates 50.9 to 50");
    Check(!F6PotionRules::ShouldUse(ITEM_DRUG_HP, 510, 1000, 100, 100, 100, 100,
        50, 50, 50, true), "51 percent is above threshold");
    Check(!F6PotionRules::ShouldUse(ITEM_DRUG_HP, 0, 0, 100, 100, 100, 100,
        99, 50, 50, true), "zero maximum is treated as 100 percent");
    Check(F6PotionRules::ShouldUse(ITEM_DRUG_HP, 0, 0, 100, 100, 100, 100,
        100, 50, 50, true), "zero maximum retains F6 inclusive 100 percent rule");
    printf("F6 potion selection: %u behavior checks passed\n", g_checks);
    return 0;
}
