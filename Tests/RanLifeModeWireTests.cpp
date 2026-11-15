#include <assert.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef unsigned long DWORD;
typedef int BOOL;
const BOOL FALSE=0;
const DWORD GAEAID_NULL=0xFFFFFFFFUL;
const DWORD NET_DATA_BUFSIZE=65535;
#define GASSERT(value) assert(value)
#include "RanLifeModeWireUnderTest.inc"

static unsigned checks=0;
static void Check(bool pass,const char* label)
{++checks;if(!pass){fprintf(stderr,"FAIL: %s\n",label);exit(1);}}
static unsigned BitCount(const DWORD* mask)
{
    unsigned count=0;
    for(unsigned ordinal=0;ordinal<512;++ordinal)
        if(mask[ordinal/32]&(DWORD(1)<<(ordinal%32)))++count;
    return count;
}
int main()
{
    using namespace GLMSG;
    Check(sizeof(DWORD)==4,"DWORD32 on both Windows architectures");
    Check(sizeof(BOOL)==4,"BOOL32 on both Windows architectures");
    Check(sizeof(EMNET_MSG)==4,"message enum32");
    Check(sizeof(ERANLIFE_GM_ACTION)==4,"action enum32");
    Check(sizeof(NET_MSG_GENERIC)==8,"generic header8");
    Check(offsetof(NET_MSG_GENERIC,nType)==4,"generic type offset4");
    Check(sizeof(SNET_GM_RANLIFE_C2A)==24,"C2A24 old client wire unchanged");
    Check(sizeof(SNET_GM_RANLIFE_A2F)==36,"A2F36 paired server wire");
    Check(offsetof(SNET_GM_RANLIFE_A2F,dwFirstIdentity)==32,"A2F first identity offset32");
    Check(sizeof(SNET_GM_RANLIFE_F2A)==112,"F2A112 paired server wire");
    Check(offsetof(SNET_GM_RANLIFE_F2A,dwScopedMask)==48,"F2A scoped mask offset48");
    const int actions[]={RANLIFE_GM_CREATE,RANLIFE_GM_START,RANLIFE_GM_STOP,RANLIFE_GM_STATUS,
        RANLIFE_GM_LIST,RANLIFE_GM_CREATE_AUTO,RANLIFE_GM_HUNT_START,RANLIFE_GM_SHOP_START,
        RANLIFE_GM_AFK_START,RANLIFE_GM_HUNT_STOP,RANLIFE_GM_SHOP_STOP,RANLIFE_GM_AFK_STOP};
    for(int index=0;index<12;++index)Check(actions[index]==index+1,"append-only action values1..12");
    Check(NET_MSG_GM_RANLIFE_A2F==NET_MSG_GM_RANLIFE_C2A+1&&
        NET_MSG_GM_RANLIFE_F2A==NET_MSG_GM_RANLIFE_C2A+2,"actual message identifiers consecutive and stable");
    Check(NET_MSG_GM_RANLIFE_F2A<=65535,"actual message identifiers fit legacy bound");
    SNET_GM_RANLIFE_C2A client;
    Check(client.nmg.dwSize==sizeof(client)&&client.nmg.nType==NET_MSG_GM_RANLIFE_C2A,"C2A constructor header");
    Check(!client.dwAction&&!client.dwTemplateCharID&&!client.dwCount&&!client.dwRadius,"C2A constructor zeros");
    SNET_GM_RANLIFE_A2F field;
    Check(field.nmg.dwSize==sizeof(field)&&field.nmg.nType==NET_MSG_GM_RANLIFE_A2F,"A2F constructor header");
    Check(!field.dwAction&&!field.dwOperationID&&field.dwAdminGaeaID==GAEAID_NULL&&
        !field.dwTemplateCharID&&!field.dwCount&&!field.dwRadius&&!field.dwFirstIdentity,"A2F constructor legacy fields zero");
    SNET_GM_RANLIFE_F2A feedback;
    Check(feedback.nmg.dwSize==sizeof(feedback)&&feedback.nmg.nType==NET_MSG_GM_RANLIFE_F2A,"F2A constructor header");
    Check(!feedback.dwAction&&!feedback.dwOperationID&&feedback.dwAdminGaeaID==GAEAID_NULL&&
        !feedback.dwFieldServerID&&!feedback.bSuccess&&!feedback.dwRequested&&!feedback.dwRegistry&&
        !feedback.dwLoaded&&!feedback.dwRegistered&&!feedback.dwRunning,"F2A constructor legacy fields zero");
    for(unsigned word=0;word<16;++word)Check(!feedback.dwScopedMask[word],"constructor initializes all16 mask words");
    for(DWORD user=20000;user<20500;++user)
    {
        const DWORD ordinal=user-20000;
        SNET_GM_RANLIFE_F2A one;
        one.dwScopedMask[ordinal/32]=DWORD(1)<<(ordinal%32);
        one.dwAction=RANLIFE_GM_HUNT_START;one.dwOperationID=user;
        unsigned char bytes[sizeof(one)];memcpy(bytes,&one,sizeof(one));
        SNET_GM_RANLIFE_F2A decoded;memcpy(&decoded,bytes,sizeof(decoded));
        Check(decoded.dwOperationID==user&&decoded.dwAction==RANLIFE_GM_HUNT_START,"per-identity byte roundtrip");
        Check((decoded.dwScopedMask[ordinal/32]&(DWORD(1)<<(ordinal%32)))!=0&&BitCount(decoded.dwScopedMask)==1,"all500 distinct mask identities roundtrip");
        Check(!(decoded.dwScopedMask[15]&0xFFF00000UL),"unused upper12 mask bits remain zero");
        feedback.dwScopedMask[ordinal/32]|=DWORD(1)<<(ordinal%32);
    }
    unsigned char feedbackBytes[sizeof(feedback)];memcpy(feedbackBytes,&feedback,sizeof(feedback));
    SNET_GM_RANLIFE_F2A complete;memcpy(&complete,feedbackBytes,sizeof(complete));
    Check(BitCount(complete.dwScopedMask)==500&&complete.dwScopedMask[15]==0x000FFFFFUL,"full500 population bitmap roundtrip");
    const DWORD mainMap=22,subMap=17;
    const DWORD packed=mainMap|(subMap<<16);
    client.dwAction=RANLIFE_GM_HUNT_START;client.dwTemplateCharID=packed;client.dwCount=25;client.dwRadius=150;
    unsigned char clientBytes[sizeof(client)];memcpy(clientBytes,&client,sizeof(client));
    SNET_GM_RANLIFE_C2A decodedClient;memcpy(&decodedClient,clientBytes,sizeof(decodedClient));
    Check((decodedClient.dwTemplateCharID&65535)==22&&(decodedClient.dwTemplateCharID>>16)==17,"map main/sub packing and byte roundtrip");
    Check(decodedClient.dwAction==RANLIFE_GM_HUNT_START&&decodedClient.dwCount==25&&decodedClient.dwRadius==150,"C2A scoped command roundtrip");
    field.dwFirstIdentity=20050;field.dwTemplateCharID=packed;
    unsigned char fieldBytes[sizeof(field)];memcpy(fieldBytes,&field,sizeof(field));
    SNET_GM_RANLIFE_A2F decodedField;memcpy(&decodedField,fieldBytes,sizeof(decodedField));
    Check(decodedField.dwFirstIdentity==20050&&decodedField.dwTemplateCharID==packed,"A2F authoritative selection roundtrip");
    printf("RanLife actual wire structs: PASS (%u checks) ptr=%lu generic=%lu C2A=%lu A2F=%lu first-offset=%lu F2A=%lu mask-offset=%lu IDs=%d/%d/%d; no live network\n",
        checks,static_cast<unsigned long>(sizeof(void*)),static_cast<unsigned long>(sizeof(NET_MSG_GENERIC)),
        static_cast<unsigned long>(sizeof(client)),static_cast<unsigned long>(sizeof(field)),
        static_cast<unsigned long>(offsetof(SNET_GM_RANLIFE_A2F,dwFirstIdentity)),
        static_cast<unsigned long>(sizeof(feedback)),static_cast<unsigned long>(offsetof(SNET_GM_RANLIFE_F2A,dwScopedMask)),
        NET_MSG_GM_RANLIFE_C2A,NET_MSG_GM_RANLIFE_A2F,NET_MSG_GM_RANLIFE_F2A);
    return 0;
}
