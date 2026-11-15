// Field world-thread coordinator. Include once at end of s_CFieldServerMsg.cpp.
// No GLChar/CFieldServer fields or vtables are added. Worker close guards only
// mark intent/seal exact transport epochs; world mutation stays on Field update.
#include <map>
#include <objbase.h>
#include "OfflinePlayerAccountStore.h"
#include "../Lib_Client/G-Logic/GLBotSystem/OfflinePlayerMessages.h"
#include "../Lib_Client/G-Logic/GLBotSystem/OfflinePlayerPolicy.h"
#include "../Lib_Client/G-Logic/GLBotSystem/OfflinePlayerRuntime.h"
#include "../Lib_Client/G-Logic/GLBotSystem/OfflineBotCombat.h"
#include "../Lib_Client/G-Logic/GLBotSystem/OfflineAfkController.h"
#include "../Lib_Client/G-Logic/GLBotSystem/GLBotSystem.h"
#include "../Lib_Client/G-Logic/GLBotSystem/OfflinePetFeed.inl"
#include "OfflinePlayerPetSave.inl"

namespace OfflineFieldDetail
{
    using namespace OfflinePlayer;
    enum Phase { FIELD_WAIT_AGENT=0,FIELD_PREPARING,FIELD_CHECKPOINT,FIELD_WAIT_ARM,FIELD_RUNNING,FIELD_STOPPING,FIELD_SAVING,FIELD_WAIT_RELEASE,FIELD_FROZEN };
    enum BarrierKind { NO_BARRIER=0,INITIAL_DRAIN,CHECKPOINT_DRAIN,STOP_DRAIN,FINAL_DRAIN };
    struct Entry
    {
        CFieldServer* server;CClientField* manager;Control control;Binding binding;
        GLChar* actor;Transport::EndpointKey client,pipe;
        Session session;BotConfig config;BotCombatState combat;AfkOwner afkOwner;AfkState afk;
        Receipt checkpointReceipt,finalReceipt;
        Phase phase;BarrierKind barrierKind;DWORD barrierSequence,barrierAck;
        DWORD sendAfter,barrierAfter,stopAfter,retrySaveAfter,debitAfter,handoffDeadline,potionLogAfter;
        bool checkpointPaused;
        DWORD petGUID,petID,petFeedAfter,petSaveSequence,petSaveAck,petSaveAfter;
        OfflinePetSaveDetail::Snapshot petSnapshot;
        bool petSaveInFlight,petSaveSucceeded,petFinalCaptured;
        bool journal,admitted,stopRequested,agentStop,agentDetached,controllersStopped;
        bool checkpointIssued,finalIssued,finalCommitted,actorGone,journalSaved;
        bool clientFrozen,pipeFrozen,clientReleased,pipeReleased,releaseRequested;
        bool debitPending,debitInsufficient;GUID debitReceipt;DWORD debitSeconds;
        StopReason stopReason;
        Entry():server(0),manager(0),actor(0),phase(FIELD_WAIT_AGENT),barrierKind(NO_BARRIER),barrierSequence(0),
            barrierAck(0),sendAfter(0),barrierAfter(0),stopAfter(0),retrySaveAfter(0),debitAfter(0),handoffDeadline(0),potionLogAfter(0),checkpointPaused(false),
            petGUID(GAEAID_NULL),petID(0),petFeedAfter(0),petSaveSequence(0),petSaveAck(0),petSaveAfter(0),
            petSaveInFlight(false),petSaveSucceeded(false),petFinalCaptured(false),
            journal(false),admitted(false),stopRequested(false),agentStop(false),agentDetached(false),
            controllersStopped(false),checkpointIssued(false),finalIssued(false),finalCommitted(false),
            actorGone(false),journalSaved(false),clientFrozen(false),pipeFrozen(false),clientReleased(false),
            pipeReleased(false),releaseRequested(false),debitPending(false),debitInsufficient(false),
            debitSeconds(0),stopReason(STOP_REQUESTED)
        {ZeroMemory(&debitReceipt,sizeof(debitReceipt));}
    };
    typedef std::map<DWORD,Entry*> Entries;
    typedef std::map<CFieldServer*,Entries> Servers;
    typedef std::map<const GLChar*,Entry*,std::less<const GLChar*> > Actors;
    static CLock mutex;
    static Servers servers;
    static Actors actors;
    static DWORD boot=0,generation=0;
    static volatile LONG shutdownRequested=0,entryCount=0;
    struct Guard {Guard(){mutex.LockOn();}~Guard(){mutex.LockOff();}};
    inline bool Due(DWORD now,DWORD deadline){return !deadline || static_cast<LONG>(now-deadline)>=0;}
    inline Entry* Find(CFieldServer* server,DWORD user)
    {Servers::iterator owner=servers.find(server);if(owner==servers.end())return 0;
     Entries::iterator found=owner->second.find(user);return found==owner->second.end()?0:found->second;}
    inline Entry* FindActor(const GLChar& actor)
    {
        Actors::iterator found=actors.find(&actor);if(found==actors.end())return 0;
        Entry* entry=found->second;
        return entry && entry->actor==&actor && !entry->actorGone &&
            const_cast<GLChar&>(actor).GetUserID()==entry->control.user && actor.GetCharID()==entry->control.character &&
            actor.m_dwGaeaID==entry->control.fieldActor ? entry : 0;
    }
    inline GLChar* CurrentActor(Entry& entry)
    {
        GLGaeaServer& world=GLGaeaServer::GetInstance();
        GLChar* actor=world.GetCharID(entry.control.character);
        return actor && actor==entry.actor && actor==world.GetChar(entry.control.fieldActor) &&
            actor->GetUserID()==entry.control.user && actor->m_dwClientID==entry.control.fieldAgent &&
            !actor->IsServerAI() && !actor->IsRanLifePersistent() ? actor : 0;
    }
    inline bool CurrentEndpoint(Entry& entry,const Transport::EndpointKey& key)
    {
        Transport::EndpointKey current;
        return Transport::SharedAdapter().CaptureEndpoint(entry.manager,key.slot,current) && current.Same(key);
    }
    inline bool Freeze(Entry& entry,const Transport::EndpointKey& key,bool& frozen)
    {
        if(frozen)return true;
        if(!CurrentEndpoint(entry,key))return false;
        Transport::Snapshot snapshot;
        if(Transport::SharedAdapter().ReadSnapshot(key,snapshot) && snapshot.sealed && snapshot.frozen)
        {frozen=true;return true;}
        frozen=Transport::SharedAdapter().FreezeRetained(key);return frozen;
    }
    inline void MarkStop(Entry& entry,StopReason reason)
    {
        if(entry.stopRequested)return;
        entry.stopRequested=true;entry.stopReason=reason;entry.sendAfter=0;
        const char* names[]={"none","requested","reconnect","shutdown","dead","map-changed",
            "rules","budget","owner-lost","storage","sequence","writers"};
        const char* label=(unsigned)reason<sizeof(names)/sizeof(names[0])?names[reason]:"unknown";
        GLChar* actor=CurrentActor(entry);
        const SMAPNODE* node=actor?GLGaeaServer::GetInstance().FindMapNode(actor->m_sMapID):0;
        CDebugSet::ToFileWithTime("OfflinePlayer-Field.log",
            "STOP user=%u char=%u mode=%u phase=%u reason=%s map=%u currentMap=%u mapFound=%u botEnabled=%u instant=%u peace=%u pkZone=%u pkMap=%u freePK=%u",
            entry.control.user,entry.control.character,entry.control.mode,(unsigned)entry.phase,label,
            entry.control.map,actor?actor->m_sMapID.dwID:0,node!=0,node?node->bBotCardEnable:0,
            node?node->bInstantMap:0,node?node->bPeaceZone:0,node?node->bPKZone:0,
            node?node->bPKMap:0,node?node->bFreePK:0);
        CConsoleMessage::GetInstance()->Write("OfflinePlayer Field stopped: user=%u char=%u reason=%s log=%sOfflinePlayer-Field.log",
            entry.control.user,entry.control.character,label,CDebugSet::GetPath());
    }
    inline void Notify(CFieldServer& server,DWORD client,const char* text)
    {
        NET_CHAT_FB feedback;feedback.emType=CHAT_TYPE_PRIVATE;
        StringCchCopy(feedback.szName,CHR_ID_LENGTH+1,"Offline");
        StringCchCopy(feedback.szChatMsg,CHAT_MSG_SIZE+1,text);
        server.SendClient(client,&feedback); // One physical recipient; never a broadcast.
    }
    inline bool BeginPetSave(Entry& entry,GLChar& actor)
    {
        if(entry.petSaveSequence>=0xfffffffeUL || !entry.petSnapshot.Capture(actor))return false;
        if(entry.petSaveSequence && (actor.m_dwPetGUID!=entry.petGUID ||
            (entry.petID && entry.petSnapshot.pet!=entry.petID)))return false;
        entry.petGUID=actor.m_dwPetGUID;entry.petID=entry.petSnapshot.pet;
        ++entry.petSaveSequence;entry.petSaveAck=0;entry.petSaveAfter=0;
        entry.petSaveInFlight=false;entry.petSaveSucceeded=false;
        return true;
    }
    inline bool PetSaved(Entry& entry,DWORD now)
    {
        if(!entry.petSnapshot.pet)return true;
        if(entry.petSaveAck==entry.petSaveSequence && entry.petSaveSucceeded)return true;
        // Replaying the same detached values is idempotent. A missing/failed
        // callback may retry, but can never release the account as a success.
        if(Due(now,entry.petSaveAfter))
        {
            entry.petSaveInFlight=OfflinePetSaveDetail::Queue(entry.server,entry.control,
                entry.petSnapshot,entry.petSaveSequence);
            entry.petSaveAfter=now+5000;
        }
        return false;
    }
    inline bool SendControl(Entry& entry,DWORD action,DWORD now)
    {
        if(!Due(now,entry.sendAfter))return false;
        Control response=entry.control;response.action=action;response.nmg.nType=NET_MSG_OFFLINE_PLAYER_F2A;
        const bool result=entry.server->SendAgent(&response)==NET_OK;
        entry.sendAfter=now+1000;return result;
    }
    inline void StartBarrier(Entry& entry,BarrierKind kind)
    {
        if(entry.barrierSequence>=0xfffffffeUL){entry.phase=FIELD_FROZEN;return;}
        ++entry.barrierSequence;entry.barrierKind=kind;entry.barrierAck=0;entry.barrierAfter=0;
    }
    inline bool Barrier(Entry& entry,BarrierKind kind,DWORD now)
    {
        if(entry.barrierKind!=kind)StartBarrier(entry,kind);
        if(entry.phase==FIELD_FROZEN)return false;
        if(entry.barrierAck==entry.barrierSequence)return true;
        if(Due(now,entry.barrierAfter))
        {entry.server->QueueOfflineBarrier(entry.control,entry.barrierSequence);entry.barrierAfter=now+5000;}
        return false;
    }
    inline SavePermit Permit(Entry& entry,bool drained)
    {
        SavePermit result;result.ownerCurrent=(CurrentActor(entry)!=0 || entry.actorGone) &&
            CurrentEndpoint(entry,entry.client) && CurrentEndpoint(entry,entry.pipe);
        result.agentReserved=entry.journal;result.fieldReserved=true;
        result.controllersStopped=entry.controllersStopped || entry.phase==FIELD_PREPARING || entry.phase==FIELD_CHECKPOINT;
        result.storageHealthy=GLGaeaServer::GetInstance().GetDBMan()!=0;
        result.otherWritesDrained=drained && entry.barrierKind!=NO_BARRIER && entry.barrierAck==entry.barrierSequence;
        return result;
    }
    inline bool BeginPolicy(Entry& entry)
    {
        Features features;features.bot=features.afk=true;
        Admission facts;facts.optedIn=true;facts.human=true;facts.authenticatedOwner=entry.journal;
        facts.exclusiveAccount=entry.journal;facts.serverHealthy=true;facts.alive=true;
        facts.allowedStableMap=true;facts.interactionIdle=true;facts.canonicalRulesPassed=true;
        facts.budgetAvailable=true;facts.serverControllerReady=true;
        // Called ONLY after the actual protected canonical Prepare succeeded.
        return entry.session.Begin(entry.control.mode==WIRE_BOT?MODE_BOT:MODE_AFK,
            features,entry.binding,facts)==ADMIT;
    }
    inline void Forget(Entry* entry)
    {
        if(!entry)return;
        Actors::iterator actor=actors.find(entry->actor);
        if(actor!=actors.end() && actor->second==entry)actors.erase(actor);
        Servers::iterator server=servers.find(entry->server);
        if(server!=servers.end())server->second.erase(entry->control.user);
        delete entry;InterlockedDecrement(&entryCount);
    }
}

