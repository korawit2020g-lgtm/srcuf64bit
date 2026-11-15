// Include once at global scope after Field/item APIs and before maintenance.
#include "RanLifeHunterLootField.h"
#include "RanLifeHunterLootPolicy.h"
#include "RanLifeHunterBuildField.h"
#include "RanLifeHunterStateField.h"
#include "RanLifeSupplyField.h"
#include "RanLifeTownField.h"
#include "RanLifePotionRecoveryField.h"
#include <string.h>
#include <float.h>
namespace RanLife
{
    namespace HunterLootDetail
    {
        struct Runtime
        {
            const GLChar* actor;DWORD gaea,generation,map,nextPickup,nextUpgrade,started;
            DWORD target;char lease[37];bool moving,repair,coinFirst;
            SITEMCUSTOM item,original,material;Point origin;
            EMSLOT slot;WORD restoreX,restoreY;
            Runtime():actor(NULL),gaea(GAEAID_NULL),generation(0),map(0),nextPickup(0),
                nextUpgrade(0),started(0),target(GAEAID_NULL),moving(false),repair(false),coinFirst(true),
                slot(SLOT_TSIZE),restoreX(0),restoreY(0){lease[0]=0;}
        };
        static Runtime states[450];
        inline bool Due(DWORD now,DWORD at){return DWORD(now-at)<0x80000000U;}
        inline bool SamePhysical(const SITEMCUSTOM& a,const SITEMCUSTOM& b)
        {
            return a.sNativeID==b.sNativeID && a.cGenType==b.cGenType &&
                a.cFieldID==b.cFieldID && a.cChnID==b.cChnID &&
                a.lnGenNum==b.lnGenNum && a.tBORNTIME==b.tBORNTIME &&
                a.dwPetID==b.dwPetID && a.dwVehicleID==b.dwVehicleID && a.nidDISGUISE==b.nidDISGUISE;
        }
        inline bool Owned(GLGaeaServer& field,GLChar& actor)
        {
            const DWORD user=actor.GetRanLifeUserNum();const char* lease=actor.GetRanLifeLeaseToken();
            const HuntDeployment* deployment=field.GetRanLifeDeployment(user);
            return actor.IsRanLifePersistent() && user>=20050U && user<=20499U &&
                user==actor.m_dwCharID && user==actor.GetUserID() && lease &&
                memchr(lease,0,37) && strlen(lease)==36 &&
                actor.GetRanLifeFieldServer()==&field && actor.m_pLandMan &&
                field.GetCharID(user)==&actor && field.GetChar(actor.m_dwGaeaID)==&actor &&
                field.GetByMapID(actor.m_sMapID)==actor.m_pLandMan &&
                GetTownRole(actor)==TOWN_HUNTER && deployment && deployment->active &&
                deployment->map==actor.m_sMapID.dwID && field.IsRanLifeHuntEnabled(user) &&
                !field.IsReserveServerStop() && !field.m_bEmptyMsg && HasHunterFieldStateBinding(actor) &&
                !IsHunterPotionRecoveryUncertain(actor);
        }
        inline bool Safe(GLChar& actor)
        {
            return actor.IsSTATE(EM_GETVA_AFTER) && !actor.IsSTATE(EM_REQ_LOGOUT) &&
                !actor.IsSTATE(EM_ACT_DIE) && !actor.IsSTATE(EM_ACT_WAITING) &&
                actor.IsValidBody() && actor.m_sHP.wNow && !actor.IsServerAFK() &&
                !actor.m_bPassenger && !actor.m_bVehicle && !actor.m_bSTATE_STUN &&
                !actor.m_sTrade.Valid() && !actor.m_sPMarket.IsOpen() &&
                !actor.m_sCONFTING.IsCONFRONTING() && actor.CanRunRanLifeHunt() &&
                !IsCommerceBusy(actor) && !IsHunterSupplyBusy(actor);
        }
        inline EMSLOT WearSlot(GLChar& actor,const SITEM& item)
        {
            if(item.sBasicOp.emItemType!=ITEM_SUIT)return SLOT_TSIZE;
            switch(item.sSuitOp.emSuit)
            {
            case SUIT_HEADGEAR:return SLOT_HEADGEAR;
            case SUIT_UPPER:return SLOT_UPPER;case SUIT_LOWER:return SLOT_LOWER;
            case SUIT_HAND:return SLOT_HAND;case SUIT_FOOT:return SLOT_FOOT;
            case SUIT_HANDHELD:return actor.GetCurRHand();
            case SUIT_NECK:return SLOT_NECK;case SUIT_WRIST:return SLOT_WRIST;
            case SUIT_WING:return SLOT_WING;case SUIT_BELT:return SLOT_BELT;
            case SUIT_ACCESSORY:return SLOT_ACCESSORY;case SUIT_GLASSES:return SLOT_GLASSES;
            case SUIT_ARMOR:return SLOT_ARMOR;case SUIT_CARD:return SLOT_CARD;
            case SUIT_EARRING:return EMSLOT(HunterJewelrySlot(actor,false));
            case SUIT_FINGER:return EMSLOT(HunterJewelrySlot(actor,true));
            default:return SLOT_TSIZE;
            }
        }
        inline bool Gear(GLChar& actor,const SITEMCUSTOM& custom,SITEM*& item)
        {
            item=GLItemMan::GetInstance().GetItem(custom.sNativeID);
            if(!item || item->sBasicOp.emItemType!=ITEM_SUIT || item->IsTIMELMT())return false;
            const EMSLOT slot=WearSlot(actor,*item);
            if(slot>=SLOT_TSIZE || !actor.CHECKSLOT_ITEM(custom.sNativeID,slot))return false;
            if(custom.nidDISGUISE!=SNATIVEID(false))
                return actor.ACCEPT_ITEM(custom.sNativeID,custom.nidDISGUISE)!=FALSE;
            return actor.ACCEPT_ITEM(custom.sNativeID)!=FALSE;
        }
        inline bool HighGear(const SITEM& item)
        {return item.sBasicOp.wReqLevelDW>=110 && item.sBasicOp.wReqLevelDW<=135;}
        inline bool GrindMatches(const SITEMCUSTOM& custom,const SITEM& gear,const SITEM& stone)
        {
            const EMGRINDING_TYPE type=stone.sGrindingOp.emTYPE;
            if(stone.sBasicOp.emItemType!=ITEM_GRINDING || gear.sBasicOp.emItemType!=ITEM_SUIT ||
                !HighGear(gear) || !gear.sSuitOp.wReModelNum || type<=EMGRINDING_NONE || type>=EMGRINDING_NSIZE)return false;
            const bool armor=gear.sSuitOp.gdDamage==GLPADATA(0,0);
            if(stone.sGrindingOp.emCLASS!=(armor?EMGRINDING_CLASS_CLOTH:EMGRINDING_CLASS_ARM))return false;
            if((type==EMGRINDING_DAMAGE && armor) || (type==EMGRINDING_DEFENSE && !armor))return false;
            const DWORD grade=custom.GETGRADE(type);
            const bool elemental=type!=EMGRINDING_DAMAGE && type!=EMGRINDING_DEFENSE;
            const DWORD cap=HunterLootGradeCap(elemental,elemental?GLCONST_CHAR::wGRADE_MAX_REGI:GLCONST_CHAR::wGRADE_MAX);
            if(grade>=cap)return false;
            if(grade>=GRADE_HIGH && stone.sGrindingOp.emLEVEL!=EMGRINDING_LEVEL_TOP)return false;
            if(grade>=GRADE_NORMAL && stone.sGrindingOp.emLEVEL<EMGRINDING_LEVEL_HIGH)return false;
            return true;
        }
        inline SINVENITEM* FindPhysical(GLChar& actor,const SITEMCUSTOM& item)
        {
            GLInventory::CELL_MAP* items=actor.m_cInventory.GetItemList();
            for(GLInventory::CELL_MAP_ITER i=items->begin();i!=items->end();++i)
                if(i->second && SamePhysical(i->second->sItemCustom,item))return i->second;
            return NULL;
        }
        inline bool RestoreHold(GLChar& actor,WORD x,WORD y)
        {
            if(!actor.VALID_HOLD_ITEM())return true;
            SITEM* item=actor.GET_SLOT_ITEMDATA(SLOT_HOLD);if(!item)return false;
            if(!actor.m_cInventory.IsInsertable(item->sBasicOp.wInvenSizeX,item->sBasicOp.wInvenSizeY,x,y) && !actor.m_cInventory.FindInsrtable(
                item->sBasicOp.wInvenSizeX,item->sBasicOp.wInvenSizeY,x,y))return false;
            GLMSG::SNETPC_REQ_HOLD_TO_INVEN restore;restore.wPosX=x;restore.wPosY=y;
            actor.MsgProcess((NET_MSG_GENERIC*)&restore);
            return !actor.VALID_HOLD_ITEM();
        }
        inline bool Rewear(GLChar& actor,const SITEMCUSTOM& original,EMSLOT slot)
        {
            if(actor.VALID_HOLD_ITEM())return false;
            SINVENITEM* target=FindPhysical(actor,original);if(!target)return true; // Native failure may destroy it.
            if(actor.VALID_SLOT_ITEM(slot))return true;
            const WORD x=target->wPosX,y=target->wPosY;
            GLMSG::SNETPC_REQ_INVEN_TO_WEAR wear;wear.emSlot=slot;wear.wPosX=x;wear.wPosY=y;
            actor.MsgProcess((NET_MSG_GENERIC*)&wear);
            return RestoreHold(actor,x,y);
        }
        inline bool Recover(GLChar& actor,Runtime& state)
        {
            if(!state.repair)return false;
            if(!actor.IsACTION(GLAT_IDLE) || actor.m_actorMove.PathIsActive())return true;
            if(actor.VALID_HOLD_ITEM())
            {
                const SITEMCUSTOM& held=actor.GET_HOLD_ITEM();
                if(!SamePhysical(held,state.material) && !SamePhysical(held,state.original))
                {state.repair=false;return false;} // Never move an unrelated held item.
                if(!RestoreHold(actor,state.restoreX,state.restoreY))return true;
            }
            if(!Rewear(actor,state.original,state.slot))return true;
            state.repair=false;return true;
        }
        inline bool Upgrade(GLGaeaServer& field,GLChar& actor,DWORD now,Runtime& state)
        {
            if(!Due(now,state.nextUpgrade) || actor.VALID_HOLD_ITEM() ||
                !actor.IsACTION(GLAT_IDLE) || actor.m_actorMove.PathIsActive())return false;
            state.nextUpgrade=now+30000U;
            const EMSLOT slots[]={actor.GetCurRHand(),SLOT_UPPER,SLOT_LOWER,SLOT_HEADGEAR,SLOT_HAND,SLOT_FOOT};
            GLInventory::CELL_MAP* items=actor.m_cInventory.GetItemList();
            for(unsigned s=0;s<sizeof(slots)/sizeof(slots[0]);++s)
            {
                if(!actor.VALID_SLOT_ITEM(slots[s]))continue;
                const SITEMCUSTOM original=actor.GET_SLOT_ITEM(slots[s]);SITEM* gear=NULL;
                if(!Gear(actor,original,gear) || !HighGear(*gear))continue;
                SINVENITEM* material=NULL;
                for(GLInventory::CELL_MAP_ITER i=items->begin();i!=items->end();++i)
                {
                    SINVENITEM* entry=i->second;if(!entry || !entry->sItemCustom.wTurnNum)continue;
                    SITEM* stone=GLItemMan::GetInstance().GetItem(entry->sItemCustom.sNativeID);
                    if(stone && GrindMatches(original,*gear,*stone) && !actor.IsCoolTime(stone->sBasicOp.sNativeID))
                    {material=entry;break;}
                }
                if(!material)continue;
                WORD freeX=0,freeY=0;
                if(!actor.m_cInventory.FindInsrtable(gear->sBasicOp.wInvenSizeX,gear->sBasicOp.wInvenSizeY,freeX,freeY))continue;
                const WORD mx=material->wPosX,my=material->wPosY;const SITEMCUSTOM stoneBefore=material->sItemCustom;
                state.repair=true;state.original=original;state.material=stoneBefore;
                state.slot=slots[s];state.restoreX=mx;state.restoreY=my;
                field.StopRanLifeHunt(actor.m_dwCharID);actor.StopRanLifeCombat();
                GLMSG::SNETPC_REQ_WEAR_TO_INVEN unwear;unwear.emSlot=slots[s];
                actor.MsgProcess((NET_MSG_GENERIC*)&unwear);
                if(actor.VALID_HOLD_ITEM())
                {
                    GLMSG::SNETPC_REQ_HOLD_TO_SLOT restore;restore.emSlot=slots[s];
                    actor.MsgProcess((NET_MSG_GENERIC*)&restore);
                    state.restoreX=freeX;state.restoreY=freeY;Recover(actor,state);return true;
                }
                SINVENITEM* target=FindPhysical(actor,original);
                material=actor.m_cInventory.GetItem(mx,my);
                if(!target || !material || memcmp(&material->sItemCustom,&stoneBefore,sizeof(stoneBefore)))
                {Recover(actor,state);return true;}
                const WORD tx=target->wPosX,ty=target->wPosY;
                GLMSG::SNETPC_REQ_INVEN_TO_HOLD hold;hold.wPosX=mx;hold.wPosY=my;
                actor.MsgProcess((NET_MSG_GENERIC*)&hold);
                if(actor.VALID_HOLD_ITEM() && !memcmp(&actor.GET_HOLD_ITEM(),&stoneBefore,sizeof(stoneBefore)))
                {
                    GLMSG::SNET_INVEN_GRINDING grind;grind.wPosX=tx;grind.wPosY=ty;
                    actor.MsgReqInvenGrinding((NET_MSG_GENERIC*)&grind);
                }
                const bool restored=RestoreHold(actor,mx,my);
                if(restored)Recover(actor,state);
                actor.SetInventoryDirty();
                CConsoleMessage::GetInstance()->Write("RanLife loot upgrade: user=%u slot=%u stone=%u/%u result=%s",
                    actor.GetRanLifeUserNum(),DWORD(slots[s]),DWORD(stoneBefore.sNativeID.wMainID),
                    DWORD(stoneBefore.sNativeID.wSubID),restored?"native-attempt":"hold-restore-required");
                return true;
            }
            return false;
        }
        inline DWORD Priority(const SITEM& item)
        {
            if(item.sBasicOp.emItemType==ITEM_SUIT && HighGear(item))return 4;
            if(item.sBasicOp.emItemType==ITEM_GRINDING)return 3;
            if(item.sBasicOp.emItemType==ITEM_CURE)return 2;
            return 1;
        }
        inline bool ValidDrop(GLChar& actor,PITEMDROP drop)
        {
            if(!drop || drop->dwGlobID>=MAXITEM || drop->sMapID!=actor.m_sMapID ||
                actor.m_pLandMan->GetItem(drop->dwGlobID)!=drop ||
                !drop->IsTakeItem(actor.m_dwPartyID,actor.m_dwGaeaID) ||
                !Point(drop->vPos.x,drop->vPos.y,drop->vPos.z).IsValid())return false;
            SITEM* item=GLItemMan::GetInstance().GetItem(drop->sItemCustom.sNativeID);
            return item && (item->sBasicOp.emItemType==ITEM_QITEM || actor.IsInsertToInven(drop));
        }
        inline void StopMove(GLChar& actor,Runtime& state,DWORD now)
        {if(state.moving)actor.StopRanLifeMove();state.moving=false;state.target=GAEAID_NULL;state.nextPickup=now+1000U;}
        inline bool TakeMoney(GLGaeaServer& field,GLChar& actor,LANDQUADNODE* head)
        {
            // Coin work has its own small budget. Rejected inventory drops
            // must not consume the opportunity to collect native currency.
            const float reach=float(actor.GetBodyRadius()+20);DWORD nodes=0,candidates=0;
            for(LANDQUADNODE* node=head;node && nodes<16U && candidates<32U;node=node->pFindNext,++nodes)
            {
                if(!node->pData)continue;
                for(MONEYDROPNODE* n=node->pData->m_MoneyList.m_pHead;n && candidates<32U;n=n->pNext,++candidates)
                {
                    PMONEYDROP coin=n->Data;
                    if(!coin || coin->dwGlobID>=MAXMONEY || coin->sMapID!=actor.m_sMapID ||
                        actor.m_pLandMan->GetMoney(coin->dwGlobID)!=coin || coin->lnAmount<=0 ||
                        !coin->IsTakeItem(actor.m_dwPartyID,actor.m_dwGaeaID))continue;
                    const Point position(coin->vPos.x,coin->vPos.y,coin->vPos.z);
                    if(!position.IsValid() || position.DistanceSquared(Point(actor.m_vPos.x,actor.m_vPos.y,actor.m_vPos.z))>reach*reach ||
                        actor.m_pLandMan->IsLayerSimpleCollision(actor.m_vPos,coin->vPos))continue;
                    const DWORD id=coin->dwGlobID;
                    field.StopRanLifeHunt(actor.m_dwCharID);actor.StopRanLifeCombat();
                    GLMSG::SNETPC_REQ_FIELD_TO_INVEN take;take.emCrow=CROW_MONEY;take.dwID=id;take.bPet=false;
                    actor.MsgProcess((NET_MSG_GENERIC*)&take);return true;
                }
            }
            return false;
        }
    }

