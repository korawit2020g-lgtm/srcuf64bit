#ifndef GLOBAL260_QUEST_DISPLAY_H_
#define GLOBAL260_QUEST_DISPLAY_H_

#include "Global260ProductionQuests.h"
#include <sstream>

// Read-only display state. Completion and rewards remain server-authoritative.
namespace Global260QuestDisplay
{
    struct Materials
    {
        unsigned count[3];
        bool valid;
        Materials() : valid(false) { count[0]=count[1]=count[2]=0; }
        bool operator==(const Materials& other) const
        {
            return valid==other.valid && count[0]==other.count[0] &&
                count[1]==other.count[1] && count[2]==other.count[2];
        }
        bool operator!=(const Materials& other) const { return !(*this==other); }
    };

    inline bool IsGather(DWORD quest,const GLQUEST_STEP& step)
    {
        return quest==Global260ProductionQuests::GatherQuest &&
            step.m_dwNID_MOBKILL==Global260ProductionQuests::EventID(quest) &&
            step.m_dwNUM_MOBKILL==1;
    }

    inline Materials ReadMaterials(GLInventory& inventory)
    {
        Materials result;
        result.valid=Global260ProductionQuests::MaterialCounts(inventory,result.count);
        if(!result.valid) result.count[0]=result.count[1]=result.count[2]=0;
        return result;
    }

    inline bool MaterialComplete(const Materials& state,unsigned index)
    {
        return index<3 && state.valid &&
            state.count[index]>=Global260ProductionQuests::MaterialRequired(index);
    }

    inline std::string MaterialLine(const Materials& state,unsigned index)
    {
        if(index>=3) return std::string();
        const SNATIVEID id=Global260ProductionQuests::MaterialID(index);
        SITEM* item=GLItemMan::GetInstance().GetItem(id);
        std::ostringstream text;
        if(item && item->GetName() && item->GetName()[0]) text<<item->GetName();
        else text<<id.wMainID<<"/"<<id.wSubID;
        text<<" ["<<state.count[index]<<"/"<<Global260ProductionQuests::MaterialRequired(index)<<"]";
        return text.str();
    }
}

#endif
