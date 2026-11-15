// Included after the ordinary equipment helpers in RanLifeIntegratedField.cpp.
namespace PvPGuildGear
{
    const unsigned KitSize=9;
    struct GrantState
    {
        const GLChar* actor;
        DWORD gaea,nextCheck;
        char lease[37];
        bool complete,uncertain,wornSaved;
        GrantState():actor(NULL),gaea(0),nextCheck(0),complete(false),uncertain(false),wornSaved(false){lease[0]=0;}
    };
    GrantState states[RanLifeGm::EVENT_AI_COUNT];
    DWORD nextDatabaseAction=0;

    bool Current(const GLChar& actor,const GrantState& state)
    {
        const char* lease=actor.GetRanLifeLeaseToken();
        return state.actor==&actor && state.gaea==actor.m_dwGaeaID &&
            lease && !strcmp(state.lease,lease);
    }

    bool Choose(GLChar& actor,SNATIVEID (&ids)[KitSize])
    {
        WORD weaponMain=110,weaponSub=0,armorSub=0;
        const RanLife::HunterBuildBranch branch=RanLife::HunterBuildBranchFor(actor);
        switch(actor.m_CHARINDEX)
        {
        case GLCI_BRAWLER_M: case GLCI_BRAWLER_W:
            armorSub=97; weaponSub=branch==RanLife::HUNTER_BUILD_SPI ? 219 : 227; break;
        case GLCI_SWORDSMAN_M: case GLCI_SWORDSMAN_W:
            armorSub=98; weaponSub=branch==RanLife::HUNTER_BUILD_SPI ? 220 :
                (branch==RanLife::HUNTER_BUILD_DEX ? 228 : 224); break;
        case GLCI_ARCHER_M: case GLCI_ARCHER_W:
            armorSub=99; weaponSub=branch==RanLife::HUNTER_BUILD_SPI ? 221 : 225; break;
        case GLCI_SHAMAN_M: case GLCI_SHAMAN_W:
            armorSub=100; weaponMain=101; weaponSub=121; break;
        default: return false;
        }
        ids[0]=SNATIVEID(weaponMain,weaponSub);
        ids[1]=SNATIVEID(93,armorSub); ids[2]=SNATIVEID(94,armorSub);
        ids[3]=SNATIVEID(96,armorSub); ids[4]=SNATIVEID(95,armorSub);
        ids[5]=SNATIVEID(913,92); ids[6]=SNATIVEID(913,94);
        ids[7]=SNATIVEID(913,96); ids[8]=SNATIVEID(913,98);
        return true;
    }

    bool Worn(GLChar& actor,EMSLOT slot,SNATIVEID id)
    {
        if(actor.VALID_SLOT_ITEM(slot) && actor.GET_SLOT_ITEM(slot).sNativeID==id)return true;
        if(id!=SNATIVEID(913,98))return false;
        const EMSLOT other=slot==SLOT_RFINGER ? SLOT_LFINGER : SLOT_RFINGER;
        return actor.VALID_SLOT_ITEM(other) && actor.GET_SLOT_ITEM(other).sNativeID==id;
    }

    bool ReadyToWear(GLChar& actor,const SITEM& item,EMSLOT slot)
    {
        return slot<SLOT_TSIZE && actor.CHECKSLOT_ITEM(item.sBasicOp.sNativeID,slot) &&
            actor.ACCEPT_ITEM(item.sBasicOp.sNativeID);
    }

