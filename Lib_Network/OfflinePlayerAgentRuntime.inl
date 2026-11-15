// Included once by s_CAgentServerMsg.cpp. All protocol state belongs to the
// Agent worker; the short directory lock also protects asynchronous close and
// login-result callers. No CAgentServer/GLCharAG layout change.
#include "OfflinePlayerAccountStore.h"
#include <objbase.h>

namespace OfflineAgentDetail
{
    struct Guard
    {
        CLock& lock;
        Guard(CLock& value):lock(value){lock.LockOn();}
        ~Guard(){lock.LockOff();}
    private: Guard(const Guard&); Guard& operator=(const Guard&);
    };
    struct Owner
    {
        OfflinePlayer::Control wire;
        OfflinePlayer::Transport::EndpointKey client,pipe;
        DWORD actor,phase,tick;
        bool attempted,stop,removed,characterOffline,clientReleased,pipeReleased,counted;
        int game,total,offline;
        Owner():actor(GAEAID_NULL),phase(0),tick(0),attempted(false),stop(false),
            removed(false),characterOffline(false),clientReleased(false),pipeReleased(false),
            counted(false),game(0),total(0),offline(0){}
    };
    struct Transition
    {
        OfflinePlayer::Transport::EndpointKey client;
        DWORD actor,character,field,channel,tick;
        std::vector<char> bytes;
        Transition():actor(GAEAID_NULL),character(0),field(FIELDSERVER_MAX),channel(0),tick(0){}
    };
    typedef std::map<DWORD,Owner> Owners;
    CLock directoryLock;
    std::map<const CAgentServer*,Owners> directory;
    std::map<const CAgentServer*,bool> shuttingDown;
    std::map<const CAgentServer*,std::map<DWORD,Transition> > transitions;
    bool Reserved(DWORD user,DWORD character)
    {return (user>=20000 && user<=20499)||(character>=20000 && character<=20499);}
    bool NativeProvider(DWORD provider)
    {
        return provider==SP_MINCOMS || provider==SP_TAIWAN ||
            provider==SP_CHINA || provider==SP_THAILAND;
    }
    bool Current(CClientManager* manager,const OfflinePlayer::Transport::EndpointKey& key,bool released)
    {
        OfflinePlayer::Transport::EndpointKey live;
        return !released && OfflinePlayer::Transport::SharedAdapter().CaptureEndpoint(manager,key.slot,live) &&
            live.Same(key);
    }
    bool Valid(const OfflinePlayer::Control& value)
    {
        return value.version==OfflinePlayer::WIRE_VERSION && value.user && value.character &&
            !Reserved(value.user,value.character) && value.boot && value.generation &&
            (value.mode==OfflinePlayer::WIRE_BOT || value.mode==OfflinePlayer::WIRE_AFK) &&
            value.field<FIELDSERVER_MAX && value.channel<MAX_CHANNEL_NUMBER &&
            value.fieldActor!=GAEAID_NULL && value.fieldAgent>=NET_RESERVED_SLOT &&
            OfflinePlayer::AccountStoreGuidValid(value.token);
    }
    void Reply(CAgentServer& server,const OfflinePlayer::Control& value,DWORD action)
    {
        OfflinePlayer::Control reply=value; reply.action=action;
        reply.nmg.nType=NET_MSG_OFFLINE_PLAYER_A2F;
        server.SendFieldSvr(int(value.field),&reply,int(value.channel));
    }
}

bool CAgentServer::OfflinePlayerBlocks(DWORD slot)
{
    using namespace OfflineAgentDetail;
    Guard guard(directoryLock);
    Owners& owners=directory[this];
    for(Owners::const_iterator i=owners.begin();i!=owners.end();++i)
        if((i->second.client.slot==slot && Current(m_pClientManager,i->second.client,i->second.clientReleased)) ||
            (i->second.pipe.slot==slot && Current(m_pClientManager,i->second.pipe,i->second.pipeReleased))) return true;
    return false;
}

