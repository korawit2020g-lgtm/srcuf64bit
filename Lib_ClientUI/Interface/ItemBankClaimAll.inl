// CP874 labels, independent of XML language files.
static const char* SHOP_RECEIVE_ALL = "\xC3\xD1\xBA\xB7\xD1\xE9\xA7\xCB\xC1\xB4";
static const char* SHOP_RECEIVING = "\xA1\xD3\xC5\xD1\xA7\xC3\xD1\xBA...";

void CItemBankWindow::StartReceiveAll()
{
    GLCharacter* ch = GLGaeaClient::GetInstance().GetCharacter();
    if (!ch || m_bReceiveAll || ch->m_shopClaim.busy || ch->m_shopClaim.loading) return;
    m_claimQueue = ch->m_mapChargedKey;
    m_claimFailures = ch->m_shopClaim.failures;
    m_bReceiveAll = !m_claimQueue.empty();
    m_claimDelay = 0.0f;
}

void CItemBankWindow::Update(int x, int y, BYTE LB, BYTE MB, BYTE RB,
    int scroll, float elapsed, BOOL first)
{
    CUIWindowEx::Update(x, y, LB, MB, RB, scroll, elapsed, first);
    GLCharacter* ch = GLGaeaClient::GetInstance().GetCharacter();
    if (!IsVisible() || !ch) m_bReceiveAll = false;
    if (ch && m_bReceiveAll)
    {
        m_claimDelay += elapsed;
        if (ch->m_shopClaim.loading || ch->m_shopClaim.failures != m_claimFailures)
            m_bReceiveAll = false;
        else if (ch->m_shopClaim.busy)
        {
            if ((DWORD)(GetTickCount() - ch->m_shopClaim.started) > 15000)
            {
                // Do not resend an uncertain purchase; a late acknowledgement is allowed.
                m_bReceiveAll = false;
                CInnerInterface::GetInstance().PrintMsgText(NS_UITEXTCOLOR::RED,
                    "\xCB\xC2\xD8\xB4\xC3\xD1\xBA\xA2\xCD\xA7: \xC3\xCD\xE0\xAB\xD4\xC3\xEC\xBF\xE0\xC7\xCD\xC3\xEC\xB5\xCD\xBA\xA1\xC5\xD1\xBA");
            }
        }
        else if (m_claimQueue.empty()) m_bReceiveAll = false;
        else if (m_claimDelay >= 0.20f)
        {
            std::map<DWORD, std::string>::iterator it = m_claimQueue.begin();
            MAPSHOP_KEY_ITER current = ch->m_mapChargedKey.find(it->first);
            if (current == ch->m_mapChargedKey.end() || current->second != it->second)
                m_bReceiveAll = false;
            else
            {
                SNATIVEID pos;
                pos.dwID = it->first;
                if (FAILED(ch->ReqChargedItemTo(pos.wMainID, pos.wSubID))) m_bReceiveAll = false;
                else m_claimQueue.erase(it);
                m_claimDelay = 0.0f;
            }
        }
    }
    if (m_pReceiveAll)
    {
        const bool busy = m_bReceiveAll || (ch && (ch->m_shopClaim.busy || ch->m_shopClaim.loading));
        m_pReceiveAll->SetOneLineText(busy ? SHOP_RECEIVING : SHOP_RECEIVE_ALL,
            busy ? NS_UITEXTCOLOR::DISABLE : NS_UITEXTCOLOR::WHITE);
    }
}

void CItemBankWindow::SetVisibleSingle(BOOL visible)
{
    if (!visible) { m_bReceiveAll = false; m_claimQueue.clear(); }
    CUIWindowEx::SetVisibleSingle(visible);
}
