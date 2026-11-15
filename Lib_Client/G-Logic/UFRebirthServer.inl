#include "UFRebirthProtocol.h"
#include "../../Lib_Network/s_COdbcManager.h"

HRESULT GLChar::MsgPaidRebirth(NET_MSG_GENERIC* message)
{
    using namespace UFRebirth;
    if (!message || message->dwSize!=sizeof(Request) || message->nType!=RequestType) return E_FAIL;
    const Request& request=*reinterpret_cast<const Request*>(message);
    if (request.version!=Version || request.phase>Status || !request.nonce) return E_FAIL;
    State& state=m_paidRebirth;
    Reply reply;
    reply.nonce=request.nonce;reply.phase=request.phase;reply.character=m_dwCharID;
    reply.round=m_dwRebirthRound;reply.level=m_wLevel;reply.operation=request.operation;reply.extraStats=m_dwRebirthExtraStats;reply.extraSkills=m_dwRebirthExtraSkills;
    const bool same=state.quote.nonce==request.nonce && SameOperation(state.quote.operation,request.operation);
    if (request.phase!=Preview && same && state.completed)
    { m_pGLGaeaServer->SENDTOCLIENT(m_dwClientID,&state.quote);return S_OK; }
    if (state.uncertain) return E_FAIL;
    const DWORD now=GetTickCount();
    if (request.phase==Status)
    {
        reply.result=QuoteExpired;
        if (same) { state.quoted=false;state.completed=true;state.quote=reply; }
        m_pGLGaeaServer->SENDTOCLIENT(m_dwClientID,&reply);return S_FALSE;
    }
    char path[MAX_PATH]={0};
    const DWORD length=GetModuleFileNameA(NULL,path,MAX_PATH);
    char* file=length && length<MAX_PATH ? strrchr(path,'\\') : NULL;
    bool enabled=false;
    if (file && SUCCEEDED(StringCchCopyA(file+1,MAX_PATH-(file+1-path),"UFPaidRebirth.ini")))
        enabled=GetPrivateProfileIntA("PaidRebirth","Enabled",0,path)==1;
    if (!enabled) reply.result=Disabled;
    else if (m_pGLGaeaServer->FindSaveDBUserID(GetUserID())) reply.result=Busy;
    else if (IsServerAI() || !IsValidBody() || !IsSTATE(EM_GETVA_AFTER) || IsSTATE(EM_REQ_LOGOUT) ||
        !m_pLandMan || !m_pLandMan->IsPeaceZone() || m_sTrade.Valid() ||
        m_sCONFTING.IsCONFRONTING() || m_sPMarket.IsOpen() || VALID_HOLD_ITEM() ||
        m_bUsingBot || !IsACTION(GLAT_IDLE)) reply.result=Unsafe;
    else if (m_wLevel!=RequiredLevel) reply.result=WrongLevel;
    else if (m_dwRebirthRound>=Limit) reply.result=LimitReached;
    else reply.result=Success;
    if (reply.result!=Success)
    { m_pGLGaeaServer->SENDTOCLIENT(m_dwClientID,&reply);return S_FALSE; }
    if (request.phase==Commit && (!same || !state.quoted || state.completed ||
        DWORD(now-state.tick)>=30000U || request.round!=m_dwRebirthRound))
    {
        reply.result=QuoteExpired;m_pGLGaeaServer->SENDTOCLIENT(m_dwClientID,&reply);return S_FALSE;
    }
    if (request.phase==Preview && state.tick && DWORD(now-state.tick)<1000U)
    { reply.result=Busy;m_pGLGaeaServer->SENDTOCLIENT(m_dwClientID,&reply);return S_FALSE; }

    COdbcManager* database=COdbcManager::GetInstance();
    SavePosition();
    SCHARDATA2 snapshot;snapshot.Assign(*this);
    if (!database || database->SaveCharacter(&snapshot)!=DB_OK)
    { reply.result=DatabaseError;m_pGLGaeaServer->SENDTOCLIENT(m_dwClientID,&reply);return E_FAIL; }
    Transaction transaction;
    transaction.user=GetUserID();transaction.character=m_dwCharID;
    transaction.round=m_dwRebirthRound;transaction.mode=request.phase;
    transaction.operation=request.operation;
    if (request.phase==Preview && FAILED(CoCreateGuid(&transaction.operation)))
    { reply.result=DatabaseError;m_pGLGaeaServer->SENDTOCLIENT(m_dwClientID,&reply);return E_FAIL; }
    transaction.stats[0]=m_sStats.wDex;transaction.stats[1]=m_sStats.wInt;
    transaction.stats[2]=m_sStats.wStr;transaction.stats[3]=m_sStats.wPow;
    transaction.stats[4]=m_sStats.wSpi;transaction.stats[5]=m_sStats.wSta;
    transaction.remaining=m_wStatsPoint;transaction.skillPoints=m_dwSkillPoint;
    const bool extreme=m_CHARINDEX==GLCI_EXTREME_M || m_CHARINDEX==GLCI_EXTREME_W;
    transaction.statsPerLevel=extreme ? GLCONST_CHAR::wLVL_2ndSTATS_P : GLCONST_CHAR::wLVL_STATS_P;
    transaction.skillsPerLevel=extreme ? GLCONST_CHAR::wLVL_2ndSKILL_P : GLCONST_CHAR::wLVL_SKILL_P;
    reply.result=database->PaidRebirthTransaction(transaction);
    CDebugSet::ToFileWithTime("UFPaidRebirth-Field.log",
        "user=%u char=%u phase=%u result=%u level=%u round=%u",
        GetUserID(),m_dwCharID,request.phase,reply.result,m_wLevel,m_dwRebirthRound);
    reply.operation=transaction.operation;
    if (reply.result==Success)
    {
        reply.round=transaction.reply.round;reply.points=transaction.reply.points;
        reply.onlinePoints=transaction.reply.onlinePoints;
        reply.extraStats=transaction.reply.extraStats;reply.extraSkills=transaction.reply.extraSkills;
        reply.level=transaction.reply.level;
        if (request.phase==Commit)
        {
            m_dwRebirthRound=reply.round;m_dwRebirthExtraStats=reply.extraStats;m_dwRebirthExtraSkills=reply.extraSkills;
            m_wLevel=ResetLevel;m_sExperience.lnNow=0;m_lnReExp=0;m_lnLastSendExp=0;
            INIT_DATA(FALSE,FALSE,1.0f,false);
            m_sHP.TO_FULL();m_sMP.TO_FULL();m_sSP.TO_FULL();
            m_pPPoints=DWORD(reply.points);m_pVPoints=DWORD(reply.onlinePoints);
            GLMSG::SNETPC_REQ_LEVELUP_BRD visible;
            visible.dwGaeaID=m_dwGaeaID;SendMsgViewAround(reinterpret_cast<NET_MSG_GENERIC*>(&visible));
            MsgSendUpdateState();
            CConsoleMessage::GetInstance()->Write("UF paid rebirth: user=%u char=%u round=%u from=260 to=200 cost=50",
                GetUserID(),m_dwCharID,m_dwRebirthRound);
        }
    }
    if (request.phase==Preview)
    {
        state=State();state.tick=now;state.quote=reply;state.quoted=reply.result==Success;
    }
    else
    {
        state.quoted=false;state.completed=true;state.quote=reply;
        state.uncertain=reply.result==Indeterminate;
    }
    m_pGLGaeaServer->SENDTOCLIENT(m_dwClientID,&reply);
    if (state.uncertain) m_pGLGaeaServer->GetMsgServer()->CloseClient(m_dwClientID);
    return reply.result==Success ? S_OK : E_FAIL;
}
