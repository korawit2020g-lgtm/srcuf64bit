#pragma once
#include "GLItemMan.h"
#include "GLInventory.h"
#include <memory>
#include <vector>
#include "../../Lib_Network/UFAccountRewardDatabase.h"

namespace UFAccountReward
{
    enum { ArmorQuest=9020, PetQuest=9021, ArmorDexQuest=9022, ArmorSpiQuest=9023 };
    enum Branch { Pow=0, Dex=1, Spi=2 };
    inline bool StationaryForReward(EMACTIONTYPE action)
    { return action==GLAT_IDLE || action==GLAT_TALK; }
    inline bool IsArmorQuest(DWORD id) { return id==ArmorQuest || id==ArmorDexQuest || id==ArmorSpiQuest; }
    inline bool IsQuest(DWORD id) { return IsArmorQuest(id) || id==PetQuest; }
    inline DWORD RewardKey(DWORD id) { return IsArmorQuest(id) ? 195 : (id==PetQuest ? 260 : 0); }
    inline unsigned BranchFromQuest(DWORD id) { return id==ArmorDexQuest ? Dex : (id==ArmorSpiQuest ? Spi : Pow); }
    inline int ClassIndex(DWORD mask)
    {
        static const DWORD classes[5]={65,130,260,520,3072};
        if(!mask || (mask&(mask-1))) return -1;
        for(int i=0;i<5;++i) if(classes[i]&mask) return i;
        return -1;
    }
    inline SNATIVEID WeaponID(int cls,unsigned branch)
    {
        SNATIVEID id(false);
        static const WORD weapons[5][3]={{388,387,389},{395,391,393},{397,396,399},{401,0,403},{405,404,406}};
        if(cls>=0 && cls<5 && branch<=Spi && weapons[cls][branch])
        { id.wMainID=401;id.wSubID=weapons[cls][branch]; }
        return id;
    }
    inline bool BranchAllowed(DWORD mask,unsigned branch)
    { return WeaponID(ClassIndex(mask),branch)!=SNATIVEID(false); }
    inline SNATIVEID ItemID(DWORD reward,int cls,unsigned slot,unsigned branch=Pow)
    {
        SNATIVEID id(false);
        static const WORD bases[5]={61,66,71,76,241};
        if(reward==195 && cls>=0 && cls<5 && slot<4) { id.wMainID=240;id.wSubID=WORD(bases[cls]+slot); }
        else if(reward==195 && slot==4) return WeaponID(cls,branch);
        else if(reward==260 && cls>=0 && cls<5 && slot==0) { id.wMainID=224;id.wSubID=1; }
        return id;
    }
    inline bool DefinitionSafe(const SITEM* item,DWORD reward,int cls,unsigned slot,unsigned branch=Pow)
    {
        if(cls<0 || cls>=5 || (reward==195 && (slot>=5 || WeaponID(cls,branch)==SNATIVEID(false))) ||
            (reward==260 && slot!=0) || !item || item->sBasicOp.sNativeID!=ItemID(reward,cls,slot,branch) ||
            !item->sBasicOp.bEnable || !item->sBasicOp.wInvenSizeX || !item->sBasicOp.wInvenSizeY || item->ISPILE()) return false;
        if(reward==195)
        {
            static const EMSUIT suits[4]={SUIT_UPPER,SUIT_LOWER,SUIT_FOOT,SUIT_HAND};
            static const DWORD classes[5]={65,130,260,520,3072};
            if(item->sBasicOp.emItemType!=ITEM_SUIT ||
                (item->sBasicOp.dwReqCharClass&classes[cls])!=classes[cls] ||
                !(item->sBasicOp.dwFlags&ITEM_TIMELMT) || item->sDrugOp.tTIME_LMT!=604800) return false;
            if(slot<4) return item->sSuitOp.emSuit==suits[slot] && item->sBasicOp.wReqLevelDW==195 && item->sBasicOp.wReqLevelUP==0;
            return item->sSuitOp.emSuit==SUIT_HANDHELD && item->sBasicOp.wReqLevelDW<=195 &&
                (!item->sBasicOp.wReqLevelUP || item->sBasicOp.wReqLevelUP>=195);
        }
        return reward==260 && item->sBasicOp.emItemType==ITEM_PET_CARD &&
            !(item->sBasicOp.dwFlags&ITEM_TIMELMT) && !item->sDrugOp.tTIME_LMT &&
            item->sPet.emPetType==PET_TYPE_D && item->sPet.sPetID.wMainID==64 &&
            item->sPet.sPetID.wSubID==56 && !item->sPet.dwPetID;
    }
    // Prepare all rewards in a private bag. No live mutation before SQL commit.
    inline Result Prepare(GLInventory& source,DWORD reward,DWORD mask,__time64_t born,
        GLInventory& working,std::vector<SINVENITEM>& inserted,unsigned branch=Pow)
    {
        const int cls=ClassIndex(mask);if(cls<0) return InvalidClass;
        if((reward!=195 && reward!=260) || born<=0) return InvalidRequest;
        if(reward==195 && !BranchAllowed(mask,branch)) return InvalidClass;
        const unsigned count=reward==195 ? 5 : 1;
        working.SetState(source.GetSizeX(),source.GetSizeY());
        working.SetAddLine(source.GETAddLine(),source.IsLimit());inserted.clear();
        GLInventory::CELL_MAP* cells=source.GetItemList();
        for(GLInventory::CELL_MAP::iterator it=cells->begin();it!=cells->end();++it)
        {
            const SINVENITEM* item=it->second;
            if(!item || it->first.first!=item->wPosX || it->first.second!=item->wPosY ||
                !working.InsertItem(item->sItemCustom,item->wPosX,item->wPosY,true)) return DataMismatch;
            SINVENITEM* copy=working.GetItem(item->wPosX,item->wPosY);
            if(!copy) return DataMismatch;*copy=*item;
        }
        inserted.reserve(count);
        for(unsigned i=0;i<count;++i)
        {
            const SITEM* definition=GLItemMan::GetInstance().GetItem(ItemID(reward,cls,i,branch));
            if(!DefinitionSafe(definition,reward,cls,i,branch)) return DataMismatch;
            WORD x=0,y=0;
            if(!working.FindInsrtable(definition->sBasicOp.wInvenSizeX,definition->sBasicOp.wInvenSizeY,x,y)) return NoSpace;
            SITEMCUSTOM item;item.sNativeID=ItemID(reward,cls,i,branch);item.wTurnNum=1;item.tBORNTIME=born;
            if(definition->sBasicOp.bItemColor) { item.wColor1=definition->sBasicOp.wItemColor1;item.wColor2=definition->sBasicOp.wItemColor2; }
            if(!working.InsertItem(item,x,y)) return DataMismatch;
            SINVENITEM* copy=working.GetItem(x,y);if(!copy) return DataMismatch;
            copy->wItemPrice=copy->wItemStock=copy->wItemCtg=copy->wCurrency=copy->wDiscount=0;
            copy->wBackX=copy->wBackY=0;ZeroMemory(copy->szPurKey,sizeof(copy->szPurKey));
            inserted.push_back(*copy);
        }
        return Success;
    }
}
