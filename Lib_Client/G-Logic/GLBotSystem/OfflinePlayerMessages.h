#pragma once

// Append-only message IDs. Never accept a server control/local result from a
// client socket. All owner fields in server controls are server-authored.
static const EMNET_MSG NET_MSG_OFFLINE_PLAYER_REQUEST=EMNET_MSG(NET_MSG_GCTRL+3196);
static const EMNET_MSG NET_MSG_OFFLINE_PLAYER_F2A=EMNET_MSG(NET_MSG_BASE+3991);
static const EMNET_MSG NET_MSG_OFFLINE_PLAYER_A2F=EMNET_MSG(NET_MSG_BASE+3992);
static const EMNET_MSG NET_MSG_OFFLINE_PLAYER_AUTH_LOCAL=EMNET_MSG(NET_MSG_BASE+3993);
static const EMNET_MSG NET_MSG_OFFLINE_PLAYER_BARRIER_LOCAL=EMNET_MSG(NET_MSG_BASE+3994);

namespace OfflinePlayer
{
    enum { WIRE_VERSION=2, WIRE_BOT=1, WIRE_AFK=2 };
    enum RequestFlags { REQUEST_AUTO_BUFF=0x01, REQUEST_PET_FOOD=0x02 };
    enum ControlAction
    {
        CONTROL_PREPARE=1, CONTROL_PREPARED, CONTROL_ARM, CONTROL_DETACHED,
        CONTROL_STOP, CONTROL_SAVED, CONTROL_RELEASE, CONTROL_RELEASED,
        CONTROL_REJECTED, CONTROL_PROBE
    };

#pragma pack(push,1)
    struct Request
    {
        NET_MSG_GENERIC nmg;
        DWORD version,mode,barMask,radius,boxMask,flags,buffItem,petFoodItem;
        Request() : version(WIRE_VERSION),mode(0),barMask(1),radius(90),
            boxMask(0),flags(0),buffItem(DWORD(-1)),petFoodItem(DWORD(-1))
        { nmg.dwSize=sizeof(*this); nmg.nType=NET_MSG_OFFLINE_PLAYER_REQUEST; }
        bool Valid() const
        {
            return version==WIRE_VERSION &&
                ((mode==WIRE_BOT && barMask<=15 && radius>=50 && radius<=300 &&
                  boxMask==0 && (flags&~DWORD(REQUEST_AUTO_BUFF|REQUEST_PET_FOOD))==0 &&
                  ((flags&REQUEST_AUTO_BUFF)==0 || buffItem!=DWORD(-1)) &&
                  ((flags&REQUEST_PET_FOOD)==0 || petFoodItem!=DWORD(-1))) ||
                 (mode==WIRE_AFK && barMask==0 && radius==0 && boxMask==0 && flags==0));
        }
    };
    struct Control
    {
        NET_MSG_GENERIC nmg;
        DWORD version,action,mode,user,character,field,channel;
        DWORD fieldAgent,fieldActor,map,boot,generation;
        GUID token;
        Control() : version(WIRE_VERSION),action(0),mode(0),user(0),character(0),
            field(DWORD(-1)),channel(DWORD(-1)),fieldAgent(DWORD(-1)),
            fieldActor(DWORD(-1)),map(DWORD(-1)),boot(0),generation(0)
        {
            ZeroMemory(&token,sizeof(token));
            nmg.dwSize=sizeof(*this); nmg.nType=NET_MSG_OFFLINE_PLAYER_F2A;
        }
        bool SameOwner(const Control& other) const
        {
            return user==other.user && character==other.character && mode==other.mode &&
                field==other.field && channel==other.channel && fieldAgent==other.fieldAgent &&
                fieldActor==other.fieldActor && map==other.map && boot==other.boot &&
                generation==other.generation &&
                memcmp(&token,&other.token,sizeof(token))==0;
        }
    };
    // Trusted in-process DB result only. No credentials/passwords are carried.
    struct AuthResult
    {
        NET_MSG_GENERIC nmg;
        DWORD client,user,result;
        ULONGLONG endpointEpoch;
        GUID token;
        char account[26],ip[26];
        AuthResult() : client(DWORD(-1)),user(0),result(0),endpointEpoch(0)
        {
            ZeroMemory(&token,sizeof(token)); ZeroMemory(account,sizeof(account));
            ZeroMemory(ip,sizeof(ip)); nmg.dwSize=sizeof(*this);
            nmg.nType=NET_MSG_OFFLINE_PLAYER_AUTH_LOCAL;
        }
    };
    struct BarrierResult
    {
        NET_MSG_GENERIC nmg;
        DWORD user,character,boot,generation,sequence;
        GUID token;
        BarrierResult() : user(0),character(0),boot(0),generation(0),sequence(0)
        { ZeroMemory(&token,sizeof(token)); nmg.dwSize=sizeof(*this);
          nmg.nType=NET_MSG_OFFLINE_PLAYER_BARRIER_LOCAL; }
    };
#pragma pack(pop)
    typedef char OfflineRequestWireMustBe40Bytes[sizeof(Request)==40 ? 1 : -1];
    typedef char OfflineControlWireMustBe72Bytes[sizeof(Control)==72 ? 1 : -1];
    typedef char OfflineAuthWireMustBe96Bytes[sizeof(AuthResult)==96 ? 1 : -1];
    typedef char OfflineBarrierWireMustBe44Bytes[sizeof(BarrierResult)==44 ? 1 : -1];
}
