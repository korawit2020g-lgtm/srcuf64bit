#ifndef GLOBAL260_WAVE_QUEST_H_
#define GLOBAL260_WAVE_QUEST_H_

#include "GLContrlAbyssInvasionMsg.h"

namespace Global260WaveQuest
{
    enum { QuestID=9005, MaxMembers=8, PacketVersion=1 };
    const DWORD EventID=0xf0009005UL;

    struct Member
    {
        DWORD character;
        DWORD account;
    };

    // Versioned server-internal extension. The legacy ROOM_START prefix is unchanged.
#pragma pack(push,1)
    struct Start
    {
        NET_MSG_GENERIC nmg;
        DWORD dwRoomKey;
        SNATIVEID sRoomMap;
        DWORD version;
        GUID receipt;
        BOOL production;
        DWORD count;
        Member members[MaxMembers];
        Start() : dwRoomKey(UINT_MAX), sRoomMap(false), version(PacketVersion),
            production(FALSE), count(0)
        {
            nmg.dwSize=sizeof(*this);
            nmg.nType=(EMNET_MSG)NET_MSG_GCTRL_ABYSS_A2F_ROOM_START;
            ZeroMemory(&receipt,sizeof(receipt));
            ZeroMemory(members,sizeof(members));
        }
    };
#pragma pack(pop)

    inline bool SameReceipt(const GUID& a,const GUID& b)
    { return memcmp(&a,&b,sizeof(a))==0; }

    inline bool Valid(const Start& start)
    {
        GUID zero;ZeroMemory(&zero,sizeof(zero));
        SNATIVEID map=start.sRoomMap; // Legacy validity helper is not const-qualified.
        if(start.nmg.dwSize!=sizeof(Start) ||
            start.nmg.nType!=(EMNET_MSG)NET_MSG_GCTRL_ABYSS_A2F_ROOM_START || start.version!=PacketVersion ||
            start.dwRoomKey==UINT_MAX || !map.IsValidNativeID() ||
            SameReceipt(start.receipt,zero) || start.count==0 || start.count>MaxMembers ||
            (start.production!=TRUE && start.production!=FALSE)) return false;
        for(DWORD i=0;i<start.count;++i)
        {
            if(!start.members[i].character || start.members[i].character==UINT_MAX ||
                !start.members[i].account || start.members[i].account==UINT_MAX) return false;
            for(DWORD j=0;j<i;++j)
                if(start.members[i].character==start.members[j].character ||
                    start.members[i].account==start.members[j].account) return false;
        }
        return true;
    }

    class Run
    {
        Start m_start;
        bool m_valid;
        bool m_resolved;
    public:
        Run() : m_valid(false), m_resolved(false) {}
        void Reset() { m_start=Start();m_valid=false;m_resolved=false; }
        bool Configure(const Start* start)
        {
            Reset();
            if(!start) return true; // Legacy Agent: room works, quest credit stays disabled.
            if(!Valid(*start)) return false;
            m_start=*start;m_valid=true;return true;
        }
        bool Matches(const Start* start) const
        {
            if(!start) return !m_valid;
            if(!m_valid || !Valid(*start) || !SameReceipt(m_start.receipt,start->receipt) ||
                m_start.dwRoomKey!=start->dwRoomKey || m_start.sRoomMap!=start->sRoomMap ||
                m_start.production!=start->production || m_start.count!=start->count) return false;
            for(DWORD i=0;i<start->count;++i)
                if(m_start.members[i].character!=start->members[i].character ||
                    m_start.members[i].account!=start->members[i].account) return false;
            return true;
        }
        bool ResolveVictory()
        {
            if(m_resolved) return false;
            m_resolved=true; // Latch before dispatch; this is not durable account claim state.
            return m_valid && m_start.production==TRUE;
        }
        const Start& GetStart() const { return m_start; }
    };
}

#endif
