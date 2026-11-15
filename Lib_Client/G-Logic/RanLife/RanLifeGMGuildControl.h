#ifndef RANLIFE_GM_GUILD_CONTROL_H
#define RANLIFE_GM_GUILD_CONTROL_H

#include "../GLContrlServerMsg.h"
#include "../GLContrlClubMsg.h"
#include "RanLifeVirtualSession.h"

class CAgentServer;
class GLAgentServer;
class GLGaeaServer;
class GLCharAG;
class GLChar;

namespace RanLifeGMGuild
{
    enum { ACTION=1002, PROOF_VERSION=1, PHASE_VALIDATED=1, PHASE_CHARGED=2 };
    // Only Agent generates this phase; C2A create requires count/radius zero.
    const DWORD FINALIZE_PHASE=0x47464348UL;

    #pragma pack(push,1)
    struct GuildMemberProof
    {
        DWORD user,character,generation,fieldSlot;
        GuildMemberProof() : user(0),character(0),generation(0),fieldSlot(0) {}
    };
    struct GuildValidated
    {
        GLMSG::SNET_GM_RANLIFE_F2A base; // Common authenticated F2A header, unchanged.
        DWORD version,phase,leaderUser,leaderGeneration,partyID,memberCount,clubID,map,channel;
        GuildMemberProof members[8];
        char name[CHAR_SZNAME];
        char detail[256];
        GuildValidated() : version(PROOF_VERSION),phase(PHASE_VALIDATED),
            leaderUser(0),leaderGeneration(0),partyID(0),memberCount(0),clubID(0)
        {
            memset(this,0,sizeof(*this));
            version=PROOF_VERSION; phase=PHASE_VALIDATED;
            base.nmg.dwSize=sizeof(*this); base.nmg.nType=NET_MSG_GM_RANLIFE_F2A;
            base.dwAction=ACTION;
        }
    };
    #pragma pack(pop)

    bool Arm(CAgentServer& agent,const RanLife::VirtualSessionRegistry& registry,
        GLCharAG* leader,DWORD operation,DWORD admin,char* report,size_t capacity);
    BOOL FieldValidate(GLGaeaServer& field,const GLMSG::SNET_GM_RANLIFE_A2F& request,
        GuildValidated& reply);
    // Root calls this only after common Field/socket/operation correlation.
    bool ReceiveValidated(CAgentServer& agent,const RanLife::VirtualSessionRegistry& registry,
        const GuildValidated& reply);

    // Native club handlers retain player behavior. Only the scoped helper can
    // skip NPC lookup, suppress the AI sender guard, or consume its own callback.
    bool IsFieldScopedRequest(GLChar& actor,const GLMSG::SNET_CLUB_NEW& request);
    bool CompleteFieldValidation(GLChar& actor,const GLMSG::SNET_CLUB_NEW& request);
    bool HandleDbCallback(GLAgentServer& server,DWORD client,
        const GLMSG::SNET_CLUB_NEW_DB2AGT& reply);
    bool SuppressDuplicateFee(DWORD leaderUser,DWORD clubID);
    bool SuppressDuplicateMemberWrite(DWORD leaderUser,DWORD clubID);
    bool Status(DWORD leaderUser,char* report,size_t capacity);
    void Poll(CAgentServer& agent,const RanLife::VirtualSessionRegistry& registry,DWORD now);
}

namespace RanLifeGmControl
{
    // Implemented by authenticated central GM dispatch.
    void FinishGuild(CAgentServer& agent,DWORD admin,DWORD operation,bool ok,const char* text);
}
#endif
