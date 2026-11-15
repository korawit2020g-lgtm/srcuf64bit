#ifndef GLOBAL260_STARTER_QUEST_H_
#define GLOBAL260_STARTER_QUEST_H_

#include "GLQuestMan.h"
#include "GLItemMan.h"
#include "GLContrlQuestMsg.h"

namespace Global260StarterQuest
{
    enum { QuestID=9000, HuntCount=10, TargetLevel=10 };
    const DWORD EquipmentEvent=0xf1009000UL;

    inline bool DefinitionSafe(const GLQUEST& quest)
    {
        if(quest.m_sNID.dwID!=QuestID || quest.m_vecProgStep.size()!=3 ||
            quest.m_dwFlags!=(EMQF_GIVEUP|EMQF_AGAIN) || quest.m_dwBeginMoney || quest.m_dwLimitTime ||
            quest.m_sSTARTOPT.nJOIN!=EMQJ_NONE || quest.m_sSTARTOPT.wLEVEL!=USHRT_MAX ||
            quest.m_sSTARTOPT.nidITEM!=SNATIVEID(false) || quest.m_sSTARTOPT.nidSKILL!=SNATIVEID(false) ||
            quest.m_sSTARTOPT.nidMAP!=SNATIVEID(false) ||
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
        for(unsigned i=0;i<3;++i)
        {
            const GLQUEST_STEP& step=quest.m_vecProgStep[i];
            if(!step.m_vecGIFT_QITEM.empty() || !step.m_vecRESET_QITEM.empty() ||
                step.m_stepMoveMap.nidMAP!=SNATIVEID(false) || step.IsNEED_NPCTALK() ||
                step.IsNEED_QITEM() || step.IsNEED_NPCGUARD() || step.IsNEED_REACHZONE() ||
                step.IsNEED_DEFENSEZONE()) return false;
        }
        const GLQUEST_STEP& gear=quest.m_vecProgStep[0];
        const GLQUEST_STEP& hunt=quest.m_vecProgStep[1];
        const GLQUEST_STEP& level=quest.m_vecProgStep[2];
        // Crow0/0 is a real beginner monster. UINT_MAX, not zero, disables a kill objective.
        return gear.m_dwNID_MOBKILL==EquipmentEvent && gear.m_dwNUM_MOBKILL==1 && !gear.IsNEED_LEVEL() &&
            hunt.m_dwNID_MOBKILL==0 && hunt.m_dwNUM_MOBKILL==HuntCount && !hunt.IsNEED_LEVEL() &&
            level.m_dwNID_MOBKILL==UINT_MAX && !level.m_dwNUM_MOBKILL && level.m_wLevel==TargetLevel;
    }

    inline bool NotExpired(SITEM& definition,__time64_t born,const CTime& now)
    {
        if(!definition.IsTIMELMT()) return true;
        CTime deadline(born);deadline+=CTimeSpan(definition.sDrugOp.tTIME_LMT);
        return now<=deadline;
    }

    inline bool DisguiseNotExpired(__time64_t expiration,const CTime& now)
    {
        if(!expiration) return true;
        const CTime deadline(expiration); // Native disguise metadata stores the absolute deadline.
        return deadline.GetYear()==1970 || now<=deadline;
    }

    template<class Character>
    bool EquipmentReady(Character& character)
    {
        const EMSLOT slots[]={character.GetCurRHand(),SLOT_UPPER,SLOT_LOWER,SLOT_FOOT};
        const CTime now=CTime::GetCurrentTime();
        for(unsigned i=0;i<4;++i)
        {
            const SITEMCUSTOM& custom=character.GET_SLOT_ITEM(slots[i]);
            SITEM* definition=GLItemMan::GetInstance().GetItem(custom.sNativeID);
            if(!character.VALID_SLOT_ITEM(slots[i]) || !definition || !definition->sBasicOp.bEnable ||
                definition->sBasicOp.emItemType!=ITEM_SUIT || definition->sSuitOp.emSuit!=SLOT_2_SUIT(slots[i]) ||
                !character.CHECKSLOT_ITEM(custom.sNativeID,slots[i]) ||
                !NotExpired(*definition,custom.tBORNTIME,now)) return false;
            if(custom.nidDISGUISE!=SNATIVEID(false))
            {
                SITEM* disguise=GLItemMan::GetInstance().GetItem(custom.nidDISGUISE);
                if(!disguise || !disguise->sBasicOp.bEnable || !DisguiseNotExpired(custom.tDISGUISE,now) ||
                    !character.ACCEPT_ITEM(custom.sNativeID,custom.nidDISGUISE)) return false;
            }
            else if(!character.ACCEPT_ITEM(custom.sNativeID)) return false;
        }
        return true;
    }

    inline bool HuntAllowed(WORD school,SNATIVEID map,SNATIVEID mob)
    {
        return school<3 && map.wMainID==WORD(2+3*school) && map.wSubID==0 && mob.dwID==0;
    }

    template<class Character>
    GLQUESTPROG* Active(Character& character)
    {
        GLQUESTPROG* progress=character.m_cQuestPlay.FindProc(QuestID);
        if(!progress || progress->m_sNID.dwID!=QuestID || progress->m_bCOMPLETE || progress->m_dwSTEP>=3) return NULL;
        GLQUEST* definition=GLQuestMan::GetInstance().Find(QuestID);
        return definition && DefinitionSafe(*definition) ? progress : NULL;
    }

    template<class Character,class Server>
    void SendKillProgress(Character& character,Server& server,const GLQUESTPROG& progress)
    {
        GLMSG::SNET_QUEST_PROG_MOBKILL message;
        message.dwQID=QuestID;message.dwQSTEP=progress.m_dwSTEP;
        message.bMOBKILL_ALL=progress.m_sSTEP_PROG.m_bMOBKILL_ALL;
        message.dwMOBKILL=progress.m_sSTEP_PROG.m_dwNUM_MOBKILL;
        server.SENDTOCLIENT(character.m_dwClientID,&message);
    }

    template<class Character,class Server>
    void OnState(Character& character,Server& server)
    {
        // Re-find after every native transition: DoQuestProgress may erase the active entry.
        for(unsigned pass=0;pass<3;++pass)
        {
            GLQUESTPROG* progress=Active(character);if(!progress) return;
            const DWORD step=progress->m_dwSTEP;
            if(step==0)
            {
                if(progress->m_sSTEP_PROG.m_dwNUM_MOBKILL>1) return;
                if(!progress->m_sSTEP_PROG.m_bMOBKILL_ALL)
                {
                    if(!EquipmentReady(character)) return;
                    progress->m_sSTEP_PROG.m_dwNUM_MOBKILL=1;
                    progress->m_sSTEP_PROG.m_bMOBKILL_ALL=true;
                    SendKillProgress(character,server,*progress);
                }
                else if(progress->m_sSTEP_PROG.m_dwNUM_MOBKILL!=1) return;
            }
            else if(step==1)
            {
                if(!progress->m_sSTEP_PROG.m_bMOBKILL_ALL || progress->m_sSTEP_PROG.m_dwNUM_MOBKILL!=HuntCount) return;
            }
            else
            {
                if(character.m_wLevel<TargetLevel) return;
                if(!progress->m_sSTEP_PROG.m_bLevel)
                {
                    progress->m_sSTEP_PROG.m_bLevel=true;
                    GLMSG::SNETPC_QUEST_PROG_LEVEL message;message.dwQID=QuestID;
                    server.SENDTOCLIENT(character.m_dwClientID,&message);
                }
            }
            character.DoQuestProgress(progress);
            progress=Active(character);
            if(!progress || progress->m_dwSTEP==step) return;
        }
    }

    template<class Character,class Server>
    void OnKill(Character& character,Server& server,SNATIVEID mob)
    {
        OnState(character,server);
        GLQUESTPROG* progress=Active(character);
        if(!progress || progress->m_dwSTEP!=1 || !character.m_pLandMan ||
            character.m_sMapID!=character.m_pLandMan->GetMapID() ||
            !HuntAllowed(character.GetSchool(),character.m_pLandMan->GetMapID(),mob) ||
            progress->m_sSTEP_PROG.m_bMOBKILL_ALL || progress->m_sSTEP_PROG.m_dwNUM_MOBKILL>=HuntCount) return;
        ++progress->m_sSTEP_PROG.m_dwNUM_MOBKILL;
        progress->m_sSTEP_PROG.m_bMOBKILL_ALL=progress->m_sSTEP_PROG.m_dwNUM_MOBKILL==HuntCount;
        SendKillProgress(character,server,*progress);
        if(progress->m_sSTEP_PROG.m_bMOBKILL_ALL)
        {
            character.DoQuestProgress(progress);
            OnState(character,server); // EXP may already have reached10 on the final kill.
        }
    }
}

#endif
