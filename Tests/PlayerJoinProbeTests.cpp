#include <assert.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../Lib_Client/G-Logic/GLBotSystem/PlayerJoinProbe.h"

typedef unsigned long DWORD;
typedef unsigned __int64 ULONGLONG;
typedef char CHAR;
typedef int BOOL;
const BOOL FALSE = 0, TRUE = 1;
const DWORD GAEAID_NULL = 0xffffffffUL;
#define GASSERT assert
#include "PlayerJoinProbePacket.inc"

static unsigned checks = 0;
static void Check(bool condition, const char* message)
{
    ++checks;
    if (!condition) { fprintf(stderr, "FAIL: %s\n", message); exit(1); }
}

PlayerJoinProbe::Directory& PlayerJoinProbe::Runtime()
{
    static Directory directory;
    return directory;
}

struct GLCharAG
{
    DWORD m_dwUserID, m_dwCharID, m_dwClientID, m_dwGaeaID;
    char m_szName[CHR_ID_LENGTH + 1];
    DWORD m_dwFIELDCK_NUM, m_dwFIELDCK_BEING;
    bool m_bFIELD_CK[MAX_CHANNEL_NUMBER][FIELDSERVER_MAX], m_bFIELDCK_OK;
    GLCharAG() : m_dwUserID(123), m_dwCharID(456), m_dwClientID(101),
        m_dwGaeaID(7), m_dwFIELDCK_NUM(0), m_dwFIELDCK_BEING(0), m_bFIELDCK_OK(false)
    {
        memset(m_szName, 0, sizeof(m_szName));
        memcpy(m_szName, "RealPlayer", 11);
        memset(m_bFIELD_CK, 0, sizeof(m_bFIELD_CK));
    }
};
typedef GLCharAG* PGLCHARAG;

class GLAgentServer
{
public:
    DWORD m_dwMaxClient;
    GLCharAG actor;
    bool actorPresent;
    unsigned connects, drops, feedbacks, forwarded;
    DWORD lastFeedbackClient;
    EMCHAR_JOIN_FB lastFeedback;
    GLAgentServer() : m_dwMaxClient(2000), actorPresent(true), connects(0), drops(0),
        feedbacks(0), forwarded(0), lastFeedbackClient(0), lastFeedback(EMCJOIN_FB_ERROR) {}
    static GLAgentServer& GetInstance() { static GLAgentServer instance; return instance; }
    PGLCHARAG GetChar(DWORD id) { return actorPresent && actor.m_dwGaeaID == id ? &actor : NULL; }
    BOOL DropOutPC(DWORD id)
    {
        Check(id == actor.m_dwGaeaID, "busy drop exact actor");
        ++drops; actorPresent = false; return TRUE;
    }
    void SENDTOCLIENT(DWORD client, GLMSG::SNETLOBBY_CHARJOIN_FB* message)
    { ++feedbacks; lastFeedbackClient = client; lastFeedback = message->emCharJoinFB; }
    BOOL MsgReqFieldSvrCharChkFb(NET_MSG_GENERIC*, DWORD, DWORD);
    BOOL MsgProcess(NET_MSG_GENERIC* nmg, DWORD client, DWORD gaea)
    { ++forwarded; return MsgReqFieldSvrCharChkFb(nmg, client, gaea); }
};

#pragma warning(push)
#pragma warning(disable:4100)
#include "PlayerJoinProbeHandler.inc"
#pragma warning(pop)

struct FakeClientManager
{
    bool online, fieldOnline;
    int slotType;
    FakeClientManager() : online(true), fieldOnline(true), slotType(4) {}
    bool IsOnline(DWORD) const { return online; }
    bool IsFieldOnline(DWORD) const { return fieldOnline; }
    int GetSlotType(DWORD) const { return slotType; }
};
struct FakeMessage { bool bLocalOrigin; FakeMessage() : bLocalOrigin(false) {} };
class CAgentServer
{
public:
    FakeClientManager manager;
    FakeClientManager* m_pClientManager;
    int m_nMaxClient;
    CAgentServer() : m_pClientManager(&manager), m_nMaxClient(2000) {}
    void Dispatch(NET_MSG_GENERIC*, DWORD, FakeMessage*);
};
const DWORD NET_RESERVED_SLOT = 100;
const int NET_SLOT_FLDSVR = 4;
#include "PlayerJoinProbeDispatch.inc"

