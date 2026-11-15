#include "stdafx.h"
#include "s_NetGlobal.h"
#include "s_CRanLifeVirtualMsg.h"
#include "../Lib_Client/G-Logic/RanLife/RanLifeHunterStatePolicy.h"
#include <stdio.h>
#include <stddef.h>
int main(int argc,char** argv)
{
    if(argc!=2)return 2;
    SRANLIFE_FIELD_STATE message;memset(&message,0,sizeof(message));
    message.nmg.dwSize=sizeof(message);message.nmg.nType=NET_MSG_RANLIFE_FIELD_STATE;
    message.dwVersion=1;message.dwUserNum=message.dwCharNum=20050;
    message.dwGeneration=100;message.dwFieldServerID=0;message.dwChannel=0;
    message.dwFieldSlot=1500;message.dwDesiredMapID=27;message.dwMapID=2;
    message.dwLevel=135;message.dwFlags=1;message.dwRevisionLow=17;message.dwRevisionHigh=1;
    if(sizeof(message)!=sizeof(NET_MSG_GENERIC)+52 ||
        offsetof(SRANLIFE_FIELD_STATE,dwVersion)!=sizeof(NET_MSG_GENERIC) ||
        offsetof(SRANLIFE_FIELD_STATE,dwRevisionHigh)!=sizeof(NET_MSG_GENERIC)+48)return 3;
    FILE* file=fopen(argv[1],"wb");if(!file)return 4;
    const size_t written=fwrite(&message,1,sizeof(message),file);fclose(file);
    if(written!=sizeof(message))return 5;
    unsigned long checks=0;
    for(unsigned int now=0;now<10000;++now)
    {
        RanLife::HunterFieldStateAwayProof proof;
        proof.Observe(1,2,27,17,now);
        if(!proof.Matches(1,2,27,17,now+34999) || proof.Matches(1,2,27,17,now+35000))return 6;
        if(proof.Matches(2,2,27,17,now) || proof.Matches(1,2,27,18,now) || proof.Matches(1,5,27,17,now))return 7;
        proof.Observe(1,2,27,17,now+34000);
        if(proof.Active(1,now+35000))return 8; // Repeated snapshots never extend a borrowed visit.
        checks+=6;
    }
    if(!RanLife::HunterFieldStateMapAllowed(2,27,1,0) ||
        RanLife::HunterFieldStateMapAllowed(5,27,1,0) ||
        RanLife::HunterFieldStateMapAllowed(2,27,0,0) ||
        !RanLife::HunterFieldStateMapAllowed(27,27,0,0) ||
        RanLife::HunterFieldStateMapAllowed(2,27,2,0) ||
        !RanLife::HunterFieldStateMapAllowed(22,27,2,0) ||
        RanLife::HunterFieldStateMapAllowed(22,27,1,0) ||
        RanLife::HunterFieldStateMapAllowed(22|(1U<<16),27,2,0) ||
        RanLife::HunterFieldStateMapAllowed(22,27,3,0))return 9;
    printf("RanLife native private Field state: size=%zu PASS %lu policy checks plus 5 map guards\n",sizeof(message),checks);
    return 0;
}