    bool Maintain(GLGaeaServer& field,GLChar& actor,DWORD now)
    {
        const DWORD leader=RanLife::ConfiguredPvPGuildLeader(actor,true);
        const DWORD user=actor.GetRanLifeUserNum();
        if(!leader || actor.m_wLevel!=RanLifeGm::EVENT_MAX_LEVEL || field.GetServerChannel()!=0 ||
            !RanLife::HasHunterFieldStateBinding(actor) || actor.GetUserID()!=user ||
            field.GetCharID(actor.m_dwCharID)!=&actor || field.GetChar(actor.m_dwGaeaID)!=&actor ||
            !field.IsRanLifeHuntEnabled(user) || !CanEquipInventoryItem(actor) ||
            actor.m_sTrade.Valid() || actor.m_sPMarket.IsOpen() ||
            (actor.m_bEnableEquipmentLock && actor.m_bEquipmentLockStatus) ||
            RanLife::IsHunterSupplyBusy(actor))return false;

        SNATIVEID ids[KitSize];
        if(!Choose(actor,ids))return false;
        GrantState& state=states[user-RanLifeGm::EVENT_AI_FIRST];
        if(!Current(actor,state))
        {
            state=GrantState();state.actor=&actor;state.gaea=actor.m_dwGaeaID;state.nextCheck=now;
            StringCchCopyA(state.lease,37,actor.GetRanLifeLeaseToken());
        }
        if(state.uncertain)return true;
        if(LONG(now-state.nextCheck)<0)return false;
        state.nextCheck=now+1000;

        const EMSLOT slots[KitSize]={actor.GetCurRHand(),SLOT_UPPER,SLOT_LOWER,SLOT_HAND,SLOT_FOOT,
            SLOT_HEADGEAR,SLOT_NECK,SLOT_WRIST,EMSLOT(RanLife::HunterJewelrySlot(actor,true))};
        SITEM* missing[KitSize];
        unsigned count=0,wornCount=0;
        for(unsigned i=0;i<KitSize;++i)
        {
            SITEM* item=GLItemMan::GetInstance().GetItem(ids[i]);
            if(!item)return false;
            const EMSLOT slot=slots[i];
            const bool timed=ids[i].wMainID==110 || ids[i].wMainID==913;
            if(ResolveWearSlot(actor,*item)!=slot || (item->IsTIMELMT()!=FALSE)!=timed || (timed && item->sDrugOp.tTIME_LMT!=259200) ||
                (i<5 && item->sBasicOp.emItemType!=ITEM_SUIT) || !ReadyToWear(actor,*item,slot))return false;
            if(Worn(actor,slot,ids[i])){++wornCount;continue;}
            SINVENITEM* owned=actor.m_cInventory.FindItem(ids[i]);
            if(owned)
            {
                if(CanSwapInventoryItem(actor,*owned,slot))
                {
                    EquipInventoryItem(actor,*owned,slot);
                    if(Worn(actor,slot,ids[i]) || actor.VALID_HOLD_ITEM())return true;
                }
            }
            else
            {
                // VALID_SLOT_ITEM hides the inactive weapon set. Inspect its
                // stored native ID, then use the same switch as the client.
                const EMSLOT alternate=slot==SLOT_RHAND ? SLOT_RHAND_S : SLOT_RHAND;
                if(i==0 && actor.GET_SLOT_ITEM(alternate).sNativeID==ids[i])
                {
                    GLMSG::SNETPC_REQ_SLOT_CHANGE request;
                    actor.MsgProcess((NET_MSG_GENERIC*)&request);
                    return actor.GetCurRHand()==alternate;
                }
                missing[count++]=item;
            }
        }
        if(wornCount==KitSize && !state.wornSaved)
        {
            if(nextDatabaseAction && LONG(now-nextDatabaseAction)<0)return false;
            nextDatabaseAction=now+1000;
            state.nextCheck=now+30000;
            if(!field.SaveRanLifePersistentAI(user))return false;
            state.wornSaved=true;
            CConsoleMessage::GetInstance()->Write("RanLife PvP gear: user=%u guild=%u slots=%u result=worn-saved",
                user,actor.m_dwGuild,wornCount);
            return true;
        }
        if(state.complete || !count || (nextDatabaseAction && LONG(now-nextDatabaseAction)<0))return false;
        nextDatabaseAction=now+1000;
        state.nextCheck=now+30000;
        COdbcManager* db=COdbcManager::GetInstance();
        if(!db)return false;
        const DWORD guild=actor.m_dwGuild,school=actor.m_wSchool,fieldId=field.GetFieldSvrID();
        const int status=db->RanLifePvPGuildGear(user,user,fieldId,0,state.lease,leader,guild,school,NULL,0,NULL,0);
        if(status==2){state.complete=true;return false;}
        if(status!=3)
        {
            if(status==-2)CConsoleMessage::GetInstance()->Write("RanLife PvP gear: migration missing user=%u",user);
            return false;
        }

        SCHARDATA2 changed;changed.Assign(actor.GetCharData2());
        SITEMCUSTOM awards[KitSize];
        for(unsigned i=0;i<count;++i)
        {
            SITEM& item=*missing[i];
            WORD x=0,y=0;
            if(!changed.m_cInventory.FindInsrtable(item.sBasicOp.wInvenSizeX,item.sBasicOp.wInvenSizeY,x,y))
            {
                CConsoleMessage::GetInstance()->Write("RanLife PvP gear: inventory full user=%u",user);
                return false;
            }
            SITEMCUSTOM& gift=awards[i];
            gift.sNativeID=item.sBasicOp.sNativeID;gift.wTurnNum=1;
            gift.tBORNTIME=CTime::GetCurrentTime().GetTime();gift.cGenType=EMGEN_INIT;
            gift.cChnID=0;gift.cFieldID=BYTE(fieldId);
            gift.lnGenNum=GLITEMLMT::GetInstance().RegItemGen(gift.sNativeID,EMGEN_INIT);
            if(!changed.m_cInventory.InsertItem(gift,x,y))return false;
        }
        CByteStream before,after;
        LPBYTE beforeData=NULL,afterData=NULL;DWORD beforeSize=0,afterSize=0;
        if(!changed.GETINVENTORYE_BYBUF(after) || !field.SaveRanLifePersistentAI(user,&before))return false;
        before.GetBuffer(beforeData,beforeSize);after.GetBuffer(afterData,afterSize);
        if(!beforeData || !afterData || !beforeSize || !afterSize)return false;
        const int result=db->RanLifePvPGuildGear(user,user,fieldId,0,state.lease,leader,guild,school,
            beforeData,beforeSize,afterData,afterSize);
        if(result==0 || result==-2)return false;
        // A concurrent receipt or lost reply can mean the authoritative inventory
        // differs from memory. The existing inventory quarantine reloads it.
        if(result!=1)
        {
            state.uncertain=true;
            field.StopRanLifeHunt(actor.m_dwCharID);
            actor.StopRanLifeCombat();
            return true;
        }
        actor.m_cInventory.Assign(changed.m_cInventory);actor.SetInventoryDirty();
        state.complete=true;state.nextCheck=now;
        for(unsigned i=0;i<count;++i)
            GLITEMLMT::GetInstance().ReqItemRoute(awards[i],ID_CHAR,0,ID_CHAR,actor.m_dwCharID,
                EMITEM_ROUTE_CHAR,awards[i].wTurnNum);
        CConsoleMessage::GetInstance()->Write("RanLife PvP gear: user=%u guild=%u added=%u result=atomic-saved",user,guild,count);
        return true;
    }
}