const int NET_SLOT_AGENT = 3, NET_ERROR = -1;
struct GLGaeaServer
{
    unsigned forwarded;
    DWORD lastSender;
    GLGaeaServer() : forwarded(0), lastSender(0) {}
    static GLGaeaServer& GetInstance() { static GLGaeaServer instance; return instance; }
    void MsgProcess(NET_MSG_GENERIC*, DWORD sender, DWORD)
    { ++forwarded; lastSender = sender; }
};
class CFieldServer
{
public:
    FakeClientManager manager;
    FakeClientManager* m_pClientManager;
    DWORD m_dwAgentSlot;
    CFieldServer() : m_pClientManager(&manager), m_dwAgentSlot(150) {}
    int Dispatch(NET_MSG_GENERIC*, DWORD, FakeMessage*);
};
#include "PlayerJoinProbeFieldDispatch.inc"

static PlayerJoinProbe::Identity Owner(const GLCharAG& actor)
{
    PlayerJoinProbe::Identity result;
    result.user = actor.m_dwUserID; result.character = actor.m_dwCharID;
    result.client = actor.m_dwClientID; result.actor = actor.m_dwGaeaID;
    result.name = actor.m_szName;
    return result;
}
static void Expected(bool (&fields)[MAX_CHANNEL_NUMBER][FIELDSERVER_MAX], DWORD count = 1)
{
    memset(fields, 0, sizeof(fields));
    for (DWORD index = 0; index < count; ++index) fields[index / FIELDSERVER_MAX][index % FIELDSERVER_MAX] = true;
}
static GLMSG::SNETPC_FIELDSVR_CHARCHK_FB Reply(const PlayerJoinProbe::Identity& owner,
    PlayerJoinProbe::Token token, DWORD channel = 0, DWORD field = 0)
{
    GLMSG::SNETPC_FIELDSVR_CHARCHK_FB reply;
    reply.dwUserID = owner.user; reply.dwCharID = owner.character;
    reply.dwClientID = owner.client; reply.dwGaeaID = owner.actor;
    memcpy(reply.szName, owner.name.c_str(), owner.name.size() + 1);
    reply.qwProbeToken = token; reply.nChannel = int(channel); reply.dwFIELDID = field;
    return reply;
}

static void DirectoryTests()
{
    using namespace PlayerJoinProbe;
    Directory directory;
    GLCharAG actor;
    Identity owner = Owner(actor);
    bool expected[MAX_CHANNEL_NUMBER][FIELDSERVER_MAX];
    Token token = 99;
    Expected(expected, 0);
    Check(!directory.Begin(owner, &expected[0][0], token) && token == 0, "no Field means no clearance");
    Expected(expected, 100);
    Check(!directory.Begin(owner, NULL, token), "missing expected snapshot denied");
    Identity invalid = owner; invalid.user = 0;
    Check(!directory.Begin(invalid, &expected[0][0], token), "invalid owner denied");
    Check(directory.Begin(owner, &expected[0][0], token) && token, "begin all Fields");
    Token duplicate = 99;
    Check(!directory.Begin(owner, &expected[0][0], duplicate) && duplicate == 0, "cannot overwrite pending probe");
    for (DWORD index = 0; index < 100; ++index)
    {
        const DWORD channel = index / 10, field = index % 10, sender = (index % 2) ? 2000 + index : index;
        Check(directory.Accept(owner, token - 1, sender, 2000, channel, field, false) == REJECTED, "old generation rejected");
        Check(directory.Accept(owner, token, 100 + index, 2000, channel, field, false) == REJECTED, "wrong source slot rejected");
        Check(directory.Accept(owner, token, sender, 2000, channel, field, false) == (index == 99 ? READY : WAITING), "exact expected Field accepted");
        Check(directory.Accept(owner, token, sender, 2000, channel, field, true) == REJECTED, "duplicate Field cannot poison result");
    }
    Check(directory.Remove(owner), "matching owner can release proof");
    Check(!directory.Remove(owner), "duplicate removal rejected");
    Token next = 0;
    Expected(expected);
    Check(directory.Begin(owner, &expected[0][0], next) && next > token, "same actor reuse gets fresh generation");
    Check(directory.Accept(owner, token, 0, 2000, 0, 0, false) == REJECTED, "old generation cannot release reused actor");
    const DWORD changes = 5;
    for (DWORD index = 0; index < changes; ++index)
    {
        Identity wrong = owner;
        switch (index) { case 0: ++wrong.user; break; case 1: ++wrong.character; break;
            case 2: ++wrong.client; break; case 3: ++wrong.actor; break; default: wrong.name += "other"; }
        Check(directory.Accept(wrong, next, 0, 2000, 0, 0, false) == REJECTED, "every owner identity component fenced");
        Check(!directory.Remove(wrong), "stale owner cannot remove current probe");
    }
    Check(directory.Accept(owner, next, 0, 2000, 0, 1, false) == REJECTED, "inactive Field cannot grant clearance");
    Check(directory.Accept(owner, next, 0, 2000, 10, 0, false) == REJECTED, "channel upper bound");
    Check(directory.Accept(owner, next, 0, 2000, 0, 10, false) == REJECTED, "Field upper bound");
    Check(directory.Accept(owner, next, 0, 2000, INVALID_ID, 0, false) == REJECTED, "negative channel as unsigned");
    Check(directory.Accept(owner, next, 0, 2000, 0, 0, true) == BUSY, "one busy Field blocks join");
    directory.Clear();
    Token afterClear = 0;
    Check(directory.Begin(owner, &expected[0][0], afterClear) && afterClear > next, "world cleanup preserves monotonic generation");
    Check(directory.Accept(owner, next, 0, 2000, 0, 0, false) == REJECTED, "pre-cleanup callback rejected");
}

