// Included once after SupplyField and ConsumableField. Native inventory, NPC
// purchases and synchronous character saves remain the only mutation paths.
namespace RanLife
{
    namespace PotionServiceDetail
    {
        struct Runtime
        {
            const GLChar* actor;DWORD gaea,nextCheck,claimGeneration,nextRestock,ammoRetryAfter;char lease[37];
            AdmissionRevision claimRevision;
            int starter;bool issued,saved,paidSavePending,bootstrap,recoveryUncertain,restockScheduled,saleOnlyVisit;
            Runtime():actor(NULL),gaea(GAEAID_NULL),nextCheck(0),claimGeneration(0),nextRestock(0),ammoRetryAfter(0),claimRevision(0),
                starter(-1),issued(false),saved(false),paidSavePending(false),bootstrap(false),recoveryUncertain(false),restockScheduled(false),saleOnlyVisit(false){lease[0]=0;}
        };
        static Runtime states[450];
        inline bool Enabled()
        {
            static int enabled=-1;
            if(enabled<0)
            {
                char path[MAX_PATH]={0};DWORD length=GetModuleFileNameA(NULL,path,MAX_PATH);
                char* name=length && length<MAX_PATH?strrchr(path,'\\'):NULL;
                enabled=0;
                if(name && SUCCEEDED(StringCchCopyA(name+1,MAX_PATH-(name+1-path),"RanLifeHunt.ini")))
                    enabled=GetPrivateProfileIntA("Potions","Enabled",0,path)==1?1:0;
            }
            return enabled==1;
        }
        inline int PotionIndex(SNATIVEID id)
        {
            if(id==SNATIVEID(4,16))return 0;
            if(id==SNATIVEID(5,11))return 1;
            if(id==SNATIVEID(6,11))return 2;
            return -1;
        }
        inline bool Catalog()
        {
            const SNATIVEID ids[3]={SNATIVEID(4,16),SNATIVEID(5,11),SNATIVEID(6,11)};
            const EMITEM_DRUG drugs[3]={ITEM_DRUG_HP,ITEM_DRUG_MP,ITEM_DRUG_SP};
            for(int i=0;i<3;++i)
            {
                SITEM* item=GLItemMan::GetInstance().GetItem(ids[i]);
                if(!item || item->sBasicOp.emItemType!=ITEM_CURE || item->sDrugOp.bInstance ||
                    item->sDrugOp.wPileNum!=1 || item->sDrugOp.emDrug!=drugs[i] ||
                    !item->IsTIMELMT() || item->sDrugOp.tTIME_LMT!=43200)return false;
            }
            SITEM* box=GLItemMan::GetInstance().GetItem(SNATIVEID(7,3));
            if(!box || box->sBasicOp.emItemType!=ITEM_BOX || box->sBox.m_bSelect)return false;
            unsigned mask=0;
            for(int n=0;n<ITEM::SBOX::ITEM_SIZE;++n)
            {
                const SNATIVEID id=box->sBox.sITEMS[n].nidITEM;
                if(id==SNATIVEID(false))continue;
                const int index=PotionIndex(id);
                if(index<0 || (mask&(1U<<index)) || box->sBox.sITEMS[n].dwAMOUNT!=1)return false;
                mask|=1U<<index;
            }
            return mask==7;
        }
        inline SINVENITEM* Box(GLChar& actor)
        {
            GLInventory::CELL_MAP* items=actor.m_cInventory.GetItemList();
            for(GLInventory::CELL_MAP_ITER i=items->begin();i!=items->end();++i)
                if(i->second && i->second->sItemCustom.sNativeID==SNATIVEID(7,3))return i->second;
            return NULL;
        }
        inline bool Stock(GLChar& actor,__time64_t reserve)
        {
            unsigned mask=0;const __time64_t now=CTime::GetCurrentTime().GetTime();
            GLInventory::CELL_MAP* items=actor.m_cInventory.GetItemList();
            for(GLInventory::CELL_MAP_ITER i=items->begin();i!=items->end();++i)
            {
                SINVENITEM* entry=i->second;if(!entry)continue;
                const int index=PotionIndex(entry->sItemCustom.sNativeID);if(index<0)continue;
                const __time64_t born=entry->sItemCustom.tBORNTIME;
                SITEM* item=GLItemMan::GetInstance().GetItem(entry->sItemCustom.sNativeID);
                // Stock is durable inventory ownership. A transient use
                // cooldown must never turn a reusable potion into missing stock.
                if(item && item->IsTIMELMT() && item->sDrugOp.tTIME_LMT==43200 &&
                    entry->sItemCustom.wTurnNum>0 && born>0 && now>=born &&
                    now-born<=43200-reserve)mask|=1U<<index;
            }
            return mask==7;
        }
        inline void RemoveExpired(GLGaeaServer& field,GLChar& actor)
        {
            std::vector<GLInventory::CELL_KEY> expired;
            const __time64_t now=CTime::GetCurrentTime().GetTime();
            GLInventory::CELL_MAP* items=actor.m_cInventory.GetItemList();
            for(GLInventory::CELL_MAP_ITER i=items->begin();i!=items->end();++i)
            {
                SINVENITEM* entry=i->second;if(!entry || PotionIndex(entry->sItemCustom.sNativeID)<0)continue;
                SITEM* item=GLItemMan::GetInstance().GetItem(entry->sItemCustom.sNativeID);
                const __time64_t born=entry->sItemCustom.tBORNTIME;
                if(item && item->IsTIMELMT() && item->sDrugOp.tTIME_LMT==43200 &&
                    born>0 && now>=born && now-born>43200)expired.push_back(i->first);
            }
            for(size_t i=0;i<expired.size();++i)
            {
                SINVENITEM* entry=actor.m_cInventory.GetItem(expired[i].first,expired[i].second);
                if(!entry)continue;const SNATIVEID id=entry->sItemCustom.sNativeID;
                GLITEMLMT::GetInstance().ReqItemRoute(entry->sItemCustom,ID_CHAR,actor.m_dwCharID,
                    ID_CHAR,0,EMITEM_ROUTE_DELETE,entry->sItemCustom.wTurnNum);
                actor.m_cInventory.DeleteItem(expired[i].first,expired[i].second);
                GLMSG::SNETPC_INVEN_DELETE message;message.wPosX=expired[i].first;message.wPosY=expired[i].second;
                field.SENDTOCLIENT(actor.m_dwClientID,&message);
                GLMSG::SNET_INVEN_DEL_ITEM_TIMELMT timeout;timeout.nidITEM=id;
                field.SENDTOCLIENT(actor.m_dwClientID,&timeout);
            }
        }
        inline bool Room(GLChar& actor)
        {
            GLInventory temporary;temporary.Assign(actor.m_cInventory);
            SINVENITEM* box=Box(actor);
            if(box)temporary.DeleteItem(box->wPosX,box->wPosY);
            else
            {
                SITEMCUSTOM probe;probe.sNativeID=SNATIVEID(7,3);probe.wTurnNum=1;
                // A purchase must fit before the native open frees the box.
                if(!temporary.InsertItem(probe))return false;
                temporary.Assign(actor.m_cInventory);
            }
            const SNATIVEID ids[3]={SNATIVEID(4,16),SNATIVEID(5,11),SNATIVEID(6,11)};
            for(int i=0;i<3;++i)
            {SITEMCUSTOM probe;probe.sNativeID=ids[i];probe.wTurnNum=1;if(!temporary.InsertItem(probe))return false;}
            return true;
        }
        inline bool Open(GLChar& actor)
        {
            SINVENITEM* box=Box(actor);if(!box || !Room(actor))return false;
            GLMSG::SNET_INVEN_BOXOPEN request;request.wPosX=box->wPosX;request.wPosY=box->wPosY;
            actor.MsgReqInvenBoxOpen((NET_MSG_GENERIC*)&request);
            return Stock(actor,60); // Native S_OK alone does not prove contents.
        }
        inline bool CanClaimStarter(GLChar& actor)
        {return Stock(actor,60) || Room(actor);}
        inline void LogPendingInventory(GLChar& actor)
        {
            DWORD counts[3]={0,0,0};unsigned valid=0;
            const __time64_t now=CTime::GetCurrentTime().GetTime();
            GLInventory::CELL_MAP* items=actor.m_cInventory.GetItemList();
            for(GLInventory::CELL_MAP_ITER i=items->begin();i!=items->end();++i)
            {
                SINVENITEM* entry=i->second;if(!entry)continue;
                const int index=PotionIndex(entry->sItemCustom.sNativeID);if(index<0)continue;
                counts[index]+=entry->sItemCustom.wTurnNum;
                SITEM* item=GLItemMan::GetInstance().GetItem(entry->sItemCustom.sNativeID);
                const __time64_t born=entry->sItemCustom.tBORNTIME;
                if(item && item->IsTIMELMT() && item->sDrugOp.tTIME_LMT==43200 &&
                    entry->sItemCustom.wTurnNum>0 && born>0 && now>=born && now-born<=43140)
                    valid|=1U<<index;
            }
            CConsoleMessage::GetInstance()->Write(
                "RanLife potion inventory: user=%u box=%u room=%u box-eligible=%u hp=%u mp=%u sp=%u valid-mask=%u level=%u class=%u",
                actor.GetRanLifeUserNum(),Box(actor)?1U:0U,Room(actor)?1U:0U,
                actor.SIMPLE_CHECK_ITEM(SNATIVEID(7,3))?1U:0U,
                counts[0],counts[1],counts[2],valid,DWORD(actor.m_wLevel),DWORD(actor.m_emClass));
        }
        inline bool BootstrapRequested(const GLChar& actor)
        {
            if(!SupplyDetail::Identity(actor))return false;
            const Runtime& state=states[actor.GetRanLifeUserNum()-20050];
            return state.actor==&actor && state.gaea==actor.m_dwGaeaID &&
                !strcmp(state.lease,actor.GetRanLifeLeaseToken()) && state.bootstrap;
        }
        inline bool Grant(GLGaeaServer& field,GLChar& actor)
        {
            if(Box(actor) || !Room(actor))return false;
            SITEM* box=GLItemMan::GetInstance().GetItem(SNATIVEID(7,3));
            WORD x=0,y=0;
            if(!box || !actor.m_cInventory.FindInsrtable(box->sBasicOp.wInvenSizeX,
                box->sBasicOp.wInvenSizeY,x,y))return false;
            // This is an inventory award, never a ground pickup. A temporary
            // CItemDrop has no registered world ID; InsertToInven would call
            // DropOutItem with that uninitialised ID after inserting the box.
            SITEMCUSTOM gift;gift.sNativeID=SNATIVEID(7,3);gift.wTurnNum=1;
            gift.tBORNTIME=CTime::GetCurrentTime().GetTime();gift.cGenType=EMGEN_INIT;
            gift.cChnID=(BYTE)field.GetServerChannel();gift.cFieldID=(BYTE)field.GetFieldSvrID();
            gift.lnGenNum=GLITEMLMT::GetInstance().RegItemGen(gift.sNativeID,EMGEN_INIT);
            CConsoleMessage::GetInstance()->Write("RanLife potion step: user=%u stage=award-inventory-begin",actor.GetRanLifeUserNum());
            if(!actor.m_cInventory.InsertItem(gift,x,y))return false;
            actor.SetInventoryDirty();
            SINVENITEM* inserted=actor.m_cInventory.GetItem(x,y);
            if(!inserted || inserted->sItemCustom.sNativeID!=gift.sNativeID)return false;
            GLITEMLMT::GetInstance().ReqItemRoute(inserted->sItemCustom,ID_CHAR,0,
                ID_CHAR,actor.m_dwCharID,EMITEM_ROUTE_CHAR,inserted->sItemCustom.wTurnNum);
            GLMSG::SNETPC_INVEN_INSERT message;message.Data=*inserted;
            field.SENDTOCLIENT(actor.m_dwClientID,&message);
            CConsoleMessage::GetInstance()->Write("RanLife potion step: user=%u stage=award-inventory-complete",actor.GetRanLifeUserNum());
            return true;
        }
        inline bool Complete(GLGaeaServer& field,GLChar& actor,Runtime& state)
        {
            if(!Stock(actor,60))return false;
            if(!state.saved)
            {
                CConsoleMessage::GetInstance()->Write("RanLife potion step: user=%u stage=save-begin",actor.GetRanLifeUserNum());
                if(!field.SaveRanLifePersistentAI(actor.GetRanLifeUserNum()))return false;
                state.saved=true;
            }
            int result=-1;COdbcManager* db=COdbcManager::GetInstance();
            if(!db || !db->FinishRanLifeStarterPotion(actor.GetRanLifeUserNum(),actor.m_dwCharID,
                field.GetFieldSvrID(),DWORD(field.GetServerChannel()),actor.GetRanLifeLeaseToken(),result) || result!=1)return false;
            state.starter=0;state.bootstrap=false;
            CConsoleMessage::GetInstance()->Write("RanLife potion starter: user=%u result=saved-complete",
                actor.GetRanLifeUserNum());return true;
        }
        inline bool Offer(GLChar& actor,GLLandMan* land,SupplyDetail::Offer& offer)
        {
            if(!land)return false;
            for(DWORD id=0;id<MAXCROW;++id)
            {
                PGLCROW npc=land->GetCrow(id);
                if(!npc || npc->m_pLandMan!=land || npc->GetCrow()!=CROW_NPC ||
                    npc->m_sNativeID!=SNATIVEID(51,47) || !npc->m_pCrowData ||
                    !npc->m_pCrowData->m_sNpcTalkDlg.IsMARKET())continue;
                for(DWORD channel=0;channel<npc->m_pCrowData->GetSaleNum() && channel<32;++channel)
                {
                    GLInventory* sale=npc->m_pCrowData->GetSaleInven(channel);if(!sale)continue;
                    GLInventory::CELL_MAP* items=sale->GetItemList();
                    for(GLInventory::CELL_MAP_ITER i=items->begin();i!=items->end();++i)
                    {
                        SINVENITEM* entry=i->second;if(!entry || entry->sItemCustom.sNativeID!=SNATIVEID(7,3))continue;
                        SITEM* item=GLItemMan::GetInstance().GetItem(SNATIVEID(7,3));
                        if(!item || item->sBasicOp.dwReqContributionPoint || item->sBasicOp.dwReqActivityPoint)continue;
                        LONGLONG price=npc->m_pCrowData->GetNpcSellPrice(item->sBasicOp.sNativeID.dwID);
                        if(!price)
                        {
                            const float rate=actor.GET_PK_SHOP2BUY()+land->m_fCommissionRate;
                            if(!(rate>0.0f) || rate>10000.0f)continue;
                            price=(LONGLONG)(item->sBasicOp.dwBuyPrice*(rate*0.01f));
                        }
                        if(price<=0)continue;
                        offer.npc=npc;offer.channel=channel;offer.x=entry->wPosX;offer.y=entry->wPosY;
                        offer.price=price;return true;
                    }
                }
            }
            return false;
        }
        inline bool Buy(GLChar& actor,const SupplyDetail::Offer& offer)
        {
            if(!offer.npc || offer.npc->m_pLandMan!=actor.m_pLandMan || Box(actor) || !Room(actor) ||
                offer.price<=0 || offer.price>actor.m_lnMoney || !actor.IsACTION(GLAT_IDLE) ||
                actor.m_actorMove.PathIsActive() || actor.VALID_HOLD_ITEM() ||
                actor.m_sTrade.Valid() || actor.m_sPMarket.IsOpen())return false;
            const D3DXVECTOR3 delta=actor.m_vPos-offer.npc->GetPosition();
            if(D3DXVec3Length(&delta)>float(actor.GETBODYRADIUS()+offer.npc->GetBodyRadius()+50))return false;
            const LONGLONG before=actor.m_lnMoney;
            GLMSG::SNETPC_REQ_BUY_FROM_NPC request;request.sNID=offer.npc->m_sNativeID;
            request.dwNPCID=offer.npc->m_dwGlobID;request.dwChannel=offer.channel;
            request.wPosX=offer.x;request.wPosY=offer.y;request.wBuyNum=1;
            actor.MsgProcess((NET_MSG_GENERIC*)&request);
            return Box(actor) && before>actor.m_lnMoney; // Actual paid native purchase.
        }
        inline void Pause(GLGaeaServer& field,GLChar& actor,const char* reason)
        {
            field.StopRanLifeHunt(actor.m_dwCharID);actor.StopRanLifeCombat();
            CConsoleMessage::GetInstance()->Write("RanLife potion wait: user=%u money=%I64d reason=%s",
                actor.GetRanLifeUserNum(),actor.m_lnMoney,reason);
        }
        inline void Defer(GLChar& actor,const char* reason)
        {
            LogPendingInventory(actor);
            CConsoleMessage::GetInstance()->Write("RanLife potion deferred: user=%u money=%I64d reason=%s retry=scheduled",
                actor.GetRanLifeUserNum(),actor.m_lnMoney,reason);
        }
        inline bool BeginVisit(GLGaeaServer& field,GLChar& actor,Runtime& state,SupplyDetail::Runtime& trip,DWORD now)
        {
            if(state.restockScheduled && !HunterSupplyTrip::Ready(now,state.nextRestock))return false;
            if(actor.m_actorMove.PathIsActive() ||
                (!actor.IsACTION(GLAT_IDLE) && !actor.IsACTION(GLAT_ATTACK)) ||
                HasHunterPartySupportPending(field,actor) || HasHunterMobSkillPendingEffects(field,actor))return false;
            state.restockScheduled=true;state.nextRestock=now+60000U;
            SupplyDetail::Offer offer;
            if(!Offer(actor,field.GetByMapID(SNATIVEID(22,0)),offer))
            {Defer(actor,"npc-or-sale-missing");return false;}
            if(!SupplyDetail::Desired(field,actor,trip.trip,true) || actor.m_sMapID.dwID!=trip.trip.originalMap)return false;
            D3DXVECTOR3 destination;
            if(!SupplyDetail::GroundNearMerchant(offer.npc->m_pLandMan,offer.npc,actor,destination))
            {Defer(actor,"npc-ground-unavailable");return false;}
            state.ammoRetryAfter=trip.trip.retryAfter;
            state.saleOnlyVisit=state.starter!=0 || Stock(actor,60);
            trip.originalPosition=actor.m_vPos;trip.potionTrip=true;
            trip.generation=HunterFieldStateGeneration(actor);
            trip.trip.Begin(trip.trip.originalMap,22,offer.npc->m_dwGlobID,offer.npc->m_sNativeID.dwID,trip.trip.revision,now);
            field.StopRanLifeHunt(actor.m_dwCharID);actor.StopRanLifeCombat();
            if(!SupplyDetail::Recall(field,actor,22,destination))
            {
                if(actor.m_sMapID.dwID!=trip.trip.originalMap)
                {trip.restoreRequired=true;PublishHunterFieldState(field,actor,now);return true;}
                trip.trip.End(now);trip.trip.retryAfter=state.ammoRetryAfter;trip.potionTrip=false;return false;
            }
            PublishHunterFieldState(field,actor,now);
            CConsoleMessage::GetInstance()->Write("RanLife potion visit: user=%u map=22/0 npc=51/47 price=%I64d return-map=%u sell-first=%u",
                actor.GetRanLifeUserNum(),offer.price,trip.trip.originalMap,(!Room(actor) || offer.price>actor.m_lnMoney)?1U:0U);
            return true;
        }
        inline void ReturnVisit(GLGaeaServer& field,GLChar& actor,Runtime& state,SupplyDetail::Runtime& trip,DWORD now)
        {
            SupplyDetail::Return(field,actor,trip,now);
            if(!trip.trip.active){trip.trip.retryAfter=state.ammoRetryAfter;trip.potionTrip=false;}
        }
#include "RanLifePotionRecoveryField.inl"
    }

