// Include once at global scope after the native Field/actor/item messages.
#include "RanLifeConsumableField.h"
#include "RanLifeTownField.h"
#include "RanLifeSupplyField.h"
#include "../F6PotionRules.h"
#include "../GLBotSystem/BotCardPolicy.h"
#include <string.h>
namespace RanLife
{
    namespace ConsumableDetail
    {
        struct Runtime
        {
            GLChar* actor;DWORD gaea,nextPotion,nextBuff;char lease[37];
            bool bound,potionScheduled,buffScheduled,cached;WORD x,y;SNATIVEID item;
            Runtime():actor(NULL),gaea(GAEAID_NULL),nextPotion(0),nextBuff(0),bound(false),
                potionScheduled(false),buffScheduled(false),cached(false),x(0),y(0),item(NATIVEID_NULL()){lease[0]=0;}
        };
        static Runtime states[450];
        inline bool Due(DWORD now,DWORD deadline){return DWORD(now-deadline)<0x80000000U;}
        inline bool Ready(GLChar& actor,bool allowSupply=false)
        {
            GLGaeaServer* field=actor.GetRanLifeFieldServer();
            const char* lease=actor.GetRanLifeLeaseToken();
            return actor.IsRanLifePersistent() && actor.GetRanLifeUserNum()>=20050U &&
                actor.GetRanLifeUserNum()<=20499U && actor.m_dwCharID==actor.GetRanLifeUserNum() &&
                actor.GetUserID()==actor.GetRanLifeUserNum() && lease && memchr(lease,0,37) && strlen(lease)==36 &&
                field && actor.m_pLandMan && field->GetCharID(actor.m_dwCharID)==&actor &&
                field->GetChar(actor.m_dwGaeaID)==&actor && field->GetByMapID(actor.m_sMapID)==actor.m_pLandMan &&
                GetTownRole(actor)==TOWN_HUNTER && field->IsRanLifeHuntEnabled(actor.GetRanLifeUserNum()) &&
                !field->IsReserveServerStop() && !field->m_bEmptyMsg && actor.IsSTATE(EM_GETVA_AFTER) &&
                !actor.IsSTATE(EM_REQ_LOGOUT) && !actor.IsSTATE(EM_ACT_DIE) && !actor.IsSTATE(EM_ACT_WAITING) &&
                actor.IsValidBody() && actor.GetNowHP()>0 && !actor.IsServerAFK() &&
                !actor.m_bPassenger && !actor.m_bVehicle && !actor.m_sTrade.Valid() &&
                !actor.m_sPMarket.IsOpen() && !actor.m_sCONFTING.IsCONFRONTING() &&
                !actor.VALID_HOLD_ITEM() && (allowSupply || !IsHunterSupplyBusy(actor));
        }
        inline Runtime& State(GLChar& actor)
        {
            Runtime& state=states[actor.GetRanLifeUserNum()-20050U];
            if(!state.bound || state.actor!=&actor || state.gaea!=actor.m_dwGaeaID ||
                strcmp(state.lease,actor.GetRanLifeLeaseToken()))
            {
                state=Runtime();state.bound=true;state.actor=&actor;state.gaea=actor.m_dwGaeaID;
                StringCchCopyA(state.lease,37,actor.GetRanLifeLeaseToken());
            }
            return state;
        }
        inline int Threshold(DWORD value){return value>100U?100:value<1U?1:int(value);}
        inline DWORD PotionInterval(GLChar& actor)
        {
            float seconds=actor.GetRanLifeFieldServer()->GetAutoPotionDelay();
            // NaN/infinite, nonpositive or unreasonable settings fail back
            // to the native default. Keep the per-actor queue bounded.
            if(!(seconds>=0.05f && seconds<=10.0f))seconds=0.5f;
            return DWORD(seconds*1000.0f+0.999f);
        }
        inline EMITEM_DRUG Normalize(EMITEM_DRUG drug)
        {
            // Preserve the old AI's recovery+cleanse potions without changing
            // the shared player F6 policy or inventing cleanse-only use.
            if(drug==ITEM_DRUG_HP_CURE)return ITEM_DRUG_HP;
            if(drug==ITEM_DRUG_HP_MP_SP_CURE)return ITEM_DRUG_HP_MP_SP;
            return drug;
        }
        inline unsigned DrugMask(EMITEM_DRUG drug)
        {
            switch(Normalize(drug))
            {
            case ITEM_DRUG_HP:return 1;case ITEM_DRUG_MP:return 2;case ITEM_DRUG_SP:return 4;
            case ITEM_DRUG_HP_MP:return 3;case ITEM_DRUG_MP_SP:return 6;case ITEM_DRUG_HP_MP_SP:return 7;
            default:return 0;
            }
        }
        inline bool Usable(GLChar& actor,SINVENITEM* inventory,SITEM*& item)
        {
            if(!inventory || actor.m_cInventory.FindPosItem(inventory->wPosX,inventory->wPosY)!=inventory)return false;
            item=GLItemMan::GetInstance().GetItem(inventory->sItemCustom.sNativeID);
            if(item && (item->sBasicOp.dwFlags&ITEM_TIMELMT))
            {
                // Native inventory expiry skips server AI. Enforce the same
                // born-time plus lifetime boundary before every AI use.
                const __time64_t born=inventory->sItemCustom.tBORNTIME;
                const __time64_t lifetime=item->sDrugOp.tTIME_LMT;
                const __time64_t now=CTime::GetCurrentTime().GetTime();
                if(!item->IsTIMELMT() || lifetime<=0 || born<=0 || now<born ||
                    now-born>lifetime)return false; // Subtraction avoids expiry-add overflow.
            }
            return item && BOTCARD::HasUsableCount(inventory->sItemCustom.wTurnNum,item->sDrugOp.wPileNum) &&
                actor.SIMPLE_CHECK_ITEM(inventory->sItemCustom.sNativeID) && !actor.IsCoolTime(inventory->sItemCustom.sNativeID);
        }
        struct Consumption
        {
            SNATIVEID item;WORD x,y,count;
            explicit Consumption(const SINVENITEM& inventory):item(inventory.sItemCustom.sNativeID),
                x(inventory.wPosX),y(inventory.wPosY),count(inventory.sItemCustom.wTurnNum){}
        };
        inline bool Consumed(GLChar& actor,const Consumption& before)
        {
            // A handler's S_OK is not consumption proof. Resolve the cell
            // again because native use may have deleted its original object.
            SINVENITEM* after=actor.m_cInventory.FindPosItem(before.x,before.y);
            return !after || after->sItemCustom.sNativeID!=before.item || after->sItemCustom.wTurnNum<before.count;
        }
        inline bool Active(GLChar& actor,SNATIVEID id,WORD rank,bool& stronger)
        {
            bool active=false;
            for(int i=0;i<SKILLFACT_SIZE;++i)
            {
                const SSKILLFACT& fact=actor.m_sSKILLFACT[i];
                if(fact.sNATIVEID!=id || fact.fAGE<=0)continue;
                if(fact.wLEVEL>rank)stronger=true;
                if(fact.wLEVEL>=rank)active=true;
            }
            return active;
        }
        inline bool BuffDue(GLChar& actor,const SITEM& item)
        {
            const EMITEM_TYPE type=item.sBasicOp.emItemType;
            if(type==ITEM_FOOD)
            {
                const SNATIVEID id=item.sSkillBookOp.sSkill_ID;
                if(actor.m_pLandMan->IsLunchBoxForbid() || id==NATIVEID_NULL() ||
                    !GLSkillMan::GetInstance().GetData(id))return false;
                bool freeSlot=false;
                for(int i=0;i<FITEMFACT_SIZE;++i)
                {
                    const SFITEMFACT& fact=actor.m_sFITEMFACT[i];
                    if(fact.sNATIVEID==id && fact.fAGE>0)return false;
                    if(fact.bENABLE && (fact.sNATIVEID==NATIVEID_NULL() || fact.fAGE<=0))freeSlot=true;
                }
                return freeSlot;
            }
            const int count=type==ITEM_BUFFCARD_BA?1:type==ITEM_BUFFCARD_FULL?MAX_NPC_SELFBUFF:
                type==ITEM_BUFFCARD_NO_BA?MAX_NPC_SELFBUFF-1:0;
            bool configured=false,missing=false,stronger=false;
            for(int i=0;i<count;++i)
            {
                const SNATIVEID id=type==ITEM_BUFFCARD_BA?GLCONST_CHAR::m_sSelfBuffBAOnly.sidSkill:
                    type==ITEM_BUFFCARD_FULL?GLCONST_CHAR::m_sSelfBuffFull[i].sidSkill:GLCONST_CHAR::m_sSelfBuffFullNoBA[i].sidSkill;
                const WORD rank=type==ITEM_BUFFCARD_BA?GLCONST_CHAR::m_sSelfBuffBAOnly.wLevel:
                    type==ITEM_BUFFCARD_FULL?GLCONST_CHAR::m_sSelfBuffFull[i].wLevel:GLCONST_CHAR::m_sSelfBuffFullNoBA[i].wLevel;
                const GLSKILL* skill=id==NATIVEID_NULL()?NULL:GLSkillMan::GetInstance().GetData(id);
                if(!skill)continue;
                if(rank>=SKILL::MAX_LEVEL || rank>=skill->m_sBASIC.dwMAXLEVEL)return false;
                configured=true;if(!Active(actor,id,rank,stronger))missing=true;
            }
            // Native card handlers reapply the whole configured group. Never
            // use a lower-rank card that would overwrite a stronger member.
            return configured && missing && !stronger;
        }
    }

