#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <objbase.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <map>
#include <vector>
#include "OfflinePlayerAccountStore.h"
#include "OfflinePlayerMessages.h"
#include "OfflinePlayerPolicy.h"
#include "OfflinePlayerRuntime.h"
#include "OfflineBotCombat.h"
#include "OfflineAfkController.h"
#include "OfflinePlayerFieldTestConstants.h"
#include "OfflinePlayerFieldProbeTestMessages.h"
#define GLBOTSYSTEM_H_

static unsigned long checks=0;
static void Require(bool condition,const char* text)
{++checks;if(!condition){fprintf(stderr,"FAIL: %s\n",text);exit(1);}}

// Supply the legacy transport/message declarations before the actual messages.
// They are injected by the runner's /FI header to preserve actual wire types.
static DWORD tick=100;
static DWORD TestTick(){return tick;}
static DWORD guidSequence=1;
static bool failGuid=false;
static HRESULT TestCreateGuid(GUID* value)
{if(failGuid)return E_FAIL;ZeroMemory(value,sizeof(*value));value->Data1=++guidSequence;return S_OK;}
#define GetTickCount TestTick
#define CoCreateGuid TestCreateGuid

class CLock
{
    CRITICAL_SECTION section;
public:
    CLock(){InitializeCriticalSection(&section);}~CLock(){DeleteCriticalSection(&section);}
    void LockOn(){EnterCriticalSection(&section);}void LockOff(){LeaveCriticalSection(&section);}
};
class CConsoleMessage
{
public:
    static CConsoleMessage* GetInstance(){static CConsoleMessage console;return &console;}
    void Write(const char*,...){ }
};
class CDebugSet
{
public:
    static void ToFileWithTime(const char*,const char*,...){ }
    static const char* GetPath(){return "test/";}
};

namespace OfflinePlayer { namespace Transport {
    struct EndpointKey
    {
        const void* manager;DWORD slot;ULONGLONG epoch;
        EndpointKey():manager(0),slot(0),epoch(0){}
        bool Same(const EndpointKey& other)const
        {return manager==other.manager && slot==other.slot && epoch==other.epoch;}
    };
    struct Snapshot {bool frozen,sealed;Snapshot():frozen(false),sealed(false){}};
    struct Endpoint
    {
        EndpointKey key;bool present,frozen,sealed,drained,saveAck;int releaseFailures,freezeCount,releaseCount;
        Endpoint():present(false),frozen(false),sealed(false),drained(true),saveAck(false),
            releaseFailures(0),freezeCount(0),releaseCount(0){}
    };
    class Adapter
    {
        typedef std::pair<const void*,DWORD> Index;
        std::map<Index,Endpoint> endpoints;
    public:
        Endpoint& At(const void* manager,DWORD slot){return endpoints[Index(manager,slot)];}
        void Add(const void* manager,DWORD slot)
        {Endpoint& e=At(manager,slot);e=Endpoint();e.key.manager=manager;e.key.slot=slot;
         e.key.epoch=++guidSequence;e.present=true;}
        bool CaptureEndpoint(const void* manager,DWORD slot,EndpointKey& key)
        {Endpoint& e=At(manager,slot);if(!e.present)return false;key=e.key;return true;}
        Endpoint* Find(const EndpointKey& key)
        {Endpoint& e=At(key.manager,key.slot);return e.present && e.key.Same(key)?&e:0;}
        bool ReadSnapshot(const EndpointKey& key,Snapshot& snapshot)
        {Endpoint* e=Find(key);if(!e)return false;snapshot.frozen=e->frozen;snapshot.sealed=e->sealed;return true;}
        bool FreezeRetained(const EndpointKey& key)
        {Endpoint* e=Find(key);if(!e || e->sealed)return false;e->frozen=e->sealed=true;++e->freezeCount;return true;}
        bool CanRelease(const EndpointKey& key)
        {Endpoint* e=Find(key);return e && e->frozen && e->sealed && e->drained;}
        void FinalSaveAcknowledged(const EndpointKey& key)
        {Endpoint* e=Find(key);if(e)e->saveAck=true;}
        bool ReleaseRetained(const EndpointKey& key)
        {Endpoint* e=Find(key);if(!e || !CanRelease(key) || !e->saveAck)return false;
         if(e->releaseFailures){--e->releaseFailures;return false;}++e->releaseCount;e->present=false;return true;}
    };
    static Adapter adapter;
    Adapter& SharedAdapter(){return adapter;}
}}

