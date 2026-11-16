#include "UFAccountRewardPolicy.h"
#include "../../Lib_Network/UFAccountRewardFieldControl.h"
#include "UFAccountRewardText.h"
#include "../../Lib_Network/s_COdbcManager.h"

namespace
{
    bool rewardDetachPending=false;
    DWORD rewardDetachCharacter=0;
    void AccountRewardNotice(GLGaeaServer& server,DWORD client,int result,const char* detail=NULL)
    {
        GLMSG::SNET_SERVER_GENERALCHAT notice;
        notice.bNotify=FALSE;notice.iColor=result==UFAccountReward::Success ? 2 : 7;
        if(!detail && result==UFAccountReward::Busy) detail="\xC3\xD0\xBA\xBA\xA1\xD3\xC5\xD1\xA7\xBB\xC3\xD0\xC1\xC7\xC5\xBC\xC5\xB0\xD2\xB9\xA2\xE9\xCD\xC1\xD9\xC5\x20\xA1\xC3\xD8\xB3\xD2\xC3\xCD\xCA\xD1\xA1\xA4\xC3\xD9\xE8\xE1\xC5\xE9\xC7\xC5\xCD\xA7\xE3\xCB\xC1\xE8";
        notice.SETTEXT(detail ? detail : UFAccountReward::ResultText(result));server.SENDTOCLIENT(client,&notice);
    }
}

bool UFAccountReward::PendingPresavedDisconnect(DWORD& character)
{ if(!rewardDetachPending) return false;character=rewardDetachCharacter;return true; }
void UFAccountReward::FinishPresavedDisconnect()
{ rewardDetachPending=false;rewardDetachCharacter=0; }