bool CAgentServer::OfflinePlayerClose(DWORD slot)
{
    using namespace OfflineAgentDetail;
    Guard guard(directoryLock);
    Owners& owners=directory[this];
    for(Owners::iterator i=owners.begin();i!=owners.end();++i)
    {
        Owner& owner=i->second;
        const bool client=owner.client.slot==slot && Current(m_pClientManager,owner.client,owner.clientReleased);
        const bool pipe=owner.pipe.slot==slot && Current(m_pClientManager,owner.pipe,owner.pipeReleased);
        if(!client && !pipe) continue;
        // Closing our deliberately frozen client is not a new stop request.
        if((client && owner.phase<2) || pipe)
            owner.stop=true;
        // A rejected/unknown claim has not admitted a controller. Preserve the
        // socket identity via this directory guard, but do not orphan a retained
        // endpoint when Begin returns a definitive conflict.
        if(owner.phase) OfflinePlayer::Transport::SharedAdapter().FreezeRetained(client ? owner.client : owner.pipe);
        return true; // Never run normal logout, channel removal, or slot reset.
    }
    return false;
}

bool CAgentServer::OfflineLoginCurrent(DWORD client,ULONGLONG epoch,const char* id,const char* ip)
{
    OfflinePlayer::Transport::EndpointKey endpoint;
    return id && ip && epoch && client<DWORD(m_nMaxClient) && m_pClientManager->IsOnline(client) &&
        OfflinePlayer::Transport::SharedAdapter().CaptureEndpoint(m_pClientManager,client,endpoint) &&
        endpoint.epoch==epoch && !strcmp(m_pClientManager->GetUserID(client),id) &&
        !strcmp(m_pClientManager->GetClientIP(client),ip);
}

bool CAgentServer::TryOfflineLogin(DWORD client,const char* id,const char* password,
    const char* ip,const char* randomProof,int proofIndex,int group,int server,DWORD provider,ULONGLONG endpointEpoch)
{
    using namespace OfflinePlayer;
    if(!OfflineLoginCurrent(client,endpointEpoch,id,ip)) return true;
    DWORD user=0;
    COdbcManager* database=COdbcManager::GetInstance();
    const int status=database ? database->OfflineSessionStatusByLogin(id,user) : -1;
    if(status==0) return !OfflineLoginCurrent(client,endpointEpoch,id,ip);
    // Only proven absence on the SAME original attempt permits legacy login.
    Transport::EndpointKey endpoint;
    if(!Transport::SharedAdapter().CaptureEndpoint(m_pClientManager,client,endpoint) ||
        endpoint.epoch!=endpointEpoch) return true;
    AuthResult result; result.client=client; result.endpointEpoch=endpointEpoch;
    result.result=EM_LOGIN_FB_SUB_SYSTEM;
    StringCchCopy(result.account,26,id ? id : "");
    StringCchCopy(result.ip,26,ip ? ip : "");
    GUID token={0};
    if(status>0 && database->OfflineSessionStatus(user,&token)>0)
    {
        result.user=user; result.token=token;
        // This build supports the existing native user_verify path. Alternate
        // provider authentication is not silently substituted with native SQL.
        const bool native=OfflineAgentDetail::NativeProvider(provider);
        const int proven=native ? database->CheckOfflinePlayerReconnectAuth(
            id,password,ip,randomProof,proofIndex,group,server) : 0;
        result.result=proven>0 && DWORD(proven)==user ? EM_LOGIN_FB_SUB_DUP : EM_LOGIN_FB_SUB_INCORRECT;
    }
    if(OfflineLoginCurrent(client,endpointEpoch,id,ip)) InsertLocalMsg(int(client),&result);
    return true;
}