enum {NET_RESERVED_SLOT=10,NET_OK=0,NET_ERROR=-1,EM_GETVA_AFTER=2};
static const DWORD GAEAID_NULL=0xffffffffUL;
struct MSG_LIST
{
    DWORD dwClient;bool bLocalOrigin;char Buffer[1024];
    MSG_LIST():dwClient(0),bLocalOrigin(false){ZeroMemory(Buffer,sizeof(Buffer));}
};
struct MapID {DWORD dwID;MapID():dwID(22){}};
struct SMAPNODE
{
    bool bBotCardEnable,bInstantMap,bPeaceZone,bPKZone,bPKMap,bFreePK;
    SMAPNODE():bBotCardEnable(true),bInstantMap(false),bPeaceZone(false),bPKZone(false),bPKMap(false),bFreePK(false){}
};
struct SNATIVEID
{
    DWORD dwID;
    explicit SNATIVEID(DWORD id=0) : dwID(id) {}
};
enum {ITEM_PET_FOOD=36,ITEM_DRUG_HP=1};
struct SINVENITEM
{
    WORD wPosX,wPosY;
    struct Custom {SNATIVEID sNativeID;WORD wTurnNum;} sItemCustom;
};
struct SITEM
{
    struct Basic {int emItemType;SNATIVEID sNativeID;} sBasicOp;
    struct Drug {int emDrug;WORD wCureVolume;BOOL bRatio,bInstance;} sDrugOp;
};
struct Inventory
{
    SINVENITEM item;bool present;
    Inventory():present(false){item.wPosX=3;item.wPosY=7;item.sItemCustom.wTurnNum=12;}
    SINVENITEM* FindItem(SNATIVEID id)
    {return present && item.sItemCustom.sNativeID.dwID==id.dwID?&item:0;}
};
struct GLItemMan
{
    SITEM* item;
    GLItemMan():item(0){}
    static GLItemMan& GetInstance(){static GLItemMan value;return value;}
    SITEM* GetItem(SNATIVEID id){return item && item->sBasicOp.sNativeID.dwID==id.dwID?item:0;}
};
class GLChar
{
public:
    DWORD m_dwClientID,m_dwCharID,m_dwGaeaID,m_dwAFKValue,user,hp,pendingSeconds;
    DWORD m_dwPetGUID;
    MapID m_sMapID;
    void* m_pLandMan;
    Inventory m_cInventory;
    bool ai,persistent,body,joined,prepareOK,stopOK,botOK,requireManagedPrepare;
    bool petConsumeOK;
    unsigned petConsumes;
    int prepares,stops,botFrames,afkFrames,afkRounds;
    OfflinePlayer::AfkPhase nextAfk;
    GLChar():m_dwClientID(11),m_dwCharID(456),m_dwGaeaID(7),m_dwAFKValue(9),user(123),hp(100),pendingSeconds(0),m_dwPetGUID(GAEAID_NULL),m_pLandMan(reinterpret_cast<void*>(1)),
        ai(false),persistent(false),body(true),joined(true),prepareOK(true),stopOK(true),botOK(true),
        requireManagedPrepare(true),petConsumeOK(true),petConsumes(0),prepares(0),stops(0),botFrames(0),afkFrames(0),afkRounds(0),nextAfk(OfflinePlayer::AFK_RUNNING){}
    DWORD GetUserID(){return user;}DWORD GetCharID()const{return m_dwCharID;}
    bool IsServerAI()const{return ai;}bool IsRanLifePersistent()const{return persistent;}
    bool IsSTATE(int)const{return joined;}bool IsValidBody()const{return body;}DWORD GetNowHP()const{return hp;}
    bool SIMPLE_CHECK_ITEM(SNATIVEID){return true;}
    bool IsCoolTime(SNATIVEID){return false;}
    bool DoDrugInvenItem(WORD x,WORD y)
    {++petConsumes;if(!petConsumeOK || !m_cInventory.present || x!=m_cInventory.item.wPosX ||
        y!=m_cInventory.item.wPosY || !m_cInventory.item.sItemCustom.wTurnNum)return false;
     --m_cInventory.item.sItemCustom.wTurnNum;
     if(!m_cInventory.item.sItemCustom.wTurnNum)m_cInventory.present=false;return true;}
    BOOL Flush()
    {if(!pendingSeconds)return TRUE;int remaining=-1;
     if(!OfflinePlayer::HumanDebitUsage(*this,pendingSeconds,remaining) || remaining<0)return FALSE;
     pendingSeconds=0;return TRUE;}
    BOOL PrepareOfflineHuman(DWORD mode,OfflinePlayer::BotCombatState&,OfflinePlayer::AfkState& afk,
        const OfflinePlayer::AfkOwner&,DWORD)
    {++prepares;if(requireManagedPrepare)Require(OfflinePlayer::ManagedHuman(*this),"entry reserved before actual Prepare");
     if(!prepareOK || !Flush())return FALSE;if(mode==OfflinePlayer::WIRE_AFK)afk.phase=OfflinePlayer::AFK_RUNNING;return TRUE;}
    BOOL StopOfflineHuman(DWORD,OfflinePlayer::BotCombatState&,OfflinePlayer::AfkState& afk,const OfflinePlayer::AfkOwner&)
    {++stops;afk.phase=OfflinePlayer::AFK_STOPPED;return stopOK && Flush();}
    BOOL FrameMoveOfflineBot(OfflinePlayer::BotCombatState&,const OfflinePlayer::BotConfig&,DWORD)
    {++botFrames;return botOK;}
    OfflinePlayer::AfkPhase FrameMoveOfflineAfk(OfflinePlayer::AfkState& state,const OfflinePlayer::AfkOwner&,DWORD)
    {++afkFrames;state.phase=nextAfk;return nextAfk;}
    OfflinePlayer::AfkPhase RunOfflineAfkRound(OfflinePlayer::AfkState& state,const OfflinePlayer::AfkOwner&,DWORD,DWORD)
    {++afkRounds;state.phase=nextAfk;return nextAfk;}
};
class GLPetField
{
public:
    GLChar* m_pOwner;
    DWORD m_dwGUID,m_dwOwner,m_dwOwnerCharID,id;
    MapID m_sMapID;
    void* m_pLandMan;
    int m_nFull;
    float m_fTIMER;
    bool valid;
    GLPetField():m_pOwner(0),m_dwGUID(31),m_dwOwner(7),m_dwOwnerCharID(456),id(219),m_pLandMan(reinterpret_cast<void*>(1)),
        m_nFull(10),m_fTIMER(1.0f),valid(true){}
    bool IsValid()const{return valid;}
    DWORD GetPetID()const{return id;}
    bool IncreaseFull(WORD volume,BOOL){m_nFull+=volume;return true;}
};
class GLGaeaServer
{
public:
    GLChar* byCharacter;GLChar* byGaea;bool saveFence,dbAvailable,saveOK,dropOK;
    GLPetField* pet;
    int saves,drops;
    SMAPNODE map;
    GLGaeaServer():byCharacter(0),byGaea(0),saveFence(false),dbAvailable(true),saveOK(true),dropOK(true),pet(0),saves(0),drops(0){}
    static GLGaeaServer& GetInstance(){static GLGaeaServer world;return world;}
    DWORD GetMaxClient()const{return 40;}
    GLChar* GetCharID(DWORD id){return byCharacter && byCharacter->m_dwCharID==id?byCharacter:0;}
    GLChar* GetChar(DWORD id){return byGaea && byGaea->m_dwGaeaID==id?byGaea:0;}
    GLPetField* GetPET(DWORD id){return pet && pet->m_dwGUID==id?pet:0;}
    const SMAPNODE* FindMapNode(const MapID&){return &map;}
    void* GetDBMan(){return dbAvailable?this:0;}
    bool FindSaveDBUserID(DWORD){return saveFence;}
    BOOL SaveCharDB(DWORD){++saves;if(saveOK)saveFence=true;return saveOK;}
    BOOL ReserveDropOutPC(DWORD){++drops;if(dropOK)saveFence=true;return dropOK;}
};
class COdbcManager
{
public:
    int debitResult,advanceResult,tokenResult,debits,advances,tokenQueries;
    std::vector<GUID> debitTokens;std::vector<DWORD> debitSizes;
    COdbcManager():debitResult(1000),advanceResult(1),tokenResult(-1),debits(0),advances(0),tokenQueries(0){}
    static COdbcManager* GetInstance(){static COdbcManager manager;return &manager;}
    int DebitOfflineBotTime(DWORD user,DWORD seconds,DWORD limit,const GUID& receipt)
    {Require(user==123 && limit==BOT_DAILY_FREE_SECONDS,"debit uses captured owner and canonical daily limit");
     ++debits;debitTokens.push_back(receipt);debitSizes.push_back(seconds);return debitResult;}
    int AdvanceOfflineSession(DWORD user,const GUID& token,int stage)
    {Require(user==123 && OfflinePlayer::AccountStoreGuidValid(token) && stage==4,"only confirmed final-save stage is advanced");
     Require(!GLGaeaServer::GetInstance().saveFence,"journal cannot advance before actual save fence clears");++advances;return advanceResult;}
    int OfflineSessionStatusToken(DWORD,const GUID&){++tokenQueries;return tokenResult;}
};
class CClientField
{
public:
    struct Slot {bool online,client,agent;DWORD gaea,user,toAgent,toClient;
        Slot():online(false),client(false),agent(false),gaea(0),user(0),toAgent(0),toClient(0){}} slots[40];
    CClientField()
    {slots[10].online=slots[10].client=true;slots[10].gaea=7;slots[10].toAgent=11;
     slots[11].online=slots[11].agent=true;slots[11].gaea=7;slots[11].user=123;slots[11].toClient=10;
     slots[12].online=slots[12].agent=true;}
    int GetMaxClient()const{return 40;}bool IsClientSlot(DWORD i)const{return i<40 && slots[i].client;}
    bool IsAgentSlot(DWORD i)const{return i<40 && slots[i].agent;}bool IsOnline(DWORD i)const{return i<40 && slots[i].online;}
    DWORD GetSlotFieldAgent(DWORD i)const{return slots[i].toAgent;}DWORD GetSlotFieldClient(DWORD i)const{return slots[i].toClient;}
    DWORD GetGaeaID(DWORD i)const{return slots[i].gaea;}DWORD GetUserNum(DWORD i)const{return slots[i].user;}
};
class CFieldServer
{
public:
    CClientField* m_pClientManager;DWORD m_dwFieldServerID,m_dwAgentSlot;
    bool stopping,sendOK,barrierOK;int retries,normalCloses,privateNotices;DWORD closedSlot;
    std::vector<OfflinePlayer::Control> sent;
    std::vector<GLMSG::SNETPC_FIELDSVR_CHARCHK_FB> probeReplies;
    std::vector<OfflinePlayer::BarrierResult> barriers;
    CFieldServer(CClientField* manager):m_pClientManager(manager),m_dwFieldServerID(0),m_dwAgentSlot(12),
        stopping(false),sendOK(true),barrierOK(true),retries(0),normalCloses(0),privateNotices(0),closedSlot(0){}
    int GetServerChannel()const{return 0;}bool GetReservationServerStop()const{return stopping;}
    int SendAgent(void* value)
    {if(static_cast<NET_MSG_GENERIC*>(value)->nType==NET_MSG_FIELDSVR_CHARCHK_FB)
        probeReplies.push_back(*static_cast<GLMSG::SNETPC_FIELDSVR_CHARCHK_FB*>(value));
     else sent.push_back(*static_cast<OfflinePlayer::Control*>(value));return sendOK?NET_OK:NET_ERROR;}
    int SendClient(DWORD slot,void* value)
    {Require(slot==10 && static_cast<NET_CHAT_FB*>(value)->emType==CHAT_TYPE_PRIVATE,"feedback is private to exact physical owner");++privateNotices;return NET_OK;}
    bool QueueOfflineBarrier(const OfflinePlayer::Control& owner,DWORD sequence)
    {OfflinePlayer::BarrierResult result;result.user=owner.user;result.character=owner.character;
     result.boot=owner.boot;result.generation=owner.generation;result.token=owner.token;result.sequence=sequence;
     barriers.push_back(result);return barrierOK;}
    bool QueueOfflineSaveRetry(DWORD user){Require(user==123,"retry uses captured owner");++retries;return true;}
    void CloseClient(DWORD slot){if(OfflinePlayerClose(slot))return;++normalCloses;closedSlot=slot;}
    bool ProcessOfflinePlayer(MSG_LIST*);void OfflinePlayerFrame();bool OfflinePlayerClose(DWORD);
    void OfflinePlayerShutdown();bool OfflinePlayerDrained();bool OfflinePlayerResetForStart();
};

