#include <cstdio>
#include <cstdlib>
typedef int BOOL;
enum { FALSE=0,TRUE=1,EMACTAR_ITEM=1,EMACTAR_MOB=2,GLAT_IDLE=0,GLAT_SKILL=1 };
unsigned NATIVEID_NULL(){return ~0U;}
struct SACTIONTAR { int emACTAR; };
struct GLCharacter {
    unsigned m_sRunSkill;
    int m_Action;
    bool buff,activeBuff;
    GLCharacter():m_sRunSkill(NATIVEID_NULL()),m_Action(GLAT_IDLE),buff(false),activeBuff(false){}
    BOOL IsBotBuffSkill(unsigned)const{return buff;}
    BOOL HasBotActiveSkillBuff(unsigned)const{return activeBuff;}
    BOOL HasBotQBoxTargetEffect()const;
    BOOL ShouldBotPreferCombatOverQBox(const SACTIONTAR&)const;
};
#include "NativePickupPolicy.inc"
static void require(bool value){if(!value){puts("FAIL");exit(1);}}
int main(){
    GLCharacter c;SACTIONTAR box={EMACTAR_ITEM},mob={EMACTAR_MOB};
    require(!c.HasBotQBoxTargetEffect());
    require(!c.ShouldBotPreferCombatOverQBox(box));
    require(c.ShouldBotPreferCombatOverQBox(mob));
    c.m_Action=GLAT_SKILL;require(c.ShouldBotPreferCombatOverQBox(box));
    c.m_Action=GLAT_IDLE;require(!c.ShouldBotPreferCombatOverQBox(box));
    c.m_sRunSkill=1;c.buff=true;require(c.ShouldBotPreferCombatOverQBox(box));
    c.activeBuff=true;require(!c.ShouldBotPreferCombatOverQBox(box));
    require(!c.HasBotQBoxTargetEffect());
    puts("PASS 8 native pickup-policy cases: no effect lock, finish casts, then collect.");
}
