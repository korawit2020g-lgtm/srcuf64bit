// Included once by RanLifeIntegratedField.cpp after its GL headers.
#include "RanLifeCommercePolicy.h"
#include "RanLifeSupplyField.h"
#include "RanLifeHunterLootField.h"
#include "RanLifeCommerceStockField.h"
#include "RanLifePotionRecoveryField.h"
#include "RanLifePartyBuffField.h"
#include "RanLifeMobSkillCastField.h"
#include "../GLContrlTradeMsg.h"
#include "../GLContrlMsg.h"
#include <string.h>

namespace RanLife
{
    namespace CommerceDetail
    {
        struct Transfer
        {
            DWORD hunter, hunterGaea, shop, shopGaea, started, nextSave,hunterMap,shopMap;
            WORD x,y;
            BYTE phase; // 0 empty, 1 canonical trade wait, 2 committed/save retry.
            SITEMCUSTOM item;
            Transfer() : hunter(0),hunterGaea(GAEAID_NULL),shop(0),shopGaea(GAEAID_NULL),
                started(0),nextSave(0),hunterMap(0),shopMap(0),x(0),y(0),phase(0) {}
        };

        struct State
        {
            Transfer transfer;
            DWORD nextTick, nextTransfer, hunterCursor, shopCursor, maintainCursor;
            DWORD shopSaveDue[25];
            CommerceChatGate actorChat[500], globalChat, globalResponse;
            DWORD responseActor,responseGaea,responseAt;
            bool halted,tickArmed;
            State() : nextTick(0),nextTransfer(0),hunterCursor(0),shopCursor(0),
                maintainCursor(0),responseActor(0),responseGaea(GAEAID_NULL),
                responseAt(0),halted(false),tickArmed(false)
            { memset(shopSaveDue,0,sizeof(shopSaveDue)); }
        };

        inline State& Runtime() { static State value; return value; }
        inline bool Ready(DWORD now,DWORD due) { return DWORD(now-due)<0x80000000U; }

        inline GLChar* Find(GLGaeaServer& field,DWORD identity,DWORD gaea=GAEAID_NULL)
        {
            if (!CommerceAIIdentity(identity,identity)) return NULL;
            GLChar* actor=field.GetCharID(identity);
            return actor && actor->IsRanLifePersistent() && actor->GetRanLifeUserNum()==identity &&
                actor->GetUserID()==identity && actor->m_dwCharID==identity &&
                (gaea==GAEAID_NULL || actor->m_dwGaeaID==gaea) &&
                field.GetChar(actor->m_dwGaeaID)==actor ? actor : NULL;
        }

        inline bool Shop(const GLChar& actor)
        {
            return actor.IsRanLifePersistent() &&
                CommerceAIIdentity(actor.GetRanLifeUserNum(),actor.m_dwCharID) &&
                actor.GetRanLifeUserNum()<=20024U && GetTownRole(actor)==TOWN_SHOP &&
                actor.m_sMapID==SNATIVEID(22,0);
        }

        inline bool Healthy(GLChar& actor)
        {
            return !IsHunterPotionRecoveryUncertain(actor) && actor.m_pLandMan && actor.IsValidBody() &&
                actor.IsSTATE(EM_GETVA_AFTER) && !actor.IsSTATE(EM_REQ_LOGOUT) &&
                !actor.IsSTATE(EM_ACT_DIE) && actor.m_sHP.wNow>0 &&
                !actor.IsSTATE(EM_ACT_WAITING) && actor.IsACTION(GLAT_IDLE) &&
                !actor.m_actorMove.PathIsActive() && !actor.m_bSTATE_STUN &&
                !actor.m_bPassenger && !actor.m_bVehicle &&
                !actor.m_sCONFTING.IsCONFRONTING() &&
                !actor.m_pLandMan->IsInstantMap() &&
                !actor.VALID_HOLD_ITEM() && !actor.m_sPassenger.Valid();
        }

