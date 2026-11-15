#include "../Lib_Engine/Meshs/SkinPieceBaseVisibility.h"
#include <stdio.h>

int main()
{
    using namespace SkinPieceBaseVisibility;
    const char* aura = "jv_ran_aura53.aps";
    if (Hidden(0,aura) || Hidden(1,aura) || Hidden(4,aura) || Hidden(0x80000001,aura)) return 1;
    if (!Hidden(2,aura) || !Hidden(3,aura) || !Hidden(0x80000003,aura)) return 2;
    if (HIDDEN_BASE != 2) return 3;
    if (Hidden(3,"other.aps") || Hidden(3,0) || Hidden(3,"jv_ran_aura53.aps.extra")) return 4;
    if (!Hidden(3,"folder/JV_RAN_AURA53.APS") || !Hidden(3,"folder\\jv_ran_aura53.aps")) return 5;
    const char* zgmhq = "ryg_eff_zgmhq.aps";
    if (!Hidden(3,zgmhq) || !Hidden(2,"folder/RYG_EFF_ZGMHQ.APS")) return 6;
    if (Hidden(1,zgmhq) || Hidden(0,zgmhq) || Hidden(3,"ryg_eff_zgmhq.aps.extra")) return 7;
    printf("PASS saved flag + exact aura filename: ordinary/shadow/foreign pieces unchanged\n");
    return 0;
}
