#ifndef GLOBAL260_PRODUCTION_QUESTS_H_
#define GLOBAL260_PRODUCTION_QUESTS_H_

#include "GLQuestMan.h"
#include "GLQuestPlay.h"
#include "Global260CraftPolicy.h"
#include "GLItemMan.h"
#include "GLContrlQuestMsg.h"

// These objectives reuse the native persisted quest counter and reward path.
// They never consume the demonstration materials or accept a client craft event.
namespace Global260ProductionQuests
{
    enum { FirstQuest=9010, LastQuest=9013, GatherQuest=9010,
        Tier2Quest=9011, Tier3Quest=9012, DailyQuest=9013 };

    inline bool IsQuest(DWORD id) { return id>=FirstQuest && id<=LastQuest; }
    inline DWORD EventID(DWORD id) { return IsQuest(id) ? 0xf1009010UL+(id-FirstQuest) : UINT_MAX; }
    inline WORD MinimumLevel(DWORD id) { return id==GatherQuest ? 195 : 260; }
    inline DWORD Prerequisite(DWORD id)
    { return id==GatherQuest ? 9000 : (id==Tier2Quest ? GatherQuest : Tier2Quest); }
    inline DWORD RewardMoney(DWORD id)
    { return id==Tier2Quest ? 150000 : (id==Tier3Quest ? 250000 : 50000); }
    inline WORD RewardQuantity(DWORD id,unsigned material)
    {
        static const WORD amounts[4][3]={{5,0,0},{15,5,5},{20,10,10},{5,2,2}};
        return IsQuest(id) && material<3 ? amounts[id-FirstQuest][material] : 0;
    }
    inline SNATIVEID MaterialID(unsigned material)
    { SNATIVEID id(false);if(material<3){id.wMainID=950;id.wSubID=WORD(260+material);}return id; }

    inline bool DefinitionSafe(const GLQUEST& quest)
    {
        const DWORD id=quest.m_sNID.dwID;
        const DWORD flags=EMQF_GIVEUP|EMQF_AGAIN|(id==DailyQuest ? EMQF_REPEAT|EMQF_DAILY : 0);
        if(!IsQuest(id) || quest.m_vecProgStep.size()!=1 || quest.m_dwFlags!=flags ||
            quest.m_dwBeginMoney || quest.m_dwLimitTime || quest.m_bNonDie ||
            quest.m_dwBeginPartyMemNum || quest.m_dwLimitPartyMemNum ||
            quest.m_sSTARTOPT.nJOIN!=EMQJ_NONE || quest.m_sSTARTOPT.wLEVEL!=USHRT_MAX ||
            quest.m_sSTARTOPT.dwCLASS!=GLCC_ALL_8CLASS || quest.m_sSTARTOPT.wSCHOOL!=MAX_SCHOOL ||
            quest.m_sSTARTOPT.nidITEM!=SNATIVEID(false) || quest.m_sSTARTOPT.nidSKILL!=SNATIVEID(false) ||
            quest.m_sSTARTOPT.nidMAP!=SNATIVEID(false) ||
            quest.m_dwGiftMONEY!=RewardMoney(id) || quest.m_llGiftEXP || quest.m_dwGiftSKILLPOINT ||
            quest.m_dwGiftSTATSPOINT || quest.m_dwGiftLIFEPOINT || quest.m_dwGiftDisPK ||
            quest.m_dwGiftELEMENT || quest.m_dwGiftQUEST!=UINT_MAX || !quest.m_vecGiftSKILL.empty() ||
            quest.m_ProgressEvent.bUseProgressEvent || quest.m_ProgressEvent.dwfailType ||
            quest.m_ProgressEvent.dwStartProgress!=EMQP_NON_EVENT ||
            quest.m_ProgressEvent.dwEndProgress!=EMQP_NON_EVENT ||
            quest.m_ProgressEvent.dwFailProgress!=EMQP_NON_EVENT ||
            quest.m_ProgressEvent.startMap.nidMAP!=SNATIVEID(false) ||
            quest.m_ProgressEvent.endMap.nidMAP!=SNATIVEID(false) ||
            quest.m_ProgressEvent.failMap.nidMAP!=SNATIVEID(false)) return false;
        unsigned gift=0;
        for(unsigned material=0;material<3;++material)
        {
            const WORD count=RewardQuantity(id,material);if(!count) continue;
            if(gift>=quest.m_vecGiftITEM.size()) return false;
            const SITEMCUSTOM& item=quest.m_vecGiftITEM[gift++];
            if(item.sNativeID!=MaterialID(material) || item.wTurnNum!=count ||
                item.nidDISGUISE!=SNATIVEID(false) || item.dwPetID || item.dwVehicleID) return false;
        }
        if(gift!=quest.m_vecGiftITEM.size()) return false;
        const GLQUEST_STEP& step=quest.m_vecProgStep[0];
        return step.m_dwNID_MOBKILL==EventID(id) && step.m_dwNUM_MOBKILL==1 &&
            !step.IsNEED_LEVEL() && !step.IsNEED_NPCTALK() && !step.IsNEED_QITEM() &&
            !step.IsNEED_NPCGUARD() && !step.IsNEED_REACHZONE() && !step.IsNEED_DEFENSEZONE() &&
            step.m_vecGIFT_QITEM.empty() && step.m_vecRESET_QITEM.empty() &&
            step.m_stepMoveMap.nidMAP==SNATIVEID(false);
    }