        inline bool Stock(const SINVENITEM& inventory)
        {
            const SITEMCUSTOM& custom=inventory.sItemCustom;
            SITEM* item=GLItemMan::GetInstance().GetItem(custom.sNativeID);
            return item && CommerceStockAllowed(custom,*item) &&
                (!item->ISPILE() || (custom.wTurnNum && custom.wTurnNum<=50000U));
        }

        inline SINVENITEM* ExactItem(GLChar& actor,const SITEMCUSTOM& item)
        {
            GLInventory::CELL_MAP* items=actor.m_cInventory.GetItemList();
            for (GLInventory::CELL_MAP_ITER i=items->begin();i!=items->end();++i)
                if (i->second && !memcmp(&i->second->sItemCustom,&item,sizeof(item)))
                    return i->second;
            return NULL;
        }

        inline void Cancel(GLGaeaServer& field,GLChar* hunter,GLChar* shop)
        {
            // Never cancel an unrelated replacement trade after a slot/role change.
            if (hunter && shop && hunter->m_sTrade.GetTarget()==shop->m_dwGaeaID &&
                shop->m_sTrade.GetTarget()==hunter->m_dwGaeaID)
            {
                GLMSG::SNET_TRADE_CANCEL cancel;
                field.RequestTradeCancel(hunter->m_dwClientID,hunter->m_dwGaeaID,&cancel);
            }
            else
            {
                Transfer& tx=Runtime().transfer;
                if (hunter && !shop && hunter->m_sTrade.GetTarget()==tx.shopGaea)
                    hunter->m_sTrade.Reset();
                if (shop && !hunter && shop->m_sTrade.GetTarget()==tx.hunterGaea)
                    shop->m_sTrade.Reset();
            }
        }

        inline void End(GLGaeaServer& field,DWORD now,const char* reason)
        {
            State& state=Runtime();
            Transfer& tx=state.transfer;
            GLChar* hunter=Find(field,tx.hunter,tx.hunterGaea);
            GLChar* shop=Find(field,tx.shop,tx.shopGaea);
            Cancel(field,hunter,shop);
            CConsoleMessage::GetInstance()->Write(
                "RanLife commerce transfer: hunter=%u shop=%u result=%s",
                tx.hunter,tx.shop,reason);
            state.transfer=Transfer();
            state.nextTransfer=now+5000U;
            // Integrated maintenance re-registers the hunter with its saved
            // desired deployment/radius; do not create a new assignment here.
        }

        inline void Advance(GLGaeaServer& field,DWORD now)
        {
            State& state=Runtime();
            Transfer& tx=state.transfer;
            if (!tx.phase) return;
            GLChar* hunter=Find(field,tx.hunter,tx.hunterGaea);
            GLChar* shop=Find(field,tx.shop,tx.shopGaea);
            if (tx.phase==2)
            {
                // The existing engine has separate, non-atomic character
                // saves. Hold both AI actors until both saves report success;
                // a crash between saves still requires operator reconciliation.
                if (!hunter || !shop)
                {
                    state.halted=true;
                    CConsoleMessage::GetInstance()->Write(
                        "RanLife commerce paused: committed actor unavailable; review hunter=%u shop=%u",
                        tx.hunter,tx.shop);
                    return;
                }
                if (!Ready(now,tx.nextSave)) return;
                tx.nextSave=now+5000U;
                const BOOL hunterSaved=field.SaveRanLifePersistentAI(tx.hunter);
                const BOOL shopSaved=field.SaveRanLifePersistentAI(tx.shop);
                if (hunterSaved && shopSaved) End(field,now,"committed-saved");
                return;
            }
            if (!hunter || !shop || !Healthy(*hunter) || !Healthy(*shop) ||
                GetTownRole(*hunter)!=TOWN_HUNTER || !Shop(*shop) ||
                hunter->m_sMapID.dwID!=tx.hunterMap || shop->m_sMapID.dwID!=tx.shopMap ||
                !field.IsRanLifeHuntEnabled(tx.hunter) ||
                hunter->m_sTrade.GetTarget()!=tx.shopGaea ||
                shop->m_sTrade.GetTarget()!=tx.hunterGaea ||
                DWORD(now-tx.started)>15000U)
            { End(field,now,"cancelled-context"); return; }
            SINVENITEM* selected=hunter->m_cInventory.GetItem(tx.x,tx.y);
            if (!selected || memcmp(&selected->sItemCustom,&tx.item,sizeof(tx.item)) || !Stock(*selected))
            { End(field,now,"cancelled-stock-changed"); return; }
            if (!hunter->m_sTrade.IsAgreeAble() || !shop->m_sTrade.IsAgreeAble()) return;
            GLMSG::SNET_TRADE_AGREE agree;
            const BOOL first=field.RequestTradeAgree(hunter->m_dwClientID,hunter->m_dwGaeaID,&agree);
            const BOOL second=first ? field.RequestTradeAgree(shop->m_dwClientID,shop->m_dwGaeaID,&agree) : FALSE;
            if (first && second && !ExactItem(*hunter,tx.item) && ExactItem(*shop,tx.item))
            {
                tx.phase=2;
                tx.nextSave=now;
                Advance(field,now);
            }
            else if (ExactItem(*hunter,tx.item) && !ExactItem(*shop,tx.item))
                End(field,now,"cancelled-canonical-trade");
            else
            {
                state.halted=true;
                CConsoleMessage::GetInstance()->Write(
                    "RanLife commerce paused: canonical transfer invariant; review hunter=%u shop=%u",
                    tx.hunter,tx.shop);
            }
        }

