#include "RanLifeSupplyField.h"
#include "RanLifeSupplyPolicy.h"
#include "RanLifeHunterStateField.h"
#include "RanLifeSupplyPurchaseField.inl"
#include "RanLifeSupplySaleField.h"
BOOL RanLifePrepareRangedSupply(GLChar& actor);
namespace RanLife
{
    namespace SupplyDetail
    {
        struct Runtime
        {
            const GLChar* actor;DWORD gaea,generation,nextDiagnostic;char lease[37];bool restoreRequired,potionTrip,diagnosticScheduled;
            HunterSupplyTrip trip;D3DXVECTOR3 originalPosition;
            Runtime():actor(NULL),gaea(GAEAID_NULL),generation(0),nextDiagnostic(0),restoreRequired(false),potionTrip(false),diagnosticScheduled(false),originalPosition(0,0,0){lease[0]=0;}
        };
        static Runtime states[450];
        inline bool Identity(const GLChar& actor)
        {
            return actor.IsRanLifePersistent() && actor.GetRanLifeUserNum()>=20050 &&
                actor.GetRanLifeUserNum()<=20499 && actor.GetRanLifeUserNum()==actor.m_dwCharID &&
                actor.GetRanLifeLeaseToken() && strlen(actor.GetRanLifeLeaseToken())==36;
        }
        inline Runtime* Current(const GLChar& actor)
        {
            if (!Identity(actor)) return NULL;
            Runtime& state=states[actor.GetRanLifeUserNum()-20050];
            return state.actor==&actor && state.gaea==actor.m_dwGaeaID &&
                !strcmp(state.lease,actor.GetRanLifeLeaseToken()) ? &state : NULL;
        }
        inline bool TripCurrent(const GLChar& actor,const Runtime& state,DWORD now)
        {
            // The original 30-second trip gets at most five seconds to finish
            // a failed return. Retries and heartbeats never extend this clock.
            return state.trip.active && state.generation &&
                state.generation==HunterFieldStateGeneration(actor) &&
                !HunterSupplyTrip::Ready(now,state.trip.deadline+5000U) &&
                (actor.m_sMapID.dwID==state.trip.originalMap || actor.m_sMapID.dwID==state.trip.merchantMap);
        }
        inline bool SupplyType(GLChar& actor,EMITEM_TYPE& type)
        {
            SITEM* weapon=actor.GET_SLOT_ITEMDATA(actor.GetCurRHand());
            if (!weapon) return false;
            switch(weapon->sSuitOp.emAttack)
            {
            case ITEMATT_BOW:type=ITEM_ARROW;return true;
            case ITEMATT_SPEAR:type=ITEM_CHARM;return true;
            case ITEMATT_GUN:case ITEMATT_RAILGUN:case ITEMATT_PORTALGUN:type=ITEM_BULLET;return true;
            default:return false;
            }
        }
        inline bool Compatible(GLChar& actor,SITEM* item,EMITEM_TYPE type)
        {
            return item && item->sBasicOp.emItemType==type &&
                actor.CHECKSLOT_ITEM(item->sBasicOp.sNativeID,actor.GetCurLHand()) &&
                actor.ACCEPT_ITEM(item->sBasicOp.sNativeID);
        }
        inline DWORD EquippedStock(GLChar& actor,EMITEM_TYPE type)
        {
            return Compatible(actor,actor.GET_SLOT_ITEMDATA(actor.GetCurLHand()),type) ?
                actor.GET_SLOT_ITEM(actor.GetCurLHand()).wTurnNum:0;
        }
        inline DWORD Stock(GLChar& actor,EMITEM_TYPE type)
        {
            DWORD count=EquippedStock(actor,type);
            GLInventory::CELL_MAP* inventory=actor.m_cInventory.GetItemList();
            for(GLInventory::CELL_MAP_ITER i=inventory->begin();i!=inventory->end();++i)
                if(i->second && Compatible(actor,GLItemMan::GetInstance().GetItem(
                    i->second->sItemCustom.sNativeID),type)) count+=i->second->sItemCustom.wTurnNum;
            return count;
        }
        inline void ReportPurchase(GLChar& actor,GLCrow& npc,const HunterNpcPurchaseCheck& check,
            const char* phase,bool force=false)
        {
            Runtime* state=Current(actor);const DWORD now=GetTickCount();
            if(!force && state && state->diagnosticScheduled && !HunterSupplyTrip::Ready(now,state->nextDiagnostic))return;
            if(state){state->diagnosticScheduled=true;state->nextDiagnostic=now+10000U;}
            CDebugSet::ToFileWithTime("RanLifeSupply-Field.log",
                "preflight user=%u phase=%s npc=%u native=%u item=%u pack=%u price=%I64d money=%I64d cp=%I64d need-cp=%I64d ap=%u need-ap=%u rate=%.2f commission=%.2f space=%u reason=%s",
                actor.GetRanLifeUserNum(),phase,npc.m_dwGlobID,check.npcNative,check.item,DWORD(check.pack),
                check.price,actor.m_lnMoney,check.contribution,check.requiredContribution,
                check.activity,check.requiredActivity,double(check.pkRate),double(check.commission),check.space?1U:0U,check.reason);
        }
        struct Offer
        {
            PGLCROW npc;DWORD channel,item;WORD x,y;LONGLONG price;
            Offer():npc(NULL),channel(0),item(0),x(0),y(0),price(_I64_MAX){}
        };
        inline bool ReadOffer(GLChar& actor,PGLCROW npc,EMITEM_TYPE type,Offer& result,bool allowSale=false)
        {
            if(!npc || !npc->m_pLandMan || npc->GetCrow()!=CROW_NPC || !npc->m_pCrowData ||
                !npc->m_pCrowData->m_sNpcTalkDlg.IsMARKET()) return false;
            bool found=false;
            for(DWORD channel=0;channel<npc->m_pCrowData->GetSaleNum() && channel<32;++channel)
            {
                GLInventory* sale=npc->m_pCrowData->GetSaleInven(channel);
                if(!sale)continue;
                GLInventory::CELL_MAP* items=sale->GetItemList();DWORD checked=0;
                for(GLInventory::CELL_MAP_ITER i=items->begin();i!=items->end() && checked<256;++i,++checked)
                {
                    SINVENITEM* entry=i->second;if(!entry)continue;
                    SITEM* item=GLItemMan::GetInstance().GetItem(entry->sItemCustom.sNativeID);
                    if(!Compatible(actor,item,type) || !item->GETAPPLYNUM() ||
                        item->sBasicOp.dwReqContributionPoint || item->sBasicOp.dwReqActivityPoint) continue;
                    HunterNpcPurchaseCheck check;
                    if(!CheckHunterNpcPurchase(actor,*npc,channel,entry->wPosX,entry->wPosY,false,check))
                    {
                        ReportPurchase(actor,*npc,check,"offer");
                        // Discovery may find the merchant before a native sale
                        // frees space/earns cash. BuyOffer still checks all gates.
                        if(!allowSale || (strcmp(check.reason,"money") && strcmp(check.reason,"space")))continue;
                    }
                    if(check.item!=entry->sItemCustom.sNativeID.dwID)
                    {check.reason="sale-data-mismatch";ReportPurchase(actor,*npc,check,"offer");continue;}
                    const LONGLONG price=check.price;
                    if(price<=0 || (!allowSale && price>actor.m_lnMoney) || price>=result.price)continue;
                    result.npc=npc;result.channel=channel;result.x=entry->wPosX;result.y=entry->wPosY;
                    result.price=price;result.item=check.item;found=true;ReportPurchase(actor,*npc,check,"offer");
                }
            }
            return found;
        }
        inline bool FindOffer(GLChar& actor,GLLandMan* land,EMITEM_TYPE type,bool nearby,Offer& result,bool allowSale=false)
        {
            if(!land)return false;
            for(DWORD id=0;id<MAXCROW;++id)
            {
                PGLCROW npc=land->GetCrow(id);if(!npc || npc->m_pLandMan!=land)continue;
                if(nearby)
                {
                    const D3DXVECTOR3 delta=actor.m_vPos-npc->GetPosition();
                    if(D3DXVec3Length(&delta)>float(actor.GETBODYRADIUS()+npc->GetBodyRadius()+50))continue;
                }
                ReadOffer(actor,npc,type,result,allowSale);
            }
            return result.npc!=NULL;
        }
        inline bool BuyOffer(GLChar& actor,const Offer& offer,EMITEM_TYPE type)
        {
            PGLCROW npc=offer.npc;
            if(!npc || npc->m_pLandMan!=actor.m_pLandMan || !actor.IsACTION(GLAT_IDLE) ||
                actor.m_actorMove.PathIsActive() || actor.VALID_HOLD_ITEM() ||
                actor.m_sTrade.Valid() || actor.m_sPMarket.IsOpen() || offer.price<=0 ||
                offer.price>actor.m_lnMoney)return false;
            const D3DXVECTOR3 delta=actor.m_vPos-npc->GetPosition();
            const float distance=D3DXVec3Length(&delta);
            if(!Point(distance,0,0).IsValid() ||
                distance>float(actor.GETBODYRADIUS()+npc->GetBodyRadius()+50))return false;
            HunterNpcPurchaseCheck check;
            if(!CheckHunterNpcPurchase(actor,*npc,offer.channel,offer.x,offer.y,true,check))
            {ReportPurchase(actor,*npc,check,"buy",true);return false;}
            if(check.item!=offer.item)
            {check.reason="sale-data-mismatch";ReportPurchase(actor,*npc,check,"buy",true);return false;}
            ReportPurchase(actor,*npc,check,"buy",true);
            const DWORD before=Stock(actor,type);
            const LONGLONG moneyBefore=actor.m_lnMoney;
            GLMSG::SNETPC_REQ_BUY_FROM_NPC buy;buy.sNID=npc->m_sNativeID;buy.dwNPCID=npc->m_dwGlobID;
            buy.dwChannel=offer.channel;buy.wPosX=offer.x;buy.wPosY=offer.y;buy.wBuyNum=1;
            actor.MsgProcess((NET_MSG_GENERIC*)&buy);
            const DWORD after=Stock(actor,type);
            CDebugSet::ToFileWithTime("RanLifeSupply-Field.log",
                "buy user=%u type=%u map=%u npc=%u tab=%u slot=%u/%u stock=%u->%u money=%I64d->%I64d result=%s",
                actor.GetRanLifeUserNum(),DWORD(type),actor.m_sMapID.dwID,npc->m_dwGlobID,offer.channel,
                DWORD(offer.x),DWORD(offer.y),before,after,moneyBefore,actor.m_lnMoney,after>before?"ok":"rejected");
            return after>before;
        }
        inline bool GroundNearMerchant(GLLandMan* land,PGLCROW npc,GLChar& actor,D3DXVECTOR3& ground)
        {
            NavigationMesh* mesh=land?land->GetNavi():NULL;if(!mesh || !npc)return false;
            const D3DXVECTOR3 anchor=npc->GetPosition();const DWORD anchorCell=mesh->FindClosestCell(anchor);
            if(!mesh->GetCell(anchorCell))return false;
            const float offset=float(actor.GETBODYRADIUS()+npc->GetBodyRadius()+8);
            for(DWORD attempt=0;attempt<8;++attempt)
            {
                const double angle=(actor.m_dwCharID%17+attempt*2)*0.785398163;
                const D3DXVECTOR3 candidate(anchor.x+float(cos(angle))*offset,anchor.y,anchor.z+float(sin(angle))*offset);
                D3DXVECTOR3 upper(candidate.x,candidate.y+10,candidate.z),lower(candidate.x,candidate.y-10,candidate.z);
                DWORD cell=0;BOOL hit=FALSE;mesh->IsCollision(upper,lower,ground,cell,hit);
                if(hit && mesh->GetCell(cell) && Point(ground.x,ground.y,ground.z).IsValid() &&
                    fabs(ground.y-anchor.y)<=8.0f && mesh->LineOfSightTest(anchorCell,anchor,cell,ground) &&
                    !land->IsLayerSimpleCollision(anchor,ground))return true;
            }
            return false;
        }
        inline bool Desired (GLGaeaServer& field,GLChar& actor,HunterSupplyTrip& trip,bool initial);
        inline bool ReturnPermit(GLGaeaServer& field,GLChar& actor,DWORD map,Runtime* returning,DWORD now)
        {
            return returning && returning==Current(actor) && TripCurrent(actor,*returning,now) &&
                actor.IsServerAI() && actor.GetUserID()==actor.GetRanLifeUserNum() &&
                GetTownRole(actor)==TOWN_HUNTER && HasHunterFieldStateBinding(actor) &&
                actor.GetRanLifeFieldServer()==&field && field.GetCharID(actor.m_dwCharID)==&actor &&
                field.GetChar(actor.m_dwGaeaID)==&actor && actor.m_pLandMan &&
                field.GetByMapID(actor.m_sMapID)==actor.m_pLandMan &&
                !field.IsReserveServerStop() && !field.m_bEmptyMsg && !actor.IsSTATE(EM_REQ_LOGOUT) &&
                actor.IsValidBody() && !actor.IsServerAFK() && !actor.m_bSTATE_STUN &&
                !actor.m_bPassenger && !actor.m_bVehicle && !actor.VALID_HOLD_ITEM() &&
                !actor.m_sTrade.Valid() && !actor.m_sPMarket.IsOpen() && !actor.m_sCONFTING.IsCONFRONTING() &&
                map==returning->trip.originalMap && IsMonsterSpawnMap(field.GetByMapID(SNATIVEID(map))) &&
                Desired(field,actor,returning->trip,false);
        }
        inline bool Recall(GLGaeaServer& field,GLChar& actor,DWORD map,const D3DXVECTOR3& position,
            Runtime* returning=NULL,DWORD now=0)
        {
            const SMAPNODE* metadata=field.FindMapNode(SNATIVEID(map));
            if(!metadata || !field.GetByMapID(SNATIVEID(map)) || metadata->dwFieldSID!=field.GetFieldSvrID() ||
                !NoviceSchoolMapAllowed(actor.m_wLevel,actor.m_wSchool,map) ||
                !Point(position.x,position.y,position.z).IsValid())return false;
            const EMREQFAIL requirement=metadata->sLEVEL_REQUIRE.ISCOMPLETE(&actor);
            bool permitted=requirement==EMREQUIRE_COMPLETE;
            if(!permitted && requirement==EMREQUIRE_QUEST_COM && ReturnPermit(field,actor,map,returning,now))
            {
                // Initial authoritative AI deployment already admitted this
                // exact map. Restore ONLY its still-current shopping return;
                // no quest completion, item, skill or reward is granted.
                SLEVEL_REQUIRE remaining=metadata->sLEVEL_REQUIRE;
                remaining.m_sComQuestID=SNATIVEID(false);
                permitted=remaining.ISCOMPLETE(&actor)==EMREQUIRE_COMPLETE;
                if(permitted)CDebugSet::ToFileWithTime("RanLifeSupply-Field.log",
                    "return-authorized user=%u from=%u to=%u requirement=%u scope=current-shopping-trip",
                    actor.GetRanLifeUserNum(),actor.m_sMapID.dwID,map,DWORD(requirement));
            }
            if(!permitted)
            {
                CDebugSet::ToFileWithTime("RanLifeSupply-Field.log",
                    "travel-denied user=%u from=%u to=%u requirement=%u return=%u",
                    actor.GetRanLifeUserNum(),actor.m_sMapID.dwID,map,DWORD(requirement),returning?1U:0U);
                return false;
            }
            actor.StopRanLifeCombat();
            if(!field.RequestInvenRecallThisSvr(&actor,SNATIVEID(map),UINT_MAX,position))return false;
            actor.ResetAction();actor.GetViewAround();actor.ReSetSTATE(EM_ACT_WAITING);
            GLMSG::SNETPC_REQ_RECALL_FB feedback;feedback.emFB=EMREQ_RECALL_FB_OK;
            feedback.sMAPID=SNATIVEID(map);feedback.vPOS=actor.m_vPos;
            field.SENDTOAGENT(actor.m_dwClientID,&feedback);return true;
        }
        inline bool Desired(GLGaeaServer& field,GLChar& actor,HunterSupplyTrip& trip,bool initial)
        {
            const HuntDeployment* deployed=field.GetRanLifeDeployment(actor.GetRanLifeUserNum());
            if(!deployed || !deployed->active || !field.IsRanLifeHuntEnabled(actor.GetRanLifeUserNum()) ||
                (!initial && deployed->map!=trip.originalMap))return false;
            SRANLIFE_DBDESIRED desired;COdbcManager* db=COdbcManager::GetInstance();
            if(!db || db->GetRanLifeDesiredState(actor.GetRanLifeUserNum(),desired)!=DB_OK ||
                !desired.bActive || desired.dwMode!=MODE_HUNT || desired.dwUserNum!=actor.GetRanLifeUserNum() ||
                desired.dwCharNum!=actor.m_dwCharID || desired.dwMapID!=deployed->map ||
                desired.dwFieldServerID!=field.GetFieldSvrID() || desired.dwChannel!=DWORD(field.GetServerChannel()) ||
                desired.llRevision<=0)return false;
            if(initial){trip.originalMap=desired.dwMapID;trip.revision=AdmissionRevision(desired.llRevision);return true;}
            return trip.Matches(desired.dwMapID,AdmissionRevision(desired.llRevision));
        }
        inline bool Return(GLGaeaServer& field,GLChar& actor,Runtime& state,DWORD now)
        {
            if(!TripCurrent(actor,state,now))
            {state.restoreRequired=false;state.trip.End(now);PublishHunterFieldState(field,actor,now);return false;}
            // Visiting an NPC can move within the original map as well.
            // A matching map ID does not prove that the hunter is back at
            // its farming position; complete the native spatial return.
            state.restoreRequired=true;
            Point destination;const bool resolved=field.ResolveRanLifeHuntSpawn(actor.GetRanLifeUserNum(),destination)!=FALSE;
            const D3DXVECTOR3 position=resolved ? D3DXVECTOR3(destination.x,destination.y,destination.z):state.originalPosition;
            const bool moved=Recall(field,actor,state.trip.originalMap,position,&state,now);
            if(moved)
            {
                // Purchase goes directly into inventory. Reload only after
                // returning to the deployment map, where the ordinary native
                // hunt admission permits its canonical offhand wear request.
                if(!state.potionTrip)RanLifePrepareRangedSupply(actor);
                state.restoreRequired=false;state.trip.End(now);
            }
            else state.trip.nextAction=now+500U;
            PublishHunterFieldState(field,actor,now);
            CConsoleMessage::GetInstance()->Write("RanLife supply return: user=%u map=%u result=%s",
                actor.GetRanLifeUserNum(),state.trip.originalMap,moved?"ok":"restore-required");
            EMITEM_TYPE type;DWORD stock=0,equipped=0;
            if(SupplyType(actor,type)){stock=Stock(actor,type);equipped=EquippedStock(actor,type);}
            CDebugSet::ToFileWithTime("RanLifeSupply-Field.log",
                "return user=%u map=%u stock=%u equipped=%u position=(%.1f,%.1f,%.1f) result=%s",
                actor.GetRanLifeUserNum(),state.trip.originalMap,stock,equipped,
                actor.m_vPos.x,actor.m_vPos.y,actor.m_vPos.z,moved?"ok":"restore-required");
            return moved;
        }
    }