    bool TryHunterF6Potion(GLChar& actor,DWORD hpSet,DWORD mpSet,DWORD spSet,bool requirePlayerFeature)
    {
        // GLChar::FrameMove excludes these exact AI hunters from its old F6
        // scheduler; this adapter is their sole potion owner.
        // Persistent AI retain their server-owned potion policy even if the
        // human UI feature is disabled; callers may explicitly opt into it.
        if((requirePlayerFeature && !RANPARAM::bUseAutoPotion) ||
            !ConsumableDetail::Ready(actor,true) || actor.m_bProhibitPotion)return false;
        ConsumableDetail::Runtime& state=ConsumableDetail::State(actor);
        const DWORD now=GetTickCount();
        if(state.potionScheduled && !ConsumableDetail::Due(now,state.nextPotion))return false;
        state.potionScheduled=true;state.nextPotion=now+ConsumableDetail::PotionInterval(actor);
        const int hp=ConsumableDetail::Threshold(hpSet),mp=ConsumableDetail::Threshold(mpSet),sp=ConsumableDetail::Threshold(spSet);
        bool used=false;unsigned attemptedMask=0;
        for(unsigned attempt=0;attempt<3U;++attempt)
        {
            if(!ConsumableDetail::Ready(actor,true) || actor.m_bProhibitPotion)break;
            const bool hpAllowed=!actor.m_pLandMan->m_bPVPTyrannyMap;
            const bool needHP=hpAllowed && F6PotionRules::Percent(actor.m_sHP.wNow,actor.m_sHP.wMax)<=hp;
            const bool needMP=F6PotionRules::Percent(actor.m_sMP.wNow,actor.m_sMP.wMax)<=mp;
            const bool needSP=F6PotionRules::Percent(actor.m_sSP.wNow,actor.m_sSP.wMax)<=sp;
            SINVENITEM* best=NULL;unsigned bestScore=0,bestMask=0,scanned=0;
            // Resolve inventory anew after every native use: it may have
            // deleted its original cell or changed recovery/cooldown state.
            GLInventory::CELL_MAP* items=actor.m_cInventory.GetItemList();
            for(GLInventory::CELL_MAP_ITER i=items->begin();i!=items->end() && scanned<512U;++i,++scanned)
            {
                SITEM* item=NULL;SINVENITEM* inventory=i->second;
                if(!ConsumableDetail::Usable(actor,inventory,item) || item->sBasicOp.emItemType!=ITEM_CURE)continue;
                const EMITEM_DRUG drug=ConsumableDetail::Normalize(item->sDrugOp.emDrug);
                const unsigned mask=ConsumableDetail::DrugMask(drug);
                if(!mask || (mask&attemptedMask) || ((mask&1U) && actor.m_pLandMan->IsBlockHPPotion()) ||
                    !F6PotionRules::ShouldUse(drug,actor.m_sHP.wNow,actor.m_sHP.wMax,actor.m_sMP.wNow,actor.m_sMP.wMax,
                        actor.m_sSP.wNow,actor.m_sSP.wMax,hp,mp,sp,hpAllowed))continue;
                const unsigned score=((mask&1U) && needHP?4U:0U)+((mask&2U) && needMP?2U:0U)+((mask&4U) && needSP?1U:0U);
                if(score>bestScore){best=inventory;bestScore=score;bestMask=mask;if(score==7U)break;}
            }
            if(!best)break;
            const ConsumableDetail::Consumption before(*best);
            const WORD beforeHP=actor.m_sHP.wNow,beforeMP=actor.m_sMP.wNow,beforeSP=actor.m_sSP.wNow;
            GLMSG::SNETPC_REQ_INVENDRUG request;request.wPosX=best->wPosX;request.wPosY=best->wPosY;
            // One attempt per resource in this timed batch, even on native
            // rejection. A combined potion reserves all of its covered bits.
            attemptedMask|=bestMask;
            actor.MsgReqInvenDrug(reinterpret_cast<NET_MSG_GENERIC*>(&request));
            // Timed non-instance potions heal repeatedly without losing a
            // count. S_OK alone is never proof of a native effect.
            if(ConsumableDetail::Consumed(actor,before) ||
                ((bestMask&1U) && actor.m_sHP.wNow>beforeHP) ||
                ((bestMask&2U) && actor.m_sMP.wNow>beforeMP) ||
                ((bestMask&4U) && actor.m_sSP.wNow>beforeSP))used=true;
        }
        return used;
    }

