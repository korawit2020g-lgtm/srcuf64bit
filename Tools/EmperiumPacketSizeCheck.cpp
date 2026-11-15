#include "../Lib_Client/stdafx.h"
#include "../Lib_Client/G-Logic/GLContrlEmperiumMsg.h"

int main()
{
    printf("pointer=%u\n", (unsigned)sizeof(void*));
    printf("SNET_EMPERIUM_A2FC_STATE_REWARD=%u\n", (unsigned)sizeof(GLMSG::SNET_EMPERIUM_A2FC_STATE_REWARD));
    printf("SNETPC_EMPERIUM_A2C_EMPERIUM_OWNER_INFO=%u\n", (unsigned)sizeof(GLMSG::SNETPC_EMPERIUM_A2C_EMPERIUM_OWNER_INFO));
    printf("SNETPC_EMPERIUM_A2F_EMPERIUM_WINNER=%u\n", (unsigned)sizeof(GLMSG::SNETPC_EMPERIUM_A2F_EMPERIUM_WINNER));
    printf("SNETPC_EMPERIUM_F2C_EMPERIUM_WINNER=%u\n", (unsigned)sizeof(GLMSG::SNETPC_EMPERIUM_F2C_EMPERIUM_WINNER));
    printf("SNETPC_EMPERIUM_A2C_RANKINFO_PC=%u\n", (unsigned)sizeof(GLMSG::SNETPC_EMPERIUM_A2C_RANKINFO_PC));
    printf("SNETPC_EMPERIUM_F2A_EMPERIUM_CAPTURE=%u\n", (unsigned)sizeof(GLMSG::SNETPC_EMPERIUM_F2A_EMPERIUM_CAPTURE));
    printf("SNETPC_EMPERIUM_A2F_EMPERIUM_CAPTURE=%u\n", (unsigned)sizeof(GLMSG::SNETPC_EMPERIUM_A2F_EMPERIUM_CAPTURE));
    printf("SNETPC_EMPERIUM_F2C_EMPERIUM_CAPTURE=%u\n", (unsigned)sizeof(GLMSG::SNETPC_EMPERIUM_F2C_EMPERIUM_CAPTURE));
    return 0;
}