static PlayerJoinProbe::Token ResetRuntime(GLAgentServer& server, DWORD fields = 1)
{
    server.actor = GLCharAG(); server.actorPresent = true;
    server.connects = server.drops = server.feedbacks = server.forwarded = 0;
    PlayerJoinProbe::Runtime().Clear();
    bool expected[MAX_CHANNEL_NUMBER][FIELDSERVER_MAX]; Expected(expected, fields);
    PlayerJoinProbe::Token token = 0;
    Check(PlayerJoinProbe::Runtime().Begin(Owner(server.actor), &expected[0][0], token), "handler test begins authoritative probe");
    return token;
}

static void ActualHandlerTests()
{
    GLAgentServer& server = GLAgentServer::GetInstance();
    PlayerJoinProbe::Token token = ResetRuntime(server, 2);
    GLMSG::SNETPC_FIELDSVR_CHARCHK_FB reply = Reply(Owner(server.actor), token);
    Check(!server.MsgReqFieldSvrCharChkFb(NULL, 0, GAEAID_NULL), "actual handler null denied");
    for (unsigned index = 0; index < 14; ++index)
    {
        GLMSG::SNETPC_FIELDSVR_CHARCHK_FB bad = reply;
        DWORD sender = 0;
        switch (index)
        {
        case 0: --bad.nmg.dwSize; break; case 1: ++bad.nmg.dwSize; break;
        case 2: bad.nChannel = -1; break; case 3: bad.nChannel = 10; break;
        case 4: bad.dwFIELDID = 10; break; case 5: bad.dwGaeaID = 2000; break;
        case 6: ++bad.dwUserID; break; case 7: ++bad.dwCharID; break;
        case 8: ++bad.dwClientID; break; case 9: ++bad.dwGaeaID; break;
        case 10: ++bad.qwProbeToken; break; case 11: bad.szName[0] = 'X'; break;
        case 12: memset(bad.szName, 'X', sizeof(bad.szName)); break;
        default: sender = 1; break;
        }
        Check(!server.MsgReqFieldSvrCharChkFb(&bad.nmg, sender, GAEAID_NULL), "actual handler rejects malformed/stale/misbound proof");
        Check(!server.connects && !server.drops && !server.feedbacks && !server.actor.m_dwFIELDCK_NUM, "invalid replies have no ownership effect");
    }
    Check(server.MsgReqFieldSvrCharChkFb(&reply.nmg, 0, GAEAID_NULL), "first exact Field response accepted");
    Check(!server.connects && server.actor.m_dwFIELDCK_NUM == 1, "join waits every expected Field");
    Check(!server.MsgReqFieldSvrCharChkFb(&reply.nmg, 0, GAEAID_NULL), "actual duplicate reply rejected");
    reply.dwFIELDID = 1;
    Check(server.MsgReqFieldSvrCharChkFb(&reply.nmg, 2001, GAEAID_NULL), "mirrored final Field response accepted");
    Check(server.connects == 1 && !server.feedbacks && !server.drops && server.actor.m_bFIELDCK_OK, "all clear reaches join exactly once");
    Check(!server.MsgReqFieldSvrCharChkFb(&reply.nmg, 2001, GAEAID_NULL) && server.connects == 1, "late duplicate cannot reconnect twice");
    for (unsigned busyField = 0; busyField < 2; ++busyField)
    {
        token = ResetRuntime(server, 2);
        reply = Reply(Owner(server.actor), token);
        reply.bExist = busyField == 0;
        Check(server.MsgReqFieldSvrCharChkFb(&reply.nmg, 0, GAEAID_NULL), "first busy/clear reply recorded");
        reply.dwFIELDID = 1; reply.bExist = busyField == 1;
        Check(server.MsgReqFieldSvrCharChkFb(&reply.nmg, 1, GAEAID_NULL), "last busy/clear reply recorded");
        Check(!server.connects && server.drops == 1 && server.feedbacks == 1 && !server.actorPresent, "any unresolved Field denies and cleans pending actor");
        Check(server.lastFeedback == EMCJOIN_FB_NOWLOGIN && server.lastFeedbackClient == 101, "existing login-in-progress UX preserved");
    }
    token = ResetRuntime(server);
    reply = Reply(Owner(server.actor), token);
    const PlayerJoinProbe::Token stale = token;
    token = ResetRuntime(server);
    Check(token > stale && !server.MsgReqFieldSvrCharChkFb(&reply.nmg, 0, GAEAID_NULL), "exact same actor/account slot reuse still rejects old proof");
}