        inline bool CanReceive(GLGaeaServer& field,GLChar& shop,const SINVENITEM& inventory)
        {
            if(!Healthy(shop) || shop.m_sTrade.Valid() || !Shop(shop) ||
                Find(field,shop.m_dwCharID,shop.m_dwGaeaID)!=&shop || !Stock(inventory))return false;
            SITEM* item=GLItemMan::GetInstance().GetItem(inventory.sItemCustom.sNativeID);
            if(!item || (item->ISPILE() && shop.m_cInventory.CountTurnItem(inventory.sItemCustom.sNativeID)))return false;
            WORD x=0,y=0;
            return shop.m_cInventory.FindInsrtable(item->sBasicOp.wInvenSizeX,item->sBasicOp.wInvenSizeY,x,y)!=FALSE;
        }

        inline bool Begin(GLGaeaServer& field,GLChar& hunter,GLChar& shop,
            SINVENITEM& inventory,DWORD now)
        {
            if (HasHunterPartySupportPending(field,hunter) || HasHunterMobSkillPendingEffects(field,hunter) ||
                IsHunterSupplyBusy(hunter) || !Healthy(hunter) || !Healthy(shop) || hunter.m_sTrade.Valid() ||
                shop.m_sTrade.Valid() || hunter.m_sPMarket.IsOpen() ||
                Find(field,hunter.m_dwCharID,hunter.m_dwGaeaID)!=&hunter ||
                Find(field,shop.m_dwCharID,shop.m_dwGaeaID)!=&shop ||
                hunter.m_dwCharID<20050U || GetTownRole(hunter)!=TOWN_HUNTER ||
                !field.IsRanLifeHuntEnabled(hunter.m_dwCharID) || !Shop(shop) ||
                !hunter.CanRunRanLifeHunt() ||
                !Stock(inventory) || HunterKeepLoot(hunter,inventory.sItemCustom) ||
                !CanReceive(field,shop,inventory)) return false;
            SITEM* item=GLItemMan::GetInstance().GetItem(inventory.sItemCustom.sNativeID);
            // Native market pile deletion is by native ID. Keep one actual
            // merchant stack per ID so a sale cannot consume other generations.
            if(item && item->ISPILE() && shop.m_cInventory.CountTurnItem(inventory.sItemCustom.sNativeID))return false;
            WORD tradeX=0,tradeY=0,toX=0,toY=0;
            if (!item || !hunter.m_sTrade.GetTradeBox().FindInsrtable(
                item->sBasicOp.wInvenSizeX,item->sBasicOp.wInvenSizeY,tradeX,tradeY) ||
                !shop.m_cInventory.FindInsrtable(item->sBasicOp.wInvenSizeX,
                    item->sBasicOp.wInvenSizeY,toX,toY)) return false;
            if (shop.m_sPMarket.IsOpen())
            {
                GLMSG::SNETPC_PMARKET_CLOSE close;
                shop.MsgPMarketClose((NET_MSG_GENERIC*)&close);
            }
            field.StopRanLifeHunt(hunter.m_dwCharID);
            hunter.StopRanLifeCombat();
            shop.StopRanLifeCombat();
            Transfer& tx=Runtime().transfer;
            tx.hunter=hunter.m_dwCharID; tx.hunterGaea=hunter.m_dwGaeaID;
            tx.shop=shop.m_dwCharID; tx.shopGaea=shop.m_dwGaeaID;
            tx.x=inventory.wPosX; tx.y=inventory.wPosY;
            tx.hunterMap=hunter.m_sMapID.dwID; tx.shopMap=shop.m_sMapID.dwID;
            tx.item=inventory.sItemCustom; tx.started=now; tx.phase=1;
            GLMSG::SNET_TRADE request;
            request.dwTargetID=shop.m_dwGaeaID;
            GLMSG::SNET_TRADE_TAR_ANS answer;
            answer.dwMasterID=hunter.m_dwGaeaID;
            answer.emAns=EMTRADE_OK;
            GLMSG::SNET_TRADE_ITEM_REGIST registration;
            registration.wPosX=tradeX; registration.wPosY=tradeY;
            registration.wInvenX=tx.x; registration.wInvenY=tx.y;
            GLMSG::SNET_TRADE_LOCK lock;
            if (!field.RequestTrade(hunter.m_dwClientID,hunter.m_dwGaeaID,&request) ||
                !field.RequestTradeTarAns(shop.m_dwClientID,shop.m_dwGaeaID,&answer) ||
                !field.RequestTradeItemResist(hunter.m_dwClientID,hunter.m_dwGaeaID,&registration) ||
                !field.RequestTradeLock(hunter.m_dwClientID,hunter.m_dwGaeaID,&lock) ||
                !field.RequestTradeLock(shop.m_dwClientID,shop.m_dwGaeaID,&lock))
            { End(field,now,"cancelled-start"); return false; }
            return true;
        }