namespace OfflinePlayer
{
    bool ManagedHuman(const GLChar& actor)
    {OfflineFieldDetail::Guard lock;return OfflineFieldDetail::FindActor(actor)!=0;}
    bool HumanCheckpointFrozen(const GLChar& actor)
    {
        using namespace OfflineFieldDetail;Guard lock;Entry* entry=FindActor(actor);
        return entry && entry->checkpointPaused && !entry->stopRequested &&
            entry->phase!=FIELD_RUNNING && !Due(GetTickCount(),entry->handoffDeadline);
    }
    void HumanPlayerAttack(GLChar& actor)
    {
        using namespace OfflineFieldDetail;Guard lock;Entry* entry=FindActor(actor);
        if(!entry || !entry->checkpointPaused || entry->stopRequested || entry->phase==FIELD_RUNNING)return;
        // PK and player-owned summons retain their real impact. The existing
        // stop/final-save fence runs next; this checkpoint may never arm again.
        CDebugSet::ToFileWithTime("OfflinePlayer-Field.log","HANDOFF_INTERRUPTED_PVP user=%u char=%u",entry->control.user,entry->control.character);
        MarkStop(*entry,STOP_REQUESTED);
    }
    bool AllowHumanBotClock(const GLChar& actor)
    {
        OfflineFieldDetail::Guard lock;OfflineFieldDetail::Entry* entry=OfflineFieldDetail::FindActor(actor);
        return !entry || (entry->phase==OfflineFieldDetail::FIELD_RUNNING && entry->control.mode==WIRE_BOT && !entry->stopRequested);
    }
    bool HumanF6PotionOwner(const GLChar& actor)
    {
        using namespace OfflineFieldDetail;Guard lock;Entry* entry=FindActor(actor);
        return entry && entry->phase==FIELD_RUNNING && entry->control.mode==WIRE_BOT && !entry->stopRequested;
    }
    bool HumanPotionTraceDue(GLChar& actor,DWORD now)
    {
        using namespace OfflineFieldDetail;Guard lock;Entry* entry=FindActor(actor);
        if(!entry || entry->phase!=FIELD_RUNNING || entry->control.mode!=WIRE_BOT ||
            entry->stopRequested || !Due(now,entry->potionLogAfter))return false;
        entry->potionLogAfter=now+5000;return true;
    }
    bool BeforeHumanPetFrame(GLPetField& pet,DWORD now)
    {
        using namespace OfflineFieldDetail;Guard lock;
        if(!pet.m_pOwner)return false;
        Entry* entry=FindActor(*pet.m_pOwner);if(!entry)return false;
        if(entry->phase==FIELD_WAIT_AGENT && !entry->admitted && !entry->stopRequested)return false;
        if(entry->phase!=FIELD_RUNNING || entry->stopRequested)return true;
        GLChar& actor=*pet.m_pOwner;
        if(pet.m_dwGUID!=entry->petGUID || pet.GetPetID()!=entry->petID ||
            actor.m_dwPetGUID!=entry->petGUID || pet.m_dwOwner!=entry->control.fieldActor ||
            pet.m_dwOwnerCharID!=entry->control.character || pet.m_pLandMan!=actor.m_pLandMan ||
            pet.m_sMapID.dwID!=actor.m_sMapID.dwID)
        {MarkStop(*entry,STOP_OWNER_LOST);return true;}
        if(entry->control.mode==WIRE_BOT && (entry->config.flags&REQUEST_PET_FOOD) &&
            PetFeedRules::ShouldFeed(pet.m_nFull) && Due(now,entry->petFeedAfter))
        {
            const PetFeedResult fed=FeedHumanPet(actor,pet,entry->config.petFoodItem);
            entry->petFeedAfter=now+(fed==PET_FEED_COOLDOWN?500:fed==PET_FEED_OK?2000:5000);
            if(fed==PET_FEED_FAILED){MarkStop(*entry,STOP_STORAGE);return true;}
            if(fed==PET_FEED_NO_FOOD)
                CDebugSet::ToFileWithTime("OfflinePlayer-Field.log","PET_FEED_NO_FOOD user=%u char=%u pet=%u food=%u full=%d",
                    entry->control.user,entry->control.character,entry->petID,entry->config.petFoodItem,pet.m_nFull);
        }
        return false;
    }
    bool AllowHumanAfkClock(const GLChar& actor)
    {
        OfflineFieldDetail::Guard lock;OfflineFieldDetail::Entry* entry=OfflineFieldDetail::FindActor(actor);
        return !entry || (entry->phase==OfflineFieldDetail::FIELD_RUNNING && entry->control.mode==WIRE_AFK && !entry->stopRequested &&
            (entry->afk.phase==AFK_RUNNING || entry->afk.phase==AFK_DUE));
    }
    bool BeforeHumanFrame(GLChar& actor,DWORD now)
    {
        using namespace OfflineFieldDetail;Guard lock;Entry* entry=FindActor(actor);
        if(!entry)return false;
        // Reservation has no snapshot yet: keep ordinary defense and potions.
        if(entry->phase==FIELD_WAIT_AGENT && !entry->admitted && !entry->stopRequested)return false;
        if(entry->phase!=FIELD_RUNNING || entry->stopRequested)return true;
        if(entry->control.mode==WIRE_BOT)
        {if(!actor.FrameMoveOfflineBot(entry->combat,entry->config,now)){MarkStop(*entry,STOP_RULES);return true;}}
        else
        {
            const AfkPhase result=actor.FrameMoveOfflineAfk(entry->afk,entry->afkOwner,now);
            if(result==AFK_STOPPED || result==AFK_FROZEN){MarkStop(*entry,STOP_RULES);return true;}
        }
        return false;
    }
    bool HumanAfkDue(GLChar& actor,DWORD now)
    {
        using namespace OfflineFieldDetail;Guard lock;Entry* entry=FindActor(actor);
        if(!entry)return false;
        if(entry->phase==FIELD_RUNNING && !entry->stopRequested && entry->control.mode==WIRE_AFK)
        {
            const AfkPhase result=actor.RunOfflineAfkRound(entry->afk,entry->afkOwner,entry->afk.round,now);
            if(result==AFK_STOPPED || result==AFK_FROZEN)MarkStop(*entry,STOP_RULES);
        }
        return true; // Managed actors never fall through to unreported IsAFK().
    }
    bool HumanDebitUsage(GLChar& actor,DWORD seconds,int& remaining)
    {
        using namespace OfflineFieldDetail;Guard lock;Entry* entry=FindActor(actor);
        if(!entry)return false;
        remaining=-1;const DWORD now=GetTickCount();
        if(entry->debitInsufficient)return true;
        if(entry->debitPending && entry->debitSeconds!=seconds)
        {entry->phase=FIELD_FROZEN;MarkStop(*entry,STOP_STORAGE);return true;}
        if(!Due(now,entry->debitAfter))return true;
        if(!entry->debitPending)
        {
            if(FAILED(CoCreateGuid(&entry->debitReceipt)) || !AccountStoreGuidValid(entry->debitReceipt))
            {MarkStop(*entry,STOP_STORAGE);entry->debitAfter=now+5000;return true;}
            entry->debitSeconds=seconds;entry->debitPending=true;
        }
        const int result=COdbcManager::GetInstance()->DebitOfflineBotTime(entry->control.user,
            entry->debitSeconds,BOT_DAILY_FREE_SECONDS,entry->debitReceipt);
        if(result>=0)
        {entry->debitPending=false;entry->debitSeconds=0;entry->debitAfter=0;remaining=result;return true;}
        if(result==-2)entry->debitInsufficient=true;
        MarkStop(*entry,STOP_STORAGE);entry->debitAfter=now+5000;return true;
    }
}