    __int64 HunterEquipmentScore(const SITEMCUSTOM& custom,const SITEM& item)
    {
        const GLPADATA damage=custom.GETDAMAGE();
        const float hp=custom.GETINCHP();
        const __int64 percent=!_finite(double(hp)) || hp<=0.0f?0:hp>=100.0f?10000:__int64(hp*100.0f);
        return HunterLootEquipmentRank(item.sBasicOp.wReqLevelDW,
            __int64(damage.wLow)+damage.wHigh,custom.GETMaDAMAGE(),custom.GETDEFENSE(),
            custom.GETADDHP(),percent,__int64(custom.GETHITRATE())+custom.GETAVOIDRATE(),
            __int64(custom.GETRESIST_FIRE())+custom.GETRESIST_ICE()+custom.GETRESIST_ELEC()+custom.GETRESIST_POISON()+custom.GETRESIST_SPIRIT());
    }

    unsigned HunterJewelrySlot(GLChar& actor,bool ring)
    {
        const EMSLOT right=ring?SLOT_RFINGER:SLOT_REARRING,left=ring?SLOT_LFINGER:SLOT_LEARRING;
        if(!actor.VALID_SLOT_ITEM(right))return unsigned(right);
        if(!actor.VALID_SLOT_ITEM(left))return unsigned(left);
        SITEM* rightItem=actor.GET_SLOT_ITEMDATA(right);SITEM* leftItem=actor.GET_SLOT_ITEMDATA(left);
        if(!rightItem)return unsigned(right);
        if(!leftItem)return unsigned(left);
        return HunterEquipmentScore(actor.GET_SLOT_ITEM(right),*rightItem)<=
            HunterEquipmentScore(actor.GET_SLOT_ITEM(left),*leftItem)?unsigned(right):unsigned(left);
    }