    inline bool MaterialDefinitionReady(unsigned material)
    {
        const SNATIVEID id=MaterialID(material);
        SITEM* item=GLItemMan::GetInstance().GetItem(id);
        return item && item->sBasicOp.sNativeID==id && item->sBasicOp.bEnable &&
            item->sBasicOp.emItemType==ITEM_MATERIALS && item->ISPILE() &&
            item->sDrugOp.wPileNum>=20 && !item->IsTIMELMT() &&
            item->sBasicOp.wInvenSizeX && item->sBasicOp.wInvenSizeY;
    }
    inline bool RewardsReady()
    { return MaterialDefinitionReady(0) && MaterialDefinitionReady(1) && MaterialDefinitionReady(2); }

    template<class Character>
    bool Eligible(Character& character,DWORD id)
    {
        if(!IsQuest(id) || character.m_wLevel<MinimumLevel(id)) return false;
        GLQUESTPROG* before=character.m_cQuestPlay.FindEnd(Prerequisite(id));
        return before && before->m_bCOMPLETE;
    }

    template<class Character>
    bool CanAccept(Character& character,const GLQUEST& quest,const CTime& now)
    {
        const DWORD id=quest.m_sNID.dwID;
        if(!DefinitionSafe(quest) || !RewardsReady() || !Eligible(character,id) ||
            character.m_cQuestPlay.FindProc(id)) return false;
        GLQUESTPROG* ended=character.m_cQuestPlay.FindEnd(id);
        if(!ended || !ended->m_bCOMPLETE) return true;
        if(id!=DailyQuest || ended->m_tEndTime<=0) return false;
        const CTime end(ended->m_tEndTime);
        const int today=now.GetYear()*10000+now.GetMonth()*100+now.GetDay();
        const int completed=end.GetYear()*10000+end.GetMonth()*100+end.GetDay();
        return completed<today; // Also refuse a future completion after a clock rollback.
    }

    inline unsigned MaterialRequired(unsigned material)
    { const unsigned needed[3]={20,5,5};return material<3 ? needed[material] : 0; }

    inline bool MaterialCounts(GLInventory& inventory,unsigned count[3])
    {
        count[0]=count[1]=count[2]=0;
        if(!RewardsReady() || !inventory.GetSizeX() || !inventory.GetSizeY()) return false;
        const unsigned needed[3]={20,5,5};
        GLInventory::CELL_MAP* cells=inventory.GetItemList();
        for(GLInventory::CELL_MAP::iterator it=cells->begin();it!=cells->end();++it)
        {
            const SINVENITEM* item=it->second;
            if(!item || it->first.first!=item->wPosX || it->first.second!=item->wPosY ||
                inventory.GetItem(item->wPosX,item->wPosY)!=item) return false;
            for(unsigned material=0;material<3;++material)
            {
                if(item->sItemCustom.sNativeID!=MaterialID(material)) continue;
                const SITEM* definition=GLItemMan::GetInstance().GetItem(MaterialID(material));
                const WORD amount=item->sItemCustom.wTurnNum;
                if(!amount || amount>definition->sDrugOp.wPileNum) return false;
                if(item->sItemCustom.nidDISGUISE!=SNATIVEID(false) ||
                    unsigned(item->wPosY)+definition->sBasicOp.wInvenSizeY>inventory.GetValidCellY()) continue;
                if(count[material]<needed[material])
                {
                    count[material]+=amount;
                    if(count[material]>needed[material]) count[material]=needed[material];
                }
            }
        }
        return true;
    }

