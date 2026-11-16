#include "UFRebirthProtocol.h"

namespace UFRebirth
{
    inline CString ClientText(const wchar_t* text)
    { char value[1024]={0};WideCharToMultiByte(874,0,text,-1,value,sizeof(value),NULL,NULL);return CString(value); }
    inline CString ClientResult(DWORD result)
    {
        const wchar_t* text=L"\u0e08\u0e38\u0e15\u0e34\u0e44\u0e21\u0e48\u0e2a\u0e33\u0e40\u0e23\u0e47\u0e08";
        switch (result)
        {
        case Disabled: text=L"\u0e23\u0e30\u0e1a\u0e1a\u0e08\u0e38\u0e15\u0e34\u0e22\u0e31\u0e07\u0e44\u0e21\u0e48\u0e40\u0e1b\u0e34\u0e14";break;
        case WrongLevel: text=L"\u0e15\u0e49\u0e2d\u0e07\u0e40\u0e1b\u0e47\u0e19\u0e40\u0e25\u0e40\u0e27\u0e25 260 \u0e08\u0e36\u0e07\u0e08\u0e38\u0e15\u0e34\u0e44\u0e14\u0e49";break;
        case LimitReached: text=L"\u0e08\u0e38\u0e15\u0e34\u0e04\u0e23\u0e1a 20 \u0e23\u0e2d\u0e1a\u0e41\u0e25\u0e49\u0e27";break;
        case Unsafe: text=L"\u0e01\u0e23\u0e38\u0e13\u0e32\u0e2d\u0e22\u0e39\u0e48\u0e43\u0e19\u0e40\u0e02\u0e15\u0e1b\u0e25\u0e2d\u0e14\u0e20\u0e31\u0e22 \u0e2b\u0e22\u0e38\u0e14\u0e15\u0e48\u0e2d\u0e2a\u0e39\u0e49 \u0e1b\u0e34\u0e14\u0e23\u0e49\u0e32\u0e19\u0e41\u0e25\u0e30\u0e01\u0e32\u0e23\u0e41\u0e25\u0e01\u0e40\u0e1b\u0e25\u0e35\u0e48\u0e22\u0e19";break;
        case InsufficientPoints: text=L"\u0e1e\u0e49\u0e2d\u0e22\u0e40\u0e15\u0e34\u0e21\u0e40\u0e07\u0e34\u0e19\u0e44\u0e21\u0e48\u0e1e\u0e2d \u0e15\u0e49\u0e2d\u0e07\u0e43\u0e0a\u0e49 50 \u0e1e\u0e49\u0e2d\u0e22";break;
        case QuoteExpired: text=L"\u0e02\u0e49\u0e2d\u0e21\u0e39\u0e25\u0e40\u0e1b\u0e25\u0e35\u0e48\u0e22\u0e19\u0e2b\u0e23\u0e37\u0e2d\u0e2b\u0e21\u0e14\u0e40\u0e27\u0e25\u0e32 \u0e01\u0e23\u0e38\u0e13\u0e32\u0e01\u0e14\u0e08\u0e38\u0e15\u0e34\u0e43\u0e2b\u0e21\u0e48";break;
        case Busy: text=L"\u0e23\u0e30\u0e1a\u0e1a\u0e01\u0e33\u0e25\u0e31\u0e07\u0e17\u0e33\u0e07\u0e32\u0e19 \u0e01\u0e23\u0e38\u0e13\u0e32\u0e23\u0e2d";break;
        case DatabaseError: text=L"\u0e1a\u0e31\u0e19\u0e17\u0e36\u0e01\u0e01\u0e32\u0e23\u0e08\u0e38\u0e15\u0e34\u0e44\u0e21\u0e48\u0e2a\u0e33\u0e40\u0e23\u0e47\u0e08 \u0e01\u0e23\u0e38\u0e13\u0e32\u0e15\u0e23\u0e27\u0e08 SQL";break;
        case Indeterminate: text=L"\u0e01\u0e33\u0e25\u0e31\u0e07\u0e15\u0e23\u0e27\u0e08\u0e1c\u0e25\u0e01\u0e32\u0e23\u0e08\u0e38\u0e15\u0e34 \u0e01\u0e23\u0e38\u0e13\u0e32\u0e40\u0e02\u0e49\u0e32\u0e40\u0e01\u0e21\u0e43\u0e2b\u0e21\u0e48";break;
        }
        char converted[512]={0};WideCharToMultiByte(874,0,text,-1,converted,sizeof(converted),NULL,NULL);
        return CString(converted);
    }
}

void GLCharacter::ReqPaidRebirth(bool commit)
{
    using namespace UFRebirth;
    State& state=m_paidRebirth;
    const DWORD now=GetTickCount();
    Request request;
    if (commit)
    {
        if (!state.quoted || state.uncertain || DWORD(now-state.tick)>=30000U)
        { DoModal(ClientResult(QuoteExpired));return; }
        request.phase=Commit;request.nonce=state.quote.nonce;
        request.operation=state.quote.operation;request.round=state.quote.round;
        state.quoted=false;state.completed=false;state.tick=now;state.quote.phase=Commit;state.uncertain=true;
    }
    else
    {
        if (state.uncertain || (!state.completed && state.nonce && DWORD(now-state.tick)<10000U)) return;
        ++state.nonce;if (!state.nonce) ++state.nonce;
        request.nonce=state.nonce;request.round=m_dwRebirthRound;
        state.quote=Reply();state.quote.nonce=request.nonce;
        state.quote.phase=Preview;state.tick=now;state.quoted=false;state.completed=false;
    }
    NETSENDTOFIELD(&request);
}

