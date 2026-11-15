// Generate deterministic native character-drop bytes without connecting to a server.
#include "stdafx.h"
#include "GLContrlMsg.h"
#include <cstdio>
#include <cstring>
#include <stddef.h>
int main(int argc, char** argv)
{
    if (argc != 2) return 1;
    GLMSG::SNETDROP_PC packet;
    std::memset(&packet, 0, sizeof(packet));
    packet.nmg.dwSize = sizeof(packet);
    packet.nmg.nType = NET_MSG_GCTRL_DROP_PC;
    SDROP_CHAR& d = packet.Data;
    std::strcpy(d.szName, "SG_WIRE_TEST");
    d.wSchool = 0;
    d.wFace = 2;
    d.wHair = 3;
    d.dwCharID = 12345;
    d.dwGaeaID = 29;
    d.m_PutOnItems[1].sNativeID = SNATIVEID(671, 3);
    d.m_PutOnItems[1].wColor1 = 0x1234;
    d.m_PutOnItems[1].wColor2 = 0x5678;
    d.m_fScaleRange = 0.75f;
    d.m_bItemShopOpen = false;
    d.sEventState.fExpGainRate = 2.0f;
    d.sEventState.EventStartTime = CTime((__time64_t)1700000000);
    float wireScale = 0;
    std::memcpy(&wireScale, reinterpret_cast<const char*>(&d)+1632, sizeof(wireScale));
    if (sizeof(d)!=1768 || sizeof(packet)!=1776 || wireScale!=0.75f) return 2;
    if (sizeof(GLMSG::SNETPC_REQ_CHARINFO_FB)!=1780) return 3;
    FILE* f = std::fopen(argv[1], "wb");
    if (!f) return 4;
    bool ok = std::fwrite(&packet, 1, sizeof(packet), f) == sizeof(packet);
    std::fclose(f);
    if (!ok) return 5;
    std::printf("PASS %u-bit native fixture: drop=%u packet=%u view=%u wear=%u shop=%u scale=%u\n",
        unsigned(sizeof(void*)*8), unsigned(sizeof(d)), unsigned(sizeof(packet)),
        unsigned(sizeof(GLMSG::SNETPC_REQ_CHARINFO_FB)), unsigned(offsetof(SDROP_CHAR,m_PutOnItems)),
        unsigned(offsetof(SDROP_CHAR,m_bItemShopOpen)), unsigned(offsetof(SDROP_CHAR,m_fScaleRange)));
    return 0;
}
