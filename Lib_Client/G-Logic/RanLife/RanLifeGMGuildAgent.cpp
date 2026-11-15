#include "stdafx.h"
#include "RanLifeGMGuildControl.h"
#include "RanLifeParty.h"
#include "RanLifeHunterStateAgent.h"
#include "../../../Lib_Network/s_CAgentServer.h"
#include "../../../Lib_Network/RanLifeGMPartyPlan.h"
#include "../../DbActionLogic.h"
#include "../GLParty.h"
#include <map>
#include <set>

namespace RanLifeGMGuild
{
namespace
{
    enum { ARMED=1, WAIT_DB=2, WAIT_FEE=3, ADOPTING=4, REVIEW=5 };
    const DWORD DB_MAGIC=0x47474442UL, JOURNAL_MAGIC=0x47474a31UL;
    struct DbProof { DWORD magic,operation,verified; };
    struct Journal
    {
        DWORD magic,user,operation,admin,phase,club,count;
        char name[CHAR_SZNAME]; GuildMemberProof members[8];
        Journal() { memset(this,0,sizeof(*this)); magic=JOURNAL_MAGIC; }
    };
    struct Pending
    {
        CAgentServer* agent; const RanLife::VirtualSessionRegistry* registry;
        DWORD operation,admin,phase,tick,club,party,map,field,channel;
        std::vector<RanLife::GMPartyMember> members;
        GuildValidated fieldProof; GLMSG::SNET_CLUB_NEW_DB2AGT dbReply;
        char reason[256];
        Pending() : agent(NULL),registry(NULL),operation(0),admin(0),phase(ARMED),
            tick(0),club(0),party(0),map(0),field(0),channel(0)
        { memset(reason,0,sizeof(reason)); memset(&dbReply,0,sizeof(dbReply)); }
    };
    typedef std::map<DWORD,Pending*> PendingMap;
    PendingMap s_pending;
    std::set<DWORD> s_completed;
    void Text(char* output,size_t capacity,const char* text)
    { if (output && capacity) { StringCchCopyA(output,capacity,text); output[capacity-1]=0; } }
    bool Path(DWORD user,char* path,size_t capacity)
    {
        DWORD n=GetModuleFileNameA(NULL,path,DWORD(capacity));
        char* slash=n && n<capacity ? strrchr(path,'\\') : NULL;
        return slash && SUCCEEDED(StringCchPrintfA(slash+1,capacity-(slash+1-path),
            "RanLifeGMGuild-%u.state",user));
    }
    bool ReadJournal(DWORD user,Journal& receipt)
    {
        char path[MAX_PATH]={0}; if (!Path(user,path,sizeof(path))) return false;
        HANDLE file=CreateFileA(path,GENERIC_READ,FILE_SHARE_READ,NULL,OPEN_EXISTING,0,NULL);
        if (file==INVALID_HANDLE_VALUE) return false;
        DWORD read=0; BOOL ok=ReadFile(file,&receipt,sizeof(receipt),&read,NULL); CloseHandle(file);
        return ok && read==sizeof(receipt) && receipt.magic==JOURNAL_MAGIC && receipt.user==user;
    }
    bool HasJournal(DWORD user)
    { char path[MAX_PATH]={0}; return Path(user,path,sizeof(path)) && GetFileAttributesA(path)!=INVALID_FILE_ATTRIBUTES; }
    bool SaveJournal(const Pending& p)
    {
        Journal receipt; receipt.user=p.members[0].user; receipt.operation=p.operation;
        receipt.admin=p.admin; receipt.phase=p.phase; receipt.club=p.club;
        receipt.count=DWORD(p.members.size());
        StringCchCopyA(receipt.name,CHAR_SZNAME,p.fieldProof.name);
        for (DWORD i=0;i<receipt.count;++i)
        {
            receipt.members[i].user=p.members[i].user; receipt.members[i].character=p.members[i].character;
            receipt.members[i].generation=p.members[i].generation; receipt.members[i].fieldSlot=p.members[i].fieldSlot;
        }
        char path[MAX_PATH]={0}; if (!Path(receipt.user,path,sizeof(path))) return false;
        HANDLE file=CreateFileA(path,GENERIC_WRITE,0,NULL,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,NULL);
        if (file==INVALID_HANDLE_VALUE) return false;
        DWORD written=0; BOOL ok=WriteFile(file,&receipt,sizeof(receipt),&written,NULL) &&
            written==sizeof(receipt) && FlushFileBuffers(file); CloseHandle(file); return ok!=FALSE;
    }
    void EraseJournal(DWORD user)
    { char path[MAX_PATH]={0}; if (Path(user,path,sizeof(path))) DeleteFileA(path); }
    bool Member(const RanLife::VirtualSessionRegistry& registry,DWORD user,RanLife::GMPartyMember& out)
    {
        const RanLife::VirtualSessionRecord* r=registry.FindByUser(user);
        GLCharAG* a=r ? GLAgentServer::GetInstance().GetCharID(r->identity.charId) : NULL;
        if (!r || !r->IsReady() || !a || !RanLife::PartyHuntIdentity(user,r->identity.charId) ||
            r->identity.userId!=user || a->m_dwUserID!=user || a->m_dwCharID!=user ||
            a->m_dwClientID!=r->binding.agentClientSlot || a->m_dwGaeaID!=r->binding.agentGaeaId ||
            a->m_dwCurFieldSvr!=r->binding.fieldServerId ||
            GLAgentServer::GetInstance().GetChar(a->m_dwGaeaID)!=a || a->m_bStartTeleport ||
            a->m_sCONFTING.IsCONFRONTING() || RanLife::HunterFieldStateAway(user,r->key.generation)) return false;
        out.user=user; out.character=r->identity.charId; out.slot=r->key.slot; out.generation=r->key.generation;
        out.agentClient=r->binding.agentClientSlot; out.gaea=r->binding.agentGaeaId;
        out.fieldSlot=r->binding.fieldAgentSlot; out.map=a->m_sCurMapID.dwID;
        out.field=a->m_dwCurFieldSvr; out.channel=a->m_nChannel; out.school=a->m_wSchool; out.level=a->m_wLevel;
        return out.Valid();
    }
    bool Capture(const RanLife::VirtualSessionRegistry& registry,GLCharAG* leader,
        std::vector<RanLife::GMPartyMember>& members)
    {
        members.clear(); if (!leader || leader->m_dwGuild!=CLUB_NULL) return false;
        GLPARTY* party=GLAgentServer::GetInstance().GetParty(leader->GetPartyID());
        if (!party || !party->ISMASTER(leader->m_dwGaeaID) || party->ISCONFTING() ||
            party->GETNUMBER()<GLCONST_CHAR::dwCLUB_PARTYNUM || party->GETNUMBER()>8) return false;
        RanLife::GMPartyMember first; if (!Member(registry,leader->m_dwUserID,first)) return false;
        members.push_back(first);
        for (GLPARTY::MEMBER_ITER i=party->m_cMEMBER.begin();i!=party->m_cMEMBER.end();++i)
        {
            GLCharAG* actor=GLAgentServer::GetInstance().GetChar(*i);
            RanLife::GMPartyMember member;
            if (!actor || !Member(registry,actor->m_dwUserID,member) || actor->m_dwGuild!=CLUB_NULL ||
                actor->GetPartyID()!=leader->GetPartyID() || member.map!=first.map || member.field!=first.field ||
                member.channel!=first.channel || (!GLCONST_CHAR::bCLUB_2OTHERSCHOOL && member.school!=first.school)) return false;
            if (member.user!=first.user) members.push_back(member);
        }
        return members.size()==party->GETNUMBER();
    }
    bool Current(const Pending& p)
    {
        GLCharAG* leader=GLAgentServer::GetInstance().GetCharID(p.members[0].character);
        std::vector<RanLife::GMPartyMember> now;
        if (!Capture(*p.registry,leader,now) || now.size()!=p.members.size() ||
            leader->GetPartyID()!=p.party) return false;
        for (size_t i=0;i<p.members.size();++i)
        {
            bool found=false;
            for (size_t j=0;j<now.size();++j) if (p.members[i].SameFence(now[j])) found=true;
            if (!found) return false;
        }
        return true;
    }
    void Remove(Pending* p)
    { s_pending.erase(p->members[0].user); delete p; }
    void Finish(Pending* p,bool ok,const char* reason,bool review)
    {
        Text(p->reason,sizeof(p->reason),reason);
        if (review) { p->phase=REVIEW; SaveJournal(*p); }
        else EraseJournal(p->members[0].user);
        RanLifeGmControl::FinishGuild(*p->agent,p->admin,p->operation,ok,reason);
        if (!review) Remove(p);
    }
    void Cleanup(Pending& p)
    {
        // Only the newly-created ID returned by our local DB job is eligible.
        // Native deletion checks the expected leader; no player guild is adopted/deleted here.
        if (p.club && !GLAgentServer::GetInstance().GetClubMan().GetClub(p.club))
            GLAgentServer::GetInstance().GetDBMan()->AddJob(new CDeleteClub(p.club,p.members[0].character));
    }
    class CreateVerifiedGuild : public CDbAction
    {
        GuildValidated m_proof; DWORD m_client;
    public:
        CreateVerifiedGuild(const GuildValidated& proof,DWORD client) : m_proof(proof),m_client(client) {}
        virtual int Execute(CServer* server)
        {
            GLMSG::SNET_CLUB_NEW_DB2AGT reply; memset(&reply,0,sizeof(reply));
            reply.nmg.dwSize=sizeof(reply); reply.nmg.nType=NET_MSG_GCTRL_CLUB_NEW_DB2AGT;
            reply.dwMasterID=m_proof.leaderUser; reply.emFB=EMCLUB_NEW_FB_FAIL;
            StringCchCopyA(reply.szClubName,CHAR_SZNAME,m_proof.name);
            DbProof fence; memset(&fence,0,sizeof(fence)); fence.magic=DB_MAGIC; fence.operation=m_proof.base.dwOperationID;
            const int created=m_pDbManager->CreateClub(CString(m_proof.name),m_proof.leaderUser);
            if (created>0)
            {
                reply.dwClubID=DWORD(created);
                for (DWORD i=0;i<m_proof.memberCount;++i)
                    m_pDbManager->AddClubMember(reply.dwClubID,m_proof.members[i].character);
                std::vector<GLCLUBMEMBER> actual;
                bool verified=m_pDbManager->GetClubMember(reply.dwClubID,actual)==DB_OK && actual.size()==m_proof.memberCount;
                for (DWORD i=0;i<m_proof.memberCount && verified;++i)
                {
                    bool found=false;
                    for (size_t j=0;j<actual.size();++j) if (actual[j].dwID==m_proof.members[i].character) found=true;
                    if (!found) verified=false;
                }
                if (verified) { reply.emFB=EMCLUB_NEW_FB_OK; fence.verified=1; }
                else m_pDbManager->DeleteClub(reply.dwClubID,m_proof.leaderUser);
            }
            else if (created==-1) reply.emFB=EMCLUB_NEW_FB_ALREADY;
            else if (created==-2) reply.emFB=EMCLUB_NEW_FB_NAME;
            memcpy(reply.buffer,&fence,sizeof(fence));
            reinterpret_cast<CAgentServer*>(server)->InsertLocalMsg(m_client,&reply);
            return created;
        }
    };
    bool MatchesProof(const Pending& p,const GuildValidated& proof)
    {
        if (proof.version!=PROOF_VERSION || proof.leaderUser!=p.members[0].user ||
            proof.leaderGeneration!=p.members[0].generation || proof.partyID!=p.party ||
            proof.map!=p.map || proof.channel!=p.channel || proof.memberCount!=p.members.size() ||
            proof.base.dwFieldServerID!=p.field || proof.base.dwOperationID!=p.operation ||
            proof.base.dwAdminGaeaID!=p.admin || !memchr(proof.name,0,sizeof(proof.name)) ||
            !memchr(proof.detail,0,sizeof(proof.detail))) return false;
        for (size_t i=0;i<p.members.size();++i)
        {
            bool found=false;
            for (DWORD j=0;j<proof.memberCount;++j)
                if (proof.members[j].user==p.members[i].user && proof.members[j].character==p.members[i].character &&
                    proof.members[j].generation==p.members[i].generation && proof.members[j].fieldSlot==p.members[i].fieldSlot) found=true;
            if (!found) return false;
        }
        return true;
    }
}

bool Status(DWORD user,char* report,size_t capacity)
{
    if (!report || !capacity) return false;
    PendingMap::iterator found=s_pending.find(user);
    if (found!=s_pending.end())
    {
        Pending& p=*found->second;
        _snprintf(report,capacity-1,"Guild user=%u op=%u phase=%u members=%u club=%u reason=%s",
            user,p.operation,p.phase,DWORD(p.members.size()),p.club,p.reason); report[capacity-1]=0; return true;
    }
    if (HasJournal(user))
    {
        Journal receipt;
        if (ReadJournal(user,receipt))
            _snprintf(report,capacity-1,"PENDING_REVIEW guild receipt after restart: user=%u op=%u phase=%u club=%u; no automatic create/debit/refund",
                user,receipt.operation,receipt.phase,receipt.club);
        else Text(report,capacity,"PENDING_REVIEW guild journal unreadable; no automatic create/debit/refund");
        if (report && capacity) report[capacity-1]=0; return true;
    }
    Text(report,capacity,"No pending GM guild creation for this AI."); return false;
}

bool Arm(CAgentServer& agent,const RanLife::VirtualSessionRegistry& registry,
    GLCharAG* leader,DWORD operation,DWORD admin,char* report,size_t capacity)
{
    if (!report || !capacity || !leader || !operation) return false;
    const DWORD user=leader->m_dwUserID;
    if (s_pending.find(user)!=s_pending.end() || HasJournal(user)) { Status(user,report,capacity); return false; }
    Pending* p=new Pending;
    if (!Capture(registry,leader,p->members))
    { delete p; Text(report,capacity,"Guild rejected: native-size AI-only ready party, unguilded leader/master and same map are required."); return false; }
    p->agent=&agent; p->registry=&registry; p->operation=operation; p->admin=admin;
    p->party=leader->GetPartyID(); p->map=p->members[0].map; p->field=p->members[0].field;
    p->channel=DWORD(p->members[0].channel); p->tick=GetTickCount();
    Text(p->reason,sizeof(p->reason),"awaiting authenticated Field native validation");
    s_pending[user]=p; Text(report,capacity,p->reason); return true;
}

bool ReceiveValidated(CAgentServer& agent,const RanLife::VirtualSessionRegistry& registry,
    const GuildValidated& proof)
{
    PendingMap::iterator found=s_pending.find(proof.leaderUser);
    if (found==s_pending.end()) return false;
    Pending* p=found->second;
    if (p->agent!=&agent || p->registry!=&registry || proof.base.dwOperationID!=p->operation ||
        proof.base.dwAdminGaeaID!=p->admin) return false;
    if (p->phase==REVIEW) return true;
    if (proof.phase==PHASE_VALIDATED && p->phase==ARMED)
    {
        if (!proof.base.bSuccess || !MatchesProof(*p,proof) || !Current(*p))
        {
            const char* reason=memchr(proof.detail,0,sizeof(proof.detail)) && proof.detail[0] ?
                proof.detail : "Guild rejected: Field native validation or AI generation/party snapshot changed.";
            Finish(p,false,reason,false); return true;
        }
        p->fieldProof=proof; p->phase=WAIT_DB; p->tick=GetTickCount();
        Text(p->reason,sizeof(p->reason),"native DB create/member verification pending");
        if (!SaveJournal(*p)) { Finish(p,false,"Guild rejected: cannot persist DB submission receipt; no DB job queued.",false); return true; }
        GLDBMan* db=GLAgentServer::GetInstance().GetDBMan();
        if (!db) { Finish(p,false,"Guild rejected: native DB manager unavailable.",false); return true; }
        db->AddJob(new CreateVerifiedGuild(proof,p->members[0].agentClient));
        return true;
    }
    if (proof.phase==PHASE_CHARGED && p->phase==WAIT_FEE)
    {
        if (!proof.base.bSuccess || proof.clubID!=p->club || !MatchesProof(*p,proof) || !Current(*p))
        {
            Cleanup(*p);
            char reason[256]={0};
            _snprintf(reason,sizeof(reason)-1,"PENDING_REVIEW guild fee/cohort: %.155s; new guild cleanup requested; no automatic refund.",
                memchr(proof.detail,0,sizeof(proof.detail)) ? proof.detail : "invalid Field proof");
            Finish(p,false,reason,true); return true;
        }
        p->phase=ADOPTING;
        if (!SaveJournal(*p)) { Cleanup(*p); Finish(p,false,"PENDING_REVIEW cannot persist adoption receipt after saved fee.",true); return true; }
        const HRESULT adopted=GLAgentServer::GetInstance().MsgProcess(
            reinterpret_cast<NET_MSG_GENERIC*>(&p->dbReply),p->members[0].agentClient,p->members[0].gaea);
        GLCLUB* club=GLAgentServer::GetInstance().GetClubMan().GetClub(p->club);
        if (FAILED(adopted) || !club || club->m_dwMasterID!=p->members[0].character || club->GetNemberNum()!=p->members.size())
        { Finish(p,false,"PENDING_REVIEW native club adoption failed after verified DB and saved fee; no automatic refund.",true); return true; }
        char text[256]={0}; _snprintf(text,sizeof(text)-1,"Guild created: %s club=%u leader=%u native-members=%u; native fee saved once.",
            proof.name,p->club,p->members[0].user,DWORD(p->members.size()));
        s_completed.insert(p->club); if (s_completed.size()>450) s_completed.erase(s_completed.begin());
        Finish(p,true,text,false); return true;
    }
    return true; // Duplicate/out-of-phase proof never launches another DB or fee action.
}

bool HandleDbCallback(GLAgentServer& server,DWORD client,const GLMSG::SNET_CLUB_NEW_DB2AGT& reply)
{
    if (reply.dwMasterID<20050 || reply.dwMasterID>20499) return false;
    if (s_completed.find(reply.dwClubID)!=s_completed.end()) return true;
    PendingMap::iterator found=s_pending.find(reply.dwMasterID);
    if (found==s_pending.end()) return true;
    Pending* p=found->second; DbProof fence; memcpy(&fence,reply.buffer,sizeof(fence));
    if (fence.magic!=DB_MAGIC || fence.operation!=p->operation ||
        !memchr(reply.szClubName,0,sizeof(reply.szClubName)) || strcmp(reply.szClubName,p->fieldProof.name)) return true;
    if (p->phase==ADOPTING && fence.verified==1 && reply.dwClubID==p->club) return false;
    if (p->phase==REVIEW)
    {
        // A timed-out DB job can still complete. Never adopt or charge it;
        // remove only the new local-job ID, retaining the review receipt.
        if (reply.dwClubID && (!p->club || p->club==reply.dwClubID))
        {
            p->club=reply.dwClubID; Cleanup(*p);
            Text(p->reason,sizeof(p->reason),"PENDING_REVIEW late DB completion; new guild cleanup requested; no fee retry or refund");
            SaveJournal(*p);
        }
        return true;
    }
    if (p->phase!=WAIT_DB) return true;
    p->club=reply.dwClubID;
    if (reply.emFB!=EMCLUB_NEW_FB_OK || fence.verified!=1)
    {
        if (p->club) Finish(p,false,"PENDING_REVIEW native member DB verification failed; native cleanup attempted.",true);
        else Finish(p,false,"Guild DB create rejected (duplicate name/master or database failure); no fee charged.",false);
        return true;
    }
    if (!Current(*p)) { Cleanup(*p); Finish(p,false,"PENDING_REVIEW AI generation/party changed before DB adoption; new guild cleanup requested; no fee charged.",true); return true; }
    p->dbReply=reply; p->phase=WAIT_FEE; p->tick=GetTickCount();
    Text(p->reason,sizeof(p->reason),"native DB members verified; waiting for Field fee-save ACK");
    if (!SaveJournal(*p)) { Cleanup(*p); Finish(p,false,"PENDING_REVIEW cannot persist fee-phase receipt; fee not requested.",true); return true; }
    GLMSG::SNET_GM_RANLIFE_A2F finalize;
    finalize.dwAction=ACTION; finalize.dwOperationID=p->operation; finalize.dwAdminGaeaID=p->admin;
    finalize.dwTemplateCharID=p->members[0].user; finalize.dwCount=p->club; finalize.dwRadius=FINALIZE_PHASE;
    if (p->agent->SendFieldSvr(int(p->field),&finalize,int(p->channel))!=NET_OK)
        Finish(p,false,"PENDING_REVIEW Field fee request could not be confirmed; no automatic retry/refund.",true);
    (void)server; (void)client;
    return true;
}

bool SuppressDuplicateFee(DWORD user,DWORD club)
{
    PendingMap::iterator p=s_pending.find(user);
    return p!=s_pending.end() && p->second->phase==ADOPTING && p->second->club==club;
}
bool SuppressDuplicateMemberWrite(DWORD user,DWORD club) { return SuppressDuplicateFee(user,club); }

void Poll(CAgentServer& agent,const RanLife::VirtualSessionRegistry& registry,DWORD now)
{
    for (PendingMap::iterator i=s_pending.begin();i!=s_pending.end();)
    {
        Pending* p=i->second; ++i;
        if (p->agent!=&agent || p->registry!=&registry || p->phase==REVIEW) continue;
        if (DWORD(now-p->tick)<60000) continue;
        if (p->phase==ARMED) Finish(p,false,"Guild Field validation timed out; no DB job or fee was started.",false);
        else Finish(p,false,"PENDING_REVIEW guild DB/fee completion timed out; query guild status; no automatic create/debit/refund retry.",true);
    }
}
}
