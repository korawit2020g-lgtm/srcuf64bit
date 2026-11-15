// Include once after native Field, actor, CrowData and inventory definitions.
#include "RanLifeSupplyPurchaseField.h"
#include <float.h>
namespace RanLife
{
    namespace NpcPurchaseDetail
    {
        inline bool Finite(float value){return value==value && value>=-FLT_MAX && value<=FLT_MAX;}
        inline bool Fail(HunterNpcPurchaseCheck& result,const char* reason)
        {result.reason=reason;return false;}
    }
    bool CheckHunterNpcPurchase(GLChar& actor,GLCrow& npc,DWORD tab,
        WORD x,WORD y,bool requireNearby,HunterNpcPurchaseCheck& result)
    {
        using namespace NpcPurchaseDetail;
        result=HunterNpcPurchaseCheck();result.npcNative=npc.m_sNativeID.dwID;
        result.contribution=actor.m_llContributionPoint;result.activity=actor.m_dwActivityPoint;
        result.pkRate=actor.GET_PK_SHOP2BUY();
        if(!npc.m_pLandMan)return Fail(result,"npc-no-land");
        if(npc.GetCrow()!=CROW_NPC || npc.m_pLandMan->GetCrow(npc.m_dwGlobID)!=&npc)
            return Fail(result,"npc-not-live");
        result.commission=npc.m_pLandMan->m_fCommissionRate;
        if(requireNearby)
        {
            if(!actor.m_pLandMan || actor.m_pLandMan!=npc.m_pLandMan)return Fail(result,"npc-wrong-land");
            const D3DXVECTOR3 delta=actor.m_vPos-npc.GetPosition();
            const float distance=D3DXVec3Length(&delta);
            if(!Finite(distance) || distance>float(npc.GetBodyRadius()+actor.GETBODYRADIUS()+50))
                return Fail(result,"npc-distance");
        }
        // Match MsgReqBuyFromNpc's global native lookup, not a cached runtime
        // CrowData pointer which could be stale after data reload.
        PCROWDATA data=GLCrowDataMan::GetInstance().GetCrowData(npc.m_sNativeID);
        if(!data)return Fail(result,"npc-data");
        if(!data->m_sNpcTalkDlg.IsMARKET())return Fail(result,"not-market");
        if(tab>=data->GetSaleNum())return Fail(result,"sale-channel");
        GLInventory* inventory=data->GetSaleInven(tab);
        if(!inventory)return Fail(result,"sale-inventory");
        SINVENITEM* entry=inventory->GetItem(x,y);
        if(!entry)return Fail(result,"sale-slot");
        result.item=entry->sItemCustom.sNativeID.dwID;
        SITEM* item=GLItemMan::GetInstance().GetItem(entry->sItemCustom.sNativeID);
        if(!item)return Fail(result,"item-data");
        result.requiredContribution=item->sBasicOp.dwReqContributionPoint;
        result.requiredActivity=item->sBasicOp.dwReqActivityPoint;
        result.pile=item->ISPILE();result.pack=result.pile?item->GETAPPLYNUM():1;
        result.sizeX=item->sBasicOp.wInvenSizeX;result.sizeY=item->sBasicOp.wInvenSizeY;
        // Preserve the native order and its unconditional CP comparison below,
        // including a negative saved CP balance for a zero-CP cash item.
        if(result.requiredContribution && result.contribution<result.requiredContribution)
            return Fail(result,"contribution");
        if(result.requiredActivity && result.activity<result.requiredActivity)return Fail(result,"activity");
        if(result.pkRate==0.0f)return Fail(result,"shop-rate-zero");
        if(!Finite(result.pkRate) || !Finite(result.commission))return Fail(result,"shop-rate-invalid");
        volatile float rate=result.pkRate+result.commission;
        volatile float fraction=rate*0.01f;
        LONGLONG price=data->GetNpcSellPrice(item->sBasicOp.sNativeID.dwID);
        if(!price)
        {
            volatile float calculated=LONGLONG(item->sBasicOp.dwBuyPrice)*fraction;
            if(!Finite(calculated) || calculated<0 || double(calculated)>=9.223372036854775808e18)
                return Fail(result,"price-invalid");
            price=LONGLONG(calculated);
        }
        result.price=price;
        if(price<0)return Fail(result,"price-invalid");
        if(actor.m_lnMoney<price)return Fail(result,"money");
        if(result.contribution<result.requiredContribution)return Fail(result,"contribution");
        if(result.pile)
        {
            if(!result.pack || !item->sDrugOp.wPileNum || !result.sizeX || !result.sizeY)
                return Fail(result,"pack-invalid");
            result.space=actor.m_cInventory.ValidPileInsrt(result.pack,item->sBasicOp.sNativeID,
                item->sDrugOp.wPileNum,result.sizeX,result.sizeY)!=FALSE;
        }
        else
        {
            WORD freeX=0,freeY=0;
            result.space=actor.m_cInventory.FindInsrtable(result.sizeX,result.sizeY,freeX,freeY)!=FALSE;
        }
        if(!result.space)return Fail(result,"space");
        result.reason="ok";return true;
    }
}
