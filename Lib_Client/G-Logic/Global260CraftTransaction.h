#ifndef GLOBAL260_CRAFT_TRANSACTION_H_
#define GLOBAL260_CRAFT_TRANSACTION_H_
#include "Global260CraftInventory.h"
#include <new>
#include <cstring>
#include <vector>

// A server-thread memory transaction only. Durable crash recovery is separate.
namespace Global260Craft
{
    enum Step { CLONED, RESULT_INSERT, CONSUMED, COMMIT_READY, ROLLED };
    typedef bool (*Checkpoint)(Step,unsigned);
    typedef bool (*Roll)(DWORD);
    typedef bool (*PrepareOutput)(SITEMCUSTOM&);
    struct Change
    {
        SINVENITEM before;
        WORD consumed;
        WORD remaining;
    };
    struct Outcome
    {
        std::vector<Change> changes;
        SINVENITEM inserted;
        LONGLONG goldBefore,goldAfter;
        bool succeeded;
        Outcome():goldBefore(0),goldAfter(0),succeeded(false) {}
    };

    inline bool Allowed(Checkpoint checkpoint,Step step,unsigned index=0)
    { return !checkpoint || checkpoint(step,index); }

    inline bool Commit(const ITEM_MIX& recipe,GLInventory& inventory,LONGLONG& gold,WORD level,
        const SITEMCUSTOM& output,const SINVENITEM* const* selected,Outcome& outcome,Checkpoint checkpoint=NULL,
        bool forcedSuccess=true,Roll roll=NULL,PrepareOutput prepareOutput=NULL)
    {
        // No messages, tracking requests or mutation of live inventory before swap.
        try
        {
            const SITEM* definitions[ITEMMIX_ITEMNUM]={0};
            const SITEMCUSTOM* inputs[ITEMMIX_ITEMNUM]={0};DWORD counts[ITEMMIX_ITEMNUM]={0};
            SITEM* result=GLItemMan::GetInstance().GetItem(recipe.sResultItem.sNID);
            for(int i=0;i<ITEMMIX_ITEMNUM;++i)
            {
                SNATIVEID id=recipe.sMeterialItem[i].sNID;
                if(id==SNATIVEID(false)) { if(selected && selected[i]) return false;continue; }
                SITEM* definition=GLItemMan::GetInstance().GetItem(id);definitions[i]=definition;
                if(!definition) return false;
                const SINVENITEM* item=selected ? selected[i] :
                    (definition->ISPILE() ? inventory.FindItem(id) : ItemCompoundMaterial::FindSingle(inventory,id));
                if(item && inventory.GetItem(item->wPosX,item->wPosY)!=item) return false;
                if(item) inputs[i]=&item->sItemCustom;
                counts[i]=selected ? (item ? item->sItemCustom.wTurnNum : 0) :
                    (definition->ISPILE() ? inventory.CountTurnItem(id) : ItemCompoundMaterial::CountSingle(inventory,id));
            }
            if(!DefinitionValid(recipe,result,definitions)) return false;
            WORD x=0,y=0;
            const bool space=result->sBasicOp.wInvenSizeX<=inventory.GetSizeX() &&
                result->sBasicOp.wInvenSizeY<=inventory.GetSizeY() &&
                inventory.FindInsrtable(result->sBasicOp.wInvenSizeX,result->sBasicOp.wInvenSizeY,x,y)!=FALSE;
            if(Validate(recipe,result,definitions,inputs,counts,selected!=NULL,level,gold,space,1)!=OK ||
                output.sNativeID!=recipe.sResultItem.sNID || !Pristine(output,*result)) return false;

            GLInventory working(inventory.GetSizeX(),inventory.GetSizeY());
            working.SetAddLine(inventory.GETAddLine(),inventory.IsLimit());
            GLInventory::CELL_MAP* original=inventory.GetItemList();
            for(GLInventory::CELL_MAP::iterator it=original->begin();it!=original->end();++it)
            {
                const SINVENITEM* item=it->second;
                if(!item || !working.InsertItem(item->sItemCustom,item->wPosX,item->wPosY,true)) return false;
                SINVENITEM* copied=working.GetItem(item->wPosX,item->wPosY);
                if(!copied) return false;
                // Preserve all auxiliary metadata, including shop fields and legacy disguise bytes.
                *copied=*item;
            }
            if(!Allowed(checkpoint,CLONED)) return false;
            // The server supplies the only live RNG call. Invalid requests and
            // clone failures do not roll; deterministic tests can force either outcome.
            const bool succeeded=roll ? roll(recipe.dwRate) : forcedSuccess;
            if(!Allowed(checkpoint,ROLLED)) return false;
            if(succeeded && (!Allowed(checkpoint,RESULT_INSERT) || !working.InsertItem(output,x,y))) return false;
            Outcome pending;pending.changes.reserve(original->size());
            pending.succeeded=succeeded;pending.goldBefore=gold;pending.goldAfter=gold-recipe.dwPrice;
            if(succeeded)
            {
                SINVENITEM* inserted=working.GetItem(x,y);if(!inserted) return false;
                inserted->wItemPrice=0;inserted->wItemStock=0;inserted->wItemCtg=0;
                inserted->wCurrency=0;inserted->wDiscount=0;inserted->wBackX=0;inserted->wBackY=0;
                std::memset(inserted->szPurKey,0,sizeof(inserted->szPurKey));
                pending.inserted=*inserted;
            }

            for(int i=0;i<ITEMMIX_ITEMNUM;++i)
            {
                if(recipe.sMeterialItem[i].sNID==SNATIVEID(false)) continue;
                if(!succeeded && recipe.sMeterialItem[i].bKeepOnFail) continue;
                WORD needed=recipe.sMeterialItem[i].nNum;
                while(needed)
                {
                    SINVENITEM* found=NULL;
                    if(selected) found=working.GetItem(selected[i]->wPosX,selected[i]->wPosY);
                    else
                    {
                        GLInventory::CELL_MAP* cells=working.GetItemList();
                        for(GLInventory::CELL_MAP::iterator it=cells->begin();it!=cells->end();++it)
                            if(it->second && it->second->sItemCustom.sNativeID==recipe.sMeterialItem[i].sNID &&
                                it->second->sItemCustom.wTurnNum &&
                                (definitions[i]->sBasicOp.emItemType!=ITEM_SUIT || Pristine(it->second->sItemCustom,*definitions[i])))
                            {found=it->second;break;}
                    }
                    if(!found || found->sItemCustom.sNativeID!=recipe.sMeterialItem[i].sNID || !found->sItemCustom.wTurnNum) return false;
                    Change change;change.before=*found;
                    change.consumed=found->sItemCustom.wTurnNum<needed ? found->sItemCustom.wTurnNum : needed;
                    change.remaining=found->sItemCustom.wTurnNum-change.consumed;
                    if(change.remaining) found->sItemCustom.wTurnNum=change.remaining;
                    else if(!working.DeleteItem(found->wPosX,found->wPosY)) return false;
                    pending.changes.push_back(change);needed-=change.consumed;
                    if(!Allowed(checkpoint,CONSUMED,unsigned(pending.changes.size()))) return false;
                }
            }
            if(!Allowed(checkpoint,COMMIT_READY)) return false;
            if(succeeded && prepareOutput)
            {
                SINVENITEM* inserted=working.GetItem(x,y);
                if(!inserted || !prepareOutput(inserted->sItemCustom) ||
                    inserted->sItemCustom.sNativeID!=recipe.sResultItem.sNID ||
                    !Pristine(inserted->sItemCustom,*result)) return false;
                pending.inserted=*inserted;
            }
            // Populate outgoing data first; the commit itself allocates nothing.
            outcome.changes.swap(pending.changes);outcome.inserted=pending.inserted;
            outcome.goldBefore=pending.goldBefore;outcome.goldAfter=pending.goldAfter;
            outcome.succeeded=pending.succeeded;
            inventory.SwapContents(working);
            gold=outcome.goldAfter;
            return true;
        }
        catch(const std::bad_alloc&) { return false; }
    }
}
#endif
