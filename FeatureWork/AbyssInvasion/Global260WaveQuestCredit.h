#ifndef GLOBAL260_WAVE_QUEST_CREDIT_H_
#define GLOBAL260_WAVE_QUEST_CREDIT_H_

#include "Global260WaveQuest.h"
#include "GLQuestMan.h"
#include "GLContrlQuestMsg.h"

namespace Global260WaveQuest
{
    inline bool RewardlessDefinition(const GLQUEST& quest)
    {
        if(quest.m_sNID.dwID!=QuestID || quest.m_vecProgStep.size()!=1 ||
            quest.m_dwGiftMONEY || quest.m_llGiftEXP || quest.m_dwGiftSKILLPOINT ||
            quest.m_dwGiftSTATSPOINT || quest.m_dwGiftLIFEPOINT || quest.m_dwGiftDisPK ||
            quest.m_dwGiftELEMENT || quest.m_dwGiftQUEST!=UINT_MAX ||
            !quest.m_vecGiftITEM.empty() || !quest.m_vecGiftSKILL.empty() ||
            quest.m_ProgressEvent.bUseProgressEvent ||
            quest.m_ProgressEvent.dwStartProgress!=EMQP_NON_EVENT ||
            quest.m_ProgressEvent.dwEndProgress!=EMQP_NON_EVENT ||
            quest.m_ProgressEvent.dwFailProgress!=EMQP_NON_EVENT ||
            quest.m_ProgressEvent.startMap.nidMAP!=SNATIVEID(false) ||
            quest.m_ProgressEvent.endMap.nidMAP!=SNATIVEID(false) ||
            quest.m_ProgressEvent.failMap.nidMAP!=SNATIVEID(false)) return false;
        const GLQUEST_STEP& step=quest.m_vecProgStep[0];
        return step.m_dwNID_MOBKILL==EventID && step.m_dwNUM_MOBKILL==1 &&
            step.m_vecGIFT_QITEM.empty() && step.m_vecRESET_QITEM.empty() &&
            step.m_stepMoveMap.nidMAP==SNATIVEID(false) &&
            !step.IsNEED_NPCTALK() && !step.IsNEED_QITEM() && !step.IsNEED_LEVEL() &&
            !step.IsNEED_NPCGUARD() && !step.IsNEED_REACHZONE() && !step.IsNEED_DEFENSEZONE();
    }

    // The caller authenticates the winning run and resolves admitted, present characters.
    // No generic kill/party propagation and no reward-bearing definitions are accepted here.
    template<class Character,class Server>
    bool CreditActiveQuest(Character& character,Server& server)
    {
        GLQUESTPROG* progress=character.m_cQuestPlay.FindProc(QuestID);
        GLQUEST* quest=GLQuestMan::GetInstance().Find(QuestID);
        if(!progress || !quest || progress->m_sNID.dwID!=QuestID || progress->m_bCOMPLETE ||
            !RewardlessDefinition(*quest) || progress->m_dwSTEP!=0 ||
            progress->m_sSTEP_PROG.m_bMOBKILL_ALL) return false;
        progress->m_sSTEP_PROG.m_dwNUM_MOBKILL=1;
        progress->m_sSTEP_PROG.m_bMOBKILL_ALL=true;
        GLMSG::SNET_QUEST_PROG_MOBKILL message;
        message.dwQID=QuestID;message.dwQSTEP=0;
        message.bMOBKILL_ALL=true;message.dwMOBKILL=1;
        server.SENDTOCLIENT(character.m_dwClientID,&message);
        character.DoQuestProgress(progress);
        return true;
    }
}

#endif