bool CFieldServer::ProcessOfflinePlayer(MSG_LIST* message)
{
    using namespace OfflinePlayer;using namespace OfflineFieldDetail;
    if(!message)return false;
    NET_MSG_GENERIC* generic=reinterpret_cast<NET_MSG_GENERIC*>(message->Buffer);
    Guard lock;const DWORD now=GetTickCount();
    if(generic->nType==OfflinePetSaveDetail::NET_MSG_OFFLINE_PET_SAVE_LOCAL)
    {
        if(!message->bLocalOrigin || message->dwClient!=0 ||
            generic->dwSize!=sizeof(OfflinePetSaveDetail::Result))return true;
        const OfflinePetSaveDetail::Result& result=*reinterpret_cast<const OfflinePetSaveDetail::Result*>(generic);
        Entry* entry=Find(this,result.owner.user);
        if(!entry || !entry->control.SameOwner(result.owner) || !result.sequence ||
            result.sequence!=entry->petSaveSequence || entry->petSaveSucceeded)return true;
        entry->petSaveAck=result.sequence;entry->petSaveSucceeded=result.success;entry->petSaveInFlight=false;
        CDebugSet::ToFileWithTime("OfflinePlayer-Field.log","PET_SAVE user=%u char=%u pet=%u seq=%u success=%u",
            entry->control.user,entry->control.character,entry->petSnapshot.pet,result.sequence,result.success);
        return true;
    }
    if(generic->nType==NET_MSG_FIELDSVR_CHARCHK)
    {
        // A join probe is not an authenticated offline-stop request. The
        // legacy handler may force-save/drop a same-name/Gaea actor, so a
        // managed account must remain busy until the fenced release finishes.
        // Unmanaged/invalid probes retain the existing P1 validation path.
        if(message->bLocalOrigin || !m_pClientManager || message->dwClient!=m_dwAgentSlot ||
            !m_pClientManager->IsOnline(m_dwAgentSlot) || !m_pClientManager->IsAgentSlot(m_dwAgentSlot) ||
            generic->dwSize!=sizeof(GLMSG::SNETPC_FIELDSVR_CHARCHK))return false;
        const GLMSG::SNETPC_FIELDSVR_CHARCHK& request=*reinterpret_cast<const GLMSG::SNETPC_FIELDSVR_CHARCHK*>(generic);
        if(!request.qwProbeToken || !request.dwUserID || !request.dwCharID ||
            request.dwGaeaID>=GLGaeaServer::GetInstance().GetMaxClient() ||
            !memchr(request.szName,0,sizeof(request.szName)) || !Find(this,request.dwUserID))return false;
        GLMSG::SNETPC_FIELDSVR_CHARCHK_FB response;response.bExist=true;
        response.nChannel=GetServerChannel();response.dwFIELDID=m_dwFieldServerID;
        response.dwGaeaID=request.dwGaeaID;response.dwUserID=request.dwUserID;response.dwCharID=request.dwCharID;
        response.dwClientID=request.dwClientID;response.qwProbeToken=request.qwProbeToken;
        StringCchCopy(response.szName,CHR_ID_LENGTH+1,request.szName);
        SendAgent(&response);return true;
    }
    if(generic->nType==NET_MSG_OFFLINE_PLAYER_REQUEST)
    {
        if(message->bLocalOrigin || generic->dwSize!=sizeof(Request) || !m_pClientManager)return true;
        const Request& request=*reinterpret_cast<const Request*>(generic);
        const DWORD physical=message->dwClient,maximum=static_cast<DWORD>(m_pClientManager->GetMaxClient());
        if(!request.Valid() || physical<NET_RESERVED_SLOT || physical>=maximum ||
            !m_pClientManager->IsClientSlot(physical) || !m_pClientManager->IsOnline(physical) ||
            !m_pClientManager->IsOnline(m_dwAgentSlot) || GetReservationServerStop() ||
            InterlockedCompareExchange(&shutdownRequested,0,0))return true;
        const DWORD pipe=m_pClientManager->GetSlotFieldAgent(physical);
        if(pipe<NET_RESERVED_SLOT || pipe>=maximum || pipe==physical || pipe==m_dwAgentSlot ||
            !m_pClientManager->IsAgentSlot(pipe) || !m_pClientManager->IsOnline(pipe) ||
            m_pClientManager->GetSlotFieldClient(pipe)!=physical)return true;
        GLGaeaServer& world=GLGaeaServer::GetInstance();
        const DWORD gaea=m_pClientManager->GetGaeaID(pipe);GLChar* actor=world.GetChar(gaea);
        if(!actor || actor->IsServerAI() || actor->IsRanLifePersistent() || actor->m_dwClientID!=pipe ||
            actor->GetUserID()!=static_cast<DWORD>(m_pClientManager->GetUserNum(pipe)) ||
            actor->m_dwGaeaID!=m_pClientManager->GetGaeaID(physical) ||
            world.GetCharID(actor->m_dwCharID)!=actor || !actor->IsSTATE(EM_GETVA_AFTER) ||
            !actor->IsValidBody() || !actor->GetNowHP() || world.FindSaveDBUserID(actor->GetUserID()) ||
            !world.GetDBMan())return true;
        if(Find(this,actor->GetUserID()))return true;
        if(servers[this].size()>=maximum || generation>=0xfffffffeUL)return true;
        Entry* entry=new Entry;entry->server=this;entry->manager=m_pClientManager;entry->actor=actor;
        entry->handoffDeadline=now+10000;
        if(!Transport::SharedAdapter().CaptureEndpoint(m_pClientManager,physical,entry->client) ||
            !Transport::SharedAdapter().CaptureEndpoint(m_pClientManager,pipe,entry->pipe) ||
            FAILED(CoCreateGuid(&entry->control.token)) || !AccountStoreGuidValid(entry->control.token))
        {delete entry;return true;}
        if(!boot){boot=entry->control.token.Data1;if(!boot)boot=1;}
        Control& owner=entry->control;owner.mode=request.mode;owner.user=actor->GetUserID();owner.character=actor->m_dwCharID;
        owner.field=m_dwFieldServerID;owner.channel=static_cast<DWORD>(GetServerChannel());owner.fieldAgent=pipe;
        owner.fieldActor=actor->m_dwGaeaID;owner.map=actor->m_sMapID.dwID;owner.boot=boot;owner.generation=++generation;
        entry->binding.user=owner.user;entry->binding.character=owner.character;entry->binding.field=owner.field;
        entry->binding.channel=owner.channel;entry->binding.actor=owner.fieldActor;entry->binding.boot=owner.boot;
        entry->binding.generation=owner.generation;
        entry->config.barMask=request.barMask;entry->config.radius=request.radius;
        entry->config.boxMask=request.boxMask;entry->config.flags=request.flags;
        entry->config.buffItem=request.buffItem;entry->config.petFoodItem=request.petFoodItem;
        entry->afkOwner.actor=actor;entry->afkOwner.user=owner.user;entry->afkOwner.character=owner.character;
        entry->afkOwner.gaea=owner.fieldActor;entry->afkOwner.map=owner.map;entry->afkOwner.boot=owner.boot;
        entry->afkOwner.generation=owner.generation;entry->afk.owner=entry->afkOwner;entry->afk.zone=actor->m_dwAFKValue;
        // Reserve BEFORE Prepare/Flush so every ambiguous Bot debit has a stable receipt.
        try
        {
            if(!servers[this].insert(std::make_pair(owner.user,entry)).second){delete entry;return true;}
            if(!actors.insert(std::make_pair(actor,entry)).second)
            {servers[this].erase(owner.user);delete entry;return true;}
        }
        catch(...)
        {servers[this].erase(owner.user);Actors::iterator partial=actors.find(actor);
         if(partial!=actors.end() && partial->second==entry)actors.erase(partial);delete entry;return true;}
        InterlockedIncrement(&entryCount);
        CConsoleMessage::GetInstance()->Write("OfflinePlayer Field reserved: user=%u char=%u mode=%u",owner.user,owner.character,owner.mode);
        Notify(*this,physical,"Offline request received; waiting for durable server reservation.");
        SendControl(*entry,CONTROL_PREPARE,now);
        return true;
    }
    if(generic->nType==NET_MSG_OFFLINE_PLAYER_BARRIER_LOCAL)
    {
        if(!message->bLocalOrigin || message->dwClient!=0 || generic->dwSize!=sizeof(BarrierResult))return true;
        const BarrierResult& result=*reinterpret_cast<const BarrierResult*>(generic);Entry* entry=Find(this,result.user);
        if(entry && result.character==entry->control.character && result.boot==entry->control.boot &&
            result.generation==entry->control.generation && memcmp(&result.token,&entry->control.token,sizeof(GUID))==0 &&
            result.sequence && result.sequence==entry->barrierSequence)entry->barrierAck=result.sequence;
        return true;
    }
    if(generic->nType==NET_MSG_OFFLINE_PLAYER_A2F)
    {
        if(message->bLocalOrigin || generic->dwSize!=sizeof(Control) || !m_pClientManager ||
            message->dwClient!=m_dwAgentSlot || !m_pClientManager->IsOnline(m_dwAgentSlot) ||
            !m_pClientManager->IsAgentSlot(m_dwAgentSlot))return true;
        const Control& control=*reinterpret_cast<const Control*>(generic);
        if(control.version!=WIRE_VERSION || control.field!=m_dwFieldServerID ||
            control.channel!=static_cast<DWORD>(GetServerChannel()))return true;
        Entry* entry=Find(this,control.user);
        if(!entry)
        {
            if(control.action==CONTROL_RELEASE &&
                COdbcManager::GetInstance()->OfflineSessionStatusToken(control.user,control.token)==0)
            {Control done=control;done.nmg.nType=NET_MSG_OFFLINE_PLAYER_F2A;done.action=CONTROL_RELEASED;SendAgent(&done);}
            return true;
        }
        if(!entry->control.SameOwner(control))return true;
        if(control.action==CONTROL_PREPARED)
        {
            if(!entry->journal)CConsoleMessage::GetInstance()->Write("OfflinePlayer Field preparing: user=%u char=%u",control.user,control.character);
            entry->journal=true;entry->sendAfter=0;
        }
        else if(control.action==CONTROL_STOP)
        {entry->journal=true;entry->agentStop=true;MarkStop(*entry,STOP_RECONNECT);}
        else if(control.action==CONTROL_DETACHED && entry->phase==FIELD_WAIT_ARM)
        {entry->agentDetached=true;entry->sendAfter=0;}
        else if(control.action==CONTROL_RELEASE && entry->journalSaved && entry->finalCommitted && entry->actorGone)
        {entry->releaseRequested=true;entry->sendAfter=0;}
        else if(control.action==CONTROL_REJECTED && !entry->journal && !entry->admitted &&
            !entry->clientFrozen && !entry->pipeFrozen)
        {
            // Known Begin=0 is not an ambiguous claim. An EOF held while the
            // answer was pending must now run ordinary close, after removing
            // our guard, and only for that same physical transport epoch.
            const bool close=entry->stopRequested;
            CClientField* manager=entry->manager;const Transport::EndpointKey oldClient=entry->client;
            CConsoleMessage::GetInstance()->Write("OfflinePlayer Field denied: user=%u char=%u stage=reservation",control.user,control.character);
            if(!close && CurrentEndpoint(*entry,oldClient))Notify(*this,oldClient.slot,"Offline request denied; your online session is unchanged.");
            Forget(entry);Transport::EndpointKey current;
            if(close && Transport::SharedAdapter().CaptureEndpoint(manager,oldClient.slot,current) &&
                current.Same(oldClient))CloseClient(oldClient.slot);
        }
        return true;
    }
    if(generic->nType==NET_MSG_OFFLINE_PLAYER_F2A || generic->nType==NET_MSG_OFFLINE_PLAYER_AUTH_LOCAL)return true;
    // Trusted local DB callbacks must settle before FIFO barriers/snapshots.
    if(message->bLocalOrigin)return false;
    Servers::iterator directory=servers.find(this);
    if(directory!=servers.end())for(Entries::iterator item=directory->second.begin();item!=directory->second.end();++item)
    {
        Entry& entry=*item->second;
        if((!entry.clientReleased && message->dwClient==entry.client.slot && CurrentEndpoint(entry,entry.client)) ||
            (!entry.pipeReleased && message->dwClient==entry.pipe.slot && CurrentEndpoint(entry,entry.pipe)))return true;
    }
    return false;
}

