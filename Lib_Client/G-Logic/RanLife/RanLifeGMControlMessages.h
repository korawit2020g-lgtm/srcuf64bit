#ifndef RANLIFE_GM_CONTROL_MESSAGES_H
#define RANLIFE_GM_CONTROL_MESSAGES_H

#include "../GLContrlServerMsg.h"
#include "RanLifeGMControlPolicy.h"

// Existing request layouts/IDs are retained. Only advanced Field replies append
// a bounded display string, validated after the ordinary authenticated RPC proof.
namespace RanLifeGm
{
    enum { DETAIL_BYTES = 256 };
#pragma pack(push,1)
    // Only the new plan action uses the extended Agent-to-Field envelope.
    // The fixed roster carries the exact ready generation for each selected AI.
    struct EventPlanRequest
    {
        GLMSG::SNET_GM_RANLIFE_A2F base;
        DWORD generations[EVENT_AI_COUNT];
        EventPlanRequest()
        {
            base.nmg.dwSize = sizeof(*this);
            for (int i=0; i<EVENT_AI_COUNT; ++i) generations[i] = 0;
        }
    };
    struct Reply
    {
        GLMSG::SNET_GM_RANLIFE_F2A base;
        char detail[DETAIL_BYTES];
        Reply()
        {
            base.nmg.dwSize = sizeof(*this);
            for (int i=0; i<DETAIL_BYTES; ++i) detail[i] = 0;
        }
    };
#pragma pack(pop)
    typedef char EventPlanHasExactWireSize[
        sizeof(EventPlanRequest) == sizeof(GLMSG::SNET_GM_RANLIFE_A2F) + EVENT_AI_COUNT * sizeof(DWORD) ? 1 : -1];
    typedef char EventPlanFitsNetworkBuffer[sizeof(EventPlanRequest) <= NET_DATA_BUFSIZE ? 1 : -1];
    typedef char ReplyHasExactWireSize[
        sizeof(Reply) == sizeof(GLMSG::SNET_GM_RANLIFE_F2A) + DETAIL_BYTES ? 1 : -1];
}
#endif