        inline void SelectTransfer(GLGaeaServer& field,DWORD now)
        {
            State& state=Runtime();
            if (!Ready(now,state.nextTransfer) || state.transfer.phase || state.halted) return;
            state.nextTransfer=now+1000U;
            // A bounded round-robin covers all hunters without a 500-actor
            // scan per frame. Endpoints remain internal AI on this Field;
            // remote delivery does not move/teleport either actor or item.
            for (DWORD attempt=0;attempt<8;++attempt)
            {
                const DWORD id=20050U+(state.hunterCursor++%450U);
                GLChar* hunter=Find(field,id);
                if (!hunter || GetTownRole(*hunter)!=TOWN_HUNTER ||
                    IsHunterSupplyBusy(*hunter) || HasHunterPartySupportPending(field,*hunter) ||
                    HasHunterMobSkillPendingEffects(field,*hunter) ||
                    !field.IsRanLifeHuntEnabled(id) || !Healthy(*hunter) ||
                    hunter->m_sTrade.Valid() || !hunter->IsACTION(GLAT_IDLE) ||
                    hunter->m_actorMove.PathIsActive()) continue;
                GLInventory::CELL_MAP* items=hunter->m_cInventory.GetItemList();
                DWORD examined=0,bestPriority=0;SINVENITEM* selected=NULL;GLChar* receiver=NULL;
                const DWORD firstShop=state.shopCursor%25U;
                for (GLInventory::CELL_MAP_ITER i=items->begin();i!=items->end() && examined<128U;++i,++examined)
                {
                    if (!i->second || !Stock(*i->second) || HunterKeepLoot(*hunter,i->second->sItemCustom)) continue;
                    SITEM* definition=GLItemMan::GetInstance().GetItem(i->second->sItemCustom.sNativeID);
                    const DWORD priority=definition?CommerceStockPriority(*definition):0;
                    if(!definition || (selected && priority<=bestPriority))continue;
                    WORD tradeX=0,tradeY=0;
                    if(!hunter->m_sTrade.GetTradeBox().FindInsrtable(definition->sBasicOp.wInvenSizeX,
                        definition->sBasicOp.wInvenSizeY,tradeX,tradeY))continue;
                    // A blocked native-ID pile or full shop must not hide
                    // another genuinely transferable item in this hunter.
                    // Probe only; close/register/lock once after selecting.
                    for(DWORD shopAttempt=0;shopAttempt<25U;++shopAttempt)
                    {
                        GLChar* shop=Find(field,20000U+((firstShop+shopAttempt)%25U));
                        if(!shop || !CanReceive(field,*shop,*i->second))continue;
                        selected=i->second;receiver=shop;bestPriority=priority;break;
                    }
                }
                if(selected && receiver)
                {
                    state.shopCursor=(receiver->m_dwCharID-20000U+1U)%25U;
                    Begin(field,*hunter,*receiver,*selected,now);
                    return; // At most one mutating canonical start per slice.
                }
            }
        }