void CFieldServer::OfflinePlayerFrame()
{
    using namespace OfflinePlayer;using namespace OfflineFieldDetail;Guard lock;
    Servers::iterator directory=servers.find(this);if(directory==servers.end())return;
    GLGaeaServer& world=GLGaeaServer::GetInstance();const DWORD now=GetTickCount();
    for(Entries::iterator item=directory->second.begin();item!=directory->second.end();)
    {
        Entry* entry=(item++)->second;Entry& current=*entry;
        if(current.phase==FIELD_FROZEN)continue;
        GLChar* actor=current.finalIssued ? 0 : CurrentActor(current);
        if(!current.finalIssued && !actor){current.phase=FIELD_FROZEN;continue;}
        if(actor && (!actor->IsValidBody() || !actor->GetNowHP()))MarkStop(current,STOP_DEAD);
        if(actor && actor->m_sMapID.dwID!=current.control.map)MarkStop(current,STOP_MAP_CHANGED);
        if(!current.stopRequested && current.phase<=FIELD_WAIT_ARM && Due(now,current.handoffDeadline))
        {
            CDebugSet::ToFileWithTime("OfflinePlayer-Field.log","HANDOFF_TIMEOUT user=%u char=%u phase=%u",current.control.user,current.control.character,(unsigned)current.phase);
            MarkStop(current,STOP_STORAGE);
        }
        if(GetReservationServerStop() || InterlockedCompareExchange(&shutdownRequested,0,0))MarkStop(current,STOP_SHUTDOWN);
        if(!current.journal){SendControl(current,CONTROL_PREPARE,now);continue;}
        if(current.stopRequested)
        {
            if(!current.agentStop)SendControl(current,CONTROL_STOP,now);
            if(!current.controllersStopped && !current.finalIssued && Due(now,current.stopAfter))
            {
                current.controllersStopped=actor && actor->StopOfflineHuman(current.control.mode,current.combat,current.afk,current.afkOwner)!=FALSE;
                current.stopAfter=now+5000;
            }
            if(!current.agentStop || !current.controllersStopped || current.debitPending)continue;
            if(!current.admitted)
            {if(!current.session.BeginCancellation(current.binding,current.stopReason)){current.phase=FIELD_FROZEN;continue;}current.admitted=true;}
            else if(current.session.GetState()!=OfflinePlayer::STOPPING)
                current.session.RequestStop(current.binding,current.stopReason);
            if(!current.finalIssued)
            {
                current.phase=FIELD_STOPPING;
                if(!current.petFinalCaptured)
                {
                    if(!actor || !BeginPetSave(current,*actor)){current.phase=FIELD_FROZEN;continue;}
                    current.petFinalCaptured=true;
                }
                if(!Barrier(current,STOP_DRAIN,now))continue;
                if(world.FindSaveDBUserID(current.control.user))
                {if(Due(now,current.retrySaveAfter)){QueueOfflineSaveRetry(current.control.user);current.retrySaveAfter=now+5000;}continue;}
                SavePermit permit=Permit(current,true);
                if(!current.session.IssueSave(current.binding,permit,current.finalReceipt) ||
                    !world.ReserveDropOutPC(current.control.fieldActor))
                {current.phase=FIELD_FROZEN;continue;}
                current.finalIssued=true;current.phase=FIELD_SAVING;current.barrierKind=NO_BARRIER;
                continue;
            }
        }
        if(current.finalIssued)
        {
            if(!current.actorGone)
            {
                GLChar* byCharacter=world.GetCharID(current.control.character);
                GLChar* byGaea=world.GetChar(current.control.fieldActor);
                const bool oldCharacter=byCharacter && byCharacter==current.actor &&
                    byCharacter->GetUserID()==current.control.user && byCharacter->GetCharID()==current.control.character;
                const bool oldGaea=byGaea && byGaea==current.actor &&
                    byGaea->GetUserID()==current.control.user && byGaea->GetCharID()==current.control.character;
                if(oldCharacter || oldGaea)continue; // Pool IDs may already belong to another actor.
                Actors::iterator old=actors.find(current.actor);if(old!=actors.end() && old->second==entry)actors.erase(old);
                current.actor=0;current.actorGone=true;
            }
            // Legacy dropout pet writes are queued before actorGone. The
            // final detached save follows them and must acknowledge success.
            if(!PetSaved(current,now))continue;
            if(world.FindSaveDBUserID(current.control.user))
            {if(Due(now,current.retrySaveAfter)){QueueOfflineSaveRetry(current.control.user);current.retrySaveAfter=now+5000;}continue;}
            if(!Barrier(current,FINAL_DRAIN,now))continue;
            if(!current.finalCommitted)
            {
                SavePermit permit=Permit(current,true);
                if(!current.session.ConfirmFinalSave(current.finalReceipt,true,permit)){current.phase=FIELD_FROZEN;continue;}
                current.finalCommitted=true;
            }
            if((!current.clientReleased && (!Freeze(current,current.client,current.clientFrozen) ||
                !Transport::SharedAdapter().CanRelease(current.client))) ||
               (!current.pipeReleased && (!Freeze(current,current.pipe,current.pipeFrozen) ||
                !Transport::SharedAdapter().CanRelease(current.pipe))))continue;
            if(!current.journalSaved)
            {
                if(!Due(now,current.debitAfter))continue;
                const int saved=COdbcManager::GetInstance()->AdvanceOfflineSession(current.control.user,current.control.token,4);
                if(saved!=1){current.debitAfter=now+5000;continue;}
                current.journalSaved=true;current.phase=FIELD_WAIT_RELEASE;current.sendAfter=0;
                CConsoleMessage::GetInstance()->Write("OfflinePlayer Field final committed: user=%u char=%u journal=4",current.control.user,current.control.character);
            }
            if(!current.releaseRequested){SendControl(current,CONTROL_SAVED,now);continue;}
            if(!current.session.MayLoadReplacement() &&
                !current.session.ConfirmRemoved(current.finalReceipt,true,true)){current.phase=FIELD_FROZEN;continue;}
            if(!current.clientReleased)
            {Transport::SharedAdapter().FinalSaveAcknowledged(current.client);current.clientReleased=Transport::SharedAdapter().ReleaseRetained(current.client);}
            if(!current.pipeReleased)
            {Transport::SharedAdapter().FinalSaveAcknowledged(current.pipe);current.pipeReleased=Transport::SharedAdapter().ReleaseRetained(current.pipe);}
            if(current.clientReleased && current.pipeReleased && SendControl(current,CONTROL_RELEASED,now))Forget(entry);
            continue;
        }
        if(current.stopRequested)continue;
        if(current.phase==FIELD_WAIT_AGENT)
        {
            if(!actor->PrepareOfflineHuman(current.control.mode,current.combat,current.afk,current.afkOwner,now) ||
                !BeginPolicy(current))
            {
                CConsoleMessage::GetInstance()->Write("OfflinePlayer Field denied: user=%u char=%u stage=canonical-prepare",current.control.user,current.control.character);
                if(!current.clientFrozen && CurrentEndpoint(current,current.client))
                    Notify(*this,current.client.slot,"Offline preparation failed; the server is safely saving and closing this session.");
                MarkStop(current,STOP_RULES);continue;
            }
            current.admitted=true;current.phase=FIELD_PREPARING;current.barrierKind=NO_BARRIER;
            current.checkpointPaused=true;
            if(!BeginPetSave(current,*actor)){MarkStop(current,STOP_STORAGE);continue;}
            CDebugSet::ToFileWithTime("OfflinePlayer-Field.log","HANDOFF_PAUSED user=%u char=%u hp=%u",current.control.user,current.control.character,actor->GetNowHP());
        }
        if(current.phase==FIELD_PREPARING)
        {
            if(!PetSaved(current,now))continue;
            if(!Barrier(current,INITIAL_DRAIN,now))continue;
            if(world.FindSaveDBUserID(current.control.user))
            {if(Due(now,current.retrySaveAfter)){QueueOfflineSaveRetry(current.control.user);current.retrySaveAfter=now+5000;}continue;}
            SavePermit permit=Permit(current,true);
            if(!current.session.IssueSave(current.binding,permit,current.checkpointReceipt) ||
                !world.SaveCharDB(current.control.fieldActor)){current.phase=FIELD_FROZEN;continue;}
            current.checkpointIssued=true;current.phase=FIELD_CHECKPOINT;current.barrierKind=NO_BARRIER;
        }
        if(current.phase==FIELD_CHECKPOINT)
        {
            if(!Barrier(current,CHECKPOINT_DRAIN,now))continue;
            if(world.FindSaveDBUserID(current.control.user))
            {if(Due(now,current.retrySaveAfter)){QueueOfflineSaveRetry(current.control.user);current.retrySaveAfter=now+5000;}continue;}
            Prepared prepared;prepared.checkpointCommitted=true;prepared.agentReserved=true;
            prepared.fieldReserved=true;prepared.onlineControllerStopped=true;
            if(!current.session.ConfirmPrepared(current.checkpointReceipt,prepared)){current.phase=FIELD_FROZEN;continue;}
            current.phase=FIELD_WAIT_ARM;current.sendAfter=0;
            CConsoleMessage::GetInstance()->Write("OfflinePlayer Field checkpoint committed: user=%u char=%u",current.control.user,current.control.character);
        }
        if(current.phase==FIELD_WAIT_ARM)
        {
            if(!current.agentDetached){SendControl(current,CONTROL_ARM,now);continue;}
            if(!Freeze(current,current.client,current.clientFrozen) || !Transport::SharedAdapter().CanRelease(current.client))continue;
            Detachment facts;facts.socketGone=true;facts.logoutNotQueued=true;facts.reservationsCurrent=true;facts.onlineControllerStopped=true;
            if(!current.session.ConfirmDetached(current.binding,facts)){current.phase=FIELD_FROZEN;continue;}
            current.phase=FIELD_RUNNING;current.checkpointPaused=false;current.sendAfter=0;SendControl(current,CONTROL_DETACHED,now);
            CDebugSet::ToFileWithTime("OfflinePlayer-Field.log","HANDOFF_RESUMED user=%u char=%u hp=%u",current.control.user,current.control.character,actor->GetNowHP());
            CConsoleMessage::GetInstance()->Write("OfflinePlayer Field running: user=%u char=%u mode=%u",current.control.user,current.control.character,current.control.mode);
        }
    }
}

