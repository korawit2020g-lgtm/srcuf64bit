#include "stdafx.h"
#include "GLGaeaServer.h"
#include "../Lib_Client/G-Logic/RanLife/RanLifeHunterLootField.h"
#include "../Lib_Client/G-Logic/RanLife/RanLifeHunterBuildField.h"
namespace {
EMSLOT ResolveWearSlot ( GLChar& actor, const SITEM& item )
    {
        if (item.sBasicOp.emItemType == ITEM_ARROW ||
            item.sBasicOp.emItemType == ITEM_BULLET) return actor.GetCurLHand();
        switch (item.sSuitOp.emSuit)
        {
        case SUIT_HEADGEAR: return SLOT_HEADGEAR;
        case SUIT_UPPER: return SLOT_UPPER;
        case SUIT_LOWER: return SLOT_LOWER;
        case SUIT_HAND: return SLOT_HAND;
        case SUIT_FOOT: return SLOT_FOOT;
        case SUIT_VEHICLE: return SLOT_VEHICLE;
        case SUIT_HANDHELD:
            return item.sBasicOp.emItemType == ITEM_SUIT ?
                actor.GetCurRHand() : actor.GetCurLHand();
        case SUIT_NECK: return SLOT_NECK;
        case SUIT_WRIST: return SLOT_WRIST;
        case SUIT_WING: return SLOT_WING;
        case SUIT_BELT: return SLOT_BELT;
        case SUIT_ACCESSORY: return SLOT_ACCESSORY;
        case SUIT_GLASSES: return SLOT_GLASSES;
        case SUIT_ARMOR: return SLOT_ARMOR;
        case SUIT_CARD: return SLOT_CARD;
        case SUIT_EARRING:
            return EMSLOT(RanLife::HunterJewelrySlot(actor,false));
        case SUIT_FINGER:
            return EMSLOT(RanLife::HunterJewelrySlot(actor,true));
        default: return SLOT_TSIZE;
        }
    }
LONGLONG EquipmentScore ( const SITEMCUSTOM& custom, const SITEM& item )
    {
        return RanLife::HunterEquipmentScore(custom,item);
    }
bool TryEquipUpgrade ( GLChar& actor )
    {
        if (actor.VALID_HOLD_ITEM() || actor.m_sCONFTING.IsCONFRONTING() ||
            actor.m_actorMove.PathIsActive() || actor.IsACTION(GLAT_ATTACK) ||
            actor.IsACTION(GLAT_SKILL) || !actor.IsACTION(GLAT_IDLE))
            return false;

        GLInventory::CELL_MAP* items = actor.m_cInventory.GetItemList();
        GLInventory::CELL_MAP_ITER current = items->begin();
        const GLInventory::CELL_MAP_ITER end = items->end();
        for (; current != end; ++current)
        {
            SINVENITEM* inventoryItem = current->second;
            if (!inventoryItem) continue;
            SITEM* item = GLItemMan::GetInstance().GetItem(
                inventoryItem->sItemCustom.sNativeID);
            if (!item) continue;

            // Ranged supplies reload through their dedicated idle adapter,
            // never through price/grade equipment upgrades.
            if (item->sBasicOp.emItemType == ITEM_ARROW ||
                item->sBasicOp.emItemType == ITEM_CHARM ||
                item->sBasicOp.emItemType == ITEM_BULLET) continue;

            const EMSLOT slot = ResolveWearSlot(actor, *item);
            if (slot >= SLOT_TSIZE ||
                !actor.CHECKSLOT_ITEM(item->sBasicOp.sNativeID, slot)) continue;
            if (inventoryItem->sItemCustom.nidDISGUISE != SNATIVEID(false))
            {
                if (!actor.ACCEPT_ITEM(inventoryItem->sItemCustom.sNativeID,
                    inventoryItem->sItemCustom.nidDISGUISE)) continue;
            }
            else if (!actor.ACCEPT_ITEM(inventoryItem->sItemCustom.sNativeID))
                continue;

            if (actor.VALID_SLOT_ITEM(slot))
            {
                const SITEMCUSTOM& equipped = actor.GET_SLOT_ITEM(slot);
                SITEM* equippedItem = GLItemMan::GetInstance().GetItem(
                    equipped.sNativeID);
                if (equippedItem)
                {
                    const DWORD candidateTier=slot==actor.GetCurRHand() ?
                        RanLife::HunterWeaponSupportTier(actor,int(item->sSuitOp.emAttack)) : 0;
                    const DWORD equippedTier=slot==actor.GetCurRHand() ?
                        RanLife::HunterWeaponSupportTier(actor,int(equippedItem->sSuitOp.emAttack)) : 0;
                    if (equippedTier>candidateTier || (equippedTier==candidateTier &&
                        EquipmentScore(equipped,*equippedItem)>=EquipmentScore(inventoryItem->sItemCustom,*item)))
                        continue;
                }
            }

            // A native swap can return the old (larger) item on the cursor.
            // Prove it fits after removing the candidate before changing wear.
            if (actor.VALID_SLOT_ITEM(slot))
            {
                SITEM* previous=actor.GET_SLOT_ITEMDATA(slot);
                if (!previous) continue;
                GLInventory space;space.Assign(actor.m_cInventory);
                space.DeleteItem(inventoryItem->wPosX,inventoryItem->wPosY);
                WORD x=0,y=0;
                if (!space.FindInsrtable(previous->sBasicOp.wInvenSizeX,
                    previous->sBasicOp.wInvenSizeY,x,y)) continue;
            }
            GLMSG::SNETPC_REQ_INVEN_TO_WEAR request;
            request.wPosX = inventoryItem->wPosX;
            request.wPosY = inventoryItem->wPosY;
            request.emSlot = slot;
            const SITEMCUSTOM candidate = inventoryItem->sItemCustom;
            actor.MsgProcess((NET_MSG_GENERIC*)&request);
            // A failed wear can leave the item on the cursor. Restore it before
            // the next maintenance pass so one rejected item cannot block all
            // later box, potion and equipment actions.
            if (actor.VALID_HOLD_ITEM())
            {
                SITEM* held=actor.GET_SLOT_ITEMDATA(SLOT_HOLD);
                WORD x=request.wPosX,y=request.wPosY;
                if (held && (actor.m_cInventory.IsInsertable(held->sBasicOp.wInvenSizeX,
                    held->sBasicOp.wInvenSizeY,x,y) || actor.m_cInventory.FindInsrtable(
                    held->sBasicOp.wInvenSizeX,held->sBasicOp.wInvenSizeY,x,y)))
                {
                    GLMSG::SNETPC_REQ_HOLD_TO_INVEN restore;
                    restore.wPosX=x;restore.wPosY=y;
                    actor.MsgProcess((NET_MSG_GENERIC*)&restore);
                }
            }
            return actor.VALID_SLOT_ITEM(slot) &&
                !memcmp(&actor.GET_SLOT_ITEM(slot),&candidate,sizeof(candidate));
        }
        return false;
    }
}