        inline SINVENITEM* ListedStock(GLChar& shop)
        {
            GLPrivateMarket::MAPITEM& listed=shop.m_sPMarket.GetItemList();
            for (GLPrivateMarket::MAPITEM_ITER i=listed.begin();i!=listed.end();++i)
                if (!i->second.bSOLD)
                {
                    SINVENITEM* item=shop.m_cInventory.GetItem(i->second.sINVENPOS.wMainID,
                        i->second.sINVENPOS.wSubID);
                    if (item && Stock(*item) && CommerceListingValid(shop,i->second,i->second.dwNUMBER)) return item;
                }
            return NULL;
        }

        inline void Advertise(GLGaeaServer& field,GLChar& shop,DWORD now)
        {
            State& state=Runtime();
            SINVENITEM* item=ListedStock(shop);
            SINVENITEM* megaphone=shop.m_cInventory.FindItem(ITEM_LOUDSPEAKER);
            if (!item || !megaphone || !field.m_bAllowMegaPhone || shop.IsCHATBLOCK() ||
                UserPrivilegeRank(shop.m_dwUserLvl)>=USER_GM3 ||
                !CommerceTryChat(state.actorChat[shop.m_dwCharID-20000U],state.globalChat,now)) return;
            SITEM* definition=GLItemMan::GetInstance().GetItem(item->sItemCustom.sNativeID);
            if (!definition) return;
            GLMSG::SNETPC_CHAT_LOUDSPEAKER message;
            message.wPosX=megaphone->wPosX; message.wPosY=megaphone->wPosY;
            item->sItemCustom.Convert(message.sItemLink);
            message.sItemLink.bUSE=true;
            StringCchCopy(message.sItemLink.szName,MAX_ITEMLINK_NAME_SIZE,definition->GetName());
            _snprintf(message.szMSG,CHAT_MSG_SIZE,"\xC1\xD5 %s \xA2\xD2\xC2 \xE1\xC7\xD0\xB4\xD9\xC3\xE9\xD2\xB9\xB7\xD5\xE8\xB5\xC5\xD2\xB4\xE4\xB4\xE9\xE0\xC5\xC2",
                definition->GetName());
            message.szMSG[CHAT_MSG_SIZE]=0;
            const SNATIVEID megaID=megaphone->sItemCustom.sNativeID;
            const DWORD previousTurns=shop.m_cInventory.CountTurnItem(megaID);
            // Canonical path consumes the actual megaphone and applies its
            // cooldown, chat-block, channel and Agent flood policy.
            if (FAILED(shop.MsgLoudSpeaker((NET_MSG_GENERIC*)&message))) return;
            if (shop.m_cInventory.CountTurnItem(megaID)>=previousTurns) return;
            if (!state.responseActor)
                for (DWORD offset=1;offset<25;++offset)
                {
                    GLChar* other=Find(field,20000U+((shop.m_dwCharID-20000U+offset)%25U));
                    if (!other || !Shop(*other) || !Healthy(*other) || other->IsCHATBLOCK()) continue;
                    state.responseActor=other->m_dwCharID;
                    state.responseGaea=other->m_dwGaeaID;
                    state.responseAt=now+3000U+StableMix(now^other->m_dwCharID)%6001U;
                    break;
                }
        }