bool CAgentServer::ProtectOfflineLoginBack(NET_LOGIN_FEEDBACK_DATA2* feedback)
{
    if(!feedback) return true;
    DWORD user=0;
    const int status=COdbcManager::GetInstance()->OfflineSessionStatusByLogin(feedback->szUserid,user);
    bool protectedOwner=status!=0;
    {
        OfflineAgentDetail::Guard guard(OfflineAgentDetail::directoryLock);
        const OfflineAgentDetail::Owners& owners=OfflineAgentDetail::directory[this];
        protectedOwner=protectedOwner || owners.find(feedback->nUserNum)!=owners.end();
    }
    if(!protectedOwner) return false;
    const DWORD client=DWORD(feedback->nClient);
    if(client>=DWORD(m_nMaxClient) || !m_pClientManager->IsOnline(client) ||
        strcmp(m_pClientManager->GetUserID(client),feedback->szUserid) ||
        strcmp(m_pClientManager->GetClientIP(client),feedback->szIp)) return true;
    m_pClientManager->SetAccountPass(client,false);
    m_pClientManager->SetAccountPassing(client,false);
    NET_LOGIN_FEEDBACK_DATA reply;
    reply.nmg.nType=NET_MSG_LOGIN_FB;
    reply.nResult=status>0 ? EM_LOGIN_FB_SUB_DUP : EM_LOGIN_FB_SUB_SYSTEM;
    SendClient(client,&reply);
    // No proof here means NO stop request, even when legacy user_verify said5.
    return true;
}