bool CFieldServer::OfflinePlayerClose(DWORD slot)
{
    using namespace OfflineFieldDetail;Guard lock;Servers::iterator directory=servers.find(this);
    if(directory==servers.end())return false;
    for(Entries::iterator item=directory->second.begin();item!=directory->second.end();++item)
    {
        Entry& entry=*item->second;
        const bool client=slot==entry.client.slot && !entry.clientReleased && CurrentEndpoint(entry,entry.client);
        const bool pipe=slot==entry.pipe.slot && !entry.pipeReleased && CurrentEndpoint(entry,entry.pipe);
        if(!client && !pipe)continue;
        const bool expected=client && (entry.phase==FIELD_WAIT_ARM || entry.agentDetached || entry.clientFrozen);
        if(!expected || pipe)MarkStop(entry,OfflinePlayer::STOP_OWNER_LOST);
        // Before Agent confirms the durable claim, hold the legacy close but
        // do not retain/seal an endpoint: a definite rejection must be able to
        // resume its normal close path. Unknown SQL outcomes keep this guard.
        if(entry.journal)
        {
            if(client)Freeze(entry,entry.client,entry.clientFrozen);
            if(pipe)Freeze(entry,entry.pipe,entry.pipeFrozen);
        }
        return true; // Never run legacy drop/logout/reset for a retained owner.
    }
    return false;
}

void CFieldServer::OfflinePlayerShutdown()
{
    // UI and shutdown threads may call this. No maps, actors or controllers.
    InterlockedExchange(&OfflineFieldDetail::shutdownRequested,1);
}

bool CFieldServer::OfflinePlayerDrained()
{
    return InterlockedCompareExchange(&OfflineFieldDetail::entryCount,0,0)==0;
}

bool CFieldServer::OfflinePlayerResetForStart()
{
    if(!OfflinePlayerDrained())return false;
    InterlockedExchange(&OfflineFieldDetail::shutdownRequested,0);
    return true; // Process boot/generation sequences are deliberately not reset.
}