void GLCharacter::ReqPaidRebirthInfo()
{
    if (!m_dwCharID || m_paidRebirth.nonce) return;
    UFRebirth::Request request;request.phase=UFRebirth::Status;request.nonce=1;
    m_paidRebirth.nonce=1;m_paidRebirth.tick=GetTickCount();m_paidRebirth.quote.nonce=1;
    m_paidRebirth.quote.phase=UFRebirth::Status;
    NETSENDTOFIELD(&request);
}

void GLCharacter::MsgPaidRebirth(NET_MSG_GENERIC* message)
{
    using namespace UFRebirth;
    if (!message || message->dwSize!=sizeof(Reply)) return;
    const Reply& reply=*reinterpret_cast<const Reply*>(message);
    State& state=m_paidRebirth;
    if (reply.version!=Version || reply.character!=m_dwCharID || reply.nonce!=state.quote.nonce ||
        reply.result>InvalidSettings || reply.round>Limit) return;
    const bool information=state.quote.phase==Status && !ValidOperation(state.quote.operation);
    if (!information && reply.phase!=state.quote.phase) return;
    if (state.quote.phase==Commit && !SameOperation(reply.operation,state.quote.operation)) return;
    if (information)
    {
        m_dwRebirthRound=reply.round;m_dwRebirthExtraStats=reply.extraStats;m_dwRebirthExtraSkills=reply.extraSkills;
        state.completed=true;state.uncertain=false;return;
    }
    if (state.completed) return;
    state.completed=true;state.uncertain=false;
    if (reply.result!=Success)
    { state.uncertain=reply.result==Indeterminate;DoModal(ClientResult(reply.result));return; }
    if (!ValidOperation(reply.operation) || reply.points<0 || reply.points>2147483647LL ||
        reply.onlinePoints<0 || reply.onlinePoints>2147483647LL) return;
    m_pPPoints=DWORD(reply.points);m_pVPoints=DWORD(reply.onlinePoints);
    m_dwRebirthRound=reply.round;m_dwRebirthExtraStats=reply.extraStats;m_dwRebirthExtraSkills=reply.extraSkills;
    if (reply.phase==Preview)
    {
        if (reply.level!=RequiredLevel || reply.points<Cost || reply.round>=Limit) return;
        state.quote=reply;state.tick=GetTickCount();state.quoted=true;
        CString question;
        question.Format(ClientText(L"\u0e08\u0e38\u0e15\u0e34\u0e23\u0e2d\u0e1a\u0e17\u0e35\u0e48 %u/%u\n\u0e40\u0e25\u0e40\u0e27\u0e25 260 -> 200\n\u0e43\u0e0a\u0e49\u0e1e\u0e49\u0e2d\u0e22\u0e40\u0e15\u0e34\u0e21\u0e40\u0e07\u0e34\u0e19 50 \u0e1e\u0e49\u0e2d\u0e22\n\u0e1e\u0e49\u0e2d\u0e22\u0e04\u0e07\u0e40\u0e2b\u0e25\u0e37\u0e2d %I64d -> %I64d\n\u0e22\u0e37\u0e19\u0e22\u0e31\u0e19\u0e01\u0e32\u0e23\u0e08\u0e38\u0e15\u0e34\u0e2b\u0e23\u0e37\u0e2d\u0e44\u0e21\u0e48?"),
            reply.round+1,Limit,reply.points,reply.points-Cost);
        DoModal(question,MODAL_QUESTION,OKCANCEL,MODAL_PAID_REBIRTH);
    }
    else if (reply.phase==Commit && reply.level==ResetLevel)
    {
        m_wLevel=ResetLevel;m_sExperience.lnNow=0;m_lnReExp=0;
        INIT_DATA(FALSE,FALSE,1.0f,false);
        m_sHP.TO_FULL();m_sMP.TO_FULL();m_sSP.TO_FULL();
        CString success;success.Format(ClientText(L"\u0e08\u0e38\u0e15\u0e34\u0e2a\u0e33\u0e40\u0e23\u0e47\u0e08 \u0e23\u0e2d\u0e1a\u0e17\u0e35\u0e48 %u/%u \u0e40\u0e25\u0e40\u0e27\u0e25 200\n\u0e01\u0e14\u0e15\u0e01\u0e25\u0e07\u0e40\u0e1e\u0e37\u0e48\u0e2d\u0e01\u0e25\u0e31\u0e1a\u0e2b\u0e19\u0e49\u0e32\u0e40\u0e02\u0e49\u0e32\u0e2a\u0e39\u0e48\u0e23\u0e30\u0e1a\u0e1a"),reply.round,Limit);
        DoModal(success,MODAL_INFOMATION,OK,MODAL_PAID_REBIRTH_SUCCESS);
    }
}