    bool HunterKeepLoot(GLChar& actor,const SITEMCUSTOM& custom)
    {
        SITEM* item=GLItemMan::GetInstance().GetItem(custom.sNativeID);if(!item)return true;
        if(item->sBasicOp.emItemType==ITEM_GRINDING)
        {
            const EMSLOT slots[]={actor.GetCurRHand(),SLOT_UPPER,SLOT_LOWER,SLOT_HEADGEAR,SLOT_HAND,SLOT_FOOT};
            for(unsigned i=0;i<sizeof(slots)/sizeof(slots[0]);++i)
            {
                SITEM* gear=actor.GET_SLOT_ITEMDATA(slots[i]);
                if(gear && HunterLootDetail::GrindMatches(actor.GET_SLOT_ITEM(slots[i]),*gear,*item))return true;
            }
        }
        SITEM* gear=NULL;
        if(!HunterLootDetail::Gear(actor,custom,gear))return false;
        const EMSLOT slot=HunterLootDetail::WearSlot(actor,*gear);
        if(!actor.VALID_SLOT_ITEM(slot))return true;
        SITEM* worn=actor.GET_SLOT_ITEMDATA(slot);if(!worn)return true;
        if(slot==actor.GetCurRHand())
        {
            const DWORD candidate=HunterWeaponSupportTier(actor,int(gear->sSuitOp.emAttack));
            const DWORD current=HunterWeaponSupportTier(actor,int(worn->sSuitOp.emAttack));
            if(candidate!=current)return candidate>current;
        }
        return HunterEquipmentScore(custom,*gear)>HunterEquipmentScore(actor.GET_SLOT_ITEM(slot),*worn);
    }