        inline void Respond(GLGaeaServer& field,DWORD now)
        {
            State& state=Runtime();
            if (!state.responseActor || !Ready(now,state.responseAt)) return;
            GLChar* actor=Find(field,state.responseActor,state.responseGaea);
            state.responseActor=0;
            if (!actor || !Shop(*actor) || !Healthy(*actor) || actor->IsCHATBLOCK() ||
                !CommerceTryChat(state.actorChat[actor->m_dwCharID-20000U],state.globalResponse,
                    now,300000U,30000U)) return;
            NET_CHAT message;
            message.emType=CHAT_TYPE_NORMAL;
            StringCchCopy(message.szChatMsg,CHAT_MSG_SIZE+1,"\xA2\xCD\xE1\xC7\xD0\xB4\xD9\xA2\xCD\xA7\xB7\xD5\xE8\xC3\xE9\xD2\xB9\xCB\xB9\xE8\xCD\xC2\xB9\xD0");
            field.MsgProcess((NET_MSG_GENERIC*)&message,actor->m_dwClientID,actor->m_dwGaeaID);
        }

        inline void MaintainShop(GLGaeaServer& field,GLChar& shop,DWORD now)
        {
            State& state=Runtime();
            if (!Healthy(shop) || shop.m_sTrade.Valid()) return;
            if (shop.m_sPMarket.IsOpen())
            {
                if (ListedStock(shop))
                {
                    DWORD& due=state.shopSaveDue[shop.m_dwCharID-20000U];
                    if (Ready(now,due))
                    {
                        due=now+30000U;
                        field.SaveRanLifePersistentAI(shop.GetRanLifeUserNum());
                    }
                    Advertise(field,shop,now);
                    return;
                }
                GLMSG::SNETPC_PMARKET_CLOSE close;
                shop.MsgPMarketClose((NET_MSG_GENERIC*)&close);
                field.SaveRanLifePersistentAI(shop.GetRanLifeUserNum());
            }
            if (!field.m_bAllowPrivateMarket) return;
            SMAPNODE* map=field.FindMapNode(shop.m_sMapID);
            if (!map || !map->bOpenPrivateMarket) return;
            GLInventory::CELL_MAP* items=shop.m_cInventory.GetItemList();
            DWORD examined=0,category=0;
            for(GLInventory::CELL_MAP_ITER c=items->begin();c!=items->end() && examined<128U;++c,++examined)
            {
                if(!c->second || !Stock(*c->second))continue;
                SITEM* definition=GLItemMan::GetInstance().GetItem(c->second->sItemCustom.sNativeID);
                if(definition && (!definition->ISPILE() || CommerceSingleStack(shop,c->second->sItemCustom)))
                {const DWORD priority=CommerceStockPriority(*definition);if(priority>category)category=priority;}
            }
            if(!category)return;
            GLMSG::SNETPC_PMARKET_TITLE title;
            const char* text=category==5?"\xCD\xD2\xC7\xD8\xB8\xE1\xC5\xD0\xAA\xD8\xB4\xC5\xD8\xC2\xB4\xD1\xB9":
                category==4?"\xCB\xD4\xB9\xCD\xD1\xBE\xE0\xA1\xC3\xB4\xE1\xC5\xD0\xE1\xC3\xE8\xB8\xD2\xB5\xD8":
                category==3?"\xC2\xD2 HP MP SP \xC3\xD2\xA4\xD2\xA1\xD1\xB9\xE0\xCD\xA7":
                "\xA2\xCD\xA7\xBF\xD2\xC3\xEC\xC1\xE0\xC5\xD7\xCD\xA1\xE4\xB4\xE9";
            StringCchCopy(title.szPMarketTitle,CHAT_MSG_SIZE+1,text);
            shop.MsgPMarketTitle((NET_MSG_GENERIC*)&title);
            for(DWORD priority=5;priority;--priority)
            {
              examined=0;
              for (GLInventory::CELL_MAP_ITER i=items->begin();i!=items->end() && examined<128U;++i,++examined)
              {
                SINVENITEM* inventory=i->second;if(!inventory || !Stock(*inventory))continue;
                SITEM* definition=GLItemMan::GetInstance().GetItem(inventory->sItemCustom.sNativeID);
                if(!definition || CommerceStockPriority(*definition)!=priority ||
                    (definition->ISPILE() && !CommerceSingleStack(shop,inventory->sItemCustom)))continue;
                GLMSG::SNETPC_PMARKET_REGITEM registration;
                registration.wPosX=inventory->wPosX; registration.wPosY=inventory->wPosY;
                registration.dwNum=definition->ISPILE()?inventory->sItemCustom.wTurnNum:1U;
                registration.llMoney=CommerceItemUnitPrice(shop,inventory->sItemCustom,*definition,registration.dwNum);
                if(registration.llMoney<=0)continue;
                shop.MsgPMarketReqItem((NET_MSG_GENERIC*)&registration);
                if (shop.m_sPMarket.GetItemNum()>=GLPrivateMarket::EMMAX_SALE_NUM) break;
              }
              if (shop.m_sPMarket.GetItemNum()>=GLPrivateMarket::EMMAX_SALE_NUM) break;
            }
            if (!shop.m_sPMarket.GetItemNum()) return;
            GLMSG::SNETPC_PMARKET_OPEN open;
            shop.MsgPMarketOpen((NET_MSG_GENERIC*)&open);
            if (shop.m_sPMarket.IsOpen())
            {
                state.shopSaveDue[shop.m_dwCharID-20000U]=now+30000U;
                CConsoleMessage::GetInstance()->Write(
                    "RanLife commerce shop: user=%u char=%u items=%u price=native-category-rules map=22/0",
                    shop.GetRanLifeUserNum(),shop.m_dwCharID,shop.m_sPMarket.GetItemNum());
            }
        }
    }