// The separate pet-save harness compiles the actual DB job. Here its immutable
// result boundary is controlled so the actual coordinator's save fences can be
// exercised independently of a live SQL worker.
#define OFFLINE_PLAYER_PET_SAVE_RUNTIME
namespace OfflinePetSaveDetail
{
    static const EMNET_MSG NET_MSG_OFFLINE_PET_SAVE_LOCAL=EMNET_MSG(NET_MSG_BASE+3995);
    struct Snapshot
    {
        DWORD user,character,actor,map,pet;
        int full;
        Snapshot():user(0),character(0),actor(GAEAID_NULL),map(DWORD(-1)),pet(0),full(0){}
        bool Capture(GLChar& owner);
    };
    struct Result
    {
        NET_MSG_GENERIC nmg;OfflinePlayer::Control owner;DWORD sequence;bool success;
        Result():sequence(0),success(false)
        {nmg.dwSize=sizeof(*this);nmg.nType=NET_MSG_OFFLINE_PET_SAVE_LOCAL;}
    };
    static bool captureOK=true,queueOK=true;
    static unsigned captures=0;
    static std::vector<Result> queued;
    static std::vector<Snapshot> captured;
    bool Snapshot::Capture(GLChar& owner)
    {
        *this=Snapshot();++captures;
        if(!captureOK)return false;
        if(owner.m_dwPetGUID==GAEAID_NULL)return true;
        GLPetField* current=GLGaeaServer::GetInstance().GetPET(owner.m_dwPetGUID);
        if(!current || current->m_pOwner!=&owner || current->m_dwOwner!=owner.m_dwGaeaID ||
            current->m_dwOwnerCharID!=owner.GetCharID() || current->m_sMapID.dwID!=owner.m_sMapID.dwID)return false;
        user=owner.GetUserID();character=owner.GetCharID();actor=owner.m_dwGaeaID;map=owner.m_sMapID.dwID;
        pet=current->GetPetID();full=current->m_nFull;return true;
    }
    bool Queue(CFieldServer*,const OfflinePlayer::Control& owner,const Snapshot& snapshot,DWORD sequence)
    {
        if(!queueOK || !snapshot.pet)return false;
        Result result;result.owner=owner;result.sequence=sequence;
        queued.push_back(result);captured.push_back(snapshot);return true;
    }
}

#include "OfflinePlayerFieldRuntime.inl"

using namespace OfflinePlayer;
using namespace OfflineFieldDetail;
template<class Message> static bool Deliver(CFieldServer& server,const Message& value,DWORD slot,bool local=false)
{MSG_LIST message;message.dwClient=slot;message.bLocalOrigin=local;memcpy(message.Buffer,&value,sizeof(value));
 return server.ProcessOfflinePlayer(&message);}