bool CAgentServer::ProcessOfflinePlayer(MSG_LIST* message)
{
    using namespace OfflinePlayer;
    using namespace OfflineAgentDetail;
    NET_MSG_GENERIC* generic=reinterpret_cast<NET_MSG_GENERIC*>(message->Buffer);
    if(generic->nType==NET_MSG_OFFLINE_PLAYER_AUTH_LOCAL)
    {
        if(!message->bLocalOrigin || generic->dwSize!=sizeof(AuthResult)) return true;
        const AuthResult& auth=*reinterpret_cast<const AuthResult*>(generic);
        Transport::EndpointKey endpoint;
        if(auth.client>=DWORD(m_nMaxClient) || !m_pClientManager->IsOnline(auth.client) ||
            !Transport::SharedAdapter().CaptureEndpoint(m_pClientManager,auth.client,endpoint) ||
            endpoint.epoch!=auth.endpointEpoch || auth.account[25] || auth.ip[25] ||
            strcmp(m_pClientManager->GetUserID(auth.client),auth.account) ||
            strcmp(m_pClientManager->GetClientIP(auth.client),auth.ip)) return true;
        if(auth.result==EM_LOGIN_FB_SUB_DUP)
        {
            Guard guard(directoryLock); Owners& owners=directory[this];
            Owners::iterator i=owners.find(auth.user);
            if(i!=owners.end() && !memcmp(&i->second.wire.token,&auth.token,sizeof(GUID)))
            {
                i->second.stop=true;
                CConsoleMessage::GetInstance()->Write("OfflinePlayer authenticated reconnect: user=%u char=%u stop requested",auth.user,i->second.wire.character);
            }
        }
        m_pClientManager->SetAccountPass(auth.client,false);
        m_pClientManager->SetAccountPassing(auth.client,false);
        NET_LOGIN_FEEDBACK_DATA reply; reply.nmg.nType=NET_MSG_LOGIN_FB;
        reply.nResult=auth.result; SendClient(auth.client,&reply);
        return true;
    }
    if(generic->nType==NET_MSG_OFFLINE_PLAYER_A2F ||
        generic->nType==NET_MSG_OFFLINE_PLAYER_BARRIER_LOCAL ||
        generic->nType==NET_MSG_OFFLINE_PLAYER_REQUEST) return true;
    if(generic->nType!=NET_MSG_OFFLINE_PLAYER_F2A) return false;
    if(message->bLocalOrigin || generic->dwSize!=sizeof(Control)) return true;
    const Control& control=*reinterpret_cast<const Control*>(generic);
    if(!Valid(control) || !RanLifeSourceSlotMatches(message->dwClient,DWORD(m_nMaxClient),
        control.field,control.channel) || !m_pClientManager->IsOnline(message->dwClient)) return true;
    Guard guard(directoryLock); Owners& owners=directory[this];
    Owners::iterator found=owners.find(control.user);
    if(found==owners.end())
    {
        // Lost release packet: exact historical token, not a missing-row guess.
        if(control.action==CONTROL_SAVED &&
            COdbcManager::GetInstance()->OfflineSessionStatusToken(control.user,control.token)==0)
        {Reply(*this,control,CONTROL_RELEASE);return true;}
        if(control.action!=CONTROL_PREPARE) return true;
        if(shuttingDown[this] || !NativeProvider(DWORD(m_nServiceProvider)))
        {Reply(*this,control,CONTROL_REJECTED);return true;}
        PGLCHARAG actor=GLAgentServer::GetInstance().GetCharID(control.character);
        if(!actor || actor->m_dwUserID!=control.user || actor->m_dwCurFieldSvr!=control.field ||
            actor->m_nChannel!=int(control.channel) || actor->m_sCurMapID.dwID!=control.map ||
            actor->m_dwClientID<NET_RESERVED_SLOT || actor->m_dwClientID>=DWORD(m_nMaxClient))
        {Reply(*this,control,CONTROL_REJECTED);return true;}
        const DWORD client=actor->m_dwClientID;
        if(!m_pClientManager->IsOnline(client) || !m_pClientManager->IsAccountPass(client) ||
            DWORD(m_pClientManager->GetUserNum(client))!=control.user ||
            DWORD(m_pClientManager->GetChaNum(client))!=control.character ||
            m_pClientManager->GetGaeaID(client)!=actor->m_dwGaeaID ||
            m_pClientManager->GetSlotFieldAgent(client)!=control.fieldAgent)
        {Reply(*this,control,CONTROL_REJECTED);return true;}
        Owner owner; owner.wire=control; owner.actor=actor->m_dwGaeaID;
        if(!Transport::SharedAdapter().CaptureEndpoint(m_pClientManager,client,owner.client) ||
            !Transport::SharedAdapter().CaptureEndpoint(m_pClientManager,client+DWORD(m_nMaxClient),owner.pipe))
        {Reply(*this,control,CONTROL_REJECTED);return true;}
        owners.insert(std::make_pair(control.user,owner)); found=owners.find(control.user);
    }
    Owner& owner=found->second;
    if(!owner.wire.SameOwner(control)) return true;
    if(control.action==CONTROL_STOP) owner.stop=true;
    else if(control.action==CONTROL_ARM && owner.phase==1 && !owner.stop)
    {
        if(COdbcManager::GetInstance()->AdvanceOfflineSession(control.user,control.token,2)==1)
            owner.phase=2; // Guard expected EOF before actually closing socket.
    }
    else if(control.action==CONTROL_SAVED && owner.phase>=1 &&
        COdbcManager::GetInstance()->OfflineSessionStatusToken(control.user,control.token)==4)
    {owner.stop=true;owner.phase=5;}
    if(control.action==CONTROL_PREPARE && owner.phase==1)
        Reply(*this,owner.wire,CONTROL_PREPARED);
    return true;
}

void CAgentServer::QueueOfflineFieldTransition(NET_MSG_GENERIC* message,DWORD client,DWORD actor)
{
    using namespace OfflineAgentDetail;
    if(!message || message->dwSize<sizeof(NET_MSG_GENERIC) || message->dwSize>NET_DATA_BUFSIZE ||
        client<NET_RESERVED_SLOT || client>=DWORD(m_nMaxClient) || OfflinePlayerBlocks(client)) return;
    PGLCHARAG character=GLAgentServer::GetInstance().GetChar(actor);
    Transition transition;
    if(!character || character->m_dwClientID!=client || character->m_dwNextFieldSvr==FIELDSERVER_MAX ||
        !OfflinePlayer::Transport::SharedAdapter().CaptureEndpoint(m_pClientManager,client,transition.client)) return;
    transition.actor=actor;transition.character=character->m_dwCharID;
    transition.field=character->m_dwNextFieldSvr;transition.channel=DWORD(character->m_nChannel);
    transition.bytes.assign(reinterpret_cast<const char*>(message),
        reinterpret_cast<const char*>(message)+message->dwSize);
    Guard guard(directoryLock);
    // One transition per live client epoch. Duplicate feedback cannot replace
    // the pending owner or queue a second connection attempt.
    transitions[this].insert(std::make_pair(client,transition));
    m_pClientManager->CloseField(client);
}