    bool TryHunterF5BuffItem(GLChar& actor,DWORD now)
    {
        if(!ConsumableDetail::Ready(actor) || !actor.IsACTION(GLAT_IDLE) || actor.m_actorMove.PathIsActive() ||
            actor.m_bSTATE_STUN)return false;
        ConsumableDetail::Runtime& state=ConsumableDetail::State(actor);
        if(state.buffScheduled && !ConsumableDetail::Due(now,state.nextBuff))return false;
        state.buffScheduled=true;state.nextBuff=now+8000U;
        SINVENITEM* selected=state.cached?actor.m_cInventory.FindPosItem(state.x,state.y):NULL;SITEM* item=NULL;
        if(!selected || selected->sItemCustom.sNativeID!=state.item ||
            !ConsumableDetail::Usable(actor,selected,item) || !ConsumableDetail::BuffDue(actor,*item))selected=NULL;
        if(!selected)
        {
            state.cached=false;unsigned scanned=0;
            GLInventory::CELL_MAP* items=actor.m_cInventory.GetItemList();
            for(GLInventory::CELL_MAP_ITER i=items->begin();i!=items->end() && scanned<512U;++i,++scanned)
                if(ConsumableDetail::Usable(actor,i->second,item) && ConsumableDetail::BuffDue(actor,*item))
                {selected=i->second;break;}
        }
        if(!selected)return false;
        state.cached=true;state.x=selected->wPosX;state.y=selected->wPosY;state.item=selected->sItemCustom.sNativeID;
        const ConsumableDetail::Consumption before(*selected);
        if(item->sBasicOp.emItemType==ITEM_BUFFCARD_BA)
        {GLMSG::SNETPC_REQ_SELFBUFF_BA_ONLY request;request.wPosX=state.x;request.wPosY=state.y;
            actor.MsgReqSelfBuffBAOnly(reinterpret_cast<NET_MSG_GENERIC*>(&request));}
        else if(item->sBasicOp.emItemType==ITEM_BUFFCARD_FULL)
        {GLMSG::SNETPC_REQ_SELFBUFF_FULL request;request.wPosX=state.x;request.wPosY=state.y;
            actor.MsgReqSelfBuffFull(reinterpret_cast<NET_MSG_GENERIC*>(&request));}
        else if(item->sBasicOp.emItemType==ITEM_BUFFCARD_NO_BA)
        {GLMSG::SNETPC_REQ_SELFBUFF_FULL_NO_BA request;request.wPosX=state.x;request.wPosY=state.y;
            actor.MsgReqSelfBuffFullNoBA(reinterpret_cast<NET_MSG_GENERIC*>(&request));}
        else
        {GLMSG::SNET_INVEN_CONSUME_FOOD request;request.wPosX=state.x;request.wPosY=state.y;
            actor.MsgReqConsumeFood(reinterpret_cast<NET_MSG_GENERIC*>(&request));}
        return ConsumableDetail::Consumed(actor,before);
    }
}
