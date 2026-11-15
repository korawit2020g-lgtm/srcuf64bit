#ifndef GLOBAL260_QUEST_OBJECTIVES_H_
#define GLOBAL260_QUEST_OBJECTIVES_H_

#include "../../Lib_Engine/G-Logic/GLDefine.h"

namespace Global260Quest
{
    enum { StarterQuest=9000, LevelQuest=9002, HuntQuest=9003, DungeonQuest=9005 };

    inline bool NeedsInitialLevelCheck(DWORD quest)
    { return quest==LevelQuest; }

    inline bool IsProductionObjective(DWORD quest)
    { return quest>=9010 && quest<=9013; }

    inline bool HuntKillAllowed(DWORD quest,SNATIVEID map,SNATIVEID mob)
    {
        return quest!=StarterQuest && quest!=DungeonQuest && !IsProductionObjective(quest) && (quest!=HuntQuest ||
            (map.wMainID==29 && map.wSubID==0 && mob.wMainID==40 && mob.wSubID==25));
    }

    inline bool PartyHuntKillAllowed(DWORD quest,SNATIVEID eventMap,SNATIVEID recipientMap,
        SNATIVEID mob,bool sameLand)
    {
        return quest!=StarterQuest && quest!=DungeonQuest && !IsProductionObjective(quest) && (quest!=HuntQuest || (sameLand && HuntKillAllowed(quest,eventMap,mob) &&
            HuntKillAllowed(quest,recipientMap,mob)));
    }
}

#endif