void CAgentServer::OfflinePlayerFrame()
{
    using namespace OfflinePlayer;
    using namespace OfflineAgentDetail;
    Guard guard(directoryLock);
    const DWORD now=GetTickCount(); COdbcManager* database=COdbcManager::GetInstance();
    Owners& owners=directory[this];
    for(Owners::iterator i=owners.begin();i!=owners.end();)
    {
        Owners::iterator current=i++; Owner& owner=current->second;
        // Bounded retries pace SQL/control traffic. They NEVER prove drain/save.
        if(owner.attempted && DWORD(now-owner.tick)<1000) continue;
        owner.attempted=true;owner.tick=now;
        if(owner.phase==0)
        {
            const int claimed=database->BeginOfflineSession(owner.wire.user,owner.wire.character,
                owner.wire.token,owner.wire.mode,owner.wire.map,DWORD(m_nServerGroup),DWORD(m_nServerNum));
            if(claimed==0)
            {
                Reply(*this,owner.wire,CONTROL_REJECTED);
                const Transport::EndpointKey endpoint=owner.client;
                const bool disconnected=owner.stop;
                owners.erase(current);
                if(disconnected && Current(m_pClientManager,endpoint,false)) CloseClient(endpoint.slot);
                continue;
            }
            if(claimed!=1) continue; // Ambiguous commit: keep both reservations.
            owner.phase=1;Reply(*this,owner.wire,CONTROL_PREPARED);
            CConsoleMessage::GetInstance()->Write("OfflinePlayer reserved: user=%u char=%u mode=%u",owner.wire.user,owner.wire.character,owner.wire.mode);
        }
        if(owner.stop && owner.phase<5)
        {
            if(database->AdvanceOfflineSession(owner.wire.user,owner.wire.token,3)==1)
            {owner.phase=4;Reply(*this,owner.wire,CONTROL_STOP);}
            continue;
        }
        if(owner.phase==2)
        {
            Transport::SharedAdapter().FreezeRetained(owner.client);
            if(Transport::SharedAdapter().CanRelease(owner.client))
            {owner.phase=3;Reply(*this,owner.wire,CONTROL_DETACHED);}
        }
        else if(owner.phase==3) Reply(*this,owner.wire,CONTROL_DETACHED);
        if(owner.phase!=5 && owner.phase!=6) continue;
        if(owner.phase==5)
        {
            Transport::SharedAdapter().FreezeRetained(owner.client);
            Transport::SharedAdapter().FreezeRetained(owner.pipe);
            if(!Transport::SharedAdapter().CanRelease(owner.client) ||
                !Transport::SharedAdapter().CanRelease(owner.pipe)) continue;
            if(!owner.removed)
            {
                PGLCHARAG actor=GLAgentServer::GetInstance().GetChar(owner.actor);
                if(!actor || actor->m_dwUserID!=owner.wire.user || actor->m_dwCharID!=owner.wire.character ||
                    actor->m_dwClientID!=owner.client.slot) continue;
                owner.game=m_pClientManager->GetLoginTime(owner.client.slot);
                if(owner.game<0) owner.game=0;
                const int previous=m_pClientManager->GetChinaGameTime(owner.client.slot);
                owner.total=previous>=0 && previous<=0x7fffffff-owner.game ? previous+owner.game : owner.game;
                owner.offline=m_pClientManager->GetChinaOfflineTime(owner.client.slot);
                if(owner.offline<0) owner.offline=0;
                if(GLAgentServer::GetInstance().DropOutPC(owner.actor)!=S_OK) continue;
                owner.removed=true;
            }
            if(!owner.characterOffline)
            {
                if(database->SetCharacterOffline(int(owner.wire.character))!=DB_OK) continue;
                owner.characterOffline=true;
            }
            if(database->FinishOfflineSession(owner.wire.user,owner.wire.token,
                owner.game,owner.total,owner.offline)!=1) continue;
            owner.phase=6;
        }
        if(!owner.counted)
        {DecreaseChannelUser(int(owner.wire.channel));owner.counted=true;SessionSndSvrCurState();}
        if(!owner.clientReleased)
        {
            Transport::SharedAdapter().FinalSaveAcknowledged(owner.client);
            owner.clientReleased=Transport::SharedAdapter().ReleaseRetained(owner.client);
        }
        if(!owner.pipeReleased)
        {
            Transport::SharedAdapter().FinalSaveAcknowledged(owner.pipe);
            owner.pipeReleased=Transport::SharedAdapter().ReleaseRetained(owner.pipe);
        }
        if(owner.clientReleased && owner.pipeReleased)
        {
            Reply(*this,owner.wire,CONTROL_RELEASE);
            CConsoleMessage::GetInstance()->Write("OfflinePlayer final save/account release: user=%u char=%u result=ok",owner.wire.user,owner.wire.character);
            owners.erase(current);
        }
    }
    std::map<DWORD,Transition>& waiting=transitions[this];
    for(std::map<DWORD,Transition>::iterator i=waiting.begin();i!=waiting.end();)
    {
        std::map<DWORD,Transition>::iterator current=i++; Transition& transition=current->second;
        Transport::EndpointKey live,oldPipe;
        PGLCHARAG actor=GLAgentServer::GetInstance().GetChar(transition.actor);
        if(!actor || actor->m_dwCharID!=transition.character || actor->m_dwClientID!=current->first ||
            actor->m_dwNextFieldSvr!=transition.field || actor->m_nChannel!=int(transition.channel) ||
            !Transport::SharedAdapter().CaptureEndpoint(m_pClientManager,current->first,live) ||
            !live.Same(transition.client)) {waiting.erase(current);continue;}
        if(Transport::SharedAdapter().CaptureEndpoint(m_pClientManager,
            current->first+DWORD(m_nMaxClient),oldPipe) || DWORD(now-transition.tick)<250) continue;
        transition.tick=now;
        if(ConnectFieldSvr(current->first,transition.field,transition.actor,int(transition.channel))==NET_OK)
        {
            GLAgentServer::GetInstance().MsgProcess(
                reinterpret_cast<NET_MSG_GENERIC*>(&transition.bytes[0]),current->first,transition.actor);
            actor->ResetNextFieldSvr();waiting.erase(current);
        }
    }
}