static void ActualTransportTests()
{
    GLAgentServer& server = GLAgentServer::GetInstance();
    CAgentServer transport;
    FakeMessage message;
    for (unsigned index = 0; index < 7; ++index)
    {
        const PlayerJoinProbe::Token token = ResetRuntime(server);
        GLMSG::SNETPC_FIELDSVR_CHARCHK_FB reply = Reply(Owner(server.actor), token);
        transport.manager = FakeClientManager(); message.bLocalOrigin = false;
        DWORD sender = 0;
        switch (index)
        {
        case 0: message.bLocalOrigin = true; break;
        case 1: transport.manager.online = false; break;
        case 2: transport.manager.slotType = 1; break;
        case 3: sender = 100; break;
        case 4: sender = 2000; transport.manager.fieldOnline = false; break;
        case 5: --reply.nmg.dwSize; break;
        default: ++reply.nmg.dwSize; break;
        }
        transport.Dispatch(&reply.nmg, sender, &message);
        Check(!server.forwarded && !server.connects, "exact dispatcher rejects local/client/offline/wrong-size source");
    }
    for (unsigned source = 0; source < 2; ++source)
    {
        const PlayerJoinProbe::Token token = ResetRuntime(server);
        GLMSG::SNETPC_FIELDSVR_CHARCHK_FB reply = Reply(Owner(server.actor), token);
        transport.manager = FakeClientManager(); message.bLocalOrigin = false;
        transport.Dispatch(&reply.nmg, source ? 2000 : 0, &message);
        Check(server.forwarded == 1 && server.connects == 1, "authenticated reserved/mirrored exact Field source joins");
    }

    CFieldServer fieldTransport;
    for (unsigned index = 0; index < 7; ++index)
    {
        GLMSG::SNETPC_FIELDSVR_CHARCHK request;
        fieldTransport.manager = FakeClientManager(); fieldTransport.manager.slotType = NET_SLOT_AGENT;
        message.bLocalOrigin = false;
        DWORD sender = fieldTransport.m_dwAgentSlot;
        switch (index)
        {
        case 0: message.bLocalOrigin = true; break;
        case 1: ++sender; break;
        case 2: fieldTransport.manager.online = false; break;
        case 3: fieldTransport.manager.slotType = NET_SLOT_FLDSVR; break;
        case 4: --request.nmg.dwSize; break;
        case 5: ++request.nmg.dwSize; break;
        default: break;
        }
        GLGaeaServer::GetInstance().forwarded = 0;
        Check(fieldTransport.Dispatch(&request.nmg, sender, &message) == (index == 6 ? 0 : NET_ERROR), "exact Field dispatcher accepts only authenticated Agent transport");
        Check(GLGaeaServer::GetInstance().forwarded == (index == 6 ? 1U : 0U), "invalid request cannot purge another player's actor");
    }
    Check(GLGaeaServer::GetInstance().lastSender == 150, "Field dispatcher preserves true Agent sender without client remapping");
}

int main()
{
    Check(sizeof(DWORD) == 4 && sizeof(ULONGLONG) == 8, "legacy Windows scalar widths");
    GLMSG::SNETPC_FIELDSVR_CHARCHK request;
    GLMSG::SNETPC_FIELDSVR_CHARCHK_FB reply;
    Check(request.nmg.dwSize == sizeof(request) && !request.qwProbeToken, "actual request constructor resets proof");
    Check(reply.nmg.dwSize == sizeof(reply) && !reply.qwProbeToken && !reply.dwUserID && !reply.dwCharID && !reply.dwClientID, "actual feedback constructor resets binding");
    Check(offsetof(GLMSG::SNETPC_FIELDSVR_CHARCHK, qwProbeToken) == 24, "packed request QWORD offset stable");
    Check(sizeof(request) == 66 && sizeof(reply) == 75, "server-only packed packet schema x86/x64");
    DirectoryTests(); ActualHandlerTests(); ActualTransportTests();
    printf("PlayerJoinProbe: %u checks PASS (production directory, actual packed declarations and join/transport gate prefixes; mocked downstream connect and sockets)\n", checks);
    return 0;
}