    bool IsHunterPotionRecoveryUncertain(const GLChar& actor)
    {
        if(IsHunterPvPGuildGearUncertain(actor))return true;
        if(!SupplyDetail::Identity(actor))return false;
        const PotionServiceDetail::Runtime& state=PotionServiceDetail::states[actor.GetRanLifeUserNum()-20050];
        return state.actor==&actor && state.gaea==actor.m_dwGaeaID &&
            !strcmp(state.lease,actor.GetRanLifeLeaseToken()) && state.recoveryUncertain;
    }

    bool MaintainHunterPotions(GLGaeaServer& field,GLChar& actor,DWORD now)
    {
        using namespace PotionServiceDetail;
        if(!Enabled() || !ConsumableDetail::Ready(actor,true) || !HasHunterFieldStateBinding(actor))return false;
        if(actor.m_bSTATE_STUN)return IsHunterSupplyBusy(actor);
        Runtime& state=states[actor.GetRanLifeUserNum()-20050];
        if(state.actor!=&actor || state.gaea!=actor.m_dwGaeaID || strcmp(state.lease,actor.GetRanLifeLeaseToken()))
        {state=Runtime();state.actor=&actor;state.gaea=actor.m_dwGaeaID;state.nextCheck=now;StringCchCopyA(state.lease,37,actor.GetRanLifeLeaseToken());}
        if(state.recoveryUncertain)
        {field.StopRanLifeHunt(actor.m_dwCharID);actor.StopRanLifeCombat();return true;}
        SupplyDetail::Runtime& trip=SupplyDetail::states[actor.GetRanLifeUserNum()-20050];
        if(!SupplyDetail::Current(actor))
        {
            trip=SupplyDetail::Runtime();trip.actor=&actor;trip.gaea=actor.m_dwGaeaID;
            StringCchCopyA(trip.lease,37,actor.GetRanLifeLeaseToken());trip.trip.retryAfter=now;
        }
        if(trip.trip.active && !trip.potionTrip)return false; // Ammo owns this bounded visit.
        if(trip.trip.active)
        {
            if(!SupplyDetail::TripCurrent(actor,trip,now) || !SupplyDetail::Desired(field,actor,trip.trip,false))
            {trip.trip.End(now);trip.trip.retryAfter=state.ammoRetryAfter;trip.potionTrip=false;PublishHunterFieldState(field,actor,now);return false;}
            if(!HunterSupplyTrip::Ready(now,trip.trip.nextAction))return true;
            trip.trip.nextAction=now+500;
            if(state.paidSavePending)
            {
                if(field.SaveRanLifePersistentAI(actor.GetRanLifeUserNum()))state.paidSavePending=false;
                else if(!HunterSupplyTrip::Ready(now,trip.trip.deadline))return true;
            }
            if(trip.restoreRequired || HunterSupplyTrip::Ready(now,trip.trip.deadline) || trip.trip.failures>=2)
            {ReturnVisit(field,actor,state,trip,now);return true;}
            if(!state.saleOnlyVisit && Stock(actor,60))
            {ReturnVisit(field,actor,state,trip,now);return true;}
            SupplyDetail::Offer offer;
            if(actor.m_sMapID.dwID!=22 || !Offer(actor,actor.m_pLandMan,offer) ||
                offer.npc->m_dwGlobID!=trip.trip.merchant)
            {++trip.trip.failures;return true;}
            if(!Room(actor) || (state.starter==0 && !Stock(actor,60) && offer.price>actor.m_lnMoney))
            {
                if(SellHunterSupplyItem(field,actor,*offer.npc))
                {state.paidSavePending=true;trip.trip.failures=0;return true;}
                Defer(actor,"no-saleable-loot-or-native-sale-denied");
                ReturnVisit(field,actor,state,trip,now);return true;
            }
            // Unknown/pending starter receipts may clear inventory only. They
            // must return before the existing once-only entitlement workflow.
            if(state.starter!=0 || Stock(actor,60))
            {ReturnVisit(field,actor,state,trip,now);return true;}
            if(!Box(actor) && !Buy(actor,offer)){++trip.trip.failures;return true;}
            state.paidSavePending=true;
            if(!Open(actor)){++trip.trip.failures;return true;}
            const bool saved=field.SaveRanLifePersistentAI(actor.GetRanLifeUserNum())!=FALSE;
            state.paidSavePending=!saved;
            CConsoleMessage::GetInstance()->Write("RanLife potion restock: user=%u box=7/3 result=%s money=%I64d",
                actor.GetRanLifeUserNum(),saved?"paid-open-saved":"paid-open-save-retry",actor.m_lnMoney);
            return true;
        }
        if(state.paidSavePending)
        {
            field.StopRanLifeHunt(actor.m_dwCharID);actor.StopRanLifeCombat();
            if(!HunterSupplyTrip::Ready(now,state.nextCheck))return true;
            state.nextCheck=now+5000;
            if(!field.SaveRanLifePersistentAI(actor.GetRanLifeUserNum()))
            {Pause(field,actor,"paid-inventory-save-retry");return true;}
            state.paidSavePending=false;
        }
        const bool complete=Stock(actor,0);
        if(!HunterSupplyTrip::Ready(now,state.nextCheck))
        {
            if(!complete && state.starter!=0)
            {field.StopRanLifeHunt(actor.m_dwCharID);actor.StopRanLifeCombat();return true;}
            return false; // A paid-restock retry is not an inventory transaction.
        }
        state.nextCheck=now+5000;
        state.bootstrap=false;
        if(!Catalog()){Pause(field,actor,"catalog-mismatch");state.nextCheck=now+60000;return true;}
        RemoveExpired(field,actor);
        // Full bags may visit the same native merchant to sell unneeded loot
        // before a claim/recovery needs space. No receipt is reset or regranted.
        if(state.starter!=1 && !Room(actor) && BeginVisit(field,actor,state,trip,now))return true;
        if(state.starter==-1)
        {
            // A new entitlement needs room for its entire kit. An EXISTING
            // pending receipt must first be discovered without reserving one:
            // its missing-only repair may fit even when a full kit cannot.
            if(!CanClaimStarter(actor))
            {
                int existing=-1;COdbcManager* db=COdbcManager::GetInstance();
                if(!db || !db->QueryRanLifeStarterPotionState(actor.GetRanLifeUserNum(),actor.m_dwCharID,
                    field.GetFieldSvrID(),DWORD(field.GetServerChannel()),actor.GetRanLifeLeaseToken(),existing))
                {Pause(field,actor,"starter-status-schema-or-lease-unavailable");state.nextCheck=now+60000;return true;}
                if(existing==3)
                {state.bootstrap=true;Pause(field,actor,"starter-inventory-full-before-claim");return true;}
                state.starter=existing; // 0 complete or 2 pending; never a fresh grant.
            }
            else
            {
                HunterSupplyTrip intent;
                if(!SupplyDetail::Desired(field,actor,intent,true))return false;
                state.claimRevision=intent.revision;state.claimGeneration=HunterFieldStateGeneration(actor);
                int result=-1;COdbcManager* db=COdbcManager::GetInstance();
                if(!db || !db->ClaimRanLifeStarterPotion(actor.GetRanLifeUserNum(),actor.m_dwCharID,
                    field.GetFieldSvrID(),DWORD(field.GetServerChannel()),actor.GetRanLifeLeaseToken(),result))
                {Pause(field,actor,"starter-schema-or-lease-unavailable");state.nextCheck=now+60000;return true;}
                state.starter=result;
            }
            if(state.starter==2)CConsoleMessage::GetInstance()->Write("RanLife potion starter: user=%u result=pending-review-no-regrant",actor.GetRanLifeUserNum());
        }
        if(state.starter==1)
        {
            HunterSupplyTrip intent;
            if(!state.claimGeneration || state.claimGeneration!=HunterFieldStateGeneration(actor) ||
                !SupplyDetail::Desired(field,actor,intent,true) || intent.revision!=state.claimRevision)
            {
                state.starter=2;state.saved=false;Pause(field,actor,"starter-intent-changed-pending-review");return true;
            }
            field.StopRanLifeHunt(actor.m_dwCharID);actor.StopRanLifeCombat();
            if(!Stock(actor,60) && !Room(actor))
            {state.bootstrap=true;Pause(field,actor,"starter-inventory-full");return true;}
            if(!Stock(actor,60) && !Box(actor) && !state.issued)
            {
                state.issued=true; // Never repeat an uncertain native insert.
                if(!Grant(field,actor)){Pause(field,actor,"starter-grant-needs-review");return true;}
            }
            if(!Stock(actor,60) && !Open(actor))
            {state.bootstrap=true;LogPendingInventory(actor);Pause(field,actor,"starter-open-needs-review");return true;}
            if(!Complete(field,actor,state)){Pause(field,actor,"starter-save-or-finish-retry");return true;}
        }
        if(state.starter==2)
        {
            // A pending receipt alone never authorizes another full grant.
            // The exact reviewed claims may repair missing types atomically;
            // all other receipts require their existing real stock/box.
            field.StopRanLifeHunt(actor.m_dwCharID);actor.StopRanLifeCombat();
            if(!Stock(actor,60) && RepairPending(field,actor,state,now))return true;
            if(!Stock(actor,60) && Box(actor))Open(actor);
            if(!Stock(actor,60))
            {state.bootstrap=true;LogPendingInventory(actor);Pause(field,actor,"pending-no-complete-kit-review-required");state.nextCheck=now+60000;return true;}
            if(!Complete(field,actor,state))
            {Pause(field,actor,"pending-owned-kit-save-or-finish-retry");return true;}
        }
        if(Stock(actor,60))return false;
        if(Box(actor))
        {
            actor.StopRanLifeCombat();
            if(Open(actor))state.paidSavePending=field.SaveRanLifePersistentAI(actor.GetRanLifeUserNum())==FALSE;
            else Pause(field,actor,"purchased-box-inventory-full");
            return true;
        }
        return BeginVisit(field,actor,state,trip,now);
    }
}