HRESULT GLChar::ClaimAccountReward(DWORD quest)
{
    using namespace UFAccountReward;
    GLGaeaServer& server=GLGaeaServer::GetInstance();
    if(!m_sensitiveGate.Allow(3,GetTickCount(),2000)) return S_FALSE;
    const DWORD reward=RewardKey(quest);
    const unsigned branch=BranchFromQuest(quest);
    int result=Success;
    const char* gateReason=NULL;const char* gateText=NULL;
    char path[MAX_PATH]={0};const DWORD length=GetModuleFileNameA(NULL,path,MAX_PATH);
    char* file=length && length<MAX_PATH ? strrchr(path,'\\') : NULL;
    if(!file || FAILED(StringCchCopyA(file+1,MAX_PATH-(file+1-path),"UFAccountRewards.ini")) ||
        GetPrivateProfileIntA("AccountRewards","Enabled",0,path)!=1) result=Disabled;
    else if(server.FindSaveDBUserID(GetUserID())) { result=Busy;gateReason="save_pending";gateText="\xC3\xD0\xBA\xBA\xA1\xD3\xC5\xD1\xA7\xBA\xD1\xB9\xB7\xD6\xA1\xB5\xD1\xC7\xC5\xD0\xA4\xC3\x20\xA1\xC3\xD8\xB3\xD2\xC3\xCD\xCA\xD1\xA1\xA4\xC3\xD9\xE8\xE1\xC5\xE9\xC7\xC3\xD1\xBA\xE3\xCB\xC1\xE8"; }
    else if(m_paidRebirth.uncertain || IsServerAI() || !IsValidBody() || !IsSTATE(EM_GETVA_AFTER) || IsSTATE(EM_REQ_LOGOUT)) { result=Busy;gateReason="character_state";gateText="\xCA\xB6\xD2\xB9\xD0\xB5\xD1\xC7\xC5\xD0\xA4\xC3\xC2\xD1\xA7\xE4\xC1\xE8\xBE\xC3\xE9\xCD\xC1\x20\xA1\xC3\xD8\xB3\xD2\xCD\xCD\xA1\xE0\xA2\xE9\xD2\xE0\xA1\xC1\xE3\xCB\xC1\xE8"; }
    else if(!m_pLandMan || m_pLandMan->IsInstantMap()) { result=Busy;gateReason="instance_map";gateText="\xA1\xC3\xD8\xB3\xD2\xC3\xD1\xBA\xC3\xD2\xA7\xC7\xD1\xC5\xBA\xD1\xAD\xAA\xD5\xA8\xD2\xA1\x20\x4E\x50\x43\x20\xE3\xB9\xE1\xC1\xBE\xB7\xD1\xE8\xC7\xE4\xBB"; }
    else if(m_sTrade.Valid()) { result=Busy;gateReason="trade";gateText="\xA1\xC3\xD8\xB3\xD2\xBB\xD4\xB4\xCB\xB9\xE9\xD2\xB5\xE8\xD2\xA7\xE1\xC5\xA1\xE0\xBB\xC5\xD5\xE8\xC2\xB9\xE4\xCD\xE0\xB7\xE7\xC1\xA1\xE8\xCD\xB9\xC3\xD1\xBA\xC3\xD2\xA7\xC7\xD1\xC5"; }
    else if(m_sCONFTING.IsCONFRONTING()) { result=Busy;gateReason="confrontation";gateText="\xA1\xC3\xD8\xB3\xD2\xA8\xBA\xA1\xD2\xC3\xBB\xC3\xD0\xC5\xCD\xA7\xA1\xE8\xCD\xB9\xC3\xD1\xBA\xC3\xD2\xA7\xC7\xD1\xC5"; }
    else if(m_sPMarket.IsOpen()) { result=Busy;gateReason="private_market";gateText="\xA1\xC3\xD8\xB3\xD2\xBB\xD4\xB4\xC3\xE9\xD2\xB9\xA4\xE9\xD2\xCA\xE8\xC7\xB9\xB5\xD1\xC7\xA1\xE8\xCD\xB9\xC3\xD1\xBA\xC3\xD2\xA7\xC7\xD1\xC5"; }
    else if(VALID_HOLD_ITEM()) { result=Busy;gateReason="cursor_item";gateText="\xA1\xC3\xD8\xB3\xD2\xC7\xD2\xA7\xA2\xCD\xA7\xB7\xD5\xE8\xB6\xD7\xCD\xB4\xE9\xC7\xC2\xE0\xC1\xD2\xCA\xEC\xC5\xA7\xA1\xC3\xD0\xE0\xBB\xEB\xD2\xA1\xE8\xCD\xB9\xC3\xD1\xBA\xC3\xD2\xA7\xC7\xD1\xC5"; }
    else if(!m_strShopClaimPending.empty()) { result=Busy;gateReason="mall_claim_pending";gateText="\xA1\xD3\xC5\xD1\xA7\xC3\xD1\xBA\xA2\xCD\xA7\xA8\xD2\xA1\xA4\xC5\xD1\xA7\xE4\xCD\xE0\xB7\xE7\xC1\xC1\xCD\xC5\xC5\xEC\x20\xA1\xC3\xD8\xB3\xD2\xC3\xCD\xE3\xCB\xE9\xE0\xCA\xC3\xE7\xA8\xA1\xE8\xCD\xB9"; }
    else if(m_bUsingBot) { result=Busy;gateReason="auto_hunt";gateText="\xA1\xC3\xD8\xB3\xD2\xBB\xD4\xB4\xC3\xD0\xBA\xBA\xC5\xE8\xD2\xCD\xD1\xB5\xE2\xB9\xC1\xD1\xB5\xD4\xA1\xE8\xCD\xB9\xC3\xD1\xBA\xC3\xD2\xA7\xC7\xD1\xC5"; }
    else if(!StationaryForReward(m_Action)) { result=Busy;gateReason="action";gateText="\xA1\xC3\xD8\xB3\xD2\xCB\xC2\xD8\xB4\xE0\xB4\xD4\xB9\x20\xE2\xA8\xC1\xB5\xD5\x20\xCB\xC3\xD7\xCD\xE3\xAA\xE9\xCA\xA1\xD4\xC5\xA1\xE8\xCD\xB9\xC3\xD1\xBA\xC3\xD2\xA7\xC7\xD1\xC5"; }
    else if(!reward) result=InvalidRequest;
    else if(m_wLevel<reward) result=LowLevel;
    else if(ClassIndex(DWORD(m_emClass))<0) result=InvalidClass;
    else if(reward==195 && !BranchAllowed(DWORD(m_emClass),branch)) result=InvalidRequest;
    if(result!=Success)
    {
        if(gateReason) CDebugSet::ToFileWithTime("UFAccountRewards-Field.log",
            "gate_rejected user=%u char=%u reward=%u reason=%s action=%u mallToken=%u mallPending=%u mapPeace=%u",
            GetUserID(),m_dwCharID,reward,gateReason,unsigned(m_Action),m_dwShopClaimToken,
            m_strShopClaimPending.empty()?0U:1U,m_pLandMan&&m_pLandMan->IsPeaceZone()?1U:0U);
        AccountRewardNotice(server,m_dwClientID,result,gateText);return S_FALSE;
    }

    bool durableCommitted=false;
    try
    {
        GLInventory working(m_cInventory.GetSizeX(),m_cInventory.GetSizeY());
        std::vector<SINVENITEM> inserted;
        result=Prepare(m_cInventory,reward,DWORD(m_emClass),CTime::GetCurrentTime().GetTime(),working,inserted,branch);
        if(result!=Success) { AccountRewardNotice(server,m_dwClientID,result);return S_FALSE; }
        for(unsigned i=0;i<inserted.size();++i)
        {
            SITEMCUSTOM& item=inserted[i].sItemCustom;
            item.cGenType=EMGEN_QUEST;item.cChnID=BYTE(server.GetServerChannel());item.cFieldID=BYTE(server.GetFieldSvrID());
            item.lnGenNum=GLITEMLMT::GetInstance().RegItemGen(item.sNativeID,EMGEN_QUEST);
            working.GetItem(inserted[i].wPosX,inserted[i].wPosY)->sItemCustom=item;
        }
        // Persist the current actor first; this is a synchronous DB_OK, not SaveCharDB's enqueue.
        SavePosition();SCHARDATA2 snapshot;snapshot.Assign(*this);
        COdbcManager* database=COdbcManager::GetInstance();
        if(!database || database->SaveCharacter(&snapshot)!=DB_OK)
        { AccountRewardNotice(server,m_dwClientID,DatabaseError);return E_FAIL; }
        CByteStream before,after;
        if(!snapshot.GETINVENTORYE_BYBUF(before) || !working.GETITEM_BYBUFFER(after))
        { AccountRewardNotice(server,m_dwClientID,DatabaseError);return E_FAIL; }
        Transaction tx;tx.user=GetUserID();tx.character=m_dwCharID;tx.reward=reward;
        tx.generation=m_dwAccountRewardGeneration;tx.classMask=DWORD(m_emClass);
        LPBYTE beforeBytes=NULL,afterBytes=NULL;
        before.GetBuffer(beforeBytes,tx.beforeSize);after.GetBuffer(afterBytes,tx.afterSize);
        tx.before=beforeBytes;tx.after=afterBytes;
        if(FAILED(CoCreateGuid(&tx.operation)))
        { AccountRewardNotice(server,m_dwClientID,DatabaseError);return E_FAIL; }
        result=database->AccountRewardTransaction(tx);
        if(result==Success)
        {
            // Reconcile durable state before any logging/message allocation.
            m_cInventory.SwapContents(working);m_dwAccountRewardGeneration=tx.resultGeneration;
            durableCommitted=true;
        }
        else if(result==Indeterminate || result==DataMismatch)
        {
            // No actor mutation occurred after the synchronous full DB_OK.
            // The outer Field queue removes this actor before the next message.
            m_dwAccountRewardGeneration=PresavedReloadOnly;SetSTATE(EM_REQ_LOGOUT);
            rewardDetachCharacter=m_dwGaeaID;rewardDetachPending=true;
        }
        CDebugSet::ToFileWithTime("UFAccountRewards-Field.log",
            "user=%u char=%u reward=%u result=%d generation=%u->%u operation=%08lX-%04X-%04X-%02X%02X-%02X%02X%02X%02X%02X%02X",
            tx.user,tx.character,tx.reward,result,tx.generation,tx.resultGeneration,
            tx.operation.Data1,tx.operation.Data2,tx.operation.Data3,tx.operation.Data4[0],tx.operation.Data4[1],
            tx.operation.Data4[2],tx.operation.Data4[3],tx.operation.Data4[4],tx.operation.Data4[5],tx.operation.Data4[6],tx.operation.Data4[7]);
        if(result==Success)
        {
            for(unsigned i=0;i<inserted.size();++i)
            {
                GLMSG::SNETPC_INVEN_INSERT message;message.Data=inserted[i];
                server.SENDTOCLIENT(m_dwClientID,&message);
                GLITEMLMT::GetInstance().ReqItemRoute(inserted[i].sItemCustom,ID_CHAR,0,ID_CHAR,m_dwCharID,EMITEM_ROUTE_CHAR,1);
            }
        }
        AccountRewardNotice(server,m_dwClientID,result);
        return result==Success ? S_OK : E_FAIL;
    }
    catch(const std::bad_alloc&)
    {
        if(durableCommitted) { server.GetMsgServer()->CloseClient(m_dwClientID);return S_OK; }
        if(rewardDetachPending) return E_FAIL;
        AccountRewardNotice(server,m_dwClientID,DatabaseError);return E_FAIL;
    }
}
