#ifndef GLOBAL260_QUEST_DELIVERY_H_
#define GLOBAL260_QUEST_DELIVERY_H_

#include "GLInventory.h"
#include "GLItemMan.h"
#include <memory>
#include <new>
#include <vector>

// Preparation only: never changes the live bag, quest flags, wallet or claims.
// A caller still needs authoritative eligibility and a durable account/reward
// transaction. Revalidate if the source can change before persistence/commit.
namespace Global260Quest
{
    enum { ScrapMain=950, ScrapSub=260, ScrapRequired=20 };
    enum DeliveryResult { DELIVERY_PREPARED, INVALID_DEFINITION, INVALID_INVENTORY,
        INVALID_STACK, INSUFFICIENT_SCRAP, PREPARATION_FAILED };
    enum DeliveryStep { BEFORE_CLONE, ITEM_CLONED, INVENTORY_CLONED,
        STACK_CONSUMED, READY_FOR_PERSISTENCE };
    typedef bool (*DeliveryCheckpoint)(DeliveryStep,unsigned);

    struct DeliveryChange
    {
        SINVENITEM before;
        WORD consumed,remaining;
    };

    class DeliveryDraft;
    inline DeliveryResult PrepareScrapDelivery(GLInventory&,DeliveryDraft&,DeliveryCheckpoint=NULL);

    class DeliveryDraft
    {
        std::auto_ptr<GLInventory> m_inventory;
        std::vector<DeliveryChange> m_changes;
        DeliveryDraft(const DeliveryDraft&);
        DeliveryDraft& operator=(const DeliveryDraft&);
        friend DeliveryResult PrepareScrapDelivery(GLInventory&,DeliveryDraft&,DeliveryCheckpoint);
    public:
        DeliveryDraft() {}
        void Clear() { m_inventory.reset();m_changes.clear(); }
        bool IsPrepared() const { return m_inventory.get()!=NULL; }
        const GLInventory* GetPreparedInventory() const { return m_inventory.get(); }
        const std::vector<DeliveryChange>& GetChanges() const { return m_changes; }
    };

    inline bool DeliveryAllowed(DeliveryCheckpoint checkpoint,DeliveryStep step,unsigned index=0)
    { return !checkpoint || checkpoint(step,index); }

    inline DeliveryResult PrepareScrapDelivery(GLInventory& source,DeliveryDraft& draft,DeliveryCheckpoint checkpoint)
    {
        // A failed new preparation must never leave an old proposal usable.
        draft.Clear();
        try
        {
            SNATIVEID scrap;
            scrap.wMainID=ScrapMain;scrap.wSubID=ScrapSub;
            const SITEM* definition=GLItemMan::GetInstance().GetItem(scrap);
            if(!definition || definition->sBasicOp.sNativeID!=scrap ||
                definition->sBasicOp.emItemType!=ITEM_MATERIALS || !definition->sBasicOp.bEnable ||
                !definition->ISPILE() || !definition->sBasicOp.wInvenSizeX || !definition->sBasicOp.wInvenSizeY ||
                ((definition->sBasicOp.dwFlags&ITEM_TIMELMT) && definition->sDrugOp.tTIME_LMT))
                return INVALID_DEFINITION;
            if(!source.GetSizeX() || !source.GetSizeY()) return INVALID_INVENTORY;

            GLInventory::CELL_MAP* original=source.GetItemList();
            unsigned available=0;
            const WORD validRows=source.GetValidCellY();
            for(GLInventory::CELL_MAP::iterator it=original->begin();it!=original->end();++it)
            {
                const SINVENITEM* item=it->second;
                if(!item || it->first.first!=item->wPosX || it->first.second!=item->wPosY ||
                    source.GetItem(item->wPosX,item->wPosY)!=item) return INVALID_INVENTORY;
                if(item->sItemCustom.sNativeID!=scrap) continue;
                const WORD count=item->sItemCustom.wTurnNum;
                if(!count || count>definition->sDrugOp.wPileNum) return INVALID_STACK;
                // Automatic handover cannot spend items in locked premium rows.
                if(unsigned(item->wPosY)+definition->sBasicOp.wInvenSizeY<=validRows && available<ScrapRequired)
                {
                    available+=count;
                    if(available>ScrapRequired) available=ScrapRequired;
                }
            }
            if(available<ScrapRequired) return INSUFFICIENT_SCRAP;
            if(!DeliveryAllowed(checkpoint,BEFORE_CLONE)) return PREPARATION_FAILED;

            std::auto_ptr<GLInventory> working(new GLInventory(source.GetSizeX(),source.GetSizeY()));
            working->SetAddLine(source.GETAddLine(),source.IsLimit());
            std::vector<DeliveryChange> changes;changes.reserve(original->size());
            unsigned copiedCount=0;
            for(GLInventory::CELL_MAP::iterator it=original->begin();it!=original->end();++it)
            {
                const SINVENITEM* item=it->second;
                if(!working->InsertItem(item->sItemCustom,item->wPosX,item->wPosY,true)) return INVALID_INVENTORY;
                SINVENITEM* copied=working->GetItem(item->wPosX,item->wPosY);
                if(!copied) return INVALID_INVENTORY;
                *copied=*item; // Includes provenance, shop and legacy auxiliary metadata.
                if(!DeliveryAllowed(checkpoint,ITEM_CLONED,++copiedCount)) return PREPARATION_FAILED;
            }
            if(!DeliveryAllowed(checkpoint,INVENTORY_CLONED)) return PREPARATION_FAILED;

            WORD needed=ScrapRequired;
            while(needed)
            {
                SINVENITEM* found=NULL;
                GLInventory::CELL_MAP* cells=working->GetItemList();
                for(GLInventory::CELL_MAP::iterator it=cells->begin();it!=cells->end();++it)
                    if(it->second && it->second->sItemCustom.sNativeID==scrap &&
                        unsigned(it->second->wPosY)+definition->sBasicOp.wInvenSizeY<=validRows)
                    { found=it->second;break; }
                if(!found || !found->sItemCustom.wTurnNum) return INVALID_INVENTORY;
                DeliveryChange change;change.before=*found;
                change.consumed=found->sItemCustom.wTurnNum<needed?found->sItemCustom.wTurnNum:needed;
                change.remaining=found->sItemCustom.wTurnNum-change.consumed;
                if(change.remaining) found->sItemCustom.wTurnNum=change.remaining;
                else if(!working->DeleteItem(found->wPosX,found->wPosY)) return INVALID_INVENTORY;
                changes.push_back(change);needed-=change.consumed;
                if(!DeliveryAllowed(checkpoint,STACK_CONSUMED,unsigned(changes.size()))) return PREPARATION_FAILED;
            }
            if(!DeliveryAllowed(checkpoint,READY_FOR_PERSISTENCE)) return PREPARATION_FAILED;
            draft.m_changes.swap(changes);draft.m_inventory.reset(working.release());
            return DELIVERY_PREPARED;
        }
        catch(const std::bad_alloc&) { return PREPARATION_FAILED; }
    }
}

#endif