void CAgentServer::OfflinePlayerStart()
{
    OfflineAgentDetail::Guard guard(OfflineAgentDetail::directoryLock);
    if(OfflineAgentDetail::directory[this].empty())
    {OfflineAgentDetail::shuttingDown[this]=false;OfflineAgentDetail::transitions[this].clear();}
}

void CAgentServer::OfflinePlayerDrainShutdown()
{
    bool reported=false;
    for(;;)
    {
        bool drained=false;
        {
            OfflineAgentDetail::Guard guard(OfflineAgentDetail::directoryLock);
            OfflineAgentDetail::shuttingDown[this]=true;
            OfflineAgentDetail::Owners& owners=OfflineAgentDetail::directory[this];
            for(OfflineAgentDetail::Owners::iterator i=owners.begin();i!=owners.end();++i) i->second.stop=true;
            drained=owners.empty();
            if(drained) OfflineAgentDetail::transitions[this].clear();
        }
        if(drained) return;
        if(!reported)
        {CConsoleMessage::GetInstance()->Write("OfflinePlayer shutdown: waiting for final saves; workers/control stay alive");reported=true;}
        // This is the ordinary blocking UI Stop path, NOT a release timeout.
        // The world/DB/IO workers continue. A storage outage deliberately waits.
        Sleep(10);
    }
}
