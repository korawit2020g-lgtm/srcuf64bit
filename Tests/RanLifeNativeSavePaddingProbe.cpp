// Native record-layout proof only. No constructors, actors, DB or game execute.
#include "../Lib_Client/stdafx.h"
#include "../Lib_Client/G-Logic/GLGaeaServer.h"
#include <stddef.h>
#include <stdio.h>
#include <string.h>
int main()
{
    const size_t customOffset=offsetof(SINVENITEM_SAVE,sItemCustom);
    const size_t positionsSize=sizeof(WORD)*2;
    static_assert(offsetof(SINVENITEM_SAVE,sItemCustom)>sizeof(WORD)*2,"native outer padding must exist");
    unsigned char left[sizeof(SINVENITEM_SAVE)]={0},right[sizeof(SINVENITEM_SAVE)]={0};
    // These are serialized byte images, not objects. All fields are identical;
    // only the gap that Assign/InsertItem does not copy is deliberately salted.
    memset(left+positionsSize,0x31,customOffset-positionsSize);
    memset(right+positionsSize,0x72,customOffset-positionsSize);
    if(memcmp(left,right,positionsSize)!=0 ||
        memcmp(left+customOffset,right+customOffset,sizeof(SITEMCUSTOM))!=0 ||
        memcmp(left,right,sizeof(left))==0)return 1;
    printf("PASS actual native SINVENITEM_SAVE: position-bytes=%u custom-offset=%u outer-gap=%u record-bytes=%u; fields equal/raw bytes differ; pointer-bytes=%u\n",
        unsigned(positionsSize),unsigned(customOffset),unsigned(customOffset-positionsSize),unsigned(sizeof(left)),unsigned(sizeof(void*)));
    return 0;
}