    bool IsHunterSupplyBusy(const GLChar& actor)
    {const SupplyDetail::Runtime* state=SupplyDetail::Current(actor);return state && SupplyDetail::TripCurrent(actor,*state,GetTickCount());}
    unsigned long HunterSupplyVisitFlags(const GLChar& actor)
    {const SupplyDetail::Runtime* state=SupplyDetail::Current(actor);return state &&
        SupplyDetail::TripCurrent(actor,*state,GetTickCount())?(state->potionTrip?2UL:1UL):0UL;}
    bool HunterSupplyMatchesDesired(const GLChar& actor,UInt32 map,AdmissionRevision revision)
    {const SupplyDetail::Runtime* state=SupplyDetail::Current(actor);return state &&
        SupplyDetail::TripCurrent(actor,*state,GetTickCount()) && state->trip.Matches(map,revision);}

    bool MaintainHunterSupply(GLGaeaServer& field,GLChar& actor,unsigned long now)
    {
        using namespace SupplyDetail;
        if(!Identity(actor))return false;
        Runtime& state=states[actor.GetRanLifeUserNum()-20050];
        if(state.actor!=&actor || state.gaea!=actor.m_dwGaeaID ||
            strcmp(state.lease,actor.GetRanLifeLeaseToken()))
        {
            state=Runtime();state.actor=&actor;state.gaea=actor.m_dwGaeaID;
            StringCchCopyA(state.lease,37,actor.GetRanLifeLeaseToken());state.trip.retryAfter=now;
        }
        const bool owned=GetTownRole(actor)==TOWN_HUNTER && actor.m_pLandMan &&
            actor.GetRanLifeFieldServer()==&field &&
            field.GetCharID(actor.m_dwCharID)==&actor && field.GetChar(actor.m_dwGaeaID)==&actor &&
            field.GetByMapID(actor.m_sMapID)==actor.m_pLandMan && !field.IsReserveServerStop() &&
            !actor.IsServerAFK() && !actor.IsSTATE(EM_REQ_LOGOUT) && HasHunterFieldStateBinding(actor);
        if(!owned || (state.trip.active && (!TripCurrent(actor,state,now) || !Desired(field,actor,state.trip,false))))
        {
            if(state.trip.active){state.restoreRequired=false;state.trip.End(now);PublishHunterFieldState(field,actor,now);}
            return false; // Changed owner/revision/map or expired recovery never gets grace.
        }
        const bool safe=actor.IsValidBody() && !actor.m_bPassenger && !actor.m_bVehicle && !actor.m_bSTATE_STUN &&
            !actor.m_sTrade.Valid() && !actor.m_sPMarket.IsOpen() && !actor.VALID_HOLD_ITEM() &&
            !actor.m_sCONFTING.IsCONFRONTING() && !IsCommerceBusy(actor) &&
            actor.IsSTATE(EM_GETVA_AFTER);
        if(!safe)
        {
            if(state.trip.active)
            {state.restoreRequired=true;return true;} // Wait safely; retain only the original bounded proof.
            return false;
        }
        if(state.restoreRequired)
        {
            if(!HunterSupplyTrip::Ready(now,state.trip.nextAction))return true;
            state.trip.nextAction=now+500U;Return(field,actor,state,now);return true;
        }
        EMITEM_TYPE type;
        if(!SupplyType(actor,type))
        {
            if(state.trip.active)
            {
                state.restoreRequired=true;
                if(HunterSupplyTrip::Ready(now,state.trip.nextAction))
                {state.trip.nextAction=now+500U;Return(field,actor,state,now);}
                return true;
            }
            return false;
        }
        const DWORD stock=Stock(actor,type);
        if(state.trip.active)
        {
            if(!HunterSupplyTrip::Ready(now,state.trip.nextAction))return true;
            state.trip.nextAction=now+500;
            if(HunterSupplyTrip::Enough(stock) || HunterSupplyTrip::Ready(now,state.trip.deadline) || state.trip.failures>=2)
            {Return(field,actor,state,now);return true;}
            if(actor.m_sMapID.dwID!=state.trip.merchantMap)
            {state.restoreRequired=false;state.trip.End(now);return false;}
            PGLCROW npc=actor.m_pLandMan->GetCrow(state.trip.merchant);Offer offer;
            if(!npc || npc->m_sNativeID.dwID!=state.trip.merchantNative || !ReadOffer(actor,npc,type,offer,true))
            {++state.trip.failures;return true;}
            const D3DXVECTOR3 delta=actor.m_vPos-npc->GetPosition();
            if(D3DXVec3Length(&delta)>float(actor.GETBODYRADIUS()+npc->GetBodyRadius()+50))
            {++state.trip.failures;return true;}
            HunterNpcPurchaseCheck check;
            if(!CheckHunterNpcPurchase(actor,*npc,offer.channel,offer.x,offer.y,true,check) &&
                (!strcmp(check.reason,"money") || !strcmp(check.reason,"space")) &&
                SellHunterSupplyItem(field,actor,*npc))return true;
            if(!BuyOffer(actor,offer,type))++state.trip.failures;
            return true;
        }
        if(!HasHunterFieldStateBinding(actor) || !HunterSupplyTrip::NeedRefill(stock) ||
            !HunterSupplyTrip::Ready(now,state.trip.retryAfter))return false;
        state.trip.retryAfter=now+60000;
        if(!Desired(field,actor,state.trip,true) || actor.m_sMapID.dwID!=state.trip.originalMap)return false;
        Offer offer;DWORD merchantMap=actor.m_sMapID.dwID;
        if(!FindOffer(actor,actor.m_pLandMan,type,true,offer,true))
        {
            if(actor.m_wSchool>2)return false;
            const DWORD schoolMaps[3]={2,5,8};merchantMap=schoolMaps[actor.m_wSchool];
            const SMAPNODE* school=field.FindMapNode(SNATIVEID(merchantMap));
            if(!school || school->dwFieldSID!=field.GetFieldSvrID() ||
                school->sLEVEL_REQUIRE.ISCOMPLETE(&actor)!=EMREQUIRE_COMPLETE ||
                !FindOffer(actor,field.GetByMapID(SNATIVEID(merchantMap)),type,false,offer,true))return false;
        }
        D3DXVECTOR3 destination;
        if(!GroundNearMerchant(offer.npc->m_pLandMan,offer.npc,actor,destination))return false;
        state.originalPosition=actor.m_vPos;
        state.potionTrip=false;
        state.trip.Begin(state.trip.originalMap,merchantMap,offer.npc->m_dwGlobID,
            offer.npc->m_sNativeID.dwID,state.trip.revision,now);
        state.generation=HunterFieldStateGeneration(actor);
        field.StopRanLifeHunt(actor.m_dwCharID);actor.StopRanLifeCombat();
        if(!Recall(field,actor,merchantMap,destination))
        {
            if(actor.m_sMapID.dwID!=state.trip.originalMap)
            {state.restoreRequired=true;PublishHunterFieldState(field,actor,now);return true;}
            state.trip.End(now);return false;
        }
        PublishHunterFieldState(field,actor,now);
        CConsoleMessage::GetInstance()->Write("RanLife supply visit: user=%u type=%u stock=%u merchant=%u map=%u return-map=%u",
            actor.GetRanLifeUserNum(),DWORD(type),stock,offer.npc->m_dwGlobID,merchantMap,state.trip.originalMap);
        return true;
    }

    bool MaintainActiveHunterSupply(GLGaeaServer& field,GLChar& actor,unsigned long now)
    {
        const SupplyDetail::Runtime* current=SupplyDetail::Current(actor);
        if(!current || !current->trip.active || current->potionTrip)return false;
        // Even a failed/expired visit gets one exclusive cleanup slice. Do
        // not let boxes, equipment or progression hide its return/timeout.
        MaintainHunterSupply(field,actor,now);
        return true;
    }
    bool HunterSupplyRefillDue(GLChar& actor,unsigned long now)
    {
        if(!SupplyDetail::Identity(actor) || GetTownRole(actor)!=TOWN_HUNTER ||
            !HasHunterFieldStateBinding(actor))return false;
        const SupplyDetail::Runtime* state=SupplyDetail::Current(actor);
        if(state && (state->trip.active || !HunterSupplyTrip::Ready(now,state->trip.retryAfter)))return false;
        EMITEM_TYPE type;
        return SupplyDetail::SupplyType(actor,type) && HunterSupplyTrip::NeedRefill(SupplyDetail::Stock(actor,type));
    }
}
