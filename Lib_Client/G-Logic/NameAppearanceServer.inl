#include "../../Lib_Network/s_NetGlobal.h"
#include "RanLife/RanLifeAutoAppearance.h"
#include "RanLife/RanLifeTownField.h"
// Cosmetic status only. Never change account authorization from these flags.
DWORD GLChar::GetNameStatus() const
{
    DWORD flags = m_bUsingBot ? 1 : 0;
    if ( m_bIsAFK ) flags |= 2;
    if ( m_dwUserLvl == USER_MERCHANT ) flags |= 4;
    if (IsRanLifePersistent())
    {
        // Hide only the AFK name tag for AI assigned to the town AFK role.
        if (RanLife::GetTownRole(*this)==RanLife::TOWN_AFK) flags &= ~DWORD(2);
        GLGaeaServer* field=GetRanLifeFieldServer();
        const DWORD hunterUser=GetRanLifeUserNum();
        const bool bound=field && m_pLandMan &&
            field->GetCharID(m_dwCharID)==this && field->GetChar(m_dwGaeaID)==this &&
            field->GetByMapID(m_sMapID)==m_pLandMan;
        const bool eventActor=bound && RanLife::GMEventOwnsActor(*this) &&
            (m_pLandMan->m_bPVPTyrannyMap || m_pLandMan->m_bPVPEmperiumMap ||
             m_pLandMan->m_bPVPSchoolWarsMap || m_pLandMan->m_bPVPCaptureTheFlagMap);
        if (eventActor) flags&=~DWORD(1);
        if (!eventActor && RanLife::HunterAutoAppearance(true,hunterUser,m_dwCharID,bound,
            bound && field->GetRanLifeDeployment(hunterUser)!=NULL && field->IsRanLifeHuntEnabled(hunterUser),
            RanLife::GetTownRole(*this)==RanLife::TOWN_HUNTER,m_bIsAFK,(flags&4)!=0))
            flags|=1;
    }
    return flags;
}

void GLChar::UpdateNameStatus()
{
    DWORD flags = GetNameStatus();
    if ( m_dwLastNameStatus == flags ) return;
    CDebugSet::ToFileWithTime("_merchant_status.txt",
        "STATUS user:%u char:%u type:%u merchant:%u flags:%u",
        m_dwUserID, m_dwCharID, m_dwUserLvl,
        (flags & 4) ? 1U : 0U, flags);
    m_dwLastNameStatus = flags;
    GLMSG::SNETPC_BOT_STATUS_BRD msg;
    msg.dwGaeaID = m_dwGaeaID;
    // Existing BOOL payload is now a bit mask: 1 BOT, 2 AFK, 4 Merchant.
    msg.bUsingBot = (BOOL)flags;
    SendMsgViewAround((NET_MSG_GENERIC*)&msg);
    GLGaeaServer::GetInstance().SENDTOCLIENT(m_dwClientID, &msg);
}
