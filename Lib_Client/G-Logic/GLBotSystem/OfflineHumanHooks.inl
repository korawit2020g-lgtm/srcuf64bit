// GLChar members; retain protected canonical Bot/AFK/market operations.
BOOL GLChar::PrepareOfflineHuman(DWORD mode,OfflinePlayer::BotCombatState& combat,
    OfflinePlayer::AfkState& afk,const OfflinePlayer::AfkOwner& owner,DWORD now)
{
    if (IsServerAI() || IsRanLifePersistent() || !m_pGLGaeaServer || !m_pLandMan ||
        !IsValidBody() || !m_sHP.wNow || !IsSTATE(EM_GETVA_AFTER) ||
        IsSTATE(EM_REQ_LOGOUT) || IsSTATE(EM_ACT_WAITING) || m_bPassenger ||
        m_bVehicle || VALID_HOLD_ITEM() || m_sCONFTING.IsCONFRONTING() ||
        m_sTrade.GetTarget()!=GAEAID_NULL || !m_strShopClaimPending.empty() ||
        (m_dwPetGUID!=GAEAID_NULL && mode!=1) || m_bGetPetFromDB || m_bGetVehicleFromDB ||
        m_bItemShopOpen || m_bIsReformProcess) return FALSE;
    for (int i=0;i<SKILL_SUMMON_MAX_CLIENT_NUM;++i)
        if (m_dwSummonGUID_FLD[i]!=GAEAID_NULL) return FALSE;
    if (mode==1)
    {
        if (m_dwPetGUID!=GAEAID_NULL)
        {
            GLPetField* pet=m_pGLGaeaServer->GetPET(m_dwPetGUID);
            if (!pet || !pet->IsValid() || pet->m_pOwner!=this ||
                pet->m_dwGUID!=m_dwPetGUID || pet->m_dwOwner!=m_dwGaeaID ||
                pet->m_dwOwnerCharID!=m_dwCharID || pet->m_pLandMan!=m_pLandMan ||
                pet->m_sMapID.dwID!=m_sMapID.dwID || !pet->GetPetID()) return FALSE;
        }
        if (!m_bUsingBot || m_bIsAFK || m_sPMarket.IsOpen() ||
            !OfflinePlayer::BotMapAllowed(*m_pGLGaeaServer,*m_pLandMan,m_sMapID)) return FALSE;
        FlushBotTimeUsage();
        if (m_dwBotTimePending || (m_bUsingPremiumBot ?
            m_dwPremiumBotExpiresAt<=DWORD(time(NULL)) : !m_dwBotTimeRemaining)) return FALSE;
        CDebugSet::ToFileWithTime("OfflinePlayer-Field.log",
            "BOT_PREPARE user=%u char=%u map=%u hp=%u maxHP=%u potion=%u tab=%d hpSet=%d mpSet=%d spSet=%d autoSystem=%u blockHP=%u",
            GetUserID(),m_dwCharID,m_sMapID.dwID,m_sHP.wNow,m_sHP.wMax,
            m_pAutoPotion.m_bActive,m_pAutoPotion.m_nTab,m_pAutoPotion.m_nHPSet,
            m_pAutoPotion.m_nMPSet,m_pAutoPotion.m_nSPSet,RANPARAM::bAutoSystem,
            m_pLandMan->IsBlockHPPotion());
        StopOfflineBotCombat(combat);
    }
    else if (mode==2)
    {
        if (m_actorMove.PathIsActive() || !IsACTION(GLAT_IDLE)) return FALSE;
        if (BeginOfflineAfk(afk,owner,now)!=OfflinePlayer::AFK_RUNNING) return FALSE;
    }
    else return FALSE;
    StopOfflineBotCombat(combat);
    return TRUE;
}

BOOL GLChar::StopOfflineHuman(DWORD mode,OfflinePlayer::BotCombatState& combat,
    OfflinePlayer::AfkState& afk,const OfflinePlayer::AfkOwner& owner)
{
    if (!owner.ActorMatches(this,GetUserID(),m_dwCharID,m_dwGaeaID) ||
        IsServerAI() || IsRanLifePersistent()) return FALSE;
    StopOfflineBotCombat(combat);
    if (mode==2 && StopOfflineAfk(afk,owner)!=OfflinePlayer::AFK_STOPPED) return FALSE;
    if (m_bUsingBot) UpdateBotStatus(false);
    FlushBotTimeUsage();
    if (m_dwBotTimePending || m_bUsingBot || m_bIsAFK) return FALSE;
    if (m_sPMarket.IsOpen())
    {
        GLMSG::SNETPC_PMARKET_CLOSE request;
        if (MsgPMarketClose(reinterpret_cast<NET_MSG_GENERIC*>(&request))!=S_OK ||
            m_sPMarket.IsOpen()) return FALSE;
    }
    return TRUE;
}
