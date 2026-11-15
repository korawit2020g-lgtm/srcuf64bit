#include <stdio.h>
#include "../Lib_Client/G-Logic/RanLife/RanLifeHunterProgression.h"

static unsigned checks=0;
static void Check(bool value,const char* label)
{
    ++checks;
    if (!value) { fprintf(stderr,"FAIL %s\n",label); throw label; }
}

int main()
{
    try
    {
        for (unsigned user=19000;user<=21000;++user)
        {
            const bool hunter=user>=20050 && user<=20499;
            Check(RanLife::HunterProgressionIdentity(true,user,user)==hunter,"exact AI hunter");
            Check(!RanLife::HunterProgressionIdentity(false,user,user),"real player never granted");
            Check(!RanLife::HunterProgressionIdentity(true,user,user+1),"conflicting ownership");
        }
        for (unsigned level=1;level<=151;++level)
        {
            Check(RanLife::HunterLevelUpAllowed(false,level)==(level<150),"ordinary hunter native cap");
            Check(RanLife::HunterLevelUpAllowed(true,level)==(level<150),"configured guild native cap");
        }
        Check(RanLife::HunterNormalizeConfiguredTarget(135)==150,"legacy default migrates to 150");
        Check(RanLife::HunterNormalizeConfiguredTarget(150)==150,"150 stays 150");
        Check(RanLife::HunterNormalizeConfiguredTarget(100)==150,"all hunter targets migrate to 150");
        Check(RanLife::HunterNormalizeConfiguredTarget(0)==0,"invalid zero preserved for validation");
        for (unsigned configured=0;configured<=150;++configured)
        for (unsigned cap=0;cap<=150;++cap)
        {
            const unsigned expected=configured>0 && configured<=150 && cap>0 ?
                (configured<cap ? configured : cap) : 0;
            Check(RanLife::HunterTargetLevel(configured,cap)==expected,"target respects 150 and class cap");
        }
        for (unsigned current=0;current<=140;++current)
        for (unsigned card=0;card<=150;++card)
        {
            const unsigned actual=card==0 || card>135 ? 135 : card;
            Check(RanLife::HunterLevelCardAllowed(current,135,card,135)==
                (actual>current && actual<=135),"native zero-target card");
            Check(RanLife::HunterLevelCardAllowed(current,100,card,135)==
                (actual>current && actual<=100),"never consume an overshooting card");
        }
        puts("PASS Hunter progression identity/class-cap/card policy");
        printf("%u checks; native level/skill/quest handler execution is not simulated here\n",checks);
        return 0;
    }
    catch (...) { return 1; }
}
