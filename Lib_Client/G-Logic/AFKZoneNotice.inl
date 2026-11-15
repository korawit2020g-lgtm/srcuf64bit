// Included inside the zone-entry branch. Values come from the loaded AFK INI.
if ( pAFKReward )
{
    CInnerInterface& ui = CInnerInterface::GetInstance();
    SAFK_GUILD_BONUS* pBonus = GLAFKData::GetInstance().GetAFKGuildBonus(dwAFKZoneIndex);
    const bool bGuild = pBonus && pBonus->dwNeedGuildCount > 0;
    CString strLimit, strContribution;
    if ( pAFKReward->dwReqContribution )
        strContribution.Format(ID2GAMEINTEXT("AFK_COMPACT_CONTRIB"), pAFKReward->dwReqContribution);
    else
        strContribution = ID2GAMEINTEXT("AFK_COMPACT_NO_CONTRIB");
    DWORD dwLimit = GLAFKData::GetInstance().m_dwMaxRoundsPerDay;
    if ( dwLimit )
        strLimit.Format(ID2GAMEINTEXT("AFK_COMPACT_LIMIT"), dwLimit);
    else
        strLimit = ID2GAMEINTEXT("AFK_COMPACT_UNLIMITED");
    ui.PrintMsgText(NS_UITEXTCOLOR::PRIVATE, ID2GAMEINTEXT("AFK_COMPACT_MAIN"),
        ID2GAMEINTEXT(bGuild ? "AFK_COMPACT_GUILD_LABEL" : "AFK_COMPACT_NORMAL_LABEL"),
        dwAFKZoneIndex, szRewardName, pAFKReward->fTime / 60.0f);
    ui.PrintMsgText(NS_UITEXTCOLOR::PRIVATE, ID2GAMEINTEXT("AFK_COMPACT_RULES"),
        pAFKReward->dwMinLevel,
        ID2GAMEINTEXT(pAFKReward->bMarket ? "AFK_COMPACT_SHOP" : "AFK_COMPACT_NO_SHOP"),
        (LPCTSTR)strContribution, (LPCTSTR)strLimit);
    if ( bGuild )
    {
        SITEM* pBonusItem = GLItemMan::GetInstance().GetItem(pBonus->sBonusRewardID);
        ui.PrintMsgText(NS_UITEXTCOLOR::PRIVATE, ID2GAMEINTEXT("AFK_COMPACT_GUILD"),
            pBonus->dwNeedGuildCount, pBonusItem ? pBonusItem->GetName() : "-");
    }
}
