#include <cstdio>
typedef unsigned long DWORD;
#include "../Lib_Client/G-Logic/GLServerAIConfig.h"

int main()
{
    if (SERVER_AI_MAX_COUNT != 500) return 1;
    if (GetServerAIReserveCount(1000) != 500) return 2;
    if (GetServerAIReserveCount(1200) != 500) return 3;
    if (GetServerAIReserveCount(500) != 250) return 4;
    if (GetServerAIReserveCount(2) != 1) return 5;
    if (GetServerAIReserveCount(1) != 0) return 6;
    std::printf("PASS: RanLife capacity supports 500 while preserving human slots\n");
    return 0;
}
