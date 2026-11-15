// Included inside PotionServiceDetail after the native award/save helpers.
inline bool RecoveryIdentity(DWORD user)
{
    const DWORD reviewed[43]={20056,20057,20058,20059,20063,20065,20072,20073,20074,20075,20076,20077,20078,20079,20083,20088,20097,20098,20099,20103,20104,20106,20143,20144,20145,20146,20147,20148,20149,20150,20151,20153,20154,20163,20174,20178,20189,20192,20195,20198,20201,20204,20232};
    for(unsigned i=0;i<43;++i)if(reviewed[i]==user)return true;
    return false;
}
inline unsigned RecoveryMask(GLInventory& inventory,DWORD& rawMask)
{
    unsigned valid=0;rawMask=0;const __time64_t now=CTime::GetCurrentTime().GetTime();
    GLInventory::CELL_MAP* items=inventory.GetItemList();
    for(GLInventory::CELL_MAP_ITER i=items->begin();i!=items->end();++i)
    {
        SINVENITEM* entry=i->second;if(!entry)continue;
        const int index=PotionIndex(entry->sItemCustom.sNativeID);if(index<0)continue;
        if(entry->sItemCustom.wTurnNum)rawMask|=1U<<index;
        SITEM* item=GLItemMan::GetInstance().GetItem(entry->sItemCustom.sNativeID);
        const __time64_t born=entry->sItemCustom.tBORNTIME;
        if(item && item->IsTIMELMT() && item->sDrugOp.tTIME_LMT==43200 &&
            entry->sItemCustom.wTurnNum && born>0 && now>=born && now-born<=43140)valid|=1U<<index;
    }
    return valid;
}
inline bool RepairPending(GLGaeaServer& field,GLChar& actor,Runtime& state,DWORD now)
{
    if(state.recoveryUncertain)return true;
    if(!RecoveryIdentity(actor.GetRanLifeUserNum()))return false;
    field.StopRanLifeHunt(actor.m_dwCharID);actor.StopRanLifeCombat();
    if(!actor.SIMPLE_CHECK_ITEM(SNATIVEID(7,3)))
    {Pause(field,actor,"recovery-box-requirements");return true;}
    SCHARDATA2 current;current.Assign(actor.GetCharData2());
    SCHARDATA2 repaired;repaired.Assign(current);
    DWORD rawMask=0;const unsigned valid=RecoveryMask(current.m_cInventory,rawMask);
    const DWORD missing=7U & ~valid;
    if(!missing)return false;
    bool consumedBox=false;BYTE origin=EMGEN_INIT;
    std::vector<GLInventory::CELL_KEY> remove;
    GLInventory::CELL_MAP* items=repaired.m_cInventory.GetItemList();
    for(GLInventory::CELL_MAP_ITER i=items->begin();i!=items->end();++i)
    {
        SINVENITEM* entry=i->second;if(!entry)continue;
        const int index=PotionIndex(entry->sItemCustom.sNativeID);
        if(index>=0 && (missing&(1U<<index)))remove.push_back(i->first);
        // Consume exactly one owned kit box. Never leave the paid/old kit
        // available to reopen after completing its missing contents.
        if(!consumedBox && entry->sItemCustom.sNativeID==SNATIVEID(7,3))
        {consumedBox=true;origin=entry->sItemCustom.cGenType;remove.push_back(i->first);}
    }
    for(size_t i=0;i<remove.size();++i)
        repaired.m_cInventory.DeleteItem(remove[i].first,remove[i].second);
    const DWORD caseCode=consumedBox?2U:!rawMask?1U:(rawMask&missing)?4U:3U;
    const SNATIVEID ids[3]={SNATIVEID(4,16),SNATIVEID(5,11),SNATIVEID(6,11)};
    std::vector<SITEMCUSTOM> awarded;
    for(unsigned index=0;index<3;++index)
    {
        if(!(missing&(1U<<index)))continue;
        SITEM* item=GLItemMan::GetInstance().GetItem(ids[index]);WORD x=0,y=0;
        if(!item || !repaired.m_cInventory.FindInsrtable(item->sBasicOp.wInvenSizeX,item->sBasicOp.wInvenSizeY,x,y))
        {state.bootstrap=true;Pause(field,actor,"recovery-inventory-full");return true;}
        SITEMCUSTOM gift;gift.sNativeID=ids[index];gift.wTurnNum=1;
        gift.tBORNTIME=CTime::GetCurrentTime().GetTime();gift.cGenType=origin;
        gift.cChnID=(BYTE)field.GetServerChannel();gift.cFieldID=(BYTE)field.GetFieldSvrID();
        gift.lnGenNum=GLITEMLMT::GetInstance().RegItemGen(gift.sNativeID,(EMITEMGEN)origin);
        if(!repaired.m_cInventory.InsertItem(gift,x,y))
        {state.bootstrap=true;Pause(field,actor,"recovery-inventory-insert-rejected");return true;}
        awarded.push_back(gift);
    }
    DWORD afterRaw=0;if(RecoveryMask(repaired.m_cInventory,afterRaw)!=7U)
    {Pause(field,actor,"recovery-snapshot-invalid");return true;}
    // Native inventory serialization includes structure padding. Independent
    // Assign() copies need not have identical bytes, even for identical items.
    // Compare only the exact snapshot image used by this successful full save.
    CByteStream beforeStream,afterStream;LPBYTE before=NULL,after=NULL;DWORD beforeSize=0,afterSize=0;
    if(!field.SaveRanLifePersistentAI(actor.GetRanLifeUserNum(),&beforeStream))
    {Pause(field,actor,"recovery-full-save-retry");return true;}
    if(!repaired.GETINVENTORYE_BYBUF(afterStream))
    {Pause(field,actor,"recovery-serialize-rejected");return true;}
    beforeStream.GetBuffer(before,beforeSize);afterStream.GetBuffer(after,afterSize);
    COdbcManager* db=COdbcManager::GetInstance();
    if(!db || !before || !after || !beforeSize || !afterSize)return true;
    state.recoveryUncertain=true;
    const int result=db->CommitRanLifePotionRecovery(actor.GetRanLifeUserNum(),actor.m_dwCharID,
        field.GetFieldSvrID(),DWORD(field.GetServerChannel()),actor.GetRanLifeLeaseToken(),
        before,beforeSize,after,afterSize,missing,caseCode,consumedBox?TRUE:FALSE);
    if(result==0)
    {state.recoveryUncertain=false;Pause(field,actor,"recovery-snapshot-or-scope-changed");return true;}
    if(result!=1)
    {
        // Lost RPC response may mean COMMIT happened. Retire without saving,
        // retain the lease until expiry, and reload the authoritative image.
        Pause(field,actor,"recovery-outcome-uncertain-reload-without-save");return true;
    }
    actor.m_cInventory.Assign(repaired.m_cInventory);actor.SetInventoryDirty();
    state.recoveryUncertain=false;state.starter=0;state.saved=true;state.bootstrap=false;
    for(size_t i=0;i<remove.size();++i)
    {
        SINVENITEM* old=current.m_cInventory.GetItem(remove[i].first,remove[i].second);
        if(old)GLITEMLMT::GetInstance().ReqItemRoute(old->sItemCustom,ID_CHAR,actor.m_dwCharID,
            ID_CHAR,0,EMITEM_ROUTE_DELETE,old->sItemCustom.wTurnNum);
    }
    for(size_t i=0;i<awarded.size();++i)
        GLITEMLMT::GetInstance().ReqItemRoute(awarded[i],ID_CHAR,0,ID_CHAR,actor.m_dwCharID,
            EMITEM_ROUTE_CHAR,awarded[i].wTurnNum);
    CConsoleMessage::GetInstance()->Write(
        "RanLife potion recovered: user=%u case=%u added-mask=%u consumed-box=%u result=atomic-saved-complete",
        actor.GetRanLifeUserNum(),caseCode,missing,consumedBox?1U:0U);
    state.nextCheck=now+5000;return true;
}