struct Fixture
{
    CClientField manager;CFieldServer server;GLChar actor,other;GLPetField pet;SITEM food;
    Fixture():server(&manager)
    {
        Require(server.OfflinePlayerDrained(),"prior fixture did not leave a live owner");
        Require(server.OfflinePlayerResetForStart(),"empty runtime may restart");tick+=10000;failGuid=false;
        GLGaeaServer& world=GLGaeaServer::GetInstance();world=GLGaeaServer();world.byCharacter=world.byGaea=&actor;
        *COdbcManager::GetInstance()=COdbcManager();
        GLItemMan::GetInstance().item=0;
        OfflinePetSaveDetail::captureOK=OfflinePetSaveDetail::queueOK=true;
        OfflinePetSaveDetail::captures=0;OfflinePetSaveDetail::queued.clear();OfflinePetSaveDetail::captured.clear();
        Transport::SharedAdapter().Add(&manager,10);Transport::SharedAdapter().Add(&manager,11);
    }
    ~Fixture(){Entry* entry=Find(&server,123);if(entry)Forget(entry);}
    Entry* Get(){return Find(&server,123);}
    Control Owner(){Require(Get()!=0,"reserved owner exists");return Get()->control;}
    void RequestBot(DWORD flags=0,DWORD petFood=DWORD(-1))
    {Request request;request.mode=WIRE_BOT;request.flags=flags;request.petFoodItem=petFood;
     Require(Deliver(server,request,10),"request handled");}
    void WithPet()
    {
        actor.m_dwPetGUID=pet.m_dwGUID;pet.m_pOwner=&actor;
        GLGaeaServer::GetInstance().pet=&pet;
        food.sBasicOp.emItemType=ITEM_PET_FOOD;food.sBasicOp.sNativeID=SNATIVEID(0x00990007);
        food.sDrugOp.emDrug=ITEM_DRUG_HP;food.sDrugOp.wCureVolume=30;
        food.sDrugOp.bRatio=food.sDrugOp.bInstance=TRUE;
        actor.m_cInventory.present=true;actor.m_cInventory.item.sItemCustom.sNativeID=food.sBasicOp.sNativeID;
        GLItemMan::GetInstance().item=&food;
    }
    void RequestAfk()
    {Request request;request.mode=WIRE_AFK;request.barMask=request.radius=0;Require(Deliver(server,request,10),"AFK request handled");}
    void Action(DWORD action,DWORD slot=12,bool local=false)
    {Control response=Owner();response.nmg.nType=NET_MSG_OFFLINE_PLAYER_A2F;response.action=action;
     Require(Deliver(server,response,slot,local),"control handled");}
    void Frame(DWORD elapsed=1000){tick+=elapsed;server.OfflinePlayerFrame();}
    void Ack()
    {Require(!server.barriers.empty(),"real barrier queued");BarrierResult result=server.barriers.back();
     Require(Deliver(server,result,0,true),"trusted exact barrier handled");}
    void PetAck(bool success=true)
    {Require(!OfflinePetSaveDetail::queued.empty(),"pet save job queued before acknowledgement");
     OfflinePetSaveDetail::Result result=OfflinePetSaveDetail::queued.back();result.success=success;
     Require(Deliver(server,result,0,true),"trusted pet save result handled");}
    Transport::Endpoint& Client(){return Transport::SharedAdapter().At(&manager,10);}
    Transport::Endpoint& Pipe(){return Transport::SharedAdapter().At(&manager,11);}
    void PrepareToArm()
    {
        Action(CONTROL_PREPARED);Frame();Require(actor.prepares==1 && Get()->phase==FIELD_PREPARING,"prepare after durable Agent ACK");
        if(Get()->petSnapshot.pet){PetAck();Frame();}
        Ack();Frame();Require(GLGaeaServer::GetInstance().saves==1 && Get()->phase==FIELD_CHECKPOINT,"one canonical checkpoint queued");
        Frame();Ack();Frame();Require(Get()->phase==FIELD_CHECKPOINT,"barrier alone cannot prove checkpoint save");
        GLGaeaServer::GetInstance().saveFence=false;Frame();Require(Get()->phase==FIELD_WAIT_ARM,"checkpoint ACK plus barrier arms");
    }
    void Run()
    {PrepareToArm();Action(CONTROL_DETACHED);Frame();Require(Get()->phase==FIELD_RUNNING,"exact detach and client drain runs");
     Require(Client().frozen && !Pipe().frozen,"entry freezes only physical client, not dedicated pipe");}
    void StopToFinal()
    {
        Action(CONTROL_STOP);Frame();Require(Get()->controllersStopped && GLGaeaServer::GetInstance().drops==0,"controllers stop before final barrier");
        Ack();Frame();Require(GLGaeaServer::GetInstance().drops==1 && Get()->finalIssued,"one final canonical drop/save queued");
    }
    void FinalAck(bool reuse=false)
    {
        GLGaeaServer& world=GLGaeaServer::GetInstance();world.byCharacter=0;
        if(reuse){other.user=999;other.m_dwCharID=999;other.m_dwGaeaID=7;world.byGaea=&other;}else world.byGaea=0;
        Frame();Require(Get()->actorGone,"only old actor identity must be gone; reused Gaea is safe");
        if(Get()->petSnapshot.pet){PetAck();Frame();}
        Require(COdbcManager::GetInstance()->advances==0,"pending final SQL save blocks journal advance");
        world.saveFence=false;Frame();Ack();Frame();
        Require(Get()->journalSaved && Get()->phase==FIELD_WAIT_RELEASE,"fence plus final barrier plus transport drain marks saved");
    }
    void Release()
    {Action(CONTROL_RELEASE);Frame();Require(!Get() && server.OfflinePlayerDrained(),"authenticated final release removes exact owner");}
};