    bool MaintainHunterLoot(GLGaeaServer& field,GLChar& actor,unsigned long now)
    {
        using namespace HunterLootDetail;
        const DWORD user=actor.GetRanLifeUserNum();
        if(user<20050U || user>20499U)return false;
        Runtime& state=states[user-20050U];
        if(!Owned(field,actor))
        {const char* lease=actor.GetRanLifeLeaseToken();
            if(state.actor==&actor && state.gaea==actor.m_dwGaeaID && lease &&
                memchr(lease,0,37) && !strcmp(state.lease,lease) && state.moving)StopMove(actor,state,now);
            return false;}
        if(state.actor!=&actor || state.gaea!=actor.m_dwGaeaID || strcmp(state.lease,actor.GetRanLifeLeaseToken()))
        {state=Runtime();state.actor=&actor;state.gaea=actor.m_dwGaeaID;state.nextPickup=now;state.nextUpgrade=now;
            StringCchCopyA(state.lease,37,actor.GetRanLifeLeaseToken());}
        if(state.moving)
        {
            if(state.generation!=HunterFieldStateGeneration(actor) || state.map!=actor.m_sMapID.dwID ||
                !Safe(actor) || now-state.started>=5000U ||
                Point(actor.m_vPos.x,actor.m_vPos.y,actor.m_vPos.z).DistanceSquared(state.origin)>10000.0f)
            {StopMove(actor,state,now);return true;}
            PITEMDROP drop=actor.m_pLandMan->GetItem(state.target);
            if(!ValidDrop(actor,drop) || memcmp(&drop->sItemCustom,&state.item,sizeof(state.item)))
            {StopMove(actor,state,now);return true;}
            const float distance=Point(actor.m_vPos.x,actor.m_vPos.y,actor.m_vPos.z).DistanceSquared(
                Point(drop->vPos.x,drop->vPos.y,drop->vPos.z));
            const float reach=float(actor.GetBodyRadius()+20);
            if(distance<=reach*reach)
            {
                const DWORD id=drop->dwGlobID;StopMove(actor,state,now);
                GLMSG::SNETPC_REQ_FIELD_TO_INVEN take;take.emCrow=CROW_ITEM;take.dwID=id;take.bPet=false;
                actor.MsgProcess((NET_MSG_GENERIC*)&take);return true;
            }
            if(!actor.m_actorMove.PathIsActive()){StopMove(actor,state,now);return true;}
            return true;
        }
        if(!Safe(actor))return false;
        if(state.repair)return Recover(actor,state);
        if(actor.VALID_HOLD_ITEM() || !(actor.IsACTION(GLAT_IDLE) || actor.IsACTION(GLAT_ATTACK)) ||
            actor.m_actorMove.PathIsActive())return false;
        if(!Due(now,state.nextPickup))return Upgrade(field,actor,now,state);
        state.nextPickup=now+1000U;
        if(!actor.m_pLandMan->GetLandTree())return Upgrade(field,actor,now,state);
        const int radius=80,x=int(actor.m_vPos.x),z=int(actor.m_vPos.z);
        BOUDRECT rect(x+radius,z+radius,x-radius,z-radius);LANDQUADNODE* head=NULL;
        actor.m_pLandMan->GetLandTree()->FindNodes(rect,actor.m_pLandMan->GetLandTree()->GetRootNode(),&head);
        const bool coinFirst=state.coinFirst;state.coinFirst=!state.coinFirst;
        if(coinFirst && TakeMoney(field,actor,head))return true;
        PITEMDROP selected=NULL;DWORD nodes=0,candidates=0,bestPriority=0;float bestDistance=6400.0f;
        for(LANDQUADNODE* node=head;node && nodes<16U && candidates<64U;node=node->pFindNext,++nodes)
        {
            if(!node->pData)continue;
            for(ITEMDROPNODE* n=node->pData->m_ItemList.m_pHead;n && candidates<64U;n=n->pNext,++candidates)
            {
                PITEMDROP drop=n->Data;if(!ValidDrop(actor,drop))continue;
                const Point position(drop->vPos.x,drop->vPos.y,drop->vPos.z);
                const float distance=position.DistanceSquared(Point(actor.m_vPos.x,actor.m_vPos.y,actor.m_vPos.z));
                if(distance>6400.0f || actor.m_pLandMan->IsLayerSimpleCollision(actor.m_vPos,drop->vPos))continue;
                SITEM* item=GLItemMan::GetInstance().GetItem(drop->sItemCustom.sNativeID);const DWORD priority=Priority(*item);
                if(!selected || priority>bestPriority || (priority==bestPriority && distance<bestDistance))
                {selected=drop;bestPriority=priority;bestDistance=distance;}
            }
        }
        if(!selected)
        {
            if(!coinFirst && TakeMoney(field,actor,head))return true;
            return Upgrade(field,actor,now,state);
        }
        const DWORD id=selected->dwGlobID;const float reach=float(actor.GetBodyRadius()+20);
        if(bestDistance<=reach*reach)
        {
            field.StopRanLifeHunt(actor.m_dwCharID);actor.StopRanLifeCombat();
            GLMSG::SNETPC_REQ_FIELD_TO_INVEN take;take.emCrow=CROW_ITEM;take.dwID=id;take.bPet=false;
            actor.MsgProcess((NET_MSG_GENERIC*)&take);return true;
        }
        if(DWORD(actor.m_sHP.wNow)*100U<DWORD(actor.m_sHP.wMax)*50U)return false;
        state.item=selected->sItemCustom;state.target=id;state.map=actor.m_sMapID.dwID;
        state.generation=HunterFieldStateGeneration(actor);state.started=now;
        state.origin=Point(actor.m_vPos.x,actor.m_vPos.y,actor.m_vPos.z);
        field.StopRanLifeHunt(actor.m_dwCharID);actor.StopRanLifeCombat();
        if(!actor.BeginRanLifeMove(selected->vPos,TRUE)){state.target=GAEAID_NULL;return false;}
        state.moving=true;return true;
    }
}
