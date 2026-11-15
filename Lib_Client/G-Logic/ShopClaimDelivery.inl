// Included by GLGaeaServerMsg.cpp; runs on the Field message thread.
BOOL GLGaeaServer::RequestChargedItem2Inven(DWORD dwClientID, DWORD dwGaeaID,
    GLMSG::SNET_CHARGED_ITEM2_INVEN* msg)
{
    GLChar* ch = GetChar(dwGaeaID);
    const bool owner = ch && ch->m_dwClientID == dwClientID &&
        ch->GetUserID() == msg->dwUserID && ch->m_dwCharID == msg->dwCharID &&
        ch->m_strShopClaimPending == msg->szPurKey && ch->m_dwShopClaimToken == msg->dwClaimToken;
    GLMSG::SNET_CHARGED_ITEM_GET_FB failure;

    // 0 = DB claim failed, 1 = claimed, 2/3 = restore succeeded/failed.
    if (msg->nResult != 1)
    {
        if (owner)
        {
            if (msg->nResult != 3) ch->m_strShopClaimPending.clear();
            SENDTOCLIENT(dwClientID, &failure);
        }
        return FALSE;
    }

    if (owner)
    {
        MAPSHOP_ITER purchase = ch->m_mapCharged.find(msg->szPurKey);
        SITEM* item = GLItemMan::GetInstance().GetItem(msg->nidITEM);
        if (purchase != ch->m_mapCharged.end() && item && ch->IsValidBody() &&
            purchase->second.wItemMain == msg->nidITEM.wMainID &&
            purchase->second.wItemSub == msg->nidITEM.wSubID)
        {
            SITEMCUSTOM custom;
            ShopClaimStack::MakeItem(item, custom);
            custom.tBORNTIME = CTime::GetCurrentTime().GetTime();
            custom.cChnID = (BYTE)GetServerChannel();
            custom.cFieldID = (BYTE)GetFieldSvrID();
#ifdef JP_PARAM
            if (custom.GENERATE_RANDOM_OPT())
                GLITEMLMT::GetInstance().ReqRandomItem(custom);
#endif
            ShopClaimStack::Plan plan;
            if (ShopClaimStack::Build(ch->m_cInventory, item, custom, plan))
            {
                custom.lnGenNum = GLITEMLMT::GetInstance().RegItemGen(custom.sNativeID, EMGEN_BILLING);
                SITEMCUSTOM remainder = custom;
                remainder.wTurnNum = plan.remaining;
                // Insert first. No existing stack has changed if insertion fails.
                if (!plan.remaining || ch->m_cInventory.InsertItem(remainder, plan.x, plan.y))
                {
                    if (plan.remaining)
                    {
                        GLMSG::SNETPC_INVEN_INSERT inserted;
                        inserted.Data = *ch->m_cInventory.GetItem(plan.x, plan.y);
                        SENDTOCLIENT(dwClientID, &inserted);
                    }
                    for (size_t i = 0; i < plan.parts.size(); ++i)
                    {
                        ShopClaimStack::Part& part = plan.parts[i];
                        part.item->sItemCustom.wTurnNum += part.count;
                        GLMSG::SNETPC_INVEN_DRUG_UPDATE update;
                        update.wPosX = part.item->wPosX;
                        update.wPosY = part.item->wPosY;
                        update.wTurnNum = part.item->sItemCustom.wTurnNum;
                        SENDTOCLIENT(dwClientID, &update);
                        CDebugSet::ToFileWithTime("ShopClaim.log",
                            "STACK user:%u char:%u purchase:%s source:%I64d target:%I64d count:%u",
                            ch->GetUserID(), ch->m_dwCharID, msg->szPurKey,
                            custom.lnGenNum, part.item->sItemCustom.lnGenNum, part.count);
                    }
                    ch->DoActivityTakeItem(custom.sNativeID, custom.wTurnNum);
                    GLITEMLMT::GetInstance().ReqItemRoute(custom, ID_CHAR, 0, ID_CHAR,
                        ch->m_dwCharID, EMITEM_ROUTE_CHAR, custom.wTurnNum);
                    ch->m_mapCharged.erase(purchase);
                    ch->m_strShopClaimPending.clear();
                    GLMSG::SNET_CHARGED_ITEM_DEL done;
                    done.dwID = msg->dwInvenPos;
                    SENDTOCLIENT(dwClientID, &done);
                    return TRUE;
                }
            }
            failure.emFB = EMCHARGED_ITEM_GET_FB_NOINVEN;
        }
    }

    // Retain the pending lock until the DB worker confirms restoration.
    // On disconnect, restore without addressing a different session/character.
    if (GetDBMan())
        GetDBMan()->AddJob(new CPurchaseItem_Restore(msg->szPurKey,
            owner ? dwClientID : UINT_MAX, msg->dwUserID, msg->dwCharID, msg->dwInvenPos, msg->dwClaimToken));
    if (owner && !GetDBMan()) SENDTOCLIENT(dwClientID, &failure);
    CDebugSet::ToFileWithTime("ShopClaim.log", "RESTORE user:%u char:%u purchase:%s",
        msg->dwUserID, msg->dwCharID, msg->szPurKey);
    return FALSE;
}
