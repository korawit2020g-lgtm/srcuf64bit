#include <windows.h>
#include <stdio.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#define GASSERT(value) ((void)0)
#include "RanLifePrivateMessageIdsUnderTest.inc"
#include "../Lib_Network/s_CRanLifeVirtualMsg.h"
#include "../Lib_Client/G-Logic/GLBotSystem/OfflinePlayerMessages.h"
#include "RanLifePrivateEarlyFiltersUnderTest.inc"

static unsigned long checks=0;
static void Check(bool value,const char* label)
{++checks;if(!value){fprintf(stderr,"FAIL %s\n",label);exit(1);}}

struct NamedId { const char* name; EMNET_MSG value; };

int main()
{
    const NamedId ids[] = {
        {"RanLife READY",NET_MSG_RANLIFE_FIELD_READY},
        {"RanLife OFFLINE",NET_MSG_RANLIFE_FIELD_OFFLINE},
        {"RanLife READY_REQUEST",NET_MSG_RANLIFE_FIELD_READY_REQUEST},
        {"RanLife ADMIN_LOCAL",NET_MSG_RANLIFE_AGENT_ADMIN_LOCAL},
        {"RanLife FIELD_STATE",NET_MSG_RANLIFE_FIELD_STATE},
        {"Human Offline REQUEST",NET_MSG_OFFLINE_PLAYER_REQUEST},
        {"Human Offline F2A",NET_MSG_OFFLINE_PLAYER_F2A},
        {"Human Offline A2F",NET_MSG_OFFLINE_PLAYER_A2F},
        {"Human Offline AUTH_LOCAL",NET_MSG_OFFLINE_PLAYER_AUTH_LOCAL},
        {"Human Offline BARRIER_LOCAL",NET_MSG_OFFLINE_PLAYER_BARRIER_LOCAL},
        {"Human Offline PET_SAVE_LOCAL",OfflinePetSaveDetail::NET_MSG_OFFLINE_PET_SAVE_LOCAL},
        {"Local AI ADMIN",PrivateMessageIdFixture::NET_MSG_AI_ADMIN_LOCAL}
    };
    const size_t count=sizeof(ids)/sizeof(ids[0]);
    for(size_t i=0;i<count;++i)
    {
        for(size_t j=0;j<i;++j)
        {
            if(ids[i].value==ids[j].value)
                fprintf(stderr,"Collision: %s and %s use %d\n",ids[i].name,ids[j].name,int(ids[i].value));
            Check(ids[i].value!=ids[j].value,"all actual private/local/client extension IDs are distinct");
        }
        for(size_t n=0;n<sizeof(PrivateMessageIdFixture::nativeIds)/sizeof(PrivateMessageIdFixture::nativeIds[0]);++n)
            Check(ids[i].value!=PrivateMessageIdFixture::nativeIds[n],"no explicit or implicit native EMNET_MSG enum collision");
    }
    // The old IDs are deliberate failing controls: both were intercepted
    // before the corresponding RanLife handlers could see their packets.
    NET_MSG_GENERIC message;message.dwSize=sizeof(SRANLIFE_FIELD_READY_REQUEST);
    message.nType=EMNET_MSG(NET_MSG_BASE+3995);
    PrivateMessageIdFixture::RemoteMessage remote;remote.bLocalOrigin=false;remote.dwClient=100;
    Check(PrivateMessageIdFixture::FieldOfflineEarly(&remote,&message),"old READY_REQUEST swallowed by actual pet-save early filter");
    message.nType=EMNET_MSG(NET_MSG_BASE+3994);
    Check(PrivateMessageIdFixture::AgentOfflineEarly(&message),"old FIELD_STATE swallowed by actual barrier early filter");
    message.nType=NET_MSG_RANLIFE_FIELD_READY_REQUEST;
    Check(!PrivateMessageIdFixture::FieldOfflineEarly(&remote,&message),"new READY_REQUEST passes actual early pet-save filter");
    message.dwSize=sizeof(SRANLIFE_FIELD_STATE);message.nType=NET_MSG_RANLIFE_FIELD_STATE;
    Check(!PrivateMessageIdFixture::AgentOfflineEarly(&message),"new FIELD_STATE passes actual early offline barrier filter");
    for(size_t i=0;i<5;++i)
    {
        message.nType=ids[i].value;
        Check(!PrivateMessageIdFixture::FieldOfflineEarly(&remote,&message),"RanLife IDs bypass pet-save interception");
        Check(!PrivateMessageIdFixture::AgentOfflineEarly(&message),"RanLife IDs bypass offline control interception");
    }
    Check(NET_MSG_RANLIFE_FIELD_READY_REQUEST==EMNET_MSG(NET_MSG_BASE+3989),"coordinated READY_REQUEST allocation");
    Check(NET_MSG_RANLIFE_FIELD_STATE==EMNET_MSG(NET_MSG_BASE+3990),"coordinated FIELD_STATE allocation");
    Check(NET_MSG_OFFLINE_PLAYER_F2A==EMNET_MSG(NET_MSG_BASE+3991) &&
        NET_MSG_OFFLINE_PLAYER_A2F==EMNET_MSG(NET_MSG_BASE+3992) &&
        NET_MSG_OFFLINE_PLAYER_AUTH_LOCAL==EMNET_MSG(NET_MSG_BASE+3993) &&
        NET_MSG_OFFLINE_PLAYER_BARRIER_LOCAL==EMNET_MSG(NET_MSG_BASE+3994) &&
        OfflinePetSaveDetail::NET_MSG_OFFLINE_PET_SAVE_LOCAL==EMNET_MSG(NET_MSG_BASE+3995),"human offline identifiers unchanged");
    Check(sizeof(SRANLIFE_FIELD_READY_REQUEST)==20 && sizeof(SRANLIFE_FIELD_READY)==28 &&
        sizeof(SRANLIFE_FIELD_STATE)==60 && sizeof(SRANLIFE_FIELD_OFFLINE)==16 &&
        sizeof(SRANLIFE_AGENT_ADMIN_LOCAL)==16,"existing private layouts unchanged");
    Check(offsetof(SRANLIFE_FIELD_STATE,dwRevisionHigh)==56 &&
        offsetof(SRANLIFE_FIELD_READY,dwGeneration)==24,"generation/revision offsets unchanged");
    printf("PASS %lu checks; %zu actual native enum IDs + %zu extension IDs; old-ID negative controls and unchanged wire layouts\n",
        checks,sizeof(PrivateMessageIdFixture::nativeIds)/sizeof(PrivateMessageIdFixture::nativeIds[0]),count);
    puts("Actual declaration and early-interceptor source extracts; no live transport, server, DB or SQL execution.");
    return 0;
}
