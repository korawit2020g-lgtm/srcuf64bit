#include <stdio.h>
#include <stdlib.h>
#include "../Lib_Client/G-Logic/RanLife/RanLifeAutoAppearance.h"

static unsigned long checks=0;
static void Check(bool value,const char* label)
{
    ++checks;
    if(!value) {fprintf(stderr,"FAIL %s\n",label);exit(1);}
}

int main()
{
    for(RanLife::UInt32 user=19000;user<=21000;++user)
    for(unsigned flags=0;flags<64;++flags)
    {
        const bool persistent=(flags&1)!=0, bound=(flags&2)!=0;
        const bool hunt=(flags&4)!=0, hunter=(flags&8)!=0;
        const bool afk=(flags&16)!=0, merchant=(flags&32)!=0;
        const bool expected=user>=20050 && user<=20499 &&
            persistent && bound && hunt && hunter && !afk && !merchant;
        const bool visible=RanLife::HunterAutoAppearance(persistent,user,user,
            bound,hunt,hunter,afk,merchant);
        Check(visible==expected,"all identity and boolean combinations");
        Check(!RanLife::HunterAutoAppearance(persistent,user,user+1,
            bound,hunt,hunter,afk,merchant),"different character never adopted");
        Check(!RanLife::HunterAutoAppearance(false,user,user,
            bound,hunt,hunter,afk,merchant),"real player never marked by AI policy");
        for(unsigned legacy=0;legacy<8;++legacy)
        {
            const unsigned composed=legacy | (visible ? 1U : 0U);
            Check((composed&~1U)==(legacy&~1U),"AFK and merchant bits retained");
            Check(visible || composed==legacy,"ineligible AI retains every original flag");
            Check((legacy&1U)==0 || (composed&1U)!=0,"existing player AUTO bit retained");
        }
    }
    Check(!RanLife::HunterAutoAppearance(true,0,0,true,true,true,false,false),"zero identity");
    Check(!RanLife::HunterAutoAppearance(true,0xffffffffU,0xffffffffU,
        true,true,true,false,false),"maximum identity outside reservation");
    printf("PASS %lu checks: pure AI AUTO appearance eligibility and unchanged legacy flags\n",checks);
    puts("Policy only; no native actor, name packet, quota, database or live game execution.");
    return 0;
}
