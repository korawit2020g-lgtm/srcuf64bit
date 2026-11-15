#pragma once
// Native types must be included by the caller. Shared OPEN/BUY/adapter proof.
#include "RanLifeCommercePolicy.h"
#include <string.h>
namespace RanLife
{
    inline bool CommercePileCategory(SITEM& item)
    {
        return item.sBasicOp.emItemType==ITEM_GRINDING ||
            (item.sBasicOp.emItemType==ITEM_CURE &&
             (item.sDrugOp.emDrug==ITEM_DRUG_HP || item.sDrugOp.emDrug==ITEM_DRUG_MP || item.sDrugOp.emDrug==ITEM_DRUG_SP));
    }
    inline bool CommerceStockAllowed(const SITEMCUSTOM& custom,SITEM& item)
    {
        if(item.IsTIMELMT())return false;
        SITEM* disguise=GLItemMan::GetInstance().GetItem(custom.nidDISGUISE);
        return CommerceEligibleMobStock(custom.cGenType,custom.lnGenNum,
            item.sBasicOp.IsEXCHANGE(),item.sBasicOp.IsEVENT(),item.ISPILE(),
            item.sBasicOp.emItemType==ITEM_QITEM,
            custom.dwPetID!=0 || custom.dwVehicleID!=0 || item.sBasicOp.emItemType==ITEM_PET_CARD ||
                item.sBasicOp.emItemType==ITEM_VEHICLE,
            !disguise || (disguise->sBasicOp.IsEXCHANGE() && !disguise->sBasicOp.IsEVENT()),CommercePileCategory(item));
    }
    inline bool CommerceSingleStack(GLChar& actor,const SITEMCUSTOM& custom)
    {
        DWORD count=0;
        GLInventory::CELL_MAP* items=actor.m_cInventory.GetItemList();
        for(GLInventory::CELL_MAP_ITER i=items->begin();i!=items->end();++i)
            if(i->second && i->second->sItemCustom.sNativeID==custom.sNativeID)++count;
        return count==1;
    }
    inline LONGLONG CommerceNpcMedicinePrice(GLChar& actor,SITEM& item)
    {
        if(!actor.m_pLandMan || !item.GETAPPLYNUM() || item.sBasicOp.dwReqContributionPoint ||
            item.sBasicOp.dwReqActivityPoint)return 0;
        LONGLONG best=0;GLLandMan* maps[4]={actor.m_pLandMan,NULL,NULL,NULL};
        GLGaeaServer* field=actor.GetRanLifeFieldServer();
        if(field){maps[1]=field->GetByMapID(SNATIVEID(2,0));maps[2]=field->GetByMapID(SNATIVEID(5,0));maps[3]=field->GetByMapID(SNATIVEID(8,0));}
        for(DWORD map=0;map<4;++map)
        {
          GLLandMan* land=maps[map];if(!land)continue;
          bool duplicate=false;for(DWORD previous=0;previous<map;++previous)if(maps[previous]==land)duplicate=true;
          if(duplicate)continue;
          for(DWORD id=0;id<MAXCROW;++id)
          {
            PGLCROW npc=land->GetCrow(id);
            if(!npc || npc->GetCrow()!=CROW_NPC || npc->m_pLandMan!=land ||
                !npc->m_pCrowData || !npc->m_pCrowData->m_sNpcTalkDlg.IsMARKET())continue;
            for(DWORD channel=0;channel<npc->m_pCrowData->GetSaleNum() && channel<32U;++channel)
            {
                GLInventory* sale=npc->m_pCrowData->GetSaleInven(channel);if(!sale)continue;
                GLInventory::CELL_MAP* items=sale->GetItemList();DWORD checked=0;
                for(GLInventory::CELL_MAP_ITER i=items->begin();i!=items->end() && checked<256U;++i,++checked)
                {
                    if(!i->second || i->second->sItemCustom.sNativeID!=item.sBasicOp.sNativeID)continue;
                    LONGLONG price=npc->m_pCrowData->GetNpcSellPrice(item.sBasicOp.sNativeID.dwID);
                    if(!price)
                    {
                        const float rate=actor.GET_PK_SHOP2BUY()+land->m_fCommissionRate;
                        if(!(rate>0.0f) || rate>10000.0f)continue;
                        price=LONGLONG(item.sBasicOp.dwBuyPrice*(rate*0.01f));
                    }
                    const LONGLONG unit=CommerceMedicinePrice(price,item.GETAPPLYNUM());
                    if(unit>0 && (!best || unit<best))best=unit;
                }
            }
          }
        }
        return best;
    }
    inline LONGLONG CommerceItemUnitPrice(GLChar& actor,const SITEMCUSTOM& custom,SITEM& item,DWORD quantity)
    {
        if(!quantity || quantity>50000U)return 0;
        const DWORD seed=custom.sNativeID.dwID^DWORD(custom.lnGenNum)^DWORD(custom.lnGenNum>>32);
        if(item.sBasicOp.emItemType==ITEM_SUIT)
        {
            if(item.sSuitOp.emSuit==SUIT_FINGER && item.sBasicOp.wReqLevelDW==120)return CommerceRingPrice(seed);
            const DWORD price=CommerceGearPrice(item.sBasicOp.wReqLevelDW);if(price)return price;
        }
        if(item.sBasicOp.emItemType==ITEM_GRINDING)
        {
            if(item.sGrindingOp.emTYPE>=EMGRINDING_RESIST_FIRE && item.sGrindingOp.emTYPE<=EMGRINDING_RESIST_SPIRIT)
                return CommerceElementPrice(seed);
            if(custom.sNativeID==SNATIVEID(11,0) || custom.sNativeID==SNATIVEID(11,1))return 250000;
            if(custom.sNativeID==SNATIVEID(11,4) || custom.sNativeID==SNATIVEID(11,6))return 350000;
            return CommerceUpgradePrice(item.sGrindingOp.emLEVEL>=EMGRINDING_LEVEL_HIGH);
        }
        if(item.sBasicOp.emItemType==ITEM_CURE && CommercePileCategory(item))return CommerceNpcMedicinePrice(actor,item);
        return CommerceStackUnitPrice(CommerceTrialPrice(actor.m_dwCharID,custom.sNativeID.dwID,
            custom.lnGenNum,custom.cFieldID,custom.cChnID),quantity);
    }
    inline bool CommerceListingValid(GLChar& actor,const SSALEITEM& sale,DWORD quantity)
    {
        if(actor.VALID_HOLD_ITEM() || actor.m_sTrade.Valid() || sale.bSOLD ||
            !quantity || quantity>sale.dwNUMBER || sale.dwNUMBER>50000U ||
            sale.llPRICE<=0 || sale.llPRICE>1000000000LL)return false;
        SITEM* definition=GLItemMan::GetInstance().GetItem(sale.sITEMCUSTOM.sNativeID);
        SINVENITEM* actual=actor.m_cInventory.GetItem(sale.sINVENPOS.wMainID,sale.sINVENPOS.wSubID);
        if(!definition || !actual ||
            !CommerceStockAllowed(sale.sITEMCUSTOM,*definition) ||
            sale.llPRICE!=CommerceItemUnitPrice(actor,sale.sITEMCUSTOM,*definition,sale.dwNUMBER))return false;
        if(!definition->ISPILE())return sale.dwNUMBER==1 && quantity==1 &&
            !memcmp(&actual->sItemCustom,&sale.sITEMCUSTOM,sizeof(SITEMCUSTOM));
        // Native DoSale changes remaining dwNUMBER while its original custom
        // snapshot retains the opening count. Every other byte stays immutable.
        SITEMCUSTOM expected=sale.sITEMCUSTOM;expected.wTurnNum=actual->sItemCustom.wTurnNum;
        return CommercePileCategory(*definition) && CommerceSingleStack(actor,sale.sITEMCUSTOM) &&
            !memcmp(&actual->sItemCustom,&expected,sizeof(SITEMCUSTOM)) &&
            sale.dwNUMBER<=sale.sITEMCUSTOM.wTurnNum &&
            actual->sItemCustom.wTurnNum==sale.dwNUMBER && quantity<=actual->sItemCustom.wTurnNum;
    }
    inline DWORD CommerceStockPriority(SITEM& item)
    {
        if(item.sBasicOp.emItemType==ITEM_SUIT && item.sBasicOp.wReqLevelDW>=110 && item.sBasicOp.wReqLevelDW<=135)return 5;
        if(item.sBasicOp.emItemType==ITEM_GRINDING)return 4;
        if(item.sBasicOp.emItemType==ITEM_CURE && CommercePileCategory(item))return 3;
        return 1;
    }
}