    inline bool MaterialsReady(GLInventory& inventory)
    {
        unsigned count[3]={0,0,0};
        return MaterialCounts(inventory,count) && count[0]>=20 && count[1]>=5 && count[2]>=5;
    }

    inline unsigned CraftTier(const ITEM_MIX& recipe)
    {
        const SNATIVEID id=recipe.sResultItem.sNID;
        if(id.wMainID!=2800 || id.wSubID<362 || id.wSubID>517) return 0;
        const SITEM* definitions[ITEMMIX_ITEMNUM]={0};
        for(unsigned i=0;i<ITEMMIX_ITEMNUM;++i)
            if(recipe.sMeterialItem[i].sNID!=SNATIVEID(false))
                definitions[i]=GLItemMan::GetInstance().GetItem(recipe.sMeterialItem[i].sNID);
        const SITEM* result=GLItemMan::GetInstance().GetItem(id);
        return Global260Craft::DefinitionValid(recipe,result,definitions) ? (id.wSubID%2 ? 3 : 2) : 0;
    }

    template<class Character>
    GLQUESTPROG* Active(Character& character,DWORD id)
    {
        GLQUESTPROG* progress=character.m_cQuestPlay.FindProc(id);
        if(!progress || progress->m_sNID.dwID!=id || progress->m_bCOMPLETE || progress->m_dwSTEP ||
            !Eligible(character,id) || !RewardsReady()) return NULL;
        GLQUEST* definition=GLQuestMan::GetInstance().Find(id);
        return definition && DefinitionSafe(*definition) ? progress : NULL;
    }

    template<class Character,class Server>
    void Mark(Character& character,Server& server,GLQUESTPROG& progress)
    {
        progress.m_sSTEP_PROG.m_dwNUM_MOBKILL=1;
        progress.m_sSTEP_PROG.m_bMOBKILL_ALL=true;
        GLMSG::SNET_QUEST_PROG_MOBKILL message;
        message.dwQID=progress.m_sNID.dwID;message.dwQSTEP=0;
        message.dwMOBKILL=1;message.bMOBKILL_ALL=true;
        server.SENDTOCLIENT(character.m_dwClientID,&message);
    }

    template<class Character>
    void FinishIfRoom(Character& character,GLQUESTPROG* progress,bool (Character::*canReceive)(GLQUEST*))
    {
        if(!progress || progress->m_sSTEP_PROG.m_dwNUM_MOBKILL!=1 ||
            !progress->m_sSTEP_PROG.m_bMOBKILL_ALL || !progress->CheckCOMPLETE()) return;
        GLQUEST* definition=GLQuestMan::GetInstance().Find(progress->m_sNID.dwID);
        // Retain completed proof while full; the next state tick retries silently.
        if(definition && canReceive && (character.*canReceive)(definition)) character.DoQuestProgress(progress);
    }

    template<class Character,class Server>
    void OnState(Character& character,Server& server,bool (Character::*canReceive)(GLQUEST*))
    {
        if(character.m_sTrade.Valid() || character.m_sPMarket.IsOpen()) return;
        for(DWORD id=FirstQuest;id<=LastQuest;++id)
        {
            GLQUESTPROG* progress=Active(character,id);if(!progress) continue;
            if(progress->m_sSTEP_PROG.m_dwNUM_MOBKILL>1) continue;
            if(!progress->m_sSTEP_PROG.m_bMOBKILL_ALL && id==GatherQuest && MaterialsReady(character.m_cInventory))
                Mark(character,server,*progress);
            FinishIfRoom(character,progress,canReceive);
        }
    }

    template<class Character,class Server>
    void OnCraft(Character& character,Server& server,const ITEM_MIX& recipe,bool (Character::*canReceive)(GLQUEST*))
    {
        const unsigned tier=CraftTier(recipe);if(!tier) return;
        for(DWORD id=Tier2Quest;id<=LastQuest;++id)
        {
            if((id==Tier2Quest && tier!=2) || (id==Tier3Quest && tier!=3)) continue;
            GLQUESTPROG* progress=Active(character,id);if(!progress) continue;
            if(progress->m_sSTEP_PROG.m_dwNUM_MOBKILL>1) continue;
            if(!progress->m_sSTEP_PROG.m_bMOBKILL_ALL) Mark(character,server,*progress);
            FinishIfRoom(character,progress,canReceive);
        }
    }
}

#endif