static void TestAdmissionAndForgery()
{
    Fixture f;Request request;request.mode=WIRE_BOT;
    Require(Deliver(f.server,request,10,true) && !f.Get(),"local public request rejected");
    Require(Deliver(f.server,request,11) && !f.Get(),"dedicated pipe cannot originate opt-in");
    f.manager.slots[11].toClient=13;Deliver(f.server,request,10);Require(!f.Get(),"reverse endpoint mapping required");
    f.manager.slots[11].toClient=10;f.actor.ai=true;Deliver(f.server,request,10);Require(!f.Get(),"AI identity rejected");
    f.actor.ai=false;f.actor.persistent=true;Deliver(f.server,request,10);Require(!f.Get(),"RanLife identity rejected");
    f.actor.persistent=false;f.actor.hp=0;Deliver(f.server,request,10);Require(!f.Get(),"dead player rejected");
    f.actor.hp=100;f.RequestBot();Require(f.Get() && f.actor.prepares==0,"request only reserves and sends PREPARE");
    Require(f.server.sent.back().action==CONTROL_PREPARE,"first request is non-destructive handshake");
    Require(ManagedHuman(f.actor) && !AllowHumanBotClock(f.actor) && !BeforeHumanFrame(f.actor,tick),
        "reservation pauses account clock but ordinary defense/potion frame continues before journal admission");
    Require(!HumanCheckpointFrozen(f.actor),"reservation without canonical admission never grants damage immunity");
    f.Action(CONTROL_PREPARED,11);f.Frame();Require(!f.Get()->journal && !f.actor.prepares,"foreign pipe cannot confirm journal");
    f.Action(CONTROL_PREPARED,12,true);f.Frame();Require(!f.Get()->journal,"local forged Agent control rejected");
    Control bad=f.Owner();bad.nmg.nType=NET_MSG_OFFLINE_PLAYER_A2F;bad.action=CONTROL_PREPARED;++bad.generation;
    Deliver(f.server,bad,12);Require(!f.Get()->journal,"generation mismatch denied");
    bad=f.Owner();bad.nmg.nType=NET_MSG_OFFLINE_PLAYER_F2A;Require(Deliver(f.server,bad,10),"forged F2A consumed");
    NET_MSG_GENERIC ordinary={sizeof(NET_MSG_GENERIC),17};
    Require(Deliver(f.server,ordinary,10) && Deliver(f.server,ordinary,11),"managed ordinary endpoint input suppressed");
    Require(!Deliver(f.server,ordinary,0,true),"trusted local DB callbacks remain dispatchable");
    Require(!Deliver(f.server,ordinary,15),"unrelated player input remains dispatchable");
}
static void TestFullLifecycle()
{
    Fixture f;f.RequestBot();f.PrepareToArm();
    f.Client().drained=false;f.Action(CONTROL_DETACHED);f.Frame();Require(f.Get()->phase==FIELD_WAIT_ARM,"queued client lease must drain before gameplay");
    f.Client().drained=true;f.Frame();Require(f.Get()->phase==FIELD_RUNNING,"drained detached client runs");
    Require(AllowHumanBotClock(f.actor) && !AllowHumanAfkClock(f.actor),"only selected controller clock runs");
    Require(!BeforeHumanFrame(f.actor,tick) && f.actor.botFrames==1,"authoritative Bot runs on same human actor");
    f.server.OfflinePlayerShutdown();Require(f.actor.stops==0,"UI shutdown never mutates actor");
    Require(!f.server.OfflinePlayerDrained() && !f.server.OfflinePlayerResetForStart(),"nonempty owner prevents restart");
    f.Frame();Require(f.Get()->stopRequested && f.actor.stops==1,"world thread observes stop and cancels controller");
    Require(GLGaeaServer::GetInstance().drops==0,"no finalization without durable Agent STOP");
    f.Action(CONTROL_STOP);f.Frame();f.Ack();f.Frame();Require(f.Get()->finalIssued,"confirmed STOP plus drain issues final save");
    f.FinalAck(true);Require(f.Pipe().frozen && f.Client().frozen,"both exact local transports freeze before final saved");
    Require(!f.server.OfflinePlayerDrained(),"saved actor is held pending authenticated RELEASE");
    f.Pipe().releaseFailures=1;f.Action(CONTROL_RELEASE);f.Frame();
    Require(f.Get() && f.Get()->clientReleased && !f.Get()->pipeReleased,"partial transport release keeps owner for safe retry");
    f.Frame();Require(!f.Get() && f.server.OfflinePlayerDrained(),"partial release retries remaining endpoint only");
    Require(f.Client().releaseCount==1 && f.Pipe().releaseCount==1,"no endpoint is released twice");
    Require(f.server.OfflinePlayerResetForStart(),"fully drained restart clears shutdown intent");
}
static void TestEarlyCloseAndReject()
{
    Fixture f;f.RequestBot();Control owner=f.Owner();
    Require(f.server.OfflinePlayerClose(11),"pre-claim EOF guard handles dedicated pipe");
    Require(f.Get()->stopRequested && !f.Client().frozen && !f.Pipe().frozen,"pre-claim EOF marks stop without freezing unclaimed endpoints");
    f.Frame(60000);Require(f.Get() && !f.actor.prepares,"unknown claim stays reserved despite time passing");
    f.Action(CONTROL_REJECTED);Require(!f.Get() && f.server.normalCloses==1 && f.server.closedSlot==10,
        "known rejection after EOF removes guard then resumes exact physical normal close");
    owner.nmg.nType=NET_MSG_OFFLINE_PLAYER_A2F;owner.action=CONTROL_RELEASE;
    Deliver(f.server,owner,12);Require(f.server.sent.back().action!=CONTROL_RELEASED,"missing historical token is never treated as released");
    COdbcManager::GetInstance()->tokenResult=0;Deliver(f.server,owner,12);
    Require(f.server.sent.back().action==CONTROL_RELEASED,"exact released historical token re-ACKs lost release");
}
static void TestEarlyCancelAfterClaim()
{
    Fixture f;f.RequestBot();f.server.OfflinePlayerClose(10);f.Action(CONTROL_STOP);f.Frame();
    Require(f.actor.prepares==0 && f.actor.stops==1 && f.Get()->session.GetMode()==MODE_NONE,
        "PREPARING reconnect uses cancellation, never fake active admission");
    f.Ack();f.Frame();Require(f.Get()->finalIssued,"early cancellation saves canonical actor");
    f.FinalAck();f.Release();
}
static void TestBarrierFencesAndIdentity()
{
    Fixture f;f.RequestBot();f.Action(CONTROL_PREPARED);f.Frame();
    BarrierResult forged=f.server.barriers.back();++forged.sequence;Deliver(f.server,forged,0,true);f.Frame();
    Require(GLGaeaServer::GetInstance().saves==0,"wrong barrier sequence cannot snapshot");
    forged=f.server.barriers.back();Deliver(f.server,forged,10,false);f.Frame();
    Require(GLGaeaServer::GetInstance().saves==0,"wire-forged DB barrier cannot snapshot");
    f.Ack();f.Frame();Require(GLGaeaServer::GetInstance().saves==1,"exact trusted initial drain authorizes one checkpoint");
    f.Frame();f.Ack();f.Frame(4000);
    Require(GLGaeaServer::GetInstance().saves==1 && f.Get()->phase==FIELD_CHECKPOINT && !f.Get()->finalIssued,
        "pending checkpoint never fabricates save ACK or re-enqueues snapshot");
    Require(f.server.retries>0,"save fence recovery retries original DB snapshot");
    f.Frame(60000);Require(f.Get()->stopRequested && !f.Get()->finalIssued && GLGaeaServer::GetInstance().saveFence,
        "expired handoff cancels without bypassing pending checkpoint save fence");
    GLGaeaServer::GetInstance().saveFence=false;
    f.StopToFinal();f.Frame();Require(!f.Get()->actorGone && !COdbcManager::GetInstance()->advances,"live old actor blocks final commit");
    f.FinalAck(true);f.Release();
}
static void TestStableDebitAndUnknownOutcome()
{
    Fixture f;f.actor.pendingSeconds=60;COdbcManager::GetInstance()->debitResult=-1;f.RequestBot();
    f.Action(CONTROL_PREPARED);f.Frame();Require(f.Get()->debitPending && f.Get()->stopRequested && f.actor.pendingSeconds==60,
        "unknown debit preserves debt and stops; cannot ACK it");
    Require(COdbcManager::GetInstance()->debits==1 && f.actor.prepares==1,"Prepare flush uses reserved idempotent debit bridge");
    const GUID receipt=COdbcManager::GetInstance()->debitTokens[0];f.Action(CONTROL_STOP);f.Frame();
    Require(COdbcManager::GetInstance()->debits==1 && !f.Get()->controllersStopped,"throttle cannot acknowledge unknown wallet outcome");
    COdbcManager::GetInstance()->debitResult=940;f.Frame(5000);
    Require(COdbcManager::GetInstance()->debits==2 &&
        memcmp(&receipt,&COdbcManager::GetInstance()->debitTokens[1],sizeof(GUID))==0,
        "retry uses exact original receipt even if previous charge committed");
    Require(!f.Get()->debitPending && f.actor.pendingSeconds==0 && f.Get()->controllersStopped,"confirmed debit retires exact debt once");
    f.Ack();f.Frame();f.FinalAck();f.Release();
}
static void TestAfkAndStopFailures()
{
    Fixture f;f.RequestAfk();f.Run();
    Require(!AllowHumanBotClock(f.actor) && AllowHumanAfkClock(f.actor),"AFK mode alone advances canonical AFK clock");
    Require(!BeforeHumanFrame(f.actor,tick) && f.actor.afkFrames==1,"AFK frame uses canonical same-human controller");
    Require(HumanAfkDue(f.actor,tick) && f.actor.afkRounds==1,"managed AFK owns exactly one canonical reported round");
    f.actor.nextAfk=AFK_STOPPED;Require(HumanAfkDue(f.actor,tick) && f.Get()->stopRequested,"failed canonical AFK round stops without generic fallback");
    f.actor.stopOK=false;f.Action(CONTROL_STOP);f.Frame();Require(!f.Get()->controllersStopped && !GLGaeaServer::GetInstance().drops,
        "failed canonical cancel cannot snapshot a live timer");
    f.actor.stopOK=true;f.Frame(5000);f.Ack();f.Frame();f.FinalAck();f.Release();
}
static void TestDefiniteDenialAndEndpointEpoch()
{
    Fixture f;f.RequestBot();f.Action(CONTROL_REJECTED);
    Require(!f.Get() && !f.server.normalCloses && !f.actor.prepares,"clean denied opt-in leaves normal online player untouched");
    f.RequestBot();Entry* entry=f.Get();const Transport::EndpointKey old=entry->client;
    Transport::SharedAdapter().Add(&f.manager,10);NET_MSG_GENERIC ordinary={sizeof(NET_MSG_GENERIC),17};
    Require(!Deliver(f.server,ordinary,10),"recycled endpoint input must not be mistaken for old owner");
    Require(!f.server.OfflinePlayerClose(10),"old-owner close guard cannot retain a recycled endpoint");
    Require(!Transport::SharedAdapter().Find(old),"old transport epoch cannot mutate replacement");
}
static void TestStaleJoinProbeGuard()
{
    Fixture f;GLMSG::SNETPC_FIELDSVR_CHARCHK probe;
    probe.dwUserID=123;probe.dwCharID=987;probe.dwGaeaID=17;probe.dwClientID=29;probe.qwProbeToken=100001;
    StringCchCopy(probe.szName,CHR_ID_LENGTH+1,"DifferentSelectedCharacter");
    Require(!Deliver(f.server,probe,12),"unmanaged trusted probes retain original P1 handler");
    f.RequestBot();Entry* entry=f.Get();
    for(int phase=FIELD_WAIT_AGENT;phase<=FIELD_FROZEN;++phase)
    {
        entry->phase=static_cast<Phase>(phase);++probe.qwProbeToken;
        const int prepares=f.actor.prepares,stops=f.actor.stops,saves=GLGaeaServer::GetInstance().saves,
            drops=GLGaeaServer::GetInstance().drops,debits=COdbcManager::GetInstance()->debits;
        const size_t old=f.server.probeReplies.size();
        Require(Deliver(f.server,probe,12),"managed join probe consumed in every reservation/run/save/frozen phase");
        Require(f.server.probeReplies.size()==old+1,"managed probe sends exactly one global-Agent reply");
        const GLMSG::SNETPC_FIELDSVR_CHARCHK_FB& reply=f.server.probeReplies.back();
        Require(reply.bExist && reply.nChannel==f.server.GetServerChannel() && reply.dwFIELDID==f.server.m_dwFieldServerID,
            "managed account always reports busy on correct Field/channel");
        Require(reply.dwUserID==probe.dwUserID && reply.dwCharID==probe.dwCharID && reply.dwGaeaID==probe.dwGaeaID &&
            reply.dwClientID==probe.dwClientID && reply.qwProbeToken==probe.qwProbeToken && strcmp(reply.szName,probe.szName)==0,
            "busy reply echoes exact probe owner fields, token and selected name");
        Require(f.actor.prepares==prepares && f.actor.stops==stops && GLGaeaServer::GetInstance().saves==saves &&
            GLGaeaServer::GetInstance().drops==drops && COdbcManager::GetInstance()->debits==debits &&
            entry->phase==static_cast<Phase>(phase) && !entry->stopRequested && !f.Client().frozen && !f.Pipe().frozen,
            "join probe never mutates controller/debt/save/drop/transport/session phase");
    }
    const size_t replies=f.server.probeReplies.size();
    Require(!Deliver(f.server,probe,10) && !Deliver(f.server,probe,11) && !Deliver(f.server,probe,12,true),
        "foreign socket and forged local probes continue to original source-rejection guard");
    GLMSG::SNETPC_FIELDSVR_CHARCHK bad=probe;bad.nmg.dwSize=sizeof(probe)-1;
    Require(!Deliver(f.server,bad,12),"short probe retains original P1 rejection");
    bad=probe;bad.qwProbeToken=0;Require(!Deliver(f.server,bad,12),"zero probe token rejected");
    bad=probe;bad.dwUserID=0;Require(!Deliver(f.server,bad,12),"zero user rejected");
    bad=probe;bad.dwCharID=0;Require(!Deliver(f.server,bad,12),"zero selected character rejected");
    bad=probe;bad.dwGaeaID=40;Require(!Deliver(f.server,bad,12),"out-of-range Gaea rejected");
    bad=probe;memset(bad.szName,'x',sizeof(bad.szName));Require(!Deliver(f.server,bad,12),"unterminated probe name rejected");
    bad=probe;bad.dwUserID=999;Require(!Deliver(f.server,bad,12),"other account probe retains original handler");
    f.manager.slots[12].online=false;Require(!Deliver(f.server,probe,12),"offline global Agent rejected");
    f.manager.slots[12].online=true;f.manager.slots[12].agent=false;
    Require(!Deliver(f.server,probe,12),"non-Agent global slot rejected");
    Require(f.server.probeReplies.size()==replies && !f.actor.stops && !GLGaeaServer::GetInstance().drops,
        "invalid probes send no reply and cannot bypass controlled stop");
}
static void TestCheckpointPauseAndExactIdentity()
{
    Fixture f;f.RequestBot();
    Require(!f.Get()->admitted && !f.Get()->checkpointPaused && !HumanCheckpointFrozen(f.actor),
        "unadmitted journal request leaves incoming damage live");
    Require(!BeforeHumanFrame(f.actor,tick) && !f.actor.botFrames,
        "unadmitted request runs normal character frame without starting offline controller");
    f.Action(CONTROL_PREPARED);
    Require(!HumanCheckpointFrozen(f.actor),"Agent durable claim alone does not pause damage");
    f.Frame();Require(f.Get()->admitted && f.Get()->checkpointPaused && HumanCheckpointFrozen(f.actor),
        "only canonical admission enables bounded checkpoint pause");
    Require(BeforeHumanFrame(f.actor,tick) && !f.actor.botFrames,
        "admitted checkpoint pauses gameplay so potion/inventory changes cannot race saved snapshot");
    Require(!HumanCheckpointFrozen(f.other),"unmanaged actor never shares checkpoint pause");
    ++f.actor.user;Require(!HumanCheckpointFrozen(f.actor),"reused actor address with different account gets no immunity");--f.actor.user;
    ++f.actor.m_dwCharID;Require(!HumanCheckpointFrozen(f.actor),"different character at same address gets no immunity");--f.actor.m_dwCharID;
    ++f.actor.m_dwGaeaID;Require(!HumanCheckpointFrozen(f.actor),"different Gaea identity gets no immunity");--f.actor.m_dwGaeaID;
    Require(HumanCheckpointFrozen(f.actor),"exact owner identity restores only its checkpoint pause");
    f.Ack();f.Frame();Require(f.Get()->checkpointIssued && HumanCheckpointFrozen(f.actor),
        "pause covers canonical initial snapshot and pending SQL save");
    f.Frame();f.Ack();f.Frame();
    Require(f.Get()->phase==FIELD_CHECKPOINT && HumanCheckpointFrozen(f.actor),
        "FIFO checkpoint barrier alone cannot lift pause or admit offline gameplay");
    GLGaeaServer::GetInstance().saveFence=false;f.Frame();
    Require(f.Get()->phase==FIELD_WAIT_ARM && HumanCheckpointFrozen(f.actor),
        "checkpoint confirmation retains pause until exact transport detaches");
    f.Client().drained=false;f.Action(CONTROL_DETACHED);f.Frame();
    Require(f.Get()->phase==FIELD_WAIT_ARM && HumanCheckpointFrozen(f.actor),
        "undrained retained client cannot resume damage/gameplay early");
    f.Client().drained=true;f.Frame();
    Require(f.Get()->phase==FIELD_RUNNING && !f.Get()->checkpointPaused && !HumanCheckpointFrozen(f.actor),
        "confirmed detached running actor immediately loses checkpoint immunity");
    Require(!BeforeHumanFrame(f.actor,tick) && f.actor.botFrames==1,
        "offline combat/potion frame resumes on original actor after detach");
}
static void TestHandoffTimeoutAndPvpCancellation()
{
    {
        Fixture f;f.RequestBot();f.Action(CONTROL_PREPARED);f.Frame();
        const DWORD deadline=f.Get()->handoffDeadline;
        tick=deadline-1;Require(HumanCheckpointFrozen(f.actor),"checkpoint pause remains bounded through last pre-deadline tick");
        tick=deadline;Require(!HumanCheckpointFrozen(f.actor),"10 second deadline removes immunity before next world update");
        f.server.OfflinePlayerFrame();
        Require(f.Get()->stopRequested && f.Get()->stopReason==STOP_STORAGE && f.Get()->phase!=FIELD_RUNNING,
            "handoff timeout requests fenced stop instead of starting offline");
        Require(!f.Get()->finalIssued && !COdbcManager::GetInstance()->advances && !f.Pipe().releaseCount,
            "timeout never releases account/transport or fabricates final save acknowledgement");
        f.Action(CONTROL_STOP);f.Frame();f.Ack();f.Frame();
        Require(f.Get()->finalIssued,"timeout still completes authenticated stop and final-save fences");
        f.FinalAck();f.Release();
    }
    {
        Fixture f;f.RequestBot();f.Action(CONTROL_PREPARED);f.Frame();
        Require(HumanCheckpointFrozen(f.actor),"test PvP begins inside actual checkpoint pause");
        HumanPlayerAttack(f.other);Require(!f.Get()->stopRequested,"unmanaged target cannot cancel another player's handoff");
        HumanPlayerAttack(f.actor);
        Require(f.Get()->stopRequested && !HumanCheckpointFrozen(f.actor),
            "player attack cancels handoff before same hit checks immunity");
        if(!HumanCheckpointFrozen(f.actor))f.actor.hp-=10;
        Require(f.actor.hp==90,"same player hit remains damaging rather than gaining checkpoint immunity");
        f.Frame();Require(f.Get()->phase!=FIELD_RUNNING && !f.Get()->finalIssued,
            "PvP interruption cannot arm while awaiting authenticated stop");
        f.Action(CONTROL_STOP);f.Frame();f.Ack();f.Frame();f.FinalAck();f.Release();
    }
    {
        Fixture f;f.RequestBot();f.Run();HumanPlayerAttack(f.actor);
        Require(!f.Get()->stopRequested && !HumanCheckpointFrozen(f.actor),
            "normal running Offline Bot remains attackable and does not use handoff PvP cancellation");
        Require(!BeforeHumanFrame(f.actor,tick) && f.actor.botFrames==1,
            "normal running offline controller continues after player hit notification");
    }
}
static void TestPetRequestAndCheckpointFence()
{
    Fixture f;f.WithPet();
    Require(!BeforeHumanPetFrame(f.pet,tick),"online pet remains on ordinary frame before opt-in");
    Request invalid;invalid.mode=WIRE_BOT;invalid.flags=REQUEST_PET_FOOD;
    Require(!invalid.Valid(),"pet-food flag requires explicit selected food ID");
    invalid.petFoodItem=f.food.sBasicOp.sNativeID.dwID;invalid.flags|=4;
    Require(!invalid.Valid(),"unknown offline feature flags rejected");
    invalid.flags=REQUEST_PET_FOOD;invalid.mode=WIRE_AFK;invalid.barMask=invalid.radius=0;
    Require(!invalid.Valid(),"AFK request cannot smuggle Bot pet-feeding flag");
    f.RequestBot(REQUEST_PET_FOOD,f.food.sBasicOp.sNativeID.dwID);
    Require(f.Get()->config.flags==REQUEST_PET_FOOD &&
        f.Get()->config.petFoodItem==f.food.sBasicOp.sNativeID.dwID,"authenticated request captures exact F5 food setting");
    Require(!BeforeHumanPetFrame(f.pet,tick) && !f.actor.petConsumes,
        "unclaimed opt-in leaves ordinary pet updates and never starts offline feed");
    f.Action(CONTROL_PREPARED);f.Frame();
    Require(f.Get()->petGUID==f.pet.m_dwGUID && f.Get()->petID==f.pet.GetPetID(),
        "admission captures exact pet instance and persistent identity");
    Require(OfflinePetSaveDetail::queued.size()==1 && !GLGaeaServer::GetInstance().saves,
        "pet checkpoint is queued before character checkpoint and arm");
    Require(BeforeHumanPetFrame(f.pet,tick) && !f.actor.petConsumes,
        "admitted checkpoint pauses pet hunger, skill, feed and inventory changes");
    f.Frame();Require(f.Get()->phase==FIELD_PREPARING && !GLGaeaServer::GetInstance().saves,
        "time alone cannot stand in for successful pet-save callback");
    OfflinePetSaveDetail::Result result=OfflinePetSaveDetail::queued.back();result.success=true;
    Require(Deliver(f.server,result,10,false) && !f.Get()->petSaveSucceeded,
        "network forged pet-save result ignored");
    Require(Deliver(f.server,result,10,true) && !f.Get()->petSaveSucceeded,
        "nonzero local slot cannot acknowledge a pet save");
    ++result.sequence;Deliver(f.server,result,0,true);
    Require(!f.Get()->petSaveSucceeded,"wrong pet-save sequence ignored");
    result=OfflinePetSaveDetail::queued.back();result.success=true;++result.owner.generation;
    Deliver(f.server,result,0,true);Require(!f.Get()->petSaveSucceeded,"wrong pet-save owner generation ignored");
    result=OfflinePetSaveDetail::queued.back();result.success=true;result.nmg.dwSize-=1;
    Deliver(f.server,result,0,true);Require(!f.Get()->petSaveSucceeded,"short local pet-save message ignored");
    f.PetAck();f.Frame();Require(f.Get()->petSaveSucceeded && !GLGaeaServer::GetInstance().saves,
        "valid pet checkpoint still waits ordinary FIFO writer barrier");
    f.Ack();f.Frame();Require(GLGaeaServer::GetInstance().saves==1 && f.Get()->phase==FIELD_CHECKPOINT,
        "pet acknowledgement plus writer drain authorizes one character checkpoint");
    f.Frame();f.Ack();f.Frame();GLGaeaServer::GetInstance().saveFence=false;f.Frame();
    f.Action(CONTROL_DETACHED);f.Frame();
    Require(f.Get()->phase==FIELD_RUNNING && !BeforeHumanPetFrame(f.pet,tick),
        "detached running pet resumes ordinary hunger frame after offline feed attempt");
    Require(f.pet.m_nFull==40 && f.actor.petConsumes==1,"running configured Bot feeds selected food through canonical helper once");
    const int full=f.pet.m_nFull;Require(!BeforeHumanPetFrame(f.pet,tick) && f.pet.m_nFull==full && f.actor.petConsumes==1,
        "pre and post pet-frame hooks do not double consume");
}
static void TestPetFinalSaveFencesAndRetry()
{
    Fixture f;f.WithPet();f.RequestBot();f.Run();
    Require(OfflinePetSaveDetail::queued.size()==1,"one initial pet checkpoint acknowledged before running");
    Require(!BeforeHumanPetFrame(f.pet,tick) && !f.actor.petConsumes,
        "unchecked F5 pet-food setting never enables offline feeding implicitly");
    const OfflinePetSaveDetail::Result initial=OfflinePetSaveDetail::queued.front();
    f.pet.m_nFull=444;f.StopToFinal();
    Require(f.Get()->petFinalCaptured && f.Get()->petSnapshot.full==444 &&
        f.Get()->petSaveSequence==2,"final pet state captured once before actor dropout");
    Require(OfflinePetSaveDetail::queued.size()==1,"final pet overwrite waits legacy actor dropout writes");
    GLGaeaServer& world=GLGaeaServer::GetInstance();world.byCharacter=world.byGaea=0;f.Frame();
    Require(f.Get()->actorGone && OfflinePetSaveDetail::queued.size()==2 &&
        OfflinePetSaveDetail::captured.back().full==444,"actor removal queues detached final pet snapshot after legacy writes");
    OfflinePetSaveDetail::Result stale=initial;stale.success=true;Deliver(f.server,stale,0,true);
    Require(!f.Get()->petSaveSucceeded,"late initial callback cannot acknowledge final pet snapshot");
    f.PetAck(false);f.Frame();
    Require(!f.Get()->petSaveSucceeded && !f.Get()->journalSaved &&
        !COdbcManager::GetInstance()->advances && !f.Pipe().releaseCount,"failed pet save cannot release account or transports");
    OfflinePetSaveDetail::queueOK=false;f.Frame(5000);
    Require(!f.Get()->petSaveInFlight && !f.Get()->journalSaved,"retry queue failure remains fail closed");
    OfflinePetSaveDetail::queueOK=true;f.Frame(5000);
    Require(OfflinePetSaveDetail::queued.size()==3 && OfflinePetSaveDetail::captured.back().full==444 &&
        OfflinePetSaveDetail::queued.back().sequence==2,"retry reuses immutable final values and exact original sequence");
    f.PetAck();f.Frame();Require(!f.Get()->journalSaved,"successful pet save still cannot bypass character SQL fence");
    world.saveFence=false;f.Frame();f.Ack();f.Frame();
    Require(f.Get()->journalSaved && f.Get()->phase==FIELD_WAIT_RELEASE,
        "successful pet save plus character fence and FIFO barrier permits durable account stage");
    f.Release();
}
static void TestPetExactIdentityAndFeedFailure()
{
    {
        Fixture f;f.WithPet();f.RequestBot(REQUEST_PET_FOOD,f.food.sBasicOp.sNativeID.dwID);f.Run();
        GLPetField foreign;foreign.m_pOwner=&f.other;
        Require(!BeforeHumanPetFrame(foreign,tick) && !f.Get()->stopRequested,"unmanaged pet cannot affect another offline owner");
        ++f.pet.id;Require(BeforeHumanPetFrame(f.pet,tick) && f.Get()->stopReason==STOP_OWNER_LOST,
            "recycled pet GUID with different persistent identity stops exact owner");
        Require(!f.actor.petConsumes,"foreign pet identity never consumes food");
    }
    {
        Fixture f;f.WithPet();f.RequestBot(REQUEST_PET_FOOD,f.food.sBasicOp.sNativeID.dwID);f.Run();
        f.actor.petConsumeOK=false;const int full=f.pet.m_nFull;
        Require(BeforeHumanPetFrame(f.pet,tick) && f.Get()->stopReason==STOP_STORAGE,
            "canonical food-consumption failure stops before ordinary pet frame");
        Require(f.pet.m_nFull==full && f.actor.petConsumes==1,"failed food charge restores fullness and cannot retry within stopped owner");
        BeforeHumanPetFrame(f.pet,tick+6000);Require(f.actor.petConsumes==1,"stopping owner never feeds again");
    }
    {
        Fixture f;f.WithPet();f.RequestBot(REQUEST_PET_FOOD,f.food.sBasicOp.sNativeID.dwID);f.Run();
        f.actor.m_cInventory.present=false;
        Require(!BeforeHumanPetFrame(f.pet,tick) && !f.Get()->stopRequested && !f.actor.petConsumes,
            "no configured food permits normal hunger without fabricated recovery or charge");
        Require(f.Get()->petFeedAfter==tick+5000,"missing food is throttled for five seconds");
    }
    {
        Fixture f;f.WithPet();f.RequestAfk();f.Run();
        Require(!BeforeHumanPetFrame(f.pet,tick) && !f.actor.petConsumes,
            "AFK pet can update but Bot food automation never runs in AFK mode");
    }
}
static void TestPetFinalMapChangeAndCaptureFailure()
{
    {
        Fixture f;f.WithPet();f.RequestBot();f.Run();
        ++f.actor.m_sMapID.dwID;f.pet.m_sMapID=f.actor.m_sMapID;
        f.Frame();Require(f.Get()->stopRequested && f.Get()->stopReason==STOP_MAP_CHANGED,
            "map change requests normal fenced offline stop");
        f.StopToFinal();
        Require(f.Get()->petSnapshot.map==f.actor.m_sMapID.dwID && f.Get()->control.map!=f.actor.m_sMapID.dwID,
            "final pet snapshot captures actual map while authenticated session owner stays immutable");
        f.FinalAck();f.Release();
    }
    {
        Fixture f;f.WithPet();f.RequestBot();f.Run();
        OfflinePetSaveDetail::captureOK=false;f.Action(CONTROL_STOP);f.Frame();
        Require(f.Get()->phase==FIELD_FROZEN && !GLGaeaServer::GetInstance().drops &&
            !COdbcManager::GetInstance()->advances,"unverifiable final pet state blocks dropout and account release");
    }
    {
        Fixture f;f.WithPet();f.RequestBot();f.Run();
        f.pet.valid=false;f.pet.m_nFull=0;
        Require(!BeforeHumanPetFrame(f.pet,tick) && !f.actor.petConsumes,
            "dismissed hungry pet does not gain fabricated fullness");
        f.StopToFinal();Require(f.Get()->petSnapshot.pet==f.pet.id && f.Get()->petSnapshot.full==0,
            "final checkpoint retains dismissed pet identity and actual empty hunger");
        f.FinalAck();f.Release();
    }
}
int main()
{
    TestAdmissionAndForgery();TestFullLifecycle();TestEarlyCloseAndReject();TestEarlyCancelAfterClaim();
    TestBarrierFencesAndIdentity();TestStableDebitAndUnknownOutcome();TestAfkAndStopFailures();TestDefiniteDenialAndEndpointEpoch();
    TestStaleJoinProbeGuard();TestCheckpointPauseAndExactIdentity();TestHandoffTimeoutAndPvpCancellation();
    TestPetRequestAndCheckpointFence();TestPetFinalSaveFencesAndRetry();TestPetExactIdentityAndFeedFailure();
    TestPetFinalMapChangeAndCaptureFailure();
    printf("Offline Field actual coordinator: PASS (%lu checks); no live SQL/game/network\n",checks);return 0;
}