    inline bool IsCommerceShop(const GLChar& actor) { return CommerceDetail::Shop(actor); }

    bool IsCommerceBusy(const GLChar& actor)
    {
        const CommerceDetail::Transfer& tx=CommerceDetail::Runtime().transfer;
        return tx.phase && actor.IsRanLifePersistent() &&
            ((actor.m_dwCharID==tx.hunter && actor.m_dwGaeaID==tx.hunterGaea) ||
             (actor.m_dwCharID==tx.shop && actor.m_dwGaeaID==tx.shopGaea));
    }

    inline void MaintainCommerce(GLGaeaServer& field,DWORD now)
    {
        CommerceDetail::State& state=CommerceDetail::Runtime();
        if (!state.tickArmed)
        {
            state.nextTick=now;
            state.nextTransfer=now;
            state.tickArmed=true;
        }
        if (!CommerceDetail::Ready(now,state.nextTick)) return;
        state.nextTick=now+500U;
        if (field.IsReserveServerStop())
        {
            if (state.transfer.phase==1) CommerceDetail::End(field,now,"server-stop");
            return;
        }
        if (state.halted) return;
        CommerceDetail::Advance(field,now);
        if (state.halted) return;
        CommerceDetail::SelectTransfer(field,now);
        GLChar* shop=CommerceDetail::Find(field,20000U+(state.maintainCursor++%25U));
        if (shop && IsCommerceShop(*shop) && !IsCommerceBusy(*shop))
            CommerceDetail::MaintainShop(field,*shop,now);
        CommerceDetail::Respond(field,now);
    }
}
