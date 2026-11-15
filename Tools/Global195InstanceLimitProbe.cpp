#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <tchar.h>
#include <cstdio>
#include <cassert>
#include "GameClient2.h"
#include "NativeInstanceLimit.inc"
int main(int argc,char** argv)
{
    if(argc!=3)return 2;
    CInstanceLimit limit(3,argv[1]);
    if(limit.Limit()){puts("LIMIT");return 17;}
    printf("ALLOWED %d\n",limit.GetCurInstanceNumber());
    fflush(stdout);
    if(!strcmp(argv[2],"hold"))getchar();
    return 0;
}
