#include "stdafx.h"
#include "RanLifeGMGuildControl.h"
#include "RanLifeHunterStateField.h"
#include "../GLGaeaServer.h"
#include "../GLChar.h"
#include "../GLPartyField.h"
#include <map>

namespace RanLifeGMGuild
{
namespace
{
    const DWORD FEE_MAGIC=0x47464545UL;
    struct FeeReceipt
    {
        DWORD magic,user,operation,admin,club,generation,fence,state;
        FeeReceipt() { memset(this,0,sizeof(*this)); magic=FEE_MAGIC; }
    };
    struct FieldPending { GuildValidated proof; };
    typedef std::map<unsigned __int64,FieldPending> FieldPendingMap;
    FieldPendingMap s_field;
    struct ValidationScope
    {
        GLChar* actor; GuildValidated* proof; DWORD thread; bool complete;
        ValidationScope() : actor(NULL),proof(NULL),thread(0),complete(false) {}
    };
    ValidationScope* s_scope=NULL;
    unsigned __int64 Key(DWORD admin,DWORD operation)
    { return (static_cast<unsigned __int64>(admin)<<32)|operation; }
    void Detail(GuildValidated& proof,const char* text)
    { StringCchCopyA(proof.detail,sizeof(proof.detail),text); }
    bool Eligible(GLGaeaServer& field,GLChar* actor)
    {
        return actor && actor->IsRanLifePersistent() && actor->GetRanLifeUserNum()>=20050 &&
            actor->GetRanLifeUserNum()<=20499 && actor->GetRanLifeUserNum()==actor->m_dwCharID &&
            actor->GetUserID()==actor->m_dwCharID && field.GetCharID(actor->m_dwCharID)==actor &&
            field.GetChar(actor->m_dwGaeaID)==actor && actor->m_pLandMan &&
            actor->IsValidBody() && actor->IsSTATE(EM_GETVA_AFTER) && !actor->IsSTATE(EM_REQ_LOGOUT) &&
            !actor->m_sCONFTING.IsCONFRONTING() && RanLife::HunterFieldStateGeneration(*actor)!=0;
    }
    bool Gather(GLGaeaServer& field,GLChar& leader,GuildValidated& proof)
    {
        if (!Eligible(field,&leader)) { Detail(proof,"leader AI is not bound/ready"); return false; }
        GLPARTY_FIELD* party=field.GetParty(leader.m_dwPartyID);
        if (!party || !party->ISVAILD() || !party->ISMASTER(leader.m_dwGaeaID) ||
            party->GETNUMBER()<GLCONST_CHAR::dwCLUB_PARTYNUM || party->GETNUMBER()>8)
        { Detail(proof,"native guild party/master/minimum requirement failed"); return false; }
        proof.leaderUser=leader.m_dwCharID;
        proof.leaderGeneration=RanLife::HunterFieldStateGeneration(leader);
        proof.partyID=leader.m_dwPartyID; proof.memberCount=0;
        proof.map=leader.m_sMapID.dwID; proof.channel=DWORD(field.GetServerChannel());
        for (GLPARTY_FIELD::MEMBER_ITER i=party->m_cMEMBER.begin();i!=party->m_cMEMBER.end();++i)
        {
            GLChar* actor=field.GetChar(i->first);
            if (!Eligible(field,actor) || actor->m_pLandMan!=leader.m_pLandMan ||
                actor->m_sMapID!=leader.m_sMapID || actor->m_dwPartyID!=leader.m_dwPartyID ||
                actor->m_dwGuild!=CLUB_NULL || proof.memberCount>=8)
            { Detail(proof,"guild cohort must contain only bound ready unguilded AI on the same map"); return false; }
            GuildMemberProof& member=proof.members[proof.memberCount++];
            member.user=actor->GetRanLifeUserNum(); member.character=actor->m_dwCharID;
            member.generation=RanLife::HunterFieldStateGeneration(*actor); member.fieldSlot=actor->m_dwGaeaID;
        }
        return proof.memberCount==party->GETNUMBER();
    }
    bool Same(const GuildValidated& a,const GuildValidated& b)
    {
        if (a.leaderUser!=b.leaderUser || a.leaderGeneration!=b.leaderGeneration ||
            a.partyID!=b.partyID || a.map!=b.map || a.channel!=b.channel ||
            a.memberCount!=b.memberCount || strcmp(a.name,b.name)) return false;
        for (DWORD i=0;i<a.memberCount;++i)
        {
            bool found=false;
            for (DWORD j=0;j<b.memberCount;++j)
                if (!memcmp(&a.members[i],&b.members[j],sizeof(GuildMemberProof))) found=true;
            if (!found) return false;
        }
        return true;
    }
    DWORD Fence(const GuildValidated& proof)
    {
        DWORD value=2166136261UL;
        const BYTE* bytes=reinterpret_cast<const BYTE*>(&proof.leaderUser);
        // Snapshot fields end before name; all unused members are initialized zero.
        const size_t count=reinterpret_cast<const BYTE*>(proof.detail)-bytes;
        for (size_t i=0;i<count;++i) { value^=bytes[i]; value*=16777619UL; }
        return value;
    }
    bool ReceiptPath(DWORD user,char* path,size_t capacity)
    {
        const DWORD n=GetModuleFileNameA(NULL,path,DWORD(capacity));
        char* slash=n && n<capacity ? strrchr(path,'\\') : NULL;
        return slash && SUCCEEDED(StringCchPrintfA(slash+1,capacity-(slash+1-path),
            "RanLifeGMGuild-Fee-%u.state",user));
    }
    bool ReadReceipt(const char* path,FeeReceipt& receipt)
    {
        HANDLE file=CreateFileA(path,GENERIC_READ,FILE_SHARE_READ,NULL,OPEN_EXISTING,0,NULL);
        if (file==INVALID_HANDLE_VALUE) return false;
        DWORD read=0; const BOOL ok=ReadFile(file,&receipt,sizeof(receipt),&read,NULL);
        CloseHandle(file); return ok && read==sizeof(receipt) && receipt.magic==FEE_MAGIC;
    }
    bool WriteReceipt(const char* path,const FeeReceipt& receipt)
    {
        HANDLE file=CreateFileA(path,GENERIC_WRITE,0,NULL,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,NULL);
        if (file==INVALID_HANDLE_VALUE) return false;
        DWORD written=0; const BOOL ok=WriteFile(file,&receipt,sizeof(receipt),&written,NULL) &&
            written==sizeof(receipt) && FlushFileBuffers(file);
        CloseHandle(file); return ok!=FALSE;
    }
    bool ValidateNative(GLChar& actor,GuildValidated& proof)
    {
        GLMSG::SNET_CLUB_NEW request;
        request.dwNpcID=UINT_MAX;
        StringCchCopyA(request.szClubName,CHAR_SZNAME,proof.name);
        ValidationScope scope; scope.actor=&actor; scope.proof=&proof; scope.thread=GetCurrentThreadId();
        if (s_scope) return false;
        s_scope=&scope;
        const HRESULT result=actor.MsgClubNew(reinterpret_cast<NET_MSG_GENERIC*>(&request));
        s_scope=NULL;
        return result==S_OK && scope.complete;
    }
}

bool IsFieldScopedRequest(GLChar& actor,const GLMSG::SNET_CLUB_NEW& request)
{
    return s_scope && s_scope->actor==&actor && s_scope->thread==GetCurrentThreadId() &&
        request.dwNpcID==UINT_MAX && s_scope->proof &&
        !strcmp(request.szClubName,s_scope->proof->name);
}

bool CompleteFieldValidation(GLChar& actor,const GLMSG::SNET_CLUB_NEW& request)
{
    if (!IsFieldScopedRequest(actor,request)) return false;
    s_scope->complete=true;
    return true;
}

BOOL FieldValidate(GLGaeaServer& field,const GLMSG::SNET_GM_RANLIFE_A2F& request,
    GuildValidated& reply)
{
    reply=GuildValidated();
    reply.base.dwAction=ACTION; reply.base.dwOperationID=request.dwOperationID;
    reply.base.dwAdminGaeaID=request.dwAdminGaeaID; reply.base.dwFieldServerID=field.GetFieldSvrID();
    reply.leaderUser=request.dwTemplateCharID;
    if (request.dwAction!=ACTION || !request.dwOperationID ||
        request.dwTemplateCharID<20050 || request.dwTemplateCharID>20499)
    { Detail(reply,"invalid authenticated guild request"); return FALSE; }
    const bool finalize=request.dwRadius==FINALIZE_PHASE && request.dwCount!=0;
    if ((!finalize && (request.dwCount || request.dwRadius)) || request.dwFirstIdentity)
    { Detail(reply,"invalid guild phase/count/radius"); return FALSE; }
    GLChar* leader=field.GetCharID(request.dwTemplateCharID);
    const unsigned __int64 key=Key(request.dwAdminGaeaID,request.dwOperationID);
    if (!finalize)
    {
        if (!leader || !Gather(field,*leader,reply)) return FALSE;
        StringCchCopyA(reply.name,CHAR_SZNAME,leader->m_szName);
        if (!ValidateNative(*leader,reply))
        { Detail(reply,"native guild validation rejected name/party/school/level/living/money"); return FALSE; }
        // Completed cached operations can be superseded by the same leader's
        // next authenticated operation. The durable fee fence remains on disk.
        for (FieldPendingMap::iterator i=s_field.begin();i!=s_field.end();)
        {
            FieldPendingMap::iterator current=i++;
            if (current->first!=key && current->second.proof.leaderUser==reply.leaderUser &&
                current->second.proof.phase==PHASE_CHARGED) s_field.erase(current);
        }
        if (s_field.size()>=450 && s_field.find(key)==s_field.end())
        { Detail(reply,"guild Field validation capacity reached"); return FALSE; }
        reply.base.bSuccess=TRUE; Detail(reply,"native requirements validated; DB creation not yet completed");
        s_field[key].proof=reply;
        return TRUE;
    }

    reply.phase=PHASE_CHARGED; reply.clubID=request.dwCount;
    FieldPendingMap::iterator found=s_field.find(key);
    if (found==s_field.end() || found->second.proof.leaderUser!=request.dwTemplateCharID)
    { Detail(reply,"PENDING_REVIEW Field validation receipt missing (restart or expired state); fee not retried"); return FALSE; }
    const GuildValidated original=found->second.proof;
    if (original.phase==PHASE_CHARGED)
    {
        reply=original; // Includes failure/uncertain receipts; never charge a duplicate.
        if (reply.clubID!=request.dwCount) { reply.base.bSuccess=FALSE; Detail(reply,"guild finalize club ID changed"); }
        return reply.base.bSuccess;
    }
    if (!leader || !Gather(field,*leader,reply)) return FALSE;
    StringCchCopyA(reply.name,CHAR_SZNAME,original.name);
    if (!Same(original,reply) || !ValidateNative(*leader,reply))
    { Detail(reply,"NOT_CHARGED guild cohort changed or native requirements no longer met"); return FALSE; }

    FeeReceipt receipt; receipt.user=reply.leaderUser; receipt.operation=request.dwOperationID;
    receipt.admin=request.dwAdminGaeaID; receipt.club=request.dwCount;
    receipt.generation=reply.leaderGeneration; receipt.fence=Fence(original); receipt.state=1;
    char path[MAX_PATH]={0}; FeeReceipt old;
    if (!ReceiptPath(receipt.user,path,sizeof(path)))
    { Detail(reply,"NOT_CHARGED fee receipt path unavailable"); return FALSE; }
    if (GetFileAttributesA(path)!=INVALID_FILE_ATTRIBUTES)
    {
        if (!ReadReceipt(path,old) || old.user!=receipt.user || old.state!=2)
        { Detail(reply,"PENDING_REVIEW previous fee attempt is uncertain; no automatic charge or refund"); return FALSE; }
        if (old.operation==receipt.operation && old.admin==receipt.admin && old.club==receipt.club)
        {
            if (old.user==receipt.user && old.generation==receipt.generation && old.fence==receipt.fence)
            {
                reply.base.bSuccess=TRUE; Detail(reply,"fee already saved; duplicate finalize acknowledged without debit");
                found->second.proof=reply; return TRUE;
            }
            Detail(reply,"PENDING_REVIEW fee receipt identity changed after restart; no automatic charge"); return FALSE;
        }
    }
    if (!WriteReceipt(path,receipt))
    { Detail(reply,"NOT_CHARGED cannot persist fee-attempt receipt"); return FALSE; }

    GLMSG::SNET_CLUB_NEW_2FLD charge;
    charge.emFB=EMCLUB_NEW_FB_OK; charge.dwCLUBID=request.dwCount;
    StringCchCopyA(charge.szClubName,CHAR_SZNAME,reply.name);
    const LONGLONG before=leader->m_lnMoney;
    const LONGLONG fee=GLCONST_CHAR::sCLUBRANK[0].m_dwPay;
    reply.base.bSuccess=FALSE;
    Detail(reply,"PENDING_REVIEW fee save uncertain; no automatic charge retry or refund");
    found->second.proof=reply; // Fence before the native debit, including synchronous save failure.
    if (before<fee || leader->MsgClubNew2FLD(reinterpret_cast<NET_MSG_GENERIC*>(&charge))!=S_OK ||
        leader->m_lnMoney!=before-fee || !field.SaveRanLifePersistentAI(reply.leaderUser)) return FALSE;
    receipt.state=2;
    if (!WriteReceipt(path,receipt)) return FALSE;
    reply.base.bSuccess=TRUE; Detail(reply,"native guild fee deducted once and character save completed");
    found->second.proof=reply;
    return TRUE;
}
}
